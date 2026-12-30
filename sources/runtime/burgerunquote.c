// COMPILE: -opt level=4,intrinsics,noieeefp -inline auto -align 4 -Cpp_exceptions off -proc pentium4 -lang c++ -bool off -str pool
// COMPILE-WHY: BurgerLib's line
/* BurgerLib StStringManager */

#include "burgertypes.h"
#include "burger.h"

#ifdef __cplusplus
namespace Burger {
class Str {
public:
    static const char Empty[1];
};
}

const char Burger::Str::Empty[1];
#endif

#ifdef __cplusplus
extern "C" {
#endif

// FUNCTION: EVNOVA 0x004fbec0
void StripLeadingAndTrailingWhiteSpace(char *text)
{
#if NOVA_VER <= 10006
    char c;
    char *out;
    char *end;
#else
    char *end;
    Word c;
    char *out;
#endif

    end = text;
    c = (Word8)*text++;
    if (c == ' ' || c == '\t') {
        do {
            c = (Word8)*text++;
        } while (c == ' ' || c == '\t');
    }
    if (c != 0) {
        out = end;
        do {
            *out++ = c;
            if (c != ' ' && c != '\t')
                end = out;
            c = (Word8)*text++;
        } while (c != 0);
    }
    *end = c;
}

/* past the last '.', or the terminator when there is none */
// FUNCTION: EVNOVA 0x004fbf20
char *GetFileExtension(const char *name)
#if NOVA_VER <= 10006
{
    const char *p;
    char c;

    p = 0;
    c = *name;
    if (c != 0) {
        do {
            if (c == '.')
                p = name;
            ++name;
            c = *name;
        } while (c != 0);
    }
    if (p == 0)
        return (char *)name;
    return (char *)(p + 1);
}
#else
{
    Word c;
    const char *p;

    c = (Word8)*name;
    if (c != 0) {
        p = name;
        name = 0;
        do {
            ++p;
            if (c == '.')
                name = p;
            c = (Word8)*p;
        } while (c != 0);
        if (name == 0)
            name = p;
    }
    return (char *)name;
}
#endif

#if NOVA_VER > 10006 /* 1.0.6's is in win106/burgernumstr.c */
// FUNCTION: EVNOVA 0x004fbf50
char *ParseQuotedString(char *out, int32_t outSize, const char *src)
{
    int32_t room;
    uint32_t c;
    int32_t next;

    if (*src == '"') {
        room = outSize;
        if (room != 0)
            --room;
        for (;;) {
            ++src;
            c = (unsigned char)*src;
            if (c == '\t') {
                c = ' ';
            } else if (c == '"') {
                ++src;
                next = (unsigned char)*src;
                if (next != '"')
                    break;
            } else if (c == 0 || c == '\n') {
                break;
            } else if (c == '\r') {
                if (*src == '\n') /* BUG: this is the '\r' itself: never true */
                    ++src;
                break;
            }
            if (room != 0) {
                *out = c;
                ++out;
                room = room - 1;
            }
        }
    }
    if (outSize != 0)
        *out = 0;
    return (char *)src;
}

static const char NibbleToAsciiUC[16] = {
    '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'A', 'B', 'C', 'D', 'E', 'F'
};

static const ULong TensTable32[kMaxDigits] = {
    1UL, 10UL, 100UL, 1000UL, 10000UL,
    100000UL, 1000000UL, 10000000UL, 100000000UL, 1000000000UL
};
// FUNCTION: EVNOVA 0x004fbfe0
char *ToAscii(char *dst, ULong value, ULong flags)
{
    ULong digits;
    ULong place;
    ULong digit;

    digits = flags & kDigitMask;
    if (digits != 0 && digits < kMaxDigits)
        value = value % TensTable32[digits];
    else
        digits = kMaxDigits;

    --digits;
    while (digits != 0) {
        place = TensTable32[digits];
        digit = '0';
        if (value >= place) {
            flags = flags | kSawDigit;
            do {
                value = value - place;
                ++digit;
            } while (value >= place);
        }
        if ((flags & kSawDigit) != 0) {
            *dst = digit;
            ++dst;
        }
        --digits;
    }

    *dst = (value + '0');
    if ((flags & ASCIINONULL) == 0)
        dst[1] = 0;
    return dst + 1;
}

/* eight digits at most; the flags are ToAscii's */
// FUNCTION: EVNOVA 0x004fc080
char *ToAsciiHex(char *dst, ULong value, ULong flags)
{
    ULong digits;
    ULong nibble;

    digits = flags & kDigitMask;
    if (digits != 0 && digits < kMaxHexDigits)
        value = value << ((kMaxHexDigits - digits) * 4);
    else
        digits = kMaxHexDigits;

    while (--digits) {
        nibble = value >> 28;
        if ((flags & kSawDigit) != 0 || nibble != 0) {
            flags = flags | kSawDigit;
            *dst = NibbleToAsciiUC[nibble];
            ++dst;
        }
        value = value << 4;
    }

    *dst = NibbleToAsciiUC[value >> 28];
    if ((flags & ASCIINONULL) == 0)
        dst[1] = 0;
    return dst + 1;
}

#define Float_Inf  (*(const float *)&XFloat_Inf)
#define Float_Nan  (*(const float *)&XFloat_Nan)
#define Float_Min  (*(const float *)&XFloat_Min)
#define Float_Max  (*(const float *)&XFloat_Max)
#define Double_Inf (*(const double *)&XDouble_Inf)
#define Double_Nan (*(const double *)&XDouble_Nan)
#define Double_Min (*(const double *)&XDouble_Min)
#define Double_Max (*(const double *)&XDouble_Max)

static const float PowerOf10FltTable[6] = {
    1.0e1f, 1.0e2f, 1.0e4f, 1.0e8f, 1.0e16f, 1.0e32f
};

static const double PowerOf10DblTable[9] = {
    1.0e1, 1.0e2, 1.0e4, 1.0e8, 1.0e16, 1.0e32, 1.0e64, 1.0e128, 1.0e256
};

#define kFloatDigits   9
#define kDoubleDigits  18

float ToFloat(const char *pInput, const char **pDest)
{
    float Sign;
    float Result;
    Word c;
    Word uDigits;
    Word uPoint;
    Word uSeen;
    int iExp;
    int iValue;
    int iPlaces;
    Word i;
    const float *pPower;
    float Scale;
    Word8 Buffer[kFloatDigits];

    if (pDest != 0)
        *pDest = pInput;
    c = (Word8)*pInput++;
    while (c == ' ' || c == '\t')
        c = (Word8)*pInput++;
    Sign = 1.0f;
    if (c == '+') {
        c = (Word8)*pInput++;
    } else if (c == '-') {
        Sign = -1.0f;
        c = (Word8)*pInput++;
    }
    if (c == 'N' || c == 'n') {
        if ((pInput[0] == 'A' || pInput[0] == 'a') && (pInput[1] == 'N' || pInput[1] == 'n'))
            goto IsNan;
    } else if (c == 'I' || c == 'i') {
        /* BUG: "INF" is refused, only the lower-case 'f' is tested */
        if ((pInput[0] == 'N' || pInput[0] == 'n') && pInput[1] == 'f')
            goto IsInf;
    }

    uDigits = 0;
    uPoint = 0;
    uSeen = 0;
    for (;;) {
        if (c == '.') {
            if (uPoint != 0)
                break;
            uPoint = 1;
        } else if (c - '0' < 10) {
            uSeen = 1;
            if (uPoint != 0)
                ++uPoint;
            if (uDigits != 0 || c != '0') {
                if (uDigits < kFloatDigits)
                    Buffer[uDigits] = c - '0';
                ++uDigits;
            }
        } else {
            break;
        }
        c = (Word8)*pInput++;
    }
    if (uSeen == 0)
        return 0.0f;

    iExp = 0;
    if (c == 'e' || c == 'E') {
        const char *pExp;
        Word uNegative;

        pExp = pInput + 1;
        uNegative = 0;
        c = (Word8)*pInput;
        if (c == '+') {
            c = (Word8)*pExp++;
        } else if (c == '-') {
            uNegative = 1;
            c = (Word8)*pExp++;
        }
        c = c - '0';
        if (c < 10) {
            do {
                if (iExp < 100)
                    iExp = iExp * 10 + c;
                c = (Word8)*pExp++ - '0';
            } while (c < 10);
            pInput = pExp;
            if (uNegative != 0)
                iExp = -iExp;
        }
    }
    if (pDest != 0)
        *pDest = pInput - 1;

    if (uPoint != 0)
        iExp -= uPoint - 1;
    if (uDigits > kFloatDigits) {
        iExp += uDigits - kFloatDigits;
        uDigits = kFloatDigits;
    }
    while (uDigits != 0 && Buffer[uDigits - 1] == 0) {
        ++iExp;
        --uDigits;
    }
    if (uDigits == 0)
        return 0.0f;

    iValue = 0;
    for (i = 0; i < uDigits; ++i)
        iValue = iValue * 10 + Buffer[i];
    Result = iValue;

    if (iExp > 0) {
        iPlaces = iExp;
        if (iPlaces >= 38) {
            Result *= 1.0e38f;
            iPlaces -= 38;
        }
        if (iPlaces != 0) {
            Scale = 1.0f;
            pPower = PowerOf10FltTable;
            do {
                if (iPlaces & 1)
                    Scale *= *pPower;
                ++pPower;
                iPlaces >>= 1;
            } while (iPlaces != 0);
            Result *= Scale;
        }
    } else if (iExp < 0) {
        iPlaces = -iExp;
        if (iPlaces >= 38) {
            Result /= 1.0e38f;
            iPlaces -= 38;
        }
        if (iPlaces != 0) {
            Scale = 1.0f;
            pPower = PowerOf10FltTable;
            do {
                if (iPlaces & 1)
                    Scale *= *pPower;
                ++pPower;
                iPlaces >>= 1;
            } while (iPlaces != 0);
            Result /= Scale;
        }
    }

    iExp += uDigits;
    if (iExp > 39)
        Result = Float_Max;
    else if (iExp < -37)
        Result = Float_Min;
    return Result * Sign;

IsNan:
    Result = Float_Nan;
    if (Sign < 0.0f)
        Result = -Result;
    if (pDest != 0)
        *pDest = pInput + 2;
    return Result;

IsInf:
    Result = Float_Inf * Sign;
    if (pDest != 0)
        *pDest = pInput + 2;
    return Result;
}

double ToDouble(const char *pInput, const char **pDest)
{
    double Sign;
    double Result;
    Word c;
    Word uDigits;
    Word uPoint;
    Word uSeen;
    int iExp;
    int iHigh;
    int iLow;
    int iPlaces;
    Word i;
    const double *pPower;
    double Scale;
    Word8 Buffer[kDoubleDigits];

    if (pDest != 0)
        *pDest = pInput;
    c = (Word8)*pInput++;
    while (c == ' ' || c == '\t')
        c = (Word8)*pInput++;
    Sign = 1.0;
    if (c == '+') {
        c = (Word8)*pInput++;
    } else if (c == '-') {
        Sign = -1.0;
        c = (Word8)*pInput++;
    }
    if (c == 'N' || c == 'n') {
        if ((pInput[0] == 'A' || pInput[0] == 'a') && (pInput[1] == 'N' || pInput[1] == 'n')) {
            Result = Double_Nan;
            if (Sign < 0.0)
                Result = -Result;
            if (pDest != 0)
                *pDest = pInput + 2;
            return Result;
        }
    } else if (c == 'I' || c == 'i') {
        /* BUG: "INF" is refused, only the lower-case 'f' is tested */
        if ((pInput[0] == 'N' || pInput[0] == 'n') && pInput[1] == 'f') {
            Result = Double_Inf * Sign;
            if (pDest != 0)
                *pDest = pInput + 2;
            return Result;
        }
    }

    uDigits = 0;
    uPoint = 0;
    uSeen = 0;
    for (;;) {
        if (c == '.') {
            if (uPoint != 0)
                break;
            uPoint = 1;
        } else if (c - '0' < 10) {
            uSeen = 1;
            if (uPoint != 0)
                ++uPoint;
            if (uDigits != 0 || c != '0') {
                if (uDigits < kDoubleDigits)
                    Buffer[uDigits] = c - '0';
                ++uDigits;
            }
        } else {
            break;
        }
        c = (Word8)*pInput++;
    }
    if (uSeen == 0)
        return 0.0;

    iExp = 0;
    if (c == 'e' || c == 'E') {
        const char *pExp;
        Word uNegative;

        pExp = pInput + 1;
        uNegative = 0;
        c = (Word8)*pInput;
        if (c == '+') {
            c = (Word8)*pExp++;
        } else if (c == '-') {
            uNegative = 1;
            c = (Word8)*pExp++;
        }
        c = c - '0';
        if (c < 10) {
            do {
                if (iExp < 1000)
                    iExp = iExp * 10 + c;
                c = (Word8)*pExp++ - '0';
            } while (c < 10);
            pInput = pExp;
            if (uNegative != 0)
                iExp = -iExp;
        }
    }
    if (pDest != 0)
        *pDest = pInput - 1;

    if (uPoint != 0)
        iExp -= uPoint - 1;
    if (uDigits > kDoubleDigits) {
        iExp += uDigits - kDoubleDigits;
        uDigits = kDoubleDigits;
    }
    while (uDigits != 0 && Buffer[uDigits - 1] == 0) {
        ++iExp;
        --uDigits;
    }
    if (uDigits == 0)
        return 0.0;

    iHigh = 0;
    iLow = 0;
    for (i = 0; i < uDigits; ++i) {
        if (uDigits - i > kFloatDigits)
            iHigh = iHigh * 10 + Buffer[i];
        else
            iLow = iLow * 10 + Buffer[i];
    }
    Result = iHigh * 1.0e9 + iLow;

    if (iExp > 0) {
        iPlaces = iExp;
        if (iPlaces >= 308) {
            Result *= 1.0e308;
            iPlaces -= 308;
        }
        if (iPlaces != 0) {
            Scale = 1.0;
            pPower = PowerOf10DblTable;
            do {
                if (iPlaces & 1)
                    Scale *= *pPower;
                ++pPower;
                iPlaces >>= 1;
            } while (iPlaces != 0);
            Result *= Scale;
        }
    } else if (iExp < 0) {
        iPlaces = -iExp;
        if (iPlaces >= 308) {
            Result /= 1.0e308;
            iPlaces -= 308;
        }
        if (iPlaces != 0) {
            Scale = 1.0;
            pPower = PowerOf10DblTable;
            do {
                if (iPlaces & 1)
                    Scale *= *pPower;
                ++pPower;
                iPlaces >>= 1;
            } while (iPlaces != 0);
            Result /= Scale;
        }
    }

    iExp += uDigits;
    if (iExp > 309)
        Result = Double_Max;
    else if (iExp < -307)
        Result = Double_Min;
    return Result * Sign;
}
#endif

// FUNCTION: EVNOVA 0x004fc120
char *StrCopy(const char *Input)
{
    Word length;
    char *copy;

#if NOVA_VER <= 10006
    if (Input != 0) {
        length = strlen(Input) + 1;
        copy = (char *)AllocAPointer(length);
        if (copy != 0) {
            memcpy(copy, Input, length);
            return copy;
        }
    }
    return 0;
#else
    length = strlen(Input) + 1;
    copy = (char *)AllocAPointer(length);
    if (copy != 0)
        memcpy(copy, Input, length);
    return copy;
#endif
}

#if NOVA_VER > 10006 /* 1.0.6's are in win106/clstdlib.c */
/* cut off at 255 characters */
// FUNCTION: EVNOVA 0x004fc170
void CStr2PStr(char *DestPtr, const char *SrcPtr)
{
    ULong c;
    ULong len;
    ULong next;
    char *out;

    len = 0;
    out = DestPtr + 1;
    c = (unsigned char)*SrcPtr++;
    while (c != 0) {
        next = (unsigned char)*SrcPtr++;
        *out++ = c;
        if (++len >= kPascalMaxLen)
            break;
        c = next;
    }
    DestPtr[0] = len;
}

// FUNCTION: EVNOVA 0x004fc1c0
void PStr2CStr(char *DestPtr, const unsigned char *SrcPtr)
{
    uint32_t len;

    len = *SrcPtr;
    ++SrcPtr;
    while (len != 0) {
        *DestPtr = *SrcPtr;
        ++SrcPtr;
        ++DestPtr;
        --len;
    }
    *DestPtr = 0;
}
#endif

// FUNCTION: EVNOVA 0x004fc1f0
Handle StrCopyHandle(const char *Input)
{
    Word length;
    Handle handle;

    if (Input != 0) {
        length = strlen(Input) + 1;
        handle = (Handle)AllocAHandle2(length, 0);
        if (handle != 0) {
            memcpy(*handle, Input, length);
            return handle;
        }
    }
    return 0;
}

#ifdef __cplusplus
}
#endif
