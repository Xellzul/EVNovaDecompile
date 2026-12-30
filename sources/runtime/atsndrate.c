// COMPILE: -opt level=2,intrinsics,space -enum min -align 8 -Cpp_exceptions off
// COMPILER: mwccsym2 2.4.7 build 335 + MSL 2001
// COMPILE-WHY: AmbrosiaTools' line
/* 16.16 numbers for the sound driver's rates */

#include "burgertypes.h"
#include "burger.h"

#define kUFixedMax 0xffffffffUL

int32_t SInt32_To_SFix32(int32_t value)
{
    int32_t result;

    if (value > 0x7fff)
        result = kFixedMax;
    else if (value < -0x8000)
        result = kFixedMin;
    else
        result = value << 16;
    return result;
}

ULong UInt32_To_UFix32(ULong value)
{
    if (value > 0xffff)
        return kUFixedMax;
    return value << 16;
}

int32_t SFix32_To_SInt32(int32_t value)
{
    if (value >= 0) {
        value >>= 15;
        return (value + 1) >> 1;
    }
    return ((value >> 15) - 1) >> 1;
}

// FUNCTION: EVNOVA 0x00507d0b
ULong UFix32_To_UInt32(ULong rate)
{
    ULong result;

    result = ((rate >> 15) + 1) >> 1;
    return result;
}

/* multiply and divide saturate, and give 0 if either side is 0 */
// FUNCTION: EVNOVA 0x00507d16
ULong UFix32_Multiply(ULong ratio, ULong rate)
{
    unsigned long long a;
    unsigned long long b;
    unsigned long long product;
    ULong result;

    if (ratio != 0 && rate != 0) {
        a = ratio;
        b = rate;
        product = (a * b) >> kFixedShift;
        if (product > kUFixedMax)
            result = kUFixedMax;
        else
            result = product;
    } else
        result = 0;
    return result;
}

// FUNCTION: EVNOVA 0x00507d96
ULong UFix32_Divide(ULong device, ULong rate)
{
    unsigned long long a;
    unsigned long long b;
    unsigned long long quotient;
    ULong result;

    if (device != 0 && rate != 0) {
        a = device;
        b = rate;
        quotient = (a << kFixedShift) / b;
        if (quotient > kUFixedMax)
            result = kUFixedMax;
        else
            result = quotient;
    } else
        result = 0;
    return result;
}
