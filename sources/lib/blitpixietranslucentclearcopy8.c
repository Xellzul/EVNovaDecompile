// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* one row that leaves the pixels of one colour out: 8 bits */
#include "macport.h"
#include "shipobj.h"

EXTERN_C_BEGIN

// FUNCTION: EVNOVA 0x00473dc0
// MAC: _BlitPixieTranslucentClearCopy8 i386 0x000c1bca ppc 0x000cdd30
void BlitPixieTranslucentClearCopy8(unsigned char *dst,
#if !TARGET_OS_MAC && NOVA_VER <= 10006
        unsigned char *src, int bytes, uint32_t clearValue)
#else
        unsigned char *src, int bytes, unsigned char clearValue)
#endif
{
    int i;
    unsigned char *srcTemp;
    unsigned char *dstTemp;

    srcTemp = src;
    dstTemp = dst;
    for (i = 0; i < bytes; i++) {
        if (*srcTemp != clearValue)
            *dstTemp = *srcTemp;

        dstTemp++;
        srcTemp++;
    }
}

EXTERN_C_END
