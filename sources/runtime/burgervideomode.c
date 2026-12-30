// COMPILE: -opt level=4,intrinsics,noieeefp -inline auto -align 4 -Cpp_exceptions off -proc pentium4 -lang c++ -bool off -str pool
// COMPILE-WHY: BurgerLib's line
/* BurgerLib GrWin95Code: DirectDraw */

#include <string.h>

#include "burgerddraw.h"
#include "burgerchan.h"
#include "burgergl.h"
#include "burger.h"
#include "win32.h"
#include "drawtool.h"

#ifdef __cplusplus
extern "C" {
#endif


Word ScreenClipRight;                            /* 0x0086ffe4 */
Word ScreenClipBottom;                           /* 0x008701c0 */
Word ScreenClipLeft;                             /* 0x00870d8c */
Word ScreenClipTop;                              /* 0x0087091c */
Word8 *VideoPointer;                             /* 0x00870114 */
Word8 *Win95VideoPointer;                        /* 0x008706f4 */
int32_t Win95DestScreenX;                        /* 0x008701a4 */
int32_t Win95DestScreenY;                        /* 0x008701a8 */
int32_t VideoPageLocked;                         /* 0x008700c4 */
IDirectDrawSurface *Win95WorkBuffer;             /* 0x0086ffa8 */
void *Win95LockedMemory;                         /* 0x008705e0 */
void *Direct3DViewPortPtr;

static DDBLTFX BlitTable = { sizeof(DDBLTFX) };

static HINSTANCE DirectDrawInstance;             /* 0x00866540 */
static LPDIRECTDRAWCREATE DirectDrawCreatePtr;   /* 0x00866544 */
static LPDIRECTDRAWENUMERATEA DirectDrawEnumerateAPtr; /* 0x00866548 */
static LPDIRECTDRAWENUMERATEEXA DirectDrawEnumerateExAPtr; /* 0x0086654c */
#if NOVA_VER > 10006
static int32_t OldWindowXYValid;                 /* 0x00866550 */
#endif
static int32_t OldWindowX;                       /* 0x00866554 */
static int32_t OldWindowY;                       /* 0x00866558 */
static IDirectDrawGammaControl *lpDDGammaControl; /* 0x0086655c */
static DDGAMMARAMP DDGammaOld;                   /* 0x00866560 */
static DDGAMMARAMP DDGammaCurrent;               /* 0x00866b60 */
static unsigned char GammaDC;                    /* 0x00867160 */
static unsigned char GammaInit;                  /* 0x00867161, the ramp is saved */
static unsigned char GammaTry;                   /* 0x00867162, the ramp is wanted */
#if NOVA_VER > 10006
static unsigned char *Direct3DExecInstEndPtr;    /* 0x00867164 */
static HGLRC OpenGLContext;                      /* 0x00867168 */
static HDC OpenGLDeviceContext;                  /* 0x0086716c */
#else
HGLRC OpenGLContext;
static int32_t OldWindowXYValid;
#endif

int32_t VideoFullScreen;                         /* 0x00870054 */
ULong VideoTrueScreenWidth;                      /* 0x00870168 */
ULong VideoTrueScreenHeight;                     /* 0x008707bc */
IDirectDraw *DirectDrawPtr;                      /* 0x008707c0 */
IDirectDraw4 *DirectDraw4Ptr;                    /* 0x00870960 */
IDirectDraw2 *DirectDraw2Ptr;                    /* 0x0087095c */
IDirectDrawSurface *Win95FrontBuffer;            /* 0x008701b0 */
IDirectDrawSurface *Win95BackBuffer;             /* 0x008700c8 */
IDirectDrawClipper *Win95WindowClipperPtr;       /* 0x008707b0 */
IDirectDrawPalette *Win95WindowPalettePtr;       /* 0x008707d0 */
void *BurgerHPalette;                            /* 0x00870db4 GDI palette */
void *BurgerHBitMap;                             /* 0x008706f8 DIB section */
Word8 *VideoOffscreen;                           /* 0x00870dbc */
int32_t VideoHardWidth;                          /* 0x00870de8 */
Word VideoColorDepth;
int32_t VideoTrueScreenDepth;                    /* 0x008700e0 */
Word VideoRedShift;                              /* 0x008707ac */
Word VideoRedMask;                               /* 0x008700fc */
Word VideoGreenBits;                             /* 0x00870978 */
Word VideoGreenMask;                             /* 0x00870dc0 */
Word VideoBlueShift;                             /* 0x00870dd8 */
Word VideoBlueMask;                              /* 0x0087092c */
Word VideoBlueBits;                              /* 0x008707d4 */
Word VideoGreenShift;                            /* 0x00870000 */
Word VideoRedBits;                               /* 0x008700e8 */

#include "burgerplat.h"

/* GDI's LOGPALETTE with 256 colours */
typedef struct LogPalettePal8 {
    unsigned short palVersion;
    unsigned short palNumEntries;
    unsigned char palPalEntry[kPaletteEntries][4]; /* R, G, B, flags */
} LogPalettePal8;

void *BurgerHBitMapPtr;                              /* the DIB's bits */

#define kStyleWindowed   (WS_CAPTION | WS_THICKFRAME | WS_MINIMIZEBOX)

#if NOVA_VER <= 10006
extern HDC OpenGLDeviceContext;

HGLRC WinSetupGL(void)
{
    PIXELFORMATDESCRIPTOR pfd = {
        sizeof(PIXELFORMATDESCRIPTOR), 1,
        PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER, 0, 24,
        0, 0, 0, 0, 0, 0, 0, 0,                   /* red, green, blue, alpha: bits and shifts */
        0, 0, 0, 0, 0,                            /* accumulation bits */
        32
    };
    int format;
    HGLRC context;

    format = ChoosePixelFormat(OpenGLDeviceContext, &pfd);
    if (format && SetPixelFormat(OpenGLDeviceContext, format, &pfd)) {
        context = wglCreateContext(OpenGLDeviceContext);
        if (context) {
            if (wglMakeCurrent(OpenGLDeviceContext, context))
                return context;
            wglDeleteContext(context);
        }
    }
    return 0;
}
#endif

void GetDDRAWDLL(void)
{
    if (DirectDrawInstance == 0) {
        DirectDrawInstance = LoadLibraryA("DDRAW.DLL");
        if (DirectDrawInstance != 0) {
            DirectDrawCreatePtr = (LPDIRECTDRAWCREATE)GetProcAddress(DirectDrawInstance, "DirectDrawCreate");
            DirectDrawEnumerateAPtr =
                (LPDIRECTDRAWENUMERATEA)GetProcAddress(DirectDrawInstance, "DirectDrawEnumerate"); /* BUG: no such export */
            DirectDrawEnumerateExAPtr =
                (LPDIRECTDRAWENUMERATEEXA)GetProcAddress(DirectDrawInstance, "DirectDrawEnumerateExA");
        }
    }
}

/* FindDeviceCallback's: counts down to the wanted device */
typedef struct DeviceSearch {
    ULong remaining;
    GUID *guid;
    GUID storage;
} DeviceSearch;

// FUNCTION: EVNOVA 0x004ec420
int __stdcall FindDeviceCallback(GUID *guid, char *description, char *driverName,
                           void *context, void *monitor)
{
    DeviceSearch *search;

    search = (DeviceSearch *)context;
    if (--search->remaining == 0) {
        if (guid != 0) {
            search->guid = &search->storage;
            memcpy(&search->storage, guid, sizeof(GUID));
        } else {
            search->guid = 0;
        }
        return DDENUMRET_CANCEL;
    }
    return DDENUMRET_OK;
}

// FUNCTION: EVNOVA 0x004ec480
void LockVideoPage(void)
{
    IDirectDrawSurface *surface;
    int32_t result;
    DDSURFACEDESC desc;
    ULong offset;

    if (VideoPageLocked == 0) {
        if (VideoOffscreen != 0) {
            VideoPointer = VideoOffscreen;
            VideoWidth = VideoHardWidth;
            Win95VideoPointer = 0;
            return;
        }
        if (Win95UseBackBuffer != 0)
            surface = Win95BackBuffer;
        else
            surface = Win95FrontBuffer;
        while (surface->vtbl->GetBltStatus(surface, DDGBS_ISBLTDONE) == DDERR_WASSTILLDRAWING)
            ;
        desc.dwSize = sizeof(DDSURFACEDESC);
        desc.dwFlags = 0;
        result = surface->vtbl->Lock(surface, 0, &desc, DDLOCK_WAIT, 0);
        if (result != 0)
            goto Failed;
Locked:
        VideoPageLocked = 1;
        VideoPointer = (Word8 *)desc.lpSurface;
        Win95LockedMemory = VideoPointer;
        Win95WorkBuffer = surface;
        Win95VideoPointer = VideoPointer;
        VideoWidth = desc.lPitch;
        if (Win95UseBackBuffer != 0)
            return;
        offset = ((VideoColorDepth + 7) >> 3) * Win95DestScreenX;
        VideoPointer += Win95DestScreenY * VideoWidth + offset;
        Win95VideoPointer = VideoPointer;
    }
    return;
Failed:
    if (result == DDERR_SURFACELOST) {
        result = surface->vtbl->Restore(surface);
        if (result == 0) {
            result = surface->vtbl->Lock(surface, 0, &desc, DDLOCK_WAIT, 0);
            if (result == 0)
                goto Locked;
        } else if (result == DDERR_IMPLICITLYCREATED) {
            result = Win95FrontBuffer->vtbl->Restore(Win95FrontBuffer);
            if (result == 0) {
                result = surface->vtbl->Lock(surface, 0, &desc, DDLOCK_WAIT, 0);
                if (result == 0)
                    goto Locked;
            }
        }
    }
    VideoPointer = 0;
    NonFatal("Can't lock the buffer bits!\n");
}

// FUNCTION: EVNOVA 0x004ec670
void UnlockVideoPage(void)
{
    if (VideoPageLocked != 0) {
        if (Win95VideoPointer != 0) {
            Win95WorkBuffer->vtbl->Unlock(Win95WorkBuffer, Win95LockedMemory);
            Win95VideoPointer = 0;
        }
        VideoPageLocked = 0;
    }
}

// FUNCTION: EVNOVA 0x004ec6c0
void UpdateAndNoPageFlip(void)
{
    Word8 *offscreen;
    ULong bytes;
    HDC memDC;
    HDC hdc;

    UnlockVideoPage();
    if (Win95UseBackBuffer != 0) {
        if (VideoFullScreen != 0) {
            if (VideoOffscreen != 0) {
                offscreen = VideoOffscreen;
                VideoOffscreen = 0;
                LockVideoPage();
                if (VideoPointer != 0) {
                    bytes = (VideoColorDepth + 7) >> 3;
                    if (VideoColorDepth == 15 && VideoTrueScreenDepth == 16) {
                        VideoOffscreen = offscreen;
                        Video555To565();
                        VideoOffscreen = 0;
                    } else {
                        DrawShapeLowLevel(0, 0, VideoTrueScreenWidth * bytes, VideoTrueScreenHeight, 0,
                                          offscreen);
                    }
                    UnlockVideoPage();
                }
                VideoOffscreen = offscreen;
            }
            Win95FrontBuffer->vtbl->Flip(Win95FrontBuffer, 0, DDFLIP_WAIT);
        } else {
            hdc = GetDC((HWND)Win95MainWindow);
            memDC = CreateCompatibleDC(hdc);
            if (BurgerHPalette != 0)
                SelectPalette(hdc, (HPALETTE)BurgerHPalette, 0);
            RealizePalette(hdc);
            SelectObject(memDC, BurgerHBitMap);
            BitBlt(hdc, 0, 0, ScreenWidth, ScreenHeight, memDC, 0, 0, SRCCOPY);
            DeleteDC(memDC);
            ReleaseDC((HWND)Win95MainWindow, hdc);
        }
        Win95UseBackBuffer = 0;
        Win95WorkBuffer = Win95FrontBuffer;
        Win95VideoPointer = VideoPointer;
    }
}

// FUNCTION: EVNOVA 0x004ec960
void UpdateAndPageFlip(void)
{
    UpdateAndNoPageFlip();
    Win95UseBackBuffer = 1;
    Win95WorkBuffer = Win95BackBuffer;
    Win95VideoPointer = VideoPointer;
}

// FUNCTION: EVNOVA 0x004ec990
void ReleaseVideo(void)
{
    unsigned char wanted;

    UnlockVideoPage();
    wanted = GammaTry;
    VideoOSGammaDestroy();
    GammaTry = wanted;
    if (Win95WindowClipperPtr != 0) {
        Win95WindowClipperPtr->vtbl->Release(Win95WindowClipperPtr);
        Win95WindowClipperPtr = 0;
    }
    if (Win95BackBuffer != 0) {
        Win95BackBuffer->vtbl->Release(Win95BackBuffer);
        Win95BackBuffer = 0;
    }
    if (Win95WindowPalettePtr != 0) {
        Win95WindowPalettePtr->vtbl->Release(Win95WindowPalettePtr);
        Win95WindowPalettePtr = 0;
    }
    if (Win95FrontBuffer != 0) {
        Win95FrontBuffer->vtbl->Release(Win95FrontBuffer);
        Win95FrontBuffer = 0;
    }
    if (DirectDraw4Ptr != 0) {
        DirectDraw4Ptr->vtbl->Release(DirectDraw4Ptr);
        DirectDraw4Ptr = 0;
    }
    if (DirectDraw2Ptr != 0) {
        DirectDraw2Ptr->vtbl->Release(DirectDraw2Ptr);
        DirectDraw2Ptr = 0;
    }
    if (DirectDrawPtr != 0) {
        DirectDrawPtr->vtbl->Release(DirectDrawPtr);
        DirectDrawPtr = 0;
    }
    if (VideoOffscreen != 0 && VideoOffscreen != BurgerHBitMapPtr) {
        DeallocAPointer(VideoOffscreen);
        VideoOffscreen = 0;
    }
    if (BurgerHBitMap != 0) {
        DeleteObject(BurgerHBitMap);
        BurgerHBitMap = 0;
        BurgerHBitMapPtr = 0;
    }
    if (BurgerHPalette != 0) {
        DeleteObject(BurgerHPalette);
        BurgerHPalette = 0;
    }
    VideoOffscreen = 0;
    ScreenWidth = 0;
    ScreenHeight = 0;
    if (DirectDrawInstance != 0) {
        FreeLibrary(DirectDrawInstance);
        DirectDrawInstance = 0;
    }
}

/* the exports of DDRAW.DLL, loaded at the first call */
static inline int32_t CallDirectDrawCreate(GUID *lpGUID, IDirectDraw **lplpDD, void *pUnkOuter)
{
    GetDDRAWDLL();
    if (DirectDrawCreatePtr != 0)
        return DirectDrawCreatePtr(lpGUID, lplpDD, pUnkOuter);
    return CO_E_NOTINITIALIZED;
}

static inline int32_t CallDirectDrawEnumerateExA(LPDDENUMCALLBACKEXA callback, void *lpContext, ULong Flags)
{
    GetDDRAWDLL();
    if (DirectDrawEnumerateExAPtr != 0)
        return DirectDrawEnumerateExAPtr(callback, lpContext, Flags);
    return CO_E_NOTINITIALIZED;
}

static inline Word Win95VideoGetGuid(GUID **OutPtr, GUID *Output, Word DevNum)
{
    DeviceSearch search;
    int32_t result;

    if (!DevNum)
        DevNum = 1;
    search.remaining = DevNum;
    result = CallDirectDrawEnumerateExA(FindDeviceCallback, &search, DDENUM_ATTACHEDSECONDARYDEVICES |
                                        DDENUM_DETACHEDSECONDARYDEVICES | DDENUM_NONDISPLAYDEVICES);
    if (result == 0 && search.remaining == 0) {
        if (search.guid != 0) {
            *OutPtr = Output;
            memcpy(Output, search.guid, sizeof(GUID));
        } else {
            FastMemSet(Output, 0, sizeof(GUID));
            *OutPtr = 0;
        }
        return 0;
    }
    return 1;
}

// FUNCTION: EVNOVA 0x004ecbd0
Word SetDisplayToSize(ULong Width, ULong Height, ULong Depth, ULong Flags)
{
    unsigned char *entryPtr;
    DDSURFACEDESC desc;
    ULong gammaWanted;
    RECT rect;
    ULong caps;
    RECT workArea;
    LogPalettePal8 palette;
    ULong style;
    ULong exStyle;
    ULong refresh;
    ULong wantFifteen;
    DDSURFACEDESC probeDesc;
    GUID deviceGuid;
    int32_t result;
    IDirectDrawSurface *probe;
    HDC probeDC;
#if NOVA_VER <= 10006
    HDC memDC;
#endif
    Word device;
    HDC hdc;
#if NOVA_VER > 10006
    HDC memDC;
#endif
    ULong pixel;
    BitmapInfoPal8 info;
    RECT windowRect;
    GUID *deviceGuidPtr;
    unsigned short *pixels;
    ULong fullScreen;

    gammaWanted = GammaInit;
    if (gammaWanted != 0)
        GammaTry = 1;

    refresh = Depth >> 16;
    Depth = (unsigned short)Depth;
    wantFifteen = 0;
    if (Depth == 24)
        Depth = 32;
    if (Depth == 15) {
        if ((Flags & SETDISPLAYOFFSCREEN) != 0)
            wantFifteen = 1;
        Depth = 16;
    }

    if (VideoFullScreen == 0) {
        GetWindowRect((HWND)Win95MainWindow, &rect);
        OldWindowX = rect.left;
        OldWindowY = rect.top;
        OldWindowXYValid = 1;
    }

    ReleaseVideo();
    ScreenWidth = Width;
    ScreenHeight = Height;
    Flags &= ~SETDISPLAYDOUBLEOK;
    ScreenFlags = Flags;
    fullScreen = Flags & SETDISPLAYFULLSCREEN;
    VideoFullScreen = fullScreen;
    ScreenClipTop = 0;
    ScreenClipLeft = 0;
    ScreenClipRight = Width;
    ScreenClipBottom = Height;
    VideoTrueScreenWidth = Width;
    VideoTrueScreenHeight = Height;

    if ((Flags & SETDISPLAYNOWINDOWTWIDDLE) == 0) {
        if (fullScreen == 0) {
            result = GetWindowLongA((HWND)Win95MainWindow, GWL_STYLE);
            style = (result & ~WS_POPUP) | kStyleWindowed;
            SetWindowLongA((HWND)Win95MainWindow, GWL_STYLE, style);
            windowRect.top = windowRect.left = 0;
            windowRect.right = Width;
            windowRect.bottom = Height;
            exStyle = GetWindowLongA((HWND)Win95MainWindow, GWL_EXSTYLE);
            AdjustWindowRectEx(&windowRect, style,
                               GetMenu((HWND)Win95MainWindow) != 0, exStyle);
            SetWindowPos((HWND)Win95MainWindow, HWND_NOTOPMOST, 0, 0,
                         windowRect.right - windowRect.left,
                         windowRect.bottom - windowRect.top, SWP_NOMOVE | SWP_NOACTIVATE);
            SystemParametersInfoA(SPI_GETWORKAREA, 0, &workArea, 0);
            if (OldWindowXYValid != 0) {
                windowRect.left = OldWindowX;
                windowRect.top = OldWindowY;
            } else {
                GetWindowRect((HWND)Win95MainWindow, &windowRect);
            }
            if (windowRect.left < workArea.left)
                windowRect.left = workArea.left;
            if (windowRect.top < workArea.top)
                windowRect.top = workArea.top;
            SetWindowPos((HWND)Win95MainWindow, 0, windowRect.left, windowRect.top,
                         0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
        } else {
            style = GetWindowLongA((HWND)Win95MainWindow, GWL_STYLE);
            SetWindowLongA((HWND)Win95MainWindow, GWL_STYLE,
                           (style | WS_POPUP) & ~kStyleWindowed);
        }
    }

    device = Flags >> 16;
    if (device != 0) {
        if (Win95VideoGetGuid(&deviceGuidPtr, &deviceGuid, device) == 0) {
            if (CallDirectDrawCreate(deviceGuidPtr, &DirectDrawPtr, 0) != 0) {
                NonFatal(
                    "Couldn't create the direct draw instance for device #%d\n",
                    device);
                return 1;
            }
        } else {
            NonFatal("Device number #%d is too high\n", device);
            return 1;
        }
    } else {
        if (CallDirectDrawCreate(0, &DirectDrawPtr, 0) != 0) {
            NonFatal("Couldn't create the direct draw buffer\n");
            return 1;
        }
    }

    /* IDirectDraw4's SetDisplayMode takes a refresh rate */
    if (DirectDrawPtr->vtbl->QueryInterface(DirectDrawPtr, &IID_IDirectDraw2,
                                           &DirectDraw2Ptr) == 0) {
        if (DirectDrawPtr->vtbl->QueryInterface(DirectDrawPtr,
                                               &IID_IDirectDraw4,
                                               &DirectDraw4Ptr) != 0)
            DirectDraw4Ptr = 0;
    } else {
        DirectDraw2Ptr = 0;
    }

    if (DirectDrawPtr->vtbl->SetCooperativeLevel(
            DirectDrawPtr, (HWND)Win95MainWindow,
            (fullScreen != 0) ? DDSCL_FULLSCREEN | DDSCL_EXCLUSIVE | DDSCL_ALLOWMODEX : DDSCL_NORMAL) != 0) {
        NonFatal("Couldn't set direct draw cooperative level\n");
        return 1;
    }

    FastMemSet(&desc, 0, sizeof(desc));
    desc.dwSize = sizeof(desc);

    if (fullScreen != 0) {
        if (DirectDraw4Ptr != 0) {
            if (DirectDraw4Ptr->vtbl->SetDisplayMode(DirectDraw4Ptr, Width,
                                                   Height, Depth,
                                                   refresh, 0) != 0) {
                ReleaseVideo();
                NonFatal(
                    "Couldn't set display mode %dx%dx%d at %d hertz\n",
                    Width, Height, Depth, refresh);
                return 1;
            }
        } else {
            if (DirectDrawPtr->vtbl->SetDisplayMode(DirectDrawPtr, Width,
                                                   Height, Depth) != 0) {
                ReleaseVideo();
                NonFatal("Couldn't set display mode %dx%dx%d\n",
                             Width, Height, Depth);
                return 1;
            }
        }
        desc.dwBackBufferCount = 2;
        desc.dwFlags = DDSD_CAPS | DDSD_BACKBUFFERCOUNT;
        desc.ddsCaps = DDSCAPS_COMPLEX | DDSCAPS_FLIP | DDSCAPS_PRIMARYSURFACE;
    } else {
        desc.dwFlags = DDSD_CAPS;
        desc.ddsCaps = DDSCAPS_PRIMARYSURFACE;
    }

    if ((Flags & SETDISPLAYD3D) != 0)
        desc.ddsCaps = desc.ddsCaps | DDSCAPS_3DDEVICE;

    if (DirectDrawPtr->vtbl->CreateSurface(DirectDrawPtr, &desc,
                                          &Win95FrontBuffer, 0) != 0) {
        ReleaseVideo();
        NonFatal("Couldn't create the frontbuffer surface\n");
        return 1;
    }

    if (fullScreen != 0) {
        FastMemSet(&caps, 0, sizeof(caps));
        caps = DDSCAPS_BACKBUFFER;
        if ((Flags & SETDISPLAYD3D) != 0)
            caps = caps | DDSCAPS_3DDEVICE;
        if (Win95FrontBuffer->vtbl->GetAttachedSurface(Win95FrontBuffer, &caps,
                                                   &Win95BackBuffer) != 0) {
            ReleaseVideo();
            NonFatal("Couldn't get attached surface on the front buffer\n");
            return 1;
        }
    } else {
        Word i;
        RGBQUAD *colors;

        FastMemSet(&desc, 0, sizeof(desc));
        desc.dwSize = sizeof(desc);
        desc.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH;
        desc.ddsCaps = DDSCAPS_OFFSCREENPLAIN;
        if ((Flags & SETDISPLAYD3D) != 0)
            desc.ddsCaps = desc.ddsCaps | DDSCAPS_3DDEVICE;
        desc.dwWidth = Width;
        desc.dwHeight = Height;
        if (DirectDrawPtr->vtbl->CreateSurface(DirectDrawPtr, &desc,
                                              &Win95BackBuffer, 0) != 0) {
            ReleaseVideo();
            NonFatal("Couldn't create the backbuffer for window\n");
            return 1;
        }
        if (DirectDrawPtr->vtbl->CreateClipper(DirectDrawPtr, 0,
                                              &Win95WindowClipperPtr, 0) != 0) {
            ReleaseVideo();
            NonFatal("Couldn't create clipper\n");
            return 1;
        }
        if (Win95WindowClipperPtr->vtbl->SetHWnd(Win95WindowClipperPtr, 0,
                                        (HWND)Win95MainWindow) != 0) {
            ReleaseVideo();
            NonFatal("Couldn't set clipper hwnd\n");
            return 1;
        }
        if (Win95FrontBuffer->vtbl->SetClipper(Win95FrontBuffer,
                                           Win95WindowClipperPtr) != 0) {
            ReleaseVideo();
            NonFatal("Couldn't set clipper for frontbuffer\n");
            return 1;
        }

        i = 0;
        colors = info.bmiColors;
        do {
            colors->red = CurrentPalette[i];
            colors->green = CurrentPalette[i + 1];
            colors->blue = CurrentPalette[i + 2];
            colors->reserved = 0;
            colors++;
            i += 3;
        } while (i < kPaletteEntries * 3);
        VideoHardWidth = (Depth >> 3) * Width;
        info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        info.bmiHeader.biWidth = Width;
        info.bmiHeader.biHeight = -Height;
        info.bmiHeader.biPlanes = 1;
        info.bmiHeader.biBitCount = Depth;
        info.bmiHeader.biCompression = BI_RGB;
        info.bmiHeader.biSizeImage = Height * VideoHardWidth;
        info.bmiHeader.biXPelsPerMeter = 0;
        info.bmiHeader.biYPelsPerMeter = 0;
        info.bmiHeader.biClrUsed = 0;
        info.bmiHeader.biClrImportant = 0;

        hdc = GetDC((HWND)Win95MainWindow);
        BurgerHBitMap = CreateDIBSection(hdc, (BITMAPINFO *)&info, 0, &BurgerHBitMapPtr, 0, 0);
        VideoOffscreen = (Word8 *)BurgerHBitMapPtr;

        if (Depth == 16) {
            memDC = CreateCompatibleDC(hdc);
            SelectObject(memDC, BurgerHBitMap);
            *(unsigned short *)VideoOffscreen = 0x7fff;
            pixel = GetPixel(memDC, 0, 0);
            DeleteDC(memDC);
            if ((pixel & 0xffffff) == 0xffffff)
                Depth = 15;
        }
        ReleaseDC((HWND)Win95MainWindow, hdc);

    }

    if (Depth <= 8) {
        unsigned char *colors;
        const unsigned char *src;
        Word i;

        i = 0;
        entryPtr = palette.palPalEntry[0];
        colors = entryPtr;
        src = CurrentPalette;
        CurrentPalette[0] = 0;
        CurrentPalette[1] = 0;
        CurrentPalette[2] = 0;
        CurrentPalette[255 * 3] = 0xff;
        CurrentPalette[255 * 3 + 1] = 0xff;
        CurrentPalette[255 * 3 + 2] = 0xff;
        do {
            colors[0] = src[0];
            colors[1] = src[1];
            colors[2] = src[2];
            colors[3] = 0;
            src += 3;
            colors += 4;
        } while (++i < kPaletteEntries);
        if (DirectDrawPtr->vtbl->CreatePalette(DirectDrawPtr, DDPCAPS_8BIT,
                                              entryPtr,
                                              &Win95WindowPalettePtr, 0) != 0) {
            ReleaseVideo();
            NonFatal("Couldn't create the palette\n");
            return 1;
        }
        if (Win95FrontBuffer->vtbl->SetPalette(Win95FrontBuffer,
                                               Win95WindowPalettePtr)
            == DDERR_SURFACELOST) {
            Win95FrontBuffer->vtbl->Restore(Win95FrontBuffer);
            Win95FrontBuffer->vtbl->SetPalette(Win95FrontBuffer, Win95WindowPalettePtr);
        }
        if (fullScreen == 0) {
            palette.palVersion = 0x300;
            palette.palNumEntries = kPaletteEntries;
            BurgerHPalette = CreatePalette((LOGPALETTE *)&palette);
        }
    }

    FastMemSet(&desc, 0, sizeof(desc));
    desc.dwSize = sizeof(desc);

    result = Win95BackBuffer->vtbl->Lock(Win95BackBuffer, 0, &desc, DDLOCK_WAIT, 0);
    if (result == DDERR_SURFACELOST) {
        Win95BackBuffer->vtbl->Restore(Win95BackBuffer);
        result = Win95BackBuffer->vtbl->Lock(Win95BackBuffer, 0, &desc, DDLOCK_WAIT, 0);
    }
    if (result != 0) {
        ReleaseVideo();
        NonFatal("I could not lock the backbuffer!\n");
        return 1;
    }

    Win95BackBuffer->vtbl->Unlock(Win95BackBuffer, 0);

    if (VideoOffscreen == 0 && (Flags & SETDISPLAYOFFSCREEN) != 0) {
        VideoHardWidth = ((Depth + 7) >> 3) * Width;
        VideoOffscreen = (Word8 *)AllocAPointer(VideoHardWidth * Height);
    }

    if (Depth == 16 && BurgerHBitMap == 0) {
        probe = Win95BackBuffer;
        if (probe->vtbl->GetDC(probe, &probeDC) == 0 ||
            (probe = Win95FrontBuffer, probe->vtbl->GetDC(probe, &probeDC) == 0)) {
            SetPixel(probeDC, 0, 0, RGB(0, 0xff, 0));
            probe->vtbl->ReleaseDC(probe, probeDC);
            probeDesc.dwSize = sizeof(probeDesc);
            if (probe->vtbl->Lock(probe, 0, &probeDesc, DDLOCK_WAIT, 0) == 0) {
                pixels = (unsigned short *)probeDesc.lpSurface;
                if ((*pixels & 0x7e0) != 0x7e0)
                    Depth = 15;
                probe->vtbl->Unlock(probe, 0);
            }
            probe->vtbl->ReleaseDC(probe, probeDC); /* BUG: released a second time */
        }
    }

    MouseSetRange(ScreenWidth, ScreenHeight);
    VideoColorDepth = Depth;
    VideoTrueScreenDepth = Depth;

    if (Depth == 16 && wantFifteen == 0) {
        VideoRedShift = 11;
        VideoRedMask = 0xf800;
        VideoGreenBits = 6;
        VideoGreenMask = 0x7e0;
    } else {
        if (Depth == 16 && wantFifteen != 0)
            VideoColorDepth = 15;
        VideoRedShift = 10;
        VideoRedMask = 0x7c00;
        VideoGreenBits = 5;
        VideoGreenMask = 0x3e0;
    }
    VideoBlueShift = 0;
    VideoBlueMask = 0x1f;
    VideoBlueBits = 5;
    VideoGreenShift = 5;
    VideoRedBits = 5;

    LockVideoPage();
    UnlockVideoPage();

    if (gammaWanted != 0 || GammaTry != 0)
        VideoOSGammaInit();
    GammaTry = 0;
    return 0;
}

void VideoSetWindowString(const char *Title)
{
    if (Win95MainWindow != 0)
        SetWindowTextA((HWND)Win95MainWindow, Title);
}

Word IsDirectInputPresent(void)
{
    HINSTANCE dll;
    Word present;

    present = 0;
    dll = LoadLibraryA("DINPUT.DLL");
    if (dll != 0) {
        if (GetProcAddress(dll, "DirectInputCreateA") != 0)
            present = 1;
        FreeLibrary(dll);
    }
    return present;
}

#define kBytesPerPixel      2

// FUNCTION: EVNOVA 0x004ee300
void DrawARect16(int x, int y, Word Width, Word Height, Word Color)
{
    Word8 *Screenad;

    if (x >= (int)ScreenClipRight || y >= (int)ScreenClipBottom)
        goto Exit;
    Width += x;
    Height += y;
    if ((int)Width <= (int)ScreenClipLeft || (int)Height <= (int)ScreenClipTop)
        goto Exit;
    if (x < (int)ScreenClipLeft)
        goto ClipLeft;
    if (y < (int)ScreenClipTop)
        goto ClipTop;
ClipRightTest:
    if (Width > ScreenClipRight)
        goto ClipRight;
ClipBottomTest:
    if (Height > ScreenClipBottom)
        goto ClipBottom;
Clipped:
    Width -= x;
    Height -= y;
    if (VideoPointer == Win95VideoPointer) {
        RECT MyRect;

        if (Win95UseBackBuffer == 0) {
            x += Win95DestScreenX;
            y += Win95DestScreenY;
        }
        MyRect.left = x;
        MyRect.right = x + Width;
        MyRect.top = y;
        MyRect.bottom = y + Height;
        BlitTable.dwFillColor = Color;
        if (VideoPageLocked != 0) {
            UnlockVideoPage();
            Win95WorkBuffer->vtbl->Blt(Win95WorkBuffer, &MyRect, 0, 0, DDBLT_COLORFILL | DDBLT_ASYNC, &BlitTable);
            LockVideoPage();
            return;
        }
        Win95WorkBuffer->vtbl->Blt(Win95WorkBuffer, &MyRect, 0, 0, DDBLT_COLORFILL | DDBLT_ASYNC, &BlitTable);
        return;
    }
    x *= kBytesPerPixel;
    Width *= kBytesPerPixel;
    Screenad = VideoPointer + (VideoWidth * y + x);
    x = VideoWidth;
    if (Width == x)
        goto OneFill;
    do {
        FastMemSet16(Screenad, Color, Width);
        Screenad += x;
    } while (--Height);
Exit:
    return;
OneFill:
    FastMemSet16(Screenad, Color, Width * Height);
    return;

ClipLeft:
    x = ScreenClipLeft;
    if (y >= (int)ScreenClipTop)
        goto ClipRightTest;
ClipTop:
    y = ScreenClipTop;
    if (Width <= ScreenClipRight)
        goto ClipBottomTest;
ClipRight:
    Width = ScreenClipRight;
    if (Height <= ScreenClipBottom)
        goto Clipped;
ClipBottom:
    Height = ScreenClipBottom;
    goto Clipped;
}

#define kVertexSize         32              /* a D3DTLVERTEX */
#define kProcessVertexSize  20              /* a D3DINSTRUCTION and a D3DPROCESSVERTICES */
#define kInstructionSize    4               /* a D3DINSTRUCTION, room for D3DOP_EXIT */
#define kScreenModeUnknown  0xD5AA96

#if NOVA_VER <= 10006
extern unsigned char *Direct3DExecInstEndPtr;
#endif

void Direct3DLockExecuteBuffer(void)
{
    if (Direct3DExecDataBuf == 0) {
        D3DEXECUTEBUFFERDESC Desc;

        FastMemSet(&Desc, 0, sizeof(Desc));
        Desc.dwSize = sizeof(Desc);
        if (Direct3DExecBufPtr->vtbl->Lock(Direct3DExecBufPtr, &Desc) == 0) {
            Direct3DExecDataBuf = (Word8 *)Desc.lpData;
            Direct3DExecInstBuf = Direct3DExecDataBuf + VideoVertexMaxCount * kVertexSize;
            Direct3DExecInstStartPtr = Direct3DExecInstBuf;
            Direct3DExecDataPtr = Direct3DExecDataBuf;
            Direct3DExecInstPtr = Direct3DExecInstBuf + kProcessVertexSize;
            Direct3DExecInstEndPtr = Direct3DExecDataBuf + Direct3DExecBuffSize - kInstructionSize;
            VideoVertexCount = 0;
            ScreenShadingMode = SHADINGMODE_BAD;
            ScreenPerspectiveMode = kScreenModeUnknown;
            ScreenBlendMode = kScreenModeUnknown;
            ScreenCurrentTexture = kScreenModeUnknown;
        }
    }
}

// FUNCTION: EVNOVA 0x004ee5a0
void VideoOSGammaInit(void)
{
    HDC hdc;

    if (GammaInit == 0) {
        if (VideoFullScreen != 0 && OpenGLContext == 0 && Win95FrontBuffer != 0 &&
            Win95FrontBuffer->vtbl->QueryInterface(Win95FrontBuffer,
                                                   &IID_IDirectDrawGammaControl,
                                                   &lpDDGammaControl) == 0) {
            lpDDGammaControl->vtbl->GetGammaRamp(lpDDGammaControl, 0, &DDGammaOld);
            memcpy(&DDGammaCurrent, &DDGammaOld, sizeof(DDGAMMARAMP));
            GammaInit = 1;
            return;
        }
        if (Win95MainWindow != 0) {
            hdc = GetDC((HWND)Win95MainWindow);
            if (hdc != 0) {
                GetDeviceGammaRamp(hdc, &DDGammaOld);
                memcpy(&DDGammaCurrent, &DDGammaOld, sizeof(DDGAMMARAMP));
                GammaDC = 1;
            }
            GammaInit = 1;
        }
    }
}

// FUNCTION: EVNOVA 0x004ee6f0
void VideoOSGammaDestroy(void)
{
    HDC hdc;

    GammaTry = 0;
    if (GammaInit != 0) {
        if (lpDDGammaControl != 0) {
            lpDDGammaControl->vtbl->SetGammaRamp(lpDDGammaControl, 0, &DDGammaOld);
            lpDDGammaControl->vtbl->Release(lpDDGammaControl);
            lpDDGammaControl = 0;
        }
        if (GammaDC != 0) {
            hdc = GetDC((HWND)Win95MainWindow);
            if (hdc != 0)
                SetDeviceGammaRamp(hdc, &DDGammaOld);
            GammaDC = 0;
        }
        GammaInit = 0;
    }
}

#define kGammaMax  0xffff

static inline unsigned short GammaToWord(float f)
{
    int v;

    v = (f * kGammaMax);
    if (v < 0)
        v = 0;
    if (v >= 0x10000)
        v = kGammaMax;
    return v;
}

void VideoOSGammaSet(const GammaTable_t *TablePtr)
{
    HDC hdc;
    Word i;

    if (GammaInit != 0 && TablePtr != 0) {
        i = 0;
        do {
            DDGammaCurrent.red[i] = GammaToWord(TablePtr->Red[i]);
            DDGammaCurrent.green[i] = GammaToWord(TablePtr->Green[i]);
            DDGammaCurrent.blue[i] = GammaToWord(TablePtr->Blue[i]);
        } while (++i < 256);
        if (lpDDGammaControl != 0)
            lpDDGammaControl->vtbl->SetGammaRamp(lpDDGammaControl, 0, &DDGammaCurrent);
        if (GammaDC != 0) {
            hdc = GetDC((HWND)Win95MainWindow);
            if (hdc != 0)
                SetDeviceGammaRamp(hdc, &DDGammaCurrent);
        }
    }
}

void VideoOSGammaGet(GammaTable_t *TablePtr)
{
    Word i;

    if (TablePtr != 0) {
        if (GammaInit != 0) {
            i = 0;
            do {
                TablePtr->Red[i] = DDGammaCurrent.red[i] * (1.0f / kGammaMax);
                TablePtr->Green[i] = DDGammaCurrent.green[i] * (1.0f / kGammaMax);
                TablePtr->Blue[i] = DDGammaCurrent.blue[i] * (1.0f / kGammaMax);
            } while (++i < 256);
        } else {
            FastMemSet(TablePtr, 0, sizeof(GammaTable_t));
        }
    }
}

#ifdef __cplusplus
}
#endif

#if NOVA_VER <= 10006
unsigned char *Direct3DExecInstEndPtr;
#endif
