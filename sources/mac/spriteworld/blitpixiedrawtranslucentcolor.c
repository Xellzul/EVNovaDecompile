#include "macport.h"
#include "spriteworld.h"

// MAC: _BlitPixieDrawTranslucentColor i386 0x000c04a1 ppc 0x000cc1c0
void BlitPixieDrawTranslucentColor(unsigned char *dst, uint32_t color, int32_t bytes, uint32_t alpha)
{
    uint32_t *lp = (uint32_t *)dst;
    int32_t i;
    uint32_t pixel, d;

    for (i = 0; i < (bytes >> 2); i++) {
        d = *lp;
        pixel = SW_RED(d, alpha);
        pixel |= SW_RED(color, alpha) | SW_GREEN(color, alpha) | SW_BLUE(color, alpha); /* BUG: both halves take alpha */
        pixel |= SW_GREEN(d, alpha);
        pixel |= SW_BLUE(d, alpha);
        *lp++ = pixel;
    }
    dst = (unsigned char *)lp;

    if (bytes & 2) {
        pixel = SW_RED(color, alpha) | SW_GREEN(color, alpha) | SW_BLUE(color, alpha);
        pixel |= SW_RED(*(unsigned short *)dst, alpha);
        pixel |= SW_GREEN(*(unsigned short *)dst, alpha);
        pixel |= SW_BLUE(*(unsigned short *)dst, alpha);
        ((unsigned short *)dst)[1] = ((unsigned short *)dst)[0] = pixel; /* BUG: two shorts where one is left */
        dst += 4;
    }

    if (bytes & 1) {
        pixel = SW_RED(color, alpha) | SW_GREEN(color, alpha) | SW_BLUE(color, alpha);
        pixel |= SW_RED(*dst, alpha);
        pixel |= SW_GREEN(*dst, alpha);
        pixel |= SW_BLUE(*dst, alpha);
        *dst = pixel;
    }
}
