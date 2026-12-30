/* rectangles: copied, or laid over what is there */
#pragma optimization_level 4 /* gcc obeys it: this file is compiled with -O4 */
#include "spriteworld.h"

// i386 0x000be4a0 ppc 0x000c9df0
void BlitPixieRect(unsigned char *srcPixels, unsigned char *dstPixels,
        long srcRowBytes, long dstRowBytes, unsigned short byteWidth,
        unsigned short numRows)
{
    while (numRows--) {
        BlitPixieMemCopy(dstPixels, srcPixels, byteWidth);

        srcPixels += srcRowBytes;
        dstPixels += dstRowBytes;
    }
}

/* a rectangle laid over what is there, level of 32 strong: 16 and 32 bits */
// i386 0x000be4f8 ppc 0x000c9e7c
void BlitPixieFloatingRect(unsigned char *srcPixels, unsigned char *dstPixels,
        long srcRowBytes, long dstRowBytes, unsigned short byteWidth,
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

/* a rectangle laid over what is there: 8 bits */
// i386 0x000be5a8 ppc 0x000c9f6c
void BlitPixieFloatingRect8(unsigned char *srcPixels, unsigned char *dstPixels,
        unsigned long srcRowBytes, unsigned long dstRowBytes, unsigned short byteWidth,
        unsigned short numRows, unsigned short backgroundValue)
{
    long unused;                 /* only its size counts: it keeps the stack frame's size */

    while (numRows--)
    {
        BlitPixieTranslucentClearCopy8(dstPixels, srcPixels, byteWidth, backgroundValue); /* called undeclared, as in the original */

        srcPixels += srcRowBytes;
        dstPixels += dstRowBytes;
    }
}
