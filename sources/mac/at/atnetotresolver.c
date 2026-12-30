/* Open Transport: the name resolver */
#include "atnetot.h"
#include "atfilestr.h"

#define kResolverBuffer     4628
#define kFlagCurrentFree    16 /* no answer stands in current yet */
#define kFlagInNotifier     17

#define kPrivateLookupDone  0x30000000

/* the resolver on Open Transport: an internet services provider, or a mapper for NBP */
typedef struct OTResolver {
    struct OTResolver *next;
    unsigned short kind;
    unsigned short stack;
    unsigned short state;
    LockData lock;
    NetProc proc;
    void *refcon;
    ULong flags;
    MutexList *freeList;
    MutexList *doneList;
    int32_t unk30; /* stand-in: only cleared */
    MutexList requests;
    ProviderRef provider;
    NetLookup *current;
    ULong left;
    ULong wanted;
    union {
        struct {
            TLookupReply reply;
            TLookupRequest request;
            char *buffer;
            ULong bufferSize;
        } nbp;
        struct {
            InetHostInfo host;
            ULong ip;
            unsigned short port;
        } inet;
    } u;
    char name[256];
} OTResolver;

static void _ResolverChainOT(OTResolver *r, unsigned char start);

#line 50
NetResolver *_ResolverCreateOT(NetStackID stack, void *refcon, NetProc proc, MutexList *doneList, MutexList *freeList)
{
    int32_t err;
    OTResolver *r;

    err = 0;
    r = MemoryAllocate(sizeof(OTResolver));
    THROW_IF(r == 0, kATErrNoMemory);
    MemoryClear(r, sizeof(OTResolver));
    r->kind = kListResolver;
    r->stack = stack;
    r->state = kStateClosed;
    r->proc = proc;
    r->refcon = refcon;
    r->flags = 0;
    r->freeList = freeList;
    r->doneList = doneList;
    r->wanted = 1;
    if (r->stack == kStackAppleTalk) {
        r->u.nbp.bufferSize = kResolverBuffer;
        THROW_IF((r->u.nbp.buffer = MemoryAllocate(r->u.nbp.bufferSize)) == 0, kATErrNoMemory);
    }
    r->unk30 = 0;
    THROW_ERR(QueueCreate(&r->requests));
    _EndpointRegister((NetSocket *)r, kListResolver);
    NetworkMakeCallback(r->proc, r->refcon, (NetSocket *)r, kNetEventCreated);
    NetworkMakeCallback(r->proc, r->refcon, (NetSocket *)r, kNetEventClosed);
done:
    if (err != 0 && r != 0) {
        if (r->stack == kStackAppleTalk && r->u.nbp.buffer != 0) {
            MemoryDeallocate(r->u.nbp.buffer);
            r->u.nbp.buffer = 0;
        }
        ResolverDispose(r);
        r = 0;
    }
    return (NetResolver *)r;
}

void _ResolverTickleOT(NetSocket *s)
{
    if (s->state != kStateClosed)
        NetworkMakeCallback(s->proc, s->refcon, s, kNetEventTickle);
}

void _ResolverDisposeOT(OTResolver *r)
{
    _ResolverCloseOT(r);
    NetworkMakeCallback(r->proc, r->refcon, (NetSocket *)r, kNetEventDisposed);
    QueueDispose(&r->requests);
    if (r->stack == kStackAppleTalk && r->u.nbp.buffer != 0) {
        MemoryDeallocate(r->u.nbp.buffer);
        r->u.nbp.buffer = 0;
    }
    _EndpointUnregister((NetSocket *)r, kListResolver);
    MemoryDeallocate(r);
}

int32_t _ResolverOpenOT(void *ref)
{
    OTResolver *r;
    int32_t err;
    OSStatus status;

    r = ref;
    err = 0;
    status = 0;
    switch (r->stack) {
    case kStackInet:
        THROW_IF((r->provider = OTOpenInternetServices(kDefaultInternetServicesPath, 0, &status)) == 0, kNetErrOpenFailed);
        break;
    case kStackAppleTalk: {
        OTConfigurationRef config;

        config = OTCreateConfiguration("nbp");
        THROW_IF(config == 0, kATErrNoMemory);
        THROW_IF((r->provider = OTOpenMapper(config, 0, &status)) == 0, kNetErrOpenFailed);
        break;
    }
    }
    THROW_ERR_AS(status, kNetErrOpenFailed);
    THROW_ERR(CriticalCreateFromOTProvider(r->lock, r->provider));
    r->state = kStateOpen;
    AtomicMaskClear(&r->flags, kFlagNoBuffer);
    AtomicMaskClear(&r->flags, kFlagBusy);
    AtomicMaskClear(&r->flags, kFlagCurrentFree);
    THROW_ERR_AS(OTInstallNotifier(r->provider, kResolverNotifier, r), kNetErrUnexpected);
    THROW_ERR_AS(OTSetAsynchronous(r->provider), kNetErrUnexpected);
done:
    if (err != 0)
        _ResolverCloseOT(r);
    return err;
}

int32_t _ResolveNameOT(void *ref, NetLookup *lookup)
{
    OTResolver *r;
    int32_t err;
    Boolean entered;

    r = ref;
    err = 0;
    THROW_IF(r->state == kStateClosed, kNetErrNotOpen);
    AddressComposeEmpty(&lookup->address);
    QueueInsert(&r->requests, &lookup->link);
    entered = OTEnterNotifier(r->provider);
    _ResolverChainOT(r, 0);
    if (entered)
        OTLeaveNotifier(r->provider);
done:
    return err;
}

void _ResolverCloseOT(void *ref)
{
    OTResolver *r;
    int32_t err;

    r = ref;
    err = 0;
    ASSERT_STATE_TEXT(!SystemCheckCallback(), "Unsafe operation from interrupt time");
    if (r->provider != 0) {
        OTRemoveNotifier(r->provider);
        TRACE_ERR(OTSetSynchronous(r->provider));
        if (err != kOTOutStateErr)
            OTCloseProvider(r->provider);
#if TARGET_API_MAC_CARBON
        if (SystemMacOSXOrLater() && AtomicMaskTest(&r->flags, kFlagInNotifier)) {
            do {
                SystemIdle();
                MPYield();
            } while (AtomicMaskTest(&r->flags, kFlagInNotifier));
        }
#endif
    }
    r->provider = 0;
    CriticalDispose(r->lock);
    r->state = kStateClosed;
    AtomicMaskClear(&r->flags, kFlagNoBuffer);
    AtomicMaskClear(&r->flags, kFlagBusy);
    AtomicMaskClear(&r->flags, kFlagCurrentFree);
    NetworkMakeCallback(r->proc, r->refcon, (NetSocket *)r, kNetEventClosed);
}

static void _ResolverChainOT(OTResolver *r, unsigned char start)
{
    if (!start && !QueueIsEmpty(&r->requests) && !AtomicMaskApply(&r->flags, kFlagBusy))
        start = 1;
    if (start && (r->current = NetworkQueuePoll(&r->requests)) != 0) {
        OSStatus e;

        AtomicMaskApply(&r->flags, kFlagCurrentFree);
        if (r->current->name[0] != 0) {
            switch (r->stack) {
            case kStackInet: {
                char c;
                ULong i;

                r->u.inet.ip = 0;
                r->u.inet.port = 0;
                StringCopy(r->name, r->current->name);
                r->left = r->wanted;
                i = 0;
                while ((c = r->name[i]) != 0 && c != ':' && c != ',' && c != ' ')
                    i++;
                if (r->name[i] != 0) {
                    r->name[i++] = 0;
                    r->u.inet.port = StringToNumber(&r->name[i]);
                }
                e = OTInetStringToAddress(r->provider, r->name, &r->u.inet.host);
                if (e != 0)
                    _ResolverNotifyOT(r, T_DNRSTRINGTOADDRCOMPLETE, e, r);
                break;
            }
            case kStackAppleTalk: {
                ULong n;

                StringCopy(r->name, r->current->name);
                r->u.nbp.request.name.maxlen = kNameBytes;
                r->u.nbp.request.name.len = StringGetLength(r->name);
                r->u.nbp.request.name.buf = (UInt8 *)r->name;
                r->u.nbp.request.addr.maxlen = 0;
                r->u.nbp.request.addr.len = 0;
                r->u.nbp.request.addr.buf = 0;
                n = r->wanted != 0 ? r->wanted : -1;
                r->left = n;
                r->u.nbp.request.maxcnt = n;
                r->u.nbp.request.timeout = 0;
                r->u.nbp.request.flags = 0;
                r->u.nbp.reply.names.maxlen = r->u.nbp.bufferSize;
                r->u.nbp.reply.names.len = 0;
                r->u.nbp.reply.names.buf = (UInt8 *)r->u.nbp.buffer;
                r->u.nbp.reply.rspcount = 0;
                e = OTLookupName(r->provider, &r->u.nbp.request,&r->u.nbp.reply);
                if (e != 0)
                    _ResolverNotifyOT(r, T_LKUPNAMECOMPLETE, e, r);
                break;
            }
            }
        } else {
            switch (r->stack) {
            case kStackInet:
                AddressDecomposeTCPIP(&r->current->address, &r->u.inet.port, &r->u.inet.ip);
                r->left = r->wanted;
                e = OTInetAddressToName(r->provider, r->u.inet.ip, r->name);
                if (e != 0)
                    _ResolverNotifyOT(r, T_DNRADDRTONAMECOMPLETE, e, r);
                break;
            case kStackAppleTalk:
                AddressTranscribe(&r->current->address, r->current->name);
                r->left = r->wanted;
                _ResolverNotifyOT(r, kPrivateLookupDone, 0, r);
                break;
            }
        }
    } else if (start) {
        AtomicMaskClear(&r->flags, kFlagBusy);
        _ResolverChainOT(r, 0);
    }
}

static unsigned char _ResolverResultOT(const TLookupBuffer *entry, NetLookup *lookup)
{
    const DDPAddress *ddp;
    const unsigned char *name;
    unsigned char ok;
    int32_t n;

    ddp = (const DDPAddress *)entry->fAddressBuffer;
    n = entry->fAddressLength;
    name = (const unsigned char *)ddp + n;
    ok = 0;
    if (n == kDDPAddressLength && ddp->fAddressType == AF_ATALK_DDP) {
        AddressComposeATalk(&lookup->address, ddp->fNetwork, ddp->fNodeID, ddp->fSocket, ddp->fDDPType);
        if (entry->fNameLength != 0)
            BlockMoveData(name, lookup->name, entry->fNameLength);
        lookup->name[entry->fNameLength] = 0;
        ok = 1;
    }
    return ok;
}

pascal void _ResolverNotifyOT(void *ref, OTEventCode code, OTResult result, void *cookie)
{
    int32_t err;
    OTResolver *r;
    unsigned char posted;
    unsigned char ended;
    unsigned char next;
    Boolean entered;
    NetLookup *lookup;
    unsigned char held;

    r = ref;
    err = 0;
    posted = 0;
    ended = 0;
    next = 0;
    held = 0;
    if (SystemMacOSXOrLater())
        held = AtomicMaskApply(&r->flags, kFlagInNotifier);
    switch (result) {
    case kOTBadReferenceErr:
        code = kOTProviderIsClosed;
        break;
    case kOTNoDataErr:
        code = kPrivateLookupDone;
        break;
    case 0:
        break;
    default:
        code = kPrivateLookupDone;
        TRACE_TEXT(result, 0);
        break;
    }
    switch (code) {
    case T_DNRSTRINGTOADDRCOMPLETE: {
        ULong i;

        EnterNotifier(r->provider, entered);
        if (r->u.inet.host.addrs[0] != 0)
            AddressComposeTCPIP(&r->current->address, r->u.inet.port, r->u.inet.host.addrs[0]);
        AtomicMaskClear(&r->flags, kFlagCurrentFree);
        QueueInsert(r->doneList, &r->current->link);
        r->current = 0;
        NetworkMakeCallback(r->proc, r->refcon, (NetSocket *)r, kNetEventResolved);
        for (i = 1; i < r->left && i < kMaxHostAddrs && r->u.inet.host.addrs[i] != 0; i++) {
            lookup = NetworkQueuePoll(r->freeList);
            if (lookup == 0 && !AtomicMaskApply(&r->flags, kFlagNoBuffer)) {
                NetworkMakeCallback(r->proc, r->refcon, (NetSocket *)r, kNetEventNeedBuffers);
                lookup = NetworkQueuePoll(r->freeList);
            }
            AtomicMaskClear(&r->flags, kFlagNoBuffer);
            if (lookup == 0)
                break;
            StringCopy(lookup->name, r->name);
            AddressComposeTCPIP(&lookup->address, r->u.inet.port, r->u.inet.host.addrs[i]);
            QueueInsert(r->doneList, &lookup->link);
            NetworkMakeCallback(r->proc, r->refcon, (NetSocket *)r, kNetEventResolved);
        }
        next = 1;
        ended = 1;
        posted = 0;
        LeaveNotifier(r->provider, entered);
        break;
    }
    case T_DNRADDRTONAMECOMPLETE: {
        ULong n;
        char number[256];

        EnterNotifier(r->provider, entered);
        StringCopy(r->current->name, r->name);
        n = StringGetLength(r->current->name);
        if (n != 0 && r->current->name[n - 1] == '.')
            r->current->name[n - 1] = 0;
        if (r->u.inet.port != 0) {
            StringFromNumber(number, r->u.inet.port);
            StringAppend(r->current->name, ":");
            StringAppend(r->current->name, number);
        }
        AtomicMaskClear(&r->flags, kFlagCurrentFree);
        QueueInsert(r->doneList, &r->current->link);
        r->current = 0;
        next = 1;
        ended = 1;
        posted = 1;
        LeaveNotifier(r->provider, entered);
        break;
    }
    case T_RESOLVEADDRCOMPLETE: {
        EnterNotifier(r->provider, entered);
        LeaveNotifier(r->provider, entered);
        break;
    }
    case T_LKUPNAMECOMPLETE:
    case T_LKUPNAMERESULT: {
        const TLookupBuffer *entry;

        entry = (const TLookupBuffer *)r->u.nbp.reply.names.buf;
        EnterNotifier(r->provider, entered);
        while (r->u.nbp.reply.rspcount != 0) {
            ULong bytes;

            lookup = AtomicMaskTest(&r->flags, kFlagCurrentFree) ? r->current : NetworkQueuePoll(r->freeList);
            if (lookup == 0 && !AtomicMaskApply(&r->flags, kFlagNoBuffer)) {
                NetworkMakeCallback(r->proc, r->refcon, (NetSocket *)r, kNetEventNeedBuffers);
                lookup = NetworkQueuePoll(r->freeList);
            }
            AtomicMaskClear(&r->flags, kFlagNoBuffer);
            if (lookup == 0)
                break;
            if (_ResolverResultOT(entry, lookup)) {
                AtomicMaskClear(&r->flags, kFlagCurrentFree);
                QueueInsert(r->doneList, &lookup->link);
                NetworkMakeCallback(r->proc, r->refcon, (NetSocket *)r, kNetEventResolved);
            } else if (!AtomicMaskTest(&r->flags, kFlagCurrentFree)) {
                QueueInsert(r->freeList, &lookup->link);
            }
            r->u.nbp.reply.rspcount--;
            bytes = entry->fAddressLength + entry->fNameLength;
            bytes = (bytes + 7) & ~3;
            entry = (const TLookupBuffer *)((const char *)entry + bytes);
        }
        if (code == T_LKUPNAMECOMPLETE) {
            if (AtomicMaskClear(&r->flags, kFlagCurrentFree))
                QueueInsert(r->doneList, &r->current->link);
            r->current = 0;
            next = 1;
            ended = 1;
            posted = 0;
        }
        LeaveNotifier(r->provider, entered);
        break;
    }
    case kOTProviderWillClose:
    case kOTProviderIsClosed: {
        if (r->state != kStateClosed) {
            r->state = kStateClosed;
            NetworkMakeCallback(r->proc, r->refcon, (NetSocket *)r, kNetEventAborted);
            TRACE(kNetErrNotOpen);
        }
        if (r->provider != 0) {
            OTRemoveNotifier(r->provider);
            TRACE_ERR(OTSetSynchronous(r->provider));
            if (err != kOTOutStateErr)
                OTCloseProvider(r->provider);
            r->provider = 0;
        }
        break;
    }
    case kPrivateLookupDone: {
        EnterNotifier(r->provider, entered);
        AtomicMaskClear(&r->flags, kFlagCurrentFree);
        QueueInsert(r->doneList, &r->current->link);
        r->current = 0;
        next = 1;
        ended = 1;
        posted = 1;
        LeaveNotifier(r->provider, entered);
        break;
    }
    default: {
        EnterNotifier(r->provider, entered);
        LeaveNotifier(r->provider, entered);
        break;
    }
    }
    if (posted || ended || next) {
        EnterNotifier(r->provider, entered);
        if (posted)
            NetworkMakeCallback(r->proc, r->refcon, (NetSocket *)r, kNetEventResolved);
        if (ended)
            NetworkMakeCallback(r->proc, r->refcon, (NetSocket *)r, kNetEventLookupDone);
        if (next)
            _ResolverChainOT(r, 1);
        LeaveNotifier(r->provider, entered);
    }
    if (SystemMacOSXOrLater() && !held)
        AtomicMaskClear(&r->flags, kFlagInNotifier);
}
