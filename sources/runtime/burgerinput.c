// COMPILE: -opt level=4,intrinsics,noieeefp -inline auto -align 4 -Cpp_exceptions off -proc pentium4 -lang c++ -bool off -str pool
// COMPILE-WHY: BurgerLib's line
/* the alert box and the debug log */

#include "burgertypes.h"
#include "burger.h"
#include "macport.h"
#include "win32.h"

#ifdef __cplusplus
extern "C" {
#endif

int32_t Win95MouseX;                             /* 0x0087001c */
int32_t Win95MouseY;                             /* 0x00870020 */
int32_t MouseClicked;                            /* 0x0087017c */

static Word Tested;                              /* 0x00865ad8 */
static int (__stdcall *DebugTest)(void);
static CRITICAL_SECTION Semi;                    /* 0x00865ae0, the log file's critical section */
static int32_t Inited;                           /* 0x00865af8 */

#define kDebugLockNone  0
#define kDebugLockLive  1
#define kDebugLockGone  2

// FUNCTION: EVNOVA 0x004d9c90
void OkAlertMessage(const char *Title, const char *Message)
{
    unsigned int wasVisible;

    wasVisible = OSCursorIsVisible();
    OSCursorShow();
    SetForegroundWindow(GetDesktopWindow());
    MessageBoxA((HWND)Win95MainWindow, Message, Title, MB_OK);
    if (wasVisible == 0)
        OSCursorHide();
}

// FUNCTION: EVNOVA 0x004d9cf0
void Cleanup(void)
{
    DeleteCriticalSection(&Semi);
    Inited = kDebugLockGone;
}

/* break into an attached debugger */
void Halt(void)
{
    HMODULE kernel;

    if (!Tested) {
        kernel = LoadLibraryA("kernel32.dll");
        if (kernel)
            DebugTest = (int (__stdcall *)(void))GetProcAddress(kernel, "IsDebuggerPresent");
        Tested = 1;
    }
    if (DebugTest && DebugTest())
        DebugBreak();
}

// FUNCTION: EVNOVA 0x004d9d10
void DebugXString(const char *String)
{
    evn_FILE *log;
    unsigned int length;

    if (Inited == kDebugLockNone) {
        InitializeCriticalSection(&Semi);
        Inited = kDebugLockLive;
        atexit(Cleanup);
    }
    if (Inited == kDebugLockLive)
        EnterCriticalSection(&Semi);
    length = strlen(String);
    if (length != 0) {
        log = OpenAFile("LogFile.Txt", "a");
        if (log != 0) {
            fwrite(String, 1, length, log);
            fclose(log);
        }
    }
    OutputDebugStringA(String);
    if (Inited == kDebugLockLive)
        LeaveCriticalSection(&Semi);
}

#ifdef __cplusplus
}
#endif
