// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* the pilot files' encryption; the same call encrypts and decrypts */
#include <stddef.h>

#include "int32.h"
#include "gametypes.h"
#include "endianswap.h"

EXTERN_C_BEGIN

#define kCryptStep 0xdeadbeefUL

/* the key as it meets the big-endian data */
#if TARGET_RT_BIG_ENDIAN
#define DataOrder(k) (k)
#else
#define DataOrder(k) \
    ((((k) >> 24) & 0xff) | (((k) >> 8) & 0xff00) | (((k) & 0xff00) << 8) | (((k) & 0xff) << 24))
#endif

#if TARGET_OS_MAC && NOVA_VER <= 10010
/* up to 1.0.10 the mac took a handle */
OSErr DoEncryption(Handle h, uint32_t key)
{
    OSErr err;
    uint32_t curKey;
    uint32_t *p;
    int32_t size;
    short rem;
    int32_t count;
    uint32_t word;
    uint32_t top;
    unsigned char *tail;

    err = noErr;
    if (h == NULL)
        err = nilHandleErr;
    else if (*h == NULL)
        err = nilHandleErr;
    else {
        curKey = key;
        p = (uint32_t *)*h;
        size = GetHandleSize(h);
        count = size >> 2;
        rem = size - (count << 2);
        while (count--) {
            word = *p ^ curKey;
            *p++ = word;
            curKey = (curKey + kCryptStep) ^ kCryptStep;
        }
        word = *p ^ curKey;
        tail = (unsigned char *)p;
        while (rem--) {
            top = (word & 0xff000000) >> 24;
            *tail++ = top;
            word <<= 8;
        }
    }
    return err;
}
#else
// FUNCTION: EVNOVA 0x0046f960
// MAC: _DoEncryption i386 0x000a51cb ppc 0x000b0f40
int32_t DoEncryption(void *buf, uint32_t len, uint32_t key)
#if NOVA_VER <= 10006
{
    uint32_t *p;
    unsigned char *tail;
    uint32_t word;

    p = (uint32_t *)buf;
    if (p != NULL && len != 0) {
        while (len >= 4) {
            *p ^= SwapULong(key);
            key += kCryptStep;
            p++;
            key ^= kCryptStep;
            len -= 4;
        }
        if (len != 0) {
            word = SwapULong(key) ^ *p;
            tail = (unsigned char *)p;
            do {
                *tail++ = word;
                word >>= 8;
            } while (--len != 0);
        }
        return 0;
    }
    return -1;
}
#else
{
    short rem;
    uint32_t count;
    uint32_t mask;
    unsigned char *p;
    uint32_t word;
    uint32_t curKey;

    if (buf != NULL && len != 0) {
        p = (unsigned char *)buf;
        count = len >> 2;
        rem = len - count * 4;
        curKey = key;
        while (count--) {
            word = DataOrder(curKey);
            word ^= *(uint32_t *)p;
            *(uint32_t *)p = word;
            curKey += kCryptStep;
            p += 4;
            curKey ^= kCryptStep;
        }
        mask = DataOrder(curKey);
        mask ^= *(uint32_t *)p;
#if TARGET_RT_BIG_ENDIAN
        while (rem--) {
            *p = mask >> 24;
            p += 1;
            mask <<= 8;
        }
#else
        while (rem--) {
            *p = mask & 0xff;
            p += 1;
            mask >>= 8;
        }
#endif
    }
    return 0;
}
#endif
#endif

EXTERN_C_END
