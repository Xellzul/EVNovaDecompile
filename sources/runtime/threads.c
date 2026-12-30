// COMPILE: -opt level=2,intrinsics,space -enum min -align 8 -Cpp_exceptions off
// COMPILER: mwccsym2 2.4.7 build 335 + MSL 2001
// COMPILE-WHY: AmbrosiaTools' line
/* threads, mutexes and critical sections. Classic: cooperative threads, pre-empted by a Time Manager task and
   a deferred task; a critical section is Open Transport's notifier lock when it has a provider, else the
   atomic section */
#include "burgertypes.h"
#include "burger.h"
#include "aterrors.h"
#include "burgerplat.h"
#if TARGET_API_MAC_CARBON
#include <Multiprocessing.h>
#include <OpenTransport.h>
#endif
#if TARGET_OS_MAC
#include "../mac/at/atplatmac.h"
#else
#include "win32.h"
#endif

#define kMainThreadRef      (void *)1
#define kThreadMutexMagic   0xdeadbeef

#if TARGET_OS_MAC
#define kPeriodNormal       10
#define kPeriodBusy         3
#define kTableMax           20
#define kSliceMicros        10000
#define kHeadroomMicros     10000
#define kScanMax            10
/* LowMem.h's globals of the running stack */
#define kStkLowPt           0x110
#define kHeapEnd            0x114
#define kApplLimit          0x130
#define kCurStackBase       0x908
#define kHiHeapMark         0xbae
#endif

typedef struct WaitRec {
    AT_FUNC void *(*proc)(void *ref, void *arg, ULong code, void *what);
    void *what;
    unsigned short code;
    unsigned short unkA; /* unused; the 68k's 2-byte alignment leaves its place too */
    void *result;
    ULongLong deadline;
} WaitRec;

typedef struct ThreadRec {
    MutexNode link;
    ULong unk10; /* stand-in: only the size and the place are known */
    AT_FUNC void (*proc)(struct ThreadRec *rec, void *arg);
    void *arg;
    WaitRec *wait;
    void *ref;                                  /* its place in gThreadList and the place's serial number */
    unsigned short index;
    unsigned char running;
    unsigned char dead;
#if TARGET_OS_MAC
    int32_t suspendCount;
#else
    void *thread;
#endif
    struct ThreadMutex *owned;
    ULong stackBytes;
#if TARGET_OS_MAC
    Ptr stack;
    /* the stack's low memory, r1, r2, r11 to r31, f14 to f31: _ThreadSwitch fills it */
#if TARGET_API_MAC_CARBON
    char context[268];
#elif TARGET_CPU_68K
    char context[80]; /* the low memory from 4, d2 to d7 and a2 to a7 from 24 */
#else
    char context[260];
#endif
#endif
} ThreadRec;

typedef struct ThreadMutex {
    ULong magic;
    struct ThreadMutex *next;
#if TARGET_OS_MAC
    ULong depth;
    void *owner;
#else
    void *handle;
#endif
} ThreadMutex;

typedef struct ThreadSlot {
    ThreadRec *rec;
    unsigned short serial;
    unsigned short unk6; /* as WaitRec's */
} ThreadSlot;

#if TARGET_API_MAC_CARBON
#define kBadOwner -29298

typedef struct TaskMutex {
    MPTaskID owner;
    ULong depth;
    MPSemaphoreID semaphore;
} TaskMutex;

#endif
typedef struct Critical {
    ULong magic;
#if TARGET_OS_MAC
#if TARGET_API_MAC_CARBON
    TaskMutex *region;
#endif
    void *provider;
    short depth;
    unsigned char entered;
#else
    void *section;
    unsigned char live;
#endif
} Critical;


#if TARGET_OS_MAC
typedef struct ThreadTimer {
    TMTask task;
    int32_t ref;
} ThreadTimer;

static ThreadTimer gThreadTimer;
static DeferredTask gThreadDefer;
#else
ULong gThreadIndex = TLS_OUT_OF_INDEXES;       /* 0x00578740 record TLS index */
#endif
static MutexList gThreadFreeQ;                 /* 0x00867d84 spare */
static MutexList gThreadAppQ;                  /* 0x00867d74 running */
static MutexList gThreadSysQ;                  /* 0x00867d64 running */
static MutexList gThreadRunQ;                  /* 0x00867d54 */
ThreadRec gMainThread;                         /* 0x0086ffb0 main thread */
static LockData gThreadAtomic;                 /* 0x00867d44 */
#if TARGET_OS_MAC
static ThreadRec gAltThread;
#endif
ULong gThreadFlags;                            /* 0x00870178 state bits */
static ThreadMutex *gMutexList;                /* 0x00867d40 */
static ULong gThreadCount;                     /* 0x00867d3c slot count */
static ThreadSlot *gThreadList;                /* 0x00867d38 slot table */
#if TARGET_OS_MAC
static ULongLong gThreadRunSlice;
static ULongLong gThreadRunStart;
static ULong gThreadRunCount;
static ThreadRec *gSysThread;
ThreadRec *gCurThread;
#endif

void ThreadsPostflight(void);
AT_FUNC int32_t ThreadDispose(void *ref);
AT_FUNC int32_t MutexDispose(void *ref);
AT_FUNC unsigned char MutexRequest(void *ref);
static void _MutexMove(void *ref, ThreadMutex **from, ThreadMutex **to);
static int32_t _ThreadCreate(ULong stackSize);
static void _ThreadDispose(ThreadRec *rec);
static ThreadRec *_ThreadRef2Ptr(void *ref);
static void *_ThreadPtr2Ref(ThreadRec *rec);
static ThreadRec *_ThreadCurrent(void);
static void _ThreadProtect(void);
static void _ThreadUnprotect(void);
#if TARGET_OS_MAC
AT_FUNC int32_t MutexRelease(void *ref);
static ThreadRec *_ThreadSuggest(void);
static unsigned char _ThreadReady(ThreadRec *t, ULongLong now);
static ThreadRec *_ThreadImpersonate(ThreadRec *t);
#if TARGET_CPU_68K
static pascal void _ThreadTimer(ThreadTimer *timer : __A1);
static pascal void _ThreadDefer(int32_t appA5 : __A1);
static void _ThreadSwitch(ThreadRec *from : __A0, ThreadRec *to : __A1, MutexList *list : __D0);
static TimerUPP sThreadTimer = (TimerUPP)_ThreadTimer;
static DeferredTaskUPP sThreadDeferred = (DeferredTaskUPP)_ThreadDefer;
#else
void _ThreadTimer(void);
void _ThreadDefer(void);
static void _ThreadSwitch(ThreadRec *from, ThreadRec *to, MutexList *list);
#endif
#if !TARGET_API_MAC_CARBON && !TARGET_CPU_68K
static RoutineDescriptor sThreadTimerDesc = BUILD_ROUTINE_DESCRIPTOR(uppTimerProcInfo, _ThreadTimer);
static TimerUPP sThreadTimer = &sThreadTimerDesc;
static RoutineDescriptor sThreadDeferredDesc = BUILD_ROUTINE_DESCRIPTOR(uppDeferredTaskProcInfo,
                                                                        _ThreadDefer);
static DeferredTaskUPP sThreadDeferred = &sThreadDeferredDesc;
#endif
#endif
static ULong gCriticalIndex = -1;           /* 0x00578744 thread TLS index */

#if TARGET_API_MAC_CARBON
int32_t MyCreateCriticalRegion(TaskMutex **out)
{
    TaskMutex *m;
    MPSemaphoreID semaphore;
    OSStatus e;

    e = 0;
    if (out == 0)
        return paramErr;
    *out = 0;
#if NOVA_VER <= 10006 /* BUG: the size of the pointer */
    m = MPAllocateAligned(sizeof(*out), kMPAllocateDefaultAligned, kMPAllocateClearMask);
#else
    m = MPAllocateAligned(sizeof(TaskMutex), kMPAllocateDefaultAligned, kMPAllocateClearMask);
#endif
    if (m == 0)
        return memFullErr;
    e = MPCreateSemaphore(1, 1, &semaphore);
    if (e == 0) {
        *out = m;
        (*out)->owner = 0;
        (*out)->depth = 0;
        (*out)->semaphore = semaphore;
    } else {
        MPFree(m);
    }
    return e;
}

int32_t MyDeleteCriticalRegion(TaskMutex *m)
{
    OSStatus e;

    e = 0;
    if (m == 0)
        return paramErr;
    if (m->owner != 0 && m->depth != 0)
        return kBadOwner;
    if (m->semaphore != 0)
        e = MPDeleteSemaphore(m->semaphore);
    if (e != 0)
        return e;
    m->semaphore = 0;
    MPFree(m);
    return e;
}

int32_t MyEnterCriticalRegion(TaskMutex *m, Duration timeout)
{
    MPTaskID self;
    OSStatus e;

    self = MPCurrentTaskID();
    e = 0;
    if (m == 0)
        return paramErr;
    if (self == m->owner) {
        m->depth++;
        return 0;
    }
    e = MPWaitOnSemaphore(m->semaphore, timeout);
    if (e != 0)
        return e;
    m->owner = self;
    m->depth = 1;
    return e;
}

int32_t MyExitCriticalRegion(TaskMutex *m)
{
    MPTaskID self;
    OSStatus e;

    self = MPCurrentTaskID();
    e = 0;
    if (self != m->owner)
        return kBadOwner;
    if (m->depth == 0)
        return kBadOwner;
    m->depth--;
    if (m->depth == 0) {
        m->owner = 0;
        e = MPSignalSemaphore(m->semaphore);
    }
    return e;
}

int32_t MyCheckCriticalRegion(TaskMutex *m, ULong *depth)
{
    MPTaskID self;

    self = MPCurrentTaskID();
    if (m == 0)
        return paramErr;
    if (depth == 0)
        return paramErr;
    if (self == m->owner)
        *depth = m->depth;
    else
        *depth = 0;
    return 0;
}

#else
// FUNCTION: EVNOVA 0x00504026
AT_FUNC int32_t ThreadsPreflight(ULong count, ULong stackSize)
{
    int32_t err;

    err = 0;
    ASSERT_STATE(gPlatformOpen);
    ASSERT_STATE(!AtomicMaskTest(&gThreadFlags, kThreadsClosing));
    if (stackSize < kMinStack)
        stackSize = kMinStack;
    if (!AtomicMaskApply(&gThreadFlags, kThreadsMain)) {
#if TARGET_OS_MAC
        int32_t response;

#endif
        MemoryClear(&gMainThread, sizeof(ThreadRec));
        gMainThread.ref = kMainThreadRef;
#if TARGET_OS_MAC
        MemoryClear(&gAltThread, sizeof(ThreadRec));
        gAltThread.ref = kMainThreadRef;
        gCurThread = &gMainThread;
        gSysThread = 0;
        if (Gestalt(gestaltVMAttr, &response) == 0 && (response & (1 << gestaltVMPresent)) != 0)
            AtomicMaskApply(&gThreadFlags, kThreadsVM);
#endif
    }
    if (!AtomicMaskTest(&gThreadFlags, kThreadsOpen)) {
        THROW_ERR(QueueCreate(&gThreadFreeQ));
        THROW_ERR(QueueCreate(&gThreadAppQ));
        THROW_ERR(QueueCreate(&gThreadSysQ));
        THROW_ERR(QueueCreate(&gThreadRunQ));
#if NOVA_VER <= 10008
        THROW_IF((gThreadList = MemoryAllocate(sizeof(ThreadSlot))) == 0, kATErrNoMemory);
        MemoryClear(gThreadList, sizeof(ThreadSlot));
#else
        THROW_IF((gThreadList = MemoryAllocateClear(sizeof(ThreadSlot))) == 0, kATErrNoMemory);
#endif
        gThreadList[0].rec = &gMainThread;
        gThreadList[0].serial = 1;
        gThreadCount = 1;
#if TARGET_OS_MAC
        if (!gMacOSXOrLater) {
            MemoryClear(&gThreadTimer, sizeof(gThreadTimer));
            gThreadTimer.task.tmAddr = sThreadTimer;
#if TARGET_CPU_68K
            gThreadTimer.ref = (int32_t)LMGetCurrentA5();
#else
            gThreadTimer.ref = 0;
#endif
            MemoryClear(&gThreadDefer, sizeof(gThreadDefer));
            gThreadDefer.qType = dtQType;
            gThreadDefer.dtAddr = sThreadDeferred;
#if TARGET_CPU_68K
            gThreadDefer.dtParam = (int32_t)LMGetCurrentA5();
#else
            gThreadDefer.dtParam = 0;
#endif
            InsTime((QElemPtr)&gThreadTimer);
        }
#else
        if (gThreadIndex == TLS_OUT_OF_INDEXES) {
            THROW_IF_AS((gThreadIndex = TlsAlloc()) == TLS_OUT_OF_INDEXES, GetLastError(), kATErrUnexpected);
            THROW_IF_AS(TlsSetValue(gThreadIndex, &gMainThread) == 0, GetLastError(), kATErrUnexpected);
        }
#endif
        SystemSetQuitProc(ThreadsPostflight);
        AtomicMaskApply(&gThreadFlags, kThreadsOpen);
    }
    while (count--)
        THROW_ERR(_ThreadCreate(stackSize));
done:
    return err;
}

// FUNCTION: EVNOVA 0x00504188
void ThreadsPostflight(void)
{
    int32_t err;
    ThreadRec *rec;
    ThreadMutex *m;

    err = 0;
    rec = 0;
    m = 0;
    if (AtomicMaskClear(&gThreadFlags, kThreadsOpen) && !AtomicMaskApply(&gThreadFlags, kThreadsClosing)) {
        _ThreadProtect();
#if TARGET_OS_MAC
        if (!gMacOSXOrLater) {
            RmvTime((QElemPtr)&gThreadTimer);
            AtomicMaskClear(&gThreadFlags, kThreadsBusy);
            MemoryClear(&gThreadTimer, sizeof(gThreadTimer));
            MemoryClear(&gThreadDefer, sizeof(gThreadDefer));
        }
#endif
        while ((rec = QueueRemove(&gThreadAppQ)) != 0)
            ThreadDispose(rec->ref);
        while ((rec = QueueRemove(&gThreadSysQ)) != 0)
            ThreadDispose(rec->ref);
        while ((rec = QueueRemove(&gThreadFreeQ)) != 0)
            _ThreadDispose(rec);
        while ((m = gMutexList) != 0)
            MutexDispose(m);
        QueueDispose(&gThreadFreeQ);
        QueueDispose(&gThreadAppQ);
        QueueDispose(&gThreadSysQ);
        QueueDispose(&gThreadRunQ);
        gThreadCount = 0;
        if (gThreadList != 0) {
            MemoryDeallocate(gThreadList);
            gThreadList = 0;
        }
        _ThreadUnprotect();
        AtomicMaskClear(&gThreadFlags, kThreadsClosing);
    }
}
#endif

/* V100 stand-in, dropped by the linker: after mac 1.1.1; the report is ours */
#if NOVA_VER <= 10000 && TARGET_API_MAC_CARBON
#line 900
void *ThreadCreate(void (*proc)(void *arg), void *arg)
{
    ThreadRec *rec;
    int32_t err;

    rec = 0;
    err = 0;
    THROW(kATErrUnsupported);
done:
    return rec->ref;
}
#endif

#if !TARGET_API_MAC_CARBON
// FUNCTION: EVNOVA 0x00504287
AT_FUNC int32_t ThreadDispose(void *ref)
{
    ThreadRec *rec;
    int32_t err;
#if TARGET_OS_MAC
    unsigned char locked;
    unsigned char held;
    ThreadRec *old;
#endif
    MutexNode *node;

    rec = _ThreadRef2Ptr(ref);
    err = 0;
    THROW_IF(rec == 0, kATErrNotFound);
    ASSERT_STATE(gPlatformOpen);
    ASSERT_STATE(AtomicMaskTest(&gThreadFlags, kThreadsOpen)
                 || AtomicMaskTest(&gThreadFlags, kThreadsClosing));
    ASSERT(rec != &gMainThread);
#if TARGET_OS_MAC
    if (!rec->dead) {
        locked = AtomicMaskApply(&gThreadFlags, kThreadsLocked);
        held = AtomicMaskApply(&gThreadFlags, kThreadsHeld);
        rec->running = 1;
        old = _ThreadImpersonate(rec);
        if (rec->proc != 0)
            rec->proc(rec, rec->arg);
        if (rec->owned != 0)
            err = 0;
        while (rec->owned != 0)
            MutexRelease(rec->owned);
        _ThreadImpersonate(old);
        rec->running = 0;
        rec->dead = 1;
        if (!held)
            AtomicMaskClear(&gThreadFlags, kThreadsHeld);
        if (!locked)
            AtomicMaskClear(&gThreadFlags, kThreadsLocked);
    }
#else
    _ThreadProtect();
    if (rec->thread != 0) {
        if (_PlatformSuspendThread(rec->thread) == -1) {
            err = GetLastError();
            _PlatformResumeThread(rec->thread);
            _ThreadUnprotect();
            THROW_AS(err, kATErrUnexpected);
        }
        if (rec->proc != 0)
            rec->proc(rec, rec->arg);
        TRACE_IF_TEXT(TerminateThread(rec->thread, 0) == 0, GetLastError(), 0);
        TRACE_IF_TEXT(CloseHandle(rec->thread) == 0, GetLastError(), 0);
        err = 0;
        rec->thread = 0;
    }
    _ThreadUnprotect();
#endif
    gThreadList[rec->index].serial++;
    rec->ref = 0;
#if TARGET_OS_MAC
    if (rec == gCurThread || rec == gSysThread) {
        ThreadYield();
    } else {
        node = QueueExtract(&gThreadAppQ, &rec->link);
        if (node == 0) {
            _ThreadProtect();
            if (node == 0)
                node = QueueExtract(&gThreadSysQ, &rec->link);
            if (node == 0)
                node = QueueExtract(&gThreadRunQ, &rec->link);
            _ThreadUnprotect();
        }
        if (node != 0)
            QueueInsert(&gThreadFreeQ, node);
    }
#else
    node = 0;
    if (node == 0)
        node = QueueExtract(&gThreadAppQ, &rec->link);
    if (node == 0)
        node = QueueExtract(&gThreadSysQ, &rec->link);
    if (node == 0)
        node = QueueExtract(&gThreadRunQ, &rec->link);
    if (node != 0)
        QueueInsert(&gThreadFreeQ, node);
#endif
done:
    return err;
}
#endif

#if TARGET_OS_MAC
void ThreadYield(void)
{
    int32_t err;
#if !TARGET_API_MAC_CARBON
    ThreadRec *self;
    ThreadRec *next;
    MutexList *list;
#endif

    err = 0;
#if !TARGET_API_MAC_CARBON
    ASSERT_STATE(AtomicMaskTest(&gThreadFlags, kThreadsOpen)
                 || AtomicMaskTest(&gThreadFlags, kThreadsClosing));
    self = _ThreadCurrent();
    next = _ThreadSuggest();
    list = 0;
    if (next != self) {
        if (self->dead) {
            list = &gThreadFreeQ;
        } else if (gSysThread == 0 && self != &gMainThread) {
            list = &gThreadAppQ;
        } else if (gSysThread != 0 && self != &gAltThread) {
            list = &gThreadSysQ;
        }
        if (gSysThread)
            gSysThread = next;
        else
            gCurThread = next;
        _ThreadSwitch(self, next, list);
    }
#endif
}

/* V100 stand-in, dropped by the linker: after mac 1.1.1; the first two checks are ours */
#if NOVA_VER <= 10000 && TARGET_API_MAC_CARBON
#line 1200
unsigned char ThreadExists(void *ref)
{
    ThreadSlot *slot;
    int32_t err;

    err = 0;
    ASSERT(ref != 0);
    ASSERT_STATE(gPlatformOpen);
    ASSERT_STATE(AtomicMaskTest(&gThreadFlags, kThreadsOpen)
                 || AtomicMaskTest(&gThreadFlags, kThreadsClosing));
    slot = &gThreadList[(ULong)ref >> 16];
    return slot->serial == (unsigned short)(ULong)ref && slot->rec != 0 && slot->rec->ref == ref;
}
#endif

#line 1336
AT_FUNC ULong ThreadCountActive(void)
{
    int32_t err;
    ULong n;

    err = 0;
    n = 0;
    ASSERT_STATE(gPlatformOpen);

    ASSERT_STATE(AtomicMaskTest(&gThreadFlags, kThreadsOpen)
                 || AtomicMaskTest(&gThreadFlags, kThreadsClosing));
    n = QueueGetCount(&gThreadAppQ) + QueueGetCount(&gThreadSysQ) + QueueGetCount(&gThreadRunQ) + 1;
    return n;
}
#endif

#if !TARGET_API_MAC_CARBON
// FUNCTION: EVNOVA 0x005043a1
AT_FUNC int32_t MutexDispose(void *ref)
{
    ThreadMutex *m;
    ThreadRec *current;
    int32_t err;

    m = ref;
    current = _ThreadCurrent();
    err = 0;
    ASSERT(ref != 0);
    ASSERT_STATE(gPlatformOpen);
    ASSERT_STATE(AtomicMaskTest(&gThreadFlags, kThreadsOpen)
                 || AtomicMaskTest(&gThreadFlags, kThreadsClosing));
    ASSERT_STATE(m->magic == kThreadMutexMagic);
#if !TARGET_OS_MAC
    ASSERT_STATE(m->handle != 0);
#endif
    THROW_IF(!MutexRequest(ref), kATErrBadState); /* BUG: done unprotects what is not protected yet */
    _ThreadProtect();
#if TARGET_OS_MAC
    _MutexMove(ref, &current->owned, 0);
#else
    if (m->handle != 0) {
        TRACE_IF_TEXT(CloseHandle(m->handle) == 0, GetLastError(), 0);
        err = 0;
        m->handle = 0;
        _MutexMove(ref, &gMutexList, 0);
    }
#endif
done:
    _ThreadUnprotect();
    if (err == 0)
        MemoryClear(m, sizeof(LockData));
    return err;
}

// FUNCTION: EVNOVA 0x00504432
AT_FUNC unsigned char MutexRequest(void *ref)
{
    ThreadMutex *m;
    ThreadRec *current;
    int32_t err;
    unsigned char got;

    m = ref;
    current = _ThreadCurrent();
    err = 0;
    got = 0;
    ASSERT(ref != 0);
    ASSERT_STATE(m->magic == kThreadMutexMagic);
#if TARGET_OS_MAC
    if (m->depth == 0 && AtomicValueSwapSafe((int32_t *)&m->depth, 0, 1) == 0) {
        _ThreadProtect();
        _MutexMove(ref, &gMutexList, &current->owned);
        m->owner = current->ref;
        _ThreadUnprotect();
        got = 1;
    } else if (m->owner == current->ref) {
        AtomicIncrement((int32_t *)&m->depth, 1);
        got = 1;
    }
#else
    ASSERT_STATE(m->handle != 0);
    switch (WaitForSingleObject(m->handle, 0)) {
    case WAIT_OBJECT_0:
    case WAIT_ABANDONED:
    case WAIT_TIMEOUT: /* BUG: another thread's mutex counts as got */
        got = 1;
        break;
    case WAIT_FAILED:
        break;
    default:
        THROW_AS(GetLastError(), kATErrUnexpected);
    }
#endif
done:
    return got;
}

#if TARGET_OS_MAC
AT_FUNC int32_t MutexRelease(void *ref)
{
    ThreadMutex *m;
    ThreadRec *t;
    int32_t err;

    m = ref;
    t = _ThreadCurrent();
    err = 0;
    THROW_IF(m->depth == 0, kATErrBadState);
    THROW_IF(m->owner != t->ref, kATErrBadState);
    if (m->depth != 0 && AtomicIncrement((int32_t *)&m->depth, -1) == 1) {
        _ThreadProtect();
        m->owner = 0;
        _MutexMove(ref, &t->owned, &gMutexList);
        _ThreadUnprotect();
    }
done:
    return err;
}
#endif

// FUNCTION: EVNOVA 0x00504481
static void _MutexMove(void *ref, ThreadMutex **from, ThreadMutex **to)
{
    int32_t err;
    ThreadMutex *m;
    ThreadMutex **link;

    m = ref;
    err = 0;
    link = 0;
    ASSERT(ref != 0);
    ASSERT(from != 0 || m->next == 0);
    if (from != 0) {
        for (link = from; *link != 0 && *link != ref; link = &(*link)->next)
            ;
        if (*link != 0) {
            *link = m->next;
            m->next = 0;
        }
    }
    if (to != 0) {
        m->next = *to;
        *to = ref;
    }
}
#endif

#if TARGET_OS_MAC
int32_t CriticalCreateFromOTProvider(void *lock, void *provider)
{
    Critical *m;
    int32_t err;

    m = lock;
    err = 0;
    MemoryClear(m, sizeof(LockData));
#if !TARGET_API_MAC_CARBON
    THROW_IF(gEnterNotifier == 0 && (gEnterNotifier = _MacOSLoadCFMSymbol("OTClientLib", "OTEnterNotifier"))
             == 0, kATErrUnsupported);
    THROW_IF(gLeaveNotifier == 0 && (gLeaveNotifier = _MacOSLoadCFMSymbol("OTClientLib", "OTLeaveNotifier"))
             == 0, kATErrUnsupported);
#endif
    if (gCriticalIndex == -1) {
#if TARGET_API_MAC_CARBON
        if (SystemMacOSXOrLater())
            THROW_ERR_AS(MPAllocateTaskStorageIndex(&gCriticalIndex), kATErrNoMemory);
        else
#endif
            gCriticalIndex = 0;
    }
    m->magic = kMutexMagic;
    m->provider = provider;
done:
    if (err != 0)
        CriticalDispose(lock);
    return err;
}
#endif

// FUNCTION: EVNOVA 0x005044ce
#line 1666
AT_FUNC int32_t CriticalCreate(void *lock)
{
    Critical *m;
    int32_t err;

    m = lock;
    err = 0;
    ASSERT(lock != 0);
#line 1677
    ASSERT_STATE(gPlatformOpen);
#line 1681
    ASSERT_STATE(m->magic != kMutexMagic);
    MemoryClear(m, sizeof(LockData));
    m->magic = kMutexMagic;
    if (gCriticalIndex == -1) {
#if !TARGET_OS_MAC
        THROW_IF_AS((gCriticalIndex = TlsAlloc()) == -1, GetLastError(), kATErrUnexpected);
#else
#if TARGET_API_MAC_CARBON
        if (SystemMacOSXOrLater())
#line 1693
            THROW_ERR_AS(MPAllocateTaskStorageIndex(&gCriticalIndex), kATErrNoMemory);
        else
#endif
            gCriticalIndex = 0;
#endif
    }
#if !TARGET_OS_MAC
#if NOVA_VER <= 10008
    THROW_IF_AS((m->section = MemoryAllocate(sizeof(CRITICAL_SECTION))) == 0, GetLastError(), kATErrNoMemory);
    MemoryClear(m->section, sizeof(CRITICAL_SECTION));
#else
    THROW_IF_AS((m->section = MemoryAllocateClear(sizeof(CRITICAL_SECTION))) == 0, GetLastError(), kATErrNoMemory);
#endif
    InitializeCriticalSection(m->section);
    m->live = 1;
#elif TARGET_API_MAC_CARBON
    if (SystemMacOSXOrLater())
#line 1709
        THROW_ERR_AS(MyCreateCriticalRegion(&m->region), kATErrNoMemory);
#endif
done:
#if !TARGET_OS_MAC || TARGET_API_MAC_CARBON
    if (err != 0)
        CriticalDispose(lock);
#endif
    return err;
}

// FUNCTION: EVNOVA 0x0050454f
#line 1733
AT_FUNC int32_t CriticalDispose(void *lock)
{
    Critical *m;
    int32_t err;

    m = lock;
    err = 0;
    ASSERT(lock != 0);
#line 1744
    ASSERT_STATE(gPlatformOpen);
#line 1750
    ASSERT_STATE(gCriticalIndex != -1);


    ASSERT_STATE(m->magic == 0 || m->magic == kMutexMagic);
#if !TARGET_OS_MAC
    if (m->live != 0 && m->section != 0) {
        DeleteCriticalSection(m->section);
        m->live = 0;
    }
    if (m->section != 0) {
        MemoryDeallocate(m->section);
        m->section = 0;
    }
#elif TARGET_API_MAC_CARBON
    if (m->region != 0) {
#line 1759
        THROW_ERR_AS(MyDeleteCriticalRegion(m->region), kATErrBadState);
        m->region = 0;
    }
done:
    if (err == 0)
#endif
        MemoryClear(m, sizeof(LockData));
    return err;
}

// FUNCTION: EVNOVA 0x00504592
#line 1782
AT_FUNC void CriticalEnter(void *lock)
{
    Critical *m;
    int32_t err;
#if TARGET_API_MAC_CARBON
    TaskStorageValue depth;
#elif !TARGET_OS_MAC
    int32_t depth;
#endif
#if TARGET_OS_MAC
    Boolean entered;
#endif

    m = lock;
    err = 0;
#line 1791
    ASSERT(lock != 0);
#line 1795
    ASSERT_STATE(m->magic == kMutexMagic);

    ASSERT_STATE(gCriticalIndex != -1);
#if !TARGET_OS_MAC
    ASSERT_STATE(m->section != 0);
    ASSERT_STATE(m->live);
    EnterCriticalSection(m->section);
    depth = (int32_t)TlsGetValue(gCriticalIndex);
    TRACE_IF_TEXT(TlsSetValue(gCriticalIndex, (void *)(depth + 1)) == 0, GetLastError(), 0);
#else
#if TARGET_API_MAC_CARBON
#line 1802
    ASSERT_STATE(!SystemMacOSXOrLater() || m->provider != 0 || m->region != 0);
#endif
#if !TARGET_CPU_68K /* Open Transport has no notifier there */
    if (m->provider != 0) {
#if TARGET_API_MAC_CARBON
        entered = OTEnterNotifier(m->provider);
#else
        entered = gEnterNotifier(m->provider);
#endif
        if (entered)
            m->entered = 1;
        m->depth++;
#if TARGET_API_MAC_CARBON
    } else if (SystemMacOSXOrLater()) {
#line 1829
        TRACE_ERR(MyEnterCriticalRegion(m->region, kDurationForever));
#endif
    } else
#endif
    {
        AtomicEnterCritical(gThreadAtomic);
    }
#if TARGET_API_MAC_CARBON
    if (SystemMacOSXOrLater()) {
        depth = MPGetTaskStorageValue(gCriticalIndex);
#line 1839
        TRACE_ERR(MPSetTaskStorageValue(gCriticalIndex, depth + 1));
    }
#endif
#endif
}

// FUNCTION: EVNOVA 0x005045cc
#line 1859
AT_FUNC void CriticalLeave(void *lock)
{
    Critical *m;
    int32_t err;
#if !TARGET_OS_MAC
    int32_t depth;
#elif TARGET_API_MAC_CARBON
    TaskStorageValue depth;
#endif

    m = lock;
    err = 0;
#line 1867
    ASSERT(lock != 0);
#line 1871
    ASSERT_STATE(m->magic == kMutexMagic);

    ASSERT_STATE(gCriticalIndex != -1);
#if !TARGET_OS_MAC
    ASSERT_STATE(m->section != 0);
    ASSERT_STATE(m->live);
    ASSERT_STATE(TlsGetValue(gCriticalIndex) != 0);
    if ((depth = (int32_t)TlsGetValue(gCriticalIndex)) != 0)
        TRACE_IF_TEXT(TlsSetValue(gCriticalIndex, (void *)(depth - 1)) == 0, GetLastError(), 0);
    LeaveCriticalSection(m->section);
#else
#if TARGET_API_MAC_CARBON
#line 1878
    ASSERT_STATE(!SystemMacOSXOrLater() || m->provider != 0 || m->region != 0);


    ASSERT_STATE(!SystemMacOSXOrLater() || MPGetTaskStorageValue(gCriticalIndex) != 0);
    if (SystemMacOSXOrLater()) {
        if ((depth = MPGetTaskStorageValue(gCriticalIndex)) != 0)
#line 1897
            TRACE_ERR(MPSetTaskStorageValue(gCriticalIndex, depth - 1));
    }
#endif
#if !TARGET_CPU_68K
    if (m->provider != 0) {
        m->depth--;
        if (m->depth == 0 && m->entered) {
            m->entered = 0;
#if TARGET_API_MAC_CARBON
            OTLeaveNotifier(m->provider);
#else
            gLeaveNotifier(m->provider);
#endif
        }
#if TARGET_API_MAC_CARBON
    } else if (SystemMacOSXOrLater()) {
#line 1919
        TRACE_ERR(MyExitCriticalRegion(m->region));
#endif
    } else
#endif
    {
        AtomicLeaveCritical(gThreadAtomic);
    }
#endif
}

// FUNCTION: EVNOVA 0x00504616
unsigned char _ThreadCheckCritical(void)
{
    int32_t err;
    unsigned char held;

    err = 0;
    held = 0;
    if (gCriticalIndex != -1) {
#if !TARGET_OS_MAC
        held = TlsGetValue(gCriticalIndex) != 0 ? 1 : 0;
#else
#if TARGET_API_MAC_CARBON
        if (SystemMacOSXOrLater())
            held = MPGetTaskStorageValue(gCriticalIndex) != 0 ? 1 : 0;
        else
#endif
            held = _AtomicCheckCritical();
#endif
    }
    return held;
}

#if !TARGET_API_MAC_CARBON
// FUNCTION: EVNOVA 0x0050463d
static int32_t _ThreadCreate(ULong stackSize)
{
    int32_t err;
    ThreadRec *rec;
    ThreadSlot *slots;
    ThreadSlot *old;
#if !TARGET_OS_MAC
    LockData token;
#endif

    err = 0;
    rec = 0;
    slots = 0;
    old = 0;
#if !TARGET_OS_MAC
    AtomicEnterCritical(token);
#endif
#if NOVA_VER <= 10008
    THROW_IF((rec = MemoryAllocate(sizeof(ThreadRec))) == 0, kATErrNoMemory);
    MemoryClear(rec, sizeof(ThreadRec));
#else
    THROW_IF((rec = MemoryAllocateClear(sizeof(ThreadRec))) == 0, kATErrNoMemory);
#endif
    rec->index = gThreadCount;
#if TARGET_OS_MAC
    if (!gMacOSXOrLater) {
        THROW_IF((rec->stack = MemoryAllocate(stackSize)) == 0, kATErrNoMemory);
        rec->stackBytes = stackSize;
        if (AtomicMaskTest(&gThreadFlags, kThreadsVM))
            HoldMemory(rec->stack, stackSize);
    } else {
        rec->stackBytes = stackSize;
    }
#endif
    THROW_IF((slots = MemoryAllocate((gThreadCount + 1) * sizeof(ThreadSlot))) == 0, kATErrNoMemory);
    MemoryCopy(slots, gThreadList, gThreadCount * sizeof(ThreadSlot));
    MemoryClear(&slots[gThreadCount], sizeof(ThreadSlot));
    slots[gThreadCount].rec = rec;
    old = gThreadList;
    gThreadList = slots;
    gThreadCount++;
    if (old != 0)
        MemoryDeallocate(old);
    rec->ref = _ThreadPtr2Ref(rec);
    QueueInsert(&gThreadFreeQ, &rec->link);
done:
#if !TARGET_OS_MAC
    AtomicLeaveCritical(token);
#endif
    if (err != 0) {
        if (slots != 0)
            MemoryDeallocate(slots);
        if (rec != 0)
            _ThreadDispose(rec);
    }
    return err;
}

// FUNCTION: EVNOVA 0x00504723
static void _ThreadDispose(ThreadRec *rec)
{
    int32_t err;

    err = 0;
#if TARGET_OS_MAC
    if (rec->stack != 0) {
        if (AtomicMaskTest(&gThreadFlags, kThreadsVM))
            UnholdMemory(rec->stack, rec->stackBytes);
        MemoryDeallocate(rec->stack);
    }
#endif
    MemoryClear(&gThreadList[rec->index], sizeof(ThreadSlot));
    MemoryDeallocate(rec);
}

// FUNCTION: EVNOVA 0x0050474c
static ThreadRec *_ThreadRef2Ptr(void *ref)
{
    int32_t err;
    ThreadRec *rec;
    unsigned short index;
    unsigned short serial;

    err = 0;
    index = ((ULong)ref & 0xffff0000) >> 16;
    serial = (ULong)ref & 0xffff;
    rec = 0;
    ASSERT(index < gThreadCount);
    if (serial == gThreadList[index].serial)
        rec = gThreadList[index].rec;
    return rec;
}

// FUNCTION: EVNOVA 0x00504781
static void *_ThreadPtr2Ref(ThreadRec *rec)
{
    int32_t err;
    void *ref;

    err = 0;
    ref = 0;
    ASSERT(rec != 0);
    ref = (void *)(((ULong)rec->index << 16) | gThreadList[rec->index].serial);
    return ref;
}

// FUNCTION: EVNOVA 0x005047a6
static ThreadRec *_ThreadCurrent(void)
{
#if TARGET_OS_MAC
    return gSysThread ? gSysThread : gCurThread;
#else
    int32_t err;
    ThreadRec *rec;

    err = 0;
    rec = 0;
    rec = TlsGetValue(gThreadIndex);
    ASSERT_STATE(rec != 0);
    return rec;
#endif
}

// FUNCTION: EVNOVA 0x005047bb
static void _ThreadProtect(void)
{
#if TARGET_OS_MAC
    AtomicMaskApply(&gThreadFlags, kThreadsLocked);
#else
    AtomicEnterCritical(gThreadAtomic);
#endif
}

// FUNCTION: EVNOVA 0x005047c7
static void _ThreadUnprotect(void)
{
#if TARGET_OS_MAC
    AtomicMaskClear(&gThreadFlags, kThreadsLocked);
#else
    AtomicLeaveCritical(gThreadAtomic);
#endif
}
#endif

#if TARGET_OS_MAC && !TARGET_API_MAC_CARBON
static ThreadRec *_ThreadSuggest(void)
{
    ThreadRec *next = 0;
    ULongLong now = TimerGetMicroseconds();

    if (gSysThread != 0) {
        ULong used;

        used = now - gThreadRunSlice;
        if ((int32_t)(now - gThreadRunStart) >= kHeadroomMicros)
            next = &gAltThread;
        if (next == 0 && gSysThread != &gAltThread && !gSysThread->dead
            && used * gThreadRunCount < kSliceMicros)
            next = _ThreadReady(gSysThread, now) ? gSysThread : 0;
        if (next == 0) {
            while ((next = QueueRemove(&gThreadRunQ)) != 0) {
                if (_ThreadReady(next, now))
                    break;
                QueueInsert(&gThreadSysQ, &next->link);
            }
        }
        if (next == 0)
            next = &gAltThread;
        if (next != gSysThread)
            gThreadRunSlice = now;
    } else if (gCurThread == &gMainThread) {
        ULong n;
        ULong i;
        ULong count;

        count = QueueGetCount(&gThreadAppQ);
        i = 0;
        if (count < kScanMax)
            n = count;
        else
            n = kScanMax;
        for (; i < n && (next = QueueRemove(&gThreadAppQ)) != 0; i++) {
            if (_ThreadReady(next, now))
                break;
            QueueInsert(&gThreadAppQ, &next->link);
            next = 0;
        }
        if (next == 0) {
            next = &gMainThread;
            _ThreadReady(&gMainThread, now);
        }
    } else {
        next = &gMainThread;
        _ThreadReady(&gMainThread, now);
    }
    return next;
}

static unsigned char _ThreadReady(ThreadRec *t, ULongLong now)
{
    WaitRec *w;
    unsigned char run;
    ThreadRec *old;

    w = t->wait;
    run = 0;
    if (t->suspendCount == 0 && w == 0)
        run = 1;
    if (w != 0 && w->proc != 0) {
        old = _ThreadImpersonate(t);
        if ((w->result = w->proc(t->ref, t->arg, w->code, w->what)) != 0)
            run = 1;
        _ThreadImpersonate(old);
    }
    if (w != 0 && w->deadline <= now) {
        w->deadline = 0;
        run = 1;
    }
    return run;
}

#if TARGET_CPU_68K
static pascal void _ThreadTimer(ThreadTimer *timer : __A1)
{
    int32_t a5 = SetA5(timer->ref);

    DTInstall(&gThreadDefer);
    SetA5(a5);
}

static pascal void _ThreadDefer(int32_t appA5 : __A1)
{
    int32_t a5 = SetA5(appA5);
#else
void _ThreadTimer(void)
{
    DTInstall(&gThreadDefer);
}

void _ThreadDefer(void)
{
#endif
    int32_t saved;

    QueueTransfer(&gThreadRunQ, &gThreadSysQ);
    if (!AtomicMaskTest(&gThreadFlags, kThreadsLocked) && !QueueIsEmpty(&gThreadRunQ)) {
        SLEnterInterrupt();
        saved = *(int32_t *)kStkLowPt;
        *(int32_t *)kStkLowPt = 0;
        gThreadRunCount = QueueGetCount(&gThreadRunQ);
        if (gThreadRunCount > kTableMax)
            gThreadRunCount = kTableMax;
        gThreadRunStart = gThreadRunSlice = TimerGetMicroseconds();
        gSysThread = &gAltThread;
        ThreadYield();
        gSysThread = 0;
        gThreadRunCount = 0;
        gThreadRunStart = 0;
        gThreadRunSlice = 0;
        *(int32_t *)kStkLowPt = saved;
        SLLeaveInterrupt();
    }
    PrimeTime((QElemPtr)&gThreadTimer, AtomicMaskTest(&gThreadFlags, kThreadsLocked) ? kPeriodBusy
              : kPeriodNormal);
#if TARGET_CPU_68K
    SetA5(a5);
#endif
}

static ThreadRec *_ThreadImpersonate(ThreadRec *t)
{
    ThreadRec *old;

    if (gSysThread != 0) {
        old = gSysThread;
        gSysThread = t;
    } else {
        old = gCurThread;
        gCurThread = t;
    }
    return old;
}

#if TARGET_CPU_68K
/* BUG: with a list QueueInsert's arguments are in the wrong order and stay on the stack */
static asm void _ThreadSwitch(ThreadRec *from : __A0, ThreadRec *to : __A1, MutexList *list : __D0)
{
    move.l  (sp)+, d2
    move.l  kStkLowPt, 0x3c(a0)
    clr.l   kStkLowPt
    move.l  kCurStackBase, 0x40(a0)
    move.l  kHeapEnd, 0x44(a0)
    move.l  kApplLimit, 0x48(a0)
    move.l  kHiHeapMark, 0x4c(a0)
    movem.l d2-d7/a2-a7, 0x50(a0)
    movem.l 0x50(a1), d2-d7/a2-a7
    move.l  0x4c(a1), kHiHeapMark
    move.l  0x48(a1), kApplLimit
    move.l  0x44(a1), kHeapEnd
    move.l  0x40(a1), kCurStackBase
    move.l  0x3c(a1), kStkLowPt
    move.l  d2, -(sp)
    tst.l   d0
    beq     done
    move.l  d0, -(sp)
    move.l  a0, -(sp)
    jsr     QueueInsert
done:
    rts
}
#else
/* hand assembly: _ThreadSwitch is an entry inside this frame, running on its caller's r30 and r31 */
extern void _savef14(void);
extern void _restf14(void);

asm void _ThreadSwitchFrame(ThreadRec *from, ThreadRec *to, MutexList *list)
{
    nofralloc
    mflr    r0
    mr      r11, r1
    bl      _savef14
    stw     r31, -148(r1)
    stw     r30, -152(r1)
    stw     r29, -156(r1)
    stw     r0, 8(r1)
    stwu    r1, -224(r1)
    mr      r31, r1
    mr      r31, r3
    mr      r30, r4
    mr      r29, r5
    entry static _ThreadSwitch
    mflr    r0
    stw     r0, 8(r1)
    mfcr    r0
    stw     r0, 4(r1)
    lwz     r0, kStkLowPt(r0)
    stw     r0, 0x40(r31)
    li      r0, 0
    stw     r0, kStkLowPt(r0)
    lwz     r0, kCurStackBase(r0)
    stw     r0, 0x44(r31)
    lwz     r0, kHeapEnd(r0)
    stw     r0, 0x48(r31)
    lwz     r0, kApplLimit(r0)
    stw     r0, 0x4c(r31)
    lwz     r0, kHiHeapMark(r0)
    stw     r0, 0x50(r31)
    stw     r1, 0x54(r31)
    stw     r2, 0x58(r31)
    stmw    r11, 0x5c(r31)
    stfd    f14, 0xac(r31)
    stfd    f15, 0xb4(r31)
    stfd    f16, 0xbc(r31)
    stfd    f17, 0xc4(r31)
    stfd    f18, 0xcc(r31)
    stfd    f19, 0xd4(r31)
    stfd    f20, 0xdc(r31)
    stfd    f21, 0xe4(r31)
    stfd    f22, 0xec(r31)
    stfd    f23, 0xf4(r31)
    stfd    f24, 0xfc(r31)
    stfd    f25, 0x104(r31)
    stfd    f26, 0x10c(r31)
    stfd    f27, 0x114(r31)
    stfd    f28, 0x11c(r31)
    stfd    f29, 0x124(r31)
    stfd    f30, 0x12c(r31)
    stfd    f31, 0x134(r31)
    lfd     f14, 0xac(r30)
    lfd     f15, 0xb4(r30)
    lfd     f16, 0xbc(r30)
    lfd     f17, 0xc4(r30)
    lfd     f18, 0xcc(r30)
    lfd     f19, 0xd4(r30)
    lfd     f20, 0xdc(r30)
    lfd     f21, 0xe4(r30)
    lfd     f22, 0xec(r30)
    lfd     f23, 0xf4(r30)
    lfd     f24, 0xfc(r30)
    lfd     f25, 0x104(r30)
    lfd     f26, 0x10c(r30)
    lfd     f27, 0x114(r30)
    lfd     f28, 0x11c(r30)
    lfd     f29, 0x124(r30)
    lfd     f30, 0x12c(r30)
    lfd     f31, 0x134(r30)
    lmw     r11, 0x5c(r30)
    lwz     r2, 0x58(r30)
    lwz     r1, 0x54(r30)
    lwz     r0, 0x50(r30)
    stw     r0, kHiHeapMark(r0)
    lwz     r0, 0x4c(r30)
    stw     r0, kApplLimit(r0)
    lwz     r0, 0x48(r30)
    stw     r0, kHeapEnd(r0)
    lwz     r0, 0x44(r30)
    stw     r0, kCurStackBase(r0)
    lwz     r0, 0x40(r30)
    stw     r0, kStkLowPt(r0)
    cmpwi   r5, 0
    beq     L3b0
    stwu    r1, -96(r1)
    mr      r4, r3
    mr      r3, r5
    bl      QueueInsert
    nop
    addi    r1, r1, 96
L3b0:
    mr      r3, r11
    mr      r4, r12
    lwz     r0, 4(r1)
    mtcrf   0xff, r0
    lwz     r0, 8(r1)
    mtlr    r0
    lwz     r0, 0xe8(r1)
    lwz     r1, 0(r1)
    mr      r11, r1
    bl      _restf14
    mtlr    r0
    lwz     r31, -148(r1)
    lwz     r30, -152(r1)
    lwz     r29, -156(r1)
    blr
}
#endif

#endif
