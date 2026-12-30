/* clocks and timers */

#include "burgertypes.h"
#include "burger.h"
#include "ambrosia.h"
#include "burgerplat.h"
#include "win32.h"
#include "atplatform.h"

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

#define kLastYear 2100

static short gDaysBeforeMonth[13] = {
    0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334, 365
};

/* since 1970; every fourth year is a leap year, 2100 too */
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

// FUNCTION: EVNOVA 0x004d3961
int32_t TimerGetSeconds(void)
{
    return TimerGetLocalSeconds();
}

/* since 1970; every fourth year is a leap year, 2100 too */
// FUNCTION: EVNOVA 0x004d3967
ULong TimerGetUTCSeconds(void)
{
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
}

// FUNCTION: EVNOVA 0x004d39f6
ULong TimerGetLocalSeconds(void)
{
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
}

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

/* makes UTC of the local time, in minutes, and names the zone */
int32_t TimerGetUTCOffset(char *name)
{
    int32_t err;
    int32_t offset;
    TIME_ZONE_INFORMATION zone;

    err = 0;
    offset = 0;
    if (name != 0)
        *name = 0;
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
    return offset;
}

/* a thousand a second since the system started */
// FUNCTION: EVNOVA 0x004d3ae6
ULong TimerGetTicks(void)
{
    int32_t err;
    ULong ticks;

    err = 0;
    ticks = 0;
    ASSERT_STATE(gPlatformOpen);
    ticks = GetTickCount();
    return ticks;
}

// FUNCTION: EVNOVA 0x004d3af5
ULong TimerGetTickRate(void)
{
    int32_t err;
    ULong rate;

    err = 0;
    rate = 0;
    ASSERT_STATE(gPlatformOpen);
    rate = kMillisPerSecond;
    return rate;
}

static inline int32_t MillisSince(int32_t now)
{
    return now - gTimerLastMs;
}

// FUNCTION: EVNOVA 0x004d3b08
ULongLong TimerGetMicroseconds(void)
{
    int32_t err;
    ULongLong now;
    LARGE_INTEGER counter;
    LARGE_INTEGER freq;
    ULongLong millis;
    ULong tick;
    int32_t elapsed;
    int32_t drift;

    err = 0;
    now = 0;
    ASSERT_STATE(gPlatformOpen);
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
    return now;
}

// FUNCTION: EVNOVA 0x004d3dd2
ULongLong TimerGetMilliseconds(void)
{
    int32_t err;
    ULongLong now;
    LARGE_INTEGER counter;
    LARGE_INTEGER freq;
    ULong tick;
    int32_t elapsed;
    int32_t drift;

    err = 0;
    now = 0;
    ASSERT_STATE(gPlatformOpen);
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
    return now;
}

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

    THROW_IF((timer->thread = thread = MemoryAllocateClear(sizeof(TimerThread))) == 0, kATErrNoMemory);
    THROW_IF_AS((thread->mutex = CreateMutexA(0, 1, 0)) == 0, GetLastError(), kATErrNoMemory);
    THROW_IF_AS((thread->event = CreateEventA(0, 0, 0, 0)) == 0, GetLastError(), kATErrNoMemory);
    THROW_IF_AS((thread->thread = CreateThread(0, kThreadStack, _TimerThread, ref, 0,
                                               &thread->threadId)) == 0, GetLastError(), kATErrNoMemory);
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
    if (thread->threadId == GetCurrentThreadId()) {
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
    while (thread->quit == 0) {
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
