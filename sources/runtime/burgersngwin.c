// COMPILE: -opt level=4,intrinsics,noieeefp -inline auto -align 4 -Cpp_exceptions off -proc pentium4 -lang c++ -bool off -str pool
// COMPILE-WHY: BurgerLib's line
/* BurgerLib SnSngWin32: a polled task decodes the song into a ring the DirectSound buffer plays */

#include "burgertypes.h"
#include "burger.h"
#include "burgerplat.h"
#include "burgerdsound.h"
#include "win32.h"

#ifdef __cplusplus
extern "C" {
#endif

#define kChunkSize          4096                 /* one ring chunk, and one DirectSound lock */
#define kChunkShift         12
#define kChunkCount         32
#define kChunkMask          (kChunkCount - 1)
#define kRingSize           (kChunkSize * kChunkCount)
#define kPrimeChunks        16                   /* decoded before the buffer starts */
#define kHeaderSize         4096
#define kDecodesPerPoll     16

#define kMusicStateIdle     0                    /* DigitalMusic_t.State */
#define kMusicStateHeader   1
#define kMusicStatePlaying  2
#define kMusicStateFailed        3

typedef struct DigitalMusic_t {
    DigitalMusicReadState_t ReadState;
    IDirectSoundBuffer *SongSampleHandle;
    Word32 CurrentIndex;                         /* the next chunk to hand DirectSound */
    Word32 EndIndex;                             /* the chunk being decoded into */
    struct ReadFileStream_t *FileStreamPtr;
    Word8 *FileBuffer;                           /* the decoded ring */
    Word32 WorkOffset;                           /* within EndIndex */
    Word32 State;
    Word32 FirstTime;
} DigitalMusic_t;

static DigitalMusic_t MyState;                   /* 0x0086d230 */
Word BurgerLastSong;                             /* 0x00870db8 */
Word SoundLoopFlag;                              /* 0x00870934 */
Word BurgerSongLoops;                            /* 0x008700d8 */
Word32 BurgerSongFreq;                           /* 0x00870974 */

/* copies decoded chunks into the playing buffer */
// FUNCTION: EVNOVA 0x00533c30
static void DigitalMusicSoundProc(DigitalMusic_t *Input)
{
    IDirectSoundBuffer *Buffer;
    Word32 Chunk;
    Word32 Offset;
    Word32 PlayCursor;
    Word32 WriteCursor;
    Word32 PlayingChunk;
    void *Ptr2;
    ULong Len2;
    void *Ptr1;
    ULong Len1;
    Word8 *Src;

    Buffer = MyState.SongSampleHandle;
    Input = &MyState;
    if (Buffer) {
        if (Input->FirstTime) {
            if (Input->EndIndex < kPrimeChunks)
                return;
            if (IDirectSoundBuffer_Lock(Buffer, 0, kPrimeChunks * kChunkSize, &Ptr1, &Len1,
                    &Ptr2, &Len2, 0) == 0) {
                Src = Input->FileBuffer;
                memcpy(Ptr1, Src, Len1);
                if (Ptr2 && Len2)
                    memcpy(Ptr2, Src + Len1, Len2);
                IDirectSoundBuffer_Unlock(Buffer, Ptr1, Len1, Ptr2, Len2);
            }
            Input->CurrentIndex = kPrimeChunks;
            IDirectSoundBuffer_SetVolume(Buffer, Win95DirectSoundVolumes[MusicVolume]);
            IDirectSoundBuffer_SetFrequency(Buffer, BurgerSongFreq);
            IDirectSoundBuffer_Play(Buffer, 0, 0, DSBPLAY_LOOPING);
            Input->FirstTime = 0;
        }
        Chunk = Input->CurrentIndex;
        if (Chunk != Input->EndIndex &&
            IDirectSoundBuffer_GetCurrentPosition(Buffer, &PlayCursor, &WriteCursor) == 0) {
            PlayingChunk = PlayCursor >> kChunkShift;
            if (PlayingChunk != Chunk) {
                do {
                    Offset = Chunk << kChunkShift;
                    Src = Input->FileBuffer + Offset;
                    if (IDirectSoundBuffer_Lock(Buffer, Offset, kChunkSize, &Ptr1, &Len1,
                            &Ptr2, &Len2, 0) == 0) {
                        memcpy(Ptr1, Src, Len1);
                        if (Ptr2 && Len2)
                            memcpy(Ptr2, Src + Len1, Len2);
                        IDirectSoundBuffer_Unlock(Buffer, Ptr1, Len1, Ptr2, Len2);
                    }
                    Chunk = (Chunk + 1) & kChunkMask;
                } while (Chunk != PlayingChunk && Chunk != Input->EndIndex);
                Input->CurrentIndex = Chunk;
            }
        }
    }
}

// FUNCTION: EVNOVA 0x00533f10
static Word32 DigitalMusicReadProc(void *Data, Word8 *Buffer, Word32 Length)
{
    DigitalMusic_t *Input;
    Word8 *Source;
    Word32 Got;

    Input = (DigitalMusic_t *)Data;
    Source = ReadFileStreamGetData(Input->FileStreamPtr, &Got, Length);
    if (Source) {
        memcpy(Buffer, Source, Got);
        return Got;
    }
    if (ReadFileStreamActive(Input->FileStreamPtr))
        return 0;
    Source = ReadFileStreamGetData(Input->FileStreamPtr, &Got, Length);
    if (Source) {
        memcpy(Buffer, Source, Got);
        return Got;
    }
    return -1;
}

/* polled from the keyboard routine list while a song plays */
// FUNCTION: EVNOVA 0x00534010
static void DigitalMusicForegroundTask(void *Data)
{
    Word8 *Header;
    DigitalMusic_t *Input;
    Word32 Got;
    Word Room;
    Word8 *Dest;
    int32_t Result;
    Word32 Offset;
    Word Count;
    Word Temp;
    RawSound_t Desc;
    DSBUFFERDESC BufferDesc;
    WAVEFORMATEX Format;

    Input = (DigitalMusic_t *)Data;
    if (Input->State == kMusicStateHeader) {
        Header = ReadFileStreamGetData(Input->FileStreamPtr, &Got, kHeaderSize);
        if (Header && Got == kHeaderSize &&
            ParseSoundFileImage(&Desc, Header, kHeaderSize) == 0) {
            FastMemSet(&Format, 0, sizeof(WAVEFORMATEX));
            Format.wFormatTag = WAVE_FORMAT_PCM;
            Temp = 1;
            if (Desc.DataType & SOUNDTYPESTEREO)
                Temp++;
            Format.nChannels = Temp;
            Format.nSamplesPerSec = Desc.SampleRate;
            BurgerSongFreq = Desc.SampleRate;
            Result = DigitalMusicReadStateInit(&Input->ReadState, &Desc, Header, kRingSize,
                DigitalMusicReadProc, Input);
            switch (Result) {
            default:
                Format.wBitsPerSample = 8;
                break;
            case SOUNDTYPELSHORT:
            case SOUNDTYPEBSHORT:
                Format.wBitsPerSample = 16;
                break;
            }
            Format.nBlockAlign = (Format.wBitsPerSample / 8) * Format.nChannels;
            Format.cbSize = 0;
            Format.nAvgBytesPerSec = Format.nBlockAlign * Format.nSamplesPerSec;
            ReadFileStreamStop(Input->FileStreamPtr);
            ReadFileStreamStart(Input->FileStreamPtr, Input->ReadState.FileOffset);
            FastMemSet(&BufferDesc, 0, sizeof(DSBUFFERDESC));
            BufferDesc.dwSize = sizeof(DSBUFFERDESC);
            BufferDesc.dwFlags = DSBCAPS_GETCURRENTPOSITION2 | DSBCAPS_CTRLVOLUME |
                DSBCAPS_CTRLPAN | DSBCAPS_CTRLFREQUENCY | DSBCAPS_LOCSOFTWARE | DSBCAPS_STATIC;
            BufferDesc.dwBufferBytes = kRingSize;
            BufferDesc.lpwfxFormat = &Format;
            if (MyDirectSoundDevice == 0 ||
                IDirectSound_CreateSoundBuffer(MyDirectSoundDevice, &BufferDesc,
                    &Input->SongSampleHandle, 0) != 0) {
                Input->State = kMusicStateFailed;
                return;
            }
            Input->FirstTime = 1;
            DigitalMusicReset(&Input->ReadState);
            Input->State = kMusicStatePlaying;
            IDirectSoundBuffer_SetVolume(Input->SongSampleHandle,
                Win95DirectSoundVolumes[MusicVolume]);
            Input->WorkOffset = 0;
            Input->CurrentIndex = 0;
            Input->EndIndex = 0;
        }
    }
    if (Input->State == kMusicStatePlaying) {
        Count = kDecodesPerPoll;
        do {
            Temp = (Input->EndIndex + 1) & kChunkMask;
            if (Temp == Input->CurrentIndex)
                break;
            Offset = Input->WorkOffset;
            Room = kChunkSize - Offset;
            Dest = Input->FileBuffer + ((Input->EndIndex << kChunkShift) + Offset);
            Result = DigitalMusicDecode(&Input->ReadState, Dest, Room);
            if (Result == 0)
                break;
            if (Result == -1) {
                if (BurgerSongLoops) {
                    ReadFileStreamStop(Input->FileStreamPtr);
                    ReadFileStreamStart(Input->FileStreamPtr, Input->ReadState.FileOffset);
                    DigitalMusicReset(&Input->ReadState);
                } else {
                    FastMemSet(Dest, DigitalMusicGetSilenceVal(Input->ReadState.DataType), Room);
                    BurgerLastSong = -1;
                    Input->State = kMusicStateIdle;
                    break;
                }
            } else if (Result != Room) {
                Input->WorkOffset += Result;
            } else {
                Input->EndIndex = Temp;
                Input->WorkOffset = 0;
            }
        } while (--Count);
    }
    DigitalMusicSoundProc(Input);
}

static void DigitalMusicStop(void)
{
    DigitalMusic_t *Input;

    Input = &MyState;
    KeyboardRemoveRoutine(DigitalMusicForegroundTask, &MyState);
    if (MyState.SongSampleHandle) {
        IDirectSoundBuffer_Stop(Input->SongSampleHandle);
        IDirectSoundBuffer_Release(Input->SongSampleHandle);
        Input->SongSampleHandle = 0;
    }
    ReadFileStreamDelete(Input->FileStreamPtr);
    Input->FileStreamPtr = 0;
    DigitalMusicReadStateDestroy(&Input->ReadState);
    if (Input->FileBuffer) {
        DeallocAPointer(Input->FileBuffer);
        Input->FileBuffer = 0;
    }
    BurgerLastSong = 0;
}

// FUNCTION: EVNOVA 0x00534380
void DigitalMusicPlay(Word SongNum)
{
    DigitalMusic_t *Input;
    Word8 *Samples;

    if (SongNum != BurgerLastSong) {
        Input = &MyState;
        DigitalMusicStop();
        if (MyDirectSoundDevice == 0 || (SystemState & MusicActive) == 0)
            SongNum = 0;
        BurgerLastSong = SongNum;
        if (SongNum) {
            Input->FileStreamPtr = ReadFileStreamNew(DigitalMusicNameCallback(SongNum),
                kChunkCount, kChunkSize);
            if (Input->FileStreamPtr) {
                ReadFileStreamStart(Input->FileStreamPtr, 0);
                Samples = (Word8 *)AllocAPointerClear(kRingSize);
                if (Samples) {
                    Input->FileBuffer = Samples;
                    BurgerSongLoops = SoundLoopFlag;
                    KeyboardAddRoutine(DigitalMusicForegroundTask, Input);
                    Input->State = kMusicStateHeader;
                    SoundLoopFlag = 0;
                    return;
                }
                ReadFileStreamDelete(Input->FileStreamPtr);
                Input->FileStreamPtr = 0;
            }
        }
    }
    SoundLoopFlag = 0;
}

#ifdef __cplusplus
}
#endif
