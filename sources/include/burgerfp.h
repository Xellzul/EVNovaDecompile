/* BurgerLib's vectors, angles and fixed point numbers */
#ifndef BURGERFP_H
#define BURGERFP_H

#include "burgertypes.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef int32_t Fixed32;                         /* 16.16 */

#define FIXEDTOFLOAT(x) (float)((x) * (1.0f / 65536.0f))

typedef struct Vector2D_t {
    float x, y;
} Vector2D_t;

typedef struct Vector3D_t {
    float x, y, z;
} Vector3D_t;

typedef struct Matrix3D_t {
    Vector3D_t x, y, z;
} Matrix3D_t;

typedef struct Quat_t {
    float x, y, z, w;
} Quat_t;

typedef struct Euler_t {
    int x, y, z;
} Euler_t;

typedef struct FixedVector3D_t {
    Fixed32 x, y, z;
} FixedVector3D_t;

#define ANGLERANGE 2048                          /* a full circle */
#define ANGLEMASK (ANGLERANGE - 1)
#define TANTABLESIZE 2048
#define FLOATRECIPTABLESIZE 1024

extern float FAngleArray[TANTABLESIZE + 1];
extern Fixed32 FixedArcCosineTable[ANGLERANGE + 1];
extern Fixed32 FixedArcSineTable[ANGLERANGE + 1];
extern float FloatRecipTable[FLOATRECIPTABLESIZE];

extern float SqrtFast(float Input);
extern float CeilingFast(float Input);
extern float FloorFast(float Input);
extern int FloatToInt(float Input);
extern Fixed32 FloatArcCosine(float c);
extern Fixed32 FloatArcSine(float s);

#ifdef __cplusplus
}
#endif

#endif
