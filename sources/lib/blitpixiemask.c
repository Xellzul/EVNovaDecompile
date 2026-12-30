// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* the source is masked already, so an OR will do */
#include "macport.h"
#include "shipobj.h"

EXTERN_C_BEGIN

// FUNCTION: EVNOVA 0x00471a70
// MAC: _BlitPixieMask i386 0x000c0f75 ppc 0x000cce04
void BlitPixieMask(unsigned char *srcPixels, unsigned char *dstPixels,
        unsigned char *maskPixels, uint32_t srcRowBytes,
        uint32_t dstRowBytes, unsigned short byteWidth,
        unsigned short numRows)
{
    uint32_t i;

    srcRowBytes -= byteWidth;
    dstRowBytes -= byteWidth;

    while (numRows--) {
        for (i = 0; i < byteWidth; i++) {
            *dstPixels = (*dstPixels & *maskPixels++) | *srcPixels++;
            dstPixels++;
        }

        srcPixels += srcRowBytes;
        dstPixels += dstRowBytes;
        maskPixels += srcRowBytes;
    }
}

EXTERN_C_END
