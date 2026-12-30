/* a rectangle laid over what is there: 8 bits */
#include "macport.h"
#include "shipobj.h"
#include "spriteworld.h"

// FUNCTION: EVNOVA 0x00471dc0
void BlitPixieFloatingRect8(unsigned char *srcPixels, unsigned char *dstPixels,
        uint32_t srcRowBytes, uint32_t dstRowBytes, unsigned short byteWidth,
        unsigned short numRows, unsigned short backgroundValue)
{
    int32_t unused;                 /* keeps the stack frame's size */

    while (numRows--)
    {
        BlitPixieTranslucentClearCopy8(dstPixels, srcPixels, byteWidth,
                backgroundValue);

        srcPixels += srcRowBytes;
        dstPixels += dstRowBytes;
    }
}
