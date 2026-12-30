/* AmbrosiaTools' shared constants */
#ifndef AMBROSIA_H
#define AMBROSIA_H

#include "aterrors.h"

#define MIN(a, b)           ((a) < (b) ? (a) : (b))
#define MAX(a, b)           ((a) > (b) ? (a) : (b))
#define kMinShort           (-32768L)
#define kMaxShort           32767L

/* the file tool */

#define kFolderShared       -7
#define kFolderDocuments    -6
#define kFolderTemporary    -5
#define kFolderAppData      -4
#define kFolderUserData     -3
#define kFolderApplication  -2
#define kParentFolder       -1      /* for a name: the folder that holds the path */
#if NOVA_VER <= 10006
#define kFolderFirst        kFolderDocuments
#else
#define kFolderFirst        kFolderShared
#endif

/* FTFileInfo.flags; an archive entry keeps the first four as bits of its `flags` */
#define kFTInfoReadable     0
#define kFTInfoWritable     1
#define kFTInfoFolder       2
#define kFTInfoHidden       3
#define kFTInfoArchive      4

#define kEpochYear          1970
#define kDaysPerYear        365
#define kSecondsPerMinute   60
#define kSecondsPerHour     3600
#define kSecondsPerDay      86400
#define kMicrosPerSecond    1000000
#define kFebruary           2
#if TARGET_OS_MAC
#define kSecondsTo1970      2082844800 /* from 1904 */
#endif
#define kArchiveDefaultEntries  10           /* the places in a file of files */
#define kArchiveMaxEntries      1000
#define ATSwap16(v)         ((long long)Swap16(v)) /* these widen */
#define ATSwap32(v)         ((long long)Swap32(v))
/* a value of a big-endian file, compared or stored in place */
#if TARGET_OS_MAC
#define ATFromBE16(v)       (v)
#define ATFromBE32(v)       (v)
#else
#define ATFromBE16(v)       ATSwap16(v)
#define ATFromBE32(v)       ATSwap32(v)
#endif
#if TARGET_RT_BIG_ENDIAN
#define ATFromLE16(v)       ATSwap16(v)
#define ATFromLE32(v)       ATSwap32(v)
#else
#define ATFromLE16(v)       (v)
#define ATFromLE32(v)       (v)
#endif
#define IsSignature(s, t)   ((s)[0] == (t)[0] && (s)[1] == (t)[1] && (s)[2] == (t)[2] \
                             && (s)[3] == (t)[3])

#define kThreadStack                      0x10000 /* every AmbrosiaTools CreateThread */

/* the socket layer */
#define kSleepMs            5
#define kStackInet          0
#define kStackAppleTalk     1
#define kNameBytes          256   /* a host's name */
#define kMaxTtl             255
#if TARGET_OS_MAC
#define kLoopback           0x7f000001
#else
#define kLoopback           0x0100007f /* network order */
#endif

enum { /* a socket's states */
    kStateClosed,
    kStateListening,
    kStateAccepting,                /* a connection waits to be taken */
    kStateConnecting,
    kStateOpen,
    kStateSendDown,
    kStatePeerClosed,
    kStateClosing,
    kStateDead
};

enum { /* a socket's events and, of DatagramControl, its options */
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
    kOptionNetMask,                 /* TCP/IP's; AppleTalk gives node 0xff, Windows an empty address */
    kOptionTtl = 0x16000,
    kOptionName = 0x22000           /* the Mac's */
};

#define kDecimalDigits      "0123456789"
#define kHexDigits          "0123456789ABCDEF"

/* the flags of a conversion in StringFormatVarg and UnicodeFormatVarg */
#define kFlagZero       0x01                     /* '0' */
#define kFlagLeft       0x02                     /* '-' */
#define kFlagPlus       0x04                     /* '+' */
#define kFlagSpace      0x08                     /* ' ' */
#define kFlagPascal     0x10                     /* '#' */

/* Unicode */
#define kAsciiMax               0x7f
#define kByteOrderMark          0xfeff
#define kBmpMax                 0xffff
#define kEmptyW                 L""
#define kConversionOK           0                /* ConvertUTF's results */
#define kSourceExhausted        1
#define kSourcePartial          2
#define kTargetExhausted        3
#define kBudgetSpent            4
#define kSourceIllegal          5
#define kStrictConversion       1                /* and its flags */
#define kPastNul                2

/* the interface tool: control messages, a control proc's first argument */
#define kMsgCreate          0x00
#define kMsgOpen            0x01
#define kMsgClose           0x02
#define kMsgDispose         0x03
#define kMsgHitTest         0x10
#define kMsgClick           0x11
#define kMsgPaint           0x12
#define kMsgIdle            0x13
#define kMsgUnsent          0x14             /* every control has a case, nobody sends it */
#define kMsgTrack           0x15
#define kMsgKey             0x16
#define kMsgPress           0x17
#define kMsgCursor          0x18
#define kMsgEdit            0x20 /* + an edit command */
#define kEditUndo           1    /* the edit commands: the items of the Edit menu */
#define kEditLine1          2    /* a dividing line */
#define kEditCut            3
#define kEditCopy           4
#define kEditPaste          5
#define kEditClear          6
#define kEditLine2          7
#define kEditSelectAll      8
#if TARGET_OS_MAC
#define kCursorHand         5    /* IT_SetCursor: the others are resources */
#define kBeepTicks          7
#if TARGET_API_MAC_CARBON
#define kSetWindowPort      SetPortWindowPort
#else
#define kSetWindowPort      SetPort
#endif
#else
#define kCursorHand         IDC_HAND
#endif
#define kMsgActivate        0x30
#define kMsgDeactivate      0x31
#define kMsgItems           0x32
#define kMsgFocus           0x33
#define kMsgGetBounds       0x40
#define kMsgBounds          0x41
#define kMsgGetTitle        0x42
#define kMsgTitle           0x43
#define kMsgGetText         0x44
#define kMsgSetText         0x45
#define kMsgChild           0x46             /* a frame's child */
#define kMsgGetValue        0x46             /* the same number: a control's value */
#define kMsgSetValue        0x47
#define kMsgVisible         0x48
#define kMsgShow            0x49
#define kMsgEnabled         0x4a
#define kMsgEnable          0x4b
#define kMsgGetFore         0x4c
#define kMsgFore            0x4d
#define kMsgGetBack         0x4e
#define kMsgBack            0x4f

/* the interface tool: what the window's callback hears; from kViewEventPressed on about a control and the mouse */
#define kViewEventCreate    0
#define kViewEventClose     1
#if NOVA_VER <= 10008 /* no page-open event yet */
#define kViewEventPageShown 2
#define kViewEventIdle      3                /* between the others */
#define kViewEventLeave     5
#define kViewEventFocus     6
#define kViewEventFollow    8
#define kViewEventBlur      10
#define kViewEventPressed   11
#define kViewEventLeft      12
#define kViewEventEntered   13
#define kViewEventReleased  14
#else
#define kViewEventPageOpen  2
#define kViewEventPageShown 3
#define kViewEventIdle      4                /* between the others */
#define kViewEventLeave     6
#define kViewEventFocus     7
#define kViewEventFollow    9
#define kViewEventBlur      11
#define kViewEventPressed   12
#define kViewEventLeft      13
#define kViewEventEntered   14
#define kViewEventReleased  15
#endif
#define kViewEventLanguage  0x10

/* the interface tool: input events */
#define kModCapsLock        0x00000001
#define kModShift           0x00000002
#define kModControl         0x00000004
#if TARGET_OS_MAC
#define kModAlt             0x00000010
#else
#define kModAlt             0x00000008
#endif
#define kModWindows         0x00000010
#define kModNumLock         0x00000100
#define kModScrollLock      0x00000200
#define kModSwapped         0x00000400
#define kModLeftButton      0x00010000
#define kModRightButton     0x00020000
#define kModMiddleButton    0x00040000
#define kModButtons         (kModLeftButton | kModRightButton | kModMiddleButton)
#define kModStillDown       0x10000000
#define kModRepeat          0x40000000
#define kModMouse           (1 << 31)

#define kKeyReturn          0x91
#define kKeyTab             0x92
#define kKeyBackspace       0x93
#define kKeyEnter           0x95
#define kKeyInsert          0x96 /* then delete, home, end, page up, page down, left, down, right */
#define kKeyUpArrow         0x9f
#define kKeyEscape          0xa0

/* the interface tool: text */
#define kAlignLeft          (-1)
#define kAlignCenter        0
#define kAlignRight         1
#define kLinkColour         0xff0000eeUL
#define kDefaultPoints      12

#define kStyleBold          0x01
#define kStyleItalic        0x02
#define kStyleUnderline     0x04
#define kStyleTeletype      0x08
#define kStylePre           0x10
#define kStyleLink          0x20
#define kStyleColor         0x40

#define kTagComment         (-3)
#define kTagEmbed           (-2) /* a raw tag's content */
#define kTagText            (-1) /* a text node: its text where the attributes go */
#define kTagRoot            0
#define kTagElement         1
#define kTagEnd             2

#define kClassName          0x01L
#define kClassSpace         0x02L

/* the interface tool: images */
#define kIndexedDepth       8
#define kFormatRgb555       0x555 /* a format: the channels' widths as nibbles */
#define kFormatRgb565       0x565
#define kInverseTableSize   8192
#define Expand5(c)          (((c) << 3) | ((c) >> 2)) /* 5 bits to 8 */
#define ReadWord(f)                                         \
    THROW_ERR(DT_BufferRead(stream, &(f), 2));              \
    (f) = FromBE16(f)
#define ReadLong(f)                                         \
    THROW_ERR(DT_BufferRead(stream, &(f), 4));              \
    (f) = FromBE32(f)

#define kPixelsKey          0x8889
#define kPixelsWholeWindow  0x01
#define kPixelsFixedTable   0x04        /* the Mac: a screen with a fixed colour table */
#define kPixelsStaleInverseBit 3   /* a bit's number; nobody sets it */
#define kPixelsInBitmap     0x10
#define kPixelsBitsChanged  0x20
#define kPixelsOnScreenBit  30          /* a bit's number: the Mac draws on the screen itself */
#define kPixelsTempMem      0x80000000  /* a GWorld in temporary memory */
#define kTransparentNone    0       /* ITTransparent.mode */
#define kTransparentMask    1
#define kTransparentAlpha   2
#define kTransparentBlend   3       /* key.alpha from 0, clear, to 0xff, opaque */
#define kTransparentMaskBlend 4
#define kTransparentKey     5       /* key.alpha is the index, or key the colour, that stays clear */

/* the interface tool: limits */
#define kMinLong            ((int32_t)0x80000000)
#define kMaxLong            0x7fffffff
#define kChunkMax           204800
#define kPressMs            120
#define kTextMax            256
#define kLinkMax            1024 /* an ITClick's link */
#define kRegionLimit        32000

#endif
