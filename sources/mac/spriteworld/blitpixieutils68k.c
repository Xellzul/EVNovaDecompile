#include "macport.h"
#include "spriteworld.h"
#include "../include/blitpixie.h"

ASM_FUNC void BlitPixieMemCopy(
	unsigned char *dst,
	unsigned char *src,
	int bytes)
{
	ASM_BEGIN
	MOVE.L	  A2,-(SP)

	MOVEA.L	src,A0
	MOVEA.L	dst,A1
#if LONGINTS
	MOVE.L	bytes,D2
#else
	MOVE.W	bytes,D2
#endif

	MOVEQ     #15,D0
 	CLR.L     D1
	MOVE.W    D2,D1
    LSR.W     #2,D1
	AND.W	  D0,D1
    ADD.W	  D1,D1			// * sizeof("MOVE.L (A0)+,(A1)+")
	LEA		  @loopend,A2
	SUBA.L	  D1,A2
	MOVE.W    D2,D1
    LSR.W 	  #6,D1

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
		MOVE.W	D2,D0
   		ANDI.W  #2,D0
		BEQ.S	@skipword
		MOVE.W	(A0)+,(A1)+
  	@skipword:
		MOVE.W	D2,D0
   		ANDI.W  #1,D0
		BEQ.S	@skipbyte
  		MOVE.B	(A0)+,(A1)+
  	@skipbyte:

	MOVE.L	  (SP)+,A2
	ASM_END
}

ASM_FUNC void BlitPixieMemSet(
	unsigned char *dst,
	uint32_t value,
	int bytes)
{
	ASM_BEGIN

#if LONGINTS
	MOVE.L	bytes,D2
#else
	MOVE.W	bytes,D2
#endif

	MOVEQ     #15,D0
 	CLR.L     D1
	MOVE.W    D2,D1
    LSR.W     #2,D1
	AND.W	  D0,D1
    ADD.W	  D1,D1			// * sizeof("MOVE.L (A0)+,(A1)+")
	LEA		  @loopend,A1
	SUBA.L	  D1,A1
	MOVE.W    D2,D1
    LSR.W 	  #6,D1

	MOVE.L	  value,D0
	MOVEA.L	  dst,A0

			// main block copy loop
		JMP		(A1)
   @loopstart:
		MOVE.L	D0,(A0)+
		MOVE.L 	D0,(A0)+
		MOVE.L	D0,(A0)+
		MOVE.L 	D0,(A0)+
		MOVE.L	D0,(A0)+
		MOVE.L	D0,(A0)+
		MOVE.L	D0,(A0)+
		MOVE.L 	D0,(A0)+
		MOVE.L	D0,(A0)+
		MOVE.L	D0,(A0)+
		MOVE.L 	D0,(A0)+
		MOVE.L	D0,(A0)+
		MOVE.L	D0,(A0)+
		MOVE.L	D0,(A0)+
		MOVE.L 	D0,(A0)+
		MOVE.L	D0,(A0)+
	@loopend:
   		DBRA	D1,@loopstart

  			// do left-over bytes
		MOVE.W	D2,D1
   		ANDI.W  #2,D1
		BEQ.S	@skipword
		MOVE.W	D0,(A0)+
  	@skipword:
		ANDI.W  #1,D2
		BEQ.S	@skipbyte
  		MOVE.B	D0,(A0)+
  	@skipbyte:

	ASM_END
}
