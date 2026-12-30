/* AppleTalk before Open Transport: the NBP resolver */
#include <Devices.h>
#include <AppleTalk.h>

#include "burgertypes.h"
#include "burger.h"
#include "ambrosia.h"
#include "burgerplat.h"
#include "atnetmac.h"

#if !TARGET_API_MAC_CARBON

#define kResolverBuffer     2600
#define kFlagForward        16
#define kLookupTicks        300
#define kLookupTicksOne     120 /* when one answer is enough */
#define kInProgress         1   /* an ioResult */

/* the resolver on NBP: one lookup at a time */
typedef struct NBPResolver {
    struct NBPResolver *next;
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
    struct NBPResolver *self; /* the completion finds it in front of pb */
    MPPParamBlock pb;
    char *buffer;
    ULong bufferSize;
    MutexList requests;
    int32_t deadline;
    int32_t wanted;
    NetLookup *current;
    char entity[256];
    char name[256];
} NBPResolver;

static void ResolverNextNBP(NBPResolver *r, unsigned char start);
static void ResolverDoneNBP(MPPPBPtr pb);
static RoutineDescriptor sResolverDoneNBPDesc = BUILD_ROUTINE_DESCRIPTOR(uppMPPCompletionProcInfo,
                                                                         ResolverDoneNBP);
static MPPCompletionUPP sResolverDoneNBP = &sResolverDoneNBPDesc;

NetResolver *_ResolverCreateNBP(NetStackID stack, void *refcon, NetProc proc, MutexList *doneList,
                                MutexList *freeList)
{
    int32_t err;
    NBPResolver *r;

    err = 0;
    ASSERT_STATE(IsMPPOpen());
    r = MemoryAllocate(sizeof(NBPResolver));
    THROW_IF(r == 0, kATErrNoMemory);
    MemoryClear(r, sizeof(NBPResolver));
    r->kind = kListResolver;
    r->stack = kStackAppleTalk;
    r->state = kStateClosed;
    r->proc = proc;
    r->refcon = refcon;
    r->flags = 0;
    r->freeList = freeList;
    r->doneList = doneList;
    r->unk30 = 0;
    r->self = r;
    r->wanted = 1;
    THROW_ERR(CriticalCreate(r->lock));
    r->bufferSize = kResolverBuffer;
    THROW_IF((r->buffer = MemoryAllocate(kResolverBuffer)) == 0, kATErrNoMemory);
    _EndpointRegister((NetSocket *)r, kListResolver);
    NetworkMakeCallback(r->proc, r->refcon, (NetSocket *)r, kNetEventCreated);
    NetworkMakeCallback(r->proc, r->refcon, (NetSocket *)r, kNetEventClosed);
done:
    if (err != 0 && r != 0) {
        _ResolverDisposeNBP(r);
        r = 0;
    }
    return (NetResolver *)r;
}

void _ResolverTickleNBP(NBPResolver *r)
{
    MPPParamBlock pb;

    ASSERT_STATE(IsMPPOpen());
    if (r->deadline != 0 && r->deadline <= TickCount()) {
        r->deadline = 0;
        MemoryClear(&pb, sizeof(pb));
        pb.NBPKILL.nKillQEl = &r->pb;
        PKillNBP(&pb, false);
    }
    if (r->state != kStateClosed)
        NetworkMakeCallback(r->proc, r->refcon, (NetSocket *)r, kNetEventTickle);
}

void _ResolverDisposeNBP(NBPResolver *r)
{
    _ResolverCloseNBP(r);
    NetworkMakeCallback(r->proc, r->refcon, (NetSocket *)r, kNetEventDisposed);
    if (r->buffer != 0) {
        MemoryDeallocate(r->buffer);
        r->buffer = 0;
        r->bufferSize = 0;
    }
    CriticalDispose(r->lock);
    _EndpointUnregister((NetSocket *)r, kListResolver);
    MemoryDeallocate(r);
}

int32_t _ResolverOpenNBP(NBPResolver *r)
{
    int32_t err;

    err = 0;
    ASSERT_STATE(IsMPPOpen());
    THROW_ERR(QueueCreate(&r->requests));
    r->state = kStateOpen;
    AtomicMaskClear(&r->flags, kFlagNoBuffer);
    AtomicMaskClear(&r->flags, kFlagBusy);
    r->deadline = 0;
done:
    if (err != 0)
        _ResolverCloseNBP(r);
    return err;
}

int32_t _ResolveNameNBP(void *ref, NetLookup *lookup)
{
    NBPResolver *r;

    r = ref;
    ASSERT_STATE(IsMPPOpen());
    AddressComposeEmpty(&lookup->address);
    QueueInsert(&r->requests, &lookup->link);
    ResolverNextNBP(r, 0);
    return 0;
}

void _ResolverCloseNBP(NBPResolver *r)
{
    ASSERT_STATE(IsMPPOpen());
    ASSERT_STATE_TEXT(!SystemCheckCallback(), "Unsafe operation from interrupt time");
    while (r->pb.NBP.ioResult == kInProgress)
        _ResolverTickleNBP(r);
    r->state = kStateClosed;
    AtomicMaskClear(&r->flags, kFlagNoBuffer);
    AtomicMaskClear(&r->flags, kFlagBusy);
    QueueDispose(&r->requests);
    NetworkMakeCallback(r->proc, r->refcon, (NetSocket *)r, kNetEventClosed);
}

static void ResolverNextNBP(NBPResolver *r, unsigned char start)
{
    Str32 object;
    Str32 type;
    Str32 zone;

    ASSERT_STATE(IsMPPOpen());
    if (!start && !QueueIsEmpty(&r->requests) && !AtomicMaskApply(&r->flags, kFlagBusy))
        start = 1;
    if (start && (r->current = NetworkQueuePoll(&r->requests)) != 0) {
        if (r->current->name[0] != 0) {
            ULong i = 0;
            unsigned char *p = 0;
            char c = 0;
            unsigned char n = 0;
            ULong now = 0;
            ULong wait = 0;
            int32_t e = 0;
            const unsigned char *from = 0;

            AtomicMaskApply(&r->flags, kFlagForward);
            from = (const unsigned char *)r->current->name - 1;
            p = (unsigned char *)r->name - 1;
            while ((*++p = *++from) != 0)
                ;
            p = object;
            n = 0;
            i = 0;
            while ((c = r->name[i]) != 0 && c != ':') {
                c = r->name[i++];
                n++;
                *++p = c;
            }
            object[0] = n;
            if (r->name[i] == ':')
                i++;
            p = type;
            n = 0;
            while ((c = r->name[i]) != 0 && c != '@') {
                c = r->name[i++];
                n++;
                *++p = c;
            }
            type[0] = n;
            if (r->name[i] == '@')
                i++;
            p = zone;
            n = 0;
            while (r->name[i] != 0) {
                c = r->name[i++];
                n++;
                *++p = c;
            }
            zone[0] = n;
            NBPSetEntity((Ptr)&r->entity, object, type, zone);
            MemoryClear(&r->pb, sizeof(r->pb));
            r->pb.NBP.ioCompletion = sResolverDoneNBP;
            r->pb.NBP.interval = 8;
            r->pb.NBP.count = 4;
            r->pb.NBP.nbpPtrs.entityPtr = (Ptr)&r->entity;
            r->pb.NBP.parm.Lookup.retBuffPtr = r->buffer;
            r->pb.NBP.parm.Lookup.retBuffSize = r->bufferSize - 2;
            r->pb.NBP.parm.Lookup.maxToGet = r->wanted;
            r->pb.NBP.parm.Lookup.numGotten = 0;
            MemoryClear(r->buffer, 2);
            now = TickCount();
            wait = kLookupTicks;
            if (r->pb.NBP.parm.Lookup.maxToGet == 1)
                wait = kLookupTicksOne;
            r->deadline = wait + now;
            e = PLookupName(&r->pb, true);
            if (e != 0) {
                r->pb.NBP.ioResult = e;
                ResolverDoneNBP(&r->pb);
            }
        } else {
            AtomicMaskClear(&r->flags, kFlagForward);
            AddressTranscribe(&r->current->address, r->current->name);
            r->pb.NBP.ioResult = 0;
            ResolverDoneNBP(&r->pb);
        }
    } else if (start) {
        AtomicMaskClear(&r->flags, kFlagBusy);
        ResolverNextNBP(r, 0);
    }
}

static void ResolverDoneNBP(MPPPBPtr pb)
{
    NBPResolver *r;
    unsigned char posted;
    NetLookup *lookup;
    AddrBlock addr;
    char *name;
    int32_t n;
    char *to;
    ULong i;

    posted = 0;
    lookup = 0;
    r = ((NBPResolver **)pb)[-1];
    ASSERT_STATE(IsMPPOpen());
    SystemEnterCallback(1);
    if (r->pb.NBP.ioResult == reqAborted)
        r->pb.NBP.ioResult = 0;
    if (r->pb.NBP.ioResult == 0 && AtomicMaskTest(&r->flags, kFlagForward)) {
        for (i = 0; i < r->pb.NBP.parm.Lookup.numGotten; i++) {
            lookup = !posted ? r->current : NetworkQueuePoll(r->freeList);
            if (lookup == 0 && !AtomicMaskApply(&r->flags, kFlagNoBuffer)) {
                NetworkMakeCallback(r->proc, r->refcon, (NetSocket *)r, kNetEventNeedBuffers);
                lookup = NetworkQueuePoll(r->freeList);
            }
            AtomicMaskClear(&r->flags, kFlagNoBuffer);
            if (lookup == 0)
                break;
            if ((r->pb.NBP.ioResult = NBPExtract(r->buffer, r->pb.NBP.parm.Lookup.numGotten, i + 1,
                                                 (EntityName *)r->entity, &addr)) != 0)
                break;
            AddressComposeATalk(&lookup->address, addr.aNet, addr.aNode, addr.aSocket, 0);
            to = lookup->name;
            if ((n = r->entity[0]) != 0)
                BlockMoveData(&r->entity[1], to, n);
            to[r->entity[0]] = ':';
            name = &r->entity[sizeof(Str32Field)]; /* the type */
            to += r->entity[0] + 1;
            if ((n = name[0]) != 0)
                BlockMoveData(name + 1, to, n);
            if (name[name[0] + 1] != 0 && (name[sizeof(Str32Field)] != 1 || name[sizeof(Str32Field) + 1] != '*')) {
                to[name[0]] = '@';
                to += name[0] + 1;
                name += sizeof(Str32Field); /* the zone */
                if ((n = name[0]) != 0)
                    BlockMoveData(name + 1, to, n);
            }
            to[name[0]] = 0;
            if (!posted) {
                r->current = 0;
                posted = 1;
            }
            QueueInsert(r->doneList, &lookup->link);
            lookup = 0;
            NetworkMakeCallback(r->proc, r->refcon, (NetSocket *)r, kNetEventResolved);
        }
    }
    if (!posted && (!AtomicMaskTest(&r->flags, kFlagForward) || r->pb.NBP.ioResult != 0
                    || r->pb.NBP.parm.Lookup.numGotten == 0)) {
        QueueInsert(r->doneList, &r->current->link);
        r->current = 0;
        NetworkMakeCallback(r->proc, r->refcon, (NetSocket *)r, kNetEventResolved);
    } else if (lookup != 0) {
        QueueInsert(r->freeList, &lookup->link);
    }
    NetworkMakeCallback(r->proc, r->refcon, (NetSocket *)r, kNetEventLookupDone);
    r->deadline = 0;
    ResolverNextNBP(r, 1);
    SystemLeaveCallback(1);
}

#endif
