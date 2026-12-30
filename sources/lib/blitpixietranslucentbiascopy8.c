// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* a row in one colour, overBias of it: 8 bits, by table */
#include "macport.h"
#include "shipobj.h"
#include "spriteworld.h"

// FUNCTION: EVNOVA 0x00473e00
// MAC: _BlitPixieTranslucentBiasCopy8 i386 0x000c17e6 ppc 0x000cd840
void BlitPixieTranslucentBiasCopy8(unsigned char *dst,
                                   unsigned char *src, int bytes)
{
    int i;
    unsigned char *srcTemp;
    unsigned char *dstTemp;

    srcTemp = src;
    dstTemp = dst;
    for (i = 0; i < bytes; i++) {
        *dstTemp = alphaTable[overBias][biasColor][*srcTemp++];
        dstTemp++;
    }
}
