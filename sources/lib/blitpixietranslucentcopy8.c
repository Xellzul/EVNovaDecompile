// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* a row laid over what is there: 8 bits, by table */
#include "macport.h"
#include "shipobj.h"
#include "spriteworld.h"

// FUNCTION: EVNOVA 0x00473c20
// MAC: _BlitPixieTranslucentCopy8 i386 0x000c1832 ppc 0x000cd8a4
void BlitPixieTranslucentCopy8(unsigned char *dst, unsigned char *src,
                               int bytes)
{
    int i;
    unsigned char *srcTemp;
    unsigned char *dstTemp;

    srcTemp = src;
    dstTemp = dst;
    for (i = 0; i < bytes; i++) {
        *dstTemp = alphaTable[alpha][*srcTemp++][*dstTemp];
        dstTemp++;
    }
}
