/* the Toolbox of the Classic and the CarbonLib fragment, evened out for the engine */
#include <Endian.h>

#if !TARGET_API_MAC_CARBON

/* the engine's dialog and control records are the win port's, and these names are real here */
#define ControlRecord EVControlRecord
#define DialogRecord EVDialogRecord
#define ControlPtr EVControlPtr

#define GetWindowFromPort(port) ((WindowRef)(port))
#define QDFlushPortBuffer(port, region)

/* Carbon's accessors, which evcarbonhack.c has for Classic */
extern PixMapHandle GetPortPixMap(CGrafPtr port);
extern CGrafPtr GetDialogPort(DialogRef dialog);
extern const BitMap *GetPortBitMapForCopyBits(CGrafPtr port);

/* InterfaceLib has them; Carbon's are the engine's own */
#define PtoCstr p2cstr
#define CtoPstr c2pstr

/* InterfaceLib's older names */
#define DisableMenuItem DisableItem
#define EnableMenuItem EnableItem

/* the low-memory cursor-visible flag */
#define CrsrVis ((unsigned char *)0x8cc)

/* the gamma library linked into this fragment alone */
typedef struct VTColor {
    uint32_t red;
    uint32_t green;
    uint32_t blue;
} VTColor;
extern void DisposeGammaTools(void);
/* a screen: its number from 1, its record or its GDHandle */
#define kMainScreen ((void *)1)

extern AT_FUNC int32_t GammaFadeTo(void *id, uint32_t percent, uint32_t millis);
extern AT_FUNC int32_t GammaFadeToColor(void *id, const VTColor *color, uint32_t percent, uint32_t millis,
                                        unsigned char linear);

/* the Monitor Tool's display-mode request */
typedef struct VTRequest {
    uint32_t sizeRule;
    uint32_t width;
    uint32_t height;
    uint32_t depthRule;
    uint32_t depth;
    uint32_t colorRule;
    unsigned char color;
    uint32_t rateRule;
    uint32_t rate;
} VTRequest;

#define kVTAny     0    /* VTRequest rules: any value, */
#define kVTExact   1    /* this one, */
#define kVTAtMost  2    /* this one or less, */
#define kVTAtLeast 3    /* this one or more */

extern AT_FUNC int32_t MT_Open(void);
extern AT_FUNC int32_t MT_GetMode(void *id, VTRequest *info);
extern AT_FUNC int32_t MT_SetMode(void *id, VTRequest *req);

#else

#include <RezLib.h>
extern ScreenRef gScreenRef;
extern RLGammaTable gOrigGamma;
extern RLGammaTable gFadeGamma;
extern pascal void GetAvailableWindowPositioningBounds(GDHandle device, Rect *bounds);

#endif
