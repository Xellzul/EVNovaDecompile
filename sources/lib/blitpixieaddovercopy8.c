// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* a row added over what is there: 8 bits, by table */
#include "macport.h"
#include "shipobj.h"
#include "spriteworld.h"

// FUNCTION: EVNOVA 0x00473fa0
// MAC: _BlitPixieAddOverCopy8 i386 0x000c1879 ppc 0x000cd8f4
void BlitPixieAddOverCopy8(unsigned char *dst, unsigned char *src,
                  int bytes)
{
    int i;
    unsigned char *srcTemp;
    unsigned char *dstTemp;

    srcTemp = src;
    dstTemp = dst;
    for (i = 0; i < bytes; i++) {
        *dstTemp++ = alphaTable[4][*dstTemp][*srcTemp++];
    }
}
