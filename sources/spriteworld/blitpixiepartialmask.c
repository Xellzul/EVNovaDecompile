/* a rectangle through a mask of its own */
#include "macport.h"
#include "shipobj.h"

// FUNCTION: EVNOVA 0x00471b70
void BlitPixiePartialMask(unsigned char *srcPixels, unsigned char *dstPixels,
        unsigned char *maskPixels, uint32_t srcRowBytes, uint32_t dstRowBytes,
        unsigned short byteWidth, unsigned short numRows)
{
    uint32_t i;
    unsigned char maskByte;

    srcRowBytes -= byteWidth;
    dstRowBytes -= byteWidth;

    while (numRows--) {
        for (i = 0; i < byteWidth; i++) {
            maskByte = *maskPixels++;
            *dstPixels = (*dstPixels & maskByte) | (*srcPixels++ & ~maskByte);
            dstPixels++;
        }

        srcPixels += srcRowBytes;
        dstPixels += dstRowBytes;
        maskPixels += srcRowBytes;
    }
}
