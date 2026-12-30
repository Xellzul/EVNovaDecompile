/* SpriteWorld's SpriteWorld.c: draws all layers offscreen, then what has changed to the screen */
#include <stddef.h>

#include "macport.h"
#include "gametypes.h"
#include "shipobj.h"
#include "spriteworld.h"
#include "burger.h"
#include "render.h"
#include "game.h"

#define SW_FILE "SpriteWorld.c"

// FUNCTION: EVNOVA 0x00477910
OSErr SWCreateSpriteWorldFromWindow(SpriteWorldPtr *spriteWorldP, CWindowPtr srcWindowP,
                                    Rect *worldRectP, Rect *offscreenRectP, short maxDepth)
{
    OSErr err = noErr;
    FramePtr windowFrameP, backFrameP, workFrameP;
    Rect tempRect, globalRect, windRect;
    GDHandle mainGDH;
    short depth;

    *spriteWorldP = NULL;
    windowFrameP = backFrameP = workFrameP = NULL;

    SetPortWindowPort(srcWindowP);

    windRect = (worldRectP == NULL) ? *GetCWindowPortRect((WindowRef)srcWindowP) : *worldRectP;

    mainGDH = GetMainDevice();
    depth = 16;

    if (offscreenRectP == NULL)
        tempRect = windRect;
    else
        tempRect = *offscreenRectP;

    OffsetRect(&tempRect, -tempRect.left, -tempRect.top);

    if (err == noErr) {
        err = SWCreateWindowFrame(srcWindowP, &windowFrameP, &windRect, tempRect.bottom);
    }

    if (err == noErr) {
        err = SWCreateFrame(mainGDH, &backFrameP, &tempRect, depth, kCreateGWorld);
    }

    if (err == noErr) {
        err = SWCreateFrame(mainGDH, &workFrameP, &tempRect, depth, kCreateGWorld);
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

// FUNCTION: EVNOVA 0x00477af0
void SWExitSpriteWorld(void)
{
}

// FUNCTION: EVNOVA 0x00477b00
void SWAddSpriteLayer(SpriteWorldPtr spriteWorldP, SpriteLayerPtr newSpriteLayerP)
{
    SpriteLayerPtr tailSpriteLayerP = spriteWorldP->tailSpriteLayerP;

    SW_ASSERT(spriteWorldP != NULL, 459);
    if (tailSpriteLayerP != NULL)
        tailSpriteLayerP->nextSpriteLayerP = newSpriteLayerP;
    else
        spriteWorldP->headSpriteLayerP = newSpriteLayerP;
    newSpriteLayerP->prevSpriteLayerP = tailSpriteLayerP;
    newSpriteLayerP->nextSpriteLayerP = NULL;
    spriteWorldP->tailSpriteLayerP = newSpriteLayerP;
}

// FUNCTION: EVNOVA 0x00477b50
void SWRemoveSpriteLayer(SpriteWorldPtr spriteWorldP, SpriteLayerPtr oldSpriteLayerP)
{
    SW_ASSERT(spriteWorldP != NULL, 482);
    if (oldSpriteLayerP->nextSpriteLayerP != NULL)
        oldSpriteLayerP->nextSpriteLayerP->prevSpriteLayerP = oldSpriteLayerP->prevSpriteLayerP;
    else
        spriteWorldP->tailSpriteLayerP = oldSpriteLayerP->prevSpriteLayerP;
    if (oldSpriteLayerP->prevSpriteLayerP != NULL)
        oldSpriteLayerP->prevSpriteLayerP->nextSpriteLayerP = oldSpriteLayerP->nextSpriteLayerP;
    else
        spriteWorldP->headSpriteLayerP = oldSpriteLayerP->nextSpriteLayerP;
}

// FUNCTION: EVNOVA 0x00477ba0
void SWLockSpriteWorld(SpriteWorldPtr spriteWorldP)
{
    SpriteLayerPtr curSpriteLayerP;

    SW_ASSERT(spriteWorldP != NULL, 624);

    SWLockWindowFrame(spriteWorldP->windowFrameP);
    SWLockFrame(spriteWorldP->workFrameP);
    SWLockFrame(spriteWorldP->backFrameP);
    if (spriteWorldP->extraBackFrameP != NULL)
        SWLockFrame(spriteWorldP->extraBackFrameP);

    curSpriteLayerP = spriteWorldP->headSpriteLayerP;

    while (curSpriteLayerP != NULL) {
        SWLockSpriteLayer(curSpriteLayerP);

        curSpriteLayerP = curSpriteLayerP->nextSpriteLayerP;
    }
}

// FUNCTION: EVNOVA 0x00477c10
void SWSetPortToBackground(SpriteWorldPtr spriteWorldP)
{
    SW_ASSERT(spriteWorldP != NULL, 687);
    SWSetPortToFrame(spriteWorldP->backFrameP);
}

// FUNCTION: EVNOVA 0x00477c40
void SWSetPortToWorkArea(SpriteWorldPtr spriteWorldP)
{
    SW_ASSERT(spriteWorldP != NULL, 700);
    SWSetPortToFrame(spriteWorldP->workFrameP);
}

// FUNCTION: EVNOVA 0x00477c70
void SWSetPortToWindow(SpriteWorldPtr spriteWorldP)
{
    if (spriteWorldP == NULL)
        return;

    SWSetPortToFrame(spriteWorldP->windowFrameP);
}

// FUNCTION: EVNOVA 0x00477c90
OSErr SWSetSpriteWorldScreenDrawProc(SpriteWorldPtr spriteWorldP, DrawProcPtr drawProc)
{
    OSErr err = noErr;

    SW_ASSERT(spriteWorldP != NULL, 764);
    SW_ASSERT(drawProc != NULL, 765);

    if (err == noErr)
        spriteWorldP->screenDrawProc = drawProc;

    SWSetStickyIfError(err);
    return err;
}

// FUNCTION: EVNOVA 0x00477ce0
void SWSetPostEraseCallBack(SpriteWorldPtr spriteWorldP, CallBackPtr callBack)
{
    spriteWorldP->postEraseCallBack = callBack;
}

// FUNCTION: EVNOVA 0x00477cf0
void SWSetPostDrawCallBack(SpriteWorldPtr spriteWorldP, CallBackPtr callBack)
{
    spriteWorldP->postDrawCallBack = callBack;
}

// FUNCTION: EVNOVA 0x00477d00
void SWSetSpriteWorldMaxFPS(SpriteWorldPtr spriteWorldP, short framesPerSec)
{
    SW_ASSERT(spriteWorldP != NULL, 822);

    if (framesPerSec > 0 && framesPerSec <= 1000) {
        spriteWorldP->fpsTimeInterval = 1000/framesPerSec;
    }

    else {
        spriteWorldP->fpsTimeInterval = 0;
    }
}

// FUNCTION: EVNOVA 0x00477d60
void SWSetBackgroundColor(SpriteWorldPtr spriteWorldP, RGBColor *color)
{
    SW_ASSERT(spriteWorldP != NULL, 845);
    SW_ASSERT(spriteWorldP->workFrameP != NULL, 846);

    spriteWorldP->backgroundColor = *color;
    spriteWorldP->backgroundValue = SWGetValueFromColor(spriteWorldP->workFrameP, color);
}

// FUNCTION: EVNOVA 0x00477de0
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

// FUNCTION: EVNOVA 0x00477f10
void SWWindowMoved(SpriteWorldPtr spriteWorldP)
{
    SWWindowFrameMoved(spriteWorldP->windowFrameP, &spriteWorldP->windRect);
}

// FUNCTION: EVNOVA 0x00477f30
void SWWindowFrameMoved(FramePtr windowFrameP, Rect *frameRect)
{
    GrafPtr savePort;

    SW_ASSERT(windowFrameP != NULL, 1346);
    SW_ASSERT(windowFrameP->isFrameLocked, 1347);

    GetPort(&savePort);
    SetPort((GrafPtr)windowFrameP->framePort);
    if (windowFrameP->isFrameLocked) {
        SWUnlockWindowFrame(windowFrameP);
        SWLockWindowFrame(windowFrameP);
    }
    SetPort(savePort);
}

// FUNCTION: EVNOVA 0x00477fa0
void SWUpdateSpriteWorld(SpriteWorldPtr spriteWorldP, Boolean updateWindow)
{
    UpdateRectStructPtr curRectStructP, nextRectStructP;
    register SpriteLayerPtr curSpriteLayerP;
    register SpritePtr curSpriteP;
    GWorldPtr holdGWorld;
    GDHandle holdGDH;
    short curTileLayer;
    DrawProcPtr saveScreenDrawProc;

    SW_ASSERT(spriteWorldP != NULL, 1440);
    SW_ASSERT(spriteWorldP->backFrameP->isFrameLocked, 1441);
    SW_ASSERT(spriteWorldP->workFrameP->isFrameLocked, 1442);
    SW_ASSERT(spriteWorldP->windowFrameP->isFrameLocked, 1443);

    if (!sw_depth_ok(spriteWorldP))
        return;

    saveScreenDrawProc = spriteWorldP->screenDrawProc;
    SWSetSpriteWorldScreenDrawProc(spriteWorldP, BlitPixieRectDrawProc);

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

        (*spriteWorldP->screenDrawProc)(spriteWorldP->workFrameP,
                                        spriteWorldP->windowFrameP,
                                        &spriteWorldP->visScrollRect,
                                        &spriteWorldP->windowFrameP->frameRect);
    }

    nextRectStructP = spriteWorldP->headUpdateRectP;
    while (nextRectStructP != NULL) {
        curRectStructP = nextRectStructP;
        nextRectStructP = curRectStructP->nextRectStructP;
        DeallocAPointer(curRectStructP);
    }
    spriteWorldP->headUpdateRectP = NULL;

    spriteWorldP->numTilesChanged = 0;

    SWSetSpriteWorldScreenDrawProc(spriteWorldP, saveScreenDrawProc);

    gSWCurrentSpriteWorld = NULL;

    SetPort(holdGWorld);
}

// FUNCTION: EVNOVA 0x004781f0
void SWProcessSpriteWorld(SpriteWorldPtr spriteWorldP)
{
    unsigned long long curMicroseconds;
    register uint32_t millisecDifference;
    register SpriteLayerPtr curSpriteLayerP;
    register SpritePtr curSpriteP, nextSpriteP;
    register FramePtr newFrameP;

    SW_ASSERT(spriteWorldP != NULL, 1618);

    gSWCurrentSpriteWorld = spriteWorldP;

    curMicroseconds = TimerGetMicroseconds();
    millisecDifference = (curMicroseconds - spriteWorldP->lastMicroseconds) / 1000;

    if (millisecDifference > 0) {
        spriteWorldP->runningTimeCount += millisecDifference;
        spriteWorldP->lastMicroseconds = curMicroseconds;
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
                        register int32_t currentFrameIndex;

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

SpriteWorldPtr gSWCurrentSpriteWorld;                   /* 0x008706f0 */

// FUNCTION: EVNOVA 0x00478480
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

    SW_ASSERT(spriteWorldP != NULL, 1984);
    SW_ASSERT(spriteWorldP->backFrameP->isFrameLocked, 1985);
    SW_ASSERT(spriteWorldP->workFrameP->isFrameLocked, 1986);
    SW_ASSERT(spriteWorldP->windowFrameP->isFrameLocked, 1987);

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

                        if ((int32_t)(curSpriteP->deltaFrameRect.right - curSpriteP->deltaFrameRect.left) *
                            (curSpriteP->deltaFrameRect.bottom - curSpriteP->deltaFrameRect.top) >
                            (int32_t)(curSpriteP->oldFrameRect.right - curSpriteP->oldFrameRect.left) *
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
                    BlitPixieRectDrawProc(spriteWorldP->workFrameP, spriteWorldP->windowFrameP,
                                          &curSpriteP->destFrameRect, &screenDestRect);
                } else {
                    BlitPixieRectDrawProc(spriteWorldP->workFrameP, spriteWorldP->windowFrameP,
                                          &curSpriteP->deltaFrameRect, &screenDestRect);
                }
            }

            if (curSpriteP->splitDeltaRect) {
                if (oldScreenDestRect.left <= spriteWorldP->windowFrameP->frameRect.right &&
                    oldScreenDestRect.right >= spriteWorldP->windowFrameP->frameRect.left &&
                    oldScreenDestRect.bottom >= spriteWorldP->windowFrameP->frameRect.top &&
                    oldScreenDestRect.top <= spriteWorldP->windowFrameP->frameRect.bottom) {
                    BlitPixieRectDrawProc(spriteWorldP->workFrameP, spriteWorldP->windowFrameP,
                                          &curSpriteP->oldFrameRect, &oldScreenDestRect);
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

// FUNCTION: EVNOVA 0x00478bb0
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
        }

        activeSpriteP = activeSpriteP->nextActiveSpriteP;
    }
}

// FUNCTION: EVNOVA 0x00478cf0
void SWFindSpritesToBeRemoved(SpriteWorldPtr spriteWorldP)
{
    SpritePtr curSpriteP, nextSpriteP;

    curSpriteP = spriteWorldP->deadSpriteLayerP->headSpriteP;

    while (curSpriteP != NULL) {
        nextSpriteP = curSpriteP->nextSpriteP;

        SW_ASSERT(curSpriteP->spriteRemoval != kSWDontRemoveSprite, 2613);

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

// FUNCTION: EVNOVA 0x00478d70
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

    newUpdateRectP = (UpdateRectStructPtr)AllocAPointer(sizeof(UpdateRectStruct));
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

// FUNCTION: EVNOVA 0x00478e20
Boolean SWIsWindowInForeground(SpriteWorldPtr spriteWorldP)
{
    spriteWorldP->fastBlit = true;

    return spriteWorldP->fastBlit;
}

// FUNCTION: EVNOVA 0x00478e40
Boolean AreWeFrontProcess(void)
{
    return true;
}

// FUNCTION: EVNOVA 0x00478e50
void SWHideAllSprites(SpriteWorldPtr spriteWorldP)
{
    SpriteLayerPtr curSpriteLayerP;
    SpritePtr curSpriteP;

    SW_ASSERT(spriteWorldP != NULL, 2847);
    SW_ASSERT(spriteWorldP->backFrameP->isFrameLocked, 2848);
    SW_ASSERT(spriteWorldP->workFrameP->isFrameLocked, 2849);
    SW_ASSERT(spriteWorldP->windowFrameP->isFrameLocked, 2850);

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
