// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* SpriteWorld's SpriteLayer.c: lists of sprites, drawn one over the other */
#if !TARGET_OS_MAC && NOVA_VER <= 10006
#define SW_LINEWIN(n) \
    ((n) < 150 ? (n) - 38 : (n) < 400 ? (n) - 39 : (n) < 500 ? (n) - 319 : \
    (n) < 540 ? (n) - 320 : (n) - 323)
#endif
#include "macport.h"
#include "burger.h"
#include "shipobj.h"
#include "spriteworld.h"

#ifndef SW_FILE
#define SW_FILE "SpriteLayer.c"
#endif

// FUNCTION: EVNOVA 0x00477140
// MAC: _SWAddSprite i386 0x000ac5de ppc 0x000b7708
SW_FUNC OSErr SWAddSprite(SpriteLayerPtr spriteLayerP, SpritePtr newSpriteP)
{
    SpritePtr tailSpriteP = spriteLayerP->tailSpriteP;
    OSErr err = noErr;

    SW_ASSERT(spriteLayerP != NULL, SW_LINES(109, 103));
    SW_ASSERT(newSpriteP != NULL, SW_LINES(110, 104));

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
// MAC: _SWRemoveSprite i386 0x000ac672 ppc 0x000b77cc
SW_FUNC OSErr SWRemoveSprite(SpritePtr oldSpriteP)
{
    SpriteLayerPtr spriteLayerP;
    OSErr err = noErr;

    SW_ASSERT(oldSpriteP != NULL, SW_LINES(153, 147));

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

#if TARGET_OS_MAC
// MAC: _SWRemoveAllSpritesFromLayer i386 0x000acf78 ppc 0x000b8308
SW_FUNC void SWRemoveAllSpritesFromLayer(SpriteLayerPtr srcSpriteLayerP)
{
    SpritePtr curSpriteP;

    SW_ASSERT(srcSpriteLayerP != NULL, 196);

    while ((curSpriteP = SWGetNextSprite(srcSpriteLayerP, NULL)) != NULL) {
        SWRemoveSprite(curSpriteP);
    }
}

// MAC: _SWDisposeAllSpritesInLayer i386 0x000ac731 ppc 0x000b7908
SW_FUNC void SWDisposeAllSpritesInLayer(SpriteLayerPtr spriteLayerP)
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

// MAC: _SWCountNumSpritesInLayer i386 0x000ac789 ppc 0x000b7988
SW_FUNC short SWCountNumSpritesInLayer(SpriteLayerPtr spriteLayerP)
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

// MAC: _SWSwapSprite i386 0x000ac7c5 ppc 0x000b7a00
SW_FUNC OSErr SWSwapSprite(SpritePtr srcSpriteP, SpritePtr dstSpriteP)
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

// MAC: _SWInsertSpriteAfterSprite i386 0x000ac8ff ppc 0x000b7bd4
SW_FUNC OSErr SWInsertSpriteAfterSprite(SpritePtr newSpriteP, SpritePtr dstSpriteP)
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

// MAC: _SWInsertSpriteBeforeSprite i386 0x000ac9ae ppc 0x000b7c9c
SW_FUNC OSErr SWInsertSpriteBeforeSprite(SpritePtr newSpriteP, SpritePtr dstSpriteP)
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

// MAC: _SWGetNextSprite i386 0x000ac6eb ppc 0x000b78ac
SW_FUNC SpritePtr SWGetNextSprite(SpriteLayerPtr spriteLayerP, SpritePtr curSpriteP)
{
    SW_ASSERT(spriteLayerP != NULL, 448);

    return (curSpriteP == NULL) ? spriteLayerP->headSpriteP : curSpriteP->nextSpriteP;
}

// MAC: _SWGetPreviousSprite i386 0x000aca5e ppc 0x000b7d5c
SW_FUNC SpritePtr SWGetPreviousSprite(SpriteLayerPtr spriteLayerP, SpritePtr curSpriteP)
{
    SW_ASSERT(spriteLayerP != NULL, 462);

    return (curSpriteP == NULL) ? spriteLayerP->tailSpriteP : curSpriteP->prevSpriteP;
}
#endif

// FUNCTION: EVNOVA 0x00477240
// MAC: _SWSetLayerCallBack i386 0x000acab1 ppc 0x000b7db8
SW_FUNC void SWSetLayerCallBack(SpriteLayerPtr spriteLayerP, CallBackPtr callBack)
{
    spriteLayerP->layerCallBack = callBack;
}

// FUNCTION: EVNOVA 0x00477250
// MAC: _SWLockSpriteLayer i386 0x000acabf ppc 0x000b7dc0
SW_FUNC void SWLockSpriteLayer(SpriteLayerPtr spriteLayerP)
{
    SpritePtr curSpriteP;

    SW_ASSERT(spriteLayerP != NULL, SW_LINES(498, 490));

    curSpriteP = spriteLayerP->headSpriteP;

    while (curSpriteP != NULL) {
        SWLockSprite(curSpriteP);
        curSpriteP = curSpriteP->nextSpriteP;
    }
}

// FUNCTION: EVNOVA 0x00477290
// MAC: _SWUnlockSpriteLayer i386 0x000acb0b ppc 0x000b7e34
SW_FUNC void SWUnlockSpriteLayer(SpriteLayerPtr spriteLayerP)
{
    SpritePtr curSpriteP;

    SW_ASSERT(spriteLayerP != NULL, SW_LINES(520, 512));

    curSpriteP = spriteLayerP->headSpriteP;

    while (curSpriteP != NULL) {
        SWUnlockSprite(curSpriteP);
        curSpriteP = curSpriteP->nextSpriteP;
    }
}

// FUNCTION: EVNOVA 0x004772d0
// MAC: _SWCollideSpriteLayer i386 0x000acb4b ppc 0x000b7ea4
SW_FUNC void SWCollideSpriteLayer(SpriteWorldPtr spriteWorldP, SpriteLayerPtr srcSpriteLayerP,
                          SpriteLayerPtr dstSpriteLayerP)
{
    SpritePtr srcSpriteP, nextSrcSpriteP;
    SpritePtr dstSpriteP, nextDstSpriteP;
    Rect sectRect;
    Boolean collisionOccurred;

    SW_ASSERT(spriteWorldP != NULL, SW_LINES(547, 539));
    SW_ASSERT(srcSpriteLayerP != NULL && dstSpriteLayerP != NULL, SW_LINES(548, 540));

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

#if TARGET_OS_MAC
#define SortCriteria(bottomSpriteP, topSpriteP) \
    if (bottomSpriteP->destFrameRect.bottom > topSpriteP->destFrameRect.bottom)

// MAC: _SWSortSpriteLayer i386 0x000acfcf ppc 0x000b8374
SW_FUNC void SWSortSpriteLayer(SpriteLayerPtr theLayer)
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

// MAC: _SWPauseSpriteLayer i386 0x000ace4f ppc 0x000b8194
SW_FUNC void SWPauseSpriteLayer(SpriteLayerPtr spriteLayerP)
{
    SW_ASSERT(spriteLayerP != NULL, 708);

    spriteLayerP->isPaused = true;
}

// MAC: _SWUnpauseSpriteLayer i386 0x000ace8e ppc 0x000b81dc
SW_FUNC void SWUnpauseSpriteLayer(SpriteLayerPtr spriteLayerP)
{
    SW_ASSERT(spriteLayerP != NULL, 721);

    spriteLayerP->isPaused = false;
}

// MAC: _SWSetLayerAsNonScrolling i386 0x000acece ppc 0x000b822c
SW_FUNC void SWSetLayerAsNonScrolling(SpriteLayerPtr spriteLayerP, Boolean layerIsNonScrolling)
{
    SW_ASSERT(spriteLayerP != NULL, 735);

    spriteLayerP->layerIsNonScrolling = layerIsNonScrolling;
}

// MAC: _SWFindSpriteByPoint i386 0x000acf0f ppc 0x000b8280
SW_FUNC SpritePtr SWFindSpriteByPoint(SpriteLayerPtr spriteLayerP, SpritePtr startSpriteP, Point testPoint)
{
    SpritePtr curSpriteP;

    SW_ASSERT(spriteLayerP != NULL, 752);

    curSpriteP = (startSpriteP == NULL) ? spriteLayerP->tailSpriteP : startSpriteP;

    while ((curSpriteP != NULL) && !SWIsPointInSprite(curSpriteP, testPoint)) {
        curSpriteP = curSpriteP->prevSpriteP;
    }

    return curSpriteP;
}
#endif
