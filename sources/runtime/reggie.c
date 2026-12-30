// COMPILE: -opt level=2,intrinsics,space -enum min -align 8 -g -Cpp_exceptions off -inline auto,deferred
// COMPILER: mwccsym2 2.4.7 build 335 + MSL 2001
// COMPILE-WHY: REGGIE's line: AmbrosiaTools' with debug information on and -inline auto,deferred
/* Ambrosia's REGGIE client: sessions with the tracker, records inserted and searched for, products' versions,
   NAT probes, matches and invitations */

#include <stdarg.h>
#include <string.h>
#include "burgertypes.h"
#include "macport.h"
#include "burger.h"
#include "ambrosia.h"
#include "burgerplat.h"
#if TARGET_OS_MAC
#include "../mac/at/atnetmac.h"
#endif

#define kTextBytes          256
#define kPacketBytes        2048

#if NOVA_VER <= 10006
#include "reggie106.inc"
#else
#include "reggiesession.h"
#if !TARGET_OS_MAC
#include "win32.h"

char unusedStar1[256] = "*";                      /* 0x00577a80 stand-in: the name is a guess */
char unusedStar2[256] = "*";                      /* 0x00577b80 stand-in: the same */
#endif

#define kSessionIdle        0
#define kSessionClosed      (-1)
#define kSessionConnecting  (-2)
#define kSessionHello       (-3)
#define kSessionHelloSent   (-4)
#define kSessionOnline      (-5)
#define kReggieEventState       0
#define kReggieEventOnline      1
#define kReggieEventInserted    2
#define kReggieEventSearched    3
#define kReggieEventRecord      4
#define kReggieEventRecordsDone 5
#define kReggieEventNotified    6
#define kReggieEventMessage     7
#define kReggieEventVersion     8
#define kReggieEventNat         9
#define kReggieEventMatch       10
#define kReggieEventInvite      11

#if NOVA_VER <= 10008
#define kAnswerSeconds      2
#define kConnectSeconds     6
#else
#define kAnswerSeconds      3
#define kConnectSeconds     10
#endif
#define kReplySeconds       3
#define kMaxRetries         4
#define kIdleSeconds        10
#define kPingSeconds        30
#define kLostSeconds        130

#define kNatNone            0
#define kNatUnknown         1
#define kNatRestrictive     2
#define kNatConsistent      3
#define kNatProtective      4
#define kNatPermissive      5
#define kNatDirect          6
/* how to meet a peer */
#define kPrejoinNone        0
#define kPrejoinMatch       1
#define kPrejoinInvite      2
#define kPrejoinBlocked     4

#define kRecordHost         0
#define kRecordScore        1
#define kRecordData         2
#define kSearchNotify       1                    /* flags of ReggieSearchBegin: tell us of changes */
#define kSearchCount        2                    /* only how many there are */
#define kNeverAsked         1
#define kNotSent            -1                   /* a request's time while there is no connection */
#define kMinAsk             3
#define kMaxAsk             12
#define kAskSpan            6

#define kTrackerHost        "tracker.ambrosia.net:42024"
#define kProbeReply         "REGGIE RESULT PROBE"
#define kLookupFormat       "REGGIE LOOKUP CXID=%s HOSTID=%lu RECORD=%s"
#define kLookupsFormat      "REGGIE LOOKUP CXID=%s HOSTID=%lu RECORDS='%s'"
#define kCancelFormat       "REGGIE CANCEL CXID=%s HOSTID=%lu"
#define kTableKind          kLooseSyntax
#if NOVA_VER <= 10008
#define kPermissionsKind    kAnyKey              /* no reader of this bit in the 1.0.8 hash table */
#else
#define kPermissionsKind    kTableKind
#endif
#define kChunkBytes         4096
#define kLineBytes          4096
#define kWordBytes          256
#define kGreetingLen        6
#define kLengthPrefix       2
#define kOwnAddresses       10
#define kLoopbackHost       0x7f000001
#define kOptionIpTtl        0x16000
#define kPunchTtl           2

struct NatRoute;
#if NOVA_VER > 10008 /* 1.0.8 has no tracker socket and no version list of its own */
NetAddress gReggiePrivateAddress;                /* 0x008705e4 the tracker's address */
MutexList gReggiePrivateFreeQ;                   /* 0x0086d690 */
MutexList gReggiePrivateRecvQ;                   /* 0x0086d680 */
#endif
unsigned char gReggieOpen = 0;                   /* 0x00870e07 */
unsigned char gReggieBusy = 0;                   /* 0x00870e03 the list below is being changed */
SessionContext *gReggieList = 0;                 /* 0x0086ffa0 */
struct NatRoute *gMappingList = 0;               /* 0x00870174 the NAT routes seen */
#if NOVA_VER > 10008
VersionEntry *gVersionList = 0;                   /* 0x008701ac products asked for outside a session */
ULong gReggiePrivateStamp = 0;                   /* 0x0087005c the last question to the tracker */
NetSocket *gReggiePrivateRef = 0;                /* 0x00870944 the tracker socket */
#endif

#if !TARGET_OS_MAC
unsigned char (*gReggieSharedProc)(NetSocket *s); /* 0x008707c4 */
unsigned char (*gReggiePacketProc)(NetSocket *s, const char *data, ULong length,
                               const NetAddress *from);      /* 0x008707fc */
unsigned char (*gReggiePrejoinProc)(NetSocket *s, const NetAddress *local,
                                  const NetAddress *from); /* 0x00870dec */
unsigned char (*gReggieSendFailedProc)(NetSocket *s, const NetAddress *from); /* 0x00870928 */
int32_t (*gNT_MatchedProc)(NetSocket *s, const NetAddress *peer); /* 0x0086ffac */
int32_t (*gNT_InvitedProc)(NetSocket *s, const NetAddress *peer); /* 0x0086fffc */
#endif

typedef struct NatRoute {
    struct NatRoute *next;
    unsigned short localPort;
    unsigned short port;
    ULong ip;
    ULong natType;
    ULong seenAt;
    unsigned char tcp;
} NatRoute;

/* a request's own id, "channel/counter" */
#define NextCXID(entry) \
    StringFormatSafe((entry)->idText, kSessionNameLen, "%lu/%lu", (entry)->channel, ++(entry)->counter)

#if NOVA_VER > 10008
static int32_t _ReggieOpen(void);
#else
static int32_t _ReggieCreate(SessionContext **out, void *procRef, ReggieProc proc, NetSocket *socket,
    NetAddress *server, ULong mode, const char *kind,
    const char *user, const char *password);
#endif
int32_t ReggieTickle(void *ref);
int32_t ReggiePacket(void *ref, MutexNode *node);
static int32_t _ReggiePacketDecode(char *data, ULong length, struct ZState *z, unsigned char binary,
    void ***out);
static int32_t _ReggiePacketExtract(void **h, struct HashTable **out);
int32_t ReggieRawPacket(void *ref, const char *data, ULong length,
    const NetAddress *from);
static unsigned char _ReggiePacketSniffer(NetSocket *s, const char *data, ULong length,
    const NetAddress *from);
static unsigned char _ReggieSharedEndpoint(NetSocket *s);
unsigned char ReggieSendFailed(NetSocket *s, const NetAddress *from);
int32_t ReggieChannelOpen(void *ref, ULong *channel);
static SessionEntry *_ReggieChannelLookup(SessionContext *ctx, const char *cxid);
static int32_t _ReggieChannelPacket(SessionContext *ctx, SessionEntry *entry);
static int32_t _ReggieChannelCancel(SessionContext *ctx, SessionEntry *entry);
static int32_t _ReggieChannelTickle(SessionContext *ctx, SessionEntry *entry);
static int32_t _ReggieChannelClose(SessionContext *ctx, SessionEntry *entry, unsigned char cancel);
int32_t ReggieInsertBegin(void *ref, ULong channel, ULong type, struct HashTable *record);
static int32_t _ReggieInsertTickle(SessionContext *ctx, SessionEntry *entry);
static int32_t _ReggieInsertEnd(SessionContext *ctx, SessionEntry *entry, unsigned char cancel);
int32_t ReggieSearchBegin(void *ref, ULong channel, ULong type, ULong flags, struct HashTable *record);
unsigned char ReggieSearchAddress(void *ref, ULong channel, struct HashTable *record, NetAddress *address,
                                  ULong *natType);
static ULong _ReggieSearchProbe(SessionContext *ctx, const NetAddress *address);
static int32_t _ReggieSearchTickle(SessionContext *ctx, SessionEntry *entry);
static int32_t _ReggieSearchEnd(SessionContext *ctx, SessionEntry *entry, unsigned char cancel);
static int32_t _ReggieMessageFlush(SessionContext *ctx, SessionEntry *entry);
static int32_t _ReggieMessageTickle(SessionContext *ctx, SessionEntry *entry);
static SessionEntry *_ReggieMessageChannel(SessionContext *ctx);
static int32_t _ReggieMessageEnd(SessionContext *ctx, SessionEntry *entry);
int32_t ReggieVersionBegin(void *ref, const char *name);
void *ReggieVersionCheck(void *ref, const char *name);
static SessionEntry *_ReggieVersionChannel(SessionContext *ctx, const char *name);
static int32_t _ReggieVersionTickle(SessionContext *ctx, SessionEntry *entry);
static int32_t _ReggieVersionEnd(SessionContext *ctx, SessionEntry *entry);
int32_t ReggieProbeBegin(void *ref, unsigned char tcp, const NetAddress *address);
ULong ReggieProbeCheck(void *ref, unsigned char tcp, const NetAddress *local,
    NetAddress *out);
ULong ReggieProbePrejoin(void *ref, const NetAddress *local, const NetAddress *from);
ULong ReggieProbePrejoinParam(ULong nat, ULong peerNat);
static unsigned char _ReggieProbePrejoin(NetSocket *s, const NetAddress *local, const NetAddress *from);
static SessionEntry *_ReggieProbeAddress(SessionContext *ctx, const NetAddress *address);
static SessionEntry *_ReggieProbeChannel(SessionContext *ctx, unsigned char tcp, unsigned short port);
static int32_t _ReggieProbeTickle(SessionContext *ctx, SessionEntry *entry);
static void _ReggieProbeUpdate(SessionContext *ctx, SessionEntry *entry, const NetAddress *from,
    const char *seen);
static int32_t _ReggieReinsert(SessionContext *ctx);
static int32_t _ReggieProbeEnd(SessionContext *ctx, SessionEntry *entry);
int32_t ReggieMatchBegin(void *ref, const NetAddress *local, const NetAddress *remote);
int32_t ReggieInviteBegin(void *ref, unsigned char tcp, const NetAddress *local, const NetAddress *remote);
static int32_t _ReggieMatchBegin(void *ref, ULong kind, unsigned char tcp, const NetAddress *local,
    const NetAddress *remote);
static SessionEntry *_ReggieMatchChannel(SessionContext *ctx, int32_t kind, unsigned char tcp,
    const NetAddress *local, const NetAddress *remote);
static int32_t _ReggieMatchTickle(SessionContext *ctx, SessionEntry *entry);
static int32_t _ReggieMatchEnd(SessionContext *ctx, SessionEntry *entry);
static int32_t _ReggieRecv_INVITE(SessionContext *ctx, SessionEntry *entry, struct HashTable *request);
static int32_t _ReggieRecv_MATCH(SessionContext *ctx, SessionEntry *entry, struct HashTable *request);
static int32_t _ReggieRecv_MESSAGE(SessionContext *ctx, SessionEntry *entry, struct HashTable *request);
static int32_t _ReggieRecv_NOTIFY(SessionContext *ctx, SessionEntry *entry, struct HashTable *request);
static int32_t _ReggieRecv_PING(SessionContext *ctx, SessionEntry *entry, struct HashTable *request);
static int32_t _ReggieRecv_RESULT_BLOCK(SessionContext *ctx, SessionEntry *entry, struct HashTable *reply);
static int32_t _ReggieRecv_RESULT_CANCEL(SessionContext *ctx, SessionEntry *entry, struct HashTable *reply);
static int32_t _ReggieRecv_RESULT_HELLO(SessionContext *ctx, SessionEntry *entry, struct HashTable *reply);
static int32_t _ReggieRecv_RESULT_INSERT(SessionContext *ctx, SessionEntry *entry, struct HashTable *reply);
static int32_t _ReggieRecv_RESULT_INVITE(SessionContext *ctx, SessionEntry *entry, struct HashTable *reply);
static int32_t _ReggieRecv_RESULT_LOOKUP(SessionContext *ctx, SessionEntry *entry, struct HashTable *reply);
static int32_t _ReggieRecv_RESULT_MATCH(SessionContext *ctx, SessionEntry *entry, struct HashTable *reply);
static int32_t _ReggieRecv_RESULT_MESSAGE(SessionContext *ctx, SessionEntry *entry, struct HashTable *reply);
static int32_t _ReggieRecv_RESULT_PING(SessionContext *ctx, SessionEntry *entry, struct HashTable *reply);
static int32_t _ReggieRecv_RESULT_PROBE(SessionContext *ctx, SessionEntry *entry, struct HashTable *reply,
    const NetAddress *from);
static int32_t _ReggieRecv_RESULT_SEARCH(SessionContext *ctx, SessionEntry *entry, struct HashTable *reply);
static int32_t _ReggieRecv_RESULT_VERSION(SessionContext *ctx, SessionEntry *entry, struct HashTable *reply);
static void _ReggieIdleCallback(void);
static void _ReggieMakeCallback(SessionContext *ctx, SessionEntry *entry, int32_t event);
static int32_t _ReggieSendIndirect(SessionContext *ctx, void **h);
static int32_t _ReggieSendString(SessionContext *ctx, const char *fmt, ...);
static int32_t _ReggieSendHash(SessionContext *ctx, struct HashTable *t);
static int32_t _ReggieLookupCreate(SessionContext *ctx, SessionEntry *entry, const char *key,
    const char *value, ULong count);
static int32_t _ReggieLookupTickle(SessionContext *ctx, SessionEntry *entry);
static void _ReggieLookupRequest(SessionContext *ctx, SessionEntry *entry, ULong max, char *out);
static void _ReggieLookupResult(SessionContext *ctx, SessionEntry *entry, struct HashTable *table,
    ULong index);
static void _ReggieLookupDispose(SessionContext *ctx, SessionEntry *entry);
#if NOVA_VER > 10008
static int32_t _ReggiePrivateCreate(void);
static void _ReggiePrivateDispose(void);
static int32_t _ReggiePrivateVersion(const char *name);
static void _ReggiePrivateTickle(void);
static VersionEntry *_ReggieVersionInsert(const char *name, struct HashTable *reply);
static unsigned char _ReggieVersionRemove(const char *name);
#endif
static void _ReggieServerOnline(SessionContext *ctx, const char *instance, const char *motd,
    const char *motdUrl, const char *probe, const char *address, ULong hostId,
    ULong serverTime);
static void _ReggieServerOffline(SessionContext *ctx, const char *reason);
static void _ReggieServerRefused(SessionContext *ctx, const char *reason);
#if NOVA_VER > 10008
static void _ReggieNetworkCallback(NetSocket *s, void *refcon, unsigned short event);
#endif
static ULong _ReggieBufferCallback(NetStream *stream, void *refcon, NetChunk *chunk, unsigned char expedited);
static void _ReggieStripCommands(struct HashTable *t);
static void _ReggieStripFields(struct HashTable *t);
static void _ReggieFixProductName(char *out, const char *src);
static int32_t _ReggieHashTimestamp(struct HashTable *t, unsigned char forward, int32_t seconds);
static int32_t _ReggieHashInsertNumber(struct HashTable *t, const char *key, ULong number);
static int32_t _ReggieHashLookupNumber(struct HashTable *t, const char *key, void *after);
static int32_t _ReggieHashArrayPush(void **list, struct HashTable *table);
static struct HashTable *_ReggieHashArrayPop(void **h);
static NatRoute *_ReggieAddMapping(unsigned short localPort, unsigned short port, ULong ip,
    ULong natType, unsigned char tcp);
static NatRoute *_ReggieFindMapping(unsigned short port, ULong ip, unsigned char tcp);
static unsigned char _ReggieInsertMapping(SessionContext *ctx, const char *host, char *publicText,
    char *localText, char *natText);
static const char *_ReggieNetworkFromAddress(SessionContext *ctx, const char *host);
static ULong _ReggieNetworkFromString(void *unused, const char *text);

#if NOVA_VER > 10008
// FUNCTION: EVNOVA 0x004f9899
static int32_t _ReggieOpen(void)
{
    int32_t err;

    err = 0;
    if (gReggieOpen != 0)
        goto done;
    THROW_ERR(PlatformOpen());
    SystemSetIdleProc(_ReggieIdleCallback);
    THROW_ERR(NetworkStackLoad(1));
    gReggieSharedProc = _ReggieSharedEndpoint;
    gReggiePacketProc = _ReggiePacketSniffer;
    gReggiePrejoinProc = _ReggieProbePrejoin;
    gReggieSendFailedProc = ReggieSendFailed;
    gReggieBusy = false;
    gReggieOpen = true;
done:
    return err;
}
#else
/* on a socket of its own */
int32_t ReggieCreate(SessionContext **out, void *procRef, ReggieProc proc, NetAddress *server,
                     unsigned char tcp, const char *kind, const char *user, const char *password)
{
    return _ReggieCreate(out, procRef, proc, 0, server, tcp != 0 ? kModeTcp : kModeOwnUdp, kind,
                         user, password);
}

/* server NULL: with the tracker */
static int32_t _ReggieCreate(SessionContext **out, void *procRef, ReggieProc proc, NetSocket *socket,
                             NetAddress *server, ULong mode, const char *kind,
                             const char *user, const char *password)
{
    NetAddress tracker;
    MutexList *sentList;
    MutexList *freeList;
    MutexList *recvList;
    MutexList *expeditedList;
    SessionContext *ctx;
    NetSocket *datagram;
    NetSocket *stream;
    int32_t err;

    err = 0;
    datagram = 0;
    stream = 0;
    ctx = 0;
    ASSERT(socket == 0 || EndpointGetElem(socket) == kListDatagram);
    if (gReggieOpen == 0) {
        THROW_ERR(PlatformOpen());
        SystemSetIdleProc(_ReggieIdleCallback);
        THROW_ERR(NetworkStackLoad(1));
        gReggieSharedProc = _ReggieSharedEndpoint;
        gReggiePacketProc = _ReggiePacketSniffer;
        gReggiePrejoinProc = _ReggieProbePrejoin;
        gReggieSendFailedProc = ReggieSendFailed;
        gReggieBusy = false;
        gReggieOpen = true;
    }
    if (server == 0 || AddressIsEmpty(server) != 0)
        THROW_ERR(SimpleResolve(0, kTrackerHost, server = &tracker));
    THROW_IF((ctx = MemoryAllocate(sizeof(SessionContext))) == 0, kATErrNoMemory);
    MemoryClear(ctx, sizeof(SessionContext));
    ctx->next = gReggieList;
    gReggieList = ctx;
    switch (mode) {
    case kModeShared:
        AddressDuplicate(&ctx->server, server);
        DatagramGetQueues(socket, &sentList, &freeList, &recvList, &expeditedList);
        THROW_ERR(QueueCreate(&ctx->ownRecvList));
        ctx->recvList = &ctx->ownRecvList;
        ctx->freeList = freeList;
        ctx->socket = socket;
        ctx->mode = mode;
        ctx->state = kSessionHello;
        break;
    case kModeOwnUdp:
        AddressDuplicate(&ctx->server, server);
        THROW_ERR(QueueCreate(&ctx->ownFreeList));
        ctx->freeList = &ctx->ownFreeList;
        THROW_ERR(QueueCreate(&ctx->ownRecvList));
        ctx->recvList = &ctx->ownRecvList;
        THROW_ERR(NetworkQueueFill(ctx->freeList, kListDatagram, 20, kPacketBytes));
        THROW_IF((datagram = DatagramCreate(0, 0, 0, ctx->freeList, ctx->freeList, ctx->recvList,
                                           ctx->recvList)) == 0, kATErrNoMemory);
        THROW_ERR(DatagramOpen(datagram, 0));
        ctx->mode = mode;
        ctx->socket = datagram;
        datagram = 0;
        ctx->state = kSessionHello;
        break;
    case kModeTcp:
        AddressDuplicate(&ctx->server, server);
        THROW_ERR(QueueCreate(&ctx->ownFreeList));
        ctx->freeList = &ctx->ownFreeList;
        THROW_ERR(QueueCreate(&ctx->ownRecvList));
        ctx->recvList = &ctx->ownRecvList;
        THROW_ERR(NetworkQueueFill(ctx->freeList, kListStream, 12, kChunkBytes));
        THROW_IF((stream = (NetSocket *)StreamCreateBuffered(0, ctx, 0, _ReggieBufferCallback,
                                                           ctx->freeList, ctx->freeList,
                                                           ctx->recvList, ctx->recvList)) == 0,
                 kATErrNoMemory);
        THROW_ERR(StreamOpenClient(stream, 0, &ctx->server, 0));
        ctx->mode = mode;
        ctx->socket = stream;
        stream = 0;
        ctx->state = kSessionConnecting;
        break;
    }
    ctx->stateAt = TimerGetElapsedSeconds();
    ctx->stateTicks = TimerGetTicks();
    ctx->helloRetried = 0;
    ctx->lengthFrames = 1;
    ctx->proc = proc;
    ctx->procRef = procRef;
    ctx->lastChannel = 999;
    THROW_IF((ctx->fallback = HashCreate(kTableKind)) == 0, kATErrNoMemory);
    StringCopySafe(ctx->kind, kind != 0 ? kind : "", kSessionNameLen);
    StringCopySafe(ctx->user, user != 0 ? user : "", kSessionNameLen);
    StringCopySafe(ctx->password, password != 0 ? password : "", kSessionNameLen);
done:
    if (stream != 0)
        StreamDispose(stream);
    if (datagram != 0)
        DatagramDispose(datagram);
    if (err != 0 && ctx != 0)
        ReggieDispose(ctx, 0);
    else
        *out = ctx;
    return err;
}
#endif

/* reads what has come, says HELLO, keeps the connection alive, and connects again, ever less often */
// FUNCTION: EVNOVA 0x004f9309
int32_t ReggieTickle(void *ref)
{
    static unsigned char recurse = 0; /* 0x008674a0 a poll is running */
    SessionContext *ctx;
    struct HashTable *hello;
    MutexNode *node;
    ULong now;
    int32_t elapsed;
    int32_t err;
    SessionEntry *e;
    unsigned char retry;
    unsigned char polling;

    polling = 0;
    ctx = ref;
    err = 0;
    now = TimerGetElapsedSeconds();
    retry = 0;
    e = 0;
    hello = 0;
    /* BUG: this and the free-list exit reach done before `polling' is saved, clearing the re-entry flag */
    THROW_IF(ctx->state == kSessionClosed, kNetErrRefused);
#if NOVA_VER <= 10008
    if (QueueGetCount(ctx->freeList) <= 2) {
#else
    if (ctx->mode != kModeShared && QueueGetCount(ctx->freeList) <= 2) {
#endif
        THROW_ERR(ctx->mode == kModeTcp ? NetworkQueueFill(ctx->freeList, kListStream, 3, kChunkBytes)
                                        : NetworkQueueFill(ctx->freeList, kListDatagram, 5, kPacketBytes));
    }
    polling = recurse;
    if (recurse != 0 || ctx->inCallback != 0)
        goto done;
    recurse = 1;
    while ((node = QueueRemove(ctx->recvList)) != 0)
        ReggiePacket(ctx, node);
#if NOVA_VER > 10008
    if (ctx->streamLost != 0) {
        ctx->streamLost = 0;
        if (ctx->state != kSessionIdle)
            _ReggieServerOffline(ctx, "Connection unexpectedly closed");
    }
#endif
    switch (ctx->state) {
    case kSessionIdle:
        elapsed = now - ctx->receivedAt;
#if NOVA_VER <= 10008
        if (elapsed < 10 * kSecondsPerMinute) {
#else
        if (elapsed < 15) {
            if ((int32_t)(now - ctx->stateAt) > 10)
                retry = 1;
        } else if (elapsed < kSecondsPerMinute) {
            if ((int32_t)(now - ctx->stateAt) > 30)
                retry = 1;
        } else if (elapsed < 10 * kSecondsPerMinute) {
#endif
            if ((int32_t)(now - ctx->stateAt) > kSecondsPerMinute)
                retry = 1;
        } else if (elapsed < 30 * kSecondsPerMinute) {
            if ((int32_t)(now - ctx->stateAt) > 3 * kSecondsPerMinute)
                retry = 1;
        } else if (elapsed < kSecondsPerHour) {
            if ((int32_t)(now - ctx->stateAt) > 6 * kSecondsPerMinute)
                retry = 1;
        } else if (elapsed < kSecondsPerDay) {
            if ((int32_t)(now - ctx->stateAt) > 15 * kSecondsPerMinute)
                retry = 1;
        } else if ((int32_t)(now - ctx->stateAt) > kSecondsPerHour) {
            retry = 1;
        }
        if (retry != 0) {
            if (ctx->mode == kModeTcp) {
#if NOVA_VER > 10008
                ProgressiveDispose(&ctx->deflater);
                ProgressiveDispose(&ctx->inflater);
                ctx->stateAt = TimerGetElapsedSeconds();
                StreamDispose(ctx->socket);
                THROW_IF((ctx->socket = (NetSocket *)StreamCreateBuffered(0, ctx, _ReggieNetworkCallback,
                                                                          _ReggieBufferCallback,
                                                                          ctx->freeList, ctx->freeList,
                                                                          ctx->recvList, ctx->recvList)) == 0,
                         kATErrNoMemory);
#endif
                THROW_ERR(StreamOpenClient(ctx->socket, 0, &ctx->server, 0));
                ctx->state = kSessionConnecting;
                ctx->stateAt = TimerGetElapsedSeconds();
                ctx->stateTicks = TimerGetTicks();
            } else {
                if (ctx->mode != kModeOwnUdp)
                    break;
                THROW_ERR(DatagramOpen(ctx->socket, 0));
                ctx->state = kSessionHello;
                ctx->stateAt = TimerGetElapsedSeconds();
                ctx->stateTicks = TimerGetTicks();
            }
        }
        break;
    case kSessionConnecting:
        if (EndpointGetStatus(ctx->socket) == kStateOpen) {
            ctx->state = kSessionHello;
        } else {
            if (TimerGetTicks() - ctx->stateTicks > TimerGetTickRate() * kConnectSeconds) {
                _ReggieServerOffline(ctx, "Connection request timed out");
                break;
            }
            if (EndpointGetStatus(ctx->socket) != kStateConnecting)
                _ReggieServerOffline(ctx, "Connection request refused");
            break;
        }
    case kSessionHello:
    sendHello:
        THROW_IF((hello = HashCreate(kTableKind)) == 0, kATErrNoMemory);
        if (ctx->password[0] != 0)
            THROW_ERR(HashInsert(hello, "$PASS", ctx->password));
        if (ctx->user[0] != 0)
            THROW_ERR(HashInsert(hello, "$USER", ctx->user));
        if (ctx->kind[0] != 0)
            THROW_ERR(HashInsert(hello, "$KIND", ctx->kind));
#if NOVA_VER <= 10008
        THROW_ERR(HashInsert(hello, "PROBE", "UDP"));
#else
        if (ctx->mode == kModeShared)
            THROW_ERR(HashInsert(hello, "PROBE", "UDP"));
#endif
        THROW_ERR(HashInsert(hello, "HELLO", ""));
        THROW_ERR(HashInsert(hello, "REGGIE", ""));
        THROW_ERR(_ReggieSendHash(ctx, hello));
        ctx->state = kSessionHelloSent;
        if (ctx->helloRetried == 0) {
            ctx->sentAt = TimerGetElapsedSeconds();
            ctx->stateTicks = TimerGetTicks();
        }
        HashDispose(hello);
        hello = 0;
        break;
    case kSessionHelloSent:
        if (ctx->resets >= 1) {
            if (TimerGetTicks() - ctx->stateTicks > TimerGetTickRate() * kAnswerSeconds) {
                _ReggieServerOffline(ctx, "No response to connection request");
                break;
            }
        }
        if (TimerGetTicks() - ctx->stateTicks > TimerGetTickRate() * kConnectSeconds) {
            _ReggieServerOffline(ctx, "No response to connection request");
            break;
        }
        if (TimerGetTicks() - ctx->stateTicks > TimerGetTickRate() * kConnectSeconds / 2 &&
            ctx->mode != kModeTcp && ctx->helloRetried == 0) {
            ctx->helloRetried = 1;
            goto sendHello;
        }
        break;
    case kSessionOnline:
        if (ctx->resets >= 2 && (int32_t)(now - ctx->receivedAt) > kAnswerSeconds) {
            _ReggieServerOffline(ctx, "Lost connection to server");
            break;
        }
        if ((int32_t)(now - ctx->receivedAt) > kLostSeconds) {
            _ReggieServerOffline(ctx, "Lost connection to server");
            break;
        }
        if ((int32_t)(now - ctx->receivedAt) > kPingSeconds &&
            (int32_t)(now - ctx->sentAt) > kPingSeconds) {
            THROW_ERR(_ReggieSendString(ctx, "REGGIE PING HOSTID=%lu", ctx->hostId));
            ctx->sentAt = TimerGetElapsedSeconds();
        }
        break;
    case kSessionClosed:
        break;
    default:
        break;
    }
    for (e = ctx->entries; e != 0 && ctx->state == kSessionOnline; e = e->next) { /* BUG: a CANCEL that timed out has freed e */
        TRACE_ERR(_ReggieChannelTickle(ctx, e));
    }
done:
    if (hello != 0)
        HashDispose(hello);
    recurse = polling;
    return err;
}

#define HandleWith(call) \
    do { TRACE_ERR(call); err = 0; handled = 1; } while (0)

/* line by line: requests and RESULTs go to their functions, any other line gets an error back */
// FUNCTION: EVNOVA 0x004f8b05
int32_t ReggiePacket(void *ref, MutexNode *node)
{
    SessionContext *ctx = ref;
    int32_t err = 0;
    unsigned char handled = 0;
    char *key;
    char *value;
    struct HashTable *table = 0;
    struct HashTable *reply = 0;
    void **message = 0;
    char version[kSessionNameLen] = "";
    SessionEntry *entry = 0;
    NetAddress from;
    NetPacket *packet;
    NetChunk *chunk;

    THROW_IF(ctx->state == kSessionClosed, kNetErrRefused);
    if (SystemCheckCallback() != 0) {
        QueueInsert(ctx->recvList, node);
        node = 0;
        goto done;
    }
    if (ctx->mode == kModeTcp) {
        chunk = (NetChunk *)node;
        AddressDuplicate(&from, &ctx->server);
        THROW_ERR(_ReggiePacketDecode(chunk->data, chunk->length,
                         ctx->lengthFrames != 0 ? &ctx->inflater : 0, ctx->lengthFrames,
                         &message));
        QueueInsert(ctx->freeList, node);
        node = 0;
    } else {
        packet = (NetPacket *)node;
        if (AddressCompare(&packet->address, &ctx->server) == 0 &&
            StringCompareSafe(packet->data, kProbeReply, sizeof(kProbeReply) - 1) != 0)
            goto done;
        AddressDuplicate(&from, &packet->address);
        THROW_ERR(_ReggiePacketDecode(packet->data, packet->length, 0, 1, &message));
        QueueInsert(ctx->freeList, node);
        node = 0;
    }
    ctx->receivedAt = TimerGetElapsedSeconds();
    ctx->resets = 0;
    THROW_ERR(_ReggiePacketExtract(message, &table));
    while (table != 0) {
        if (HashIndex(table, 0, &key, &value) != 0 && StringCompare(key, "REGGIE") == 0) {
            StringCopySafe(version, value != 0 ? value : "", sizeof(version));
            HashRemove(table, "REGGIE");
        }
        entry = _ReggieChannelLookup(ctx, HashLookup(table, "CXID", 0));
        if (HashIndex(table, 0, &key, &value) != 0) {
            switch (*key) {
            case 'I':
                if (StringCompare(key, "INVITE") == 0)
                    HandleWith(_ReggieRecv_INVITE(ctx, entry, table));
                break;
            case 'M':
                if (StringCompare(key, "MATCH") == 0)
                    HandleWith(_ReggieRecv_MATCH(ctx, entry, table));
                else if (StringCompare(key, "MESSAGE") == 0)
                    HandleWith(_ReggieRecv_MESSAGE(ctx, entry, table));
                break;
            case 'N':
                if (StringCompare(key, "NOTIFY") == 0)
                    HandleWith(_ReggieRecv_NOTIFY(ctx, entry, table));
                break;
            case 'P':
                if (StringCompare(key, "PING") == 0)
                    HandleWith(_ReggieRecv_PING(ctx, entry, table));
                break;
            case 'R':
                if (StringCompare(key, "RESULT") == 0) {
                    if (HashIndex(table, 1, &key, &value) != 0) {
                        switch (*key) {
                        case 'A':
                            if (StringCompareSafe(key, "ALLOW", sizeof("ALLOW")) == 0)
                                HandleWith(_ReggieRecv_RESULT_BLOCK(ctx, entry, table));
                            break;
                        case 'B':
                            if (StringCompare(key, "BLOCK") == 0)
                                HandleWith(_ReggieRecv_RESULT_BLOCK(ctx, entry, table));
                            break;
                        case 'C':
                            if (StringCompare(key, "CANCEL") == 0)
                                HandleWith(_ReggieRecv_RESULT_CANCEL(ctx, entry, table));
                            break;
                        case 'H':
                            if (StringCompare(key, "HELLO") == 0)
                                HandleWith(_ReggieRecv_RESULT_HELLO(ctx, entry, table));
                            break;
                        case 'I':
                            if (StringCompare(key, "INSERT") == 0)
                                HandleWith(_ReggieRecv_RESULT_INSERT(ctx, entry, table));
                            else if (StringCompare(key, "INVITE") == 0)
                                HandleWith(_ReggieRecv_RESULT_INVITE(ctx, entry, table));
                            break;
                        case 'L':
                            if (StringCompare(key, "LOOKUP") == 0)
                                HandleWith(_ReggieRecv_RESULT_LOOKUP(ctx, entry, table));
                            break;
                        case 'M':
                            if (StringCompare(key, "MATCH") == 0)
                                HandleWith(_ReggieRecv_RESULT_MATCH(ctx, entry, table));
                            else if (StringCompare(key, "MESSAGE") == 0)
                                HandleWith(_ReggieRecv_RESULT_MESSAGE(ctx, entry, table));
                            break;
                        case 'P':
                            if (StringCompare(key, "PING") == 0)
                                HandleWith(_ReggieRecv_RESULT_PING(ctx, entry, table));
                            else if (StringCompare(key, "PROBE") == 0)
                                HandleWith(_ReggieRecv_RESULT_PROBE(ctx, entry, table, &from));
                            break;
                        case 'S':
                            if (StringCompare(key, "SEARCH") == 0)
                                HandleWith(_ReggieRecv_RESULT_SEARCH(ctx, entry, table));
                            break;
                        case 'V':
                            if (StringCompare(key, "VERSION") == 0)
                                HandleWith(_ReggieRecv_RESULT_VERSION(ctx, entry, table));
                            break;
                        }
                    }
                    if (handled == 0)
                        handled = 1;
                }
                break;
            }
        }
        /* BUG: handled is never cleared between lines, so after one handled line none is answered */
        if (handled == 0) {
            THROW_IF((reply = HashClone(table)) == 0, kATErrNoMemory);
            THROW_ERR(HashInsert(reply, "RESULT", "Unexpected or invalid request"));
            THROW_ERR(_ReggieSendHash(ctx, reply));
            ctx->sentAt = TimerGetElapsedSeconds();
        }
        HashDispose(table);
        table = 0;
        THROW_ERR(_ReggiePacketExtract(message, &table));
    }
done:
    if (node != 0)
        QueueInsert(ctx->freeList, node);
    if (message != 0)
        IndirectDeallocate(message);
    if (table != 0)
        HashDispose(table);
    if (reply != 0)
        HashDispose(reply);
    return err;
}

/* with a zlib state a length comes first; else a text that starts with REGGIE is sent as it is */
// FUNCTION: EVNOVA 0x004f8a31
static int32_t _ReggiePacketDecode(char *data, ULong length, struct ZState *z, unsigned char binary,
                  void ***out)
{
    ULong i;
    int32_t err;

    err = 0;
    *out = 0;
    if (binary != 0 &&
        (z != 0 || length < kGreetingLen || StringCompareSafe(data, "REGGIE", kGreetingLen) != 0)) {
        if (z != 0) {
            data += kLengthPrefix;
            length -= kLengthPrefix;
        }
        THROW_IF((*out = IndirectInitialize(data, length)) == 0, kATErrNoMemory);
        if (z != 0)
            THROW_ERR(ProgressiveDecompress(*out, z));
        else
            THROW_ERR(IndirectDecompress(*out, kTagZlib, 0));
    } else {
        for (i = 0; i < length; i++)
            if (data[i] == 0)
                data[i] = ' ';
        THROW_IF((*out = IndirectInitialize(data, length)) == 0, kATErrNoMemory);
    }
done:
    if (err != 0 && *out != 0) {
        IndirectDeallocate(*out);
        *out = 0;
    }
    return err;
}

/* takes lines off the front until one makes a table */
// FUNCTION: EVNOVA 0x004f88e6
static int32_t _ReggiePacketExtract(void **h, struct HashTable **out)
{
    ULong size, rest;
    int32_t err;
#if !TARGET_OS_MAC || NOVA_VER == 10009
    char line[kLineBytes]; /* a copy nobody reads */
#endif
    void **first;
    ULong n;
    ULong i;

    err = 0;
    first = 0;
    *out = 0;
    while (*out == 0 && (size = IndirectGetSize(h)) != 0) {
        for (i = 0; i < size; i++) {
            if (((char *)*h)[i] == '\r' || ((char *)*h)[i] == '\n')
                break;
        }
        n = i;
        for (; n < size; n++) {
            if (((char *)*h)[n] != '\r' && ((char *)*h)[n] != '\n')
                break;
        }
        /* BUG: a skipped empty line's handle is never freed before this replaces it */
        THROW_IF((first = IndirectAllocate(n)) == 0, kATErrNoMemory);
        MemoryCopy(*first, *h, n);
        rest = size - n;
        MemoryMove(*h, (char *)*h + n, rest);
        THROW_ERR(IndirectSetSize(h, rest));
#if !TARGET_OS_MAC || NOVA_VER == 10009
        StringFormatSafe(line, sizeof(line), "%*.*s", IndirectGetSize(first), IndirectGetSize(first),
                     *first);
#endif
        THROW_IF((*out = HashLoad(kTableKind, first)) == 0, kATErrNoMemory);
        if (HashIsEmpty(*out) != 0) {
            HashDispose(*out);
            *out = 0;
        }
    }
done:
    if (first != 0)
        IndirectDeallocate(first);
    if (err != 0 && *out != 0) {
        HashDispose(*out);
        *out = 0;
    }
    return err;
}

// FUNCTION: EVNOVA 0x004f8852
int32_t ReggieRawPacket(void *ref, const char *data, ULong length,
                  const NetAddress *from)
{
    SessionContext *ctx;
    int32_t err;
    MutexNode *node;
    NetPacket *packet;

    ctx = ref;
    err = 0;
    node = 0;
    THROW_IF((node = QueueRemove(ctx->freeList)) == 0, kATErrNoMemory);
    packet = (NetPacket *)node;
    packet->length = length < packet->capacity ? length : packet->capacity;
    MemoryMove(packet->data, data, packet->length);
    AddressDuplicate(&packet->address, from);
    err = ReggiePacket(ref, node);
    node = 0;
    THROW_ERR(err);
done:
    if (node != 0)
        QueueInsert(ctx->freeList, node);
    return err;
}

/* true for a packet of a session's server, and for anyone's PROBE result */
// FUNCTION: EVNOVA 0x004f87e1
static unsigned char _ReggiePacketSniffer(NetSocket *s, const char *data, ULong length,
                           const NetAddress *from)
{
    unsigned char taken;
    SessionContext *ctx;
    int32_t err;

    err = 0;
    taken = false;
    ctx = 0;
    for (ctx = gReggieList; ctx != 0; ctx = ctx->next) {
        if (ctx->socket == s)
            break;
    }
    if (ctx != 0 &&
        (AddressCompare(from, &ctx->server) != 0 ||
         StringCompareSafe(data, kProbeReply, sizeof(kProbeReply) - 1) == 0)) {
        TRACE_ERR(ReggieRawPacket(ctx, data, length, from));
        taken = true;
    }
    return taken;
}

// FUNCTION: EVNOVA 0x004f87b9
static unsigned char _ReggieSharedEndpoint(NetSocket *s)
{
    int32_t err;
    SessionContext *ctx;

    err = 0;
    ctx = 0;
    for (ctx = gReggieList; ctx != 0; ctx = ctx->next) {
        if (ctx->socket == s)
            break;
    }
    return ctx != 0 ? true : false;
}

// FUNCTION: EVNOVA 0x004f876f
unsigned char ReggieSendFailed(NetSocket *s, const NetAddress *from)
{
    SessionContext *ctx;
    unsigned char seen;
    int32_t err;

    err = 0;
    ctx = 0;
    seen = false;
    if (gReggieOpen != 0 && gReggieBusy == 0) {
        for (ctx = gReggieList; ctx != 0; ctx = ctx->next) {
            if (AddressCompare(from, &ctx->server) != 0) {
                ctx->resets++;
                seen = true;
            }
        }
    }
    return seen;
}

void ReggieDispose(void *ref, unsigned char graceful)
{
    SessionContext *ctx;
    SessionContext **link;
    int32_t err;
    unsigned char connected;

    ctx = ref;
    err = 0;
    gReggieBusy = true;
    for (link = &gReggieList; *link != 0; link = &(*link)->next) {
        if (*link == ctx) {
            *link = ctx->next;
            break;
        }
    }
    gReggieBusy = false;
    connected = graceful != 0 && EndpointGetStatus(ctx->socket) == kStateOpen;
    while (ctx->entries != 0)
        _ReggieChannelClose(ctx, ctx->entries, 0);
    if (ctx->socket != 0) {
        if (connected != 0) {
            TRACE_ERR(_ReggieSendString(ctx, "REGGIE GOODBYE HOSTID=%lu", ctx->hostId));
            if (err == 0 && ctx->mode == kModeTcp)
                StreamFlush(ctx->socket);
        }
        switch (ctx->mode) {
        case kModeShared:
            ctx->socket = 0;
            break;
        case kModeOwnUdp:
            DatagramClose(ctx->socket, graceful);
            DatagramDispose(ctx->socket);
            ctx->socket = 0;
            break;
        case kModeTcp:
            StreamClose(ctx->socket, graceful);
            StreamDispose(ctx->socket);
            ctx->socket = 0;
            break;
        }
        QueueTransfer(ctx->freeList, ctx->recvList);
        if (ctx->recvList == &ctx->ownRecvList) {
            QueueEmpty(&ctx->ownRecvList);
            QueueDispose(&ctx->ownRecvList);
        }
        if (ctx->freeList == &ctx->ownFreeList) {
            QueueEmpty(&ctx->ownFreeList);
            QueueDispose(&ctx->ownFreeList);
        }
    }
    if (ctx->fallback != 0) {
        HashDispose(ctx->fallback);
        ctx->fallback = 0;
    }
    if (ctx->lengthFrames != 0) {
        ProgressiveDispose(&ctx->deflater);
        ProgressiveDispose(&ctx->inflater);
    }
    MemoryDeallocate(ctx);
}

// FUNCTION: EVNOVA 0x004f8733
int32_t ReggieChannelOpen(void *ref, ULong *channel)
{
    SessionContext *ctx = ref;
    int32_t err = 0;
    SessionEntry *entry = 0;

    ASSERT(ctx); /* stand-in: one statement that left no code; kind and argument unknown */
    *channel = 0;
    ctx->lastChannel++;
    entry = ctx->entries;
    while (entry != 0) {
        if (entry->channel == ctx->lastChannel) {
            ctx->lastChannel++;
            entry = ctx->entries;
        } else {
            entry = entry->next;
        }
    }
    *channel = ctx->lastChannel;
    return err;
}

// FUNCTION: EVNOVA 0x004f8694
static SessionEntry *_ReggieChannelLookup(SessionContext *ctx, const char *cxid)
{
    int32_t err = 0;
    SessionEntry *entry = 0;
    ULong channel = 0;
    char text[kTextBytes] = "";
    char *token;
    char *next;

    if (cxid != 0 && *cxid != 0) {
        token = 0;
        next = 0;
        StringCopySafe(text, cxid, sizeof(text));
        while ((token = StringTokenize(text, '/', &next)) != 0)
            ;
    }
    channel = StringToNumber(text);
    for (entry = ctx->entries; entry != 0 && entry->channel != channel; entry = entry->next)
        ;
    return entry;
}

/* the request waits for a connection */
// FUNCTION: EVNOVA 0x004f8610
static int32_t _ReggieChannelPacket(SessionContext *ctx, SessionEntry *entry)
{
    int32_t err = 0;
    char *id = HashLookup(entry->request, "CXID", 0);

    ASSERT(id != 0);
    if (ctx->state == kSessionOnline) {
        THROW_ERR(_ReggieSendHash(ctx, entry->request));
        ctx->sentAt = entry->requestedAt = TimerGetElapsedSeconds();
        entry->cancelledAt = 0;
        entry->retries = 0;
    } else {
        entry->requestedAt = kNotSent;
        entry->cancelledAt = 0;
        entry->retries = 0;
    }
done:
    return err;
}

static int32_t _ReggieChannelCancel(SessionContext *ctx, SessionEntry *entry)
{
    int32_t err = 0;

    THROW_ERR(_ReggieSendString(ctx, kCancelFormat, NextCXID(entry), ctx->hostId));
    ctx->sentAt = entry->cancelledAt = TimerGetElapsedSeconds();
    entry->requestedAt = 0;
    entry->retries = 0;
done:
    return err;
}

/* a request or CANCEL that stays unanswered is sent again after 3 s, each time a second later, five times */
// FUNCTION: EVNOVA 0x004f83a8
static int32_t _ReggieChannelTickle(SessionContext *ctx, SessionEntry *entry)
{
    int32_t err = 0;

    switch (entry->kind) {
    case kEntryKindInsert:
        THROW_ERR(_ReggieInsertTickle(ctx, entry));
        break;
    case kEntryKindSearch:
        THROW_ERR(_ReggieSearchTickle(ctx, entry));
        break;
    case kEntryKindMessages:
        THROW_ERR(_ReggieMessageTickle(ctx, entry));
        break;
    case kEntryKindVersion:
        THROW_ERR(_ReggieVersionTickle(ctx, entry));
        break;
    case kEntryKindProbe:
        THROW_ERR(_ReggieProbeTickle(ctx, entry));
        break;
    case kEntryKindMatch:
    case kEntryKindInvite:
        THROW_ERR(_ReggieMatchTickle(ctx, entry));
        break;
    }
    if (entry->requestedAt != 0) {
        int32_t elapsed = TimerGetElapsedSeconds() - entry->requestedAt;
        int32_t limit = entry->retries + kReplySeconds;

        if (entry->retries > kMaxRetries && elapsed > limit) {
            _ReggieServerOffline(ctx, "Transaction timeout to server");
            goto done;
        }
        if (entry->requestedAt != kNotSent) {
            if (elapsed <= limit)
                goto done;
            if (ctx->mode == kModeTcp)
                goto done;
        }
        THROW_ERR(_ReggieSendHash(ctx, entry->request));
        ctx->sentAt = entry->requestedAt = TimerGetElapsedSeconds();
        entry->cancelledAt = 0;
        entry->retries++;
    } else if (entry->cancelledAt != 0) {
        int32_t elapsed = TimerGetElapsedSeconds() - entry->cancelledAt;
        int32_t limit = entry->retries + kReplySeconds;

        if (entry->retries > kMaxRetries && elapsed > limit) {
            _ReggieServerOffline(ctx, "Transaction timeout to server");
            goto done;
        }
        if (entry->cancelledAt != kNotSent) {
            if (elapsed <= limit)
                goto done;
            if (ctx->mode == kModeTcp)
                goto done;
        }
        THROW_ERR(_ReggieSendString(ctx, kCancelFormat, NextCXID(entry), ctx->hostId));
        ctx->sentAt = entry->cancelledAt = TimerGetElapsedSeconds();
        entry->requestedAt = 0;
        entry->retries++;
    }
done:
    return err;
}

// FUNCTION: EVNOVA 0x004f8245
static int32_t _ReggieChannelClose(SessionContext *ctx, SessionEntry *entry, unsigned char cancel)
{
    int32_t err = 0;
    SessionEntry **link = 0;

    switch (entry->kind) {
    case kEntryKindInsert:
        THROW_ERR(_ReggieInsertEnd(ctx, entry, cancel));
        break;
    case kEntryKindSearch:
        THROW_ERR(_ReggieSearchEnd(ctx, entry, cancel));
        break;
    case kEntryKindMessages:
        THROW_ERR(_ReggieMessageEnd(ctx, entry));
        break;
    case kEntryKindVersion:
        THROW_ERR(_ReggieVersionEnd(ctx, entry));
        break;
    case kEntryKindProbe:
        THROW_ERR(_ReggieProbeEnd(ctx, entry));
        break;
    case kEntryKindMatch:
    case kEntryKindInvite:
        THROW_ERR(_ReggieMatchEnd(ctx, entry));
        break;
    }
    if (entry->request != 0) {
        HashDispose(entry->request);
        entry->request = 0;
    }
    entry->requestedAt = 0;
    entry->cancelledAt = 0;
    entry->retries = 0;
    for (link = &ctx->entries; *link != 0; link = &(*link)->next) {
        if (*link == entry) {
            *link = entry->next;
            MemoryDeallocate(entry);
            break;
        }
    }
done:
    return err;
}

/* our addresses and NAT type go along where the record lacks them */
// FUNCTION: EVNOVA 0x004f7eb7
int32_t ReggieInsertBegin(void *ref, ULong channel, ULong type, struct HashTable *record)
{
    SessionContext *ctx = ref;
    int32_t err = 0;
    char publicText[kTextBytes];
    char localText[kTextBytes];
    char natText[kTextBytes];
    SessionEntry *entry;
    const char *s;

    entry = 0;
    for (entry = ctx->entries; entry != 0 && entry->channel != channel; entry = entry->next)
        ;
    if (entry == 0) {
        THROW_IF((entry = MemoryAllocate(sizeof(SessionEntry))) == 0, kATErrNoMemory);
        MemoryClear(entry, sizeof(SessionEntry));
        entry->next = ctx->entries;
        ctx->entries = entry;
        entry->kind = kEntryKindInsert;
        entry->channel = channel;
    }
    THROW_IF(entry->kind != kEntryKindInsert, kATErrBadState);
    _ReggieInsertEnd(ctx, entry, 0);
    THROW_IF((entry->u.search.query = HashClone(record)) == 0, kATErrNoMemory);
    entry->recordType = type;
    s = HashLookup(record, "$KIND", 0);
    if (s != 0 && *s != 0)
        String2UpperCopySafe(entry->u.search.kindName, s, kSessionNameLen);
    else
        String2UpperCopySafe(entry->u.search.kindName, ctx->kind, kSessionNameLen);
    THROW_IF((entry->request = HashClone(record)) == 0, kATErrNoMemory);
    while (HashRemove(entry->request, "$KIND") != 0)
        ;
    THROW_ERR(HashInsert(entry->request, "$KIND", entry->u.search.kindName));
    s = HashLookup(entry->request, "$ADDRESS", 0);
    if (_ReggieInsertMapping(ctx, s, publicText, localText, natText) != 0) {
        if (s != 0 && *s != 0 && StringCompare(s, publicText) != 0) {
            /* BUG: deletes $ADDRESS from the caller's record, not from the request */
            while (HashRemove(record, "$ADDRESS") != 0)
                ;
            if (publicText[0] != 0)
                THROW_ERR(HashInsert(entry->request, "$ADDRESS", publicText));
        }
        if (localText[0] != 0 && HashLookup(record, "$PRIVATE", 0) == 0)
            THROW_ERR(HashInsert(entry->request, "$PRIVATE", localText));
        if (natText[0] != 0 && HashLookup(record, "$NETWORK", 0) == 0)
            THROW_ERR(HashInsert(entry->request, "$NETWORK", natText));
    }
    if (ctx->mode != kModeTcp && ctx->hostId != 0)
        THROW_ERR(_ReggieHashInsertNumber(entry->request, "HOSTID", ctx->hostId));
    THROW_ERR(HashInsert(entry->request, "CXID", NextCXID(entry)));
    /* BUG: no default, so any other type sends the request's $ADDRESS as the INSERT value */
    switch (type) {
    case kRecordHost:
        s = "HOST";
        break;
    case kRecordScore:
        s = "SCORE";
        break;
    case kRecordData:
        s = "DATA";
        break;
    }
    THROW_ERR(HashInsert(entry->request, "INSERT", s));
    if (ctx->mode != kModeTcp)
        THROW_ERR(HashInsert(entry->request, "REGGIE", ""));
    THROW_ERR(_ReggieChannelPacket(ctx, entry));
done:
    if (err != 0 && entry != 0)
        _ReggieChannelClose(ctx, entry, 0);
    return err;
}

static int32_t _ReggieInsertTickle(SessionContext *ctx, SessionEntry *entry)
{
    int32_t err = 0;

    ASSERT(ctx);
    ASSERT(entry);
    return err;
}

/* cancel: only sends CANCEL */
// FUNCTION: EVNOVA 0x004f7dc3
static int32_t _ReggieInsertEnd(SessionContext *ctx, SessionEntry *entry, unsigned char cancel)
{
    int32_t err;

    err = 0;
    if (cancel != 0) {
        TRACE_ERR(_ReggieChannelCancel(ctx, entry));
    } else {
        if (entry->u.search.query != 0) {
            HashDispose(entry->u.search.query);
            entry->u.search.query = 0;
        }
        if (entry->request != 0) {
            HashDispose(entry->request);
            entry->request = 0;
        }
        entry->requestedAt = 0;
        entry->cancelledAt = 0;
        entry->retries = 0;
    }
    if (cancel != 0 && err != 0)
        _ReggieInsertEnd(ctx, entry, 0);
    return err;
}

/* kSearchCount asks for the number of records alone */
int32_t ReggieSearchBegin(void *ref, ULong channel, ULong type, ULong flags, struct HashTable *record)
{
    SessionContext *ctx = ref;
    int32_t err = 0;
    SessionEntry *entry = 0;
    const char *s;

    for (entry = ctx->entries; entry != 0 && entry->channel != channel; entry = entry->next)
        ;
    if (entry == 0) {
        THROW_IF((entry = MemoryAllocate(sizeof(SessionEntry))) == 0, kATErrNoMemory);
        MemoryClear(entry, sizeof(SessionEntry));
        entry->next = ctx->entries;
        ctx->entries = entry;
        entry->kind = kEntryKindSearch;
        entry->channel = channel;
    }
    THROW_IF(entry->kind != kEntryKindSearch, kATErrBadState);
    _ReggieSearchEnd(ctx, entry, 0);
    entry->updates++;
    entry->updatesSeen = 0;
    THROW_IF((entry->u.search.query = HashClone(record)) == 0, kATErrNoMemory);
    entry->recordType = type;
    s = HashLookup(record, "$KIND", 0);
    if (s != 0 && *s != 0)
        String2UpperCopySafe(entry->u.search.kindName, s, kSessionNameLen);
    else
        String2UpperCopySafe(entry->u.search.kindName, ctx->kind, kSessionNameLen);
    THROW_IF((entry->request = HashClone(record)) == 0, kATErrNoMemory);
    while (HashRemove(entry->request, "$KIND") != 0)
        ;
    THROW_ERR(HashInsert(entry->request, "$KIND", entry->u.search.kindName));
    if ((flags & kSearchNotify) != 0 && HashLookup(record, "NOTIFY", 0) == 0)
        THROW_ERR(HashAppend(entry->request, "NOTIFY", ""));
    s = HashLookup(record, "COUNT", 0);
    if (s != 0) {
        entry->u.search.finished = 1;
    } else if ((flags & kSearchCount) != 0) {
        THROW_ERR(HashAppend(entry->request, "COUNT", ""));
        entry->u.search.finished = 1;
    } else {
        s = HashLookup(record, "LIMIT", 0);
        if (s == 0)
            THROW_ERR(HashAppend(entry->request, "LIMIT", "100"));
    }
    if (ctx->mode != kModeTcp && ctx->hostId != 0)
        THROW_ERR(_ReggieHashInsertNumber(entry->request, "HOSTID", ctx->hostId));
    THROW_ERR(HashInsert(entry->request, "CXID", NextCXID(entry)));
    switch (type) {
    case kRecordHost:
        s = "HOST";
        break;
    case kRecordScore:
        s = "SCORE";
        break;
    case kRecordData:
        s = "DATA";
        break;
    }
    THROW_ERR(HashInsert(entry->request, "SEARCH", s));
    if (ctx->mode != kModeTcp)
        THROW_ERR(HashInsert(entry->request, "REGGIE", ""));
    THROW_ERR(_ReggieChannelPacket(ctx, entry));
done:
    if (err != 0 && entry != 0)
        _ReggieChannelClose(ctx, entry, 0);
    return err;
}

/* a found record's address, or its private one inside our own network */
unsigned char ReggieSearchAddress(void *ref, ULong channel, struct HashTable *record, NetAddress *address,
                                  ULong *natType)
{
    SessionContext *ctx = ref;
    NetAddress host;
    NetAddress own[kOwnAddresses];
    char text[kTextBytes];
    char *key;
    char *value;
    const char *publicText;
    const char *privateText;
    unsigned char found = 0;
    const char *network;
    char *token;
    ULong ip;
    ULong ownIp;
    char *next;
    ULong mask;
    ULong count;
    ULong j;
    ULong i;

    if (address != 0)
        AddressComposeEmpty(address);
    if (natType != 0)
        *natType = kNatUnknown;
    if (record == 0 || HashIndex(record, 1, &key, &value) == 0)
        goto done;
    publicText = HashLookup(record, "$ADDRESS", 0);
    privateText = HashLookup(record, "$PRIVATE", 0);
    network = HashLookup(record, "$NETWORK", 0);
    if (natType != 0 && network != 0) {
        *natType = _ReggieNetworkFromString(ctx, network);
        found = 1;
    }
    if (address != 0 && publicText != 0 && *publicText != 0 && SimpleResolve(0, publicText, &host) == 0) {
        AddressDuplicate(address, &host);
        AddressDecomposeTCPIP(&host, 0, &ip);
        AddressDecomposeTCPIP(&ctx->publicAddress, 0, &ownIp);
        if (ip == ownIp && privateText != 0 && *privateText != 0) {
            next = 0;
            count = NetworkStackGetAddressList(0, own, kOwnAddresses);
            for (i = 0; i < 2; i++) {
                mask = i != 0 ? 0xffff0000 : 0xffffff00;
                StringCopySafe(text, privateText, sizeof(text));
                while ((token = StringTokenize(text, ',', &next)) != 0) {
                    while (*token == ' ' || *token == '\t')
                        token++;
                    if (SimpleResolve(0, token, &host) != 0)
                        continue;
                    AddressDecomposeTCPIP(&host, 0, &ip);
                    for (j = 0; j < count; j++) {
                        AddressDecomposeTCPIP(&own[j], 0, &ownIp);
                        if ((ip & mask) == (ownIp & mask)) {
                            AddressDuplicate(address, &host);
                            if (natType != 0)
                                *natType = kNatDirect;
                            return true;
                        }
                    }
                }
            }
        }
        if (AddressIsEmpty(address) == 0)
            found = 1;
    }
done:
    return found;
}

/* a peer's NAT type from the records found, by address and port, else by the address alone */
// FUNCTION: EVNOVA 0x004f7c96
static ULong _ReggieSearchProbe(SessionContext *ctx, const NetAddress *address)
{
    char text[kTextBytes];
    int32_t err;
    SessionEntry *e;
    struct HashTable *t;
    const char *seen;
    char *sep;
    ULong i;

    err = 0;
    e = 0;
    t = 0;
    if (ctx->state == kSessionIdle)
        return kNatNone;
    AddressTranscribe(address, text);
    for (e = ctx->entries; e != 0; e = e->next) {
#if NOVA_VER <= 10008
        if (e->kind == kEntryKindSearch) {
#else
        if (e->kind == kEntryKindSearch && e->u.search.finished == 0) {
#endif
            for (i = 0; i < e->recordCount; i++) {
                t = e->records[i].table;
                if (t != 0 && (seen = HashLookup(t, "$ADDRESS", 0)) != 0 &&
                    StringCompare(seen, text) == 0) {
                    return _ReggieNetworkFromString(ctx, HashLookup(t, "$NETWORK", 0));
                }
            }
        }
    }
    sep = StringFindDelimiter(text, ":, ");
    if (sep != 0) {
        *sep = 0;
        for (e = ctx->entries; e != 0; e = e->next) {
#if NOVA_VER <= 10008
            if (e->kind == kEntryKindSearch) {
#else
            if (e->kind == kEntryKindSearch && e->u.search.finished == 0) {
#endif
                for (i = 0; i < e->recordCount; i++) {
                    t = e->records[i].table;
                    if (t != 0 && (seen = HashLookup(t, "$ADDRESS", 0)) != 0 &&
                        StringCompare(seen, text) == 0) {
                        return _ReggieNetworkFromString(ctx, HashLookup(t, "$NETWORK", 0));
                    }
                }
            }
        }
    }
    return kNatUnknown;
}

static int32_t _ReggieSearchTickle(SessionContext *ctx, SessionEntry *entry)
{
    int32_t err = 0;

    TRACE_ERR(_ReggieLookupTickle(ctx, entry));
    return err;
}

// FUNCTION: EVNOVA 0x004f7b7e
static int32_t _ReggieSearchEnd(SessionContext *ctx, SessionEntry *entry, unsigned char cancel)
{
    int32_t err;

    err = 0;
    if (cancel != 0) {
        THROW_ERR(_ReggieChannelCancel(ctx, entry));
        _ReggieLookupDispose(ctx, entry);
    } else {
        _ReggieLookupDispose(ctx, entry);
        if (entry->u.search.query != 0) {
            HashDispose(entry->u.search.query);
            entry->u.search.query = 0;
        }
        if (entry->request != 0) {
            HashDispose(entry->request);
            entry->request = 0;
        }
        entry->requestedAt = 0;
        entry->cancelledAt = 0;
        entry->retries = 0;
        entry->u.search.notified = 0;
        entry->u.search.finished = 0;
    }
done:
    if (cancel != 0 && err != 0)
        _ReggieSearchEnd(ctx, entry, 0);
    return err;
}

/* an ALLOW or BLOCK for each target, "*" for all; the first goes out, the rest wait */
// FUNCTION: EVNOVA 0x004f79b3
static int32_t _ReggieMessageFlush(SessionContext *ctx, SessionEntry *entry)
{
    int32_t err = 0;
    struct HashTable *t = 0;
    char *target;
    char *value;
    ULong i;

    for (i = 0; HashIndex(entry->u.messages.permissions, i, &target, &value) != 0; i++) {
        THROW_IF((t = HashCreate(kTableKind)) == 0, kATErrNoMemory);
        if (StringCompare(target, "*") != 0)
            THROW_ERR(HashInsert(t, "$TARGET", target));
        if (ctx->mode != kModeTcp && ctx->hostId != 0)
            THROW_ERR(_ReggieHashInsertNumber(t, "HOSTID", ctx->hostId));
        THROW_ERR(HashInsert(t, *value != 0 ? "BLOCK" : "ALLOW", ""));
        if (ctx->mode != kModeTcp)
            THROW_ERR(HashInsert(t, "REGGIE", ""));
        if (entry->requestedAt != 0) {
            THROW_ERR(_ReggieHashArrayPush(entry->u.messages.pending, t));
            t = 0;
        } else {
            THROW_ERR(HashAppend(t, "CXID", NextCXID(entry)));
            entry->request = t;
            t = 0;
            THROW_ERR(_ReggieChannelPacket(ctx, entry));
        }
    }
done:
    if (t != 0)
        HashDispose(t);
    return err;
}

static int32_t _ReggieMessageTickle(SessionContext *ctx, SessionEntry *entry)
{
    int32_t err = 0;

    ASSERT(ctx);
    ASSERT(entry);
    return err;
}

/* made on first use */
// FUNCTION: EVNOVA 0x004f78c3
static SessionEntry *_ReggieMessageChannel(SessionContext *ctx)
{
    int32_t err = 0;
    SessionEntry *entry = 0;
    ULong channel;

    for (entry = ctx->entries; entry != 0; entry = entry->next)
        if (entry->kind == kEntryKindMessages)
            return entry;
    if (entry == 0) {
        THROW_ERR(ReggieChannelOpen(ctx, &channel));
        THROW_IF((entry = MemoryAllocate(sizeof(SessionEntry))) == 0, kATErrNoMemory);
        MemoryClear(entry, sizeof(SessionEntry));
        entry->next = ctx->entries;
        ctx->entries = entry;
        entry->kind = kEntryKindMessages;
        entry->channel = channel;
        THROW_IF((entry->u.messages.received = IndirectAllocate(0)) == 0, kATErrNoMemory);
        THROW_IF((entry->u.messages.pending = IndirectAllocate(0)) == 0, kATErrNoMemory);
        THROW_IF((entry->u.messages.permissions = HashCreate(kPermissionsKind)) == 0, kATErrNoMemory);
    }
done:
    if (err != 0 && entry != 0)
        _ReggieChannelClose(ctx, entry, 0);
    return entry;
}

// FUNCTION: EVNOVA 0x004f77e9
static int32_t _ReggieMessageEnd(SessionContext *ctx, SessionEntry *entry)
{
    int32_t err;
    ULong i;
    ULong count;
    void **h;

    err = 0;
    if (entry->request != 0) {
        HashDispose(entry->request);
        entry->request = 0;
    }
    if (entry->u.messages.table != 0) {
        HashDispose(entry->u.messages.table);
        entry->u.messages.table = 0;
    }
    if (entry->u.messages.permissions != 0) {
        HashDispose(entry->u.messages.permissions);
        entry->u.messages.permissions = 0;
    }
    h = entry->u.messages.received;
    if (h != 0) {
        count = IndirectGetSize(h) / sizeof(struct HashTable *);
        for (i = 0; i < count; i++)
            if (((struct HashTable **)*h)[i] != 0)
                HashDispose(((struct HashTable **)*h)[i]);
        IndirectDeallocate(h);
        entry->u.messages.received = 0;
    }
    h = entry->u.messages.pending;
    if (h != 0) {
        count = IndirectGetSize(h) / sizeof(struct HashTable *);
        for (i = 0; i < count; i++)
            if (((struct HashTable **)*h)[i] != 0)
                HashDispose(((struct HashTable **)*h)[i]);
        IndirectDeallocate(h);
        entry->u.messages.pending = 0;
    }
    return err;
}

// FUNCTION: EVNOVA 0x004f7571
int32_t ReggieVersionBegin(void *ref, const char *name)
{
    SessionContext *ctx = ref;
    int32_t err = 0;
    int32_t result = 0;
    SessionEntry *entry = 0;
    ULong channel = 0;

#if NOVA_VER > 10008
    if (ctx != 0) {
#endif
        entry = _ReggieVersionChannel(ctx, name);
        if (entry == 0) {
            THROW_ERR(ReggieChannelOpen(ctx, &channel));
            THROW_IF((entry = MemoryAllocate(sizeof(SessionEntry))) == 0, kATErrNoMemory);
            MemoryClear(entry, sizeof(SessionEntry));
            entry->next = ctx->entries;
            ctx->entries = entry;
            entry->kind = kEntryKindVersion;
            entry->channel = channel;
            StringCopySafe(entry->u.version.name, name, kSessionNameLen);
            THROW_IF((entry->u.version.product = HashCreate(kTableKind)) == 0, kATErrNoMemory);
            THROW_ERR(HashInsert(entry->u.version.product, "$PRODUCT", entry->u.version.name));
        }
        THROW_IF((entry->request = HashCreate(kTableKind)) == 0, kATErrNoMemory); /* BUG: the one still open is lost */
        THROW_ERR(HashInsert(entry->request, "$PRODUCT", entry->u.version.name));
        if (ctx->mode != kModeTcp && ctx->hostId != 0)
            THROW_ERR(_ReggieHashInsertNumber(entry->request, "HOSTID", ctx->hostId));
        THROW_ERR(HashInsert(entry->request, "CXID", NextCXID(entry)));
        THROW_ERR(HashInsert(entry->request, "VERSION", ""));
        if (ctx->mode != kModeTcp)
            THROW_ERR(HashInsert(entry->request, "REGGIE", ""));
        THROW_ERR(_ReggieChannelPacket(ctx, entry));
#if NOVA_VER > 10008
    } else
        THROW_ERR(_ReggiePrivateVersion(name));
#endif
done:
    return err;
}

// FUNCTION: EVNOVA 0x004f7474
void *ReggieVersionCheck(void *ref, const char *name)
{
    SessionContext *ctx;
    SessionEntry *entry;
    VersionEntry *node;
    void *found;
    int32_t err;

    ctx = ref;
    err = 0;
    entry = 0;
    node = 0;
    found = 0;
#if NOVA_VER > 10008 /* 1.0.8 asks only through a session */
    if (ctx != 0) {
#endif
        ReggieTickle(ref);
        entry = _ReggieVersionChannel(ctx, name);
        if (entry != 0 && entry->u.version.product != 0)
            found = entry->u.version.product;
        else
            found = ctx->fallback;
#if NOVA_VER > 10008
        goto done;
    }
    _ReggiePrivateTickle();
    for (node = gVersionList; node != 0; node = node->next)
        if (StringCompare(node->name, name) == 0 && (found = node->product) != 0)
            goto done;
#endif
done:
    return found;
}

/* case and punctuation of the name are ignored */
static SessionEntry *_ReggieVersionChannel(SessionContext *ctx, const char *name)
{
    char copied[kSessionNameLen];
    char wanted[kSessionNameLen];
    char candidate[kSessionNameLen];
    SessionEntry *entry;
    int32_t err;

    err = 0;
    entry = 0;
    StringCopySafe(copied, name, kSessionNameLen);
    _ReggieFixProductName(wanted, copied);
    for (entry = ctx->entries; entry != 0; entry = entry->next)
        if (entry->kind == kEntryKindVersion) {
            _ReggieFixProductName(candidate, entry->u.version.name);
            if (StringCompare(wanted, candidate) == 0)
                return entry;
        }
    return 0;
}

static int32_t _ReggieVersionTickle(SessionContext *ctx, SessionEntry *entry)
{
    int32_t err = 0;

    ASSERT(ctx);
    ASSERT(entry);
    return err;
}

static int32_t _ReggieVersionEnd(SessionContext *ctx, SessionEntry *entry)
{
    int32_t err = 0;

    if (entry->request != 0) {
        HashDispose(entry->request);
        entry->request = 0;
    }
    if (entry->u.version.product != 0) {
        HashDispose(entry->u.version.product);
        entry->u.version.product = 0;
    }
    entry->u.version.name[0] = 0;
    return err;
}

/* how a local port looks from outside */
int32_t ReggieProbeBegin(void *ref, unsigned char tcp, const NetAddress *address)
{
    SessionContext *ctx = ref;
    int32_t err = 0;
    SessionEntry *entry = 0;
    ULong channel = 0;
    void **packet = 0;
    struct HashTable *table = 0;
    NetSocket *s;
    NetAddress mine;
    NetAddress local;
    unsigned short ownPort = 0;
    unsigned short port = 0;
    char text[kTextBytes];

    ASSERT(AddressToNetworkStack(address) == 0); /* stand-in: the call is read, the condition is ours */
    THROW_IF(AddressToNetworkStack(address) != 0, kATErrBadParameter);
    AddressDecomposeTCPIP(address, &port, 0);
    AddressComposeTCPIP(&local, port, 0);
    THROW_IF(port == 0, kATErrBadState);
    if (ctx->mode == kModeShared && tcp == 0 && DatagramGetAddress(ctx->socket, &mine) == 0) {
        AddressDecomposeTCPIP(&mine, &ownPort, 0);
        if (ownPort == port)
            goto done;
    }
    entry = _ReggieProbeChannel(ctx, tcp, port);
    if (entry == 0) {
        THROW_ERR(ReggieChannelOpen(ctx, &channel));
        THROW_IF((entry = MemoryAllocate(sizeof(SessionEntry))) == 0, kATErrNoMemory);
        MemoryClear(entry, sizeof(SessionEntry));
        entry->next = ctx->entries;
        ctx->entries = entry;
        entry->kind = kEntryKindProbe;
        entry->channel = channel;
        entry->u.probe.localPort = port;
        entry->u.probe.tcp = tcp;
    }
    if (entry->u.probe.socket == 0) {
        entry->u.probe.natType = kNatUnknown;
        THROW_ERR(QueueCreate(&entry->u.probe.freeList));
        THROW_ERR(QueueCreate(&entry->u.probe.recvList));
        if (tcp != 0) {
            THROW_ERR(NetworkQueueFill(&entry->u.probe.freeList, kListStream, 4, kChunkBytes));
            s = (NetSocket *)StreamCreate(0, 0, 0, &entry->u.probe.freeList, &entry->u.probe.freeList,
                                          &entry->u.probe.recvList, &entry->u.probe.recvList);
            THROW_IF(s == 0, kATErrNoMemory);
            THROW_ERR(StreamOpenServer(s, &local));
            entry->u.probe.socket = s;
        } else {
            THROW_ERR(NetworkQueueFill(&entry->u.probe.freeList, kListDatagram, 4, kPacketBytes));
            s = DatagramCreate(0, 0, 0, &entry->u.probe.freeList, &entry->u.probe.freeList,
                               &entry->u.probe.recvList, &entry->u.probe.recvList);
            THROW_IF(s == 0, kATErrNoMemory);
            THROW_ERR(DatagramOpen(s, &local));
            entry->u.probe.socket = s;
        }
    }
    if (tcp != 0) {
        THROW_IF((entry->request = HashCreate(kTableKind)) == 0, kATErrNoMemory);
        THROW_ERR(HashInsert(entry->request, "$PORT", StringFromNumber(text, port)));
        THROW_ERR(HashInsert(entry->request, "CXID", NextCXID(entry)));
        THROW_ERR(HashInsert(entry->request, "PROBE", "TCP"));
        if (ctx->mode != kModeTcp)
            THROW_ERR(HashInsert(entry->request, "REGGIE", ""));
        THROW_ERR(_ReggieChannelPacket(ctx, entry));
        entry->u.probe.startedAt = TimerGetTicks();
    } else {
        THROW_IF((table = HashCreate(kTableKind)) == 0, kATErrNoMemory);
        THROW_ERR(HashInsert(table, "CXID", NextCXID(entry)));
        THROW_ERR(HashInsert(table, "PROBE", "UDP"));
        THROW_ERR(HashInsert(table, "REGGIE", ""));
        THROW_IF((packet = HashSave(table)) == 0, kATErrNoMemory);
        THROW_ERR(SimpleSend(entry->u.probe.socket, &ctx->server, packet));
        if (AddressIsEmpty(&ctx->probe) == 0) {
            THROW_ERR(IndirectAppendData(packet, " SIMPLE", StringGetLength(" SIMPLE")));
            THROW_ERR(SimpleSend(entry->u.probe.socket, &ctx->probe, packet));
        }
        entry->u.probe.startedAt = TimerGetTicks();
    }
done:
    if (packet != 0)
        IndirectDeallocate(packet);
    if (table != 0)
        HashDispose(table);
    return err;
}

/* the NAT type of a local port; `out' gets its public address */
// FUNCTION: EVNOVA 0x004f72c5
ULong ReggieProbeCheck(void *ref, unsigned char tcp, const NetAddress *local,
                   NetAddress *out)
{
    SessionContext *ctx;
    NetAddress mine;
    SessionEntry *entry;
    NatRoute *route;
    unsigned short ownPort;
    unsigned short port;
    ULong nat;
    int32_t err;
    ULong ip;

    ctx = ref;
    err = 0;
    nat = kNatUnknown;
    entry = 0;
    route = 0;
    ip = 0;
    ownPort = 0;
    port = 0;
    ASSERT(AddressToNetworkStack(local) == 0);
    THROW_IF(AddressToNetworkStack(local) != 0, kATErrBadParameter);
    AddressDecomposeTCPIP(local, &port, 0);
    THROW_IF(port == 0, kATErrBadState);
    if (out != 0)
        AddressComposeEmpty(out);
    ReggieTickle(ref);
    if (ctx->mode == kModeShared && tcp == 0 && DatagramGetAddress(ctx->socket, &mine) == 0)
        AddressDecomposeTCPIP(&mine, &ownPort, 0);
    if (ctx->state == kSessionIdle) {
        nat = kNatNone;
        goto done;
    }
    if (tcp == 0 && ownPort == port) {
        nat = ctx->natType;
        if (out != 0)
            AddressDuplicate(out, &ctx->publicAddress);
        goto done;
    }
    if ((entry = _ReggieProbeChannel(ctx, tcp, port)) != 0) {
        nat = entry->u.probe.natType;
        if (out != 0)
            AddressDuplicate(out, &entry->u.probe.peer);
        goto done;
    }
    route = _ReggieFindMapping(port, ip, tcp);
    if (route != 0) {
        nat = route->natType;
        if (out != 0)
            AddressComposeTCPIP(out, route->port, route->ip);
    }
done:
    return nat;
}

/* how to meet a peer, by its NAT type and ours */
ULong ReggieProbePrejoin(void *ref, const NetAddress *local, const NetAddress *from)
{
    ULong method = kPrejoinNone;
    ULong peerNat = kNatUnknown;
    ULong nat = kNatUnknown;
    SessionContext *ctx = ref;
    int32_t err = 0;
    int32_t tcp = 0;
    NetAddress *mine = 0;

    ASSERT(ctx);
    ASSERT(local);
    ASSERT(from);
    nat = ReggieProbeCheck(ctx, tcp, local, mine);
    peerNat = _ReggieSearchProbe(ctx, from);
    method = ReggieProbePrejoinParam(nat, peerNat);
    return method;
}

// FUNCTION: EVNOVA 0x004f7223
ULong ReggieProbePrejoinParam(ULong nat, ULong peerNat)
{
    ULong method;
    int32_t err;

    method = kPrejoinNone;
    err = 0;
    switch (peerNat) {
    case kNatNone:
    case kNatUnknown:
        method = kPrejoinNone;
        break;
    case kNatRestrictive:
        switch (nat) {
        case kNatNone:
        case kNatUnknown:
            method = kPrejoinNone;
            break;
        case kNatRestrictive:
        case kNatConsistent:
            method = kPrejoinBlocked;
            break;
        case kNatProtective:
        case kNatPermissive:
        case kNatDirect:
            method = kPrejoinInvite;
            break;
        }
        break;
    case kNatConsistent:
        switch (nat) {
        case kNatNone:
        case kNatUnknown:
            method = kPrejoinNone;
            break;
        case kNatRestrictive:
            method = kPrejoinBlocked;
            break;
        case kNatConsistent:
            method = kPrejoinMatch;
            break;
        case kNatProtective:
        case kNatPermissive:
        case kNatDirect:
            method = kPrejoinInvite;
            break;
        }
        break;
    case kNatProtective:
        switch (nat) {
        case kNatNone:
        case kNatUnknown:
            method = kPrejoinNone;
            break;
        case kNatRestrictive:
        case kNatConsistent:
        case kNatProtective:
        case kNatPermissive:
        case kNatDirect:
            method = kPrejoinMatch;
            break;
        }
        break;
    case kNatPermissive:
    case kNatDirect:
        switch (nat) {
        case kNatNone:
        case kNatUnknown:
            method = kPrejoinNone;
            break;
        case kNatRestrictive:
        case kNatConsistent:
        case kNatProtective:
        case kNatPermissive:
        case kNatDirect:
            method = kPrejoinNone;
            break;
        }
        break;
    }
    return method;
}

/* by the two NAT types: a PING with a low TTL and an INVITE, or a MATCH */
// FUNCTION: EVNOVA 0x004f705c
static unsigned char _ReggieProbePrejoin(NetSocket *s, const NetAddress *local, const NetAddress *from)
{
    NetAddress mine;
    SessionContext *ctx;
    ULong ttl;
    ULong method;
    void **h;
    unsigned char handled;
    int32_t err;
    const char *text;

    method = kPrejoinNone;
    err = 0;
    ctx = 0;
    h = 0;
    handled = 0;
    for (ctx = gReggieList; ctx != 0; ctx = ctx->next) {
        if (ctx->socket == s) {
            method = ReggieProbePrejoin(ctx, local, from);
            break;
        }
    }
    if (method == kPrejoinInvite) {
        text = "REGGIE RESULT PING";
        ttl = 60;
        h = IndirectInitialize(text, StringGetLength(text));
        if (h != 0) {
            TRACE_ERR(DatagramControl(ctx->socket, &ttl, kOptionIpTtl, kPunchTtl));
            TRACE_ERR(SimpleSend(s, from, h));
            TRACE_ERR(DatagramControl(ctx->socket, 0, kOptionIpTtl, ttl));
        }
        ReggieProbeCheck(ctx, 0, local, &mine);
        TRACE_ERR(ReggieInviteBegin(ctx, 0, &mine, from));
        handled = 1;
    } else if (method == kPrejoinMatch) {
        ReggieProbeCheck(ctx, 0, local, &mine);
        TRACE_ERR(ReggieMatchBegin(ctx, &mine, from));
        handled = 0;
        SystemWait(1000);
    }
    if (h != 0)
        IndirectDeallocate(h);
    return handled;
}

/* the probe of the port with this public address */
static SessionEntry *_ReggieProbeAddress(SessionContext *ctx, const NetAddress *address)
{
    int32_t err = 0;
    SessionEntry *entry = 0;

    for (entry = ctx->entries; entry != 0; entry = entry->next)
        if (entry->kind == kEntryKindProbe && AddressCompare(&entry->u.probe.peer, address) != 0)
            return entry;
    return 0;
}

/* the probe of a local port */
static SessionEntry *_ReggieProbeChannel(SessionContext *ctx, unsigned char tcp, unsigned short port)
{
    int32_t err = 0;
    SessionEntry *entry = 0;

    for (entry = ctx->entries; entry != 0; entry = entry->next)
        if (entry->kind == kEntryKindProbe && entry->u.probe.localPort == port &&
            entry->u.probe.tcp == tcp)
            return entry;
    return 0;
}

/* a UDP answer is a PROBE result, a TCP connection means kNatDirect; after 5 s the probe gives up */
// FUNCTION: EVNOVA 0x004f6dc1
static int32_t _ReggieProbeTickle(SessionContext *ctx, SessionEntry *entry)
{
    int32_t err;
    unsigned char timedOut;
    NetPacket *packet;
    void **message;
    struct HashTable *table;
    unsigned short localPort;
    unsigned short port;
    ULong ip;

    err = 0;
    timedOut = 0;
    message = 0;
    table = 0;
    packet = 0;
    if (entry->u.probe.socket == 0)
        goto done;
    if (entry->u.probe.tcp == 0 && QueueIsEmpty(&entry->u.probe.recvList) == 0) {
        while ((packet = QueueRemove(&entry->u.probe.recvList)) != 0) {
            THROW_ERR(_ReggiePacketDecode(packet->data, packet->length, 0, 1, &message));
            THROW_ERR(_ReggiePacketExtract(message, &table));
            THROW_ERR(_ReggieRecv_RESULT_PROBE(ctx, entry, table, &packet->address));
            QueueInsert(&entry->u.probe.freeList, &packet->link);
            packet = 0;
            IndirectDeallocate(message);
            message = 0;
            HashDispose(table);
            table = 0;
        }
    } else if (entry->u.probe.tcp != 0 && EndpointGetStatus(entry->u.probe.socket) == kStateAccepting) {
        TRACE_ERR(StreamAcceptServer(entry->u.probe.socket, 0));
        entry->u.probe.natType = kNatDirect;
        _ReggieMakeCallback(ctx, entry, kReggieEventNat);
    } else {
        if (TimerGetTicks() - entry->u.probe.startedAt >= TimerGetTickRate() * 5) {
            if (entry->u.probe.natType < kNatRestrictive)
                entry->u.probe.natType = kNatRestrictive;
            timedOut = 1;
            _ReggieMakeCallback(ctx, entry, kReggieEventNat);
        }
    }
    if (timedOut != 0 || entry->u.probe.natType == kNatDirect) {
        if (entry->u.probe.tcp != 0) {
            localPort = 0;
            port = 0;
            ip = 0;
            localPort = entry->u.probe.localPort;
            AddressDecomposeTCPIP(&entry->u.probe.peer, &port, &ip);
            THROW_IF(_ReggieAddMapping(localPort, port, ip, entry->u.probe.natType, 1) == 0, kATErrNoMemory);
        }
        _ReggieProbeEnd(ctx, entry);
    }
done:
    if (packet != 0)
        QueueInsert(&entry->u.probe.freeList, &packet->link);
    if (message != 0)
        IndirectDeallocate(message);
    if (table != 0)
        HashDispose(table);
    return err;
}

/* our NAT type, by where the answer came from and by the address the server saw */
// FUNCTION: EVNOVA 0x004f6a47
static void _ReggieProbeUpdate(SessionContext *ctx, SessionEntry *entry, const NetAddress *from,
                  const char *seen)
{
    int32_t err = 0;
    unsigned short serverPort = 0, fromPort = 0;
    ULong serverIp = 0, fromIp = 0;
    NetAddress seenAddress;
    NetAddress seenHost;
    ULong nat;
    ULong old;

    nat = kNatUnknown;
    old = kNatUnknown;
    AddressDecomposeTCPIP(&ctx->server, &serverPort, &serverIp);
    AddressDecomposeTCPIP(from, &fromPort, &fromIp);
    if (seen != 0) {
        TRACE_ERR(SimpleResolve(0, seen, &seenAddress));
        if (err != 0)
            seen = 0;
        err = 0;
    }
    if (AddressCompare(&ctx->probe, from) != 0) {
        nat = kNatRestrictive;
        if (seen != 0 &&
            AddressCompare(entry != 0 ? &entry->u.probe.peer : &ctx->publicAddress,
                         &seenAddress) != 0) {
            if (entry != 0 && entry->u.probe.portMapped != 0)
                nat = kNatProtective;
            else if (entry == 0 && ctx->portMapped != 0)
                nat = kNatProtective;
            else
                nat = kNatConsistent;
        }
    } else if (fromIp != serverIp) {
        nat = kNatPermissive;
        if (seen != 0) {
            NetAddress own[kOwnAddresses];
            ULong ip;
            ULong count;
            ULong i;

            AddressDecomposeTCPIP(&seenAddress, 0, &ip);
            AddressComposeTCPIP(&seenHost, 0, ip);
            count = NetworkStackGetAddressList(0, own, kOwnAddresses);
            for (i = 0; i < count; i++)
                if (AddressCompare(&seenHost, &own[i]) != 0)
                    break;
            if (i < count)
                nat = kNatDirect;
        }
    } else if (fromPort != serverPort) {
        nat = kNatRestrictive;
        if (entry != 0)
            entry->u.probe.portMapped = 1;
        else
            ctx->portMapped = 1;
    } else {
        nat = kNatRestrictive;
        if (seen != 0)
            AddressDuplicate(entry != 0 ? &entry->u.probe.peer : &ctx->publicAddress,
                         &seenAddress);
    }
    if (entry != 0) {
        old = entry->u.probe.natType;
        if (nat > old)
            entry->u.probe.natType = nat;
    } else {
        old = ctx->natType;
        if (nat > old)
            ctx->natType = nat;
    }
    if (nat > old) {
        NetAddress remote;
        NetAddress local;
        unsigned short localPort;
        unsigned short seenPort;
        ULong seenIp;

        localPort = 0;
        seenPort = 0;
        seenIp = 0;
        if (entry != 0) {
            localPort = entry->u.probe.localPort;
        } else if (ctx->mode == kModeTcp) {
            StreamGetAddress(ctx->socket, &local, &remote);
            AddressDecomposeTCPIP(&local, &localPort, 0);
        } else {
            DatagramGetAddress(ctx->socket, &local);
            AddressDecomposeTCPIP(&local, &localPort, 0);
        }
        AddressDecomposeTCPIP(&seenAddress, &seenPort, &seenIp); /* BUG: seenAddress is unset when seen is 0 */
        THROW_IF(_ReggieAddMapping(localPort, seenPort, seenIp, nat, 0) == 0, kATErrNoMemory);
        THROW_ERR(_ReggieReinsert(ctx));
        _ReggieMakeCallback(ctx, entry, kReggieEventNat);
    }
done:
    return;
}

/* our address has changed */
// FUNCTION: EVNOVA 0x004f69d1
static int32_t _ReggieReinsert(SessionContext *ctx)
{
    int32_t err;
    struct HashTable *copy;
    SessionEntry *entry;

    err = 0;
    copy = 0;
    entry = 0;
    for (entry = ctx->entries; entry != 0; entry = entry->next) {
        if (entry->kind == kEntryKindInsert && entry->recordType == kRecordHost) {
            THROW_IF((copy = HashClone(entry->u.search.query)) == 0, kATErrNoMemory);
            THROW_ERR(ReggieInsertBegin(ctx, entry->channel, entry->recordType, copy));
            HashDispose(copy);
            copy = 0;
        }
    }
done:
    if (copy != 0)
        HashDispose(copy);
    return err;
}

// FUNCTION: EVNOVA 0x004f6940
static int32_t _ReggieProbeEnd(SessionContext *ctx, SessionEntry *entry)
{
    NetSocket *s;
    int32_t err;

    err = 0;
    s = entry->u.probe.socket;
    if (s != 0) {
        if (entry->u.probe.tcp != 0) {
            StreamClose(s, 0);
            StreamDispose(entry->u.probe.socket);
        } else {
            DatagramClose(s, 0);
            DatagramDispose(entry->u.probe.socket);
        }
        entry->u.probe.socket = 0;
        QueueEmpty(&entry->u.probe.recvList);
        QueueDispose(&entry->u.probe.recvList);
        QueueEmpty(&entry->u.probe.freeList);
        QueueDispose(&entry->u.probe.freeList);
    }
    entry->u.probe.startedAt = 0;
    return 0;
}

int32_t ReggieMatchBegin(void *ref, const NetAddress *local, const NetAddress *remote)
{
    return _ReggieMatchBegin(ref, kEntryKindMatch, 0, local, remote);
}

int32_t ReggieInviteBegin(void *ref, unsigned char tcp, const NetAddress *local, const NetAddress *remote)
{
    return _ReggieMatchBegin(ref, kEntryKindInvite, tcp, local, remote);
}

// FUNCTION: EVNOVA 0x004f66b7
static int32_t _ReggieMatchBegin(void *ref, ULong kind, unsigned char tcp, const NetAddress *local,
                  const NetAddress *remote)
{
    SessionContext *ctx = ref;
    int32_t err = 0;
    int32_t result = 0;
    SessionEntry *entry = 0;
    ULong channel = 0;
    char text[kTextBytes];

    if (ctx->mode == kModeShared && (local == 0 || AddressIsEmpty(local) != 0))
        local = &ctx->publicAddress;
    ASSERT(local && !AddressIsEmpty(local));
    ASSERT(remote && !AddressIsEmpty(remote));
    THROW_ERR(ReggieChannelOpen(ctx, &channel));
    THROW_IF((entry = MemoryAllocate(sizeof(SessionEntry))) == 0, kATErrNoMemory);
    MemoryClear(entry, sizeof(SessionEntry));
    /* BUG: listed before the request is built, so a failure below leaves it on the list */
    entry->next = ctx->entries;
    ctx->entries = entry;
    entry->kind = kind;
    entry->channel = channel;
    entry->u.invite.incoming = 0;
    /* BUG: always tcp, whatever the caller asked for */
    entry->u.invite.tcp = 1;
    AddressDuplicate(&entry->u.invite.local, local);
    AddressDuplicate(&entry->u.invite.remote, remote);
    THROW_IF((entry->request = HashCreate(kTableKind)) == 0, kATErrNoMemory);
    if (kind == kEntryKindMatch)
        THROW_ERR(HashInsert(entry->request, "$METHOD", tcp != 0 ? "TCP" : "UDP"));
    AddressTranscribe(remote, text);
    THROW_ERR(HashInsert(entry->request, "$TARGET", text));
    AddressTranscribe(local, text);
    THROW_ERR(HashInsert(entry->request, "$SENDER", text));
    if (ctx->mode != kModeTcp && ctx->hostId != 0)
        THROW_ERR(_ReggieHashInsertNumber(entry->request, "HOSTID", ctx->hostId));
    THROW_ERR(HashInsert(entry->request, "CXID", NextCXID(entry)));
    THROW_ERR(HashInsert(entry->request, kind == kEntryKindMatch ? "MATCH" : "INVITE", "REQUEST"));
    if (ctx->mode != kModeTcp)
        THROW_ERR(HashInsert(entry->request, "REGGIE", ""));
    THROW_ERR(_ReggieChannelPacket(ctx, entry));
done:
    return err;
}

/* for a MATCH or INVITE that came in */
// FUNCTION: EVNOVA 0x004f6601
static SessionEntry *_ReggieMatchChannel(SessionContext *ctx, int32_t kind, unsigned char tcp,
                           const NetAddress *local, const NetAddress *remote)
{
    ULong channel;
    int32_t err;
    SessionEntry *entry;

    err = 0;
    entry = 0;
    THROW_ERR(ReggieChannelOpen(ctx, &channel));
    THROW_IF((entry = MemoryAllocate(sizeof(SessionEntry))) == 0, kATErrNoMemory);
    MemoryClear(entry, sizeof(SessionEntry));
    entry->next = ctx->entries;
    ctx->entries = entry;
    entry->kind = kind;
    entry->channel = channel;
    entry->u.invite.incoming = 1;
    entry->u.invite.tcp = tcp;
    AddressDuplicate(&entry->u.invite.local, local);
    AddressDuplicate(&entry->u.invite.remote, remote);
done:
    if (err != 0 && entry != 0)
        _ReggieChannelClose(ctx, entry, 0);
    return entry;
}

static int32_t _ReggieMatchTickle(SessionContext *ctx, SessionEntry *entry)
{
    int32_t err = 0;

    ASSERT(ctx && entry); /* stand-in: some check stands here, this one is ours */
    return err;
}

static int32_t _ReggieMatchEnd(SessionContext *ctx, SessionEntry *entry)
{
    int32_t err = 0;

    ASSERT(ctx);
    ASSERT(entry);
    return err;
}

// FUNCTION: EVNOVA 0x004f643e
static int32_t _ReggieRecv_INVITE(SessionContext *ctx, SessionEntry *entry, struct HashTable *request)
{
    const char *result;
    NetAddress target;
    NetAddress sender;
    int32_t err;
    struct HashTable *reply;
    const char *s;
    unsigned char tcp;

    err = 0;
    reply = 0;
    result = "";
    tcp = 0;
    if ((s = HashLookup(request, "$SENDER", 0)) == 0 || SimpleResolve(0, s, &sender) != 0)
        result = "Invalid $SENDER in INVITE packet";
    else if ((s = HashLookup(request, "$TARGET", 0)) == 0 || SimpleResolve(0, s, &target) != 0)
        result = "Invalid $TARGET in INVITE packet";
    else {
        if ((s = HashLookup(request, "$METHOD", 0)) != 0 && StringCompare(s, "TCP") == 0)
            tcp = 1;
        THROW_IF((entry = _ReggieMatchChannel(ctx, kEntryKindInvite, tcp, &target, &sender)) == 0,
                 kATErrNoMemory);
    }
    THROW_IF((reply = HashClone(request)) == 0, kATErrNoMemory);
    THROW_ERR(HashInsert(reply, "RESULT", result));
    if (ctx->mode != kModeTcp)
        THROW_ERR(HashInsert(reply, "REGGIE", ""));
    THROW_ERR(_ReggieSendHash(ctx, reply));
    /* BUG: an invalid packet leaves entry the dispatcher's CXID entry, so this still fires */
    if (entry != 0)
        _ReggieMakeCallback(ctx, 0, kReggieEventInvite);
    if (ctx->mode == kModeShared && gNT_InvitedProc != 0)
        THROW_ERR(gNT_InvitedProc(ctx->socket, &sender)); /* BUG: sender may be unset */
done:
    if (reply != 0)
        HashDispose(reply);
    return err;
}

// FUNCTION: EVNOVA 0x004f62b4
static int32_t _ReggieRecv_MATCH(SessionContext *ctx, SessionEntry *entry, struct HashTable *request)
{
    int32_t err;
    NetAddress target;
    NetAddress sender;
    struct HashTable *reply;
    const char *result;
    const char *s;
    const char *t;
    unsigned char tcp;

    err = 0;
    reply = 0;
    result = "";
    tcp = 0;
    if ((s = HashLookup(request, "$SENDER", 0)) == 0 || SimpleResolve(0, s, &sender) != 0)
        result = "Invalid $SENDER in MATCH packet";
    else if ((t = HashLookup(request, "$TARGET", 0)) == 0 || SimpleResolve(0, t, &target) != 0)
        result = "Invalid $TARGET in MATCH packet";
    else
        THROW_IF((entry = _ReggieMatchChannel(ctx, kEntryKindMatch, tcp, &target, &sender)) == 0,
                 kATErrNoMemory);
    THROW_IF((reply = HashClone(request)) == 0, kATErrNoMemory);
    THROW_ERR(HashInsert(reply, "RESULT", result));
    if (ctx->mode != kModeTcp)
        THROW_ERR(HashInsert(reply, "REGGIE", ""));
    THROW_ERR(_ReggieSendHash(ctx, reply));
    /* BUG: an invalid packet leaves entry the dispatcher's CXID entry, so this still fires */
    if (entry != 0)
        _ReggieMakeCallback(ctx, 0, kReggieEventMatch);
    if (ctx->mode == kModeShared && gNT_MatchedProc != 0)
        THROW_ERR(gNT_MatchedProc(ctx->socket, &sender)); /* BUG: sender may be unset */
done:
    if (reply != 0)
        HashDispose(reply);
    return err;
}

/* queued once for each CXID */
// FUNCTION: EVNOVA 0x004f60c6
static int32_t _ReggieRecv_MESSAGE(SessionContext *ctx, SessionEntry *entry, struct HashTable *request)
{
    int32_t err;
    struct HashTable *reply;
    struct HashTable *copy;
    const char *cxid;

    err = 0;
    reply = 0;
    copy = 0;
    THROW_IF((entry = _ReggieMessageChannel(ctx)) == 0, kATErrNoMemory);
    cxid = HashLookup(request, "CXID", 0);
    if (cxid == 0 || StringCompare(cxid, entry->u.messages.lastCxid) != 0) {
        THROW_IF((copy = HashClone(request)) == 0, kATErrNoMemory);
        THROW_ERR(_ReggieHashArrayPush(entry->u.messages.received, copy));
        /* BUG: without a CXID this copies from a null pointer */
        StringCopySafe(entry->u.messages.lastCxid, cxid, kSessionNameLen);
        while (HashRemove(copy, "MESSAGE") != 0)
            ;
        while (HashRemove(copy, "CXID") != 0)
            ;
        copy = 0;
        _ReggieMakeCallback(ctx, 0, kReggieEventMessage);
    }
    THROW_IF((reply = HashClone(request)) == 0, kATErrNoMemory);
    _ReggieStripFields(reply);
    THROW_ERR(HashInsert(reply, "RESULT", ""));
    if (ctx->mode != kModeTcp)
        THROW_ERR(HashInsert(reply, "REGGIE", ""));
    THROW_ERR(_ReggieSendHash(ctx, reply));
    ctx->sentAt = TimerGetElapsedSeconds();
done:
    if (reply != 0)
        HashDispose(reply);
    if (copy != 0)
        HashDispose(copy);
    return err;
}

// FUNCTION: EVNOVA 0x004f5fb8
static int32_t _ReggieRecv_NOTIFY(SessionContext *ctx, SessionEntry *entry, struct HashTable *request)
{
    struct HashTable *reply;
    const char *s;
    int32_t err;

    err = 0;
    reply = 0;
    if (entry == 0 || entry->kind != kEntryKindSearch)
        goto done;
    s = HashLookup(request, "CXID", 0);
    if (s != 0 && *s != 0 && StringCompare(s, entry->idText) == 0) {
        entry->u.search.notified = 1;
        entry->updates++;
        _ReggieMakeCallback(ctx, entry, kReggieEventNotified);
    }
    THROW_IF((reply = HashClone(request)) == 0, kATErrNoMemory);
    THROW_ERR(HashInsert(reply, "RESULT", ""));
    if (ctx->mode != kModeTcp)
        THROW_ERR(HashInsert(reply, "REGGIE", ""));
    THROW_ERR(_ReggieSendHash(ctx, reply));
    ctx->sentAt = TimerGetElapsedSeconds();
done:
    if (reply != 0)
        HashDispose(reply);
    return err;
}

// FUNCTION: EVNOVA 0x004f5f33
static int32_t _ReggieRecv_PING(SessionContext *ctx, SessionEntry *entry, struct HashTable *request)
{
    int32_t err;
    struct HashTable *reply;

    err = 0;
    reply = 0;
    THROW_IF((reply = HashClone(request)) == 0, kATErrNoMemory);
    THROW_ERR(HashInsert(reply, "RESULT", ""));
    if (ctx->mode != kModeTcp)
        THROW_ERR(HashInsert(reply, "REGGIE", ""));
    THROW_ERR(_ReggieSendHash(ctx, reply));
    ctx->sentAt = TimerGetElapsedSeconds();
done:
    if (reply != 0)
        HashDispose(reply);
    return err;
}

/* for ALLOW as well; the next waiting request goes out */
// FUNCTION: EVNOVA 0x004f5d7d
static int32_t _ReggieRecv_RESULT_BLOCK(SessionContext *ctx, SessionEntry *entry, struct HashTable *reply)
{
    char *key;
    char *s;
    unsigned char block;
    int32_t result;
    int32_t err;

    err = 0;
    block = 0;
    result = 0;
    /* BUG: whether the answer was BLOCK is worked out and never used */
    block = HashIndex(reply, 0, &key, &s) != 0 && !StringCompare(key, "BLOCK");
    if (entry == 0 || entry->kind != kEntryKindMessages || entry->requestedAt == 0)
        goto done;
    s = HashLookup(reply, "CXID", 0);
    if (s == 0 || *s == 0 || StringCompare(s, entry->idText) != 0)
        goto done;
    s = HashLookup(reply, "RESULT", 0);
    if (entry->request != 0) {
        HashDispose(entry->request);
        entry->request = 0;
    }
    entry->requestedAt = 0;
    entry->cancelledAt = 0;
    if ((entry->request = _ReggieHashArrayPop(entry->u.messages.pending)) != 0) {
        THROW_ERR(HashInsert(entry->request, "CXID", NextCXID(entry)));
        THROW_ERR(_ReggieChannelPacket(ctx, entry));
    }
done:
    return err;
}

// FUNCTION: EVNOVA 0x004f5cec
static int32_t _ReggieRecv_RESULT_CANCEL(SessionContext *ctx, SessionEntry *entry, struct HashTable *reply)
{
    int32_t err;
    const char *s;
    const char *result;

    err = 0;
    result = 0;
    if (entry != 0 && entry->cancelledAt != 0) {
        s = HashLookup(reply, "CXID", 0);
        if (s != 0 && *s != 0 && StringCompare(s, entry->idText) == 0) {
            s = HashLookup(reply, "RESULT", 0); /* whatever the answer, the request is closed */
            if (s != 0 && *s != 0) {
                _ReggieChannelClose(ctx, entry, 0);
            } else {
                if (entry != 0 && entry->cancelledAt != 0)
                    _ReggieChannelClose(ctx, entry, 0);
            }
        }
    }
    return err;
}

// FUNCTION: EVNOVA 0x004f5b48
static int32_t _ReggieRecv_RESULT_HELLO(SessionContext *ctx, SessionEntry *entry, struct HashTable *reply)
{
    int32_t err = 0;
    void *packet = 0;
    const char *s;
    int32_t result;
    const char *text;

    if (ctx->state != kSessionHelloSent)
        goto done;
    s = HashLookup(reply, "RESULT", 0);
    if (s != 0 && *s != 0) {
        _ReggieServerRefused(ctx, s);
        goto done;
    }
    _ReggieServerOnline(ctx, HashLookup(reply, "$INSTANCE", 0), HashLookup(reply, "$MOTD", 0),
                 HashLookup(reply, "$MOTD$URL", 0), HashLookup(reply, "$PROBE", 0),
                 HashLookup(reply, "$ADDRESS", 0), _ReggieHashLookupNumber(reply, "$HOSTID", 0),
                 _ReggieHashLookupNumber(reply, "$TIME", 0));
    if (ctx->natType <= kNatRestrictive && ctx->mode == kModeShared &&
        AddressIsEmpty(&ctx->probe) == 0) {
        text = "REGGIE PROBE=UDP SIMPLE";
        THROW_IF((packet = IndirectInitialize(text, StringGetLength(text))) == 0, kATErrNoMemory);
        THROW_ERR(SimpleSend(ctx->socket, &ctx->probe, packet));
        THROW_ERR(SimpleSend(ctx->socket, &ctx->probe, packet));
    }
done:
    if (packet != 0)
        IndirectDeallocate(packet);
    result = err;
    return result;
}

// FUNCTION: EVNOVA 0x004f5a51
static int32_t _ReggieRecv_RESULT_INSERT(SessionContext *ctx, SessionEntry *entry, struct HashTable *reply)
{
    const char *s;
    int32_t err;

    err = 0;
    if (entry != 0 && entry->kind == kEntryKindInsert && entry->requestedAt != 0) {
        s = HashLookup(reply, "CXID", 0);
        if (s != 0 && *s != 0 && StringCompare(s, entry->idText) == 0) {
            s = HashLookup(reply, "RESULT", 0);
            if (s != 0 && *s != 0) {
                _ReggieInsertEnd(ctx, entry, 0);
            } else {
                _ReggieMakeCallback(ctx, entry, kReggieEventInserted);
                if (entry->request != 0) {
                    HashDispose(entry->request);
                    entry->request = 0;
                }
                entry->requestedAt = 0;
                entry->cancelledAt = 0;
            }
        }
    }
    return err;
}

// FUNCTION: EVNOVA 0x004f59b2
static int32_t _ReggieRecv_RESULT_INVITE(SessionContext *ctx, SessionEntry *entry, struct HashTable *reply)
{
    const char *s;
    const char *result;
    int32_t err;

    result = 0;
    err = 0;
    if (entry != 0 && entry->kind == kEntryKindInvite && entry->requestedAt != 0) {
        s = HashLookup(reply, "CXID", 0);
        if (s != 0 && *s != 0 && StringCompare(s, entry->idText) == 0) {
            s = HashLookup(reply, "RESULT", 0);
            if (entry->request != 0) {
                HashDispose(entry->request);
                entry->request = 0;
            }
            entry->requestedAt = 0;
            entry->cancelledAt = 0;
            _ReggieChannelClose(ctx, entry, 0);
        }
    }
    return err;
}

/* one record: only its $ keys stay, and its times move to our clock */
// FUNCTION: EVNOVA 0x004f578e
static int32_t _ReggieRecv_RESULT_LOOKUP(SessionContext *ctx, SessionEntry *entry, struct HashTable *reply)
{
    char kindName[kSessionNameLen];
    const char *s;
    int32_t err;
    struct HashTable *copy;
    ULong index;

    err = 0;
    copy = 0;
    if (entry == 0 || entry->kind != kEntryKindSearch || entry->records == 0)
        goto done;
    s = HashLookup(reply, "CXID", 0);
    if (s == 0 || *s == 0 || StringCompare(s, entry->idText) != 0)
        goto done;
    s = HashLookup(reply, "RESULT", 0);
    if (s != 0 && *s != 0) {
        _ReggieSearchEnd(ctx, entry, 0);
        goto done;
    }
    if (HashLookup(reply, "$KIND", 0) == 0 || HashLookup(reply, "$UNIQUEID", 0) == 0)
        goto done;
    s = HashLookup(reply, "$KIND", 0);
    StringCopySafe(kindName, s, sizeof(kindName));
    if (StringCompare(kindName, entry->u.search.kindName) != 0)
        goto done;
    index = _ReggieHashLookupNumber(reply, "RECORD", 0) - 1;
    if (index >= entry->recordCount)
        goto done;
    _ReggieStripCommands(reply);
    THROW_ERR(_ReggieHashTimestamp(reply, 1, ctx->clockOffset));
    THROW_IF((copy = HashClone(reply)) == 0, kATErrNoMemory);
    _ReggieLookupResult(ctx, entry, copy, index);
    copy = 0;
done:
    if (copy != 0)
        HashDispose(copy);
    return err;
}

// FUNCTION: EVNOVA 0x004f56ef
static int32_t _ReggieRecv_RESULT_MATCH(SessionContext *ctx, SessionEntry *entry, struct HashTable *reply)
{
    const char *s;
    const char *result;
    int32_t err;

    result = 0;
    err = 0;
    if (entry != 0 && entry->kind == kEntryKindMatch && entry->requestedAt != 0) {
        s = HashLookup(reply, "CXID", 0);
        if (s != 0 && *s != 0 && StringCompare(s, entry->idText) == 0) {
            s = HashLookup(reply, "RESULT", 0);
            if (entry->request != 0) {
                HashDispose(entry->request);
                entry->request = 0;
            }
            entry->requestedAt = 0;
            entry->cancelledAt = 0;
            _ReggieChannelClose(ctx, entry, 0);
        }
    }
    return err;
}

/* the next waiting request goes out */
// FUNCTION: EVNOVA 0x004f5583
static int32_t _ReggieRecv_RESULT_MESSAGE(SessionContext *ctx, SessionEntry *entry, struct HashTable *reply)
{
    const char *s;
    int32_t result;
    int32_t err;

    err = 0;
    result = 0;
    if (entry == 0 || entry->kind != kEntryKindMessages || entry->requestedAt == 0)
        goto done;
    s = HashLookup(reply, "CXID", 0);
    if (s == 0 || *s == 0 || StringCompare(s, entry->idText) != 0)
        goto done;
    s = HashLookup(reply, "RESULT", 0);
    if (entry->request != 0) {
        HashDispose(entry->request);
        entry->request = 0;
    }
    entry->requestedAt = 0;
    entry->cancelledAt = 0;
    if ((entry->request = _ReggieHashArrayPop(entry->u.messages.pending)) != 0) {
        THROW_ERR(HashAppend(entry->request, "CXID", NextCXID(entry)));
        THROW_ERR(_ReggieChannelPacket(ctx, entry));
    }
done:
    return err;
}

static int32_t _ReggieRecv_RESULT_PING(SessionContext *ctx, SessionEntry *entry, struct HashTable *reply)
{
    int32_t err = 0;
    const char *s;

    s = HashLookup(reply, "$INSTANCE", 0);
    if (s != 0 && *s != 0 && ctx->instance[0] != 0 && StringCompare(s, ctx->instance) != 0) {
        _ReggieServerOffline(ctx, "Server has been restarted");
        ctx->receivedAt = ctx->stateAt = 1;
    }
    return err;
}

// FUNCTION: EVNOVA 0x004f54f6
static int32_t _ReggieRecv_RESULT_PROBE(SessionContext *ctx, SessionEntry *entry, struct HashTable *reply,
                  const NetAddress *from)
{
    const char *s;
    int32_t err;

    err = 0;
    s = HashLookup(reply, "RESULT", 0);
    if (s != 0 && *s != 0) {
        if (entry != 0)
            _ReggieProbeEnd(ctx, entry);
        goto done;
    }
    _ReggieProbeUpdate(ctx, entry, from, HashLookup(reply, "$ADDRESS", 0));
    if (entry == 0)
        goto done;
    if (entry->request != 0) {
        HashDispose(entry->request);
        entry->request = 0;
    }
    entry->requestedAt = 0;
    entry->cancelledAt = 0;
done:
    return err;
}

/* how many records there are; the first ones are asked for */
// FUNCTION: EVNOVA 0x004f5219
static int32_t _ReggieRecv_RESULT_SEARCH(SessionContext *ctx, SessionEntry *entry, struct HashTable *reply)
{
    char kindName[kSessionNameLen];
    char ranges[kTextBytes];
    ULong count;
    int32_t err;
    const char *s;

    err = 0;
    s = 0;
    if (entry == 0 || entry->kind != kEntryKindSearch || entry->requestedAt == 0)
        goto done;
    s = HashLookup(reply, "CXID", 0);
    if (s == 0 || *s == 0 || StringCompare(s, entry->idText) != 0)
        goto done;
    s = HashLookup(reply, "RESULT", 0);
    if (s != 0 && *s != 0) {
        _ReggieSearchEnd(ctx, entry, 0);
        goto done;
    }
    if (HashLookup(reply, "$KIND", 0) == 0 || HashLookup(reply, "COUNT", 0) == 0)
        goto done;
    s = HashLookup(reply, "$KIND", 0);
    StringCopySafe(kindName, s, sizeof(kindName));
    if (StringCompare(s, entry->u.search.kindName) != 0)
        goto done;
    if (entry->request != 0) {
        HashDispose(entry->request);
        entry->request = 0;
    }
    entry->requestedAt = 0;
    entry->cancelledAt = 0;
    count = _ReggieHashLookupNumber(reply, "COUNT", 0);
#if NOVA_VER <= 10008
    THROW_ERR(_ReggieLookupCreate(ctx, entry, "$KIND", entry->u.search.kindName, count));
    _ReggieLookupRequest(ctx, entry, kAskSpan, ranges);
#else
    if (entry->u.search.finished == 0) {
        THROW_ERR(_ReggieLookupCreate(ctx, entry, "$KIND", entry->u.search.kindName, count));
        _ReggieLookupRequest(ctx, entry, kAskSpan, ranges);
    } else {
        entry->wanted = count;
    }
#endif
    _ReggieMakeCallback(ctx, entry, kReggieEventSearched);
    if (entry->answered == entry->recordCount)
        _ReggieMakeCallback(ctx, entry, kReggieEventRecordsDone);
    /* BUG: ranges is uninitialised when the lookup was already finished */
    if (ranges[0] != 0) {
        entry->lastAsked = TimerGetTicks();
        entry->received = 0;
        THROW_ERR(_ReggieSendString(ctx,
                                    StringFindDelimiter(ranges, "-,") != 0 ? kLookupsFormat : kLookupFormat,
                                    entry->idText, ctx->hostId, ranges));
        ctx->sentAt = TimerGetElapsedSeconds();
    }
    entry->updates++;
done:
    if (err != 0 && entry != 0)
        _ReggieLookupDispose(ctx, entry);
    return err;
}

/* the reply's $ keys become the product's table, an empty one after an error */
// FUNCTION: EVNOVA 0x004f4fbe
static int32_t _ReggieRecv_RESULT_VERSION(SessionContext *ctx, SessionEntry *entry, struct HashTable *reply)
{
    const char *s;
    const char *product;
    const char *version;
    int32_t err;

    err = 0;
    product = 0;
    version = 0;
    if (_ReggieVersionChannel(ctx, entry->u.version.name) != entry || entry->requestedAt == 0) /* BUG: entry may be NULL */
        goto done;
    s = HashLookup(reply, "CXID", 0);
    if (s == 0 || *s == 0 || StringCompare(s, entry->idText) != 0)
        goto done;
    s = HashLookup(reply, "RESULT", 0);
    if (s != 0 && *s != 0) {
        product = version = "";
    } else {
        product = HashLookup(reply, "$PRODUCT", 0);
        if (product == 0 || *product == 0)
            goto done;
        version = HashLookup(reply, "$VERSION", 0);
        if (version == 0 || *version == 0)
            goto done;
    }
    if (entry->request != 0) {
        HashDispose(entry->request);
        entry->request = 0;
    }
    entry->requestedAt = 0;
    entry->cancelledAt = 0;
    _ReggieStripCommands(reply);
    /* BUG: overwrites the previous product table without freeing it */
    THROW_IF((entry->u.version.product = (version != 0 && *version != 0) ? HashClone(reply)
                                                                         : HashCreate(kTableKind)) == 0,
             kATErrNoMemory);
    _ReggieMakeCallback(ctx, 0, kReggieEventVersion);
done:
    return err;
}

// FUNCTION: EVNOVA 0x004f4f9c
static void _ReggieIdleCallback(void)
{
    SessionContext *ctx;
    SessionContext *next;
    int32_t err;

    err = 0;
    for (ctx = gReggieList; ctx != 0; ctx = next) {
        next = ctx->next;
        ReggieTickle(ctx);
    }
#if NOVA_VER > 10008
    _ReggiePrivateTickle();
#endif
}

static void _ReggieMakeCallback(SessionContext *ctx, SessionEntry *entry, int32_t event)
{
    int32_t err;

    err = 0;
    if (ctx->proc != 0) {
        ctx->inCallback = 1;
        ctx->proc(ctx, ctx->procRef, entry != 0 ? entry->channel : 0, event);
        ctx->inCallback = 0;
    }
}

/* over TCP deflated behind its length, or as a line; over UDP packed; a failure drops the connection */
// FUNCTION: EVNOVA 0x004f4e7c
static int32_t _ReggieSendIndirect(SessionContext *ctx, void **h)
{
    unsigned short length;
#if !TARGET_OS_MAC || NOVA_VER == 10009
    char text[kLineBytes]; /* a copy nobody reads */
    ULong size;
#endif
    int32_t err;

    err = 0;
#if !TARGET_OS_MAC || NOVA_VER == 10009
    size = IndirectGetSize(h);
    if (size < kLineBytes - 1) {
        /* BUG: copies 0xfff bytes from a handle shorter than that */
        MemoryCopy(text, *h, kLineBytes - 1);
        text[size] = 0;
    } else {
        StringCopySafe(text, *h, kLineBytes);
    }
#endif
    if (ctx->lengthFrames != 0) {
        if (ctx->mode == kModeTcp) {
            THROW_ERR(ProgressiveCompress(h, &ctx->deflater));
            length = FromBE16(IndirectGetSize(h));
            THROW_ERR(IndirectInsertData(h, &length, sizeof(length)));
        } else
            THROW_ERR(IndirectCompress(h, kTagZlib, 0));
    } else if (ctx->mode == kModeTcp)
        THROW_ERR(IndirectAppendData(h, "\r\n", 2));
    THROW_ERR(SimpleSend(ctx->socket, &ctx->server, h));
done:
    if (err != 0)
        _ReggieServerOffline(ctx, "Cannot send to server");
    return err;
}

// FUNCTION: EVNOVA 0x004f4de4
static int32_t _ReggieSendString(SessionContext *ctx, const char *fmt, ...)
{
    char text[kLineBytes];
    va_list args;
    int32_t err;
    void **h;

    err = 0;
    h = 0;
    va_start(args, fmt);
    StringFormatVarg(text, sizeof(text), fmt, args);
    va_end(args);
    THROW_IF((h = IndirectInitialize(text, StringGetLength(text))) == 0, kATErrNoMemory);
    THROW_ERR(_ReggieSendIndirect(ctx, h));
done:
    if (h != 0)
        IndirectDeallocate(h);
    return err;
}

/* the times move to the server's clock */
// FUNCTION: EVNOVA 0x004f4d6b
static int32_t _ReggieSendHash(SessionContext *ctx, struct HashTable *t)
{
    int32_t err;
    void **h;
    struct HashTable *copy;

    err = 0;
    h = 0;
    copy = 0;
    THROW_IF((copy = HashClone(t)) == 0, kATErrNoMemory);
    THROW_ERR(_ReggieHashTimestamp(copy, 0, ctx->clockOffset));
    THROW_IF((h = HashSave(copy)) == 0, kATErrNoMemory);
    THROW_ERR(_ReggieSendIndirect(ctx, h));
done:
    if (h != 0)
        IndirectDeallocate(h);
    if (copy != 0)
        HashDispose(copy);
    return err;
}

// FUNCTION: EVNOVA 0x004f4c79
static int32_t _ReggieLookupCreate(SessionContext *ctx, SessionEntry *entry, const char *key,
                  const char *value, ULong count)
{
    int32_t err;
    ULong i;

    err = 0;
    if (value == 0)
        value = "";
    _ReggieLookupDispose(ctx, entry);
#if NOVA_VER > 10008
    entry->wanted = count;
#endif
    entry->recordCount = count;
    entry->answered = 0;
    entry->lastAsked = 0;
    entry->received = 0;
    THROW_IF((entry->records = MemoryAllocate(count * sizeof(LookupRecord))) == 0, kATErrNoMemory);
    MemoryClear(entry->records, count * sizeof(LookupRecord));
    for (i = 0; i < count; i++) {
        THROW_IF((entry->records[i].table = HashCreate(kTableKind)) == 0, kATErrNoMemory);
        if (key != 0 && *key != 0)
            THROW_ERR(HashInsert(entry->records[i].table, key, value));
        entry->records[i].askedAt = kNeverAsked;
    }
done:
    if (err != 0)
        _ReggieLookupDispose(ctx, entry);
    return err;
}

/* asks again for the records that wait longest, after kAnswerSeconds, or 0.25 s once three have come */
// FUNCTION: EVNOVA 0x004f4b1c
static int32_t _ReggieLookupTickle(SessionContext *ctx, SessionEntry *entry)
{
    char ranges[kTextBytes];
    ULong timeout;
    ULong now;
    int32_t err;

    err = 0;
    if (ctx->state != kSessionOnline) {
        _ReggieLookupDispose(ctx, entry);
        goto done;
    }
    if (ctx->mode == kModeTcp || entry->records == 0 || entry->answered >= entry->recordCount)
        goto done;
    timeout = TimerGetTickRate() * (entry->received < 3 ? kAnswerSeconds : 0.25);
    now = TimerGetTicks();
    if (now - entry->lastAsked <= timeout)
        goto done;
    /* as many records again as have arrived */
    _ReggieLookupRequest(ctx, entry, entry->received, ranges);
    if (ranges[0] == 0)
        goto done;
    entry->received = 0;
    entry->lastAsked = now;
    THROW_ERR(_ReggieSendString(ctx, StringFindDelimiter(ranges, "-,") != 0 ? kLookupsFormat : kLookupFormat,
                     entry->idText, ctx->hostId, ranges));
    ctx->sentAt = TimerGetElapsedSeconds();
done:
    return err;
}

/* the RECORDS list: the first kAskSpan new ones, then the runs that wait longest, up to `max' */
// FUNCTION: EVNOVA 0x004f4925
static void _ReggieLookupRequest(SessionContext *ctx, SessionEntry *entry, ULong max, char *out)
{
    int32_t err;
    ULong now;
    ULong timeout;
    ULong i;
    ULong best;
    ULong n;
    ULong end;
    ULong listed;
    ULong asked;

    err = 0;
    now = TimerGetTicks() | 1;
    timeout = TimerGetTickRate() * kAnswerSeconds;
    listed = 0;
    *out = 0;
    if (entry->u.search.finished != 0)
        return;
#if NOVA_VER <= 10008
    if (entry->answered == entry->recordCount)
        return;
#else
    if (entry->answered == entry->wanted)
        return;
#endif
    if (ctx->mode == kModeTcp) { /* TCP delivers everything: all at once */
        StringFormat(out, entry->recordCount == 1 ? "1" : "1-%lu", entry->recordCount);
        for (i = 0; i < entry->recordCount; i++)
            entry->records[i].askedAt = 0;
        return;
    }
    if (max < kMinAsk)
        max = kMinAsk;
    if (max > kMaxAsk)
        max = kMaxAsk;
    i = 0;
    end = entry->recordCount;
    for (; i < end; i++) {
        if (entry->records[i].askedAt == kNeverAsked) {
            best = end <= i + kAskSpan ? end : i + kAskSpan;
            StringFormat(out, i + 1 < best ? "%lu-%lu" : "%lu", i + 1, best);
            /* BUG: both runs count one record too many, and the second marks one past its end */
            listed += best - i + 1;
            end = i;
            break;
        }
    }
    do {
        i = best = 0;
        n = timeout;
        for (; i < end; i++) {
            asked = entry->records[i].askedAt;
            if (asked != 0 && now - asked >= n) {
                best = i;
                n = now - asked;
            }
        }
        if (n == timeout)
            return;
        for (n = best;
             n < end && entry->records[n].askedAt == entry->records[best].askedAt;
             n++)
            ;
        StringFormat(out + StringGetLength(out),
                     best + 1 < n ? "%s%lu-%lu" : "%s%lu", *out != 0 ? "," : "",
                     best + 1, n);
        listed += n - best + 1;
        for (i = best; i < n + 1; i++)
            entry->records[i].askedAt = now;
    } while (listed < max);
}

/* a record whose table is missing or empty, or that has a second key, counts as answered */
// FUNCTION: EVNOVA 0x004f47f1
static void _ReggieLookupResult(SessionContext *ctx, SessionEntry *entry, struct HashTable *table,
                  ULong index)
{
    char *key;
    char *value;
    ULong i;
    int32_t err;

    err = 0;
    if (entry->records[index].table != 0)
        HashDispose(entry->records[index].table);
    entry->records[index].table = table;
    entry->records[index].askedAt = 0;
    entry->received++;
    entry->updates++;
    entry->answered = 0;
    for (i = 0; i < entry->recordCount; i++) {
        if (entry->records[i].table == 0)
            entry->answered++;
        else if (HashIsEmpty(entry->records[i].table) != 0)
            entry->answered++;
        else if (HashIndex(entry->records[i].table, 1, &key, &value) != 0)
            entry->answered++;
    }
    _ReggieMakeCallback(ctx, entry, kReggieEventRecord);
    if (entry->answered == entry->recordCount)
        _ReggieMakeCallback(ctx, entry, kReggieEventRecordsDone);
}

// FUNCTION: EVNOVA 0x004f4774
static void _ReggieLookupDispose(SessionContext *ctx, SessionEntry *entry)
{
    ULong i;
    int32_t err;

    err = 0;
    if (entry->records != 0) {
        for (i = 0; i < entry->recordCount; i++) {
            if (entry->records[i].table != 0) {
                HashDispose(entry->records[i].table);
                entry->records[i].table = 0;
            }
        }
        MemoryDeallocate(entry->records);
        entry->records = 0;
    }
    entry->answered = -1;
    entry->recordCount = 0;
#if NOVA_VER > 10008
    entry->wanted = 0;
#endif
    entry->lastAsked = 0;
    entry->received = 0;
}

#if NOVA_VER > 10008
/* the socket for questions outside a session */
// FUNCTION: EVNOVA 0x004f4650
static int32_t _ReggiePrivateCreate(void)
{
    int32_t err;

    err = 0;
    if (gReggiePrivateRef != 0)
        goto done;
    THROW_ERR(_ReggieOpen());
    MemoryClear(&gReggiePrivateFreeQ, sizeof(MutexList));
    MemoryClear(&gReggiePrivateRecvQ, sizeof(MutexList));
    THROW_ERR(SimpleResolve(0, kTrackerHost, &gReggiePrivateAddress));
    THROW_ERR(QueueCreate(&gReggiePrivateFreeQ));
    THROW_ERR(QueueCreate(&gReggiePrivateRecvQ));
    THROW_ERR(NetworkQueueFill(&gReggiePrivateFreeQ, kListDatagram, 4, kPacketBytes));
    THROW_IF((gReggiePrivateRef = DatagramCreate(0, 0, 0, &gReggiePrivateFreeQ, &gReggiePrivateFreeQ,
                                                 &gReggiePrivateRecvQ, &gReggiePrivateRecvQ)) == 0,
             kATErrNoMemory);
    THROW_ERR(DatagramOpen(gReggiePrivateRef, 0));
done:
    if (err != 0) {
        _ReggiePrivateDispose();
    }
    return err;
}

static void _ReggiePrivateDispose(void)
{
    int32_t err;

    err = 0;
    if (gReggiePrivateRef != 0) {
        DatagramDispose(gReggiePrivateRef);
        gReggiePrivateRef = 0;
        NetworkQueueEmpty(&gReggiePrivateFreeQ);
        NetworkQueueEmpty(&gReggiePrivateRecvQ);
    }
    QueueDispose(&gReggiePrivateFreeQ);
    QueueDispose(&gReggiePrivateRecvQ);
}

// FUNCTION: EVNOVA 0x004f4513
static int32_t _ReggiePrivateVersion(const char *name)
{
    int32_t err = 0;
    NetPacket *packet = 0;

    _ReggieVersionRemove(name);
    THROW_IF(_ReggieVersionInsert(name, 0) == 0, kATErrNoMemory);
    THROW_ERR(_ReggiePrivateCreate());
    packet = QueueRemove(&gReggiePrivateFreeQ);
    if (packet == 0)
        THROW_ERR(NetworkQueueFill(&gReggiePrivateFreeQ, kListDatagram, 4, kPacketBytes));
    /* BUG: takes a second packet even when the first succeeded, and the first is lost */
    THROW_IF((packet = QueueRemove(&gReggiePrivateFreeQ)) == 0, kATErrNoMemory);
    AddressDuplicate(&packet->address, &gReggiePrivateAddress);
    StringFormatSafe(packet->data, packet->capacity, "REGGIE VERSION $PRODUCT='%s'", name);
    packet->length = StringGetLength(packet->data);
    THROW_ERR(DatagramSend(gReggiePrivateRef, packet));
    packet = 0;
    gReggiePrivateStamp = TimerGetElapsedSeconds();
done:
    if (packet != 0)
        QueueInsert(&gReggiePrivateFreeQ, &packet->link);
    return err;
}

/* the tracker's answers; kIdleSeconds after the last question the socket goes */
// FUNCTION: EVNOVA 0x004f42cd
static void _ReggiePrivateTickle(void)
{
    int32_t err = 0;
    NetPacket *packet = 0;
    struct HashTable *reply = 0;
    VersionEntry *entry = 0;
    char *product = 0;
    int32_t result = 0;
    const char *prefix;

    if (gReggiePrivateRef == 0)
        goto done;
    while ((packet = QueueRemove(&gReggiePrivateRecvQ)) != 0) {
        prefix = "REGGIE RESULT VERSION ";
        if (packet->length == packet->capacity)
            packet->length--;
        packet->data[packet->length] = 0;
        if (AddressCompare(&packet->address, &gReggiePrivateAddress) &&
            StringCompareSafe(packet->data, prefix, StringGetLength(prefix)) == 0) {
            THROW_IF((reply = HashInitialize(kTableKind, packet->data)) == 0, kATErrNoMemory);
            _ReggieStripCommands(reply);
            if ((product = HashLookup(reply, "$PRODUCT", 0)) != 0 &&
                HashLookup(reply, "$VERSION", 0) != 0) {
                if (_ReggieVersionRemove(product)) {
                    THROW_IF((entry = _ReggieVersionInsert(product, reply)) == 0, kATErrNoMemory);
                    reply = 0;
                }
            }
        }
        if (packet != 0) {
            QueueInsert(&gReggiePrivateFreeQ, &packet->link);
            packet = 0;
        }
        if (reply != 0) {
            HashDispose(reply);
            reply = 0;
        }
    }
    if (TimerGetElapsedSeconds() - gReggiePrivateStamp >= kIdleSeconds) {
        _ReggiePrivateDispose();
        gReggiePrivateStamp = 0;
    }
done:
    if (packet != 0)
        QueueInsert(&gReggiePrivateFreeQ, &packet->link);
    if (reply != 0)
        HashDispose(reply);
}

// FUNCTION: EVNOVA 0x004f420b
static VersionEntry *_ReggieVersionInsert(const char *name, struct HashTable *reply)
{
    int32_t err;
    VersionEntry *entry;

    err = 0;
    entry = 0;
    THROW_IF((entry = MemoryAllocate(sizeof(VersionEntry))) == 0, kATErrNoMemory);
    MemoryClear(entry, sizeof(VersionEntry));
    if (reply != 0) {
        entry->product = reply;
    } else {
        THROW_IF((entry->product = HashCreate(kTableKind)) == 0, kATErrNoMemory);
        THROW_ERR(HashInsert(entry->product, "$PRODUCT", name));
    }
    StringCopySafe(entry->name, name, kSessionNameLen);
    entry->next = gVersionList;
    gVersionList = entry;
done:
    if (err != 0 && entry != 0) {
        if (entry->product != 0 && entry->product != reply)
            HashDispose(entry->product);
        MemoryDeallocate(entry);
        entry = 0;
    }
    return entry;
}

static unsigned char _ReggieVersionRemove(const char *name)
{
    int32_t err = 0;
    unsigned char removed = 0;
    VersionEntry *entry;
    VersionEntry **link = &gVersionList;

    while ((entry = *link) != 0) {
        if (StringCompare(name, (*link)->name) == 0) {
            if (entry->product != 0)
                HashDispose(entry->product);
            *link = (*link)->next;
            MemoryDeallocate(entry);
            link = 0;
            removed = 1;
        }
        link = link != 0 ? &(*link)->next : &gVersionList;
    }
    return removed;
}
#endif

// FUNCTION: EVNOVA 0x004f40ac
static void _ReggieServerOnline(SessionContext *ctx, const char *instance, const char *motd,
                  const char *motdUrl, const char *probe, const char *address, ULong hostId,
                  ULong serverTime)
{
    int32_t err = 0;
    SessionEntry *messages = 0;

    ASSERT(ctx);
    StringCopySafe(ctx->instance, instance != 0 ? instance : "", kSessionNameLen);
    StringCopySafe(ctx->motd, motd != 0 ? motd : "", kSessionNameLen);
    StringCopySafe(ctx->motdUrl, motdUrl != 0 ? motdUrl : "", kSessionNameLen);
    if (probe != 0 && *probe != 0)
        TRACE_ERR(SimpleResolve(0, probe, &ctx->probe));
    if (address != 0 && *address != 0)
        TRACE_ERR(SimpleResolve(0, address, &ctx->publicAddress));
    if (serverTime != 0)
        ctx->clockOffset = TimerGetLocalSeconds() - serverTime;
    ctx->hostId = hostId;
    _ReggieProbeUpdate(ctx, 0, &ctx->server, address);
    ctx->state = kSessionOnline;
    ctx->resets = 0;
    messages = _ReggieMessageChannel(ctx);
    if (messages != 0)
        THROW_ERR(_ReggieMessageFlush(ctx, messages));
    _ReggieMakeCallback(ctx, 0, kReggieEventOnline);
done:
    ;
}

/* requests wait for the next connection, CANCELs are dropped */
// FUNCTION: EVNOVA 0x004f3fb1
static void _ReggieServerOffline(SessionContext *ctx, const char *reason)
{
    SessionEntry *e;
    int32_t err;

    err = 0;
    e = 0;
    if (reason == 0 || *reason == 0)
        reason = "Lost connection to server";
    switch (ctx->mode) {
    case kModeShared:
        break;
    case kModeOwnUdp:
        DatagramClose(ctx->socket, 0);
        break;
    case kModeTcp:
        StreamClose(ctx->socket, 0);
        break;
    }
    ctx->state = kSessionIdle;
    ctx->natType = kNatNone;
    ctx->stateAt = TimerGetElapsedSeconds();
    AddressComposeEmpty(&ctx->probe);
    AddressComposeEmpty(&ctx->publicAddress);
#if NOVA_VER > 10008
    ctx->streamLost = 0;
#endif
    ctx->resets = 0;
    /* BUG: a dropped entry's next is read after _ReggieChannelClose has freed it */
    for (e = ctx->entries; e != 0; e = e->next) {
        if (e->cancelledAt != 0)
            _ReggieChannelClose(ctx, e, 0);
        else if (e->request != 0)
            _ReggieChannelPacket(ctx, e);
    }
    _ReggieMakeCallback(ctx, 0, kReggieEventState);
}

// FUNCTION: EVNOVA 0x004f3f01
static void _ReggieServerRefused(SessionContext *ctx, const char *reason)
{
    SessionEntry *e;
    int32_t err;

    err = 0;
    e = 0;
    if (reason == 0 || *reason == 0)
        reason = "Connection request refused";
    switch (ctx->mode) {
    case kModeShared:
        break;
    case kModeOwnUdp:
        DatagramClose(ctx->socket, 0);
        break;
    case kModeTcp:
        StreamClose(ctx->socket, 0);
        break;
    }
    ctx->state = kSessionClosed;
    ctx->stateAt = 0;
    ctx->resets = 0;
    /* BUG: reads e->next after _ReggieChannelClose has freed e */
    for (e = ctx->entries; e != 0; e = e->next)
        _ReggieChannelClose(ctx, e, 0);
    _ReggieMakeCallback(ctx, 0, kReggieEventState);
}

#if NOVA_VER > 10008
// FUNCTION: EVNOVA 0x004f3ee8
static void _ReggieNetworkCallback(NetSocket *s, void *refcon, unsigned short event)
{
    SessionContext *ctx;

    ctx = refcon;
    switch (event) {
    case kNetEventPeerClosed:
    case kNetEventFailed:
    case kNetEventAborted:
        ctx->streamLost = 1;
        break;
    }
}
#endif

/* a frame's length, by its big-endian prefix or else by its line end */
// FUNCTION: EVNOVA 0x004f3e67
static ULong _ReggieBufferCallback(NetStream *stream, void *refcon, NetChunk *chunk, unsigned char expedited)
{
    SessionContext *ctx;
    ULong length;
    char *data;
    ULong i;

    ctx = refcon;
    length = chunk->length;
    data = chunk->data;
    if (ctx->lengthFrames != 0) {
        if (length < kLengthPrefix)
            return -1;
        i = FromBE16(*(unsigned short *)data) + kLengthPrefix;
        if (i > chunk->size)
            i = chunk->size;
        return i;
    }
    for (i = 0; i < length; i++) {
        if (data[i] == '\r') {
            if (i + 1 == length)
                return i + 1;
            if (data[i + 1] == '\n')
                return i + 2;
            return i + 1;
        }
        if (data[i] == '\n')
            return i + 1;
    }
    return -1;
}

/* the keys that lack a $ */
static void _ReggieStripCommands(struct HashTable *t)
{
    char *key;
    char *value;
    ULong i;
    int32_t err;

    err = 0;
    for (i = 0; HashIndex(t, i, &key, &value) != 0; i++) {
        if (*key != '$') {
            HashRemove(t, key);
            i--;
        }
    }
}

static void _ReggieStripFields(struct HashTable *t)
{
    char *key;
    char *value;
    ULong i;
    int32_t err;

    err = 0;
    for (i = 0; HashIndex(t, i, &key, &value) != 0; i++) {
        if (*key == '$') {
            HashRemove(t, key);
            i--;
        }
    }
}

// FUNCTION: EVNOVA 0x004f3e0a
static void _ReggieFixProductName(char *out, const char *src)
{
    char *start;

    start = out;
    while ((ULong)(out - start) < kSessionNameLen - 1 && (*out = *src++) != 0) {
        if (*out >= 'a' && *out <= 'z') {
            *out += 'A' - 'a';
            out++;
        } else if (*out >= 'A' && *out <= 'Z') {
            out++;
        } else if (*out >= '0' && *out <= '9') {
            out++;
        } else {
            *out++ = '_';
        }
    }
    if ((ULong)(out - start) == kSessionNameLen - 1)
        *out = 0;
}

/* moves every $TIME value by `seconds'; a plain one is rounded to the minute */
// FUNCTION: EVNOVA 0x004f3ccc
static int32_t _ReggieHashTimestamp(struct HashTable *t, unsigned char forward, int32_t seconds)
{
    char *key;
    char *value;
    char number[kTextBytes];
    ULong v;
    int32_t err;
    ULong count;
    char tag;

    err = 0;
    count = 0;
    while (HashIndex(t, count, 0, 0) != 0)
        count++;
    while (count--) {
        HashIndex(t, 0, &key, &value);
        tag = value[-1]; /* the separator */
        if ((StringCompare(key, "$TIME") == 0 || StringCompareSafe(key, "$TIME$", 6) == 0) &&
            StringToNumber(value) != 0) {
            v = StringToNumber(value) + seconds * (forward != 0 ? 1 : -1);
            if (tag == 0 || tag == '=')
                v = (v + kSecondsPerMinute / 2) / kSecondsPerMinute * kSecondsPerMinute;
            value = StringFromNumber(number, v);
        }
#if NOVA_VER <= 10008
        THROW_ERR(_HashInsertAppend(t, key, StringGetLength(key), value, StringGetLength(value), tag, 0));
#else
        THROW_ERR(_HashInsertAppend(t, key, StringGetLength(key), value, StringGetLength(value), tag, 0, 0));
#endif
        HashRemove(t, key);
    }
done:
    return err;
}

static int32_t _ReggieHashInsertNumber(struct HashTable *t, const char *key, ULong number)
{
    char text[kTextBytes];

    return HashInsert(t, key, StringFromNumber(text, number));
}

static int32_t _ReggieHashLookupNumber(struct HashTable *t, const char *key, void *after)
{
    const char *s;
    int32_t value;

    s = 0;
    value = 0;
    s = HashLookup(t, key, after);
    if (s != 0 && *s != 0)
        value = StringToNumber(s);
    return value;
}

static int32_t _ReggieHashArrayPush(void **list, struct HashTable *table)
{
    int32_t err;

    err = 0;
    THROW_ERR(IndirectAppendData(list, &table, sizeof(table)));
done:
    return err;
}

static struct HashTable *_ReggieHashArrayPop(void **h)
{
    struct HashTable **tables;
    struct HashTable *next;
    ULong n;
    int32_t err;

    err = 0;
    next = 0;
    n = IndirectGetSize(h) / sizeof(struct HashTable *);
    if (n != 0) {
        tables = *h;
        next = tables[0];
        MemoryMove(tables, tables + 1, (n - 1) * sizeof(struct HashTable *));
        ((struct HashTable **)*h)[n - 1] = 0;
        THROW_ERR(IndirectSetSize(h, (n - 1) * sizeof(struct HashTable *)));
    }
done:
    return next;
}

/* only a better NAT type changes the public address */
// FUNCTION: EVNOVA 0x004f3c1f
static NatRoute *_ReggieAddMapping(unsigned short localPort, unsigned short port, ULong ip,
                       ULong natType, unsigned char tcp)
{
    NatRoute *route;
    int32_t err;

    err = 0;
    route = 0;
    route = _ReggieFindMapping(localPort, 0, tcp);
    if (route == 0) {
        route = _ReggieFindMapping(port, ip, tcp);
        if (route == 0) {
            THROW_IF((route = MemoryAllocate(sizeof(NatRoute))) == 0, kATErrNoMemory);
            MemoryClear(route, sizeof(NatRoute));
            route->next = gMappingList;
            gMappingList = route;
        }
    }
    route->localPort = localPort;
    if (route->natType < natType) {
        if (ip != 0) {
            route->port = port;
            route->ip = ip;
        } else {
            route->port = localPort;
        }
        route->natType = natType;
    }
    route->seenAt = TimerGetElapsedSeconds();
    route->tcp = tcp;
done:
    return route;
}

/* by the local port, or by the public address; an address of this machine counts as local */
// FUNCTION: EVNOVA 0x004f3b4c
static NatRoute *_ReggieFindMapping(unsigned short port, ULong ip, unsigned char tcp) /* BUG: tcp is never read */
{
    NetAddress own[kOwnAddresses];
    NatRoute *route;
    ULong addr;
    ULong i;
    ULong count;
    int32_t err;

    err = 0;
    route = 0;
    if (ip == 0) {
        for (route = gMappingList; route != 0; route = route->next)
            if (port == route->localPort)
                return route;
    }
    if (ip != 0) {
        count = NetworkStackGetAddressList(0, own, kOwnAddresses);
        for (i = 0; i < count; i++) {
            AddressDecomposeTCPIP(&own[i], 0, &addr);
            if (ip == addr) {
                for (route = gMappingList; route != 0; route = route->next)
                    if (port == route->localPort)
                        return route;
            }
        }
    }
    if (ip != 0) {
        for (route = gMappingList; route != 0; route = route->next)
            if (ip == route->ip && port == route->port)
                return route;
    }
    return route;
}

/* our public address, local addresses and NAT type as text */
// FUNCTION: EVNOVA 0x004f3817
static unsigned char _ReggieInsertMapping(SessionContext *ctx, const char *host, char *publicText,
                           char *localText, char *natText)
{
    NetAddress address;
    char text[kTextBytes];
    ULong ip;
    unsigned short port;
    NetAddress own[kOwnAddresses];
    NatRoute *route;
    ULong i;
    ULong count;
    int32_t err;
    ULong nat;

    err = 0;
    nat = kNatUnknown;
    route = 0;
    ip = 0;
    port = 0;
    if (publicText != 0)
        *publicText = 0;
    if (localText != 0)
        *localText = 0;
    if (natText != 0)
        *natText = 0;
    if (host != 0 && *host != 0) {
        THROW_ERR(SimpleResolve(0, host, &address));
        AddressDecomposeTCPIP(&address, &port, &ip);
        route = _ReggieFindMapping(port, ip, 0);
        if (route == 0)
            route = _ReggieFindMapping(port, ip, 1);
    } else if (ctx->mode == kModeShared) {
        THROW_ERR(DatagramGetAddress(ctx->socket, &address));
        AddressDecomposeTCPIP(&address, &port, 0);
        route = _ReggieFindMapping(port, ip, 0);
    }
    if (route == 0)
        goto done;
    if (publicText != 0 && ctx->mode != kModeShared && route->natType >= kNatConsistent) {
        AddressComposeTCPIP(&address, route->port, route->ip);
        AddressTranscribe(&address, publicText);
    }
    if (localText != 0) {
        THROW_ERR(DatagramGetAddress(ctx->socket, &address)); /* BUG: a stream when mode is kModeTcp */
        AddressDecomposeTCPIP(&address, &port, &ip);
        if (ip != 0) {
            AddressTranscribe(&address, localText);
        } else {
            count = NetworkStackGetAddressList(0, own, kOwnAddresses);
            for (i = 0; i < count; i++) {
                AddressDecomposeTCPIP(&own[i], 0, &ip);
                if (ATFromBE32(ip) != kLoopbackHost) {
                    AddressComposeTCPIP(&address, port, ip);
                    AddressTranscribe(&address, text);
                    if (*localText != 0)
                        StringAppendSafe(localText, ", ",
                                  kTextBytes);
                    StringAppendSafe(localText, text, kTextBytes);
                }
            }
        }
    }
    if (natText != 0) {
        switch (route->natType) {
        case kNatNone:
        case kNatUnknown:
            break;
        case kNatRestrictive:
            StringCopy(natText, "Restrictive");
            break;
        case kNatConsistent:
            StringCopy(natText, "Consistent");
            break;
        case kNatProtective:
            StringCopy(natText, "Protective");
            break;
        case kNatPermissive:
            StringCopy(natText, "Permissive");
            break;
        case kNatDirect:
            StringCopy(natText, "Direct");
            break;
        }
    }
done:
    return route != 0 ? true : false;
}

/* the NAT type of one of our addresses, as the server spells it */
static const char *_ReggieNetworkFromAddress(SessionContext *ctx, const char *host)
{
    int32_t err = 0;
    ULong type = kNatUnknown;
    const char *result = 0;
    NetAddress address;
    SessionEntry *entry;
    const char *s;
    unsigned short port;

    if (host == 0 || *host == 0) {
        type = ctx->natType;
    } else {
        TRACE_ERR(SimpleResolve(0, host, &address));
        if (err == 0 && AddressCompare(&ctx->publicAddress, &address) != 0)
            type = ctx->natType;
        /* BUG: a host that does not resolve leaves entry unset, and it is read below */
        if (err == 0 && (entry = _ReggieProbeAddress(ctx, &address)) != 0)
            type = entry->u.probe.natType;
        if (type == kNatUnknown) {
            s = StringFindDelimiter(host, ":, ");
            if (s != 0) {
                port = StringToNumber(s + 1);
                if (port != 0) {
                    if (entry == 0)
                        entry = _ReggieProbeChannel(ctx, 0, port);
                    if (entry == 0)
                        entry = _ReggieProbeChannel(ctx, 1, port);
                    if (entry != 0)
                        type = entry->u.probe.natType;
                }
            }
        }
    }
    switch (type) {
    case kNatNone:
    case kNatUnknown:
        result = 0;
        break;
    case kNatRestrictive:
        result = "Restrictive";
        break;
    case kNatConsistent:
        result = "Consistent";
        break;
    case kNatProtective:
        result = "Protective";
        break;
    case kNatPermissive:
        result = "Permissive";
        break;
    case kNatDirect:
        result = "Direct";
        break;
    }
    return result;
}

// FUNCTION: EVNOVA 0x004f374f
static ULong _ReggieNetworkFromString(void *unused, const char *text)
{
    char word[kWordBytes];
    ULong type;
    int32_t err;

    err = 0;
    type = kNatUnknown;
    if (text == 0) {
        type = kNatUnknown;
    } else {
        String2UpperCopySafe(word, text, sizeof(word));
        if (StringCompare(word, "RESTRICTIVE") == 0)
            type = kNatRestrictive;
        else if (StringCompare(word, "CONSISTENT") == 0)
            type = kNatConsistent;
        else if (StringCompare(word, "PROTECTIVE") == 0)
            type = kNatProtective;
        else if (StringCompare(word, "PERMISSIVE") == 0)
            type = kNatPermissive;
        else if (StringCompare(word, "DIRECT") == 0)
            type = kNatDirect;
    }
    return type;
}
#endif
