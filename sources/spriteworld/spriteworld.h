/* the SpriteWorld fork */
#ifndef SPRITEWORLD_H
#define SPRITEWORLD_H

struct SpriteRec;
struct SpriteWorldRec;

typedef struct UpdateRectStruct {
    Rect                   updateRect;
    struct UpdateRectStruct *nextRectStructP;
} UpdateRectStruct, *UpdateRectStructPtr;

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
    unsigned long frameRowBytes;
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
    unsigned long *scanLinePtrArray;
    RLEPixelDataHdl rleDataH;
    unsigned char *rleTokenStart;
    long userData;
} SWFrameRec;

typedef SWFrameRec *FramePtr;

typedef void (*DrawProcPtr)(SWFrameRec *srcFrameP, SWFrameRec *dstFrameP,
                            Rect *srcRect, Rect *dstRect);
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
    long numTilesChanged;
    Rect *changedTiles;
    long changedTilesArraySize;
    CallBackPtr tileChangeProc;
    void (*tileRectDrawProc)(struct SpriteWorldRec *, Rect *, Boolean);
    DrawProcPtr tileMaskDrawProc;
    DrawProcPtr partialMaskDrawProc;
    GDHandle mainSWGDH;
    short pixelDepth;
    short fpsTimeInterval;
    unsigned long runningTimeCount;
    UnsignedWide lastMicroseconds;
    unsigned long timeOfLastFrame;
    Boolean frameHasOccurred;
    Boolean thereAreNonScrollingLayers;
    Boolean pad1;
    RGBColor backgroundColor;
    long backgroundValue;
    Boolean fastBlit;
    RgnHandle windowRgn;
    long userData;
} SpriteWorldRec, *SpriteWorldPtr;

typedef struct SpriteLayerRec {
    struct SpriteLayerRec *nextSpriteLayerP;
    struct SpriteLayerRec *prevSpriteLayerP;
    struct SpriteRec *headSpriteP;
    struct SpriteRec *tailSpriteP;
    void (*layerCallBack)(struct SpriteWorldRec *);
    long userData;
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
#define kRedMask   0x7c007c00
#define kGreenMask 0x03e003e0
#define kBlueMask  0x001f001f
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
    ((unsigned long *) ( (frame)->frameBaseAddr + SW_ROWBYTES(frame,y) + ((x) << 2) ))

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
#define kEndShapeToken    0L
#define kLineStartToken   1L
#define kDrawPixelsToken  2L
#define kSkipPixelsToken  3L
#define kSingleColorToken 4L
#define kTokenShift       24
#define kCountMask        0x00ffffffL
typedef unsigned long TokenDataType;
#define PtrAddBytes(p, n)       ((char *)(p) += (n))
#define ALIGN_PTR(p)            (-((long)(p)) & 3)

typedef struct SpriteRec SpriteRec, *SpritePtr;

typedef void (*FrameProcPtr)(SpritePtr srcSpriteP, SWFrameRec *curFrameP,
                             long *frameIndex);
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
    long numFrames;
    long maxFrames;
    long frameTimeInterval;
    unsigned long timeOfLastFrameChange;
    long frameAdvance;
    long curFrameIndex;
    long firstFrameIndex;
    long lastFrameIndex;
    FrameProcPtr frameChangeProc;
    long moveTimeInterval;
    unsigned long timeOfLastMove;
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
    unsigned long tintColor;
    unsigned long rotation;
    short scaledWidth;
    short scaledHeight;
    unsigned long colorValue;
    RGBColor colorRGB;
    Boolean flippedHorizontal;
    Boolean flippedVertical;
    short pad2; /* stand-in: only the size and the place are known */
    long userData;
    RLEPixelDataHdl rleDataH;
    Boolean collisionsDisabled;
    Boolean ownsRLEData;
    Boolean isEmptySprite;
    Boolean splitDeltaRect; /* the update rect is over twice the old frame: draw both frames apart */
};

typedef struct Particle {
    short lifeRemaining;
    long horizLoc;
    long vertLoc;
    long oldHorizLoc;
    long oldVertLoc;
    long horizSpeed;
    long vertSpeed;
    long drawnHorizLoc;
    long drawnVertLoc;
    long shade;
    unsigned long color;
} Particle, *ParticlePtr;

/* a frame's mask kinds */
typedef enum MaskType {
    kNoMask = 0,
    kPixelMask = 1,
    kRegionMask = 2,
    kFatMask = (kPixelMask + kRegionMask),
    kSolidMask = 4
} MaskType;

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

extern OSErr SWSetSpriteWorldScreenDrawProc(SpriteWorldPtr spriteWorldP,
                                            DrawProcPtr drawProc);
extern void SWSetPostEraseCallBack(SpriteWorldPtr spriteWorldP, CallBackPtr callBack);
extern void SWSetPostDrawCallBack(SpriteWorldPtr spriteWorldP, CallBackPtr callBack);
extern void SWSetPortToWorkArea(SpriteWorldPtr sw);
extern void SWSetSpriteWorldMaxFPS(SpriteWorldPtr world, short fps);
extern void SWSetPortToWindow(SpriteWorldPtr spriteWorld);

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
extern void SWSetCurrentFrameIndex(SpritePtr srcSpriteP, short frameIndex);
extern void SWSetSpriteLocation(SpritePtr srcSpriteP, short horizLoc,
                                short vertLoc);
extern void SWSetSpriteVisible(SpritePtr srcSpriteP, unsigned char isVisible);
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
                                 long backgroundValue);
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
                                 unsigned long color, unsigned long alpha, unsigned long dstShade,
                                 unsigned long srcRamp, unsigned long dstRamp);
extern void DrawBeam(FramePtr dstFrameP, Point srcPoint, Point dstPoint, unsigned long color,
                     short halfWidth, unsigned long coronaColor, short fadeStep);
extern void DrawLightningBeam(FramePtr dstFrameP, FramePtr windowFrameP, Point srcPoint, Point dstPoint,
                              unsigned long color, short width, short segPercent, short jitter,
                              short shade);
extern void EraseBeam(FramePtr srcFrameP, FramePtr dstFrameP, Point srcPoint, Point dstPoint,
                      short halfWidth, short fadeStep);
extern void EraseLightningBeam(FramePtr srcFrameP, FramePtr dstFrameP,
                               Point srcPoint, Point dstPoint,
                               short halfWidth, short segPercent, short jitter);
extern short GetGDeviceDepth(GDHandle theGDH);
extern void MoveParticles(void);
extern SpritePtr gSWCurrentSpriteBeingDrawn;
extern SpriteWorldPtr gSWCurrentSpriteWorld;

/* the rect blitters: whole-rect copies, src first */
extern void BlitPixieRect(unsigned char *srcPixels, unsigned char *dstPixels,
        long srcRowBytes, long dstRowBytes, unsigned short byteWidth,
        unsigned short numRows);
extern void BlitPixieFloatingRect(unsigned char *srcPixels, unsigned char *dstPixels,
        long srcRowBytes, long dstRowBytes, unsigned short byteWidth,
        unsigned short numRows, unsigned short level);
extern void BlitPixieMask(unsigned char *srcPixels, unsigned char *dstPixels,
        unsigned char *maskPixels, unsigned long srcRowBytes, unsigned long dstRowBytes,
        unsigned short byteWidth, unsigned short numRows);
extern void BlitPixiePartialMask(unsigned char *srcPixels, unsigned char *dstPixels,
        unsigned char *maskPixels, unsigned long srcRowBytes, unsigned long dstRowBytes,
        unsigned short byteWidth, unsigned short numRows);
extern Boolean BlitPixieRLECollision(unsigned char *srcTokens, unsigned char *dstTokens,
        Rect *srcRect, Rect *dstRect);
extern Boolean BlitPixieRLECollisionWithPoint(unsigned char *srcTokens, Point *testPoint,
        Rect *srcRect);
extern OSErr BlitPixieRLEParsePixels(unsigned char *srcStartAddrP, unsigned char *maskStartAddrP,
        unsigned long rowBytes, unsigned short numBytesPerRow, unsigned short numberOfScanLines,
        unsigned short depth, void ***newPixCode);

/* the RLE blitters: token stream in, one sprite each */
extern void BlitPixieRLETranslucent(unsigned char *srcTokens, unsigned char *dstPixel,
                            long dstRowBytes);
extern void BlitPixieRLEAddOver(unsigned char *srcTokens, unsigned char *dstPixel,
                            long dstRowBytes);
extern void BlitPixieRLETranslucent8(unsigned char *srcTokens, unsigned char *dstPixel,
                            long dstRowBytes);
extern void BlitPixieRLEAddOver8(unsigned char *srcTokens, unsigned char *dstPixel,
                            long dstRowBytes);
extern void BlitPixieRLETranslucentClipped(unsigned char *srcTokens, unsigned char *dstPixel,
                            long dstRowBytes, Rect *dstClipRect);
extern void BlitPixieRLEAddOverClipped(unsigned char *srcTokens, unsigned char *dstPixel,
                            long dstRowBytes, Rect *dstClipRect);
extern void BlitPixieRLETranslucentClipped8(unsigned char *srcTokens, unsigned char *dstPixel,
                            long dstRowBytes, Rect *dstClipRect);
extern void BlitPixieRLEAddOverClipped8(unsigned char *srcTokens, unsigned char *dstPixel,
                            long dstRowBytes, Rect *dstClipRect);

/* the pixie blitters: one scanline each, dst first */
extern void BlitPixieMemCopy(unsigned char *dst, unsigned char *src,
                             int bytes);
extern void BlitPixieMemSet(unsigned char *dst, unsigned long value,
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
                         long dstRowBytes);
extern void BlitPixieRLEClipped(unsigned char *srcTokens, unsigned char *dstPixel,
                                long dstRowBytes, Rect *dstClipRect);
extern unsigned long fix_power_of_two(unsigned long level);

/* the blitters' shared state */

extern unsigned long alpha;
extern unsigned long alphaR;
extern unsigned long alphaG;
extern unsigned long alphaB;
extern unsigned long overR;
extern unsigned long overG;
extern unsigned long overB;
extern unsigned long overBias;
extern short scaleR;
extern short scaleG;
extern short scaleB;
extern unsigned long biasColor;
#define kAlphaLevels 5                              /* the blend levels of the 8-bit blits, the last one full */
extern unsigned char *alphaTable[kAlphaLevels][256];

/* lines */
extern void DrawTranslucentLine(FramePtr dstFrameP, Point srcPoint, Point dstPoint,
                                unsigned long color, short srcShade, short dstShade,
                                short srcRamp, short dstRamp);
extern Boolean SWClipLineWithRect(Point *srcPoint, Point *dstPoint, Rect *clipRectP);

/* errors */
typedef void (*CleanUpCallBackPtr)(void);
/* a failed check stops the game with the file and the line; both are the original's, so the line is written out. SW_FILE is the
   file's name, defined at its head */
#define kSWSourceDir "/Users/jerome/Ambrosia/ev_nova1.1.0/sources/3rdparty/ev_nova/__obsolete__/Libraries/SpriteWorld 2.3.1/SpriteWorld Files/Sources/"
#define SW_ASSERT(condition, line) if (!(condition)) SWAssertFail(kSWSourceDir SW_FILE, line)
extern void SWAssertFail(char *filename, int lineNum);
extern void SWSetStickyIfError(OSErr errNum);
extern void BlitPixieGetProcessorType(void);
extern Rect *GetRgnBBox(RgnHandle rgn);

/* particles */
extern void EraseParticlesOffscreen(SpriteWorldPtr spriteWorldP);
extern void UpdateParticlesInWindow(SpriteWorldPtr spriteWorldP);
extern OSErr SWEnterSpriteWorld(void);
extern void SetParticleScrollOffset(int h, int v);

extern unsigned long SWGetValueFromColor(FramePtr dstFrameP, RGBColor *color);
extern OSErr SWCreateWindowFrame(CWindowPtr srcWindowP, FramePtr *newFrameP,
                                 Rect *frameRect, short maxHeight);
extern OSErr SWCreateSpriteWorld(GDHandle mainGDH, SpriteWorldPtr *spriteWorldP,
                                 FramePtr windowFrameP, FramePtr backFrameP,
                                 FramePtr workFrameP, short maxDepth);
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

/* the legacy pipeline sets port and device; the other one leaves the device to the port */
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

/* masks, and changes of a whole GWorld */
extern void SWSetFrameMaskRgn(FramePtr srcFrameP, RgnHandle maskRgn);
extern OSErr SWCreateRegionFromCIconMask(RgnHandle *maskRgn, CIconHandle cIconH);
extern OSErr SWCreateRegionFromGWorldAndRect(RgnHandle *maskRgn, GWorldPtr maskGWorld, Rect *frameRect);
extern OSErr SWCreateRegionFromGWorldAndRectStart(GWorldPtr *tempMaskGWorld, short maxWidth, short maxHeight);
extern OSErr SWCreateRegionFromGWorldAndRectPartial(RgnHandle *maskRgn, GWorldPtr maskGWorld,
        GWorldPtr tempMaskGWorld, Rect *frameRect);
extern OSErr SWCreateRegionMaskFromGWorld(GWorldPtr pictureGWorld, Rect *pictureRect, RgnHandle maskRegion);
extern void SWSetTransparentColor(RGBColor *RGB);
extern RGBColor gSWTransparentColor;
extern Boolean SWAlignFrameToWindow(FramePtr dstFrameP, FramePtr windowFrameP);
extern OSErr SWCreateMaskAndFixImage(GWorldPtr pictureGWorld, GWorldPtr maskGWorld, Rect *rectP);
extern void SWCopyGWorlds(GWorldPtr srcGWorldP, GWorldPtr dstGWorldP);
extern void SWFlipPixelsHorizontally(GWorldPtr dstGWorldP, Rect *rectP);
extern void SWFlipPixelsVertically(GWorldPtr dstGWorldP, Rect *rectP);
extern OSErr SWBlackenGWorld(GWorldPtr oldGWorld);
extern OSErr SWWhitenGWorld(GWorldPtr oldGWorld);
extern OSErr SWFastWhitenGWorld(GWorldPtr pictureGWorld);
extern OSErr SWStickyError(void);
extern Boolean SWHasSystem7(void);

/* the masking blitters' alpha-free colour masks */
#define kAlphaMask16 0x7FFF
#define kAlphaMask32 0x00FFFFFFL

/* more of BlitPixie: solid colours, doubled rectangles, flipped copies, collisions of masks */
typedef struct BlitPixieOffsetInfo {
    long srcOffsetAtoB;
    long srcOffsetBtoA;
    long dstOffsetAtoB;
    long dstOffsetBtoA;
} BlitPixieOffsetInfo, *BlitPixieOffsetInfoPtr;
extern void BlitPixieClear(unsigned char *dstPixel, unsigned long dstRowBytes,
        unsigned short bytes, unsigned short rows, unsigned long color);
extern void BlitPixieDoubleRects(unsigned char *src, unsigned char *dst, unsigned short bytesA,
        unsigned short bytesB, unsigned short rows, BlitPixieOffsetInfo *info);
extern void BlitPixieMaskColor(unsigned long srcColor, unsigned char *dstPixelP,
        unsigned char *maskPixelP, unsigned long srcOffset, unsigned long dstOffset,
        unsigned short numBytesPerRow, unsigned short rowsToCopy);
extern Boolean BlitPixieMaskCollision(unsigned char *maskPtr1, unsigned char *maskPtr2,
        unsigned long rowBytes1, unsigned long rowBytes2, unsigned short bytes,
        unsigned short rows);
extern void BlitPixieFlip8Bit(unsigned char *src, unsigned char *dst,
        unsigned long srcRowBytes, unsigned long dstRowBytes, unsigned short width,
        unsigned short height);
extern void BlitPixieFlip16Bit(unsigned short *src, unsigned short *dst,
        unsigned long srcRowBytes, unsigned long dstRowBytes, unsigned short width,
        unsigned short height);
extern void BlitPixieFlip32Bit(unsigned long *src, unsigned long *dst,
        unsigned long srcRowBytes, unsigned long dstRowBytes, unsigned short width,
        unsigned short height);
extern void BlitPixieFlipMask8Bit(unsigned char *src, unsigned char *dst,
        unsigned char *mask, unsigned long srcRowBytes, unsigned long dstRowBytes,
        unsigned short width, unsigned short height);
extern void BlitPixieFlipMask16Bit(unsigned short *src, unsigned short *dst,
        unsigned short *mask, unsigned long srcRowBytes, unsigned long dstRowBytes,
        unsigned short width, unsigned short height);
extern void BlitPixieFlipMask32Bit(unsigned long *src, unsigned long *dst,
        unsigned long *mask, unsigned long srcRowBytes, unsigned long dstRowBytes,
        unsigned short width, unsigned short height);
extern Boolean BlitPixieFlipMaskCollision(unsigned char *maskPtr1, unsigned char *maskPtr2,
        unsigned long rowBytes1, unsigned long rowBytes2, unsigned short bytes,
        unsigned short rows);
extern void BlitPixieFlipMaskColor(unsigned long srcColor, unsigned char *dstPixelP,
        unsigned char *maskPixelP, unsigned long srcRowBytes, unsigned long dstRowBytes,
        unsigned short bytes, unsigned short rows);
extern void BlitPixieRLEColor(unsigned char *srcTokens, unsigned long srcColor,
        unsigned char *dstPixel, unsigned long dstRowBytes);
extern void BlitPixieRLEColorClipped(unsigned char *srcTokens, unsigned long srcColor,
        unsigned char *dstPixel, unsigned long dstOffset, Rect *dstClipRect);
typedef struct StarArray {
    short horizLoc;
    short vertLoc;
    short oldHorizLoc;
    short oldVertLoc;
    short horizSpeed;
    short vertSpeed;
    unsigned long color;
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
extern void SWGetColorFromValue(FramePtr dstFrameP, RGBColor *color, unsigned long pixelValue);
extern void SWSetPixel(FramePtr dstFrameP, short x, short y, unsigned long color);
extern unsigned long SWGetPixel(FramePtr srcFrameP, short x, short y);
extern void SWAnimateStarField(SpriteWorldPtr spriteWorldP, StarArray *starArray, short numStars,
        unsigned long backColor);
extern void BlitPixieClearDrawProc(FramePtr srcFrameP, FramePtr dstFrameP, Rect *srcRect,
                                   Rect *dstRect);
extern void BlitPixieMaskColorDrawProc(FramePtr srcFrameP, FramePtr dstFrameP, Rect *srcRect,
                                       Rect *dstRect);
extern void BlitPixieRLEColorDrawProc(FramePtr srcFrameP, FramePtr dstFrameP, Rect *srcRect,
                                      Rect *dstRect);
extern void BlitPixieFlipRectDrawProc(FramePtr srcFrameP, FramePtr dstFrameP, Rect *srcRect,
                                      Rect *dstRect);
extern void BlitPixieFlipMaskDrawProc(FramePtr srcFrameP, FramePtr dstFrameP, Rect *srcRect,
                                      Rect *dstRect);
extern void BlitPixieFlipMaskColorDrawProc(FramePtr srcFrameP, FramePtr dstFrameP, Rect *srcRect,
                                           Rect *dstRect);
extern void BlitPixieCompiledSpriteDrawProc(FramePtr srcFrameP, FramePtr dstFrameP, Rect *srcRect,
                                            Rect *dstRect);
extern void BlitPixieAllBitRectDrawProc(FramePtr srcFrameP, FramePtr dstFrameP, Rect *srcRect,
                                        Rect *dstRect);
extern void BlitPixieAllBitMaskDrawProc(FramePtr srcFrameP, FramePtr dstFrameP, Rect *srcRect,
                                        Rect *dstRect);
extern void BlitPixieAllBitPartialMaskDrawProc(FramePtr srcFrameP, FramePtr dstFrameP, Rect *srcRect,
                                               Rect *dstRect);
extern Boolean BlitPixieMaskCollisionProc(SpritePtr srcSpriteP, SpritePtr dstSpriteP, Rect *srcRect,
                                          Rect *dstRect);
extern Boolean BlitPixieFlipMaskCollisionProc(SpritePtr srcSpriteP, SpritePtr dstSpriteP, Rect *srcRect,
                                              Rect *dstRect);

/* more of the layers */
extern void SWRemoveAllSpritesFromLayer(SpriteLayerPtr srcSpriteLayerP);
extern void SWDisposeAllSpritesInLayer(SpriteLayerPtr spriteLayerP);
extern short SWCountNumSpritesInLayer(SpriteLayerPtr spriteLayerP);
extern OSErr SWSwapSprite(SpritePtr srcSpriteP, SpritePtr dstSpriteP);
extern OSErr SWInsertSpriteAfterSprite(SpritePtr newSpriteP, SpritePtr dstSpriteP);
extern OSErr SWInsertSpriteBeforeSprite(SpritePtr newSpriteP, SpritePtr dstSpriteP);
extern SpritePtr SWGetNextSprite(SpriteLayerPtr spriteLayerP, SpritePtr curSpriteP);
extern SpritePtr SWGetPreviousSprite(SpriteLayerPtr spriteLayerP, SpritePtr curSpriteP);
extern void SWSortSpriteLayer(SpriteLayerPtr theLayer);
extern void SWPauseSpriteLayer(SpriteLayerPtr spriteLayerP);
extern void SWUnpauseSpriteLayer(SpriteLayerPtr spriteLayerP);
extern void SWSetLayerAsNonScrolling(SpriteLayerPtr spriteLayerP, Boolean layerIsNonScrolling);
extern SpritePtr SWFindSpriteByPoint(SpriteLayerPtr spriteLayerP, SpritePtr startSpriteP,
                                     Point testPoint);
extern Boolean SWIsPointInSprite(SpritePtr srcSpriteP, Point testPoint);

/* more of the sprites */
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

extern void DebugInteger(long n);
extern OSErr SWCreateSpriteFromPictResource(SpriteWorldPtr destSpriteWorldP, SpritePtr *newSpriteP,
        void *spriteStorageP, short pictResID, short maskResID, short maxFrames,
        MaskType maskType);
extern OSErr SWCreateSpriteFromSinglePict(SpriteWorldPtr destSpriteWorldP, SpritePtr *newSpriteP,
        void *spriteStorageP, short pictResID, short maskResID, short frameDimension,
        short borderWidth, MaskType maskType);
extern OSErr SWUpdateSpriteFromPictResource(SpritePtr theSpriteP, short pictResID);
extern OSErr SWSaveRLESprite(SpritePtr srcSpriteP, short rleResID);
extern OSErr SWCloneSpriteFromTile(SpriteWorldPtr spriteWorldP, SpritePtr *newSpriteP,
        void *spriteStorageP, short firstTileID, short lastTileID);
extern void SWRemoveSpriteFromAnimation(SpriteWorldPtr spriteWorldP, SpritePtr spriteP,
        Boolean disposeOfSprite);
extern void SWFlipSprite(SpritePtr srcSpriteP, FlipType direction);
extern OSErr SWInsertFrame(SpritePtr srcSpriteP, FramePtr newFrameP, long frameIndex);
extern void SWRemoveFrame(SpritePtr srcSpriteP, FramePtr oldFrameP);
extern void SWStdSpriteColorDrawProc(FramePtr srcFrameP, FramePtr dstFrameP, Rect *srcRect,
        Rect *dstRect);
extern OSErr SWSetCurrentFrame(SpritePtr srcSpriteP, FramePtr newFrameP);
extern void SWSetSpriteColor(SpritePtr srcSpriteP, RGBColor *color);
extern void SWSetSpriteFlippedMode(SpritePtr srcSpriteP, Boolean flippedHorizontal,
        Boolean flippedVertical);
extern void SWSetSpriteFrameAdvance(SpritePtr srcSpriteP, short frameAdvance);
extern void SWSetSpriteFrameAdvanceMode(SpritePtr srcSpriteP, AdvanceType advanceMode);
extern void SWSetSpriteFrameTime(SpritePtr srcSpriteP, long timeInterval);
extern void SWSetSpriteFrameProc(SpritePtr srcSpriteP, FrameProcPtr frameProc);
extern void SWSetSpriteMoveBounds(SpritePtr srcSpriteP, Rect *moveBoundsRect);
extern void SWSetSpriteMoveDelta(SpritePtr srcSpriteP, short horizDelta, short vertDelta);
extern void SWSetSpriteMoveTime(SpritePtr srcSpriteP, long timeInterval);
extern void SWSetSpriteMoveProc(SpritePtr srcSpriteP, MoveProcPtr moveProc);
extern short SWGetSpriteVertLoc(SpritePtr srcSpriteP);
extern short SWGetSpriteHorizLoc(SpritePtr srcSpriteP);
extern void SWMoveSprite(SpritePtr srcSpriteP, short horizLoc, short vertLoc);
extern void SWOffsetSprite(SpritePtr srcSpriteP, short horizOffset, short vertOffset);
extern Boolean SWBounceSprite(SpritePtr srcSpriteP);
extern Boolean SWWrapSprite(SpritePtr srcSpriteP);
extern Boolean SWRegionCollision(SpritePtr srcSpriteP, SpritePtr dstSpriteP);
extern Boolean SWPixelCollision(SpritePtr srcSpriteP, SpritePtr dstSpriteP);
extern Boolean SWIsSpriteFullyInRect(SpritePtr srcSpriteP, Rect *testRect);
extern OSErr SWCreateFrameFromPictResource(SpriteWorldPtr destSpriteWorldP, FramePtr *newFrameP,
        short pictResID, short maskResID, MaskType maskType);
extern OSErr SWUpdateFrameMasks(FramePtr srcFrameP);

/* scrolling */
typedef void (*WorldMoveProcPtr)(SpriteWorldPtr spriteWorldP, SpritePtr followSpriteP);
typedef void (*DoubleDrawProcPtr)(FramePtr srcFrameP, FramePtr dstFrameP, Rect *srcRectA,
                                  Rect *dstRectA, Rect *srcRectB, Rect *dstRectB);
extern void BlitPixieDoubleRectDrawProc(FramePtr srcFrameP, FramePtr dstFrameP, Rect *srcRectA,
        Rect *dstRectA, Rect *srcRectB, Rect *dstRectB);
extern void SWUpdateScrollingWindow(SpriteWorldPtr spriteWorldP);
extern void SWUpdateScrollingSpriteWorld(SpriteWorldPtr spriteWorldP, Boolean updateWindow);
extern void SWProcessScrollingSpriteWorld(SpriteWorldPtr spriteWorldP);
extern void SWAnimateScrollingSpriteWorld(SpriteWorldPtr spriteWorldP);
extern void SWFastAnimateScrollingSpriteWorld(SpriteWorldPtr spriteWorldP);
extern void SWUnwrapWorkAreaToBackground(SpriteWorldPtr spriteWorldP);
extern void SWDrawWrappedSprite(SpritePtr srcSpriteP, FramePtr dstFrameP, Rect *srcRect,
                                Rect *dstRect);
extern void SWEraseWrappedSprite(SpriteWorldPtr spriteWorldP, Rect *dstRect);
extern void SWWrapWorkAreaToFrame(SpriteWorldPtr spriteWorldP, FramePtr dstFrameP, Rect *dstRectP);
extern void SWWrapRectToScreen(SpriteWorldPtr spriteWorldP, Rect *srcRectP);
extern void SWCheckWrappedIdleSpriteOverlap(SpriteWorldPtr spriteWorldP, SpritePtr idleSpriteP,
                                            SpritePtr headActiveSpriteP);
extern void SWCheckWrappedIdleSpritesWithTiles(SpriteWorldPtr spriteWorldP,
                                               SpritePtr headIdleSpriteP);
extern void SWCheckWrappedIdleSpritesWithRects(SpriteWorldPtr spriteWorldP,
                                               SpritePtr headIdleSpriteP);
extern void SWSetScrollingWorldMoveBounds(SpriteWorldPtr spriteWorldP, Rect *scrollRectMoveBounds);
extern void SWSetScrollingWorldMoveProc(SpriteWorldPtr spriteWorldP,
                                        WorldMoveProcPtr worldMoveProcP, SpritePtr followSpriteP);
extern void SWSetDoubleRectDrawProc(SpriteWorldPtr spriteWorldP,
                                    DoubleDrawProcPtr drawProc);
extern void SWSetSpriteWorldScrollDelta(SpriteWorldPtr spriteWorldP, short horizDelta,
                                        short vertDelta);
extern void SWMoveVisScrollRect(SpriteWorldPtr spriteWorldP, short horizPos, short vertPos);
extern void SWOffsetVisScrollRect(SpriteWorldPtr spriteWorldP, short horizOffset,
                                  short vertOffset);
extern void SWResizeVisScrollRect(SpriteWorldPtr spriteWorldP, short width, short height);
extern void SWCalculateOffscreenScrollRect(SpriteWorldPtr spriteWorldP);

#define SW_RECT_WIDTH(theRect)  (theRect.right - theRect.left)
#define SW_RECT_HEIGHT(theRect) (theRect.bottom - theRect.top)
extern SpriteWorldPtr gSWCleanUpSpriteWorldP;
extern CleanUpCallBackPtr gSWCleanUpCallBackP;
extern Boolean gSWmmuMode;
extern void SWDisposeSpriteWorld(SpriteWorldPtr *spriteWorldPP);
extern void SWSwapSpriteLayer(SpriteWorldPtr spriteWorldP, SpriteLayerPtr srcSpriteLayerP,
        SpriteLayerPtr dstSpriteLayerP);
extern SpriteLayerPtr SWGetNextSpriteLayer(SpriteWorldPtr spriteWorldP,
        SpriteLayerPtr curSpriteLayerP);
extern void SWUnlockSpriteWorld(SpriteWorldPtr spriteWorldP);
extern OSErr SWSetSpriteWorldOffscreenDrawProc(SpriteWorldPtr spriteWorldP, DrawProcPtr drawProc);
extern void SWStdWorldClearDrawProc(FramePtr srcFrameP, FramePtr dstFrameP, Rect *srcRect,
        Rect *dstRect);
extern void SWInterlacedCopyBitsDrawProc(FramePtr srcFrameP, FramePtr dstFrameP, Rect *srcRect,
        Rect *dstRect);
extern void SWCopyBackgroundToWorkArea(SpriteWorldPtr spriteWorldP);
extern OSErr SWChangeWorldRect(SpriteWorldPtr spriteWorldP, Rect *newWorldRectP,
        Boolean changeOffscreenAreas);
extern void SWRestoreWorldRect(SpriteWorldPtr spriteWorldP);
extern void SWUpdateWindow(SpriteWorldPtr spriteWorldP);
extern void SWSetCleanUpSpriteWorld(SpriteWorldPtr spriteWorldP);
extern void SWSetCleanUpFunction(CleanUpCallBackPtr callBackP);
extern unsigned long SWGetSpriteWorldVersion(void);
extern void SWProcessNonScrollingLayers(SpriteWorldPtr spriteWorldP);
extern void SWProcessSpriteLayer(SpriteWorldPtr spriteWorldP, SpriteLayerPtr curSpriteLayerP);
extern void SWCheckIdleSpritesWithTiles(SpriteWorldPtr spriteWorldP, SpritePtr headIdleSpriteP);
extern void SWCheckIdleSpritesWithRects(SpriteWorldPtr spriteWorldP, SpritePtr headIdleSpriteP);
extern OSErr SWFlagScrollingRectAsChanged(SpriteWorldPtr spriteWorldP, Rect *theChangedRect);

/* tiling */
#define kNumTileLayers          10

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

typedef void (*TileChangeProcPtr)(SpriteWorldPtr spriteWorldP);

extern OSErr SWInitTiling(SpriteWorldPtr spriteWorldP, short tileHeight, short tileWidth,
                          short maxNumTiles);
extern void SWExitTiling(SpriteWorldPtr spriteWorldP);
extern OSErr SWInitTilingCache(SpriteWorldPtr spriteWorldP);
extern OSErr SWCreateTileMap(TileMapStructPtr *tileMapStructPP, short numTileMapRows,
                             short numTileMapCols);
extern void SWDisposeTileMap(TileMapStructPtr *tileMapStructPP);
extern void SWLockTileMap(TileMapStructPtr tileMapStructP);
extern void SWUnlockTileMap(TileMapStructPtr tileMapStructP);
extern void SWInstallTileMap(SpriteWorldPtr spriteWorldP, TileMapStructPtr tileMapStructP,
                             short tileLayer);
extern OSErr SWLoadTileMap(ResType resType, TileMapStructPtr *tileMapStructPP, short resourceID);
extern OSErr SWSaveTileMap(ResType resType, TileMapStructPtr tileMapStructP, short destResID);
extern OSErr SWResizeTileMap(TileMapStructPtr oldTileMapStructP, short numNewTileMapRows,
                             short numNewTileMapCols);
extern OSErr SWLoadTileFromCicnResource(SpriteWorldPtr spriteWorldP, short tileID, short cicnID,
                                        MaskType maskType, Boolean maskIsPartialMask);
extern OSErr SWLoadTilesFromPictResource(SpriteWorldPtr spriteWorldP, short startTileID,
        short endTileID, short pictResID, short maskResID, MaskType maskType,
        Boolean maskIsPartialMask, short horizBorderWidth, short vertBorderHeight);
extern void SWDisposeTile(SpriteWorldPtr spriteWorldP, short tileID);
extern void SWLockTiles(SpriteWorldPtr spriteWorldP);
extern void SWUnlockTiles(SpriteWorldPtr spriteWorldP);
extern OSErr SWCreateExtraBackFrame(SpriteWorldPtr spriteWorldP, Rect *frameRect);
extern void SWDisposeExtraBackFrame(SpriteWorldPtr spriteWorldP);
extern OSErr SWSetPortToExtraBackFrame(SpriteWorldPtr spriteWorldP);
extern void SWSetTilingOn(SpriteWorldPtr spriteWorldP, Boolean tilingIsOn);
extern OSErr SWChangeTileSize(SpriteWorldPtr spriteWorldP, short tileHeight, short tileWidth);
extern void SWSetSpriteLayerUnderTileLayer(SpriteLayerPtr spriteLayerP, short tileLayer);
extern OSErr SWSetTileMaskDrawProc(SpriteWorldPtr spriteWorldP, DrawProcPtr drawProc);
extern OSErr SWSetPartialMaskDrawProc(SpriteWorldPtr spriteWorldP, DrawProcPtr drawProc);
extern void SWSetTileChangeProc(SpriteWorldPtr spriteWorldP, TileChangeProcPtr tileChangeProc);
extern void SWSetTileMaskSolidMode(SpriteWorldPtr spriteWorldP, short tileID, Boolean isSolid);
extern OSErr SWDrawTilesInBackground(SpriteWorldPtr spriteWorldP);
extern void SWDrawTile(SpriteWorldPtr spriteWorldP, short dstTileLayer, short tileRow,
                       short tileCol, short tileID);
extern void SWDrawTilesInRect(SpriteWorldPtr spriteWorldP, Rect *updateRectP, Boolean optimizingOn);
extern void SWDrawTileLayersInRect(SpriteWorldPtr spriteWorldP, Rect *updateRectP,
                                   Boolean optimizingOn);
extern void SWDrawTilesAboveSprite(SpriteWorldPtr spriteWorldP, Rect *updateRectP,
                                   short startLayer);
extern void SWResetTilingCache(SpriteWorldPtr spriteWorldP);
extern void SWAddChangedRect(SpriteWorldPtr spriteWorldP, Rect *changedRectP);
extern void SWChangeTileImage(SpriteWorldPtr spriteWorldP, short tileID, short newImage);
extern void SWUpdateTileOnScreen(SpriteWorldPtr spriteWorldP, short tileID);
extern void SWResetCurrentTileImages(SpriteWorldPtr spriteWorldP);
extern short SWReturnTileUnderPixel(SpriteWorldPtr spriteWorldP, short tileLayer,
                                    short pixelCol, short pixelRow);
extern Boolean SWCheckSpriteWithTiles(SpriteWorldPtr spriteWorldP, SpritePtr srcSpriteP,
        SWTileSearchType searchType, Rect *insetRectP, short startTileLayer, short endTileLayer,
        short firstTileID, short lastTileID, Boolean fixPosition);
extern void SWWrapRectToWorkArea(SpriteWorldPtr spriteWorldP, Rect *destRectP);
extern void SWWrapRectFromExtraBackFrame(SpriteWorldPtr spriteWorldP, Rect *dstRectP);

extern void KeepMenuBarHidden(GrafPtr port);
extern void HideControlStrip(void);
extern void BlitPixieDitherInit(void);
extern void BlitPixieRLESwap(unsigned char *tokens, RLEPixelData *header);

extern void Randomize(void);
extern short GetRandom(short min, short max);

#endif
