/* RT3, the arithmetic of the license codes */
#include "rt3_private.h"

#define kNibble             0xf
#define RotateLeft(h, bits) ((unsigned long long)((h) >> (64 - (bits)) | (h) << (bits)))

/* a code holds the two weeks it was made in */
#define kPeriodStart    0x3a46d450  /* 2000-12-25 05:00 UTC */
#define kFirstPeriodEnd 0x3a500ecf  /* a week on, less a second */
#define kPeriodSeconds  1209600     /* two weeks */

unsigned char gRT3_EightBitToFiveBitChars[256];
unsigned short gRT3_CodeVersion = 0;
char gRT3_FiveBitToEightBitChars[32] = "23456789ABCDEFGHJKLMNPQRSTUVWXYZ";

// i386 0x000d477f ppc 0x000df500
void RT3_InitTables(void)
{
    static unsigned char gInited;
    unsigned long c;
    unsigned long i;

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

// i386 0x000d5412 ppc 0x000e0670
unsigned char RT3_GetTimePeriod(void)
{
    return RT3_CalcTimePeriod(TimerGetUTCSeconds());
}

// i386 0x000d47f6 ppc 0x000df5a0
unsigned char RT3_CalcTimePeriod(unsigned long seconds)
{
    return seconds > kFirstPeriodEnd ? (seconds - kPeriodStart) / kPeriodSeconds : 0;
}

// i386 0x000d481b ppc 0x000df5d4
void RT3_FixProductName(char *out, const char *src)
{
    char *start = out;

    while ((unsigned long)(out - start) < kTextSize - 1 && (*out = *src++) != 0) {
        if (*out >= 'a' && *out <= 'z')
            *out++ += 'A' - 'a';
        else if (*out >= 'A' && *out <= 'Z')
            out++;
        else if (*out >= '0' && *out <= '9')
            out++;
        else
            *out++ = '_';
    }
    if ((unsigned long)(out - start) == kTextSize - 1)
        *out = 0;
}

// i386 0x000d486d ppc 0x000df65c
void RT3_FixLicenseName(char *out, const char *src)
{
    char *start = out;
    unsigned long i;
    unsigned long digits;

    digits = 0;
    for (i = 0; src[i] != 0 && digits < kTextSize - 1 && !(src[i] >= 'a' && src[i] <= 'z')
         && !(src[i] >= 'A' && src[i] <= 'Z'); i++) {
        if (src[i] >= '0' && src[i] <= '9')
            out[digits++] = src[i];
    }
    if (gRT3_CodeVersion == kCodeVersion3Digits && src[i] == 0 && digits == 6) {
        out += digits;
    } else {
        while ((unsigned long)(out - start) < kTextSize - 1 && (*out = *src++) != 0) {
            if (*out >= 'a' && *out <= 'z')
                *out++ += 'A' - 'a';
            else if (*out >= 'A' && *out <= 'Z')
                out++;
        }
    }
    if ((unsigned long)(out - start) <= kTextSize - 1)
        *out = 0;
}

// i386 0x000d4931 ppc 0x000df774
unsigned long long RT3_CalcMainHash(const char *product, const char *name, long copies)
{
    unsigned long long h;
    unsigned long i;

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

// i386 0x000d4a65 ppc 0x000df88c
void RT3_LicenseCodeToText(unsigned long long code, char *text)
{
    unsigned long i;
    unsigned long n;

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

// i386 0x000d543e ppc 0x000e06c0
void RT3_LicenseTextToCode(const char *text, unsigned long long *code)
{
    unsigned long long value;
    unsigned char d;
    unsigned long digits;

    value = 0;
    RT3_InitTables();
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

// i386 0x000d4b00 ppc 0x000df944
unsigned long long RT3_LicenseCodeEnswizzle(unsigned short a, unsigned short b, unsigned short c, unsigned char flags)
{
    unsigned long long v;
    unsigned long sum;
    unsigned long k;
    unsigned long parity;
    unsigned long fold;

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

// i386 0x000d4f12 ppc 0x000dfc90
Boolean RT3_LicenseCodeDeswizzle(unsigned long long code, unsigned short *a, unsigned short *b, unsigned short *c,
                                 unsigned char *flags)
{
    unsigned long sum;
    unsigned long calc;
    unsigned long k;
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

// i386 0x000d5212 ppc 0x000e00e8
unsigned long RT3_CalcLicenseChecksum(unsigned long long code)
{
    unsigned long sum;
    unsigned long k;

    code &= 0x07ffffffffffffffULL;
    code >>= 3;
    sum = 0;
    for (k = 0; k < 57; k += 3)
        sum += code >> k & 7;
    return sum & 7;
}

// i386 0x000d5268 ppc 0x000e0148
unsigned long RT3_ExtractLicenseChecksum(unsigned long long code)
{
    return (unsigned long)code & 7;
}

// i386 0x000d5273 ppc 0x000e0150
unsigned long RT3_ExtractLicenseTimestamp(unsigned long long code)
{
    unsigned long r = 0;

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

// i386 0x000d5305 ppc 0x000e02bc
unsigned long RT3_ExtractLicenseBlock1(unsigned long long code)
{
    unsigned long r;

    r = 0;
    code >>= 3;
    code >>= 4;
    code >>= 1;
    code >>= 4;
    code >>= 1;
    r |= ((unsigned long)code & kNibble) << 8;
    code >>= 4;
    code >>= 4;
    code >>= 1;
    code >>= 4;
    code >>= 1;
    r |= ((unsigned long)code & kNibble) << 4;
    code >>= 4;
    code >>= 4;
    code >>= 1;
    code >>= 4;
    code >>= 1;
    r |= (unsigned long)code & kNibble;
    code >>= 4;
    code >>= 4;
    code >>= 1;
    code >>= 4;
    code >>= 1;
    r |= ((unsigned long)code & kNibble) << 12;
    return r;
}

// i386 0x000d5361 ppc 0x000e0418
unsigned long RT3_ExtractLicenseBlock2(unsigned long long code)
{
    unsigned long r;

    r = 0;
    code >>= 3;
    code >>= 4;
    code >>= 1;
    r |= ((unsigned long)code & kNibble) << 4;
    code >>= 4;
    code >>= 1;
    code >>= 4;
    code >>= 4;
    code >>= 1;
    r |= (unsigned long)code & kNibble;
    code >>= 4;
    code >>= 1;
    code >>= 4;
    code >>= 4;
    code >>= 1;
    r |= ((unsigned long)code & kNibble) << 12;
    code >>= 4;
    code >>= 1;
    code >>= 4;
    code >>= 4;
    code >>= 1;
    r |= ((unsigned long)code & kNibble) << 8;
    code >>= 4;
    code >>= 1;
    return r;
}

// i386 0x000d53bd ppc 0x000e0554
unsigned long RT3_ExtractLicenseBlock3(unsigned long long code)
{
    unsigned long r = 0;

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
