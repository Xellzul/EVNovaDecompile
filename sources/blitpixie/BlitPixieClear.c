/* a rectangle, filled with one colour */
#include "spriteworld.h"
#include "blitpixie.h"

// i386 0x000bfc85 ppc 0x000cb8e4
void BlitPixieClear(
    unsigned char *dst,
    unsigned long dstRowBytes,
    unsigned short bytes,
    unsigned short rows,
    unsigned long clear )
{
    BLITPIXIE_ASSERT(rows > 0 );
    BLITPIXIE_ASSERT(bytes > 0 );

    while (rows--)
    {
        BlitPixieMemSet( dst, clear, bytes );
        dst += dstRowBytes;
    }
}
