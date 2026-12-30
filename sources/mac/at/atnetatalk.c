/* AppleTalk before Open Transport: DDP, its 68K listener, the ADSP stubs */
#include <Devices.h>
#include <AppleTalk.h>

#include "burgertypes.h"
#include "burger.h"
#include "ambrosia.h"
#include "burgerplat.h"
#include "atnetmac.h"
#include "atfilestr.h"

#if !TARGET_API_MAC_CARBON

#define kFlagPending         16
#define kFlagReportReset     17
#define kFlagUnique          18
#define kNBPMaxNameLength    32 /* OpenTransportProviders.h's names */
#define kNBPWildCard         '='
#define kNBPImbeddedWildCard 0xc5
#define kNBPDefaultZone      '*'
#define kListenerBytes       512
#define kFirstDynamicSocket  128

typedef struct DDPHeader { /* what a write needs in front of its data, from `lap' on */
    char odd;
    unsigned char lap[3];
    unsigned short length;
    unsigned short checksum;
    unsigned short toNet;
    unsigned short fromNet;
    unsigned char toNode;
    unsigned char fromNode;
    unsigned char toSocket;
    unsigned char fromSocket;
    unsigned char type;
} DDPHeader;

typedef struct DDPArrival { /* what the listener notes about a packet */
    unsigned char socket;
    unsigned char type;
    AddrBlock from;
    unsigned short hops;
    unsigned short unused;
    unsigned short length;
} DDPArrival;

/* a socket on DDP: the packet being written, a 68K listener's packet handed to a deferred task */
typedef struct DDPSocket {
    struct DDPSocket *next;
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
    struct DDPSocket *self; /* the completion finds it in front of pb */
    MPPParamBlock pb;
    DDPHeader header;
    WDSElement wds[3];
    Ptr listener;
    unsigned char socket;
    MutexList sendQueue;
    MutexList recvQueue;
    NetPacket *sending;
    NetPacket *receiving;
    DDPArrival arrival;
    char *recvData;
    DeferredTask task;
    int32_t sendBytes;
    NamesTableEntry nte;
    char name[256];
} DDPSocket;

void DatagramPostDDP(DDPSocket *s);
static void DatagramSentDDP(MPPPBPtr pb);
static void DatagramDeferredDDP(DDPSocket *s);
extern Ptr ListenerCreate(void *upp, void *socket);
extern void ListenerDispose(Ptr listener);
Ptr DatagramListenerDDP(Ptr rec, DDPSocket *s);
static RoutineDescriptor sDatagramSentDesc = BUILD_ROUTINE_DESCRIPTOR(uppMPPCompletionProcInfo,
                                                                      DatagramSentDDP);
static MPPCompletionUPP sDatagramSent = &sDatagramSentDesc;
static RoutineDescriptor sDatagramListenerDesc = BUILD_ROUTINE_DESCRIPTOR(kPascalStackBased | RESULT_SIZE(kFourByteCode) | STACK_ROUTINE_PARAMETER(1, kFourByteCode) | STACK_ROUTINE_PARAMETER(2, kFourByteCode), DatagramListenerDDP);
static UniversalProcPtr sDatagramListener = &sDatagramListenerDesc;
static RoutineDescriptor sDatagramDeferredDesc = BUILD_ROUTINE_DESCRIPTOR(uppDeferredTaskProcInfo,
                                                                          DatagramDeferredDDP);
static DeferredTaskUPP sDatagramDeferred = &sDatagramDeferredDesc;

/* the DDP socket listener, 68K, assembled from code68k/ddplistener.c: copied to the system heap, the UPP and the socket patched in at +2 and +6, the VM flag at +10 */
static unsigned short sListenerCode[] = {
    0x600c, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x48e7, 0x40f8, 0x41fa, 0xfff6, 0x2010,
    0x4a80, 0x6708, 0x7005, 0xa08d, 0x4a00, 0x6620, 0x594f, 0x4878, 0x0000, 0x41fa, 0xffda, 0x2050,
    0x2f08, 0x41fa, 0xffce, 0x2050, 0x4e90, 0x201f, 0x4cdf, 0x1f02, 0x2400, 0x660a, 0x4283, 0x4eac,
    0x0002, 0x6000, 0x0094, 0x3601, 0x2642, 0x47eb, 0x000c, 0x2653, 0x4eac, 0x0002, 0x6600, 0x0082,
    0x2242, 0x4269, 0x0000, 0x4269, 0x0001, 0x4269, 0x0008, 0x7400, 0x302a, 0x0004, 0x0240, 0x3c00,
    0xe448, 0xe048, 0x3340, 0x0006, 0x322a, 0x0004, 0x0241, 0x03ff, 0x102a, 0x0003, 0x0c00, 0x0001,
    0x671c, 0x136a, 0x0010, 0x0001, 0x136a, 0x000c, 0x0000, 0x242a, 0x000a, 0xe14a, 0x142a, 0x000f,
    0x927c, 0x000d, 0x6014, 0x136a, 0x0008, 0x0001, 0x136a, 0x0006, 0x0000, 0x142a, 0x0007, 0xe14a,
    0x5b41, 0x2342, 0x0002, 0x3341, 0x000a, 0x594f, 0x2f09, 0x41fa, 0xff36, 0x2050, 0x2f08, 0x41fa,
    0xff2a, 0x2050, 0x4e90, 0x584f, 0x4e75, 0x0000,
};
static Ptr sListener = (Ptr)sListenerCode;

NetSocket *_DatagramCreateDDP(NetStackID stack, void *refcon, NetProc proc, MutexList *sentList,
                              MutexList *freeList, MutexList *recvList, MutexList *expeditedList)
{
    DDPSocket *s;

    ASSERT_STATE(IsMPPOpen());
    s = MemoryAllocate(sizeof(DDPSocket));
    if (s == 0)
        goto done;
    MemoryClear(s, sizeof(DDPSocket));
    s->kind = kListDatagram;
    s->stack = kStackAppleTalk;
    s->state = kStateClosed;
    s->proc = proc;
    s->refcon = refcon;
    s->flags = 0;
    s->freeList = freeList;
    s->sentList = sentList;
    s->recvList = recvList;
    s->expeditedList = expeditedList;
    s->unk13c = 0;
    s->self = s;
    s->task.qType = dtQType;
    s->task.dtAddr = sDatagramDeferred;
    s->task.dtParam = (int32_t)s;
    if (CriticalCreate(s->lock) != 0)
        goto done;
    _EndpointRegister((NetSocket *)s, kListDatagram);
    NetworkMakeCallback(s->proc, s->refcon, (NetSocket *)s, kNetEventCreated);
    NetworkMakeCallback(s->proc, s->refcon, (NetSocket *)s, kNetEventClosed);
done:
    return (NetSocket *)s;
}

void _DatagramTickleDDP(NetSocket *ref)
{
    DDPSocket *s;

    s = (DDPSocket *)ref;
    ASSERT_STATE(IsMPPOpen());
    if (s->state != kStateClosed)
        NetworkMakeCallback(s->proc, s->refcon, (NetSocket *)s, kNetEventTickle);
}

void _DatagramDisposeDDP(DDPSocket *s)
{
    DatagramClose(s, 0);
    NetworkMakeCallback(s->proc, s->refcon, (NetSocket *)s, kNetEventDisposed);
    CriticalDispose(s->lock);
    _EndpointUnregister((NetSocket *)s, kListDatagram);
    MemoryDeallocate(s);
}

int32_t _DatagramControlDDP(DDPSocket *s, void *out, ULong option, ULong value)
{
    int32_t err;
    Str255 entity;
    unsigned char *object;
    unsigned char *type;
    const char *text;
    Handle h;
    int32_t n;
    unsigned char *base;

    err = 0;
    switch (option) {
    case kOptionName:
        s->name[0] = 0;
        text = out;
        if (value == 0)
            break;
        if (text[0] == '=' && text[1] == ':') {
            AtomicMaskApply(&s->flags, kFlagUnique);
            h = (Handle)GetString(kMachineNameResource);
            THROW_IF_AS(h == 0, ResError(), kATErrNoMemory);
            if ((n = (unsigned char)**h + 1) != 0)
                BlockMoveData(*h, entity, n);
            text++;
            object = entity + (unsigned char)**h + 1;
            ReleaseResource(h);
        } else {
            AtomicMaskClear(&s->flags, kFlagUnique);
            base = entity;
            object = base;
            object++;
            /* BUG: kNBPImbeddedWildCard is over 127, so a signed char never equals it */
            while ((n = object - base) <= kNBPMaxNameLength + 1 && *text != 0 && *text != ':' && *text != kNBPWildCard
                   && *text != kNBPImbeddedWildCard && *text != kNBPDefaultZone)
                *object++ = *text++;
            THROW_IF(n <= 1 || n > kNBPMaxNameLength + 1 || *text != ':', kATErrBadParameter);
            *base = (char *)object - (char *)base - 1;
        }
        type = object + 1;
        text++;
        while ((n = type - object) <= kNBPMaxNameLength + 1 && *text != 0 && *text != '@' && *text != kNBPWildCard
               && *text != kNBPImbeddedWildCard && *text != kNBPDefaultZone)
            *type++ = *text++;
        THROW_IF(n <= 1 || n > kNBPMaxNameLength + 1 || (*text != 0 && *text != '@'), kATErrBadParameter);
        object[0] = (char *)type - (char *)object - 1;
        type[0] = 1;
        type[1] = kNBPDefaultZone;
        type[2] = 0;
        StringCopy(s->name, (char *)entity);
        break;
    case kOptionReportReset:
        if ((value & 1) != 0)
            AtomicMaskApply(&s->flags, kFlagReportReset);
        else
            AtomicMaskClear(&s->flags, kFlagReportReset);
        break;
    case kOptionNetMask:
        AddressComposeATalk(out, 0, 0xff, 0, 0);
        break;
    default:
        THROW(kATErrUnsupported);
    }
done:
    return err;
}

int32_t _DatagramOpenDDP(void *ref, NetAddress *address)
{
    DDPSocket *s;
    short net;
    short node;
    int32_t err;
    char unique[256];
    ULong tries;
    ULong n;

    s = ref;
    err = 0;
    ASSERT_STATE(IsMPPOpen());
    s->sendBytes = 0;
    THROW_ERR(QueueCreate(&s->sendQueue));
    THROW_ERR(QueueCreate(&s->recvQueue));
    AtomicMaskClear(&s->flags, kFlagNoBuffer);
    if (address != 0) {
        AddressDecomposeATalk(address, 0, 0, &s->socket, 0);
        THROW_IF(s->socket >= kFirstDynamicSocket, kNetErrBindFailed);
    } else {
        s->socket = 0;
    }
    THROW_IF((s->listener = ListenerCreate(sDatagramListener, s)) == 0, kATErrNoMemory);
    MemoryClear(&s->pb, sizeof(s->pb));
    s->pb.DDP.socket = s->socket;
    s->pb.DDP.u.listener = (DDPSocketListenerUPP)s->listener;
    s->socket = 0;
    THROW_ERR_AS(POpenSkt(&s->pb, false), kNetErrOpenFailed);
    s->socket = s->pb.DDP.socket;
    s->state = kStateOpen;
    THROW_ERR_AS(GetNodeAddress(&node, &net), kNetErrUnexpected);
    AtomicMaskApply(&s->flags, kFlagSocket);
    AddressComposeATalk(&s->local, net, node, s->socket, 0);
    if (s->name[0] != 0) {
        for (tries = 0; tries < kNameRetries; tries++) {
            MakeUniqueNBPName(s->name, unique, tries);
            s->nte.nt.nteAddress.aNet = net;
            s->nte.nt.nteAddress.aNode = node;
            s->nte.nt.nteAddress.aSocket = s->socket;
            s->nte.nt.filler = 0;
            n = StringGetLength(unique);
            if (n != 0)
                BlockMoveData(unique, s->nte.nt.entityData, n);
            s->pb.NBP.interval = 5;
            s->pb.NBP.count = 5;
            s->pb.NBP.nbpPtrs.ntQElPtr = (Ptr)&s->nte;
            s->pb.NBP.parm.verifyFlag = 1;
            err = PRegisterName(&s->pb, false);
            if (err != nbpDuplicate)
                break;
        }
    }
    THROW_ERR_AS(err, kNetErrNameFailed);
    AtomicMaskApply(&s->flags, kFlagHasName);
    if (address != 0)
        AddressDuplicate(address, &s->local);
done:
    if (err != 0)
        DatagramClose(ref, 0);
    return err;
}

int32_t _DatagramSendDDP(void *ref, NetPacket *packet)
{
    DDPSocket *s;

    s = ref;
    ASSERT_STATE(IsMPPOpen());
    QueueInsert(&s->sendQueue, &packet->link);
    AtomicIncrement(&s->sendBytes, packet->length);
    DatagramPostDDP(s);
    return 0;
}

void _DatagramCloseDDP(DDPSocket *s, unsigned char graceful)
{
    MPPParamBlock pb;

    ASSERT_STATE(IsMPPOpen());
    ASSERT_STATE_TEXT(!SystemCheckCallback(), "Unsafe operation from interrupt time");
    if (graceful && s->state != kStateClosed && s->socket != 0) {
        s->state = kStateClosing;
        while (s->sending != 0 || !QueueIsEmpty(&s->sendQueue))
            DatagramTickle(s);
    }
    if (s->nte.nt.entityData[0] != 0 && AtomicMaskClear(&s->flags, kFlagHasName)) {
        pb.NBP.nbpPtrs.entityPtr = (Ptr)s->nte.nt.entityData;
        PRemoveName(&pb, false);
        s->nte.nt.entityData[0] = 0;
    }
    if (s->socket != 0 && AtomicMaskClear(&s->flags, kFlagSocket)) {
        pb.DDP.socket = s->socket;
        PCloseSkt(&pb, false);
        s->socket = 0;
    }
    if (s->listener != 0) {
        ListenerDispose(s->listener);
        s->listener = 0;
    }
    s->state = kStateClosed;
    AtomicMaskClear(&s->flags, kFlagNoBuffer);
    QueueTransfer(s->freeList, &s->sendQueue);
    QueueDispose(&s->sendQueue);
    QueueDispose(&s->recvQueue);
    s->sendBytes = 0;
    NetworkMakeCallback(s->proc, s->refcon, (NetSocket *)s, kNetEventClosed);
}

int32_t _DatagramGetAddressDDP(DDPSocket *s, NetAddress *out)
{
    ASSERT_STATE(IsMPPOpen());
    AddressDuplicate(out, &s->local);
    return 0;
}

void DatagramPostDDP(DDPSocket *s)
{
    LockData token;
    unsigned char post;

    post = 0;
    ASSERT_STATE(IsMPPOpen());
    AtomicEnterCritical(token);
    if (s->sending == 0 && (s->sending = NetworkQueuePoll(&s->sendQueue)) != 0)
        post = 1;
    AtomicLeaveCritical(token);
    if (post) {
        AddressDecomposeATalk(&s->sending->address, &s->header.toNet, &s->header.toNode,
                              &s->header.toSocket, &s->header.type);
        s->wds[0].entryLength = sizeof(DDPHeader) - offsetof(DDPHeader, lap);
        s->wds[0].entryPtr = (Ptr)s->header.lap;
        s->wds[1].entryLength = s->sending->length;
        s->wds[1].entryPtr = s->sending->data;
        s->wds[2].entryLength = 0;
        s->wds[2].entryPtr = 0;
        s->pb.DDP.ioCompletion = sDatagramSent;
        s->pb.DDP.socket = s->socket;
        s->pb.DDP.checksumFlag = 1;
        s->pb.DDP.u.wdsPointer = s->wds;
        PWriteDDP(&s->pb, true);
    }
}

Ptr DatagramListenerDDP(Ptr rec, DDPSocket *s)
{
    SLDisable();
    SystemEnterCallback(1);
    if (rec == 0) {
        if ((s->receiving = NetworkQueuePoll(s->freeList)) != 0) {
            rec = (Ptr)&s->arrival;
            s->recvData = s->receiving->data;
        } else {
            AtomicMaskApply(&s->flags, kFlagNoBuffer);
        }
    } else {
        s->receiving->length = s->arrival.length;
        AddressComposeATalk(&s->receiving->address, s->arrival.from.aNet, s->arrival.from.aNode,
                            s->arrival.from.aSocket, s->arrival.type);
        QueueInsert(&s->recvQueue, &s->receiving->link);
        if (!AtomicMaskApply(&s->flags, kFlagPending))
            DTInstall(&s->task);
    }
    SystemLeaveCallback(1);
    SLEnable();
    return rec;
}

static void DatagramDeferredDDP(DDPSocket *s)
{
    NetPacket *p;

    SystemEnterCallback(1);
    AtomicMaskClear(&s->flags, kFlagPending);
    if (AtomicMaskClear(&s->flags, kFlagNoBuffer))
        NetworkMakeCallback(s->proc, s->refcon, (NetSocket *)s, kNetEventNeedBuffers);
    while ((p = NetworkQueuePoll(&s->recvQueue)) != 0) {
        QueueInsert(s->recvList, &p->link);
        NetworkMakeCallback(s->proc, s->refcon, (NetSocket *)s, kNetEventReceived);
    }
    SystemLeaveCallback(1);
}

static void DatagramSentDDP(MPPPBPtr pb)
{
    DDPSocket *s;

    s = ((DDPSocket **)pb)[-1];
    if (s != 0) {
        ASSERT_STATE(IsMPPOpen());
        SystemEnterCallback(1);
        AtomicIncrement(&s->sendBytes, -s->sending->length);
        QueueInsert(s->sentList, &s->sending->link);
        s->sending = 0;
        DatagramPostDDP(s);
        NetworkMakeCallback(s->proc, s->refcon, (NetSocket *)s, kNetEventSent);
    }
    SystemLeaveCallback(1);
}

NetStream *_StreamCreateADSP(NetStackID stack, void *refcon, NetProc proc, MutexList *sentList,
                             MutexList *freeList, MutexList *recvList, MutexList *expeditedList)
{
    return 0;
}

void _StreamTickleADSP(NetStream *s)
{
}

void _StreamDisposeADSP(NetSocket *sock)
{
}

int32_t _StreamAcceptServerADSP(void *ref, void *other)
{
    return 0;
}

int32_t _StreamOpenClientADSP(void *ref, NetAddress *local, const NetAddress *remote, ULong timeout)
{
    return 0;
}

int32_t _StreamSendADSP(void *ref, NetChunk *chunk)
{
    return 0;
}

int32_t _StreamFlushADSP(NetSocket *sock)
{
    return 0;
}

void _StreamCloseADSP(NetSocket *sock, unsigned char graceful)
{
}

int32_t _StreamGetAddressADSP(void *ref, NetAddress *local, NetAddress *remote)
{
    return 0;
}

Ptr ListenerCreate(void *upp, void *socket)
{
    int32_t response;
    Ptr p;

    response = 0;
    p = NewPtrSys(kListenerBytes);
    if (p != 0) {
        BlockMoveData(sListener, p, kListenerBytes); /* BUG: reads past the table */
        BlockMoveData(&upp, p + 2, sizeof(upp));
        BlockMoveData(&socket, p + 6, sizeof(socket));
        if (Gestalt(gestaltVMAttr, &response) == 0) {
            response &= 1 << gestaltVMPresent;
            BlockMoveData(&response, p + 10, sizeof(response));
            if (response != 0)
                HoldMemory(p, kListenerBytes);
        }
    }
    return p;
}

void ListenerDispose(Ptr p)
{
    int32_t held;

    held = 0;
    if (p != 0) {
        BlockMoveData(p + 10, &held, sizeof(held));
        if (held != 0)
            UnholdMemory(p, kListenerBytes);
        DisposePtr(p);
    }
}

#endif
