// COMPILE: -opt level=2,intrinsics,space -enum min -align 8 -Cpp_exceptions off
// COMPILER: mwccsym2 2.4.7 build 335 + MSL 2001
// COMPILE-WHY: AmbrosiaTools' line
/* POPUP: a combo box over its ITEM elements */

#include "burgertypes.h"
#include "burgerplat.h"
#include "burger.h"
#include "ambrosia.h"
#if TARGET_OS_MAC
#include <ControlDefinitions.h>
#include "../mac/at/atplatmac.h"
#else
#include "win32.h"
#endif
#include "ittoolkit.h"

#if TARGET_OS_MAC && !TARGET_CPU_68K && NOVA_VER > 10008
#pragma options align=mac68k
#endif
typedef struct ITPopup {
#if NOVA_VER <= 10008
    char title[256];
#else
    void **title;
    unsigned char language;                      /* the LANGUAGE popup: the window's languages, on Carbon alone */
#endif
    ITRect bounds;
    int32_t selected;                            /* from 0 when opened, from 1 once set */
    unsigned char active;
    unsigned char visible;
    unsigned char enabled;
#if TARGET_OS_MAC
    ControlHandle control;
    MenuHandle menu;
#else
    HWND control; /* the combo box */
#endif
} ITPopup;
#if TARGET_OS_MAC
#pragma options align=reset
#endif

#if TARGET_OS_MAC
#define kFirstMenuID        -30000
#define kPopupMenuProc      1008

#if TARGET_API_MAC_CARBON
/* Universal Interfaces have it since 3.4 */
extern OSStatus SetMenuItemTextWithCFString(MenuRef menu, MenuItemIndex item, CFStringRef string);
#define SET_HILITE(part) do { \
        Boolean shown = IsControlVisible(popup->control); \
        HiliteControl(popup->control, (part)); \
        if (shown) \
            SetControlVisibility(popup->control, true, false); \
    } while (0)
#else
#define SET_HILITE(part)    ((*popup->control)->contrlHilite = (part))
#endif
#else
#define kDropHeight         200
#define kPopupStyle         (WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST)
#endif

/* an ITEM titled "-" is a dividing line on the Mac and left out on Windows */
// FUNCTION: EVNOVA 0x0052174c
#line 10
AT_FUNC int32_t IT_PopupHandler(void *hwnd, void *dc, ITElement *element, void **data, ULong msg, void *a,
                          void *b)
{
    ITPopup *popup = *data;
#if !TARGET_OS_MAC && NOVA_VER > 10006
    unsigned char wide = 0;
#endif
    int32_t err = 0;
    unsigned char update = 0;
#if NOVA_VER <= 10008
    unsigned char next = 0;
#endif
    ITElement *item;
    char *name;
    unsigned char skip;
    DTSysPoint pt;
    DTSysRect r;
#if TARGET_OS_MAC
    CGrafPtr savedPort;
    GDHandle savedDevice;
#if !TARGET_API_MAC_CARBON
    void *owner;
#endif
    void *procs;
#if TARGET_API_MAC_CARBON && NOVA_VER > 10008
    CFStringRef string = 0;
    int32_t i;
    unsigned short wide[256];
#endif
    short id;
#if NOVA_VER > 10008
    char text[256];
#endif
    Str255 title;
#else
#if NOVA_VER > 10006
    char text[256];
#endif
    POINT origin;
#endif

    ASSERT(data != 0);
    ASSERT(*data != 0);


    if (msg == kMsgCreate)
        ASSERT_STATE(IndirectGetSize(data) == 0);
    if (msg != kMsgCreate)
        ASSERT_STATE(IndirectGetSize(data) != 0);
#if TARGET_OS_MAC
    GetGWorld(&savedPort, &savedDevice);
    if (dc != 0)
        SetGWorld(dc, GetMainDevice());
#endif
    switch (msg) {
    case kMsgCreate:





        THROW_ERR(IndirectSetSize(data, sizeof(ITPopup)));
        IndirectSetLock(data, 1);
        popup = *data;
        MemoryClear(*data, sizeof(ITPopup));
#if NOVA_VER > 10008
        THROW_IF((popup->title = IndirectAllocate(0)) == 0, kATErrNoMemory);
        if ((name = IT_ItemCallbackGetParam("LANGUAGE", 0)) != 0)
            popup->language = 1;
#endif
        popup->enabled = 1;
        popup->visible = 1;
        popup->active = 1;
#if NOVA_VER > 10008
#if TARGET_API_MAC_CARBON
        if (popup->language && IT_ItemCallbackGetLanguageCount() <= 1)
#else
        if (popup->language)
#endif
            popup->visible = 0;
#endif
        break;
    case kMsgOpen:
#line 87
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);




        ASSERT_STATE(popup->control == 0);
#if TARGET_OS_MAC
        ASSERT_STATE(popup->menu == 0);
#if NOVA_VER <= 10008
        C2PStringCopy(title, popup->title);
#else
#if TARGET_API_MAC_CARBON
        title[0] = 0;
        if (!IndirectIsUnicode(popup->title, 0))
#endif
        {
            StringCopySafe(text, *popup->title, MIN(IndirectGetSize(popup->title) + 1, kTextMax));
            C2PStringCopy(title, text);
        }
#endif
        CopyDT_2SysRect(&r, &popup->bounds);
        id = kFirstMenuID;
        while (GetMenuHandle(id) != 0)
            id++;
#line 108
        THROW_IF((popup->menu = NewMenu(id, (unsigned char *)"\0")) == 0, kATErrNoMemory);
        InsertMenu(popup->menu, hierMenu);




        THROW_IF((popup->control = NewControl(hwnd, &r, title, popup->visible, 0, id, 0, kPopupMenuProc, 0)) == 0, kATErrNoMemory);
#if TARGET_API_MAC_CARBON && NOVA_VER > 10008
        if (IndirectIsUnicode(popup->title, 0)) {
            THROW_IF((string = CFStringCreateFromIndirect(popup->title)) == 0, kATErrNoMemory);
            TRACE_ERR(SetControlTitleWithCFString(popup->control, string));
            CFRelease(string);
            string = 0;
        }
#endif
#else
#if NOVA_VER > 10008
        StringCopySafe(text, *popup->title, MIN(IndirectGetSize(popup->title) + 1, kTextMax));
#endif
        THROW_IF_AS((popup->control = CreateWindowExA(0, "COMBOBOX", 0, kPopupStyle,
                                                      popup->bounds.left, popup->bounds.top,
                                                      popup->bounds.right - popup->bounds.left,
                                                      popup->bounds.bottom - popup->bounds.top, hwnd, 0,
                                                      (HINSTANCE)GetWindowLongA(hwnd, GWL_HINSTANCE), 0)) == 0,
                    GetLastError(), kITErrUnexpected);
#endif
        update = 1;
        popup->selected = 0;
#if TARGET_API_MAC_CARBON && NOVA_VER > 10008
        if (popup->language) {
            for (i = 0; IT_ItemCallbackGetLanguageTitleByIndex(i, wide); i++) {
                AppendMenu(popup->menu, (unsigned char *)"\001 ");
                THROW_IF((string = CFStringCreateFromUnicode(wide, -1)) == 0, kATErrNoMemory);
                TRACE_ERR(SetMenuItemTextWithCFString(popup->menu, i + 1, string));
                CFRelease(string);
                string = 0;
            }
            popup->selected = IT_ItemCallbackGetLanguageIndex(0, 0);
        } else
#endif
        {
#if NOVA_VER <= 10008
            item = element;
            while ((item = _IT_ParseTreeFindNextTag(element, item, "ITEM", next)) != 0) {
#else
            ITElement *root = element;

            item = 0;
            while (root != 0 && (item = _IT_ParseTreeFindNextTag(root, item, "ITEM", AsByte(item != 0)))
                   != 0) {
#endif
                name = _IT_SimpleFindAttribute(item, "TITLE");
#if TARGET_API_MAC_CARBON && NOVA_VER > 10008
                if (item->wide)
                    skip = !name || !*(unsigned short *)name || !UnicodeCompare((unsigned short *)name, L"-");
                else
#endif
#if NOVA_VER <= 10008
                skip = AsByte(!name || !*name || !StringCompare(name, "-"));
#else
                skip = !name || !*(const char *)name || !StringCompare(name, "-");
#endif
#if TARGET_OS_MAC
                AppendMenu(popup->menu, (unsigned char *)(skip ? "\001-" : "\001 "));
#if TARGET_API_MAC_CARBON && NOVA_VER > 10008
                if (!skip) {
                    if (item->wide) {
                        THROW_IF((string = CFStringCreateFromUnicode((unsigned short *)name, -1)) == 0,
                                 kATErrNoMemory);
                        TRACE_ERR(SetMenuItemTextWithCFString(popup->menu,
                                                              CountMenuItems(popup->menu), string));
                        CFRelease(string);
                        string = 0;
                    } else {
                        SetMenuItemText(popup->menu, CountMenuItems(popup->menu), C2PStringCopy(title, name));
                    }
                }
#else
                if (!skip)
                    SetMenuItemText(popup->menu, CountMenuItems(popup->menu), C2PStringCopy(title, name));
#endif
                if (!skip && _IT_SimpleFindAttribute(item, "DEFAULT") != 0)
                    popup->selected = CountMenuItems(popup->menu) - 1;
#else
                if (!skip)
                    SendMessageA(popup->control, CB_ADDSTRING, 0, (int32_t)name);
                if (!skip && _IT_SimpleFindAttribute(item, "DEFAULT") != 0)
                    popup->selected = SendMessageA(popup->control, CB_GETCOUNT, 0, 0) - 1;
#endif
#if NOVA_VER <= 10008
                next = 1;
#endif
            }
        }
#if TARGET_OS_MAC
        if (CountMenuItems(popup->menu) == 0)
            AppendMenu(popup->menu, (unsigned char *)"\004none");
        SetControlMaximum(popup->control, CountMenuItems(popup->menu));
        SetControlMinimum(popup->control, 1);
        SetControlValue(popup->control, popup->selected + 1);
#else
        if (SendMessageA(popup->control, CB_GETCOUNT, 0, 0) == 0)
            SendMessageA(popup->control, CB_ADDSTRING, 0, (int32_t)"none");
        SendMessageA(popup->control, CB_SETCURSEL, 0, 0); /* BUG: popup->selected is meant */
        SetWindowPos(popup->control, 0, popup->bounds.left, popup->bounds.top,
                     popup->bounds.right - popup->bounds.left,
                     popup->bounds.bottom - popup->bounds.top + kDropHeight, SWP_NOACTIVATE);
#endif
        break;
    case kMsgClose:
#line 176
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
#if TARGET_OS_MAC
        if (popup->control != 0)
            DisposeControl(popup->control);
        popup->control = 0;
        popup->menu = 0;
#else
        if (popup->control != 0)
            DestroyWindow(popup->control);
        popup->control = 0;
#endif
        break;
    case kMsgDispose:
#if NOVA_VER > 10008
        if (popup->title != 0) {
            IndirectDeallocate(popup->title);
            popup->title = 0;
        }
#endif
        IndirectSetLock(data, 0);
#line 193
        TRACE_ERR(IndirectSetSize(data, 0));
        break;
    case kMsgHitTest:
#line 202
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        ASSERT(a != 0);
        ASSERT(b != 0);




        ASSERT_STATE(popup->control != 0);
        if (popup->control == a)
            *(unsigned char *)b = 1;
        break;
    case kMsgClick:
#line 229
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        ASSERT(a != 0);
        ASSERT(b != 0);
        CopyDT_2SysPoint(&pt, &((ITInputEvent *)a)->where);
#line 240
        ASSERT_STATE(popup->control != 0);
#if TARGET_OS_MAC
        if (TestControl(popup->control, pt) != 0)
            *(unsigned char *)b = 1;
#else
        if (IsWindowVisible(popup->control) && popup->control == ChildWindowFromPoint(hwnd, pt))
            *(unsigned char *)b = 1;
#endif
        break;
    case kMsgPaint:
#line 261
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);




        ASSERT_STATE(popup->control != 0);
#if !TARGET_OS_MAC
        if (popup->control != 0) {
            void *windowDC = GetDC(hwnd);

            SetViewportOrgEx(dc, popup->bounds.left, popup->bounds.top, &origin);
            SendMessageA(popup->control, dc == windowDC ? WM_PAINT : WM_PRINT, (unsigned int)dc,
                         PRF_CHECKVISIBLE | PRF_CLIENT);
            SetViewportOrgEx(dc, origin.x, origin.y, &origin);
            ReleaseDC(hwnd, windowDC);
        }
#elif TARGET_API_MAC_CARBON
        procs = GetPortGrafProcs(dc);
        SetPortGrafProcs(dc, &gIT_EraseProcs);
        DrawControlInCurrentPort(popup->control);
        SetPortGrafProcs(dc, procs);
#else
        owner = (*popup->control)->contrlOwner;
        (*popup->control)->contrlOwner = dc;
        procs = ((CGrafPtr)dc)->grafProcs;
        ((CGrafPtr)dc)->grafProcs = &gIT_EraseProcs;
        Draw1Control(popup->control);
        ((CGrafPtr)dc)->grafProcs = procs;
        (*popup->control)->contrlOwner = owner;
#endif
        break;
    case kMsgIdle:
#line 309
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
#line 317
        ASSERT_STATE(popup->control != 0);
        break;
    case kMsgUnsent:
#line 330
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
#line 338
        ASSERT_STATE(popup->control != 0);
        break;
    case kMsgTrack:
#line 351
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        ASSERT(a != 0);
        ASSERT(b != 0);
        CopyDT_2SysPoint(&pt, &((ITInputEvent *)a)->where);
#line 362
        ASSERT_STATE(popup->control != 0);
#if TARGET_OS_MAC
        if (TrackControl(popup->control, pt, (ControlActionUPP)-1) != 0) {
#ifdef IT_UNICODE
            if (popup->language) {
                if (IT_ItemCallbackGetLanguageNameByIndex(GetControlValue(popup->control) - 1,
                                                          ((ITClick *)b)->language)) {
                    ((ITClick *)b)->followed = 1;
                    ((ITClick *)b)->hasLanguage = 1;
                } else {
                    SysBeep(kBeepTicks);
                }
            } else
#endif
                *(unsigned char *)b = 1;
        }
#endif
        break;
    case kMsgKey:
#line 378
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        ASSERT(a != 0);
        ASSERT(b != 0);




        ASSERT_STATE(popup->control != 0);
        break;
    case kMsgPress:
#line 399
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);




        ASSERT_STATE(popup->control != 0);
#if TARGET_OS_MAC
        HiliteControl(popup->control, kControlButtonPart);
        SystemWait(kPressMs);
        HiliteControl(popup->control, !popup->active ? kControlInactivePart :
                                      !popup->enabled || !IT_ItemCallbackIsViewEnabled()
                      ? kControlDisabledPart : kControlNoPart);
#else
        SendMessageA(popup->control, BM_SETSTATE, 1, 0); /* BUG: a button's message: a combo box does nothing with it */
        SystemWait(kPressMs);
        SendMessageA(popup->control, BM_SETSTATE, 0, 0);
#endif
        break;
    case kMsgCursor:
#line 429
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
#line 449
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
#line 484
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        ASSERT(b != 0);
#if !TARGET_OS_MAC
        if (popup->enabled && IT_ItemCallbackIsViewEnabled())
            THROW_ERR(IndirectAppendData(b, &popup->control, sizeof(popup->control)));
#endif
        break;
    case kMsgFocus:
#line 500
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
#if !TARGET_OS_MAC
        SetFocus(popup->control);
#endif
        break;
    case kMsgGetBounds:
#line 514
        ASSERT(b != 0);
        *(ITRect *)b = popup->bounds;
        break;
    case kMsgBounds:
#line 525
        ASSERT(a != 0);
        popup->bounds = *(ITRect *)a;
        CopyDT_2SysRect(&r, &popup->bounds);
#if TARGET_OS_MAC
        if (popup->control != 0) {
#if TARGET_API_MAC_CARBON
            Boolean shown = IsControlVisible(popup->control);
            if (shown)
                SetControlVisibility(popup->control, false, false);
            SetControlBounds(popup->control, &r);
            if (shown)
                SetControlVisibility(popup->control, true, false);
#else
            (*popup->control)->contrlRect = r;
#endif
        }
#else
        if (popup->control != 0)
            THROW_IF_AS(!MoveWindow(popup->control, r.left, r.top, r.right - r.left, r.bottom - r.top, 1),
                        GetLastError(), kITErrUnexpected);
#endif
        break;
    case kMsgGetTitle:
#line 557
        ASSERT(b != 0);
#if NOVA_VER <= 10008
        StringCopySafe(b, popup->title, sizeof(popup->title));
#else
        ASSERT_STATE(popup->title != 0);
        THROW_ERR(IndirectReplace(b, popup->title));
#endif
        break;
    case kMsgTitle:



        ASSERT(a != 0);
#if NOVA_VER <= 10008
        StringCopySafe(popup->title, a, sizeof(popup->title));
#else
        ASSERT_STATE(popup->title != 0);
        THROW_ERR(IndirectReplace(popup->title, a));
#endif
#if TARGET_OS_MAC
        if (popup->control != 0) {
#if TARGET_API_MAC_CARBON
#if NOVA_VER <= 10008
            Str255 newTitle;
#endif
            Boolean shown = IsControlVisible(popup->control);
            if (shown)
                SetControlVisibility(popup->control, false, false);
#if NOVA_VER <= 10008
            SetControlTitle(popup->control, C2PStringCopy(newTitle, popup->title));
#else
            if (IndirectIsUnicode(popup->title, 0)) {
                THROW_IF((string = CFStringCreateFromIndirect(popup->title)) == 0, kATErrNoMemory);
                TRACE_ERR(SetControlTitleWithCFString(popup->control, string));
                CFRelease(string);
                string = 0;
            } else {
                StringCopySafe(text, *popup->title, MIN(IndirectGetSize(popup->title) + 1, kTextMax));
                SetControlTitle(popup->control, C2PStringCopy(title, text));
            }
#endif
            if (shown)
                SetControlVisibility(popup->control, true, false);
#elif NOVA_VER <= 10008
            C2PStringCopy((*popup->control)->contrlTitle, popup->title);
#else
            StringCopySafe(text, *popup->title, MIN(IndirectGetSize(popup->title) + 1, kTextMax));
            C2PStringCopy((*popup->control)->contrlTitle, text);
#endif
        }
#elif NOVA_VER <= 10006
        if (popup->control != 0)
            THROW_IF_AS(!SetWindowTextA(popup->control, popup->title), GetLastError(), kITErrUnexpected);
#else
        if (popup->control != 0) {
            StringCopySafe(text, *popup->title, MIN(IndirectGetSize(popup->title) + 1, kTextMax));
            THROW_IF_AS(!SetWindowTextA(popup->control, text), GetLastError(), kITErrUnexpected);
        }
#endif
        break;
    case kMsgGetText: {
        int32_t index;

#line 604
        ASSERT(b != 0);


        THROW_ERR(IT_PopupHandler(hwnd, dc, element, data, kMsgGetValue, 0, &index));
        if (popup->control != 0) {
#if TARGET_OS_MAC
            Str255 value;

            GetMenuItemText(popup->menu, index, value);


            THROW_ERR(IndirectReplaceData(b, &value[1], value[0]));
#else
            ULong length = GetWindowTextLengthA(popup->control);

            THROW_ERR(IndirectSetSize(b, length + 1));
            GetWindowTextA(popup->control, *(char **)b, length + 1);
            THROW_ERR(IndirectSetSize(b, length));
#endif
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
#if TARGET_OS_MAC
            Str255 entry;
#if TARGET_API_MAC_CARBON
            Boolean shown;
#endif
#endif

            if (length > kTextMax - 1)
                length = kTextMax - 1;
            MemoryCopy(value, *handle, length);
            value[length] = 0;
#if TARGET_OS_MAC
            for (length = GetControlMinimum(popup->control); length <= GetControlMaximum(popup->control);
                 length++) {
                GetMenuItemText(popup->menu, length, entry);
                P2CString(entry);
                if (StringCompare(value, (char *)entry) == 0)
                    break;
            }
#line 656
            THROW_IF(length > GetControlMaximum(popup->control), kATErrNotFound);
#if TARGET_API_MAC_CARBON
            shown = IsControlVisible(popup->control);
            if (shown)
                SetControlVisibility(popup->control, false, false);
            SetControlValue(popup->control, length);
            if (shown)
                SetControlVisibility(popup->control, true, false);
#else
            (*popup->control)->contrlValue = length;
#endif
#else
            THROW_IF_AS(SendMessageA(popup->control, CB_SELECTSTRING, -1, (int32_t)value) == CB_ERR, CB_ERR,
                        kATErrNotFound);
#endif
        }
        break;
    case kMsgGetValue:
#line 692
        ASSERT(b != 0);
        *(int32_t *)b = popup->selected;
        if (popup->control != 0)
#if TARGET_OS_MAC
            *(int32_t *)b = GetControlValue(popup->control);
#else
            *(int32_t *)b = SendMessageA(popup->control, CB_GETCURSEL, 0, 0) + 1;
#endif
        break;
    case kMsgSetValue:
        popup->selected = (int32_t)a;
        if (popup->control != 0) {
#if !TARGET_OS_MAC
            SendMessageA(popup->control, CB_SETCURSEL, popup->selected - 1, 0);
#elif TARGET_API_MAC_CARBON
            Boolean shown = IsControlVisible(popup->control);
            if (shown)
                SetControlVisibility(popup->control, false, false);
            SetControlValue(popup->control, popup->selected != 0 ? 1 : 0); /* BUG: the item is meant */
            if (shown)
                SetControlVisibility(popup->control, true, false);
#else
            (*popup->control)->contrlValue = popup->selected ? 1 : 0; /* BUG: the item is meant */
#endif
        }
        break;
    case kMsgVisible:
#line 737
        ASSERT(b != 0);
        *(unsigned char *)b = popup->visible;
        break;
    case kMsgShow:
        popup->visible = AsByte(a != 0);
#if NOVA_VER > 10008 && !TARGET_API_MAC_CARBON
        if (popup->language)
            popup->visible = 0;
#endif
        if (popup->control != 0)
#if !TARGET_OS_MAC
            ShowWindow(popup->control, popup->visible ? SW_SHOW : SW_HIDE);
#elif TARGET_API_MAC_CARBON
            SetControlVisibility(popup->control, popup->visible, false);
#else
            (*popup->control)->contrlVis = popup->visible ? 0xff : 0;
#endif
        break;
    case kMsgEnabled:
#line 768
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
#line 793
        ASSERT(a != 0);
        ASSERT(b != 0);
        break;
    case kMsgFore:
    case kMsgBack:
#line 805
        ASSERT(a != 0);
        ASSERT(b != 0);
        break;
    }
    if (update) {
#if TARGET_OS_MAC
        if (!popup->active)
            SET_HILITE(kControlInactivePart);
        else if (!popup->enabled || !IT_ItemCallbackIsViewEnabled())
            SET_HILITE(kControlDisabledPart);
        else
            SET_HILITE(kControlNoPart);
#else
        if (!popup->active)
            EnableWindow(popup->control, 0);
        else if (!popup->enabled || !IT_ItemCallbackIsViewEnabled())
            EnableWindow(popup->control, 0);
        else
            EnableWindow(popup->control, 1);
#endif
    }
done:
#if TARGET_OS_MAC
#if TARGET_API_MAC_CARBON && NOVA_VER > 10008
    if (string != 0)
        CFRelease(string);
#endif
    SetGWorld(savedPort, savedDevice);
#endif
    return err;
}
