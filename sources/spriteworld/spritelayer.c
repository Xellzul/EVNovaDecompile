/* SpriteWorld's SpriteLayer.c: lists of sprites, drawn one over the other */
#include "macport.h"
#include "burger.h"
#include "shipobj.h"
#include "spriteworld.h"

#define SW_FILE "SpriteLayer.c"

// FUNCTION: EVNOVA 0x00477140
OSErr SWAddSprite(SpriteLayerPtr spriteLayerP, SpritePtr newSpriteP)
{
    SpritePtr tailSpriteP = spriteLayerP->tailSpriteP;
    OSErr err = noErr;

    SW_ASSERT(spriteLayerP != NULL, 109);
    SW_ASSERT(newSpriteP != NULL, 110);

    if (newSpriteP->parentSpriteLayerP != NULL)
        err = kSpriteAlreadyInLayer;

    if (err == noErr) {
        if (tailSpriteP != NULL)
            tailSpriteP->nextSpriteP = newSpriteP;
        else
            spriteLayerP->headSpriteP = newSpriteP;

        newSpriteP->prevSpriteP = tailSpriteP;
        newSpriteP->nextSpriteP = NULL;

        spriteLayerP->tailSpriteP = newSpriteP;

        newSpriteP->needsToBeDrawn = true;

        newSpriteP->parentSpriteLayerP = spriteLayerP;
    }

    SWSetStickyIfError(err);
    return err;
}

// FUNCTION: EVNOVA 0x004771c0
OSErr SWRemoveSprite(SpritePtr oldSpriteP)
{
    SpriteLayerPtr spriteLayerP;
    OSErr err = noErr;

    SW_ASSERT(oldSpriteP != NULL, 153);

    spriteLayerP = oldSpriteP->parentSpriteLayerP;
    if (spriteLayerP == NULL)
        err = kBadParameterErr;

    if (err == noErr) {
        if (oldSpriteP->nextSpriteP != NULL)
            oldSpriteP->nextSpriteP->prevSpriteP = oldSpriteP->prevSpriteP;
        else
            spriteLayerP->tailSpriteP = oldSpriteP->prevSpriteP;

        if (oldSpriteP->prevSpriteP != NULL)
            oldSpriteP->prevSpriteP->nextSpriteP = oldSpriteP->nextSpriteP;
        else
            spriteLayerP->headSpriteP = oldSpriteP->nextSpriteP;

        oldSpriteP->parentSpriteLayerP = NULL;
    }

    SWSetStickyIfError(err);
    return err;
}

// FUNCTION: EVNOVA 0x00477240
void SWSetLayerCallBack(SpriteLayerPtr spriteLayerP, CallBackPtr callBack)
{
    spriteLayerP->layerCallBack = callBack;
}

// FUNCTION: EVNOVA 0x00477250
void SWLockSpriteLayer(SpriteLayerPtr spriteLayerP)
{
    SpritePtr curSpriteP;

    SW_ASSERT(spriteLayerP != NULL, 498);

    curSpriteP = spriteLayerP->headSpriteP;

    while (curSpriteP != NULL) {
        SWLockSprite(curSpriteP);
        curSpriteP = curSpriteP->nextSpriteP;
    }
}

// FUNCTION: EVNOVA 0x00477290
void SWUnlockSpriteLayer(SpriteLayerPtr spriteLayerP)
{
    SpritePtr curSpriteP;

    SW_ASSERT(spriteLayerP != NULL, 520);

    curSpriteP = spriteLayerP->headSpriteP;

    while (curSpriteP != NULL) {
        SWUnlockSprite(curSpriteP);
        curSpriteP = curSpriteP->nextSpriteP;
    }
}

// FUNCTION: EVNOVA 0x004772d0
void SWCollideSpriteLayer(SpriteWorldPtr spriteWorldP, SpriteLayerPtr srcSpriteLayerP,
                          SpriteLayerPtr dstSpriteLayerP)
{
    SpritePtr srcSpriteP, nextSrcSpriteP;
    SpritePtr dstSpriteP, nextDstSpriteP;
    Rect sectRect;
    Boolean collisionOccurred;

    SW_ASSERT(spriteWorldP != NULL, 547);
    SW_ASSERT(srcSpriteLayerP != NULL && dstSpriteLayerP != NULL, 548);

    if (!spriteWorldP->frameHasOccurred)
        return;

    srcSpriteP = srcSpriteLayerP->headSpriteP;

    while (srcSpriteP != NULL) {
        dstSpriteP = dstSpriteLayerP->headSpriteP;
        nextSrcSpriteP = srcSpriteP->nextSpriteP;

        if (srcSpriteP->isVisible && !srcSpriteP->collisionsDisabled) {
            while (dstSpriteP != NULL) {
                nextDstSpriteP = dstSpriteP->nextSpriteP;

                if (srcSpriteP != dstSpriteP && dstSpriteP->isVisible &&
                        !dstSpriteP->collisionsDisabled) {
                    if ((srcSpriteP->destFrameRect.top < dstSpriteP->destFrameRect.bottom) &&
                        (srcSpriteP->destFrameRect.bottom > dstSpriteP->destFrameRect.top) &&
                        (srcSpriteP->destFrameRect.left < dstSpriteP->destFrameRect.right) &&
                        (srcSpriteP->destFrameRect.right > dstSpriteP->destFrameRect.left))
                    {
                        if (srcSpriteP->curFrameP->usesCollisionInset ||
                            dstSpriteP->curFrameP->usesCollisionInset)
                        {
                            collisionOccurred =
                                ((SW_COLLISION_RECT_TOP(srcSpriteP) < SW_COLLISION_RECT_BOTTOM(dstSpriteP)) &&
                                (SW_COLLISION_RECT_BOTTOM(srcSpriteP) > SW_COLLISION_RECT_TOP(dstSpriteP)) &&
                                (SW_COLLISION_RECT_LEFT(srcSpriteP) < SW_COLLISION_RECT_RIGHT(dstSpriteP)) &&
                                (SW_COLLISION_RECT_RIGHT(srcSpriteP) > SW_COLLISION_RECT_LEFT(dstSpriteP)) );
                        }
                        else
                        {
                            collisionOccurred = true;
                        }

                        if (collisionOccurred && srcSpriteP->spriteCollideProc != NULL) {
                            sectRect.left =
                                SW_MAX(SW_COLLISION_RECT_LEFT(srcSpriteP), SW_COLLISION_RECT_LEFT(dstSpriteP));
                            sectRect.top =
                                SW_MAX(SW_COLLISION_RECT_TOP(srcSpriteP), SW_COLLISION_RECT_TOP(dstSpriteP));
                            sectRect.right =
                                SW_MIN(SW_COLLISION_RECT_RIGHT(srcSpriteP), SW_COLLISION_RECT_RIGHT(dstSpriteP));
                            sectRect.bottom =
                                SW_MIN(SW_COLLISION_RECT_BOTTOM(srcSpriteP), SW_COLLISION_RECT_BOTTOM(dstSpriteP));

                            (*srcSpriteP->spriteCollideProc)(srcSpriteP, dstSpriteP, &sectRect);

                            if (srcSpriteP->spriteRemoval != kSWDontRemoveSprite ||
                                srcSpriteP->parentSpriteLayerP == NULL)
                            {
                                break;
                            }
                        }
                    }
                }

                if (nextDstSpriteP != NULL && nextDstSpriteP->spriteRemoval != kSWDontRemoveSprite)
                    dstSpriteP = dstSpriteLayerP->headSpriteP;
                else
                    dstSpriteP = nextDstSpriteP;
            }
        }

        if (nextSrcSpriteP != NULL && nextSrcSpriteP->spriteRemoval != kSWDontRemoveSprite)
            srcSpriteP = srcSpriteLayerP->headSpriteP;
        else
            srcSpriteP = nextSrcSpriteP;
    }
}
