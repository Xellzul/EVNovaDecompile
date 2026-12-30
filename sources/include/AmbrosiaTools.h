/* AmbrosiaTools.framework, Ambrosia's library: memory, strings, time, the network, files, pictures and sounds. The framework
   comes with the game; this header is written from its calls, and the names of constants and fields are guesses. */
#ifndef AMBROSIATOOLS_H
#define AMBROSIATOOLS_H

/* error codes */
enum {
    kATErrUnexpected = -7000,
    kATErrBadParameter = -7001,
    kATErrBadState = -7002,
    kATErrUnsupported = -7003,
    kATErrNoMemory = -7004,
    kATErrNotFound = -7005,
    kATErrDuplicate = -7006,
    kATErrCancelled = -7007,
    kATErrTimedOut = -7008,
    kATErrBadEncoding = -7009,
    kATErrNoResult = -7010
};

/* the network */
enum {
    kNetErrUnexpected = -7100,
    kNetErrNoStack = -7101,
    kNetErrOpenFailed = -7102,
    kNetErrBindFailed = -7103,
    kNetErrNameFailed = -7104,
    kNetErrConnectFailed = -7105,
    kNetErrReceiveFailed = -7107,
    kNetErrNoAddress = -7108,
    kNetErrNotOpen = -7109,
    kNetErrRefused = -7110
};

/* the file tool */
enum {
    kFTErrUnexpected = -7200,
    kFTErrBadName = -7201,
    kFTErrPathNotFound = -7202,
    kFTErrFileNotFound = -7203,
    kFTErrExists = -7204,
    kFTErrIsFolder = -7205,
    kFTErrBadChunk = -7206,
    kFTErrBusy = -7208,
    kFTErrPermission = -7209,
    kFTErrPastEnd = -7210,
    kFTErrDiskFull = -7211,
    kFTErrNoVolume = -7212,
    kFTErrTooManyFiles = -7213,
    kFTErrIsRoot = -7214,
    kFTErrBadResource = -7215
};

/* memory, and handles of the library's own */
typedef struct PackInfo {       /* the handle packers fill it if there is one */
    unsigned long magic;                /* 'sqsh' */
    unsigned long tag;                  /* 'zlib', 'pack', 'PACK' or 'none' */
    unsigned long size;                 /* unpacked size and checksum */
    unsigned long sum;
    unsigned long packedSize;
    unsigned long packedSum;
    unsigned long reserved[2]; /* stand-in: only the size and the place are known */
} PackInfo;
extern void * MemoryAllocate(unsigned long size);
extern void MemoryClear(void *p, unsigned long n);
extern void MemoryDeallocate(void *p);
extern void MemoryCopy(void *dst, const void *src, unsigned long n);
extern long MemoryChecksum(void *data, unsigned long size);
extern void IndirectDeallocate(void **p);
extern void **IndirectInitialize(const void *src, unsigned long size);
extern unsigned char IndirectSetLock(void **handle, unsigned char lock);
extern unsigned long IndirectGetSize(void **handle);
extern long IndirectSetSize(void **handle, unsigned long size);
extern long IndirectAppendData(void **handle, const void *data, unsigned long length);
extern void **IndirectDuplicate(void **handle);
#define kTagZlib            'zlib'
extern long IndirectDecompress(void **handle, unsigned long tag, PackInfo *info);
extern long IndirectCompress(void **handle, unsigned long tag, PackInfo *info);
extern void **IndirectAllocate(unsigned long size);

/* the system and time */
extern unsigned char IsPlatformOpen(void);
extern void SystemSetQuitProc(void (*fn)(void));
extern void SystemSetIdleProc(void (*fn)(void));
extern unsigned char SystemCheckCallback(void);
extern unsigned char SystemMacOSXOrLater(void);
extern void SystemIdle(void);
extern void PlatformClose(void);
extern unsigned long TimerGetLocalSeconds(void);
extern long TimerGetUTCOffset(char *name);
extern unsigned long TimerGetTicks(void);                 /* milliseconds since boot */
extern unsigned long TimerGetTickRate(void);
extern unsigned long long TimerGetMicroseconds(void);
extern unsigned long long TimerGetMilliseconds(void);
extern unsigned long TimerGetUTCSeconds(void);
extern unsigned long TimerGetElapsedSeconds(void);
extern long TimerGetSeconds(void);
extern void *SystemCreateMachOWrapper(void *function);
extern void *SystemLoadMachOSymbol(const void *framework, const void *name);
extern unsigned char SystemRunningAsAdmin(void);
#define kSecondsPerHour  3600
#define kSecondsPerDay   86400
#define kMicrosPerSecond 1000000

/* strings */
extern unsigned long StringGetLength(const char *s);
extern char *StringAppendSafe(char *dst, const char *src, unsigned long n);
extern long StringCompare(const char *a, const char *b);
extern char *StringFormatSafe(char *out, long size, const char *fmt, ...);
extern char *StringTokenize(char *s, int delim, char **next);
extern char *StringCopySafe(char *dst, const char *src, unsigned long size);
extern char *StringFromNumber(char *out, unsigned long value);
extern char *StringFindString(const char *s, const char *sub);
extern char *StringCopy(char *dst, const char *src);
extern char *P2CStringCopy(char *dst, const unsigned char *src);
extern unsigned char *C2PStringCopy(unsigned char *dst, const char *src);
extern CFStringRef CFStringCreateFromString(const char *str, long len);

/* a list behind a mutex; each node points back at its list */
typedef struct MutexNode {
    struct MutexNode *next;
    struct MutexList *owner;
    long unk8[2]; /* stand-in: only size and place known */
} MutexNode;

typedef struct MutexList {
    MutexNode *head;
    MutexNode *tail;
    unsigned long count;
    void *mutex;
} MutexList;

/* the hash table, and the queue */
/* flags of HashCreate */
enum {
    kKeyFold = 0x00000001,
    kKindBinary = 0x02000000
};
extern struct HashTable * HashCreate(unsigned long flags);
extern void HashDispose(void *ref);
extern char *HashLookup(void *ref, const char *key, char *after);
extern long HashAppend(struct HashTable *t, const char *key, const char *value);
extern long QueueCreate(void *ref);
extern void QueueDispose(void *ref);
extern void QueueInsert(void *ref, void *element);
extern void *QueueRemove(void *ref);
extern void QueueEmpty(MutexList *list);

/* the network: a list's kind, the events of a socket and the options of DatagramControl */
enum {
    kListResolver = 1,
    kListDatagram,
    kListStream
};

enum {
    kNetEventCreated,
    kNetEventClosed,
    kNetEventTickle,
    kNetEventDisposed,
    kNetEventResolved = 8,
    kNetEventLookupDone,
    kNetEventSent,
    kNetEventReset,
    kNetEventReceived,
    kNetEventExpedited,
    kNetEventNeedBuffers,
    kNetEventIncoming,
    kNetEventEstablished,
    kNetEventPeerClosed,
    kNetEventFailed,
    kNetEventAborted,
    kOptionReportReset = 0x6000,
    kOptionNetMask,                 /* TCP/IP's; AppleTalk gives node 0xff */
    kOptionTtl = 0x16000,
    kOptionName = 0x22000
};

typedef struct NetAddress {
    unsigned long length; /* of what follows, in bytes */
    unsigned short family;
    unsigned short port;
    union {
        unsigned long ip;
        struct {
            unsigned char node;
            unsigned char socket;
            unsigned char type;
            unsigned char pad;
        } atalk;
        unsigned char bytes[0xfc];
    } u;
} NetAddress;

typedef struct NetPacket {
    MutexNode link;
    void *refcon; /* the caller's own */
    NetAddress address; /* where it goes, or where it came from */
    unsigned long capacity;
    unsigned long length;
    char data[1];
} NetPacket;

struct NetSocket;
typedef void (*NetProc)(struct NetSocket *s, void *refcon, unsigned short event);

typedef struct NetSocket {
    struct NetSocket *next;
    unsigned short kind;
    unsigned short stack;
    unsigned short state;
    unsigned long lock[4];
    NetProc proc;
    void *refcon;
    MutexList *sentList;
    MutexList *freeList;
    MutexList *recvList;
    MutexList *expeditedList;
    unsigned char waitRecv;
    unsigned char waitSend;
    long socket;
    NetAddress local;
    NetAddress reset;
    MutexList queue;
    long sendCount;
    long sendBytes;
    void *sendThread;
    void *recvThread;
    unsigned char quit;
    unsigned char sendDone;
    unsigned char recvDone;
    unsigned char reportReset;
} NetSocket;

typedef struct NetStream {
    struct NetStream *next;
    unsigned short kind;
    unsigned short stack;
    unsigned short state;
    unsigned long lock[4];
    NetProc proc;
    void *refcon;
    MutexList *sentList;
    MutexList *freeList;
    MutexList *recvList;
    MutexList *expeditedList;
    long socket;
    NetAddress local;
    NetAddress remote;
    long connectError;
    MutexList queue;
    long sendCount;
    long sendBytes;
    void *sendThread;
    void *recvThread;
    void *event;
    long accepted;
    NetAddress acceptedPeer;
    unsigned char shutdownSend;
    unsigned char quit;
    unsigned char sendDone;
    unsigned char recvDone;
    unsigned char waitRecv;
    unsigned char waitSend;
} NetStream;

typedef struct NetChunk {
    MutexNode link;
    void *refcon;
    unsigned long size;
    unsigned long length;
    char data[256];
} NetChunk;

typedef struct NetLookup {
    MutexNode link;
    void *refcon;
    NetAddress address;
    char name[0x100];
} NetLookup;

typedef struct NetResolver {
    struct NetResolver *next;
    unsigned short kind;
    unsigned short stack;
    unsigned short state;
    unsigned long lock[4];
    NetProc proc;
    void *refcon;
    MutexList *freeList;
    MutexList *doneList;
    long wanted;
    long pending;
    unsigned char waiting;
    MutexList requests;
    void *thread;
    NetLookup *current;
    unsigned char quit;
    unsigned char done;
} NetResolver;

extern void AddressDuplicate(void *to, const NetAddress *src);
extern unsigned char AddressIsEmpty(const void *ref);
extern void AddressComposeEmpty(void *ref);
extern void AddressComposeTCPIP(void *ref, unsigned short port, unsigned long ip);
extern void AddressDecomposeTCPIP(const void *ref, unsigned short *port, unsigned long *ip);
extern unsigned char NetworkStackGetLoaded(unsigned long which);
extern long NetworkStackLoad(unsigned long wanted);
extern unsigned char NetworkStackGetActive(unsigned short mode);
extern void NetworkQueueEmpty(MutexList *list);
extern long NetworkQueueFill(MutexList *list, unsigned short kind, unsigned long count, unsigned long size);
extern void *NetworkQueueWait(MutexList *list, unsigned long seconds);
extern void DatagramDispose(void *ref);
extern void DatagramClose(void *ref, unsigned char graceful);
extern NetSocket *DatagramCreate(void *stack, void *refcon,
    NetProc proc,
    MutexList *sentList, MutexList *freeList, MutexList *recvList,
    MutexList *expeditedList);
extern long DatagramControl(void *ref, void *out, unsigned long option, unsigned long value);
extern long DatagramOpen(void *ref, NetAddress *address);
extern long DatagramSend(void *ref, NetPacket *packet);
extern NetStream *StreamCreate(void *stack, void *refcon,
    NetProc proc,
    MutexList *sentList, MutexList *freeList, MutexList *recvList,
    MutexList *expeditedList);
extern void StreamDispose(void *ref);
extern void StreamClose(void *ref, unsigned char graceful);
extern long StreamOpenClient(void *ref, NetAddress *local,
    const NetAddress *remote, unsigned long timeout);
extern long StreamSend(void *ref, NetChunk *chunk);
extern NetResolver *ResolverCreate(void *stack, void *refcon,
    NetProc proc,
    MutexList *doneList, MutexList *freeList);
extern void ResolverDispose(void *ref);
extern long ResolverOpen(void *ref);
extern void ResolverClose(void *ref);
extern long ResolveName(void *ref, NetLookup *lookup);
extern long SimpleResolve(void *stack, const char *host, NetAddress *out);

/* files; a folder is one of the numbers below, or a handle */
enum {
    kFolderShared = -7,
    kFolderUserData = -3
};

/* the indexes of FTFileInfo.flags */
enum {
    kFTInfoReadable = 0,
    kFTInfoWritable = 1,
    kFTInfoHidden = 3
};

typedef struct FTFileInfo {
    char name[256];
    unsigned char flags[8];     /* readable, writable, folder, hidden, archive */
    unsigned long size;                 /* bytes, or a folder's entry count */
    unsigned long created;
    unsigned long modified;
    unsigned long type;
    unsigned long creator;
} FTFileInfo;
extern long FT_Open(void);
extern void FT_Close(void);
extern long FT_FileGetFlags(long folder, const char *name, FTFileInfo *info,
                                       unsigned char flags);
extern long FT_FileSetFlags(long folder, const char *name, FTFileInfo *info);
extern long FT_FileLoad(long folder, const char *name, unsigned long maxSize, unsigned char temp,
                                 void ***handle);
extern long FT_FileSave(long folder, const char *name, unsigned char replace, unsigned long type,
                                 unsigned long creator, void **handle);
extern long FT_FileDelete(long folder, const char *name);

/* pictures: an image is a port, an offscreen or a loaded file */
struct ITImage;
struct ITBackground;
typedef struct ITRect {
    long left;
    long top;
    long right;
    long bottom;
} ITRect;

typedef struct ITColor {
    unsigned char alpha;
    unsigned char red;
    unsigned char green;
    unsigned char blue;
} ITColor;

/* how a loaded picture is transparent, and its key */
typedef struct ITTransparent {
    unsigned long mode;
    ITColor key;                                 /* alpha: the blend level, or an indexed key (0xff none) */
} ITTransparent;

extern long DT_Open(void);
extern void DT_Close(void);
extern void DT_ImageDispose(struct ITImage *image);
extern long DT_ImageFileLoad(void **handle, struct ITImage **imageOut, struct ITImage **maskOut,
                                 ITTransparent *trans, struct ITBackground *bg);
extern struct ITImage *DT_ContextCreateRaw(CGrafPtr port, unsigned char save);
extern void DT_ContextDispose(struct ITImage *image);
extern ITRect *CopySys2DT_Rect(ITRect *dst, const Rect *src);
extern ITRect Sys2DT_Rect(const Rect *r);
extern long DT_DrawImage(struct ITImage *image, ITRect *dstRect, struct ITImage *src, void *mask,
                         const ITTransparent *trans, const ITRect *srcRect);

/* the interface tool: the game opens it and closes it */
extern long IT_Open(void);
extern void IT_Close(void);

/* sounds; the calls that find a voice take its id here too */
typedef struct OpaqueSound *SoundRef;

/* ST_PlaySoundParam's request; rate is signed: AdjustWarpSoundSpeed converts a double into it */
typedef struct SoundRequest {
    SoundRef handle;
    SoundRef id;                            /* 0 = assign one */
    long rate;                                   /* 0x10000 = unity */
    void (*done)(long reason, SoundRef sound, struct SoundRequest *notice);
    long refcon;                                 /* handed back in the notice */
    unsigned short priority;
    unsigned short leftLevel;
    unsigned short rightLevel;
    unsigned short totalSamples;                 /* the mixer's notice */
} SoundRequest;
#define kUnityRate          0x10000              /* a sound rate of 1.0 */

extern void ST_DisposeSound(SoundRef snd);
extern unsigned short ST_IsSoundPlaying(SoundRef snd);
extern unsigned short ST_GetSysVolume(void);
extern void ST_HaltSound(SoundRef sound);
extern void ST_Close(void);
extern long ST_Open(unsigned short channels, unsigned long device);
extern SoundRef ST_PlaySound(SoundRef snd, unsigned short priority, unsigned short level);
extern SoundRef ST_PlaySoundParam(SoundRequest *req);
extern SoundRef ST_LoadSndResource(short id);

#endif
