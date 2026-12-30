/* the SpriteWorld fork */
#ifndef SPRITEWORLD_H
#define SPRITEWORLD_H
#include "gametypes.h"
#include "macport.h"

/* the records */
typedef struct RLEPixelData {
    unsigned short width;
    unsigned short height;
    unsigned short depth;
    unsigned short palette;
    unsigned short frames;
    unsigned short reserved[3];
} RLEPixelData, *RLEPixelDataPtr, **RLEPixelDataHdl;

typedef struct SWFrameRec {
    CGrafPtr framePort;
    GDHandle frameDevice;
    PixMapHandle framePixHndl;
    PixMapPtr framePix;
    char *frameBaseAddr;
    uint32_t frameRowBytes;
    short leftAlignFactor;
    short rightAlignFactor;
    Boolean isFrameLocked;
    Boolean isWindowFrame;
    Boolean interlacingIsOn;
    unsigned char skipOddLines;
    short frameDepth;
    Rect frameRect;
    short hotSpotH;
    short hotSpotV;
    Rect collisionInset;
    Point offsetPoint;
    RgnHandle maskRgn;
    CGrafPtr maskPort;
    GDHandle maskDevice;
    PixMapHandle maskPixHndl;
    PixMapPtr maskPix;
    char *maskBaseAddr;
    Boolean tileMaskIsSolid;
    Boolean sharesGWorld;
    Boolean usesCollisionInset;
    unsigned short useCount;
    short worldRectOffset;
    unsigned short numScanLines;
    unsigned short pixelShift;
    uint32_t *scanLinePtrArray;
    RLEPixelDataHdl rleDataH;
    unsigned char *rleTokenStart;
    int32_t userData;
} SWFrameRec;

typedef SWFrameRec *FramePtr;

typedef void (*DrawProcPtr)(SWFrameRec *srcFrameP, SWFrameRec *dstFrameP,
                            Rect *srcRect, Rect *dstRect);
struct SpriteWorldRec;
typedef void (*CallBackPtr)(struct SpriteWorldRec *spriteWorldP);

typedef struct SpriteWorldRec {
    struct SpriteLayerRec *headSpriteLayerP;
    struct SpriteLayerRec *tailSpriteLayerP;
    struct SpriteLayerRec *deadSpriteLayerP;
    struct UpdateRectStruct *headUpdateRectP;
    SWFrameRec *extraBackFrameP;
    SWFrameRec *backFrameP;
    SWFrameRec *workFrameP;
    SWFrameRec *windowFrameP;
    DrawProcPtr offscreenDrawProc;
    DrawProcPtr screenDrawProc;
    void (*doubleRectDrawProc)(SWFrameRec *, SWFrameRec *, Rect *, Rect *, Rect *, Rect *);
    CallBackPtr postEraseCallBack;
    CallBackPtr postDrawCallBack;
    Rect windRect;
    Rect backRect;
    Rect originalWindRect;
    Rect originalBackRect;
    Rect visScrollRect;
    Rect oldVisScrollRect;
    Rect offscreenScrollRect;
    short horizScrollRectOffset;
    short vertScrollRectOffset;
    short horizScrollDelta;
    short vertScrollDelta;
    Rect scrollRectMoveBounds;
    void (*worldMoveProc)(struct SpriteWorldRec *, struct SpriteRec *);
    struct SpriteRec *followSpriteP;
    struct TileMapStruct **tileLayerArray;
    short lastActiveTileLayer;
    Boolean tilingIsInitialized;
    Boolean tilingIsOn;
    short **tilingCache;
    short numTilingCacheRows;
    short numTilingCacheCols;
    SWFrameRec **tileFrameArray;
    short *curTileImage;
    short maxNumTiles;
    short tileWidth;
    short tileHeight;
    int32_t numTilesChanged;
    Rect *changedTiles;
    int32_t changedTilesArraySize;
    CallBackPtr tileChangeProc;
    void (*tileRectDrawProc)(struct SpriteWorldRec *, Rect *, Boolean);
    DrawProcPtr tileMaskDrawProc;
    DrawProcPtr partialMaskDrawProc;
    GDHandle mainSWGDH;
    short pixelDepth;
    short fpsTimeInterval;
    uint32_t runningTimeCount;
    unsigned long long lastMicroseconds;
    uint32_t timeOfLastFrame;
    Boolean frameHasOccurred;
    Boolean thereAreNonScrollingLayers;
    Boolean pad1;
    RGBColor backgroundColor;
    int32_t backgroundValue;
    Boolean fastBlit;
    int32_t userData;
} SpriteWorldRec, *SpriteWorldPtr;

extern void SWSetPortToWindow(SpriteWorldPtr spriteWorld);

typedef struct SpriteLayerRec {
    struct SpriteLayerRec *nextSpriteLayerP;
    struct SpriteLayerRec *prevSpriteLayerP;
    struct SpriteRec *headSpriteP;
    struct SpriteRec *tailSpriteP;
    void (*layerCallBack)(struct SpriteWorldRec *);
    int32_t userData;
    short tileLayer;
    Boolean isPaused;
    Boolean layerIsNonScrolling;
} SpriteLayerRec, *SpriteLayerPtr;

#define kRLEResourceHeaderSize  sizeof(RLEPixelData)

#define SW_ROWBYTES(frame, rows) \
        ((frame)->scanLinePtrArray[(rows) - (frame)->frameRect.top])
#define SW_PIXELBYTES(frame, pixels)    ((pixels) << (frame)->pixelShift)
#define SW_SPLIT15(c)                   ( (((c) & 0x3e0) << 15) | ((c) & 0x7c1f) )

/* two 555 pixels at once, a field scaled by k / 32 */
#define kRedMask        0x7c007c00
#define kGreenMask      0x03e003e0
#define kBlueMask       0x001f001f
#define SW_RED(c, k)    ((((c) & kRedMask) >> 5) * (k) & kRedMask)
#define SW_GREEN(c, k)  (((c) & kGreenMask) * (k) >> 5 & kGreenMask)
#define SW_BLUE(c, k)   (((c) & kBlueMask) * (k) >> 5 & kBlueMask)

#define SIGN(x) ((x) < 0 ? -1 : ((x) > 0 ? 1 : 0))

#define SW_PIXELPTR(frame, x, y) \
    ((frame)->frameBaseAddr + SW_ROWBYTES(frame, y) + SW_PIXELBYTES(frame, x))

#define SW_PIXELPTR8(frame, x, y) \
    ((unsigned char *) ( (frame)->frameBaseAddr + SW_ROWBYTES(frame,y) + (x) ))
#define SW_PIXELPTR16(frame, x, y) \
    ((unsigned short *) ( (frame)->frameBaseAddr + SW_ROWBYTES(frame,y) + ((x)+(x)) ))
#define SW_PIXELPTR32(frame, x, y) \
    ((uint32_t *) ( (frame)->frameBaseAddr + SW_ROWBYTES(frame,y) + ((x) << 2) ))

/* a particle's fixed point: eight bits of fraction */
#define SW_FIX2INT(fix)         ((fix) >> 8)

/* DEPTH is the switch variable FOREACH_DEPTH_DO binds. */
#define FOREACH_DEPTH_DO(depth, instructions) \
    switch ( depth ) \
    {   case 8:     { int DEPTH=8;  instructions } break;   \
        case 16:    { int DEPTH=16; instructions } break;   \
        case 32:    { int DEPTH=32; instructions } break; }

#define GET_DEPTH_PIXEL(frame, x, y)            \
    ( DEPTH==8  ?   *SW_PIXELPTR8(frame,x,y) :  \
    ( DEPTH==16 ?   *SW_PIXELPTR16(frame,x,y) : \
                    *SW_PIXELPTR32(frame,x,y) ))

#define SET_DEPTH_PIXEL(frame, x, y, c)                 \
      if(DEPTH==8)  *SW_PIXELPTR8(frame,x,y)=c;  else   \
    { if(DEPTH==16) *SW_PIXELPTR16(frame,x,y)=c; else   \
                    *SW_PIXELPTR32(frame,x,y)=c; }

#define BP_CLIP_RECT(frameRectP, srcRect, dstRect) \
    if (dstRect.top < frameRectP->top) \
    { \
        srcRect.top += frameRectP->top - dstRect.top; \
        dstRect.top =  frameRectP->top; \
    } \
    if (dstRect.bottom > frameRectP->bottom) \
    { \
        srcRect.bottom -= dstRect.bottom - frameRectP->bottom; \
        dstRect.bottom = frameRectP->bottom; \
    } \
    if (dstRect.bottom <= dstRect.top) \
        return; \
    if (dstRect.left < frameRectP->left) \
    { \
        srcRect.left += frameRectP->left - dstRect.left; \
        dstRect.left = frameRectP->left; \
    } \
    if (dstRect.right > frameRectP->right) \
    { \
        srcRect.right -= dstRect.right - frameRectP->right; \
        dstRect.right = frameRectP->right; \
    } \
    if (dstRect.right <= dstRect.left) \
        return;

#define SW_MIN(a, b)            ((a) < (b) ? (a) : (b))
#define SW_MAX(a, b)            ((a) > (b) ? (a) : (b))

/* a sprite frame's RLE stream: a token word carries a kTokenShift-shifted opcode and a byte count */
#define kEndShapeToken          0L
#define kLineStartToken         1L
#define kDrawPixelsToken        2L
#define kSkipPixelsToken        3L
#define kSingleColorToken       4L
#define kTokenShift             24
#define kCountMask              0x00ffffffL
typedef uint32_t TokenDataType;
#define ALIGN_PTR(p)            (-((int32_t)(p)) & 3)

typedef struct SpriteRec SpriteRec, *SpritePtr;

typedef void (*FrameProcPtr)(SpritePtr srcSpriteP, SWFrameRec *curFrameP,
                             int32_t *frameIndex);
typedef void (*MoveProcPtr)(SpritePtr srcSpriteP);
typedef void (*CollideProcPtr)(SpritePtr srcSpriteP, SpritePtr dstSpriteP,
                               Rect *sectRect);

typedef enum RemovalType {
    kSWDontRemoveSprite = 0,
    kSWRemoveSprite,
    kSWRemoveAndDisposeSprite
} RemovalType;

typedef enum AdvanceType {
    kSWWrapAroundMode = 0,
    kSWPatrollingMode
} AdvanceType;

struct SpriteRec {
    SpriteLayerRec *parentSpriteLayerP;
    SpritePtr nextSpriteP;
    SpritePtr prevSpriteP;
    SpritePtr nextActiveSpriteP;
    SpritePtr nextIdleSpriteP;
    unsigned char isVisible;
    Boolean needsToBeDrawn;
    Boolean needsToBeErased;
    Boolean onTop;
    Boolean justBecameVisible;
    char pad1; /* stand-in: only the size and the place are known */
    Rect destFrameRect;
    Rect oldFrameRect;
    Rect deltaFrameRect;
    DrawProcPtr frameDrawProc;
    short tileDepth;
    Boolean destRectIsVisible;
    Boolean oldRectIsVisible;
    Rect clippedSourceRect;
    Rect destOffscreenRect;
    SWFrameRec **frameArray;
    SWFrameRec *curFrameP;
    int32_t numFrames;
    int32_t maxFrames;
    int32_t frameTimeInterval;
    uint32_t timeOfLastFrameChange;
    int32_t frameAdvance;
    int32_t curFrameIndex;
    int32_t firstFrameIndex;
    int32_t lastFrameIndex;
    FrameProcPtr frameChangeProc;
    int32_t moveTimeInterval;
    uint32_t timeOfLastMove;
    short horizMoveDelta;
    short vertMoveDelta;
    Rect moveBoundsRect;
    MoveProcPtr spriteMoveProc;
    MoveProcPtr realSpriteMoveProc;
    CollideProcPtr spriteCollideProc;
    CGrafPtr sharedPictGWorld;
    CGrafPtr sharedMaskGWorld;
    RemovalType spriteRemoval;
    AdvanceType frameAdvanceMode;
    short translucency;
    short tintRed;
    short tintGreen;
    short tintBlue;
    short tintMode;
    uint32_t tintColor;
    uint32_t rotation;
    short scaledWidth;
    short scaledHeight;
    uint32_t colorValue;
    RGBColor colorRGB;
    Boolean flippedHorizontal;
    Boolean flippedVertical;
    short pad2; /* stand-in: only the size and the place are known */
    int32_t userData;
    RLEPixelDataHdl rleDataH;
    Boolean collisionsDisabled;
    Boolean ownsRLEData;
    Boolean isEmptySprite;
    Boolean splitDeltaRect; /* the update rect is over twice the old frame: draw both frames apart */
};

typedef struct Particle {
    short lifeRemaining;
    int32_t horizLoc;
    int32_t vertLoc;
    int32_t oldHorizLoc;
    int32_t oldVertLoc;
    int32_t horizSpeed;
    int32_t vertSpeed;
    int drawnHorizLoc;
    int drawnVertLoc;
    int shade;
    uint32_t color;
} Particle, *ParticlePtr;

/* what the game calls most */
#define kRLE8ResType 0x726c9138UL
#define kRLEDResType 0x726c9144UL
extern short FindPriorLoadedShipSprite(short spriteID, short count, short which);
extern void DisposeClonedSprite(SpritePtr *p);
extern OSErr SWSetSpriteWorldScreenDrawProc(SpriteWorldPtr spriteWorldP,
                                            DrawProcPtr drawProc);
extern short GetFrameBiggestSize(SWFrameRec *frame);
extern void SWSetPostEraseCallBack(SpriteWorldPtr spriteWorldP, CallBackPtr callBack);
extern void SWSetPostDrawCallBack(SpriteWorldPtr spriteWorldP, CallBackPtr callBack);
extern short GetSpriteXSize(SpriteRec *spr);
extern short GetSpriteYSize(SpriteRec *spr);
extern void SWSetCurrentFrameIndex(SpritePtr srcSpriteP, short frameIndex);
extern void SWSetSpriteLocation(SpritePtr srcSpriteP, short horizLoc,
                                short vertLoc);
extern void SWSetSpriteVisible(SpritePtr srcSpriteP, unsigned char isVisible);
extern void SWSetPortToWorkArea(SpriteWorldPtr sw);
extern void SWSetSpriteWorldMaxFPS(SpriteWorldPtr world, short fps);

/* a frame's mask kinds */
typedef unsigned char MaskType;
#define kNoMask                 0
#define kPixelMask              1
#define kSolidMask              4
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
extern OSErr SWCreateSpriteWorldFromWindow(SpriteWorldPtr *spriteWorldP,
        CWindowPtr srcWindowP, Rect *worldRectP, Rect *offscreenRectP,
        short maxDepth);
extern void SWAnimateSpriteWorld(SpriteWorldPtr spriteWorldP);
extern void SWProcessSpriteWorld(SpriteWorldPtr spriteWorldP);
extern void SWUpdateSpriteWorld(SpriteWorldPtr spriteWorldP,
                                Boolean updateWindow);
extern void SWLockSpriteWorld(SpriteWorldPtr spriteWorldP);
extern void SWSetPortToBackground(SpriteWorldPtr spriteWorldP);
extern Boolean SWIsWindowInForeground(SpriteWorldPtr spriteWorldP);
extern OSErr SWFlagRectAsChanged(SpriteWorldPtr spriteWorldP, Rect *theChangedRect);
extern void SWHideAllSprites(SpriteWorldPtr spriteWorldP);

/* layers */
extern OSErr SWCreateSpriteLayer(SpriteLayerPtr *spriteLayerP);
extern void SWDisposeSpriteLayer(SpriteLayerPtr *spriteLayerPP);
extern void SWLockSpriteLayer(SpriteLayerPtr spriteLayerP);
extern void SWUnlockSpriteLayer(SpriteLayerPtr spriteLayerP);
extern void SWAddSpriteLayer(SpriteWorldPtr spriteWorldP,
                          SpriteLayerPtr newSpriteLayerP);
extern void SWRemoveSpriteLayer(SpriteWorldPtr spriteWorldP,
                          SpriteLayerPtr oldSpriteLayerP);
extern void SWCollideSpriteLayer(SpriteWorldPtr spriteWorldP, SpriteLayerPtr srcSpriteLayerP,
                          SpriteLayerPtr dstSpriteLayerP);
extern void SWSetLayerCallBack(SpriteLayerPtr spriteLayerP,
        CallBackPtr callBack);

/* frames */
extern OSErr SWCreateFrame(GDHandle theGDH, FramePtr *newFrameP, Rect *frameRect,
        short depth, unsigned char createGWorld);
extern Boolean SWDisposeFrame(FramePtr *oldFramePP);
extern void SWDisposeWindowFrame(FramePtr *oldFramePP);
extern void SWLockWindowFrame(FramePtr windowFrameP);
extern void SWSetPortToFrame(FramePtr dstFrameP);
extern void SWInitializeFrame(FramePtr tempFrameP);
extern void SWLockFrame(FramePtr srcFrameP);
extern void SWUnlockFrame(FramePtr srcFrameP);
extern void SWInvertGWorld(GWorldPtr gWorldP);
extern void SWInvertRect(GWorldPtr gWorldP, Rect *rectP);

/* sprites */
extern OSErr SWCloneSprite(SpritePtr cloneSpriteP, SpritePtr *newSpriteP,
                           void *spriteStorageP);
extern OSErr SWCreateEmptySprite(SpritePtr *newSpriteP,
                                 void *spriteStorageP);
extern OSErr SWCreateSpriteFromCicnResource(SpriteWorldPtr destSpriteWorldP, SpritePtr *newSpriteP,
                                 void *spriteStorageP, short cIconID, short maxFrames,
                                 MaskType maskType);
extern OSErr SWRemoveSprite(SpritePtr oldSpriteP);
extern void SWUnlockSprite(SpritePtr srcSpriteP);
extern void SWDisposeSprite(SpritePtr *deadSpritePP);
extern OSErr SWCreateSprite(SpritePtr *newSpriteP, void *spriteStorageP,
                            short maxFrames);
extern OSErr SWAddFrame(SpritePtr srcSpriteP, FramePtr newFrameP);
extern OSErr SWAddSprite(SpriteLayerPtr spriteLayerP, SpritePtr newSpriteP);
extern OSErr SWCreateFrameFromCicnResource(SpriteWorldPtr destSpriteWorld,
        FramePtr *newFrameP, short iconResID,
        MaskType maskType);
extern OSErr SWCreateRLEData(SpritePtr srcSpriteP, short requestedDepth);
extern void SWSetBackgroundColor(SpriteWorldPtr spriteWorldP,
                          RGBColor *color);
extern void SWSetSpriteCollideProc(SpritePtr srcSpriteP,
                          CollideProcPtr collideProc);
extern OSErr SWCreateSpriteFromRLEResource(SpritePtr *newSpriteP, void *spriteStorageP,
                          short rleResID, short maxFrames, short mask);
extern OSErr SWCreateSpriteFromSinglePictXY(SpriteWorldPtr destSpriteWorldP,
                          SpritePtr *newSpriteP, void *spriteStorageP, short pictResID,
                          short maskResID, short frameWidth, short frameHeight,
                          short borderWidth, short borderHeight, short maxFrames,
                          MaskType maskType);
extern void SWWindowMoved(SpriteWorldPtr spriteWorldP);
extern Boolean sw_depth_ok(SpriteWorldPtr spriteWorldP);
extern OSErr SWCloneFramesFromMaster(SpritePtr dstSpriteP, SpritePtr masterSpriteP);
extern void SWSetSpriteFrameRange(SpritePtr srcSpriteP, short firstFrameIndex,
                                  short lastFrameIndex);
extern void SWTempSpriteMoveProc(SpritePtr srcSpriteP);
extern OSErr SWSetSpriteDrawProc(SpritePtr srcSpriteP,
                                 DrawProcPtr drawProc);
extern void SWLockSprite(SpritePtr srcSpriteP);
extern Boolean SWRLECollision(SpritePtr srcSpriteP,
                           SpritePtr dstSpriteP);
extern Boolean SWRLECollisionWithPoint(SpritePtr srcSpriteP,
                                    Point *testPoint);
extern Boolean SWRadiusCollision(SpritePtr srcSpriteP,
                              SpritePtr dstSpriteP);
extern Boolean SWIsSpriteInRect(SpritePtr srcSpriteP,
                             Rect *testRect);
extern void SWStdSpriteDrawProc(FramePtr srcFrameP, FramePtr dstFrameP,
                                Rect *srcRect, Rect *dstRect);

/* draw procs */
extern void SWCopyBitsDrawProc(FramePtr srcFrameP, FramePtr dstFrameP,
                               Rect *srcRect, Rect *dstRect);
extern void BlitPixieRLEDrawProc(FramePtr srcFrameP, FramePtr dstFrameP,
                                 Rect *srcRect, Rect *dstRect);
extern void BlitPixieRectDrawProc(FramePtr srcFrameP, FramePtr dstFrameP,
                                 Rect *srcRect, Rect *dstRect);
extern void BlitPixieRLETranslucentDrawProc(FramePtr srcFrameP, FramePtr dstFrameP,
                                 Rect *srcRect, Rect *dstRect);
extern void BlitPixieFloatingRectDrawProc(FramePtr srcFrameP, FramePtr dstFrameP,
                                 Rect *srcRect, Rect *dstRect, short level,
                                 int32_t backgroundValue);
extern void BlitPixieMaskDrawProc(FramePtr srcFrameP, FramePtr dstFrameP,
                                 Rect *srcRect, Rect *dstRect);
extern void BlitPixiePartialMaskDrawProc(FramePtr srcFrameP, FramePtr dstFrameP,
                                 Rect *srcRect, Rect *dstRect);
extern Boolean BlitPixieRLECollisionProc(SpritePtr srcSpriteP, SpritePtr dstSpriteP,
                                 Rect *srcRect, Rect *dstRect);
extern Boolean BlitPixieRLEPointCollisionProc(SpritePtr srcSpriteP, Point *testPoint,
                                 Rect *destRect);
extern void BlitCopyLine(FramePtr srcFrameP, FramePtr dstFrameP,
                                 Point srcPoint, Point dstPoint);
extern void CopyLine(FramePtr srcFrameP, FramePtr dstFrameP,
                                 Point srcPoint, Point dstPoint);
extern void BlitTranslucentLine(FramePtr dstFrameP, Point srcPoint, Point dstPoint,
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
extern void MoveParticles(void);
extern "C" SpritePtr gSWCurrentSpriteBeingDrawn;
extern "C" SpriteWorldPtr gSWCurrentSpriteWorld;

/* the rect blitters: whole-rect copies, src first */
extern void BlitPixieRect(unsigned char *srcPixels, unsigned char *dstPixels,
        int32_t srcRowBytes, int32_t dstRowBytes, unsigned short byteWidth,
        unsigned short numRows);
extern void BlitPixieFloatingRect(unsigned char *srcPixels, unsigned char *dstPixels,
        int32_t srcRowBytes, int32_t dstRowBytes, unsigned short byteWidth,
        unsigned short numRows, unsigned short level);
extern void BlitPixieMask(unsigned char *srcPixels, unsigned char *dstPixels,
        unsigned char *maskPixels, uint32_t srcRowBytes, uint32_t dstRowBytes,
        unsigned short byteWidth, unsigned short numRows);
extern void BlitPixiePartialMask(unsigned char *srcPixels, unsigned char *dstPixels,
        unsigned char *maskPixels, uint32_t srcRowBytes, uint32_t dstRowBytes,
        unsigned short byteWidth, unsigned short numRows);
extern Boolean BlitPixieRLECollision(unsigned char *srcTokens, unsigned char *dstTokens,
        Rect *srcRect, Rect *dstRect);
extern Boolean BlitPixieRLECollisionWithPoint(unsigned char *srcTokens, Point *testPoint,
        Rect *srcRect);
extern OSErr BlitPixieRLEParsePixels(unsigned char *srcStartAddrP, unsigned char *maskStartAddrP,
        uint32_t rowBytes, unsigned short numBytesPerRow, unsigned short numberOfScanLines,
        unsigned short depth, void ***newPixCode);

/* the RLE blitters: token stream in, one sprite each */
extern void BlitPixieRLETranslucent(unsigned char *srcTokens, unsigned char *dstPixel,
                            int32_t dstRowBytes);
extern void BlitPixieRLEAddOver(unsigned char *srcTokens, unsigned char *dstPixel,
                            int32_t dstRowBytes);
extern void BlitPixieRLETranslucent8(unsigned char *srcTokens, unsigned char *dstPixel,
                            int32_t dstRowBytes);
extern void BlitPixieRLEAddOver8(unsigned char *srcTokens, unsigned char *dstPixel,
                            int32_t dstRowBytes);
extern void BlitPixieRLETranslucentClipped(unsigned char *srcTokens, unsigned char *dstPixel,
                            int32_t dstRowBytes, Rect *dstClipRect);
extern void BlitPixieRLEAddOverClipped(unsigned char *srcTokens, unsigned char *dstPixel,
                            int32_t dstRowBytes, Rect *dstClipRect);
extern void BlitPixieRLETranslucentClipped8(unsigned char *srcTokens, unsigned char *dstPixel,
                            int32_t dstRowBytes, Rect *dstClipRect);
extern void BlitPixieRLEAddOverClipped8(unsigned char *srcTokens, unsigned char *dstPixel,
                            int32_t dstRowBytes, Rect *dstClipRect);

/* the pixie blitters: one scanline each, dst first */
extern void BlitPixieTranslucentClearCopy8(unsigned char *dst,
        unsigned char *src, int bytes,
        unsigned char clearValue);
extern void BlitPixieFloatingRect8(unsigned char *srcPixels,
        unsigned char *dstPixels, uint32_t srcRowBytes, uint32_t dstRowBytes,
        unsigned short byteWidth, unsigned short numRows,
        unsigned short backgroundValue);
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
extern void BlitPixieRLEClipped(unsigned char *srcTokens, unsigned char *dstPixel,
                                int32_t dstRowBytes, Rect *dstClipRect);
extern uint32_t fix_power_of_two(uint32_t level);

/* the blitters' shared state */
extern uint32_t alpha;
extern uint32_t alphaR;
extern uint32_t alphaG;
extern uint32_t alphaB;
extern uint32_t overR;
extern uint32_t overG;
extern uint32_t overB;
extern uint32_t overBias;
extern short scaleR;
extern short scaleG;
extern short scaleB;
extern uint32_t biasColor;
#define kAlphaLevels 5                              /* the blend levels of the 8-bit blits, the last one full */
extern unsigned char *alphaTable[kAlphaLevels][256];

/* translucent blends */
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

/* lines */
extern void DrawTranslucentLine(FramePtr dstFrameP, Point srcPoint, Point dstPoint,
                                uint32_t color, short srcShade, short dstShade,
                                short srcRamp, short dstRamp);
extern Boolean SWClipLineWithRect(Point *srcPoint, Point *dstPoint, Rect *clipRectP);

/* errors */
typedef void (*CleanUpCallBackPtr)(void);
/* SW_FILE is the SpriteWorld file's name; the lines are those of the original file */
#define SW_ASSERT(condition, line) if (!(condition)) SWAssertFail(SW_FILE, line)
#define GetGWorld(port, device) (GetPort(port), *(device) = GetGWorldDevice(*(port)))
extern void SWAssertFail(char *filename, int lineNum);
extern void SWSetStickyIfError(OSErr errNum);

/* particles */
extern void EraseParticlesOffscreen(SpriteWorldPtr spriteWorldP);
extern void UpdateParticlesInWindow(SpriteWorldPtr spriteWorldP);
extern OSErr SWEnterSpriteWorld(void);
extern void SetParticleScrollOffset(int h, int v);

extern uint32_t SWGetValueFromColor(FramePtr dstFrameP, RGBColor *color);
extern OSErr SWCreateWindowFrame(CWindowPtr srcWindowP, FramePtr *newFrameP,
                                 Rect *frameRect, short maxHeight);
extern OSErr SWCreateSpriteWorld(GDHandle mainGDH, SpriteWorldPtr *spriteWorldP,
                                 FramePtr windowFrameP, FramePtr backFrameP,
                                 FramePtr workFrameP, short maxDepth);
extern OSErr SWCreateGWorldFromPictResource(SpriteWorldPtr destSpriteWorld,
                                    GWorldPtr *pictGWorldP, short pictResID,
                                    Boolean useGetPicture);
extern OSErr SWCreateGWorldFromPict(SpriteWorldPtr destSpriteWorld,
                                    GWorldPtr *pictGWorld,
                                    PicHandle pictH);
extern OSErr SWCreateGWorldFromCIconMask(SpriteWorldPtr destSpriteWorld,
                                    GWorldPtr *maskGWorldP,
                                    CIconHandle cIconH);
extern OSErr SWCreatePixelMaskFromGWorld(GWorldPtr pictureGWorld,
                                    GWorldPtr maskGWorld, Rect *rectP);
extern OSErr SWCreateFrameFromGWorldAndRectStart(GWorldPtr *tempMaskGWorld,
                                    short maxWidth, short maxHeight,
                                    MaskType maskType);
extern void SWCreateFrameFromGWorldAndRectFinish(GWorldPtr tempMaskGWorld);
extern OSErr SWCreateFrameFromGWorldAndRectPartial(FramePtr *newFrameP,
                                    GWorldPtr pictGWorld, GWorldPtr maskGWorld,
                                    GWorldPtr tempMaskGWorld, Rect *frameRect,
                                    MaskType maskType);
extern void SWCreateRegionFromGWorldAndRectFinish(GWorldPtr tempMaskGWorld);

extern void SWFindSpritesToBeRemoved(SpriteWorldPtr spriteWorldP);
extern void SWCloseSprite(SpritePtr deadSpriteP);
extern void SWClearStickyError(void);
extern void SWStdWorldDrawProc(FramePtr srcFrameP, FramePtr dstFrameP,
                               Rect *srcRect, Rect *dstRect);
extern OSErr SWFixImageGWorld(GWorldPtr pictureGWorld, GWorldPtr maskGWorld,
                              Rect *rectP);
extern void SWUnlockWindowFrame(FramePtr windowFrameP);
extern void SWWindowFrameMoved(FramePtr windowFrameP, Rect *frameRect);

extern void SWCheckIdleSpriteOverlap(SpriteWorldPtr spriteWorldP,
                                     SpritePtr idleSpriteP,
                                     SpritePtr headActiveSpriteP);

#define SW_SET_RECT(theRect, myleft, mytop, myright, mybottom) \
{ \
    theRect.left = myleft; \
    theRect.top = mytop; \
    theRect.right = myright; \
    theRect.bottom = mybottom; \
}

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

extern void Randomize(void);
extern short GetRandom(short min, short max);

#endif
