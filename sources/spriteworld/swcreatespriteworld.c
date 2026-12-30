#include "macport.h"
#include "shipobj.h"
#include "burger.h"
#include "spriteworld.h"

// FUNCTION: EVNOVA 0x00477630
OSErr SWEnterSpriteWorld(void)
{
    OSErr err = noErr;

    SWSetStickyIfError(err);
    return err;
}

// FUNCTION: EVNOVA 0x00477640
OSErr SWCreateSpriteWorld(GDHandle mainGDH, SpriteWorldPtr *spriteWorldP,
                          FramePtr windowFrameP, FramePtr backFrameP,
                          FramePtr workFrameP, short maxDepth)
{
    OSErr err;
    SpriteWorldPtr tempSpriteWorldP;

    err = noErr;
    *spriteWorldP = NULL;

    tempSpriteWorldP = (SpriteWorldPtr)AllocAPointerClear(sizeof(SpriteWorldRec));
    if (tempSpriteWorldP == NULL)
        err = memFullErr;

    if (err == noErr) {
        err = SWCreateSpriteLayer(&tempSpriteWorldP->deadSpriteLayerP);
        if (err != noErr)
            DeallocAPointer(tempSpriteWorldP);
    }

    if (err == noErr) {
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
        tempSpriteWorldP->tileMaskDrawProc = SWStdSpriteDrawProc;
        tempSpriteWorldP->partialMaskDrawProc = SWStdSpriteDrawProc;

        tempSpriteWorldP->frameHasOccurred = false;
        tempSpriteWorldP->fpsTimeInterval = 0;

        tempSpriteWorldP->lastMicroseconds = 0;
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
