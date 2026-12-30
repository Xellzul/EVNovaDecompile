// COMPILE: -opt level=2,intrinsics,space -enum min -align 8 -Cpp_exceptions off
// COMPILER: mwccsym2 2.4.7 build 335 + MSL 2001
// COMPILE-WHY: AmbrosiaTools' line
/* the platform layer: opening and closing, idle and quit procedures, callbacks, and what each system needs */
#include "burgertypes.h"
#include "burger.h"
#include "aterrors.h"
#include "burgerplat.h"
#if !TARGET_OS_MAC
#include "win32.h"
#else
#include <LowMem.h>
#if TARGET_CPU_68K
#include <Threads.h>
#endif
#include "../mac/at/atplatmac.h"
#if TARGET_API_MAC_CARBON
#include <Multiprocessing.h>
#include <CFBundle.h>
#include <CFURL.h>
#include <Folders.h>
#include <CFString.h>
#include <CodeFragments.h>
#include <Threads.h>
#include <DriverServices.h>

/* Carbon Events, missing in our Interfaces */
typedef struct OpaqueEventLoopRef *EventLoopRef;
typedef struct OpaqueEventLoopTimerRef *EventLoopTimerRef;
typedef struct OpaqueEventLoopTimerUPP *EventLoopTimerUPP;
extern pascal EventLoopRef GetMainEventLoop(void);
extern pascal OSStatus InstallEventLoopTimer(EventLoopRef loop, double delay, double interval,
                                             EventLoopTimerUPP proc, void *ref, EventLoopTimerRef *timer);
extern pascal OSStatus RemoveEventLoopTimer(EventLoopTimerRef timer);
extern pascal EventLoopTimerUPP NewEventLoopTimerUPP(pascal void (*proc)(EventLoopTimerRef timer, void *ref));
extern pascal void DisposeEventLoopTimerUPP(EventLoopTimerUPP proc);
#endif
#endif

#include "atplatform.h"

#define kOpenBackoffMs  1000
#define kIdleSliceMs    50

#if TARGET_OS_MAC
#define kMinSystem          0x700
#define kSystemTen          0x1000
#define kMinQuickDraw       0x100
#define kCalibrationTicks   30.0
#define kTickRate           60.15 /* the Mac's true one */
#define kIdleTimerSeconds   0.1
#define kYieldsPerIdle      3
#define kIdleTicks          6

#define kTrapExitToShell    0xa9f4
#define kTrapSystemEvent    0xa9b2

void _SystemIdleTick(void);
#if TARGET_API_MAC_CARBON
static int32_t _SystemSignalSetup(void);
pascal void _MacOSEventLoopTimer(EventLoopTimerRef timer, void *ref);
#endif
#else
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
#endif

static void _SystemQuitCallback(void);

unsigned char gPlatformOpen = 0;                  /* 0x00870e10 */
ULongLong gPlatformTime = 0;                      /* 0x0086e660 TimerGetMilliseconds at the opening */
#if !TARGET_OS_MAC || TARGET_API_MAC_CARBON
ULong gInterruptIndex = -1;                       /* 0x00576140 where a thread counts its callbacks */
#endif
ULong gInterruptCount = 0;                        /* 0x00870088 */
ULong gRandomSeed = 0;                            /* 0x00870058 */
#if TARGET_OS_MAC || NOVA_VER > 10006
const void *gRT3_IsRegisteredPtr1 = "";           /* 0x00576148 license data, reg_tool_3.c's */
#endif
unsigned char (*gIndirectBusy)(void *p) = 0;      /* 0x008707f8 the file tool holds the block */
static ULong gSystemIdleCount = 0;                /* 0x00865048 */
static ULong gSystemQuitCount = 0;                /* 0x0086504c */
#if TARGET_OS_MAC
unsigned char gMacOSXOrLater = 0;
unsigned char gHasThreads = 0;
unsigned char gIdlePatch = 0;
ULong gLastIdle = 0;
unsigned char gHasUpTimeOnly = 0;
unsigned char gHasRTC = 0;
unsigned char gHasTimeBase = 0;
double gScaleUSec = 0.001;
double gScaleMSec = 0.000001;
#if TARGET_API_MAC_CARBON
void *gMPCritical = 0;
EventLoopTimerUPP gIdleTimerUPP = 0;
EventLoopTimerRef gIdleTimerRef = 0;
unsigned char gOTContextOpen = 0;
unsigned char gAtExitCalled = 0;
unsigned char gSignalCalled = 0;
void *(*gNewRoutineDescriptor)(void *proc, ULong procInfo, int32_t isa) = 0;
int32_t (*gCallUniversalProc)(UniversalProcPtr proc, ULong info, ...) = 0;
UniversalProcPtr (*gNGetTrapAddress)(ULong trap, int32_t kind) = 0;
void (*gNSetTrapAddress)(void *address, ULong trap, int32_t kind) = 0;
void *gHoldMemory = 0;
void *gUnholdMemory = 0;
#else
void (*gMemoryClearProc)(void *p, ULong n) = 0;
PlatformCallback gIdleHook = 0;
#endif
UnsignedWide (*gAbsoluteToNanosecondsProc)(UnsignedWide t) = 0;
UnsignedWide (*gUpTimeProc)(void) = 0;
#if TARGET_API_MAC_CARBON
int32_t (*gAtExit)(void *proc) = 0;
int32_t (*gSignal)(int32_t sig, void *handler) = 0;
int32_t (*gExit)(int32_t code) = 0;
int32_t *gErrno = 0;
#if NOVA_VER <= 10006
ULong (*gMachTaskSelf)(void) = 0;
ULong (*gMachThreadSelf)(void) = 0;
int32_t (*gTaskThreads)(ULong task, ULong **threads, ULong *count) = 0;
int32_t (*gThreadSuspend)(ULong thread) = 0;
int32_t (*gThreadResume)(ULong thread) = 0;
int32_t (*gMachPortDeallocate)(ULong task, ULong port) = 0;
int32_t (*gVMDeallocate)(ULong task, void *address, ULong size) = 0;
#endif
#else
unsigned char (*gEnterNotifier)(void *provider) = 0;
void (*gLeaveNotifier)(void *provider) = 0;
#endif
#else
HWND gPlatWindow = (HWND)-1;                      /* 0x0057614c */
ULong gPlatMainThreadId = -1;                     /* 0x00576150 */
HANDLE gProcessHeap;                              /* 0x00870108 */
CRITICAL_SECTION gWinCritical;                    /* 0x0086e408 */
unsigned char gCriticalSectionReady;              /* 0x00870e0f */
void *(__stdcall *gPlatSetUnhandledFilterFn)(void *filter); /* 0x008705d4 */
void *gPlatInitCSSpin;                            /* 0x0086fff4 */
CompareExchangeProc gPlatCmpExchgProcPtr;         /* 0x008705cc */
ExchangeAddProc gPlatExchgAddPointer;             /* 0x00870104 */
void *gSystemPreviousFilter;                      /* 0x00870710 */
MessageHook *gMsgHooksList;                       /* 0x00870718 */
#endif

static PlatformCallback gSystemIdleProcs[kCallbackSlots];   /* 0x00865550 */
static unsigned char gSystemIdleRecurse[kCallbackSlots];    /* 0x0086551c */
static PlatformCallback gSystemQuitProcs[kCallbackSlots];   /* 0x00865454 */
#if TARGET_OS_MAC
/* what stands in a trap's place: it calls routine unless that is null, then goes on to the old trap */
typedef struct TrapPatch {
    unsigned short code[8];
    void *routine;
    UniversalProcPtr oldTrap;
} TrapPatch;

static TrapPatch *sPatchA = 0;
static TrapPatch *sPatchB = 0;
static TrapPatch sTrapPatch = { {
    0x203a, 0x000e, /* move.l routine(pc), d0 */
    0x6704,         /* beq.s  skip */
    0x2040,         /* movea.l d0, a0 */
    0x4e90,         /* jsr (a0) */
    0x207a, 0x0008, /* skip: movea.l oldTrap(pc), a0 */
    0x4ed0          /* jmp (a0) */
} };

#if !TARGET_API_MAC_CARBON && !TARGET_CPU_68K

static pascal void _PlatformBeep(short count)
{
    while (count--)
        SysBeep(3);
}

static RoutineDescriptor sBeepDescriptor = BUILD_ROUTINE_DESCRIPTOR(uppSoundProcInfo, _PlatformBeep);
static SoundUPP sBeepUPP = &sBeepDescriptor;

static void _PlatformInitDialogs(UniversalProcPtr resume)
{
    LMSetResumeProc(resume);
    LMSetACount(0);
    LMSetANumber(-1);
    ParamText(0, 0, 0, 0);
    ErrorSound(sBeepUPP);
    LMSetDlgFont(0);
}

#endif

#define CLOCK_READ(clock, t) \
    do { (t) = gUpTimeProc != 0 ? gAbsoluteToNanosecondsProc(gUpTimeProc()) \
    : (gHasRTC ? _MacOSTimerPollRTC_() : _MacOSTimerPollTBR_()); \
         (clock) = gHasRTC ? (double)(t).hi * 1000000000.0 + (double)(t).lo \
    : (double)*(ULongLong *)&(t); } while (0)

/* a Carbon application may also have the call itself, as a weak import */
#if TARGET_API_MAC_CARBON
#define HAS_UP_TIME (UpTime != 0 || gUpTimeProc != 0)
#else
#define HAS_UP_TIME (gUpTimeProc != 0)
#endif

#define BUNDLE_SYMBOL(name) _MacOSLoadMachOSymbol(CFSTR("System.framework"), CFSTR(name))

#endif

// FUNCTION: EVNOVA 0x004d3163
#line 203
AT_FUNC int32_t PlatformOpen(void)
{
    int32_t err;
#if TARGET_OS_MAC
    int32_t response;
#endif

    err = 0;
    ASSERT_STATE_TEXT(!SystemCheckCallback(),
                      "Unsafe operation from interrupt callback");
    if (!gPlatformOpen) {
#if TARGET_OS_MAC
#line 219
        THROW_ERR_AS(Gestalt(gestaltSystemVersion, &response), kATErrUnexpected);
        THROW_IF_TEXT(response < kMinSystem, kATErrUnsupported,
                      "Library requires System 7.0 or later");
#if TARGET_API_MAC_CARBON
        if (response >= kSystemTen)
            gMacOSXOrLater = 1;
#else
        THROW_ERR_AS(Gestalt(gestaltQuickdrawVersion, &response), kATErrUnexpected);
        THROW_IF((ULong)response < kMinQuickDraw, kATErrUnsupported);
        if (LMGetMenuList() == 0) {
            MaxApplZone();
            InitGraf(&qd.thePort);
            InitFonts();
            InitWindows();
            InitMenus();
            TEInit();
#if TARGET_CPU_68K
            InitDialogs(0);
#else
            _PlatformInitDialogs(0);
#endif
        }
#endif
        InitCursor();
#if TARGET_API_MAC_CARBON
        if (gMacOSXOrLater) {
#line 260
            THROW_ERR_AS(MyCreateCriticalRegion((struct TaskMutex **)&gMPCritical), kATErrNoMemory);

            THROW_ERR_AS(MPAllocateTaskStorageIndex(&gInterruptIndex), kATErrNoMemory);




            THROW_IF_TEXT((gErrno = BUNDLE_SYMBOL("errno")) == 0, kATErrUnsupported,
                          "Unable to load symbol: errno");

            THROW_IF_TEXT((gExit = BUNDLE_SYMBOL("exit")) == 0, kATErrUnsupported,
                          "Unable to load symbol: exit");

            THROW_IF_TEXT((gSignal = BUNDLE_SYMBOL("signal")) == 0, kATErrUnsupported,
                          "Unable to load symbol: signal");

            THROW_IF_TEXT((gAtExit = BUNDLE_SYMBOL("atexit")) == 0, kATErrUnsupported,
                          "Unable to load symbol: atexit");
#if NOVA_VER <= 10006


            THROW_IF_TEXT((gMachTaskSelf = BUNDLE_SYMBOL("mach_task_self")) == 0,
                          kATErrUnsupported,
                          "Unable to load symbol: mach_task_self");

            THROW_IF_TEXT((gMachThreadSelf = BUNDLE_SYMBOL("mach_thread_self")) == 0,
                          kATErrUnsupported,
                          "Unable to load symbol: mach_thread_self");

            THROW_IF_TEXT((gTaskThreads = BUNDLE_SYMBOL("task_threads")) == 0,
                          kATErrUnsupported,
                          "Unable to load symbol: task_threads");

            THROW_IF_TEXT((gThreadSuspend = BUNDLE_SYMBOL("thread_suspend")) == 0,
                          kATErrUnsupported,
                          "Unable to load symbol: thread_suspend");

            THROW_IF_TEXT((gThreadResume = BUNDLE_SYMBOL("thread_resume")) == 0,
                          kATErrUnsupported,
                          "Unable to load symbol: thread_resume");

            THROW_IF_TEXT((gMachPortDeallocate = BUNDLE_SYMBOL("mach_port_deallocate")) == 0,
                          kATErrUnsupported,
                          "Unable to load symbol: mach_port_deallocate");

            THROW_IF_TEXT((gVMDeallocate = BUNDLE_SYMBOL("vm_deallocate")) == 0,
                          kATErrUnsupported,
                          "Unable to load symbol: vm_deallocate");
#endif
        } else {
#line 315
            THROW_IF((gNewRoutineDescriptor =
                      _MacOSLoadCFMSymbol("InterfaceLib", "NewRoutineDescriptor")) == 0, kATErrUnsupported);

            THROW_IF((gCallUniversalProc = _MacOSLoadCFMSymbol("InterfaceLib", "CallUniversalProc")) == 0,
                     kATErrUnsupported);

            THROW_IF((gNGetTrapAddress = _MacOSLoadCFMSymbol("InterfaceLib", "NGetTrapAddress")) == 0,
                     kATErrUnsupported);

            THROW_IF((gNSetTrapAddress = _MacOSLoadCFMSymbol("InterfaceLib", "NSetTrapAddress")) == 0,
                     kATErrUnsupported);

            THROW_IF((gHoldMemory = _MacOSLoadCFMSymbol("InterfaceLib", "HoldMemory")) == 0,
                     kATErrUnsupported);

            THROW_IF((gUnholdMemory = _MacOSLoadCFMSymbol("InterfaceLib", "UnholdMemory")) == 0,
                     kATErrUnsupported);
        }
        if (UpTime == 0) {
            gUpTimeProc = _MacOSLoadCFMSymbol("DriverServicesLib", "UpTime");
            if (gUpTimeProc != 0)
                gAbsoluteToNanosecondsProc = _MacOSLoadCFMSymbol("DriverServicesLib",
                                                                 "AbsoluteToNanoseconds");
        }
#else
#if !TARGET_CPU_68K
        gUpTimeProc = _MacOSLoadCFMSymbol("DriverServicesLib", "UpTime");
        if (gUpTimeProc != 0)
            gAbsoluteToNanosecondsProc = _MacOSLoadCFMSymbol("DriverServicesLib", "AbsoluteToNanoseconds");
        if (gUpTimeProc != 0)
            gMemoryClearProc = _MacOSLoadCFMSymbol("DriverServicesLib", "BlockZero");
#endif
#endif
#if !TARGET_CPU_68K
        gHasUpTimeOnly = gHasRTC = gHasTimeBase = 0;
        if (HAS_UP_TIME) {
            if (Gestalt(gestaltTimeMgrVersion, &response) == 0 && (ULong)response > gestaltExtendedTimeMgr)
                gHasUpTimeOnly = 1;
        } else if (Gestalt(gestaltNativeCPUtype, &response) == 0) {
            if ((ULong)response == gestaltCPU601)
                gHasRTC = 1;
            else if ((ULong)response > gestaltCPU601)
                gHasTimeBase = 1;
        }
        if ((HAS_UP_TIME && gHasUpTimeOnly == 0) || gHasRTC || gHasTimeBase) {
            ULongLong tick;
            ULongLong start;
            ULongLong end;
            UnsignedWide t;

#if TARGET_API_MAC_CARBON
            if (UpTime != 0) {
                tick = TickCount() + 1;
                while (TickCount() < tick)
                    ;
                t = AbsoluteToNanoseconds(UpTime());
                start = *(ULongLong *)&t;
                while (kCalibrationTicks + tick > TickCount())
                    ;
                t = AbsoluteToNanoseconds(UpTime());
                end = *(ULongLong *)&t;
            } else {
                tick = TickCount() + 1;
                while (TickCount() < tick)
                    ;
                CLOCK_READ(start, t);
                while (kCalibrationTicks + tick > TickCount())
                    ;
                CLOCK_READ(end, t);
            }
#else
            tick = LMGetTicks() + 1;
            while (LMGetTicks() < tick)
                ;
            CLOCK_READ(start, t);
            while (kCalibrationTicks + tick > LMGetTicks())
                ;
            CLOCK_READ(end, t);
#endif
            gScaleUSec = kCalibrationTicks * 1000000.0 / ((end - start) * kTickRate);
            gScaleMSec = kCalibrationTicks * 1000.0 / ((end - start) * kTickRate);
        }
#endif
        if (Gestalt(gestaltThreadMgrAttr, &response) == 0
            && (response & (1 << gestaltThreadMgrPresent)) != 0) {
#if !TARGET_API_MAC_CARBON && !TARGET_CPU_68K
            gIdleHook = _MacOSLoadCFMSymbol("ThreadsLib", "YieldToAnyThread");
#endif
            gHasThreads = 1;
        }
#else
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
#endif
        gPlatformOpen = 1;
#if NOVA_VER > 10006
        gPlatformTime = TimerGetMilliseconds() - kOpenBackoffMs;
#elif NOVA_VER > 10001
        gPlatformTime = TimerGetMilliseconds();
#endif
        {
            ULong shift;

#if TARGET_OS_MAC
            shift = TickCount();
#else
            shift = GetTickCount();
#endif
            shift %= kSeedBits;
            gRandomSeed = TimerGetMicroseconds();
            gRandomSeed = (gRandomSeed << shift) | (gRandomSeed >> (kSeedBits - shift));
        }
#if !TARGET_API_MAC_CARBON
        THROW_ERR(ThreadsPreflight(0, 0));
#endif
#if !TARGET_OS_MAC
        THROW_ERR(TimerCreate(&gClockTimer, 0, _ClockTimerProc));
        gClockTimerOpen = 1;
#endif
#if NOVA_VER > 10008
        THROW_ERR(_EncodingPreflight());
#endif
    }
done:
    if (err != 0 && gPlatformOpen)
        PlatformClose();
    return err;
}

// FUNCTION: EVNOVA 0x004d332d
#line 552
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
AT_FUNC unsigned char IsPlatformOpen(void)
{
    return gPlatformOpen;
}

#if NOVA_VER <= 10006
// WIN106: 0x004e0016
AT_FUNC uint32_t SystemGetTime(void)
{
    return TimerGetSeconds();
}
#endif

// WIN106: 0x004e001c
void SystemYield(void)
{
    int32_t err;
#if TARGET_OS_MAC
    EventRecord event;
#endif

    err = 0;
    ASSERT_STATE_TEXT(!_AtomicCheckCritical(),
                      "Unsafe operation inside atomic section");
    ASSERT_STATE_TEXT(!_ThreadCheckCritical(),
                      "Unsafe operation inside critical section");
    ASSERT_STATE_TEXT(!SystemCheckCallback(),
                      "Unsafe operation inside interrupt callback");
#if TARGET_API_MAC_CARBON && NOVA_VER > 10006
#if NOVA_VER <= 10008
    if (SystemMacOSXOrLater())
        WaitNextEvent(0, &event, 1, 0);
    else
#else
    if (SystemMacOSXOrLater()) {
        AbsoluteTime until = AddDurationToAbsolute(durationMillisecond, UpTime());

        MPDelayUntil(&until);
    } else
#endif
#endif
#if TARGET_OS_MAC
    EventAvail(0, &event);
#else
    Sleep(0);
#endif
    SystemIdle();
}

// FUNCTION: EVNOVA 0x004d335c
#line 717
void SystemIdle(void)
{
#if NOVA_VER <= 10000
    ULong unread = 0;
#endif
    int32_t err = 0;
#if TARGET_CPU_68K
    int32_t a5 = SetCurrentA5();
#endif
#line 723
#if TARGET_OS_MAC
    ULong count;
#endif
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
#if TARGET_OS_MAC
    if (AtomicMaskTest(&gThreadFlags, kThreadsOpen)) {
        count = gCurThread == &gMainThread ? ThreadCountActive() : 1;
        for (i = 0; i < kYieldsPerIdle && i < count; i++)
            ThreadYield();
    }
    if (gIdlePatch) {
#if TARGET_API_MAC_CARBON
        if (gHasThreads)
            YieldToAnyThread();
        MPYield();
#elif TARGET_CPU_68K
        if (gHasThreads)
            YieldToAnyThread();
        SystemTask();
#else
        if (gHasThreads && gIdleHook != 0)
            gIdleHook();
        SystemTask();
#endif
    }
    gLastIdle = TickCount();
#endif
#if TARGET_CPU_68K
    SetA5(a5);
#endif
}

// FUNCTION: EVNOVA 0x004d339e
#line 781
AT_FUNC void SystemWait(ULong ms)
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
#if !TARGET_OS_MAC && NOVA_VER <= 10006
        SleepEx(ms, 1);
#elif !TARGET_OS_MAC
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
#elif TARGET_API_MAC_CARBON && NOVA_VER > 10008
        if (SystemMacOSXOrLater()) {
            while (ms != 0) {
                ULong slice = ms >= kIdleSliceMs ? kIdleSliceMs : ms;
                AbsoluteTime until = AddDurationToAbsolute(slice, UpTime());

                SystemIdle();
                MPDelayUntil(&until);
                ms -= slice;
            }
        } else {
            ms += (ULong)TimerGetMilliseconds();
            while (ms >= (ULong)TimerGetMilliseconds())
                SystemIdle();
        }
#else
        ms += (ULong)TimerGetMilliseconds();
        while (ms >= (ULong)TimerGetMilliseconds())
            SystemIdle();
#endif
    }
}

// FUNCTION: EVNOVA 0x004d3457
#line 855
AT_FUNC void SystemSetIdleProc(PlatformCallback fn)
{
    int32_t err = 0;
#if NOVA_VER <= 10000
    ULong unread = 0;
#endif
    ULong i;
#if TARGET_CPU_68K
    int32_t a5 = SetCurrentA5();
#endif
#line 862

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
#if TARGET_CPU_68K
    SetA5(a5);
#endif
    return;
}

// FUNCTION: EVNOVA 0x004d34a0
#line 890
AT_FUNC void SystemSetQuitProc(PlatformCallback fn)
{
    int32_t err = 0;
#if NOVA_VER <= 10000
    ULong unread = 0;
#endif
    ULong i;
#if TARGET_CPU_68K
    int32_t a5 = SetCurrentA5();
#endif
#line 897

    ASSERT(fn != 0);


    ASSERT_STATE(gPlatformOpen);

    ASSERT(gSystemQuitCount != kCallbackSlots);

    THROW_IF(gSystemQuitCount == kCallbackSlots, kATErrBadParameter);
    for (i = 0; i < gSystemQuitCount; i++) {
        if (gSystemQuitProcs[i] == fn)
            break;
    }
    /* BUG: Windows does not enter fn, so it never calls a quit procedure */
#if TARGET_OS_MAC
    if (i == gSystemQuitCount) {
#line 915
        THROW_ERR(_MacOSInstallPatches());
        gSystemQuitProcs[gSystemQuitCount++] = fn;
    }
#endif
done:
#if TARGET_CPU_68K
    SetA5(a5);
#endif
    return;
}

// FUNCTION: EVNOVA 0x004d34cf
#line 932
static void _SystemQuitCallback(void)
{
    static unsigned char recurse = 0; /* 0x00865050 */
#if NOVA_VER <= 10000
    ULong unread = 0;
#endif
    int32_t err = 0;
    PlatformCallback fn;
#if TARGET_CPU_68K
    int32_t a5 = (int32_t)LMGetCurrentA5(); /* BUG: SetCurrentA5() is meant */
#endif
#line 940

#if TARGET_API_MAC_CARBON && NOVA_VER > 10008
    if (!recurse && (gAtExitCalled || !SystemMacOSXOrLater())) {
#else
    if (!recurse) {
#endif
        recurse = 1;
        gInterruptCount = 0;
        if (SystemCheckCallback()) {
            TRACE_MSG("Exiting from inside an interrupt callback");
            while (SystemCheckCallback())
                SystemLeaveCallback(1);
        }
        if (_AtomicCheckCritical()) {
#line 953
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
#if TARGET_API_MAC_CARBON
#line 967
        if (gMacOSXOrLater && gInterruptIndex != -1) {
            TRACE_ERR(MPDeallocateTaskStorageIndex(gInterruptIndex));
            gInterruptIndex = -1;
        }
        if (gMacOSXOrLater && gMPCritical != 0) {
            TRACE_ERR(MyDeleteCriticalRegion(gMPCritical));
            gMPCritical = 0;
        }
#endif
#if TARGET_OS_MAC
        _MacOSRemovePatches();
#else
        if (gInterruptIndex != TLS_OUT_OF_INDEXES) {
            TlsFree(gInterruptIndex);
            gInterruptIndex = TLS_OUT_OF_INDEXES;
        }
        if (gCriticalSectionReady) {
            gCriticalSectionReady = 0;
            DeleteCriticalSection(&gWinCritical);
        }
        gClockTimerOpen = 0;
#endif
        recurse = 0;
    }
#if TARGET_CPU_68K
    SetA5(a5);
#endif
}

/* `lock': also keeps the other threads out until SystemLeaveCallback */
#line 1028
AT_FUNC void SystemEnterCallback(unsigned char lock)
{
#if !TARGET_OS_MAC || TARGET_API_MAC_CARBON
    int32_t err;
    ULong depth;

    err = 0;
#endif
#if TARGET_API_MAC_CARBON
    if (gMacOSXOrLater) {
#line 1036
        ASSERT_STATE(gInterruptIndex != -1);
#if NOVA_VER > 10006
        if (gInterruptIndex != -1) {
            depth = MPGetTaskStorageValue(gInterruptIndex);
            TRACE_ERR(MPSetTaskStorageValue(gInterruptIndex, depth + 1));
        }
        if (lock && gMPCritical != 0)
#else
        depth = MPGetTaskStorageValue(gInterruptIndex);
#line 1041
        TRACE_ERR(MPSetTaskStorageValue(gInterruptIndex, depth + 1));

        if (lock)
#endif
            TRACE_ERR(MyEnterCriticalRegion(gMPCritical, kDurationForever));
    } else {
        if (gInterruptCount == 0)
            SLEnterInterrupt();
        AtomicIncrement((int32_t *)&gInterruptCount, 1);
    }
#elif TARGET_OS_MAC
    if (gInterruptCount == 0)
        SLEnterInterrupt();
    AtomicIncrement((int32_t *)&gInterruptCount, 1);
#else
    ASSERT_STATE(gInterruptIndex != TLS_OUT_OF_INDEXES);
#if NOVA_VER > 10006
    if (gInterruptIndex != TLS_OUT_OF_INDEXES) {
        depth = (ULong)TlsGetValue(gInterruptIndex);
        TRACE_IF_TEXT(TlsSetValue(gInterruptIndex, (void *)(depth + 1)) == 0, GetLastError(), 0);
    }
    if (lock && gCriticalSectionReady)
#else
    depth = (ULong)TlsGetValue(gInterruptIndex);
    TRACE_IF_TEXT(TlsSetValue(gInterruptIndex, (void *)(depth + 1)) == 0, GetLastError(), 0);
    if (lock)
#endif
        EnterCriticalSection(&gWinCritical);
#endif
}

// FUNCTION: EVNOVA 0x004d3589
#line 1075
AT_FUNC void SystemLeaveCallback(unsigned char lock)
{
    int32_t err;
    ULong depth;

    err = 0;
    depth = 0;
#if TARGET_API_MAC_CARBON
    if (gMacOSXOrLater) {
#line 1085
        ASSERT_STATE(gInterruptIndex != -1);

        ASSERT_STATE(MPGetTaskStorageValue(gInterruptIndex) != 0);
#if NOVA_VER > 10006
        if (lock && gMPCritical != 0)
            TRACE_ERR(MyExitCriticalRegion(gMPCritical));
        if (gInterruptIndex != -1 && (depth = MPGetTaskStorageValue(gInterruptIndex)) != 0)
#else
#line 1089
        if (lock)
            TRACE_ERR(MyExitCriticalRegion(gMPCritical));
        if ((depth = MPGetTaskStorageValue(gInterruptIndex)) != 0)
#endif
#line 1095
            TRACE_ERR(MPSetTaskStorageValue(gInterruptIndex, depth - 1));
    } else {





        ASSERT_STATE(gInterruptCount != 0);
        if (gInterruptCount != 0)
            AtomicIncrement((int32_t *)&gInterruptCount, -1);
        if (gInterruptCount == 0)
            SLLeaveInterrupt();
    }
#elif TARGET_OS_MAC
    ASSERT_STATE(gInterruptCount != 0);
    if (gInterruptCount != 0)
        AtomicIncrement((int32_t *)&gInterruptCount, -1);
    if (gInterruptCount == 0)
        SLLeaveInterrupt();
#else
    ASSERT_STATE(gInterruptIndex != TLS_OUT_OF_INDEXES);
    ASSERT_STATE(TlsGetValue(gInterruptIndex) != 0);
#if NOVA_VER > 10006
    if (lock && gCriticalSectionReady)
        LeaveCriticalSection(&gWinCritical);
    if (gInterruptIndex != TLS_OUT_OF_INDEXES && (depth = (ULong)TlsGetValue(gInterruptIndex)) != 0)
#else
    if (lock)
        LeaveCriticalSection(&gWinCritical);
    if ((depth = (ULong)TlsGetValue(gInterruptIndex)) != 0)
#endif
        TRACE_IF_TEXT(TlsSetValue(gInterruptIndex, (void *)(depth - 1)) == 0, GetLastError(), 0);
#endif
}

/* whether this thread is inside a callback */
// FUNCTION: EVNOVA 0x004d35ea
AT_FUNC unsigned char SystemCheckCallback(void)
{
    int32_t err;
    unsigned char result;

    err = 0;
    result = 0;
#if TARGET_API_MAC_CARBON
    if (gMacOSXOrLater)
#if NOVA_VER > 10006
        result = AsByte(gInterruptIndex != -1 && MPGetTaskStorageValue(gInterruptIndex) != 0);
#else
        result = AsByte(MPGetTaskStorageValue(gInterruptIndex) != 0);
#endif
    else
#endif
#if TARGET_OS_MAC
        result = AsByte(gInterruptCount);
#elif NOVA_VER > 10006
    result = AsByte(gInterruptIndex != TLS_OUT_OF_INDEXES && TlsGetValue(gInterruptIndex) != 0);
#else
    result = AsByte(TlsGetValue(gInterruptIndex) != 0);
#endif
    return result;
}

#if TARGET_OS_MAC

#line 1165
unsigned char SystemMacOSXOrLater(void)
{
    int32_t err;
    unsigned char result;
    int32_t response;

    err = 0;
    result = 0;
    if (gPlatformOpen)
        result = gMacOSXOrLater;
#if TARGET_API_MAC_CARBON
    else {
        THROW_ERR_AS(Gestalt(gestaltSystemVersion, &response), kATErrUnexpected);
        if (response >= kSystemTen)
            result = 1;
    }
done:
#endif
    return result;
}

#if TARGET_API_MAC_CARBON && NOVA_VER <= 10006
#line 1204
int32_t _MacOSInstallPatches(void)
{
    static unsigned char installed = 0;
    int32_t err;
    void *glue;
    TrapPatch *patch;
    void *routine;

    err = 0;
    glue = 0;
    patch = 0;
    routine = 0;
    if (gMacOSXOrLater && !installed) {
        THROW_IF((glue = _MacOSCreateMachOWrapper(_SystemQuitCallback)) == 0, kATErrNoMemory);

        THROW_IF_AS(gAtExit(glue) != 0, *gErrno, kATErrNoMemory);
        glue = 0;

        THROW_ERR(_SystemSignalSetup());
        installed = 1;
    }





    if (!gMacOSXOrLater && sPatchA == 0) {
        THROW_IF((patch = MemoryAllocate(sizeof(TrapPatch))) == 0, kATErrNoMemory);


        THROW_IF((routine = gNewRoutineDescriptor(_SystemQuitCallback, kCStackBased, kPowerPCISA)) == 0, kATErrNoMemory);
        MemoryCopy(patch, &sTrapPatch, sizeof(TrapPatch));
        patch->routine = routine;
        patch->oldTrap = gNGetTrapAddress(kTrapExitToShell, ToolTrap);
        gNSetTrapAddress(patch, kTrapExitToShell, ToolTrap);
        sPatchA = patch;
        routine = 0;
        patch = 0;
    }
done:
    if (patch != 0)
        MemoryDeallocate(patch);
    if (routine != 0)
        MemoryDeallocate(routine);
    return err;
}

void _MacOSRemovePatches(void)
{
}
#endif

#if TARGET_API_MAC_CARBON || NOVA_VER > 10006 && !TARGET_CPU_68K
#line 1380
void *_MacOSLoadCFMSymbol(const char *library, const char *name)
{
    int32_t err;
    Ptr address;
    Ptr main;
    CFragConnectionID connection;
    CFragSymbolClass symClass;
    Str255 fragment;
    Str255 symbol;
    Str255 error;

    err = 0;
    address = 0;
    main = 0;
    ASSERT(library != 0);
    ASSERT(name != 0);
    ASSERT(library[0] != 0);
    ASSERT(name[0] != 0);
    C2PStringCopy(fragment, library);
    C2PStringCopy(symbol, name);




    if ((err = GetSharedLibrary(fragment, kPowerPCCFragArch, kLoadCFrag, &connection, &main, error)) != 0) {



        TRACE_TEXT(err, StringFormatSafe((char *)error, sizeof(error), "Unable to load shared library %s", library));
        address = 0;
    } else if ((err = FindSymbol(connection, symbol, &address, &symClass)) != 0) {





        TRACE_TEXT(err, StringFormatSafe((char *)error, sizeof(error), "Unable to load symbol '%#s' from shared library '%#s'",
                   library, name)); /* BUG: name, library is meant, and %s */
        address = 0;
    }
    return address;
}
#endif


#if TARGET_API_MAC_CARBON

#line 1429
void *_MacOSLoadMachOSymbol(CFStringRef bundleName, CFStringRef symbolName)
{
    static unsigned char folderValid = 0;
    static FSRef folderRef;
    int32_t err;
    CFBundleRef bundle;
    CFURLRef url;
    CFURLRef base;
    void *symbol;

    err = 0;
    bundle = 0;
    url = 0;
    base = 0;
    symbol = 0;
    if (!folderValid) {
        THROW_ERR(FSFindFolder(kOnAppropriateDisk, kFrameworksFolderType, kCreateFolder, &folderRef));
        folderValid = 1;
    }



    THROW_IF((base = CFURLCreateFromFSRef(0, &folderRef)) == 0, coreFoundationUnknownErr);


    THROW_IF((url = CFURLCreateCopyAppendingPathComponent(0, base, bundleName, false)) == 0, coreFoundationUnknownErr);


    THROW_IF((bundle = CFBundleCreate(0, url)) == 0, coreFoundationUnknownErr);

    THROW_IF(!CFBundleLoadExecutable(bundle), coreFoundationUnknownErr);

    THROW_IF((symbol = CFBundleGetFunctionPointerForName(bundle, symbolName)) == 0, cfragNoSymbolErr);
done:
    if (CFRelease != 0) {
        if (base != 0)
            CFRelease(base);
        if (url != 0)
            CFRelease(url);
        if (err != 0 && bundle != 0)
            CFRelease(bundle);
    }
    return symbol;
}

/* calls through a CFM function's transition vector */
static ULong sCFMGlue[6] = {
    0x3d800000, /* lis   r12, hi(function) */
    0x618c0000, /* ori   r12, r12, lo(function) */
    0x800c0000, /* lwz   r0, 0(r12) */
    0x804c0004, /* lwz   r2, 4(r12) */
    0x7c0903a6, /* mtctr r0 */
    0x4e800420  /* bctr */
};

void *_MacOSCreateMachOWrapper(void *function)
{
    ULong *glue;

    glue = MemoryAllocate(sizeof(sCFMGlue));
    if (glue != 0) {
        glue[0] = sCFMGlue[0] | ((ULong)function >> 16);
        glue[1] = sCFMGlue[1] | ((ULong)function & 0xffff);
        glue[2] = sCFMGlue[2];
        glue[3] = sCFMGlue[3];
        glue[4] = sCFMGlue[4];
        glue[5] = sCFMGlue[5];
        MakeDataExecutable(glue, sizeof(sCFMGlue));
    }
    return glue;
}
#endif

#if !TARGET_API_MAC_CARBON || NOVA_VER > 10006
int32_t _MacOSInstallPatches(void)
{
#if TARGET_API_MAC_CARBON && NOVA_VER <= 10008
    static unsigned char installed = 0;
#endif
    int32_t err;
#if TARGET_API_MAC_CARBON
    void *glue;
#endif
    TrapPatch *patch;
    void *routine;

    err = 0;
#if TARGET_API_MAC_CARBON
    glue = 0;
#endif
    patch = 0;
    routine = 0;
#if TARGET_API_MAC_CARBON && NOVA_VER <= 10008
    if (gMacOSXOrLater && !installed) {
        THROW_IF((glue = _MacOSCreateMachOWrapper(_SystemQuitCallback)) == 0, kATErrNoMemory);
        THROW_IF_AS(gAtExit(glue) != 0, *gErrno, kATErrNoMemory);
        glue = 0;
        THROW_ERR(_SystemSignalSetup());
        installed = 1;
    }
#elif TARGET_API_MAC_CARBON
    if (gMacOSXOrLater) {
        if (!gAtExitCalled) {
            THROW_IF((glue = _MacOSCreateMachOWrapper(_SystemQuitCallback)) == 0, kATErrNoMemory);
            THROW_IF_AS(gAtExit(glue) != 0, *gErrno, kATErrNoMemory);
            glue = 0;
            gAtExitCalled = 1;
        }
        if (!gSignalCalled) {
            THROW_ERR(_SystemSignalSetup());
            gSignalCalled = 1;
        }
    }
#endif
    if (!gMacOSXOrLater && sPatchA == 0) {
        THROW_IF((patch = MemoryAllocate(sizeof(TrapPatch))) == 0, kATErrNoMemory);
        THROW_IF((routine = NewRoutineDescriptor((ProcPtr)_SystemQuitCallback, kCStackBased, kPowerPCISA)) == 0, kATErrNoMemory);
        MemoryCopy(patch, &sTrapPatch, sizeof(TrapPatch));
        patch->routine = routine;
        patch->oldTrap = NGetTrapAddress(kTrapExitToShell, ToolTrap);
        NSetTrapAddress((UniversalProcPtr)patch, kTrapExitToShell, ToolTrap);
        sPatchA = patch;
        routine = 0;
        patch = 0;
    }
#if NOVA_VER <= 10006
    if (sPatchB == 0) {
#else
    if (!gMacOSXOrLater && sPatchB == 0) {
#endif
        THROW_IF((patch = MemoryAllocate(sizeof(TrapPatch))) == 0, kATErrNoMemory);
        THROW_IF((routine = NewRoutineDescriptor((ProcPtr)_SystemIdleTick, kCStackBased, kPowerPCISA)) == 0, kATErrNoMemory);
        MemoryCopy(patch, &sTrapPatch, sizeof(TrapPatch));
        patch->routine = routine;
        patch->oldTrap = NGetTrapAddress(kTrapSystemEvent, ToolTrap);
        NSetTrapAddress((UniversalProcPtr)patch, kTrapSystemEvent, ToolTrap);
        sPatchB = patch;
        routine = 0;
        patch = 0;
    }
#if TARGET_API_MAC_CARBON
    if (gMacOSXOrLater && gIdleTimerRef == 0) {
        if (gIdleTimerUPP == 0)
            THROW_IF((gIdleTimerUPP = NewEventLoopTimerUPP(_MacOSEventLoopTimer)) == 0, kATErrNoMemory);
        THROW_ERR_AS(InstallEventLoopTimer(GetMainEventLoop(), kIdleTimerSeconds, kIdleTimerSeconds,
                                           gIdleTimerUPP, 0, &gIdleTimerRef), kATErrUnexpected);
    }
#endif
done:
    if (patch != 0)
        MemoryDeallocate(patch);
    if (routine != 0)
        MemoryDeallocate(routine);
    return err;
}

void _MacOSRemovePatches(void)
{
#if TARGET_API_MAC_CARBON
    if (gIdleTimerRef != 0) {
        RemoveEventLoopTimer(gIdleTimerRef);
        gIdleTimerRef = 0;
    }
    if (gIdleTimerUPP != 0) {
        DisposeEventLoopTimerUPP(gIdleTimerUPP);
        gIdleTimerUPP = 0;
    }
#if NOVA_VER > 10008
    gAtExitCalled = 0;
#endif
#else
    if (sPatchA != 0) {
        sPatchA->routine = 0;
        sPatchA = 0;
    }
    if (sPatchB != 0) {
        sPatchB->routine = 0;
        sPatchB = 0;
    }
#endif
}
#endif

void _SystemIdleTick(void)
{
#if TARGET_CPU_68K
    int32_t a5 = SetCurrentA5();
#endif

    if (TickCount() - gLastIdle >= kIdleTicks) {
        gIdlePatch = 1;
        SystemIdle();
        gIdlePatch = 0;
    }
#if TARGET_CPU_68K
    SetA5(a5);
#endif
}

#if TARGET_API_MAC_CARBON

pascal void _MacOSEventLoopTimer(EventLoopTimerRef timer, void *ref)
{
    if (TickCount() - gLastIdle >= kIdleTicks) {
        gIdlePatch = 1;
        SystemIdle();
        gIdlePatch = 0;
    }
}

#elif NOVA_VER <= 10006 && !TARGET_CPU_68K

void *_MacOSLoadCFMSymbol(const char *library, const char *name)
{
    int32_t err;
    Ptr address;
    Ptr main;
    CFragConnectionID connection;
    CFragSymbolClass symClass;
    Str255 fragment;
    Str255 symbol;
    Str255 error;

    err = 0;
    address = 0;
    main = 0;
    ASSERT(library != 0);
    ASSERT(name != 0);
    ASSERT(library[0] != 0);
    ASSERT(name[0] != 0);
    C2PStringCopy(fragment, library);
    C2PStringCopy(symbol, name);
    if ((err = GetSharedLibrary(fragment, kPowerPCCFragArch, kLoadCFrag, &connection, &main, error)) != 0) {
        TRACE_TEXT(err, StringFormatSafe((char *)error, sizeof(error), "Unable to load shared library %s",
                                         library));
        address = 0;
    } else if ((err = FindSymbol(connection, symbol, &address, &symClass)) != 0) {
        TRACE_TEXT(err,
                   StringFormatSafe((char *)error, sizeof(error), "Unable to load symbol '%#s' from shared library '%#s'",
                   library, name)); /* BUG: name, library is meant, and %s */
        address = 0;
    }
    return address;
}

#endif

void SLDisable(void)
{
}

void SLEnable(void)
{
}

void SLEnterInterrupt(void)
{
}

void SLLeaveInterrupt(void)
{
}

#if TARGET_API_MAC_CARBON

/* Mac OS X's signals; MSL's <signal.h> has other numbers */
enum {
    SIGHUP = 1, SIGINT, SIGQUIT, SIGILL, SIGTRAP, SIGABRT, SIGEMT, SIGFPE, SIGKILL, SIGBUS, SIGSEGV,
    SIGSYS, SIGPIPE, SIGALRM, SIGTERM, SIGURG, SIGSTOP, SIGTSTP, SIGCONT, SIGCHLD, SIGTTIN, SIGTTOU,
    SIGIO, SIGXCPU, SIGXFSZ, SIGVTALRM, SIGPROF, SIGWINCH, SIGINFO, SIGUSR1, SIGUSR2
};

#define SIGNAL_NAME(sig) { sig, #sig }

#line 1871
void SystemSignalHandle(int32_t sig)
{
#if NOVA_VER > 10000
    static struct {
        int32_t number;
        const char *name;
    } table[] = {
        SIGNAL_NAME(SIGHUP), SIGNAL_NAME(SIGINT), SIGNAL_NAME(SIGQUIT), SIGNAL_NAME(SIGILL),
        SIGNAL_NAME(SIGTRAP), SIGNAL_NAME(SIGABRT), SIGNAL_NAME(SIGEMT), SIGNAL_NAME(SIGFPE),
        SIGNAL_NAME(SIGKILL), SIGNAL_NAME(SIGBUS), SIGNAL_NAME(SIGSEGV), SIGNAL_NAME(SIGSYS),
        SIGNAL_NAME(SIGPIPE), SIGNAL_NAME(SIGALRM), SIGNAL_NAME(SIGTERM), SIGNAL_NAME(SIGURG),
        SIGNAL_NAME(SIGSTOP), SIGNAL_NAME(SIGTSTP), SIGNAL_NAME(SIGCONT), SIGNAL_NAME(SIGCHLD),
        SIGNAL_NAME(SIGTTIN), SIGNAL_NAME(SIGTTOU), SIGNAL_NAME(SIGIO), SIGNAL_NAME(SIGXCPU),
        SIGNAL_NAME(SIGXFSZ), SIGNAL_NAME(SIGVTALRM), SIGNAL_NAME(SIGPROF), SIGNAL_NAME(SIGWINCH),
        SIGNAL_NAME(SIGINFO), SIGNAL_NAME(SIGINFO), SIGNAL_NAME(SIGINFO), /* three times */
        SIGNAL_NAME(SIGUSR1), SIGNAL_NAME(SIGUSR2)
    };
    const char *name; /* for the reports, whose later text is unknown */
    ULong i;
#endif
    char message[256];
    int32_t err;
    int32_t saved;

    err = 0;
    saved = *gErrno;
    ASSERT_STATE(gMacOSXOrLater);
#if NOVA_VER > 10000
    for (i = 0; i < sizeof(table) / sizeof(table[0]); i++) {
        if (table[i].number == sig)
            name = table[i].name;
    }
#endif
    SystemEnterCallback(1);
    switch (sig) {
    case SIGHUP:
#line 1905
        TRACE_MSG("Received SIGHUP - application quitting");
        gExit(0);
        break;


    case SIGINT:
        TRACE_MSG("Received SIGINT - application quitting");
        gExit(0);
        break;
    case SIGILL:
#if NOVA_VER > 10000
    case SIGABRT:
#endif
    case SIGBUS:
    case SIGSEGV:
#line 1943
        TRACE_MSG(StringFormatSafe(message, sizeof(message), "Unexpected system signal %i, quitting", sig));
        gExit(-1);
        break;
    default:
#line 1953
        TRACE_MSG(StringFormatSafe(message, sizeof(message), "Unexpected system signal %i, ignoring", sig));
        break;
    }
    *gErrno = saved;
    SystemLeaveCallback(1);
}

#line 1992
static int32_t _SystemSignalSetup(void)
{
    int32_t err;
    ULong sig;
    void *glue;

    err = 0;
    glue = 0;
    THROW_IF((glue = _MacOSCreateMachOWrapper(SystemSignalHandle)) == 0, kATErrNoMemory);
    for (sig = SIGHUP; sig <= SIGUSR2; sig++) {
        if (sig == SIGHUP || sig == SIGINT || sig == SIGILL || sig == SIGBUS || sig == SIGSEGV)
            gSignal(sig, glue);
    }
done:
    return err;
}

#endif

#else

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
    if (record->ExceptionCode != STATUS_CONTROL_C_EXIT || result != EXCEPTION_CONTINUE_EXECUTION) /* BUG: info is an EXCEPTION_POINTERS, whose first word is the record's address */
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

#endif
