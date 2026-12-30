/* the play field: physics, shots, beams, explosions, asteroids, stars */
#ifndef SPACE_H
#define SPACE_H
#include "gametypes.h"
#include "burgertypes.h"
#include "shipobj.h"

#ifdef __cplusplus
extern "C" {
#endif

extern void AdjustInertialessShipVelocity(ShipObj *ship);
extern void AdjustedAccel(short angle, float accel, FloatPoint *vel,
                          float maxSpeed);
extern void ApplyGravity(FloatPoint *from, FloatPoint *to, float force,
                         FloatPoint *out);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
extern int CalcSpobLeadAngle(SpobRecord *spob, ShipObj *target);
#else
extern short CalcSpobLeadAngle(SpobRecord *spob, ShipObj *target);
#endif
extern short FindFirstCoLocatedSystem(short sys);
extern void CheckShotProximities(void);
#if TARGET_OS_MAC || NOVA_VER <= 10006 /* unprototyped: the hyper arrival passes an argument */
extern void CreateAsteroids();
#else
extern void CreateAsteroids(void);
#endif
extern void DestroyPartialFleetCargo(short shipIndex);
extern void WrapObject(FloatPoint *pos);
extern void BuildTrigTable(void);
extern void DestroyAsteroid(AsteroidObj *roid);
extern void ClearStarfield(void);
extern void HandleAsteroids(void);
extern void HandleBoxes(void);
extern void HandleDeadlyStellars(void);
extern void HandleEscapePods(void);
extern void HandleExplods(void);
extern void HandleGravity(void);
extern void HandleShipPointDefense(ShipObj *ship);
extern void HandleSmoke(void);
extern void HandleStars(void);
extern void HandleStellarWeapons(void);
extern short PickEmergeStellar(ShipObj *ship);
extern void ModifyShotStartPosition2(ShipObj *ship, FloatPoint *pos, short angle,
                                      short mount, short lane);
extern SW_FUNC void NewParticle(int32_t color, int32_t horizLoc, int32_t vertLoc,
                        int32_t horizSpeed, int32_t vertSpeed,
                        short shade, short lifeCount);
extern void RandomizeStars(void);
extern void ScrollStarfield(float dx, float dy);
extern void SpawnBeam(short ship, short target, short weapType, short angle, short lane,
                      short targetIsShot);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
extern int TableArcTan(float dx, float dy);
#else
extern short TableArcTan(float dx, float dy);
#endif
extern void WrapPlayerPosition(void);
#pragma cplusplus on
EXTERN_CPP_BEGIN
extern short tableArcTan[1024];     /* 0x007cbc8c */
extern float tableTan[kFullCircle];         /* 0x007cb6e8 */
extern Boolean killShots;
extern SoundRef shotSnd[];                             /* 0x00591574 */
extern Boolean updateSmokeThisFrame;                /* 0x00596d3d */
extern FloatPoint wrapDelta;                        /* 0x007cab2c */
EXTERN_CPP_END
#pragma cplusplus reset

#if !TARGET_OS_MAC && NOVA_VER <= 10006
extern void Accel(int angle, float mag, FloatPoint *out);
#else
extern void Accel(short angle, float mag, FloatPoint *out);
#endif
extern float XYFloatSquaredDist(FloatPoint *a, FloatPoint *b);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
extern int CalcLeadAngle(ShipObj *self, ShipObj *target, short weaponType,
                           FloatPoint *overridePos);
#else
extern short CalcLeadAngle(ShipObj *self, ShipObj *target, short weaponType,
                           FloatPoint *overridePos);
#endif
extern short CalcObjectLeadAngle(ShipObj *self, FloatPoint *targetPos, FloatPoint *targetVel,
                          short weaponType, FloatPoint *overridePos);
#pragma cplusplus on
EXTERN_CPP_BEGIN
extern BoxObj *boxData;                              /* 0x005914a8 */
extern BeamRecord *beamData;                         /* 0x005912c4 */
extern AsteroidObj *asteroidData;                    /* 0x005912d8 */
extern ShotObj *shotData;                            /* 0x005914b0 */
extern StarSlot *starData;                           /* 0x005914c8 */
EXTERN_CPP_END
#pragma cplusplus reset

extern void HandleAsteroidHit(ShotObj *shot, AsteroidObj *roid);
extern void HandleShipHit(ShotObj *shot, ShipObj *ship, Boolean spawnSubs);
extern void HandleBeams(unsigned char advance);
extern void HandleShot(ShotObj *shot);
extern void HandleShotGuidance(ShotObj *shot);
extern Boolean ShotCanHitShip(ShotObj *shot, ShipObj *ship);
#if NOVA_VER <= 10004
extern void ModifyShotStartPosition(ShipObj *ship, FloatPoint *shotPos,
                                    short weapType, FloatPoint *targetPos);
#else
extern short ModifyShotStartPosition(ShipObj *ship, FloatPoint *shotPos,
                                    short weapType, FloatPoint *targetPos);
#endif
extern short SelectClosestShotStartPosition(ShipObj *ship, FloatPoint *base, short unused,
                                            short angle, short mount,
                                            FloatPoint *target);
extern short SpawnShot(short ship, short target, short weapType, Boolean isSub);
extern void SpawnParticles(short x, short y, float speed, short spreadPct,
                         short minLife, short maxLife, int32_t color, short shade,
                         short count, short jitter);
extern void SpawnShotSubmunitions(ShotObj *shot, short target);
extern void SpawnAsteroid(Boolean fromEdge);
extern void SpawnSubAsteroid(FloatPoint *pos, short type);

#ifdef __cplusplus
}
#endif

#endif
