// COMPILE: -opt level=2,intrinsics,space -enum min -align 8 -Cpp_exceptions off
// COMPILER: mwccsym2 2.4.7 build 335 + MSL 2001
// COMPILE-WHY: AmbrosiaTools' line
/* modifier keys, mouse buttons, mouse and key events */

#include "burgertypes.h"
#include "burger.h"
#include "ambrosia.h"
#include "burgerplat.h"
#if TARGET_OS_MAC
#include <LowMem.h>
#include "../mac/at/atplatmac.h"
#else
#include "win32.h"
#endif

#if TARGET_OS_MAC
#define kModOption          0x00000008

#define kKeyMapAddr         0x0174   /* low memory's KeyMap */
#if !TARGET_CPU_68K
/* a call to InterfaceLib there; CarbonLib lacks it */
#define LMGetMouseButtonState() (*(UInt8 *)0x0172)
#define LMGetMouseLocation()    (*(Point *)0x0830)
#endif
#if TARGET_API_MAC_CARBON
#define LMGetEventQueue()       ((QHdrPtr)0x014a)
#endif
#else
#define kModDoubleClick     0x40000000
/* BUG: a scan code bit; the extended key's is 0x01000000, so keypad Enter is never told from Return */
#define kKeyExtended        0x00010000
#define kKeyRepeat          0x40000000
#define kAllWindows         ((DTSysWindow)-1)
#endif

unsigned char gInputTool_Open = 0;                       /* 0x00870e06 */
void *gIT_EventProc = 0;                                 /* 0x008706ec unused */

#if TARGET_OS_MAC
/* the Mac's virtual key code to the tool's: the numbers are below, for Windows; 0 is no key */
unsigned char gIT_SysKey2VirtKey[256] = {
    0x0b, 0x0c, 0x0d, 0x0e, 0x10, 0x0f, 0x14, 0x15, 0x16, 0x17, 0x00, 0x18, 0x01, 0x02, 0x03, 0x04,
    0x06, 0x05, 0x21, 0x22, 0x23, 0x24, 0x26, 0x25, 0x42, 0x29, 0x27, 0x41, 0x28, 0x20, 0x44, 0x09,
    0x07, 0x43, 0x08, 0x0a, 0x91, 0x13, 0x11, 0x47, 0x12, 0x46, 0x45, 0x48, 0x4a, 0x19, 0x1a, 0x49,
    0x92, 0x90, 0x40, 0x93, 0x00, 0xa0, 0x00, 0x84, 0x81, 0x80, 0x83, 0x82, 0x8a, 0x8b, 0x8a, 0x00,
    0x00, 0x55, 0x00, 0x52, 0x00, 0x54, 0x00, 0x94, 0x00, 0x00, 0x00, 0x51, 0x95, 0x00, 0x53, 0x00,
    0x00, 0x50, 0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x00, 0x38, 0x39, 0x00, 0x00, 0x00,
    0xa5, 0xa6, 0xa7, 0xa3, 0xa8, 0xa9, 0x00, 0xab, 0x00, 0xad, 0x00, 0xae, 0x00, 0xaa, 0x00, 0xac,
    0x00, 0xaf, 0x96, 0x98, 0x9a, 0x97, 0xa4, 0x99, 0xa2, 0x9b, 0xa1, 0x9c, 0x9e, 0x9d, 0x9f, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};
#else
/* a virtual key to the tool's key code: 0x80 caps lock, 0x81 to 0x84 shift, control, alt, command,
   0x90 space, 0x93 backspace, 0x94 clear, 0x96 to 0x9f insert to up arrow, 0xa1 F1 and on, 0xc0 no key */
unsigned char gIT_SysKey2VirtKey[256] = {
    0x00, 0xff, 0xfe, 0xc0, 0xfd, 0xc0, 0xc0, 0x00, 0x93, 0x92, 0x00, 0x00, 0x94, 0x91, 0x00, 0x00,
    0x81, 0x82, 0x83, 0xc0, 0x80, 0xc0, 0x00, 0xc0, 0xc0, 0xc0, 0x00, 0xa0, 0xc0, 0xc0, 0xc0, 0xc0,
    0x90, 0x9a, 0x9b, 0x99, 0x98, 0x9c, 0x9f, 0x9e, 0x9d, 0xc0, 0xc0, 0xc0, 0xc0, 0x96, 0x97, 0xc0,
    0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x0b, 0x18, 0x16, 0x0d, 0x03, 0x0e, 0x0f, 0x10, 0x08, 0x11, 0x12, 0x13, 0x1a, 0x19, 0x09,
    0x0a, 0x01, 0x04, 0x0c, 0x05, 0x07, 0x17, 0x02, 0x15, 0x06, 0x14, 0x84, 0x8c, 0xc0, 0x00, 0xc0,
    0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x52, 0x54, 0x50, 0x53, 0x55, 0x51,
    0xa1, 0xa2, 0xa3, 0xa4, 0xa5, 0xa6, 0xa7, 0xa8, 0xa9, 0xaa, 0xab, 0xac, 0xad, 0xae, 0xaf, 0xb0,
    0xb1, 0xb2, 0xb3, 0xb4, 0xb5, 0xb6, 0xb7, 0xb8, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x88, 0xc0, 0xc0, 0xc0, 0xc0, 0xc0, 0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x81, 0x89, 0x82, 0x8a, 0x83, 0x8b, 0xc0, 0xc0, 0xc0, 0xc0, 0xc0, 0xc0, 0xc0, 0xc0, 0xc0, 0xc0,
    0xc0, 0xc0, 0xc0, 0xc0, 0xc0, 0xc0, 0xc0, 0xc0, 0x00, 0x00, 0x46, 0x42, 0x48, 0x41, 0x49, 0x4a,
    0x40, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x43, 0x45, 0x44, 0x47, 0xc0,
    0x00, 0xc0, 0xc0, 0xc0, 0xc0, 0xc0, 0xc0, 0xc0, 0x00, 0xc0, 0xc0, 0xc0, 0xc0, 0xc0, 0xc0, 0xc0,
    0xc0, 0xc0, 0xc0, 0xc0, 0xc0, 0xc0, 0xc0, 0xc0, 0x00, 0xc0, 0xc0, 0xc0, 0xc0, 0xc0, 0xc0, 0x94
};

/* and back, for KeyToAscii */
unsigned char gIT_VirtKey2SysKey[256] = {
    0x00, 0x71, 0x77, 0x65, 0x72, 0x74, 0x79, 0x75, 0x69, 0x6f, 0x70, 0x61, 0x73, 0x64, 0x66, 0x67,
    0x68, 0x6a, 0x6b, 0x6c, 0x7a, 0x78, 0x63, 0x76, 0x62, 0x6e, 0x6d, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x60, 0x61, 0x62, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0xc0, 0xbd, 0xbb, 0xdb, 0xdd, 0xdc, 0xba, 0xde, 0xbc, 0xbe, 0xbf, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x6c, 0x6f, 0x6a, 0x6d, 0x6b, 0x6e, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x14, 0xa0, 0xa2, 0xa4, 0x5b, 0x00, 0x00, 0x00, 0x90, 0xa1, 0xa3, 0xa5, 0x5c, 0x00, 0x00, 0x00,
    0x20, 0x0d, 0x09, 0x08, 0xfe, 0x0d, 0x2d, 0x2e, 0x24, 0x23, 0x21, 0x22, 0x25, 0x28, 0x27, 0x26,
    0x1b, 0x70, 0x71, 0x72, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7a, 0x7b, 0x7c, 0x7d, 0x7e,
    0x7f, 0x80, 0x81, 0x82, 0x83, 0x84, 0x85, 0x86, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x04, 0x02, 0x01
};
#endif

void InputTool_Idle(void);
void InputTool_Close(void);

int32_t InputTool_Open(void *proc)
{
    int32_t err;

    err = 0;
    ASSERT_STATE(!gInputTool_Open);
    THROW_ERR(PlatformOpen());
    SystemSetIdleProc(InputTool_Idle);
    SystemSetQuitProc(InputTool_Close);
    gIT_EventProc = proc;
    gInputTool_Open = 1;
done:
    if (err != 0)
        InputTool_Close();
    return err;
}

void InputTool_Idle(void)
{
}

void InputTool_Close(void)
{
    gIT_EventProc = 0;
    gInputTool_Open = 0;
}

#if !TARGET_OS_MAC
/* a button-up message waiting for the window, or for a child of a top-level one, means the button is up */
// FUNCTION: EVNOVA 0x00524337
BOOL __stdcall IT_ButtonsUpEnumProc(HWND hwnd, LPARAM lParam)
{
    ULong *flags;
    MSG msg;

    flags = (ULong *)lParam;
    if (PeekMessageA(&msg, hwnd, WM_LBUTTONUP, WM_LBUTTONUP, PM_NOREMOVE) != 0
        || PeekMessageA(&msg, hwnd, WM_RBUTTONUP, WM_RBUTTONUP, PM_NOREMOVE) != 0
        || PeekMessageA(&msg, hwnd, WM_MBUTTONUP, WM_MBUTTONUP, PM_NOREMOVE) != 0)
        *flags &= ~kModStillDown;
    if (GetParent(hwnd) == 0)
        EnumChildWindows(hwnd, IT_ButtonsUpEnumProc, lParam);
    return (*flags & kModStillDown) != 0 ? true : false;
}
#endif

/* Windows: a button-up message queued for `hwnd' (kAllWindows: for any window) counts as the button up */
// FUNCTION: EVNOVA 0x005243d4
static ULong _InputReadModifiers(DTSysWindow hwnd)
{
    ULong modifiers;
#if TARGET_OS_MAC
    const char *map;
#if TARGET_API_MAC_CARBON
    KeyMap keys;
#endif
#else
    int32_t lParam;
#endif

    modifiers = 0;
#if TARGET_OS_MAC
    SLDisable();
    map = 0;
#if TARGET_API_MAC_CARBON
    if (gMacOSXOrLater) {
        GetKeys(keys);
        map = (const char *)keys;
    } else
#endif
    map = (const char *)kKeyMapAddr;
    if ((map[6] >> 7) & 1)
        modifiers |= kModAlt;
    if ((map[7] >> 2) & 1)
        modifiers |= kModOption;
    if ((map[7] >> 3) & 1)
        modifiers |= kModControl;
    if (map[7] & 1)
        modifiers |= kModShift;
    if ((map[7] >> 1) & 1)
        modifiers |= kModCapsLock;
#if TARGET_API_MAC_CARBON
    if (gMacOSXOrLater) {
        if (Button())
            modifiers |= kModLeftButton;
        if (StillDown())
            modifiers |= kModStillDown;
    } else
#endif
    if ((LMGetMouseButtonState() ^ 0x80) != 0) {
        const QHdr *queue;
        const EvQEl *el;

        queue = LMGetEventQueue();
        modifiers |= kModLeftButton;
        modifiers |= kModStillDown;
        el = (const EvQEl *)queue->qHead;
        while (el != 0) {
            if (el->evtQWhat == mouseUp) {
                modifiers &= ~kModStillDown;
                break;
            }
            el = el == (const EvQEl *)queue->qTail ? 0 : (const EvQEl *)el->qLink;
        }
    }
    modifiers |= kModMouse;
    SLEnable();
#else
    if (GetAsyncKeyState(VK_LWIN) < 0 || GetAsyncKeyState(VK_RWIN) < 0)
        modifiers |= kModWindows;
    if (GetAsyncKeyState(VK_MENU) < 0)
        modifiers |= kModAlt;
    if (GetAsyncKeyState(VK_CONTROL) < 0)
        modifiers |= kModControl;
    if (GetAsyncKeyState(VK_SHIFT) < 0)
        modifiers |= kModShift;
    if (GetAsyncKeyState(VK_CAPITAL) < 0)
        modifiers |= kModCapsLock;
    if (GetAsyncKeyState(VK_NUMLOCK) < 0)
        modifiers |= kModNumLock;
    if (GetAsyncKeyState(VK_SCROLL) < 0)
        modifiers |= kModScrollLock;
    /* BUG: a yes/no answer is never negative, so swapped mouse buttons go unnoticed here */
    if (GetSystemMetrics(SM_SWAPBUTTON) < 0)
        modifiers |= kModSwapped;
    if (GetAsyncKeyState(VK_LBUTTON) < 0)
        modifiers |= kModLeftButton;
    if (GetAsyncKeyState(VK_RBUTTON) < 0)
        modifiers |= kModRightButton;
    if (GetAsyncKeyState(VK_MBUTTON) < 0)
        modifiers |= kModMiddleButton;
    if (GetSystemMetrics(SM_MOUSEPRESENT) != 0)
        modifiers |= kModMouse;
    if ((modifiers & kModButtons) != 0) {
        lParam = (int32_t)&modifiers;
        modifiers |= kModStillDown;
        if (hwnd == kAllWindows)
            EnumWindows(IT_ButtonsUpEnumProc, lParam);
        else if (hwnd != 0)
            IT_ButtonsUpEnumProc(hwnd, lParam);
    }
#endif
    return modifiers;
}

/* answers whether a button is down */
// FUNCTION: EVNOVA 0x0052451e
#line 594
AT_FUNC unsigned char InputReadMouseState(void *hwnd, ITInputEvent *event)
{
    int32_t err;
#if TARGET_OS_MAC
    WindowPtr window;
    GrafPtr old;
    Point pt;
#else
    HWND window;
    HWND child;
    POINT pt;
#endif

    err = 0;
    ASSERT(event != 0);



    ASSERT_STATE(gPlatformOpen);
    MemoryClear(event, sizeof(ITInputEvent));
#if TARGET_OS_MAC
    SLDisable();
#if TARGET_API_MAC_CARBON
    if (gMacOSXOrLater) {
        GetMouse(&pt);
        LocalToGlobal(&pt);
    } else
#endif
    pt = LMGetMouseLocation();
    SLEnable();
#else
    GetCursorPos(&pt);
#endif
    event->screen = event->where = Sys2DT_Point(&pt);
#if TARGET_OS_MAC
#if NOVA_VER <= 10003
    if (FindWindow(pt, &window) == inContent) {
#else
    if ((window = hwnd) != 0 || FindWindow(pt, &window) == inContent) {
#endif
        GetPort(&old);
        kSetWindowPort(window);
        GlobalToLocal(&pt);
        event->where = Sys2DT_Point(&pt);
        SetPort(old);
    }
#else
    window = WindowFromPoint(pt);
    if (window != 0) {
        ScreenToClient(window, &pt);
        child = ChildWindowFromPointEx(window, pt, CWP_SKIPINVISIBLE | CWP_SKIPTRANSPARENT);
        if (child != 0 && child == hwnd) {
            ClientToScreen(window, &pt);
            window = child;
            ScreenToClient(child, &pt);
        }
        event->where = Sys2DT_Point(&pt);
    }
#endif
    event->hwnd = window;
    event->modifiers = _InputReadModifiers(hwnd);
    return AsByte(event->modifiers & kModButtons);
}

/* `names' holds 256 offsets, one a key, and the texts behind them */
char *KeyGetName(unsigned char key, char *name, void **names)
{
    ULong size;
    ULong offset;
    ULong length;
    int32_t err;

    err = 0;
    ASSERT(key != 0);
    ASSERT(name != 0);
    ASSERT(names != 0);
    ASSERT_STATE(gPlatformOpen);
    StringCopy(name, "<Unknown>");
    size = IndirectGetSize(names);
    THROW_IF(size < 256 * sizeof(ULong), kATErrBadState);
    if ((offset = ((ULong *)*names)[key]) != 0) {
        THROW_IF(size <= offset, kATErrBadState);
        length = MIN(255, size - offset);
        for (name[length] = 0; length-- != 0; name[length] = ((char *)*names)[offset + length])
            ;
    }
done:
    return name;
}

#if TARGET_OS_MAC
#line 841
AT_FUNC unsigned char MacEventToMouseEvent(const EventRecord *mac, ITInputEvent *event)
{
    int32_t err;
    unsigned char handled;
    WindowPtr window;
    GrafPtr old;
    Point pt;

    err = 0;
    handled = 0;
    ASSERT(mac != 0);
    ASSERT(event != 0);



    ASSERT_STATE(gPlatformOpen);
    MemoryClear(event, sizeof(ITInputEvent));
    if (mac->what == mouseDown) {
        pt = mac->where;
        event->screen = event->where = Sys2DT_Point(&pt);
        if (FindWindow(pt, &window) == inContent) {
            GetPort(&old);
            kSetWindowPort(window);
            GlobalToLocal(&pt);
            event->where = Sys2DT_Point(&pt);
            SetPort(old);
        }
        event->modifiers |= kModLeftButton;
        handled = 1;
    }
    if ((mac->modifiers & alphaLock) != 0)
        event->modifiers |= kModCapsLock;
    if ((mac->modifiers & shiftKey) != 0)
        event->modifiers |= kModShift;
    if ((mac->modifiers & controlKey) != 0)
        event->modifiers |= kModControl;
    if ((mac->modifiers & optionKey) != 0)
        event->modifiers |= kModOption;
    if ((mac->modifiers & cmdKey) != 0)
        event->modifiers |= kModAlt;
    return handled;
}

#line 908
AT_FUNC unsigned char MacEventToKeyEvent(const EventRecord *mac, ITKeyEvent *key)
{
    int32_t err;
    unsigned char handled;

    err = 0;
    handled = 0;
    ASSERT(mac != 0);
    ASSERT(key != 0);



    ASSERT_STATE(gPlatformOpen);
    MemoryClear(key, sizeof(ITKeyEvent));
    if (mac->what == keyDown || mac->what == autoKey) {
        key->ch = mac->message & charCodeMask;
        key->vk = (mac->message & keyCodeMask) >> 8;
        key->key = gIT_SysKey2VirtKey[key->vk];
        key->code = key->ch;
        if (mac->what == autoKey)
            key->modifiers |= kModRepeat;
        handled = 1;
    }
    if ((mac->modifiers & alphaLock) != 0)
        key->modifiers |= kModCapsLock;
    if ((mac->modifiers & shiftKey) != 0)
        key->modifiers |= kModShift;
    if ((mac->modifiers & controlKey) != 0)
        key->modifiers |= kModControl;
    if ((mac->modifiers & optionKey) != 0)
        key->modifiers |= kModOption;
    if ((mac->modifiers & cmdKey) != 0)
        key->modifiers |= kModAlt;
    if ((mac->modifiers & btnState) != 0)
        key->modifiers |= kModLeftButton;
    return handled;
}
#else
// FUNCTION: EVNOVA 0x005245e7
AT_FUNC unsigned char MacEventToMouseEvent(HWND hwnd, UINT msg, WPARAM unused, LPARAM lParam,
                                   ITInputEvent *event)
{
    int32_t err;
    unsigned char handled;
    POINT pt;

    err = 0;
    handled = 0;
    ASSERT(hwnd != 0);
    ASSERT(event != 0);
    ASSERT_STATE(gPlatformOpen);
    MemoryClear(event, sizeof(ITInputEvent));
    switch (msg) {
    case WM_LBUTTONDOWN:
    case WM_RBUTTONDOWN:
    case WM_MBUTTONDOWN:
        handled = 1;
        break;
    case WM_LBUTTONDBLCLK:
    case WM_RBUTTONDBLCLK:
    case WM_MBUTTONDBLCLK:
        event->modifiers |= kModDoubleClick;
        handled = 1;
        break;
    case WM_MOUSEMOVE:
    case WM_LBUTTONUP:
    case WM_RBUTTONUP:
    case WM_MBUTTONUP:
        break;
    }
    event->hwnd = hwnd;
    event->where.v = HIWORD(lParam);
    pt.y = event->where.v;
    event->where.h = LOWORD(lParam);
    pt.x = event->where.h;
    ClientToScreen(hwnd, &pt);
    event->screen.v = pt.y;
    event->screen.h = pt.x;
    /* BUG: reads the buttons, Shift and Ctrl out of the mouse position (lParam), not wParam */
    if (lParam & MK_LBUTTON)
        event->modifiers |= kModLeftButton;
    if (lParam & MK_RBUTTON)
        event->modifiers |= kModRightButton;
    if (lParam & MK_MBUTTON)
        event->modifiers |= kModMiddleButton;
    if (lParam & MK_SHIFT)
        event->modifiers |= kModShift;
    if (lParam & MK_CONTROL)
        event->modifiers |= kModControl;
    if (GetKeyState(VK_MENU) < 0)
        event->modifiers |= kModAlt;
    if (KEY_TOGGLED(VK_CAPITAL))
        event->modifiers |= kModCapsLock;
    if (KEY_TOGGLED(VK_NUMLOCK))
        event->modifiers |= kModNumLock;
    if (KEY_TOGGLED(VK_SCROLL))
        event->modifiers |= kModScrollLock;
    if (GetSystemMetrics(SM_SWAPBUTTON) != 0)
        event->modifiers |= kModSwapped;
    return handled;
}

/* answers whether a character came; its WM_CHAR stays in the queue */
// FUNCTION: EVNOVA 0x00524721
AT_FUNC unsigned char MacEventToKeyEvent(HWND hwnd, UINT msg, WPARAM vk, ULong lParam,
                                   ITKeyEvent *key)
{
    unsigned char handled;
    MSG chr;
    int32_t err;

    err = 0;
    handled = 0;
    ASSERT(key != 0);
    ASSERT_STATE(gPlatformOpen);
    MemoryClear(key, sizeof(ITKeyEvent));
    if (GetKeyState(VK_LBUTTON) < 0)
        key->modifiers |= kModLeftButton;
    if (GetKeyState(VK_RBUTTON) < 0)
        key->modifiers |= kModRightButton;
    if (GetKeyState(VK_MBUTTON) < 0)
        key->modifiers |= kModMiddleButton;
    if (GetKeyState(VK_SHIFT) < 0)
        key->modifiers |= kModShift;
    if (GetKeyState(VK_CONTROL) < 0)
        key->modifiers |= kModControl;
    if (GetKeyState(VK_MENU) < 0)
        key->modifiers |= kModAlt;
    if (KEY_TOGGLED(VK_CAPITAL))
        key->modifiers |= kModCapsLock;
    if (KEY_TOGGLED(VK_NUMLOCK))
        key->modifiers |= kModNumLock;
    if (KEY_TOGGLED(VK_SCROLL))
        key->modifiers |= kModScrollLock;
    if (GetSystemMetrics(SM_SWAPBUTTON) != 0)
        key->modifiers |= kModSwapped;
    switch (msg) {
    case WM_KEYDOWN:
        handled = PeekMessageA(&chr, hwnd, WM_CHAR, WM_CHAR, PM_NOYIELD);
        break;
    case WM_KEYUP:
    case WM_CHAR:
    case WM_DEADCHAR:
    case WM_SYSKEYDOWN:
    case WM_SYSKEYUP:
    case WM_SYSCHAR:
    case WM_SYSDEADCHAR:
        break;
    }
    if (handled) {
        key->ch = LOBYTE(LOWORD(chr.wParam));
        key->vk = vk;
        if (vk == VK_RETURN && (lParam & kKeyExtended) != 0)
            key->key = kKeyEnter;
        else
            key->key = gIT_SysKey2VirtKey[key->vk];
        key->code = LOWORD(chr.wParam);
        if (lParam & kKeyRepeat)
            key->modifiers |= kModRepeat;
    }
    return handled;
}
#endif
