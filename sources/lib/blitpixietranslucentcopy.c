// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* a row laid over what is there: 16 and 32 bits */
#include "macport.h"
#include "shipobj.h"
#include "spriteworld.h"

// FUNCTION: EVNOVA 0x004736c0
// MAC: _BlitPixieTranslucentCopy i386 0x000c1110 ppc 0x000ccfe0
void BlitPixieTranslucentCopy(unsigned char *dst, unsigned char *src,
        int bytes)
{
    int i;
    uint32_t pixel;
    uint32_t srcPixel;
    uint32_t dstPixel;
    uint32_t *srcTemp;
    uint32_t *dstTemp;

    srcTemp = (uint32_t *)src;
    dstTemp = (uint32_t *)dst;
    for (i = 0; i < (bytes >> 2); i++) {
        if (overBias < 32) {
            srcPixel = SW_RED(*srcTemp, overBias);
            srcPixel |= SW_GREEN(*srcTemp, overBias);
            srcPixel |= SW_BLUE(*srcTemp, overBias);
            srcPixel |= SW_RED(biasColor, 32 - overBias);
            srcPixel |= SW_GREEN(biasColor, 32 - overBias);
            srcPixel |= SW_BLUE(biasColor, 32 - overBias);
        } else
            srcPixel = *srcTemp;

        dstPixel = *dstTemp;
        pixel = SW_RED(srcPixel, alphaR) | overR;
        pixel |= SW_GREEN(srcPixel, alphaG) | overG;
        pixel |= SW_BLUE(srcPixel, alphaB) | overB;
        pixel |= SW_RED(dstPixel, alpha);
        pixel |= SW_GREEN(dstPixel, alpha);
        pixel |= SW_BLUE(dstPixel, alpha);
        *dstTemp++ = pixel;
        srcTemp++;
    }

    src = (unsigned char *)srcTemp;
    dst = (unsigned char *)dstTemp;
    if (bytes & 2) {
        unsigned short *wordSrc = (unsigned short *)src,
                       *wordDst = (unsigned short *)dst;

        if (overBias < 32) {
            srcPixel = SW_RED(*wordSrc, overBias);
            srcPixel |= SW_GREEN(*wordSrc, overBias);
            srcPixel |= SW_BLUE(*wordSrc, overBias);
            srcPixel |= SW_RED(biasColor, 32 - overBias);
            srcPixel |= SW_GREEN(biasColor, 32 - overBias);
            srcPixel |= SW_BLUE(biasColor, 32 - overBias);
        } else
            srcPixel = *wordSrc;

        pixel = SW_RED(srcPixel, alphaR) | overR;
        pixel |= SW_GREEN(srcPixel, alphaG) | overG;
        pixel |= SW_BLUE(srcPixel, alphaB) | overB;
        pixel |= SW_RED(*wordDst, alpha);
        pixel |= SW_GREEN(*wordDst, alpha);
        pixel |= SW_BLUE(*wordDst, alpha);
        *wordDst++ = pixel;
        wordSrc++;

        src = (unsigned char *)wordSrc;
        dst = (unsigned char *)wordDst;
    }

    /* BUG: blends a single byte with the 16-bit channel masks, so the result is meaningless */
    if (bytes & 1) {
        unsigned char *byteSrc = (unsigned char *)src,
                      *byteDst = (unsigned char *)dst;

        if (overBias < 32) {
            srcPixel = SW_RED(*byteSrc, overBias);
            srcPixel |= SW_GREEN(*byteSrc, overBias);
            srcPixel |= SW_BLUE(*byteSrc, overBias);
            srcPixel |= SW_RED(biasColor, 32 - overBias);
            srcPixel |= SW_GREEN(biasColor, 32 - overBias);
            srcPixel |= SW_BLUE(biasColor, 32 - overBias);
        } else
            srcPixel = *byteSrc;

        pixel = SW_RED(srcPixel, alphaR) | overR;
        pixel |= SW_GREEN(srcPixel, alphaG) | overG;
        pixel |= SW_BLUE(srcPixel, alphaB) | overB;
        pixel |= SW_RED(*byteDst, alpha);
        pixel |= SW_GREEN(*byteDst, alpha);
        pixel |= SW_BLUE(*byteDst, alpha);
        *byteDst++ = pixel;
    }
}
