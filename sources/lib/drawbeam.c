// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* SpriteWorld's SWBeams.c */
#if !TARGET_OS_MAC && NOVA_VER <= 10006
#define SW_LINEWIN(n) ((n) + 3)
#endif
#include <stdlib.h>
#include "macport.h"
#include "spriteworld.h"
#include "burger.h"
#include "render.h"

#ifndef SW_FILE
#define SW_FILE "SWBeams.c"
#endif

// FUNCTION: EVNOVA 0x00479590
// MAC: _DrawTranslucentLine i386 0x000c3259 ppc 0x000cf604
SW_FUNC void DrawTranslucentLine(FramePtr dstFrameP, Point srcPoint, Point dstPoint,
                uint32_t color, short srcShade, short dstShade,
                short srcRamp, short dstRamp)
{
    Boolean thereIsALine;
    Boolean longerHoriz;
    Point origSrc, origDst;

    if (dstFrameP == NULL)
        return;

    SW_ASSERT(dstFrameP != NULL && dstFrameP->isFrameLocked, SW_LINES(23, 24));

    START_32_BIT_MODE

    origSrc = srcPoint;
    origDst = dstPoint;

    thereIsALine = SWClipLineWithRect(&srcPoint, &dstPoint, &dstFrameP->frameRect);

    if (thereIsALine)
    {
        if (ABS(srcPoint.h - dstPoint.h) > ABS(srcPoint.v - dstPoint.v))
            longerHoriz = true;
        else
            longerHoriz = false;

        if (longerHoriz)
        {
            srcRamp -= ABS(srcPoint.h - origSrc.h);
            dstRamp -= ABS(dstPoint.h - origDst.h);
        }
        else
        {
            srcRamp -= ABS(srcPoint.v - origSrc.v);
            dstRamp -= ABS(dstPoint.v - origDst.v);
        }

        if (srcShade < 0)
            srcShade = 0;
        if (srcShade > 32)
            srcShade = 32;

        if (dstShade < 0)
            dstShade = 0;
        if (dstShade > 32)
            dstShade = 32;

        if (srcRamp < 0)
            srcRamp = 0;
        if (srcRamp > 32)
            srcRamp = 32;

        if (dstRamp < 0)
            dstRamp = 0;
        if (dstRamp > 32)
            dstRamp = 32;

        BlitTranslucentLine(dstFrameP, srcPoint, dstPoint, color,
                 srcShade, dstShade, srcRamp, dstRamp);
    }

    END_32_BIT_MODE
}

#define TRANS_PIXEL(x, y) \
    switch (depth) \
    { \
        case 8: \
            *SW_PIXELPTR8(dstFrameP, x, y) = \
                Trans8Bit(color, *SW_PIXELPTR8(dstFrameP, x, y), alpha); \
            break; \
        case 16: \
            *SW_PIXELPTR16(dstFrameP, x, y) = \
                Trans16Bit(color, *SW_PIXELPTR16(dstFrameP, x, y), alpha); \
            break; \
        case 32: \
            *SW_PIXELPTR32(dstFrameP, x, y) = color; \
            break; \
    }

// FUNCTION: EVNOVA 0x004797b0
// MAC: _BlitTranslucentLine i386 0x000c2c90 ppc 0x000cf0a0
SW_FUNC void BlitTranslucentLine(FramePtr dstFrameP, Point srcPoint, Point dstPoint,
                         uint32_t color, uint32_t alpha, uint32_t dstShade,
                         uint32_t srcRamp, uint32_t dstRamp)
{
    short           x1, y1, x2, y2;
    short           curX, curY;
    short           dx, dy, sx, sy;
    short           accum;
    short           shade;
    short           depth;

    x1 = srcPoint.h;
    y1 = srcPoint.v;
    x2 = dstPoint.h;
    y2 = dstPoint.v;

#if !TARGET_OS_MAC
    depth = 16;
#elif !TARGET_API_MAC_CARBON
    depth = (**(dstFrameP->framePort)->portPixMap).pixelSize;
#else
    depth = (*GetPortPixMap(dstFrameP->framePort))->pixelSize;
#endif

    dx = x2 - x1;
    dy = y2 - y1;

    sx = SIGN(dx);
    sy = SIGN(dy);

    dx = ABS(dx);
    dy = ABS(dy);

    curX = x1;
    curY = srcPoint.v;

    shade = alpha;
    if (srcRamp != 0)
        alpha = dstShade;

    if (alpha != 0)
        TRANS_PIXEL(curX, curY)

    if (dx > dy)
    {
        accum = dx >> 1;
        while (x1 != x2)
        {
            accum -= dy;
            if (accum < 0)
            {
                accum += dx;
                curY += sy;
            }
            x1 += sx;
            curX += sx;

            if (ABS(x1 - srcPoint.h) < srcRamp)
            {
                if (alpha < shade)
                    alpha++;
            }
            else if (ABS(x1 - dstPoint.h) < dstRamp)
            {
                if (alpha != 0)
                    alpha--;
                else
                    return;
            }
            else if (alpha != shade)
                alpha = shade;

            if (alpha != 0)
                TRANS_PIXEL(curX, curY)
        }
    }
    else
    {
        accum = dy >> 1;
        while (y1 != y2)
        {
            accum -= dx;
            if (accum < 0)
            {
                accum += dy;
                curX += sx;
            }
            y1 += sy;
            curY += sy;

            if (ABS(y1 - srcPoint.v) < srcRamp)
            {
                if (alpha < shade)
                    alpha++;
            }
            else if (ABS(y1 - dstPoint.v) < dstRamp)
            {
                if (alpha != 0)
                    alpha--;
                else
                    return;
            }
            else if (alpha != shade)
                alpha = shade;

            if (alpha != 0)
                TRANS_PIXEL(curX, curY)
        }
    }
}

// FUNCTION: EVNOVA 0x00479c50
// MAC: _CopyLine i386 0x000c3936 ppc 0x000cfc64
SW_FUNC void CopyLine(FramePtr srcFrameP, FramePtr dstFrameP, Point srcPoint, Point dstPoint)
{
    Boolean thereIsALine;

    SW_ASSERT(srcFrameP != NULL && srcFrameP->isFrameLocked, SW_LINES(214, 211));
    SW_ASSERT(dstFrameP != NULL && dstFrameP->isFrameLocked, SW_LINES(215, 212));

    if (srcPoint.h == dstPoint.h && srcPoint.v == dstPoint.v)
        return;

    START_32_BIT_MODE

    thereIsALine = SWClipLineWithRect(&srcPoint, &dstPoint, &dstFrameP->frameRect);

    if (thereIsALine)
        BlitCopyLine(srcFrameP, dstFrameP, srcPoint, dstPoint);

    END_32_BIT_MODE
}

// FUNCTION: EVNOVA 0x00479cf0
// MAC: _BlitCopyLine i386 0x000c3483 ppc 0x000cf7f4
SW_FUNC void BlitCopyLine(FramePtr srcFrameP, FramePtr dstFrameP, Point srcPoint, Point dstPoint)
{
    short   x1, y1, x2, y2;
    short   curX, curY;
    short   dx, dy, sx, sy;
    short   accum;
    short   depth;

    x1 = srcPoint.h;
    y1 = srcPoint.v;
    x2 = dstPoint.h;
    y2 = dstPoint.v;

    if (srcPoint.h == dstPoint.h && srcPoint.v == dstPoint.v)
        return;

#if !TARGET_OS_MAC
    depth = 16;
#elif !TARGET_API_MAC_CARBON
    depth = (*dstFrameP->framePort->portPixMap)->pixelSize;
#else
    depth = (*GetPortPixMap(dstFrameP->framePort))->pixelSize;
#endif

    dx = x2 - x1;
    dy = y2 - y1;

    sx = SIGN(dx);
    sy = SIGN(dy);

    dx = ABS(dx);
    dy = ABS(dy);

    curX = x1;
    curY = srcPoint.v;

    FOREACH_DEPTH_DO(depth, SET_DEPTH_PIXEL(dstFrameP, x1, srcPoint.v, GET_DEPTH_PIXEL(srcFrameP, x1, srcPoint.v)))

    if (dx > dy)
    {
        accum = dx >> 1;
        while (x1 != x2)
        {
            accum -= dy;
            if (accum < 0)
            {
                accum += dx;
                curY += sy;
            }
            x1 += sx;
            curX += sx;
            FOREACH_DEPTH_DO(depth, SET_DEPTH_PIXEL(dstFrameP, curX, curY, GET_DEPTH_PIXEL(srcFrameP, curX, curY)))
        }
    }
    else
    {
        accum = dy >> 1;
        while (y1 != y2)
        {
            accum -= dx;
            if (accum < 0)
            {
                accum += dy;
                curX += sx;
            }
            y1 += sy;
            curY += sy;
            FOREACH_DEPTH_DO(depth, SET_DEPTH_PIXEL(dstFrameP, curX, curY, GET_DEPTH_PIXEL(srcFrameP, curX, curY)))
        }
    }
}

#if TARGET_OS_MAC
// MAC: _BresenhamWalk i386 0x000c3a19 ppc 0x000cfd28
Point BresenhamWalk(Point srcPoint, Point dstPoint, short steps)
{
    Point   curPoint;
    short   x1, y1;
    short   dx, dy, sx, sy;
    short   accum;
    short   i;

    dx = dstPoint.h - srcPoint.h;
    dy = dstPoint.v - srcPoint.v;

    sx = SIGN(dx);
    sy = SIGN(dy);

    dx = ABS(dx);
    dy = ABS(dy);

    x1 = srcPoint.h;
    y1 = srcPoint.v;

    if (dx > dy)
    {
        accum = dx >> 1;
        for (i = 0; i < steps; i++)
        {
            accum -= dy;
            if (accum < 0)
            {
                accum += dx;
                y1 += sy;
            }
            x1 += sx;
        }
    }
    else
    {
        accum = dy >> 1;
        for (i = 0; i < steps; i++)
        {
            accum -= dx;
            if (accum < 0)
            {
                accum += dy;
                x1 += sx;
            }
            y1 += sy;
        }
    }

    curPoint.h = x1;
    curPoint.v = y1;
    return curPoint;
}
#endif

// FUNCTION: EVNOVA 0x00479fe0
// MAC: _DrawBeam i386 0x000c3b3c ppc 0x000cfe70
void DrawBeam(FramePtr dstFrameP, Point srcPoint, Point dstPoint, uint32_t color,
              short halfWidth, uint32_t coronaColor, short fadeStep)
{
    Point   ptA;
    Point   ptB;
    Boolean longerHoriz;
    short   i;
    short   shade;
    Rect    clipRect;

    if (srcPoint.h == dstPoint.h && srcPoint.v == dstPoint.v)
        return;

    clipRect = dstFrameP->frameRect;

    InsetRect(&clipRect, -32, -32);

    if (srcPoint.h < clipRect.left && dstPoint.h < clipRect.left)
        return;
    if (srcPoint.h > clipRect.right && dstPoint.h > clipRect.right)
        return;
    if (srcPoint.v < clipRect.top && dstPoint.v < clipRect.top)
        return;
    if (srcPoint.v > clipRect.bottom && dstPoint.v > clipRect.bottom)
        return;

    if (ABS(srcPoint.h - dstPoint.h) > ABS(srcPoint.v - dstPoint.v))
        longerHoriz = true;
    else
        longerHoriz = false;

    for (i = 0; i < halfWidth; i++)
    {
        shade = 32 - i * 16; /* each line further out is fainter and fades out over a shorter end */

        if (longerHoriz)
        {
            ptA.h = srcPoint.h;
            ptA.v = srcPoint.v - i;
        }
        else
        {
            ptA.h = srcPoint.h - i;
            ptA.v = srcPoint.v;
        }
        ptB.h = dstPoint.h + ptA.h - srcPoint.h;
        ptB.v = dstPoint.v + ptA.v - srcPoint.v;
        DrawTranslucentLine(dstFrameP, ptA, ptB, color, shade, shade, 0, 20 - i * 10);

        if (i > 0)
        {
            if (longerHoriz)
            {
                ptA.h = srcPoint.h;
                ptA.v = srcPoint.v + i;
            }
            else
            {
                ptA.h = srcPoint.h + i;
                ptA.v = srcPoint.v;
            }
            ptB.h = dstPoint.h + ptA.h - srcPoint.h;
            ptB.v = dstPoint.v + ptA.v - srcPoint.v;
            DrawTranslucentLine(dstFrameP, ptA, ptB, color, shade, shade, 0, 20 - i * 10);
        }
    }

    i = 0;
    shade = 16;
    if (fadeStep > 0)
    {
        do
        {
            if (longerHoriz)
            {
                ptA.h = srcPoint.h;
                ptA.v = srcPoint.v - halfWidth - i;
            }
            else
            {
                ptA.h = srcPoint.h - halfWidth - i;
                ptA.v = srcPoint.v;
            }
            ptB.h = dstPoint.h + ptA.h - srcPoint.h;
            ptB.v = dstPoint.v + ptA.v - srcPoint.v;
            DrawTranslucentLine(dstFrameP, ptA, ptB, coronaColor, shade, 8 - i * 2, i * 2, 8 + i * 6);

            if (longerHoriz)
            {
                ptA.h = srcPoint.h;
                ptA.v = srcPoint.v + halfWidth + i;
            }
            else
            {
                ptA.h = srcPoint.h + halfWidth + i;
                ptA.v = srcPoint.v;
            }
            ptB.h = dstPoint.h + ptA.h - srcPoint.h;
            ptB.v = dstPoint.v + ptA.v - srcPoint.v;
            DrawTranslucentLine(dstFrameP, ptA, ptB, coronaColor, shade, 8 - i * 2, i * 2, 8 + i * 6);

            shade -= fadeStep;
            i++;
        }
        while (shade > 2);
    }
}

// FUNCTION: EVNOVA 0x0047a410
// MAC: _DrawLightningBeam i386 0x000c3f9d ppc 0x000d01fc
void DrawLightningBeam(FramePtr dstFrameP, FramePtr windowFrameP, Point srcPoint, Point dstPoint,
                       uint32_t color, short width, short segPercent, short jitter,
                       short shade)
{
    Point   tempPt, curPt, lastPt, newPt;
    Point   ptA, ptB;
    short   segs, seg, i;
    short   range, shadeStep, curShade;
    short   rampEnd;
    float   stepH, stepV, curH, curV;
    Rect    clipRect;
    Rect    bounds;
    Boolean longerHoriz;

    clipRect = dstFrameP->frameRect;
    InsetRect(&clipRect, -32, -32);

    if (srcPoint.h < clipRect.left && dstPoint.h < clipRect.left)
        return;
    if (srcPoint.h > clipRect.right && dstPoint.h > clipRect.right)
        return;
    if (srcPoint.v < clipRect.top && dstPoint.v < clipRect.top)
        return;
    if (srcPoint.v > clipRect.bottom && dstPoint.v > clipRect.bottom)
        return;

    tempPt.h = abs(srcPoint.h - dstPoint.h);
    tempPt.v = abs(srcPoint.v - dstPoint.v);

    if (tempPt.h > tempPt.v)
        segs = segPercent * tempPt.h * 0.01;
    else
        segs = segPercent * tempPt.v * 0.01;

    if (segs < 1)
        segs = 1;

    stepH = (dstPoint.h - srcPoint.h) * 1.0f / segs;
    stepV = (dstPoint.v - srcPoint.v) * 1.0f / segs;
    curH = srcPoint.h;
    curV = srcPoint.v;

    tempPt.h = (float)srcPoint.h;
    tempPt.v = (float)srcPoint.v;

    if (ABS(srcPoint.h - dstPoint.h) > ABS(srcPoint.v - dstPoint.v))
        longerHoriz = true;
    else
        longerHoriz = false;

    if (dstPoint.h > srcPoint.h)
    {
        bounds.left = srcPoint.h;
        bounds.right = dstPoint.h;
    }
    else
    {
        bounds.left = dstPoint.h;
        bounds.right = srcPoint.h;
    }

    if (dstPoint.v > srcPoint.v)
    {
        bounds.top = srcPoint.v;
        bounds.bottom = dstPoint.v;
    }
    else
    {
        bounds.top = dstPoint.v;
        bounds.bottom = srcPoint.v;
    }

    if (longerHoriz)
        InsetRect(&bounds, 0, -(jitter + width));
    else
        InsetRect(&bounds, -(jitter + width), 0);

    shadeStep = 32 / (width + 1);
    range = jitter * 2 + 1;
    lastPt = tempPt;

    for (seg = 0; seg < segs - 1; seg++) /* BUG: a single segment is not drawn */
    {
        curH += stepH;
        curV += stepV;

        curPt.h = curH;
        curPt.v = curV;
        tempPt = curPt;

        if (seg < segs - 2)
        {
#if !TARGET_OS_MAC && NOVA_VER <= 10006
            newPt.h = curPt.h + GetRandom(0, range - 1) - jitter;
            newPt.v = curPt.v + GetRandom(0, range - 1) - jitter;
#else
            /* BUG: Random() is signed: the bolt leans up and left */
            newPt.h = curPt.h + Random() % range - jitter;
            newPt.v = curPt.v + Random() % range - jitter;
#endif
        }
        else
            newPt = dstPoint;

        if (newPt.h < bounds.left)
            newPt.h = bounds.left;
        if (newPt.h > bounds.right)
            newPt.h = bounds.right;
        if (newPt.v < bounds.top)
            newPt.v = bounds.top;
        if (newPt.v > bounds.bottom)
            newPt.v = bounds.bottom;

        for (i = 0; i < width; i++)
        {
            ptA = lastPt;
            ptB = newPt;

            if (seg == segs - 2)
                rampEnd = 32;
            else
                rampEnd = 0;

            curShade = shade - i * shadeStep;
            if (curShade < 1)
                curShade = 1;

            if (longerHoriz)
            {
                ptA.v += i;
                ptB.v += i;
                if (useLegacyRenderingPipeline)
                {
                    DrawTranslucentLine(dstFrameP, ptA, ptB, color, curShade, curShade, 0, rampEnd);
                    DrawTranslucentLine(windowFrameP, ptA, ptB, color, curShade, curShade, 0, rampEnd);
                }
                else
                    DrawTranslucentLine(dstFrameP, ptA, ptB, color, curShade, curShade, 0, rampEnd);

                if (i > 0)
                {
                    ptA.v = lastPt.v - i;
                    ptB.v = newPt.v - i;
                    if (useLegacyRenderingPipeline)
                    {
                        DrawTranslucentLine(dstFrameP, ptA, ptB, color, curShade, curShade, 0, rampEnd);
                        DrawTranslucentLine(windowFrameP, ptA, ptB, color, curShade, curShade, 0, rampEnd);
                    }
                    else
                        DrawTranslucentLine(dstFrameP, ptA, ptB, color, curShade, curShade, 0, rampEnd);
                }
            }
            else
            {
                ptA.h += i;
                ptB.h += i;
                if (useLegacyRenderingPipeline)
                {
                    DrawTranslucentLine(dstFrameP, ptA, ptB, color, curShade, curShade, 0, rampEnd);
                    DrawTranslucentLine(windowFrameP, ptA, ptB, color, curShade, curShade, 0, rampEnd);
                }
                else
                    DrawTranslucentLine(dstFrameP, ptA, ptB, color, curShade, curShade, 0, rampEnd);

                if (i > 0)
                {
                    ptA.h = lastPt.h - i;
                    ptB.h = newPt.h - i;
                    if (useLegacyRenderingPipeline)
                    {
                        DrawTranslucentLine(dstFrameP, ptA, ptB, color, curShade, curShade, 0, rampEnd);
                        DrawTranslucentLine(windowFrameP, ptA, ptB, color, curShade, curShade, 0, rampEnd);
                    }
                    else
                        DrawTranslucentLine(dstFrameP, ptA, ptB, color, curShade, curShade, 0, rampEnd);
                }
            }
        }

        lastPt = newPt;
    }
}

// FUNCTION: EVNOVA 0x0047ac50
// MAC: _EraseBeam i386 0x000c48b5 ppc 0x000d08c0
void EraseBeam(FramePtr srcFrameP, FramePtr dstFrameP, Point srcPoint, Point dstPoint,
               short halfWidth, short fadeStep)
{
    Point   ptA;
    Point   ptB;
    Boolean longerHoriz;
    short   i;
    short   level;
    Rect    clipRect;

    clipRect = dstFrameP->frameRect;

    InsetRect(&clipRect, -32, -32);

    if (srcPoint.h < clipRect.left && dstPoint.h < clipRect.left)
        return;
    if (srcPoint.h > clipRect.right && dstPoint.h > clipRect.right)
        return;
    if (srcPoint.v < clipRect.top && dstPoint.v < clipRect.top)
        return;
    if (srcPoint.v > clipRect.bottom && dstPoint.v > clipRect.bottom)
        return;

    if (ABS(srcPoint.h - dstPoint.h) > ABS(srcPoint.v - dstPoint.v))
        longerHoriz = true;
    else
        longerHoriz = false;

    for (i = 0; i <= halfWidth; i++)
    {
        if (longerHoriz)
        {
            ptA.h = srcPoint.h;
            ptA.v = srcPoint.v - i;
        }
        else
        {
            ptA.h = srcPoint.h - i;
            ptA.v = srcPoint.v;
        }
        ptB.h = dstPoint.h + ptA.h - srcPoint.h;
        ptB.v = dstPoint.v + ptA.v - srcPoint.v;
        CopyLine(srcFrameP, dstFrameP, ptA, ptB);

        if (i > 0)
        {
            if (longerHoriz)
            {
                ptA.h = srcPoint.h;
                ptA.v = srcPoint.v + i;
            }
            else
            {
                ptA.h = srcPoint.h + i;
                ptA.v = srcPoint.v;
            }
            ptB.h = dstPoint.h + ptA.h - srcPoint.h;
            ptB.v = dstPoint.v + ptA.v - srcPoint.v;
            CopyLine(srcFrameP, dstFrameP, ptA, ptB);
        }
    }

    i = 0;
    level = 16;
    if (fadeStep > 0)
    {
        do
        {
            if (longerHoriz)
            {
                ptA.h = srcPoint.h;
                ptA.v = srcPoint.v - halfWidth - i;
            }
            else
            {
                ptA.h = srcPoint.h - halfWidth - i;
                ptA.v = srcPoint.v;
            }
            ptB.h = dstPoint.h + ptA.h - srcPoint.h;
            ptB.v = dstPoint.v + ptA.v - srcPoint.v;
            CopyLine(srcFrameP, dstFrameP, ptA, ptB);

            if (longerHoriz)
            {
                ptA.h = srcPoint.h;
                ptA.v = srcPoint.v + halfWidth + i;
            }
            else
            {
                ptA.h = srcPoint.h + halfWidth + i;
                ptA.v = srcPoint.v;
            }
            ptB.h = dstPoint.h + ptA.h - srcPoint.h;
            ptB.v = dstPoint.v + ptA.v - srcPoint.v;
            CopyLine(srcFrameP, dstFrameP, ptA, ptB);

            level -= fadeStep;
            i++;
        }
        while (level > 2);
    }
}

// FUNCTION: EVNOVA 0x0047afd0
// MAC: _EraseLightningBeam i386 0x000c4be1 ppc 0x000d0ca4
void EraseLightningBeam(FramePtr srcFrameP, FramePtr dstFrameP,
                        Point srcPoint, Point dstPoint,
                        short halfWidth, short segPercent, short jitter)
{
    short   i;
    Rect    clipRect;
    Rect    r;
    Point   tempPt;
    Point   curPt;
    float   stepH, stepV, curH, curV;
    short   segs;
    short   margin, t;

    clipRect = dstFrameP->frameRect;

    InsetRect(&clipRect, -32, -32);

    if (srcPoint.h < clipRect.left && dstPoint.h < clipRect.left)
        return;
    if (srcPoint.h > clipRect.right && dstPoint.h > clipRect.right)
        return;
    if (srcPoint.v < clipRect.top && dstPoint.v < clipRect.top)
        return;
    if (srcPoint.v > clipRect.bottom && dstPoint.v > clipRect.bottom)
        return;

    tempPt.h = abs(srcPoint.h - dstPoint.h);

    tempPt.v = abs(srcPoint.v - dstPoint.v);
    if (tempPt.h > tempPt.v)
        segs = (segPercent * tempPt.h * 0.01);
    else
        segs = (segPercent * tempPt.v * 0.01);

    if (segs < 1)
        segs = 1;

    stepH = (dstPoint.h - srcPoint.h) / (float)segs;
    stepV = (dstPoint.v - srcPoint.v) / (float)segs;
    curH = srcPoint.h;
    curV = srcPoint.v;

    margin = ((halfWidth + jitter) * 2.5);

    t = abs((short)stepH) * 2;
    if (margin < t)
        margin = t;

    t = abs((short)stepV) * 2;
    if (margin < t)
        margin = t;

    for (i = 0; i < segs - 1; i++) /* BUG: a single segment is not drawn */
    {
        curH += stepH;
        curV += stepV;

        curPt.h = curH;
        curPt.v = curV;
        tempPt = curPt;
        r.left = r.right = curPt.h;
        r.bottom = r.top = curPt.v;

        InsetRect(&r, -margin, -margin);
        BlitPixieRectDrawProc(srcFrameP, dstFrameP, &r, &r);
    }
}
