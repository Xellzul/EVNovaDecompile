// COMPILE: -opt level=2,intrinsics,space -enum min -align 8 -Cpp_exceptions off
// COMPILER: mwccsym2 2.4.7 build 335 + MSL 2001
// COMPILE-WHY: AmbrosiaTools' line
/* host names and addresses, looked up by a thread with gethostbyname and gethostbyaddr */

#include "burgertypes.h"
#include "burger.h"
#include "ambrosia.h"
#include "burgerplat.h"
#include "atfilestr.h"
#include "macport.h"
#include "win32.h"

#define kKindResolver       1
#define kPortSeparators     " ,:"

#define NOTIFY_RESOLVER(r, event) \
    NetworkMakeCallback((r)->proc, (r)->refcon, (struct NetSocket *)(r), (event))

DWORD __stdcall _ResolverThread(void *param);
void _ResolverPostAnswer(NetResolver *r, NetLookup *lookup, struct hostent *host, const char *name,
                  unsigned short port);

// FUNCTION: EVNOVA 0x00540ba3
NetResolver *ResolverCreate(NetStackID stack, void *refcon, NetProc proc, MutexList *doneList,
                          MutexList *freeList)
{
    NetResolver *r;
    int32_t err;

    err = 0;
    r = 0;
    ASSERT(stack == kStackInet);
    ASSERT(doneList != 0);
    ASSERT(freeList != 0);
    ASSERT_STATE(gStacks != 0);
    THROW_IF((r = MemoryAllocate(sizeof(NetResolver))) == 0, kATErrNoMemory);
    MemoryClear(r, sizeof(NetResolver));
    r->kind = kKindResolver;
    r->stack = kStackInet;
    r->state = kStateClosed;
    r->proc = proc;
    r->refcon = refcon;
    r->freeList = freeList;
    r->doneList = doneList;
    r->wanted = 1;
    THROW_ERR(CriticalCreate(r->lock));
    _EndpointRegister((struct NetSocket *)r, kListResolver);
    NOTIFY_RESOLVER(r, kNetEventCreated);
    NOTIFY_RESOLVER(r, kNetEventClosed);
done:
    return r;
}

// FUNCTION: EVNOVA 0x00540c41
void ResolverTickle(void *ref)
{
    NetResolver *r;
    int32_t err;

    r = ref;
    err = 0;
    ASSERT(r != 0);
    ASSERT_STATE(r->kind == kKindResolver);
    ASSERT_STATE(r->stack == kStackInet);
    switch (r->state) {
    case kStateClosed:
        break;
    default:
        NOTIFY_RESOLVER(r, kNetEventTickle);
        break;
    }
}

// FUNCTION: EVNOVA 0x00540c63
void ResolverDispose(void *ref)
{
    NetResolver *r;
    int32_t err;

    r = ref;
    err = 0;
    ASSERT(r != 0);
    ASSERT_STATE(r->kind == kKindResolver);
    ASSERT_STATE(r->stack == kStackInet);
    ResolverClose(ref);
    NOTIFY_RESOLVER(r, kNetEventDisposed);
    CriticalDispose(r->lock);
    _EndpointUnregister((struct NetSocket *)r, kListResolver);
    MemoryDeallocate(r);
}

// FUNCTION: EVNOVA 0x00540ca3
int32_t ResolverOpen(void *ref)
{
    NetResolver *r;
    ULong threadId;
    int32_t err;

    r = ref;
    err = 0;
    ASSERT(r != 0);
    ASSERT_STATE(r->kind == kKindResolver);
    ASSERT_STATE(r->stack == kStackInet);
    ASSERT_STATE(r->state == kStateClosed);
    threadId = 0;
    THROW_ERR(QueueCreate(&r->requests));
    THROW_IF_AS((r->thread = CreateThread(0, kThreadStack, _ResolverThread, r, CREATE_SUSPENDED,
                                  &threadId)) == 0, GetLastError(), kATErrNoMemory);
    THROW_IF_AS(SetThreadPriority(r->thread, THREAD_PRIORITY_ABOVE_NORMAL) == 0, GetLastError(),
                kATErrUnexpected);
    r->state = kStateOpen;
    r->wanted = 1;
    r->waiting = 1;
done:
    return err;
}

/* a dotted address is answered at once, a name goes to the thread */
// FUNCTION: EVNOVA 0x00540d2f
int32_t ResolveName(void *ref, NetLookup *lookup)
{
    NetResolver *r;
    int32_t err;

    r = ref;
    err = 0;
    ASSERT(r != 0);
    ASSERT(lookup != 0);
    ASSERT(lookup->name[0] != 0);
    ASSERT_STATE(r->kind == kKindResolver);
    ASSERT_STATE(r->stack == kStackInet);
    ASSERT_STATE(r->waiting != 0);
    ASSERT_STATE(r->state == kStateOpen);
    AddressComposeEmpty(&lookup->address);
    if (_AddressFromString(&lookup->address, lookup->name)) {
        _ResolverPostAnswer(r, lookup, 0, 0, 0);
    } else {
        ASSERT_STATE(r->thread != 0);
        AtomicIncrement(&r->pending, 1);
        QueueInsert(&r->requests, &lookup->link);
        lookup = 0;
        _PlatformResumeThread(r->thread);
    }
    return err;
}

/* lookups still waiting go to the done list as they are */
// FUNCTION: EVNOVA 0x00540d9a
void ResolverClose(void *ref)
{
    NetResolver *r;
    int32_t err;

    r = ref;
    err = 0;
    ASSERT(r != 0);
    ASSERT_STATE(r->kind == kKindResolver);
    ASSERT_STATE(r->stack == kStackInet);
    ASSERT_STATE_TEXT(!SystemCheckCallback(),
                      "Unsafe operation from interrupt time");
    r->state = kStateClosed;
    r->wanted = 1;
    r->waiting = 0;
    if (r->thread != 0) {
#if NOVA_VER > 10006
        r->quit = 1;
        while (r->done == 0) {
            _PlatformResumeThread(r->thread);
            if (r->done == 0)
                SleepEx(kSleepMs, 1);
        }
#endif
        CriticalEnter(r->lock);
#if NOVA_VER <= 10006
        TRACE_IF_TEXT(TerminateThread(r->thread, 0) == 0, GetLastError(), 0);
#else
        TRACE_IF_TEXT(CloseHandle(r->thread) == 0, GetLastError(), 0);
#endif
        if (r->current != 0)
            QueueInsert(r->doneList, &r->current->link);
        r->thread = 0;
        r->current = 0;
        CriticalLeave(r->lock);
    }
    QueueTransfer(r->doneList, &r->requests);
    QueueDispose(&r->requests);
    NOTIFY_RESOLVER(r, kNetEventClosed);
}

/* a NULL host sends the lookup back empty; a name gives up to `wanted' addresses, the
   extra ones in buffers of freeList; an address gives the name and ":port" */
// FUNCTION: EVNOVA 0x00540e55
void _ResolverPostAnswer(NetResolver *r, NetLookup *lookup, struct hostent *host, const char *name,
                  unsigned short port)
{
    ULong i;
    unsigned char asked;
    char portText[kNameBytes];
    ULong ip;
    int32_t err;

    err = 0;
    asked = 0;
    ASSERT(r != 0);
    ASSERT(lookup != 0);
    CriticalEnter(r->lock);
    if (host == 0) {
        QueueInsert(r->doneList, &lookup->link);
        lookup = 0;
        NOTIFY_RESOLVER(r, kNetEventResolved);
        NOTIFY_RESOLVER(r, kNetEventLookupDone);
    } else if (lookup->name[0] != 0) {
        MemoryCopy(&ip, host->h_addr_list[0], sizeof(ip));
        AddressComposeTCPIP(&lookup->address, Swap16(port), ip);
        QueueInsert(r->doneList, &lookup->link);
        lookup = 0;
        NOTIFY_RESOLVER(r, kNetEventResolved);
        for (i = 1; i < r->wanted && host != 0 && host->h_addr_list[i] != 0; i++) {
            lookup = NetworkQueuePoll(r->freeList);
            if (lookup == 0 && asked == 0) {
                asked = 1;
                NOTIFY_RESOLVER(r, kNetEventNeedBuffers);
                lookup = NetworkQueuePoll(r->freeList);
            }
            if (lookup == 0)
                break;
            asked = 0;
            StringCopy(lookup->name, name);
            MemoryCopy(&ip, host->h_addr_list[i], sizeof(ip));
            AddressComposeTCPIP(&lookup->address, Swap16(port), ip);
            QueueInsert(r->doneList, &lookup->link);
            lookup = 0;
            NOTIFY_RESOLVER(r, kNetEventResolved);
        }
        NOTIFY_RESOLVER(r, kNetEventLookupDone);
    } else {
        StringCopy(lookup->name, host->h_name);
        if (port != 0) {
            StringFromNumber(portText, port);
            StringAppendSafe(lookup->name, ":", kNameBytes);
            StringAppendSafe(lookup->name, portText, kNameBytes);
        }
        QueueInsert(r->doneList, &lookup->link);
        NOTIFY_RESOLVER(r, kNetEventResolved);
        NOTIFY_RESOLVER(r, kNetEventLookupDone);
    }
    CriticalLeave(r->lock);
}

/* looks up "host[ ,:port]", or the address when the name is empty */
// FUNCTION: EVNOVA 0x00541124
DWORD __stdcall _ResolverThread(void *param)
{
    NetResolver *r;
    struct hostent *entry;
    char *separator;
    int32_t err;

    r = param;
    err = 0;
    entry = 0;
    ASSERT(r != 0);
#if NOVA_VER <= 10006
    while (1) {
        while ((r->current = QueueRemove(&r->requests)) != 0) {
#else
    while (r->quit == 0) {
        while (r->quit == 0 &&
               (r->current = QueueRemove(&r->requests)) != 0) {
#endif
            char text[kNameBytes] = "";
            char host[kNameBytes] = "";
            ULong ip;
            unsigned short port;

            separator = 0;
            ip = 0;
            port = 0;
            if (r->current->name[0] != 0) {
                StringCopySafe(text, r->current->name, kNameBytes);
                StringCopySafe(host, r->current->name, kNameBytes);
                separator = StringFindDelimiter(host, kPortSeparators);
                if (separator != 0) {
                    *separator = 0;
                    port = StringToNumber(separator + 1);
                }
                entry = gethostbyname(host);
                TRACE_IF_TEXT(entry == 0, _EndpointGetError(r), 0);
            } else {
                AddressDecomposeTCPIP(&r->current->address, &port, &ip);
                entry = gethostbyaddr((char *)&ip, sizeof(ip), AF_INET);
                TRACE_IF_TEXT(entry == 0, _EndpointGetError(r), 0);
                port = Swap16(port);
            }
            CriticalEnter(r->lock);
            if (r->pending != 0)
                AtomicIncrement(&r->pending, -1);
            _ResolverPostAnswer(r, r->current, entry, text, port);
            r->current = 0;
            CriticalLeave(r->lock);
        }
#if NOVA_VER > 10006
        if (r->quit == 0)
#endif
            _PlatformSuspendThread(GetCurrentThread());
    }
#if NOVA_VER > 10006
    r->done = 1;
    return 0;
#endif
}
