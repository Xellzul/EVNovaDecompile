/* what the platform layer's files share */
#ifndef ATPLATFORM_H
#define ATPLATFORM_H

#include "burgertypes.h"
#include "burgerplat.h"

extern ULongLong gPlatformTime;                  /* TimerGetMilliseconds at the opening */
extern int32_t _EncodingPreflight(void);
extern void _AtomicResetCritical(void);
extern void SystemEnterCallback(unsigned char lock);
extern void SystemLeaveCallback(unsigned char lock);

typedef int32_t (__stdcall *CompareExchangeProc)(ULong *dest, ULong exchange, ULong comparand);
typedef int32_t (__stdcall *ExchangeAddProc)(int32_t *dest, int32_t delta);

extern HANDLE gProcessHeap;
extern CompareExchangeProc gPlatCmpExchgProcPtr; /* kernel32's InterlockedCompareExchange */
extern ExchangeAddProc gPlatExchgAddPointer;     /* and InterlockedExchangeAdd, new in Windows 98 */
extern PlatformTimer gClockTimer;
extern int32_t TimerCreate(void *ref, void *arg, TimerProc proc);

#endif
