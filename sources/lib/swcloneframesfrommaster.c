// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* gives a sprite the frames of another one */
#include "macport.h"
#include "burger.h"
#include "spriteworld.h"

// FUNCTION: EVNOVA 0x00475f70
// MAC: _SWCloneFramesFromMaster i386 0x000ac436 ppc 0x000b74b8
OSErr SWCloneFramesFromMaster(SpritePtr dstSpriteP, SpritePtr masterSpriteP)
{
    short i;

    if (masterSpriteP == NULL || dstSpriteP == NULL)
        return -1;

    if (masterSpriteP->frameArray == NULL)
        return -1;

    if (dstSpriteP->ownsRLEData)
        return -1;

    if (!masterSpriteP->frameArray[0]->isFrameLocked)
        SWLockSprite(masterSpriteP);

    if (!dstSpriteP->isEmptySprite) {
        if (dstSpriteP->frameArray != NULL) {
            for (i = 0; i < dstSpriteP->maxFrames; i++) {
                if (dstSpriteP->frameArray[i] != NULL)
                    dstSpriteP->frameArray[i]->useCount--;
            }

            DeallocAPointer(dstSpriteP->frameArray);
            dstSpriteP->frameArray = NULL;
        }

        dstSpriteP->isEmptySprite = true;
    }

    dstSpriteP->frameArray = masterSpriteP->frameArray;
    dstSpriteP->sharedPictGWorld = masterSpriteP->sharedPictGWorld;
    dstSpriteP->sharedMaskGWorld = masterSpriteP->sharedMaskGWorld;
    dstSpriteP->numFrames = masterSpriteP->numFrames;
    dstSpriteP->maxFrames = masterSpriteP->maxFrames;
    dstSpriteP->rleDataH = masterSpriteP->rleDataH;

    if (dstSpriteP->curFrameIndex < dstSpriteP->numFrames)
        SWSetCurrentFrameIndex(dstSpriteP, dstSpriteP->curFrameIndex);
    else
        SWSetCurrentFrameIndex(dstSpriteP, 0);

    if (!dstSpriteP->curFrameP->isFrameLocked)
        SWLockSprite(dstSpriteP);

    dstSpriteP->tintMode = 0;

    return noErr;
}
