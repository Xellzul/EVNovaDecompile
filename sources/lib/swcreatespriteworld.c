// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
#include "macport.h"
#include "shipobj.h"
#include "burger.h"
#include "spriteworld.h"
#if TARGET_OS_MAC
#include "render.h"

RgnHandle gSWCollisionSectRgn = NULL;
RgnHandle gSWCollisionSpareRgn = NULL;
SpriteWorldPtr gSWCurrentSpriteWorld = NULL;
SpritePtr gSWCurrentSpriteBeingDrawn = NULL;
SpriteWorldPtr gSWCleanUpSpriteWorldP = NULL;
CleanUpCallBackPtr gSWCleanUpCallBackP = NULL;
#endif

// FUNCTION: EVNOVA 0x00477630
// MAC: _SWEnterSpriteWorld i386 0x000b6b30 ppc 0x000c2630
SW_FUNC OSErr SWEnterSpriteWorld(void)
{
    OSErr err = noErr;

#if TARGET_OS_MAC
    gSWmmuMode = GetMMUMode();

    if (!SWHasSystem7()) {
        err = kSystemTooOldErr;
    }
#endif

#if TARGET_OS_MAC || NOVA_VER <= 10006
    BlitPixieGetProcessorType();
#endif

#if TARGET_OS_MAC
    if (gSWCollisionSectRgn == NULL && gSWCollisionSpareRgn == NULL) {
        gSWCollisionSectRgn = NewRgn();
        gSWCollisionSpareRgn = NewRgn();
    } else {
        err = kAlreadyCalledErr;
    }
#endif

    SWSetStickyIfError(err);
    return err;
}

// FUNCTION: EVNOVA 0x00477640
// MAC: _SWCreateSpriteWorld i386 0x000b6b92 ppc 0x000c26d8
SW_FUNC OSErr SWCreateSpriteWorld(GDHandle mainGDH, SpriteWorldPtr *spriteWorldP,
                          FramePtr windowFrameP, FramePtr backFrameP,
                          FramePtr workFrameP, short maxDepth)
{
    OSErr err;
    SpriteWorldPtr tempSpriteWorldP;
#if TARGET_OS_MAC
    PixMapHandle basePixMap;
#endif

    err = noErr;
    *spriteWorldP = NULL;

    tempSpriteWorldP = (SpriteWorldPtr)AllocAPointerClear(sizeof(SpriteWorldRec));
#if TARGET_OS_MAC
    if (tempSpriteWorldP == NULL)
        err = MemError();
#elif NOVA_VER > 10006
    if (tempSpriteWorldP == NULL)
        err = memFullErr;
#endif

    if (err == noErr) {
        err = SWCreateSpriteLayer(&tempSpriteWorldP->deadSpriteLayerP);
        if (err != noErr)
            DeallocAPointer(tempSpriteWorldP);
    }

    if (err == noErr) {
#if TARGET_OS_MAC
        if (useLegacyRenderingPipeline) {
            basePixMap = (**mainGDH).gdPMap;
            if (maxDepth == 0 || (**basePixMap).pixelSize <= maxDepth)
                tempSpriteWorldP->pixelDepth = (**basePixMap).pixelSize;
            else
                tempSpriteWorldP->pixelDepth = maxDepth;
        } else
#endif
            tempSpriteWorldP->pixelDepth = 16;

        tempSpriteWorldP->headSpriteLayerP = NULL;
        tempSpriteWorldP->tailSpriteLayerP = NULL;

#if TARGET_OS_MAC || NOVA_VER > 10006
        tempSpriteWorldP->mainSWGDH = mainGDH;
#endif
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
#if TARGET_API_MAC_CARBON
        tempSpriteWorldP->windowRgn = NewRgn();
#endif

        tempSpriteWorldP->visScrollRect = windowFrameP->frameRect;
        OffsetRect(&tempSpriteWorldP->visScrollRect,
                   -tempSpriteWorldP->visScrollRect.left,
                   -tempSpriteWorldP->visScrollRect.top);
        tempSpriteWorldP->offscreenScrollRect = tempSpriteWorldP->visScrollRect;
        tempSpriteWorldP->oldVisScrollRect = tempSpriteWorldP->visScrollRect;

#if TARGET_OS_MAC || NOVA_VER > 10006
        tempSpriteWorldP->tileLayerArray = NULL;
#endif
        tempSpriteWorldP->tilingCache = NULL;
        tempSpriteWorldP->changedTiles = NULL;
#if TARGET_OS_MAC || NOVA_VER > 10006
        tempSpriteWorldP->tilingIsInitialized = false;
        tempSpriteWorldP->tilingIsOn = false;
#endif
        tempSpriteWorldP->numTilesChanged = 0;
#if TARGET_OS_MAC || NOVA_VER > 10006
        tempSpriteWorldP->tileChangeProc = NULL;
#endif
#if TARGET_OS_MAC
        tempSpriteWorldP->tileRectDrawProc = SWDrawTilesInRect;
#endif
        tempSpriteWorldP->tileMaskDrawProc = SWStdSpriteDrawProc;
        tempSpriteWorldP->partialMaskDrawProc = SWStdSpriteDrawProc;

        tempSpriteWorldP->frameHasOccurred = false;
        tempSpriteWorldP->fpsTimeInterval = 0;

#if TARGET_OS_MAC
        tempSpriteWorldP->lastMicroseconds.hi = 0;
        tempSpriteWorldP->lastMicroseconds.lo = 0;
#else
        tempSpriteWorldP->lastMicroseconds = 0;
#endif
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
