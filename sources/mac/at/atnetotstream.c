/* Open Transport: TCP and ADSP sockets */
#include "atnetot.h"

#define kFlagInNotifierTCP    19

#define kFlagDispose        17
#define kCloseTries         3

unsigned char gOTInitialized = 0;

/* a socket on Open Transport's TCP or ADSP */
typedef struct OTStream {
    struct OTStream *next;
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
    EndpointRef endpoint;
    OTSequence sequence;
    MapperRef mapper;
    OTNameID nameID;
    TBind bind;
    NetAddress peer;
    MutexList sendQueue;
    NetChunk *sending;
    int32_t sendBytes;
    char name[256]; /* an ADSP server's in NBP; the game opens none */
} OTStream;

extern int32_t _StreamChainOpen(void *ref);
extern void _StreamChainSend(OTStream *s);
extern void _StreamChainRecv(void *ref);
extern void _StreamChainLook(OTStream *s);
extern void _StreamChainClose(OTStream *s);

#line 50
NetStream *_StreamCreateOT(NetStackID stack, void *refcon, NetProc proc, MutexList *sentList, MutexList *freeList, MutexList *recvList, MutexList *expeditedList)
{
    int32_t err;
    OTStream *s;

    err = 0;
    s = MemoryAllocate(sizeof(OTStream));
    THROW_IF(s == 0, kATErrNoMemory);
    MemoryClear(s, sizeof(OTStream));
    s->kind = kListStream;
    s->stack = stack;
    s->state = kStateClosed;
    s->proc = proc;
    s->refcon = refcon;
    s->flags = 0;
    s->freeList = freeList;
    s->sentList = sentList;
    s->recvList = recvList;
    s->expeditedList = expeditedList;
    s->sending = 0;
    THROW_ERR(QueueCreate(&s->sendQueue));
    s->connectError = 0;
    THROW_ERR(_StreamChainOpen(s));
    _EndpointRegister((NetSocket *)s, kListStream);
    gOTSocketCount++;
    NetworkMakeCallback(s->proc, s->refcon, (NetSocket *)s, kNetEventCreated);
    NetworkMakeCallback(s->proc, s->refcon, (NetSocket *)s, kNetEventClosed);
done:
    if (err != 0 && s != 0) {
        _StreamDisposeOT((NetSocket *)s);
        s = 0;
    }
    return (NetStream *)s;
}

void _StreamTickleOT(OTStream *s)
{
    Boolean entered;

    if (s->state != kStateClosed)
        NetworkMakeCallback(s->proc, s->refcon, (NetSocket *)s, kNetEventTickle);
    if (s->endpoint != 0) {
        if (!QueueIsEmpty(s->freeList) && AtomicMaskClear(&s->flags, kFlagNoBuffer)) {
            entered = OTEnterNotifier(s->endpoint);
            _StreamChainRecv(s);
            if (entered)
                OTLeaveNotifier(s->endpoint);
        }
        if (AtomicMaskClear(&s->flags, kFlagSendRetry)) {
            entered = OTEnterNotifier(s->endpoint);
            _StreamChainSend(s);
            if (entered)
                OTLeaveNotifier(s->endpoint);
        }
    }
}

void _StreamDisposeOT(NetSocket *sock)
{
    OTStream *s;

    s = (OTStream *)sock;
    AtomicMaskApply(&s->flags, kFlagDispose);
    _StreamCloseOT(sock, 0);
    _StreamChainClose(s);
    NetworkMakeCallback(s->proc, s->refcon, (NetSocket *)s, kNetEventDisposed);
    QueueDispose(&s->sendQueue);
    _EndpointUnregister((NetSocket *)s, kListStream);
    MemoryDeallocate(s);
    gOTSocketCount--;
}

int32_t _StreamAcceptServerOT(OTStream *s, void *other)
{
    int32_t err;
    OTStream *o;
    unsigned short state;
    OTResult result;
    TCall call;

    o = other;
    err = 0;
    THROW_IF(s->state == kStateClosed, kNetErrNotOpen);
    if (o != 0) {
        do {
            AtomicMaskClear(&o->flags, kFlagNoBuffer);
            if (s != o) {
                AddressDuplicate(&o->local, &s->local);
                AddressDuplicate(&o->remote, &s->remote);
                AddressComposeEmpty(&s->remote);
            }
            state = o->state;
            o->state = kStateConnecting;
            call.addr.maxlen = 0;
            call.addr.len = 0;
            call.addr.buf = 0;
            call.opt.maxlen = 0;
            call.opt.len = 0;
            call.opt.buf = 0;
            call.udata.maxlen = 0;
            call.udata.len = 0;
            call.udata.buf = 0;
            call.sequence = s->sequence;
            result = OTAccept(s->endpoint, o->endpoint, &call);
            if (result < 0) {
                if (result == kOTLookErr) {
                    _StreamChainLook(s);
                } else {
                    o->state = state;
                    THROW(kNetErrConnectFailed);
                }
            } else if (o != s) {
                s->state = kStateListening;
            }
        } while (result < 0);
    } else {
        call.addr.maxlen = 0;
        call.addr.len = 0;
        call.addr.buf = 0;
        call.opt.maxlen = 0;
        call.opt.len = 0;
        call.opt.buf = 0;
        call.udata.maxlen = 0;
        call.udata.len = 0;
        call.udata.buf = 0;
        call.sequence = s->sequence;
        s->state = kStateListening;
        TRACE_ERR(OTSndDisconnect(s->endpoint, &call));
        AddressComposeEmpty(&s->remote);
    }
done:
    return err;
}

int32_t _StreamOpenClientOT(void *ref, NetAddress *local, const NetAddress *remote, ULong timeout)
{
    OTStream *s;
    int32_t err;
    ULong ip;
    unsigned short port;
    unsigned short net;
    unsigned char node;
    unsigned char socket;
    unsigned char type;
    NetAddress any;
    TBind request;
    TBind reply;
    TCall call;
    TDiscon discon;
#if NOVA_VER <= 10008
    TOption value;
    TOptMgmt option;
#endif
    OTResult look;
    ULongLong deadline;
    Boolean entered;
    unsigned char bind;

    s = ref;
    look = 0;
    ip = 0;
    port = 0;
    net = 0;
    node = 0;
    socket = 0;
    type = 0;
    OTRemoveNotifier(s->endpoint);
    THROW_ERR_AS(OTSetSynchronous(s->endpoint), kNetErrUnexpected);
    AtomicMaskClear(&s->flags, kFlagNoBuffer);
    AtomicMaskClear(&s->flags, kFlagData);
    s->sendBytes = 0;
    if (local != 0) {
        switch (s->stack) {
        case kStackInet:
            AddressDecomposeTCPIP(local, &port, &ip);
            bind = (port != 0 || ip != 0) != 0;
            break;
        case kStackAppleTalk:
            AddressDecomposeATalk(local, &net, &node, &socket, &type);
            bind = (socket != 0 || type != 0) != 0;
            break;
        default:
            bind = 1;
            break;
        }
    } else if (SystemMacOSXOrLater()) {
        switch (s->stack) {
        case kStackInet:
            local = &any;
            AddressComposeTCPIP(local, 0, 0);
            bind = 1;
            break;
        case kStackAppleTalk:
            local = &any;
            AddressComposeATalk(local, 0, 0, 0, 0);
            bind = 1;
            break;
        default:
            bind = 0;
            break;
        }
    } else {
        bind = 0;
    }
    if (bind) {
        request.addr.maxlen = kNameBytes;
        request.addr.len = local->length;
        request.addr.buf = (UInt8 *)&local->family;
    } else {
        request.addr.maxlen = 0;
        request.addr.len = 0;
        request.addr.buf = 0;
    }
    request.qlen = 1;
    reply.addr.maxlen = kNameBytes;
    reply.addr.len = s->local.length;
    reply.addr.buf = (UInt8 *)&s->local.family;
    reply.qlen = 0;
    THROW_ERR_AS(OTBind(s->endpoint, &request, &reply), kNetErrBindFailed);
    s->local.length = reply.addr.len;
    AtomicMaskClear(&s->flags, kFlagReset);
    AtomicMaskApply(&s->flags, kFlagSocket);
#if NOVA_VER <= 10008
    if (local != 0 && s->stack == kStackInet) {
        option.opt.maxlen = kOTFourByteOptionSize;
        option.opt.len = kOTFourByteOptionSize;
        option.opt.buf = (UInt8 *)&value;
        option.flags = T_NEGOTIATE;
        value.len = kOTFourByteOptionSize;
        value.level = INET_IP;
        value.name = kIP_REUSEADDR;
        value.status = 0;
        value.value[0] = 1;
        THROW_ERR_AS(OTOptionManagement(s->endpoint, &option, 0), kNetErrUnexpected); /* BUG: too late, OTBind is done */
    }
#endif
    THROW_ERR_AS(OTInstallNotifier(s->endpoint, kStreamNotifier, s), kNetErrUnexpected);
    THROW_ERR_AS(OTSetAsynchronous(s->endpoint), kNetErrUnexpected);
    THROW_IF(OTUseSyncIdleEvents != 0 && OTUseSyncIdleEvents(s->endpoint, true) != 0, kNetErrUnexpected);
    s->state = kStateConnecting;
    call.addr.maxlen = kNameBytes;
    call.addr.len = remote->length;
    call.addr.buf = (UInt8 *)&remote->family;
    call.opt.maxlen = 0;
    call.opt.len = 0;
    call.opt.buf = 0;
    call.udata.maxlen = 0;
    call.udata.len = 0;
    call.udata.buf = 0;
    call.sequence = 0;
    err = OTConnect(s->endpoint, &call, 0);
    if (err == kOTNoDataErr)
        err = 0;
    if (err == kOTLookErr) {
        look = OTLook(s->endpoint);
        err = 0;
    }
    THROW_ERR_AS(err, kNetErrConnectFailed);
    switch (look) {
    case 0:
        break;
    case T_LISTEN:
        err = OTRcvConnect(s->endpoint, &call);
        if (err == kOTLookErr) {
            THROW_IF(OTLook(s->endpoint) != T_DISCONNECT, kNetErrConnectFailed);
        } else {
            THROW_ERR_AS(err, kNetErrConnectFailed);
            break;
        }
    case T_DISCONNECT:
        OTRcvDisconnect(s->endpoint, &discon);
        THROW(kNetErrRefused);
    default:
        THROW_ERR_AS(err, kNetErrConnectFailed);
        break;
    }
    AddressDuplicate(&s->remote, remote);
    if (local != 0)
        AddressDuplicate(local, &s->local);
    if (timeout != 0) {
        deadline = TimerGetMilliseconds() + timeout;
        while (s->state == kStateConnecting && (long long)(deadline - TimerGetMilliseconds()) > 0)
            SystemWait(10);
        if (s->state == kStateConnecting) {
            entered = OTEnterNotifier(s->endpoint);
            if (s->state == kStateConnecting) {
                OTSndDisconnect(s->endpoint, 0);
                if (entered)
                    OTLeaveNotifier(s->endpoint);
                THROW(kATErrTimedOut);
            }
            if (entered)
                OTLeaveNotifier(s->endpoint);
        }
    }
done:
    if (err != 0)
        _StreamCloseOT((NetSocket *)s, 0);
    return err;
}

int32_t _StreamSendOT(OTStream *s, NetChunk *chunk)
{
    int32_t err;
    Boolean entered;

    err = 0;
    THROW_IF(s->state == kStateClosed || s->state == kStateDead, kNetErrNotOpen);
    entered = OTEnterNotifier(s->endpoint);
    AtomicIncrement(&s->sendBytes, chunk->length);
    QueueInsert(&s->sendQueue, &chunk->link);
    _StreamChainSend(s);
    if (entered)
        OTLeaveNotifier(s->endpoint);
done:
    return err;
}

int32_t _StreamFlushOT(NetSocket *sock)
{
    OTStream *s;
    int32_t err;
    LockData token;

    s = (OTStream *)sock;
    err = 0;
    ASSERT_STATE_TEXT(!SystemCheckCallback(), "Unsafe operation from interrupt time");
    THROW_IF(s->state == kStateClosed || s->state == kStatePeerClosed || s->state == kStateDead, kNetErrNotOpen);
    AtomicEnterCritical(token);
    s->state = kStateSendDown;
    AtomicLeaveCritical(token);
    while (s->sending != 0 && s->state == kStateSendDown)
        SystemIdle();
    if (s->state == kStateSendDown)
        THROW_ERR_AS(OTSndOrderlyDisconnect(s->endpoint), kNetErrUnexpected);
    else
        THROW_IF(s->state == kStateClosed ||
                 s->state == kStatePeerClosed || s->state == kStateDead, kNetErrNotOpen);
done:
    return err;
}

void _StreamCloseOT(NetSocket *sock, unsigned char graceful)
{
    OTStream *s;
    int32_t err;
    unsigned char reopen;
    unsigned char linger;
    unsigned char abortive;
    ULong tries;

    s = (OTStream *)sock;
    err = 0;
    linger = 1;
    reopen = 0;
    abortive = 0;
    ASSERT_STATE_TEXT(!SystemCheckCallback(), "Unsafe operation from interrupt time");
    if (s->endpoint != 0 && AtomicMaskTest(&s->flags, kFlagSocket)) {
        OTRemoveNotifier(s->endpoint);
        TRACE_ERR(OTSetSynchronous(s->endpoint));
#if NOVA_VER <= 10008
        if (err == kOTOutStateErr)
            s->endpoint = kOTInvalidEndpointRef;
#endif
    }
    if (s->endpoint != 0 && AtomicMaskTest(&s->flags, kFlagSocket)) {
        _StreamChainLook(s);
        if (AtomicMaskTest(&s->flags, kFlagReset))
            linger = 0;
        if (s->state != kStateOpen && s->state != kStatePeerClosed)
            graceful = 0;
        if (s->state != kStateDead)
            abortive = 1;
        s->state = kStateClosing;
        if (linger) {
            while (graceful && s->sending != 0) {
                SystemIdle();
                _StreamChainLook(s);
                _StreamChainSend(s);
                if (s->state != kStateClosing)
                    graceful = 0;
            }
            if (graceful) {
                TRACE_ERR(OTSndOrderlyDisconnect(s->endpoint));
                for (tries = 0; tries < kCloseTries && s->state != kStateClosed; tries++) {
                    SystemIdle();
                    _StreamChainLook(s);
                    if (OTGetEndpointState(s->endpoint) == T_IDLE)
                        s->state = kStateClosed;
                }
            } else if (OTGetEndpointState(s->endpoint) == T_IDLE) {
                s->state = kStateClosed;
            }
            if (s->state != kStateClosed) {
                TRACE_ERR(OTIoctl(s->endpoint, I_FLUSH, (void *)FLUSHRW));
                TRACE_ERR(OTSndDisconnect(s->endpoint, 0));
                if (abortive) {
                    s->state = kStateClosed;
                } else {
                    for (tries = 0; tries < kCloseTries && s->state != kStateClosed; tries++) {
                        SystemIdle();
                        _StreamChainLook(s);
                    }
                }
            }
        }
        if (AtomicMaskClear(&s->flags, kFlagHasName) && s->mapper != 0 && s->nameID != 0) {
            TRACE_ERR(OTDeleteNameByID(s->mapper, s->nameID));
            s->nameID = 0;
        }
        if (s->mapper != 0) {
            TRACE_ERR(OTSetSynchronous(s->mapper));
#if NOVA_VER <= 10008
            if (err != kOTOutStateErr)
#endif
            OTCloseProvider(s->mapper);
            s->mapper = 0;
        }
        if (OTUnbind(s->endpoint) != 0) {
            SystemIdle();
            if (OTUnbind(s->endpoint) != 0)
                reopen = 1;
        }
    }
    if (s->endpoint != 0 && !AtomicMaskTest(&s->flags, kFlagDispose)) {
        if (reopen) {
            _StreamChainClose(s);
            THROW_ERR(_StreamChainOpen(s));
        } else {
            OTRemoveNotifier(s->endpoint);
            THROW_ERR_AS(OTInstallNotifier(s->endpoint, kStreamNotifier, s), kNetErrUnexpected);
            THROW_ERR_AS(OTSetAsynchronous(s->endpoint), kNetErrUnexpected);
            THROW_IF(OTUseSyncIdleEvents != 0 && OTUseSyncIdleEvents(s->endpoint, true) != 0, kNetErrUnexpected);
        }
    }
#if NOVA_VER <= 10006
    if (gOTInitialized == 0)
        s->endpoint = kOTInvalidEndpointRef;
    CriticalDispose(s->lock);
#else
    if (gOTInitialized == 0)
        _StreamChainClose(s);
#endif
    s->state = kStateClosed;
    AtomicMaskClear(&s->flags, kFlagNoBuffer);
    AtomicMaskClear(&s->flags, kFlagData);
    AtomicMaskClear(&s->flags, kFlagSendRetry);
    AtomicMaskClear(&s->flags, kFlagFlow);
    AtomicMaskClear(&s->flags, kFlagSocket);
    AtomicMaskClear(&s->flags, kFlagReset);
    s->sequence = 0;
    s->sending = 0;
    s->sendBytes = 0;
    NetworkMakeCallback(s->proc, s->refcon, sock, kNetEventClosed);
done:
    return;
}

int32_t _StreamGetAddressOT(OTStream *s, NetAddress *local, NetAddress *remote)
{
    int32_t err;
    Boolean entered;

    err = 0;
    TRACE_IF(s->state == kStateClosed || s->state == kStateDead, kNetErrNotOpen);
    if (err != 0) {
        AddressComposeEmpty(local);
        AddressComposeEmpty(remote);
    } else {
        entered = OTEnterNotifier(s->endpoint);
        AddressDuplicate(local, &s->local);
        AddressDuplicate(remote, &s->remote);
        if (entered)
            OTLeaveNotifier(s->endpoint);
    }
    return err;
}

int32_t _StreamChainOpen(void *ref)
{
    OTStream *s;
    int32_t err;
    OTConfigurationRef config;
    OSStatus status;

    s = ref;
    err = 0;
    config = 0;
    status = 0;
    AtomicMaskClear(&s->flags, kFlagReset);
    AtomicMaskClear(&s->flags, kFlagSocket);
    switch (s->stack) {
    case kStackInet:
        config = OTCreateConfiguration("tcp");
        THROW_IF(config == 0, kATErrNoMemory);
        break;
    case kStackAppleTalk:
        config = OTCreateConfiguration("adsp");
        THROW_IF(config == 0, kATErrNoMemory);
        break;
    }
    THROW_IF((s->endpoint = OTOpenEndpoint(config, 0, 0, &status)) == 0, kNetErrOpenFailed);
    THROW_ERR(CriticalCreateFromOTProvider(s->lock, s->endpoint));
    THROW_ERR_AS(OTInstallNotifier(s->endpoint, kStreamNotifier, s), kNetErrUnexpected);
    THROW_ERR_AS(OTSetAsynchronous(s->endpoint), kNetErrUnexpected);
    THROW_IF(OTUseSyncIdleEvents != 0 && OTUseSyncIdleEvents(s->endpoint, true) != 0, kNetErrUnexpected);
done:
    return err;
}

static inline NetChunk *_StreamNextChunk(OTStream *s)
{
    if (s->sending != 0)
        return s->sending;
    return NetworkQueuePoll(&s->sendQueue);
}

void _StreamChainSend(OTStream *s)
{
    NetChunk *chunk;
    unsigned char held;
    unsigned char done;
    OTResult err;
    OTResult sent;

    err = 0;
    if (s->state != kStateClosed && s->state != kStateDead) {
        held = AtomicMaskApply(&s->flags, kFlagSendBusy);
        done = held;
        while (!done && !AtomicMaskTest(&s->flags, kFlagFlow)) {
            chunk = _StreamNextChunk(s);
            s->sending = 0;
            if (chunk == 0)
                break;
            sent = OTSnd(s->endpoint, chunk->data, chunk->length, 0);
            if (sent >= 0 && sent < chunk->length || sent == kOTFlowErr) {
                AtomicMaskApply(&s->flags, kFlagFlow);
                if (sent >= 0) {
                    ULong left;

                    left = chunk->length - sent;
                    chunk->length = left;
                    if (left != 0)
                        BlockMoveData(&chunk[sent], chunk, left); /* BUG: chunk->data is meant, twice */
                    AtomicIncrement(&s->sendBytes, -sent);
                }
                s->sending = chunk;
                break;
            }
            if (sent == kOTOutOfMemoryErr) {
                AtomicMaskApply(&s->flags, kFlagSendRetry);
                s->sending = chunk;
                break;
            }
            if (err == kOTLookErr) { /* BUG: sent is meant, here and below */
                _StreamChainLook(s);
            } else if (err == kOTBadReferenceErr) {
                if (s->state != kStateClosed) {
                    s->state = kStateClosed;
                    NetworkMakeCallback(s->proc, s->refcon, (NetSocket *)s, kNetEventAborted);
                    TRACE(kNetErrNotOpen);
                }
                _StreamChainClose(s);
                AtomicIncrement(&s->sendBytes, -chunk->length);
                QueueInsert(s->sentList, &chunk->link);
                NetworkMakeCallback(s->proc, s->refcon, (NetSocket *)s, kNetEventSent);
            } else {
                TRACE_IF_TEXT(sent < 0, sent, 0);
                AtomicIncrement(&s->sendBytes, -chunk->length);
                QueueInsert(s->sentList, &chunk->link);
                NetworkMakeCallback(s->proc, s->refcon, (NetSocket *)s, kNetEventSent);
            }
        }
        if (!held) {
            AtomicMaskClear(&s->flags, kFlagSendBusy);
            if (!QueueIsEmpty(&s->sendQueue) && !AtomicMaskTest(&s->flags, kFlagFlow)
                && !AtomicMaskTest(&s->flags, kFlagSendRetry))
                _StreamChainSend(s);
        }
    }
}

void _StreamChainRecv(void *ref)
{
    OTStream *s;
    OTResult err;
    NetChunk *chunk;
    OTResult got;
    OTFlags flags;
    size_t count;
    Boolean entered;
    int32_t event;

    s = ref;
    err = 0;
    flags = 0;
    if (s->state != kStateClosed && s->state != kStateDead)
        while (err == 0 && AtomicMaskTest(&s->flags, kFlagData)) {
            chunk = NetworkQueuePoll(s->freeList);
            if (chunk == 0 && !AtomicMaskApply(&s->flags, kFlagNoBuffer)) {
                NetworkMakeCallback(s->proc, s->refcon, (NetSocket *)s, kNetEventNeedBuffers);
                chunk = NetworkQueuePoll(s->freeList);
            }
            if (chunk == 0)
                break;
            AtomicMaskClear(&s->flags, kFlagNoBuffer);
            got = OTRcv(s->endpoint, chunk->data, chunk->size, &flags);
            if (got < 0) {
                TRACE_TEXT(got, 0);
                got = 0;
            }
            if (err == kOTNoDataErr || OTCountDataBytes(s->endpoint, &count) == kOTNoDataErr || count == 0)
                AtomicMaskClear(&s->flags, kFlagData);
            if (err == 0 && (chunk->length = got) != 0) {
                NetProc proc;
                void *cbref;
                NetSocket *sock;

                QueueInsert((flags & T_EXPEDITED) != 0 ? s->expeditedList : s->recvList, &chunk->link);
                proc = s->proc;
                cbref = s->refcon;
                sock = (NetSocket *)s;
                event = kNetEventReceived;
                if ((flags & T_EXPEDITED) != 0)
                    event = kNetEventExpedited;
                NetworkMakeCallback(proc, cbref, sock, event);
            } else {
                QueueInsert(s->freeList, &chunk->link);
                if (err == kOTLookErr) {
                    _StreamChainLook(s);
                } else if (err == kOTOutStateErr && OTGetEndpointState(s->endpoint) == T_INREL) {
                    entered = OTEnterNotifier(s->endpoint);
                    AtomicMaskClear(&s->flags, kFlagData);
                    switch (s->state) {
                    case kStateOpen:
                        s->state = kStatePeerClosed;
                        NetworkMakeCallback(s->proc, s->refcon, (NetSocket *)s, kNetEventPeerClosed);
                        break;
                    case kStateSendDown:
                        s->state = kStateDead;
                        NetworkMakeCallback(s->proc, s->refcon, (NetSocket *)s, kNetEventFailed);
                        break;
                    case kStateClosing:
                        s->state = kStateClosed;
                        break;
                    }
                    if (entered)
                        OTLeaveNotifier(s->endpoint);
                } else if (err == kOTBadReferenceErr) {
                    if (s->state != kStateClosed) {
                        s->state = kStateClosed;
                        NetworkMakeCallback(s->proc, s->refcon, (NetSocket *)s, kNetEventAborted);
                        TRACE(kNetErrNotOpen);
                    }
                    _StreamChainClose(s);
                }
                if (err != 0)
                    return;
            }
        }
}

void _StreamChainLook(OTStream *s)
{
    OTResult code;

    code = OTLook(s->endpoint);
    if (code != 0 && code != kEBADFErr && code != kOTStateChangeErr && code >= 0)
        _StreamNotifyOT(s, code, 0, s);
}

void _StreamChainClose(OTStream *s)
{
    int32_t err;

    err = 0;
    if (s->endpoint != 0 && gOTInitialized != 0) {
        OTRemoveNotifier(s->endpoint);
        TRACE_ERR(OTSetSynchronous(s->endpoint));
#if NOVA_VER <= 10008
        if (err != kOTOutStateErr)
#endif
        OTCloseProvider(s->endpoint);
#if TARGET_API_MAC_CARBON
        if (SystemMacOSXOrLater() && AtomicMaskTest(&s->flags, kFlagInNotifierTCP)) {
            do {
                SystemIdle();
            } while (AtomicMaskTest(&s->flags, kFlagInNotifierTCP));
        }
#endif
#if NOVA_VER > 10006
        CriticalDispose(s->lock);
#endif
        s->state = kStateClosed;
    }
    s->endpoint = kOTInvalidEndpointRef;
}

pascal void _StreamNotifyOT(void *ref, OTEventCode code, OTResult result, void *cookie)
{
    int32_t err;
    OTStream *s;
    unsigned char held;
    Boolean entered;

    err = 0;
    held = 0;
    if (code != T_CONNECT || result != kOTCanceledErr) {
        TRACE_ERR(result);
    }
    s = ref;
    if (SystemMacOSXOrLater())
        held = AtomicMaskApply(&s->flags, kFlagInNotifierTCP);
#if NOVA_VER <= 10008
    if (OTIsSynchronous(s->endpoint) == 0 || code == T_ORDREL) {
#else
    if (OTIsSynchronous(s->endpoint) == 0 || code == T_ORDREL || code == kOTProviderWillClose || code == kOTProviderIsClosed) {
#endif
        switch (code) {
        case T_LISTEN: {
            TCall call;

            EnterNotifier(s->endpoint, entered);
            call.addr.maxlen = kNameBytes;
            call.addr.len = s->remote.length;
            call.addr.buf = (UInt8 *)&s->remote.family;
            call.opt.maxlen = 0;
            call.opt.len = 0;
            call.opt.buf = 0;
            call.udata.maxlen = 0;
            call.udata.len = 0;
            call.udata.buf = 0;
            call.sequence = 0;
            s->sequence = 0;
            if (OTListen(s->endpoint, &call) == 0) {
                s->remote.length = call.addr.len;
                s->sequence = call.sequence;
                s->state = kStateAccepting;
                NetworkMakeCallback(s->proc, s->refcon, ref, kNetEventIncoming);
            }
            LeaveNotifier(s->endpoint, entered);
            break;
        }
        case T_CONNECT: {
            EnterNotifier(s->endpoint, entered);
            if (result != kOTCanceledErr) {
                if (OTRcvConnect(s->endpoint, 0) == kOTLookErr)
                    code = OTLook(s->endpoint);
                if (code == T_DISCONNECT) {
                    s->state = kStateDead;
                    NetworkMakeCallback(s->proc, s->refcon, ref, kNetEventFailed);
                } else {
                    s->state = kStateOpen;
                    NetworkMakeCallback(s->proc, s->refcon, ref, kNetEventEstablished);
                }
            }
            LeaveNotifier(s->endpoint, entered);
            break;
        }
        case T_DATA:
        case T_EXDATA: {
            EnterNotifier(s->endpoint, entered);
            AtomicMaskApply(&s->flags, kFlagData);
            if (s->state == kStateOpen || s->state == kStateSendDown)
                _StreamChainRecv(s);
            LeaveNotifier(s->endpoint, entered);
            break;
        }
        case T_DISCONNECT: {
            NetChunk *chunk;
            TDiscon discon;

            EnterNotifier(s->endpoint, entered);
            chunk = QueueRemove(s->freeList);
            if (chunk != 0) {
                discon.udata.maxlen = chunk->size;
                discon.udata.len = 0;
                discon.udata.buf = (UInt8 *)chunk->data;
                discon.reason = 0;
                discon.sequence = 0;
            }
            if (OTRcvDisconnect(s->endpoint, chunk != 0 ? &discon : 0) != 0) {
                if (chunk != 0)
                    QueueInsert(s->freeList, &chunk->link);
            } else {
                if (chunk != 0) {
                    if ((chunk->length = discon.udata.len) != 0) {
                        QueueInsert(s->recvList, &chunk->link);
                        NetworkMakeCallback(s->proc, s->refcon, ref, kNetEventReceived);
                    } else {
                        QueueInsert(s->freeList, &chunk->link);
                    }
                }
                AtomicMaskClear(&s->flags, kFlagData);
                switch (s->state) {
                case kStateConnecting:
                case kStateOpen:
                case kStateSendDown:
                case kStatePeerClosed:
                    s->state = kStateDead;
                    NetworkMakeCallback(s->proc, s->refcon, ref, kNetEventFailed);
                    break;
                case kStateClosing:
                    s->state = kStateClosed;
                    break;
                }
            }
            LeaveNotifier(s->endpoint, entered);
            break;
        }
        case T_DISCONNECTCOMPLETE: {
            EnterNotifier(s->endpoint, entered);
            if (s->state == kStateConnecting) {
                s->state = kStateDead;
                NetworkMakeCallback(s->proc, s->refcon, ref, kNetEventFailed);
            } else {
                s->state = kStateClosed;
            }
            LeaveNotifier(s->endpoint, entered);
            break;
        }
        case T_ORDREL: {
            EnterNotifier(s->endpoint, entered);
            if (OTRcvOrderlyDisconnect(s->endpoint) == 0) {
                AtomicMaskClear(&s->flags, kFlagData);
                switch (s->state) {
                case kStateOpen:
                    s->state = kStatePeerClosed;
                    NetworkMakeCallback(s->proc, s->refcon, ref, kNetEventPeerClosed);
                    break;
                case kStateSendDown:
                    s->state = kStateDead;
                    NetworkMakeCallback(s->proc, s->refcon, ref, kNetEventFailed);
                    break;
                case kStateClosing:
                    s->state = kStateClosed;
                    break;
                }
            }
            LeaveNotifier(s->endpoint, entered);
            break;
        }
        case T_GODATA:
        case T_GOEXDATA: {
            EnterNotifier(s->endpoint, entered);
            AtomicMaskClear(&s->flags, kFlagFlow);
            _StreamChainSend(s);
            LeaveNotifier(s->endpoint, entered);
            break;
        }
        case T_ACCEPTCOMPLETE: {
            EnterNotifier(s->endpoint, entered);
            LeaveNotifier(s->endpoint, entered);
            break;
        }
        case T_PASSCON: {
            EnterNotifier(s->endpoint, entered);
            if (result != 0) {
                s->state = kStateDead;
                AtomicMaskClear(&s->flags, kFlagReset);
                AtomicMaskClear(&s->flags, kFlagSocket);
                NetworkMakeCallback(s->proc, s->refcon, ref, kNetEventFailed);
            } else {
                s->bind.addr.maxlen = kNameBytes;
                s->bind.addr.len = s->peer.length;
                s->bind.addr.buf = (UInt8 *)&s->peer.family;
                s->bind.qlen = 0;
                TRACE_ERR(OTGetProtAddress(s->endpoint, &s->bind, 0));
                if (err != 0)
                    /* BUG: the endpoint where the notifier wants the socket */
                    _StreamNotifyOT(s->endpoint, T_GETPROTADDRCOMPLETE, err, &s->bind);
            }
            LeaveNotifier(s->endpoint, entered);
            break;
        }
        case T_GETPROTADDRCOMPLETE: {
            EnterNotifier(s->endpoint, entered);
            if (result == 0 && s->bind.addr.len != 0) {
                s->peer.length = s->bind.addr.len;
                AddressDuplicate(&s->local, &s->peer);
            }
            s->state = kStateOpen;
            AtomicMaskClear(&s->flags, kFlagReset);
            AtomicMaskApply(&s->flags, kFlagSocket);
            NetworkMakeCallback(s->proc, s->refcon, ref, kNetEventEstablished);
            if (AtomicMaskTest(&s->flags, kFlagData))
                _StreamChainRecv(s);
            LeaveNotifier(s->endpoint, entered);
            break;
        }
        case kOTSyncIdleEvent:
            if (gHasThreads)
                SystemIdle();
            StreamTickle(s);
            break;
        case kOTProviderWillClose:
        case kOTProviderIsClosed:
            if (s->state != kStateClosed) {
                s->state = kStateClosed;
                NetworkMakeCallback(s->proc, s->refcon, ref, kNetEventAborted);
            }
#if NOVA_VER <= 10008
            _StreamChainClose(s);
#endif
            break;
        default: {
            EnterNotifier(s->endpoint, entered);
            LeaveNotifier(s->endpoint, entered);
            break;
        }
        }
    }
    if (SystemMacOSXOrLater() && !held)
        AtomicMaskClear(&s->flags, kFlagInNotifierTCP);
}
