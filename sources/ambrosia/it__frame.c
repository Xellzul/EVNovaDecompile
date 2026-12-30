/* FRAME: a child window that shows another page */

#include "burgertypes.h"
#include "burgerplat.h"
#include "burger.h"
#include "ambrosia.h"
#include "win32.h"
#include "ittoolkit.h"

typedef struct ITFrame {
    WindowNode *window;                          /* the frame's own window */
    WindowNode *shown;                           /* the same, once its page is loaded */
    ITRect bounds;
    unsigned char active;
    unsigned char visible;
} ITFrame;

/* no window or control is served while the child window draws or moves */
// FUNCTION: EVNOVA 0x005210da
int32_t IT_FrameHandler(void *hwnd, void *dc, ITElement *element, void **data, ULong msg, void *a,
                          void *b)
{
    ITFrame *frame = *data;
    unsigned char wide = 0;
    int32_t err = 0;
    ITControl *focused = 0;
    char *file = 0;
    char *anchor = 0;
    char *link;
    DTSysPoint pt;
    ITClick click;

    ASSERT(data != 0);
    ASSERT(*data != 0);

    if (msg == kMsgCreate)
        ASSERT_STATE(IndirectGetSize(data) == 0);
    if (msg != kMsgCreate)
        ASSERT_STATE(IndirectGetSize(data) != 0);
    switch (msg) {
    case kMsgCreate:

        THROW_ERR(IndirectSetSize(data, sizeof(ITFrame)));
        IndirectSetLock(data, 1);
        frame = *data;
        MemoryClear(*data, sizeof(ITFrame));
        break;
    case kMsgOpen: {
        void *script = 0;

        ASSERT(hwnd != 0);
        ASSERT(dc != 0);

        ASSERT_STATE(gIT_CurrentView != 0);
        if ((link = IT_ItemCallbackGetParam("SOURCE", 0)) == 0)
            link = IT_ItemCallbackGetParam("SRC", 0);
        THROW_ERR(_IT_ViewDissectLink(gIT_CurrentView, link, &file, &anchor));

        THROW_ERR(IT_ViewCreate(hwnd, &frame->bounds, gIT_CurrentView->proc, gIT_CurrentView->refcon, script,
                         &frame->window));
        THROW_ERR(IT_ViewChange(frame->window, gIT_CurrentView->source.folder, file,
                         gIT_CurrentView->path, anchor));
        frame->shown = frame->window;
        frame->visible = 1;
        break;
    }
    case kMsgClose:
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        if (frame->window != 0) {
            IT_ViewDispose(frame->window);
            frame->window = 0;
        }
        break;
    case kMsgDispose:
        IndirectSetLock(data, 0);

        TRACE_ERR(IndirectSetSize(data, 0));
        break;

    case kMsgHitTest:
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        ASSERT(a != 0);
        ASSERT(b != 0);

        ASSERT_STATE(frame->window != 0);

        THROW_ERR(_IT_ViewHandleTest(frame->shown, a, b));
        break;

    case kMsgClick:
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        ASSERT(a != 0);
        ASSERT(b != 0);
        if (!DT_IsRectEmpty(&frame->bounds) &&
            DT_IsPointInRect(&((ITInputEvent *)a)->where, &frame->bounds))
            *(unsigned char *)b = 1;
        break;
    case kMsgPaint:
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        if (frame->window != 0) {
            WindowNode *window = gIT_CurrentView;
            ITControl *control = gIT_CurrentItem;
            gIT_CurrentView = 0;
            gIT_CurrentItem = 0;
            err = _IT_ViewHandleDraw(frame->shown, a, 1);
            gIT_CurrentView = window;
            gIT_CurrentItem = control;

            THROW_ERR(err);
        }
        break;

    case kMsgIdle:
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);

        if (frame->window != 0)
            THROW_ERR(_IT_ViewHandleIdle(frame->shown));
        break;

    case kMsgUnsent:
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        break;
    case kMsgTrack:
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        ASSERT(a != 0);
        ASSERT(b != 0);
        CopyDT_2SysPoint(&pt, &((ITInputEvent *)a)->where);

        if (frame->window != 0)
            THROW_ERR(_IT_ViewHandleClick(frame->shown, a, b));
        break;

    case kMsgKey:
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        ASSERT(a != 0);
        ASSERT(b != 0);

        if (frame->window != 0)
            THROW_ERR(_IT_ViewHandleKey(frame->shown, a, b));
        break;

    case kMsgPress:
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        break;
    case kMsgCursor:
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        ASSERT(a != 0);
        ASSERT(b != 0);

        if (frame->window != 0)
            THROW_ERR(_IT_ViewHandleCursor(frame->shown, a, b));
        break;
    case kMsgEdit + kEditUndo:
    case kMsgEdit + kEditCut:
    case kMsgEdit + kEditCopy:
    case kMsgEdit + kEditPaste:
    case kMsgEdit + kEditClear:
    case kMsgEdit + kEditSelectAll:
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        if (frame->window != 0) {

            THROW_ERR(_IT_ViewGetFocus(frame->shown, &focused, 0, 0));

            if (focused != 0)
                THROW_ERR(_IT_ViewHandleEdit(frame->shown, msg - kMsgEdit, &click)); /* BUG: b is meant */
        }
        break;
    case kMsgActivate:
    case kMsgDeactivate:
        frame->active = AsByte(msg == kMsgActivate);
        if (frame->window != 0)
            THROW_ERR(_IT_ViewHandleActivate(frame->shown, msg == kMsgActivate));
        break;

    case kMsgItems:
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        ASSERT(b != 0);

        TRACE_ERR(IndirectSetSize(b, 0));
        THROW_ERR(_IT_ViewQueryFocus(frame->shown, b));
        break;

    case kMsgFocus:
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);

        THROW_ERR(_IT_ViewSetFocus(frame->shown, 0, a, 0));
        break;

    case kMsgGetBounds:
        ASSERT(b != 0);
        *(ITRect *)b = frame->bounds;
        break;
    case kMsgBounds:
        ASSERT(a != 0);
        if (frame->shown != 0) {
            WindowNode *window = gIT_CurrentView;
            ITControl *control = gIT_CurrentItem;
            gIT_CurrentView = 0;
            gIT_CurrentItem = 0;
            err = _IT_ViewSetRect(frame->shown, a);
            gIT_CurrentView = window;
            gIT_CurrentItem = control;

            THROW_ERR(err);
        }
        frame->bounds = *(ITRect *)a;
        break;

    case kMsgGetTitle:
        ASSERT(b != 0);
        THROW_ERR(IndirectSetSize(b, 0));
        break;

    case kMsgTitle:
        ASSERT(a != 0);
        break;
    case kMsgGetText:
        ASSERT(b != 0);

        ASSERT(!IndirectGetLock(b));

        THROW_ERR(IndirectSetSize(b, 0));
        break;

    case kMsgSetText:
        ASSERT(a != 0);

        ASSERT(!IndirectGetLock(a));

        THROW(kATErrUnsupported);
        break;

    case kMsgChild:
        ASSERT(b != 0);
        *(WindowNode **)b = frame->window;
        break;
    case kMsgSetValue:
        THROW(kATErrUnsupported);
        break;

    case kMsgVisible:
        ASSERT(b != 0);
        *(unsigned char *)b = frame->visible;
        break;
    case kMsgShow:
        frame->visible = AsByte(a);
        if (frame->shown != 0) {
            WindowNode *window = gIT_CurrentView;
            ITControl *control = gIT_CurrentItem;
            gIT_CurrentView = 0;
            gIT_CurrentItem = 0;
            err = _IT_ViewSetEnabled(frame->shown, AsByte(a), frame->shown->enabled);
            gIT_CurrentView = window;
            gIT_CurrentItem = control;
            THROW_ERR(err);
        }
        break;

    case kMsgEnabled:
        ASSERT(b != 0);
        *(unsigned char *)b = frame->shown->enabled;
        break;
    case kMsgEnable:
        if (frame->shown != 0) {
            WindowNode *window = gIT_CurrentView;
            ITControl *control = gIT_CurrentItem;
            gIT_CurrentView = 0;
            gIT_CurrentItem = 0;
            err = _IT_ViewSetEnabled(frame->shown, frame->shown->visible, AsByte(a));
            gIT_CurrentView = window;
            gIT_CurrentItem = control;
            THROW_ERR(err);
        }
        break;

    case kMsgGetFore:
    case kMsgGetBack:
        ASSERT(a != 0);
        ASSERT(b != 0);
        *(ITColor *)b = msg == kMsgGetFore ? frame->shown->fore : frame->shown->back;
        break;
    case kMsgFore:
    case kMsgBack:
        ASSERT(a != 0);
        ASSERT(b != 0);
        if (msg == kMsgFore)
            frame->shown->fore = *(ITColor *)b;
        else
            frame->shown->back = *(ITColor *)b;

        THROW_ERR(_IT_ViewInvalidate(frame->shown));
        break;
    }
done:
    if (file != 0)
        MemoryDeallocate(file);
    if (anchor != 0)
        MemoryDeallocate(anchor);
    return err;
}
