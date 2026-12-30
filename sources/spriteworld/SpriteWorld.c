/* SpriteWorld's SpriteWorld.c: draws all layers offscreen, then what has changed to the screen */
#pragma optimization_level 4 /* gcc obeys it: this file is compiled with -O4 */
#define SW_FILE "SpriteWorld.c"
#include "spriteworld.h"
/* the main screen's buttons: follows the mouse */
/* the main screen's variables, and the button under the mouse drawn */

#include "render.h"
#include "game.h"

RgnHandle gSWCollisionSectRgn = NULL;
RgnHandle gSWCollisionSpareRgn = NULL;
SpriteWorldPtr gSWCurrentSpriteWorld = NULL;
SpritePtr gSWCurrentSpriteBeingDrawn = NULL;
SpriteWorldPtr gSWCleanUpSpriteWorldP = NULL;
CleanUpCallBackPtr gSWCleanUpCallBackP = NULL;

// i386 0x000b6b30 ppc 0x000c2630
OSErr SWEnterSpriteWorld(void)
{
    OSErr err = noErr;

    gSWmmuMode = GetMMUMode();

    if (!SWHasSystem7()) {
        err = kSystemTooOldErr;
    }

    BlitPixieGetProcessorType();

    if (gSWCollisionSectRgn == NULL && gSWCollisionSpareRgn == NULL) {
        gSWCollisionSectRgn = NewRgn();
        gSWCollisionSpareRgn = NewRgn();
    } else {
        err = kAlreadyCalledErr;
    }

    SWSetStickyIfError(err);
    return err;
}

// i386 0x000b6b92 ppc 0x000c26d8
OSErr SWCreateSpriteWorld(GDHandle mainGDH, SpriteWorldPtr *spriteWorldP,
                          FramePtr windowFrameP, FramePtr backFrameP,
                          FramePtr workFrameP, short maxDepth)
{
    OSErr err;
    SpriteWorldPtr tempSpriteWorldP;
    PixMapHandle basePixMap;

    err = noErr;
    *spriteWorldP = NULL;

    tempSpriteWorldP = (SpriteWorldPtr)NewPtrClear(sizeof(SpriteWorldRec));
    if (tempSpriteWorldP == NULL)
        err = MemError();

    if (err == noErr) {
        err = SWCreateSpriteLayer(&tempSpriteWorldP->deadSpriteLayerP);
        if (err != noErr)
            DisposePtr((Ptr)tempSpriteWorldP);
    }

    if (err == noErr) {
        if (useLegacyRenderingPipeline) {
            basePixMap = (**mainGDH).gdPMap;
            if (maxDepth == 0 || (**basePixMap).pixelSize <= maxDepth)
                tempSpriteWorldP->pixelDepth = (**basePixMap).pixelSize;
            else
                tempSpriteWorldP->pixelDepth = maxDepth;
        } else
            tempSpriteWorldP->pixelDepth = 16;

        tempSpriteWorldP->headSpriteLayerP = NULL;
        tempSpriteWorldP->tailSpriteLayerP = NULL;

        tempSpriteWorldP->mainSWGDH = mainGDH;
        tempSpriteWorldP->windowFrameP = windowFrameP;
        tempSpriteWorldP->extraBackFrameP = NULL;
        tempSpriteWorldP->backFrameP = backFrameP;
        tempSpriteWorldP->workFrameP = workFrameP;
        tempSpriteWorldP->offscreenDrawProc = SWStdWorldDrawProc;
        tempSpriteWorldP->screenDrawProc = SWStdWorldDrawProc;
        tempSpriteWorldP->doubleRectDrawProc = NULL;
        tempSpriteWorldP->postEraseCallBack = NULL;
        tempSpriteWorldP->postDrawCallBack = NULL;
        tempSpriteWorldP->windRect = windowFrameP->frameRect;
        tempSpriteWorldP->backRect = backFrameP->frameRect;
        tempSpriteWorldP->originalWindRect = windowFrameP->frameRect;
        tempSpriteWorldP->originalBackRect = backFrameP->frameRect;

        tempSpriteWorldP->headUpdateRectP = NULL;

        tempSpriteWorldP->scrollRectMoveBounds.left = 0;
        tempSpriteWorldP->scrollRectMoveBounds.top = 0;
        tempSpriteWorldP->scrollRectMoveBounds.right = 32767;
        tempSpriteWorldP->scrollRectMoveBounds.bottom = 32767;
        tempSpriteWorldP->horizScrollRectOffset = 0;
        tempSpriteWorldP->vertScrollRectOffset = 0;
        tempSpriteWorldP->horizScrollDelta = 0;
        tempSpriteWorldP->vertScrollDelta = 0;
        tempSpriteWorldP->worldMoveProc = NULL;
        tempSpriteWorldP->thereAreNonScrollingLayers = false;
        tempSpriteWorldP->fastBlit = true;
        tempSpriteWorldP->windowRgn = NewRgn();

        tempSpriteWorldP->visScrollRect = windowFrameP->frameRect;
        OffsetRect(&tempSpriteWorldP->visScrollRect,
                   -tempSpriteWorldP->visScrollRect.left,
                   -tempSpriteWorldP->visScrollRect.top);
        tempSpriteWorldP->offscreenScrollRect = tempSpriteWorldP->visScrollRect;
        tempSpriteWorldP->oldVisScrollRect = tempSpriteWorldP->visScrollRect;

        tempSpriteWorldP->tileLayerArray = NULL;
        tempSpriteWorldP->tilingCache = NULL;
        tempSpriteWorldP->changedTiles = NULL;
        tempSpriteWorldP->tilingIsInitialized = false;
        tempSpriteWorldP->tilingIsOn = false;
        tempSpriteWorldP->numTilesChanged = 0;
        tempSpriteWorldP->tileChangeProc = NULL;
        tempSpriteWorldP->tileRectDrawProc = SWDrawTilesInRect;
        tempSpriteWorldP->tileMaskDrawProc = SWStdSpriteDrawProc;
        tempSpriteWorldP->partialMaskDrawProc = SWStdSpriteDrawProc;

        tempSpriteWorldP->frameHasOccurred = false;
        tempSpriteWorldP->fpsTimeInterval = 0;

        tempSpriteWorldP->lastMicroseconds.hi = 0;
        tempSpriteWorldP->lastMicroseconds.lo = 0;
        tempSpriteWorldP->runningTimeCount = 0;

        tempSpriteWorldP->backgroundColor.red = 0;
        tempSpriteWorldP->backgroundColor.green = 0;
        tempSpriteWorldP->backgroundColor.blue = 0;
        tempSpriteWorldP->backgroundValue = 0;

        SWClearStickyError();

        *spriteWorldP = tempSpriteWorldP;
    }

    return err;
}

// i386 0x000b6e56 ppc 0x000c2954
OSErr SWCreateSpriteWorldFromWindow(SpriteWorldPtr *spriteWorldP, CWindowPtr srcWindowP,
                                    Rect *worldRectP, Rect *offscreenRectP, short maxDepth)
{
    OSErr err = noErr;
    FramePtr windowFrameP, backFrameP, workFrameP;
    Rect tempRect, globalRect, windRect;
    GDHandle mainGDH;
    PixMapHandle basePixMap;
    short depth;

    *spriteWorldP = NULL;
    windowFrameP = backFrameP = workFrameP = NULL;

    SetPort(GetCWindowGrafPort(srcWindowP));

    windRect = (worldRectP == NULL) ? *GetCWindowPortRect(srcWindowP) : *worldRectP;

    globalRect = windRect;
    LocalToGlobal((Point *)&globalRect.top);
    LocalToGlobal((Point *)&globalRect.bottom);

    mainGDH = GetMainDevice();
    if (useLegacyRenderingPipeline) {
        basePixMap = (**mainGDH).gdPMap;
        if (maxDepth == 0 || (**basePixMap).pixelSize <= maxDepth) {
            depth = (**basePixMap).pixelSize;
        } else {
            depth = maxDepth;
        }
    } else {
        depth = 16;
        basePixMap = GetPortPixMap(GetCWindowGrafPort(srcWindowP));
    }

    if (offscreenRectP == NULL)
        tempRect = windRect;
    else
        tempRect = *offscreenRectP;

    OffsetRect(&tempRect, -tempRect.left, -tempRect.top);

    if (err == noErr) {
        err = SWCreateWindowFrame(srcWindowP, &windowFrameP, &windRect, tempRect.bottom);
    }

    if (err == noErr) {
        err = SWCreateFrame(mainGDH, &backFrameP, &tempRect, depth, true);
    }

    if (err == noErr) {
        err = SWCreateFrame(mainGDH, &workFrameP, &tempRect, depth, true);
    }

    if (err == noErr) {
        err = SWCreateSpriteWorld(mainGDH, spriteWorldP, windowFrameP,
                backFrameP, workFrameP, maxDepth);
    }

    if (err != noErr) {
        if (windowFrameP != NULL) {
            SWDisposeWindowFrame(&windowFrameP);
        }

        if (backFrameP != NULL) {
            SWDisposeFrame(&backFrameP);
        }

        if (workFrameP != NULL) {
            SWDisposeFrame(&workFrameP);
        }
    }

    SWSetStickyIfError(err);
    return err;
}

// i386 0x000b94d1 ppc 0x000c541c
void SWDisposeSpriteWorld(SpriteWorldPtr *spriteWorldPP)
{
    SpriteWorldPtr spriteWorldP = *spriteWorldPP;
    SpriteLayerPtr curLayerP;
    SpritePtr curSpriteP;

    if (spriteWorldP != NULL) {
        SWUnlockSpriteWorld(spriteWorldP);

        while ((curLayerP = SWGetNextSpriteLayer(spriteWorldP, NULL)) != NULL) {
            while ((curSpriteP = SWGetNextSprite(curLayerP, NULL)) != NULL) {
                SWRemoveSprite(curSpriteP);
                SWDisposeSprite(&curSpriteP);
            }

            SWRemoveSpriteLayer(spriteWorldP, curLayerP);
            SWDisposeSpriteLayer(&curLayerP);
        }

        SWDisposeAllSpritesInLayer(spriteWorldP->deadSpriteLayerP);
        SWDisposeSpriteLayer(&spriteWorldP->deadSpriteLayerP);

        SWDisposeFrame(&spriteWorldP->backFrameP);
        SWDisposeFrame(&spriteWorldP->workFrameP);
        SWDisposeFrame(&spriteWorldP->extraBackFrameP);

        SWDisposeWindowFrame(&spriteWorldP->windowFrameP);

        SWExitTiling(spriteWorldP);
        DisposeRgn(spriteWorldP->windowRgn);

        DisposePtr((Ptr)spriteWorldP);
        *spriteWorldPP = NULL;
    }
}

// i386 0x000b70b2 ppc 0x000c2b8c
void SWExitSpriteWorld(void)
{
    if (gSWCollisionSectRgn != NULL)
        DisposeRgn(gSWCollisionSectRgn);
    if (gSWCollisionSpareRgn != NULL)
        DisposeRgn(gSWCollisionSpareRgn);

    gSWCollisionSectRgn = NULL;
    gSWCollisionSpareRgn = NULL;
}

// i386 0x000b71b0 ppc 0x000c2cf4
void SWAddSpriteLayer(SpriteWorldPtr spriteWorldP, SpriteLayerPtr newSpriteLayerP)
{
    SpriteLayerPtr tailSpriteLayerP = spriteWorldP->tailSpriteLayerP;

    SW_ASSERT(spriteWorldP != NULL, 444);
    if (tailSpriteLayerP != NULL)
        tailSpriteLayerP->nextSpriteLayerP = newSpriteLayerP;
    else
        spriteWorldP->headSpriteLayerP = newSpriteLayerP;
    newSpriteLayerP->prevSpriteLayerP = tailSpriteLayerP;
    newSpriteLayerP->nextSpriteLayerP = NULL;
    spriteWorldP->tailSpriteLayerP = newSpriteLayerP;
}

// i386 0x000b7140 ppc 0x000c2c48
void SWRemoveSpriteLayer(SpriteWorldPtr spriteWorldP, SpriteLayerPtr oldSpriteLayerP)
{
    SW_ASSERT(spriteWorldP != NULL, 467);
    if (oldSpriteLayerP->nextSpriteLayerP != NULL)
        oldSpriteLayerP->nextSpriteLayerP->prevSpriteLayerP = oldSpriteLayerP->prevSpriteLayerP;
    else
        spriteWorldP->tailSpriteLayerP = oldSpriteLayerP->prevSpriteLayerP;
    if (oldSpriteLayerP->prevSpriteLayerP != NULL)
        oldSpriteLayerP->prevSpriteLayerP->nextSpriteLayerP = oldSpriteLayerP->nextSpriteLayerP;
    else
        spriteWorldP->headSpriteLayerP = oldSpriteLayerP->nextSpriteLayerP;
}

// i386 0x000b71e0 ppc 0x000c2d34
void SWSwapSpriteLayer(
    SpriteWorldPtr spriteWorldP,
    SpriteLayerPtr srcSpriteLayerP,
    SpriteLayerPtr dstSpriteLayerP)
{
    register SpriteLayerPtr swapSpriteLayerP;

    SW_ASSERT(spriteWorldP != NULL, 506);
    SW_ASSERT(srcSpriteLayerP != NULL && dstSpriteLayerP != NULL, 507);

    if (srcSpriteLayerP == dstSpriteLayerP)
        return;

    if (srcSpriteLayerP->nextSpriteLayerP == dstSpriteLayerP ||
        dstSpriteLayerP->nextSpriteLayerP == srcSpriteLayerP) {
        if (srcSpriteLayerP->nextSpriteLayerP == dstSpriteLayerP) {
            if (srcSpriteLayerP->prevSpriteLayerP != NULL)
                (srcSpriteLayerP->prevSpriteLayerP)->nextSpriteLayerP = dstSpriteLayerP;
            if (dstSpriteLayerP->nextSpriteLayerP != NULL)
                (dstSpriteLayerP->nextSpriteLayerP)->prevSpriteLayerP = srcSpriteLayerP;

            dstSpriteLayerP->prevSpriteLayerP = srcSpriteLayerP->prevSpriteLayerP;
            srcSpriteLayerP->nextSpriteLayerP = dstSpriteLayerP->nextSpriteLayerP;

            dstSpriteLayerP->nextSpriteLayerP = srcSpriteLayerP;
            srcSpriteLayerP->prevSpriteLayerP = dstSpriteLayerP;
        } else {
            if (dstSpriteLayerP->prevSpriteLayerP != NULL)
                (dstSpriteLayerP->prevSpriteLayerP)->nextSpriteLayerP = srcSpriteLayerP;
            if (srcSpriteLayerP->nextSpriteLayerP != NULL)
                (srcSpriteLayerP->nextSpriteLayerP)->prevSpriteLayerP = dstSpriteLayerP;

            srcSpriteLayerP->prevSpriteLayerP = dstSpriteLayerP->prevSpriteLayerP;
            dstSpriteLayerP->nextSpriteLayerP = srcSpriteLayerP->nextSpriteLayerP;

            srcSpriteLayerP->nextSpriteLayerP = dstSpriteLayerP;
            dstSpriteLayerP->prevSpriteLayerP = srcSpriteLayerP;
        }
    } else {
        if (srcSpriteLayerP->prevSpriteLayerP != NULL)
            srcSpriteLayerP->prevSpriteLayerP->nextSpriteLayerP = dstSpriteLayerP;
        if (dstSpriteLayerP->prevSpriteLayerP != NULL)
            dstSpriteLayerP->prevSpriteLayerP->nextSpriteLayerP = srcSpriteLayerP;
        if (srcSpriteLayerP->nextSpriteLayerP != NULL)
            srcSpriteLayerP->nextSpriteLayerP->prevSpriteLayerP = dstSpriteLayerP;
        if (dstSpriteLayerP->nextSpriteLayerP != NULL)
            dstSpriteLayerP->nextSpriteLayerP->prevSpriteLayerP = srcSpriteLayerP;

        swapSpriteLayerP = srcSpriteLayerP->nextSpriteLayerP;
        srcSpriteLayerP->nextSpriteLayerP = dstSpriteLayerP->nextSpriteLayerP;
        dstSpriteLayerP->nextSpriteLayerP = swapSpriteLayerP;

        swapSpriteLayerP = srcSpriteLayerP->prevSpriteLayerP;
        srcSpriteLayerP->prevSpriteLayerP = dstSpriteLayerP->prevSpriteLayerP;
        dstSpriteLayerP->prevSpriteLayerP = swapSpriteLayerP;
    }

    if (srcSpriteLayerP->nextSpriteLayerP == NULL) {
        spriteWorldP->tailSpriteLayerP = srcSpriteLayerP;
    } else if (srcSpriteLayerP->prevSpriteLayerP == NULL) {
        spriteWorldP->headSpriteLayerP = srcSpriteLayerP;
    }

    if (dstSpriteLayerP->nextSpriteLayerP == NULL) {
        spriteWorldP->tailSpriteLayerP = dstSpriteLayerP;
    } else if (dstSpriteLayerP->prevSpriteLayerP == NULL) {
        spriteWorldP->headSpriteLayerP = dstSpriteLayerP;
    }
}

// i386 0x000b70f0 ppc 0x000c2bf0
SpriteLayerPtr SWGetNextSpriteLayer(SpriteWorldPtr spriteWorldP, SpriteLayerPtr curSpriteLayerP)
{
    SW_ASSERT(spriteWorldP != NULL, 592);

    return (curSpriteLayerP == NULL) ?
            spriteWorldP->headSpriteLayerP :
            curSpriteLayerP->nextSpriteLayerP;
}

// i386 0x000b734d ppc 0x000c2ef4
void SWLockSpriteWorld(SpriteWorldPtr spriteWorldP)
{
    SpriteLayerPtr curSpriteLayerP;

    SW_ASSERT(spriteWorldP != NULL, 609);

    SWLockWindowFrame(spriteWorldP->windowFrameP);
    SWLockFrame(spriteWorldP->workFrameP);
    SWLockFrame(spriteWorldP->backFrameP);
    if (spriteWorldP->extraBackFrameP != NULL)
        SWLockFrame(spriteWorldP->extraBackFrameP);

    SWLockTiles(spriteWorldP);

    curSpriteLayerP = spriteWorldP->headSpriteLayerP;

    while (curSpriteLayerP != NULL) {
        SWLockSpriteLayer(curSpriteLayerP);

        curSpriteLayerP = curSpriteLayerP->nextSpriteLayerP;
    }
}

// i386 0x000b73ca ppc 0x000c2f84
void SWUnlockSpriteWorld(SpriteWorldPtr spriteWorldP)
{
    SpriteLayerPtr curSpriteLayerP;

    SW_ASSERT(spriteWorldP != NULL, 639);

    SWUnlockWindowFrame(spriteWorldP->windowFrameP);
    SWUnlockFrame(spriteWorldP->backFrameP);
    SWUnlockFrame(spriteWorldP->workFrameP);
    if (spriteWorldP->extraBackFrameP != NULL)
        SWUnlockFrame(spriteWorldP->extraBackFrameP);

    SWUnlockTiles(spriteWorldP);

    curSpriteLayerP = spriteWorldP->headSpriteLayerP;

    while (curSpriteLayerP != NULL) {
        SWUnlockSpriteLayer(curSpriteLayerP);

        curSpriteLayerP = curSpriteLayerP->nextSpriteLayerP;
    }
}

// i386 0x000b744a ppc 0x000c3014
void SWSetPortToBackground(SpriteWorldPtr spriteWorldP)
{
    SW_ASSERT(spriteWorldP != NULL, 668);
    SWSetPortToFrame(spriteWorldP->backFrameP);
}

// i386 0x000b7494 ppc 0x000c3058
void SWSetPortToWorkArea(SpriteWorldPtr spriteWorldP)
{
    SW_ASSERT(spriteWorldP != NULL, 681);
    SWSetPortToFrame(spriteWorldP->workFrameP);
}

// i386 0x000b74e4 ppc 0x000c3098
void SWSetPortToWindow(SpriteWorldPtr spriteWorldP)
{
    if (spriteWorldP == NULL)
        return;

    SWSetPortToFrame(spriteWorldP->windowFrameP);
}

// i386 0x000b7502 ppc 0x000c30a8
OSErr SWSetSpriteWorldOffscreenDrawProc(SpriteWorldPtr spriteWorldP, DrawProcPtr drawProc)
{
    OSErr err = noErr;

    SW_ASSERT(spriteWorldP != NULL, 713);
    SW_ASSERT(drawProc != NULL, 714);

    if (drawProc == BlitPixieAllBitRectDrawProc)
        err = k68kOnlyErr;

    if (spriteWorldP->pixelDepth < 8) {
        if (drawProc == BlitPixieRectDrawProc)
            err = kWrongDepthErr;
    }

    if (err == noErr)
        spriteWorldP->offscreenDrawProc = drawProc;

    SWSetStickyIfError(err);
    return err;
}

// i386 0x000b7599 ppc 0x000c3170
OSErr SWSetSpriteWorldScreenDrawProc(SpriteWorldPtr spriteWorldP, DrawProcPtr drawProc)
{
    OSErr err = noErr;

    SW_ASSERT(spriteWorldP != NULL, 745);
    SW_ASSERT(drawProc != NULL, 746);

    if (drawProc == BlitPixieAllBitRectDrawProc)
        err = k68kOnlyErr;

    if (useLegacyRenderingPipeline) {
        if ((*GetPortPixMap(spriteWorldP->windowFrameP->framePort))->pixelSize < 8 ||
            (*GetPortPixMap(spriteWorldP->windowFrameP->framePort))->pixelSize !=
            spriteWorldP->pixelDepth) {
            if (drawProc == BlitPixieRectDrawProc)
                err = kWrongDepthErr;
        }
    } else {
        if ((*GetPortPixMap(spriteWorldP->windowFrameP->framePort))->pixelSize < 8) {
            if (drawProc == BlitPixieRectDrawProc)
                err = kWrongDepthErr;
        }
    }

    if (err == noErr)
        spriteWorldP->screenDrawProc = drawProc;

    SWSetStickyIfError(err);
    return err;
}

// i386 0x000b76a8 ppc 0x000c32a0
void SWSetPostEraseCallBack(SpriteWorldPtr spriteWorldP, CallBackPtr callBack)
{
    spriteWorldP->postEraseCallBack = callBack;
}

// i386 0x000b76b6 ppc 0x000c32a8
void SWSetPostDrawCallBack(SpriteWorldPtr spriteWorldP, CallBackPtr callBack)
{
    spriteWorldP->postDrawCallBack = callBack;
}

// i386 0x000b76c4 ppc 0x000c32b0
void SWSetSpriteWorldMaxFPS(SpriteWorldPtr spriteWorldP, short framesPerSec)
{
    SW_ASSERT(spriteWorldP != NULL, 811);

    if (framesPerSec > 0 && framesPerSec <= 1000) {
        spriteWorldP->fpsTimeInterval = 1000/framesPerSec;
    }

    else {
        spriteWorldP->fpsTimeInterval = 0;
    }
}

// i386 0x000b7737 ppc 0x000c3324
void SWSetBackgroundColor(SpriteWorldPtr spriteWorldP, RGBColor *color)
{
    SW_ASSERT(spriteWorldP != NULL, 834);
    SW_ASSERT(spriteWorldP->workFrameP != NULL, 835);

    spriteWorldP->backgroundColor = *color;
    spriteWorldP->backgroundValue = SWGetValueFromColor(spriteWorldP->workFrameP, color);
}

// i386 0x000b77bc ppc 0x000c33a4
void SWStdWorldClearDrawProc(FramePtr srcFrameP, FramePtr dstFrameP, Rect* srcRect, Rect* dstRect)
{
    Rect dstCopyBitsRect = *dstRect;

    if (dstCopyBitsRect.top < dstFrameP->frameRect.top) {
        dstCopyBitsRect.top = dstFrameP->frameRect.top;
        if (dstCopyBitsRect.top >= dstCopyBitsRect.bottom) return;
    }

    if (dstCopyBitsRect.bottom > dstFrameP->frameRect.bottom) {
        dstCopyBitsRect.bottom = dstFrameP->frameRect.bottom;
        if (dstCopyBitsRect.bottom <= dstCopyBitsRect.top) return;
    }

    if (dstCopyBitsRect.left < dstFrameP->frameRect.left) {
        dstCopyBitsRect.left = dstFrameP->frameRect.left;
        if (dstCopyBitsRect.left >= dstCopyBitsRect.right)
            return;
    }

    if (dstCopyBitsRect.right > dstFrameP->frameRect.right) {
        dstCopyBitsRect.right = dstFrameP->frameRect.right;
        if (dstCopyBitsRect.right <= dstCopyBitsRect.left) return;
    }

    SW_ASSERT(gSWCurrentSpriteWorld != NULL , 881);

    RGBBackColor(&gSWCurrentSpriteWorld->backgroundColor);
    EraseRect(&dstCopyBitsRect);
    BackColor(whiteColor);
}

// i386 0x000b788a ppc 0x000c34bc
void SWStdWorldDrawProc(FramePtr srcFrameP, FramePtr dstFrameP,
                        Rect *srcRect, Rect *dstRect)
{
    Rect srcCopyBitsRect = *srcRect;
    Rect dstCopyBitsRect = *dstRect;

    if (dstCopyBitsRect.top < dstFrameP->frameRect.top) {
        srcCopyBitsRect.top += dstFrameP->frameRect.top - dstCopyBitsRect.top;
        dstCopyBitsRect.top = dstFrameP->frameRect.top;
        if (dstCopyBitsRect.top >= dstCopyBitsRect.bottom)
            return;
    }

    if (dstCopyBitsRect.bottom > dstFrameP->frameRect.bottom) {
        srcCopyBitsRect.bottom -= dstCopyBitsRect.bottom - dstFrameP->frameRect.bottom;
        dstCopyBitsRect.bottom = dstFrameP->frameRect.bottom;
        if (dstCopyBitsRect.bottom <= dstCopyBitsRect.top)
            return;
    }

    if (dstCopyBitsRect.left < dstFrameP->frameRect.left) {
        srcCopyBitsRect.left += dstFrameP->frameRect.left - dstCopyBitsRect.left;
        dstCopyBitsRect.left = dstFrameP->frameRect.left;
        if (dstCopyBitsRect.left >= dstCopyBitsRect.right)
            return;
    }

    if (dstCopyBitsRect.right > dstFrameP->frameRect.right) {
        srcCopyBitsRect.right -= dstCopyBitsRect.right - dstFrameP->frameRect.right;
        dstCopyBitsRect.right = dstFrameP->frameRect.right;
        if (dstCopyBitsRect.right <= dstCopyBitsRect.left)
            return;
    }

    CopyBits((BitMapPtr)srcFrameP->framePix,(BitMapPtr)dstFrameP->framePix,
             &srcCopyBitsRect, &dstCopyBitsRect, srcCopy, NULL);
}

// i386 0x000b7997 ppc 0x000c35f0
void SWInterlacedCopyBitsDrawProc(
    FramePtr srcFrameP,
    FramePtr dstFrameP,
    Rect* srcRect,
    Rect* dstRect)
{
    PixMap srcMap = *srcFrameP->framePix;
    PixMap dstMap = *dstFrameP->framePix;
    Rect srcCopyBitsRect = *srcRect;
    Rect dstCopyBitsRect = *dstRect;
    UInt32 srcRowBytes, dstRowBytes;
    SInt32 sourceTopShift, destTopShift;

    if (dstCopyBitsRect.top < dstFrameP->frameRect.top) {
        srcCopyBitsRect.top += dstFrameP->frameRect.top - dstCopyBitsRect.top;
        dstCopyBitsRect.top = dstFrameP->frameRect.top;
        if (dstCopyBitsRect.top >= dstCopyBitsRect.bottom) return;
    }

    if (dstCopyBitsRect.bottom > dstFrameP->frameRect.bottom) {
        srcCopyBitsRect.bottom -= dstCopyBitsRect.bottom - dstFrameP->frameRect.bottom;
        dstCopyBitsRect.bottom = dstFrameP->frameRect.bottom;
        if (dstCopyBitsRect.bottom <= dstCopyBitsRect.top) return;
    }

    if (dstCopyBitsRect.left < dstFrameP->frameRect.left) {
        srcCopyBitsRect.left += dstFrameP->frameRect.left - dstCopyBitsRect.left;
        dstCopyBitsRect.left = dstFrameP->frameRect.left;
        if (dstCopyBitsRect.left >= dstCopyBitsRect.right)
            return;
    }

    if (dstCopyBitsRect.right > dstFrameP->frameRect.right) {
        srcCopyBitsRect.right -= dstCopyBitsRect.right - dstFrameP->frameRect.right;
        dstCopyBitsRect.right = dstFrameP->frameRect.right;
        if (dstCopyBitsRect.right <= dstCopyBitsRect.left) return;
    }

    if (dstFrameP->interlacingIsOn) {
        srcRowBytes = srcMap.rowBytes & 0x3FFF;
        dstRowBytes = dstMap.rowBytes & 0x3FFF;

        { /* two rows up: an accelerator that compares with its VRAM base would ignore our rowBytes */
            srcMap.baseAddr -= (srcRowBytes + srcRowBytes);
            srcMap.bounds.top -= 2;
            srcMap.bounds.bottom -= 2;

            dstMap.baseAddr -= (dstRowBytes + dstRowBytes);
            dstMap.bounds.top -= 2;
            dstMap.bounds.bottom -= 2;
        }

        if (!dstFrameP->skipOddLines) {
            if (!((dstCopyBitsRect.top - dstFrameP->frameRect.top) & 1)) {
                srcCopyBitsRect.top++;
                dstCopyBitsRect.top++;
            }

            srcMap.baseAddr += srcRowBytes;
            dstMap.baseAddr += dstRowBytes;

            srcCopyBitsRect.top--;
            dstCopyBitsRect.top--;

            if ((srcCopyBitsRect.bottom - srcCopyBitsRect.top) & 1)
                srcCopyBitsRect.bottom--;

            if ((dstCopyBitsRect.bottom - dstCopyBitsRect.top) & 1)
                dstCopyBitsRect.bottom--;
        } else {
            if ((dstCopyBitsRect.top - dstFrameP->frameRect.top) & 1) {
                srcCopyBitsRect.top++;
                dstCopyBitsRect.top++;
            }

            if ((srcCopyBitsRect.bottom - srcCopyBitsRect.top) & 1)
                srcCopyBitsRect.bottom++;

            if ((dstCopyBitsRect.bottom - dstCopyBitsRect.top) & 1)
                dstCopyBitsRect.bottom++;
        }

        sourceTopShift = (srcCopyBitsRect.top - srcMap.bounds.top) & 1;
        destTopShift = (dstCopyBitsRect.top - dstMap.bounds.top) & 1;

        if (sourceTopShift)
            srcMap.baseAddr -= srcRowBytes;

        if (destTopShift)
            dstMap.baseAddr -= dstRowBytes;

        srcCopyBitsRect.bottom = (srcCopyBitsRect.bottom - srcMap.bounds.top) >> 1;
        srcCopyBitsRect.top = (srcCopyBitsRect.top - srcMap.bounds.top) >> 1;

        srcMap.bounds.top >>= 1;
        srcMap.bounds.bottom >>= 1;

        dstCopyBitsRect.bottom = (dstCopyBitsRect.bottom - dstMap.bounds.top) >> 1;
        dstCopyBitsRect.top = (dstCopyBitsRect.top - dstMap.bounds.top) >> 1;

        dstMap.bounds.top >>= 1;
        dstMap.bounds.bottom >>= 1;

        srcCopyBitsRect.bottom += (srcMap.bounds.top + sourceTopShift);
        srcCopyBitsRect.top += (srcMap.bounds.top + sourceTopShift);

        dstCopyBitsRect.bottom += (dstMap.bounds.top + destTopShift);
        dstCopyBitsRect.top += (dstMap.bounds.top + destTopShift);

        srcCopyBitsRect.bottom += sourceTopShift;
        srcCopyBitsRect.top += sourceTopShift;
        dstCopyBitsRect.bottom += sourceTopShift; /* BUG: destTopShift is meant, here and below */
        dstCopyBitsRect.top += sourceTopShift;

        srcMap.bounds.bottom += 1;
        dstMap.bounds.bottom += 1;

        srcRowBytes += srcRowBytes;
        srcMap.rowBytes = (srcMap.rowBytes & 0xC000) | (srcRowBytes & 0x3FFF);

        dstRowBytes += dstRowBytes;
        dstMap.rowBytes = (dstMap.rowBytes & 0xC000) | (dstRowBytes & 0x3FFF);

        if (srcCopyBitsRect.top >= srcCopyBitsRect.bottom) return;
        if (dstCopyBitsRect.top >= dstCopyBitsRect.bottom) return;

        CopyBits(
            (BitMap*)&srcMap,
            (BitMap*)&dstMap,
            &srcCopyBitsRect,
            &dstCopyBitsRect,
            srcCopy, NULL);
    } else {
        CopyBits(
            (BitMap*)srcFrameP->framePix,
            (BitMap*)dstFrameP->framePix,
            &srcCopyBitsRect,
            &dstCopyBitsRect,
            srcCopy, NULL);
    }
}

// i386 0x000b7e84 ppc 0x000c3a54
void SWCopyBackgroundToWorkArea(SpriteWorldPtr spriteWorldP)
{
    GWorldPtr holdGWorld;
    GDHandle holdGDH;

    SW_ASSERT(spriteWorldP != NULL, 1157);
    SW_ASSERT(spriteWorldP->backFrameP->isFrameLocked, 1158);
    SW_ASSERT(spriteWorldP->workFrameP->isFrameLocked, 1159);

    GetGWorld(&holdGWorld, &holdGDH);

    SWSetPortToFrame(spriteWorldP->workFrameP);

    (*spriteWorldP->offscreenDrawProc)(spriteWorldP->backFrameP,
                                       spriteWorldP->workFrameP,
                                       &spriteWorldP->backFrameP->frameRect,
                                       &spriteWorldP->workFrameP->frameRect);

    SW_SET_GWORLD(holdGWorld, holdGDH);
}

// i386 0x000b8d0b ppc 0x000c4ca0
OSErr SWChangeWorldRect(
    SpriteWorldPtr spriteWorldP,
    Rect* newWorldRectP,
    Boolean changeOffscreenAreas)
{
    Rect oldWindRect;
    short hChange, vChange;
    OSErr err = noErr;

    SW_ASSERT(spriteWorldP != NULL && newWorldRectP != NULL, 1191);

    if (SW_RECT_WIDTH((*newWorldRectP)) > SW_RECT_WIDTH(spriteWorldP->originalBackRect) ||
         SW_RECT_HEIGHT((*newWorldRectP)) > SW_RECT_HEIGHT(spriteWorldP->originalBackRect)) {
        err = kOutOfRangeErr;
    }

    if (err == noErr) {
        oldWindRect = spriteWorldP->windRect;
        hChange = (oldWindRect.right - oldWindRect.left) -
                    (newWorldRectP->right - newWorldRectP->left);
        vChange = (oldWindRect.bottom - oldWindRect.top) -
                    (newWorldRectP->bottom - newWorldRectP->top);

        spriteWorldP->windRect = *newWorldRectP;

        SWResizeVisScrollRect(spriteWorldP,
                newWorldRectP->right - newWorldRectP->left,
                newWorldRectP->bottom - newWorldRectP->top);

        if (changeOffscreenAreas) {
            spriteWorldP->workFrameP->frameRect.bottom -= vChange;
            spriteWorldP->workFrameP->frameRect.right -= hChange;
            spriteWorldP->backFrameP->frameRect.bottom -= vChange;
            spriteWorldP->backFrameP->frameRect.right -= hChange;

            spriteWorldP->backRect.bottom -= vChange;
            spriteWorldP->backRect.right -= hChange;
        }

        SWWindowMoved(spriteWorldP);
    }

    return err;
}

// i386 0x000b8e59 ppc 0x000c4e08
void SWRestoreWorldRect(SpriteWorldPtr spriteWorldP)
{
    Rect originalWindRect = spriteWorldP->originalWindRect;

    SW_ASSERT(spriteWorldP != NULL, 1195);

    spriteWorldP->windRect = originalWindRect;
    spriteWorldP->workFrameP->frameRect = spriteWorldP->originalBackRect;
    spriteWorldP->backFrameP->frameRect = spriteWorldP->originalBackRect;
    spriteWorldP->backRect = spriteWorldP->originalBackRect;

    SWResizeVisScrollRect(spriteWorldP,
            originalWindRect.right - originalWindRect.left,
            originalWindRect.bottom - originalWindRect.top);

    SWWindowMoved(spriteWorldP);
}

// i386 0x000b8d06 ppc 0x000c4c9c
void SWWindowMoved(SpriteWorldPtr spriteWorldP)
{
    SWWindowFrameMoved(spriteWorldP->windowFrameP, &spriteWorldP->windRect);
}

// i386 0x000b7f92 ppc 0x000c3b40
void SWWindowFrameMoved(FramePtr windowFrameP, Rect *frameRect)
{
}

// i386 0x000b8ee7 ppc 0x000c4e74
void SWUpdateWindow(SpriteWorldPtr spriteWorldP)
{
    GWorldPtr holdGWorld;
    GDHandle holdGDH;

    SW_ASSERT(spriteWorldP != NULL, 1377);
    SW_ASSERT(spriteWorldP->workFrameP->isFrameLocked, 1378);
    SW_ASSERT(spriteWorldP->windowFrameP->isFrameLocked, 1379);

    if (!sw_depth_ok(spriteWorldP))
        return;

    GetGWorld(&holdGWorld, &holdGDH);

    SWSetPortToFrame(spriteWorldP->windowFrameP);
    spriteWorldP->numTilesChanged = 0;

    (*spriteWorldP->screenDrawProc)(spriteWorldP->workFrameP,
                                    spriteWorldP->windowFrameP,
                                    &spriteWorldP->visScrollRect,
                                    &spriteWorldP->windowFrameP->frameRect);

    SW_SET_GWORLD(holdGWorld, holdGDH);
}

// i386 0x000b9062 ppc 0x000c4ff0
void SWUpdateSpriteWorld(SpriteWorldPtr spriteWorldP, Boolean updateWindow)
{
    UpdateRectStructPtr curRectStructP, nextRectStructP;
    register SpriteLayerPtr curSpriteLayerP;
    register SpritePtr curSpriteP;
    Rect tempRect;
    GWorldPtr holdGWorld;
    GDHandle holdGDH;
    short curTileLayer;
    DrawProcPtr saveScreenDrawProc;

    SW_ASSERT(spriteWorldP != NULL, 1421);
    SW_ASSERT(spriteWorldP->backFrameP->isFrameLocked, 1422);
    SW_ASSERT(spriteWorldP->workFrameP->isFrameLocked, 1423);
    SW_ASSERT(spriteWorldP->windowFrameP->isFrameLocked, 1424);

    if (!sw_depth_ok(spriteWorldP))
        return;

    saveScreenDrawProc = spriteWorldP->screenDrawProc;
    if (useLegacyRenderingPipeline)
        SWSetSpriteWorldScreenDrawProc(spriteWorldP, BlitPixieRectDrawProc);
    else
        SWSetSpriteWorldScreenDrawProc(spriteWorldP, SWCopyBitsDrawProc);

    GetGWorld(&holdGWorld, &holdGDH);

    gSWCurrentSpriteWorld = spriteWorldP;
    SWIsWindowInForeground(spriteWorldP);

    SWSetPortToFrame(spriteWorldP->workFrameP);
    (*spriteWorldP->offscreenDrawProc)(spriteWorldP->backFrameP,
                                       spriteWorldP->workFrameP,
                                       &spriteWorldP->backFrameP->frameRect,
                                       &spriteWorldP->workFrameP->frameRect);

    if (spriteWorldP->postEraseCallBack != NULL)
        (*spriteWorldP->postEraseCallBack)(spriteWorldP);

    curSpriteLayerP = spriteWorldP->headSpriteLayerP;
    curTileLayer = 0;

    while (curSpriteLayerP != NULL) {
        curSpriteP = curSpriteLayerP->headSpriteP;

        if (curSpriteLayerP->tileLayer > curTileLayer)
            curTileLayer = curSpriteLayerP->tileLayer;

        while (curSpriteP != NULL) {
            if (curSpriteP->curFrameP != NULL) {
                curSpriteP->tileDepth = curTileLayer;

                if (curSpriteP->isVisible && curSpriteP->curFrameP->isFrameLocked) {
                    gSWCurrentSpriteBeingDrawn = curSpriteP;

                    (*curSpriteP->frameDrawProc)(curSpriteP->curFrameP,
                                                 spriteWorldP->workFrameP,
                                                 &curSpriteP->curFrameP->frameRect,
                                                 &curSpriteP->destFrameRect);

                    gSWCurrentSpriteBeingDrawn = NULL;
                    if (spriteWorldP->tilingIsOn &&
                        curSpriteP->tileDepth <= spriteWorldP->lastActiveTileLayer) {
                        tempRect = curSpriteP->destFrameRect;

                        if (tempRect.left < spriteWorldP->visScrollRect.left)
                            tempRect.left = spriteWorldP->visScrollRect.left;
                        if (tempRect.right > spriteWorldP->visScrollRect.right)
                            tempRect.right = spriteWorldP->visScrollRect.right;
                        if (tempRect.top < spriteWorldP->visScrollRect.top)
                            tempRect.top = spriteWorldP->visScrollRect.top;
                        if (tempRect.bottom > spriteWorldP->visScrollRect.bottom)
                            tempRect.bottom = spriteWorldP->visScrollRect.bottom;

                        SWDrawTilesAboveSprite(spriteWorldP, &tempRect, curSpriteP->tileDepth);
                    }
                }

                curSpriteP->deltaFrameRect = curSpriteP->destFrameRect;
                curSpriteP->oldFrameRect = curSpriteP->destFrameRect;

                curSpriteP->needsToBeDrawn = false;
                curSpriteP->needsToBeErased = false;
                curSpriteP->onTop = false;
            }

            curSpriteP = curSpriteP->nextSpriteP;
        }

        if (curSpriteLayerP->layerCallBack != NULL)
            (*curSpriteLayerP->layerCallBack)(spriteWorldP);

        curSpriteLayerP = curSpriteLayerP->nextSpriteLayerP;
    }

    if (spriteWorldP->postDrawCallBack != NULL)
        (*spriteWorldP->postDrawCallBack)(spriteWorldP);

    if (updateWindow) {
        SWSetPortToFrame(spriteWorldP->windowFrameP);

        CopyBits(GetPortBitMapForCopyBits(spriteWorldP->workFrameP->framePort),
                 GetPortBitMapForCopyBits(spriteWorldP->windowFrameP->framePort),
                 &spriteWorldP->visScrollRect, &spriteWorldP->windowFrameP->frameRect,
                 srcCopy, NULL);

        if (!useLegacyRenderingPipeline)
            QDFlushPortBuffer(spriteWorldP->windowFrameP->framePort, NULL);
    }

    nextRectStructP = spriteWorldP->headUpdateRectP;
    while (nextRectStructP != NULL) {
        curRectStructP = nextRectStructP;
        nextRectStructP = curRectStructP->nextRectStructP;
        DisposePtr((Ptr)curRectStructP);
    }
    spriteWorldP->headUpdateRectP = NULL;

    spriteWorldP->numTilesChanged = 0;

    SWSetSpriteWorldScreenDrawProc(spriteWorldP, saveScreenDrawProc);

    gSWCurrentSpriteWorld = NULL;

    SW_SET_GWORLD(holdGWorld, holdGDH);
}

// i386 0x000b8957 ppc 0x000c485c
void SWProcessSpriteWorld(SpriteWorldPtr spriteWorldP)
{
    UnsignedWide curMicroseconds;
    register unsigned long millisecDifference;
    register SpriteLayerPtr curSpriteLayerP;
    register SpritePtr curSpriteP, nextSpriteP;
    register FramePtr newFrameP;

    SW_ASSERT(spriteWorldP != NULL, 1602);

    gSWCurrentSpriteWorld = spriteWorldP;

    Microseconds(&curMicroseconds);
    if (curMicroseconds.hi > spriteWorldP->lastMicroseconds.hi) {
        millisecDifference =
            (0xffffffff - (spriteWorldP->lastMicroseconds.lo - curMicroseconds.lo)) / 1000;
    } else {
        millisecDifference = (curMicroseconds.lo - spriteWorldP->lastMicroseconds.lo) / 1000;
    }

    if (millisecDifference > 0) {
        spriteWorldP->runningTimeCount += millisecDifference;
        spriteWorldP->lastMicroseconds.lo = curMicroseconds.lo;
        spriteWorldP->lastMicroseconds.hi = curMicroseconds.hi;
    }

    if ((spriteWorldP->runningTimeCount - spriteWorldP->timeOfLastFrame >=
            spriteWorldP->fpsTimeInterval)) {
        spriteWorldP->frameHasOccurred = true;
        spriteWorldP->timeOfLastFrame = spriteWorldP->runningTimeCount;
    } else {
        spriteWorldP->frameHasOccurred = false;
        return;
    }

    if (spriteWorldP->deadSpriteLayerP->headSpriteP != NULL) {
        SWFindSpritesToBeRemoved(spriteWorldP);
    }

    if (spriteWorldP->tileChangeProc != NULL) {
        (*spriteWorldP->tileChangeProc)(spriteWorldP);
    }

    spriteWorldP->thereAreNonScrollingLayers = false;

    curSpriteLayerP = spriteWorldP->headSpriteLayerP;

    while (curSpriteLayerP != NULL) {
        if (curSpriteLayerP->layerIsNonScrolling) {
            spriteWorldP->thereAreNonScrollingLayers = true;
        } else if (!curSpriteLayerP->isPaused) {
            curSpriteP = curSpriteLayerP->headSpriteP;

            while (curSpriteP != NULL) {
                nextSpriteP = curSpriteP->nextSpriteP;

                if (curSpriteP->curFrameP != NULL) {
                    if (!curSpriteP->curFrameP->isFrameLocked)
                        SWLockFrame(curSpriteP->curFrameP);

                    if (curSpriteP->frameTimeInterval >= 0 &&
                        (spriteWorldP->runningTimeCount - curSpriteP->timeOfLastFrameChange) >=
                        curSpriteP->frameTimeInterval && curSpriteP->curFrameP->isFrameLocked) {
                        register long currentFrameIndex;

                        curSpriteP->timeOfLastFrameChange = spriteWorldP->runningTimeCount;

                        currentFrameIndex = curSpriteP->curFrameIndex;
                        currentFrameIndex += curSpriteP->frameAdvance;

                        if (currentFrameIndex < curSpriteP->firstFrameIndex) {
                            if (curSpriteP->frameAdvanceMode == kSWWrapAroundMode) {
                                currentFrameIndex = curSpriteP->lastFrameIndex;
                            } else {
                                curSpriteP->frameAdvance = -curSpriteP->frameAdvance;
                                currentFrameIndex += curSpriteP->frameAdvance;
                                currentFrameIndex += curSpriteP->frameAdvance;
                            }
                        } else if (currentFrameIndex > curSpriteP->lastFrameIndex) {
                            if (curSpriteP->frameAdvanceMode == kSWWrapAroundMode) {
                                currentFrameIndex = curSpriteP->firstFrameIndex;
                            } else {
                                curSpriteP->frameAdvance = -curSpriteP->frameAdvance;
                                currentFrameIndex += curSpriteP->frameAdvance;
                                currentFrameIndex += curSpriteP->frameAdvance;
                            }
                        }

                        curSpriteP->curFrameIndex = currentFrameIndex;

                        if (curSpriteP->frameChangeProc != NULL) {
                            newFrameP = curSpriteP->frameArray[currentFrameIndex];
                            (*curSpriteP->frameChangeProc)(curSpriteP, newFrameP,
                                    &curSpriteP->curFrameIndex);

                            if (curSpriteP->curFrameIndex < 0) {
                                curSpriteP->curFrameIndex = 0;
                            } else if (curSpriteP->curFrameIndex >= curSpriteP->maxFrames) {
                                curSpriteP->curFrameIndex = curSpriteP->maxFrames - 1;
                            }
                        }

                        newFrameP = curSpriteP->frameArray[curSpriteP->curFrameIndex];

                        if (curSpriteP->curFrameP != newFrameP) {
                            SWSetCurrentFrameIndex(curSpriteP, curSpriteP->curFrameIndex);
                        }
                    }

                    if (curSpriteP->moveTimeInterval >= 0 &&
                        (spriteWorldP->runningTimeCount - curSpriteP->timeOfLastMove) >=
                        curSpriteP->moveTimeInterval) {
                        curSpriteP->timeOfLastMove = spriteWorldP->runningTimeCount;

                        if (curSpriteP->spriteMoveProc != NULL) {
                            (*curSpriteP->spriteMoveProc)(curSpriteP);
                        }
                    }
                }
                curSpriteP = nextSpriteP;
            }
        }
        curSpriteLayerP = curSpriteLayerP->nextSpriteLayerP;
    }

    SWIsWindowInForeground(spriteWorldP);
    gSWCurrentSpriteWorld = NULL;
}

// i386 0x000b824e ppc 0x000c3e84
void SWProcessNonScrollingLayers(SpriteWorldPtr spriteWorldP)
{
    register SpriteLayerPtr curSpriteLayerP;

    if (spriteWorldP->thereAreNonScrollingLayers == false)
        return;

    curSpriteLayerP = spriteWorldP->headSpriteLayerP;

    while (curSpriteLayerP != NULL) {
        if (curSpriteLayerP->layerIsNonScrolling) {
            SWProcessSpriteLayer(spriteWorldP, curSpriteLayerP);
        }

        curSpriteLayerP = curSpriteLayerP->nextSpriteLayerP;
    }

    spriteWorldP->thereAreNonScrollingLayers = false;
}

// i386 0x000b80e1 ppc 0x000c3cb4
void SWProcessSpriteLayer(SpriteWorldPtr spriteWorldP, SpriteLayerPtr curSpriteLayerP)
{
    register SpritePtr curSpriteP, nextSpriteP;
    register FramePtr newFrameP;

    if (!curSpriteLayerP->isPaused) {
        curSpriteP = curSpriteLayerP->headSpriteP;

        while (curSpriteP != NULL) {
            nextSpriteP = curSpriteP->nextSpriteP;

            if (curSpriteP->frameTimeInterval >= 0 &&
                (spriteWorldP->runningTimeCount - curSpriteP->timeOfLastFrameChange) >=
                curSpriteP->frameTimeInterval && curSpriteP->curFrameP->isFrameLocked) {
                register long currentFrameIndex;

                curSpriteP->timeOfLastFrameChange = spriteWorldP->runningTimeCount;

                currentFrameIndex = curSpriteP->curFrameIndex;
                currentFrameIndex += curSpriteP->frameAdvance;

                if (currentFrameIndex < curSpriteP->firstFrameIndex) {
                    if (curSpriteP->frameAdvanceMode == kSWWrapAroundMode) {
                        currentFrameIndex = curSpriteP->lastFrameIndex;
                    } else {
                        curSpriteP->frameAdvance = -curSpriteP->frameAdvance;
                        currentFrameIndex += curSpriteP->frameAdvance;
                        currentFrameIndex += curSpriteP->frameAdvance;
                    }
                } else if (currentFrameIndex > curSpriteP->lastFrameIndex) {
                    if (curSpriteP->frameAdvanceMode == kSWWrapAroundMode) {
                        currentFrameIndex = curSpriteP->firstFrameIndex;
                    } else {
                        curSpriteP->frameAdvance = -curSpriteP->frameAdvance;
                        currentFrameIndex += curSpriteP->frameAdvance;
                        currentFrameIndex += curSpriteP->frameAdvance;
                    }
                }

                curSpriteP->curFrameIndex = currentFrameIndex;

                if (curSpriteP->frameChangeProc != NULL) {
                    newFrameP = curSpriteP->frameArray[currentFrameIndex];

                    (*curSpriteP->frameChangeProc)(curSpriteP, newFrameP,
                            &curSpriteP->curFrameIndex);

                    if (curSpriteP->curFrameIndex < 0) {
                        curSpriteP->curFrameIndex = 0;
                    } else if (curSpriteP->curFrameIndex >= curSpriteP->maxFrames) {
                        curSpriteP->curFrameIndex = curSpriteP->maxFrames - 1;
                    }
                }

                newFrameP = curSpriteP->frameArray[curSpriteP->curFrameIndex];

                if (curSpriteP->curFrameP != newFrameP) {
                    SWSetCurrentFrameIndex(curSpriteP, curSpriteP->curFrameIndex);
                }
            }

            if (curSpriteP->moveTimeInterval >= 0 &&
                (spriteWorldP->runningTimeCount - curSpriteP->timeOfLastMove) >=
                curSpriteP->moveTimeInterval) {
                curSpriteP->timeOfLastMove = spriteWorldP->runningTimeCount;

                if (curSpriteP->spriteMoveProc != NULL) {
                    (*curSpriteP->spriteMoveProc)(curSpriteP);
                }
            }

            curSpriteP = nextSpriteP;
        }
    }
}

// i386 0x000b95e6 ppc 0x000c5550
void SWAnimateSpriteWorld(SpriteWorldPtr spriteWorldP)
{
    SpriteLayerPtr curSpriteLayerP;
    SpritePtr curSpriteP;
    SpritePtr headActiveSpriteP = NULL;
    SpritePtr headIdleSpriteP = NULL;
    SpritePtr curActiveSpriteP = NULL;
    SpritePtr curIdleSpriteP = NULL;
    Rect screenDestRect;
    Rect oldScreenDestRect;
    short curTileLayer;

    SW_ASSERT(spriteWorldP != NULL, 1960);
    SW_ASSERT(spriteWorldP->backFrameP->isFrameLocked, 1961);
    SW_ASSERT(spriteWorldP->workFrameP->isFrameLocked, 1962);
    SW_ASSERT(spriteWorldP->windowFrameP->isFrameLocked, 1963);

    if (!sw_depth_ok(spriteWorldP))
        return;

    gSWCurrentSpriteWorld = spriteWorldP;

    if (!spriteWorldP->frameHasOccurred)
        return;

    if (spriteWorldP->deadSpriteLayerP->headSpriteP != NULL)
        SWAddSpriteLayer(spriteWorldP, spriteWorldP->deadSpriteLayerP);

    SWSetPortToFrame(spriteWorldP->workFrameP);

    MyProfileEnter(17);

    curSpriteLayerP = spriteWorldP->headSpriteLayerP;
    curTileLayer = 0;

    while (curSpriteLayerP != NULL) {
        curSpriteP = curSpriteLayerP->headSpriteP;

        if (curSpriteLayerP->tileLayer > curTileLayer)
            curTileLayer = curSpriteLayerP->tileLayer;

        while (curSpriteP != NULL) {
            if (curSpriteP->curFrameP) {
                curSpriteP->tileDepth = curTileLayer;

                if (curSpriteP->curFrameP->isFrameLocked) {
                    if ((curSpriteP->needsToBeDrawn && curSpriteP->isVisible) ||
                        curSpriteP->needsToBeErased) {
                        if (headActiveSpriteP == NULL)
                            headActiveSpriteP = curSpriteP;

                        if (curActiveSpriteP != NULL)
                            curActiveSpriteP->nextActiveSpriteP = curSpriteP;

                        curActiveSpriteP = curSpriteP;

                        if (curSpriteP->justBecameVisible) {
                            if (!curSpriteP->needsToBeErased) {
                                curSpriteP->oldFrameRect = curSpriteP->destFrameRect;
                            }

                            curSpriteP->justBecameVisible = false;
                        }

                        curSpriteP->splitDeltaRect = false;

                        curSpriteP->deltaFrameRect.top =
                            SW_MIN(curSpriteP->oldFrameRect.top, curSpriteP->destFrameRect.top);
                        curSpriteP->deltaFrameRect.left =
                            SW_MIN(curSpriteP->oldFrameRect.left, curSpriteP->destFrameRect.left);
                        curSpriteP->deltaFrameRect.bottom =
                            SW_MAX(curSpriteP->oldFrameRect.bottom, curSpriteP->destFrameRect.bottom);
                        curSpriteP->deltaFrameRect.right =
                            SW_MAX(curSpriteP->oldFrameRect.right, curSpriteP->destFrameRect.right);
                        {
                            short temp;

                            curSpriteP->deltaFrameRect.left &=
                                    (spriteWorldP->workFrameP->leftAlignFactor);

                            temp = curSpriteP->deltaFrameRect.right &
                                spriteWorldP->workFrameP->rightAlignFactor;
                            if (temp != 0) {
                                curSpriteP->deltaFrameRect.right +=
                                        (spriteWorldP->workFrameP->rightAlignFactor + 1) - temp;
                            }

                            curSpriteP->oldFrameRect.left &=
                                (spriteWorldP->workFrameP->leftAlignFactor);

                            temp = curSpriteP->oldFrameRect.right &
                                spriteWorldP->workFrameP->rightAlignFactor;
                            if (temp != 0) {
                                curSpriteP->oldFrameRect.right +=
                                    (spriteWorldP->workFrameP->rightAlignFactor + 1) - temp;
                            }
                        }

                        if ((long)(curSpriteP->deltaFrameRect.right - curSpriteP->deltaFrameRect.left) *
                            (curSpriteP->deltaFrameRect.bottom - curSpriteP->deltaFrameRect.top) >
                            (long)(curSpriteP->oldFrameRect.right - curSpriteP->oldFrameRect.left) *
                            (curSpriteP->oldFrameRect.bottom - curSpriteP->oldFrameRect.top) * 2) {
                            curSpriteP->splitDeltaRect = true;
                        }

                        if (!curSpriteP->onTop || curSpriteP->needsToBeErased) {
                            if (curSpriteP->oldFrameRect.left <=
                                    spriteWorldP->workFrameP->frameRect.right &&
                                curSpriteP->oldFrameRect.right >=
                                    spriteWorldP->workFrameP->frameRect.left &&
                                curSpriteP->oldFrameRect.bottom >=
                                    spriteWorldP->workFrameP->frameRect.top &&
                                curSpriteP->oldFrameRect.top <=
                                    spriteWorldP->workFrameP->frameRect.bottom) {
                                (*spriteWorldP->offscreenDrawProc)(
                                        spriteWorldP->backFrameP,
                                        spriteWorldP->workFrameP,
                                        &curSpriteP->oldFrameRect,
                                        &curSpriteP->oldFrameRect);
                            }
                        }
                    } else if (curSpriteP->isVisible && !curSpriteP->onTop) {
                        if (headIdleSpriteP == NULL)
                            headIdleSpriteP = curSpriteP;

                        if (curIdleSpriteP != NULL)
                            curIdleSpriteP->nextIdleSpriteP = curSpriteP;

                        curIdleSpriteP = curSpriteP;
                    }
                }
            }

            curSpriteP = curSpriteP->nextSpriteP;
        }

        curSpriteLayerP = curSpriteLayerP->nextSpriteLayerP;
    }

    MyProfileExit(17);

    if (curActiveSpriteP != NULL)
        curActiveSpriteP->nextActiveSpriteP = NULL;

    if (curIdleSpriteP != NULL)
        curIdleSpriteP->nextIdleSpriteP = NULL;

    if (spriteWorldP->postEraseCallBack != NULL)
        (*spriteWorldP->postEraseCallBack)(spriteWorldP);

    MyProfileEnter(18);

    curSpriteLayerP = spriteWorldP->headSpriteLayerP;

    while (curSpriteLayerP != NULL) {
        curSpriteP = curSpriteLayerP->headSpriteP;

        while (curSpriteP != NULL) {
            if (curSpriteP->isVisible) {
                if (curSpriteP->needsToBeDrawn) {
                    if (curSpriteP->destFrameRect.left <=
                            spriteWorldP->workFrameP->frameRect.right &&
                        curSpriteP->destFrameRect.right >=
                            spriteWorldP->workFrameP->frameRect.left &&
                        curSpriteP->destFrameRect.bottom >=
                            spriteWorldP->workFrameP->frameRect.top &&
                        curSpriteP->destFrameRect.top <=
                            spriteWorldP->workFrameP->frameRect.bottom) {
                        gSWCurrentSpriteBeingDrawn = curSpriteP;

                        (*curSpriteP->frameDrawProc)(
                                curSpriteP->curFrameP,
                                spriteWorldP->workFrameP,
                                &curSpriteP->curFrameP->frameRect,
                                &curSpriteP->destFrameRect);

                        gSWCurrentSpriteBeingDrawn = NULL;
                    }
                } else {
                    SWCheckIdleSpriteOverlap(spriteWorldP, curSpriteP, headActiveSpriteP);
                }
            }

            curSpriteP = curSpriteP->nextSpriteP;
        }

        if (curSpriteLayerP->layerCallBack != NULL)
            (*curSpriteLayerP->layerCallBack)(spriteWorldP);

        curSpriteLayerP = curSpriteLayerP->nextSpriteLayerP;
    }

    MyProfileExit(18);

    if (spriteWorldP->postDrawCallBack != NULL)
        (*spriteWorldP->postDrawCallBack)(spriteWorldP);

    MyProfileEnter(19);

    SWSetPortToFrame(spriteWorldP->windowFrameP);

    curSpriteP = headActiveSpriteP;

    if (spriteWorldP->fastBlit) {
        while (curSpriteP != NULL && AreWeFrontProcess()) {
            if (curSpriteP->splitDeltaRect) {
                screenDestRect = curSpriteP->destFrameRect;

                oldScreenDestRect = curSpriteP->oldFrameRect;

                oldScreenDestRect.left += spriteWorldP->windRect.left;
                oldScreenDestRect.right += spriteWorldP->windRect.left;
                oldScreenDestRect.top += spriteWorldP->windRect.top;
                oldScreenDestRect.bottom += spriteWorldP->windRect.top;
            } else {
                screenDestRect = curSpriteP->deltaFrameRect;
            }

            screenDestRect.left += spriteWorldP->windRect.left;
            screenDestRect.right += spriteWorldP->windRect.left;
            screenDestRect.top += spriteWorldP->windRect.top;
            screenDestRect.bottom += spriteWorldP->windRect.top;

            if (screenDestRect.left <= spriteWorldP->windowFrameP->frameRect.right &&
                screenDestRect.right >= spriteWorldP->windowFrameP->frameRect.left &&
                screenDestRect.bottom >= spriteWorldP->windowFrameP->frameRect.top &&
                screenDestRect.top <= spriteWorldP->windowFrameP->frameRect.bottom) {
                if (curSpriteP->splitDeltaRect) {
                    if (useLegacyRenderingPipeline)
                        BlitPixieRectDrawProc(spriteWorldP->workFrameP, spriteWorldP->windowFrameP,
                                              &curSpriteP->destFrameRect, &screenDestRect);
                    else
                        SWCopyBitsDrawProc(spriteWorldP->workFrameP, spriteWorldP->windowFrameP,
                                           &curSpriteP->destFrameRect, &screenDestRect);
                } else {
                    if (useLegacyRenderingPipeline)
                        BlitPixieRectDrawProc(spriteWorldP->workFrameP, spriteWorldP->windowFrameP,
                                              &curSpriteP->deltaFrameRect, &screenDestRect);
                    else
                        SWCopyBitsDrawProc(spriteWorldP->workFrameP, spriteWorldP->windowFrameP,
                                           &curSpriteP->deltaFrameRect, &screenDestRect);
                }
            }

            if (curSpriteP->splitDeltaRect) {
                if (oldScreenDestRect.left <= spriteWorldP->windowFrameP->frameRect.right &&
                    oldScreenDestRect.right >= spriteWorldP->windowFrameP->frameRect.left &&
                    oldScreenDestRect.bottom >= spriteWorldP->windowFrameP->frameRect.top &&
                    oldScreenDestRect.top <= spriteWorldP->windowFrameP->frameRect.bottom) {
                    if (useLegacyRenderingPipeline)
                        BlitPixieRectDrawProc(spriteWorldP->workFrameP, spriteWorldP->windowFrameP,
                                              &curSpriteP->oldFrameRect, &oldScreenDestRect);
                    else {
                        SWSetPortToFrame(spriteWorldP->windowFrameP);
                        SWCopyBitsDrawProc(spriteWorldP->workFrameP, spriteWorldP->windowFrameP,
                                           &curSpriteP->oldFrameRect, &oldScreenDestRect);
                    }
                }
            }

            curSpriteP->deltaFrameRect = curSpriteP->destFrameRect;

            curSpriteP->oldFrameRect = curSpriteP->destFrameRect;

            curSpriteP->needsToBeDrawn = false;
            curSpriteP->needsToBeErased = false;
            curSpriteP->onTop = false;

            curSpriteP = curSpriteP->nextActiveSpriteP;
        }
    }

    spriteWorldP->numTilesChanged = 0;

    if (spriteWorldP->deadSpriteLayerP->headSpriteP != NULL)
        SWRemoveSpriteLayer(spriteWorldP, spriteWorldP->deadSpriteLayerP);

    MyProfileExit(19);

    gSWCurrentSpriteWorld = NULL;
}

// i386 0x000b82a0 ppc 0x000c3efc
void SWCheckIdleSpriteOverlap(
    SpriteWorldPtr spriteWorldP,
    SpritePtr idleSpriteP,
    SpritePtr headActiveSpriteP)
{
    register SpritePtr activeSpriteP = headActiveSpriteP;
    Rect srcSectRect, dstSectRect;

    while (activeSpriteP != NULL) {
        if ((idleSpriteP->oldFrameRect.top < activeSpriteP->deltaFrameRect.bottom) &&
             (idleSpriteP->oldFrameRect.bottom > activeSpriteP->deltaFrameRect.top) &&
             (idleSpriteP->oldFrameRect.left < activeSpriteP->deltaFrameRect.right) &&
             (idleSpriteP->oldFrameRect.right > activeSpriteP->deltaFrameRect.left)) {
            dstSectRect.left =
                    SW_MAX(idleSpriteP->destFrameRect.left, activeSpriteP->deltaFrameRect.left);
            dstSectRect.top =
                    SW_MAX(idleSpriteP->destFrameRect.top, activeSpriteP->deltaFrameRect.top);
            dstSectRect.right =
                    SW_MIN(idleSpriteP->destFrameRect.right, activeSpriteP->deltaFrameRect.right);
            dstSectRect.bottom =
                    SW_MIN(idleSpriteP->destFrameRect.bottom, activeSpriteP->deltaFrameRect.bottom);

            srcSectRect = idleSpriteP->curFrameP->frameRect;

            srcSectRect.left += (dstSectRect.left - idleSpriteP->destFrameRect.left);
            srcSectRect.top += (dstSectRect.top - idleSpriteP->destFrameRect.top);
            srcSectRect.right -= (idleSpriteP->destFrameRect.right - dstSectRect.right);
            srcSectRect.bottom -= (idleSpriteP->destFrameRect.bottom - dstSectRect.bottom);

            gSWCurrentSpriteBeingDrawn = idleSpriteP;

            (*idleSpriteP->frameDrawProc)(
                    idleSpriteP->curFrameP,
                    spriteWorldP->workFrameP,
                    &srcSectRect,
                    &dstSectRect);

            gSWCurrentSpriteBeingDrawn = NULL;
            if (spriteWorldP->tilingIsOn &&
                idleSpriteP->tileDepth <= spriteWorldP->lastActiveTileLayer) {
                if (dstSectRect.left < spriteWorldP->visScrollRect.left)
                    dstSectRect.left = spriteWorldP->visScrollRect.left;
                if (dstSectRect.right > spriteWorldP->visScrollRect.right)
                    dstSectRect.right = spriteWorldP->visScrollRect.right;
                if (dstSectRect.top < spriteWorldP->visScrollRect.top)
                    dstSectRect.top = spriteWorldP->visScrollRect.top;
                if (dstSectRect.bottom > spriteWorldP->visScrollRect.bottom)
                    dstSectRect.bottom = spriteWorldP->visScrollRect.bottom;

                SWDrawTilesAboveSprite(spriteWorldP, &dstSectRect, idleSpriteP->tileDepth);
            }
        }

        activeSpriteP = activeSpriteP->nextActiveSpriteP;
    }
}

// i386 0x000b844f ppc 0x000c4110
void SWCheckIdleSpritesWithTiles(SpriteWorldPtr spriteWorldP, SpritePtr headIdleSpriteP)
{
    Rect srcSectRect, dstSectRect;
    register SpritePtr idleSpriteP;
    short srcHorizOffset;
    short srcVertOffset;
    Rect *changedRectP;
    short index;

    changedRectP = spriteWorldP->changedTiles;
    for (index = 0; index < spriteWorldP->numTilesChanged; index++, changedRectP++) {
        idleSpriteP = headIdleSpriteP;

        while (idleSpriteP != NULL) {
            if ((idleSpriteP->oldFrameRect.top < changedRectP->bottom) &&
                 (idleSpriteP->oldFrameRect.bottom > changedRectP->top) &&
                 (idleSpriteP->oldFrameRect.left < changedRectP->right) &&
                 (idleSpriteP->oldFrameRect.right > changedRectP->left)) {
                dstSectRect.left =
                        SW_MAX(idleSpriteP->oldFrameRect.left, changedRectP->left);
                dstSectRect.top =
                        SW_MAX(idleSpriteP->oldFrameRect.top, changedRectP->top);
                dstSectRect.right =
                        SW_MIN(idleSpriteP->oldFrameRect.right, changedRectP->right);
                dstSectRect.bottom =
                        SW_MIN(idleSpriteP->oldFrameRect.bottom, changedRectP->bottom);

                srcSectRect = dstSectRect;

                srcHorizOffset = idleSpriteP->curFrameP->frameRect.left;
                srcVertOffset = idleSpriteP->curFrameP->frameRect.top;

                srcSectRect.left -= (idleSpriteP->oldFrameRect.left - srcHorizOffset);
                srcSectRect.right -= (idleSpriteP->oldFrameRect.left - srcHorizOffset);
                srcSectRect.top -= (idleSpriteP->oldFrameRect.top - srcVertOffset);
                srcSectRect.bottom -= (idleSpriteP->oldFrameRect.top - srcVertOffset);

                gSWCurrentSpriteBeingDrawn = idleSpriteP;

                (*idleSpriteP->frameDrawProc)(
                        idleSpriteP->curFrameP,
                        spriteWorldP->workFrameP,
                        &srcSectRect,
                        &dstSectRect);

                gSWCurrentSpriteBeingDrawn = NULL;

                if (spriteWorldP->tilingIsOn &&
                    idleSpriteP->tileDepth <= spriteWorldP->lastActiveTileLayer) {
                    dstSectRect.top += spriteWorldP->vertScrollRectOffset;
                    dstSectRect.bottom += spriteWorldP->vertScrollRectOffset;
                    dstSectRect.left += spriteWorldP->horizScrollRectOffset;
                    dstSectRect.right += spriteWorldP->horizScrollRectOffset;
                    SWDrawTilesAboveSprite(spriteWorldP, &dstSectRect, idleSpriteP->tileDepth);
                }
            }

            idleSpriteP = idleSpriteP->nextIdleSpriteP;
        }
    }
}

// i386 0x000b85e7 ppc 0x000c435c
void SWCheckIdleSpritesWithRects(SpriteWorldPtr spriteWorldP, SpritePtr headIdleSpriteP)
{
    UpdateRectStructPtr curRectStructP;
    register SpritePtr idleSpriteP;
    Rect srcSectRect, dstSectRect;
    short srcHorizOffset;
    short srcVertOffset;
    Rect *changedRectP;

    curRectStructP = spriteWorldP->headUpdateRectP;

    while (curRectStructP != NULL) {
        changedRectP = &curRectStructP->updateRect;
        idleSpriteP = headIdleSpriteP;

        while (idleSpriteP != NULL) {
            if ((idleSpriteP->oldFrameRect.top < changedRectP->bottom) &&
                 (idleSpriteP->oldFrameRect.bottom > changedRectP->top) &&
                 (idleSpriteP->oldFrameRect.left < changedRectP->right) &&
                 (idleSpriteP->oldFrameRect.right > changedRectP->left)) {
                dstSectRect.left =
                    SW_MAX(idleSpriteP->oldFrameRect.left, changedRectP->left);
                dstSectRect.top =
                    SW_MAX(idleSpriteP->oldFrameRect.top, changedRectP->top);
                dstSectRect.right =
                    SW_MIN(idleSpriteP->oldFrameRect.right, changedRectP->right);
                dstSectRect.bottom =
                    SW_MIN(idleSpriteP->oldFrameRect.bottom, changedRectP->bottom);

                srcSectRect = dstSectRect;

                srcHorizOffset = idleSpriteP->curFrameP->frameRect.left;
                srcVertOffset = idleSpriteP->curFrameP->frameRect.top;

                srcSectRect.left -= (idleSpriteP->oldFrameRect.left - srcHorizOffset);
                srcSectRect.right -= (idleSpriteP->oldFrameRect.left - srcHorizOffset);
                srcSectRect.top -= (idleSpriteP->oldFrameRect.top - srcVertOffset);
                srcSectRect.bottom -= (idleSpriteP->oldFrameRect.top - srcVertOffset);

                gSWCurrentSpriteBeingDrawn = idleSpriteP;

                (*idleSpriteP->frameDrawProc)(
                        idleSpriteP->curFrameP,
                        spriteWorldP->workFrameP,
                        &srcSectRect,
                        &dstSectRect);

                gSWCurrentSpriteBeingDrawn = NULL;

                if (spriteWorldP->tilingIsOn &&
                    idleSpriteP->tileDepth <= spriteWorldP->lastActiveTileLayer) {
                    dstSectRect.top += spriteWorldP->vertScrollRectOffset;
                    dstSectRect.bottom += spriteWorldP->vertScrollRectOffset;
                    dstSectRect.left += spriteWorldP->horizScrollRectOffset;
                    dstSectRect.right += spriteWorldP->horizScrollRectOffset;
                    SWDrawTilesAboveSprite(spriteWorldP, &dstSectRect, idleSpriteP->tileDepth);
                }
            }

            idleSpriteP = idleSpriteP->nextIdleSpriteP;
        }

        curRectStructP = curRectStructP->nextRectStructP;
    }
}

// i386 0x000b8042 ppc 0x000c3be8
void SWFindSpritesToBeRemoved(SpriteWorldPtr spriteWorldP)
{
    SpritePtr curSpriteP, nextSpriteP;

    curSpriteP = spriteWorldP->deadSpriteLayerP->headSpriteP;

    while (curSpriteP != NULL) {
        nextSpriteP = curSpriteP->nextSpriteP;

        SW_ASSERT(curSpriteP->spriteRemoval != kSWDontRemoveSprite, 2600);

        if (curSpriteP->needsToBeErased == false) {
            SWRemoveSprite(curSpriteP);

            if (curSpriteP->spriteRemoval == kSWRemoveAndDisposeSprite)
                SWDisposeSprite(&curSpriteP);
            else
                curSpriteP->spriteRemoval = kSWDontRemoveSprite;
        }

        curSpriteP = nextSpriteP;
    }
}

// i386 0x000b8758 ppc 0x000c4594
OSErr SWFlagRectAsChanged(SpriteWorldPtr spriteWorldP, Rect *theChangedRect)
{
    UpdateRectStructPtr curRectStructP, newUpdateRectP;
    short temp;
    OSErr err = noErr;

    theChangedRect->left &= (spriteWorldP->workFrameP->leftAlignFactor);

    temp = theChangedRect->right & spriteWorldP->workFrameP->rightAlignFactor;
    if (temp != 0) {
        theChangedRect->right += (spriteWorldP->workFrameP->rightAlignFactor + 1) - temp;
    }

    newUpdateRectP = (UpdateRectStructPtr)NewPtr(sizeof(UpdateRectStruct));
    if (newUpdateRectP != NULL) {
        newUpdateRectP->updateRect = *theChangedRect;
        newUpdateRectP->nextRectStructP = NULL;

        if (spriteWorldP->headUpdateRectP == NULL) {
            spriteWorldP->headUpdateRectP = newUpdateRectP;
        } else {
            curRectStructP = spriteWorldP->headUpdateRectP;
            while (curRectStructP->nextRectStructP != NULL) {
                curRectStructP = curRectStructP->nextRectStructP;
            }
            curRectStructP->nextRectStructP = newUpdateRectP;
        }
    }
    else {
        err = MemError();
    }

    return err;
}

// i386 0x000b87e2 ppc 0x000c4688
OSErr SWFlagScrollingRectAsChanged(SpriteWorldPtr spriteWorldP, Rect* theChangedRect)
{
    UpdateRectStructPtr curRectStructP,
                            newUpdateRectP;
    OSErr err = noErr;

    newUpdateRectP = (UpdateRectStructPtr)NewPtr(sizeof(UpdateRectStruct));
    if (newUpdateRectP != NULL) {
        newUpdateRectP->updateRect = *theChangedRect;
        newUpdateRectP->nextRectStructP = NULL;

        if (spriteWorldP->headUpdateRectP == NULL) {
            spriteWorldP->headUpdateRectP = newUpdateRectP;
        } else {
            curRectStructP = spriteWorldP->headUpdateRectP;
            while (curRectStructP->nextRectStructP != NULL) {
                curRectStructP = curRectStructP->nextRectStructP;
            }
            curRectStructP->nextRectStructP = newUpdateRectP;
        }
    } else {
        err = MemError();
    }

    return err;
}

// i386 0x000b8842 ppc 0x000c4738
void SWSetCleanUpSpriteWorld(SpriteWorldPtr spriteWorldP)
{
    gSWCleanUpSpriteWorldP = spriteWorldP;
}

// i386 0x000b884f ppc 0x000c4744
void SWSetCleanUpFunction(CleanUpCallBackPtr callBackP)
{
    gSWCleanUpCallBackP = callBackP;
}

// i386 0x000b885c ppc 0x000c4750
unsigned long SWGetSpriteWorldVersion(void)
{
    return 0x02318000; /* a NumVersion: 2.3.1, final */
}

// i386 0x000b88cd ppc 0x000c47c8
Boolean SWIsWindowInForeground(SpriteWorldPtr spriteWorldP)
{
    if (!AreWeFrontProcess()) {
        spriteWorldP->fastBlit = false;
    } else if (FrontWindow() != NULL) {
        if (spriteWorldP->windowFrameP->framePort == GetWindowGrafPort(FrontWindow())) {
            GetWindowRegion(FrontWindow(), kWindowContentRgn, spriteWorldP->windowRgn);
            if (EmptyRgn(spriteWorldP->windowRgn))
                spriteWorldP->fastBlit = false;
            else
                spriteWorldP->fastBlit = true;
        } else {
            spriteWorldP->fastBlit = false;
        }
    } else {
        spriteWorldP->fastBlit = false;
    }

    return spriteWorldP->fastBlit;
}

// i386 0x000b8866 ppc 0x000c475c
Boolean AreWeFrontProcess(void)
{
    ProcessSerialNumber currentPSN, frontPSN;
    Boolean sameProcess;

    if (GetCurrentProcess(&currentPSN) == procNotFound)
        return true;
    if (GetFrontProcess(&frontPSN) == procNotFound)
        return true;
    SameProcess(&currentPSN, &frontPSN, &sameProcess);
    return sameProcess;
}

// i386 0x000b8c09 ppc 0x000c4ba4
void SWHideAllSprites(SpriteWorldPtr spriteWorldP)
{
    SpriteLayerPtr curSpriteLayerP;
    SpritePtr curSpriteP;

    SW_ASSERT(spriteWorldP != NULL, 2823);
    SW_ASSERT(spriteWorldP->backFrameP->isFrameLocked, 2824);
    SW_ASSERT(spriteWorldP->workFrameP->isFrameLocked, 2825);
    SW_ASSERT(spriteWorldP->windowFrameP->isFrameLocked, 2826);

    curSpriteLayerP = spriteWorldP->headSpriteLayerP;

    while (curSpriteLayerP != NULL) {
        curSpriteP = curSpriteLayerP->headSpriteP;

        while (curSpriteP != NULL) {
            if (curSpriteP->curFrameP != NULL && curSpriteP->isVisible)
                SWSetSpriteVisible(curSpriteP, false);

            curSpriteP = curSpriteP->nextSpriteP;
        }

        curSpriteLayerP = curSpriteLayerP->nextSpriteLayerP;
    }
}

// i386 0x000b7f97 ppc 0x000c3b44
Boolean sw_depth_ok(SpriteWorldPtr spriteWorldP)
{
    if (useLegacyRenderingPipeline && spriteWorldP->mainSWGDH != NULL) {
        PixMapHandle basePixMap = (**spriteWorldP->mainSWGDH).gdPMap;
        Rect deviceRect;

        if ((**basePixMap).pixelSize != spriteWorldP->pixelDepth)
            return false;
        deviceRect = (**basePixMap).bounds;
        if (deviceRect.right - deviceRect.left !=
                mainDeviceInitBounds.right - mainDeviceInitBounds.left ||
            deviceRect.bottom - deviceRect.top !=
                mainDeviceInitBounds.bottom - mainDeviceInitBounds.top)
            return false;
    }
    return true;
}
