// COMPILE: -opt level=2,intrinsics,space -enum min -align 8 -g -Cpp_exceptions off -inline auto,deferred
// COMPILER: mwccsym2 2.4.7 build 335 + MSL 2001
// COMPILE-WHY: REGGIE's line; only reggie.c calls this file
/* REGGIE's TCP data: a handle deflated or inflated in place, by a zlib stream that lasts over many calls */

#include "zlib.h"
#if NOVA_VER <= 10008 /* compiled against zlib 1.1.4's header, linked with 1.2.1 */
#undef ZLIB_VERSION
#define ZLIB_VERSION "1.1.4"
#endif
#include "burgertypes.h"
#include "burger.h"
#include "aterrors.h"
#include "burgerplat.h"
#include "macport.h"

#define kDeflating      0x87654321
#define kInflating      0x23456789
#define kBroken         0x1be50bad
#define kChunk          4096

// FUNCTION: EVNOVA 0x0052bea5
int32_t ProgressiveCompress(void **h, void *ref)
{
    ULong size;
    ZState *state;
    int32_t err;
    void **out;
    z_stream *strm;
    int32_t ret;
    unsigned char finished;

    state = ref;
    err = 0;
    out = 0;
    strm = 0;
    finished = 0;
    THROW_IF(state != 0 && state->magic != 0 && state->magic != kDeflating, kATErrBadParameter);
    if (state->magic == 0) {
        MemoryClear(state, sizeof(ZState));
        state->magic = kDeflating;
        THROW_IF((strm = MemoryAllocate(sizeof(z_stream))) == 0, kATErrNoMemory);
        MemoryClear(strm, sizeof(z_stream));
        ret = deflateInit(strm, Z_DEFAULT_COMPRESSION);
        switch (ret) {
        case Z_OK:
            state->strm = strm;
            break;
        case Z_MEM_ERROR:
            THROW_AS(ret, kATErrNoMemory);
        case Z_STREAM_ERROR:
        case Z_VERSION_ERROR:
        default:
            THROW_AS(ret, kATErrBadState);
        }
    } else {
        strm = state->strm;
    }

    THROW_IF((out = IndirectAllocate(0)) == 0, kATErrNoMemory);
    strm->total_in = 0;
    strm->total_out = 0;
    while (finished == 0) {
        THROW_ERR(IndirectSetSize(out, IndirectGetSize(out) + kChunk));
        IndirectSetLock(h, 1);
        IndirectSetLock(out, 1);
        strm->next_in = (Bytef *)*h + strm->total_in;
        strm->avail_in = IndirectGetSize(h) - strm->total_in;
        strm->next_out = (Bytef *)*out + strm->total_out;
        strm->avail_out = IndirectGetSize(out) - strm->total_out;
        ret = deflate(strm, Z_SYNC_FLUSH);
        switch (ret) {
        case Z_OK:
            if (strm->avail_in == 0) /* BUG: ends with output pending when the chunk is full */
                finished = 1;
            break;
        case Z_STREAM_END:
            finished = 1;
            break;
        case Z_STREAM_ERROR:
        case Z_BUF_ERROR:
        default:
            THROW_AS(ret, kATErrBadState);
        }
        IndirectSetLock(h, 0);
        IndirectSetLock(out, 0);
    }
    THROW_ERR(IndirectSetSize(out, strm->total_out));
    if (out != 0) {
        size = IndirectGetSize(out);
        THROW_ERR(IndirectSetSize(h, size));
        MemoryCopy(*h, *out, size);
    }
done:
    if (out != 0)
        IndirectDeallocate(out);
    if (err != 0 && state != 0 && state->magic == kDeflating) {
        if (state->strm != 0)
            deflateEnd(state->strm);
        if (strm != 0)
            MemoryDeallocate(strm);
        state->magic = kBroken;
        state->strm = 0;
    }
    return err;
}

// FUNCTION: EVNOVA 0x0052bc39
int32_t ProgressiveDecompress(void **h, void *ref)
{
    ULong size;
    ZState *state;
    int32_t err;
    void **out;
    z_stream *strm;
    int32_t ret;

    state = ref;
    err = 0;
    out = 0;
    strm = 0;
    THROW_IF(state != 0 && state->magic != 0 && state->magic != kInflating, kATErrBadParameter);
    if (state->magic == 0) {
        MemoryClear(state, sizeof(ZState));
        state->magic = kInflating;
        THROW_IF((strm = MemoryAllocate(sizeof(z_stream))) == 0, kATErrNoMemory);
        MemoryClear(strm, sizeof(z_stream));
        ret = inflateInit(strm);
        switch (ret) {
        case Z_OK:
            state->strm = strm;
            break;
        case Z_MEM_ERROR:
            THROW_AS(ret, kATErrNoMemory);
        case Z_VERSION_ERROR:
        default:
            THROW_AS(ret, kATErrBadState);
        }
    } else {
        strm = state->strm;
    }

    size = IndirectGetSize(h) * 2;
    if (size < kChunk)
        size = kChunk;
    THROW_IF((out = IndirectAllocate(size)) == 0, kATErrNoMemory);
    IndirectSetLock(out, 1);
    IndirectSetLock(h, 1);
    strm->total_in = 0;
    strm->total_out = 0;
    strm->next_in = *h;
    strm->avail_in = IndirectGetSize(h);
    strm->next_out = *out;
    strm->avail_out = IndirectGetSize(out);
    /* BUG: ret is read uninitialised when the state already existed */
    while (strm->avail_in != 0 && ret != Z_STREAM_END) {
        ret = inflate(strm, Z_SYNC_FLUSH);
        switch (ret) {
        case Z_OK:
        case Z_STREAM_END:
            break;
        case Z_STREAM_ERROR:
            THROW_AS(ret, kATErrBadState);
        case Z_BUF_ERROR:
        default:
            THROW_AS(ret, kATErrBadState);
        }
        if (ret != Z_STREAM_END) {
            IndirectSetLock(out, 0);
            size = strm->total_out + kChunk;
            THROW_ERR(IndirectSetSize(out, size));
            IndirectSetLock(out, 1);
            strm->next_out = (Bytef *)*out + strm->total_out;
            strm->avail_out = size - strm->total_out;
        }
    }
    IndirectSetLock(h, 0);
    IndirectSetLock(out, 0);
    THROW_ERR(IndirectSetSize(out, strm->total_out));
    if (out != 0) {
        size = IndirectGetSize(out);
        THROW_ERR(IndirectSetSize(h, size));
        MemoryCopy(*h, *out, size);
    }
done:
    IndirectSetLock(h, 0);
    if (out != 0)
        IndirectDeallocate(out);
    if (err != 0 && state != 0 && state->magic == kInflating) {
        if (state->strm != 0)
            inflateEnd(state->strm);
        if (strm != 0)
            MemoryDeallocate(strm);
        state->magic = kBroken;
        state->strm = 0;
    }
    return err;
}

// FUNCTION: EVNOVA 0x0052bbe4
void ProgressiveDispose(ZState *state)
{
    int32_t err;

    err = 0;
    if (state->magic == kDeflating && state->strm != 0) {
        deflateEnd(state->strm);
        MemoryDeallocate(state->strm);
    } else if (state->magic == kInflating && state->strm != 0) {
        inflateEnd(state->strm);
        MemoryDeallocate(state->strm);
    }
    MemoryClear(state, sizeof(ZState));
}
