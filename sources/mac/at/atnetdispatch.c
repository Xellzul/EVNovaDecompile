/* each socket call goes to its stack: Open Transport, else MacTCP or AppleTalk's own drivers */
#include "burgertypes.h"
#include "burger.h"
#include "ambrosia.h"
#include "burgerplat.h"
#include "atnetmac.h"

/* one call by the socket's stack and the drivers in use; Carbon has Open Transport alone */
#if TARGET_API_MAC_CARBON
#define CallByStack(ref, ot, macTCP, appleTalk) ot
#define SetByStack(result, stack, ot, macTCP, appleTalk) (result) = (ot)
#define ThrowByStack(ref, ot, macTCP, appleTalk) THROW_ERR(ot)
#else
#define CallByStack(ref, ot, macTCP, appleTalk) \
    switch (((NetSocket *)(ref))->stack) { \
    case kStackInet: \
        if (gUseOpenTransportTCPIP) \
            ot; \
        else \
            macTCP; \
        break; \
    case kStackAppleTalk: \
        if (gUseOpenTransportATalk) \
            ot; \
        else \
            appleTalk; \
        break; \
    }
#define SetByStack(result, stack, ot, macTCP, appleTalk) \
    switch (stack) { \
    case kStackInet: \
        (result) = gUseOpenTransportTCPIP ? (ot) : (macTCP); \
        break; \
    case kStackAppleTalk: \
        (result) = gUseOpenTransportATalk ? (ot) : (appleTalk); \
        break; \
    }
#define ThrowByStack(ref, ot, macTCP, appleTalk) \
    switch (((NetSocket *)(ref))->stack) { \
    case kStackInet: \
        THROW_ERR(gUseOpenTransportTCPIP ? ot : macTCP); \
        break; \
    case kStackAppleTalk: \
        THROW_ERR(gUseOpenTransportATalk ? ot : appleTalk); \
        break; \
    }
#endif

NetResolver *ResolverCreate(NetStackID stack, void *refcon, NetProc proc, MutexList *doneList, MutexList *freeList)
{
    NetResolver *s;

    s = 0;
    SetByStack(s, stack, _ResolverCreateOT(stack, refcon, proc, doneList, freeList),
               _ResolverCreateMacTCP(stack, refcon, proc, doneList, freeList),
               _ResolverCreateNBP(stack, refcon, proc, doneList, freeList));
    return s;
}

void ResolverTickle(void *ref)
{
    CallByStack(ref, _ResolverTickleOT(ref), _ResolverTickleMacTCP(ref), _ResolverTickleNBP(ref));
}

void ResolverDispose(void *ref)
{
    CallByStack(ref, _ResolverDisposeOT(ref), _ResolverDisposeMacTCP(ref), _ResolverDisposeNBP(ref));
}

int32_t ResolverOpen(void *ref)
{
    int32_t err;

    err = 0;
    ThrowByStack(ref, _ResolverOpenOT(ref), _ResolverOpenMacTCP(ref), _ResolverOpenNBP(ref));
done:
    return err;
}

int32_t ResolveName(void *ref, NetLookup *lookup)
{
    int32_t err;

    err = 0;
    ThrowByStack(ref, _ResolveNameOT(ref, lookup),
                 _ResolveNameMacTCP(ref, lookup),
                 _ResolveNameNBP(ref, lookup));
done:
    return err;
}

void ResolverClose(void *ref)
{
    CallByStack(ref, _ResolverCloseOT(ref), _ResolverCloseMacTCP(ref), _ResolverCloseNBP(ref));
}

NetSocket *DatagramCreate(NetStackID stack, void *refcon, NetProc proc, MutexList *sentList,
                          MutexList *freeList, MutexList *recvList, MutexList *expeditedList)
{
    NetSocket *s;

    s = 0;
    SetByStack(s, stack, _DatagramCreateOT(stack, refcon, proc, sentList, freeList, recvList, expeditedList),
               _DatagramCreateMacTCP(stack, refcon, proc, sentList, freeList, recvList, expeditedList),
               _DatagramCreateDDP(stack, refcon, proc, sentList, freeList, recvList, expeditedList));
    return s;
}

void DatagramTickle(void *ref)
{
    CallByStack(ref, _DatagramTickleOT(ref), _DatagramTickleMacTCP(ref), _DatagramTickleDDP(ref));
}

void DatagramDispose(void *ref)
{
    CallByStack(ref, _DatagramDisposeOT(ref), _DatagramDisposeMacTCP(ref), _DatagramDisposeDDP(ref));
}

int32_t DatagramControl(void *ref, void *out, ULong option, ULong value)
{
    int32_t err;

    err = 0;
    ThrowByStack(ref, _DatagramControlOT(ref, out, option, value),
                 _DatagramControlMacTCP(ref, out, option, value),
                 _DatagramControlDDP(ref, out, option, value));
done:
    return err;
}

int32_t DatagramOpen(void *ref, NetAddress *address)
{
    int32_t err;

    err = 0;
    ThrowByStack(ref, _DatagramOpenOT(ref, address),
                 _DatagramOpenMacTCP(ref, address),
                 _DatagramOpenDDP(ref, address));
done:
    return err;
}

int32_t DatagramSend(void *ref, NetPacket *packet)
{
    int32_t err;

    err = 0;
    ThrowByStack(ref, _DatagramSendOT(ref, packet),
                 _DatagramSendMacTCP(ref, packet),
                 _DatagramSendDDP(ref, packet));
done:
    return err;
}

void DatagramClose(void *ref, unsigned char graceful)
{
    CallByStack(ref, _DatagramCloseOT(ref, graceful),
                _DatagramCloseMacTCP(ref, graceful),
                _DatagramCloseDDP(ref, graceful));
}

int32_t DatagramGetAddress(void *ref, NetAddress *out)
{
    CallByStack(ref, return _DatagramGetAddressOT(ref, out),
                return _DatagramGetAddressMacTCP(ref, out),
                return _DatagramGetAddressDDP(ref, out));
}

NetStream *StreamCreate(NetStackID stack, void *refcon, NetProc proc, MutexList *sentList, MutexList *freeList,
                        MutexList *recvList, MutexList *expeditedList)
{
    NetStream *s;

    s = 0;
    SetByStack(s, stack, _StreamCreateOT(stack, refcon, proc, sentList, freeList, recvList, expeditedList),
               _StreamCreateMacTCP(stack, refcon, proc, sentList, freeList, recvList, expeditedList),
               _StreamCreateADSP(stack, refcon, proc, sentList, freeList, recvList, expeditedList));
    return s;
}

void StreamTickle(void *ref)
{
    CallByStack(ref, _StreamTickleOT(ref), _StreamTickleMacTCP(ref), _StreamTickleADSP(ref));
}

void StreamDispose(void *ref)
{
    CallByStack(ref, _StreamDisposeOT(ref), _StreamDisposeMacTCP(ref), _StreamDisposeADSP(ref));
}

int32_t StreamAcceptServer(void *ref, void *other)
{
    int32_t err;

    err = 0;
    ThrowByStack(ref, _StreamAcceptServerOT(ref, other),
                 _StreamAcceptServerMacTCP(ref, other),
                 _StreamAcceptServerADSP(ref, other));
done:
    return err;
}

int32_t StreamOpenClient(void *ref, NetAddress *local, const NetAddress *remote, ULong timeout)
{
    int32_t err;

    err = 0;
    ThrowByStack(ref, _StreamOpenClientOT(ref, local, remote, timeout),
                 _StreamOpenClientMacTCP(ref, local, remote, timeout),
                 _StreamOpenClientADSP(ref, local, remote, timeout));
done:
    return err;
}

int32_t StreamSend(void *ref, NetChunk *chunk)
{
    int32_t err;

    err = 0;
    THROW_IF(((NetStream *)ref)->state == kStateClosed || ((NetStream *)ref)->state == kStateDead, kNetErrNotOpen);
    ThrowByStack(ref, _StreamSendOT(ref, chunk), _StreamSendMacTCP(ref, chunk), _StreamSendADSP(ref, chunk));
done:
    return err;
}

int32_t StreamFlush(NetSocket *sock)
{
    int32_t err;

    err = 0;
    THROW_IF(sock->state == kStateClosed ||
             sock->state == kStatePeerClosed || sock->state == kStateDead, kNetErrNotOpen);
    ThrowByStack(sock, _StreamFlushOT(sock), _StreamFlushMacTCP(sock), _StreamFlushADSP(sock));
done:
    return err;
}

void StreamClose(void *ref, unsigned char graceful)
{
    CallByStack(ref, _StreamCloseOT(ref, graceful),
                _StreamCloseMacTCP(ref, graceful),
                _StreamCloseADSP(ref, graceful));
}

int32_t StreamGetAddress(void *ref, NetAddress *local, NetAddress *remote)
{
    CallByStack(ref, return _StreamGetAddressOT(ref, local, remote),
                return _StreamGetAddressMacTCP(ref, local, remote),
                return _StreamGetAddressADSP(ref, local, remote));
}
