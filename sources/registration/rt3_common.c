/* RT3, the arithmetic of the license codes */

#include "rt3.h"

#define kNibble             0xf
#define RotateLeft(h, bits) ((ULongLong)((h) >> (64 - (bits)) | (h) << (bits)))

static unsigned char gRT3_EightBitToFiveBitChars[256]; /* 0x00865751 */
static char gRT3_FiveBitToEightBitChars[32] = "23456789ABCDEFGHJKLMNPQRSTUVWXYZ";

// FUNCTION: EVNOVA 0x004d5cd0
static void _RT3_TableInit(void)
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

/* upper-case letters only, at most 255 */
// FUNCTION: EVNOVA 0x004d5c80
void RT3_FixLicenseName(char *out, char *src)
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

// FUNCTION: EVNOVA 0x004d5b10
ULongLong RT3_CalcMainHash(const char *product, const char *name, int32_t copies)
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

void RT3_LicenseCodeToText(ULongLong code, char *text)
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
void RT3_LicenseTextToCode(const char *text, ULongLong *code)
{
    ULongLong value;
    unsigned char d;
    ULong digits;

    value = 0;
    _RT3_TableInit();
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

// FUNCTION: EVNOVA 0x004d5a00
ULong RT3_ExtractLicenseBlock1(ULongLong code)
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
ULong RT3_ExtractLicenseBlock2(ULongLong code)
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
