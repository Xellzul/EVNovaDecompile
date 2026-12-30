/* MacTCP: UDP */
#include <Devices.h>
#include <MacTCP.h>

#include "burgertypes.h"
#include "burger.h"
#include "ambrosia.h"
#include "burgerplat.h"
#include "atnetmac.h"
#include "atfilestr.h"

#if !TARGET_API_MAC_CARBON

#define kUdpBuffer          16384
#define kFlagReportReset    16

/* a socket on MacTCP's UDP: the stream's own buffer, one write and one read in flight */
typedef struct UDPMacTCP {
    struct UDPMacTCP *next;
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
    StreamPtr stream;
    Ptr buffer;
    UDPiopb sendPb;
    UDPiopb recvPb;
    wdsEntry wds[2];
    ULong mask;
    MutexList sendQueue;
    NetPacket *sending;
    NetPacket *receiving;
    int32_t sendBytes;
} UDPMacTCP;

void DatagramPostMacTCP(UDPMacTCP *s);
void DatagramReceiveMacTCP(UDPMacTCP *s);
static void DatagramDoneMacTCP(UDPiopb *pb);
static pascal void DatagramNotifyMacTCP(StreamPtr stream, unsigned short event, Ptr userData,
                                        struct ICMPReport *report);
static RoutineDescriptor sDatagramDoneDesc =
    BUILD_ROUTINE_DESCRIPTOR(uppUDPIOCompletionProcInfo, DatagramDoneMacTCP);
static UniversalProcPtr sDatagramDone = &sDatagramDoneDesc;
static RoutineDescriptor sDatagramNotifyDesc =
    BUILD_ROUTINE_DESCRIPTOR(uppUDPNotifyProcInfo, DatagramNotifyMacTCP);
static UniversalProcPtr sDatagramNotify = &sDatagramNotifyDesc;

NetSocket *_DatagramCreateMacTCP(NetStackID stack, void *refcon, NetProc proc, MutexList *sentList,
                                 MutexList *freeList, MutexList *recvList, MutexList *expeditedList)
{
    UDPMacTCP *s;

    s = MemoryAllocate(sizeof(UDPMacTCP));
    if (s == 0)
        goto done;
    MemoryClear(s, sizeof(UDPMacTCP));
    s->kind = kListDatagram;
    s->stack = kStackInet;
    s->state = kStateClosed;
    s->proc = proc;
    s->refcon = refcon;
    s->flags = 0;
    s->freeList = freeList;
    s->sentList = sentList;
    s->recvList = recvList;
    s->expeditedList = expeditedList;
    s->unk13c = 0;
    if (CriticalCreate(s->lock) != 0)
        goto done;
    _EndpointRegister((NetSocket *)s, kListDatagram);
    NetworkMakeCallback(s->proc, s->refcon, (NetSocket *)s, kNetEventCreated);
    NetworkMakeCallback(s->proc, s->refcon, (NetSocket *)s, kNetEventClosed);
done:
    return (NetSocket *)s;
}

void _DatagramTickleMacTCP(NetSocket *ref)
{
    UDPMacTCP *s;

    s = (UDPMacTCP *)ref;
    if (s->state != kStateClosed)
        NetworkMakeCallback(s->proc, s->refcon, (NetSocket *)s, kNetEventTickle);
    if (!QueueIsEmpty(s->freeList) && AtomicMaskClear(&s->flags, kFlagNoBuffer))
        DatagramReceiveMacTCP(s);
}

void _DatagramDisposeMacTCP(UDPMacTCP *s)
{
    DatagramClose(s, 0);
    NetworkMakeCallback(s->proc, s->refcon, (NetSocket *)s, kNetEventDisposed);
    CriticalDispose(s->lock);
    _EndpointUnregister((NetSocket *)s, kListDatagram);
    MemoryDeallocate(s);
}

int32_t _DatagramControlMacTCP(UDPMacTCP *s, void *out, ULong option, ULong value)
{
    int32_t err;

    err = 0;
    switch (option) {
    case kOptionReportReset:
        if ((value & 1) != 0)
            AtomicMaskApply(&s->flags, kFlagReportReset);
        else
            AtomicMaskClear(&s->flags, kFlagReportReset);
        break;
    case kOptionNetMask:
        AddressComposeTCPIP(out, 0, s->mask);
        break;
    case kOptionTtl:
        THROW(kATErrUnsupported);
    default:
        THROW(kATErrUnsupported);
    }
done:
    return err;
}

int32_t _DatagramOpenMacTCP(void *ref, NetAddress *address)
{
    UDPMacTCP *s;
    int32_t err;
    unsigned short port;
    ULong ip;
    GetAddrParamBlock addr;
    UDPiopb pb;

    s = ref;
    ip = 0;
    port = 0;
    s->sendBytes = 0;
    THROW_ERR(QueueCreate(&s->sendQueue));
    AtomicMaskClear(&s->flags, kFlagNoBuffer);
    AtomicMaskClear(&s->flags, kFlagData);
    if (address != 0)
        AddressDecomposeTCPIP(address, &port, &ip);
    THROW_IF((s->buffer = MemoryAllocate(kUdpBuffer)) == 0, kATErrNoMemory);
    pb.ioCompletion = 0;
    pb.ioResult = 0;
    pb.ioCRefNum = gMacTCPRefNum;
    pb.csCode = UDPCreate;
    pb.udpStream = 0;
    pb.csParam.create.rcvBuff = s->buffer;
    pb.csParam.create.rcvBuffLen = kUdpBuffer;
    pb.csParam.create.notifyProc = sDatagramNotify;
    pb.csParam.create.localPort = port;
    pb.csParam.create.userDataPtr = (Ptr)s;
    err = PBControlSync((ParmBlkPtr)&pb);
    if (err == duplicateSocket)
        THROW_ERR_AS(err, kNetErrBindFailed);
    THROW_ERR_AS(err, kNetErrOpenFailed);
    AtomicMaskApply(&s->flags, kFlagSocket);
    s->stream = pb.udpStream;
    s->state = kStateOpen;
    port = pb.csParam.create.localPort;
    if (ip != 0) {
        addr.ioCompletion = 0;
        addr.ioResult = 0;
        addr.ioCRefNum = gMacTCPRefNum;
        addr.csCode = ipctlGetAddr;
        addr.ourAddress = 0;
        addr.ourNetMask = 0;
        THROW_ERR_AS(PBControlSync((ParmBlkPtr)&addr), kNetErrUnexpected);
    } else {
        addr.ourAddress = 0;
    }
    AddressComposeTCPIP(&s->local, pb.csParam.create.localPort, addr.ourAddress);
    s->mask = addr.ourNetMask; /* BUG: the mask is unset when ip is 0 */
    if (address != 0)
        AddressDuplicate(address, &s->local);
done:
    if (err != 0)
        DatagramClose(ref, 0);
    return err;
}

int32_t _DatagramSendMacTCP(void *ref, NetPacket *packet)
{
    UDPMacTCP *s;

    s = ref;
    ASSERT(AddressToNetworkStack(&packet->address) == kStackInet);
    QueueInsert(&s->sendQueue, &packet->link);
    AtomicIncrement(&s->sendBytes, packet->length);
    DatagramPostMacTCP(s);
    return 0;
}

void _DatagramCloseMacTCP(UDPMacTCP *s, unsigned char graceful)
{
    UDPiopb pb;

    ASSERT_STATE_TEXT(!SystemCheckCallback(), "Unsafe operation from interrupt time");
    if (graceful && s->state != kStateClosed && s->stream != 0) {
        s->state = kStateClosing;
        while (s->sending != 0 || !QueueIsEmpty(&s->sendQueue))
            SystemIdle();
    }
    if (s->stream != 0) {
        pb.ioCompletion = 0;
        pb.ioResult = 0;
        pb.ioCRefNum = gMacTCPRefNum;
        pb.csCode = UDPRelease;
        pb.udpStream = s->stream;
        pb.csParam.create.rcvBuff = 0;
        pb.csParam.create.rcvBuffLen = 0;
        pb.csParam.create.notifyProc = 0;
        pb.csParam.create.userDataPtr = 0;
        PBControlSync((ParmBlkPtr)&pb);
        s->stream = 0;
    }
    if (s->buffer != 0) {
        DisposePtr(s->buffer);
        s->buffer = 0;
    }
    s->mask = 0;
    s->state = kStateClosed;
    AtomicMaskClear(&s->flags, kFlagNoBuffer);
    AtomicMaskClear(&s->flags, kFlagData);
    AtomicMaskClear(&s->flags, kFlagSocket);
    QueueTransfer(s->freeList, &s->sendQueue);
    QueueDispose(&s->sendQueue);
    s->sendBytes = 0;
    NetworkMakeCallback(s->proc, s->refcon, (NetSocket *)s, kNetEventClosed);
}

int32_t _DatagramGetAddressMacTCP(void *ref, NetAddress *out)
{
    AddressDuplicate(out, &((UDPMacTCP *)ref)->local);
    return 0;
}

void DatagramPostMacTCP(UDPMacTCP *s)
{
    LockData token;
    unsigned short port;
    ULong ip;
    unsigned char post;

    post = 0;
    AtomicEnterCritical(token);
    if (s->sending == 0 && (s->sending = NetworkQueuePoll(&s->sendQueue)) != 0)
        post = 1;
    AtomicLeaveCritical(token);
    if (post) {
        AddressDecomposeTCPIP(&s->sending->address, &port, &ip);
        s->wds[0].length = s->sending->length;
        s->wds[0].ptr = s->sending->data;
        s->wds[1].length = 0;
        s->sendPb.ioCompletion = sDatagramDone;
        s->sendPb.ioResult = 0;
        s->sendPb.ioCRefNum = gMacTCPRefNum;
        s->sendPb.csCode = UDPWrite;
        s->sendPb.udpStream = s->stream;
        s->sendPb.csParam.send.reserved = 0;
        s->sendPb.csParam.send.remoteHost = ip;
        s->sendPb.csParam.send.remotePort = port;
        s->sendPb.csParam.send.wdsPtr = (Ptr)s->wds;
        s->sendPb.csParam.send.checkSum = 1;
        s->sendPb.csParam.send.filler = 0;
        s->sendPb.csParam.send.sendLength = 0;
        s->sendPb.csParam.send.userDataPtr = (Ptr)s;
        s->sendPb.csParam.send.localPort = 0;
        PBControlAsync((ParmBlkPtr)&s->sendPb);
    }
}

void DatagramReceiveMacTCP(UDPMacTCP *s)
{
    int32_t err;
    NetPacket *packet;

    err = 0;
    if (AtomicMaskTest(&s->flags, kFlagData) && !AtomicMaskApply(&s->flags, kFlagBusy)) {
        packet = NetworkQueuePoll(s->freeList);
        if (packet == 0 && !AtomicMaskApply(&s->flags, kFlagNoBuffer)) {
            NetworkMakeCallback(s->proc, s->refcon, (NetSocket *)s, kNetEventNeedBuffers);
            packet = NetworkQueuePoll(s->freeList);
        }
        s->receiving = packet;
        if (packet != 0) {
            AtomicMaskClear(&s->flags, kFlagData);
            s->recvPb.ioCompletion = sDatagramDone;
            s->recvPb.ioResult = 0;
            s->recvPb.ioCRefNum = gMacTCPRefNum;
            s->recvPb.csCode = UDPRead;
            s->recvPb.udpStream = s->stream;
            s->recvPb.csParam.receive.timeOut = 0;
            s->recvPb.csParam.receive.remoteHost = 0;
            s->recvPb.csParam.receive.remotePort = 0;
            s->recvPb.csParam.receive.rcvBuff = 0;
            s->recvPb.csParam.receive.rcvBuffLen = 0;
            s->recvPb.csParam.receive.secondTimeStamp = 0;
            s->recvPb.csParam.receive.userDataPtr = (Ptr)s;
            s->recvPb.csParam.receive.destHost = 0;
            s->recvPb.csParam.receive.destPort = 0;
            TRACE_ERR(PBControlAsync((ParmBlkPtr)&s->recvPb));
        }
        if (packet == 0 || err != 0) {
            AtomicMaskClear(&s->flags, kFlagBusy);
            DatagramReceiveMacTCP(s); /* BUG: no end while there is no buffer */
        }
    }
}

static void DatagramDoneMacTCP(UDPiopb *pb)
{
    UDPMacTCP *s;

    switch (pb->csCode) {
    case UDPWrite:
        s = (UDPMacTCP *)pb->csParam.send.userDataPtr;
        SystemEnterCallback(1);
        AtomicIncrement(&s->sendBytes, -s->sending->length);
        QueueInsert(s->sentList, &s->sending->link);
        s->sending = 0;
        DatagramPostMacTCP(s);
        NetworkMakeCallback(s->proc, s->refcon, (NetSocket *)s, kNetEventSent);
        SystemLeaveCallback(1);
        break;
    case UDPRead:
        s = (UDPMacTCP *)pb->csParam.receive.userDataPtr;
        SystemEnterCallback(1);
        if ((s->receiving->length = s->recvPb.csParam.receive.rcvBuffLen) != 0) {
            if (s->receiving->length > s->receiving->capacity)
                s->receiving->length = s->receiving->capacity;
            MemoryCopy(s->receiving->data, s->recvPb.csParam.receive.rcvBuff, s->receiving->length);
        }
        AddressComposeTCPIP(&s->receiving->address, s->recvPb.csParam.receive.remotePort,
                            s->recvPb.csParam.receive.remoteHost);
        QueueInsert(s->recvList, &s->receiving->link);
        s->receiving = 0;
        NetworkMakeCallback(s->proc, s->refcon, (NetSocket *)s, kNetEventReceived);
        s->recvPb.csCode = UDPBfrReturn;
        PBControlAsync((ParmBlkPtr)&s->recvPb);
        SystemLeaveCallback(1);
        break;
    case UDPBfrReturn:
        s = (UDPMacTCP *)pb->csParam.receive.userDataPtr;
        SystemEnterCallback(1);
        AtomicMaskClear(&s->flags, kFlagBusy);
        DatagramReceiveMacTCP(s);
        SystemLeaveCallback(1);
        break;
    }
}

static pascal void DatagramNotifyMacTCP(StreamPtr stream, unsigned short event, Ptr userData,
                                        struct ICMPReport *report)
{
    UDPMacTCP *s;

    s = (UDPMacTCP *)userData;
    SystemEnterCallback(1);
    switch (event) {
    case UDPDataArrival:
        AtomicMaskApply(&s->flags, kFlagData);
        DatagramReceiveMacTCP(s);
        break;
    }
    SystemLeaveCallback(1);
}

#endif
