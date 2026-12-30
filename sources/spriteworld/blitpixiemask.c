/* the source is masked already, so an OR will do */
#include "macport.h"
#include "shipobj.h"

// FUNCTION: EVNOVA 0x00471a70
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
