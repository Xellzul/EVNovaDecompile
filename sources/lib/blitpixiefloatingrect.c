// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* a rectangle laid over what is there, level of 32 strong: 16 and 32 bits */
#include "macport.h"
#include "shipobj.h"
#include "spriteworld.h"

// FUNCTION: EVNOVA 0x00471d30
// MAC: _BlitPixieFloatingRect i386 0x000be4f8 ppc 0x000c9e7c
void BlitPixieFloatingRect(unsigned char *srcPixels, unsigned char *dstPixels,
        int32_t srcRowBytes, int32_t dstRowBytes, unsigned short byteWidth,
        unsigned short numRows, unsigned short level)
{
    overBias = 32;
    alpha = 32;
    alphaR = alphaG = alphaB = level;
    overR = overG = overB = 0;

#if !TARGET_OS_MAC && NOVA_VER <= 10006
    for (; numRows > 0; numRows--)
#else
    while (numRows--)
#endif
    {
        BlitPixieTranslucentCopy(dstPixels, srcPixels, byteWidth);

        srcPixels += srcRowBytes;
        dstPixels += dstRowBytes;
    }
}
