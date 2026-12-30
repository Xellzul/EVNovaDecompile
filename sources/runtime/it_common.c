// COMPILE: -opt level=2,intrinsics,space -enum min -align 8 -Cpp_exceptions off
// COMPILER: mwccsym2 2.4.7 build 335 + MSL 2001
// COMPILE-WHY: AmbrosiaTools' line
/* the interface tool: opening and closing, the system's events, cursor, browser and languages */
#include "burgertypes.h"
#include "burger.h"
#include "ambrosia.h"
#include "burgerplat.h"
#if TARGET_OS_MAC
#include <InternetConfig.h>
#include <AppleEvents.h>
#include <Appearance.h>
#include <CFPreferences.h>
#include "../mac/at/atplatmac.h"
#else
#include "win32.h"
#endif
#include "ittoolkit.h"

short gIT_CursorID = -1;                         /* 0x00577000 the cursor shown */
#if TARGET_OS_MAC
#define kIdleTicks      6
#define kKeyCommand     cmdKey
#define kWaitCursor     watchCursor
#define kMaxLanguages   5

extern int32_t IT_GetPreferredLanguage(char *languages);

CQDProcs gIT_EraseProcs;
OSErr (*gIT_SetControlData)(ControlHandle control, short part, ResType tag, int32_t size, void *data);
#else
#define kArrowCursor   MAKEINTRESOURCEA(IDC_ARROW)
#define kWaitCursor    IDC_WAIT
#define kShellOk       32    /* ShellExecute's results up to here are errors */


static int32_t gIT_ClassMain = 0;                /* 0x00865b10 */
static int32_t gIT_ClassCloseBox = 0;            /* 0x00865b14 */
static int32_t gIT_ClassParent = 0;              /* 0x00865b18 */
HCURSOR gIT_HandCursor;                          /* 0x00870df8 */
#endif
unsigned char gIT_Open = 0;                      /* 0x00870e09 */
WindowNode *gIT_ViewList = 0;                    /* 0x00870184 */
WindowNode *gIT_CurrentView = 0;                 /* 0x00870084 the window a control proc serves */
ITControl *gIT_CurrentItem = 0;                  /* 0x00870028 the control it serves */
ControlType *gIT_HandlerList = 0;                /* 0x008700bc */
struct HashTable *gIT_DefaultHash = 0;           /* 0x00870074 */
#if TARGET_OS_MAC
unsigned char gIT_Appearance = 0;
unsigned char gIT_InternetConfig = 0;
Handle gIT_Cursor = 0;
struct ITSoundNode *gIT_SoundList = 0;
#endif
#if TARGET_API_MAC_CARBON
char gIT_LanguageHint[256] = "";
#endif

void IT_Idle(void);

// FUNCTION: EVNOVA 0x004eaac3
#line 83
AT_FUNC int32_t IT_Open(void)
{
#if TARGET_OS_MAC
    int32_t response;
#else
    WNDCLASSA wc;
#endif
    int32_t err;

    err = 0;
    if (!gIT_Open) {
        THROW_ERR_TEXT(PlatformOpen(), "Error opening Platform library");
        THROW_ERR_TEXT(FT_Open(), "Error opening File_Tool library");
        THROW_ERR_TEXT(DT_Open(), "Error opening Draw_Tool library");
        SystemSetIdleProc(IT_Idle);
        SystemSetQuitProc(IT_Close);
#if TARGET_OS_MAC
        if (!Gestalt(gestaltAppearanceAttr, &response)) {
#if !TARGET_API_MAC_CARBON && !TARGET_CPU_68K
            if ((gIT_SetControlData = _MacOSLoadCFMSymbol("AppearanceLib", "SetControlData")) != 0)
#endif
            if ((response & (1 << gestaltAppearanceExists)) != 0)
                gIT_Appearance = 1;
        }
        SetStdCProcs(&gIT_EraseProcs);
#line 113
        THROW_IF((gIT_EraseProcs.rectProc = NewQDRectUPP((QDRectProcPtr)_IT_ViewEraseRect)) == 0,
                 kATErrNoMemory);

        THROW_IF((gIT_EraseProcs.rgnProc = NewQDRgnUPP(_IT_ViewEraseRgn)) == 0, kATErrNoMemory);
#if TARGET_API_MAC_CARBON && NOVA_VER > 10006
        if (!SystemMacOSXOrLater())
#endif
        {
            ICInstance ic = 0;
            ProcessSerialNumber psn = { 0, kCurrentProcess };
            ProcessInfoRec info;
            FSSpec spec;
            Str255 name;

            info.processInfoLength = sizeof(info);
            info.processAppSpec = &spec;
            info.processName = name;
            if (GetProcessInformation(&psn, &info))
                info.processSignature = '????';
#if !TARGET_API_MAC_CARBON && !TARGET_CPU_68K
            if (ICStart != 0)
#endif
            if (ICStart(&ic, info.processSignature))
                ic = 0;
            if (ic != 0) {
                ICStop(ic);
                gIT_InternetConfig = 1;
            }
        }
#ifdef IT_UNICODE
        IT_GetPreferredLanguage(gIT_LanguageHint);
#endif
#else
        wc.lpszClassName = "interface_tool";
        wc.hInstance = GetModuleHandleA(0);
        wc.lpfnWndProc = IT_WindowProc;
        wc.hCursor = LoadCursorA(0, kArrowCursor);
        wc.hIcon = LoadIconA(GetModuleHandleA(0), "IDI_APPICON");
        wc.lpszMenuName = 0;
        wc.hbrBackground = GetStockObject(GRAY_BRUSH);
        wc.style = CS_NOCLOSE;
        wc.cbClsExtra = 0;
        wc.cbWndExtra = 0;
        if (gIT_ClassMain == 0) {
            THROW_IF_AS(RegisterClassA(&wc) == 0, GetLastError(), kITErrUnexpected);
            gIT_ClassMain = 1;
        }

        wc.lpszClassName = "interface_tool_closebox";
        wc.hInstance = GetModuleHandleA(0);
        wc.lpfnWndProc = IT_WindowProc;
        wc.hCursor = LoadCursorA(0, kArrowCursor);
        wc.hIcon = LoadIconA(GetModuleHandleA(0), "IDI_APPICON");
        wc.lpszMenuName = 0;
        wc.hbrBackground = GetStockObject(GRAY_BRUSH);
        wc.style = 0;
        wc.cbClsExtra = 0;
        wc.cbWndExtra = 0;
        if (gIT_ClassCloseBox == 0) {
            THROW_IF_AS(RegisterClassA(&wc) == 0, GetLastError(), kITErrUnexpected);
            gIT_ClassCloseBox = 1;
        }

        wc.lpszClassName = "interface_tool_parent";
        wc.hInstance = GetModuleHandleA(0);
        wc.lpfnWndProc = IT_WindowProc;
        wc.hCursor = LoadCursorA(0, kArrowCursor);
        wc.hIcon = LoadIconA(GetModuleHandleA(0), "IDI_APPICON");
        wc.lpszMenuName = 0;
        wc.hbrBackground = GetStockObject(GRAY_BRUSH);
        wc.style = 0;
        wc.cbClsExtra = 0;
        wc.cbWndExtra = 0;
        if (gIT_ClassParent == 0) {
            THROW_IF_AS(RegisterClassA(&wc) == 0, GetLastError(), kITErrUnexpected);
            gIT_ClassParent = 1;
        }
#endif
        gIT_Open = 1;
#line 204
        THROW_ERR(IT_ItemHandlerInstall(0, "BUTTON", IT_ButtonHandler));

        THROW_ERR(IT_ItemHandlerInstall(0, "IMAGE", IT_ButtonHandler));

        THROW_ERR(IT_ItemHandlerInstall(0, "IMG", IT_ButtonHandler));

        THROW_ERR(IT_ItemHandlerInstall(0, "BORDER", IT_BorderHandler));

        THROW_ERR(IT_ItemHandlerInstall(0, "FRAME", IT_FrameHandler));

        THROW_ERR(IT_ItemHandlerInstall(0, "POPUP", IT_PopupHandler));

        THROW_ERR(IT_ItemHandlerInstall(0, "TEXTBOX", IT_TextHandler));
    }
done:
    if (err != 0)
        IT_Close();
    return err;
}

// FUNCTION: EVNOVA 0x004ead8e
void IT_Idle(void)
{
    int32_t err = 0;
    WindowNode *window;

#if TARGET_API_MAC_CARBON
    _IT_CheckForMissingWindows(0);
#endif
#if TARGET_OS_MAC
    _IT_SoundDispose(0);
#endif
    for (window = gIT_ViewList; window != 0; window = window->next) {
        if (window->dirty)
            _IT_ViewValidate(window);
        _IT_ViewHandleIdle(window);
    }
}

// FUNCTION: EVNOVA 0x004eadb7
void IT_Close(void)
{
    int32_t err = 0;
    WindowNode *window;
    ControlType *handler;

#if TARGET_API_MAC_CARBON
    _IT_CheckForMissingWindows(0);
#endif
    while ((window = gIT_ViewList) != 0) {
        while (window->parent != 0)
            window = window->parent;
        IT_ViewDispose(window);
    }
    while ((handler = gIT_HandlerList) != 0) {
        gIT_HandlerList = handler->next;
        MemoryDeallocate(handler);
    }
    if (gIT_DefaultHash != 0) {
        HashDispose(gIT_DefaultHash);
        gIT_DefaultHash = 0;
    }
#if TARGET_OS_MAC
    _IT_SoundDispose(1);
    InitCursor();
    if (gIT_Cursor != 0) {
        DisposeHandle(gIT_Cursor);
        gIT_Cursor = 0;
    }
#else
    if (gIT_HandCursor != 0) {
        DestroyCursor(gIT_HandCursor);
        gIT_HandCursor = 0;
    }
#endif
    gIT_CursorID = -1;
    gIT_Open = 0;
}

// FUNCTION: EVNOVA 0x004eae38
AT_FUNC unsigned char IT_IsOpen(void)
{
    return gIT_Open;
}

#if TARGET_OS_MAC
#line 314
AT_FUNC int32_t IT_HandleMacEvent(EventRecord *event, short edit, short *cursor)
{
    static ULong gLastIdle = 0;
    int32_t err = 0;
    ITClick click = { 0 };
    ITInputEvent mouse;
    ITKeyEvent key;
    ITInputEvent state;
#if TARGET_API_MAC_CARBON
    Rect bounds;
#endif
    void *unread = 0; /* unused */
    WindowPtr window = 0;
    GrafPtr port;
    short part;
    WindowNode *view = 0;

    ASSERT(event != 0);


    ASSERT_STATE(gIT_Open);
#if TARGET_API_MAC_CARBON
    _IT_CheckForMissingWindows(0);
#endif
    if (gIT_Open) {
        switch (event->what) {
        case nullEvent:
            if (TickCount() - gLastIdle >= kIdleTicks) {
                gLastIdle = TickCount();
                SystemIdle();
            }
            break;
        case mouseDown:
            ShowCursor();
            switch (part = FindWindow(event->where, &window)) {
            case inMenuBar:
                if ((window = FrontWindow()) != 0 && (view = IT_WindowFindView(window)) != 0) {
#line 358
                    THROW_ERR(_IT_ViewHandleEdit(view, edit, &click));
                }
                break;
            case inContent:
                if ((view = IT_WindowFindView(window)) != 0) {
                    MacEventToMouseEvent(event, &mouse);


                    THROW_ERR(_IT_ViewHandleClick(view, &mouse, &click));
                }
                break;
            case inDrag:
                if ((view = IT_WindowFindView(window)) != 0 && view->titled) {
#if TARGET_API_MAC_CARBON
                    SLDisable();
                    DragWindow(window, event->where, 0);
                    SLEnable();
#else
                    DragWindow(window, event->where, &qd.screenBits.bounds);
#endif
                    click.followed = 1;
                }
                break;
            case inGrow:
                if ((view = IT_WindowFindView(window)) != 0)
                    SysBeep(kBeepTicks);
                break;
            case inGoAway:
                if ((view = IT_WindowFindView(window)) != 0) {
                    if (TrackGoAway(window, event->where))
                        IT_ViewDispose(view);
                    click.followed = 1;
                }
                break;
            case inZoomIn:
                if ((view = IT_WindowFindView(window)) != 0)
                    SysBeep(kBeepTicks);
                break;
            case inZoomOut:
                if ((view = IT_WindowFindView(window)) != 0)
                    SysBeep(kBeepTicks);
                break;
            }
            break;
        case keyDown:
        case autoKey:
            if ((window = FrontWindow()) != 0 && (view = IT_WindowFindView(window)) != 0) {
                if (event->what != autoKey && (event->modifiers & cmdKey) != 0) {



                    THROW_ERR(_IT_ViewHandleEdit(view, edit, &click));
                }
                if (!click.followed
                    && ((event->modifiers & cmdKey) == 0 || MenuKey(event->message & charCodeMask) == 0)) {
                    MacEventToKeyEvent(event, &key);
#line 416
                    THROW_ERR(_IT_ViewHandleKey(view, &key, &click));
                }
            }
            break;
        case updateEvt:
            if ((window = (WindowPtr)event->message) != 0 && (view = IT_WindowFindView(window)) != 0) {
                GetPort(&port);
                kSetWindowPort(window);
#if TARGET_API_MAC_CARBON
                GetWindowPortBounds(window, &bounds);
                InvalWindowRect(window, &bounds);
#else
                InvalRect(&window->portRect);
#endif
                BeginUpdate(window);
                err = _IT_ViewHandleDraw(view, 0, 0);
                EndUpdate(window);
                SetPort(port);
#line 437
                THROW_ERR(err);
                click.followed = 1;
            }
            break;
        case activateEvt:
            if ((window = (WindowPtr)event->message) != 0 && (view = IT_WindowFindView(window)) != 0) {
                GetPort(&port);
                kSetWindowPort(window);
                err = _IT_ViewHandleActivate(view, AsByte(event->modifiers & activeFlag));
                SetPort(port);
#line 453
                THROW_ERR(err);
                click.followed = 1;
            }
            break;
        case osEvt:
            if ((event->message & (suspendResumeMessage << 24)) != 0) {
                if ((window = FrontWindow()) != 0 && (view = IT_WindowFindView(window)) != 0) {
                    GetPort(&port);
                    kSetWindowPort(window);
                    err = _IT_ViewHandleActivate(view, AsByte(event->message & resumeFlag));
                    SetPort(port);
#line 471
                    THROW_ERR(err);
                    click.followed = 1;
                }
            }
            break;
        case kHighLevelEvent:
            AEProcessAppleEvent(event);
            err = 0;
            click.followed = 1;
            break;
        }
    }
    view = 0;
    if (cursor != 0 && FindWindow(event->where, &window) == inContent && window == FrontWindow()
        && (view = IT_WindowFindView(window)) != 0) {
        InputReadMouseState(0, &state);
#line 495
        THROW_ERR(_IT_ViewHandleCursor(view, &state, cursor));
    } else if (cursor != 0 && view == 0) {
        *cursor = 0;
    }
done:
    if (click.followed)
        event->what = nullEvent;
    return err;
}
#else
/* for a message loop, in front of TranslateMessage: Tab, Return and Escape while a field has the focus; true
   when the message is dealt with */
unsigned char IT_HandleWinMessage(MSG *msg)
{
    int32_t err = 0;
    ITClick click = { 0 };
    WindowNode *window = 0;
    HWND top = 0;
    HWND focus = 0;
    MSG copy;
    char name[256];
    ITKeyEvent key;

    ASSERT(msg != 0);
    for (top = msg->hwnd; top != 0 && GetParent(top) != 0; top = GetParent(top))
        ;
    if (top != 0)
        window = IT_WindowFindView(top);
    if (window != 0 && msg->message == WM_KEYDOWN) {
        switch (LOWORD(msg->wParam)) {
        case VK_TAB:
            focus = GetNextDlgTabItem(top, GetFocus(), GetKeyState(VK_SHIFT) < 0);
            if (focus != 0) {
                GetClassNameA(focus, name, sizeof(name) - 1);
                if (StringCompare(String2Upper(name), "EDIT") == 0)
                    SendMessageA(focus, EM_SETSEL, 0, GetWindowTextLengthA(focus));
                SetFocus(focus);
            }
            click.followed = 1;
            break;
        case VK_RETURN:
            focus = GetFocus();
            if (focus != 0) {
                GetClassNameA(focus, name, sizeof(name) - 1);
                if (StringCompare(String2Upper(name), "EDIT") != 0
                    || !(GetWindowLongA(focus, GWL_STYLE) & ES_MULTILINE)) {
                    copy = *msg;
                    msg = &copy;
                    msg->hwnd = top;
                    TranslateMessage(msg);
                    if (MacEventToKeyEvent(top, msg->message, msg->wParam, msg->lParam, &key))
                        THROW_ERR(_IT_ViewHandleKey(window, &key, &click));
                }
            }
            break;
        case VK_CANCEL:
        case VK_ESCAPE:
            focus = GetFocus();
            if (focus != 0) {
                copy = *msg;
                msg = &copy;
                msg->hwnd = top;
                TranslateMessage(msg);
                if (MacEventToKeyEvent(top, msg->message, msg->wParam, msg->lParam, &key))
                    THROW_ERR(_IT_ViewHandleKey(window, &key, &click));
            }
            break;
        }
    } else if (window != 0 && msg->message == WM_PAINT) {
        GetClassNameA(msg->hwnd, name, sizeof(name) - 1);
        if (StringCompare(name, "RichEdit20A") == 0)
            click.followed = 1;
    }
done:
    return click.followed;
}

/* for the window classes and the dialogs; true when the message was handled, *result a WM_CTLCOLOR message's
   brush */
// FUNCTION: EVNOVA 0x004eae3e
unsigned char IT_HandleWinEvent(HWND hwnd, HDC dc, UINT msg, WPARAM wParam,
                           int32_t lParam, int32_t *result)
{
    int32_t err = 0;
    ITClick click = { 0 };
    WindowNode *window = 0;
    void *unread = 0; /* unused */
    HDC paintDC = 0;
    HDC ownDC = 0;
    void *region = 0;
    PAINTSTRUCT ps;
    ITInputEvent event;
    ITKeyEvent key;

    ASSERT(result != 0);
    *result = 0;
    if (hwnd != 0) {
        window = IT_WindowFindView(hwnd);
        if (dc == 0) {
            THROW_IF_AS((dc = ownDC = GetDC(hwnd)) == 0, GetLastError(), kITErrUnexpected);
        }
    }
    if (window != 0) {
        switch (msg) {
        case WM_CREATE:
            break;
        case WM_ACTIVATE: {
            unsigned char hit;
            unsigned char minimized;
            unsigned short lo;

            lo = LOWORD(wParam);
            minimized = AsByte((wParam & 0xffff0000) != 0);
            hit = 0;
            _IT_ViewHandleActivate(window, lo == WA_ACTIVE || lo == WA_CLICKACTIVE);
            if (window->tracking != 0)
                _IT_ViewHandleTest(window, window->tracking, &hit);
            if (hit)
                _IT_ViewSetFocus(window, 0, window->tracking, 1);
            else
                _IT_ViewMoveFocus(window, 1, 0, 0, 0);
            window->tracking = 0;
            click.followed = 1;
            break;
        }
        case WM_SETFOCUS:
        case WM_KILLFOCUS:
            click.followed = 1;
            break;
        case WM_PAINT:
            if (window->titled)
                dc = paintDC = BeginPaint(hwnd, &ps);
            _IT_ViewHandleDraw(window, 0, 0);
            click.followed = 1;
            if (paintDC != 0) {
                EndPaint(hwnd, &ps);
                paintDC = 0;
            }
            break;
        case WM_ERASEBKGND: {
            RECT rc;
            unsigned char drawn;
            ULong color;
            HBRUSH brush;

            if (window->titled) {
                drawn = 0;
                if (window->image != 0)
                    region = DT_GetClipRegion(window->image);
                if (region != 0 && DT_IsRegionEmpty(region)) {
                    /* all of it is covered */
                } else if (window->backdrop != 0) {
                    DT_DrawImageTile(window->image, 0, 0, window->backdrop, 0, 0, 0);
                } else {
                    THROW_IF_AS(!GetClientRect(hwnd, &rc), GetLastError(), kITErrUnexpected);
                    color = DT_2SysColor(&window->back);
                    THROW_IF_AS((brush = CreateSolidBrush(color)) == 0, GetLastError(), kATErrNoMemory);
                    FillRect((HDC)wParam, &rc, brush);
                    DeleteObject(brush);
                }
                click.followed = 1;
            }
            break;
        }
        case WM_SETCURSOR: {
            ITInputEvent mouse;
            short cursor;

            if ((lParam & 0xffff) == HTCLIENT) {
                cursor = -1;
                InputReadMouseState(0, &mouse);
                THROW_ERR(_IT_ViewHandleCursor(window, &mouse, &cursor));
                if (cursor != -1) {
                    IT_SetCursor(cursor);
                    click.followed = 1;
                }
            }
            break;
        }
        case WM_GETMINMAXINFO: {
            MINMAXINFO *info;
            RECT rc;

            if (IsWindowVisible(hwnd)) {
                info = (MINMAXINFO *)lParam;
                GetWindowRect(hwnd, &rc);
                info->ptMaxSize.x = rc.right - rc.left;
                info->ptMaxSize.y = rc.bottom - rc.top;
                info->ptMaxPosition.x = rc.left;
                info->ptMaxPosition.y = rc.top;
                info->ptMinTrackSize.x = rc.right - rc.left;
                info->ptMinTrackSize.y = rc.bottom - rc.top;
                info->ptMaxTrackSize.x = rc.right - rc.left;
                info->ptMaxTrackSize.y = rc.bottom - rc.top;
                click.followed = 1;
            }
            break;
        }
        case WM_CTLCOLORDLG:
            click.followed = 1;
            THROW_IF_AS(SetTextColor((HDC)wParam, DT_2SysColor(&window->fore)) == CLR_INVALID,
                        GetLastError(),
                        kATErrNoMemory);
            THROW_IF_AS(SetBkColor((HDC)wParam, DT_2SysColor(&window->back)) == CLR_INVALID,
                        GetLastError(),
                        kATErrNoMemory);
            /* BUG: nobody deletes the brush */
            *result = (int32_t)CreateSolidBrush(DT_2SysColor(&window->back));
            break;
        case WM_CTLCOLORMSGBOX:
        case WM_CTLCOLOREDIT:
        case WM_CTLCOLORLISTBOX:
        case WM_CTLCOLORBTN:
        case WM_CTLCOLORSCROLLBAR:
            break;
        case WM_CTLCOLORSTATIC: {
            ITColor fore;
            ITColor back;
            ULong color;

            /* BUG: a misplaced parenthesis: color is the comparison's result (0), not the DC's colour */
            THROW_IF_AS((color = GetTextColor((HDC)wParam) == CLR_INVALID) != 0, GetLastError(),
                        kATErrNoMemory);
            CopySys2DT_Color(&fore, &color);
            THROW_IF_AS((color = GetBkColor((HDC)wParam) == CLR_INVALID) != 0, GetLastError(),
                        kATErrNoMemory);
            CopySys2DT_Color(&back, &color);
            THROW_ERR(_IT_ViewGetItemColor(window, (void *)lParam, &fore, &back, &click.followed));
            if (click.followed) {
                THROW_IF_AS(SetTextColor((HDC)wParam, DT_2SysColor(&fore)) == CLR_INVALID, GetLastError(),
                            kATErrNoMemory);
                THROW_IF_AS(SetBkColor((HDC)wParam, DT_2SysColor(&back)) == CLR_INVALID, GetLastError(),
                            kATErrNoMemory);
                *result = (int32_t)CreateSolidBrush(DT_2SysColor(&back)); /* BUG: nobody deletes the brush */
            }
            break;
        }
        case WM_KEYDOWN:
        case WM_KEYUP:
        case WM_CHAR:
        case WM_DEADCHAR:
        case WM_SYSKEYDOWN:
        case WM_SYSKEYUP:
        case WM_SYSCHAR:
        case WM_SYSDEADCHAR:
            if (MacEventToKeyEvent(hwnd, msg, wParam, lParam, &key))
                THROW_ERR(_IT_ViewHandleKey(window, &key, &click));
            break;
        case WM_MOUSEMOVE:
        case WM_LBUTTONDOWN:
        case WM_LBUTTONUP:
        case WM_LBUTTONDBLCLK:
        case WM_RBUTTONDOWN:
        case WM_RBUTTONUP:
        case WM_RBUTTONDBLCLK:
        case WM_MBUTTONDOWN:
        case WM_MBUTTONUP:
        case WM_MBUTTONDBLCLK:
            if (MacEventToMouseEvent(hwnd, msg, wParam, lParam, &event))
                THROW_ERR(_IT_ViewHandleClick(window, &event, &click));
            break;
        case WM_COMMAND: {
            ITKeyEvent noKey;

            switch (HIWORD(wParam)) {
            case BN_CLICKED:
            case CBN_SELCHANGE:
                THROW_IF(lParam == 0, kITErrUnexpected);
                THROW_ERR(_IT_ViewHandleHit(window, (void *)lParam, &click));
                break;
            case EN_SETFOCUS:
                THROW_IF(lParam == 0, kITErrUnexpected);
                window->tracking = 0;
                click.followed = 1;
                THROW_ERR(_IT_ViewSetFocus(window, 0, (void *)lParam, 0));
                break;
            case EN_KILLFOCUS:
                THROW_IF(lParam == 0, kITErrUnexpected);
                click.followed = 1;
                THROW_ERR(_IT_ViewSetFocus(window, 0, 0, 0));
                break;
            case EN_CHANGE:
                THROW_IF(lParam == 0, kITErrUnexpected);
                MemoryClear(&noKey, sizeof(noKey));
                THROW_ERR(_IT_ViewHandleKey(window, &noKey, &click));
                break;
            }
            break;
        }
        case WM_SYSCOMMAND:
            switch (wParam & 0xfff0) {
            case SC_CLOSE:
                while (window->parent != 0)
                    window = window->parent;
                IT_ViewDispose(window);
                break;
            }
            break;
        case WM_DESTROY:
        case WM_CLOSE:
            TRACE_IF(!window->closing, kATErrBadState);
            if (!window->closing) {
                while (window->parent != 0)
                    window = window->parent;
                IT_ViewDispose(window);
            }
            break;
        }
    }
done:
    if (paintDC != 0)
        EndPaint(hwnd, &ps);
    if (ownDC != 0)
        ReleaseDC(hwnd, ownDC);
    if (region != 0)
        DT_RegionDispose(region);
    return click.followed;
}

/* IDC_HAND is missing before Windows 98 */
static const unsigned char kHandAnd[128] = { /* 0x00577098 */
    0xff,0xff,0xff,0xff, 0xff,0xff,0xff,0xff, 0xff,0xff,0xff,0xff, 0xff,0xff,0xff,0xff,
    0xff,0xf3,0xff,0xff, 0xff,0xe1,0xff,0xff, 0xff,0xe1,0xff,0xff, 0xff,0xe1,0xff,0xff,
    0xff,0xe0,0x7f,0xff, 0xff,0xe0,0x4f,0xff, 0xff,0xe0,0x09,0xff, 0xff,0xe0,0x00,0xff,
    0xfe,0x20,0x00,0xff, 0xfe,0x00,0x00,0xff, 0xfe,0x00,0x00,0xff, 0xff,0x00,0x00,0xff,
    0xff,0x80,0x00,0xff, 0xff,0x80,0x01,0xff, 0xff,0xc0,0x01,0xff, 0xff,0xc0,0x03,0xff,
    0xff,0xe0,0x03,0xff, 0xff,0xe0,0x07,0xff, 0xff,0xf0,0x07,0xff, 0xff,0xf0,0x07,0xff,
    0xff,0xf0,0x07,0xff, 0xff,0xf0,0x07,0xff, 0xff,0xf0,0x07,0xff, 0xff,0xff,0xff,0xff,
    0xff,0xff,0xff,0xff, 0xff,0xff,0xff,0xff, 0xff,0xff,0xff,0xff, 0xff,0xff,0xff,0xff
};

static const unsigned char kHandXor[128] = { /* 0x00577118 */
    0x00,0x00,0x00,0x00, 0x00,0x00,0x00,0x00, 0x00,0x00,0x00,0x00, 0x00,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00, 0x00,0x0c,0x00,0x00, 0x00,0x0c,0x00,0x00, 0x00,0x0c,0x00,0x00,
    0x00,0x0c,0x00,0x00, 0x00,0x0d,0x80,0x00, 0x00,0x0d,0xb0,0x00, 0x00,0x0d,0xb6,0x00,
    0x00,0x0d,0xb6,0x00, 0x00,0xcf,0xf6,0x00, 0x00,0xef,0xfe,0x00, 0x00,0x6f,0xfe,0x00,
    0x00,0x3f,0xfe,0x00, 0x00,0x3f,0xfc,0x00, 0x00,0x1f,0xfc,0x00, 0x00,0x1f,0xf8,0x00,
    0x00,0x0f,0xf8,0x00, 0x00,0x0f,0xf0,0x00, 0x00,0x07,0xf0,0x00, 0x00,0x07,0xf0,0x00,
    0x00,0x00,0x00,0x00, 0x00,0x07,0xf0,0x00, 0x00,0x00,0x00,0x00, 0x00,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00, 0x00,0x00,0x00,0x00, 0x00,0x00,0x00,0x00, 0x00,0x00,0x00,0x00
};
#endif

// FUNCTION: EVNOVA 0x004eb5d4
#line 982
AT_FUNC int32_t IT_SetCursor(short cursorId)
{
#if TARGET_OS_MAC
    static Cursor gHandCursor = {
        { 0x0380, 0x04c0, 0x04c0, 0x04c0, 0x04c0, 0x04c0, 0x74f8, 0x9cae,
          0x4cab, 0x240b, 0x2403, 0x1003, 0x0803, 0x0806, 0x0406, 0x0406 },
        { 0x0380, 0x07c0, 0x07c0, 0x07c0, 0x07c0, 0x07c0, 0x77f8, 0xfffe,
          0x7fff, 0x3fff, 0x3fff, 0x1fff, 0x0fff, 0x0ffe, 0x07fe, 0x07fe },
        { 0, 7 }
    };
#endif
    int32_t err = 0;
#if TARGET_OS_MAC
    CursHandle cursor = 0;
#else
    ITPoint size = { 32, 32 };
    ITPoint hot = { 13, 5 };
    HCURSOR cursor = 0;
#endif

    if (cursorId != gIT_CursorID && cursorId != -1) {
#if TARGET_OS_MAC
        if (cursorId == 0) {
            InitCursor();
        } else if (cursorId == kCursorHand) {
            SetCursor(&gHandCursor);
            gIT_CursorID = cursorId;
        } else {
            THROW_IF_AS((cursor = GetCursor(cursorId)) == 0, ResError(), kATErrNotFound);

            THROW_ERR_AS(HandToHand((Handle *)&cursor), kATErrUnexpected);
            HLockHi((Handle)cursor);
            SetCursor(*cursor);
            gIT_CursorID = cursorId;
        }
        if (gIT_Cursor != 0)
            DisposeHandle(gIT_Cursor);
        gIT_CursorID = cursorId;
        gIT_Cursor = (Handle)cursor;
        cursor = 0;
#else
        if (cursorId == 0)
            cursorId = IDC_ARROW;
        cursor = LoadCursorA(cursorId >= IDC_ARROW ? 0 : GetModuleHandleA(0),
                             MAKEINTRESOURCEA(cursorId));
        if (cursor == 0 && cursorId == IDC_HAND) {
            if (gIT_HandCursor == 0) {
                THROW_IF_AS((gIT_HandCursor = CreateCursor(GetModuleHandleA(0), hot.h, hot.v, size.h, size.v,
                                                           kHandAnd, kHandXor)) == 0,
                            GetLastError(), kATErrNoMemory);
            }
            cursor = gIT_HandCursor;
        }
        THROW_IF_AS(cursor == 0, GetLastError(), kATErrNotFound);
        gIT_CursorID = cursorId;
        SetCursor(cursor);
#endif
    }
done:
    return err;
}

// FUNCTION: EVNOVA 0x004eb6ca
#line 1120
AT_FUNC int32_t IT_OpenBrowser(const char *url)
{
    int32_t err = 0;
#if TARGET_API_MAC_CARBON && NOVA_VER > 10006
    CFStringRef string = 0;
    CFURLRef location = 0;
    int32_t (*open)(CFURLRef url, void *out);
#endif
#if TARGET_OS_MAC
    int32_t selStart = 0;
    int32_t selEnd = 0;
    ICInstance ic = 0;
    ProcessSerialNumber psn = { 0, kCurrentProcess };
    void **h = 0;
    ProcessInfoRec info;
    FSSpec spec;
    Str255 name;
#else
    ULong result = 0;
    void **h = 0;
#endif

    ASSERT(url != 0 && *url != 0);


    ASSERT_STATE(gIT_Open);
#if TARGET_API_MAC_CARBON
    _IT_CheckForMissingWindows(0);
#endif
#line 1152
    THROW_IF((h = IndirectInitialize(url, StringGetLength(url))) == 0, kATErrNoMemory);
#if NOVA_VER <= 10008
#line 1153
    THROW_ERR(PT_ParseEncode(h, 1, 1));
#else
    THROW_ERR(PT_ParseEncode(h, 0, 1, 1, 0));
#endif
#line 1154
    THROW_ERR(IndirectAppendData(h, "", 1));
    IndirectSetLock(h, 1); /* BUG: h is never released */
    url = *h;
    IT_SetCursor(kWaitCursor);
#if TARGET_OS_MAC
#if TARGET_API_MAC_CARBON && NOVA_VER > 10006
    if (SystemMacOSXOrLater()
        && (open = _MacOSLoadMachOSymbol(CFSTR("CoreServices.framework"), CFSTR("LSOpenCFURLRef"))) != 0) {
        THROW_IF((string = CFStringCreateWithCString(0, url, kCFStringEncodingASCII)) == 0, kATErrNoMemory);
        THROW_IF((location = CFURLCreateWithString(0, string, 0)) == 0, kATErrNoMemory);
        THROW_ERR_AS(open(location, 0), kITErrOpenURL);
        goto done;
    }
#endif
#line 1166
    THROW_IF_TEXT(!gIT_InternetConfig, 0, "Internet Config is not available");
    info.processInfoLength = sizeof(info);
    info.processAppSpec = &spec;
    info.processName = name;
    if (GetProcessInformation(&psn, &info) != 0)
        info.processSignature = '????';
#line 1175
    THROW_ERR_AS(ICStart(&ic, info.processSignature), kITErrOpenURL);
#if !TARGET_API_MAC_CARBON
    THROW_ERR_AS(ICFindConfigFile(ic, 0, 0), kITErrOpenURL);
#endif
#line 1181
    THROW_ERR_AS(ICLaunchURL(ic, 0, url, StringGetLength(url), &selStart, &selEnd), kITErrOpenURL);
#else
    result = (ULong)ShellExecuteA(_PlatformGetWindow(), "open", url, 0, 0, SW_SHOWNORMAL);
    TRACE_IF_TEXT(result <= kShellOk, result, 0);
#endif
done:
#if TARGET_OS_MAC
#if TARGET_API_MAC_CARBON && NOVA_VER > 10006
    if (location != 0)
        CFRelease(location);
    if (string != 0)
        CFRelease(string);
#endif
    if (ic != 0)
        ICStop(ic);
    if (err != 0)
        SysBeep(kBeepTicks);
    InitCursor();
#else
    if (err != 0)
        MessageBeep(0);
#endif
    return err;
}

#ifdef IT_UNICODE
extern const CFStringRef kCFPreferencesCurrentApplication;

int32_t IT_GetPreferredLanguage(char *languages)
{
    int32_t err = 0;
    CFArrayRef list;
    CFIndex i;
    CFIndex count;
    CFStringRef language;
    char name[256];
    char *region;

    languages[0] = 0;
    THROW_IF((list = CFPreferencesCopyAppValue(CFSTR("AppleLanguages"), kCFPreferencesCurrentApplication)) == 0, kITErrUnexpected);
    count = CFArrayGetCount(list);
    if ((uint32_t)count > kMaxLanguages)
        count = kMaxLanguages;
    for (i = 0; i < (uint32_t)count; i++) {
        language = CFArrayGetValueAtIndex(list, i);
        if (language != 0) {
            THROW_IF(!CFStringGetCString(language, name, sizeof(name), kCFStringEncodingASCII), kITErrUnexpected);
            region = StringFindDelimiter(name, "_");
            if (region != 0)
                *region = 0;
            if (StringGetLength(languages)
                + StringGetLength(",") + StringGetLength(name)
                >= sizeof(name)) /* languages is as long as name */
                goto done;
            if (languages[0] != 0)
                StringAppendSafe(languages, ",", sizeof(name));
            StringAppendSafe(languages, name, sizeof(name));
        }
    }
done:
    if (list != 0)
        CFRelease(list);
    return err;
}
#endif
