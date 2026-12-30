#include "macport.h"
#include "spriteworld.h"
#include "../include/blitpixie.h"

// NOTE:	assumes bytes, rows > 0 (otherwise overflow)

#define SMALL			32		// maximum byte width for small blits

// three blitters in one: MOVE16 on a 68040 when everything is aligned, else MOVE.L unrolled by "Duff's Device", and one with less setup for small blits

ASM_FUNC void BlitPixieRect(
	unsigned char *srcPixelP,
	unsigned char *dstPixelP,
	int32_t srcOffset,
	int32_t dstOffset,
	unsigned short numBytesPerRow,
	unsigned short rowsToCopy)
{
	#define D_srcBytes	D2
	#define D_dstBytes	D3
	#define D_bytes		D4
	#define D_y			D5
	#define D_align		D6

	ASM_BEGIN

	MOVEM.L	  D3-D6/A2,-(SP)

	MOVEM.L	  srcPixelP,A0-A1
	MOVEM.L   srcOffset,D2-D3
	MOVEM.W   numBytesPerRow,D4-D5

	EXT.L	  D_bytes
	CMPI.W    ASM_NUM(SMALL),D_bytes
	BCS	  	  @small		// big enough ?

		// check for proper processor
	CMP.W	  #k68040,gBlitPixieProcessorType
	BNE		  @not68040

		// check for proper alignment
	MOVE.W	  A0,D0
	MOVE.W	  A1,D1
	ANDI.W	  #0x0F,D0
	ANDI.W	  #0x0F,D1
	CMP.W     D0,D1
	BNE       @not68040		// aligned to same 16-bit ?
	OR.W      D1,D0
	ANDI.W	  #0x03,D0
	BNE       @not68040		// aligned to word ?
	MOVE.W	  D_srcBytes,D0
	OR.W	  D_dstBytes,D0
	ANDI.W	  #0x0F,D0
	BNE       @not68040		// rowBytes aligned to 16-bit ?
	MOVE.W	  D_bytes,D0
	ANDI.W	  #0x03,D0
	BNE	  	  @not68040		// whole words ?

@do68040:

	// MOVE16 ---------------------------------------------------------------------------

	MOVEQ     #15,D0
 	CLR.L     D1

	SUB.L	  D_bytes,D_srcBytes
	SUB.L	  D_bytes,D_dstBytes

 	MOVE.W    A1,D_align		// align words (0-3)
 	NEG.W     D_align
 	AND.W     D0,D_align
	SUB.W	  D_align,D_bytes
    LSR.W 	  #2,D_align

 	MOVE.W    D_bytes,D1
    LSR.W     #4,D1
	AND.W	  D0,D1
    LSL.W	  #2,D1				// * sizeof("MOVE16 (A0)+,(A1)+")
	LEA		  @loopend16,A2
	SUBA.L	  D1,A2
	MOVE.W    D_bytes,D1
    LSR.W 	  #8,D1

    LSR.W 	  #2,D_bytes		// leftover words (0-3)
	ANDI.W    #3,D_bytes

@rowloop16:

 			// aligning loop
 		MOVE.W	D_align,D0
 		BRA.S	@prewordloopend16
   	@prewordloopstart16:
   		MOVE.L	(A0)+,(A1)+
     @prewordloopend16:
   		DBRA	D0,@prewordloopstart16

			// main block copy loop
		MOVE.W	D1,D0
   		JMP		(A2)
   @loopstart16:
	/*	MOVE16	(A0)+,(A1)+		*/		DC.L	0xF6209000
	/*	MOVE16	(A0)+,(A1)+		*/		DC.L	0xF6209000
	/*	MOVE16	(A0)+,(A1)+		*/		DC.L	0xF6209000
	/*	MOVE16	(A0)+,(A1)+		*/		DC.L	0xF6209000
	/*	MOVE16	(A0)+,(A1)+		*/		DC.L	0xF6209000
	/*	MOVE16	(A0)+,(A1)+		*/		DC.L	0xF6209000
	/*	MOVE16	(A0)+,(A1)+		*/		DC.L	0xF6209000
	/*	MOVE16	(A0)+,(A1)+		*/		DC.L	0xF6209000
	/*	MOVE16	(A0)+,(A1)+		*/		DC.L	0xF6209000
	/*	MOVE16	(A0)+,(A1)+		*/		DC.L	0xF6209000
	/*	MOVE16	(A0)+,(A1)+		*/		DC.L	0xF6209000
	/*	MOVE16	(A0)+,(A1)+		*/		DC.L	0xF6209000
	/*	MOVE16	(A0)+,(A1)+		*/		DC.L	0xF6209000
	/*	MOVE16	(A0)+,(A1)+		*/		DC.L	0xF6209000
	/*	MOVE16	(A0)+,(A1)+		*/		DC.L	0xF6209000
	/*	MOVE16	(A0)+,(A1)+		*/		DC.L	0xF6209000
	@loopend16:
   		DBRA	D0,@loopstart16

 			// left-over words loop
 		MOVE.W	D_bytes,D0
 		BRA.S	@postwordloopend16
   	@postwordloopstart16:
   		MOVE.L	(A0)+,(A1)+
    @postwordloopend16:
   		DBRA	D0,@postwordloopstart16

    ADDA.L      D_srcBytes,A0
	ADDA.L      D_dstBytes,A1

	SUBQ.W     #1,D_y
    BNE.S      @rowloop16

	BRA		   @end

@not68040:

	// MOVE.L ---------------------------------------------------------------------------

	MOVEQ     #15,D0
 	CLR.L     D1

 	SUB.L	  D_bytes,D_srcBytes
	SUB.L	  D_bytes,D_dstBytes

 	MOVE.W    D_bytes,D1
    LSR.W     #2,D1
	AND.W	  D0,D1
    ADD.W	  D1,D1			// * sizeof("MOVE.L (A0)+,(A1)+")
	LEA		  @loopend,A2
	SUBA.L	  D1,A2
	MOVE.W    D_bytes,D1
    LSR.W 	  #6,D1

	MOVE.W    D_bytes,D_align
	ANDI.W	  #2,D_align
	ANDI.W    #1,D_bytes

@rowloop:

			// main block copy loop
		MOVE.W	D1,D0
   		JMP		(A2)
   @loopstart:
		MOVE.L	(A0)+,(A1)+
		MOVE.L 	(A0)+,(A1)+
		MOVE.L	(A0)+,(A1)+
		MOVE.L 	(A0)+,(A1)+
		MOVE.L	(A0)+,(A1)+
		MOVE.L	(A0)+,(A1)+
		MOVE.L	(A0)+,(A1)+
		MOVE.L 	(A0)+,(A1)+
		MOVE.L	(A0)+,(A1)+
		MOVE.L	(A0)+,(A1)+
		MOVE.L 	(A0)+,(A1)+
		MOVE.L	(A0)+,(A1)+
		MOVE.L	(A0)+,(A1)+
		MOVE.L	(A0)+,(A1)+
		MOVE.L 	(A0)+,(A1)+
		MOVE.L	(A0)+,(A1)+
	@loopend:
   		DBRA	D0,@loopstart

  			// do left-over bytes
		TST.W	D_align
		BEQ.S	@skipword
		MOVE.W	(A0)+,(A1)+
  	@skipword:
		TST.W	D_bytes
  		BEQ.S	@skipbyte
  		MOVE.B	(A0)+,(A1)+
  	@skipbyte:

    ADDA.L      D_srcBytes,A0
	ADDA.L      D_dstBytes,A1

	SUBQ.W     #1,D_y
    BNE.S      @rowloop

	BRA        @end

@small:

	// SMALL ----------------------------------------------------------------------------

	SUB.L	  D_bytes,D_srcBytes
	SUB.L	  D_bytes,D_dstBytes

	MOVE.W    D_bytes,D1
	LSR.W     #2,D1
	MOVE.W    D_bytes,D_align
	ANDI.W	  #2,D_align
	ANDI.W    #1,D_bytes

@smallrowloop:

		// words loop
	MOVE.W	D1,D0
	BRA.S	@smallwordloopend
@smallwordloopstart:
	MOVE.L	(A0)+,(A1)+
@smallwordloopend:
	DBRA	D0,@smallwordloopstart

		// do left-over bytes
	TST.W	D_align
	BEQ.S	@smallskipword
	MOVE.W	(A0)+,(A1)+
@smallskipword:
	TST.W	D_bytes
	BEQ.S	@smallskipbyte
	MOVE.B	(A0)+,(A1)+
@smallskipbyte:

    ADDA.L     D_srcBytes,A0
	ADDA.L     D_dstBytes,A1

	SUBQ.W     #1,D_y
    BNE.S      @smallrowloop

@end:

	// END ------------------------------------------------------------------------------

	MOVEM.L	  (SP)+,D3-D6/A2

	ASM_END
}
