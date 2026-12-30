// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0
/* the ui_scale factor and the dialog scaling core */
#ifdef CEFIX

#include <stddef.h>
#include "macport.h"
#include "burger.h"
#include "cefix.h"

#define kLabelMargin 5              /* left of a popup menu's title */

double ceScaleFactor;
unsigned char ceScaleEnabled;
int ceControlLabelWidth = 100;      /* a popup menu's title, the margin before it included */
int ceGridCellWidth = 83;           /* the pitch tradedlg.c lays the grid out with */
int ceGridCellHeight = 54;
int ceGridThumbSize = 32;
int ceStatusBarWidth = 194;
int ceListItemBaseHeight = 8;       /* the list font's 9 in the original; 8 as in Mac Nova */

static short SwapShort(unsigned short v)
{
    return (v >> 8 | v << 8);
}

int CE_Round(double value)
{
    return (value + (value >= 0 ? 0.5 : -0.5));
}

/* F12: ui_scale of ddraw.ini, read before the fonts are set up */
void CE_InitScaleFactor(void)
{
    ceScaleFactor = CE_IniDouble("ui_scale", "1.0");
    if (ceScaleFactor == 0)
        ceScaleFactor = 1.0;
    ceScaleEnabled = ceScaleFactor != 1.0;
    ceControlLabelWidth = CE_Round((ceControlLabelWidth - kLabelMargin) * ceScaleFactor)
                          + kLabelMargin;
    ceGridCellWidth = CE_Round(ceGridCellWidth * ceScaleFactor);
    ceGridCellHeight = CE_Round(ceGridCellHeight * ceScaleFactor);
    ceGridThumbSize = CE_Round(ceGridThumbSize * ceScaleFactor);
    ceStatusBarWidth = CE_Round(ceStatusBarWidth * ceScaleFactor);
    ceListItemBaseHeight = CE_Round(ceListItemBaseHeight * ceScaleFactor);
}

int CE_Scale(int value)
{
    return CE_Round(value * ceScaleFactor);
}

/* F13: the square of the outfitter's or shipyard's grid under the mouse.
   CE bug: from ui_scale 3.08 on a square is 256 pixels or more, and a click into the grid crashes the
   game: CE divides by the low byte of the size and has one byte for the result. */
int CE_GridDivide(int offset, int cell)
{
    unsigned int quotient;

    quotient = (unsigned short)offset / (unsigned char)cell;
    if (quotient > 0xff)
        RaiseException(kCEIntOverflow, 0, 0, NULL);
    return (unsigned char)quotient;
}

void CE_ScaleRect(Rect *r)
{
    if (ceScaleEnabled) {
        r->top = CE_Scale(r->top);
        r->left = CE_Scale(r->left);
        r->bottom = CE_Scale(r->bottom);
        r->right = CE_Scale(r->right);
    }
}

/* F12: sets the pen for a caller that has scaled the place itself; CE_MoveTo scales it here */
void CE_SetPen(short h, short v)
{
    /* CE bug: a crash without a current port; in play there always is one */
    CurrentGrafPort->pnLoc.h = h;
    CurrentGrafPort->pnLoc.v = v;
}

/* F12: a part of a dialog's background, or the status bar: scaled, then moved into place */
void CE_ScaleOffsetRect(Rect *r, int dh, int dv)
{
    CE_ScaleRect(r);
    OffsetRect(r, dh, dv);
}

/* F12: the same for a bottom part, which keeps its bottom edge where it was */
void CE_ScaleOffsetRectBottom(Rect *r, int dh, int dv)
{
    short bottom;

    bottom = r->bottom;
    CE_ScaleRect(r);
    OffsetRect(r, dh, dv - (r->bottom - bottom));
}

/* F12: a dialog's size out of its DLOG resource, scaled and centred on the screen, a larger one off the
   screen's top left edge; returns the DITL id */
int32_t CE_SetDialogTemplateBounds(DialogPtr dlg, const unsigned short *tmpl)
{
    short width;
    short height;

    width = CE_Scale(SwapShort(tmpl[3]) - SwapShort(tmpl[1]));
    height = CE_Scale(SwapShort(tmpl[2]) - SwapShort(tmpl[0]));
    dlg->bounds.top = ((int32_t)ScreenHeight - height) / 2;
    dlg->bounds.left = ((int32_t)ScreenWidth - width) / 2;
    dlg->bounds.bottom = dlg->bounds.top + height;
    dlg->bounds.right = dlg->bounds.left + width;
    return SwapShort(tmpl[9]);
}

#endif
