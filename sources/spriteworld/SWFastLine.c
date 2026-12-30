#pragma optimization_level 4 /* gcc obeys it: this file is compiled with -O4 */
/* fast lines, clipped or wrapped, and the blitters that draw them */
#define SW_FILE "SWFastLine.c"
#include "spriteworld.h"
#include "swutils.h"
#include "swfastline.h"

// i386 0x000c6c10 ppc 0x000d2efc
void SWDrawLine(
    FramePtr dstFrameP,
    Point srcPoint,
    Point dstPoint,
    Byte color)
{
    Boolean     thereIsALine = true;

    SW_ASSERT(dstFrameP != NULL && dstFrameP->isFrameLocked, 61);
    SW_ASSERT((*GetPortPixMap(dstFrameP->framePort))->pixelSize == 8, 63);

        // Check to see if the line is straight horizontally or vertically
    if (srcPoint.v == dstPoint.v || srcPoint.h == dstPoint.h)
    {
        BlitStraightLine(dstFrameP, srcPoint, dstPoint, color);
    }
    else
    {
            // Clip the line with the frameRect
        thereIsALine = SWClipLineWithRect(&srcPoint, &dstPoint, &dstFrameP->frameRect);

        if (thereIsALine)
            BlitLine(dstFrameP, srcPoint, dstPoint, color);
    }

}

// i386 0x000c70c7 ppc 0x000d3388
void SWCopyLine(
    FramePtr srcFrameP,
    FramePtr dstFrameP,
    Point srcPoint,
    Point dstPoint)
{
    Boolean     thereIsALine = true;

    SW_ASSERT(srcFrameP != NULL && srcFrameP->isFrameLocked, 96);
    SW_ASSERT(dstFrameP != NULL && dstFrameP->isFrameLocked, 97);
    SW_ASSERT((*GetPortPixMap(srcFrameP->framePort))->pixelSize == 8, 99);
    SW_ASSERT((*GetPortPixMap(dstFrameP->framePort))->pixelSize == 8, 101);

        // Check to see if the line is straight horizontally or vertically
    if (srcPoint.v == dstPoint.v || srcPoint.h == dstPoint.h)
    {
        BPCopyStraightLine(srcFrameP, dstFrameP, srcPoint, dstPoint);
    }
    else
    {
            // Clip the line with the dstFrameP->frameRect
        thereIsALine = SWClipLineWithRect(&srcPoint, &dstPoint, &dstFrameP->frameRect);

        if (thereIsALine)
            BPCopyLine(srcFrameP, dstFrameP, srcPoint, dstPoint);
    }

}

// i386 0x000c7211 ppc 0x000d34c4
void SWDrawFrameRect(
    FramePtr dstFrameP,
    Rect *dstRectP,
    Byte color)
{
    Point   srcPoint, dstPoint;
    Rect    destRect = *dstRectP;

    SW_ASSERT(dstFrameP != NULL && dstFrameP->isFrameLocked, 134);
    SW_ASSERT((*GetPortPixMap(dstFrameP->framePort))->pixelSize == 8, 136);

        // Swap things around if they're in the wrong order
    if (destRect.right < destRect.left)
    {
        destRect.right = destRect.left;
        destRect.left = dstRectP->right;
    }

    if (destRect.bottom < destRect.top)
    {
        destRect.bottom = destRect.top;
        destRect.top = dstRectP->bottom;
    }

        // Clip destRect with dstFrameP->frameRect
    if (destRect.top < dstFrameP->frameRect.top)
        destRect.top = dstFrameP->frameRect.top;
    if (destRect.bottom > dstFrameP->frameRect.bottom)
        destRect.bottom = dstFrameP->frameRect.bottom;
    if (destRect.left < dstFrameP->frameRect.left)
        destRect.left = dstFrameP->frameRect.left;
    if (destRect.right > dstFrameP->frameRect.right)
        destRect.right = dstFrameP->frameRect.right;

    if (destRect.right <= destRect.left || destRect.bottom <= destRect.top)
        return;

        // Draw top side
    srcPoint.h = destRect.left;
    srcPoint.v = destRect.top;
    dstPoint.h = destRect.right-1;
    dstPoint.v = destRect.top;
    BlitStraightLine(dstFrameP, srcPoint, dstPoint, color);

        // Draw right side
    srcPoint.h = destRect.right-1;
    dstPoint.v = destRect.bottom-1;
    BlitStraightLine(dstFrameP, srcPoint, dstPoint, color);

        // Draw bottom side
    srcPoint.h = destRect.left;
    srcPoint.v = destRect.bottom-1;
    BlitStraightLine(dstFrameP, srcPoint, dstPoint, color);

        // Draw left side
    srcPoint.v = destRect.top;
    dstPoint.h = destRect.left;
    BlitStraightLine(dstFrameP, srcPoint, dstPoint, color);

}

// i386 0x000c73f3 ppc 0x000d3664
void SWCopyFrameRect(
    FramePtr srcFrameP,
    FramePtr dstFrameP,
    Rect *dstRectP)
{
    Point   srcPoint, dstPoint;
    Rect    destRect = *dstRectP;

    SW_ASSERT(srcFrameP != NULL && srcFrameP->isFrameLocked, 204);
    SW_ASSERT(dstFrameP != NULL && dstFrameP->isFrameLocked, 205);
    SW_ASSERT((*GetPortPixMap(srcFrameP->framePort))->pixelSize == 8, 207);
    SW_ASSERT((*GetPortPixMap(dstFrameP->framePort))->pixelSize == 8, 209);

        // Swap things around if they're in the wrong order
    if (destRect.right < destRect.left)
    {
        destRect.right = destRect.left;
        destRect.left = dstRectP->right;
    }

    if (destRect.bottom < destRect.top)
    {
        destRect.bottom = destRect.top;
        destRect.top = dstRectP->bottom;
    }

        // Clip destRect with dstFrameP->frameRect
    if (destRect.top < dstFrameP->frameRect.top)
        destRect.top = dstFrameP->frameRect.top;
    if (destRect.bottom > dstFrameP->frameRect.bottom)
        destRect.bottom = dstFrameP->frameRect.bottom;
    if (destRect.left < dstFrameP->frameRect.left)
        destRect.left = dstFrameP->frameRect.left;
    if (destRect.right > dstFrameP->frameRect.right)
        destRect.right = dstFrameP->frameRect.right;

    if (destRect.right <= destRect.left || destRect.bottom <= destRect.top)
        return;

        // Draw top side
    srcPoint.h = destRect.left;
    srcPoint.v = destRect.top;
    dstPoint.h = destRect.right-1;
    dstPoint.v = destRect.top;
    BPCopyStraightLine(srcFrameP, dstFrameP, srcPoint, dstPoint);

        // Draw right side
    srcPoint.h = destRect.right-1;
    dstPoint.v = destRect.bottom-1;
    BPCopyStraightLine(srcFrameP, dstFrameP, srcPoint, dstPoint);

        // Draw bottom side
    srcPoint.h = destRect.left;
    srcPoint.v = destRect.bottom-1;
    BPCopyStraightLine(srcFrameP, dstFrameP, srcPoint, dstPoint);

        // Draw left side
    srcPoint.v = destRect.top;
    dstPoint.h = destRect.left;
    BPCopyStraightLine(srcFrameP, dstFrameP, srcPoint, dstPoint);

}

// i386 0x000c7d3f ppc 0x000d3ef8
void SWDrawLineInScrollingWorld(
    SpriteWorldPtr spriteWorldP,
    FramePtr dstFrameP,
    Point srcPoint,
    Point dstPoint,
    Byte color)
{
    Boolean     thereIsALine;
    Rect        frameRect = dstFrameP->frameRect;

    SW_ASSERT(spriteWorldP != NULL, 279);
    SW_ASSERT(dstFrameP != NULL && dstFrameP->isFrameLocked, 280);
    SW_ASSERT((*GetPortPixMap(dstFrameP->framePort))->pixelSize == 8, 281);

        // Check to see if the line is straight horizontally or vertically
    if (srcPoint.v == dstPoint.v || srcPoint.h == dstPoint.h)
    {
        Rect    visScrollRect = spriteWorldP->visScrollRect;

            // Clip the line with the visScrollRect
        if (srcPoint.v < visScrollRect.top)     srcPoint.v = visScrollRect.top;
        if (dstPoint.v < visScrollRect.top)     dstPoint.v = visScrollRect.top;
        if (srcPoint.v >= visScrollRect.bottom) srcPoint.v = visScrollRect.bottom-1;
        if (dstPoint.v >= visScrollRect.bottom) dstPoint.v = visScrollRect.bottom-1;
        if (srcPoint.h < visScrollRect.left)    srcPoint.h = visScrollRect.left;
        if (dstPoint.h < visScrollRect.left)    dstPoint.h = visScrollRect.left;
        if (srcPoint.h >= visScrollRect.right)  srcPoint.h = visScrollRect.right-1;
        if (dstPoint.h >= visScrollRect.right)  dstPoint.h = visScrollRect.right-1;

            // Make the line's points local to the offscreen area
        srcPoint.h -= spriteWorldP->horizScrollRectOffset;
        srcPoint.v -= spriteWorldP->vertScrollRectOffset;
        dstPoint.h -= spriteWorldP->horizScrollRectOffset;
        dstPoint.v -= spriteWorldP->vertScrollRectOffset;

            // Determine whether to call the wrapping or non-wrapping version
        if (srcPoint.h >= frameRect.left && srcPoint.h < frameRect.right &&
            dstPoint.h >= frameRect.left && dstPoint.h < frameRect.right &&
            srcPoint.v >= frameRect.top && srcPoint.v < frameRect.bottom &&
            dstPoint.v >= frameRect.top && dstPoint.v < frameRect.bottom)
        {
                // The line is contained entirely inside the dstFrameP
            BlitStraightLine(dstFrameP, srcPoint, dstPoint, color);
        }
        else
        {
                // The line needs wrapping
            BlitStraightWrappingLine(dstFrameP, srcPoint, dstPoint, color);
        }
    }
    else
    {
            // Clip the line with the visScrollRect
        thereIsALine = SWClipLineWithRect(&srcPoint, &dstPoint, &spriteWorldP->visScrollRect);

            // Make the line's points local to the offscreen area
        srcPoint.h -= spriteWorldP->horizScrollRectOffset;
        srcPoint.v -= spriteWorldP->vertScrollRectOffset;
        dstPoint.h -= spriteWorldP->horizScrollRectOffset;
        dstPoint.v -= spriteWorldP->vertScrollRectOffset;

        if (thereIsALine)
        {
                // Determine whether to call the wrapping or non-wrapping version
            if (srcPoint.h >= frameRect.left && srcPoint.h < frameRect.right &&
                dstPoint.h >= frameRect.left && dstPoint.h < frameRect.right &&
                srcPoint.v >= frameRect.top && srcPoint.v < frameRect.bottom &&
                dstPoint.v >= frameRect.top && dstPoint.v < frameRect.bottom)
            {
                    // The line is contained entirely inside the dstFrameP
                BlitLine(dstFrameP, srcPoint, dstPoint, color);
            }
            else
            {
                    // The line needs wrapping
                BlitWrappingLine(dstFrameP, srcPoint, dstPoint, color);
            }
        }
    }

}

// i386 0x000c88f6 ppc 0x000d49c8
void SWCopyLineInScrollingWorld(
    SpriteWorldPtr spriteWorldP,
    FramePtr srcFrameP,
    FramePtr dstFrameP,
    Point srcPoint,
    Point dstPoint,
    Rect *clipRectP)
{
    Boolean     thereIsALine;
    Rect        frameRect = dstFrameP->frameRect;
    short       vertScrollRectOffset, horizScrollRectOffset;

    SW_ASSERT(spriteWorldP != NULL, 370);
    SW_ASSERT(srcFrameP != NULL && srcFrameP->isFrameLocked, 371);
    SW_ASSERT(dstFrameP != NULL && dstFrameP->isFrameLocked, 372);
    SW_ASSERT((*GetPortPixMap(dstFrameP->framePort))->pixelSize == 8, 373);

        // ClipRectP should be either the visScrollRect or oldVisScrollRect
    vertScrollRectOffset = spriteWorldP->backRect.bottom *
        (clipRectP->top / spriteWorldP->backRect.bottom);

    horizScrollRectOffset = spriteWorldP->backRect.right *
        (clipRectP->left / spriteWorldP->backRect.right);

        // Check to see if the line is straight horizontally or vertically
    if (srcPoint.v == dstPoint.v || srcPoint.h == dstPoint.h)
    {
            // Clip the line with the visScrollRect
        if (srcPoint.v < clipRectP->top)        srcPoint.v = clipRectP->top;
        if (dstPoint.v < clipRectP->top)        dstPoint.v = clipRectP->top;
        if (srcPoint.v >= clipRectP->bottom)    srcPoint.v = clipRectP->bottom-1;
        if (dstPoint.v >= clipRectP->bottom)    dstPoint.v = clipRectP->bottom-1;
        if (srcPoint.h < clipRectP->left)       srcPoint.h = clipRectP->left;
        if (dstPoint.h < clipRectP->left)       dstPoint.h = clipRectP->left;
        if (srcPoint.h >= clipRectP->right)     srcPoint.h = clipRectP->right-1;
        if (dstPoint.h >= clipRectP->right)     dstPoint.h = clipRectP->right-1;

            // Make the line's points local to the offscreen area
        srcPoint.h -= horizScrollRectOffset;
        srcPoint.v -= vertScrollRectOffset;
        dstPoint.h -= horizScrollRectOffset;
        dstPoint.v -= vertScrollRectOffset;

            // Determine whether to call the wrapping or non-wrapping version
        if (srcPoint.h >= frameRect.left && srcPoint.h < frameRect.right &&
            dstPoint.h >= frameRect.left && dstPoint.h < frameRect.right &&
            srcPoint.v >= frameRect.top && srcPoint.v < frameRect.bottom &&
            dstPoint.v >= frameRect.top && dstPoint.v < frameRect.bottom)
        {
                // The line is contained entirely inside the dstFrameP
            BPCopyStraightLine(srcFrameP, dstFrameP, srcPoint, dstPoint);
        }
        else
        {
                // The line needs wrapping
            BPCopyStraightWrappingLine(srcFrameP, dstFrameP, srcPoint, dstPoint);
        }
    }
    else
    {
            // Clip the line with clipRectP (visScrollRect or oldVisScrollRect)
        thereIsALine = SWClipLineWithRect(&srcPoint, &dstPoint, clipRectP);

            // Make the line's points local to the offscreen area
        srcPoint.h -= horizScrollRectOffset;
        srcPoint.v -= vertScrollRectOffset;
        dstPoint.h -= horizScrollRectOffset;
        dstPoint.v -= vertScrollRectOffset;

        if (thereIsALine)
        {
                // Determine whether to call the wrapping or non-wrapping version
            if (srcPoint.h >= frameRect.left && srcPoint.h < frameRect.right &&
                dstPoint.h >= frameRect.left && dstPoint.h < frameRect.right &&
                srcPoint.v >= frameRect.top && srcPoint.v < frameRect.bottom &&
                dstPoint.v >= frameRect.top && dstPoint.v < frameRect.bottom)
            {
                    // The line is contained entirely inside the frameRect
                BPCopyLine(srcFrameP, dstFrameP, srcPoint, dstPoint);
            }
            else
            {
                    // The line needs wrapping
                BPCopyWrappingLine(srcFrameP, dstFrameP, srcPoint, dstPoint);
            }
        }
    }

}

// i386 0x000c8cb9 ppc 0x000d4d44
void SWDrawFrameRectInScrollingWorld(
    SpriteWorldPtr spriteWorldP,
    FramePtr dstFrameP,
    Rect *dstRectP,
    Byte color)
{
    Point           srcPoint, dstPoint;
    Rect            destRect = *dstRectP;
    Rect            frameRect = dstFrameP->frameRect;
    Boolean         leftClipped, topClipped, rightClipped, bottomClipped;
    BlitLineProcPtr lineProcPtr;

    SW_ASSERT(spriteWorldP != NULL, 468);
    SW_ASSERT(dstFrameP != NULL && dstFrameP->isFrameLocked, 469);
    SW_ASSERT((*GetPortPixMap(dstFrameP->framePort))->pixelSize == 8, 470);

    leftClipped = topClipped = rightClipped = bottomClipped = false;

        // Clip destRect with spriteWorldP->visScrollRect
    if (destRect.top < spriteWorldP->visScrollRect.top)
    {
        destRect.top = spriteWorldP->visScrollRect.top;
        topClipped = true;
    }
    if (destRect.bottom > spriteWorldP->visScrollRect.bottom)
    {
        destRect.bottom = spriteWorldP->visScrollRect.bottom;
        bottomClipped = true;
    }
    if (destRect.left < spriteWorldP->visScrollRect.left)
    {
        destRect.left = spriteWorldP->visScrollRect.left;
        leftClipped = true;
    }
    if (destRect.right > spriteWorldP->visScrollRect.right)
    {
        destRect.right = spriteWorldP->visScrollRect.right;
        rightClipped = true;
    }

    if (destRect.right <= destRect.left || destRect.bottom <= destRect.top)
        return;

        // Make the line's points local to the offscreen area
    destRect.left -= spriteWorldP->horizScrollRectOffset;
    destRect.right -= spriteWorldP->horizScrollRectOffset;
    destRect.top -= spriteWorldP->vertScrollRectOffset;
    destRect.bottom -= spriteWorldP->vertScrollRectOffset;

        // Determine whether to call the wrapping or non-wrapping version
    if (destRect.left >= frameRect.left && destRect.left < frameRect.right &&
        destRect.right >= frameRect.left && destRect.right < frameRect.right &&
        destRect.top >= frameRect.top && destRect.top < frameRect.bottom &&
        destRect.bottom >= frameRect.top && destRect.bottom < frameRect.bottom)
    {
        lineProcPtr = BlitLine;  // The line is contained entirely inside the frameRect
    }
    else
    {
        lineProcPtr = BlitWrappingLine; // The line needs wrapping
    }

        // Draw top side
    srcPoint.h = destRect.left;
    srcPoint.v = destRect.top;
    dstPoint.h = destRect.right-1;
    dstPoint.v = destRect.top;
    if (!topClipped)
        (*lineProcPtr)(dstFrameP, srcPoint, dstPoint, color);

        // Draw right side
    srcPoint.h = destRect.right-1;
    dstPoint.v = destRect.bottom-1;
    if (!rightClipped)
        (*lineProcPtr)(dstFrameP, srcPoint, dstPoint, color);

        // Draw bottom side
    srcPoint.h = destRect.left;
    srcPoint.v = destRect.bottom-1;
    if (!bottomClipped)
        (*lineProcPtr)(dstFrameP, srcPoint, dstPoint, color);

        // Draw left side
    srcPoint.v = destRect.top;
    dstPoint.h = destRect.left;
    if (!leftClipped)
        (*lineProcPtr)(dstFrameP, srcPoint, dstPoint, color);

}

// i386 0x000c8f87 ppc 0x000d4fe4
void SWCopyFrameRectInScrollingWorld(
    SpriteWorldPtr spriteWorldP,
    FramePtr srcFrameP,
    FramePtr dstFrameP,
    Rect *dstRectP,
    Rect *clipRectP)
{
    Point           srcPoint, dstPoint;
    Rect            destRect = *dstRectP;
    Rect            frameRect = dstFrameP->frameRect;
    Boolean         leftClipped, topClipped, rightClipped, bottomClipped;
    short           horizScrollRectOffset, vertScrollRectOffset;
    CopyLineProcPtr lineProcPtr;

    SW_ASSERT(spriteWorldP != NULL, 570);
    SW_ASSERT(srcFrameP != NULL && srcFrameP->isFrameLocked, 571);
    SW_ASSERT(dstFrameP != NULL && dstFrameP->isFrameLocked, 572);
    SW_ASSERT((*GetPortPixMap(srcFrameP->framePort))->pixelSize == 8, 573);
    SW_ASSERT((*GetPortPixMap(dstFrameP->framePort))->pixelSize == 8, 574);

        // ClipRectP should be either the visScrollRect or oldVisScrollRect
    vertScrollRectOffset = spriteWorldP->backRect.bottom *
        (clipRectP->top / spriteWorldP->backRect.bottom);

    horizScrollRectOffset = spriteWorldP->backRect.right *
        (clipRectP->left / spriteWorldP->backRect.right);

    leftClipped = topClipped = rightClipped = bottomClipped = false;

        // Clip destRect with spriteWorldP->visScrollRect
    if (destRect.top < clipRectP->top)
    {
        destRect.top = clipRectP->top;
        topClipped = true;
    }
    if (destRect.bottom > clipRectP->bottom)
    {
        destRect.bottom = clipRectP->bottom;
        bottomClipped = true;
    }
    if (destRect.left < clipRectP->left)
    {
        destRect.left = clipRectP->left;
        leftClipped = true;
    }
    if (destRect.right > clipRectP->right)
    {
        destRect.right = clipRectP->right;
        rightClipped = true;
    }

    if (destRect.right <= destRect.left || destRect.bottom <= destRect.top)
        return;

        // Make the line's points local to the offscreen area
    destRect.left -= horizScrollRectOffset;
    destRect.right -= horizScrollRectOffset;
    destRect.top -= vertScrollRectOffset;
    destRect.bottom -= vertScrollRectOffset;

        // Determine whether to call the wrapping or non-wrapping version
    if (destRect.left >= frameRect.left && destRect.left < frameRect.right &&
        destRect.right >= frameRect.left && destRect.right < frameRect.right &&
        destRect.top >= frameRect.top && destRect.top < frameRect.bottom &&
        destRect.bottom >= frameRect.top && destRect.bottom < frameRect.bottom)
    {
        lineProcPtr = BPCopyStraightLine; // The line is contained entirely inside the frameRect
    }
    else
    {
        lineProcPtr = BPCopyStraightWrappingLine;   // The line needs wrapping
    }

        // Draw top side
    srcPoint.h = destRect.left;
    srcPoint.v = destRect.top;
    dstPoint.h = destRect.right-1;
    dstPoint.v = destRect.top;
    if (!topClipped)        // Draw top if it wasn't clipped
        (*lineProcPtr)(srcFrameP, dstFrameP, srcPoint, dstPoint);

        // Draw right side
    srcPoint.h = destRect.right-1;
    dstPoint.v = destRect.bottom-1;
    if (!rightClipped)  // Draw right if it wasn't clipped
        (*lineProcPtr)(srcFrameP, dstFrameP, srcPoint, dstPoint);

        // Draw bottom side
    srcPoint.h = destRect.left;
    srcPoint.v = destRect.bottom-1;
    if (!bottomClipped) // Draw bottom if it wasn't clipped
        (*lineProcPtr)(srcFrameP, dstFrameP, srcPoint, dstPoint);

        // Draw left side
    srcPoint.v = destRect.top;
    dstPoint.h = destRect.left;
    if (!leftClipped)       // Draw left if it wasn't clipped
        (*lineProcPtr)(srcFrameP, dstFrameP, srcPoint, dstPoint);

}

// i386 0x000c65ea ppc 0x000d28d0
Boolean SWClipLineWithRect(
    Point *srcPoint,
    Point *dstPoint,
    Rect *clipRectP)
{
    short       x1 = srcPoint->h, y1 = srcPoint->v,
                x2 = dstPoint->h, y2 = dstPoint->v;
    short       dx, dy, sx, sy, accum;
    short       lastX, lastY;
    Boolean     x1IsInRect, y1IsInRect, x2IsInRect, y2IsInRect;
    Boolean     foundStartPt, endPointIsInRect;
    Rect        clipRect = *clipRectP;

//  InsetRect(&clipRect, 50, 50);   // Useful for testing

    x1IsInRect = (x1 >= clipRect.left && x1 < clipRect.right);
    y1IsInRect = (y1 >= clipRect.top && y1 < clipRect.bottom);
    x2IsInRect = (x2 >= clipRect.left && x2 < clipRect.right);
    y2IsInRect = (y2 >= clipRect.top && y2 < clipRect.bottom);

        // If line needs no clipping, return
    if (x1IsInRect && y1IsInRect && x2IsInRect && y2IsInRect)
    {
        return true;
    }

    dx = x2 - x1;
    dy = y2 - y1;

    sx = SIGN(dx);
    sy = SIGN(dy);

    dx = ABS(dx);
    dy = ABS(dy);

    foundStartPt = false;
    endPointIsInRect = false;

        // The possibilities are: A) Both start and end points are outside the rect.
        // B) Only the start point is outside. C) Only the end point is outside.
        // We know that at least one point is outside, since otherwise this function
        // would have returned already.

        // Check first pixel in line
    if (x1IsInRect && y1IsInRect)
    {
        foundStartPt = true;
        lastX = x1;         // Store last point in line as well, in case only
        lastY = y1;         // one pixel is inside the clipRect.
    }

    if (x2IsInRect && y2IsInRect)
    {
        endPointIsInRect = true;
    }

    if (dx > dy)    // Longer horizontally than vertically
    {
        accum = dx >> 1;    // accum = dx/2;
        while (x1 != x2)
        {
            accum -= dy;
            if (accum < 0)
            {
                accum += dx;
                y1 += sy;
                y1IsInRect = (y1 >= clipRect.top && y1 < clipRect.bottom);
            }
            x1 += sx;
            x1IsInRect = (x1 >= clipRect.left && x1 < clipRect.right);

            if (x1IsInRect && y1IsInRect)   // Determine if current point is in rect
            {
                if (foundStartPt == false)
                {
                    srcPoint->h = x1;   // Store first point in line
                    srcPoint->v = y1;
                    foundStartPt = true;

                    if (endPointIsInRect)
                        return true; // Leave early, since we only needed to clip the first half
                }

                lastX = x1; // Store last point in line
                lastY = y1; // (We keep doing this until we hit the end.)
            }
            else if (foundStartPt == true)
            {
                break;  // the line is leaving clipRect, so break early to save time
            }
        }
    }
    else    // Longer vertically than horizontally, or both equal in length
    {
        accum = dy >> 1;    // accum = dy/2;
        while (y1 != y2)
        {
            accum -= dx;
            if (accum < 0)
            {
                accum += dy;
                x1 += sx;
                x1IsInRect = (x1 >= clipRect.left && x1 < clipRect.right);
            }
            y1 += sy;
            y1IsInRect = (y1 >= clipRect.top && y1 < clipRect.bottom);

            if (x1IsInRect && y1IsInRect)   // Determine if current point is in rect
            {
                if (foundStartPt == false)
                {
                    srcPoint->h = x1;   // Store first point in line
                    srcPoint->v = y1;
                    foundStartPt = true;

                    if (endPointIsInRect)
                        return true; // Leave early, since we only needed to clip the first half
                }

                lastX = x1; // Store last point in line
                lastY = y1; // (We keep doing this until we hit the end.)
            }
            else if (foundStartPt == true)
            {
                break;  // the line is leaving clipRect, so break early to save time
            }
        }
    }

        // Store last point in line
    dstPoint->h = lastX;    // lastX is the pixel just before we ran into the pixel outside bounds
    dstPoint->v = lastY;

        // Tell caller if we ever found any point of the line inside clipRect
    return foundStartPt;
}

// i386 0x000c6a60 ppc 0x000d2d88
void BlitLine(
    FramePtr dstFrameP,
    Point srcPoint,
    Point dstPoint,
    Byte color)
{
    register Ptr    baseAddr = dstFrameP->frameBaseAddr;
    unsigned long   rowBytes = dstFrameP->frameRowBytes;
    short           x1 = srcPoint.h, y1 = srcPoint.v,
                    x2 = dstPoint.h, y2 = dstPoint.v;
    short           dx, dy, sx, sy, iy;
    short           accum;

    dx = x2 - x1;
    dy = y2 - y1;

    sx = SIGN(dx);
    sy = SIGN(dy);

    dx = ABS(dx);
    dy = ABS(dy);

    iy = (sy < 0) ? -rowBytes : rowBytes;

    baseAddr += dstFrameP->scanLinePtrArray[y1] + x1;
    *baseAddr = color;  // Draw the first pixel

    if(dx > dy)     // Longer horizontally than vertically
    {
        accum = dx >> 1;
        while(x1 != x2)
        {
            accum -= dy;
            if(accum < 0)
            {
                accum += dx;
                baseAddr += iy;
            }
            x1 += sx;
            baseAddr += sx;
            *baseAddr = color;
        }
    }
    else    // Longer vertically than horizontally, or both equal in length
    {
        accum = dy >> 1;
        while(y1 != y2)
        {
            accum -= dx;
            if(accum < 0)
            {
                accum += dy;
                baseAddr += sx;
            }
            y1 += sy;
            baseAddr += iy;
            *baseAddr = color;
        }
    }
}

// i386 0x000c6ef6 ppc 0x000d31d8
void BPCopyLine(
    FramePtr srcFrameP,
    FramePtr dstFrameP,
    Point srcPoint,
    Point dstPoint)
{
    Ptr             srcBaseAddr = srcFrameP->frameBaseAddr;
    Ptr             dstBaseAddr = dstFrameP->frameBaseAddr;
    unsigned long   srcRowBytes = srcFrameP->frameRowBytes;
    unsigned long   dstRowBytes = dstFrameP->frameRowBytes;
    short           x1 = srcPoint.h, y1 = srcPoint.v,
                    x2 = dstPoint.h, y2 = dstPoint.v;
    short           dx, dy, sx, sy, srciy, dstiy;
    short           accum;

    dx = x2 - x1;
    dy = y2 - y1;

    sx = SIGN(dx);
    sy = SIGN(dy);

    dx = ABS(dx);
    dy = ABS(dy);

    srcBaseAddr += srcFrameP->scanLinePtrArray[y1] + x1;
    dstBaseAddr += dstFrameP->scanLinePtrArray[y1] + x1;

        // Copy the first pixel in the line
    *dstBaseAddr = *srcBaseAddr;

    srciy = (sy < 0) ? -srcRowBytes : srcRowBytes;
    dstiy = (sy < 0) ? -dstRowBytes : dstRowBytes;

    if (dx > dy)        // Longer horizontally than vertically
    {
        accum = dx >> 1;
        while(x1 != x2)
        {
            accum -= dy;
            if(accum < 0)
            {
                accum += dx;
                srcBaseAddr += srciy;
                dstBaseAddr += dstiy;
            }
            x1 += sx;
            srcBaseAddr += sx;
            dstBaseAddr += sx;
            *dstBaseAddr = *srcBaseAddr;
        }
    }
    else    // Longer vertically than horizontally, or both equal in length
    {
        accum = dy >> 1;
        while(y1 != y2)
        {
            accum -= dx;
            if(accum < 0)
            {
                accum += dy;
                srcBaseAddr += sx;
                dstBaseAddr += sx;
            }
            y1 += sy;
            srcBaseAddr += srciy;
            dstBaseAddr += dstiy;
            *dstBaseAddr = *srcBaseAddr;
        }
    }
}

// i386 0x000c79be ppc 0x000d3bd8
void BlitWrappingLine(
    FramePtr dstFrameP,
    Point srcPoint,
    Point dstPoint,
    Byte color)
{
    Ptr             baseAddr;
    unsigned long   rowBytes = dstFrameP->frameRowBytes;
    unsigned long   vertOffset;
    short           x1 = srcPoint.h, y1 = srcPoint.v,
                    x2 = dstPoint.h, y2 = dstPoint.v;
    short           dx, dy, sx, sy, iy;
    short           accum;
    Rect            frameRect = dstFrameP->frameRect;
    short           frameWidth, frameHeight;

    frameWidth = SW_RECT_WIDTH(frameRect);
    frameHeight = SW_RECT_HEIGHT(frameRect);

        // vertOffset = rowBytes * frameHeight;
    vertOffset = dstFrameP->scanLinePtrArray[dstFrameP->numScanLines-1] + rowBytes -
                 dstFrameP->scanLinePtrArray[0];

    dx = x2 - x1;
    dy = y2 - y1;

    sx = SIGN(dx);
    sy = SIGN(dy);

    dx = ABS(dx);
    dy = ABS(dy);

        // Even the very first pixel we draw might need to be wrapped before we draw it.
    if (y1 >= frameRect.bottom)
    {
        y1 -= frameHeight;
        y2 -= frameHeight;
    }
    else if (y1 < frameRect.top)
    {
        y1 += frameHeight;
        y2 += frameHeight;
    }

    if (x1 >= frameRect.right)
    {
        x1 -= frameWidth;
        x2 -= frameWidth;
    }
    else if (x1 < frameRect.left)
    {
        x1 += frameWidth;
        x2 += frameWidth;
    }

    baseAddr = dstFrameP->frameBaseAddr + dstFrameP->scanLinePtrArray[y1] + x1;
    *baseAddr = color;

    iy = (sy < 0) ? -rowBytes : rowBytes;

    if (dx > dy)        // Longer horizontally than vertically
    {
        accum = dx >> 1;    // accum = dx/2;
        while (x1 != x2)
        {
            accum -= dy;
            if (accum < 0)
            {
                accum += dx;
                y1 += sy;
                baseAddr += iy;     // Move pixel up/down one row

                if (y1 >= frameRect.bottom)
                {
                    y1 -= frameHeight;
                    y2 -= frameHeight;
                    baseAddr -= vertOffset;     // Jump to top side
                }
                else if (y1 < frameRect.top)
                {
                    y1 += frameHeight;
                    y2 += frameHeight;
                    baseAddr += vertOffset;     // Jump to bottom side
                }
            }
            x1 += sx;
            baseAddr += sx;             // Move left/right one pixel

            if (x1 >= frameRect.right)
            {
                x1 -= frameWidth;
                x2 -= frameWidth;
                baseAddr -= frameWidth; // Jump to left side
            }
            else if (x1 < frameRect.left)
            {
                x1 += frameWidth;
                x2 += frameWidth;
                baseAddr += frameWidth; // Jump to right side
            }

            *baseAddr = color;
        }
    }
    else    // Longer vertically than horizontally, or both equal in length
    {
        accum = dy >> 1;    // accum = dy/2;
        while (y1 != y2)
        {
            accum -= dx;
            if (accum < 0)
            {
                accum += dy;
                x1 += sx;
                baseAddr += sx;

                if (x1 >= frameRect.right)
                {
                    x1 -= frameWidth;
                    x2 -= frameWidth;
                    baseAddr -= frameWidth; // Jump to left side
                }
                else if (x1 < frameRect.left)
                {
                    x1 += frameWidth;
                    x2 += frameWidth;
                    baseAddr += frameWidth; // Jump to right side
                }
            }
            y1 += sy;
            baseAddr += iy;

            if (y1 >= frameRect.bottom)
            {
                y1 -= frameHeight;
                y2 -= frameHeight;
                baseAddr -= vertOffset;     // Jump to top side
            }
            else if (y1 < frameRect.top)
            {
                y1 += frameHeight;
                y2 += frameHeight;
                baseAddr += vertOffset;     // Jump to bottom side
            }

            *baseAddr = color;
        }
    }
}

// i386 0x000c84fd ppc 0x000d4618
void BPCopyWrappingLine(
    FramePtr srcFrameP,
    FramePtr dstFrameP,
    Point srcPoint,
    Point dstPoint)
{
    Ptr             srcBaseAddr = srcFrameP->frameBaseAddr;
    Ptr             dstBaseAddr = dstFrameP->frameBaseAddr;
    unsigned long   srcRowBytes = srcFrameP->frameRowBytes;
    unsigned long   dstRowBytes = dstFrameP->frameRowBytes;
    unsigned long   srcVertOffset, dstVertOffset;
    short           x1 = srcPoint.h, y1 = srcPoint.v,
                    x2 = dstPoint.h, y2 = dstPoint.v;
    short           dx, dy, sx, sy, srciy, dstiy;
    short           accum;
    Rect            frameRect = dstFrameP->frameRect;
    short           frameWidth, frameHeight;

    frameWidth = SW_RECT_WIDTH(frameRect);
    frameHeight = SW_RECT_HEIGHT(frameRect);

        // srcVertOffset = srcRowBytes * frameHeight;
    srcVertOffset = srcFrameP->scanLinePtrArray[srcFrameP->numScanLines-1] + srcRowBytes -
                    srcFrameP->scanLinePtrArray[0];
    dstVertOffset = dstFrameP->scanLinePtrArray[dstFrameP->numScanLines-1] + dstRowBytes -
                    dstFrameP->scanLinePtrArray[0];

    dx = x2 - x1;
    dy = y2 - y1;

    sx = SIGN(dx);
    sy = SIGN(dy);

    dx = ABS(dx);
    dy = ABS(dy);

        // Even the very first pixel we draw might need to be wrapped before we draw it.
    if (y1 >= frameRect.bottom)
    {
        y1 -= frameHeight;
        y2 -= frameHeight;
    }
    else if (y1 < frameRect.top)
    {
        y1 += frameHeight;
        y2 += frameHeight;
    }

    if (x1 >= frameRect.right)
    {
        x1 -= frameWidth;
        x2 -= frameWidth;
    }
    else if (x1 < frameRect.left)
    {
        x1 += frameWidth;
        x2 += frameWidth;
    }

    srcBaseAddr += srcFrameP->scanLinePtrArray[y1] + x1;
    dstBaseAddr += dstFrameP->scanLinePtrArray[y1] + x1;

        // Copy the first pixel in the line
    *dstBaseAddr = *srcBaseAddr;

    srciy = (sy < 0) ? -srcRowBytes : srcRowBytes;
    dstiy = (sy < 0) ? -dstRowBytes : dstRowBytes;

    if (dx > dy)        // Longer horizontally than vertically
    {
        accum = dx >> 1;    // accum = dx/2;
        while (x1 != x2)
        {
            accum -= dy;
            if (accum < 0)
            {
                accum += dx;
                y1 += sy;
                srcBaseAddr += srciy;       // Move pixel up/down one row
                dstBaseAddr += dstiy;

                if (y1 >= frameRect.bottom)
                {
                    y1 -= frameHeight;
                    y2 -= frameHeight;
                    srcBaseAddr -= srcVertOffset;       // Jump to top side
                    dstBaseAddr -= dstVertOffset;
                }
                else if (y1 < frameRect.top)
                {
                    y1 += frameHeight;
                    y2 += frameHeight;
                    srcBaseAddr += srcVertOffset;       // Jump to bottom side
                    dstBaseAddr += dstVertOffset;
                }
            }
            x1 += sx;
            srcBaseAddr += sx;              // Move left/right one pixel
            dstBaseAddr += sx;

            if (x1 >= frameRect.right)
            {
                x1 -= frameWidth;
                x2 -= frameWidth;
                srcBaseAddr -= frameWidth;  // Jump to left side
                dstBaseAddr -= frameWidth;
            }
            else if (x1 < frameRect.left)
            {
                x1 += frameWidth;
                x2 += frameWidth;
                srcBaseAddr += frameWidth;  // Jump to right side
                dstBaseAddr += frameWidth;
            }

            *dstBaseAddr = *srcBaseAddr;    // Copy the pixel
        }
    }
    else    // Longer vertically than horizontally, or both equal in length
    {
        accum = dy >> 1;    // accum = dy/2;
        while (y1 != y2)
        {
            accum -= dx;
            if (accum < 0)
            {
                accum += dy;
                x1 += sx;
                srcBaseAddr += sx;
                dstBaseAddr += sx;

                if (x1 >= frameRect.right)
                {
                    x1 -= frameWidth;
                    x2 -= frameWidth;
                    srcBaseAddr -= frameWidth;  // Jump to left side
                    dstBaseAddr -= frameWidth;
                }
                else if (x1 < frameRect.left)
                {
                    x1 += frameWidth;
                    x2 += frameWidth;
                    srcBaseAddr += frameWidth;  // Jump to right side
                    dstBaseAddr += frameWidth;
                }
            }
            y1 += sy;
            srcBaseAddr += srciy;
            dstBaseAddr += dstiy;

            if (y1 >= frameRect.bottom)
            {
                y1 -= frameHeight;
                y2 -= frameHeight;
                srcBaseAddr -= srcVertOffset;       // Jump to top side
                dstBaseAddr -= dstVertOffset;
            }
            else if (y1 < frameRect.top)
            {
                y1 += frameHeight;
                y2 += frameHeight;
                srcBaseAddr += srcVertOffset;       // Jump to bottom side
                dstBaseAddr += dstVertOffset;
            }

            *dstBaseAddr = *srcBaseAddr;    // Copy the pixel
        }
    }
}

// i386 0x000c63f0 ppc 0x000d2700
void BlitStraightLine(
    FramePtr dstFrameP,
    Point srcPoint,
    Point dstPoint,
    Byte color)
{
    unsigned long   rowBytes = dstFrameP->frameRowBytes;
    short           x1 = srcPoint.h, y1 = srcPoint.v,
                    x2 = dstPoint.h, y2 = dstPoint.v;
    short           dx, dy;

    if (x1 == x2)       // Straight vertical line
    {
        register Ptr    baseAddr;

        if (y2 < y1)
        {
            y1 = dstPoint.v;    // Swap y1 and y2 if they're
            y2 = srcPoint.v;    // in the wrong order.
        }

            // Make sure some part of the line is inside the frameRect
        if (x1 < dstFrameP->frameRect.left || x1 >= dstFrameP->frameRect.right)
            return;

            // Clip the ends of the line
        if (y1 < dstFrameP->frameRect.top)
            y1 = dstFrameP->frameRect.top;
        if (y2 >= dstFrameP->frameRect.bottom)
            y2 = dstFrameP->frameRect.bottom-1;

        dy = y2 - y1 + 1;   // dy = number of pixels in line
        if (dy > 0) // Make sure there is a line first!
        {
            baseAddr = dstFrameP->frameBaseAddr + dstFrameP->scanLinePtrArray[y1] + x1;
            *baseAddr = color;

            while (--dy)
            {
                baseAddr += rowBytes;
                *baseAddr = color;
            }
        }
    }
    else if (y1 == y2)  // Straight horizontal line
    {
        register unsigned long  *longBaseAddr;
        register                numLongBlits;
        unsigned long           longColor;

            // Fill longColor with color
        longColor = (color<<24) | (color<<16) | (color<<8) | (color);

        if (x2 < x1)
        {
            x1 = dstPoint.h;    // Swap x1 and x2 if they're
            x2 = srcPoint.h;    // in the wrong order.
        }

            // Make sure some part of the line is inside the frameRect
        if (y1 < dstFrameP->frameRect.top || y1 >= dstFrameP->frameRect.bottom)
            return;

        if (x1 < dstFrameP->frameRect.left)
            x1 = dstFrameP->frameRect.left;
        if (x2 >= dstFrameP->frameRect.right)
            x2 = dstFrameP->frameRect.right-1;

        dx = x2 - x1 + 1;   // dx = number of pixels in line
        if (dx > 0) // Make sure there is a line first!
        {
            numLongBlits = (dx >> 2);
            longBaseAddr = (unsigned long *)(dstFrameP->frameBaseAddr +
                    dstFrameP->scanLinePtrArray[y1] + x1);

            while (numLongBlits--)
            {
                *(longBaseAddr)++ = longColor;
            }

                // Handle extra pixels at end of line
            if (dx & 0x2)
            {
                *((unsigned short *) longBaseAddr) = longColor;
                longBaseAddr = (unsigned long *)(((unsigned short *)longBaseAddr) + 1);
            }
            if (dx & 0x1)
            {
                *((unsigned char *) longBaseAddr) = color;
                longBaseAddr = (unsigned long *)(((unsigned char *)longBaseAddr) + 1);
            }
        }
    }
}

// i386 0x000c6cf6 ppc 0x000d2fe4
void BPCopyStraightLine(
    FramePtr srcFrameP,
    FramePtr dstFrameP,
    Point srcPoint,
    Point dstPoint)
{
    unsigned long   srcRowBytes = srcFrameP->frameRowBytes;
    unsigned long   dstRowBytes = dstFrameP->frameRowBytes;
    short           x1 = srcPoint.h, y1 = srcPoint.v,
                    x2 = dstPoint.h, y2 = dstPoint.v;
    short           dx, dy;

    if (x1 == x2)       // Straight vertical line
    {
        register Ptr    srcBaseAddr;
        register Ptr    dstBaseAddr;

        if (y2 < y1)
        {
            y1 = dstPoint.v;    // Swap y1 and y2 if they're
            y2 = srcPoint.v;    // in the wrong order.
        }

            // Make sure some part of the line is inside the frameRect
        if (x1 < dstFrameP->frameRect.left || x1 >= dstFrameP->frameRect.right)
            return;

            // Clip the ends of the line
        if (y1 < dstFrameP->frameRect.top)
            y1 = dstFrameP->frameRect.top;
        if (y2 >= dstFrameP->frameRect.bottom)
            y2 = dstFrameP->frameRect.bottom-1;

        dy = y2 - y1 + 1;   // dy = number of pixels in line
        if (dy > 0) // Make sure there is a line first!
        {
            srcBaseAddr = srcFrameP->frameBaseAddr + srcFrameP->scanLinePtrArray[y1] + x1;
            dstBaseAddr = dstFrameP->frameBaseAddr + dstFrameP->scanLinePtrArray[y1] + x1;

            *dstBaseAddr = *srcBaseAddr;    // Copy the first pixel

            while (--dy)
            {
                srcBaseAddr += srcRowBytes;
                dstBaseAddr += dstRowBytes;
                *dstBaseAddr = *srcBaseAddr;
            }
        }
    }
    else if (y1 == y2)  // Straight horizontal line
    {
        register unsigned long  *srcBaseAddr;
        register unsigned long  *dstBaseAddr;
        register                numLongBlits;

        if (x2 < x1)
        {
            x1 = dstPoint.h;    // Swap x1 and x2 if they're
            x2 = srcPoint.h;    // in the wrong order.
        }

            // Make sure some part of the line is inside the frameRect
        if (y1 < dstFrameP->frameRect.top || y1 >= dstFrameP->frameRect.bottom)
            return;

            // Clip the ends of the line
        if (x1 < dstFrameP->frameRect.left)
            x1 = dstFrameP->frameRect.left;
        if (x2 >= dstFrameP->frameRect.right)
            x2 = dstFrameP->frameRect.right-1;

        dx = x2 - x1 + 1;   // dx = number of pixels in line
        if (dx > 0)     // Make sure there is a line first!
        {
            numLongBlits = (dx >> 2);
            srcBaseAddr = (unsigned long *)(srcFrameP->frameBaseAddr +
                    srcFrameP->scanLinePtrArray[y1] + x1);
            dstBaseAddr = (unsigned long *)(dstFrameP->frameBaseAddr +
                    dstFrameP->scanLinePtrArray[y1] + x1);

            while (numLongBlits--)
            {
                *(dstBaseAddr)++ = *(srcBaseAddr)++;
            }

                // Handle extra pixels at end of line
            if (dx & 0x2)
            {
                *((unsigned short *) dstBaseAddr) = *((unsigned short *) srcBaseAddr);
                dstBaseAddr = (unsigned long *)(((unsigned short *)dstBaseAddr) + 1);
                srcBaseAddr = (unsigned long *)(((unsigned short *)srcBaseAddr) + 1);
            }
            if (dx & 0x1)
            {
                *((unsigned char *) dstBaseAddr) = *((unsigned char *) srcBaseAddr);
                dstBaseAddr = (unsigned long *)(((unsigned char *)dstBaseAddr) + 1);
                srcBaseAddr = (unsigned long *)(((unsigned char *)srcBaseAddr) + 1);
            }
        }
    }
}

// i386 0x000c761b ppc 0x000d3854
void BlitStraightWrappingLine(
    FramePtr dstFrameP,
    Point srcPoint,
    Point dstPoint,
    Byte color)
{
    unsigned long   rowBytes = dstFrameP->frameRowBytes;
    short           x1 = srcPoint.h, y1 = srcPoint.v,
                    x2 = dstPoint.h, y2 = dstPoint.v;
    short           dx, dy;

    if (x1 == x2)       // Straight vertical line
    {
        register Ptr    baseAddr;
        short           y3, y4;     // Second half of wrapped line

        if (y2 < y1)
        {
            y1 = dstPoint.v;    // Swap y1 and y2 if they're
            y2 = srcPoint.v;    // in the wrong order.
        }

            // Wrap line horizontally if necessary before we start (only done once)
            // Remember x1 and x2 are the same, and x2 isn't used.
        if (x1 < dstFrameP->frameRect.left)
            x1 += dstFrameP->frameRect.right;
        else if (x1 >= dstFrameP->frameRect.right)
            x1 -= dstFrameP->frameRect.right;

            // Now we check to see if the line wraps vertically, in which case we
            // split it into two lines before drawing it.
        if (y1 < dstFrameP->frameRect.top)
        {
            if (y2 < dstFrameP->frameRect.top)
                y4 = y2 + dstFrameP->frameRect.bottom;
            else
                y4 = dstFrameP->frameRect.bottom-1;

            y3 = y1 + dstFrameP->frameRect.bottom;
            y1 = dstFrameP->frameRect.top;
        }
        else if (y2 >= dstFrameP->frameRect.bottom)
        {
            if (y1 >= dstFrameP->frameRect.bottom)
                y3 = y1 - dstFrameP->frameRect.bottom;
            else
                y3 = dstFrameP->frameRect.top;

            y4 = y2 - dstFrameP->frameRect.bottom;
            y2 = dstFrameP->frameRect.bottom-1;
        }
        else
        {
            y3 = 0;     // The formula for no second line
            y4 = -1;
        }

            // -----Draw the first line-----
        dy = y2 - y1 + 1;   // dy = number of pixels in line
        if (dy > 0)     // Make sure there is a line first!
        {
            baseAddr = dstFrameP->frameBaseAddr + dstFrameP->scanLinePtrArray[y1] + x1;
            *baseAddr = color;

            while(--dy)
            {
                baseAddr += rowBytes;
                *baseAddr = color;
            }
        }

            // -----Draw the second line-----
        dy = y4 - y3 + 1;   // dy = number of pixels in line
        if (dy > 0)         // Make sure there is a line first!
        {
            baseAddr = dstFrameP->frameBaseAddr + dstFrameP->scanLinePtrArray[y3] + x1;
            *baseAddr = color;

            while(--dy)
            {
                baseAddr += rowBytes;
                *baseAddr = color;
            }
        }
    }
    else if (y1 == y2)  // Straight horizontal line
    {
        register unsigned long  *longBaseAddr;
        register                numLongBlits;
        unsigned long           longColor;
        short                   x3, x4;     // Second half of wrapped line

            // Fill longColor with color
        longColor = (color<<24) | (color<<16) | (color<<8) | (color);

        if (x2 < x1)
        {
            x1 = dstPoint.h;    // Swap x1 and x2 if they're
            x2 = srcPoint.h;    // in the wrong order.
        }

            // Wrap line vertically if necessary before we start (only done once)
            // Remember y1 and y2 are the same, and y2 isn't used.
        if (y1 < dstFrameP->frameRect.top)
            y1 += dstFrameP->frameRect.bottom;
        else if (y1 >= dstFrameP->frameRect.bottom)
            y1 -= dstFrameP->frameRect.bottom;

            // Now we check to see if the line wraps horizontally, in which case we
            // split it into two lines before drawing it.
        if (x1 < dstFrameP->frameRect.left)
        {
            if (x2 < dstFrameP->frameRect.left)
                x4 = x2 + dstFrameP->frameRect.right;
            else
                x4 = dstFrameP->frameRect.right-1;

            x3 = x1 + dstFrameP->frameRect.right;
            x1 = dstFrameP->frameRect.left;
        }
        else if (x2 >= dstFrameP->frameRect.right)
        {
            if (x1 >= dstFrameP->frameRect.right)
                x3 = x1 - dstFrameP->frameRect.right;
            else
                x3 = dstFrameP->frameRect.left;

            x4 = x2 - dstFrameP->frameRect.right;
            x2 = dstFrameP->frameRect.right-1;
        }
        else
        {
            x3 = 0;     // The formula for no second line
            x4 = -1;
        }

            // ----Draw the first line----
        dx = x2 - x1 + 1;   // dx = number of pixels in line
        if (dx > 0)         // Make sure there is a line first!
        {
            numLongBlits = (dx >> 2);
            longBaseAddr = (unsigned long *)(dstFrameP->frameBaseAddr +
                    dstFrameP->scanLinePtrArray[y1] + x1);

            while (numLongBlits--)
            {
                *(longBaseAddr)++ = longColor;
            }

                // Handle extra pixels at end of line
            if (dx & 0x2)
            {
                *((unsigned short *) longBaseAddr) = longColor;
                longBaseAddr = (unsigned long *)(((unsigned short *)longBaseAddr) + 1);
            }
            if (dx & 0x1)
            {
                *((unsigned char *) longBaseAddr) = color;
                longBaseAddr = (unsigned long *)(((unsigned char *)longBaseAddr) + 1);
            }
        }

            // ----Draw the second line----
        dx = x4 - x3 + 1;   // dx = number of pixels in line
        if (dx > 0)         // Make sure there is a line first!
        {
            numLongBlits = (dx >> 2);
            longBaseAddr = (unsigned long *)(dstFrameP->frameBaseAddr +
                    dstFrameP->scanLinePtrArray[y1] + x3);

            while (numLongBlits--)
            {
                *(longBaseAddr)++ = longColor;
            }

                // Handle extra pixels at end of line
            if (dx & 0x2)
            {
                *((unsigned short *) longBaseAddr) = longColor;
                longBaseAddr = (unsigned long *)(((unsigned short *)longBaseAddr) + 1);
            }
            if (dx & 0x1)
            {
                *((unsigned char *) longBaseAddr) = color;
                longBaseAddr = (unsigned long *)(((unsigned char *)longBaseAddr) + 1);
            }
        }
    }
}

// i386 0x000c80ec ppc 0x000d4224
void BPCopyStraightWrappingLine(
    FramePtr srcFrameP,
    FramePtr dstFrameP,
    Point srcPoint,
    Point dstPoint)
{
    unsigned long   srcRowBytes = srcFrameP->frameRowBytes;
    unsigned long   dstRowBytes = dstFrameP->frameRowBytes;
    short           x1 = srcPoint.h, y1 = srcPoint.v,
                    x2 = dstPoint.h, y2 = dstPoint.v;
    short           dx, dy;

    if (x1 == x2)       // Straight vertical line
    {
        register Ptr    srcBaseAddr, dstBaseAddr;
        short           y3, y4;     // Second half of wrapped line

        if (y2 < y1)
        {
            y1 = dstPoint.v;    // Swap y1 and y2 if they're
            y2 = srcPoint.v;    // in the wrong order.
        }

            // Wrap line horizontally if necessary before we start (only done once)
            // Remember x1 and x2 are the same, and x2 isn't used.
        if (x1 < dstFrameP->frameRect.left)
            x1 += dstFrameP->frameRect.right;
        else if (x1 >= dstFrameP->frameRect.right)
            x1 -= dstFrameP->frameRect.right;

            // Now we check to see if the line wraps vertically, in which case we
            // split it into two lines before drawing it.
        if (y1 < dstFrameP->frameRect.top)
        {
            if (y2 < dstFrameP->frameRect.top)
                y4 = y2 + dstFrameP->frameRect.bottom;
            else
                y4 = dstFrameP->frameRect.bottom-1;

            y3 = y1 + dstFrameP->frameRect.bottom;
            y1 = dstFrameP->frameRect.top;
        }
        else if (y2 >= dstFrameP->frameRect.bottom)
        {
            if (y1 >= dstFrameP->frameRect.bottom)
                y3 = y1 - dstFrameP->frameRect.bottom;
            else
                y3 = dstFrameP->frameRect.top;

            y4 = y2 - dstFrameP->frameRect.bottom;
            y2 = dstFrameP->frameRect.bottom-1;
        }
        else
        {
            y3 = 0;     // The formula for no second line
            y4 = -1;
        }

            // -----Draw the first line-----
        dy = y2 - y1 + 1;   // dy = number of pixels in line
        if (dy > 0)         // Make sure there is a line first!
        {
            srcBaseAddr = srcFrameP->frameBaseAddr + srcFrameP->scanLinePtrArray[y1] + x1;
            dstBaseAddr = dstFrameP->frameBaseAddr + dstFrameP->scanLinePtrArray[y1] + x1;

            *dstBaseAddr = *srcBaseAddr;    // Copy the first pixel

            while (--dy)
            {
                srcBaseAddr += srcRowBytes;
                dstBaseAddr += dstRowBytes;
                *dstBaseAddr = *srcBaseAddr;
            }
        }

            // -----Draw the second line-----
        dy = y4 - y3 + 1;   // dy = number of pixels in line
        if (dy > 0)         // Make sure there is a line first!
        {
            srcBaseAddr = srcFrameP->frameBaseAddr + srcFrameP->scanLinePtrArray[y3] + x1;
            dstBaseAddr = dstFrameP->frameBaseAddr + dstFrameP->scanLinePtrArray[y3] + x1;

            *dstBaseAddr = *srcBaseAddr;    // Copy the first pixel

            while (--dy)
            {
                srcBaseAddr += srcRowBytes;
                dstBaseAddr += dstRowBytes;
                *dstBaseAddr = *srcBaseAddr;
            }
        }
    }
    else if (y1 == y2)  // Straight horizontal line
    {
        register unsigned long  *srcBaseAddr, *dstBaseAddr;
        register                numLongBlits;
        short                   x3, x4;     // Second half of wrapped line

        if (x2 < x1)
        {
            x1 = dstPoint.h;    // Swap x1 and x2 if they're
            x2 = srcPoint.h;    // in the wrong order.
        }

            // Wrap line vertically if necessary before we start (only done once)
            // Remember y1 and y2 are the same, and y2 isn't used.
        if (y1 < dstFrameP->frameRect.top)
            y1 += dstFrameP->frameRect.bottom;
        else if (y1 >= dstFrameP->frameRect.bottom)
            y1 -= dstFrameP->frameRect.bottom;

            // Now we check to see if the line wraps horizontally, in which case we
            // split it into two lines before drawing it.
        if (x1 < dstFrameP->frameRect.left)
        {
            if (x2 < dstFrameP->frameRect.left)
                x4 = x2 + dstFrameP->frameRect.right;
            else
                x4 = dstFrameP->frameRect.right-1;

            x3 = x1 + dstFrameP->frameRect.right;
            x1 = dstFrameP->frameRect.left;
        }
        else if (x2 >= dstFrameP->frameRect.right)
        {
            if (x1 >= dstFrameP->frameRect.right)
                x3 = x1 - dstFrameP->frameRect.right;
            else
                x3 = dstFrameP->frameRect.left;

            x4 = x2 - dstFrameP->frameRect.right;
            x2 = dstFrameP->frameRect.right-1;
        }
        else
        {
            x3 = 0;     // The formula for no second line
            x4 = -1;
        }

            // ----Draw the first line----
        dx = x2 - x1 + 1;   // dx = number of pixels in line
        if (dx > 0)         // Make sure there is a line first!
        {
            numLongBlits = (dx >> 2);
            srcBaseAddr = (unsigned long *)(srcFrameP->frameBaseAddr +
                    srcFrameP->scanLinePtrArray[y1] + x1);
            dstBaseAddr = (unsigned long *)(dstFrameP->frameBaseAddr +
                    dstFrameP->scanLinePtrArray[y1] + x1);

            while (numLongBlits--)
            {
                *(dstBaseAddr)++ = *(srcBaseAddr)++;
            }

                // Handle extra pixels at end of line
            if (dx & 0x2)
            {
                *((unsigned short *) dstBaseAddr) = *((unsigned short *) srcBaseAddr);
                dstBaseAddr = (unsigned long *)(((unsigned short *)dstBaseAddr) + 1);
                srcBaseAddr = (unsigned long *)(((unsigned short *)srcBaseAddr) + 1);
            }
            if (dx & 0x1)
            {
                *((unsigned char *) dstBaseAddr) = *((unsigned char *) srcBaseAddr);
                dstBaseAddr = (unsigned long *)(((unsigned char *)dstBaseAddr) + 1);
                srcBaseAddr = (unsigned long *)(((unsigned char *)srcBaseAddr) + 1);
            }
        }

            // ----Draw the second line----
        dx = x4 - x3 + 1;   // dx = number of pixels in line
        if (dx > 0)         // Make sure there is a line first!
        {
            numLongBlits = (dx >> 2);
            srcBaseAddr = (unsigned long *)(srcFrameP->frameBaseAddr +
                    srcFrameP->scanLinePtrArray[y1] + x3);
            dstBaseAddr = (unsigned long *)(dstFrameP->frameBaseAddr +
                    dstFrameP->scanLinePtrArray[y1] + x3);

            while (numLongBlits--)
            {
                *(dstBaseAddr)++ = *(srcBaseAddr)++;
            }

                // Handle extra pixels at end of line
            if (dx & 0x2)
            {
                *((unsigned short *) dstBaseAddr) = *((unsigned short *) srcBaseAddr);
                dstBaseAddr = (unsigned long *)(((unsigned short *)dstBaseAddr) + 1);
                srcBaseAddr = (unsigned long *)(((unsigned short *)srcBaseAddr) + 1);
            }
            if (dx & 0x1)
            {
                *((unsigned char *) dstBaseAddr) = *((unsigned char *) srcBaseAddr);
                dstBaseAddr = (unsigned long *)(((unsigned char *)dstBaseAddr) + 1);
                srcBaseAddr = (unsigned long *)(((unsigned char *)srcBaseAddr) + 1);
            }
        }
    }
}
