// COMPILE: -opt level=2,speed -inline auto,deferred -enum min -align 8 -Cpp_exceptions off
// COMPILER: mwccsym2 2.4.7 build 335 + MSL 2001
// COMPILE-WHY: RT3's line: that of AmbrosiaTools' sound part with -inline auto,deferred
/* RT3, the arithmetic of the license codes */

#if NOVA_VER > 10010
/* burger.h stays out: gcc hashes the number of gInited, which counts the declarations in front of it */
#include "../mac/rt3/rt3_mac.h"
extern ULong TimerGetUTCSeconds(void);
#else
#include "rt3.h"
#endif

#define kNibble             0xf
#define RotateLeft(h, bits) ((ULongLong)((h) >> (64 - (bits)) | (h) << (bits)))

/* mac 1.0.0 to 1.0.2 have this in reg_tool_3.c's object, the tables near its head, the rest at its end */
#ifndef RT3_TABLES
#define RT3_TABLES
#if NOVA_VER > 10010
#define kPeriodStart        0x3a46d450 /* 2000-12-25 05:00 UTC */
#define kFirstPeriodEnd     0x3a500ecf /* a week on, less a second */
#define kPeriodSeconds      1209600    /* two weeks */

unsigned char gRT3_EightBitToFiveBitChars[256];
unsigned short gRT3_CodeVersion = 0;
char gRT3_FiveBitToEightBitChars[32] = "23456789ABCDEFGHJKLMNPQRSTUVWXYZ";
#else
static unsigned char gRT3_EightBitToFiveBitChars[256]; /* 0x00865751 */
static char gRT3_FiveBitToEightBitChars[32] = "23456789ABCDEFGHJKLMNPQRSTUVWXYZ";
#endif

// FUNCTION: EVNOVA 0x004d5cd0
// MAC: _RT3_InitTables i386 0x000d477f ppc 0x000df500
#if NOVA_VER <= 10010
static void _RT3_TableInit(void)
#else
void RT3_InitTables(void)
#endif
{
    static unsigned char gInited; /* 0x00865750 */
    ULong c;
    ULong i;

    if (gInited == 0) {
        for (c = 0; c < 256; c++) {
            gRT3_EightBitToFiveBitChars[c] = kNoDigit;
            for (i = 0; i < 32; i++) {
                if (c == gRT3_FiveBitToEightBitChars[i])
                    gRT3_EightBitToFiveBitChars[c] = i;
            }
        }
        for (c = 'a'; c <= 'z'; c++)
            gRT3_EightBitToFiveBitChars[c] = gRT3_EightBitToFiveBitChars[c - ('a' - 'A')];
        gInited = 1;
    }
}
#endif

#ifndef RT3_ONLY_TABLES
#if NOVA_VER > 10010
// MAC: _RT3_GetTimePeriod i386 0x000d5412 ppc 0x000e0670
unsigned char RT3_GetTimePeriod(void)
{
    return RT3_CalcTimePeriod(TimerGetUTCSeconds());
}

// MAC: _RT3_CalcTimePeriod i386 0x000d47f6 ppc 0x000df5a0
AT_FUNC unsigned char RT3_CalcTimePeriod(ULong seconds)
{
    return seconds > kFirstPeriodEnd ? (seconds - kPeriodStart) / kPeriodSeconds : 0;
}

// MAC: _RT3_FixProductName i386 0x000d481b ppc 0x000df5d4
AT_FUNC void RT3_FixProductName(char *out, const char *src)
{
    char *start = out;

    while ((ULong)(out - start) < kTextSize - 1 && (*out = *src++) != 0) {
        if (*out >= 'a' && *out <= 'z')
            *out++ += 'A' - 'a';
        else if (*out >= 'A' && *out <= 'Z')
            out++;
        else if (*out >= '0' && *out <= '9')
            out++;
        else
            *out++ = '_';
    }
    if ((ULong)(out - start) == kTextSize - 1)
        *out = 0;
}

// MAC: _RT3_FixLicenseName i386 0x000d486d ppc 0x000df65c
AT_FUNC void RT3_FixLicenseName(char *out, const char *src)
{
    char *start = out;
    ULong i;
    ULong digits;

    digits = 0;
    for (i = 0; src[i] != 0 && digits < kTextSize - 1 && !(src[i] >= 'a' && src[i] <= 'z')
         && !(src[i] >= 'A' && src[i] <= 'Z'); i++) {
        if (src[i] >= '0' && src[i] <= '9')
            out[digits++] = src[i];
    }
    if (gRT3_CodeVersion == kCodeVersion3Digits && src[i] == 0 && digits == 6) {
        out += digits;
    } else {
        while ((ULong)(out - start) < kTextSize - 1 && (*out = *src++) != 0) {
            if (*out >= 'a' && *out <= 'z')
                *out++ += 'A' - 'a';
            else if (*out >= 'A' && *out <= 'Z')
                out++;
        }
    }
    if ((ULong)(out - start) <= kTextSize - 1)
        *out = 0;
}
#else
/* upper-case letters only, at most 255 */
// FUNCTION: EVNOVA 0x004d5c80
AT_FUNC void RT3_FixLicenseName(char *out, char *src)
{
    char *start = out;

    while ((ULong)(out - start) < kTextSize - 1 && (*out = *src++) != 0) {
        if (*out >= 'a' && *out <= 'z')
            *out++ += 'A' - 'a';
        else if (*out >= 'A' && *out <= 'Z')
            out++;
    }
    if ((ULong)(out - start) == kTextSize - 1)
        *out = 0;
}
#endif

// FUNCTION: EVNOVA 0x004d5b10
// MAC: _RT3_CalcMainHash i386 0x000d4931 ppc 0x000df774
AT_FUNC ULongLong RT3_CalcMainHash(const char *product, const char *name, int32_t copies)
{
    ULongLong h;
    ULong i;

    h = 0;
    i = 0;
    while (*product != 0) {
        h = RotateLeft(h, 4);
        h ^= *product;
        h = RotateLeft(h, 1);
        h ^= (copies * (i + 7));
        product++;
        i++;
    }
    i = 0;
    while (*name != 0) {
        h = RotateLeft(h, 3);
        h ^= *name;
        h = RotateLeft(h, 1);
        h ^= (copies * (i + 13) * 3);
        name++;
        i++;
    }
    if (!h)
        h = 1;
    h &= 0x0fffffffffffffffULL;
    return h;
}

// MAC: _RT3_LicenseCodeToText i386 0x000d4a65 ppc 0x000df88c
AT_FUNC void RT3_LicenseCodeToText(ULongLong code, char *text)
{
    ULong i;
    ULong n;

    if (text != 0) {
        code &= 0x0fffffffffffffffULL;
        n = 4;
        i = 0;
        do {
            *text++ = gRT3_FiveBitToEightBitChars[(code >> (55 - i * 5)) & 0x1f];
            if (--n == 0) {
                *text++ = i < kCodeDigits - 1 ? '-' : 0;
                n = 4;
            }
        } while (++i < kCodeDigits);
    }
}

// FUNCTION: EVNOVA 0x004d5a70
// MAC: _RT3_LicenseTextToCode i386 0x000d543e ppc 0x000e06c0
AT_FUNC void RT3_LicenseTextToCode(const char *text, ULongLong *code)
{
    ULongLong value;
    unsigned char d;
    ULong digits;

    value = 0;
#if NOVA_VER > 10010
    RT3_InitTables();
#else
    _RT3_TableInit();
#endif
    if (text && code) { /* BUG: code is written through below all the same */
        for (digits = 0; digits < kCodeDigits && *text != 0; text++) {
            d = gRT3_EightBitToFiveBitChars[*(const unsigned char *)text];
            if (d != kNoDigit) {
                value = value << kCodeBits | d;
                digits++;
            }
        }
    }
    *code = value;
}

#if NOVA_VER > 10010
// MAC: _RT3_LicenseCodeEnswizzle i386 0x000d4b00 ppc 0x000df944
ULongLong RT3_LicenseCodeEnswizzle(unsigned short a, unsigned short b, unsigned short c, unsigned char flags)
{
    ULongLong v;
    ULong sum;
    ULong k;
    ULong parity;
    ULong fold;

    v = a >> 12 & 0xf;
    v <<= 1;
    v |= flags & 1;
    v <<= 4;
    v |= b >> 8 & 0xf;
    v <<= 1;
    v |= flags >> 1 & 1;
    v <<= 4;
    v |= c >> 4 & 0xf;
    v <<= 4;
    v |= a & 0xf;
    v <<= 1;
    v |= flags >> 2 & 1;
    v <<= 4;
    v |= b >> 12 & 0xf;
    v <<= 1;
    v |= flags >> 3 & 1;
    v <<= 4;
    v |= c >> 8 & 0xf;
    v <<= 4;
    v |= a >> 4 & 0xf;
    v <<= 1;
    v |= flags >> 4 & 1;
    v <<= 4;
    v |= b & 0xf;
    v <<= 1;
    v |= flags >> 5 & 1;
    v <<= 4;
    v |= c >> 12 & 0xf;
    v <<= 4;
    v |= a >> 8 & 0xf;
    v <<= 1;
    v |= flags >> 6 & 1;
    v <<= 4;
    v |= b >> 4 & 0xf;
    v <<= 1;
    v |= flags >> 7 & 1;
    v <<= 4;
    v |= c & 0xf;
    sum = 0;
    for (k = 0; k < 57; k += 3)
        sum += v >> k & 7;
    sum &= 7;
    v <<= 3;
    v |= sum;
    parity = 1;
    fold = (v >> 32) ^ v;
    while (fold != 0) {
        fold &= fold - 1;
        parity = 1 - parity;
    }
    if (parity != 0)
        v |= 0x0800000000000000ULL;
    return v;
}

// MAC: _RT3_LicenseCodeDeswizzle i386 0x000d4f12 ppc 0x000dfc90
Boolean RT3_LicenseCodeDeswizzle(ULongLong code, unsigned short *a, unsigned short *b, unsigned short *c,
                                 unsigned char *flags)
{
    ULong sum;
    ULong calc;
    ULong k;
    Boolean valid = false;

    if (a != 0)
        *a = 0;
    if (b != 0)
        *b = 0;
    if (c != 0)
        *c = 0;
    if (flags != 0)
        *flags = 0;
    sum = code & 7;
    code &= 0x07ffffffffffffffULL;
    code >>= 3;
    calc = 0;
    for (k = 0; k < 57; k += 3)
        calc += code >> k & 7;
    if (sum == (calc & 7))
        valid = true;
    if (valid) {
        if (c != 0)
            *c |= code & 0xf;
        code >>= 4;
        if (flags != 0)
            *flags |= (code & 1) << 7;
        code >>= 1;
        if (b != 0)
            *b |= (code & 0xf) << 4;
        code >>= 4;
        if (flags != 0)
            *flags |= (code & 1) << 6;
        code >>= 1;
        if (a != 0)
            *a |= (code & 0xf) << 8;
        code >>= 4;
        if (c != 0)
            *c |= (code & 0xf) << 12;
        code >>= 4;
        if (flags != 0)
            *flags |= (code & 1) << 5;
        code >>= 1;
        if (b != 0)
            *b |= code & 0xf;
        code >>= 4;
        if (flags != 0)
            *flags |= (code & 1) << 4;
        code >>= 1;
        if (a != 0)
            *a |= (code & 0xf) << 4;
        code >>= 4;
        if (c != 0)
            *c |= (code & 0xf) << 8;
        code >>= 4;
        if (flags != 0)
            *flags |= (code & 1) << 3;
        code >>= 1;
        if (b != 0)
            *b |= (code & 0xf) << 12;
        code >>= 4;
        if (flags != 0)
            *flags |= (code & 1) << 2;
        code >>= 1;
        if (a != 0)
            *a |= code & 0xf;
        code >>= 4;
        if (c != 0)
            *c |= (code & 0xf) << 4;
        code >>= 4;
        if (flags != 0)
            *flags |= (code & 1) << 1;
        code >>= 1;
        if (b != 0)
            *b |= (code & 0xf) << 8;
        code >>= 4;
        if (flags != 0)
            *flags |= code & 1;
        code >>= 1;
        if (a != 0)
            *a |= (code & 0xf) << 12;
    } else {
        if (a != 0)
            *a = 0x79b7;
        if (b != 0)
            *b = 0x77b9;
        if (c != 0)
            *c = 0x7033;
        if (flags != 0)
            *flags = 0;
    }
    return valid;
}

// MAC: _RT3_CalcLicenseChecksum i386 0x000d5212 ppc 0x000e00e8
ULong RT3_CalcLicenseChecksum(ULongLong code)
{
    ULong sum;
    ULong k;

    code &= 0x07ffffffffffffffULL;
    code >>= 3;
    sum = 0;
    for (k = 0; k < 57; k += 3)
        sum += code >> k & 7;
    return sum & 7;
}

// MAC: _RT3_ExtractLicenseChecksum i386 0x000d5268 ppc 0x000e0148
ULong RT3_ExtractLicenseChecksum(ULongLong code)
{
    return (ULong)code & 7;
}

// MAC: _RT3_ExtractLicenseTimestamp i386 0x000d5273 ppc 0x000e0150
ULong RT3_ExtractLicenseTimestamp(ULongLong code)
{
    ULong r = 0;

    code >>= 3;
    code >>= 4;
    r |= (code & 1) << 7;
    code >>= 1;
    code >>= 4;
    r |= (code & 1) << 6;
    code >>= 1;
    code >>= 4;
    code >>= 4;
    r |= (code & 1) << 5;
    code >>= 1;
    code >>= 4;
    r |= (code & 1) << 4;
    code >>= 1;
    code >>= 4;
    code >>= 4;
    r |= (code & 1) << 3;
    code >>= 1;
    code >>= 4;
    r |= (code & 1) << 2;
    code >>= 1;
    code >>= 4;
    code >>= 4;
    r |= (code & 1) << 1;
    code >>= 1;
    code >>= 4;
    r |= code & 1;
    return r;
}
#endif

// FUNCTION: EVNOVA 0x004d5a00
// MAC: _RT3_ExtractLicenseBlock1 i386 0x000d5305 ppc 0x000e02bc
AT_FUNC ULong RT3_ExtractLicenseBlock1(ULongLong code)
{
    ULong r;

    r = 0;
    code >>= 3;
    code >>= 4;
    code >>= 1;
    code >>= 4;
    code >>= 1;
    r |= ((ULong)code & kNibble) << 8;
    code >>= 4;
    code >>= 4;
    code >>= 1;
    code >>= 4;
    code >>= 1;
    r |= ((ULong)code & kNibble) << 4;
    code >>= 4;
    code >>= 4;
    code >>= 1;
    code >>= 4;
    code >>= 1;
    r |= (ULong)code & kNibble;
    code >>= 4;
    code >>= 4;
    code >>= 1;
    code >>= 4;
    code >>= 1;
    r |= ((ULong)code & kNibble) << 12;
    return r;
}

// FUNCTION: EVNOVA 0x004d5990
// MAC: _RT3_ExtractLicenseBlock2 i386 0x000d5361 ppc 0x000e0418
AT_FUNC ULong RT3_ExtractLicenseBlock2(ULongLong code)
{
    ULong r;

    r = 0;
    code >>= 3;
    code >>= 4;
    code >>= 1;
    r |= ((ULong)code & kNibble) << 4;
    code >>= 4;
    code >>= 1;
    code >>= 4;
    code >>= 4;
    code >>= 1;
    r |= (ULong)code & kNibble;
    code >>= 4;
    code >>= 1;
    code >>= 4;
    code >>= 4;
    code >>= 1;
    r |= ((ULong)code & kNibble) << 12;
    code >>= 4;
    code >>= 1;
    code >>= 4;
    code >>= 4;
    code >>= 1;
    r |= ((ULong)code & kNibble) << 8;
    code >>= 4;
    code >>= 1;
    return r;
}

#if NOVA_VER > 10010
// MAC: _RT3_ExtractLicenseBlock3 i386 0x000d53bd ppc 0x000e0554
ULong RT3_ExtractLicenseBlock3(ULongLong code)
{
    ULong r = 0;

    code >>= 3;
    r |= code & 0xf;
    code >>= 4;
    code >>= 1;
    code >>= 4;
    code >>= 1;
    code >>= 4;
    r |= (code & 0xf) << 12;
    code >>= 4;
    code >>= 1;
    code >>= 4;
    code >>= 1;
    code >>= 4;
    r |= (code & 0xf) << 8;
    code >>= 4;
    code >>= 1;
    code >>= 4;
    code >>= 1;
    code >>= 4;
    r |= (code & 0xf) << 4;
    return r;
}
#endif
#endif
