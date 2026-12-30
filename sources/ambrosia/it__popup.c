/* POPUP: a combo box over its ITEM elements */

#include "burgertypes.h"
#include "burgerplat.h"
#include "burger.h"
#include "ambrosia.h"
#include "win32.h"

typedef struct ITPopup {
    void **title;
    unsigned char language;
    ITRect bounds;
    int32_t selected;  /* from 0 when opened, from 1 once set */
    unsigned char active;
    unsigned char visible;
    unsigned char enabled;
    HWND control;      /* the combo box */
} ITPopup;

#define kDropHeight         200
#define kPopupStyle         (WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST)

/* an ITEM titled "-" is left out */
// FUNCTION: EVNOVA 0x0052174c
int32_t IT_PopupHandler(void *hwnd, void *dc, ITElement *element, void **data, ULong msg, void *a,
                          void *b)
{
    ITPopup *popup = *data;
    unsigned char wide = 0;
    int32_t err = 0;
    unsigned char update = 0;
    ITElement *item;
    char *name;
    unsigned char skip;
    DTSysPoint pt;
    DTSysRect r;
    char text[256];
    POINT origin;

    ASSERT(data != 0);
    ASSERT(*data != 0);

    if (msg == kMsgCreate)
        ASSERT_STATE(IndirectGetSize(data) == 0);
    if (msg != kMsgCreate)
        ASSERT_STATE(IndirectGetSize(data) != 0);
    switch (msg) {
    case kMsgCreate:

        THROW_ERR(IndirectSetSize(data, sizeof(ITPopup)));
        IndirectSetLock(data, 1);
        popup = *data;
        MemoryClear(*data, sizeof(ITPopup));
        THROW_IF((popup->title = IndirectAllocate(0)) == 0, kATErrNoMemory);
        if ((name = IT_ItemCallbackGetParam("LANGUAGE", 0)) != 0)
            popup->language = 1;
        popup->enabled = 1;
        popup->visible = 1;
        popup->active = 1;
        if (popup->language)
            popup->visible = 0;
        break;
    case kMsgOpen:
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);

        ASSERT_STATE(popup->control == 0);
        StringCopySafe(text, *popup->title, MIN(IndirectGetSize(popup->title) + 1, kTextMax));
        THROW_IF_AS((popup->control = CreateWindowExA(0, "COMBOBOX", 0, kPopupStyle,
                                                      popup->bounds.left, popup->bounds.top,
                                                      popup->bounds.right - popup->bounds.left,
                                                      popup->bounds.bottom - popup->bounds.top, hwnd, 0,
                                                      (HINSTANCE)GetWindowLongA(hwnd, GWL_HINSTANCE), 0)) == 0,
                    GetLastError(), kITErrUnexpected);
        update = 1;
        popup->selected = 0;
        {
            ITElement *root = element;

            item = 0;
            while (root != 0 && (item = _IT_ParseTreeFindNextTag(root, item, "ITEM", AsByte(item != 0)))
                   != 0) {
                name = _IT_SimpleFindAttribute(item, "TITLE");
                skip = !name || !*(const char *)name || !StringCompare(name, "-");
                if (!skip)
                    SendMessageA(popup->control, CB_ADDSTRING, 0, (int32_t)name);
                if (!skip && _IT_SimpleFindAttribute(item, "DEFAULT") != 0)
                    popup->selected = SendMessageA(popup->control, CB_GETCOUNT, 0, 0) - 1;
            }
        }
        if (SendMessageA(popup->control, CB_GETCOUNT, 0, 0) == 0)
            SendMessageA(popup->control, CB_ADDSTRING, 0, (int32_t)"none");
        SendMessageA(popup->control, CB_SETCURSEL, 0, 0); /* BUG: popup->selected is meant */
        SetWindowPos(popup->control, 0, popup->bounds.left, popup->bounds.top,
                     popup->bounds.right - popup->bounds.left,
                     popup->bounds.bottom - popup->bounds.top + kDropHeight, SWP_NOACTIVATE);
        break;
    case kMsgClose:
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        if (popup->control != 0)
            DestroyWindow(popup->control);
        popup->control = 0;
        break;
    case kMsgDispose:
        if (popup->title != 0) {
            IndirectDeallocate(popup->title);
            popup->title = 0;
        }
        IndirectSetLock(data, 0);
        TRACE_ERR(IndirectSetSize(data, 0));
        break;
    case kMsgHitTest:
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        ASSERT(a != 0);
        ASSERT(b != 0);

        ASSERT_STATE(popup->control != 0);
        if (popup->control == a)
            *(unsigned char *)b = 1;
        break;
    case kMsgClick:
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        ASSERT(a != 0);
        ASSERT(b != 0);
        CopyDT_2SysPoint(&pt, &((ITInputEvent *)a)->where);
        ASSERT_STATE(popup->control != 0);
        if (IsWindowVisible(popup->control) && popup->control == ChildWindowFromPoint(hwnd, pt))
            *(unsigned char *)b = 1;
        break;
    case kMsgPaint:
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);

        ASSERT_STATE(popup->control != 0);
        if (popup->control != 0) {
            void *windowDC = GetDC(hwnd);

            SetViewportOrgEx(dc, popup->bounds.left, popup->bounds.top, &origin);
            SendMessageA(popup->control, dc == windowDC ? WM_PAINT : WM_PRINT, (unsigned int)dc,
                         PRF_CHECKVISIBLE | PRF_CLIENT);
            SetViewportOrgEx(dc, origin.x, origin.y, &origin);
            ReleaseDC(hwnd, windowDC);
        }
        break;
    case kMsgIdle:
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        ASSERT_STATE(popup->control != 0);
        break;
    case kMsgUnsent:
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        ASSERT_STATE(popup->control != 0);
        break;
    case kMsgTrack:
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        ASSERT(a != 0);
        ASSERT(b != 0);
        CopyDT_2SysPoint(&pt, &((ITInputEvent *)a)->where);
        ASSERT_STATE(popup->control != 0);
        break;
    case kMsgKey:
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        ASSERT(a != 0);
        ASSERT(b != 0);

        ASSERT_STATE(popup->control != 0);
        break;
    case kMsgPress:
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);

        ASSERT_STATE(popup->control != 0);
        SendMessageA(popup->control, BM_SETSTATE, 1, 0); /* BUG: a button's message: a combo box does nothing with it */
        SystemWait(kPressMs);
        SendMessageA(popup->control, BM_SETSTATE, 0, 0);
        break;
    case kMsgCursor:
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        ASSERT(a != 0);
        ASSERT(b != 0);
        *(short *)b = 0;
        break;
    case kMsgEdit + kEditUndo:
    case kMsgEdit + kEditCut:
    case kMsgEdit + kEditCopy:
    case kMsgEdit + kEditPaste:
    case kMsgEdit + kEditClear:
    case kMsgEdit + kEditSelectAll:
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);

        ASSERT_STATE(popup->control != 0);
        break;
    case kMsgActivate:
    case kMsgDeactivate:
        popup->active = AsByte(msg == kMsgActivate);
        if (popup->control != 0)
            update = 1;
        break;
    case kMsgItems:
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        ASSERT(b != 0);
        if (popup->enabled && IT_ItemCallbackIsViewEnabled())
            THROW_ERR(IndirectAppendData(b, &popup->control, sizeof(popup->control)));
        break;
    case kMsgFocus:
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        SetFocus(popup->control);
        break;
    case kMsgGetBounds:
        ASSERT(b != 0);
        *(ITRect *)b = popup->bounds;
        break;
    case kMsgBounds:
        ASSERT(a != 0);
        popup->bounds = *(ITRect *)a;
        CopyDT_2SysRect(&r, &popup->bounds);
        if (popup->control != 0)
            THROW_IF_AS(!MoveWindow(popup->control, r.left, r.top, r.right - r.left, r.bottom - r.top, 1),
                        GetLastError(), kITErrUnexpected);
        break;
    case kMsgGetTitle:
        ASSERT(b != 0);
        ASSERT_STATE(popup->title != 0);
        THROW_ERR(IndirectReplace(b, popup->title));
        break;
    case kMsgTitle:

        ASSERT(a != 0);
        ASSERT_STATE(popup->title != 0);
        THROW_ERR(IndirectReplace(popup->title, a));
        if (popup->control != 0) {
            StringCopySafe(text, *popup->title, MIN(IndirectGetSize(popup->title) + 1, kTextMax));
            THROW_IF_AS(!SetWindowTextA(popup->control, text), GetLastError(), kITErrUnexpected);
        }
        break;
    case kMsgGetText: {
        int32_t index;

        ASSERT(b != 0);

        THROW_ERR(IT_PopupHandler(hwnd, dc, element, data, kMsgGetValue, 0, &index));
        if (popup->control != 0) {
            ULong length = GetWindowTextLengthA(popup->control);

            THROW_ERR(IndirectSetSize(b, length + 1));
            GetWindowTextA(popup->control, *(char **)b, length + 1);
            THROW_ERR(IndirectSetSize(b, length));
        } else

            THROW_ERR(IndirectSetSize(b, 0));
        break;
    }
    case kMsgSetText:

        ASSERT(a != 0);
        if (popup->control != 0) {
            void **handle = a;
            ULong length = IndirectGetSize(a);
            char value[256];

            if (length > kTextMax - 1)
                length = kTextMax - 1;
            MemoryCopy(value, *handle, length);
            value[length] = 0;
            THROW_IF_AS(SendMessageA(popup->control, CB_SELECTSTRING, -1, (int32_t)value) == CB_ERR, CB_ERR,
                        kATErrNotFound);
        }
        break;
    case kMsgGetValue:
        ASSERT(b != 0);
        *(int32_t *)b = popup->selected;
        if (popup->control != 0)
            *(int32_t *)b = SendMessageA(popup->control, CB_GETCURSEL, 0, 0) + 1;
        break;
    case kMsgSetValue:
        popup->selected = (int32_t)a;
        if (popup->control != 0) {
            SendMessageA(popup->control, CB_SETCURSEL, popup->selected - 1, 0);
        }
        break;
    case kMsgVisible:
        ASSERT(b != 0);
        *(unsigned char *)b = popup->visible;
        break;
    case kMsgShow:
        popup->visible = AsByte(a != 0);
        if (popup->language)
            popup->visible = 0;
        if (popup->control != 0)
            ShowWindow(popup->control, popup->visible ? SW_SHOW : SW_HIDE);
        break;
    case kMsgEnabled:
        ASSERT(b != 0);
        *(unsigned char *)b = popup->enabled;
        break;
    case kMsgEnable:
        popup->enabled = AsByte(a != 0);
        if (popup->control != 0)
            update = 1;
        break;
    case kMsgGetFore:
    case kMsgGetBack:
        ASSERT(a != 0);
        ASSERT(b != 0);
        break;
    case kMsgFore:
    case kMsgBack:
        ASSERT(a != 0);
        ASSERT(b != 0);
        break;
    }
    if (update) {
        if (!popup->active)
            EnableWindow(popup->control, 0);
        else if (!popup->enabled || !IT_ItemCallbackIsViewEnabled())
            EnableWindow(popup->control, 0);
        else
            EnableWindow(popup->control, 1);
    }
done:
    return err;
}
