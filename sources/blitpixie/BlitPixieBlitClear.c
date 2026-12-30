/* copies a rectangle and fills its source with one colour */
#include "spriteworld.h"
#include "blitpixie.h"

// i386 0x000c026c ppc 0x000cbe9c
void BlitPixieBlitClear(
    unsigned char *src,
    unsigned char *dst,
    unsigned long color,
    unsigned long srcRowBytes,
    unsigned long dstRowBytes,
    unsigned short bytes,
    unsigned short rows)
{
    BLITPIXIE_ASSERT(rows > 0 );
    BLITPIXIE_ASSERT(bytes > 0 );

    while (rows--)
    {
        BlitPixieMemCopy( dst, src, bytes );
        BlitPixieMemSet( src, color, bytes );
        src += srcRowBytes;
        dst += dstRowBytes;
    }
}
