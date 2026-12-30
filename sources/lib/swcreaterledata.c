// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* the RLE form of a sprite's frames */
#if !TARGET_OS_MAC && NOVA_VER <= 10006
#define SW_LINEWIN(n) ((n) - 135)
#endif
#include <stddef.h>
#include "macport.h"
#include "spriteworld.h"
#include "burger.h"

#ifndef SW_FILE
#define SW_FILE "SpriteCompiler.c"
#endif

#if TARGET_OS_MAC
// MAC: _SWCompileSprite i386 0x000aec7b ppc 0x000ba1ec
SW_FUNC OSErr SWCompileSprite(SpritePtr srcSpriteP)
{
    return noErr;
}

// MAC: _SWCompileFrame i386 0x000aec82 ppc 0x000ba1f4
SW_FUNC OSErr SWCompileFrame(FramePtr srcFrameP)
{
    return noErr;
}
#endif

// FUNCTION: EVNOVA 0x004760c0
// MAC: _SWCreateRLEData i386 0x000aec89 ppc 0x000ba1fc
SW_FUNC OSErr SWCreateRLEData(SpritePtr srcSpriteP, short requestedDepth)
{
    OSErr err = noErr;
    short frame;
    FramePtr srcFrameP;
    RLEPixelDataHdl spriteData, oldData;
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    void *frameData;
    int i;
#else
    void **frameData;
#endif
    unsigned short depth;
    short maxWidth, maxHeight;
    Rect *rectP;
    Boolean lockedState;
    uint32_t srcBaseOffset;
#if !TARGET_OS_MAC
    uint32_t spriteDataSize;
#if NOVA_VER <= 10006
    int32_t frameDataSize;
#else
    uint32_t frameDataSize;
#endif
#endif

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

            SW_ASSERT(srcFrameP->frameBaseAddr != NULL, SW_LINES(241, 239));
            SW_ASSERT(srcFrameP->maskBaseAddr != NULL, SW_LINES(242, 240));

            err = BlitPixieRLEParsePixels(
                    (unsigned char *)(srcFrameP->frameBaseAddr + srcBaseOffset),
                    (unsigned char *)(srcFrameP->maskBaseAddr + srcBaseOffset),
                    srcFrameP->frameRowBytes,
                    SW_PIXELBYTES(srcFrameP, rectP->right - rectP->left),
                    (rectP->bottom - rectP->top),
                    depth,
#if !TARGET_OS_MAC && NOVA_VER <= 10006
                    &frameData, &frameDataSize);
#else
                    &frameData);
#endif

            if (err == noErr && frameData != NULL) {
                srcFrameP->rleDataH = spriteData;
                /* BUG: steps in headers, not bytes; SWLockSprite sets it anew */
                srcFrameP->rleTokenStart = (unsigned char *)(*spriteData + GetAHandleSize((Handle)spriteData));

#if !TARGET_OS_MAC && NOVA_VER <= 10006
                spriteDataSize = GetAHandleSize((Handle)spriteData);
                spriteData = (RLEPixelDataHdl)ResizeAHandle((Handle)spriteData, spriteDataSize + frameDataSize);
                if (spriteData != NULL) {
                    memcpy((char *)*spriteData + spriteDataSize, frameData, frameDataSize);
                    for (i = 0; i <= frame; i++)
                        srcSpriteP->frameArray[i]->rleDataH = spriteData;
                } else
                    err = memFullErr;

                DeallocAPointer(frameData);
#else
                LockAHandle((Handle)frameData);
#if TARGET_OS_MAC
                err = HandAndHand((Handle)frameData, (Handle)spriteData);
#else
                frameDataSize = GetAHandleSize((Handle)frameData);
                spriteDataSize = GetAHandleSize((Handle)spriteData);
                ResizeAHandle((Handle)spriteData, frameDataSize + spriteDataSize);
                memmove((char *)*spriteData + spriteDataSize, *frameData,
                        frameDataSize);
#endif

                DeallocAHandle(frameData);
#endif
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
#if !TARGET_OS_MAC && NOVA_VER <= 10006
            err = memFullErr;
#else
            err = MemError();
#endif
    }

    SWSetStickyIfError(err);
    return err;
}
