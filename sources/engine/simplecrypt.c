/* the pilot files' encryption; the same call encrypts and decrypts */
#include <stddef.h>

#include "int32.h"
#include "gametypes.h"
#include "endianswap.h"

#define kCryptStep 0xdeadbeefUL

/* the key as it meets the big-endian data */
#define DataOrder(k) \
    ((((k) >> 24) & 0xff) | (((k) >> 8) & 0xff00) | (((k) & 0xff00) << 8) | (((k) & 0xff) << 24))

// FUNCTION: EVNOVA 0x0046f960
int32_t DoEncryption(void *buf, uint32_t len, uint32_t key)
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
        while (rem--) {
            *p = mask & 0xff;
            p += 1;
            mask >>= 8;
        }
    }
    return 0;
}
