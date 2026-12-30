/* the SpriteWorld fork */
#ifndef SPRITEWORLD_H
#define SPRITEWORLD_H
#include "gametypes.h"
#include "macport.h"

#ifdef __cplusplus
extern "C" {
#endif

/* a frame's mask kinds: an enum (an int) on mac, a byte on the win port */
#if TARGET_OS_MAC
typedef enum MaskType {
    kNoMask = 0,
    kPixelMask = 1,
    kRegionMask = 2,
    kFatMask = (kPixelMask + kRegionMask),
    kSolidMask = 4
} MaskType;
#else
typedef unsigned char MaskType;
#define kNoMask                 0
#define kPixelMask              1
#define kRegionMask             2
#define kSolidMask              4
#endif
#define kCreateGWorld           true

/* SpriteWorld's error codes */
enum {
    kSystemTooOldErr = 100,
    kMaxFramesErr,
    kInvalidFramesIndexErr,
    kNotCWindowErr,
    kNilParameterErr,
    kWrongDepthErr,
    kWrongMaskErr,
    kOutOfRangeErr,
    kTilingNotInitialized,
    kTilingAlreadyInitialized,
    kNullTileMapErr,
    kTileMapNotLockedErr,
    kAlreadyCalledErr,
    kSpriteNotCompiledErr,
    kBadParameterErr,
    kSpriteAlreadyInLayer,
    kNilFrameErr,
    kNotLockedErr,
    k68kOnlyErr
};

/* the sprite world */
extern SW_FUNC OSErr SWCreateSpriteWorldFromWindow(SpriteWorldPtr *spriteWorldP,
        CWindowPtr srcWindowP, Rect *worldRectP, Rect *offscreenRectP,
        short maxDepth);
extern SW_FUNC void SWAnimateSpriteWorld(SpriteWorldPtr spriteWorldP);
extern SW_FUNC void SWProcessSpriteWorld(SpriteWorldPtr spriteWorldP);
extern SW_FUNC void SWUpdateSpriteWorld(SpriteWorldPtr spriteWorldP,
                                Boolean updateWindow);
extern SW_FUNC void SWLockSpriteWorld(SpriteWorldPtr spriteWorldP);
extern SW_FUNC void SWSetPortToBackground(SpriteWorldPtr spriteWorldP);
extern SW_FUNC Boolean SWIsWindowInForeground(SpriteWorldPtr spriteWorldP);
extern SW_FUNC OSErr SWFlagRectAsChanged(SpriteWorldPtr spriteWorldP, Rect *theChangedRect);
extern SW_FUNC void SWHideAllSprites(SpriteWorldPtr spriteWorldP);

/* layers */
extern SW_FUNC OSErr SWCreateSpriteLayer(SpriteLayerPtr *spriteLayerP);
extern SW_FUNC void SWDisposeSpriteLayer(SpriteLayerPtr *spriteLayerPP);
extern SW_FUNC void SWLockSpriteLayer(SpriteLayerPtr spriteLayerP);
extern SW_FUNC void SWUnlockSpriteLayer(SpriteLayerPtr spriteLayerP);
extern SW_FUNC void SWAddSpriteLayer(SpriteWorldPtr spriteWorldP,
                          SpriteLayerPtr newSpriteLayerP);
extern SW_FUNC void SWRemoveSpriteLayer(SpriteWorldPtr spriteWorldP,
                          SpriteLayerPtr oldSpriteLayerP);
extern SW_FUNC void SWCollideSpriteLayer(SpriteWorldPtr spriteWorldP, SpriteLayerPtr srcSpriteLayerP,
                          SpriteLayerPtr dstSpriteLayerP);
extern SW_FUNC void SWSetLayerCallBack(SpriteLayerPtr spriteLayerP,
        CallBackPtr callBack);

/* frames */
extern SW_FUNC OSErr SWCreateFrame(GDHandle theGDH, FramePtr *newFrameP, Rect *frameRect,
        short depth, unsigned char createGWorld);
extern SW_FUNC Boolean SWDisposeFrame(FramePtr *oldFramePP);
extern SW_FUNC void SWDisposeWindowFrame(FramePtr *oldFramePP);
extern SW_FUNC void SWLockWindowFrame(FramePtr windowFrameP);
extern SW_FUNC void SWSetPortToFrame(FramePtr dstFrameP);
extern SW_FUNC void SWInitializeFrame(FramePtr tempFrameP);
extern SW_FUNC void SWLockFrame(FramePtr srcFrameP);
extern SW_FUNC void SWUnlockFrame(FramePtr srcFrameP);
extern SW_FUNC void SWInvertGWorld(GWorldPtr gWorldP);
extern SW_FUNC void SWInvertRect(GWorldPtr gWorldP, Rect *rectP);

/* sprites */
extern SW_FUNC OSErr SWCloneSprite(SpritePtr cloneSpriteP, SpritePtr *newSpriteP,
                           void *spriteStorageP);
extern SW_FUNC OSErr SWCreateEmptySprite(SpritePtr *newSpriteP,
                                 void *spriteStorageP);
extern SW_FUNC OSErr SWCreateSpriteFromCicnResource(SpriteWorldPtr destSpriteWorldP, SpritePtr *newSpriteP,
                                 void *spriteStorageP, short cIconID, short maxFrames,
                                 MaskType maskType);
extern SW_FUNC OSErr SWRemoveSprite(SpritePtr oldSpriteP);
extern SW_FUNC void SWUnlockSprite(SpritePtr srcSpriteP);
extern SW_FUNC void SWDisposeSprite(SpritePtr *deadSpritePP);
extern SW_FUNC OSErr SWCreateSprite(SpritePtr *newSpriteP, void *spriteStorageP,
                            short maxFrames);
extern SW_FUNC OSErr SWAddFrame(SpritePtr srcSpriteP, FramePtr newFrameP);
extern SW_FUNC OSErr SWAddSprite(SpriteLayerPtr spriteLayerP, SpritePtr newSpriteP);
extern SW_FUNC OSErr SWCreateFrameFromCicnResource(SpriteWorldPtr destSpriteWorld,
        FramePtr *newFrameP, short iconResID,
        MaskType maskType);
#if NOVA_VER <= 10010 /* the 1.1.1 Setup.c calls it undeclared (implicit int) */
extern SW_FUNC OSErr SWCreateRLEData(SpritePtr srcSpriteP, short requestedDepth);
#endif
extern SW_FUNC void SWSetBackgroundColor(SpriteWorldPtr spriteWorldP,
                          RGBColor *color);
extern SW_FUNC void SWSetSpriteCollideProc(SpritePtr srcSpriteP,
                          CollideProcPtr collideProc);
extern SW_FUNC OSErr SWCreateSpriteFromRLEResource(SpritePtr *newSpriteP, void *spriteStorageP,
                          short rleResID, short maxFrames, short mask);
extern SW_FUNC OSErr SWCreateSpriteFromSinglePictXY(SpriteWorldPtr destSpriteWorldP,
                          SpritePtr *newSpriteP, void *spriteStorageP, short pictResID,
                          short maskResID, short frameWidth, short frameHeight,
                          short borderWidth, short borderHeight, short maxFrames,
                          MaskType maskType);
extern SW_FUNC void SWWindowMoved(SpriteWorldPtr spriteWorldP);
extern Boolean sw_depth_ok(SpriteWorldPtr spriteWorldP);
extern OSErr SWCloneFramesFromMaster(SpritePtr dstSpriteP, SpritePtr masterSpriteP);
extern SW_FUNC void SWSetSpriteFrameRange(SpritePtr srcSpriteP, short firstFrameIndex,
                                  short lastFrameIndex);
extern SW_FUNC void SWTempSpriteMoveProc(SpritePtr srcSpriteP);
extern SW_FUNC OSErr SWSetSpriteDrawProc(SpritePtr srcSpriteP,
                                 DrawProcPtr drawProc);
extern SW_FUNC void SWLockSprite(SpritePtr srcSpriteP);
/* the RLE blitters' rectangle and point: ints in win 1.0.6, left before top; the Mac types from 1.0.8 on */
#if !TARGET_OS_MAC && NOVA_VER <= 10006
typedef IntRect RLERect;
typedef struct RLEPoint {
    int h;
    int v;
} RLEPoint;
#else
typedef Rect RLERect;
typedef Point RLEPoint;
#endif
extern SW_FUNC Boolean SWRLECollision(SpritePtr srcSpriteP,
                           SpritePtr dstSpriteP);
extern SW_FUNC Boolean SWRLECollisionWithPoint(SpritePtr srcSpriteP,
                                    RLEPoint *testPoint);
extern SW_FUNC Boolean SWRadiusCollision(SpritePtr srcSpriteP,
                              SpritePtr dstSpriteP);
extern SW_FUNC Boolean SWIsSpriteInRect(SpritePtr srcSpriteP,
                             Rect *testRect);
extern SW_FUNC void SWStdSpriteDrawProc(FramePtr srcFrameP, FramePtr dstFrameP,
                                Rect *srcRect, Rect *dstRect);

/* draw procs */
extern SW_FUNC void SWCopyBitsDrawProc(FramePtr srcFrameP, FramePtr dstFrameP,
                               Rect *srcRect, Rect *dstRect);
extern SW_FUNC void BlitPixieRLEDrawProc(FramePtr srcFrameP, FramePtr dstFrameP,
                                 Rect *srcRect, Rect *dstRect);
extern SW_FUNC void BlitPixieRectDrawProc(FramePtr srcFrameP, FramePtr dstFrameP,
                                 Rect *srcRect, Rect *dstRect);
extern SW_FUNC void BlitPixieRLETranslucentDrawProc(FramePtr srcFrameP, FramePtr dstFrameP,
                                 Rect *srcRect, Rect *dstRect);
extern SW_FUNC void BlitPixieFloatingRectDrawProc(FramePtr srcFrameP, FramePtr dstFrameP,
                                 Rect *srcRect, Rect *dstRect, short level,
                                 int32_t backgroundValue);
extern SW_FUNC void BlitPixieMaskDrawProc(FramePtr srcFrameP, FramePtr dstFrameP,
                                 Rect *srcRect, Rect *dstRect);
extern SW_FUNC void BlitPixiePartialMaskDrawProc(FramePtr srcFrameP, FramePtr dstFrameP,
                                 Rect *srcRect, Rect *dstRect);
extern SW_FUNC Boolean BlitPixieRLECollisionProc(SpritePtr srcSpriteP, SpritePtr dstSpriteP,
                                 RLERect *srcRect, RLERect *dstRect);
extern SW_FUNC Boolean BlitPixieRLEPointCollisionProc(SpritePtr srcSpriteP, RLEPoint *testPoint,
                                 Rect *destRect);
extern SW_FUNC void BlitCopyLine(FramePtr srcFrameP, FramePtr dstFrameP,
                                 Point srcPoint, Point dstPoint);
extern SW_FUNC void CopyLine(FramePtr srcFrameP, FramePtr dstFrameP,
                                 Point srcPoint, Point dstPoint);
extern SW_FUNC void BlitTranslucentLine(FramePtr dstFrameP, Point srcPoint, Point dstPoint,
                                 uint32_t color, uint32_t alpha, uint32_t dstShade,
                                 uint32_t srcRamp, uint32_t dstRamp);
extern void DrawBeam(FramePtr dstFrameP, Point srcPoint, Point dstPoint, uint32_t color,
                     short halfWidth, uint32_t coronaColor, short fadeStep);
extern void DrawLightningBeam(FramePtr dstFrameP, FramePtr windowFrameP, Point srcPoint, Point dstPoint,
                              uint32_t color, short width, short segPercent, short jitter,
                              short shade);
extern void EraseBeam(FramePtr srcFrameP, FramePtr dstFrameP, Point srcPoint, Point dstPoint,
                      short halfWidth, short fadeStep);
extern void EraseLightningBeam(FramePtr srcFrameP, FramePtr dstFrameP,
                               Point srcPoint, Point dstPoint,
                               short halfWidth, short segPercent, short jitter);
extern short GetGDeviceDepth(GDHandle theGDH);
extern SW_FUNC void MoveParticles(void);
extern SpritePtr gSWCurrentSpriteBeingDrawn;            /* 0x00870da8 */
extern SpriteWorldPtr gSWCurrentSpriteWorld;            /* 0x008706f0 */

/* the rect blitters: whole-rect copies, src first */
extern void BlitPixieRect(unsigned char *srcPixels, unsigned char *dstPixels,
        int32_t srcRowBytes, int32_t dstRowBytes, unsigned short byteWidth,
        unsigned short numRows);
extern void BlitPixieFloatingRect(unsigned char *srcPixels, unsigned char *dstPixels,
        int32_t srcRowBytes, int32_t dstRowBytes, unsigned short byteWidth,
        unsigned short numRows, unsigned short level);
#if SW_68K
extern void BlitPixieAllBitRect(unsigned char *srcPixelP, unsigned char *dstPixelP,
        uint32_t srcRowStride, uint32_t dstRowStride, uint32_t numBytesPerRow, uint32_t rowsToCopy,
        uint32_t srcExtraStart, uint32_t dstExtraStart, uint32_t dstExtraEnd);
extern void BlitPixieAllBitMask(unsigned char *srcPixelP, unsigned char *dstPixelP, unsigned char *maskPixelP,
        uint32_t srcRowStride, uint32_t dstRowStride, uint32_t numBytesPerRow, uint32_t rowsToCopy,
        uint32_t srcExtraStart, uint32_t dstExtraStart, uint32_t dstExtraEnd);
extern void BlitPixieAllBitPartialMask(unsigned char *srcPixelP, unsigned char *dstPixelP, unsigned char *maskPixelP,
        uint32_t srcRowStride, uint32_t dstRowStride, uint32_t numBytesPerRow, uint32_t rowsToCopy,
        uint32_t srcExtraStart, uint32_t dstExtraStart, uint32_t dstExtraEnd);
#endif
extern void BlitPixieMask(unsigned char *srcPixels, unsigned char *dstPixels,
        unsigned char *maskPixels, uint32_t srcRowBytes, uint32_t dstRowBytes,
        unsigned short byteWidth, unsigned short numRows);
extern void BlitPixiePartialMask(unsigned char *srcPixels, unsigned char *dstPixels,
        unsigned char *maskPixels, uint32_t srcRowBytes, uint32_t dstRowBytes,
        unsigned short byteWidth, unsigned short numRows);
extern Boolean BlitPixieRLECollision(unsigned char *srcTokens, unsigned char *dstTokens,
        RLERect *srcRect, RLERect *dstRect);
extern Boolean BlitPixieRLECollisionWithPoint(unsigned char *srcTokens, RLEPoint *testPoint,
        RLERect *srcRect);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
extern OSErr BlitPixieRLEParsePixels(unsigned char *srcStartAddrP, unsigned char *maskStartAddrP,
        uint32_t rowBytes, unsigned short numBytesPerRow, unsigned short numberOfScanLines,
        unsigned short depth, void **newPixCode, int32_t *newPixCodeSize);
#else
extern OSErr BlitPixieRLEParsePixels(unsigned char *srcStartAddrP, unsigned char *maskStartAddrP,
        uint32_t rowBytes, unsigned short numBytesPerRow, unsigned short numberOfScanLines,
        unsigned short depth, void ***newPixCode);
#endif

/* the RLE blitters: token stream in, one sprite each */
extern void BlitPixieRLETranslucent(unsigned char *srcTokens, unsigned char *dstPixel,
                            int32_t dstRowBytes);
extern void BlitPixieRLEAddOver(unsigned char *srcTokens, unsigned char *dstPixel,
                            int32_t dstRowBytes);
extern void BlitPixieRLETranslucent8(unsigned char *srcTokens, unsigned char *dstPixel,
                            int32_t dstRowBytes);
extern void BlitPixieRLEAddOver8(unsigned char *srcTokens, unsigned char *dstPixel,
                            int32_t dstRowBytes);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
extern void BlitPixieRLETranslucentClipped(unsigned char *srcTokens, unsigned char *dstPixel,
                            int32_t dstRowBytes, RLERect *dstClipRect, int pixelBytes);
extern void BlitPixieRLEAddOverClipped(unsigned char *srcTokens, unsigned char *dstPixel,
                            int32_t dstRowBytes, RLERect *dstClipRect, int pixelBytes);
extern void BlitPixieRLETranslucentClipped8(unsigned char *srcTokens, unsigned char *dstPixel,
                            int32_t dstRowBytes, RLERect *dstClipRect, int pixelBytes);
extern void BlitPixieRLEAddOverClipped8(unsigned char *srcTokens, unsigned char *dstPixel,
                            int32_t dstRowBytes, RLERect *dstClipRect, int pixelBytes);
#else
extern void BlitPixieRLETranslucentClipped(unsigned char *srcTokens, unsigned char *dstPixel,
                            int32_t dstRowBytes, Rect *dstClipRect);
extern void BlitPixieRLEAddOverClipped(unsigned char *srcTokens, unsigned char *dstPixel,
                            int32_t dstRowBytes, Rect *dstClipRect);
extern void BlitPixieRLETranslucentClipped8(unsigned char *srcTokens, unsigned char *dstPixel,
                            int32_t dstRowBytes, Rect *dstClipRect);
extern void BlitPixieRLEAddOverClipped8(unsigned char *srcTokens, unsigned char *dstPixel,
                            int32_t dstRowBytes, Rect *dstClipRect);
#endif

/* the pixie blitters: one scanline each, dst first */
#if NOVA_VER <= 10010 || !defined(SW_DEFINES_FLOATINGRECT8) /* BlitPixieRect.o calls it undeclared */
#if !TARGET_OS_MAC && NOVA_VER <= 10006
extern void BlitPixieTranslucentClearCopy8(unsigned char *dst,
        unsigned char *src, int bytes,
        uint32_t clearValue);
#else
extern void BlitPixieTranslucentClearCopy8(unsigned char *dst,
        unsigned char *src, int bytes,
        unsigned char clearValue);
#endif
#endif
#if NOVA_VER > 10010 && !defined(SW_DEFINES_FLOATINGRECT8)
extern void BlitPixieFloatingRect8(); /* the fork calls it with no prototype in scope */
#else
extern void BlitPixieFloatingRect8(unsigned char *srcPixels,
        unsigned char *dstPixels, uint32_t srcRowBytes, uint32_t dstRowBytes,
        unsigned short byteWidth, unsigned short numRows,
        unsigned short backgroundValue);
#endif
extern void BlitPixieMemCopy(unsigned char *dst, unsigned char *src,
                             int bytes);
extern void BlitPixieMemSet(unsigned char *dst, uint32_t value,
                            int bytes);
extern void BlitPixieAddOverCopy(unsigned char *dst, unsigned char *src,
                                 int bytes);
extern void BlitPixieAddOverCopy8(unsigned char *dst, unsigned char *src,
                                  int bytes);
extern void BlitPixieTranslucentCopy(unsigned char *dst, unsigned char *src,
                                     int bytes);
extern void BlitPixieTranslucentCopy8(unsigned char *dst, unsigned char *src,
                                      int bytes);
extern void BlitPixieTranslucentBiasCopy8(unsigned char *dst, unsigned char *src,
                                          int bytes);
extern void BlitPixieRLE(unsigned char *srcTokens, unsigned char *dstPixel,
                         int32_t dstRowBytes);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
extern void BlitPixieRLEClipped(unsigned char *srcTokens, unsigned char *dstPixel,
                                int32_t dstRowBytes, RLERect *dstClipRect, int pixelBytes);
#else
extern void BlitPixieRLEClipped(unsigned char *srcTokens, unsigned char *dstPixel,
                                int32_t dstRowBytes, Rect *dstClipRect);
#endif
extern uint32_t fix_power_of_two(uint32_t level);
#if !TARGET_OS_MAC
extern GDHandle GetMainDevice(void);
#endif

/* the blitters' shared state */
#pragma cplusplus on
EXTERN_CPP_BEGIN
extern uint32_t alpha;                              /* 0x007ceac8 */
extern uint32_t alphaR;                             /* 0x007ceacc */
extern uint32_t alphaG;                             /* 0x007cead0 */
extern uint32_t alphaB;                             /* 0x007cead4 */
extern uint32_t overR;                              /* 0x007cead8 */
extern uint32_t overG;                              /* 0x007ceadc */
extern uint32_t overB;                              /* 0x007ceae0 */
extern uint32_t overBias;                           /* 0x007ceae4 */
extern short scaleR;                                /* 0x007ceae8 */
extern short scaleG;                                /* 0x007ceaea */
extern short scaleB;                                /* 0x007ceaec */
extern uint32_t biasColor;                          /* 0x007ceaf0 */
#define kAlphaLevels 5                              /* the blend levels of the 8-bit blits, the last one full */
extern unsigned char *alphaTable[kAlphaLevels][256]; /* 0x007ceaf4 */
EXTERN_CPP_END
#pragma cplusplus reset

/* translucent blends */
#if TARGET_OS_MAC && (NOVA_VER > 10010 || defined(SW_DEFINES_TRANS))
#ifndef SW_DEFINES_TRANS
extern char Trans8Bit(uint32_t src, uint32_t dst, int32_t alpha);
extern unsigned short Trans16Bit(uint32_t src, uint32_t dst, int32_t alpha);
#endif
#else
static inline char Trans8Bit(char src, char dst, uint32_t alpha)
{
    /* BUG: src and dst are signed: a pixel above 127 reads before its row */
    /* BUG: any alpha above 3 skips the blend, so (31 - alpha) >> 3 only ever selects row 3 */
    if (alpha > 3)
        return src;
    return alphaTable[(31 - alpha) >> 3][src][dst];
}

static inline unsigned short Trans16Bit(uint32_t src, uint32_t dst, uint32_t alpha)
{
    uint32_t srcSplit, dstSplit, blended;

    srcSplit = SW_SPLIT15(src);
    dstSplit = SW_SPLIT15(dst);
    blended = srcSplit * alpha + dstSplit * (32 - alpha);
    return ((blended >> 5) & 0x7c1f) | ((blended >> 20) & 0x3e0);
}
#endif


/* lines */
extern SW_FUNC void DrawTranslucentLine(FramePtr dstFrameP, Point srcPoint, Point dstPoint,
                                uint32_t color, short srcShade, short dstShade,
                                short srcRamp, short dstRamp);
extern SW_FUNC Boolean SWClipLineWithRect(Point *srcPoint, Point *dstPoint, Rect *clipRectP);

#if SW_68K
/* the blitters need 32-bit addresses; a 68k mac may stand in 24-bit mode */
#define START_32_BIT_MODE \
    { \
        SInt8 mmuMode; \
        if (gSWmmuMode != true32b) { \
            mmuMode = true32b; \
            SwapMMUMode(&mmuMode); \
        }
#define END_32_BIT_MODE \
        if (gSWmmuMode != true32b) { \
            SwapMMUMode(&mmuMode); \
        } \
    }
#else
#define START_32_BIT_MODE
#define END_32_BIT_MODE
#endif

/* errors */
typedef void (*CleanUpCallBackPtr)(void);
/* an SW_ASSERT site: the fork file's name and line, which differ per build. SW_LINE1010, set per
   umbrella, takes a 1.1.1 line to 1.0.10's; SW_LINEWIN takes a 1.0.10 win line to an older one's */
#if TARGET_OS_MAC && NOVA_VER <= 10010
#ifndef SW_LINE1010
#define SW_LINE1010(n) (n)
#endif
#define SW_LINE(n) SW_LINE1010(n)
#else
#ifndef SW_LINEWIN
#define SW_LINEWIN(n) (n)
#endif
#define SW_LINE(n) SW_LINEWIN(n)
#endif
#if TARGET_OS_MAC && NOVA_VER > 10010
#define kSWSourceDir "/Users/jerome/Ambrosia/ev_nova1.1.0/sources/3rdparty/ev_nova/__obsolete__/Libraries/SpriteWorld 2.3.1/SpriteWorld Files/Sources/"
#else
#define kSWSourceDir ""
#endif
#if TARGET_OS_MAC
#define SW_LINES(winLine, macLine) macLine
extern Rect *GetRgnBBox(RgnHandle rgn);
/* an engine assert site: the 1.1.1 build machine's engine path and line */
#define EV_ASSERT_FAIL(file, winLine, macLine) SWAssertFail(kEngineSourceDir file, SW_LINE(macLine))
#else
#define SW_LINES(winLine, macLine) winLine
#define EV_ASSERT_FAIL(file, winLine, macLine) SWAssertFail(file, SW_LINE(winLine))
#endif
/* SW_FILE is the fork's file, named by the mac umbrella or the Windows source */
#define SW_ASSERT(condition, line) if (!(condition)) SWAssertFail(kSWSourceDir SW_FILE, SW_LINE(line))
/* the fork's pixmap accessors; SW_PIXELSIZE is for the sites that read the field in every mac build */
#define SWGetPixBaseAddr(pm) GetPixBaseAddr(pm)
#if TARGET_OS_MAC && NOVA_VER <= 10010
#define SWGetPixRowBytes(pm) ((**(pm)).rowBytes & 0x3FFF)
#define SWGetPixBitDepth(pm) ((**(pm)).pixelSize)
#else
#define SWGetPixRowBytes(pm) GetPixRowBytes(pm)
#define SWGetPixBitDepth(pm) GetPixDepth(pm)
#endif
#if TARGET_OS_MAC
#define SW_PIXELSIZE(pm) ((**(pm)).pixelSize)
#else
#define SW_PIXELSIZE(pm) GetPixDepth(pm)
/* one port record serves windows and GWorlds, and SpriteWorld goes by the window's functions */
#define GetGWorldPixMap(port) GetCWindowPixMap(port)
#define GetPortPixMap(port) GetCWindowPixMap(port)
#define GetCPortPortRect(port) GetWindowPortRect(port)
#define GetGWorld(port, device) (GetPort(port), *(device) = GetGWorldDevice(*(port)))
#define SetGWorld(port, device) SetPort(port)
#endif
extern void SWAssertFail(char *filename, int lineNum);
extern SW_FUNC void SWSetStickyIfError(OSErr errNum);
#if TARGET_OS_MAC || NOVA_VER <= 10006
extern void BlitPixieGetProcessorType(void);
#endif

/* particles */
extern SW_FUNC void EraseParticlesOffscreen(SpriteWorldPtr spriteWorldP);
extern SW_FUNC void UpdateParticlesInWindow(SpriteWorldPtr spriteWorldP);
extern SW_FUNC OSErr SWEnterSpriteWorld(void);
extern SW_FUNC void SetParticleScrollOffset(int h, int v);

extern SW_FUNC uint32_t SWGetValueFromColor(FramePtr dstFrameP, RGBColor *color);
extern SW_FUNC OSErr SWCreateWindowFrame(CWindowPtr srcWindowP, FramePtr *newFrameP,
                                 Rect *frameRect, short maxHeight);
extern SW_FUNC OSErr SWCreateSpriteWorld(GDHandle mainGDH, SpriteWorldPtr *spriteWorldP,
                                 FramePtr windowFrameP, FramePtr backFrameP,
                                 FramePtr workFrameP, short maxDepth);
#if TARGET_OS_MAC
#ifndef IMPLICIT_SWGWORLDS /* the 1.1.1 Setup.c calls it undeclared (implicit int) */
extern SW_FUNC OSErr SWCreateGWorldFromPictResource(SpriteWorldPtr destSpriteWorld,
                                    GWorldPtr *pictGWorldP, short pictResID);
#endif
#else
extern SW_FUNC OSErr SWCreateGWorldFromPictResource(SpriteWorldPtr destSpriteWorld,
                                    GWorldPtr *pictGWorldP, short pictResID,
                                    Boolean useGetPicture);
#endif
extern SW_FUNC OSErr SWCreateGWorldFromPict(SpriteWorldPtr destSpriteWorld,
                                    GWorldPtr *pictGWorld,
                                    PicHandle pictH);
extern SW_FUNC OSErr SWCreateGWorldFromCIconMask(SpriteWorldPtr destSpriteWorld,
                                    GWorldPtr *maskGWorldP,
                                    CIconHandle cIconH);
#ifndef IMPLICIT_SWGWORLDS /* the 1.1.1 Setup.c calls it undeclared (implicit int) */
extern SW_FUNC OSErr SWCreatePixelMaskFromGWorld(GWorldPtr pictureGWorld,
                                    GWorldPtr maskGWorld, Rect *rectP);
#endif
extern SW_FUNC OSErr SWCreateFrameFromGWorldAndRectStart(GWorldPtr *tempMaskGWorld,
                                    short maxWidth, short maxHeight,
                                    MaskType maskType);
extern SW_FUNC void SWCreateFrameFromGWorldAndRectFinish(GWorldPtr tempMaskGWorld);
extern SW_FUNC OSErr SWCreateFrameFromGWorldAndRectPartial(FramePtr *newFrameP,
                                    GWorldPtr pictGWorld, GWorldPtr maskGWorld,
                                    GWorldPtr tempMaskGWorld, Rect *frameRect,
                                    MaskType maskType);
extern SW_FUNC void SWCreateRegionFromGWorldAndRectFinish(GWorldPtr tempMaskGWorld);

extern SW_FUNC void SWFindSpritesToBeRemoved(SpriteWorldPtr spriteWorldP);
extern SW_FUNC void SWCloseSprite(SpritePtr deadSpriteP);
extern SW_FUNC void SWClearStickyError(void);
extern SW_FUNC void SWStdWorldDrawProc(FramePtr srcFrameP, FramePtr dstFrameP,
                               Rect *srcRect, Rect *dstRect);
extern SW_FUNC OSErr SWFixImageGWorld(GWorldPtr pictureGWorld, GWorldPtr maskGWorld,
                              Rect *rectP);
extern SW_FUNC void SWUnlockWindowFrame(FramePtr windowFrameP);
extern SW_FUNC void SWWindowFrameMoved(FramePtr windowFrameP, Rect *frameRect);

extern SW_FUNC void SWCheckIdleSpriteOverlap(SpriteWorldPtr spriteWorldP,
                                     SpritePtr idleSpriteP,
                                     SpritePtr headActiveSpriteP);

#define SW_SET_RECT(theRect, myleft, mytop, myright, mybottom) \
{ \
    theRect.left = myleft; \
    theRect.top = mytop; \
    theRect.right = myright; \
    theRect.bottom = mybottom; \
}

/* a port brings its own device in the new pipeline */
#define SW_SET_GWORLD(gWorld, gDevice) \
    if (useLegacyRenderingPipeline) \
        SetGWorld(gWorld, gDevice); \
    else \
        SetGWorld(gWorld, NULL)

#define SW_COLLISION_RECT_TOP(spriteP) \
    (spriteP->destFrameRect.top + spriteP->curFrameP->collisionInset.top)
#define SW_COLLISION_RECT_LEFT(spriteP) \
    (spriteP->destFrameRect.left + spriteP->curFrameP->collisionInset.left)
#define SW_COLLISION_RECT_BOTTOM(spriteP) \
    (spriteP->destFrameRect.bottom - spriteP->curFrameP->collisionInset.bottom)
#define SW_COLLISION_RECT_RIGHT(spriteP) \
    (spriteP->destFrameRect.right - spriteP->curFrameP->collisionInset.right)

/* a run's end for the clipped blitters */
#define SPAN_LAST(x, count) ((x) + (count) - 1) /* BUG: the - 1 lets one byte past the right edge through */

#if TARGET_OS_MAC
/* mac 1.1.1's alone */
extern SW_FUNC void SWSetFrameMaskRgn(FramePtr srcFrameP, RgnHandle maskRgn);
extern SW_FUNC OSErr SWCreateRegionFromCIconMask(RgnHandle *maskRgn, CIconHandle cIconH);
extern SW_FUNC OSErr SWCreateRegionFromGWorldAndRect(RgnHandle *maskRgn, GWorldPtr maskGWorld, Rect *frameRect);
extern SW_FUNC OSErr SWCreateRegionFromGWorldAndRectStart(GWorldPtr *tempMaskGWorld, short maxWidth, short maxHeight);
extern SW_FUNC OSErr SWCreateRegionFromGWorldAndRectPartial(RgnHandle *maskRgn, GWorldPtr maskGWorld,
        GWorldPtr tempMaskGWorld, Rect *frameRect);
extern SW_FUNC OSErr SWCreateRegionMaskFromGWorld(GWorldPtr pictureGWorld, Rect *pictureRect, RgnHandle maskRegion);
extern SW_FUNC void SWSetTransparentColor(RGBColor *RGB);
extern RGBColor gSWTransparentColor;
extern SW_FUNC Boolean SWAlignFrameToWindow(FramePtr dstFrameP, FramePtr windowFrameP);
extern SW_FUNC OSErr SWCreateMaskAndFixImage(GWorldPtr pictureGWorld, GWorldPtr maskGWorld, Rect *rectP);
extern SW_FUNC void SWCopyGWorlds(GWorldPtr srcGWorldP, GWorldPtr dstGWorldP);
extern SW_FUNC void SWFlipPixelsHorizontally(GWorldPtr dstGWorldP, Rect *rectP);
extern SW_FUNC void SWFlipPixelsVertically(GWorldPtr dstGWorldP, Rect *rectP);
extern SW_FUNC OSErr SWBlackenGWorld(GWorldPtr oldGWorld);
extern SW_FUNC OSErr SWWhitenGWorld(GWorldPtr oldGWorld);
extern SW_FUNC OSErr SWFastWhitenGWorld(GWorldPtr pictureGWorld);
extern SW_FUNC OSErr SWStickyError(void);
extern SW_FUNC Boolean SWHasSystem7(void);

/* the masking blitters' alpha-free colour masks */
#define kAlphaMask16    0x7FFF
#define kAlphaMask32    0x00FFFFFFL

/* draw procs the win port dropped */
typedef struct BlitPixieOffsetInfo {
    int32_t srcOffsetAtoB;
    int32_t srcOffsetBtoA;
    int32_t dstOffsetAtoB;
    int32_t dstOffsetBtoA;
} BlitPixieOffsetInfo, *BlitPixieOffsetInfoPtr;
typedef void (*BlitFuncPtr)(int32_t srcRowBytes, int32_t dstRowBytes, char *srcBaseAddr,
        char *dstBaseAddr);
#define BP_EQUAL_RECT(srcRect, dstRect) \
    (srcRect.top == dstRect.top && \
     srcRect.bottom == dstRect.bottom && \
     srcRect.left == dstRect.left && \
     srcRect.right == dstRect.right)
extern void BlitPixieClear(unsigned char *dstPixel, uint32_t dstRowBytes,
        unsigned short bytes, unsigned short rows, uint32_t color);
extern void BlitPixieDoubleRects(unsigned char *src, unsigned char *dst, unsigned short bytesA,
        unsigned short bytesB, unsigned short rows, BlitPixieOffsetInfo *info);
extern void BlitPixieMaskColor(uint32_t srcColor, unsigned char *dstPixelP,
        unsigned char *maskPixelP, uint32_t srcOffset, uint32_t dstOffset,
        unsigned short numBytesPerRow, unsigned short rowsToCopy);
extern Boolean BlitPixieMaskCollision(unsigned char *maskPtr1, unsigned char *maskPtr2,
        uint32_t rowBytes1, uint32_t rowBytes2, unsigned short bytes,
        unsigned short rows);
extern void BlitPixieFlip8Bit(unsigned char *src, unsigned char *dst,
        uint32_t srcRowBytes, uint32_t dstRowBytes, unsigned short width,
        unsigned short height);
extern void BlitPixieFlip16Bit(unsigned short *src, unsigned short *dst,
        uint32_t srcRowBytes, uint32_t dstRowBytes, unsigned short width,
        unsigned short height);
extern void BlitPixieFlip32Bit(uint32_t *src, uint32_t *dst,
        uint32_t srcRowBytes, uint32_t dstRowBytes, unsigned short width,
        unsigned short height);
extern void BlitPixieFlipMask8Bit(unsigned char *src, unsigned char *dst,
        unsigned char *mask, uint32_t srcRowBytes, uint32_t dstRowBytes,
        unsigned short width, unsigned short height);
extern void BlitPixieFlipMask16Bit(unsigned short *src, unsigned short *dst,
        unsigned short *mask, uint32_t srcRowBytes, uint32_t dstRowBytes,
        unsigned short width, unsigned short height);
extern void BlitPixieFlipMask32Bit(uint32_t *src, uint32_t *dst,
        uint32_t *mask, uint32_t srcRowBytes, uint32_t dstRowBytes,
        unsigned short width, unsigned short height);
extern Boolean BlitPixieFlipMaskCollision(unsigned char *maskPtr1, unsigned char *maskPtr2,
        uint32_t rowBytes1, uint32_t rowBytes2, unsigned short bytes,
        unsigned short rows);
extern void BlitPixieFlipMaskColor(uint32_t srcColor, unsigned char *dstPixelP,
        unsigned char *maskPixelP, uint32_t srcRowBytes, uint32_t dstRowBytes,
        unsigned short bytes, unsigned short rows);
extern void BlitPixieRLEColor(unsigned char *srcTokens, uint32_t srcColor,
        unsigned char *dstPixel, uint32_t dstRowBytes);
extern void BlitPixieRLEColorClipped(unsigned char *srcTokens, uint32_t srcColor,
        unsigned char *dstPixel, uint32_t dstOffset, Rect *dstClipRect);
typedef struct StarArray {
    short horizLoc;
    short vertLoc;
    short oldHorizLoc;
    short oldVertLoc;
    short horizSpeed;
    short vertSpeed;
    uint32_t color;
    Boolean isOn;
    Boolean needsToBeErased;
    short userData;
} StarArray, *StarArrayPtr;
#define SW_BITSET(p,n)    (p)[n >> 3] |= 0x80U >> (n & 7)
#define SW_BITCLR(p,n)    (p)[n >> 3] &= ~(0x80U >> (n & 7))
#define SW_BITTST(p,n)    ((p)[n >> 3] & (0x80U >> (n & 7))) != 0
#define SW_NIBBLEGET(p,n) (((p)[n >> 1] & ~(0x0F << ((n & 1) << 2))) >> (((~n) & 1) << 2))
#define SW_NIBBLESET(p,n,c) (p)[n >> 1] = (((c) & 0x0F) << (((~n) & 1) << 2)) | \
        ((p)[n >> 1] & (0x0F << ((n & 1) << 2)))
extern SW_FUNC void SWGetColorFromValue(FramePtr dstFrameP, RGBColor *color, uint32_t pixelValue);
extern SW_FUNC void SWSetPixel(FramePtr dstFrameP, short x, short y, uint32_t color);
extern SW_FUNC uint32_t SWGetPixel(FramePtr srcFrameP, short x, short y);
extern SW_FUNC void SWAnimateStarField(SpriteWorldPtr spriteWorldP, StarArray *starArray, short numStars,
        uint32_t backColor);
extern SW_FUNC void BlitPixieClearDrawProc(FramePtr srcFrameP, FramePtr dstFrameP, Rect *srcRect,
                                   Rect *dstRect);
extern SW_FUNC void BlitPixieMaskColorDrawProc(FramePtr srcFrameP, FramePtr dstFrameP, Rect *srcRect,
                                       Rect *dstRect);
extern SW_FUNC void BlitPixieRLEColorDrawProc(FramePtr srcFrameP, FramePtr dstFrameP, Rect *srcRect,
                                      Rect *dstRect);
extern SW_FUNC void BlitPixieFlipRectDrawProc(FramePtr srcFrameP, FramePtr dstFrameP, Rect *srcRect,
                                      Rect *dstRect);
extern SW_FUNC void BlitPixieFlipMaskDrawProc(FramePtr srcFrameP, FramePtr dstFrameP, Rect *srcRect,
                                      Rect *dstRect);
extern SW_FUNC void BlitPixieFlipMaskColorDrawProc(FramePtr srcFrameP, FramePtr dstFrameP, Rect *srcRect,
                                           Rect *dstRect);
extern SW_FUNC void BlitPixieCompiledSpriteDrawProc(FramePtr srcFrameP, FramePtr dstFrameP, Rect *srcRect,
                                            Rect *dstRect);
extern SW_FUNC void BlitPixieAllBitRectDrawProc(FramePtr srcFrameP, FramePtr dstFrameP, Rect *srcRect,
                                        Rect *dstRect);
extern SW_FUNC void BlitPixieAllBitMaskDrawProc(FramePtr srcFrameP, FramePtr dstFrameP, Rect *srcRect,
                                        Rect *dstRect);
extern SW_FUNC void BlitPixieAllBitPartialMaskDrawProc(FramePtr srcFrameP, FramePtr dstFrameP, Rect *srcRect,
                                               Rect *dstRect);
extern SW_FUNC Boolean BlitPixieMaskCollisionProc(SpritePtr srcSpriteP, SpritePtr dstSpriteP, Rect *srcRect,
                                          Rect *dstRect);
extern SW_FUNC Boolean BlitPixieFlipMaskCollisionProc(SpritePtr srcSpriteP, SpritePtr dstSpriteP, Rect *srcRect,
                                              Rect *dstRect);

/* layer functions, on the mac alone */
extern SW_FUNC void SWRemoveAllSpritesFromLayer(SpriteLayerPtr srcSpriteLayerP);
extern SW_FUNC void SWDisposeAllSpritesInLayer(SpriteLayerPtr spriteLayerP);
extern SW_FUNC short SWCountNumSpritesInLayer(SpriteLayerPtr spriteLayerP);
extern SW_FUNC OSErr SWSwapSprite(SpritePtr srcSpriteP, SpritePtr dstSpriteP);
extern SW_FUNC OSErr SWInsertSpriteAfterSprite(SpritePtr newSpriteP, SpritePtr dstSpriteP);
extern SW_FUNC OSErr SWInsertSpriteBeforeSprite(SpritePtr newSpriteP, SpritePtr dstSpriteP);
extern SW_FUNC SpritePtr SWGetNextSprite(SpriteLayerPtr spriteLayerP, SpritePtr curSpriteP);
extern SW_FUNC SpritePtr SWGetPreviousSprite(SpriteLayerPtr spriteLayerP, SpritePtr curSpriteP);
extern SW_FUNC void SWSortSpriteLayer(SpriteLayerPtr theLayer);
extern SW_FUNC void SWPauseSpriteLayer(SpriteLayerPtr spriteLayerP);
extern SW_FUNC void SWUnpauseSpriteLayer(SpriteLayerPtr spriteLayerP);
extern SW_FUNC void SWSetLayerAsNonScrolling(SpriteLayerPtr spriteLayerP, Boolean layerIsNonScrolling);
extern SW_FUNC SpritePtr SWFindSpriteByPoint(SpriteLayerPtr spriteLayerP, SpritePtr startSpriteP,
                                     Point testPoint);
extern SW_FUNC Boolean SWIsPointInSprite(SpritePtr srcSpriteP, Point testPoint);

/* sprite types and functions, on the mac alone */
typedef struct RectArray {
    short numFrames;
    Rect frameRects[];
} RectArray, *RectArrayPtr, **RectArrayHdl;

typedef enum {
    kSWFlipNone = 0,
    kSWFlipHorizontal = 1,
    kSWFlipVertical = 2,
    kSWFlipBoth = 3
} FlipType;

extern RgnHandle gSWCollisionSpareRgn;
extern RgnHandle gSWCollisionSectRgn;

extern void DebugInteger(int32_t n);
extern SW_FUNC OSErr SWCreateSpriteFromPictResource(SpriteWorldPtr destSpriteWorldP, SpritePtr *newSpriteP,
        void *spriteStorageP, short pictResID, short maskResID, short maxFrames,
        MaskType maskType);
extern SW_FUNC OSErr SWCreateSpriteFromSinglePict(SpriteWorldPtr destSpriteWorldP, SpritePtr *newSpriteP,
        void *spriteStorageP, short pictResID, short maskResID, short frameDimension,
        short borderWidth, MaskType maskType);
extern SW_FUNC OSErr SWUpdateSpriteFromPictResource(SpritePtr theSpriteP, short pictResID);
extern SW_FUNC OSErr SWSaveRLESprite(SpritePtr srcSpriteP, short rleResID);
extern SW_FUNC OSErr SWCloneSpriteFromTile(SpriteWorldPtr spriteWorldP, SpritePtr *newSpriteP,
        void *spriteStorageP, short firstTileID, short lastTileID);
extern SW_FUNC void SWRemoveSpriteFromAnimation(SpriteWorldPtr spriteWorldP, SpritePtr spriteP,
        Boolean disposeOfSprite);
extern SW_FUNC void SWFlipSprite(SpritePtr srcSpriteP, FlipType direction);
extern SW_FUNC OSErr SWInsertFrame(SpritePtr srcSpriteP, FramePtr newFrameP, int32_t frameIndex);
extern SW_FUNC void SWRemoveFrame(SpritePtr srcSpriteP, FramePtr oldFrameP);
extern SW_FUNC void SWStdSpriteColorDrawProc(FramePtr srcFrameP, FramePtr dstFrameP, Rect *srcRect,
        Rect *dstRect);
extern SW_FUNC OSErr SWSetCurrentFrame(SpritePtr srcSpriteP, FramePtr newFrameP);
extern SW_FUNC void SWSetSpriteColor(SpritePtr srcSpriteP, RGBColor *color);
extern SW_FUNC void SWSetSpriteFlippedMode(SpritePtr srcSpriteP, Boolean flippedHorizontal,
        Boolean flippedVertical);
extern SW_FUNC void SWSetSpriteFrameAdvance(SpritePtr srcSpriteP, short frameAdvance);
extern SW_FUNC void SWSetSpriteFrameAdvanceMode(SpritePtr srcSpriteP, AdvanceType advanceMode);
extern SW_FUNC void SWSetSpriteFrameTime(SpritePtr srcSpriteP, int32_t timeInterval);
extern SW_FUNC void SWSetSpriteFrameProc(SpritePtr srcSpriteP, FrameProcPtr frameProc);
extern SW_FUNC void SWSetSpriteMoveBounds(SpritePtr srcSpriteP, Rect *moveBoundsRect);
extern SW_FUNC void SWSetSpriteMoveDelta(SpritePtr srcSpriteP, short horizDelta, short vertDelta);
extern SW_FUNC void SWSetSpriteMoveTime(SpritePtr srcSpriteP, int32_t timeInterval);
extern SW_FUNC void SWSetSpriteMoveProc(SpritePtr srcSpriteP, MoveProcPtr moveProc);
extern short SWGetSpriteVertLoc(SpritePtr srcSpriteP);
extern short SWGetSpriteHorizLoc(SpritePtr srcSpriteP);
extern SW_FUNC void SWMoveSprite(SpritePtr srcSpriteP, short horizLoc, short vertLoc);
extern SW_FUNC void SWOffsetSprite(SpritePtr srcSpriteP, short horizOffset, short vertOffset);
extern SW_FUNC Boolean SWBounceSprite(SpritePtr srcSpriteP);
extern SW_FUNC Boolean SWWrapSprite(SpritePtr srcSpriteP);
extern SW_FUNC Boolean SWRegionCollision(SpritePtr srcSpriteP, SpritePtr dstSpriteP);
extern SW_FUNC Boolean SWPixelCollision(SpritePtr srcSpriteP, SpritePtr dstSpriteP);
extern SW_FUNC Boolean SWIsSpriteFullyInRect(SpritePtr srcSpriteP, Rect *testRect);
extern SW_FUNC OSErr SWCreateFrameFromPictResource(SpriteWorldPtr destSpriteWorldP, FramePtr *newFrameP,
        short pictResID, short maskResID, MaskType maskType);
extern SW_FUNC OSErr SWUpdateFrameMasks(FramePtr srcFrameP);

/* scrolling, mac only */
typedef SW_FUNC void (*WorldMoveProcPtr)(SpriteWorldPtr spriteWorldP, SpritePtr followSpriteP);
typedef SW_FUNC void (*DoubleDrawProcPtr)(FramePtr srcFrameP, FramePtr dstFrameP, Rect *srcRectA,
                                  Rect *dstRectA, Rect *srcRectB, Rect *dstRectB);
extern SW_FUNC void BlitPixieDoubleRectDrawProc(FramePtr srcFrameP, FramePtr dstFrameP, Rect *srcRectA,
        Rect *dstRectA, Rect *srcRectB, Rect *dstRectB);
extern SW_FUNC void SWUpdateScrollingWindow(SpriteWorldPtr spriteWorldP);
extern SW_FUNC void SWUpdateScrollingSpriteWorld(SpriteWorldPtr spriteWorldP, Boolean updateWindow);
extern SW_FUNC void SWProcessScrollingSpriteWorld(SpriteWorldPtr spriteWorldP);
extern SW_FUNC void SWAnimateScrollingSpriteWorld(SpriteWorldPtr spriteWorldP);
extern SW_FUNC void SWFastAnimateScrollingSpriteWorld(SpriteWorldPtr spriteWorldP);
extern SW_FUNC void SWUnwrapWorkAreaToBackground(SpriteWorldPtr spriteWorldP);
extern SW_FUNC void SWDrawWrappedSprite(SpritePtr srcSpriteP, FramePtr dstFrameP, Rect *srcRect,
                                Rect *dstRect);
extern SW_FUNC void SWEraseWrappedSprite(SpriteWorldPtr spriteWorldP, Rect *dstRect);
extern SW_FUNC void SWWrapWorkAreaToFrame(SpriteWorldPtr spriteWorldP, FramePtr dstFrameP, Rect *dstRectP);
extern SW_FUNC void SWWrapRectToScreen(SpriteWorldPtr spriteWorldP, Rect *srcRectP);
extern SW_FUNC void SWCheckWrappedIdleSpriteOverlap(SpriteWorldPtr spriteWorldP, SpritePtr idleSpriteP,
                                            SpritePtr headActiveSpriteP);
extern SW_FUNC void SWCheckWrappedIdleSpritesWithTiles(SpriteWorldPtr spriteWorldP,
                                               SpritePtr headIdleSpriteP);
extern SW_FUNC void SWCheckWrappedIdleSpritesWithRects(SpriteWorldPtr spriteWorldP,
                                               SpritePtr headIdleSpriteP);
extern SW_FUNC void SWSetScrollingWorldMoveBounds(SpriteWorldPtr spriteWorldP, Rect *scrollRectMoveBounds);
extern SW_FUNC void SWSetScrollingWorldMoveProc(SpriteWorldPtr spriteWorldP,
                                        WorldMoveProcPtr worldMoveProcP, SpritePtr followSpriteP);
extern SW_FUNC void SWSetDoubleRectDrawProc(SpriteWorldPtr spriteWorldP,
                                    DoubleDrawProcPtr drawProc);
extern SW_FUNC void SWSetSpriteWorldScrollDelta(SpriteWorldPtr spriteWorldP, short horizDelta,
                                        short vertDelta);
extern SW_FUNC void SWMoveVisScrollRect(SpriteWorldPtr spriteWorldP, short horizPos, short vertPos);
extern SW_FUNC void SWOffsetVisScrollRect(SpriteWorldPtr spriteWorldP, short horizOffset,
                                  short vertOffset);
extern SW_FUNC void SWResizeVisScrollRect(SpriteWorldPtr spriteWorldP, short width, short height);
extern SW_FUNC void SWCalculateOffscreenScrollRect(SpriteWorldPtr spriteWorldP);

/* sprite world functions, on the mac alone */
#define SW_RECT_WIDTH(theRect)  (theRect.right - theRect.left)
#define SW_RECT_HEIGHT(theRect) (theRect.bottom - theRect.top)
extern SpriteWorldPtr gSWCleanUpSpriteWorldP;
extern CleanUpCallBackPtr gSWCleanUpCallBackP;
extern Boolean gSWmmuMode;
extern SW_FUNC void SWDisposeSpriteWorld(SpriteWorldPtr *spriteWorldPP);
extern SW_FUNC void SWSwapSpriteLayer(SpriteWorldPtr spriteWorldP, SpriteLayerPtr srcSpriteLayerP,
        SpriteLayerPtr dstSpriteLayerP);
extern SW_FUNC SpriteLayerPtr SWGetNextSpriteLayer(SpriteWorldPtr spriteWorldP,
        SpriteLayerPtr curSpriteLayerP);
extern SW_FUNC void SWUnlockSpriteWorld(SpriteWorldPtr spriteWorldP);
extern SW_FUNC OSErr SWSetSpriteWorldOffscreenDrawProc(SpriteWorldPtr spriteWorldP, DrawProcPtr drawProc);
extern SW_FUNC void SWStdWorldClearDrawProc(FramePtr srcFrameP, FramePtr dstFrameP, Rect *srcRect,
        Rect *dstRect);
extern SW_FUNC void SWInterlacedCopyBitsDrawProc(FramePtr srcFrameP, FramePtr dstFrameP, Rect *srcRect,
        Rect *dstRect);
extern SW_FUNC void SWCopyBackgroundToWorkArea(SpriteWorldPtr spriteWorldP);
extern SW_FUNC OSErr SWChangeWorldRect(SpriteWorldPtr spriteWorldP, Rect *newWorldRectP,
        Boolean changeOffscreenAreas);
extern SW_FUNC void SWRestoreWorldRect(SpriteWorldPtr spriteWorldP);
extern SW_FUNC void SWUpdateWindow(SpriteWorldPtr spriteWorldP);
extern SW_FUNC void SWSetCleanUpSpriteWorld(SpriteWorldPtr spriteWorldP);
extern SW_FUNC void SWSetCleanUpFunction(CleanUpCallBackPtr callBackP);
extern SW_FUNC uint32_t SWGetSpriteWorldVersion(void);
extern SW_FUNC void SWProcessNonScrollingLayers(SpriteWorldPtr spriteWorldP);
extern SW_FUNC void SWProcessSpriteLayer(SpriteWorldPtr spriteWorldP, SpriteLayerPtr curSpriteLayerP);
extern void SWCheckIdleSpritesWithTiles(SpriteWorldPtr spriteWorldP, SpritePtr headIdleSpriteP);
extern void SWCheckIdleSpritesWithRects(SpriteWorldPtr spriteWorldP, SpritePtr headIdleSpriteP);
extern SW_FUNC OSErr SWFlagScrollingRectAsChanged(SpriteWorldPtr spriteWorldP, Rect *theChangedRect);

/* tiling, mac only */
#define kNumTileLayers          10
#define kMaskIsPartialMask      true
#define kMaskIsNotPartialMask   false

typedef enum {
    kSWEntireSprite = 0,
    kSWTopSide,
    kSWRightSide,
    kSWBottomSide,
    kSWLeftSide
} SWTileSearchType;

typedef short **TileMapPtr;

typedef struct TileMapStruct {
    short numRows;
    short numCols;
    TileMapPtr tileMap;
    Handle tileMapDataH;
    Handle arrayOfPointersH;
    Boolean isLocked;
} TileMapStruct, *TileMapStructPtr;

typedef SW_FUNC void (*TileChangeProcPtr)(SpriteWorldPtr spriteWorldP);
typedef SW_FUNC void (*TileRectDrawProcPtr)(SpriteWorldPtr spriteWorldP, Rect *updateRectP,
                                    Boolean optimizingOn);

extern SW_FUNC OSErr SWInitTiling(SpriteWorldPtr spriteWorldP, short tileHeight, short tileWidth,
                          short maxNumTiles);
extern SW_FUNC void SWExitTiling(SpriteWorldPtr spriteWorldP);
extern SW_FUNC OSErr SWInitTilingCache(SpriteWorldPtr spriteWorldP);
extern SW_FUNC OSErr SWCreateTileMap(TileMapStructPtr *tileMapStructPP, short numTileMapRows,
                             short numTileMapCols);
extern SW_FUNC void SWDisposeTileMap(TileMapStructPtr *tileMapStructPP);
extern SW_FUNC void SWLockTileMap(TileMapStructPtr tileMapStructP);
extern SW_FUNC void SWUnlockTileMap(TileMapStructPtr tileMapStructP);
extern SW_FUNC void SWInstallTileMap(SpriteWorldPtr spriteWorldP, TileMapStructPtr tileMapStructP,
                             short tileLayer);
extern SW_FUNC OSErr SWLoadTileMap(ResType resType, TileMapStructPtr *tileMapStructPP, short resourceID);
extern SW_FUNC OSErr SWSaveTileMap(ResType resType, TileMapStructPtr tileMapStructP, short destResID);
extern SW_FUNC OSErr SWResizeTileMap(TileMapStructPtr oldTileMapStructP, short numNewTileMapRows,
                             short numNewTileMapCols);
extern SW_FUNC OSErr SWLoadTileFromCicnResource(SpriteWorldPtr spriteWorldP, short tileID, short cicnID,
                                        MaskType maskType, Boolean maskIsPartialMask);
extern SW_FUNC OSErr SWLoadTilesFromPictResource(SpriteWorldPtr spriteWorldP, short startTileID,
        short endTileID, short pictResID, short maskResID, MaskType maskType,
        Boolean maskIsPartialMask, short horizBorderWidth, short vertBorderHeight);
extern SW_FUNC void SWDisposeTile(SpriteWorldPtr spriteWorldP, short tileID);
extern SW_FUNC void SWLockTiles(SpriteWorldPtr spriteWorldP);
extern SW_FUNC void SWUnlockTiles(SpriteWorldPtr spriteWorldP);
extern SW_FUNC OSErr SWCreateExtraBackFrame(SpriteWorldPtr spriteWorldP, Rect *frameRect);
extern SW_FUNC void SWDisposeExtraBackFrame(SpriteWorldPtr spriteWorldP);
extern SW_FUNC OSErr SWSetPortToExtraBackFrame(SpriteWorldPtr spriteWorldP);
extern SW_FUNC void SWSetTilingOn(SpriteWorldPtr spriteWorldP, Boolean tilingIsOn);
extern SW_FUNC OSErr SWChangeTileSize(SpriteWorldPtr spriteWorldP, short tileHeight, short tileWidth);
extern SW_FUNC void SWSetSpriteLayerUnderTileLayer(SpriteLayerPtr spriteLayerP, short tileLayer);
extern SW_FUNC OSErr SWSetTileMaskDrawProc(SpriteWorldPtr spriteWorldP, DrawProcPtr drawProc);
extern SW_FUNC OSErr SWSetPartialMaskDrawProc(SpriteWorldPtr spriteWorldP, DrawProcPtr drawProc);
extern SW_FUNC void SWSetTileChangeProc(SpriteWorldPtr spriteWorldP, TileChangeProcPtr tileChangeProc);
extern SW_FUNC void SWSetTileMaskSolidMode(SpriteWorldPtr spriteWorldP, short tileID, Boolean isSolid);
extern SW_FUNC OSErr SWDrawTilesInBackground(SpriteWorldPtr spriteWorldP);
extern SW_FUNC void SWDrawTile(SpriteWorldPtr spriteWorldP, short dstTileLayer, short tileRow,
                       short tileCol, short tileID);
extern SW_FUNC void SWDrawTilesInRect(SpriteWorldPtr spriteWorldP, Rect *updateRectP, Boolean optimizingOn);
extern SW_FUNC void SWDrawTileLayersInRect(SpriteWorldPtr spriteWorldP, Rect *updateRectP,
                                   Boolean optimizingOn);
extern SW_FUNC void SWDrawTilesAboveSprite(SpriteWorldPtr spriteWorldP, Rect *updateRectP,
                                   short startLayer);
extern SW_FUNC void SWResetTilingCache(SpriteWorldPtr spriteWorldP);
extern SW_FUNC void SWAddChangedRect(SpriteWorldPtr spriteWorldP, Rect *changedRectP);
extern SW_FUNC void SWChangeTileImage(SpriteWorldPtr spriteWorldP, short tileID, short newImage);
extern SW_FUNC void SWUpdateTileOnScreen(SpriteWorldPtr spriteWorldP, short tileID);
extern SW_FUNC void SWResetCurrentTileImages(SpriteWorldPtr spriteWorldP);
extern SW_FUNC short SWReturnTileUnderPixel(SpriteWorldPtr spriteWorldP, short tileLayer,
                                    short pixelCol, short pixelRow);
extern SW_FUNC Boolean SWCheckSpriteWithTiles(SpriteWorldPtr spriteWorldP, SpritePtr srcSpriteP,
        SWTileSearchType searchType, Rect *insetRectP, short startTileLayer, short endTileLayer,
        short firstTileID, short lastTileID, Boolean fixPosition);
extern SW_FUNC void SWWrapRectToWorkArea(SpriteWorldPtr spriteWorldP, Rect *destRectP);
extern SW_FUNC void SWWrapRectFromExtraBackFrame(SpriteWorldPtr spriteWorldP, Rect *dstRectP);
#define topLeft(r)  (((Point *)&(r))[0])
#define botRight(r) (((Point *)&(r))[1])
#endif

extern void Randomize(void);
extern short GetRandom(short min, short max);

#ifdef __cplusplus
}
#endif

#endif
