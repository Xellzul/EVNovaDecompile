/* SpriteWorld's SpriteWorldUtils.c: pictures, masks and errors */
#define SW_FILE "SpriteWorldUtils.c"
#include "SpriteWorldUtils.h"
#include "render.h"
#include "stellar.h"

#define kClear (-1)
#define kSolid 0

// i386 0x000a7b3d ppc 0x000b2958
OSErr SWCreateRegionFromCIconMask(RgnHandle *maskRgn, CIconHandle cIconH)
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

// i386 0x000a8a69 ppc 0x000b3a4c
OSErr SWCreateRegionFromGWorldAndRect(RgnHandle *maskRgn, GWorldPtr maskGWorld, Rect *frameRect)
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

// i386 0x000a7bf2 ppc 0x000b2a30
OSErr SWCreateRegionFromGWorldAndRectStart(GWorldPtr *tempMaskGWorld, short maxWidth, short maxHeight)
{
    OSErr err = noErr;
    Rect tempMaskRect;

    SetRect(&tempMaskRect, 0, 0, maxWidth, maxHeight);
    err = NewGWorld(tempMaskGWorld, 1, &tempMaskRect, NULL, NULL, 0);
    if (err == noErr) {
        LockPixels(GetGWorldPixMap(*tempMaskGWorld));
    }

    SWSetStickyIfError(err);
    return err;
}

// i386 0x000a6f90 ppc 0x000b1bb8
void SWCreateRegionFromGWorldAndRectFinish(GWorldPtr tempMaskGWorld)
{
    if (tempMaskGWorld != NULL)
        DisposeGWorld(tempMaskGWorld);
}

// i386 0x000a7c8b ppc 0x000b2ab0
OSErr SWCreateRegionFromGWorldAndRectPartial(RgnHandle *maskRgn, GWorldPtr maskGWorld,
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

// i386 0x000a7f51 ppc 0x000b2d8c
OSErr SWCreateGWorldFromPictResource(SpriteWorldPtr destSpriteWorld,
                                     GWorldPtr *pictGWorldP, short pictResID
                                     )
{
    OSErr err = noErr;
    PicHandle newPictH;

    newPictH = GetPicture(pictResID);

    if (newPictH != NULL) {
        err = SWCreateGWorldFromPict(destSpriteWorld, pictGWorldP, newPictH);

        ReleaseResource((Handle)newPictH);
    } else {
        err = ResError();
        if (err == noErr)
            err = resNotFound;
    }

    SWSetStickyIfError(err);
    return err;
}

// i386 0x000a7dc7 ppc 0x000b2bf4
OSErr SWCreateGWorldFromPict(SpriteWorldPtr destSpriteWorld, GWorldPtr *pictGWorld,
                             PicHandle pictH)
{
    OSErr err;
    GWorldPtr saveGWorld;
    GDHandle saveGDevice;
    GWorldPtr tempGWorld;
    Rect pictRect;
    short depth;
    GDHandle theGDH;

    *pictGWorld = NULL;

    GetGWorld(&saveGWorld, &saveGDevice);

    depth = destSpriteWorld->pixelDepth;
    if (useLegacyRenderingPipeline)
        theGDH = destSpriteWorld->mainSWGDH;

    QDGetPictureBounds(pictH, &pictRect);
    OffsetRect(&pictRect, -pictRect.left, -pictRect.top);

    if (useLegacyRenderingPipeline) {
        if ((**((**theGDH).gdPMap)).pixelSize == depth)
            err = NewGWorld(&tempGWorld, depth, &pictRect, NULL, theGDH, noNewDevice);
        else
            err = NewGWorld(&tempGWorld, depth, &pictRect, NULL, NULL, 0);
    } else {
        err = NewGWorld(&tempGWorld, 16, &pictRect, NULL, NULL, kNativeEndianPixMap);
    }

    if (err == noErr) {
        *pictGWorld = tempGWorld;

        SetGWorld(tempGWorld, NULL);

        LockPixels(GetGWorldPixMap(tempGWorld));
        EraseRect(&pictRect);
        DrawPicHandle(pictH, &pictRect);
        UnlockPixels(GetGWorldPixMap(tempGWorld));
    }

    SW_SET_GWORLD(saveGWorld, saveGDevice);

    SWSetStickyIfError(err);
    return err;
}

// i386 0x000a7fbd ppc 0x000b2e0c
OSErr SWCreateGWorldFromCIconMask(SpriteWorldPtr destSpriteWorld, GWorldPtr *maskGWorldP,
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
            err = NewGWorld(&tempGWorldP, depth, &maskBitMap.bounds, NULL, theGDH, noNewDevice);
        else
            err = NewGWorld(&tempGWorldP, depth, &maskBitMap.bounds, NULL, NULL, 0);
    } else {
        err = NewGWorld(&tempGWorldP, 16, &maskBitMap.bounds, NULL, NULL, kNativeEndianPixMap);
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

// i386 0x000a703a ppc 0x000b1c60
void SWInvertGWorld(GWorldPtr gWorldP)
{
    SWInvertRect(gWorldP, GetCPortPortRect(gWorldP));
}

// i386 0x000a6fa2 ppc 0x000b1bc4
void SWInvertRect(GWorldPtr gWorldP, Rect *rectP)
{
    PixMapHandle pixMapH;
    GWorldFlags pixelsState;
    GWorldPtr saveGWorld;
    GDHandle saveDevice;

    pixMapH = GetGWorldPixMap(gWorldP);
    pixelsState = GetPixelsState(pixMapH);
    LockPixels(pixMapH);

    GetGWorld(&saveGWorld, &saveDevice);
    SetGWorld(gWorldP, NULL);

    InvertRect(rectP);

    SW_SET_GWORLD(saveGWorld, saveDevice);
    SetPixelsState(pixMapH, pixelsState);
}

// i386 0x000a705e ppc 0x000b1c94
void SWCopyGWorlds(GWorldPtr srcGWorldP, GWorldPtr dstGWorldP)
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

// i386 0x000a7152 ppc 0x000b1d90
void SWFlipPixelsHorizontally(GWorldPtr dstGWorldP, Rect *rectP)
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

    baseAddr = GetPixBaseAddr(pixMapHdl);
    rowBytes = GetPixRowBytes(pixMapHdl);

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

// i386 0x000a74e7 ppc 0x000b2188
void SWFlipPixelsVertically(GWorldPtr dstGWorldP, Rect *rectP)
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

    baseAddr = GetPixBaseAddr(pixMapHdl);
    rowBytes = GetPixRowBytes(pixMapHdl);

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

// i386 0x000a7810 ppc 0x000b2590
void SWSetTransparentColor(RGBColor *RGB)
{
    gSWTransparentColor = *RGB;
}

RGBColor gSWTransparentColor = {0xFFFF, 0xFFFF, 0xFFFF};

static unsigned short SWMaskedRGBValue;
static unsigned short SWTransparentRGBValue;

static short gSWStickyError;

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

// i386 0x000a875d ppc 0x000b36b8
OSErr SWCreatePixelMaskFromGWorld(GWorldPtr pictureGWorld, GWorldPtr maskGWorld, Rect *rectP)
{
    UInt32 transparent;
    GWorldPtr saveGWorld;
    GDHandle saveDevice;
    Ptr baseAddr;
    Ptr maskAddr;
    long rowBytes;
    long width, height;
    long depth;
    long x, y;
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

    baseAddr = GetPixBaseAddr(pictPix);
    maskAddr = GetPixBaseAddr(maskPix);
    rowBytes = GetPixRowBytes(pictPix);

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

    SW_SET_GWORLD(saveGWorld, saveDevice);

    SetPixelsState(pictPix, pictPixelsState);
    SetPixelsState(maskPix, maskPixelsState);

    return err;
}

// i386 0x000a820c ppc 0x000b3028
OSErr SWFixImageGWorld(GWorldPtr pictureGWorld, GWorldPtr maskGWorld, Rect *rectP)
{
    GWorldPtr saveGWorld;
    GDHandle saveDevice;
    char *baseAddr;
    char *maskAddr;
    long rowBytes;
    long width, height;
    long depth;
    long x, y;
    unsigned short transparentValue;
    PixMapHandle pictPix;
    PixMapHandle maskPix;
    GWorldFlags pictPixelsState;
    GWorldFlags maskPixelsState;
    OSErr err = noErr;

    pictPix = GetGWorldPixMap(pictureGWorld);
    maskPix = GetGWorldPixMap(maskGWorld);

    SW_ASSERT((**pictPix).pixelSize == (**maskPix).pixelSize, 1186);

    if (rectP == NULL)
        rectP = GetCPortPortRect(pictureGWorld);

    width = rectP->right - rectP->left;
    height = rectP->bottom - rectP->top;

    depth = (**pictPix).pixelSize;
    ComputePixelValues(depth);
    transparentValue = SWTransparentRGBValue;

    if (depth <= 8) {
        SWWhitenGWorld(pictureGWorld);
        return noErr;
    }

    GetGWorld(&saveGWorld, &saveDevice);

    pictPixelsState = GetPixelsState(pictPix);
    LockPixels(pictPix);
    maskPixelsState = GetPixelsState(maskPix);
    LockPixels(maskPix);

    baseAddr = GetPixBaseAddr(pictPix);
    maskAddr = GetPixBaseAddr(maskPix);
    rowBytes = GetPixRowBytes(pictPix);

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
            unsigned long *dst = (unsigned long *)baseAddr;
            unsigned long *mask = (unsigned long *)maskAddr;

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
                dst = (unsigned long *)((char *)dst + rowBytes);
                mask = (unsigned long *)((char *)mask + rowBytes);
            }
        }
        break;
    default:
        err = paramErr;
    }

    SW_SET_GWORLD(saveGWorld, saveDevice);

    SetPixelsState(pictPix, pictPixelsState);
    SetPixelsState(maskPix, maskPixelsState);

    return err;
}

// i386 0x000a8480 ppc 0x000b3348
OSErr SWCreateMaskAndFixImage(GWorldPtr pictureGWorld, GWorldPtr maskGWorld, Rect *rectP)
{
    UInt32 transparent;
    GWorldPtr saveGWorld;
    GDHandle saveDevice;
    Ptr baseAddr;
    Ptr maskAddr;
    long rowBytes;
    long width, height;
    long depth;
    long x, y;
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

    baseAddr = GetPixBaseAddr(pictPix);
    maskAddr = GetPixBaseAddr(maskPix);
    rowBytes = GetPixRowBytes(pictPix);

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

    SW_SET_GWORLD(saveGWorld, saveDevice);

    SetPixelsState(pictPix, pictPixelsState);
    SetPixelsState(maskPix, maskPixelsState);

    return noErr;
}

// i386 0x000a782a ppc 0x000b25ac
OSErr SWBlackenGWorld(GWorldPtr oldGWorld)
{
    return noErr;
}

// i386 0x000a7838 ppc 0x000b25bc
OSErr SWCreateRegionMaskFromGWorld(GWorldPtr pictureGWorld, Rect *pictureRect, RgnHandle maskRegion)
{
    return noErr;
}

// i386 0x000a7831 ppc 0x000b25b4
OSErr SWWhitenGWorld(GWorldPtr oldGWorld)
{
    return noErr;
}

// i386 0x000a783f ppc 0x000b25c4
OSErr SWFastWhitenGWorld(GWorldPtr pictureGWorld)
{
    UInt32 transparent;
    GWorldPtr saveGWorld;
    GDHandle saveDevice;
    Ptr baseAddr;
    long rowBytes;
    long width, height;
    long depth, bytes;
    long x, y;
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

    baseAddr = GetPixBaseAddr(pictPix);
    rowBytes = GetPixRowBytes(pictPix);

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

// i386 0x000a7a36 ppc 0x000b2834
void SWClearStickyError(void)
{
    gSWStickyError = noErr;
}

// i386 0x000a7a44 ppc 0x000b2844
OSErr SWStickyError(void)
{
    return gSWStickyError;
}

// i386 0x000a6f77 ppc 0x000b1ba4
void SWSetStickyIfError(OSErr errNum)
{
    if (errNum != noErr)
        gSWStickyError = errNum;
}

// i386 0x000a81d3 ppc 0x000b2fd0
Boolean SWHasSystem7(void)
{
    long versionNumber;
    OSErr err;

    err = Gestalt(gestaltSystemVersion, &versionNumber);

    SWSetStickyIfError(err);
    return (err == noErr) && (versionNumber >= 0x0700);
}

#define kAssertAlertID 128

// i386 0x000a7a50 ppc 0x000b2850
void SWAssertFail(char *filename, int lineNum)
{
    Str255 fileString = "\p";
    Str15 lineString;
    short n, result;
    unsigned long junkTime;

    FadeScreenIn();

    NumToString(lineNum, lineString);

    for (n = 0; filename[n] != 0; n++) {
        fileString[n + 1] = filename[n];
    }
    fileString[0] += n;

    if (gSWCleanUpCallBackP != NULL)
        (*gSWCleanUpCallBackP)();

    InitCursor();
    ParamText("\pAssertion failure! Nova will now quit. The failure occurred here:",
              fileString, lineString, "\pN/A");
    result = StopAlert(kAssertAlertID, NULL);

    if (result < 0) {
        SysBeep(1);
        Delay(15, &junkTime);
    }

    ExitToShell();
}
