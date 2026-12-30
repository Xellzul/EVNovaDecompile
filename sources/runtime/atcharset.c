// COMPILE: -opt level=2,intrinsics,space -enum min -align 8 -Cpp_exceptions off
// COMPILER: mwccsym2 2.4.7 build 335 + MSL 2001
// COMPILE-WHY: AmbrosiaTools' line
/* the character sets: their names, their tables and entities, and the UTF-16 calls that read them */

#include <stdarg.h>

#include "burgerplat.h"
#include "burgertypes.h"
#include "burger.h"
#include "ambrosia.h"
#include "atcharset.h"
#include "athashtbl.h"
#include "atfold.h"
#include "utf16.h"
#include "ustring.h"

typedef struct CharsetInfo {
    char name[256];
    ULong tag;
    ULong kind;
    void *table;
} CharsetInfo;

#define kNameTableFlags     (kKeyFold | kUnique)
#define kEntityTableFlags   (kKindBinary | kLargeTable | kUnique)
#define kLiteralTableFlags  (kKindBinary | kLargeTable | kUnique)

#define kTagMac             'MAC '
#define kTagWin             'WIN '
#define kTagIso             'ISO '
#define kTagUtf8            'UTF8'
#define kTagUtf16           'UT16'
#define kTagUtf32           'UT32'
#define kTagUnknown         -1

#define kBomUtf8            0xefbbbfff
#define kBomUtf16Big        0xfeffffff
#define kBomUtf16Little     0xfffeffff
#if TARGET_OS_MAC
#define kBomUtf16Native     kBomUtf16Big
#else
#define kBomUtf16Native     kBomUtf16Little
#endif
#define kBomUtf32Big        0x0000feff
#define kBomUtf32Little     0xfffe0000
#define kBomUtf32Odd        0x0000fffe
#define kBomUtf32Even       0xfeff0000

#define kKindUnknown        -1
#define kKindAscii          0
#define kKindMacText        1
#define kKindText           2
#define kKindUnicode        3

#define kSubstitute         0x1a

#define kHasMac             0x01
#define kHasWin             0x02
#define kHasIso             0x04
#define kWinHasMac          0x40
#define kNonAscii           0xff80
#define kHighStart          0xa0

static struct HashTable *gTextMappingsHashRef = 0;       /* 0x00867d98 entities */
static struct HashTable *gTextEncodingsHashRef = 0;      /* 0x00867d9c names */
static unsigned char gTextMappingsValid = false;         /* 0x00867da0 tables built */
static ULong gUnicodeMappingCount = 0;                   /* 0x00867da4 */
#if TARGET_API_MAC_CARBON
static CFStringEncoding sIndirectEncoding = 0;
#endif
static CharEntry gTextMappingsMac[256];                  /* 0x0086aab4 MacRoman */
static CharEntry gTextMappingsWin[256];                  /* 0x00869eb4 Windows-1252 */
static CharEntry gTextMappingsIso[256];                  /* 0x008692b4 ISO-8859-1 */
static unsigned char gTextMappingsFlags[256];            /* 0x008691b4 per-code flags */
static UnicodeEntry gUnicodeMappings[256];               /* 0x00868db4 */

/* a character in the machine's byte order */
#if TARGET_RT_BIG_ENDIAN
#define UNICODE_BYTES(high, low) high low
#else
#define UNICODE_BYTES(high, low) low high
#endif
/* 0x00578c4c rows of CharEntry in one string, whose NUL stands behind the last */
static const char gTextMappings[] =
    UNICODE_BYTES("\x00", "\x00") "\x00\x00\x00" "\0\0\0\0\0\0\0"
    UNICODE_BYTES("\x00", "\x26") "\x26\x26\x26" "amp\0\0\0\0"
    UNICODE_BYTES("\x00", "\x3c") "\x3c\x3c\x3c" "lt\0\0\0\0\0"
    UNICODE_BYTES("\x00", "\x3e") "\x3e\x3e\x3e" "gt\0\0\0\0\0"
    UNICODE_BYTES("\x00", "\x22") "\x22\x22\x22" "quot\0\0\0"
    UNICODE_BYTES("\x20", "\xac") "\x00\x80\xdb" "euro\0\0\0"
    UNICODE_BYTES("\x20", "\x1a") "\x00\x82\xe2" "sbquo\0\0"
    UNICODE_BYTES("\x01", "\x92") "\x00\x83\xc4" "fnof\0\0\0"
    UNICODE_BYTES("\x20", "\x1e") "\x00\x84\xe3" "bdquo\0\0"
    UNICODE_BYTES("\x20", "\x26") "\x00\x85\xc9" "hellip\0"
    UNICODE_BYTES("\x20", "\x20") "\x00\x86\xa0" "dagger\0"
    UNICODE_BYTES("\x20", "\x21") "\x00\x87\xe0" "Dagger\0"
    UNICODE_BYTES("\x02", "\xc6") "\x00\x88\xf6" "circ\0\0\0"
    UNICODE_BYTES("\x20", "\x30") "\x00\x89\xe4" "permil\0"
    UNICODE_BYTES("\x01", "\x60") "\x00\x8a\x00" "Scaron\0"
    UNICODE_BYTES("\x20", "\x39") "\x00\x8b\xdc" "lsaquo\0"
    UNICODE_BYTES("\x01", "\x52") "\x00\x8c\xce" "OElig\0\0"
    UNICODE_BYTES("\x01", "\x7d") "\x00\x8e\x00" "Zcaron\0"
    UNICODE_BYTES("\x20", "\x18") "\x00\x91\xd4" "lsquo\0\0"
    UNICODE_BYTES("\x20", "\x19") "\x00\x92\xd5" "rsquo\0\0"
    UNICODE_BYTES("\x20", "\x1c") "\x00\x93\xd2" "ldquo\0\0"
    UNICODE_BYTES("\x20", "\x1d") "\x00\x94\xd3" "rdquo\0\0"
    UNICODE_BYTES("\x20", "\x22") "\x00\x95\xa5" "bull\0\0\0"
    UNICODE_BYTES("\x20", "\x13") "\x00\x96\xd0" "ndash\0\0"
    UNICODE_BYTES("\x20", "\x14") "\x00\x97\xd1" "mdash\0\0"
    UNICODE_BYTES("\x02", "\xdc") "\x00\x98\xf7" "tilde\0\0"
    UNICODE_BYTES("\x21", "\x22") "\x00\x99\xaa" "trade\0\0"
    UNICODE_BYTES("\x01", "\x61") "\x00\x9a\x00" "scaron\0"
    UNICODE_BYTES("\x20", "\x3a") "\x00\x9b\xdd" "rsaquo\0"
    UNICODE_BYTES("\x01", "\x53") "\x00\x9c\xcf" "oelig\0\0"
    UNICODE_BYTES("\x01", "\x7e") "\x00\x00\x00" "zcaron\0"
    UNICODE_BYTES("\x01", "\x78") "\x00\x9f\xd9" "Yuml\0\0\0"
    UNICODE_BYTES("\x00", "\xa0") "\xa0\xa0\xca" "nbsp\0\0\0"
    UNICODE_BYTES("\x00", "\xa1") "\xa1\xa1\xc1" "iexcl\0\0"
    UNICODE_BYTES("\x00", "\xa2") "\xa2\xa2\xa2" "cent\0\0\0"
    UNICODE_BYTES("\x00", "\xa3") "\xa3\xa3\xa3" "pound\0\0"
    UNICODE_BYTES("\x00", "\xa4") "\xa4\xa4\x00" "curren\0"
    UNICODE_BYTES("\x00", "\xa5") "\xa5\xa5\xb4" "yen\0\0\0\0"
    UNICODE_BYTES("\x00", "\xa6") "\xa6\xa6\x00" "brvbar\0"
    UNICODE_BYTES("\x00", "\xa7") "\xa7\xa7\xa4" "sect\0\0\0"
    UNICODE_BYTES("\x00", "\xa8") "\xa8\xa8\xac" "uml\0\0\0\0"
    UNICODE_BYTES("\x00", "\xa9") "\xa9\xa9\xa9" "copy\0\0\0"
    UNICODE_BYTES("\x00", "\xaa") "\xaa\xaa\xbb" "ordf\0\0\0"
    UNICODE_BYTES("\x00", "\xab") "\xab\xab\xc7" "laquo\0\0"
    UNICODE_BYTES("\x00", "\xac") "\xac\xac\xc2" "not\0\0\0\0"
    UNICODE_BYTES("\x00", "\xad") "\xad\xad\x00" "shy\0\0\0\0"
    UNICODE_BYTES("\x00", "\xae") "\xae\xae\xa8" "reg\0\0\0\0"
    UNICODE_BYTES("\x00", "\xaf") "\xaf\xaf\xf8" "macr\0\0\0"
    UNICODE_BYTES("\x00", "\xb0") "\xb0\xb0\xa1" "deg\0\0\0\0"
    UNICODE_BYTES("\x00", "\xb1") "\xb1\xb1\xb1" "plusmn\0"
    UNICODE_BYTES("\x00", "\xb2") "\xb2\xb2\x00" "sup2\0\0\0"
    UNICODE_BYTES("\x00", "\xb3") "\xb3\xb3\x00" "sup3\0\0\0"
    UNICODE_BYTES("\x00", "\xb4") "\xb4\xb4\xab" "acute\0\0"
    UNICODE_BYTES("\x00", "\xb5") "\xb5\xb5\xb5" "micro\0\0"
    UNICODE_BYTES("\x00", "\xb6") "\xb6\xb6\xa6" "para\0\0\0"
    UNICODE_BYTES("\x00", "\xb7") "\xb7\xb7\xe1" "middot\0"
    UNICODE_BYTES("\x00", "\xb8") "\xb8\xb8\xfc" "cedil\0\0"
    UNICODE_BYTES("\x00", "\xb9") "\xb9\xb9\x00" "sup1\0\0\0"
    UNICODE_BYTES("\x00", "\xba") "\xba\xba\xbc" "ordm\0\0\0"
    UNICODE_BYTES("\x00", "\xbb") "\xbb\xbb\xc8" "raquo\0\0"
    UNICODE_BYTES("\x00", "\xbc") "\xbc\xbc\x00" "frac14\0"
    UNICODE_BYTES("\x00", "\xbd") "\xbd\xbd\x00" "frac12\0"
    UNICODE_BYTES("\x00", "\xbe") "\xbe\xbe\x00" "frac34\0"
    UNICODE_BYTES("\x00", "\xbf") "\xbf\xbf\xc0" "iquest\0"
    UNICODE_BYTES("\x00", "\xc0") "\xc0\xc0\x00" "Agrave\0"
    UNICODE_BYTES("\x00", "\xc1") "\xc1\xc1\xe7" "Aacute\0"
    UNICODE_BYTES("\x00", "\xc2") "\xc2\xc2\xe5" "Acirc\0\0"
    UNICODE_BYTES("\x00", "\xc3") "\xc3\xc3\xcc" "Atilde\0"
    UNICODE_BYTES("\x00", "\xc4") "\xc4\xc4\x80" "Auml\0\0\0"
    UNICODE_BYTES("\x00", "\xc5") "\xc5\xc5\x81" "Aring\0\0"
    UNICODE_BYTES("\x00", "\xc6") "\xc6\xc6\xae" "AElig\0\0"
    UNICODE_BYTES("\x00", "\xc7") "\xc7\xc7\x82" "Ccedil\0"
    UNICODE_BYTES("\x00", "\xc8") "\xc8\xc8\xe9" "Egrave\0"
    UNICODE_BYTES("\x00", "\xc9") "\xc9\xc9\x83" "Eacute\0"
    UNICODE_BYTES("\x00", "\xca") "\xca\xca\xe6" "Ecirc\0\0"
    UNICODE_BYTES("\x00", "\xcb") "\xcb\xcb\xe8" "Euml\0\0\0"
    UNICODE_BYTES("\x00", "\xcc") "\xcc\xcc\xed" "Igrave\0"
    UNICODE_BYTES("\x00", "\xcd") "\xcd\xcd\xea" "Iacute\0"
    UNICODE_BYTES("\x00", "\xce") "\xce\xce\xeb" "Icirc\0\0"
    UNICODE_BYTES("\x00", "\xcf") "\xcf\xcf\xec" "Iuml\0\0\0"
    UNICODE_BYTES("\x00", "\xd0") "\xd0\xd0\x00" "ETH\0\0\0\0"
    UNICODE_BYTES("\x00", "\xd1") "\xd1\xd1\x84" "Ntilde\0"
    UNICODE_BYTES("\x00", "\xd2") "\xd2\xd2\xf1" "Ograve\0"
    UNICODE_BYTES("\x00", "\xd3") "\xd3\xd3\xee" "Oacute\0"
    UNICODE_BYTES("\x00", "\xd4") "\xd4\xd4\xef" "Ocirc\0\0"
    UNICODE_BYTES("\x00", "\xd5") "\xd5\xd5\xcd" "Otilde\0"
    UNICODE_BYTES("\x00", "\xd6") "\xd6\xd6\x85" "Ouml\0\0\0"
    UNICODE_BYTES("\x00", "\xd7") "\xd7\xd7\x00" "times\0\0"
    UNICODE_BYTES("\x00", "\xd8") "\xd8\xd8\xaf" "Oslash\0"
    UNICODE_BYTES("\x00", "\xd9") "\xd9\xd9\xf4" "Ugrave\0"
    UNICODE_BYTES("\x00", "\xda") "\xda\xda\xf2" "Uacute\0"
    UNICODE_BYTES("\x00", "\xdb") "\xdb\xdb\xf3" "Ucirc\0\0"
    UNICODE_BYTES("\x00", "\xdc") "\xdc\xdc\x86" "Uuml\0\0\0"
    UNICODE_BYTES("\x00", "\xdd") "\xdd\xdd\x00" "Yacute\0"
    UNICODE_BYTES("\x00", "\xde") "\xde\xde\x00" "THORN\0\0"
    UNICODE_BYTES("\x00", "\xdf") "\xdf\xdf\xa7" "szlig\0\0"
    UNICODE_BYTES("\x00", "\xe0") "\xe0\xe0\x88" "agrave\0"
    UNICODE_BYTES("\x00", "\xe1") "\xe1\xe1\x87" "aacute\0"
    UNICODE_BYTES("\x00", "\xe2") "\xe2\xe2\x89" "acirc\0\0"
    UNICODE_BYTES("\x00", "\xe3") "\xe3\xe3\x8b" "atilde\0"
    UNICODE_BYTES("\x00", "\xe4") "\xe4\xe4\x8a" "auml\0\0\0"
    UNICODE_BYTES("\x00", "\xe5") "\xe5\xe5\x8c" "aring\0\0"
    UNICODE_BYTES("\x00", "\xe6") "\xe6\xe6\xbe" "aelig\0\0"
    UNICODE_BYTES("\x00", "\xe7") "\xe7\xe7\x8d" "ccedil\0"
    UNICODE_BYTES("\x00", "\xe8") "\xe8\xe8\x8f" "egrave\0"
    UNICODE_BYTES("\x00", "\xe9") "\xe9\xe9\x8e" "eacute\0"
    UNICODE_BYTES("\x00", "\xea") "\xea\xea\x90" "ecirc\0\0"
    UNICODE_BYTES("\x00", "\xeb") "\xeb\xeb\x91" "euml\0\0\0"
    UNICODE_BYTES("\x00", "\xec") "\xec\xec\x93" "igrave\0"
    UNICODE_BYTES("\x00", "\xed") "\xed\xed\x92" "iacute\0"
    UNICODE_BYTES("\x00", "\xee") "\xee\xee\x94" "icirc\0\0"
    UNICODE_BYTES("\x00", "\xef") "\xef\xef\x95" "iuml\0\0\0"
    UNICODE_BYTES("\x00", "\xf0") "\xf0\xf0\x00" "eth\0\0\0\0"
    UNICODE_BYTES("\x00", "\xf1") "\xf1\xf1\x96" "ntilde\0"
    UNICODE_BYTES("\x00", "\xf2") "\xf2\xf2\x98" "ograve\0"
    UNICODE_BYTES("\x00", "\xf3") "\xf3\xf3\x97" "oacute\0"
    UNICODE_BYTES("\x00", "\xf4") "\xf4\xf4\x99" "ocirc\0\0"
    UNICODE_BYTES("\x00", "\xf5") "\xf5\xf5\x9b" "otilde\0"
    UNICODE_BYTES("\x00", "\xf6") "\xf6\xf6\x9a" "ouml\0\0\0"
    UNICODE_BYTES("\x00", "\xf7") "\xf7\xf7\xd6" "divide\0"
    UNICODE_BYTES("\x00", "\xf8") "\xf8\xf8\xbf" "oslash\0"
    UNICODE_BYTES("\x00", "\xf9") "\xf9\xf9\x9d" "ugrave\0"
    UNICODE_BYTES("\x00", "\xfa") "\xfa\xfa\x9c" "uacute\0"
    UNICODE_BYTES("\x00", "\xfb") "\xfb\xfb\x9e" "ucirc\0\0"
    UNICODE_BYTES("\x00", "\xfc") "\xfc\xfc\x9f" "uuml\0\0\0"
    UNICODE_BYTES("\x00", "\xfd") "\xfd\xfd\x00" "yacute\0"
    UNICODE_BYTES("\x00", "\xfe") "\xfe\xfe\x00" "thorn\0\0"
    UNICODE_BYTES("\x00", "\xff") "\xff\xff\xd8" "yuml\0\0\0"
    UNICODE_BYTES("\x22", "\x60") "\x00\x00\xad" "ne\0\0\0\0\0"
    UNICODE_BYTES("\x22", "\x1e") "\x00\x00\xb0" "infin\0\0"
    UNICODE_BYTES("\x22", "\x64") "\x00\x00\xb2" "le\0\0\0\0\0"
    UNICODE_BYTES("\x22", "\x65") "\x00\x00\xb3" "ge\0\0\0\0\0"
    UNICODE_BYTES("\x22", "\x02") "\x00\x00\xb6" "part\0\0\0"
    UNICODE_BYTES("\x22", "\x11") "\x00\x00\xb7" "sum\0\0\0\0"
    UNICODE_BYTES("\x22", "\x0f") "\x00\x00\xb8" "prod\0\0\0"
    UNICODE_BYTES("\x03", "\xc0") "\x00\x00\xb9" "pi\0\0\0\0\0"
    UNICODE_BYTES("\x22", "\x2b") "\x00\x00\xba" "int\0\0\0\0"
    UNICODE_BYTES("\x03", "\xa9") "\x00\x00\xbd" "Omega\0\0"
    UNICODE_BYTES("\x22", "\x1a") "\x00\x00\xc3" "radic\0\0"
    UNICODE_BYTES("\x22", "\x48") "\x00\x00\xc5" "asymp\0\0"
    UNICODE_BYTES("\x22", "\x06") "\x00\x00\xc6" "\0\0\0\0\0\0\0"
    UNICODE_BYTES("\x25", "\xca") "\x00\x00\xd7" "loz\0\0\0\0"
    UNICODE_BYTES("\x20", "\x44") "\x00\x00\xda" "frasl\0\0"
    UNICODE_BYTES("\x20", "\x44") "\x00\x00\xde" "\0\0\0\0\0\0\0"
    UNICODE_BYTES("\x20", "\x44") "\x00\x00\xdf" "\0\0\0\0\0\0\0"
    UNICODE_BYTES("\xf8", "\xff") "\x00\x00\xf0" "\0\0\0\0\0\0\0"
    UNICODE_BYTES("\x01", "\x31") "\x00\x00\xf5" "\0\0\0\0\0\0\0"
    UNICODE_BYTES("\x02", "\xd8") "\x00\x00\xf9" "\0\0\0\0\0\0\0"
    UNICODE_BYTES("\x02", "\xd9") "\x00\x00\xfa" "\0\0\0\0\0\0\0"
    UNICODE_BYTES("\x02", "\xda") "\x00\x00\xfb" "\0\0\0\0\0\0\0"
    UNICODE_BYTES("\x02", "\xdd") "\x00\x00\xfd" "\0\0\0\0\0\0\0"
    UNICODE_BYTES("\x02", "\xdb") "\x00\x00\xfe" "\0\0\0\0\0\0\0"
    UNICODE_BYTES("\x02", "\xc7") "\x00\x00\xff" "\0\0\0\0\0\0\0";
#define kCharRows (sizeof(gTextMappings) / sizeof(CharEntry))

static char gTextMappingSubstitute = kSubstitute; /* 0x0057937c */

static void _EncodingPostflight(void);
static int32_t _EncodingPreflightMappings(void *table);

// FUNCTION: EVNOVA 0x005047d3
int32_t _EncodingPreflight(void)
{
    CharsetInfo info;
    int32_t err;

    err = 0;
    if (gTextEncodingsHashRef == 0) {
        THROW_IF((gTextEncodingsHashRef = HashCreate(kNameTableFlags)) == 0, kATErrNoMemory);
        info.table = gTextMappingsIso;
        info.tag = 0;
        StringCopy(info.name, "Unknown"); /* BUG: info.kind is unset here and below */
        THROW_ERR(HashInsertData(gTextEncodingsHashRef, "US_ASCII", &info, sizeof(info)));
        THROW_ERR(HashInsertData(gTextEncodingsHashRef, "ASCII", &info, sizeof(info)));

        info.table = gTextMappingsMac;
        info.tag = kTagMac;
        StringCopy(info.name, "MacRoman");
        THROW_ERR(HashInsertData(gTextEncodingsHashRef, "MacRoman", &info, sizeof(info)));

        info.table = gTextMappingsWin;
        info.tag = kTagWin;
        StringCopy(info.name, "Windows-1252");
        THROW_ERR(HashInsertData(gTextEncodingsHashRef, "Windows_1252", &info, sizeof(info)));
        THROW_ERR(HashInsertData(gTextEncodingsHashRef, "MS_ANSI", &info, sizeof(info)));
        THROW_ERR(HashInsertData(gTextEncodingsHashRef, "CP1252", &info, sizeof(info)));

        info.table = gTextMappingsIso;
        info.tag = kTagIso;
        StringCopy(info.name, "ISO-8859-1");
        THROW_ERR(HashInsertData(gTextEncodingsHashRef, "ISO_8859_1", &info, sizeof(info)));
        THROW_ERR(HashInsertData(gTextEncodingsHashRef, "Latin_1", &info, sizeof(info)));
        THROW_ERR(HashInsertData(gTextEncodingsHashRef, "Latin1", &info, sizeof(info)));
        THROW_ERR(HashInsertData(gTextEncodingsHashRef, "CP819", &info, sizeof(info)));

        info.table = 0;
        info.tag = kTagUtf8;
        StringCopy(info.name, "UTF-8");
        THROW_ERR(HashInsertData(gTextEncodingsHashRef, "UTF_8", &info, sizeof(info)));
    }
    if (gTextMappingsHashRef == 0) {
        THROW_IF((gTextMappingsHashRef = HashCreate(kEntityTableFlags)) == 0, kATErrNoMemory);
        _EncodingPreflightMappings(gTextMappingsHashRef);
        ASSERT_STATE(gTextMappingsValid);
    }
    SystemSetQuitProc(_EncodingPostflight);
done:
    if (err != 0 && gTextEncodingsHashRef != 0) {
        HashDispose(gTextEncodingsHashRef);
        gTextEncodingsHashRef = 0;
    }
    if (err != 0 && gTextMappingsHashRef != 0) {
        HashDispose(gTextMappingsHashRef);
        gTextMappingsHashRef = 0;
        gTextMappingsValid = 0;
    }
    return err;
}

// FUNCTION: EVNOVA 0x00504ad9
static void _EncodingPostflight(void)
{
    if (gTextEncodingsHashRef != 0) {
        HashDispose(gTextEncodingsHashRef);
        gTextEncodingsHashRef = 0;
    }
    if (gTextMappingsHashRef != 0) {
        HashDispose(gTextMappingsHashRef);
        gTextMappingsHashRef = 0;
    }
    gTextMappingSubstitute = kSubstitute;
    gTextMappingsValid = 0;
}

// FUNCTION: EVNOVA 0x00504b20
static int32_t _EncodingPreflightMappings(void *table)
{
    int32_t err;
    CharEntry entry;
    char name[256];
    unsigned char index;
    const CharEntry *row;
    ULong i;
    ULong count;
    ULong rows;

    err = 0;
    MemoryClear(&entry, sizeof(entry));
    MemoryClear(gUnicodeMappings, sizeof(gUnicodeMappings));
    gUnicodeMappingCount = 0;

    entry.unicode = gTextMappingSubstitute;
    entry.iso = gTextMappingSubstitute;
    entry.win = gTextMappingSubstitute;
    entry.mac = gTextMappingSubstitute;
    entry.entity[0] = 0;
    gTextMappingsIso[0] = entry;
    gTextMappingsWin[0] = entry;
    gTextMappingsMac[0] = entry;
    gTextMappingsFlags[0] = 0;
    for (i = 1; i < 128; i++) {
        entry.unicode = i;
        entry.iso = i;
        entry.win = i;
        entry.mac = i;
        entry.entity[0] = 0;
        gTextMappingsIso[i] = entry;
        gTextMappingsWin[i] = entry;
        gTextMappingsMac[i] = entry;
        gTextMappingsFlags[i] = 0xff;
    }
    for (i = 128; i < 256; i++) {
        entry.unicode = gTextMappingSubstitute;
        entry.iso = gTextMappingSubstitute;
        entry.win = gTextMappingSubstitute;
        entry.mac = gTextMappingSubstitute;
        entry.entity[0] = 0;
        gTextMappingsIso[i] = entry;
        gTextMappingsWin[i] = entry;
        gTextMappingsMac[i] = entry;
        gTextMappingsFlags[i] = 0;
    }

    rows = kCharRows;
    for (i = count = 0; i < rows; i++) {
        row = (const CharEntry *)gTextMappings + i;
        entry = *row;
        if (entry.unicode == 0)
            entry.unicode = gTextMappingSubstitute;
        if (entry.iso == 0)
            entry.iso = gTextMappingSubstitute;
        if (entry.win == 0)
            entry.win = gTextMappingSubstitute;
        if (entry.mac == 0)
            entry.mac = gTextMappingSubstitute;
        if (row->iso != 0) {
            gTextMappingsIso[row->iso] = entry;
            gTextMappingsFlags[row->mac] |= kHasIso; /* BUG: row->iso is meant */
        }
        if (row->win != 0) {
            gTextMappingsWin[row->win] = entry;
            gTextMappingsFlags[row->mac] |= kHasWin; /* BUG: row->win is meant */
        }
        if (row->mac != 0) {
            gTextMappingsMac[row->mac] = entry;
            gTextMappingsFlags[row->mac] |= kHasMac;
        }
        if ((row->unicode & kNonAscii) != 0 && count < 256) {
#if TARGET_OS_MAC
            index = row->mac;
#else
            index = row->win;
#endif
            if (index != 0) {
                gUnicodeMappings[count].unicode = row->unicode;
                gUnicodeMappings[count].native = index;
                gUnicodeMappingCount++;
                count++;
            }
        }
        if (table != 0 && row->entity[0] != 0) {
            index = i;
            StringFormatSafe(name, sizeof(name), "&%s;", row->entity);
            THROW_ERR(HashInsertData(table, name, &index, 1));
        }
    }
#if !TARGET_OS_MAC
    for (i = kHighStart; i < 256; i++) {
        if (gTextMappingsWin[i].mac != 0) /* BUG: never 0: the substitute stands there */
            gTextMappingsFlags[i] |= kWinHasMac;
    }
#endif
    gTextMappingsValid = 1;
done:
    return err;
}

/* a character set by name, '-' read as '_' */
// FUNCTION: EVNOVA 0x00504e34
CharsetInfo *_EncodingLookupByName(const char *name)
{
    char key[256];
    char *p;
    CharsetInfo *info;
    int32_t err;

    err = 0;
    info = 0;
    ASSERT(name != 0 && *name != 0);
    ASSERT_STATE(gTextEncodingsHashRef != 0);
    String2UpperCopySafe(key, name, sizeof(key));
    while ((p = StringFindDelimiter(key, "-")) != 0)
        *p = '_';
    info = (CharsetInfo *)HashLookup(gTextEncodingsHashRef, key, 0);
    return info;
}

/* 0 for the platform's own set */
// FUNCTION: EVNOVA 0x00504e91
CharEntry *_EncodingLookupByType(ULong tag)
{
    CharEntry *table;
    int32_t err;

    err = 0;
    table = 0;
    ASSERT_STATE(gTextEncodingsHashRef != 0);
    switch (tag) {
    case 0:
        break;
#if TARGET_OS_MAC
    case kTagMac:
        break;
    case kTagWin:
        table = gTextMappingsWin;
        break;
    case kTagIso:
        table = gTextMappingsIso;
        break;
#else
    case kTagMac:
        table = gTextMappingsMac;
        break;
    case kTagIso:
        table = gTextMappingsIso;
        break;
    case kTagWin:
        break;
#endif
    }
    return table;
}

/* an entity as its character in the platform's own set, 0 when unknown */
// FUNCTION: EVNOVA 0x00504ec8
char EncodingLookupTag(const char *entity)
{
    char key[256];
    unsigned char *index;
    char c;
    int32_t err;
    const CharEntry *row;

    err = 0;
    index = 0;
    row = 0;
    c = 0;
    ASSERT(entity != 0 && *entity != 0);
    StringCopySafe(key, entity, sizeof(key));
    index = (unsigned char *)HashLookup(gTextMappingsHashRef, key, 0);
    if (index == 0 && key[1] >= 'A' && key[1] <= 'Z')
        index = (unsigned char *)HashLookup(gTextMappingsHashRef, String2Upper(key), 0);
    if (index == 0)
        index = (unsigned char *)HashLookup(gTextMappingsHashRef, String2Lower(key), 0);
    if (index != 0) {
        ASSERT_STATE(*index < kCharRows);
        row = (const CharEntry *)gTextMappings + *index;
#if TARGET_OS_MAC
        c = row->mac ? row->mac : gTextMappingSubstitute;
#else
        c = row->win ? row->win : gTextMappingSubstitute;
#endif
    }
    return c;
}

/* the Unicode form a byte-order mark or a leading '<' shows; 0 when none */
// FUNCTION: EVNOVA 0x00504f8d
const char *_IndirectGetUnicodeEncoding(void **handle, ULong *tag, ULong *bom)
{
    int32_t err = 0;
    const char *name = 0;
    ULong t = kTagUnknown;
    ULong mark = 0;
    unsigned char head[4] = { 0 };
    ULong n;

    ASSERT(handle != 0);
    if (tag != 0)
        *tag = kTagUnknown;
    if (bom != 0)
        *bom = 0;
    n = IndirectGetSize(handle);
    MemoryCopy(head, *handle, n < sizeof(head) ? n : sizeof(head));
    if (head[0] == 0xef && head[1] == 0xbb && head[2] == 0xbf) {
        name = "UTF-8";
        t = kTagUtf8;
        mark = kBomUtf8;
    } else if (head[0] == 0xfe && head[1] == 0xff) { /* BUG: takes the last UTF-32 mark below too */
        name = "UTF-16";
        t = kTagUtf16;
        mark = kBomUtf16Big;
    } else if (head[0] == 0xff && head[1] == 0xfe) { /* BUG: takes UTF-32's mark ff fe 00 00 too */
        name = "UTF-16";
        t = kTagUtf16;
        mark = kBomUtf16Little;
    } else if (head[0] == 0 && head[1] == 0 && head[2] == 0xfe && head[3] == 0xff) {
        name = "UTF-32";
        t = kTagUtf32;
        mark = kBomUtf32Big;
    } else if (head[0] == 0xff && head[1] == 0xfe && head[2] == 0 && head[3] == 0) {
        name = "UTF-32";
        t = kTagUtf32;
        mark = kBomUtf32Little;
    } else if (head[0] == 0 && head[1] == 0 && head[2] == 0xff && head[3] == 0xfe) {
        name = "UTF-32";
        t = kTagUtf32;
        mark = kBomUtf32Odd;
    } else if (head[0] == 0xfe && head[1] == 0xff && head[2] == 0 && head[3] == 0) {
        name = "UTF-32";
        t = kTagUtf32;
        mark = kBomUtf32Even;
    } else if (head[0] == 0 && head[1] == '<' && (head[2] != 0 || head[3] != 0)) {
        name = "UTF-16";
        t = kTagUtf16;
        mark = kBomUtf16Big;
    } else if (head[0] == '<' && head[1] == 0 && (head[2] != 0 || head[3] != 0)) {
        name = "UTF-16";
        t = kTagUtf16;
        mark = kBomUtf16Little;
    } else if (head[0] == 0 && head[1] == 0 && head[2] == 0 && head[3] == '<') {
        name = "UTF-32";
        t = kTagUtf32;
        mark = kBomUtf32Big;
    } else if (head[0] == '<' && head[1] == 0 && head[2] == 0 && head[3] == 0) {
        name = "UTF-32";
        t = kTagUtf32;
        mark = kBomUtf32Little;
    } else if (head[0] == 0 && head[1] == 0 && head[2] == '<' && head[3] == 0) {
        name = "UTF-32";
        t = kTagUtf32;
        mark = kBomUtf32Odd;
    } else if (head[0] == 0 && head[1] == '<' && head[2] == 0 && head[3] == 0) {
        name = "UTF-32";
        t = kTagUtf32;
        mark = kBomUtf32Even;
    }
    if (tag != 0)
        *tag = t;
    if (bom != 0)
        *bom = mark;
    return name;
}

/* by a byte-order mark, an `encoding=' on the first line, else a guess from the high bytes */
// FUNCTION: EVNOVA 0x005051f9
ULong _IndirectGetEncoding(void **handle, char *nameOut, ULong *kindOut, ULong *bomOut)
{
    int32_t err;
    const char *name;
    ULong tag;
    const unsigned char *s;
    ULong bom;
    char label[256];
    char key[256];
    const char *guess;
    ULong kind;
    ULong size;
    ULong i;
    char *line;
    ULong start;
    ULong n;
    char *found;
    unsigned char flags;
    unsigned char b;

    err = 0;
    name = 0;
    tag = kTagUnknown;
    kind = kKindUnknown;
    bom = 0;
    ASSERT(handle != 0);
    if (nameOut != 0)
        *nameOut = 0;
    if (kindOut != 0)
        *kindOut = kKindUnknown;
    if (bomOut != 0)
        *bomOut = 0;
    size = IndirectGetSize(handle);
    if (size == 0) {
        name = "US-ASCII";
        tag = 0;
        kind = kKindAscii;
    }
    if (tag == kTagUnknown) {
        if ((name = _IndirectGetUnicodeEncoding(handle, &tag, &bom)) != 0)
            kind = kKindUnicode;
    }
    if (tag == kTagUnknown && size >= 4) {
        line = 0;
        for (i = 0; i < size; i++) {
            if (((char *)*handle)[i] == '\r' || ((char *)*handle)[i] == '\n')
                break;
        }
        THROW_IF((line = MemoryAllocateClear(i + 1)) == 0, kATErrNoMemory);
        MemoryCopy(line, *handle, i);
        if ((found = StringFindString(String2Upper(line), "ENCODING")) != 0) {
            start = found - line + StringGetLength("ENCODING");
            while (line[start] == ' ' || line[start] == '\t')
                start++;
        }
        if (found != 0 && line[start++] == '=') {
            while (line[start] == ' ' || line[start] == '\t')
                start++;
            if (line[start] == '\'' || line[start] == '"')
                start++;
            /* BUG: == where >= was meant, so only '-' of the punctuation run is accepted */
            for (n = start; (line[n] >= 'a' && line[n] <= 'z') || (line[n] >= 'A' && line[n] <= 'Z')
                 || (line[n] >= '0' && line[n] <= '9') || (line[n] == '-' && line[n] <= '_'); n++)
                ;
            StringCopySafe(label, (char *)*handle + start, n - start < sizeof(label) ? n - start + 1 : sizeof(label));
            String2UpperCopySafe(key, label, sizeof(key));
            while ((found = StringFindDelimiter(key, "-")) != 0)
                *found = '_';
            name = HashLookup(gTextEncodingsHashRef, key, 0);
        }
        MemoryDeallocate(line);
        if (name != 0) {
            if (StringCompare(name, "US-ASCII") == 0) { /* BUG: never true, the table says "Unknown" */
                tag = 0;
                kind = kKindAscii;
            } else if (StringCompare(name, "UTF-8") == 0) {
                tag = kTagUtf8;
                kind = kKindUnicode;
            } else if (StringCompare(name, "ISO-8859-1") == 0) {
                tag = kTagIso;
            } else if (StringCompare(name, "Windows-1252") == 0) {
                tag = kTagWin;
            } else if (StringCompare(name, "MacRoman") == 0) {
                tag = kTagMac;
            }
        } else {
            /* BUG: label is uninitialised when no declaration was found */
            name = label;
        }
    }
    if (kindOut != 0 && kind == kKindUnknown) {
        guess = 0;
        flags = 0xff;
        for (i = 0, s = *handle; i < size && flags != 0;
             i++, s++) {
            if ((b = *s) == 0)
                flags = 0;
            else if ((b & 0x80) != 0)
                flags &= gTextMappingsFlags[b];
        }
        if ((flags & 0x80) != 0) {
            guess = "US-ASCII";
            tag = 0;
            kind = kKindAscii;
        } else {
            kind = (flags & kWinHasMac) != 0 ? kKindMacText : kKindText;
            flags &= ~kWinHasMac;
            if (tag == kTagUnknown) {
                if (flags == (kHasWin | kHasIso)) {
                    guess = "ISO-8859-1";
                    tag = kTagIso;
                } else if (flags == kHasWin) {
                    guess = "Windows-1252";
                    tag = kTagWin;
                } else if (flags == kHasMac) {
                    guess = "MacRoman";
                    tag = kTagMac;
                } else {
                    guess = "Unknown";
                    tag = kTagUnknown;
                }
            }
        }
        if (name == 0)
            name = guess;
    }
    if (name == 0)
        name = "Unknown";
done:
    if (nameOut != 0)
        StringCopy(nameOut, name);
    if (kindOut != 0)
        *kindOut = kind;
    if (bomOut != 0)
        *bomOut = bom;
    return tag;
}

/* ASCII, the platform's own set, or UTF-16 in its byte order */
// FUNCTION: EVNOVA 0x00505622
unsigned char IndirectIsNormalizedEncoding(void **handle)
{
    unsigned char ok;
    ULong tag;
    ULong kind;
    ULong bom;

    ok = 0;
    tag = _IndirectGetEncoding(handle, 0, &kind, &bom);
    switch (kind) {
    case kKindAscii:
        ok = 1;
        break;
    case kKindMacText:
    case kKindText:
#if TARGET_OS_MAC
        ok = AsByte(tag == kTagMac);
#else
        ok = AsByte(tag == kTagWin || tag == kTagIso);
#endif
        break;
    case kKindUnicode:
        ok = AsByte(kind == kKindUnicode && bom == kBomUtf16Native);
        break;
    case kKindUnknown:
        break;
    }
    return ok;
}

/* 8-bit text recoded to the platform's own set, from `charset' or the detected one */
// FUNCTION: EVNOVA 0x005056a4
int32_t IndirectNormalizeEncoding(void **handle, const char *charset)
{
    CharEntry *table;
    CharsetInfo *info;
    ULong tag;
    ULong size;
    ULong i;
    unsigned char *p;
    unsigned char c;
    int32_t err;

    err = 0;
    table = 0;
    ASSERT(handle != 0);
    if (charset == 0 || *charset == 0) {
        tag = _IndirectGetEncoding(handle, 0, 0, 0);
        THROW_IF(tag == kTagUtf8 || tag == kTagUtf16 || tag == kTagUtf32, kATErrBadEncoding);
        THROW_IF(tag == kTagUnknown, kATErrBadEncoding);
        table = _EncodingLookupByType(tag);
    } else {
        if ((info = _EncodingLookupByName(charset)) != 0) {
            tag = info->tag;
            THROW_IF(tag == kTagUtf8 || tag == kTagUtf16 || tag == kTagUtf32, kATErrBadEncoding);
            THROW_IF(tag == kTagUnknown, kATErrBadEncoding);
            if (tag != 0)
                table = info->table;
        } else {
            THROW(kATErrBadEncoding);
        }
    }
    if (table != 0 && gTextMappingsValid == 0) {
        _EncodingPreflightMappings(0);
        ASSERT_STATE(gTextMappingsValid);
    }
#if TARGET_OS_MAC
    if (table != 0) {
        char *p = *handle;

        size = IndirectGetSize(handle);
        for (i = 0; i < size; i++, p++) {
            c = *p;
            *p = table[c].mac;
        }
    }
#else
    if (table != 0 && table != gTextMappingsIso) {
        p = *handle;
        size = IndirectGetSize(handle);
        for (i = 0; i < size; i++, p++) {
            c = *p;
            *p = table[c].win;
        }
    }
#endif
done:
    return err;
}

// FUNCTION: EVNOVA 0x00505786
unsigned char IndirectIsUnicode(void **handle, char *nameOut)
{
    const char *name;

    name = _IndirectGetUnicodeEncoding(handle, 0, 0);
    if (nameOut != 0)
        StringCopySafe(nameOut, name != 0 ? name : "", 256);
    return AsByte(name != 0);
}

/* UTF-16 in the platform's byte order */
// FUNCTION: EVNOVA 0x005057c7
unsigned char IndirectIsNormalizedUnicode(void **handle)
{
    const char *name;
    ULong bom;

    bom = 0;
    name = _IndirectGetUnicodeEncoding(handle, 0, &bom);
    return name && bom == kBomUtf16Native;
}

int32_t IndirectNormalizeUnicode(void **handle, const char *charset)
{
    int32_t err;
    ULong tag;
    ULong kind;
    ULong bom;
    CharsetInfo *info;
    CharEntry *table;
    ULong size;
    ULong count;
    ULong bytes;
    ULong i;
    unsigned char *src;
    unsigned char c;
    unsigned short *dst;
    unsigned short *half;
    ULong *word;
    void **out;

    err = 0;
    out = 0;
    count = 0;
    THROW_IF(IndirectGetLock(handle), kATErrBadState);
    if (charset == 0 || *charset == 0) {
        THROW_IF((tag = _IndirectGetEncoding(handle, 0, &kind, &bom)) == kTagUnknown, kATErrBadEncoding);
    } else {
        info = _EncodingLookupByName(charset);
        if (info != 0) {
            tag = info->tag;
            kind = info->kind;
            THROW_IF(tag == kTagUnknown, kATErrBadEncoding);
            if (kind == kKindUnicode)
                _IndirectGetUnicodeEncoding(handle, 0, &bom);
        } else {
            THROW(kATErrBadEncoding);
        }
    }
    if (gTextMappingsValid == 0)
        _EncodingPreflightMappings(0);
    size = IndirectGetSize(handle);
    if (kind != kKindUnicode) {
        table = _EncodingLookupByType(tag);
        if (table != 0 && tag == kKindMacText) { /* BUG: a tag tested against a kind, never true */
            char *p = *handle;

            for (i = 0; i < size; i++, p++) {
                c = *p;
                *p = table[c].mac;
            }
        } else if (table != 0 && kind == kKindText) {
            count = (size + 1) * 2;
            THROW_ERR(IndirectSetSize(handle, count));
            src = (unsigned char *)*handle + size;
            dst = (unsigned short *)((char *)*handle + count);
            for (i = 0; i < size; i++)
                *--dst = table[*--src].unicode;
            dst[-1] = kByteOrderMark;
        }
        goto done;
    }
    switch (bom) {
    case kBomUtf8:
        bytes = count_UTF8_to_UTF16(*handle, IndirectGetSize(handle)) + 2;
        THROW_IF((out = IndirectAllocate(bytes)) == 0, kATErrNoMemory);
        convert_UTF8_to_UTF16(*out, *handle, bytes, -1, 1);
        break;
    case kBomUtf16Big:
    case kBomUtf16Little:
        if (bom != kBomUtf16Native) {
            half = *handle;
            count = IndirectGetSize(handle) >> 1;
            for (i = 0; i < count; i++)
                half[i] = ATSwap16(half[i]);
        }
        break;
    case kBomUtf32Even:
    case kBomUtf32Odd:
        half = *handle;
        count = IndirectGetSize(handle) >> 1;
        for (i = 0; i < count; i++)
            half[i] = ATSwap16(half[i]);
        half = (unsigned short *)&bom;
        half[0] = ATSwap16(half[0]);
        half[1] = ATSwap16(half[1]);
    case kBomUtf32Little:
    case kBomUtf32Big:
        if (bom != kBomUtf32Big) {
            word = *handle;
            count = IndirectGetSize(handle) >> 2;
            for (i = 0; i < count; i++)
                word[i] = ATSwap32(word[i]);
        }
        bytes = count_UTF32_to_UTF16(*handle, IndirectGetSize(handle)) + 2;
        THROW_IF((out = IndirectAllocate(bytes)) == 0, kATErrNoMemory);
        convert_UTF32_to_UTF16(*out, *handle, bytes, -1, 1);
        break;
    default:
        THROW(kATErrBadEncoding);
    }
    if (out != 0) {
        THROW_ERR(IndirectSetSize(out, bytes - 2));
        THROW_ERR(IndirectReplace(handle, out));
    }
done:
    if (out != 0)
        IndirectDeallocate(out);
    return err;
}

int32_t IndirectInsertUnicodeTag(void **handle)
{
    int32_t err;
    unsigned short tag;

    err = 0;
    ASSERT_STATE(!IndirectGetLock(handle));
    ASSERT_STATE(IndirectGetSize(handle) % 2 == 0);
    if (IndirectGetSize(handle) >= 2) {
        MemoryCopy(&tag, *handle, 2);
        THROW_IF(tag == kByteOrderMark, kATErrBadState);
    }
    tag = kByteOrderMark;
    THROW_ERR(IndirectInsertData(handle, &tag, 2));
done:
    return err;
}

// FUNCTION: EVNOVA 0x005057fa
int32_t IndirectRemoveUnicodeTag(void **handle)
{
    const char *name;
    ULong size;
    int32_t err;

    err = 0;
    ASSERT_STATE(!IndirectGetLock(handle));
    ASSERT_STATE(IndirectGetSize(handle) >= 2);
    name = _IndirectGetUnicodeEncoding(handle, 0, 0);
    THROW_IF(name == 0, kATErrBadEncoding);
    THROW_IF(StringCompare(name, "UTF-16") != 0, kATErrBadEncoding);
    size = IndirectGetSize(handle);
    MemoryMove(*handle, (char *)*handle + 2, size - 2);
    size -= 2;
    THROW_ERR(IndirectSetSize(handle, size));
done:
    return err;
}

/* a MacRoman character's code point */
ULong Char8_2UnicodePoint(char c)
{
    int32_t err;
    ULong result;

    err = 0;
    result = 0;
    result = gTextMappingsMac[(unsigned char)c].unicode;
    return result;
}

/* the platform's own character for a code point, or the substitute */
#if TARGET_OS_MAC || NOVA_VER > 10006
// FUNCTION: EVNOVA 0x0050586e
char UnicodePoint2Char8(ULong code)
{
    char c;
    ULong i;
    int32_t err;
    ULong count;

    err = 0;
    c = gTextMappingSubstitute;
    if (code <= kAsciiMax) {
        c = code;
    } else {
        count = gUnicodeMappingCount;
        i = 0;
        while (i < count && gUnicodeMappings[i].unicode != code)
            i++;
        if (i < count)
            c = gUnicodeMappings[i].native;
    }
    return c;
}
#endif

/* an entity as its code point, 0 when unknown */
// FUNCTION: EVNOVA 0x005058af
ULong UnicodeLookupTag(const char *entity)
{
    char key[256];
    unsigned char *index;
    ULong code;
    int32_t err;
    const CharEntry *row;

    err = 0;
    index = 0;
    row = 0;
    code = 0;
    StringCopySafe(key, entity, sizeof(key));
    index = (unsigned char *)HashLookup(gTextMappingsHashRef, key, 0);
    if (index == 0 && key[1] >= 'A' && key[1] <= 'Z')
        index = (unsigned char *)HashLookup(gTextMappingsHashRef, String2Upper(key), 0);
    if (index == 0)
        index = (unsigned char *)HashLookup(gTextMappingsHashRef, String2Lower(key), 0);
    if (index != 0) {
        row = (const CharEntry *)gTextMappings + *index;
        code = row->unicode ? row->unicode : gTextMappingSubstitute;
    }
    return code;
}

unsigned short *UnicodeFormatVarg(unsigned short *out, ULong size, ULong count, const unsigned short *format,
                                  va_list args);
static void _UnicodeFormatNumber(unsigned short *buf, ULongLong value, ULong base, ULong flags, ULong width,
                                 ULong precision);
static unsigned short *_UnicodeFormatString(unsigned short *out, const unsigned short *src, ULong *size,
                                            ULong *count, ULong flags, ULong width, ULong precision);
static unsigned short *_UnicodeFormatCString(unsigned short *out, const unsigned char *src, ULong *size,
                                             ULong *count, ULong flags, ULong width, ULong precision);

// FUNCTION: EVNOVA 0x00505975
ULong UnicodeGetByteCount(const unsigned short *s)
{
    int32_t err;
    ULong result;

    err = 0;
    result = 0;
    result = unicode_bytecount(s);
    return result;
}

// FUNCTION: EVNOVA 0x00505988
ULong UnicodeGetCharCount(const unsigned short *s)
{
    int32_t err;
    ULong result;

    err = 0;
    result = 0;
    result = unicode_charcount(s);
    return result;
}

// FUNCTION: EVNOVA 0x0050599b
ULong UnicodeGetByteCountFromChars(const unsigned short *s, ULong index)
{
    int32_t err;
    ULong result;

    err = 0;
    result = 0;
    result = unicode_bytecount_limit(s, index);
    return result;
}

// FUNCTION: EVNOVA 0x005059b3
ULong UnicodeGetCharCountFromBytes(const unsigned short *s, ULong bytes)
{
    int32_t err;
    ULong result;

    err = 0;
    result = 0;
    result = unicode_charcount_limit(s, bytes);
    return result;
}

// FUNCTION: EVNOVA 0x005059cb
ULong UnicodeGetCharByIndex(const unsigned short *s, ULong index)
{
    ULong c;
    ULong n;
    int32_t err;

    err = 0;
    n = unicode_bytecount_limit(s, index) >> 1;
    U16_NEXT_UNSAFE(s, n, c);
    return c;
}

// FUNCTION: EVNOVA 0x00505a0a
unsigned short *UnicodeDuplicate(const unsigned short *s)
{
    unsigned short *copy;
    ULong bytes;
    int32_t err;

    err = 0;
    copy = 0;
    bytes = UnicodeGetByteCount(s) + sizeof(unsigned short);
    THROW_IF((copy = MemoryAllocate(bytes)) == 0, kATErrNoMemory);
    MemoryCopy(copy, s, bytes);
done:
    return copy;
}

// FUNCTION: EVNOVA 0x00505a4a
unsigned short *UnicodeCopy(unsigned short *dst, const unsigned short *src)
{
    int32_t err;

    err = 0;
    unicode_strcpy(dst, src);
    return dst;
}

/* keeps surrogate pairs whole */
// FUNCTION: EVNOVA 0x00505a63
unsigned short *UnicodeCopySafe(unsigned short *dst, const unsigned short *src,
                             ULong dstBytes, ULong maxChars)
{
    ULong bytes;
    ULong n;
    ULong i;
    ULong c;
    ULong o;

    i = 0;
    dstBytes -= dstBytes & 1;
    bytes = UnicodeGetByteCount(src);
    n = UnicodeGetCharCount(src);
    if (bytes + sizeof(unsigned short) < dstBytes && n < maxChars) {
        UnicodeCopy(dst, src);
    } else {
        dstBytes -= 2;
        if (maxChars > n)
            maxChars = n;
        i = o = 0;
        while (dstBytes != 0 && maxChars != 0) {
            U16_NEXT_UNSAFE(src, i, c);
            if (U16_LENGTH(c) * sizeof(unsigned short) > dstBytes)
                break;
            U16_APPEND_UNSAFE(dst, o, c);
            dstBytes -= U16_LENGTH(c) * sizeof(unsigned short);
            maxChars--;
        }
        dst[o] = 0;
    }
    return dst;
}

unsigned short *UnicodeAppendSafe(unsigned short *dst, const unsigned short *src, ULong size, ULong count)
{
    ULong bytes;
    ULong chars;

    size -= size & 1;
    bytes = UnicodeGetByteCount(dst);
    chars = UnicodeGetCharCount(dst);
    if (bytes < size && chars < count) {
        count -= chars;
        size -= bytes;
        UnicodeCopySafe((unsigned short *)((char *)dst + bytes), src, size, count);
    }
    return dst;
}

// FUNCTION: EVNOVA 0x00505b6f
int32_t UnicodeCompare(const unsigned short *a, const unsigned short *b)
{
    int32_t result;
    int32_t err;

    err = 0;
    result = unicode_strncmp(a, -1, b, -1);
    return result;
}

/* strncmp in characters */
// FUNCTION: EVNOVA 0x00505b88
int32_t UnicodeCompareSafe(const unsigned short *a, const unsigned short *b, ULong max)
{
    ULong lenA;
    ULong lenB;
    int32_t result;
    int32_t err;

    err = 0;
    lenA = UnicodeGetCharCount(a);
    lenB = UnicodeGetCharCount(b);
    if (lenA > max)
        lenA = max;
    if (lenB > max)
        lenB = max;
    result = unicode_strncmp(a, lenA, b, lenB);
    return result;
}

/* strtok on one delimiter, its state in *next */
unsigned short *UnicodeTokenize(unsigned short *s, ULong delim, unsigned short **next)
{
    static unsigned short blank[] = { 0 };
    unsigned short set[256];
    unsigned short *rest;
    ULong n;

    if (*next != 0)
        s = *next;
    *next = blank;
    if (*s == 0)
        return 0;
    n = 0;
    U16_APPEND_UNSAFE(set, n, delim);
    set[n] = 0;
    rest = s;
    if (unicode_strtok_r(s, set, &rest) != 0)
        *next = rest;
    return s;
}

/* strpbrk */
// FUNCTION: EVNOVA 0x00505bc9
unsigned short *UnicodeFindDelimiter(const unsigned short *s, const unsigned short *set)
{
    unsigned short *found;
    int32_t err;

    err = 0;
    found = unicode_strpbrk(s, set);
    return found;
}

// FUNCTION: EVNOVA 0x00505bdd
const unsigned short *UnicodeAdvance(const unsigned short *s, ULong *code)
{
    ULong c;
    ULong n;
    int32_t err;

    err = 0;
    n = 0;
    U16_NEXT_UNSAFE(s, n, c);
    if (code != 0)
        *code = c;
    return s + n;
}

/* false at the NUL */
// FUNCTION: EVNOVA 0x00505c1e
unsigned char UnicodeAdvancePtr(const unsigned short **cursor, ULong *code)
{
    ULong c;
    ULong n;
    const unsigned short *s;
    int32_t err;

    err = 0;
    n = 0;
    s = *cursor;
    U16_NEXT_UNSAFE(s, n, c);
    *cursor += n;
    if (code != 0)
        *code = c;
    return AsByte(c != 0);
}

// FUNCTION: EVNOVA 0x00505c6d
const unsigned short *UnicodeAdvanceCount(const unsigned short *s, ULong count)
{
    ULong c;
    ULong i;
    int32_t err;

    err = 0;
    i = 0;
    while (count != 0) {
        U16_GET_UNSAFE(s, i, c);
        if (c == 0)
            break;
        i += U16_LENGTH(c);
        count--;
    }
    return s + i;
}

unsigned short *UnicodeFormat(unsigned short *out, const unsigned short *format, ...)
{
    va_list args;

    va_start(args, format);
    return UnicodeFormatVarg(out, -1, -1, format, args);
}

unsigned short *UnicodeFormatSafe(unsigned short *out, ULong size, ULong count, const unsigned short *format,
                                  ...)
{
    unsigned short *result;
    va_list args;

    va_start(args, format);
    result = UnicodeFormatVarg(out, size, count, format, args);
    va_end(args);
    return result;
}

/* StringFormatVarg on UTF-16 text: size in bytes, count in characters */
unsigned short *UnicodeFormatVarg(unsigned short *out, ULong size, ULong count, const unsigned short *format,
                                  va_list args)
{
    unsigned short buf[256];
    unsigned char text[256];
    const unsigned short *fmt;
    ULong f;
    ULong o;
    ULong c;
    ULong i;
    ULong k;
    ULong flags;
    ULong lengthMod;
    ULong width;
    ULong precision;
    long long sval;
    ULongLong uval;
    const unsigned short *w;
    const unsigned char *p;
    const unsigned char *s;
    ULong code;

    fmt = format;
    f = 0;
    o = 0;
    size -= size & 1;
    size -= 2;
    while (size != 0 && count != 0) {
        U16_GET_UNSAFE(fmt, f, c);
        if (c == 0)
            break;
        if (c != '%') {
            if (size <= U16_LENGTH(c) * sizeof(unsigned short))
                break;
            U16_APPEND_UNSAFE(out, o, c);
            f += U16_LENGTH(c);
            size -= U16_LENGTH(c) * sizeof(unsigned short);
            count--;
            continue;
        }
        i = 1;
        U16_GET_UNSAFE(fmt, f + i, c);
        if (c == '%') {
            if (size <= U16_LENGTH(c) * sizeof(unsigned short))
                break;
            U16_APPEND_UNSAFE(out, o, c);
            f += 2;
            size -= U16_LENGTH(c) * sizeof(unsigned short);
            count--;
            continue;
        }

        MemoryClear(buf, sizeof(buf));
        flags = lengthMod = 0;
        width = precision = -1;
        do {
            k = i;
            U16_GET_UNSAFE(fmt, f + i, c);
            switch (c) {
            case '0':
                flags |= kFlagZero;
                i += U16_LENGTH(c);
                break;
            case '-':
                flags |= kFlagLeft;
                i += U16_LENGTH(c);
                break;
            case '+':
                flags |= kFlagPlus;
                i += U16_LENGTH(c);
                break;
            case ' ':
                flags |= kFlagSpace;
                i += U16_LENGTH(c);
                break;
            case '#':
                flags |= kFlagPascal;
                i += U16_LENGTH(c);
                break;
            }
        } while (k != i);

        U16_GET_UNSAFE(fmt, f + i, c);
        if (c == '*') {
            width = va_arg(args, ULong);
            i++;
        } else if (unicode_isdigit(c)) {
            width = 0;
            do {
                width = width * 10 + unicode_char2digit(c);
                i += U16_LENGTH(c);
                U16_GET_UNSAFE(fmt, f + i, c);
            } while (unicode_isdigit(c));
        }
        U16_GET_UNSAFE(fmt, f + i, c);
        if (c == '.') {
            i++;
            U16_GET_UNSAFE(fmt, f + i, c);
            if (c == '*') {
                precision = va_arg(args, ULong);
                i++;
            } else if (unicode_isdigit(c)) {
                precision = 0;
                do {
                    precision = precision * 10 + unicode_char2digit(c);
                    i += U16_LENGTH(c);
                    U16_GET_UNSAFE(fmt, f + i, c);
                } while (unicode_isdigit(c));
            }
        }

        U16_GET_UNSAFE(fmt, f + i, c);
        switch (c) {
        case 'h':
            lengthMod = 'h';
            i++;
            break;
        case 'q':
            lengthMod = 'q';
            i++;
            break;
        case 'L':
            lengthMod = 'q';
            i++;
            break;
        case 'l':
            lengthMod = 'l';
            k = i + 1;
            U16_GET_UNSAFE(fmt, f + k, c);
            if (c == 'l') {
                i++;
                lengthMod = 'q';
            }
            i += U16_LENGTH(c);
            break;
        }

        U16_GET_UNSAFE(fmt, f + i, c);
        switch (c) {
        case 'c': /* BUG: size and count stay as they were */
            code = va_arg(args, ULong);
            if (lengthMod == 'l') {
                U16_APPEND_UNSAFE(out, o, code);
            } else {
                U16_APPEND_UNSAFE(out, o, Char8_2UnicodePoint(code));
            }
            f += i + U16_LENGTH(c);
            continue;

        case 'd':
        case 'i':
            if (lengthMod == 'h')
                sval = va_arg(args, int);
            else if (lengthMod == 'l')
                sval = va_arg(args, int);
            else if (lengthMod == 'q')
                sval = va_arg(args, long long);
            else
                sval = va_arg(args, int);
            if (sval < 0 ? 1 : 0) {
                UnicodeCopy(buf, L"-");
                sval = -sval;
            } else if ((sval ? 1 : 0) && (flags & kFlagPlus) != 0) {
                UnicodeCopy(buf, L"+");
            }
            uval = sval;
            _UnicodeFormatNumber(buf, uval, 10, flags, width, precision == -1 ? 1 : precision);
            o = _UnicodeFormatString(out + o, buf, &size, &count, flags, -1, -1) - out;
            f += i + U16_LENGTH(c);
            continue;

        case 'p':
            o = _UnicodeFormatString(out + o, L"0x", &size, &count, kFlagLeft, 2, -1) - out;
            uval = (ULong)va_arg(args, void *);
            precision = width = 8;
            _UnicodeFormatNumber(buf, uval, 16, flags, width, precision == -1 ? 1 : precision);
            o = _UnicodeFormatString(out + o, buf, &size, &count, flags, -1, -1) - out;
            f += i + U16_LENGTH(c);
            continue;

        case 'u':
        case 'o':
        case 'x':
        case 'X':
            if (lengthMod == 'h')
                uval = va_arg(args, ULong);
            else if (lengthMod == 'l')
                uval = va_arg(args, ULong);
            else if (lengthMod == 'q')
                uval = va_arg(args, ULongLong);
            else
                uval = va_arg(args, ULong);
            if (c == 'u') {
                if ((uval ? 1 : 0) && (flags & kFlagPlus) != 0)
                    UnicodeCopy(buf, L"+");
                _UnicodeFormatNumber(buf, uval, 10, flags, width, precision == -1 ? 1 : precision);
            } else if (c == 'o') {
                _UnicodeFormatNumber(buf, uval, 8, flags, width, precision == -1 ? 1 : precision);
            } else {
                _UnicodeFormatNumber(buf, uval, 16, flags, width, precision == -1 ? 1 : precision);
            }
            o = _UnicodeFormatString(out + o, buf, &size, &count, flags, -1, -1) - out;
            f += i + U16_LENGTH(c);
            continue;

        case 's':
            if (lengthMod == 'l') {
                w = va_arg(args, const unsigned short *);
                if (w == 0)
                    w = L"<NULL>";
                o = _UnicodeFormatString(out + o, w, &size, &count, flags, width, precision) - out;
            } else if ((flags & kFlagPascal) != 0) {
                p = va_arg(args, const unsigned char *);
                if (p == 0)
                    p = (const unsigned char *)"\006<NULL>";
                P2CStringCopy((char *)text, p);
                o = _UnicodeFormatCString(out + o, text, &size, &count, flags, width, precision) - out;
            } else {
                s = va_arg(args, const unsigned char *);
                if (s == 0)
                    s = (const unsigned char *)"<NULL>";
                o = _UnicodeFormatCString(out + o, s, &size, &count, flags, width, precision) - out;
            }
            f += i + U16_LENGTH(c);
            continue;

        case 'n':
            *va_arg(args, int32_t *) = o;
            f += i + U16_LENGTH(c);
            continue;

        default:
            do {
                U16_NEXT_UNSAFE(fmt, f, c);
                U16_APPEND_UNSAFE(out, o, c);
                i -= U16_LENGTH(c);
                size -= U16_LENGTH(c) * sizeof(unsigned short);
                count--;
            } while (i != 0 && size != 0 && count != 0);
            continue;
        }
    }
    out[o] = 0;
    return out;
}

static void _UnicodeFormatNumber(unsigned short *buf, ULongLong value, ULong base, ULong flags, ULong width,
                                 ULong precision)
{
    ULong o;
    ULong n;
    ULong i;
    ULong c;
    ULongLong v;
    ULongLong digits;

    o = 0;
    while (1) {
        U16_GET_UNSAFE(buf, o, c);
        if (c == 0)
            break;
        U16_FWD_1_UNSAFE(buf, o);
    }
    n = 1;
    v = value;
    while ((long long)(v - base) >= 0) {
        n++;
        v /= base;
    }
    if (n < precision)
        n = precision;
    if (width == -1)
        width = n;
    else if (n > width)
        width = n;
    if (precision == 0 && !(value ? 1 : 0) && (flags & kFlagSpace) != 0) {
        buf[o++] = ' ';
        buf[o] = 0;
        return;
    }
    digits = 0;
    for (i = 0; i < n; i++, width--) {
        v = value % base;
        value /= base;
        digits = digits * base + v;
    }
    while (width != 0) {
        c = unicode_digit2char(value, 10);
        U16_APPEND_UNSAFE(buf, o, c);
        width--;
    }
    for (i = 0; i < n; i++) {
        v = digits % base;
        digits /= base;
        c = unicode_digit2char(v, base);
        U16_APPEND_UNSAFE(buf, o, c);
    }
    buf[o] = 0;
}

static unsigned short *_UnicodeFormatString(unsigned short *out, const unsigned short *src, ULong *size,
                                            ULong *count, ULong flags, ULong width, ULong precision)
{
    ULong limit;
    ULong o;
    ULong i;
    ULong j;
    ULong c;

    o = 0;
    i = 0;
    j = 0;
    if (width == -1)
        width = UnicodeGetCharCount(src);
    if (width > *count)
        width = *count;
    if (precision > width)
        precision = width;
    if ((flags & kFlagLeft) != 0) {
        U16_GET_UNSAFE(src, i, c);
        while (precision != 0 && c != 0 && *size >= U16_LENGTH(c) * sizeof(unsigned short)) {
            U16_FWD_1_UNSAFE(src, i);
            U16_APPEND_UNSAFE(out, o, c);
            *size -= U16_LENGTH(c) * sizeof(unsigned short);
            (*count)--;
            precision--;
            width -= width ? 1 : 0;
            U16_GET_UNSAFE(src, i, c);
        }
        width = precision > width ? precision : width;
        c = ' ';
        while (width-- && *size >= U16_LENGTH(c) * sizeof(unsigned short)) {
            U16_APPEND_UNSAFE(out, o, c);
            *size -= U16_LENGTH(c) * sizeof(unsigned short);
            (*count)--;
        }
    } else {
        limit = precision;
        for (precision = 0; precision < limit; precision++) {
            U16_NEXT_UNSAFE(src, j, c);
            if (c == 0)
                break;
        }
        c = ' ';
        while (width-- > precision && *size >= U16_LENGTH(c) * sizeof(unsigned short)) {
            U16_APPEND_UNSAFE(out, o, c);
            *size -= U16_LENGTH(c) * sizeof(unsigned short);
            (*count)--;
        }
        U16_GET_UNSAFE(src, i, c);
        while (precision-- && *size >= U16_LENGTH(c) * sizeof(unsigned short)) {
            U16_FWD_1_UNSAFE(src, i);
            U16_APPEND_UNSAFE(out, o, c);
            *size -= U16_LENGTH(c) * sizeof(unsigned short);
            (*count)--;
            U16_GET_UNSAFE(src, i, c);
        }
    }
    return out + o;
}

static unsigned short *_UnicodeFormatCString(unsigned short *out, const unsigned char *src, ULong *size,
                                             ULong *count, ULong flags, ULong width, ULong precision)
{
    ULong limit;
    ULong o;
    ULong c;

    o = 0;
    if (width == -1)
        width = StringGetLength((const char *)src);
    if (width > *count)
        width = *count;
    if (precision > width)
        precision = width;
    if ((flags & kFlagLeft) != 0) {
        /* BUG: src stays, the first character comes twice and the last is lost */
        c = Char8_2UnicodePoint(*src);
        while (precision != 0 && c != 0 && *size >= U16_LENGTH(c) * sizeof(unsigned short)) {
            U16_APPEND_UNSAFE(out, o, c);
            *size -= U16_LENGTH(c) * sizeof(unsigned short);
            (*count)--;
            precision--;
            width -= width ? 1 : 0;
            c = Char8_2UnicodePoint(*src);
            src++;
        }
        width = precision > width ? precision : width;
        c = ' ';
        while (width-- && *size >= U16_LENGTH(c) * sizeof(unsigned short)) {
            U16_APPEND_UNSAFE(out, o, c);
            *size -= U16_LENGTH(c) * sizeof(unsigned short);
            (*count)--;
        }
    } else {
        limit = precision;
        precision = 0;
        while (precision < limit && src[precision])
            precision++;
        c = ' ';
        while (width-- > precision && *size >= U16_LENGTH(c) * sizeof(unsigned short)) {
            U16_APPEND_UNSAFE(out, o, c);
            *size -= U16_LENGTH(c) * sizeof(unsigned short);
            (*count)--;
        }
        c = Char8_2UnicodePoint(*src);
        src++;
        while (precision-- && *size >= U16_LENGTH(c) * sizeof(unsigned short)) {
            U16_APPEND_UNSAFE(out, o, c);
            *size -= U16_LENGTH(c) * sizeof(unsigned short);
            (*count)--;
            c = Char8_2UnicodePoint(*src);
            src++;
        }
    }
    return out + o;
}

// FUNCTION: EVNOVA 0x00505ce5
unsigned short *UTF32_2UStringCopySafe(unsigned short *dst, const ULong *src, ULong dstBytes,
                             int32_t maxChars)
{
    int32_t err;

    err = 0;
    dstBytes -= dstBytes % sizeof(unsigned short);
    convert_UTF32_to_UTF16(dst, src, dstBytes, maxChars, 1);
    return dst;
}

/* UTF-16 to the platform's own set */
// FUNCTION: EVNOVA 0x00505d11
char *U2CStringCopySafe(char *dst, const unsigned short *src, ULong dstBytes, ULong maxChars)
{
    int32_t err;
    char substitute;
    char *p;
    ULong c;
    ULong j;
    ULong count;
    ULong i;
    char b;

    err = 0;
    substitute = gTextMappingSubstitute;
    p = dst;
    dstBytes--;
    i = 0;
    count = gUnicodeMappingCount;
    while (dstBytes != 0 && maxChars != 0) { /* BUG: src has no end test: maxChars must be right */
        b = substitute;
        U16_NEXT_UNSAFE(src, i, c);
        if (c <= kAsciiMax) {
            b = c;
        } else {
            j = 0;
            while (j < count && gUnicodeMappings[j].unicode != c)
                j++;
            if (j < count)
                b = gUnicodeMappings[j].native;
        }
        *p = b;
        dstBytes--;
        maxChars--;
        p++;
    }
    *p = 0;
    return dst;
}

ULong C2UStringByteCount(const char *s)
{
    return StringGetLength(s) << 1;
}

/* the platform's own set to UTF-16 */
// FUNCTION: EVNOVA 0x00505dba
unsigned short *C2UStringCopySafe(unsigned short *dst, const char *src, ULong dstBytes, ULong maxChars)
{
    int32_t err;
    CharEntry *table;
    unsigned short *p;
    ULong c;

    err = 0;
    table = 0;
    p = dst;
    dstBytes -= dstBytes & 1;
#if TARGET_OS_MAC
    table = gTextMappingsMac;
#else
    table = gTextMappingsWin;
#endif
    dstBytes -= 2;
    while (dstBytes != 0 && maxChars != 0 && (c = *(const unsigned char *)src) != 0) {
        *p = table[c].unicode;
        dstBytes -= 2;
        maxChars--;
        src++;
        p++;
    }
    *p = 0;
    return dst;
}

unsigned short *C2UStringAppendSafe(unsigned short *dst, const char *src, ULong size, ULong count)
{
    ULong bytes;
    ULong chars;

    size -= size & 1;
    bytes = UnicodeGetByteCount(dst);
    chars = UnicodeGetCharCount(dst);
    if (bytes < size && chars < count) {
        count -= chars;
        size -= bytes;
        C2UStringCopySafe((unsigned short *)((char *)dst + bytes), src, size, count);
    }
    return dst;
}

/* a C string as UTF-16 text that stays valid: from a table of all such literals or, when that takes no
   more, in one of eight buffers in turn */
const unsigned short *C2UStringLiteral(const char *s)
{
    static struct HashTable *gImplicitHashRef = 0;
    static unsigned short gImplicitEmpty[1] = { 0 };
    static unsigned short gImplicitBuffer[8][256];
    static ULong gImplicitIndex = 0;
    int32_t err;
    unsigned short *result;
    ULong length;
    unsigned short text[256];

    err = 0;
    result = 0;
    ASSERT_STATE_TEXT(!SystemCheckCallback(), "Unsafe operation from interrupt time");
    for (length = 0; s[length] != 0; length++)
        ;
    if (length == 0)
        result = gImplicitEmpty;
    else {
        if (gImplicitHashRef == 0)
            TRACE_IF((gImplicitHashRef = HashCreate(kLiteralTableFlags)) == 0, kATErrNoMemory);
        else
            result = HashLookupBinary(gImplicitHashRef, s, length + 1, 0, 0);
        if (result == 0) {
            for (length = 0; length < 256 && (text[length] = s[length]) != 0; length++)
                ;
            if (gImplicitHashRef != 0) {
                TRACE_ERR(HashInsertBinary(gImplicitHashRef, s, length + 1, text, (length + 1) * 2));
                if (err == 0)
                    result = HashLookupBinary(gImplicitHashRef, s, length + 1, 0, 0);
            }
            if (result == 0) {
                result = UnicodeCopy(gImplicitBuffer[gImplicitIndex], text);
                if (++gImplicitIndex == 8)
                    gImplicitIndex = 0;
            }
        }
    }
    return result;
}

void **IndirectAllocateU2C(void **handle)
{
    ULong count;
    ULong size;
    void **out;

    count = UnicodeGetCharCountFromBytes(*handle, IndirectGetSize(handle));
    size = count + 1;
    if ((out = IndirectAllocate(size)) != 0) {
        U2CStringCopySafe(*out, *handle, size, count);
        IndirectSetSize(out, size - 1);
    }
    return out;
}

void **IndirectAllocateC2U(void **handle, unsigned char tag)
{
    ULong count;
    ULong size;
    void **out;

    count = IndirectGetSize(handle);
    size = (count + 1) * 2;
    if ((out = IndirectAllocate(size)) != 0) {
        C2UStringCopySafe(*out, *handle, size, count);
        if (IndirectSetSize(out, size - 2) == 0 && tag)
            IndirectInsertUnicodeTag(out);
    }
    return out;
}

// FUNCTION: EVNOVA 0x00505e16
unsigned short *Unicode2UpperCopySafe(unsigned short *dst, const unsigned short *src,
                             ULong dstBytes, ULong maxChars)
{
    ULong n;
    ULong i;
    ULong o;
    ULong c;
    int32_t err;

    err = 0;
    dstBytes -= dstBytes & 1;
    dstBytes -= 2;
    n = UnicodeGetCharCount(src);
    if (maxChars > n)
        maxChars = n;
    i = o = 0;
    while (dstBytes != 0 && maxChars != 0) {
        U16_NEXT_UNSAFE(src, i, c);
        c = unicode_toupper(c);
        if (U16_LENGTH(c) * sizeof(unsigned short) > dstBytes)
            break;
        U16_APPEND_UNSAFE(dst, o, c);
        dstBytes -= U16_LENGTH(c) * sizeof(unsigned short);
        maxChars--;
    }
    dst[o] = 0;
    return dst;
}

#if TARGET_API_MAC_CARBON
CFStringRef CFStringCreateFromUnicode(const unsigned short *s, ULong count)
{
    ULong chars;

    chars = UnicodeGetCharCount(s);
    if (count > chars)
        count = chars;
    return CFStringCreateWithCharacters(0, s, count);
}

CFStringRef CFStringCreateFromIndirect(void **handle)
{
    unsigned char locked;
    const char *encoding;
    CFStringRef string;
    int32_t err;

    err = 0;
    locked = IndirectSetLock(handle, 1);
    encoding = _IndirectGetUnicodeEncoding(handle, 0, 0);
    if (encoding != 0) {
        ASSERT_STATE(StringCompare(encoding, "UTF-16") == 0);
        ASSERT_STATE(IndirectGetSize(handle) >= 2);
        string = CFStringCreateWithBytes(0, (UInt8 *)*handle + 2, IndirectGetSize(handle) - 2,
                                         kCFStringEncodingUnicode, 1);
    } else {
        string = CFStringCreateWithBytes(0, *handle, IndirectGetSize(handle), sIndirectEncoding, 0);
    }
    if (!locked)
        IndirectSetLock(handle, 0);
    return string;
}
#endif
