/* Mac OS Toolbox types and shims for the Windows port */
#include "gametypes.h"
#if !TARGET_OS_MAC
#include "win32.h"
#endif
#include "burgertypes.h"
#if !TARGET_OS_MAC
#include <ctype.h>
#endif

#ifndef MACPORT_H
#define MACPORT_H

#ifdef __cplusplus
extern "C" {
#endif

/* the Toolbox's types as the port has them */
#if !TARGET_OS_MAC
typedef char *Ptr;
typedef unsigned char *StringPtr;
typedef uint32_t OSType;
typedef void *GDHandle; /* the port has no device records */

/* QuickDraw basics */
typedef struct Point {
    short v;
    short h;
} Point;

#pragma options align=packed
typedef struct EventRecord {
    unsigned short what;
    int32_t message;
    int32_t when;
    Point where;
    unsigned short modifiers;
} EventRecord;

typedef struct FSSpec {
    short vRefNum;
    int32_t parID;
    Str255 name;
} FSSpec;
#pragma options align=reset

typedef struct CGrafPort *CWindowPtr;
#endif

typedef struct ControlRecord {
    int32_t kind;
    int32_t itemNo;
    int32_t value;
    int32_t minValue;
    int32_t maxValue;
    Rect box;
    void *data;
    DialogPtr owner;
    Boolean enabled;
} ControlRecord;

typedef struct ControlRecord *ControlPtr;
#if !TARGET_OS_MAC
/* the Toolbox names the port's records answer to */
typedef ControlPtr ControlRef;
typedef Image_t *CIconHandle;
typedef Image_t *PixPatHandle;
typedef struct MovieType **Movie;

typedef struct ComponentDescription {
    int32_t componentType;
    int32_t componentSubType;
    int32_t componentManufacturer;
    uint32_t componentFlags;
    uint32_t componentFlagsMask;
} ComponentDescription;

typedef struct PixMap {
    Rect bounds;
    int32_t pixelSize; /* image.DataType rounded up to a multiple of 8 */
    Image_t image;
    struct HDC__ *hdc;
    struct HBITMAP__ *bitmap;
} PixMap, *PixMapPtr;

/* CopyBits takes the same record */
typedef PixMapPtr BitMapPtr;

typedef struct CGrafPort {
    Boolean offscreen;
    PixMap pix;
    RGBColor foreColor;
    RGBColor backColor;
    Point pnLoc;
    Point pnSize;
    short txFont;
    short txFace;
    short txSize;
} CGrafPort, *CGrafPtr;

/* one port record serves every port, so these are Carbon's: a GrafPtr is a CGrafPtr */
typedef CGrafPtr GrafPtr;
typedef CGrafPtr GWorldPtr;
/* its pixmap stays in place: the handle is the pointer */
typedef PixMapPtr PixMapHandle;
typedef struct ColorTable **CTabHandle;
typedef struct MenuInfo **MenuHandle;
typedef struct MacRegion **RgnHandle;
typedef long Size;
typedef short OSErr;
typedef CWindowPtr WindowRef;
#endif

typedef struct GWorldContainer {
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    Rect bounds;
    CGrafPtr world;
#else
    CGrafPtr world;
    Rect bounds;
#endif
#if TARGET_OS_MAC
    PixMapPtr pixMap;
#endif
} GWorldContainer;

/* the port's lists, text and dialogs */
#if !TARGET_OS_MAC
typedef struct TERec {
    char                  *text;
    int32_t               textLength;
    short                 txFont;
    short                 txSize;
    Rect                  destRect;
    Rect                  viewRect;
    int32_t               height;
    CGrafPtr              inPort;
} TERec, **TEHandle;
#endif

#if TARGET_OS_MAC
#define TESetLineMetrics(te, info) (GetFontInfo(&(info)), (*(te))->fontAscent = (info).ascent, \
    (*(te))->lineHeight = (info).ascent + (info).descent + (info).leading)
#define TEMeasureText(te, width) TETextHeight(te)
#define TETextHeight(te)         TEGetHeight((*(te))->nLines, 1, (te))
#define TEWrappedHeight(te)      (((*(te))->nLines + 2) * (*(te))->lineHeight)
#else
#define TESetLineMetrics(te, info) ((void)0)
#define TEMeasureText(te, width) MeasureWrappedText((*(te))->text, (*(te))->textLength, (width))
#define TETextHeight(te)         ((*(te))->height)
#define TEWrappedHeight(te)      ((*(te))->height)
#endif
struct ScrollRec;
typedef void (*ListDrawProcPtr)(short lMessage, unsigned char lSelect, Rect *lRect,
                                Point *lCell, short lDataOffset, short lDataLen,
                                struct ScrollRec **lHandle);
#if TARGET_OS_MAC
typedef struct ListRec ScrollRec;
#else
typedef struct ScrollRec {
    CGrafPtr port;
    Rect rView;
    Rect dataBounds;
    Point indent;
    Point cellSize;
    ListDrawProcPtr drawProc;
    Boolean hasScrollBar;
    int32_t scroll;
    char **cells;
    short *cellArray;
    short maxIndex;
    Point lastClick;
    int32_t clikTime;
    char unk3c[4]; /* stand-in: only the size and the place are known */
    Boolean drawIt;
} ScrollRec;
#endif

#if !TARGET_OS_MAC
#if NOVA_VER <= 10006
typedef int32_t DialogItemType;
#else
typedef short DialogItemType;
#endif
#endif

typedef struct DialogRecord {
    GWorldContainer gwc;
    Rect bounds;
    Rect portRect;
    int32_t itemCount;
    int32_t editItem;
    int32_t defaultItem;
    int32_t cancelItem;
    ControlRecord *items;
    void *updateProc;
    void *eventProc;
    int32_t needsUpdate;
    int32_t visible;
} DialogRecord;

/* SpriteWorld's records */
typedef struct RLEPixelData {
    unsigned short width;
    unsigned short height;
    unsigned short depth;
    unsigned short palette;
    unsigned short frames;
    unsigned short reserved[3];
} RLEPixelData, *RLEPixelDataPtr, **RLEPixelDataHdl;

#if TARGET_OS_MAC && !TARGET_API_MAC_CARBON /* SpriteWorld's records: 68k alignment on 1.0.10 Classic */
#pragma options align=mac68k
#endif

typedef struct SWFrameRec {
    CGrafPtr framePort;
#if TARGET_OS_MAC || NOVA_VER > 10006
    GDHandle frameDevice;
#endif
    PixMapHandle framePixHndl;
#if TARGET_OS_MAC || NOVA_VER > 10006
    PixMapPtr framePix;
#endif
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
#if TARGET_OS_MAC || NOVA_VER > 10006
    RgnHandle maskRgn;
#endif
    CGrafPtr maskPort;
#if TARGET_OS_MAC || NOVA_VER > 10006
    GDHandle maskDevice;
#endif
    PixMapHandle maskPixHndl;
#if TARGET_OS_MAC || NOVA_VER > 10006
    PixMapPtr maskPix;
#endif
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
#if SW_68K
    Handle pixCodeH;
    Ptr frameBlitterP; /* a compiled sprite's code, only while the frame is locked */
#endif
    int32_t userData;
} SWFrameRec;

typedef SWFrameRec *FramePtr;

typedef SW_FUNC void (*DrawProcPtr)(SWFrameRec *srcFrameP, SWFrameRec *dstFrameP,
                            Rect *srcRect, Rect *dstRect);
struct SpriteWorldRec;
typedef SW_FUNC void (*CallBackPtr)(struct SpriteWorldRec *spriteWorldP);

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
    SW_FUNC void (*doubleRectDrawProc)(SWFrameRec *, SWFrameRec *, Rect *, Rect *, Rect *, Rect *);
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
    SW_FUNC void (*worldMoveProc)(struct SpriteWorldRec *, struct SpriteRec *);
    struct SpriteRec *followSpriteP;
#if TARGET_OS_MAC || NOVA_VER > 10006
    struct TileMapStruct **tileLayerArray;
#endif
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
#if TARGET_OS_MAC || NOVA_VER > 10006
    CallBackPtr tileChangeProc;
    SW_FUNC void (*tileRectDrawProc)(struct SpriteWorldRec *, Rect *, Boolean);
#endif
    DrawProcPtr tileMaskDrawProc;
    DrawProcPtr partialMaskDrawProc;
#if TARGET_OS_MAC || NOVA_VER > 10006
    GDHandle mainSWGDH;
#endif
    short pixelDepth;
    short fpsTimeInterval;
    uint32_t runningTimeCount;
#if TARGET_OS_MAC
    UnsignedWide lastMicroseconds;
#elif NOVA_VER <= 10006
    uint32_t lastMicroseconds;
#else
    unsigned long long lastMicroseconds;
#endif
    uint32_t timeOfLastFrame;
    Boolean frameHasOccurred;
    Boolean thereAreNonScrollingLayers;
    Boolean pad1;
    RGBColor backgroundColor;
    int32_t backgroundValue;
    Boolean fastBlit;
#if TARGET_OS_MAC
    RgnHandle windowRgn;
#endif
    int32_t userData;
} SpriteWorldRec, *SpriteWorldPtr;

extern SW_FUNC void SWSetPortToWindow(SpriteWorldPtr spriteWorld);

typedef struct SpriteLayerRec {
    struct SpriteLayerRec *nextSpriteLayerP;
    struct SpriteLayerRec *prevSpriteLayerP;
    struct SpriteRec *headSpriteP;
    struct SpriteRec *tailSpriteP;
    SW_FUNC void (*layerCallBack)(struct SpriteWorldRec *);
    int32_t userData;
    short tileLayer;
    Boolean isPaused;
    Boolean layerIsNonScrolling;
} SpriteLayerRec, *SpriteLayerPtr;

#define kRLEResourceHeaderSize  sizeof(RLEPixelData)

#if !TARGET_OS_MAC
#if NOVA_VER <= 10006
#define noErr                0
#define paramErr             (-50)
#define memFullErr           (-108)
#define notOpenErr           (-28)
#define eofErr               (-39)
#define resNotFound          (-192)
#else
enum { noErr = 0, paramErr = -50, memFullErr = -108 };
enum { eofErr = -39, resNotFound = -192 };
#endif
#define kNoVolume            0
#define kFullVolume          0x0100
#define srcCopy              0
#define addOver              34
#define adMax                37
#define kControlInactivePart 255
#define noNewDevice          2          /* QuickTime GWorldFlags */
#define k16BE555PixelFormat  0x00000010 /* QuickTime pixel formats */
#define k16LE555PixelFormat  0x4c353535 /* 'L555' */
#define newMovieActive       1
#define fsRdPerm             1
#endif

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

#if TARGET_API_MAC_CARBON
#define StripAddress(address) ((Ptr)(address)) /* the Toolbox alone has it */
#endif

#define BP_EQUAL_RECT(srcRect, dstRect) \
    (srcRect.top == dstRect.top && \
     srcRect.bottom == dstRect.bottom && \
     srcRect.left == dstRect.left && \
     srcRect.right == dstRect.right)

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

typedef SW_FUNC void (*FrameProcPtr)(SpritePtr srcSpriteP, SWFrameRec *curFrameP,
                             int32_t *frameIndex);
typedef SW_FUNC void (*MoveProcPtr)(SpritePtr srcSpriteP);
typedef SW_FUNC void (*CollideProcPtr)(SpritePtr srcSpriteP, SpritePtr dstSpriteP,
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

#if TARGET_OS_MAC && !TARGET_API_MAC_CARBON
#pragma options align=reset
#endif
#if TARGET_OS_MAC && !TARGET_API_MAC_CARBON /* as SpriteWorld's records */
#pragma options align=mac68k
#endif

typedef struct Particle {
    short lifeRemaining;
    int32_t horizLoc;
    int32_t vertLoc;
    int32_t oldHorizLoc;
    int32_t oldVertLoc;
    int32_t horizSpeed;
    int32_t vertSpeed;
#if NOVA_VER <= 10010
    int drawnHorizLoc;
    int drawnVertLoc;
    int shade;
#else
    int32_t drawnHorizLoc;
    int32_t drawnVertLoc;
    int32_t shade;
#endif
    uint32_t color;
} Particle, *ParticlePtr;

#if TARGET_OS_MAC && !TARGET_API_MAC_CARBON
#pragma options align=reset
#endif

/* SpriteWorld's calls, and the sprites */
#define kRLE8ResType 0x726c9138UL
#define kRLEDResType 0x726c9144UL
extern short FindPriorLoadedShipSprite(short spriteID, short count, short which);
#if TARGET_OS_MAC || NOVA_VER > 10006 /* inline in setup.c there */
extern void DisposeClonedSprite(SpritePtr *p);
#endif
extern SW_FUNC OSErr SWSetSpriteWorldScreenDrawProc(SpriteWorldPtr spriteWorldP,
                                            DrawProcPtr drawProc);
extern short GetFrameBiggestSize(SWFrameRec *frame);
extern SW_FUNC void SWSetPostEraseCallBack(SpriteWorldPtr spriteWorldP, CallBackPtr callBack);
extern SW_FUNC void SWSetPostDrawCallBack(SpriteWorldPtr spriteWorldP, CallBackPtr callBack);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
extern int GetSpriteXSize(const SpriteRec *spr);
extern int GetSpriteYSize(const SpriteRec *spr);
#else
extern short GetSpriteXSize(SpriteRec *spr);
extern short GetSpriteYSize(SpriteRec *spr);
#endif
extern SW_FUNC void SWSetCurrentFrameIndex(SpritePtr srcSpriteP, short frameIndex);
extern SW_FUNC void SWSetSpriteLocation(SpritePtr srcSpriteP, short horizLoc,
                                short vertLoc);
extern SW_FUNC void SWSetSpriteVisible(SpritePtr srcSpriteP, unsigned char isVisible);
extern SW_FUNC void SWSetPortToWorkArea(SpriteWorldPtr sw);
extern SW_FUNC void SWSetSpriteWorldMaxFPS(SpriteWorldPtr world, short fps);
#pragma cplusplus on
EXTERN_CPP_BEGIN
extern SWFrameRec *floatingEscortMenuFrame;
extern SWFrameRec *floatingMapFrame;
extern SpriteWorldPtr gSpriteWorld;
extern SpriteRec *masterShipSprite[768];
extern SpriteRec *masterShipGlowSprite[768];
extern SpriteRec *masterShipShieldSprite[768];
extern SpriteRec *masterShipLightSprite[768];
extern SpriteRec *masterShipWeaponSprite[768];
extern SpriteRec *masterShipAltSprite[768];
EXTERN_CPP_END
#pragma cplusplus reset

/* ports, GWorlds and their pixmaps */
extern CGrafPtr CurrentGrafPort;
#if !TARGET_OS_MAC
extern BitMapPtr GetPortBitMapForCopyBits(CGrafPtr port);
#endif
/* the engine's older spelling of a port's bits, (BitMap *)*GetPortPixMap; the port has one call */
#if TARGET_OS_MAC
#define GetPortPixMapBits(port) ((BitMapPtr)*GetPortPixMap(port))
#else
#define GetPortPixMapBits(port) GetPortBitMapForCopyBits(port)
#endif
/* a GWorldContainer's bits for CopyBits: the mac takes its GWorld's port, the win port the container */
#if TARGET_OS_MAC
#define GWorldContainerBits(gwc) GetPortBitMapForCopyBits((gwc)->world)
#else
#define GWorldContainerBits(gwc) GetGWCPixMap(gwc)
#endif
/* the same as a CopyBits source through the GWorld's pixmap (the status panels' spelling) */
#if TARGET_OS_MAC
#define GWorldContainerPixMap(gwc) ((BitMapPtr)*GetPortPixMap((gwc)->world))
#else
#define GWorldContainerPixMap(gwc) GWorldContainerBits(gwc)
#endif
/* drawing into a GWorldContainer: the mac sets its GWorld's port, the win port the container */
#if TARGET_OS_MAC
#define GWorldContainerSetPort(gwc) SetPort((GrafPtr)(gwc)->world)
#elif NOVA_VER <= 10006
extern void GWorldContainerSetPort(GWorldContainer *gwc);
#else
#define GWorldContainerSetPort(gwc) SetGWorldContainer(gwc)
#endif
#if !TARGET_OS_MAC
extern RgnHandle GetPortVisRgn(CGrafPtr port);
extern OSErr NewGWorld(GWorldPtr *out, int depth, const Rect *bounds,
                       GDHandle theGDH);
extern PixMapPtr GetWindowPixMap(CWindowPtr window);
#endif
#if TARGET_OS_MAC
/* EVCarbonHack's accessors, as sources/mac/port/evcarbonhack.c defines them */
extern RgnHandle GetPortVisRgn(CGrafPtr port);
extern PixMapHandle GetWindowPixMap(WindowRef window);
extern CGrafPtr GetCWindowGrafPort(WindowRef window);
extern Rect *GetWindowPortRect(WindowRef window);
extern Rect *GetCPortPortRect(CGrafPtr port);
extern Rect *GetCWindowPortRect(WindowRef window);
extern PixMapHandle GetCWindowPixMap(WindowRef window);
extern RgnHandle GetCWindowVisRgn(WindowRef window);
extern PixMapHandle GetGWCPixMap(GWorldContainer *gwc);
#else
extern CGrafPtr GetCWindowGrafPort(CWindowPtr window);
extern Rect *GetWindowPortRect(CWindowPtr window);
extern Rect *GetCWindowPortRect(CWindowPtr window);
extern PixMapPtr GetCWindowPixMap(CWindowPtr window);
extern PixMapPtr GetGWCPixMap(GWorldContainer *gwc);
#endif
#if !TARGET_OS_MAC
/* a depth in whole bytes: a pixel of 15 bits takes 16 */
#define PixelSizeOf(depth) (((depth) + 7) & ~7)
#endif
/* the first pixel of a rectangle in a picture */
#if !TARGET_OS_MAC && NOVA_VER <= 10006
#define PixelAddr(bits, rect, bytes) ((bits)->image.ImagePtr \
        + (rect)->top * (bits)->image.RowBytes + (rect)->left * (bytes))
#elif !TARGET_OS_MAC
#define PixelAddr(bits, rect, bytes) ((bits)->image.ImagePtr \
        + ((rect)->top - (bits)->bounds.top) * (bits)->image.RowBytes + ((rect)->left - (bits)->bounds.left) * (bytes))
#endif
/* a byte pointer stepped through a cast lvalue */
#define PtrAddBytes(p, n) ((char *)(p) += (n))
/* a 16-bit pixel pointer stepped by a byte count */
#if !TARGET_OS_MAC && NOVA_VER <= 10006
#define PixAddBytes(p, n) PtrAddBytes(p, n)
#else
#define PixAddBytes(p, n) ((p) = (unsigned short *)((char *)(p) + (n)))
#endif
#if !TARGET_OS_MAC
extern void GetPort(GrafPtr *port);
/* the port has one call for a window's port, and one that draws a picture */
#define GetWindowPort(window) GetCWindowGrafPort(window)
#define QDFlushPortBuffer(port, region) ScreenEndScene()
#if NOVA_VER <= 10006
#define GetGWorldDevice(port) 0
#else
extern GDHandle GetGWorldDevice(GWorldPtr port);
#endif
extern void DisposeGWorld(GWorldPtr port);
extern GDHandle GetGDevice(void);
extern Ptr GetPixBaseAddr(PixMapHandle pm);
extern short GetPixRowBytes(PixMapHandle pm);
extern short GetPixDepth(PixMapHandle pm);
extern Rect *GetPixBounds(PixMapHandle pm);
#endif
#pragma cplusplus on
EXTERN_CPP_BEGIN
extern GWorldContainer iconsPort;
#if !TARGET_OS_MAC
extern CGrafPort windowPort;
#endif
extern CWindowPtr gWind; /* a cast to WindowRef: the old Macs have two types of window */
extern GWorldContainer loadPort;
EXTERN_CPP_END
#pragma cplusplus reset

/* the screen */
extern void AcquireScreenDC(void);
extern void SetupMonitor(void);
extern void PaletteSetPtr(unsigned int start, unsigned int count, const unsigned char *pal);
extern void ReleaseScreenDC(void);
extern void ResetScreenRect(void);
extern void ScreenEndScene(void);
extern void BuildGammaRamp(float gamma);
extern void FadeGammaTo(uint32_t percent, uint32_t duration);
extern void UpdateAndPageFlip(void);
#pragma cplusplus on
EXTERN_CPP_BEGIN
extern Rect mainDeviceInitBounds;
extern Rect screenMinusDockRect;
extern int32_t paintBlackFlag;
extern unsigned char gammaLUT[32];
EXTERN_CPP_END
#pragma cplusplus reset

/* copying pixels */
#if !TARGET_OS_MAC
extern void CopyBits(BitMapPtr srcBits, BitMapPtr dstBits,
                     const Rect *srcRect, const Rect *dstRect,
                     int32_t mode, RgnHandle maskRgn);
extern void CopyMask(BitMapPtr srcBits, BitMapPtr maskBits, BitMapPtr dstBits,
                     const Rect *srcRect, const Rect *maskRect, const Rect *dstRect);
#endif
extern void CopyBitsNone(PixMapPtr src, PixMapPtr dst,
        Rect *srcRect, Rect *dstRect);
extern void CopyBitsCopy8(PixMapPtr src, PixMapPtr dst,
        Rect *srcRect, Rect *dstRect);
extern void CopyBitsOr8(PixMapPtr src, PixMapPtr dst,
        Rect *srcRect, Rect *dstRect);
extern void CopyBitsCopy16(PixMapPtr src, PixMapPtr dst,
        Rect *srcRect, Rect *dstRect);
extern void CopyBitsCopy24(PixMapPtr src, PixMapPtr dst,
        Rect *srcRect, Rect *dstRect);
extern void CopyBitsAddOver16(PixMapPtr src, PixMapPtr dst,
        Rect *srcRect, Rect *dstRect);
extern void CopyBitsAdMax16(PixMapPtr src, PixMapPtr dst,
        Rect *srcRect, Rect *dstRect);
extern void CopyBitsScale8(PixMapPtr src, PixMapPtr dst, Rect *srcRect, Rect *dstRect,
        int32_t xStep, int32_t yStep, int32_t xFrac, int32_t yFrac);
extern void CopyBitsScale16Average(PixMapPtr srcBits, PixMapPtr dstBits, Rect *srcRect,
        Rect *dstRect, int32_t xStep, int32_t yStep, int32_t xFrac,
        int32_t yFrac);
extern void CopyBitsScale24(PixMapPtr src, PixMapPtr dst, Rect *srcRect, Rect *dstRect,
        int32_t xStep, int32_t yStep, int32_t xFrac, int32_t yFrac);
extern void CopyMaskNone(PixMapPtr src, PixMapPtr mask, PixMapPtr dst,
        Rect *srcRect, Rect *maskRect, Rect *dstRect);
extern void CopyMask16(PixMapPtr srcBits, PixMapPtr maskBits, PixMapPtr dstBits,
        Rect *srcRect, Rect *maskRect, Rect *dstRect);
extern void CopyMaskScale16(PixMapPtr srcBits, PixMapPtr maskBits, PixMapPtr dstBits,
        Rect *srcRect, Rect *maskRect, Rect *dstRect,
        int32_t xStep, int32_t yStep, int32_t xFrac, int32_t yFrac);

/* points, rectangles and regions */
/* a Point in hand: the mac passes it whole, the win port's PtInRect takes h and v */
#if TARGET_OS_MAC
#define PtInRectPoint(pt, r) (PtInRect)(pt, r)
#else
#define PtInRectPoint(pt, r) PtInRect((pt).h, (pt).v, r)
#endif
#if !TARGET_OS_MAC
extern void InsetRect(Rect *r, int dh, int dv);
extern void OffsetRect(Rect *r, int dh, int dv);
#if NOVA_VER <= 10006
/* C has one PtInRect: that is USER32's, by its parenthesised name, and this one Apple's MacPtInRect */
#define PtInRect(h, v, r) MacPtInRect(h, v, r)
#endif
extern int PtInRect(int h, int v, const Rect *r);
extern void PtToAngle(const Rect *r, Point pt, short *angle);
extern Boolean RectInRgn(const Rect *r, RgnHandle rgn);
extern int SectRect(const Rect *a, const Rect *b, Rect *dst);
#endif
/* 1.0.6 copies a click's place half by half in most of its dialogs */
#if !TARGET_OS_MAC && NOVA_VER <= 10006
#define CopyPoint(to, from) (to.h = from.h, to.v = from.v)
#else
#define CopyPoint(to, from) (to = from)
#endif

/* drawing */
#if !TARGET_OS_MAC
extern void FrameRect(const Rect *r);
extern void EraseRect(const Rect *r);
#endif
void DrawBevel(Rect *r, const RGBColor *fill, const RGBColor *light, const RGBColor *dark);
extern void FillRectWithColor(const Rect *r, const RGBColor *color);
#if !TARGET_OS_MAC
extern void FrameOval(const Rect *r);
extern void InvertRect(const Rect *r);
extern void Line(short dh, short dv);
extern void LineTo(short h, short v);
extern void MoveTo(short h, short v);
extern void PaintOval(const Rect *r);
extern void PenSize(short width, short height);
extern void FillCRect(const Rect *dstRect, PixPatHandle pat);
extern void PaintRect(const Rect *r);
#endif

/* colours */
#define kBlue555          0x001f
#define kDepth16          16
#define kGreen555         0x03e0
#define kRed555           0x7c00
#define kWhite555         (kRed555 | kGreen555 | kBlue555)
#define SetRGB(color, r, g, b) \
    { \
        (color).red = r; \
        (color).green = g; \
        (color).blue = b; \
    }
#if !TARGET_OS_MAC
extern void BackColor(const RGBColor *color);
extern void RGBForeColor(const RGBColor *color);
extern void ForeColor(int32_t color);
extern int32_t Color2Index(const RGBColor *color);
extern RGBColor *blackColor;
extern RGBColor *whiteColor;
#endif
#pragma cplusplus on
EXTERN_CPP_BEGIN
extern RGBColor blackRGB;
extern RGBColor bkgndGreen;
extern RGBColor brightGreen;
extern RGBColor dimGreen;
extern RGBColor dimmerGreen;
extern RGBColor rgbWhite;
extern RGBColor playerPaint;
extern RGBColor rgbLightGrey;
extern RGBColor rgbMedGrey;
extern RGBColor rgbDarkGrey;
extern RGBColor rgbLessDarkGrey;
extern RGBColor rgbRealDarkGrey;
extern RGBColor rgbRealDarkBlue;
extern RGBColor rgbBlack;
EXTERN_CPP_END
#pragma cplusplus reset

/* text and fonts */
#if !TARGET_OS_MAC
extern void GetFNum(const unsigned char *name, short *familyID);
#endif
extern void DrawTextRun(const void *text, uint32_t byteCount, const Rect *box,
                        Boolean clipped, int height);
extern void DrawCString(const char *text);
/* names of ours: 1.0.6's port has C literals where the others have Pascal ones */
#if !TARGET_OS_MAC && NOVA_VER <= 10006
extern unsigned char *MakePStr(const char *str);
#define DrawLiteral(text) DrawCString(text)
#define DrawCText(text) DrawCString((char *)(text))
#define DrawStatusString(index) DrawIndStr(kGameStrList, index)
#define DrawLiteralCentered(text, left, right, v) DrawCStringCentered(text, left, right, v)
#define LiteralWidth(text) MeasureCString(text)
#define DisplayCommLiteral(text, count, font, size, color, italic, noBlit) \
    DisplayCommCString(text, count, font, size, color, italic, noBlit)
#define DisplayCommText DisplayCommCString /* a string of the game: C in 1.0.6's port, Pascal elsewhere */
#define PStrLiteral(text) MakePStr(text)
#define CopyLiteral(dst, text) CStr2PStr((char *)(dst), text)
#else
#define DrawLiteral(text) DrawString("\p" text)
/* text is a Pascal string afterwards */
#define DrawCText(text) (CtoPstr((char *)(text)), DrawString((const unsigned char *)(text)))
#define DrawStatusString(index) DrawIndString(kGameStrList, index)
#define DrawLiteralCentered(text, left, right, v) DrawCenteredText("\p" text, left, right, v)
#define LiteralWidth(text) StringWidth("\p" text)
#define DisplayCommLiteral(text, count, font, size, color, italic, noBlit) \
    DisplayComm((char *)"\p" text, count, font, size, color, italic, noBlit)
#define DisplayCommText DisplayComm
#define PStrLiteral(text) ("\p" text)
#define CopyLiteral(dst, text) pstrcpy(dst, "\p" text)
#endif
#if !TARGET_OS_MAC
extern void DrawString(const unsigned char *str);
extern void DrawText(const void *textBuf, int firstByte, int byteCount);
extern struct HFONT__ *GetFont(short familyID, short size, short style);
#endif
#if !TARGET_OS_MAC || NOVA_VER > 10010
extern void InitFonts(void);
#endif
extern short MeasureCString(const char *text);
#if !TARGET_OS_MAC
extern short StringWidth(const unsigned char *str);
#if NOVA_VER <= 10006 /* it lacks the justification, like its definition */
#define TETextBox(text, length, box, just) (TETextBox)(text, length, box)
#endif
extern void TETextBox(const void *text, int32_t length, const Rect *box, short just);
#endif
extern int MeasureWrappedText(const char *text, int byteCount, int width);
#if !TARGET_OS_MAC
extern void TextFace(short face);
#if NOVA_VER <= 10006
extern void DrawIndStr(short strListID, short index);
#endif
extern void TextFont(short font);
extern void TextSize(short size);
extern short TextWidth(const char *text, int byteCount);
extern TEHandle TENew(const Rect *destRect, const Rect *viewRect);
extern void TESetText(const void *text, int32_t length, TEHandle hTE);
extern void TECalText(TEHandle hTE);
extern void TEPinScroll(int dh, int dv, TEHandle hTE);
extern void TEUpdate(const Rect *rUpdate, TEHandle hTE);
extern void TEDispose(TEHandle hTE);
#endif
#pragma cplusplus on
EXTERN_CPP_BEGIN
#if !TARGET_OS_MAC /* there they are constants of Fonts.h */
#define kFontIDGeneva 3
#define kFontIDTimes  20
extern short systemFont;
#endif
EXTERN_CPP_END
#pragma cplusplus reset

/* strings and numbers */
#if !TARGET_OS_MAC
extern void GetIndString(unsigned char *str, int strListID, int index);
#endif
extern void GetIniIndString(char *out, int32_t listID, int32_t index);
#if NOVA_VER > 10010 || TARGET_API_MAC_CARBON || (!TARGET_OS_MAC && NOVA_VER <= 10006)
extern void PtoCstr(unsigned char *str);
extern void CtoPstr(char *str);
#else
extern char *PtoCstr(unsigned char *str);
extern unsigned char *CtoPstr(char *str);
#endif
extern void PStr2CStr(char *dst, const unsigned char *src);
#if !TARGET_OS_MAC
extern short Random(void);
#endif
extern void StrcatOrdinalNumber(short n, char *dst, Boolean capitalize);
#if !TARGET_OS_MAC
extern void NumToString(int32_t value, unsigned char *str);
#endif
extern int32_t ReplaceInHandle(char **h, int32_t offset, const char *find, int32_t findLen,
                         const char *repl, int32_t replLen);
#if !TARGET_OS_MAC
extern void ParamText(const unsigned char *p0, const unsigned char *p1,
                      const unsigned char *p2, const unsigned char *p3);
#endif
extern unsigned char SplitTwoLineString(const unsigned char *src, unsigned char *first,
                                        unsigned char *second);
#pragma cplusplus on
EXTERN_CPP_BEGIN
extern char paramString0[];
extern char paramString1[];
extern char paramString2[];
extern char paramString3[];
extern void *gMacRomanToCP1252;
EXTERN_CPP_END
#pragma cplusplus reset

/* pictures, icons and patterns */
extern void QDGetCIconBounds(CIconHandle icon, Rect *r);
extern PicHandle GetPictureNoGamma(int picID);
#if !TARGET_OS_MAC
extern void DisposeCIcon(CIconHandle icon);
#endif
#if TARGET_OS_MAC && NOVA_VER <= 10008 /* up to 1.0.8 the Mac calls DrawPicture itself; DrawPicHandle came with 1.0.9 */
#define DrawPicHandle(pic, dstRect) DrawPicture(pic, dstRect)
#elif TARGET_OS_MAC
extern short DrawPicHandle(PicHandle pic, Rect *dstRect);
#else
extern void DrawPicHandle(PicHandle pic, const Rect *dstRect);
#endif
#if !TARGET_OS_MAC
extern void DisposePixPat(PixPatHandle pat);
extern CIconHandle GetCIcon(short iconID);
extern PicHandle GetPicture(int picID);
extern PixPatHandle GetPixPat(short id);
#endif
extern void QDReleaseResource(PicHandle pic);
#if !TARGET_OS_MAC
#define DrawPicture(pic, dstRect) DrawPicHandle(pic, dstRect)
extern void QDGetPictureBounds(PicHandle pic, Rect *r);
extern void PlotCIcon(const Rect *dstRect, CIconHandle icon);
#endif

/* windows */
extern void ShowWindowNoFlash(WindowRef window);
#if !TARGET_OS_MAC
extern WindowRef FrontWindow(DialogPtr dlg);
extern RgnHandle GetCWindowVisRgn(CWindowPtr window);
extern void HideWindow(WindowRef window);
extern void DisposeWindow(WindowRef window);
#if NOVA_VER <= 10006 /* the main window only */
extern void SelectWindow(WindowRef window);
extern void BringToFront(WindowRef window);
#endif
extern int32_t __stdcall WinGameWndProc(struct HWND__ *hwnd, unsigned int msg, unsigned int wParam, int32_t lParam);
extern void ShutdownWinGame(void);
extern void CreateGameWindow(struct HINSTANCE__ *hInstance, int32_t nCmdShow);
#endif
extern CGrafPtr OpenGamePort(Rect *bounds, const unsigned char *title);
/* the body is empty, but every caller passes an argument */
extern void ShowMacWindow(void *arg);
#if !TARGET_OS_MAC
/* the port's events are in the dialog's own places already, and it paints at once */
#define BeginUpdate(window)
#define EndUpdate(window)
#define GlobalToLocal(where)
#endif
/* invalidate the whole game window: the port only raises its redraw flag */
#if TARGET_OS_MAC
#define InvalWindowPortRect(window) InvalWindowRect(window, GetCWindowPortRect(window))
#else
#define InvalWindowPortRect(window) (GetCWindowPortRect(window), gNeedUpdateFlag = 1)
#endif
extern Boolean gNeedUpdateFlag;

/* dialogs */
#if TARGET_OS_MAC
/* the mac draws a dialog straight to its window */
#define UpdateDialogWindow(all) ((void)0)
#else
extern void UpdateDialogWindow(int all);
#endif
#if !TARGET_OS_MAC
extern short Alert(short alertID, void *filterProc);
#define StopAlert(id, filter) Alert(id, filter)
#endif
extern void DisposeDialogNoFlash(DialogPtr dlg);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
extern void GetDialogPortRect(DialogPtr dlg, Rect *bounds);
#else
extern Rect *GetDialogPortRect(DialogPtr dlg);
#endif
/* 1.0.6.x fills in bounds; the later versions leave it alone and ask the dialog every time */
#if !TARGET_OS_MAC && NOVA_VER <= 10006
#define DialogPortRect(dlg, bounds) (GetDialogPortRect(dlg, bounds), bounds)
#define PaintDialogBackground(dlg, pic, bounds) \
    { \
        GetDialogPortRect(dlg, bounds); \
        PaintRect(bounds); \
        if (pic != NULL) \
            DrawPicHandle(pic, bounds); \
    }
#define CopyLoadPortToDialog(dlg, rgn, bounds) \
    { \
        Rect *portRect = bounds; \
        CopyBits(GWorldContainerBits(&loadPort), GetPortBitMapForCopyBits(GetDialogPort(dlg)), \
                 portRect, portRect, srcCopy, rgn); \
    }
#define GetDialogHalfSize(dlg, halfW, halfH, bounds) \
    { \
        GetDialogPortRect(dlg, bounds); \
        halfW = ((bounds)->right - (bounds)->left) / 2; \
        halfH = ((bounds)->bottom - (bounds)->top) / 2; \
    }
#define OffsetRectToDialog(r, dlg, bounds) \
    (GetDialogPortRect(dlg, bounds), \
     OffsetRect(r, (bounds)->left, (bounds)->top))
#define OffsetRectToDialogBottom(r, dlg, bounds) \
    (GetDialogPortRect(dlg, bounds), \
     OffsetRect(r, (bounds)->left, (bounds)->bottom - ((r)->bottom - (r)->top)))
#else
#define DialogPortRect(dlg, bounds) GetDialogPortRect(dlg)
#define PaintDialogBackground(dlg, pic, bounds) \
    { \
        PaintRect(GetDialogPortRect(dlg)); \
        if (pic != NULL) \
            DrawPicHandle(pic, GetDialogPortRect(dlg)); \
    }
#define CopyLoadPortToDialog(dlg, rgn, bounds) \
    CopyBits(GWorldContainerBits(&loadPort), GetPortBitMapForCopyBits(GetDialogPort(dlg)), \
             GetDialogPortRect(dlg), GetDialogPortRect(dlg), srcCopy, rgn)
#define GetDialogHalfSize(dlg, halfW, halfH, bounds) \
    { \
        halfW = (GetDialogPortRect(dlg)->right - GetDialogPortRect(dlg)->left) / 2; \
        halfH = (GetDialogPortRect(dlg)->bottom - GetDialogPortRect(dlg)->top) / 2; \
    }
#define OffsetRectToDialog(r, dlg, bounds) \
    OffsetRect(r, GetDialogPortRect(dlg)->left, GetDialogPortRect(dlg)->top)
#define OffsetRectToDialogBottom(r, dlg, bounds) \
    OffsetRect(r, GetDialogPortRect(dlg)->left, \
               GetDialogPortRect(dlg)->bottom - ((r)->bottom - (r)->top))
#endif
#if !TARGET_OS_MAC
extern DialogPtr GetNewDialog(short dlogID, void *updateProc,
                              void *eventProc);
#endif
extern void RedrawDialog(DialogPtr dlg);
extern void RedrawDialogs(int all);
#if !TARGET_OS_MAC
extern void SetDialogDefaultItem(DialogPtr dlg, int32_t value);
#endif
extern int gDisableUpdatesMode;
extern void SetDialogVisible(DialogPtr dlg, unsigned char value);
extern void SizeDialogWindow(DialogPtr dlg, short width, short height,
                         Boolean update);
extern void OffsetDialogWindow(DialogPtr dlg, short dh, short dv, Boolean redraw);
extern void InvalDialogRect(DialogPtr dlg, const Rect *box);
#if !TARGET_OS_MAC
extern void ModalDialog(void *filterProc, short *itemHitPtr);
extern void DisposeDialog(DialogPtr dlg);
extern CGrafPtr GetDialogPort(DialogPtr dlg);
#endif
/* the Mac draws the sprites' window anew when a dialog has covered it; on Windows it stays whole */
#if TARGET_OS_MAC
#define RefreshBehindDialog() RefreshSAT()
#else
#define RefreshBehindDialog()
#endif
#pragma cplusplus on
EXTERN_CPP_BEGIN
extern DialogPtr gClickDialog;
extern ControlRecord *gClickItem;
extern uint32_t gClickTime;
extern int32_t gNumOpenDialogs;
extern DialogPtr gTopDialog;
EXTERN_CPP_END
#pragma cplusplus reset

/* their items, controls and lists */
#if !TARGET_OS_MAC
extern void SelectDialogItemText(DialogPtr dlg, int32_t item, int32_t start, int32_t end);
#endif
#if !TARGET_OS_MAC && NOVA_VER <= 10006
extern void LoadMenuListItem(ControlRecord *rec, int32_t menuID, unsigned char *promptTitle);
#else
extern void LoadMenuListItem(ControlRecord *rec, int32_t menuID, unsigned char *promptTitle,
                         int32_t resType);
#endif
extern void LoadControlResource(ControlRecord *rec, uint32_t resID);
extern int32_t PopUpListSelect(DialogPtr dlg, ControlRecord *rec);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
extern void EditTextKey(ControlRecord *rec, int32_t key);
#else
extern void EditTextKey(ControlRecord *rec, int32_t key, int32_t mods);
#endif
#if !TARGET_OS_MAC
extern void LUpdate(ScrollRec **list);
#define ListUpdate(rgn, list) LUpdate(list)
#else
#define ListUpdate(rgn, list) LUpdate(rgn, list)
#endif
#if !TARGET_OS_MAC && NOVA_VER > 10006
extern void GetMenuItemText(ControlPtr ctl, int index, unsigned char *text);
#endif
extern void GetListCellRect(Rect *box, Point cell, ScrollRec **list);
#if !TARGET_OS_MAC
extern Boolean LClick(Point where, short modifiers, ScrollRec **list);
#if NOVA_VER <= 10006 /* our name: the port's inlined wrapper, it builds the Point from h and v */
static inline Boolean EV_LClick(short h, short v, short modifiers, ScrollRec **list)
{
    Point pt;

    pt.h = h;
    pt.v = v;
    return LClick(pt, modifiers, list);
}
#define LClick(pt, modifiers, list) EV_LClick((pt).h, (pt).v, modifiers, list)
#endif
#endif
extern int32_t gCaretPhase;
#if !TARGET_OS_MAC
#if NOVA_VER > 10006
extern void SetDialogItemText(Handle item, const unsigned char *text);
extern void GetDialogItemText(Handle item, unsigned char *text);
#endif
extern void DisableControl(ControlPtr ctl);
extern int32_t GetControlValue(ControlRef ctl);
extern void GetDialogItem(DialogPtr dlg, int32_t item, DialogItemType *type, Handle *handle,
                          Rect *box);
#endif
/* names of ours: 1.0.6's port passes 0 for what the caller can spare */
#if !TARGET_OS_MAC && NOVA_VER <= 10006
#define GetDialogItemRect(dlg, item, type, handle, box) GetDialogItem(dlg, item, 0, 0, box)
#define GetDialogItemHandle(dlg, item, type, handle, box) GetDialogItem(dlg, item, 0, handle, box)
#else
#define GetDialogItemRect GetDialogItem
#define GetDialogItemHandle GetDialogItem
#endif
void GetControlText(ControlPtr ctl, char *text);
extern void InvalDialogItem(DialogPtr dlg, int32_t item);
/* wrappers of ours; rect is scratch: the mac fetches the item's rectangle into it, the port leaves it alone */
#if TARGET_OS_MAC
#define InvalDialogItemTempRect(dlg, n, rect) (GetDialogItem(dlg, n, &itemType, &item, &rect), \
                                           InvalWindowRect(GetDialogWindow(dlg), &rect))
#else
#define InvalDialogItemTempRect(dlg, n, rect) InvalDialogItem(dlg, n)
#endif
/* the same, and rect filled on both platforms: by the port before the invalidation up to 1.0.6, after it since */
#if TARGET_OS_MAC
#define InvalDialogItemGetRect(dlg, n, rect) InvalDialogItemTempRect(dlg, n, rect)
#elif NOVA_VER <= 10006
#define InvalDialogItemGetRect(dlg, n, rect) (GetDialogItemRect(dlg, n, &itemType, &item, &rect), \
                                              InvalDialogItem(dlg, n))
#else
#define InvalDialogItemGetRect(dlg, n, rect) (InvalDialogItem(dlg, n), \
                                              GetDialogItemRect(dlg, n, &itemType, &item, &rect))
#endif
void SetControlText(ControlPtr ctl, const char *text);
#define kScrollBarWidth 15
#if !TARGET_OS_MAC
extern void SetControlValue(ControlRef ctl, int32_t value);
extern void SetDialogItem(DialogPtr dlg, int32_t item, DialogItemType type, Handle handle,
                          const Rect *box);
extern void SetControlTitle(ControlRef ctl, const unsigned char *text);
extern void LAutoScroll(ScrollRec **list);
extern void LScroll(short dCols, short dRows, ScrollRec **list);
extern void LSetSelect(int track, Point pt, ScrollRec **list);
extern void LSetDrawingMode(Boolean value, ScrollRec **list);
extern void LSetCell(const void *text, int32_t length, Point cell,
                     ScrollRec **list);
extern Boolean LGetSelect(Boolean unused, Point *pt, ScrollRec **list);
extern void LDispose(ScrollRec **list);
extern ScrollRec **LNew(const Rect *rView, const Rect *dataBounds,
                                Point cellSize, ListDrawProcPtr drawProc, CGrafPtr port,
                                unsigned char hasScrollBar);
#endif
#pragma cplusplus on
EXTERN_CPP_BEGIN
extern int32_t cursorBlinkTick;
EXTERN_CPP_END
#pragma cplusplus reset

/* events, the mouse and characters */
#define kEscapeChar       0x1b
#define kEnterChar        0x03
#define kReturnChar       0x0d
#define kTabChar          0x09
#if TARGET_OS_MAC /* the mac's filters take Enter with Return */
#define IsReturnChar(c)   ((c) == kReturnChar || (c) == kEnterChar)
#else
#define IsReturnChar(c)   ((c) == kReturnChar)
#endif
#if TARGET_OS_MAC
/* the Toolbox character codes; the port gives the win virtual keys codes of its own */
#define kDownArrowChar  0x1f
#define kEndChar        0x04
#define kHomeChar       0x01
#define kLeftArrowChar  0x1c
#define kPageDownChar   0x0c
#define kPageUpChar     0x0b
#define kRightArrowChar 0x1d
#define kUpArrowChar    0x1e
#else
#define kDownArrowChar  0x0a
#define kEndChar        0x93
#define kHomeChar       0x91
#define kLeftArrowChar  0x96
#define kPageDownChar   0x94
#define kPageUpChar     0x92
#define kRightArrowChar 0x15
#define kUpArrowChar    0x0b
#endif

/* the event codes, EventRecord.what */
enum {
    kNullEvent   = 0,
    kMouseDown   = 1,
    kMouseUp     = 2,
    kKeyDown     = 3,
    kKeyUp       = 4,
    kAutoKey     = 5,
    kUpdateEvt   = 6,
    kActivateEvt = 8
};

/* BUG: event kinds passed as masks: the Mac flushes no key events */
#define FlushInput() \
    (FlushEvents(kKeyDown, 0), \
     FlushEvents(kAutoKey, 0), \
     FlushEvents(kMouseDown, 0), \
     FlushEvents(kMouseUp, 0))
#define FlushAllInput() \
    (FlushEvents(kMouseDown, 0), \
     FlushEvents(kMouseUp, 0), \
     FlushEvents(kKeyDown, 0), \
     FlushEvents(kKeyUp, 0), \
     FlushEvents(kAutoKey, 0))
#if !TARGET_OS_MAC
#define shiftKey    0x0200
#define optionKey   0x0800
#define controlKey  0x1000
#define charCodeMask 0xff
#define keyDownMask 0x0008
#define diskMask    0x0080
#define everyEvent  0xffff
#endif
/* with bit 0, the null event, for which Apple has no mask */
#define kClickEvents        0x0007
#define kClickAndKeyEvents  0x000f
/* a key event's character: the Mac's filters hold it in a char, the port's in an int */
#if TARGET_OS_MAC
typedef char EventChar;
#else
typedef int EventChar;
#endif
#define EventCharOf(ev) ((EventChar)((ev)->message & charCodeMask))
#if !TARGET_OS_MAC
extern Boolean Button(void);
extern void FlushEvents(unsigned short whichMask, unsigned short stopMask);
extern void GetGlobalMouse(Point *pt);
extern void GetMouse(Point *pt);
extern Boolean StillDown(void);
#endif

/* the keyboard */
#if NOVA_VER > 10010
/* virtual key codes: 1.1.1's dialog filters read the key, mac 1.0.10's the character */
#define kAKeyCode          0x00
#define kLKeyCode          0x25
#define kReturnKeyCode     0x24
#define kTabKeyCode        0x30
#define kEscapeKeyCode     0x35
#define kEnterKeyCode      0x4c
#define kDownArrowKeyCode  0x7d
#define kUpArrowKeyCode    0x7e
#define kHKeyCode          0x04
#define kGKeyCode          0x05
#define kWKeyCode          0x0d
#define kEKeyCode          0x0e
#define kRKeyCode          0x0f
#define kNKeyCode          0x2d
#define kSKeyCode          0x01
#define kCKeyCode          0x08
#define kUKeyCode          0x20
#define kDKeyCode          0x02
#define kBKeyCode          0x0b
#define kTKeyCode          0x11
#define kOKeyCode          0x1f
#define kMKeyCode          0x2e
#define kFKeyCode          0x03
#define kSpaceKeyCode      0x31
#define kHomeKeyCode       0x73
#define kPageUpKeyCode     0x74
#define kEndKeyCode        0x77
#define kPageDownKeyCode   0x79
#define kBackslashKeyCode  0x2a
#define kMinusKeyCode      0x1b
#define kEqualKeyCode      0x18
#define kPadMinusKeyCode   0x4e
#define kPadPlusKeyCode    0x45
#define kLeftArrowKeyCode  0x7b
#define kRightArrowKeyCode 0x7c
#endif
#if TARGET_OS_MAC
#define CapsLockIsOn() QuickKeyCheck(SC_CAPSLOCK)
#else
#define CapsLockIsOn() (GetKeyState(VK_CAPITAL) & 1)
#endif
/* a mac virtual key code in the engine's numbering of the KeyMap: 1.0.10 tests it 16 bits at a time, 1.1.1 a byte at a time */
#if TARGET_OS_MAC && NOVA_VER <= 10010
#define MacKey(k) ((k) ^ 8)
#else
#define MacKey(k) (k)
#endif
#if TARGET_OS_MAC
/* BurgerLib's names for the keys, on the mac in the engine's numbering */
#define SC_A              MacKey(0x00)
#define SC_S              MacKey(0x01)
#define SC_D              MacKey(0x02)
#define SC_F              MacKey(0x03)
#define SC_H              MacKey(0x04)
#define SC_Z              MacKey(0x06)
#define SC_X              MacKey(0x07)
#define SC_C              MacKey(0x08)
#define SC_V              MacKey(0x09)
#define SC_B              MacKey(0x0b)
#define SC_Q              MacKey(0x0c)
#define SC_W              MacKey(0x0d)
#define SC_E              MacKey(0x0e)
#define SC_R              MacKey(0x0f)
#define SC_Y              MacKey(0x10)
#define SC_1              MacKey(0x12)
#define SC_2              MacKey(0x13)
#define SC_3              MacKey(0x14)
#define SC_4              MacKey(0x15)
#define SC_5              MacKey(0x17)
#define SC_EQUALS         MacKey(0x18)
#define SC_MINUS          MacKey(0x1b)
#define SC_U              MacKey(0x20)
#define SC_I              MacKey(0x22)
#define SC_P              MacKey(0x23)
#define SC_RETURN         MacKey(0x24)
#define SC_L              MacKey(0x25)
#define SC_J              MacKey(0x26)
#define SC_K              MacKey(0x28)
#define SC_BACKSLASH      MacKey(0x2a)
#define SC_M              MacKey(0x2e)
#define SC_TAB            MacKey(0x30)
#define SC_SPACE          MacKey(0x31)
#define SC_TILDE          MacKey(0x32)
#define SC_ESCAPE         MacKey(0x35)
#define SC_LEFTALT        MacKey(0x37)  /* the command key */
#define SC_LEFTSHIFT      MacKey(0x38)
#define SC_CAPSLOCK       MacKey(0x39)
#define SC_RIGHTOPTION    MacKey(0x3a)
#define SC_LEFTCONTROL    MacKey(0x3b)
#define SC_KEYPADASTERISK MacKey(0x43)
#define SC_KEYPADPLUS     MacKey(0x45)
#define SC_KEYPADENTER    MacKey(0x4c)
#define SC_KEYPADMINUS    MacKey(0x4e)
#define SC_F5             MacKey(0x60)
#define SC_F3             MacKey(0x63)
#define SC_F12            MacKey(0x6f)
#define SC_INSERT         MacKey(0x72)
#define SC_HOME           MacKey(0x73)
#define SC_PAGEUP         MacKey(0x74)
#define SC_DELETE         MacKey(0x75)
#define SC_F4             MacKey(0x76)
#define SC_END            MacKey(0x77)
#define SC_F2             MacKey(0x78)
#define SC_PAGEDOWN       MacKey(0x79)
#define SC_F1             MacKey(0x7a)
#define SC_LEFTARROW      MacKey(0x7b)
#define SC_RIGHTARROW     MacKey(0x7c)
#define SC_DOWNARROW      MacKey(0x7d)
#define SC_UPARROW        MacKey(0x7e)
#define SC_NONE           MacKey(0x7f)
#else
#define SC_ESCAPE         0x01
#define SC_1              0x02
#define SC_2              0x03
#define SC_3              0x04
#define SC_4              0x05
#define SC_5              0x06
#define SC_6              0x07
#define SC_7              0x08
#define SC_8              0x09
#define SC_9              0x0a
#define SC_0              0x0b
#define SC_MINUS          0x0c
#define SC_EQUALS         0x0d
#define SC_BACKSPACE      0x0e
#define SC_TAB            0x0f
#define SC_Q              0x10
#define SC_W              0x11
#define SC_E              0x12
#define SC_R              0x13
#define SC_T              0x14
#define SC_Y              0x15
#define SC_U              0x16
#define SC_I              0x17
#define SC_O              0x18
#define SC_P              0x19
#define SC_RIGHTBRACKET   0x1a
#define SC_LEFTBRACKET    0x1b
#define SC_RETURN         0x1c
#define SC_LEFTCONTROL    0x1d
#define SC_A              0x1e
#define SC_S              0x1f
#define SC_D              0x20
#define SC_F              0x21
#define SC_G              0x22
#define SC_H              0x23
#define SC_J              0x24
#define SC_K              0x25
#define SC_L              0x26
#define SC_SEMICOLON      0x27
#define SC_QUOTE          0x28
#define SC_TILDE          0x29
#define SC_LEFTSHIFT      0x2a
#define SC_BACKSLASH      0x2b
#define SC_Z              0x2c
#define SC_X              0x2d
#define SC_C              0x2e
#define SC_V              0x2f
#define SC_B              0x30
#define SC_N              0x31
#define SC_M              0x32
#define SC_COMMA          0x33
#define SC_PERIOD         0x34
#define SC_SLASH          0x35
#define SC_RIGHTSHIFT     0x36
#define SC_KEYPADASTERISK 0x37
#define SC_LEFTALT        0x38
#define SC_SPACE          0x39
#define SC_CAPSLOCK       0x3a
#define SC_F1             0x3b
#define SC_F2             0x3c
#define SC_F3             0x3d
#define SC_F4             0x3e
#define SC_F5             0x3f
#define SC_F6             0x40
#define SC_F7             0x41
#define SC_F8             0x42
#define SC_F9             0x43
#define SC_F10            0x44
#define SC_NUMLOCK        0x45
#define SC_SCROLLLOCK     0x46
#define SC_KEYPAD7        0x47
#define SC_KEYPAD8        0x48
#define SC_KEYPAD9        0x49
#define SC_KEYPADMINUS    0x4a
#define SC_KEYPAD4        0x4b
#define SC_KEYPAD5        0x4c
#define SC_KEYPAD6        0x4d
#define SC_KEYPADPLUS     0x4e
#define SC_KEYPAD1        0x4f
#define SC_KEYPAD2        0x50
#define SC_KEYPAD3        0x51
#define SC_KEYPAD0        0x52
#define SC_KEYPADPERIOD   0x53
#define SC_F11            0x57
#define SC_F12            0x58
#define SC_HOME           0x60
#define SC_UPARROW        0x61
#define SC_PAGEUP         0x62
#define SC_LEFTARROW      0x63
#define SC_RIGHTARROW     0x64
#define SC_END            0x65
#define SC_DOWNARROW      0x66
#define SC_PAGEDOWN       0x67
#define SC_INSERT         0x68
#define SC_DELETE         0x69
#define SC_KEYPADENTER    0x6a
#define SC_RIGHTCONTROL   0x6b
#define SC_KEYPADSLASH    0x6c
#define SC_PRINTSCREEN    0x6d
#define SC_PAUSE          0x6e
#define SC_RIGHTALT       0x6f
#define SC_RIGHTOPTION    0x70
#define SC_LEFTOPTION     0x71
#endif
/* the modifier keys: the Mac's KeyMap has one of each, a PC two */
#if TARGET_OS_MAC
#define ShiftKeyCheck()   KeyCheck(SC_LEFTSHIFT)
#define ShiftKeyQuick()   QuickKeyCheck(SC_LEFTSHIFT)
#define CtrlKeyQuick()    QuickKeyCheck(SC_LEFTCONTROL)
#define AltKeyCheck()     KeyCheck(SC_RIGHTOPTION)
#define AltKeyQuick()     QuickKeyCheck(SC_RIGHTOPTION)
#define CmdKeyQuick()     QuickKeyCheck(SC_LEFTALT)
#else
#define ShiftKeyCheck()   (KeyCheck(SC_LEFTSHIFT) || KeyCheck(SC_RIGHTSHIFT))
#define ShiftKeyQuick()   (QuickKeyCheck(SC_LEFTSHIFT) || QuickKeyCheck(SC_RIGHTSHIFT))
#define CtrlKeyCheck()    (KeyCheck(SC_LEFTCONTROL) || KeyCheck(SC_RIGHTCONTROL))
#define CtrlKeyQuick()    (QuickKeyCheck(SC_LEFTCONTROL) || QuickKeyCheck(SC_RIGHTCONTROL))
#define AltKeyCheck()     (KeyCheck(SC_LEFTALT) || KeyCheck(SC_RIGHTALT))
#define AltKeyQuick()     (QuickKeyCheck(SC_LEFTALT) || QuickKeyCheck(SC_RIGHTALT))
#define CmdKeyQuick()     AltKeyQuick()
#endif
extern int32_t __stdcall KeyboardHookProc(int code, unsigned int wParam, int32_t lParam);
#if NOVA_VER <= 10000
extern short KeyCheck(short scanCode);
#else
extern unsigned char KeyCheck(short scanCode);
#endif
extern int32_t GetKeyModifiers(void);
extern void KeyboardScanCodeToString(char *StringPtr, Word StringSize, uint32_t ScanCode);
extern unsigned int KeyboardIsPressed(unsigned int scanCode);
extern Word KeyboardGet2(void);
#pragma cplusplus on
EXTERN_CPP_BEGIN
extern int32_t gLastModifiers;
#if !TARGET_OS_MAC
extern struct HHOOK__ *gKeyboardHook;
extern int32_t gUseKeyboardHook;
#endif
EXTERN_CPP_END
#pragma cplusplus reset

/* time and dates */
#if !TARGET_OS_MAC && NOVA_VER <= 10006
#define TicksReached(since, ticks) (ReadTick() - (since) >= (ticks))
#define TicksPassed(since, ticks)  (ReadTick() - (since) > (ticks))
#else
#define TicksReached(since, ticks) (ReadTick() >= (since) + (ticks))
#define TicksPassed(since, ticks)  (ReadTick() > (since) + (ticks))
#endif
#if !TARGET_OS_MAC
extern void GetTime(DateTimeRec *dtr);
#endif
#if !TARGET_OS_MAC && NOVA_VER <= 10006
#define GetCurrentDate(date) TimeDateGetCurrentTime((struct TimeDate_t *)(date))
#else
#define GetCurrentDate(date) GetTime(date)
#endif
extern void IncrementDate(GameDate *date, Boolean unused);
extern void BusyIdle(void);
#if !TARGET_OS_MAC
extern void Delay(uint32_t numTicks, uint32_t *finalTicks);
#define TickCount() ReadTick()
#endif

/* memory, files and resources */
#if !TARGET_OS_MAC
extern void BlockMove(const void *src, void *dst, Size len);
#endif
#define kPictType         0x50494354   /* 'PICT' */
#if !TARGET_OS_MAC
#define kCicnType         0x6369636e   /* 'cicn' */
#define kPpatType         0x70706174   /* 'ppat' */
#endif
#define kSoundType        0x736e6420   /* 'snd ' */
#define kStringType       0x53545220   /* 'STR ' */
#define kStringListType   0x53545223UL /* 'STR#' */
extern void ClosePrefs(void);
extern void InitDataFiles(void);
#if TARGET_OS_MAC
#if NOVA_VER <= 10010
extern void MakeAlias(const FSSpec *target);
#else
extern void MakeAlias(const FSRef *target);
#endif
extern short EVOpenResourceFile(const FSRef *ref, SInt8 permission);
#else
extern void MakeAlias(char *name);
extern short EVOpenResourceFile(const char *path);
#endif
extern void SwapEndianByDescriptor(unsigned char *data, unsigned short *desc);
extern void OpenDataFiles(void);
extern void OpenPrefs(void);
#if !TARGET_OS_MAC
extern Ptr NewPtr(Size size);
extern void DisposePtr(Ptr ptr);
extern OSErr FSMakeFSSpec(short vRefNum, int32_t dirID, const unsigned char *fileName, FSSpec *spec);
extern OSErr MemError(void);
#endif
#pragma cplusplus on
EXTERN_CPP_BEGIN
extern int32_t gRezOpenPending;
extern PrefsFileRec gPrefs;
EXTERN_CPP_END
#pragma cplusplus reset

/* sounds, movies and components */
extern OSErr InitializeQTML(int32_t flags);
#if !TARGET_OS_MAC
extern void *FindNextComponent(void *prev, ComponentDescription *cd);
#endif
extern AT_FUNC SoundRef ST_LoadSndResource(short id);
#if !TARGET_OS_MAC
extern OSErr CloseMovieFile(short resRefNum);
#endif
#if !TARGET_OS_MAC
extern void SetMovieBox(Movie movie, const Rect *box);
extern void DisposeMovie(Movie movie);
extern void GetMovieBox(Movie movie, Rect *box);
extern int32_t GetMovieDuration(Movie movie);
extern void GoToBeginningOfMovie(Movie movie);
extern Boolean IsMovieDone(Movie movie);
extern OSErr LoadMovieIntoRam(Movie movie, int32_t time, int32_t duration, int32_t flags);
extern void MoviesTask(Movie movie, int32_t maxMs);
extern void Microseconds(UnsignedWide *now);
extern void StringToNum(const unsigned char *str, int32_t *value);
extern void *GetMovieTimeBase(Movie movie);
extern void SetMovieRate(Movie movie, int32_t rate);
extern void SetMoviePlayHints(Movie movie, int32_t flags, int32_t flagsMask);
extern void *GetMovieIndTrackType(Movie movie, int32_t index, OSType trackType, int32_t flags);
extern void SetMovieGWorld(Movie movie, QTGWorldPtr port, GDHandle gdh);
extern void StartMovie(Movie movie);
extern void StopMovie(Movie movie);
extern void SetPort(GrafPtr port);
extern void SetPortWindowPort(WindowRef window);
extern void SetRect(Rect *r, int left, int top, int right, int bottom);
#else
#undef SetPortWindowPort /* the Interfaces' own makes no call on Classic */
#define SetPortWindowPort(window) SetPort((GrafPtr)GetCWindowGrafPort(window))
#endif
extern AT_FUNC SoundRef ST_LoadSndResourceIndirect(void **handle, unsigned char flags);
#if !TARGET_OS_MAC
extern void SysBeep(int duration);
#endif
extern void TerminateQTML(void);
#if !TARGET_OS_MAC
extern OSErr OpenMovieFile(const FSSpec *fileSpec, short *resRefNum, signed char permission);
extern OSErr NewMovieFromFile(Movie *movie, short resRefNum, short *resId, StringPtr resName,
                              short newMovieFlags, Boolean *dataRefWasChanged);
#endif

/* the game's state */
#if !TARGET_OS_MAC
extern void ExitToShell(void);
#endif
extern void FatalStartupError(short index);
#if !TARGET_OS_MAC
extern void DebugStr(const unsigned char *message);
#endif
#pragma cplusplus on
EXTERN_CPP_BEGIN
extern Boolean gameLoaded;
extern Boolean gameInProgress;
extern Boolean inBackground;
extern Boolean creatingPilotFile;
extern Boolean onPlanet;
extern Boolean gRequestQuit;
EXTERN_CPP_END
#pragma cplusplus reset

/* the C library's, for units that leave its headers out */
#if defined(__MWERKS__) && !TARGET_OS_MAC && (!defined(__cplusplus) || !defined(_MSL_CSTDLIB))
#if __MWERKS__ >= 0x3000
__declspec(noreturn) extern void exit(int status);
#else
extern void exit(int status);   /* mwcc 2.4, AmbrosiaTools' compiler, has no noreturn */
#endif
#endif
#if defined(__MWERKS__) && !TARGET_OS_MAC && (!defined(__cplusplus) || !defined(_MSL_CSTRING))
extern char *strrchr(const char *s, int c);
extern char *strcpy(char *dst, const char *src);
extern char *strncpy(char *dst, const char *src, unsigned int n);
extern char *strcat(char *dst, const char *src);
extern int strcmp(const char *a, const char *b);
#endif
#if defined(__MWERKS__) && !TARGET_OS_MAC && (!defined(__cplusplus) || !defined(_MSL_CSTDIO))
extern int sprintf(char *dst, const char *fmt, ...);
#endif

/* last, for a macro here has the name of a function above */
#if TARGET_OS_MAC
/* the win port's Toolbox spellings over the SDK's prototypes */
static inline short EV_NewGWorld(CGrafPtr *out, int depth, const Rect *bounds, GDHandle theGDH)
{
    return NewGWorld(out, depth, bounds, 0, theGDH, 0);
}
#define NewGWorld(out, depth, bounds, gdh) EV_NewGWorld(out, depth, bounds, gdh)
#define FrontWindow(dlg) GetDialogWindow(dlg)
#define ShowMacWindow(window) ShowWindow(window)
#define InvalDialogRect(dlg, box) InvalWindowRect(GetDialogWindow(dlg), box)
#define SetDialogGWorld(dlg) SetPort((GrafPtr)GetDialogPort(dlg))
#define GetGlobalMouse(pt) GetMouse(pt)
extern FSRef pluginsFolder;
extern FSRef novaFilesFolder;
/* MoreFilesX (Apple sample code, linked into the mac build) */
union FinderInfo { FileInfo file; FolderInfo folder; };
typedef union FinderInfo FinderInfo;
union ExtendedFinderInfo { ExtendedFileInfo file; ExtendedFolderInfo folder; };
typedef union ExtendedFinderInfo ExtendedFinderInfo;
extern OSErr FSGetFinderInfo(const FSRef *ref, FinderInfo *info, ExtendedFinderInfo *extendedInfo,
                             Boolean *isDirectory);
extern OSErr FSSetFinderInfo(const FSRef *ref, const FinderInfo *info,
                             const ExtendedFinderInfo *extendedInfo);
extern OSErr FSChangeCreatorType(const FSRef *ref, OSType fileCreator, OSType fileType);
extern GDHandle mainScreenDevice;
extern CGrafPtr GetWindowGrafPort(WindowPtr window);
extern OSErr HFSNameGetUnicodeName(ConstStr31Param hfsName, TextEncoding textEncodingHint,
                                   HFSUniStr255 *unicodeName);
extern OSErr UnicodeNameGetHFSName(UniCharCount nameLength, const UniChar *name, TextEncoding textEncodingHint,
                                   Boolean isVolumeName, Str31 hfsName);
extern OSErr FSRefMakeFSSpec(const FSRef *ref, FSSpec *spec);
/* the port releases a picture through its image cache, the mac through the resource manager */
#define QDReleaseResource(pic) ReleaseResource((Handle)(pic))
#define ReplaceInHandle Munger
#define GetNewDialog(id, updateProc, eventProc) (GetNewDialog)(id, NULL, (WindowRef)-1L)
#define RedrawDialog(dlg) InvalWindowRect(GetDialogWindow(dlg), GetDialogPortRect(dlg))
#define GetListCellRect(box, cell, list) LRect(box, cell, list)
#define SetDialogVisible(dlg, value) \
    ((value) ? ShowWindow(GetDialogWindow(dlg)) : HideWindow(GetDialogWindow(dlg)))
#define SizeDialogWindow(dlg, width, height, update) \
    SizeWindow(GetDialogWindow(dlg), width, height, update)
extern RgnHandle GetWindowVisRgn(WindowRef window);
#else
/* the port's blackColor and whiteColor point to RGBColors, so ForeColor(c) is RGBForeColor;
   (ForeColor)(n) takes the QuickDraw numbers. 1.0.6 has the colours InitColors fills in */
#if NOVA_VER <= 10006
#define blackColor (&rgbBlack)
#define whiteColor (&rgbWhite)
#endif
#define ForeColor(c) RGBForeColor(c)
#define RGBBackColor(c) BackColor(c)
#define GetWindowVisRgn(window) GetCWindowVisRgn(window)
/* the port keeps no window order: SelectWindow and BringToFront keep only their argument */
#define SelectWindow(window) ((void)(window))
#define BringToFront(window) ((void)(window))
#if NOVA_VER <= 10006 /* its dialogs are plain records, painted at once */
#define FrontWindow(dlg) 0
#define ShowWindowNoFlash(window) ((void)0)
#define ShowMacWindow(window) ((void)0)
#undef GetWindowVisRgn
#define GetWindowVisRgn(window) 0
#define RectInRgn(r, rgn) 1
#define SetPortWindowPort(window) SetPort(GetCWindowGrafPort(window))
#endif
#endif


#ifdef __cplusplus
}
#endif

#endif
