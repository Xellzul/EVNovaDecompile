// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* PaintRect, InvertRect, EraseRect and FrameRect */

#include <stddef.h>
#include "macport.h"
#include "burger.h"
#include "render.h"

// FUNCTION: EVNOVA 0x004b6b90
void PaintRect(const Rect *r)
{
    if (CurrentGrafPort == NULL)
        return;
    FillRectWithColor(r, &CurrentGrafPort->foreColor);
}

// FUNCTION: EVNOVA 0x004b6bc0
void InvertRect(const Rect *r)
{
    short top;
#if NOVA_VER > 10006
    short portLeft;
    short portBottom;
    short portRight;
#endif
    short bottom;
    short left;
#if NOVA_VER > 10006
    short portTop;
#endif
    short right;
#if NOVA_VER <= 10006
    uint32_t width;
    int rows;
    int height;
#else
    int32_t width;
    int32_t height;
#endif
    int32_t rowBytes;
    int32_t pixelSize;
    unsigned char *p;
    uint32_t bytes;
    uint32_t pixels;

    if (CurrentGrafPort == NULL || r == NULL)
        return;

    top = r->top;
    left = r->left;
    bottom = r->bottom;
    right = r->right;
#if NOVA_VER > 10006
    portTop = CurrentGrafPort->pix.bounds.top;
    if (top < portTop)
        top = portTop;
    portLeft = CurrentGrafPort->pix.bounds.left;
    if (left < portLeft)
        left = portLeft;
    portBottom = CurrentGrafPort->pix.bounds.bottom;
    if (bottom > portBottom)
        bottom = portBottom;
    portRight = CurrentGrafPort->pix.bounds.right;
    if (right > portRight)
        right = portRight;
#endif

    width = right - left;
#if NOVA_VER <= 10006
    rows = bottom - top;
    height = rows;
#else
    height = bottom - top;
    if (height <= 0 || width <= 0)
        return;
#endif

    rowBytes = CurrentGrafPort->pix.image.RowBytes;
    pixelSize = CurrentGrafPort->pix.pixelSize;
#if NOVA_VER <= 10006
    p = CurrentGrafPort->pix.image.ImagePtr +
        top * rowBytes +
        left * pixelSize / 8;
#else
    p = CurrentGrafPort->pix.image.ImagePtr +
        (top - portTop) * rowBytes +
        (left - portLeft) * pixelSize / 8;
#endif
    rowBytes -= width * pixelSize / 8;

    if (height != 0 && width != 0) {
        switch (CurrentGrafPort->pix.pixelSize) {
        case 8:
            do {
                bytes = width;
                if (bytes > 3) {
                    do {
                        *(uint32_t *)p = ~*(uint32_t *)p;
                        p += 4;
                        bytes -= 4;
                    } while (bytes > 3);
                }
                if (bytes > 1) {
                    *(unsigned short *)p = ~*(unsigned short *)p;
                    bytes -= 2;
                    p += 2;
                }
                if (bytes != 0) {
                    *p = ~*p;
                    p++;
                }
                p += rowBytes;
                height--;
            } while (height != 0);
            break;

        case 16:
            do {
                pixels = width;
                if (pixels > 1) {
                    do {
                        *(uint32_t *)p = ~*(uint32_t *)p & 0x7fff7fff;
                        p += 4;
                        pixels -= 2;
                    } while (pixels > 1);
                }
                if (pixels != 0) {
                    *(unsigned short *)p = ~*(unsigned short *)p & 0x7fff;
                    p += 2;
                }
                p += rowBytes;
                height--;
            } while (height != 0);
            break;

        default:
            break;
        }
    }
}

// FUNCTION: EVNOVA 0x004b6ec0
void EraseRect(const Rect *r)
{
    if (CurrentGrafPort == NULL)
        return;
    FillRectWithColor(r, &CurrentGrafPort->backColor);
}

// FUNCTION: EVNOVA 0x004b6ef0
void FrameRect(const Rect *r)
{
    int32_t width;
    int32_t height;
    int rowBytes;
    int32_t pixelSize;
#if NOVA_VER <= 10006
    Rect box;
#else
    short portTop;
    short portLeft;
    short portBottom;
    short portRight;
    short top;
    short left;
    short bottom;
    short right;
#endif
    unsigned char *p;
    unsigned char rb;
    unsigned char gb;
    unsigned char bb;
    uint32_t pixel;
    int32_t n;
    RGBColor *fg;
    int32_t colStep;

    if (CurrentGrafPort == NULL)
        return;
    if (r == NULL)
        return;

    fg = &CurrentGrafPort->foreColor;
#if NOVA_VER <= 10006
    box = *r;
    if (box.top < CurrentGrafPort->pix.bounds.top)
        box.top = CurrentGrafPort->pix.bounds.top;
    if (box.left < CurrentGrafPort->pix.bounds.left)
        box.left = CurrentGrafPort->pix.bounds.left;
    if (box.bottom > CurrentGrafPort->pix.bounds.bottom)
        box.bottom = CurrentGrafPort->pix.bounds.bottom;
    if (box.right > CurrentGrafPort->pix.bounds.right)
        box.right = CurrentGrafPort->pix.bounds.right;

    height = box.bottom - box.top;
    width = box.right - box.left;
#else
    top = r->top;
    left = r->left;
    bottom = r->bottom;
    right = r->right;
    portTop = CurrentGrafPort->pix.bounds.top;
    if (top < portTop)
        top = portTop;
    portLeft = CurrentGrafPort->pix.bounds.left;
    if (left < portLeft)
        left = portLeft;
    portBottom = CurrentGrafPort->pix.bounds.bottom;
    if (bottom > portBottom)
        bottom = portBottom;
    portRight = CurrentGrafPort->pix.bounds.right;
    if (right > portRight)
        right = portRight;

    height = bottom - top;
    width = right - left;
#endif
    if (height <= 0 || width <= 0)
        return;

    rowBytes = CurrentGrafPort->pix.image.RowBytes;
    pixelSize = CurrentGrafPort->pix.pixelSize;
    p = CurrentGrafPort->pix.image.ImagePtr +
#if NOVA_VER <= 10006
        box.top * rowBytes +
        box.left * pixelSize / 8;
#else
        (top - portTop) * rowBytes +
        (left - portLeft) * pixelSize / 8;
#endif
    rowBytes -= width * pixelSize / 8;

    switch (pixelSize) {
    case 8:
        break;
    case 16:
        gb = gammaLUT[fg->green >> 11];
        rb = gammaLUT[fg->red >> 11];
        bb = gammaLUT[fg->blue >> 11];
        pixel = (rb << 10) | (gb << 5) | bb;
        pixel |= pixel << 16;

        /* top row */
        n = width;
        if (n > 1) {
            do {
                *(uint32_t *)p = pixel;
                p += 4;
                n -= 2;
            } while (n > 1);
        }
        if (n != 0) {
            *(unsigned short *)p = pixel;
            p += 2;
        }

        /* the left and right ends of the rows between */
        height -= 2;
        p += rowBytes;
        if (height > 0) {
            colStep = (width - 1) * 2;
            do {
                *(unsigned short *)p = pixel;
                p += colStep;
                *(unsigned short *)p = pixel;
                p += rowBytes + 2;
                height--;
            } while (height != 0);
        }

        /* bottom row; BUG: drawn below the rect when that is 1 high */
        n = width;
        if (n > 1) {
            do {
                *(uint32_t *)p = pixel;
                p += 4;
                n -= 2;
            } while (n > 1);
        }
        if (n != 0)
            *(unsigned short *)p = pixel;
        break;
    }
}
