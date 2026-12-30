// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* SpriteWorld's Sprite.c: sprites, made, moved and told how to look */
#if !TARGET_OS_MAC && NOVA_VER <= 10006
#define SW_LINEWIN(n) \
    ((n) < 500 ? (n) - 65 : (n) < 1000 ? (n) - 342 : (n) < 1500 ? (n) - 697 : \
    (n) < 1700 ? (n) - 785 : (n) < 1800 ? (n) - 850 : (n) < 2000 ? (n) - 929 : \
    (n) < 2100 ? (n) - 998 : (n) < 2200 ? (n) - 1016 : (n) < 2300 ? (n) - 1098 : \
    (n) < 2350 ? (n) - 1125 : (n) < 2500 ? (n) - 1187 : (n) < 2700 ? (n) - 1431 : \
    (n) - 1488)
#endif
#include "macport.h"
#include "burger.h"
#include "spriteworld.h"
#include "render.h"

#ifndef SW_FILE
#define SW_FILE "Sprite.c"
#endif

// FUNCTION: EVNOVA 0x00474970
// MAC: _SWCreateSpriteFromCicnResource i386 0x000aa808 ppc 0x000b55b0
SW_FUNC OSErr SWCreateSpriteFromCicnResource(SpriteWorldPtr destSpriteWorldP, SpritePtr *newSpriteP,
                                     void *spriteStorageP, short cIconID, short maxFrames,
                                     MaskType maskType)
{
    OSErr err;
    SpritePtr tempSpriteP;
    FramePtr newFrameP;
    short frame;

    SW_ASSERT(destSpriteWorldP != NULL, SW_LINES(366, 350));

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

#if TARGET_OS_MAC
static void CalcMaxWidthHeight(RectArrayPtr newRectArrayP, short *maxWidthP, short *maxHeightP);

// MAC: _SWCreateSpriteFromPictResource i386 0x000aa6b9 ppc 0x000b5460
SW_FUNC OSErr SWCreateSpriteFromPictResource(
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

// MAC: _SWCreateSpriteFromSinglePict i386 0x000aa07b ppc 0x000b4ec8
SW_FUNC OSErr SWCreateSpriteFromSinglePict(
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
#endif


// FUNCTION: EVNOVA 0x00474ab0
// MAC: _SWCreateSpriteFromSinglePictXY i386 0x000a9bee ppc 0x000b4adc
SW_FUNC OSErr SWCreateSpriteFromSinglePictXY(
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

    SW_ASSERT(destSpriteWorldP != NULL, SW_LINES(719, 699));

    tempPictGWorldP = NULL;
    tempMaskGWorldP = NULL;
    *newSpriteP = NULL;
    needToInvertMask = true;

    tempPic = GetPicture(pictResID);
    if (tempPic == NULL) {
#if TARGET_OS_MAC
        err = MemError();
        if (err == noErr)
#endif
            err = resNotFound;
    } else {
        QDReleaseResource(tempPic);
    }

    if (err == noErr) {
#if TARGET_OS_MAC
        err = SWCreateGWorldFromPictResource(destSpriteWorldP, &tempPictGWorldP, pictResID);

        if (err == noErr && maskType != kNoMask)
            err = SWCreateGWorldFromPictResource(destSpriteWorldP, &tempMaskGWorldP, maskResID);
#else
        err = SWCreateGWorldFromPictResource(destSpriteWorldP, &tempPictGWorldP, pictResID,
                                             NOVA_VER <= 10006);

        if (err == noErr && maskType != kNoMask)
            err = SWCreateGWorldFromPictResource(destSpriteWorldP, &tempMaskGWorldP, maskResID, false);
#endif

        SWInvertGWorld(tempMaskGWorldP);

        if (err == noErr) {
            if (pictResID == maskResID && tempMaskGWorldP != NULL) {
                err = SWCreatePixelMaskFromGWorld(tempPictGWorldP, tempMaskGWorldP, NULL);
                needToInvertMask = false;
#if TARGET_OS_MAC

                if (destSpriteWorldP->pixelDepth <= 8 && (maskType & kRegionMask) != 0) {
                    SWInvertGWorld(tempMaskGWorldP);
                    needToInvertMask = true;
                }
#endif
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

// FUNCTION: EVNOVA 0x00474e90
// MAC: _SWCreateSpriteFromRLEResource i386 0x000a9990 ppc 0x000b48b8
SW_FUNC OSErr SWCreateSpriteFromRLEResource(SpritePtr *newSpriteP, void *spriteStorageP,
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
#if TARGET_OS_MAC
    char state;
#endif
    unsigned char createGWorld;

    device = GetGDevice();

#if TARGET_OS_MAC || NOVA_VER > 10006
    if (GetGDeviceDepth(device) == 8)
        spriteData = (RLEPixelDataHdl)GetResource(kRLE8ResType, rleResID);
    else
#endif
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
#if TARGET_OS_MAC
                                    | kRegionMask
#endif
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

#if TARGET_OS_MAC
        if (err == noErr) {
            state = HGetState((Handle)spriteData);
            if (state & kHandleIsResourceMask) {
                DetachResource((Handle)spriteData);
                err = ResError();
            }
        }
#else
        if (err == noErr)
            DetachResource((Handle)spriteData);
#endif
    } else {
#if TARGET_OS_MAC
        err = ResError();
        if (err == noErr)
#endif
            err = resNotFound;
    }

    SWSetStickyIfError(err);
    return err;
}

#if TARGET_OS_MAC
// MAC: _SWUpdateSpriteFromPictResource i386 0x000aaadf ppc 0x000b589c
SW_FUNC OSErr SWUpdateSpriteFromPictResource(SpritePtr theSpriteP, short pictResID)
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

// MAC: _SWSaveRLESprite i386 0x000a92c6 ppc 0x000b41e4
SW_FUNC OSErr SWSaveRLESprite(SpritePtr srcSpriteP, short rleResID)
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
#endif

// FUNCTION: EVNOVA 0x00475050
// MAC: _SWCloneSprite i386 0x000a9419 ppc 0x000b430c
SW_FUNC OSErr SWCloneSprite(SpritePtr cloneSpriteP, SpritePtr *newSpriteP, void *spriteStorageP)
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
#if TARGET_OS_MAC
        err = MemError();
#else
        err = memFullErr;
#endif

    if (err == noErr) {
        SW_ASSERT(GetAPointerSize(tempSpriteP) >= sizeof(SpriteRec), SW_LINES(1400, 1361));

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
                SW_ASSERT(tempSpriteP->frameArray[index] != NULL, SW_LINES(1430, 1391));
                tempSpriteP->frameArray[index]->useCount++;
            }
        } else {
#if TARGET_OS_MAC
            err = MemError();
#else
            err = memFullErr;
#endif
            DeallocAPointer(tempSpriteP);
        }
    }

    if (err == noErr)
        *newSpriteP = tempSpriteP;

    SWSetStickyIfError(err);
    return err;
}

#if TARGET_OS_MAC
// MAC: _SWCloneSpriteFromTile i386 0x000a979a ppc 0x000b46f4
SW_FUNC OSErr SWCloneSpriteFromTile(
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

// MAC: _SWRemoveSpriteFromAnimation i386 0x000a95dc ppc 0x000b450c
SW_FUNC void SWRemoveSpriteFromAnimation(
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
#endif

// FUNCTION: EVNOVA 0x00475470
// MAC: _SWDisposeSprite i386 0x000a974e ppc 0x000b468c
SW_FUNC void SWDisposeSprite(SpritePtr *deadSpritePP)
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
// MAC: _SWCloseSprite i386 0x000a9666 ppc 0x000b459c
SW_FUNC void SWCloseSprite(SpritePtr deadSpriteP)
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
// MAC: _SWLockSprite i386 0x000aa965 ppc 0x000b5710
SW_FUNC void SWLockSprite(SpritePtr srcSpriteP)
{
    register int32_t curFrame;
    FramePtr srcFrameP;
    RLEPixelDataHdl spriteData;
    int32_t dataLength;
    TokenDataType *tokens;
    int32_t offset;

    SW_ASSERT(srcSpriteP != NULL, SW_LINES(1623, 1585));

    for (curFrame = 0; curFrame < srcSpriteP->numFrames; curFrame++)
        SWLockFrame(srcSpriteP->frameArray[curFrame]);

    spriteData = srcSpriteP->rleDataH;
    if (spriteData != NULL) {
        LockAHandle((Handle)spriteData);

        dataLength = GetAHandleSize((Handle)spriteData) - kRLEResourceHeaderSize;
        SW_ASSERT(dataLength > 0, SW_LINES(1642, 1604));

        offset = 0;
        tokens = (TokenDataType *)(*spriteData + 1);
#if TARGET_API_MAC_CARBON
        (char *)tokens -= (int32_t)tokens & 3;
#endif

        for (curFrame = 0; curFrame < srcSpriteP->numFrames; curFrame++) {
            srcFrameP = srcSpriteP->frameArray[curFrame];
            SW_ASSERT(srcFrameP->rleDataH == spriteData, SW_LINES(1656, 1618));

            srcFrameP->rleTokenStart = (unsigned char *)tokens;

            while (*tokens != (kEndShapeToken << kTokenShift)) {
                SW_ASSERT((*tokens >> kTokenShift) == kLineStartToken, SW_LINES(1665, 1627));

                offset += (*tokens & kCountMask) + sizeof(TokenDataType);
                tokens = (TokenDataType *)((char *)tokens + sizeof(TokenDataType) +
                                           (*tokens & kCountMask));

                SW_ASSERT(offset <= dataLength, SW_LINES(1672, 1634));
            }

            offset += sizeof(TokenDataType);
            tokens = (TokenDataType *)((char *)tokens + sizeof(TokenDataType));
        }
    }
}

// FUNCTION: EVNOVA 0x004756c0
// MAC: _SWUnlockSprite i386 0x000aad04 ppc 0x000b5aa8
SW_FUNC void SWUnlockSprite(SpritePtr srcSpriteP)
{
    register int32_t curFrame;
    Handle spriteData;
    FramePtr srcFrameP;

    SW_ASSERT(srcSpriteP != NULL, SW_LINES(1693, 1655));

#if !TARGET_OS_MAC && NOVA_VER > 10006
    if (srcSpriteP->frameArray != NULL)
#endif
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

#if TARGET_OS_MAC
// MAC: _SWFlipSprite i386 0x000aadc0 ppc 0x000b5b84
SW_FUNC void SWFlipSprite(SpritePtr srcSpriteP, FlipType direction)
{
    int32_t curFrame;
    FramePtr srcFrameP;

    for (curFrame = 0; curFrame < srcSpriteP->numFrames; curFrame++) {
        srcFrameP = srcSpriteP->frameArray[curFrame];

        if (srcFrameP->framePort != NULL) {
            if (direction & kSWFlipHorizontal)
                SWFlipPixelsHorizontally(srcFrameP->framePort, &srcFrameP->frameRect);

            if (direction & kSWFlipVertical)
                SWFlipPixelsVertically(srcFrameP->framePort, &srcFrameP->frameRect);

            if (srcFrameP->maskRgn == NULL

#if SW_68K
                && srcFrameP->pixCodeH == NULL
#endif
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
#endif

// FUNCTION: EVNOVA 0x00475740
// MAC: _SWAddFrame i386 0x000a9043 ppc 0x000b3eec
SW_FUNC OSErr SWAddFrame(SpritePtr srcSpriteP, FramePtr newFrameP)
{
    OSErr err = noErr;

    SW_ASSERT(srcSpriteP != NULL && newFrameP != NULL, SW_LINES(1783, 1742));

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

#if TARGET_OS_MAC
// MAC: _SWInsertFrame i386 0x000aaea5 ppc 0x000b5c88
SW_FUNC OSErr SWInsertFrame(SpritePtr srcSpriteP, FramePtr newFrameP, int32_t frameIndex)
{
    register int32_t index;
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

// MAC: _SWRemoveFrame i386 0x000aaf72 ppc 0x000b5d6c
SW_FUNC void SWRemoveFrame(SpritePtr srcSpriteP, FramePtr oldFrameP)
{
    register int32_t curFrame;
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
#endif

// FUNCTION: EVNOVA 0x004757a0
// MAC: _SWStdSpriteDrawProc i386 0x000ab015 ppc 0x000b5e34
SW_FUNC void SWStdSpriteDrawProc(FramePtr srcFrameP, FramePtr dstFrameP, Rect *srcRect, Rect *dstRect)
{
    SW_ASSERT(srcFrameP->isFrameLocked && dstFrameP->isFrameLocked, SW_LINES(1892, 1851));

#if TARGET_OS_MAC
    if (srcFrameP->maskRgn != NULL) {
        Rect rgnRect;

#if !TARGET_API_MAC_CARBON
        rgnRect = (**srcFrameP->maskRgn).rgnBBox;
#else
        GetRegionBounds(srcFrameP->maskRgn, &rgnRect);
#endif

        OffsetRgn(srcFrameP->maskRgn,
            (dstRect->left - (srcRect->left - srcFrameP->frameRect.left) - rgnRect.left)
            + srcFrameP->offsetPoint.h,
            (dstRect->top - (srcRect->top - srcFrameP->frameRect.top) - rgnRect.top)
            + srcFrameP->offsetPoint.v);
    }

    CopyBits((BitMapPtr)srcFrameP->framePix, (BitMapPtr)dstFrameP->framePix,
#else
    CopyBits(GetPortBitMapForCopyBits(srcFrameP->framePort),
             GetPortBitMapForCopyBits(dstFrameP->framePort),
#endif
#if TARGET_OS_MAC || NOVA_VER > 10006
             srcRect, dstRect, srcCopy, srcFrameP->maskRgn);
#else
             srcRect, dstRect, srcCopy, NULL);
#endif
}

#if TARGET_OS_MAC
// MAC: _SWStdSpriteColorDrawProc i386 0x000ab0e9 ppc 0x000b5f24
SW_FUNC void SWStdSpriteColorDrawProc(FramePtr srcFrameP, FramePtr dstFrameP, Rect* srcRect, Rect* dstRect)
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
#endif

// FUNCTION: EVNOVA 0x00475800
// MAC: _SWTempSpriteMoveProc i386 0x000ab1c9 ppc 0x000b600c
SW_FUNC void SWTempSpriteMoveProc(SpritePtr srcSpriteP)
{
    srcSpriteP->spriteMoveProc = srcSpriteP->realSpriteMoveProc;

    if (srcSpriteP->needsToBeDrawn == false) {
        if (srcSpriteP->realSpriteMoveProc != NULL)
            (*srcSpriteP->realSpriteMoveProc)(srcSpriteP);
    }
}

#if TARGET_OS_MAC
// MAC: _SWSetCurrentFrame i386 0x000ab1f2 ppc 0x000b6034
SW_FUNC OSErr SWSetCurrentFrame(SpritePtr srcSpriteP, FramePtr newFrameP)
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
#endif

// FUNCTION: EVNOVA 0x00475830
// MAC: _SWSetCurrentFrameIndex i386 0x000a90b6 ppc 0x000b3f88
SW_FUNC void SWSetCurrentFrameIndex(SpritePtr srcSpriteP, short frameIndex)
{
    register FramePtr newFrameP;
    short horizOffset, vertOffset;

    SW_ASSERT(srcSpriteP != NULL, SW_LINES(2025, 1980));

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
// MAC: _SWSetSpriteCollideProc i386 0x000ab28d ppc 0x000b60fc
SW_FUNC void SWSetSpriteCollideProc(SpritePtr srcSpriteP, CollideProcPtr collideProc)
{
    SW_ASSERT(srcSpriteP != NULL, SW_LINES(2079, 2034));

    srcSpriteP->spriteCollideProc = collideProc;
}

#if TARGET_OS_MAC
// MAC: _SWSetSpriteColor i386 0x000ab2d3 ppc 0x000b614c
SW_FUNC void SWSetSpriteColor(SpritePtr srcSpriteP, RGBColor *color)
{
    FramePtr frameP;

    frameP = srcSpriteP->curFrameP != NULL ? srcSpriteP->curFrameP : srcSpriteP->frameArray[0];

    srcSpriteP->colorRGB = *color;
    srcSpriteP->colorValue = SWGetValueFromColor(frameP, color);
}
#endif

// FUNCTION: EVNOVA 0x00475970
// MAC: _SWSetSpriteDrawProc i386 0x000ab327 ppc 0x000b61ac
SW_FUNC OSErr SWSetSpriteDrawProc(SpritePtr srcSpriteP, DrawProcPtr drawProc)
{
    OSErr err = noErr;
    FramePtr headFrameP = NULL;

    SW_ASSERT(srcSpriteP != NULL && drawProc != NULL, SW_LINES(2112, 2067));

#if TARGET_OS_MAC && !SW_68K
    if (drawProc == BlitPixieCompiledSpriteDrawProc)
        drawProc = BlitPixieMaskDrawProc;

    if (drawProc == BlitPixieAllBitRectDrawProc ||
        drawProc == BlitPixieAllBitMaskDrawProc ||
        drawProc == BlitPixieAllBitPartialMaskDrawProc) {
        err = k68kOnlyErr;
    }

#endif
    headFrameP = srcSpriteP->frameArray[0];
    if (headFrameP != NULL) {
        if (headFrameP->frameDepth < 8) {
            if ((drawProc == BlitPixieRectDrawProc) ||
#if TARGET_OS_MAC || NOVA_VER > 10006
                (drawProc == BlitPixieMaskDrawProc) ||
                (drawProc == BlitPixiePartialMaskDrawProc) ||
#endif
                (drawProc == BlitPixieRLEDrawProc)
#if TARGET_OS_MAC
                || (drawProc == BlitPixieCompiledSpriteDrawProc)
#endif
                ) {
                err = kWrongDepthErr;
            }
        }
    }

    if (headFrameP->framePort == NULL) { /* BUG: read even when headFrameP is NULL */
        if (
#if TARGET_OS_MAC
            (drawProc == BlitPixieAllBitRectDrawProc) ||
            (drawProc == BlitPixieAllBitMaskDrawProc) ||
            (drawProc == BlitPixieAllBitPartialMaskDrawProc) ||
#endif
            (drawProc == BlitPixieRectDrawProc)
#if TARGET_OS_MAC || NOVA_VER > 10006
            || (drawProc == BlitPixieMaskDrawProc) ||
            (drawProc == BlitPixiePartialMaskDrawProc) ||
            (drawProc == BlitPixieMaskDrawProc) || /* these two again, to no effect */
            (drawProc == BlitPixiePartialMaskDrawProc)
#endif
#if TARGET_OS_MAC
            || (drawProc == BlitPixieCompiledSpriteDrawProc)
#endif
            ) {
            err = kWrongMaskErr;
        }
    }

#if TARGET_OS_MAC || NOVA_VER > 10006
    if (headFrameP->maskPort == NULL) {
        if (
#if TARGET_OS_MAC
            (drawProc == BlitPixieAllBitMaskDrawProc) ||
            (drawProc == BlitPixieAllBitPartialMaskDrawProc) ||
#endif
            (drawProc == BlitPixieMaskDrawProc) ||
            (drawProc == BlitPixiePartialMaskDrawProc)
#if TARGET_OS_MAC
            || (drawProc == BlitPixieCompiledSpriteDrawProc)
#endif
            ) {
            err = kWrongMaskErr;
        }
    }
#endif

    if (drawProc == BlitPixieRLEDrawProc && headFrameP->rleDataH == NULL) {
        err = kSpriteNotCompiledErr;
    }
#if SW_68K
    else if (drawProc == BlitPixieCompiledSpriteDrawProc && headFrameP->pixCodeH == NULL) {
        err = kSpriteNotCompiledErr;
    }
#endif

    if (err == noErr)
        srcSpriteP->frameDrawProc = drawProc;

    SWSetStickyIfError(err);
    return err;
}

#if TARGET_OS_MAC
// MAC: _SWSetSpriteFlippedMode i386 0x000ab520 ppc 0x000b6420
SW_FUNC void SWSetSpriteFlippedMode(
    SpritePtr srcSpriteP,
    Boolean flippedHorizontal,
    Boolean flippedVertical)
{
    srcSpriteP->flippedHorizontal = flippedHorizontal;
    srcSpriteP->flippedVertical = flippedVertical;
}

// MAC: _SWSetSpriteFrameAdvance i386 0x000ab53a ppc 0x000b642c
SW_FUNC void SWSetSpriteFrameAdvance(SpritePtr srcSpriteP, short frameAdvance)
{
    SW_ASSERT(srcSpriteP != NULL, 2168);
    srcSpriteP->frameAdvance = frameAdvance;
}

// MAC: _SWSetSpriteFrameAdvanceMode i386 0x000ab582 ppc 0x000b647c
SW_FUNC void SWSetSpriteFrameAdvanceMode(SpritePtr srcSpriteP, AdvanceType advanceMode)
{
    SW_ASSERT(srcSpriteP != NULL, 2181);
    srcSpriteP->frameAdvanceMode = advanceMode;
}
#endif

// FUNCTION: EVNOVA 0x00475a60
// MAC: _SWSetSpriteFrameRange i386 0x000a91f3 ppc 0x000b4108
SW_FUNC void SWSetSpriteFrameRange(SpritePtr srcSpriteP, short firstFrameIndex, short lastFrameIndex)
{
    SW_ASSERT(srcSpriteP != NULL, SW_LINES(2253, 2195));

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

#if TARGET_OS_MAC
// MAC: _SWSetSpriteFrameTime i386 0x000ab5c3 ppc 0x000b64cc
SW_FUNC void SWSetSpriteFrameTime(SpritePtr srcSpriteP, int32_t timeInterval)
{
    SW_ASSERT(srcSpriteP != NULL, 2223);
    srcSpriteP->frameTimeInterval = timeInterval;
}

// MAC: _SWSetSpriteFrameProc i386 0x000ab600 ppc 0x000b651c
SW_FUNC void SWSetSpriteFrameProc(SpritePtr srcSpriteP, FrameProcPtr frameProc)
{
    SW_ASSERT(srcSpriteP != NULL, 2236);
    srcSpriteP->frameChangeProc = frameProc;
}
#endif

// FUNCTION: EVNOVA 0x00475af0
// MAC: _SWSetSpriteLocation i386 0x000ab640 ppc 0x000b656c
SW_FUNC void SWSetSpriteLocation(SpritePtr srcSpriteP, short horizLoc, short vertLoc)
{
    SW_ASSERT(srcSpriteP != NULL, SW_LINES(2308, 2250));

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

#if TARGET_OS_MAC
// MAC: _SWSetSpriteMoveBounds i386 0x000ab6c6 ppc 0x000b661c
SW_FUNC void SWSetSpriteMoveBounds(SpritePtr srcSpriteP, Rect* moveBoundsRect)
{
    SW_ASSERT(srcSpriteP != NULL, 2276);
    srcSpriteP->moveBoundsRect = *moveBoundsRect;
}

// MAC: _SWSetSpriteMoveDelta i386 0x000ab71e ppc 0x000b667c
SW_FUNC void SWSetSpriteMoveDelta(SpritePtr srcSpriteP, short horizDelta, short vertDelta)
{
    SW_ASSERT(srcSpriteP != NULL, 2290);

    srcSpriteP->horizMoveDelta = horizDelta;
    srcSpriteP->vertMoveDelta = vertDelta;
}

// MAC: _SWSetSpriteMoveTime i386 0x000ab78d ppc 0x000b66d0
SW_FUNC void SWSetSpriteMoveTime(SpritePtr srcSpriteP, int32_t timeInterval)
{
    SW_ASSERT(srcSpriteP != NULL, 2306);
    srcSpriteP->moveTimeInterval = timeInterval;
}

// MAC: _SWSetSpriteMoveProc i386 0x000ab7d0 ppc 0x000b671c
SW_FUNC void SWSetSpriteMoveProc(SpritePtr srcSpriteP, MoveProcPtr moveProc)
{
    SW_ASSERT(srcSpriteP != NULL, 2319);

    srcSpriteP->realSpriteMoveProc = moveProc;

    if (srcSpriteP->spriteMoveProc != SWTempSpriteMoveProc)
        srcSpriteP->spriteMoveProc = moveProc;
}
#endif

// FUNCTION: EVNOVA 0x00475b80
// MAC: _SWSetSpriteVisible i386 0x000a9590 ppc 0x000b44b8
SW_FUNC void SWSetSpriteVisible(SpritePtr srcSpriteP, unsigned char isVisible)
{
    if (srcSpriteP == NULL)
        return;

    SW_ASSERT(srcSpriteP != NULL, SW_LINES(2398, 2339));

    if (srcSpriteP->isVisible != isVisible) {
        if (isVisible && !srcSpriteP->needsToBeDrawn && !srcSpriteP->needsToBeErased)
            srcSpriteP->justBecameVisible = true;

        srcSpriteP->isVisible = isVisible;
        srcSpriteP->needsToBeDrawn = true;
        srcSpriteP->needsToBeErased = !isVisible;
    }
}

#if TARGET_OS_MAC
// MAC: _SWGetSpriteVertLoc i386 0x000ab81c ppc 0x000b6780
short SWGetSpriteVertLoc(SpritePtr srcSpriteP)
{
    return srcSpriteP->destFrameRect.top + srcSpriteP->curFrameP->hotSpotV;
}

// MAC: _SWGetSpriteHorizLoc i386 0x000ab830 ppc 0x000b6798
short SWGetSpriteHorizLoc(SpritePtr srcSpriteP)
{
    return srcSpriteP->destFrameRect.left + srcSpriteP->curFrameP->hotSpotH;
}

// MAC: _SWMoveSprite i386 0x000ab844 ppc 0x000b67b0
SW_FUNC void SWMoveSprite(SpritePtr srcSpriteP, short horizLoc, short vertLoc)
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

// MAC: _SWOffsetSprite i386 0x000ab8ce ppc 0x000b6868
SW_FUNC void SWOffsetSprite(SpritePtr srcSpriteP, short horizOffset, short vertOffset)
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

// MAC: _SWBounceSprite i386 0x000ab928 ppc 0x000b68fc
SW_FUNC Boolean SWBounceSprite(SpritePtr srcSpriteP)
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

// MAC: _SWWrapSprite i386 0x000aba0b ppc 0x000b6a20
SW_FUNC Boolean SWWrapSprite(SpritePtr srcSpriteP)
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

// MAC: _SWRegionCollision i386 0x000abb0f ppc 0x000b6b70
SW_FUNC Boolean SWRegionCollision(SpritePtr srcSpriteP, SpritePtr dstSpriteP)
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
#endif

// FUNCTION: EVNOVA 0x00475be0
// MAC: _SWRadiusCollision i386 0x000abc88 ppc 0x000b6ce4
SW_FUNC Boolean SWRadiusCollision(SpritePtr srcSpriteP, SpritePtr dstSpriteP)
{
    Point centerOne, centerTwo;
    register short radiusOne, radiusTwo;
    register short horizDistance, vertDistance;

    SW_ASSERT(srcSpriteP != NULL && dstSpriteP != NULL, SW_LINES(2670, 2610));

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

#if TARGET_OS_MAC
// MAC: _SWPixelCollision i386 0x000abd27 ppc 0x000b6da4
SW_FUNC Boolean SWPixelCollision(SpritePtr srcSpriteP, SpritePtr dstSpriteP)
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
#endif

// FUNCTION: EVNOVA 0x00475c80
// MAC: _SWRLECollision i386 0x000abfbd ppc 0x000b6ff8
SW_FUNC Boolean SWRLECollision(SpritePtr srcSpriteP, SpritePtr dstSpriteP)
{
    Boolean collision;
    Rect sectRect;
    RLERect srcSectRect;
    RLERect dstSectRect;
    FramePtr srcFrameP, dstFrameP;

    SW_ASSERT(srcSpriteP != NULL && dstSpriteP != NULL, SW_LINES(2761, 2701));
    SW_ASSERT(srcSpriteP->curFrameP->rleDataH != NULL, SW_LINES(2762, 2702));
    SW_ASSERT(dstSpriteP->curFrameP->rleDataH != NULL, SW_LINES(2763, 2703));
    SW_ASSERT(srcSpriteP->curFrameP->isFrameLocked, SW_LINES(2764, 2704));
    SW_ASSERT(dstSpriteP->curFrameP->isFrameLocked, SW_LINES(2765, 2705));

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
// MAC: _SWRLECollisionWithPoint i386 0x000ac1ab ppc 0x000b7198
SW_FUNC Boolean SWRLECollisionWithPoint(SpritePtr srcSpriteP, RLEPoint *testPoint)
{
    Boolean collision;

    SW_ASSERT(srcSpriteP != NULL, SW_LINES(2810, 2750));
    SW_ASSERT(srcSpriteP->curFrameP->rleDataH != NULL, SW_LINES(2811, 2751));
    SW_ASSERT(srcSpriteP->curFrameP->isFrameLocked, SW_LINES(2812, 2752));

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
// MAC: _SWIsSpriteInRect i386 0x000ac282 ppc 0x000b7288
SW_FUNC Boolean SWIsSpriteInRect(SpritePtr srcSpriteP, Rect *testRect)
{
    SW_ASSERT(srcSpriteP != NULL, SW_LINES(2836, 2776));

    return ((SW_COLLISION_RECT_TOP(srcSpriteP) < testRect->bottom) &&
            (SW_COLLISION_RECT_BOTTOM(srcSpriteP) > testRect->top) &&
            (SW_COLLISION_RECT_LEFT(srcSpriteP) < testRect->right) &&
            (SW_COLLISION_RECT_RIGHT(srcSpriteP) > testRect->left));
}

#if TARGET_OS_MAC
// MAC: _SWIsSpriteFullyInRect i386 0x000ac312 ppc 0x000b7348
SW_FUNC Boolean SWIsSpriteFullyInRect(SpritePtr srcSpriteP, Rect* testRect)
{
    SW_ASSERT(srcSpriteP != NULL, 2793);

    return ((SW_COLLISION_RECT_TOP(srcSpriteP) >= testRect->top) &&
            (SW_COLLISION_RECT_BOTTOM(srcSpriteP) <= testRect->bottom) &&
            (SW_COLLISION_RECT_LEFT(srcSpriteP) >= testRect->left) &&
            (SW_COLLISION_RECT_RIGHT(srcSpriteP) <= testRect->right));
}

// MAC: _SWIsPointInSprite i386 0x000ac3a2 ppc 0x000b7408
SW_FUNC Boolean SWIsPointInSprite(SpritePtr srcSpriteP, Point testPoint)
{
    SW_ASSERT(srcSpriteP != NULL, 2810);

    return (testPoint.h >= SW_COLLISION_RECT_LEFT(srcSpriteP)) &&
            (testPoint.h < SW_COLLISION_RECT_RIGHT(srcSpriteP)) &&
            (testPoint.v >= SW_COLLISION_RECT_TOP(srcSpriteP)) &&
            (testPoint.v < SW_COLLISION_RECT_BOTTOM(srcSpriteP));
}
#endif
