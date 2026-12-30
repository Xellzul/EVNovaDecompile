// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* SpriteWorld's SpriteFrame.c: the pictures of a sprite */
#if !TARGET_OS_MAC && NOVA_VER <= 10006
#define SW_LINEWIN(n) \
    ((n) < 200 ? (n) - 33 : (n) < 500 ? (n) - 29 : (n) < 650 ? (n) - 215 : \
    (n) < 800 ? (n) - 211 : (n) < 810 ? (n) - 213 : (n) < 900 ? (n) - 211 : \
    (n) < 925 ? (n) - 204 : (n) < 929 ? (n) - 195 : (n) < 1000 ? (n) - 193 : \
    (n) < 1290 ? (n) - 460 : (n) < 1300 ? (n) - 447 : (n) < 1350 ? (n) - 446 : \
    (n) < 1400 ? (n) - 467 : (n) < 1500 ? (n) - 395 : (n) - 418)
#elif NOVA_VER <= 10009
#define SW_LINEWIN(n) ((n) < 100 ? (n) : (n) - 4)
#endif
#include <stddef.h>
#include "macport.h"
#include "shipobj.h"
#include "burger.h"
#include "spriteworld.h"
#include "cefix.h"
#include "render.h"

#ifndef SW_FILE
#define SW_FILE "SpriteFrame.c"
#endif

// FUNCTION: EVNOVA 0x00476400
// MAC: _SWCreateFrame i386 0x000ad556 ppc 0x000b8a00
SW_FUNC OSErr SWCreateFrame(GDHandle theGDH, FramePtr *newFrameP, Rect *frameRect,
                    short depth, unsigned char createGWorld)
{
    OSErr err = noErr;
    GWorldPtr frameGWorld;
    FramePtr tempFrameP;
    int32_t numScanLines;

#if TARGET_OS_MAC
    SW_ASSERT(theGDH != NULL, 64);
#endif
    SW_ASSERT(frameRect->top >= 0 && frameRect->left >= 0 &&
              frameRect->right > frameRect->left && frameRect->bottom > frameRect->top, SW_LINES(72, 66));

    *newFrameP = NULL;

    numScanLines = frameRect->bottom - frameRect->top;

#if NOVA_VER <= 10010
    tempFrameP = (FramePtr)AllocAPointerClear(sizeof(SWFrameRec) +
            (sizeof(uint32_t) * (numScanLines + 1)));
#else
    tempFrameP = (FramePtr)AllocAPointerClear(sizeof(SWFrameRec) +
            (sizeof(uint32_t) * numScanLines));
#endif

    if (tempFrameP != NULL) {
        tempFrameP->frameRect = *frameRect;
        tempFrameP->frameDepth = depth;
#if NOVA_VER > 10009 /* BUG: 1.0.9 leaves pixelShift 0 on an RLE frame, whose collision test then compares pixels with bytes */
        tempFrameP->pixelShift = depth >> 4;
#endif
        tempFrameP->numScanLines = numScanLines;
        SW_SET_RECT(tempFrameP->collisionInset, 0, 0, 0, 0);
        tempFrameP->usesCollisionInset = false;
        tempFrameP->rleDataH = NULL;

        if (createGWorld) {
#if TARGET_OS_MAC
            if (useLegacyRenderingPipeline) {
                if (SWGetPixBitDepth((**theGDH).gdPMap) == depth)
                    err = (NewGWorld)(&frameGWorld, depth, frameRect, NULL, theGDH, noNewDevice);
                else
                    err = (NewGWorld)(&frameGWorld, depth, frameRect, NULL, NULL, 0);
            } else {
                err = (NewGWorld)(&frameGWorld, 16, frameRect, NULL, NULL, kNativeEndianPixMap);
            }
#else
#ifdef CEFIX /* F11.02 */
            err = CE_NewGWorld(&frameGWorld, depth, frameRect, theGDH);
#else
            err = NewGWorld(&frameGWorld, depth, frameRect, theGDH);
#endif
#endif

            if (err == noErr) {
                tempFrameP->framePort = frameGWorld;
#if TARGET_OS_MAC || NOVA_VER > 10006
                tempFrameP->frameDevice = GetGWorldDevice(frameGWorld);
#endif
                tempFrameP->framePixHndl = GetGWorldPixMap(frameGWorld);

                SWInitializeFrame(tempFrameP);
            }
        } else {
            tempFrameP->framePort = NULL;
#if TARGET_OS_MAC || NOVA_VER > 10006
            tempFrameP->frameDevice = NULL;
#endif
            tempFrameP->framePixHndl = NULL;
            err = noErr;
        }

        if (err == noErr) {
            tempFrameP->hotSpotH = 0;
            tempFrameP->hotSpotV = 0;
            tempFrameP->tileMaskIsSolid = false;
            tempFrameP->sharesGWorld = false;
            tempFrameP->isFrameLocked = false;
            tempFrameP->isWindowFrame = false;
            tempFrameP->interlacingIsOn = false;
            tempFrameP->skipOddLines = true;

            tempFrameP->rleDataH = NULL;
            tempFrameP->rleTokenStart = NULL;
#if SW_68K
            tempFrameP->pixCodeH = NULL;
            tempFrameP->frameBlitterP = NULL;
#endif

            tempFrameP->useCount = 0;

            *newFrameP = tempFrameP;
        }
    }
#if TARGET_OS_MAC
    else {
        err = MemError();
    }
#elif NOVA_VER > 10006
    else {
        err = memFullErr;
    }
#endif

    if (err != noErr) {
        if (tempFrameP != NULL) {
            if (tempFrameP->framePort != NULL)
                DisposeGWorld(tempFrameP->framePort);
            DeallocAPointer(tempFrameP);
        }
    }

    SWSetStickyIfError(err);
    return err;
}

// FUNCTION: EVNOVA 0x004765d0
// MAC: _SWCreateWindowFrame i386 0x000ad32f ppc 0x000b877c
SW_FUNC OSErr SWCreateWindowFrame(CWindowPtr srcWindowP, FramePtr *newFrameP,
                          Rect *frameRect, short maxHeight)
{
    OSErr err = noErr;
    FramePtr tempFrameP = NULL;
    int32_t numScanLines;

    SW_ASSERT(frameRect->top >= 0 && frameRect->left >= 0, SW_LINES(190, 183));
    SW_ASSERT(frameRect->right > frameRect->left && frameRect->bottom > frameRect->top, SW_LINES(191, 184));

    *newFrameP = NULL;

    numScanLines = (GetCWindowPortRect((WindowRef)srcWindowP)->bottom -
                    GetCWindowPortRect((WindowRef)srcWindowP)->top);
    numScanLines = SW_MAX(numScanLines, maxHeight);

    frameRect->top = SW_MAX(frameRect->top, GetCWindowPortRect((WindowRef)srcWindowP)->top);
    frameRect->left = SW_MAX(frameRect->left, GetCWindowPortRect((WindowRef)srcWindowP)->left);
    frameRect->bottom = SW_MIN(frameRect->bottom, GetCWindowPortRect((WindowRef)srcWindowP)->bottom);
    frameRect->right = SW_MIN(frameRect->right, GetCWindowPortRect((WindowRef)srcWindowP)->right);

    tempFrameP = (FramePtr)AllocAPointerClear(sizeof(SWFrameRec) +
            (sizeof(uint32_t) * numScanLines));

    if (tempFrameP != NULL) {
        tempFrameP->framePort = GetWindowPort(srcWindowP);
#if TARGET_OS_MAC || NOVA_VER > 10006
        tempFrameP->frameDevice = GetMainDevice();
#endif
#if TARGET_OS_MAC
        tempFrameP->framePixHndl = (PixMapHandle)GetCWindowPixMap((WindowRef)srcWindowP);
#else
        tempFrameP->framePixHndl = GetWindowPixMap(srcWindowP);
#endif
#if TARGET_OS_MAC || NOVA_VER > 10006
        if (tempFrameP->framePixHndl == NULL)
            tempFrameP->framePixHndl = GetGWorldPixMap(GetWindowPort(srcWindowP));
#endif
#if !TARGET_OS_MAC
        tempFrameP->frameDepth = GetPixDepth(tempFrameP->framePixHndl);
        tempFrameP->frameRect = *frameRect;
#elif !TARGET_API_MAC_CARBON
        tempFrameP->frameDepth = (**srcWindowP->portPixMap).pixelSize;
        tempFrameP->frameRect = *frameRect;
#else
        if (useLegacyRenderingPipeline)
            tempFrameP->frameDepth = (**GetCWindowPixMap(srcWindowP)).pixelSize;
        else
            tempFrameP->frameDepth = 16;
        tempFrameP->frameRect = *frameRect;
        OffsetRect(&tempFrameP->frameRect, -tempFrameP->frameRect.left, -tempFrameP->frameRect.top);
#endif
        tempFrameP->numScanLines = numScanLines;
        tempFrameP->sharesGWorld = false;
        tempFrameP->isWindowFrame = true;
        tempFrameP->isFrameLocked = false;
        tempFrameP->interlacingIsOn = false;
        tempFrameP->skipOddLines = true;

        SWInitializeFrame(tempFrameP);

        *newFrameP = tempFrameP;
    }
#if TARGET_OS_MAC
    else {
        err = MemError();
    }
#elif NOVA_VER > 10006
    else {
        err = memFullErr;
    }
#endif

    if (err != noErr) {
        if (tempFrameP != NULL) {
            DeallocAPointer(tempFrameP);
        }
    }

    SWSetStickyIfError(err);
    return err;
}

// FUNCTION: EVNOVA 0x00476800
// MAC: _SWCreateFrameFromCicnResource i386 0x000add00 ppc 0x000b91f4
SW_FUNC OSErr SWCreateFrameFromCicnResource(SpriteWorldPtr destSpriteWorld,
                                    FramePtr *newFrameP, short iconResID,
                                    MaskType maskType)
{
    OSErr err;
    GWorldPtr saveGWorld;
    GDHandle saveGDH;
    FramePtr tempFrameP;
    CIconHandle cIconH;
#if TARGET_OS_MAC
    GDHandle theGDH;
    RgnHandle maskRgn;
#endif
    Rect frameRect;

    *newFrameP = NULL;
    tempFrameP = NULL;

    SW_ASSERT(destSpriteWorld != NULL, SW_LINES(288, 278));

    GetGWorld(&saveGWorld, &saveGDH);

    cIconH = GetCIcon(iconResID);

    if (cIconH != NULL) {
#if TARGET_OS_MAC
        HNoPurge((Handle)cIconH);
        frameRect = (**cIconH).iconPMap.bounds;

        theGDH = destSpriteWorld->mainSWGDH;

        err = SWCreateFrame(theGDH, &tempFrameP, &frameRect,
#else
        QDGetCIconBounds(cIconH, &frameRect);

#if NOVA_VER <= 10006
        err = SWCreateFrame(NULL, &tempFrameP, &frameRect,
#else
        err = SWCreateFrame(destSpriteWorld->mainSWGDH, &tempFrameP, &frameRect,
#endif
#endif
                destSpriteWorld->pixelDepth, kCreateGWorld);
    } else {
#if TARGET_OS_MAC
        err = MemError();
        if (err == noErr)
#endif
            err = resNotFound;
    }

    if (err == noErr) {
#if TARGET_OS_MAC
        LockPixels(tempFrameP->framePixHndl);
#endif
        SetGWorld(tempFrameP->framePort, NULL);
        EraseRect(&frameRect);
        PlotCIcon(&frameRect, cIconH);
#if TARGET_OS_MAC
        UnlockPixels(tempFrameP->framePixHndl);

        if ((maskType & kRegionMask) != 0) {
            err = SWCreateRegionFromCIconMask(&maskRgn, cIconH);

            if (err == noErr) {
                SWSetFrameMaskRgn(tempFrameP, maskRgn);
            }
        }
#endif
    }

    if (err == noErr) {
        if ((maskType & kPixelMask) != 0) {
            err = SWCreateGWorldFromCIconMask(destSpriteWorld, &tempFrameP->maskPort, cIconH);

            if (err == noErr) {
#if TARGET_OS_MAC || NOVA_VER > 10006
                tempFrameP->maskDevice = GetGWorldDevice(tempFrameP->maskPort);
#endif
                tempFrameP->maskPixHndl = GetGWorldPixMap(tempFrameP->maskPort);

                SWFixImageGWorld(tempFrameP->framePort, tempFrameP->maskPort, NULL);
            }

            if (err == noErr && destSpriteWorld->pixelDepth <= 8) {
                SWInvertGWorld(tempFrameP->maskPort);
            }
        }
    }

    if (cIconH != NULL) {
        DisposeCIcon(cIconH);
    }

    if (err == noErr) {
        *newFrameP = tempFrameP;
    }

    if (err != noErr) {
        if (tempFrameP != NULL) {
            SWDisposeFrame(&tempFrameP);
        }
    }

    SetGWorld(saveGWorld, NULL);

    SWSetStickyIfError(err);
    return err;
}

#if TARGET_OS_MAC
// MAC: _SWCreateFrameFromPictResource i386 0x000ad9dc ppc 0x000b8edc
SW_FUNC OSErr SWCreateFrameFromPictResource(SpriteWorldPtr destSpriteWorldP, FramePtr *newFrameP,
                                    short pictResID, short maskResID, MaskType maskType)
{
    OSErr err;
    GWorldPtr saveGWorld, tempMaskGWorldP;
    GDHandle saveGDH;
    GDHandle theGDH;
    PicHandle spritePictH;
    FramePtr tempFrameP;
    RgnHandle maskRgn;
    Rect frameRect;
    Boolean needToInvertMask;

    SW_ASSERT(destSpriteWorldP != NULL, 395);

    tempFrameP = NULL;
    *newFrameP = NULL;
    tempMaskGWorldP = NULL;
    needToInvertMask = true;

    GetGWorld(&saveGWorld, &saveGDH);

    spritePictH = GetPicture(pictResID);

    if (spritePictH != NULL) {
        frameRect = (**spritePictH).picFrame;
        OffsetRect(&frameRect, -frameRect.left, -frameRect.top);

        if (useLegacyRenderingPipeline)
            theGDH = destSpriteWorldP->mainSWGDH;

        err = SWCreateFrame(theGDH, &tempFrameP, &frameRect, destSpriteWorldP->pixelDepth, kCreateGWorld);

        if (err == noErr) {
            LockPixels(tempFrameP->framePixHndl);
            SetGWorld(tempFrameP->framePort, NULL);
            EraseRect(&frameRect);
            DrawPicture(spritePictH, &frameRect);
            UnlockPixels(tempFrameP->framePixHndl);
            ReleaseResource((Handle)spritePictH);
        }

        if (err == noErr && maskType != kNoMask) {
            err = SWCreateGWorldFromPictResource(destSpriteWorldP, &tempMaskGWorldP, maskResID);

            if (err == noErr) {
                if (pictResID == maskResID && tempMaskGWorldP != NULL) {
                    err = SWCreatePixelMaskFromGWorld(tempFrameP->framePort, tempMaskGWorldP, NULL);
                    needToInvertMask = false;

                    if (destSpriteWorldP->pixelDepth <= 8 && (maskType & kRegionMask) != 0) {
                        SWInvertGWorld(tempMaskGWorldP);
                        needToInvertMask = true;
                    }
                } else if ((maskType & kPixelMask) != 0) {
                    SWFixImageGWorld(tempFrameP->framePort, tempMaskGWorldP, NULL);
                }
            }
        }

        if (((maskType & kRegionMask) != 0) && (err == noErr)) {
            err = SWCreateRegionFromGWorldAndRect(&maskRgn,
                    tempMaskGWorldP, &tempFrameP->frameRect);

            if (err == noErr) {
                SWSetFrameMaskRgn(tempFrameP, maskRgn);
            }
        }

        if (err == noErr) {
            if ((maskType & kPixelMask) != 0) {
                if (destSpriteWorldP->pixelDepth <= 8 && needToInvertMask) {
                    SWInvertGWorld(tempMaskGWorldP);
                }
            } else {
                if (tempMaskGWorldP != NULL) {
                    DisposeGWorld(tempMaskGWorldP);
                    tempMaskGWorldP = NULL;
                }
            }

            if (tempMaskGWorldP != NULL) {
                tempFrameP->maskPort = tempMaskGWorldP;
                tempFrameP->maskDevice = GetGWorldDevice(tempFrameP->maskPort);
                tempFrameP->maskPixHndl = GetGWorldPixMap(tempFrameP->maskPort);
            } else {
                tempFrameP->maskPort = NULL;
                tempFrameP->maskDevice = NULL;
                tempFrameP->maskPixHndl = NULL;
            }
        }

        if (err == noErr) {
            *newFrameP = tempFrameP;
        } else {
            if (tempFrameP != NULL) {
                SWDisposeFrame(&tempFrameP);
            }
        }
    } else {
        err = MemError();
        if (err == noErr)
            err = resNotFound;
    }

    SetGWorld(saveGWorld, NULL);

    SWSetStickyIfError(err);
    return err;
}

// MAC: _SWCreateFrameFromGWorldAndRect i386 0x000aebdd ppc 0x000ba140
SW_FUNC OSErr SWCreateFrameFromGWorldAndRect(FramePtr *newFrameP, GWorldPtr pictGWorld,
                                     GWorldPtr maskGWorld, Rect *frameRect, MaskType maskType)
{
    OSErr err;
    GWorldPtr tempMaskGWorld;

    err = SWCreateFrameFromGWorldAndRectStart(&tempMaskGWorld,
            frameRect->right - frameRect->left, frameRect->bottom - frameRect->top, maskType);

    if (err == noErr) {
        err = SWCreateFrameFromGWorldAndRectPartial(newFrameP, pictGWorld, maskGWorld,
                tempMaskGWorld, frameRect, maskType);

        SWCreateFrameFromGWorldAndRectFinish(tempMaskGWorld);
    }

    SWSetStickyIfError(err);
    return err;
}
#endif

// FUNCTION: EVNOVA 0x004769d0
// MAC: _SWCreateFrameFromGWorldAndRectStart i386 0x000ad091 ppc 0x000b8454
SW_FUNC OSErr SWCreateFrameFromGWorldAndRectStart(GWorldPtr *tempMaskGWorld, short maxWidth,
                                          short maxHeight, MaskType maskType)
{
    OSErr err = noErr;

    *tempMaskGWorld = NULL;
#if TARGET_OS_MAC
    if ((maskType & kRegionMask) != 0) {
        err = SWCreateRegionFromGWorldAndRectStart(tempMaskGWorld, maxWidth, maxHeight);
    }
#endif
    return err;
}

// FUNCTION: EVNOVA 0x004769e0
// MAC: _SWCreateFrameFromGWorldAndRectFinish i386 0x000ad0ce ppc 0x000b8490
SW_FUNC void SWCreateFrameFromGWorldAndRectFinish(GWorldPtr tempMaskGWorld)
{
    SWCreateRegionFromGWorldAndRectFinish(tempMaskGWorld);
}

// FUNCTION: EVNOVA 0x004769f0
// MAC: _SWCreateFrameFromGWorldAndRectPartial i386 0x000ad7f1 ppc 0x000b8cc4
SW_FUNC OSErr SWCreateFrameFromGWorldAndRectPartial(FramePtr *newFrameP,
        GWorldPtr pictGWorld, GWorldPtr maskGWorld, GWorldPtr tempMaskGWorld,
        Rect *frameRect, MaskType maskType)
{
    OSErr err = noErr;
    short depth;
    int32_t numScanLines;
    FramePtr tempFrameP;
#if TARGET_OS_MAC
    RgnHandle maskRgn;
#endif

    SW_ASSERT(pictGWorld != NULL, SW_LINES(631, 607));
    SW_ASSERT(frameRect->top >= 0 && frameRect->left >= 0 &&
              frameRect->right > frameRect->left && frameRect->bottom > frameRect->top, SW_LINES(633, 609));

    tempFrameP = NULL;
    *newFrameP = NULL;

    numScanLines = frameRect->bottom - frameRect->top;
    depth = SWGetPixBitDepth(GetGWorldPixMap(pictGWorld));

    tempFrameP = (FramePtr)AllocAPointerClear(sizeof(SWFrameRec) +
            (sizeof(uint32_t) * (numScanLines + 1)));

    if (tempFrameP != NULL) {
        tempFrameP->framePort = pictGWorld;
#if TARGET_OS_MAC || NOVA_VER > 10006
        tempFrameP->frameDevice = GetGWorldDevice(pictGWorld);
#endif
        tempFrameP->framePixHndl = GetGWorldPixMap(pictGWorld);
        tempFrameP->frameDepth = depth;

        if ((maskType & kPixelMask) != 0) {
            SW_ASSERT(maskGWorld != NULL, SW_LINES(654, 630));
            tempFrameP->maskPort = maskGWorld;
#if TARGET_OS_MAC || NOVA_VER > 10006
            tempFrameP->maskDevice = GetGWorldDevice(maskGWorld);
#endif
            tempFrameP->maskPixHndl = GetGWorldPixMap(maskGWorld);
        }

        tempFrameP->frameRect = *frameRect;
        tempFrameP->sharesGWorld = true;
        tempFrameP->isWindowFrame = false;
        tempFrameP->numScanLines = numScanLines;

        tempFrameP->useCount = 0;

        SWInitializeFrame(tempFrameP);
    }
#if TARGET_OS_MAC
    else {
        err = MemError();
    }
#elif NOVA_VER > 10006
    else {
        err = memFullErr;
    }
#endif

    if (err == noErr) {
#if TARGET_OS_MAC
        if (((maskType & kRegionMask) != 0) && (err == noErr)) {
            SW_ASSERT(maskGWorld != NULL, 659);

            err = SWCreateRegionFromGWorldAndRectPartial(&maskRgn, maskGWorld,
                    tempMaskGWorld, frameRect);

            if (err == noErr) {
                SWSetFrameMaskRgn(tempFrameP, maskRgn);
            }
        }
#endif

        if (err == noErr) {
            *newFrameP = tempFrameP;
        } else {
            if (tempFrameP != NULL) {
                SWDisposeFrame(&tempFrameP);
            }
        }
    }

    SWSetStickyIfError(err);
    return err;
}

// FUNCTION: EVNOVA 0x00476bd0
// MAC: _SWDisposeFrame i386 0x000ad0d7 ppc 0x000b8494
SW_FUNC Boolean SWDisposeFrame(FramePtr *oldFramePP)
{
    Boolean frameDisposed;
    FramePtr oldFrameP = *oldFramePP;

    frameDisposed = false;
    if (oldFrameP != NULL) {
        if (oldFrameP->isWindowFrame)
            return false;

        if (oldFrameP->useCount > 1) {
            oldFrameP->useCount--;
        } else {
            frameDisposed = true;
            if (oldFrameP->framePort != NULL) {
                if (!oldFrameP->sharesGWorld)
                    DisposeGWorld(oldFrameP->framePort);
                oldFrameP->framePort = NULL;
#if TARGET_OS_MAC || NOVA_VER > 10006
                oldFrameP->frameDevice = NULL;
#endif
                oldFrameP->framePixHndl = NULL;
            }

#if TARGET_OS_MAC
            if (oldFrameP->maskRgn != NULL) {
                DisposeRgn(oldFrameP->maskRgn);
                oldFrameP->maskRgn = NULL;
            }

#endif
            if (oldFrameP->maskPort != NULL) {
                if (!oldFrameP->sharesGWorld)
                    DisposeGWorld(oldFrameP->maskPort);
                oldFrameP->maskPort = NULL;
#if TARGET_OS_MAC || NOVA_VER > 10006
                oldFrameP->maskDevice = NULL;
#endif
                oldFrameP->maskPixHndl = NULL;
            }

#if SW_68K
            if (oldFrameP->pixCodeH != NULL) {
                DisposeHandle(oldFrameP->pixCodeH);
                oldFrameP->pixCodeH = NULL;
                oldFrameP->frameBlitterP = NULL;
            }

#endif
            DeallocAPointer(oldFrameP);
            *oldFramePP = NULL;
        }
    }

    return frameDisposed;
}

// FUNCTION: EVNOVA 0x00476c70
// MAC: _SWDisposeWindowFrame i386 0x000ad197 ppc 0x000b8574
SW_FUNC void SWDisposeWindowFrame(FramePtr *oldFramePP)
{
    FramePtr oldFrameP = *oldFramePP;

    if (oldFrameP != NULL) {
        SW_ASSERT(oldFrameP->isWindowFrame, SW_LINES(802, 770));

        DeallocAPointer(oldFrameP);
        *oldFramePP = NULL;
    }
}

// FUNCTION: EVNOVA 0x00476cb0
// MAC: _SWSetPortToFrame i386 0x000ad1dc ppc 0x000b85dc
SW_FUNC void SWSetPortToFrame(FramePtr dstFrameP)
{
    SW_ASSERT(dstFrameP != NULL, SW_LINES(818, 786));
    SW_ASSERT(dstFrameP->framePort != NULL, SW_LINES(819, 787));
    SW_ASSERT(dstFrameP->isFrameLocked, SW_LINES(820, 788));

    SW_SET_GWORLD(dstFrameP->framePort, dstFrameP->frameDevice);
}

#if TARGET_OS_MAC
// MAC: _SWAlignFrameToWindow i386 0x000ae7ec ppc 0x000b9ccc
SW_FUNC Boolean SWAlignFrameToWindow(FramePtr dstFrameP, FramePtr windowFrameP)
{
    Rect globalRect;
    GWorldPtr newGWorld;
    GWorldFlags flags;
    Boolean wasLocked;
    GWorldPtr oldGWorld;
    GDHandle oldDevice;
    Boolean wasCurrent;
    OSErr err;
    Boolean redraw = false;

    SW_ASSERT(windowFrameP != NULL, 815);
    SW_ASSERT(windowFrameP->isWindowFrame, 816);
    SW_ASSERT(dstFrameP != NULL, 817);
    SW_ASSERT(!dstFrameP->isWindowFrame, 818);

    if (dstFrameP->framePort != NULL &&
            windowFrameP->framePort != NULL &&
            dstFrameP->frameDepth == windowFrameP->frameDepth) {
        GetGWorld(&oldGWorld, &oldDevice);
        newGWorld = dstFrameP->framePort;

        wasCurrent = (newGWorld == oldGWorld);
        SetPort((GrafPtr)windowFrameP->framePort);

        globalRect = *GetCPortPortRect(dstFrameP->framePort);
        LocalToGlobal(&topLeft(globalRect));
        LocalToGlobal(&botRight(globalRect));

        wasLocked = dstFrameP->isFrameLocked;
        if (wasLocked)
            SWUnlockFrame(dstFrameP);

        flags = UpdateGWorld(&newGWorld, 0, &globalRect,
                             NULL, NULL, 0);

        if (!(flags & gwFlagErr)) {
            dstFrameP->framePort = newGWorld;
            dstFrameP->framePixHndl = GetGWorldPixMap(newGWorld);
            dstFrameP->frameDevice = GetGWorldDevice(newGWorld);

            SetPort((GrafPtr)newGWorld);
            SetOrigin(0, 0);

            if (flags & (reallocPix | newDepth | newRowBytes)) {
                SWInitializeFrame(dstFrameP);
            }
            if (flags & (reallocPix | newDepth | mapPix)) {
                redraw = true;
            }
        } else
            err = flags;

        if (wasLocked)
            SWLockFrame(dstFrameP);

        if (wasCurrent)
            SWSetPortToFrame(dstFrameP);
        else SW_SET_GWORLD(oldGWorld, oldDevice);
    }

    return redraw;
}
#endif

// FUNCTION: EVNOVA 0x00476d10
// MAC: _SWInitializeFrame i386 0x000ad25d ppc 0x000b8678
SW_FUNC void SWInitializeFrame(FramePtr tempFrameP)
{
    int32_t curScanLine;
    int32_t rowOffset;
    short depth;
    PixMapHandle pixmap;

    SW_ASSERT(tempFrameP != NULL, SW_LINES(920, 891));
    if (tempFrameP->framePixHndl == NULL) {
        if (tempFrameP->framePort != NULL)
            tempFrameP->framePixHndl = GetPortPixMap(tempFrameP->framePort);
    }
    SW_ASSERT(tempFrameP->framePixHndl != NULL, SW_LINES(928, 899));
    SW_ASSERT(tempFrameP->frameDepth != 0, SW_LINES(929, 900));

    pixmap = tempFrameP->framePixHndl;
    depth = tempFrameP->frameDepth;

    tempFrameP->frameRowBytes = SWGetPixRowBytes(pixmap);

    tempFrameP->rightAlignFactor = (32 / depth) - 1;
    tempFrameP->leftAlignFactor = ~(tempFrameP->rightAlignFactor);

    tempFrameP->pixelShift = depth >> 4;

    tempFrameP->scanLinePtrArray = (uint32_t *)(tempFrameP + 1);

    rowOffset = tempFrameP->frameRect.top * tempFrameP->frameRowBytes;
    for (curScanLine = 0; curScanLine < tempFrameP->numScanLines; curScanLine++) {
        tempFrameP->scanLinePtrArray[curScanLine] = rowOffset;
        rowOffset += tempFrameP->frameRowBytes;
    }
}

#if TARGET_OS_MAC
// MAC: _SWSetFrameMaskRgn i386 0x000ad77f ppc 0x000b8c34
SW_FUNC void SWSetFrameMaskRgn(FramePtr srcFrameP, RgnHandle maskRgn)
{
    SW_ASSERT(srcFrameP != NULL, 947);
    SW_ASSERT(maskRgn != NULL, 948);

    if (maskRgn != NULL) {
        srcFrameP->maskRgn = maskRgn;

        srcFrameP->offsetPoint.h = GetRgnBBox(maskRgn)->left;
        srcFrameP->offsetPoint.v = GetRgnBBox(maskRgn)->top;
    }
}

// MAC: _SWSetFrameHotSpot i386 0x000adf1a ppc 0x000b93f8
SW_FUNC void SWSetFrameHotSpot(FramePtr srcFrameP, short hotSpotH, short hotSpotV)
{
    SW_ASSERT(srcFrameP != NULL, 969);

    srcFrameP->hotSpotH = hotSpotH;
    srcFrameP->hotSpotV = hotSpotV;
}

// MAC: _SWSetFrameCollisionInset i386 0x000adf5d ppc 0x000b9448
SW_FUNC void SWSetFrameCollisionInset(FramePtr srcFrameP, short leftInset, short topInset,
                              short rightInset, short bottomInset)
{
    SW_ASSERT(srcFrameP != NULL, 987);

    if (leftInset == 0 && topInset == 0 && rightInset == 0 && bottomInset == 0)
        srcFrameP->usesCollisionInset = false;
    else
        srcFrameP->usesCollisionInset = true;

    srcFrameP->collisionInset.left = leftInset;
    srcFrameP->collisionInset.top = topInset;
    srcFrameP->collisionInset.right = rightInset;
    srcFrameP->collisionInset.bottom = bottomInset;
}

// MAC: _SWSetFrameInterlacingMode i386 0x000adff0 ppc 0x000b94e0
SW_FUNC void SWSetFrameInterlacingMode(FramePtr dstFrameP, Boolean skipEveryOtherLine,
                               Boolean skipOddLines)
{
    SW_ASSERT(dstFrameP != NULL, 1007);

    dstFrameP->interlacingIsOn = skipEveryOtherLine;
    dstFrameP->skipOddLines = skipOddLines;
}

// MAC: _SWCopyFrame i386 0x000ae035 ppc 0x000b9530
SW_FUNC OSErr SWCopyFrame(SpriteWorldPtr destSpriteWorldP, FramePtr oldFrameP, FramePtr *newFrameP,
                  Boolean copyMasks)
{
    OSErr err;
    GWorldPtr saveGWorld;
    GDHandle saveGDH;
    GDHandle theGDH;
    GWorldFlags pixelState;
    short depth;
    FramePtr tempFrameP;
    Rect frameRect;

    SW_ASSERT(newFrameP != NULL, 1033);
    SW_ASSERT(oldFrameP != NULL, 1034);
    SW_ASSERT(oldFrameP->framePort != NULL, 1035);
    SW_ASSERT(destSpriteWorldP != NULL, 1036);

    *newFrameP = NULL;
    tempFrameP = NULL;
    depth = destSpriteWorldP->pixelDepth;
    if (useLegacyRenderingPipeline)
        theGDH = destSpriteWorldP->mainSWGDH;

    GetGWorld(&saveGWorld, &saveGDH);

    frameRect = oldFrameP->frameRect;
    OffsetRect(&frameRect, -frameRect.left, -frameRect.top);

    err = SWCreateFrame(theGDH, &tempFrameP, &frameRect, depth, kCreateGWorld);

    if (err == noErr) {
        pixelState = GetPixelsState(oldFrameP->framePixHndl);
        LockPixels(GetGWorldPixMap(oldFrameP->framePort));
        LockPixels(GetGWorldPixMap(tempFrameP->framePort));
        SetGWorld(oldFrameP->framePort, NULL);
        ForeColor(blackColor);
        BackColor(whiteColor);
        SetGWorld(tempFrameP->framePort, NULL);

        CopyBits((BitMap *)*GetGWorldPixMap(oldFrameP->framePort),
                 (BitMap *)*GetGWorldPixMap(tempFrameP->framePort),
                 &oldFrameP->frameRect,
                 &frameRect,
                 srcCopy,
                 NULL);

        SetPixelsState(GetPortPixMap(oldFrameP->framePort), pixelState);

        UnlockPixels(GetGWorldPixMap(tempFrameP->framePort));
    }

    if ((oldFrameP->maskRgn != NULL) && (err == noErr)) {
        tempFrameP->maskRgn = NewRgn();

        if (tempFrameP->maskRgn == NULL)
            err = MemError();
        else if (copyMasks)
            CopyRgn(oldFrameP->maskRgn, tempFrameP->maskRgn);
    }

    if ((oldFrameP->maskPort != NULL) && (err == noErr)) {
        if (useLegacyRenderingPipeline) {
            if (SWGetPixBitDepth((**theGDH).gdPMap) == depth)
                err = (NewGWorld)(&tempFrameP->maskPort, depth, &frameRect, NULL, theGDH, noNewDevice);
            else
                err = (NewGWorld)(&tempFrameP->maskPort, depth, &frameRect, NULL, NULL, 0);
        } else {
            err = (NewGWorld)(&tempFrameP->maskPort, 16, &frameRect, NULL, NULL, kNativeEndianPixMap);
        }

        if ((err == noErr) && (copyMasks)) {
            tempFrameP->maskDevice = GetGWorldDevice(tempFrameP->maskPort);
            tempFrameP->maskPixHndl = GetGWorldPixMap(tempFrameP->maskPort);

            pixelState = GetPixelsState(oldFrameP->maskPixHndl);
            LockPixels(oldFrameP->maskPixHndl);
            LockPixels(tempFrameP->maskPixHndl);
            SetGWorld(oldFrameP->maskPort, NULL);
            ForeColor(blackColor);
            BackColor(whiteColor);
            SetGWorld(tempFrameP->maskPort, NULL);

            CopyBits((BitMap *)*oldFrameP->maskPixHndl,
                     (BitMap *)*tempFrameP->maskPixHndl,
                     &oldFrameP->frameRect,
                     &frameRect,
                     srcCopy,
                     NULL);

            SetPixelsState(oldFrameP->maskPixHndl, pixelState);

            UnlockPixels(tempFrameP->maskPixHndl);
        }
    }

    if (err == noErr) {
        *newFrameP = tempFrameP;
    } else {
        if (tempFrameP != NULL) {
            SWDisposeFrame(&tempFrameP);
        }
    }

    SetGWorld(saveGWorld, NULL);

    SWSetStickyIfError(err);
    return err;
}

// MAC: _SWUpdateFrameMasks i386 0x000ae65a ppc 0x000b9b38
SW_FUNC OSErr SWUpdateFrameMasks(FramePtr srcFrameP)
{
    RGBColor oldTransparentColor, myBlackColor;
    Boolean frameWasUnlocked = false;
    short depth;
    OSErr err = noErr;

    SW_ASSERT(srcFrameP != NULL, 1163);

    if (!srcFrameP->isFrameLocked) {
        SWLockFrame(srcFrameP);
        frameWasUnlocked = true;
    }

    depth = srcFrameP->frameDepth;

    if (srcFrameP->maskPort != NULL) {
        SW_ASSERT(srcFrameP->framePort != NULL, 1176);

        if (depth > 8) {
            oldTransparentColor = gSWTransparentColor;
            myBlackColor.red = myBlackColor.green = myBlackColor.blue = 0;
            SWSetTransparentColor(&myBlackColor);
        }

        SWCreatePixelMaskFromGWorld(srcFrameP->framePort, srcFrameP->maskPort, &srcFrameP->frameRect);

        if (depth > 8)
            SWSetTransparentColor(&oldTransparentColor);

        if (srcFrameP->maskRgn != NULL) {
            DisposeRgn(srcFrameP->maskRgn);

            if (depth <= 8)
                SWInvertRect(srcFrameP->maskPort, &srcFrameP->frameRect);

            err = SWCreateRegionFromGWorldAndRect(&srcFrameP->maskRgn,
                    srcFrameP->maskPort, &srcFrameP->frameRect);

            if (err == noErr)
                SWSetFrameMaskRgn(srcFrameP, srcFrameP->maskRgn);

            if (depth <= 8)
                SWInvertRect(srcFrameP->maskPort, &srcFrameP->frameRect);
        }
    } else if (srcFrameP->maskRgn != NULL) {
        err = SWCreateRegionMaskFromGWorld(srcFrameP->framePort,
                &srcFrameP->frameRect, srcFrameP->maskRgn);

        if (err == noErr)
            SWSetFrameMaskRgn(srcFrameP, srcFrameP->maskRgn);
    }

    if (frameWasUnlocked)
        SWUnlockFrame(srcFrameP);

    SWSetStickyIfError(err);
    return err;
}
#endif

// FUNCTION: EVNOVA 0x00476e10
// MAC: _SWLockFrame i386 0x000ae467 ppc 0x000b98ec
SW_FUNC void SWLockFrame(FramePtr srcFrameP)
{
    PixMapHandle pixMapH;
#if TARGET_OS_MAC
    int32_t offsetX, offsetY;
#endif

    if (srcFrameP == NULL)
        return;
    SW_ASSERT(srcFrameP != NULL, SW_LINES(1278, 1251));

    if (srcFrameP->isWindowFrame)
        return;
    SW_ASSERT(!srcFrameP->isWindowFrame, SW_LINES(1283, 1256));

    if (!srcFrameP->isFrameLocked) {
        srcFrameP->isFrameLocked = true;

        if (srcFrameP->framePort != NULL) {
            SW_ASSERT(srcFrameP->framePixHndl != NULL, SW_LINES(1291, 1264));

            pixMapH = srcFrameP->framePixHndl;
#if TARGET_OS_MAC
            LockPixels(pixMapH);
            HLockHi((Handle)pixMapH);
            srcFrameP->framePix = (PixMapPtr)StripAddress(*pixMapH);
#elif NOVA_VER > 10006
            srcFrameP->framePix = pixMapH;
#endif

            srcFrameP->frameBaseAddr = SWGetPixBaseAddr(pixMapH);
            srcFrameP->frameRowBytes = SWGetPixRowBytes(pixMapH);
            srcFrameP->frameDepth = SWGetPixBitDepth(pixMapH);

#if TARGET_OS_MAC
            offsetX = -(**pixMapH).bounds.left;
            offsetY = -(**pixMapH).bounds.top;

            if (offsetX != 0 || offsetY != 0) {
                srcFrameP->frameBaseAddr += offsetY * srcFrameP->frameRowBytes;
                srcFrameP->frameBaseAddr += (offsetX * srcFrameP->frameDepth) >> 3;
            }

            if (srcFrameP->frameDepth < 8) {
                short pixelStart;
                short roundOff;

                pixelStart = -(**pixMapH).bounds.left;
                roundOff = 8 / srcFrameP->frameDepth;

                srcFrameP->worldRectOffset = pixelStart % roundOff;
            } else
#endif
                srcFrameP->worldRectOffset = 0;
        }

        if (srcFrameP->maskPort != NULL) {
            SW_ASSERT(srcFrameP->maskPixHndl != NULL, SW_LINES(1348, 1309));

            pixMapH = srcFrameP->maskPixHndl;
#if TARGET_OS_MAC
            LockPixels(pixMapH);
            HLockHi((Handle)pixMapH);
            srcFrameP->maskPix = (PixMapPtr)StripAddress(*pixMapH);
#elif NOVA_VER > 10006
            srcFrameP->maskPix = pixMapH;
#endif

            srcFrameP->maskBaseAddr = SWGetPixBaseAddr(pixMapH);
        }
#if SW_68K

        if (srcFrameP->pixCodeH != NULL) {
            HLockHi(srcFrameP->pixCodeH);
            srcFrameP->frameBlitterP = StripAddress(*srcFrameP->pixCodeH);
        }
#endif
    }
}

// FUNCTION: EVNOVA 0x00476f10
// MAC: _SWUnlockFrame i386 0x000ae5b1 ppc 0x000b9a6c
SW_FUNC void SWUnlockFrame(FramePtr srcFrameP)
{
    SW_ASSERT(srcFrameP != NULL, SW_LINES(1389, 1345));
    SW_ASSERT(!srcFrameP->isWindowFrame, SW_LINES(1390, 1346));

    if (srcFrameP->isFrameLocked) {
        srcFrameP->isFrameLocked = false;

#if TARGET_OS_MAC
        if (srcFrameP->framePort != NULL && srcFrameP->framePixHndl != NULL) {
            HUnlock((Handle)srcFrameP->framePixHndl);
            UnlockPixels(srcFrameP->framePixHndl);
        }

#endif
#if TARGET_OS_MAC || NOVA_VER > 10006
        srcFrameP->framePix = NULL;
#endif
        srcFrameP->frameBaseAddr = NULL;

#if TARGET_OS_MAC
        if (srcFrameP->maskPort != NULL && srcFrameP->maskPixHndl != NULL) {
            HUnlock((Handle)srcFrameP->maskPixHndl);
            UnlockPixels(srcFrameP->maskPixHndl);
        }

#endif
#if TARGET_OS_MAC || NOVA_VER > 10006
        srcFrameP->maskPix = NULL;
#endif
        srcFrameP->maskBaseAddr = NULL;
#if SW_68K

        if (srcFrameP->pixCodeH != NULL) {
            HUnlock(srcFrameP->pixCodeH);
            srcFrameP->frameBlitterP = NULL;
        }
#endif
    }
}

// FUNCTION: EVNOVA 0x00476f80
// MAC: _SWLockWindowFrame i386 0x000ae9d8 ppc 0x000b9ec4
SW_FUNC void SWLockWindowFrame(FramePtr windowFrameP)
{
    GrafPtr savePort;
    Rect globalRect;
    PixMapHandle pixMapH;
#if TARGET_OS_MAC
    GDHandle maxDevice;
    int32_t offsetX, offsetY;
#endif

    SW_ASSERT(windowFrameP != NULL, SW_LINES(1442, 1394));
    SW_ASSERT(windowFrameP->framePort != NULL, SW_LINES(1443, 1395));
    SW_ASSERT(windowFrameP->framePixHndl != NULL, SW_LINES(1444, 1396));
    SW_ASSERT(windowFrameP->isWindowFrame, SW_LINES(1445, 1397));

    if (!windowFrameP->isFrameLocked) {
        windowFrameP->isFrameLocked = true;
#if TARGET_OS_MAC || NOVA_VER > 10006
        pixMapH = windowFrameP->framePixHndl;
#endif
#if TARGET_OS_MAC
        HLockHi((Handle)pixMapH);
        windowFrameP->framePix = (PixMapPtr)StripAddress(*pixMapH);
#elif NOVA_VER > 10006
        windowFrameP->framePix = pixMapH;
#endif

        GetPort(&savePort);
        SetPort((GrafPtr)windowFrameP->framePort);
        globalRect = *GetCPortPortRect(windowFrameP->framePort);
#if TARGET_OS_MAC
        LocalToGlobal(&topLeft(globalRect));
        LocalToGlobal(&botRight(globalRect));
#endif
        SetPort(savePort);

#if TARGET_OS_MAC
        maxDevice = GetMainDevice();
        pixMapH = (**maxDevice).gdPMap;
#elif NOVA_VER <= 10006
        pixMapH = windowFrameP->framePixHndl;
#endif

        windowFrameP->frameBaseAddr = SWGetPixBaseAddr(pixMapH);
        windowFrameP->frameRowBytes = SWGetPixRowBytes(pixMapH);
        if (useLegacyRenderingPipeline)
            windowFrameP->frameDepth = SWGetPixBitDepth(pixMapH);
        else
            windowFrameP->frameDepth = 16;

#if TARGET_OS_MAC
        offsetX = globalRect.left - (**maxDevice).gdRect.left;
        offsetY = globalRect.top - (**maxDevice).gdRect.top;

        offsetX -= (**pixMapH).bounds.left;
        offsetY -= (**pixMapH).bounds.top;

        if (offsetX != 0 || offsetY != 0) {
            windowFrameP->frameBaseAddr += offsetY * windowFrameP->frameRowBytes;
            windowFrameP->frameBaseAddr += (offsetX * windowFrameP->frameDepth) >> 3;
        }

        if (windowFrameP->frameDepth < 8) {
            short pixelStart;
            short roundOff;

            pixelStart = offsetX;
            roundOff = 8 / windowFrameP->frameDepth;

            windowFrameP->worldRectOffset = pixelStart % roundOff;
        } else
#endif
            windowFrameP->worldRectOffset = 0;

        SWInitializeFrame(windowFrameP);
    }
}

// FUNCTION: EVNOVA 0x00477070
// MAC: _SWUnlockWindowFrame i386 0x000aeb78 ppc 0x000ba0c0
SW_FUNC void SWUnlockWindowFrame(FramePtr windowFrameP)
{
    SW_ASSERT(windowFrameP != NULL, SW_LINES(1528, 1475));
    SW_ASSERT(windowFrameP->isWindowFrame, SW_LINES(1529, 1476));

    if (windowFrameP->isFrameLocked) {
        windowFrameP->isFrameLocked = false;
#if TARGET_OS_MAC
        HUnlock((Handle)windowFrameP->framePixHndl);
#endif
#if TARGET_OS_MAC || NOVA_VER > 10006
        windowFrameP->framePix = NULL;
#endif
        windowFrameP->frameBaseAddr = NULL;
    }
}
