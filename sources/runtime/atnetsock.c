// COMPILE: -opt level=2,intrinsics,space -enum min -align 8 -Cpp_exceptions off
// COMPILER: mwccsym2 2.4.7 build 335 + MSL 2001
// COMPILE-WHY: AmbrosiaTools' line
/* socket events, packet pools, and the lists of all sockets */

#include "burgertypes.h"
#include "burger.h"
#include "aterrors.h"
#include "burgerplat.h"
#include "atfilestr.h"
#if !TARGET_OS_MAC
#include "win32.h"
#endif

#define kNetProcBits ((NetProc)-1)

#if TARGET_OS_MAC /* Windows has the six hooks in reggie.c */
NetSocket *gResolverList = 0;
NetSocket *gDatagramList = 0;
NetSocket *gStreamList = 0;
unsigned char (*gReggieSendFailedProc)(NetSocket *s, const NetAddress *from) = 0;
#if NOVA_VER <= 10006
int32_t (*gNT_ProbePreJoin)(NetSocket *s, ULong wait, NetAddress *server,
                            const NetAddress *address, NetAddress *out) = 0;
#else
unsigned char (*gReggiePrejoinProc)(NetSocket *s, const NetAddress *local,
                                  const NetAddress *from) = 0;
#endif
unsigned char (*gReggiePacketProc)(NetSocket *s, const char *data, ULong length,
                               const NetAddress *from) = 0;
unsigned char (*gReggieSharedProc)(NetSocket *s) = 0;
int32_t (*gNT_MatchedProc)(NetSocket *s, const NetAddress *peer) = 0;
int32_t (*gNT_InvitedProc)(NetSocket *s, const NetAddress *peer) = 0;
#else
NetSocket *gResolverList;                        /* 0x008707c8 */
NetSocket *gDatagramList;                        /* 0x008705dc */
NetSocket *gStreamList;                          /* 0x008700c0 */
#endif

/* with kNetProcBits the event is a bit in the word at `refcon' */
// FUNCTION: EVNOVA 0x00528db4
void NetworkMakeCallback(NetProc proc, void *refcon, NetSocket *s, unsigned short event)
{
    int32_t err;

    err = 0;
    if (proc == kNetProcBits)
        AtomicMaskApply(refcon, event);
    else if (proc != 0)
        proc(s, refcon, event);
}

#define kPacketStream   1
#define kPacketDatagram 2
#define kPacketBuffer   3
#define kStreamMinimum  536
#define kDatagramHeader 288
#define kBufferHeader   28
#define kPacketsMax     1000

typedef struct NetNode {
    MutexNode link;
    void *refcon;
    ULong size;
} NetNode;

#if NOVA_VER <= 10008
#define ClearNode(n) MemoryClear((n), sizeof(MutexNode))
#else
#define ClearNode(n) (MemoryClear((n), sizeof(MutexNode)), (n)->refcon = 0)
#endif

// FUNCTION: EVNOVA 0x00528ded
int32_t NetworkQueueFill(MutexList *list, unsigned short kind, ULong count, ULong size)
{
    ULong bytes;
    ULong type;
    int32_t err;
    NetNode *node;

    err = 0;
    bytes = size;
    node = 0;
    ASSERT(list != 0);
    ASSERT(kind == kPacketStream || kind == kPacketDatagram || kind == kPacketBuffer);
    ASSERT(kind == kPacketStream || size != 0);
    ASSERT(count <= kPacketsMax);
    switch (type = kind) {
    case kPacketStream:
        if (size < kStreamMinimum)
            size = kStreamMinimum;
        while (count--) {
            node = MemoryAllocate(size);
            THROW_IF(node == 0, kATErrNoMemory);
            ClearNode(node);
            QueueInsert(list, &node->link);
        }
        break;
    case kPacketDatagram:
        size += kDatagramHeader;
        while (count--) {
            node = MemoryAllocate(size);
            THROW_IF(node == 0, kATErrNoMemory);
            ClearNode(node);
            ((NetPacket *)node)->capacity = bytes;
            QueueInsert(list, &node->link);
        }
        break;
    case kPacketBuffer:
        size += kBufferHeader;
        while (count--) {
            node = MemoryAllocate(size);
            THROW_IF(node == 0, kATErrNoMemory);
            ClearNode(node);
            node->size = bytes;
            QueueInsert(list, &node->link);
        }
        break;
    }
done:
    return err;
}

// FUNCTION: EVNOVA 0x00528ed4
void NetworkQueueEmpty(MutexList *list)
{
    int32_t err;

    err = 0;
    ASSERT(list != 0);
    QueueEmpty(list);
}

// FUNCTION: EVNOVA 0x00528ee3
void *NetworkQueuePoll(MutexList *list)
{
    int32_t err;
    MutexNode *result;

    err = 0;
    result = 0;
    ASSERT(list != 0);
    result = QueueRemove(list);
    return result;
}

#define kWaitSliceMs    20
#define kMsPerSecond    1000
#define kWaitMax        3600

/* the idle procedures run meanwhile */
// FUNCTION: EVNOVA 0x00528ef6
void *NetworkQueueWait(MutexList *list, ULong seconds)
{
    int32_t err;
    MutexNode *node;
    ULongLong now;
    ULongLong deadline;

    err = 0;
    node = 0;
    ASSERT(list != 0);
    ASSERT(seconds <= kWaitMax);
    node = QueueRemove(list);
    if (node == 0) {
        now = TimerGetMilliseconds();
        deadline = now + seconds * kMsPerSecond;
        for (; now <= deadline; now = TimerGetMilliseconds()) {
#if TARGET_OS_MAC
            if (SystemMacOSXOrLater())
                SystemIdle();
            else
                SystemYield();
#else
            SleepEx(deadline - now < kWaitSliceMs ? deadline - now : kWaitSliceMs, 1);
            SystemIdle();
#endif
            node = QueueRemove(list);
            if (node != 0)
                break;
        }
    }
    return node;
}

/* a socket may leave its list meanwhile */
// FUNCTION: EVNOVA 0x00528fd5
void _EndpointTickleAll(void)
{
    NetSocket **link;
    NetSocket *s;
    int32_t err;

    err = 0;
    link = 0;
    s = 0;
    link = &gResolverList;
    while ((s = *link) != 0) {
        ResolverTickle(*link);
        if (s == *link)
            link = &(*link)->next;
    }
    link = &gDatagramList;
    while ((s = *link) != 0) {
        DatagramTickle(*link);
        if (s == *link)
            link = &(*link)->next;
    }
    link = &gStreamList;
    while ((s = *link) != 0) {
        StreamTickle(*link);
        if (s == *link)
            link = &(*link)->next;
    }
}

// FUNCTION: EVNOVA 0x0052903e
void _EndpointDisposeAll(void)
{
    NetSocket *s;
    int32_t err;

    err = 0;
    s = 0;
    while ((s = gResolverList) != 0) {
        ResolverClose(s);
        ResolverDispose(s);
    }
    while ((s = gDatagramList) != 0) {
        DatagramClose(s, 0);
        DatagramDispose(s);
    }
    while ((s = gStreamList) != 0) {
        StreamClose(s, 0);
        StreamDispose(s);
    }
}

// FUNCTION: EVNOVA 0x0052909d
void _EndpointRegister(NetSocket *s, unsigned short kind)
{
    LockData token;
    NetSocket **head;
    int32_t err;

    err = 0;
    head = 0;
    ASSERT(s != 0);
    switch (kind) {
    case kListResolver:
        head = &gResolverList;
        break;
    case kListDatagram:
        head = &gDatagramList;
        break;
    case kListStream:
        head = &gStreamList;
        break;
    default:
        ASSERT_FAIL(kATErrBadParameter);
    }
    ASSERT_STATE(s->next == 0);
    ASSERT_STATE(*head != s);
    AtomicEnterCritical(token);
    s->next = *head;
    *head = s;
    AtomicLeaveCritical(token);
}

// FUNCTION: EVNOVA 0x005290f5
void _EndpointUnregister(NetSocket *s, unsigned short kind)
{
    LockData token;
    NetSocket **link;
    int32_t err;

    err = 0;
    link = 0;
    ASSERT(s != 0);
    switch (kind) {
    case kListResolver:
        link = &gResolverList;
        break;
    case kListDatagram:
        link = &gDatagramList;
        break;
    case kListStream:
        link = &gStreamList;
        break;
    default:
        ASSERT_FAIL(kATErrBadParameter);
    }
    AtomicEnterCritical(token);
    for (; *link != 0 && *link != s; link = &(*link)->next)
        ;
    if (*link != 0) {
        *link = s->next;
        s->next = 0;
    }
    AtomicLeaveCritical(token);
}
