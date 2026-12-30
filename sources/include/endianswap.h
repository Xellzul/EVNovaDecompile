/* the big-endian field readers the win port uses on Mac-authored resources */
#ifndef ENDIANSWAP_H
#define ENDIANSWAP_H

/* the words of a SwapEndianByDescriptor list */
#define kSwapSkipByte 0
#define kSwapShort    1
#define kSwapLong     2
#define kSwapSkipN    3 /* skips the N bytes that follow */
#define kSwapRun      4 /* a kind and a count follow */
#define kSwapEnd      5

#if TARGET_OS_MAC
/* the Mac Resource Manager hands its data over in host order */
#define SwapShort(val) (val)
#define SwapULong(val) (val)
#elif NOVA_VER <= 10006 /* 1.0.6 calls BurgerLib's swaps */
#ifdef __cplusplus
extern "C" {
#endif
extern uint32_t SwapULong(uint32_t val);
extern short SwapShort(short val);
extern unsigned short SwapUShort(unsigned short val);
#ifdef __cplusplus
}
#endif
#else
/* BurgerLib's swaps written out; only `static __inline' inlines an asm block in C */
static __inline unsigned short SwapUShort(unsigned short val)
{
    register unsigned short t;

    t = val;
    asm { ror t, 8 }
    return t;
}

/* unsigned here; win 1.0.6's SwapShort returns a short */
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
#endif

static __inline short SwapEndianShort(const unsigned short *p)
{
    return SwapShort(*p);
}

static __inline int32_t SwapEndianLong(const uint32_t *p)
{
    return SwapULong(*p);
}

#endif
