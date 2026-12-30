// COMPILE: -opt level=2,intrinsics,space -enum min -align 8 -Cpp_exceptions off
// COMPILER: mwccsym2 2.4.7 build 335 + MSL 2001
// COMPILE-WHY: AmbrosiaTools' line
// WIN106 ORDER: SimpleResolve, SimpleSend last
/* streams cut into frames, and Windows' datagram and stream sockets, each with a thread to send and one to
   receive */

#include <string.h>

#include "burgertypes.h"
#include "burger.h"
#include "ambrosia.h"
#include "burgerplat.h"
#include "atfilestr.h"

#if !TARGET_OS_MAC
#include "win32.h"
#endif

static void BufferedStreamCallback(NetSocket *s, void *refcon, unsigned short event);
static void BufferedGatherData(NetSocket *s, NetFramed *w, NetChunk **cur, MutexList *queue,
                               MutexList *out, unsigned char flush);
static ULong BufferedScanData(NetFramed *w, NetChunk *chunk, unsigned char expedited);
static int32_t BufferedBreakOnCRorLF(const char *buf, ULong n);
static int32_t BufferedBreakOnCRLF(const char *buf, ULong n);
static int32_t BufferedBreakOnNull(const char *buf, ULong n);
int32_t _DatagramConnResetControl(void *ref, unsigned char enable);
#if !TARGET_OS_MAC
DWORD __stdcall _DatagramRecvThread(void *param);
DWORD __stdcall _DatagramSendThread(void *param);
DWORD __stdcall _StreamRecvThread(void *param);
DWORD __stdcall _StreamSendThread(void *param);
#endif
int32_t _StreamConnected(void *ref);
int32_t _StreamHasPending(void *ref);
void _StreamPeerClosed(void *ref, unsigned short event);
int32_t _StreamReceive(void *ref);

/* a stream cut into frames: received chunks become whole frames on the caller's two output lists */

#define kLengthBytes        4
#define kFlagNoBuffers      0
#define kFlagPeerClosed     1
#define kFlagFailed         2
#define kNodeBytes          16

#define kFrameLine          ((FrameProc)-1)
#define kFrameCrLf          ((FrameProc)-2)
#define kFrameNul           ((FrameProc)-3)
#define kFrameChunk         ((FrameProc)-4)
#define kFrameLength        ((FrameProc)-5)

#define FNOTIFY(w, s, event) NetworkMakeCallback((w)->proc, (w)->refcon, (s), (event))

#if TARGET_OS_MAC || NOVA_VER > 10006
// FUNCTION: EVNOVA 0x0052961c
NetStream *StreamCreateBuffered(NetStackID stack, void *refcon, NetProc proc, FrameProc frame,
                        MutexList *sentList, MutexList *freeList, MutexList *outList,
                        MutexList *expeditedOut)
{
    int32_t err;
    NetFramed *w;
    NetStream *s;

    err = 0;
    w = 0;
    s = 0;
    ASSERT(sentList != 0);
    ASSERT(freeList != 0);
    ASSERT(outList != 0);
    ASSERT(expeditedOut != 0);
    THROW_IF((w = MemoryAllocate(sizeof(NetFramed))) == 0, kATErrNoMemory);
    MemoryClear(w, sizeof(NetFramed));
    w->refcon = refcon;
    w->frame = frame;
    w->proc = proc;
    w->freeList = freeList;
    w->outList = outList;
    w->expeditedOut = expeditedOut;
    MemoryClear(&w->queue, sizeof(MutexList));
    MemoryClear(&w->expeditedQueue, sizeof(MutexList));
    THROW_ERR(QueueCreate(&w->queue));
    THROW_ERR(QueueCreate(&w->expeditedQueue));
    THROW_IF((s = StreamCreate(stack, w, BufferedStreamCallback, sentList, freeList, &w->queue,
                               &w->expeditedQueue)) == 0, kATErrNoMemory);
done:
    if (err != 0) {
        if (w != 0) {
            QueueDispose(&w->queue);
            QueueDispose(&w->expeditedQueue);
            MemoryDeallocate(w);
        }
        if (s != 0)
            StreamDispose(s);
        s = 0;
    }
    return s;
}
#endif

/* a stream that waits for buffers counts as connected */
// FUNCTION: EVNOVA 0x0052970b
unsigned short BufferedStreamStatus(NetSocket *s, unsigned short state)
{
    NetProc proc;
    void *refcon;
    int32_t err;
    NetFramed *w;

    err = 0;
    proc = 0;
    refcon = 0;
    w = 0;
    ASSERT(s != 0);
    EndpointGetCallback(s, &proc, &refcon);
    if (proc == BufferedStreamCallback && (w = refcon) != 0 &&
        AtomicMaskTest(&w->flags, kFlagNoBuffers))
        state = kStateOpen;
    return state;
}

/* kNetEventPeerClosed and kNetEventFailed are held back while there are no buffers */
// FUNCTION: EVNOVA 0x00529768
static void BufferedStreamCallback(NetSocket *s, void *refcon, unsigned short event)
{
    NetFramed *w = refcon;
    int32_t err = 0;
    char token[16]; /* a LockData */
    NetProc proc;
    void *owner;
    unsigned char flush;

    ASSERT(s != 0);
    ASSERT(refcon != 0);
    switch (event) {
    case kNetEventClosed:
        if (w->partial != 0) {
            QueueInsert(w->freeList, &w->partial->link);
            w->partial = 0;
        }
        if (w->expeditedPartial != 0) {
            QueueInsert(w->freeList, &w->expeditedPartial->link);
            w->expeditedPartial = 0;
        }
        QueueTransfer(w->freeList, &w->queue);
        QueueTransfer(w->freeList, &w->expeditedQueue);
        w->flags = 0;
        FNOTIFY(w, s, event);
        break;
    case kNetEventTickle:
        FNOTIFY(w, s, event);
        if (QueueIsEmpty(w->freeList) == 0 && AtomicMaskClear(&w->flags, kFlagNoBuffers) != 0) {
            AtomicEnterCritical(token);
            flush = AtomicMaskTest(&w->flags, kFlagPeerClosed) != 0 ||
                    AtomicMaskTest(&w->flags, kFlagFailed) != 0;
            BufferedGatherData(s, w, &w->partial, &w->queue, w->outList, flush);
            BufferedGatherData(s, w, &w->expeditedPartial, &w->expeditedQueue, w->expeditedOut, flush);
            AtomicLeaveCritical(token);
            if (AtomicMaskTest(&w->flags, kFlagNoBuffers) == 0) {
                if (AtomicMaskClear(&w->flags, kFlagPeerClosed) != 0)
                    FNOTIFY(w, s, kNetEventPeerClosed);
                if (AtomicMaskClear(&w->flags, kFlagFailed) != 0)
                    FNOTIFY(w, s, kNetEventFailed);
            }
        }
        break;
    case kNetEventDisposed:
        QueueDispose(&w->queue);
        QueueDispose(&w->expeditedQueue);
        proc = w->proc;
        owner = w->refcon;
        MemoryDeallocate(w);
        NetworkMakeCallback(proc, owner, s, event);
        break;
    case kNetEventReceived:
        BufferedGatherData(s, w, &w->partial, &w->queue, w->outList, 0);
        break;
    case kNetEventExpedited:
        BufferedGatherData(s, w, &w->expeditedPartial, &w->expeditedQueue, w->expeditedOut, 0);
        break;
    case kNetEventNeedBuffers:
        FNOTIFY(w, s, event);
        if (QueueIsEmpty(w->freeList) != 0)
            AtomicMaskApply(&w->flags, kFlagNoBuffers);
        break;
    case kNetEventPeerClosed:
    case kNetEventFailed:
        if (AtomicMaskTest(&w->flags, kFlagNoBuffers) == 0) {
            AtomicEnterCritical(token);
            BufferedGatherData(s, w, &w->partial, &w->queue, w->outList, 1);
            BufferedGatherData(s, w, &w->expeditedPartial, &w->expeditedQueue, w->expeditedOut, 1);
            AtomicLeaveCritical(token);
        }
        if (AtomicMaskTest(&w->flags, kFlagNoBuffers) == 0) {
            FNOTIFY(w, s, event);
        } else if (event == kNetEventPeerClosed) {
            AtomicMaskApply(&w->flags, kFlagPeerClosed);
        } else if (event == kNetEventFailed) {
            AtomicMaskApply(&w->flags, kFlagFailed);
        }
        break;
    case kNetEventAborted:
        AtomicEnterCritical(token);
        BufferedGatherData(s, w, &w->partial, &w->queue, w->outList, 1);
        BufferedGatherData(s, w, &w->expeditedPartial, &w->expeditedQueue, w->expeditedOut, 1);
        AtomicLeaveCritical(token);
        FNOTIFY(w, s, event);
        break;
    default:
        FNOTIFY(w, s, event);
        break;
    }
}

/* a whole frame goes to `out', a short one borrows from the next chunk, a long one is split into a free chunk
   */
// FUNCTION: EVNOVA 0x00529a96
static void BufferedGatherData(NetSocket *s, NetFramed *w, NetChunk **cur, MutexList *queue,
                  MutexList *out, unsigned char flush)
{
    NetChunk *piece;
    ULong n;
    NetChunk *spare;
    ULong tail;
    unsigned short event;
    unsigned char expedited;
    int32_t err;

    expedited = AsByte(cur == &w->expeditedPartial);
    event = !expedited ? kNetEventReceived : kNetEventExpedited;
    err = 0;
    ASSERT(s != 0);
    ASSERT(w != 0);
    ASSERT(cur != 0);
    ASSERT(queue != 0);
    ASSERT(out != 0);
    if (*cur == 0)
        *cur = NetworkQueuePoll(queue);
    spare = 0;
    while (*cur != 0) {
        n = BufferedScanData(w, *cur, expedited);
        if (n > (*cur)->size)
            n = (*cur)->size;
        ASSERT_STATE(n != 0);
        if (n == (*cur)->length) {
            QueueInsert(out, &(*cur)->link);
            FNOTIFY(w, s, event);
            if (spare != 0) {
                *cur = spare;
                spare = 0;
            } else {
                *cur = NetworkQueuePoll(queue);
            }
        } else if (n < (*cur)->length) {
            piece = NetworkQueuePoll(w->freeList);
            if (piece == 0 && AtomicMaskApply(&w->flags, kFlagNoBuffers) == 0) {
                FNOTIFY(w, s, kNetEventNeedBuffers);
                piece = NetworkQueuePoll(w->freeList);
            }
            if (piece != 0) {
                AtomicMaskClear(&w->flags, kFlagNoBuffers);
                MemoryCopy(piece->data, (*cur)->data, piece->length = n);
                QueueInsert(out, &piece->link);
                FNOTIFY(w, s, event);
                MemoryMove((*cur)->data, (*cur)->data + n, (*cur)->length -= n);
            } else if (spare != 0) {
                tail = (*cur)->length - n;
                ASSERT_STATE(spare->length + tail <= spare->size);
                MemoryMove(spare->data + tail, spare->data, spare->length);
                MemoryCopy(spare->data, (*cur)->data + n, tail);
                (*cur)->length = n;
                spare->length += tail;
                QueueInsert(out, &(*cur)->link);
                FNOTIFY(w, s, event);
                *cur = spare;
                spare = 0;
            } else {
                break;
            }
        } else {
            if (spare == 0) {
                spare = NetworkQueuePoll(queue);
                if (spare == 0)
                    break;
                ASSERT_STATE(spare->length != 0);
            }
            n = (*cur)->size - (*cur)->length;
            if (n > spare->length)
                n = spare->length;
            MemoryCopy((*cur)->data + (*cur)->length, spare->data, n);
            MemoryMove(spare->data, spare->data + n, spare->length - n);
            (*cur)->length += n;
            spare->length -= n;
            if (spare->length == 0) {
                QueueInsert(w->freeList, &spare->link);
                spare = 0;
            }
        }
    }
    if (flush != 0 && AtomicMaskTest(&w->flags, kFlagNoBuffers) == 0) {
        ASSERT_STATE(QueueIsEmpty(queue));
        if (*cur != 0) {
            QueueInsert(out, &(*cur)->link);
            *cur = 0;
            FNOTIFY(w, s, event);
        }
    }
    ASSERT_STATE(spare == 0);
}

/* at most the chunk's size; a length prefix is in host order and counts itself */
// FUNCTION: EVNOVA 0x00529d86
static ULong BufferedScanData(NetFramed *w, NetChunk *chunk, unsigned char expedited)
{
    int32_t err;
    ULong n;

    err = 0;
    n = chunk->size;
    ASSERT(w != 0);
    ASSERT(chunk != 0);
    if (w->frame == kFrameLine) {
        n = BufferedBreakOnCRorLF(chunk->data, chunk->length);
    } else if (w->frame == kFrameCrLf) {
        n = BufferedBreakOnCRLF(chunk->data, chunk->length);
    } else if (w->frame == kFrameNul) {
        n = BufferedBreakOnNull(chunk->data, chunk->length);
    } else if (w->frame == kFrameChunk) {
        n = chunk->size;
    } else if (w->frame == kFrameLength) {
        if (chunk->length < kLengthBytes) {
            n = kLengthBytes;
        } else {
            MemoryCopy(&n, chunk->data, kLengthBytes);
            if (n < kLengthBytes)
                n = kLengthBytes;
        }
    } else if (w->frame != 0) {
        n = w->frame(w->stream, w->refcon, chunk, expedited);
    }
    if (n > chunk->size)
        n = chunk->size;
    return n;
}

/* the offset behind the first CR LF, CR or LF; -1 for none */
// FUNCTION: EVNOVA 0x00529e55
static int32_t BufferedBreakOnCRorLF(const char *buf, ULong n)
{
    ULong i;

    for (i = 0; i < n; i++) {
        if (buf[i] == '\r') {
            if (i + 1 == n)
                return i + 1;
            if (buf[i + 1] == '\n')
                return i + 2;
            return i + 1;
        }
        if (buf[i] == '\n')
            return i + 1;
    }
    return -1;
}

/* the offset behind the first CR LF; a CR at the end counts; -1 for none */
// FUNCTION: EVNOVA 0x00529e92
static int32_t BufferedBreakOnCRLF(const char *buf, ULong n)
{
    ULong i;

    for (i = 0; i < n; i++) {
        if (buf[i] == '\r') {
            if (i + 1 == n)
                return i + 1;
            if (buf[i + 1] == '\n')
                return i + 2;
        }
    }
    return -1;
}

// FUNCTION: EVNOVA 0x00529ec5
static int32_t BufferedBreakOnNull(const char *buf, ULong n)
{
    ULong i;

    for (i = 0; i < n && buf[i] != 0; i++)
        ;
    return -1; /* BUG: always -1, so a NUL never ends a frame */
}

#define kResolveSeconds 10

// FUNCTION: EVNOVA 0x00529ede
int32_t SimpleResolve(NetStackID stack, const char *host, NetAddress *out)
{
    NetLookup lookup;
    MutexList doneList;
    MutexList freeList;
    int32_t err;
    NetResolver *r;

    err = 0;
    r = 0;
    ASSERT(host != 0);
    ASSERT(out != 0);
    AddressComposeEmpty(out);
    MemoryClear(&doneList, sizeof(doneList));
    MemoryClear(&freeList, sizeof(freeList));
    THROW_ERR(QueueCreate(&doneList));
    THROW_ERR(QueueCreate(&freeList));
    THROW_IF((r = ResolverCreate(stack, 0, 0, &doneList, &freeList)) == 0, kATErrNoMemory);
    THROW_ERR(ResolverOpen(r));
    MemoryClear(&lookup, sizeof(lookup));
    StringCopy(lookup.name, host);
    THROW_ERR(ResolveName(r, &lookup));
    if (NetworkQueueWait(&doneList, kResolveSeconds) != 0)
        AddressDuplicate(out, &lookup.address);
    TRACE_IF(AddressIsEmpty(out), kNetErrNoAddress);
    ResolverClose(r);
done:
    if (r != 0)
        ResolverDispose(r);
    QueueDispose(&doneList);
    QueueDispose(&freeList);
    return err;
}

/* one datagram, cut to the packet's capacity, or as many chunks as it takes, all taken before any is sent */
// FUNCTION: EVNOVA 0x0052a035
int32_t SimpleSend(NetSocket *s, const NetAddress *to, void **h)
{
    MutexList *freeList;
    MutexNode *list;
    NetChunk *chunk;
    NetPacket *packet;
    NetChunk *node;
    NetProc proc;
    void *refcon;
    ULong size;
    ULong n;
    int32_t err;
    ULong total;
    unsigned short kind;

    err = 0;
    list = 0;
    node = 0;
    packet = 0;
    chunk = 0;
    freeList = 0;
    ASSERT(s != 0);
    ASSERT(h != 0);
    kind = EndpointGetElem(s);
    size = IndirectGetSize(h);
    THROW_IF((int32_t)kind != kListDatagram && (int32_t)kind != kListStream, kATErrBadParameter);
    if ((int32_t)kind == kListDatagram) {
        ASSERT(to != 0);
        ASSERT(EndpointGetStack(s) == AddressToNetworkStack(to));
        DatagramGetQueues(s, 0, &freeList, 0, 0);
        node = NetworkQueuePoll(freeList);
        if (node == 0) {
            EndpointGetCallback(s, &proc, &refcon);
            NetworkMakeCallback(proc, refcon, s, kNetEventNeedBuffers);
            THROW_IF((node = NetworkQueuePoll(freeList)) == 0, kATErrNoMemory);
        }
        packet = (NetPacket *)node;
        packet->length = size < packet->capacity ? size : packet->capacity;
        MemoryCopy(packet->data, *h, packet->length);
        AddressDuplicate(&packet->address, to);
        err = DatagramSend(s, packet);
        packet = 0;
        THROW_ERR(err);
    } else {
        StreamGetQueues(s, 0, &freeList, 0, 0);
        for (total = 0; total < size; total += n) {
            node = NetworkQueuePoll(freeList);
            if (node == 0) {
                EndpointGetCallback(s, &proc, &refcon);
                NetworkMakeCallback(proc, refcon, s, kNetEventNeedBuffers);
                THROW_IF((node = NetworkQueuePoll(freeList)) == 0, kATErrNoMemory);
            }
            n = node->size;
            node->link.next = list;
            list = &node->link;
        }
        for (total = 0; total < size; total += n) {
            chunk = node = (NetChunk *)list;
            list = list->next;
            MemoryClear(chunk, kNodeBytes);
            n = chunk->length = size - total < chunk->size ? size - total : chunk->size;
            MemoryCopy(chunk->data, (char *)*h + total, chunk->length);
            err = StreamSend(s, chunk);
            chunk = 0;
            THROW_ERR(err);
        }
    }
done:
    while ((packet = (NetPacket *)(node = (NetChunk *)list)) != 0) {
        list = list->next;
        MemoryClear(packet, kNodeBytes);
        QueueInsert(freeList, &packet->link);
    }
    /* the same for chunks: finds the list empty */
    while ((chunk = node = (NetChunk *)list) != 0) {
        list = list->next;
        MemoryClear(chunk, kNodeBytes);
        QueueInsert(freeList, &chunk->link);
    }
    return err;
}

#define kWin32sOr9x         0x80000000
#define kAddressBytes       256


#if !TARGET_OS_MAC
static WSAIoctlProc gDatagramWSAIoctlProc; /* 0x0086cb10 */

#define NOTIFY(s, event) NetworkMakeCallback((s)->proc, (s)->refcon, (NetSocket *)(s), (event))

/* the socket is returned even when a step failed */
// FUNCTION: EVNOVA 0x0052a2ae
NetSocket *DatagramCreate(NetStackID stack, void *refcon, NetProc proc, MutexList *sentList,
                        MutexList *freeList, MutexList *recvList, MutexList *expeditedList)
{
    NetSocket *s;
    ULong threadId;
    int32_t err;

    err = 0;
    s = 0;
    ASSERT(stack == kStackInet);
    ASSERT(sentList != 0);
    ASSERT(freeList != 0);
    ASSERT(recvList != 0);
    ASSERT_STATE(gStacks != 0);
    THROW_IF((s = MemoryAllocate(sizeof(NetSocket))) == 0, kATErrNoMemory);
    MemoryClear(s, sizeof(NetSocket));
    s->kind = kListDatagram;
    s->stack = kStackInet;
    s->state = kStateClosed;
    s->proc = proc;
    s->refcon = refcon;
    s->sentList = sentList;
    s->freeList = freeList;
    s->recvList = recvList;
    s->expeditedList = expeditedList;
    s->reportReset = 0;
    s->socket = INVALID_SOCKET;
    THROW_ERR(CriticalCreate(s->lock));
    threadId = 0;
    THROW_ERR(QueueCreate(&s->queue));
    THROW_IF_AS((s->sendThread = CreateThread(0, kThreadStack, _DatagramSendThread, s, CREATE_SUSPENDED,
                                  &threadId)) == 0, GetLastError(), kATErrNoMemory);
    THROW_IF_AS(SetThreadPriority(s->sendThread, THREAD_PRIORITY_HIGHEST) == 0, GetLastError(), kATErrUnexpected);
    THROW_IF_AS((s->recvThread = CreateThread(0, kThreadStack, _DatagramRecvThread, s, CREATE_SUSPENDED,
                                   &threadId)) == 0, GetLastError(), kATErrNoMemory);
    THROW_IF_AS(SetThreadPriority(s->recvThread, THREAD_PRIORITY_HIGHEST) == 0, GetLastError(),
                kATErrUnexpected);
    _EndpointRegister(s, kListDatagram);
    NOTIFY(s, kNetEventCreated);
    NOTIFY(s, kNetEventClosed);
done:
    return s;
}

/* the receiver runs again once there are buffers */
// FUNCTION: EVNOVA 0x0052a421
void DatagramTickle(void *ref)
{
    NetSocket *s;
    int32_t err;

    s = ref;
    err = 0;
    ASSERT(s != 0);
    ASSERT(s->kind == kListDatagram);
    ASSERT(s->stack == kStackInet);
    if (s->state != kStateClosed)
        NOTIFY(s, kNetEventTickle);
    if ((s->waitRecv != 0 || s->waitSend != 0) && QueueIsEmpty(s->freeList) == 0) {
        s->waitRecv = 0;
        s->waitSend = 0;
        _PlatformResumeThread(s->recvThread);
    }
}

// FUNCTION: EVNOVA 0x0052a474
#if NOVA_VER <= 10006
void DatagramDispose(void *ref)
{
    NetSocket *s;
    int32_t err;

    s = ref;
    err = 0;
    ASSERT(s != 0);
    ASSERT(s->kind == kListDatagram);
    ASSERT(s->stack == kStackInet);
    DatagramClose(ref, 0);
    NetworkMakeCallback(s->proc, s->refcon, s, kNetEventDisposed);
    TRACE_IF_TEXT(s->recvThread != 0 && TerminateThread(s->recvThread, 0) == 0, GetLastError(), 0);
    TRACE_IF_TEXT(s->sendThread != 0 && TerminateThread(s->sendThread, 0) == 0, GetLastError(), 0);
    QueueTransfer(s->freeList, &s->queue);
    QueueDispose(&s->queue);
    CriticalDispose(s->lock);
    _EndpointUnregister(s, kListDatagram);
    MemoryDeallocate(s);
}
#else
void DatagramDispose(void *ref)
{
    NetSocket *s;
    int32_t err;

    s = ref;
    err = 0;
    ASSERT(s != 0);
    ASSERT(s->kind == kListDatagram);
    ASSERT(s->stack == kStackInet);
    DatagramClose(ref, 0);
    NetworkMakeCallback(s->proc, s->refcon, s, kNetEventDisposed);
    s->quit = 1;
    while ((s->sendThread != 0 && s->sendDone == 0) || (s->recvThread != 0 && s->recvDone == 0)) {
        if (s->sendThread != 0 && s->sendDone == 0)
            _PlatformResumeThread(s->sendThread);
        if (s->recvThread != 0 && s->recvDone == 0)
            _PlatformResumeThread(s->recvThread);
        SleepEx(kSleepMs, 1);
    }
    TRACE_IF_TEXT(s->recvThread != 0 && CloseHandle(s->recvThread) == 0, GetLastError(), 0);
    TRACE_IF_TEXT(s->sendThread != 0 && CloseHandle(s->sendThread) == 0, GetLastError(), 0);
    QueueTransfer(s->freeList, &s->queue);
    QueueDispose(&s->queue);
    CriticalDispose(s->lock);
    _EndpointUnregister(s, kListDatagram);
    MemoryDeallocate(s);
}
#endif

#if NOVA_VER > 10006
// FUNCTION: EVNOVA 0x0052a570
int32_t DatagramControl(void *ref, void *out, ULong option, ULong value)
{
    NetSocket *s;
    NetAddress *address;
    int old;
    int length;
    int32_t err;

    s = ref;
    err = 0;
    ASSERT(s != 0);
    switch (option) {
    case kOptionReportReset:
        s->reportReset = AsByte((value & 1) != 0);
        if (s->socket >= 0)
            THROW_ERR(_DatagramConnResetControl(ref, s->reportReset));
        break;
    case kOptionNetMask:
        address = out;
        ASSERT(address != 0);
        AddressComposeEmpty(address);
        break;
    case kOptionTtl:
        length = sizeof(int);
        if (out != 0) {
            THROW_IF_AS(getsockopt(s->socket, IPPROTO_IP, IP_TTL, (char *)&old, &length) < 0, _EndpointGetError(ref),
                        kNetErrUnexpected);
            *(int *)out = old;
        }
        old = value < kMaxTtl ? value : kMaxTtl;
        THROW_IF_AS(setsockopt(s->socket, IPPROTO_IP, IP_TTL, (char *)&old, sizeof(int)) < 0, _EndpointGetError(ref),
                    kNetErrUnexpected);
        break;
    default:
        THROW(kATErrUnsupported);
        break;
    }
done:
    return err;
}
#endif

/* `address' is the one to bind to, 0 for any, and gets the one bound */
// FUNCTION: EVNOVA 0x0052a65d
int32_t DatagramOpen(void *ref, NetAddress *address)
{
    NetSocket *s;
    NetAddress any;
    int length;
    int on;
    int32_t err;

    s = ref;
    err = 0;
    ASSERT(s != 0);
    ASSERT(s->kind == kListDatagram);
    ASSERT(s->stack == kStackInet);
    ASSERT_STATE(s->socket < 0);
    ASSERT_STATE(s->state == kStateClosed);
    THROW_IF_AS((s->socket = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP)) < 0, _EndpointGetError(ref),
                kNetErrOpenFailed);
#if NOVA_VER > 10006
    on = 1;
    THROW_IF_AS(setsockopt(s->socket, SOL_SOCKET, SO_REUSEADDR, (char *)&on, sizeof(on)) < 0, _EndpointGetError(ref),
                kNetErrUnexpected);
#endif
    if (address == 0) {
        AddressComposeTCPIP(address = &any, 0, 0);
    }
    THROW_IF_AS(bind(s->socket, (struct sockaddr *)&address->family, address->length) < 0, _EndpointGetError(ref),
                kNetErrBindFailed);
    on = 1;
    THROW_IF_AS(setsockopt(s->socket, SOL_SOCKET, SO_REUSEADDR, (char *)&on, sizeof(on)) < 0, _EndpointGetError(ref),
                kNetErrUnexpected);
    TRACE_ERR(_DatagramConnResetControl(ref, s->reportReset));
    err = 0;
    AddressComposeEmpty(&s->local);
    length = kAddressBytes;
    if (getsockname(s->socket, (struct sockaddr *)&s->local.family, &length) != 0) {
        THROW_IF_AS(_EndpointGetError(ref) != WSAEINVAL, _EndpointGetError(ref), kNetErrUnexpected);
        AddressComposeTCPIP(&s->local, 0, 0);
    }
    s->local.length = length;
    s->state = kStateOpen;
    s->waitRecv = 0;
    s->waitSend = 0;
    _PlatformResumeThread(s->recvThread);
    if (address != 0)
        AddressDuplicate(address, &s->local);
done:
    if (err != 0)
        DatagramClose(ref, 0);
    return err;
}

/* a packet for a closed socket comes back as sent */
// FUNCTION: EVNOVA 0x0052a7f3
int32_t DatagramSend(void *ref, NetPacket *packet)
{
    LockData token;
    NetSocket *s;
    int32_t err;

    s = ref;
    err = 0;
    ASSERT(s != 0);
    ASSERT(packet != 0);
    ASSERT(s->kind == kListDatagram);
    ASSERT(s->stack == kStackInet);
    ASSERT(packet->address.length != 0);
    ASSERT_STATE(s->socket >= 0);
    THROW_IF(s->state == kStateClosed, kNetErrNotOpen);
    ASSERT_STATE(s->state == kStateOpen);
    ASSERT_STATE(s->sendThread != 0);
    AtomicEnterCritical(token);
    s->sendBytes += packet->length;
    s->sendCount++;
    AtomicLeaveCritical(token);
    QueueInsert(&s->queue, &packet->link);
    packet = 0;
    _PlatformResumeThread(s->sendThread);
done:
    if (packet != 0) {
        QueueInsert(s->sentList, &packet->link);
        NOTIFY(s, kNetEventSent);
    }
    return err;
}

// FUNCTION: EVNOVA 0x0052a87e
void DatagramClose(void *ref, unsigned char graceful)
{
    NetSocket *s;
    int32_t err;

    s = ref;
    err = 0;
    ASSERT(s != 0);
    ASSERT(s->kind == kListDatagram);
    ASSERT(s->stack == kStackInet);
    ASSERT_STATE_TEXT(!SystemCheckCallback(),
                      "Unsafe operation from interrupt time");
    if (s->socket >= 0) {
        if (s->state != kStateClosed)
            s->state = kStateClosing;
        _PlatformResumeThread(s->sendThread);
        TRACE_IF_TEXT(closesocket(s->socket) < 0, _EndpointGetError(ref), 0);
        s->socket = INVALID_SOCKET;
        s->sendBytes = 0;
        s->sendCount = 0;
    }
    s->state = kStateClosed;
    NetworkMakeCallback(s->proc, s->refcon, s, kNetEventClosed);
}

// FUNCTION: EVNOVA 0x0052a8f2
int32_t DatagramGetAddress(void *ref, NetAddress *out)
{
    NetSocket *s;
    int32_t err;

    s = ref;
    err = 0;
    ASSERT(s != 0);
    ASSERT(out != 0);
    ASSERT(s->kind == kListDatagram);
    ASSERT(s->stack == kStackInet);
    ASSERT_STATE(s->socket >= 0);
    THROW_IF(s->state == kStateClosed, kNetErrNotOpen);
    ASSERT_STATE(s->state == kStateOpen);
done:
    if (err != 0)
        AddressComposeEmpty(out);
    else
        AddressDuplicate(out, &s->local);
    return err;
}

/* on Windows 9x it can only be turned off */
// FUNCTION: EVNOVA 0x0052a926
int32_t _DatagramConnResetControl(void *ref, unsigned char enable)
{
    NetSocket *s;
    ULong returned;
    int32_t err;

    s = ref;
    err = 0;
    returned = 0;
    if ((GetVersion() & kWin32sOr9x) != 0) {
        THROW_IF(enable != 0, kATErrUnsupported);
    } else {
        if (gDatagramWSAIoctlProc == 0)
            gDatagramWSAIoctlProc = (WSAIoctlProc)GetProcAddress(GetModuleHandleA("WS2_32.dll"),
                                                        "WSAIoctl");
        THROW_IF(gDatagramWSAIoctlProc == 0, kATErrUnsupported);
        TRACE_IF_TEXT(gDatagramWSAIoctlProc(s->socket, SIO_UDP_CONNRESET, &enable, 1, 0, 0,
                                            &returned, 0, 0) < 0,
                      _EndpointGetError(ref), 0); /* BUG: 1 for the size of a BOOL, 4 */
    }
done:
    return err;
}

/* the sender of the first reset is kept in `reset' */
// FUNCTION: EVNOVA 0x0052a9bd
int32_t _DatagramReceive(void *ref)
{
    NetSocket *s;
    int32_t err;
    NetPacket *packet;
    int fromLength;
    int32_t got;

    s = ref;
    err = 0;
    packet = 0;
    ASSERT(s != 0);
    ASSERT(s->kind == kListDatagram);
    ASSERT(s->stack == kStackInet);
    ASSERT_STATE(s->socket >= 0);
    ASSERT_STATE(s->state == kStateOpen);
    packet = NetworkQueuePoll(s->freeList);
    if (packet == 0) {
        s->waitRecv = 1;
        NOTIFY(s, kNetEventNeedBuffers);
        packet = NetworkQueuePoll(s->freeList);
        if (packet != 0)
            s->waitRecv = 0;
    }
    if (packet != 0) {
        ASSERT_STATE(packet->capacity != 0);
        fromLength = kAddressBytes;
        got = recvfrom(s->socket, packet->data, packet->capacity, 0, (struct sockaddr *)&packet->address.family,
                       &fromLength);
        packet->address.length = fromLength;
        if (got >= 0) {
            packet->length = got;
            QueueInsert(packet->length != 0 ? s->recvList : s->freeList, &packet->link);
            packet = 0;
        } else {
            err = _EndpointGetError(ref);
        }

        if (packet != 0 && err == WSAECONNRESET) {
            if (s->reportReset != 0 && AddressIsEmpty(&s->reset)) {
                CriticalEnter(s->lock);
                AddressDuplicate(&s->reset, &packet->address);
                CriticalLeave(s->lock);
                NOTIFY(s, kNetEventReset);
            }
        } else {
            THROW_IF_AS(packet != 0 && err != WSAEINTR && err != WSAEINVAL && err != WSAENOTSOCK, err,
                        kNetErrReceiveFailed);
            err = 0;
            if (got > 0)
                NOTIFY(s, kNetEventReceived);
        }
    }
done:
    if (packet != 0)
        QueueInsert(s->freeList, &packet->link);
    return err;
}

// FUNCTION: EVNOVA 0x0052ab29
#if NOVA_VER <= 10006
DWORD __stdcall _DatagramRecvThread(void *param)
{
    NetSocket *s;
    int32_t err;
    NetPacket *packet;

    s = param;
    err = 0;
    packet = 0;
    ASSERT(s != 0);
    while (1) {
        if (s->waitRecv == 0 && s->state == kStateOpen) {
            TRACE_ERR(_DatagramReceive(s));
        } else {
            _PlatformSuspendThread(GetCurrentThread());
        }
    }
}
#else
DWORD __stdcall _DatagramRecvThread(void *param)
{
    NetSocket *s;
    int32_t err;
    NetPacket *packet;

    s = param;
    err = 0;
    packet = 0;
    ASSERT(s != 0);
    while (s->quit == 0) {
        if (s->waitRecv == 0 && s->state == kStateOpen) {
            TRACE_ERR(_DatagramReceive(s));
        } else if (s->quit == 0) {
            _PlatformSuspendThread(GetCurrentThread());
        }
    }
    s->recvDone = 1;
    return 0;
}
#endif

// FUNCTION: EVNOVA 0x0052ab7c
#if NOVA_VER <= 10006
DWORD __stdcall _DatagramSendThread(void *param)
{
    LockData token;
    NetSocket *s;
    NetPacket *packet;
    int32_t err;

    s = param;
    err = 0;
    packet = 0;
    ASSERT(s != 0);
    while (1) {
        while (s->state == kStateOpen &&
               (packet = QueueRemove(&s->queue)) != 0) {
            ASSERT_STATE(s->sendBytes >= 0);
            ASSERT_STATE(s->sendCount >= 0);
            TRACE_IF_TEXT(sendto(s->socket, packet->data, packet->length, 0, (struct sockaddr *)&packet->address.family,
                                 packet->address.length) < 0, _EndpointGetError(s), 0);
            AtomicEnterCritical(token);
            s->sendBytes -= packet->length;
            s->sendCount--;
            AtomicLeaveCritical(token);
            QueueInsert(s->sentList, &packet->link);
            NOTIFY(s, kNetEventSent);
        }
        if (s->state == kStateClosing || s->state == kStateClosed) {
            s->sendBytes = 0;
            s->sendCount = 0;
            QueueTransfer(s->sentList, &s->queue);
        }
        _PlatformSuspendThread(GetCurrentThread());
    }
}
#else
DWORD __stdcall _DatagramSendThread(void *param)
{
    LockData token;
    NetSocket *s;
    NetPacket *packet;
    int32_t err;

    s = param;
    err = 0;
    packet = 0;
    ASSERT(s != 0);
    while (s->quit == 0) {
        while (s->quit == 0 && s->state == kStateOpen &&
               (packet = QueueRemove(&s->queue)) != 0) {
            ASSERT_STATE(s->sendBytes >= 0);
            ASSERT_STATE(s->sendCount >= 0);
            TRACE_IF_TEXT(sendto(s->socket, packet->data, packet->length, 0, (struct sockaddr *)&packet->address.family,
                                 packet->address.length) < 0, _EndpointGetError(s), 0);
            AtomicEnterCritical(token);
            s->sendBytes -= packet->length;
            s->sendCount--;
            AtomicLeaveCritical(token);
            QueueInsert(s->sentList, &packet->link);
            NOTIFY(s, kNetEventSent);
        }
        if (s->state == kStateClosing || s->state == kStateClosed) {
            s->sendBytes = 0;
            s->sendCount = 0;
            QueueTransfer(s->sentList, &s->queue);
        }
        if (s->quit == 0)
            _PlatformSuspendThread(GetCurrentThread());
    }
    s->sendDone = 1;
    return 0;
}
#endif

#define kLingerSeconds           5

#if NOVA_VER > 10006
/* the socket is returned even when a step failed */
// FUNCTION: EVNOVA 0x0052ac84
NetStream *StreamCreate(NetStackID stack, void *refcon, NetProc proc, MutexList *sentList,
                        MutexList *freeList, MutexList *recvList, MutexList *expeditedList)
{
    NetStream *s;
    ULong threadId;
    int32_t err;

    err = 0;
    s = 0;
    ASSERT(stack == kStackInet);
    ASSERT(sentList != 0);
    ASSERT(freeList != 0);
    ASSERT(recvList != 0);
    ASSERT_STATE(gStacks != 0);
    THROW_IF((s = MemoryAllocate(sizeof(NetStream))) == 0, kATErrNoMemory);
    MemoryClear(s, sizeof(NetStream));
    s->kind = kListStream;
    s->stack = kStackInet;
    s->state = kStateClosed;
    s->proc = proc;
    s->refcon = refcon;
    s->sentList = sentList;
    s->freeList = freeList;
    s->recvList = recvList;
    s->expeditedList = expeditedList;
    s->socket = INVALID_SOCKET;
    THROW_ERR(CriticalCreate(s->lock));
    threadId = 0;
    s->accepted = INVALID_SOCKET;
    AddressComposeEmpty(&s->acceptedPeer);
    THROW_ERR(QueueCreate(&s->queue));
    THROW_IF_AS((s->event = CreateEventA(0, 0, 0, 0)) == 0, GetLastError(), kATErrNoMemory);
    THROW_IF_AS((s->sendThread = CreateThread(0, kThreadStack, _StreamSendThread, s, CREATE_SUSPENDED,
                                  &threadId)) == 0, GetLastError(), kATErrNoMemory);
    THROW_IF_AS(SetThreadPriority(s->sendThread, THREAD_PRIORITY_HIGHEST) == 0, GetLastError(), kATErrUnexpected);
    THROW_IF_AS((s->recvThread = CreateThread(0, kThreadStack, _StreamRecvThread, s, CREATE_SUSPENDED,
                                   &threadId)) == 0, GetLastError(), kATErrNoMemory);
    THROW_IF_AS(SetThreadPriority(s->recvThread, THREAD_PRIORITY_HIGHEST) == 0, GetLastError(),
                kATErrUnexpected);
    _EndpointRegister((NetSocket *)s, kListStream);
    NOTIFY(s, kNetEventCreated);
    NOTIFY(s, kNetEventClosed);
done:
    return s;
}
#endif

// FUNCTION: EVNOVA 0x0052ae20
void StreamTickle(void *ref)
{
    NetStream *s;
    int32_t err;

    s = ref;
    err = 0;
    ASSERT(s != 0);
    ASSERT(s->kind == kListStream);
    ASSERT(s->stack == kStackInet);
    if (s->state != kStateClosed)
        NOTIFY(s, kNetEventTickle);
    if ((s->waitRecv != 0 || s->waitSend != 0) && QueueIsEmpty(s->freeList) == 0) {
        s->waitRecv = 0;
        s->waitSend = 0;
        _PlatformResumeThread(s->recvThread);
    }
}

// FUNCTION: EVNOVA 0x0052ae7f
#if NOVA_VER <= 10006
void StreamDispose(void *ref)
{
    NetStream *s;
    int32_t err;

    s = ref;
    err = 0;
    ASSERT(s != 0);
    ASSERT(s->kind == kListStream);
    ASSERT(s->stack == kStackInet);
    StreamClose(ref, 0);
    TRACE_IF_TEXT(s->recvThread != 0 && TerminateThread(s->recvThread, 0) == 0, GetLastError(), 0);
    TRACE_IF_TEXT(s->sendThread != 0 && TerminateThread(s->sendThread, 0) == 0, GetLastError(), 0);
    TRACE_IF_TEXT(s->event != 0 && CloseHandle(s->event) == 0, GetLastError(), 0);
    QueueTransfer(s->freeList, &s->queue);
    QueueDispose(&s->queue);
    NOTIFY(s, kNetEventDisposed);
    CriticalDispose(s->lock);
    _EndpointUnregister((NetSocket *)s, kListStream);
    MemoryDeallocate(s);
}
#else
void StreamDispose(void *ref)
{
    NetStream *s;
    int32_t err;

    s = ref;
    err = 0;
    ASSERT(s != 0);
    ASSERT(s->kind == kListStream);
    ASSERT(s->stack == kStackInet);
    StreamClose(ref, 0);
    s->quit = 1;
    while ((s->sendThread != 0 && s->sendDone == 0) || (s->recvThread != 0 && s->recvDone == 0)) {
        if (s->sendThread != 0 && s->sendDone == 0)
            _PlatformResumeThread(s->sendThread);
        if (s->recvThread != 0 && s->recvDone == 0)
            _PlatformResumeThread(s->recvThread);
        SleepEx(kSleepMs, 1);
    }
    TRACE_IF_TEXT(s->recvThread != 0 && CloseHandle(s->recvThread) == 0, GetLastError(), 0);
    TRACE_IF_TEXT(s->sendThread != 0 && CloseHandle(s->sendThread) == 0, GetLastError(), 0);
    TRACE_IF_TEXT(s->event != 0 && CloseHandle(s->event) == 0, GetLastError(), 0);
    QueueTransfer(s->freeList, &s->queue);
    QueueDispose(&s->queue);
    NOTIFY(s, kNetEventDisposed);
    CriticalDispose(s->lock);
    _EndpointUnregister((NetSocket *)s, kListStream);
    MemoryDeallocate(s);
}
#endif

#if NOVA_VER > 10006
/* the waiting connection goes to `other', which may be the listener itself; if other is NULL it is refused */
// FUNCTION: EVNOVA 0x0052af98
int32_t StreamAcceptServer(void *ref, void *other)
{
    NetStream *listener;
    NetStream *s;
    int32_t err;

    listener = ref;
    s = other;
    err = 0;
    ASSERT(listener != 0);
    ASSERT(listener->kind == kListStream);
    ASSERT(listener->stack == kStackInet);
    if (s != 0 && s != listener) {
        ASSERT(s->kind == kListStream);
        ASSERT(s->stack == kStackInet);
    }
    ASSERT_STATE(listener->socket >= 0);
    ASSERT_STATE(listener->state == kStateAccepting);
    if (s != 0 && s != listener) {
        ASSERT_STATE(s->socket < 0);
        ASSERT_STATE(s->state == kStateClosed);
    }
    ASSERT_STATE(listener->accepted >= 0);
    ASSERT_STATE(listener->acceptedPeer.length != 0);
    if (listener == s) {
        TRACE_IF_TEXT(closesocket(listener->socket) < 0, _EndpointGetError(ref), 0);
        s->socket = listener->accepted;
        listener->accepted = INVALID_SOCKET;
        AddressDuplicate(&s->remote, &listener->acceptedPeer);
        AddressComposeEmpty(&listener->acceptedPeer);
        s->waitRecv = 0;
        s->waitSend = 0;
        s->state = kStateOpen;
        NOTIFY(s, kNetEventEstablished);
        _PlatformResumeThread(s->recvThread);
    } else if (s != 0) {
        AddressDuplicate(&s->local, &listener->local);
        AddressDuplicate(&s->remote, &listener->remote);
        s->socket = listener->accepted;
        listener->accepted = INVALID_SOCKET;
        AddressDuplicate(&s->remote, &listener->acceptedPeer);
        AddressComposeEmpty(&listener->acceptedPeer);
        listener->state = kStateListening;
        s->waitRecv = 0;
        s->waitSend = 0;
        s->state = kStateOpen;
        NOTIFY(s, kNetEventEstablished);
        _PlatformResumeThread(listener->recvThread);
        _PlatformResumeThread(s->recvThread);
    } else {
        TRACE_IF_TEXT(closesocket(listener->accepted) < 0, _EndpointGetError(ref), 0);
        listener->accepted = 0; /* BUG: not INVALID_SOCKET, so StreamClose closes socket 0 */
        AddressComposeEmpty(&listener->acceptedPeer);
        listener->state = kStateListening;
        _PlatformResumeThread(listener->recvThread);
    }
    return err;
}

/* the sender thread connects; timeout: the ms to wait for it, 0 to return at once */
// FUNCTION: EVNOVA 0x0052b104
int32_t StreamOpenClient(void *ref, NetAddress *local, const NetAddress *remote, ULong timeout)
{
    NetStream *s;
    NetAddress any;
    int32_t wait;
    int32_t err;

    s = ref;
    err = 0;
    ASSERT(s != 0);
    ASSERT(remote != 0);
    ASSERT(remote->length != 0);
    ASSERT(s->kind == kListStream);
    ASSERT(s->stack == kStackInet);
    ASSERT_STATE(s->socket < 0);
    ASSERT_STATE(s->state == kStateClosed);
    THROW_IF_AS((s->socket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP)) < 0, _EndpointGetError(ref),
                kNetErrOpenFailed);
    if (local == 0)
        AddressComposeTCPIP(local = &any, 0, 0);
    THROW_IF_AS(bind(s->socket, (struct sockaddr *)&local->family, local->length) < 0, _EndpointGetError(ref),
                kNetErrBindFailed);
    if (local != 0)
        AddressDuplicate(&s->local, local);
    AddressDuplicate(&s->remote, remote);
    s->state = kStateConnecting;
    s->connectError = 0;
    ResetEvent(s->event);
    _PlatformResumeThread(s->sendThread);
    if (timeout != 0) {
        wait = WaitForSingleObject(s->event, timeout);
        switch (wait) {
        case WAIT_TIMEOUT:
            s->state = kStateDead;
            TRACE_IF_TEXT(closesocket(s->socket) < 0, _EndpointGetError(ref), 0);
            WaitForSingleObject(s->event, INFINITE);
            THROW(kATErrTimedOut);
        case WAIT_OBJECT_0:
        case WAIT_ABANDONED:
        default:
            THROW_ERR(s->connectError);
            break;
        case WAIT_FAILED:
            THROW_AS(GetLastError(), kNetErrUnexpected);
        }
    }
done:
    return err;
}
#endif

/* a chunk for a closed or failed socket comes back as sent */
// FUNCTION: EVNOVA 0x0052b25b
int32_t StreamSend(void *ref, NetChunk *chunk)
{
    LockData token;
    NetStream *s;
    int32_t err;

    s = ref;
    err = 0;
    ASSERT(s != 0);
    ASSERT(chunk != 0);
    ASSERT(chunk->length != 0);
    ASSERT(s->kind == kListStream);
    ASSERT(s->stack == kStackInet);
    ASSERT_STATE(s->socket >= 0);
    THROW_IF(s->state == kStateClosed || s->state == kStateDead, kNetErrNotOpen);
    ASSERT_STATE(s->state == kStateOpen || s->state == kStatePeerClosed);
    ASSERT_STATE(s->sendThread != 0);
    AtomicEnterCritical(token);
    s->sendBytes += chunk->length;
    s->sendCount++;
    AtomicLeaveCritical(token);
    QueueInsert(&s->queue, &chunk->link);
    chunk = 0;
    _PlatformResumeThread(s->sendThread);
done:
    if (chunk != 0) {
        QueueInsert(s->sentList, &chunk->link);
        NOTIFY(s, kNetEventSent);
    }
    return err;
}

/* graceful: what is unsent has 5 s */
// FUNCTION: EVNOVA 0x0052b2e8
void StreamClose(void *ref, unsigned char graceful)
{
    LINGER linger;
    int32_t err;
    int32_t accepted;
    NetStream *s;

    s = ref;
    err = 0;
    ASSERT(s != 0);
    ASSERT(s->kind == kListStream);
    ASSERT(s->stack == kStackInet);
    ASSERT_STATE_TEXT(!SystemCheckCallback(),
                      "Unsafe operation from interrupt time");
    if (s->socket >= 0) {
        if (s->state != kStateClosed)
            s->state = kStateClosing;
        linger.l_onoff = 1;
        linger.l_linger = graceful != 0 ? kLingerSeconds : 0;
        TRACE_IF_TEXT(setsockopt(s->socket, SOL_SOCKET, SO_LINGER, (char *)&linger, sizeof(linger)) < 0,
                      _EndpointGetError(ref), 0);
        _PlatformResumeThread(s->sendThread);
        TRACE_IF_TEXT(closesocket(s->socket) < 0, _EndpointGetError(ref), 0);
        s->socket = INVALID_SOCKET;
        s->sendBytes = 0;
        s->sendCount = 0;
        accepted = s->accepted;
        if (accepted >= 0) {
            TRACE_IF_TEXT(closesocket(accepted) < 0, _EndpointGetError(ref), 0);
            s->accepted = INVALID_SOCKET;
        }
        AddressComposeEmpty(&s->acceptedPeer);
    }
    s->state = kStateClosed;
    NOTIFY(s, kNetEventClosed);
}

// FUNCTION: EVNOVA 0x0052b3d9
int32_t StreamGetAddress(void *ref, NetAddress *local, NetAddress *remote)
{
    NetStream *s;
    int32_t err;

    s = ref;
    err = 0;
    ASSERT(s != 0);
    ASSERT(local != 0);
    ASSERT(remote != 0);
    ASSERT(s->kind == kListStream);
    ASSERT(s->stack == kStackInet);
    ASSERT_STATE(s->socket >= 0);
    THROW_IF(s->state == kStateClosed, kNetErrNotOpen);
    ASSERT_STATE(s->state == kStateOpen || s->state == kStateListening || s->state == kStateAccepting
                 || s->state == kStateSendDown || s->state == kStatePeerClosed);
#if NOVA_VER > 10006
    TRACE_IF_TEXT(s->state == kStateAccepting, 0, 0);
#endif
done:
    if (err != 0) {
        AddressComposeEmpty(local);
        AddressComposeEmpty(remote);
    } else {
        AddressDuplicate(local, &s->local);
        AddressDuplicate(remote, &s->remote);
    }
    return err;
}

#if NOVA_VER > 10006
// FUNCTION: EVNOVA 0x0052b434
int32_t _StreamConnected(void *ref)
{
    NetStream *s;
    int32_t err;
    int length;

    s = ref;
    err = 0;
    ASSERT(s != 0);
    ASSERT(s->kind == kListStream);
    ASSERT(s->stack == kStackInet);
    ASSERT_STATE(s->socket >= 0);
    THROW_IF(s->state == kStateClosed, kNetErrNotOpen);
    ASSERT_STATE(s->state == kStateConnecting);
    AddressComposeEmpty(&s->local);
    length = kAddressBytes;
    THROW_IF_AS(getsockname(s->socket, (struct sockaddr *)&s->local.family, &length) < 0, _EndpointGetError(s),
                kNetErrUnexpected);
    s->local.length = length;
    s->state = kStateOpen;
    s->waitRecv = 0;
    s->waitSend = 0;
    SetEvent(s->event);
    NOTIFY(s, kNetEventEstablished);
    _PlatformResumeThread(s->recvThread);
done:
    if (err != 0) {
        shutdown(s->socket, SD_BOTH);
        _StreamPeerClosed(ref, kNetEventFailed);
    }
    return err;
}

// FUNCTION: EVNOVA 0x0052b4ef
int32_t _StreamHasPending(void *ref)
{
    NetStream *s;
    int32_t err;

    s = ref;
    err = 0;
    ASSERT(s != 0);
    ASSERT(s->kind == kListStream);
    ASSERT(s->stack == kStackInet);
    ASSERT_STATE(s->socket >= 0);
    THROW_IF(s->state == kStateClosed, kNetErrNotOpen);
    ASSERT_STATE(s->state == kStateListening);
    s->state = kStateAccepting;
    NOTIFY(s, kNetEventIncoming);
done:
    return err;
}

// FUNCTION: EVNOVA 0x0052b520
void _StreamPeerClosed(void *ref, unsigned short event)
{
    LockData token;
    NetStream *s;
    int32_t err;

    s = ref;
    err = 0;
    ASSERT(s != 0);
    ASSERT(s->kind == kListStream);
    ASSERT(s->stack == kStackInet);
    ASSERT_STATE(s->socket >= 0);
    ASSERT_STATE(s->state != kStateClosed);
    switch (event) {
    case kNetEventPeerClosed:
        AtomicEnterCritical(token);
        s->state = kStatePeerClosed;
        AtomicLeaveCritical(token);
        NOTIFY(s, kNetEventPeerClosed);
        break;
    case kNetEventFailed:
        AtomicEnterCritical(token);
        s->state = kStateDead;
        AtomicLeaveCritical(token);
        NOTIFY(s, kNetEventFailed);
        break;
    case kNetEventAborted:
        AtomicEnterCritical(token);
        s->state = kStateClosed;
        AtomicLeaveCritical(token);
        NOTIFY(s, kNetEventAborted);
        break;
    default:
        ASSERT_FAIL(kATErrBadParameter);
        break;
    }
}

// FUNCTION: EVNOVA 0x0052b5ae
int32_t _StreamReceive(void *ref)
{
    NetStream *s;
    int32_t err;
    NetChunk *chunk;
    int32_t got;
    unsigned char failed;

    s = ref;
    err = 0;
    chunk = 0;
    ASSERT(s != 0);
    ASSERT(s->kind == kListStream);
    ASSERT(s->stack == kStackInet);
    ASSERT_STATE(s->socket >= 0);
    ASSERT_STATE(s->state == kStateOpen || s->state == kStateSendDown || s->state == kStateClosing);
    chunk = NetworkQueuePoll(s->freeList);
    if (chunk == 0) {
        s->waitRecv = 1;
        NOTIFY(s, kNetEventNeedBuffers);
        chunk = NetworkQueuePoll(s->freeList);
        if (chunk != 0)
            s->waitRecv = 0;
    }
    if (chunk != 0) {
        ASSERT_STATE(chunk->size != 0);
        got = recv(s->socket, chunk->data, chunk->size, 0);
        if (got > 0) {
            chunk->length = got;
            QueueInsert(s->recvList, &chunk->link);
            chunk = 0;
        }
        if (got > 0) {
            NOTIFY(s, kNetEventReceived);
        } else if (got == 0) {
            _StreamPeerClosed(s, kNetEventPeerClosed);
        } else {
            failed = 0;
            err = _EndpointGetError(ref);
            switch (err) {
            case WSAEINTR:
            case WSAENOTSOCK:
                err = 0;
                break;
            case WSAECONNABORTED:
                _StreamPeerClosed(ref, kNetEventAborted);
                break;
            case WSAECONNRESET:
                _StreamPeerClosed(ref, kNetEventFailed);
                break;
            default:
                failed = 1;
                break;
            }
            THROW_ERR_AS_TEXT(err, failed != 0 ? kNetErrReceiveFailed : kNetErrNotOpen, 0);
        }
    }
done:
    if (chunk != 0)
        QueueInsert(s->freeList, &chunk->link);
    return err;
}

// FUNCTION: EVNOVA 0x0052b6c0
DWORD __stdcall _StreamRecvThread(void *param)
{
    LockData token;
    int length;
    NetAddress peer;
    NetStream *s;
    int32_t accepted;
    int32_t err;
    NetChunk *chunk;

    s = param;
    err = 0;
    chunk = 0;
    accepted = 0;
    ASSERT(s != 0);
    while (s->quit == 0) {
        if (s->state == kStateListening) {
            AddressComposeEmpty(&peer);
            length = kAddressBytes;
            accepted = accept(s->socket, (struct sockaddr *)&peer.family, &length);
            peer.length = length;
            if (accepted >= 0) {
                AtomicEnterCritical(token);
                s->accepted = accepted;
                AddressDuplicate(&s->acceptedPeer, &peer);
                accepted = INVALID_SOCKET;
                AtomicLeaveCritical(token);
                TRACE_ERR(_StreamHasPending(s));
            } else {
                TRACE_IF_TEXT(s->state != kStateClosed && s->state != kStateClosing, _EndpointGetError(s), 0);
            }
        } else if (s->waitRecv == 0 &&
                   (s->state == kStateOpen || s->state == kStateSendDown)) {
            TRACE_ERR(_StreamReceive(s));
        } else if (s->quit == 0) {
            _PlatformSuspendThread(GetCurrentThread());
        }
    }
    s->recvDone = 1;
    return 0;
}

// FUNCTION: EVNOVA 0x0052b7c1
DWORD __stdcall _StreamSendThread(void *param)
{
    LockData token;
    NetStream *s;
    NetChunk *chunk;
    int32_t err, e;

    s = param;
    err = 0;
    chunk = 0;
    ASSERT(s != 0);
    while (s->quit == 0) {
        if (s->state == kStateConnecting) {
            if (connect(s->socket, (struct sockaddr *)&s->remote.family, s->remote.length) < 0) {
                e = _EndpointGetError(s);
                if (e == WSAECONNREFUSED || e == ERROR_CONNECTION_REFUSED) {
                    TRACE_TEXT(e, 0);
                    s->connectError = kNetErrRefused;
                } else if (e == WSAEINTR || e == WSAENOTSOCK) {
                    TRACE_TEXT(e, 0);
                    s->connectError = kATErrTimedOut;
                } else {
                    TRACE_TEXT(e, 0);
                    s->connectError = kNetErrConnectFailed;
                }
                _StreamPeerClosed(s, kNetEventFailed);
                /* BUG: forgets the socket without closing it, so each failed connection leaks one */
                s->socket = INVALID_SOCKET;
                s->sendBytes = 0;
                s->sendCount = 0;
                SetEvent(s->event);
            } else
                TRACE_ERR(_StreamConnected(s));
        }
        while ((s->state == kStateOpen || s->state == kStatePeerClosed) &&
               (chunk = QueueRemove(&s->queue)) != 0) {
            ASSERT_STATE(s->sendBytes >= 0);
            ASSERT_STATE(s->sendCount >= 0);
            TRACE_IF_TEXT(send(s->socket, chunk->data, chunk->length, 0) < 0, _EndpointGetError(s), 0);
            AtomicEnterCritical(token);
            s->sendBytes -= chunk->length;
            s->sendCount--;
            AtomicLeaveCritical(token);
            QueueInsert(s->sentList, &chunk->link);
            NOTIFY(s, kNetEventSent);
        }
        if (s->shutdownSend != 0) {
            s->state = kStateSendDown;
            TRACE_IF_TEXT(shutdown(s->socket, SD_SEND) < 0, _EndpointGetError(s), 0);
            s->shutdownSend = 0;
        }
        if (s->state == kStateDead || s->state == kStateClosing ||
            s->state == kStateSendDown || s->state == kStateClosed) {
            s->sendBytes = 0;
            s->sendCount = 0;
            QueueTransfer(s->sentList, &s->queue);
        }
        if (s->quit == 0)
            _PlatformSuspendThread(GetCurrentThread());
    }
    s->sendDone = 1;
    return 0;
}
#endif
#endif
