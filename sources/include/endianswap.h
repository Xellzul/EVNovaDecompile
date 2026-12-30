/* readers of the big-endian fields of the Mac resources */
#ifndef ENDIANSWAP_H
#define ENDIANSWAP_H

/* the words of a SwapEndianByDescriptor list */
#define kSwapSkipByte 0
#define kSwapShort    1
#define kSwapLong     2
#define kSwapSkipN    3 /* skips the N bytes that follow */
#define kSwapRun      4 /* a kind and a count follow */
#define kSwapEnd      5

/* BurgerLib's swaps written out; only `static __inline' inlines an asm block in C */
static __inline unsigned short SwapUShort(unsigned short val)
{
    register unsigned short t;

    t = val;
    asm { ror t, 8 }
    return t;
}

static __inline unsigned short SwapShort(unsigned short val)
{
    register unsigned short t;

    t = val;
    asm { ror t, 8 }
    return t;
}

static __inline uint32_t SwapULong(uint32_t val)
{
    register uint32_t t;

    t = val;
    asm { bswap t }
    return t;
}

static __inline short SwapEndianShort(const unsigned short *p)
{
    return SwapShort(*p);
}

static __inline int32_t SwapEndianLong(const uint32_t *p)
{
    return SwapULong(*p);
}

#endif
