// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* a window centred on another */

#include "dialogs.h"
#include "gameutil.h"
#include "../mac/include/rt3_ev_nova.h"

// FUNCTION: EVNOVA 0x00461bc0
// MAC: _CenterWindow i386 0x0000220e ppc 0x00002b08
#if TARGET_OS_MAC
void CenterWindow(void *front, void *window)
{
    Point center;
    GrafPtr savePort;
    Point half;

    if (front == NULL)
        return;
    GetPort(&savePort);
    half.h = (GetWindowPortRect(front)->right - GetWindowPortRect(front)->left) / 2;
    half.v = (GetWindowPortRect(front)->bottom - GetWindowPortRect(front)->top) / 2;
    if (window != NULL) {
        center.h = (GetWindowPortRect(window)->right - GetWindowPortRect(window)->left) / 2;
        center.v = (GetWindowPortRect(window)->bottom - GetWindowPortRect(window)->top) / 2;
        SetPort((GrafPtr)GetWindowGrafPort(window));
        LocalToGlobal(&center);
    } else {
        center.h = ((*mainScreenDevice)->gdRect.right - (*mainScreenDevice)->gdRect.left) / 2;
        center.v = ((*mainScreenDevice)->gdRect.bottom - (*mainScreenDevice)->gdRect.top) / 2;
    }
    MoveWindow(front, center.h - half.h, center.v - half.v, false);
    SetPort(savePort);
}
#elif NOVA_VER > 10006
/* empty on Windows: the port's dialogs open centered */
void CenterWindow(void *front, void *window)
{
}
#endif

#if TARGET_OS_MAC
/* unused */
// MAC: _PointToXYShort i386 0x00002361 ppc 0x00002c70
void PointToXYShort(Point pt, ShortPoint *xy)
{
    xy->h = pt.h;
    xy->v = pt.v;
}

/* unused */
// MAC: _XYShortToPoint i386 0x00002378 ppc 0x00002c80
void XYShortToPoint(ShortPoint xy, Point *pt)
{
    pt->h = xy.h;
    pt->v = xy.v;
}
#endif
