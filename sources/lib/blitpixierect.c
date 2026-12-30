// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* a rectangle, copied */
#include "macport.h"
#include "shipobj.h"
#include "spriteworld.h"

// FUNCTION: EVNOVA 0x00471cf0
// MAC: _BlitPixieRect i386 0x000be4a0 ppc 0x000c9df0
void BlitPixieRect(unsigned char *srcPixels, unsigned char *dstPixels,
        int32_t srcRowBytes, int32_t dstRowBytes, unsigned short byteWidth,
        unsigned short numRows)
{
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    int width = byteWidth;
    int height = numRows;
    int longs, words, bytes, i;

    if (height != 0 && width != 0) {
        dstRowBytes -= width;
        srcRowBytes -= width;
        longs = (uint32_t)width >> 2;
        words = width & 2;
        bytes = width & 1;
        do {
            for (i = longs; i != 0; i--)
                *((uint32_t *)dstPixels)++ = *((uint32_t *)srcPixels)++;
            if (words)
                *((unsigned short *)dstPixels)++ = *((unsigned short *)srcPixels)++;
            if (bytes)
                *dstPixels++ = *srcPixels++;

            srcPixels += srcRowBytes;
            dstPixels += dstRowBytes;
        } while (--height);
    }
#else
    while (numRows--) {
        BlitPixieMemCopy(dstPixels, srcPixels, byteWidth);

        srcPixels += srcRowBytes;
        dstPixels += dstRowBytes;
    }
#endif
}
