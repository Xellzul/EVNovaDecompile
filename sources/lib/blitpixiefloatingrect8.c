// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* a rectangle laid over what is there: 8 bits */
#include "macport.h"
#include "shipobj.h"
#include "spriteworld.h"

// FUNCTION: EVNOVA 0x00471dc0
// MAC: _BlitPixieFloatingRect8 i386 0x000be5a8 ppc 0x000c9f6c
void BlitPixieFloatingRect8(unsigned char *srcPixels, unsigned char *dstPixels,
        uint32_t srcRowBytes, uint32_t dstRowBytes, unsigned short byteWidth,
        unsigned short numRows, unsigned short backgroundValue)
{
    int32_t unused;                 /* keeps the stack frame's size */

#if !TARGET_OS_MAC && NOVA_VER <= 10006
    for (; numRows > 0; numRows--)
#else
    while (numRows--)
#endif
    {
        BlitPixieTranslucentClearCopy8(dstPixels, srcPixels, byteWidth,
                backgroundValue);

        srcPixels += srcRowBytes;
        dstPixels += dstRowBytes;
    }
}
