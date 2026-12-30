// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* a sprite that gets its picture later */
#include "macport.h"
#include "burger.h"
#include "spriteworld.h"

// FUNCTION: EVNOVA 0x00474720
// MAC: _SWCreateEmptySprite i386 0x000a8df4 ppc 0x000b3d40
SW_FUNC OSErr SWCreateEmptySprite(SpritePtr *newSpriteP, void *spriteStorageP)
{
    OSErr err = noErr;
    SpritePtr tempSpriteP;

    *newSpriteP = NULL;

    tempSpriteP = (spriteStorageP == NULL) ? (SpritePtr)AllocAPointer(sizeof(SpriteRec))
                                        : (SpritePtr)spriteStorageP;

    if (tempSpriteP != NULL) {
        tempSpriteP->frameArray = NULL;

        tempSpriteP->parentSpriteLayerP = NULL;
        tempSpriteP->nextSpriteP = NULL;
        tempSpriteP->prevSpriteP = NULL;

        tempSpriteP->isVisible = 1;
        tempSpriteP->needsToBeDrawn = true;
        tempSpriteP->needsToBeErased = false;
        tempSpriteP->justBecameVisible = false;
        tempSpriteP->onTop = false;
        tempSpriteP->destFrameRect.left = 0;
        tempSpriteP->destFrameRect.top = 0;
        tempSpriteP->destFrameRect.right = 0;
        tempSpriteP->destFrameRect.bottom = 0;
        tempSpriteP->oldFrameRect.left = 0;
        tempSpriteP->oldFrameRect.top = 0;
        tempSpriteP->oldFrameRect.right = 0;
        tempSpriteP->oldFrameRect.bottom = 0;
        tempSpriteP->deltaFrameRect.left = 0;
        tempSpriteP->deltaFrameRect.top = 0;
        tempSpriteP->deltaFrameRect.right = 0;
        tempSpriteP->deltaFrameRect.bottom = 0;
        tempSpriteP->frameDrawProc = SWStdSpriteDrawProc;
        tempSpriteP->tileDepth = 1;

        tempSpriteP->destOffscreenRect.left = 0;
        tempSpriteP->destOffscreenRect.top = 0;
        tempSpriteP->destOffscreenRect.right = 0;
        tempSpriteP->destOffscreenRect.bottom = 0;
        tempSpriteP->oldRectIsVisible = false;

        tempSpriteP->curFrameP = NULL;
        tempSpriteP->numFrames = 0;
        tempSpriteP->maxFrames = 0;
        tempSpriteP->frameTimeInterval = -1;
        tempSpriteP->timeOfLastFrameChange = 0;
        tempSpriteP->frameAdvance = 1;
        tempSpriteP->curFrameIndex = 0;
        tempSpriteP->firstFrameIndex = 0;
        tempSpriteP->lastFrameIndex = 0;
        tempSpriteP->frameChangeProc = NULL;

        tempSpriteP->moveTimeInterval = 0;
        tempSpriteP->timeOfLastMove = 0;
        tempSpriteP->horizMoveDelta = 0;
        tempSpriteP->vertMoveDelta = 0;
        tempSpriteP->moveBoundsRect.left = 0;
        tempSpriteP->moveBoundsRect.top = 0;
        tempSpriteP->moveBoundsRect.right = 0;
        tempSpriteP->moveBoundsRect.bottom = 0;
        tempSpriteP->spriteMoveProc = SWTempSpriteMoveProc;
        tempSpriteP->realSpriteMoveProc = NULL;

        tempSpriteP->spriteCollideProc = NULL;

        tempSpriteP->sharedPictGWorld = NULL;
        tempSpriteP->sharedMaskGWorld = NULL;
        tempSpriteP->spriteRemoval = kSWDontRemoveSprite;
        tempSpriteP->frameAdvanceMode = kSWWrapAroundMode;

        tempSpriteP->scaledWidth = -1;
        tempSpriteP->scaledHeight = -1;

        tempSpriteP->colorRGB.red = 0;
        tempSpriteP->colorRGB.green = 0;
        tempSpriteP->colorRGB.blue = 0;
        tempSpriteP->colorValue = 0;

        tempSpriteP->flippedHorizontal = false;
        tempSpriteP->flippedVertical = false;

        tempSpriteP->userData = 0;

        tempSpriteP->translucency = 0;
        tempSpriteP->tintRed = 0;
        tempSpriteP->tintGreen = 0;
        tempSpriteP->tintBlue = 0;

        tempSpriteP->rleDataH = NULL;
        tempSpriteP->collisionsDisabled = false;
        tempSpriteP->ownsRLEData = false;
        tempSpriteP->isEmptySprite = true;

        *newSpriteP = tempSpriteP;
    } else {
#if TARGET_OS_MAC
        err = MemError();
#else
        err = memFullErr;
#endif
    }

    SWSetStickyIfError(err);
    return err;
}
