// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* the port's QuickDraw: the blitters and CopyBits, ports, rects, lines and ovals, pictures and cicns */
#include <time.h>
#include <math.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include "macport.h"
#include "game.h"
#include "stellar.h"
#include "shipobj.h"
#include "gametypes.h"
#include "gameconst.h"
#include "cefix.h"
#include "burger.h"
#include "spriteworld.h"
#include "burgerplat.h"
#include "player.h"
#include "endianswap.h"

/* three bytes read as an int32 become a 555 pixel */
#define Color555(rgb) ((rgb << 7 & kRed555) + (rgb >> 6 & kGreen555) + (rgb >> 19 & kBlue555))

// FUNCTION: EVNOVA 0x004b76d0
void CopyBitsCopy24(PixMapPtr src, PixMapPtr dst, Rect *srcRect, Rect *dstRect)
{
    int32_t width;
    int32_t height;
    int32_t srcRow;
    int32_t dstRow;
    unsigned char *srcP;
    unsigned short *dstP;
    uint32_t rgb;
    uint32_t rgb2;
    int32_t n;
    uint32_t raw;
    uint32_t raw2;

    width = dstRect->right - dstRect->left;
    height = dstRect->bottom - dstRect->top;
    srcP = PixelAddr(src, srcRect, 3);
    srcRow = src->image.RowBytes - width * 3;
    dstP = (unsigned short *)PixelAddr(dst, dstRect, 2);
    dstRow = dst->image.RowBytes - width * 2;
    if (width != 0 && height != 0) {
        do {
            n = width;
            if (n > 1) {
                do {
                    raw = *(uint32_t *)srcP;
                    raw2 = *(uint32_t *)(srcP + 3);
                    rgb = Color555(raw);
                    rgb2 = Color555(raw2);
                    *(uint32_t *)dstP = rgb + (rgb2 << 16);
                    srcP += 6;
                    dstP += 2;
                    n -= 2;
                } while (n > 1);
            }
            if (n != 0) {
                rgb = *(uint32_t *)srcP;
                *dstP = Color555(rgb);
                srcP += 3;
                dstP++;
            }
            srcP += srcRow;
            PixAddBytes(dstP, dstRow);
            height--;
        } while (height != 0);
    }
}

// FUNCTION: EVNOVA 0x004b7b90
void CopyBitsScale8(PixMapPtr src, PixMapPtr dst, Rect *srcRect, Rect *dstRect,
                    int32_t xStep, int32_t yStep, int32_t xFrac, int32_t yFrac)
{
    int32_t width;
    int32_t height;
    int32_t srcRowBytes;
    int32_t dstRow;
    unsigned short *dstP;
    uint32_t rgb;
    unsigned char *table;
    unsigned char *srcBase;
    unsigned char *srcP;
    int32_t x;
    uint32_t n;

    width = dstRect->right - dstRect->left;
    height = dstRect->bottom - dstRect->top;
    srcBase = PixelAddr(src, srcRect, 1);
    srcRowBytes = src->image.RowBytes;
    table = src->image.PalettePtr;
    dstP = (unsigned short *)PixelAddr(dst, dstRect, 2);
    dstRow = dst->image.RowBytes - width * 2;
    if (width != 0 && height != 0) {
        do {
            n = width;
            srcP = srcBase + (yFrac >> 16) * srcRowBytes;
            x = xFrac;
            do {
                rgb = *(uint32_t *)(table + srcP[x >> 16] * 3);
                *dstP = Color555(rgb);
                dstP++;
                x += xStep;
                n--;
            } while (n != 0);
            yFrac += yStep;
            PixAddBytes(dstP, dstRow);
            height--;
        } while (height != 0);
    }
}

#if NOVA_VER <= 10006
// WIN106: 0x004d6720
void CopyBitsScale16(PixMapPtr src, PixMapPtr dst, Rect *srcRect, Rect *dstRect,
                     int32_t xStep, int32_t yStep, int32_t xFrac, int32_t yFrac)
{
    int32_t width;
    int32_t height;
    unsigned short *dstP;
    int32_t srcRow;
    int32_t n;
    unsigned short *srcP;
    int32_t dstRow;
    int32_t x;
    unsigned char *srcBase;

    width = dstRect->right - dstRect->left;
    height = dstRect->bottom - dstRect->top;
    srcBase = PixelAddr(src, srcRect, 2);
    srcRow = src->image.RowBytes;
    dstP = (unsigned short *)PixelAddr(dst, dstRect, 2);
    dstRow = dst->image.RowBytes - width * 2;
    if (width != 0 && height != 0) {
        do {
            n = width;
            srcP = (unsigned short *)(srcBase + (yFrac >> 16) * srcRow);
            x = xFrac;
            do {
                *dstP = srcP[x >> 16];
                dstP++;
                x += xStep;
                n--;
            } while (n != 0);
            PixAddBytes(dstP, dstRow);
            yFrac += yStep;
            height--;
        } while (height != 0);
    }
}
#else
/* a shrunk picture's pixel is the average of the ones it covers */
// FUNCTION: EVNOVA 0x004b7cb0
void CopyBitsScale16Average(PixMapPtr srcBits, PixMapPtr dstBits, Rect *srcRect,
                  Rect *dstRect, int32_t xStep, int32_t yStep, int32_t xFrac,
                  int32_t yFrac)
{
    uint32_t width;
    uint32_t height;
    int32_t rowBytes;
    int32_t srcRow;
    int dstRow;
    unsigned char *srcBase;
    unsigned short *dstP;

    width = dstRect->right - dstRect->left;
    height = dstRect->bottom - dstRect->top;

    srcBase = PixelAddr(srcBits, srcRect, 2);
    rowBytes = srcBits->image.RowBytes;
    srcRow = rowBytes;

    dstP = (unsigned short *)PixelAddr(dstBits, dstRect, 2);
    dstRow = dstBits->image.RowBytes - width * 2;

    if (width != 0 && height != 0) {
        /* BUG: xStep is tested twice, yStep never: a picture shrunk only in height is not averaged */
        if (xStep > 0x10000 && xStep > 0x10000) {
            int32_t n;
            int32_t xStart;
            int32_t yStart;
            int32_t xEnd;
            int32_t yEnd;
            int32_t xStartAligned;
            int32_t yStartAligned;
            int32_t yEndAligned;
            int32_t x;
            unsigned short *rowP;
            int32_t xEndAligned;
            int32_t y;
            int32_t pixel;
            float red;
            float green;
            float blue;
            float total;
            float rowRed;
            float rowGreen;
            float rowBlue;
            float colWeight;
            float rowWeight;
            float rowTotal;

            do {
                n = width;
                yEnd = (dstRect->bottom - dstRect->top - height + 1) * yStep;
                yStart = yEnd - yStep;
                yEndAligned = yEnd & 0xffff0000;
                yStartAligned = yStart & 0xffff0000;
                do {
                    xEnd = (width - n + 1) * xStep;
                    xStart = xEnd - xStep;
                    xEndAligned = xEnd & 0xffff0000;
                    xStartAligned = xStart & 0xffff0000;
                    red = green = blue = total = 0.0f;
                    rowWeight = 1.0 - (yStart - yStartAligned) / 65536.0f;
                    for (y = yStartAligned; y <= yEndAligned; y += 0x10000) {
                        if (y == yEndAligned) {
                            if (yEnd == yEndAligned)
                                break;
                            rowWeight = (yEnd - yEndAligned) / 65536.0f;
                        }
                        rowP = (unsigned short *)(srcBase + (y >> 16) * srcRow);
                        rowRed = rowGreen = rowBlue = rowTotal = 0.0f;
                        colWeight = 1.0 - (xStart - xStartAligned) / 65536.0f;
                        for (x = xStartAligned; x <= xEndAligned; x += 0x10000) {
                            if (x == xEndAligned) {
                                if (xEnd == xEndAligned)
                                    break;
                                colWeight = (xEnd - xEndAligned) / 65536.0f;
                            }
                            pixel = rowP[x >> 16];
                            rowRed += ((pixel >> 10) & 0x1f) * colWeight;
                            rowGreen += ((pixel >> 5) & 0x1f) * colWeight;
                            rowBlue += (pixel & 0x1f) * colWeight;
                            rowTotal += colWeight;
                            colWeight = 1.0f;
                        }
                        red += rowWeight * rowRed;
                        green += rowWeight * rowGreen;
                        blue += rowWeight * rowBlue;
                        total += rowWeight * rowTotal;
                        rowWeight = 1.0f;
                    }
                    red /= total;
                    green /= total;
                    blue /= total;
                    *dstP = ((int32_t)red << 10) | ((int32_t)green << 5) | (int32_t)blue;
                    dstP++;
                    n--;
                } while (n != 0);
                PixAddBytes(dstP, dstRow);
                height--;
            } while (height != 0);
        } else {
            int32_t n;
            int32_t x;
            unsigned short *rowP;

            do {
                n = width;
                rowP = (unsigned short *)(srcBase + (yFrac >> 16) * rowBytes);
                x = xFrac;
                do {
                    *dstP = rowP[x >> 16];
                    dstP++;
                    x += xStep;
                    n--;
                } while (n != 0);
                yFrac += yStep;
                PixAddBytes(dstP, dstRow);
                height--;
            } while (height != 0);
        }
    }
}
#endif

// FUNCTION: EVNOVA 0x004b81e0
void CopyBitsScale24(PixMapPtr src, PixMapPtr dst, Rect *srcRect, Rect *dstRect,
                   int32_t xStep, int32_t yStep, int32_t xFrac, int32_t yFrac)
{
    int32_t width;
    int32_t height;
    int32_t srcRow;
    int32_t dstRow;
    unsigned char *srcBase;
    unsigned short *dstP;
    uint32_t pixel;
    int32_t n;
    unsigned char *rowP;
    int32_t x;

    width = dstRect->right - dstRect->left;
    height = dstRect->bottom - dstRect->top;

    srcBase = PixelAddr(src, srcRect, 3);
    srcRow = src->image.RowBytes;
    dstP = (unsigned short *)PixelAddr(dst, dstRect, 2);
    dstRow = dst->image.RowBytes - width * 2;

    if (width != 0 && height != 0) {
        do {
            n = width;
            rowP = srcBase + (yFrac >> 16) * srcRow;
            x = xFrac;
            do {
                pixel = *(uint32_t *)(rowP + (x >> 16) * 3);
                *dstP = Color555(pixel);
                dstP++;
                x += xStep;
                n--;
            } while (n != 0);
            yFrac += yStep;
            PixAddBytes(dstP, dstRow);
            height--;
        } while (height != 0);
    }
}

#define kRedBlue555 0x7c1f

// FUNCTION: EVNOVA 0x004b8300
void CopyBitsAddOver16(PixMapPtr src, PixMapPtr dst, Rect *srcRect, Rect *dstRect)
{
    int32_t width;
    int32_t height;
    int32_t srcRow;
    int32_t dstRow;
    unsigned short *srcP;
    unsigned short *dstP;
    int32_t n;
    int32_t srcPixel;

    width = dstRect->right - dstRect->left;
    height = dstRect->bottom - dstRect->top;
    srcP = (unsigned short *)PixelAddr(src, srcRect, 2);
    srcRow = src->image.RowBytes;
    srcRow -= width * 2;
    dstP = (unsigned short *)PixelAddr(dst, dstRect, 2);
    dstRow = dst->image.RowBytes - width * 2;
    if (width != 0 && height != 0) {
        do {
            n = width;
            do {
                srcPixel = *srcP;
                *dstP = (((srcPixel & kRedBlue555) + (*dstP & kRedBlue555)) & kRedBlue555)
                      + (((srcPixel & kGreen555) + (*dstP & kGreen555)) & kGreen555);
                srcP++;
                dstP++;
                n--;
            } while (n != 0);
            PixAddBytes(srcP, srcRow);
            PixAddBytes(dstP, dstRow);
            height--;
        } while (height != 0);
    }
}

// FUNCTION: EVNOVA 0x004b8400
void CopyBitsAdMax16(PixMapPtr src, PixMapPtr dst, Rect *srcRect, Rect *dstRect)
{
    int32_t width;
    int32_t height;
    int32_t srcRow;
    int32_t dstRow;
    unsigned short *srcP;
    unsigned short *dstP;
    int32_t n;
    uint32_t d;
    uint32_t dr;
    uint32_t dg;
    uint32_t db;
    uint32_t g;
    uint32_t r;
    uint32_t b;
    uint32_t s;

    width = dstRect->right - dstRect->left;
    height = dstRect->bottom - dstRect->top;
    srcP = (unsigned short *)PixelAddr(src, srcRect, 2);
    srcRow = src->image.RowBytes - width * 2;
    dstP = (unsigned short *)PixelAddr(dst, dstRect, 2);
    dstRow = dst->image.RowBytes - width * 2;
    if (width != 0 && height != 0) {
        do {
            n = width;
            do {
                d = *dstP;
                s = *srcP;
                r = s & kRed555;
                g = s & kGreen555;
                dr = d & kRed555;
                dg = d & kGreen555;
                b = s & kBlue555;
                db = d & kBlue555;
                if (g <= dg)
                    g = dg;
                if (r <= dr)
                    r = dr;
                if (b <= db)
                    b = db;
                *dstP = r + g + b;
                srcP++;
                dstP++;
                n--;
            } while (n != 0);
            PixAddBytes(srcP, srcRow);
            PixAddBytes(dstP, dstRow);
            height--;
        } while (height != 0);
    }
}

/* for pairs of depths that the port leaves out */
// FUNCTION: EVNOVA 0x004b8520
void CopyBitsNone(PixMapPtr src, PixMapPtr dst, Rect *srcRect, Rect *dstRect)
{
}

typedef void (*BlitProc)(PixMapPtr srcBits, PixMapPtr dstBits,
                          Rect *srcRect, Rect *dstRect,
                          int32_t xStep, int32_t yStep, int32_t xFrac, int32_t yFrac);

/* every table holds one type of blitter, whatever parameters its own have */
#define BP (BlitProc)

/* by the source's bytes per pixel, then the destination's */
NOVA_STATIC BlitProc copyBitsProcs[5][5] = { /* 0x00575b28 same-size srcCopy */
    { NULL, NULL, NULL, NULL, NULL },
    { NULL, BP CopyBitsNone, BP CopyBitsCopy8, BP CopyBitsNone, BP CopyBitsNone },
#ifdef CEFIX /* F10.02-06 */
    { NULL, BP CopyBitsNone, BP CopyBitsCopy16, BP CopyBitsNone, BP CE_Blit16 },
    { NULL, BP CopyBitsNone, BP CE_Blit24, BP CopyBitsNone, BP CE_Blit24 },
    { NULL, BP CopyBitsNone, BP CE_Blit32, BP CopyBitsNone, BP CE_Blit32 }
#else
    { NULL, BP CopyBitsNone, BP CopyBitsCopy16, BP CopyBitsNone, BP CopyBitsNone },
    { NULL, BP CopyBitsNone, BP CopyBitsCopy24, BP CopyBitsNone, BP CopyBitsNone },
    { NULL, BP CopyBitsNone, BP CopyBitsNone, BP CopyBitsNone, BP CopyBitsNone }
#endif
};

NOVA_STATIC BlitProc scaleBitsCopyProcs[5][5] = { /* 0x00575b8c scaled srcCopy */
    { NULL, NULL, NULL, NULL, NULL },
    { NULL, BP CopyBitsNone, BP CopyBitsScale8, BP CopyBitsNone, BP CopyBitsNone },
#ifdef CEFIX /* F10.07-12 */
    { NULL, BP CopyBitsNone, BP CE_Blit16, BP CopyBitsNone, BP CE_Blit16 },
    { NULL, BP CopyBitsNone, BP CE_Blit24, BP CopyBitsNone, BP CE_Blit24 },
    { NULL, BP CopyBitsNone, BP CE_Blit32, BP CopyBitsNone, BP CE_Blit32 }
#else
#if NOVA_VER <= 10006
    { NULL, BP CopyBitsNone, BP CopyBitsScale16, BP CopyBitsNone, BP CopyBitsNone },
#else
    { NULL, BP CopyBitsNone, BP CopyBitsScale16Average, BP CopyBitsNone, BP CopyBitsNone },
#endif
    { NULL, BP CopyBitsNone, BP CopyBitsScale24, BP CopyBitsNone, BP CopyBitsNone },
    { NULL, BP CopyBitsNone, BP CopyBitsNone, BP CopyBitsNone, BP CopyBitsNone }
#endif
};

NOVA_STATIC BlitProc copyBitsAddOverProcs[5][5] = { /* 0x00575bf0 same-size addOver */
    { NULL, NULL, NULL, NULL, NULL },
    { NULL, BP CopyBitsNone, BP CopyBitsNone, BP CopyBitsNone, BP CopyBitsNone },
    { NULL, BP CopyBitsNone, BP CopyBitsAddOver16, BP CopyBitsNone, BP CopyBitsNone },
    { NULL, BP CopyBitsNone, BP CopyBitsNone, BP CopyBitsNone, BP CopyBitsNone },
    { NULL, BP CopyBitsNone, BP CopyBitsNone, BP CopyBitsNone, BP CopyBitsNone }
};

NOVA_STATIC BlitProc copyBitsAdMaxProcs[5][5] = { /* 0x00575c54 same-size adMax */
    { NULL, NULL, NULL, NULL, NULL },
    { NULL, BP CopyBitsNone, BP CopyBitsNone, BP CopyBitsNone, BP CopyBitsNone },
    { NULL, BP CopyBitsNone, BP CopyBitsAdMax16, BP CopyBitsNone, BP CopyBitsNone },
    { NULL, BP CopyBitsNone, BP CopyBitsNone, BP CopyBitsNone, BP CopyBitsNone },
    { NULL, BP CopyBitsNone, BP CopyBitsNone, BP CopyBitsNone, BP CopyBitsNone }
};

#define srcOr 1

// FUNCTION: EVNOVA 0x004b8530
void CopyBits(BitMapPtr srcBits, BitMapPtr dstBits, const Rect *srcRect,
              const Rect *dstRect, int32_t mode, RgnHandle maskRgn)
{
    Rect dst;
    Rect src;
    int32_t srcWidth;
    int32_t xStep;
    int32_t xFrac;
    int32_t yFrac;
    int32_t yStep;
    BlitProc proc;
    int32_t scaled;
    int32_t dstWidth;
#if NOVA_VER <= 10006
    int32_t delta;
#endif

    xStep = 0;
    yStep = 0;
#if NOVA_VER <= 10006
    xFrac = 0;
    yFrac = 0;
#endif
    if (srcBits == NULL || dstBits == NULL || srcRect == NULL || dstRect == NULL)
        return;

    src = *srcRect;
    dst = *dstRect;

    scaled = 1;
    srcWidth = srcRect->right - srcRect->left;
    dstWidth = dstRect->right - dstRect->left;
    if (dstWidth == srcWidth
            && dstRect->bottom - dstRect->top == srcRect->bottom - srcRect->top)
        scaled = 0;
    if ((char)scaled) {
        switch (mode) {
        case srcCopy:
            proc = scaleBitsCopyProcs[srcBits->pixelSize / 8][dstBits->pixelSize / 8];
            break;
        }
        xStep = srcWidth;
        xStep <<= 16;
        xStep /= dstWidth;
        yStep = srcRect->bottom - srcRect->top;
        yStep <<= 16;
        yStep /= dstRect->bottom - dstRect->top;
    } else {
        switch (mode) {
        case srcCopy:
            proc = copyBitsProcs[srcBits->pixelSize / 8][dstBits->pixelSize / 8];
            break;
        case srcOr:
            proc = BP CopyBitsOr8;
            break;
        case addOver:
            proc = copyBitsAddOverProcs[srcBits->pixelSize / 8][dstBits->pixelSize / 8];
            break;
        case adMax:
            proc = copyBitsAdMaxProcs[srcBits->pixelSize / 8][dstBits->pixelSize / 8];
            break;
        }
    }

#if NOVA_VER <= 10006
    if (dst.left < dstBits->bounds.left) {
        delta = dstBits->bounds.left - dst.left;
        if (!(char)scaled)
            src.left += delta;
        dst.left += delta;
        xFrac = xStep * delta;
    }
    if (dst.top < dstBits->bounds.top) {
        delta = dstBits->bounds.top - dst.top;
        if (!(char)scaled)
            src.top += delta;
        dst.top += delta;
        yFrac = yStep * delta;
    }
    if (dst.right > dstBits->bounds.right) {
        delta = dst.right - dstBits->bounds.right;
        src.right -= delta;
        dst.right -= delta;
    }
    if (dst.bottom > dstBits->bounds.bottom) {
        delta = dst.bottom - dstBits->bounds.bottom;
        src.bottom -= delta;
        dst.bottom -= delta;
    }
#else
    if (src.top < srcBits->bounds.top) {
        dst.top += ((dstRect->bottom - dstRect->top) * (srcBits->bounds.top - src.top))
                   / (srcRect->bottom - srcRect->top);
        src.top = srcBits->bounds.top;
    }
    if (src.left < srcBits->bounds.left) {
        dst.left += ((dstRect->right - dstRect->left) * (srcBits->bounds.left - src.left))
                   / (srcRect->right - srcRect->left);
        src.left = srcBits->bounds.left;
    }
    if (src.bottom > srcBits->bounds.bottom) {
        dst.bottom -= ((dstRect->bottom - dstRect->top) * (src.bottom - srcBits->bounds.bottom))
                   / (srcRect->bottom - srcRect->top);
        src.bottom = srcBits->bounds.bottom;
    }
    if (src.right > srcBits->bounds.right) {
        dst.right -= ((dstRect->right - dstRect->left) * (src.right - srcBits->bounds.right))
                   / (srcRect->right - srcRect->left);
        src.right = srcBits->bounds.right;
    }

    if (dst.top < dstBits->bounds.top) {
        src.top += ((srcRect->bottom - srcRect->top) * (dstBits->bounds.top - dst.top))
                   / (dstRect->bottom - dstRect->top);
        dst.top = dstBits->bounds.top;
    }
    if (dst.left < dstBits->bounds.left) {
        src.left += ((srcRect->right - srcRect->left) * (dstBits->bounds.left - dst.left))
                   / (dstRect->right - dstRect->left);
        dst.left = dstBits->bounds.left;
    }
    if (dst.bottom > dstBits->bounds.bottom) {
        src.bottom -= ((srcRect->bottom - srcRect->top) * (dst.bottom - dstBits->bounds.bottom))
                   / (dstRect->bottom - dstRect->top);
        dst.bottom = dstBits->bounds.bottom;
    }
    if (dst.right > dstBits->bounds.right) {
        src.right -= ((srcRect->right - srcRect->left) * (dst.right - dstBits->bounds.right))
                   / (dstRect->right - dstRect->left);
        dst.right = dstBits->bounds.right;
    }

    xFrac = xStep >> 1;
    yFrac = yStep >> 1;
#endif

    if (dst.left >= dst.right || dst.top >= dst.bottom)
        return;
    if (src.left < srcBits->bounds.left || src.top < srcBits->bounds.top
            || src.right > srcBits->bounds.right
            || src.bottom > srcBits->bounds.bottom)
        return;

#if NOVA_VER <= 10006
    xFrac += xStep >> 1;
    yFrac += yStep >> 1;
#endif
    proc(srcBits, dstBits, &src, &dst, xStep, yStep, xFrac, yFrac);
}

// FUNCTION: EVNOVA 0x004b8a70
BitMapPtr GetPortBitMapForCopyBits(CGrafPtr port)
{
#if NOVA_VER <= 10006
    return &port->pix;
#else
    BitMapPtr bits;

    if (port == NULL)
        bits = NULL;
    else
        bits = &port->pix;
    return bits;
#endif
}

// FUNCTION: EVNOVA 0x004b8a90
void SetPort(GrafPtr port)
{
    CurrentGrafPort = port;
}

// FUNCTION: EVNOVA 0x004b8aa0
void GetPort(GrafPtr *port)
{
    *port = CurrentGrafPort;
}

/* the Mac's ShowWindow: Win32 has that name. Empty: dialogs are drawn into the game's one window */
#undef ShowMacWindow
// FUNCTION: EVNOVA 0x004b8ab0
void ShowMacWindow(void *arg)
{
}

/* empty, as ShowMacWindow */
// FUNCTION: EVNOVA 0x004b8ac0
void HideWindow(WindowRef window)
{
}

/* empty, as ShowMacWindow */
// FUNCTION: EVNOVA 0x004b8ad0
void DisposeWindow(WindowRef window)
{
}

#if NOVA_VER <= 10006
// WIN106: 0x004d6ed0
void (SelectWindow)(CWindowPtr window)
{
}

// WIN106: 0x004d6ee0
void (BringToFront)(CWindowPtr window)
{
}
#endif

CGrafPort windowPort;
#if NOVA_VER > 10006
RGBColor blackRGB;
#endif
char paramString0[256];
char paramString1[256];
char paramString2[256];
char paramString3[256];
unsigned char gammaLUT[32];

// FUNCTION: EVNOVA 0x004b8ae0
CGrafPtr OpenGamePort(Rect *bounds, const unsigned char *title)
{
    memset(&windowPort, 0, sizeof(windowPort));
#if NOVA_VER > 10006
    if (Win95MainWindow != NULL) {
        MoveWindow((HWND)Win95MainWindow, bounds->left, bounds->top,
                   bounds->right - bounds->left, bounds->bottom - bounds->top, 1);
        UpdateWindow((HWND)Win95MainWindow);
        SetFocus((HWND)Win95MainWindow);
    }
#endif
    LockVideoPage();
    windowPort.pnSize.h = windowPort.pnSize.v = 1;
    windowPort.pix.pixelSize = PixelSizeOf(VideoColorDepth);
    windowPort.pix.bounds = *bounds;
    windowPort.pix.image.ImagePtr = VideoPointer;
    windowPort.pix.image.Width = ScreenWidth;
    windowPort.pix.image.Height = ScreenHeight;
    windowPort.pix.image.RowBytes = VideoWidth;
    windowPort.pix.image.DataType = VideoColorDepth;
    windowPort.pix.hdc = (Win95MainWindow != NULL) ? GetDC((HWND)Win95MainWindow) : 0;
    CurrentGrafPort = &windowPort;
    return &windowPort;
}

/* the window's DC, given back while the video mode changes and taken again after it */
// FUNCTION: EVNOVA 0x004b8c20
void ReleaseScreenDC(void)
{
    HDC dc;

    dc = windowPort.pix.hdc;
    if (dc != NULL)
        ReleaseDC((HWND)Win95MainWindow, dc);
}

// FUNCTION: EVNOVA 0x004b8c40
void AcquireScreenDC(void)
{
    HDC dc;

    LockVideoPage();
    windowPort.pix.image.ImagePtr = VideoPointer;
    windowPort.pix.image.RowBytes = VideoWidth;
    if (Win95MainWindow != NULL)
        dc = GetDC((HWND)Win95MainWindow);
    else
        dc = NULL;
    windowPort.pix.hdc = dc;
    if (gSpriteWorld != NULL)
        SWWindowMoved(gSpriteWorld);
}

// FUNCTION: EVNOVA 0x004b8ca0
void GetIndString(unsigned char *str, int strListID, int index)
{
    Handle h;
    unsigned char *entry;
    unsigned short count;
    unsigned char *base;

    str[0] = 0;
#if NOVA_VER > 10006
#ifndef CEFIX /* F32.01 */
    GetIniIndString((char *)str, strListID, index); /* the ini file's string goes first */
    if (str[0] != 0) {
        CtoPstr((char *)str);
        return;
    }
#endif
#endif
    h = GetResource(kStringListType, strListID);
    if (h == NULL)
        return;
    LockAHandle(h);
    base = (unsigned char *)*h;
    entry = base;
    count = SwapEndianShort(&((StringListRec *)base)->count);
    entry += 2;
#if NOVA_VER <= 10006
    if (index <= count) {
#else
    if (index != 0 && index <= count) {
#endif
        while (--index != 0)
            entry += *entry + 1;
        memcpy(str, entry, *entry + 1);
    }
    UnlockAHandle(h);
    ReleaseResource(h);
}

// FUNCTION: EVNOVA 0x004b8d50
void OffsetRect(Rect *r, int dh, int dv)
{
    if (r == NULL)
        return;
    r->left += dh;
    r->right += dh;
    r->top += dv;
    r->bottom += dv;
}

// FUNCTION: EVNOVA 0x004b8d80
void SetRect(Rect *r, int left, int top, int right, int bottom)
{
    if (!r)
        return;
    r->left = left;
    r->top = top;
    r->right = right;
    r->bottom = bottom;
}

// FUNCTION: EVNOVA 0x004b8dc0
void InsetRect(Rect *r, int dh, int dv)
{
    if (r == NULL)
        return;
    r->left += dh;
    r->right -= dh;
    r->top += dv;
    r->bottom -= dv;
}

// FUNCTION: EVNOVA 0x004b8df0
int SectRect(const Rect *a, const Rect *b, Rect *dst)
{
    int meet;
    int edge;
    int other;
    Rect scratch;

    if (dst == NULL)
        dst = &scratch;

    edge = a->left;
    other = b->left;
    if (edge < other)
        edge = other;
    dst->left = edge;

    edge = a->right;
    other = b->right;
    if (edge >= other)
        edge = other;
    dst->right = edge;

    edge = a->top;
    other = b->top;
    if (edge < other)
        edge = other;
    dst->top = edge;

    edge = a->bottom;
    other = b->bottom;
    if (edge >= other)
        edge = other;
    dst->bottom = edge;

    meet = 1;
    if (dst->left >= dst->right || dst->top >= dst->bottom) {
        meet = 0;
        dst->left = 0;
        dst->right = 0;
        dst->top = 0;
        dst->bottom = 0;
    }
    return meet;
}

// FUNCTION: EVNOVA 0x004b8e90
int PtInRect(int h, int v, const Rect *r)
{
    int inside;

    inside = 0;
    if (h < r->right && h >= r->left && v < r->bottom && v >= r->top)
        inside = 1;
    return inside;
}

// FUNCTION: EVNOVA 0x004b8ed0
PicHandle LoadPictResource(int picID, char gamma)
{
    char **h;
    PicHandle img;
    int32_t err;
    int32_t advance;
    unsigned char *p;
    unsigned short pix;
    int32_t bytes;
    int32_t pixels;
    int32_t rows;

    h = GetResource(kPictType, picID);
    if (h != NULL) {
        img = (Image_t *)AllocAPointer(sizeof(Image_t));
        LockAHandle(h);
        err = ImageParsePict(img, (unsigned char *)*h);
        UnlockAHandle(h);
        ReleaseResource(h);
        if (err != 0) {
            DeallocAPointer(img);
            return NULL;
        }
        if (gamma != 0 && img->Width != 0 && img->Height != 0) {
            switch (PixelSizeOf(img->DataType)) {
            case 8:
                p = img->PalettePtr;
                if (p != NULL) {
                    bytes = 256 * 3;
                    do {
                        *p = gammaLUT[(*p >> 3) & 0x1f] << 3;
                        p++;
                    } while (--bytes != 0);
                }
                break;
            case 16:
                p = img->ImagePtr;
                advance = img->RowBytes - img->Width * 2;
                rows = img->Height;
                do {
                    pixels = img->Width;
                    do {
                        pix = *(unsigned short *)p;
                        pix = (gammaLUT[(pix >> 10) & 0x1f] << 10)
                              + (gammaLUT[(pix >> 5) & 0x1f] << 5)
                              + gammaLUT[pix & 0x1f];
                        *(unsigned short *)p = pix;
                        p += 2;
                    } while (--pixels != 0);
                    p += advance;
                } while (--rows != 0);
                break;
            case 24:
                p = img->ImagePtr;
                advance = img->RowBytes - img->Width * 3;
                rows = img->Height;
                do {
                    bytes = img->Width * 3;
                    do {
                        *p = gammaLUT[(*p >> 3) & 0x1f] << 3;
                        p++;
                    } while (--bytes != 0);
                    p += advance;
                } while (--rows != 0);
                break;
            }
        }
        return img;
    }
    return NULL;
}

// FUNCTION: EVNOVA 0x004b9050
PicHandle GetPicture(int picID)
{
#ifdef CEFIX /* F10.01 */
    return LoadPictResource(picID, 0);
#else
    return LoadPictResource(picID, 1);
#endif
}

// FUNCTION: EVNOVA 0x004b9060
PicHandle GetPictureNoGamma(int picID)
{
    return LoadPictResource(picID, 0);
}

// FUNCTION: EVNOVA 0x004b9070
void DrawPicHandle(PicHandle pic, const Rect *dstRect)
{
    PixMap src;

    if (pic == NULL || dstRect == NULL)
        return;
    if (CurrentGrafPort == NULL)
        return;

    SetRect(&src.bounds, 0, 0, pic->Width, pic->Height);
    src.pixelSize = PixelSizeOf(pic->DataType);
    src.image = *pic;
    CopyBits(&src, GetPortBitMapForCopyBits(CurrentGrafPort),
             &src.bounds, dstRect, srcCopy, NULL);
}

// FUNCTION: EVNOVA 0x004b9130
void QDReleaseResource(PicHandle pic)
{
    ImageDelete(pic);
}

// FUNCTION: EVNOVA 0x004b9140
void QDGetPictureBounds(PicHandle pic, Rect *r)
{
    SetRect(r, 0, 0, pic->Width, pic->Height);
}

// FUNCTION: EVNOVA 0x004b9160
RgnHandle GetPortVisRgn(CGrafPtr port)
{
    return NULL;
}

// FUNCTION: EVNOVA 0x004b9170
RgnHandle GetCWindowVisRgn(CWindowPtr window)
{
    return 0;
}

// FUNCTION: EVNOVA 0x004b9180
void CopyMaskScale16(PixMapPtr srcBits, PixMapPtr maskBits, PixMapPtr dstBits,
                   Rect *srcRect, Rect *maskRect, Rect *dstRect,
                   int32_t xStep, int32_t yStep, int32_t xFrac, int32_t yFrac)
{
    int width;
    int height;
    unsigned short *dstP;
    int srcRow;
    int n;
    unsigned short *srcRowP;
    unsigned short *maskRowP;
    int dstRow;
    int maskRow;
    int32_t x;
    unsigned char *srcBase;
    unsigned char *maskBase;

    width = dstRect->right - dstRect->left;
    height = dstRect->bottom - dstRect->top;

    srcRow = srcBits->image.RowBytes;
#if NOVA_VER <= 10006
    srcBase = srcBits->image.ImagePtr
        + srcRect->top * srcRow
        + srcRect->left * 2;
#else
    srcBase = srcBits->image.ImagePtr
        + (srcRect->top - srcBits->bounds.top) * srcRow
        + (srcRect->left - srcBits->bounds.left) * 2;
#endif

    maskRow = maskBits->image.RowBytes;
#if NOVA_VER <= 10006
    maskBase = maskBits->image.ImagePtr
        + maskRect->top * maskRow
        + maskRect->left * 2;

    dstP = (unsigned short *)(dstBits->image.ImagePtr
        + dstRect->top * dstBits->image.RowBytes
        + dstRect->left * 2);
#else
    maskBase = maskBits->image.ImagePtr
        + (maskRect->top - maskBits->bounds.top) * maskRow
        + (maskRect->left - maskBits->bounds.left) * 2;

    dstP = (unsigned short *)(dstBits->image.ImagePtr
        + (dstRect->top - dstBits->bounds.top) * dstBits->image.RowBytes
        + (dstRect->left - dstBits->bounds.left) * 2);
#endif
    dstRow = dstBits->image.RowBytes - width * 2;

    if (width != 0 && height != 0) {
        do {
            n = width;
            srcRowP = (unsigned short *)(srcBase + (yFrac >> 16) * srcRow);
            maskRowP = (unsigned short *)(maskBase + (yFrac >> 16) * maskRow);
            x = xFrac;
            do {
                if (maskRowP[x >> 16] == 0)
                    *dstP = srcRowP[x >> 16];
                dstP++;
                x += xStep;
                n--;
            } while (n != 0);
            yFrac += yStep;
            PixAddBytes(dstP, dstRow);
            height--;
        } while (height != 0);
    }
}

// FUNCTION: EVNOVA 0x004b92d0
void CopyMask16(PixMapPtr srcBits, PixMapPtr maskBits, PixMapPtr dstBits,
                Rect *srcRect, Rect *maskRect, Rect *dstRect)
{
    int32_t srcRow;
    int32_t width;
    int32_t height;
    int32_t maskRow;
    int32_t dstRow;
    unsigned short *srcP;
    unsigned short *maskP;
    unsigned short *dstP;
    int32_t n;

    width = dstRect->right - dstRect->left;
    height = dstRect->bottom - dstRect->top;

    srcP = (unsigned short *)PixelAddr(srcBits, srcRect, 2);
    srcRow = srcBits->image.RowBytes - width * 2;

    maskP = (unsigned short *)PixelAddr(maskBits, maskRect, 2);
    maskRow = maskBits->image.RowBytes - width * 2;

    dstP = (unsigned short *)PixelAddr(dstBits, dstRect, 2);
    dstRow = dstBits->image.RowBytes - width * 2;

    if (width != 0 && height != 0) {
        do {
            n = width;
            do {
                if (*maskP == 0)
                    *dstP = *srcP;
                srcP++;
                maskP++;
                dstP++;
            } while (--n != 0);
            PixAddBytes(srcP, srcRow);
            PixAddBytes(maskP, maskRow);
            PixAddBytes(dstP, dstRow);
            height--;
        } while (height != 0);
    }
}

/* for pairs of depths that the port leaves out */
// FUNCTION: EVNOVA 0x004b9400
void CopyMaskNone(PixMapPtr src, PixMapPtr mask, PixMapPtr dst,
                  Rect *srcRect, Rect *maskRect, Rect *dstRect)
{
}

typedef void (*BlitMaskProc)(PixMapPtr srcBits, PixMapPtr maskBits,
                             PixMapPtr dstBits, Rect *srcRect, Rect *maskRect,
                             Rect *dstRect, int32_t xStep, int32_t yStep,
                             int32_t xFrac, int32_t yFrac);

#define MP (BlitMaskProc)

/* the same two indexes; the mask's depth is ignored */
NOVA_STATIC BlitMaskProc copyMaskProcs[5][5] = { /* 0x00575cb8 */
    { NULL, NULL, NULL, NULL, NULL },
    { NULL, MP CopyMaskNone, MP CopyMaskNone, MP CopyMaskNone, MP CopyMaskNone },
#ifdef CEFIX /* F10.13 */
    { NULL, MP CopyMaskNone, MP CopyMask16, MP CopyMaskNone, MP CE_Blit16Mask },
#else
    { NULL, MP CopyMaskNone, MP CopyMask16, MP CopyMaskNone, MP CopyMaskNone },
#endif
    { NULL, MP CopyMaskNone, MP CopyMaskNone, MP CopyMaskNone, MP CopyMaskNone },
    { NULL, MP CopyMaskNone, MP CopyMaskNone, MP CopyMaskNone, MP CopyMaskNone }
};

NOVA_STATIC BlitMaskProc scaleMaskProcs[5][5] = { /* 0x00575d1c */
    { NULL, NULL, NULL, NULL, NULL },
    { NULL, MP CopyMaskNone, MP CopyMaskNone, MP CopyMaskNone, MP CopyMaskNone },
#ifdef CEFIX /* F10.14-15 */
    { NULL, MP CopyMaskNone, MP CE_Blit16Mask, MP CopyMaskNone, MP CE_Blit16Mask },
#else
    { NULL, MP CopyMaskNone, CopyMaskScale16, MP CopyMaskNone, MP CopyMaskNone },
#endif
    { NULL, MP CopyMaskNone, MP CopyMaskNone, MP CopyMaskNone, MP CopyMaskNone },
    { NULL, MP CopyMaskNone, MP CopyMaskNone, MP CopyMaskNone, MP CopyMaskNone }
};

// FUNCTION: EVNOVA 0x004b9410
void CopyMask(BitMapPtr srcBits, BitMapPtr maskBits, BitMapPtr dstBits,
              const Rect *srcRect, const Rect *maskRect, const Rect *dstRect)
{
    Rect mask;
    Rect src;
    Rect dst;
    BlitMaskProc proc;
    int32_t srcWidth;
    int32_t dstWidth;
    int32_t yFrac;
    int32_t xFrac;
    int32_t yStep;
    int32_t xStep;
    int32_t delta;

    xStep = 0;
    yStep = 0;
    xFrac = 0;
    yFrac = 0;
    if (srcBits == NULL || maskBits == NULL || dstBits == NULL
            || srcRect == NULL || maskRect == NULL || dstRect == NULL)
        return;

    src = *srcRect;
    mask = *maskRect;
    dst = *dstRect;

    srcWidth = srcRect->right - srcRect->left;
    dstWidth = dstRect->right - dstRect->left;
    if (dstWidth != srcWidth
            || dstRect->bottom - dstRect->top
                   != srcRect->bottom - srcRect->top) {
        proc = scaleMaskProcs[srcBits->pixelSize / 8][dstBits->pixelSize / 8];
        xStep = srcWidth;
        xStep <<= 16;
        xStep /= dstWidth;
        yStep = srcRect->bottom - srcRect->top;
        yStep <<= 16;
        yStep /= dstRect->bottom - dstRect->top;
    } else {
        proc = copyMaskProcs[srcBits->pixelSize / 8][dstBits->pixelSize / 8];
    }

    if (dst.left < dstBits->bounds.left) {
        delta = dstBits->bounds.left - dst.left;
        src.left += delta;
        mask.left += delta;
        dst.left += delta;
        xFrac = xStep * delta;
    }
    if (dst.top < dstBits->bounds.top) {
        delta = dstBits->bounds.top - dst.top;
        src.top += delta;
        mask.top += delta;
        dst.top += delta;
        /* BUG: the top clip scales by xStep, not yStep */
        yFrac = xStep * delta;
    }
    if (dst.right > dstBits->bounds.right) {
        delta = dst.right - dstBits->bounds.right;
        dst.right -= delta;
    }
    if (dst.bottom > dstBits->bounds.bottom) {
        delta = dst.bottom - dstBits->bounds.bottom;
        dst.bottom -= delta;
    }

    if (dst.left >= dst.right || dst.top >= dst.bottom)
        return;
    if (src.left < srcBits->bounds.left || src.top < srcBits->bounds.top
            || src.right > srcBits->bounds.right
            || src.bottom > srcBits->bounds.bottom)
        return;
    if (mask.left < maskBits->bounds.left || mask.top < maskBits->bounds.top
            || mask.right > maskBits->bounds.right
            || mask.bottom > maskBits->bounds.bottom)
        return;

    proc(srcBits, maskBits, dstBits, &src, &mask, &dst,
         xStep, yStep, xFrac, yFrac);
}

// FUNCTION: EVNOVA 0x004b9790
void Line(short dh, short dv)
{
    if (CurrentGrafPort == NULL)
        return;
    LineTo(CurrentGrafPort->pnLoc.h + dh, CurrentGrafPort->pnLoc.v + dv);
}

/* counts the rows in y0, which nobody needs once p is known */
#define PlotPen(p) \
    { \
        q = p; \
        y0 = penH; \
        do { \
            n = penW; \
            if (n > 1) { \
                do { \
                    *(uint32_t *)q = color32; \
                    q += 2; \
                    n -= 2; \
                } while (n > 1); \
            } \
            if (n != 0) { \
                *q = color32; \
                q++; \
            } \
            PixAddBytes(q, rowAdvance); \
            y0--; \
        } while (y0 != 0); \
    }

// FUNCTION: EVNOVA 0x004b97e0
void LineTo(short h, short v)
{
    int x0;
    int y0;
    int x1;
    unsigned int color32;
    unsigned int penW;
    int penH;
    char wide;
    short boundsTop;
    int clipTop;
    int clipLeft;
    int clipBottom;
    int clipRight;
    int y1;
    unsigned int dx;
    unsigned int dy;
    int xStep;
    int yStep;
    unsigned short *p;
    int rowAdvance;
    unsigned short *q;
    unsigned int n;
    unsigned int err;
    unsigned int count;
    int skipped;
    int nRows;
    int j;
    int i;

    x1 = h;
    y1 = v;
    if (CurrentGrafPort == NULL)
        return;
    x0 = CurrentGrafPort->pnLoc.h;
    y0 = CurrentGrafPort->pnLoc.v;
    if (x0 > x1)
        x0 -= 1;
    else if (x0 != x1)
        x1 -= 1;
    if (y0 > y1)
        y0 -= 1;
    else if (y0 != y1)
        y1 -= 1;

    color32 = (gammaLUT[CurrentGrafPort->foreColor.red >> 11] << 10) |
              (gammaLUT[CurrentGrafPort->foreColor.green >> 11] << 5) |
              gammaLUT[CurrentGrafPort->foreColor.blue >> 11];
    color32 |= color32 << 16;

    penW = CurrentGrafPort->pnSize.h;
    penH = CurrentGrafPort->pnSize.v;
    if (y0 > y1) {
        j = x0;
        x0 = x1;
        x1 = j;
        i = y0;
        y0 = y1;
        y1 = i;
    }
    boundsTop = CurrentGrafPort->pix.bounds.top;
    clipTop = boundsTop;
    clipLeft = CurrentGrafPort->pix.bounds.left;
    clipBottom = CurrentGrafPort->pix.bounds.bottom;
    clipRight = CurrentGrafPort->pix.bounds.right;
    wide = penW > 1;
    if (wide) {
        clipTop += penH - 1;
        clipBottom -= penH - 1;
        clipLeft += penW - 1;
        clipRight -= penW - 1;
    }
    /* BUG: the clip rejections return without moving the pen to (h, v) */
    if (y1 < clipTop || y0 >= clipBottom)
        return;

    dx = x1 - x0;
    if ((int)dx < 0) {
        dx = -dx;
        xStep = -2;
        if (x0 < clipLeft || x1 >= clipRight)
            return;
    } else {
        if (x1 < clipLeft || x0 >= clipRight)
            return;
        xStep = 2;
    }
    yStep = CurrentGrafPort->pix.image.RowBytes;
    dy = y1 - y0;
#if NOVA_VER <= 10006
    p = (unsigned short *)(CurrentGrafPort->pix.image.ImagePtr
                           + CurrentGrafPort->pix.image.RowBytes * y0
                           + x0 * 2);
#else
    p = (unsigned short *)(CurrentGrafPort->pix.image.ImagePtr +
        (y0 - boundsTop) * CurrentGrafPort->pix.image.RowBytes +
        (x0 - CurrentGrafPort->pix.bounds.left) * 2);
#endif
    if (wide)
        rowAdvance = CurrentGrafPort->pix.image.RowBytes - penW * 2;

    if (dx >= dy) {
        if (dx == 0) {
            if (wide) {
                PlotPen(p);
            } else {
                *p = color32;
            }
            return;
        }
        err = dx >> 1;
        count = dx;
        skipped = 0;
        if (xStep > 0) {
            if (x0 < clipLeft) {
                i = clipLeft - x0;
                err += i * dy;
                p += i;
                count -= i;
                j = err / dx;
                err = err % dx;
                PixAddBytes(p, yStep * j);
                y0 += j;
            }
            if (x1 >= clipRight) {
                skipped = (x1 - clipRight) + 1;
                count -= skipped;
            }
        } else {
            if (x0 >= clipRight) {
                i = (x0 - clipRight) + 1;
                err += i * dy;
                p -= i;
                count -= i;
                j = err / dx;
                err = err % dx;
                PixAddBytes(p, yStep * j);
                y0 += j;
            }
            if (x1 < clipLeft) {
                skipped = clipLeft - x1;
                count -= skipped;
            }
        }
        if (y0 < clipTop) {
            i = clipTop - y0;
            i *= dx;
            i -= err;
            nRows = i / dy + 1;
            err += nRows * dy;
            PixAddBytes(p, nRows * xStep);
            count -= nRows;
            nRows = err / dx;
            err = err % dx;
            PixAddBytes(p, yStep * nRows);
        }
        if (y1 >= clipBottom) {
            int nRows;

            i = y1 - clipBottom + 1;
            i *= dx;
            i -= err;
            nRows = i / dy + 1;
            if (nRows > skipped)
                count -= nRows - skipped;
        }
        if ((int)count >= 0) {
            if (wide) {
                PlotPen(p);
                if (count != 0) {
                    do {
                        err += dy;
                        if (err >= dx) {
                            err -= dx;
                            PixAddBytes(p, yStep);
                        }
                        PixAddBytes(p, xStep);
                        PlotPen(p);
                    } while (--count != 0);
                }
            } else {
                *p = color32;
                if (count != 0) {
                    do {
                        err += dy;
                        if (err >= dx) {
                            err -= dx;
                            PixAddBytes(p, yStep);
                        }
                        PixAddBytes(p, xStep);
                        *p = color32;
                    } while (--count != 0);
                }
            }
        }
        /* BUG: the x-major walk returns without moving the pen to (h, v) */
        return;
    }

    err = dy >> 1;
    count = dy;
    if (xStep > 0) {
        if (x0 < clipLeft) {
            int nRows;

            i = clipLeft - x0;
            i *= dy;
            i -= err;
            nRows = i / dx + 1;
            y0 += nRows;
            err += nRows * dx;
            PixAddBytes(p, nRows * yStep);
            count -= nRows;
            j = err / dy;
            err = err % dy;
            PixAddBytes(p, xStep * j);
        }
        if (x1 >= clipRight) {
            int nRows;

            i = x1 - clipRight + 1;
            i *= dy;
            i -= err;
            nRows = i / dx + 1;
            count -= nRows;
            y1 -= nRows;
        }
    } else {
        if (x0 >= clipRight) {
            int nRows;

            i = x0 - clipRight + 1;
            i *= dy;
            i -= err;
            nRows = i / dx + 1;
            y0 += nRows;
            err += nRows * dx;
            PixAddBytes(p, nRows * yStep);
            count -= nRows;
            j = err / dy;
            err = err % dy;
            PixAddBytes(p, xStep * j);
        }
        if (x1 < clipLeft) {
            int nRows;

            i = clipLeft - x1;
            i *= dy;
            i -= err;
            nRows = i / dx + 1;
            count -= nRows;
            y1 -= nRows;
        }
    }
    if (y0 < clipTop) {
        nRows = clipTop - y0;
        err += nRows * dx;
        PixAddBytes(p, nRows * yStep);
        count -= nRows;
        j = err / dy;
        err = err % dy;
        PixAddBytes(p, xStep * j);
    }
    if (y1 >= clipBottom)
        count -= (y1 - clipBottom) + 1;
    if ((int)count >= 0) {
        if (wide) {
            PlotPen(p);
            if (count != 0) {
                do {
                    err += dx;
                    if (err >= dy) {
                        err -= dy;
                        PixAddBytes(p, xStep);
                    }
                    PixAddBytes(p, yStep);
                    PlotPen(p);
                } while (--count != 0);
            }
        } else {
            *p = color32;
            if (count != 0) {
                do {
                    err += dx;
                    if (err >= dy) {
                        err -= dy;
                        PixAddBytes(p, xStep);
                    }
                    PixAddBytes(p, yStep);
                    *p = color32;
                } while (--count != 0);
            }
        }
    }
    CurrentGrafPort->pnLoc.h = h;
    CurrentGrafPort->pnLoc.v = v;
}

// FUNCTION: EVNOVA 0x004ba2f0
void MoveTo(short h, short v)
{
#ifdef CEFIX /* F12.83 */
    CE_MoveTo(h, v);
#else
    if (CurrentGrafPort == NULL)
        return;
    CurrentGrafPort->pnLoc.h = h;
    CurrentGrafPort->pnLoc.v = v;
#endif
}

// FUNCTION: EVNOVA 0x004ba320
void PenSize(short width, short height)
{
    if (CurrentGrafPort == NULL)
        return;
    CurrentGrafPort->pnSize.h = width;
    CurrentGrafPort->pnSize.v = height;
}

#define PlotOvalPoint(h, v) \
    { \
        px = h; \
        py = v; \
        if (px >= left && px < right && py >= top && py < bottom) \
            *(unsigned short *)(base + rowBytes * py + px * 2) = colour; \
    }

/* BUG: q moves one pixel for a store of two, so about half of fw is painted; an odd last pixel is a byte
   store, half a pixel; and q starts from py in every pass, so one row is painted again and again */
#define PlotOvalPen(h, v) \
    { \
        fh = penH; \
        fw = penW; \
        px = h; \
        py = v; \
        if (py < top) { \
            fh -= top - py; \
            py = top; \
        } \
        if (py + fh >= bottom) \
            fh = bottom - py; \
        if (px < left) { \
            fw -= left - px; \
            px = left; \
        } \
        if (px + fw >= right) \
            fw = right - px; \
        if (fh > 0 && fw > 0) { \
            do { \
                q = (unsigned short *)(base + rowBytes * py) + px; \
                n = fw; \
                if (n > 1) { \
                    do { \
                        *(uint32_t *)q = colour; \
                        q++; \
                        n -= 2; \
                    } while (n > 1); \
                } \
                if (n != 0) \
                    *(unsigned char *)q = colour; \
                fh--; \
            } while (fh != 0); \
        } \
    }

// FUNCTION: EVNOVA 0x004ba350
void FrameOval(const Rect *r)
{
    int top;
    char thick;
    int rowBytes;
    int penW;
    unsigned char *base;
    int bottom;
    int penH;
    int right;
    int cx;
    int cy;
    uint32_t colour;
    int left;
    int x;
    int d;
    int y;
    int radius;

    if (CurrentGrafPort == NULL)
        return;
    left = CurrentGrafPort->pix.bounds.left;
    top = CurrentGrafPort->pix.bounds.top;
    bottom = CurrentGrafPort->pix.bounds.bottom;
    right = CurrentGrafPort->pix.bounds.right;
    if (r->right < left || r->left > right ||
        r->bottom < top || r->top > bottom)
        return;

    penW = CurrentGrafPort->pnSize.h;
    penH = CurrentGrafPort->pnSize.v;
    thick = (penW != 1 || penH != 1);

    radius = (r->bottom - r->top) / 2;
    x = 0;
    y = radius;
    d = 1 - radius;
    cx = (r->right + r->left) / 2;
    cy = (r->top + r->bottom) / 2;
    rowBytes = CurrentGrafPort->pix.image.RowBytes;
    base = CurrentGrafPort->pix.image.ImagePtr;
    colour = (gammaLUT[CurrentGrafPort->foreColor.red >> 11] << 10) |
             (gammaLUT[CurrentGrafPort->foreColor.green >> 11] << 5) |
             gammaLUT[CurrentGrafPort->foreColor.blue >> 11];
    colour |= colour << 16;

    while (y >= x) {
        unsigned short *q;
        int px;
        int py;
        int n;
        int fw;
        int fh;

        if (!thick) {
            PlotOvalPoint(cx + x, cy + y);
            PlotOvalPoint(cx + x, cy - y);
            PlotOvalPoint(cx - x, cy + y);
            PlotOvalPoint(cx - x, cy - y);
            PlotOvalPoint(cx + y, cy + x);
            PlotOvalPoint(cx + y, cy - x);
            PlotOvalPoint(cx - y, cy + x);
            PlotOvalPoint(cx - y, cy - x);
        } else {
            PlotOvalPen(cx + x, cy + y);
            PlotOvalPen(cx + x, cy - y);
            PlotOvalPen(cx - x, cy + y);
            PlotOvalPen(cx - x, cy - y);
            PlotOvalPen(cx + y, cy + x);
            PlotOvalPen(cx + y, cy - x);
            PlotOvalPen(cx - y, cy + x);
            PlotOvalPen(cx - y, cy - x);
        }

        if (d < 0)
            d += 2 * x + 3;
        else {
            d += 2 * (x - y) + 5;
            y--;
        }
        x++;
    }
}

/* BUG: clips to column 0, not to left; the span is [px0, px1), so the clip on the right drops a column */
#define FillOvalSpan(h0, h1, v) \
    { \
        py = v; \
        px0 = h0; \
        px1 = h1; \
        if (py >= top && py < bottom && px0 < right && px1 >= left) { \
            if (px0 < left) \
                px0 = 0; \
            if (px1 >= right) \
                px1 = right - 1; \
            if (px0 != px1) { \
                int w; \
                unsigned short *q; \
 \
                w = px1 - px0; \
                q = (unsigned short *)(base + rowBytes * py + px0 * 2); \
                if (w > 1) { \
                    do { \
                        *(uint32_t *)q = colour; \
                        q += 2; \
                        w -= 2; \
                    } while (w > 1); \
                } \
                if (w != 0) \
                    *q = colour; \
            } \
        } \
    }

// FUNCTION: EVNOVA 0x004bb260
void PaintOval(const Rect *r)
{
    int left;
    int top;
    int right;
    int bottom;
    int rowBytes;
    unsigned char *base;
    uint32_t colour;
    int x;
    int y;
    int d;
    int radius;
    int cx;
    int cy;

    if (CurrentGrafPort == NULL)
        return;
    radius = (r->bottom - r->top) / 2;
    x = 0;
    y = radius;
    d = 1 - radius;
    cx = (r->right + r->left) / 2;
    cy = (r->top + r->bottom) / 2;
    left = CurrentGrafPort->pix.bounds.left;
    top = CurrentGrafPort->pix.bounds.top;
    bottom = CurrentGrafPort->pix.bounds.bottom;
    right = CurrentGrafPort->pix.bounds.right;
    rowBytes = CurrentGrafPort->pix.image.RowBytes;
    base = CurrentGrafPort->pix.image.ImagePtr;
    colour = (gammaLUT[CurrentGrafPort->foreColor.red >> 11] << 10) |
             (gammaLUT[CurrentGrafPort->foreColor.green >> 11] << 5) |
             gammaLUT[CurrentGrafPort->foreColor.blue >> 11];
    colour |= colour << 16;

    while (y >= x) {
        int px0;
        int px1;
        int py;

        FillOvalSpan(cx - x, cx + x, cy + y);
        FillOvalSpan(cx - x, cx + x, cy - y);
        FillOvalSpan(cx - y, cx + y, cy + x);
        FillOvalSpan(cx - y, cx + y, cy - x);

        if (d < 0)
            d += 2 * x + 3;
        else {
            d += 2 * (x - y) + 5;
            y--;
        }
        x++;
    }
}

// FUNCTION: EVNOVA 0x004bb860
#if NOVA_VER > 10006
char RectInRgn(const Rect *r, RgnHandle rgn)
{
    return 1;
}
#endif

/* the bitmap's row 0 is the top one; 16 bits are 555, so that port's depth is 15 */
// FUNCTION: EVNOVA 0x004bb870
OSErr NewGWorld(GWorldPtr *out, int depth, const Rect *bounds, GDHandle theGDH)
{
    int bitCount;
    CGrafPtr gw;
    HDC screenDC;

#if NOVA_VER > 10006
    /* BUG: no default, so any other depth stores an uninitialised bitCount */
#endif
    switch (depth) {
    case 8:
        bitCount = 8;
        break;
    case 16:
        bitCount = 15;
        break;
    case 32:
        bitCount = 32;
        break;
#if NOVA_VER <= 10006
    default:
        return -1;
#endif
    }
    gw = (CGrafPtr)AllocAPointer(sizeof(CGrafPort));
    gw->pix.bounds = *bounds;
    gw->pix.pixelSize = depth;
    gw->backColor.red = gw->backColor.blue = gw->backColor.green = -1;
    gw->foreColor.red = gw->foreColor.blue = gw->foreColor.green = 0;
    gw->pnSize.h = gw->pnSize.v = 1;
    gw->txFont = 0;
    gw->txFace = 0;
    gw->txSize = 9;
    gw->offscreen = 1;
    screenDC = GetDC((HWND)Win95MainWindow);
    gw->pix.hdc = CreateCompatibleDC(screenDC);
    ReleaseDC((HWND)Win95MainWindow, screenDC);
    gw->pix.image.PalettePtr = NULL;
    gw->pix.image.AlphaPtr = NULL;
    gw->pix.image.Width = bounds->right - bounds->left;
    gw->pix.image.Height = bounds->bottom - bounds->top;
    gw->pix.image.DataType = bitCount;
    {
        BITMAPINFO bmi = {0};

        bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bmi.bmiHeader.biWidth = gw->pix.image.Width;
        bmi.bmiHeader.biHeight = -(gw->pix.image.Height + 1);
        bmi.bmiHeader.biPlanes = 1;
        bmi.bmiHeader.biBitCount = depth;
        bmi.bmiHeader.biCompression = 0;
        bmi.bmiHeader.biSizeImage = 0;
        gw->pix.bitmap = CreateDIBSection(gw->pix.hdc, &bmi, 0,
                                          (void **)&gw->pix.image.ImagePtr, NULL, 0);
    }
    /* BUG: GDI rounds a row up to 4 bytes: what it draws into a port of odd width is skewed */
    gw->pix.image.RowBytes = depth / 8 * gw->pix.image.Width;
    *out = gw;
    return 0;
}

// FUNCTION: EVNOVA 0x004bba00
void DisposeGWorld(GWorldPtr port)
{
    if (port == NULL)
        return;
    if (port->offscreen != 0) {
        DeleteObject(port->pix.bitmap);
        DeleteDC(port->pix.hdc);
    }
    DeallocAPointer(port);
}

// FUNCTION: EVNOVA 0x004bba40
Ptr GetPixBaseAddr(PixMapHandle pm)
{
    return (char *)pm->image.ImagePtr;
}

// FUNCTION: EVNOVA 0x004bba50
short GetPixRowBytes(PixMapHandle pm)
{
    return pm->image.RowBytes;
}

// FUNCTION: EVNOVA 0x004bba60
short GetPixDepth(PixMapHandle pm)
{
    return pm->pixelSize;
}

// FUNCTION: EVNOVA 0x004bba70
Rect *GetPixBounds(PixMapHandle pm)
{
    return &pm->bounds;
}

// FUNCTION: EVNOVA 0x004bba80
Rect *GetWindowPortRect(CWindowPtr window)
{
    return &window->pix.bounds;
}

// FUNCTION: EVNOVA 0x004bba90
Rect *GetCWindowPortRect(CWindowPtr window)
{
    return GetWindowPortRect(window);
}

// FUNCTION: EVNOVA 0x004bbaa0
CGrafPtr GetCWindowGrafPort(CWindowPtr window)
{
    return window;
}

// FUNCTION: EVNOVA 0x004bbab0
#if NOVA_VER > 10006
void SetPortWindowPort(WindowRef window)
{
    SetPort(GetCWindowGrafPort(window));
}
#endif

#if NOVA_VER > 10006
// FUNCTION: EVNOVA 0x004bbad0
GDHandle GetGWorldDevice(GWorldPtr port)
{
    return NULL;
}
#endif

// FUNCTION: EVNOVA 0x004bbae0
PixMapPtr GetCWindowPixMap(CWindowPtr window)
{
    return &window->pix;
}

// FUNCTION: EVNOVA 0x004bbaf0
PixMapPtr GetWindowPixMap(CWindowPtr window)
{
    return GetCWindowPixMap(GetCWindowGrafPort(window));
}

// FUNCTION: EVNOVA 0x004bbb10
void GetTime(DateTimeRec *dtr)
{
    time_t now;
    struct tm *t;

    now = time(NULL);
    t = localtime(&now);
    dtr->year = t->tm_year + 1900;
    dtr->month = t->tm_mon + 1;
    dtr->day = t->tm_mday;
    dtr->hour = t->tm_hour;
    dtr->minute = t->tm_min;
    dtr->second = t->tm_sec;
    dtr->dayOfWeek = t->tm_wday + 1;
}

#if NOVA_VER <= 10006 /* later the QuickTime library's own */
// WIN106: 0x004d93a0
void GetDateTime(uint32_t *seed)
{
    *seed = time(NULL);
}
#endif

// FUNCTION: EVNOVA 0x004bbb80
CIconHandle GetCIcon(short iconID)
{
    char **h;
    Image_t *icon;
    int err;

    h = GetResource(kCicnType, iconID);
    if (h != NULL) {
        icon = (Image_t *)AllocAPointer(sizeof(Image_t));
        LockAHandle(h);
        err = ImageParseCicn(icon, (Word8 *)*h);
        UnlockAHandle(h);
        ReleaseResource(h);
        if (err != 0) {
            DeallocAPointer(icon);
            return NULL;
        }
        return icon;
    }
    return NULL;
}

// FUNCTION: EVNOVA 0x004bbbf0
void PlotCIcon(const Rect *dstRect, CIconHandle icon)
{
    PixMap src;

    if (icon == NULL || dstRect == NULL)
        return;
    if (CurrentGrafPort == NULL)
        return;

    SetRect(&src.bounds, 0, 0, icon->Width, icon->Height);
    src.pixelSize = PixelSizeOf(icon->DataType);
    src.image = *icon;
    CopyBits(&src, GetPortBitMapForCopyBits(CurrentGrafPort),
             &src.bounds, dstRect, srcOr, NULL);
}

// FUNCTION: EVNOVA 0x004bbcb0
void DisposeCIcon(CIconHandle icon)
{
    ImageDelete(icon);
}

// FUNCTION: EVNOVA 0x004bbcc0
void QDGetCIconBounds(CIconHandle icon, Rect *r)
{
    SetRect(r, 0, 0, icon->Width, icon->Height);
}

// FUNCTION: EVNOVA 0x004bbce0
void NumToString(int32_t value, unsigned char *str)
{
    char text[256];

#ifdef CEFIX /* F21.16 */
    CE_NumberToAscii(text, value, 0);
#else
    ToAscii(text, value, 0);
#endif
    CStr2PStr((char *)str, text);
}

#if NOVA_VER <= 10006
// WIN106: 0x004d95f0
void StringToNum(const unsigned char *str, int32_t *value)
{
    char text[256];

    PStr2CStr(text, str);
    *value = AsciiToLongWord2(text, NULL);
}
#endif

// FUNCTION: EVNOVA 0x004bbd20
GDHandle GetGDevice(void)
{
    return NULL;
}

// FUNCTION: EVNOVA 0x004bbd30
void ExitToShell(void)
{
    exit(0);
}

// FUNCTION: EVNOVA 0x004bbd40
void DisposePixPat(PixPatHandle pat)
{
    ImageDelete(pat);
}

// FUNCTION: EVNOVA 0x004bbd50
PixPatHandle GetPixPat(short id)
{
    char **h;
    Image_t *pat;
    int err;

    h = GetResource(kPpatType, id);
    if (h != NULL) {
        pat = (Image_t *)AllocAPointer(sizeof(Image_t));
        LockAHandle(h);
#ifdef CEFIX /* F18.01 */
        err = CE_ImageParsePPat(pat, *h);
#else
        err = ImageParsePPat(pat, (Word8 *)*h);
#endif
        UnlockAHandle(h);
        ReleaseResource(h);
        if (err != 0) {
            DeallocAPointer(pat);
            return NULL;
        }
        return pat;
    }
    return NULL;
}

// FUNCTION: EVNOVA 0x004bbdc0
void FillCRect(const Rect *dstRect, PixPatHandle pat)
{
    Rect srcR;
    Rect dstR;
    int x;
    PixMap src;
    unsigned int cols;
    unsigned int rows;
    unsigned int tileW;
    unsigned int tileH;
    int y;
    unsigned int col;

    if (CurrentGrafPort == NULL)
        return;
    tileW = pat->Width;
    cols = (dstRect->right - dstRect->left + tileW - 1) / tileW;
    tileH = pat->Height;
    rows = (dstRect->bottom - dstRect->top + tileH - 1) / tileH;
    if (cols == 0 || rows == 0)
        return;

    SetRect(&src.bounds, 0, 0, tileW, tileH);
    src.pixelSize = PixelSizeOf(pat->DataType);
    src.image = *pat;
    y = 0;
    do {
        col = cols;
        x = 0;
        do {
            dstR.left = dstRect->left + x;
            dstR.right = dstR.left + pat->Width;
            dstR.top = dstRect->top + y;
            dstR.bottom = dstR.top + pat->Height;
            if (dstR.right > dstRect->right)
                dstR.right = dstRect->right;
            if (dstR.bottom > dstRect->bottom)
                dstR.bottom = dstRect->bottom;
            srcR.left = srcR.top = 0;
            srcR.right = dstR.right - dstR.left;
            srcR.bottom = dstR.bottom - dstR.top;
            CopyBits(&src, GetPortBitMapForCopyBits(CurrentGrafPort),
                     &srcR, &dstR, srcCopy, NULL);
            x += pat->Width;
            col--;
        } while (col != 0);
        y += pat->Height;
        rows--;
    } while (rows != 0);
}

#define kResourceErrorAlert 131

// FUNCTION: EVNOVA 0x004bbf90
void ParamText(const unsigned char *p0, const unsigned char *p1,
               const unsigned char *p2, const unsigned char *p3)
{
    paramString0[0] = 0;
    paramString1[0] = 0;
    paramString2[0] = 0;
    paramString3[0] = 0;
    if (p0 != NULL && p0[0] != 0) {
        memcpy(paramString0, p0 + 1, p0[0]);
        paramString0[p0[0]] = 0;
    }
    if (p1 != NULL && p1[0] != 0) {
        memcpy(paramString1, p1 + 1, p1[0]);
        paramString1[p1[0]] = 0;
    }
    if (p2 != NULL && p2[0] != 0) {
        memcpy(paramString2, p2 + 1, p2[0]);
        paramString2[p2[0]] = 0;
    }
    if (p3 != NULL && p3[0] != 0) {
        memcpy(paramString3, p3 + 1, p3[0]);
        paramString3[p3[0]] = 0;
    }
}

// FUNCTION: EVNOVA 0x004bc070
short Alert(short alertID, void *filterProc)
{
    char message[1024];

    if (alertID == kResourceErrorAlert)
        sprintf(message, "Resource ID:  %s\nCode: %s\n%s",
                paramString0, paramString1, paramString2);
    else
        sprintf(message, "%s %s %s", paramString0, paramString1, paramString2);
    OkAlertMessage("", message);
#if NOVA_VER > 10006
    return 1;
#endif
}

/* finalTicks is ignored */
// FUNCTION: EVNOVA 0x004bc0e0
void Delay(uint32_t numTicks, uint32_t *finalTicks)
{
    LastTick = ReadTick();
    WaitTicks(numTicks);
}

// FUNCTION: EVNOVA 0x004bc100
int32_t ReplaceInHandle(char **h, int32_t offset, const char *find, int32_t findLen,
                      const char *repl, int32_t replLen)
{
    char *start;
    int32_t count;
    char *p;
    int32_t oldSize;
    int32_t newSize;
    int32_t n;
    int handleSize;

    LockAHandle(h);
    start = *h + offset;
    count = GetAHandleSize(h) - offset - findLen + 1;
    if (count <= 0) {
        UnlockAHandle(h);
        return -1;
    }
    p = (char *)memchr(start, find[0], count);
    while (p != NULL) {
        if (memcmp(p, find, findLen) == 0) {
            oldSize = GetAHandleSize(h);
            handleSize = oldSize;
            newSize = handleSize + replLen - findLen;
            offset += p - start;
            if (newSize > oldSize) {
                ResizeAHandle(h, newSize);
                LockAHandle(h);
                p = *h + offset;
            }
            if (replLen != findLen) {
                n = handleSize - offset - findLen;
                if (n != 0)
                    memmove(p + replLen, p + findLen, n);
            }
            memcpy(p, repl, replLen);
            if (newSize < oldSize)
                ResizeAHandle(h, newSize);
            UnlockAHandle(h);
            return offset + replLen;
        }
        p++;
        count -= p - start;
        offset += p - start;
        start = p;
        p = (char *)memchr(start, find[0], count);
    }
    UnlockAHandle(h);
    return -1;
}

// FUNCTION: EVNOVA 0x004bc2a0
AT_FUNC SoundRef ST_LoadSndResource(short id)
{
    char **h;
    void **copy;
    SoundRef sound;

    sound = NULL;
    h = GetResource(kSoundType, id);
    if (h != NULL) {
        LockAHandle(h);
        copy = IndirectInitialize(*h, GetAHandleSize(h));
        ReleaseResource(h);
        if (copy != NULL) {
            sound = ST_LoadSndResourceIndirect(copy, 0);
            IndirectDeallocate(copy);
        }
    }
    return sound;
}

/* empty */
// FUNCTION: EVNOVA 0x004bc300
void SysBeep(int duration)
{
}

#define kGammaSteps   32
#define kGammaRampMax 31

// FUNCTION: EVNOVA 0x004bc310
void BuildGammaRamp(float gamma)
{
    int i;

    gamma /= 100.0f;
    for (i = 0; i < kGammaSteps; i++) {
        gammaLUT[i] = pow(i / (double)kGammaRampMax, 1.0 / gamma) * kGammaRampMax + 0.5;
        if (gammaLUT[i] > kGammaRampMax)
            gammaLUT[i] = kGammaRampMax;
    }
}
