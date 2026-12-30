/* the network clock: a time server asked over UDP from the toolkit's idle proc */
#include "rt3_private.h"

extern unsigned char NetworkStackGetLoaded(unsigned long which);

#define kNTPPort        123
#define kResendMs       4000
#define kMaxAttempts    3
#define kClientRequest  0x23  /* SNTP version 4, client */
#define kServerReply    0x24  /* and server */
#define kVersionAndMode 0x3f

/* a time server query: the list of them is walked by the network callback */
typedef struct ClockQuery {
    struct ClockQuery *next;
    NetAddress address;
    char server[256];
    long *errorOut;
    long error;
    unsigned long long *response;
    unsigned long long *sentTime;
    unsigned long long *receivedTime;
    unsigned long long sentWide;
    unsigned long long sentMillis;
    unsigned char blocking;
    unsigned long attempts;
    unsigned long state;
} ClockQuery;

#define kQueryNew       0
#define kQueryResolving 1
#define kQueryResolved  2
#define kQuerySent      3
#define kQueryAnswered  4
#define kQueryDone      5

typedef struct SNTPPacket {
    unsigned char flags;
    unsigned char stratum;
    unsigned char poll;      /* a power of 2, in seconds */
    signed char precision;   /* one too */
    unsigned long rootDelay;
    unsigned long rootDispersion;
    unsigned long referenceID;
    unsigned long long reference;
    unsigned long long originate;
    unsigned long long receive;
    unsigned long long transmit;
} SNTPPacket;

static unsigned char gClockInitialized = 0;
static unsigned long long gMicrosecondsAdjust = 0;
static ClockQuery *gClockQueryList = 0;
static struct NetResolver *gClockResolver = 0;
static NetSocket *gClockDatagram = 0;
static MutexList gClockResolverFreeQ;
static MutexList gClockResolverRecvQ;
static MutexList gClockDatagramFreeQ;
static MutexList gClockDatagramRecvQ;

// i386 0x000d61c9 ppc 0x000e1284
static void _ClockInitialize(void)
{
    unsigned long long overhead;
    unsigned long second;

    if (!gClockInitialized) {
        MemoryClear(&gClockResolverFreeQ, sizeof(MutexList));
        MemoryClear(&gClockResolverRecvQ, sizeof(MutexList));
        MemoryClear(&gClockDatagramFreeQ, sizeof(MutexList));
        MemoryClear(&gClockDatagramRecvQ, sizeof(MutexList));
        overhead = TimerGetMicroseconds() - TimerGetMicroseconds();
        second = TimerGetUTCSeconds();
        while (second == TimerGetUTCSeconds())
            ;
        gMicrosecondsAdjust = TimerGetMicroseconds() % kMicrosPerSecond;
        gClockInitialized = 1;
    }
}

// i386 0x000d6291 ppc 0x000e1348
unsigned long long ClockMakeWideSeconds(unsigned long seconds, unsigned long long micros)
{
    double fraction;
    unsigned long long result;

    if (!gClockInitialized)
        _ClockInitialize();
    micros -= gMicrosecondsAdjust;
    micros %= kMicrosPerSecond;
    fraction = (unsigned long)micros;
    result = ((unsigned long long)seconds << 32) | (unsigned long)(fraction * 4294967296.0 / kMicrosPerSecond); /* 2^32 */
    return result;
}

// i386 0x000d6374 ppc 0x000e1448
unsigned long long ClockGetWideSeconds(void)
{
    unsigned long seconds;
    unsigned long long micros;

    if (!gClockInitialized)
        _ClockInitialize();
    seconds = TimerGetUTCSeconds();
    micros = TimerGetMicroseconds();
    return ClockMakeWideSeconds(seconds, micros);
}

// i386 0x000d63b8 ppc 0x000e14a0
static void _ClockSendPacket(ClockQuery *query)
{
    long err = 0;
    NetPacket *packet = 0;
    SNTPPacket *sntp = 0;

    if (query->state == kQueryResolved || query->state == kQuerySent) {
        query->state = kQuerySent;
        THROW_IF(query->attempts >= kMaxAttempts, kATErrTimedOut);
        packet = QueueRemove(&gClockDatagramFreeQ);
        if (packet == 0) {
            THROW_ERR(NetworkQueueFill(&gClockDatagramFreeQ, kListDatagram, 4, sizeof(SNTPPacket)));
            THROW_IF((packet = QueueRemove(&gClockDatagramFreeQ)) == 0, kATErrNoMemory);
        }
        AddressDuplicate(&packet->address, &query->address);
        sntp = (SNTPPacket *)packet->data;
        packet->length = sizeof(SNTPPacket);
        MemoryClear(sntp, sizeof(SNTPPacket));
        query->sentMillis = TimerGetMilliseconds();
        query->attempts++;
        sntp->flags = kClientRequest;
        sntp->stratum = 4;
        sntp->poll = 10;
        sntp->precision = -6;
        query->sentWide = ClockGetWideSeconds();
        sntp->originate = FromBE64(query->sentWide);
        sntp->transmit = sntp->originate;
        sntp->receive = sntp->transmit;
        THROW_ERR(DatagramSend(gClockDatagram, packet));
        packet = 0;
    }
done:
    if (packet != 0)
        QueueInsert(&gClockDatagramFreeQ, packet);
    if (err != 0) {
        if (query->errorOut != 0)
            *query->errorOut = err;
        query->error = err;
        query->state = kQueryDone;
    }
}

static void _ClockReceivePacket(NetPacket *packet)
{
    long err = 0;
    unsigned long long now = ClockGetWideSeconds();
    SNTPPacket *sntp = (SNTPPacket *)packet->data;
    ClockQuery *query = 0;

    THROW_IF(packet->length < sizeof(SNTPPacket), kATErrBadParameter);
    THROW_IF((sntp->flags & kVersionAndMode) != kServerReply, kATErrBadParameter);
    THROW_IF(!(sntp->originate ? 1 : 0), kATErrBadParameter);
    sntp->rootDelay = FromBE32(sntp->rootDelay);
    sntp->rootDispersion = FromBE32(sntp->rootDispersion);
    sntp->referenceID = FromBE32(sntp->referenceID);
    sntp->reference = FromBE64(sntp->reference);
    sntp->originate = FromBE64(sntp->originate);
    sntp->receive = FromBE64(sntp->receive);
    sntp->transmit = FromBE64(sntp->transmit);
    for (query = gClockQueryList; query != 0; query = query->next) {
        if (!(query->sentWide - sntp->originate)) {
            if (query->state == kQuerySent) {
                query->state = kQueryAnswered;
                if (query->receivedTime != 0)
                    *query->receivedTime = now;
                if (query->sentTime != 0)
                    *query->sentTime = query->sentWide;
                *query->response = (sntp->receive >> 1) + (sntp->transmit >> 1);
                query->state = kQueryDone;
            }
            break;
        }
    }
done:
    QueueInsert(&gClockDatagramFreeQ, packet);
    if (err != 0) {
        /* BUG: query is null when the packet was rejected */
        if (query->errorOut != 0)
            *query->errorOut = err;
        query->error = err;
        query->state = kQueryDone;
    }
}

static void _ClockResolveServer(ClockQuery *query)
{
    long err = 0;
    NetLookup *lookup = 0;

    ASSERT(query != 0);
    if (query->state == kQueryNew) {
        query->state = kQueryResolving;
        lookup = QueueRemove(&gClockResolverFreeQ);
        if (lookup == 0) {
            /* BUG: nodes of the wrong kind and size: a waiting name lookup writes past its node */
            THROW_ERR(NetworkQueueFill(&gClockResolverFreeQ, kListDatagram, 4, sizeof(SNTPPacket)));
            THROW_IF((lookup = QueueRemove(&gClockResolverFreeQ)) == 0, kATErrNoMemory);
        }
        AddressComposeEmpty(&lookup->address);
        StringCopySafe(lookup->name, query->server, sizeof(lookup->name));
        lookup->refcon = query;
        THROW_ERR(ResolveName(gClockResolver, lookup));
        lookup = 0;
    }
done:
    if (lookup != 0)
        QueueInsert(&gClockResolverFreeQ, lookup);
    if (err != 0) {
        if (query->errorOut != 0)
            *query->errorOut = err;
        query->error = err;
        query->state = kQueryDone;
    }
}

static void _ClockServerResolved(NetLookup *lookup)
{
    long err = 0;
    ClockQuery *query = lookup->refcon;
    unsigned long ip;
    unsigned short port;

    ASSERT(lookup != 0);
    ASSERT(query != 0);
    if (query->state == kQueryResolving) {
        query->state = kQueryResolved;
        THROW_IF(AddressIsEmpty(&lookup->address), kNetErrNoAddress);
        AddressDecomposeTCPIP(&lookup->address, &port, &ip);
        AddressComposeTCPIP(&query->address, port != 0 ? port : FromBE16(kNTPPort), ip);
        _ClockSendPacket(query);
    }
done:
    QueueInsert(&gClockResolverFreeQ, lookup);
    if (err != 0) {
        if (query->errorOut != 0)
            *query->errorOut = err;
        query->error = err;
        query->state = kQueryDone;
    }
}

// i386 0x000d66e4 ppc 0x000e1618
static void _ClockNetworkCallback(NetSocket *sock, void *refcon, unsigned short event)
{
    long err = 0;
    struct MutexNode *node = 0;
    ClockQuery **link = 0;
    ClockQuery *query = 0;

    switch (event) {
    case kNetEventTickle:
        for (link = &gClockQueryList; *link != 0; link = link != 0 ? &(*link)->next : &gClockQueryList) {
            query = *link;
            switch (query->state) {
            case kQueryNew:
            case kQueryResolving:
            case kQueryResolved:
                break;
            case kQuerySent:
                if (TimerGetMilliseconds() - query->sentMillis >= kResendMs)
                    _ClockSendPacket(query);
                break;
            case kQueryAnswered:
                break;
            case kQueryDone:
                if (!query->blocking) {
                    *link = query->next;
                    MemoryDeallocate(query);
                    link = 0;
                }
                break;
            }
        }
        break;
    case kNetEventLookupDone:
        while ((node = QueueRemove(&gClockResolverRecvQ)) != 0)
            _ClockServerResolved((NetLookup *)node);
        break;
    case kNetEventReset:
        break;
    case kNetEventReceived:
    case kNetEventExpedited:
        while ((node = QueueRemove(&gClockDatagramRecvQ)) != 0)
            _ClockReceivePacket((NetPacket *)node);
        break;
    }
}

// i386 0x000d6e95 ppc 0x000e1a50
long ClockQueryServer(char *server, unsigned long timeout, unsigned long long *sentTime, unsigned long long *receivedTime,
                         unsigned long long *response, long *errorOut)
{
    long err = 0;
    ClockQuery *query = 0;
    unsigned long deadline;

    ASSERT(response != 0);
    ASSERT(!SystemCheckCallback());
    if (server == 0 || *server == 0)
        server = "time.apple.com:123";
    if (sentTime != 0)
        *sentTime = 0;
    if (receivedTime != 0)
        *receivedTime = 0;
    if (errorOut != 0)
        *errorOut = 0;
    *response = 0;
    if (!gClockInitialized)
        _ClockInitialize();
    if (!NetworkStackGetLoaded(0))
        THROW_ERR(NetworkStackLoad(1));
    SystemSetQuitProc(ClockQueryDispose);
    if (gClockResolver == 0) {
        THROW_ERR(QueueCreate(&gClockResolverFreeQ));
        THROW_ERR(QueueCreate(&gClockResolverRecvQ));
        THROW_ERR(NetworkQueueFill(&gClockResolverFreeQ, kListResolver, 4, sizeof(NetLookup)));
        gClockResolver = ResolverCreate(0, 0, _ClockNetworkCallback, &gClockResolverRecvQ,
                                        &gClockResolverFreeQ);
        THROW_IF(gClockResolver == 0, kATErrNoMemory);
        THROW_ERR(ResolverOpen(gClockResolver));
    }
    if (gClockDatagram == 0) {
        THROW_ERR(QueueCreate(&gClockDatagramFreeQ));
        THROW_ERR(QueueCreate(&gClockDatagramRecvQ));
        THROW_ERR(NetworkQueueFill(&gClockDatagramFreeQ, kListDatagram, 4, sizeof(SNTPPacket)));
        gClockDatagram = DatagramCreate(0, 0, _ClockNetworkCallback, &gClockDatagramFreeQ,
                                        &gClockDatagramFreeQ, &gClockDatagramRecvQ, &gClockDatagramRecvQ);
        THROW_IF(gClockDatagram == 0, kATErrNoMemory);
        DatagramControl(gClockDatagram, 0, kOptionReportReset, 1);
        THROW_ERR(DatagramOpen(gClockDatagram, 0));
    }
    THROW_IF((query = MemoryAllocate(sizeof(ClockQuery))) == 0, kATErrNoMemory);
    MemoryClear(query, sizeof(ClockQuery));
    StringCopySafe(query->server, server, sizeof(query->server));
    query->errorOut = errorOut;
    query->response = response;
    query->sentTime = sentTime;
    query->receivedTime = receivedTime;
    query->blocking = timeout != 0 ? true : false;
    query->next = gClockQueryList;
    gClockQueryList = query;
    _ClockResolveServer(query);
    if (timeout != 0) {
        deadline = TimerGetUTCSeconds() + timeout;
        while (TimerGetUTCSeconds() < deadline && query->state != kQueryDone)
            SystemIdle();
        THROW_IF(timeout != 0 && !*query->response && query->error == 0, kATErrTimedOut);
        err = query->error;
    }
done:
    if ((err != 0 || timeout != 0) && query != 0) {
        if (gClockQueryList == query) /* BUG: behind a newer query it stays in the list, freed */
            gClockQueryList = query->next;
        MemoryDeallocate(query);
    }
    if (timeout != 0 && gClockQueryList == 0)
        ClockQueryDispose();
    if (errorOut != 0)
        *errorOut = err;
    return err;
}

// i386 0x000d6d88 ppc 0x000e1920
void ClockQueryDispose(void)
{
    long err = 0;
    ClockQuery *query;

    ASSERT(!SystemCheckCallback());
    if (gClockResolver != 0) {
        ResolverClose(gClockResolver);
        ResolverDispose(gClockResolver);
        gClockResolver = 0;
        NetworkQueueEmpty(&gClockResolverFreeQ);
        NetworkQueueEmpty(&gClockResolverRecvQ);
        QueueDispose(&gClockResolverFreeQ);
        QueueDispose(&gClockResolverRecvQ);
    }
    if (gClockDatagram != 0) {
        DatagramClose(gClockDatagram, 0);
        DatagramDispose(gClockDatagram);
        gClockDatagram = 0;
        NetworkQueueEmpty(&gClockDatagramFreeQ);
        NetworkQueueEmpty(&gClockDatagramRecvQ);
        QueueDispose(&gClockDatagramFreeQ);
        QueueDispose(&gClockDatagramRecvQ);
    }
    while ((query = gClockQueryList) != 0) {
        gClockQueryList = query->next;
        if (query->state != kQueryDone && query->errorOut != 0)
            *query->errorOut = kATErrCancelled;
        MemoryDeallocate(query);
    }
    gClockInitialized = 0;
done:
    ;
}
