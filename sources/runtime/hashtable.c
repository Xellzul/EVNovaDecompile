// COMPILE: -opt level=2,intrinsics,space -enum min -align 8 -Cpp_exceptions off
// COMPILER: mwccsym2 2.4.7 build 335 + MSL 2001
// COMPILE-WHY: AmbrosiaTools' line
/* AmbrosiaTools' hash table: keys and values in the order of their insertion, read from and written as
   KEY=VALUE text */

#include <stddef.h>
#include "burgerplat.h"
#include "burgertypes.h"
#include "burger.h"
#include "ambrosia.h"
#include "macport.h"
#include "athashtbl.h"
#include "utf16.h"

#define EntryOf(value) ((HashEntry *)((value) - ((HashEntry *)0)->data))

#define kUpperFoldDelta (-0x20) /* lower case to upper */
#define kHashWrapShift  29

#define kSmallBuckets   23
#define kLargeBuckets   997
#define kValueTag       '='
#define kEscapeMark     '%'

#define kFoldOrLoose      (kKeyFold | kLooseSyntax)
#define HashIsWide(flags) ((flags) & kKindUTF16)

/* a character's classes; 0x40, on some punctuation marks, is unused */
#define kClassDollar    0x01
#define kClassWord      0x02 /* letters, digits, _ */
#define kClassBlank     0x04L
#define kClassSeparator 0x08L
#define kClassPunct     0x10L
#define kClassEscape    0x20L
#define kClassQuoted    (kClassBlank | kClassPunct)

/* HashLoad's states */
#define kParseSkip              0
#define kParseKey               1
#define kParseAfterKey          2
#define kParseSeparator         3
#define kParseAfterSeparator    4
#define kParseValue             5
#define kParseQuoted            6

static unsigned char gHashKeyClasses[256] = {                /* 0x00578450 */
    0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x24, 0x24, 0x30, 0x30, 0x24, 0x30, 0x30,
    0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30,
    0x14, 0x18, 0x30, 0x10, 0x11, 0x30, 0x30, 0x30, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10,
    0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x18, 0x10, 0x18, 0x18, 0x18, 0x10,
    0x10, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02,
#if NOVA_VER <= 10008
    0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x10, 0x10, 0x10, 0x10, 0x02,
    0x10, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02,
    0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x10, 0x10, 0x10, 0x18, 0x30,
#else
    0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x50, 0x50, 0x50, 0x50, 0x02,
    0x50, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02,
    0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x50, 0x50, 0x50, 0x18, 0x30,
#endif
    0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30,
    0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30,
    0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30,
    0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30,
    0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30,
    0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30,
    0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30,
    0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30,
};

#if NOVA_VER <= 10008
#line 137
static ULong _Hash(const char *key)
{
    int32_t err;
    ULong h;
    unsigned char c;

    err = 0;
    ASSERT(key != 0);
    h = 0;
    while ((c = *(unsigned char *)key) != 0) {
        h = (h << 2) ^ (h >> kHashWrapShift) ^ c;
        key++;
    }
    return h;
}

#line 157
static ULong _HashUpper(const char *key)
{
    int32_t err;
    ULong h;
    unsigned char c;

    err = 0;
    ASSERT(key != 0);
    h = 0;
    while ((c = *(unsigned char *)key) != 0) {
        if (c >= kFoldLow && c >= kFoldHigh) /* BUG: folds 'z' and above alone */
            c += kUpperFoldDelta;
        h = (h << 2) ^ (h >> kHashWrapShift) ^ c;
        key++;
    }
    return h;
}

static unsigned char _Match(const char *a, const char *b)
{
    return StringCompare(a, b) == 0;
}

#line 186
static unsigned char _MatchUpper(const char *a, const char *b)
{
    int32_t err;
    unsigned char c;

    err = 0;
    ASSERT(a != 0);
    ASSERT(b != 0);
    while ((c = *(unsigned char *)b) != 0) {
        if (c >= kFoldLow && c >= kFoldHigh) /* BUG: as in _HashUpper */
            c += kUpperFoldDelta;
        if (*a != c)
            return 0;
        a++;
        b++;
    }
    return 1; /* BUG: also when b is only the beginning of a */
}
#else

// FUNCTION: EVNOVA 0x004f9c86
static ULong _Hash(const void *key, ULong len)
{
    unsigned char *p;
    ULong h;
    unsigned char c;
    int32_t err;

    err = 0;
    p = (unsigned char *)key;
    ASSERT(p != 0);
    h = 0;
    while ((c = *p) != 0) {
        h = (h << 2) ^ (h >> kHashWrapShift) ^ c;
        p++;
    }
    return h;
}


// FUNCTION: EVNOVA 0x004f9cad
static ULong _HashUpper(const void *key, ULong len)
{
    unsigned char *p;
    ULong h;
    unsigned char c;
    int32_t err;

    err = 0;
    p = (unsigned char *)key;
    ASSERT(p != 0);
    h = 0;
    while ((c = *p) != 0) {
        if (c >= kFoldLow && c <= kFoldHigh)
            c += kUpperFoldDelta;
        h = (h << 2) ^ (h >> kHashWrapShift) ^ c;
        p++;
    }
    return h;
}


// FUNCTION: EVNOVA 0x004f9ce1
static unsigned char _Match(const void *a, ULong lenA, const void *b, ULong lenB)
{
    return StringCompare(a, b) == 0;
}


// FUNCTION: EVNOVA 0x004f9cf9
static unsigned char _MatchUpper(const void *a, ULong lenA, const void *b, ULong lenB)
{
    int32_t err;
    unsigned char *s1;
    unsigned char *s2;
    unsigned char c;

    err = 0;
    s1 = (unsigned char *)a;
    s2 = (unsigned char *)b;
    ASSERT(s1 != 0);
    ASSERT(s2 != 0);
    while ((c = *s2) != 0) {
        if (c >= kFoldLow && c <= kFoldHigh)
            c += kUpperFoldDelta;
        if (*s1 != c)
            return 0;
        s1++;
        s2++;
    }
    return 1; /* BUG: also when b is only the beginning of a */
}
#endif

#if NOVA_VER > 10008 /* 1.0.8 has text keys alone */

// FUNCTION: EVNOVA 0x004f9d23
static ULong _HashUnicode(const void *key, ULong len)
{
    const unsigned short *p;
    ULong h;
    ULong i;
    ULong c;
    int32_t err;

    err = 0;
    p = key;
    h = i = 0;
    c = 1;
    while (c != 0) {
        U16_NEXT_UNSAFE(p, i, c);
        if (c != 0)
            h = (c ^ (h << 2)) ^ (h >> kHashWrapShift);
    }
    return h;
}


// FUNCTION: EVNOVA 0x004f9d76
static ULong _HashUpperUnicode(const void *key, ULong len)
{
    const unsigned short *p;
    ULong h;
    ULong i;
    ULong c;
    int32_t err;

    err = 0;
    p = key;
    h = i = 0;
    c = 1;
    while (c != 0) {
        U16_NEXT_UNSAFE(p, i, c);
        if (c != 0)
            h = (unicode_toupper(c) ^ (h << 2)) ^ (h >> kHashWrapShift);
    }
    return h;
}


// FUNCTION: EVNOVA 0x004f9dd4
static unsigned char _MatchUnicode(const void *a, ULong lenA, const void *b, ULong lenB)
{
    return UnicodeCompare(a, b) == 0;
}


// FUNCTION: EVNOVA 0x004f9dec
static unsigned char _MatchUpperUnicode(const void *a, ULong lenA, const void *b, ULong lenB)
{
    const unsigned short *s1;
    const unsigned short *s2;
    ULong i;
    ULong j;
    ULong ca;
    ULong cb;
    int32_t err;

    err = 0;
    s1 = a;
    s2 = b;
    i = j = 0;
    ca = 1;
    while (ca != 0) {
        U16_NEXT_UNSAFE(s1, i, ca);
        U16_NEXT_UNSAFE(s2, j, cb);
        if (ca != unicode_toupper(cb))
            return 0;
    }
    return 1;
}


// FUNCTION: EVNOVA 0x004f9e77
static ULong _HashBinary(const void *key, ULong len)
{
    const unsigned char *s;
    ULong count;
    ULong h;
    int32_t err;

    err = 0;
    s = key;
    count = len;
    ASSERT(s != 0);
    h = 0;
    while (count != 0) {
        h = (h << 2) ^ (h >> kHashWrapShift) ^ *s;
        count--;
        s++;
    }
    return h;
}


// FUNCTION: EVNOVA 0x004f9ea1
static unsigned char _MatchBinary(const void *a, ULong lenA, const void *b, ULong lenB)
{
    int32_t err;
    const unsigned char *s1;
    const unsigned char *s2;
    ULong n;

    err = 0;
    s1 = a;
    s2 = b;
    n = lenA;
    ASSERT(s1 != 0);
    ASSERT(s2 != 0);
    ASSERT(n != 0);
    if (lenA == lenB) {
        while (n != 0 && *s1 == *s2) {
            n--;
            s1++;
            s2++;
        }
    }
    return AsByte(n == 0);
}
#endif

static HashTable *gHashList; /* 0x008676b8 */

/* in place, with %XX */
// FUNCTION: EVNOVA 0x004f9ed5
int32_t _HashDataEncode(void *ref)
{
    static char hex[] = kHexDigits;
    unsigned char **h;
    int32_t err;
    unsigned char leading;
    char escaped[16];
    ULong i;
    ULong length;
    ULong c;

    err = 0;
    h = ref;
    leading = 1;
    length = IndirectGetSize(ref);
    for (i = 0; i < length; i++) {
        if ((gHashKeyClasses[c = (*h)[i]] & kClassEscape) == 0)
            continue;
        if (leading != 0 && i + 1 == length && c == kEscapeMark)
            continue;
        if (c < '0' || c > '9')
            leading = 0;
        escaped[0] = kEscapeMark;
        escaped[1] = hex[(c >> 4) & 0xf];
        escaped[2] = hex[c & 0xf];
        c = 3;
        THROW_ERR(IndirectSetSize(ref, length += c - 1));
        MemoryMove(*h + i + c, *h + i + 1, length - i - c);
        MemoryCopy(*h + i, escaped, c);
        i += c - 1;
    }
done:
    return err;
}

/* %00 becomes a space */
// FUNCTION: EVNOVA 0x004f9fb9
#line 245
int32_t _HashDataDecode(void *ref)
{
    char **h;
    int32_t err;
    ULong i;
    ULong d;
    ULong c;
    ULong length;

    err = 0;
    h = ref;
    ASSERT(ref != 0);
    length = IndirectGetSize(ref);
    for (i = 0; i + 2 < length; i++) {
        if ((*h)[i] != kEscapeMark)
            continue;
        d = (*h)[i + 1];
        if (d >= '0' && d <= '9')
            c = (d - '0') * 16;
        else if (d >= 'a' && d <= 'f')
            c = (d - 'a' + 10) * 16;
        else if (d >= 'A' && d <= 'F')
            c = (d - 'A' + 10) * 16;
        else
            continue;
        d = (*h)[i + 2];
        if (d >= '0' && d <= '9')
            c += d - '0';
        else if (d >= 'a' && d <= 'f')
            c += d - 'a' + 10;
        else if (d >= 'A' && d <= 'F')
            c += d - 'A' + 10;
        else
            continue;
        d = 3;
        (*h)[i] = c != 0 ? c : ' ';
        MemoryMove(*h + i + 1, *h + i + d, length - i - d);
#line 281
        THROW_ERR(IndirectSetSize(ref, length -= d - 1));
    }
done:
    return err;
}

#if NOVA_VER > 10008

/* escapes a UTF-16 text, or undoes it, by way of UTF-8 */
// FUNCTION: EVNOVA 0x004fa0ad
int32_t _HashDataUnicode(void **h, unsigned char escape)
{
    int32_t err;
    void **narrow;
    ULong length;

    err = 0;
    narrow = 0;
    length = count_UTF16_to_UTF8(*h, IndirectGetSize(h));
    THROW_IF((narrow = IndirectAllocate(length)) == 0, kATErrNoMemory);
    convert_UTF16_to_UTF8(*narrow, *h, length, -1, 0);
    if (escape != 0) {
        THROW_ERR(_HashDataEncode(narrow));
    } else
        THROW_ERR(_HashDataDecode(narrow));
    length = count_UTF8_to_UTF16(*narrow, IndirectGetSize(narrow));
    THROW_ERR(IndirectSetSize(h, length));
    convert_UTF8_to_UTF16(*h, *narrow, length, -1, 0);
done:
    return err; /* BUG: narrow is never freed */
}
#endif

AT_FUNC unsigned char HashIsValidRef(void *ref);

// FUNCTION: EVNOVA 0x004fa149
#line 290
AT_FUNC HashTable *HashCreate(ULong flags)
{
    int32_t err;
    HashTable *t;
    ULong n;

    err = 0;
    t = 0;
    n = 0;
    ASSERT_STATE(gPlatformOpen);
    ASSERT_STATE_TEXT(!SystemCheckCallback(),
                      "Unsafe operation from interrupt time");
    if ((flags & kLooseSyntax) != 0)
        flags |= kKeyFold;
    n = (flags & kLargeTable) != 0 ? kLargeBuckets : kSmallBuckets;
#if NOVA_VER <= 10008
#line 311
    THROW_IF((t = MemoryAllocate((n - 1) * sizeof(HashEntry *) + sizeof(HashTable))) == 0, kATErrNoMemory);
    MemoryClear(t, (n - 1) * sizeof(HashEntry *) + sizeof(HashTable));
#else
    THROW_IF((t = MemoryAllocateClear((n - 1) * sizeof(HashEntry *) + sizeof(HashTable))) == 0,
             kATErrNoMemory);
#endif
    t->next = gHashList;
    gHashList = t;
    t->nBuckets = n;
    t->flags = flags;
#if NOVA_VER <= 10008
    if ((flags & kKeyFold) != 0) {
#else
    if ((flags & kKindBinary) != 0 && (flags & kFoldOrLoose) == 0) {
        t->hash = _HashBinary;
        t->compare = _MatchBinary;
    } else if (HashIsWide(flags) != 0) {
        if ((flags & kKeyFold) != 0) {
            t->hash = _HashUpperUnicode;
            t->compare = _MatchUpperUnicode;
        } else {
            t->hash = _HashUnicode;
            t->compare = _MatchUnicode;
        }
    } else if ((flags & kKeyFold) != 0) {
#endif
        t->hash = _HashUpper;
        t->compare = _MatchUpper;
    } else {
        t->hash = _Hash;
        t->compare = _Match;
    }
    if ((flags & kLooseSyntax) != 0)
        t->keyClass = kClassDollar | kClassWord;
    else
        t->keyClass = kClassWord;
done:
    if (err != 0 && t != 0) {
        HashDispose(t);
        t = 0;
    }
    return t;
}

// FUNCTION: EVNOVA 0x004fa250
#line 346
AT_FUNC HashTable *HashInitialize(ULong flags, const char *text)
{
    void **copy;
    HashTable *t;
    int32_t err;

    err = 0;
    copy = 0;
    t = 0;
    ASSERT(text != 0);


    ASSERT_STATE(gPlatformOpen);
    ASSERT_STATE_TEXT(!SystemCheckCallback(),
                      "Unsafe operation from interrupt time");
    ASSERT_STATE_TEXT(!HashIsValidRef((HashTable *)text),
                      "Invalid operation on unpacked hash table");
#if NOVA_VER > 10008
    THROW_IF(HashIsWide(flags) != 0, kATErrBadState);
#endif
    if ((flags & kLooseSyntax) != 0)
        flags |= kKeyFold;

    THROW_IF((copy = IndirectInitialize(text, StringGetLength(text))) == 0, kATErrNoMemory);

    THROW_IF((t = HashLoad(flags, copy)) == 0, kATErrNoMemory);
done:
    if (copy != 0)
        IndirectDeallocate(copy);
    return t;
}

#if NOVA_VER > 10008

// FUNCTION: EVNOVA 0x004fa2cd
HashTable *HashInitializeUnicode(ULong flags, const unsigned short *text)
{
    void **copy;
    HashTable *t;
    int32_t err;

    err = 0;
    copy = 0;
    t = 0;
    ASSERT_STATE_TEXT(!SystemCheckCallback(),
                      "Unsafe operation from interrupt time");
    ASSERT_STATE_TEXT(!HashIsValidRef((HashTable *)text),
                      "Invalid operation on unpacked hash table");
    THROW_IF((flags & kKindBinary) != 0, kATErrBadState);
    if ((flags & kLooseSyntax) != 0)
        flags |= kKeyFold;
    flags |= kKindUTF16;
    THROW_IF((copy = IndirectInitialize(text, UnicodeGetByteCount(text))) == 0, kATErrNoMemory);
    THROW_IF((t = HashLoad(flags, copy)) == 0, kATErrNoMemory);
done:
    if (copy != 0)
        IndirectDeallocate(copy);
    return t;
}
#endif

#if NOVA_VER <= 10008
/* from KEY=VALUE pairs: a value may be quoted, its percent escapes are undone; an unexpected character reads
   as a space */
#line 378
AT_FUNC HashTable *HashLoad(ULong flags, void **text)
{
    int32_t err;
    HashTable *t;
    ULong keyStart;
    HashTable *table;
    ULong keyLen;
    ULong sep;
    ULong valueStart;
    ULong valueLen;
    ULong pos;
    ULong length;
    ULong c;
    ULong keyClass;
    void **value;
    unsigned char *data;
    ULong state;
    unsigned char wasLocked;
    unsigned char bad;
    char message[256];

    err = 0;
    t = 0;
    table = 0;
    keyClass = 0;
    value = 0;
    data = 0;
    wasLocked = 0;
    bad = 0;
    ASSERT(text != 0);
#line 411
    THROW_IF((t = HashCreate(flags)) == 0, kATErrNoMemory);
    table = t;
    wasLocked = IndirectSetLock(text, 1);
    length = IndirectGetSize(text);
    data = *text;
    keyClass = table->keyClass;
    keyStart = keyLen = valueStart = valueLen = 0;
    pos = 0;
    state = kParseSkip;
    sep = 0;

    for (; pos <= length; pos++) {
        c = pos < length ? data[pos] : 0;
    dispatch:
        switch (state) {
        case kParseSkip:
            if (c == 0 || (gHashKeyClasses[c] & kClassBlank) != 0)
                break;
            if ((gHashKeyClasses[c] & keyClass) != 0) {
                keyStart = pos;
                state = kParseKey;
                break;
            }
            bad = 1;
            break;

        case kParseKey:
            if ((gHashKeyClasses[c] & keyClass) != 0)
                break;
            keyLen = pos - keyStart;
            if (c == 0)
                break;
            if (c == '=' || ((flags & kLooseSyntax) != 0 && (gHashKeyClasses[c] & kClassSeparator) != 0)) {
                state = kParseSeparator;
                sep = c;
                break;
            }
            if ((gHashKeyClasses[c] & kClassBlank) != 0) {
                state = kParseAfterKey;
                sep = 0;
                break;
            }
            bad = 1;
            break;

        case kParseAfterKey:
            if ((gHashKeyClasses[c] & kClassBlank) != 0)
                break;
            if (c == '=' || ((flags & kLooseSyntax) != 0 && (gHashKeyClasses[c] & kClassSeparator) != 0)) {
                state = kParseSeparator;
                sep = c;
                break;
            }
            if (c == 0 || (gHashKeyClasses[c] & keyClass) != 0) {
                err = _HashInsertAppend(t, (char *)data + keyStart, keyLen, 0, 0, sep, 0);
                if (err == kATErrDuplicate) {
#line 472
                    TRACE_MSG(StringFormatSafe(message, sizeof(message), "Ignoring duplicate '%s' key", (char *)data + keyStart));
                    err = 0;
                }
                THROW_ERR(err);
                keyLen = valueLen = 0;
                keyStart = pos;
                state = kParseKey;
                break;
            }
            bad = 1;
            break;

        case kParseSeparator:
            if (c == '=')
                break;
            if ((gHashKeyClasses[c] & kClassSeparator) != 0) {
                bad = 1;
                break;
            }
            if ((gHashKeyClasses[c] & kClassBlank) != 0) {
                state = kParseAfterSeparator;
                break;
            }
            valueStart = pos;
            state = (c == '"' || c == '\'') || c == '`' ? kParseQuoted : kParseValue;
            break;

        case kParseAfterSeparator:
            if (c == 0 || (gHashKeyClasses[c] & kClassBlank) != 0)
                break;
            valueStart = pos;
            state = (c == '"' || c == '\'') || c == '`' ? kParseQuoted : kParseValue;
            break;

        case kParseValue:
        case kParseQuoted:
            if (state == kParseValue && c != 0 && (gHashKeyClasses[c] & kClassBlank) == 0)
                break;
            if (state == kParseQuoted && c != 0 && c != data[valueStart])
                break;
            valueLen = pos - valueStart;
            if (state == kParseQuoted) {
                valueStart++;
                valueLen--;
            }
            if (value == 0) {
#line 526
                THROW_IF((value = IndirectAllocate(0)) == 0, kATErrNoMemory);
            }
#line 527
            THROW_ERR(IndirectSetSize(value, valueLen));
            MemoryCopy(*value, data + valueStart, valueLen);
            THROW_ERR(_HashDataDecode(value));
            IndirectSetLock(value, 1);
            err = _HashInsertAppend(t, (char *)data + keyStart, keyLen, *value, IndirectGetSize(value), sep,
                                    0);
            if (err == kATErrDuplicate) {
#line 538
                TRACE_MSG(StringFormatSafe(message, sizeof(message), "Ignoring duplicate '%s' key", (char *)data + keyStart));
                err = 0;
            }
            IndirectSetLock(value, 0);
            THROW_ERR(err);


            THROW_ERR(IndirectSetSize(value, 0));
            keyLen = valueLen = 0;
            state = kParseSkip;
            break;
        }

        if (bad != 0) {
#line 555
            TRACE_MSG(StringFormatSafe(message, sizeof(message),
                                       c <= ' ' || c >= kAsciiMax ? "Unexpected character 0x%2.2lX at offset %ld"
                                       : "Unexpected character '%c' at offset %ld", c, pos));
            bad = 0;
            if (c != ' ') {
                c = ' ';
                goto dispatch;
            }
        }
    }

    if (c == 0 && keyLen != 0) {
        err = _HashInsertAppend(t, (char *)data + keyStart, keyLen, 0, 0, sep, 0);
        if (err == kATErrDuplicate) {


            TRACE_MSG(StringFormatSafe(message, sizeof(message), "Ignoring duplicate '%s' key", (char *)data + keyStart));
            err = 0;
        }
        THROW_ERR(err);
    }

done:
    if (value != 0)
        IndirectDeallocate(value);
    if (wasLocked == 0)
        IndirectSetLock(text, 0);
    if (err != 0 && t != 0) {
        HashDispose(t);
        t = 0;
    }
    return t;
}
#else
#define CHAR_IN(wide, c, mask) \
    ((wide) ? ((c) <= kAsciiMax && (gHashKeyClasses[c] & (mask)) != 0) \
                 : (gHashKeyClasses[c] & (mask)))
#define KEY_CHAR(wide, c, keyClass) \
    ((wide) ? ((c) > kAsciiMax || (gHashKeyClasses[c] & (keyClass)) != 0) \
                 : (gHashKeyClasses[c] & (keyClass)))
#define SEPARATOR(wide, c, flags) \
    ((wide) ? ((flags) ? ((c) <= kAsciiMax && (gHashKeyClasses[c] & kClassSeparator) != 0) \
                                 : (c) == '=') \
                 : ((flags) ? (gHashKeyClasses[c] & kClassSeparator) : (c) == '='))
#define IS_CHAR(wide, c, k) ((wide) ? (c) == (k) : (c) == (k))
#define QUOTE_CHAR(wide, c) \
    ((wide) ? (((c) == '"' || (c) == '\'') || (c) == '`') \
                 : (((c) == '"' || (c) == '\'') || (c) == '`'))


/* from KEY=VALUE pairs: a value may be quoted, its percent escapes are undone; an unexpected character reads
   as a space */
// FUNCTION: EVNOVA 0x004fa351
AT_FUNC HashTable *HashLoad(ULong flags, void **text)
{
    char message[256];
    ULong valueLen;
    void *t;
    ULong keyStart;
    ULong keyLen;
    ULong sep;
    ULong valueStart;
    int32_t err;
    ULong pos;
    ULong length;
    ULong quote;
    ULong state;
    ULong c;
    ULong keyClass;
    void **value;
    char *data;
    unsigned char wasLocked;
    unsigned char bad;
    HashTable *table;

    err = 0;
    t = 0;
    table = 0;
    keyClass = 0;
    value = 0;
    data = 0;
    wasLocked = 0;
    bad = 0;
    ASSERT(text != 0);
    THROW_IF((t = HashCreate(flags)) == 0, kATErrNoMemory);
    table = t;
    wasLocked = IndirectSetLock(text, 1);
    if (HashIsWide(flags))
        length = UnicodeGetCharCountFromBytes(*text, IndirectGetSize(text));
    else
        length = IndirectGetSize(text);
    data = *text;
    keyClass = table->keyClass;
    keyStart = keyLen = valueStart = valueLen = 0;
    pos = 0;
    state = kParseSkip;
    sep = 0;

    for (; pos <= length; pos += HashIsWide(flags) ? U16_LENGTH(c) : 1) {
        if (HashIsWide(flags))
            c = pos < length ? UnicodeGetCharByIndex((const unsigned short *)data, pos) : 0;
        else
            c = pos < length ? (unsigned char)data[pos] : 0;
    dispatch:
        switch (state) {
        case kParseSkip:
            if (c == 0 || CHAR_IN(HashIsWide(flags), c, kClassBlank))
                break;
            if (KEY_CHAR(HashIsWide(flags), c, keyClass)) {
                keyStart = pos;
                state = kParseKey;
                break;
            }
            bad = 1;
            break;

        case kParseKey:
            if (KEY_CHAR(HashIsWide(flags), c, keyClass))
                break;
            keyLen = pos - keyStart;
            if (c == 0)
                break;
            if (SEPARATOR(HashIsWide(flags), c, flags & kLooseSyntax)) {
                state = kParseSeparator;
                sep = c;
                break;
            }
            if (CHAR_IN(HashIsWide(flags), c, kClassBlank)) {
                state = kParseAfterKey;
                sep = 0;
                break;
            }
            bad = 1;
            break;

        case kParseAfterKey:
            if (CHAR_IN(HashIsWide(flags), c, kClassBlank))
                break;
            if (SEPARATOR(HashIsWide(flags), c, flags & kLooseSyntax)) {
                state = kParseSeparator;
                sep = c;
                break;
            }
            if (c == 0 || KEY_CHAR(HashIsWide(flags), c, keyClass)) {
                if (HashIsWide(flags)) {
                    err = _HashInsertAppend(t, data + keyStart * 2, keyLen,
                                            0, 0, sep, 0, flags & kKindMask);
                    if (err == kATErrDuplicate)
                        err = 0;
                } else {
                    err = _HashInsertAppend(t, data + keyStart, keyLen, 0, 0, sep, 0,
                                            flags & kKindMask);
                    if (err == kATErrDuplicate)
                        err = 0;
                }
                THROW_ERR(err);
                keyLen = valueLen = 0;
                keyStart = pos;
                state = kParseKey;
                break;
            }
            bad = 1;
            break;

        case kParseSeparator:
            if (IS_CHAR(HashIsWide(flags), c, '='))
                break;
            if (CHAR_IN(HashIsWide(flags), c, kClassSeparator)) {
                bad = 1;
                break;
            }
            if (CHAR_IN(HashIsWide(flags), c, kClassBlank)) {
                state = kParseAfterSeparator;
                break;
            }
            valueStart = pos;
            quote = c;
            state = QUOTE_CHAR(HashIsWide(flags), c) ? kParseQuoted : kParseValue;
            break;

        case kParseAfterSeparator:
            if (c == 0 || CHAR_IN(HashIsWide(flags), c, kClassBlank))
                break;
            valueStart = pos;
            quote = c;
            state = QUOTE_CHAR(HashIsWide(flags), c) ? kParseQuoted : kParseValue;
            break;

        case kParseValue:
        case kParseQuoted:
            if (state == kParseValue && c != 0 && !CHAR_IN(HashIsWide(flags), c, kClassBlank))
                break;
            if (state == kParseQuoted && c != 0 && c != quote)
                break;
            valueLen = pos - valueStart;
            if (HashIsWide(flags)) {
                if (state == kParseQuoted) {
                    valueStart += U16_LENGTH(c);
                    valueLen -= U16_LENGTH(c);
                }
                if (value == 0) {
                    THROW_IF((value = IndirectAllocate(0)) == 0, kATErrNoMemory);
                }
                THROW_ERR(IndirectSetSize(value, valueLen * 2));
                /* BUG: the value's character index is used as a byte offset */
                MemoryCopy(*value, data + valueStart, valueLen * 2);
                THROW_ERR(_HashDataUnicode(value, 0));
                IndirectSetLock(value, 1);
                err = _HashInsertAppend(t, data + keyStart * 2, keyLen, *value, IndirectGetSize(value),
                                        sep, 0, flags & kKindMask);
                if (err == kATErrDuplicate)
                    err = 0;
                IndirectSetLock(value, 0);
                THROW_ERR(err);
            } else {
                if (state == kParseQuoted) {
                    valueStart++;
                    valueLen--;
                }
                if (value == 0) {
                    THROW_IF((value = IndirectAllocate(0)) == 0, kATErrNoMemory);
                }
                THROW_ERR(IndirectSetSize(value, valueLen));
                MemoryCopy(*value, data + valueStart, valueLen);
                THROW_ERR(_HashDataDecode(value));
                IndirectSetLock(value, 1);
                err = _HashInsertAppend(t, data + keyStart, keyLen, *value, IndirectGetSize(value),
                                        sep, 0, flags & kKindMask);
                if (err == kATErrDuplicate)
                    err = 0;
                IndirectSetLock(value, 0);
                THROW_ERR(err);
            }
            THROW_ERR(IndirectSetSize(value, 0));
            keyLen = valueLen = 0;
            state = kParseSkip;
            break;
        }

        if (bad != 0) {
            StringFormatSafe(message, sizeof(message),
                             c >= kAsciiMax ? "Unexpected character 0x%lX at offset %ld"
                             : (c <= ' ' || c >= kAsciiMax) ? "Unexpected character 0x%2.2lX at offset %ld"
                             : "Unexpected character '%c' at offset %ld", c, pos);
            TRACE_MSG(message);
            bad = 0;
            if (HashIsWide(flags) && c != ' ') {
                c = ' ';
                goto dispatch;
            }
            if (c != ' ') {
                c = ' ';
                goto dispatch;
            }
        }
    }

    if (c == 0 && keyLen != 0) {
        if (HashIsWide(flags)) {
            err = _HashInsertAppend(t, data + keyStart * 2, keyLen, 0, 0, sep, 0,
                                    flags & kKindMask);
            if (err == kATErrDuplicate)
                err = 0;
        } else {
            err = _HashInsertAppend(t, data + keyStart, keyLen, 0, 0, sep, 0,
                                    flags & kKindMask);
            if (err == kATErrDuplicate)
                err = 0;
        }
        THROW_ERR(err);
    }

done:
    if (value != 0)
        IndirectDeallocate(value);
    if (wasLocked == 0)
        IndirectSetLock(text, 0);
    if (err != 0 && t != 0) {
        HashDispose(t);
        t = 0;
    }
    return t;
}
#endif

#if NOVA_VER <= 10008
#line 590 /* stand-in: the number is ours, 1.0.0 strips it */
void **HashSave(void *ref)
#else

/* a value stands bare, "quoted", 'quoted' or percent-escaped; a key with characters outside the table's
   class is left out */
// FUNCTION: EVNOVA 0x004faccc
void **_HashSaveText(void *ref)
#endif
{
    HashTable *t;
    int32_t err;
    char *key;
    char *value;
    HashEntry *e;
    void **text;
    void **escaped;
    ULong keyClass;
    ULong index;
    ULong length;
    ULong n;
#if NOVA_VER <= 10008
    unsigned char first;
#endif

    t = ref;
    err = 0;
    text = 0;
    escaped = 0;
#if NOVA_VER <= 10008
    first = 1;
#endif
    keyClass = 0;
    THROW_IF((text = IndirectAllocate(0)) == 0, kATErrNoMemory);
    keyClass = t->keyClass;
    for (index = 0; HashIndex(ref, index, &key, &value) != 0; index++) {
#if NOVA_VER > 10008
        e = EntryOf(value);
#endif
        for (n = 0; key[n] != 0 && (gHashKeyClasses[(unsigned char)key[n]] & keyClass) != 0; n++)
            ;
        if (n == 0 || key[n] != 0)
            continue;
        THROW_ERR(IndirectAppendData(text, key, n));
#if NOVA_VER <= 10008
        e = EntryOf(value);
#endif
        if (e->tag != 0 && e->tag != kValueTag) {
            THROW_ERR(IndirectAppendData(text, &e->tag, 1));
        } else if (value[0] == 0) {
            THROW_ERR(IndirectAppendData(text, " ", 1));
            continue;
        }

        for (n = 0; n < (length = e->valueLen)
                    && (gHashKeyClasses[(unsigned char)value[n]] & kClassQuoted) == 0; n++)
            ;
        if (n != 0 && n == length) {
            THROW_ERR(IndirectAppendData(text, "=", 1));
            THROW_ERR(IndirectAppendData(text, value, n));
            THROW_ERR(IndirectAppendData(text, " ", 1));
            continue;
        }

        for (n = 0; n < length && value[n] >= '0' && value[n] <= '9'; n++)
            ;
        if (value[n] == kEscapeMark && n + 1 == length) {
            THROW_ERR(IndirectAppendData(text, "=", 1));
            n++;
            THROW_ERR(IndirectAppendData(text, value, n));
            THROW_ERR(IndirectAppendData(text, " ", 1));
            continue;
        }

        for (n = 0; n < length && value[n] != '"'
                    && (value[n] == '\'' || (gHashKeyClasses[(unsigned char)value[n]] & kClassEscape) == 0);
             n++)
            ;
        if (n == length) {
            THROW_ERR(IndirectAppendData(text, "=\"", 2));
            THROW_ERR(IndirectAppendData(text, value, n));
            THROW_ERR(IndirectAppendData(text, "\" ", 2));
            continue;
        }

        for (n = 0; n < length && value[n] != '\''
                    && (value[n] == '"' || (gHashKeyClasses[(unsigned char)value[n]] & kClassEscape) == 0);
             n++)
            ;
        if (n == length) {
            THROW_ERR(IndirectAppendData(text, "='", 2));
            THROW_ERR(IndirectAppendData(text, value, n));
            THROW_ERR(IndirectAppendData(text, "' ", 2));
            continue;
        }

        if (escaped == 0)
            THROW_IF((escaped = IndirectAllocate(0)) == 0, kATErrNoMemory);
        THROW_ERR(IndirectSetSize(escaped, e->valueLen));
        MemoryCopy(*escaped, value, e->valueLen);
        THROW_ERR(_HashDataEncode(escaped));
        THROW_ERR(IndirectAppendData(text, "=\"", 2));
        THROW_ERR(IndirectAppend(text, escaped));
        THROW_ERR(IndirectAppendData(text, "\" ", 2));
    }
done:
    if (escaped != 0)
        IndirectDeallocate(escaped);
    if (err != 0 && text != 0) {
        IndirectDeallocate(text);
        text = 0;
    }
    return text;
}

#if NOVA_VER > 10008
// FUNCTION: EVNOVA 0x004fb01d
void **_HashSaveUnicode(void *ref)
{
    HashTable *t;
    char *key;
    char *value;
    unsigned short tagText[256];
    HashEntry *e;
    void **text;
    void **escaped;
    ULong keyClass;
    ULong index;
    ULong flags;
    ULong keyLen;
    ULong length;
    ULong n;
    ULong c;
    int32_t err;

    t = ref;
    err = 0;
    text = 0;
    escaped = 0;
    keyClass = 0;
    THROW_IF((text = IndirectAllocate(0)) == 0, kATErrNoMemory);
    keyClass = t->keyClass;
    flags = t->flags;
    /* BUG: runs while HashIndexUnicode finds NO entry: a filled table writes nothing */
    for (index = 0; HashIndexUnicode(ref, index, &key, &value) == 0; index++) {
        e = EntryOf(value);
        n = 0;
        while ((n << 1) < (keyLen = e->keyLen)) {
            U16_NEXT_UNSAFE((unsigned short *)key, n, c);
            if (c == 0)
                break;
            /* BUG: tests the class of the next character's low byte */
            if (c < kAsciiMax &&
                (gHashKeyClasses[(unsigned char)((unsigned short *)key)[n]] & keyClass) == 0)
                break;
        }
        if (n == 0 || c != 0)
            continue;
        THROW_ERR(IndirectAppendData(text, key, keyLen));
        if (e->tag != 0 && e->tag != kValueTag) {
            C2UStringCopySafe(tagText, &e->tag, sizeof(tagText), 1);
            THROW_ERR(IndirectAppendData(text, tagText, UnicodeGetByteCount(tagText)));
        } else if (((unsigned short *)value)[0] == 0) {
            THROW_ERR(IndirectAppendData(text, L" ", sizeof(wchar_t)));
            continue;
        }

        n = 0;
        while ((n << 1) < (length = e->valueLen)) {
            U16_NEXT_UNSAFE((unsigned short *)value, n, c);
            if ((HashIsWide(flags) != 0 ? (c >= kAsciiMax || (gHashKeyClasses[c] & kClassQuoted) != 0)
                                           : (gHashKeyClasses[c] & kClassQuoted)) != 0)
                break;
        }
        if (n != 0 && length == (n << 1)) {
            THROW_ERR(IndirectAppendData(text, L"=", sizeof(wchar_t)));
            THROW_ERR(IndirectAppendData(text, value, e->valueLen));
            THROW_ERR(IndirectAppendData(text, L" ", sizeof(wchar_t)));
            continue;
        }

        n = 0;
        while ((n << 1) < length) {
            U16_NEXT_UNSAFE((unsigned short *)value, n, c);
            if (c < '0' || c > '9')
                break;
        }
        /* BUG: length counts bytes, n + 1 characters */
        if (n != 0 && c == kEscapeMark && length == n + U16_LENGTH(c)) {
            THROW_ERR(IndirectAppendData(text, L"=", sizeof(wchar_t)));
            THROW_ERR(IndirectAppendData(text, value, e->valueLen));
            THROW_ERR(IndirectAppendData(text, L" ", sizeof(wchar_t)));
            continue;
        }

        n = 0;
        while ((n << 1) < length) {
            U16_NEXT_UNSAFE((unsigned short *)value, n, c);
            if (c == '"' || c >= kAsciiMax)
                break;
            if (c != '\'' && (gHashKeyClasses[c] & kClassEscape) != 0)
                break;
        }
        if (length == (n << 1)) {
            THROW_ERR(IndirectAppendData(text, L"=\"", 2 * sizeof(wchar_t)));
            THROW_ERR(IndirectAppendData(text, value, e->valueLen));
            THROW_ERR(IndirectAppendData(text, L"\" ", 2 * sizeof(wchar_t)));
            continue;
        }

        n = 0;
        while ((n << 1) < length) {
            U16_NEXT_UNSAFE((unsigned short *)value, n, c);
            if (c == '\'' || c >= kAsciiMax)
                break;
            if (c != '"' && (gHashKeyClasses[c] & kClassEscape) != 0)
                break;
        }
        if (n == length) { /* BUG: characters compared with bytes */
            THROW_ERR(IndirectAppendData(text, L"='", 2 * sizeof(wchar_t)));
            THROW_ERR(IndirectAppendData(text, value, e->valueLen));
            THROW_ERR(IndirectAppendData(text, L"' ", 2 * sizeof(wchar_t)));
            continue;
        }

        if (escaped == 0) {
            THROW_IF((escaped = IndirectAllocate(0)) == 0, kATErrNoMemory);
        }
        THROW_ERR(IndirectSetSize(escaped, e->valueLen));
        MemoryCopy(*escaped, value, e->valueLen);
        THROW_ERR(_HashDataUnicode(escaped, 1));
        THROW_ERR(IndirectAppendData(text, L"=\"", 2 * sizeof(wchar_t)));
        THROW_ERR(IndirectAppend(text, escaped));
        THROW_ERR(IndirectAppendData(text, L"\" ", 2 * sizeof(wchar_t)));
    }
done:
    if (escaped != 0)
        IndirectDeallocate(escaped);
    if (err != 0 && text != 0) {
        IndirectDeallocate(text);
        text = 0;
    }
    return text;
}

// FUNCTION: EVNOVA 0x004fb509
void **HashSave(void *ref)
{
    HashTable *t;

    t = ref;
    if (t != 0 && HashIsWide(t->flags) != 0)
        return _HashSaveUnicode(ref);
    return _HashSaveText(ref);
}
#endif

// FUNCTION: EVNOVA 0x004fb52d
HashTable *HashClone(void *ref)
{
    HashTable *from;
    int32_t err;
    HashTable *t;
    HashEntry *e;

    from = ref;
    err = 0;
    t = 0;
    e = 0;
    ASSERT(from != 0);
    ASSERT_STATE(gPlatformOpen);
    ASSERT_STATE_TEXT(!SystemCheckCallback(),
                      "Unsafe operation from interrupt time");
    ASSERT_STATE_TEXT(HashIsValidRef(ref),
                      "Invalid operation on packed hash table");
#if NOVA_VER <= 10008
    THROW_IF((t = MemoryAllocate((from->nBuckets - 1) * sizeof(HashEntry *) + sizeof(HashTable))) == 0,
             kATErrNoMemory);
    MemoryClear(t, (from->nBuckets - 1) * sizeof(HashEntry *) + sizeof(HashTable));
#else
    THROW_IF((t = MemoryAllocateClear((from->nBuckets - 1) * sizeof(HashEntry *) + sizeof(HashTable))) == 0,
             kATErrNoMemory);
#endif
    t->next = gHashList;
    gHashList = t;
    t->nBuckets = from->nBuckets;
    t->flags = from->flags;
    t->hash = from->hash;
    t->compare = from->compare;
    t->keyClass = from->keyClass;
    for (e = from->first; e != 0; e = e->next) {
#if NOVA_VER <= 10008
        THROW_ERR(_HashInsertAppend(t, e->key, e->keyLen, e->data, e->valueLen, e->tag, 0));
#else
        err = _HashInsertAppend(t, e->key, e->keyLen, e->data, e->valueLen, e->tag, 0,
                                from->flags & kKindMask);
        THROW_ERR(err);
#endif
    }
done:
    if (err != 0 && t != 0) {
        HashDispose(t);
        t = 0;
    }
    return t;
}

// FUNCTION: EVNOVA 0x004fb5e6
#line 748
AT_FUNC void HashDispose(void *ref)
{
    HashTable *t;
    int32_t err;
    HashTable **link;
    HashEntry *e;
    HashEntry *n;
    ULong i;
#ifdef AT_DEBUG
    ULong j;
#endif

    t = ref;
    err = 0;
    ASSERT(t != 0);


    ASSERT_STATE(gPlatformOpen);
    ASSERT_STATE_TEXT(!SystemCheckCallback(),
                      "Unsafe operation from interrupt time");
    ASSERT_STATE_TEXT(HashIsValidRef(ref),
                      "Invalid operation on packed hash table");
    for (link = &gHashList; *link != 0 && *link != t; link = &(*link)->next)
        ;
    if (*link != 0) {
        *link = t->next;
        for (i = 0; i < t->nBuckets; i++) {
            for (e = t->bucket[i]; e != 0; e = n) {
                n = e->chain;
                MemoryDeallocate(e);
            }
        }
#ifdef AT_DEBUG
        for (j = 0; j < sizeof(HashTable); )
            ((unsigned char *)t)[j++] = 0xff;
#endif
        MemoryDeallocate(t);
    }
}


// FUNCTION: EVNOVA 0x004fb644
unsigned char HashIsEmpty(void *ref)
{
    HashTable *t;
    int32_t err;

    t = ref;
    err = 0;
    ASSERT_STATE_TEXT(!SystemCheckCallback(),
                      "Unsafe operation from interrupt time");
    ASSERT_STATE_TEXT(HashIsValidRef(ref),
                      "Invalid operation on packed hash table");
    if (t->first != 0)
        return 0;
    return 1;
}

// FUNCTION: EVNOVA 0x004fb669
#line 861
AT_FUNC unsigned char HashIsValidRef(void *ref)
{
    HashTable *t;
    int32_t err;
    HashTable *p;

    t = ref;
    err = 0;
    ASSERT(t != 0);


    ASSERT_STATE(gPlatformOpen);
    ASSERT_STATE_TEXT(!SystemCheckCallback(),
                      "Unsafe operation from interrupt time");
    for (p = gHashList; p != 0 && p != t; p = p->next)
        ;
    return AsByte(p != 0);
}

#if NOVA_VER > 10008

// FUNCTION: EVNOVA 0x004fb694
ULong HashGetFlags(void *ref)
{
    HashTable *t;
    int32_t err;

    t = ref;
    err = 0;
    ASSERT_STATE_TEXT(!SystemCheckCallback(),
                      "Unsafe operation from interrupt time");
    return t->flags;
}


// FUNCTION: EVNOVA 0x004fb6a9
int32_t _HashInsertAppend(void *ref, const void *key, ULong keyLen,
                          const void *value, ULong valueLen, unsigned char tag,
                          unsigned char front, ULong kind)
{
    HashTable *t;
    ULong charSize;
    int32_t err;
    HashEntry **link;
    HashEntry *e;
    ULong i;
    ULong keyClass;
    ULong h;

    t = ref;
    err = 0;
    e = 0;
    keyClass = 0;
    charSize = kind && kind != kKindBinary ? sizeof(unsigned short) : sizeof(char);
    ASSERT(t != 0);
    ASSERT(key != 0);
    ASSERT(value != 0 || valueLen == 0);
    ASSERT(tag == 0 || (gHashKeyClasses[tag] & kClassSeparator) != 0);
    ASSERT(tag != 0 || valueLen == 0);
    ASSERT_STATE(gPlatformOpen);
    ASSERT_STATE_TEXT(!SystemCheckCallback(),
                      "Unsafe operation from interrupt time");
    ASSERT_STATE_TEXT(HashIsValidRef(ref),
                      "Invalid operation on packed hash table");

    if ((t->flags & kKindMask) == kKindBinary &&
        (kind & kKindMask) != kKindBinary) {
        if ((kind & kKindMask) == 0) {
            kind = kKindBinary;
            if (keyLen == -1) {
                keyLen = StringGetLength(key);
            }
            if (valueLen == -1) {
                valueLen = StringGetLength(value);
            }
        } else if ((kind & kKindMask) == kKindUTF16) {
            kind = kKindBinary;
            if (keyLen == -1)
                keyLen = UnicodeGetByteCount(key);
            if (valueLen == -1)
                valueLen = UnicodeGetByteCount(value);
        }
    }
    ASSERT((kind & (kind - 1)) == 0);
    ASSERT(kind == (t->flags & kKindMask));

    if (front != 0) {
        t->cursor = 0;
        t->cursorIndex = 0;
    }

    if ((t->flags & kKindMask) == 0) {
        keyClass = t->keyClass;
        for (i = 0; i < keyLen && ((const char *)key)[i] != 0 &&
                    (gHashKeyClasses[((const unsigned char *)key)[i]] & keyClass) != 0; i++)
            ;
        ASSERT_STATE_TEXT(i >= keyLen, "Invalid key string");
        THROW_IF_TEXT(i < keyLen, kATErrBadState, "Invalid key string");
    }

    THROW_IF((e = MemoryAllocate(sizeof(HashEntry) - 1 + (valueLen + charSize + 3) / 4 * 4
                                 + (keyLen + charSize))) == 0, kATErrNoMemory);
    MemoryClear(e, sizeof(HashEntry));
    e->key = e->data + (valueLen + charSize + 3) / 4 * 4;
    MemoryCopy(e->data, value, valueLen);
    e->valueLen = valueLen;
    for (i = charSize; i--; e->data[valueLen + i] = 0)
        ;

    if ((kind & kKindMask) == kKindUTF16) {
        if ((t->flags & kKeyFold) != 0)
            Unicode2UpperCopySafe((unsigned short *)e->key, key, keyLen + charSize, -1);
        else
            MemoryCopy(e->key, key, keyLen);
    } else {
        if ((t->flags & kKeyFold) != 0)
            String2UpperCopySafe(e->key, key, keyLen + 1);
        else
            MemoryCopy(e->key, key, keyLen);
    }
    e->keyLen = keyLen;
    for (i = charSize; i--; e->key[keyLen + i] = 0)
        ;
    e->tag = tag;

    h = t->hash(e->key, e->keyLen) % t->nBuckets;
    if ((t->flags & kUnique) != 0) {
        for (link = &t->bucket[h]; *link != 0; link = &(*link)->chain) {
            if (t->compare(e->key, e->keyLen, (*link)->key, (*link)->keyLen) != 0)
                break;
        }
        if (*link != 0) {
            err = kATErrDuplicate; /* BUG: e is lost */
            goto done;
        }
    } else if (front == 0) {
        for (link = &t->bucket[h]; *link != 0; link = &(*link)->chain)
            ;
    }
    if (front != 0) {
        e->chain = t->bucket[h];
        t->bucket[h] = e;
    } else {
        e->chain = *link;
        *link = e;
    }

    if (t->first != 0 && front != 0) {
        e->next = t->first;
        e->prev = 0;
        t->first->prev = e;
        t->first = e;
    } else if (t->first != 0) {
        e->next = 0;
        e->prev = t->last;
        t->last->next = e;
        t->last = e;
    } else {
        e->next = 0;
        e->prev = 0;
        t->first = e;
        t->last = e;
    }
done:
    return err;
}

#endif



/* at the end of the order of insertion; HashInsert puts it at the front */
// FUNCTION: EVNOVA 0x004fb9e4
AT_FUNC int32_t HashAppend(HashTable *t, const char *key, const char *value)
{
#if NOVA_VER <= 10008
    return _HashInsertAppend(t, key, StringGetLength(key), value,
                             value ? StringGetLength(value) : 0,
                             value && *value ? kValueTag : 0, 0);
#else
    return _HashInsertAppend(t, key, StringGetLength(key), value,
                             value ? StringGetLength(value) : 0,
                             value && *value ? kValueTag : 0, 0, 0);
#endif
}



// FUNCTION: EVNOVA 0x004fba37
// WIN106: 0x005020f8
AT_FUNC int32_t HashAppendData(HashTable *t, const char *key, const char *value,
                               ULong valueLen)
{
#if NOVA_VER <= 10008
    return _HashInsertAppend(t, key, StringGetLength(key), value, valueLen, valueLen ? kValueTag : 0, 0);
#else
    return _HashInsertAppend(t, key, StringGetLength(key), value,
                             valueLen, valueLen ? kValueTag : 0, 0, 0);
#endif
}


// FUNCTION: EVNOVA 0x004fba6e
int32_t HashInsert(HashTable *t, const char *key, const char *value)
{
#if NOVA_VER <= 10008
    return _HashInsertAppend(t, key, StringGetLength(key), value,
                             value ? StringGetLength(value) : 0,
                             value && *value ? kValueTag : 0, 1);
#else
    return _HashInsertAppend(t, key, StringGetLength(key), value,
                             value ? StringGetLength(value) : 0,
                             value && *value ? kValueTag : 0, 1, 0);
#endif
}

#if NOVA_VER <= 10008
#line 915
int32_t _HashInsertAppend(void *ref, const char *key, ULong keyLen,
                          const char *value, ULong valueLen, unsigned char tag, unsigned char front)
{
    HashTable *t;
    int32_t err;
    HashEntry **link;
    HashEntry *e;
    ULong i;
    ULong h;
    ULong keyClass;

    t = ref;
    err = 0;
    e = 0;
    keyClass = 0;
    ASSERT(t != 0);
    ASSERT(key != 0);

    ASSERT(value != 0 || valueLen == 0);

    ASSERT(tag == 0 || (gHashKeyClasses[tag] & kClassSeparator) != 0);

    ASSERT(tag != 0 || valueLen == 0);


    ASSERT_STATE(gPlatformOpen);
    ASSERT_STATE_TEXT(!SystemCheckCallback(),
                      "Unsafe operation from interrupt time");
    ASSERT_STATE_TEXT(HashIsValidRef(ref),
                      "Invalid operation on packed hash table");
    if (front != 0) {
        t->cursor = 0;
        t->cursorIndex = 0;
    }

#if NOVA_VER > 10001
    if ((t->flags & kAnyKey) == 0)
#endif
    {
        keyClass = t->keyClass;
        for (i = 0; i < keyLen && key[i] != 0 &&
                    (gHashKeyClasses[(unsigned char)key[i]] & keyClass) != 0; i++)
            ;
#line 956
        ASSERT_STATE_TEXT(i >= keyLen, "Invalid key string");
        THROW_IF_TEXT(i < keyLen, kATErrBadState, "Invalid key string");
    }



    THROW_IF((e = MemoryAllocate(sizeof(HashEntry) - 1 + (valueLen + 1 + 3) / 4 * 4 + (keyLen + 1))) == 0, kATErrNoMemory);
    MemoryClear(e, sizeof(HashEntry));
    e->key = e->data + (valueLen + 1 + 3) / 4 * 4;
    MemoryCopy(e->data, value, valueLen);
    e->valueLen = valueLen;
    e->data[valueLen] = 0;
    if ((t->flags & kKeyFold) != 0)
        String2UpperCopySafe(e->key, key, keyLen + 1);
    else
        StringCopySafe(e->key, key, keyLen + 1);
    e->keyLen = keyLen;
    e->key[keyLen] = 0;
    e->tag = tag;

    h = t->hash(e->key) % t->nBuckets;
    if ((t->flags & kUnique) != 0) {
        for (link = &t->bucket[h]; *link != 0; link = &(*link)->chain) {
            if (t->compare(e->key, (*link)->key) != 0)
                break;
        }
        if (*link != 0) {
            err = kATErrDuplicate; /* BUG: e is lost */
            goto done;
        }
    } else if (front == 0) {
        for (link = &t->bucket[h]; *link != 0; link = &(*link)->chain)
            ;
    }
    if (front != 0) {
        e->chain = t->bucket[h];
        t->bucket[h] = e;
    } else {
        e->chain = *link;
        *link = e;
    }

    if (t->first != 0 && front != 0) {
        e->next = t->first;
        e->prev = 0;
        t->first->prev = e;
        t->first = e;
    } else if (t->first != 0) {
        e->next = 0;
        e->prev = t->last;
        t->last->next = e;
        t->last = e;
    } else {
        e->next = 0;
        e->prev = 0;
        t->first = e;
        t->last = e;
    }
done:
    return err;
}

#line 1027
AT_FUNC unsigned char HashRemove(void *ref, const char *key)
{
    HashTable *t;
    int32_t err;
    HashEntry **link;
    HashEntry *e;
    ULong h;

    t = ref;
    err = 0;
    e = 0;
    ASSERT(t != 0);
    ASSERT(key != 0);


    ASSERT_STATE(gPlatformOpen);
    ASSERT_STATE_TEXT(!SystemCheckCallback(),
                      "Unsafe operation from interrupt time");
    ASSERT_STATE_TEXT(HashIsValidRef(ref),
                      "Invalid operation on packed hash table");
    t->cursor = 0;
    t->cursorIndex = 0;
    h = t->hash(key) % t->nBuckets;
    for (link = &t->bucket[h]; *link != 0; link = &(*link)->chain) {
        if (t->compare((*link)->key, key) != 0)
            break;
    }
    if (*link != 0) {
        e = *link;
        *link = e->chain;
        if (e->next != 0)
            e->next->prev = e->prev;
        if (e->prev != 0)
            e->prev->next = e->next;
        if (t->first == e)
            t->first = e->next;
        if (t->last == e)
            t->last = e->prev;
        MemoryDeallocate(e);
    }
    return AsByte(e != 0);
}

#line 1079
AT_FUNC char *HashLookup(void *ref, const char *key, char *after)
{
    HashTable *t;
    int32_t err;
    HashEntry *e;
    ULong h;

    t = ref;
    err = 0;
    e = 0;
    ASSERT(t != 0);
    ASSERT(key != 0);


    ASSERT_STATE(gPlatformOpen);
    ASSERT_STATE_TEXT(!SystemCheckCallback(),
                      "Unsafe operation from interrupt time");
    ASSERT_STATE_TEXT(HashIsValidRef(ref),
                      "Invalid operation on packed hash table");
    if (after != 0) {
#line 1103
        ASSERT_STATE_TEXT(t->compare(EntryOf(after)->key, key), "Lookup key does not match previous key");
        e = EntryOf(after);
        e = e->chain;
    } else {
        h = t->hash(key) % t->nBuckets;
        e = t->bucket[h];
    }
    for (; e != 0; e = e->chain) {
        if (t->compare(e->key, key) != 0)
            break;
    }
    return e != 0 ? e->data : 0;
}

char *HashIndex(void *ref, ULong index, char **key, char **value)
{
    HashTable *t;
    ULong i;
    int32_t err;
    HashEntry *e;

    t = ref;
    err = 0;
    e = 0;
    ASSERT_STATE_TEXT(!SystemCheckCallback(),
                      "Unsafe operation from interrupt time");
    ASSERT_STATE_TEXT(HashIsValidRef(ref),
                      "Invalid operation on packed hash table");
    if (t->cursor != 0 && t->cursorIndex < index) {
        e = t->cursor;
        i = t->cursorIndex;
    } else {
        e = t->first;
        i = 0;
    }
    while (i < index && e != 0) {
        i++;
        e = e->next;
    }

    if (e != 0) {
        if (key != 0)
            *key = e->key;
        if (value != 0)
            *value = e->data;
        t->cursor = e;
        t->cursorIndex = index;
    } else {
        if (key != 0)
            *key = 0;
        if (value != 0)
            *value = 0;
        t->cursor = 0;
        t->cursorIndex = 0;
    }
    return e != 0 ? e->data : 0;
}
#else


// FUNCTION: EVNOVA 0x004fbac1
int32_t HashInsertData(HashTable *t, const char *key, const void *value,
                       ULong valueLen)
{
    return _HashInsertAppend(t, key, StringGetLength(key), value,
                             valueLen, valueLen ? kValueTag : 0, 1, 0);
}

/* HashInsertData for a key of any bytes */
int32_t HashInsertBinary(HashTable *t, const void *key, ULong keyLen, const void *value, ULong valueLen)
{
    return _HashInsertAppend(t, key, keyLen, value, valueLen, valueLen ? kValueTag : 0, 1, kKindBinary);
}

#if TARGET_API_MAC_CARBON
int32_t HashAppendUnicode(HashTable *t, const unsigned short *key, const unsigned short *value)
{
    int hasValue;
    int tag;
    ULong valueLen;

    hasValue = 0;
    if (value != 0 && UnicodeGetCharCount(value) != 0)
        hasValue = 1;
    if (hasValue)
        tag = kValueTag;
    else
        tag = 0;
    if (value != 0)
        valueLen = UnicodeGetByteCount(value);
    else
        valueLen = 0;
    return _HashInsertAppend(t, key, UnicodeGetByteCount(key), value, valueLen, tag, 0, kKindUTF16);
}
#endif


// FUNCTION: EVNOVA 0x004fbaf8
int32_t HashAppendUnicodeData(HashTable *t, const unsigned short *key, const void *value,
                              ULong valueLen)
{
    return _HashInsertAppend(t, key, UnicodeGetByteCount(key), value, valueLen,
                             valueLen ? kValueTag : 0, 0, kKindUTF16);
}


/* true if there was one */
// FUNCTION: EVNOVA 0x004fbb32
unsigned char _HashRemove(void *ref, const void *key, ULong keyLen, ULong kind)
{
    HashTable *t;
    int32_t err;
    HashEntry **link;
    HashEntry *e;
    ULong h;

    t = ref;
    err = 0;
    e = 0;
    ASSERT(t != 0);
    ASSERT(key != 0);
    ASSERT_STATE(gPlatformOpen);
    ASSERT_STATE_TEXT(!SystemCheckCallback(),
                      "Unsafe operation from interrupt time");
    ASSERT_STATE_TEXT(HashIsValidRef(ref),
                      "Invalid operation on packed hash table");
    if ((t->flags & kKindMask) == kKindBinary &&
        (kind & kKindMask) != kKindBinary) {
        if ((kind & kKindMask) == 0) {
            kind = kKindBinary;
            if (keyLen == -1)
                keyLen = StringGetLength(key);
        } else if ((kind & kKindMask) == kKindUTF16) {
            kind = kKindBinary;
            if (keyLen == -1)
                keyLen = UnicodeGetByteCount(key);
        }
    }
    ASSERT((kind & (kind - 1)) == 0);
    ASSERT(kind == (t->flags & kKindMask));
    t->cursor = 0;
    t->cursorIndex = 0;
    h = t->hash(key, keyLen) % t->nBuckets;
    for (link = &t->bucket[h]; *link != 0; link = &(*link)->chain) {
        if (t->compare((*link)->key, (*link)->keyLen, key, keyLen) != 0)
            break;
    }
    if (*link != 0) {
        e = *link;
        *link = e->chain;
        if (e->next != 0)
            e->next->prev = e->prev;
        if (e->prev != 0)
            e->prev->next = e->next;
        if (t->first == e)
            t->first = e->next;
        if (t->last == e)
            t->last = e->prev;
        MemoryDeallocate(e);
    }
    return AsByte(e != 0);
}


// FUNCTION: EVNOVA 0x004fbc47
AT_FUNC unsigned char HashRemove(void *ref, const char *key)
{
    return _HashRemove(ref, key, -1, 0);
}

#if TARGET_API_MAC_CARBON
unsigned char HashRemoveUnicode(HashTable *t, const unsigned short *key)
{
    return _HashRemove(t, key, -1, kKindUTF16);
}
#endif


// FUNCTION: EVNOVA 0x004fbc5c
HashEntry *_HashLookup(void *ref, const void *key, ULong keyLen, void *after, ULong kind)
{
    HashTable *t;
    int32_t err;
    HashEntry *e;
    ULong h;

    t = ref;
    err = 0;
    e = 0;
    ASSERT(t != 0);
    ASSERT(key != 0);
    ASSERT_STATE(gPlatformOpen);
    ASSERT_STATE_TEXT(!SystemCheckCallback(),
                      "Unsafe operation from interrupt time");
    ASSERT_STATE_TEXT(HashIsValidRef(ref),
                      "Invalid operation on packed hash table");

    if ((t->flags & kKindMask) == kKindBinary &&
        (kind & kKindMask) != kKindBinary) {
        if ((kind & kKindMask) == 0) {
            kind = kKindBinary;
            if (keyLen == -1)
                keyLen = StringGetLength(key);
        } else if ((kind & kKindMask) == kKindUTF16) {
            kind = kKindBinary;
            if (keyLen == -1)
                keyLen = UnicodeGetByteCount(key);
        }
    }
    ASSERT((kind & (kind - 1)) == 0);
    ASSERT(kind == (t->flags & kKindMask));

    if (after != 0) {
        e = EntryOf((char *)after);
        ASSERT_STATE_TEXT(t->compare(e->key, e->keyLen, key, keyLen),
                          "Lookup key does not match previous key");
        e = e->chain;
    } else {
        h = t->hash(key, keyLen) % t->nBuckets;
        e = t->bucket[h];
    }
    for (; e != 0; e = e->chain) {
        if (t->compare(e->key, e->keyLen, key, keyLen) != 0)
            break;
    }
    return e;
}


/* the key's first value, or the one behind the value `after' */
// FUNCTION: EVNOVA 0x004fbd31
AT_FUNC char *HashLookup(void *ref, const char *key, char *after)
{
    HashEntry *e;

    e = _HashLookup(ref, key, -1, after, 0);
    return e != 0 ? e->data : 0;
}

/* the value stored under a key of any bytes */
void *HashLookupBinary(HashTable *t, const void *key, ULong keyLen, ULong *valueLen, void *after)
{
    HashEntry *e;

    e = _HashLookup(t, key, keyLen, after, kKindBinary);
    if (valueLen != 0)
        *valueLen = e != 0 ? e->valueLen : 0;
    return e != 0 ? e->data : 0;
}


// FUNCTION: EVNOVA 0x004fbd55
void *HashLookupUnicode(void *ref, const unsigned short *key, unsigned short *after)
{
    HashEntry *e;

    e = _HashLookup(ref, key, -1, after, kKindUTF16);
    return e != 0 ? e->data : 0;
}


/* in the order of insertion; walks on from the last call's entry when it can */
// FUNCTION: EVNOVA 0x004fbd7c
char *_HashIndex(void *ref, ULong index, char **key, ULong *keyLen, char **value,
                 ULong *valueLen, ULong kind)
{
    ULong i;
    int32_t err;
    HashEntry *e;
    HashTable *t;

    t = ref;
    err = 0;
    e = 0;
    ASSERT_STATE_TEXT(!SystemCheckCallback(),
                      "Unsafe operation from interrupt time");
    ASSERT_STATE_TEXT(HashIsValidRef(ref),
                      "Invalid operation on packed hash table");
    if ((t->flags & kKindMask) == kKindBinary && (kind & kKindMask) != kKindBinary) {
        if ((kind & kKindMask) == 0)
            kind = kKindBinary;
        else if ((kind & kKindMask) == kKindUTF16)
            kind = kKindBinary;
    }

    if (t->cursor != 0 && (i = t->cursorIndex) < index) {
        e = t->cursor;
    } else {
        e = t->first;
        i = 0;
    }
    while (i < index && e != 0) {
        i++;
        e = e->next;
    }

    if (e != 0) {
        if (key != 0)
            *key = e->key;
        if (keyLen != 0)
            *keyLen = e->keyLen;
        if (value != 0)
            *value = e->data;
        if (valueLen != 0)
            *keyLen = e->valueLen; /* BUG: stores through keyLen, not valueLen */
        t->cursor = e;
        t->cursorIndex = index;
    } else {
        if (key != 0)
            *key = 0;
        if (keyLen != 0)
            *keyLen = 0;
        if (value != 0)
            *value = 0;
        if (valueLen != 0)
            *valueLen = 0;
        t->cursor = 0;
        t->cursorIndex = 0;
    }
    return e != 0 ? e->data : 0;
}

// FUNCTION: EVNOVA 0x004fbe7d
char *HashIndex(void *ref, ULong index, char **key, char **value)
{
    return _HashIndex(ref, index, key, 0, value, 0, 0);
}

// FUNCTION: EVNOVA 0x004fbe9c
char *HashIndexUnicode(void *ref, ULong index, char **key, char **value)
{
    return _HashIndex(ref, index, key, 0, value, 0, kKindUTF16);
}
#endif
