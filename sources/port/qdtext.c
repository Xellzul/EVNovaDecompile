// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* the port's QuickDraw text calls, over DrawText and the fonts of fontcache.c */

#include <stddef.h>
#include <string.h>
#include "macport.h"
#include "gametypes.h"
#include "burger.h"
#include "player.h"
#include "win32.h"
#include "cefix.h"

#define iconv libiconv /* as GNU iconv.h does */

// FUNCTION: EVNOVA 0x004bc760
void DrawTextRun(const void *text, uint32_t byteCount, const Rect *box, char clipped, int height)
{
    HRGN hrgn;
    uint32_t outLeft;
    HGDIOBJ oldBitmap;
    int32_t n;
    int oldBkMode;
    uint32_t flags;
    int32_t hpos;
    int32_t vpos;
    char *outPtr;
    uint32_t inLeft;
    HDC hdc;
    char *buf;
    RECT r;

    if (text == NULL || byteCount == 0)
        return;

#ifdef CEFIX /* F08.02 */
    buf = (char *)AllocAPointer(byteCount * sizeof(unsigned short));
#else
    buf = (char *)AllocAPointer(byteCount);
#endif
    n = byteCount;
    outPtr = (char *)text;
    do { /* V106 pad: the walk did something that left no code */
        if (*outPtr++ == '\r')
            flags = DT_WORDBREAK;
    } while (--n != 0);
    inLeft = outLeft = byteCount;
    outPtr = buf;
#ifdef CEFIX /* F08.03 */
    CE_MacRomanToWide(text, inLeft, outPtr, outLeft);
#else
    iconv(gMacRomanToCP1252, (char **)&text, &inLeft, &outPtr, &outLeft);
#endif

    hpos = CurrentGrafPort->pnLoc.h - CurrentGrafPort->pix.bounds.left;
    vpos = CurrentGrafPort->pnLoc.v - CurrentGrafPort->pix.bounds.top;

    hdc = CurrentGrafPort->pix.hdc;
    if (hdc == NULL)
        return; /* BUG: buf is not freed */

    oldBitmap = SelectObject(hdc, CurrentGrafPort->pix.bitmap);
    SelectObject(hdc,
                 GetFont(CurrentGrafPort->txFont, CurrentGrafPort->txSize,
                         CurrentGrafPort->txFace));
    oldBkMode = SetBkMode(hdc, TRANSPARENT);

    SetTextColor(hdc, RGB(gammaLUT[CurrentGrafPort->foreColor.red >> 11] * 8,
                          gammaLUT[CurrentGrafPort->foreColor.green >> 11] * 8,
                          gammaLUT[CurrentGrafPort->foreColor.blue >> 11] * 8));

    if (clipped == 0) {
        flags = DT_SINGLELINE;
        if (box != NULL) {
            r.top = vpos - CurrentGrafPort->txSize;
            r.left = hpos;
            r.right = box->right;
            r.bottom = box->bottom;
        } else {
            flags |= DT_NOCLIP;
            r.top = vpos - CurrentGrafPort->txSize;
            r.left = hpos;
            r.right = CurrentGrafPort->pix.bounds.right;
            r.bottom = CurrentGrafPort->pix.bounds.bottom;
        }
    } else {
        flags = DT_WORDBREAK;
        r.top = box->top;
        r.left = box->left;
        r.right = box->right;
        r.bottom = box->bottom;
        hrgn = CreateRectRgn(r.left, r.top, r.right, r.bottom);
        SelectClipRgn(hdc, hrgn);
        DeleteObject(hrgn);
        r.top -= height;
    }
    flags |= DT_NOPREFIX;
#ifdef CEFIX /* F08.04 */
    CE_DrawTextW(hdc, buf, byteCount, &r, flags);
#else
    DrawTextA(hdc, buf, byteCount, &r, flags);
#endif
    if (clipped != 0) {
        SelectClipRgn(hdc, NULL);
    } else {
#ifdef CEFIX /* F08.05 */
        if (CE_DrawTextW(hdc, buf, byteCount, &r, DT_CALCRECT) != 0)
#else
        if (DrawTextA(hdc, buf, byteCount, &r, DT_CALCRECT) != 0)
#endif
            CurrentGrafPort->pnLoc.h += r.right - r.left;
    }

    DeallocAPointer(buf);
    SelectObject(hdc, oldBitmap);
    SetBkMode(hdc, oldBkMode);
}

// FUNCTION: EVNOVA 0x004bca70
void DrawText(const void *textBuf, int firstByte, int byteCount)
{
    DrawTextRun((char *)textBuf + firstByte, byteCount, NULL, 0, 0);
}

// FUNCTION: EVNOVA 0x004bca90
void DrawString(const unsigned char *str)
{
    DrawTextRun(str + 1, str[0], NULL, 0, 0);
}

// FUNCTION: EVNOVA 0x004bcab0
void DrawCString(const char *text)
{
    DrawTextRun(text, strlen(text), NULL, 0, 0);
}

// FUNCTION: EVNOVA 0x004bcad0
short StringWidth(const unsigned char *str)
{
    char text[256];

    PStr2CStr(text, str);
    return MeasureCString(text);
}

// FUNCTION: EVNOVA 0x004bcb00
short MeasureCString(const char *text)
{
    RECT r;

    if (CurrentGrafPort == NULL)
        return 0;
    if (text == NULL || text[0] == 0)
        return 0;
    SelectObject(CurrentGrafPort->pix.hdc,
                 GetFont(CurrentGrafPort->txFont, CurrentGrafPort->txSize,
                         CurrentGrafPort->txFace));
    r.top = r.left = r.bottom = r.right = 0;
    DrawTextA(CurrentGrafPort->pix.hdc, text, strlen(text), &r,
              DT_CALCRECT | DT_NOCLIP | DT_SINGLELINE);
    return r.right;
}

// FUNCTION: EVNOVA 0x004bcbc0
short TextWidth(const char *text, int byteCount)
{
    RECT r;

    if (CurrentGrafPort == NULL)
        return 0;
    if (text == NULL || text[0] == 0)
        return 0;
    SelectObject(CurrentGrafPort->pix.hdc,
                 GetFont(CurrentGrafPort->txFont, CurrentGrafPort->txSize,
                         CurrentGrafPort->txFace));
    r.top = r.left = r.bottom = r.right = 0;
    DrawTextA(CurrentGrafPort->pix.hdc, text, byteCount, &r,
              DT_CALCRECT | DT_NOCLIP | DT_SINGLELINE);
    return r.right;
}

// FUNCTION: EVNOVA 0x004bcc70
int MeasureWrappedText(const char *text, int byteCount, int width)
{
    RECT r;

    if (CurrentGrafPort == NULL)
        return 0;
    if (text == NULL || byteCount == 0)
        return 0;
    r.top = r.left = r.bottom = 0;
    r.right = width;
    SelectObject(CurrentGrafPort->pix.hdc,
                 GetFont(CurrentGrafPort->txFont, CurrentGrafPort->txSize,
                         CurrentGrafPort->txFace));
    DrawTextA(CurrentGrafPort->pix.hdc, text, byteCount, &r,
              DT_CALCRECT | DT_WORDBREAK);
    return r.bottom;
}
