/* MacTCP: TCP streams */
#include <Devices.h>
#include <MacTCP.h>

#include "burgertypes.h"
#include "burger.h"
#include "ambrosia.h"
#include "burgerplat.h"
#include "atnetmac.h"

#if !TARGET_API_MAC_CARBON

#define kTcpBuffer          16384
#define kCookieDead         0xdeadbeef

/* a socket on MacTCP's TCP; the driver's user data is a cookie, which follows the socket when streams
   swap and is overwritten on dispose, so a late completion is seen */
typedef struct TCPMacTCP {
    struct TCPMacTCP *next;
    unsigned short kind;
    unsigned short stack;
    unsigned short state;
    LockData lock;
    NetProc proc;
    void *refcon;
    ULong flags;
    MutexList *sentList;
    MutexList *freeList;
    MutexList *recvList;
    MutexList *expeditedList;
    NetAddress local;
    NetAddress remote;
    int32_t connectError; /* only cleared */
    StreamPtr stream;
    Ptr buffer;
    TCPiopb sendPb;
    TCPiopb ctlPb;
    wdsEntry wds[2];
    MutexList sendQueue;
    NetChunk *sending;
    NetChunk *receiving;
    int32_t sendBytes;
    short pad340; /* stand-in: only the size and the place are known */
    unsigned short listenPort;
    ULong listenHost;
    struct TCPMacTCP **cookie;
} TCPMacTCP;

static void StreamListenMacTCP(TCPMacTCP *s);
void StreamPostMacTCP(TCPMacTCP *s);
void StreamReceiveMacTCP(TCPMacTCP *s);
void StreamCreateStreamMacTCP(TCPMacTCP *s);
void StreamAbortAsyncMacTCP(TCPMacTCP *s);
void StreamCloseAsyncMacTCP(TCPMacTCP *s);
static void StreamDoneMacTCP(TCPiopb *pb);
static void StreamSyncDoneMacTCP(TCPiopb *pb);
static pascal void StreamNotifyMacTCP(StreamPtr stream, unsigned short event, Ptr userData,
                                      unsigned short terminReason, struct ICMPReport *report);
static RoutineDescriptor sStreamDoneDesc =
    BUILD_ROUTINE_DESCRIPTOR(uppTCPIOCompletionProcInfo, StreamDoneMacTCP);
static UniversalProcPtr sStreamDone = &sStreamDoneDesc;
static RoutineDescriptor sStreamSyncDesc =
    BUILD_ROUTINE_DESCRIPTOR(uppTCPIOCompletionProcInfo, StreamSyncDoneMacTCP);
static UniversalProcPtr sStreamSync = &sStreamSyncDesc;
static RoutineDescriptor sStreamNotifyDesc =
    BUILD_ROUTINE_DESCRIPTOR(uppTCPNotifyProcInfo, StreamNotifyMacTCP);
static UniversalProcPtr sStreamNotify = &sStreamNotifyDesc;

NetStream *_StreamCreateMacTCP(NetStackID stack, void *refcon, NetProc proc, MutexList *sentList,
                               MutexList *freeList, MutexList *recvList, MutexList *expeditedList)
{
    int32_t err;
    TCPMacTCP *s;

    err = 0;
    s = MemoryAllocate(sizeof(TCPMacTCP));
    THROW_IF(s == 0, kATErrNoMemory);
    MemoryClear(s, sizeof(TCPMacTCP));
    s->kind = kListStream;
    s->stack = kStackInet;
    s->state = kStateClosed;
    s->proc = proc;
    s->refcon = refcon;
    s->flags = 0;
    s->freeList = freeList;
    s->sentList = sentList;
    s->recvList = recvList;
    s->expeditedList = expeditedList;
    s->connectError = 0;
    THROW_IF((s->cookie = MemoryAllocate(sizeof(*s->cookie))) == 0, kATErrNoMemory);
    *s->cookie = s;
    THROW_ERR(CriticalCreate(s->lock));
    THROW_IF((s->buffer = MemoryAllocate(kTcpBuffer)) == 0, kATErrNoMemory);
    _EndpointRegister((NetSocket *)s, kListStream);
    NetworkMakeCallback(s->proc, s->refcon, (NetSocket *)s, kNetEventCreated);
    NetworkMakeCallback(s->proc, s->refcon, (NetSocket *)s, kNetEventClosed);
done:
    if (err != 0 && s != 0) {
        s->proc = 0;
        s->refcon = 0;
        _StreamDisposeMacTCP((NetSocket *)s);
        s = 0;
    }
    return (NetStream *)s;
}

void _StreamTickleMacTCP(TCPMacTCP *s)
{
    if (s->state != kStateClosed)
        NetworkMakeCallback(s->proc, s->refcon, (NetSocket *)s, kNetEventTickle);
    if (s->state == kStateOpen && !QueueIsEmpty(s->freeList) && AtomicMaskClear(&s->flags, kFlagNoBuffer))
        StreamReceiveMacTCP(s);
}

void _StreamDisposeMacTCP(NetSocket *sock)
{
    TCPMacTCP *s;

    s = (TCPMacTCP *)sock;
    StreamClose(sock, 0);
    NetworkMakeCallback(s->proc, s->refcon, (NetSocket *)s, kNetEventDisposed);
    if (s->cookie != 0) {
        *(ULong *)s->cookie = kCookieDead;
        MemoryDeallocate(s->cookie);
        s->cookie = 0;
    }
    if (s->buffer != 0) {
        MemoryDeallocate(s->buffer);
        s->buffer = 0;
    }
    CriticalDispose(s->lock);
    _EndpointUnregister((NetSocket *)s, kListStream);
    MemoryDeallocate(s);
}

int32_t _StreamAcceptServerMacTCP(void *ref, void *other)
{
    TCPMacTCP *s;
    TCPMacTCP *o;
    Ptr buffer;
    TCPMacTCP **cookie;

    s = ref;
    o = other;
    if (s == o) {
        o->state = kStateOpen;
        NetworkMakeCallback(o->proc, o->refcon, (NetSocket *)o, kNetEventEstablished);
        goto done;
    }
    if (o != 0) {
        o->stream = s->stream;
        s->stream = 0;
        buffer = o->buffer;
        o->buffer = s->buffer;
        s->buffer = buffer;
        cookie = o->cookie;
        o->cookie = s->cookie;
        s->cookie = cookie;
        *o->cookie = o;
        *s->cookie = s;
        AddressDuplicate(&o->local, &s->local);
        AddressDuplicate(&o->remote, &s->remote);
        AddressComposeEmpty(&s->remote);
        s->state = kStateClosed;
        o->state = kStateOpen;
        AtomicMaskApply(&o->flags, kFlagSocket);
        AtomicMaskClear(&o->flags, kFlagNoBuffer);
        NetworkMakeCallback(o->proc, o->refcon, (NetSocket *)o, kNetEventEstablished);
        StreamCreateStreamMacTCP(s);
    } else {
        s->state = kStateClosing;
        AddressComposeEmpty(&s->remote);
        StreamAbortAsyncMacTCP(s);
    }
done:
    return 0;
}

int32_t _StreamOpenClientMacTCP(TCPMacTCP *s, NetAddress *local, const NetAddress *remote, ULong timeout)
{
    unsigned short remotePort;
    ULong remoteHost;
    TCPiopb pb;
    unsigned short localPort;
    ULong localHost;
    int32_t err;
    ULongLong deadline;

    remoteHost = 0;
    remotePort = 0;
    localHost = 0;
    localPort = 0;
    ASSERT(AddressToNetworkStack(remote) == kStackInet);
    s->sendBytes = 0;
    THROW_ERR(QueueCreate(&s->sendQueue));
    AtomicMaskClear(&s->flags, kFlagNoBuffer);
    AtomicMaskClear(&s->flags, kFlagData);
    if (local != 0)
        AddressDecomposeTCPIP(local, &localPort, &localHost);
    AddressDecomposeTCPIP(remote, &remotePort, &remoteHost);
    pb.ioCompletion = 0;
    pb.ioResult = 0;
    pb.ioCRefNum = gMacTCPRefNum;
    pb.csCode = TCPCreate;
    pb.tcpStream = 0;
    pb.csParam.create.rcvBuff = s->buffer;
    pb.csParam.create.rcvBuffLen = kTcpBuffer;
    pb.csParam.create.notifyProc = sStreamNotify;
    pb.csParam.create.userDataPtr = (Ptr)s->cookie;
    THROW_ERR_AS(PBControlSync((ParmBlkPtr)&pb), kNetErrOpenFailed);
    s->stream = pb.tcpStream;
    s->state = kStateConnecting;
    s->ctlPb.ioCompletion = sStreamDone;
    s->ctlPb.ioResult = 0;
    s->ctlPb.ioCRefNum = gMacTCPRefNum;
    s->ctlPb.csCode = TCPActiveOpen;
    s->ctlPb.tcpStream = s->stream;
    s->ctlPb.csParam.open.ulpTimeoutValue = 0;
    s->ctlPb.csParam.open.ulpTimeoutAction = 0;
    s->ctlPb.csParam.open.validityFlags = 0;
    s->ctlPb.csParam.open.commandTimeoutValue = 15;
    s->ctlPb.csParam.open.remoteHost = remoteHost;
    s->ctlPb.csParam.open.remotePort = remotePort;
    s->ctlPb.csParam.open.localHost = localHost;
    s->ctlPb.csParam.open.localPort = localPort;
    s->ctlPb.csParam.open.tosFlags = 0;
    s->ctlPb.csParam.open.precedence = 0;
    s->ctlPb.csParam.open.dontFrag = 0;
    s->ctlPb.csParam.open.timeToLive = 0;
    s->ctlPb.csParam.open.security = 0;
    s->ctlPb.csParam.open.optionCnt = 0;
    s->ctlPb.csParam.open.userDataPtr = (Ptr)s->cookie;
    err = PBControlAsync((ParmBlkPtr)&s->ctlPb);
    if (pb.ioResult == duplicateSocket) /* BUG: s->ctlPb is meant, here and below */
        THROW_ERR_AS(pb.ioResult, kNetErrConnectFailed);
    if (pb.ioResult == connectionTerminated)
        THROW_ERR_AS(pb.ioResult, kNetErrRefused);
    THROW_IF(pb.ioResult != 0 && pb.ioResult != inProgress, kNetErrConnectFailed);
    THROW_ERR_AS(err, kNetErrConnectFailed);
    if (timeout != 0) {
        deadline = TimerGetMilliseconds() + timeout;
        while (s->state == kStateConnecting && (long long)(deadline - TimerGetMilliseconds()) > 0)
            SystemIdle();
        if (s->state == kStateConnecting) {
            _StreamCloseMacTCP((NetSocket *)s, 0);
            THROW(kATErrTimedOut);
        }
    }
done:
    if (err != 0)
        s->state = kStateClosed;
    return err;
}

int32_t _StreamSendMacTCP(void *ref, NetChunk *chunk)
{
    TCPMacTCP *s;
    int32_t err;

    s = ref;
    err = 0;
    THROW_IF(s->state == kStateClosed || s->state == kStateDead, kNetErrNotOpen);
    AtomicIncrement(&s->sendBytes, chunk->length);
    QueueInsert(&s->sendQueue, &chunk->link);
    StreamPostMacTCP(s);
done:
    return err;
}

int32_t _StreamFlushMacTCP(NetSocket *sock)
{
    TCPMacTCP *s;
    int32_t err;
    LockData token;
    TCPiopb pb;
    unsigned char finished;

    s = (TCPMacTCP *)sock;
    err = 0;
    ASSERT_STATE_TEXT(!SystemCheckCallback(), "Unsafe operation from interrupt time");
    THROW_IF(s->state == kStateClosed || s->state == kStatePeerClosed || s->state == kStateDead, kNetErrNotOpen);
    AtomicEnterCritical(token);
    s->state = kStateSendDown;
    AtomicLeaveCritical(token);
    while (s->sending != 0 && s->state == kStateSendDown)
        SystemIdle();
    if (s->state == kStateSendDown) {
        /* BUG: finished is never cleared before the wait */
        pb.ioCompletion = sStreamSync;
        pb.ioResult = 0;
        pb.ioCRefNum = gMacTCPRefNum;
        pb.csCode = TCPClose;
        pb.tcpStream = s->stream;
        pb.csParam.close.ulpTimeoutValue = 15;
        pb.csParam.close.ulpTimeoutAction = 0;
        pb.csParam.close.validityFlags = timeoutValue | timeoutAction;
        pb.csParam.close.filler = 0;
        pb.csParam.close.userDataPtr = (Ptr)&finished;
        TRACE_ERR(PBControlAsync((ParmBlkPtr)&pb));
        while (err == 0 && !finished)
            SystemIdle();
        THROW_ERR_AS(pb.ioResult, kNetErrUnexpected);
    } else {
        THROW_IF(s->state == kStateClosed ||
                 s->state == kStatePeerClosed || s->state == kStateDead, kNetErrNotOpen);
    }
done:
    return err;
}

void _StreamCloseMacTCP(NetSocket *sock, unsigned char graceful)
{
    unsigned char wait;
    unsigned char close;
    TCPMacTCP *s;
    unsigned char abort;
    int32_t err;
    unsigned char waitEnd;
    TCPiopb pb;
    unsigned char finished;

    s = (TCPMacTCP *)sock;
    err = 0;
    waitEnd = 0;
    wait = 0;
    close = 0;
    abort = 0;
    finished = 0;
    ASSERT_STATE_TEXT(!SystemCheckCallback(), "Unsafe operation from interrupt time");
    switch (s->state) {
    case kStateClosed:
    case kStateListening:
    case kStateAccepting:
        wait = 0;
        abort = 0;
        close = 0;
        waitEnd = 0;
        break;
    case kStateConnecting:
        wait = 0;
        abort = 1;
        close = 0;
        waitEnd = 0;
        break;
    case kStateOpen:
        abort = graceful == 0;
        wait = 1;
        close = 1;
        waitEnd = 1;
        break;
    case kStateSendDown:
        abort = graceful == 0;
        wait = 1;
        close = 1;
        waitEnd = 1;
        break;
    case kStatePeerClosed:
        abort = graceful == 0;
        wait = 1;
        close = 1;
        waitEnd = 0;
        break;
    case kStateClosing:
        abort = graceful == 0;
        wait = 1;
        close = 1;
        waitEnd = 0;
        break;
    case kStateDead:
        wait = 1;
        abort = 0;
        close = 0;
        waitEnd = 0;
        break;
    }
    if (s->state != kStateClosed)
        s->state = kStateClosing;
    if (s->stream != 0 && wait) {
        s->state = kStateClosing;
        while (s->sending != 0 || !QueueIsEmpty(&s->sendQueue))
            SystemIdle();
    }
    if (s->stream != 0 && abort) {
        finished = 0;
        pb.ioCompletion = sStreamSync;
        pb.ioResult = 0;
        pb.ioCRefNum = gMacTCPRefNum;
        pb.csCode = TCPAbort;
        pb.tcpStream = s->stream;
        pb.csParam.abort.userDataPtr = (Ptr)&finished;
        TRACE_ERR(PBControlAsync((ParmBlkPtr)&pb));
        while (err == 0 && !finished)
            SystemIdle();
    } else if (s->stream != 0 && close) {
        finished = 0;
        pb.ioCompletion = sStreamSync;
        pb.ioResult = 0;
        pb.ioCRefNum = gMacTCPRefNum;
        pb.csCode = TCPClose;
        pb.tcpStream = s->stream;
        pb.csParam.close.ulpTimeoutValue = 15;
        pb.csParam.close.ulpTimeoutAction = 1;
        pb.csParam.close.validityFlags = timeoutValue | timeoutAction;
        pb.csParam.close.filler = 0;
        pb.csParam.close.userDataPtr = (Ptr)&finished;
        TRACE_ERR(PBControlAsync((ParmBlkPtr)&pb));
        while (err == 0 && !finished)
            SystemIdle();
    }
    while (s->stream != 0 && waitEnd && s->state != kStateClosed && s->state != kStatePeerClosed
           && s->state != kStateDead)
        SystemIdle();
    if (s->stream != 0) {
        pb.ioCompletion = 0;
        pb.ioResult = 0;
        pb.ioCRefNum = gMacTCPRefNum;
        pb.csCode = TCPRelease;
        pb.tcpStream = s->stream;
        pb.csParam.create.rcvBuff = 0;
        pb.csParam.create.rcvBuffLen = 0;
        pb.csParam.create.notifyProc = 0;
        pb.csParam.create.userDataPtr = (Ptr)&finished;
        PBControlSync((ParmBlkPtr)&pb);
        s->stream = 0;
    }
    s->state = kStateClosed;
    AtomicMaskClear(&s->flags, kFlagSocket);
    AtomicMaskClear(&s->flags, kFlagNoBuffer);
    AtomicMaskClear(&s->flags, kFlagData);
    QueueDispose(&s->sendQueue);
    s->sendBytes = 0;
    NetworkMakeCallback(s->proc, s->refcon, (NetSocket *)s, kNetEventClosed);
}

int32_t _StreamGetAddressMacTCP(TCPMacTCP *s, NetAddress *local, NetAddress *remote)
{
    int32_t err;

    err = 0;
    TRACE_IF(s->state == kStateClosed || s->state == kStateDead, kNetErrNotOpen);
    if (err != 0) {
        AddressComposeEmpty(local);
        AddressComposeEmpty(remote);
    } else {
        AddressDuplicate(local, &s->local);
        AddressDuplicate(remote, &s->remote);
    }
    return err;
}

void StreamCreateStreamMacTCP(TCPMacTCP *s)
{
    s->ctlPb.ioCompletion = sStreamDone;
    s->ctlPb.ioResult = 0;
    s->ctlPb.ioCRefNum = gMacTCPRefNum;
    s->ctlPb.csCode = TCPCreate;
    s->ctlPb.tcpStream = 0;
    s->ctlPb.csParam.create.rcvBuff = s->buffer;
    s->ctlPb.csParam.create.rcvBuffLen = kTcpBuffer;
    s->ctlPb.csParam.create.notifyProc = sStreamNotify;
    s->ctlPb.csParam.create.userDataPtr = (Ptr)s->cookie;
    PBControlAsync((ParmBlkPtr)&s->ctlPb);
}

static void StreamListenMacTCP(TCPMacTCP *s)
{
    int32_t err;

    err = 0;
    s->state = kStateListening;
    AtomicMaskApply(&s->flags, kFlagSocket);
    s->ctlPb.ioCompletion = sStreamDone;
    s->ctlPb.ioResult = 0;
    s->ctlPb.ioCRefNum = gMacTCPRefNum;
    s->ctlPb.csCode = TCPPassiveOpen;
    s->ctlPb.tcpStream = s->stream;
    s->ctlPb.csParam.open.ulpTimeoutValue = 0;
    s->ctlPb.csParam.open.ulpTimeoutAction = 0;
    s->ctlPb.csParam.open.validityFlags = 0;
    s->ctlPb.csParam.open.commandTimeoutValue = 0;
    s->ctlPb.csParam.open.remoteHost = 0;
    s->ctlPb.csParam.open.remotePort = 0;
    s->ctlPb.csParam.open.localHost = s->listenHost;
    s->ctlPb.csParam.open.localPort = s->listenPort;
    s->ctlPb.csParam.open.tosFlags = 0;
    s->ctlPb.csParam.open.precedence = 0;
    s->ctlPb.csParam.open.dontFrag = 0;
    s->ctlPb.csParam.open.timeToLive = 0;
    s->ctlPb.csParam.open.security = 0;
    s->ctlPb.csParam.open.optionCnt = 0;
    s->ctlPb.csParam.open.userDataPtr = (Ptr)s->cookie;
    TRACE_ERR(PBControlAsync((ParmBlkPtr)&s->ctlPb));
    if (err != 0)
        AtomicMaskClear(&s->flags, kFlagSocket);
    if (err != 0)
        s->state = kStateClosed;
}

void StreamPostMacTCP(TCPMacTCP *s)
{
    LockData token;
    unsigned char post;
    int32_t e;

    post = 0;
    AtomicEnterCritical(token);
    if (s->sending == 0 && (s->sending = NetworkQueuePoll(&s->sendQueue)) != 0)
        post = 1;
    AtomicLeaveCritical(token);
    if (post) {
        s->wds[0].length = s->sending->length;
        s->wds[0].ptr = s->sending->data;
        s->wds[1].length = 0;
        s->sendPb.ioCompletion = sStreamDone;
        s->sendPb.ioResult = 0;
        s->sendPb.ioCRefNum = gMacTCPRefNum;
        s->sendPb.csCode = TCPSend;
        s->sendPb.tcpStream = s->stream;
        s->sendPb.csParam.send.ulpTimeoutValue = 0;
        s->sendPb.csParam.send.ulpTimeoutAction = 0;
        s->sendPb.csParam.send.validityFlags = 0;
        s->sendPb.csParam.send.pushFlag = 0;
        s->sendPb.csParam.send.urgentFlag = 0;
        s->sendPb.csParam.send.filler = 0;
        s->sendPb.csParam.send.wdsPtr = (Ptr)s->wds;
        s->sendPb.csParam.send.sendFree = 0;
        s->sendPb.csParam.send.sendLength = 0;
        s->sendPb.csParam.send.userDataPtr = (Ptr)s->cookie;
        e = PBControlAsync((ParmBlkPtr)&s->sendPb);
        if (e != 0 && e == connectionTerminated) {
            s->state = kStateClosed;
            NetworkMakeCallback(s->proc, s->refcon, (NetSocket *)s, kNetEventAborted);
        }
    }
}

void StreamReceiveMacTCP(TCPMacTCP *s)
{
    int32_t err;
    NetChunk *chunk;

    err = 0;
    if (AtomicMaskTest(&s->flags, kFlagData) && !AtomicMaskApply(&s->flags, kFlagBusy)) {
        chunk = NetworkQueuePoll(s->freeList);
        if (chunk == 0 && !AtomicMaskApply(&s->flags, kFlagNoBuffer)) {
            NetworkMakeCallback(s->proc, s->refcon, (NetSocket *)s, kNetEventNeedBuffers);
            chunk = NetworkQueuePoll(s->freeList);
        }
        s->receiving = chunk;
        if (chunk != 0) {
            AtomicMaskClear(&s->flags, kFlagData);
            s->receiving->length = 0;
            s->ctlPb.ioCompletion = sStreamDone;
            s->ctlPb.ioResult = 0;
            s->ctlPb.ioCRefNum = gMacTCPRefNum;
            s->ctlPb.csCode = TCPRcv;
            s->ctlPb.tcpStream = s->stream;
            s->ctlPb.csParam.receive.commandTimeoutValue = 0;
            s->ctlPb.csParam.receive.markFlag = 0;
            s->ctlPb.csParam.receive.urgentFlag = 0;
            s->ctlPb.csParam.receive.filler = 0;
            s->ctlPb.csParam.receive.rcvBuff = s->receiving->data;
            s->ctlPb.csParam.receive.rcvBuffLen = s->receiving->size;
            s->ctlPb.csParam.receive.rdsPtr = 0;
            s->ctlPb.csParam.receive.secondTimeStamp = 0;
            s->ctlPb.csParam.receive.userDataPtr = (Ptr)s->cookie;
            err = PBControlAsync((ParmBlkPtr)&s->ctlPb);
            if (err != 0 && err == connectionTerminated) {
                s->state = kStateClosed;
                NetworkMakeCallback(s->proc, s->refcon, (NetSocket *)s, kNetEventAborted);
            }
        }
        if (chunk == 0 || err != 0) {
            AtomicMaskClear(&s->flags, kFlagBusy);
            StreamReceiveMacTCP(s); /* BUG: no end while there is no buffer */
        }
    }
}

void StreamAbortAsyncMacTCP(TCPMacTCP *s)
{
    s->ctlPb.ioCompletion = sStreamDone;
    s->ctlPb.ioResult = 0;
    s->ctlPb.ioCRefNum = gMacTCPRefNum;
    s->ctlPb.csCode = TCPAbort;
    s->ctlPb.tcpStream = s->stream;
    s->ctlPb.csParam.abort.userDataPtr = (Ptr)s->cookie;
    PBControlAsync((ParmBlkPtr)&s->ctlPb);
}

void StreamCloseAsyncMacTCP(TCPMacTCP *s)
{
    s->ctlPb.ioCompletion = sStreamDone;
    s->ctlPb.ioResult = 0;
    s->ctlPb.ioCRefNum = gMacTCPRefNum;
    s->ctlPb.csCode = TCPClose;
    s->ctlPb.tcpStream = 0; /* BUG: s->stream is meant */
    s->ctlPb.csParam.close.ulpTimeoutValue = 0;
    s->ctlPb.csParam.close.ulpTimeoutAction = 0;
    s->ctlPb.csParam.close.validityFlags = 0;
    s->ctlPb.csParam.close.filler = 0;
    s->ctlPb.csParam.close.userDataPtr = (Ptr)s->cookie;
    PBControlAsync((ParmBlkPtr)&s->ctlPb);
    s->state = kStateClosed;
}

static void StreamDoneMacTCP(TCPiopb *pb)
{
    TCPMacTCP *s;

    switch (pb->csCode) {
    case TCPCreate:
        s = *(TCPMacTCP **)pb->csParam.create.userDataPtr;
        if (pb->ioResult == 0) {
            SystemEnterCallback(1);
            s->stream = pb->tcpStream;
            StreamListenMacTCP(s);
            SystemLeaveCallback(1);
        }
        break;
    case TCPPassiveOpen:
        s = *(TCPMacTCP **)pb->csParam.open.userDataPtr;
        if (pb->ioResult == 0) {
            SystemEnterCallback(1);
            AddressComposeTCPIP(&s->local, s->ctlPb.csParam.open.localPort, s->ctlPb.csParam.open.localHost);
            AddressComposeTCPIP(&s->remote, s->ctlPb.csParam.open.remotePort,
                                s->ctlPb.csParam.open.remoteHost);
            s->state = kStateAccepting;
            NetworkMakeCallback(s->proc, s->refcon, (NetSocket *)s, kNetEventIncoming);
            SystemLeaveCallback(1);
        }
        break;
    case TCPActiveOpen:
        s = *(TCPMacTCP **)pb->csParam.open.userDataPtr;
        if (pb->ioResult == 0) {
            SystemEnterCallback(1);
            AtomicMaskApply(&s->flags, kFlagSocket);
            AddressComposeTCPIP(&s->local, s->ctlPb.csParam.open.localPort, s->ctlPb.csParam.open.localHost);
            AddressComposeTCPIP(&s->remote, s->ctlPb.csParam.open.remotePort,
                                s->ctlPb.csParam.open.remoteHost);
            s->state = kStateOpen;
            NetworkMakeCallback(s->proc, s->refcon, (NetSocket *)s, kNetEventEstablished);
            SystemLeaveCallback(1);
        }
        break;
    case TCPSend:
        s = *(TCPMacTCP **)pb->csParam.send.userDataPtr;
        if (pb->ioResult == 0) {
            SystemEnterCallback(1);
            AtomicIncrement(&s->sendBytes, -s->sending->length);
            QueueInsert(s->sentList, &s->sending->link);
            s->sending = 0;
            StreamPostMacTCP(s);
            NetworkMakeCallback(s->proc, s->refcon, (NetSocket *)s, kNetEventSent);
            SystemLeaveCallback(1);
        }
        break;
    case TCPRcv:
        s = *(TCPMacTCP **)pb->csParam.receive.userDataPtr;
        if (pb->ioResult == 0) {
            SystemEnterCallback(1);
            s->receiving->length = s->ctlPb.csParam.receive.rcvBuffLen;
            QueueInsert(s->recvList, &s->receiving->link);
            s->receiving = 0;
            NetworkMakeCallback(s->proc, s->refcon, (NetSocket *)s, kNetEventReceived);
            AtomicMaskClear(&s->flags, kFlagBusy);
            StreamReceiveMacTCP(s);
            SystemLeaveCallback(1);
        }
        break;
    case TCPAbort:
        s = *(TCPMacTCP **)pb->csParam.abort.userDataPtr;
        if (pb->ioResult == 0) {
            SystemEnterCallback(1);
            StreamCloseAsyncMacTCP(s);
            SystemLeaveCallback(1);
        }
        break;
    case TCPClose:
        s = *(TCPMacTCP **)pb->csParam.close.userDataPtr;
        if (pb->ioResult == 0) {
            SystemEnterCallback(1);
            StreamListenMacTCP(s);
            SystemLeaveCallback(1);
        }
        break;
    }
}

static void StreamSyncDoneMacTCP(TCPiopb *pb)
{
    switch (pb->csCode) {
    case TCPAbort:
        *pb->csParam.abort.userDataPtr = 1;
        break;
    case TCPClose:
        *pb->csParam.close.userDataPtr = 1;
        break;
    }
}

static pascal void StreamNotifyMacTCP(StreamPtr stream, unsigned short event, Ptr userData,
                                      unsigned short terminReason, struct ICMPReport *report)
{
    TCPMacTCP *s;
    unsigned char quiet;

    quiet = 0;
    s = *(TCPMacTCP **)userData;
    SystemEnterCallback(1);
    switch (event) {
    case TCPDataArrival:
        AtomicMaskApply(&s->flags, kFlagData);
        StreamReceiveMacTCP(s);
        break;
    case TCPClosing:
        if (s->state == kStateOpen) {
            s->state = kStatePeerClosed;
            NetworkMakeCallback(s->proc, s->refcon, (NetSocket *)s, kNetEventPeerClosed);
        } else if (s->state == kStateClosing) {
            s->state = kStateClosed;
        }
        break;
    case TCPTerminate:
        if (s->state == kStateConnecting || s->state == kStateClosed)
            quiet = 1;
        switch (terminReason) {
        case TCPRemoteAbort:
            if (!quiet) {
                s->state = kStateDead;
                NetworkMakeCallback(s->proc, s->refcon, (NetSocket *)s, kNetEventFailed);
            }
            break;
        case TCPNetworkFailure:
            if (!quiet) {
                s->state = kStateDead;
                NetworkMakeCallback(s->proc, s->refcon, (NetSocket *)s, kNetEventFailed);
            }
            break;
        case TCPULPTimeoutTerminate:
            if (!quiet)
                s->state = kStateClosed;
            break;
        case TCPULPAbort:
            if (!quiet)
                s->state = kStateClosed;
            break;
        case TCPULPClose:
            if (!quiet)
                s->state = kStateClosed;
            break;
        default:
            if (!quiet) {
                s->state = kStateClosed;
                NetworkMakeCallback(s->proc, s->refcon, (NetSocket *)s, kNetEventAborted);
            }
            break;
        }
        break;
    }
    SystemLeaveCallback(1);
}

#endif
