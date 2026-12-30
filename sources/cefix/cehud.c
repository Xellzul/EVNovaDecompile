// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0
/* the scaled status bar items and the scaled pen */
#ifdef CEFIX

#include <stddef.h>
#include "macport.h"
#include "dialogs.h"
#include "render.h"
#include "stellar.h"
#include "cefix.h"

#define kStatusRectCount    8
#define kFirstScaledStatus  6       /* the target and cargo panels */
#define kEdgeMargin         2       /* the last two pixels of an item keep their size */

/* F12: the places of the status bar's items, out of the intf resource, scaled like its background */
void CE_ScaleStatusRects(void)
{
    short i;

    for (i = 0; i < kStatusRectCount; i++)
        CE_ScaleRect(&statusOffRect[i]);
}

/* a point inside box moves to its scaled distance from box's top left corner */
static int ScalePointInRect(short *h, short *v, const Rect *box)
{
    if (*h >= box->left && *h < box->right - kEdgeMargin
            && *v >= box->top && *v < box->bottom - kEdgeMargin) {
        *h = CE_Scale(*h - box->left) + box->left;
        *v = CE_Scale(*v - box->top) + box->top;
        return 1;
    }
    return 0;
}

/* F12: text that is drawn at fixed places grows with the window: a point inside one of the text areas of the
   dialog on top, or without a dialog inside the target or cargo panel, is scaled */
void CE_MoveTo(short h, short v)
{
    int32_t items[3];
    short count;
    short i;
    int barLeft;
    Rect box;

    if (ceScaleEnabled && CurrentGrafPort == loadPort.world) {
        if (gTopDialog != NULL) {
            count = 0;
            if (gTopDialog == commDialog) {
                items[0] = 12;          /* ship info */
                items[1] = 6;           /* planet info, off screen in ship comms */
                items[2] = 10;          /* ship response and escort costs */
                count = 3;
            } else if (gTopDialog == plunderDialog) {
                items[0] = 5;
                count = 1;
            } else if (gTopDialog == shipyardDialog || gTopDialog == outfitDialog) {
                items[0] = 9;           /* purchase details */
                count = 1;
            } else if (gTopDialog == shipDescDialog) {
                items[0] = 5;           /* ship specs */
                count = 1;
            } else if (gTopDialog == infoDialog) {
                items[0] = 6;
                count = 1;
            } else if (gTopDialog == mapDialog) {
                items[0] = 2;           /* ports and hazards */
                items[1] = 6;           /* system info */
                count = 2;
            }
            for (i = 0; i < count; i++) {
                GetDialogItem(gTopDialog, items[i], NULL, NULL, &box);
                if (ScalePointInRect(&h, &v, &box))
                    break;
            }
        } else {
            barLeft = GetCWindowPortRect(gWind)->right - ceStatusBarWidth;
            for (i = kFirstScaledStatus; i < kStatusRectCount; i++) {
                box = statusOffRect[i];
                OffsetRect(&box, barLeft, 0);
                ScalePointInRect(&h, &v, &box);
            }
        }
    }
    CE_SetPen(h, v);
}

#endif
