// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0
/* the rounding helpers of the shipyard and player-info stat displays, also used by the map borders */
#ifdef CEFIX

#include "cefix.h"

/* F29: to the accuracy of a float, then cut to a whole number. The parameter's type does the
   rounding, so a caller passes the product as it is. */
int32_t CE_TruncF32(float value)
{
    return value;
}

/* F15, F29: to the nearest whole number, halves to the even one */
int32_t CE_RoundD(double value)
{
    int32_t whole;
    double rest;

    whole = value;
    rest = value - whole;
    if (rest > 0.5 || (rest == 0.5 && (whole & 1) != 0))
        whole++;
    else if (rest < -0.5 || (rest == -0.5 && (whole & 1) != 0))
        whole--;
    return whole;
}

#endif
