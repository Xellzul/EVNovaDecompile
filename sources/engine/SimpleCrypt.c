/* the pilot files' encryption; the same call encrypts and decrypts */

#define kCryptStep 0xdeadbeefUL

/* the key as it meets the big-endian data */
#if TARGET_RT_BIG_ENDIAN
#define DataOrder(k) (k)
#else
#define DataOrder(k) \
    ((((k) >> 24) & 0xff) | (((k) >> 8) & 0xff00) | (((k) & 0xff00) << 8) | (((k) & 0xff) << 24))
#endif

// i386 0x000a51cb ppc 0x000b0f40
long DoEncryption(void *buf, unsigned long len, unsigned long key)
{
    short rem;
    unsigned long count;
    unsigned long mask;
    unsigned char *p;
    unsigned long word;
    unsigned long curKey;

    if (buf != NULL && len != 0) {
        p = buf;
        count = len >> 2;
        rem = len - count * 4;
        curKey = key;
        while (count--) {
            word = DataOrder(curKey);
            word ^= *(unsigned long *)p;
            *(unsigned long *)p = word;
            curKey += kCryptStep;
            p += 4;
            curKey ^= kCryptStep;
        }
        mask = DataOrder(curKey);
        mask ^= *(unsigned long *)p;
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
