// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* SpriteWorld's SpriteWorldUtils.c: pictures, masks and errors */
#if !TARGET_OS_MAC && NOVA_VER <= 10006
#define SW_LINEWIN(n) ((n) - 449)
#endif
#include <stddef.h>
#include "macport.h"
#include "shipobj.h"
#include "burger.h"
#include "spriteworld.h"
#include "burgerplat.h"
#include "cefix.h"
#include "render.h"
#if TARGET_OS_MAC || NOVA_VER <= 10006
#include "stellar.h"
#endif
#if !TARGET_OS_MAC && NOVA_VER <= 10006
#include "player.h"
#endif

#ifndef SW_FILE
#define SW_FILE "SpriteWorldUtils.c"
#endif

#define kClear      (-1)
#define kSolid      0

#if TARGET_OS_MAC
// MAC: _SWCreateRegionFromCIconMask i386 0x000a7b3d ppc 0x000b2958
SW_FUNC OSErr SWCreateRegionFromCIconMask(RgnHandle *maskRgn, CIconHandle cIconH)
{
    OSErr err = noErr;
    RgnHandle tempMaskRgn;
    char saveState;
    BitMap iconMask;

    *maskRgn = NULL;

    saveState = HGetState((Handle)cIconH);
    HLock((Handle)cIconH);

    iconMask.rowBytes = (**cIconH).iconMask.rowBytes;
    iconMask.bounds = (**cIconH).iconMask.bounds;
    iconMask.baseAddr = (Ptr)(**cIconH).iconMaskData;

    tempMaskRgn = NewRgn();

    if (tempMaskRgn != NULL) {
        err = BitMapToRegion(tempMaskRgn, &iconMask);

        if (err == noErr) {
            *maskRgn = tempMaskRgn;
        } else {
            DisposeRgn(tempMaskRgn);
        }
    } else {
        err = MemError();
    }

    HSetState((Handle)cIconH, saveState);

    SWSetStickyIfError(err);
    return err;
}

// MAC: _SWCreateRegionFromGWorldAndRect i386 0x000a8a69 ppc 0x000b3a4c
SW_FUNC OSErr SWCreateRegionFromGWorldAndRect(RgnHandle *maskRgn, GWorldPtr maskGWorld, Rect *frameRect)
{
    OSErr err = noErr;
    GDHandle saveGDH;
    GWorldPtr saveGWorld, tempMaskGWorld;
    Rect tempMaskRect;

    *maskRgn = NULL;

    GetGWorld(&saveGWorld, &saveGDH);

    tempMaskRect = *frameRect;
    OffsetRect(&tempMaskRect, -tempMaskRect.left, -tempMaskRect.top);

    err = SWCreateRegionFromGWorldAndRectStart(&tempMaskGWorld, tempMaskRect.right,
            tempMaskRect.bottom);

    if (err == noErr) {
        err = SWCreateRegionFromGWorldAndRectPartial(maskRgn, maskGWorld,
                tempMaskGWorld, frameRect);

        SWCreateRegionFromGWorldAndRectFinish(tempMaskGWorld);
    }

    SWSetStickyIfError(err);
    return err;
}

// MAC: _SWCreateRegionFromGWorldAndRectStart i386 0x000a7bf2 ppc 0x000b2a30
SW_FUNC OSErr SWCreateRegionFromGWorldAndRectStart(GWorldPtr *tempMaskGWorld, short maxWidth, short maxHeight)
{
    OSErr err = noErr;
    Rect tempMaskRect;

    SetRect(&tempMaskRect, 0, 0, maxWidth, maxHeight);
    err = (NewGWorld)(tempMaskGWorld, 1, &tempMaskRect, NULL, NULL, 0);
    if (err == noErr) {
        LockPixels(GetGWorldPixMap(*tempMaskGWorld));
    }

    SWSetStickyIfError(err);
    return err;
}
#endif

// FUNCTION: EVNOVA 0x00478f20
// MAC: _SWCreateRegionFromGWorldAndRectFinish i386 0x000a6f90 ppc 0x000b1bb8
SW_FUNC void SWCreateRegionFromGWorldAndRectFinish(GWorldPtr tempMaskGWorld)
{
    if (tempMaskGWorld != NULL)
        DisposeGWorld(tempMaskGWorld);
}

#if TARGET_OS_MAC
// MAC: _SWCreateRegionFromGWorldAndRectPartial i386 0x000a7c8b ppc 0x000b2ab0
SW_FUNC OSErr SWCreateRegionFromGWorldAndRectPartial(RgnHandle *maskRgn, GWorldPtr maskGWorld,
        GWorldPtr tempMaskGWorld, Rect *frameRect)
{
    OSErr err = noErr;
    GDHandle saveGDH;
    GWorldPtr saveGWorld;
    Rect tempMaskRect;
    RgnHandle tempRgnH;

    *maskRgn = NULL;

    GetGWorld(&saveGWorld, &saveGDH);

    tempMaskRect = *frameRect;
    OffsetRect(&tempMaskRect, -tempMaskRect.left, -tempMaskRect.top);

    LockPixels(GetGWorldPixMap(maskGWorld));
    SetGWorld(tempMaskGWorld, NULL);

    CopyBits(
        (BitMap *)*GetGWorldPixMap(maskGWorld),
        (BitMap *)*GetGWorldPixMap(tempMaskGWorld),
        frameRect,
        &tempMaskRect,
        srcCopy,
        NULL);

    tempRgnH = NewRgn();
    if (tempRgnH != NULL) {
        err = BitMapToRegion(tempRgnH, (BitMap *)*GetGWorldPixMap(tempMaskGWorld));

        UnlockPixels(GetGWorldPixMap(maskGWorld));

        if (err == noErr) {
            *maskRgn = tempRgnH;
        } else {
            DisposeRgn(tempRgnH);
        }
    } else {
        err = MemError();
    }
    SetGWorld(saveGWorld, NULL);

    SWSetStickyIfError(err);
    return err;
}
#endif

// FUNCTION: EVNOVA 0x00478f30
// MAC: _SWCreateGWorldFromPictResource i386 0x000a7f51 ppc 0x000b2d8c
SW_FUNC OSErr SWCreateGWorldFromPictResource(SpriteWorldPtr destSpriteWorld,
                                     GWorldPtr *pictGWorldP, short pictResID
#if !TARGET_OS_MAC
                                     , Boolean useGetPicture
#endif
                                     )
{
    OSErr err = noErr;
    PicHandle newPictH;

#if TARGET_OS_MAC
    newPictH = GetPicture(pictResID);
#else
    if (useGetPicture)
        newPictH = GetPicture(pictResID);
    else
        newPictH = GetPictureNoGamma(pictResID);
#endif

    if (newPictH != NULL) {
        err = SWCreateGWorldFromPict(destSpriteWorld, pictGWorldP, newPictH);

        QDReleaseResource(newPictH);
    } else {
#if TARGET_OS_MAC
        err = ResError();
        if (err == noErr)
#endif
            err = resNotFound;
    }

    SWSetStickyIfError(err);
    return err;
}

// FUNCTION: EVNOVA 0x00478fa0
// MAC: _SWCreateGWorldFromPict i386 0x000a7dc7 ppc 0x000b2bf4
SW_FUNC OSErr SWCreateGWorldFromPict(SpriteWorldPtr destSpriteWorld, GWorldPtr *pictGWorld,
                             PicHandle pictH)
{
    OSErr err;
    GWorldPtr saveGWorld;
    GDHandle saveGDevice;
    GWorldPtr tempGWorld;
    Rect pictRect;
    short depth;
#if TARGET_OS_MAC
    GDHandle theGDH;
#endif

    *pictGWorld = NULL;

    GetGWorld(&saveGWorld, &saveGDevice);

    depth = destSpriteWorld->pixelDepth;
#if TARGET_OS_MAC
    if (useLegacyRenderingPipeline)
        theGDH = destSpriteWorld->mainSWGDH;
#endif

    QDGetPictureBounds(pictH, &pictRect);
    OffsetRect(&pictRect, -pictRect.left, -pictRect.top);

#if TARGET_OS_MAC
    if (useLegacyRenderingPipeline) {
        if ((**((**theGDH).gdPMap)).pixelSize == depth)
            err = (NewGWorld)(&tempGWorld, depth, &pictRect, NULL, theGDH, noNewDevice);
        else
            err = (NewGWorld)(&tempGWorld, depth, &pictRect, NULL, NULL, 0);
    } else {
        err = (NewGWorld)(&tempGWorld, 16, &pictRect, NULL, NULL, kNativeEndianPixMap);
    }
#else
#ifdef CEFIX /* F11.03 */
    err = CE_NewGWorld(&tempGWorld, depth, &pictRect, 0);
#else
    err = NewGWorld(&tempGWorld, depth, &pictRect, 0);
#endif
#endif

    if (err == noErr) {
        *pictGWorld = tempGWorld;

        SetGWorld(tempGWorld, NULL);

#if TARGET_OS_MAC
        LockPixels(GetGWorldPixMap(tempGWorld));
#endif
        EraseRect(&pictRect);
        DrawPicHandle(pictH, &pictRect);
#if TARGET_OS_MAC
        UnlockPixels(GetGWorldPixMap(tempGWorld));
#endif
    }

    SW_SET_GWORLD(saveGWorld, saveGDevice);

    SWSetStickyIfError(err);
    return err;
}

// FUNCTION: EVNOVA 0x00479070
// MAC: _SWCreateGWorldFromCIconMask i386 0x000a7fbd ppc 0x000b2e0c
#if TARGET_OS_MAC
SW_FUNC OSErr SWCreateGWorldFromCIconMask(SpriteWorldPtr destSpriteWorld, GWorldPtr *maskGWorldP,
                                  CIconHandle cIconH)
{
    char saveState;
    OSErr err;
    GWorldPtr saveGWorld;
    GDHandle saveGDevice;
    BitMap maskBitMap;
    GWorldPtr tempGWorldP;
    short depth;
    GDHandle theGDH;
    Rect iconRect;
    PixMapHandle pixMapH;
    unsigned char *baseAddr;
    short rowBytes, height;
    int x, y;

    GetGWorld(&saveGWorld, &saveGDevice);

    depth = destSpriteWorld->pixelDepth;
    if (useLegacyRenderingPipeline)
        theGDH = destSpriteWorld->mainSWGDH;

    saveState = HGetState((Handle)cIconH);
    HLock((Handle)cIconH);

    maskBitMap.rowBytes = (**cIconH).iconMask.rowBytes;
    maskBitMap.bounds = (**cIconH).iconMask.bounds;
    maskBitMap.baseAddr = (Ptr)(**cIconH).iconMaskData;

    if (useLegacyRenderingPipeline) {
        if ((**((**theGDH).gdPMap)).pixelSize == depth)
            err = (NewGWorld)(&tempGWorldP, depth, &maskBitMap.bounds, NULL, theGDH, noNewDevice);
        else
            err = (NewGWorld)(&tempGWorldP, depth, &maskBitMap.bounds, NULL, NULL, 0);
    } else {
        err = (NewGWorld)(&tempGWorldP, 16, &maskBitMap.bounds, NULL, NULL, kNativeEndianPixMap);
    }

    if (err == noErr) {
        SetGWorld(tempGWorldP, NULL);

        LockPixels(GetGWorldPixMap(tempGWorldP));
#if TARGET_RT_LITTLE_ENDIAN
        iconRect = (**cIconH).iconBMap.bounds;
        EraseRect(&iconRect);
        PlotCIcon(&iconRect, cIconH);

        pixMapH = GetGWorldPixMap(tempGWorldP);
        baseAddr = (unsigned char *)GetPixBaseAddr(pixMapH);
        rowBytes = GetPixRowBytes(pixMapH);
        height = iconRect.bottom - iconRect.top;
        if (baseAddr != NULL) {
            for (y = 0; y < height; y++) {
                for (x = 0; x < rowBytes; x++) {
                    if (baseAddr[y * rowBytes + x] != 0xFF)
                        baseAddr[y * rowBytes + x] = 0;
                }
            }
        }
#else
        CopyBits(&maskBitMap,
                 (BitMap *)*GetGWorldPixMap(tempGWorldP),
                 &maskBitMap.bounds,
                 &maskBitMap.bounds,
                 srcCopy,
                 NULL);
#endif
        UnlockPixels(GetGWorldPixMap(tempGWorldP));

        *maskGWorldP = tempGWorldP;
    }

    SW_SET_GWORLD(saveGWorld, saveGDevice);

    HSetState((Handle)cIconH, saveState);

    SWSetStickyIfError(err);
    return err;
}
#else
SW_FUNC OSErr SWCreateGWorldFromCIconMask(SpriteWorldPtr destSpriteWorld,
                                  GWorldPtr *maskGWorldP, CIconHandle cIconH)
{
    GWorldPtr saveGWorld;
#if NOVA_VER <= 10006
    GWorldPtr tempGWorldP;
    Rect bounds;
#else
    Rect bounds;
    GWorldPtr tempGWorldP;
#endif
    GDHandle saveGDevice;
    OSErr err;
    short depth;
    PixMapPtr maskPix;
    Rect *pixBounds;
    unsigned char *src;
    unsigned short *dst;
    int srcSkip;
    int dstSkip;
    int y;
    int width;
    int x;

    GetPort(&saveGWorld);
    saveGDevice = GetGWorldDevice(saveGWorld);

    depth = destSpriteWorld->pixelDepth;

    SetRect(&bounds, 0, 0, cIconH->Width, cIconH->Height);

#ifdef CEFIX /* F11.04 */
    err = CE_NewGWorld(&tempGWorldP, depth, &bounds, 0);
#else
    err = NewGWorld(&tempGWorldP, depth, &bounds, 0);
#endif

    if (err == noErr) {
        SetPort(tempGWorldP);

        src = cIconH->ImagePtr;
        srcSkip = cIconH->RowBytes - cIconH->Width;

        maskPix = GetCWindowPixMap(tempGWorldP);
        dst = (unsigned short *)GetPixBaseAddr(maskPix);

        pixBounds = GetPixBounds(maskPix);
        dstSkip = GetPixRowBytes(maskPix)
                - (pixBounds->right - pixBounds->left) * 2;

        y = cIconH->Height;
        width = cIconH->Width;

        do {
            x = width;

            do {
                *dst++ = (*src == 0) ? 0 : kWhite555;
                src++;
            } while (--x != 0);

            src += srcSkip;
            PixAddBytes(dst, dstSkip);
        } while (--y != 0);

        InvertRect(&bounds);

        *maskGWorldP = tempGWorldP;
    }

    SetPort(saveGWorld);

    SWSetStickyIfError(err);

    return err;
}
#endif

// FUNCTION: EVNOVA 0x004791b0
// MAC: _SWInvertGWorld i386 0x000a703a ppc 0x000b1c60
SW_FUNC void SWInvertGWorld(GWorldPtr gWorldP)
{
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    Rect rect;

    CopyRect(&rect, GetWindowPortRect(gWorldP));
    SWInvertRect(gWorldP, &rect);
#else
    SWInvertRect(gWorldP, GetCPortPortRect(gWorldP));
#endif
}

// FUNCTION: EVNOVA 0x004791d0
// MAC: _SWInvertRect i386 0x000a6fa2 ppc 0x000b1bc4
SW_FUNC void SWInvertRect(GWorldPtr gWorldP, Rect *rectP)
{
#if TARGET_OS_MAC
    PixMapHandle pixMapH;
    GWorldFlags pixelsState;
#endif
    GWorldPtr saveGWorld;
    GDHandle saveDevice;

#if TARGET_OS_MAC
    pixMapH = GetGWorldPixMap(gWorldP);
    pixelsState = GetPixelsState(pixMapH);
    LockPixels(pixMapH);
#endif

    GetGWorld(&saveGWorld, &saveDevice);
    SetGWorld(gWorldP, NULL);

    InvertRect(rectP);

    SW_SET_GWORLD(saveGWorld, saveDevice);
#if TARGET_OS_MAC
    SetPixelsState(pixMapH, pixelsState);
#endif
}

#if TARGET_OS_MAC
// MAC: _SWCopyGWorlds i386 0x000a705e ppc 0x000b1c94
SW_FUNC void SWCopyGWorlds(GWorldPtr srcGWorldP, GWorldPtr dstGWorldP)
{
    PixMapHandle srcPixMapH;
    PixMapHandle dstPixMapH;
    GWorldFlags srcPixelsState;
    GWorldFlags dstPixelsState;
    GWorldPtr saveGWorld;
    GDHandle saveDevice;

    srcPixMapH = GetGWorldPixMap(srcGWorldP);
    dstPixMapH = GetGWorldPixMap(dstGWorldP);

    srcPixelsState = GetPixelsState(srcPixMapH);
    dstPixelsState = GetPixelsState(dstPixMapH);
    LockPixels(srcPixMapH);
    LockPixels(dstPixMapH);

    GetGWorld(&saveGWorld, &saveDevice);
    SetGWorld(dstGWorldP, NULL);

    CopyBits((BitMap *)*srcPixMapH, (BitMap *)*dstPixMapH,
             GetCPortPortRect(srcGWorldP), GetCPortPortRect(dstGWorldP), srcCopy, NULL);

    SW_SET_GWORLD(saveGWorld, saveDevice);

    SetPixelsState(srcPixMapH, srcPixelsState);
    SetPixelsState(dstPixMapH, dstPixelsState);
}

// MAC: _SWFlipPixelsHorizontally i386 0x000a7152 ppc 0x000b1d90
SW_FUNC void SWFlipPixelsHorizontally(GWorldPtr dstGWorldP, Rect *rectP)
{
    Ptr baseAddr, row;
    UInt32 rowBytes;
    Rect bounds;
    int width, height;
    int x, y, depth;
    GWorldFlags state;
    PixMapHandle pixMapHdl;

    pixMapHdl = GetGWorldPixMap(dstGWorldP);

    state = GetPixelsState(pixMapHdl);
    LockPixels(pixMapHdl);

    depth = (**pixMapHdl).pixelSize;
    if (rectP == NULL)
        bounds = (**pixMapHdl).bounds;
    else
        bounds = *rectP;

    width = bounds.right - bounds.left;
    height = bounds.bottom - bounds.top;

    baseAddr = SWGetPixBaseAddr(pixMapHdl);
    rowBytes = SWGetPixRowBytes(pixMapHdl);

    baseAddr += bounds.top * rowBytes;
    baseAddr += (bounds.left * depth) >> 3;

    row = baseAddr;

    switch (depth) {
    case 1:
        {
            Boolean pixel1, pixel2;
            int x2;

            for (y = 0; y < height; y++) {
                for (x = 0, x2 = (width - 1); x < (width >> 1); x++, x2--) {
                    pixel1 = BitTst(row, x);
                    pixel2 = BitTst(row, x2);

                    pixel1 ? BitSet(row, x2) : BitClr(row, x2);
                    pixel2 ? BitSet(row, x) : BitClr(row, x);
                }
                row += rowBytes;
            }
            break;
        }
    case 2:
    case 4:
        {
            RGBColor color1, color2;
            int x2;
            GWorldPtr saveGWorld;
            GDHandle saveGDevice;

            GetGWorld(&saveGWorld, &saveGDevice);
            SetGWorld(dstGWorldP, NULL);

            for (y = 0; y < height; y++) {
                for (x = 0, x2 = (width - 1); x < (width >> 1); x++, x2--) {
                    GetCPixel(x, y, &color1);
                    GetCPixel(x2, y, &color2);

                    SetCPixel(x2, y, &color1);
                    SetCPixel(x, y, &color2);
                }
            }

            SW_SET_GWORLD(saveGWorld, saveGDevice);

            break;
        }
    case 8:
        {
            UInt8 *ptr1, *ptr2, temp;

            for (y = 0; y < height; y++) {
                ptr1 = (UInt8 *)row;
                ptr2 = ptr1 + width;
                for (x = 0; x < (width >> 1); x++) {
                    temp = *--ptr2;
                    *ptr2 = *ptr1;
                    *ptr1++ = temp;
                }
                row += rowBytes;
            }
            break;
        }
    case 16:
        {
            UInt16 *ptr1, *ptr2, temp;

            for (y = 0; y < height; y++) {
                ptr1 = (UInt16 *)row;
                ptr2 = ptr1 + width;
                for (x = 0; x < (width >> 1); x++) {
                    temp = *--ptr2;
                    *ptr2 = *ptr1;
                    *ptr1++ = temp;
                }
                row += rowBytes;
            }
            break;
        }
    case 32:
        {
            UInt32 *ptr1, *ptr2, temp;

            for (y = 0; y < height; y++) {
                ptr1 = (UInt32 *)row;
                ptr2 = ptr1 + width;
                for (x = 0; x < (width >> 1); x++) {
                    temp = *--ptr2;
                    *ptr2 = *ptr1;
                    *ptr1++ = temp;
                }
                row += rowBytes;
            }
            break;
        }
    default:
        break;
    }

    SetPixelsState(pixMapHdl, state);
}

// MAC: _SWFlipPixelsVertically i386 0x000a74e7 ppc 0x000b2188
SW_FUNC void SWFlipPixelsVertically(GWorldPtr dstGWorldP, Rect *rectP)
{
    Ptr baseAddr, row1, row2;
    UInt32 rowBytes;
    Rect bounds;
    int width, height;
    int x, y, depth;
    GWorldFlags state;
    PixMapHandle pixMapHdl;

    pixMapHdl = GetGWorldPixMap(dstGWorldP);

    state = GetPixelsState(pixMapHdl);
    LockPixels(pixMapHdl);

    depth = (**pixMapHdl).pixelSize;
    if (rectP == NULL)
        bounds = (**pixMapHdl).bounds;
    else
        bounds = *rectP;

    width = bounds.right - bounds.left;
    height = bounds.bottom - bounds.top;

    baseAddr = SWGetPixBaseAddr(pixMapHdl);
    rowBytes = SWGetPixRowBytes(pixMapHdl);

    baseAddr += bounds.top * rowBytes;
    baseAddr += (bounds.left * depth) >> 3;

    row1 = baseAddr;
    row2 = baseAddr + (height - 1) * rowBytes;

    switch (depth) {
    case 1:
        {
            Boolean pixel1, pixel2;

            for (y = 0; y < (height >> 1); y++) {
                for (x = 0; x < width; x++) {
                    pixel1 = BitTst(row1, x);
                    pixel2 = BitTst(row2, x);

                    pixel1 ? BitSet(row2, x) : BitClr(row2, x);
                    pixel2 ? BitSet(row1, x) : BitClr(row1, x);
                }
                row1 += rowBytes;
                row2 -= rowBytes;
            }
            break;
        }
    case 2:
    case 4:
        {
            RGBColor color1, color2;
            int y2;
            GWorldPtr saveGWorld;
            GDHandle saveGDevice;

            GetGWorld(&saveGWorld, &saveGDevice);
            SetGWorld(dstGWorldP, NULL);

            for (y = 0, y2 = (height - 1); y < (height >> 1); y++, y2--) {
                for (x = 0; x < width; x++) {
                    GetCPixel(x, y, &color1);
                    GetCPixel(x, y2, &color2);

                    SetCPixel(x, y2, &color1);
                    SetCPixel(x, y, &color2);
                }
            }

            SW_SET_GWORLD(saveGWorld, saveGDevice);

            break;
        }
    case 8:
        {
            UInt8 *ptr1, *ptr2, temp;

            for (y = 0; y < (height >> 1); y++) {
                ptr1 = (UInt8 *)row1;
                ptr2 = (UInt8 *)row2;
                for (x = 0; x < width; x++) {
                    temp = *ptr1;
                    *ptr1++ = *ptr2;
                    *ptr2++ = temp;
                }
                row1 += rowBytes;
                row2 -= rowBytes;
            }
            break;
        }
    case 16:
        {
            UInt16 *ptr1, *ptr2, temp;

            for (y = 0; y < (height >> 1); y++) {
                ptr1 = (UInt16 *)row1;
                ptr2 = (UInt16 *)row2;
                for (x = 0; x < width; x++) {
                    temp = *ptr1;
                    *ptr1++ = *ptr2;
                    *ptr2++ = temp;
                }
                row1 += rowBytes;
                row2 -= rowBytes;
            }
            break;
        }
    case 32:
        {
            UInt32 *ptr1, *ptr2, temp;

            for (y = 0; y < (height >> 1); y++) {
                ptr1 = (UInt32 *)row1;
                ptr2 = (UInt32 *)row2;
                for (x = 0; x < width; x++) {
                    temp = *ptr1;
                    *ptr1++ = *ptr2;
                    *ptr2++ = temp;
                }
                row1 += rowBytes;
                row2 -= rowBytes;
            }
            break;
        }
    default:
        break;
    }

    SetPixelsState(pixMapHdl, state);
}

// MAC: _SWSetTransparentColor i386 0x000a7810 ppc 0x000b2590
SW_FUNC void SWSetTransparentColor(RGBColor *RGB)
{
    gSWTransparentColor = *RGB;
}
#endif

#if TARGET_OS_MAC
RGBColor gSWTransparentColor = {0xFFFF, 0xFFFF, 0xFFFF};
#endif

static unsigned short SWMaskedRGBValue;
static unsigned short SWTransparentRGBValue;

static short gSWStickyError;

// FUNCTION: EVNOVA 0x00479210
static void ComputePixelValues(short pixelSize)
{
    if (pixelSize <= 8) {
        SWMaskedRGBValue = 0x0000;
        SWTransparentRGBValue = 0xFFFF;
    } else {
        SWMaskedRGBValue = 0xFFFF;
        SWTransparentRGBValue = 0x0000;
    }
}

// FUNCTION: EVNOVA 0x00479250
// MAC: _SWCreatePixelMaskFromGWorld i386 0x000a875d ppc 0x000b36b8
#if TARGET_OS_MAC
SW_FUNC OSErr SWCreatePixelMaskFromGWorld(GWorldPtr pictureGWorld, GWorldPtr maskGWorld, Rect *rectP)
{
    UInt32 transparent;
    GWorldPtr saveGWorld;
    GDHandle saveDevice;
    Ptr baseAddr;
    Ptr maskAddr;
    int32_t rowBytes;
    int32_t width, height;
    int32_t depth;
    int32_t x, y;
    unsigned short transparentValue;
    PixMapHandle pictPix;
    PixMapHandle maskPix;
    GWorldFlags pictPixelsState;
    GWorldFlags maskPixelsState;
    OSErr err = noErr;

    pictPix = GetGWorldPixMap(pictureGWorld);
    maskPix = GetGWorldPixMap(maskGWorld);

    SW_ASSERT((**pictPix).pixelSize == (**maskPix).pixelSize, 1015);

    if (rectP == NULL)
        rectP = GetCPortPortRect(pictureGWorld);

    width = rectP->right - rectP->left;
    height = rectP->bottom - rectP->top;

    depth = (**pictPix).pixelSize;
    ComputePixelValues(depth);
    transparentValue = SWTransparentRGBValue;

    if (gSWTransparentColor.red != transparentValue ||
            gSWTransparentColor.green != transparentValue ||
            gSWTransparentColor.blue != transparentValue) {
        return SWCreateMaskAndFixImage(pictureGWorld, maskGWorld, rectP);
    }

    if (depth < 8) {
        SWCopyGWorlds(pictureGWorld, maskGWorld);
        SWBlackenGWorld(maskGWorld);
        if (depth <= 8)
            SWInvertGWorld(maskGWorld);

        return noErr;
    }

    GetGWorld(&saveGWorld, &saveDevice);

    pictPixelsState = GetPixelsState(pictPix);
    LockPixels(pictPix);
    maskPixelsState = GetPixelsState(maskPix);
    LockPixels(maskPix);

    SetGWorld(pictureGWorld, NULL);
    transparent = Color2Index(&gSWTransparentColor);

    START_32_BIT_MODE

    baseAddr = SWGetPixBaseAddr(pictPix);
    maskAddr = SWGetPixBaseAddr(maskPix);
    rowBytes = SWGetPixRowBytes(pictPix);

    baseAddr += rectP->top * rowBytes;
    baseAddr += (rectP->left * depth) >> 3;
    maskAddr += rectP->top * rowBytes;
    maskAddr += (rectP->left * depth) >> 3;
    rowBytes -= (width * depth) >> 3;

    switch (depth) {
    case 8:
        {
            UInt8 *dst = (UInt8 *)baseAddr;
            UInt8 *mask = (UInt8 *)maskAddr;

            for (y = 0; y < height; y++) {
                for (x = 0; x < width; x++) {
                    if (*dst++ == transparent)
                        *mask++ = kClear;
                    else
                        *mask++ = kSolid;
                }
                dst = (UInt8 *)(dst + rowBytes);
                mask = (UInt8 *)(mask + rowBytes);
            }
        }
        break;
    case 16:
        {
            UInt16 *dst = (UInt16 *)baseAddr;
            UInt16 *mask = (UInt16 *)maskAddr;

            transparent &= kAlphaMask16;
            for (y = 0; y < height; y++) {
                for (x = 0; x < width; x++) {
                    if ((*dst++ & kAlphaMask16) == transparent)
                        *mask++ = kClear;
                    else
                        *mask++ = kSolid;
                }
                dst = (UInt16 *)((char *)dst + rowBytes);
                mask = (UInt16 *)((char *)mask + rowBytes);
            }
        }
        break;
    case 32:
        {
            UInt32 *dst = (UInt32 *)baseAddr;
            UInt32 *mask = (UInt32 *)maskAddr;

            transparent &= kAlphaMask32;
            for (y = 0; y < height; y++) {
                for (x = 0; x < width; x++) {
                    if ((*dst++ & kAlphaMask32) == transparent)
                        *mask++ = kClear;
                    else
                        *mask++ = kSolid;
                }
                dst = (UInt32 *)((char *)dst + rowBytes);
                mask = (UInt32 *)((char *)mask + rowBytes);
            }
        }
        break;
    default:
        err = paramErr;
    }

    END_32_BIT_MODE

    SW_SET_GWORLD(saveGWorld, saveDevice);

    SetPixelsState(pictPix, pictPixelsState);
    SetPixelsState(maskPix, maskPixelsState);

    return err;
}
#else
SW_FUNC OSErr SWCreatePixelMaskFromGWorld(GWorldPtr pictureGWorld, GWorldPtr maskGWorld,
                                  Rect *rectP)
{
    return -1;
}
#endif

// FUNCTION: EVNOVA 0x00479260
// MAC: _SWFixImageGWorld i386 0x000a820c ppc 0x000b3028
SW_FUNC OSErr SWFixImageGWorld(GWorldPtr pictureGWorld, GWorldPtr maskGWorld, Rect *rectP)
{
    GWorldPtr saveGWorld;
    GDHandle saveDevice;
    char *baseAddr;
    char *maskAddr;
    int32_t rowBytes;
    int32_t width, height;
    int32_t depth;
    int32_t x, y;
    unsigned short transparentValue;
    PixMapHandle pictPix;
    PixMapHandle maskPix;
#if TARGET_OS_MAC
    GWorldFlags pictPixelsState;
    GWorldFlags maskPixelsState;
#endif
    OSErr err = noErr;

    pictPix = GetGWorldPixMap(pictureGWorld);
    maskPix = GetGWorldPixMap(maskGWorld);

    SW_ASSERT(SW_PIXELSIZE(pictPix) == SW_PIXELSIZE(maskPix), SW_LINES(1212, 1186));

    if (rectP == NULL)
        rectP = GetCPortPortRect(pictureGWorld);

    width = rectP->right - rectP->left;
    height = rectP->bottom - rectP->top;

    depth = SW_PIXELSIZE(pictPix);
    ComputePixelValues(depth);
    transparentValue = SWTransparentRGBValue;

    if (depth <= 8) {
#if TARGET_OS_MAC
        SWWhitenGWorld(pictureGWorld);
#endif
        return noErr;
    }

    GetGWorld(&saveGWorld, &saveDevice);

#if TARGET_OS_MAC
    pictPixelsState = GetPixelsState(pictPix);
    LockPixels(pictPix);
    maskPixelsState = GetPixelsState(maskPix);
    LockPixels(maskPix);
#endif

    START_32_BIT_MODE

    baseAddr = SWGetPixBaseAddr(pictPix);
    maskAddr = SWGetPixBaseAddr(maskPix);
    rowBytes = SWGetPixRowBytes(pictPix);

    baseAddr += rectP->top * rowBytes;
    baseAddr += (rectP->left * depth) >> 3;
    maskAddr += rectP->top * rowBytes;
    maskAddr += (rectP->left * depth) >> 3;
    rowBytes -= (width * depth) >> 3;

    switch (depth) {
    case 8:    /* unreachable: such a depth returned above */
        {
            unsigned char *dst = (unsigned char *)baseAddr;
            unsigned char *mask = (unsigned char *)maskAddr;

            for (y = 0; y < height; y++) {
                for (x = 0; x < width; x++) {
                    if (*mask) {
                        *dst++ = 0;
                        *mask++ = kClear;
                    } else {
                        dst++;
                        *mask++ = kSolid;
                    }
                }
                dst = (unsigned char *)(dst + rowBytes);
                mask = (unsigned char *)(mask + rowBytes);
            }
        }
        break;
    case 16:
        {
            unsigned short *dst = (unsigned short *)baseAddr;
            unsigned short *mask = (unsigned short *)maskAddr;

            for (y = 0; y < height; y++) {
                for (x = 0; x < width; x++) {
                    if (*mask) {
                        *dst++ = 0;
                        *mask++ = kClear;
                    } else {
                        dst++;
                        *mask++ = kSolid;
                    }
                }
                dst = (unsigned short *)((char *)dst + rowBytes);
                mask = (unsigned short *)((char *)mask + rowBytes);
            }
        }
        break;
    case 32:
        {
            uint32_t *dst = (uint32_t *)baseAddr;
            uint32_t *mask = (uint32_t *)maskAddr;

            for (y = 0; y < height; y++) {
                for (x = 0; x < width; x++) {
                    if (*mask) {
                        *dst++ = 0;
                        *mask++ = kClear;
                    } else {
                        dst++;
                        *mask++ = kSolid;
                    }
                }
                dst = (uint32_t *)((char *)dst + rowBytes);
                mask = (uint32_t *)((char *)mask + rowBytes);
            }
        }
        break;
    default:
        err = paramErr;
    }

    END_32_BIT_MODE

    SW_SET_GWORLD(saveGWorld, saveDevice);

#if TARGET_OS_MAC
    SetPixelsState(pictPix, pictPixelsState);
    SetPixelsState(maskPix, maskPixelsState);
#endif

    return err;
}

#if TARGET_OS_MAC
// MAC: _SWCreateMaskAndFixImage i386 0x000a8480 ppc 0x000b3348
SW_FUNC OSErr SWCreateMaskAndFixImage(GWorldPtr pictureGWorld, GWorldPtr maskGWorld, Rect *rectP)
{
    UInt32 transparent;
    GWorldPtr saveGWorld;
    GDHandle saveDevice;
    Ptr baseAddr;
    Ptr maskAddr;
    int32_t rowBytes;
    int32_t width, height;
    int32_t depth;
    int32_t x, y;
    unsigned short transparentValue;
    PixMapHandle pictPix;
    PixMapHandle maskPix;
    GWorldFlags pictPixelsState;
    GWorldFlags maskPixelsState;

    pictPix = GetGWorldPixMap(pictureGWorld);
    maskPix = GetGWorldPixMap(maskGWorld);

    SW_ASSERT((**pictPix).pixelSize == (**maskPix).pixelSize, 1359);

    if (rectP == NULL)
        rectP = GetCPortPortRect(pictureGWorld);

    width = rectP->right - rectP->left;
    height = rectP->bottom - rectP->top;

    depth = (**pictPix).pixelSize;
    ComputePixelValues(depth);
    transparentValue = SWTransparentRGBValue;

    if (depth < 8) {
        SWCopyGWorlds(pictureGWorld, maskGWorld);
        SWBlackenGWorld(maskGWorld);
        if (depth <= 8)
            SWInvertGWorld(maskGWorld);
        SWWhitenGWorld(pictureGWorld);

        return noErr;
    }

    GetGWorld(&saveGWorld, &saveDevice);

    pictPixelsState = GetPixelsState(pictPix);
    LockPixels(pictPix);
    maskPixelsState = GetPixelsState(maskPix);
    LockPixels(maskPix);

    SetGWorld(pictureGWorld, NULL);
    transparent = Color2Index(&gSWTransparentColor);

    START_32_BIT_MODE

    baseAddr = SWGetPixBaseAddr(pictPix);
    maskAddr = SWGetPixBaseAddr(maskPix);
    rowBytes = SWGetPixRowBytes(pictPix);

    baseAddr += rectP->top * rowBytes;
    baseAddr += (rectP->left * depth) >> 3;
    maskAddr += rectP->top * rowBytes;
    maskAddr += (rectP->left * depth) >> 3;
    rowBytes -= (width * depth) >> 3;

    switch (depth) {
    case 8:
        {
            UInt8 *dst = (UInt8 *)baseAddr;
            UInt8 *mask = (UInt8 *)maskAddr;

            for (y = 0; y < height; y++) {
                for (x = 0; x < width; x++) {
                    if (*dst == transparent) {
                        *dst++ = 0;
                        *mask++ = kClear;
                    } else {
                        dst++;
                        *mask++ = kSolid;
                    }
                }
                dst = (UInt8 *)(dst + rowBytes);
                mask = (UInt8 *)((char *)mask + rowBytes);
            }
        }
        break;
    case 16:
        {
            UInt16 *dst = (UInt16 *)baseAddr;
            UInt16 *mask = (UInt16 *)maskAddr;

            transparent &= kAlphaMask16;
            for (y = 0; y < height; y++) {
                for (x = 0; x < width; x++) {
                    if ((*dst & kAlphaMask16) == transparent) {
                        *dst++ = 0;
                        *mask++ = kClear;
                    } else {
                        dst++;
                        *mask++ = kSolid;
                    }
                }
                dst = (UInt16 *)((char *)dst + rowBytes);
                mask = (UInt16 *)((char *)mask + rowBytes);
            }
        }
        break;
    case 32:
        {
            UInt32 *dst = (UInt32 *)baseAddr;
            UInt32 *mask = (UInt32 *)maskAddr;

            transparent &= kAlphaMask32;
            for (y = 0; y < height; y++) {
                for (x = 0; x < width; x++) {
                    if ((*dst & kAlphaMask32) == transparent) {
                        *dst++ = 0;
                        *mask++ = kClear;
                    } else {
                        dst++;
                        *mask++ = kSolid;
                    }
                }
                dst = (UInt32 *)((char *)dst + rowBytes);
                mask = (UInt32 *)((char *)mask + rowBytes);
            }
        }
        break;
    default:
        return paramErr;
    }

    END_32_BIT_MODE

    SW_SET_GWORLD(saveGWorld, saveDevice);

    SetPixelsState(pictPix, pictPixelsState);
    SetPixelsState(maskPix, maskPixelsState);

    return noErr;
}

// MAC: _SWBlackenGWorld i386 0x000a782a ppc 0x000b25ac
SW_FUNC OSErr SWBlackenGWorld(GWorldPtr oldGWorld)
{
    return noErr;
}

// MAC: _SWCreateRegionMaskFromGWorld i386 0x000a7838 ppc 0x000b25bc
SW_FUNC OSErr SWCreateRegionMaskFromGWorld(GWorldPtr pictureGWorld, Rect *pictureRect, RgnHandle maskRegion)
{
    return noErr;
}

// MAC: _SWWhitenGWorld i386 0x000a7831 ppc 0x000b25b4
SW_FUNC OSErr SWWhitenGWorld(GWorldPtr oldGWorld)
{
    return noErr;
}

// MAC: _SWFastWhitenGWorld i386 0x000a783f ppc 0x000b25c4
SW_FUNC OSErr SWFastWhitenGWorld(GWorldPtr pictureGWorld)
{
    UInt32 transparent;
    GWorldPtr saveGWorld;
    GDHandle saveDevice;
    Ptr baseAddr;
    int32_t rowBytes;
    int32_t width, height;
    int32_t depth, bytes;
    int32_t x, y;
    unsigned short transparentValue;
    PixMapHandle pictPix;
    GWorldFlags pictPixelsState;

    pictPix = GetGWorldPixMap(pictureGWorld);

    width = GetCPortPortRect(pictureGWorld)->right - GetCPortPortRect(pictureGWorld)->left;
    height = GetCPortPortRect(pictureGWorld)->bottom - GetCPortPortRect(pictureGWorld)->top;

    depth = (**pictPix).pixelSize;
    ComputePixelValues(depth);
    transparentValue = SWTransparentRGBValue;

    if (depth < 8)
        return kWrongDepthErr;

    GetGWorld(&saveGWorld, &saveDevice);

    pictPixelsState = GetPixelsState(pictPix);
    LockPixels(pictPix);

    SetGWorld(pictureGWorld, NULL);
    transparent = Color2Index(&gSWTransparentColor);

    baseAddr = SWGetPixBaseAddr(pictPix);
    rowBytes = SWGetPixRowBytes(pictPix);

    bytes = (width * depth) >> 3;
    rowBytes -= bytes;

    switch (depth) {
    case 8:
        {
            UInt8 *dst = (UInt8 *)baseAddr;

            for (y = 0; y < height; y++) {
                for (x = 0; x < width; x++) {
                    if (*dst == transparent)
                        *dst++ = 0;
                    else
                        dst++;
                }
                dst = (UInt8 *)((char *)dst + rowBytes);
            }
        }
        break;
    case 16:
        {
            UInt16 *dst = (UInt16 *)baseAddr;

            transparent &= kAlphaMask16;
            for (y = 0; y < height; y++) {
                for (x = 0; x < width; x++) {
                    if ((*dst & kAlphaMask16) == transparent)
                        *dst++ = 0;
                    else
                        dst++;
                }
                dst = (UInt16 *)((char *)dst + rowBytes);
            }
        }
        break;
    case 32:
        {
            UInt32 *dst = (UInt32 *)baseAddr;

            transparent &= kAlphaMask32;
            for (y = 0; y < height; y++) {
                for (x = 0; x < width; x++) {
                    if ((*dst & kAlphaMask32) == transparent)
                        *dst++ = 0;
                    else
                        dst++;
                }
                dst = (UInt32 *)((char *)dst + rowBytes);
            }
        }
        break;
    default:
        return paramErr;
    }

    SW_SET_GWORLD(saveGWorld, saveDevice);

    SetPixelsState(pictPix, pictPixelsState);

    return noErr;
}
#endif

// FUNCTION: EVNOVA 0x004794a0
// MAC: _SWClearStickyError i386 0x000a7a36 ppc 0x000b2834
SW_FUNC void SWClearStickyError(void)
{
    gSWStickyError = noErr;
}

#if TARGET_OS_MAC
// MAC: _SWStickyError i386 0x000a7a44 ppc 0x000b2844
SW_FUNC OSErr SWStickyError(void)
{
    return gSWStickyError;
}
#endif

// FUNCTION: EVNOVA 0x004794b0
// MAC: _SWSetStickyIfError i386 0x000a6f77 ppc 0x000b1ba4
SW_FUNC void SWSetStickyIfError(OSErr errNum)
{
    if (errNum != noErr)
        gSWStickyError = errNum;
}

#if TARGET_OS_MAC
// MAC: _SWHasSystem7 i386 0x000a81d3 ppc 0x000b2fd0
SW_FUNC Boolean SWHasSystem7(void)
{
    int32_t versionNumber;
    OSErr err;

    err = Gestalt(gestaltSystemVersion, &versionNumber);

    SWSetStickyIfError(err);
    return (err == noErr) && (versionNumber >= 0x0700);
}
#endif

EXTERN_C_BEGIN

#define kAssertAlertID 128

#if !TARGET_OS_MAC
SpriteWorldPtr gSWCleanUpSpriteWorldP;               /* 0x00870d90 */
CleanUpCallBackPtr gSWCleanUpCallBackP;              /* 0x008700d0 */
#endif

// FUNCTION: EVNOVA 0x004794d0
// MAC: _SWAssertFail i386 0x000a7a50 ppc 0x000b2850
void SWAssertFail(char *filename, int lineNum)
#if !TARGET_OS_MAC && NOVA_VER <= 10006
{
    char errorString[1024];

    FadeScreenIn();

    if (gSWCleanUpCallBackP != NULL)
        (*gSWCleanUpCallBackP)();

    OSCursorReset();
    sprintf(errorString, "Nova will now quit. The failure occurred file: %s, line %d", filename, lineNum);
    OkAlertMessage("Assertion failure!", errorString);
    exit(0);
}
#else
{
    Str255 fileString = "\p";
    Str15 lineString;
    short n, result;
    uint32_t junkTime;

#if TARGET_OS_MAC
    FadeScreenIn();
#endif

    NumToString(lineNum, lineString);

    for (n = 0; filename[n] != 0; n++) {
        fileString[n + 1] = filename[n];
    }
    fileString[0] += n;

    if (gSWCleanUpCallBackP != NULL)
        (*gSWCleanUpCallBackP)();

    OSCursorReset();
    ParamText("\pAssertion failure! Nova will now quit. The failure occurred here:",
              fileString, lineString, "\pN/A");
    result = StopAlert(kAssertAlertID, NULL);

    if (result < 0) {
        SysBeep(1);
        Delay(15, &junkTime);
    }

    ExitToShell();
}
#endif

EXTERN_C_END
