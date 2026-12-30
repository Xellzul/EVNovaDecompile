/* SpriteWorld 2.3.1's SWFastLine.h, the 68k assembler entry points left out */
#ifndef __SWFASTLINE__
#define __SWFASTLINE__
typedef void (*BlitLineProcPtr)(FramePtr dstFrameP, Point srcPoint, Point dstPoint, Byte color);
typedef void (*CopyLineProcPtr)(FramePtr srcFrameP, FramePtr dstFrameP, Point srcPoint, Point dstPoint);

extern SW_FUNC void SWDrawLine(FramePtr dstFrameP, Point srcPoint, Point dstPoint, Byte color);
extern SW_FUNC void SWCopyLine(FramePtr srcFrameP, FramePtr dstFrameP, Point srcPoint, Point dstPoint);
extern SW_FUNC void SWDrawFrameRect(FramePtr dstFrameP, Rect *destRect, Byte color);
extern SW_FUNC void SWCopyFrameRect(FramePtr srcFrameP, FramePtr dstFrameP, Rect *destRect);
extern SW_FUNC void SWDrawLineInScrollingWorld(SpriteWorldPtr spriteWorldP, FramePtr dstFrameP,
	Point srcPoint, Point dstPoint, Byte color);
extern SW_FUNC void SWCopyLineInScrollingWorld(SpriteWorldPtr spriteWorldP, FramePtr srcFrameP,
	FramePtr dstFrameP, Point srcPoint, Point dstPoint, Rect *clipRectP);
extern SW_FUNC void SWDrawFrameRectInScrollingWorld(SpriteWorldPtr spriteWorldP, FramePtr dstFrameP,
	Rect *dstRectP, Byte color);
extern SW_FUNC void SWCopyFrameRectInScrollingWorld(SpriteWorldPtr spriteWorldP, FramePtr srcFrameP,
	FramePtr dstFrameP, Rect *dstRectP, Rect *clipRectP);

extern void BlitLine(FramePtr dstFrameP, Point srcPoint, Point dstPoint, Byte color);
extern void BPCopyLine(FramePtr srcFrameP, FramePtr dstFrameP, Point srcPoint, Point dstPoint);
extern void BlitWrappingLine(FramePtr dstFrameP, Point srcPoint, Point dstPoint, Byte color);
extern void BPCopyWrappingLine(FramePtr srcFrameP, FramePtr dstFrameP, Point srcPoint, Point dstPoint);
extern void BlitStraightLine(FramePtr dstFrameP, Point srcPoint, Point dstPoint, Byte color);
extern void BPCopyStraightLine(FramePtr srcFrameP, FramePtr dstFrameP, Point srcPoint, Point dstPoint);
extern void BlitStraightWrappingLine(FramePtr dstFrameP, Point srcPoint, Point dstPoint, Byte color);
extern void BPCopyStraightWrappingLine(FramePtr srcFrameP, FramePtr dstFrameP, Point srcPoint, Point dstPoint);
#endif
