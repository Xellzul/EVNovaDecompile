/* SpriteWorld's BlitPixieInterface.c: the drawing functions a sprite can have */
#include "macport.h"
#include "shipobj.h"
#include "spriteworld.h"

Boolean gSWmmuMode;

#define SW_FILE "BlitPixieInterface.c"

// FUNCTION: EVNOVA 0x004703e0
void BlitPixieRectDrawProc(FramePtr srcFrameP, FramePtr dstFrameP,
                           Rect *srcRect, Rect *dstRect)
{
    Rect *frameRectP = &dstFrameP->frameRect;
    Rect srcBlitRect = *srcRect;
    Rect dstBlitRect = *dstRect;
    int32_t srcRowBytes = srcFrameP->frameRowBytes;
    int32_t dstRowBytes = dstFrameP->frameRowBytes;
    int numPixelsPerRow, numRowsToCopy;

    SW_ASSERT(srcFrameP->framePort != NULL, 155);
    SW_ASSERT(dstFrameP->framePort != NULL, 156);
    SW_ASSERT(srcFrameP->isFrameLocked && dstFrameP->isFrameLocked, 157);
    SW_ASSERT(dstFrameP->frameDepth >= 8, 158);
    SW_ASSERT(srcFrameP->frameDepth == dstFrameP->frameDepth, 159);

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

    BlitPixieRect(
        (unsigned char *)SW_PIXELPTR(srcFrameP, srcBlitRect.left, srcBlitRect.top),
        (unsigned char *)SW_PIXELPTR(dstFrameP, dstBlitRect.left, dstBlitRect.top),
        srcRowBytes,
        dstRowBytes,
        SW_PIXELBYTES(dstFrameP, numPixelsPerRow),
        numRowsToCopy);

}

// FUNCTION: EVNOVA 0x00470680
void BlitPixieFloatingRectDrawProc(FramePtr srcFrameP, FramePtr dstFrameP,
                                   Rect *srcRect, Rect *dstRect, short level,
                                   int32_t backgroundValue)
{
    Rect *frameRectP = &dstFrameP->frameRect;
    Rect srcBlitRect = *srcRect;
    Rect dstBlitRect = *dstRect;
    int32_t srcRowBytes = srcFrameP->frameRowBytes;
    int32_t dstRowBytes = dstFrameP->frameRowBytes;
    int numPixelsPerRow, numRowsToCopy;

    SW_ASSERT(srcFrameP->framePort != NULL, 222);
    SW_ASSERT(dstFrameP->framePort != NULL, 223);
    SW_ASSERT(srcFrameP->isFrameLocked && dstFrameP->isFrameLocked, 224);
    SW_ASSERT(dstFrameP->frameDepth >= 8, 225);
    SW_ASSERT(srcFrameP->frameDepth == dstFrameP->frameDepth, 226);

    BP_CLIP_RECT(frameRectP, srcBlitRect, dstBlitRect);

    numPixelsPerRow = dstBlitRect.right - dstBlitRect.left;
    numRowsToCopy = dstBlitRect.bottom - dstBlitRect.top;

    if (numPixelsPerRow <= 0)
        return;
    if (numRowsToCopy <= 0)
        return;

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

}

// FUNCTION: EVNOVA 0x00470960
void BlitPixieMaskDrawProc(FramePtr srcFrameP, FramePtr dstFrameP,
                           Rect *srcRect, Rect *dstRect)
{
    Rect *frameRectP = &dstFrameP->frameRect;
    Rect srcBlitRect = *srcRect;
    Rect dstBlitRect = *dstRect;
    uint32_t srcRowBytes = srcFrameP->frameRowBytes;
    uint32_t dstRowBytes = dstFrameP->frameRowBytes;
    int32_t srcBaseOffset;
    int numPixelsPerRow, numRowsToCopy;

    SW_ASSERT(srcFrameP->framePort != NULL, 283);
    SW_ASSERT(srcFrameP->maskPort != NULL, 284);
    SW_ASSERT(dstFrameP->framePort != NULL, 285);
    SW_ASSERT(srcFrameP->isFrameLocked && dstFrameP->isFrameLocked, 286);
    SW_ASSERT(dstFrameP->frameDepth >= 8, 287);
    SW_ASSERT(srcFrameP->frameDepth == dstFrameP->frameDepth, 288);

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

    BlitPixieMask(
        (unsigned char *)(srcFrameP->frameBaseAddr + srcBaseOffset),
        (unsigned char *)SW_PIXELPTR(dstFrameP, dstBlitRect.left, dstBlitRect.top),
        (unsigned char *)(srcFrameP->maskBaseAddr + srcBaseOffset),
        srcRowBytes,
        dstRowBytes,
        SW_PIXELBYTES(dstFrameP, numPixelsPerRow),
        numRowsToCopy);

}

// FUNCTION: EVNOVA 0x00470c20
void BlitPixiePartialMaskDrawProc(FramePtr srcFrameP, FramePtr dstFrameP,
                                  Rect *srcRect, Rect *dstRect)
{
    Rect *frameRectP = &dstFrameP->frameRect;
    Rect srcBlitRect = *srcRect;
    Rect dstBlitRect = *dstRect;
    int32_t srcRowBytes = srcFrameP->frameRowBytes;
    int32_t dstRowBytes = dstFrameP->frameRowBytes;
    int32_t srcBaseOffset;
    int numPixelsPerRow, numRowsToCopy;

    SW_ASSERT(srcFrameP->framePort != NULL, 355);
    SW_ASSERT(srcFrameP->maskPort != NULL, 356);
    SW_ASSERT(dstFrameP->framePort != NULL, 357);
    SW_ASSERT(srcFrameP->isFrameLocked && dstFrameP->isFrameLocked, 358);
    SW_ASSERT(dstFrameP->frameDepth >= 8, 359);
    SW_ASSERT(srcFrameP->frameDepth == dstFrameP->frameDepth, 360);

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

    BlitPixiePartialMask(
        (unsigned char *)(srcFrameP->frameBaseAddr + srcBaseOffset),
        (unsigned char *)SW_PIXELPTR(dstFrameP, dstBlitRect.left, dstBlitRect.top),
        (unsigned char *)(srcFrameP->maskBaseAddr + srcBaseOffset),
        srcRowBytes,
        dstRowBytes,
        SW_PIXELBYTES(dstFrameP, numPixelsPerRow),
        numRowsToCopy);

}

// FUNCTION: EVNOVA 0x00470ee0
void BlitPixieRLEDrawProc(FramePtr srcFrameP, FramePtr dstFrameP,
                          Rect *srcRect, Rect *dstRect)
{
    Rect *frameRectP = &dstFrameP->frameRect;
    Rect srcBlitRect = *srcRect;
    Rect dstBlitRect = *dstRect;
    unsigned char *dstPixel;
    uint32_t dstRowBytes;

    SW_ASSERT(srcFrameP->rleTokenStart != NULL, 565);
    SW_ASSERT(dstFrameP->framePort != NULL, 566);
    SW_ASSERT(srcFrameP->isFrameLocked && dstFrameP->isFrameLocked, 567);
    SW_ASSERT(srcFrameP->frameDepth >= 8, 568);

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
            &srcBlitRect);
    } else {
        BlitPixieRLE(
            srcFrameP->rleTokenStart,
            dstPixel,
            dstRowBytes);
    }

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
void BlitPixieRLETranslucentDrawProc(FramePtr srcFrameP, FramePtr dstFrameP,
                                     Rect *srcRect, Rect *dstRect)
{
    Rect *frameRectP = &dstFrameP->frameRect;
    Rect srcBlitRect = *srcRect;
    Rect dstBlitRect = *dstRect;
    unsigned char *dstPixel;
    uint32_t dstRowBytes;

    SW_ASSERT(srcFrameP->rleTokenStart != NULL, 640);
    SW_ASSERT(dstFrameP->framePort != NULL, 641);
    SW_ASSERT(srcFrameP->isFrameLocked && dstFrameP->isFrameLocked, 642);
    SW_ASSERT(srcFrameP->frameDepth >= 8, 643);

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
                        dstPixel, dstRowBytes, &srcBlitRect);
            } else if (gSWCurrentSpriteBeingDrawn->translucency < 32)
                BlitPixieRLETranslucentClipped8(srcFrameP->rleTokenStart,
                        dstPixel, dstRowBytes, &srcBlitRect);
            else if (SW_DRAWS_ADD_OVER(gSWCurrentSpriteBeingDrawn))
                BlitPixieRLEAddOverClipped8(srcFrameP->rleTokenStart,
                        dstPixel, dstRowBytes, &srcBlitRect);
        } else {
            if (SW_HAS_BLEND(gSWCurrentSpriteBeingDrawn)) {
                if (SW_DRAWS_ADD_OVER(gSWCurrentSpriteBeingDrawn))
                    BlitPixieRLEAddOverClipped(srcFrameP->rleTokenStart,
                            dstPixel, dstRowBytes, &srcBlitRect);
                else if (gSWCurrentSpriteBeingDrawn->translucency < 64)
                    BlitPixieRLETranslucentClipped(srcFrameP->rleTokenStart,
                            dstPixel, dstRowBytes, &srcBlitRect);
            } else {
                BlitPixieRLEClipped(srcFrameP->rleTokenStart,
                        dstPixel, dstRowBytes, &srcBlitRect);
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

}

// FUNCTION: EVNOVA 0x00471800
Boolean BlitPixieRLECollisionProc(SpritePtr srcSpriteP, SpritePtr dstSpriteP,
                               Rect *srcRect, Rect *dstRect)
{
    Boolean collision;
    FramePtr srcFrameP = srcSpriteP->curFrameP;
    FramePtr dstFrameP = dstSpriteP->curFrameP;

    SW_ASSERT(srcFrameP->isFrameLocked && dstFrameP->isFrameLocked, 819);
    SW_ASSERT(srcFrameP->rleTokenStart != NULL && dstFrameP->rleTokenStart != NULL, 820);

    SW_ASSERT(srcRect->right - srcRect->left == dstRect->right - dstRect->left, 822);
    SW_ASSERT(srcRect->bottom - srcRect->top == dstRect->bottom - dstRect->top, 823);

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
Boolean BlitPixieRLEPointCollisionProc(SpritePtr srcSpriteP, Point *testPoint,
                                       Rect *destRect)
{
    Rect pixelRect;
    Point pixelPoint;
    FramePtr srcFrameP;
    Boolean collision;

    srcFrameP = srcSpriteP->curFrameP;
    SW_ASSERT(srcFrameP->isFrameLocked, 854);
    SW_ASSERT(srcFrameP->rleTokenStart != NULL, 855);

    pixelRect.left = SW_PIXELBYTES(srcFrameP, destRect->left);
    pixelRect.right = SW_PIXELBYTES(srcFrameP, destRect->right);
    pixelRect.top = destRect->top;
    pixelRect.bottom = destRect->bottom;
    pixelPoint.h = SW_PIXELBYTES(srcFrameP, testPoint->h);
    pixelPoint.v = testPoint->v;

    collision = BlitPixieRLECollisionWithPoint(srcFrameP->rleTokenStart, &pixelPoint, &pixelRect);

    return collision;
}

// FUNCTION: EVNOVA 0x004719d0
uint32_t SWGetValueFromColor(FramePtr dstFrameP, RGBColor *color)
{
    CGrafPtr saveGWorld;
    GDHandle saveGDevice;
    uint32_t pixelValue;

    SW_ASSERT(dstFrameP != NULL, 1929);
    SW_ASSERT(dstFrameP->framePort != NULL, 1930);

    GetPort(&saveGWorld);
    saveGDevice = GetGWorldDevice(saveGWorld);
    SetPort(dstFrameP->framePort);

    pixelValue = Color2Index(color);

    if (dstFrameP->frameDepth < 16)
        pixelValue |= pixelValue << 8;
    if (dstFrameP->frameDepth < 32)
        pixelValue |= pixelValue << 16;

    SetPort(saveGWorld);
    return pixelValue;
}
