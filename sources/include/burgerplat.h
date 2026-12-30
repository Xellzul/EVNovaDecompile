/* the library's records and its platform layer */
#ifndef BURGERPLAT_H
#define BURGERPLAT_H

#include "burgertypes.h"
#include "burger.h"
#if !TARGET_OS_MAC
#include "win32.h"
#endif

/* the records, by name */
struct DigitalMusicReadState_t;
struct MemBlock;
struct ITElement;
struct ITImage;
struct WindowNode;
struct ITControl;
struct NetSocket;

/* BurgerLib's records */
#if !TARGET_OS_MAC
/* the doubly-linked list */
typedef struct LinkedListEntry_t {
    struct LinkedListEntry_t *Next;
    struct LinkedListEntry_t *Prev;
    void *Data;
    void (*KillProc)(struct LinkedListEntry_t *);
} LinkedListEntry_t;

typedef struct LinkedList_t {
    LinkedListEntry_t *First;
    LinkedListEntry_t *Last;
    ULong Count;
} LinkedList_t;
#endif

/* a file's local time stamp */
typedef struct TimeDate_t {
    Word32 Year;
    Word16 Milliseconds;
    Word8 Month;                                 /* 1-12 */
    Word8 Day;                                   /* 1-31 */
    Word8 DayOfWeek;                             /* 0-6 */
    Word8 Hour;
    Word8 Minute;
    Word8 Second;
} TimeDate_t;

/* BurgerLib's directory walker, win32 flavour */
typedef struct DirectorySearch_t {
    Word32 FileSize;
    TimeDate_t Create;
    TimeDate_t Modify;
    char Dir;
    char System;
    char Hidden;
    char Locked;
    char Name[256];
    void *FindHandle;
    Word HandleOk;
    char MyFindT[320];
} DirectorySearch_t;

/* BurgerLib's parsed-audio descriptor */
typedef struct RawSound_t {
    Word8                  *SoundPtr;
    ULong                  SoundLength;
    ULong                  LoopStart;
    ULong                  LoopEnd;
    void                   (*Proc)(void *);
    void                   *Data;
    ULong                  DataType;
    ULong                  SampleRate;
    Word8                  *CompPtr;
    ULong                  Extra1;
    ULong                  Extra2;
    ULong                  Extra3;
    ULong                  SampleCount;
    float                  TimeInSeconds;
} RawSound_t;

/* a streamed song's decoder state (SnDigitalSong) */
typedef Word32 (*DecodeCallbackProc)(void *Data, Word8 *Buffer, Word32 Length);
typedef Word32 (*DecodeCodecProc)(struct DigitalMusicReadState_t *State, Word Command,
                                          Word8 *Buffer, Word32 Length);

typedef struct DigitalMusicReadState_t {
    DecodeCallbackProc ReadProc;                 /* pulls raw bytes from the stream */
    void *CallBackParm;
    DecodeCodecProc CodecProc;                   /* the decoder for DataType */
    void *CompressStatePtr;                      /* the decoder's work buffer */
    Word32 FileOffset;                           /* where the samples start in the file */
    Word32 SoundLength;
    Word32 BytesPlayed;
    Word32 DataType;
} DigitalMusicReadState_t;

/* the MACE expanders' running state (PkMACE) */
typedef struct MACEState_t {
    int32_t Sample1;
    int32_t Sample2;
    int32_t PrevVal;
    int32_t TableIndex;
    int32_t LastAmplitude;
    int32_t LastSlope;
} MACEState_t;

/* one MS ADPCM block to expand (PkADPCM) */
typedef struct ADPCMUnpackState_t {
    Word8 *SrcPtr;
    Word32 SrcLength;
    Word Channels;
    Word BlockSize;
    Word SamplesPerBlock;
    short *OutputPtr;
} ADPCMUnpackState_t;

/* a text buffer that grows its handle */
typedef struct StreamHandle_t {
    char **DataHandle;                           /* a Handle */
    ULong Mark;
    ULong BufferSize;
    ULong EOFMark;
    int32_t ErrorFlag;
} StreamHandle_t;

/* the platform layer: memory, locks, lists, timers and threads */
/* the singly-linked mutex list; each node points back at its list */
typedef struct MutexNode {
    struct MutexNode *next;
    struct MutexList *owner;
    int32_t unk8[2]; /* stand-in: only size and place known */
} MutexNode;

typedef struct MutexList {
    MutexNode *head;
    MutexNode *tail;
    ULong count;
    void *mutex;
} MutexList;

typedef struct PlatformTimer PlatformTimer;
typedef void (*TimerProc)(PlatformTimer *timer, void *arg);

typedef struct TimerThread {
    void *mutex;
    void *event;
    void *thread;
#if TARGET_OS_MAC || NOVA_VER > 10006
    ULong threadId;
#endif
    int32_t period;
    ULong armedAt;
    int32_t request;
    unsigned char armed;
#if TARGET_OS_MAC || NOVA_VER > 10006
    unsigned char quit;
#endif
} TimerThread;

struct PlatformTimer {
    TimerThread *thread;
    TimerProc proc;
    void *arg;
    unsigned char inProc; /* unused */
};

/* a handle is a record pointer; the record's first word is the block */
typedef struct MemRecord {
    void *ptr;
    ULong guard;
    ULong size;
    unsigned char locked;
    unsigned char used;
    struct MemBlock *block;
} MemRecord;

typedef struct MemBlock {
    ULong count;
    ULong reserved[2]; /* stand-in: only size and place known */
    struct MemBlock *next;
    MemRecord records[1];
} MemBlock;

#define kRecordGuard      0xdeadbeefUL

/* one row of the character-set registry's per-code tables */
typedef struct CharEntry {
    unsigned short unicode;
    unsigned char iso;                           /* ISO-8859-1 */
    unsigned char win;                           /* Windows-1252 */
    unsigned char mac;                           /* MacRoman */
    char entity[7];
} CharEntry;

typedef struct UnicodeEntry {
    unsigned short unicode;
    unsigned char native;                        /* in the platform's own set */
} UnicodeEntry;

/* a condition stored as a byte flag */
#define AsByte(c)           ((c) ? (unsigned char)1 : (unsigned char)0)
typedef void (*PlatformCallback)(void);
#define kCallbackSlots  50          /* idle procedures, and as many quit procedures */
#define kSeedBits       32
#define kMinStack       16384       /* a thread's */
#define kMutexMagic     0xdead1ce5
/* the bits of gThreadFlags */
#define kThreadsMain    0
#define kThreadsOpen    1
#define kThreadsClosing 2
#define kThreadsBusy    28
#define kThreadsHeld    29
#define kThreadsLocked  30
#define kThreadsVM      31
extern ULong gThreadFlags;
extern AT_FUNC int32_t ThreadsPreflight(ULong count, ULong stackSize);
#if TARGET_OS_MAC
extern struct ThreadRec *gCurThread;
extern struct ThreadRec gMainThread;
extern void ThreadYield(void);
extern AT_FUNC ULong ThreadCountActive(void);
#define kFrameworksFolderType 'fram' /* Folders.h, later than these Interfaces */
#endif

typedef struct ZState {
    ULong magic;
    struct z_stream_s *strm;
    int32_t reserved[2]; /* stand-in: only size and place known */
} ZState;

#if TARGET_OS_MAC
extern unsigned char gMacOSXOrLater;
extern unsigned char gHasThreads;
#endif

/* the network */
#define kNetFamilyNone      0
#define kNetFamilyInet      2
#define kNetFamilyAppleTalk 0x100
#define kDDPAddressLen      8
#if TARGET_OS_MAC && NOVA_VER <= 10010
#define kNetFamilyMask      0xfff
#else
#define kNetFamilyMask      0xff0fLL
#endif
#define kListResolver   1
#define kListDatagram   2
#define kListStream     3
#define kOctets         4

typedef struct NetAddress {
    ULong length; /* of what follows, in bytes */
    unsigned short family;
    unsigned short port; /* AppleTalk: the network's number */
    union {
        ULong ip;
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
    ULong capacity;
    ULong length;
    char data[1];
} NetPacket;

typedef struct NetSocket {
    struct NetSocket *next;
    unsigned short kind;
    unsigned short stack;
    unsigned short state;
    LockData lock;
    NetProc proc;
    void *refcon;
#if TARGET_OS_MAC && NOVA_VER <= 10010
    ULong flags;
#endif
    MutexList *sentList;
    MutexList *freeList;
    MutexList *recvList;
    MutexList *expeditedList;
    unsigned char waitRecv;
    unsigned char waitSend;
    int32_t socket;
    NetAddress local;
    NetAddress reset;
    MutexList queue;
    int32_t sendCount;
    int32_t sendBytes;
    void *sendThread;
    void *recvThread;
#if TARGET_OS_MAC || NOVA_VER > 10006
    unsigned char quit;
    unsigned char sendDone;
    unsigned char recvDone;
#endif
    unsigned char reportReset;
} NetSocket;

typedef struct NetStream {
    struct NetStream *next;
    unsigned short kind;
    unsigned short stack;
    unsigned short state;
    LockData lock;
    NetProc proc;
    void *refcon;
#if TARGET_OS_MAC && NOVA_VER <= 10010
    ULong flags;
#endif
    MutexList *sentList;
    MutexList *freeList;
    MutexList *recvList;
    MutexList *expeditedList;
    int32_t socket;
    NetAddress local;
    NetAddress remote;
    int32_t connectError;
    MutexList queue;
    int32_t sendCount;
    int32_t sendBytes;
    void *sendThread;
    void *recvThread;
    void *event;
    int32_t accepted;
    NetAddress acceptedPeer;
    unsigned char shutdownSend;
#if TARGET_OS_MAC || NOVA_VER > 10006
    unsigned char quit;
    unsigned char sendDone;
    unsigned char recvDone;
#endif
    unsigned char waitRecv;
    unsigned char waitSend;
} NetStream;

typedef struct NetChunk {
    MutexNode link;
    void *refcon;
    ULong size;
    ULong length;
    char data[256];
} NetChunk;

typedef struct NetFramed {
    NetStream *stream; /* the framing procedure's first argument, left unset */
    void *refcon;
    FrameProc frame;
    NetProc proc;
    ULong flags;
    NetChunk *partial;
    NetChunk *expeditedPartial;
    MutexList queue;
    MutexList expeditedQueue;
    MutexList *freeList;
    MutexList *outList;
    MutexList *expeditedOut;
} NetFramed;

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
    LockData lock;
    NetProc proc;
    void *refcon;
#if TARGET_OS_MAC && NOVA_VER <= 10010
    ULong flags;
#endif
    MutexList *freeList;
    MutexList *doneList;
    int32_t wanted;
    int32_t pending;
    unsigned char waiting;
    MutexList requests;
    void *thread;
    NetLookup *current;
#if TARGET_OS_MAC || NOVA_VER > 10006
    unsigned char quit;
    unsigned char done;
#endif
} NetResolver;

/* the file tool */
typedef struct FTFileInfo {
    char name[256];
    unsigned char flags[8];     /* readable, writable, folder, hidden, archive */
    ULong size;                 /* bytes, or a folder's entry count */
    ULong created;
    ULong modified;
    ULong type;
    ULong creator;
} FTFileInfo;

/* the file manager's extension to Mac type/creator map */
typedef struct FileTypeMap {
    ULong type;
    ULong creator;
    ULong extension;                             /* left-justified, NUL-padded */
    ULong preferred;
} FileTypeMap;

/* the drawing tool */
/* Win32's BITMAPINFOHEADER and BITMAPINFO (one RGBQUAD) */
typedef struct BITMAPINFOHEADER {
    uint32_t biSize;
    int32_t biWidth;
    int32_t biHeight;                               /* negative means top-down */
    unsigned short biPlanes;
    unsigned short biBitCount;
    uint32_t biCompression;
    uint32_t biSizeImage;
    int32_t biXPelsPerMeter;
    int32_t biYPelsPerMeter;
    uint32_t biClrUsed;
    uint32_t biClrImportant;
} BITMAPINFOHEADER;

/* Win32's RGBQUAD */
typedef struct RGBQUAD {
    unsigned char blue;
    unsigned char green;
    unsigned char red;
    unsigned char reserved;
} RGBQUAD;

typedef struct BITMAPINFO {
    BITMAPINFOHEADER bmiHeader;
    uint32_t bmiColors[1];
} BITMAPINFO;

/* BITMAPINFO with 256 colours, or the three masks of BI_BITFIELDS */
typedef struct BitmapInfoPal8 {
    BITMAPINFOHEADER bmiHeader;
    RGBQUAD bmiColors[256];
} BitmapInfoPal8;

typedef struct ITPoint {
    int32_t h;
    int32_t v;
} ITPoint;

typedef struct ITRect {
    int32_t left;
    int32_t top;
    int32_t right;
    int32_t bottom;
} ITRect;

typedef struct ITColor {
    unsigned char alpha;
    unsigned char red;
    unsigned char green;
    unsigned char blue;
} ITColor;

typedef struct ITPalette {
    ULong count;
    ITColor entry[256];
} ITPalette;

typedef struct ITStream {
    void **data;
    ULong size;
    ULong pos;
} ITStream;

/* what an image loader reports besides the image: how it is transparent, and its key */
typedef struct ITTransparent {
    ULong mode;
    ITColor key;                                 /* alpha: the blend level, or an indexed key (0xff none) */
} ITTransparent;

typedef struct ITBackground {
    ULong format;                                /* 'JPEG', ... */
    double gamma;
    ITColor color;
    unsigned char hasColor;                      /* 'bKGD' present */
    unsigned char interlaced;
    unsigned char compression;                   /* for the savers: 0 best quality, 255 smallest */
} ITBackground;

/* QuickDraw's Rect and ColorTable as the PICT and ppat readers unpack them */
typedef struct PictRect {
    short top;
    short left;
    short bottom;
    short right;
} PictRect;

typedef struct PictColorSpec {
    unsigned short value;
    unsigned short red;
    unsigned short green;
    unsigned short blue;
} PictColorSpec;

typedef struct PictColorTable {
    ULong seed;
    unsigned short flags;
    unsigned short size;                         /* entries - 1 */
    PictColorSpec entry[256];
} PictColorTable;

typedef struct ITPart {
    struct ITImage *owner;
    struct ITImage *owner2;
    struct ITImage *self;
} ITPart;

/* the port's font in pixels, DT_GetTextInfo's answer */
typedef struct ITTextInfo {
    int32_t ascent;
    int32_t descent;
    int32_t leading;
    int32_t height;
    int32_t maxWidth;
} ITTextInfo;

#if TARGET_OS_MAC && NOVA_VER <= 10010
typedef struct ITPort {
    ITPart link;
    CGrafPtr dc;
    DTSysWindow window;
    unsigned char savedDC;
    int32_t textAlign;
    ITTextInfo text;
    Str255 fontFace;
    RgnHandle clip;
    RGBColor savedFore;
    RGBColor savedBack;
    PenState savedPen;
    short savedFont;
    short savedSize;
    short savedFace;
    short savedMode;
} ITPort;
#else
typedef struct ITPort {
    ITPart link;
    DTSysContext dc;
    DTSysWindow window;
    unsigned char savedDC;
    unsigned char hiliteOpen;                    /* between DT_HiliteRectBegin or RegionBegin and its End */
    unsigned char regionOpen;                    /* between DT_DefineRegionBegin and its End */
    unsigned char ownPen;
    unsigned char ownFont;
    unsigned char ownBrush;
    const unsigned char *pattern;                /* the 8 x 8 fill pattern */
    const unsigned char *penPattern;             /* NULL or the solid one: a plain pen */
    int32_t penWidth;
    int32_t fontId;                                 /* a stock font number at reset */
    int32_t fontSize;
    ULong fontStyle;
    int32_t textAlign;
    ITTextInfo text;                             /* GetTextMetricsA's, at reset */
    char fontFace[0x100];                        /* the installed family, or "" */
    void *clip;
    int32_t savedIndex;
    ULong foreColor;                             /* what a hilite puts back */
    ULong backColor;
} ITPort;
#endif

#if !TARGET_OS_MAC
typedef struct ITDib {
    HDC dc;
    HGDIOBJ original;
    void *bits;
    BITMAPINFOHEADER header;
    RGBQUAD colors[256];
    int32_t borrowedBits;
} ITDib;
#endif

#define kDrawOffscreen 0     /* ITPixels.drawMethod: a GWorld copied to the window, */
#define kDrawWindow    1     /* the buffered window itself, */
#define kDrawScreen    2     /* a GWorld copied straight into the screen */

typedef struct ITPixels {
    ITPart link;
    ULong bytesPerPixel;
    ULong depth;
    ULong flags;
    int32_t locks;
    ULong key;
    unsigned char formatFlag;
    unsigned char bits[4];
    unsigned char shift[4];
    unsigned char mask[4];
    unsigned short scale[4];
    ITRect bounds;
    ULong rowBytes;
    unsigned char *baseAddr;                     /* while locked */
#if TARGET_OS_MAC
    PixMapHandle dib;
#else
    ITDib *dib;
#endif
#if TARGET_OS_MAC && NOVA_VER <= 10010
    GDHandle device;
#else
    DTSysWindow device;                          /* the window or 0 */
#endif
    DTSysWindow window;
    DTSysContext drawDC;                         /* the Mac: a GWorld or a window's port */
#if TARGET_OS_MAC && NOVA_VER <= 10010
    ULong ctSeed;
    ULong drawMethod;                   /* kDraw... */
#else
    BitmapInfoPal8 info;
#endif
    ITPalette palette;
    unsigned char inverse[0x2000];
} ITPixels;

typedef struct ITPixelInfo {
    ULong bytesPerPixel;
    ULong depth;
    ULong rowBytes;
    ULong otherRowBytes;
    ITRect bounds;
    void *bits;
    void *otherBits;
#if TARGET_OS_MAC
    PixMapHandle dib;
#else
    ITDib *dib;
#endif
    struct ITImage *image;
    DTSysContext dc;
    struct ITImage *portImage;
#if NOVA_VER <= 10008
    unsigned char formatFlag;
    unsigned char channelBits[4];
    unsigned char shift[4];
    unsigned char mask[4];
    unsigned short scale[4];
    ITPalette *palette;
    unsigned char *inverse;
    ULong key;
#else
    ITPalette *palette;
    unsigned char *inverse;
    ULong key;
    unsigned char channelBits[4];
    unsigned char shift[4];
    unsigned char mask[4];
    unsigned short scale[4];
    unsigned char formatFlag;
#endif
} ITPixelInfo;

#if TARGET_OS_MAC
typedef struct ITDevice {
    ITPart link;
    CGrafPtr dc;
    ITRect page;
    int32_t status;
    int32_t pages;
    unsigned char docOpen;
    unsigned char pageOpen;
    void *record;                                /* a THPrint; Carbon's a PMPrintSession */
    void *printPort;
#if TARGET_API_MAC_CARBON
    void *settings;                              /* a PMPrintSettings */
    void *format;                                /* a PMPageFormat */
#endif
} ITDevice;
#else
/* Win32's, in commdlg.h, which packs it */
#pragma options align=packed
typedef struct PRINTDLG {
    uint32_t lStructSize;
    HWND hwndOwner;
    HGLOBAL hDevMode;
    HGLOBAL hDevNames;
    HDC hDC;
    uint32_t Flags;
    unsigned short nFromPage;
    unsigned short nToPage;
    unsigned short nMinPage;
    unsigned short nMaxPage;
    unsigned short nCopies;
    HINSTANCE hInstance;
    LPARAM lCustData;
    HOOKPROC lpfnPrintHook;
    HOOKPROC lpfnSetupHook;
    LPCSTR lpPrintTemplateName;
    LPCSTR lpSetupTemplateName;
    HGLOBAL hPrintTemplate;
    HGLOBAL hSetupTemplate;
} PRINTDLG;
#pragma options align=reset

typedef struct ITDevice {
    ITPart link;
    HDC dc;
    ITRect page;
    int32_t status;
    int32_t pages;
    PRINTDLG dialog;
    void *devMode;                               /* dialog.hDevMode, locked */
    unsigned char docOpen;
    int32_t width;                               /* of the sheet, in points */
    int32_t height;
} ITDevice;
#endif

typedef struct ITImage {
    struct ITImage *portSelf;
    struct ITImage *pixelsSelf;
    struct ITImage *deviceSelf;
    ITPort *port;
    ITPixels *pixels;
    ITDevice *device;
} ITImage;

#if !TARGET_OS_MAC
/* the caller's block for _DT_StuffMacPixMap */
typedef struct ITImageBlock {
    ITImage image;
    ITPixels pixels;
} ITImageBlock;
#endif

extern ITPalette gDT_DefaultPalette;

/* the interface tool */
typedef struct ControlType {
    struct ControlType *next;
    AT_FUNC int32_t (*proc)(void *hwnd, void *dc, struct ITElement *element, void **data, ULong msg,
                         void *a, void *b);      /* an ITControlProc */
    char name[0x100];
} ControlType;

#if TARGET_API_MAC_CARBON && NOVA_VER > 10008 && NOVA_VER <= 10010
/* 1.0.10's Carbon toolkit also reads markup in Unicode and keeps an index of languages */
#define IT_UNICODE
#endif

#if TARGET_OS_MAC && !TARGET_CPU_68K && NOVA_VER > 10008 && NOVA_VER <= 10010
#pragma options align=mac68k
#endif

typedef struct ITElement {
    struct ITElement *next;
    struct ITElement *child;
    int32_t tag;
    char *name;
#if NOVA_VER <= 10008
    ULong order;
    ULong sourceOffset;
#endif
    union {
        struct HashTable *attributes;
        char *text;                 /* of a text node */
    };
#if NOVA_VER > 10008
    ULong order;
    ULong sourceOffset;
    unsigned char wide;
#endif
} ITElement;

#if NOVA_VER <= 10008    /* 1.0.8's markup is always narrow */
#define NodeIsWide(node) 0
#else
#define NodeIsWide(node) ((node)->wide)
#endif

typedef struct ITPage {
    struct ITPage *next;
    struct ITPage *link;
    ULong unk08; /* stand-in: only size and place known */
    ITElement *element;
    char name[0x100];
#ifdef IT_UNICODE
    unsigned short title[0x100];
#else
    char title[0x100];
#endif
} ITPage;

typedef struct ITInsert {
    struct ITInsert *next;
    struct ITControlList *list;
    ITElement *element;
} ITInsert;

typedef struct ITControlList {
    ITElement *root;
    struct ITControl *first;
    ITInsert *inserts;
} ITControlList;

typedef struct ITPageTable {
    ITElement *root;
    ULong count;
    ULong buckets;
    ITPage *first;
    ITPage *bucket[32];
} ITPageTable;

typedef struct ITPreload {
    struct ITPreload *next;
    ITImage *image;
    ITImage *mask;
    ITTransparent transparent;
    ULong stamp;
    unsigned char pending;
    char name[1];
} ITPreload;

typedef struct ITSource {
    struct FolderSpec **folder;
    char *file;
    ITElement *root;
    ITElement *interfaceElement;    /* the INTERFACE element shown */
} ITSource;

typedef struct ITFocus {
    struct WindowNode *root;
    struct WindowNode *window;
    struct ITControl *control;
    ULong index;
    void *item;                     /* the platform's control */
} ITFocus;

typedef struct ITInputEvent {
    ITPoint screen;
    ITPoint where;
    DTSysWindow hwnd;
    ULong modifiers;
} ITInputEvent;

typedef struct ITKeyEvent {
    char ch;
    unsigned char key;
    unsigned char vk;
#if NOVA_VER <= 10008
    short code;
#else
    ULong code;
#endif
    ULong modifiers;
#if TARGET_OS_MAC
    short unk0c;                                 /* stand-in: only cleared */
#endif
} ITKeyEvent;

typedef AT_FUNC int32_t (*ITControlProc)(void *hwnd, void *dc, ITElement *element, void **data, ULong msg,
                              void *a, void *b);
typedef AT_FUNC int32_t (*ITWindowProc)(struct WindowNode *window, int32_t refcon, int32_t event, void *where,
                             int32_t index, const char *name);

typedef struct ITControl {
    struct ITControl *next;
    ITControlList *list;
    void **items;
    ITElement *element;
    ITRect bounds;
    ITControlProc proc;
    void *data;
    unsigned char ownsElement;
    unsigned char visible;
} ITControl;

typedef struct WindowNode {
    struct WindowNode *next;
    struct WindowNode *parent;
    ITWindowProc proc;
    int32_t refcon;
    ITRect bounds;
    unsigned char dirty;
    unsigned char unk21; /* stand-in: only size and place known */
    unsigned char closing;
    unsigned char titled;
    unsigned char unbuffered;
    unsigned char visible;
    unsigned char enabled;
    DTSysContext dc;
    DTSysWindow hwnd;
#if TARGET_OS_MAC && NOVA_VER <= 10010
    void *modal;                    /* the DialogPtr of a modal view */
#else
    unsigned char modal;
#endif
#if TARGET_API_MAC_CARBON && NOVA_VER <= 10010
    short savedKind;
#else
    void *tracking;
#if TARGET_OS_MAC && !TARGET_API_MAC_CARBON
    Handle colors;                  /* the window's 'wctb' */
    short savedKind;                /* its windowKind before the toolkit's */
#endif
#endif
    ITImage *image;
    ITImage *buffer;
    ControlType *controlTypes;
    struct ITPreload *preloads;
    ULong preloadTicks;
    char *result;
#if NOVA_VER <= 10008
    struct HashTable *variables;
    ITSource source;
#else
#ifdef IT_UNICODE
    struct ITElement *localization; /* index.iml */
    char languageHint[0x100];
#endif
    char path[0x100];
    ITSource source;
    struct HashTable *variables;
#endif
    ITPageTable *pages;
    ITControlList *controls;
    ITPage *page;
    ITFocus *focus;
    ITFocus focusRecord;
    void **focusables;
    ITColor fore;
    ITColor back;
    ITRect frame;                   /* the INTERFACE's RECT, or WIDTH x HEIGHT */
    ITImage *backdrop;
#ifdef IT_UNICODE
    unsigned short title[0x100];
#else
    char title[0x100];
#endif
} WindowNode;

#if TARGET_API_MAC_CARBON && NOVA_VER <= 10010
void _IT_CheckForMissingWindows(WindowNode *window);
#define CHECK_WINDOWS(w) _IT_CheckForMissingWindows(w)
#else
#define CHECK_WINDOWS(w)
#endif

/* what an input event resolved to; `followed' doubles as the window proc's "handled" */
typedef struct ITClick {
    unsigned char followed;
    WindowNode *window;
    struct ITControl *control;
#ifdef IT_UNICODE
    unsigned char hasLanguage;
    char language[0x100];
#endif
    char link[0x400];
} ITClick;

/* a node of the markup: a tag, as against text or a comment; <!..>, <?..> and the like have their character as the tag */
#define NodeIsTag(node)     AsByte((node)->tag > 0)
#define NodeIsSpecial(node) AsByte((node)->tag > 2 && (node)->tag < 0x7f)
#if TARGET_OS_MAC && !TARGET_CPU_68K && NOVA_VER > 10008 && NOVA_VER <= 10010
#pragma options align=reset
#endif

#if !TARGET_OS_MAC
extern AT_FUNC unsigned char MacEventToMouseEvent(HWND hwnd, UINT msg, WPARAM unused, LPARAM lParam,
                                                  ITInputEvent *event);
extern AT_FUNC unsigned char MacEventToKeyEvent(HWND hwnd, UINT msg, WPARAM vk, ULong lParam,
                                                ITKeyEvent *key);
#endif

#endif
