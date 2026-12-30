// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* the port's events and QuickDraw state calls, and the fill under PaintRect and EraseRect */
#include <stddef.h>

#include "macport.h"
#include "burger.h"
#include "render.h"
#include "spriteworld.h"
#include "dialogs.h"
#include "cefix.h"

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
#ifdef CEFIX /* F12.82 */
    /* CE bug: a crash without a current port; in play there always is one */
    CurrentGrafPort->txSize = CE_Scale(size);
#else
    if (CurrentGrafPort == NULL)
        return;
    CurrentGrafPort->txSize = size;
#endif
}

// FUNCTION: EVNOVA 0x004b6940
void TextFace(short face)
{
    if (CurrentGrafPort == NULL)
        return;
    CurrentGrafPort->txFace = face;
}

#if NOVA_VER <= 10006
/* the same as DrawIndString */
// WIN106: 0x004d5b80
void DrawIndStr(short strListID, short index)
{
    Str255 str;

    GetIndString(str, strListID, index);
    DrawString(str);
}
#endif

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
#if NOVA_VER <= 10006
    Rect box;
#else
    short top;
    short portTop;
    short left;
    short bottom;
    short portBottom;
    short right;
    short portRight;
    short portLeft;
#endif

    if (r == NULL)
        return;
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
    depth = CurrentGrafPort->pix.pixelSize;
    dst = CurrentGrafPort->pix.image.ImagePtr +
#if NOVA_VER <= 10006
          box.top * rowBytes + box.left * depth / 8;
#else
          (top - portTop) * rowBytes + (left - portLeft) * depth / 8;
#endif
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
