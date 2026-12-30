/* the play field: physics, shots, beams, explosions, asteroids, stars */
#ifndef SPACE_H
#define SPACE_H
#include "gametypes.h"
#include "AmbrosiaTools.h"
#include "shipobj.h"

/* Escape Velocity.c */
extern short SpawnShot(short ship, short target, short weapType, Boolean isSub);
extern void SpawnShotSubmunitions(ShotObj *shot, short target);
extern void CreateAsteroids();
extern void SpawnAsteroid(Boolean fromEdge);
extern void SpawnSubAsteroid(FloatPoint *pos, short type);
extern Boolean ShotCanHitShip(ShotObj *shot, ShipObj *ship);
extern void SpawnParticles(short x, short y, float speed, short spreadPct,
                         short minLife, short maxLife, long color, short shade,
                         short count, short jitter);
extern void SpawnBeam(short ship, short target, short weapType, short angle, short lane,
                      short targetIsShot);

/* Handlers.c */
extern void HandleBoxes(void);
extern void HandleSmoke(void);
extern void HandleStellarWeapons(void);
extern void HandleExplods(void);
extern void HandleStars(void);
extern void HandleBeams(unsigned char advance);
extern void HandleShotGuidance(ShotObj *shot);
extern void HandleShot(ShotObj *shot);
extern void HandleAsteroids(void);
extern void HandleAsteroidHit(ShotObj *shot, AsteroidObj *roid);
extern void HandleShipHit(ShotObj *shot, ShipObj *ship, Boolean spawnSubs);
extern void CheckShotProximities(void);
extern void HandleShipPointDefense(ShipObj *ship);
extern void HandleGravity(void);
extern void HandleDeadlyStellars(void);
extern void AdjustInertialessShipVelocity(ShipObj *ship);
extern void HandleEscapePods(void);

/* MathUtil.c */
extern void Accel(short angle, float mag, FloatPoint *out);
extern void AdjustedAccel(short angle, float accel, FloatPoint *vel,
                          float maxSpeed);
extern float XYFloatSquaredDist(FloatPoint *a, FloatPoint *b);
extern short CalcLeadAngle(ShipObj *self, ShipObj *target, short weaponType,
                           FloatPoint *overridePos);
extern short CalcObjectLeadAngle(ShipObj *self, FloatPoint *targetPos, FloatPoint *targetVel,
                          short weaponType, FloatPoint *overridePos);
extern short CalcSpobLeadAngle(SpobRecord *spob, ShipObj *target);

/* Player.c */
extern void WrapPlayerPosition(void);
extern void WrapObject(FloatPoint *pos);

/* SWParticles.c */
extern void NewParticle(long color, long horizLoc, long vertLoc,
                        long horizSpeed, long vertSpeed,
                        short shade, short lifeCount);

/* TrigTable.c */
extern void BuildTrigTable(void);
extern short TableArcTan(float dx, float dy);

/* Util.c */
extern short FindNextStellarInSystem(short cur, short system);
extern void DestroyAsteroid(AsteroidObj *roid);
extern void DestroyPartialFleetCargo(short shipIndex);
extern short FindFirstCoLocatedSystem(short sys);
extern short ModifyShotStartPosition(ShipObj *ship, FloatPoint *shotPos,
                                    short weapType, FloatPoint *targetPos);
extern short SelectClosestShotStartPosition(ShipObj *ship, FloatPoint *base, short unused,
                                            short angle, short mount,
                                            FloatPoint *target);
extern void ModifyShotStartPosition2(ShipObj *ship, FloatPoint *pos, short angle,
                                      short mount, short lane);
extern void ApplyGravity(FloatPoint *from, FloatPoint *to, float force,
                         FloatPoint *out);
extern short PickEmergeStellar(ShipObj *ship);
extern void RandomizeStars(void);
extern void ClearStarfield(void);
extern void ScrollStarfield(float dx, float dy);

/* the variables, by the file that defines them */

/* Globals.c */
extern BeamRecord *beamData;
extern AsteroidObj *asteroidData;
extern BoxObj *boxData;
extern ShotObj *shotData;
extern StarSlot *starData;
extern SoundRef shotSnd[];
extern Boolean killShots;
extern Boolean updateSmokeThisFrame;

/* Player.c */
extern FloatPoint wrapDelta;

/* TrigTable.c */
extern float tableTan[kFullCircle];
extern short tableArcTan[1024];

#endif
