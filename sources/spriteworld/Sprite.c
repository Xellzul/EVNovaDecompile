/* SpriteWorld's Sprite.c: sprites, made, moved and told how to look */
#pragma optimization_level 4 /* gcc obeys it: this file is compiled with -O4 */
#define SW_FILE "Sprite.c"
#include "SpriteWorldUtils.h"
#include "game.h"
#include "render.h"

// i386 0x000a8b30 ppc 0x000b3b20
void DebugInteger(long n)
{
    Str255 s;

    NumToString(n, s);
    DebugStr(s);
}

// i386 0x000a8b60 ppc 0x000b3b4c
OSErr SWCreateSprite(SpritePtr *newSpriteP, void *spriteStorageP, short maxFrames)
{
    OSErr err = noErr;
    SpritePtr tempSpriteP;
    long frameArraySize;

    *newSpriteP = NULL;

    tempSpriteP = (spriteStorageP == NULL) ? (SpritePtr)NewPtr(sizeof(SpriteRec))
                                        : (SpritePtr)spriteStorageP;

    if (tempSpriteP != NULL) {
        frameArraySize = (long)maxFrames * sizeof(FramePtr);

        tempSpriteP->frameArray = (FramePtr *)NewPtrClear(frameArraySize);

        if (tempSpriteP->frameArray != NULL) {
            tempSpriteP->parentSpriteLayerP = NULL;
            tempSpriteP->nextSpriteP = NULL;
            tempSpriteP->prevSpriteP = NULL;

            tempSpriteP->isVisible = true;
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
            tempSpriteP->maxFrames = maxFrames;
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
            tempSpriteP->isEmptySprite = false;
            tempSpriteP->splitDeltaRect = false;

            *newSpriteP = tempSpriteP;
        } else {
            err = MemError();

            DisposePtr((Ptr)tempSpriteP);
        }
    } else {
        err = MemError();
    }

    SWSetStickyIfError(err);
    return err;
}

/* a sprite that gets its picture later */
// i386 0x000a8df4 ppc 0x000b3d40
OSErr SWCreateEmptySprite(SpritePtr *newSpriteP, void *spriteStorageP)
{
    OSErr err = noErr;
    SpritePtr tempSpriteP;

    *newSpriteP = NULL;

    tempSpriteP = (spriteStorageP == NULL) ? (SpritePtr)NewPtr(sizeof(SpriteRec))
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
        err = MemError();
    }

    SWSetStickyIfError(err);
    return err;
}

// i386 0x000aa808 ppc 0x000b55b0
OSErr SWCreateSpriteFromCicnResource(SpriteWorldPtr destSpriteWorldP, SpritePtr *newSpriteP,
                                     void *spriteStorageP, short cIconID, short maxFrames,
                                     MaskType maskType)
{
    OSErr err;
    SpritePtr tempSpriteP;
    FramePtr newFrameP;
    short frame;

    SW_ASSERT(destSpriteWorldP != NULL, 350);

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
                    DisposePtr((Ptr)tempSpriteP->frameArray);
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

static void CalcMaxWidthHeight(RectArrayPtr newRectArrayP, short *maxWidthP, short *maxHeightP);

// i386 0x000aa6b9 ppc 0x000b5460
OSErr SWCreateSpriteFromPictResource(
    SpriteWorldPtr destSpriteWorldP,
    SpritePtr* newSpriteP,
    void* spriteStorageP,
    short pictResID,
    short maskResID,
    short maxFrames,
    MaskType maskType)
{
    OSErr err;
    SpritePtr tempSpriteP;
    FramePtr newFrameP;
    short frame;

    SW_ASSERT(destSpriteWorldP != NULL, 414);

    *newSpriteP = NULL;

    err = SWCreateSprite(&tempSpriteP, spriteStorageP, maxFrames);

    if (err == noErr) {
        for (frame = 0; frame < maxFrames; frame++) {
            err = SWCreateFrameFromPictResource(destSpriteWorldP, &newFrameP,
                    pictResID + frame, maskResID + frame, maskType);

            if (err == noErr) {
                err = SWAddFrame(tempSpriteP, newFrameP);
            }

            if (err != noErr) {
                SWDisposeFrame(&newFrameP);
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

// i386 0x000aa07b ppc 0x000b4ec8
OSErr SWCreateSpriteFromSinglePict(
    SpriteWorldPtr destSpriteWorldP,
    SpritePtr* newSpriteP,
    void* spriteStorageP,
    short pictResID,
    short maskResID,
    short frameDimension,
    short borderWidth,
    MaskType maskType)
{
    OSErr err = noErr;
    Handle rectArrayHndl;
    RectArrayPtr newRectArrayP;
    PicHandle tempPic;
    GWorldPtr tempPictGWorldP;
    GWorldPtr tempMaskGWorldP;
    GWorldPtr tempTempMaskGWorldP;
    Rect frameRect;
    Boolean verticalStrip;
    SpritePtr tempSpriteP;
    FramePtr newFrameP;
    short maxFrames;
    short frame;
    short maxWidth, maxHeight;
    Boolean needToInvertMask;

    SW_ASSERT(destSpriteWorldP != NULL, 483);

    tempPictGWorldP = NULL;
    tempMaskGWorldP = NULL;
    *newSpriteP = NULL;
    rectArrayHndl = NULL;
    needToInvertMask = true;

    if (frameDimension == 0) {
        rectArrayHndl = Get1Resource('nrct', pictResID);

        if (rectArrayHndl == NULL) {
            err = MemError();
            if (err == noErr)
                err = resNotFound;
        } else {
            HLock(rectArrayHndl);
            newRectArrayP = (RectArrayPtr)*rectArrayHndl;
            maxFrames = newRectArrayP->numFrames;
            CalcMaxWidthHeight(newRectArrayP, &maxWidth, &maxHeight);
        }
    } else {
        tempPic = GetPicture(pictResID);
        if (tempPic == nil) {
            err = MemError();
            if (err == noErr)
                err = resNotFound;
        } else {
            frameRect = (**(tempPic)).picFrame;
            OffsetRect(&frameRect, -frameRect.left, -frameRect.top);
            ReleaseResource((Handle)tempPic);
            if (frameRect.right-frameRect.left < frameRect.bottom-frameRect.top) {
                verticalStrip = true;
                maxFrames = frameRect.bottom/frameDimension;
                frameRect.bottom = -borderWidth;
                maxWidth = frameRect.right-frameRect.left;
                maxHeight = frameDimension;
            } else {
                verticalStrip = false;
                maxFrames = frameRect.right/frameDimension;
                frameRect.right = -borderWidth;
                maxWidth = frameDimension;
                maxHeight = frameRect.bottom-frameRect.top;
            }
        }
    }

    if (err == noErr) {
        err = SWCreateSprite(&tempSpriteP, spriteStorageP, maxFrames);

        if (err == noErr) {
            err = SWCreateGWorldFromPictResource(destSpriteWorldP, &tempPictGWorldP, pictResID);

            if (err == noErr && maskType != kNoMask)
                err = SWCreateGWorldFromPictResource(
                    destSpriteWorldP, &tempMaskGWorldP, maskResID);

            if (err == noErr) {
                if (pictResID == maskResID && tempMaskGWorldP != NULL) {
                    err = SWCreatePixelMaskFromGWorld(tempPictGWorldP, tempMaskGWorldP,  NULL);
                    needToInvertMask = false;

                    if (destSpriteWorldP->pixelDepth <= 8 && (maskType & kRegionMask) != 0) {
                        SWInvertGWorld(tempMaskGWorldP);
                        needToInvertMask = true;
                    }
                } else if ((maskType & kPixelMask) != 0) {
                    SWFixImageGWorld(tempPictGWorldP, tempMaskGWorldP,  NULL);
                }
            }

            if (err == noErr) {
                err = SWCreateFrameFromGWorldAndRectStart(&tempTempMaskGWorldP, maxWidth,
                    maxHeight, maskType);
            }

            if (err == noErr) {
                for (frame = 0; frame < maxFrames; frame++) {
                    if (frameDimension == 0) {
                        frameRect = newRectArrayP->frameRects[frame];
                    } else {
                        if (verticalStrip) {
                            frameRect.top = frameRect.bottom + borderWidth;
                            frameRect.bottom = frameRect.top + frameDimension;
                        } else {
                            frameRect.left = frameRect.right + borderWidth;
                            frameRect.right = frameRect.left + frameDimension;
                        }
                    }

                    err = SWCreateFrameFromGWorldAndRectPartial(&newFrameP, tempPictGWorldP,
                            tempMaskGWorldP, tempTempMaskGWorldP, &frameRect, maskType);

                    if (err == noErr) {
                        err = SWAddFrame(tempSpriteP, newFrameP);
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
    }

    if (rectArrayHndl != NULL) {
        HUnlock(rectArrayHndl);
        ReleaseResource(rectArrayHndl);
    }

    SWSetStickyIfError(err);
    return err;
}

// i386 0x000a9bee ppc 0x000b4adc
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

    SW_ASSERT(destSpriteWorldP != NULL, 699);

    tempPictGWorldP = NULL;
    tempMaskGWorldP = NULL;
    *newSpriteP = NULL;
    needToInvertMask = true;

    tempPic = GetPicture(pictResID);
    if (tempPic == NULL) {
        err = MemError();
        if (err == noErr)
            err = resNotFound;
    } else {
        ReleaseResource((Handle)tempPic);
    }

    if (err == noErr) {
        err = SWCreateGWorldFromPictResource(destSpriteWorldP, &tempPictGWorldP, pictResID);

        if (err == noErr && maskType != kNoMask)
            err = SWCreateGWorldFromPictResource(destSpriteWorldP, &tempMaskGWorldP, maskResID);

        SWInvertGWorld(tempMaskGWorldP);

        if (err == noErr) {
            if (pictResID == maskResID && tempMaskGWorldP != NULL) {
                err = SWCreatePixelMaskFromGWorld(tempPictGWorldP, tempMaskGWorldP, NULL);
                needToInvertMask = false;

                if (destSpriteWorldP->pixelDepth <= 8 && (maskType & kRegionMask) != 0) {
                    SWInvertGWorld(tempMaskGWorldP);
                    needToInvertMask = true;
                }
            }
        }

        if (maxFrames == 0) {
            maxFrames = (GetCPortPortRect(tempPictGWorldP)->right / frameWidth) * /* BUG: tempPictGWorldP is NULL after an error */
                        (GetCPortPortRect(tempPictGWorldP)->bottom / frameHeight);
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
                                GetCPortPortRect(tempPictGWorldP)->right) {
                            frameRect.left = 0;
                            frameRect.right = frameWidth;
                            frameRect.top += frameHeight + borderHeight;
                            frameRect.bottom = frameRect.top + frameHeight;

                            if (frameRect.bottom >
                                    GetCPortPortRect(tempPictGWorldP)->bottom) {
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

// i386 0x000a9990 ppc 0x000b48b8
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
    char state;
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
                                    | kRegionMask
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

        if (err == noErr) {
            state = HGetState((Handle)spriteData);
            if (state & kHandleIsResourceMask) {
                DetachResource((Handle)spriteData);
                err = ResError();
            }
        }
    } else {
        err = ResError();
        if (err == noErr)
            err = resNotFound;
    }

    SWSetStickyIfError(err);
    return err;
}

// i386 0x000aaadf ppc 0x000b589c
OSErr SWUpdateSpriteFromPictResource(SpritePtr theSpriteP, short pictResID)
{
    OSErr err = noErr;
    GDHandle currentGDH;
    GWorldPtr currentGWorld;
    GWorldPtr frameGWorld;
    PicHandle pictH;
    Rect frameRect;
    short frame;

    SW_ASSERT(theSpriteP != NULL, 1103);

    GetGWorld(&currentGWorld, &currentGDH);

    SWLockSprite(theSpriteP);

    if (theSpriteP->sharedPictGWorld != NULL) {
        SetGWorld(theSpriteP->sharedPictGWorld, NULL);
        pictH = GetPicture(pictResID);
        if (pictH != NULL) {
            frameRect = *GetCPortPortRect(theSpriteP->sharedPictGWorld);
            EraseRect(&frameRect);
            DrawPicture(pictH, &frameRect);
            ReleaseResource((Handle)pictH);

            SWFastWhitenGWorld(theSpriteP->sharedPictGWorld);
        } else {
            err = MemError();
            if (err == noErr)
                err = resNotFound;
        }
    } else {
        for (frame = 0; frame < theSpriteP->maxFrames; frame++) {
            frameGWorld = theSpriteP->frameArray[frame]->framePort;

            if (frameGWorld != NULL) {
                SetGWorld(frameGWorld, nil);
                pictH = GetPicture(pictResID + frame);
                if (pictH != NULL) {
                    frameRect = *GetCPortPortRect(frameGWorld);
                    EraseRect(&frameRect);
                    DrawPicture(pictH, &frameRect);
                    ReleaseResource((Handle)pictH);

                    SWFastWhitenGWorld(frameGWorld);
                } else {
                    err = MemError();
                    if (err == noErr)
                        err = resNotFound;
                    break;
                }
            }
        }
    }
    SW_SET_GWORLD(currentGWorld, currentGDH);

    SWSetStickyIfError(err);
    return err;
}

static void CalcMaxWidthHeight(RectArrayPtr newRectArrayP, short *maxWidthP, short *maxHeightP)
{
    short frame;
    Rect *rectP;
    short maxWidth, maxHeight;

    maxWidth = 0;
    maxHeight = 0;

    rectP = &newRectArrayP->frameRects[0];
    for(frame = 0; frame < newRectArrayP->numFrames; frame++) {
        if (rectP->right - rectP->left > maxWidth) {
            maxWidth = rectP->right - rectP->left;
        }
        if (rectP->bottom - rectP->top > maxHeight) {
            maxHeight = rectP->bottom - rectP->top;
        }
        rectP++;
    }
    *maxWidthP = maxWidth;
    *maxHeightP =maxHeight;
}

// i386 0x000a92c6 ppc 0x000b41e4
OSErr SWSaveRLESprite(SpritePtr srcSpriteP, short rleResID)
{
    OSErr err = noErr;
    Handle spriteData;
    Handle oldResHandle;

    spriteData = (Handle)srcSpriteP->rleDataH;
    if (spriteData == NULL)
        err = kSpriteNotCompiledErr;

    HLock(spriteData);
    HNoPurge(spriteData);

    if (err == noErr) {
        if (GetGDeviceDepth(GetGDevice()) == 8)
            oldResHandle = GetResource(kRLE8ResType, rleResID);
        else
            oldResHandle = GetResource(kRLEDResType, rleResID);
        if (oldResHandle != NULL)
            RemoveResource(oldResHandle);

        HLock(spriteData);
        if (GetGDeviceDepth(GetGDevice()) == 8)
            AddResource(spriteData, kRLE8ResType, rleResID, "\p");
        else
            AddResource(spriteData, kRLEDResType, rleResID, "\p");
        ChangedResource(spriteData);
        WriteResource(spriteData);
        UpdateResFile(CurResFile());
        DetachResource(spriteData);
    }

    SWSetStickyIfError(err);
    return err;
}

// i386 0x000a9419 ppc 0x000b430c
OSErr SWCloneSprite(SpritePtr cloneSpriteP, SpritePtr *newSpriteP, void *spriteStorageP)
{
    SpritePtr tempSpriteP;
    short index;
    long frameArraySize;
    OSErr err = noErr;

    if (cloneSpriteP == NULL)
        return kNilParameterErr;

    tempSpriteP = (spriteStorageP == NULL) ? (SpritePtr)NewPtr(sizeof(SpriteRec))
                                        : (SpritePtr)spriteStorageP;
    if (tempSpriteP == NULL)
        err = MemError();

    if (err == noErr) {
        SW_ASSERT(GetPtrSize((Ptr)tempSpriteP) >= sizeof(SpriteRec), 1361);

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
        tempSpriteP->frameArray = (FramePtr *)NewPtrClear(frameArraySize);

        if (tempSpriteP->frameArray != NULL) {
            for (index = 0; index < cloneSpriteP->maxFrames; index++) {
                tempSpriteP->frameArray[index] = cloneSpriteP->frameArray[index];
                SW_ASSERT(tempSpriteP->frameArray[index] != NULL, 1391);
                tempSpriteP->frameArray[index]->useCount++;
            }
        } else {
            err = MemError();
            DisposePtr((Ptr)tempSpriteP);
        }
    }

    if (err == noErr)
        *newSpriteP = tempSpriteP;

    SWSetStickyIfError(err);
    return err;
}

// i386 0x000a979a ppc 0x000b46f4
OSErr SWCloneSpriteFromTile(
    SpriteWorldPtr spriteWorldP,
    SpritePtr* newSpriteP,
    void* spriteStorageP,
    short firstTileID,
    short lastTileID)
{
    OSErr err;
    SpritePtr tempSpriteP;
    FramePtr tileFrameP;
    short curTileID, curIndex, numFrames;

    SW_ASSERT(firstTileID <= lastTileID, 1427);
    SW_ASSERT(spriteWorldP->tileFrameArray != NULL, 1428);
    SW_ASSERT(firstTileID >= 0 && lastTileID < spriteWorldP->maxNumTiles, 1429);

    *newSpriteP = NULL;
    numFrames = (lastTileID - firstTileID) + 1;
    err = SWCreateSprite(&tempSpriteP, spriteStorageP, numFrames);

    if (err == noErr) {
        for (curTileID = firstTileID; curTileID <= lastTileID; curTileID++) {
            tileFrameP = spriteWorldP->tileFrameArray[curTileID];
            SW_ASSERT(tileFrameP != NULL, 1440);
            err = SWAddFrame(tempSpriteP, tileFrameP);

            if (err != noErr) {
                SWDisposeSprite(&tempSpriteP);
                break;
            }
        }

        if (err == noErr) {
            SWSetSpriteFrameRange(tempSpriteP, 0, numFrames - 1);

            curIndex = spriteWorldP->curTileImage[firstTileID];
            if (curIndex >= firstTileID && curIndex <= lastTileID)
                curIndex = spriteWorldP->curTileImage[firstTileID] - firstTileID;
            else
                curIndex = 0;

            SWSetCurrentFrameIndex(tempSpriteP, curIndex);
            *newSpriteP = tempSpriteP;
        }
    }

    SWSetStickyIfError(err);
    return err;
}

// i386 0x000a95dc ppc 0x000b450c
void SWRemoveSpriteFromAnimation(
    SpriteWorldPtr spriteWorldP,
    SpritePtr spriteP,
    Boolean disposeOfSprite)
{
    SW_ASSERT(spriteWorldP != NULL && spriteP != NULL, 1481);

    SWSetSpriteVisible(spriteP, false);
    SWRemoveSprite(spriteP);
    SWAddSprite(spriteWorldP->deadSpriteLayerP, spriteP);

    if (disposeOfSprite) {
        spriteP->spriteRemoval = kSWRemoveAndDisposeSprite;
    } else {
        spriteP->spriteRemoval = kSWRemoveSprite;
    }
}

// i386 0x000a974e ppc 0x000b468c
void SWDisposeSprite(SpritePtr *deadSpritePP)
{
    SpritePtr deadSpriteP = *deadSpritePP;

    if (deadSpriteP != NULL) {
        if (!deadSpriteP->isEmptySprite)
            SWCloseSprite(deadSpriteP);

        DisposePtr((Ptr)deadSpriteP);

        *deadSpritePP = NULL;
    }
}

// i386 0x000a9666 ppc 0x000b459c
void SWCloseSprite(SpritePtr deadSpriteP)
{
    short frame;
    Boolean framesDisposed;

    if (deadSpriteP != NULL) {
        if (deadSpriteP->ownsRLEData && deadSpriteP->rleDataH != NULL) {
            DisposeHandle((Handle)deadSpriteP->rleDataH);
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
            DisposePtr((Ptr)deadSpriteP->frameArray);
            deadSpriteP->frameArray = NULL;
        }
    }
}

// i386 0x000aa965 ppc 0x000b5710
void SWLockSprite(SpritePtr srcSpriteP)
{
    register long curFrame;
    FramePtr srcFrameP;
    RLEPixelDataHdl spriteData;
    long dataLength;
    TokenDataType *tokens;
    long offset;

    SW_ASSERT(srcSpriteP != NULL, 1585);

    for (curFrame = 0; curFrame < srcSpriteP->numFrames; curFrame++)
        SWLockFrame(srcSpriteP->frameArray[curFrame]);

    spriteData = srcSpriteP->rleDataH;
    if (spriteData != NULL) {
        HLock((Handle)spriteData);

        dataLength = GetHandleSize((Handle)spriteData) - kRLEResourceHeaderSize;
        SW_ASSERT(dataLength > 0, 1604);

        offset = 0;
        tokens = (TokenDataType *)(*spriteData + 1);
        (char *)tokens -= (long)tokens & 3;

        for (curFrame = 0; curFrame < srcSpriteP->numFrames; curFrame++) {
            srcFrameP = srcSpriteP->frameArray[curFrame];
            SW_ASSERT(srcFrameP->rleDataH == spriteData, 1618);

            srcFrameP->rleTokenStart = (unsigned char *)tokens;

            while (*tokens != (kEndShapeToken << kTokenShift)) {
                SW_ASSERT((*tokens >> kTokenShift) == kLineStartToken, 1627);

                offset += (*tokens & kCountMask) + sizeof(TokenDataType);
                tokens = (TokenDataType *)((char *)tokens + sizeof(TokenDataType) +
                                           (*tokens & kCountMask));

                SW_ASSERT(offset <= dataLength, 1634);
            }

            offset += sizeof(TokenDataType);
            tokens = (TokenDataType *)((char *)tokens + sizeof(TokenDataType));
        }
    }
}

// i386 0x000aad04 ppc 0x000b5aa8
void SWUnlockSprite(SpritePtr srcSpriteP)
{
    register long curFrame;
    Handle spriteData;
    FramePtr srcFrameP;

    SW_ASSERT(srcSpriteP != NULL, 1655);

    for (curFrame = 0; curFrame < srcSpriteP->numFrames; curFrame++)
        SWUnlockFrame(srcSpriteP->frameArray[curFrame]);

    spriteData = (Handle)srcSpriteP->frameArray[0]->rleDataH; /* BUG: read even when frameArray is NULL */
    if (spriteData != NULL) {
        for (curFrame = 0; curFrame < srcSpriteP->numFrames; curFrame++) {
            srcFrameP = srcSpriteP->frameArray[curFrame];

            srcFrameP->rleTokenStart = NULL;
        }

        HUnlock(spriteData);
    }
}

// i386 0x000aadc0 ppc 0x000b5b84
void SWFlipSprite(SpritePtr srcSpriteP, FlipType direction)
{
    long curFrame;
    FramePtr srcFrameP;

    for (curFrame = 0; curFrame < srcSpriteP->numFrames; curFrame++) {
        srcFrameP = srcSpriteP->frameArray[curFrame];

        if (srcFrameP->framePort != NULL) {
            if (direction & kSWFlipHorizontal)
                SWFlipPixelsHorizontally(srcFrameP->framePort, &srcFrameP->frameRect);

            if (direction & kSWFlipVertical)
                SWFlipPixelsVertically(srcFrameP->framePort, &srcFrameP->frameRect);

            if (srcFrameP->maskRgn == NULL

                ) {
                if (srcFrameP->maskPort != NULL) {
                    if (direction & kSWFlipHorizontal)
                        SWFlipPixelsHorizontally(srcFrameP->maskPort, &srcFrameP->frameRect);

                    if (direction & kSWFlipVertical)
                        SWFlipPixelsVertically(srcFrameP->maskPort, &srcFrameP->frameRect);
                }
            } else {
                SWUpdateFrameMasks(srcFrameP);
            }
        }
    }
}

// i386 0x000a9043 ppc 0x000b3eec
OSErr SWAddFrame(SpritePtr srcSpriteP, FramePtr newFrameP)
{
    OSErr err = noErr;

    SW_ASSERT(srcSpriteP != NULL && newFrameP != NULL, 1742);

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

// i386 0x000aaea5 ppc 0x000b5c88
OSErr SWInsertFrame(SpritePtr srcSpriteP, FramePtr newFrameP, long frameIndex)
{
    register long index;
    register FramePtr *frameArray;
    OSErr err = noErr;

    SW_ASSERT(srcSpriteP != NULL && newFrameP != NULL, 1776);

    frameArray = srcSpriteP->frameArray;

    if (frameIndex < srcSpriteP->maxFrames && frameIndex >= 0 &&
        srcSpriteP->numFrames < srcSpriteP->maxFrames) {
        for (index = srcSpriteP->numFrames; index > frameIndex; index--)
            frameArray[index] = frameArray[index - 1];

        frameArray[frameIndex] = newFrameP;

        srcSpriteP->numFrames++;
        newFrameP->useCount++;
    } else {
        err = kMaxFramesErr;
    }

    SWSetStickyIfError(err);
    return err;
}

// i386 0x000aaf72 ppc 0x000b5d6c
void SWRemoveFrame(SpritePtr srcSpriteP, FramePtr oldFrameP)
{
    register long curFrame;
    register FramePtr *frameArray;

    SW_ASSERT(srcSpriteP != NULL && oldFrameP != NULL, 1815);

    curFrame = srcSpriteP->numFrames;
    frameArray = srcSpriteP->frameArray;

    while (curFrame--) {
        if (frameArray[curFrame] == oldFrameP) {
            srcSpriteP->numFrames--;
            oldFrameP->useCount--;

            while (curFrame <= (srcSpriteP->numFrames - 1L)) {
                frameArray[curFrame] = frameArray[curFrame + 1L];
                curFrame++;
            }

            break;
        }
    }
}

// i386 0x000ab015 ppc 0x000b5e34
void SWStdSpriteDrawProc(FramePtr srcFrameP, FramePtr dstFrameP, Rect *srcRect, Rect *dstRect)
{
    SW_ASSERT(srcFrameP->isFrameLocked && dstFrameP->isFrameLocked, 1851);

    if (srcFrameP->maskRgn != NULL) {
        Rect rgnRect;

        GetRegionBounds(srcFrameP->maskRgn, &rgnRect);

        OffsetRgn(srcFrameP->maskRgn,
            (dstRect->left - (srcRect->left - srcFrameP->frameRect.left) - rgnRect.left)
            + srcFrameP->offsetPoint.h,
            (dstRect->top - (srcRect->top - srcFrameP->frameRect.top) - rgnRect.top)
            + srcFrameP->offsetPoint.v);
    }

    CopyBits((BitMapPtr)srcFrameP->framePix, (BitMapPtr)dstFrameP->framePix,
             srcRect, dstRect, srcCopy, srcFrameP->maskRgn);
}

// i386 0x000ab0e9 ppc 0x000b5f24
void SWStdSpriteColorDrawProc(FramePtr srcFrameP, FramePtr dstFrameP, Rect* srcRect, Rect* dstRect)
{
    SW_ASSERT(srcFrameP->isFrameLocked && dstFrameP->isFrameLocked, 1887);

    if (srcFrameP->maskRgn != NULL) {
        Rect rgnRect;

        GetRegionBounds(srcFrameP->maskRgn, &rgnRect);

        OffsetRgn(srcFrameP->maskRgn,
            (dstRect->left - (srcRect->left - srcFrameP->frameRect.left) - rgnRect.left)
            + srcFrameP->offsetPoint.h,
            (dstRect->top - (srcRect->top - srcFrameP->frameRect.top) - rgnRect.top)
            + srcFrameP->offsetPoint.v);
    }

    RGBBackColor(&gSWCurrentSpriteBeingDrawn->colorRGB);
    EraseRgn(srcFrameP->maskRgn);
    BackColor(whiteColor);
}

// i386 0x000ab1c9 ppc 0x000b600c
void SWTempSpriteMoveProc(SpritePtr srcSpriteP)
{
    srcSpriteP->spriteMoveProc = srcSpriteP->realSpriteMoveProc;

    if (srcSpriteP->needsToBeDrawn == false) {
        if (srcSpriteP->realSpriteMoveProc != NULL)
            (*srcSpriteP->realSpriteMoveProc)(srcSpriteP);
    }
}

// i386 0x000ab1f2 ppc 0x000b6034
OSErr SWSetCurrentFrame(SpritePtr srcSpriteP, FramePtr newFrameP)
{
    short frameIndex = 0;
    Boolean foundFrame = false;
    OSErr err = noErr;

    SW_ASSERT(srcSpriteP != NULL && newFrameP != NULL, 1949);

    for (frameIndex = 0; frameIndex < srcSpriteP->numFrames; frameIndex++) {
        if (srcSpriteP->frameArray[frameIndex] == newFrameP) {
            SWSetCurrentFrameIndex(srcSpriteP, frameIndex);
            foundFrame = true;
            break;
        }
    }

    if (foundFrame == false)
        err = kBadParameterErr;

    SWSetStickyIfError(err);
    return err;
}

// i386 0x000a90b6 ppc 0x000b3f88
void SWSetCurrentFrameIndex(SpritePtr srcSpriteP, short frameIndex)
{
    register FramePtr newFrameP;
    short horizOffset, vertOffset;

    SW_ASSERT(srcSpriteP != NULL, 1980);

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

// i386 0x000ab28d ppc 0x000b60fc
void SWSetSpriteCollideProc(SpritePtr srcSpriteP, CollideProcPtr collideProc)
{
    SW_ASSERT(srcSpriteP != NULL, 2034);

    srcSpriteP->spriteCollideProc = collideProc;
}

// i386 0x000ab2d3 ppc 0x000b614c
void SWSetSpriteColor(SpritePtr srcSpriteP, RGBColor *color)
{
    FramePtr frameP;

    frameP = srcSpriteP->curFrameP != NULL ? srcSpriteP->curFrameP : srcSpriteP->frameArray[0];

    srcSpriteP->colorRGB = *color;
    srcSpriteP->colorValue = SWGetValueFromColor(frameP, color);
}

// i386 0x000ab327 ppc 0x000b61ac
OSErr SWSetSpriteDrawProc(SpritePtr srcSpriteP, DrawProcPtr drawProc)
{
    OSErr err = noErr;
    FramePtr headFrameP = NULL;

    SW_ASSERT(srcSpriteP != NULL && drawProc != NULL, 2067);

    if (drawProc == BlitPixieCompiledSpriteDrawProc)
        drawProc = BlitPixieMaskDrawProc;

    if (drawProc == BlitPixieAllBitRectDrawProc ||
        drawProc == BlitPixieAllBitMaskDrawProc ||
        drawProc == BlitPixieAllBitPartialMaskDrawProc) {
        err = k68kOnlyErr;
    }

    headFrameP = srcSpriteP->frameArray[0];
    if (headFrameP != NULL) {
        if (headFrameP->frameDepth < 8) {
            if ((drawProc == BlitPixieRectDrawProc) ||
                (drawProc == BlitPixieMaskDrawProc) ||
                (drawProc == BlitPixiePartialMaskDrawProc) ||
                (drawProc == BlitPixieRLEDrawProc)
                || (drawProc == BlitPixieCompiledSpriteDrawProc)
                ) {
                err = kWrongDepthErr;
            }
        }
    }

    if (headFrameP->framePort == NULL) { /* BUG: read even when headFrameP is NULL */
        if (
            (drawProc == BlitPixieAllBitRectDrawProc) ||
            (drawProc == BlitPixieAllBitMaskDrawProc) ||
            (drawProc == BlitPixieAllBitPartialMaskDrawProc) ||
            (drawProc == BlitPixieRectDrawProc)
            || (drawProc == BlitPixieMaskDrawProc) ||
            (drawProc == BlitPixiePartialMaskDrawProc) ||
            (drawProc == BlitPixieMaskDrawProc) || /* these two again, to no effect */
            (drawProc == BlitPixiePartialMaskDrawProc)
            || (drawProc == BlitPixieCompiledSpriteDrawProc)
            ) {
            err = kWrongMaskErr;
        }
    }

    if (headFrameP->maskPort == NULL) {
        if (
            (drawProc == BlitPixieAllBitMaskDrawProc) ||
            (drawProc == BlitPixieAllBitPartialMaskDrawProc) ||
            (drawProc == BlitPixieMaskDrawProc) ||
            (drawProc == BlitPixiePartialMaskDrawProc)
            || (drawProc == BlitPixieCompiledSpriteDrawProc)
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

// i386 0x000ab520 ppc 0x000b6420
void SWSetSpriteFlippedMode(
    SpritePtr srcSpriteP,
    Boolean flippedHorizontal,
    Boolean flippedVertical)
{
    srcSpriteP->flippedHorizontal = flippedHorizontal;
    srcSpriteP->flippedVertical = flippedVertical;
}

// i386 0x000ab53a ppc 0x000b642c
void SWSetSpriteFrameAdvance(SpritePtr srcSpriteP, short frameAdvance)
{
    SW_ASSERT(srcSpriteP != NULL, 2168);
    srcSpriteP->frameAdvance = frameAdvance;
}

// i386 0x000ab582 ppc 0x000b647c
void SWSetSpriteFrameAdvanceMode(SpritePtr srcSpriteP, AdvanceType advanceMode)
{
    SW_ASSERT(srcSpriteP != NULL, 2181);
    srcSpriteP->frameAdvanceMode = advanceMode;
}

// i386 0x000a91f3 ppc 0x000b4108
void SWSetSpriteFrameRange(SpritePtr srcSpriteP, short firstFrameIndex, short lastFrameIndex)
{
    SW_ASSERT(srcSpriteP != NULL, 2195);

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

// i386 0x000ab5c3 ppc 0x000b64cc
void SWSetSpriteFrameTime(SpritePtr srcSpriteP, long timeInterval)
{
    SW_ASSERT(srcSpriteP != NULL, 2223);
    srcSpriteP->frameTimeInterval = timeInterval;
}

// i386 0x000ab600 ppc 0x000b651c
void SWSetSpriteFrameProc(SpritePtr srcSpriteP, FrameProcPtr frameProc)
{
    SW_ASSERT(srcSpriteP != NULL, 2236);
    srcSpriteP->frameChangeProc = frameProc;
}

// i386 0x000ab640 ppc 0x000b656c
void SWSetSpriteLocation(SpritePtr srcSpriteP, short horizLoc, short vertLoc)
{
    SW_ASSERT(srcSpriteP != NULL, 2250);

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

// i386 0x000ab6c6 ppc 0x000b661c
void SWSetSpriteMoveBounds(SpritePtr srcSpriteP, Rect* moveBoundsRect)
{
    SW_ASSERT(srcSpriteP != NULL, 2276);
    srcSpriteP->moveBoundsRect = *moveBoundsRect;
}

// i386 0x000ab71e ppc 0x000b667c
void SWSetSpriteMoveDelta(SpritePtr srcSpriteP, short horizDelta, short vertDelta)
{
    SW_ASSERT(srcSpriteP != NULL, 2290);

    srcSpriteP->horizMoveDelta = horizDelta;
    srcSpriteP->vertMoveDelta = vertDelta;
}

// i386 0x000ab78d ppc 0x000b66d0
void SWSetSpriteMoveTime(SpritePtr srcSpriteP, long timeInterval)
{
    SW_ASSERT(srcSpriteP != NULL, 2306);
    srcSpriteP->moveTimeInterval = timeInterval;
}

// i386 0x000ab7d0 ppc 0x000b671c
void SWSetSpriteMoveProc(SpritePtr srcSpriteP, MoveProcPtr moveProc)
{
    SW_ASSERT(srcSpriteP != NULL, 2319);

    srcSpriteP->realSpriteMoveProc = moveProc;

    if (srcSpriteP->spriteMoveProc != SWTempSpriteMoveProc)
        srcSpriteP->spriteMoveProc = moveProc;
}

// i386 0x000a9590 ppc 0x000b44b8
void SWSetSpriteVisible(SpritePtr srcSpriteP, unsigned char isVisible)
{
    if (srcSpriteP == NULL)
        return;

    SW_ASSERT(srcSpriteP != NULL, 2339);

    if (srcSpriteP->isVisible != isVisible) {
        if (isVisible && !srcSpriteP->needsToBeDrawn && !srcSpriteP->needsToBeErased)
            srcSpriteP->justBecameVisible = true;

        srcSpriteP->isVisible = isVisible;
        srcSpriteP->needsToBeDrawn = true;
        srcSpriteP->needsToBeErased = !isVisible;
    }
}

// i386 0x000ab81c ppc 0x000b6780
short SWGetSpriteVertLoc(SpritePtr srcSpriteP)
{
    return srcSpriteP->destFrameRect.top + srcSpriteP->curFrameP->hotSpotV;
}

// i386 0x000ab830 ppc 0x000b6798
short SWGetSpriteHorizLoc(SpritePtr srcSpriteP)
{
    return srcSpriteP->destFrameRect.left + srcSpriteP->curFrameP->hotSpotH;
}

// i386 0x000ab844 ppc 0x000b67b0
void SWMoveSprite(SpritePtr srcSpriteP, short horizLoc, short vertLoc)
{
    SW_ASSERT(srcSpriteP != NULL, 2385);

    horizLoc -= srcSpriteP->curFrameP->hotSpotH;
    vertLoc -= srcSpriteP->curFrameP->hotSpotV;

    if ((horizLoc != srcSpriteP->destFrameRect.left) ||
        (vertLoc != srcSpriteP->destFrameRect.top)) {
        srcSpriteP->destFrameRect.bottom = vertLoc + (srcSpriteP->destFrameRect.bottom -
                                                    srcSpriteP->destFrameRect.top);
        srcSpriteP->destFrameRect.right = horizLoc + (srcSpriteP->destFrameRect.right -
                                                    srcSpriteP->destFrameRect.left);
        srcSpriteP->destFrameRect.top = vertLoc;
        srcSpriteP->destFrameRect.left = horizLoc;

        srcSpriteP->needsToBeDrawn = true;
    }
}

// i386 0x000ab8ce ppc 0x000b6868
void SWOffsetSprite(SpritePtr srcSpriteP, short horizOffset, short vertOffset)
{
    SW_ASSERT(srcSpriteP != NULL, 2414);

    if ((horizOffset != 0) || (vertOffset != 0)) {
        srcSpriteP->destFrameRect.right += horizOffset;
        srcSpriteP->destFrameRect.bottom += vertOffset;
        srcSpriteP->destFrameRect.left += horizOffset;
        srcSpriteP->destFrameRect.top += vertOffset;

        srcSpriteP->needsToBeDrawn = true;
    }
}

// i386 0x000ab928 ppc 0x000b68fc
Boolean SWBounceSprite(SpritePtr srcSpriteP)
{
    short horizOffset, vertOffset;

    SW_ASSERT(srcSpriteP != NULL, 2437);

    if (srcSpriteP->destFrameRect.left < srcSpriteP->moveBoundsRect.left) {
        srcSpriteP->horizMoveDelta = -srcSpriteP->horizMoveDelta;
        horizOffset = (srcSpriteP->moveBoundsRect.left - srcSpriteP->destFrameRect.left) * 2;
    } else if (srcSpriteP->destFrameRect.right > srcSpriteP->moveBoundsRect.right) {
        srcSpriteP->horizMoveDelta = -srcSpriteP->horizMoveDelta;
        horizOffset = (srcSpriteP->moveBoundsRect.right - srcSpriteP->destFrameRect.right) * 2;
    } else
        horizOffset = 0;

    if (srcSpriteP->destFrameRect.top < srcSpriteP->moveBoundsRect.top) {
        srcSpriteP->vertMoveDelta = -srcSpriteP->vertMoveDelta;
        vertOffset = (srcSpriteP->moveBoundsRect.top - srcSpriteP->destFrameRect.top) * 2;
    } else if (srcSpriteP->destFrameRect.bottom > srcSpriteP->moveBoundsRect.bottom) {
        srcSpriteP->vertMoveDelta = -srcSpriteP->vertMoveDelta;
        vertOffset = (srcSpriteP->moveBoundsRect.bottom - srcSpriteP->destFrameRect.bottom) * 2;
    } else
        vertOffset = 0;

    if ((horizOffset != 0) || (vertOffset != 0)) {
        SWOffsetSprite(srcSpriteP, horizOffset, vertOffset);
        return true;
    } else {
        return false;
    }
}

// i386 0x000aba0b ppc 0x000b6a20
Boolean SWWrapSprite(SpritePtr srcSpriteP)
{
    short horizOffset, vertOffset;

    SW_ASSERT(srcSpriteP != NULL, 2491);

    if (srcSpriteP->oldFrameRect.left > srcSpriteP->moveBoundsRect.right) {
        horizOffset = - ((srcSpriteP->moveBoundsRect.right -
                        srcSpriteP->moveBoundsRect.left) +
                        (srcSpriteP->destFrameRect.right -
                        srcSpriteP->destFrameRect.left) + srcSpriteP->horizMoveDelta);
    } else if (srcSpriteP->oldFrameRect.right < srcSpriteP->moveBoundsRect.left) {
        horizOffset = (srcSpriteP->moveBoundsRect.right -
                        srcSpriteP->moveBoundsRect.left) +
                        (srcSpriteP->destFrameRect.right -
                        srcSpriteP->destFrameRect.left) - srcSpriteP->horizMoveDelta;
    } else
        horizOffset = 0;

    if (srcSpriteP->oldFrameRect.top > srcSpriteP->moveBoundsRect.bottom) {
        vertOffset = -((srcSpriteP->moveBoundsRect.bottom -
                            srcSpriteP->moveBoundsRect.top) +
                            (srcSpriteP->destFrameRect.bottom -
                            srcSpriteP->destFrameRect.top) + srcSpriteP->vertMoveDelta);
    } else if (srcSpriteP->oldFrameRect.bottom < srcSpriteP->moveBoundsRect.top) {
        vertOffset = (srcSpriteP->moveBoundsRect.bottom -
                            srcSpriteP->moveBoundsRect.top) +
                            (srcSpriteP->destFrameRect.bottom -
                            srcSpriteP->destFrameRect.top) - srcSpriteP->vertMoveDelta;
    } else
        vertOffset = 0;

    if ((horizOffset != 0) || (vertOffset != 0)) {
        SWOffsetSprite(srcSpriteP, horizOffset, vertOffset);

        srcSpriteP->deltaFrameRect = srcSpriteP->destFrameRect;
        srcSpriteP->oldFrameRect = srcSpriteP->destFrameRect;

        return true;
    } else {
        return false;
    }
}

// i386 0x000abb0f ppc 0x000b6b70
Boolean SWRegionCollision(SpritePtr srcSpriteP, SpritePtr dstSpriteP)
{
    Rect rgnRect;

    SW_ASSERT(srcSpriteP != NULL && dstSpriteP != NULL, 2558);
    SW_ASSERT(srcSpriteP->curFrameP->maskRgn != NULL, 2559);
    SW_ASSERT(dstSpriteP->curFrameP->maskRgn != NULL, 2560);

    CopyRgn(dstSpriteP->curFrameP->maskRgn, gSWCollisionSpareRgn);

    GetRegionBounds(srcSpriteP->curFrameP->maskRgn, &rgnRect);

    OffsetRgn(srcSpriteP->curFrameP->maskRgn,
                (srcSpriteP->destFrameRect.left - rgnRect.left) +
                srcSpriteP->curFrameP->offsetPoint.h,
                (srcSpriteP->destFrameRect.top - rgnRect.top) +
                srcSpriteP->curFrameP->offsetPoint.v);

    GetRegionBounds(gSWCollisionSpareRgn, &rgnRect);

    OffsetRgn(gSWCollisionSpareRgn,
                (dstSpriteP->destFrameRect.left - rgnRect.left) +
                dstSpriteP->curFrameP->offsetPoint.h,
                (dstSpriteP->destFrameRect.top - rgnRect.top) +
                dstSpriteP->curFrameP->offsetPoint.v);

    SectRgn(srcSpriteP->curFrameP->maskRgn, gSWCollisionSpareRgn, gSWCollisionSectRgn);

    return (!EmptyRgn(gSWCollisionSectRgn));
}

// i386 0x000abc88 ppc 0x000b6ce4
Boolean SWRadiusCollision(SpritePtr srcSpriteP, SpritePtr dstSpriteP)
{
    Point centerOne, centerTwo;
    register short radiusOne, radiusTwo;
    register short horizDistance, vertDistance;

    SW_ASSERT(srcSpriteP != NULL && dstSpriteP != NULL, 2610);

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

// i386 0x000abd27 ppc 0x000b6da4
Boolean SWPixelCollision(SpritePtr srcSpriteP, SpritePtr dstSpriteP)
{
    Boolean collision;
    Rect sectRect;
    Rect srcSectRect;
    Rect dstSectRect;
    FramePtr srcFrameP,
                    dstFrameP;

    SW_ASSERT(srcSpriteP != NULL, 2645);
    SW_ASSERT(dstSpriteP != NULL, 2646);
    SW_ASSERT(srcSpriteP->curFrameP->maskPort != NULL, 2647);
    SW_ASSERT(dstSpriteP->curFrameP->maskPort != NULL, 2648);
    SW_ASSERT(srcSpriteP->curFrameP->isFrameLocked, 2649);
    SW_ASSERT(dstSpriteP->curFrameP->isFrameLocked, 2650);
    SW_ASSERT(dstSpriteP->curFrameP->frameDepth >= 8, 2651);
    SW_ASSERT(srcSpriteP->curFrameP->frameDepth == dstSpriteP->curFrameP->frameDepth, 2652);

    sectRect.left = SW_MAX(srcSpriteP->destFrameRect.left, dstSpriteP->destFrameRect.left);
    sectRect.top = SW_MAX(srcSpriteP->destFrameRect.top, dstSpriteP->destFrameRect.top);
    sectRect.right = SW_MIN(srcSpriteP->destFrameRect.right, dstSpriteP->destFrameRect.right);
    sectRect.bottom = SW_MIN(srcSpriteP->destFrameRect.bottom, dstSpriteP->destFrameRect.bottom);

    if (sectRect.right > sectRect.left && sectRect.bottom > sectRect.top) {
        srcFrameP = srcSpriteP->curFrameP;
        dstFrameP = dstSpriteP->curFrameP;

        srcSectRect.left = srcFrameP->frameRect.left + (sectRect.left-srcSpriteP->destFrameRect.left);
        srcSectRect.top = srcFrameP->frameRect.top + (sectRect.top-srcSpriteP->destFrameRect.top);
        srcSectRect.right = srcFrameP->frameRect.left + (sectRect.right-srcSpriteP->destFrameRect.left);
        srcSectRect.bottom = srcFrameP->frameRect.top +(sectRect.bottom-srcSpriteP->destFrameRect.top);

        dstSectRect.left = dstFrameP->frameRect.left + (sectRect.left-dstSpriteP->destFrameRect.left);
        dstSectRect.top = dstFrameP->frameRect.top +(sectRect.top-dstSpriteP->destFrameRect.top);
        dstSectRect.right = dstFrameP->frameRect.left + (sectRect.right-dstSpriteP->destFrameRect.left);
        dstSectRect.bottom = dstFrameP->frameRect.top +(sectRect.bottom-dstSpriteP->destFrameRect.top);

        collision = BlitPixieMaskCollisionProc(srcSpriteP, dstSpriteP, &srcSectRect, &dstSectRect);
    } else
        collision = false;

    return collision;
}

// i386 0x000abfbd ppc 0x000b6ff8
Boolean SWRLECollision(SpritePtr srcSpriteP, SpritePtr dstSpriteP)
{
    Boolean collision;
    Rect sectRect;
    Rect srcSectRect;
    Rect dstSectRect;
    FramePtr srcFrameP, dstFrameP;

    SW_ASSERT(srcSpriteP != NULL && dstSpriteP != NULL, 2701);
    SW_ASSERT(srcSpriteP->curFrameP->rleDataH != NULL, 2702);
    SW_ASSERT(dstSpriteP->curFrameP->rleDataH != NULL, 2703);
    SW_ASSERT(srcSpriteP->curFrameP->isFrameLocked, 2704);
    SW_ASSERT(dstSpriteP->curFrameP->isFrameLocked, 2705);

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

// i386 0x000ac1ab ppc 0x000b7198
Boolean SWRLECollisionWithPoint(SpritePtr srcSpriteP, Point *testPoint)
{
    Boolean collision;

    SW_ASSERT(srcSpriteP != NULL, 2750);
    SW_ASSERT(srcSpriteP->curFrameP->rleDataH != NULL, 2751);
    SW_ASSERT(srcSpriteP->curFrameP->isFrameLocked, 2752);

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

// i386 0x000ac282 ppc 0x000b7288
Boolean SWIsSpriteInRect(SpritePtr srcSpriteP, Rect *testRect)
{
    SW_ASSERT(srcSpriteP != NULL, 2776);

    return ((SW_COLLISION_RECT_TOP(srcSpriteP) < testRect->bottom) &&
            (SW_COLLISION_RECT_BOTTOM(srcSpriteP) > testRect->top) &&
            (SW_COLLISION_RECT_LEFT(srcSpriteP) < testRect->right) &&
            (SW_COLLISION_RECT_RIGHT(srcSpriteP) > testRect->left));
}

// i386 0x000ac312 ppc 0x000b7348
Boolean SWIsSpriteFullyInRect(SpritePtr srcSpriteP, Rect* testRect)
{
    SW_ASSERT(srcSpriteP != NULL, 2793);

    return ((SW_COLLISION_RECT_TOP(srcSpriteP) >= testRect->top) &&
            (SW_COLLISION_RECT_BOTTOM(srcSpriteP) <= testRect->bottom) &&
            (SW_COLLISION_RECT_LEFT(srcSpriteP) >= testRect->left) &&
            (SW_COLLISION_RECT_RIGHT(srcSpriteP) <= testRect->right));
}

// i386 0x000ac3a2 ppc 0x000b7408
Boolean SWIsPointInSprite(SpritePtr srcSpriteP, Point testPoint)
{
    SW_ASSERT(srcSpriteP != NULL, 2810);

    return (testPoint.h >= SW_COLLISION_RECT_LEFT(srcSpriteP)) &&
            (testPoint.h < SW_COLLISION_RECT_RIGHT(srcSpriteP)) &&
            (testPoint.v >= SW_COLLISION_RECT_TOP(srcSpriteP)) &&
            (testPoint.v < SW_COLLISION_RECT_BOTTOM(srcSpriteP));
}

/* gives a sprite the frames of another one */
// i386 0x000ac436 ppc 0x000b74b8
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

            DisposePtr((Ptr)dstSpriteP->frameArray);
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
