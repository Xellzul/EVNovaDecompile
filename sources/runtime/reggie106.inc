/* REGGIE before mac 1.0.8, included by reggie.c: a request names a CHANNEL number and goes out as text at
   once. ReggieChannelOpen and _ReggieIdleCallback have reggie.c's text and stand here for the functions'
   order in the exe */

#define kTrackerHost        "tracker.ambrosia.net:42000"
#define kTrackerPort        42000
#define kSessionNameLen     256
#define kHashFlags          (kKeyFold | kLooseSyntax)

#define kSessionOffline     0
#define kSessionConnecting  1
#define kSessionOnline      2

#define kEntryKindInsert    1
#define kEntryKindSearch    2
#define kEntryKindMatch     3
#define kEntryKindVersion   4

/* waits */
#define kFailedSeconds      2   /* after a send that failed */
#define kConnectSeconds     10
#define kPingSeconds        120
#define kPingAgainSeconds   15
#define kLostSeconds        160
#define kMatchAgainMs       500
#define kMatchMs            1500
#define kPrejoinMs          2000
#define kMaxPrejoinMs       5000
#define kVersionAgainMs     2000
#define kVersionMs          10000

typedef struct ReggieRecord {
    ULong id;
    ULong count;
    ULong askAt; /* 0 answered, -1 new */
    struct HashTable *table;
} ReggieRecord;

#define RECORD(records)     (*(ReggieRecord **)(records))

typedef struct SessionEntry {
    struct SessionEntry *next;
    ULong kind;
    ULong channel;
    union {
        struct {
            struct HashTable *table;
            void **request;
            ULong requestedAt;
            ULong uniqueID;
            unsigned char unused[4]; /* stand-in: only the size and the place are known */
            unsigned char askMatch;
        } insert;
        struct {
            struct HashTable *table;
            void **request;
            void **ids;
            void **records;
            ULong requestedAt;
            ULong index;
            unsigned char answered;
            ULong changes;
        } search;
        struct {
            NetAddress address;
            NetAddress peer;
            ULong lastSent;
            ULong started;
            unsigned char done;
        } match;
        struct {
            char name[kSessionNameLen];
            struct HashTable *product;
            ULong lastSent;
            ULong started;
        } version;
    } u;
} SessionEntry;

typedef struct SessionContext {
    struct SessionContext *next;
    NetAddress server;
    unsigned short kind;
    NetSocket *socket;
#if NOVA_VER > 10003
    unsigned char busy;                          /* a name is being resolved */
#endif
    unsigned char sendFailed;
    unsigned char ownsSocket;
    MutexList freeList;
    MutexList recvList;
    MutexList *returnList;
    ULong state;
    ULong receivedAt;
    ULong sentAt;
    unsigned char askTime;
    unsigned char askMatch;
#if NOVA_VER > 10001
    NetAddress local;
    NetAddress proxy;
#endif
    ULong lookups;
    ULong maxLookups;
    struct HashTable *fallback;
    ULong lastChannel;
    SessionEntry *entries;
} SessionContext;

#if !TARGET_OS_MAC
unsigned char (*gReggieSendFailedProc)(NetSocket *s, const NetAddress *from);
int32_t (*gNT_ProbePreJoin)(NetSocket *s, ULong wait, NetAddress *server,
                            const NetAddress *address, NetAddress *out);
#endif

unsigned char gReggieOpen = 0;
SessionContext *gReggieList = 0;
LockData gReggieCritical;

static int32_t _ReggieSearchEnd(SessionContext *ctx, SessionEntry *entry, unsigned char cancel);
static int32_t _ReggieInsertEnd(SessionContext *ctx, SessionEntry *entry, unsigned char cancel);
static int32_t _ReggieMatchBegin(void *ref, const NetAddress *address);
int32_t ReggieChannelOpen(void *ref, ULong *channel);
void ReggieDispose(void *ref, unsigned char graceful);
int32_t ReggieTickle(void *ref);
int32_t ReggiePacket(void *ref, MutexNode *node);
int32_t ReggieCreate(void **out, NetAddress *address, NetSocket *endpoint);
static void _ReggieStripCommands(struct HashTable *t);
static int32_t _ReggieSendText(NetSocket *socket, const NetAddress *to, void **text,
                               unsigned char askTime, unsigned char askMatch
#if NOVA_VER > 10001
                               , unsigned char bound
#endif
);
static void **_ReggieRecordsClone(void **records);
static int32_t _ReggieRecordUpdate(void **records, struct HashTable *reply, unsigned char *updated);
static int32_t _ReggieRecordsMerge(void ***records, void ***ids, char *list);
static int32_t _ReggieServerOffline(SessionContext *ctx);
static void _ReggieIdleCallback(void);
int32_t _ReggieProbePrejoin(NetSocket *socket, ULong wait, NetAddress *server,
                            const NetAddress *address, NetAddress *out);
static int32_t _ReggieRecv_MATCH_TEXT(void *ref, struct HashTable *message, const NetAddress *from);
static int32_t _ReggieChannelClose(SessionContext *ctx, SessionEntry *entry, unsigned char cancel);
unsigned char ReggieSendFailed(NetSocket *s, const NetAddress *from);

/* to the tracker; 1.0.1 has no `bound' */
#if NOVA_VER > 10001
#define SendToServer(ctx, text, askTime, askMatch, bound) \
    _ReggieSendText((ctx)->socket, &(ctx)->server, text, askTime, askMatch, bound)
#else
#define SendToServer(ctx, text, askTime, askMatch, bound) \
    _ReggieSendText((ctx)->socket, &(ctx)->server, text, askTime, askMatch)
#endif

#line 157
static void RecordsEmpty(void **records)
{
    int32_t err = 0;
    ULong i;
    ULong count = IndirectGetSize(records) / sizeof(ReggieRecord);

    for (i = 0; i < count; i++) {
        if (RECORD(records)[i].table != 0) {
            HashDispose(RECORD(records)[i].table);
            RECORD(records)[i].table = 0;
        }
    }
    IndirectSetSize(records, 0);
}

static int32_t _ReggieServerOnline(SessionContext *ctx)
{
    int32_t err = 0;

    if (ctx->state == kSessionOffline)
        ctx->askTime = 1;
    ctx->state = kSessionOnline;
    ctx->sendFailed = 0;
    return err;
}

static SessionEntry *_ReggieVersionChannel(SessionContext *ctx, const char *name)
{
    int32_t err = 0;
    SessionEntry *entry = 0;

    for (entry = ctx->entries; entry != 0; entry = entry->next)
        if (entry->kind == kEntryKindVersion
            && StringCompareSafe(entry->u.version.name, name, kSessionNameLen) == 0)
            return entry;
    return 0;
}

static SessionEntry *FindMatch(SessionContext *ctx, const NetAddress *address)
{
    int32_t err = 0;
    SessionEntry *entry = 0;

    for (entry = ctx->entries; entry != 0; entry = entry->next)
        if (entry->kind == kEntryKindMatch && AddressCompare(&entry->u.match.address, address))
            return entry;
    return 0;
}

static SessionContext *FindSession(NetSocket *socket)
{
    int32_t err = 0;
    SessionContext *ctx = 0;

    for (ctx = gReggieList; ctx != 0; ctx = ctx->next)
        if (ctx->socket == socket)
            return ctx;
    return 0;
}

/* has the peer answered? `out' gets its address */
unsigned char ReggieMatchCheck(void *ref, const NetAddress *address, NetAddress *out)
{
    SessionContext *ctx = ref;
    int32_t err = 0;
    SessionEntry *entry = 0;
    unsigned char done = 0;

    ASSERT(AddressToNetworkStack(address) == 0);
    AddressComposeEmpty(out);
    ReggieTickle(ref);
    TRACE_IF((entry = FindMatch(ctx, address)) == 0, kATErrBadState);
    if ((done = AsByte(entry != 0 && entry->u.match.done)) != 0)
        AddressDuplicate(out, &entry->u.match.peer);
    return done;
}

static int32_t _ReggieVersionEnd(SessionEntry *entry)
{
    int32_t err = 0;

    if (entry->u.version.product != 0) {
        HashDispose(entry->u.version.product);
        entry->u.version.product = 0;
    }
    entry->u.version.name[0] = 0;
    entry->u.version.started = 0;
    entry->u.version.lastSent = 0;
    return err;
}

// WIN106: 0x00500ee5
int32_t ReggieCreate(void **out, NetAddress *address, NetSocket *endpoint)
{
    int32_t err = 0;
    NetSocket *datagram = 0;
    void **request = 0;
    SessionContext *ctx = 0;
    NetAddress tracker;
    unsigned short port;
    ULong ip;
    MutexList *sentList;
    MutexList *freeList;
    MutexList *recvList;
    MutexList *expeditedList;
#if NOVA_VER > 10001
    ULong localIP;
    unsigned short localPort;
#endif

    ASSERT(endpoint == 0 || (int)EndpointGetElem(endpoint) == kListStream
                 || (int)EndpointGetElem(endpoint) == kListDatagram);
    ASSERT(endpoint == 0 || EndpointGetStack(endpoint) == 0);
    ASSERT(endpoint == 0 || EndpointGetStatus(endpoint) == kStateOpen);
    ASSERT(address == 0 || AddressIsEmpty(address) || AddressToNetworkStack(address) == 0);
    *out = 0;
    if (endpoint != 0 && (int)EndpointGetElem(endpoint) != kListDatagram)
        THROW(kATErrBadState);
    if (!gReggieOpen) {
        THROW_ERR(PlatformOpen());
        SystemSetIdleProc(_ReggieIdleCallback);
        THROW_ERR(NetworkStackLoad(1));
        gReggieSendFailedProc = ReggieSendFailed;
        gNT_ProbePreJoin = _ReggieProbePrejoin;
        THROW_ERR(CriticalCreate(gReggieCritical));
        gReggieOpen = 1;
    }
    if (address != 0 && AddressIsEmpty(address)) {
        THROW_ERR(SimpleResolve(0, kTrackerHost, address));
    } else if (address != 0) {
        AddressDecomposeTCPIP(address, &port, &ip);
        if (ip == 0)
            THROW_ERR(SimpleResolve(0, kTrackerHost, address));
        else if (port == 0)
            AddressComposeTCPIP(address, kTrackerPort, ip);
    } else {
        THROW_ERR(SimpleResolve(0, kTrackerHost, &tracker));
        address = &tracker;
    }
    ctx = MemoryAllocate(sizeof(SessionContext));
    THROW_IF(ctx == 0, kATErrNoMemory);
    MemoryClear(ctx, sizeof(SessionContext));
    ctx->next = gReggieList;
    gReggieList = ctx;
    if (endpoint == 0) {
        ctx->ownsSocket = 1;
        ctx->kind = kListDatagram;
        THROW_ERR(QueueCreate(&ctx->freeList));
        THROW_ERR(QueueCreate(&ctx->recvList));
        THROW_ERR(NetworkQueueFill(&ctx->freeList, ctx->kind, 8, kPacketBytes));
        ctx->returnList = &ctx->freeList;
        THROW_IF((datagram = DatagramCreate(0, 0, 0, &ctx->freeList, &ctx->freeList, &ctx->recvList,
                                           &ctx->recvList)) == 0, kATErrNoMemory);
        THROW_ERR(DatagramOpen(datagram, 0));
        endpoint = datagram;
        datagram = 0;
    } else {
        ctx->kind = EndpointGetElem(endpoint);
        THROW_ERR(QueueCreate(&ctx->recvList));
        if ((int)ctx->kind == kListDatagram)
            DatagramGetQueues(endpoint, &sentList, &freeList, &recvList, &expeditedList);
        else
            StreamGetQueues(endpoint, &sentList, &freeList, &recvList, &expeditedList);
        ctx->returnList = freeList;
    }
    AddressDuplicate(&ctx->server, address);
    ctx->socket = endpoint;
    ctx->askTime = 1;
    ctx->askMatch = 1;
    ctx->maxLookups = 4;
    ctx->sentAt = TimerGetSeconds();
    ctx->receivedAt = TimerGetSeconds();
    ctx->state = kSessionConnecting;
#if NOVA_VER > 10001
    if ((int)ctx->kind == kListDatagram)
        DatagramGetAddress(ctx->socket, &ctx->local);
    else
        StreamGetAddress(ctx->socket, &ctx->local, &tracker);
    AddressDecomposeTCPIP(&ctx->local, &localPort, &localIP);
    if (localIP == 0) {
        NetworkStackGetSelfAddress(0, &ctx->local);
        AddressDecomposeTCPIP(&ctx->local, 0, &localIP);
        AddressComposeTCPIP(&ctx->local, localPort, localIP);
    }
    AddressComposeEmpty(&ctx->proxy);
#endif
    THROW_IF((ctx->fallback = HashCreate(kHashFlags)) == 0, kATErrNoMemory);
    THROW_IF((request = IndirectInitialize("PING", StringGetLength("PING"))) == 0, kATErrNoMemory);
    THROW_ERR(SendToServer(ctx, request, 0, 0, AddressIsEmpty(&ctx->proxy)));
done:
    if (datagram != 0)
        DatagramDispose(datagram);
    if (request != 0)
        IndirectDeallocate(request);
    if (err != 0 && ctx != 0)
        ReggieDispose(ctx, 0);
    else
        *out = ctx;
    return err;
}

// WIN106: 0x00500317
int32_t ReggiePacket(void *ref, MutexNode *node)
{
    SessionContext *ctx = ref;
    int32_t err = 0;
    SessionEntry *entry = 0;
    void **reply = 0;
    struct HashTable *message = 0;
    char *key;
    char *field;
    char *value;
    char text[kTextBytes] = "";
#if NOVA_VER > 10003
    char host[kTextBytes];
#endif
    unsigned char updated;
    char name[kTextBytes];
    NetChunk *chunk;
    ULong i;
    ULong channel = 0;
    ULong index = 0;

    if (SystemCheckCallback()) {
        QueueInsert(&ctx->recvList, node);
        node = 0;
        goto done;
    }
    if ((int)ctx->kind == kListDatagram) {
        NetPacket *packet = (NetPacket *)node;
        unsigned char ours = 0;

        if (AddressCompare(&packet->address, &ctx->server))
            ours = 1;
        else if (StringCompareSafe(packet->data, "REGGIE", 6) == 0)
            ours = 1;
        else if (StringCompareSafe(packet->data, "RESULT", 6) == 0)
            ours = 1;
        else if (StringCompareSafe(packet->data, "PROBE", 5) == 0)
            ours = 1;
        else if (StringCompareSafe(packet->data, "MATCH", 5) == 0)
            ours = 1;
        if (!ours)
            goto done;
        if (packet->length == packet->capacity)
            packet->data[packet->capacity - 1] = 0;
        else
            packet->data[packet->length] = 0;
        message = HashInitialize(kHashFlags, packet->data);
    } else if ((int)ctx->kind == kListStream) {
        chunk = (NetChunk *)node;
        if (chunk->length == chunk->size)
            chunk->data[chunk->size - 1] = 0;
        else
            chunk->data[chunk->length] = 0;
        message = HashInitialize(kHashFlags, chunk->data);
    } else {
        goto done;
    }
    /* BUG: takes the first field out when it is not REGGIE, by the name REGGIE */
    if (message != 0 && HashIndex(message, 0, &key, &value) != 0 && StringCompare(key, "REGGIE")) {
        StringCopySafe(text, value, sizeof(text));
        HashRemove(message, "REGGIE");
    }
    if (message != 0 && HashLookup(message, "TIME", 0) != 0)
        ctx->askTime = 0;
    if (ctx->state != kSessionOnline)
        _ReggieServerOnline(ctx);
    ctx->receivedAt = TimerGetSeconds();
    ctx->sentAt = 0;
    value = HashLookup(message, "CHANNEL", 0); /* BUG: message may be 0 */
    if (value != 0)
        channel = StringToNumber(value);
    for (entry = ctx->entries; entry != 0 && entry->channel != channel; entry = entry->next)
        ;
    /* an empty arm: a client ignores these */
    if (message != 0 && HashIndex(message, 0, &key, &value) != 0) {
        switch (*key) {
        case 'I':
            if (StringCompare(key, "INSERT") == 0) {
            }
            break;
        case 'C':
            if (StringCompare(key, "CANCEL") == 0) {
            }
            break;
        case 'S':
            if (StringCompare(key, "SELECT") == 0) {
            }
            break;
        case 'U':
            if (StringCompare(key, "UPDATE") == 0 && entry != 0) {
                value = HashLookup(message, "INDEX", 0);
                if (value == 0 || *value == 0) {
                    THROW_ERR(HashInsert(message, "ERROR", "Could not find a valid INDEX token"));
                    THROW_IF((reply = HashSave(message)) == 0, kATErrNoMemory);
                    THROW_ERR(SendToServer(ctx, reply, 0, 0, 0));
                } else {
                    index = StringToNumber(value);
                    if (index > entry->u.search.index) {
                        break;
                    } else if (index < entry->u.search.index) {
                        THROW_ERR(HashInsert(message, "RESULT", ""));
                        THROW_IF((reply = HashSave(message)) == 0, kATErrNoMemory);
                        THROW_ERR(SendToServer(ctx, reply, 0, 0, 0));
                    } else {
                        value = HashLookup(message, "DATA", 0);
                        if (value != 0 && *value != 0) {
                            if (_ReggieRecordsMerge(&entry->u.search.records, &entry->u.search.ids,
                                                    value) != 0)
                                break;
                            entry->u.search.changes++;
                            entry->u.search.answered = 1;
                            while (HashRemove(message, "DATA"))
                                ;
                        } else if (index == 0 && !entry->u.search.answered) {
                            entry->u.search.changes++;
                            entry->u.search.answered = 1;
                        }
                        THROW_ERR(HashInsert(message, "RESULT", ""));
                        THROW_IF((reply = HashSave(message)) == 0, kATErrNoMemory);
                        THROW_ERR(SendToServer(ctx, reply, 0, 0, 0));
                        entry->u.search.index++;
                        entry->u.search.requestedAt = 0;
                        if (entry->u.search.request != 0) {
                            IndirectDeallocate(entry->u.search.request);
                            entry->u.search.request = 0;
                        }
                        ReggieTickle(ctx);
                    }
                }
            }
            break;
        case 'L':
            if (StringCompare(key, "LOOKUP") == 0) {
            }
            break;
        case 'P':
            if (StringCompare(key, "PING") == 0) {
                THROW_ERR(HashInsert(message, "RESULT", ""));
                THROW_IF((reply = HashSave(message)) == 0, kATErrNoMemory);
                THROW_ERR(SendToServer(ctx, reply, 0, 0, 0));
            } else if (StringCompare(key, "PROBE") == 0) {
                if (ctx->askMatch)
                    ctx->askMatch = 0;
            }
            break;
        case 'M':
            if (StringCompare(key, "MATCH") == 0)
                THROW_ERR(_ReggieRecv_MATCH_TEXT(ref, message,
                                        (int)ctx->kind == kListDatagram ? &((NetPacket *)node)->address : 0));
            break;
        case 'R':
            if (StringCompare(key, "RESULT") == 0) {
#if NOVA_VER > 10001
                value = HashLookup(message, "$PROXY", 0);
                if (value != 0 && *value != 0 && AddressIsEmpty(&ctx->proxy)) {
#if NOVA_VER > 10003
                    ctx->busy = 1;
                    value = StringCopySafe(host, value, sizeof(host));
#endif
                    TRACE_ERR(SimpleResolve(0, value, &ctx->proxy));
#if NOVA_VER > 10003
                    ctx->busy = 0;
#endif
                }
#endif
                if (HashIndex(message, 1, &key, &value) == 0)
                    break;
                switch (*key) {
                case 'I':
                    if (StringCompare(key, "INSERT") == 0 && entry != 0
                        && (value == 0 || *value == 0)) {
                        entry->u.insert.requestedAt = 0;
                        if (entry->u.insert.uniqueID == 0) {
                            value = HashLookup(message, "$UNIQUEID", 0);
                            if (value != 0)
                                entry->u.insert.uniqueID = StringToNumber(value);
                        }
                    }
                    break;
                case 'C':
                    if (StringCompare(key, "CANCEL") == 0 && entry != 0
                        && (value == 0 || *value == 0)) {
                        if (entry->kind == kEntryKindInsert) {
                            entry->u.insert.uniqueID = 0;
                        } else if (entry->kind == kEntryKindSearch) {
                            entry->u.search.requestedAt = 0;
                            if (entry->u.search.request != 0) {
                                IndirectDeallocate(entry->u.search.request);
                                entry->u.search.request = 0;
                            }
                        }
                    }
                    break;
                case 'S':
                    if (StringCompare(key, "SELECT") == 0 && entry != 0
                        && (value == 0 || *value == 0)) {
                        entry->u.search.requestedAt = 0;
                        if (entry->u.search.request != 0) {
                            IndirectDeallocate(entry->u.search.request);
                            entry->u.search.request = 0;
                        }
                    }
                    break;
                case 'U':
                    if (StringCompare(key, "UPDATE") == 0 && (value == 0 || *value == 0)) {
                    }
                    break;
                case 'L':
                    if (StringCompare(key, "LOOKUP") == 0) {
                        updated = 0;
#if NOVA_VER <= 10001
                        if (value == 0 || *value == 0) {
                            _ReggieStripCommands(message);
                            for (i = 0; HashIndex(message, i, &field, &value) != 0
                                            && *field != '$'; i++)
                                ;
                            if (StringCompare(field, "$UNIQUEID") == 0) {
#else
                        if (value != 0 && *value != 0) {
                            _ReggieStripCommands(message);
                            for (i = 0; HashIndex(message, i, &field, &value) != 0
                                            && *field != '$'; i++)
                                ;
                            if (field != 0 && StringCompare(field, "$PRODUCT") == 0) {
                                if ((entry = _ReggieVersionChannel(ctx, value)) != 0
                                    && entry->u.version.product != 0) {
                                    HashDispose(entry->u.version.product);
                                    entry->u.version.product = 0;
                                }
                            }
                        } else {
                            _ReggieStripCommands(message);
                            for (i = 0; HashIndex(message, i, &field, &value) != 0
                                            && *field != '$'; i++)
                                ;
                            if (field != 0 && StringCompare(field, "$UNIQUEID") == 0) {
#endif
                                if (entry != 0) {
                                    THROW_ERR(_ReggieRecordUpdate(entry->u.search.records, message,
                                                                  &updated));
                                    if (updated) {
                                        if (ctx->lookups != 0)
                                            ctx->lookups--;
                                        entry->u.search.changes++;
                                        ReggieTickle(ctx);
                                    }
                                }
#if NOVA_VER <= 10001
                            } else if (StringCompare(field, "$PRODUCT") == 0) {
#else
                            } else if (field != 0 && StringCompare(field, "$PRODUCT") == 0) {
#endif
                                if ((entry = _ReggieVersionChannel(ctx, value)) != 0) {
                                    if (entry->u.version.product != 0) {
                                        HashDispose(entry->u.version.product);
                                        entry->u.version.product = 0;
                                    }
                                    entry->u.version.started = 0;
                                    entry->u.version.lastSent = 0;
                                    entry->u.version.product = message;
                                    message = 0;
                                }
                            }
                        }
                    }
                    break;
                case 'P':
                    if (StringCompare(key, "PING") == 0) {
                        if (value == 0 || *value == 0) {
                        }
                    } else if (StringCompare(key, "PROBE") == 0) {
                        if (value == 0 || *value == 0) {
                        }
                    }
                    break;
                case 'R':
                    if (StringCompare(key, "RELAY") == 0 && (value == 0 || *value == 0)) {
                    }
                    break;
                case 'M':
                    if (StringCompare(key, "MATCH") == 0 && entry != 0
                        && (value == 0 || *value == 0)) {
                        AddressDuplicate(&entry->u.match.peer, &((NetPacket *)node)->address);
                        entry->u.match.done = 1;
                        entry->u.match.started = 0;
                        entry->u.match.lastSent = 0;
                        AddressTranscribe(&entry->u.match.peer, name);
                    }
                    break;
                }
            } else if (StringCompare(key, "RELAY") == 0) {
            }
            break;
        }
    }
done:
    if (node != 0)
        QueueInsert(ctx->returnList, node);
    if (reply != 0)
        IndirectDeallocate(reply);
    if (message != 0)
        HashDispose(message);
    return err;
}

// WIN106: 0x005002bb
unsigned char ReggieSendFailed(NetSocket *s, const NetAddress *from)
{
    SessionContext *ctx;
    unsigned char seen;
    int32_t err;

    err = 0;
    ctx = 0;
    seen = false;
    if (gReggieOpen != 0) {
        CriticalEnter(gReggieCritical);
        for (ctx = gReggieList; ctx != 0; ctx = ctx->next) {
            if (AddressCompare(from, &ctx->server) != 0)
                seen = ctx->sendFailed = true;
        }
        CriticalLeave(gReggieCritical);
    }
    return seen;
}

// WIN106: 0x004ffb58
int32_t ReggieTickle(void *ref)
{
    SessionContext *ctx = ref;
    int32_t err = 0;
    unsigned char ping = 0;
    void **records = 0;
    void **request = 0;
    SessionEntry *entry = 0;
    MutexNode *node = 0;
    ULong i;
    ULong count;
    ULong now;
    ULongLong millis;
    char name[kTextBytes];
    char text[kTextBytes];

#if NOVA_VER > 10003
    if (ctx->busy)
        goto done;
#endif
    while ((node = QueueRemove(&ctx->recvList)) != 0) {
        err = ReggiePacket(ref, node);
        node = 0;
        THROW_ERR(err);
    }
    now = TimerGetSeconds();
    millis = TimerGetMilliseconds();
    if (ctx->ownsSocket && QueueIsEmpty(&ctx->freeList))
        THROW_ERR(NetworkQueueFill(&ctx->freeList, ctx->kind, 4, kPacketBytes));
    if (ctx->state != kSessionOffline) {
        for (entry = ctx->entries; entry != 0; entry = entry->next) {
            if (entry->kind == kEntryKindSearch) {
                count = IndirectGetSize(entry->u.search.records) / sizeof(ReggieRecord);
                records = entry->u.search.records;
                for (i = 0; i < count; i++) {
                    ULong askAt = RECORD(records)[i].askAt;

                    if (askAt != 0) {
                        if (askAt == -1 && ctx->lookups < ctx->maxLookups)
                            RECORD(records)[i].askAt = now;
                        if (RECORD(records)[i].askAt <= now) {
                            StringFormatSafe(text, sizeof(text), "LOOKUP CHANNEL=%lu $UNIQUEID=%lu",
                                             entry->channel, RECORD(records)[i].id);
                            THROW_IF((request =
                                IndirectInitialize(text, StringGetLength(text))) == 0,
                                     kATErrNoMemory);
                            THROW_ERR(SendToServer(ctx, request, 0, 0, 0));
                            RECORD(records)[i].askAt = now + 5;
                            IndirectDeallocate(request);
                            request = 0;
                            ctx->lookups++;
                        }
                    }
                }
            }
        }
        i = ctx->state == kSessionConnecting ? 4 : 10; /* seconds until a request is sent again */
        for (entry = ctx->entries; entry != 0; entry = entry->next) {
            switch (entry->kind) {
            case kEntryKindInsert:
                if ((entry->u.insert.askMatch && !ctx->askMatch)
                    || (entry->u.insert.requestedAt != 0 && now - entry->u.insert.requestedAt >= i)) {
                    THROW_ERR(SendToServer(ctx, entry->u.insert.request, ctx->askTime, ctx->askMatch, 1));
                    ctx->sentAt = 0;
                    entry->u.insert.requestedAt = now;
                    entry->u.insert.askMatch = ctx->askMatch;
                }
                break;
            case kEntryKindSearch:
                if (entry->u.search.requestedAt != 0 && now - entry->u.search.requestedAt >= i) {
                    THROW_ERR(SendToServer(ctx, entry->u.search.request, ctx->askTime, 0, 0));
                    ctx->sentAt = 0;
                    entry->u.search.requestedAt = now;
                }
                break;
            case kEntryKindMatch:
                if (entry->u.match.started == 0)
                    break;
                if (millis - entry->u.match.lastSent >= kMatchAgainMs) {
                    if (millis - entry->u.match.started > kMatchMs) {
                        entry->u.match.started = 0;
                        entry->u.match.lastSent = 0;
                    } else {
                        if (ctx->askMatch) {
                            StringFormat(text, "MATCH CHANNEL=%ld", entry->channel);
                            THROW_IF((request =
                                IndirectInitialize(text, StringGetLength(text))) == 0,
                                     kATErrNoMemory);
                            THROW_ERR(SimpleSend(ctx->socket, &entry->u.match.address, request));
                            IndirectDeallocate(request);
                            request = 0;
                        }
                        AddressTranscribe(&entry->u.match.address, name);
                        StringFormat(text, "RELAY=%s MATCH CHANNEL=%ld", name, entry->channel);
                        THROW_IF((request =
                            IndirectInitialize(text, StringGetLength(text))) == 0,
                                 kATErrNoMemory);
                        THROW_ERR(SendToServer(ctx, request, 0, 0, 0));
                        ctx->sentAt = 0;
                        entry->u.match.lastSent = millis;
                        IndirectDeallocate(request);
                        request = 0;
                    }
                }
                break;
            case kEntryKindVersion:
                if (entry->u.version.started != 0 && millis - entry->u.version.lastSent >= kVersionAgainMs) {
                    if (millis - entry->u.version.started > kVersionMs) {
                        entry->u.version.started = 0;
                        entry->u.version.lastSent = 0;
                    } else {
                        StringFormat(text, "LOOKUP $PRODUCT=%s", entry->u.version.name); /* BUG: without quotes a name ends at its first space */
                        THROW_IF((request =
                            IndirectInitialize(text, StringGetLength(text))) == 0,
                                 kATErrNoMemory);
                        THROW_ERR(SendToServer(ctx, request, 0, 0, 0));
                        ctx->sentAt = 0;
                        entry->u.version.lastSent = millis;
                        IndirectDeallocate(request);
                        request = 0;
                    }
                }
                break;
            }
        }
    }
    switch (ctx->state) {
    case kSessionOffline:
        if (now - ctx->receivedAt < 10 * kSecondsPerMinute) {
            if (now - ctx->sentAt > kSecondsPerMinute)
                ping = 1;
        } else if (now - ctx->receivedAt < 30 * kSecondsPerMinute) {
            if (now - ctx->sentAt > 3 * kSecondsPerMinute)
                ping = 1;
        } else if (now - ctx->receivedAt < kSecondsPerHour) {
            if (now - ctx->sentAt > 6 * kSecondsPerMinute)
                ping = 1;
        } else if (now - ctx->receivedAt < kSecondsPerDay) {
            if (now - ctx->sentAt > 15 * kSecondsPerMinute)
                ping = 1;
        } else {
            if (now - ctx->sentAt > kSecondsPerHour)
                ping = 1;
        }
        break;
    case kSessionConnecting:
        if (ctx->sendFailed && now - ctx->receivedAt > kFailedSeconds)
            _ReggieServerOffline(ctx);
        else if (now - ctx->receivedAt > kConnectSeconds)
            _ReggieServerOffline(ctx);
        break;
    case kSessionOnline:
        if (ctx->sendFailed && now - ctx->receivedAt > kFailedSeconds)
            _ReggieServerOffline(ctx);
        else if (now - ctx->receivedAt > kLostSeconds)
            _ReggieServerOffline(ctx);
        else if (ctx->sentAt == 0 && now - ctx->receivedAt >= kPingSeconds)
            ping = 1;
        else if (ctx->sentAt != 0 && now - ctx->sentAt >= kPingAgainSeconds)
            ping = 1;
        break;
    }
    if (ping) {
        THROW_IF((request = IndirectInitialize("PING", StringGetLength("PING"))) == 0, kATErrNoMemory);
        THROW_ERR(SendToServer(ctx, request, 0, 0, AddressIsEmpty(&ctx->proxy)));
        ctx->sentAt = now;
        IndirectDeallocate(request);
        request = 0;
    }
done:
    if (request != 0)
        IndirectDeallocate(request);
    return err;
}

// WIN106: 0x004ffa4d
void ReggieDispose(void *ref, unsigned char graceful)
{
    SessionContext *ctx = ref;
    int32_t err = 0;
    int32_t e = 0;
    SessionContext **link;

    CriticalEnter(gReggieCritical);
    for (link = &gReggieList; *link != 0; link = &(*link)->next) {
        if (*link == ctx) {
            *link = ctx->next;
            break;
        }
    }
    CriticalLeave(gReggieCritical);
    while (ctx->entries != 0)
        if (_ReggieChannelClose(ctx, ctx->entries, graceful) != 0)
            _ReggieChannelClose(ctx, ctx->entries, 0);
    if (ctx->ownsSocket) {
        if (ctx->socket != 0) {
            DatagramClose(ctx->socket, graceful);
            DatagramDispose(ctx->socket);
            ctx->socket = 0;
        }
        QueueEmpty(&ctx->recvList);
        QueueDispose(&ctx->recvList);
        QueueEmpty(&ctx->freeList);
        QueueDispose(&ctx->freeList);
    } else {
        QueueEmpty(&ctx->recvList);
        QueueDispose(&ctx->recvList);
    }
    if (ctx->fallback != 0) {
        HashDispose(ctx->fallback);
        ctx->fallback = 0;
    }
    MemoryDeallocate(ctx);
}

// WIN106: 0x004ffa11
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

// WIN106: 0x004ff960
static int32_t _ReggieChannelClose(SessionContext *ctx, SessionEntry *entry, unsigned char cancel)
{
    int32_t err = 0;
    SessionEntry **link = 0;
    int32_t dropped;

    switch (entry->kind) {
    case kEntryKindInsert:
        THROW_ERR(_ReggieInsertEnd(ctx, entry, cancel));
        break;
    case kEntryKindSearch:
        THROW_ERR(_ReggieSearchEnd(ctx, entry, cancel));
        break;
    case kEntryKindMatch:
        break;
    case kEntryKindVersion:
        dropped = _ReggieVersionEnd(entry);
        break;
    }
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

// WIN106: 0x004ff862
static int32_t _ReggieInsertEnd(SessionContext *ctx, SessionEntry *entry, unsigned char cancel)
{
    int32_t err = 0;
    int32_t e = 0;
    char text[kTextBytes];

    if (cancel) {
#if NOVA_VER > 10001
        if (entry->u.insert.request != 0)
#endif
            IndirectDeallocate(entry->u.insert.request);
        entry->u.insert.request = 0;
        entry->u.insert.requestedAt = 0;
        StringFormat(text, "CANCEL CHANNEL=%lu", entry->channel);
        THROW_IF((entry->u.insert.request =
            IndirectInitialize(text, StringGetLength(text))) == 0,
                 kATErrNoMemory);
        THROW_ERR(SendToServer(ctx, entry->u.insert.request, 0, 0, 0));
        ctx->sentAt = 0;
        entry->u.insert.requestedAt = TimerGetSeconds();
    } else {
        if (entry->u.insert.table != 0) {
            HashDispose(entry->u.insert.table);
            entry->u.insert.table = 0;
        }
        if (entry->u.insert.request != 0) {
            IndirectDeallocate(entry->u.insert.request);
            entry->u.insert.request = 0;
        }
        entry->u.insert.requestedAt = 0;
    }
done:
    if (cancel)
        _ReggieInsertEnd(ctx, entry, 0);
    return err;
}

/* V106 stand-in: 1.0.8's function on the older records; the exe has its literals only */
int32_t ReggieInsertBegin(void *ref, ULong channel, struct HashTable *record)
{
    SessionContext *ctx = ref;
    int32_t err = 0;
    SessionEntry *entry = 0;
    void **fields = 0;
    char text[kTextBytes];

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
    THROW_IF((entry->u.insert.table = HashClone(record)) == 0, kATErrNoMemory);
    StringFormat(text, "INSERT CHANNEL=%lu ", channel);
    THROW_IF((entry->u.insert.request = IndirectInitialize(text, StringGetLength(text))) == 0, kATErrNoMemory);
    THROW_IF((fields = HashSave(entry->u.insert.table)) == 0, kATErrNoMemory);
    THROW_ERR(IndirectAppend(entry->u.insert.request, fields));
    THROW_ERR(SendToServer(ctx, entry->u.insert.request, ctx->askTime, ctx->askMatch, 1));
    ctx->sentAt = 0;
    entry->u.insert.requestedAt = TimerGetSeconds();
    entry->u.insert.askMatch = ctx->askMatch;
done:
    if (fields != 0)
        IndirectDeallocate(fields);
    if (err != 0 && entry != 0)
        _ReggieChannelClose(ctx, entry, 0);
    return err;
}

/* asks a peer to meet, at its address and by way of the tracker */
// WIN106: 0x004ff649
static int32_t _ReggieMatchBegin(void *ref, const NetAddress *address)
{
    SessionContext *ctx = ref;
    int32_t err = 0;
    void **request = 0;
    SessionEntry *entry = 0;
    ULong channel = 0;
    char name[kTextBytes];
    char text[kTextBytes];

    ASSERT(AddressToNetworkStack(address) == 0);
    entry = FindMatch(ctx, address);
    if (entry == 0) {
        THROW_ERR(ReggieChannelOpen(ctx, &channel));
        THROW_IF((entry = MemoryAllocate(sizeof(SessionEntry))) == 0, kATErrNoMemory);
        MemoryClear(entry, sizeof(SessionEntry));
        entry->next = ctx->entries;
        ctx->entries = entry;
        entry->kind = kEntryKindMatch;
        entry->channel = channel;
        AddressDuplicate(&entry->u.match.address, address);
        AddressComposeEmpty(&entry->u.match.peer);
        entry->u.match.done = 0;
    }
    if (!entry->u.match.done) {
        if (ctx->askMatch) {
            StringFormat(text, "MATCH CHANNEL=%ld", entry->channel);
            THROW_IF((request = IndirectInitialize(text, StringGetLength(text))) == 0, kATErrNoMemory);
            THROW_ERR(SimpleSend(ctx->socket, &entry->u.match.address, request));
            IndirectDeallocate(request);
            request = 0;
        }
        AddressTranscribe(&entry->u.match.address, name);
        StringFormat(text, "RELAY=%s MATCH CHANNEL=%ld", name, entry->channel);
        THROW_IF((request = IndirectInitialize(text, StringGetLength(text))) == 0, kATErrNoMemory);
        THROW_ERR(SendToServer(ctx, request, 0, 0, 0));
        ctx->sentAt = 0;
        entry->u.match.lastSent = TimerGetMilliseconds();
        /* BUG: reads a version entry's field, inside the peer's address here */
        entry->u.match.started = entry->u.version.lastSent;
    }
done:
    if (request != 0)
        IndirectDeallocate(request);
    return err;
}

/* answers a peer that wants to meet, at $ADDRESS if the message has one */
// WIN106: 0x004ff556
static int32_t _ReggieRecv_MATCH_TEXT(void *ref, struct HashTable *message, const NetAddress *from)
{
    SessionContext *ctx = ref;
    int32_t err = 0;
    void **reply = 0;
    char *value;
    NetAddress address;
#if NOVA_VER > 10003
    char host[kTextBytes];
#endif
    char text[kTextBytes];

    value = HashLookup(message, "$ADDRESS", 0);
    if (value != 0 && *value != 0) {
#if NOVA_VER > 10003
        ctx->busy = 1;
        value = StringCopySafe(host, value, sizeof(host));
        THROW_ERR(SimpleResolve(0, value, &address));
#else
        THROW_ERR(SimpleResolve(0, value, &address));
#endif
        from = &address;
    }
    if (from != 0) {
        THROW_ERR(HashInsert(message, "RESULT", ""));
        THROW_IF((reply = HashSave(message)) == 0, kATErrNoMemory);
        THROW_ERR(SimpleSend(ctx->socket, from, reply));
        AddressTranscribe(from, text);
    }
done:
    if (reply != 0)
        IndirectDeallocate(reply);
#if NOVA_VER > 10003
    ctx->busy = 0;
#endif
    return err;
}

/* V106 stand-in: 1.0.8's function on the older records; the exe has its literals only */
int32_t ReggieSearchBegin(void *ref, ULong channel, struct HashTable *record)
{
    SessionContext *ctx = ref;
    int32_t err = 0;
    SessionEntry *entry = 0;
    void **fields = 0;
    char text[kTextBytes];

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
    THROW_IF((entry->u.search.table = HashClone(record)) == 0, kATErrNoMemory);
    THROW_IF((entry->u.search.ids = IndirectAllocate(0)) == 0, kATErrNoMemory);
    THROW_IF((entry->u.search.records = IndirectAllocate(0)) == 0, kATErrNoMemory);
    THROW_IF(HashLookup(record, "$KIND", 0) == 0, kATErrBadState);
    if (HashLookup(record, "LIMIT", 0) == 0)
        THROW_ERR(HashAppend(entry->u.search.table, "LIMIT", "1000"));
    StringFormat(text, "SELECT CHANNEL=%lu ", channel);
    THROW_IF((entry->u.search.request = IndirectInitialize(text, StringGetLength(text))) == 0, kATErrNoMemory);
    THROW_IF((fields = HashSave(entry->u.search.table)) == 0, kATErrNoMemory);
    THROW_ERR(IndirectAppend(entry->u.search.request, fields));
    THROW_ERR(SendToServer(ctx, entry->u.search.request, ctx->askTime, 0, 0));
    ctx->sentAt = 0;
    entry->u.search.requestedAt = TimerGetSeconds();
done:
    if (fields != 0)
        IndirectDeallocate(fields);
    if (err != 0 && entry != 0)
        _ReggieChannelClose(ctx, entry, 0);
    return err;
}

#if NOVA_VER > 10001
/* a found record's address, its bound one behind our own proxy. Stand-in: no version links it; the exe has
   its three keys in this order, their use and the name are the later versions' */
int32_t ReggieSearchAddress(void *ref, struct HashTable *record, NetAddress *address)
{
    SessionContext *ctx = ref;
    int32_t err = 0;
    char *bound = HashLookup(record, "$BOUND", 0);
    char *proxy = HashLookup(record, "$PROXY", 0);
    char *text = HashLookup(record, "$ADDRESS", 0);
    NetAddress peer;

    AddressComposeEmpty(address);
    if (bound != 0 && proxy != 0) {
        THROW_ERR(SimpleResolve(0, proxy, &peer));
        if (AddressCompare(&peer, &ctx->proxy))
            text = bound;
    }
    if (text != 0 && *text != 0)
        THROW_ERR(SimpleResolve(0, text, address));
done:
    return err;
}
#endif

// WIN106: 0x004ff3bc
int32_t _ReggieProbePrejoin(NetSocket *socket, ULong wait, NetAddress *server,
                            const NetAddress *address, NetAddress *out)
{
    int32_t err = 0;
    unsigned char created = 0;
    void *ctx = 0;
    ULongLong start;

    ASSERT(AddressToNetworkStack(address) == 0);
    AddressComposeEmpty(out);
    ctx = FindSession(socket);
    if (ctx == 0) {
        created = 1;
        THROW_ERR(ReggieCreate(&ctx, server, socket));
    }
    THROW_ERR(_ReggieMatchBegin(ctx, address));
    start = TimerGetMilliseconds();
    if (wait == 0 || wait > kMaxPrejoinMs)
        wait = kPrejoinMs;
    /* BUG: an answer does not end the wait */
    do {
#if TARGET_OS_MAC
        if (SystemMacOSXOrLater())
            SystemIdle();
        else
#endif
            SystemYield();
        ReggieMatchCheck(ctx, address, out);
    } while (TimerGetMilliseconds() - start < wait);
done:
    if (ctx != 0 && created)
        ReggieDispose(ctx, 1);
    return err;
}

// WIN106: 0x004ff22c
static int32_t _ReggieSearchEnd(SessionContext *ctx, SessionEntry *entry, unsigned char cancel)
{
    int32_t err = 0;
    void **request = 0;
    char text[kTextBytes];

    if (cancel) {
        StringFormat(text, "CANCEL CHANNEL=%lu", entry->channel);
        THROW_IF((request = IndirectInitialize(text, StringGetLength(text))) == 0, kATErrNoMemory);
        THROW_ERR(SendToServer(ctx, request, 0, 0, 0));
        ctx->sentAt = 0;
        entry->u.search.changes++;
    } else {
        if (entry->u.search.table != 0) {
            HashDispose(entry->u.search.table);
            entry->u.search.table = 0;
        }
        if (entry->u.search.request != 0) {
            IndirectDeallocate(entry->u.search.request);
            entry->u.search.request = 0;
        }
        if (entry->u.search.ids != 0) {
            IndirectDeallocate(entry->u.search.ids);
            entry->u.search.ids = 0;
        }
        if (entry->u.search.records != 0) {
            RecordsEmpty(entry->u.search.records);
            IndirectDeallocate(entry->u.search.records);
            entry->u.search.records = 0;
        }
    }
done:
    if (cancel)
        _ReggieSearchEnd(ctx, entry, 0);
    if (request != 0)
        IndirectDeallocate(request);
    return err;
}

// WIN106: 0x004ff0a8
int32_t ReggieVersionBegin(void *ref, const char *name)
{
    SessionContext *ctx = ref;
    int32_t err = 0;
    void **request = 0;
    SessionEntry *entry = 0;
    ULong channel = 0;
    char text[kTextBytes];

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
        THROW_IF((entry->u.version.product = HashCreate(kHashFlags)) == 0, kATErrNoMemory);
        THROW_ERR(HashAppend(entry->u.version.product, "$PRODUCT", entry->u.version.name));
    }
    /* BUG: the request is never freed */
    StringFormat(text, "LOOKUP $PRODUCT='%s'", entry->u.version.name);
    THROW_IF((request = IndirectInitialize(text, StringGetLength(text))) == 0, kATErrNoMemory);
    THROW_ERR(SendToServer(ctx, request, 0, 0, 0));
    ctx->sentAt = 0;
    entry->u.version.lastSent = TimerGetMilliseconds();
    entry->u.version.started = entry->u.version.lastSent;
done:
    return err;
}

/* V106 stand-in: the linker strips this; the exe keeps its literal */
char *ReggieGetVersion(struct HashTable *message)
{
    return HashLookup(message, "$VERSION", 0);
}

/* the tracker's answer for a product, an empty table until there is one */
// WIN106: 0x004ff03e
void *ReggieVersionCheck(void *ref, const char *name)
{
    SessionContext *ctx = ref;
    int32_t err = 0;
    SessionEntry *entry = 0;
    void *found = 0;

    ReggieTickle(ref);
    entry = _ReggieVersionChannel(ctx, name);
    if (entry != 0 && entry->u.version.product != 0)
        found = entry->u.version.product;
    else
        found = ctx->fallback;
    return found;
}

// WIN106: 0x004ff021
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
}

/* the entries start over once the tracker answers again */
// WIN106: 0x004fef46
static int32_t _ReggieServerOffline(SessionContext *ctx)
{
    int32_t err = 0;
    SessionEntry *entry = 0;

    ctx->state = kSessionOffline;
    ctx->sentAt = TimerGetSeconds();
    ctx->askTime = 0;
    ctx->sendFailed = 0;
    for (entry = ctx->entries; entry != 0; entry = entry->next) {
        switch (entry->kind) {
        case kEntryKindInsert:
            entry->u.insert.uniqueID = 0;
            break;
        case kEntryKindSearch:
            if (entry->u.search.records != 0)
                RecordsEmpty(entry->u.search.records);
            if (entry->u.search.ids != 0)
                IndirectSetSize(entry->u.search.ids, 0);
            entry->u.search.index = 0;
            entry->u.search.answered = 0;
            entry->u.search.changes++;
            break;
        case kEntryKindVersion:
            break;
        }
    }
    return 0;
}

/* list: "id@index" puts a record in, "-id" takes it out */
// WIN106: 0x004feac3
static int32_t _ReggieRecordsMerge(void ***records, void ***ids, char *list)
{
    int32_t err = 0;
    void **newIDs = 0;
    void **newRecords = 0;
    ULong idCount;
    ULong recordCount;
    char *next;
    char *word;
    ULong index;
    ULong id;
    ReggieRecord record;
    struct HashTable *table = 0;

    if (list != 0 && *list != 0) {
        THROW_IF((newIDs = IndirectDuplicate(*ids)) == 0, kATErrNoMemory);
        THROW_IF((newRecords = _ReggieRecordsClone(*records)) == 0, kATErrNoMemory);
        idCount = IndirectGetSize(newIDs) / sizeof(ULong);
        recordCount = IndirectGetSize(newRecords) / sizeof(ReggieRecord);
        next = 0;
        while ((word = StringTokenize(list, ',', &next)) != 0) {
            unsigned char remove = 0;
            unsigned char moved = 0;
            ULong i;
            ULong j;

            id = index = 0;
            while (*word != 0 && (*word < '0' || *word > '9')) {
                if (*word == '-')
                    remove = 1;
                word++;
            }
            while (*word != 0 && *word >= '0' && *word <= '9') {
                id = id * 10 + (*word - '0');
                word++;
            }
            while (*word != 0 && *word != '@')
                word++;
            if (*word++ == '@') {
                while (*word != 0 && (*word < '0' || *word > '9'))
                    word++;
                while (*word != 0 && *word >= '0' && *word <= '9') {
                    index = index * 10 + (*word - '0');
                    word++;
                }
            } else {
                index = -1;
            }
            for (i = 0; i < idCount && id != (*(ULong **)newIDs)[i]; i++)
                ;
            if (remove) {
                if (i < idCount) {
                    THROW_ERR(IndirectSpliceData(newIDs, i * sizeof(ULong), sizeof(ULong), 0, 0));
                    idCount--;
                } else {
                    remove = 0;
                }
            } else if (i < idCount) {
                if (index == -1) {
                    moved = 1;
                } else if (index < idCount) {
                    moved = 1;
                    if (i < index)
                        THROW_ERR(IndirectShuffle(newIDs, i * sizeof(ULong), sizeof(ULong),
                                                 (index - i) * sizeof(ULong)));
                    else if (i > index)
                        THROW_ERR(IndirectShuffle(newIDs, index * sizeof(ULong),
                                                 (i - index) * sizeof(ULong), sizeof(ULong)));
                }
            } else {
                if (index == -1)
                    THROW_ERR(IndirectAppendData(newIDs, &id, sizeof(ULong)));
                else
                    THROW_ERR(IndirectSpliceData(newIDs, index * sizeof(ULong), 0, &id, sizeof(ULong)));
                idCount++;
            }
            for (j = 0; j < recordCount && id != RECORD(newRecords)[j].id; j++)
                ;
            if (remove) {
                if (j < recordCount && RECORD(newRecords)[j].count != 0
                    && --RECORD(newRecords)[j].count == 0) {
                    if (RECORD(newRecords)[j].table != 0) {
                        HashDispose(RECORD(newRecords)[j].table);
                        RECORD(newRecords)[j].table = 0;
                    }
                    THROW_ERR(IndirectSpliceData(newRecords, j * sizeof(ReggieRecord),
                                           sizeof(ReggieRecord), 0, 0));
                    recordCount--;
                }
            } else if (j < recordCount) {
                if (RECORD(newRecords)[j].askAt == 0) {
                    RECORD(newRecords)[j].askAt = TimerGetSeconds();
                    if (moved && RECORD(newRecords)[j].count > 1)
                        RECORD(newRecords)[j].askAt += 3;
                }
            } else {
                THROW_IF((table = HashCreate(kHashFlags)) == 0, kATErrNoMemory);
                MemoryClear(&record, sizeof(record));
                record.id = id;
                record.count = 1;
                record.askAt = -1;
                record.table = table;
                THROW_ERR(IndirectAppendData(newRecords, &record, sizeof(record)));
                table = 0;
                recordCount++;
            }
        }
        RecordsEmpty(*records);
        IndirectDeallocate(*records);
        *records = newRecords;
        newRecords = 0;
        IndirectDeallocate(*ids);
        *ids = newIDs;
        newIDs = 0;
    }
done:
    if (table != 0)
        HashDispose(table);
    if (newRecords != 0) {
        RecordsEmpty(newRecords);
        IndirectDeallocate(newRecords);
        newRecords = 0;
    }
    if (newIDs != 0) {
        IndirectDeallocate(newIDs);
        newIDs = 0;
    }
    return err;
}

// WIN106: 0x004fea29
static int32_t _ReggieRecordUpdate(void **records, struct HashTable *reply, unsigned char *updated)
{
    int32_t err = 0;
    char *text;
    ULong id = 0;
    ULong count;
    ULong i;
    struct HashTable *table;

    *updated = 0;
    text = HashLookup(reply, "$UNIQUEID", 0);
    if (text != 0 && *text != 0) {
        id = StringToNumber(text);
        count = IndirectGetSize(records) / sizeof(ReggieRecord);
        for (i = 0; i < count && id != RECORD(records)[i].id; i++)
            ;
        if (i < count) {
            table = HashClone(reply);
            if (table != 0) {
                if (RECORD(records)[i].table != 0)
                    HashDispose(RECORD(records)[i].table);
                RECORD(records)[i].table = table;
                RECORD(records)[i].askAt = 0;
                *updated = 1;
            }
        }
    }
    return 0;
}

// WIN106: 0x004fe917
static void **_ReggieRecordsClone(void **records)
{
    int32_t err = 0;
    void **copy = 0;
    ULong i;
    ULong count;
    ReggieRecord record;

    count = IndirectGetSize(records) / sizeof(ReggieRecord);
    THROW_IF((copy = IndirectAllocate(count * sizeof(ReggieRecord))) == 0, kATErrNoMemory);
    MemoryClear(*copy, count * sizeof(ReggieRecord));
    for (i = 0; i < count; i++) {
        record = RECORD(records)[i];
        RECORD(copy)[i].id = record.id;
        RECORD(copy)[i].count = record.count;
        RECORD(copy)[i].askAt = record.askAt;
        if (record.table != 0)
            THROW_IF((RECORD(copy)[i].table = HashClone(record.table)) == 0, kATErrNoMemory);
    }
done:
    if (err != 0 && copy != 0) {
        RecordsEmpty(copy);
        IndirectDeallocate(copy);
        copy = 0;
    }
    return copy;
}

// WIN106: 0x004fe60d
static int32_t _ReggieSendText(NetSocket *socket, const NetAddress *to, void **text,
                               unsigned char askTime, unsigned char askMatch
#if NOVA_VER > 10001
                               , unsigned char bound
#endif
)
{
    int32_t err = 0;
    void **copy = 0;
    char field[kTextBytes] = "";
    ULong size;
    unsigned char space;    /* does the text need one before its next field? */

#if NOVA_VER > 10001
    if (askMatch || askTime || bound) {
#else
    if (askMatch || askTime) {
#endif
        THROW_IF((copy = IndirectDuplicate(text)) == 0, kATErrNoMemory);
        text = copy;
    }
#if NOVA_VER <= 10001
    if (askMatch) {
        size = IndirectGetSize(text);
        space = AsByte(size != 0 && (*(char **)text)[size - 1] != ' ');
        StringFormatSafe(field, sizeof(field), space ? " $MATCH" : "$MATCH", TimerGetSeconds());
        THROW_ERR(IndirectAppendData(text, field, StringGetLength(field)));
    }
#endif
    if (askTime) {
        size = IndirectGetSize(text);
        space = AsByte(size != 0 && (*(char **)text)[size - 1] != ' ');
        StringFormatSafe(field, sizeof(field), space ? " TIME=%u" : "TIME=%u", TimerGetSeconds());
        THROW_ERR(IndirectAppendData(text, field, StringGetLength(field)));
    }
#if NOVA_VER > 10001
    if (askMatch) {
        size = IndirectGetSize(text);
        space = AsByte(size != 0 && (*(char **)text)[size - 1] != ' ');
        StringFormatSafe(field, sizeof(field), space ? " $MATCH" : "$MATCH", TimerGetSeconds());
        THROW_ERR(IndirectAppendData(text, field, StringGetLength(field)));
    }
    if (bound) {
        char name[kTextBytes];
        NetAddress local;
        NetAddress remote;
        ULong ip;
        unsigned short port;

        size = IndirectGetSize(text);
        space = AsByte(size != 0 && (*(char **)text)[size - 1] != ' ');
        if ((int)EndpointGetElem(socket) == kListDatagram)
            DatagramGetAddress(socket, &local);
        else
            StreamGetAddress(socket, &local, &remote);
        AddressDecomposeTCPIP(&local, &port, &ip);
        if (ip == 0) {
            NetworkStackGetSelfAddress(0, &local);
            AddressDecomposeTCPIP(&local, 0, &ip);
            AddressComposeTCPIP(&local, port, ip);
        }
        AddressTranscribe(&local, name);
        StringFormatSafe(field, sizeof(field), space ? " $BOUND=%s" : "$BOUND=%s", name);
        THROW_ERR(IndirectAppendData(text, field, StringGetLength(field)));
    }
#endif
    THROW_ERR(SimpleSend(socket, to, text));
done:
#if NOVA_VER > 10001
    if (copy != 0 && (askMatch || askTime || bound))
#else
    if (copy != 0 && (askMatch || askTime))
#endif
        IndirectDeallocate(copy);
    return err;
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
