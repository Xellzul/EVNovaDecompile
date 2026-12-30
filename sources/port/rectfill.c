/* the port's events and QuickDraw state calls, and the fill under PaintRect and EraseRect */
#include <stddef.h>

#include "macport.h"
#include "burger.h"
#include "render.h"
#include "spriteworld.h"
#include "dialogs.h"
#include "ce.h"

CGrafPtr CurrentGrafPort; /* 0x00870064 */

// FUNCTION: EVNOVA 0x004b6850
void ScreenEndScene(void)
{
    if (gDisableUpdatesMode == 0) {
        UpdateAndPageFlip();
        LockVideoPage();
        if (windowPort.pix.image.ImagePtr != VideoPointer) {
            windowPort.pix.image.ImagePtr = VideoPointer;
            if (gSpriteWorld != NULL)
                SWWindowMoved(gSpriteWorld);
        }
    }
}

// FUNCTION: EVNOVA 0x004b68a0
void GetGlobalMouse(Point *pt)
{
    int32_t h;
    int32_t v;

    MouseReadAbs(&h, &v);
    pt->h = h;
    pt->v = v;
}

// FUNCTION: EVNOVA 0x004b68d0
void FlushEvents(unsigned short whichMask, unsigned short stopMask)
{
    KeyboardFlush();
}

// FUNCTION: EVNOVA 0x004b68e0
Boolean Button(void)
{
    KeyboardKbhit();
    return MouseReadButtons();
}

// FUNCTION: EVNOVA 0x004b68f0
Boolean StillDown(void)
{
    KeyboardKbhit();
    return MouseReadButtons();
}

// FUNCTION: EVNOVA 0x004b6900
void TextFont(short font)
{
    if (CurrentGrafPort == NULL)
        return;
    CurrentGrafPort->txFont = font;
}

// FUNCTION: EVNOVA 0x004b6920
void TextSize(short size)
{
    /* CE bug: a crash without a current port; in play there always is one */
    CurrentGrafPort->txSize = CE_Scale(size); /* F12.82 */
}

// FUNCTION: EVNOVA 0x004b6940
void TextFace(short face)
{
    if (CurrentGrafPort == NULL)
        return;
    CurrentGrafPort->txFace = face;
}

// FUNCTION: EVNOVA 0x004b6960
int32_t Color2Index(const RGBColor *color)
{
    return ((color->red & 0xf800) >> 1) | ((color->green & 0xf800) >> 6) |
           ((color->blue & 0xf800) >> 11);
}

// FUNCTION: EVNOVA 0x004b6990
void RGBForeColor(const RGBColor *color)
{
    if (CurrentGrafPort == NULL || color == NULL)
        return;
    CurrentGrafPort->foreColor = *color;
}

// FUNCTION: EVNOVA 0x004b69d0
void BackColor(const RGBColor *color)
{
    if (CurrentGrafPort == NULL || color == NULL)
        return;
    CurrentGrafPort->backColor = *color;
}

// FUNCTION: EVNOVA 0x004b6a10
void FillRectWithColor(const Rect *r, const RGBColor *color)
{
    int32_t rowBytes;
    int32_t width;
    int32_t height;
    int32_t depth;
    unsigned char *dst;
    unsigned char rb;
    unsigned char gb;
    unsigned char bb;
    uint32_t pixel;
    int32_t w;
    short top;
    short portTop;
    short left;
    short bottom;
    short portBottom;
    short right;
    short portRight;
    short portLeft;

    if (r == NULL)
        return;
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
    if (height <= 0 || width <= 0)
        return;
    rowBytes = CurrentGrafPort->pix.image.RowBytes;
    depth = CurrentGrafPort->pix.pixelSize;
    dst = CurrentGrafPort->pix.image.ImagePtr +
          (top - portTop) * rowBytes + (left - portLeft) * depth / 8;
    rowBytes -= width * depth / 8;
    switch (depth) {
    case 8:
        break;
    case 16:
        gb = gammaLUT[color->green >> 11];
        rb = gammaLUT[color->red >> 11];
        bb = gammaLUT[color->blue >> 11];
        pixel = (rb << 10) | (gb << 5) | bb;
        pixel |= pixel << 16;
        do {
            w = width;
            do {
                *(unsigned short *)dst = pixel;
                dst += 2;
            } while (--w != 0);
            dst += rowBytes;
        } while (--height != 0);
        break;
    }
}
