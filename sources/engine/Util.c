/* what the other files share: ships' values, outfits, prices, dates, fades, sound, keys, governments.
   What stands where, in the order of the file:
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
   keys                                         isPressed, DupKeyCheck
   one day passes                               IncrementDate, IncrementGameTime
   crimes and the legal record                  SlapWithPenalty, RecursivePenaltySlap
   escape pods; exploring                       EscapeStellarSearch to ExploreNebulaeFromSystem
   the message line                             DisplayMessage
   fades                                        FadeScreenOut to RestoreOrigClut
   cloaking                                     ShipCanCloak, DoShipCloak, DoShipUncloak
   what a system offers                         SystemTradesGoods, SystemHasService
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
   Pascal strings copied                        pstrcpy
   kills, bursts, ionization by a hit           AddToPlayerKills to IonizeShip
   Pascal strings compared; pictures            pstrcmp to CenterPict
   what the Mac has                             isPowerPC to meetsMinimumRequirements */
#include "dialogs.h"
#include "gameutil.h"
#include "ai.h"
#include "player.h"
#include "ships.h"
#include "missions.h"
#include "game.h"
#include "crashlog.h"
#include "piratedcodes.h"
#include "sound.h"
#include "space.h"
#include "stellar.h"
#include <mach/mach.h>

/* a window centred on another */

/* moves front to the middle of window, or of the screen if that is NULL */
// i386 0x0000220e ppc 0x00002b08
void CenterWindow(void *front, void *window)
{
    Point center;
    GrafPtr savePort;
    Point half;

    if (front == NULL)
        return;
    GetPort(&savePort);
    half.h = (GetWindowPortRect(front)->right - GetWindowPortRect(front)->left) / 2;
    half.v = (GetWindowPortRect(front)->bottom - GetWindowPortRect(front)->top) / 2;
    if (window != NULL) {
        center.h = (GetWindowPortRect(window)->right - GetWindowPortRect(window)->left) / 2;
        center.v = (GetWindowPortRect(window)->bottom - GetWindowPortRect(window)->top) / 2;
        SetPort(GetWindowGrafPort(window));
        LocalToGlobal(&center);
    } else {
        center.h = ((*mainScreenDevice)->gdRect.right - (*mainScreenDevice)->gdRect.left) / 2;
        center.v = ((*mainScreenDevice)->gdRect.bottom - (*mainScreenDevice)->gdRect.top) / 2;
    }
    MoveWindow(front, center.h - half.h, center.v - half.v, false);
    SetPort(savePort);
}

/* unused */
// i386 0x00002361 ppc 0x00002c70
void PointToXYShort(Point pt, ShortPoint *xy)
{
    xy->h = pt.h;
    xy->v = pt.v;
}

/* unused */
// i386 0x00002378 ppc 0x00002c80
void XYShortToPoint(ShortPoint xy, Point *pt)
{
    pt->h = xy.h;
    pt->v = xy.v;
}

// i386 0x0000a5b1 ppc 0x0000cc80
short FindNextShipInSystem(short cur, short system)
{
    short i;
    Boolean onEscortMission[kMaxShips];
    Boolean isEscortsShip[kMaxShips];
    Boolean isEscort[kMaxShips];
    Boolean wantEscorts;
    Boolean seesUntargetable;
    Boolean seesCloaked;

    if (KeyCheck(kOptionKeyCode))
        wantEscorts = 1;
    else
        wantEscorts = 0;
    seesUntargetable = ShipCanTargetUntargetableShips(shipData);
    seesCloaked = ShipCanTargetCloakedShips(shipData);

    for (i = 1; i < kMaxShips; i++) {
        onEscortMission[i] = 0;
        isEscortsShip[i] = 0;
        isEscort[i] = 0;
        if (shipData[i].specialMission != -1) {
            if (currentMissionObjectives[shipData[i].specialMission].active != 0
                    && currentMissions[shipData[i].specialMission].specialShipBehavior
                        == kShipBehavProtectPlayer)
                onEscortMission[i] = 1;
        } else if (shipData[i].parentShip != -1 && shipData[i].parentShip != 0
                && shipData[i].defenseStellar == -1
                && shipData[shipData[i].parentShip].parentShip == 0)
            isEscortsShip[i] = 1;
        if (onEscortMission[i] == 0) {
            if (shipData[i].parentShip == 0
                || (isEscortsShip[i] != 0
                    && onEscortMission[shipData[i].parentShip] == 0))
                isEscort[i] = 1;
        }
    }

    if (cur != -1) {
        for (i = cur + 1; i < kMaxShips; i++) {
            if (shipData[i].active != 0 && !IsDying(&shipData[i])) {
                if (!ShipIsCloaked(&shipData[i]) || seesCloaked != 0
                    || (isEscort[i] != 0 && wantEscorts != 0)) {
                    if (shipData[i].curSystem == system
                        && !AIShipIsEmergingFromHypergate(&shipData[i])
                        && ((shipClass[shipData[i].type].flags2
                             & kShipUntargetable) == 0 || seesUntargetable != 0)
                        && isEscort[i] == wantEscorts)
                        return i;
                }
            }
        }
    } else {
        for (i = 1; i < kMaxShips; i++) {
            if (shipData[i].active != 0 && !IsDying(&shipData[i])) {
                if (!ShipIsCloaked(&shipData[i]) || seesCloaked != 0
                    || (isEscort[i] != 0 && wantEscorts != 0)) {
                    if (shipData[i].curSystem == system
                        && !AIShipIsEmergingFromHypergate(&shipData[i])
                        && ((shipClass[shipData[i].type].flags2
                             & kShipUntargetable) == 0 || seesUntargetable != 0)
                        && isEscort[i] == wantEscorts)
                        return i;
                }
            }
        }
    }
    return cur;
}

// i386 0x0000a1dd ppc 0x0000c834
short FindPrevShipInSystem(short cur, short system)
{
    short i;
    Boolean onEscortMission[kMaxShips];
    Boolean isEscortsShip[kMaxShips];
    Boolean isEscort[kMaxShips];
    Boolean wantEscorts;
    Boolean seesUntargetable;
    Boolean seesCloaked;

    if (KeyCheck(kOptionKeyCode))
        wantEscorts = 1;
    else
        wantEscorts = 0;
    seesUntargetable = ShipCanTargetUntargetableShips(shipData);
    seesCloaked = ShipCanTargetCloakedShips(shipData);

    for (i = 1; i < kMaxShips; i++) {
        onEscortMission[i] = 0;
        isEscortsShip[i] = 0;
        isEscort[i] = 0;
        if (shipData[i].specialMission != -1) {
            if (currentMissionObjectives[shipData[i].specialMission].active != 0
                    && currentMissions[shipData[i].specialMission].specialShipBehavior
                        == kShipBehavProtectPlayer)
                onEscortMission[i] = 1;
        } else if (shipData[i].parentShip != -1 && shipData[i].parentShip != 0
                && shipData[i].defenseStellar == -1
                && shipData[shipData[i].parentShip].parentShip == 0)
            isEscortsShip[i] = 1;
        if (onEscortMission[i] == 0) {
            if (shipData[i].parentShip == 0
                || (isEscortsShip[i] != 0
                    && onEscortMission[shipData[i].parentShip] == 0))
                isEscort[i] = 1;
        }
    }

    if (cur != -1) {
        for (i = cur - 1; i > 0; i--) {
            if (shipData[i].active != 0 && !IsDying(&shipData[i])) {
                if (!ShipIsCloaked(&shipData[i]) || seesCloaked != 0
                    || (isEscort[i] != 0 && wantEscorts != 0)) {
                    if (shipData[i].curSystem == system
                        && !AIShipIsEmergingFromHypergate(&shipData[i])
                        && ((shipClass[shipData[i].type].flags2
                             & kShipUntargetable) == 0 || seesUntargetable != 0)
                        && isEscort[i] == wantEscorts)
                        return i;
                }
            }
        }
    } else {
        for (i = kMaxShips - 1; i >= 1; i--) {
            if (shipData[i].active != 0 && !IsDying(&shipData[i])) {
                if (!ShipIsCloaked(&shipData[i]) || seesCloaked != 0
                    || (isEscort[i] != 0 && wantEscorts != 0)) {
                    if (shipData[i].curSystem == system
                        && !AIShipIsEmergingFromHypergate(&shipData[i])
                        && ((shipClass[shipData[i].type].flags2
                             & kShipUntargetable) == 0 || seesUntargetable != 0)
                        && isEscort[i] == wantEscorts)
                        return i;
                }
            }
        }
    }
    return cur;
}

/* unused */
// i386 0x000025a2 ppc 0x00002f80
short FindNextStellarInSystem(short cur, short system)
{
    short i;

    if (cur != -1) {
        for (i = cur + 1; i < kMaxStellars; i++)
            if (stellarData[i].loaded && system == stellarData[i].system)
                return i;
        for (i = 0; i < cur; i++)
            if (stellarData[i].loaded && system == stellarData[i].system)
                return i;
    } else {
        for (i = 0; i < kMaxStellars; i++)
            if (stellarData[i].loaded && stellarData[i].system == system)
                return i;
    }
    return cur;
}

/* text centred in a rectangle */
// i386 0x0000263d ppc 0x00003058
void DrawCenteredText(const unsigned char *str, short left, short right, short v)
{
    short width;

    width = StringWidth(str);
    MoveTo((left + right) / 2 - width / 2, v);
    DrawString(str);
}

#define kMaxStellarTypes    256

/* for a sprite that is missing */
#define kDefaultSpriteSize  32
#define kDefaultStellarSize 150
#define kDefaultShipSize    75

/* how large the sprites are */

// i386 0x000026a3 ppc 0x000030b8
short GetFrameBiggestSize(SWFrameRec *frame)
{
    short width;
    short height;

    if (frame == NULL)
        return kDefaultSpriteSize;
    if (frame == NULL) /* unreachable: returned above */
        SWAssertFail("Util.c", 323);
    width = frame->frameRect.right - frame->frameRect.left;
    height = frame->frameRect.bottom - frame->frameRect.top;
    if (width > height)
        return width;
    return height;
}

/* only while the frame number is in range */
// i386 0x000026d4 ppc 0x000030f8
short GetSpriteXSize(SpriteRec *spr)
{
    if (spr == NULL)
        return kDefaultSpriteSize;
    if (spr->curFrameP != 0 && spr->curFrameIndex >= 0 && spr->curFrameIndex < spr->numFrames)
        return spr->destFrameRect.right - spr->destFrameRect.left;
    return kDefaultSpriteSize;
}

// i386 0x00002703 ppc 0x00003140
short GetSpriteYSize(SpriteRec *spr)
{
    if (spr == NULL)
        return kDefaultSpriteSize;
    if (spr->curFrameP != 0 && spr->curFrameIndex >= 0 && spr->curFrameIndex < spr->numFrames)
        return spr->destFrameRect.bottom - spr->destFrameRect.top;
    return kDefaultSpriteSize;
}

// i386 0x0000ac91 ppc 0x0000d4c0
short GetStellarSpriteXSize(short id)
{
    if (id >= 0 && id < kMaxStellars
            && stellarData[id].system == shipData->curSystem) {
        if (stellarData[id].type >= 0)
            if (stellarData[id].type < kMaxStellarTypes)
                if (masterStellarSprite[stellarData[id].type] != NULL
                        && masterStellarSprite[stellarData[id].type]->curFrameP != NULL)
                    return GetSpriteXSize(masterStellarSprite[stellarData[id].type]);
    }
    /* BUG: no call parens, so this tests the function's address and is always true */
    if (crashlog_isactive) {
        LogNumber("warning: tried to get size of nonexistent sprite for stellar ", id + kFirstResourceID);
    }
    return kDefaultStellarSize;
}

// i386 0x0000ad38 ppc 0x0000d5b8
short GetMasterShipSpriteXSize(short id)
{
    if (id >= 0 && id < kMaxShipTypes) {
        if (shipClass[id].spriteIndex >= 0 && shipClass[id].spriteIndex < kMaxShipTypes
                && masterShipSprite[shipClass[id].spriteIndex]->curFrameP != NULL)
            return GetSpriteXSize(masterShipSprite[shipClass[id].spriteIndex]);
    }
    /* BUG: no call parens, so this tests the function's address and is always true */
    if (crashlog_isactive) {
        LogNumber("warning: tried to get size of nonexistent sprite for ship class ", id + kFirstResourceID);
    }
    return kDefaultShipSize;
}

#define kRoidYieldBase   50
#define kRoidYieldSpread 101

// i386 0x0000adc9 ppc 0x0000d688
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
// i386 0x0000923f ppc 0x0000b3e8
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

// i386 0x00009ef7 ppc 0x0000c488
Boolean IsThreatToStellar(ShipObj *ship, SpobRecord *spob)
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

// i386 0x000093f9 ppc 0x0000b5f8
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
// i386 0x0000276c ppc 0x000031c8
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

// i386 0x0000caee ppc 0x0000fc04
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

// i386 0x0000ca33 ppc 0x0000fb0c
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

// i386 0x0000b462 ppc 0x0000dee4
long ShipFreeMass(void)
{
    short i;
    long free;
    long mass;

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

// i386 0x000028c3 ppc 0x000033ac
FloatPoint XYShortToFloat(ShortPoint pt)
{
    FloatPoint f;

    f.x = pt.h;
    f.y = pt.v;
    return f;
}

// i386 0x000028ec ppc 0x00003400
ShortPoint XYFloatToShort(FloatPoint f)
{
    ShortPoint pt;

    pt.h = f.x;
    pt.v = f.y;
    return pt;
}

/* unused */
// i386 0x0000290b ppc 0x00003444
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
// i386 0x0000298a ppc 0x000034dc
float CalcShipStopDist(void)
{
    return 20000.0f;
}

#define kFighterStrength 1.333
#define kTractoredRate   0.333
#define kMaxIonization   0.7
#define kFullRate        1.0
#define kDoubleRate      2.0
#define kPlayerSideSpeed 1.5

// i386 0x00002995 ppc 0x000034e8
float ShipShieldCapacity(ShipObj *ship)
{
    long i;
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

// i386 0x00002abb ppc 0x0000367c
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

// i386 0x00002bc0 ppc 0x000037e4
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

// i386 0x00002e0e ppc 0x00003acc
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

// i386 0x00002f21 ppc 0x00003c74
short ShipFuelCapacity(ShipObj *ship)
{
    short i;
    short j;
    long total;

    total = shipClass[ship->type].fuel;
    if (ship->index == 0) {
        if (playerFuelCapacity >= 0.0f) {
            total = playerFuelCapacity;
        } else {
            for (i = 0; i < kMaxOutfits; i++) {
                if (shipSystems[i] > 0) {
                    for (j = 0; j < kOutfMods; j++) {
                        if (outfitSystem[i].modType[j] == kOutfModFuel)
                            total += (long)outfitSystem[i].modVal[j] * shipSystems[i];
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

// i386 0x00002ffb ppc 0x00003d88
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
// i386 0x000034e1 ppc 0x00004400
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

// i386 0x000032f7 ppc 0x000041b8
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

// i386 0x0000353b ppc 0x00004490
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

// i386 0x000036f2 ppc 0x000046c4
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

// i386 0x0000b83d ppc 0x0000e3e0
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

/* kRuntimeErrorStrList */
#define kAlertStartupMemory 48

/* unused */
// i386 0x0000b8f8 ppc 0x0000e4d0
void GraphicsEmergencyBail(void)
{
    Str255 msg;

    ShowTheCursor();
    FadeScreenIn();
    NoteRuntimeError(msg, kAlertStartupMemory);
    ShowTheMenuBar();
    ST_Close();
    ExitToShell();
}

/* a fighter is on board in which the crew can escape */
// i386 0x0000386e ppc 0x000048c4
Boolean HasEscapeShip(ShipObj *ship)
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
// i386 0x000038d0 ppc 0x00004938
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
// i386 0x00003936 ppc 0x000049ac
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
// i386 0x0000399c ppc 0x00004a28
Boolean KeyCarriedShipTypeOnboard(ShipObj *ship)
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
// i386 0x00003a14 ppc 0x00004ab4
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

// i386 0x00003a6d ppc 0x00004b24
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
// i386 0x00003aff ppc 0x00004bdc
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

// i386 0x0000971c ppc 0x0000ba14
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

// i386 0x000095f2 ppc 0x0000b85c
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

// i386 0x00003d49 ppc 0x00004e84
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
// i386 0x00003e25 ppc 0x00004fb8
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

// i386 0x00003e9d ppc 0x00005040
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

// i386 0x00003f68 ppc 0x00005180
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

// i386 0x00004033 ppc 0x000052c0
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

// i386 0x000040f8 ppc 0x000053f8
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
// i386 0x000041a9 ppc 0x000054f4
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

// i386 0x000042c0 ppc 0x00005634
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

// i386 0x00004348 ppc 0x000056d4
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
// i386 0x000043d0 ppc 0x00005774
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
// i386 0x00004485 ppc 0x00005830
long ShipHyperSafeDist(ShipObj *ship)
{
    short i;
    short j;
    long range;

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
// i386 0x00004512 ppc 0x000058b4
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

// i386 0x00004895 ppc 0x00005cb0
void DrawCommaNumber(long value)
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

// i386 0x00008820 ppc 0x0000a8e0
void StrcatCommaNumber(long value, char *dst)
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
// i386 0x00008ab4 ppc 0x0000ab98
void StrcatOrdinalNumber(short n, char *dst, Boolean capitalize)
{
    unsigned char numStr[256];
    unsigned char word[256];

    if (n >= 1 && n <= 10) {
        strcpy((char *)word, "");
        StrcatIndCString((char *)word, kDateNumberStrList, n + kNumberWordBase);
    } else {
        NumToString(n, numStr);
        PtoCstr(numStr);
        strcpy((char *)word, (char *)numStr);
    }
    if (capitalize)
        word[0] = toupper(word[0]);
    strcat(dst, (char *)word);
}

/* unused */
// i386 0x00008b79 ppc 0x0000ac68
void DateToShortString(DateTimeRec date, char *out)
{
    Str255 str;

    strcpy(out, datePrefix);
    NumToString(date.month, str);
    PtoCstr(str);
    strcat(out, (char *)str);
    strcat(out, "/");
    NumToString(date.day, str);
    PtoCstr(str);
    strcat(out, (char *)str);
    strcat(out, "/");
    NumToString(date.year, str);
    PtoCstr(str);
    strcat(out, (char *)str);
    strcat(out, dateSuffix);
}

// i386 0x0000ccec ppc 0x0000fe3c
Boolean CanBuyGoods(short item)
{
    if (shipData->credits < tradePrice[item])
        return 0;
    if (TotalCargo(shipData) >= TotalFleetHolds())
        return 0;
    return 1;
}

// i386 0x00004a94 ppc 0x00005efc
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

// i386 0x00004ae8 ppc 0x00005f6c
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

// i386 0x0000aa26 ppc 0x0000d1ac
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

// i386 0x0000d672 ppc 0x00010b04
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

// i386 0x00004ca0 ppc 0x00006190
StringPtr KeyCodeToString(short code)
{
    Str255 name;

    GetIndString(name, kKeyNameStrList, code + 1);
    /* BUG: returns the address of a dead stack buffer */
    return name[0] ? name : "\pUnknown";
}

/* takes a "The " off the beginning */
// i386 0x0000dbe2 ppc 0x00011150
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

/* unused */
// i386 0x0000dd2d ppc 0x000112f4
void DebugCStr(char *s)
{
    Str255 p;

    strcpy((char *)p, s);
    CtoPstr((char *)p);
    DebugStr(p);
}

/* unused */
// i386 0x0000dd82 ppc 0x00011368
void DebugStrInt(StringPtr s, short n)
{
    Str255 str;
    Str255 num;

    pstrcpy(str, s);
    PtoCstr(str);
    NumToString(n, num);
    PtoCstr(num);
    strcat((char *)str, (char *)num);
    CtoPstr((char *)str);
    DebugStr(str);
}

// i386 0x00004d48 ppc 0x0000626c
long isPressed(unsigned char *keys, unsigned short k)
{
    unsigned char b = keys[k >> 3];

    b >>= (k & 7);
    return b & 1;
}

/* another command has this key; skip: the command that asks */
// i386 0x00004d69 ppc 0x00006284
Boolean DupKeyCheck(short value, short skip)
{
    short i;

    for (i = 0; i < kBindingCount; i++) {
        if (value == newKeyPrefs[i] && i != skip)
            return 1;
    }
    return 0;
}

/* one day */
// i386 0x00004da6 ppc 0x000062cc
void IncrementDate(DateTimeRec *date, Boolean unused)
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

// i386 0x0000b516 ppc 0x0000dfdc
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
// i386 0x00009bbc ppc 0x0000c108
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

// i386 0x0000980a ppc 0x0000bb40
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
                    if ((long)playerRecord[sys] - penalty < -kMaxRecord)
                        playerRecord[sys] = -kMaxRecord;
                    else
                        playerRecord[sys] -= penalty;
                } else {
                    if ((long)playerRecord[sys] - penalty > kMaxRecord)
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

#define kMessageBuoyStrList 1000 /* STR# holding the numbered player messages */

/* the systems a recursive search has been to; name is a guess */
Boolean systemFlag[kMaxSystems];
Boolean speechMgrPresent;
Boolean mBarHiddenFlag;
short maxAutoExploreJumps;
short oldMBarHeight;
KeyMapByteArray keyMap;
DialogPtr warningDialog;
CTabHandle pureWhiteClut;
CTabHandle origClut;
CTabHandle colorCluts[7];
RgnHandle oldGrayRgn = NULL;
RgnHandle screensRgn = NULL;

/* where an escape pod comes down: a known stellar with a shipyard; -1: none */
// i386 0x0000d28f ppc 0x00010648
short EscapeStellarSearch(short sys)
{
    short i;

    for (i = 0; i < kMaxSystems; i++)
        systemFlag[i] = 0;
    systemFlag[sys] = 1;
    return RecursiveEscapeStellarSearch(sys);
}

// i386 0x0000d0fe ppc 0x00010464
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
// i386 0x0000daba ppc 0x00010ff4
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

// i386 0x0000d942 ppc 0x00010e4c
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
// i386 0x0000508f ppc 0x00006600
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
            if (PtInRect(pt, &box) != 0) {
                nebulaData[i].explored = 1;
                crashlog_mission_bit_set("exploring nebula", 0, i + kFirstResourceID, -1,
                                         nebulaData[i].onExplore);
                EvalMissionBitSetString(nebulaData[i].onExplore);
            }
        }
    }
}

/* unused */
// i386 0x000051be ppc 0x00006724
void ShowHint(void)
{
    Handle h;
    short count;
    Str255 hint;

    h = GetResource('STR#', kHintStrList);
    if (h == NULL)
        return;
    HLock(h);
    BlockMoveData(*h, &count, 2);
    HUnlock(h);
    HPurge(h);
    ReleaseResource(h);
    GetIndString(hint, kHintStrList, Rand(count) + 1);
    DisplayComm((char *)hint, kCommFramesNotice, 0, kCommTextSize, &rgbWhite, 0, 0);
}

// i386 0x00005289 ppc 0x000067d0
void DisplayMessage(short index)
{
    unsigned char text[256];

    if (!LoadPluginString(index + kMessageBuoyStrList - 1, (char *)text))
        GetIndString(text, kMessageBuoyStrList, index);
    DisplayComm((char *)text, kCommFramesBuoy, 0, kCommTextSize, &rgbWhite, 0, 0);
}

/* the fade reservation FadeScreenIn/Out and FadeWhiteIn/Out share */
static CGDisplayFadeReservationToken token;

// i386 0x0000530f ppc 0x00006848
void FadeScreenOut(void)
{
    if (screenFaded || inBackground)
        return;
    if (!settings.windowed) {
        if (gWind != NULL)
            QDFlushPortBuffer(GetWindowPort(gWind), NULL);
        if (CGAcquireDisplayFadeReservation(15.0, &token) == kCGErrorSuccess)
            CGDisplayFade(token, 1.0, kCGDisplayBlendNormal, kCGDisplayBlendSolidColor,
                          0.0, 0.0, 0.0, true);
    }
    screenFaded = true;
}

// i386 0x000053b2 ppc 0x00006924
void FadeScreenIn(void)
{
    if (!screenFaded)
        return;
    if (!settings.windowed) {
        if (gWind != NULL)
            QDFlushPortBuffer(GetWindowPort(gWind), NULL);
        if (token != 0 || CGAcquireDisplayFadeReservation(15.0, &token) == kCGErrorSuccess) {
            CGDisplayFade(token, 1.0, kCGDisplayBlendSolidColor, kCGDisplayBlendNormal,
                          0.0, 0.0, 0.0, true);
            CGReleaseDisplayFadeReservation(token);
            token = 0;
        }
    }
    screenFaded = false;
}

// i386 0x0000546f ppc 0x00006a04
void FadeWhiteIn(void)
{
    screenFaded = true;
    if (CGAcquireDisplayFadeReservation(15.0, &token) == kCGErrorSuccess)
        CGDisplayFade(token, 1.5, kCGDisplayBlendNormal, kCGDisplayBlendSolidColor, 1.0, 1.0, 1.0, false);
}

// i386 0x000054d1 ppc 0x00006a98
void FadeWhiteOut(void)
{
    CGDisplayFade(token, 1.5, kCGDisplayBlendSolidColor, kCGDisplayBlendNormal, 1.0, 1.0, 1.0, false);
    CGReleaseDisplayFadeReservation(token);
    screenFaded = false;
}

/* called in a jump with the percentage of white; empty */
// i386 0x00005528 ppc 0x00006b18
void OnTheFlyWhiteFade(short pct)
{
}

/* empty */
// i386 0x0000552d ppc 0x00006b1c
void InitCluts(void)
{
}

/* empty, unused */
// i386 0x00005532 ppc 0x00006b20
void SetOrigClut(void)
{
}

// i386 0x00005537 ppc 0x00006b24
void RestoreOrigClut(void)
{
}

// i386 0x0000553c ppc 0x00006b28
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

// i386 0x0000de73 ppc 0x00011490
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

// i386 0x0000df55 ppc 0x000115f0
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

// i386 0x0000d2c4 ppc 0x0001069c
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

// i386 0x0000d373 ppc 0x0001077c
Boolean SystemHasService(short sysID, short kind)
{
    short i;
    long mask;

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

#define kFirstMonthStr 12  /* month 1 is index 13 */
#define kOrdinalSt     25
#define kOrdinalNd     26
#define kOrdinalRd     27
#define kOrdinalTh     28

// i386 0x00008cb6 ppc 0x0000adcc
void DateToMedString(DateTimeRec date, char *out)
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

// i386 0x00008ef8 ppc 0x0000b014
void DateToLongString(DateTimeRec date, char *out)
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

// i386 0x00002ce6 ppc 0x0000397c
Boolean IsDisabled(ShipObj *ship)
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

// i386 0x0000253d ppc 0x00002ef0
Boolean IsDying(ShipObj *ship)
{
    if (ship->deathTimer > 0.0f)
        return 1;
    if (ship->armor <= 0.0f)
        return 1;
    return 0;
}

#define kMaxHiredEscorts 6

// i386 0x00005795 ppc 0x00006df0
Boolean CanHireEscorts(void)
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

// i386 0x0000b95a ppc 0x0000e53c
Boolean WeaponHasAmmo(ShipObj *ship, short weaponIndex)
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

// i386 0x00004c4a ppc 0x00006124
Boolean SystemIsInhabited(short sys)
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
// i386 0x00009cb9 ppc 0x0000c23c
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

// i386 0x0000d43f ppc 0x00010888
void DrawLegalStatusString(short sys)
{
    long base;
    short haven;
    short clean;
    long status;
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

// i386 0x000057e5 ppc 0x00006e68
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

// i386 0x0000b079 ppc 0x0000d9cc
long PlayerShipTradeInPrice(void)
{
    short i;
    long value;
    long cost;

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
// i386 0x00005896 ppc 0x00006f40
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
// i386 0x0000e007 ppc 0x000116f4
Boolean PlaySoundDistance(short channel, SoundRef sound, short priority, FloatPoint *pos, FloatPoint *listener)
{
    long dy;
    long dx;
    long distSq;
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

/* unused */
// i386 0x0000e131 ppc 0x0001185c
void PlaySoundWait(SoundRef snd)
{
    PlaySound(snd, 9999, gSoundVolume, gSoundVolume);
    while (ST_IsSoundPlaying(snd))
        ;
}

// i386 0x00005906 ppc 0x00006fd0
void CheckSpeechMgr(void)
{
    long response;
    short voices;
    OSErr err;
    Boolean ok;
    Boolean hasSpeech;

    speechMgrPresent = false;
    ok = Gestalt(gestaltVersion, &response) == noErr;
    if (ok) {
        err = Gestalt(gestaltSpeechAttr, &response);
        hasSpeech = err == noErr && BitTst(&response, 31 - gestaltSpeechMgrPresent);
        if (hasSpeech) {
            CountVoices(&voices);
            if (voices > 0)
                speechMgrPresent = true;
        }
    }
}

/* flag: comes back when it has been said */
// i386 0x0000b029 ppc 0x0000d948
void SpeakIt(char *msg, short flag)
{
    static SpeechChannel speechChannel;

    if (speechMgrPresent) {
        if (speechChannel != NULL) {
            DisposeSpeechChannel(speechChannel);
            speechChannel = NULL;
        }
        SpeakString((StringPtr)msg);
        if (flag)
            while (SpeechBusy())
                BusyIdle();
    }
}

/* unused */
// i386 0x00005986 ppc 0x00007080
Boolean HasMaxFightersOnBoard(short shipType)
{
    short j;
    short i;
    short k;
    short bay;
    short outf;

    bay = -1;
    outf = -1;
    for (j = 0; j < kMaxWeapTypes; j++) {
        if (weaponStats[j].guidance == kGuidanceBay
                && weaponStats[j].ammoType == shipType + kFirstResourceID
                && shipData[0].weap[j].count > 0) {
            bay = j;
            break;
        }
    }
    if (bay != -1) {
        for (i = 0; i < kMaxOutfits; i++) {
            for (k = 0; k < kOutfMods; k++) {
                if (outfitSystem[i].techLevel != kOutfTechAbsent && outfitSystem[i].modType[k] == kOutfModAmmo
                        && outfitSystem[i].modVal[k] == bay) {
                    outf = i;
                    break;
                }
            }
        }
    }
    if (outf == -1)
        return true;
    if (shipData[0].weap[bay].ammo >= outfitSystem[outf].maxCount)
        return true;
    return false;
}

/* the player has room for one more; outfitIndex and weapIndex may be -1 */
// i386 0x00005a82 ppc 0x00007190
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
// i386 0x0000c24d ppc 0x0000ef88
short TotalFleetHolds(void)
{
    short i;
    long total;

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
// i386 0x0000cd32 ppc 0x0000feb0
void DestroyPartialFleetCargo(short shipIndex)
{
    double shipHolds;
    double fleetHolds;
    double totalCargo;
    double ratio;
    double lostCargo;
    long share;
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

/* unused */
// i386 0x00005d35 ppc 0x00007498
void FlushKeys(void)
{
    long *keys = (long *)keyMap;

    keys[0] = 0;
    keys[1] = 0;
    keys[2] = 0;
    keys[3] = 0;
}

/* reads the keyboard once for all calls of QuickKeyCheck in this frame */
// i386 0x00005d5a ppc 0x000074b8
void QuickKeyCheckHandler(void)
{
    GetKeys((void *)keyMap);
    quickKeyCheckResult = 0;
}

// i386 0x0000a0af ppc 0x0000c684
short ScanForKeys(void)
{
    KeyMap keys;
    short i;

    GetKeys(keys);
    for (i = 0; i < 128; i++)
        if (isPressed((unsigned char *)keys, i))
            return i;
    return -1;
}

// i386 0x0000a0f5 ppc 0x0000c6e4
unsigned char QuickKeyCheck(short scanCode)
{
    int i;
    unsigned char result;

    if (ignoreKeys)
        return 0;
    if (escortMenuOnscreen > 0) {
        for (i = 0; i < kEscortTypes + 1; i++) {
            if (scanCode == keyPrefs.quickKey[i])
                return 0;
        }
    }
    result = isPressed(keyMap, scanCode);
    if (result)
        quickKeyCheckResult = true;
    return result;
}

// i386 0x0000a158 ppc 0x0000c774
unsigned char QuickKeyCheckPlusEscorts(short scanCode)
{
    unsigned char result;

    if (ignoreKeys)
        return 0;
    result = isPressed(keyMap, scanCode);
    if (result)
        quickKeyCheckResult = true;
    return result;
}

// i386 0x0000a19b ppc 0x0000c7c8
unsigned char KeyCheck(short scanCode)
{
    KeyMap keys;

    if (ignoreKeys)
        return 0;
    GetKeys(keys);
    return isPressed((unsigned char *)keys, scanCode);
}

/* kDemand...; 0: goods the port leaves out */
// i386 0x000056b1 ppc 0x00006d04
short CalcPortDemand(short commodity, unsigned long flags)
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
// i386 0x0000bbe3 ppc 0x0000e880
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
// i386 0x0000bedb ppc 0x0000ebd0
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

// i386 0x00004a0b ppc 0x00005e3c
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

// i386 0x00005d77 ppc 0x000074f0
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

/* unused */
// i386 0x00005df3 ppc 0x000075ac
void InstantFighterRecall(void)
{
    short i;
    short j;

    for (i = 1; i < kMaxShips; i++) {
        if (shipData[i].active && shipData[i].parentShip == 0 && shipData[i].aiType == kAITypeFighter
                && shipData[i].specialMission == -1) {
            for (j = 0; j < kMaxWeapTypes; j++) {
                if (weaponStats[j].ammoType == shipData[i].type + kFirstResourceID
                    && weaponStats[j].guidance == kGuidanceBay) {
                    shipData[0].weap[j].ammo++;
                    statusRedraw[kRedrawWeap] = 1;
                    break;
                }
            }
        }
    }
}

/* the player's ship alone */
// i386 0x00005cb3 ppc 0x0000740c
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

// i386 0x0000cffb ppc 0x00010310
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
// i386 0x00006b59 ppc 0x000085e0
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
    ForeColor(blackColor);
    SWSetPortToWorkArea(gSpriteWorld);
    SetSystemBackgroundColor();
    PaintRect(&gSpriteWorld->windRect);
    ForeColor(blackColor);
    SWSetPortToWindow(gSpriteWorld);

    if (playerIsLanded == 0)
        SWUpdateSpriteWorld(gSpriteWorld, 0);

    if (commCount >= 0) {
        RedrawComm(1);
        SWSetPortToWindow(gSpriteWorld);
        if (useLegacyRenderingPipeline)
            BlitPixieFloatingRectDrawProc(gSpriteWorld->backFrameP, gSpriteWorld->workFrameP,
                         &commRect, &commRect, 0, gSpriteWorld->backgroundValue);
    }

    CopyBits((BitMapPtr)*GetPortPixMap(gSpriteWorld->workFrameP->framePort),
             (BitMapPtr)*GetPortPixMap(GetWindowPort(gWind)),
             &gSpriteWorld->workFrameP->frameRect,
             &gSpriteWorld->windowFrameP->frameRect,
             srcCopy, NULL);

    box = *GetCWindowPortRect(gWind);
    box.left = box.right - kStatusBarWidth;
    strip = box;
    OffsetRect(&strip, -strip.left, -strip.top);

    RedrawStatus(0);
    DrawStatusRadar(0);
    SWSetPortToWindow(gSpriteWorld);
    CopyBits(GetPortBitMapForCopyBits(loadPort.world), (BitMapPtr)*GetPortPixMap(GetWindowPort(gWind)),
             &box, &box, srcCopy, NULL);

    if (playerIsLanded == 0) {
        RedrawComm(0);
        FloaterDrawCallback(gSpriteWorld);
    }
    SWSetPortToWindow(gSpriteWorld);
    QDFlushPortBuffer(GetWindowPort(gWind), NULL);
}

// i386 0x00005e9a ppc 0x0000768c
void PlaySound(SoundRef snd, short priority, short leftVol, short rightVol)
{
    ST_PlaySound(snd, priority, (leftVol + rightVol) / 2);
}

/* unused */
// i386 0x00005ec3 ppc 0x000076a4
void ShowFreeMem(void)
{
    FreeMem();
}

// i386 0x00005ecc ppc 0x000076a8
void AdjustWarpSoundSpeed(double rate)
{
    warpUpSoundSpec.rate = 65536.0 / rate;
    warpUpSoundSpec.leftLevel = gSoundVolume;
    warpUpSoundSpec.rightLevel = gSoundVolume;
}

// i386 0x00005efb ppc 0x000076e4
void AdjustSoundVolume(void)
{
    gSoundVolume = settings.volume * 8;
    if (gSoundVolume > kFullVolume)
        gSoundVolume = kFullVolume;
    if (gSoundVolume < kNoVolume)
        gSoundVolume = kNoVolume;
}

// i386 0x00005f2c ppc 0x0000772c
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

/* Captain Hector, who asks for the licence fee */
// i386 0x00005fdb ppc 0x000077d8
void SpawnNagShip(void)
{
    long j;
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
        if (!(shipClass[gameIsHackedIndex].hacked != 0 ? 1 : 0))
            return;
    }

    for (w = 1; w < kMaxShips; w++) {
        if (shipData[w].active != 0 && shipData[w].persType == kPersCaptainHector)
            return;
    }

    if ((j > 0 && Rand(j) == 0) || (shipClass[gameIsHackedIndex].hacked != 0 ? 1 : 0)) {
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

/* unused */
// i386 0x00006497 ppc 0x00007d38
void *LoadFrameFromCICN(short id)
{
    return 0;
}

// i386 0x0000649e ppc 0x00007d40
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

// i386 0x000064f5 ppc 0x00007d80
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
// i386 0x0000659a ppc 0x00007e78
Boolean AIPerformsComplexManeuvers(ShipObj *ship)
{
    if (playerKills >= Rand(1344) + 256)
        return 1;
    return 0;
}

/* heading lies in the turret's blind spot */
// i386 0x0000b325 ppc 0x0000ddb8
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
// i386 0x000065c2 ppc 0x00007ebc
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
// i386 0x0000674d ppc 0x00008070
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

// i386 0x0000682c ppc 0x00008198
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

/* unused */
// i386 0x0000691b ppc 0x000082d4
float FindDecayedShotPower(ShotObj *shot)
{
    return 1.0f;
}

/* 1.00, give or take the ship type's skillVar in percent */

/* around 1, up to the type's skillVar percent away */
// i386 0x00006922 ppc 0x000082e0
float RandomSkillLevel(short type)
{
    return (Rand(shipClass[type].skillVar * 2 + 1) + (100 - shipClass[type].skillVar)) * 0.01;
}

// i386 0x00006985 ppc 0x00008378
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

/* unused */
// i386 0x000069d1 ppc 0x000083d8
void DebugInt(long n)
{
    Str255 s;

    NumToString(n, s);
    DebugStr(s);
}

/* the system that exists now at the place of sys on the map; -1: none */
// i386 0x00004be0 ppc 0x000060b8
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
// i386 0x00004baa ppc 0x0000607c
short FindFirstCoLocatedSystem(short sys)
{
    if (sys == -1)
        return -1;
    if (systemData[sys].colocGroup == -1)
        return sys;
    return systemData[sys].colocGroup;
}

// i386 0x00006a01 ppc 0x00008404
void HideTheCursor(void)
{
    if (cursorHidden < 10) {
        cursorHidden++;
        HideCursor();
    }
}

// i386 0x00006a1f ppc 0x00008424
void ShowTheCursor(void)
{
    if (cursorHidden > 0) {
        cursorHidden = 0;
        InitCursor();
    }
}

// i386 0x00006a3a ppc 0x00008444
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
            dx = abs((long)shipData[i].pos.x - (long)shot->pos.x);
            dy = abs((long)shipData[i].pos.y - (long)shot->pos.y);
            dist = dx * dx + dy * dy; /* BUG: overflows the short beyond 181 pixels */
            if (dist < bestDist || best == -1) {
                best = i;
                bestDist = dist;
            }
        }
    }
    return best;
}

// i386 0x00006af4 ppc 0x00008568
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

// i386 0x00006e06 ppc 0x00008850
void SetSystemBackgroundBackColor(void)
{
    if (shipData[0].curSystem < 0) {
        BackColor(blackColor);
        return;
    }
    RGBBackColor(&systemData[shipData[0].curSystem].rgb);
}

// i386 0x00004e3d ppc 0x00006390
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

// i386 0x00004f22 ppc 0x0000647c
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

// i386 0x00006e48 ppc 0x0000888c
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

// i386 0x00006ec3 ppc 0x00008908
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

// i386 0x00003225 ppc 0x00004094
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
// i386 0x00006f8f ppc 0x00008a18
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

// i386 0x0000704c ppc 0x00008ad0
Boolean WeaponDisableOnly(short weap)
{
    if ((weaponStats[weap].flags2 & kWeapNotDestroying) != 0)
        return 1;
    return 0;
}

/* moves base from the ship's centre to the barrel that fires next */
// i386 0x00007348 ppc 0x00008df0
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
// i386 0x00007254 ppc 0x00008d10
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
// i386 0x0000706e ppc 0x00008af0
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

// i386 0x0000255f ppc 0x00002f20
Boolean ShipIsCloaked(ShipObj *ship)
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
// i386 0x000074d3 ppc 0x00008fa0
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

// i386 0x0000238f ppc 0x00002c90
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

// i386 0x00002466 ppc 0x00002dc0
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

// i386 0x000075c7 ppc 0x000090dc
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

// i386 0x0000766c ppc 0x000091c0
void PutSpriteInLayer(SpriteRec *sprite, SpriteLayerRec *layer)
{
    if (sprite == NULL || layer == NULL)
        return;
    if (sprite->parentSpriteLayerP == layer)
        return;
    SWRemoveSprite(sprite);
    SWAddSprite(layer, sprite);
}

// i386 0x000076b2 ppc 0x00009224
void GetPlayerContributeBits(unsigned long *lo, unsigned long *hi)
{
    unsigned long bits[2];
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

// i386 0x0000776f ppc 0x00009334
Boolean PlayerMeetsRequirements(unsigned long reqLo, unsigned long reqHi)
{
    unsigned long bits[2];
    unsigned long got[2];

    GetPlayerContributeBits(&bits[0], &bits[1]);
    got[0] = bits[0] & reqLo;
    got[1] = bits[1] & reqHi;
    if (got[0] == reqLo && got[1] == reqHi)
        return 1;
    return 0;
}

/* systems that one jump crosses */
// i386 0x000077b4 ppc 0x00009394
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

// i386 0x0000bafd ppc 0x0000e734
short ShipMaxWeaponRange(ShipObj *ship)
{
    long best;
    long range;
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
// i386 0x00007872 ppc 0x00009498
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
// i386 0x00007926 ppc 0x00009588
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

// i386 0x000049e2 ppc 0x00005e04
void PtoCstr(unsigned char *str)
{
    short len = *str;
    short i;

    for (i = 0; i < len; i++)
        str[i] = str[i + 1];
    str[len] = 0;
}

// i386 0x00004d13 ppc 0x00006210
void CtoPstr(char *str)
{
    short len = strlen(str);
    short i;

    for (i = len; i >= 1; i--)
        str[i] = str[i - 1];
    *str = len;
}

/* after a change of ship, outfits, ranks or cargo: what follows from them is worked out anew */
// i386 0x0000c357 ppc 0x0000f0c8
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

// i386 0x000079c2 ppc 0x00009640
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

// i386 0x00007a82 ppc 0x00009758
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

// i386 0x00007b10 ppc 0x00009850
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

// i386 0x00007bbe ppc 0x00009950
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

// i386 0x00007c5a ppc 0x00009a24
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

// i386 0x00004e14 ppc 0x0000635c
Boolean StellarIsDestroyed(SpobRecord *spob)
{
    if (spob->strength > 0 && (spob->strengthLeft < 0 || spob->deadDaysLeft > 0))
        return 1;
    return 0;
}

// i386 0x0000a989 ppc 0x0000d0d0
Boolean StellarIsLandable(SpobRecord *spob)
{
    if (SpobCanLand(spob) &&
        ((StellarIsDestroyed(spob) && SpobLandOnlyWhenDestroyed(spob)) ||
         (!StellarIsDestroyed(spob) && !SpobLandOnlyWhenDestroyed(spob))))
        return 1;
    return 0;
}

/* a planet or station */
// i386 0x0000a9f8 ppc 0x0000d164
Boolean StellarIsNormalLandable(SpobRecord *spob)
{
    if (StellarIsLandable(spob) && !SpobIsHyperOrWorm(spob))
        return 1;
    return 0;
}

#define kNeutralComponent 0x20

// i386 0x00007d0c ppc 0x00009adc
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

// i386 0x00009134 ppc 0x0000b258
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
// i386 0x00007dc1 ppc 0x00009b98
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

/* unused */
// i386 0x00007e4f ppc 0x00009c50
void UnsplitTwoLineString(const unsigned char *src, unsigned char *dst)
{
    short i;
    short out;
    short len;

    out = 1;
    len = src[0];
    dst[0] = 0;
    for (i = 1; i <= len; i++) {
        if (i < len && src[i] == '\\' && (src[i + 1] == 'n' || src[i + 1] == 'N')) {
            i++;
            dst[out] = ' ';
            dst[0]++;
        } else {
            dst[out] = src[i];
            dst[0]++;
        }
        out++;
    }
}

/* if several have the stellar, the one that exists now */
// i386 0x00007ec1 ppc 0x00009cd4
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

// i386 0x00005981 ppc 0x0000707c
void BusyIdle(void)
{
}

// i386 0x00007f65 ppc 0x00009d7c
void CheckLoMem(void)
{
}

// i386 0x00002732 ppc 0x00003188
unsigned char PlayerBlessedByGovt(short govt, short which)
{
    if (govt < 0 || govt >= kMaxGovts)
        return 0;
    if (which < 0 || which > 1)
        return 0;
    return govtData[govt].blessesPlayer[which];
}

/* spares the user the white that the system paints first */
// i386 0x00007f6a ppc 0x00009d80
void ShowWindowNoFlash(WindowRef window)
{
    SendBehind(window, NULL);
    ShowWindow(window);
}

// i386 0x00007f91 ppc 0x00009db4
void DisposeDialogNoFlash(DialogPtr dlg)
{
    DisposeDialog(dlg);
}

// i386 0x00005869 ppc 0x00006f04
long AdjustedItemCost(OutfRecord *outf, ShipRec *ship)
{
    long cost;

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

// i386 0x00002889 ppc 0x00003330
long AdjustedItemMass(OutfRecord *outf, ShipRec *ship)
{
    long adjusted;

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
// i386 0x00007f9a ppc 0x00009db8
short PickEmergeStellar(ShipObj *ship)
{
    short spob;

    spob = SelectRandomStellarDest(ship, Rand(3) == 0 ? true : false, 0);
    if (spob >= 0 && spob < kMaxStellars && SpobIsHyperOrWorm(&stellarData[spob]))
        return spob;
    return -1;
}

// i386 0x00007ff7 ppc 0x00009e2c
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

// i386 0x0000812a ppc 0x00009fc8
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

// i386 0x0000b145 ppc 0x0000db10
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

// i386 0x00008152 ppc 0x0000a008
void ClearStarfield(void)
{
    short i;

    for (i = 0; i < kMaxStars; i++)
        starData[i].live = 0;
}

// i386 0x00008171 ppc 0x0000a038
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

// i386 0x00004ce2 ppc 0x000061d8
void pstrcpy(unsigned char *dst, unsigned char *src)
{
    short i;

    dst[0] = src[0];
    for (i = 1; i <= src[0]; i++)
        dst[i] = src[i];
    dst[i] = 0;
}

// i386 0x000081d6 ppc 0x0000a0a4
void HideCursorSprite(void)
{
    if (cursorSprite != NULL) {
        SWSetSpriteVisible(cursorSprite, 0);
        cursorAlpha = 0;
    }
}

/* ticks */
// i386 0x00008203 ppc 0x0000a0f4
short WarpSoundDuration(void)
{
    if (doubleTime != 0)
        return jumpSoundLength[1];
    return jumpSoundLength[0];
}

/* one stellar in two entries: same place and name */
// i386 0x0000ab35 ppc 0x0000d334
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
// i386 0x00008225 ppc 0x0000a128
Boolean ShipIsDerelict(ShipObj *ship)
{
    if (ship->govt >= 0 && ship->govt < kMaxGovts && (govtData[ship->govt].flags & kGovtAlwaysDisabled) != 0)
        return 1;
    return 0;
}

// i386 0x0000825a ppc 0x0000a164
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
// i386 0x000082dc ppc 0x0000a22c
void AddToPlayerKills(long amount)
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
// i386 0x0000831c ppc 0x0000a2bc
short WeaponBurstInterval(short weap, short count)
{
    if ((weaponStats[weap].flags & kWeapFireSimultaneously) != 0)
        return weaponStats[weap].burstCount;
    return count * weaponStats[weap].burstCount;
}

/* how many of these weapons fire at once, as far as the ammunition goes */
// i386 0x00008350 ppc 0x0000a2f4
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

// i386 0x00008409 ppc 0x0000a408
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

// i386 0x000084d2 ppc 0x0000a554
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

// i386 0x0000850d ppc 0x0000a5a8
short DrawPicHandle(PicHandle pic, Rect *dstRect)
{
    short err = noErr;
    struct ITImage *ctx = NULL;
    struct ITImage *image = NULL;
    struct ITImage *mask = NULL;
    ITTransparent trans;
    GrafPtr port;
    struct ITRect dstR;

    if (pic != NULL && dstRect != NULL) {
        GetPort(&port);
        if ((ctx = DT_ContextCreateRaw(port, 0)) != NULL) {
            err = DT_ImageFileLoad((void **)pic, &image, &mask, &trans, 0);
            if (err == noErr) {
                dstR = Sys2DT_Rect(dstRect);
                err = DT_DrawImage(ctx, CopySys2DT_Rect(&dstR, dstRect), image, mask, &trans, 0);
                DT_ImageDispose(image);
                if (mask != NULL)
                    DT_ImageDispose(mask);
            }
            else
                DrawPicture(pic, dstRect);
            DT_ContextDispose(ctx);
            ctx = NULL;
        } else
            err = memFullErr;
    }
    return err;
}

// i386 0x00008652 ppc 0x0000a6c8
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

// i386 0x00008710 ppc 0x0000a788
Boolean isPowerPC(void)
{
    host_basic_info_data_t info;
    mach_msg_type_number_t count = HOST_BASIC_INFO_COUNT;

    return host_info(mach_host_self(), HOST_BASIC_INFO, (host_info_t)&info, &count) == KERN_SUCCESS
           && info.cpu_type == CPU_TYPE_POWERPC;
}

// i386 0x00008758 ppc 0x0000a7dc
Boolean isG3(void)
{
    host_basic_info_data_t info;
    mach_msg_type_number_t count = HOST_BASIC_INFO_COUNT;

    return host_info(mach_host_self(), HOST_BASIC_INFO, (host_info_t)&info, &count) == KERN_SUCCESS
           && info.cpu_type == CPU_TYPE_POWERPC
           && info.cpu_subtype == CPU_SUBTYPE_POWERPC_750;
}

// i386 0x000087a6 ppc 0x0000a83c
Boolean isG4(void)
{
    host_basic_info_data_t info;
    mach_msg_type_number_t count = HOST_BASIC_INFO_COUNT;

    return host_info(mach_host_self(), HOST_BASIC_INFO, (host_info_t)&info, &count) == KERN_SUCCESS
           && info.cpu_type == CPU_TYPE_POWERPC
           && (info.cpu_subtype == CPU_SUBTYPE_POWERPC_7400
               || info.cpu_subtype == CPU_SUBTYPE_POWERPC_7450);
}

// i386 0x000087fc ppc 0x0000a8a0
Boolean meetsMinimumRequirements(void)
{
    return !(isG3() || isG4());
}
