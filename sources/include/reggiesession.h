/* REGGIE's records: a session with the tracker, its requests, a product's version */

#ifndef REGGIESESSION_H
#define REGGIESESSION_H

#include "burgerplat.h"
#include "burger.h"

#define kSessionNameLen    256
#define kEntryKindInsert   1
#define kEntryKindSearch   2
#define kEntryKindMessages 3
#define kEntryKindVersion  4
#define kEntryKindProbe    5
#define kEntryKindMatch    6
#define kEntryKindInvite   7
#define kModeShared        1
#define kModeOwnUdp        2
#define kModeTcp           3

typedef struct LookupRecord {
    struct HashTable *table;
    uint32_t askedAt; /* 0 answered, 1 new */
} LookupRecord;

typedef struct SessionEntry {
    struct SessionEntry *next;
    ULong kind;
    uint32_t channel;
    uint32_t counter;
    ULong recordType;
    char idText[kSessionNameLen]; /* "%lu/%lu" */
    struct HashTable *request;
    uint32_t requestedAt;
    uint32_t cancelledAt;
    unsigned char retries;
    LookupRecord *records;
#if !TARGET_OS_MAC || NOVA_VER > 10008 /* the 1.0.8 entry has no such count: what follows is 4 lower */
    uint32_t wanted;
#endif
    uint32_t recordCount;
    uint32_t answered;
    uint32_t updates;
    uint32_t updatesSeen; /* `updates' at the caller's last ReggieSearchStatus, unused by the game */
    uint32_t lastAsked;
    uint32_t received;
    union {
        struct {
            char name[kSessionNameLen];
            struct HashTable *product;
        } version;
        struct {
            void **pending;
            void **received;
            struct HashTable *table;
            struct HashTable *permissions;
            char lastCxid[kSessionNameLen];
        } messages;
        struct {
            struct HashTable *query;
            char kindName[kSessionNameLen];
            unsigned char notified;
            unsigned char finished;
        } search; /* and of an insert */
        struct {
            uint32_t natType;
            uint32_t startedAt;
            struct NetSocket *socket;
            NetAddress peer;
            unsigned char portMapped;
            unsigned char tcp;
            unsigned short localPort;
            MutexList freeList;
            MutexList recvList;
        } probe;
        struct {
            unsigned char incoming;
            unsigned char tcp;
            NetAddress local;
            NetAddress remote;
        } invite;
    } u;
} SessionEntry;

struct SessionContext;
typedef void (*ReggieProc)(struct SessionContext *ctx, void *ref, uint32_t channel,
                           uint32_t event);

typedef struct SessionContext {
    struct SessionContext *next;
    ULong state;
    ULong mode;
    struct NetSocket *socket;
    NetAddress server;
    NetAddress probe;
    NetAddress publicAddress;
    unsigned char portMapped;
    uint32_t natType;
    ZState deflater;
    ZState inflater;
    unsigned char lengthFrames;
    unsigned char inCallback;
    ReggieProc proc;
    void *procRef;
    char kind[kSessionNameLen];
    char user[kSessionNameLen];
    char password[kSessionNameLen];
    MutexList *freeList;
    MutexList *recvList;
    MutexList ownFreeList; /* freeList when the socket is ours */
    MutexList ownRecvList;
    uint32_t receivedAt;
    uint32_t sentAt;
    uint32_t stateAt;
    uint32_t stateTicks;
    unsigned char helloRetried;
    unsigned char streamLost;
    uint32_t resets;
    char instance[kSessionNameLen];
    char motd[kSessionNameLen];
    char motdUrl[kSessionNameLen];
    int32_t clockOffset;
    uint32_t hostId;
    struct HashTable *fallback;
    uint32_t lastChannel;
    SessionEntry *entries;
} SessionContext;

/* a product the REGGIE server reported; `product' is its $-key table */
typedef struct VersionEntry {
    struct VersionEntry *next;
    char name[kSessionNameLen];
    struct HashTable *product;
} VersionEntry;

#if NOVA_VER <= 10008
#if NOVA_VER <= 10006
extern int32_t ReggieCreate(void **out, NetAddress *address, NetSocket *endpoint);
#else
extern int32_t ReggieCreate(SessionContext **out, void *procRef, ReggieProc proc,
                            NetAddress *server, unsigned char tcp, const char *kind,
                            const char *user, const char *password);
#endif
extern void ReggieDispose(void *ref, unsigned char graceful);
#endif

#endif
