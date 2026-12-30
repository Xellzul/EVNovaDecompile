// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* the port's TextEdit, over DrawTextRun */
#include <stddef.h>
#include <string.h>

#include "macport.h"
#include "burger.h"

// FUNCTION: EVNOVA 0x004bcd30
void TETextBox(const void *text, int32_t length, const Rect *box, short just)
{
    if (CurrentGrafPort == NULL)
        return;
    EraseRect(box);
    MoveTo(box->left, box->top + CurrentGrafPort->txSize);
    DrawTextRun(text, length, box, 1, 0);
}

// FUNCTION: EVNOVA 0x004bcd90
TEHandle TENew(const Rect *destRect, const Rect *viewRect)
{
    TEHandle te;

    te = (TEHandle)AllocAHandle2(sizeof(TERec), 0);
    LockAHandle((Handle)te);
    memset(*te, 0, sizeof(TERec));

    (*te)->destRect = *destRect;
    (*te)->viewRect = *viewRect;
    return te;
}

// FUNCTION: EVNOVA 0x004bce10
void TECalText(TEHandle hTE)
{
    (*hTE)->height = MeasureWrappedText((*hTE)->text, (*hTE)->textLength,
                                        (*hTE)->viewRect.right - (*hTE)->viewRect.left);
}

// FUNCTION: EVNOVA 0x004bce40
void TESetText(const void *text, int32_t length, TEHandle hTE)
{
    if ((*hTE)->text != NULL)
        DeallocAPointer((*hTE)->text);
    (*hTE)->text = (char *)AllocAPointer(length);
    (*hTE)->textLength = length;
    memcpy((*hTE)->text, text, length);
    TECalText(hTE);
}

/* stops at the first and the last line */
// FUNCTION: EVNOVA 0x004bce90
void TEPinScroll(int dh, int dv, TEHandle hTE)
{
    int top;
    int bottom;
    int viewBottom;
    int viewTop;
    CGrafPtr savePort;

    top = (*hTE)->destRect.top;
    bottom = top + (*hTE)->height;
    viewBottom = (*hTE)->viewRect.bottom;
    if (dv + bottom < viewBottom) {
        dv = viewBottom - bottom;
        if (dv > 0)
            dv = 0;
    } else {
        viewTop = (*hTE)->viewRect.top;
        if (top + dv > viewTop)
            dv = viewTop - top;
    }
    OffsetRect(&(*hTE)->destRect, dh, dv);

    if ((*hTE)->inPort) {
        GetPort(&savePort);
        SetPort((*hTE)->inPort);
        TEUpdate(&(*hTE)->viewRect, hTE);
        SetPort(savePort);
        UpdateDialogWindow(0);
    }
}

// FUNCTION: EVNOVA 0x004bcf30
void TEUpdate(const Rect *rUpdate, TEHandle hTE)
{
    EraseRect(rUpdate);
    MoveTo(rUpdate->left, rUpdate->top);
    DrawTextRun((*hTE)->text, (*hTE)->textLength, rUpdate, 1,
                (*hTE)->viewRect.top - (*hTE)->destRect.top);
    ScreenEndScene();
}

// FUNCTION: EVNOVA 0x004bcf80
void TEDispose(TEHandle hTE)
{
    if ((*hTE)->text != NULL)
        DeallocAPointer((*hTE)->text);
    DeallocAHandle(hTE);
}
