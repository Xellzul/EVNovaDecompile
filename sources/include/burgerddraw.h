/* the part of DirectDraw that BurgerLib's video driver calls; the other methods are plain pointers */

#ifndef BURGERDDRAW_H
#define BURGERDDRAW_H

#include "burgertypes.h"
#include "win32.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct DDPIXELFORMAT {
    ULong dwSize;
    ULong dwFlags;
    ULong dwFourCC;
    ULong dwRGBBitCount;
    ULong dwRBitMask;
    ULong dwGBitMask;
    ULong dwBBitMask;
    ULong dwRGBAlphaBitMask;
} DDPIXELFORMAT;

typedef struct DDCOLORKEY {
    ULong dwColorSpaceLowValue;
    ULong dwColorSpaceHighValue;
} DDCOLORKEY;

typedef struct DDSURFACEDESC {
    ULong dwSize;
    ULong dwFlags;
    ULong dwHeight;
    ULong dwWidth;
    int32_t lPitch;
    ULong dwBackBufferCount;
    ULong dwRefreshRate;
    ULong dwAlphaBitDepth;
    ULong dwReserved;
    void *lpSurface;
    DDCOLORKEY ddckCKDestOverlay;
    DDCOLORKEY ddckCKDestBlt;
    DDCOLORKEY ddckCKSrcOverlay;
    DDCOLORKEY ddckCKSrcBlt;
    DDPIXELFORMAT ddpfPixelFormat;
    ULong ddsCaps;
} DDSURFACEDESC;

typedef struct DDBLTFX {
    ULong dwSize;
    ULong dwDDFX;
    ULong dwROP;
    ULong dwDDROP;
    ULong dwRotationAngle;
    ULong dwZBufferOpCode;
    ULong dwZBufferLow;
    ULong dwZBufferHigh;
    ULong dwZBufferBaseDest;
    ULong dwZDestConstBitDepth;
    ULong dwZDestConst;
    ULong dwZSrcConstBitDepth;
    ULong dwZSrcConst;
    ULong dwAlphaEdgeBlendBitDepth;
    ULong dwAlphaEdgeBlend;
    ULong dwReserved;
    ULong dwAlphaDestConstBitDepth;
    ULong dwAlphaDestConst;
    ULong dwAlphaSrcConstBitDepth;
    ULong dwAlphaSrcConst;
    ULong dwFillColor;
    DDCOLORKEY ddckDestColorkey;
    DDCOLORKEY ddckSrcColorkey;
} DDBLTFX;

typedef struct GUID {
    ULong Data1;
    unsigned short Data2;
    unsigned short Data3;
    unsigned char Data4[8];
} GUID;

extern const GUID IID_IDirectDraw2;              /* 0x00571408 */
extern const GUID IID_IDirectDraw4;              /* 0x005713f8 */
extern const GUID IID_IDirectDrawGammaControl;   /* 0x005713e8 */

struct RECT;
struct IDirectDraw;
struct IDirectDraw2;
struct IDirectDraw4;
struct IDirectDrawSurface;
struct IDirectDrawClipper;
struct IDirectDrawPalette;
struct IDirectDrawGammaControl;

/* IDirectDraw (v1): SetDisplayMode has no refresh rate and no flags. */
typedef struct DDrawVtbl {
    int32_t (__stdcall *QueryInterface)(struct IDirectDraw *self, const GUID *iid,
                                     void *out);
    ULong (__stdcall *AddRef)(struct IDirectDraw *self);
    ULong (__stdcall *Release)(struct IDirectDraw *self);
    void *Compact;
    int32_t (__stdcall *CreateClipper)(struct IDirectDraw *self, ULong flags,
                                    struct IDirectDrawClipper **out,
                                    void *outer);
    int32_t (__stdcall *CreatePalette)(struct IDirectDraw *self, ULong caps, void *entries,
                                    struct IDirectDrawPalette **out,
                                    void *outer);
    int32_t (__stdcall *CreateSurface)(struct IDirectDraw *self, DDSURFACEDESC *desc,
                                    struct IDirectDrawSurface **out,
                                    void *outer);
    void *DuplicateSurface;
    void *EnumDisplayModes;
    void *EnumSurfaces;
    void *FlipToGDISurface;
    void *GetCaps;
    void *GetDisplayMode;
    void *GetFourCCCodes;
    void *GetGDISurface;
    void *GetMonitorFrequency;
    void *GetScanLine;
    void *GetVerticalBlankStatus;
    void *Initialize;
    void *RestoreDisplayMode;
    int32_t (__stdcall *SetCooperativeLevel)(struct IDirectDraw *self, HWND hWnd,
                                          ULong flags);
    int32_t (__stdcall *SetDisplayMode)(struct IDirectDraw *self, ULong w, ULong h,
                                     ULong bpp);
} DDrawVtbl;

typedef struct IDirectDraw {
    DDrawVtbl *vtbl;
} IDirectDraw;

/* IDirectDraw2: only released here. */
typedef struct DDraw2Vtbl {
    int32_t (__stdcall *QueryInterface)(struct IDirectDraw2 *self, const GUID *iid,
                                     void *out);
    ULong (__stdcall *AddRef)(struct IDirectDraw2 *self);
    ULong (__stdcall *Release)(struct IDirectDraw2 *self);
} DDraw2Vtbl;

typedef struct IDirectDraw2 {
    DDraw2Vtbl *vtbl;
} IDirectDraw2;

/* IDirectDraw4: the same slot takes a refresh rate and flags. */
typedef struct DDraw4Vtbl {
    int32_t (__stdcall *QueryInterface)(struct IDirectDraw4 *self, const GUID *iid,
                                     void *out);
    ULong (__stdcall *AddRef)(struct IDirectDraw4 *self);
    ULong (__stdcall *Release)(struct IDirectDraw4 *self);
    void *Compact;
    void *CreateClipper;
    void *CreatePalette;
    void *CreateSurface;
    void *DuplicateSurface;
    void *EnumDisplayModes;
    void *EnumSurfaces;
    void *FlipToGDISurface;
    void *GetCaps;
    void *GetDisplayMode;
    void *GetFourCCCodes;
    void *GetGDISurface;
    void *GetMonitorFrequency;
    void *GetScanLine;
    void *GetVerticalBlankStatus;
    void *Initialize;
    void *RestoreDisplayMode;
    void *SetCooperativeLevel;
    int32_t (__stdcall *SetDisplayMode)(struct IDirectDraw4 *self, ULong w, ULong h,
                                     ULong bpp, ULong refresh,
                                     ULong flags);
} DDraw4Vtbl;

typedef struct IDirectDraw4 {
    DDraw4Vtbl *vtbl;
} IDirectDraw4;

typedef struct DDrawSurfaceVtbl {
    int32_t (__stdcall *QueryInterface)(struct IDirectDrawSurface *self, const GUID *iid,
                                     void *out);
    ULong (__stdcall *AddRef)(struct IDirectDrawSurface *self);
    ULong (__stdcall *Release)(struct IDirectDrawSurface *self);
    void *AddAttachedSurface;
    void *AddOverlayDirtyRect;
    int32_t (__stdcall *Blt)(struct IDirectDrawSurface *self, struct RECT *destRect, struct IDirectDrawSurface *src,
                          struct RECT *srcRect, ULong flags, DDBLTFX *fx);
    void *BltBatch;
    void *BltFast;
    void *DeleteAttachedSurface;
    void *EnumAttachedSurfaces;
    void *EnumOverlayZOrders;
    int32_t (__stdcall *Flip)(struct IDirectDrawSurface *self, struct IDirectDrawSurface *target,
                           ULong flags);
    int32_t (__stdcall *GetAttachedSurface)(struct IDirectDrawSurface *self, ULong *caps,
                                         struct IDirectDrawSurface **out);
    int32_t (__stdcall *GetBltStatus)(struct IDirectDrawSurface *self, ULong flags);
    void *GetCaps;
    void *GetClipper;
    void *GetColorKey;
    int32_t (__stdcall *GetDC)(struct IDirectDrawSurface *self, HDC *hdc);
    void *GetFlipStatus;
    void *GetOverlayPosition;
    void *GetPalette;
    void *GetPixelFormat;
    void *GetSurfaceDesc;
    void *Initialize;
    void *IsLost;
    int32_t (__stdcall *Lock)(struct IDirectDrawSurface *self, struct RECT *rect, DDSURFACEDESC *desc,
                           ULong flags, HANDLE event);
    int32_t (__stdcall *ReleaseDC)(struct IDirectDrawSurface *self, HDC hdc);
    int32_t (__stdcall *Restore)(struct IDirectDrawSurface *self);
    int32_t (__stdcall *SetClipper)(struct IDirectDrawSurface *self,
                                 struct IDirectDrawClipper *clipper);
    void *SetColorKey;
    void *SetOverlayPosition;
    int32_t (__stdcall *SetPalette)(struct IDirectDrawSurface *self,
                                 struct IDirectDrawPalette *palette);
    int32_t (__stdcall *Unlock)(struct IDirectDrawSurface *self, void *ptr);
} DDrawSurfaceVtbl;

typedef struct IDirectDrawSurface {
    DDrawSurfaceVtbl *vtbl;
} IDirectDrawSurface;

typedef struct DDrawClipperVtbl {
    int32_t (__stdcall *QueryInterface)(struct IDirectDrawClipper *self, const GUID *iid,
                                     void *out);
    ULong (__stdcall *AddRef)(struct IDirectDrawClipper *self);
    ULong (__stdcall *Release)(struct IDirectDrawClipper *self);
    void *GetClipList;
    void *GetHWnd;
    void *Initialize;
    void *IsClipListChanged;
    void *SetClipList;
    int32_t (__stdcall *SetHWnd)(struct IDirectDrawClipper *self, ULong flags, HWND hWnd);
} DDrawClipperVtbl;

typedef struct IDirectDrawClipper {
    DDrawClipperVtbl *vtbl;
} IDirectDrawClipper;

typedef struct DDrawPaletteVtbl {
    int32_t (__stdcall *QueryInterface)(struct IDirectDrawPalette *self, const GUID *iid,
                                     void *out);
    ULong (__stdcall *AddRef)(struct IDirectDrawPalette *self);
    ULong (__stdcall *Release)(struct IDirectDrawPalette *self);
    void *GetCaps;
    void *GetEntries;
    void *Initialize;
    int32_t (__stdcall *SetEntries)(struct IDirectDrawPalette *self, ULong flags, ULong start,
                                 ULong count, void *entries);
} DDrawPaletteVtbl;

typedef struct IDirectDrawPalette {
    DDrawPaletteVtbl *vtbl;
} IDirectDrawPalette;

typedef struct DDGAMMARAMP {
    unsigned short red[256];
    unsigned short green[256];
    unsigned short blue[256];
} DDGAMMARAMP;

typedef struct DDrawGammaControlVtbl {
    int32_t (__stdcall *QueryInterface)(struct IDirectDrawGammaControl *self, const GUID *iid,
                                     void *out);
    ULong (__stdcall *AddRef)(struct IDirectDrawGammaControl *self);
    ULong (__stdcall *Release)(struct IDirectDrawGammaControl *self);
    int32_t (__stdcall *GetGammaRamp)(struct IDirectDrawGammaControl *self, ULong flags,
                                   DDGAMMARAMP *ramp);
    int32_t (__stdcall *SetGammaRamp)(struct IDirectDrawGammaControl *self, ULong flags,
                                   DDGAMMARAMP *ramp);
} DDrawGammaControlVtbl;

typedef struct IDirectDrawGammaControl {
    DDrawGammaControlVtbl *vtbl;
} IDirectDrawGammaControl;

/* the types ddraw.h gives the exports of DDRAW.DLL */
typedef int32_t (__stdcall *LPDIRECTDRAWCREATE)(GUID *guid, IDirectDraw **out, void *outer);
typedef int (__stdcall *LPDDENUMCALLBACKA)(GUID *guid, char *description, char *driverName, void *context);
typedef int (__stdcall *LPDDENUMCALLBACKEXA)(GUID *guid, char *description, char *driverName, void *context,
                                             void *monitor);
typedef int32_t (__stdcall *LPDIRECTDRAWENUMERATEA)(LPDDENUMCALLBACKA callback, void *context);
typedef int32_t (__stdcall *LPDIRECTDRAWENUMERATEEXA)(LPDDENUMCALLBACKEXA callback, void *context, ULong flags);

typedef struct D3DEXECUTEBUFFERDESC {
    ULong dwSize;
    ULong dwFlags;
    ULong dwCaps;
    ULong dwBufferSize;
    void *lpData;
} D3DEXECUTEBUFFERDESC;

struct IDirect3DExecuteBuffer;

typedef struct D3DExecuteBufferVtbl {
    void *QueryInterface;
    void *AddRef;
    void *Release;
    void *Initialize;
    int32_t (__stdcall *Lock)(struct IDirect3DExecuteBuffer *self, D3DEXECUTEBUFFERDESC *desc);
} D3DExecuteBufferVtbl;

typedef struct IDirect3DExecuteBuffer {
    D3DExecuteBufferVtbl *vtbl;
} IDirect3DExecuteBuffer;

#define DDENUMRET_CANCEL                0
#define DDENUMRET_OK                    1
#define DDSCL_FULLSCREEN                1
#define DDSCL_NORMAL                    8
#define DDSCL_EXCLUSIVE                 0x10
#define DDSCL_ALLOWMODEX                0x40
#define DDSD_CAPS                       1
#define DDSD_HEIGHT                     2
#define DDSD_WIDTH                      4
#define DDSD_BACKBUFFERCOUNT            0x20
#define DDSCAPS_BACKBUFFER              4
#define DDSCAPS_COMPLEX                 8
#define DDSCAPS_FLIP                    0x10
#define DDSCAPS_OFFSCREENPLAIN          0x40
#define DDSCAPS_PRIMARYSURFACE          0x200
#define DDSCAPS_3DDEVICE                0x2000
#define DDPCAPS_8BIT                    4
#define DDGBS_ISBLTDONE                 2
#define DDLOCK_WAIT                     1
#define DDFLIP_WAIT                     1
#define DDBLT_ASYNC                     0x200
#define DDBLT_COLORFILL                 0x400
#define DDENUM_ATTACHEDSECONDARYDEVICES 1
#define DDENUM_DETACHEDSECONDARYDEVICES 2
#define DDENUM_NONDISPLAYDEVICES        4

#define DDERR_SURFACELOST        0x887601c2UL
#define DDERR_WASSTILLDRAWING    0x8876021cUL
#define DDERR_IMPLICITLYCREATED  0x8876024cUL

extern IDirectDrawSurface *Win95FrontBuffer;
extern IDirectDrawPalette *Win95WindowPalettePtr;
extern IDirect3DExecuteBuffer *Direct3DExecBufPtr;
extern Word8 *Direct3DExecDataBuf;
extern Word8 *Direct3DExecInstBuf;
extern Word8 *Direct3DExecDataPtr;
extern Word8 *Direct3DExecInstPtr;
extern Word8 *Direct3DExecInstStartPtr;
extern Word32 Direct3DExecBuffSize;
extern Word VideoVertexMaxCount;
extern Word VideoVertexCount;

#ifdef __cplusplus
}
#endif

#endif
