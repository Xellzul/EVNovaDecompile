/* SpriteWorld's SpriteWorldUtils.c: pictures, masks and errors */
#include <stddef.h>
#include "macport.h"
#include "shipobj.h"
#include "burger.h"
#include "spriteworld.h"
#include "burgerplat.h"
#include "ce.h"
#include "render.h"

#define SW_FILE "SpriteWorldUtils.c"

#define kClear      (-1)
#define kSolid      0

// FUNCTION: EVNOVA 0x00478f20
void SWCreateRegionFromGWorldAndRectFinish(GWorldPtr tempMaskGWorld)
{
    if (tempMaskGWorld != NULL)
        DisposeGWorld(tempMaskGWorld);
}

// FUNCTION: EVNOVA 0x00478f30
OSErr SWCreateGWorldFromPictResource(SpriteWorldPtr destSpriteWorld,
                                     GWorldPtr *pictGWorldP, short pictResID
                                     , Boolean useGetPicture
                                     )
{
    OSErr err = noErr;
    PicHandle newPictH;

    if (useGetPicture)
        newPictH = GetPicture(pictResID);
    else
        newPictH = GetPictureNoGamma(pictResID);

    if (newPictH != NULL) {
        err = SWCreateGWorldFromPict(destSpriteWorld, pictGWorldP, newPictH);

        QDReleaseResource(newPictH);
    } else {
        err = resNotFound;
    }

    SWSetStickyIfError(err);
    return err;
}

// FUNCTION: EVNOVA 0x00478fa0
OSErr SWCreateGWorldFromPict(SpriteWorldPtr destSpriteWorld, GWorldPtr *pictGWorld,
                             PicHandle pictH)
{
    OSErr err;
    GWorldPtr saveGWorld;
    GDHandle saveGDevice;
    GWorldPtr tempGWorld;
    Rect pictRect;
    short depth;

    *pictGWorld = NULL;

    GetGWorld(&saveGWorld, &saveGDevice);

    depth = destSpriteWorld->pixelDepth;

    QDGetPictureBounds(pictH, &pictRect);
    OffsetRect(&pictRect, -pictRect.left, -pictRect.top);

    err = CE_NewGWorld(&tempGWorld, depth, &pictRect, 0); /* F11.03 */

    if (err == noErr) {
        *pictGWorld = tempGWorld;

        SetPort(tempGWorld);

        EraseRect(&pictRect);
        DrawPicHandle(pictH, &pictRect);
    }

    SetPort(saveGWorld);

    SWSetStickyIfError(err);
    return err;
}

// FUNCTION: EVNOVA 0x00479070
OSErr SWCreateGWorldFromCIconMask(SpriteWorldPtr destSpriteWorld,
                                  GWorldPtr *maskGWorldP, CIconHandle cIconH)
{
    GWorldPtr saveGWorld;
    Rect bounds;
    GWorldPtr tempGWorldP;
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

    err = CE_NewGWorld(&tempGWorldP, depth, &bounds, 0); /* F11.04 */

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

// FUNCTION: EVNOVA 0x004791b0
void SWInvertGWorld(GWorldPtr gWorldP)
{
    SWInvertRect(gWorldP, GetWindowPortRect(gWorldP));
}

// FUNCTION: EVNOVA 0x004791d0
void SWInvertRect(GWorldPtr gWorldP, Rect *rectP)
{
    GWorldPtr saveGWorld;
    GDHandle saveDevice;

    GetGWorld(&saveGWorld, &saveDevice);
    SetPort(gWorldP);

    InvertRect(rectP);

    SetPort(saveGWorld);
}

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
OSErr SWCreatePixelMaskFromGWorld(GWorldPtr pictureGWorld, GWorldPtr maskGWorld,
                                  Rect *rectP)
{
    return -1;
}

// FUNCTION: EVNOVA 0x00479260
OSErr SWFixImageGWorld(GWorldPtr pictureGWorld, GWorldPtr maskGWorld, Rect *rectP)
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
    OSErr err = noErr;

    pictPix = GetCWindowPixMap(pictureGWorld);
    maskPix = GetCWindowPixMap(maskGWorld);

    SW_ASSERT(GetPixDepth(pictPix) == GetPixDepth(maskPix), 1212);

    if (rectP == NULL)
        rectP = GetWindowPortRect(pictureGWorld);

    width = rectP->right - rectP->left;
    height = rectP->bottom - rectP->top;

    depth = GetPixDepth(pictPix);
    ComputePixelValues(depth);
    transparentValue = SWTransparentRGBValue;

    if (depth <= 8) {
        return noErr;
    }

    GetGWorld(&saveGWorld, &saveDevice);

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

    SetPort(saveGWorld);

    return err;
}

// FUNCTION: EVNOVA 0x004794a0
void SWClearStickyError(void)
{
    gSWStickyError = noErr;
}

// FUNCTION: EVNOVA 0x004794b0
void SWSetStickyIfError(OSErr errNum)
{
    if (errNum != noErr)
        gSWStickyError = errNum;
}

#define kAssertAlertID 128

extern "C" {
SpriteWorldPtr gSWCleanUpSpriteWorldP;               /* 0x00870d90 */
CleanUpCallBackPtr gSWCleanUpCallBackP;              /* 0x008700d0 */
}

// FUNCTION: EVNOVA 0x004794d0
void SWAssertFail(char *filename, int lineNum)
{
    Str255 fileString = "\p";
    Str15 lineString;
    short n, result;
    uint32_t junkTime;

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
    result = Alert(kAssertAlertID, NULL);

    if (result < 0) {
        SysBeep(1);
        Delay(15, &junkTime);
    }

    ExitToShell();
}
