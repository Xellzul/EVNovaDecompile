/* SpriteWorld's SpriteFrame.c: the pictures of a sprite */
#define SW_FILE "SpriteFrame.c"
#define topLeft(r)  (((Point *)&(r))[0])
#define botRight(r) (((Point *)&(r))[1])
#include "SpriteWorldUtils.h"
#include "render.h"

// i386 0x000ad556 ppc 0x000b8a00
OSErr SWCreateFrame(GDHandle theGDH, FramePtr *newFrameP, Rect *frameRect,
                    short depth, unsigned char createGWorld)
{
    OSErr err = noErr;
    GWorldPtr frameGWorld;
    FramePtr tempFrameP;
    long numScanLines;

    SW_ASSERT(theGDH != NULL, 64);
    SW_ASSERT(frameRect->top >= 0 && frameRect->left >= 0 &&
              frameRect->right > frameRect->left && frameRect->bottom > frameRect->top, 66);

    *newFrameP = NULL;

    numScanLines = frameRect->bottom - frameRect->top;

    tempFrameP = (FramePtr)NewPtrClear(sizeof(SWFrameRec) +
            (sizeof(unsigned long) * numScanLines));

    if (tempFrameP != NULL) {
        tempFrameP->frameRect = *frameRect;
        tempFrameP->frameDepth = depth;
        tempFrameP->pixelShift = depth >> 4;
        tempFrameP->numScanLines = numScanLines;
        tempFrameP->collisionInset.left = 0;
        tempFrameP->collisionInset.top = 0;
        tempFrameP->collisionInset.right = 0;
        tempFrameP->collisionInset.bottom = 0;
        tempFrameP->usesCollisionInset = false;
        tempFrameP->rleDataH = NULL;

        if (createGWorld) {
            if (useLegacyRenderingPipeline) {
                if (GetPixDepth((**theGDH).gdPMap) == depth)
                    err = NewGWorld(&frameGWorld, depth, frameRect, NULL, theGDH, noNewDevice);
                else
                    err = NewGWorld(&frameGWorld, depth, frameRect, NULL, NULL, 0);
            } else {
                err = NewGWorld(&frameGWorld, 16, frameRect, NULL, NULL, kNativeEndianPixMap);
            }

            if (err == noErr) {
                tempFrameP->framePort = frameGWorld;
                tempFrameP->frameDevice = GetGWorldDevice(frameGWorld);
                tempFrameP->framePixHndl = GetGWorldPixMap(frameGWorld);

                SWInitializeFrame(tempFrameP);
            }
        } else {
            tempFrameP->framePort = NULL;
            tempFrameP->frameDevice = NULL;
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

            tempFrameP->useCount = 0;

            *newFrameP = tempFrameP;
        }
    }
    else {
        err = MemError();
    }

    if (err != noErr) {
        if (tempFrameP != NULL) {
            if (tempFrameP->framePort != NULL)
                DisposeGWorld(tempFrameP->framePort);
            DisposePtr((Ptr)tempFrameP);
        }
    }

    SWSetStickyIfError(err);
    return err;
}

// i386 0x000ad32f ppc 0x000b877c
OSErr SWCreateWindowFrame(CWindowPtr srcWindowP, FramePtr *newFrameP,
                          Rect *frameRect, short maxHeight)
{
    OSErr err = noErr;
    FramePtr tempFrameP = NULL;
    long numScanLines;

    SW_ASSERT(frameRect->top >= 0 && frameRect->left >= 0, 183);
    SW_ASSERT(frameRect->right > frameRect->left && frameRect->bottom > frameRect->top, 184);

    *newFrameP = NULL;

    numScanLines = (GetCWindowPortRect(srcWindowP)->bottom -
                    GetCWindowPortRect(srcWindowP)->top);
    numScanLines = SW_MAX(numScanLines, maxHeight);

    frameRect->top = SW_MAX(frameRect->top, GetCWindowPortRect(srcWindowP)->top);
    frameRect->left = SW_MAX(frameRect->left, GetCWindowPortRect(srcWindowP)->left);
    frameRect->bottom = SW_MIN(frameRect->bottom, GetCWindowPortRect(srcWindowP)->bottom);
    frameRect->right = SW_MIN(frameRect->right, GetCWindowPortRect(srcWindowP)->right);

    tempFrameP = (FramePtr)NewPtrClear(sizeof(SWFrameRec) +
            (sizeof(unsigned long) * numScanLines));

    if (tempFrameP != NULL) {
        tempFrameP->framePort = GetWindowPort(srcWindowP);
        tempFrameP->frameDevice = GetMainDevice();
        tempFrameP->framePixHndl = (PixMapHandle)GetCWindowPixMap(srcWindowP);
        if (tempFrameP->framePixHndl == NULL)
            tempFrameP->framePixHndl = GetGWorldPixMap(GetWindowPort(srcWindowP));
        if (useLegacyRenderingPipeline)
            tempFrameP->frameDepth = (**GetCWindowPixMap(srcWindowP)).pixelSize;
        else
            tempFrameP->frameDepth = 16;
        tempFrameP->frameRect = *frameRect;
        OffsetRect(&tempFrameP->frameRect, -tempFrameP->frameRect.left, -tempFrameP->frameRect.top);
        tempFrameP->numScanLines = numScanLines;
        tempFrameP->sharesGWorld = false;
        tempFrameP->isWindowFrame = true;
        tempFrameP->isFrameLocked = false;
        tempFrameP->interlacingIsOn = false;
        tempFrameP->skipOddLines = true;

        SWInitializeFrame(tempFrameP);

        *newFrameP = tempFrameP;
    }
    else {
        err = MemError();
    }

    if (err != noErr) {
        if (tempFrameP != NULL) {
            DisposePtr((Ptr)tempFrameP);
        }
    }

    SWSetStickyIfError(err);
    return err;
}

// i386 0x000add00 ppc 0x000b91f4
OSErr SWCreateFrameFromCicnResource(SpriteWorldPtr destSpriteWorld,
                                    FramePtr *newFrameP, short iconResID,
                                    MaskType maskType)
{
    OSErr err;
    GWorldPtr saveGWorld;
    GDHandle saveGDH;
    FramePtr tempFrameP;
    CIconHandle cIconH;
    GDHandle theGDH;
    RgnHandle maskRgn;
    Rect frameRect;

    *newFrameP = NULL;
    tempFrameP = NULL;

    SW_ASSERT(destSpriteWorld != NULL, 278);

    GetGWorld(&saveGWorld, &saveGDH);

    cIconH = GetCIcon(iconResID);

    if (cIconH != NULL) {
        HNoPurge((Handle)cIconH);
        frameRect = (**cIconH).iconPMap.bounds;

        theGDH = destSpriteWorld->mainSWGDH;

        err = SWCreateFrame(theGDH, &tempFrameP, &frameRect,
                destSpriteWorld->pixelDepth, true);
    } else {
        err = MemError();
        if (err == noErr)
            err = resNotFound;
    }

    if (err == noErr) {
        LockPixels(tempFrameP->framePixHndl);
        SetGWorld(tempFrameP->framePort, NULL);
        EraseRect(&frameRect);
        PlotCIcon(&frameRect, cIconH);
        UnlockPixels(tempFrameP->framePixHndl);

        if ((maskType & kRegionMask) != 0) {
            err = SWCreateRegionFromCIconMask(&maskRgn, cIconH);

            if (err == noErr) {
                SWSetFrameMaskRgn(tempFrameP, maskRgn);
            }
        }
    }

    if (err == noErr) {
        if ((maskType & kPixelMask) != 0) {
            err = SWCreateGWorldFromCIconMask(destSpriteWorld, &tempFrameP->maskPort, cIconH);

            if (err == noErr) {
                tempFrameP->maskDevice = GetGWorldDevice(tempFrameP->maskPort);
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

// i386 0x000ad9dc ppc 0x000b8edc
OSErr SWCreateFrameFromPictResource(SpriteWorldPtr destSpriteWorldP, FramePtr *newFrameP,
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

        err = SWCreateFrame(theGDH, &tempFrameP, &frameRect, destSpriteWorldP->pixelDepth, true);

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

// i386 0x000aebdd ppc 0x000ba140
OSErr SWCreateFrameFromGWorldAndRect(FramePtr *newFrameP, GWorldPtr pictGWorld,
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

// i386 0x000ad091 ppc 0x000b8454
OSErr SWCreateFrameFromGWorldAndRectStart(GWorldPtr *tempMaskGWorld, short maxWidth,
                                          short maxHeight, MaskType maskType)
{
    OSErr err = noErr;

    *tempMaskGWorld = NULL;
    if ((maskType & kRegionMask) != 0) {
        err = SWCreateRegionFromGWorldAndRectStart(tempMaskGWorld, maxWidth, maxHeight);
    }
    return err;
}

// i386 0x000ad0ce ppc 0x000b8490
void SWCreateFrameFromGWorldAndRectFinish(GWorldPtr tempMaskGWorld)
{
    SWCreateRegionFromGWorldAndRectFinish(tempMaskGWorld);
}

// i386 0x000ad7f1 ppc 0x000b8cc4
OSErr SWCreateFrameFromGWorldAndRectPartial(FramePtr *newFrameP,
        GWorldPtr pictGWorld, GWorldPtr maskGWorld, GWorldPtr tempMaskGWorld,
        Rect *frameRect, MaskType maskType)
{
    OSErr err = noErr;
    short depth;
    long numScanLines;
    FramePtr tempFrameP;
    RgnHandle maskRgn;

    SW_ASSERT(pictGWorld != NULL, 607);
    SW_ASSERT(frameRect->top >= 0 && frameRect->left >= 0 &&
              frameRect->right > frameRect->left && frameRect->bottom > frameRect->top, 609);

    tempFrameP = NULL;
    *newFrameP = NULL;

    numScanLines = frameRect->bottom - frameRect->top;
    depth = GetPixDepth(GetGWorldPixMap(pictGWorld));

    tempFrameP = (FramePtr)NewPtrClear(sizeof(SWFrameRec) +
            (sizeof(unsigned long) * (numScanLines + 1)));

    if (tempFrameP != NULL) {
        tempFrameP->framePort = pictGWorld;
        tempFrameP->frameDevice = GetGWorldDevice(pictGWorld);
        tempFrameP->framePixHndl = GetGWorldPixMap(pictGWorld);
        tempFrameP->frameDepth = depth;

        if ((maskType & kPixelMask) != 0) {
            SW_ASSERT(maskGWorld != NULL, 630);
            tempFrameP->maskPort = maskGWorld;
            tempFrameP->maskDevice = GetGWorldDevice(maskGWorld);
            tempFrameP->maskPixHndl = GetGWorldPixMap(maskGWorld);
        }

        tempFrameP->frameRect = *frameRect;
        tempFrameP->sharesGWorld = true;
        tempFrameP->isWindowFrame = false;
        tempFrameP->numScanLines = numScanLines;

        tempFrameP->useCount = 0;

        SWInitializeFrame(tempFrameP);
    }
    else {
        err = MemError();
    }

    if (err == noErr) {
        if (((maskType & kRegionMask) != 0) && (err == noErr)) {
            SW_ASSERT(maskGWorld != NULL, 659);

            err = SWCreateRegionFromGWorldAndRectPartial(&maskRgn, maskGWorld,
                    tempMaskGWorld, frameRect);

            if (err == noErr) {
                SWSetFrameMaskRgn(tempFrameP, maskRgn);
            }
        }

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

// i386 0x000ad0d7 ppc 0x000b8494
Boolean SWDisposeFrame(FramePtr *oldFramePP)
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
                oldFrameP->frameDevice = NULL;
                oldFrameP->framePixHndl = NULL;
            }

            if (oldFrameP->maskRgn != NULL) {
                DisposeRgn(oldFrameP->maskRgn);
                oldFrameP->maskRgn = NULL;
            }

            if (oldFrameP->maskPort != NULL) {
                if (!oldFrameP->sharesGWorld)
                    DisposeGWorld(oldFrameP->maskPort);
                oldFrameP->maskPort = NULL;
                oldFrameP->maskDevice = NULL;
                oldFrameP->maskPixHndl = NULL;
            }

            DisposePtr((Ptr)oldFrameP);
            *oldFramePP = NULL;
        }
    }

    return frameDisposed;
}

// i386 0x000ad197 ppc 0x000b8574
void SWDisposeWindowFrame(FramePtr *oldFramePP)
{
    FramePtr oldFrameP = *oldFramePP;

    if (oldFrameP != NULL) {
        SW_ASSERT(oldFrameP->isWindowFrame, 770);

        DisposePtr((Ptr)oldFrameP);
        *oldFramePP = NULL;
    }
}

// i386 0x000ad1dc ppc 0x000b85dc
void SWSetPortToFrame(FramePtr dstFrameP)
{
    SW_ASSERT(dstFrameP != NULL, 786);
    SW_ASSERT(dstFrameP->framePort != NULL, 787);
    SW_ASSERT(dstFrameP->isFrameLocked, 788);

    SW_SET_GWORLD(dstFrameP->framePort, dstFrameP->frameDevice);
}

// i386 0x000ae7ec ppc 0x000b9ccc
Boolean SWAlignFrameToWindow(FramePtr dstFrameP, FramePtr windowFrameP)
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
        SetPort(windowFrameP->framePort);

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

            SetPort(newGWorld);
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

// i386 0x000ad25d ppc 0x000b8678
void SWInitializeFrame(FramePtr tempFrameP)
{
    long curScanLine;
    long rowOffset;
    short depth;
    PixMapHandle pixmap;

    SW_ASSERT(tempFrameP != NULL, 891);
    if (tempFrameP->framePixHndl == NULL) {
        if (tempFrameP->framePort != NULL)
            tempFrameP->framePixHndl = GetPortPixMap(tempFrameP->framePort);
    }
    SW_ASSERT(tempFrameP->framePixHndl != NULL, 899);
    SW_ASSERT(tempFrameP->frameDepth != 0, 900);

    pixmap = tempFrameP->framePixHndl;
    depth = tempFrameP->frameDepth;

    tempFrameP->frameRowBytes = GetPixRowBytes(pixmap);

    tempFrameP->rightAlignFactor = (32 / depth) - 1;
    tempFrameP->leftAlignFactor = ~(tempFrameP->rightAlignFactor);

    tempFrameP->pixelShift = depth >> 4;

    tempFrameP->scanLinePtrArray = (unsigned long *)(tempFrameP + 1);

    rowOffset = tempFrameP->frameRect.top * tempFrameP->frameRowBytes;
    for (curScanLine = 0; curScanLine < tempFrameP->numScanLines; curScanLine++) {
        tempFrameP->scanLinePtrArray[curScanLine] = rowOffset;
        rowOffset += tempFrameP->frameRowBytes;
    }
}

// i386 0x000ad77f ppc 0x000b8c34
void SWSetFrameMaskRgn(FramePtr srcFrameP, RgnHandle maskRgn)
{
    SW_ASSERT(srcFrameP != NULL, 947);
    SW_ASSERT(maskRgn != NULL, 948);

    if (maskRgn != NULL) {
        srcFrameP->maskRgn = maskRgn;

        srcFrameP->offsetPoint.h = GetRgnBBox(maskRgn)->left;
        srcFrameP->offsetPoint.v = GetRgnBBox(maskRgn)->top;
    }
}

// i386 0x000adf1a ppc 0x000b93f8
void SWSetFrameHotSpot(FramePtr srcFrameP, short hotSpotH, short hotSpotV)
{
    SW_ASSERT(srcFrameP != NULL, 969);

    srcFrameP->hotSpotH = hotSpotH;
    srcFrameP->hotSpotV = hotSpotV;
}

// i386 0x000adf5d ppc 0x000b9448
void SWSetFrameCollisionInset(FramePtr srcFrameP, short leftInset, short topInset,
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

// i386 0x000adff0 ppc 0x000b94e0
void SWSetFrameInterlacingMode(FramePtr dstFrameP, Boolean skipEveryOtherLine,
                               Boolean skipOddLines)
{
    SW_ASSERT(dstFrameP != NULL, 1007);

    dstFrameP->interlacingIsOn = skipEveryOtherLine;
    dstFrameP->skipOddLines = skipOddLines;
}

// i386 0x000ae035 ppc 0x000b9530
OSErr SWCopyFrame(SpriteWorldPtr destSpriteWorldP, FramePtr oldFrameP, FramePtr *newFrameP,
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

    err = SWCreateFrame(theGDH, &tempFrameP, &frameRect, depth, true);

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
            if (GetPixDepth((**theGDH).gdPMap) == depth)
                err = NewGWorld(&tempFrameP->maskPort, depth, &frameRect, NULL, theGDH, noNewDevice);
            else
                err = NewGWorld(&tempFrameP->maskPort, depth, &frameRect, NULL, NULL, 0);
        } else {
            err = NewGWorld(&tempFrameP->maskPort, 16, &frameRect, NULL, NULL, kNativeEndianPixMap);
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

// i386 0x000ae65a ppc 0x000b9b38
OSErr SWUpdateFrameMasks(FramePtr srcFrameP)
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

// i386 0x000ae467 ppc 0x000b98ec
void SWLockFrame(FramePtr srcFrameP)
{
    PixMapHandle pixMapH;
    long offsetX, offsetY;

    if (srcFrameP == NULL)
        return;
    SW_ASSERT(srcFrameP != NULL, 1251);

    if (srcFrameP->isWindowFrame)
        return;
    SW_ASSERT(!srcFrameP->isWindowFrame, 1256);

    if (!srcFrameP->isFrameLocked) {
        srcFrameP->isFrameLocked = true;

        if (srcFrameP->framePort != NULL) {
            SW_ASSERT(srcFrameP->framePixHndl != NULL, 1264);

            pixMapH = srcFrameP->framePixHndl;
            LockPixels(pixMapH);
            HLockHi((Handle)pixMapH);
            srcFrameP->framePix = *pixMapH;

            srcFrameP->frameBaseAddr = GetPixBaseAddr(pixMapH);
            srcFrameP->frameRowBytes = GetPixRowBytes(pixMapH);
            srcFrameP->frameDepth = GetPixDepth(pixMapH);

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
                srcFrameP->worldRectOffset = 0;
        }

        if (srcFrameP->maskPort != NULL) {
            SW_ASSERT(srcFrameP->maskPixHndl != NULL, 1309);

            pixMapH = srcFrameP->maskPixHndl;
            LockPixels(pixMapH);
            HLockHi((Handle)pixMapH);
            srcFrameP->maskPix = *pixMapH;

            srcFrameP->maskBaseAddr = GetPixBaseAddr(pixMapH);
        }
    }
}

// i386 0x000ae5b1 ppc 0x000b9a6c
void SWUnlockFrame(FramePtr srcFrameP)
{
    SW_ASSERT(srcFrameP != NULL, 1345);
    SW_ASSERT(!srcFrameP->isWindowFrame, 1346);

    if (srcFrameP->isFrameLocked) {
        srcFrameP->isFrameLocked = false;

        if (srcFrameP->framePort != NULL && srcFrameP->framePixHndl != NULL) {
            HUnlock((Handle)srcFrameP->framePixHndl);
            UnlockPixels(srcFrameP->framePixHndl);
        }

        srcFrameP->framePix = NULL;
        srcFrameP->frameBaseAddr = NULL;

        if (srcFrameP->maskPort != NULL && srcFrameP->maskPixHndl != NULL) {
            HUnlock((Handle)srcFrameP->maskPixHndl);
            UnlockPixels(srcFrameP->maskPixHndl);
        }

        srcFrameP->maskPix = NULL;
        srcFrameP->maskBaseAddr = NULL;
    }
}

// i386 0x000ae9d8 ppc 0x000b9ec4
void SWLockWindowFrame(FramePtr windowFrameP)
{
    GrafPtr savePort;
    Rect globalRect;
    PixMapHandle pixMapH;
    GDHandle maxDevice;
    long offsetX, offsetY;

    SW_ASSERT(windowFrameP != NULL, 1394);
    SW_ASSERT(windowFrameP->framePort != NULL, 1395);
    SW_ASSERT(windowFrameP->framePixHndl != NULL, 1396);
    SW_ASSERT(windowFrameP->isWindowFrame, 1397);

    if (!windowFrameP->isFrameLocked) {
        windowFrameP->isFrameLocked = true;
        pixMapH = windowFrameP->framePixHndl;
        HLockHi((Handle)pixMapH);
        windowFrameP->framePix = *pixMapH;

        GetPort(&savePort);
        SetPort(windowFrameP->framePort);
        globalRect = *GetCPortPortRect(windowFrameP->framePort);
        LocalToGlobal(&topLeft(globalRect));
        LocalToGlobal(&botRight(globalRect));
        SetPort(savePort);

        maxDevice = GetMainDevice();
        pixMapH = (**maxDevice).gdPMap;

        windowFrameP->frameBaseAddr = GetPixBaseAddr(pixMapH);
        windowFrameP->frameRowBytes = GetPixRowBytes(pixMapH);
        if (useLegacyRenderingPipeline)
            windowFrameP->frameDepth = GetPixDepth(pixMapH);
        else
            windowFrameP->frameDepth = 16;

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
            windowFrameP->worldRectOffset = 0;

        SWInitializeFrame(windowFrameP);
    }
}

// i386 0x000aeb78 ppc 0x000ba0c0
void SWUnlockWindowFrame(FramePtr windowFrameP)
{
    SW_ASSERT(windowFrameP != NULL, 1475);
    SW_ASSERT(windowFrameP->isWindowFrame, 1476);

    if (windowFrameP->isFrameLocked) {
        windowFrameP->isFrameLocked = false;
        HUnlock((Handle)windowFrameP->framePixHndl);
        windowFrameP->framePix = NULL;
        windowFrameP->frameBaseAddr = NULL;
    }
}
