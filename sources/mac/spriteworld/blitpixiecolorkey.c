#include "macport.h"
#include "spriteworld.h"
#include "../include/blitpixie.h"

// MAC: _BlitPixieColorKey8Bit i386 0x000c0b32 ppc 0x000cc928
void BlitPixieColorKey8Bit(
	unsigned char *src,
	unsigned char *dst,
	uint32_t srcOffset,
	uint32_t dstOffset,
	unsigned short width,
	unsigned short height,
	unsigned char colorKey )
{
	int		x;

	srcOffset -= width;
	dstOffset -= width;

	while ( height-- )
	{
		for (x = 0; x < width; x++)
		{
			if ( *src != colorKey)
				*dst = *src;

			src++;
			dst++;
		}

		src =  (  src + srcOffset );
		dst =  (  dst + dstOffset );
	}
}

// MAC: _BlitPixieColorKey16Bit i386 0x000c0b9b ppc 0x000cc98c
void BlitPixieColorKey16Bit(
	unsigned short *src,
	unsigned short *dst,
	uint32_t srcOffset,
	uint32_t dstOffset,
	unsigned short width,
	unsigned short height,
	unsigned short colorKey )
{
	int		x;

	srcOffset -= (width + width);
	dstOffset -= (width + width);

	colorKey &= kAlphaMask16;
	while ( height-- )
	{
		for (x = 0; x < width; x++)
		{
			if ( (*src & kAlphaMask16) != colorKey)
				*dst = *src;

			src++;
			dst++;
		}

		src = (unsigned short *) ( (char *) src + srcOffset );
		dst = (unsigned short *) ( (char *) dst + dstOffset );
	}
}

// MAC: _BlitPixieColorKey32Bit i386 0x000c0c17 ppc 0x000cc9f0
void BlitPixieColorKey32Bit(
	uint32_t *src,
	uint32_t *dst,
	uint32_t srcOffset,
	uint32_t dstOffset,
	unsigned short width,
	unsigned short height,
	uint32_t colorKey )
{
	int		x;

	srcOffset -= (width << 2);
	dstOffset -= (width << 2);

	colorKey &= kAlphaMask32;
	while ( height-- )
	{
		for (x = 0; x < width; x++)
		{
			if ( (*src & kAlphaMask32) != colorKey)
				*dst++ = *src; /* BUG: dst moves on twice */

			src++;
			dst++;
		}

		src = (uint32_t *) ( (char *) src + srcOffset );
		dst = (uint32_t *) ( (char *) dst + dstOffset );
	}
}
