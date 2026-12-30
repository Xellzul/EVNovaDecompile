// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* SpriteWorld's BlitPixieInterface.c: the drawing functions a sprite can have */
#if !TARGET_OS_MAC && NOVA_VER <= 10006
#define SW_LINEWIN(n) \
    ((n) < 500 ? (n) - 67 : (n) < 600 ? (n) - 342 : (n) < 800 ? (n) - 339 : \
    (n) < 1000 ? (n) - 333 : (n) - 1375)
#endif
#include "macport.h"
#include "shipobj.h"
#include "spriteworld.h"
#if TARGET_OS_MAC
#include "render.h"
#endif

#if TARGET_OS_MAC || NOVA_VER > 10006
Boolean gSWmmuMode;
#endif

#ifndef SW_FILE
#define SW_FILE "BlitPixieInterface.c"
#endif

#if TARGET_OS_MAC
// MAC: _SWCopyBitsDrawProc i386 0x000b9e10 ppc 0x000c5de0
SW_FUNC void SWCopyBitsDrawProc(FramePtr srcFrameP, FramePtr dstFrameP, Rect *srcRect, Rect *dstRect)
{
    RectPtr frameRectP = &dstFrameP->frameRect;
    Rect srcBlitRect = {0, 0, 0, 0};
    Rect dstBlitRect = *dstRect;

    SW_ASSERT(dstFrameP->framePort != NULL, 59);
    SW_ASSERT(dstFrameP->isFrameLocked, 60);
    SW_ASSERT(dstFrameP->frameDepth >= 8, 61);

    BP_CLIP_RECT(frameRectP, srcBlitRect, dstBlitRect);

    CopyBits(GetPortBitMapForCopyBits(srcFrameP->framePort),
             GetPortBitMapForCopyBits(dstFrameP->framePort),
             &srcBlitRect, &dstBlitRect, srcCopy, NULL);
}

// MAC: _BlitPixieClearDrawProc i386 0x000b9fb2 ppc 0x000c5fa4
SW_FUNC void BlitPixieClearDrawProc(FramePtr srcFrameP, FramePtr dstFrameP, Rect* srcRect, Rect* dstRect)
{
    RectPtr frameRectP = &dstFrameP->frameRect;
    Rect srcBlitRect = {0,0,0,0};
    Rect dstBlitRect = *dstRect;
    int32_t dstRowBytes = dstFrameP->frameRowBytes;
    int numPixelsPerRow,numRowsToCopy;

    uint32_t clearColor;

    SW_ASSERT(dstFrameP->framePort != NULL , 93);
    SW_ASSERT(dstFrameP->isFrameLocked , 94);
    SW_ASSERT(dstFrameP->frameDepth >= 8 , 95);

    BP_CLIP_RECT(frameRectP, srcBlitRect, dstBlitRect);

    numPixelsPerRow = dstBlitRect.right - dstBlitRect.left;
    numRowsToCopy = dstBlitRect.bottom - dstBlitRect.top;

    if (dstFrameP->interlacingIsOn) {
        if (((dstBlitRect.top - frameRectP->top) & 1) == dstFrameP->skipOddLines) {
            dstBlitRect.top++;
            numRowsToCopy--;
        }

        numRowsToCopy = (numRowsToCopy >> 1) + (numRowsToCopy & 1);

        dstRowBytes += dstRowBytes;
    }

    if (numPixelsPerRow <= 0)
        return;
    if (numRowsToCopy <= 0)
        return;

    clearColor = gSWCurrentSpriteWorld->backgroundValue;

    BlitPixieClear(
        (UInt8 *) SW_PIXELPTR(dstFrameP, dstBlitRect.left, dstBlitRect.top),
        dstRowBytes,
        SW_PIXELBYTES(dstFrameP, numPixelsPerRow),
        numRowsToCopy,
        clearColor);
}
#endif

// FUNCTION: EVNOVA 0x004703e0
// MAC: _BlitPixieRectDrawProc i386 0x000ba16f ppc 0x000c6154
SW_FUNC void BlitPixieRectDrawProc(FramePtr srcFrameP, FramePtr dstFrameP,
                           Rect *srcRect, Rect *dstRect)
{
    Rect *frameRectP = &dstFrameP->frameRect;
    Rect srcBlitRect = *srcRect;
    Rect dstBlitRect = *dstRect;
    int32_t srcRowBytes = srcFrameP->frameRowBytes;
    int32_t dstRowBytes = dstFrameP->frameRowBytes;
    int numPixelsPerRow, numRowsToCopy;

    SW_ASSERT(srcFrameP->framePort != NULL, SW_LINES(155, 157));
    SW_ASSERT(dstFrameP->framePort != NULL, SW_LINES(156, 158));
    SW_ASSERT(srcFrameP->isFrameLocked && dstFrameP->isFrameLocked, SW_LINES(157, 159));
    SW_ASSERT(dstFrameP->frameDepth >= 8, SW_LINES(158, 160));
    SW_ASSERT(srcFrameP->frameDepth == dstFrameP->frameDepth, SW_LINES(159, 161));

    BP_CLIP_RECT(frameRectP, srcBlitRect, dstBlitRect);

    numPixelsPerRow = dstBlitRect.right - dstBlitRect.left;
    numRowsToCopy = dstBlitRect.bottom - dstBlitRect.top;

    if (dstFrameP->interlacingIsOn) {
        if (((dstBlitRect.top - frameRectP->top) & 1) == dstFrameP->skipOddLines) {
            srcBlitRect.top++;
            dstBlitRect.top++;
            numRowsToCopy--;
        }

        numRowsToCopy = (numRowsToCopy >> 1) + (numRowsToCopy & 1);

        srcRowBytes += srcRowBytes;
        dstRowBytes += dstRowBytes;
    }

    if (numPixelsPerRow <= 0)
        return;
    if (numRowsToCopy <= 0)
        return;

    START_32_BIT_MODE

    BlitPixieRect(
        (unsigned char *)SW_PIXELPTR(srcFrameP, srcBlitRect.left, srcBlitRect.top),
        (unsigned char *)SW_PIXELPTR(dstFrameP, dstBlitRect.left, dstBlitRect.top),
        srcRowBytes,
        dstRowBytes,
        SW_PIXELBYTES(dstFrameP, numPixelsPerRow),
        numRowsToCopy);

    END_32_BIT_MODE
}

// FUNCTION: EVNOVA 0x00470680
// MAC: _BlitPixieFloatingRectDrawProc i386 0x000ba405 ppc 0x000c63a4
SW_FUNC void BlitPixieFloatingRectDrawProc(FramePtr srcFrameP, FramePtr dstFrameP,
                                   Rect *srcRect, Rect *dstRect, short level,
                                   int32_t backgroundValue)
{
    Rect *frameRectP = &dstFrameP->frameRect;
    Rect srcBlitRect = *srcRect;
    Rect dstBlitRect = *dstRect;
    int32_t srcRowBytes = srcFrameP->frameRowBytes;
    int32_t dstRowBytes = dstFrameP->frameRowBytes;
    int numPixelsPerRow, numRowsToCopy;

    SW_ASSERT(srcFrameP->framePort != NULL, SW_LINES(222, 224));
    SW_ASSERT(dstFrameP->framePort != NULL, SW_LINES(223, 225));
    SW_ASSERT(srcFrameP->isFrameLocked && dstFrameP->isFrameLocked, SW_LINES(224, 226));
    SW_ASSERT(dstFrameP->frameDepth >= 8, SW_LINES(225, 227));
    SW_ASSERT(srcFrameP->frameDepth == dstFrameP->frameDepth, SW_LINES(226, 228));

    BP_CLIP_RECT(frameRectP, srcBlitRect, dstBlitRect);

    numPixelsPerRow = dstBlitRect.right - dstBlitRect.left;
    numRowsToCopy = dstBlitRect.bottom - dstBlitRect.top;

    if (numPixelsPerRow <= 0)
        return;
    if (numRowsToCopy <= 0)
        return;

    START_32_BIT_MODE

    if (dstFrameP->frameDepth == 8) {
        BlitPixieFloatingRect8(
            (unsigned char *)SW_PIXELPTR(srcFrameP, srcBlitRect.left, srcBlitRect.top),
            (unsigned char *)SW_PIXELPTR(dstFrameP, dstBlitRect.left, dstBlitRect.top),
            srcRowBytes,
            dstRowBytes,
            SW_PIXELBYTES(dstFrameP, numPixelsPerRow),
            numRowsToCopy,
            backgroundValue);
    } else {
        BlitPixieFloatingRect(
            (unsigned char *)SW_PIXELPTR(srcFrameP, srcBlitRect.left, srcBlitRect.top),
            (unsigned char *)SW_PIXELPTR(dstFrameP, dstBlitRect.left, dstBlitRect.top),
            srcRowBytes,
            dstRowBytes,
            SW_PIXELBYTES(dstFrameP, numPixelsPerRow),
            numRowsToCopy,
            32 - level);
    }

    END_32_BIT_MODE
}

// FUNCTION: EVNOVA 0x00470960
// MAC: _BlitPixieMaskDrawProc i386 0x000ba6c5 ppc 0x000c6644
SW_FUNC void BlitPixieMaskDrawProc(FramePtr srcFrameP, FramePtr dstFrameP,
                           Rect *srcRect, Rect *dstRect)
{
    Rect *frameRectP = &dstFrameP->frameRect;
    Rect srcBlitRect = *srcRect;
    Rect dstBlitRect = *dstRect;
    uint32_t srcRowBytes = srcFrameP->frameRowBytes;
    uint32_t dstRowBytes = dstFrameP->frameRowBytes;
    int32_t srcBaseOffset;
    int numPixelsPerRow, numRowsToCopy;

    SW_ASSERT(srcFrameP->framePort != NULL, SW_LINES(283, 285));
    SW_ASSERT(srcFrameP->maskPort != NULL, SW_LINES(284, 286));
    SW_ASSERT(dstFrameP->framePort != NULL, SW_LINES(285, 287));
    SW_ASSERT(srcFrameP->isFrameLocked && dstFrameP->isFrameLocked, SW_LINES(286, 288));
    SW_ASSERT(dstFrameP->frameDepth >= 8, SW_LINES(287, 289));
    SW_ASSERT(srcFrameP->frameDepth == dstFrameP->frameDepth, SW_LINES(288, 290));

    BP_CLIP_RECT(frameRectP, srcBlitRect, dstBlitRect);

    numPixelsPerRow = dstBlitRect.right - dstBlitRect.left;
    numRowsToCopy = dstBlitRect.bottom - dstBlitRect.top;

    if (dstFrameP->interlacingIsOn) {
        if (((dstBlitRect.top - frameRectP->top) & 1) == dstFrameP->skipOddLines) {
            srcBlitRect.top++;
            dstBlitRect.top++;
            numRowsToCopy--;
        }

        numRowsToCopy = (numRowsToCopy >> 1) + (numRowsToCopy & 1);

        srcRowBytes += srcRowBytes;
        dstRowBytes += dstRowBytes;
    }

    if (numPixelsPerRow <= 0)
        return;
    if (numRowsToCopy <= 0)
        return;

    START_32_BIT_MODE

    srcBaseOffset = SW_ROWBYTES(srcFrameP, srcBlitRect.top) +
                    SW_PIXELBYTES(srcFrameP, srcBlitRect.left);

    BlitPixieMask(
        (unsigned char *)(srcFrameP->frameBaseAddr + srcBaseOffset),
        (unsigned char *)SW_PIXELPTR(dstFrameP, dstBlitRect.left, dstBlitRect.top),
        (unsigned char *)(srcFrameP->maskBaseAddr + srcBaseOffset),
        srcRowBytes,
        dstRowBytes,
        SW_PIXELBYTES(dstFrameP, numPixelsPerRow),
        numRowsToCopy);

    END_32_BIT_MODE
}

// FUNCTION: EVNOVA 0x00470c20
// MAC: _BlitPixiePartialMaskDrawProc i386 0x000ba98b ppc 0x000c68c4
SW_FUNC void BlitPixiePartialMaskDrawProc(FramePtr srcFrameP, FramePtr dstFrameP,
                                  Rect *srcRect, Rect *dstRect)
{
    Rect *frameRectP = &dstFrameP->frameRect;
    Rect srcBlitRect = *srcRect;
    Rect dstBlitRect = *dstRect;
    int32_t srcRowBytes = srcFrameP->frameRowBytes;
    int32_t dstRowBytes = dstFrameP->frameRowBytes;
    int32_t srcBaseOffset;
    int numPixelsPerRow, numRowsToCopy;

    SW_ASSERT(srcFrameP->framePort != NULL, SW_LINES(355, 357));
    SW_ASSERT(srcFrameP->maskPort != NULL, SW_LINES(356, 358));
    SW_ASSERT(dstFrameP->framePort != NULL, SW_LINES(357, 359));
    SW_ASSERT(srcFrameP->isFrameLocked && dstFrameP->isFrameLocked, SW_LINES(358, 360));
    SW_ASSERT(dstFrameP->frameDepth >= 8, SW_LINES(359, 361));
    SW_ASSERT(srcFrameP->frameDepth == dstFrameP->frameDepth, SW_LINES(360, 362));

    BP_CLIP_RECT(frameRectP, srcBlitRect, dstBlitRect);

    numPixelsPerRow = dstBlitRect.right - dstBlitRect.left;
    numRowsToCopy = dstBlitRect.bottom - dstBlitRect.top;

    if (dstFrameP->interlacingIsOn) {
        if (((dstBlitRect.top - frameRectP->top) & 1) == dstFrameP->skipOddLines) {
            srcBlitRect.top++;
            dstBlitRect.top++;
            numRowsToCopy--;
        }

        numRowsToCopy = (numRowsToCopy >> 1) + (numRowsToCopy & 1);

        srcRowBytes += srcRowBytes;
        dstRowBytes += dstRowBytes;
    }

    if (numPixelsPerRow <= 0)
        return;
    if (numRowsToCopy <= 0)
        return;

    START_32_BIT_MODE

    srcBaseOffset = SW_ROWBYTES(srcFrameP, srcBlitRect.top) +
                    SW_PIXELBYTES(srcFrameP, srcBlitRect.left);

    BlitPixiePartialMask(
        (unsigned char *)(srcFrameP->frameBaseAddr + srcBaseOffset),
        (unsigned char *)SW_PIXELPTR(dstFrameP, dstBlitRect.left, dstBlitRect.top),
        (unsigned char *)(srcFrameP->maskBaseAddr + srcBaseOffset),
        srcRowBytes,
        dstRowBytes,
        SW_PIXELBYTES(dstFrameP, numPixelsPerRow),
        numRowsToCopy);

    END_32_BIT_MODE
}

#if TARGET_OS_MAC
// MAC: _BlitPixieMaskCollisionProc i386 0x000bac4b ppc 0x000c6b44
SW_FUNC Boolean BlitPixieMaskCollisionProc(
    SpritePtr srcSpriteP,
    SpritePtr dstSpriteP,
    Rect* srcRect,
    Rect* dstRect)
{
    uint32_t srcBaseOffset,
                    dstBaseOffset;
    unsigned char* srcPixelPtr;
    unsigned char* dstPixelPtr;
    int numPixelsPerRow;
    int numRows;
    Boolean collision;
    FramePtr srcFrameP = srcSpriteP->curFrameP;
    FramePtr dstFrameP = dstSpriteP->curFrameP;

    SW_ASSERT(dstFrameP->frameDepth >= 8 , 430);
    SW_ASSERT(srcFrameP->frameDepth == dstFrameP->frameDepth , 431);

    SW_ASSERT(srcRect->right > srcRect->left && srcRect->bottom > srcRect->top , 433);
    SW_ASSERT(dstRect->right > dstRect->left && dstRect->bottom > dstRect->top , 434);

    SW_ASSERT(srcRect->right - srcRect->left == dstRect->right - dstRect->left , 436);
    SW_ASSERT(srcRect->bottom - srcRect->top == dstRect->bottom - dstRect->top , 437);

    srcBaseOffset = SW_ROWBYTES(srcFrameP, srcRect->top) + SW_PIXELBYTES(srcFrameP, srcRect->left);

    dstBaseOffset = SW_ROWBYTES(dstFrameP, dstRect->top) + SW_PIXELBYTES(dstFrameP, dstRect->left);

    srcPixelPtr = (unsigned char*) (srcFrameP->maskBaseAddr + srcBaseOffset);
    dstPixelPtr = (unsigned char*) (dstFrameP->maskBaseAddr + dstBaseOffset);

    numPixelsPerRow = (dstRect->right - dstRect->left);
    numRows = (dstRect->bottom - dstRect->top);

    collision = BlitPixieMaskCollision(
                    srcPixelPtr,
                    dstPixelPtr,
                    srcFrameP->frameRowBytes,
                    dstFrameP->frameRowBytes,
                    SW_PIXELBYTES(dstFrameP,numPixelsPerRow),
                    numRows);

    return collision;
}

// MAC: _BlitPixieMaskColorDrawProc i386 0x000bae39 ppc 0x000c6d30
SW_FUNC void BlitPixieMaskColorDrawProc(
    FramePtr srcFrameP,
    FramePtr dstFrameP,
    Rect* srcRect,
    Rect* dstRect)
{
    RectPtr frameRectP = &dstFrameP->frameRect;
    Rect srcBlitRect = *srcRect;
    Rect dstBlitRect = *dstRect;
    uint32_t srcRowBytes = srcFrameP->frameRowBytes;
    uint32_t dstRowBytes = dstFrameP->frameRowBytes;
    int32_t srcBaseOffset;
    int numPixelsPerRow,numRowsToCopy;
    uint32_t color;

    SW_ASSERT(srcFrameP->framePort != NULL , 487);
    SW_ASSERT(srcFrameP->maskPort != NULL , 488);
    SW_ASSERT(dstFrameP->framePort != NULL , 489);
    SW_ASSERT(srcFrameP->isFrameLocked && dstFrameP->isFrameLocked , 490);
    SW_ASSERT(dstFrameP->frameDepth >= 8 , 491);
    SW_ASSERT(srcFrameP->frameDepth == dstFrameP->frameDepth , 492);

    if (dstFrameP->frameDepth < 8)
        return;

    BP_CLIP_RECT(frameRectP, srcBlitRect, dstBlitRect);

    numPixelsPerRow = dstBlitRect.right - dstBlitRect.left;
    numRowsToCopy = dstBlitRect.bottom - dstBlitRect.top;

    if (dstFrameP->interlacingIsOn) {
        if (((dstBlitRect.top - frameRectP->top) & 1) == dstFrameP->skipOddLines) {
            srcBlitRect.top++;
            dstBlitRect.top++;
            numRowsToCopy--;
        }

        numRowsToCopy = (numRowsToCopy >> 1) + (numRowsToCopy & 1);

        srcRowBytes += srcRowBytes;
        dstRowBytes += dstRowBytes;
    }

    if (numPixelsPerRow <= 0)
        return;
    if (numRowsToCopy <= 0)
        return;

    srcBaseOffset = SW_ROWBYTES(srcFrameP, srcBlitRect.top) +
                    SW_PIXELBYTES(srcFrameP, srcBlitRect.left);

    color = gSWCurrentSpriteBeingDrawn->colorValue;

    BlitPixieMaskColor(
        color,
        (UInt8 *) SW_PIXELPTR(dstFrameP, dstBlitRect.left, dstBlitRect.top),
        (UInt8 *) (srcFrameP->maskBaseAddr + srcBaseOffset),
        srcRowBytes,
        dstRowBytes,
        SW_PIXELBYTES(dstFrameP, numPixelsPerRow),
        numRowsToCopy);
}
#endif

/* win 1.0.6's clipped blitters take the size of a pixel too */
#if !TARGET_OS_MAC && NOVA_VER <= 10006
#define SW_CLIP_ARGS(clipRect, frame) clipRect, SW_PIXELBYTES(frame, 1)
#else
#define SW_CLIP_ARGS(clipRect, frame) clipRect
#endif

// FUNCTION: EVNOVA 0x00470ee0
// MAC: _BlitPixieRLEDrawProc i386 0x000bb12d ppc 0x000c6fc4
SW_FUNC void BlitPixieRLEDrawProc(FramePtr srcFrameP, FramePtr dstFrameP,
                          Rect *srcRect, Rect *dstRect)
{
    Rect *frameRectP = &dstFrameP->frameRect;
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    RLERect srcBlitRect;
#else
    Rect srcBlitRect = *srcRect;
#endif
    Rect dstBlitRect = *dstRect;
    unsigned char *dstPixel;
    uint32_t dstRowBytes;

#if !TARGET_OS_MAC && NOVA_VER <= 10006
    srcBlitRect.top = srcRect->top;
    srcBlitRect.right = srcRect->right;
    srcBlitRect.bottom = srcRect->bottom;
    srcBlitRect.left = srcRect->left;
#endif

    SW_ASSERT(srcFrameP->rleTokenStart != NULL, SW_LINES(565, 567));
    SW_ASSERT(dstFrameP->framePort != NULL, SW_LINES(566, 568));
    SW_ASSERT(srcFrameP->isFrameLocked && dstFrameP->isFrameLocked, SW_LINES(567, 569));
    SW_ASSERT(srcFrameP->frameDepth >= 8, SW_LINES(568, 570));

    if (dstBlitRect.left > frameRectP->right ||
        dstBlitRect.right < frameRectP->left ||
        dstBlitRect.bottom < frameRectP->top ||
        dstBlitRect.top > frameRectP->bottom)
        return;

    srcBlitRect.right -= srcBlitRect.left;
    srcBlitRect.bottom -= srcBlitRect.top;
    srcBlitRect.left = 0;
    srcBlitRect.top = 0;
    BP_CLIP_RECT(frameRectP, srcBlitRect, dstBlitRect);

    if (dstBlitRect.left >= dstBlitRect.right)
        return;
    if (dstBlitRect.top >= dstBlitRect.bottom)
        return;

    START_32_BIT_MODE

    dstPixel = (unsigned char *)SW_PIXELPTR(dstFrameP, dstBlitRect.left, dstBlitRect.top);
    dstRowBytes = dstFrameP->frameRowBytes;

    if (srcBlitRect.right - srcBlitRect.left !=
                srcFrameP->frameRect.right - srcFrameP->frameRect.left ||
        srcBlitRect.bottom - srcBlitRect.top !=
                srcFrameP->frameRect.bottom - srcFrameP->frameRect.top) {
        dstPixel -= (srcBlitRect.top * dstRowBytes);
        dstPixel -= SW_PIXELBYTES(dstFrameP, srcBlitRect.left);

        srcBlitRect.left = SW_PIXELBYTES(dstFrameP, srcBlitRect.left);
        srcBlitRect.right = SW_PIXELBYTES(dstFrameP, srcBlitRect.right);

        BlitPixieRLEClipped(
            srcFrameP->rleTokenStart,
            dstPixel,
            dstRowBytes,
            SW_CLIP_ARGS(&srcBlitRect, dstFrameP));
    } else {
        BlitPixieRLE(
            srcFrameP->rleTokenStart,
            dstPixel,
            dstRowBytes);
    }

    END_32_BIT_MODE
}

/* an 8-bit sprite of translucency 32 and more is drawn only at 32, untinted, and then added over */

#define kFullTint 32

#define SW_HAS_BLEND(spriteP) \
    ((spriteP)->translucency > 0 || (spriteP)->tintMode > 0 || \
     (spriteP)->tintRed != kFullTint || (spriteP)->tintGreen != kFullTint || \
     (spriteP)->tintBlue != kFullTint)
/* fully translucent and untinted: the sprite is added to what is behind it */
#define SW_DRAWS_ADD_OVER(spriteP) \
    ((spriteP)->tintRed == kFullTint && (spriteP)->tintGreen == kFullTint && \
     (spriteP)->tintBlue == kFullTint && (spriteP)->translucency == 32 && \
     (spriteP)->tintMode == 0)

// FUNCTION: EVNOVA 0x004711e0
// MAC: _BlitPixieRLETranslucentDrawProc i386 0x000bb3fc ppc 0x000c7234
SW_FUNC void BlitPixieRLETranslucentDrawProc(FramePtr srcFrameP, FramePtr dstFrameP,
                                     Rect *srcRect, Rect *dstRect)
{
    Rect *frameRectP = &dstFrameP->frameRect;
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    RLERect srcBlitRect;
#else
    Rect srcBlitRect = *srcRect;
#endif
    Rect dstBlitRect = *dstRect;
    unsigned char *dstPixel;
    uint32_t dstRowBytes;

#if !TARGET_OS_MAC && NOVA_VER <= 10006
    srcBlitRect.top = srcRect->top;
    srcBlitRect.left = srcRect->left;
    srcBlitRect.bottom = srcRect->bottom;
    srcBlitRect.right = srcRect->right;
#endif

    SW_ASSERT(srcFrameP->rleTokenStart != NULL, SW_LINES(640, 642));
    SW_ASSERT(dstFrameP->framePort != NULL, SW_LINES(641, 643));
    SW_ASSERT(srcFrameP->isFrameLocked && dstFrameP->isFrameLocked, SW_LINES(642, 644));
    SW_ASSERT(srcFrameP->frameDepth >= 8, SW_LINES(643, 645));

    if (dstBlitRect.left > frameRectP->right ||
        dstBlitRect.right < frameRectP->left ||
        dstBlitRect.bottom < frameRectP->top ||
        dstBlitRect.top > frameRectP->bottom)
        return;

    srcBlitRect.right -= srcBlitRect.left;
    srcBlitRect.bottom -= srcBlitRect.top;
    srcBlitRect.left = 0;
    srcBlitRect.top = 0;
    BP_CLIP_RECT(frameRectP, srcBlitRect, dstBlitRect);

    if (dstBlitRect.left >= dstBlitRect.right)
        return;
    if (dstBlitRect.top >= dstBlitRect.bottom)
        return;

    START_32_BIT_MODE

    dstPixel = (unsigned char *)SW_PIXELPTR(dstFrameP, dstBlitRect.left, dstBlitRect.top);
    dstRowBytes = dstFrameP->frameRowBytes;

    if (srcBlitRect.right - srcBlitRect.left !=
                srcFrameP->frameRect.right - srcFrameP->frameRect.left ||
        srcBlitRect.bottom - srcBlitRect.top !=
                srcFrameP->frameRect.bottom - srcFrameP->frameRect.top) {
        dstPixel -= (srcBlitRect.top * dstRowBytes);
        dstPixel -= SW_PIXELBYTES(dstFrameP, srcBlitRect.left);

        srcBlitRect.left = SW_PIXELBYTES(dstFrameP, srcBlitRect.left);
        srcBlitRect.right = SW_PIXELBYTES(dstFrameP, srcBlitRect.right);

        if (srcFrameP->frameDepth == 8) {
            if (gSWCurrentSpriteBeingDrawn->translucency <= 0 &&
                gSWCurrentSpriteBeingDrawn->tintMode <= 0) {
                BlitPixieRLEClipped(srcFrameP->rleTokenStart,
                        dstPixel, dstRowBytes, SW_CLIP_ARGS(&srcBlitRect, dstFrameP));
            } else if (gSWCurrentSpriteBeingDrawn->translucency < 32)
                BlitPixieRLETranslucentClipped8(srcFrameP->rleTokenStart,
                        dstPixel, dstRowBytes, SW_CLIP_ARGS(&srcBlitRect, dstFrameP));
            else if (SW_DRAWS_ADD_OVER(gSWCurrentSpriteBeingDrawn))
                BlitPixieRLEAddOverClipped8(srcFrameP->rleTokenStart,
                        dstPixel, dstRowBytes, SW_CLIP_ARGS(&srcBlitRect, dstFrameP));
        } else {
            if (SW_HAS_BLEND(gSWCurrentSpriteBeingDrawn)) {
                if (SW_DRAWS_ADD_OVER(gSWCurrentSpriteBeingDrawn))
                    BlitPixieRLEAddOverClipped(srcFrameP->rleTokenStart,
                            dstPixel, dstRowBytes, SW_CLIP_ARGS(&srcBlitRect, dstFrameP));
                else if (gSWCurrentSpriteBeingDrawn->translucency < 64)
                    BlitPixieRLETranslucentClipped(srcFrameP->rleTokenStart,
                            dstPixel, dstRowBytes, SW_CLIP_ARGS(&srcBlitRect, dstFrameP));
            } else {
                BlitPixieRLEClipped(srcFrameP->rleTokenStart,
                        dstPixel, dstRowBytes, SW_CLIP_ARGS(&srcBlitRect, dstFrameP));
            }
        }
    } else {
        if (srcFrameP->frameDepth == 8) {
            if (gSWCurrentSpriteBeingDrawn->translucency <= 0 &&
                gSWCurrentSpriteBeingDrawn->tintMode <= 0) {
                BlitPixieRLE(srcFrameP->rleTokenStart,
                        dstPixel, dstRowBytes);
            } else if (gSWCurrentSpriteBeingDrawn->translucency < 32)
                BlitPixieRLETranslucent8(srcFrameP->rleTokenStart,
                        dstPixel, dstRowBytes);
            else if (SW_DRAWS_ADD_OVER(gSWCurrentSpriteBeingDrawn))
                BlitPixieRLEAddOver8(srcFrameP->rleTokenStart,
                        dstPixel, dstRowBytes);
        } else {
            if (SW_HAS_BLEND(gSWCurrentSpriteBeingDrawn)) {
                if (SW_DRAWS_ADD_OVER(gSWCurrentSpriteBeingDrawn))
                    BlitPixieRLEAddOver(srcFrameP->rleTokenStart,
                            dstPixel, dstRowBytes);
                else if (gSWCurrentSpriteBeingDrawn->translucency < 64)
                    BlitPixieRLETranslucent(srcFrameP->rleTokenStart,
                            dstPixel, dstRowBytes);
            } else {
                BlitPixieRLE(srcFrameP->rleTokenStart,
                        dstPixel, dstRowBytes);
            }
        }
    }

    END_32_BIT_MODE
}

// FUNCTION: EVNOVA 0x00471800
// MAC: _BlitPixieRLECollisionProc i386 0x000bba11 ppc 0x000c7744
SW_FUNC Boolean BlitPixieRLECollisionProc(SpritePtr srcSpriteP, SpritePtr dstSpriteP,
                               RLERect *srcRect, RLERect *dstRect)
{
    Boolean collision;
    FramePtr srcFrameP = srcSpriteP->curFrameP;
    FramePtr dstFrameP = dstSpriteP->curFrameP;

    SW_ASSERT(srcFrameP->isFrameLocked && dstFrameP->isFrameLocked, SW_LINES(819, 821));
    SW_ASSERT(srcFrameP->rleTokenStart != NULL && dstFrameP->rleTokenStart != NULL, SW_LINES(820, 822));

    SW_ASSERT(srcRect->right - srcRect->left == dstRect->right - dstRect->left, SW_LINES(822, 824));
    SW_ASSERT(srcRect->bottom - srcRect->top == dstRect->bottom - dstRect->top, SW_LINES(823, 825));

    srcRect->left = SW_PIXELBYTES(srcFrameP, srcRect->left);
    srcRect->right = SW_PIXELBYTES(srcFrameP, srcRect->right);
    dstRect->left = SW_PIXELBYTES(dstFrameP, dstRect->left);
    dstRect->right = SW_PIXELBYTES(dstFrameP, dstRect->right);

    collision = BlitPixieRLECollision(
                    srcFrameP->rleTokenStart,
                    dstFrameP->rleTokenStart,
                    srcRect,
                    dstRect);

    return collision;
}

// FUNCTION: EVNOVA 0x00471920
// MAC: _BlitPixieRLEPointCollisionProc i386 0x000bbb59 ppc 0x000c7888
SW_FUNC Boolean BlitPixieRLEPointCollisionProc(SpritePtr srcSpriteP, RLEPoint *testPoint,
                                       Rect *destRect)
{
    RLERect pixelRect;
    RLEPoint pixelPoint;
    FramePtr srcFrameP;
    Boolean collision;

    srcFrameP = srcSpriteP->curFrameP;
    SW_ASSERT(srcFrameP->isFrameLocked, SW_LINES(854, 856));
    SW_ASSERT(srcFrameP->rleTokenStart != NULL, SW_LINES(855, 857));

    pixelRect.left = SW_PIXELBYTES(srcFrameP, destRect->left);
    pixelRect.right = SW_PIXELBYTES(srcFrameP, destRect->right);
    pixelRect.top = destRect->top;
    pixelRect.bottom = destRect->bottom;
    pixelPoint.h = SW_PIXELBYTES(srcFrameP, testPoint->h);
    pixelPoint.v = testPoint->v;

    collision = BlitPixieRLECollisionWithPoint(srcFrameP->rleTokenStart, &pixelPoint, &pixelRect);

    return collision;
}

#if TARGET_OS_MAC
// MAC: _BlitPixieRLEColorDrawProc i386 0x000bbc29 ppc 0x000c795c
SW_FUNC void BlitPixieRLEColorDrawProc(FramePtr srcFrameP, FramePtr dstFrameP, Rect* srcRect, Rect* dstRect)
{
    RectPtr frameRectP = &dstFrameP->frameRect;
    Rect srcBlitRect = *srcRect;
    Rect dstBlitRect = *dstRect;
    UInt8 *dstPixel;
    uint32_t dstRowBytes;
    uint32_t color;

    SW_ASSERT(srcFrameP->rleTokenStart != NULL , 892);
    SW_ASSERT(dstFrameP->framePort != NULL , 893);
    SW_ASSERT(srcFrameP->isFrameLocked && dstFrameP->isFrameLocked , 894);
    SW_ASSERT(srcFrameP->frameDepth >= 8 , 895);
    SW_ASSERT(srcFrameP->frameDepth == dstFrameP->frameDepth , 896);

    srcBlitRect.right -= srcBlitRect.left;
    srcBlitRect.bottom -= srcBlitRect.top;
    srcBlitRect.left = 0;
    srcBlitRect.top = 0;
    BP_CLIP_RECT(frameRectP, srcBlitRect, dstBlitRect);

    if (dstBlitRect.left >= dstBlitRect.right)
        return;
    if (dstBlitRect.top >= dstBlitRect.bottom)
        return;

    dstPixel = (UInt8 *) SW_PIXELPTR(dstFrameP, dstBlitRect.left, dstBlitRect.top);
    dstRowBytes = dstFrameP->frameRowBytes;

    color = gSWCurrentSpriteBeingDrawn->colorValue;

    if (srcBlitRect.right - srcBlitRect.left != srcFrameP->frameRect.right - srcFrameP->frameRect.left ||
            srcBlitRect.bottom - srcBlitRect.top != srcFrameP->frameRect.bottom - srcFrameP->frameRect.top) {
        dstPixel -= (srcBlitRect.top * dstRowBytes);
        dstPixel -= SW_PIXELBYTES(dstFrameP, srcBlitRect.left);

        srcBlitRect.left = SW_PIXELBYTES(dstFrameP, srcBlitRect.left);
        srcBlitRect.right = SW_PIXELBYTES(dstFrameP, srcBlitRect.right);

        BlitPixieRLEColorClipped(
             srcFrameP->rleTokenStart,
            color,
            dstPixel,
            dstRowBytes,
            &srcBlitRect);
    } else {
        BlitPixieRLEColor(
             srcFrameP->rleTokenStart,
            color,
            dstPixel,
            dstRowBytes);
    }
}

// MAC: _BlitPixieDoubleRectDrawProc i386 0x000bbf00 ppc 0x000c7be4
SW_FUNC void BlitPixieDoubleRectDrawProc(
    FramePtr srcFrameP,
    FramePtr dstFrameP,
    Rect* srcRectA,
    Rect* dstRectA,
    Rect* srcRectB,
    Rect* dstRectB)
{
    RectPtr frameRectP = &dstFrameP->frameRect;
    Rect srcBlitRectA = *srcRectA,
                        dstBlitRectA = *dstRectA,
                        srcBlitRectB = *srcRectB,
                        dstBlitRectB = *dstRectB;
    int32_t srcRowBytes = srcFrameP->frameRowBytes;
    int32_t dstRowBytes = dstFrameP->frameRowBytes;
    BlitPixieOffsetInfo info;
    int numPixelsPerRowA,numPixelsPerRowB,numRowsToCopy;

    SW_ASSERT(srcFrameP->isFrameLocked && dstFrameP->isFrameLocked , 969);
    SW_ASSERT(dstFrameP->frameDepth >= 8 , 970);
    SW_ASSERT(srcFrameP->frameDepth == dstFrameP->frameDepth , 971);
    SW_ASSERT(dstRectA->left <= dstRectB->left , 972);

    BP_CLIP_RECT(frameRectP, srcBlitRectA, dstBlitRectA);
    BP_CLIP_RECT(frameRectP, srcBlitRectB, dstBlitRectB);

    numRowsToCopy = dstBlitRectA.bottom - dstBlitRectA.top;

    if (dstFrameP->interlacingIsOn) {
        if (((dstBlitRectA.top - frameRectP->top) & 1) == dstFrameP->skipOddLines) {
            srcBlitRectA.top++;
            dstBlitRectA.top++;
            srcBlitRectB.top++;
            dstBlitRectB.top++;
            numRowsToCopy--;
        }

        numRowsToCopy = (numRowsToCopy >> 1) + (numRowsToCopy & 1);

        srcRowBytes += srcRowBytes;
        dstRowBytes += dstRowBytes;
    }

    if (numRowsToCopy <= 0)
        return;

    numPixelsPerRowA = srcBlitRectA.right - srcBlitRectA.left;
    numPixelsPerRowB = srcBlitRectB.right - srcBlitRectB.left;

    if (numPixelsPerRowA <= 0) {
        srcBlitRectA.right = srcBlitRectA.left;
        dstBlitRectA.right = dstBlitRectA.left;
        numPixelsPerRowA = 0;
    }
    if (numPixelsPerRowB <= 0) {
        srcBlitRectB.right = srcBlitRectB.left;
        dstBlitRectB.right = dstBlitRectB.left;
        numPixelsPerRowB = 0;
    }

    if (numPixelsPerRowA <= 0 && numPixelsPerRowB <= 0)
        return;

    info.srcOffsetAtoB = SW_PIXELBYTES(srcFrameP, srcBlitRectB.left - srcBlitRectA.right);
    info.srcOffsetBtoA = SW_PIXELBYTES(srcFrameP, srcBlitRectA.left - srcBlitRectB.right);
    info.dstOffsetAtoB = SW_PIXELBYTES(dstFrameP, dstBlitRectB.left - dstBlitRectA.right);
    info.dstOffsetBtoA = SW_PIXELBYTES(dstFrameP, dstBlitRectA.left - dstBlitRectB.right);

    info.srcOffsetBtoA += srcRowBytes;
    info.dstOffsetBtoA += dstRowBytes;

    BlitPixieDoubleRects(
        (UInt8 *) SW_PIXELPTR(srcFrameP, srcBlitRectA.left, srcBlitRectA.top),
        (UInt8 *) SW_PIXELPTR(dstFrameP, dstBlitRectA.left, dstBlitRectA.top),
        SW_PIXELBYTES(srcFrameP, numPixelsPerRowA),
        SW_PIXELBYTES(srcFrameP, numPixelsPerRowB),
        numRowsToCopy,
        &info);
}

// MAC: _BlitPixieFlipRectDrawProc i386 0x000bc424 ppc 0x000c7f24
SW_FUNC void BlitPixieFlipRectDrawProc(FramePtr srcFrameP, FramePtr dstFrameP, Rect* srcRect, Rect* dstRect)
{
    RectPtr frameRectP = &dstFrameP->frameRect;
    Rect srcBlitRect = *srcRect;
    Rect dstBlitRect = *dstRect;
    uint32_t srcRowBytes = srcFrameP->frameRowBytes;
    uint32_t dstRowBytes = dstFrameP->frameRowBytes;
    int numPixelsPerRow, numRowsToCopy;

    SW_ASSERT(srcFrameP->framePort != NULL , 1064);
    SW_ASSERT(srcFrameP->maskPort != NULL , 1065);
    SW_ASSERT(dstFrameP->framePort != NULL , 1066);
    SW_ASSERT(srcFrameP->isFrameLocked && dstFrameP->isFrameLocked , 1067);
    SW_ASSERT(dstFrameP->frameDepth >= 8 , 1068);
    SW_ASSERT(srcFrameP->frameDepth == dstFrameP->frameDepth , 1069);

    BP_CLIP_RECT(frameRectP, srcBlitRect, dstBlitRect);

    numPixelsPerRow = dstBlitRect.right - dstBlitRect.left;
    numRowsToCopy = dstBlitRect.bottom - dstBlitRect.top;

    if (dstFrameP->interlacingIsOn) {
        if (((dstBlitRect.top - frameRectP->top) & 1) == dstFrameP->skipOddLines) {
            srcBlitRect.top++;
            dstBlitRect.top++;
            numRowsToCopy--;
        }

        numRowsToCopy = (numRowsToCopy >> 1) + (numRowsToCopy & 1);

        srcRowBytes += srcRowBytes;
        dstRowBytes += dstRowBytes;
    }

    if (numPixelsPerRow <= 0)
        return;
    if (numRowsToCopy <= 0)
        return;

    if (gSWCurrentSpriteBeingDrawn->flippedVertical) {
        srcBlitRect.top = (srcRect->bottom-1) + (srcRect->top - srcBlitRect.top);

        srcRowBytes = -srcRowBytes;
    }

    if (gSWCurrentSpriteBeingDrawn->flippedHorizontal) {
        srcBlitRect.left = srcRect->left + (srcRect->right - srcBlitRect.right);

        if (dstFrameP->frameDepth == 8) {
            BlitPixieFlip8Bit(
                SW_PIXELPTR8(srcFrameP, srcBlitRect.left, srcBlitRect.top),
                SW_PIXELPTR8(dstFrameP, dstBlitRect.left, dstBlitRect.top),
                srcRowBytes,
                dstRowBytes,
                numPixelsPerRow,
                numRowsToCopy);
        } else if (dstFrameP->frameDepth == 16) {
            BlitPixieFlip16Bit(
                SW_PIXELPTR16(srcFrameP, srcBlitRect.left, srcBlitRect.top),
                SW_PIXELPTR16(dstFrameP, dstBlitRect.left, dstBlitRect.top),
                srcRowBytes,
                dstRowBytes,
                numPixelsPerRow,
                numRowsToCopy);
        } else {
            BlitPixieFlip32Bit(
                SW_PIXELPTR32(srcFrameP, srcBlitRect.left, srcBlitRect.top),
                SW_PIXELPTR32(dstFrameP, dstBlitRect.left, dstBlitRect.top),
                srcRowBytes,
                dstRowBytes,
                numPixelsPerRow,
                numRowsToCopy);
        }
    } else {
        BlitPixieRect(
            (UInt8 *) SW_PIXELPTR(srcFrameP, srcBlitRect.left, srcBlitRect.top),
            (UInt8 *) SW_PIXELPTR(dstFrameP, dstBlitRect.left, dstBlitRect.top),
            srcRowBytes,
            dstRowBytes,
            SW_PIXELBYTES(dstFrameP, numPixelsPerRow),
            numRowsToCopy);
    }
}

// MAC: _BlitPixieFlipMaskDrawProc i386 0x000bc8aa ppc 0x000c8374
SW_FUNC void BlitPixieFlipMaskDrawProc(FramePtr srcFrameP, FramePtr dstFrameP, Rect* srcRect, Rect* dstRect)
{
    RectPtr frameRectP = &dstFrameP->frameRect;
    Rect srcBlitRect = *srcRect;
    Rect dstBlitRect = *dstRect;
    uint32_t srcRowBytes = srcFrameP->frameRowBytes;
    uint32_t dstRowBytes = dstFrameP->frameRowBytes;
    int32_t srcBaseOffset;
    int numPixelsPerRow,numRowsToCopy;

    SW_ASSERT(srcFrameP->framePort != NULL , 1178);
    SW_ASSERT(srcFrameP->maskPort != NULL , 1179);
    SW_ASSERT(dstFrameP->framePort != NULL , 1180);
    SW_ASSERT(srcFrameP->isFrameLocked && dstFrameP->isFrameLocked , 1181);
    SW_ASSERT(dstFrameP->frameDepth >= 8 , 1182);
    SW_ASSERT(srcFrameP->frameDepth == dstFrameP->frameDepth , 1183);

    BP_CLIP_RECT(frameRectP, srcBlitRect, dstBlitRect);

    numPixelsPerRow = dstBlitRect.right - dstBlitRect.left;
    numRowsToCopy = dstBlitRect.bottom - dstBlitRect.top;

    if (dstFrameP->interlacingIsOn) {
        if (((dstBlitRect.top - frameRectP->top) & 1) == dstFrameP->skipOddLines) {
            srcBlitRect.top++;
            dstBlitRect.top++;
            numRowsToCopy--;
        }

        numRowsToCopy = (numRowsToCopy >> 1) + (numRowsToCopy & 1);

        srcRowBytes += srcRowBytes;
        dstRowBytes += dstRowBytes;
    }

    if (numPixelsPerRow <= 0)
        return;
    if (numRowsToCopy <= 0)
        return;

    if (gSWCurrentSpriteBeingDrawn->flippedVertical) {
        srcBlitRect.top = (srcRect->bottom-1) + (srcRect->top - srcBlitRect.top);

        srcRowBytes = -srcRowBytes;
    }

    if (gSWCurrentSpriteBeingDrawn->flippedHorizontal) {
        srcBlitRect.left = srcRect->left + (srcRect->right - srcBlitRect.right);

        srcBaseOffset =
            SW_ROWBYTES(srcFrameP, srcBlitRect.top) +
            SW_PIXELBYTES(srcFrameP, srcBlitRect.left);

        if (dstFrameP->frameDepth == 8) {
            BlitPixieFlipMask8Bit(
                (UInt8 *) (srcFrameP->frameBaseAddr + srcBaseOffset),
                SW_PIXELPTR8(dstFrameP, dstBlitRect.left, dstBlitRect.top),
                (UInt8 *) (srcFrameP->maskBaseAddr + srcBaseOffset),
                srcRowBytes,
                dstRowBytes,
                numPixelsPerRow,
                numRowsToCopy);
        } else if (dstFrameP->frameDepth == 16) {
            BlitPixieFlipMask16Bit(
                (UInt16 *) (srcFrameP->frameBaseAddr + srcBaseOffset),
                SW_PIXELPTR16(dstFrameP, dstBlitRect.left, dstBlitRect.top),
                (UInt16 *) (srcFrameP->maskBaseAddr + srcBaseOffset),
                srcRowBytes,
                dstRowBytes,
                numPixelsPerRow,
                numRowsToCopy);
        } else {
            BlitPixieFlipMask32Bit(
                (UInt32 *) (srcFrameP->frameBaseAddr + srcBaseOffset),
                SW_PIXELPTR32(dstFrameP, dstBlitRect.left, dstBlitRect.top),
                (UInt32 *) (srcFrameP->maskBaseAddr + srcBaseOffset),
                srcRowBytes,
                dstRowBytes,
                numPixelsPerRow,
                numRowsToCopy);
        }
    } else {
        srcBaseOffset =
            SW_ROWBYTES(srcFrameP, srcBlitRect.top) +
            SW_PIXELBYTES(srcFrameP, srcBlitRect.left);

        BlitPixieMask(
            (UInt8 *) (srcFrameP->frameBaseAddr + srcBaseOffset),
            (UInt8 *) SW_PIXELPTR(dstFrameP, dstBlitRect.left, dstBlitRect.top),
            (UInt8 *) (srcFrameP->maskBaseAddr + srcBaseOffset),
            srcRowBytes,
            dstRowBytes,
            numPixelsPerRow, /* BUG: a width in bytes is meant */
            numRowsToCopy);
    }
}

// MAC: _BlitPixieFlipMaskCollisionProc i386 0x000bcd33 ppc 0x000c87a4
SW_FUNC Boolean BlitPixieFlipMaskCollisionProc(
    SpritePtr srcSpriteP,
    SpritePtr dstSpriteP,
    Rect* srcRect,
    Rect* dstRect)
{
    uint32_t srcBaseOffset,
                    dstBaseOffset;
    unsigned char* srcPixelPtr;
    unsigned char* dstPixelPtr;
    FramePtr srcFrameP = srcSpriteP->curFrameP;
    FramePtr dstFrameP = dstSpriteP->curFrameP;
    uint32_t srcRowBytes = srcFrameP->frameRowBytes;
    uint32_t dstRowBytes = dstFrameP->frameRowBytes;
    short numBytesPerRow;
    short numRows;
    Boolean collision;

    SW_ASSERT(dstFrameP->frameDepth >= 8 , 1309);
    SW_ASSERT(srcFrameP->frameDepth == dstFrameP->frameDepth , 1310);

    SW_ASSERT(srcRect->right > srcRect->left && srcRect->bottom > srcRect->top , 1312);
    SW_ASSERT(dstRect->right > dstRect->left && dstRect->bottom > dstRect->top , 1313);

    SW_ASSERT(srcRect->right - srcRect->left == dstRect->right - dstRect->left , 1315);
    SW_ASSERT(srcRect->bottom - srcRect->top == dstRect->bottom - dstRect->top , 1316);

    srcBaseOffset = SW_ROWBYTES(srcFrameP, srcRect->top) + SW_PIXELBYTES(srcFrameP, srcRect->left);

    dstBaseOffset = SW_ROWBYTES(dstFrameP, dstRect->top) + SW_PIXELBYTES(dstFrameP, dstRect->left);

    srcPixelPtr = (unsigned char*) (srcFrameP->maskBaseAddr + srcBaseOffset);
    dstPixelPtr = (unsigned char*) (dstFrameP->maskBaseAddr + dstBaseOffset);

    numBytesPerRow = SW_PIXELBYTES(dstFrameP, (dstRect->right - dstRect->left));

    numRows = (dstRect->bottom - dstRect->top);

    if (srcSpriteP->flippedVertical) {
        srcPixelPtr += (numRows-1) * srcRowBytes;
        srcRowBytes = -srcRowBytes;
    } else if (dstSpriteP->flippedVertical) {
        dstPixelPtr += (numRows-1) * dstRowBytes;
        dstRowBytes = -dstRowBytes;
    }

    if (srcSpriteP->flippedHorizontal && !dstSpriteP->flippedHorizontal) {
        collision = BlitPixieFlipMaskCollision(
                    dstPixelPtr,
                    srcPixelPtr,
                    dstRowBytes,
                    srcRowBytes,
                    numBytesPerRow,
                    numRows);
    } else if (dstSpriteP->flippedHorizontal && !srcSpriteP->flippedHorizontal) {
        collision = BlitPixieFlipMaskCollision(
                    srcPixelPtr,
                    dstPixelPtr,
                    srcRowBytes,
                    dstRowBytes,
                    numBytesPerRow,
                    numRows);
    } else {
        collision = BlitPixieMaskCollision(
                    srcPixelPtr,
                    dstPixelPtr,
                    srcRowBytes,
                    dstRowBytes,
                    numBytesPerRow,
                    numRows);
    }

    return collision;
}

// MAC: _BlitPixieFlipMaskColorDrawProc i386 0x000bd03b ppc 0x000c8a50
SW_FUNC void BlitPixieFlipMaskColorDrawProc(
    FramePtr srcFrameP,
    FramePtr dstFrameP,
    Rect* srcRect,
    Rect* dstRect)
{
    RectPtr frameRectP = &dstFrameP->frameRect;
    Rect srcBlitRect = *srcRect;
    Rect dstBlitRect = *dstRect;
    uint32_t srcRowBytes = srcFrameP->frameRowBytes;
    uint32_t dstRowBytes = dstFrameP->frameRowBytes;
    int32_t srcBaseOffset;
    int numPixelsPerRow,numRowsToCopy;
    uint32_t color;

    SW_ASSERT(srcFrameP->framePort != NULL , 1401);
    SW_ASSERT(srcFrameP->maskPort != NULL , 1402);
    SW_ASSERT(dstFrameP->framePort != NULL , 1403);
    SW_ASSERT(srcFrameP->isFrameLocked && dstFrameP->isFrameLocked , 1404);
    SW_ASSERT(dstFrameP->frameDepth >= 8 , 1405);
    SW_ASSERT(srcFrameP->frameDepth == dstFrameP->frameDepth , 1406);

    if (dstFrameP->frameDepth < 8)
        return;

    BP_CLIP_RECT(frameRectP, srcBlitRect, dstBlitRect);

    numPixelsPerRow = dstBlitRect.right - dstBlitRect.left;
    numRowsToCopy = dstBlitRect.bottom - dstBlitRect.top;

    if (dstFrameP->interlacingIsOn) {
        if (((dstBlitRect.top - frameRectP->top) & 1) == dstFrameP->skipOddLines) {
            srcBlitRect.top++;
            dstBlitRect.top++;
            numRowsToCopy--;
        }

        numRowsToCopy = (numRowsToCopy >> 1) + (numRowsToCopy & 1);

        srcRowBytes += srcRowBytes;
        dstRowBytes += dstRowBytes;
    }

    if (numPixelsPerRow <= 0)
        return;
    if (numRowsToCopy <= 0)
        return;

    color = gSWCurrentSpriteBeingDrawn->colorValue;

    if (gSWCurrentSpriteBeingDrawn->flippedVertical) {
        srcBlitRect.top = (srcRect->bottom-1) + (srcRect->top - srcBlitRect.top);

        srcRowBytes = -srcRowBytes;
    }

    if (gSWCurrentSpriteBeingDrawn->flippedHorizontal) {
        srcBlitRect.left = srcRect->left + (srcRect->right - srcBlitRect.right);

        srcBaseOffset =
            SW_ROWBYTES(srcFrameP, srcBlitRect.top) +
            SW_PIXELBYTES(srcFrameP, srcBlitRect.left);

        BlitPixieFlipMaskColor(
            color,
            (UInt8 *) SW_PIXELPTR(dstFrameP, dstBlitRect.left, dstBlitRect.top),
            (UInt8 *) (srcFrameP->maskBaseAddr + srcBaseOffset),
            srcRowBytes,
            dstRowBytes,
            SW_PIXELBYTES(dstFrameP, numPixelsPerRow),
            numRowsToCopy);
    } else {
        srcBaseOffset =
            SW_ROWBYTES(srcFrameP, srcBlitRect.top) +
            SW_PIXELBYTES(srcFrameP, srcBlitRect.left);

        BlitPixieMaskColor(
            color,
            (UInt8 *) SW_PIXELPTR(dstFrameP, dstBlitRect.left, dstBlitRect.top),
            (UInt8 *) (srcFrameP->maskBaseAddr + srcBaseOffset),
            srcRowBytes,
            dstRowBytes,
            SW_PIXELBYTES(dstFrameP, numPixelsPerRow),
            numRowsToCopy);
    }
}

// MAC: _BlitPixieCompiledSpriteDrawProc i386 0x000bd444 ppc 0x000c8dd4
SW_FUNC void BlitPixieCompiledSpriteDrawProc(
    FramePtr srcFrameP,
    FramePtr dstFrameP,
    Rect *srcRect,
    Rect *dstRect)
{
#if SW_68K
    RectPtr frameRectP = &dstFrameP->frameRect;
    Rect srcBlitRect = *srcRect;
    Rect dstBlitRect = *dstRect;

    SW_ASSERT(srcFrameP->isFrameLocked && dstFrameP->isFrameLocked, 1511);
    SW_ASSERT(dstFrameP->frameDepth >= 8, 1512);
    SW_ASSERT(srcFrameP->frameDepth == dstFrameP->frameDepth, 1513);

    BP_CLIP_RECT(frameRectP, srcBlitRect, dstBlitRect);

    if (dstBlitRect.bottom <= dstBlitRect.top)
        return;
    if (dstBlitRect.right <= dstBlitRect.left)
        return;

    START_32_BIT_MODE

    if (BP_EQUAL_RECT(srcBlitRect, srcFrameP->frameRect)) {
        BlitFuncPtr blitter = (BlitFuncPtr) srcFrameP->frameBlitterP;

        SW_ASSERT(blitter != NULL, 1536);

        (*blitter)(
            srcFrameP->frameRowBytes,
            dstFrameP->frameRowBytes,
            SW_PIXELPTR(srcFrameP, srcBlitRect.left, srcBlitRect.top),
            SW_PIXELPTR(dstFrameP, dstBlitRect.left, dstBlitRect.top));
    } else {
        int32_t srcBaseOffset;
        int numPixelsPerRow, numRowsToCopy;

        srcBaseOffset = SW_ROWBYTES(srcFrameP, srcBlitRect.top) +
                        SW_PIXELBYTES(srcFrameP, srcBlitRect.left);

        numPixelsPerRow = dstBlitRect.right - dstBlitRect.left;
        numRowsToCopy = dstBlitRect.bottom - dstBlitRect.top;

        SW_ASSERT(srcFrameP->maskBaseAddr != NULL, 1555);

        BlitPixieMask(
            (UInt8 *) (srcFrameP->frameBaseAddr + srcBaseOffset),
            (UInt8 *) SW_PIXELPTR(dstFrameP, dstBlitRect.left, dstBlitRect.top),
            (UInt8 *) (srcFrameP->maskBaseAddr + srcBaseOffset),
            srcFrameP->frameRowBytes,
            dstFrameP->frameRowBytes,
            SW_PIXELBYTES(dstFrameP, numPixelsPerRow),
            numRowsToCopy);
    }

    END_32_BIT_MODE
#else
    SW_ASSERT(SW_68K, 1505);
#endif
}

// MAC: _BlitPixieAllBitRectDrawProc i386 0x000bd45b ppc 0x000c8de4
SW_FUNC void BlitPixieAllBitRectDrawProc(
    FramePtr srcFrameP,
    FramePtr dstFrameP,
    Rect* srcRect,
    Rect* dstRect)
{
#if SW_68K
    Rect srcBlitRect = *srcRect;
    Rect dstBlitRect = *dstRect;
    RectPtr frameRect = &dstFrameP->frameRect;
    Boolean interlaced = dstFrameP->interlacingIsOn;
    uint32_t numBytesPerRow;
    uint32_t numRowsToCopy;
    uint32_t srcOffset;
    uint32_t dstOffset;
    short b1, b2;
    short pixelSize;
    short srcBitOffset, dstBitOffset, remainBits;

    SW_ASSERT(srcFrameP->isFrameLocked && dstFrameP->isFrameLocked, 1601);
    SW_ASSERT(srcFrameP->frameDepth == dstFrameP->frameDepth, 1602);

    BP_CLIP_RECT(frameRect, srcBlitRect, dstBlitRect);

    if (dstBlitRect.bottom <= dstBlitRect.top)
        return;
    if (dstBlitRect.right <= dstBlitRect.left)
        return;

    pixelSize = dstFrameP->frameDepth;
    switch (pixelSize) {
        case 1: b1 = 5; break;
        case 2: b1 = 4; break;
        case 4: b1 = 3; break;
        case 8: b1 = 2; break;
        case 16: b1 = 1; break;
        case 32: b1 = 0; break;

        default: return;
    }

    b2 = 5 - b1;

    /* calculate any odd (non-byte) number of bits */
    srcBitOffset = ((srcFrameP->worldRectOffset + srcBlitRect.left) << b2) & 31;
    dstBitOffset = ((dstFrameP->worldRectOffset + dstBlitRect.left) << b2) & 31;
    remainBits = ((dstBlitRect.right - dstBlitRect.left) << b2) & 31;

    numBytesPerRow = ((dstBlitRect.right - dstBlitRect.left) >> b1) * sizeof(int32_t);

    numRowsToCopy = dstBlitRect.bottom - dstBlitRect.top;

    srcOffset = srcFrameP->frameRowBytes;
    dstOffset = dstFrameP->frameRowBytes;

    if (interlaced) {
        /* skip first row if it's wrong kind (even/odd) */
        if (((dstBlitRect.top - frameRect->top) & 1) == dstFrameP->skipOddLines) {
            srcBlitRect.top++;
            dstBlitRect.top++;
            numRowsToCopy--;
        }

        numRowsToCopy = (numRowsToCopy >> 1) + (numRowsToCopy & 1);
        if (numRowsToCopy < 1)
            return;

        /* double the row offsets since we're skipping every other line */
        srcOffset += srcOffset;
        dstOffset += dstOffset;
    }

    /* the offsets lead from the end of one row to the beginning of the next */
    srcOffset -= numBytesPerRow;
    dstOffset -= numBytesPerRow;

    START_32_BIT_MODE

    BlitPixieAllBitRect(
        (UInt8 *) (srcFrameP->frameBaseAddr + SW_ROWBYTES(srcFrameP, srcBlitRect.top) + ((srcBlitRect.left >> b1) * sizeof(int32_t))),
        (UInt8 *) (dstFrameP->frameBaseAddr + SW_ROWBYTES(dstFrameP, dstBlitRect.top) + ((dstBlitRect.left >> b1) * sizeof(int32_t))),
        srcOffset,
        dstOffset,
        numBytesPerRow,
        numRowsToCopy,
        srcBitOffset,
        dstBitOffset,
        remainBits);

    END_32_BIT_MODE
#else
    SW_ASSERT(SW_68K, 1587);
#endif
}

// MAC: _BlitPixieAllBitMaskDrawProc i386 0x000bd472 ppc 0x000c8df4
SW_FUNC void BlitPixieAllBitMaskDrawProc(
    FramePtr srcFrameP,
    FramePtr dstFrameP,
    Rect* srcRect,
    Rect* dstRect)
{
#if SW_68K
    Rect srcBlitRect = *srcRect;
    Rect dstBlitRect = *dstRect;
    RectPtr frameRect = &dstFrameP->frameRect;
    Boolean interlaced = dstFrameP->interlacingIsOn;
    uint32_t srcBaseOffset;
    uint32_t numBytesPerRow;
    uint32_t numRowsToCopy;
    uint32_t srcOffset;
    uint32_t dstOffset;
    short pixelSize, b1, b2;
    short srcBitOffset, dstBitOffset, remainBits;

    SW_ASSERT(srcFrameP->isFrameLocked && dstFrameP->isFrameLocked, 1712);
    SW_ASSERT(srcFrameP->maskPort != NULL, 1713);

    BP_CLIP_RECT(frameRect, srcBlitRect, dstBlitRect);

    if (dstBlitRect.bottom <= dstBlitRect.top)
        return;
    if (dstBlitRect.right <= dstBlitRect.left)
        return;

    pixelSize = dstFrameP->frameDepth;
    switch (pixelSize) {
        case 1: b1 = 5; break;
        case 2: b1 = 4; break;
        case 4: b1 = 3; break;
        case 8: b1 = 2; break;
        case 16: b1 = 1; break;
        case 32: b1 = 0; break;

        default: return;
    }
    b2 = 5 - b1;

    /* calculate any odd (non-byte) number of bits */
    srcBitOffset = ((srcFrameP->worldRectOffset + srcBlitRect.left) << b2) & 31;
    dstBitOffset = ((dstFrameP->worldRectOffset + dstBlitRect.left) << b2) & 31;
    remainBits = ((dstBlitRect.right - dstBlitRect.left) << b2) & 31;

    numBytesPerRow = ((dstBlitRect.right - dstBlitRect.left) >> b1) * sizeof(int32_t);

    numRowsToCopy = dstBlitRect.bottom - dstBlitRect.top;

    srcOffset = srcFrameP->frameRowBytes;
    dstOffset = dstFrameP->frameRowBytes;

    if (interlaced) {
        /* skip first row if it's wrong kind (even/odd) */
        if (((dstBlitRect.top - frameRect->top) & 1) == dstFrameP->skipOddLines) {
            srcBlitRect.top++;
            dstBlitRect.top++;
            numRowsToCopy--;
        }

        numRowsToCopy = (numRowsToCopy >> 1) + (numRowsToCopy & 1);
        if (numRowsToCopy < 1)
            return;

        /* double the row offsets since we're skipping every other line */
        srcOffset += srcOffset;
        dstOffset += dstOffset;
    }

    /* the offsets lead from the end of one row to the beginning of the next */
    srcOffset -= numBytesPerRow;
    dstOffset -= numBytesPerRow;

    START_32_BIT_MODE

    srcBaseOffset = SW_ROWBYTES(srcFrameP, srcBlitRect.top) + ((srcBlitRect.left >> b1) * sizeof(int32_t));

    BlitPixieAllBitMask(
        (UInt8 *) (srcFrameP->frameBaseAddr + srcBaseOffset),
        (UInt8 *) (dstFrameP->frameBaseAddr + SW_ROWBYTES(dstFrameP, dstBlitRect.top) + ((dstBlitRect.left >> b1) * sizeof(int32_t))),
        (UInt8 *) (srcFrameP->maskBaseAddr + srcBaseOffset),
        srcOffset,
        dstOffset,
        numBytesPerRow,
        numRowsToCopy,
        srcBitOffset,
        dstBitOffset,
        remainBits);

    END_32_BIT_MODE
#else
    SW_ASSERT(SW_68K, 1698);
#endif
}

// MAC: _BlitPixieAllBitPartialMaskDrawProc i386 0x000bd489 ppc 0x000c8e04
SW_FUNC void BlitPixieAllBitPartialMaskDrawProc(
    FramePtr srcFrameP,
    FramePtr dstFrameP,
    Rect* srcRect,
    Rect* dstRect)
{
#if SW_68K
    Rect srcBlitRect = *srcRect;
    Rect dstBlitRect = *dstRect;
    RectPtr frameRect = &dstFrameP->frameRect;
    Boolean interlaced = dstFrameP->interlacingIsOn;
    uint32_t srcBaseOffset;
    uint32_t numBytesPerRow;
    uint32_t numRowsToCopy;
    uint32_t srcOffset;
    uint32_t dstOffset;
    short pixelSize, b1, b2;
    short srcBitOffset, dstBitOffset, remainBits;

    SW_ASSERT(srcFrameP->isFrameLocked && dstFrameP->isFrameLocked, 1825);
    SW_ASSERT(srcFrameP->maskPort != NULL, 1826);

    BP_CLIP_RECT(frameRect, srcBlitRect, dstBlitRect);

    if (dstBlitRect.bottom <= dstBlitRect.top)
        return;
    if (dstBlitRect.right <= dstBlitRect.left)
        return;

    pixelSize = dstFrameP->frameDepth;
    switch (pixelSize) {
        case 1: b1 = 5; break;
        case 2: b1 = 4; break;
        case 4: b1 = 3; break;
        case 8: b1 = 2; break;
        case 16: b1 = 1; break;
        case 32: b1 = 0; break;

        default: return;
    }
    b2 = 5 - b1;

    /* calculate any odd (non-byte) number of bits */
    srcBitOffset = ((srcFrameP->worldRectOffset + srcBlitRect.left) << b2) & 31;
    dstBitOffset = ((dstFrameP->worldRectOffset + dstBlitRect.left) << b2) & 31;
    remainBits = ((dstBlitRect.right - dstBlitRect.left) << b2) & 31;

    remainBits = ((dstBlitRect.right - dstBlitRect.left) << b2) & 31;

    numBytesPerRow = ((dstBlitRect.right - dstBlitRect.left) >> b1) * sizeof(int32_t);

    numRowsToCopy = dstBlitRect.bottom - dstBlitRect.top;

    srcOffset = srcFrameP->frameRowBytes;
    dstOffset = dstFrameP->frameRowBytes;

    if (interlaced) {
        /* skip first row if it's wrong kind (even/odd) */
        if (((dstBlitRect.top - frameRect->top) & 1) == dstFrameP->skipOddLines) {
            srcBlitRect.top++;
            dstBlitRect.top++;
            numRowsToCopy--;
        }

        numRowsToCopy = (numRowsToCopy >> 1) + (numRowsToCopy & 1);
        if (numRowsToCopy < 1)
            return;

        /* double the row offsets since we're interlaced */
        srcOffset += srcOffset;
        dstOffset += dstOffset;
    }

    /* the offsets lead from the end of one row to the beginning of the next */
    srcOffset -= numBytesPerRow;
    dstOffset -= numBytesPerRow;

    START_32_BIT_MODE

    srcBaseOffset = SW_ROWBYTES(srcFrameP, srcBlitRect.top) + ((srcBlitRect.left >> b1) * sizeof(int32_t));

    BlitPixieAllBitPartialMask(
        (UInt8 *) (srcFrameP->frameBaseAddr + srcBaseOffset),
        (UInt8 *) (dstFrameP->frameBaseAddr + SW_ROWBYTES(dstFrameP, dstBlitRect.top) + ((dstBlitRect.left >> b1) * sizeof(int32_t))),
        (UInt8 *) (srcFrameP->maskBaseAddr + srcBaseOffset),
        srcOffset,
        dstOffset,
        numBytesPerRow,
        numRowsToCopy,
        srcBitOffset,
        dstBitOffset,
        remainBits);

    END_32_BIT_MODE
#else
    SW_ASSERT(SW_68K, 1811);
#endif
}
#endif

// FUNCTION: EVNOVA 0x004719d0
// MAC: _SWGetValueFromColor i386 0x000bd4a0 ppc 0x000c8e14
SW_FUNC uint32_t SWGetValueFromColor(FramePtr dstFrameP, RGBColor *color)
{
    CGrafPtr saveGWorld;
    GDHandle saveGDevice;
    uint32_t pixelValue;

    SW_ASSERT(dstFrameP != NULL, SW_LINES(1929, 1927));
    SW_ASSERT(dstFrameP->framePort != NULL, SW_LINES(1930, 1928));

#if TARGET_OS_MAC
    GetGWorld(&saveGWorld, &saveGDevice);
    SW_SET_GWORLD(dstFrameP->framePort, dstFrameP->frameDevice);
#else
#if NOVA_VER > 10006
    GetPort(&saveGWorld);
    saveGDevice = GetGWorldDevice(saveGWorld);
    SetPort(dstFrameP->framePort);
#endif
#endif

    pixelValue = Color2Index(color);

    if (dstFrameP->frameDepth < 16)
        pixelValue |= pixelValue << 8;
    if (dstFrameP->frameDepth < 32)
        pixelValue |= pixelValue << 16;

#if TARGET_OS_MAC
    SW_SET_GWORLD(saveGWorld, saveGDevice);
#elif NOVA_VER > 10006
    SetPort(saveGWorld);
#endif
    return pixelValue;
}

#if TARGET_OS_MAC
// MAC: _SWGetColorFromValue i386 0x000bd5ce ppc 0x000c8f14
SW_FUNC void SWGetColorFromValue(FramePtr dstFrameP, RGBColor *color, uint32_t pixelValue)
{
    GWorldPtr saveGWorld;
    GDHandle saveGDevice;

    SW_ASSERT(dstFrameP != NULL, 1965);
    SW_ASSERT(dstFrameP->framePort != NULL, 1966);

    GetGWorld(&saveGWorld, &saveGDevice);
    SW_SET_GWORLD(dstFrameP->framePort, dstFrameP->frameDevice);

    if (dstFrameP->frameDepth < 32)
        pixelValue &= (1L << dstFrameP->frameDepth) - 1L;

    Index2Color(pixelValue, color);

    SW_SET_GWORLD(saveGWorld, saveGDevice);
}

// MAC: _SWSetPixel i386 0x000bd6cc ppc 0x000c9010
SW_FUNC void SWSetPixel(FramePtr dstFrameP, short x, short y, uint32_t color)
{
    SW_ASSERT(dstFrameP->isFrameLocked , 1998);
    SW_ASSERT(x >= dstFrameP->frameRect.left && x < dstFrameP->frameRect.right , 1999);
    SW_ASSERT(y >= dstFrameP->frameRect.top && y < dstFrameP->frameRect.bottom , 2000);

    switch (dstFrameP->frameDepth) {
        case 1 :
            if (color)
                SW_BITSET(dstFrameP->frameBaseAddr + SW_ROWBYTES(dstFrameP, y), x);
            else
                SW_BITCLR(dstFrameP->frameBaseAddr + SW_ROWBYTES(dstFrameP, y), x);
            break;
        case 4 :
            SW_NIBBLESET(dstFrameP->frameBaseAddr + SW_ROWBYTES(dstFrameP, y), x, color);
            break;
        case 8 :
            *SW_PIXELPTR8(dstFrameP, x, y) = color;
            break;
        case 16 :
            *SW_PIXELPTR16(dstFrameP, x, y) = color;
            break;
        case 32 :
            *SW_PIXELPTR32(dstFrameP, x, y) = color;
            break;
        default: {
                RGBColor rgb;
                GWorldPtr saveGWorld;
                GDHandle saveGDevice;

                GetGWorld(&saveGWorld, &saveGDevice);
                SW_SET_GWORLD(dstFrameP->framePort, dstFrameP->frameDevice);
                Index2Color(color, &rgb);
                SetCPixel(x, y, &rgb);
                SW_SET_GWORLD(saveGWorld, saveGDevice);
            }
            break;
    }
}

// MAC: _SWGetPixel i386 0x000bd94e ppc 0x000c9340
SW_FUNC uint32_t SWGetPixel(FramePtr srcFrameP, short x, short y)
{
    uint32_t val;

    SW_ASSERT(srcFrameP->isFrameLocked , 2061);
    SW_ASSERT(x >= srcFrameP->frameRect.left && x < srcFrameP->frameRect.right , 2062);
    SW_ASSERT(y >= srcFrameP->frameRect.top && y < srcFrameP->frameRect.bottom , 2063);

    switch (srcFrameP->frameDepth) {
        case 1 :
            /* BUG: no case has its break: every depth ends in the default */
            val = SW_BITTST(srcFrameP->frameBaseAddr + SW_ROWBYTES(srcFrameP, y), x);
        case 4 :
            val = SW_NIBBLEGET(srcFrameP->frameBaseAddr + SW_ROWBYTES(srcFrameP, y), x);
        case 8 :
            val = *SW_PIXELPTR8(srcFrameP, x, y);
        case 16 :
            val = *SW_PIXELPTR16(srcFrameP, x, y);
        case 32 :
            val = *SW_PIXELPTR32(srcFrameP, x, y);
        default: {
                RGBColor rgb;
                GWorldPtr saveGWorld;
                GDHandle saveGDevice;

                GetGWorld(&saveGWorld, &saveGDevice);
                SW_SET_GWORLD(srcFrameP->framePort, srcFrameP->frameDevice);
                GetCPixel(x, y, &rgb);
                val = Color2Index(&rgb);
                SW_SET_GWORLD(saveGWorld, saveGDevice);
            }
    }

    return val;
}

// MAC: _SWAnimateStarField i386 0x000bdac9 ppc 0x000c9474
SW_FUNC void SWAnimateStarField(
    SpriteWorldPtr spriteWorldP,
    StarArray *starArray,
    short numStars,
    uint32_t backColor)
{
    short curStar;
    short horizOffset, vertOffset;
    FramePtr windFrameP = spriteWorldP->windowFrameP;
    FramePtr workFrameP = spriteWorldP->workFrameP;
    StarArrayPtr curStarP;
    int x, y;

    SW_ASSERT(windFrameP->isFrameLocked && workFrameP->isFrameLocked, 2123);
    SW_ASSERT(spriteWorldP->pixelDepth >= 8, 2124);

    horizOffset = windFrameP->frameRect.left;
    vertOffset = windFrameP->frameRect.top;

    curStarP = starArray;

    switch (spriteWorldP->pixelDepth) {
        case 8 :
            for (curStar = 0; curStar < numStars; curStar++, curStarP++) {
                if (curStarP->needsToBeErased) {
                    x = curStarP->oldHorizLoc;
                    y = curStarP->oldVertLoc;
                    *SW_PIXELPTR8(windFrameP, x, y) = backColor;
                }

                if (curStarP->isOn) {
                    x = curStarP->horizLoc;
                    y = curStarP->vertLoc;

                    if (*SW_PIXELPTR8(workFrameP, x, y) == backColor) {
                        *SW_PIXELPTR8(windFrameP, x, y) = curStarP->color;

                        curStarP->needsToBeErased = true;
                    } else {
                        curStarP->needsToBeErased = false;
                    }
                } else {
                    curStarP->needsToBeErased = false;
                }
            }
            break;
        case 16:
            for (curStar = 0; curStar < numStars; curStar++, curStarP++) {
                if (curStarP->needsToBeErased) {
                    x = curStarP->oldHorizLoc;
                    y = curStarP->oldVertLoc;
                    *SW_PIXELPTR16(windFrameP, x, y) = backColor;
                }

                if (curStarP->isOn) {
                    x = curStarP->horizLoc;
                    y = curStarP->vertLoc;

                    if (*SW_PIXELPTR16(workFrameP, x, y) == backColor) {
                        *SW_PIXELPTR16(windFrameP, x, y) = curStarP->color;

                        curStarP->needsToBeErased = true;
                    } else {
                        curStarP->needsToBeErased = false;
                    }
                } else {
                    curStarP->needsToBeErased = false;
                }
            }
            break;
        case 32:
            for (curStar = 0; curStar < numStars; curStar++, curStarP++) {
                if (curStarP->needsToBeErased) {
                    x = curStarP->oldHorizLoc;
                    y = curStarP->oldVertLoc;
                    *SW_PIXELPTR32(windFrameP, x, y) = backColor;
                }

                if (curStarP->isOn) {
                    x = curStarP->horizLoc;
                    y = curStarP->vertLoc;

                    if (*SW_PIXELPTR32(workFrameP, x, y) == backColor) {
                        *SW_PIXELPTR32(windFrameP, x, y) = curStarP->color;

                        curStarP->needsToBeErased = true;
                    } else {
                        curStarP->needsToBeErased = false;
                    }
                } else {
                    curStarP->needsToBeErased = false;
                }
            }
            break;
    }
}
#endif
