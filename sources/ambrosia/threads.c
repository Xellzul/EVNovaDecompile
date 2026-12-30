/* threads, mutexes and critical sections */
#include "burgertypes.h"
#include "burger.h"
#include "aterrors.h"
#include "burgerplat.h"
#include "win32.h"

#define kMainThreadRef      (void *)1
#define kThreadMutexMagic   0xdeadbeef

typedef struct WaitRec {
    void *(*proc)(void *ref, void *arg, ULong code, void *what);
    void *what;
    unsigned short code;
    unsigned short unkA; /* unused */
    void *result;
    ULongLong deadline;
} WaitRec;

typedef struct ThreadRec {
    MutexNode link;
    ULong unk10;  /* stand-in: only the size and the place are known */
    void (*proc)(struct ThreadRec *rec, void *arg);
    void *arg;
    WaitRec *wait;
    void *ref;    /* its place in gThreadList and the place's serial number */
    unsigned short index;
    unsigned char running;
    unsigned char dead;
    void *thread;
    struct ThreadMutex *owned;
    ULong stackBytes;
} ThreadRec;

typedef struct ThreadMutex {
    ULong magic;
    struct ThreadMutex *next;
    void *handle;
} ThreadMutex;

typedef struct ThreadSlot {
    ThreadRec *rec;
    unsigned short serial;
    unsigned short unk6; /* as WaitRec's */
} ThreadSlot;

typedef struct Critical {
    ULong magic;
    void *section;
    unsigned char live;
} Critical;

ULong gThreadIndex = TLS_OUT_OF_INDEXES;       /* 0x00578740 record TLS index */
static MutexList gThreadFreeQ;                 /* 0x00867d84 spare */
static MutexList gThreadAppQ;                  /* 0x00867d74 running */
static MutexList gThreadSysQ;                  /* 0x00867d64 running */
static MutexList gThreadRunQ;                  /* 0x00867d54 */
ThreadRec gMainThread;                         /* 0x0086ffb0 main thread */
static LockData gThreadAtomic;                 /* 0x00867d44 */
ULong gThreadFlags;                            /* 0x00870178 state bits */
static ThreadMutex *gMutexList;                /* 0x00867d40 */
static ULong gThreadCount;                     /* 0x00867d3c slot count */
static ThreadSlot *gThreadList;                /* 0x00867d38 slot table */

void ThreadsPostflight(void);
int32_t ThreadDispose(void *ref);
int32_t MutexDispose(void *ref);
unsigned char MutexRequest(void *ref);
static void _MutexMove(void *ref, ThreadMutex **from, ThreadMutex **to);
static int32_t _ThreadCreate(ULong stackSize);
static void _ThreadDispose(ThreadRec *rec);
static ThreadRec *_ThreadRef2Ptr(void *ref);
static void *_ThreadPtr2Ref(ThreadRec *rec);
static ThreadRec *_ThreadCurrent(void);
static void _ThreadProtect(void);
static void _ThreadUnprotect(void);
static ULong gCriticalIndex = -1;           /* 0x00578744 thread TLS index */

// FUNCTION: EVNOVA 0x00504026
int32_t ThreadsPreflight(ULong count, ULong stackSize)
{
    int32_t err;

    err = 0;
    ASSERT_STATE(gPlatformOpen);
    ASSERT_STATE(!AtomicMaskTest(&gThreadFlags, kThreadsClosing));
    if (stackSize < kMinStack)
        stackSize = kMinStack;
    if (!AtomicMaskApply(&gThreadFlags, kThreadsMain)) {
        MemoryClear(&gMainThread, sizeof(ThreadRec));
        gMainThread.ref = kMainThreadRef;
    }
    if (!AtomicMaskTest(&gThreadFlags, kThreadsOpen)) {
        THROW_ERR(QueueCreate(&gThreadFreeQ));
        THROW_ERR(QueueCreate(&gThreadAppQ));
        THROW_ERR(QueueCreate(&gThreadSysQ));
        THROW_ERR(QueueCreate(&gThreadRunQ));
        THROW_IF((gThreadList = MemoryAllocateClear(sizeof(ThreadSlot))) == 0, kATErrNoMemory);
        gThreadList[0].rec = &gMainThread;
        gThreadList[0].serial = 1;
        gThreadCount = 1;
        if (gThreadIndex == TLS_OUT_OF_INDEXES) {
            THROW_IF_AS((gThreadIndex = TlsAlloc()) == TLS_OUT_OF_INDEXES, GetLastError(), kATErrUnexpected);
            THROW_IF_AS(TlsSetValue(gThreadIndex, &gMainThread) == 0, GetLastError(), kATErrUnexpected);
        }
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

// FUNCTION: EVNOVA 0x00504287
int32_t ThreadDispose(void *ref)
{
    ThreadRec *rec;
    int32_t err;
    MutexNode *node;

    rec = _ThreadRef2Ptr(ref);
    err = 0;
    THROW_IF(rec == 0, kATErrNotFound);
    ASSERT_STATE(gPlatformOpen);
    ASSERT_STATE(AtomicMaskTest(&gThreadFlags, kThreadsOpen)
                 || AtomicMaskTest(&gThreadFlags, kThreadsClosing));
    ASSERT(rec != &gMainThread);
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
    gThreadList[rec->index].serial++;
    rec->ref = 0;
    node = 0;
    if (node == 0)
        node = QueueExtract(&gThreadAppQ, &rec->link);
    if (node == 0)
        node = QueueExtract(&gThreadSysQ, &rec->link);
    if (node == 0)
        node = QueueExtract(&gThreadRunQ, &rec->link);
    if (node != 0)
        QueueInsert(&gThreadFreeQ, node);
done:
    return err;
}

// FUNCTION: EVNOVA 0x005043a1
int32_t MutexDispose(void *ref)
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
    ASSERT_STATE(m->handle != 0);
    THROW_IF(!MutexRequest(ref), kATErrBadState); /* BUG: done unprotects what is not protected yet */
    _ThreadProtect();
    if (m->handle != 0) {
        TRACE_IF_TEXT(CloseHandle(m->handle) == 0, GetLastError(), 0);
        err = 0;
        m->handle = 0;
        _MutexMove(ref, &gMutexList, 0);
    }
done:
    _ThreadUnprotect();
    if (err == 0)
        MemoryClear(m, sizeof(LockData));
    return err;
}

// FUNCTION: EVNOVA 0x00504432
unsigned char MutexRequest(void *ref)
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
done:
    return got;
}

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

// FUNCTION: EVNOVA 0x005044ce
int32_t CriticalCreate(void *lock)
{
    Critical *m;
    int32_t err;

    m = lock;
    err = 0;
    ASSERT(lock != 0);
    ASSERT_STATE(gPlatformOpen);
    ASSERT_STATE(m->magic != kMutexMagic);
    MemoryClear(m, sizeof(LockData));
    m->magic = kMutexMagic;
    if (gCriticalIndex == -1) {
        THROW_IF_AS((gCriticalIndex = TlsAlloc()) == -1, GetLastError(), kATErrUnexpected);
    }
    THROW_IF_AS((m->section = MemoryAllocateClear(sizeof(CRITICAL_SECTION))) == 0, GetLastError(), kATErrNoMemory);
    InitializeCriticalSection(m->section);
    m->live = 1;
done:
    if (err != 0)
        CriticalDispose(lock);
    return err;
}

// FUNCTION: EVNOVA 0x0050454f
int32_t CriticalDispose(void *lock)
{
    Critical *m;
    int32_t err;

    m = lock;
    err = 0;
    ASSERT(lock != 0);
    ASSERT_STATE(gPlatformOpen);
    ASSERT_STATE(gCriticalIndex != -1);

    ASSERT_STATE(m->magic == 0 || m->magic == kMutexMagic);
    if (m->live != 0 && m->section != 0) {
        DeleteCriticalSection(m->section);
        m->live = 0;
    }
    if (m->section != 0) {
        MemoryDeallocate(m->section);
        m->section = 0;
    }
    MemoryClear(m, sizeof(LockData));
    return err;
}

// FUNCTION: EVNOVA 0x00504592
void CriticalEnter(void *lock)
{
    Critical *m;
    int32_t err;
    int32_t depth;

    m = lock;
    err = 0;
    ASSERT(lock != 0);
    ASSERT_STATE(m->magic == kMutexMagic);

    ASSERT_STATE(gCriticalIndex != -1);
    ASSERT_STATE(m->section != 0);
    ASSERT_STATE(m->live);
    EnterCriticalSection(m->section);
    depth = (int32_t)TlsGetValue(gCriticalIndex);
    TRACE_IF_TEXT(TlsSetValue(gCriticalIndex, (void *)(depth + 1)) == 0, GetLastError(), 0);
}

// FUNCTION: EVNOVA 0x005045cc
void CriticalLeave(void *lock)
{
    Critical *m;
    int32_t err;
    int32_t depth;

    m = lock;
    err = 0;
    ASSERT(lock != 0);
    ASSERT_STATE(m->magic == kMutexMagic);

    ASSERT_STATE(gCriticalIndex != -1);
    ASSERT_STATE(m->section != 0);
    ASSERT_STATE(m->live);
    ASSERT_STATE(TlsGetValue(gCriticalIndex) != 0);
    if ((depth = (int32_t)TlsGetValue(gCriticalIndex)) != 0)
        TRACE_IF_TEXT(TlsSetValue(gCriticalIndex, (void *)(depth - 1)) == 0, GetLastError(), 0);
    LeaveCriticalSection(m->section);
}

// FUNCTION: EVNOVA 0x00504616
unsigned char _ThreadCheckCritical(void)
{
    int32_t err;
    unsigned char held;

    err = 0;
    held = 0;
    if (gCriticalIndex != -1) {
        held = TlsGetValue(gCriticalIndex) != 0 ? 1 : 0;
    }
    return held;
}

// FUNCTION: EVNOVA 0x0050463d
static int32_t _ThreadCreate(ULong stackSize)
{
    int32_t err;
    ThreadRec *rec;
    ThreadSlot *slots;
    ThreadSlot *old;
    LockData token;

    err = 0;
    rec = 0;
    slots = 0;
    old = 0;
    AtomicEnterCritical(token);
    THROW_IF((rec = MemoryAllocateClear(sizeof(ThreadRec))) == 0, kATErrNoMemory);
    rec->index = gThreadCount;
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
    AtomicLeaveCritical(token);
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
    int32_t err;
    ThreadRec *rec;

    err = 0;
    rec = 0;
    rec = TlsGetValue(gThreadIndex);
    ASSERT_STATE(rec != 0);
    return rec;
}

// FUNCTION: EVNOVA 0x005047bb
static void _ThreadProtect(void)
{
    AtomicEnterCritical(gThreadAtomic);
}

// FUNCTION: EVNOVA 0x005047c7
static void _ThreadUnprotect(void)
{
    AtomicLeaveCritical(gThreadAtomic);
}
