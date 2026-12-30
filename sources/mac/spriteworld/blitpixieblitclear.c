#include "macport.h"
#include "spriteworld.h"
#include "../include/blitpixie.h"

// MAC: _BlitPixieBlitClear i386 0x000c026c ppc 0x000cbe9c
void BlitPixieBlitClear(
	unsigned char *src,
	unsigned char *dst,
	uint32_t color,
	uint32_t srcRowBytes,
	uint32_t dstRowBytes,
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
