/* SpriteWorld's SpriteFrame.c: the pictures of a sprite */
#include <stddef.h>
#include "macport.h"
#include "shipobj.h"
#include "burger.h"
#include "spriteworld.h"
#include "ce.h"
#include "render.h"

#define SW_FILE "SpriteFrame.c"

// FUNCTION: EVNOVA 0x00476400
OSErr SWCreateFrame(GDHandle theGDH, FramePtr *newFrameP, Rect *frameRect,
                    short depth, unsigned char createGWorld)
{
    OSErr err = noErr;
    GWorldPtr frameGWorld;
    FramePtr tempFrameP;
    int32_t numScanLines;

    SW_ASSERT(frameRect->top >= 0 && frameRect->left >= 0 &&
              frameRect->right > frameRect->left && frameRect->bottom > frameRect->top, 72);

    *newFrameP = NULL;

    numScanLines = frameRect->bottom - frameRect->top;

    tempFrameP = (FramePtr)AllocAPointerClear(sizeof(SWFrameRec) +
            (sizeof(uint32_t) * (numScanLines + 1)));

    if (tempFrameP != NULL) {
        tempFrameP->frameRect = *frameRect;
        tempFrameP->frameDepth = depth;
        tempFrameP->pixelShift = depth >> 4;
        tempFrameP->numScanLines = numScanLines;
        SW_SET_RECT(tempFrameP->collisionInset, 0, 0, 0, 0);
        tempFrameP->usesCollisionInset = false;
        tempFrameP->rleDataH = NULL;

        if (createGWorld) {
            err = CE_NewGWorld(&frameGWorld, depth, frameRect, theGDH); /* F11.02 */

            if (err == noErr) {
                tempFrameP->framePort = frameGWorld;
                tempFrameP->frameDevice = GetGWorldDevice(frameGWorld);
                tempFrameP->framePixHndl = GetCWindowPixMap(frameGWorld);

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
        err = memFullErr;
    }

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
OSErr SWCreateWindowFrame(CWindowPtr srcWindowP, FramePtr *newFrameP,
                          Rect *frameRect, short maxHeight)
{
    OSErr err = noErr;
    FramePtr tempFrameP = NULL;
    int32_t numScanLines;

    SW_ASSERT(frameRect->top >= 0 && frameRect->left >= 0, 190);
    SW_ASSERT(frameRect->right > frameRect->left && frameRect->bottom > frameRect->top, 191);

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
        tempFrameP->framePort = GetCWindowGrafPort(srcWindowP);
        tempFrameP->frameDevice = GetMainDevice();
        tempFrameP->framePixHndl = GetWindowPixMap(srcWindowP);
        if (tempFrameP->framePixHndl == NULL)
            tempFrameP->framePixHndl = GetCWindowPixMap(GetCWindowGrafPort(srcWindowP));
        tempFrameP->frameDepth = GetPixDepth(tempFrameP->framePixHndl);
        tempFrameP->frameRect = *frameRect;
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
        err = memFullErr;
    }

    if (err != noErr) {
        if (tempFrameP != NULL) {
            DeallocAPointer(tempFrameP);
        }
    }

    SWSetStickyIfError(err);
    return err;
}

// FUNCTION: EVNOVA 0x00476800
OSErr SWCreateFrameFromCicnResource(SpriteWorldPtr destSpriteWorld,
                                    FramePtr *newFrameP, short iconResID,
                                    MaskType maskType)
{
    OSErr err;
    GWorldPtr saveGWorld;
    GDHandle saveGDH;
    FramePtr tempFrameP;
    CIconHandle cIconH;
    Rect frameRect;

    *newFrameP = NULL;
    tempFrameP = NULL;

    SW_ASSERT(destSpriteWorld != NULL, 288);

    GetGWorld(&saveGWorld, &saveGDH);

    cIconH = GetCIcon(iconResID);

    if (cIconH != NULL) {
        QDGetCIconBounds(cIconH, &frameRect);

        err = SWCreateFrame(destSpriteWorld->mainSWGDH, &tempFrameP, &frameRect,
                destSpriteWorld->pixelDepth, kCreateGWorld);
    } else {
        err = resNotFound;
    }

    if (err == noErr) {
        SetPort(tempFrameP->framePort);
        EraseRect(&frameRect);
        PlotCIcon(&frameRect, cIconH);
    }

    if (err == noErr) {
        if ((maskType & kPixelMask) != 0) {
            err = SWCreateGWorldFromCIconMask(destSpriteWorld, &tempFrameP->maskPort, cIconH);

            if (err == noErr) {
                tempFrameP->maskDevice = GetGWorldDevice(tempFrameP->maskPort);
                tempFrameP->maskPixHndl = GetCWindowPixMap(tempFrameP->maskPort);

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

    SetPort(saveGWorld);

    SWSetStickyIfError(err);
    return err;
}

// FUNCTION: EVNOVA 0x004769d0
OSErr SWCreateFrameFromGWorldAndRectStart(GWorldPtr *tempMaskGWorld, short maxWidth,
                                          short maxHeight, MaskType maskType)
{
    OSErr err = noErr;

    *tempMaskGWorld = NULL;
    return err;
}

// FUNCTION: EVNOVA 0x004769e0
void SWCreateFrameFromGWorldAndRectFinish(GWorldPtr tempMaskGWorld)
{
    SWCreateRegionFromGWorldAndRectFinish(tempMaskGWorld);
}

// FUNCTION: EVNOVA 0x004769f0
OSErr SWCreateFrameFromGWorldAndRectPartial(FramePtr *newFrameP,
        GWorldPtr pictGWorld, GWorldPtr maskGWorld, GWorldPtr tempMaskGWorld,
        Rect *frameRect, MaskType maskType)
{
    OSErr err = noErr;
    short depth;
    int32_t numScanLines;
    FramePtr tempFrameP;

    SW_ASSERT(pictGWorld != NULL, 631);
    SW_ASSERT(frameRect->top >= 0 && frameRect->left >= 0 &&
              frameRect->right > frameRect->left && frameRect->bottom > frameRect->top, 633);

    tempFrameP = NULL;
    *newFrameP = NULL;

    numScanLines = frameRect->bottom - frameRect->top;
    depth = GetPixDepth(GetCWindowPixMap(pictGWorld));

    tempFrameP = (FramePtr)AllocAPointerClear(sizeof(SWFrameRec) +
            (sizeof(uint32_t) * (numScanLines + 1)));

    if (tempFrameP != NULL) {
        tempFrameP->framePort = pictGWorld;
        tempFrameP->frameDevice = GetGWorldDevice(pictGWorld);
        tempFrameP->framePixHndl = GetCWindowPixMap(pictGWorld);
        tempFrameP->frameDepth = depth;

        if ((maskType & kPixelMask) != 0) {
            SW_ASSERT(maskGWorld != NULL, 654);
            tempFrameP->maskPort = maskGWorld;
            tempFrameP->maskDevice = GetGWorldDevice(maskGWorld);
            tempFrameP->maskPixHndl = GetCWindowPixMap(maskGWorld);
        }

        tempFrameP->frameRect = *frameRect;
        tempFrameP->sharesGWorld = true;
        tempFrameP->isWindowFrame = false;
        tempFrameP->numScanLines = numScanLines;

        tempFrameP->useCount = 0;

        SWInitializeFrame(tempFrameP);
    }
    else {
        err = memFullErr;
    }

    if (err == noErr) {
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

            if (oldFrameP->maskPort != NULL) {
                if (!oldFrameP->sharesGWorld)
                    DisposeGWorld(oldFrameP->maskPort);
                oldFrameP->maskPort = NULL;
                oldFrameP->maskDevice = NULL;
                oldFrameP->maskPixHndl = NULL;
            }

            DeallocAPointer(oldFrameP);
            *oldFramePP = NULL;
        }
    }

    return frameDisposed;
}

// FUNCTION: EVNOVA 0x00476c70
void SWDisposeWindowFrame(FramePtr *oldFramePP)
{
    FramePtr oldFrameP = *oldFramePP;

    if (oldFrameP != NULL) {
        SW_ASSERT(oldFrameP->isWindowFrame, 802);

        DeallocAPointer(oldFrameP);
        *oldFramePP = NULL;
    }
}

// FUNCTION: EVNOVA 0x00476cb0
void SWSetPortToFrame(FramePtr dstFrameP)
{
    SW_ASSERT(dstFrameP != NULL, 818);
    SW_ASSERT(dstFrameP->framePort != NULL, 819);
    SW_ASSERT(dstFrameP->isFrameLocked, 820);

    SetPort(dstFrameP->framePort);
}

// FUNCTION: EVNOVA 0x00476d10
void SWInitializeFrame(FramePtr tempFrameP)
{
    int32_t curScanLine;
    int32_t rowOffset;
    short depth;
    PixMapHandle pixmap;

    SW_ASSERT(tempFrameP != NULL, 920);
    if (tempFrameP->framePixHndl == NULL) {
        if (tempFrameP->framePort != NULL)
            tempFrameP->framePixHndl = GetCWindowPixMap(tempFrameP->framePort);
    }
    SW_ASSERT(tempFrameP->framePixHndl != NULL, 928);
    SW_ASSERT(tempFrameP->frameDepth != 0, 929);

    pixmap = tempFrameP->framePixHndl;
    depth = tempFrameP->frameDepth;

    tempFrameP->frameRowBytes = GetPixRowBytes(pixmap);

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

// FUNCTION: EVNOVA 0x00476e10
void SWLockFrame(FramePtr srcFrameP)
{
    PixMapHandle pixMapH;

    if (srcFrameP == NULL)
        return;
    SW_ASSERT(srcFrameP != NULL, 1278);

    if (srcFrameP->isWindowFrame)
        return;
    SW_ASSERT(!srcFrameP->isWindowFrame, 1283);

    if (!srcFrameP->isFrameLocked) {
        srcFrameP->isFrameLocked = true;

        if (srcFrameP->framePort != NULL) {
            SW_ASSERT(srcFrameP->framePixHndl != NULL, 1291);

            pixMapH = srcFrameP->framePixHndl;
            srcFrameP->framePix = pixMapH;

            srcFrameP->frameBaseAddr = GetPixBaseAddr(pixMapH);
            srcFrameP->frameRowBytes = GetPixRowBytes(pixMapH);
            srcFrameP->frameDepth = GetPixDepth(pixMapH);
            srcFrameP->worldRectOffset = 0;
        }

        if (srcFrameP->maskPort != NULL) {
            SW_ASSERT(srcFrameP->maskPixHndl != NULL, 1348);

            pixMapH = srcFrameP->maskPixHndl;
            srcFrameP->maskPix = pixMapH;

            srcFrameP->maskBaseAddr = GetPixBaseAddr(pixMapH);
        }
    }
}

// FUNCTION: EVNOVA 0x00476f10
void SWUnlockFrame(FramePtr srcFrameP)
{
    SW_ASSERT(srcFrameP != NULL, 1389);
    SW_ASSERT(!srcFrameP->isWindowFrame, 1390);

    if (srcFrameP->isFrameLocked) {
        srcFrameP->isFrameLocked = false;

        srcFrameP->framePix = NULL;
        srcFrameP->frameBaseAddr = NULL;

        srcFrameP->maskPix = NULL;
        srcFrameP->maskBaseAddr = NULL;
    }
}

// FUNCTION: EVNOVA 0x00476f80
void SWLockWindowFrame(FramePtr windowFrameP)
{
    GrafPtr savePort;
    Rect globalRect;
    PixMapHandle pixMapH;

    SW_ASSERT(windowFrameP != NULL, 1442);
    SW_ASSERT(windowFrameP->framePort != NULL, 1443);
    SW_ASSERT(windowFrameP->framePixHndl != NULL, 1444);
    SW_ASSERT(windowFrameP->isWindowFrame, 1445);

    if (!windowFrameP->isFrameLocked) {
        windowFrameP->isFrameLocked = true;
        pixMapH = windowFrameP->framePixHndl;
        windowFrameP->framePix = pixMapH;

        GetPort(&savePort);
        SetPort((GrafPtr)windowFrameP->framePort);
        globalRect = *GetWindowPortRect(windowFrameP->framePort);
        SetPort(savePort);

        windowFrameP->frameBaseAddr = GetPixBaseAddr(pixMapH);
        windowFrameP->frameRowBytes = GetPixRowBytes(pixMapH);
        windowFrameP->frameDepth = GetPixDepth(pixMapH);
        windowFrameP->worldRectOffset = 0;

        SWInitializeFrame(windowFrameP);
    }
}

// FUNCTION: EVNOVA 0x00477070
void SWUnlockWindowFrame(FramePtr windowFrameP)
{
    SW_ASSERT(windowFrameP != NULL, 1528);
    SW_ASSERT(windowFrameP->isWindowFrame, 1529);

    if (windowFrameP->isFrameLocked) {
        windowFrameP->isFrameLocked = false;
        windowFrameP->framePix = NULL;
        windowFrameP->frameBaseAddr = NULL;
    }
}
