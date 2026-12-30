/* acceleration, distances and aiming ahead of a moving target */
#include <math.h>

#include "burgermath.h"
#include "shipobj.h"
#include "resources.h"
#include "gameconst.h"
#include "game.h"
#include "render.h"
#include "space.h"
#include "player.h"
#include "ships.h"
#include "gametypes.h"

// FUNCTION: EVNOVA 0x0043b4a0
void Accel(short angle, float mag, FloatPoint *out)
{
    TableSin(angle);
    out->x += trigResult * mag;
    TableCos(angle);
    out->y -= trigResult * mag;
}

#define kRocketCoast        19.59
#define kRocketMeanSpeed    0.316
#define kRocketBurnTime     (62.0 / 30.0)

// FUNCTION: EVNOVA 0x0043b4e0
void AdjustedAccel(short angle, float accel, FloatPoint *vel, float maxSpeed)
{
    FloatPoint max;
    FloatPoint delta;

    max.x = 0.0f;
    max.y = 0.0f;
    delta.x = 0.0f;
    delta.y = 0.0f;
    Accel(angle, maxSpeed, &max);
    Accel(angle, accel, &delta);
    if (delta.x > kStopped && max.x > kStopped) {
        if (vel->x < max.x)
            vel->x += delta.x;
    } else if (delta.x < kStopped && max.x < kStopped) {
        if (vel->x > max.x)
            vel->x += delta.x;
    } else {
        vel->x += delta.x;
    }
    if (delta.y > kStopped && max.y > kStopped) {
        if (vel->y < max.y)
            vel->y += delta.y;
    } else if (delta.y < kStopped && max.y < kStopped) {
        if (vel->y > max.y)
            vel->y += delta.y;
    } else {
        vel->y += delta.y;
    }
}

/* a heading, in degrees */
// FUNCTION: EVNOVA 0x0043b670
short CalcInterceptAngle(FloatPoint *from, FloatPoint *to)
{
    return TableArcTan(from->x - to->x, from->y - to->y);
}

/* clamp both components into [-mag, mag] */
// FUNCTION: EVNOVA 0x0043b6a0
void SpeedLimit(FloatPoint *p, float mag)
{
    if (p->x > mag)
        p->x = mag;
    if (p->x < -mag)
        p->x = -mag;
    if (p->y > mag)
        p->y = mag;
    if (p->y < -mag)
        p->y = -mag;
}

// FUNCTION: EVNOVA 0x0043b710
float XYFloatSquaredDist(FloatPoint *a, FloatPoint *b)
{
    float dx;
    float dy;
    float dist;

    dx = FloatAbs(a->x - b->x);
    dy = FloatAbs(a->y - b->y);
    dist = dx * dx + dy * dy;
    return dist;
}

// FUNCTION: EVNOVA 0x0043b740
short CalcLeadAngle(ShipObj *self, ShipObj *target, short weaponType,
                   FloatPoint *overridePos)
{
    short angle;

    angle = CalcInterceptAngle(overridePos, &target->pos);
    if (weaponType != -1) {
        if (weaponStats[weaponType].guidance == kGuidanceUnguided ||
            weaponStats[weaponType].guidance == kGuidanceTurret ||
            weaponStats[weaponType].guidance == kGuidanceRocket ||
            weaponStats[weaponType].guidance == kGuidanceFrontQuad ||
            weaponStats[weaponType].guidance == kGuidanceRearQuad ||
            weaponStats[weaponType].guidance == kGuidancePointDef) {
            float dx;
            float dy;
            float speed;
            float dist;
            float leadTime;
            FloatPoint lead;

            dx = target->pos.x;
            dy = target->pos.y;
            if (overridePos != 0) {
                dx -= overridePos->x;
                dy -= overridePos->y;
            } else {
                dx -= self->pos.x;
                dy -= self->pos.y;
            }
            dist = sqrt(dx * dx + dy * dy);
            speed = weaponStats[weaponType].speed100;
            if (weaponStats[weaponType].guidance == kGuidanceRocket) {
                if (dist <= speed * kRocketCoast)
                    leadTime = dist / (speed * kRocketMeanSpeed);
                else
                    leadTime = (dist - speed * kRocketCoast) / speed + kRocketBurnTime;
            } else {
                leadTime = dist / speed;
            }
            lead.x = (target->vel.x - self->vel.x) * leadTime + target->pos.x;
            lead.y = (target->vel.y - self->vel.y) * leadTime + target->pos.y;
            angle = CalcInterceptAngle(overridePos, &lead);
        }
    }
    return angle;
}

// FUNCTION: EVNOVA 0x0043b8c0
short CalcObjectLeadAngle(ShipObj *self, FloatPoint *targetPos, FloatPoint *targetVel,
                   short weaponType, FloatPoint *overridePos)
{
    short angle;

    angle = CalcInterceptAngle(overridePos, targetPos);
    if (weaponType != -1) {
        if (weaponStats[weaponType].guidance == kGuidanceUnguided ||
            weaponStats[weaponType].guidance == kGuidanceTurret ||
            weaponStats[weaponType].guidance == kGuidanceFrontQuad ||
            weaponStats[weaponType].guidance == kGuidanceRearQuad ||
            weaponStats[weaponType].guidance == kGuidancePointDef) {
            float dx;
            float dy;
            float speed;
            float dist;
            float leadTime;
            FloatPoint lead;

            dx = targetPos->x;
            dy = targetPos->y;
            if (overridePos != 0) {
                dx -= overridePos->x;
                dy -= overridePos->y;
            } else {
                dx -= self->pos.x;
                dy -= self->pos.y;
            }
            speed = weaponStats[weaponType].speed100;
            dist = sqrt(dx * dx + dy * dy);
            if (weaponStats[weaponType].guidance == kGuidanceRocket) { /* unreachable: the test above leaves rockets out */
                if (dist <= speed * kRocketCoast)
                    leadTime = dist / (speed * kRocketMeanSpeed);
                else
                    leadTime = (dist - speed * kRocketCoast) / speed + kRocketBurnTime;
            } else {
                leadTime = dist / speed;
            }
            lead.x = (targetVel->x - self->vel.x) * leadTime + targetPos->x;
            lead.y = (targetVel->y - self->vel.y) * leadTime + targetPos->y;
            angle = CalcInterceptAngle(overridePos, &lead);
        }
    }
    return angle;
}

// FUNCTION: EVNOVA 0x0043ba30
short CalcSpobLeadAngle(SpobRecord *spob, ShipObj *target)
{
    float speed;
    FloatPoint spobPos;
    short angle;

    spobPos.x = spob->pos.h;
    spobPos.y = spob->pos.v;
    angle = CalcInterceptAngle(&spobPos, &target->pos);
    if (spob->weapon != -1) {
        float dx;
        float dy;
        float dist;
        float leadTime;
        FloatPoint lead;

        dx = target->pos.x - spob->pos.h;
        dy = target->pos.y - spob->pos.v;
        speed = weaponStats[spob->weapon].speed100;
        dist = sqrt(dx * dx + dy * dy);
        if (weaponStats[spob->weapon].guidance == kGuidanceRocket) {
            if (dist <= speed * kRocketCoast)
                leadTime = dist / (speed * kRocketMeanSpeed);
            else
                leadTime = (dist - speed * kRocketCoast) / speed + kRocketBurnTime;
        } else {
            leadTime = dist / speed;
        }
        lead.x = target->vel.x * leadTime + target->pos.x;
        lead.y = target->vel.y * leadTime + target->pos.y;
        angle = CalcInterceptAngle(&spobPos, &lead);
    }
    return angle;
}
