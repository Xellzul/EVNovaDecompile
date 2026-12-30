// COMPILE: -opt level=2,intrinsics,space -enum min -align 8 -Cpp_exceptions off
// COMPILER: mwccsym2 2.4.7 build 335 + MSL 2001
// COMPILE-WHY: AmbrosiaTools' line
/* clocks and timers */

#include "burgertypes.h"
#include "burger.h"
#include "ambrosia.h"
#include "burgerplat.h"
#if TARGET_OS_MAC
#if TARGET_API_MAC_CARBON
#include <DriverServices.h>
#endif
#include "../mac/at/atplatmac.h"
#else
#include "win32.h"
#endif
#include "atplatform.h"

#if TARGET_OS_MAC
#define kTicksPerSecond 60

#if TARGET_API_MAC_CARBON
#define TICK_COUNT()    TickCount()
#else
#define TICK_COUNT()    *(int32_t *)0x16a /* LowMem.h's Ticks */
#endif

/* the low 24 bits of a MachineLocation's gmtDelta are the offset, the top byte is dlsDelta */
#define kGmtDeltaMask   0xffffffUL
#define kGmtDeltaSign   0x800000

static ULongLong _MacOSGetMicroseconds(void);
static ULongLong _MacOSGetMilliseconds(void);
#else
#define kDriftWindowMs   500
#define kNoRequest       -1
#define kMicrosPerMilli  1000
#define kLongestPeriodMs (kSecondsPerDay * kMillisPerSecond)
#define kZoneNameSize    256

int32_t TimerDispose(void *ref);
DWORD __stdcall _TimerThread(void *ref);

static unsigned char gTimerReady = 0;           /* 0x00865618 */
static long long gTimerFrequency = 0;           /* 0x00865620 */
static int32_t gTimerCorrection = 0;            /* 0x00865628 ms */
static ULongLong gTimerLastMs = 0;              /* 0x00865630 */
static ULong gTimerLastTick = 0;                /* 0x00865638 */
static PlatformTimer **gTimerList = 0;          /* 0x0086563c */
static ULong gTimerCount = 0;                   /* 0x00865640 */
static unsigned char gTimerInProc = 0;          /* 0x00865644 */

unsigned char gClockTimerOpen;                  /* 0x00870e04 */
/* its proc primes it again every 4 s */
PlatformTimer gClockTimer;                      /* 0x0086d8b0 */
#endif


#define kLastYear 2100


static short gDaysBeforeMonth[13] = {
    0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334, 365
};

/* since 1970; every fourth year is a leap year, 2100 too */
#line 61
ULong TimerDate2Seconds(ULong year, ULong month, ULong day, ULong hour, ULong minute, ULong second)
{
    int32_t err;
    ULong seconds;

    err = 0;
    seconds = 0;
    ASSERT(year >= kEpochYear);
    ASSERT(year <= kLastYear);
    ASSERT(month > 0 && month <= 12);
    ASSERT(day > 0 && day <= 31);
    /* BUG: it asks the month after, and December has none */
    ASSERT(gDaysBeforeMonth[month - 1] + day <= gDaysBeforeMonth[month + 1] + (year % 4 == 0 && month > kFebruary ? 1 : 0));
    ASSERT(hour < 24);
    ASSERT(minute < 60);
    ASSERT(second < 60);
    seconds = ((year - kEpochYear) * kDaysPerYear + (year - (kEpochYear - 1)) / 4
               + (year % 4 == 0 && month > kFebruary ? 1 : 0)
               + gDaysBeforeMonth[month - 1] + day - 1) * kSecondsPerDay;
    seconds += hour * 60 * 60 + minute * 60 + second;
    return seconds;
}

void TimerSeconds2Date(ULong seconds, ULong *year, ULong *month, ULong *day, ULong *hour, ULong *minute,
                       ULong *second)
{
    int32_t err;
    ULong length;
    ULong m;
    unsigned char leap = 0;
    ULong y;
    ULong days;

    err = 0;
    if (year != 0)
        *year = 0;
    if (month != 0)
        *month = 0;
    if (day != 0)
        *day = 0;
    if (hour != 0)
        *hour = 0;
    if (minute != 0)
        *minute = 0;
    if (second != 0)
        *second = 0;
    y = kEpochYear;
    length = kDaysPerYear * kSecondsPerDay;
    while (seconds >= length) {
        seconds -= length;
        y++;
        length = y % 4 != 0 ? kDaysPerYear * kSecondsPerDay : (kDaysPerYear + 1) * kSecondsPerDay;
    }
    if (year != 0)
        *year = y;
    if (y % 4 == 0)
        leap = 1;
    days = seconds / kSecondsPerDay;
    /* BUG: takes 29 February for March, and its day goes below 0 */
    for (m = 0; m < 12 && days >= gDaysBeforeMonth[m] + (leap && m > kFebruary); m++)
        ;
    ASSERT_STATE(m >= 1 && m <= 12); /* stand-in: the condition alone */
    seconds -= (gDaysBeforeMonth[m - 1] + (leap && m > kFebruary)) * kSecondsPerDay;
    if (month != 0)
        *month = m;
    days = seconds / kSecondsPerDay;
    seconds -= days * kSecondsPerDay;
    if (day != 0)
        *day = days + 1;
    if (hour != 0)
        *hour = seconds / kSecondsPerHour;
    if (minute != 0)
        *minute = seconds / kSecondsPerMinute % 60;
    if (second != 0)
        *second = seconds % kSecondsPerMinute;
}

#if NOVA_VER > 10006
// FUNCTION: EVNOVA 0x004d3961
AT_FUNC int32_t TimerGetSeconds(void)
{
    return TimerGetLocalSeconds();
}

/* since 1970; on Windows every fourth year is a leap year, 2100 too */
// FUNCTION: EVNOVA 0x004d3967
ULong TimerGetUTCSeconds(void)
{
#if TARGET_API_MAC_CARBON
    UTCDateTime now;

    GetUTCDateTime(&now, kUTCDefaultOptions);
    return now.lowSeconds - kSecondsTo1970;
#elif TARGET_OS_MAC
    ULong seconds;

    seconds = 0;
    ReadDateTime(&seconds);
    seconds -= kSecondsTo1970;
    /* BUG: the offset is to be added */
    seconds -= TimerGetUTCOffset(0);
    return seconds;
#else
    static short daysInMonth[12] = {
        31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
    };
    int32_t err;
    ULong seconds;
    int32_t year;
    int32_t days;
    int32_t i;
    SYSTEMTIME st;

    err = 0;
    seconds = 0;
    GetSystemTime(&st);
    year = st.wYear - kEpochYear;
    days = year * kDaysPerYear + (year + 1 + (st.wMonth > kFebruary ? 1 : 0)) / 4;
    for (i = 1; i < st.wMonth; i++)
        days += daysInMonth[i - 1];
    days += st.wDay - 1;
    seconds = ((days * 24 + st.wHour) * 60 + st.wMinute) * 60 + st.wSecond;
    return seconds;
#endif
}
#endif

#if NOVA_VER <= 10006
// WIN106: 0x004e058a
AT_FUNC int32_t TimerGetSeconds(void)
#else
// FUNCTION: EVNOVA 0x004d39f6
ULong TimerGetLocalSeconds(void)
#endif
{
#if TARGET_API_MAC_CARBON && NOVA_VER > 10006
    LocalDateTime now;

    GetLocalDateTime(&now, kUTCDefaultOptions);
    return now.lowSeconds - kSecondsTo1970;
#elif TARGET_OS_MAC
    int32_t err;
    ULong seconds;

    err = 0;
    seconds = 0;
    ReadDateTime(&seconds);
    seconds -= kSecondsTo1970;
    return seconds;
#else
    static short daysInMonth[12] = {
        31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
    };
    int32_t err;
    ULong seconds;
    int32_t year;
    int32_t days;
    int32_t i;
    SYSTEMTIME st;

    err = 0;
    seconds = 0;
    GetLocalTime(&st);
    year = st.wYear - kEpochYear;
    days = year * kDaysPerYear + (year + 1 + (st.wMonth > kFebruary ? 1 : 0)) / 4;
    for (i = 1; i < st.wMonth; i++)
        days += daysInMonth[i - 1];
    days += st.wDay - 1;
    seconds = ((days * 24 + st.wHour) * 60 + st.wMinute) * 60 + st.wSecond;
    return seconds;
#endif
}

#if !TARGET_OS_MAC || NOVA_VER > 10001
/* since the library was opened */
// FUNCTION: EVNOVA 0x004d3a85
uint32_t TimerGetElapsedSeconds(void)
{
    int32_t err;
    double seconds;

    err = 0;
    ASSERT_STATE(gPlatformOpen);
    seconds = TimerGetMilliseconds() - gPlatformTime;
    seconds /= kMillisPerSecond;
    return seconds;
}
#endif

/* makes UTC of the local time, in seconds on the Mac, in minutes on Windows, which also names the zone */
int32_t TimerGetUTCOffset(char *name)
{
    int32_t err;
    int32_t offset;
#if TARGET_API_MAC_CARBON
    UTCDateTime utc;
    LocalDateTime local;
#elif TARGET_OS_MAC
    MachineLocation where;
#else
    TIME_ZONE_INFORMATION zone;
#endif

    err = 0;
    offset = 0;
    if (name != 0)
        *name = 0;
#if TARGET_API_MAC_CARBON
    TRACE_ERR(GetUTCDateTime(&utc, kUTCDefaultOptions));
    TRACE_ERR(GetLocalDateTime(&local, kUTCDefaultOptions));
    if (err == 0)
        offset = utc.lowSeconds - local.lowSeconds;
#elif TARGET_OS_MAC
    ReadLocation(&where);
    offset = where.u.gmtDelta & kGmtDeltaMask;
    if ((offset & kGmtDeltaSign) != 0)
        offset |= ~kGmtDeltaMask;
    offset = -offset;
#else
    switch (GetTimeZoneInformation(&zone)) {
    case TIME_ZONE_ID_UNKNOWN:
        TRACE_TEXT(GetLastError(), 0);
        if (name != 0)
            *name = 0;
        break;
    case TIME_ZONE_ID_STANDARD:
        offset = zone.StandardBias + zone.Bias;
        if (name != 0)
            TRACE_IF_TEXT(WideCharToMultiByte(CP_ACP, 0, zone.StandardName, -1, name, kZoneNameSize,
                                              0, 0) == 0, GetLastError(), 0);
        break;
    case TIME_ZONE_ID_DAYLIGHT:
        offset = zone.DaylightBias + zone.Bias;
        if (name != 0)
            TRACE_IF_TEXT(WideCharToMultiByte(CP_ACP, 0, zone.DaylightName, -1, name, kZoneNameSize,
                                              0, 0) == 0, GetLastError(), 0);
        break;
    }
#endif
    return offset;
}

/* sixty a second on the Mac, a thousand on Windows; since the system started */
// FUNCTION: EVNOVA 0x004d3ae6
#line 292
AT_FUNC ULong TimerGetTicks(void)
{
    int32_t err;
    ULong ticks;

    err = 0;
    ticks = 0;
    ASSERT_STATE(gPlatformOpen);
#if TARGET_OS_MAC
    ticks = TickCount();
#else
    ticks = GetTickCount();
#endif
    return ticks;
}

// FUNCTION: EVNOVA 0x004d3af5
#line 317
AT_FUNC ULong TimerGetTickRate(void)
{
    int32_t err;
    ULong rate;

    err = 0;
    rate = 0;
    ASSERT_STATE(gPlatformOpen);
#if TARGET_OS_MAC
    rate = kTicksPerSecond;
#else
    rate = kMillisPerSecond;
#endif
    return rate;
}

#if !TARGET_OS_MAC
static inline int32_t MillisSince(int32_t now)
{
    return now - gTimerLastMs;
}
#endif

// FUNCTION: EVNOVA 0x004d3b08
#line 334
ULongLong TimerGetMicroseconds(void)
{
    int32_t err;
    ULongLong now;
#if !TARGET_OS_MAC
    LARGE_INTEGER counter;
    LARGE_INTEGER freq;
    ULongLong millis;
    ULong tick;
    int32_t elapsed;
    int32_t drift;
#endif

    err = 0;
    now = 0;
    ASSERT_STATE(gPlatformOpen);
#if TARGET_OS_MAC
    now = _MacOSGetMicroseconds();
#else
    if (gTimerReady == 0) {
        QueryPerformanceFrequency(&freq);
        gTimerFrequency = freq.QuadPart;
        gTimerReady = 1;
        tick = GetTickCount();
        QueryPerformanceCounter(&counter);
        millis = gTimerFrequency == kMillisPerSecond ? counter.QuadPart
                                                     : counter.QuadPart * kMillisPerSecond / gTimerFrequency;
        gTimerLastMs = millis;
        gTimerLastTick = tick;
        gTimerCorrection = 0;
    }

    if (gTimerFrequency) {
        tick = GetTickCount();
        QueryPerformanceCounter(&counter);
        now = gTimerFrequency == kMicrosPerSecond ? counter.QuadPart
                                                  : counter.QuadPart * kMicrosPerSecond / gTimerFrequency;
        millis = gTimerFrequency == kMillisPerSecond ? counter.QuadPart
                                                     : counter.QuadPart * kMillisPerSecond / gTimerFrequency;
        /* BUG: a 32-bit product, so a clock correction over about 35 minutes overflows */
        if (gTimerCorrection != 0) {
            now += gTimerCorrection * kMicrosPerMilli;
            millis += gTimerCorrection;
        }

        elapsed = tick - gTimerLastTick;
        drift = elapsed - MillisSince(millis);
        if (drift < -kDriftWindowMs || drift > kDriftWindowMs) {
            gTimerCorrection += drift;
            now += drift * kMicrosPerMilli;
            millis += drift;
        }

        gTimerLastTick = tick;
        gTimerLastMs = millis;

        if (gClockTimerOpen != 0)
            TimerPrime(&gClockTimer, kClockPeriodMs);
    } else {
        now = (ULongLong)GetTickCount() * kMillisPerSecond;
    }
#endif
    return now;
}

// FUNCTION: EVNOVA 0x004d3dd2
#line 425
ULongLong TimerGetMilliseconds(void)
{
    int32_t err;
    ULongLong now;
#if !TARGET_OS_MAC
    LARGE_INTEGER counter;
    LARGE_INTEGER freq;
    ULong tick;
    int32_t elapsed;
    int32_t drift;
#endif

    err = 0;
    now = 0;
    ASSERT_STATE(gPlatformOpen);
#if TARGET_OS_MAC
    now = _MacOSGetMilliseconds();
#else
    if (gTimerReady == 0) {
        QueryPerformanceFrequency(&freq);
        gTimerFrequency = freq.QuadPart;
        gTimerReady = 1;
        tick = GetTickCount();
        QueryPerformanceCounter(&counter);
        now = gTimerFrequency == kMillisPerSecond ? counter.QuadPart
                                                  : counter.QuadPart * kMillisPerSecond / gTimerFrequency;
        gTimerLastMs = now;
        gTimerLastTick = tick;
        gTimerCorrection = 0;
    }

    if (gTimerFrequency) {
        tick = GetTickCount();
        QueryPerformanceCounter(&counter);
        now = gTimerFrequency == kMillisPerSecond ? counter.QuadPart
                                                  : counter.QuadPart * kMillisPerSecond / gTimerFrequency;
        if (gTimerCorrection != 0)
            now += gTimerCorrection;

        elapsed = tick - gTimerLastTick;
        drift = elapsed - MillisSince(now);
        if (drift < -kDriftWindowMs || drift > kDriftWindowMs) {
            gTimerCorrection += drift;
            now += drift;
        }

        gTimerLastTick = tick;
        gTimerLastMs = now;

        if (gClockTimerOpen != 0)
            TimerPrime(&gClockTimer, kClockPeriodMs);
    } else {
        now = GetTickCount();
    }
#endif
    return now;
}

#if !TARGET_OS_MAC
// FUNCTION: EVNOVA 0x004d3ff5
int32_t TimerCreate(void *ref, void *arg, TimerProc proc)
{
    LockData token;
    PlatformTimer *timer;
    TimerThread *thread;
    int32_t err;
    PlatformTimer **list;
    PlatformTimer **old;
    ULong i;
#if NOVA_VER <= 10006
    ULong threadId;
#endif

    timer = ref;
    err = 0;
    list = 0;
    old = 0;
    ASSERT(ref != 0);
    ASSERT_STATE(gPlatformOpen);
    ASSERT_STATE_TEXT(!SystemCheckCallback(), "Unsafe operation from interrupt time");
    for (i = 0; i < gTimerCount; i++)
        ASSERT_STATE(gTimerList[i] != timer);
    MemoryClear(timer, sizeof(PlatformTimer));
    timer->arg = arg;
    timer->proc = proc;
    THROW_IF((list = MemoryAllocate((gTimerCount + 1) * sizeof(PlatformTimer *))) == 0, kATErrNoMemory);
    AtomicEnterCritical(token);
    MemoryCopy(list, gTimerList, gTimerCount * sizeof(PlatformTimer *));
    list[gTimerCount] = timer;
    gTimerCount++;
    old = gTimerList;
    gTimerList = list;
    AtomicLeaveCritical(token);
    if (old != 0)
        MemoryDeallocate(old);
    thread = 0;

#if NOVA_VER <= 10006
    threadId = 0;
    THROW_IF((timer->thread = thread = MemoryAllocate(sizeof(TimerThread))) == 0, kATErrNoMemory);
    MemoryClear(thread, sizeof(TimerThread));
#else
    THROW_IF((timer->thread = thread = MemoryAllocateClear(sizeof(TimerThread))) == 0, kATErrNoMemory);
#endif
    THROW_IF_AS((thread->mutex = CreateMutexA(0, 1, 0)) == 0, GetLastError(), kATErrNoMemory);
    THROW_IF_AS((thread->event = CreateEventA(0, 0, 0, 0)) == 0, GetLastError(), kATErrNoMemory);
#if NOVA_VER <= 10006
    THROW_IF_AS((thread->thread = CreateThread(0, kThreadStack, _TimerThread, ref, 0,
                                               &threadId)) == 0, GetLastError(), kATErrNoMemory);
#else
    THROW_IF_AS((thread->thread = CreateThread(0, kThreadStack, _TimerThread, ref, 0,
                                               &thread->threadId)) == 0, GetLastError(), kATErrNoMemory);
#endif
    THROW_IF_AS(SetThreadPriority(thread->thread, THREAD_PRIORITY_TIME_CRITICAL) == 0, GetLastError(),
                kATErrUnexpected);
    ReleaseMutex(thread->mutex);
done:
    if (err != 0)
        TimerDispose(ref);
    return err;
}

// FUNCTION: EVNOVA 0x004d415a
int32_t TimerPrime(void *ref, int32_t period)
{
    int32_t err;
    PlatformTimer *timer;
    TimerThread *thread;
    int32_t result;
    int32_t request;
    int32_t elapsed;

    timer = ref;
    err = 0;
    result = 0;
    ASSERT(ref != 0);
    ASSERT(period == kNoRequest || (ULong)period <= kLongestPeriodMs);
    thread = timer->thread;
    ASSERT_STATE(thread != 0);
    WaitForSingleObject(thread->mutex, INFINITE);
    ASSERT_STATE(thread->mutex != 0);
#if NOVA_VER <= 10006
    /* BUG: GetCurrentThread's pseudo handle is never the thread's own */
    if (GetCurrentThread() == thread->thread) {
#else
    if (thread->threadId == GetCurrentThreadId()) {
#endif
        result = thread->request;
        if (period != kNoRequest)
            thread->request = period;
    } else if ((request = thread->request) == 0) {
        if (thread->armed != 0) {
            elapsed = timeGetTime() - thread->armedAt;
            elapsed = thread->period - (elapsed > 0 ? elapsed : 0);
            result = elapsed > 0 ? elapsed : 1;
        }
        if (period != kNoRequest) {
            thread->request = period;
            SetEvent(thread->event);
        }
    } else {
        result = request;
        if (period != kNoRequest) {
            thread->request = period;
            SetEvent(thread->event);
        }
    }
    ReleaseMutex(thread->mutex);
    return result;
}

// FUNCTION: EVNOVA 0x004d41f1
#if NOVA_VER <= 10006
int32_t TimerDispose(void *ref)
{
    LockData token;
    PlatformTimer *timer;
    int32_t err;
    ULong i;
    int32_t result;
    int32_t elapsed;
    TimerThread *thread;

    timer = ref;
    err = 0;
    result = 0;
    ASSERT(ref != 0);
    ASSERT_STATE(gPlatformOpen);
    ASSERT_STATE_TEXT(!SystemCheckCallback(), "Unsafe operation from interrupt time");
    AtomicEnterCritical(token);
    ASSERT_STATE(!gTimerInProc);
    for (i = 0; i < gTimerCount; i++) {
        if (gTimerList[i] != timer)
            continue;
        thread = timer->thread;
        if (thread != 0) {
            if (thread->armed != 0) {
                elapsed = timeGetTime() - thread->armedAt;
                elapsed = thread->period - (elapsed > 0 ? elapsed : 0);
                result = elapsed > 0 ? elapsed : 1;
            }
            ASSERT_STATE(GetCurrentThread() != thread->thread);
            if (thread->mutex != 0) {
                WaitForSingleObject(thread->mutex, INFINITE);
                ASSERT_STATE(thread->mutex != 0);
            }
            if (thread->thread != 0)
                TRACE_IF_TEXT(TerminateThread(thread->thread, 0) == 0, GetLastError(), 0);
            if (thread->event != 0)
                TRACE_IF_TEXT(CloseHandle(thread->event) == 0, GetLastError(), 0);
            if (thread->mutex != 0)
                TRACE_IF_TEXT(CloseHandle(thread->mutex) == 0, GetLastError(), 0);
            MemoryDeallocate(thread);
        }
        if (gTimerCount == 1) {
            MemoryDeallocate(gTimerList);
            gTimerList = 0;
            gTimerCount = 0;
        } else {
            MemoryMove(gTimerList + i, gTimerList + i + 1,
                         (gTimerCount - i - 1) * sizeof(PlatformTimer *));
            gTimerCount--;
            gTimerList[gTimerCount] = 0;
        }
        break;
    }
    AtomicLeaveCritical(token);
    MemoryClear(ref, sizeof(PlatformTimer));
    return result;
}
#else
int32_t TimerDispose(void *ref)
{
    LockData token;
    PlatformTimer *timer;
    int32_t err;
    ULong i;
    PlatformTimer **old;
    int32_t result;
    TimerThread *dead;
    TimerThread *thread;

    timer = ref;
    err = 0;
    result = 0;
    old = 0;
    dead = 0;
    ASSERT(ref != 0);
    ASSERT_STATE(gPlatformOpen);
    ASSERT_STATE_TEXT(!SystemCheckCallback(), "Unsafe operation from interrupt time");
    AtomicEnterCritical(token);
    ASSERT_STATE(!gTimerInProc);
    for (i = 0; i < gTimerCount; i++) {
        if (gTimerList[i] != timer)
            continue;
        thread = timer->thread;
        if (thread != 0) {
            ASSERT_STATE(GetCurrentThreadId() != thread->threadId);
            thread->quit = 1;
            result = TimerPrime(ref, 0);
            if (thread->mutex != 0) {
                WaitForSingleObject(thread->mutex, INFINITE);
                ASSERT_STATE(thread->mutex != 0);
            }
            if (thread->thread != 0)
                TRACE_IF_TEXT(CloseHandle(thread->thread) == 0, GetLastError(), 0);
            if (thread->event != 0)
                TRACE_IF_TEXT(CloseHandle(thread->event) == 0, GetLastError(), 0);
            if (thread->mutex != 0)
                TRACE_IF_TEXT(CloseHandle(thread->mutex) == 0, GetLastError(), 0);
            dead = thread;
            thread = 0;
        }
        if (gTimerCount == 1) {
            old = gTimerList;
            gTimerList = 0;
            gTimerCount = 0;
        } else {
            MemoryMove(gTimerList + i, gTimerList + i + 1,
                         (gTimerCount - i - 1) * sizeof(PlatformTimer *));
            gTimerCount--;
            gTimerList[gTimerCount] = 0;
        }
        break;
    }
    AtomicLeaveCritical(token);
    MemoryClear(ref, sizeof(PlatformTimer));
    if (old != 0)
        MemoryDeallocate(old);
    if (dead != 0)
        MemoryDeallocate(dead); /* BUG: the thread may still read it: nobody waits for its end */
    return result;
}
#endif

// FUNCTION: EVNOVA 0x004d435b
DWORD __stdcall _TimerThread(void *ref)
{
    PlatformTimer *timer;
    TimerThread *thread;
    int32_t err;
    unsigned char armed;
    int32_t wait;

    timer = ref;
    thread = timer->thread;
    err = 0;
    armed = false;
    wait = 0;
    ASSERT(timer != 0);
    ASSERT_STATE(thread != 0);
#if NOVA_VER <= 10006
    while (1) {
#else
    while (thread->quit == 0) {
#endif
        if (WaitForSingleObject(thread->event, armed ? wait : INFINITE) == WAIT_TIMEOUT) {
            WaitForSingleObject(thread->mutex, INFINITE);
            thread->period = 0;
            thread->armedAt = 0;
            thread->request = 0;
            thread->armed = 0;
            gTimerInProc = 1;
            if (timer->proc != 0)
                timer->proc(timer, timer->arg);
            gTimerInProc = 0;
        } else {
            WaitForSingleObject(thread->mutex, INFINITE);
        }
        wait = thread->request;
        if (wait != 0) {
            thread->period = wait;
            thread->armed = armed = true;
            thread->armedAt = timeGetTime();
            thread->request = 0;
        } else {
            thread->period = wait = 0;
            thread->armed = armed = false;
        }
        ReleaseMutex(thread->mutex);
    }
    return 0;
}
#else
#line 1312
static ULongLong _MacOSGetMicroseconds(void)
{
#if NOVA_VER > 10008
    static ULong TICKS = 0;
    static ULongLong USEC;
    ULong tick;
    int32_t delta;
#endif
    ULongLong now;
    AbsTime t;
    int32_t err;

    err = 0;
    ASSERT_STATE(gPlatformOpen);
#if TARGET_API_MAC_CARBON
    if (UpTime != 0) {
        AbsTime up;

        up = UpTime();
        t = AbsoluteToNanoseconds(up);
        now = *(ULongLong *)&t * gScaleUSec + 0.5;
    } else
#endif
#if !TARGET_CPU_68K
    if (gUpTimeProc != 0) {
        AbsTime a;

        a = gUpTimeProc();
        t = gAbsoluteToNanosecondsProc(a);
        now = *(ULongLong *)&t * gScaleUSec + 0.5;
    } else if (gHasTimeBase) {
        t = _MacOSTimerPollTBR_();
        now = *(ULongLong *)&t * gScaleUSec + 0.5;
    } else if (gHasRTC) {
        t = _MacOSTimerPollRTC_();
        now = (t.hi * 1000000000.0 + t.lo) * gScaleUSec + 0.5;
    } else
#endif
    {
        Microseconds(&t);
        now = *(ULongLong *)&t;
    }
#if NOVA_VER > 10008
    tick = TICK_COUNT();
    delta = tick - TICKS;
    if (TICKS != 0 && delta >= -2 && delta <= 2 && now < USEC)
        now = USEC;
    TICKS = tick;
    USEC = now;
#endif
    return now;
}

#line 1358
static ULongLong _MacOSGetMilliseconds(void)
{
#if NOVA_VER > 10008
    static ULong TICKS = 0;
    static ULongLong MSEC;
    ULong tick;
    int32_t delta;
#endif
    ULongLong now;
    AbsTime t;
    int32_t err;

    err = 0;
    ASSERT_STATE(gPlatformOpen);
#if TARGET_API_MAC_CARBON
    if (UpTime != 0) {
        AbsTime up;

        up = UpTime();
        t = AbsoluteToNanoseconds(up);
        now = *(ULongLong *)&t * gScaleMSec + 0.5;
    } else
#endif
#if !TARGET_CPU_68K
    if (gUpTimeProc != 0) {
        AbsTime a;

        a = gUpTimeProc();
        t = gAbsoluteToNanosecondsProc(a);
        now = *(ULongLong *)&t * gScaleMSec + 0.5;
    } else if (gHasTimeBase) {
        t = _MacOSTimerPollTBR_();
        now = *(ULongLong *)&t * gScaleMSec + 0.5;
    } else if (gHasRTC) {
        t = _MacOSTimerPollRTC_();
        now = (t.hi * 1000000000.0 + t.lo) * gScaleMSec + 0.5;
    } else
#endif
    {
        Microseconds(&t);
        now = (500.0 + *(ULongLong *)&t) / 1000.0;
    }
#if NOVA_VER > 10008
    tick = TICK_COUNT();
    delta = tick - TICKS;
    if (TICKS != 0 && delta >= -2 && delta <= 2 && now < MSEC)
        now = MSEC;
    TICKS = tick;
    MSEC = now;
#endif
    return now;
}

#if !TARGET_CPU_68K
asm UnsignedWide _MacOSTimerPollRTC_(void)
{
    nofralloc
loop:
    mfspr r4, 4
    mfspr r5, 5
    mfspr r6, 4
    cmpw r4, r6
    bne loop
    stw r4, 0(r3)
    stw r5, 4(r3)
    blr
}

asm UnsignedWide _MacOSTimerPollTBR_(void)
{
    nofralloc
loop:
    mftb r4, 269
    mftb r5, 268
    mftb r6, 269
    cmpw r4, r6
    bne loop
    stw r4, 0(r3)
    stw r5, 4(r3)
    blr
}
#endif
#endif
