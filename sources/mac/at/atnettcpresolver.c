/* MacTCP: the name resolver */
#include <Devices.h>
#include <MacTCP.h>

#include "burgertypes.h"
#include "burger.h"
#include "ambrosia.h"
#include "burgerplat.h"
#include "atnetmac.h"
#include "atfilestr.h"

#if !TARGET_API_MAC_CARBON
#include "AddressXlation.h"

#define kFlagDeferred       2
#define kFlagOpening        16
#define kFlagForward        17

/* the resolver on MacTCP's name resolver */
typedef struct DNRResolver {
    struct DNRResolver *next;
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
    hostInfo info;
    MutexList requests;
    ULong wanted;
    NetLookup *current;
    ULong ip;
    unsigned short port;
    char name[256];
} DNRResolver;

static void ResolverNextMacTCP(DNRResolver *r, unsigned char start);

static pascal void ResolverDoneMacTCP(hostInfo *info, char *userData);
static RoutineDescriptor sResolverDoneDesc =
    BUILD_ROUTINE_DESCRIPTOR(uppResultProcInfo, ResolverDoneMacTCP);
static UniversalProcPtr sResolverDone = &sResolverDoneDesc;
#pragma explicit_zero_data on
static short sResolverOpens = 0;
#pragma explicit_zero_data reset

NetResolver *_ResolverCreateMacTCP(NetStackID stack, void *refcon, NetProc proc, MutexList *doneList,
                                   MutexList *freeList)
{
    DNRResolver *r;

    r = MemoryAllocate(sizeof(DNRResolver));
    if (r == 0)
        goto done;
    MemoryClear(r, sizeof(DNRResolver));
    r->kind = kListResolver;
    r->stack = kStackInet;
    r->state = kStateClosed;
    r->proc = proc;
    r->refcon = refcon;
    r->flags = 0;
    r->freeList = freeList;
    r->doneList = doneList;
    r->unk30 = 0;
    r->current = 0;
    r->wanted = 1;
    if (CriticalCreate(r->lock) != 0)
        goto done;
    _EndpointRegister((NetSocket *)r, kListResolver);
    NetworkMakeCallback(r->proc, r->refcon, (NetSocket *)r, kNetEventCreated);
    NetworkMakeCallback(r->proc, r->refcon, (NetSocket *)r, kNetEventClosed);
done:
    return (NetResolver *)r;
}

void _ResolverTickleMacTCP(DNRResolver *r)
{
    if (r->state != kStateClosed)
        NetworkMakeCallback(r->proc, r->refcon, (NetSocket *)r, kNetEventTickle);
    if (AtomicMaskTest(&r->flags, kFlagDeferred) && AtomicMaskClear(&r->flags, kFlagOpening))
        ResolverNextMacTCP(r, 0);
}

void _ResolverDisposeMacTCP(DNRResolver *r)
{
    _ResolverCloseMacTCP(r);
    NetworkMakeCallback(r->proc, r->refcon, (NetSocket *)r, kNetEventDisposed);
    CriticalDispose(r->lock);
    _EndpointUnregister((NetSocket *)r, kListResolver);
    MemoryDeallocate(r);
}

int32_t _ResolverOpenMacTCP(DNRResolver *r)
{
    int32_t err;

    err = 0;
    THROW_ERR(QueueCreate(&r->requests));
    AtomicMaskApply(&r->flags, kFlagOpening);
    AtomicMaskClear(&r->flags, kFlagDeferred);
    AtomicMaskClear(&r->flags, kFlagNoBuffer);
    AtomicMaskClear(&r->flags, kFlagBusy);
    r->current = 0;
    if (sResolverOpens++ == 0) {
        THROW_ERR_AS(OpenResolver(0), kNetErrOpenFailed);
        r->state = kStateOpen;
    }
done:
    if (err != 0)
        _ResolverCloseMacTCP(r);
    return err;
}

int32_t _ResolveNameMacTCP(void *ref, NetLookup *lookup)
{
    DNRResolver *r;

    r = ref;
    AddressComposeEmpty(&lookup->address);
    QueueInsert(&r->requests, &lookup->link);
    if (AtomicMaskTest(&r->flags, kFlagOpening))
        AtomicMaskApply(&r->flags, kFlagDeferred);
    else
        ResolverNextMacTCP(r, 0);
    return 0;
}

void _ResolverCloseMacTCP(DNRResolver *r)
{
    ASSERT_STATE_TEXT(!SystemCheckCallback(), "Unsafe operation from interrupt time");
    if (r->state != kStateClosed) {
        if (--sResolverOpens == 0)
            CloseResolver();
    }
    r->state = kStateClosed;
    AtomicMaskClear(&r->flags, kFlagDeferred);
    AtomicMaskClear(&r->flags, kFlagNoBuffer);
    AtomicMaskClear(&r->flags, kFlagBusy);
    QueueDispose(&r->requests);
    NetworkMakeCallback(r->proc, r->refcon, (NetSocket *)r, kNetEventClosed);
}

static void ResolverNextMacTCP(DNRResolver *r, unsigned char start)
{
    if (!start && !QueueIsEmpty(&r->requests) && !AtomicMaskApply(&r->flags, kFlagBusy))
        start = 1;
    if (start && (r->current = NetworkQueuePoll(&r->requests)) != 0) {
        int32_t e;

        if (r->current->name[0] != 0) {
            char c;
            ULong i;

            AtomicMaskApply(&r->flags, kFlagForward);
            r->ip = 0;
            r->port = 0;
            StringCopy(r->name, r->current->name);
            i = 0;
            while ((c = r->name[i]) != 0 && c != ':' && c != ',' && c != ' ')
                i++;
            if (r->name[i] != 0) {
                r->name[i++] = 0;
                r->port = StringToNumber(&r->name[i]);
            }
            e = StrToAddr(r->name, &r->info, sResolverDone, (char *)r);
            if (e != 0 && e == cacheFault)
                goto done;
            r->info.rtnCode = e;
            ResolverDoneMacTCP(&r->info, (char *)r);
        } else {
            AtomicMaskClear(&r->flags, kFlagForward);
            AddressDecomposeTCPIP(&r->current->address, &r->port, &r->ip);
            e = AddrToName(r->ip, &r->info, sResolverDone, (char *)r);
            if (e != 0 && e == cacheFault)
                goto done;
            r->info.rtnCode = e;
            ResolverDoneMacTCP(&r->info, (char *)r);
        }
    } else if (start) {
        AtomicMaskClear(&r->flags, kFlagDeferred);
        AtomicMaskClear(&r->flags, kFlagBusy);
        ResolverNextMacTCP(r, 0);
    }
done:
    return;
}

static pascal void ResolverDoneMacTCP(hostInfo *info, char *userData)
{
    DNRResolver *r;
    NetLookup *lookup;
    ULong i;

    r = (DNRResolver *)userData;
    SystemEnterCallback(1);
    if (info->rtnCode == 0 && AtomicMaskTest(&r->flags, kFlagForward)) {
        AddressComposeTCPIP(&r->current->address, r->port, info->addr[0]);
        AtomicMaskClear(&r->flags, kFlagOpening);
        QueueInsert(r->doneList, &r->current->link);
        r->current = 0;
        NetworkMakeCallback(r->proc, r->refcon, (NetSocket *)r, kNetEventResolved);
        for (i = 1; i < r->wanted && i < NUM_ALT_ADDRS && info->addr[i] != 0; i++) {
            lookup = NetworkQueuePoll(r->freeList);
            if (lookup == 0 && !AtomicMaskApply(&r->flags, kFlagNoBuffer)) {
                NetworkMakeCallback(r->proc, r->refcon, (NetSocket *)r, kNetEventNeedBuffers);
                lookup = NetworkQueuePoll(r->freeList);
            }
            AtomicMaskClear(&r->flags, kFlagNoBuffer);
            if (lookup == 0)
                break;
            StringCopy(lookup->name, r->name);
            AddressComposeTCPIP(&lookup->address, r->port, info->addr[i]);
            QueueInsert(r->doneList, &lookup->link);
            NetworkMakeCallback(r->proc, r->refcon, (NetSocket *)r, kNetEventResolved);
        }
    } else {
        if (info->rtnCode == 0) {
            ULong n;

            StringCopy(r->current->name, info->cname);
            n = StringGetLength(r->current->name);
            if (n != 0 && r->current->name[n - 1] == '.')
                r->current->name[n - 1] = 0;
        }
        AtomicMaskClear(&r->flags, kFlagOpening);
        QueueInsert(r->doneList, &r->current->link);
        r->current = 0;
        NetworkMakeCallback(r->proc, r->refcon, (NetSocket *)r, kNetEventResolved);
    }
    NetworkMakeCallback(r->proc, r->refcon, (NetSocket *)r, kNetEventLookupDone);
    ResolverNextMacTCP(r, 1);
    SystemLeaveCallback(1);
}

#endif
