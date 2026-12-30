// COMPILE: -opt level=4,intrinsics,noieeefp -inline auto -align 4 -Cpp_exceptions off -proc pentium4 -lang c++ -bool off -str pool
// COMPILE-WHY: BurgerLib's line
/* BurgerLib MMMemoryManager, the handle-based memory manager */

#include "burgertypes.h"
#include "burger.h"
#include "win32.h"

#ifdef __cplusplus
extern "C" {
#endif

/* a Handle points at one of these, the master pointer first; on the free list Flags holds the used handle before the range */
typedef struct MyHandle {
    void *MemPtr;
    Word32 Length;
    Word32 Flags;
    struct MyHandle *NextHandle;
    struct MyHandle *PrevHandle;
    struct MyHandle *NextPurge;
    struct MyHandle *PrevPurge;
} MyHandle;

#define kMemoryIDReserved 0xFFFE0000UL           /* the ID in the high half of Flags */
#define kMemoryIDUnused   0xABCD0000UL
#define kAlignMask      15
#define kHandleChunk    500                      /* records per MakeNewHandles block */
#define kMinSuperChunk  0x10000
#define kSearchGranule  1024
#define kPointerHandle  -4                       /* in pointers: AllocAPointer's handle, 16 bytes back */
#define kPointerHeader  0x10
#define MMStageCompact  0
#define MMStagePurge    1

extern MyHandle UsedHand2;
extern MyHandle PurgeHands;
extern MyHandle FreeMemHands;
extern MyHandle PurgeHandleFiFo;

Word32 MaxMemSize = 0x400000;                    /* 0x00576c50 */
Word32 MinReserveSize = 0x10000;                 /* 0x00576c54 */
Word MinHandles = kHandleChunk;                  /* 0x00576c58 */
MyHandle UsedHand1 = {0, 0, kMemoryIDReserved | HANDLELOCK | HANDLEFIXED,
    &UsedHand2, &UsedHand2, 0, 0};               /* 0x00576c5c */
MyHandle UsedHand2 = {0, 0, kMemoryIDReserved | HANDLELOCK | HANDLEFIXED,
    &UsedHand1, &UsedHand1, 0, 0};               /* 0x00576c78 */
MyHandle PurgeHands = {0, 0, kMemoryIDReserved, &PurgeHands, &PurgeHands, 0, 0};
MyHandle FreeMemHands = {0, 0, kMemoryIDReserved, &FreeMemHands, &FreeMemHands, 0, 0};
MyHandle PurgeHandleFiFo = {0, 0, kMemoryIDReserved, &PurgeHandleFiFo, &PurgeHandleFiFo,
    &PurgeHandleFiFo, &PurgeHandleFiFo};         /* 0x00576ccc */

/* the debug table: which file and line allocated a handle */
typedef struct DebugMe_t {
    Handle Owner;
    Word32 Line;                                 /* high bit: a pointer; else a handle */
    const char *File;
} DebugMe_t;

static Word DebugRecurse;                        /* 0x00865ab8 */
static Word DebugCount;
static Word DebugMaxCount;
static DebugMe_t **DebugMeHand;
static Word32 AllocatedMemSize;                  /* 0x00865ac8 */
#if NOVA_VER <= 10006
MyHandle *FreeHands;
Word8 *MemoryBlockList;
#else
static MyHandle *FreeHands;                      /* 0x00865acc */
static Word8 *MemoryBlockList;                   /* 0x00865ad0 */
#endif
MemPurgeProcPtr MemPurgeCallBack;                /* 0x00870164 */

static void *FooAlloc(Word32 size)
{
    void *block;

    block = GlobalAlloc(GMEM_NOT_BANKED, size);
    if (block != 0)
        VirtualLock(block, size);
    return block;
}

static void FooFree(void *block)
{
    Word32 length;

    if ((Word32)block != 0) {
        length = GlobalSize(block);
        VirtualUnlock(block, length);
        GlobalFree(block);
    }
}

/* FooFree written again; InitMemory's search uses this one */
static void FooFreeNonNull(void *block)
{
    Word32 length;

    if (block != 0) {
        length = GlobalSize(block);
        VirtualUnlock(block, length);
        GlobalFree(block);
    }
}

// FUNCTION: EVNOVA 0x004d7c80
void DeInitMemory(void)
{
    void *block;
    void *next;

    if (UsedHand1.NextHandle == &UsedHand2) {
        block = MemoryBlockList;
        if (block != 0) {
            do {
                next = *(void **)block;
                FooFree(block);
                block = next;
            } while (block != 0);
            MemoryBlockList = 0;
        }
    }
}

/* returns the first new record; the rest go onto the free record list */
// FUNCTION: EVNOVA 0x004d7d00
static MyHandle *MakeNewHandles(void)
{
    Word8 *block;
    MyHandle *handle;
    MyHandle *next;
    Word i;

    block = (Word8 *)FooAlloc(sizeof(MyHandle) * kHandleChunk + sizeof(Word8 *));
    if (block != 0) {
        *(Word8 **)block = MemoryBlockList;
        handle = (MyHandle *)(block + sizeof(Word8 *));
        MemoryBlockList = block;
        MinHandles += kHandleChunk;
        i = kHandleChunk - 1;
        next = 0;
        handle += kHandleChunk - 1;
        do {
            handle->Flags = kMemoryIDUnused;
            handle->NextHandle = next;
            next = handle;
            --handle;
        } while (--i);
        FreeHands = next;
        return handle;
    }
    Fatal("Out of malloc memory for Handles!\n");
    return 0;
}

/* the free list is kept in address order; ranges that touch are merged */
// FUNCTION: EVNOVA 0x004d7da0
static void ReleaseMemRange(void *MemPtr, Word32 Length, MyHandle *Parent)
{
    MyHandle *Next;
    MyHandle *Prev;
    MyHandle *New;
    Word8 *End;

    Length = (Length + kAlignMask) & ~kAlignMask;
    Next = &FreeMemHands;
    Prev = FreeMemHands.PrevHandle;
    if (Prev != Next) {
        do {
            if (MemPtr >= Prev->MemPtr)
                break;
            Prev = Prev->PrevHandle;
        } while (Prev != Next);
        Next = Prev->NextHandle;
        End = (Word8 *)Prev->MemPtr;
        End += Prev->Length;
        if (End == MemPtr) {
            Prev->Flags = (Word32)Parent;
            Prev->Length += Length;
            if (Next != &FreeMemHands) {
                End += Length;
                if (End == Next->MemPtr) {
                    Prev->Length += Next->Length;
                    Prev->NextHandle = Next->NextHandle;
                    Next->NextHandle->PrevHandle = Prev;
                    Next->Flags = kMemoryIDUnused;
                    Next->NextHandle = FreeHands;
                    FreeHands = Next;
                }
            }
            return;
        }
        End = (Word8 *)MemPtr;
        End += Length;
        if (End == Next->MemPtr) {
            Next->Flags = (Word32)Parent;
            Next->Length += Length;
            Next->MemPtr = MemPtr;
            return;
        }
        New = FreeHands;
        if (New == 0)
            New = MakeNewHandles();
        else
            FreeHands = New->NextHandle;
        New->MemPtr = MemPtr;
        New->Length = Length;
        New->Flags = (Word32)Parent;
        New->NextHandle = Next;
        New->PrevHandle = Prev;
        New->NextPurge = 0;
        New->PrevPurge = 0;
        Prev->NextHandle = New;
        Next->PrevHandle = New;
        return;
    }
    New = FreeHands;
    if (New == 0)
        New = MakeNewHandles();
    else
        FreeHands = New->NextHandle;
    New->MemPtr = MemPtr;
    New->Length = Length;
    New->Flags = (Word32)Parent;
    New->NextHandle = Next;
    New->PrevHandle = Next;
    New->NextPurge = 0;
    New->PrevPurge = 0;
    Next->NextHandle = New;
    Next->PrevHandle = New;
}

/* the heap is one chunk: MaxMemSize, or the largest the OS will give */
// FUNCTION: EVNOVA 0x004d7f20
void InitMemory(void)
{
    Word32 swing;
    Word32 tryme;
    Word8 *reserve;
    Word8 *start;
    Word32 size;
    Word32 misalign;
    Word32 handleSize;
    MyHandle *handle;
    Word i;
    MyHandle *next;

    AllocatedMemSize = 0;
    if (MemoryBlockList != 0) {
        NonFatal("Memory Manager already started!\n");
        return;
    }
    reserve = (Word8 *)FooAlloc(MinReserveSize);
    if (reserve == 0)
        Fatal("Can't allocate minimum OS memory chunk\n");
    size = MaxMemSize;
    MemoryBlockList = (Word8 *)FooAlloc(size);
    if (MemoryBlockList == 0) {
        swing = MaxMemSize >> 1;
        size = 0;
        do {
            tryme = size + swing;
            MemoryBlockList = (Word8 *)FooAlloc(tryme);
            if (MemoryBlockList != 0) {
                FooFreeNonNull(MemoryBlockList);
                size = tryme;
            } else {
                MaxMemSize = tryme;
            }
            swing = (MaxMemSize - size) >> 1;
        } while (swing >= kSearchGranule);
        MemoryBlockList = (Word8 *)FooAlloc(size);
    }
    FooFree(reserve);
    if (MemoryBlockList == 0)
        Fatal("Can't allocate super chunk\n");
    atexit(DeInitMemory);
    if (size < kMinSuperChunk)
        Fatal("Super chunk is less than 64K bytes\n");
    *(Word8 **)MemoryBlockList = 0;
    size -= sizeof(Word8 *);
    start = MemoryBlockList + sizeof(Word8 *);
    misalign = (Word32)start & kAlignMask;
    if (misalign != 0) {
        size -= misalign;
        misalign = (kAlignMask + 1) - misalign;
        start += misalign;
    }
    size &= ~kAlignMask;
    MaxMemSize = size;
    handleSize = MinHandles * sizeof(MyHandle);
    if (handleSize >= size)
        Fatal("Can't allocate default handle array\n");
    next = 0;
    i = MinHandles;
    handle = (MyHandle *)start;
    handle += i - 1;
    do {
        handle->Flags = kMemoryIDUnused;
        handle->NextHandle = next;
        next = handle;
        --handle;
    } while (--i);
    FreeHands = next;
    handle += MinHandles + 1;
    size -= handleSize;
    UsedHand1.MemPtr = 0;
    UsedHand1.Length = (Word32)handle;
    UsedHand1.NextHandle = &UsedHand2;
    UsedHand1.PrevHandle = &UsedHand2;
    UsedHand2.MemPtr = (Word8 *)handle + size;
    UsedHand2.Length = 0xFFFFFFFFUL - (Word32)UsedHand2.MemPtr;
    UsedHand2.NextHandle = &UsedHand1;
    UsedHand2.PrevHandle = &UsedHand1;
    PurgeHands.NextHandle = &PurgeHands;
    PurgeHands.PrevHandle = &PurgeHands;
    FreeMemHands.NextHandle = &FreeMemHands;
    FreeMemHands.PrevHandle = &FreeMemHands;
    PurgeHandleFiFo.NextHandle = &PurgeHandleFiFo;
    PurgeHandleFiFo.PrevHandle = &PurgeHandleFiFo;
    PurgeHandleFiFo.NextPurge = &PurgeHandleFiFo;
    PurgeHandleFiFo.PrevPurge = &PurgeHandleFiFo;
    ReleaseMemRange(handle, size, &UsedHand1);
}

/* takes a range off the start or the end of the free range that holds it */
static inline void GrabMemRange(void *MemPtr, Word32 Length, MyHandle *Parent, MyHandle *Scan)
{
    Word8 *Chunk;
    MyHandle *Prev;
    MyHandle *Next;

    Length = (Length + kAlignMask) & ~kAlignMask;
    if (!Scan) {
        Scan = FreeMemHands.NextHandle;
        for (;;) {
            if (MemPtr >= Scan->MemPtr) {
                Chunk = (Word8 *)Scan->MemPtr;
                Chunk += Scan->Length;
                if (MemPtr < Chunk)
                    break;
            }
            Scan = Scan->NextHandle;
            if (Scan == &FreeMemHands) {
                Fatal("Requested memory range to free is not in the free list\n");
                break;
            }
        }
    }
    Scan->Flags = (Word32)Parent;
    if (Scan->MemPtr == MemPtr) {
        if (Scan->Length == Length) {
            Prev = Scan->PrevHandle;
            Next = Scan->NextHandle;
            Next->PrevHandle = Prev;
            Prev->NextHandle = Next;
            Scan->Flags = kMemoryIDUnused;
            Scan->NextHandle = FreeHands;
            FreeHands = Scan;
            return;
        }
        Scan->Length -= Length;
        Scan->MemPtr = (Word8 *)MemPtr + Length;
        return;
    }
    Scan->Flags = (Word32)Parent;
    Scan->Length = (Word8 *)MemPtr - Scan->MemPtr;
}

/* fixed memory from the top of the heap, movable from the bottom; before InitMemory straight from the OS */
// FUNCTION: EVNOVA 0x004d82d0
void **AllocAHandle2(Word32 MemSize, Word Flag)
{
    MyHandle *NewHand;
    MyHandle *Scan;
    MyHandle *Parent;
    MyHandle *Next;
    Word Stage;

    if (MemSize != 0) {
        if (MemoryBlockList != 0) {
            NewHand = FreeHands;
            if (NewHand == 0) {
                NewHand = MakeNewHandles();
                if (NewHand == 0)
                    return 0;
            } else {
                FreeHands = NewHand->NextHandle;
            }
            NewHand->NextPurge = 0;
            NewHand->PrevPurge = 0;
            NewHand->Length = MemSize;
            NewHand->Flags = Flag & ~HANDLEMALLOC;
            Stage = 0;
            MemSize = (MemSize + kAlignMask) & ~kAlignMask;
            if (Flag & HANDLEFIXED) {
                for (;;) {
                    Scan = FreeMemHands.PrevHandle;
                    while (Scan != &FreeMemHands) {
                        if (Scan->Length >= MemSize) {
                            Parent = (MyHandle *)Scan->Flags;
                            Next = Parent->NextHandle;
                            NewHand->PrevHandle = Parent;
                            NewHand->NextHandle = Next;
                            Parent->NextHandle = NewHand;
                            Next->PrevHandle = NewHand;
                            NewHand->MemPtr = (Word8 *)Scan->MemPtr + (Scan->Length - MemSize);
                            GrabMemRange(NewHand->MemPtr, MemSize, Parent, Scan);
                            AllocatedMemSize += NewHand->Length;
                            return (void **)NewHand;
                        }
                        Scan = Scan->PrevHandle;
                    }
                    if (Stage & 1) {
                        if (!PurgeHandles(MemSize))
                            break;
                    } else {
                        CompactHandles();
                    }
                    ++Stage;
                }
            } else {
                for (;;) {
                    Scan = FreeMemHands.NextHandle;
                    while (Scan != &FreeMemHands) {
                        if (Scan->Length >= MemSize) {
                            Parent = (MyHandle *)Scan->Flags;
                            Next = Parent->NextHandle;
                            NewHand->PrevHandle = Parent;
                            NewHand->NextHandle = Next;
                            Parent->NextHandle = NewHand;
                            Next->PrevHandle = NewHand;
                            NewHand->MemPtr = Scan->MemPtr;
                            GrabMemRange(Scan->MemPtr, MemSize, NewHand, Scan);
                            AllocatedMemSize += NewHand->Length;
                            return (void **)NewHand;
                        }
                        Scan = Scan->NextHandle;
                    }
                    if (!PurgeHandles(MemSize)) {
                        if (Stage)
                            break;
                        CompactHandles();
                        Stage = 1;
                    }
                }
            }
            NewHand->Flags = kMemoryIDUnused;
            NewHand->NextHandle = FreeHands;
            FreeHands = NewHand;
            if (BombFlag)
                DumpHandles();
OutOfMemory:
            NonFatal("Out of memory, I need %ld bytes\n", MemSize);
            return 0;
        }
        NewHand = (MyHandle *)FooAlloc(MemSize + sizeof(MyHandle));
        if (NewHand == 0)
            goto OutOfMemory;
        AllocatedMemSize += MemSize;
        NewHand->Length = MemSize;
        NewHand->Flags = Flag | HANDLEMALLOC;
        NewHand->PrevHandle = 0;
        NewHand->NextHandle = 0;
        NewHand->NextPurge = 0;
        NewHand->PrevPurge = 0;
        NewHand->MemPtr = NewHand + 1;
        return (void **)NewHand;
    }
    return 0;
}

/* the handle's address stands in the block's first word, 16 bytes before the caller's memory */
// FUNCTION: EVNOVA 0x004d86d0
void *AllocAPointer(Word32 MemSize)
{
    void **handle;
    void **block;

    if (MemSize != 0) {
        handle = AllocAHandle2(MemSize + kPointerHeader, HANDLEFIXED);
        if (handle != 0) {
            block = (void **)*handle;
            *block = handle;
            return (char *)block + kPointerHeader;
        }
    }
    return 0;
}

// FUNCTION: EVNOVA 0x004d8710
void DeallocAHandle(void *MemHandle)
{
    MyHandle *h;
    MyHandle *Next;
    MyHandle *Prev;

    h = (MyHandle *)MemHandle;
    if (h != 0) {
        AllocatedMemSize -= h->Length;
        if (!(h->Flags & HANDLEMALLOC)) {
            if (MemoryBlockList != 0) {
                Next = h->NextPurge;
                if (Next != 0) {
                    Prev = h->PrevPurge;
                    Prev->NextPurge = Next;
                    Next->PrevPurge = Prev;
                }
                Next = h->NextHandle;
                Prev = h->PrevHandle;
                Prev->NextHandle = Next;
                Next->PrevHandle = Prev;
                if (h->MemPtr != 0)
                    ReleaseMemRange(h->MemPtr, h->Length, Prev);
                h->Flags = kMemoryIDUnused;
                h->NextHandle = FreeHands;
                FreeHands = h;
            }
            return;
        }
        FooFree(h);
    }
}

// FUNCTION: EVNOVA 0x004d87d0
void DeallocAPointer(void *MemPtr)
{
    if (MemPtr != 0)
        DeallocAHandle(((void **)MemPtr)[kPointerHandle]);
}

// FUNCTION: EVNOVA 0x004d87f0
void *ResizeAPointer(void *Mem, uint32_t Size)
{
    void **block;

    if (Mem == 0) {
        if (Size != 0)
            return AllocAPointer(Size);
        return 0;
    }
    if (Size == 0) {
        DeallocAPointer(Mem);
        return 0;
    }
    Mem = ResizeAHandle((Handle)((void **)Mem)[kPointerHandle], Size + kPointerHeader);
    if (Mem != 0) {
        block = *(void ***)Mem;
        *block = Mem;
        return (char *)block + kPointerHeader;
    }
    return 0;
}

/* a grown block goes into the old record, so the caller's handle stays valid */
// FUNCTION: EVNOVA 0x004d8890
Handle ResizeAHandle(Handle Mem, uint32_t Size)
{
    MyHandle *OldHand;
    MyHandle *NewHand;
    MyHandle *Scan;
    MyHandle *Next;
    MyHandle *Prev;
    MyHandle *FreeNext;
    Word32 OldSize;
    Word8 *Start;

    OldHand = (MyHandle *)Mem;
    if (OldHand == 0) {
        if (Size != 0)
            return (Handle)AllocAHandle2(Size, 0);
        return 0;
    }
    if (Size == 0) {
        DeallocAHandle(OldHand);
        return 0;
    }
    OldSize = OldHand->Length;
    if (Size == OldSize)
        return (Handle)OldHand;
    if (Size < OldSize && !(OldHand->Flags & HANDLEMALLOC)) {
        OldHand->Length = Size;
        Size = (Size + kAlignMask) & ~kAlignMask;
        OldSize = (OldSize + kAlignMask) & ~kAlignMask;
        OldSize -= Size;
        if (OldSize != 0) {
            Start = (Word8 *)OldHand->MemPtr;
            Start += Size;
            ReleaseMemRange(Start, OldSize, OldHand);
        }
        return (Handle)OldHand;
    }
    NewHand = (MyHandle *)AllocAHandle2(Size, OldHand->Flags);
    if (NewHand != 0) {
        if (Size < OldSize)
            OldSize = Size;
        memcpy(NewHand->MemPtr, OldHand->MemPtr, OldSize);
    }
    DeallocAHandle(OldHand);
    /* BUG: the old handle is read after it was freed */
    if (NewHand != 0 && !(OldHand->Flags & HANDLEMALLOC) && !(NewHand->Flags & HANDLEMALLOC)) {
        FreeNext = OldHand->NextHandle;
        OldHand->MemPtr = NewHand->MemPtr;
        OldHand->Length = NewHand->Length;
        OldHand->Flags = NewHand->Flags;
        Next = NewHand->NextHandle;
        Prev = NewHand->PrevHandle;
        OldHand->NextHandle = Next;
        OldHand->PrevHandle = Prev;
        if (Next != 0)
            Next->PrevHandle = OldHand;
        if (Prev != 0)
            Prev->NextHandle = OldHand;
        Next = NewHand->NextPurge;
        if (Next != 0) {
            Prev = NewHand->PrevPurge;
            Next->PrevPurge = Prev;
            Prev->NextPurge = Next;
            NewHand->NextPurge = 0;
            NewHand->PrevPurge = 0;
            OldHand->PrevPurge = &PurgeHandleFiFo;
            OldHand->NextPurge = PurgeHandleFiFo.NextPurge;
            PurgeHandleFiFo.NextPurge->PrevPurge = OldHand;
            PurgeHandleFiFo.NextPurge = OldHand;
        } else {
            OldHand->NextPurge = 0;
            OldHand->PrevPurge = 0;
        }
        Scan = FreeMemHands.PrevHandle;
        while (Scan != &FreeMemHands) {
            if (Scan->Flags == (Word32)NewHand)
                Scan->Flags = (Word32)OldHand;
            Scan = Scan->PrevHandle;
        }
        NewHand->Flags = kMemoryIDUnused;
        NewHand->NextHandle = FreeNext;
        NewHand->PrevHandle = 0;
        FreeHands = NewHand;
        NewHand = OldHand;
    }
    return (Handle)NewHand;
}

/* the used handle whose block holds the address */
Handle FindAHandle(void *MemPtr)
{
    MyHandle *Scan;

    Scan = UsedHand1.NextHandle;
    while (Scan != &UsedHand2) {
        if ((Word32)MemPtr < (Word32)Scan->MemPtr)
            break;
        if ((Word32)MemPtr < (Word32)Scan->MemPtr + Scan->Length)
            return (Handle)Scan;
        Scan = Scan->NextHandle;
    }
    NonFatal("Can't find handle\n");
    return 0;
}

// FUNCTION: EVNOVA 0x004d8ae0
uint32_t GetAHandleSize(Handle MemHandle)
{
    if (MemHandle != 0)
        return ((MyHandle *)MemHandle)->Length;
    return 0;
}

// FUNCTION: EVNOVA 0x004d8b00
uint32_t GetAPointerSize(void *MemPtr)
{
    if (MemPtr != 0)
        return ((MyHandle **)MemPtr)[kPointerHandle]->Length;
    return 0;
}

/* the free list plus every unlocked purgeable handle */
// FUNCTION: EVNOVA 0x004d8b20
Word32 GetTotalFreeMem(void)
{
    Word32 Free;
    MyHandle *Scan;
    Word32 Temp;

    Free = 0;
    Scan = FreeMemHands.NextHandle;
    if (Scan != &FreeMemHands) {
        do {
            Free += Scan->Length;
            Scan = Scan->NextHandle;
        } while (Scan != &FreeMemHands);
    }
    Scan = UsedHand1.NextHandle;
    if (Scan != &UsedHand2) {
        do {
            if (!(Scan->Flags & HANDLELOCK) && Scan->NextPurge != 0) {
                Temp = Scan->Length;
                Temp = (Temp + kAlignMask) & ~kAlignMask;
                Free += Temp;
            }
            Scan = Scan->NextHandle;
        } while (Scan != &UsedHand2);
    }
    return Free;
}

// FUNCTION: EVNOVA 0x004d8b80
char *LockAHandle(Handle MemHandle)
{
    if (MemHandle != 0) {
        ((MyHandle *)MemHandle)->Flags |= HANDLELOCK;
        return *MemHandle;
    }
    return 0;
}

// FUNCTION: EVNOVA 0x004d8ba0
void UnlockAHandle(Handle MemHandle)
{
    if (MemHandle != 0)
        ((MyHandle *)MemHandle)->Flags &= ~HANDLELOCK;
}

/* move a handle to the head of the purge list, or off it */
// FUNCTION: EVNOVA 0x004d8bb0
void SetHandlePurgeFlag(void **MemHandle, Word Flag)
{
    MyHandle *h;

    h = (MyHandle *)MemHandle;
    if (!(h->Flags & HANDLEMALLOC)) {
        if (h->NextPurge != 0) {
            h->PrevPurge->NextPurge = h->NextPurge;
            h->NextPurge->PrevPurge = h->PrevPurge;
        }
        if (Flag != 0) {
            h->PrevPurge = &PurgeHandleFiFo;
            h->NextPurge = PurgeHandleFiFo.NextPurge;
            PurgeHandleFiFo.NextPurge->PrevPurge = h;
            PurgeHandleFiFo.NextPurge = h;
            return;
        }
        h->NextPurge = 0;
        h->PrevPurge = 0;
    }
}

/* the record stays, on the purged list, its master pointer null */
// FUNCTION: EVNOVA 0x004d8c20
void PurgeAHandle(void *MemHandle)
{
    MyHandle *h;
    MyHandle *Prev;
    MyHandle *Next;

    h = (MyHandle *)MemHandle;
    if (h != 0 && h->MemPtr != 0 && !(h->Flags & HANDLEMALLOC)) {
        if (MemPurgeCallBack != 0)
            MemPurgeCallBack(MMStagePurge);
        h->Flags &= ~HANDLELOCK;
        Next = h->NextPurge;
        if (Next != 0) {
            Prev = h->PrevPurge;
            Next->PrevPurge = Prev;
            Prev->NextPurge = Next;
            h->NextPurge = 0;
            h->PrevPurge = 0;
        }
        Next = h->NextHandle;
        Prev = h->PrevHandle;
        Next->PrevHandle = Prev;
        Prev->NextHandle = Next;
        ReleaseMemRange(h->MemPtr, h->Length, Prev);
        Prev = PurgeHands.NextHandle;
        h->MemPtr = 0;
        h->PrevHandle = &PurgeHands;
        h->NextHandle = Prev;
        Prev->PrevHandle = h;
        PurgeHands.NextHandle = h;
    }
}

/* the oldest first, until MemSize bytes are back */
// FUNCTION: EVNOVA 0x004d8ce0
Word PurgeHandles(Word32 MemSize)
{
    MyHandle *Scan;
    Word Result;
    MyHandle *Prev;
    Word32 Size;

    Result = 0;
    Scan = PurgeHandleFiFo.PrevPurge;
    if (Scan != &PurgeHandleFiFo) {
        do {
            Size = (Scan->Length + kAlignMask) & ~kAlignMask;
            Prev = Scan->PrevPurge;
            PurgeAHandle(Scan);
            Result = 1;
            if (Size >= MemSize)
                return 1;
            MemSize -= Size;
            Scan = Prev;
        } while (Scan != &PurgeHandleFiFo);
    }
    return Result;
}

/* slides every unlocked movable handle down onto the one before it */
// FUNCTION: EVNOVA 0x004d8d60
void CompactHandles(void)
{
    MyHandle *Scan;
    MyHandle *Prev;
    Word8 *StartMem;
    void *OldMem;
    Word Called;
    Word32 Size;

    Scan = UsedHand1.NextHandle;
    if (Scan == &UsedHand2)
        return;
    Called = 1;
    if (MemPurgeCallBack != 0)
        Called = 0;
    do {
        if (!(Scan->Flags & (HANDLELOCK | HANDLEFIXED))) {
            Prev = Scan->PrevHandle;
            StartMem = (Word8 *)Prev->MemPtr + ((Prev->Length + kAlignMask) & ~kAlignMask);
            Size = (Word8 *)Scan->MemPtr - StartMem;
            if (Size != 0) {
                if (!Called) {
                    Called = 1;
                    MemPurgeCallBack(MMStageCompact);
                }
                OldMem = Scan->MemPtr;
                Scan->MemPtr = StartMem;
                ReleaseMemRange(OldMem, Scan->Length, Prev);
                GrabMemRange(StartMem, Scan->Length, Scan, 0);
                memmove(StartMem, OldMem, Scan->Length);
            }
        }
        Scan = Scan->NextHandle;
    } while (Scan != &UsedHand2);
}

/* one line per record from First up to Last */
// FUNCTION: EVNOVA 0x004d8ee0
static void PrintHandles(MyHandle *First, MyHandle *Last, Word NoCheck)
{
    char FooBar[256];
    Word Count;

    Count = 1;
    DebugXString("#     Handle    Addr   Attr  ID    Size     Prev     Next\n");
    if (NoCheck || First != Last) {
        do {
#if NOVA_VER <= 10006
            LongWordToAsciiHex2(Count, &FooBar[0], ASCIINONULL | ASCIILEADINGZEROS | 4);
            FooBar[4] = ' ';
            LongWordToAsciiHex2((Word32)First, &FooBar[5], ASCIINONULL | ASCIILEADINGZEROS | 8);
            FooBar[13] = ' ';
            LongWordToAsciiHex2((Word32)First->MemPtr, &FooBar[14],
                ASCIINONULL | ASCIILEADINGZEROS | 8);
            FooBar[22] = ' ';
            LongWordToAsciiHex2(First->Flags, &FooBar[23], ASCIINONULL | ASCIILEADINGZEROS | 4);
            FooBar[27] = ' ';
            LongWordToAsciiHex2(First->Flags >> 16, &FooBar[28],
                ASCIINONULL | ASCIILEADINGZEROS | 4);
            FooBar[32] = ' ';
            LongWordToAsciiHex2(First->Length, &FooBar[33], ASCIINONULL | ASCIILEADINGZEROS | 8);
            FooBar[41] = ' ';
            LongWordToAsciiHex2((Word32)First->PrevHandle, &FooBar[42],
                ASCIINONULL | ASCIILEADINGZEROS | 8);
            FooBar[50] = ' ';
            LongWordToAsciiHex2((Word32)First->NextHandle, &FooBar[51],
                ASCIINONULL | ASCIILEADINGZEROS | 8);
#else
            ToAsciiHex(&FooBar[0], Count, ASCIINONULL | ASCIILEADINGZEROS | 4);
            FooBar[4] = ' ';
            ToAsciiHex(&FooBar[5], (Word32)First, ASCIINONULL | ASCIILEADINGZEROS | 8);
            FooBar[13] = ' ';
            ToAsciiHex(&FooBar[14], (Word32)First->MemPtr,
                ASCIINONULL | ASCIILEADINGZEROS | 8);
            FooBar[22] = ' ';
            ToAsciiHex(&FooBar[23], First->Flags, ASCIINONULL | ASCIILEADINGZEROS | 4);
            FooBar[27] = ' ';
            ToAsciiHex(&FooBar[28], First->Flags >> 16,
                ASCIINONULL | ASCIILEADINGZEROS | 4);
            FooBar[32] = ' ';
            ToAsciiHex(&FooBar[33], First->Length, ASCIINONULL | ASCIILEADINGZEROS | 8);
            FooBar[41] = ' ';
            ToAsciiHex(&FooBar[42], (Word32)First->PrevHandle,
                ASCIINONULL | ASCIILEADINGZEROS | 8);
            FooBar[50] = ' ';
            ToAsciiHex(&FooBar[51], (Word32)First->NextHandle,
                ASCIINONULL | ASCIILEADINGZEROS | 8);
#endif
            FooBar[59] = '\n';
            FooBar[60] = 0;
            DebugXString(FooBar);
            First = First->NextHandle;
            ++Count;
        } while (First != Last);
    }
}

// FUNCTION: EVNOVA 0x004d9090
void DumpHandles(void)
{
    Word32 Size;

    Size = GetTotalFreeMem();
    DebugXString("Total free mem with purging ");
    DebugXLongWord(Size);
    DebugXString("\nUsed handle list\n");
    PrintHandles(&UsedHand1, &UsedHand1, 1);
    DebugXString("Purged handle list\n");
    PrintHandles(PurgeHands.NextHandle, &PurgeHands, 0);
    DebugXString("Free memory list\n");
    PrintHandles(FreeMemHands.NextHandle, &FreeMemHands, 0);
}

Word DebugRemoveSourceLine(Handle MemHandle, const char *Source, Word LineNum)
{
    DebugMe_t *Entry;
    DebugMe_t *Last;
    Word Count;

    if (DebugRecurse)
        return 0;
    ++DebugRecurse;
    Count = DebugCount;
    if (Count) {
        Entry = &(*DebugMeHand)[Count - 1];
        do {
            if (Entry->Owner == MemHandle) {
                --DebugCount;
                Last = &(*DebugMeHand)[DebugCount];
                Entry->Owner = Last->Owner;
                Entry->File = Last->File;
                Entry->Line = Last->Line;
                if (DebugCount == 0) {
                    DeallocAHandle(DebugMeHand);
                    DebugMeHand = 0;
                    DebugMaxCount = 0;
                }
                --DebugRecurse;
                return 0;
            }
            --Entry;
        } while (--Count);
    }
    NonFatal("Handle %08X was not in the debug list, File: %s, Line %d\n", MemHandle, Source, LineNum);
    --DebugRecurse;
    return 1;
}

void DebugGetSourceLineInfo(Handle MemHandle, const char **Source, Word *Line)
{
    DebugMe_t *Entry;
    Word Count;

    Count = DebugCount;
    if (Count) {
        Entry = *DebugMeHand;
        do {
            if (Entry->Owner == MemHandle) {
                *Source = Entry->File;
                *Line = Entry->Line;
                return;
            }
            ++Entry;
        } while (--Count);
    }
    if (MemHandle != (Handle)DebugMeHand) {
        *Source = 0;
        *Line = 0;
        return;
    }
    *Source = "MMMemoryManager.c";
    *Line = 800;
}

#ifdef __cplusplus
}
#endif
