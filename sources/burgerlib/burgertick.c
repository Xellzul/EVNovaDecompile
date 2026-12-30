/* BurgerLib TkWin95Code: the 60 Hz tick counter, kept by a thread */

#include <stdlib.h>

#include "burgertypes.h"
#include "burger.h"
#include "burgerplat.h"
#include "win32.h"

extern "C" {

static volatile Word32 TimeCount;                /* 0x00865858 */
static Word32 TimerID;                           /* 0x0086585c */
static HANDLE ThreadHandle;                      /* 0x00865860 */
static Word8 Started;                            /* 0x00865864 */
static Word GotMilk;                             /* 0x00865868 */
Word TickWakeUpFlag;                             /* 0x00870d84 */

#define kTickFraction   8                        /* milliseconds kept in 24.8 fixed point */
#define kTickPeriod     0x10aa                   /* 1000/60 ms in 24.8: 16.664 */
#define kTickSleepMs    16
#define kTickStackSize  0x400

// FUNCTION: EVNOVA 0x004d5d40
static DWORD __stdcall MyIrq(void *data)
{
    Word32 mark;
    Word32 elapsed;

    mark = GetTickCount() << kTickFraction;
    for (;;) {
        do {
            SleepEx(kTickSleepMs, 0);
            elapsed = (GetTickCount() << kTickFraction) - mark;
        } while (elapsed < kTickPeriod);
        do {
            ++TimeCount;
            mark += kTickPeriod;
            elapsed -= kTickPeriod;
        } while (elapsed >= kTickPeriod);
        if (TickWakeUpFlag != 0 && Win95MainWindow != 0 &&
            GetForegroundWindow() == Win95MainWindow)
            PostMessageA((HWND)Win95MainWindow, WM_USER, 0, TimeCount);
    }
}

// FUNCTION: EVNOVA 0x004d5df0
static void MyShutdown(void)
{
    CloseHandle(ThreadHandle);
    ThreadHandle = 0;
}

// FUNCTION: EVNOVA 0x004d5e10
Word32 ReadTick(void)
{
    if (Started != 0)
        return TimeCount;
    atexit(MyShutdown);
    ThreadHandle = CreateThread(0, kTickStackSize, MyIrq, 0, 0, &TimerID);
    SetThreadPriority(ThreadHandle, THREAD_PRIORITY_HIGHEST);
    Started = 1;
    return TimeCount;
}

// FUNCTION: EVNOVA 0x004d5e90
void WaitTicks(Word TickCount)
{
    Word32 now;
    Word wakeUp;

    KeyboardKbhit();
    now = ReadTick();
    while (now - LastTick < TickCount) {
        wakeUp = TickWakeUpFlag;
        TickWakeUpFlag = 1;
        WaitMessage();
        TickWakeUpFlag = wakeUp;
        KeyboardKbhit();
        now = ReadTick();
    }
    LastTick = now;
}

#define kMicrosPerSecond  1000000.0

static double WinTicks = 1.0;                    /* microseconds per counter tick */

Word32 ReadTickMicroseconds(void)
{
    long long count;

    if (!GotMilk) {
        GotMilk = 1;
        if (QueryPerformanceFrequency((LARGE_INTEGER *)&count))
            WinTicks = kMicrosPerSecond / count;
    }
    if (QueryPerformanceCounter((LARGE_INTEGER *)&count))
        return count * WinTicks;
    return 0;
}

// FUNCTION: EVNOVA 0x004d6000
ULong ReadTickMilliseconds(void)
{
    return timeGetTime();
}

}
