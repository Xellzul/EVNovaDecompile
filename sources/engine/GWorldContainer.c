/* GWorldContainer: an offscreen picture to draw into */
#include "render.h"

CGrafPtr prevGWorld;
GDHandle prevGDevice;

// i386 0x000a4517 ppc 0x000b001c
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
        pixelDepth = 16;
    }
    err = NewGWorld(&gwc->world, pixelDepth, bounds, NULL, NULL, kNativeEndianPixMap);
    if (err != noErr) {
        gwc->world = NULL;
        return;
    }
    gwc->bounds = *bounds;
    pixMap = GetGWorldPixMap(gwc->world);
    LockPixels(pixMap);
    HLockHi((Handle)pixMap);
    gwc->pixMap = *pixMap;
    SetGWorld(prevGWorld, NULL);
}

// i386 0x000a46b7 ppc 0x000b0208
void CreateGWorldContainerFromPictResource(GWorldContainer *gwc, GDHandle device,
                                           short depth, short picID)
{
    PicHandle pic;
    Rect bounds;

    pic = GetPicture(picID);
    if (pic != NULL) {
        QDGetPictureBounds(pic, &bounds);
        OffsetRect(&bounds, -bounds.left, -bounds.top);
        CreateGWorldContainer(gwc, device, depth, &bounds);
        SetGWorldContainer(gwc);
        DrawPicture(pic, &gwc->bounds);
        UnsetGWorldContainer(gwc);
        ReleaseResource((Handle)pic);
    } else {
        gwc->world = NULL;
    }
}

// i386 0x000a4613 ppc 0x000b0120
void SetGWorldContainer(GWorldContainer *gwc)
{
    GetGWorld(&prevGWorld, &prevGDevice);
    if (gwc->world != NULL)
        SetGWorld(gwc->world, NULL);
}

// i386 0x000a464a ppc 0x000b0180
void UnsetGWorldContainer(GWorldContainer *gwc)
{
    SetGWorld(prevGWorld, NULL);
}

// i386 0x000a4669 ppc 0x000b0194
void DisposeGWorldContainer(GWorldContainer *gwc)
{
    if (gwc->world != NULL) {
        UnlockPixels(GetGWorldPixMap(gwc->world));
        DisposeGWorld(gwc->world);
    }
}

// i386 0x000a469e ppc 0x000b01f0
PixMapHandle GetGWCPixMap(GWorldContainer *gwc)
{
    if (gwc->world != NULL)
        return GetGWorldPixMap(gwc->world);
    return NULL;
}
