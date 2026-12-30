/* the ship object: its rates, damage, outfits, cargo and spawning */
#ifndef SHIPS_H
#define SHIPS_H
#include "burger.h"
#include "gametypes.h"
#include "shipobj.h"

#ifdef __cplusplus
extern "C" {
#endif

extern void AICalculateOddsAgainst(ShipObj *ship);
extern void CalcShipCanBuy(void);
extern void CalculateTargetedDamage(void);
#pragma cplusplus on
EXTERN_CPP_BEGIN
extern Boolean abOn;
EXTERN_CPP_END
#pragma cplusplus reset
#define kThreatDamage -32000 /* does no damage, but DamageShip counts it as hostile */
/* from: where the push comes from; impact pushes; fromAttack: a weapon did it; deliberate: the ship was its target;
   disableOnly: leaves 1 point of armor; clampArmor: if this would disable the ship, leaves one point more than that takes;
   armorOnly: passes the shields; provocation: what hits by accident add to annoyance, the weapon's reload */
extern void DamageShip(ShipObj *ship, FloatPoint *from, short impact, short armorDmg,
                       short shieldDmg, short attacker, Boolean fromAttack, Boolean deliberate,
                       unsigned char disableOnly, Boolean clampArmor,
                       unsigned char armorOnly, short provocation);
extern void DoAutoRefuel(void);
extern void DoShipCapture(ShipObj *ship, Boolean asEscort);
extern void DoShipUncloak(ShipObj *ship);
extern void EnterMoreShips(short sys);
extern void SetupShipsInSystem(short sys, unsigned char full); /* 0 when the player has just jumped in */
extern float ShipShieldRechargeRate(ShipObj *ship);
extern float ShipArmorRechargeRate(ShipObj *ship);
extern Boolean ShipFuelGenRate(ShipObj *ship, float *rate);
extern Boolean HasEscapePod(ShipObj *ship);
extern Bool HasEscapeShip(ShipObj *ship);
extern short EscapeShipType(ShipObj *ship);
extern Bool KeyCarriedShipTypeOnboard(ShipObj *ship);
extern short ShipECM(ShipObj *ship, short kind);
extern short CloakFuelUsage(ShipObj *ship);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
extern void FirePlayerWeapon(int weapon);
extern void GrantOutfitItem(int outfit);
#else
extern void FirePlayerWeapon(short weapon);
extern void GrantOutfitItem(short outfit);
#endif
extern void HandleReinforcements(void);
extern void HandleShip(ShipObj *ship);
extern SW_FUNC void HandleShipDisplay(ShipObj *ship);
#if NOVA_VER <= 10003
extern Boolean HasMaxOfItem(short outfit, short *outBound);
#elif !TARGET_OS_MAC && NOVA_VER <= 10006
extern Boolean HasMaxOfItem(int outfit, int *outBound, short *outCap);
#else
extern Boolean HasMaxOfItem(short outfit, short *outBound, short *outCap);
#endif
extern short HyperShipSpawn(short sys);
#if NOVA_VER > 10001
extern void HyperSpawnFleet(short sys, short fleet, short aiType,
                            unsigned char arriving);
#else
extern void HyperSpawnFleet(short sys, short fleet, unsigned char arriving);
#endif
extern void IonizeShip(ShipObj *ship, WeapRecord *weap, FloatPoint *pos);
extern void SpawnEscapePod(ShipObj *ship);
extern short MissionDudeSpawn(short dude, short wantType, short sys,
                              short mission);
extern int32_t PlayerShipTradeInPrice(void);
extern short RandomShipSpawn(short sys, short reserve);
extern float ShipArmorCapacity(ShipObj *ship);
extern short ShipFuelCapacity(ShipObj *ship);
extern Bool ShipIsCloaked(ShipObj *ship);
extern short ShipMaxWeaponRange(ShipObj *ship);
extern float ShipShieldCapacity(ShipObj *ship);
extern void ShipStatsToSystemInfo(void); /* shipSystems[] from the weapons and ammunition in the player's weap[] */
extern Boolean ShipsShareParent(ShipObj *a, ShipObj *b);
extern void SpawnBox(short from);
extern short SpawnEscort(short shipType, short fromSpob);
extern void SpawnFleet(short sys, unsigned char arriving);
extern void SpawnNagShip(void);
extern void SpawnScoopableBox(FloatPoint *pos, short cargoType, short pict);
extern void SystemInfoToShipStats(void); /* weap[] from shipSystems[] */
extern short TotalMissionCargoSpace(void);
#if NOVA_VER <= 10002
extern short VerifyResourceChecksums(void);
#else
extern void VerifyResourceChecksums(void);
#endif
#if !TARGET_OS_MAC && NOVA_VER <= 10006
extern Bool WeaponHasAmmo(ShipObj *ship, int weaponIndex);
#else
extern Bool WeaponHasAmmo(ShipObj *ship, short weaponIndex);
#endif
extern short WeaponMaxSimultShots(ShipObj *ship, short w);
#pragma cplusplus on
EXTERN_CPP_BEGIN
extern Boolean allReinforcementsInhibited;
extern struct CharRes **charFileHand;
extern float playerAccelRate;
extern float playerArmorCapacity;
extern float playerArmorRechargeRate;
extern float playerFuelCapacity;
#if NOVA_VER <= 10000
extern float playerFuelGenRate; /* our name: the outfits' share, a frame */
#endif
extern float playerMaxSpeed;
extern float playerTurnRate;
extern unsigned char govtMediumNames[kMaxGovts][256];
extern short totalDaysPlayed;
extern Boolean gravitySourcesPresent;
extern GameDate scenarioStartDate;
extern short tradePrice[];
extern short portDemand[kCargoTypes];

extern short junkType[2];
EXTERN_CPP_END
#pragma cplusplus reset

extern Bool IsDying(ShipObj *ship);
extern Bool IsDisabled(ShipObj *ship);
extern Boolean ShipVisibleToShip(ShipObj *ship, ShipObj *viewer);
extern float ShipAccelRate(ShipObj *ship);
extern float ShipMaxSpeed(ShipObj *ship);
extern float ShipTurnRate(ShipObj *ship);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
extern FloatPoint XYShortToFloat(ShortPoint *pt);
#define XYShortToFloat(pt) (XYShortToFloat)(&(pt))
#else
extern FloatPoint XYShortToFloat(ShortPoint pt);
#endif
extern Boolean CanBuyFighter(short shipType, short outfitIndex, short weapIndex);
extern int32_t ApplyPriceAndTechnologyFlux(int32_t cost, float multiplier, short itemTech,
                            short portTech);
extern void JettisonCargo(Boolean withMissions);
extern Boolean ShipCanCloak(ShipObj *ship);
extern Boolean CanBuyOutfitItem(short outfit);
extern unsigned char TurretBlindSpot(ShipObj *ship, short heading, short weap);
/* statusRedraw[] indices: the status bar panel DrawStatus redraws */
#define kRedrawNav          0
#define kRedrawShield       1
#define kRedrawCargo        2
#define kRedrawWeap         3
#define kRedrawFuel         4
#define kRedrawRadar        5
#define kRedrawTarg         6
#define kStatusRedrawCount  7
#pragma cplusplus on
EXTERN_CPP_BEGIN
extern Boolean statusRedraw[kStatusRedrawCount];
EXTERN_CPP_END
#pragma cplusplus reset

#ifdef __cplusplus
}
#endif

#endif
