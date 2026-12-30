// COMPILE: -opt level=4,intrinsics,noieeefp -inline auto -align 4 -Cpp_exceptions off -proc pentium4 -lang c++ -bool off -str pool
// COMPILE-WHY: BurgerLib's line
// LINK: after atutf162; data EVNOVA 0x0057d388
/* BurgerLib FpFloatingPoint */

#include <math.h>
#include "burgertypes.h"
#include "burger.h"
#include "burgerfp.h"

#ifdef __cplusplus
extern "C" {
#endif

const ULongLong XDouble_Inf = 0x7ff0000000000000;
const ULongLong XDouble_Nan = 0x7fffffffffffffff;
const ULongLong XDouble_Min = 0x0010000000000000;
const ULongLong XDouble_Max = 0x7fefffffffffffff;
const Word32 XFloat_Inf = 0x7f800000;
const Word32 XFloat_Nan = 0x7fffffff;
const Word32 XFloat_Min = 0x00800000;
const Word32 XFloat_Max = 0x7f7fffff;

static const double kSqrtHalf = 0.70710677f;

float FloatATan2(float x, float y)
{
    if (x >= 0.0f) {
        if (y >= 0.0f) {
            if (y <= x) {
                if (y == 0.0f)
                    return 0.0f;
                return FAngleArray[FloatToInt(y / x * (float)TANTABLESIZE)];
            }
            return (float)(ANGLERANGE / 4) - FAngleArray[FloatToInt(x / y * (float)TANTABLESIZE)];
        }
        y = -y;
        if (y <= x)
            return (float)ANGLERANGE - FAngleArray[FloatToInt(y / x * (float)TANTABLESIZE)];
        return FAngleArray[FloatToInt(x / y * (float)TANTABLESIZE)] + (float)(ANGLERANGE * 3 / 4);
    }
    x = -x;
    if (y >= 0.0f) {
        if (y <= x)
            return (float)(ANGLERANGE / 2) - FAngleArray[FloatToInt(y / x * (float)TANTABLESIZE)];
        return FAngleArray[FloatToInt(x / y * (float)TANTABLESIZE)] + (float)(ANGLERANGE / 4);
    }
    y = -y;
    if (y <= x)
        return FAngleArray[FloatToInt(y / x * (float)TANTABLESIZE)] + (float)(ANGLERANGE / 2);
    return (float)(ANGLERANGE * 3 / 4) - FAngleArray[FloatToInt(x / y * (float)TANTABLESIZE)];
}

float Vector2DGetRadius(const Vector2D_t *Input)
{
    return sqrt(Input->x * Input->x + Input->y * Input->y);
}

void Vector3DFromFixedVector3D(Vector3D_t *Output, const FixedVector3D_t *Input)
{
    Output->x = FIXEDTOFLOAT(Input->x);
    Output->y = FIXEDTOFLOAT(Input->y);
    Output->z = FIXEDTOFLOAT(Input->z);
}

void Matrix3DSetFromQuat(Matrix3D_t *Output, const Quat_t *Input)
{
    float x, y, z, w;
    float x2, y2, z2;
    float xx, xy, xz, yy, yz, zz, wx, wy, wz;

    x = Input->x;
    y = Input->y;
    z = Input->z;
    w = Input->w;
    x2 = x * 2.0f;
    y2 = y * 2.0f;
    z2 = z * 2.0f;
    xx = x * x2;
    xy = x * y2;
    xz = x * z2;
    yy = y * y2;
    yz = y * z2;
    zz = z * z2;
    wx = w * x2;
    wy = w * y2;
    wz = w * z2;
    Output->x.x = 1.0f - yy - zz;
    Output->x.y = xy - wz;
    Output->x.z = xz + wy;
    Output->y.x = xy + wz;
    Output->y.y = 1.0f - xx - zz;
    Output->y.z = yz - wx;
    Output->z.x = xz - wy;
    Output->z.y = yz + wx;
    Output->z.z = 1.0f - xx - yy;
}

void EulerFromMatrix3D(Euler_t *Output, const Matrix3D_t *Input)
{
    float sinX, sq, cosX, recip, a, b;
    int angle;

    sinX = Input->y.z;
    sq = sinX * sinX;
    if (sq >= 1.0f) {
        if (sinX > 0.0f)
            Output->x = ANGLERANGE / 4;
        else
            Output->x = ANGLERANGE * 3 / 4;
        Output->y = 0;
        Output->z = ((int)FloatATan2(-Input->x.y, Input->x.x) - ANGLERANGE / 4) & ANGLEMASK;
        return;
    }
    cosX = SqrtFast(1.0f - sq);
    if (cosX == 0.0f) {
        recip = 1.0f;
    } else if (cosX < 1.0f) {
        recip = 1.0f / cosX;
    } else {
        cosX = 1.0f;
        recip = 1.0f;
    }
    if (cosX > kSqrtHalf) {
        angle = FloatArcSine(sinX) >> kFixedShift;
        if (cosX < 0.0f)
            angle = ANGLERANGE / 2 - angle;
    } else {
        angle = FloatArcCosine(cosX) >> kFixedShift;
        if (sinX <= 0.0f)
            angle = -angle;
    }
    Output->x = angle & ANGLEMASK;

    a = Input->z.z * recip;
    b = Input->x.z * recip;
    if (a > kSqrtHalf || a < -kSqrtHalf) {
        angle = FloatArcSine(b) >> kFixedShift;
        if (a < 0.0f)
            angle = ANGLERANGE / 2 - angle;
    } else {
        angle = FloatArcCosine(a) >> kFixedShift;
        if (b < 0.0f)
            angle = -angle;
    }
    Output->y = angle & ANGLEMASK;

    a = Input->y.y * recip;
    b = Input->y.x * recip;
    if (a > kSqrtHalf || a < -kSqrtHalf) {
        angle = FloatArcCosine(a) >> kFixedShift;
        if (b < 0.0f)
            angle = -angle;
    } else {
        angle = FloatArcSine(b) >> kFixedShift;
        if (a < 0.0f)
            angle = ANGLERANGE / 2 - angle;
    }
    Output->z = -angle & ANGLEMASK;
}

#ifdef __cplusplus
}
#endif
