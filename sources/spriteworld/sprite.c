/* SpriteWorld's Sprite.c: sprites, made, moved and told how to look */
#include "macport.h"
#include "burger.h"
#include "spriteworld.h"
#include "render.h"

#define SW_FILE "Sprite.c"

// FUNCTION: EVNOVA 0x00474970
OSErr SWCreateSpriteFromCicnResource(SpriteWorldPtr destSpriteWorldP, SpritePtr *newSpriteP,
                                     void *spriteStorageP, short cIconID, short maxFrames,
                                     MaskType maskType)
{
    OSErr err;
    SpritePtr tempSpriteP;
    FramePtr newFrameP;
    short frame;

    SW_ASSERT(destSpriteWorldP != NULL, 366);

    *newSpriteP = NULL;

    err = SWCreateSprite(&tempSpriteP, spriteStorageP, maxFrames);

    if (err == noErr) {
        for (frame = 0; frame < maxFrames; frame++) {
            err = SWCreateFrameFromCicnResource(destSpriteWorldP, &newFrameP,
                    cIconID + frame, maskType);

            if (err == noErr) {
                err = SWAddFrame(tempSpriteP, newFrameP);
            }

            if (err != noErr) {
                SWDisposeFrame(&newFrameP);

                if (tempSpriteP->numFrames == 0) {
                    DeallocAPointer(tempSpriteP->frameArray);
                    tempSpriteP->frameArray = NULL;
                }

                SWDisposeSprite(&tempSpriteP);
                break;
            }
        }

        if (err == noErr) {
            SWSetSpriteFrameRange(tempSpriteP, 0, maxFrames - 1);
            SWSetCurrentFrameIndex(tempSpriteP, 0);
            *newSpriteP = tempSpriteP;
        }
    }

    SWSetStickyIfError(err);
    return err;
}

// FUNCTION: EVNOVA 0x00474ab0
OSErr SWCreateSpriteFromSinglePictXY(
        SpriteWorldPtr destSpriteWorldP,
        SpritePtr *newSpriteP,
        void *spriteStorageP,
        short pictResID,
        short maskResID,
        short frameWidth,
        short frameHeight,
        short borderWidth,
        short borderHeight,
        short maxFrames,
        MaskType maskType)
{
    OSErr err = noErr;
    PicHandle tempPic;
    GWorldPtr tempPictGWorldP, tempMaskGWorldP, tempTempMaskGWorldP;
    Rect frameRect;
    SpritePtr tempSpriteP;
    FramePtr newFrameP;
    short frame;
    Boolean needToInvertMask;

    SW_ASSERT(destSpriteWorldP != NULL, 719);

    tempPictGWorldP = NULL;
    tempMaskGWorldP = NULL;
    *newSpriteP = NULL;
    needToInvertMask = true;

    tempPic = GetPicture(pictResID);
    if (tempPic == NULL) {
        err = resNotFound;
    } else {
        QDReleaseResource(tempPic);
    }

    if (err == noErr) {
        err = SWCreateGWorldFromPictResource(destSpriteWorldP, &tempPictGWorldP, pictResID, false);

        if (err == noErr && maskType != kNoMask)
            err = SWCreateGWorldFromPictResource(destSpriteWorldP, &tempMaskGWorldP, maskResID, false);

        SWInvertGWorld(tempMaskGWorldP);

        if (err == noErr) {
            if (pictResID == maskResID && tempMaskGWorldP != NULL) {
                err = SWCreatePixelMaskFromGWorld(tempPictGWorldP, tempMaskGWorldP, NULL);
                needToInvertMask = false;
            }
        }

        if (maxFrames == 0) {
            /* BUG: tempPictGWorldP is NULL after an error */
            maxFrames = (GetWindowPortRect(tempPictGWorldP)->right / frameWidth) *
                        (GetWindowPortRect(tempPictGWorldP)->bottom / frameHeight);
        }

        if (err == noErr) {
            err = SWCreateSprite(&tempSpriteP, spriteStorageP, maxFrames);
        }

        if (err == noErr) {
            err = SWCreateFrameFromGWorldAndRectStart(&tempTempMaskGWorldP, frameWidth,
                    frameHeight, maskType);
        }

        if (err == noErr) {
            frameRect.left = 0;
            frameRect.top = 0;
            frameRect.right = frameWidth;
            frameRect.bottom = frameHeight;

            for (frame = 0; frame < maxFrames; frame++) {
                err = SWCreateFrameFromGWorldAndRectPartial(&newFrameP, tempPictGWorldP,
                        tempMaskGWorldP, tempTempMaskGWorldP, &frameRect, maskType);

                if (err == noErr) {
                    newFrameP->rleDataH = NULL;

                    err = SWAddFrame(tempSpriteP, newFrameP);
                    if (frame < maxFrames - 1) {
                        frameRect.left += frameWidth + borderWidth;
                        frameRect.right = frameRect.left + frameWidth;
                        if (frameRect.right >
                                GetWindowPortRect(tempPictGWorldP)->right) {
                            frameRect.left = 0;
                            frameRect.right = frameWidth;
                            frameRect.top += frameHeight + borderHeight;
                            frameRect.bottom = frameRect.top + frameHeight;

                            if (frameRect.bottom >
                                    GetWindowPortRect(tempPictGWorldP)->bottom) {
                                err = kOutOfRangeErr;
                            }
                        }
                    }
                }

                if (err != noErr) {
                    SWDisposeFrame(&newFrameP);
                    SWDisposeSprite(&tempSpriteP);
                    break;
                }
            }

            SWCreateFrameFromGWorldAndRectFinish(tempTempMaskGWorldP);
        }

        if (err == noErr) {
            if ((maskType & kPixelMask) != 0) {
                if (destSpriteWorldP->pixelDepth <= 8 && needToInvertMask) {
                    SWInvertGWorld(tempMaskGWorldP);
                }
            } else {
                if (tempMaskGWorldP != NULL) {
                    DisposeGWorld(tempMaskGWorldP);
                    tempMaskGWorldP = NULL;
                }
            }

            SWSetSpriteFrameRange(tempSpriteP, 0, maxFrames - 1);
            SWSetCurrentFrameIndex(tempSpriteP, 0);
            tempSpriteP->sharedPictGWorld = tempPictGWorldP;
            tempSpriteP->sharedMaskGWorld = tempMaskGWorldP;

            *newSpriteP = tempSpriteP;
        }
    }

    SWSetStickyIfError(err);
    return err;
}

// FUNCTION: EVNOVA 0x00474e90
OSErr SWCreateSpriteFromRLEResource(SpritePtr *newSpriteP, void *spriteStorageP,
                                    short rleResID, short maxFrames, short mask)
{
    SpritePtr tempSpriteP;
    FramePtr tempFrameP;
    RLEPixelDataHdl spriteData;
    short numFrames;
    short frame;
    OSErr err = noErr;
    GDHandle device;
    short depth;
    Rect frameRect;
    unsigned char createGWorld;

    device = GetGDevice();

    if (GetGDeviceDepth(device) == 8)
        spriteData = (RLEPixelDataHdl)GetResource(kRLE8ResType, rleResID);
    else
        spriteData = (RLEPixelDataHdl)GetResource(kRLEDResType, rleResID);

    if (spriteData != NULL) {
        *newSpriteP = NULL;

        if (err == noErr) {
            numFrames = (**spriteData).frames;
            depth = (**spriteData).depth;
            SetRect(&frameRect,
                0, 0,
                (**spriteData).width,
                (**spriteData).height);
        }

        if (maxFrames > 0 && numFrames > maxFrames)
            numFrames = maxFrames;

        err = SWCreateSprite(&tempSpriteP, spriteStorageP, numFrames);

        if (err == noErr) {
            createGWorld = (mask & (kSolidMask | kPixelMask
                                    )) != 0;

            for (frame = 0; err == noErr && frame < tempSpriteP->maxFrames; frame++) {
                err = SWCreateFrame(device, &tempFrameP, &frameRect, depth, createGWorld);

                if (err == noErr) {
                    tempFrameP->rleDataH = (RLEPixelDataHdl)spriteData;
                    tempFrameP->rleTokenStart = NULL;

                    err = SWAddFrame(tempSpriteP, tempFrameP);
                }
            }

            if (err == noErr) {
                SWSetSpriteFrameRange(tempSpriteP, 0, numFrames - 1);
                SWSetCurrentFrameIndex(tempSpriteP, 0);

                *newSpriteP = tempSpriteP;
            } else {
                SWDisposeSprite(&tempSpriteP);
            }
        }

        /* BUG: tempSpriteP is NULL after an error above */
        tempSpriteP->rleDataH = (RLEPixelDataHdl)spriteData;
        tempSpriteP->ownsRLEData = true;

        if (err == noErr)
            DetachResource((Handle)spriteData);
    } else {
        err = resNotFound;
    }

    SWSetStickyIfError(err);
    return err;
}

// FUNCTION: EVNOVA 0x00475050
OSErr SWCloneSprite(SpritePtr cloneSpriteP, SpritePtr *newSpriteP, void *spriteStorageP)
{
    SpritePtr tempSpriteP;
    short index;
    int32_t frameArraySize;
    OSErr err = noErr;

    if (cloneSpriteP == NULL)
        return kNilParameterErr;

    tempSpriteP = (spriteStorageP == NULL) ? (SpritePtr)AllocAPointer(sizeof(SpriteRec))
                                        : (SpritePtr)spriteStorageP;
    if (tempSpriteP == NULL)
        err = memFullErr;

    if (err == noErr) {
        SW_ASSERT(GetAPointerSize(tempSpriteP) >= sizeof(SpriteRec), 1400);

        *tempSpriteP = *cloneSpriteP;

        tempSpriteP->parentSpriteLayerP = NULL;
        tempSpriteP->nextSpriteP = NULL;
        tempSpriteP->prevSpriteP = NULL;

        tempSpriteP->spriteMoveProc = SWTempSpriteMoveProc;
        tempSpriteP->realSpriteMoveProc = cloneSpriteP->realSpriteMoveProc;
        tempSpriteP->ownsRLEData = false;
    }

    if (err == noErr) {
        frameArraySize = cloneSpriteP->maxFrames * sizeof(FramePtr);
        tempSpriteP->frameArray = (FramePtr *)AllocAPointerClear(frameArraySize);

        if (tempSpriteP->frameArray != NULL) {
            for (index = 0; index < cloneSpriteP->maxFrames; index++) {
                tempSpriteP->frameArray[index] = cloneSpriteP->frameArray[index];
                SW_ASSERT(tempSpriteP->frameArray[index] != NULL, 1430);
                tempSpriteP->frameArray[index]->useCount++;
            }
        } else {
            err = memFullErr;
            DeallocAPointer(tempSpriteP);
        }
    }

    if (err == noErr)
        *newSpriteP = tempSpriteP;

    SWSetStickyIfError(err);
    return err;
}

// FUNCTION: EVNOVA 0x00475470
void SWDisposeSprite(SpritePtr *deadSpritePP)
{
    SpritePtr deadSpriteP = *deadSpritePP;

    if (deadSpriteP != NULL) {
        if (!deadSpriteP->isEmptySprite)
            SWCloseSprite(deadSpriteP);

        DeallocAPointer(deadSpriteP);

        *deadSpritePP = NULL;
    }
}

// FUNCTION: EVNOVA 0x004754a0
void SWCloseSprite(SpritePtr deadSpriteP)
{
    short frame;
    Boolean framesDisposed;

    if (deadSpriteP != NULL) {
        if (deadSpriteP->ownsRLEData && deadSpriteP->rleDataH != NULL) {
            DeallocAHandle(deadSpriteP->rleDataH);
            deadSpriteP->rleDataH = NULL;
        }

        for (frame = 0; frame < deadSpriteP->numFrames; frame++) {
            framesDisposed = SWDisposeFrame(&deadSpriteP->frameArray[frame]);
        }

        /* BUG: read uninitialised when numFrames is 0 */
        if (framesDisposed) {
            if (deadSpriteP->sharedPictGWorld != NULL) {
                DisposeGWorld(deadSpriteP->sharedPictGWorld);
                deadSpriteP->sharedPictGWorld = NULL;
            }

            if (deadSpriteP->sharedMaskGWorld != NULL) {
                DisposeGWorld(deadSpriteP->sharedMaskGWorld);
                deadSpriteP->sharedMaskGWorld = NULL;
            }
        }

        if (deadSpriteP->frameArray != NULL) {
            DeallocAPointer(deadSpriteP->frameArray);
            deadSpriteP->frameArray = NULL;
        }
    }
}

// FUNCTION: EVNOVA 0x00475550
void SWLockSprite(SpritePtr srcSpriteP)
{
    register int32_t curFrame;
    FramePtr srcFrameP;
    RLEPixelDataHdl spriteData;
    int32_t dataLength;
    TokenDataType *tokens;
    int32_t offset;

    SW_ASSERT(srcSpriteP != NULL, 1623);

    for (curFrame = 0; curFrame < srcSpriteP->numFrames; curFrame++)
        SWLockFrame(srcSpriteP->frameArray[curFrame]);

    spriteData = srcSpriteP->rleDataH;
    if (spriteData != NULL) {
        LockAHandle((Handle)spriteData);

        dataLength = GetAHandleSize((Handle)spriteData) - kRLEResourceHeaderSize;
        SW_ASSERT(dataLength > 0, 1642);

        offset = 0;
        tokens = (TokenDataType *)(*spriteData + 1);

        for (curFrame = 0; curFrame < srcSpriteP->numFrames; curFrame++) {
            srcFrameP = srcSpriteP->frameArray[curFrame];
            SW_ASSERT(srcFrameP->rleDataH == spriteData, 1656);

            srcFrameP->rleTokenStart = (unsigned char *)tokens;

            while (*tokens != (kEndShapeToken << kTokenShift)) {
                SW_ASSERT((*tokens >> kTokenShift) == kLineStartToken, 1665);

                offset += (*tokens & kCountMask) + sizeof(TokenDataType);
                tokens = (TokenDataType *)((char *)tokens + sizeof(TokenDataType) +
                                           (*tokens & kCountMask));

                SW_ASSERT(offset <= dataLength, 1672);
            }

            offset += sizeof(TokenDataType);
            tokens = (TokenDataType *)((char *)tokens + sizeof(TokenDataType));
        }
    }
}

// FUNCTION: EVNOVA 0x004756c0
void SWUnlockSprite(SpritePtr srcSpriteP)
{
    register int32_t curFrame;
    Handle spriteData;
    FramePtr srcFrameP;

    SW_ASSERT(srcSpriteP != NULL, 1693);

    if (srcSpriteP->frameArray != NULL)
        for (curFrame = 0; curFrame < srcSpriteP->numFrames; curFrame++)
            SWUnlockFrame(srcSpriteP->frameArray[curFrame]);

    spriteData = (Handle)srcSpriteP->frameArray[0]->rleDataH; /* BUG: read even when frameArray is NULL */
    if (spriteData != NULL) {
        for (curFrame = 0; curFrame < srcSpriteP->numFrames; curFrame++) {
            srcFrameP = srcSpriteP->frameArray[curFrame];

            srcFrameP->rleTokenStart = NULL;
        }

        UnlockAHandle(spriteData);
    }
}

// FUNCTION: EVNOVA 0x00475740
OSErr SWAddFrame(SpritePtr srcSpriteP, FramePtr newFrameP)
{
    OSErr err = noErr;

    SW_ASSERT(srcSpriteP != NULL && newFrameP != NULL, 1783);

    if (srcSpriteP->numFrames < srcSpriteP->maxFrames) {
        srcSpriteP->frameArray[srcSpriteP->numFrames] = newFrameP;

        srcSpriteP->numFrames++;
        newFrameP->useCount++;
    } else {
        err = kMaxFramesErr;
    }

    SWSetStickyIfError(err);
    return err;
}

// FUNCTION: EVNOVA 0x004757a0
void SWStdSpriteDrawProc(FramePtr srcFrameP, FramePtr dstFrameP, Rect *srcRect, Rect *dstRect)
{
    SW_ASSERT(srcFrameP->isFrameLocked && dstFrameP->isFrameLocked, 1892);

    CopyBits(GetPortBitMapForCopyBits(srcFrameP->framePort),
             GetPortBitMapForCopyBits(dstFrameP->framePort),
             srcRect, dstRect, srcCopy, srcFrameP->maskRgn);
}

// FUNCTION: EVNOVA 0x00475800
void SWTempSpriteMoveProc(SpritePtr srcSpriteP)
{
    srcSpriteP->spriteMoveProc = srcSpriteP->realSpriteMoveProc;

    if (srcSpriteP->needsToBeDrawn == false) {
        if (srcSpriteP->realSpriteMoveProc != NULL)
            (*srcSpriteP->realSpriteMoveProc)(srcSpriteP);
    }
}

// FUNCTION: EVNOVA 0x00475830
void SWSetCurrentFrameIndex(SpritePtr srcSpriteP, short frameIndex)
{
    register FramePtr newFrameP;
    short horizOffset, vertOffset;

    SW_ASSERT(srcSpriteP != NULL, 2025);

    if (frameIndex < 0)
        frameIndex = 0;

    frameIndex = frameIndex % srcSpriteP->numFrames;

    if (frameIndex < srcSpriteP->numFrames) {
        newFrameP = srcSpriteP->frameArray[frameIndex];

        if (srcSpriteP->curFrameP == NULL)
            srcSpriteP->curFrameP = newFrameP;

        horizOffset = (srcSpriteP->destFrameRect.left - newFrameP->frameRect.left) +
                    (srcSpriteP->curFrameP->hotSpotH - newFrameP->hotSpotH);
        vertOffset = (srcSpriteP->destFrameRect.top - newFrameP->frameRect.top) +
                    (srcSpriteP->curFrameP->hotSpotV - newFrameP->hotSpotV);

        srcSpriteP->curFrameP = newFrameP;
        srcSpriteP->destFrameRect = newFrameP->frameRect;

        if (srcSpriteP->scaledWidth > 0)
            srcSpriteP->destFrameRect.right = srcSpriteP->destFrameRect.left +
                                                srcSpriteP->scaledWidth;
        if (srcSpriteP->scaledHeight > 0)
            srcSpriteP->destFrameRect.bottom = srcSpriteP->destFrameRect.top +
                                                srcSpriteP->scaledHeight;

        srcSpriteP->destFrameRect.left += horizOffset;
        srcSpriteP->destFrameRect.right += horizOffset;
        srcSpriteP->destFrameRect.top += vertOffset;
        srcSpriteP->destFrameRect.bottom += vertOffset;

        srcSpriteP->curFrameIndex = frameIndex;

        srcSpriteP->needsToBeDrawn = true;
    }
}

// FUNCTION: EVNOVA 0x00475940
void SWSetSpriteCollideProc(SpritePtr srcSpriteP, CollideProcPtr collideProc)
{
    SW_ASSERT(srcSpriteP != NULL, 2079);

    srcSpriteP->spriteCollideProc = collideProc;
}

// FUNCTION: EVNOVA 0x00475970
OSErr SWSetSpriteDrawProc(SpritePtr srcSpriteP, DrawProcPtr drawProc)
{
    OSErr err = noErr;
    FramePtr headFrameP = NULL;

    SW_ASSERT(srcSpriteP != NULL && drawProc != NULL, 2112);

    headFrameP = srcSpriteP->frameArray[0];
    if (headFrameP != NULL) {
        if (headFrameP->frameDepth < 8) {
            if ((drawProc == BlitPixieRectDrawProc) ||
                (drawProc == BlitPixieMaskDrawProc) ||
                (drawProc == BlitPixiePartialMaskDrawProc) ||
                (drawProc == BlitPixieRLEDrawProc)
                ) {
                err = kWrongDepthErr;
            }
        }
    }

    if (headFrameP->framePort == NULL) { /* BUG: read even when headFrameP is NULL */
        if (
            (drawProc == BlitPixieRectDrawProc)
            || (drawProc == BlitPixieMaskDrawProc) ||
            (drawProc == BlitPixiePartialMaskDrawProc) ||
            (drawProc == BlitPixieMaskDrawProc) || /* these two again, to no effect */
            (drawProc == BlitPixiePartialMaskDrawProc)
            ) {
            err = kWrongMaskErr;
        }
    }

    if (headFrameP->maskPort == NULL) {
        if (
            (drawProc == BlitPixieMaskDrawProc) ||
            (drawProc == BlitPixiePartialMaskDrawProc)
            ) {
            err = kWrongMaskErr;
        }
    }

    if (drawProc == BlitPixieRLEDrawProc && headFrameP->rleDataH == NULL) {
        err = kSpriteNotCompiledErr;
    }

    if (err == noErr)
        srcSpriteP->frameDrawProc = drawProc;

    SWSetStickyIfError(err);
    return err;
}

// FUNCTION: EVNOVA 0x00475a60
void SWSetSpriteFrameRange(SpritePtr srcSpriteP, short firstFrameIndex, short lastFrameIndex)
{
    SW_ASSERT(srcSpriteP != NULL, 2253);

    if (firstFrameIndex < 0)
        firstFrameIndex = 0;

    if (lastFrameIndex > srcSpriteP->maxFrames - 1)
        lastFrameIndex = srcSpriteP->maxFrames - 1;

    srcSpriteP->firstFrameIndex = firstFrameIndex;
    srcSpriteP->lastFrameIndex = lastFrameIndex;

    if (srcSpriteP->curFrameIndex < firstFrameIndex)
        SWSetCurrentFrameIndex(srcSpriteP, firstFrameIndex);
    else if (srcSpriteP->curFrameIndex > lastFrameIndex)
        SWSetCurrentFrameIndex(srcSpriteP, lastFrameIndex);
}

// FUNCTION: EVNOVA 0x00475af0
void SWSetSpriteLocation(SpritePtr srcSpriteP, short horizLoc, short vertLoc)
{
    SW_ASSERT(srcSpriteP != NULL, 2308);

    horizLoc -= srcSpriteP->curFrameP->hotSpotH;
    vertLoc -= srcSpriteP->curFrameP->hotSpotV;

    srcSpriteP->destFrameRect.bottom = vertLoc + (srcSpriteP->destFrameRect.bottom -
                                                srcSpriteP->destFrameRect.top);
    srcSpriteP->destFrameRect.right = horizLoc + (srcSpriteP->destFrameRect.right -
                                                srcSpriteP->destFrameRect.left);
    srcSpriteP->destFrameRect.top = vertLoc;
    srcSpriteP->destFrameRect.left = horizLoc;

    srcSpriteP->deltaFrameRect = srcSpriteP->destFrameRect;

    srcSpriteP->needsToBeDrawn = true;
}

// FUNCTION: EVNOVA 0x00475b80
void SWSetSpriteVisible(SpritePtr srcSpriteP, unsigned char isVisible)
{
    if (srcSpriteP == NULL)
        return;

    SW_ASSERT(srcSpriteP != NULL, 2398);

    if (srcSpriteP->isVisible != isVisible) {
        if (isVisible && !srcSpriteP->needsToBeDrawn && !srcSpriteP->needsToBeErased)
            srcSpriteP->justBecameVisible = true;

        srcSpriteP->isVisible = isVisible;
        srcSpriteP->needsToBeDrawn = true;
        srcSpriteP->needsToBeErased = !isVisible;
    }
}

// FUNCTION: EVNOVA 0x00475be0
Boolean SWRadiusCollision(SpritePtr srcSpriteP, SpritePtr dstSpriteP)
{
    Point centerOne, centerTwo;
    register short radiusOne, radiusTwo;
    register short horizDistance, vertDistance;

    SW_ASSERT(srcSpriteP != NULL && dstSpriteP != NULL, 2670);

    radiusOne = (srcSpriteP->destFrameRect.right - srcSpriteP->destFrameRect.left) / 2;
    radiusTwo = (dstSpriteP->destFrameRect.right - dstSpriteP->destFrameRect.left) / 2;

    centerOne.h = srcSpriteP->destFrameRect.left + radiusOne;
    centerOne.v = srcSpriteP->destFrameRect.top + radiusOne;
    centerTwo.h = dstSpriteP->destFrameRect.left + radiusTwo;
    centerTwo.v = dstSpriteP->destFrameRect.top + radiusTwo;

    horizDistance = centerOne.h - centerTwo.h;
    vertDistance = centerOne.v - centerTwo.v;

    return ((horizDistance * horizDistance) + (vertDistance * vertDistance) <
        ((radiusOne + radiusTwo) * (radiusOne + radiusTwo)));
}

// FUNCTION: EVNOVA 0x00475c80
Boolean SWRLECollision(SpritePtr srcSpriteP, SpritePtr dstSpriteP)
{
    Boolean collision;
    Rect sectRect;
    Rect srcSectRect;
    Rect dstSectRect;
    FramePtr srcFrameP, dstFrameP;

    SW_ASSERT(srcSpriteP != NULL && dstSpriteP != NULL, 2761);
    SW_ASSERT(srcSpriteP->curFrameP->rleDataH != NULL, 2762);
    SW_ASSERT(dstSpriteP->curFrameP->rleDataH != NULL, 2763);
    SW_ASSERT(srcSpriteP->curFrameP->isFrameLocked, 2764);
    SW_ASSERT(dstSpriteP->curFrameP->isFrameLocked, 2765);

    sectRect.left = SW_MAX(srcSpriteP->destFrameRect.left, dstSpriteP->destFrameRect.left);
    sectRect.top = SW_MAX(srcSpriteP->destFrameRect.top, dstSpriteP->destFrameRect.top);
    sectRect.right = SW_MIN(srcSpriteP->destFrameRect.right, dstSpriteP->destFrameRect.right);
    sectRect.bottom = SW_MIN(srcSpriteP->destFrameRect.bottom, dstSpriteP->destFrameRect.bottom);

    if (sectRect.right > sectRect.left && sectRect.bottom > sectRect.top) {
        srcFrameP = srcSpriteP->curFrameP;
        dstFrameP = dstSpriteP->curFrameP;

        srcSectRect.left = (sectRect.left - srcSpriteP->destFrameRect.left);
        srcSectRect.top = (sectRect.top - srcSpriteP->destFrameRect.top);
        srcSectRect.right = (sectRect.right - srcSpriteP->destFrameRect.left);
        srcSectRect.bottom = (sectRect.bottom - srcSpriteP->destFrameRect.top);

        dstSectRect.left = (sectRect.left - dstSpriteP->destFrameRect.left);
        dstSectRect.top = (sectRect.top - dstSpriteP->destFrameRect.top);
        dstSectRect.right = (sectRect.right - dstSpriteP->destFrameRect.left);
        dstSectRect.bottom = (sectRect.bottom - dstSpriteP->destFrameRect.top);

        collision = BlitPixieRLECollisionProc(srcSpriteP, dstSpriteP, &srcSectRect, &dstSectRect);
    } else
        collision = false;

    return collision;
}

// FUNCTION: EVNOVA 0x00475e20
Boolean SWRLECollisionWithPoint(SpritePtr srcSpriteP, Point *testPoint)
{
    Boolean collision;

    SW_ASSERT(srcSpriteP != NULL, 2810);
    SW_ASSERT(srcSpriteP->curFrameP->rleDataH != NULL, 2811);
    SW_ASSERT(srcSpriteP->curFrameP->isFrameLocked, 2812);

    if (testPoint->h >= srcSpriteP->destFrameRect.left &&
        testPoint->h <= srcSpriteP->destFrameRect.right &&
        testPoint->v >= srcSpriteP->destFrameRect.top &&
        testPoint->v <= srcSpriteP->destFrameRect.bottom)
    {
        collision = BlitPixieRLEPointCollisionProc(srcSpriteP, testPoint,
                                                   &srcSpriteP->destFrameRect);
    } else
        collision = false;

    return collision;
}

// FUNCTION: EVNOVA 0x00475ec0
Boolean SWIsSpriteInRect(SpritePtr srcSpriteP, Rect *testRect)
{
    SW_ASSERT(srcSpriteP != NULL, 2836);

    return ((SW_COLLISION_RECT_TOP(srcSpriteP) < testRect->bottom) &&
            (SW_COLLISION_RECT_BOTTOM(srcSpriteP) > testRect->top) &&
            (SW_COLLISION_RECT_LEFT(srcSpriteP) < testRect->right) &&
            (SW_COLLISION_RECT_RIGHT(srcSpriteP) > testRect->left));
}
