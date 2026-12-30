/* the platform layer: opening and closing, idle and quit procedures, callbacks, and what each system needs */
#include "burgertypes.h"
#include "burger.h"
#include "aterrors.h"
#include "burgerplat.h"
#include "win32.h"

#include "atplatform.h"

#define kOpenBackoffMs  1000
#define kIdleSliceMs    50

#define kNameBufferSize 1024
#define kUniqueLen      255
#define kFindTries      10
#define kFindWaitMs     20
#define kOffscreenPos   32000
#define kHiddenSize     100

typedef struct MessageHook {
    struct MessageHook *next;
    WNDPROC proc;
    ULong message;
} MessageHook;

extern void exit(int code);

void _ClockTimerProc(PlatformTimer *timer, void *arg);
int32_t _PlatformCreateWindow(void);
BOOL __stdcall SystemSignalHandle(DWORD type);
int32_t __stdcall _SystemExceptionFilter(void *info);
LRESULT __stdcall _PlatformWindowProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
HWND _PlatformFindConsoleWindow(void);

static void _SystemQuitCallback(void);

unsigned char gPlatformOpen = 0;                             /* 0x00870e10 */
ULongLong gPlatformTime = 0;                                 /* 0x0086e660 TimerGetMilliseconds at the opening */
ULong gInterruptIndex = -1;                                  /* 0x00576140 where a thread counts its callbacks */
ULong gInterruptCount = 0;                                   /* 0x00870088 */
ULong gRandomSeed = 0;                                       /* 0x00870058 */
const void *gRT3_IsRegisteredPtr1 = "";           /* 0x00576148 license data, reg_tool_3.c's */
unsigned char (*gIndirectBusy)(void *p) = 0;                 /* 0x008707f8 the file tool holds the block */
static ULong gSystemIdleCount = 0;                           /* 0x00865048 */
static ULong gSystemQuitCount = 0;                           /* 0x0086504c */
HWND gPlatWindow = (HWND)-1;                                 /* 0x0057614c */
ULong gPlatMainThreadId = -1;                                /* 0x00576150 */
HANDLE gProcessHeap;                                         /* 0x00870108 */
CRITICAL_SECTION gWinCritical;                               /* 0x0086e408 */
unsigned char gCriticalSectionReady;                         /* 0x00870e0f */
void *(__stdcall *gPlatSetUnhandledFilterFn)(void *filter);  /* 0x008705d4 */
void *gPlatInitCSSpin;                                       /* 0x0086fff4 */
CompareExchangeProc gPlatCmpExchgProcPtr;                    /* 0x008705cc */
ExchangeAddProc gPlatExchgAddPointer;                        /* 0x00870104 */
void *gSystemPreviousFilter;                                 /* 0x00870710 */
MessageHook *gMsgHooksList;                                  /* 0x00870718 */

static PlatformCallback gSystemIdleProcs[kCallbackSlots];   /* 0x00865550 */
static unsigned char gSystemIdleRecurse[kCallbackSlots];    /* 0x0086551c */
static PlatformCallback gSystemQuitProcs[kCallbackSlots];   /* 0x00865454 */

// FUNCTION: EVNOVA 0x004d3163
int32_t PlatformOpen(void)
{
    int32_t err;

    err = 0;
    ASSERT_STATE_TEXT(!SystemCheckCallback(),
                      "Unsafe operation from interrupt callback");
    if (!gPlatformOpen) {
        THROW_IF_AS((gInterruptIndex = TlsAlloc()) == TLS_OUT_OF_INDEXES, GetLastError(), kATErrNoMemory);
        gProcessHeap = GetProcessHeap();
        gPlatMainThreadId = GetCurrentThreadId();
        InitializeCriticalSection(&gWinCritical);
        gCriticalSectionReady = 1;
        gPlatSetUnhandledFilterFn = (void *(__stdcall *)(void *))GetProcAddress(
            GetModuleHandleA("kernel32.dll"), "SetUnhandledExceptionFilter");
        gPlatInitCSSpin = GetProcAddress(GetModuleHandleA("kernel32.dll"),
                                         "InitializeCriticalSectionAndSpinCount");
        gPlatCmpExchgProcPtr = (CompareExchangeProc)GetProcAddress(GetModuleHandleA("kernel32.dll"),
                                                                   "InterlockedCompareExchange");
        gPlatExchgAddPointer = (ExchangeAddProc)GetProcAddress(GetModuleHandleA("kernel32.dll"),
                                                               "InterlockedExchangeAdd");
        if (gPlatWindow == (HWND)-1)
            THROW_ERR(_PlatformCreateWindow());
        THROW_ERR_AS(atexit(_SystemQuitCallback), kATErrNoMemory);
        THROW_IF_AS(SetConsoleCtrlHandler(SystemSignalHandle, 1) == 0, GetLastError(), kATErrNoMemory);
        if (gPlatSetUnhandledFilterFn != 0)
            gSystemPreviousFilter = gPlatSetUnhandledFilterFn(_SystemExceptionFilter);
        gPlatformOpen = 1;
        gPlatformTime = TimerGetMilliseconds() - kOpenBackoffMs;
        {
            ULong shift;

            shift = GetTickCount();
            shift %= kSeedBits;
            gRandomSeed = TimerGetMicroseconds();
            gRandomSeed = (gRandomSeed << shift) | (gRandomSeed >> (kSeedBits - shift));
        }
        THROW_ERR(ThreadsPreflight(0, 0));
        THROW_ERR(TimerCreate(&gClockTimer, 0, _ClockTimerProc));
        gClockTimerOpen = 1;
        THROW_ERR(_EncodingPreflight());
    }
done:
    if (err != 0 && gPlatformOpen)
        PlatformClose();
    return err;
}

// FUNCTION: EVNOVA 0x004d332d
void PlatformClose(void)
{
    int32_t err;

    err = 0;
    ASSERT_STATE_TEXT(!_AtomicCheckCritical(),
                      "Unsafe operation inside atomic section");
    ASSERT_STATE_TEXT(!_ThreadCheckCritical(),
                      "Unsafe operation inside critical section");
    ASSERT_STATE_TEXT(!SystemCheckCallback(),
                      "Unsafe operation inside interrupt callback");
    if (gPlatformOpen) {
        _SystemQuitCallback();
        gPlatformOpen = 0;
    }
}

// FUNCTION: EVNOVA 0x004d3356
unsigned char IsPlatformOpen(void)
{
    return gPlatformOpen;
}

void SystemYield(void)
{
    int32_t err;

    err = 0;
    ASSERT_STATE_TEXT(!_AtomicCheckCritical(),
                      "Unsafe operation inside atomic section");
    ASSERT_STATE_TEXT(!_ThreadCheckCritical(),
                      "Unsafe operation inside critical section");
    ASSERT_STATE_TEXT(!SystemCheckCallback(),
                      "Unsafe operation inside interrupt callback");
    Sleep(0);
    SystemIdle();
}

// FUNCTION: EVNOVA 0x004d335c
void SystemIdle(void)
{
    int32_t err = 0;
    ULong i;

    ASSERT_STATE_TEXT(!_AtomicCheckCritical(),
                      "Unsafe operation inside atomic section");
    ASSERT_STATE_TEXT(!_ThreadCheckCritical(),
                      "Unsafe operation inside critical section");
    ASSERT_STATE_TEXT(!SystemCheckCallback(),
                      "Unsafe operation inside interrupt callback");
    for (i = 0; i < gSystemIdleCount; i++) {
        if (!gSystemIdleRecurse[i]) {
            gSystemIdleRecurse[i] = 1;
            gSystemIdleProcs[i]();
            gSystemIdleRecurse[i] = 0;
        }
    }
}

// FUNCTION: EVNOVA 0x004d339e
void SystemWait(ULong ms)
{
    int32_t err;

    err = 0;
    ASSERT_STATE_TEXT(!_AtomicCheckCritical(),
                      "Unsafe operation inside atomic section");
    ASSERT_STATE_TEXT(!_ThreadCheckCritical(),
                      "Unsafe operation inside critical section");
    ASSERT_STATE_TEXT(!SystemCheckCallback(),
                      "Unsafe operation inside interrupt callback");
    if (ms != 0) {
        ULongLong end;
        long long left;
        ULongLong slice;

        end = TimerGetMilliseconds() + ms;
        left = ms;
        do {
            SystemIdle();
            if (left < kIdleSliceMs)
                slice = left;
            else
                slice = kIdleSliceMs;
            SleepEx(slice, 1);
            left = end - TimerGetMilliseconds();
        } while (left > 0);
    }
}

// FUNCTION: EVNOVA 0x004d3457
void SystemSetIdleProc(PlatformCallback fn)
{
    int32_t err = 0;
    ULong i;

    ASSERT(fn != 0);

    ASSERT(gSystemIdleCount != kCallbackSlots);

    THROW_IF(gSystemIdleCount == kCallbackSlots, kATErrBadParameter);
    for (i = 0; i < gSystemIdleCount; i++) {
        if (gSystemIdleProcs[i] == fn)
            break;
    }
    if (i == gSystemIdleCount)
        gSystemIdleProcs[gSystemIdleCount++] = fn;
done:
    return;
}

// FUNCTION: EVNOVA 0x004d34a0
void SystemSetQuitProc(PlatformCallback fn)
{
    int32_t err = 0;
    ULong i;

    ASSERT(fn != 0);

    ASSERT_STATE(gPlatformOpen);

    ASSERT(gSystemQuitCount != kCallbackSlots);

    THROW_IF(gSystemQuitCount == kCallbackSlots, kATErrBadParameter);
    for (i = 0; i < gSystemQuitCount; i++) {
        if (gSystemQuitProcs[i] == fn)
            break;
    }
    /* BUG: does not enter fn, so it never calls a quit procedure */
done:
    return;
}

// FUNCTION: EVNOVA 0x004d34cf
static void _SystemQuitCallback(void)
{
    static unsigned char recurse = 0; /* 0x00865050 */
    int32_t err = 0;
    PlatformCallback fn;

    if (!recurse) {
        recurse = 1;
        gInterruptCount = 0;
        if (SystemCheckCallback()) {
            TRACE_MSG("Exiting from inside an interrupt callback");
            while (SystemCheckCallback())
                SystemLeaveCallback(1);
        }
        if (_AtomicCheckCritical()) {
            TRACE_MSG("Exiting from inside an atomic section");
            _AtomicResetCritical();
        }
        if (_ThreadCheckCritical())
            TRACE_MSG("Exiting from inside a critical section");
        while (gSystemQuitCount != 0) {
            fn = gSystemQuitProcs[--gSystemQuitCount];
            if (fn != 0)
                fn();
        }
        if (gInterruptIndex != TLS_OUT_OF_INDEXES) {
            TlsFree(gInterruptIndex);
            gInterruptIndex = TLS_OUT_OF_INDEXES;
        }
        if (gCriticalSectionReady) {
            gCriticalSectionReady = 0;
            DeleteCriticalSection(&gWinCritical);
        }
        gClockTimerOpen = 0;
        recurse = 0;
    }
}

/* `lock': also keeps the other threads out until SystemLeaveCallback */
void SystemEnterCallback(unsigned char lock)
{
    int32_t err;
    ULong depth;

    err = 0;
    ASSERT_STATE(gInterruptIndex != TLS_OUT_OF_INDEXES);
    if (gInterruptIndex != TLS_OUT_OF_INDEXES) {
        depth = (ULong)TlsGetValue(gInterruptIndex);
        TRACE_IF_TEXT(TlsSetValue(gInterruptIndex, (void *)(depth + 1)) == 0, GetLastError(), 0);
    }
    if (lock && gCriticalSectionReady)
        EnterCriticalSection(&gWinCritical);
}

// FUNCTION: EVNOVA 0x004d3589
void SystemLeaveCallback(unsigned char lock)
{
    int32_t err;
    ULong depth;

    err = 0;
    depth = 0;
    ASSERT_STATE(gInterruptIndex != TLS_OUT_OF_INDEXES);
    ASSERT_STATE(TlsGetValue(gInterruptIndex) != 0);
    if (lock && gCriticalSectionReady)
        LeaveCriticalSection(&gWinCritical);
    if (gInterruptIndex != TLS_OUT_OF_INDEXES && (depth = (ULong)TlsGetValue(gInterruptIndex)) != 0)
        TRACE_IF_TEXT(TlsSetValue(gInterruptIndex, (void *)(depth - 1)) == 0, GetLastError(), 0);
}

/* whether this thread is inside a callback */
// FUNCTION: EVNOVA 0x004d35ea
unsigned char SystemCheckCallback(void)
{
    int32_t err;
    unsigned char result;

    err = 0;
    result = 0;
    result = AsByte(gInterruptIndex != TLS_OUT_OF_INDEXES && TlsGetValue(gInterruptIndex) != 0);
    return result;
}

// FUNCTION: EVNOVA 0x004d361f
HWND _PlatformGetWindow(void)
{
    return gPlatWindow == (HWND)-1 ? 0 : gPlatWindow;
}

// FUNCTION: EVNOVA 0x004d3632
void _PlatformSetWindow(HWND window)
{
    gPlatWindow = window;
}

// FUNCTION: EVNOVA 0x004d363c
WNDPROC _PlatformFindMessageHook(ULong message)
{
    int32_t err;
    MessageHook *hook;

    err = 0;
    hook = 0;
    ASSERT(message != 0);
    for (hook = gMsgHooksList; hook != 0 && hook->message != message; hook = hook->next)
        ;
    return hook != 0 ? hook->proc : 0;
}

// FUNCTION: EVNOVA 0x004d3667
LRESULT __stdcall _PlatformWindowProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
    WNDPROC proc;

    proc = 0;
    switch (message) {
    case WM_ENDSESSION:
        if (wparam != 0)
            _SystemQuitCallback();
        break;
    default:
        proc = _PlatformFindMessageHook(message);
        break;
    }
    return proc != 0 ? proc(window, message, wparam, lparam)
                     : DefWindowProcA(window, message, wparam, lparam);
}

/* found by a unique title, which it has for a moment */
// FUNCTION: EVNOVA 0x004d36b9
HWND _PlatformFindConsoleWindow(void)
{
    char title[kNameBufferSize];
    char probe[kNameBufferSize];
    char unique[kUniqueLen + 1];
    HWND window;
    ULong tries;

    window = 0;
    GetConsoleTitleA(title, kNameBufferSize);
    MemoryFill(unique, ' ', kUniqueLen);
    unique[kUniqueLen] = 0;
    StringFormatSafe(probe, kNameBufferSize, "%s%s%ud", title, unique,
                 (ULong)TimerGetMicroseconds());
    SetConsoleTitleA(probe);
    for (tries = kFindTries; tries-- && (window = FindWindowA(0, probe)) == 0; Sleep(kFindWaitMs))
        ;
    SetConsoleTitleA(title);
    return window;
}

// FUNCTION: EVNOVA 0x004d376d
int32_t _PlatformCreateWindow(void)
{
    int32_t err = 0;
    char name[kNameBufferSize] = "";
    WNDCLASSA wc;
    HWND window;
    char *base;
    char *sep;

    window = 0;
    window = GetForegroundWindow();
    if (window == 0) {
        window = _PlatformFindConsoleWindow();
        if (window == 0) {
            MemoryClear(&wc, sizeof(WNDCLASSA));
            wc.lpszClassName = "PLATFORM_WINDOW_CLASS";
            wc.hInstance = GetModuleHandleA(0);
            wc.lpfnWndProc = _PlatformWindowProc;
            wc.hCursor = CopyIcon(LoadCursorA(0, MAKEINTRESOURCEA(IDC_ARROW)));
            wc.hIcon = 0;
            wc.lpszMenuName = 0;
            wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
            wc.style = 0;
            wc.cbClsExtra = 0;
            wc.cbWndExtra = 0;
            THROW_IF_AS(RegisterClassA(&wc) == 0, GetLastError(), kATErrUnexpected);
            GetModuleFileNameA(GetModuleHandleA(0), base = name, kNameBufferSize);
            while ((sep = StringFindDelimiter(base, "\\")) != 0)
                base = sep + 1;
            THROW_IF_AS((window = CreateWindowExA(0, wc.lpszClassName, base, 0, kOffscreenPos, kOffscreenPos,
                                     kHiddenSize, kHiddenSize, 0, 0, GetModuleHandleA(0), 0)) == 0,
                        GetLastError(), kATErrUnexpected);
        }
    }
    gPlatWindow = window;
done:
    return err;
}

// FUNCTION: EVNOVA 0x004d38c2
BOOL __stdcall SystemSignalHandle(DWORD type)
{
    switch (type) {
    case CTRL_C_EVENT:
        exit(0);
        break;
    case CTRL_BREAK_EVENT:
        break;
    case CTRL_CLOSE_EVENT:
        exit(0);
        break;
    case CTRL_LOGOFF_EVENT:
        exit(0);
        break;
    case CTRL_SHUTDOWN_EVENT:
        exit(0);
        break;
    }
    return 0;
}

// FUNCTION: EVNOVA 0x004d38f1
int32_t __stdcall _SystemExceptionFilter(void *info)
{
    EXCEPTION_RECORD *record;
    int32_t result;

    record = info;
    result = EXCEPTION_EXECUTE_HANDLER;
    if (gSystemPreviousFilter != 0)
        result = ((int32_t (__stdcall *)(void *))gSystemPreviousFilter)(info);
    /* BUG: info is an EXCEPTION_POINTERS, whose first word is the record's address */
    if (record->ExceptionCode != STATUS_CONTROL_C_EXIT || result != EXCEPTION_CONTINUE_EXECUTION)
        PlatformClose();
    return result;
}

// FUNCTION: EVNOVA 0x004d3927
void _ClockTimerProc(PlatformTimer *timer, void *arg)
{
    LARGE_INTEGER counter;

    QueryPerformanceCounter(&counter);
    TimerPrime(timer, kClockPeriodMs);
}

// FUNCTION: EVNOVA 0x004d394b
ULong _PlatformSuspendThread(HANDLE thread)
{
    return SuspendThread(thread);
}

// FUNCTION: EVNOVA 0x004d3956
ULong _PlatformResumeThread(HANDLE thread)
{
    return ResumeThread(thread);
}
