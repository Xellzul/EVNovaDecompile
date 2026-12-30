/* what the other files share: ships' values, outfits, prices, dates, fades, sound, keys, governments. What stands where, in the order of the file:
   what is nearest                              FindNearestShipToPlayer to FindNearestStellar
   weapons to outfits and back; free mass       ShipStatsToSystemInfo, SystemInfoToShipStats, ShipFreeMass
   positions and angles                         XYShortToFloat to CalcShipStopDist
   a ship's shield, armor, fuel                 ShipShieldCapacity to ShipFuelGenRate
   its turning, acceleration, speed             ShipTurnRate, ShipAccelRate, ShipMaxSpeed
   what its outfits give it                     HasEscapePod to HasAfterburner
   jamming, cloaks, scanners                    ShipECM to HasIFF
   its jump: days, distance                     ShipHyperTransitTime, ShipHyperSafeDist
   how many of an outfit may be owned           HasMaxOfItem
   numbers as text                              DrawCommaNumber to StrcatOrdinalNumber
   colours on the radar and the map             ColorCodeShip, ColorCodeStellar, ColorCodeSystem
   command keys                                 ScanForKeys to DupKeyCheck
   one day passes                               IncrementDate, IncrementGameTime
   crimes and the legal record                  SlapWithPenalty, RecursivePenaltySlap
   escape pods; exploring                       EscapeStellarSearch to ExploreNebulaeFromSystem
   the message line                             DisplayMessage
   fades                                        FadeGammaTo to RestoreOrigClut
   cloaking                                     ShipCanCloak, DoShipCloak, DoShipUncloak
   what a system offers                         SystemTradesGoods, SystemHasService
   random numbers                               Rand, SetRandSeed, GetRandSeed
   dates as text                                DateToMedString, DateToLongString
   disabled, dying                              IsDisabled, IsDying
   legal status, combat rating, trade-in        DrawLegalStatusString to PlayerShipTradeInPrice
   sound and speech                             PlaySoundDistance to SpeakIt
   the fleet's holds and cargo                  TotalFleetHolds, DestroyPartialFleetCargo
   the keyboard                                 QuickKeyCheckHandler to KeyCheck
   a port's demand, ships and outfits           CalcPortDemand to SetupPortAvailableItems
   the player's cargo                           TotalCargo to TotalMissionCargoSpace
   the window drawn anew                        RefreshSAT
   sounds                                       PlaySound to AdjustSoundVolume
   interference; the licence's Captain Hector   ShipAntiInterference, SpawnNagShip
   the AI's questions                           AngularDifference to TurretBlindSpot
   what appears, by the odds of the data        SelectShipFieldFromDude to RandomSkillLevel
   systems at one place of the map              FindActiveCoLocatedSystem, FindFirstCoLocatedSystem
   governments among themselves                 GovtAllies, GovtEnemies, GovtSharedClass
   ionization, murk                             ShipDeionizationRate to PlayerEffectiveMurk
   where shots leave the ship                   ModifyShotStartPosition to ModifyShotStartPosition2
   events' dates                                CronDateInRange
   targeting, scooping                          ShipCanTargetUntargetableShips to ShipCanScoop
   requirements of outfits, ships, missions     GetPlayerContributeBits, PlayerMeetsRequirements
   jumps, range, common leader                  ShipJumpsPerJump to ShipsShareParent
   Pascal and C strings                         PtoCstr, CtoPstr
   the player's values worked out anew          ResetPlayerPrecalcedValues
   inertia, afterburner, gravity                ShipIsInertialess to ApplyGravity
   stellars: destroyed, open for landing        StellarIsDestroyed to StellarIsNormalLandable
   price and mass of an outfit                  AdjustedItemCost, AdjustedItemMass
   hypergates                                   PickEmergeStellar, StellarNumHyperLinks
   the stars behind                             RandomizeStars, ClearStarfield, ScrollStarfield
   Pascal strings copied, compared              pstrcpy, pstrcmp
   kills, bursts, ionization by a hit           AddToPlayerKills to IonizeShip */
#include <stdlib.h>
#include <math.h>
#include <stddef.h>

#include "burgermath.h"
#include "macport.h"
#include "gametypes.h"
#include "shipobj.h"
#include "resources.h"
#include "gameconst.h"
#include "piratedcodes.h"
#include "ai.h"
#include "game.h"
#include "player.h"
#include "render.h"
#include "ships.h"
#include "sound.h"
#include "gameutil.h"
#include "space.h"
#include "spriteworld.h"
#include "dialogs.h"
#include "stellar.h"
#include "missions.h"
#include "burger.h"
#include "crashlog.h"
#include "ce.h"

#define kRoidYieldBase   50
#define kRoidYieldSpread 101

// FUNCTION: EVNOVA 0x00462550
void DestroyAsteroid(AsteroidObj *roid)
{
    short frag[2];
    short i;
    short n;
    short spread;

    spread = asteroidType[roid->type].fragCount;
    frag[0] = asteroidType[roid->type].fragType[0];
    frag[1] = asteroidType[roid->type].fragType[1];

    if (asteroidType[roid->type].yieldQty > 0) {
        n = asteroidType[roid->type].yieldQty * (Rand(kRoidYieldSpread) + kRoidYieldBase) * 0.01;
        if (n > 0) {
            for (i = 0; i < n; i++)
                SpawnScoopableBox(&roid->pos, asteroidType[roid->type].yieldType, (roid->type >> 2) + 1);
        }
    }
    if (asteroidType[roid->type].partCount > 0) {
        SpawnParticles(roid->pos.x, roid->pos.y, 0.2f, 40, 240,
                     480, asteroidType[roid->type].color, kHiliteFull,
                     asteroidType[roid->type].partCount, GetSpriteXSize(roid->sprite) / 3);
    }
    if (asteroidType[roid->type].explodType != -1) {
        CreateExplosion(roid->pos, asteroidType[roid->type].explodType, 0, 1);
    }
    if (spread > 0) {
        n = Rand(spread) + spread / 2;
        if (n > 0) {
            for (i = 0; i < n; i++) {
                if (frag[0] != -1 && frag[1] != -1)
                    SpawnSubAsteroid(&roid->pos, frag[Rand(2)]);
                else if (frag[0] != -1)
                    SpawnSubAsteroid(&roid->pos, frag[0]);
                else if (frag[1] != -1)
                    SpawnSubAsteroid(&roid->pos, frag[1]);
            }
        }
    }
    roid->active = 0;
    SWSetSpriteVisible(roid->sprite, 0);
}

/* index in shipData[], his escorts left out; -1: none */
// FUNCTION: EVNOVA 0x00462850
short FindNearestShipToPlayer(void)
{
    short i;
    short best;
    Boolean seesCloaked;
    float bestDist;
    float dist;
    float dx;
    float dy;
    Boolean seesUntargetable;

    seesUntargetable = ShipCanTargetUntargetableShips(shipData);
    seesCloaked = ShipCanTargetCloakedShips(shipData);
    best = -1;
    bestDist = -1.0f;
    for (i = 0; i < kMaxShips; i++) {
        if (i == 0)
            continue;
        if (!shipData[i].active)
            continue;
        if (shipData[i].parentShip == 0)
            continue;
        if (IsDying(&shipData[i]))
            continue;
        if (ShipIsCloaked(&shipData[i]) && !seesCloaked)
            continue;
        if (shipData[i].curSystem != shipData[0].curSystem)
            continue;
        if (AIShipIsEmergingFromHypergate(&shipData[i]))
            continue;
        if (!seesUntargetable && (shipClass[shipData[i].type].flags2 & kShipUntargetable) != 0)
            continue;

        dx = FloatAbs(shipData[0].pos.x - shipData[i].pos.x);
        dy = FloatAbs(shipData[0].pos.y - shipData[i].pos.y);
        dist = dx * dx + dy * dy;
        if (dist < bestDist || bestDist < 0.0f) {
            bestDist = dist;
            best = i;
        }
    }
    return best;
}

// FUNCTION: EVNOVA 0x004629e0
unsigned char IsThreatToStellar(ShipObj *ship, SpobRecord *spob)
{
    short govt;
    Boolean hostile;

    if (spob->dominated != 0)
        return 0;

    if (ship->index != 0) {
        if (AIIsShipJumpingIn(ship))
            return 0;
    }

    if (spob->flags2 & kSpobFiresWhenProvoked) {
        if (spob->defenseActive != 0) {
            if (ship->index == 0 || ship->parentShip == 0)
                return 1;
        }
    } else if (ship->index == 0 || ship->parentShip == 0) {
        govt = -1;
        if (spob->govt != -1) {
            govt = spob->govt;
        } else {
            if (systemData[shipData->curSystem].govt != -1)
                govt = systemData[shipData->curSystem].govt;
        }

        hostile = 0;
        if (govt != -1) {
            if (playerRecord[shipData->curSystem] < -govtData[govt].crimeTol)
                hostile = 1;
            if (!hostile) {
                if (govtData[govt].flags & kGovtXenophobic) {
                    if (playerRecord[shipData->curSystem] < 0)
                        hostile = 1;
                } else {
                    if (GovtEnemies(shipClass[shipData->type].inherentGovt, spob->govt))
                        hostile = 1;
                }
            }
            if (hostile) {
                if (PlayerBlessedByGovt(spob->govt, kBlessNotAttacked))
                    hostile = 0;
                if (govtData[govt].iffScrambled != 0)
                    hostile = 0;
            }
        }

        if (dockTarget == spob->index)
            hostile = 0;

        if (hostile)
            return 1;
    } else if (GovtEnemies(spob->govt, ship->govt)) {
        return 1;
    }

fail:
    return 0;
}

#define kGateRange2 250000.0

// FUNCTION: EVNOVA 0x00462bd0
short FindNearestThreatToPlayer(void)
{
    short i;
    short best;
    Boolean seesUntargetable;
    Boolean seesCloaked;
    Boolean valid;
    float bestDist;
    float dist;
    float dx;
    float dy;

    seesUntargetable = ShipCanTargetUntargetableShips(shipData);
    seesCloaked = ShipCanTargetCloakedShips(shipData);
    best = -1;
    bestDist = -1.0f;
    for (i = 0; i < kMaxShips; i++) {
        if (i == 0)
            continue;
        if (!shipData[i].active)
            continue;
        if (IsDying(&shipData[i]))
            continue;
        if (IsDisabled(&shipData[i]))
            continue;
        if (ShipIsCloaked(&shipData[i]) && !seesCloaked)
            continue;
        if (shipData[i].parentShip == 0)
            continue;
        if (shipData[i].curSystem != shipData[0].curSystem)
            continue;
        if (!seesUntargetable && (shipClass[shipData[i].type].flags2 & kShipUntargetable) != 0)
            continue;

        valid = 0;
        if (IsThreatToPlayer(&shipData[i])) {
            valid = 1;
        } else if (shipData[i].targetShip != -1 && shipData[shipData[i].targetShip].parentShip == 0
                   && shipData[shipData[i].targetShip].active
                   && IsShipFightingMe(&shipData[i], &shipData[shipData[i].targetShip])) {
            valid = 1;
        }
        if (valid) {
            dx = FloatAbs(shipData[0].pos.x - shipData[i].pos.x);
            dy = FloatAbs(shipData[0].pos.y - shipData[i].pos.y);
            dist = dx * dx + dy * dy;
            if (dist < bestDist || bestDist < 0.0f) {
                bestDist = dist;
                best = i;
            }
        }
    }
    return best;
}

/* among those where one can land; -1: none */
// FUNCTION: EVNOVA 0x00462db0
short FindNearestStellar(ShipObj *ship)
{
    short i;
    short stellar;
    short best;
    Boolean inRange;
    float bestDist;
    float dx;
    float dy;
    float dist;

    best = -1;
    bestDist = -1.0f;
    for (i = 0; i < kNavSlots; i++) {
        stellar = systemData[ship->curSystem].navDefault[i];
        if (stellar != -1 && stellarData[stellar].loaded != 0 && SpobCanLand(&stellarData[stellar])) {
            dx = FloatAbs(ship->pos.x - stellarData[stellar].pos.h);
            dy = FloatAbs(ship->pos.y - stellarData[stellar].pos.v);
            dist = dx * dx + dy * dy;
            if (SpobIsHyperOrWorm(&stellarData[stellar])) {
                if (dist < kGateRange2)
                    inRange = 1;
                else
                    inRange = 0;
            } else
                inRange = 1;
            if (inRange && (dist < bestDist || bestDist < 0.0f)) {
                bestDist = dist;
                best = stellar;
            }
        }
    }
    return best;
}

// FUNCTION: EVNOVA 0x00462ec0
void ShipStatsToSystemInfo(void)
{
    short countBuf[kMaxWeapTypes];
    short ammoBuf[kMaxWeapTypes];
    short i;
    short k;

    for (i = 0; i < kMaxWeapTypes; i++) {
        countBuf[i] = shipData->weap[i].count;
        ammoBuf[i] = shipData->weap[i].ammo;
    }

    for (i = 0; i < kMaxOutfits; i++) {
        if (shipSystems[i] <= 0)
            continue;
        if (outfitSystem[i].techLevel >= 32768) /* BUG: 0x7fff, kOutfTechAbsent, is meant: never true */
            continue;
        if (outfitSystem[i].modType[0] == kOutfModWeapon
                && outfitSystem[i].modVal[0] >= 0 && outfitSystem[i].modVal[0] < kMaxWeapTypes) {
            k = outfitSystem[i].modVal[0];
            if (shipSystems[i] >= countBuf[k]) {
                shipSystems[i] = countBuf[k];
                countBuf[k] = 0;
            } else {
                countBuf[k] -= shipSystems[i];
            }
        } else if (outfitSystem[i].modType[0] == kOutfModAmmo
                && outfitSystem[i].modVal[0] >= 0 && outfitSystem[i].modVal[0] < kMaxWeapTypes) {
            k = outfitSystem[i].modVal[0];
            if (shipSystems[i] >= ammoBuf[k]) {
                shipSystems[i] = ammoBuf[k];
                ammoBuf[k] = 0;
            } else {
                ammoBuf[k] -= shipSystems[i];
            }
        }
    }

    for (i = 0; i < kMaxOutfits; i++) {
        if (shipSystems[i] < 0)
            shipSystems[i] = 0;
    }

    for (k = 0; k < kMaxWeapTypes; k++) {
        if (countBuf[k] > 0) {
            for (i = 0; i < kMaxOutfits; i++) {
                if (outfitSystem[i].techLevel < 32768 && outfitSystem[i].modType[0] == kOutfModWeapon
                        && outfitSystem[i].modVal[0] == k) {
                    shipSystems[i] += countBuf[k];
                    countBuf[k] = 0;
                    break;
                }
            }
        }
        if (ammoBuf[k] > 0) {
            for (i = 0; i < kMaxOutfits; i++) {
                if (outfitSystem[i].techLevel < 32768 && outfitSystem[i].modType[0] == kOutfModAmmo
                        && outfitSystem[i].modVal[0] == k) {
                    shipSystems[i] += ammoBuf[k];
                    ammoBuf[k] = 0;
                    break;
                }
            }
        }
    }

    ResetPlayerPrecalcedValues();
}

// FUNCTION: EVNOVA 0x00463260
void SystemInfoToShipStats(void)
{
    short i;

    for (i = 0; i < kMaxWeapTypes; i++) {
        shipData->weap[i].count = 0;
        shipData->weap[i].ammo = 0;
    }

    for (i = 0; i < kMaxOutfits; i++) {
        if (shipSystems[i] <= 0)
            continue;
        if (outfitSystem[i].techLevel >= kOutfTechAbsent)
            continue;
        if (outfitSystem[i].modType[0] == kOutfModWeapon)
            shipData->weap[outfitSystem[i].modVal[0]].count += shipSystems[i];
        if (outfitSystem[i].modType[0] == kOutfModAmmo)
            shipData->weap[outfitSystem[i].modVal[0]].ammo += shipSystems[i];
    }

    ResetPlayerPrecalcedValues();
}

// FUNCTION: EVNOVA 0x00463470
int32_t ShipFreeMass(void)
{
    short i;
    int32_t free;
    int32_t mass;

    if (shipData[0].type < 0 || shipData[0].type >= kMaxShipTypes)
        return 0;
    free = shipClass[shipData[0].type].freeMass;
    for (i = 0; i < kMaxOutfits; i++) {
        if (shipSystems[i] > 0) {
            mass = AdjustedItemMass(&outfitSystem[i], &shipClass[shipData[0].type]);
            free -= mass * shipSystems[i];
        }
    }
    if (free < 0)
        free = 0;
    return free;
}

// FUNCTION: EVNOVA 0x00463520
FloatPoint XYShortToFloat(ShortPoint pt)
{
    FloatPoint f;

    f.x = pt.h;
    f.y = pt.v;
    return f;
}

/* unused on Windows */
ShortPoint XYFloatToShort(FloatPoint f)
{
    ShortPoint pt;

    pt.h = f.x;
    pt.v = f.y;
    return pt;
}

/* unused */
short VectorToAngle(FloatPoint *v)
{
    Rect unit;
    Point pt;
    short angle;

    pt.h = v->x * 1000.0f;
    pt.v = v->y * 1000.0f;
    SetRect(&unit, -1, -1, 1, 1);
    PtToAngle(&unit, pt, &angle);
    return angle;
}

/* unused */
float CalcShipStopDist(void)
{
    return 20000.0f;
}

#define kFighterStrength    1.333
#define kTractoredRate      0.333
#define kMaxIonization      0.7
#define kFullRate           1.0
#define kDoubleRate         2.0
#define kPlayerSideSpeed    1.5

// FUNCTION: EVNOVA 0x00463550
float ShipShieldCapacity(ShipObj *ship)
{
    int32_t i;
    float cap;
    short j;

    cap = shipClass[ship->type].shield;
    if (ship->index == 0) {
        if (playerShieldCapacity >= 0.0f) {
            cap = playerShieldCapacity;
        } else {
            for (i = 0; i < kMaxOutfits; i++) {
                if (shipSystems[i] > 0) {
                    for (j = 0; j < kOutfMods; j++) {
                        if (outfitSystem[i].modType[j] == kOutfModShield)
                            cap += outfitSystem[i].modVal[j] * shipSystems[i];
                    }
                }
            }
            if (cap < 0.0f)
                cap = 0.0f;
            playerShieldCapacity = cap;
        }
    } else {
        if (ship->persType != -1) {
            if (personData[ship->persType].shieldMod > 0.0f)
                cap *= personData[ship->persType].shieldMod;
        }
    }
    if (ship->index != 0 && ship->aiType == kAITypeFighter)
        cap *= kFighterStrength;
    return cap;
}

// FUNCTION: EVNOVA 0x00463680
float ShipShieldRechargeRate(ShipObj *ship)
{
    short i;
    float rate;
    short j;

    rate = shipClass[ship->type].shieldRech;
    if (ship->index == 0) {
        if (playerShieldRechargeRate >= 0.0f) {
            rate = playerShieldRechargeRate;
        } else {
            for (i = 0; i < kMaxOutfits; i++) {
                if (shipSystems[i] > 0) {
                    for (j = 0; j < kOutfMods; j++) {
                        if (outfitSystem[i].modType[j] == kOutfModShieldRech)
                            rate += (float)outfitSystem[i].modVal[j] * 0.001 * shipSystems[i];
                    }
                }
            }
            if (rate < 0.0f)
                rate = 0.0f;
            playerShieldRechargeRate = rate;
        }
    }
    if (rate < 0.0f)
        rate = 0.0f;
    if (ship->index != 0 && ship->aiType == kAITypeFighter)
        rate *= kFighterStrength;
    return rate;
}

// FUNCTION: EVNOVA 0x004637a0
float ShipArmorCapacity(ShipObj *ship)
{
    short i;
    float cap;
    short j;

    cap = shipClass[ship->type].armor;
    if (ship->index == 0) {
        if (playerArmorCapacity >= 0.0f) {
            cap = playerArmorCapacity;
        } else {
            for (i = 0; i < kMaxOutfits; i++) {
                if (shipSystems[i] > 0) {
                    for (j = 0; j < kOutfMods; j++) {
                        if (outfitSystem[i].modType[j] == kOutfModArmor)
                            cap += outfitSystem[i].modVal[j] * shipSystems[i];
                    }
                }
            }
            if (cap < 0.0f)
                cap = 0.0f;
            playerArmorCapacity = cap;
        }
    } else {
        if (ship->persType >= 0 && ship->persType < kMaxPersons) {
            if (personData[ship->persType].shieldMod > 0.0f)
                cap *= personData[ship->persType].shieldMod;
        }
    }
    if (ship->index != 0 && ship->aiType == kAITypeFighter)
        cap *= kFighterStrength;
    return cap;
}

// FUNCTION: EVNOVA 0x004638e0
float ShipArmorRechargeRate(ShipObj *ship)
{
    short i;
    float rate;
    short j;

    if (IsDisabled(ship))
        return 0.0f;
    rate = shipClass[ship->type].armorRech;
    if (ship->index == 0) {
        if (playerArmorRechargeRate >= 0.0f) {
            rate = playerArmorRechargeRate;
        } else {
            for (i = 0; i < kMaxOutfits; i++) {
                if (shipSystems[i] > 0) {
                    for (j = 0; j < kOutfMods; j++) {
                        if (outfitSystem[i].modType[j] == kOutfModArmorRech)
                            rate += (float)outfitSystem[i].modVal[j] * 0.001 * shipSystems[i];
                    }
                }
            }
            if (rate < 0.0f)
                rate = 0.0f;
            playerArmorRechargeRate = rate;
        }
    }
    if (rate < 0.0f)
        rate = 0.0f;
    if (ship->index == 0 && cheatsActive != 0)
        rate *= 50.0f;
    return rate;
}

#define kMaxFuel        32000

// FUNCTION: EVNOVA 0x00463a20
short ShipFuelCapacity(ShipObj *ship)
{
    short i;
    short j;
    int32_t total;

    total = shipClass[ship->type].fuel;
    if (ship->index == 0) {
        if (playerFuelCapacity >= 0.0f) {
            total = playerFuelCapacity;
        } else {
            for (i = 0; i < kMaxOutfits; i++) {
                if (shipSystems[i] > 0) {
                    for (j = 0; j < kOutfMods; j++) {
                        if (outfitSystem[i].modType[j] == kOutfModFuel)
                            total += (int32_t)outfitSystem[i].modVal[j] * shipSystems[i];
                    }
                }
            }
            if (total < 0)
                total = 0;
            if (total > kMaxFuel)
                total = kMaxFuel;
            playerFuelCapacity = total;
        }
    }
    return total;
}

// FUNCTION: EVNOVA 0x00463b30
Boolean ShipFuelGenRate(ShipObj *ship, float *rate)
{
    short i;
    short j;

    if (ship->fuelRegenState < 0) {
        ship->fuelRegenState = 0;
        ship->fuelRegenRate = 0;
        if (shipClass[ship->type].fuelRegen > 0 &&
            ((shipClass[ship->type].flags & kShipFuelRegen) != 0 ||
             ship->index != 0)) {
            ship->fuelRegenState = 1;
            ship->fuelRegenRate = kFullRate / (float)shipClass[ship->type].fuelRegen;
        }
        if (ship->index == 0) {
            for (i = 0; i < kMaxOutfits; i++) {
                if (shipSystems[i] > 0) {
                    for (j = 0; j < kOutfMods; j++) {
                        if (outfitSystem[i].modType[j] == kOutfModFuelScoop) {
                            ship->fuelRegenState = 1;
                            ship->fuelRegenRate += (float)shipSystems[i]
                                    * (1.0 / (float)outfitSystem[i].modVal[j]);
                        }
                    }
                }
            }
        } else {
            for (i = 0; i < kDefaultOutfitSlots; i++) {
                if (shipClass[ship->type].defOutfCount[i] > 0) {
                    short id = shipClass[ship->type].defOutfID[i];

                    if (id >= 0 && id < kMaxOutfits) {
                        for (j = 0; j < kOutfMods; j++) {
                            if (outfitSystem[id].modType[j] == kOutfModFuelScoop) {
                                ship->fuelRegenState = 1;
                                ship->fuelRegenRate += (float)shipClass[ship->type].defOutfCount[i]
                                        * (1.0 / (float)outfitSystem[id].modVal[j]);
                            }
                        }
                    }
                }
            }
        }
    }
    if (ship->fuelRegenState == 0) {
        *rate = 0;
        return 0;
    }
    *rate = ship->fuelRegenRate;
    return 1;
}

/* false when the target turns too fast for this missile */
// FUNCTION: EVNOVA 0x00463dc0
Boolean SuitableMissileType(short weap, ShipObj *target)
{
    short turns;

    turns = ShipTurnRate(target);
    if ((weaponStats[weap].flags & kWeapNoFastTargets) != 0)
        if (turns > 3)
            return 0;
    if (weaponStats[weap].guidedTurn <= 2.0f)
        if (turns > 3)
            return 0;
    return 1;
}

// FUNCTION: EVNOVA 0x00463e70
float ShipTurnRate(ShipObj *ship)
{
    short i;
    float v;
    short j;
    float ratio;

    v = shipClass[ship->type].turnRate;
    if (ship->index == 0) {
        if (playerTurnRate >= 0.0f) {
            v = playerTurnRate;
        } else {
            for (i = 0; i < kMaxOutfits; i++) {
                if (shipSystems[i] > 0) {
                    for (j = 0; j < kOutfMods; j++) {
                        if (outfitSystem[i].modType[j] == kOutfModTurn)
                            v += outfitSystem[i].modVal[j] * shipSystems[i] * 0.01;
                    }
                }
            }
            if (v < 1.0f && shipClass[ship->type].turnRate > 0.0f)
                v = 1.0f;
            playerTurnRate = v;
        }
    } else {
        if (ship->tractorShip != -1 && ship->tractorShip != ship->index)
            v *= kTractoredRate;
    }
    if (ship->persType == kPersCaptainHector) {
        if (v < 6.0f)
            v += 1.0f;
    }
    if (shipClass[ship->type].turnRate >= 1.0f && v < 1.0f)
        v = 1.0f;
    if (ship->ionization > 0.0f && ship->jumpTimer <= 0.0f) {
        ratio = ShipIonizationFactor(ship);
        if (ratio > kMaxIonization)
            ratio = kMaxIonization;
        v *= kFullRate - ratio;
    }
    if (v < 0.0f)
        v = 0.0f;
    return v;
}

// FUNCTION: EVNOVA 0x004640a0
float ShipAccelRate(ShipObj *ship)
{
    short i;
    float v;
    short j;
    float ratio;

    v = shipClass[ship->type].accel;
    if (ship->index == 0) {
        if (playerAccelRate >= 0.0f) {
            v = playerAccelRate;
        } else {
            for (i = 0; i < kMaxOutfits; i++) {
                if (shipSystems[i] > 0) {
                    for (j = 0; j < kOutfMods; j++) {
                        if (outfitSystem[i].modType[j] == kOutfModAccel)
                            v += (float)((float)(outfitSystem[i].modVal[j] / 10000.0) * (float)shipSystems[i]);
                    }
                }
            }
            if (v < 0.0f)
                v = 0.0f;
            playerAccelRate = v;
        }
        v *= kDoubleRate;
    } else {
        if ((shipClass[ship->type].flags & kShipPlanetType) != 0)
            return 0.0f;
        v *= ship->skill;
        if (ship->govt != -1)
            v *= govtData[ship->govt].skillMult;
        if (ship->tractorShip != -1 && ship->tractorShip != ship->index)
            v *= kTractoredRate;
        else if (ship->parentShip == 0) /* both arms double */
            v *= kDoubleRate;
        else
            v *= kDoubleRate;
    }
    if (ship->persType == kPersCaptainHector)
        v *= kDoubleRate;
    if (ship->ionization > 0.0f) {
        ratio = ShipIonizationFactor(ship);
        if (ratio > kMaxIonization)
            ratio = kMaxIonization;
        v *= kFullRate - ratio;
    }
    if (v < 0.0f)
        v = 0.0f;
    return v;
}

// FUNCTION: EVNOVA 0x004642e0
float ShipMaxSpeed(ShipObj *ship)
{
    short i;
    float v;
    short j;

    v = shipClass[ship->type].maxSpeed;
    if (ship->index == 0) {
        if (playerMaxSpeed >= 0.0f) {
            v = playerMaxSpeed;
        } else {
            for (i = 0; i < kMaxOutfits; i++) {
                if (shipSystems[i] > 0) {
                    for (j = 0; j < kOutfMods; j++) {
                        if (outfitSystem[i].modType[j] == kOutfModSpeed)
                            v += (float)((float)(outfitSystem[i].modVal[j] / 100.0) * (float)shipSystems[i]);
                    }
                }
            }
            if (v < 0.0f)
                v = 0.0f;
            playerMaxSpeed = v;
        }
    } else {
        if ((shipClass[ship->type].flags & kShipPlanetType) != 0)
            return 0.0f;
        v *= ship->skill;
        if (ship->govt != -1)
            v *= govtData[ship->govt].skillMult;
        if (ship->tractorShip != -1 && ship->tractorShip != ship->index)
            v *= kTractoredRate;
    }
    if (ship->persType == kPersCaptainHector)
        v *= kDoubleRate;
    if (ship->index == 0 || ship->parentShip == 0) {
        if (strictPlay == 0)
            v *= kPlayerSideSpeed;
    }
    if (v < 0.0f)
        v = 0.0f;
    return v;
}

// FUNCTION: EVNOVA 0x004644a0
Boolean HasEscapePod(ShipObj *ship)
{
    short i;
    short j;

    if (ship->index == 0) {
        for (i = 0; i < kMaxOutfits; i++) {
            if (shipSystems[i] > 0) {
                for (j = 0; j < kOutfMods; j++) {
                    if (outfitSystem[i].modType[j] == kOutfModEscapePod)
                        return 1;
                }
            }
        }
    }
    if (HasEscapeShip(ship))
        return 1;
    return 0;
}

/* a fighter is on board in which the crew can escape */
// FUNCTION: EVNOVA 0x00464520
unsigned char HasEscapeShip(ShipObj *ship)
{
    short i;
    short type;

    for (i = 0; i < kMaxWeapTypes; i++) {
        if (weaponStats[i].guidance == kGuidanceBay && ship->weap[i].ammo > 0) {
            type = weaponStats[i].ammoType - kFirstResourceID;
            if ((shipClass[type].flags & kShipEscapeShip) != 0)
                return 1;
        }
    }
    return 0;
}

/* that fighter's ship type; -1: none */
// FUNCTION: EVNOVA 0x00464590
short EscapeShipType(ShipObj *ship)
{
    short i;
    short type;

    for (i = 0; i < kMaxWeapTypes; i++) {
        if (weaponStats[i].guidance == kGuidanceBay && ship->weap[i].ammo > 0) {
            type = weaponStats[i].ammoType - kFirstResourceID;
            if ((shipClass[type].flags & kShipEscapeShip) != 0)
                return type;
        }
    }
    return -1;
}

/* the bay that fighter is in; -1: none */
// FUNCTION: EVNOVA 0x00464600
short EscapeShipWeapType(ShipObj *ship)
{
    short i;
    short type;

    for (i = 0; i < kMaxWeapTypes; i++) {
        if (weaponStats[i].guidance == kGuidanceBay && ship->weap[i].ammo > 0) {
            type = weaponStats[i].ammoType - kFirstResourceID;
            if ((shipClass[type].flags & kShipEscapeShip) != 0)
                return i;
        }
    }
    return -1;
}

/* the fighter that changes this ship's looks is in its bay */
// FUNCTION: EVNOVA 0x00464670
unsigned char KeyCarriedShipTypeOnboard(ShipObj *ship)
{
    short i;
    short escort;
    short bay;

    escort = shipClass[ship->type].keyCarried;
    if (escort == -1)
        return 0;
    for (i = 0; i < kMaxWeapTypes; i++) {
        if (weaponStats[i].guidance == kGuidanceBay &&
            ship->weap[i].count > 0 && ship->weap[i].ammo > 0) {
            bay = weaponStats[i].ammoType - kFirstResourceID;
            if (bay == escort)
                return 1;
        }
    }
    return 0;
}

/* the player's ship alone can have it */
// FUNCTION: EVNOVA 0x00464700
Boolean HasAutoEject(ShipObj *ship)
{
    short i;
    short j;

    if (ship->index == 0) {
        for (i = 0; i < kMaxOutfits; i++) {
            if (shipSystems[i] > 0) {
                for (j = 0; j < kOutfMods; j++) {
                    if (outfitSystem[i].modType[j] == kOutfModAutoEject)
                        return 1;
                }
            }
        }
    }
    return 0;
}

// FUNCTION: EVNOVA 0x00464760
Boolean HasAfterburner(ShipObj *ship)
{
    short i;
    short j;

    if (cheatsActive != 0)
        return 1;
    if (ship->index == 0) {
        if (playerHasAfterburner >= 0) {
            if (playerHasAfterburner != 0)
                return 1;
        } else {
            playerHasAfterburner = 0;
            for (i = 0; i < kMaxOutfits; i++) {
                if (shipSystems[i] > 0) {
                    for (j = 0; j < kOutfMods; j++) {
                        if (outfitSystem[i].modType[j] == kOutfModAfterburner) {
                            playerHasAfterburner = 1;
                            return 1;
                        }
                    }
                }
            }
        }
    }
    return 0;
}

/* 0 to 100: how well the ship jams this kind of missile */
// FUNCTION: EVNOVA 0x00464810
short ShipECM(ShipObj *ship, short kind)
{
    short i;
    short j;

    if (ship == NULL)
        return 0;
    if (kind < 0 || kind >= kJamTypes)
        return 0;
    if (IsDisabled(ship))
        return 0;
    if (ship->jamming[kind] >= 0)
        return ship->jamming[kind];

    if (shipClass[ship->type].inherentGovtB >= 0 && shipClass[ship->type].inherentGovtB < kMaxGovts)
        ship->jamming[kind] = govtData[shipClass[ship->type].inherentGovtB].inhJam[kind];
    else
        ship->jamming[kind] = 0;

    if (ship->index == 0) {
        for (i = 0; i < kMaxOutfits; i++) {
            if (shipSystems[i] > 0) {
                for (j = 0; j < kOutfMods; j++) {
                    if (outfitSystem[i].modType[j] == kOutfModJamming + kind)
                        ship->jamming[kind] += outfitSystem[i].modVal[j];
                }
            }
        }
    } else {
        for (i = 0; i < kDefaultOutfitSlots; i++) {
            if (shipClass[ship->type].defOutfCount[i] > 0) {
                for (j = 0; j < kOutfMods; j++) {
                    if (outfitSystem[shipClass[ship->type].defOutfID[i]].modType[j] ==
                        kOutfModJamming + kind)
                        ship->jamming[kind] +=
                            outfitSystem[shipClass[ship->type].defOutfID[i]].modVal[j];
                }
            }
        }
        if (ship->govt >= 0 && ship->govt < kMaxGovts &&
            (govtData[ship->govt].flags & kGovtFreighterHalfJam) != 0)
            ship->jamming[kind] = ship->jamming[kind] / 2;
    }

    if (ship->jamming[kind] < 0)
        ship->jamming[kind] = 0;
    if (ship->jamming[kind] > 100)
        ship->jamming[kind] = 100;
    return ship->jamming[kind];
}

#define kDetectRange 200.0f

// FUNCTION: EVNOVA 0x00464a90
Boolean ShipVisibleToShip(ShipObj *ship, ShipObj *viewer)
{
    if (AIShipIsEmergingFromHypergate(ship))
        return 0;
    if (viewer->persType == kPersCaptainHector)
        return 1;
    if (ShipIsCloaked(ship)) {
        if (viewer->parentShip == ship->index) {
            if (HasCloak(viewer))
                return 1;
        }
        if (viewer->seesCloaked[0] == 1) {
            if (FloatAbs(viewer->pos.x - ship->pos.x) <= kDetectRange
                    && FloatAbs(viewer->pos.y - ship->pos.y) <= kDetectRange)
                return 1;
        }
        return 0;
    }
    return 1;
}

// FUNCTION: EVNOVA 0x00464b50
Boolean HasCloak(ShipObj *ship)
{
    short i;
    short j;

    if (ship->index == 0) {
        for (i = 0; i < kMaxOutfits; i++) {
            if (shipSystems[i] > 0) {
                for (j = 0; j < kOutfMods; j++) {
                    if (outfitSystem[i].modType[j] == kOutfModCloak)
                        return 1;
                }
            }
        }
    } else {
        if (ship->parentShip != -1 && IsShipInCloseForm(ship) &&
            ShipIsCloaked(&shipData[ship->parentShip]) &&
            HasAreaCloak(&shipData[ship->parentShip]))
            return 1;
        for (i = 0; i < kDefaultOutfitSlots; i++) {
            if (shipClass[ship->type].defOutfCount[i] > 0) {
                for (j = 0; j < kOutfMods; j++) {
                    if (outfitSystem[shipClass[ship->type].defOutfID[i]].modType[j] == kOutfModCloak)
                        return 1;
                }
            }
        }
    }
    return 0;
}

// FUNCTION: EVNOVA 0x00464c80
Boolean HasAreaCloak(ShipObj *ship)
{
    short i;
    short j;

    if (ship->index == 0) {
        if (playerHasAreaCloak != -1) {
            if (playerHasAreaCloak == 1)
                return 1;
        } else {
            playerHasAreaCloak = 0;
            for (i = 0; i < kMaxOutfits; i++) {
                if (shipSystems[i] > 0) {
                    for (j = 0; j < kOutfMods; j++) {
                        if (outfitSystem[i].modType[j] == kOutfModCloak &&
                            (outfitSystem[i].modVal[j] & kCloakArea) != 0) {
                            playerHasAreaCloak = 1;
                            return 1;
                        }
                    }
                }
            }
        }
    } else {
        for (i = 0; i < kDefaultOutfitSlots; i++) {
            if (shipClass[ship->type].defOutfCount[i] > 0) {
                for (j = 0; j < kOutfMods; j++) {
                    if (outfitSystem[shipClass[ship->type].defOutfID[i]].modType[j] ==
                            kOutfModCloak &&
                        (outfitSystem[shipClass[ship->type].defOutfID[i]].modVal[j] &
                            kCloakArea) != 0)
                        return 1;
                }
            }
        }
    }
    return 0;
}

/* units of fuel a second, the player's ship only */
// FUNCTION: EVNOVA 0x00464db0
short CloakFuelUsage(ShipObj *ship)
{
    short i;
    short j;

    if (ship->index == 0) {
        for (i = 0; i < kMaxOutfits; i++) {
            if (shipSystems[i] > 0) {
                for (j = 0; j < kOutfMods; j++) {
                    if (outfitSystem[i].modType[j] == kOutfModCloak)
                        return (outfitSystem[i].modVal[j] >> 4) & 0xf;
                }
            }
        }
    }
    return 0;
}

// FUNCTION: EVNOVA 0x00464e30
Boolean CloakZeroesShields(ShipObj *ship)
{
    short i;
    short j;

    if (ship->index == 0) {
        for (i = 0; i < kMaxOutfits; i++) {
            if (shipSystems[i] > 0) {
                for (j = 0; j < kOutfMods; j++) {
                    if (outfitSystem[i].modType[j] == kOutfModCloak) {
                        if ((outfitSystem[i].modVal[j] & kCloakDropsShields) != 0)
                            return 1;
                        return 0;
                    }
                }
            }
        }
    } else {
        for (i = 0; i < kDefaultOutfitSlots; i++) {
            if (shipClass[ship->type].defOutfCount[i] > 0) {
                for (j = 0; j < kOutfMods; j++) {
                    if (outfitSystem[shipClass[ship->type].defOutfID[i]].modType[j] == kOutfModCloak) {
                        if ((outfitSystem[shipClass[ship->type].defOutfID[i]].modVal[j] &
                             kCloakDropsShields) != 0)
                            return 1;
                        return 0;
                    }
                }
            }
        }
    }
    return 0;
}

// FUNCTION: EVNOVA 0x00464f60
Boolean ShipDecloaksWhenHit(ShipObj *ship)
{
    short i;
    short j;

    if (ship->index == 0) {
        for (i = 0; i < kMaxOutfits; i++) {
            if (shipSystems[i] > 0) {
                for (j = 0; j < kOutfMods; j++) {
                    if (outfitSystem[i].modType[j] == kOutfModCloak) {
                        if ((outfitSystem[i].modVal[j] & kCloakEndsWhenHit) != 0)
                            return 1;
                        return 0;
                    }
                }
            }
        }
    } else {
        for (i = 0; i < kDefaultOutfitSlots; i++) {
            if (shipClass[ship->type].defOutfCount[i] > 0) {
                for (j = 0; j < kOutfMods; j++) {
                    if (outfitSystem[shipClass[ship->type].defOutfID[i]].modType[j] == kOutfModCloak) {
                        if ((outfitSystem[shipClass[ship->type].defOutfID[i]].modVal[j] &
                             kCloakEndsWhenHit) != 0)
                            return 1;
                        return 0;
                    }
                }
            }
        }
    }
    return 0;
}

// FUNCTION: EVNOVA 0x00465090
short CloakShieldUsage(ShipObj *ship)
{
    short i;
    short j;

    if (ship->index == 0) {
        for (i = 0; i < kMaxOutfits; i++) {
            if (shipSystems[i] > 0) {
                for (j = 0; j < kOutfMods; j++) {
                    if (outfitSystem[i].modType[j] == kOutfModCloak)
                        return (outfitSystem[i].modVal[j] >> 8) & 0xf;
                }
            }
        }
    } else {
        for (i = 0; i < kDefaultOutfitSlots; i++) {
            if (shipClass[ship->type].defOutfCount[i] > 0) {
                for (j = 0; j < kOutfMods; j++) {
                    if (outfitSystem[shipClass[ship->type].defOutfID[i]].modType[j] == kOutfModCloak)
                        return (outfitSystem[shipClass[ship->type].defOutfID[i]].modVal[j] >> 8) & 0xf;
                }
            }
        }
    }
    return 0;
}

// FUNCTION: EVNOVA 0x004651a0
Boolean ShipCloakVisibleOnRadar(ShipObj *ship)
{
    short i;
    short j;

    if (ship->index == 0) {
        for (i = 0; i < kMaxOutfits; i++) {
            if (shipSystems[i] > 0) {
                for (j = 0; j < kOutfMods; j++) {
                    if (outfitSystem[i].modType[j] == kOutfModCloak &&
                        (outfitSystem[i].modVal[j] & kCloakOnRadar) != 0)
                        return 1;
                }
            }
        }
    } else {
        for (i = 0; i < kDefaultOutfitSlots; i++) {
            if (shipClass[ship->type].defOutfCount[i] > 0) {
                for (j = 0; j < kOutfMods; j++) {
                    if (outfitSystem[shipClass[ship->type].defOutfID[i]].modType[j] ==
                            kOutfModCloak &&
                        (outfitSystem[shipClass[ship->type].defOutfID[i]].modVal[j] &
                            kCloakOnRadar) != 0)
                        return 1;
                }
            }
        }
    }
    return 0;
}

/* which: 0 on the screen, 1 on the radar */
// FUNCTION: EVNOVA 0x004652a0
Boolean ShipCanSeeCloakedShips(ShipObj *ship, short which)
{
    short i;
    short j;

    if (ship->persType == kPersCaptainHector)
        return 1;
    if (ship->index == 0) {
        for (i = 0; i < kMaxOutfits; i++) {
            if (shipSystems[i] > 0) {
                for (j = 0; j < kOutfMods; j++) {
                    if (outfitSystem[i].modType[j] == kOutfModCloakScanner) {
                        if ((outfitSystem[i].modVal[j] & kCloakScanScreen) != 0 && which == 0)
                            return 1;
                        if ((outfitSystem[i].modVal[j] & kCloakScanRadar) != 0 && which == 1)
                            return 1;
                    }
                }
            }
        }
    } else {
        for (i = 0; i < kDefaultOutfitSlots; i++) {
            if (shipClass[ship->type].defOutfCount[i] > 0) {
                for (j = 0; j < kOutfMods; j++) {
                    if (outfitSystem[shipClass[ship->type].defOutfID[i]].modType[j] ==
                        kOutfModCloakScanner) {
                        if (which == 0 &&
                            (outfitSystem[shipClass[ship->type].defOutfID[i]].modVal[j] &
                                kCloakScanScreen) != 0)
                            return 1;
                        if (which == 1 &&
                            (outfitSystem[shipClass[ship->type].defOutfID[i]].modVal[j] &
                                kCloakScanRadar) != 0)
                            return 1;
                    }
                }
            }
        }
    }
    return 0;
}

// FUNCTION: EVNOVA 0x00465410
Boolean HasDensityScanner(ShipObj *ship)
{
    short i;
    short j;

    if (ship->index == 0) {
        if (playerHasDensityScanner >= 0) {
            if (playerHasDensityScanner != 0)
                return 1;
        } else {
            playerHasDensityScanner = 0;
            for (i = 0; i < kMaxOutfits; i++) {
                if (shipSystems[i] > 0) {
                    for (j = 0; j < kOutfMods; j++) {
                        if (outfitSystem[i].modType[j] == kOutfModDensityScanner) {
                            playerHasDensityScanner = 1;
                            return 1;
                        }
                    }
                }
            }
        }
    }
    return 0;
}

// FUNCTION: EVNOVA 0x004654b0
Boolean HasIFF(ShipObj *ship)
{
    short i;
    short j;

    if (ship->index == 0) {
        if (playerHasIFF >= 0) {
            if (playerHasIFF != 0)
                return 1;
        } else {
            playerHasIFF = 0;
            for (i = 0; i < kMaxOutfits; i++) {
                if (shipSystems[i] > 0) {
                    for (j = 0; j < kOutfMods; j++) {
                        if (outfitSystem[i].modType[j] == kOutfModIFF) {
                            playerHasIFF = 1;
                            return 1;
                        }
                    }
                }
            }
        }
    }
    return 0;
}

/* days that a jump takes */
// FUNCTION: EVNOVA 0x00465550
short ShipHyperTransitTime(ShipObj *ship)
{
    short i;
    short j;
    short count;

    count = 1;
    if (shipClass[ship->type].mass >= kMediumShipMass)
        count++;
    if (shipClass[ship->type].mass >= kLargeShipMass)
        count++;
    if (ship->index == 0) {
        for (i = 0; i < kMaxOutfits; i++) {
            if (shipSystems[i] > 0) {
                for (j = 0; j < kOutfMods; j++) {
                    if (outfitSystem[i].modType[j] == kOutfModJumpDays)
                        count += outfitSystem[i].modVal[j] * shipSystems[i];
                }
            }
        }
    }
    if (count < 1)
        count = 1;
    return count;
}

/* the square of the no-jump zone's radius */

/* how far from the centre one must be to jump, in pixels, squared */
// FUNCTION: EVNOVA 0x00465610
int32_t ShipHyperSafeDist(ShipObj *ship)
{
    short i;
    short j;
    int32_t range;

    range = 1000;
    if (ship->index == 0) {
        for (i = 0; i < kMaxOutfits; i++) {
            if (shipSystems[i] > 0) {
                for (j = 0; j < kOutfMods; j++) {
                    if (outfitSystem[i].modType[j] == kOutfModNoJumpZone)
                        range += outfitSystem[i].modVal[j] * shipSystems[i];
                }
            }
        }
    }
    if (range < 0)
        range = 0;
    return range * range;
}

/* true: the player has all he may own; outBound: how many that is */
// FUNCTION: EVNOVA 0x004656a0
Boolean HasMaxOfItem(short index, short *outBound, short *outCap)
{
    short guns;
    short turrets;
    short j;
    short k;
    short ammo;
    short sumOwned;
    short limit;

    if (index < 0 || index >= kMaxOutfits) {
        if (outBound)
            *outBound = 0;
        if (outCap)
            *outCap = 0;
        return 1;
    }

    limit = outfitSystem[index].maxCount;
    if (outCap)
        *outCap = limit;

    if (outfitSystem[index].modType[0] == kOutfModAmmo) {
        if (weaponStats[outfitSystem[index].modVal[0]].maxAmmo > 0) {
            ammo = weaponStats[outfitSystem[index].modVal[0]].maxAmmo
                    * shipData->weap[outfitSystem[index].modVal[0]].count;
            if (outCap && ammo < *outCap)
                *outCap = ammo;
            if (shipSystems[index] >= ammo) {
                if (outBound)
                    *outBound = ammo;
                return 1;
            }
        }
    }

    sumOwned = 0;
    for (j = 0; j < kMaxOutfits; j++) {
        if (shipSystems[j] > 0) {
            for (k = 0; k < kOutfMods; k++) {
                if (outfitSystem[j].modType[k] == kOutfModRaiseMax &&
                    outfitSystem[j].modVal[k] == index + kFirstResourceID)
                    sumOwned += shipSystems[j];
            }
        }
    }
    if (sumOwned < 1)
        sumOwned = 1;
    limit = sumOwned * outfitSystem[index].maxCount;
    if (outCap && (limit < *outCap || sumOwned > 1))
        *outCap = limit;
    if (shipSystems[index] >= limit) {
        if (outBound)
            *outBound = limit;
        return 1;
    }

    guns = turrets = 0;
    for (j = 0; j < kMaxOutfits; j++) {
        if (shipSystems[j] > 0) {
            if (outfitSystem[j].flags & kOutfFixedGun)
                guns += shipSystems[j];
            if (outfitSystem[j].flags & kOutfTurret)
                turrets += shipSystems[j];
        }
    }

    if (outfitSystem[index].flags & kOutfFixedGun) {
        limit = shipClass[shipData->type].maxGuns;
        for (j = 0; j < kMaxOutfits; j++) {
            if (shipSystems[j] > 0) {
                for (k = 0; k < kOutfMods; k++) {
                    if (outfitSystem[j].modType[k] == kOutfModMaxGuns) {
                        limit += outfitSystem[j].modVal[k];
                        break;
                    }
                }
            }
        }
        if (outCap && limit < *outCap)
            *outCap = limit;
        if (limit <= 0) {
            if (outBound)
                *outBound = 0;
            return 1;
        }
        if (guns >= limit) {
            if (outBound)
                *outBound = limit;
            return 1;
        }
    }

    if (outfitSystem[index].flags & kOutfTurret) {
        limit = shipClass[shipData->type].maxTurrets;
        for (j = 0; j < kMaxOutfits; j++) {
            if (shipSystems[j] > 0) {
                for (k = 0; k < kOutfMods; k++) {
                    if (outfitSystem[j].modType[k] == kOutfModMaxTurrets) {
                        limit += outfitSystem[j].modVal[k];
                        break;
                    }
                }
            }
        }
        if (outCap && limit < *outCap)
            *outCap = limit;
        if (limit <= 0) {
            if (outBound)
                *outBound = 0;
            return 1;
        }
        if (turrets >= limit) {
            if (outBound)
                *outBound = limit;
            return 1;
        }
    }

    if (outBound)
        *outBound = shipSystems[index];
    return 0;
}

// FUNCTION: EVNOVA 0x00465af0
void DrawCommaNumber(int32_t value)
{
    unsigned char str[256];

    if (value < 1000) {
        NumToString(value, str);
        DrawString(str);
    } else if (value < 1000000) {
        NumToString(value / 1000, str);
        DrawString(str);
        DrawString("\p,");
        if (value % 1000 < 100)
            DrawString("\p0");
        if (value % 1000 < 10)
            DrawString("\p0");
        NumToString(value % 1000, str);
        DrawString(str);
    } else {
        NumToString(value / 1000000, str);
        DrawString(str);
        DrawString("\p.");
        NumToString(value % 1000000 / 10000, str);
        if (value % 1000000 / 10000 < 10)
            DrawString("\p0");
        DrawString(str);
        DrawString("\pM");
    }
}

// FUNCTION: EVNOVA 0x00465c10
void StrcatCommaNumber(int32_t value, char *dst)
{
    unsigned char str[256];

    if (value < 1000) {
        NumToString(value, str);
        PtoCstr(str);
        strcat(dst, (char *)str);
    } else if (value < 1000000) {
        NumToString(value / 1000, str);
        PtoCstr(str);
        strcat(dst, (char *)str);
        strcat(dst, ",");
        if (value % 1000 < 100)
            strcat(dst, "0");
        if (value % 1000 < 10)
            strcat(dst, "0");
        NumToString(value % 1000, str);
        PtoCstr(str);
        strcat(dst, (char *)str);
    } else {
        NumToString(value / 1000000, str);
        PtoCstr(str);
        strcat(dst, (char *)str);
        strcat(dst, ".");
        NumToString(value % 1000000 / 10000, str);
        if (value % 1000000 / 10000 < 10)
            strcat(dst, "0");
        PtoCstr(str);
        strcat(dst, (char *)str);
        strcat(dst, "M");
    }
}

/* the first to the tenth in words */
// FUNCTION: EVNOVA 0x00465d90
void StrcatOrdinalNumber(short n, char *dst, Boolean capitalize)
{
    unsigned char numStr[256];
    unsigned char word[256];

    if (n >= 1 && n <= 10) {
        strcpy((char *)word, "");
        StrcatNumberWord((char *)word, n);
    } else {
        NumToString(n, numStr);
        PtoCstr(numStr);
        strcpy((char *)word, (char *)numStr);
    }
    if (capitalize)
        word[0] = toupper(word[0]);
    strcat(dst, (char *)word);
}

// FUNCTION: EVNOVA 0x00465e50
Boolean CanBuyGoods(short item)
{
    if (shipData->credits < tradePrice[item])
        return 0;
    if (TotalCargo(shipData) >= TotalFleetHolds())
        return 0;
    return 1;
}

// FUNCTION: EVNOVA 0x00465ea0
Boolean CanSellGoods(short item)
{
    if (item <= kLastCommodity) {
        if (shipData->cargo[item] > 0)
            return 1;
    } else {
        if (junkType[item - kFirstJunkItem] != -1 && junkData[junkType[item - kFirstJunkItem]].held > 0)
            return 1;
    }
    return 0;
}

// FUNCTION: EVNOVA 0x00465f00
void ColorCodeShip(ShipObj *ship, RGBColor *color)
{
    if (ship->index == 0) {
        SetRGB(*color, 0, 0xffff, 0xffff);
        return;
    }
    if (IsDisabled(ship)) {
        *color = rgbDarkGrey;
    } else if (IsThreatToPlayer(ship)) {
        SetRGB(*color, 0xffff, 0, 0);
    } else {
        if (ship->parentShip == 0 && ship->defenseStellar == -1) {
            *color = brightGreen;
        } else if (ship->parentShip != -1) {
            if (shipData[ship->parentShip].parentShip == 0) {
                *color = brightGreen;
            } else {
                SetRGB(*color, 0, 0, 0xffff);
            }
        } else {
            SetRGB(*color, 0, 0, 0xffff);
        }
    }
}

// FUNCTION: EVNOVA 0x00466030
void ColorCodeStellar(SpobRecord *spob, RGBColor *color)
{
    Boolean uninhabited;

    uninhabited = SpobUninhabited(spob);
    if (!StellarIsLandable(spob)) {
        *color = rgbMedGrey;
    } else if (uninhabited) {
        *color = rgbMedGrey;
    } else if (spob->flags2 & kSpobHypergate) {
        if (spob->govt != -1 && PlayerBlessedByGovt(spob->govt, kBlessCanLand)) {
            SetRGB(*color, 0xffff, 0xffff, 0);
        } else {
            if (spob->minStatus == kMinStatusNever
                    || (playerRecord[spob->system] < spob->minStatus
                        && spob->minStatus > kMinStatusAlways)) {
                if (playerRecord[spob->system] >= 0) {
                    SetRGB(*color, 0xffff, 0x6666, 0);
                } else {
                    SetRGB(*color, 0xffff, 0, 0);
                }
            } else {
                SetRGB(*color, 0xffff, 0xffff, 0);
            }
        }
    } else if (spob->flags2 & kSpobWormhole) {
        SetRGB(*color, 0, 0x55f0, 0x55f0);
    } else if (spob->dominated == 0) {
        if (spob->govt != -1 && PlayerBlessedByGovt(spob->govt, kBlessCanLand)) {
            SetRGB(*color, 0xffff, 0xffff, 0);
        } else {
            if (spob->minStatus == kMinStatusNever
                    || (playerRecord[spob->system] < spob->minStatus
                        && spob->minStatus > kMinStatusAlways)) {
                if (playerRecord[spob->system] >= 0) {
                    SetRGB(*color, 0xffff, 0x6666, 0);
                } else {
                    SetRGB(*color, 0xffff, 0, 0);
                }
            } else {
                SetRGB(*color, 0xffff, 0xffff, 0);
            }
        }
    } else {
        SetRGB(*color, 0, 0xffff, 0);
    }
}

// FUNCTION: EVNOVA 0x00466260
void ColorCodeSystem(short sys, RGBColor *color)
{
    short i;
    short special;
    short friendly;
    short warned;
    short hostile;
    short spob;
    short first;

    first = FindFirstCoLocatedSystem(sys);
    sys = FindActiveCoLocatedSystem(sys);
    *color = rgbDarkGrey;
    if (sys < 0 || sys >= kMaxSystems || first < 0 || first >= kMaxSystems)
        return;
    if (systemData[first].exploreLevel > kSystemUnexplored) {
        if (SystemIsInhabited(sys)) {
            special = 0;
            friendly = 0;
            warned = 0;
            hostile = 0;
            for (i = 0; i < kNavSlots; i++) {
                spob = systemData[sys].navDefault[i];
                if (spob != -1 && stellarData[spob].loaded != 0 &&
                    !SpobIsHyperOrWorm(&stellarData[spob]) &&
                    !SpobUninhabited(&stellarData[spob]) &&
                    StellarIsLandable(&stellarData[spob])) {
                    if (stellarData[spob].dominated != 0) {
                        special++;
                    } else if (stellarData[spob].govt != -1 &&
                               PlayerBlessedByGovt(stellarData[spob].govt, kBlessCanLand)) {
                        friendly++;
                    } else if (stellarData[spob].minStatus == kMinStatusNever ||
                               (playerRecord[first] < stellarData[spob].minStatus &&
                                stellarData[spob].minStatus > kMinStatusAlways)) {
                        if (playerRecord[first] >= 0)
                            warned++;
                        else
                            hostile++;
                    } else {
                        friendly++;
                    }
                }
            }
            if (special > 0) {
                *color = brightGreen;
            } else if (friendly > 0) {
                SetRGB(*color, 0, 0, 0xffff);
            } else if (warned > 0) {
                SetRGB(*color, 0xffff, 0x6666, 0);
            } else if (hostile > 0) {
                SetRGB(*color, 0xffff, 0, 0);
            } else {
                *color = rgbLightGrey;
            }
        } else {
            *color = rgbLightGrey;
        }
    } else {
        *color = rgbDarkGrey;
    }
}

// FUNCTION: EVNOVA 0x00466540
void CenterPict(PicHandle pict, Rect *bounds)
{
    Rect r;
    Rect frame;

    if (pict != 0) {
        r = *bounds;
        QDGetPictureBounds(pict, &frame);
        bounds->top = (r.bottom - r.top - (frame.bottom - frame.top)) / 2 + r.top;
        bounds->bottom = frame.bottom - frame.top + bounds->top;
        bounds->left = (r.right - r.left - (frame.right - frame.left)) / 2 + r.left;
        bounds->right = frame.right - frame.left + bounds->left;
    }
}

/* takes a "The " off the beginning */
// FUNCTION: EVNOVA 0x004665f0
void CullNameString(unsigned char *name)
{
    short i;
    short count;
    short skip;
    short len;
    unsigned char work[256];
    unsigned char culled[256];

    pstrcpy(work, name);
    PtoCstr(work);
    skip = 0;
    len = strlen((char *)work);
    count = len;
    if (tolower(work[0]) == 't' && tolower(work[1]) == 'h' && tolower(work[2]) == 'e') {
        if (work[3] == ' ') {
            skip += 4;
            count -= 4;
        }
    }
    for (i = 0; i < count; i++)
        culled[i] = work[i + skip];
    culled[i] = 0;
    CtoPstr((char *)culled);
    pstrcpy(name, culled);
}

// FUNCTION: EVNOVA 0x00466810
short ScanForKeys(void)
{
    int32_t code;

    KeyboardKbhit();
    code = 0;
    do {
        switch (code) {
        case SC_1: case SC_2: case SC_3: case SC_4:
        case SC_CAPSLOCK: case SC_F1: case SC_F2: case SC_F3: case SC_F4: case SC_F5:
        case SC_RIGHTOPTION: case SC_LEFTOPTION:
            break;
        default:
            if (KeyboardIsPressed(code) != 0)
                return code;
            break;
        }
        code++;
    } while (code <= 0x7f);
    return -1;
}

// FUNCTION: EVNOVA 0x00466850
void PopKeyPrefs(void)
{
    newKeyPrefs[0] = keyPrefs.accelerate;
    newKeyPrefs[1] = keyPrefs.reverse;
    newKeyPrefs[2] = keyPrefs.turnRight;
    newKeyPrefs[3] = keyPrefs.turnLeft;
    newKeyPrefs[4] = keyPrefs.afterburner;
    newKeyPrefs[5] = keyPrefs.faceTarget;
    newKeyPrefs[6] = keyPrefs.hyperspace;
    newKeyPrefs[7] = keyPrefs.nextSystem;
    newKeyPrefs[8] = keyPrefs.jump;
    newKeyPrefs[9] = keyPrefs.clearTarget;
    newKeyPrefs[10] = keyPrefs.hail;
    newKeyPrefs[11] = keyPrefs.land;
    newKeyPrefs[12] = keyPrefs.firePrimary;
    newKeyPrefs[13] = keyPrefs.fireSecondary;
    newKeyPrefs[14] = keyPrefs.selectSecondary;
    newKeyPrefs[15] = keyPrefs.deselectSecondary;
    newKeyPrefs[16] = keyPrefs.targetNext;
    newKeyPrefs[17] = keyPrefs.targetNearest;
    newKeyPrefs[18] = keyPrefs.escortMenu;
    newKeyPrefs[19] = keyPrefs.escortOrder[0];
    newKeyPrefs[20] = keyPrefs.escortOrder[1];
    newKeyPrefs[21] = keyPrefs.escortOrder[2];
    newKeyPrefs[22] = keyPrefs.escortOrder[3];
    newKeyPrefs[23] = keyPrefs.pause;
    newKeyPrefs[24] = keyPrefs.dismiss;
    newKeyPrefs[25] = keyPrefs.board;
    newKeyPrefs[26] = keyPrefs.jettison;
    newKeyPrefs[27] = keyPrefs.eject;
    newKeyPrefs[28] = keyPrefs.selfDestruct;
    newKeyPrefs[29] = keyPrefs.cloak;
    newKeyPrefs[30] = keyPrefs.map;
    newKeyPrefs[31] = keyPrefs.playerInfo;
    newKeyPrefs[32] = keyPrefs.missions;
    newKeyPrefs[33] = keyPrefs.toggleFPS;
}

// FUNCTION: EVNOVA 0x00466a30
void PushKeyPrefs(void)
{
    keyPrefs.accelerate = newKeyPrefs[0];
    keyPrefs.reverse = newKeyPrefs[1];
    keyPrefs.turnRight = newKeyPrefs[2];
    keyPrefs.turnLeft = newKeyPrefs[3];
    keyPrefs.afterburner = newKeyPrefs[4];
    keyPrefs.faceTarget = newKeyPrefs[5];
    keyPrefs.hyperspace = newKeyPrefs[6];
    keyPrefs.nextSystem = newKeyPrefs[7];
    keyPrefs.jump = newKeyPrefs[8];
    keyPrefs.clearTarget = newKeyPrefs[9];
    keyPrefs.hail = newKeyPrefs[10];
    keyPrefs.land = newKeyPrefs[11];
    keyPrefs.firePrimary = newKeyPrefs[12];
    keyPrefs.fireSecondary = newKeyPrefs[13];
    keyPrefs.selectSecondary = newKeyPrefs[14];
    keyPrefs.deselectSecondary = newKeyPrefs[15];
    keyPrefs.targetNext = newKeyPrefs[16];
    keyPrefs.targetNearest = newKeyPrefs[17];
    keyPrefs.escortMenu = newKeyPrefs[18];
    keyPrefs.escortOrder[0] = newKeyPrefs[19];
    keyPrefs.escortOrder[1] = newKeyPrefs[20];
    keyPrefs.escortOrder[2] = newKeyPrefs[21];
    keyPrefs.escortOrder[3] = newKeyPrefs[22];
    keyPrefs.pause = newKeyPrefs[23];
    keyPrefs.dismiss = newKeyPrefs[24];
    keyPrefs.board = newKeyPrefs[25];
    keyPrefs.jettison = newKeyPrefs[26];
    keyPrefs.eject = newKeyPrefs[27];
    keyPrefs.selfDestruct = newKeyPrefs[28];
    keyPrefs.cloak = newKeyPrefs[29];
    keyPrefs.map = newKeyPrefs[30];
    keyPrefs.playerInfo = newKeyPrefs[31];
    keyPrefs.missions = newKeyPrefs[32];
    keyPrefs.toggleFPS = newKeyPrefs[33];
}

/* another command has this key; skip: the command that asks */
// FUNCTION: EVNOVA 0x00466c10
Boolean DupKeyCheck(short value, short skip)
{
    short i;

    for (i = 0; i < kBindingCount; i++) {
        if (value == newKeyPrefs[i] && i != skip)
            return 1;
    }
    return 0;
}

/* always one day; daysToAdd is ignored */
// FUNCTION: EVNOVA 0x00466c40
void IncrementDate(GameDate *date, Boolean unused)
{
    short days;

    switch (date->month) {
    case 4:
    case 6:
    case 9:
    case 11:
        days = 30;
        break;
    case 2:
        if (date->year % 4 == 0)
            days = 29;
        else
            days = 28;
        break;
    default:
        days = 31;
        break;
    }
    date->day++;
    if (date->day > days) {
        date->day = 1;
        date->month++;
        if (date->month > 12) {
            date->month = 1;
            date->year++;
        }
    }
}

#define kDefGrowOdds      450

// FUNCTION: EVNOVA 0x00466cb0
void IncrementGameTime(void)
{
    short i;
    short j;
    short limit;
    IncrementDate(&gameTime, 0);
    CronEventHandler();

    for (i = 0; i < kMaxActiveMissions; i++) {
        if (currentMissions[i].timeLeft > 0)
            currentMissions[i].timeLeft--;
    }

    DoStellarTimePassage();
    DisasterHandler();

    for (j = 0; j < kMaxStellars; j++) {
        if (stellarData[j].loaded != 0) {
            stellarData[j].reloadTimer = 0;
            stellarData[j].burstShots = 0;
            if (stellarData[j].dominated != 0) {
                if (stellarData[j].defCount > kDefWaveEncoded)
                    limit = stellarData[j].defCount % kDefWaveEncoded;
                else
                    limit = stellarData[j].defCount;
                if (stellarData[j].defShipsLeft < limit && Rand(kDefGrowOdds) == 0)
                    stellarData[j].defShipsLeft++;
            }
            if (StellarIsDestroyed(&stellarData[j])) {
                if (stellarData[j].deadDays >= 0) {
                    stellarData[j].deadDaysLeft--;
                    if (stellarData[j].deadDaysLeft <= 0) {
                        stellarData[j].deadDaysLeft = -1;
                        stellarData[j].strengthLeft = stellarData[j].strength;
                        crashlog_mission_bit_set("regenerating stellar", stellarData[j].name, 1,
                                                 j + kFirstResourceID, stellarData[j].onRegen);
                        EvalMissionBitSetString(stellarData[j].onRegen);
                    }
                } else {
                    stellarData[j].deadDaysLeft = 1;
                }
            } else {
                stellarData[j].strengthLeft = stellarData[j].strength;
                stellarData[j].deadDaysLeft = -1;
            }
        }
    }

    for (j = 0; j < kMaxSystems; j++) {
        if (systemData[j].loaded != 0 && systemData[j].reinforceDaysLeft > 0)
            systemData[j].reinforceDaysLeft--;
    }

    for (j = 0; j < kMaxRanks; j++) {
        if (rankData[j].active != 0 && rankData[j].loaded != 0 && rankData[j].salary != 0) {
            if (shipData->credits < rankData[j].salaryCap || rankData[j].salaryCap <= 0)
                shipData->credits += rankData[j].salary;
            if (shipData->credits < 0)
                shipData->credits = 0;
        }
    }

    for (j = 0; j < kMaxShipTypes; j++) {
        shipClass[j].dailyHireRoll = Rand(kDailyRollRange) + 1;
        shipClass[j].dailySaleRoll = Rand(kDailyRollRange) + 1;
    }

    for (j = 0; j < kMaxOutfits; j++)
        outfitSystem[j].dailyRoll = Rand(kDailyRollRange) + 1;
}

/* a crime lowers the player's record here and, less and less, in the systems around; mission must be -1 */
// FUNCTION: EVNOVA 0x00466fc0
void SlapWithPenalty(short sys, short govt, short crime, short mission)
{
    short i;

    if (govt != -1) {
        if ((govtData[govt].flags & kGovtAlwaysDisabled) != 0)
            return;
    }
    for (i = 0; i < kMaxSystems; i++)
        systemFlag[i] = 0;

    if (mission == -1) {
        RecursivePenaltySlap(sys, govt, crime, 1.0);

        for (i = 0; i < kMaxRanks; i++) {
            if (rankData[i].active != 0 && rankData[i].loaded != 0
                    && (rankData[i].flags & kRankNeverDropped) == 0
                    && GovtAllies(govt, rankData[i].govt)) {
                if ((rankData[i].flags & kRankLostOnCrime) != 0)
                    DeactivateRank(&rankData[i]);
                else if ((rankData[i].flags & kRankLostOnAttack) != 0
                         && (crime == kCrimeDisabling || crime == kCrimeKilling))
                    DeactivateRank(&rankData[i]);
            }
        }
    }
}

#define kMaxRecord      32000   /* playerRecord goes from -kMaxRecord to kMaxRecord */

// FUNCTION: EVNOVA 0x00467140
void RecursivePenaltySlap(short sys, short govt, short type, double amount)
{
    short startSys, i;
    short xenophobic;
    short sysXenophobic, sysEnforces;
    Boolean dirty;
    float penalty;

    if (sys < 0 || sys >= kMaxSystems)
        return;
    if (systemFlag[sys])
        return;
    systemFlag[sys] = 1;

    if (govt != -1)
        xenophobic = govtData[govt].flags & kGovtXenophobic;
    else
        xenophobic = 0;

    startSys = sys;
    dirty = 0;
    if (systemData[startSys].colocGroup != -1)
        sys = systemData[startSys].colocGroup;
    while (sys != -1) {
        systemFlag[sys] = 1;
        if (systemData[sys].loaded) {
            penalty = 0;
            sysXenophobic = 0;
            sysEnforces = 0;
            if (systemData[sys].govt != -1) {
                sysXenophobic = govtData[systemData[sys].govt].flags & kGovtXenophobic;
                sysEnforces = govtData[systemData[sys].govt].flags & kGovtEnforcesAbroad;
            }

            if (systemData[sys].govt == -1) {
                if (govt == -1) {
                    penalty = govtData[0].penalties[type] * 0.5;
                } else if (xenophobic) {
                    penalty = -govtData[govt].penalties[type] * 0.5;
                } else {
                    penalty = govtData[govt].penalties[type] * 0.25;
                }
            } else if (govt == systemData[sys].govt) {
                penalty = govtData[govt].penalties[type];
            } else if (govt == -1) {
                if (sysXenophobic)
                    penalty = -govtData[systemData[sys].govt].penalties[type] * 0.5;
                else if (sysEnforces)
                    penalty = govtData[systemData[sys].govt].penalties[type] * 0.5;
            } else if (!GovtAllies(govt, systemData[sys].govt)) {
                /* BUG: neutral governments come here too: a crime pleases all that are not allied to its victim */
                penalty = -govtData[systemData[sys].govt].penalties[type] * 0.5;
            } else if (!GovtEnemies(govt, systemData[sys].govt)) {
                if (GovtAllies(govt, systemData[sys].govt))
                    penalty = govtData[govt].penalties[type];
                else
                    penalty = govtData[govt].penalties[type] * 0.5;
            } else {
                penalty = -govtData[systemData[sys].govt].penalties[type] * 0.5;
            }

            penalty *= amount;
            if (penalty >= 1.0 || penalty <= -1.0) {
                dirty = 1;
                if (penalty > 0.0) {
                    if ((int32_t)playerRecord[sys] - penalty < -kMaxRecord)
                        playerRecord[sys] = -kMaxRecord;
                    else
                        playerRecord[sys] -= penalty;
                } else {
                    if ((int32_t)playerRecord[sys] - penalty > kMaxRecord)
                        playerRecord[sys] = kMaxRecord;
                    else
                        playerRecord[sys] -= penalty;
                }
                if (playerRecord[sys] > kMaxRecord)
                    playerRecord[sys] = kMaxRecord;
                if (playerRecord[sys] < -kMaxRecord)
                    playerRecord[sys] = -kMaxRecord;
            }
        }
        sys = systemData[sys].colocNext;
    }

    if (dirty) {
        amount *= 0.65;
        for (i = 0; i < kMaxSystemLinks; i++) {
            if (systemData[startSys].links[i] != -1)
                RecursivePenaltySlap(FindFirstCoLocatedSystem(systemData[startSys].links[i]),
                                     govt, type, amount);
        }
    }
}

#define kFadeMillis         500
#define kMessageBuoyStrList 1000  /* STR# holding the numbered player messages */

/* the systems a recursive search has been to; name is a guess */
Boolean systemFlag[kMaxSystems];
Boolean speechMgrPresent;
Boolean mBarHiddenFlag;
short maxAutoExploreJumps;
short oldMBarHeight;
unsigned short keyMap[8];
DialogPtr warningDialog;
CTabHandle pureWhiteClut;
CTabHandle origClut;
CTabHandle colorCluts[7];
RgnHandle oldGrayRgn = NULL;
RgnHandle screensRgn = NULL;
uint32_t randomSeed;

/* name is a guess */
int32_t screenGamma = 0x00010000; /* 0x00575878 — 16.16, 1.0 = full brightness */

/* the port sets no gamma: the fade only takes its time */
#define SetScreenGamma(level) ((void)(level))

/* where an escape pod comes down: a known stellar with a shipyard; -1: none */
// FUNCTION: EVNOVA 0x00467710
short EscapeStellarSearch(short sys)
{
    short i;

    for (i = 0; i < kMaxSystems; i++)
        systemFlag[i] = 0;
    systemFlag[sys] = 1;
    return RecursiveEscapeStellarSearch(sys);
}

// FUNCTION: EVNOVA 0x004677a0
short RecursiveEscapeStellarSearch(short sys)
{
    short i;
    short j;
    short link;
    short stellar;

    systemFlag[sys] = 1;

    for (i = 0; i < kMaxSystemLinks; i++) {
        if (systemData[sys].links[i] == -1)
            continue;
        link = systemData[sys].links[i];
        if (systemData[link].loaded == 0)
            continue;
        if (systemData[link].known == 0)
            continue;
        if (systemData[link].exploreLevel <= kSystemUnexplored)
            continue;
        if (systemFlag[link] != 0)
            continue;
        for (j = 0; j < kNavSlots; j++) {
            stellar = systemData[link].navDefault[j];
            if (stellar == -1)
                continue;
            if (stellarData[stellar].loaded == 0)
                continue;
            if (!StellarIsNormalLandable(&stellarData[stellar]))
                continue;
            if ((stellarData[stellar].flags & kSpobHasShipyard) == 0)
                continue;
            if (stellarData[stellar].minStatus != kMinStatusNever &&
                    (playerRecord[link] >= stellarData[stellar].minStatus
                     || stellarData[stellar].minStatus == kMinStatusAlways))
                return stellar;
        }
    }

    for (i = 0; i < kMaxSystemLinks; i++) {
        if (systemData[sys].links[i] == -1)
            continue;
        link = systemData[sys].links[i];
        if (systemData[link].loaded == 0)
            continue;
        if (systemData[link].known == 0)
            continue;
        if (systemData[link].exploreLevel <= kSystemUnexplored)
            continue;
        if (systemFlag[link] != 0)
            continue;
        stellar = RecursiveEscapeStellarSearch(link);
        if (stellar != -1)
            return stellar;
    }
    return -1;
}

/* the systems up to maxDepth jumps around sys become explored to this level */
// FUNCTION: EVNOVA 0x00467970
void AutoSetExploration(short sys, short maxDepth, short level)
{
    short i;
    short j;
    short link;

    for (i = 0; i < kMaxSystems; i++)
        systemFlag[i] = 0;

    maxAutoExploreJumps = maxDepth;
    RecursiveAutoExplore(sys, 0, level);

    for (i = 0; i < kMaxSystems; i++) {
        if (systemData[i].loaded != 0 && systemData[i].prepared != 0 &&
            systemData[i].exploreLevel > kSystemUnexplored) {
            systemData[i].known = 1;
            for (j = 0; j < kMaxSystemLinks; j++) {
                if (systemData[i].links[j] != -1) {
                    link = FindActiveCoLocatedSystem(systemData[i].links[j]);
                    if (link != -1)
                        systemData[link].known = 1;
                }
            }
        }
    }
}

// FUNCTION: EVNOVA 0x00467ab0
void RecursiveAutoExplore(short sys, short depth, short level)
{
    short i;
    short coloc;

    if (depth > maxAutoExploreJumps)
        return;
    if (systemFlag[sys] != 0)
        return;
    systemFlag[sys] = 1;

    ExploreNebulaeFromSystem(sys);

    if (systemData[sys].exploreLevel < level)
        systemData[sys].exploreLevel = level;

    coloc = FindFirstCoLocatedSystem(sys);
    if (coloc != sys && coloc >= 0 && coloc < kMaxSystems) {
        if (systemData[coloc].exploreLevel < level)
            systemData[coloc].exploreLevel = level;
    }

    for (i = 0; i < kMaxSystemLinks; i++) {
        if (systemData[sys].links[i] != -1) {
            coloc = FindActiveCoLocatedSystem(systemData[sys].links[i]);
            if (coloc != -1)
                RecursiveAutoExplore(coloc, depth + 1, level);
        }
    }
}

/* the nebulae that sys lies in become explored */
// FUNCTION: EVNOVA 0x00467bd0
void ExploreNebulaeFromSystem(short sys)
{
    Rect box;
    Point pt;
    short i;

    for (i = 0; i < kMaxNebulae; i++) {
        if (nebulaData[i].loaded != 0 && nebulaData[i].explored == 0) {
            SetRect(&box, nebulaData[i].xPos, nebulaData[i].yPos,
                    nebulaData[i].xPos + nebulaData[i].width,
                    nebulaData[i].yPos + nebulaData[i].height);
            InsetRect(&box, 8, 8);
            pt.h = systemData[sys].pos.h;
            pt.v = systemData[sys].pos.v;
            if (PtInRectPoint(pt, &box) != 0) {
                nebulaData[i].explored = 1;
                crashlog_mission_bit_set("exploring nebula", 0, i + kFirstResourceID, -1,
                                         nebulaData[i].onExplore);
                EvalMissionBitSetString(nebulaData[i].onExplore);
            }
        }
    }
}

// FUNCTION: EVNOVA 0x00467cf0
void DisplayMessage(short index)
{
    unsigned char text[256];

    if (!LoadPluginString(index + kMessageBuoyStrList - 1, (char *)text))
        GetIndString(text, kMessageBuoyStrList, index);
    DisplayComm((char *)text, kCommFramesBuoy, 0, kCommTextSize, &rgbWhite, 0, 0);
}

/* percent of the full brightness; duration in ms */
// FUNCTION: EVNOVA 0x00467d60
void FadeGammaTo(uint32_t percent, uint32_t duration)
{
    uint32_t target;
    uint32_t start;
    uint32_t elapsed;
    int32_t delta;

    target = (percent << 16) / 100;
    delta = target - screenGamma;
    if (duration != 0) {
        start = ReadTickMilliseconds();
        do {
            elapsed = ReadTickMilliseconds() - start;
            if (elapsed > duration)
                elapsed = duration;
            SetScreenGamma(IMFixMul((elapsed << 16) / duration, delta));
        } while (elapsed < duration);
    }
    screenGamma = target;
}

// FUNCTION: EVNOVA 0x00467de0
void FadeScreenOut(void)
{
    if (screenFaded != 0 || inBackground != 0)
        return;
    ScreenEndScene();
    if (settings.windowed == 0)
        FadeGammaTo(0, kFadeMillis);
    screenFaded = 1;
}

// FUNCTION: EVNOVA 0x00467e20
void FadeScreenIn(void)
{
    if (screenFaded == 0)
        return;
    ScreenEndScene();
    if (settings.windowed == 0)
        FadeGammaTo(100, kFadeMillis);
    screenFaded = 0;
}

/* makes the screen pct percent white in a jump; empty on Windows */
// FUNCTION: EVNOVA 0x00467e60
void OnTheFlyWhiteFade(short pct)
{
}

/* empty */
// FUNCTION: EVNOVA 0x00467e70
void RestoreOrigClut(void)
{
}

// FUNCTION: EVNOVA 0x00467e80
Boolean ShipCanCloak(ShipObj *ship)
{
    short i;
    short j;
    Boolean found;
    Boolean usesFuel;
    Boolean usesShield;

    if (IsDisabled(ship))
        return 0;

    found = 0;
    if (ship->index == 0) {
        for (i = 0; i < kMaxOutfits; i++) {
            if (shipSystems[i] > 0) {
                for (j = 0; j < kOutfMods; j++) {
                    if (outfitSystem[i].modType[j] == kOutfModCloak) {
                        found = 1;
                        /* BUG: modType for modVal: every cloaking device needs fuel, none ever shields */
                        usesFuel = (outfitSystem[i].modType[j] >> 4) & 0xf;
                        usesShield = (outfitSystem[i].modType[j] >> 8) & 0xf;
                        break;
                    }
                }
            }
        }
    } else {
        for (i = 0; i < kDefaultOutfitSlots; i++) {
            if (shipClass[ship->type].defOutfCount[i] > 0) {
                for (j = 0; j < kOutfMods; j++) {
                    if (outfitSystem[shipClass[ship->type].defOutfID[i]].modType[j] == kOutfModCloak) {
                        found = 1;
                        usesFuel = (outfitSystem[shipClass[ship->type].defOutfID[i]].modType[j] >> 4) & 0xf;
                        usesShield = (outfitSystem[shipClass[ship->type].defOutfID[i]].modType[j] >> 8) & 0xf;
                        break;
                    }
                }
            }
        }
    }

    if (found) {
        if (usesFuel) {
            if (ship->fuel <= 0.0f)
                return 0;
        }
        if (usesShield) {
            if (ship->shield <= 0.0f)
                return 0;
        }

        if (ship->index == 0 && ship->jumpTimer > 0.0f
            && (shipClass[ship->type].flags2 & kShipCloaksToJump) == 0)
            return 0;
        return 1;
    }
    return 0;
}

// FUNCTION: EVNOVA 0x004680d0
void DoShipCloak(ShipObj *ship)
{
    if (!ShipIsCloaked(ship)) {
        if (ship->index == 0 && ship->cloakDir <= 0)
            PlaySound(cloakSnd[1], 8, gSoundVolume, gSoundVolume);
        if (ship->cloak <= 0.0f) {
            ship->cloakDir = 1;
        } else {
            if (ship->cloakDir < 0)
                ship->cloakDir = 0;
        }
        if (ship->shield > 0.0f && CloakZeroesShields(ship)) {
            ship->shield = 0;
            if (ship->index == 0)
                statusRedraw[kRedrawShield] = 1;
        }
    }
}

// FUNCTION: EVNOVA 0x00468190
void DoShipUncloak(ShipObj *ship)
{
    if (ShipIsCloaked(ship)) {
        if (ship->index == 0 && ship->cloakDir >= 0)
            PlaySound(cloakSnd[0], 8, gSoundVolume, gSoundVolume);
        if (ship->cloak > 0.0f) {
            ship->cloakDir = -1;
        } else {
            if (ship->cloakDir > 0)
                ship->cloakDir = 0;
        }
    }
}

// FUNCTION: EVNOVA 0x00468210
Boolean SystemTradesGoods(short sysID, short commodity)
{
    short i;

    for (i = 0; i < kNavSlots; i++) {
        if (systemData[sysID].navDefault[i] != -1
                && stellarData[systemData[sysID].navDefault[i]].loaded != 0
                && (stellarData[systemData[sysID].navDefault[i]].flags
                    & kSpobUninhabited) == 0
                && StellarIsNormalLandable(&stellarData[systemData[sysID].navDefault[i]])
                && (stellarData[systemData[sysID].navDefault[i]].flags
                    & kSpobTradeCenter) != 0
                && CalcPortDemand(commodity, stellarData[systemData[sysID].navDefault[i]].flags) != 0)
            return 1;
    }
    return 0;
}

// FUNCTION: EVNOVA 0x004682d0
Boolean SystemHasService(short sysID, short kind)
{
    short i;
    int32_t mask;

    for (i = 0; i < kNavSlots; i++) {
        if (systemData[sysID].navDefault[i] != -1
                && stellarData[systemData[sysID].navDefault[i]].loaded != 0
                && (stellarData[systemData[sysID].navDefault[i]].flags
                    & kSpobUninhabited) == 0
                && StellarIsNormalLandable(&stellarData[systemData[sysID].navDefault[i]])) {
            if (kind == kServiceTrade)
                mask = kSpobTradeCenter;
            if (kind == kServiceOutfitter)
                mask = kSpobHasOutfitter;
            if (kind == kServiceShipyard)
                mask = kSpobHasShipyard;
            if ((stellarData[systemData[sysID].navDefault[i]].flags & mask) != 0)
                return 1;
        }
    }
    return 0;
}

#define kRandMultiplier 16807

/* the 68000's SWAP */
#define SwapHalves(x) (((x) << 16) + ((x) >> 16))

/* Park and Miller's generator in 16-bit halves, like the Mac's Random() */
// FUNCTION: EVNOVA 0x004683b0
short Rand(short range)
{
    uint32_t lo;
    uint32_t temp;
    uint32_t hi;
    uint32_t seed;
    short result;

    if (range == 0) {
        /* BUG: this path never sets result, so Rand(0) returns garbage */
        GetDateTime(&randomSeed);
        randomSeed += ReadTick();
    } else {
        seed = randomSeed;
        lo = kRandMultiplier;
        hi = lo;
        lo *= seed & 0xffff;
        temp = lo;
        temp >>= 16;
        hi *= seed >> 16;
        hi += temp;
        temp = hi;
        temp += temp;
        temp >>= 16;
        lo &= 0xffff;
        lo -= 0x7fffffff;
        hi &= 0x7fff;
        hi = SwapHalves(hi);
        hi += temp;
        lo += hi;
        if ((lo & 0x80000000) != 0)
            lo += 0x7fffffff;
        randomSeed = lo;
        if ((lo & 0xffff) == 0x8000)
            lo &= 0xffff0000;
        temp = range;
        temp *= lo & 0xffff;
        temp >>= 16;
        result = temp;
    }
    return result;
}

/* unused on Windows */
void SetRandSeed(uint32_t seed)
{
    randomSeed = seed;
}

/* unused on Windows */
uint32_t GetRandSeed(void)
{
    return randomSeed;
}

#define kFirstMonthStr  12  /* month 1 is index 13 */
#define kOrdinalSt      25
#define kOrdinalNd      26
#define kOrdinalRd      27
#define kOrdinalTh      28

// FUNCTION: EVNOVA 0x00468450
void DateToMedString(GameDate date, char *out)
{
    Str255 str;

    strcpy(out, datePrefix);
    GetIndString(str, kDateNumberStrList, date.month + kFirstMonthStr);
    PtoCstr(str);
    strcat(out, (char *)str);
    strcat(out, " ");
    NumToString(date.day, str);
    PtoCstr(str);
    strcat(out, (char *)str);
    GetIndString(str, kDateNumberStrList, kOrdinalTh);
    if (date.day % 10 == 1)
        GetIndString(str, kDateNumberStrList, kOrdinalSt);
    if (date.day % 10 == 2)
        GetIndString(str, kDateNumberStrList, kOrdinalNd);
    if (date.day % 10 == 3)
        GetIndString(str, kDateNumberStrList, kOrdinalRd);
    if (date.day >= 11 && date.day <= 13)
        GetIndString(str, kDateNumberStrList, kOrdinalTh);
    PtoCstr(str);
    strcat(out, (char *)str);
    strcat(out, ", ");
    NumToString(date.year, str);
    PtoCstr(str);
    strcat(out, (char *)str);
    strcat(out, dateSuffix);
}

// FUNCTION: EVNOVA 0x00468600
void DateToLongString(GameDate date, char *out)
{
    Str255 str;

    strcpy(out, datePrefix);
    GetIndString(str, kDateNumberStrList, kStrJanuary + date.month - 1);
    PtoCstr(str);
    strcat(out, (char *)str);
    strcat(out, " ");
    NumToString(date.day, str);
    PtoCstr(str);
    strcat(out, (char *)str);
    GetIndString(str, kDateNumberStrList, kOrdinalTh);
    if (date.day % 10 == 1)
        GetIndString(str, kDateNumberStrList, kOrdinalSt);
    if (date.day % 10 == 2)
        GetIndString(str, kDateNumberStrList, kOrdinalNd);
    if (date.day % 10 == 3)
        GetIndString(str, kDateNumberStrList, kOrdinalRd);
    if (date.day >= 11 && date.day <= 13)
        GetIndString(str, kDateNumberStrList, kOrdinalTh);
    PtoCstr(str);
    strcat(out, (char *)str);
    strcat(out, ", ");
    NumToString(date.year, str);
    PtoCstr(str);
    strcat(out, (char *)str);
    strcat(out, dateSuffix);
}

// FUNCTION: EVNOVA 0x004687b0
unsigned char IsDisabled(ShipObj *ship)
{
    if (ship->govt != -1 && (govtData[ship->govt].flags & kGovtAlwaysDisabled) != 0)
        return 1;
    if (ship->index > 0) {
        if (ship->specialMission != -1 && currentMissionObjectives[ship->specialMission].active != 0
                && currentMissions[ship->specialMission].specialShipGoal == kMissionGoalRescue
                && currentMissionObjectives[ship->specialMission].shipObjComplete == 0
                && ship->boarded == 0)
            return 1;
    }
    if (ship->index > 0 && ship->defenseStellar != -1)
        return 0;
    if ((shipClass[ship->type].flags & kShipArmorDisableTenth) != 0) {
        if (ship->armor * 100.0f < ShipArmorCapacity(ship) * kTenthArmorPercent)
            return 1;
    } else {
        if (ship->armor * 100.0f < ShipArmorCapacity(ship) * kDisableArmorPercent)
            return 1;
    }
    return 0;
}

// FUNCTION: EVNOVA 0x004688e0
unsigned char IsDying(ShipObj *ship)
{
    if (ship->deathTimer > 0.0f)
        return 1;
    if (ship->armor <= 0.0f)
        return 1;
    return 0;
}

#define kMaxHiredEscorts 6

// FUNCTION: EVNOVA 0x00468920
unsigned char CanHireEscorts(void)
{
    short i;
    short escorts;

    escorts = 0;
    for (i = 1; i < kMaxShips; i++) {
        if (shipData[i].active != 0 && shipData[i].parentShip == 0 &&
            shipData[i].aiType == kAITypeEscort && shipData[i].specialMission == -1)
            escorts++;
    }
    if (escorts < kMaxHiredEscorts)
        return 1;
    return 0;
}

// FUNCTION: EVNOVA 0x00468990
unsigned char WeaponHasAmmo(ShipObj *ship, short weaponIndex)
{
    if (ship->index != 0 && (weaponStats[weaponIndex].flags2 & kWeapFlagAIRestricted) != 0)
        return 0;
    if (ShipIsCloaked(ship) && (weaponStats[weaponIndex].flags2 & kWeapFireWhileCloaked) == 0)
        return 0;
    if ((weaponStats[weaponIndex].flags2 & kWeapNeedsKeyCarried) != 0 && !KeyCarriedShipTypeOnboard(ship))
        return 0;
    if (weaponStats[weaponIndex].guidance == kGuidanceBay) {
        if (ship->weap[weaponIndex].ammo <= 0)
            return 0;
    } else {
        if (weaponStats[weaponIndex].ammoType >= 0 && weaponStats[weaponIndex].ammoType < kMaxWeapTypes) {
            if (ship->index == 0) {
                if (ship->weap[weaponStats[weaponIndex].ammoType].ammo <= 0)
                    return 0;
            } else if (ship->weap[weaponIndex].ammo <= 0)
                return 0;
        } else if (weaponStats[weaponIndex].ammoType <= -kWeapAmmoFuelBase
                   && ship->fuel < (abs(weaponStats[weaponIndex].ammoType) - kWeapAmmoFuelBase) * kFuelPerAmmoUnit)
            return 0;
    }
    return 1;
}

// FUNCTION: EVNOVA 0x00468af0
unsigned char SystemIsInhabited(short sys)
{
    short i;

    for (i = 0; i <= 3; i++) { /* BUG: 4 of the 16 stellars */
        if (systemData[sys].navDefault[i] != -1) {
            if ((stellarData[systemData[sys].navDefault[i]].flags & kSpobUninhabited) == 0) {
                if (!SpobIsHyperOrWorm(&stellarData[systemData[sys].navDefault[i]]))
                    return 1;
            }
        }
    }
    return 0;
}

/* more than one jump apart; a must be in every system at its place on the map */
// FUNCTION: EVNOVA 0x00468b50
Boolean StellarsAreDistant(short a, short b)
{
    short i;
    short found;
    short count;
    SpobRecord *pb;
    short sysA;
    short sysB;
    SpobRecord *pa;

    if (a < 0 || a >= kMaxStellars)
        return 1;
    pa = &stellarData[a];
    if (!pa->prepared)
        return 0;

    if (b >= 0 && b < kMaxStellars) {
        pb = &stellarData[b];
        if (pa->system < 0 || pa->system >= kMaxSystems || pb->system < 0 || pb->system >= kMaxSystems)
            return 0;
        if (pa->system == pb->system)
            return 0;

        sysA = FindFirstCoLocatedSystem(pa->system);
        sysB = FindFirstCoLocatedSystem(pb->system);
        if (sysA == sysB)
            return 0;

        for (i = 0; i < kMaxSystemLinks; i++) {
            if (systemData[pa->system].links[i] != -1 &&
                    FindFirstCoLocatedSystem(systemData[pa->system].links[i]) == sysB)
                return 0;
            if (systemData[pb->system].links[i] != -1 &&
                    FindFirstCoLocatedSystem(systemData[pb->system].links[i]) == sysA)
                return 0;
        }
    } else {
        if (pa->system < 0 || pa->system >= kMaxSystems)
            return 0;
        sysA = FindFirstCoLocatedSystem(pa->system);
    }

    count = 0;
    found = 0;
    sysA = FindFirstCoLocatedSystem(sysA);
    do {
        count++;
        for (i = 0; i < kNavSlots; i++) {
            if (systemData[sysA].navDefault[i] == pa->index) {
                found++;
                break;
            }
        }
        sysA = systemData[sysA].colocNext;
    } while (sysA != -1);

    if (found != count)
        return 0;
    return 1;
}

// FUNCTION: EVNOVA 0x00468d90
void DrawLegalStatusString(short sys)
{
    int32_t base;
    short haven;
    short clean;
    int32_t status;
    short j;
    short rating;

    status = playerRecord[sys];
    rating = 0;
    if (systemData[sys].govt >= 0 && systemData[sys].govt < kMaxGovts)
        base = govtData[systemData[sys].govt].crimeTol;
    else
        base = govtData[0].crimeTol;

    if (status < 0)
        rating = 2;
    if (status < -base)
        rating = 3;
    if (status < -base * 4)
        rating = 4;
    if (status < -base * 16)
        rating = 5;
    if (status < -base * 64)
        rating = 6;
    if (status < -base * 256)
        rating = 7;
    if (status < -base * 1024)
        rating = 8;
    if (status < -base * 4096)
        rating = 9;
    if (status == 0)
        rating = 1;
    if (status > 0)
        rating = 10;
    if (status > base * 4)
        rating = 11;
    if (status > base * 16)
        rating = 12;
    if (status > base * 64)
        rating = 13;
    if (status > base * 256)
        rating = 14;
    if (status > base * 1024)
        rating = 15;

    haven = clean = 0;
    for (j = 0; j < 3; j++) { /* BUG: 3 of the 16 stellars */
        if (systemData[sys].navDefault[j] != -1 && stellarData[systemData[sys].navDefault[j]].loaded &&
                !SpobUninhabited(&stellarData[systemData[sys].navDefault[j]]) &&
                StellarIsNormalLandable(&stellarData[systemData[sys].navDefault[j]])) {
            if (stellarData[systemData[sys].navDefault[j]].dominated != 0)
                haven++;
            else
                clean++;
        }
    }
    if (haven > 0) {
        if (clean > 0)
            rating = 16;
        else
            rating = 17;
    }

    if (systemData[sys].govt >= 0 && (govtData[systemData[sys].govt].flags & kGovtXenophobic) != 0)
        rating = 0;

    if (rating == 0)
        DrawIndString(kGameStrList, kStrNA);
    else
        DrawString(legalStatusStrings[rating]);
}

// FUNCTION: EVNOVA 0x00469030
void DrawCombatRatingString(void)
{
    short rating;

    rating = 0;
    if (playerKills > 0)
        rating = 1;
    if (playerKills >= 100)
        rating = 2;
    if (playerKills >= 200)
        rating = 3;
    if (playerKills >= 400)
        rating = 4;
    if (playerKills >= 800)
        rating = 5;
    if (playerKills >= 1600)
        rating = 6;
    if (playerKills >= 3200)
        rating = 7;
    if (playerKills >= 6400)
        rating = 8;
    if (playerKills >= 12800)
        rating = 9;
    if (playerKills >= 25600)
        rating = 10;
    DrawString(ratingStrings[rating]);
}

// FUNCTION: EVNOVA 0x00469100
int32_t PlayerShipTradeInPrice(void)
{
    short i;
    int32_t value;
    int32_t cost;

    value = shipClass[shipData->type].cost * 0.25;
    for (i = 0; i < kMaxOutfits; i++) {
        if (shipSystems[i] > 0 && outfitSystem[i].persistent == 0) {
            cost = AdjustedItemCost(&outfitSystem[i], &shipClass[shipData->type]);
            value += cost * shipSystems[i] * 0.5;
        }
    }
    if (value < 0)
        value = 0;
    return value;
}

/* a weapon on board fires what weapon weapIndex fires */
// FUNCTION: EVNOVA 0x00469230
Boolean PlayerCanUseAmmoType(short weapIndex)
{
    short i;

    for (i = 0; i < kMaxWeapTypes; i++) {
        if (shipData->weap[i].count > 0) { /* BUG: the first bay ends the search: ammunition of later launchers is refused */
            if (weaponStats[i].guidance == kGuidanceBay) {
                if (weaponStats[i].ammoType == weaponStats[weapIndex].ammoType)
                    return 1;
                return 0;
            }
            if (weapIndex == weaponStats[i].ammoType)
                return 1;
            /* BUG: finds a launcher that shares the ammunition and does nothing about it */
            if (weaponStats[weapIndex].ammoType >= 0 && weaponStats[weapIndex].ammoType < kMaxWeapTypes
                    && weaponStats[i].ammoType == weaponStats[weapIndex].ammoType)
                ;
        }
    }
    return 0;
}

#define kPanCutoff    200
#define kPanNear      850
#define kPanHalfWidth 200

/* channel: EV's mixer voice, -1 any; ignored */
// FUNCTION: EVNOVA 0x004692e0
Boolean PlaySoundDistance(short channel, SoundRef sound, short priority, FloatPoint *pos, FloatPoint *listener)
{
    int32_t dy;
    int32_t dx;
    int32_t distSq;
    short floorVol;
    short leftVol;
    short rightVol;

    leftVol = rightVol = gSoundVolume;
    if (gSoundVolume > 0) {
        dx = pos->x - listener->x;
        dy = pos->y - listener->y;
        distSq = dx * dx + dy * dy;
        if (distSq > 0) {
            if (distSq > kPanCutoff * kPanCutoff) {
                if (dx > kPanHalfWidth) {
                    leftVol = gSoundVolume * kPanNear * kPanNear / distSq;
                    rightVol = gSoundVolume * kPanCutoff * kPanCutoff / distSq;
                } else if (dx < -kPanHalfWidth) {
                    leftVol = gSoundVolume * kPanCutoff * kPanCutoff / distSq;
                    rightVol = gSoundVolume * kPanNear * kPanNear / distSq;
                } else {
                    leftVol = rightVol = gSoundVolume * kPanNear * kPanNear / distSq;
                }
                floorVol = gSoundVolume / 8;
                if (floorVol < 1)
                    floorVol = 1;
                if (leftVol < floorVol)
                    leftVol = floorVol;
                if (rightVol < floorVol)
                    rightVol = floorVol;
                if (leftVol > gSoundVolume)
                    leftVol = gSoundVolume;
                if (rightVol > gSoundVolume)
                    rightVol = gSoundVolume;
            }
        }
    }
    PlaySound(sound, priority, leftVol, rightVol);
    return 1;
}

/* empty on Windows */
// FUNCTION: EVNOVA 0x00469480
void CheckSpeechMgr(void)
{
}

/* empty on Windows */
// FUNCTION: EVNOVA 0x00469490
void SpeakIt(char *msg, short flag)
{
}

/* the player has room for one more; outfitIndex and weapIndex may be -1 */
// FUNCTION: EVNOVA 0x004694a0
Boolean CanBuyFighter(short shipType, short outfitIndex, short weapIndex)
{
    short limit;
    short count;
    short i;
    short m;

    if (outfitIndex == -1 && weapIndex == -1) {
        for (i = 0; i < kMaxWeapTypes; i++) {
            if (shipData->weap[i].count > 0 &&
                weaponStats[i].guidance == kGuidanceBay &&
                weaponStats[i].ammoType - kFirstResourceID == shipType) {
                weapIndex = i;
                break;
            }
        }
        if (weapIndex == -1) {
            for (i = 0; i < kMaxWeapTypes; i++) {
                if (shipData->weap[i].count > 0 &&
                    weaponStats[i].guidance == kGuidanceBay &&
                    shipClass[weaponStats[i].ammoType - kFirstResourceID].spriteIndex ==
                        shipClass[shipType].spriteIndex) {
                    weapIndex = i;
                    break;
                }
            }
        }
        if (weapIndex == -1)
            return 0;
        for (i = 0; i < kMaxOutfits; i++) {
            for (m = 0; m < kOutfMods; m++) {
                if (outfitSystem[i].techLevel < kOutfTechAbsent &&
                    outfitSystem[i].modType[m] == kOutfModAmmo &&
                    weapIndex == outfitSystem[i].modVal[m]) {
                    outfitIndex = i;
                    break;
                }
            }
        }
        if (outfitIndex == -1)
            return 0;
        count = shipData->weap[weapIndex].ammo;
    } else {
        if (outfitIndex == -1 || weapIndex == -1)
            return 0;
        count = shipSystems[outfitIndex];
    }

    if (weaponStats[weapIndex].maxAmmo > 0)
        limit = weaponStats[weapIndex].maxAmmo * shipData->weap[weapIndex].count;
    else
        limit = outfitSystem[outfitIndex].maxCount;

    for (m = 1; m < kMaxShips; m++) {
        if (shipData[m].active != 0 &&
            shipType == shipData[m].type &&
            shipData[m].parentShip == 0 &&
            shipData[m].aiType == kAITypeFighter &&
            shipData[m].specialMission == -1)
            count++;
    }
    if (count < limit)
        return 1;
    return 0;
}

#define kMaxHolds 32000

/* the player's ship and the traders that escort him */
// FUNCTION: EVNOVA 0x00469760
short TotalFleetHolds(void)
{
    short i;
    int32_t total;

    total = ShipTotalHolds();
    for (i = 1; i < kMaxShips; i++) {
        if (shipData[i].active != 0 && !IsDying(&shipData[i])
                && shipData[i].parentShip == 0 && shipData[i].aiType == kAITypeEscort
                && shipData[i].specialMission == -1
                && shipClass[shipData[i].type].inherentAI <= kAITypeBraveTrader)
            total += shipClass[shipData[i].type].cargo;
    }
    if (total > kMaxHolds)
        total = kMaxHolds;
    return total;
}

/* the cargo that is lost with this ship: its part of the fleet's holds */
// FUNCTION: EVNOVA 0x00469810
void DestroyPartialFleetCargo(short shipIndex)
{
    double shipHolds;
    double fleetHolds;
    double totalCargo;
    double ratio;
    double lostCargo;
    int32_t share;
    short i;

    if (shipIndex == 0) {
        shipHolds = ShipTotalHolds();
    } else {
        shipHolds = shipClass[shipData[shipIndex].type].cargo;
    }
    fleetHolds = ShipTotalHolds();
    for (i = 1; i < kMaxShips; i++) {
        if (shipData[i].active != 0 && (!IsDying(&shipData[i]) || i == shipIndex)
                && shipData[i].curSystem == shipData->curSystem
                && shipData[i].parentShip == 0 && shipData[i].aiType == kAITypeEscort
                && shipData[i].specialMission == -1
                && shipClass[shipData[i].type].inherentAI <= kAITypeBraveTrader)
            fleetHolds += shipClass[shipData[i].type].cargo;
    }
    totalCargo = 0.0;
    for (i = 0; i <= kLastCommodity; i++)
        totalCargo += shipData->cargo[i];
    for (i = 0; i < kMaxJunks; i++)
        totalCargo += junkData[i].held;
    ratio = shipHolds / fleetHolds;
    if (ratio > 1.0)
        ratio = 1.0;
    lostCargo = ratio * totalCargo;

    for (i = 0; i <= kLastCommodity; i++) {
        share = shipData->cargo[i] * ratio;
        if (shipData->cargo[i] <= share) {
            shipData->cargo[i] = 0;
        } else {
            shipData->cargo[i] -= share;
        }
        shipData[shipIndex].cargo[i] = share;
        if (shipData->cargo[i] < 0)
            shipData->cargo[i] = 0;
    }
    for (i = 0; i < kMaxJunks; i++) {
        share = junkData[i].held * ratio;
        if (junkData[i].held < share) {
            junkData[i].held = 0;
        } else {
            junkData[i].held -= share;
        }
        if (junkData[i].held < 0)
            junkData[i].held = 0;
    }
    statusRedraw[kRedrawCargo] = 1;
    ResetPlayerPrecalcedValues();
}

/* reads the keyboard once for all calls of QuickKeyCheck in this frame */
// FUNCTION: EVNOVA 0x00469c90
void QuickKeyCheckHandler(void)
{
    quickKeyCheckResult = 0;
}

// FUNCTION: EVNOVA 0x00469ca0
unsigned char QuickKeyCheck(short scanCode)
{
    short i;

    if (ignoreKeys)
        return 0;
    if (escortMenuOnscreen > 0) {
        for (i = 0; i < kEscortTypes + 1; i++) {
            if (scanCode == keyPrefs.quickKey[i])
                return 0;
        }
    }
    return KeyboardIsPressed(scanCode);
}

// FUNCTION: EVNOVA 0x00469cf0
unsigned char QuickKeyCheckPlusEscorts(short scanCode)
{
    if (ignoreKeys)
        return 0;
    return KeyboardIsPressed(scanCode);
}

// FUNCTION: EVNOVA 0x00469d10
unsigned char KeyCheck(short scanCode)
{
    KeyboardKbhit();
    return KeyboardIsPressed(scanCode);
}

/* kDemand...; 0: goods the port leaves out */
// FUNCTION: EVNOVA 0x00469d30
short CalcPortDemand(short commodity, uint32_t flags)
{
    switch (commodity) {
    case 0:
        if ((flags & kSpobDemandLow0) != 0)
            return kDemandLow;
        if ((flags & kSpobDemandMedium0) != 0)
            return kDemandMedium;
        if ((flags & kSpobDemandHigh0) != 0)
            return kDemandHigh;
        break;
    case 1:
        if ((flags & kSpobDemandLow1) != 0)
            return kDemandLow;
        if ((flags & kSpobDemandMedium1) != 0)
            return kDemandMedium;
        if ((flags & kSpobDemandHigh1) != 0)
            return kDemandHigh;
        break;
    case 2:
        if ((flags & kSpobDemandLow2) != 0)
            return kDemandLow;
        if ((flags & kSpobDemandMedium2) != 0)
            return kDemandMedium;
        if ((flags & kSpobDemandHigh2) != 0)
            return kDemandHigh;
        break;
    case 3:
        if ((flags & kSpobDemandLow3) != 0)
            return kDemandLow;
        if ((flags & kSpobDemandMedium3) != 0)
            return kDemandMedium;
        if ((flags & kSpobDemandHigh3) != 0)
            return kDemandHigh;
        break;
    case 4:
        if ((flags & kSpobDemandLow4) != 0)
            return kDemandLow;
        if ((flags & kSpobDemandMedium4) != 0)
            return kDemandMedium;
        if ((flags & kSpobDemandHigh4) != 0)
            return kDemandHigh;
        break;
    case 5:
        if ((flags & kSpobDemandLow5) != 0)
            return kDemandLow;
        if ((flags & kSpobDemandMedium5) != 0)
            return kDemandMedium;
        if ((flags & kSpobDemandHigh5) != 0)
            return kDemandHigh;
        break;
    }
    return 0;
}

/* fills dockedPortShipTypes[], the greatest dispWeight first */
// FUNCTION: EVNOVA 0x00469e90
void SetupPortAvailableShipTypes(SpobRecord *port)
{
    short i;
    short j;
    short k;
    short threshold;
    short best;
    Boolean avail[kMaxShipTypes];

    if (port == 0)
        return;

    for (i = 0; i < kMaxShipTypes; i++)
        dockedPortShipTypes[i] = -1;

    k = 0;
    for (i = 0; i < kMaxShipTypes; i++) {
        avail[i] = 0;
        if (shipClass[i].techLevel >= 0) {
            if (shipClass[i].techLevel <= port->techLevel)
                avail[i] = 1;
            else {
                for (j = 0; j < kSpecialTechs; j++) {
                    if (port->specialTech[j] == shipClass[i].techLevel) {
                        avail[i] = 1;
                        break;
                    }
                }
            }
        }

        if (avail[i]) {
            if (shipBuyMode == kModeBuyShip) {
                if (shipClass[i].buyRandom == 0 || shipClass[i].dailySaleRoll > shipClass[i].buyRandom)
                    avail[i] = 0;
            } else {
                if (shipClass[i].hireRandom == 0
                        || shipClass[i].dailyHireRoll * IS_REGISTERED()
                                > shipClass[i].hireRandom)
                    avail[i] = 0;
            }
        }

        if (avail[i]) {
            if (shipClass[i].flags3 & kShipHideIfRequireUnmet) {
                if (!PlayerMeetsRequirements(shipClass[i].requires[0], shipClass[i].requires[1]))
                    avail[i] = 0;
            }
        }

        if (avail[i]) {
            if (shipClass[i].flags3 & kShipHideIfUnavailable) {
                if (!EvalMissionBitTestString(shipClass[i].availability))
                    avail[i] = 0;
            }
        }

        if (avail[i]) {
            if (shipClass[i].dispWeight > threshold || k == 0)
                threshold = shipClass[i].dispWeight;
            k++;
        }
    }

    for (i = 0; i < kMaxShipTypes; i++) {
        if (avail[i] && (shipClass[i].flags3 & kShipSupersedes)) {
            for (k = i + 1; k < kMaxShipTypes; k++) {
                if (shipClass[k].dispWeight == shipClass[i].dispWeight)
                    avail[k] = 0;
            }
        }
    }

    k = 0;
    do {
        j = 0;
        best = 0;
        for (i = 0; i < kMaxShipTypes; i++) {
            if (avail[i]) {
                if (shipClass[i].dispWeight >= threshold) {
                    dockedPortShipTypes[k] = i;
                    k++;
                    avail[i] = 0;
                } else if (shipClass[i].dispWeight > best || j == 0) {
                    best = shipClass[i].dispWeight;
                }
                j++;
            }
        }
        threshold = best;
    } while (j > 0);
}

/* true when the list has changed */
// FUNCTION: EVNOVA 0x0046a220
Boolean SetupPortAvailableItems(SpobRecord *port)
{
    short i;
    short j;
    short count; /* then a second outfit, then the next slot */
    short threshold;
    short best;
    short saved[kMaxOutfits];
    Boolean avail[kMaxOutfits];

    if (port == 0)
        return 1;

    count = 0;
    for (i = 0; i < kMaxOutfits; i++) {
        saved[i] = dockedPortItems[i];
        dockedPortItems[i] = -1;
        avail[i] = 0;
        if ((port->flags2 & kSpobBuysAnyOutfit) && shipSystems[i] > 0
                && !(outfitSystem[i].flags & kOutfCantSell))
            avail[i] = 1;
        if (outfitSystem[i].techLevel >= 0 && outfitSystem[i].techLevel < kOutfTechAbsent) {
            if (outfitSystem[i].techLevel <= port->techLevel)
                avail[i] = 1;
            else {
                for (j = 0; j < kSpecialTechs; j++) {
                    if (port->specialTech[j] == outfitSystem[i].techLevel) {
                        avail[i] = 1;
                        break;
                    }
                }
            }
        }

        if (avail[i]) {
            if ((outfitSystem[i].flags & kOutfTestAvailability) && shipSystems[i] <= 0)
                avail[i] = EvalMissionBitTestString(outfitSystem[i].availability);
        }

        if (avail[i]) {
            if ((outfitSystem[i].flags & kOutfCheckRequire) && shipSystems[i] <= 0)
                avail[i] = PlayerMeetsRequirements(outfitSystem[i].requires[0], outfitSystem[i].requires[1]);
        }

        if (avail[i]) {
            if (shipSystems[i] <= 0) {
                if (outfitSystem[i].buyRandom <= 0
                        || outfitSystem[i].dailyRoll
                                > outfitSystem[i].buyRandom)
                    avail[i] = 0;
            } else
                outfitSystem[i].dailyRoll = 0;
        }

        if (outfitSystem[i].flags & kOutfSellAnywhere) {
            if (shipSystems[i] > 0)
                avail[i] = 1;
        }

        if (avail[i]) {
            if (outfitSystem[i].dispWeight > threshold || count == 0)
                threshold = outfitSystem[i].dispWeight;
            count++;
        }
    }

    for (i = 0; i < kMaxOutfits; i++) {
        if (avail[i] && (outfitSystem[i].flags & kOutfSupersedes)) {
            for (count = i + 1; count < kMaxOutfits; count++) {
                if (outfitSystem[count].dispWeight == outfitSystem[i].dispWeight)
                    avail[count] = 0;
            }
        }
    }

    count = 0;
    do {
        j = 0;
        best = 0;
        for (i = 0; i < kMaxOutfits; i++) {
            if (avail[i]) {
                if (outfitSystem[i].dispWeight >= threshold) {
                    dockedPortItems[count] = i;
                    count++;
                    avail[i] = 0;
                } else if (outfitSystem[i].dispWeight > best || j == 0) {
                    best = outfitSystem[i].dispWeight;
                }
                j++;
            }
        }
        threshold = best;
    } while (j > 0);

    for (i = 0; i < kMaxOutfits; i++) {
        if (saved[i] != dockedPortItems[i])
            return 1;
    }
    return 0;
}

// FUNCTION: EVNOVA 0x0046a5d0
short TotalCargo(ShipObj *ship)
{
    short i;
    short total;

    total = 0;
    for (i = 0; i <= kLastCommodity; i++)
        total += ship->cargo[i];
    if (ship->index == 0) {
        for (i = 0; i < kMaxActiveMissions; i++) {
            if (currentMissionObjectives[i].active != 0 && currentMissions[i].cargoLoaded != 0
                    && currentMissions[i].cargoQty >= 0)
                total += currentMissions[i].cargoQty;
        }
        for (i = 0; i < kMaxJunks; i++) {
            if (junkData[i].held > 0)
                total += junkData[i].held;
        }
    }
    return total;
}

// FUNCTION: EVNOVA 0x0046a680
Boolean PlayerHasAnyCargo(void)
{
    short i;

    for (i = 0; i <= kLastCommodity; i++) {
        if (shipData[0].cargo[i] > 0)
            return 1;
    }
    for (i = 0; i < kMaxActiveMissions; i++) {
        if (currentMissionObjectives[i].active != 0 && currentMissions[i].cargoLoaded != 0
                && currentMissions[i].cargoType != -1 && currentMissions[i].cargoQty >= 0)
            return 1;
    }
    for (i = 0; i < kMaxJunks; i++) {
        if (junkData[i].held > 0)
            return 1;
    }
    return 0;
}

/* the player's ship alone */
// FUNCTION: EVNOVA 0x0046a730
short ShipTotalHolds(void)
{
    short holds;
    short i;
    short j;

    holds = shipClass[shipData->type].cargo;
    for (i = 0; i < kMaxOutfits; i++) {
        if (shipSystems[i] > 0) {
            for (j = 0; j < kOutfMods; j++) {
                if (outfitSystem[i].modType[j] == kOutfModCargo)
                    holds += outfitSystem[i].modVal[j] * shipSystems[i];
            }
        }
    }
    return holds;
}

// FUNCTION: EVNOVA 0x0046a7c0
short TotalMissionCargoSpace(void)
{
    short holds;
    short fleetHolds;
    short cargo;
    short missionUnits;
    short i;
    short spare;
    short result;

    holds = ShipTotalHolds();
    fleetHolds = TotalFleetHolds();
    cargo = TotalCargo(shipData);
    missionUnits = 0;
    for (i = 0; i < kMaxActiveMissions; i++) {
        if (currentMissionObjectives[i].active != 0 && currentMissions[i].cargoLoaded != 0
                && currentMissions[i].cargoQty >= 0)
            missionUnits += currentMissions[i].cargoQty;
    }
    if (fleetHolds > holds) {
        spare = cargo - missionUnits - (fleetHolds - holds);
        if (spare < 0)
            spare = 0;
        spare += missionUnits;
        result = holds - spare;
    } else {
        result = holds - cargo;
    }
    return result;
}

/* draws the whole game window anew */
// FUNCTION: EVNOVA 0x0046a870
void RefreshSAT(void)
{
    Rect box;
    Rect strip;

    if (creatingPilotFile != 0 || gPause != 0)
        return;
    if (!sw_depth_ok(gSpriteWorld))
        return;

    SWSetPortToBackground(gSpriteWorld);
    SetSystemBackgroundColor();
    PaintRect(&gSpriteWorld->windRect);
    RGBForeColor(blackColor);
    SWSetPortToWorkArea(gSpriteWorld);
    SetSystemBackgroundColor();
    PaintRect(&gSpriteWorld->windRect);
    RGBForeColor(blackColor);
    SWSetPortToWindow(gSpriteWorld);

    if (playerIsLanded == 0)
        SWUpdateSpriteWorld(gSpriteWorld, 0);

    if (commCount >= 0) {
        RedrawComm(1);
        SWSetPortToWindow(gSpriteWorld);
        BlitPixieFloatingRectDrawProc(gSpriteWorld->backFrameP, gSpriteWorld->workFrameP,
                                      &commRect, &commRect, 0, gSpriteWorld->backgroundValue);
    }

    CopyBits(GetPortBitMapForCopyBits(gSpriteWorld->workFrameP->framePort),
             GetPortBitMapForCopyBits(GetCWindowGrafPort(gWind)),
             &gSpriteWorld->workFrameP->frameRect,
             &gSpriteWorld->windowFrameP->frameRect,
             srcCopy, NULL);

    CopyRect(&box, GetCWindowPortRect(gWind));
    box.left = box.right - ceStatusBarWidth; /* F14.14 */
    strip = box;
    OffsetRect(&strip, -strip.left, -strip.top);

    RedrawStatus(0);
    DrawStatusRadar(0);
    SWSetPortToWindow(gSpriteWorld);
    CopyBits(GetGWCPixMap(&loadPort), GetPortBitMapForCopyBits(GetCWindowGrafPort(gWind)),
             &box, &box, srcCopy, NULL);

    if (playerIsLanded == 0) {
        RedrawComm(0);
        FloaterDrawCallback(gSpriteWorld);
    }
    SWSetPortToWindow(gSpriteWorld);
    ScreenEndScene();
}

// FUNCTION: EVNOVA 0x0046aad0
void PlaySound(SoundRef snd, short priority, short leftVol, short rightVol)
{
    ST_PlaySound(snd, priority, (leftVol + rightVol) / 2);
}

// FUNCTION: EVNOVA 0x0046ab00
void AdjustWarpSoundSpeed(double rate)
{
    warpUpSoundSpec.rate = 65536.0 / rate;
    warpUpSoundSpec.leftLevel = gSoundVolume;
    warpUpSoundSpec.rightLevel = gSoundVolume;
}

// FUNCTION: EVNOVA 0x0046ab60
void AdjustSoundVolume(void)
{
    gSoundVolume = settings.volume * 8;
    if (gSoundVolume > kFullVolume)
        gSoundVolume = kFullVolume;
    if (gSoundVolume < kNoVolume)
        gSoundVolume = kNoVolume;
}

// FUNCTION: EVNOVA 0x0046abb0
short ShipAntiInterference(void)
{
    short i;
    short j;
    short total;

    if (playerAntiInterference >= -100)
        return playerAntiInterference;
    total = 0;
    for (i = 0; i < kMaxOutfits; i++) {
        if (shipSystems[i] > 0) {
            for (j = 0; j < kOutfMods; j++) {
                if (outfitSystem[i].modType[j] == kOutfModInterference)
                    total += outfitSystem[i].modVal[j] * shipSystems[i];
            }
        }
    }
    if (total > 100)
        total = 100;
    if (total < -100)
        total = -100;
    playerAntiInterference = total;
    return total;
}

#define GameIsHacked() (shipClass[gameIsHackedIndex].hacked != 0 ? 1 : 0)

/* Captain Hector, who asks for the licence fee */
// FUNCTION: EVNOVA 0x0046ac50
void SpawnNagShip(void)
{
    int32_t j;
    short slot;
    short w;
    short heading;
    float step;
    float total;
    FloatPoint origin;
    unsigned char msg[256];

    if (personData[kPersCaptainHector].shipType < 0)
        return;

    if (totalDaysPlayed <= 14)
        j = 25000;
    else if (totalDaysPlayed < kSharewareGraceDays)
        j = 10000;
    else if (totalDaysPlayed < 60)
        j = 4000;
    else
        j = 500;

    j *= 1 - IS_REGISTERED();

    if (j == 0) {
        if (!GameIsHacked())
            return;
    }

    for (w = 1; w < kMaxShips; w++) {
        if (shipData[w].active != 0 && shipData[w].persType == kPersCaptainHector)
            return;
    }

    if ((j > 0 && Rand(j) == 0) || GameIsHacked()) {
        slot = GenericRandomShipSpawn(shipData->curSystem, 2);
        if (slot != -1) {
            if (totalDaysPlayed > kSharewareGraceDays) {
                ST_PlaySound(beepSnd[kBeepMessage], 1, gSoundVolume);
                GetIndString(msg, kNagStrList, Rand(3) + kHectorAttackFirst);
                DisplayComm((char *)msg, kCommFramesLong, 0, kCommTextSize, &rgbWhite, 0, 0);
            }

            shipData[slot].persType = kPersCaptainHector;
            shipData[slot].type = personData[kPersCaptainHector].shipType;
            shipData[slot].aiType = kAITypeInterceptor;

            total = 0.0f;
            if (totalDaysPlayed >= 60)
                step = 31.0f;
            else
                step = kJumpInSpeed;
            while (step > 0.0f) {
                total += step;
                step -= kJumpInBrake;
            }

            shipData[slot].pos.x = shipData->pos.x;
            shipData[slot].pos.y = shipData->pos.y;

            if (totalDaysPlayed >= 60) {
                heading = shipData->heading;
            } else {
                origin.x = origin.y = 0.0f;
                heading = CalcInterceptAngle(&shipData->pos, &origin);
            }
            Accel(heading, -(total + 500.0), &shipData[slot].pos);

            shipData[slot].heading = heading;
            shipData[slot].dude = -1;
            shipData[slot].aggression = 4;
            shipData[slot].govt = -1;

            for (j = 0; j < kMaxWeapTypes; j++) {
                shipData[slot].weap[j].count = shipClass[shipData[slot].type].weapCount[j];
                shipData[slot].weap[j].ammo = shipClass[shipData[slot].type].weapAmmo[j];
                shipData[slot].weap[j].count += personData[kPersCaptainHector].weapCount[j];
                shipData[slot].weap[j].ammo += personData[kPersCaptainHector].weapAmmo[j];
            }

            shipData[slot].shield = shipClass[shipData[slot].type].shield;
            shipData[slot].armor = shipClass[shipData[slot].type].armor;
            if (personData[kPersCaptainHector].shieldMod > 0.0f) {
                shipData[slot].shield *= personData[kPersCaptainHector].shieldMod;
                shipData[slot].armor *= personData[kPersCaptainHector].shieldMod;
            }

            AISetup(&shipData[slot]);
            AIMakeShipJumpIn(&shipData[slot]);
            shipData[slot].lastInspected = -1;
            shipData[slot].aiTimer = -1.0f;
        }
    }
}

// FUNCTION: EVNOVA 0x0046b210
short AngularDifference(short a, short b)
{
    short diff;

    diff = abs(a - b);
    if ((a >= kHalfCircle) != (b >= kHalfCircle))
        diff = kFullCircle - diff;
    if (diff > kHalfCircle)
        diff = kFullCircle - diff;
    return diff;
}

// FUNCTION: EVNOVA 0x0046b260
Boolean AIHasAfterburner(ShipObj *ship)
{
    short i;

    if (ship->index != 0) {
        for (i = 1; i < kMaxShips; i++) {
            if (i != ship->index && shipData[i].active != 0 && ship->index == shipData[i].swarmLeader)
                return 0;
        }
    }
    if ((shipClass[ship->type].flags & kShipPlanetType) != 0)
        return 0;
    if ((shipClass[ship->type].flags & kShipAlwaysAfterburner) != 0)
        return 1;
    if ((shipClass[ship->type].flags & kShipAfterburnerIfRated) != 0
            && playerKills / shipClass[0].strength
               >= Rand(1344) + 256)
        return 1;
    return 0;
}

/* by chance from 256 kills on, always from 1599 on */
// FUNCTION: EVNOVA 0x0046b330
Boolean AIPerformsComplexManeuvers(ShipObj *ship)
{
    if (playerKills >= Rand(1344) + 256)
        return 1;
    return 0;
}

/* heading lies in the turret's blind spot */
// FUNCTION: EVNOVA 0x0046b360
unsigned char TurretBlindSpot(ShipObj *ship, short heading, short weap)
{
    short facing;
    short diff;
    unsigned char blocked;

    blocked = 0;
    facing = ship->heading;
    diff = AngularDifference(facing, heading);
    if (diff <= 45) {
        if (weaponStats[weap].flags & kWeapTurretBlindFront)
            blocked = 1;
        if (shipClass[ship->type].flags & kShipTurretBlindFront)
            blocked = 1;
    } else if (diff <= 135) {
        if (weaponStats[weap].flags & kWeapTurretBlindSide)
            blocked = 1;
        if (shipClass[ship->type].flags & kShipTurretBlindSide)
            blocked = 1;
    } else {
        if (weaponStats[weap].flags & kWeapTurretBlindRear)
            blocked = 1;
        if (shipClass[ship->type].flags & kShipTurretBlindRear)
            blocked = 1;
    }
    return blocked;
}

/* one of the dude's ship slots, drawn by shipProbs[]; -1: none */
// FUNCTION: EVNOVA 0x0046b4b0
short SelectShipFieldFromDude(DudeRecord *dude, unsigned char allowAll)
{
    short cum[kDudeShipSlots];
    short pick;
    short i;
    short count;
    short total;
    short roll;
    short j;

    total = 0;
    pick = -1;
    count = 0;
    for (i = 0; i < kDudeShipSlots; i++) {
        cum[i] = 0;
        if (dude->shipTypes[i] != -1
            && (shipClass[dude->shipTypes[i]].canAppear != 0 || allowAll != 0)) {
            total += dude->shipProbs[i];
            for (j = 0; j <= i; j++) {
                if (dude->shipTypes[j] != -1
                    && (shipClass[dude->shipTypes[j]].canAppear != 0
                        || allowAll != 0)) {
                    cum[i] += dude->shipProbs[j];
                    count++;
                }
            }
        }
    }
    if (total <= 0 || count == 0)
        return -1;
    while (pick == -1) {
        roll = Rand(total) + 1;
        for (i = kDudeShipSlots - 1; i >= 0; i--) {
            if (roll <= cum[i] && dude->shipTypes[i] != -1
                && (shipClass[dude->shipTypes[i]].canAppear != 0
                    || allowAll != 0))
                pick = i;
        }
    }
    return pick;
}

/* one of the system's dude slots, drawn by dudeProbs[]; -1: none */
// FUNCTION: EVNOVA 0x0046b600
short SelectDudeFieldFromSystem(SystRecord *syst)
{
    short cum[kSystemDudes];
    short pick;
    short i;
    short roll;
    short j;
    short total;

    total = 0;
    pick = -1;
    for (i = 0; i < kSystemDudes; i++) {
        cum[i] = 0;
        if (syst->dudeTypes[i] >= 0 && syst->dudeTypes[i] < kMaxDudes) {
            total += syst->dudeProbs[i];
            for (j = 0; j <= i; j++) {
                if (syst->dudeTypes[j] >= 0 && syst->dudeTypes[j] < kMaxDudes)
                    cum[i] += syst->dudeProbs[j];
            }
        }
    }
    if (total <= 0)
        return -1;
    while (pick == -1) {
        roll = Rand(total) + 1;
        for (i = kSystemDudes - 1; i >= 0; i--) {
            if (roll <= cum[i] && syst->dudeTypes[i] >= 0 && syst->dudeTypes[i] < kMaxDudes)
                pick = i;
        }
    }
    return pick;
}

// FUNCTION: EVNOVA 0x0046b6d0
short SelectFleetFromSystem(SystRecord *syst)
{
    short i;
    short picks[kSystemDudes];
    short cum[kSystemDudes];
    short g;
    short total;
    short k;

    if (syst->fleetCount <= 0)
        return -1;

    g = 0;
    total = 0;
    for (i = 0; i < syst->fleetCount; i++) {
        if (fleetData[syst->fleets[i]].leadShipType != -1 && fleetData[syst->fleets[i]].usable != 0) {
            picks[g] = syst->fleets[i];
            cum[g] = syst->fleetProbs[i];
            total += syst->fleetProbs[i];
            for (k = 0; k < g; k++)
                cum[g] += cum[k];
            g++;
        }
    }

    if (g == 0 || total == 0)
        return -1;

    k = Rand(total) + 1;
    for (i = 0; i < g; i++) {
        if (k <= cum[i])
            return picks[i];
    }
    return -1;
}

/* 1.00, give or take the ship type's skillVar in percent */

/* around 1, up to the type's skillVar percent away */
// FUNCTION: EVNOVA 0x0046b870
float RandomSkillLevel(short type)
{
    return (Rand(shipClass[type].skillVar * 2 + 1) + (100 - shipClass[type].skillVar)) * 0.01;
}

// FUNCTION: EVNOVA 0x0046b8d0
Boolean AlliedWithPlayer(ShipObj *ship)
{
    if (ship->index == 0)
        return 1;
    if (ship->parentShip == 0)
        return 1;
    if (ship->parentShip > 0 && ship->parentShip < kMaxShips && shipData[ship->parentShip].parentShip == 0)
        return 1;
    return 0;
}

/* the system that exists now at the place of sys on the map; -1: none */
// FUNCTION: EVNOVA 0x0046b920
short FindActiveCoLocatedSystem(short sys)
{
    short next;

    if (sys < 0 || sys >= kMaxSystems)
        return -1;
    if (systemData[sys].colocGroup == -1) {
        if (systemData[sys].loaded != 0)
            return sys;
        return -1;
    }
    next = systemData[sys].colocGroup;
    do {
        if (systemData[next].loaded != 0)
            return next;
        next = systemData[next].colocNext;
    } while (next != -1);
    return -1;
}

/* the one that stands for all systems at the place of sys on the map */
// FUNCTION: EVNOVA 0x0046b9b0
short FindFirstCoLocatedSystem(short sys)
{
    if (sys == -1)
        return -1;
    if (systemData[sys].colocGroup == -1)
        return sys;
    return systemData[sys].colocGroup;
}

// FUNCTION: EVNOVA 0x0046b9f0
void HideTheCursor(void)
{
    OSCursorHide();
    cursorHidden = (OSCursorIsVisible() == 0);
}

// FUNCTION: EVNOVA 0x0046ba10
void ShowTheCursor(void)
{
    OSCursorShow();
    cursorHidden = (OSCursorIsVisible() == 0);
}

// FUNCTION: EVNOVA 0x0046ba30
short FindNearestValidShotTarget(ShotObj *shot)
{
    short i;
    short best;
    short bestDist;
    short dx;
    short dy;
    short dist;

    best = -1;
    for (i = 0; i < kMaxShips; i++) {
        if (shipData[i].active != 0 &&
            shipData[i].curSystem == shipData->curSystem &&
            ShotCanHitShip(shot, &shipData[i])) {
            dx = abs((int32_t)shipData[i].pos.x - (int32_t)shot->pos.x);
            dy = abs((int32_t)shipData[i].pos.y - (int32_t)shot->pos.y);
            dist = dx * dx + dy * dy; /* BUG: overflows the short beyond 181 pixels */
            if (dist < bestDist || best == -1) {
                best = i;
                bestDist = dist;
            }
        }
    }
    return best;
}

// FUNCTION: EVNOVA 0x0046bbf0
void SetSystemBackgroundColor(void)
{
    short sys;

    if (shipData[0].curSystem < 0)
        sys = 0;
    else
        sys = shipData[0].curSystem;
    RGBForeColor(&systemData[sys].rgb);
    SWSetBackgroundColor(gSpriteWorld, &systemData[sys].rgb);
}

// FUNCTION: EVNOVA 0x0046bc50
void SetSystemBackgroundBackColor(void)
{
    if (shipData[0].curSystem < 0) {
        BackColor(blackColor);
        return;
    }
    BackColor(&systemData[shipData[0].curSystem].rgb);
}

// FUNCTION: EVNOVA 0x0046bc90
Boolean GovtAllies(short a, short b)
{
    short i;
    short j;

    if (a == b)
        return 1;
    if (a >= 0 && a < kMaxGovts && b >= 0 && b < kMaxGovts) {
        if ((govtData[a].flags & kGovtAlwaysDisabled) != 0 ||
            (govtData[b].flags & kGovtAlwaysDisabled) != 0)
            return 0;

        for (i = 0; i < kGovtClasses; i++) {
            if (govtData[a].classes[i] >= 0) {
                for (j = 0; j < kGovtClasses; j++) {
                    if (govtData[b].allies[j] >= 0 && govtData[b].allies[j] == govtData[a].classes[i])
                        return 1;
                }
            }
            if (govtData[b].classes[i] >= 0) {
                for (j = 0; j < kGovtClasses; j++) {
                    if (govtData[a].allies[j] >= 0 && govtData[a].allies[j] == govtData[b].classes[i])
                        return 1;
                }
            }
        }
    }
    return 0;
}

// FUNCTION: EVNOVA 0x0046bdf0
Boolean GovtEnemies(short a, short b)
{
    short i;
    short j;

    if (a == b)
        return 0;
    if (a >= 0 && b >= 0 && a < kMaxGovts && b < kMaxGovts) {
        if ((govtData[a].flags & kGovtAlwaysDisabled) != 0 ||
            (govtData[b].flags & kGovtAlwaysDisabled) != 0)
            return 0;

        for (i = 0; i < kGovtClasses; i++) {
            if (govtData[a].classes[i] >= 0) {
                for (j = 0; j < kGovtClasses; j++) {
                    if (govtData[b].enemies[j] >= 0 && govtData[b].enemies[j] == govtData[a].classes[i])
                        return 1;
                }
            }
            if (govtData[b].classes[i] >= 0) {
                for (j = 0; j < kGovtClasses; j++) {
                    if (govtData[a].enemies[j] >= 0 && govtData[a].enemies[j] == govtData[b].classes[i])
                        return 1;
                }
            }
        }
    }

    if (!GovtAllies(a, b)) {
        if (a >= 0 && a < kMaxGovts && (govtData[a].flags & kGovtXenophobic) != 0)
            return 1;
        if (b >= 0 && b < kMaxGovts && (govtData[b].flags & kGovtXenophobic) != 0)
            return 1;
    }
    return 0;
}

// FUNCTION: EVNOVA 0x0046bff0
Boolean GovtSharedClass(short a, short b)
{
    short i;

    if (a == b)
        return 1;
    if (a >= 0 && a < kMaxGovts && b >= 0 && b < kMaxGovts) {
        for (i = 0; i < kGovtClasses; i++) {
            /* BUG: a shared class counts only in the same slot of both lists */
            if (govtData[a].classes[i] >= 0 && govtData[a].classes[i] == govtData[b].classes[i])
                return 1;
        }
    }
    return 0;
}

// FUNCTION: EVNOVA 0x0046c080
float ShipDeionizationRate(ShipObj *ship)
{
    short i;
    short j;
    float value;

    value = shipClass[ship->type].deionize;
    if (ship->index == 0) {
        if (playerDeionizeRate >= 0.0f) {
            value = playerDeionizeRate;
        } else {
            for (i = 0; i < kMaxOutfits; i++) {
                if (shipSystems[i] > 0) {
                    for (j = 0; j < kOutfMods; j++) {
                        if (outfitSystem[i].modType[j] == kOutfModDeionizer)
                            value += outfitSystem[i].modVal[j] * 0.01 * shipSystems[i];
                    }
                }
            }
            playerDeionizeRate = value;
        }
    }
    return value;
}

// FUNCTION: EVNOVA 0x0046c160
float ShipIonizationFactor(ShipObj *ship)
{
    short i;
    short j;
    float total;

    total = shipClass[ship->type].ionizeMax;
    if (ship->index == 0) {
        if (playerIonizeMax >= 0.0f) {
            total = playerIonizeMax;
        } else {
            for (i = 0; i < kMaxOutfits; i++) {
                if (shipSystems[i] > 0) {
                    for (j = 0; j < kOutfMods; j++) {
                        if (outfitSystem[i].modType[j] == kOutfModIonAbsorber)
                            total += (float)(outfitSystem[i].modVal[j] * shipSystems[i]);
                    }
                }
            }
            playerIonizeMax = total;
        }
    }
    if (total > 0.0f)
        return ship->ionization / total;
    return 0.0f;
}

/* the system's murk as the player's outfits change it, 0 to 100 */
// FUNCTION: EVNOVA 0x0046c250
short PlayerEffectiveMurk(void)
{
    short i;
    short j;
    short level;

    level = systemData[shipData[0].curSystem].murk;
    if (level < 0)
        level = 0;
    for (i = 0; i < kMaxOutfits; i++) {
        if (shipSystems[i] > 0) {
            for (j = 0; j < kOutfMods; j++) {
                if (outfitSystem[i].modType[j] == kOutfModMurk)
                    level += outfitSystem[i].modVal[j] * shipSystems[i];
            }
        }
    }
    if (level < 0)
        level = 0;
    if (level > 100)
        level = 100;
    return level;
}

// FUNCTION: EVNOVA 0x0046c2f0
Boolean WeaponDisableOnly(short weap)
{
    if ((weaponStats[weap].flags2 & kWeapNotDestroying) != 0)
        return 1;
    return 0;
}

/* moves base from the ship's centre to the barrel that fires next */
// FUNCTION: EVNOVA 0x0046c320
short ModifyShotStartPosition(ShipObj *ship, FloatPoint *base, short weapType, FloatPoint *target)
{
    short group;
    short angle;
    short result;

    if (ship == 0 || base == 0)
        return -1;

    result = -1;
    group = weaponStats[weapType].exitType;
    if (group >= 0 && group <= kWeapExits - 1) {
        angle = ship->sprite->curFrameIndex % shipClass[ship->type].framesPer;
        angle *= 360.0 / (float)shipClass[ship->type].framesPer;

        if ((weaponStats[weapType].flags3 & kWeapClosestExit) && target != 0) {
            ship->weapGroupLane[group] = SelectClosestShotStartPosition(
                ship, base, weapType, angle, group, target);
        }

        if (ship->weapGroupLane[group] < 0 || ship->weapGroupLane[group] > kExitLanes - 1)
            ship->weapGroupLane[group] = Rand(kExitLanes);

        ModifyShotStartPosition2(ship, base, angle, group, ship->weapGroupLane[group]);

        result = ship->weapGroupLane[group];
        ship->weapGroupLane[group] = (ship->weapGroupLane[group] + 1) % kExitLanes;

        if (ship->weapGroupLane[group] < 0 || ship->weapGroupLane[group] > kExitLanes - 1)
            ship->weapGroupLane[group] = Rand(kExitLanes);
    }

    return result;
}

/* the barrel nearest to target */
// FUNCTION: EVNOVA 0x0046c4e0
short SelectClosestShotStartPosition(ShipObj *ship, FloatPoint *base, short unused,
                                    short angle, short mount,
                                    FloatPoint *target)
{
    short best;
    short i;
    FloatPoint pos;
    FloatPoint start;
    float d;
    float bestDist;

    if (ship == 0 || base == 0 || target == 0 || mount < 0 || mount > kWeapExits - 1)
        return 0;
    start.x = base->x;
    start.y = base->y;
    best = -1;
    for (i = 0; i <= kExitLanes - 1; i++) {
        pos.x = start.x;
        pos.y = start.y;
        ModifyShotStartPosition2(ship, &pos, angle, mount, i);
        d = XYFloatSquaredDist(&pos, target);
        if (d < bestDist || best == -1) {
            best = i;
            bestDist = d;
        }
    }
    return best;
}

/* moves pos from the ship's centre to this barrel */
// FUNCTION: EVNOVA 0x0046c5c0
void ModifyShotStartPosition2(ShipObj *ship, FloatPoint *pos, short angle, short mount, short lane)
{
    FloatPoint d;

    if (ship == 0 || pos == 0 || mount < 0 || mount > kWeapExits - 1 || lane < 0 || lane > kExitLanes - 1)
        return;

    d.x = d.y = 0;
    Accel(angle, shipClass[ship->type].weapPos[mount][lane].v, &d);
    Accel((angle + kQuarterCircle) % kFullCircle, shipClass[ship->type].weapPos[mount][lane].h, &d);

    if (d.y < 0.0) {
        d.x *= shipClass[ship->type].compress[0].x;
        d.y *= shipClass[ship->type].compress[0].y;
    } else {
        d.x *= shipClass[ship->type].compress[1].x;
        d.y *= shipClass[ship->type].compress[1].y;
    }
    d.y -= shipClass[ship->type].weapPosZ[mount][lane];

    pos->x += d.x;
    pos->y += d.y;
}

// FUNCTION: EVNOVA 0x0046c7a0
unsigned char ShipIsCloaked(ShipObj *ship)
{
    if (ship->cloak > 24.0f && ship->cloakDir >= 0)
        return 1;
    if (ship->cloak > 8.0f && ship->cloakDir < 0)
        return 1;
    if (ship->cloak > 16.0f)
        return 1;
    return 0;
}

/* today is between firstDate and lastDate; 0 in a field of them: any */
// FUNCTION: EVNOVA 0x0046c800
Boolean CronDateInRange(CronRecord *cron)
{
    if (cron->firstDate.year > 0 && gameTime.year < cron->firstDate.year)
        return 0;
    if (cron->firstDate.month == 0 && cron->firstDate.day > 0) {
        if (gameTime.day < cron->firstDate.day)
            return 0;
    } else if (cron->firstDate.month > 0 && cron->firstDate.day == 0) {
        if (gameTime.month < cron->firstDate.month)
            return 0;
    } else if (cron->firstDate.month > 0) {
        if (cron->firstDate.day > 0) {
            if (gameTime.month * 32 + gameTime.day < cron->firstDate.month * 32 + cron->firstDate.day)
                return 0;
        }
    }
    if (cron->lastDate.year > 0 && gameTime.year > cron->lastDate.year)
        return 0;
    if (cron->lastDate.month == 0 && cron->lastDate.day > 0) {
        if (gameTime.day > cron->lastDate.day)
            return 0;
    } else if (cron->lastDate.month > 0 && cron->lastDate.day == 0) {
        if (gameTime.month > cron->lastDate.month)
            return 0;
    } else if (cron->lastDate.month > 0) {
        if (cron->lastDate.day > 0) {
            if (gameTime.month * 32 + gameTime.day > cron->lastDate.month * 32 + cron->lastDate.day)
                return 0;
        }
    }
    return 1;
}

// FUNCTION: EVNOVA 0x0046c930
unsigned char ShipCanTargetUntargetableShips(ShipObj *ship)
{
    short i;
    short j;

    if (ship->index == 0) {
        if (playerCanTargetUntargetableShips >= 0) {
            if (playerCanTargetUntargetableShips != 0)
                return 1;
        } else {
            playerCanTargetUntargetableShips = 0;
            for (i = 0; i < kMaxOutfits; i++) {
                if (shipSystems[i] > 0) {
                    for (j = 0; j < kOutfMods; j++) {
                        if (outfitSystem[i].modType[j] == kOutfModCloakScanner &&
                            (outfitSystem[i].modVal[j] & kCloakScanUntargetable) != 0) {
                            playerCanTargetUntargetableShips = 1;
                            return 1;
                        }
                    }
                }
            }
        }
    } else {
        for (i = 0; i < kDefaultOutfitSlots; i++) {
            if (shipClass[ship->type].defOutfCount[i] > 0) {
                for (j = 0; j < kOutfMods; j++) {
                    if (outfitSystem[shipClass[ship->type].defOutfID[i]].modType[j] ==
                            kOutfModCloakScanner &&
                        (outfitSystem[shipClass[ship->type].defOutfID[i]].modVal[j] &
                            kCloakScanUntargetable) != 0)
                        return 1;
                }
            }
        }
    }
    return 0;
}

// FUNCTION: EVNOVA 0x0046ca60
unsigned char ShipCanTargetCloakedShips(ShipObj *ship)
{
    short i;
    short j;

    if (ship->index == 0) {
        if (playerCanTargetCloakedShips >= 0) {
            if (playerCanTargetCloakedShips != 0)
                return 1;
        } else {
            playerCanTargetCloakedShips = 0;
            for (i = 0; i < kMaxOutfits; i++) {
                if (shipSystems[i] > 0) {
                    for (j = 0; j < kOutfMods; j++) {
                        if (outfitSystem[i].modType[j] == kOutfModCloakScanner &&
                            (outfitSystem[i].modVal[j] & kCloakScanTargets) != 0) {
                            playerCanTargetCloakedShips = 1;
                            return 1;
                        }
                    }
                }
            }
        }
    } else {
        for (i = 0; i < kDefaultOutfitSlots; i++) {
            if (shipClass[ship->type].defOutfCount[i] > 0) {
                for (j = 0; j < kOutfMods; j++) {
                    if (outfitSystem[shipClass[ship->type].defOutfID[i]].modType[j] ==
                            kOutfModCloakScanner &&
                        (outfitSystem[shipClass[ship->type].defOutfID[i]].modVal[j] &
                            kCloakScanTargets) != 0)
                        return 1;
                }
            }
        }
    }
    return 0;
}

// FUNCTION: EVNOVA 0x0046cb90
Boolean ShipCanScoop(ShipObj *ship)
{
    short i;
    short j;

    if (ship->index == 0) {
        for (i = 0; i < kMaxOutfits; i++) {
            if (shipSystems[i] > 0) {
                for (j = 0; j < kOutfMods; j++) {
                    if (outfitSystem[i].modType[j] == kOutfModMiningScoop)
                        return 1;
                }
            }
        }
    } else {
        for (i = 0; i < kDefaultOutfitSlots; i++) {
            if (shipClass[ship->type].defOutfCount[i] > 0) {
                for (j = 0; j < kOutfMods; j++) {
                    if (outfitSystem[shipClass[ship->type].defOutfID[i]].modType[j] ==
                        kOutfModMiningScoop)
                        return 1;
                }
            }
        }
    }
    return 0;
}

// FUNCTION: EVNOVA 0x0046cc60
void PutSpriteInLayer(SpriteRec *sprite, SpriteLayerRec *layer)
{
    if (sprite == NULL || layer == NULL)
        return;
    if (sprite->parentSpriteLayerP == layer)
        return;
    SWRemoveSprite(sprite);
    SWAddSprite(layer, sprite);
}

// FUNCTION: EVNOVA 0x0046cca0
void GetPlayerContributeBits(uint32_t *lo, uint32_t *hi)
{
    uint32_t bits[2];
    short i;

    bits[0] = shipClass[shipData->type].contributes[0];
    bits[1] = shipClass[shipData->type].contributes[1];
    for (i = 0; i < kMaxRanks; i++) {
        if (rankData[i].active != '\0' && rankData[i].loaded != '\0') {
            bits[0] |= rankData[i].contributes[0];
            bits[1] |= rankData[i].contributes[1];
        }
    }
    for (i = 0; i < kMaxCrons; i++) {
        if (cronEvent[i].active != '\0' && cronEvent[i].loaded != '\0'
                && cronEvent[i].holdoffCounter <= 0) {
            bits[0] |= cronEvent[i].contributes[0];
            bits[1] |= cronEvent[i].contributes[1];
        }
    }
    for (i = 0; i < kMaxOutfits; i++) {
        if (shipSystems[i] > 0) {
            bits[0] |= outfitSystem[i].contributes[0];
            bits[1] |= outfitSystem[i].contributes[1];
        }
    }
    *lo = bits[0];
    *hi = bits[1];
}

// FUNCTION: EVNOVA 0x0046cd80
Boolean PlayerMeetsRequirements(uint32_t reqLo, uint32_t reqHi)
{
    uint32_t bits[2];
    uint32_t got[2];

    GetPlayerContributeBits(&bits[0], &bits[1]);
    got[0] = bits[0] & reqLo;
    got[1] = bits[1] & reqHi;
    if (got[0] == reqLo && got[1] == reqHi)
        return 1;
    return 0;
}

/* systems that one jump crosses */
// FUNCTION: EVNOVA 0x0046cdd0
short ShipJumpsPerJump(ShipObj *ship)
{
    short i;
    short j;
    short total;

    total = 1;
    if (ship->index == 0) {
        for (i = 0; i < kMaxOutfits; i++) {
            if (shipSystems[i] > 0) {
                for (j = 0; j < kOutfMods; j++) {
                    if (outfitSystem[i].modType[j] == kOutfModMultiJump)
                        total += outfitSystem[i].modVal[j];
                }
            }
        }
    } else {
        for (i = 0; i < kDefaultOutfitSlots; i++) {
            if (shipClass[ship->type].defOutfCount[i] > 0) {
                for (j = 0; j < kOutfMods; j++) {
                    if (outfitSystem[shipClass[ship->type].defOutfID[i]].modType[j] ==
                        kOutfModMultiJump)
                        total += outfitSystem[shipClass[ship->type].defOutfID[i]].modVal[j];
                }
            }
        }
    }
    if (total < 1)
        total = 1;
    return total;
}

// FUNCTION: EVNOVA 0x0046cec0
short ShipMaxWeaponRange(ShipObj *ship)
{
    int32_t best;
    int32_t range;
    short i;

    best = 0;
    for (i = 0; i < kMaxWeapTypes; i++) {
        if (ship->weap[i].count > 0 && WeaponHasAmmo(ship, i)) {
            if (weaponStats[i].guidance == kGuidanceBeam
                    || weaponStats[i].guidance == kGuidanceTurretBeam) {
                range = weaponStats[i].beamLength;
            } else if (weaponStats[i].guidance == kGuidanceUnguided
                       || weaponStats[i].guidance == kGuidanceTurret
                       || weaponStats[i].guidance == kGuidanceFrontQuad
                       /* BUG: kGuidanceRearQuad is meant: rear turrets have no range */
                       || weaponStats[i].guidance == kGuidanceFrontQuad) {
                range = weaponStats[i].totalRange;
            } else if (weaponStats[i].guidance == kGuidanceHoming) {
                range = weaponStats[i].totalRange * 0.85;
            } else if (weaponStats[i].guidance == kGuidanceRocket) {
                range = weaponStats[i].totalRange * 0.5;
            } else {
                range = 0;
            }
            if (range > best)
                best = range;
        }
    }
    return (best < 0x7fff) ? best : 0x7fff;
}

/* it jumps at full speed */
// FUNCTION: EVNOVA 0x0046d080
Boolean ShipCanExpiditeJumps(ShipObj *ship)
{
    short i;
    short j;

    if ((shipClass[ship->type].flags2 & kShipJumpsAtSpeed) != 0)
        return 1;
    if (ship->index == 0) {
        for (i = 0; i < kMaxOutfits; i++) {
            if (shipSystems[i] > 0) {
                for (j = 0; j < kOutfMods; j++) {
                    if (outfitSystem[i].modType[j] == kOutfModFastJump)
                        return 1;
                }
            }
        }
    } else {
        for (i = 0; i < kDefaultOutfitSlots; i++) {
            if (shipClass[ship->type].defOutfCount[i] > 0) {
                for (j = 0; j < kOutfMods; j++) {
                    if (outfitSystem[shipClass[ship->type].defOutfID[i]].modType[j] == kOutfModFastJump)
                        return 1;
                }
            }
        }
    }
    return 0;
}

/* the same ship leads both, directly or through others */
// FUNCTION: EVNOVA 0x0046d190
Boolean ShipsShareParent(ShipObj *a, ShipObj *b)
{
    short rootA;
    short rootB;

    if (a == 0 || b == 0)
        return 0;
    rootA = a->index;
    while (shipData[rootA].active != 0 && shipData[rootA].parentShip >= 0
           && shipData[rootA].parentShip < kMaxShips && rootA != shipData[rootA].parentShip)
        rootA = shipData[rootA].parentShip;
    rootB = b->index;
    while (shipData[rootB].active != 0 && shipData[rootB].parentShip >= 0
           && shipData[rootB].parentShip < kMaxShips && rootB != shipData[rootB].parentShip)
        rootB = shipData[rootB].parentShip;
    if (rootA == rootB)
        return 1;
    return 0;
}

// FUNCTION: EVNOVA 0x0046d250
char *PtoCstr(unsigned char *str)
{
    short len = *str;
    short i;

    for (i = 0; i < len; i++)
        str[i] = str[i + 1];
    str[len] = 0;
    return (char *)str;
}

// FUNCTION: EVNOVA 0x0046d380
unsigned char *CtoPstr(char *str)
{
    short len = strlen(str);
    short i;

    for (i = len; i >= 1; i--)
        str[i] = str[i - 1];
    *str = len;
    return (unsigned char *)str;
}

/* after a change of ship, outfits, ranks or cargo: what follows from them is worked out anew */
// FUNCTION: EVNOVA 0x0046d4b0
void ResetPlayerPrecalcedValues(void)
{
    short cargo;
    short holds;
    short i;
    short j;
    short m;
    short k;
    char mismatch[kPlayerCodes];

    playerShieldCapacity = -1.0f;
    playerShieldRechargeRate = -1.0f;
    playerArmorCapacity = -1.0f;
    playerArmorRechargeRate = -1.0f;
    playerTurnRate = -1.0f;
    playerAccelRate = -1.0f;
    playerMaxSpeed = -1.0f;
    playerFuelCapacity = -1.0f;
    playerIonizeMax = -1.0f;
    playerDeionizeRate = -1.0f;
    playerHasAfterburner = -1;
    playerHasDensityScanner = -1;
    playerHasIFF = -1;
    playerHasInertialDamper = -1;
    playerAntiInterference = -32000;
    playerEffectiveMurk = -1;
    playerCanTargetUntargetableShips = -1;
    playerCanTargetCloakedShips = -1;
    playerABFuelUsage = -1.0f;
    playerResistsGravity = -1;
    playerResistsDeadlyStellars = -1;
    playerHasAreaCloak = -1;
    playerHasIllegalJunk = 0;
    playerHasIllegalOutfits = 0;
    playerSabotaged = 0;
    playerHasTribbles = 0;
    playerHasPerishableJunk = 0;
    shipData->fuelRegenState = -1;
    shipData->canScoop = 0;

    CHECK_PLAYER_CODES(mismatch, shipData[kLicenseCodeShip].licenseCode);
    for (i = 0; i < kPlayerCodes; i++) {
        if (mismatch[i] == 0) {
            playerShieldCapacity = 1.0f;
            playerArmorCapacity = 1.0f;
        }
    }

    for (i = 0; i < kMaxJunks; i++) {
        if (junkData[i].held > 0) {
            if (junkData[i].scanMask != 0)
                playerHasIllegalJunk = 1;
            if ((junkData[i].flags & kJunkTribbles) != 0)
                playerHasTribbles = 1;
            else if ((junkData[i].flags & kJunkPerishable) != 0)
                playerHasPerishableJunk = 1;
        }
    }

    for (i = 0; i < kMaxOutfits; i++) {
        if (shipSystems[i] > 0 && outfitSystem[i].scanMask != 0) {
            playerHasIllegalOutfits = 1;
            break;
        }
    }

    for (i = 0; i < kMaxOutfits; i++) {
        if (shipSystems[i] > 0) {
            for (j = 0; j < kOutfMods; j++) {
                if (outfitSystem[i].modType[j] == kOutfModBomb) {
                    playerSabotaged = 1;
                    sabotageCounter = 0.0f;
                }
                if (outfitSystem[i].modType[j] == kOutfModNonlethalBomb) {
                    if (playerSabotaged < 1)
                        playerSabotaged = 2;
                    sabotageCounter = 0.0f;
                }
                if (outfitSystem[i].modType[j] == kOutfModNoReinforcements) {
                    if (outfitSystem[i].modVal[j] == -1) {
                        allReinforcementsInhibited = 1;
                    } else {
                        for (k = 0; k < kMaxGovts; k++) {
                            for (m = 0; m < kGovtClasses; m++) {
                                if (govtData[k].classes[m] ==
                                        outfitSystem[i].modVal[j] &&
                                    govtData[k].classes[m] != -1) {
                                    govtData[k].reinfInhibited = 1;
                                    break;
                                }
                            }
                        }
                    }
                }
                if (outfitSystem[i].modType[j] == kOutfModIFFScrambler) {
                    for (k = 0; k < kMaxGovts; k++) {
                        for (m = 0; m < kGovtClasses; m++) {
                            if (govtData[k].classes[m] ==
                                    outfitSystem[i].modVal[j] &&
                                govtData[k].classes[m] != -1) {
                                govtData[k].iffScrambled = 1;
                                break;
                            }
                        }
                    }
                }
                if (outfitSystem[i].modType[j] == kOutfModMiningScoop)
                    shipData->canScoop = 1;
            }
        }
    }

    if (playerSabotaged != 0 && sabotageCounter <= 0.0f)
        sabotageCounter = Rand(100);
    if (shipData->canScoop != 0) {
        if (TotalFleetHolds() - TotalCargo(shipData) <= 0)
            shipData->canScoop = 0;
    }
    for (i = 0; i < kJamTypes; i++)
        shipData->jamming[i] = -1;
    holds = TotalFleetHolds();
    cargo = TotalCargo(shipData);
    if (cargo > holds) {
        for (i = 0; i <= kLastCommodity; i++)
            shipData->cargo[i] *= (float)holds / (float)cargo;
        statusRedraw[kRedrawCargo] = 1;
    }
    for (i = 0; i <= kLastCommodity; i++) {
        if (shipData->cargo[i] < 0) {
            shipData->cargo[i] = 0;
            statusRedraw[kRedrawCargo] = 1;
        }
    }
    for (i = 0; i < kMaxJunks; i++) {
        if (junkData[i].held < 0) {
            junkData[i].held = 0;
            statusRedraw[kRedrawCargo] = 1;
        }
    }
    shipData->seesCloaked[0] = -1;
    shipData->seesCloaked[1] = -1;
    shipData->decloaksWhenHit = -1;

    for (j = 0; j < kMaxGovts; j++) {
        govtData[j].blessesPlayer[kBlessNotAttacked] = 0;
        govtData[j].blessesPlayer[kBlessCanLand] = 0;
    }
    for (i = 0; i < kMaxRanks; i++) {
        if (rankData[i].active != 0 && rankData[i].loaded != 0 &&
            (rankData[i].flags & (kRankNotAttacked | kRankCanAlwaysLand)) != 0 &&
            rankData[i].govt != -1) {
            for (j = 0; j < kMaxGovts; j++) {
                if (GovtAllies(j, rankData[i].govt)) {
                    if ((rankData[i].flags & kRankNotAttacked) != 0)
                        govtData[j].blessesPlayer[kBlessNotAttacked] = 1;
                    if ((rankData[i].flags & kRankCanAlwaysLand) != 0)
                        govtData[j].blessesPlayer[kBlessCanLand] = 1;
                }
            }
        }
    }
    playerRepairInhibit = -1.0f;
    playerEffectiveMurk = PlayerEffectiveMurk();
}

// FUNCTION: EVNOVA 0x0046df70
Boolean ShipIsInertialess(ShipObj *ship)
{
    short i;
    short j;

    if (ship->index != 0 && ship->parentShip != -1 && IsShipInCloseForm(ship))
        return 0;
    if ((shipClass[ship->type].flags2 & kShipInertialess) != 0)
        return 1;
    if (ship->index == 0) {
        if (playerHasInertialDamper >= 0) {
            if (playerHasInertialDamper != 0)
                return 1;
        } else {
            playerHasInertialDamper = 0;
            for (i = 0; i < kMaxOutfits; i++) {
                if (shipSystems[i] > 0) {
                    for (j = 0; j < kOutfMods; j++) {
                        if (outfitSystem[i].modType[j] == kOutfModInertialDamper) {
                            playerHasInertialDamper = 1;
                            return 1;
                        }
                    }
                }
            }
        }
    }
    return 0;
}

/* the ModVal is units of fuel a second */

// FUNCTION: EVNOVA 0x0046e060
float ShipAfterburnerFuelUsage(ShipObj *ship)
{
    short i;
    short j;

    if (ship->index == 0) {
        if (playerABFuelUsage < 0.0) {
            playerABFuelUsage = 0.0f;
            for (i = 0; i < kMaxOutfits; i++) {
                if (shipSystems[i] > 0) {
                    for (j = 0; j < kOutfMods; j++) {
                        if (outfitSystem[i].modType[j] == kOutfModAfterburner) {
                            playerABFuelUsage = outfitSystem[i].modVal[j] * 0.0333;
                            break;
                        }
                    }
                }
            }
        }
        return playerABFuelUsage;
    }
    return 0.0f;
}

// FUNCTION: EVNOVA 0x0046e120
short ShipResistsGravity(ShipObj *ship)
{
    short i;
    short j;

    if ((shipClass[ship->type].flags3 & kShipIgnoresDeadly) != 0)
        return 1;
    if (ShipIsInertialess(ship))
        return 1;
    if (ship->index == 0) {
        if (playerResistsGravity != -1) {
            if (playerResistsGravity != 0)
                return 1;
        } else {
            playerResistsGravity = 0;
            for (i = 0; i < kMaxOutfits; i++) {
                if (shipSystems[i] > 0) {
                    for (j = 0; j < kOutfMods; j++) {
                        if (outfitSystem[i].modType[j] == kOutfModGravityResist) {
                            playerResistsGravity = 1;
                            break;
                        }
                    }
                }
            }
        }
        return playerResistsGravity;
    }
    return 0;
}

// FUNCTION: EVNOVA 0x0046e210
short ShipResistsDeadlyStellars(ShipObj *ship)
{
    short i;
    short j;

    if ((shipClass[ship->type].flags3 & kShipIgnoresDeadly) != 0)
        return 1;
    if (ship->index == 0) {
        if (playerResistsDeadlyStellars != -1) {
            if (playerResistsDeadlyStellars != 0)
                return 1;
        } else {
            playerResistsDeadlyStellars = 0;
            for (i = 0; i < kMaxOutfits; i++) {
                if (shipSystems[i] > 0) {
                    for (j = 0; j < kOutfMods; j++) {
                        if (outfitSystem[i].modType[j] == kOutfModDeadlyResist) {
                            playerResistsDeadlyStellars = 1;
                            break;
                        }
                    }
                }
            }
        }
        return playerResistsDeadlyStellars;
    }
    return 0;
}

/* falls with the square of the distance, counted in hundreds of pixels */

// FUNCTION: EVNOVA 0x0046e2f0
void ApplyGravity(FloatPoint *from, FloatPoint *to, float force, FloatPoint *out)
{
    float dx;
    float dy;
    float distSq;

    dx = (from->x - to->x) * 0.01;
    dy = (from->y - to->y) * 0.01;
    if (dx < 0)
        dx *= -1.0;
    if (dy < 0)
        dy *= -1.0;
    distSq = dx * dx + dy * dy;
    if (distSq < 30)
        distSq = 30;
    Accel(CalcInterceptAngle(from, to), force / distSq, out);
}

// FUNCTION: EVNOVA 0x0046e3c0
Boolean StellarIsDestroyed(SpobRecord *spob)
{
    if (spob->strength > 0 && (spob->strengthLeft < 0 || spob->deadDaysLeft > 0))
        return 1;
    return 0;
}

// FUNCTION: EVNOVA 0x0046e3f0
Boolean StellarIsLandable(SpobRecord *spob)
{
    if (SpobCanLand(spob) &&
        ((StellarIsDestroyed(spob) && SpobLandOnlyWhenDestroyed(spob)) ||
         (!StellarIsDestroyed(spob) && !SpobLandOnlyWhenDestroyed(spob))))
        return 1;
    return 0;
}

/* a planet or station */
// FUNCTION: EVNOVA 0x0046e440
Boolean StellarIsNormalLandable(SpobRecord *spob)
{
    if (StellarIsLandable(spob) && !SpobIsHyperOrWorm(spob))
        return 1;
    return 0;
}

#define kNeutralComponent 0x20

// FUNCTION: EVNOVA 0x0046e470
void GetShipPaintColor(ShipObj *ship, unsigned short *red, unsigned short *green, unsigned short *blue)
{
    RGBColor c;

    c.red = c.green = c.blue = kNeutralComponent;
    if (ship->index == 0) {
        c = playerPaint;
    } else if (ship->persType != -1) {
        c = personData[ship->persType].shipColor;
    } else if (ship->govt != -1) {
        c = govtData[ship->govt].rgb2;
    }
    if (c.red == 0 && c.green == 0 && c.blue == 0)
        c.red = c.green = c.blue = kNeutralComponent;
    *red = c.red;
    *green = c.green;
    *blue = c.blue;
}

// FUNCTION: EVNOVA 0x0046e540
Boolean ShipCanSelfRepair(ShipObj *ship)
{
    short i;
    short j;

    if (gSpeedMult > 0.0) {
        if (Rand((500.0 / gSpeedMult)) != 0)
            return 0;
    } else {
        if (Rand(500) != 0)
            return 0;
    }
    if (IsDying(ship))
        return 0;

    if (ship->index == 0) {
        for (i = 0; i < kMaxOutfits; i++) {
            if (shipSystems[i] > 0) {
                for (j = 0; j < kOutfMods; j++) {
                    if (outfitSystem[i].modType[j] == kOutfModRepair)
                        return 1;
                }
            }
        }
    } else {
        for (i = 0; i < kDefaultOutfitSlots; i++) {
            if (shipClass[ship->type].defOutfCount[i] > 0) {
                for (j = 0; j < kOutfMods; j++) {
                    if (outfitSystem[shipClass[ship->type].defOutfID[i]].modType[j] == kOutfModRepair)
                        return 1;
                }
            }
        }
    }
    return 0;
}

/* divides a Pascal string at its first \n; false: it has none */
// FUNCTION: EVNOVA 0x0046e6d0
unsigned char SplitTwoLineString(const unsigned char *src, unsigned char *first, unsigned char *second)
{
    Boolean afterBreak;
    Boolean skipped;
    short i;
    short out;
    short len;

    afterBreak = 0;
    len = src[0];
    out = 1;
    first[0] = 0;
    *second = 0;
    for (i = 1; i <= len; i++) {
        skipped = 0;
        if (i < len && src[i] == '\\' && (src[i + 1] == 'n' || src[i + 1] == 'N')) {
            skipped = 1;
            afterBreak = 1;
            i++;
        }
        if (!skipped) {
            if (afterBreak) {
                second[out] = src[i];
                second[0]++;
                out++;
            } else {
                first[i] = src[i];
                first[0]++;
            }
        }
    }
    return afterBreak;
}

/* if several have the stellar, the one that exists now */
// FUNCTION: EVNOVA 0x0046e790
short FindSystemFromStellar(short stellar)
{
    short i;
    short j;

    for (i = 0; i < kMaxSystems; i++) {
        if (systemData[i].loaded != 0) {
            for (j = 0; j < kNavSlots; j++) {
                if (systemData[i].navDefault[j] != -1 && stellar == systemData[i].navDefault[j])
                    return i;
            }
        }
    }
    for (i = 0; i < kMaxSystems; i++) {
        for (j = 0; j < kNavSlots; j++) {
            if (systemData[i].navDefault[j] != -1 && stellar == systemData[i].navDefault[j])
                return i;
        }
    }
    return -1;
}

/* lets other programs run, under Carbon alone */
// FUNCTION: EVNOVA 0x0046e840
void BusyIdle(void)
{
}

/* warns when memory runs short, in the Classic program alone */
// FUNCTION: EVNOVA 0x0046e850
void CheckLoMem(void)
{
}

// FUNCTION: EVNOVA 0x0046e860
unsigned char PlayerBlessedByGovt(short govt, short which)
{
    if (govt < 0 || govt >= kMaxGovts)
        return 0;
    if (which < 0 || which > 1)
        return 0;
    return govtData[govt].blessesPlayer[which];
}

/* spares the user the white that the system paints first */
// FUNCTION: EVNOVA 0x0046e8b0
void ShowWindowNoFlash(WindowRef window)
{
    int saved;

    saved = gDisableUpdatesMode;
    gDisableUpdatesMode = 1;
    ShowMacWindow(window);
    gDisableUpdatesMode = saved;
}

// FUNCTION: EVNOVA 0x0046e8e0
void DisposeDialogNoFlash(DialogPtr dlg)
{
    int saved;

    saved = gDisableUpdatesMode;
    gDisableUpdatesMode = 1;
    DisposeDialog(dlg);
    gDisableUpdatesMode = saved;
}

// FUNCTION: EVNOVA 0x0046e910
int32_t AdjustedItemCost(OutfRecord *outf, ShipRec *ship)
{
    int32_t cost;

    cost = outf->cost;
    if (cost <= 0)
        return 0;
    if (OutfCostScaled(outf)) {
        cost *= ship->mass;
        if (cost < outf->cost)
            cost = outf->cost;
    }
    return cost;
}

// FUNCTION: EVNOVA 0x0046e950
int32_t AdjustedItemMass(OutfRecord *outf, ShipRec *ship)
{
    int32_t adjusted;

    adjusted = outf->mass;
    if (adjusted <= 0)
        return adjusted;
    if (OutfMassScaled(outf)) {
        adjusted = adjusted * ship->mass;
        adjusted *= 0.01;
        if (adjusted < outf->mass)
            adjusted = outf->mass;
    }
    return adjusted;
}

/* a hypergate or wormhole to arrive by; -1: arrive by a jump */
// FUNCTION: EVNOVA 0x0046e9e0
short PickEmergeStellar(ShipObj *ship)
{
    short spob;

    spob = SelectRandomStellarDest(ship, Rand(3) == 0 ? true : false, 0);
    if (spob >= 0 && spob < kMaxStellars && SpobIsHyperOrWorm(&stellarData[spob]))
        return spob;
    return -1;
}

// FUNCTION: EVNOVA 0x0046ea40
short PlayerHasFightersOfOutfitType(short outfitIndex)
{
    short i;
    short k;
    short bayType = -1;
    short weapon;
    short count;

    for (i = 0; i < kOutfMods; i++) {
        if (outfitSystem[outfitIndex].modType[i] == kOutfModAmmo) {
            weapon = outfitSystem[outfitIndex].modVal[i];
            if (weapon >= 0 && weapon < kMaxWeapTypes) {
                if (weaponStats[weapon].guidance == kGuidanceBay)
                    bayType = weaponStats[weapon].ammoType - kFirstResourceID;
            }
        }
        if (bayType != -1)
            break;
    }
    if (bayType == -1)
        return 0;

    count = 0;
    for (k = 1; k < kMaxShips; k++) {
        if (shipData[k].active == 0)
            continue;
        if (shipData[k].parentShip != 0)
            continue;
        if (shipData[k].aiType != kAITypeFighter)
            continue;
        if (bayType != shipData[k].type)
            continue;
        if (IsDisabled(&shipData[k]))
            continue;
        count++;
    }
    if (count > 0)
        return count;

    for (k = 0; k < kMaxWeapTypes; k++) {
        if (weaponStats[k].guidance != kGuidanceBay)
            continue;
        if (shipData[0].weap[k].count <= 0)
            continue;
        if (weaponStats[k].ammoType - kFirstResourceID != bayType)
            continue;
        if (shipData[0].weap[k].ammo > 0)
            return shipData[0].weap[k].ammo;
    }
    return 0;
}

// FUNCTION: EVNOVA 0x0046ebb0
short StellarNumHyperLinks(SpobRecord *spob)
{
    short i;
    short count;

    if (spob == NULL)
        return 0;
    count = 0;
    for (i = 0; i < kSpobHyperLinks; i++) {
        if (spob->hyperLinks[i] >= 0 && spob->hyperLinks[i] < kMaxStellars)
            count++;
    }
    return count;
}

// FUNCTION: EVNOVA 0x0046ebf0
void RandomizeStars(void)
{
    short i;
    short count;
    short width;
    short height;

    if (systemData[shipData->curSystem].murk < 0) {
        ClearStarfield();
    } else if (gSpriteWorld != NULL) {
        width = gSpriteWorld->windRect.right - gSpriteWorld->windRect.left;
        height = gSpriteWorld->windRect.bottom - gSpriteWorld->windRect.top;
        count = kMaxStars;
        count *= height / 600.0;
        for (i = 0; i < kMaxStars; i++) {
            if (i < count) {
                starData[i].live = 1;
                starData[i].frame = Rand(masterStarSprite->numFrames);
                starData[i].pos.x = shipData->pos.x + Rand(width) - width / 2;
                starData[i].pos.y = shipData->pos.y + Rand(height) - height / 2;
                if (settings.parallaxStars)
                    starData[i].depth = Rand(35) * 0.01;
                else
                    starData[i].depth = 0;
            } else {
                starData[i].live = 1; /* BUG: 0 is meant: a low window gets as many stars as a high one */
            }
        }
    }
}

// FUNCTION: EVNOVA 0x0046ede0
void ClearStarfield(void)
{
    short i;

    for (i = 0; i < kMaxStars; i++)
        starData[i].live = 0;
}

// FUNCTION: EVNOVA 0x0046ee50
void ScrollStarfield(float dx, float dy)
{
    short i;

    for (i = 0; i < kMaxStars; i++) {
        if (starData[i].live != 0) {
            if (starData[i].depth > 0.0) {
                starData[i].pos.x -= dx * starData[i].depth;
                starData[i].pos.y -= dy * starData[i].depth;
            }
        }
    }
}

// FUNCTION: EVNOVA 0x0046eeb0
void pstrcpy(unsigned char *dst, unsigned char *src)
{
    short i;

    dst[0] = src[0];
    for (i = 1; i <= src[0]; i++)
        dst[i] = src[i];
    dst[i] = 0;
}

// FUNCTION: EVNOVA 0x0046ef00
short pstrcmp(const unsigned char *a, const unsigned char *b)
{
    short i;

    if (a[0] != b[0])
        return -1;
    /* BUG: compares only the lengths, so a message exactly as long as a jump warning is wiped off the
       screen like it */
    for (i = 0; i < (a[0] && b[0]); i++) {
        if (a[i] != b[i])
            return -1;
    }
    return 0;
}

// FUNCTION: EVNOVA 0x0046ef80
void HideCursorSprite(void)
{
    if (cursorSprite != NULL) {
        SWSetSpriteVisible(cursorSprite, 0);
        cursorAlpha = 0;
    }
}

/* ticks */
// FUNCTION: EVNOVA 0x0046efb0
short WarpSoundDuration(void)
{
    if (doubleTime != 0)
        return jumpSoundLength[1];
    return jumpSoundLength[0];
}

/* one stellar in two entries: same place and name */
// FUNCTION: EVNOVA 0x0046efd0
Boolean StellarsAreIdentical(short a, short b)
{
    Str255 nameA;
    Str255 nameB;

    if (a >= 0 && a < kMaxStellars && b >= 0 && b < kMaxStellars) {
        if (a == b)
            return 1;
        if (stellarData[a].pos.h == stellarData[b].pos.h &&
            stellarData[a].pos.v == stellarData[b].pos.v &&
            stellarData[a].name[0] == stellarData[b].name[0]) {
            pstrcpy(nameA, (StringPtr)stellarData[a].name);
            pstrcpy(nameB, (StringPtr)stellarData[b].name);
            PtoCstr(nameA);
            PtoCstr(nameB);
            if (strcmp((char *)nameA, (char *)nameB) == 0)
                return 1;
        }
    }
    return 0;
}

/* of a government whose ships are always disabled */
// FUNCTION: EVNOVA 0x0046f100
Boolean ShipIsDerelict(ShipObj *ship)
{
    if (ship->govt >= 0 && ship->govt < kMaxGovts && (govtData[ship->govt].flags & kGovtAlwaysDisabled) != 0)
        return 1;
    return 0;
}

// FUNCTION: EVNOVA 0x0046f140
Boolean PlayerHasJettisonableCargo(void)
{
    short i;

    for (i = 0; i < kCargoTypes; i++) {
        if (shipData[0].cargo[i] > 0)
            return 1;
    }
    for (i = 0; i < kMaxJunks; i++) {
        if (junkData[i].held > 0)
            return 1;
    }
    for (i = 0; i < kMaxActiveMissions; i++) {
        if (currentMissionObjectives[i].active != 0 && currentMissions[i].cargoLoaded != 0
                && currentMissions[i].cargoType != -1 && currentMissions[i].cargoQty >= 0
                && currentMissions[i].canAbort != 0)
            return 1;
    }
    return 0;
}

/* amount: strength of the ship destroyed; every 5 count as one kill */
// FUNCTION: EVNOVA 0x0046f1e0
void AddToPlayerKills(int32_t amount)
{
    if (playerKills < kMaxPlayerKills) {
        if (amount < 5)
            playerKills++;
        else
            playerKills += amount * 0.2;
    } else {
        playerKills = kMaxPlayerKills;
    }
}

/* shots in a burst of count such weapons */
// FUNCTION: EVNOVA 0x0046f270
short WeaponBurstInterval(short weap, short count)
{
    if ((weaponStats[weap].flags & kWeapFireSimultaneously) != 0)
        return weaponStats[weap].burstCount;
    return count * weaponStats[weap].burstCount;
}

/* how many of these weapons fire at once, as far as the ammunition goes */
// FUNCTION: EVNOVA 0x0046f2c0
short WeaponMaxSimultShots(ShipObj *ship, short w)
{
    short count;
    short ammo;

    if ((weaponStats[w].flags & kWeapFireSimultaneously) != 0) {
        count = ship->weap[w].count;
        if ((weaponStats[w].flags & kWeapFireSimultaneously) != 0 /* always */
            && (weaponStats[w].flags3 & kWeapAmmoAtBurstEnd) != 0) {
            if (weaponStats[w].guidance == kGuidanceBay) {
                if (ship->weap[w].ammo < count)
                    count = ship->weap[w].ammo;
            } else if (weaponStats[w].ammoType >= 0 && weaponStats[w].ammoType < kMaxWeapTypes) {
                if (ship->weap[weaponStats[w].ammoType].ammo < count)
                    count = ship->weap[weaponStats[w].ammoType].ammo;
            } else if (weaponStats[w].ammoType < -kWeapAmmoFuelBase) {
                if (ship->fuel > 0.0f) {
                    ammo = ship->fuel / ((abs(weaponStats[w].ammoType) - kWeapAmmoFuelBase) * kFuelPerAmmoUnit);
                    if (ammo < count)
                        count = ammo;
                } else {
                    count = 0;
                }
            }
        }
    } else {
        count = 1;
    }
    return count;
}

// FUNCTION: EVNOVA 0x0046f3f0
void IonizeShip(ShipObj *ship, WeapRecord *weap, FloatPoint *pos)
{
    short amount;
    float dist2;
    float rangeSq;

    amount = weap->ionization;
    if (pos != 0) {
        dist2 = XYFloatSquaredDist(&ship->pos, pos);
        rangeSq = weap->blastRadius * weap->blastRadius;
        if (dist2 > rangeSq) {
            amount = 0;
        } else if (dist2 > 0.0) {
            amount *= 1.0 - dist2 / rangeSq;
        }
    }
    if (amount > 0) {
        ship->ionization += amount;
        if (gSpriteWorld->pixelDepth == 8) {
            if (ship->ionColor == 0)
                ship->ionColor = weap->ionizeColor;
        } else {
            ship->ionColor |= weap->ionizeColor;
        }
    }
}
