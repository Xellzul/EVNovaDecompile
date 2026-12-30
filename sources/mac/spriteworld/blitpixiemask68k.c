#include "macport.h"
#include "spriteworld.h"
#include "../include/blitpixie.h"

ASM_FUNC void BlitPixieMask(
	register unsigned char *srcPixelP,
	register unsigned char *dstPixelP,
	register unsigned char *maskPixelP,
	register uint32_t srcRowStride,
	register uint32_t dstRowStride,
	register unsigned short numBytesPerRow,
	register unsigned short rowsToCopy)
{
	register uint32_t loopsPerRow;

	ASM_BEGIN

		ext.l	numBytesPerRow
		sub.l	numBytesPerRow, srcRowStride
		sub.l	numBytesPerRow, dstRowStride

			// longWordsPerRow = numBytesPerRow >> 2;
		move.l	numBytesPerRow, d0
		lsr.l	#2, d0

			// numBytesPerRow -= longWordsPerRow << 2;
		move.l	d0, d1
		lsl.l	#2, d1
		sub.l	d1, numBytesPerRow

			// loopsPerRow = longWordsPerRow >> 4;
		move.l	d0, loopsPerRow
		lsr.l	#4, loopsPerRow

		moveq	#0xF, d1
		and.l	d1, d0
		lsl.l	#3, d0					// longWordsPerRow *= 8;
		lea 	@loopEnd, a0			// get address of the end of the loop
		sub.l	d0, a0					// calculate where to jmp in the loop

	@forEachRow:
		move.l	loopsPerRow, d2
		jmp		(a0)
	@loopBase:
			// 16
		move.l	(dstPixelP), d0
		and.l	(maskPixelP)+, d0
		or.l	(srcPixelP)+, d0
		move.l	d0, (dstPixelP)+
			// 15
		move.l	(dstPixelP), d0
		and.l	(maskPixelP)+, d0
		or.l	(srcPixelP)+, d0
		move.l	d0, (dstPixelP)+
			// 14
		move.l	(dstPixelP), d0
		and.l	(maskPixelP)+, d0
		or.l	(srcPixelP)+, d0
		move.l	d0, (dstPixelP)+
      	// 13
		move.l	(dstPixelP), d0
		and.l	(maskPixelP)+, d0
		or.l	(srcPixelP)+, d0
		move.l	d0, (dstPixelP)+
      	// 12
		move.l	(dstPixelP), d0
		and.l	(maskPixelP)+, d0
		or.l	(srcPixelP)+, d0
		move.l	d0, (dstPixelP)+
      	// 11
		move.l	(dstPixelP), d0
		and.l	(maskPixelP)+, d0
		or.l	(srcPixelP)+, d0
		move.l	d0, (dstPixelP)+
      	// 10
		move.l	(dstPixelP), d0
		and.l	(maskPixelP)+, d0
		or.l	(srcPixelP)+, d0
		move.l	d0, (dstPixelP)+
      	//  9
		move.l	(dstPixelP), d0
		and.l	(maskPixelP)+, d0
		or.l	(srcPixelP)+, d0
		move.l	d0, (dstPixelP)+
      	//  8
		move.l	(dstPixelP), d0
		and.l	(maskPixelP)+, d0
		or.l	(srcPixelP)+, d0
		move.l	d0, (dstPixelP)+
      	//  7
		move.l	(dstPixelP), d0
		and.l	(maskPixelP)+, d0
		or.l	(srcPixelP)+, d0
		move.l	d0, (dstPixelP)+
			//  6
		move.l	(dstPixelP), d0
		and.l	(maskPixelP)+, d0
		or.l	(srcPixelP)+, d0
		move.l	d0, (dstPixelP)+
      	//  5
		move.l	(dstPixelP), d0
		and.l	(maskPixelP)+, d0
		or.l	(srcPixelP)+, d0
		move.l	d0, (dstPixelP)+
      	//  4
		move.l	(dstPixelP), d0
		and.l	(maskPixelP)+, d0
		or.l	(srcPixelP)+, d0
		move.l	d0, (dstPixelP)+
      	//  3
		move.l	(dstPixelP), d0
		and.l	(maskPixelP)+, d0
		or.l	(srcPixelP)+, d0
		move.l	d0, (dstPixelP)+
		//  2
		move.l	(dstPixelP), d0
		and.l	(maskPixelP)+, d0
		or.l	(srcPixelP)+, d0
		move.l	d0, (dstPixelP)+
      	//  1
		move.l	(dstPixelP), d0
		and.l	(maskPixelP)+, d0
		or.l	(srcPixelP)+, d0
		move.l	d0, (dstPixelP)+
	@loopEnd:
		subq.l	#1, d2
		bpl		@loopBase

		// now do any leftover bits
		move.l	numBytesPerRow, d2
		beq		@nextRow
		subq.l	#2, d2
		bmi		@moveByte
		move.w	(dstPixelP), d0
		and.w	(maskPixelP)+, d0
		or.w	(srcPixelP)+, d0
		move.w	d0, (dstPixelP)+
		tst		d2
		beq		@nextRow
	@moveByte:
		move.b	(dstPixelP), d0
		and.b	(maskPixelP)+, d0
		or.b	(srcPixelP)+, d0
		move.b	d0, (dstPixelP)+

	@nextRow:
		adda.l	srcRowStride, srcPixelP
		adda.l	srcRowStride, maskPixelP
		adda.l	dstRowStride, dstPixelP

		subq.w	#1, rowsToCopy
		bne		@forEachRow

	ASM_END
}

ASM_FUNC void BlitPixiePartialMask(
	register unsigned char *srcPixelP,
	register unsigned char *dstPixelP,
	register unsigned char *maskPixelP,
	register uint32_t srcRowStride,
	register uint32_t dstRowStride,
	register unsigned short numBytesPerRow,
	register unsigned short rowsToCopy)
{
	register uint32_t loopsPerRow;

	ASM_BEGIN

		ext.l	numBytesPerRow
		sub.l	numBytesPerRow, srcRowStride
		sub.l	numBytesPerRow, dstRowStride

			// longWordsPerRow = numBytesPerRow >> 2;
		moveq	#0,d0
		move.w	numBytesPerRow, d0
		lsr.l	#2, d0

			// numBytesPerRow -= longWordsPerRow << 2;
		move.l	d0, d1
		lsl.l	#2, d1
		sub.l	d1, numBytesPerRow

			// loopsPerRow = longWordsPerRow >> 4;
		move.l	d0, loopsPerRow
		lsr.l	#4, loopsPerRow

		moveq	#0xF, d1
		and.l	d1, d0
		mulu	#14, d0					// longWordsPerRow *= 14 (bytes in segment of loop)
		lea 	@loopEnd, a0			// get address of the end of the loop
		sub.l	d0, a0					// calculate where to jmp in the loop

	@forEachRow:
		move.l	loopsPerRow, d2
		jmp		(a0)
	@loopBase:
			// 16
		move.l	(dstPixelP), d0
		and.l	(maskPixelP), d0
		move.l	(maskPixelP)+, d1
		not.l	d1
		and.l	(srcPixelP)+, d1
		or.l	d1, d0
		move.l	d0, (dstPixelP)+
			// 15
		move.l	(dstPixelP), d0
		and.l	(maskPixelP), d0
		move.l	(maskPixelP)+, d1
		not.l	d1
		and.l	(srcPixelP)+, d1
		or.l	d1, d0
		move.l	d0, (dstPixelP)+
			// 14
		move.l	(dstPixelP), d0
		and.l	(maskPixelP), d0
		move.l	(maskPixelP)+, d1
		not.l	d1
		and.l	(srcPixelP)+, d1
		or.l	d1, d0
		move.l	d0, (dstPixelP)+
      	// 13
		move.l	(dstPixelP), d0
		and.l	(maskPixelP), d0
		move.l	(maskPixelP)+, d1
		not.l	d1
		and.l	(srcPixelP)+, d1
		or.l	d1, d0
		move.l	d0, (dstPixelP)+
      	// 12
		move.l	(dstPixelP), d0
		and.l	(maskPixelP), d0
		move.l	(maskPixelP)+, d1
		not.l	d1
		and.l	(srcPixelP)+, d1
		or.l	d1, d0
		move.l	d0, (dstPixelP)+
      	// 11
		move.l	(dstPixelP), d0
		and.l	(maskPixelP), d0
		move.l	(maskPixelP)+, d1
		not.l	d1
		and.l	(srcPixelP)+, d1
		or.l	d1, d0
		move.l	d0, (dstPixelP)+
      	// 10
		move.l	(dstPixelP), d0
		and.l	(maskPixelP), d0
		move.l	(maskPixelP)+, d1
		not.l	d1
		and.l	(srcPixelP)+, d1
		or.l	d1, d0
		move.l	d0, (dstPixelP)+
      	//  9
		move.l	(dstPixelP), d0
		and.l	(maskPixelP), d0
		move.l	(maskPixelP)+, d1
		not.l	d1
		and.l	(srcPixelP)+, d1
		or.l	d1, d0
		move.l	d0, (dstPixelP)+
      	//  8
		move.l	(dstPixelP), d0
		and.l	(maskPixelP), d0
		move.l	(maskPixelP)+, d1
		not.l	d1
		and.l	(srcPixelP)+, d1
		or.l	d1, d0
		move.l	d0, (dstPixelP)+
      	//  7
		move.l	(dstPixelP), d0
		and.l	(maskPixelP), d0
		move.l	(maskPixelP)+, d1
		not.l	d1
		and.l	(srcPixelP)+, d1
		or.l	d1, d0
		move.l	d0, (dstPixelP)+
			//  6
		move.l	(dstPixelP), d0
		and.l	(maskPixelP), d0
		move.l	(maskPixelP)+, d1
		not.l	d1
		and.l	(srcPixelP)+, d1
		or.l	d1, d0
		move.l	d0, (dstPixelP)+
      	//  5
		move.l	(dstPixelP), d0
		and.l	(maskPixelP), d0
		move.l	(maskPixelP)+, d1
		not.l	d1
		and.l	(srcPixelP)+, d1
		or.l	d1, d0
		move.l	d0, (dstPixelP)+
      	//  4
		move.l	(dstPixelP), d0
		and.l	(maskPixelP), d0
		move.l	(maskPixelP)+, d1
		not.l	d1
		and.l	(srcPixelP)+, d1
		or.l	d1, d0
		move.l	d0, (dstPixelP)+
      	//  3
		move.l	(dstPixelP), d0
		and.l	(maskPixelP), d0
		move.l	(maskPixelP)+, d1
		not.l	d1
		and.l	(srcPixelP)+, d1
		or.l	d1, d0
		move.l	d0, (dstPixelP)+
		//  2
		move.l	(dstPixelP), d0
		and.l	(maskPixelP), d0
		move.l	(maskPixelP)+, d1
		not.l	d1
		and.l	(srcPixelP)+, d1
		or.l	d1, d0
		move.l	d0, (dstPixelP)+
      	//  1
		move.l	(dstPixelP), d0
		and.l	(maskPixelP), d0
		move.l	(maskPixelP)+, d1
		not.l	d1
		and.l	(srcPixelP)+, d1
		or.l	d1, d0
		move.l	d0, (dstPixelP)+
	@loopEnd:
		subq.l	#1, d2
		bpl		@loopBase

		// now do any leftover bits
		move.l	numBytesPerRow, d2
		beq		@nextRow
		subq.l	#2, d2
		bmi		@moveByte
		move.w	(dstPixelP), d0
		and.w	(maskPixelP), d0
		move.w	(maskPixelP)+, d1
		not.w	d1
		and.w	(srcPixelP)+, d1
		or.w	d1, d0
		move.w	d0, (dstPixelP)+
		tst		d2
		beq		@nextRow
	@moveByte:
		move.b	(dstPixelP), d0
		and.b	(maskPixelP), d0
		move.b	(maskPixelP)+, d1
		not.b	d1
		and.b	(srcPixelP)+, d1
		or.b	d1, d0
		move.b	d0, (dstPixelP)+

	@nextRow:
		adda.l	srcRowStride, srcPixelP
		adda.l	srcRowStride, maskPixelP
		adda.l	dstRowStride, dstPixelP

		subq.w	#1, rowsToCopy
		bne		@forEachRow

	ASM_END
}
