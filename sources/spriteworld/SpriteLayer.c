/* SpriteWorld's SpriteLayer.c: lists of sprites, drawn one over the other */
#pragma optimization_level 4 /* gcc obeys it: this file is compiled with -O4 */
#define SW_FILE "SpriteLayer.c"
#include "spriteworld.h"

// i386 0x000ac560 ppc 0x000b7640
OSErr SWCreateSpriteLayer(SpriteLayerPtr *spriteLayerP)
{
    OSErr err;
    SpriteLayerPtr tempSpriteLayerP;

    err = noErr;
    *spriteLayerP = NULL;

    tempSpriteLayerP = (SpriteLayerPtr)NewPtrClear(sizeof(SpriteLayerRec));

    if (tempSpriteLayerP != NULL) {
        tempSpriteLayerP->tileLayer = 10;
        tempSpriteLayerP->isPaused = false;
        tempSpriteLayerP->layerIsNonScrolling = false;
        tempSpriteLayerP->headSpriteP = NULL;
        tempSpriteLayerP->layerCallBack = 0;

        *spriteLayerP = tempSpriteLayerP;
    } else {
        err = MemError();
    }

    SWSetStickyIfError(err);
    return err;
}

// i386 0x000ac5ba ppc 0x000b76c0
void SWDisposeSpriteLayer(SpriteLayerPtr *spriteLayerPP)
{
    SpriteLayerPtr spriteLayerP = *spriteLayerPP;

    if (spriteLayerP != NULL) {
        DisposePtr((Ptr)spriteLayerP);
        *spriteLayerPP = NULL;
    }
}

// i386 0x000ac5de ppc 0x000b7708
OSErr SWAddSprite(SpriteLayerPtr spriteLayerP, SpritePtr newSpriteP)
{
    SpritePtr tailSpriteP = spriteLayerP->tailSpriteP;
    OSErr err = noErr;

    SW_ASSERT(spriteLayerP != NULL, 103);
    SW_ASSERT(newSpriteP != NULL, 104);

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

// i386 0x000ac672 ppc 0x000b77cc
OSErr SWRemoveSprite(SpritePtr oldSpriteP)
{
    SpriteLayerPtr spriteLayerP;
    OSErr err = noErr;

    SW_ASSERT(oldSpriteP != NULL, 147);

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

// i386 0x000acf78 ppc 0x000b8308
void SWRemoveAllSpritesFromLayer(SpriteLayerPtr srcSpriteLayerP)
{
    SpritePtr curSpriteP;

    SW_ASSERT(srcSpriteLayerP != NULL, 196);

    while ((curSpriteP = SWGetNextSprite(srcSpriteLayerP, NULL)) != NULL) {
        SWRemoveSprite(curSpriteP);
    }
}

// i386 0x000ac731 ppc 0x000b7908
void SWDisposeAllSpritesInLayer(SpriteLayerPtr spriteLayerP)
{
    SpritePtr curSpriteP, nextSpriteP;

    SW_ASSERT(spriteLayerP != NULL, 214);

    curSpriteP = spriteLayerP->headSpriteP;

    while (curSpriteP != NULL) {
        nextSpriteP = curSpriteP->nextSpriteP;

        SWRemoveSprite(curSpriteP);
        SWDisposeSprite(&curSpriteP);

        curSpriteP = nextSpriteP;
    }
}

// i386 0x000ac789 ppc 0x000b7988
short SWCountNumSpritesInLayer(SpriteLayerPtr spriteLayerP)
{
    SpritePtr curSpriteP;
    short numSprites = 0;

    SW_ASSERT(spriteLayerP != NULL, 241);

    curSpriteP = spriteLayerP->headSpriteP;

    while (curSpriteP != NULL) {
        numSprites++;
        curSpriteP = curSpriteP->nextSpriteP;
    }

    return numSprites;
}

// i386 0x000ac7c5 ppc 0x000b7a00
OSErr SWSwapSprite(SpritePtr srcSpriteP, SpritePtr dstSpriteP)
{
    SpriteLayerPtr spriteLayerP;
    register SpritePtr swapSpriteP;
    OSErr err = noErr;

    SW_ASSERT(srcSpriteP != NULL && dstSpriteP != NULL, 268);

    if (srcSpriteP == dstSpriteP)
        return noErr;

    spriteLayerP = srcSpriteP->parentSpriteLayerP;
    if (spriteLayerP != dstSpriteP->parentSpriteLayerP || spriteLayerP == NULL) {
        err = kBadParameterErr;
        SWSetStickyIfError(err);
        return err;
    }

    if (srcSpriteP->nextSpriteP == dstSpriteP ||
        dstSpriteP->nextSpriteP == srcSpriteP) {
        if (srcSpriteP->nextSpriteP == dstSpriteP) {
            if (srcSpriteP->prevSpriteP != NULL)
                (srcSpriteP->prevSpriteP)->nextSpriteP = dstSpriteP;
            if (dstSpriteP->nextSpriteP != NULL)
                (dstSpriteP->nextSpriteP)->prevSpriteP = srcSpriteP;

            dstSpriteP->prevSpriteP = srcSpriteP->prevSpriteP;
            srcSpriteP->nextSpriteP = dstSpriteP->nextSpriteP;

            dstSpriteP->nextSpriteP = srcSpriteP;
            srcSpriteP->prevSpriteP = dstSpriteP;
        } else {
            if (dstSpriteP->prevSpriteP != NULL)
                (dstSpriteP->prevSpriteP)->nextSpriteP = srcSpriteP;
            if (srcSpriteP->nextSpriteP != NULL)
                (srcSpriteP->nextSpriteP)->prevSpriteP = dstSpriteP;

            srcSpriteP->prevSpriteP = dstSpriteP->prevSpriteP;
            dstSpriteP->nextSpriteP = srcSpriteP->nextSpriteP;

            srcSpriteP->nextSpriteP = dstSpriteP;
            dstSpriteP->prevSpriteP = srcSpriteP;
        }
    } else {
        if (srcSpriteP->prevSpriteP != NULL)
            srcSpriteP->prevSpriteP->nextSpriteP = dstSpriteP;
        if (dstSpriteP->prevSpriteP != NULL)
            dstSpriteP->prevSpriteP->nextSpriteP = srcSpriteP;
        if (srcSpriteP->nextSpriteP != NULL)
            srcSpriteP->nextSpriteP->prevSpriteP = dstSpriteP;
        if (dstSpriteP->nextSpriteP != NULL)
            dstSpriteP->nextSpriteP->prevSpriteP = srcSpriteP;

        swapSpriteP = srcSpriteP->nextSpriteP;
        srcSpriteP->nextSpriteP = dstSpriteP->nextSpriteP;
        dstSpriteP->nextSpriteP = swapSpriteP;

        swapSpriteP = srcSpriteP->prevSpriteP;
        srcSpriteP->prevSpriteP = dstSpriteP->prevSpriteP;
        dstSpriteP->prevSpriteP = swapSpriteP;
    }

    if (srcSpriteP->nextSpriteP == NULL) {
        spriteLayerP->tailSpriteP = srcSpriteP;
    } else if (srcSpriteP->prevSpriteP == NULL) {
        spriteLayerP->headSpriteP = srcSpriteP;
    }

    if (dstSpriteP->nextSpriteP == NULL) {
        spriteLayerP->tailSpriteP = dstSpriteP;
    } else if (dstSpriteP->prevSpriteP == NULL) {
        spriteLayerP->headSpriteP = dstSpriteP;
    }

    return noErr;
}

// i386 0x000ac8ff ppc 0x000b7bd4
OSErr SWInsertSpriteAfterSprite(SpritePtr newSpriteP, SpritePtr dstSpriteP)
{
    SpriteLayerPtr spriteLayerP;
    OSErr err = noErr;

    SW_ASSERT(newSpriteP != NULL && dstSpriteP != NULL, 367);

    spriteLayerP = dstSpriteP->parentSpriteLayerP;
    if (newSpriteP->parentSpriteLayerP != NULL)
        err = kSpriteAlreadyInLayer;

    if (err == noErr) {
        if (dstSpriteP->nextSpriteP != NULL)
            (dstSpriteP->nextSpriteP)->prevSpriteP = newSpriteP;

        newSpriteP->nextSpriteP = dstSpriteP->nextSpriteP;
        dstSpriteP->nextSpriteP = newSpriteP;
        newSpriteP->prevSpriteP = dstSpriteP;

        if (newSpriteP->nextSpriteP == NULL) {
            spriteLayerP->tailSpriteP = newSpriteP;
        }

        newSpriteP->needsToBeDrawn = true;

        newSpriteP->parentSpriteLayerP = spriteLayerP;
    }

    SWSetStickyIfError(err);
    return err;
}

// i386 0x000ac9ae ppc 0x000b7c9c
OSErr SWInsertSpriteBeforeSprite(SpritePtr newSpriteP, SpritePtr dstSpriteP)
{
    SpriteLayerPtr spriteLayerP;
    OSErr err = noErr;

    SW_ASSERT(newSpriteP != NULL && dstSpriteP != NULL, 409);

    spriteLayerP = dstSpriteP->parentSpriteLayerP;
    if (newSpriteP->parentSpriteLayerP != NULL)
        err = kSpriteAlreadyInLayer;

    if (err == noErr) {
        if (dstSpriteP->prevSpriteP != NULL)
            (dstSpriteP->prevSpriteP)->nextSpriteP = newSpriteP;

        newSpriteP->prevSpriteP = dstSpriteP->prevSpriteP;
        dstSpriteP->prevSpriteP = newSpriteP;
        newSpriteP->nextSpriteP = dstSpriteP;

        if (newSpriteP->prevSpriteP == NULL) {
            spriteLayerP->headSpriteP = newSpriteP;
        }

        newSpriteP->needsToBeDrawn = true;

        newSpriteP->parentSpriteLayerP = spriteLayerP;
    }

    SWSetStickyIfError(err);
    return err;
}

// i386 0x000ac6eb ppc 0x000b78ac
SpritePtr SWGetNextSprite(SpriteLayerPtr spriteLayerP, SpritePtr curSpriteP)
{
    SW_ASSERT(spriteLayerP != NULL, 448);

    return (curSpriteP == NULL) ? spriteLayerP->headSpriteP : curSpriteP->nextSpriteP;
}

// i386 0x000aca5e ppc 0x000b7d5c
SpritePtr SWGetPreviousSprite(SpriteLayerPtr spriteLayerP, SpritePtr curSpriteP)
{
    SW_ASSERT(spriteLayerP != NULL, 462);

    return (curSpriteP == NULL) ? spriteLayerP->tailSpriteP : curSpriteP->prevSpriteP;
}

// i386 0x000acab1 ppc 0x000b7db8
void SWSetLayerCallBack(SpriteLayerPtr spriteLayerP, CallBackPtr callBack)
{
    spriteLayerP->layerCallBack = callBack;
}

// i386 0x000acabf ppc 0x000b7dc0
void SWLockSpriteLayer(SpriteLayerPtr spriteLayerP)
{
    SpritePtr curSpriteP;

    SW_ASSERT(spriteLayerP != NULL, 490);

    curSpriteP = spriteLayerP->headSpriteP;

    while (curSpriteP != NULL) {
        SWLockSprite(curSpriteP);
        curSpriteP = curSpriteP->nextSpriteP;
    }
}

// i386 0x000acb0b ppc 0x000b7e34
void SWUnlockSpriteLayer(SpriteLayerPtr spriteLayerP)
{
    SpritePtr curSpriteP;

    SW_ASSERT(spriteLayerP != NULL, 512);

    curSpriteP = spriteLayerP->headSpriteP;

    while (curSpriteP != NULL) {
        SWUnlockSprite(curSpriteP);
        curSpriteP = curSpriteP->nextSpriteP;
    }
}

// i386 0x000acb4b ppc 0x000b7ea4
void SWCollideSpriteLayer(SpriteWorldPtr spriteWorldP, SpriteLayerPtr srcSpriteLayerP,
                          SpriteLayerPtr dstSpriteLayerP)
{
    SpritePtr srcSpriteP, nextSrcSpriteP;
    SpritePtr dstSpriteP, nextDstSpriteP;
    Rect sectRect;
    Boolean collisionOccurred;

    SW_ASSERT(spriteWorldP != NULL, 539);
    SW_ASSERT(srcSpriteLayerP != NULL && dstSpriteLayerP != NULL, 540);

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

#define SortCriteria(bottomSpriteP, topSpriteP) \
    if (bottomSpriteP->destFrameRect.bottom > topSpriteP->destFrameRect.bottom)

// i386 0x000acfcf ppc 0x000b8374
void SWSortSpriteLayer(SpriteLayerPtr theLayer)
{
    SpritePtr curSpriteP, prevSprite, insertSprite;
    Boolean done;

    prevSprite = theLayer->headSpriteP;
    curSpriteP = SWGetNextSprite(theLayer, prevSprite);

    while (curSpriteP != NULL) {
        SortCriteria(prevSprite, curSpriteP) {
            insertSprite = curSpriteP->prevSpriteP;
            done = false;

            while (insertSprite != NULL && !done) {
                SortCriteria(insertSprite, curSpriteP)
                    insertSprite = insertSprite->prevSpriteP;
                else
                    done = true;
            }

            if (insertSprite != NULL) {
                SWRemoveSprite(curSpriteP);

                SWInsertSpriteAfterSprite(curSpriteP, insertSprite);
                curSpriteP = SWGetNextSprite(theLayer, prevSprite);
            } else {
                SWRemoveSprite(curSpriteP);

                SWInsertSpriteBeforeSprite(curSpriteP, theLayer->headSpriteP);
                curSpriteP = SWGetNextSprite(theLayer, prevSprite);
            }
        } else {
            prevSprite = curSpriteP;
            curSpriteP = curSpriteP->nextSpriteP;
        }
    }
}

// i386 0x000ace4f ppc 0x000b8194
void SWPauseSpriteLayer(SpriteLayerPtr spriteLayerP)
{
    SW_ASSERT(spriteLayerP != NULL, 708);

    spriteLayerP->isPaused = true;
}

// i386 0x000ace8e ppc 0x000b81dc
void SWUnpauseSpriteLayer(SpriteLayerPtr spriteLayerP)
{
    SW_ASSERT(spriteLayerP != NULL, 721);

    spriteLayerP->isPaused = false;
}

// i386 0x000acece ppc 0x000b822c
void SWSetLayerAsNonScrolling(SpriteLayerPtr spriteLayerP, Boolean layerIsNonScrolling)
{
    SW_ASSERT(spriteLayerP != NULL, 735);

    spriteLayerP->layerIsNonScrolling = layerIsNonScrolling;
}

// i386 0x000acf0f ppc 0x000b8280
SpritePtr SWFindSpriteByPoint(SpriteLayerPtr spriteLayerP, SpritePtr startSpriteP, Point testPoint)
{
    SpritePtr curSpriteP;

    SW_ASSERT(spriteLayerP != NULL, 752);

    curSpriteP = (startSpriteP == NULL) ? spriteLayerP->tailSpriteP : startSpriteP;

    while ((curSpriteP != NULL) && !SWIsPointInSprite(curSpriteP, testPoint)) {
        curSpriteP = curSpriteP->prevSpriteP;
    }

    return curSpriteP;
}
