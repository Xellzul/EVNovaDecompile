// COMPILE: -opt level=2,intrinsics,space -enum min -align 8 -Cpp_exceptions off
// COMPILER: mwccsym2 2.4.7 build 335 + MSL 2001
// COMPILE-WHY: AmbrosiaTools' line
/* memory, and handles (indirects): resized, spliced, packed and unpacked */

#include <stdlib.h>
#include <string.h>
#include "burgertypes.h"
#include "burger.h"
#include "aterrors.h"
#include "burgerplat.h"
#if TARGET_OS_MAC
#include "../mac/at/atplatmac.h"
#else
#include "win32.h"
#endif
#include "atplatform.h"
#include "zlib.h"

#define kFreedFill      ((char)0xf9)             /* what the debug build writes over memory it gives back */

#if NOVA_VER <= 10008
#if !TARGET_OS_MAC

// WIN106: 0x005071f2
AT_FUNC ULong MemoryGetSize(void *p)
{
    int32_t err;
    ULong size;

    err = 0;
    size = 0;
    ASSERT(p != 0);
    ASSERT_STATE(gPlatformOpen);
    ASSERT_STATE_TEXT(!SystemCheckCallback(), "Unsafe operation from interrupt time");
    THROW_IF_AS((size = HeapSize(gProcessHeap, 0, p)) == -1, GetLastError(), kATErrUnexpected);
done:
    return size;
}
#else
#line 36
AT_FUNC ULong MemoryGetSize(void *p)
{
    int32_t err;
    ULong size;

    err = 0;
    size = 0;
    ASSERT(p != 0);


    ASSERT_STATE(gPlatformOpen);
    ASSERT_STATE_TEXT(!SystemCheckCallback(),
                      "Unsafe operation from interrupt time");
    size = GetPtrSize(p);


    THROW_ERR_AS(MemError(), kATErrBadState);
done:
    return size;
}
#endif
#endif

// FUNCTION: EVNOVA 0x004fe1f9
#line 72
AT_FUNC void *MemoryAllocate(ULong size)
{
    int32_t err;
    void *p;

    err = 0;
    p = 0;
    ASSERT_STATE(gPlatformOpen);
    ASSERT_STATE_TEXT(!SystemCheckCallback(),
                      "Unsafe operation from interrupt time");
    ASSERT_STATE_TEXT(!_AtomicCheckCritical(),
                      "Unsafe operation from atomic section");
    ASSERT_STATE_TEXT(!_ThreadCheckCritical(),
                      "Unsafe operation from critical section");
#if TARGET_OS_MAC
    p = NewPtr(size);
#else
    p = HeapAlloc(gProcessHeap, 0, size);
#endif
#line 89
    THROW_IF(p == 0, kATErrNoMemory);
done:
    return p;
}



// FUNCTION: EVNOVA 0x004fe22c
void *MemoryAllocateClear(ULong size)
{
    int32_t err;
    void *p;

    err = 0;
    p = 0;
    ASSERT_STATE(gPlatformOpen);
    ASSERT_STATE_TEXT(!SystemCheckCallback(),
                      "Unsafe operation from interrupt time");
    ASSERT_STATE_TEXT(!_AtomicCheckCritical(),
                      "Unsafe operation from atomic section");
    ASSERT_STATE_TEXT(!_ThreadCheckCritical(),
                      "Unsafe operation from critical section");
#if TARGET_OS_MAC
    THROW_IF((p = NewPtrClear(size)) == 0, kATErrNoMemory);
#else
    THROW_IF((p = HeapAlloc(gProcessHeap, HEAP_ZERO_MEMORY, size)) == 0, kATErrNoMemory);
#endif
done:
    return p;
}

// FUNCTION: EVNOVA 0x004fe25f
#line 109
AT_FUNC void MemoryDeallocate(void *p)
{
    int32_t err;

    err = 0;
    ASSERT_STATE(gPlatformOpen);
    ASSERT_STATE_TEXT(!SystemCheckCallback(),
                      "Unsafe operation from interrupt time");
    ASSERT_STATE_TEXT(!_AtomicCheckCritical(),
                      "Unsafe operation from atomic section");
    ASSERT_STATE_TEXT(!_ThreadCheckCritical(),
                      "Unsafe operation from critical section");


    ASSERT(p != 0);
#if TARGET_OS_MAC
#ifdef AT_DEBUG
    MemoryFill(p, kFreedFill, MemoryGetSize(p));
#endif
    DisposePtr(p);
#else
    HeapFree(gProcessHeap, 0, p);
#endif
}

// FUNCTION: EVNOVA 0x004fe285
#line 147
AT_FUNC int32_t MemoryChecksum(void *data, uint32_t size)
{
    int32_t crc;
    int32_t err;

    err = 0;
    ASSERT_STATE(gPlatformOpen);


    ASSERT(data != 0);
    crc = crc32(0, 0, 0);
    if (size != 0)
        crc = crc32(crc, data, size);
    return crc;
}

#if TARGET_OS_MAC
#if TARGET_API_MAC_CARBON
#line 170
AT_FUNC void MemoryClear(void *p, ULong n)
{
    int32_t err;

    err = 0;
    ASSERT(p != 0 || n == 0);
    BlockZero(p, n);
}
#else
AT_FUNC void MemoryClear(void *p, ULong n)
{
    ULong i;
    unsigned char *d;
    ULong count;

#if !TARGET_CPU_68K
    if (gMemoryClearProc != 0) {
        gMemoryClearProc(p, n);
        return;
    }
#endif
    d = p;
    count = n;
    while (((ULong)d & 3) != 0 && count != 0) {
        *d++ = 0;
        count--;
    }
    for (i = count >> 2; i--; *((ULong *)d)++ = 0)
        ;
    for (i = count % 4; i--; *d++ = 0)
        ;
}
#endif
#else
// FUNCTION: EVNOVA 0x004fe2b0
AT_FUNC void MemoryClear(void *p, ULong n)
{
    int32_t err;

    err = 0;
    ASSERT(p != 0 || n == 0);
    memset(p, 0, n);
}
#endif

// FUNCTION: EVNOVA 0x004fe2c3
#line 205
AT_FUNC void MemoryFill(void *p, char c, ULong n)
{
    int32_t err;
    ULong i;
    ULong fill;
    unsigned char *d;
    ULong count;

    err = 0;
    ASSERT(p != 0 || n == 0);
    if (c == 0)
#line 215
        TRACE_MSG("Use MemoryClear() instead of MemoryFill(0)");
    fill = (unsigned char)c;
    d = p;
    count = n;
    fill |= fill << 16;
#if NOVA_VER <= 10009
    while (((ULong)d & 3) != 0 && count != 0) {
        *d++ = (unsigned char)c;
        count--;
    }
    fill |= fill << 8;
    for (i = count >> 2; i--; *((ULong *)d)++ = fill)
        ;
    for (i = count % 4; i--; *d++ = (unsigned char)c)
        ;
#else
    while (((ULong)d & 3) != 0 && count != 0) {
        *d = (unsigned char)c;
        d++;
        count--;
    }
    fill |= fill << 8;
    for (i = count >> 2; i--; d += sizeof(ULong))
        *(ULong *)d = fill;
    for (i = count % 4; i--; d++)
        *d = (unsigned char)c;
#endif
}

// FUNCTION: EVNOVA 0x004fe31a
#line 246
AT_FUNC void MemoryCopy(void *dst, const void *src, ULong n)
{
    int32_t err;

    err = 0;
    ASSERT(src != 0 || n == 0);
    ASSERT(dst != 0 || n == 0);
    if (n != 0)
#if TARGET_OS_MAC
        BlockMoveData(src, dst, n);
#else
        memmove(dst, src, n);
#endif
}

// FUNCTION: EVNOVA 0x004fe338
#line 271
AT_FUNC void MemoryMove(void *dst, const void *src, ULong n)
{
    int32_t err;

    err = 0;
    ASSERT(src != 0 || n == 0);
    ASSERT(dst != 0 || n == 0);
    if (n != 0)
#if TARGET_OS_MAC
        BlockMoveData(src, dst, n);
#else
        memmove(dst, src, n);
#endif
}

#if !TARGET_OS_MAC
#define kRecordsPerBlock 256

static MemBlock *gMemBlockList; /* 0x008676f0 block list */

// FUNCTION: EVNOVA 0x004fe356
int32_t IndirectPreflight(ULong count)
{
    int32_t err;
    MemBlock *block;
    ULong i;

    err = 0;
    ASSERT_STATE(gPlatformOpen);
    ASSERT_STATE_TEXT(!SystemCheckCallback(),
                      "Unsafe operation from interrupt time");
    ASSERT_STATE_TEXT(!_AtomicCheckCritical(),
                      "Unsafe operation from atomic section");
    ASSERT_STATE_TEXT(!_ThreadCheckCritical(),
                      "Unsafe operation from critical section");
    if (count == 0)
        count = kRecordsPerBlock;
    block = 0;
    i = sizeof(MemBlock) + (count - 1) * sizeof(MemRecord);
    THROW_IF((block = malloc(i)) == 0, kATErrNoMemory);
    MemoryClear(block, i);
    block->count = count;
    block->next = gMemBlockList;
    for (i = 0; i < count; i++) {
        block->records[i].guard = kRecordGuard;
        block->records[i].block = block;
    }
    gMemBlockList = block;
done:
    return err;
}

// FUNCTION: EVNOVA 0x004fe3de
AT_FUNC void **IndirectAllocate(ULong size)
{
    int32_t err;
    MemBlock *block;
    MemRecord *rec;
    MemRecord *found;
    ULong i;

    err = 0;
    found = 0;
    ASSERT_STATE(gPlatformOpen);
    ASSERT_STATE_TEXT(!SystemCheckCallback(),
                      "Unsafe operation from interrupt time");
    ASSERT_STATE_TEXT(!_AtomicCheckCritical(),
                      "Unsafe operation from atomic section");
    ASSERT_STATE_TEXT(!_ThreadCheckCritical(),
                      "Unsafe operation from critical section");
    block = 0;
    rec = 0;
    THROW_ERR(_IndirectValidate(0));
    for (block = gMemBlockList;; block = block->next) {
        if (block == 0) {
            THROW_ERR(IndirectPreflight(0));
            block = gMemBlockList;
        }
        for (i = 0; i < block->count; i++) {
            if (block->records[i].used == 0)
                break;
        }
        if (i < block->count) {
            rec = &block->records[i];
            break;
        }
    }
    ASSERT_STATE(rec != 0);
    THROW_IF((rec->ptr = malloc(size != 0 ? size : 1)) == 0, kATErrNoMemory);
    rec->size = size;
    rec->locked = 0;
    rec->used = 1;
    found = rec;
done:
    return (void **)found;
}

#else
#line 342
AT_FUNC void **IndirectAllocate(ULong size)
{
    int32_t err;
    void **result;

    err = 0;
    result = 0;
    ASSERT_STATE(gPlatformOpen);
    ASSERT_STATE_TEXT(!SystemCheckCallback(),
                      "Unsafe operation from interrupt time");
    ASSERT_STATE_TEXT(!_AtomicCheckCritical(),
                      "Unsafe operation from atomic section");
    ASSERT_STATE_TEXT(!_ThreadCheckCritical(),
                      "Unsafe operation from critical section");



    THROW_IF((result = (void **)NewHandle(size)) == 0, kATErrNoMemory);
done:
    return result;
}
#endif

// FUNCTION: EVNOVA 0x004fe493
#line 402
AT_FUNC void **IndirectAllocateTempMem(ULong size)
{
    int32_t err;
    void **result;
#if TARGET_OS_MAC
    OSErr e;
#endif

    err = 0;
    result = 0;
#if TARGET_OS_MAC
    e = 0;
#endif
    ASSERT_STATE(gPlatformOpen);
    ASSERT_STATE_TEXT(!SystemCheckCallback(),
                      "Unsafe operation from interrupt time");
    ASSERT_STATE_TEXT(!_AtomicCheckCritical(),
                      "Unsafe operation from atomic section");
    ASSERT_STATE_TEXT(!_ThreadCheckCritical(),
                      "Unsafe operation from critical section");


#if TARGET_OS_MAC
    THROW_IF_AS((result = (void **)TempNewHandle(size, &e)) == 0, e, kATErrNoMemory);
done:
#else
    result = IndirectAllocate(size);
#endif
    return result;
}

// FUNCTION: EVNOVA 0x004fe4b5
#line 437
AT_FUNC void **IndirectDuplicate(void **handle)
#if TARGET_OS_MAC
{
    int32_t err;

    err = 0;
    ASSERT_STATE(gPlatformOpen);
    ASSERT_STATE_TEXT(!SystemCheckCallback(),
                      "Unsafe operation from interrupt time");
    ASSERT_STATE_TEXT(!_AtomicCheckCritical(),
                      "Unsafe operation from atomic section");
    ASSERT_STATE_TEXT(!_ThreadCheckCritical(),
                      "Unsafe operation from critical section");
    err = HandToHand((Handle *)&handle);
    if (err != 0)
        handle = 0;
    THROW_ERR_AS(err, kATErrNoMemory);
done:
    return handle;
}
#else
{
    int32_t err;
    ULong size;
    void **source;

    err = 0;
    ASSERT_STATE(gPlatformOpen);
    ASSERT_STATE_TEXT(!SystemCheckCallback(),
                      "Unsafe operation from interrupt time");
    ASSERT_STATE_TEXT(!_AtomicCheckCritical(),
                      "Unsafe operation from atomic section");
    ASSERT_STATE_TEXT(!_ThreadCheckCritical(),
                      "Unsafe operation from critical section");
    source = handle;
    size = IndirectGetSize(handle);
    THROW_IF((handle = IndirectAllocate(size)) == 0, kATErrNoMemory);
    MemoryCopy(*handle, *source, size);
done:
    return handle;
}
#endif

// FUNCTION: EVNOVA 0x004fe501
#line 472
AT_FUNC void **IndirectInitialize(const void *src, ULong size)
{
    int32_t err;
    void **p;

    err = 0;
    p = 0;
    ASSERT_STATE(gPlatformOpen);
    ASSERT_STATE_TEXT(!SystemCheckCallback(),
                      "Unsafe operation from interrupt time");
    ASSERT_STATE_TEXT(!_AtomicCheckCritical(),
                      "Unsafe operation from atomic section");
    ASSERT_STATE_TEXT(!_ThreadCheckCritical(),
                      "Unsafe operation from critical section");
#line 489
    THROW_IF((p = IndirectAllocate(size)) == 0, kATErrNoMemory);
    MemoryCopy(*p, src, size);
done:
    return p;
}

// FUNCTION: EVNOVA 0x004fe546
#line 495
AT_FUNC void IndirectDeallocate(void **p)
{
    int32_t err;
    int32_t e;
#if !TARGET_OS_MAC
    MemRecord *rec;
#endif

    err = 0;
    ASSERT(p != 0);


    ASSERT_STATE(gPlatformOpen);
    ASSERT_STATE_TEXT(!SystemCheckCallback(),
                      "Unsafe operation from interrupt time");
    ASSERT_STATE_TEXT(!_AtomicCheckCritical(),
                      "Unsafe operation from atomic section");
    ASSERT_STATE_TEXT(!_ThreadCheckCritical(),
                      "Unsafe operation from critical section");



    ASSERT_STATE_TEXT(gIndirectBusy == 0 || !gIndirectBusy(p), "Can't dispose indirect held by File_Tool");

    THROW_IF_TEXT(gIndirectBusy != 0 && gIndirectBusy(p), kATErrBadState, "Can't dispose indirect held by File_Tool");
#if TARGET_OS_MAC
#ifdef AT_DEBUG
    MemoryFill(*p, kFreedFill, IndirectGetSize(p));
#endif
    DisposeHandle((Handle)p);
#else
    rec = (MemRecord *)p;
    e = 0;
    ASSERT_STATE(rec->ptr != 0);
    ASSERT_STATE(rec->block != 0);
    ASSERT_STATE(rec->used);
#if NOVA_VER <= 10006
    THROW_ERR(_IndirectValidate(p));
#else
    THROW_ERR(_IndirectValidate(0));
#endif
    free(rec->ptr);
    rec->ptr = 0;
    rec->size = 0;
    rec->locked = 0;
    rec->used = 0;
#endif
done:
    ;
}

// FUNCTION: EVNOVA 0x004fe5b8
#line 553
AT_FUNC ULong IndirectGetSize(void **handle)
#if TARGET_OS_MAC
{
    int32_t err;
    ULong size;

    err = 0;
    size = 0;
    ASSERT(handle != 0);


    ASSERT_STATE(gPlatformOpen);
    size = GetHandleSize((Handle)handle);
    return size;
}
#else
{
    int32_t err;
    ULong result;
    MemRecord *rec;
    MemBlock *block;

    err = 0;
    result = 0;
    ASSERT(handle != 0);
    ASSERT_STATE(gPlatformOpen);
    rec = (MemRecord *)handle;
    block = rec->block;
    ASSERT_STATE(rec->used);
    ASSERT_STATE(rec->ptr != 0 || rec->size == 0);
    ASSERT_STATE(block != 0);
    result = rec->size;
    return result;
}
#endif

// FUNCTION: EVNOVA 0x004fe5cd
#line 587
AT_FUNC int32_t IndirectSetSize(void **handle, ULong size)
#if TARGET_OS_MAC
{
    int32_t err;
#ifdef AT_DEBUG
    ULong old;
    char *p;
#endif

    err = 0;
    ASSERT(handle != 0);


    ASSERT_STATE(gPlatformOpen);
    ASSERT_STATE_TEXT(!SystemCheckCallback(),
                      "Unsafe operation from interrupt time");
    ASSERT_STATE_TEXT(!_AtomicCheckCritical(),
                      "Unsafe operation from atomic section");
    ASSERT_STATE_TEXT(!_ThreadCheckCritical(),
                      "Unsafe operation from critical section");
    if (IndirectGetLock(handle) != 0) {


        ASSERT_FAIL(kATErrBadState);
        THROW(kATErrBadState);
    }
#ifdef AT_DEBUG
    old = IndirectGetSize(handle);
    p = *handle;
    if (size < old)
        MemoryFill(p + size, kFreedFill, old - size);
#endif
    SetHandleSize((Handle)handle, size);
#line 626
    THROW_ERR_AS(MemError(), kATErrNoMemory);
done:
    return err;
}
#else
{
    int32_t err;
    MemRecord *rec;
    MemBlock *block;
    void *p;

    err = 0;
    ASSERT(handle != 0);
    ASSERT_STATE(gPlatformOpen);
    ASSERT_STATE_TEXT(!SystemCheckCallback(),
                      "Unsafe operation from interrupt time");
    ASSERT_STATE_TEXT(!_AtomicCheckCritical(),
                      "Unsafe operation from atomic section");
    ASSERT_STATE_TEXT(!_ThreadCheckCritical(),
                      "Unsafe operation from critical section");
    if (IndirectGetLock(handle) != 0) {
        ASSERT_FAIL(kATErrBadState);
        THROW(kATErrBadState);
    }
    rec = (MemRecord *)handle;
    block = rec->block;
    ASSERT_STATE(rec->used);
    ASSERT_STATE(rec->ptr != 0 || rec->size == 0);
    ASSERT_STATE(block != 0);
    THROW_IF((p = realloc(rec->ptr, size != 0 ? size : 1)) == 0, kATErrNoMemory);
    rec->ptr = p;
    rec->size = size;
    rec->locked = 0;
    rec->used = 1;
done:
    return err;
}
#endif

// FUNCTION: EVNOVA 0x004fe636
#line 660
AT_FUNC unsigned char IndirectGetLock(void **handle)
#if TARGET_OS_MAC
{
    int32_t err;
    unsigned char result;
    char state;

    err = 0;
    result = 0;
    ASSERT(handle != 0);


    ASSERT_STATE(gPlatformOpen);

    state = HGetState((Handle)handle);
    if (MemError() != 0)
#line 679
        TRACE_TEXT(MemError(), "Handle was purged");
    else
        result = AsByte(state & kHandleLockedMask);
    return result;
}
#else
{
    int32_t err;
    unsigned char result;
    MemRecord *rec;
    MemBlock *block;

    err = 0;
    result = 0;
    ASSERT(handle != 0);
    ASSERT_STATE(gPlatformOpen);
    rec = (MemRecord *)handle;
    block = rec->block;
    ASSERT_STATE(rec->used);
    ASSERT_STATE(rec->ptr != 0 || rec->size == 0);
    ASSERT_STATE(block != 0);
    result = rec->locked;
    return result;
}
#endif

// FUNCTION: EVNOVA 0x004fe64b
#line 704
AT_FUNC unsigned char IndirectSetLock(void **handle, unsigned char lock)
#if TARGET_OS_MAC
{
    int32_t err;
    unsigned char old;
    char state;

    err = 0;
    old = 0;
    ASSERT(handle != 0);


    ASSERT_STATE(gPlatformOpen);
    ASSERT_STATE_TEXT(!SystemCheckCallback(),
                      "Unsafe operation from interrupt time");
    ASSERT_STATE_TEXT(!_AtomicCheckCritical(),
                      "Unsafe operation from atomic section");
    ASSERT_STATE_TEXT(!_ThreadCheckCritical(),
                      "Unsafe operation from critical section");

    state = HGetState((Handle)handle);
    if (MemError() != 0)
#line 729
        TRACE_TEXT(MemError(), "Handle was purged");
    else
        old = AsByte(state & kHandleLockedMask);
    if (lock != 0)
        HLock((Handle)handle);
    else
        HUnlock((Handle)handle);
    return old;
}
#else
{
    unsigned char old;
    int32_t err;
    MemRecord *rec;
    MemBlock *block;

    err = 0;
    old = 0;
    ASSERT(handle != 0);
    ASSERT_STATE(gPlatformOpen);
    ASSERT_STATE_TEXT(!SystemCheckCallback(),
                      "Unsafe operation from interrupt time");
    ASSERT_STATE_TEXT(!_AtomicCheckCritical(),
                      "Unsafe operation from atomic section");
    ASSERT_STATE_TEXT(!_ThreadCheckCritical(),
                      "Unsafe operation from critical section");

    rec = (MemRecord *)handle;
    block = rec->block;
    ASSERT_STATE(rec->used);
    ASSERT_STATE(rec->ptr != 0 || rec->size == 0);
    ASSERT_STATE(block != 0);
    old = rec->locked;
    rec->locked = lock;
    return old;
}
#endif

// FUNCTION: EVNOVA 0x004fe674
#line 805
AT_FUNC int32_t IndirectAppend(void **handle, void **from)
{
    int32_t err;
    ULong old;
    ULong length;

    err = 0;
    ASSERT(handle != 0);
    ASSERT(from != 0);
    ASSERT(handle != from);


    ASSERT_STATE(gPlatformOpen);
    ASSERT_STATE_TEXT(!SystemCheckCallback(),
                      "Unsafe operation from interrupt time");
    ASSERT_STATE_TEXT(!_AtomicCheckCritical(),
                      "Unsafe operation from atomic section");
    ASSERT_STATE_TEXT(!_ThreadCheckCritical(),
                      "Unsafe operation from critical section");


    if (IndirectGetLock(handle) != 0) {
        ASSERT_FAIL(kATErrBadState);
        THROW(kATErrBadState);
    }
    old = IndirectGetSize(handle);
    if ((length = IndirectGetSize(from)) != 0) {

        THROW_ERR(IndirectSetSize(handle, old + length));
        MemoryCopy((char *)*handle + old, *from, length);
    }
done:
    return err;
}

#if TARGET_OS_MAC || NOVA_VER > 10006


// FUNCTION: EVNOVA 0x004fe6f1
int32_t IndirectReplace(void **handle, void **from)
{
    int32_t err;
    ULong length;

    err = 0;
    ASSERT(handle != 0);
    ASSERT(from != 0);
    ASSERT(handle != from);
    ASSERT_STATE(gPlatformOpen);
    ASSERT_STATE_TEXT(!SystemCheckCallback(),
                      "Unsafe operation from interrupt time");
    ASSERT_STATE_TEXT(!_AtomicCheckCritical(),
                      "Unsafe operation from atomic section");
    ASSERT_STATE_TEXT(!_ThreadCheckCritical(),
                      "Unsafe operation from critical section");
    if (IndirectGetLock(handle) != 0) {
        ASSERT_FAIL(kATErrBadState);
        THROW(kATErrBadState);
    }
    length = IndirectGetSize(from);
    THROW_ERR(IndirectSetSize(handle, length));
    MemoryCopy(*handle, *from, length);
done:
    return err;
}

/* at the front of the handle */
// FUNCTION: EVNOVA 0x004fe74e
#line 938
AT_FUNC int32_t IndirectInsertData(void **handle, const void *data, ULong length)
{
    int32_t err;
    ULong old;

    err = 0;
    ASSERT(handle != 0);
    ASSERT(data != 0 || length == 0);
    ASSERT(*handle != data);


    ASSERT_STATE(gPlatformOpen);
    ASSERT_STATE_TEXT(!SystemCheckCallback(),
                      "Unsafe operation from interrupt time");
    ASSERT_STATE_TEXT(!_AtomicCheckCritical(),
                      "Unsafe operation from atomic section");
    ASSERT_STATE_TEXT(!_ThreadCheckCritical(),
                      "Unsafe operation from critical section");


    if (IndirectGetLock(handle) != 0) {
        ASSERT_FAIL(kATErrBadState);
        THROW(kATErrBadState);
    }
    old = IndirectGetSize(handle);
    if (length != 0) {

        THROW_ERR(IndirectSetSize(handle, old + length));
        MemoryMove((char *)*handle + length, *handle, old);
        MemoryCopy(*handle, data, length);
    }
done:
    return err;
}
#endif

// FUNCTION: EVNOVA 0x004fe7c3
#line 978
AT_FUNC int32_t IndirectAppendData(void **handle, const void *data, ULong length)
{
    int32_t err;
    ULong old;

    err = 0;
    ASSERT(handle != 0);
    ASSERT(data != 0 || length == 0);
    ASSERT(*handle != data);


    ASSERT_STATE(gPlatformOpen);
    ASSERT_STATE_TEXT(!SystemCheckCallback(),
                      "Unsafe operation from interrupt time");
    ASSERT_STATE_TEXT(!_AtomicCheckCritical(),
                      "Unsafe operation from atomic section");
    ASSERT_STATE_TEXT(!_ThreadCheckCritical(),
                      "Unsafe operation from critical section");


    if (IndirectGetLock(handle) != 0) {
        ASSERT_FAIL(kATErrBadState);
        THROW(kATErrBadState);
    }
    old = IndirectGetSize(handle);
    if (length != 0) {

        THROW_ERR(IndirectSetSize(handle, old + length));
        MemoryCopy((char *)*handle + old, data, length);
    }
done:
    return err;
}

// FUNCTION: EVNOVA 0x004fe82c
#line 1017
AT_FUNC int32_t IndirectReplaceData(void **handle, const void *data, ULong length)
{
    int32_t err;

    err = 0;
    ASSERT(handle != 0);
    ASSERT(data != 0 || length == 0);
    ASSERT(*handle != data);


    ASSERT_STATE(gPlatformOpen);
    ASSERT_STATE_TEXT(!SystemCheckCallback(),
                      "Unsafe operation from interrupt time");
    ASSERT_STATE_TEXT(!_AtomicCheckCritical(),
                      "Unsafe operation from atomic section");
    ASSERT_STATE_TEXT(!_ThreadCheckCritical(),
                      "Unsafe operation from critical section");


    if (IndirectGetLock(handle) != 0) {
        ASSERT_FAIL(kATErrBadState);
        THROW(kATErrBadState);
    }

    THROW_ERR(IndirectSetSize(handle, length));
    if (length != 0)
        MemoryCopy(*handle, data, length);
done:
    return err;
}



// FUNCTION: EVNOVA 0x004fe884
int32_t IndirectSpliceData(void **handle, ULong offset, ULong oldLength, const void *data,
                  ULong newLength)
{
    int32_t err;
    ULong size;
    ULong len;

    err = 0;
    ASSERT_STATE_TEXT(!SystemCheckCallback(),
                      "Unsafe operation from interrupt time");
    ASSERT_STATE_TEXT(!_AtomicCheckCritical(),
                      "Unsafe operation from atomic section");
    ASSERT_STATE_TEXT(!_ThreadCheckCritical(),
                      "Unsafe operation from critical section");
    THROW_IF(IndirectGetLock(handle) != 0, kATErrBadState);
    size = IndirectGetSize(handle);
    len = newLength;
    THROW_IF(offset + oldLength > size, kATErrBadState);
    if (oldLength < newLength)
        THROW_ERR(IndirectSetSize(handle, size + newLength - oldLength));
    MemoryMove((char *)*handle + offset + newLength,
                 (char *)*handle + offset + oldLength, size - (offset + oldLength));
    MemoryCopy((char *)*handle + offset, data, newLength);
    if (oldLength > newLength)
        THROW_ERR(IndirectSetSize(handle, size + newLength - oldLength));
done:
    return err;
}

#define kPackMagic      TagCode('sqsh')
#define kTagNone        TagCode('none')
#define kTagPack        TagCode('pack')     /* PackBits over bytes */
#define kTagPackWide    TagCode('PACK')     /* PackBits over 16-bit units */
#define kTagAny         TagCode('****')
#define kTagBest        TagCode('best')
#define kTagFast        TagCode('fast')
#define kGrowStep       4096
#define kMaxRun         0x7f

#if NOVA_VER <= 10006
#define kSwapBuffer     256

/* swaps two neighbouring runs, through a copy of the shorter one */
// WIN106: 0x00507876
int32_t IndirectShuffle(void **handle, ULong offset, ULong first, ULong second)
{
    int32_t err;
    char *save;
    char buffer[kSwapBuffer];

    err = 0;
    save = 0;
    ASSERT_STATE_TEXT(!SystemCheckCallback(),
                      "Unsafe operation from interrupt time");
    ASSERT_STATE_TEXT(!_AtomicCheckCritical(),
                      "Unsafe operation from atomic section");
    ASSERT_STATE_TEXT(!_ThreadCheckCritical(),
                      "Unsafe operation from critical section");
    THROW_IF(offset + first + second > IndirectGetSize(handle), kATErrBadState);
    if (first < second) {
        if (first <= sizeof(buffer))
            save = buffer;
        else THROW_IF((save = MemoryAllocate(first)) == 0, kATErrNoMemory);
        MemoryCopy(save, (char *)*handle + offset, first);
        MemoryMove((char *)*handle + offset, (char *)*handle + offset + first, second);
        MemoryCopy((char *)*handle + offset + second, save, first);
    } else {
        if (second <= sizeof(buffer))
            save = buffer;
        else THROW_IF((save = MemoryAllocate(second)) == 0, kATErrNoMemory);
        MemoryCopy(save, (char *)*handle + offset + first, second);
        MemoryMove((char *)*handle + offset + second, (char *)*handle + offset, first);
        MemoryCopy((char *)*handle + offset, save, second);
    }
done:
    if (save != 0 && save != buffer)
        MemoryDeallocate(save);
    return err;
}
#endif

/* in place, by zlib or PackBits */
// FUNCTION: EVNOVA 0x004fe949
#line 1167
AT_FUNC int32_t IndirectCompress(void **handle, ULong tag, PackInfo *info)
{
    int32_t err;
    void **out;
    z_stream z;
    unsigned char locked;
    unsigned char zopen;
    unsigned char finished;
    ULong size;
    int zerr;

    err = 0;
    out = 0;
    locked = 0;
    zopen = 0;
    ASSERT(handle != 0);


    ASSERT_STATE(gPlatformOpen);
    ASSERT_STATE_TEXT(!SystemCheckCallback(),
                      "Unsafe operation from interrupt time");
    ASSERT_STATE_TEXT(!_AtomicCheckCritical(),
                      "Unsafe operation from atomic section");
    ASSERT_STATE_TEXT(!_ThreadCheckCritical(),
                      "Unsafe operation from critical section");
    if (info != 0)
        MemoryClear(info, sizeof(PackInfo));
    if (IndirectGetLock(handle) != 0) {
#line 1198
        ASSERT_FAIL(kATErrBadState);
        THROW(kATErrBadState);
    }
    locked = 1;
    if (IndirectGetSize(handle) == 0)
        tag = kTagNone;
    else if (tag == kTagAny)
        tag = kTagZlib;
    else if (tag == kTagBest)
        tag = kTagZlib;
    else if (tag == kTagFast)
        tag = kTagPack;

    if (tag == kTagZlib) {
        finished = 0;
        z.zalloc = Z_NULL;
        z.zfree = Z_NULL;
        z.opaque = Z_NULL;
        switch (zerr = deflateInit(&z, Z_DEFAULT_COMPRESSION)) {
        case Z_OK:
            break;
        case Z_MEM_ERROR:
#line 1226
            THROW_AS_TEXT(zerr, kATErrNoMemory, z.msg ? z.msg : kATErrNoMemoryText);
        case Z_STREAM_ERROR:
        case Z_VERSION_ERROR:
        default:


            THROW_AS_TEXT(zerr, kATErrBadState, z.msg ? z.msg : kATErrBadStateText);
        }
        zopen = 1;
#line 1238
        THROW_IF((out = IndirectAllocate(0)) == 0, kATErrNoMemory);
        while (!finished) {
#line 1243
            THROW_ERR(IndirectSetSize(out, IndirectGetSize(out) + kGrowStep));
            IndirectSetLock(handle, 1);
            IndirectSetLock(out, 1);
            z.next_in = (Bytef *)*handle + z.total_in;
            z.avail_in = IndirectGetSize(handle) - z.total_in;
            z.next_out = (Bytef *)*out + z.total_out;
            z.avail_out = IndirectGetSize(out) - z.total_out;
#if NOVA_VER <= 10006
            switch (zerr = deflate(&z, z.total_in < z.avail_in ? Z_NO_FLUSH : Z_FINISH)) {
#elif NOVA_VER <= 10008
            /* BUG: past half the input no Z_FINISH, so a stream that needs another pass is not ended */
            switch (zerr = deflate(&z, z.avail_in < z.total_in ? Z_NO_FLUSH : Z_FINISH)) {
#else
            switch (zerr = deflate(&z, z.avail_in ? Z_NO_FLUSH : Z_FINISH)) {
#endif
            case Z_OK:
#if NOVA_VER > 10008
            case Z_BUF_ERROR:
#endif
                break;
            case Z_STREAM_END:
                finished = 1;
                break;
#if NOVA_VER <= 10008
            case Z_BUF_ERROR:
#endif
            case Z_STREAM_ERROR:
            default:
#line 1267
                THROW_AS_TEXT(zerr, kATErrBadState, z.msg ? z.msg : kATErrBadStateText);
            }
            IndirectSetLock(handle, 0);
            IndirectSetLock(out, 0);
        }
#line 1275
        THROW_ERR(IndirectSetSize(out, z.total_out));
        zopen = 0;
        switch (zerr = deflateEnd(&z)) {
        case Z_OK:
            break;
        case Z_STREAM_ERROR:
        case Z_DATA_ERROR:
        default:
#line 1286
            THROW_AS_TEXT(zerr, kATErrBadState, z.msg ? z.msg : kATErrBadStateText);
        }
    } else if (tag == kTagPack || tag == kTagPackWide) {
        ULong pos;
        ULong outPos;
        ULong run;
        ULong cap;
        unsigned int a;
        unsigned int a1;
        ULong i;
        unsigned int b;
        unsigned int b1;
        unsigned int b2;
        unsigned short width;
        unsigned char *src;
        unsigned char repeat;

        width = 1;
#line 1303
        THROW_IF_TEXT((IndirectGetSize(handle) & 1) != 0 && tag == kTagPackWide, kATErrBadState, "Can't PackWord on odd data");
#line 1307
        THROW_IF((out = IndirectAllocate(0)) == 0, kATErrNoMemory);
        if (tag == kTagPackWide)
            width = 2;
        IndirectSetLock(handle, 1);
        size = IndirectGetSize(handle);
        src = *handle;
        for (pos = outPos = run = cap = 0; pos < size; run = 0) {
            repeat = 0;
            if (width == 1) {
                a = src[pos];
                if (pos + 2 < size && a == src[pos + 1] && a == src[pos + 2])
                    repeat = 1;
            } else {
                a = src[pos];
                b = src[pos + 1];
                if (pos + 4 < size && a == src[pos + 2] && b == src[pos + 3] &&
                    a == src[pos + 4] && b == src[pos + 5])
                    repeat = 1;
            }
            if (repeat) {
                if (width == 1) {
                    for (run = 3; pos + run < size && a == *(src + pos + run); run++)
                        ;
                } else {
                    for (run = 3; pos + run * 2 < size && a == *(src + pos + run * 2) &&
                                  b == *(src + pos + run * 2 + 1); run++)
                        ;
                }
                pos += run * width;
                while (run != 0) {
                    if (cap - outPos < width + 1) {
                        cap += kGrowStep;
#line 1354
                        THROW_ERR(IndirectSetSize(out, cap));
                    }
                    if (run > 2 * (kMaxRun - 1))
                        i = kMaxRun - 1;
                    else if (run > kMaxRun - 1)
                        i = (run + 1) >> 1;
                    else
                        i = run;
                    ((unsigned char *)*out)[outPos++] = 257 - i;
                    ((unsigned char *)*out)[outPos++] = a;
                    if (width == 2)
                        ((unsigned char *)*out)[outPos++] = b;
                    run -= i;
                }
            } else {
                if (width == 1) {
                    i = a1 = ~a;
                    for (run = 1; run < kMaxRun && pos + run < size; run++) {
                        if (a == a1 && a == i) {
                            run -= 0;       /* no effect; run -= 3 would leave the three to the next run */
                            break;
                        }
                        i = a1;
                        a1 = a;
                        a = *(src + pos + run);
                    }
                } else {
                    i = a1 = ~a;
                    b2 = b1 = ~b;
                    for (run = 1; run < kMaxRun && pos + run * 2 < size; run++) {
                        if (a == a1 && b == b1 && a == i && b == b2) {
                            run -= 0;
                            break;
                        }
                        i = a1;
                        a1 = a;
                        a = src[pos + run * 2];
                        b2 = b1;
                        b1 = b;
                        b = src[pos + run * 2 + 1];
                    }
                }
                if (cap - outPos < run * width + 1) {
                    cap += kGrowStep;
#line 1404
                    THROW_ERR(IndirectSetSize(out, cap));
                }
                ((unsigned char *)*out)[outPos++] = run - 1;
                for (i = 0; i < run * width; i++)
                    ((unsigned char *)*out)[outPos++] = src[pos++];
            }
        }
        IndirectSetLock(handle, 0);
        IndirectSetLock(out, 0);


        THROW_ERR(IndirectSetSize(out, outPos));
    } else if (tag != kTagNone) {
#line 1420
        THROW_TEXT(kATErrUnsupported, "No such compressor available");
    }

    if (info != 0) {
        info->magic = kPackMagic;
        info->tag = tag;
        info->size = IndirectGetSize(handle);
        info->sum = MemoryChecksum(*handle, IndirectGetSize(handle));
        if (tag == kTagNone) {
            info->packedSize = IndirectGetSize(handle);
            info->packedSum = MemoryChecksum(*handle, IndirectGetSize(handle));
        } else {
            info->packedSize = IndirectGetSize(out);
            info->packedSum = MemoryChecksum(*out, IndirectGetSize(out));
        }
    }
    if (out != 0) {
        size = IndirectGetSize(out);
#line 1444
        THROW_ERR(IndirectSetSize(handle, size));
        MemoryCopy(*handle, *out, size);
    }
done:
    if (zopen)
        deflateEnd(&z);
    if (locked)
        IndirectSetLock(handle, 0);
    if (out != 0)
        IndirectDeallocate(out);
    return err;
}

/* in place */
// FUNCTION: EVNOVA 0x004ff112
#line 1457
AT_FUNC int32_t IndirectDecompress(void **handle, ULong tag, PackInfo *info)
{
    int32_t err;
    ULong size;
    int zerr;
    void **out;
    z_stream z;
    unsigned char locked;
    unsigned char zopen;

    err = 0;
    out = 0;
    locked = 0;
    zopen = 0;
    ASSERT(handle != 0);


    ASSERT_STATE(gPlatformOpen);
    ASSERT_STATE_TEXT(!SystemCheckCallback(),
                      "Unsafe operation from interrupt time");
    ASSERT_STATE_TEXT(!_AtomicCheckCritical(),
                      "Unsafe operation from atomic section");
    ASSERT_STATE_TEXT(!_ThreadCheckCritical(),
                      "Unsafe operation from critical section");
    if (info != 0)
        MemoryClear(info, sizeof(PackInfo));
    if (IndirectGetLock(handle)) {
#line 1487
        ASSERT_FAIL(kATErrBadState);
        THROW(kATErrBadState);
    }
    locked = 1;
    if (IndirectGetSize(handle) == 0)
        tag = kTagNone;

    if (tag == kTagNone) {
    } else if (tag == kTagZlib) {
        size = IndirectGetSize(handle) * 2;
        if (size < kGrowStep)
            size = kGrowStep;
#line 1506
        THROW_IF((out = IndirectAllocate(size)) == 0, kATErrNoMemory);
        IndirectSetLock(out, 1);
        IndirectSetLock(handle, 1);
        z.zalloc = Z_NULL;
        z.zfree = Z_NULL;
        z.opaque = Z_NULL;
        z.next_in = *handle;
        z.avail_in = IndirectGetSize(handle);
        z.next_out = *out;
        z.avail_out = IndirectGetSize(out);
        switch (zerr = inflateInit(&z)) {
        case Z_OK:
            break;
        case Z_MEM_ERROR:
#line 1525
            THROW_AS_TEXT(zerr, kATErrNoMemory, z.msg ? z.msg : kATErrNoMemoryText);
        case Z_VERSION_ERROR:
        default:


            THROW_AS_TEXT(zerr, kATErrBadState, z.msg ? z.msg : kATErrBadStateText);
        }
        zopen = 1;
        while (z.avail_in != 0 && zerr != Z_STREAM_END) {
            switch (zerr = inflate(&z, Z_NO_FLUSH)) {
            case Z_OK:
            case Z_STREAM_END:
                break;
            case Z_STREAM_ERROR:
#line 1542
                THROW_AS(zerr, kATErrBadState);
            case Z_BUF_ERROR:
            default:
#line 1549
                THROW_AS_TEXT(zerr, kATErrBadState, z.msg ? z.msg : kATErrBadStateText);
            }
            if (zerr != Z_STREAM_END) {
                IndirectSetLock(out, 0);
                size = z.total_out + kGrowStep;
#line 1557
                THROW_ERR(IndirectSetSize(out, size));
                IndirectSetLock(out, 1);
                z.next_out = (Bytef *)*out + z.total_out;
                z.avail_out = size - z.total_out;
            }
        }
        IndirectSetLock(handle, 0);
        IndirectSetLock(out, 0);
#line 1570
        THROW_ERR(IndirectSetSize(out, z.total_out));
        zopen = 0;
        switch (zerr = inflateEnd(&z)) {
        case Z_OK:
            break;
        case Z_STREAM_ERROR:
#line 1579
            THROW_AS(zerr, kATErrBadState);
        default:

            THROW_AS_TEXT(zerr, kATErrBadState, z.msg ? z.msg : kATErrBadStateText);
        }
    } else if (tag == kTagPack || tag == kTagPackWide) {
        ULong pos;
        ULong outPos;
        ULong cap;
        unsigned short count;
        unsigned short width;
        unsigned int c;
        unsigned char *src;
        unsigned char *p;

        width = 1;
#line 1594
        THROW_IF((out = IndirectAllocate(0)) == 0, kATErrNoMemory);
        IndirectSetLock(handle, 1);
        if (tag == kTagPackWide)
            width = 2;
        size = IndirectGetSize(handle);
        src = *handle;
        pos = outPos = cap = 0;
        while (pos < size) {
            c = *(src + pos);
            if (c == 0x80) {
                pos++;
                continue;
            }
            if ((c & 0x80) != 0) {
                count = 0x101 - c;
#line 1615
                THROW_IF(pos + width + 1 > size, kATErrBadState);
                if (cap - outPos < count * width) {
                    cap += kGrowStep;
                    THROW_ERR(IndirectSetSize(out, cap));
                }
                if (width == 1) {
                    c = *(src + pos + 1);
                    while (count--)
                        ((unsigned char *)*out)[outPos++] = c;
                } else {
                    unsigned int b0;
                    unsigned int b1;

                    b0 = *(src + pos + 1);
                    b1 = *(src + pos + 2);
                    while (count--) {
                        ((unsigned char *)*out)[outPos++] = b0;
                        ((unsigned char *)*out)[outPos++] = b1;
                    }
                }
                pos += width + 1;
            } else {
                count = c + 1;
#line 1641
                THROW_IF(pos + count * width > size, kATErrBadState); /* BUG: the count byte is left out */
                if (cap - outPos < count * width) {
                    cap += kGrowStep;
                    THROW_ERR(IndirectSetSize(out, cap));
                }
                if (width == 1) {
                    p = src + pos + 1;
                    pos += count + 1;
                    while (count--)
                        ((unsigned char *)*out)[outPos++] = *p++;
                } else {
                    p = src + pos + 1;
                    pos += count * 2 + 1;
                    while (count--) {
                        ((unsigned char *)*out)[outPos++] = *p++;
                        ((unsigned char *)*out)[outPos++] = *p++;
                    }
                }
            }
        }
        IndirectSetLock(handle, 0);
        IndirectSetLock(out, 0);
#line 1666
        THROW_ERR(IndirectSetSize(out, outPos));
    } else {
        if (tag == kTagAny || tag == kTagFast || tag == kTagBest) {
#line 1673
            ASSERT_FAIL(kATErrBadState);
            THROW(kATErrUnsupported);
        }
        THROW(kATErrUnsupported);
    }

    if (info != 0) {
        info->magic = kPackMagic;
        info->tag = tag;
        info->packedSize = IndirectGetSize(handle);
        info->packedSum = MemoryChecksum(*handle, IndirectGetSize(handle));
        if (tag == kTagNone) {
            info->size = IndirectGetSize(handle);
            info->sum = MemoryChecksum(*handle, IndirectGetSize(handle));
        } else {
            info->size = IndirectGetSize(out);
            info->sum = MemoryChecksum(*out, IndirectGetSize(out));
        }
    }
    if (out != 0) {
        size = IndirectGetSize(out);
#line 1700
        THROW_ERR(IndirectSetSize(handle, size));
        MemoryCopy(*handle, *out, size);
    }
done:
    if (zopen)
        inflateEnd(&z);
    if (locked)
        IndirectSetLock(handle, 0);
    if (out != 0)
        IndirectDeallocate(out);
    return err;
}

#if !TARGET_OS_MAC

// FUNCTION: EVNOVA 0x004ff774
int32_t _IndirectValidate(void **handle)
{
    int32_t err;
    MemBlock *block;
    ULong i;
    unsigned char found;

    err = 0;
    block = 0;
    found = 0;
    for (block = gMemBlockList; block != 0; block = block->next) {
        ASSERT_STATE(!IsBadReadPtr(block, block->count * sizeof(ULong)));
        ASSERT_STATE(!IsBadWritePtr(block, block->count * sizeof(ULong)));
        for (i = 0; i < block->count; i++) {
            if ((void **)&block->records[i] == handle)
                found = 1;
            TRACE_IF(block->records[i].guard != kRecordGuard, kATErrUnexpected);
            if (err != 0)
                continue;
            TRACE_IF(block->records[i].used != 0 && block->records[i].ptr == 0, kATErrUnexpected);
            if (err != 0)
                continue;
        }
    }
    ASSERT(handle == 0 || found);
    if (handle != 0 && IndirectGetSize(handle) != 0) {
        ASSERT_STATE(!IsBadReadPtr(*handle, IndirectGetSize(handle)));
        ASSERT_STATE(!IsBadWritePtr(*handle, IndirectGetSize(handle)));
    }
    return err;
}
#endif
