/* the file tool: files over memory handles */
#include "burgertypes.h"
#include "burger.h"
#include "ambrosia.h"
#include "burgerplat.h"
#include "atfiletool.h"

// FUNCTION: EVNOVA 0x0050e575
int32_t _FT_BufferOpenWrapper(void **handle, unsigned char mode, FTFile **result)
{
    int32_t err;

    err = 0;
    ASSERT(handle != 0);
    ASSERT(result != 0);
    if ((*result = _FT_IsBufferOpen(handle)) != 0) {
        _FT_FileUpdateRefCount(*result, 1);
    } else {
        THROW_IF((*result = MemoryAllocate(sizeof(FTFile))) == 0, kATErrNoMemory);
        FTMemoryClear(*result, sizeof(FTFile));

        THROW_ERR(_FT_BufferOpen(handle, mode, *result));

        ASSERT_STATE((*result)->procs.read != 0 && (*result)->procs.write != 0
                     && (*result)->procs.getMark != 0 && (*result)->procs.setMark != 0
                     && (*result)->procs.getEOF != 0 && (*result)->procs.setEOF != 0);
        (*result)->link.next = gFT_FileList.next;
        gFT_FileList.next = *result;
        _FT_FileUpdateRefCount(*result, 1);
    }
done:
    if (err != 0 && *result != 0) {
        MemoryDeallocate(*result);
        *result = 0;
    }
    return err;
}

// FUNCTION: EVNOVA 0x0050e604
FTFile *_FT_IsBufferOpen(void **handle)
{
    FTLink *link;
    int32_t err;

    err = 0;
    link = 0;
    ASSERT(handle != 0);
    for (link = &gFT_FileList; link->next != 0 && link->next->memHandle != handle; link = &link->next->link)
        ;
    return link != 0 ? link->next : 0;
}

// FUNCTION: EVNOVA 0x0050e62e
int32_t _FT_BufferOpen(void **handle, unsigned char mode, FTFile *file)
{
    int32_t err;

    err = 0;
    ASSERT(handle != 0);
    ASSERT(file != 0);
    file->memHandle = handle;
    file->position = 0;
    file->size = IndirectGetSize(file->memHandle);
    file->mode = mode;
    file->procs = gFT_BufferHooks;
    if (err && file->memHandle != 0)
        _FT_BufferClose(file);
    return err;
}

// FUNCTION: EVNOVA 0x0050e670
int32_t _FT_BufferClose(FTFile *file)
{
    int32_t err;

    err = 0;
    ASSERT(file != 0);

    ASSERT_STATE(file->refCount == 0);
    ASSERT_STATE(file->memHandle != 0);
    file->memHandle = 0;
    return err;
}

// FUNCTION: EVNOVA 0x0050e683
int32_t _FT_BufferFlush(FTFile *file)
{
    int32_t err;

    err = 0;
    ASSERT(file != 0);

    ASSERT_STATE(file->refCount != 0);
    ASSERT_STATE(file->memHandle != 0);
    return err;
}

// FUNCTION: EVNOVA 0x0050e68a
int32_t _FT_BufferRead(FTFile *file, ULong count, void *buffer)
{
    int32_t err;
    ULong bytes;

    err = 0;
    ASSERT(file != 0);

    ASSERT(count == 0 || buffer != 0);

    ASSERT_STATE(file->refCount != 0);
    ASSERT_STATE(file->memHandle != 0);
    THROW_IF(file->position + count > file->size, kFTErrPastEnd);
    FTMemoryCopy(buffer, (char *)*file->memHandle + file->position, count);
    file->position += count;
done:
    return err;
}

// FUNCTION: EVNOVA 0x0050e6ce
int32_t _FT_BufferWrite(FTFile *file, ULong count, const void *buffer)
{
    int32_t err;
    ULong bytes;

    err = 0;
    ASSERT(file != 0);

    ASSERT(count == 0 || buffer != 0);

    ASSERT_STATE(file->refCount != 0);
    ASSERT_STATE(file->memHandle != 0);

    ASSERT_STATE(file->mode != 0);
    if (file->size < file->position + count) {
        THROW_ERR(IndirectSetSize(file->memHandle, file->position + count));
        file->size = file->position + count;
    }
    FTMemoryCopy((char *)*file->memHandle + file->position, buffer, count);
    file->position += count;
done:
    return err;
}

// FUNCTION: EVNOVA 0x0050e729
int32_t _FT_BufferGetEOF(FTFile *file, ULong *size)
{
    int32_t err;
    ULong bytes;

    err = 0;
    ASSERT(file != 0);
    ASSERT(size != 0);

    ASSERT_STATE(file->refCount != 0);
    ASSERT_STATE(file->memHandle != 0);
    *size = IndirectGetSize(file->memHandle);
    return err;
}

// FUNCTION: EVNOVA 0x0050e748
int32_t _FT_BufferSetEOF(FTFile *file, ULong size)
{
    int32_t err;
    ULong bytes;

    err = 0;
    ASSERT(file != 0);

    ASSERT_STATE(file->refCount != 0);
    ASSERT_STATE(file->memHandle != 0);

    ASSERT_STATE(file->mode != 0);
    THROW_ERR(IndirectSetSize(file->memHandle, size));
    file->size = size;
    if (file->position > size)
        file->position = size;
done:
    return err;
}

// FUNCTION: EVNOVA 0x0050e77c
int32_t _FT_BufferGetMark(FTFile *file, ULong *position)
{
    int32_t err;
    ULong bytes;

    err = 0;
    ASSERT(file != 0);
    ASSERT(position != 0);

    ASSERT_STATE(file->refCount != 0);
    ASSERT_STATE(file->memHandle != 0);

    ASSERT_STATE(file->position <= file->size);
    *position = file->position;
    return err;
}

// FUNCTION: EVNOVA 0x0050e792
int32_t _FT_BufferSetMark(FTFile *file, ULong position)
{
    int32_t err;
    ULong bytes;

    err = 0;
    ASSERT(file != 0);

    ASSERT_STATE(file->refCount != 0);
    ASSERT_STATE(file->memHandle != 0);

    ASSERT_STATE(file->position <= file->size);
    file->position = position;
    return err;
}
