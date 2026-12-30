// COMPILE: -opt level=2,intrinsics,space -enum min -align 8 -Cpp_exceptions off
// COMPILER: mwccsym2 2.4.7 build 335 + MSL 2001
// COMPILE-WHY: AmbrosiaTools' line
/* AmbrosiaTools' strings: C and Pascal strings, and the formatter */

#include <stdarg.h>

#include "burgertypes.h"
#include "burger.h"
#include "ambrosia.h"
#if !TARGET_OS_MAC
#include <stddef.h>
#include "regex.h"
#endif

#define kFoldDelta 32

/* a RegExp: four bytes 0xff in front of the regex_t */
#define kRegExpHead 4
#define IsRegExp(p) ((unsigned char)(p)[0] == 0xff && (unsigned char)(p)[1] == 0xff \
                     && (unsigned char)(p)[2] == 0xff && (unsigned char)(p)[3] == 0xff)
#define kNumMatches 10

// FUNCTION: EVNOVA 0x004eb76d
#line 27
AT_FUNC uint32_t StringGetLength(const char *s)
{
    ULong n;
#if TARGET_OS_MAC && !TARGET_CPU_68K
    const unsigned char *p;
#endif
    int32_t err;

    err = 0;
    n = -1;
    ASSERT(s != 0);
#if TARGET_OS_MAC && !TARGET_CPU_68K
    p = (const unsigned char *)s - 1;
    do {
        n++;
    } while (*++p != 0);
#else
    do {
        n++;
    } while (*s++ != 0);
#endif
    return n;
}

// FUNCTION: EVNOVA 0x004eb784
#line 48
AT_FUNC char *StringDuplicate(const char *s)
{
    char *copy;
    int32_t err;
#if TARGET_OS_MAC && !TARGET_CPU_68K
    unsigned char *p;
    unsigned char *q;
#else
    char *start;
#endif

    err = 0;
    copy = 0;
    ASSERT(s != 0);
#line 65
    THROW_IF((copy = MemoryAllocate(StringGetLength(s) + 1)) == 0, kATErrNoMemory);
#if TARGET_OS_MAC && !TARGET_CPU_68K
    p = (unsigned char *)copy - 1;
    q = (unsigned char *)s - 1;
    while ((*++p = *++q) != 0)
        ;
#else
    start = copy;
    while ((*copy++ = *s++) != 0)
        ;
    copy = start;
#endif
done:
    return copy;
}

// FUNCTION: EVNOVA 0x004eb7c2
#line 82
AT_FUNC char *StringCopy(char *dst, const char *src)
{
    int32_t err;
#if TARGET_OS_MAC && !TARGET_CPU_68K
    unsigned char *p;
    unsigned char *q;
#else
    char *start;
#endif

    err = 0;
    ASSERT(dst != 0);
    ASSERT(src != 0);
#if TARGET_OS_MAC && !TARGET_CPU_68K
    p = (unsigned char *)dst - 1;
    q = (unsigned char *)src - 1;
    while ((*++p = *++q) != 0)
        ;
#else
    start = dst;
    while ((*dst++ = *src++) != 0)
        ;
    dst = start;
#endif
    return dst;
}

// FUNCTION: EVNOVA 0x004eb7e6
#line 111
AT_FUNC char *StringCopySafe(char *dst, const char *src, ULong size)
{
#if TARGET_OS_MAC && !TARGET_CPU_68K
    unsigned char *p;
    unsigned char *q;
#else
    char *start;
#endif
    int32_t err;

    err = 0;
    ASSERT(dst != 0);
    ASSERT(src != 0);
    ASSERT(size != 0);
#if TARGET_OS_MAC && !TARGET_CPU_68K
    p = (unsigned char *)dst - 1;
    q = (unsigned char *)src - 1;
    while (--size != 0 && (*++p = *++q) != 0)
        ;
    if (size == 0)
        *++p = 0;
#else
    start = dst;
    while (--size != 0 && (*dst++ = *src++) != 0)
        ;
    if (size == 0)
        *dst = 0;
    dst = start;
#endif
    return dst;
}

// WIN106: 0x004f856c
#line 143
AT_FUNC char *StringAppend(char *dst, const char *src)
{
    int32_t err;
#if TARGET_OS_MAC && !TARGET_CPU_68K
    unsigned char *p;
    unsigned char *q;
#else
    char *start;
#endif

    err = 0;
    ASSERT(dst != 0);
    ASSERT(src != 0);
#if TARGET_OS_MAC && !TARGET_CPU_68K
    p = (unsigned char *)dst - 1;
    q = (unsigned char *)src - 1;
    while (*++p != 0)
        ;
    p--;
    while ((*++p = *++q) != 0)
        ;
#else
    start = dst;
    while (*dst++ != 0)
        ;
    dst--;
    while ((*dst++ = *src++) != 0)
        ;
    dst = start;
#endif
    return dst;
}

/* n: the size of dst */
// FUNCTION: EVNOVA 0x004eb81d
#line 175
AT_FUNC char *StringAppendSafe(char *dst, const char *src, uint32_t n)
{
#if TARGET_OS_MAC && !TARGET_CPU_68K
    unsigned char *p;
    unsigned char *q;
#else
    char *start;
#endif
    int32_t err;

    err = 0;
    ASSERT(dst != 0);
    ASSERT(src != 0);
    ASSERT(n != 0);
#if TARGET_OS_MAC && !TARGET_CPU_68K
    p = (unsigned char *)dst - 1;
    q = (unsigned char *)src - 1;
    while (*++p != 0 && --n != 0)
        ;
    if (n != 0) {
        p--;
        while (--n != 0 && (*++p = *++q) != 0)
            ;
        if (n == 0)
            *++p = 0;
    }
#else
    start = dst;
    while (*dst++ != 0 && --n != 0)
        ;
    if (n != 0) {
        dst--;
        while (--n != 0 && (*dst++ = *src++) != 0)
            ;
        if (n == 0)
            *dst++ = 0;
    }
    dst = start;
#endif
    return dst;
}

// FUNCTION: EVNOVA 0x004eb866
#line 217
AT_FUNC int32_t StringCompare(const char *a, const char *b)
{
    int32_t err;
    ULong ca;
    ULong cb;
    const unsigned char *s1;
    const unsigned char *s2;

    err = 0;
    ASSERT(a != 0);
    ASSERT(b != 0);
#if TARGET_OS_MAC && !TARGET_CPU_68K
    s1 = (const unsigned char *)a - 1;
    s2 = (const unsigned char *)b - 1;
    while ((ca = *++s1) == (cb = *++s2)) {
#else
    s1 = (const unsigned char *)a;
    s2 = (const unsigned char *)b;
    while ((ca = *s1++) == (cb = *s2++)) {
#endif
        if (ca == 0)
            return 0;
    }
    return ca < cb ? (signed char)-1 : (signed char)1;
}

// FUNCTION: EVNOVA 0x004eb89c
int32_t StringCompareSafe(const char *a, const char *b, ULong n)
{
    int32_t err;
    ULong ca;
    ULong cb;
    const unsigned char *s1;
    const unsigned char *s2;

    err = 0;
#if TARGET_OS_MAC && !TARGET_CPU_68K
    s1 = (const unsigned char *)a - 1;
    s2 = (const unsigned char *)b - 1;
    while (n-- && (ca = *++s1) == (cb = *++s2)) {
#else
    s1 = (const unsigned char *)a;
    s2 = (const unsigned char *)b;
    while (n-- && (ca = *s1++) == (cb = *s2++)) {
#endif
        if (ca == 0)
            return 0;
    }
    if (n == -1)
        return 0;
    return ca < cb ? (signed char)-1 : (signed char)1;
}

/* strtok on one delimiter, its state in *next */
// FUNCTION: EVNOVA 0x004eb8e2
char *StringTokenize(char *s, int delim, char **next)
{
    static char *blank = "";
#if TARGET_OS_MAC && !TARGET_CPU_68K
    unsigned char c;
    unsigned char d;
    unsigned char *p;
#else
    char c;
    char d;
    char *p;
#endif
    int32_t err;

    err = 0;
#if TARGET_OS_MAC && !TARGET_CPU_68K
    d = (char)delim;
    if (*next != 0)
        s = *next;
#else
    d = delim;
    p = *next;
    if (p != 0)
        s = p;
#endif
    *next = blank;
    if (*s == 0)
        return 0;
#if TARGET_OS_MAC && !TARGET_CPU_68K
    p = (unsigned char *)s - 1;
    while ((c = *++p) != 0 && c != d)
        ;
    if (c != 0) {
        *p = 0;
        *next = (char *)p + 1;
    }
#else
    p = s;
    while ((c = *p++) != 0 && c != d)
        ;
    if (c != 0) {
        p[-1] = 0;
        *next = p;
    }
#endif
    return s;
}

/* strstr, but an empty `sub' counts as missing */
// FUNCTION: EVNOVA 0x004eb92e
#line 324
AT_FUNC char *StringFindString(const char *s, const char *sub)
{
    int32_t err;
#if TARGET_OS_MAC && !TARGET_CPU_68K
    const unsigned char *p;
    unsigned char first;
    const unsigned char *q;
    const unsigned char *r;
#else
    char first;
    ULong i;
#endif

    err = 0;
    ASSERT(s != 0);
    ASSERT(sub != 0);
#if TARGET_OS_MAC && !TARGET_CPU_68K
    p = (const unsigned char *)s - 1;
    first = *(unsigned char *)sub;
    while (*++p != 0) {
        if (*p == first) {
            q = (const unsigned char *)sub;
            r = p;
            while (*++q != 0 && *q == *++r)
                ;
            if (*q == 0)
                return (char *)p;
        }
    }
#else
    first = sub[0];
    i = 0;
    for (; *s != 0; s++) {
        if (*s == first) {
            for (i = 1; sub[i] != 0 && s[i] == sub[i]; i++)
                ;
            if (sub[i] == 0)
                return (char *)s;
        }
    }
#endif
    return 0;
}

// FUNCTION: EVNOVA 0x004eb96d
#line 372
AT_FUNC char *StringFindDelimiter(const char *s, const char *set)
{
    int32_t err;
#if TARGET_OS_MAC && !TARGET_CPU_68K
    const unsigned char *p;
    const unsigned char *q;
#else
    const char *p;
#endif

    err = 0;
    ASSERT(s != 0);
    ASSERT(set != 0);
#if TARGET_OS_MAC && !TARGET_CPU_68K
    p = (const unsigned char *)s - 1;
    while (*++p != 0) {
        q = (const unsigned char *)set - 1;
        while (*++q != 0) {
            if (*p == *q)
                return (char *)p;
        }
    }
#else
    for (; *s != 0; s++) {
        for (p = set; *p != 0; p++) {
            if (*s == *p)
                return (char *)s;
        }
    }
#endif
    return 0;
}

#define kTopDecimal 1000000000UL

// FUNCTION: EVNOVA 0x004eb994
#line 416
AT_FUNC char *StringFromNumber(char *out, ULong value)
{
    int32_t err;
    char *start;
    ULong place;
    unsigned char started;

    err = 0;
    ASSERT(out != 0);
    start = out;
    for (place = kTopDecimal, started = 0; place > 0; place /= 10) {
        if (started != 0 || value / place != 0 || place == 1) {
            *out++ = value / place + '0';
            value = value % place;
            started = 1;
        }
    }
    *out = 0;
    return start;
}

ULong StringFromBytes(const void *data, ULong size, ULong offset, char *hex, char *ascii)
{
    const unsigned char *p;
    ULong i, j;
    char c;

    if (hex != 0) {
        *hex = 0;
        p = (const unsigned char *)data + offset;
        j = 0;
        for (i = offset; i < offset + 16; i++, p++) {
            hex[j++] = i < size ? kHexDigits[*p >> 4] : ':';
            hex[j++] = i < size ? kHexDigits[*p & 0x0f] : ':';
            if ((j + 1) % 9 == 0)
                hex[j++] = ' ';
            hex[j] = 0;
        }
    }
    if (ascii != 0) {
        *ascii = 0;
        p = (const unsigned char *)data + offset;
        for (j = 0; j < 16; j++, p++) {
            c = ':';
            if (offset + j < size) {
                c = *p;
                if (c < ' ' || c > '~')
                    c = '*';
            }
            ascii[j] = c;
            ascii[j + 1] = 0;
        }
    }
    return offset + 16;
}

// FUNCTION: EVNOVA 0x004eb9f2
#line 475
AT_FUNC ULong StringToNumber(const char *s)
{
    ULong value;
    int32_t err;

    err = 0;
    value = 0;
    ASSERT(s != 0);
    while (*s >= '0' && *s <= '9') {
        value = value * 10 + (*s++ - '0');
    }
    return value;
}

/* the forms of StringFromSeconds */
#define kDateMask       0x0000000f
#define kDateShort      1
#define kDateNumeric    2
#define kDateAbbrev     3
#define kDateMedium     4
#define kDateLong       5
#define kDateDayFirst   0x00000100
#define kDateOrdinal    0x00000200
#define kTimeMask       0x000f0000
#define kTimeLong       0x00010000
#define kTimeShort      0x00020000
#define kTime24Hour     0x01000000

/* the time, the date, or both with a space between them */
char *StringFromSeconds(char *out, ULong seconds, ULong format)
{
    ULong year;
    ULong month;
    ULong day;
    ULong hour;
    ULong minute;
    ULong second;
    char *monthAbbrev[12] = {
        "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"
    };
    char *monthShort[12] = {
        "Jan", "Feb", "March", "April", "May", "June", "July", "Aug", "Sept", "Oct", "Nov", "Dec"
    };
    char *monthName[12] = {
        "January", "February", "March", "April", "May", "June", "July", "August",
        "September", "October", "November", "December"
    };
    /* BUG: 11th, 12th and 13th come out as 11st, 12nd and 13rd */
    char *ordinals[10] = { "th", "st", "nd", "rd", "th", "th", "th", "th", "th", "th" };
    char *meridiems[2] = { " AM", " PM" };
    char text[256];
    unsigned char dayFirst;
    char *ordinal;
    char *meridiem;
    ULong digits;

    dayFirst = 0;
    out[0] = 0;
    meridiem = ordinal = "";
    digits = 1;
    TimerSeconds2Date(seconds, &year, &month, &day, &hour, &minute, &second);
    if (format & kTime24Hour) {
        digits = 2;
        hour %= 24;
    } else {
        meridiem = meridiems[hour / 12];
        hour = hour % 12 ? hour % 12 : 12;
    }
    switch (format & kTimeMask) {
    case 0:
        text[0] = 0;
        break;
    case kTimeLong:
        StringFormatSafe(text, sizeof(text), "%.*ld:%.2ld:%.2ld%s", digits, hour, minute, second, meridiem);
        break;
    case kTimeShort:
        StringFormatSafe(text, sizeof(text), "%.*ld:%.2ld%s", digits, hour, minute, meridiem);
        break;
    default:
        text[0] = 0;
        break;
    }
    StringAppend(out, text);
    if (format & kDateDayFirst)
        dayFirst = 1;
    if (format & kDateOrdinal)
        ordinal = ordinals[day % 10];
    switch (format & kDateMask) {
    case 0:
        text[0] = 0;
        break;
    case kDateShort: /* BUG: the year keeps all its digits */
        StringFormatSafe(text, sizeof(text), "%ld/%ld/%.2ld", dayFirst ? day : month, dayFirst ? month : day,
            year);
        break;
    case kDateNumeric:
        StringFormatSafe(text, sizeof(text), "%ld/%ld/%.4ld", dayFirst ? day : month, dayFirst ? month : day,
            year);
        break;
    case kDateAbbrev:
        if (dayFirst)
            StringFormatSafe(text, sizeof(text), "%ld%s %s %.4ld", day, ordinal, monthAbbrev[month - 1],
                year);
        else
            StringFormatSafe(text, sizeof(text), "%s %ld%s, %.4ld", monthAbbrev[month - 1], day, ordinal,
                year);
        break;
    case kDateMedium:
        if (dayFirst)
            StringFormatSafe(text, sizeof(text), "%ld%s %s %.4ld", day, ordinal, monthShort[month - 1],
                year);
        else
            StringFormatSafe(text, sizeof(text), "%s %ld%s, %.4ld", monthShort[month - 1], day, ordinal,
                year);
        break;
    case kDateLong:
        if (dayFirst)
            StringFormatSafe(text, sizeof(text), "%ld%s %s %.4ld", day, ordinal, monthName[month - 1],
                year);
        else
            StringFormatSafe(text, sizeof(text), "%s %ld%s, %.4ld", monthName[month - 1], day, ordinal,
                year);
        break;
    default:
        text[0] = 0;
        break;
    }
    if (out[0] != 0 && text[0] != 0)
        StringAppend(out, " ");
    StringAppend(out, text);
    return out;
}

#if TARGET_OS_MAC
#line 597
AT_FUNC char *P2CStringCopy(char *dst, const unsigned char *src)
{
    int32_t err;
    ULong n;
#if TARGET_CPU_68K
    char *start;
#else
    unsigned char *p;
    unsigned char *q;
#endif
#line 603

    err = 0;
    ASSERT(dst != 0);
    ASSERT(src != 0);
#if TARGET_CPU_68K
    n = *src++;
    start = dst;
    while (n--)
        *dst++ = *src++;
    *dst = 0;
    dst = start;
#else
    n = *src + 1;
    p = (unsigned char *)dst - 1;
    q = (unsigned char *)src;
    while (--n != 0)
        *++p = *++q;
    *++p = 0;
#endif
    return dst;
}

#line 631
AT_FUNC unsigned char *C2PStringCopy(unsigned char *dst, const char *src)
{
    ULong n;
    int32_t err;
#if TARGET_CPU_68K
    int32_t c;
    unsigned char *start;
#else
    unsigned char *p;
    const unsigned char *q;
    ULong c;
#endif
#line 638

    err = 0;
    n = -1;
    ASSERT(dst != 0);
    ASSERT(src != 0);
#if TARGET_CPU_68K
    start = dst++;
    while (++n < 0xff && (c = *src++) != 0)
        *dst++ = c;
    dst = start;
#else
    p = dst;
    q = (const unsigned char *)src - 1;
    while (++n < 0xff && (c = *++q) != 0)
        *++p = c;
#endif
    *dst = n;
    return dst;
}

#line 666
AT_FUNC char *P2CString(unsigned char *s)
{
    unsigned char *p;
    ULong n;
    int32_t err;

    err = 0;
    ASSERT(s != 0);
    p = s;
#if TARGET_CPU_68K
    n = *s;
    while (n--) {
        *p = p[1];
        p++;
    }
#else
    n = *s + 1;
    while (--n != 0) {
        p++;
        p[-1] = *p;
    }
#endif
    *p = 0;
    return (char *)s;
}

#line 695
AT_FUNC unsigned char *C2PString(char *s)
{
    int32_t err;
    ULong next;
    ULong c;
    unsigned char *p;
    ULong n;

    err = 0;
    ASSERT(s != 0);
    c = *s;
    if (c != 0) {
        p = (unsigned char *)s + 1;
        n = 0;
        while (n++ < 254 && (next = *p) != 0) {
            *p++ = c;
            c = next;
        }
        *p++ = c;
        *s = n;
    }
    return (unsigned char *)s;
}

#ifdef AT_DEBUG
#line 721
unsigned char *PStringCopy(unsigned char *dst, const unsigned char *src)
{
    int32_t err;

    err = 0;
    ASSERT(dst != 0);
    ASSERT(src != 0);
    MemoryCopy(dst, src, *src + 1);
    return dst;
}
#endif

#line 738
unsigned char *PStringAppend(unsigned char *dst, const unsigned char *src)
{
    int32_t err;
    ULong n;

    err = 0;
    ASSERT(dst != 0);
    ASSERT(src != 0);
    n = src[0] + dst[0] <= 0xff ? src[0] : 0xff - dst[0];
    MemoryCopy(dst + dst[0] + 1, src + 1, n);
    dst[0] += n;
    return dst;
}
#endif

// FUNCTION: EVNOVA 0x004eba1b
#line 755
AT_FUNC char *String2UpperCopySafe(char *dst, const char *src, ULong n)
{
    static char upper[256];
    static unsigned char ready = 0;
    ULong i;
    char *start;
    int32_t err;
#if TARGET_OS_MAC && !TARGET_CPU_68K
    const unsigned char *q;
#endif

    err = 0;
    ASSERT(dst != 0);
    ASSERT(src != 0);
    ASSERT(n != 0);
    if (ready == 0) {
        for (i = 0; i < 256; i++)
            upper[i] = i >= kFoldLow && i <= kFoldHigh ? i - kFoldDelta : i;
        ready = 1;
    }
#if TARGET_OS_MAC && !TARGET_CPU_68K
    start = dst - 1;
    q = (const unsigned char *)src - 1;
    while (--n != 0 && (*++start = upper[*++q]) != 0)
        ;
    if (n == 0)
        *++start = 0;
#else
    start = dst;
    while (--n != 0 && (*dst++ = upper[(unsigned char)*src++]) != 0)
        ;
    if (n == 0)
        *dst = 0;
    dst = start;
#endif
    return dst;
}

// FUNCTION: EVNOVA 0x004eba96
char *String2LowerCopySafe(char *dst, const char *src, ULong n)
{
    static char lower[256];
    static unsigned char ready = 0;
    char *start;
    ULong i;
    int32_t err;

    err = 0;
    ASSERT(dst != 0);
    ASSERT(src != 0);
    ASSERT(n != 0);
    if (ready == 0) {
        for (i = 0; i < 256; i++)
            lower[i] = i >= 'A' && i <= 'Z' ? i + kFoldDelta : i;
        ready = 1;
    }
#if TARGET_OS_MAC && !TARGET_CPU_68K
    start = dst - 1;
    src--;
    while (--n != 0 && (*++start = lower[(unsigned char)*++src]) != 0)
        ;
    if (n == 0)
        *++start = 0;
#else
    start = dst;
    while (--n != 0 && (*dst++ = lower[(unsigned char)*src++]) != 0)
        ;
    if (n == 0)
        *dst = 0;
    dst = start;
#endif
    return dst;
}

// FUNCTION: EVNOVA 0x004ebb11
AT_FUNC char *String2Upper(char *s)
{
    return String2UpperCopySafe(s, s, -1);
}

// FUNCTION: EVNOVA 0x004ebb22
char *String2Lower(char *s)
{
    return String2LowerCopySafe(s, s, -1);
}

// FUNCTION: EVNOVA 0x004ebb33
char *StringFormat(char *out, const char *fmt, ...)
{
    va_list args;

    va_start(args, fmt);
    return StringFormatVarg(out, -1, fmt, args);
}

// FUNCTION: EVNOVA 0x004ebb62
char *StringFormatSafe(char *out, int32_t size, const char *fmt, ...)
{
    char *result;
    va_list args;

    va_start(args, fmt);
    result = StringFormatVarg(out, size, fmt, args);
    va_end(args);
    return result;
}

typedef long long LongLong;

#define kScratchSize    256
#define kPointerDigits  8

/* the widest number a format takes */
#if NOVA_VER <= 10003
typedef int32_t FmtSigned;
typedef ULong FmtUnsigned;
#else
typedef LongLong FmtSigned;
typedef ULongLong FmtUnsigned;
#endif

void _StringFormatNumber(unsigned char *buf, FmtUnsigned value, ULong base, const char *digits,
                  ULong flags, ULong width, ULong precision);
unsigned char *_StringFormatString(unsigned char *out, unsigned char *src, ULong *size, ULong flags,
                   ULong width, ULong precision);

// FUNCTION: EVNOVA 0x004ebb93
#line 892
char *StringFormatVarg(char *out, ULong size, const char *format, va_list args)
{
    int32_t err;
    ULong type;
    unsigned char *fmt;
    ULong i;
    ULong k;
    ULong lengthMod;
    ULong precision;
    ULong width;
    unsigned char *outPtr;
    ULong flags;
    unsigned char buf[kScratchSize];
    FmtSigned sval;
    FmtUnsigned uval;
    void *ptr;
    unsigned char *p;
    unsigned char *s;

    err = 0;
    outPtr = (unsigned char *)out;
    fmt = (unsigned char *)format;
    ASSERT(out != 0);
    ASSERT(size != 0);
    ASSERT(format != 0);
    size--;
    while (size != 0 && *fmt != 0) {
        if (*fmt != '%') {
            *outPtr++ = *fmt++;
            size--;
            continue;
        }
        if (fmt[1] == '%') {
            *outPtr++ = '%';
            fmt += 2;
            size--;
            continue;
        }

        MemoryClear(buf, kScratchSize);
        flags = lengthMod = type = 0;
        width = precision = -1;
        i = 1;
        do {
            switch (fmt[k = i]) {
            case '0':
                flags |= kFlagZero;
                i++;
                break;
            case '-':
                flags |= kFlagLeft;
                i++;
                break;
            case '+':
                flags |= kFlagPlus;
                i++;
                break;
            case ' ':
                flags |= kFlagSpace;
                i++;
                break;
            case '#':
                flags |= kFlagPascal;
                i++;
                break;
            }
        } while (k != i);

        if (fmt[i] == '*') {
            width = va_arg(args, ULong);
            if (width < 0) { /* BUG: never, width is unsigned */
                flags |= kFlagLeft;
                width = -width;
            }
            i++;
        } else if (fmt[i] >= '0' && fmt[i] <= '9') {
            width = 0;
            while (fmt[i] >= '0' && fmt[i] <= '9') {
                width = width * 10 + (fmt[i++] - '0');
            }
        }
        if (fmt[i] == '.') {
            i++;
            if (fmt[i] == '*') {
                precision = va_arg(args, ULong);
                i++;
            } else if (fmt[i] >= '0' && fmt[i] <= '9') {
                precision = 0;
                while (fmt[i] >= '0' && fmt[i] <= '9') {
                    precision = precision * 10 + (fmt[i++] - '0');
                }
            } else {
                precision = 0;
            }
        }

        switch (fmt[i]) {
        case 'h':
            lengthMod = fmt[i++];
            break;
        case 'q':
            lengthMod = fmt[i++];
            break;
        case 'L':
            lengthMod = 'q';
            i++;
            break;
        case 'l':
            if (fmt[i + 1] == 'l') {
                lengthMod = 'q';
                i += 2;
            } else {
                lengthMod = fmt[i++];
            }
            break;
        }

        switch (fmt[i]) {
        case 'c':
            *outPtr++ = va_arg(args, int);
            size--;
            fmt += i + 1;
            continue;

        case 'd':
        case 'i':
            if (lengthMod == 'h')
#if NOVA_VER <= 10003
                sval = (short)va_arg(args, int);
#else
                sval = va_arg(args, int);
#endif
            else if (lengthMod == 'l')
                sval = va_arg(args, int);
            else if (lengthMod == 'q')
                sval = va_arg(args, LongLong);
            else
                sval = va_arg(args, int);
#if NOVA_VER <= 10003
            if (sval < 0) {
#else
            if (sval < 0 ? 1 : 0) {
#endif
                buf[0] = '-';
                sval = -sval;
#if NOVA_VER <= 10003
            } else if (sval != 0 && (flags & kFlagPlus) != 0) {
#else
            } else if ((sval ? 1 : 0) && (flags & kFlagPlus) != 0) {
#endif
                buf[0] = '+';
            }
#if NOVA_VER <= 10003
            _StringFormatNumber(buf, sval, 10, kDecimalDigits, flags, width,
                         precision == -1 ? 1 : precision);
#else
            uval = sval;
            _StringFormatNumber(buf, uval, 10, kDecimalDigits, flags, width,
                         precision == -1 ? 1 : precision);
#endif
            outPtr = _StringFormatString(outPtr, buf, &size, flags, -1, -1);
            fmt += i + 1;
            continue;

        case 'p':
            outPtr = _StringFormatString(outPtr, (unsigned char *)"0x", &size, kFlagLeft, 2, -1);
            precision = width = kPointerDigits;
            ptr = va_arg(args, void *);
#if NOVA_VER <= 10003
            _StringFormatNumber(buf, (ULong)ptr, 16, kHexDigits, flags, width,
                         precision == -1 ? 1 : precision);
#else
            uval = (ULong)ptr;
            _StringFormatNumber(buf, uval, 16, kHexDigits, flags, width,
                         precision == -1 ? 1 : precision);
#endif
            outPtr = _StringFormatString(outPtr, buf, &size, flags, -1, -1);
            fmt += i + 1;
            continue;

        case 'u':
        case 'o':
        case 'x':
        case 'X':
            if (lengthMod == 'h')
#if NOVA_VER <= 10003
                uval = (unsigned short)va_arg(args, ULong);
#else
                uval = va_arg(args, ULong);
#endif
            else if (lengthMod == 'l')
                uval = va_arg(args, ULong);
            else if (lengthMod == 'q')
                uval = va_arg(args, ULongLong);
            else
                uval = va_arg(args, ULong);
            if (fmt[i] == 'u') {
#if NOVA_VER <= 10003
                if (uval != 0 && (flags & kFlagPlus) != 0)
#else
                if ((uval ? 1 : 0) && (flags & kFlagPlus) != 0)
#endif
                    buf[0] = '+';
                _StringFormatNumber(buf, uval, 10, kDecimalDigits, flags, width,
                             precision == -1 ? 1 : precision);
            } else if (fmt[i] == 'o') {
                _StringFormatNumber(buf, uval, 8, "01234567", flags, width,
                             precision == -1 ? 1 : precision);
            } else {
                _StringFormatNumber(buf, uval, 16,
                             fmt[i] == 'x' ? "0123456789abcdef" : kHexDigits,
                             flags, width, precision == -1 ? 1 : precision);
            }
            outPtr = _StringFormatString(outPtr, buf, &size, flags, -1, -1);
            fmt += i + 1;
            continue;

        case 's':
            if ((flags & kFlagPascal) != 0) {
                p = va_arg(args, unsigned char *);
                if (p == 0)
                    p = (unsigned char *)"\006<NULL>";
                for (k = 0; k < p[0]; k++)
                    buf[k] = p[k + 1];
                buf[k] = 0;
                outPtr = _StringFormatString(outPtr, buf, &size, flags, width, precision);
            } else {
                s = va_arg(args, unsigned char *);
                if (s == 0)
                    s = (unsigned char *)"<NULL>";
                outPtr = _StringFormatString(outPtr, s, &size, flags, width, precision);
            }
            fmt += i + 1;
            continue;

        case 'n':
            *va_arg(args, int32_t *) = (int32_t)outPtr - (int32_t)out;
            fmt += i + 1;
            continue;

        default:
            do {
                *outPtr++ = *fmt++;
                size--;
                i--;
            } while (size != 0 && i + 1 != 0 && *fmt != 0);
            continue;
        }
    }
    *outPtr = 0;
    return out;
}

// FUNCTION: EVNOVA 0x004ec234
#line 1115
void _StringFormatNumber(unsigned char *buf, FmtUnsigned value, ULong base, const char *digits,
                  ULong flags, ULong width, ULong precision)
{
    int32_t err;
    FmtUnsigned v;
    ULong n;

    err = 0;
    ASSERT(buf != 0);
    ASSERT(base != 0);
#line 1128
    ASSERT_STATE(StringGetLength(digits) >= base);
    while (*buf != 0)
        buf++;
#if NOVA_VER <= 10003
    for (n = 1, v = value; v >= base; n++, v /= base)
#else
    for (n = 1, v = value; (LongLong)(v - base) >= 0; n++, v /= base) /* BUG: false for a value above 2^63 */
#endif
        ;
    if (n < precision)
        n = precision;
    if (width == -1)
        width = n;
    else if (n > width)
        width = n;
#if NOVA_VER <= 10003
    if (precision == 0 && value == 0 && (flags & kFlagSpace) != 0) {
#else
    if (precision == 0 && !(value ? 1 : 0) && (flags & kFlagSpace) != 0) {
#endif
        buf[0] = ' ';
        buf[1] = 0;
        return;
    }
    buf[n] = 0;
    while (n--) {
#if NOVA_VER <= 10003
        buf[--width] = digits[value % base];
#else
        v = value % base;
        buf[--width] = digits[v];
#endif
        value /= base;
    }
    while (width > 0)
        buf[--width] = (flags & kFlagZero) ? '0' : ' ';
}

// FUNCTION: EVNOVA 0x004ec35b
unsigned char *_StringFormatString(unsigned char *out, unsigned char *src, ULong *size, ULong flags,
                   ULong width, ULong precision)
{
    if (width == -1)
        width = StringGetLength((const char *)src);
    if (width > *size)
        width = *size;
    if (precision > width)
        precision = width;
    if ((flags & kFlagLeft) != 0) {
        while (precision && *src) {
            precision--;
            *out++ = *src++;
            (*size)--;
            width -= width ? 1 : 0;
        }
        if (precision > width) {
            while (precision--) {
                *out++ = ' ';
                (*size)--;
            }
        } else {
            while (width--) {
                *out++ = ' ';
                (*size)--;
            }
        }
    } else {
        flags = precision;
        for (precision = 0; precision < flags && src[precision]; precision++)
            ;
        while (width-- > precision) {
            *out++ = ' ';
            (*size)--;
        }
        while (precision--) {
            *out++ = *src++;
            (*size)--;
        }
    }
    return out;
}

#if !TARGET_OS_MAC
/* the first match of `pattern', a text or a RegExp made before, in `text' */
unsigned char StringRegExp(const char *text, const char *pattern, ULong *start, ULong *end)
{
    int err;
    int flags;
    unsigned char ready;
    unsigned char found;
    regex_t regex;
    regmatch_t match[kNumMatches];

    found = 0;
    ready = 0;
    if (IsRegExp(pattern))
        ready = 1;
    else
        ASSERT_STATE_TEXT(!SystemCheckCallback(), "Unsafe operation from interrupt time");
    flags = REG_EXTENDED;
    if (start == 0 && end == 0)
        flags |= REG_NOSUB;
    if (start != 0)
        *start = 0;
    if (end != 0)
        *end = 0;
    if (ready) {
        MemoryCopy(&regex, pattern + kRegExpHead, sizeof(regex));
    } else {
        MemoryClear(&regex, sizeof(regex));
        if (regcomp(&regex, pattern, flags | REG_NEWLINE) != 0)
            goto done;
    }
    err = regexec(&regex, text, kNumMatches, match, 0);
    if (err != 0 && err != REG_NOMATCH)
        goto done;
    if (err == 0) {
        if (start != 0)
            *start = match[0].rm_so;
        if (end != 0)
            *end = match[0].rm_eo;
        found = 1;
    }
done:
    if (!ready)
        regfree(&regex);
    return found;
}
#endif
