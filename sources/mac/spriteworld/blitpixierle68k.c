#include "macport.h"
#include "spriteworld.h"
#include "../include/blitpixie.h"

ASM_FUNC void BlitPixieRLE(
	unsigned char *srcTokens,
	unsigned char *dstPixel,
	int32_t dstRowBytes)
{
	ASM_BEGIN

	MOVE.L	    A2,-(SP)

	MOVEA.L		srcTokens,A0
	MOVEA.L		dstPixel,A1
	MOVEA.L		A1,A2
	MOVE.L		dstRowBytes,D2

	CLR.L		D1

@tokenloop:
	MOVE.L		(A0)+,D0
	MOVE.L		D0,D1

	ROL.L		#32 - kTokenShift,D0
	ANDI.L		#kCountMask,D1

	CMPI.B		#kDrawPixelsToken,D0
	BNE			@notdraw

//================================================== Draw Pixels

	MOVE.W		D1,D0
	LSR.W		#4,D0
	BEQ.S		@noloops

	SUBQ.W		#1,D0
@loop:
	MOVE.L		(A0)+,(A1)+
	MOVE.L		(A0)+,(A1)+
	MOVE.L		(A0)+,(A1)+
	MOVE.L		(A0)+,(A1)+

	DBRA		D0,@loop
@noloops:

	MOVE.W		D1,D0
	ANDI.W		#8,D0
	BEQ.S		@not8
	MOVE.L		(A0)+,(A1)+
	MOVE.L		(A0)+,(A1)+
@not8:

	MOVE.W		D1,D0
	ANDI.W		#4,D0
	BEQ.S		@not4
	MOVE.L		(A0)+,(A1)+
@not4:

	MOVE.W		D1,D0
	ANDI.W		#2,D0
	BEQ.S		@not2
	MOVE.W		(A0)+,(A1)+
@not2:

	MOVE.W		D1,D0
	ANDI.W		#1,D0
	BEQ.S		@not1
	MOVE.B		(A0)+,(A1)+
@not1:

	MOVE.L		A0,D0
	ADDQ.L		#3,D0
	ANDI.W		#~3,D0
	MOVEA.L     D0,A0

	BRA			@tokenloop

@notdraw:
	CMPI.B		#kSkipPixelsToken,D0
	BNE			@notskip
//================================================== Skip Pixels

	ADDA.L		D1,A1

	BRA			@tokenloop

@notskip:
	CMPI.B		#kSingleColorToken,D0
	BNE			@notfill
//================================================== Fill Pixels

	MOVE.W		D1,D0
	LSR.W		#4,D0
	BEQ			@nofillloops

	SUBQ.W		#1,D0
@fillloop:
	MOVE.L		(A0),(A1)+
	MOVE.L		(A0),(A1)+
	MOVE.L		(A0),(A1)+
	MOVE.L		(A0),(A1)+

	DBRA		D0,@fillloop
@nofillloops:

	MOVE.W		D1,D0
	ANDI.W		#8,D0
	BEQ.S		@notfill8
	MOVE.L		(A0),(A1)+
	MOVE.L		(A0),(A1)+
@notfill8:

	MOVE.W		D1,D0
	ANDI.W		#4,D0
	BEQ.S		@notfill4
	MOVE.L		(A0),(A1)+
@notfill4:

	MOVE.W		D1,D0
	ANDI.W		#2,D0
	BEQ.S		@notfill2
	MOVE.W		(A0),(A1)+
@notfill2:

	MOVE.W		D1,D0
	ANDI.W		#1,D0
	BEQ.S		@notfill1
	MOVE.B		(A0),(A1)+
@notfill1:

	ADDQ.L		#4,A0

	BRA			@tokenloop

@notfill:
	CMPI.B		#kLineStartToken,D0
	BNE			@notline
//================================================== Line Start

	MOVEA.L		A2,A1
	ADDA.L		D2,A2

	BRA			@tokenloop

@notline:
	CMPI.B		#kEndShapeToken,D0
	BEQ			@end
//================================================== Shape Ends

@notend:
// _Debugger		// <-- unknown token encountered

@end:
	MOVE.L	    (SP)+,A2

	ASM_END
}

ASM_FUNC void BlitPixieRLEClipped(
	unsigned char *srcTokens,
	unsigned char *dstPixel,
	int32_t dstRowBytes,
	Rect *dstClipRect)
{
#define D_x				D3
#define D_y				D4
#define D_blocks		D5
#define D_extra			D6

#define D_clipTop		 (A3)
#define D_clipLeft		2(A3)
#define D_clipBottom	4(A3)
#define D_clipRight		6(A3)

	ASM_BEGIN

	MOVEM.L	  	D3-D6/A2-A3,-(SP)		// D0-D2,A0-A1 are volatile

	MOVEA.L		srcTokens,A0
	MOVEA.L		dstPixel,A1
	MOVEA.L		A1,A2
	MOVE.L		dstRowBytes,D2
	MOVEA.L		dstClipRect,A3

	MOVEQ		#0,D_y
	CLR.L		D1
	CLR.L		D_extra

@tokenloop:
	MOVE.L		(A0)+,D0
	MOVE.L		D0,D1
	ROL.L		#32 - kTokenShift,D0
	ANDI.L		#kCountMask,D1

	CMPI.B		#kDrawPixelsToken,D0
	BNE			@notdraw
//================================================== Draw Token

	MOVE.W		D_x,D0
	ADD.W		D1,D0
	SUBQ.W		#1,D0

	CMP.W		D_clipLeft,D_x
	BGE.S		@noleftclip
	CMP.W		D_clipLeft,D0
	BGT.S		@leftclip

@skipleft:
		// skip this run (totally outside)
	ADDA.L		D1,A0
	ADDA.L		D1,A1
	ADD.W		D1,D_x

	BRA			@skip

@leftclip:
		// clip left (clipLeft - x)
	MOVE.W		D_clipLeft,D_extra
	SUB.W		D_x,D_extra
	SUB.W		D_extra,D1

	ADDA.L		D_extra,A0
	ADDA.L		D_extra,A1
	ADD.W		D_extra,D_x

@noleftclip:
	MOVEQ		#0,D_extra

	CMP.W		D_clipRight,D0
	BLT.S		@norightclip

	CMP.W		D_clipRight,D_x
	BLT.S		@rightclip

@skipright:
	BRA			@skipleft

@rightclip:

		// clip right
	MOVE.W		D0,D_extra
	SUB.W		D_clipRight,D_extra

	SUB.W		D_extra,D1

@norightclip:
	MOVE.W		D1,D0
	LSR.W		#4,D0
	BEQ.S		@noloops

	SUBQ.W		#1,D0
@loop:
	MOVE.L		(A0)+,(A1)+
	MOVE.L		(A0)+,(A1)+
	MOVE.L		(A0)+,(A1)+
	MOVE.L		(A0)+,(A1)+

	DBRA		D0,@loop
@noloops:

	MOVE.W		D1,D0
	ANDI.W		#8,D0
	BEQ.S		@not8
	MOVE.L		(A0)+,(A1)+
	MOVE.L		(A0)+,(A1)+
@not8:

	MOVE.W		D1,D0
	ANDI.W		#4,D0
	BEQ.S		@not4
	MOVE.L		(A0)+,(A1)+
@not4:

	MOVE.W		D1,D0
	ANDI.W		#2,D0
	BEQ.S		@not2
	MOVE.W		(A0)+,(A1)+
@not2:

	MOVE.W		D1,D0
	ANDI.W		#1,D0
	BEQ.S		@not1
	MOVE.B		(A0)+,(A1)+
@not1:

	ADD.W		D1,D_x

		// adjust for right clipping
	ADDA.L		D_extra,A0
	ADDA.L		D_extra,A1
	ADD.W		D_extra,D_x

@skip:
	MOVE.L		A0,D0
	ADDQ.L		#3,D0
	ANDI.W		#~3,D0
	MOVEA.L     D0,A0

	BRA			@tokenloop

@notdraw:
	CMPI.B		#kSkipPixelsToken,D0
	BNE.S		@notskip
//================================================== Skip Pixels

	ADDA.L		D1,A1
	ADD.W		D1,D_x

	BRA			@tokenloop

@notskip:
	CMPI.B		#kSingleColorToken,D0
	BNE			@notfill
//================================================== Fill Pixels

	MOVE.W		D_x,D0
	ADD.W		D1,D0
	SUBQ.W		#1,D0

	CMP.W		D_clipLeft,D_x
	BGE.S		@noleftclipFill
	CMP.W		D_clipLeft,D0
	BGT.S		@leftclipFill

@skipleftFill:
		// skip this run (totally outside)
	ADDA.L		D1,A1
	ADD.W		D1,D_x

	ADDQ.L		#4,A0

	BRA			@tokenloop

@leftclipFill:
		// clip left (clipLeft - x)
	MOVE.W		D_clipLeft,D_extra
	SUB.W		D_x,D_extra
	SUB.W		D_extra,D1

	ADDA.L		D_extra,A1
	ADD.W		D_extra,D_x

@noleftclipFill:
	MOVEQ		#0,D_extra

	CMP.W		D_clipRight,D0
	BLT.S		@norightclipFill

	CMP.W		D_clipRight,D_x
	BLT.S		@rightclipFill

@skiprightFill:
	BRA			@skipleftFill

@rightclipFill:

		// clip right
	MOVE.W		D0,D_extra
	SUB.W		D_clipRight,D_extra

	SUB.W		D_extra,D1

@norightclipFill:

	MOVE.W		D1,D0
	LSR.W		#4,D0
	BEQ.S		@noloopsFill

	SUBQ.W		#1,D0
@loopFill:
	MOVE.L		(A0),(A1)+
	MOVE.L		(A0),(A1)+
	MOVE.L		(A0),(A1)+
	MOVE.L		(A0),(A1)+

	DBRA		D0,@loopFill
@noloopsFill:

	MOVE.W		D1,D0
	ANDI.W		#8,D0
	BEQ.S		@notFill8
	MOVE.L		(A0),(A1)+
	MOVE.L		(A0),(A1)+
@notFill8:

	MOVE.W		D1,D0
	ANDI.W		#4,D0
	BEQ.S		@notFill4
	MOVE.L		(A0),(A1)+
@notFill4:

	MOVE.W		D1,D0
	ANDI.W		#2,D0
	BEQ.S		@notFill2
	MOVE.W		(A0),(A1)+
@notFill2:

	MOVE.W		D1,D0
	ANDI.W		#1,D0
	BEQ.S		@notFill1
	MOVE.B		(A0),(A1)+
@notFill1:

	ADD.W		D1,D_x

		// adjust for right clipping
	ADDA.L		D_extra,A1
	ADD.W		D_extra,D_x

	ADDQ.L		#4,A0

	BRA			@tokenloop

@notfill:
	CMPI.B		#kLineStartToken,D0
	BNE.S		@notstart
//================================================== Line Start

	CMP.W	D_clipTop,D_y
	BGE.S	@notabove
	ADDA.L	D1,A0			// skip line if above clip
@notabove:
	CMP.W	D_clipBottom,D_y
	BGE		@end			// end if below clip

	MOVEQ	#0,D_x
	ADDQ.W	#1,D_y

	MOVEA.L	A2,A1
	ADDA.L	D2,A2

	BRA		@tokenloop

@notstart:
	CMPI.B		#kEndShapeToken,D0
	BEQ			@end

@notend:
// _Debugger		// <-- unknown token encountered

@end:
//================================================== End Shape Token

	MOVEM.L	  (SP)+,D3-D6/A2-A3
	ASM_END
}
