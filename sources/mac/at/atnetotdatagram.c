/* Open Transport: UDP and DDP sockets */
#include "atnetot.h"

#define kFlagInNotifierUDP  20

#define kFlagReportReset    16
#define kFlagUnique         19
#define kFlagResetKnown     17
#define kFlagResetBusy      18
#define kMaxUnbinds         3

/* a socket on Open Transport's UDP or DDP */
typedef struct OTSocket {
    struct OTSocket *next;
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
    int32_t unk13c; /* stand-in: only cleared */
    EndpointRef endpoint;
    MapperRef mapper;
    int32_t nameID;
    MutexList sendQueue;
    NetPacket *sending;
    int32_t sendBytes;
    NetAddress reset;
    InetInterfaceInfo info; /* only ever cleared */
    char name[256];
} OTSocket;

int32_t gOTSocketCount = 0;

extern int32_t ConfigureDatagramOT(OTSocket *s, unsigned char reportReset);
extern void _DatagramChainSend(OTSocket *s);
extern void _DatagramChainRecv(void *ref);
extern void _DatagramChainLook(OTSocket *s);

#line 52
NetSocket *_DatagramCreateOT(NetStackID stack, void *refcon, NetProc proc, MutexList *sentList, MutexList *freeList, MutexList *recvList, MutexList *expeditedList)
{
    int32_t err;
    OTSocket *s;

    err = 0;
    s = MemoryAllocate(sizeof(OTSocket));
    THROW_IF(s == 0, kATErrNoMemory);
    MemoryClear(s, sizeof(OTSocket));
    s->kind = kListDatagram;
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
    s->sendBytes = 0;
    THROW_ERR(QueueCreate(&s->sendQueue));
    s->unk13c = 0;
    _EndpointRegister((NetSocket *)s, kListDatagram);
    gOTSocketCount++;
    NetworkMakeCallback(s->proc, s->refcon, (NetSocket *)s, kNetEventCreated);
    NetworkMakeCallback(s->proc, s->refcon, (NetSocket *)s, kNetEventClosed);
done:
    if (err != 0 && s != 0) {
        _DatagramDisposeOT(s);
        s = 0;
    }
    return (NetSocket *)s;
}

void _DatagramTickleOT(NetSocket *ref)
{
    OTSocket *s;
    Boolean entered;

    s = (OTSocket *)ref;
    if (s->state != kStateClosed)
        NetworkMakeCallback(s->proc, s->refcon, (NetSocket *)s, kNetEventTickle);
    if (s->endpoint != 0) {
        if (!QueueIsEmpty(s->freeList) && AtomicMaskClear(&s->flags, kFlagNoBuffer)) {
            entered = OTEnterNotifier(s->endpoint);
            _DatagramChainRecv(s);
            if (entered)
                OTLeaveNotifier(s->endpoint);
        }
        if (AtomicMaskClear(&s->flags, kFlagSendRetry)) {
            entered = OTEnterNotifier(s->endpoint);
            _DatagramChainSend(s);
            if (entered)
                OTLeaveNotifier(s->endpoint);
        }
    }
}

void _DatagramDisposeOT(OTSocket *s)
{
    _DatagramCloseOT(s, 0);
    NetworkMakeCallback(s->proc, s->refcon, (NetSocket *)s, kNetEventDisposed);
    QueueDispose(&s->sendQueue);
    _EndpointUnregister((NetSocket *)s, kListDatagram);
    MemoryDeallocate(s);
    gOTSocketCount--;
}

int32_t _DatagramControlOT(void *ref, void *out, ULong option, ULong value)
{
    OTSocket *s;
    int32_t err;
    const char *name;
    char text[256];
    TOption ttl;
    TOptMgmt request;
    TOptMgmt reply;
    UInt8 *buf;

    s = ref;
    err = 0;
    switch (option) {
    case kOptionName:
        name = out;
        THROW_IF(s->stack != kStackAppleTalk, kATErrUnsupported);
        s->name[0] = 0;
        if (value != 0) {
            if (name[0] == '=' && name[1] == ':') {
                THROW_ERR(_GetOpenTransportFlagshipName(text));
                AtomicMaskApply(&s->flags, kFlagUnique);
                StringAppendSafe(text, name + 1, kNameBytes);
                StringCopySafe(s->name, text, kNameBytes);
            } else {
                AtomicMaskClear(&s->flags, kFlagUnique);
                StringCopySafe(s->name, name, kNameBytes);
            }
        }
        break;
    case kOptionReportReset:
        if ((value & 1) != 0) {
            ConfigureDatagramOT(s, 1);
            AtomicMaskApply(&s->flags, kFlagReportReset);
        } else {
            ConfigureDatagramOT(s, 0);
            AtomicMaskClear(&s->flags, kFlagReportReset);
            AtomicMaskClear(&s->flags, kFlagResetKnown);
            AtomicMaskClear(&s->flags, kFlagResetBusy);
        }
        break;
    case kOptionNetMask: {
        NetAddress *address;

        address = out;
        switch (s->stack) {
        case kStackInet:
            if (s->info.fNetmask != 0)
                AddressComposeTCPIP(address, 0, s->info.fNetmask);
            else
                AddressComposeEmpty(address);
            break;
        case kStackAppleTalk:
            AddressComposeATalk(address, 0, 0xff, 0, 0);
            break;
        }
        break;
    }
    case kOptionTtl:
        THROW_IF(s->stack != kStackInet, kATErrUnsupported);
        if (out != 0) {
            buf = (UInt8 *)&ttl;
            ttl.level = INET_IP;
            ttl.name = kIP_TTL;
            ttl.len = kOTOneByteOptionSize;
            ttl.status = 0;
            *(unsigned char *)ttl.value = 0;
            request.opt.buf = buf;
            request.opt.len = kOTOneByteOptionSize;
            request.flags = T_CURRENT;
            reply.opt.buf = buf;
            reply.opt.maxlen = kOTOneByteOptionSize;
            THROW_ERR_AS(OTOptionManagement(s->endpoint, &request, &reply), kNetErrUnexpected);
            *(ULong *)out = *(unsigned char *)ttl.value;
        }
        if (value != 0) {
            ttl.level = INET_IP;
            ttl.name = kIP_TTL;
            ttl.len = kOTOneByteOptionSize;
            ttl.status = 0;
            *(unsigned char *)ttl.value = value < kMaxTtl ? value : kMaxTtl;
            request.opt.buf = (UInt8 *)&ttl;
            request.opt.len = kOTOneByteOptionSize;
            request.flags = T_NEGOTIATE;
            reply.opt.buf = (UInt8 *)&ttl;
            reply.opt.maxlen = kOTFourByteOptionSize;
            THROW_ERR_AS(OTOptionManagement(s->endpoint, &request, &reply), kNetErrUnexpected);
        }
        break;
    default:
        THROW(kATErrUnsupported);
    }
done:
    return err;
}

int32_t _DatagramOpenOT(void *ref, NetAddress *address)
{
    OTSocket *s;
    OSStatus status;
    ULong ip;
    unsigned short port;
    unsigned short net;
    unsigned char node;
    unsigned char socket;
    unsigned char type;
    TRegisterRequest registerRequest;
    TOption value;
    TBind request;
    TBind reply;
    TRegisterReply registerReply;
    TOptMgmt option;
    NBPAddress nbp;
    char unique[256];
#if NOVA_VER > 10006
    NetAddress any;
#endif
    OTConfigurationRef config;
    int32_t err;
    ULong tries;
    unsigned char bind;

    s = ref;
    err = 0;
    config = 0;
    status = 0;
    ip = 0;
    port = 0;
    net = 0;
    node = 0;
    socket = 0;
    type = 0;
    s->state = kStateOpen;
    AtomicMaskClear(&s->flags, kFlagNoBuffer);
    AtomicMaskClear(&s->flags, kFlagData);
    AtomicMaskClear(&s->flags, kFlagSendRetry);
    AtomicMaskClear(&s->flags, kFlagFlow);
    AtomicMaskClear(&s->flags, kFlagResetKnown);
    AtomicMaskClear(&s->flags, kFlagResetBusy);
    switch (s->stack) {
    case kStackInet:
        config = OTCreateConfiguration("udp");
        THROW_IF(config == 0, kATErrNoMemory);
        break;
    case kStackAppleTalk:
        /* BUG: the first configuration is only tested and leaks, the second is not tested */
        THROW_IF(OTCreateConfiguration("ddp") == 0, kATErrNoMemory);
        config = OTCreateConfiguration("ddp");
        break;
    }
    THROW_IF((s->endpoint = OTOpenEndpoint(config, 0, 0, &status)) == 0, kNetErrOpenFailed);
    THROW_ERR(CriticalCreateFromOTProvider(s->lock, s->endpoint));
    if (address != 0) {
        switch (s->stack) {
        case kStackInet:
            AddressDecomposeTCPIP(address, &port, &ip);
            bind = (port != 0 || ip != 0) != 0;
            break;
        case kStackAppleTalk:
            AddressDecomposeATalk(address, &net, &node, &socket, &type);
            bind = (socket != 0 || type != 0) != 0;
            break;
        default:
            bind = 1;
            break;
        }
#if NOVA_VER > 10006
    } else if (SystemMacOSXOrLater()) {
        switch (s->stack) {
        case kStackInet:
            address = &any;
            AddressComposeTCPIP(address, 0, 0);
            bind = 1;
            break;
        case kStackAppleTalk:
            address = &any;
            AddressComposeATalk(address, 0, 0, 0, 0);
            bind = 1;
            break;
        default:
            bind = 0;
            break;
        }
#endif
    } else {
        bind = 0;
    }
    if (bind) {
        request.addr.maxlen = kNameBytes;
        request.addr.len = address->length;
        request.addr.buf = (UInt8 *)&address->family;
    } else {
        request.addr.maxlen = 0;
        request.addr.len = 0;
        request.addr.buf = 0;
    }
    request.qlen = 0;
    reply.addr.maxlen = kNameBytes;
    reply.addr.len = s->local.length;
    reply.addr.buf = (UInt8 *)&s->local.family;
    reply.qlen = 0;
    THROW_ERR_AS(OTBind(s->endpoint, &request, &reply), kNetErrBindFailed);
    AtomicMaskApply(&s->flags, kFlagSocket);
    s->local.length = reply.addr.len;
    if (s->name[0] != 0 && s->stack == kStackAppleTalk) {
        THROW_IF((s->mapper = OTOpenMapper(OTCreateConfiguration("nbp"), 0, &status)) == 0, kNetErrOpenFailed);
        registerRequest.addr.maxlen = reply.addr.maxlen;
        registerRequest.addr.len = reply.addr.len;
        registerRequest.addr.buf = reply.addr.buf;
        registerRequest.flags = 0;
        registerReply.addr.maxlen = 0;
        registerReply.addr.len = 0;
        registerReply.addr.buf = 0;
        registerReply.nameid = 0;
        for (tries = 0; tries < kNameRetries; tries++) {
            _GetOpenTransportATalkUniqueName(s->name, unique, tries);
            registerRequest.name.maxlen = sizeof(nbp);
            registerRequest.name.len = OTInitNBPAddress(&nbp, unique);
            registerRequest.name.buf = (UInt8 *)&nbp;
            err = OTRegisterName(s->mapper, &registerRequest, &registerReply);
            if (err != kOTAddressBusyErr)
                break;
        }
        THROW_ERR_AS(err, kNetErrNameFailed);
        AtomicMaskApply(&s->flags, kFlagHasName);
        s->nameID = registerReply.nameid;
    }
    if (address != 0 && s->stack == kStackInet) {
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
    s->state = kStateOpen;
    if (address != 0) {
        DDPNBPAddress *ddp = (DDPNBPAddress *)&s->local; /* BUG: never true, &s->local.family is meant */

        if (s->stack == kStackAppleTalk && ddp->fAddressType == AF_ATALK_DDPNBP) {
            ddp->fAddressType = AF_ATALK_DDP;
            ddp->fNBPNameBuffer[0] = 0;
            ddp->fPad = 0;
        }
        AddressDuplicate(address, &s->local);
    }
    TRACE_ERR(ConfigureDatagramOT(s, AtomicMaskTest(&s->flags, kFlagReportReset)));
    THROW_ERR_AS(OTInstallNotifier(s->endpoint, kDatagramNotifier, s), kNetErrUnexpected);
    THROW_ERR_AS(OTSetAsynchronous(s->endpoint), kNetErrUnexpected);
    THROW_IF(OTUseSyncIdleEvents != 0 && OTUseSyncIdleEvents(s->endpoint, true) != 0, kNetErrUnexpected);
done:
    if (err != 0)
        DatagramClose(s, 0);
    return err;
}

int32_t _DatagramSendOT(OTSocket *s, NetPacket *packet)
{
    int32_t err;
    Boolean entered;

    err = 0;
    THROW_IF(s->state == kStateClosed, kNetErrNotOpen);
    entered = OTEnterNotifier(s->endpoint);
    QueueInsert(&s->sendQueue, &packet->link);
    AtomicIncrement(&s->sendBytes, packet->length);
    _DatagramChainSend(s);
    if (entered)
        OTLeaveNotifier(s->endpoint);
done:
    return err;
}

void _DatagramCloseOT(void *ref, unsigned char graceful)
{
    OTSocket *s;
    int32_t err;
    char wait;
    ULong tries;

    s = ref;
    err = 0;
    ASSERT_STATE_TEXT(!SystemCheckCallback(), "Unsafe operation from interrupt time");
    if (s->endpoint != 0) {
        OTRemoveNotifier(s->endpoint);
        TRACE_ERR(OTSetSynchronous(s->endpoint));
        if (err == kOTOutStateErr)
            s->endpoint = 0;
    }
    if (s->endpoint != 0) {
        _DatagramChainLook(s);
        wait = graceful;
        while ((unsigned char)wait != 0 && s->sending != 0) {
            SystemIdle();
            _DatagramChainLook(s);
            _DatagramChainSend(s);
        }
        if (AtomicMaskClear(&s->flags, kFlagHasName) && s->mapper != 0 && s->nameID != 0) {
            TRACE_ERR(OTDeleteNameByID(s->mapper, s->nameID));
            s->nameID = 0;
        }
        if (s->mapper != 0) {
            TRACE_ERR(OTSetSynchronous(s->mapper));
            if (err != kOTOutStateErr)
                OTCloseProvider(s->mapper);
            s->mapper = 0;
        }
        if (AtomicMaskClear(&s->flags, kFlagSocket)) {
            tries = 0;
            while (OTUnbind(s->endpoint) == kOTLookErr && graceful) {
                SystemIdle();
                _DatagramChainLook(s);
                if (tries >= kMaxUnbinds)
                    graceful = 0;
                tries++;
            }
        }
        OTCloseProvider(s->endpoint);
#if TARGET_API_MAC_CARBON
        if (SystemMacOSXOrLater() && AtomicMaskTest(&s->flags, kFlagInNotifierUDP)) {
            do {
                SystemIdle();
                MPYield();
            } while (AtomicMaskTest(&s->flags, kFlagInNotifierUDP));
        }
#endif
    }
    s->endpoint = 0;
    CriticalDispose(s->lock);
    s->state = kStateClosed;
    AtomicMaskClear(&s->flags, kFlagNoBuffer);
    AtomicMaskClear(&s->flags, kFlagData);
    AtomicMaskClear(&s->flags, kFlagSendRetry);
    AtomicMaskClear(&s->flags, kFlagFlow);
    AtomicMaskClear(&s->flags, kFlagResetKnown);
    AtomicMaskClear(&s->flags, kFlagResetBusy);
    QueueTransfer(s->freeList, &s->sendQueue);
    MemoryClear(&s->info, sizeof(s->info));
    s->sendBytes = 0;
    s->sending = 0;
    NetworkMakeCallback(s->proc, s->refcon, (NetSocket *)s, kNetEventClosed);
}

int32_t _DatagramGetAddressOT(OTSocket *s, NetAddress *out)
{
    int32_t err;

    err = 0;
    TRACE_IF(s->state == kStateClosed, kNetErrNotOpen);
    if (err != 0)
        AddressComposeEmpty(out);
    else
        AddressDuplicate(out, &s->local);
    return err;
}

static inline NetPacket *_DatagramNextPacket(OTSocket *s)
{
    if (s->sending != 0)
        return s->sending;
    return NetworkQueuePoll(&s->sendQueue);
}

void _DatagramChainSend(OTSocket *s)
{
    unsigned char held;
    NetPacket *packet;
    TUnitData data;
    OTResult err;
    unsigned char done;

    if (s->state != kStateClosed) {
        held = AtomicMaskApply(&s->flags, kFlagSendBusy);
        done = held;
        while (done == 0 && !AtomicMaskTest(&s->flags, kFlagFlow)) {
            packet = _DatagramNextPacket(s);
            s->sending = 0;
            if (packet == 0)
                break;
            data.addr.maxlen = kNameBytes;
            data.addr.len = packet->address.length;
            data.addr.buf = (UInt8 *)&packet->address.family;
            data.opt.maxlen = 0;
            data.opt.len = 0;
            data.opt.buf = 0;
            data.udata.maxlen = packet->capacity;
            data.udata.len = packet->length;
            data.udata.buf = (UInt8 *)packet->data;
            err = OTSndUData(s->endpoint, &data);
            if (err == kOTFlowErr) {
                AtomicMaskApply(&s->flags, kFlagFlow);
                s->sending = packet;
                break;
            }
            if (err == kOTOutOfMemoryErr) {
                AtomicMaskApply(&s->flags, kFlagSendRetry);
                s->sending = packet;
                break;
            }
            if (err == kOTLookErr) {
                _DatagramChainLook(s);
            } else if (err == kOTBadReferenceErr) {
                if (s->state != kStateClosed) {
                    s->state = kStateClosed;
                    NetworkMakeCallback(s->proc, s->refcon, (NetSocket *)s, kNetEventAborted);
                    TRACE(kNetErrNotOpen);
                }
                if (s->endpoint != 0) {
                    OTRemoveNotifier(s->endpoint);
                    TRACE_ERR(OTSetSynchronous(s->endpoint));
                    if (err != kOTOutStateErr)
                        OTCloseProvider(s->endpoint);
                    s->endpoint = 0;
                }
                AtomicIncrement(&s->sendBytes, -packet->length);
                QueueInsert(s->sentList, &packet->link);
                NetworkMakeCallback(s->proc, s->refcon, (NetSocket *)s, kNetEventSent);
            } else {
                AtomicIncrement(&s->sendBytes, -packet->length);
                QueueInsert(s->sentList, &packet->link);
                NetworkMakeCallback(s->proc, s->refcon, (NetSocket *)s, kNetEventSent);
            }
        }
        if (!held) {
            AtomicMaskClear(&s->flags, kFlagSendBusy);
            if (!QueueIsEmpty(&s->sendQueue) && !AtomicMaskTest(&s->flags, kFlagFlow)
                && !AtomicMaskTest(&s->flags, kFlagSendRetry))
                _DatagramChainSend(s);
        }
    }
}

void _DatagramChainRecv(void *ref)
{
    OTSocket *s;
    OTResult err;
    OTResult got;
    NetPacket *packet;
    size_t count;
    OTFlags flags;
    TUnitData data;
    int32_t event;

    s = ref;
    err = 0;
    flags = 0;
    if (s->state != kStateClosed)
        while (err == 0 && AtomicMaskTest(&s->flags, kFlagData) && !AtomicMaskTest(&s->flags, kFlagNoBuffer)) {
            packet = NetworkQueuePoll(s->freeList);
            if (packet == 0 && !AtomicMaskApply(&s->flags, kFlagNoBuffer)) {
                NetworkMakeCallback(s->proc, s->refcon, (NetSocket *)s, kNetEventNeedBuffers);
                packet = NetworkQueuePoll(s->freeList);
            }
            if (packet == 0)
                break;
            AtomicMaskClear(&s->flags, kFlagNoBuffer);
            data.addr.maxlen = kNameBytes;
            data.addr.len = packet->address.length;
            data.addr.buf = (UInt8 *)&packet->address.family;
            data.opt.maxlen = 0;
            data.opt.len = 0;
            data.opt.buf = 0;
            data.udata.maxlen = packet->capacity;
            data.udata.len = packet->length;
            data.udata.buf = (UInt8 *)packet->data;
            got = OTRcvUData(s->endpoint, &data, &flags);
            TRACE_IF_TEXT(got < 0, got, 0);
            if (err == kOTNoDataErr || OTCountDataBytes(s->endpoint, &count) == kOTNoDataErr || count == 0)
                AtomicMaskClear(&s->flags, kFlagData);
            if (err == 0) {
                NetProc proc;
                void *cbref;
                NetSocket *sock;

                packet->address.length = data.addr.len;
                packet->length = data.udata.len;
                QueueInsert((flags & T_EXPEDITED) != 0 ? s->expeditedList : s->recvList, &packet->link);
                proc = s->proc;
                cbref = s->refcon;
                sock = (NetSocket *)s;
                event = kNetEventReceived;
                if ((flags & T_EXPEDITED) != 0)
                    event = kNetEventExpedited;
                NetworkMakeCallback(proc, cbref, sock, event);
            } else if (err == kOTBadReferenceErr) {
                if (s->state != kStateClosed) {
                    s->state = kStateClosed;
                    NetworkMakeCallback(s->proc, s->refcon, (NetSocket *)s, kNetEventAborted);
                    TRACE(kNetErrNotOpen);
                }
                if (s->endpoint != 0) {
                    OTRemoveNotifier(s->endpoint);
                    TRACE_ERR(OTSetSynchronous(s->endpoint));
                    if (err != kOTOutStateErr)
                        TRACE_ERR(OTCloseProvider(s->endpoint));
                    s->endpoint = 0;
                }
            } else {
                QueueInsert(s->freeList, &packet->link);
                if (err == kOTLookErr) {
                    _DatagramChainLook(s);
                    return;
                }
                return;
            }
        }
}

void _DatagramChainLook(OTSocket *s)
{
    OTResult code;

    code = OTLook(s->endpoint);
    if (code != 0)
        _DatagramNotifyOT(s, code, 0, s);
}

int32_t ConfigureDatagramOT(OTSocket *s, unsigned char reportReset)
{
    int32_t err;
    TOption option;
    TOptMgmt request;

    err = 0;
    if (s != 0 && s->state == kStateOpen) {
        option.len = kOTOneByteOptionSize;
        option.level = INET_UDP;
        option.name = UDP_RX_ICMP;
        option.status = 0;
        *(unsigned char *)option.value = reportReset != 0;
        request.opt.buf = (UInt8 *)&option;
        request.opt.len = kOTFourByteOptionSize;
        request.flags = T_NEGOTIATE;
        THROW_ERR_AS(OTOptionManagement(s->endpoint, &request, 0), kNetErrUnexpected);
    }
done:
    return err;
}

pascal void _DatagramNotifyOT(void *ref, OTEventCode code, OTResult result, void *cookie)
{
    OTSocket *s;
    int32_t err;
    unsigned char held;
    Boolean entered;

    s = ref;
    err = 0;
    held = 0;
    TRACE_ERR(result);
    if (SystemMacOSXOrLater())
        held = AtomicMaskApply(&s->flags, kFlagInNotifierUDP);
    if (OTIsSynchronous(s->endpoint) == 0) {
        switch (code) {
        case T_DATA:
        case T_EXDATA: {
            EnterNotifier(s->endpoint, entered);
            AtomicMaskApply(&s->flags, kFlagData);
            _DatagramChainRecv(s);
            LeaveNotifier(s->endpoint, entered);
            break;
        }
        case T_UDERR: {
            TUDErr error;
            char option[kNameBytes];
            NetAddress from;

            EnterNotifier(s->endpoint, entered);
            error.addr.maxlen = kNameBytes;
            error.addr.len = 0;
            error.addr.buf = (UInt8 *)&from.family;
            error.opt.maxlen = kNameBytes;
            error.opt.len = 0;
            error.opt.buf = (UInt8 *)option;
            error.error = 0;
            TRACE_ERR(OTRcvUDErr(s->endpoint, &error));
            if (err == 0 && (from.length = error.addr.len) != 0 && AtomicMaskTest(&s->flags, kFlagReportReset)
                && !AtomicMaskTest(&s->flags, kFlagResetKnown) && !AtomicMaskApply(&s->flags, kFlagResetBusy)) {
                AddressDuplicate(&s->reset, &from);
                AtomicMaskApply(&s->flags, kFlagResetKnown);
                AtomicMaskClear(&s->flags, kFlagResetBusy);
                NetworkMakeCallback(s->proc, s->refcon, (NetSocket *)s, kNetEventReset);
            }
            LeaveNotifier(s->endpoint, entered);
            break;
        }
        case T_GODATA:
        case T_GOEXDATA: {
            EnterNotifier(s->endpoint, entered);
            AtomicMaskClear(&s->flags, kFlagFlow);
            _DatagramChainSend(s);
            LeaveNotifier(s->endpoint, entered);
            break;
        }
        case kOTSyncIdleEvent:
            if (gHasThreads)
                SystemIdle();
            DatagramTickle(s);
            break;
#if NOVA_VER > 10006
        case T_OPTMGMTCOMPLETE:
            break;
#endif
        case kOTProviderWillClose:
        case kOTProviderIsClosed: {
            if (s->state != kStateClosed) {
                s->state = kStateClosed;
                NetworkMakeCallback(s->proc, s->refcon, (NetSocket *)s, kNetEventAborted);
                TRACE(kNetErrNotOpen);
            }
            if (s->endpoint != 0) {
                OTRemoveNotifier(s->endpoint);
                TRACE_ERR(OTSetSynchronous(s->endpoint));
                if (err != kOTOutStateErr)
                    OTCloseProvider(s->endpoint);
                s->endpoint = 0;
            }
            break;
        }
        default: {
            EnterNotifier(s->endpoint, entered);
            LeaveNotifier(s->endpoint, entered);
            break;
        }
        }
    }
    if (SystemMacOSXOrLater() && !held)
        AtomicMaskClear(&s->flags, kFlagInNotifierUDP);
}
