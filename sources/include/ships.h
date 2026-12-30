/* the ship object: its rates, damage, outfits, cargo and spawning */
#ifndef SHIPS_H
#define SHIPS_H
#include "AmbrosiaTools.h"
#include "gametypes.h"
#include "shipobj.h"

#define kThreatDamage -32000 /* does no damage, but DamageShip counts it as hostile */

/* statusRedraw[] indices: the status bar panel DrawStatus redraws */
#define kRedrawNav         0
#define kRedrawShield      1
#define kRedrawCargo       2
#define kRedrawWeap        3
#define kRedrawFuel        4
#define kRedrawRadar       5
#define kRedrawTarg        6
#define kStatusRedrawCount 7

/* AI.c */
extern void AICalculateOddsAgainst(ShipObj *ship);

/* Escape Velocity.c */
/* from: where the push comes from; impact pushes; fromAttack: a weapon did it; deliberate: the ship was its target;
   disableOnly: leaves 1 point of armor; clampArmor: if this would disable the ship, leaves one point more than that takes;
   armorOnly: passes the shields; provocation: what hits by accident add to annoyance, the weapon's reload */
extern void DamageShip(ShipObj *ship, FloatPoint *from, short impact, short armorDmg,
                       short shieldDmg, short attacker, Boolean fromAttack, Boolean deliberate,
                       unsigned char disableOnly, Boolean clampArmor,
                       unsigned char armorOnly, short provocation);
extern void SetupShipsInSystem(short sys, unsigned char full); /* 0 when the player has just jumped in */
extern short RandomShipSpawn(short sys, short reserve);
extern short HyperShipSpawn(short sys);
extern short MissionDudeSpawn(short dude, short wantType, short sys,
                              short mission);
extern void EnterMoreShips(short sys);
extern void JettisonCargo(Boolean withMissions);
extern void SpawnBox(short from);
extern void SpawnScoopableBox(FloatPoint *pos, short cargoType, short pict);
extern void CalculateTargetedDamage(void);
extern short SpawnEscort(short shipType, short fromSpob);
extern void DoShipCapture(ShipObj *ship, Boolean asEscort);
extern void DoAutoRefuel(void);
extern void SpawnFleet(short sys, unsigned char arriving);
extern void HyperSpawnFleet(short sys, short fleet, short aiType,
                            unsigned char arriving);
extern void GrantOutfitItem(short outfit);
extern void SpawnEscapePod(ShipObj *ship);

/* Files.c */
extern void VerifyResourceChecksums(void);

/* Handlers.c */
extern void HandleShipDisplay(ShipObj *ship);
extern void HandleShip(ShipObj *ship);
extern void HandleReinforcements(void);

/* Interface.c */
extern Boolean CanBuyOutfitItem(short outfit);
extern void CalcShipCanBuy(void);
extern long ApplyPriceAndTechnologyFlux(long cost, float multiplier, short itemTech,
                            short portTech);

/* Player.c */
extern void FirePlayerWeapon(short weapon);

/* Util.c */
extern void ShipStatsToSystemInfo(void); /* shipSystems[] from the weapons and ammunition in the player's weap[] */
extern void SystemInfoToShipStats(void); /* weap[] from shipSystems[] */
extern FloatPoint XYShortToFloat(ShortPoint pt);
extern float ShipShieldCapacity(ShipObj *ship);
extern float ShipShieldRechargeRate(ShipObj *ship);
extern float ShipArmorCapacity(ShipObj *ship);
extern float ShipArmorRechargeRate(ShipObj *ship);
extern short ShipFuelCapacity(ShipObj *ship);
extern Boolean ShipFuelGenRate(ShipObj *ship, float *rate);
extern float ShipTurnRate(ShipObj *ship);
extern float ShipAccelRate(ShipObj *ship);
extern float ShipMaxSpeed(ShipObj *ship);
extern Boolean HasEscapePod(ShipObj *ship);
extern Boolean HasEscapeShip(ShipObj *ship);
extern short EscapeShipType(ShipObj *ship);
extern Boolean KeyCarriedShipTypeOnboard(ShipObj *ship);
extern short ShipECM(ShipObj *ship, short kind);
extern Boolean ShipVisibleToShip(ShipObj *ship, ShipObj *viewer);
extern short CloakFuelUsage(ShipObj *ship);
extern Boolean HasMaxOfItem(short outfit, short *outBound, short *outCap);
extern Boolean ShipCanCloak(ShipObj *ship);
extern void DoShipUncloak(ShipObj *ship);
extern Boolean IsDisabled(ShipObj *ship);
extern Boolean IsDying(ShipObj *ship);
extern Boolean WeaponHasAmmo(ShipObj *ship, short weaponIndex);
extern long PlayerShipTradeInPrice(void);
extern Boolean CanBuyFighter(short shipType, short outfitIndex, short weapIndex);
extern short TotalMissionCargoSpace(void);
extern void SpawnNagShip(void);
extern unsigned char TurretBlindSpot(ShipObj *ship, short heading, short weap);
extern Boolean ShipIsCloaked(ShipObj *ship);
extern short ShipMaxWeaponRange(ShipObj *ship);
extern Boolean ShipsShareParent(ShipObj *a, ShipObj *b);
extern short WeaponMaxSimultShots(ShipObj *ship, short w);
extern void IonizeShip(ShipObj *ship, WeapRecord *weap, FloatPoint *pos);

/* the variables, by the file that defines them */

/* Files.c */
extern struct CharRes **charFileHand;

/* Globals.c */
extern Boolean statusRedraw[kStatusRedrawCount];
extern short totalDaysPlayed;
extern short portDemand[kCargoTypes];
extern short tradePrice[];
extern unsigned char govtMediumNames[kMaxGovts][256];
extern DateTimeRec scenarioStartDate;
extern Boolean gravitySourcesPresent;
extern float playerArmorCapacity;
extern float playerArmorRechargeRate;
extern float playerFuelCapacity;
extern float playerTurnRate;
extern float playerAccelRate;
extern float playerMaxSpeed;
extern Boolean allReinforcementsInhibited;

/* Interface.c */
extern short junkType[2];

/* Player.c */
extern Boolean abOn;

#endif
