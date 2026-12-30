/* the mission lists' definition procedure where lists take 68k code, resource LDEF 128 "EV LDEF"; refCon points to the three colors or is 0 */
#include <Lists.h>
#include <Memory.h>
#include <Quickdraw.h>

enum { kTextColor, kBackColor, kSelectColor };

pascal void main(short lMessage, Boolean lSelect, Rect *lRect, Cell lCell, short lDataOffset, short lDataLen, ListHandle lHandle)
{
    FontInfo font;
    SignedByte listState, cellsState;
    ListPtr list;
    RGBColor *colors;
    Ptr cells;
    short h, v;

    listState = HGetState((Handle)lHandle);
    HLock((Handle)lHandle);
    list = *lHandle;
    cellsState = HGetState((Handle)list->cells);
    HLock((Handle)list->cells);
    cells = *(Handle)list->cells;
    colors = (RGBColor *)list->refCon;

    switch (lMessage) {
    case lInitMsg:
        break;
    case lDrawMsg:
        if (!lSelect) {
            if (colors)
                RGBForeColor(&colors[kBackColor]);
            else
                ForeColor(blackColor);
            PaintRect(lRect);
            ForeColor(blackColor);
            if (lDataLen > 0) {
                h = lRect->left + list->indent.h + 4;
                v = lRect->top + list->indent.v;
                GetFontInfo(&font);
                MoveTo(h, v + font.ascent);
                TextFace(normal);
                if (TextWidth(cells, lDataOffset, lDataLen) > lRect->right - h)
                    TextFace(condense);
                if (colors)
                    RGBForeColor(&colors[kTextColor]);
                else
                    ForeColor(whiteColor);
                DrawText(cells, lDataOffset, lDataLen);
                ForeColor(blackColor);
            }
            break;
        }
    case lHiliteMsg:
        if (lSelect) {
            if (colors)
                RGBForeColor(&colors[kSelectColor]);
            else
                ForeColor(redColor);
        } else {
            if (colors)
                RGBForeColor(&colors[kBackColor]);
            else
                ForeColor(blackColor);
        }
        PaintRect(lRect);
        ForeColor(blackColor);
        if (lDataLen > 0) {
            h = lRect->left + list->indent.h + 4;
            v = lRect->top + list->indent.v;
            GetFontInfo(&font);
            MoveTo(h, v + font.ascent);
            TextFace(normal);
            if (TextWidth(cells, lDataOffset, lDataLen) > lRect->right - h)
                TextFace(condense);
            if (colors)
                RGBForeColor(&colors[kTextColor]);
            else
                ForeColor(whiteColor);
            DrawText(cells, lDataOffset, lDataLen);
            ForeColor(blackColor);
        }
        break;
    case lCloseMsg:
        break;
    }

    HSetState((Handle)list->cells, cellsState);
    HSetState((Handle)lHandle, listState);
}
