/* a rectangle laid over what is there, level of 32 strong: 16 and 32 bits */
#include "macport.h"
#include "shipobj.h"
#include "spriteworld.h"

// FUNCTION: EVNOVA 0x00471d30
void BlitPixieFloatingRect(unsigned char *srcPixels, unsigned char *dstPixels,
        int32_t srcRowBytes, int32_t dstRowBytes, unsigned short byteWidth,
        unsigned short numRows, unsigned short level)
{
    overBias = 32;
    alpha = 32;
    alphaR = alphaG = alphaB = level;
    overR = overG = overB = 0;

    while (numRows--)
    {
        BlitPixieTranslucentCopy(dstPixels, srcPixels, byteWidth);

        srcPixels += srcRowBytes;
        dstPixels += dstRowBytes;
    }
}
