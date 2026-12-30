// COMPILE: -opt level=4,intrinsics,noieeefp -inline auto -align 4 -Cpp_exceptions off -proc pentium4 -lang c++ -bool off -str pool
// COMPILE-WHY: BurgerLib's line

#include <string.h>
#include "burgertypes.h"
#include "burger.h"

#ifdef __cplusplus
extern "C" {
#endif

char NibbleToAsciiUC[] = "0123456789ABCDEF";

static const ULong kPow10[kMaxDigits] = {
    1UL, 10UL, 100UL, 1000UL, 10000UL,
    100000UL, 1000000UL, 10000000UL, 100000000UL, 1000000000UL
};

// WIN106: 0x00503390
char *LongWordToAscii2(Word32 Input, char *AsciiPtr, Word Printing)
{
    Word Digits;
    Word32 Place;
    Word Letter;

    Digits = Printing & kDigitMask;
    if (Digits == 0 || Digits >= kMaxDigits + 1)
        Digits = kMaxDigits;
    if (Digits < kMaxDigits)
        Input = Input % kPow10[Digits];
    do {
        --Digits;
        Place = kPow10[Digits];
        Letter = '0';
        while (Input >= Place) {
            Input = Input - Place;
            ++Letter;
        }
        if ((Printing & ASCIILEADINGZEROS) != 0 || Letter != '0' || Digits == 0) {
            Printing |= ASCIILEADINGZEROS;
            *AsciiPtr = Letter;
            ++AsciiPtr;
        }
    } while (Digits != 0);
    if ((Printing & ASCIINONULL) == 0)
        *AsciiPtr = 0;
    return AsciiPtr;
}

// WIN106: 0x00503420
char *longToAscii2(long Input, char *AsciiPtr, Word Printing)
{
    if (Input < 0) {
        Input = -Input;
        *AsciiPtr = '-';
        ++AsciiPtr;
    }
    return LongWordToAscii2(Input, AsciiPtr, Printing);
}

#define kMinusSign      1
#define kGotADigit      0x80

// WIN106: 0x00503450
Word32 AsciiToLongWord2(const char *AsciiPtr, char **DestPtr)
{
    Word32 Value;
    Word Flags;
    Word Base;
    Word Letter;
    const char *End;

    Base = 10;
    Flags = 0;
    End = AsciiPtr;
    for (;;) {
        Letter = (Word8)*AsciiPtr++;
        if (Letter == ' ' || Letter == '\t' || Letter == '+')
            continue;
        if (Letter == '-') {
            Flags ^= kMinusSign;
            continue;
        }
        if (Letter == '$') {
            Base = 16;
            continue;
        }
        break;
    }
    if (Letter == '0' && ((Letter = (Word8)*AsciiPtr) == 'X' || Letter == 'x')) {
        ++AsciiPtr;
        Base = 16;
    } else
        --AsciiPtr;

    Value = 0;
    for (;;) {
        Letter = (Word8)*AsciiPtr;
        if (Letter >= 'a' && Letter < 'z' + 1)
            Letter &= 0xdf;
        Letter -= '0';
        if (Letter >= 10) {
            if (Base == 10 || Letter < 'A' - '0' || Letter >= 'G' - '0') {
                if ((Flags & kMinusSign) != 0)
                    Value = -Value;
                if (DestPtr != 0) {
                    if ((Flags & kGotADigit) != 0) {
                        do {
                            Letter = (Word8)*End++;
                        } while (Letter == ' ' || Letter == '\t');
                        --End;
                    }
                    *DestPtr = (char *)End;
                }
                return Value;
            }
            Letter -= 'A' - '0' - 10;
        }
        Value = Value * Base + Letter;
        ++AsciiPtr;
        End = AsciiPtr;
        Flags |= kGotADigit;
    }
}

// WIN106: 0x00503550
char *LongWordToAsciiHex2(Word32 Input, char *AsciiPtr, Word Printing)
{
    Word Digits;
    Word Letter;

    Digits = Printing & kDigitMask;
    if (Digits == 0 || Digits >= kMaxHexDigits + 1)
        Digits = kMaxHexDigits;
    if (Digits < kMaxHexDigits)
        Input = Input << ((kMaxHexDigits - Digits) * 4);
    do {
        --Digits;
        Letter = Input >> 28;
        if ((Printing & ASCIILEADINGZEROS) != 0 || Letter != 0 || Digits == 0) {
            Printing |= ASCIILEADINGZEROS;
            *AsciiPtr = NibbleToAsciiUC[Letter];
            ++AsciiPtr;
        }
        Input = Input << 4;
    } while (Digits != 0);
    if ((Printing & ASCIINONULL) == 0)
        *AsciiPtr = 0;
    return AsciiPtr;
}

/* BUG: a string with no closing quote is read past its end */
// WIN106: 0x005035d0
char *(ParseQuotedString)(const char *Input, char *Output, Word OutputLength)
{
    Word Temp;
    Word Count;

    Count = 0;
    if (*Input == '"') {
        for (;;) {
            ++Input;
            Temp = (Word8)*Input;
            if (Temp == '\t')
                Temp = ' ';
            if (Temp == '"') {
                ++Input;
                if (*Input != '"')
                    break;
            }
            if (Count < OutputLength) {
                Output[Count] = Temp;
                ++Count;
            }
        }
    }
    if (OutputLength != 0) {
        if (Count == OutputLength)
            --Count;
        Output[Count] = 0;
    }
    return (char *)Input;
}

#ifdef __cplusplus
}
#endif
