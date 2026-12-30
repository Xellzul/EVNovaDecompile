// COMPILE: -opt level=4,intrinsics,noieeefp -inline auto -align 4 -Cpp_exceptions off -proc pentium4 -lang c++ -bool off -str pool
// COMPILE-WHY: BurgerLib's line
/* BurgerLib rswin32: a thread reads a file ahead into a ring of chunks */

#include "burgertypes.h"
#include "burger.h"
#include "win32.h"

#ifdef __cplusplus
extern "C" {
#endif

#define kReaderStackSize        0x400
#define kIdleSleepMs            16

typedef struct ReadFileStream_t {
    Word8 *StreamBuffer;                         /* ChunkCount chunks of ChunkSize */
    Word32 BufferSize;
    Word32 ChunkSize;                            /* a power of two */
    Word32 ChunkCount;                           /* a power of two */
    Word32 ChunkSizeMask;
    Word32 ChunkCountMask;
    Word32 ChunkShift;                           /* log2(ChunkSize) */
    volatile Word32 CurrentIndex;                /* the chunk being taken */
    volatile Word32 EndIndex;                    /* the chunk the thread fills next */
    Word32 CurrentOffset;                        /* bytes the thread has read */
    Word32 FileSize;
    Word32 LastTaken;                            /* within that chunk */
    Word32 LastLength;                           /* handed out by the last GetData */
    Word32 LastOffset;
    Word32 FileOffset;                           /* the OS file position */
    HANDLE FileRef;
    HANDLE ThreadHandle;
    ULong ThreadID;
    CRITICAL_SECTION Block;
    Word8 Stop;
    volatile Word8 PendingRead;
    Word8 Exit;
    volatile Word8 ExitAck;                      /* set by the thread as it exits */
} ReadFileStream_t;

// FUNCTION: EVNOVA 0x0054d690
static DWORD __stdcall ReadFileStreamCallback(void *Data)
{
    ReadFileStream_t *Input;
    Word32 Length;
    Word Idle;
    Word32 Next;
    Word32 Size;
    Word32 Offset;
    ULong Got;

    Input = (ReadFileStream_t *)Data;
    do {
        EnterCriticalSection(&Input->Block);
        Size = Input->FileSize;
        Idle = 1;
        Offset = Input->CurrentOffset;
        if (Offset < Size && !Input->Stop) {
            Next = (Input->EndIndex + 1) & Input->ChunkCountMask;
            if (Next != Input->CurrentIndex) {
                Length = Input->ChunkSize;
                if (Length > Size - Offset)
                    Length = Size - Offset;
                if (Length) {
                    if (Input->FileOffset != Offset) {
                        if (SetFilePointer(Input->FileRef, Offset, 0, FILE_BEGIN) == Offset)
                            Input->FileOffset = Offset;
                    }
                    Input->PendingRead = 1;
                    if (ReadFile(Input->FileRef,
                            Input->StreamBuffer + Input->EndIndex * Input->ChunkSize, Length,
                            &Got, 0)) {
                        Input->FileOffset += Got;
                        if (Length != Got)
                            Length = Got & ~Input->ChunkSizeMask;
                        if (Length) {
                            Input->CurrentOffset += Length;
                            Input->EndIndex = (((Length + Input->ChunkSizeMask) >>
                                Input->ChunkShift) + Input->EndIndex) & Input->ChunkCountMask;
                            Idle = 0;
                        }
                    }
                    Input->PendingRead = 0;
                }
            }
        }
        LeaveCriticalSection(&Input->Block);
        if (Idle)
            SleepEx(kIdleSleepMs, 0);
    } while (!Input->Exit);
    Input->ExitAck = 1;
    return 0;
}

// FUNCTION: EVNOVA 0x0054d7e0
ReadFileStream_t *ReadFileStreamNew(const char *FileName, Word32 Count, Word32 ChunkSize)
{
    ReadFileStream_t *Output;
    Word8 *Buffer;
    Word32 Temp;
    Word32 Shift;
    ULong High;
    char PathName[FULLPATHSIZE];

    Count = PowerOf2(Count);
    ChunkSize = PowerOf2(ChunkSize);
    if (Count && ChunkSize) {
        Output = (ReadFileStream_t *)AllocAPointerClear(sizeof(ReadFileStream_t));
        if (Output) {
            Output->ChunkSize = ChunkSize;
            Output->ChunkCount = Count;
            Output->ChunkSizeMask = ChunkSize - 1;
            Output->ChunkCountMask = Count - 1;
            Temp = ChunkSize;
            Shift = -1;
            do {
                Shift++;
                Temp >>= 1;
            } while (Temp);
            Output->ChunkShift = Shift;
            InitializeCriticalSection(&Output->Block);
            ExpandAPathToBufferNative(PathName, FileName);
            Output->FileRef = CreateFileA(PathName, GENERIC_READ, 0, 0, OPEN_EXISTING,
                FILE_ATTRIBUTE_NORMAL, 0);
            if (Output->FileRef != INVALID_HANDLE_VALUE) {
                Temp = Count * ChunkSize;
                Output->BufferSize = Temp;
                Buffer = (Word8 *)AllocAPointer(Temp);
                if (Buffer) {
                    Output->StreamBuffer = Buffer;
                    High = 0;
                    Output->FileSize = GetFileSize(Output->FileRef, &High);
                    if (High)
                        Output->FileSize = -1;
                    Output->Stop = 1;
                    Output->ThreadHandle = CreateThread(0, kReaderStackSize,
                        ReadFileStreamCallback, Output, 0, &Output->ThreadID);
                    if (Output->ThreadHandle != INVALID_HANDLE_VALUE) { /* BUG: CreateThread fails with 0 */
                        SetThreadPriority(Output->ThreadHandle, THREAD_PRIORITY_HIGHEST);
                        return Output;
                    }
                    DeallocAPointer(Buffer);
                }
                CloseHandle(Output->FileRef);
            }
            DeleteCriticalSection(&Output->Block);
            DeallocAPointer(Output);
        }
    }
    return 0;
}

// FUNCTION: EVNOVA 0x0054da00
void ReadFileStreamDelete(ReadFileStream_t *Input)
{
    if (Input) {
        if (Input->ThreadHandle != INVALID_HANDLE_VALUE) {
            Input->Exit = 1;
            while (!Input->ExitAck) {
            }
            CloseHandle(Input->ThreadHandle);
            Input->ThreadHandle = INVALID_HANDLE_VALUE;
        }
        if (Input->FileRef != INVALID_HANDLE_VALUE) {
            CloseHandle(Input->FileRef);
            Input->FileRef = INVALID_HANDLE_VALUE;
        }
        if (Input->StreamBuffer) {
            DeallocAPointer(Input->StreamBuffer);
            Input->StreamBuffer = 0;
        }
        DeleteCriticalSection(&Input->Block);
        DeallocAPointer(Input);
    }
}

// FUNCTION: EVNOVA 0x0054da90
Word ReadFileStreamActive(ReadFileStream_t *Input)
{
    if (Input && !Input->Stop && Input->CurrentOffset < Input->FileSize)
        return 1;
    return 0;
}

// FUNCTION: EVNOVA 0x0054dac0
void ReadFileStreamStop(ReadFileStream_t *Input)
{
    if (Input && !Input->Stop) {
        EnterCriticalSection(&Input->Block);
        Input->Stop = 1;
        LeaveCriticalSection(&Input->Block);
    }
}

// FUNCTION: EVNOVA 0x0054db00
void ReadFileStreamStart(ReadFileStream_t *Input, Word32 Offset)
{
    if (Input) {
        ReadFileStreamStop(Input);
        EnterCriticalSection(&Input->Block);
        Input->CurrentIndex = 0;
        Input->EndIndex = 0;
        Input->CurrentOffset = Offset;
        Input->LastTaken = 0;
        Input->LastLength = 0;
        Input->LastOffset = Offset;
        Input->Stop = 0;
        LeaveCriticalSection(&Input->Block);
    }
}

// FUNCTION: EVNOVA 0x0054db90
Word8 *ReadFileStreamGetData(ReadFileStream_t *Input, Word32 *ReadSizeOut, Word32 ReadSize)
{
    Word32 Offset;
    Word32 Remaining;
    Word32 Avail;
    Word32 Chunk;

    if (Input) {
        Input->LastOffset += Input->LastLength;
        Offset = Input->LastTaken + Input->LastLength;
        Input->CurrentIndex = ((Offset >> Input->ChunkShift) + Input->CurrentIndex) & Input->ChunkCountMask;
        Input->LastTaken = Offset & Input->ChunkSizeMask;
        Input->LastLength = 0;
        Chunk = Input->EndIndex;
        if (Chunk < Input->CurrentIndex)
            Chunk = Input->ChunkCount;
        Chunk -= Input->CurrentIndex;
        Avail = (Chunk << Input->ChunkShift) - Input->LastTaken;
        Remaining = Input->FileSize - Input->LastOffset;
        if (Avail > Remaining)
            Avail = Remaining;
        if (ReadSize > Avail)
            ReadSize = Avail;
        Input->LastLength = ReadSize;
        if (ReadSizeOut)
            *ReadSizeOut = ReadSize;
        if (ReadSize)
            return Input->StreamBuffer + ((Input->CurrentIndex << Input->ChunkShift) + Input->LastTaken);
    }
    if (ReadSizeOut)
        *ReadSizeOut = 0;
    return 0;
}

#ifdef __cplusplus
}
#endif
