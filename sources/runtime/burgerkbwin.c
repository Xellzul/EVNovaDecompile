// COMPILE: -opt level=4,intrinsics,noieeefp -inline auto -align 4 -Cpp_exceptions off -proc pentium4 -lang c++ -bool off -str pool
// COMPILE-WHY: BurgerLib's line
/* BurgerLib InKeyboardWin95: the key queue and the window's message pump */

#include "burgertypes.h"
#include "burger.h"
#include "macport.h"
#include "win32.h"

#ifdef __cplusplus
extern "C" {
#endif

static ULong RWMMouseWheel;                      /* 0x008658a0 */
static int32_t BurgerKeyStart;                   /* 0x008658a4 */
static int32_t BurgerKeyEnd;                     /* 0x008658a8 */
static Word32 BurgerKeyBuffer[128];              /* 0x008658ac */
Word (*KeyboardGetchCallBack)(Word key);         /* 0x0087070c */
Word Win95NoProcess;                             /* 0x00870de0 */
static Word Recurse;                             /* 0x00865aac */
Word32 Win95MouseButton;                         /* 0x008701a0 */
int32_t Win95MouseWheel;                         /* 0x008700a8 */
int32_t Win95LastMouseX;                         /* 0x008700b0 */
int32_t Win95LastMouseY;                         /* 0x008700b4 */
int32_t Win95MouseXDelta;                        /* 0x00870190 */
int32_t Win95MouseYDelta;                        /* 0x00870180 */

/* Windows scan code (bit 7 = extended) to BurgerLib scan code. */
NOVA_STATIC Word8 NormalScan[256] = {                        /* 0x00576b50 */
    0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f,
    0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1a, 0x1b, 0x1c, 0x1d, 0x1e, 0x1f,
    0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2a, 0x2b, 0x2c, 0x2d, 0x2e, 0x2f,
    0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3a, 0x3b, 0x3c, 0x3d, 0x3e, 0x3f,
    0x40, 0x41, 0x42, 0x43, 0x44, 0x6e, 0x46, 0x47, 0x48, 0x49, 0x4a, 0x4b, 0x4c, 0x4d, 0x4e, 0x4f,
    0x50, 0x51, 0x52, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5a, 0x5b, 0x5c, 0x5d, 0x5e, 0x5f,
    0x60, 0x61, 0x62, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6a, 0x6b, 0x6c, 0x6d, 0x6e, 0x6f,
    0x70, 0x71, 0x72, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7a, 0x7b, 0x7c, 0x7d, 0x7e, 0x7f,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x6a, 0x6b, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x6c, 0x00, 0x00, 0x6f, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x45, 0x00, 0x60, 0x61, 0x62, 0x00, 0x63, 0x00, 0x64, 0x00, 0x65,
    0x66, 0x67, 0x68, 0x69, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x71, 0x70, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

#define kKeyQueueMask    0x7f
#define kKeyRelease      0x8000                  /* the queue entry is a key-up */
#define kKeyAsciiMask    0xff
#define kScanMask        0x7f
#define kScanExtended    0x80
#define kLParamExtended  0x1000000

#define kLeftButton    1
#define kRightButton   2
#define kMiddleButton  4

/* a full queue drops the key */
static void BurgerPostKey(Word32 key)
{
    int32_t end;
    int32_t next;

    if (key != 0) {
        end = BurgerKeyEnd;
        BurgerKeyBuffer[end] = key;
        next = (end + 1) & kKeyQueueMask;
        if (next != BurgerKeyStart)
            BurgerKeyEnd = next;
    }
}

/* the Windows scan code, bit 7 set for an extended key */
static Word ScanOf(const MSG *msg)
{
    Word32 lParam;
    Word scan;

    lParam = msg->lParam;
    scan = (lParam >> 16) & kScanMask;
    if (lParam & kLParamExtended)
        scan |= kScanExtended;
    return scan;
}

/* keys that post a code of their own: the scan code, then the character */
static inline Word32 SpecialKey(Word32 code, const MSG *msg)
{
    switch (code) {
    case VK_HOME: return (SC_HOME << 8) + ASCII_HOME;
    case VK_UP: return (SC_UPARROW << 8) + ASCII_UPARROW;
    case VK_PRIOR: return (SC_PAGEUP << 8) + ASCII_PAGEUP;
    case VK_LEFT: return (SC_LEFTARROW << 8) + ASCII_LEFTARROW;
    case VK_RIGHT: return (SC_RIGHTARROW << 8) + ASCII_RIGHTARROW;
    case VK_END: return (SC_END << 8) + ASCII_END;
    case VK_DOWN: return (SC_DOWNARROW << 8) + ASCII_DOWNARROW;
    case VK_NEXT: return (SC_PAGEDOWN << 8) + ASCII_PAGEDOWN;
    case VK_INSERT: return (SC_INSERT << 8) + ASCII_INSERT;
    case VK_DELETE: return (SC_DELETE << 8) + ASCII_DELETE;
    case VK_PAUSE: return (SC_PAUSE << 8) + ASCII_PAUSE;
    case VK_F1: return (SC_F1 << 8) + ASCII_F1;
    case VK_F2: return (SC_F2 << 8) + ASCII_F2;
    case VK_F3: return (SC_F3 << 8) + ASCII_F3;
    case VK_F4: return (SC_F4 << 8) + ASCII_F4;
    case VK_F5: return (SC_F5 << 8) + ASCII_F5;
    case VK_F6: return (SC_F6 << 8) + ASCII_F6;
    case VK_F7: return (SC_F7 << 8) + ASCII_F7;
    case VK_F8: return (SC_F8 << 8) + ASCII_F8;
    case VK_F9: return (SC_F9 << 8) + ASCII_F9;
    case VK_F10: return (SC_F10 << 8) + ASCII_F10;
    case VK_F11: return (SC_F11 << 8) + ASCII_F11;
    case VK_F12: return (SC_F12 << 8) + ASCII_F12;
    case VK_SCROLL: return (SC_SCROLLLOCK << 8) + ASCII_SCROLLLOCK;
    case VK_PRINT: return (SC_PRINTSCREEN << 8) + ASCII_PRINTSCREEN;
    case VK_CONTROL:
        if ((msg->lParam & 0x1ff0000) == 0x1d0000)
            return SC_LEFTCONTROL << 8;
        return SC_RIGHTCONTROL << 8;
    case VK_SHIFT:
        if ((msg->lParam & 0xff0000) == 0x360000)
            return SC_RIGHTSHIFT << 8;
        return SC_LEFTSHIFT << 8;
    case VK_MENU:
        if ((msg->lParam & 0x1ff0000) == 0x380000)
            return SC_LEFTALT << 8;
        return SC_RIGHTALT << 8;
    }
    return 0;
}

// FUNCTION: EVNOVA 0x004d7240
unsigned int KeyboardGetch(void)
{
    int32_t i;
    Word32 key;

    do {
        if (BurgerKeyStart == BurgerKeyEnd) {
            while (KeyboardKbhit() == 0)
                ;
        }
        i = BurgerKeyStart;
        key = BurgerKeyBuffer[i];
        BurgerKeyStart = (i + 1) & kKeyQueueMask;
    } while (key & kKeyRelease);
    key &= kKeyAsciiMask;
    if (KeyboardGetchCallBack != 0)
        key = KeyboardGetchCallBack(key);
    return key;
}

// FUNCTION: EVNOVA 0x004d72a0
unsigned int KeyboardKbhit(void)
{
    int32_t i;
    Word32 key;

    ProcessSystemEvents();
    KeyboardCallPollingProcs();
    for (i = BurgerKeyStart; i != BurgerKeyEnd; i = (i + 1) & kKeyQueueMask) {
        key = BurgerKeyBuffer[i];
        if ((key & kKeyRelease) == 0) {
            key &= kKeyAsciiMask;
            if (key != 0)
                return key;
        }
    }
    return 0;
}

// FUNCTION: EVNOVA 0x004d72f0
Word KeyboardGet2(void)
{
    int32_t i;

    ProcessSystemEvents();
    KeyboardCallPollingProcs();
    i = BurgerKeyStart;
    if (i != BurgerKeyEnd) {
        BurgerKeyStart = (i + 1) & kKeyQueueMask;
        return BurgerKeyBuffer[i];
    }
    return 0;
}

// FUNCTION: EVNOVA 0x004d7330
Word Win95ProcessMessage(MSG *MessagePtr)
{
    Word32 key;

    if (MessagePtr->message == RWMMouseWheel)
        Win95MouseWheel += (short)MessagePtr->wParam;
    switch (MessagePtr->message) {
    case WM_KEYDOWN:
    case WM_SYSKEYDOWN:
        key = SpecialKey(MessagePtr->wParam, MessagePtr);
        if (key != 0)
            BurgerPostKey(key);
        KeyArray[NormalScan[ScanOf(MessagePtr)]] |= kKeyDownBit | kKeyPressed;
        if (MessagePtr->message == WM_SYSKEYDOWN &&
            (MessagePtr->wParam == VK_MENU || MessagePtr->wParam == VK_F10))
            return 1;
        break;
    case WM_KEYUP:
    case WM_SYSKEYUP:
        key = SpecialKey(MessagePtr->wParam, MessagePtr);
        if (key != 0)
            BurgerPostKey(key | kKeyRelease);
        else
            BurgerPostKey((NormalScan[ScanOf(MessagePtr)] << 8) + (MessagePtr->wParam & kKeyAsciiMask) + kKeyRelease);
        KeyArray[NormalScan[ScanOf(MessagePtr)]] &= ~kKeyDownBit;
        break;
    case WM_CHAR:
    case WM_SYSCHAR:
        BurgerPostKey((NormalScan[ScanOf(MessagePtr)] << 8) + (MessagePtr->wParam & kKeyAsciiMask));
        break;
    case WM_RBUTTONDOWN:
    case WM_RBUTTONDBLCLK:
        Win95MouseButton |= kRightButton;
        MouseClicked |= kRightButton;
        if (MessagePtr->hwnd != 0)
            SetCapture(MessagePtr->hwnd);
        break;
    case WM_MBUTTONDOWN:
    case WM_MBUTTONDBLCLK:
        Win95MouseButton |= kMiddleButton;
        MouseClicked |= kMiddleButton;
        if (MessagePtr->hwnd != 0)
            SetCapture(MessagePtr->hwnd);
        break;
    case WM_LBUTTONDOWN:
    case WM_LBUTTONDBLCLK:
        Win95MouseButton |= kLeftButton;
        MouseClicked |= kLeftButton;
        if (MessagePtr->hwnd != 0)
            SetCapture(MessagePtr->hwnd);
        break;
    case WM_RBUTTONUP:
        Win95MouseButton &= ~kRightButton;
        ReleaseCapture();
        break;
    case WM_MBUTTONUP:
        Win95MouseButton &= ~kMiddleButton;
        ReleaseCapture();
        break;
    case WM_LBUTTONUP:
        Win95MouseButton &= ~kLeftButton;
        ReleaseCapture();
        break;
    case WM_MOUSEWHEEL:
        Win95MouseWheel += (int32_t)MessagePtr->wParam >> 16;
        break;
    case WM_MOUSEMOVE:
        Win95MouseX = (Word16)MessagePtr->lParam;
        Win95MouseY = MessagePtr->lParam >> 16;
        Win95MouseXDelta += Win95MouseX - Win95LastMouseX;
        Win95MouseYDelta += Win95MouseY - Win95LastMouseY;
        Win95LastMouseX = Win95MouseX;
        Win95LastMouseY = Win95MouseY;
        break;
    }
    return 0;
}

// FUNCTION: EVNOVA 0x004d79a0
void ProcessSystemEvents(void)
{
    MSG msg;

    if (Win95NoProcess == 0 && Recurse == 0 && VideoPageLocked == 0) {
        Recurse = 1;
        while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE) != 0) {
            if (Win95ProcessMessage(&msg) == 0) {
                TranslateMessage(&msg);
                DispatchMessageA(&msg);
            }
        }
        Recurse = 0;
    }
}

// FUNCTION: EVNOVA 0x004d7a80
void KeyboardInit(void)
{
    FastMemSet(KeyArray, 0, kKeyTableSize);
    BurgerKeyStart = 0;
    BurgerKeyEnd = 0;
    MouseClicked = 0;
    RWMMouseWheel = RegisterWindowMessageA("MSWHEEL_ROLLMSG");
}

// FUNCTION: EVNOVA 0x004d7ae0
void KeyboardDestroy(void)
{
}

#ifdef __cplusplus
}
#endif
