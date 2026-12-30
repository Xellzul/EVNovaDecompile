/* sine and cosine by table; the functions return through trigResult */
#include "game.h"
#include "space.h"

#define kDegToRad 0.01745329
#define kRadToDeg 57.2957795

/* tableArcTan holds the angles of the tangents 0, 0.01, 0.02 .. */
#define kArctanStep  0.01
#define kArctanScale 100.0f
#define kArctanLast  1023

float tableSin[kFullCircle];
float tableCos[kFullCircle];
float tableTan[kFullCircle];
float trigResult;
short tableArcTan[kArctanLast + 1];

// i386 0x00025828 ppc 0x00029e50
void BuildTrigTable(void)
{
    long i;
    double ang;
    double val;
    double slope;

    for (i = 0; i <= kFullCircle - 1; i++) {
        ang = (float)((float)i * kDegToRad);
        tableSin[i] = sin(ang);
        tableCos[i] = cos(ang);
        tableTan[i] = tan(ang);
    }
    for (i = 0; i <= kArctanLast; i++) {
        slope = i * kArctanStep;
        val = atan(slope);
        val *= kRadToDeg;
        tableArcTan[i] = val;
    }
}

// i386 0x0002590a ppc 0x00029fa0
void TableSin(short angle)
{
    while (angle < 0)
        angle += kFullCircle;
    while (angle >= kFullCircle)
        angle -= kFullCircle;
    trigResult = tableSin[angle];
}

// i386 0x0002593c ppc 0x00029fe8
void TableCos(short angle)
{
    while (angle < 0)
        angle += kFullCircle;
    while (angle >= kFullCircle)
        angle -= kFullCircle;
    trigResult = tableCos[angle];
}

/* unused */
// i386 0x0002596e ppc 0x0002a030
void TableTan(short angle)
{
    while (angle < 0)
        angle += kFullCircle;
    while (angle >= kFullCircle)
        angle -= kFullCircle;
    trigResult = tableTan[angle];
}

// i386 0x000259a0 ppc 0x0002a078
short TableArcTan(float dx, float dy)
{
    float ratio;
    float ax;
    float ay;
    short idx;
    short ang;

    if (dx == 0.0 && dy == 0.0)
        return 0;

    if (dx < 0.0)
        ax = dx * -1.0;
    else
        ax = dx;
    if (dy < 0.0)
        ay = dy * -1.0;
    else
        ay = dy;
    if (ax < ay)
        ratio = ax / ay;
    else
        ratio = ay / ax;
    if (ratio < 0.0f)
        ratio = -ratio;

    idx = ratio * kArctanScale;
    if (idx < 0)
        idx = 0;
    if (idx > kArctanLast)
        idx = kArctanLast;

    ang = tableArcTan[idx];
    if (ang < 0)
        ang = -ang;
    if (ax < ay)
        ang = kQuarterCircle - ang;
    if (dx >= 0.0f && dy >= 0.0f)
        ang = ang;
    if (dx < 0.0f && dy >= 0.0f)
        ang = kHalfCircle - ang;
    if (dx < 0.0f && dy < 0.0f)
        ang += kHalfCircle;
    if (dx >= 0.0f && dy < 0.0f)
        ang = -ang;

    ang -= kQuarterCircle;
    if (ang < 0)
        ang += kFullCircle;
    if (ang >= kFullCircle)
        ang -= kFullCircle;
    return ang;
}
