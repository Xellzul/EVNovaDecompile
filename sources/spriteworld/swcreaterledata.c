/* the RLE form of a sprite's frames */
#include <stddef.h>
#include "macport.h"
#include "spriteworld.h"
#include "burger.h"

#define SW_FILE "SpriteCompiler.c"

// FUNCTION: EVNOVA 0x004760c0
OSErr SWCreateRLEData(SpritePtr srcSpriteP, short requestedDepth)
{
    OSErr err = noErr;
    short frame;
    FramePtr srcFrameP;
    RLEPixelDataHdl spriteData, oldData;
    void **frameData;
    unsigned short depth;
    short maxWidth, maxHeight;
    Rect *rectP;
    Boolean lockedState;
    uint32_t srcBaseOffset;
    uint32_t spriteDataSize;
    uint32_t frameDataSize;

    if (requestedDepth > 0) {
        depth = requestedDepth;
    } else {
        depth = srcSpriteP->frameArray[0]->frameDepth;
        if (depth != 8 && depth != 16 && depth != 32)
            err = kWrongDepthErr;
    }

    oldData = srcSpriteP->frameArray[0]->rleDataH;

    maxWidth = 0;
    maxHeight = 0;

    for (frame = 0; (err == noErr) && (frame < srcSpriteP->numFrames); frame++) {
        srcFrameP = srcSpriteP->frameArray[frame];

        rectP = &srcFrameP->frameRect;

        if (rectP->right - rectP->left > maxWidth) {
            maxWidth = rectP->right - rectP->left;
        }
        if (rectP->bottom - rectP->top > maxHeight) {
            maxHeight = rectP->bottom - rectP->top;
        }
    }

    spriteData = (RLEPixelDataHdl)AllocAHandle2(kRLEResourceHeaderSize, 0);
    if (err == noErr && spriteData != NULL) {
        (**spriteData).width = maxWidth;
        (**spriteData).height = maxHeight;
        (**spriteData).depth = depth;
        (**spriteData).palette = 0;
        (**spriteData).frames = srcSpriteP->numFrames;
        (**spriteData).reserved[0] = 0;
        (**spriteData).reserved[1] = 0;
        (**spriteData).reserved[2] = 0;

        for (frame = 0; (err == noErr) && (frame < srcSpriteP->numFrames); frame++) {
            srcFrameP = srcSpriteP->frameArray[frame];
            rectP = &srcFrameP->frameRect;

            if (srcFrameP->maskPort == NULL) {
                err = kWrongMaskErr;
                break;
            }

            lockedState = srcFrameP->isFrameLocked;
            if (lockedState == false)
                SWLockFrame(srcFrameP);

            srcBaseOffset =
                    SW_ROWBYTES(srcFrameP, rectP->top) +
                    SW_PIXELBYTES(srcFrameP, rectP->left);

            SW_ASSERT(srcFrameP->frameBaseAddr != NULL, 241);
            SW_ASSERT(srcFrameP->maskBaseAddr != NULL, 242);

            err = BlitPixieRLEParsePixels(
                    (unsigned char *)(srcFrameP->frameBaseAddr + srcBaseOffset),
                    (unsigned char *)(srcFrameP->maskBaseAddr + srcBaseOffset),
                    srcFrameP->frameRowBytes,
                    SW_PIXELBYTES(srcFrameP, rectP->right - rectP->left),
                    (rectP->bottom - rectP->top),
                    depth,
                    &frameData);

            if (err == noErr && frameData != NULL) {
                srcFrameP->rleDataH = spriteData;
                /* BUG: steps in headers, not bytes; SWLockSprite sets it anew */
                srcFrameP->rleTokenStart = (unsigned char *)(*spriteData + GetAHandleSize((Handle)spriteData));

                LockAHandle((Handle)frameData);
                frameDataSize = GetAHandleSize((Handle)frameData);
                spriteDataSize = GetAHandleSize((Handle)spriteData);
                ResizeAHandle((Handle)spriteData, frameDataSize + spriteDataSize);
                memmove((char *)*spriteData + spriteDataSize, *frameData,
                        frameDataSize);

                DeallocAHandle(frameData);
            }

            if (lockedState == false)
                SWUnlockFrame(srcFrameP);
        }

        if (err != noErr)
            DeallocAHandle(spriteData);
        else {
            if (oldData != NULL)
                DeallocAHandle(oldData);

            srcSpriteP->rleDataH = spriteData;
            srcSpriteP->ownsRLEData = true;
        }
    } else {
        if (err == noErr)
            err = MemError();
    }

    SWSetStickyIfError(err);
    return err;
}
