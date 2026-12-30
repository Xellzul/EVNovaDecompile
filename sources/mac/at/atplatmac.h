/* the library's Mac layer: what it declares with the system's types */
#ifndef ATPLATMAC_H
#define ATPLATMAC_H

#include <Events.h>
#include <Quickdraw.h>
#if TARGET_API_MAC_CARBON
#include <CFString.h>
#endif
#include "burgertypes.h"
#include "burgerplat.h"

struct TaskMutex;

extern void *_MacOSLoadCFMSymbol(const char *library, const char *name);
extern int32_t _MacOSInstallPatches(void);
extern void _MacOSRemovePatches(void);
extern UnsignedWide _MacOSTimerPollRTC_(void);
extern UnsignedWide _MacOSTimerPollTBR_(void);
extern AT_FUNC unsigned char MacEventToMouseEvent(const EventRecord *mac, ITInputEvent *event);
extern AT_FUNC unsigned char MacEventToKeyEvent(const EventRecord *mac, ITKeyEvent *key);
extern CQDProcs gIT_EraseProcs;

/* what the opening found: system.c */
typedef UnsignedWide AbsTime;
extern AbsTime (*gUpTimeProc)(void);
extern AbsTime (*gAbsoluteToNanosecondsProc)(AbsTime t);
extern unsigned char gHasTimeBase;
extern unsigned char gHasRTC;
extern double gScaleUSec;
extern double gScaleMSec;
extern void (*gMemoryClearProc)(void *p, ULong n);
extern void *gMPCritical;
typedef unsigned char (*EnterNotifierProc)(void *provider);
typedef void (*LeaveNotifierProc)(void *provider);
extern EnterNotifierProc gEnterNotifier;
extern LeaveNotifierProc gLeaveNotifier;
extern int32_t (*gCallUniversalProc)(UniversalProcPtr proc, ULong info, ...);
#if TARGET_API_MAC_CARBON && NOVA_VER <= 10006
extern int32_t (*gVMDeallocate)(ULong task, void *address, ULong size);
extern int32_t (*gMachPortDeallocate)(ULong task, ULong port);
extern int32_t (*gThreadResume)(ULong thread);
extern int32_t (*gThreadSuspend)(ULong thread);
extern int32_t (*gTaskThreads)(ULong task, ULong **threads, ULong *count);
extern ULong (*gMachThreadSelf)(void);
extern ULong (*gMachTaskSelf)(void);
#endif
extern void SLEnterInterrupt(void);
extern void SLLeaveInterrupt(void);
extern AT_FUNC int32_t AtomicValueSwapSafe(int32_t *word, int32_t compare, int32_t value);

#if TARGET_API_MAC_CARBON
/* CarbonLib's, newer than Interfaces 3.3.1 */
extern pascal OSStatus QDGetDirtyRegion(CGrafPtr port, RgnHandle region);
extern pascal OSStatus QDSetDirtyRegion(CGrafPtr port, RgnHandle region);
extern pascal OSStatus SetControlTitleWithCFString(ControlRef control, CFStringRef title);
extern pascal OSStatus SetWindowTitleWithCFString(WindowRef window, CFStringRef title);

extern void *_MacOSLoadMachOSymbol(CFStringRef bundleName, CFStringRef symbolName);
extern void *_MacOSCreateMachOWrapper(void *function);
extern CFStringRef CFStringCreateFromIndirect(void **handle);
extern CFStringRef CFStringCreateFromUnicode(const unsigned short *s, ULong count);
extern int32_t MyCreateCriticalRegion(struct TaskMutex **out);
extern int32_t MyDeleteCriticalRegion(struct TaskMutex *mutex);
extern int32_t MyEnterCriticalRegion(struct TaskMutex *mutex, int32_t timeout);
extern int32_t MyExitCriticalRegion(struct TaskMutex *mutex);
extern int32_t MyCheckCriticalRegion(struct TaskMutex *mutex, ULong *depth);
#endif

#if TARGET_API_MAC_CARBON
/* InterfaceLib's calls that Carbon lacks, loaded by name */
#define NewRoutineDescriptor gNewRoutineDescriptor
#define NGetTrapAddress      gNGetTrapAddress
#define NSetTrapAddress      gNSetTrapAddress
#endif

#endif
