// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* GWorldContainer: an offscreen picture to draw into */
#include <stddef.h>
#include "macport.h"
#include "render.h"
#include "cefix.h"

#if TARGET_OS_MAC
CGrafPtr prevGWorld;
GDHandle prevGDevice;
#else
static CGrafPtr savedPort;
#if NOVA_VER > 10006
static GDHandle savedDevice;
#endif
#endif

// FUNCTION: EVNOVA 0x0046f740
// MAC: _CreateGWorldContainer i386 0x000a4517 ppc 0x000b001c
#if TARGET_OS_MAC
void CreateGWorldContainer(GWorldContainer *gwc, GDHandle device, short depth, Rect *bounds)
{
    PixMapHandle pixMap;
    short pixelDepth;
    OSErr err;

    GetGWorld(&prevGWorld, &prevGDevice);
    if (depth == 0) {
        if (device != NULL)
            pixelDepth = (*(*device)->gdPMap)->pixelSize;
        else
            pixelDepth = (*(*GetMainDevice())->gdPMap)->pixelSize;
    } else if (depth > 0) {
        pixelDepth = depth;
    } else {
#if NOVA_VER <= 10010
        pixelDepth = 8;
#else
        pixelDepth = 16;
#endif
    }
#if NOVA_VER <= 10010
    err = (NewGWorld)(&gwc->world, pixelDepth, bounds, NULL, device, noNewDevice);
#else
    err = (NewGWorld)(&gwc->world, pixelDepth, bounds, NULL, NULL, kNativeEndianPixMap);
#endif
    if (err != noErr) {
        gwc->world = NULL;
        return;
    }
    gwc->bounds = *bounds;
    pixMap = GetGWorldPixMap(gwc->world);
    LockPixels(pixMap);
    HLockHi((Handle)pixMap);
#if TARGET_OS_MAC
    gwc->pixMap = (PixMapPtr)StripAddress(*pixMap);
#else
    gwc->pixMap = *pixMap;
#endif
#if NOVA_VER <= 10010
    SetGWorld(prevGWorld, prevGDevice);
#else
    SetGWorld(prevGWorld, NULL);
#endif
}
#else

#if NOVA_VER <= 10006
void (CreateGWorldContainer)(GWorldContainer *gwc, short depth, Rect *bounds)
#else
void CreateGWorldContainer(GWorldContainer *gwc, GDHandle device, short depth, Rect *bounds)
#endif
{
    if (gwc != NULL) {
        RGBColor fore = { 0, 0, 0 };
        RGBColor back = { 0xffff, 0xffff, 0xffff };
        short useDepth;

        GetPort(&savedPort);
#if NOVA_VER <= 10006
        if (depth == 0)
#else
        if (depth < 8) /* takes 0 and the negatives too: the next two are unreachable */
            useDepth = 16;
        else if (depth == 0)
#endif
            useDepth = 16;
        else if (depth <= 0)
            useDepth = 8;
        else
            useDepth = depth;
#ifdef CEFIX /* F11.01 */
        if (CE_NewGWorld(&gwc->world, useDepth, bounds, 0) != 0) {
#else
        if (NewGWorld(&gwc->world, useDepth, bounds, 0) != 0) {
#endif
            gwc->world = NULL;
            return;
        }
        gwc->bounds = *bounds;
        SetPort(gwc->world);
        RGBForeColor(&fore);
        RGBBackColor(&back);
        TextFont(smallTextFont);
        TextFace(0);
        TextSize(smallTextSize);
        SetPort(savedPort);
    }
}
#endif

// FUNCTION: EVNOVA 0x0046f850
// MAC: _CreateGWorldContainerFromPictResource i386 0x000a46b7 ppc 0x000b0208
#if !TARGET_OS_MAC && NOVA_VER <= 10006
void (CreateGWorldContainerFromPictResource)(GWorldContainer *gwc, short depth, short picID)
#else
void CreateGWorldContainerFromPictResource(GWorldContainer *gwc, GDHandle device,
                                           short depth, short picID)
#endif
{
    PicHandle pic;
    Rect bounds;

#if !TARGET_OS_MAC && NOVA_VER <= 10006
    if (gwc != NULL) {
#endif
    pic = GetPicture(picID);
    if (pic != NULL) {
        QDGetPictureBounds(pic, &bounds);
        OffsetRect(&bounds, -bounds.left, -bounds.top);
        CreateGWorldContainer(gwc, device, depth, &bounds);
        SetGWorldContainer(gwc);
        DrawPicture(pic, &gwc->bounds);
        UnsetGWorldContainer(gwc);
        QDReleaseResource(pic);
    } else {
        gwc->world = NULL;
    }
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    }
#endif
}

// FUNCTION: EVNOVA 0x0046f8e0
// MAC: _SetGWorldContainer i386 0x000a4613 ppc 0x000b0120
#if TARGET_OS_MAC
void SetGWorldContainer(GWorldContainer *gwc)
{
    GetGWorld(&prevGWorld, &prevGDevice);
    if (gwc->world != NULL)
        SetGWorld(gwc->world, NULL);
}
#else
void SetGWorldContainer(GWorldContainer *gwc)
{
    GetPort(&savedPort);
#if NOVA_VER <= 10006
    if (gwc != NULL && gwc->world != NULL)
#else
    savedDevice = GetGWorldDevice(savedPort);
    if (gwc->world != NULL)
#endif
        SetPort(gwc->world);
}
#endif

// FUNCTION: EVNOVA 0x0046f910
// MAC: _UnsetGWorldContainer i386 0x000a464a ppc 0x000b0180
#if TARGET_OS_MAC
void UnsetGWorldContainer(GWorldContainer *gwc)
{
#if NOVA_VER <= 10010
    SetGWorld(prevGWorld, prevGDevice);
#else
    SetGWorld(prevGWorld, NULL);
#endif
}
#else
void UnsetGWorldContainer(GWorldContainer *gwc)
{
    SetPort(savedPort);
}
#endif

#if !TARGET_OS_MAC && NOVA_VER <= 10006
// WIN106: 0x004b73c0
void GWorldContainerSetPort(GWorldContainer *gwc)
{
    if (gwc != NULL && gwc->world != NULL)
        SetPort(gwc->world);
}
#endif

// FUNCTION: EVNOVA 0x0046f920
// MAC: _DisposeGWorldContainer i386 0x000a4669 ppc 0x000b0194
void DisposeGWorldContainer(GWorldContainer *gwc)
{
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    if (gwc != NULL && gwc->world != NULL) {
#else
    if (gwc->world != NULL) {
#endif
#if TARGET_OS_MAC
        UnlockPixels(GetGWorldPixMap(gwc->world));
#endif
        DisposeGWorld(gwc->world);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
        gwc->world = NULL;
#endif
    }
}

// FUNCTION: EVNOVA 0x0046f940
// MAC: _GetGWCPixMap i386 0x000a469e ppc 0x000b01f0
#if TARGET_OS_MAC
PixMapHandle GetGWCPixMap(GWorldContainer *gwc)
{
    if (gwc->world != NULL)
        return GetGWorldPixMap(gwc->world);
    return NULL;
}
#else
PixMapPtr GetGWCPixMap(GWorldContainer *gwc)
{
#if NOVA_VER <= 10006
    if (gwc != NULL)
#else
    if (gwc != NULL && gwc->world != NULL)
#endif
        return GetCWindowPixMap(gwc->world);
    return 0;
}
#endif
