// COMPILE: -opt level=4,intrinsics,noieeefp -inline auto -align 4 -Cpp_exceptions off -proc pentium4 -lang c++ -bool off -str pool
// COMPILE-WHY: BurgerLib's line
/* BurgerLib's FpFloatingPoint for Windows compilers: rounding and table lookups */

#include "burgertypes.h"
#include "burger.h"
#include "burgerfp.h"

#define kAbsMask        0x7fffffff
#define kIntMax         0x7fffffff
#define kExponentMask   0x7f000000
#define kNoFraction     0x4b000000               /* 2 to the 23rd as a float: no room for a fraction */
#define kIntOverflow    0x4f000000               /* 2 to the 31st */
#define SQRTTABLESIZE   1024
#define kFixedArcMax    0x02000000               /* a quarter circle */

extern Word32 BurgerSqrtTable[SQRTTABLESIZE];

static float Zero = 0.0f;
static float One = 1.0f;
static float Num1024 = 1024.0f;

typedef union FloatBits_t {
    float f;
    Word32 w;
} FloatBits_t;

/* The library has these in assembly; here they are in C. */
float SqrtFast(float Input)
{
    FloatBits_t Bits;

    Bits.f = Input;
    if (!(Bits.w & kAbsMask))
        return Zero;
    Bits.w = (BurgerSqrtTable[(Bits.w >> 14) & (SQRTTABLESIZE - 1)] + (Bits.w & kExponentMask)) >> 1;
    return Bits.f;
}

int FloatToInt(float Input)
{
    FloatBits_t Bits;

    Bits.f = Input;
    if ((int32_t)Bits.w >= kIntOverflow)
        return kIntMax;
    return (int)Input;
}

float CeilingFast(float Input)
{
    FloatBits_t Bits;
    float Whole;

    Bits.f = Input;
    if ((Bits.w & kAbsMask) >= kNoFraction)
        return Input;
    Whole = (float)(int)Input;
    if (Whole < Input)
        Whole += One;
    return Whole;
}

float FloorFast(float Input)
{
    FloatBits_t Bits;
    float Whole;

    Bits.f = Input;
    if ((Bits.w & kAbsMask) >= kNoFraction)
        return Input;
    Whole = (float)(int)Input;
    if (Whole > Input)
        Whole -= One;
    return Whole;
}

Fixed32 FloatArcCosine(float c)
{
    int Index;

    Index = (int)(c * Num1024);
    if (Index <= -(ANGLERANGE / 2))
        return kFixedArcMax * 2;
    if (Index >= ANGLERANGE / 2)
        return 0;
    return FixedArcCosineTable[Index + ANGLERANGE / 2];
}

Fixed32 FloatArcSine(float s)
{
    int Index;

    Index = (int)(s * Num1024);
    if (Index <= -(ANGLERANGE / 2))
        return kFixedArcMax * 3;
    if (Index >= ANGLERANGE / 2)
        return kFixedArcMax;
    return FixedArcSineTable[Index + ANGLERANGE / 2];
}
