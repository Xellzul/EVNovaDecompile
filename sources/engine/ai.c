// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* the ships' AI */
#include <stdlib.h>
#include <math.h>
#include <stddef.h>
#include <string.h>

#include "shipobj.h"
#include "resources.h"
#include "gameconst.h"
#include "piratedcodes.h"
#include "macport.h"
#include "gametypes.h"
#include "stellar.h"
#include "gameutil.h"
#include "ai.h"
#include "dialogs.h"
#include "game.h"
#include "missions.h"
#include "player.h"
#include "render.h"
#include "ships.h"
#include "burger.h"
#include "crashlog.h"
#include "sound.h"
#include "space.h"
#include "burgermath.h"
#include "../mac/include/rt3_ev_nova.h"

#define kFoldDelayTicks     45      /* after the last shot */

/* between the speaker's name and the words */
#if NOVA_VER <= 10000
#define kSpeakerColon ": "
#else
#define kSpeakerColon ":  "
#endif

Boolean scanActive;
short scanCount;
short prevParent[kMaxShips];
short aiComplexity;

/* speeds in pixels a tick */
#define kStandStill         0.35    /* slower than this counts as stopped */
#define kCloseRange 165 /* pixels, on each axis */
#define kCloseRangeF 165.0f
#define kNoJumpRadiusSq     1000000.0 /* no jump within 1000 pixels of the center */

EXTERN_C_BEGIN

/* one frame of an AI ship: ...AI chooses aiState, HighLevelAIHandler the aiSubstate for it, LowLevelAIHandler steers */
// FUNCTION: EVNOVA 0x00401000
// MAC: _AIDispatch i386 0x0008fb52 ppc 0x0009b654
void AIDispatch(ShipObj *ship, Bool noBrains)
{
    Bool skip;
    Bool attackStellar;

    if (ship->type == kShipTypeEscapePod) {
        ship->thrust = ShipAccelRate(ship);
        ship->speedLimit = ShipMaxSpeed(ship);
        ship->desiredHeading = ship->heading;
        ship->aiTimer -= gSpeedMult;
        if (ship->aiTimer < 0.0f)
            ship->active = 0;
        return;
    }
    if (gameFrozen != 0)
        return;

    attackStellar = 0;
    skip = 0;
    if (ship->specialMission != -1) {
        if (currentMissionObjectives[ship->specialMission].active != 0) {
            if (currentMissions[ship->specialMission].specialShipBehavior == kShipBehavProtectPlayer) {
                if (!IsDisabled(ship)) {
                    ship->aiType = kAITypeEscort;
                    ship->parentShip = 0;
                }
            } else if (currentMissions[ship->specialMission].specialShipBehavior == kShipBehavDestroyStellars)
                attackStellar = 1;
        } else {
            ship->specialMission = -1;
            if (ship->parentShip != -1) {
                ship->aiType = shipClass[ship->type].inherentAI;
                ship->parentShip = -1;
                AIMakeShipLeave(ship);
            }
        }
    }

    if (ship->aiTimer <= 0.0f)
        AIHandleCloaking(ship);
    if (ship->hasFormation != 0)
        AICalcFormationPositions(ship, 0);
    if (IsDisabled(ship) && ship->jumpTimer > 0.0f)
        ship->jumpTimer = -1;

    if (ship->jumpTimer < kJumpingInLimit) {
        ship->aiState = kAIStateJumpIn;
        ship->aiSubstate = kSubZoom;
        if (ship->foldSet < shipClass[ship->type].baseSets - 1 &&
            (shipClass[ship->type].shanFlags & kShanFoldingParts) != 0 &&
            ship->foldDir == 0) {
            if ((shipClass[ship->type].shanFlags & kShanUnfoldsWhenFiring) != 0) {
                if (TicksReached(ship->fireTick, kFoldDelayTicks))
                    ship->foldDir = 1;
            } else
                ship->foldDir = 1;
        }
    } else if (ship->aiSubstate != kSubHypJmp && ship->aiSubstate != kSubJmpPar) {
        if (ship->aiState == kAIStateJumpIn)
            ship->aiState = kAIStateHiJack;
        if (ship->hasEscorts != 0 && frameCounter % 8 == ship->index >> 3)
            AIIssueEscortOrders(ship);
        if (noBrains == 0 &&
            ship->aiSubstate != kSubBoard && ship->aiSubstate != kSubAfterBurn &&
            ship->aiState != kAIStateJumpIn &&
            ship->aiState != kAIStateRefuel &&
            ship->aiState != kAIStateRepair &&
            ship->aiState != kAIStateHiJack &&
            ship->aiSubstate != kSubLoJack &&
            ship->aiSubstate != kSubKillAst &&
            ship->aiState != kAIStateDestStel &&
            aiComplexity != 0 &&
            frameCounter % aiComplexity != ship->index % aiComplexity)
            skip = 1;
        if (ship->aiState == kAIStateConfused) {
            if (gSpeedMult > 0.0) {
                if (Rand(100.0 / gSpeedMult) == 0)
                    ship->aiState = kAIStateHiJack;
                else
                    skip = 1;
            } else {
                if (Rand(100) == 0)
                    ship->aiState = kAIStateHiJack;
                else
                    skip = 1;
            }
        }
        if (skip == 0) {
            if (IsDisabled(ship)) {
                ship->parentShip = -1;
                ship->targetShip = -1;
                ship->targetStellar = -1;
                ship->grudge = 0;
                ship->defenseStellar = -1;
                ship->aiState = kAIStateHiJack;
                ship->aiSubstate = kSubLoJack;
            } else if (!AIShipIsEmergingFromHypergate(ship)) {
                if (!AIVerifySwarmLeader(ship))
                    AIFindSwarmLeader(ship);
                if (attackStellar != 0)
                    DeathStarAI(ship);
                else if (ship->defenseStellar != -1)
                    DefenseShipAI(ship);
                else {
                    if ((shipClass[ship->type].flags3 & kShipMiner) != 0 && ship->parentShip == -1)
                        MinerAI(ship);
                    else {
                        if (ship->aiType == kAITypeWimpyTrader)
                            WimpyTraderAI(ship);
                        else if (ship->aiType == kAITypeBraveTrader)
                            BraveTraderAI(ship);
                        else if (ship->aiType == kAITypeWarship) {
                            if (ship->govt != -1) {
                                if ((govtData[ship->govt].flags & kGovtPlunders) != 0)
                                    PirateWarshipAI(ship);
                                else
                                    WarshipAI(ship);
                            } else
                                WarshipAI(ship);
                        } else if (ship->aiType == kAITypeInterceptor)
                            InterceptorAI(ship);
                        else if (ship->aiType >= kAITypeFighter)
                            EscortAI(ship);
                    }
                }
            }
        }
        if ((shipClass[ship->type].flags3 & kShipMiner) != 0 && ship->parentShip == -1)
            miningShipsActive = 1;
        if (ship->aiTimer <= 0.0f && ship->aiState != kAIStateGoStel &&
            ship->foldDir == 0 &&
            ship->foldSet < shipClass[ship->type].baseSets - 1 &&
            (shipClass[ship->type].shanFlags & kShanFoldingParts) != 0) {
            if ((shipClass[ship->type].shanFlags & kShanUnfoldsWhenFiring) != 0) {
                if (TicksReached(ship->fireTick, kFoldDelayTicks))
                    ship->foldDir = 1;
            } else
                ship->foldDir = 1;
        }
    } else {
        if (ship->aiState == kAIStateHypPr && ship->parentShip == 0 &&
            IsDisabled(&shipData[ship->parentShip])) {
            ship->aiState = kAIStateHiJack;
            ship->aiSubstate = kSubLoJack;
            ship->targetShip = -1;
            ship->targetStellar = -1;
            ship->jumpTimer = -1;
        }
        if (ship->aiState == kAIStateHypPr && ship->parentShip > 0 &&
            ship->jumpTimer <= 1.0f &&
            !IsDisabled(&shipData[ship->parentShip]) &&
            shipData[ship->parentShip].aiState == kAIStateFightSh) {
            ship->aiState = kAIStateHiJack;
            ship->aiSubstate = kSubLoJack;
            ship->targetShip = -1;
            ship->targetStellar = -1;
            ship->jumpTimer = -1;
        }
        if (ship->foldSet > 0 && ship->foldDir == 0 &&
            (shipClass[ship->type].shanFlags & kShanFoldingParts) != 0 &&
            (shipClass[ship->type].shanFlags & kShanUnfoldsWhenFiring) == 0)
            ship->foldDir = -1;
    }

    if (skip == 0)
        HighLevelAIHandler(ship);
    LowLevelAIHandler(ship);
}

#define kScanRange          100.0f
#define kScanChance         75
/* the first Windows port has this in single precision */
#if !TARGET_OS_MAC && NOVA_VER <= 10006
#define kScanFineScale          0.0001f
#else
#define kScanFineScale          0.0001
#endif

/* a and b lie within range, across and down */
#define WithinSquare(a, b, range) \
    (FloatAbs((a).x - (b).x) <= range && FloatAbs((a).y - (b).y) <= range)
#define OutsideSquare(a, b, range) \
    (FloatAbs((a).x - (b).x) > range || FloatAbs((a).y - (b).y) > range)
#define HeadingError(ship) abs(AngularDifference((ship)->desiredHeading, (ship)->heading))

/* a warship looks for forbidden cargo and outfits: a fine, a worse record, a mission that fails */
// FUNCTION: EVNOVA 0x00401800
// MAC: _ScanPlayer i386 0x0007e46e ppc 0x000880c4
void ScanPlayer(ShipObj *ship)
{
    short i;
    int32_t amt;
    float windUp;
    short j;
    char c;
    Boolean scanned;
    unsigned char msg[256];
    unsigned char name[256];

    if (ship->aiType != kAITypeWarship && ship->aiType != kAITypeInterceptor)
        return;
    if (ship->govt == -1)
        return;
    if (govtData[ship->govt].penalties[kCrimeSmuggling] == 0)
        return;
    if (OutsideSquare(ship->pos, shipData->pos, kScanRange))
        return;
    if (!ShipVisibleToShip(shipData, ship))
        return;
#if NOVA_VER <= 10000
    if (Rand(3) != 0)
#else
    if (Rand(100) > kScanChance)
#endif
        return;

#if NOVA_VER > 10004
    if (shipData->jumpTimer > 0.0f && !IsDisabled(shipData)) {
        /* the speed HandlePlayer gives the ship in a jump: it has begun to move */
        windUp = (ReadTick() - shipData->jumpTick) * shipClass[shipData->type].mobilityFactor
                / (WarpSoundDuration() * 0.01);
        if (shipClass[shipData->type].mobilityFactor != 0.0f)
            windUp -= 35.0 / shipClass[shipData->type].mobilityFactor;
        if (windUp > 0.0)
            return;
    }
#endif

    scanned = 0;
    if (ship->govt != -1) {
        for (j = 0; j < kMaxActiveMissions; j++) {
            if (currentMissionObjectives[j].active != 0 &&
                (govtData[ship->govt].scanMask &
                 currentMissions[j].scanMask) != 0) {
                scanned = 1;
                if (scanned && currentMissions[j].cargoLoaded != 0 &&
                    currentMissions[j].cargoType != -1) {
                    if ((currentMissions[j].flags & kMissionFailIfScanned) != 0 &&
                        currentMissionObjectives[j].missionFailed == 0) {
                        currentMissionObjectives[j].missionFailed = 1;
                        if ((currentMissionObjectives[j].flags & kMissionHidden) == 0) {
                            ST_PlaySound(beepSnd[kBeepAttention], 1, gSoundVolume);
                            GetIndString(msg, kGameStrList, kStrShipScanned);
                            DisplayComm((char *)msg, kCommFramesHail, 0, kCommTextSize, &rgbWhite, 0, 0);
                        }
                        QuickMissionFailure(j);
                        ship->targetShip = 0;
                        ship->targetStellar = -1;
                        ship->aiState = kAIStateFightSh;
                    } else {
                        /* BUG: mission j's special ship speaks, not the ship that scans */
                        if (currentMissions[j].shipName[0] > 0) {
                            pstrcpy(msg, (unsigned char *)currentMissions[j].shipName);
                        } else {
                            pstrcpy(msg, shipClass[ship->type].name);
                        }
                        PtoCstr(msg);
                        strcat((char *)msg, kSpeakerColon);
                        strncpy((char *)name, (char *)shipName, 64);
                        PtoCstr(name);
                        strcat((char *)msg, (char *)name);
                        strcat((char *)msg, ", ");
                        StrcatIndCString((char *)msg, kGameStrList, kStrAttemptToSmuggle);
                        strcat((char *)msg, " ");
                        StrcatIndCString((char *)msg, kGameStrList, kStrIllegalCargo);
                        strcat((char *)msg, " ");
                        StrcatIndCString((char *)msg, kGameStrList, kStrThroughThisSystem);
                        strcat((char *)msg, " ");
                        StrcatIndCString((char *)msg, kGameStrList, kStrHasBeenDetected);
                        strcat((char *)msg, ".");
#if NOVA_VER <= 10000
                        /* BUG: -crimeTol is meant: a player with a clean record is attacked */
                        if (playerRecord[shipData->curSystem] < govtData[ship->govt].crimeTol) {
                            ship->targetShip = 0;
                            ship->targetStellar = -1;
                            ship->aiState = kAIStateFightSh;
                        } else if (govtData[ship->govt].scanFine != 0) {
#else
                        ship->targetShip = 0;
                        ship->targetStellar = -1;
                        ship->aiState = kAIStateFightSh;
                        if (govtData[ship->govt].scanFine != 0) {
#endif
                            strcat((char *)msg, " ");
                            StrcatIndCString((char *)msg, kGameStrList, kStrYouHaveBeenFined);
                            strcat((char *)msg, " ");
                            if (govtData[ship->govt].scanFine > 0)
                                amt = govtData[ship->govt].scanFine;
                            else {
                                amt = -govtData[ship->govt].scanFine * kScanFineScale * shipData->credits;
                                amt *= 100;
                                if (amt < 1)
                                    amt = 1;
                            }
                            StrcatCommaNumber(amt, (char *)msg);
                            strcat((char *)msg, " ");
                            if (amt > 1)
                                strcat((char *)msg, creditsCString);
                            else
                                strcat((char *)msg, creditCString);
                            strcat((char *)msg, ".");
                            shipData->credits -= amt;
                            if (shipData->credits < 0)
                                shipData->credits = 0;
                            statusRedraw[kRedrawCargo] = 1;
                        }
                        CtoPstr((char *)msg);
                        ST_PlaySound(beepSnd[kBeepMessage], 1, gSoundVolume);
                        DisplayComm((char *)msg, kCommFramesHail, 0, kCommTextSize, &rgbWhite, 0, 0);
                    }
                    break;
                }
            }
        }
        if (playerHasIllegalJunk != 0) {
            if (WithinSquare(ship->pos, shipData->pos, kScanRange)) {
                for (i = 0; i < kMaxJunks; i++) {
                    if (junkData[i].held > 0 &&
                        (govtData[ship->govt].scanMask & junkData[i].scanMask) != 0) {
                        SlapWithPenalty(shipData->curSystem, ship->govt, kCrimeSmuggling, -1);
                        if (ship->persType != -1) {
                            pstrcpy(msg, (unsigned char *)personData[ship->persType].name);
                        } else {
                            pstrcpy(msg, shipClass[ship->type].name);
                        }
                        PtoCstr(msg);
                        strcat((char *)msg, kSpeakerColon);
                        strncpy((char *)name, (char *)shipName, 64);
                        PtoCstr(name);
                        strcat((char *)msg, (char *)name);
                        strcat((char *)msg, ", ");
                        StrcatIndCString((char *)msg, kGameStrList, kStrAttemptToSmuggle);
                        strcat((char *)msg, " ");
                        strcat((char *)msg, junkData[i].lcName);
                        strcat((char *)msg, " ");
                        StrcatIndCString((char *)msg, kGameStrList, kStrThroughThisSystem);
                        strcat((char *)msg, " ");
                        StrcatIndCString((char *)msg, kGameStrList, kStrHasBeenDetected);
                        strcat((char *)msg, ".");
#if NOVA_VER <= 10000
                        if (playerRecord[shipData->curSystem] < -govtData[ship->govt].crimeTol) {
                            ship->targetShip = 0;
                            ship->targetStellar = -1;
                            ship->aiState = kAIStateFightSh;
                        } else if (govtData[ship->govt].scanFine != 0) {
#else
                        ship->targetShip = 0;
                        ship->targetStellar = -1;
                        ship->aiState = kAIStateFightSh;
                        if (govtData[ship->govt].scanFine != 0) {
#endif
                            strcat((char *)msg, " ");
                            StrcatIndCString((char *)msg, kGameStrList, kStrYouHaveBeenFined);
                            strcat((char *)msg, " ");
                            if (govtData[ship->govt].scanFine > 0)
                                amt = govtData[ship->govt].scanFine;
                            else {
                                amt = -govtData[ship->govt].scanFine * kScanFineScale * shipData->credits;
                                amt *= 100;
                                if (amt < 1)
                                    amt = 1;
                            }
                            StrcatCommaNumber(amt, (char *)msg);
                            strcat((char *)msg, " ");
                            if (amt > 1)
                                strcat((char *)msg, creditsCString);
                            else
                                strcat((char *)msg, creditCString);
                            strcat((char *)msg, ".");
                            shipData->credits -= amt;
                            if (shipData->credits < 0)
                                shipData->credits = 0;
                            statusRedraw[kRedrawCargo] = 1;
                        }
                        CtoPstr((char *)msg);
                        ST_PlaySound(beepSnd[kBeepMessage], 1, gSoundVolume);
                        DisplayComm((char *)msg, kCommFramesHail, 0, kCommTextSize, &rgbWhite, 0, 0);
                        playerHasIllegalJunk = 0;
                        break;
                    }
                }
            }
        } else if (playerHasIllegalOutfits != 0 &&
                   WithinSquare(ship->pos, shipData->pos, kScanRange)) {
            for (i = 0; i < kMaxOutfits; i++) {
                if (shipSystems[i] > 0 &&
                    (govtData[ship->govt].scanMask & outfitSystem[i].scanMask) != 0) {
                    SlapWithPenalty(shipData->curSystem, ship->govt, kCrimeSmuggling, -1);
                    if (ship->persType != -1) {
                        pstrcpy(msg, (unsigned char *)personData[ship->persType].name);
                    } else {
                        pstrcpy(msg, shipClass[ship->type].name);
                    }
                    PtoCstr(msg);
                    strcat((char *)msg, kSpeakerColon);
                    strncpy((char *)name, (char *)shipName, 64);
                    PtoCstr(name);
                    strcat((char *)msg, (char *)name);
                    strcat((char *)msg, ", ");
                    StrcatIndCString((char *)msg, kGameStrList, kStrYourPossessionOf);
                    strcat((char *)msg, " ");
                    if (shipSystems[i] == 1) {
                        c = tolower(lcOutfitName[i][1]);
                        if (c == 'a' || c == 'e' || c == 'i' || c == 'o' || c == 'u') {
                            StrcatIndCString((char *)msg, kGameStrList, kStrAn);
                        } else {
                            StrcatIndCString((char *)msg, kGameStrList, kStrA);
                        }
                        strcat((char *)msg, " ");
                        pstrcpy(name, lcOutfitName[i]);
                        PtoCstr(name);
                        strcat((char *)msg, (char *)name);
                    } else {
                        pstrcpy(name, lcPluralOutfitName[i]);
                        PtoCstr(name);
                        strcat((char *)msg, (char *)name);
                    }
                    strcat((char *)msg, " ");
                    StrcatIndCString((char *)msg, kGameStrList, kStrHasBeenDetected);
                    strcat((char *)msg, ".");
                    /* BUG: a negative scanFine, a share of the player's cash, is not taken for outfits */
#if NOVA_VER <= 10000
                    if (playerRecord[shipData->curSystem] < -govtData[ship->govt].crimeTol) {
                        ship->targetShip = 0;
                        ship->targetStellar = -1;
                        ship->aiState = kAIStateFightSh;
                    } else if (govtData[ship->govt].scanFine > 0) {
#else
                    ship->targetShip = 0;
                    ship->targetStellar = -1;
                    ship->aiState = kAIStateFightSh;
                    if (govtData[ship->govt].scanFine > 0) {
#endif
                        strcat((char *)msg, " ");
                        StrcatIndCString((char *)msg, kGameStrList, kStrYouHaveBeenFined);
                        strcat((char *)msg, " ");
                        StrcatCommaNumber(govtData[ship->govt].scanFine, (char *)msg);
                        strcat((char *)msg, " ");
                        if (govtData[ship->govt].scanFine > 1)
                            strcat((char *)msg, creditsCString);
                        else
                            strcat((char *)msg, creditCString);
                        strcat((char *)msg, ".");
                        shipData->credits -= govtData[ship->govt].scanFine;
                        if (shipData->credits < 0)
                            shipData->credits = 0;
                        statusRedraw[kRedrawCargo] = 1;
                    }
                    CtoPstr((char *)msg);
                    ST_PlaySound(beepSnd[kBeepMessage], 1, gSoundVolume);
                    DisplayComm((char *)msg, kCommFramesHail, 0, kCommTextSize, &rgbWhite, 0, 0);
                    playerHasIllegalOutfits = 0;
                    break;
                }
            }
        }
    }
}

// FUNCTION: EVNOVA 0x00402810
// MAC: _AISetup i386 0x0007f3e2 ppc 0x00088eb8
void AISetup(ShipObj *ship)
{
    ship->aiState = kAIStateHiJack;
    ship->aiSubstate = kSubLoJack;
    ship->lastStellar = -2;
    ship->lastInspected = -1;
    ship->escortOrder = -1;
    ship->swarmLeader = -1;
    ship->formLeader = -1;
}

/* travels from stellar to stellar and flees when attacked */
// FUNCTION: EVNOVA 0x00402860
// MAC: _WimpyTraderAI i386 0x0008b029 ppc 0x00096590
void WimpyTraderAI(ShipObj *ship)
{
    if (IsDisabled(ship))
        return;
    if (ship->aiState == kAIStateRefuel || ship->aiState == kAIStateRepair)
        return;
#if NOVA_VER > 10000
    if (ship->aiState == kAIStateCountWait)
        return;
#endif
    if (ship->aiState == kAIStateHiJack) {
        if (RecentlyVisitedStellarInSystem(ship, ship->curSystem)) {
            if (AIShipHasFuelForJump(ship))
                AIMakeShipLeave(ship);
            else
                ship->aiState = kAIStateWait;
        } else {
            ship->targetStellar = -1;
            ship->targetStellar = SelectRandomStellarDest(ship, 0, 0);
            if (ship->targetStellar != -1) {
                ship->navTargetKind = kNavTargetStellar;
                ship->aiState = kAIStateGoStel;
            } else if (AIShipHasFuelForJump(ship)) {
                AIMakeShipLeave(ship);
            } else {
                ship->aiState = kAIStateWait;
            }
        }
    }
    if (ship->grudge > 0 && ship->targetShip != -1) {
        if (ship->parentShip == 0) {
            ship->aiState = kAIStateFlyPr;
            ship->targetStellar = 0;
        } else {
            ship->aiState = kAIStateDefRet;
        }
    }
    if (ship->aiState == kAIStateDefRet)
        AICallForHelp(ship);
}

/* shoots asteroids and gathers what they leave; else it trades */
// FUNCTION: EVNOVA 0x00402980
// MAC: _MinerAI i386 0x0008b202 ppc 0x000967d8
void MinerAI(ShipObj *ship)
{
    Boolean destroysAsteroids;
    Boolean scoopsDebris;
    Boolean goTrade;

    if (IsDisabled(ship)) {
        ship->aiState = kAIStateHiJack;
        ship->aiSubstate = kSubLoJack;
        ship->targetStellar = -1;
        ship->targetShip = -1;
        return;
    }
#if NOVA_VER > 10000
    if (ship->aiState == kAIStateCountWait)
        return;
#endif

    if (ship->grudge > 0 && ship->targetShip != -1) {
        ship->aiState = kAIStateDefRet;
    } else {
        scoopsDebris = 0;
        destroysAsteroids = 0;
        goTrade = 0;
        if (shipClass[ship->type].flags3 & kShipDestroysAsteroids)
            destroysAsteroids = 1;
        if (shipClass[ship->type].flags3 & kShipScoopsDebris)
            scoopsDebris = 1;
        if (!destroysAsteroids && !scoopsDebris)
            goTrade = 1;

        if (destroysAsteroids) {
            if (ship->aiState != kAIStateHypOut) {
                if (asteroidData[0].active != 0) {
                    ship->aiState = kAIStateAtkAster;
                } else {
                    ship->targetShip = -1;
                    ship->targetStellar = -1;
                    ship->aiState = kAIStateWait;
                }
            }
        }
        if (scoopsDebris) {
            if (ship->canScoop != 0) {
                if (TotalCargo(ship) >= shipClass[ship->type].cargo) {
                    AIMakeShipLeave(ship);
                } else if (miningBoxesActive) {
                    ship->aiState = kAIStateScoop;
                } else if (destroysAsteroids) {
                    ship->aiState = kAIStateAtkAster;
                } else {
                    goTrade = 1;
                }
            } else {
                goTrade = 1;
            }
        }
        if (goTrade) {
            if (ship->aiTimer <= 0.0f) {
                if (ship->targetStellar == -1)
                    ship->targetStellar = SelectNearestAnyStellar(ship, ship->lastStellar);
                if (ship->targetStellar != -1 && ship->aiState != kAIStateHypOut
                        && ship->aiState != kAIStateDefRet) {
                    ship->aiState = kAIStateGoStel;
                    ship->lastStellar = ship->targetStellar;
                } else if (AIShipHasFuelForJump(ship)) {
                    AIMakeShipLeave(ship);
                } else {
                    ship->aiState = kAIStateWait;
                }
            } else {
                ship->targetStellar = -1;
                ship->aiState = kAIStateHiJack;
            }
        }
    }

    if (ship->aiState == kAIStateDefRet)
        AICallForHelp(ship);
}

#define kFightRange 1250

/* travels like the wimpy one and fights back */
// FUNCTION: EVNOVA 0x00402bd0
// MAC: _BraveTraderAI i386 0x0008b493 ppc 0x00096ab4
void BraveTraderAI(ShipObj *ship)
{
    short dx;
    short dy;

    if (IsDisabled(ship))
        return;
    if (ship->aiState == kAIStateRefuel || ship->aiState == kAIStateRepair)
        return;
#if NOVA_VER > 10000
    if (ship->aiState == kAIStateCountWait)
        return;
#endif
    if (ship->aiState == kAIStateHiJack) {
        if (RecentlyVisitedStellarInSystem(ship, ship->curSystem)) {
            if (AIShipHasFuelForJump(ship))
                AIMakeShipLeave(ship);
            else
                ship->aiState = kAIStateWait;
        } else {
            ship->targetStellar = -1;
            ship->targetStellar = SelectRandomStellarDest(ship, 0, 0);
            if (ship->targetStellar != -1) {
                ship->navTargetKind = kNavTargetStellar;
                ship->aiState = kAIStateGoStel;
            } else if (AIShipHasFuelForJump(ship)) {
                AIMakeShipLeave(ship);
            } else {
                ship->aiState = kAIStateWait;
            }
        }
    }

    if (ship->grudge > 0 && ship->targetShip != -1) {
        dx = abs((short)(ship->pos.x - shipData[ship->targetShip].pos.x));
        dy = abs((short)(ship->pos.y - shipData[ship->targetShip].pos.y));
        if (dx <= kFightRange && dy <= kFightRange) {
            if (ship->jumpTimer <= 0.0f)
                ship->aiState = kAIStateFightSh;
        } else if (ship->parentShip == 0) {
            ship->aiState = kAIStateFlyPr;
            ship->targetStellar = 0;
        } else {
            ship->aiState = kAIStateDefRet;
        }
    }

    if (ship->aiState == kAIStateDefRet) {
        AICallForHelp(ship);
        AICallForReinforcements(ship, 0);
    } else if (ship->aiState == kAIStateFightSh && ship->targetShip != -1 && ship->targetShip != 0
            && shipData[ship->targetShip].aiType >= kAITypeWarship) {
        AICallForHelp(ship);
    }
}

#define kNeverRetreat (-32767)

/* looks for enemies and fights them */
// FUNCTION: EVNOVA 0x00402e50
// MAC: _WarshipAI i386 0x0008b729 ppc 0x00096e14
void WarshipAI(ShipObj *ship)
{
    Boolean neverAttacks;
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    int n;
    int i;
#else
    short n;
    short i;
#endif
    int32_t thresh;

    if (IsDisabled(ship))
        return;
    if (ship->aiState == kAIStateRefuel || ship->aiState == kAIStateRepair)
        return;
#if NOVA_VER > 10000
    if (ship->aiState == kAIStateCountWait)
        return;
#endif

    if (ship->govt != -1 && ship->jumpTimer > kJumpingInLimit && ship->jumpTimer <= 0.0f) {
        if ((govtData[ship->govt].flags & kGovtAlwaysAttacksPlayer) != 0) {
#if NOVA_VER <= 10004
            if (!IsThreatToPlayer(ship)) {
#else
            if (!IsThreatToPlayer(ship) && ShipVisibleToShip(shipData, ship)) {
#endif
                AIMakeShipAttackPlayer(ship);
                ship->targetShip = 0;
                ship->grudge = 1;
            }
        } else {
            neverAttacks = govtData[ship->govt].flags & kGovtNeverAttacksPlayer;
            if (neverAttacks && IsThreatToPlayer(ship)) {
                ship->targetShip = -1;
                ship->aiState = kAIStateHiJack;
            }
        }
    }

    if (ship->aiSubstate == kSubHypJmp &&
        ship->aiState != kAIStateHypOut &&
        ship->aiState != kAIStateHypPr)
        ship->aiState = kAIStateHypOut;

    if (ship->aiState == kAIStateHiJack) {
        if (ship->targetShip != -1) {
            if (ship->jumpTimer <= 0.0f && ship->aiState != kAIStateInspect)
                ship->aiState = kAIStateFightSh;
        } else if (ship->jumpTimer <= 0.0f &&
                   ship->aiState != kAIStateDefRet) {
            if (ship->targetShip == -1) {
                SelectWarshipTarget(ship);
                if (ship->targetShip != -1)
                    ship->aiState = kAIStateFightSh;
                else if (RecentlyVisitedStellarInSystem(ship, ship->curSystem)) {
                    if (AIShipHasFuelForJump(ship))
                        AIMakeShipLeave(ship);
                    else
                        ship->aiState = kAIStateWait;
                } else {
                    ship->targetStellar = -1;
                    ship->targetStellar = SelectRandomStellarDest(ship, 0, 0);
                    if (ship->targetStellar != -1) {
                        ship->navTargetKind = kNavTargetStellar;
                        ship->aiState = kAIStateGoStel;
                    } else if (AIShipHasFuelForJump(ship))
                        AIMakeShipLeave(ship);
                    else
                        ship->aiState = kAIStateWait;
                }
            }
            if (ship->targetShip == -1) {
                if (RecentlyVisitedStellarInSystem(ship, ship->curSystem)) {
                    if (AIShipHasFuelForJump(ship))
                        AIMakeShipLeave(ship);
                    else
                        ship->aiState = kAIStateWait;
                } else {
                    ship->targetStellar = -1;
                    ship->targetStellar = SelectRandomStellarDest(ship, 0, 0);
                    if (ship->targetStellar != -1) {
                        ship->navTargetKind = kNavTargetStellar;
                        ship->aiState = kAIStateGoStel;
                    } else if (AIShipHasFuelForJump(ship))
                        AIMakeShipLeave(ship);
                    else
                        ship->aiState = kAIStateWait;
                }
            }
        }
    }

    if (ship->grudge > 0 && ship->targetShip != -1 && ship->jumpTimer <= 0.0f) {
        if (ship->aiState != kAIStateInspect && ship->aiState != kAIStateDefRet)
            ship->aiState = kAIStateFightSh;
    }

    if (ship->aiState == kAIStateGoStel ||
        ship->aiState == kAIStateGoHGate ||
        ship->aiState == kAIStateHypOut) {
        if (ship->targetShip != -1) {
            if (ship->jumpTimer <= 0.0f && ship->aiState != kAIStateInspect)
                ship->aiState = kAIStateFightSh;
        } else if (ship->aiState != kAIStateDefRet &&
                   ship->jumpTimer <= 0.0f) {
            SelectWarshipTarget(ship);
            if (ship->targetShip != -1)
                ship->aiState = kAIStateFightSh;
        }
    }

    if (ship->aiState == kAIStateWait) {
        ship->targetShip = -1;
        SelectWarshipTarget(ship);
        if (ship->targetShip == -1) {
            n = 0;
            for (i = 1; i < kMaxShips; i++) {
                if (shipData[i].parentShip == ship->index &&
                    shipData[i].active != 0 &&
                    shipData[i].aiType == kAITypeFighter &&
                    shipData[i].defenseStellar == -1 &&
                    !IsDisabled(&shipData[i]))
                    n++;
            }
            if (n == 0)
                ship->aiState = kAIStateHiJack;
        }
    }

    if (ship->targetShip != -1 && ship->aiState == kAIStateFightSh) {
        if (shipData[ship->targetShip].active == 0 ||
            IsDying(&shipData[ship->targetShip]) ||
            (IsDisabled(&shipData[ship->targetShip]) != 0 &&
             !AIHasDestroyingWeapons(ship))) {
            ship->aiState = kAIStateHiJack;
            ship->targetShip = -1;
        }
    }

    if (ship->targetShip != -1 && ship->govt != -1 &&
        ship->aiState == kAIStateFightSh &&
        (govtData[ship->govt].flags & kGovtRetreatsWhenHurt) != 0 &&
        ship->shield < ShipShieldCapacity(ship) * 0.5 &&
        ship->odds >= 0.0f) {
        if (systemData[ship->curSystem].reinforceFleet != -1) {
            if (GovtAllies(ship->govt, fleetData[systemData[ship->curSystem].reinforceFleet].govt)) {
                if (systemData[ship->curSystem].reinforceTimer > 0.0f) {
                    if (ship->odds > govtData[ship->govt].maxOdds * 2.0f)
                        ship->aiState = kAIStateDefRet;
                } else {
                    if (ship->odds > govtData[ship->govt].maxOdds)
                        ship->aiState = kAIStateDefRet;
                }
            } else {
                if (ship->odds > govtData[ship->govt].maxOdds)
                    ship->aiState = kAIStateDefRet;
            }
        } else {
            if (ship->odds > govtData[ship->govt].maxOdds)
                ship->aiState = kAIStateDefRet;
        }
    }

    if (ship->targetShip != -1 &&
        ship->aiState != kAIStateInspect &&
        ship->aiState != kAIStateDefRet) {
        if (ship->jumpTimer <= 0.0f)
            ship->aiState = kAIStateFightSh;

        if (ship->persType == -1) {
            thresh = kNeverRetreat;
            if (ship->aggression == 1)
                thresh = ShipShieldCapacity(ship) * 0.3;
            if (ship->aggression == 2)
                thresh = ShipShieldCapacity(ship) * 0.15;
            if (ship->aggression == 4)
                thresh = kNeverRetreat;
        } else
            thresh = ShipShieldCapacity(ship) *
                     (personData[ship->persType].coward * 0.01);

        if (ship->shield < thresh && ship->parentShip == -1 &&
            ship->govt != -1 &&
            (govtData[ship->govt].flags & kGovtRetreatsWhenHurt) != 0) {
            if (ship->aiState != kAIStateHypOut && ship->aiState != kAIStateDefRet
                    && ship->aiState != kAIStateHypPr)
                ship->aiState = kAIStateDefRet;
        }

        if ((shipClass[ship->type].flags2 & kShipAmmoAware) != 0 && AIShipIsOutOfAmmo(ship) != 0) {
            if (ship->aiState != kAIStateHypOut && ship->aiState != kAIStateDefRet
                    && ship->aiState != kAIStateHypPr)
                ship->aiState = kAIStateDefRet;
        }
    }

    if (ship->aiState == kAIStateHypOut && !AIShipHasFuelForJump(ship)) {
        ship->targetStellar = -1;
        ship->targetStellar = SelectRandomStellarDest(ship, 0, 0);
        if (ship->targetStellar != -1) {
            ship->navTargetKind = kNavTargetStellar;
            ship->aiState = kAIStateGoStel;
        } else if (AIShipHasFuelForJump(ship))
            AIMakeShipLeave(ship);
        else
            ship->aiState = kAIStateWait;
    }

    if (ship->aiState == kAIStateFightSh && AIShipIsOutOfAmmo(ship) == 2) {
        ship->aiState = kAIStateHiJack;
        ship->aiSubstate = kSubLoJack;
        ship->targetShip = -1;
        ship->targetStellar = -1;
    }
}

#define kBoardCashInDelay   100.0f
#define kBackOffDelay       120.0f

/* the same, of a government that plunders: it disables and boards */
// FUNCTION: EVNOVA 0x004038b0
// MAC: _PirateWarshipAI i386 0x0008c2d2 ppc 0x00097d20
void PirateWarshipAI(ShipObj *ship)
{
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    int i;
#else
    short i;
#endif

    if (IsDisabled(ship))
        return;
#if NOVA_VER > 10000
    if (ship->aiState == kAIStateCountWait)
        return;
#endif

    if (ship->targetShip != -1) {
        if (shipData[ship->targetShip].active != 0) {
            if (IsDying(&shipData[ship->targetShip])) {
                ship->targetShip = -1;
                ship->aiState = kAIStateHiJack;
            }
        } else {
            ship->targetShip = -1;
            ship->aiState = kAIStateHiJack;
        }
    }

    if (ship->aiState == kAIStateHiJack ||
        (ship->targetShip == -1 && ship->aiState != kAIStateUnPlunder)) {
        ship->targetShip = -1;
        AIFindShipToPlunder(ship);
        if (ship->targetShip == -1)
            SelectWarshipTarget(ship);
        if (ship->targetShip != -1) {
            if ((ship->targetShip == 0 ||
                 shipData[ship->targetShip].formerEscort >= 0 ||
                 shipClass[shipData[ship->targetShip].type].inherentAI <=
                     kAITypeBraveTrader)
#if NOVA_VER > 10004
                && shipClass[shipData[ship->targetShip].type].crew != 0
#endif
                )
                ship->aiState = kAIStatePlunder;
            else
                ship->aiState = kAIStateFightSh;
        } else {
            if (RecentlyVisitedStellarInSystem(ship, ship->curSystem)) {
                if (AIShipHasFuelForJump(ship))
                    AIMakeShipLeave(ship);
                else
                    ship->aiState = kAIStateWait;
            } else if (ship->targetStellar == -1) {
                ship->targetStellar = SelectRandomStellarDest(ship, 0, 0);
                if (ship->targetStellar != -1) {
                    ship->navTargetKind = kNavTargetStellar;
                    ship->aiState = kAIStateGoStel;
                } else if (AIShipHasFuelForJump(ship)) {
                    AIMakeShipLeave(ship);
                } else {
                    ship->aiState = kAIStateWait;
                }
            } else if (AIShipHasFuelForJump(ship)) {
                AIMakeShipLeave(ship);
            } else {
                ship->aiState = kAIStateWait;
            }
        }
    }

    if (ship->targetShip != -1 &&
        (ship->aiState == kAIStatePlunder ||
         ship->aiState == kAIStateFightSh)) {
        if ((ship->targetShip == 0 ||
             shipData[ship->targetShip].formerEscort >= 0 ||
             shipClass[shipData[ship->targetShip].type].inherentAI <=
                 kAITypeBraveTrader)
#if NOVA_VER > 10004
            && shipClass[shipData[ship->targetShip].type].crew > 0
#endif
            ) {
            if (shipData[ship->targetShip].boarded != 0) {
                ship->aiState = kAIStateFightSh;
                for (i = 1; i < kMaxShips; i++) {
                    if (shipData[i].active != 0 &&
                        i != ship->index &&
                        i != ship->targetShip &&
                        shipData[i].parentShip != 0 &&
                        !IsDisabled(&shipData[i]) &&
                        shipData[i].targetShip == ship->targetShip &&
                        (shipData[i].aiState == kAIStatePlunder ||
                         /* BUG: aiState is meant; as a substate the number is another one */
                         shipData[i].aiSubstate == kAIStateUnPlunder)) {
#if NOVA_VER <= 10000
                        ship->aiState = kAIStateHiJack;
#else
                        ship->aiState = kAIStateCountWait;
#endif
                        ship->aiSubstate = kSubLoJack;
                        ship->targetShip = -1;
                        ship->targetStellar = -1;
                        ship->grudge = 0;
#if NOVA_VER > 10000
                        ship->aiTimer = kBackOffDelay;
#endif
                        break;
                    }
                }
            } else {
                ship->aiState = kAIStatePlunder;
            }
        } else {
            ship->aiState = kAIStateFightSh;
        }
    }

    if (ship->aiState == kAIStateFightSh &&
        ship->aiSubstate == kSubBoard &&
        ship->targetStellar != -1 &&
        ship->aiTimer <= 0.0f) {
        ship->aiTimer = kBoardCashInDelay;
        ship->aiState = kAIStateUnPlunder;
        ship->aiSubstate = kSubLoJack;
        ship->defenseStellar = -1;
        AIPlunderShipContents(ship, &shipData[ship->targetStellar]);
        ship->targetShip = -1;
        ship->targetStellar = -1;
    }

    if (ship->aiState == kAIStateFightSh && ship->targetShip != -1 &&
        IsDisabled(&shipData[ship->targetShip])) {
        if (shipClass[shipData[ship->targetShip].type].inherentAI >= kAITypeWarship &&
            ship->targetShip != 0 &&
            shipData[ship->targetShip].formerEscort < 0 &&
            (AIHasDestroyingWeapons(ship) == 0 ||
             AIShipIsOutOfAmmo(ship) == 2)) {
            ship->aiState = kAIStateHiJack;
            ship->targetShip = -1;
        }
    }

    if ((ship->aiState == kAIStateFightSh ||
         ship->aiState == kAIStatePlunder) &&
        AIShipIsOutOfAmmo(ship) == 2) {
        ship->aiState = kAIStateHiJack;
        ship->aiSubstate = kSubLoJack;
        ship->targetShip = -1;
        ship->targetStellar = -1;
    }
}

/* scans the ships in its system and fights enemies */
// FUNCTION: EVNOVA 0x00403de0
// MAC: _InterceptorAI i386 0x0008c895 ppc 0x00098428
void InterceptorAI(ShipObj *ship)
{
    Boolean neverAttacks;
    short i;
    short n;
    short j;
    short pick; /* a ship, then a stellar */
    unsigned char msg[256];
    short mission;
    unsigned char name[256];

    if (IsDisabled(ship))
        return;
#if NOVA_VER > 10000
    if (ship->aiState == kAIStateCountWait)
        return;
#endif

    if (ship->persType == kPersCaptainHector) {
        if (ship->jumpTimer <= 0.0f) {
            if (ship->aiTimer <= 0.0f) {
                if (ship->lastInspected != 0) {
                    if (IsDying(shipData)) {
                        if (AIShipHasFuelForJump(ship))
                            AIMakeShipLeave(ship);
                        else
                            ship->aiState = kAIStateWait;
#if NOVA_VER <= 10002
                    } else if (totalDaysPlayed > kSharewareGraceDays) {
#else
                    } else if (totalDaysPlayed * (1 - IS_REGISTERED()) > kSharewareGraceDays) {
#endif
                        ship->aiState = kAIStateFightSh;
                        ship->targetShip = 0;
                        ship->targetStellar = -1;
                        ship->grudge = 1;
                    } else {
                        ship->aiState = kAIStateInspect;
                        ship->targetShip = 0;
                    }
                } else if (ship->aiState != kAIStateFightSh) {
                    if (AIShipHasFuelForJump(ship))
                        AIMakeShipLeave(ship);
                    else
                        ship->aiState = kAIStateWait;
                }
            }
        }
        return;
    }

    if (ship->aiState == kAIStateRefuel || ship->aiState == kAIStateRepair)
        return;

    if (ship->govt != -1 && ship->jumpTimer > kJumpingInLimit && ship->jumpTimer <= 0.0f) {
        if ((govtData[ship->govt].flags & kGovtAlwaysAttacksPlayer) != 0) {
#if NOVA_VER <= 10004
            if (!IsThreatToPlayer(ship)) {
#else
            if (!IsThreatToPlayer(ship) && ShipVisibleToShip(shipData, ship)) {
#endif
                AIMakeShipAttackPlayer(ship);
                ship->targetShip = 0;
                ship->grudge = 1;
            }
        } else {
            neverAttacks = govtData[ship->govt].flags & kGovtNeverAttacksPlayer;
            if (neverAttacks && IsThreatToPlayer(ship)) {
                ship->targetShip = -1;
                ship->aiState = kAIStateHiJack;
            }
        }
    }

    if (ship->grudge > 0 && ship->targetShip != -1 &&
        ship->aiState != kAIStateDefRet &&
        ship->aiState != kAIStateInspect &&
        ship->aiState != kAIStateRefuel &&
        ship->aiState != kAIStateRepair &&
        ship->jumpTimer <= 0.0f)
        ship->aiState = kAIStateFightSh;

    for (i = 0; i < kMaxShips; i++) {
        if (shipData[i].active == 0 && i == ship->lastInspected)
            ship->lastInspected = -1;
    }

    if ((ship->aiState == kAIStateHiJack ||
         ship->aiState == kAIStateGoStel ||
         ship->aiState == kAIStateGoHGate) &&
        ship->aiTimer <= 0.0f) {
        if (ship->targetShip != -1) {
            if (ship->jumpTimer <= 0.0f && shipData[ship->targetShip].active != 0 && ship->grudge > 0)
                ship->aiState = kAIStateFightSh;
        } else {
            ship->targetShip = -1;
            SelectWarshipTarget(ship);
            if (ship->targetShip != -1 && ship->jumpTimer <= 0.0f)
                ship->aiState = kAIStateFightSh;
        }
        if (ship->targetShip == -1) {
            n = 0;
            for (i = 0; i < kMaxShips; i++) {
                if (i != ship->index && shipData[i].active != 0 &&
                    i != ship->lastInspected && shipData[i].aiType != kAITypeInterceptor &&
                    ShipVisibleToShip(&shipData[i], ship) &&
                    shipData[i].curSystem == ship->curSystem)
                    n++;
            }
            if (n > 0) {
                while (ship->targetShip == -1) {
                    pick = Rand(kMaxShips);
                    if (pick != ship->index && shipData[pick].active != 0 &&
                        pick != ship->lastInspected && shipData[pick].aiType != kAITypeInterceptor &&
                        ShipVisibleToShip(&shipData[pick], ship) &&
                        shipData[pick].curSystem == ship->curSystem) {
                        ship->targetShip = pick;
                        ship->lastInspected = pick;
                        ship->aiState = kAIStateInspect;
                        if (pick == 0) {
                            mission = -1;
                            if (ship->govt != -1) {
                                for (j = 0; j < kMaxActiveMissions; j++) {
                                    if (currentMissionObjectives[j].active != 0) {
                                        if (currentMissions[j].cargoLoaded != 0) {
                                            if ((govtData[ship->govt].scanMask &
                                                 currentMissions[j].scanMask) != 0) {
                                                mission = j;
                                                break;
                                            }
                                        }
                                    }
                                }
                            }
                            if (mission != -1 && commCount < 0) {
                                strncpy((char *)msg, (char *)shipClass[ship->type].name, 63);
                                PtoCstr(msg);
                                strcat((char *)msg, kSpeakerColon);
                                strncpy((char *)name, (char *)shipName, 63);
                                PtoCstr(name);
                                strcat((char *)msg, (char *)name);
                                strcat((char *)msg, ", ");
                                StrcatIndCString((char *)msg, kGameStrList,
                                                Rand(3) + kStrInspectionFirst);
                                strcat((char *)msg, ".");
                                CtoPstr((char *)msg);
                                ST_PlaySound(beepSnd[kBeepMessage], 1, gSoundVolume);
                                DisplayComm((char *)msg, kCommFramesHail, 0, kCommTextSize, &rgbWhite, 0, 0);
                            }
                        }
                    }
                }
            }
        }
        if (ship->targetShip == -1 && ship->aiState == kAIStateHiJack) {
            ship->lastStellar = -2;
            pick = SelectRandomStellarDest(ship, 0, 1);
            if (pick == -1) {
                if (AIShipHasFuelForJump(ship))
                    AIMakeShipLeave(ship);
                else
                    ship->aiState = kAIStateWait;
            } else {
                if (StellarIsDestroyed(&stellarData[pick]))
                    ship->aiState = kAIStateWait;
                else {
                    ship->targetStellar = pick;
                    ship->aiState = kAIStateGoStel;
                }
            }
        }
    }

    if (ship->targetShip != -1 && ship->govt != -1 &&
        ship->aiState == kAIStateFightSh &&
        /* BUG: the flag for retreating at 25% shields (0x0010) is meant */
        (govtData[ship->govt].flags & kGovtPersNoEscapePod) != 0 &&
        ship->shield < ShipShieldCapacity(ship) * 0.5 &&
        ship->odds >= 0.0f) {
        if (systemData[ship->curSystem].reinforceFleet != -1) {
            if (GovtAllies(ship->govt, fleetData[systemData[ship->curSystem].reinforceFleet].govt)) {
                if (systemData[ship->curSystem].reinforceTimer > 0.0f) {
                    if (ship->odds > govtData[ship->govt].maxOdds * 2.0f)
                        ship->aiState = kAIStateDefRet;
                } else {
                    if (ship->odds > govtData[ship->govt].maxOdds)
                        ship->aiState = kAIStateDefRet;
                }
            } else {
                if (ship->odds > govtData[ship->govt].maxOdds)
                    ship->aiState = kAIStateDefRet;
            }
        } else {
            if (ship->odds > govtData[ship->govt].maxOdds)
                ship->aiState = kAIStateDefRet;
        }
    }

    if (ship->targetShip != -1 && ship->aiState == kAIStateFightSh &&
        IsDisabled(&shipData[ship->targetShip]) &&
        !AIHasDestroyingWeapons(ship)) {
        ship->targetShip = -1;
        ship->aiState = kAIStateHiJack;
    }

    if ((shipClass[ship->type].flags2 & kShipAmmoAware) != 0 && AIShipIsOutOfAmmo(ship) != 0) {
        if (ship->aiState != kAIStateHypOut && ship->aiState != kAIStateDefRet
                && ship->aiState != kAIStateHypPr)
            ship->aiState = kAIStateDefRet;
    }

    if (ship->targetShip != -1 && ship->aiState == kAIStateInspect &&
        !ShipVisibleToShip(&shipData[ship->targetShip], ship)) {
        ship->targetShip = -1;
        ship->targetStellar = -1;
        ship->aiState = kAIStateHiJack;
        ship->aiSubstate = kSubLoJack;
    }

    if (ship->targetShip != -1 && ship->govt != -1 && ship->aiState == kAIStateInspect) {
        pick = ship->targetShip;
        SelectWarshipTarget(ship);
        if (ship->targetShip == -1) {
            ship->targetShip = pick;
            ship->aiState = kAIStateInspect;
        }
    }
}

#define kDefendRange        550      /* an escort looks this far from its parent */
#define kEscortRangeSq      (kDefendRange * kDefendRange * 1.35) /* past it the target is dropped */

// FUNCTION: EVNOVA 0x004048a0
// MAC: _EscortAI i386 0x000838d2 ppc 0x0008ddf4
void EscortAI(ShipObj *ship)
{
    short ammo;

#if NOVA_VER > 10000
    if (ship->aiState == kAIStateCountWait)
        return;
#endif
#if NOVA_VER > 10000
    if (ship->parentShip != 0 && (ship->aiState == kAIStateRefuel ||
                                  ship->aiState == kAIStateRepair))
        return;
#endif
    if (ship->parentShip == -1) {
        ship->aiType = shipClass[ship->type].inherentAI;
        ship->aiState = kAIStateHiJack;
        ship->aiSubstate = kSubLoJack;
        ship->jumpTimer = -1.0f;
        return;
    }
    if (shipData[ship->parentShip].active == 0 || IsDying(&shipData[ship->parentShip])) {
        ship->parentShip = -1;
        ship->aiType = shipClass[ship->type].inherentAI;
        ship->aiState = kAIStateHiJack;
        ship->aiSubstate = kSubLoJack;
        ship->jumpTimer = -1.0f;
        return;
    }

    if (ship->parentShip == 0) {
#if NOVA_VER > 10001
        if (ship->specialMission == -1)
            ship->govt = -1;
#endif
        if (ship->voiceClass != 0 && ship->voiceClass != 1) {
            ship->voiceClass = Rand(2);
            if (shipClass[ship->type].inherentGovtB != -1 &&
                    govtData[shipClass[ship->type].inherentGovtB].voiceClass != -1)
                ship->voiceClass = govtData[shipClass[ship->type].inherentGovtB].voiceClass;
        }
    }

    if ((ship->parentShip > 0 && shipData[ship->parentShip].aiSubstate == kSubHypJmp) ||
        (ship->parentShip > 0 && shipData[ship->parentShip].aiSubstate == kSubJmpPar) ||
        (ship->parentShip > 0 && shipData[ship->parentShip].aiState == kAIStateHypOut &&
             shipData[ship->parentShip].aiSubstate == kSubKillSpd) ||
        shipData[ship->parentShip].jumpTimer > 0.0f) {
        ship->targetStellar = shipData[ship->parentShip].targetStellar;
        ship->targetShip = -1;
        if (ship->parentShip != 0 && ShipIsInertialess(ship)) {
            ship->parentShip = -1;
            ship->aiType = shipClass[ship->type].inherentAI;
            ship->aiState = kAIStateHypOut;
            ship->aiSubstate = kSubHypJmp;
            ship->jumpTimer = 0.0f;
            return;
        }
        ship->aiState = kAIStateHypPr;
    }

    if (ship->targetShip != -1 &&
            (shipData[ship->targetShip].active == 0 ||
             (IsDisabled(&shipData[ship->targetShip]) != 0 && ship->escortOrder != kOrderAttack)))
        ship->targetShip = -1;

    if (ship->parentShip == 0) {
        ship->escortOrder = playerEscortOrders[shipClass[ship->type].escortType];
        if (ship->escortOrder == -1)
            ship->escortOrder = kOrderFormation;
        if (ship->escortOrder == kOrderRegroup) {
            if (ship->aiType == kAITypeFighter) {
                if (ship->escortMayAttack == 0)
                    ship->escortOrder = kOrderFormation;
            } else {
                ship->escortOrder = kOrderFormation;
            }
        }
    } else if (ship->parentShip != -1 && shipData[ship->parentShip].parentShip == 0) {
        if (shipData[ship->parentShip].escortOrder == kOrderAttack
                || shipData[ship->parentShip].escortOrder == kOrderDefend) {
            if (shipData[ship->parentShip].aiState == kAIStateFlyPr)
                ship->escortOrder = kOrderRegroup;
            else
#if NOVA_VER <= 10000
                ship->escortOrder = kOrderDefend;
#else
                ship->escortOrder = shipData[ship->parentShip].escortOrder;
#endif
        } else {
            ship->escortOrder = kOrderRegroup;
        }
    }

    if ((ship->escortOrder == kOrderAttack ||
         ship->escortOrder == kOrderDefend) &&
            (shipClass[ship->type].flags2 & kShipAmmoAware) != 0) {
        ammo = AIShipIsOutOfAmmo(ship);
        if (ammo != 0) {
            if (ship->aiType == kAITypeFighter)
                ship->escortOrder = kOrderRegroup;
            else if (ammo == 2)
                ship->escortOrder = kOrderFormation;
        }
    }

    if (ship->aiState == kAIStateHypPr) {
        ship->targetShip = -1;
        if (ship->parentShip != 0 && ShipIsInertialess(ship)) {
            ship->parentShip = -1;
            ship->aiType = shipClass[ship->type].inherentAI;
            ship->aiState = kAIStateHypOut;
            ship->aiSubstate = kSubHypJmp;
            ship->jumpTimer = 0.0f;
            return;
        }
    } else if (ship->escortOrder == kOrderDefend) {
        ship->jumpTimer = -1.0f;
        ship->aiTimer = -1.0f;
        if (ship->targetShip != -1) {
            if (XYFloatSquaredDist(&shipData[ship->targetShip].pos, &shipData[ship->parentShip].pos)
                    <= kEscortRangeSq)
                ship->aiState = kAIStateFightSh;
            else
                ship->targetShip = -1;
        }
        if (ship->targetShip == -1) {
            ship->targetShip = FindNearestThreatToParent(ship, kDefendRange);
            if (ship->parentShip == 0 && ship->targetShip != -1 && pendingVoiceMsg == -1 &&
                    voiceSnd == 0 &&
                    shipClass[ship->type].escortType <= kEscortMediumShip &&
                    (shipClass[ship->type].flags2 & kShipNoFighterVoice) == 0 &&
                    Rand(3) == 0)
                SpeakVoiceMessage(kVoiceTargeting, shipClass[ship->type].inherentGovtB, ship->voiceClass);
        }
        if (ship->targetShip == -1) {
            ship->aiState = kAIStateFlyPr;
            ship->targetStellar = ship->parentShip;
        } else {
            ship->aiState = kAIStateFightSh;
        }
    } else if (ship->escortOrder == kOrderAttack) {
        ship->jumpTimer = -1.0f;
        ship->aiTimer = -1.0f;
        if (ship->targetShip == -1) {
            ship->targetShip = FindNearestThreatToParent(ship, -1);
            ship->targetStellar = -1;
            if (ship->targetShip != -1) {
                ship->aiState = kAIStateFightSh;
            } else {
                ship->aiState = kAIStateFlyPr;
                ship->targetStellar = ship->parentShip;
            }
            if (ship->parentShip == 0 && ship->targetShip != -1 && pendingVoiceMsg == -1 &&
                    voiceSnd == 0 &&
                    shipClass[ship->type].escortType <= kEscortMediumShip &&
                    (shipClass[ship->type].flags2 & kShipNoFighterVoice) == 0 &&
                    Rand(3) == 0)
                SpeakVoiceMessage(kVoiceTargeting, shipClass[ship->type].inherentGovtB, ship->voiceClass);
        }
        if (ship->targetShip == -1) {
            ship->aiState = kAIStateFlyPr;
            ship->targetStellar = ship->parentShip;
        } else {
            ship->aiState = kAIStateFightSh;
        }
    } else if (ship->escortOrder == kOrderHold) {
        ship->targetShip = -1;
        ship->targetStellar = -1;
        ship->aiState = kAIStateWait;
        AIFireTurret(ship);
    } else if (ship->aiType == kAITypeFighter && ship->escortOrder == kOrderRegroup) {
        ship->aiState = kAIStateGoHome;
        ship->targetShip = -1;
        ship->targetStellar = ship->parentShip;
    } else {
        ship->jumpTimer = -1.0f;
        ship->aiTimer = -1.0f;
        if (ship->targetShip != -1 && !AIInGunRange(ship, &shipData[ship->targetShip], -1))
            ship->targetShip = -1;
        if (ship->targetShip == -1)
            AIFightThreatToParent(ship);
        ship->aiState = kAIStateFlyPr;
        ship->targetStellar = ship->parentShip;
        if (ship->targetShip == ship->parentShip)
            ship->targetShip = -1;
#if NOVA_VER <= 10000
        if (ship->targetShip != -1) {
#else
        if (ship->targetShip != -1 && ship->parentShip != 0) {
#endif
            AIFireGun(ship, 0);
            AIFireTurret(ship);
        }
    }
}

/* BUG: where an int has 16 bits, in the 68k program, the first is -8960 and the second 20736 */
#if NOVA_VER <= 10000
#define kMaxTargetRangeSq  (6000 * 1200) /* the product is the exe's, the factors are a guess */
#else
#define kMaxTargetRangeSq  (6000 * 6000)
#endif

/* a ship that a stellar has launched */
// FUNCTION: EVNOVA 0x00405120
// MAC: _DefenseShipAI i386 0x0007f7ed ppc 0x00089384
void DefenseShipAI(ShipObj *ship)
{
    float distSq;
    short i;
#if NOVA_VER > 10006
    short pass;
#endif
    short bestIndex;
    Boolean playerInRange; /* written only */
    int32_t bestDistSq;

    if (IsDying(ship))
        return;
#if NOVA_VER > 10000
    if (ship->aiState == kAIStateCountWait)
        return;
#endif

    playerInRange = 0;
    bestIndex = -1;
    bestDistSq = -1;
#if NOVA_VER > 10006
    for (pass = 0; pass < 2; pass++) { /* within the range, then anywhere */
#endif
        for (i = 0; i < kMaxShips; i++) {
            if (!shipData[i].active)
                continue;
            if (i != 0 && shipData[i].parentShip != 0)
                continue;
#if NOVA_VER > 10000
            if (!ShipVisibleToShip(&shipData[i], ship))
                continue;
#endif
            distSq = FloatAbs(XYFloatSquaredDist(&ship->pos, &shipData[i].pos));
#if NOVA_VER <= 10006
            if (distSq <= kMaxTargetRangeSq) {
#else
            if (distSq <= kMaxTargetRangeSq || pass == 1) {
#endif
                if (i == 0)
                    playerInRange = 1;
                if (distSq < bestDistSq || bestDistSq == -1) {
                    bestDistSq = distSq;
                    bestIndex = i;
                }
            }
        }
#if NOVA_VER > 10006
        if (pass == 0 && bestIndex != -1)
            break;
    }
#endif

    ship->aiTimer = 0.0f;
    ship->targetStellar = -1;
#if NOVA_VER <= 10000
    ship->aiState = kAIStateFightSh;
    if (ship->targetShip == -1)
        ship->targetShip = 0;
    else if (ship->targetShip != -1 && ship->targetShip != 0
            && shipData[ship->targetShip].parentShip != 0)
        ship->targetShip = 0;
#else
#if NOVA_VER > 10006
    if (ship->targetShip != -1) {
        /* BUG: i is the finished scan's counter, not targetShip */
        if (!ShipVisibleToShip(&shipData[i], ship))
            ship->targetShip = -1;
    }
#endif
    if (ship->targetShip == -1) {
        if (bestIndex != -1) {
            ship->targetShip = bestIndex;
            ship->aiState = kAIStateFightSh;
        } else {
            ship->targetStellar = ship->defenseStellar;
            ship->aiState = kAIStateGoStel;
        }
    }

    if (ship->targetShip != -1 && ship->targetShip != 0
            && shipData[ship->targetShip].parentShip != 0) {
        if (bestIndex != -1) {
            ship->targetShip = bestIndex;
        } else {
            ship->targetShip = -1;
            ship->aiState = kAIStateHiJack;
            ship->aiSubstate = kSubLoJack;
        }
    }
#endif
}

/* goes for the enemy's stellars, if it has a weapon against them; otherwise a warship */
// FUNCTION: EVNOVA 0x004053c0
// MAC: _DeathStarAI i386 0x0008c125 ppc 0x00097b30
void DeathStarAI(ShipObj *ship)
{
    short i;
    short bestStellar;
    short foundWeapon;
    short stellar;

    if (IsDisabled(ship) || IsDying(ship))
        return;
#if NOVA_VER > 10000
    if (ship->aiState == kAIStateCountWait)
        return;
#endif

    bestStellar = -1;
    for (i = 0; i < kNavSlots; i++) {
        stellar = systemData[ship->curSystem].navDefault[i];
        if (stellar == -1)
            continue;
        if (StellarIsDestroyed(&stellarData[stellar]))
            continue;
        if (stellarData[stellar].strength <= 0)
            continue;
        if (!GovtEnemies(ship->govt, stellarData[stellar].govt))
            continue;
        bestStellar = ship->targetStellar = stellar;
        break;
    }

    foundWeapon = -1;
    for (i = 0; i < kMaxWeapTypes; i++) {
        if (weaponStats[i].flags2 & kWeapPlanetType) {
            if (shipClass[ship->type].weapCount[i] <= 0)
                continue;
            if (!WeaponHasAmmo(ship, i))
                continue;
            if (weaponStats[i].guidance == kGuidanceBeam)
                continue;
            if (weaponStats[i].guidance == kGuidanceTurretBeam)
                continue;
            if (weaponStats[i].guidance > kGuidanceFrontQuad)
                continue;
            foundWeapon = i;
            break;
        }
    }

    if (bestStellar != -1 && foundWeapon != -1) {
        /* BUG: targetShip is read as a ship's slot, not as a stellar */
        ship->targetShip = ship->targetStellar = bestStellar;
        ship->aiState = kAIStateDestStel;
    } else {
        if (ship->aiState == kAIStateDestStel) {
            ship->targetShip = -1;
            ship->targetStellar = -1;
            ship->aiState = kAIStateHiJack;
            ship->aiSubstate = kSubLoJack;
        }

        WarshipAI(ship);
    }
}

/* carries out aiState: chooses the aiSubstate */
// FUNCTION: EVNOVA 0x00405590
// MAC: _HighLevelAIHandler i386 0x0008d453 ppc 0x00098fdc
void HighLevelAIHandler(ShipObj *ship)
{
    short j;
    short best;
    unsigned char msg[256];
    FloatPoint pt;
    char part[256];
    short reach;
    short range;
    short i;
    Boolean farOut;
    short dy;
    float dist;
    float rangeSq;

#if NOVA_VER > 10000
    if (ship->aiState == kAIStateCountWait) {
        if (ship->aiTimer > 0.0f) {
            ship->fireQueued = 0;
            ship->targetShip = -1;
            ship->targetStellar = -1;
            ship->aiSubstate = kSubKillSpd;
        } else {
            ship->aiState = kAIStateHiJack;
            ship->aiSubstate = kSubLoJack;
        }
    }
#endif

    if (ship->aiTimer > 0.0f && ship->aiState != kAIStateFlyPr
            && ship->aiState != kAIStateUnPlunder)
        return;

    if (ship->targetShip != -1 && shipData[ship->targetShip].active == 0)
        ship->targetShip = -1;

    if (ship->aiState != kAIStateHypPr && ship->aiState != kAIStateHypOut
            && ship->aiState != kAIStateDefRet)
        ship->jumpTimer = 0.0f;

    if (ship->jumpTimer > 0.0f) {
        if (ship->parentShip == 0)
            ship->aiState = kAIStateHypPr;
        else if (ship->targetShip != -1)
            ship->aiState = kAIStateDefRet;
        else
            ship->aiState = kAIStateHypOut;
    }

    if (ship->aiType == kAITypeFighter && ship->aiState == kAIStateHypPr && !AIShipHasFuelForJump(ship)) {
        ship->aiState = kAIStateGoHome;
        ship->targetShip = -1;
        ship->targetStellar = ship->parentShip;
    }

    if (ship->specialMission != -1 && ship->aiState != kAIStateHypPr
            && !(ship->aiState == kAIStateJumpIn || ship->aiState == kAIStateEmerge)
            && currentMissions[ship->specialMission].specialShipBehavior == kShipBehavAttackPlayer) {
        if (!IsDisabled(shipData) || AIHasDestroyingWeapons(ship)) {
#if NOVA_VER > 10004
            if (ShipVisibleToShip(shipData, ship))
#endif
                AIMakeShipAttackPlayer(ship);
        } else
            AIMakeShipLeave(ship);
    }

    if (ship->targetShip != -1
#if NOVA_VER <= 10001
            && ship->aiState == kAIStateFightSh) {
#else
            && (ship->aiState == kAIStateFightSh || ship->aiState == kAIStatePlunder)) {
#endif
        if (!ShipVisibleToShip(&shipData[ship->targetShip], ship)) {
            if (ship->aiType <= kAITypeBraveTrader) {
                if (AIShipHasFuelForJump(ship))
                    AIMakeShipLeave(ship);
                else
                    ship->aiState = kAIStateWait;
            } else {
                ship->aiSubstate = kSubKillSpd;
                ship->jumpTimer = 0.0f;
                ship->targetStellar = -1;
                if (ship->searchTimer < 0.0f) {
                    ship->searchTimer = Rand(100) + 100;
                } else {
                    ship->searchTimer -= gSpeedMult;
                    if (ship->searchTimer <= 0.0f) {
                        ship->targetShip = -1;
                        ship->aiState = kAIStateHiJack;
                        ship->aiSubstate = kSubLoJack;
                        ship->searchTimer = -1.0f;
                    }
                }
                return;
            }
        } else {
            ship->searchTimer = -1.0f;
        }
    }

    if (ship->aiState == kAIStateGoStel && ship->targetStellar != -1) {
        if ((stellarData[ship->targetStellar].flags2 & kSpobGateOrWormhole) != 0) {
            ship->aiState = kAIStateGoHGate;
        } else {
            ship->jumpTimer = 0.0f;
            pt.x = (short)(stellarData[ship->targetStellar].pos.h - ship->pos.x);
            pt.y = (short)(stellarData[ship->targetStellar].pos.v - ship->pos.y);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
            range = ((9.0f - (ShipTurnRate(ship) < 8.0f ? ShipTurnRate(ship) : 8.0f)) * 8.0f + 32.0f);
#else
            range = ((9.0 - (ShipTurnRate(ship) < 8.0 ? ShipTurnRate(ship) : 8.0)) * 8.0 + 32.0);
#endif
            if (FloatAbs(pt.x) > range || FloatAbs(pt.y) > range) {
                ship->aiSubstate = kSubFlyStel;
            } else {
                if ((shipClass[ship->type].shanFlags & kShanFoldingParts) != 0 && ship->foldSet > 0)
                    ship->foldDir = -1;
                if (FloatAbs(ship->vel.x) >= kStandStill || FloatAbs(ship->vel.y) >= kStandStill) {
                    ship->aiSubstate = kSubKillSpd;
                    ship->vel.x *= 0.98;
                    ship->vel.y *= 0.98;
                    ship->inertialessSpeed *= 0.98;
                } else {
                    ship->vel.x = ship->vel.y = 0.0f;
                    ship->inertialessSpeed = 0.0f;
                    ship->lastStellar = ship->targetStellar;
                    ship->aiSubstate = kSubLoJack;
                    ship->aiState = kAIStateHiJack;
                    if ((shipClass[ship->type].flags3 & kShipScoopsDebris) != 0)
                        ship->aiTimer = Rand(75) + 100;
                    else
                        ship->aiTimer = Rand(200) + 300;
                }
            }
        }
    }

    if (ship->aiState == kAIStateGoHGate && ship->targetStellar >= 0
            && ship->targetStellar < kMaxStellars) {
        ship->jumpTimer = 0.0f;
        pt.x = (short)(stellarData[ship->targetStellar].pos.h - ship->pos.x);
        pt.y = (short)(stellarData[ship->targetStellar].pos.v - ship->pos.y);
        i = GetStellarSpriteXSize(ship->targetStellar) / 4;
        if (FloatAbs(pt.x) > i || FloatAbs(pt.y) > i) {
            ship->aiSubstate = kSubFlyStel;
            ship->aiTimer = -1.0f;
        } else {
            ship->vel.x = 0.0f;
            ship->vel.y = 0.0f;
            ship->aiSubstate = kSubEnterHG;
            if (ship->aiTimer < 0.0f || ship->aiTimer > 16.0f)
                ship->aiTimer = 16.0f;
            for (j = 1; j < kMaxShips; j++) {
                if (j != ship->index && shipData[j].active != 0
                        && ship->index == shipData[j].parentShip) {
                    shipData[j].parentShip = -1;
                    shipData[j].aiType = ship->aiType;
                    if (shipData[j].aiType > kAITypeWarship)
                        shipData[j].aiType = kAITypeWarship;
                    shipData[j].defenseStellar = -1;
                    shipData[j].grudge = -1;
                    shipData[j].targetShip = -1;
                    shipData[j].targetStellar = ship->targetStellar;
                    shipData[j].aiState = kAIStateGoHGate;
                    shipData[j].aiSubstate = kSubLoJack;
                }
            }
        }
    }

    if (ship->aiState == kAIStateEmerge) {
        ship->aiSubstate = kSubLoJack;
        ship->targetShip = -1;
        if (ship->aiTimer <= 0.0f) {
            ship->aiTimer = -1.0f;
            ship->aiState = kAIStateJumpIn;
            ship->targetStellar = -1;
        }
    }

    if (ship->aiState == kAIStateHypOut) {
        farOut = 1;
        pt.x = pt.y = 0.0f;
        if (FloatAbs(XYFloatSquaredDist(&pt, &ship->pos)) <= kNoJumpRadiusSq)
            farOut = 0;
        if (farOut) {
            if (!ShipCanExpiditeJumps(ship)
                    && (FloatAbs(ship->vel.x) >= kStandStill || FloatAbs(ship->vel.y) >= kStandStill))
                ship->aiSubstate = kSubKillSpd;
            else
                ship->aiSubstate = kSubHypJmp;
        } else {
            ship->aiSubstate = kSubFlyHypD;
        }
    }

    if (ship->aiState == kAIStateHypPr) {
        if (ship->parentShip != -1) {
            if (ship->parentShip == 0) {
                if (shipData->jumpTimer > 0.0f) {
                    ship->targetStellar = shipData[ship->parentShip].targetStellar;
                    ship->targetShip = -1;
                    ship->aiSubstate = kSubJmpPar;
                } else {
                    ship->targetShip = -1;
                    ship->targetStellar = -1;
                    ship->aiState = kAIStateHiJack;
                    ship->aiSubstate = kSubLoJack;
                }
            } else {
#if !TARGET_OS_MAC && NOVA_VER <= 10006
                if (shipData[ship->parentShip].aiState == kAIStateHypOut
#else
                /* BUG: assigns the parent's state where it means to test it */
                if ((shipData[ship->parentShip].aiState = kAIStateHypOut) != 0
#endif
                        && (shipData[ship->parentShip].aiSubstate == kSubKillSpd
                            || shipData[ship->parentShip].aiSubstate == kSubHypJmp)) {
                    ship->targetStellar = shipData[ship->parentShip].targetStellar;
                    ship->targetShip = -1;
                    ship->aiSubstate = kSubJmpPar;
                } else {
                    ship->targetShip = -1;
                    ship->targetStellar = -1;
                    ship->aiState = kAIStateHiJack;
                    ship->aiSubstate = kSubLoJack;
                }
            }
        } else {
            ship->targetShip = -1;
            ship->targetStellar = -1;
            ship->aiState = kAIStateHypOut;
            ship->aiSubstate = kSubHypJmp;
        }
    }

    if (ship->aiState == kAIStateDefRet) {
        if (ship->jumpTimer > 0.0f) {
            farOut = 1;
            pt.x = pt.y = 0.0f;
            if (FloatAbs(XYFloatSquaredDist(&pt, &ship->pos)) <= kNoJumpRadiusSq)
                farOut = 0;
            if (farOut) {
                ship->aiSubstate = kSubHypJmp;
            } else {
                ship->jumpTimer = 0.0f;
                ship->aiSubstate = kSubFlyHypD;
            }
        } else if (ship->targetShip != -1) {
            i = abs((short)(ship->pos.x - shipData[ship->targetShip].pos.x));
            dy = abs((short)(ship->pos.y - shipData[ship->targetShip].pos.y));
            if (i <= 250 && dy <= 250 && ship->aiSubstate != kSubHypJmp) {
                if (ship->jumpTimer <= 0.0f) {
                    ship->aiSubstate = kSubRunAwy;
                    if (ship->govt != -1 && ship->parentShip != 0
                            && GovtAllies(ship->govt, shipData[ship->targetShip].govt)
                            && shipData[ship->targetShip].parentShip != 0) {
                        ship->aiState = kAIStateHiJack;
                        ship->aiSubstate = kSubLoJack;
                        ship->targetShip = -1;
                        return;
                    }
                }
                AICallForReinforcements(ship, 0);
            } else {
                farOut = 1;
                pt.x = pt.y = 0.0f;
                if (FloatAbs(XYFloatSquaredDist(&pt, &ship->pos)) <= kNoJumpRadiusSq)
                    farOut = 0;
                if (farOut && AIShipHasFuelForJump(ship)) {
                    if (!ShipCanExpiditeJumps(ship)
                            && (FloatAbs(ship->vel.x) >= kStandStill || FloatAbs(ship->vel.y) >= kStandStill))
                        ship->aiSubstate = kSubKillSpd;
                    else
                        ship->aiSubstate = kSubHypJmp;
                } else {
                    ship->aiSubstate = kSubFlyHypD;
                }
            }
        } else {
            ship->aiState = kAIStateHiJack;
            ship->aiSubstate = kSubLoJack;
            ship->grudge = 0;
        }
    }

    if (ship->aiState == kAIStateFightSh) {
        ship->jumpTimer = 0.0f;
        if (ship->targetShip != -1 && ship->aiTimer <= 0.0f) {
            if (ship->govt != -1 && ship->parentShip != 0
                    && GovtAllies(ship->govt, shipData[ship->targetShip].govt)
                    && shipData[ship->targetShip].parentShip != 0) {
                ship->aiState = kAIStateHiJack;
                ship->aiSubstate = kSubLoJack;
                return;
            }
            if (ship->parentShip != -1) {
                if (ship->targetShip == ship->parentShip) {
                    ship->aiState = kAIStateHiJack;
                    ship->aiSubstate = kSubLoJack;
                    ship->targetShip = -1;
                    return;
                }
                if (ship->parentShip == shipData[ship->targetShip].parentShip) {
                    ship->aiState = kAIStateHiJack;
                    ship->aiSubstate = kSubLoJack;
                    ship->targetShip = -1;
                    return;
                }
                if (shipData[ship->targetShip].parentShip != -1
                        && shipData[shipData[ship->targetShip].parentShip].parentShip != -1) {
                    if (shipData[ship->targetShip].parentShip
                            == shipData[shipData[ship->targetShip].parentShip].parentShip) {
                        ship->aiState = kAIStateHiJack;
                        ship->aiSubstate = kSubLoJack;
                        ship->targetShip = -1;
                        return;
                    }
                    if (shipData[ship->parentShip].parentShip != -1
                            && shipData[shipData[ship->parentShip].parentShip].parentShip
                               == shipData[shipData[ship->targetShip].parentShip].parentShip) {
                        ship->aiState = kAIStateHiJack;
                        ship->aiSubstate = kSubLoJack;
                        ship->targetShip = -1;
                        return;
                    }
                }
            }
            if (ship->parentShip == ship->targetShip && ship->defenseStellar == -1) {
                ship->grudge = 0;
                ship->targetShip = -1;
                ship->aiState = kAIStateHiJack;
            }
            if (shipData[ship->targetShip].active != 0 && !IsDying(&shipData[ship->targetShip])) {
                if (OutsideSquare(ship->pos, shipData[ship->targetShip].pos, kCloseRangeF)) {
                    if ((shipClass[ship->type].flags2 & kShipStandoff) != 0) {
                        i = ShipMaxWeaponRange(ship) * 0.85;
                        if (IsDisabled(&shipData[ship->targetShip]))
                            i *= 0.5;
                        if (OutsideSquare(ship->pos, shipData[ship->targetShip].pos, i))
                            ship->aiSubstate = kSubMissile;
                        else if (OutsideSquare(ship->pos, shipData[ship->targetShip].pos, kCloseRangeF))
                            ship->aiSubstate = kSubWaitTarg;
                        else
                            ship->aiSubstate = kSubRunAwy;
                    } else if (AIEvalHopelessChase(ship)) {
                        if (ship->aiType >= kAITypeWarship)
                            ship->aiSubstate = kSubWaitTarg;
                        else {
                            ship->aiState = kAIStateDefRet;
                            ship->aiSubstate = kSubRunAwy;
                        }
                    } else if (!AIDoSwarming(ship) && ship->aiSubstate != kSubAfterBurn) {
                        ship->aiSubstate = kSubMissile;
                    }
                } else if ((shipClass[ship->type].flags2 & kShipStandoff) != 0) {
                    ship->aiSubstate = kSubRunAwy;
                } else if (ship->aiSubstate != kSubVeerOff) {
                    ship->aiSubstate = kSubTF;
                }
                if (!IsDisabled(ship)) {
                    AILaunchFighter(ship);
                    AICallForReinforcements(ship, 0);
                }
            } else {
                ship->targetShip = -1;
                ship->grudge = 0;
                ship->aiState = kAIStateHiJack;
            }
        } else {
            ship->aiState = kAIStateHiJack;
        }
    }

    if (ship->aiState == kAIStatePlunder) {
        ship->jumpTimer = 0.0f;
        if (ship->targetShip != -1 && ship->aiTimer <= 0.0f) {
            if (ship->parentShip != -1) {
                if (ship->targetShip == ship->parentShip) {
                    ship->aiState = kAIStateHiJack;
                    ship->aiSubstate = kSubLoJack;
                    ship->targetShip = -1;
                    return;
                }
                if (ship->parentShip == shipData[ship->targetShip].parentShip) {
                    ship->aiState = kAIStateHiJack;
                    ship->aiSubstate = kSubLoJack;
                    ship->targetShip = -1;
                    return;
                }
                if (shipData[ship->targetShip].parentShip != -1
                        && shipData[shipData[ship->targetShip].parentShip].parentShip != -1) {
                    if (shipData[ship->targetShip].parentShip
                            == shipData[shipData[ship->targetShip].parentShip].parentShip) {
                        ship->aiState = kAIStateHiJack;
                        ship->aiSubstate = kSubLoJack;
                        ship->targetShip = -1;
                        return;
                    }
                    if (shipData[ship->parentShip].parentShip != -1
                            && shipData[shipData[ship->parentShip].parentShip].parentShip
                               == shipData[shipData[ship->targetShip].parentShip].parentShip) {
                        ship->aiState = kAIStateHiJack;
                        ship->aiSubstate = kSubLoJack;
                        ship->targetShip = -1;
                        return;
                    }
                }
            }
            if (ship->parentShip == ship->targetShip && ship->defenseStellar == -1) {
                ship->grudge = 0;
                ship->targetShip = -1;
                ship->aiState = kAIStateHiJack;
            }
            if (shipData[ship->targetShip].active != 0) {
                if (IsDisabled(&shipData[ship->targetShip])) {
                    if (shipData[ship->targetShip].boarded != 0 && ship->aiTimer <= 0.0f) {
                        ship->aiState = kAIStateHiJack;
                        ship->aiSubstate = kSubLoJack;
                        ship->targetShip = -1;
                        ship->targetStellar = -1;
                    } else {
                        ship->targetStellar = ship->targetShip;
                        reach = (10.0f - shipClass[ship->type].turnRate) * 30.0f;
                        if (ShipIsInertialess(ship))
                            reach *= 4;
                        if (WithinSquare(ship->pos, shipData[ship->targetShip].pos, reach)) {
                            ship->aiSubstate = kSubBoard;
                        } else if (WithinSquare(ship->pos, shipData[ship->targetShip].pos, reach * 2)) {
                            ship->aiSubstate = kSubChasSlw;
                        } else {
                            ship->aiSubstate = kSubChase;
                        }
                    }
                } else {
                    ship->targetStellar = -1;
                    if (OutsideSquare(ship->pos, shipData[ship->targetShip].pos, kCloseRangeF)) {
                        if (AIEvalHopelessChase(ship)) {
                            if (ship->aiType >= kAITypeWarship)
                                ship->aiSubstate = kSubWaitTarg;
                            else {
                                ship->aiState = kAIStateDefRet;
                                ship->aiSubstate = kSubRunAwy;
                            }
                        } else if (ship->aiSubstate != kSubAfterBurn) {
                            ship->aiSubstate = kSubMissile;
                        }
                    } else if (ship->aiSubstate != kSubVeerOff
                            && ship->aiSubstate != kSubAfterBurn) {
                        ship->aiSubstate = kSubTF;
                    }
                }
            } else {
                ship->targetShip = -1;
                ship->targetStellar = -1;
                ship->grudge = 0;
                ship->aiState = kAIStateHiJack;
            }
        } else {
            ship->aiState = kAIStateHiJack;
        }
    }

    if (ship->aiState == kAIStateUnPlunder) {
        ship->targetShip = -1;
        ship->targetStellar = -1;
        ship->aiSubstate = kSubLoJack;
#if !TARGET_OS_MAC && NOVA_VER <= 10006
        Accel(ship->heading, gSpeedMult * 0.7f, &ship->pos);
#else
        Accel(ship->heading, gSpeedMult * 0.7, &ship->pos);
#endif
        if (ship->aiTimer <= 0.0f)
            ship->aiState = kAIStateHiJack;
    }

    if (ship->aiState == kAIStateGoHome && ship->parentShip != -1 && ship->defenseStellar == -1) {
        ship->targetStellar = ship->parentShip;
        reach = (10.0f - shipClass[ship->type].turnRate) * 50.0f;
        if (reach < 100)
            reach = 100;
        if (WithinSquare(ship->pos, shipData[ship->parentShip].pos, reach))
            ship->aiSubstate = kSubDock;
        else
            ship->aiSubstate = kSubChasSlw;
        if (!ShipVisibleToShip(&shipData[ship->parentShip], ship))
            ship->aiSubstate = kSubKillSpd;
    }

    if (ship->aiState == kAIStateFlyPr && ship->parentShip != -1 && ship->defenseStellar == -1) {
        ship->targetStellar = ship->parentShip;
        reach = 300;
        if (!ShipVisibleToShip(&shipData[ship->parentShip], ship)) {
            if (WithinSquare(ship->pos, shipData[ship->parentShip].pos, reach))
                ship->aiSubstate = kSubKillSpd;
            else
                ship->aiSubstate = kSubChase;
        } else {
            if (WithinSquare(ship->pos, shipData[ship->parentShip].pos, reach))
                ship->aiSubstate = kSubFormFly;
            else if (WithinSquare(ship->pos, shipData[ship->parentShip].pos, reach * 2))
                ship->aiSubstate = kSubChasSlw;
            else
                ship->aiSubstate = kSubChase;
        }
    }

    if (ship->aiState == kAIStateProtect) {
        ship->jumpTimer = 0.0f;
        ship->targetStellar = 0;
        ship->targetShip = -1;
        reach = (10.0f - shipClass[ship->type].turnRate) * 30.0f;
        if (shipData->jumpTimer > 0.0f) {
            ship->aiState = kAIStateHypPr;
        } else if (!ShipVisibleToShip(shipData, ship)) {
            ship->aiSubstate = kSubKillSpd;
        } else {
            if (WithinSquare(ship->pos, shipData->pos, reach)) {
                ship->aiSubstate = kSubFormFly;
            } else {
                reach = (10.0f - shipClass[ship->type].turnRate) * 60.0f;
                if (WithinSquare(ship->pos, shipData->pos, reach))
                    ship->aiSubstate = kSubChasSlw;
                else
                    ship->aiSubstate = kSubChase;
            }
        }
    }

    if (ship->aiState == kAIStateWait) {
        ship->jumpTimer = 0.0f;
        ship->aiSubstate = kSubKillSpd;
    }

    if (ship->aiState == kAIStateInspect) {
        if (ship->targetShip != -1 && ship->aiTimer <= 0.0f) {
            if (shipData[ship->targetShip].active != 0) {
                if (ship->targetShip == 0)
                    scanActive = 1;
                if (OutsideSquare(ship->pos, shipData[ship->targetShip].pos, 100.0f)) {
                    ship->aiSubstate = kSubChase;
                } else {
                    if (ship->targetShip == 0) {
                        /* unused */
                        pt.x = ship->vel.x - shipData->vel.x;
                        pt.y = ship->vel.y - shipData->vel.y;
                        if (ship->persType == kPersCaptainHector)
                            pt.x = pt.y = 0.0f;
                        if (ship->persType == kPersCaptainHector) {
                            ship->lastInspected = 0;
#if NOVA_VER <= 10002
                            if (totalDaysPlayed > kSharewareGraceDays) {
#else
                            if (totalDaysPlayed * (1 - IS_REGISTERED()) > kSharewareGraceDays) {
#endif
                                ship->aiState = kAIStateFightSh;
                                ship->targetShip = 0;
                                ship->targetStellar = -1;
                                ship->grudge = 1;
                            } else {
                                ST_PlaySound(beepSnd[kBeepMessage], 1, gSoundVolume);
                                GetIndString(msg, kNagStrList, Rand(3) + kHectorReminderFirst);
                                DisplayComm((char *)msg, kCommFramesLong, 0, kCommTextSize, &rgbWhite, 0, 0);
                                AIMakeShipLeave(ship);
                            }
                        } else {
                            ship->targetStellar = -1;
                            ship->targetShip = -1;
                            ship->aiState = kAIStateHiJack;
                            ship->aiSubstate = kSubLoJack;
                            ScanPlayer(ship);
                        }
                    } else {
                        ship->aiState = kAIStateHiJack;
                        ship->targetShip = -1;
                    }
                }
            } else {
                ship->targetShip = -1;
                ship->aiState = kAIStateHiJack;
            }
        } else {
            ship->aiState = kAIStateHiJack;
        }
    }

    if (ship->aiState == kAIStateJumpIn) {
        ship->jumpTimer = kJumpingIn;
        ship->aiSubstate = kSubZoom;
    }

    if (ship->aiState == kAIStateRefuel && ship->targetShip != -1) {
        ship->aiSubstate = kSubChasSlw;
        reach = (10.0f - shipClass[ship->type].turnRate) * 15.0f;
        if (OutsideSquare(ship->pos, shipData[ship->targetShip].pos, reach)) {
            ship->aiSubstate = kSubChasSlw;
        } else {
            if (FloatAbs(ship->vel.x) >= kStandStill || FloatAbs(ship->vel.y) >= kStandStill) {
                ship->aiSubstate = kSubKillSpd;
            } else {
                ship->vel.x = ship->vel.y = 0.0f;
                if (shipData[ship->targetShip].fuel <= kHyperFuelUnit) {
                    shipData[ship->targetShip].fuel += 1.0;
                    if (ship->targetShip == 0)
                        statusRedraw[kRedrawFuel] = 1;
                } else {
                    if (ship->targetShip == 0) {
                        ST_PlaySound(beepSnd[kBeepAttention], 1, gSoundVolume);
                        strncpy((char *)msg, (char *)shipClass[ship->type].name, 62);
                        PtoCstr(msg);
                        strcat((char *)msg, kSpeakerColon);
                        pstrcpy((unsigned char *)part, fuelString[kFuelTransferComplete]);
                        PtoCstr((unsigned char *)part);
                        strcat((char *)msg, part);
                        strcat((char *)msg, ", ");
                        strncpy(part, (char *)shipName, 62);
                        PtoCstr((unsigned char *)part);
                        strcat((char *)msg, part);
                        strcat((char *)msg, ".");
                        CtoPstr((char *)msg);
                        DisplayComm((char *)msg, kCommFrames, 0, kCommTextSize, &rgbWhite, 0, 0);
                        statusRedraw[kRedrawShield] = 1;
                        statusRedraw[kRedrawFuel] = 1;
                    }
                    ship->aiState = kAIStateHiJack;
                    ship->aiSubstate = kSubLoJack;
                    ship->targetShip = -1;
                    ship->targetStellar = -1;
                }
            }
        }
    }

    if (ship->aiState == kAIStateRepair) {
        if (ship->targetShip != -1) {
            if (shipData[ship->targetShip].active == 0 || !IsDisabled(&shipData[ship->targetShip])) {
                ship->aiState = kAIStateHiJack;
                ship->aiSubstate = kSubLoJack;
                ship->targetShip = -1;
                ship->targetStellar = -1;
                return;
            }
            ship->targetStellar = ship->targetShip;
            reach = (10.0f - shipClass[ship->type].turnRate) * 30.0f + 50.0f;
            if (ShipIsInertialess(ship))
                reach *= 4;
            if (WithinSquare(ship->pos, shipData[ship->targetShip].pos, reach))
                ship->aiSubstate = kSubBoard;
            else
                ship->aiSubstate = kSubChasSlw;
        }
    }

    if (ship->aiState == kAIStateAtkAster) {
        reach = (10.0f - shipClass[ship->type].turnRate) * 15.0f;
        if (asteroidData->active == 0) {
            ship->aiSubstate = kSubKillSpd;
        } else {
            if (WithinSquare(ship->pos, asteroidData->pos, reach))
                ship->aiSubstate = kSubKillAst;
            else
                ship->aiSubstate = kSubChaseAst;
        }
    }

    if (ship->aiState == kAIStateDestStel) {
        pt.x = stellarData[ship->targetStellar].pos.h;
        pt.y = stellarData[ship->targetStellar].pos.v;
        best = -1;
        for (j = 0; j < kMaxWeapTypes; j++) {
            if ((weaponStats[j].flags2 & kWeapPlanetType) != 0
                    && shipClass[ship->type].weapCount[j] > 0
                    && WeaponHasAmmo(ship, j)
                    && weaponStats[j].guidance != kGuidanceBeam
                    && weaponStats[j].guidance != kGuidanceTurretBeam
                    && weaponStats[j].guidance <= kGuidanceFrontQuad) {
                best = j;
                break;
            }
        }
        dist = XYFloatSquaredDist(&ship->pos, &pt);
        if (best != -1) {
#if NOVA_VER <= 10004
            rangeSq = weaponStats[best].speed100 * weaponStats[best].lifetime;
#else
            rangeSq = weaponStats[best].totalRange;
#endif
            rangeSq *= rangeSq;
        } else {
            rangeSq = 1.0f;
        }
        if (dist > rangeSq * (0.75 * 0.75)) {
            ship->aiSubstate = kSubFlyStel;
        } else if (dist < rangeSq * (0.25 * 0.25)) {
            ship->aiSubstate = kSubFlyHypD;
        } else {
            if (FloatAbs(ship->vel.x) >= kStandStill || FloatAbs(ship->vel.y) >= kStandStill)
                ship->aiSubstate = kSubKillSpd;
            else
                ship->aiSubstate = kSubAttkStel;
            ship->vel.x *= 0.98;
            ship->vel.y *= 0.98;
            ship->inertialessSpeed *= 0.98;
        }
    }

    if (ship->aiState == kAIStateScoop)
        ship->aiSubstate = kSubScoop;

    if (ship->aiState == kAIStateHiJack)
        ship->aiSubstate = kSubLoJack;
}

/* the first Windows port has these in single precision */
#if !TARGET_OS_MAC && NOVA_VER <= 10006
#define kApproachSpeed          0.25f
#define kVeerOffThrust          1.5f
#define kAfterburnerThrust      2.75f
#define kAfterburnerSpeed       1.8f
#define kSlowChaseSpeed         0.5f
#else
#define kApproachSpeed          0.25
#define kVeerOffThrust          1.5
#define kAfterburnerThrust      2.75
#define kAfterburnerSpeed       1.8
#define kSlowChaseSpeed         0.5
#endif

#define kVeerOffRange           123     /* pixels, on each axis */
#define kAfterburnRange         82

/* carries out aiSubstate: heading, thrust and shots */
// FUNCTION: EVNOVA 0x00408150
// MAC: _LowLevelAIHandler i386 0x000851da ppc 0x000901c4
void LowLevelAIHandler(ShipObj *ship)
{
    FloatPoint pt;
    FloatPoint scaled;
    FloatPoint aim;
    FloatPoint delta;
    FloatPoint anchor;
    unsigned char msg[256];
    short j;
    short found;
    short i;
    short angle;
    short bearing;
    short diff;
    short inner;
    short outer;
    float step;
    short limit;
    short range;
    char part[256];
    int32_t bestDist;
    int32_t dist;
    short leader;
    Boolean disabled;

    ship->thrust = 0.0f;
    ship->fireQueued = 0;
    if (ship->speedLimit >= 0.0)
        ship->speedLimit = ShipMaxSpeed(ship);
    disabled = IsDisabled(ship);
    ship->desiredHeading = ship->heading;

    if (ship->aiSubstate == kSubLoJack)
        AIEscortFireUnprovoked(ship);

    if (ship->aiSubstate == kSubChaseSwarm && !disabled) {
        Boolean lost = 0; /* written only */

        j = ship->swarmLeader;
        if (j > 0) {
            pt.x = shipData[j].pos.x;
            pt.y = shipData[j].pos.y;
            Accel(shipData[j].heading, ShipMaxSpeed(ship) * 15.0f, &pt);
            ship->desiredHeading = CalcInterceptAngle(&ship->pos, &pt);
            if (HeadingError(ship) < ShipTurnRate(ship) + 20.0f)
                ship->thrust = ShipAccelRate(ship);
#if NOVA_VER > 10008
            if (ship->aiState == kAIStateFightSh && ship->targetShip != -1)
                AIFireMissile(ship);
#endif
        } else
            ship->aiSubstate = kSubLoJack;
    }

    if (ship->aiSubstate == kSubKillSpd && !disabled) {
        if (FloatAbs(ship->vel.x) >= kStandStill || FloatAbs(ship->vel.y) >= kStandStill) {
            if (ShipIsInertialess(ship))
                ship->thrust = -ShipAccelRate(ship) * 0.5;
            else {
                pt.x = pt.y = 0.0f;
                scaled.x = ship->vel.x * kVelocityScale;
                scaled.y = ship->vel.y * kVelocityScale;
                ship->desiredHeading = (CalcInterceptAngle(&pt, &scaled) + kHalfCircle) % kFullCircle;
                if (HeadingError(ship) < ShipTurnRate(ship) + 1.0f) {
                    if (FloatAbs(ship->vel.x) >= 1.75 || FloatAbs(ship->vel.y) >= 1.75)
                        ship->thrust = ShipAccelRate(ship);
                    else {
                        ship->thrust = ShipAccelRate(ship) * 0.5;
                        ship->vel.x *= 0.94;
                        ship->vel.y *= 0.94;
                        ship->inertialessSpeed *= 0.94;
                    }
                } else if (ship->aiState == kAIStateRefuel) {
                    ship->vel.x *= 0.94;
                    ship->vel.y *= 0.94;
                    ship->inertialessSpeed *= 0.94;
                }
            }
        } else {
            ship->vel.x *= 0.95;
            ship->vel.y *= 0.95;
            ship->inertialessSpeed *= 0.95;
            ship->aiSubstate = kSubLoJack;
        }
        AIEscortFireUnprovoked(ship);
    }

    if (ship->aiSubstate == kSubFlyStel && ship->targetStellar != -1 && !disabled) {
        pt = XYShortToFloat(stellarData[ship->targetStellar].pos);
        ship->desiredHeading = CalcInterceptAngle(&ship->pos, &pt);
        if (HeadingError(ship) < ShipTurnRate(ship) + 5.0f) {
            range = 500;
            pt.x = ship->pos.x - stellarData[ship->targetStellar].pos.h;
            pt.y = ship->pos.y - stellarData[ship->targetStellar].pos.v;
            if (FloatAbs(pt.x) < range && FloatAbs(pt.y) < range) {
                ship->thrust = ShipAccelRate(ship);
                ship->speedLimit = ShipMaxSpeed(ship) * kApproachSpeed;
            } else {
                ship->thrust = ShipAccelRate(ship);
                ship->speedLimit = 0.0f;
            }
        }
    }

    if (ship->aiSubstate == kSubFlyHypD && !disabled) {
        pt.x = pt.y = 0.0f;
        ship->desiredHeading = CalcInterceptAngle(&pt, &ship->pos);
        if (HeadingError(ship) < ShipTurnRate(ship) + 3.0f) {
            ship->thrust = ShipAccelRate(ship);
            ship->speedLimit = 0.0f;
        }
    }

    if (ship->aiSubstate == kSubHypJmp && !disabled) {
        pt.x = pt.y = 0.0f;
        ship->desiredHeading = CalcInterceptAngle(&pt, &ship->pos);
        if (ship->jumpTimer <= 0.0f) {
            ship->jumpTimer = 1.0f;
            ship->jumpTick = ReadTick();
        }
        if (ship->jumpTimer > 1.0f && ship->jumpTick > ReadTick())
            ship->jumpTick = ReadTick();
        ship->jumpTimer += gSpeedMult;
        if (ReadTick() - ship->jumpTick >= WarpSoundDuration() / shipClass[ship->type].mobilityFactor) {
            if (ship->specialMission != -1 &&
                    currentMissions[ship->specialMission].specialShipSyst != kSystemWithPlayer &&
                    currentMissions[ship->specialMission].specialShipGoal == kMissionGoalChaseOff) {
                currentMissions[ship->specialMission].specialShipsJumpedOut++;
                if (currentMissions[ship->specialMission].specialShipCount > 0)
                    currentMissions[ship->specialMission].specialShipCount--;
            }
            ship->jumpTimer = 0.0f;
            ship->active = 0;
            ship->curSystem = -1;
        }
    }

    if (ship->aiSubstate == kSubJmpPar && !disabled) {
        ship->desiredHeading = shipData[ship->parentShip].heading;
        if (shipData[ship->parentShip].jumpTimer <= 1.0f) {
            ship->vel = shipData[ship->parentShip].vel;
            AIMaintainFormation(ship, 0);
            ship->engineGlow = shipData[ship->parentShip].engineGlow;
        } else {
            if (ship->jumpTimer > 1.0f && ship->jumpTick > ReadTick())
                ship->jumpTick = ReadTick();
            if (ship->jumpTimer > 30.0f && ship->parentShip != 0) {
                ship->desiredHeading = shipData[ship->parentShip].desiredHeading;
                ship->parentShip = -1;
                ship->aiType = shipClass[ship->type].inherentAI;
                ship->aiState = kAIStateHypOut;
                ship->aiSubstate = kSubHypJmp;
            }
            if (abs(AngularDifference(
                    shipData[ship->parentShip].heading,
                    shipData[ship->parentShip].desiredHeading)) > 10) {
                if (abs(AngularDifference(
                        shipData[ship->parentShip].heading,
                        shipData[ship->parentShip].desiredHeading)) >
                        ShipTurnRate(ship)) {
                    ship->desiredHeading = shipData[ship->parentShip].desiredHeading;
                    ship->jumpTimer = -1.0f;
                } else
                    ship->aiTimer = 180.0f;
            } else {
                ship->targetStellar = shipData[ship->parentShip].targetStellar;
                if (ship->jumpTimer == 0.0f) {
                    ship->jumpTimer = 1.0f;
                    ship->jumpTick = ReadTick();
                }
                ship->vel.x *= 0.95;
                ship->vel.y *= 0.95;
                ship->thrust = 0.0f;
                ship->speedLimit = -1.0f;
                ship->jumpTimer += 1.0f;
            }
        }
    }

    if (ship->aiSubstate == kSubRunAwy && ship->targetShip != -1 && !disabled) {
        leader = ship->swarmLeader;
        if (leader > 0) {
            AIMaintainFormation(ship, 0);
            ship->engineGlow = shipData[leader].engineGlow;
        }
        ship->desiredHeading = CalcInterceptAngle(&shipData[ship->targetShip].pos, &ship->pos);
        if (HeadingError(ship) < ShipTurnRate(ship) + 20.0f) {
            ship->thrust = ShipAccelRate(ship);
            ship->speedLimit = 0.0f;
        }
        if (ship->aiState == kAIStateDefRet || ship->aiState == kAIStateFightSh)
            AIFireTurret(ship);
        if (ship->hasAfterburner != 0 &&
                (FloatAbs(ship->pos.x - shipData[ship->targetShip].pos.x) < kCloseRangeF ||
                 FloatAbs(ship->pos.y - shipData[ship->targetShip].pos.y) < kCloseRangeF))
            ship->aiSubstate = kSubAfterBurn;
    }

    if (ship->aiSubstate == kSubTF && ship->targetShip != -1 && !disabled) {
        if (ship->selectedWeapon != -1) {
            if (weaponStats[ship->selectedWeapon].guidance == kGuidanceUnguided ||
                    weaponStats[ship->selectedWeapon].guidance == kGuidanceRocket)
                ship->desiredHeading = CalcLeadAngle(
                    ship, &shipData[ship->targetShip], ship->selectedWeapon,
                    &ship->pos);
            else
                ship->desiredHeading = CalcInterceptAngle(&ship->pos, &shipData[ship->targetShip].pos);
        } else {
            if (ship->aimWeapon != -1)
                ship->desiredHeading = CalcLeadAngle(
                    ship, &shipData[ship->targetShip], ship->aimWeapon,
                    &ship->pos);
            else
                ship->desiredHeading = CalcInterceptAngle(&ship->pos, &shipData[ship->targetShip].pos);
        }
        AIFireTurret(ship);
        if (HeadingError(ship) < ShipTurnRate(ship) + 15.0f) {
            ship->thrust = ShipAccelRate(ship);
            ship->speedLimit = 0.0f;
        }
        if (HeadingError(ship) < ShipTurnRate(ship) * 3.0f) {
            AIFireGun(ship, 0);
            if (ShipIsInertialess(ship) &&
                    FloatAbs(ship->pos.x - shipData[ship->targetShip].pos.x) < 100.0f &&
                    FloatAbs(ship->pos.y - shipData[ship->targetShip].pos.y) < 100.0f &&
                    ship->inertialessSpeed > shipData[ship->targetShip].inertialessSpeed)
                ship->speedLimit = shipData[ship->targetShip].inertialessSpeed;
        }
        if (FloatAbs(ship->pos.x - shipData[ship->targetShip].pos.x) < kCloseRangeF ||
                FloatAbs(ship->pos.y - shipData[ship->targetShip].pos.y) < kCloseRangeF ||
                !ShipIsInertialess(ship)) {
            if ((ship->targetShip != 0 && Rand(2) == 0) || AIPerformsComplexManeuvers(ship)) {
                i = kVeerOffRange;
                if (shipClass[ship->type].inherentAI >= kAITypeWarship &&
                        shipClass[ship->type].mass < kLargeShipMass &&
                        abs(ship->pos.x - shipData[ship->targetShip].pos.x) < i &&
                        abs(ship->pos.y - shipData[ship->targetShip].pos.y) < i &&
                        (ship->index > ship->targetShip ||
                         (ship->index < ship->targetShip &&
                          shipClass[ship->type].mass <
                            shipClass[shipData[ship->targetShip].type].mass))) {
                    angle = CalcInterceptAngle(&ship->pos, &shipData[ship->targetShip].pos);
                    if (AngularDifference(ship->heading, angle) <= 30 &&
                            AngularDifference(
                                shipData[ship->targetShip].heading,
                                ((angle + kHalfCircle) % kFullCircle)) <= 30) {
                        ship->aiSubstate = kSubVeerOff;
                        if (ship->index % 2 == 0)
                            ship->veerHeading = ship->heading + 135.0f;
                        else
                            ship->veerHeading = ship->heading - 135.0f;
                        if (ship->veerHeading < 0)
                            ship->veerHeading += kFullCircle;
                        if (ship->veerHeading >= kFullCircle)
                            ship->veerHeading -= kFullCircle;
                        if (ship->desiredHeading < 0)
                            ship->desiredHeading += kFullCircle;
                        if (ship->desiredHeading >= kFullCircle)
                            ship->desiredHeading -= kFullCircle;
                    }
                }
            }
        }
        if (ship->hasAfterburner != 0) {
            i = kAfterburnRange;
            if (abs(ship->pos.x - shipData[ship->targetShip].pos.x) > i &&
                    abs(ship->pos.y - shipData[ship->targetShip].pos.y) > i) {
                angle = CalcInterceptAngle(&ship->pos, &shipData[ship->targetShip].pos);
                if (AngularDifference(ship->heading, angle) <= 30)
                    ship->aiSubstate = kSubAfterBurn;
            }
        }
    }

    if (ship->aiSubstate == kSubVeerOff && ship->targetShip != -1 && !disabled) {
        ship->desiredHeading = ship->veerHeading;
        ship->thrust = ShipAccelRate(ship) * kVeerOffThrust;
        ship->speedLimit = 0.0f;
        if (abs(ship->pos.x - shipData[ship->targetShip].pos.x) < kCloseRange &&
                abs(ship->pos.y - shipData[ship->targetShip].pos.y) < kCloseRange)
            AIFireTurret(ship);
        if (ShipIsInertialess(ship)) {
            if (abs(ship->pos.x - shipData[ship->targetShip].pos.x) > kCloseRange ||
                    abs(ship->pos.y - shipData[ship->targetShip].pos.y) > kCloseRange)
                ship->aiSubstate = kSubTF;
        } else {
            if (AngularDifference(ship->heading, ship->veerHeading) < ShipTurnRate(ship) * 3.0f)
                ship->aiSubstate = kSubTF;
        }
    }

    if (ship->aiSubstate == kSubAfterBurn && ship->targetShip != -1 && !disabled) {
        ship->thrust = ShipAccelRate(ship) * kAfterburnerThrust;
        ship->speedLimit = ShipMaxSpeed(ship) * kAfterburnerSpeed;
        ship->desiredHeading = CalcInterceptAngle(&ship->pos, &shipData[ship->targetShip].pos);
        leader = ship->swarmLeader;
        if (leader > 0) {
            AIMaintainFormation(ship, 0);
            ship->engineGlow = shipData[leader].engineGlow;
        }
        if (abs(ship->pos.x - shipData[ship->targetShip].pos.x) < kCloseRange &&
                abs(ship->pos.y - shipData[ship->targetShip].pos.y) < kCloseRange) {
            AIFireTurret(ship);
            if (HeadingError(ship) < ShipTurnRate(ship) * 3.0f)
                AIFireGun(ship, 0);
        } else {
            if (HeadingError(ship) < ShipTurnRate(ship) * 3.0f)
                AIFireMissile(ship);
        }
        if ((abs(ship->pos.x - shipData[ship->targetShip].pos.x) <= kCloseRange &&
                abs(ship->pos.y - shipData[ship->targetShip].pos.y) <= kCloseRange) ||
                Rand(100) == 0)
            ship->aiSubstate = kSubTF;
    }

    if (ship->aiSubstate == kSubMissile && ship->targetShip != -1 && !disabled) {
        leader = ship->swarmLeader;
        if (leader > 0) {
            AIMaintainFormation(ship, 0);
            ship->engineGlow = shipData[leader].engineGlow;
        }
        if (ship->aimWeapon != -1)
            ship->desiredHeading = CalcLeadAngle(
                ship, &shipData[ship->targetShip], ship->selectedWeapon, /* BUG: aimWeapon is meant */
                &ship->pos);
        else
            ship->desiredHeading = CalcInterceptAngle(&ship->pos, &shipData[ship->targetShip].pos);
        if (HeadingError(ship) < ShipTurnRate(ship) * 3.0f) {
            AIFireGun(ship, 0);
            AIFireTurret(ship);
        }
        if (HeadingError(ship) < ShipTurnRate(ship) * 4.0f) {
            ship->thrust = ShipAccelRate(ship);
            ship->speedLimit = 0.0f;
            AIFireMissile(ship);
        }
        if (ship->hasAfterburner != 0) {
            i = kAfterburnRange;
            if (abs(ship->pos.x - shipData[ship->targetShip].pos.x) > i &&
                    abs(ship->pos.y - shipData[ship->targetShip].pos.y) > i) {
                angle = CalcInterceptAngle(&ship->pos, &shipData[ship->targetShip].pos);
                if (AngularDifference(ship->heading, angle) <= 30)
                    ship->aiSubstate = kSubAfterBurn;
            }
        }
    }

    if (ship->aiSubstate == kSubBoard && ship->targetStellar != -1 && !disabled) {
        delta.x = ship->vel.x - shipData[ship->targetStellar].vel.x;
        delta.y = ship->vel.y - shipData[ship->targetStellar].vel.y;
        if (FloatAbs(delta.x) >= kStandStill * 1.5 || FloatAbs(delta.y) >= kStandStill * 1.5) {
            if (ShipIsInertialess(ship)) {
                ship->thrust = 0.0f;
                ship->speedLimit = 0.0f;
                if (ship->inertialessSpeed > kStopped) {
                    ship->inertialessSpeed -= ShipAccelRate(ship) * gSpeedMult;
                    if (ship->inertialessSpeed < kStopped)
                        ship->inertialessSpeed = 0.0f;
                }
            } else {
                pt.x = pt.y = 0.0f;
                scaled.x = delta.x * kVelocityScale;
                scaled.y = delta.y * kVelocityScale;
                ship->desiredHeading = (CalcInterceptAngle(&pt, &scaled) + kHalfCircle) % kFullCircle;
                if (HeadingError(ship) < ShipTurnRate(ship) + 1.0f) {
                    ship->thrust = ShipAccelRate(ship);
                    ship->speedLimit = 0.0f;
                }
                if (FloatAbs(delta.x) <= 1.75 || FloatAbs(delta.y) <= 1.75) {
                    delta.x *= 0.95;
                    delta.y *= 0.95;
                    ship->vel.x = shipData[ship->targetStellar].vel.x + delta.x;
                    ship->vel.y = shipData[ship->targetStellar].vel.y + delta.y;
                }
            }
        } else {
            ship->desiredHeading = shipData[ship->targetStellar].heading;
            ship->vel.x = shipData[ship->targetStellar].vel.x;
            ship->vel.y = shipData[ship->targetStellar].vel.y;
            pt.x = FloatAbs(ship->pos.x - shipData[ship->targetStellar].pos.x);
            pt.y = FloatAbs(ship->pos.y - shipData[ship->targetStellar].pos.y);
            if (pt.x <= 3.0f && pt.y <= 3.0f) {
                if (ship->aiTimer <= 100.0f && ship->aiTimer > 0.0f) {
                    if (ship->aiState == kAIStateRepair) {
                        shipData[ship->targetStellar].boarded = 0;
                        while (IsDisabled(&shipData[ship->targetStellar]))
                            shipData[ship->targetStellar].armor += 1.0f;
                        if (ship->targetStellar == 0) {
                            ST_PlaySound(beepSnd[kBeepAttention], 1, gSoundVolume);
                            strncpy((char *)msg, (char *)shipClass[ship->type].name, 62);
                            PtoCstr(msg);
                            strcat((char *)msg, kSpeakerColon);
                            StrcatIndCString((char *)msg, kGameStrList, kStrRepairsComplete);
                            strcat((char *)msg, ", ");
                            strncpy(part, (char *)shipName, 62);
                            PtoCstr((unsigned char *)part);
                            strcat((char *)msg, part);
                            strcat((char *)msg, ".");
                            CtoPstr((char *)msg);
                            DisplayComm((char *)msg, kCommFrames, 0, kCommTextSize, &rgbWhite, 0, 0);
                            statusRedraw[kRedrawShield] = 1;
                            statusRedraw[kRedrawFuel] = 1;
                        }
                        ship->aiTimer = 100.0f;
                        ship->aiState = kAIStateUnPlunder;
                        ship->defenseStellar = -1;
                        ship->aiSubstate = kSubLoJack;
                        ship->targetShip = -1;
                        ship->targetStellar = -1;
                    } else if (ship->aiState == kAIStatePlunder) {
                        ship->aiTimer = 100.0f;
                        ship->aiState = kAIStateUnPlunder;
                        ship->aiSubstate = kSubLoJack;
                        ship->defenseStellar = -1;
                        AIPlunderShipContents(ship, &shipData[ship->targetStellar]);
                        ship->targetShip = -1;
                        ship->targetStellar = -1;
                    }
                } else if (ship->aiTimer <= 0.0f && ship->aiState != kAIStateUnPlunder) {
                    shipData[ship->targetStellar].boarded = 1;
                    ship->aiTimer = Rand(80) + 100;
                    ship->vel.x = shipData[ship->targetStellar].vel.x;
                    ship->vel.y = shipData[ship->targetStellar].vel.y;
                }
            } else {
                ship->vel.x = shipData[ship->targetStellar].vel.x;
                ship->vel.y = shipData[ship->targetStellar].vel.y;
                ship->inertialessSpeed = 0.0f;
                pt.x = ship->pos.x;
                pt.y = ship->pos.y;
                scaled.x = shipData[ship->targetStellar].pos.x;
                scaled.y = shipData[ship->targetStellar].pos.y;
                Accel(CalcInterceptAngle(&pt, &scaled), gSpeedMult, &ship->pos);
            }
        }
    }

    if (ship->aiSubstate == kSubWaitTarg && ship->targetShip != -1 && !disabled) {
        if (FloatAbs(ship->vel.x) >= kStandStill || FloatAbs(ship->vel.y) >= kStandStill) {
            if (ShipIsInertialess(ship))
                ship->thrust = -ShipAccelRate(ship);
            else {
                pt.x = pt.y = 0.0f;
                scaled.x = ship->vel.x * kVelocityScale;
                scaled.y = ship->vel.y * kVelocityScale;
                if (ship->aimWeapon != -1)
                    ship->desiredHeading = CalcLeadAngle(
                        ship, &shipData[ship->targetShip],
                        ship->aimWeapon, &ship->pos);
                else
                    ship->desiredHeading = (CalcInterceptAngle(&pt, &scaled) + kHalfCircle) % kFullCircle;
                if (HeadingError(ship) < ShipTurnRate(ship) + 1.0f)
                    ship->thrust = ShipAccelRate(ship);
            }
        } else {
            ship->vel.x *= 0.95;
            ship->vel.y *= 0.95;
            ship->desiredHeading = CalcInterceptAngle(&ship->pos, &shipData[ship->targetShip].pos);
            if (HeadingError(ship) < ShipTurnRate(ship) * 3.0f) {
                AIFireGun(ship, 0);
                AIFireMissile(ship);
            }
            AIFireTurret(ship);
        }
        AILaunchFighter(ship);
    }

    if (ship->aiSubstate == kSubChasSlw &&
            (ship->targetShip != -1 || ship->targetStellar != -1) &&
            !disabled) {
        leader = ship->swarmLeader;
        if (leader > 0) {
            AIMaintainFormation(ship, 0);
            ship->engineGlow = shipData[leader].engineGlow;
        }
        if (ship->targetShip >= 0)
            i = ship->targetShip;
        else if (ship->targetStellar >= 0)
            i = ship->targetStellar;
        bearing = CalcInterceptAngle(&ship->pos, &shipData[i].pos);
        if (WithinSquare(ship->pos, shipData[i].pos, 200.0f)) {
            pt.x = pt.y = 0.0f;
            scaled.x = ship->vel.x * kVelocityScale;
            scaled.y = ship->vel.y * kVelocityScale;
            angle = CalcInterceptAngle(&pt, &scaled);
            if (abs(angle - bearing) > 15) {
                aim.x = aim.y = 0.0f;
                Accel(bearing, ShipMaxSpeed(ship), &aim);
                delta.x = aim.x - ship->vel.x;
                delta.y = aim.y - ship->vel.y;
                if (FloatAbs(delta.x) > kStandStill || FloatAbs(delta.y) > kStandStill)
                    ship->desiredHeading = CalcInterceptAngle(&pt, &delta);
            }
        } else
            ship->desiredHeading = bearing;
        if (HeadingError(ship) < ShipTurnRate(ship) + 1.0f) {
            ship->thrust = ShipAccelRate(ship);
            if (WithinSquare(ship->pos, shipData[i].pos, 100.0f))
                ship->speedLimit = ShipMaxSpeed(ship) * kSlowChaseSpeed;
            else
                ship->speedLimit = 0.0f;
        }
        AIEscortFireUnprovoked(ship);
    }

    if (ship->aiSubstate == kSubChase) {
        if ((ship->targetShip != -1 || ship->targetStellar != -1) && !disabled) {
            if (ship->targetShip >= 0)
                i = ship->targetShip;
            else if (ship->targetStellar >= 0)
                i = ship->targetStellar;
            bearing = CalcInterceptAngle(&ship->pos, &shipData[i].pos);
            if (WithinSquare(ship->pos, shipData[i].pos, 200.0f)) {
                pt.x = pt.y = 0.0f;
                scaled.x = ship->vel.x * kVelocityScale;
                scaled.y = ship->vel.y * kVelocityScale;
                angle = CalcInterceptAngle(&pt, &scaled);
                if (abs(angle - bearing) > 15) {
                    aim.x = aim.y = 0.0f;
                    Accel(bearing, ShipMaxSpeed(ship), &aim);
                    delta.x = aim.x - ship->vel.x;
                    delta.y = aim.y - ship->vel.y;
                    if (FloatAbs(delta.x) > kStandStill || FloatAbs(delta.y) > kStandStill)
                        ship->desiredHeading = CalcInterceptAngle(&pt, &delta);
                }
            } else
                ship->desiredHeading = bearing;
            if (HeadingError(ship) < ShipTurnRate(ship) + 1.0f) {
                ship->thrust = ShipAccelRate(ship);
                ship->speedLimit = 0.0f;
            }
            AIEscortFireUnprovoked(ship);
        }
    }

    if (ship->aiSubstate == kSubFormFly && ship->targetStellar != -1 && !disabled) {
        ship->aiSubstate = kSubLoJack;
        delta.x = ship->vel.x - shipData[ship->targetStellar].vel.x;
        delta.y = ship->vel.y - shipData[ship->targetStellar].vel.y;
        if (!ShipIsInertialess(ship) &&
                (FloatAbs(delta.x) >= kStandStill * 1.5 || FloatAbs(delta.y) >= kStandStill * 1.5)) {
            pt.x = pt.y = 0.0f;
            scaled.x = delta.x * kVelocityScale;
            scaled.y = delta.y * kVelocityScale;
            ship->desiredHeading = (CalcInterceptAngle(&pt, &scaled) + kHalfCircle) % kFullCircle;
            if (HeadingError(ship) < ShipTurnRate(ship) + 1.0f) {
                ship->thrust = ShipAccelRate(ship) * 0.66;
                ship->speedLimit = 0.0f;
            }
            if (FloatAbs(delta.x) <= 1.75 || FloatAbs(delta.y) <= 1.75) {
                delta.x *= 0.95;
                delta.y *= 0.95;
                ship->vel.x = shipData[ship->targetStellar].vel.x + delta.x;
                ship->vel.y = shipData[ship->targetStellar].vel.y + delta.y;
            }
        } else {
            ship->vel.x = shipData[ship->targetStellar].vel.x;
            ship->vel.y = shipData[ship->targetStellar].vel.y;
            i = abs(AngularDifference(ship->heading, shipData[ship->targetStellar].heading));
            limit = 25;
            if (ship->skill > 0.0f)
                limit /= ship->skill;
            if (i > 0 && i < limit) {
                ship->desiredHeading = ship->heading;
                diff = ship->heading - shipData[ship->targetStellar].heading;
                if (diff >= kFullCircle)
                    diff -= kFullCircle;
                if (diff < 0)
                    diff += kFullCircle;
                if (diff > kHalfCircle)
                    ship->desiredHeading++;
                else
                    ship->desiredHeading--;
                if (ship->desiredHeading >= kFullCircle)
                    ship->desiredHeading -= kFullCircle;
                if (ship->desiredHeading < 0)
                    ship->desiredHeading += kFullCircle;
            } else
                ship->desiredHeading = shipData[ship->targetStellar].heading;
            if (ship->aiState == kAIStateInspect && ship->targetStellar != -1) {
                step = ShipAccelRate(ship) * 10.0 * gSpeedMult;
                anchor = shipData[ship->targetStellar].pos;
                Accel((short)(shipData[ship->targetStellar].heading +
                              135.0f) % kFullCircle,
                      48.0f, &anchor);
                if (ship->pos.x <= anchor.x - step)
                    ship->pos.x += step;
                else if (ship->pos.x >= anchor.x + step)
                    ship->pos.x -= step;
                if (ship->pos.y <= anchor.y - step)
                    ship->pos.y += step;
                else if (ship->pos.y >= anchor.y + step)
                    ship->pos.y -= step;
            } else
                AIMaintainFormation(ship, 0);
            ship->engineGlow = shipData[ship->targetStellar].engineGlow;
        }
        ship->aiSubstate = kSubFormFly;
        AIEscortFireUnprovoked(ship);
    }

    if (ship->aiSubstate == kSubDock) {
        if (ship->targetStellar != -1 && !IsDying(ship) && !IsDisabled(ship)) {
            if (shipData[ship->targetStellar].active != 0 &&
                    shipData[ship->targetStellar].curSystem == ship->curSystem) {
                if (!disabled) {
                    ship->desiredHeading = CalcInterceptAngle(&ship->pos, &shipData[ship->targetStellar].pos);
                    if (HeadingError(ship) < ShipTurnRate(ship) + 1.0f) {
                        ship->thrust = ShipAccelRate(ship);
                        ship->speedLimit = 0.0f;
                    }
                }
                i = GetMasterShipSpriteXSize(shipData[ship->targetStellar].type);
                if (FloatAbs(shipData[ship->targetStellar].pos.x - ship->pos.x) <= i
                        && FloatAbs(shipData[ship->targetStellar].pos.y - ship->pos.y) <= i) {
                    if (ship->index != 0)
                        found = 1;
                    else if (CanBuyFighter(ship->type, -1, -1))
                        found = 1;
                    else
                        found = 0;
                    if (found != 1) {
                        ship->aiState = kAIStateProtect;
                        ship->aiSubstate = kSubLoJack;
                        ship->targetShip = -1;
                        ship->targetStellar = -1;
                    } else
                        AIAddFighterToParent(ship);
                } else {
                    step = ShipAccelRate(ship) * 10.0 * gSpeedMult;
                    anchor = shipData[ship->parentShip].pos;
                    if (ship->pos.x <= anchor.x - step)
                        ship->pos.x += step;
                    else if (ship->pos.x >= anchor.x + step)
                        ship->pos.x -= step;
                    if (ship->pos.y <= anchor.y - step)
                        ship->pos.y += step;
                    else if (ship->pos.y >= anchor.y + step)
                        ship->pos.y -= step;
                    ship->speedLimit -= step;
                }
            } else {
                ship->aiType = shipClass[ship->type].inherentAI;
                ship->aiState = kAIStateHiJack;
            }
        } else {
            ship->aiState = kAIStateHiJack;
            ship->aiSubstate = kSubLoJack;
        }
    }

    if (ship->aiSubstate == kSubZoom) {
        if (ship->speedLimit >= 0.0)
            ship->speedLimit = -kJumpInSpeed;
        ship->thrust = -kJumpInBrake;
    }

    if (ship->aiSubstate == kSubChaseAst) {
        ship->desiredHeading = CalcInterceptAngle(&ship->pos, &asteroidData->pos);
        if (HeadingError(ship) < ShipTurnRate(ship) + 15.0f)
            ship->thrust = ShipAccelRate(ship);
    }

    if (ship->aiSubstate == kSubKillAst) {
        step = ShipAccelRate(ship) * 1.5 * gSpeedMult;
        if (ship->vel.x >= asteroidData->vel.x + step)
            ship->vel.x -= step;
        else if (ship->vel.x <= asteroidData->vel.x - step)
            ship->vel.x += step;
        else
            ship->vel.x = asteroidData->vel.x;
        if (ship->vel.y >= asteroidData->vel.y + step)
            ship->vel.y -= step;
        else if (ship->vel.y <= asteroidData->vel.y - step)
            ship->vel.y += step;
        else
            ship->vel.y = asteroidData->vel.y;
        outer = 150;
        inner = 80;
        if (ship->pos.x > asteroidData->pos.x + outer)
            ship->pos.x -= step;
        else if (ship->pos.x < asteroidData->pos.x - outer)
            ship->pos.x += step;
        if (ship->pos.y > asteroidData->pos.y + outer)
            ship->pos.y -= step;
        else if (ship->pos.y < asteroidData->pos.y - outer)
            ship->pos.y += step;
        if (ship->pos.x > asteroidData->pos.x && ship->pos.x < asteroidData->pos.x + inner)
            ship->pos.x += step;
        else if (ship->pos.x < asteroidData->pos.x && ship->pos.x > asteroidData->pos.x - inner)
            ship->pos.x -= step;
        if (ship->pos.y > asteroidData->pos.y && ship->pos.y < asteroidData->pos.y + inner)
            ship->pos.y += step;
        else if (ship->pos.y < asteroidData->pos.y && ship->pos.y > asteroidData->pos.y - inner)
            ship->pos.y -= step;
        ship->desiredHeading = CalcObjectLeadAngle(
            ship, &asteroidData->pos,
            &asteroidData->vel, ship->selectedWeapon,
            &ship->pos);
        if (HeadingError(ship) < ShipTurnRate(ship) + 10.0f) {
            ship->targetShip = -1;
            AIFireGunUntargeted(ship);
        }
    }

    if (ship->aiSubstate == kSubScoop) {
        found = -1;
        bestDist = 0;
        for (j = 0; j < kMaxBoxes; j++) {
            if (boxData[j].timer > 0.0f && boxData[j].mining != 0) {
                dist = XYFloatSquaredDist(&ship->pos, &boxData[j].pos);
                if (dist < bestDist || found == -1) {
                    found = j;
                    bestDist = dist;
                }
            }
        }
        if (found != -1) {
            ship->desiredHeading = CalcInterceptAngle(&ship->pos, &boxData[found].pos);
            if (HeadingError(ship) < ShipTurnRate(ship) + 15.0f)
                ship->thrust = ShipAccelRate(ship);
            else {
                step = ShipAccelRate(ship) * 1.75 * gSpeedMult;
                if (ship->vel.x >= step)
                    ship->vel.x -= step;
                else if (ship->vel.x <= -step)
                    ship->vel.x += step;
                else
                    ship->vel.x = 0.0f;
                if (ship->vel.y >= step)
                    ship->vel.y -= step;
                else if (ship->vel.y <= -step)
                    ship->vel.y += step;
                else
                    ship->vel.y = 0.0f;
            }
        } else
            ship->aiSubstate = kSubLoJack;
    }

    if (ship->aiSubstate == kSubAttkStel) {
        pt.x = stellarData[ship->targetStellar].pos.h;
        pt.y = stellarData[ship->targetStellar].pos.v;
        ship->desiredHeading = CalcInterceptAngle(&ship->pos, &pt);
        if (HeadingError(ship) < ShipTurnRate(ship) + 15.0f)
            AIFirePlanetGun(ship);
    }
}

/* unused */
// MAC: _SelectRandomJumpDest i386 0x000805ca ppc 0x0008a394
void SelectRandomJumpDest(ShipObj *ship)
{
    ship->navTargetKind = kNavTargetLink;
    ship->targetStellar = 1;
}

#define kPlayFieldLimit 1000

/* plainOnly: planets and stations; -1: none */
// FUNCTION: EVNOVA 0x0040c790
// MAC: _SelectRandomStellarDest i386 0x000805de ppc 0x0008a3a8
short SelectRandomStellarDest(ShipObj *ship, unsigned char allowUninhabited, Boolean plainOnly)
{
    short uninhabited[kNavSlots];
    short landable[kNavSlots];
    Boolean enemy[kNavSlots];
    Boolean isHypergate[kNavSlots];
    Boolean isWormhole[kNavSlots];
    short i;
    short pick;
    short countAny;
    short wormholes;
    short hypergates;
    short countPlain;
    Boolean avoidsHypergates;
    Boolean avoidsWormholes; /* written only */
    Boolean prefersHypergates;
    Boolean prefersWormholes;

    countAny = 0;
    pick = -1;
    hypergates = 0;
    wormholes = 0;
    countPlain = 0;
    avoidsHypergates = 0;
    avoidsWormholes = 0;
    prefersHypergates = 0;
    prefersWormholes = 0;
    if (ship->govt != -1) {
        if ((govtData[ship->govt].flags2 & kGovtNoHypergates) != 0)
            avoidsHypergates = 1;
        if ((govtData[ship->govt].flags2 & kGovtPrefersHypergates) != 0)
            prefersHypergates = 1;
        if ((govtData[ship->govt].flags2 & kGovtPrefersWormholes) != 0)
            prefersWormholes = 1;
    }

    for (i = 0; i < kNavSlots; i++) {
        enemy[i] = 0;
        landable[i] = 0;
        uninhabited[i] = 0;
        isHypergate[i] = 0;
        isWormhole[i] = 0;
        if (systemData[ship->curSystem].navDefault[i] == -1)
            continue;
#if NOVA_VER <= 10000
        if (StellarIsNormalLandable(&stellarData[systemData[ship->curSystem].navDefault[i]]))
            landable[i] = 1;
#else
        if (StellarIsLandable(&stellarData[systemData[ship->curSystem].navDefault[i]])) {
            /* BUG: no lower bound: a stellar far to the left or above passes */
            if (stellarData[systemData[ship->curSystem].navDefault[i]].pos.h < kPlayFieldLimit
                && stellarData[systemData[ship->curSystem].navDefault[i]].pos.v < kPlayFieldLimit)
                landable[i] = 1;
        }
#endif
        if ((stellarData[systemData[ship->curSystem].navDefault[i]].flags & kSpobUninhabited) != 0
            && (stellarData[systemData[ship->curSystem].navDefault[i]].flags2
                & kSpobGateOrWormhole) == 0)
            uninhabited[i] = 1;
        if (ship->govt != -1 && stellarData[systemData[ship->curSystem].navDefault[i]].govt != -1
                && GovtEnemies(ship->govt, stellarData[systemData[ship->curSystem].navDefault[i]].govt))
            enemy[i] = 1;
        if ((stellarData[systemData[ship->curSystem].navDefault[i]].flags2 & kSpobHypergate) != 0) {
            isHypergate[i] = 1;
            if (landable[i] != 0 && enemy[i] == 0)
                hypergates++;
        }
        if ((stellarData[systemData[ship->curSystem].navDefault[i]].flags2 & kSpobWormhole) != 0) {
            isWormhole[i] = 1;
            if (landable[i] != 0 && enemy[i] == 0)
                wormholes++;
        }
        if (landable[i] != 0 && uninhabited[i] == 0 && enemy[i] == 0) {
            countAny++;
            if (isHypergate[i] == 0 && isWormhole[i] == 0)
                countPlain++;
        }
    }

    if (plainOnly) {
        if (countPlain > 0) {
            do {
                pick = Rand(kNavSlots);
            } while (landable[pick] == 0 || isWormhole[pick] != 0
                     || isHypergate[pick] != 0 || enemy[pick] != 0);
        }
    } else if (prefersWormholes && wormholes > 0) {
        do {
            pick = Rand(kNavSlots);
        } while (landable[pick] == 0 || isWormhole[pick] == 0 || enemy[pick] != 0);
    } else if (prefersHypergates && hypergates > 0) {
        do {
            pick = Rand(kNavSlots);
        } while (landable[pick] == 0 || isHypergate[pick] == 0 || enemy[pick] != 0);
    } else if (countAny > 0 && allowUninhabited != 0 && !avoidsHypergates
               && (countPlain > 0 || hypergates > 0)) {
        do {
            pick = Rand(kNavSlots);
        } while (uninhabited[pick] != 0 || landable[pick] == 0
                 || enemy[pick] != 0 || isWormhole[pick] != 0);
    } else if (countAny > 0
               && (countPlain > 0 || (hypergates > 0 && !avoidsHypergates))) {
        do {
            pick = Rand(kNavSlots);
        } while (uninhabited[pick] != 0 || landable[pick] == 0 || enemy[pick] != 0
                 || (isWormhole[pick] != 0 && !prefersWormholes)
                 || (isHypergate[pick] != 0 && avoidsHypergates));
    }

    if (pick != -1)
        return systemData[ship->curSystem].navDefault[pick];
    return -1;
}

// FUNCTION: EVNOVA 0x0040cc10
// MAC: _SelectNearestAnyStellar i386 0x0007fb00 ppc 0x00089750
short SelectNearestAnyStellar(ShipObj *ship, short exclude)
{
    short i;
    short chosen;
    float bestDist;
    float dist;
    FloatPoint pos;
    Boolean ok;

    chosen = -1;
    for (i = 0; i < kNavSlots; i++) {
        ok = 0;
        if (systemData[ship->curSystem].navDefault[i] == -1)
            continue;
        ok = 1;
        if (ship->govt != -1 && stellarData[systemData[ship->curSystem].navDefault[i]].govt != -1
                && GovtEnemies(ship->govt, stellarData[systemData[ship->curSystem].navDefault[i]].govt))
            ok = 0;
        if (stellarData[systemData[ship->curSystem].navDefault[i]].flags2 & kSpobGateOrWormhole)
            ok = 0;
        if (ok && exclude != systemData[ship->curSystem].navDefault[i]) {
            pos.x = stellarData[systemData[ship->curSystem].navDefault[i]].pos.h;
            pos.y = stellarData[systemData[ship->curSystem].navDefault[i]].pos.v;
            dist = XYFloatSquaredDist(&ship->pos, &pos);
            if (dist < bestDist || chosen == -1) {
                chosen = systemData[ship->curSystem].navDefault[i];
                bestDist = dist;
            }
        }
    }
    return chosen;
}

/* true in an empty system too */
// FUNCTION: EVNOVA 0x0040cd80
// MAC: _RecentlyVisitedStellarInSystem i386 0x0007f429 ppc 0x00088ee8
Boolean RecentlyVisitedStellarInSystem(ShipObj *ship, short sys)
{
    short i;
    short count;

    count = 0;
    for (i = 0; i < kNavSlots; i++) {
        if (systemData[sys].navDefault[i] != -1)
            count++;
    }
    if (count == 0)
        return 1;
    for (i = 0; i < kNavSlots; i++) {
        if (ship->lastStellar == systemData[sys].navDefault[i] && systemData[sys].navDefault[i] != -1)
            return 1;
    }
    return 0;
}

// FUNCTION: EVNOVA 0x0040ce00
// MAC: _AIFireTurret i386 0x00080ad3 ppc 0x0008a8f8
void AIFireTurret(ShipObj *ship)
{
    short k;
    short bearing;
    short offAxis;
    Boolean ok;
    short bestWeap[kDamageTypes];
    short best[kDamageTypes];
    short weap;
    short j;
    short strength;

    bestWeap[kMassDamage] = bestWeap[kEnergyDamage] = -1;
    best[kMassDamage] = best[kEnergyDamage] = 0;
    if (IsDisabled(ship))
        return;
    HandleShipPointDefense(ship);
    if (ship->targetShip == -1)
        return;
    if (!shipData[ship->targetShip].active)
        return;
    if (shipClass[shipData[ship->targetShip].type].flags2 & kShipUntargetable)
        return;
    if (!ShipVisibleToShip(&shipData[ship->targetShip], ship))
        return;
    weap = -1;
    for (k = 0; k < kMaxWeapTypes; k++) {
        if (ship->weap[k].count > 0 && ship->weap[k].reloadTimer <= 0.0f) {
            if (weaponStats[k].guidance == kGuidanceTurretBeam || weaponStats[k].guidance == kGuidanceTurret
                || weaponStats[k].guidance == kGuidanceFrontQuad
                || weaponStats[k].guidance == kGuidanceRearQuad) {
                if ((shipClass[shipData[ship->targetShip].type].flags
                     & kShipPlanetType)
                    == (weaponStats[k].flags2 & kWeapPlanetType)) {
                    if (weaponStats[k].guidance == kGuidanceFrontQuad
                        || weaponStats[k].guidance == kGuidanceRearQuad) {
                        bearing = CalcInterceptAngle(&ship->pos, &shipData[ship->targetShip].pos);
                        ok = 0;
                        /* BUG: the difference does not wrap at 360: a target across north reads as far off */
#if TARGET_OS_MAC || NOVA_VER <= 10006
                        if (weaponStats[k].guidance == kGuidanceFrontQuad)
                            offAxis = abs(bearing - ship->heading) % kFullCircle;
                        if (weaponStats[k].guidance == kGuidanceRearQuad)
                            offAxis = abs(bearing - ((short)ship->heading + kHalfCircle) % kFullCircle)
                                    % kFullCircle;
#else
                        if (weaponStats[k].guidance == kGuidanceFrontQuad)
                            offAxis = (short)abs(bearing - ship->heading) % kFullCircle;
                        if (weaponStats[k].guidance == kGuidanceRearQuad)
                            offAxis = (short)abs(bearing - ((short)ship->heading + kHalfCircle) % kFullCircle)
                                    % kFullCircle;
#endif
                        if (offAxis <= 45)
                            ok = 1;
                    } else
                        ok = 1;
                    if (TurretBlindSpot(ship, bearing, k)) /* BUG: bearing is unset for a plain turret */
                        ok = 0;
                    if (ok)
                        ok = AIInGunRange(ship, &shipData[ship->targetShip], k);
                    if (ok && WeaponHasAmmo(ship, k)) {
                        for (j = 0; j <= kDamageTypes - 1; j++) {
                            strength = weaponStats[k].damage[j];
                            if (strength <= 0)
                                strength = 1;
                            if (strength > best[j]) {
                                best[j] = strength;
                                bestWeap[j] = k;
                            }
                        }
                    }
                }
            }
        }
    }
    if (shipData[ship->targetShip].shield >= 0.0f)
        weap = bestWeap[kEnergyDamage];
    else
        weap = bestWeap[kMassDamage];
    if (weap != -1) {
        ship->selectedWeapon = weap;
        ship->fireQueued = 1;
    }
}

#define kRangeMargin 0.95

// FUNCTION: EVNOVA 0x0040d220
// MAC: _AIFireMissile i386 0x0008115d ppc 0x0008afe4
void AIFireMissile(ShipObj *me)
{
    short i;
    short best;
    float range;
    float dist;

    if (me->targetShip == -1)
        return;
    if (me->curSystem != shipData[me->targetShip].curSystem || shipData[me->targetShip].active == 0)
        return;
    if ((shipClass[shipData[me->targetShip].type].flags2 & kShipUntargetable) != 0
        && !ShipCanTargetUntargetableShips(me))
        return;
    if (ShipIsCloaked(&shipData[me->targetShip]) && !ShipCanTargetCloakedShips(me))
        return;
    if (SufficentTargetedDamage(&shipData[me->targetShip]))
        return;
    best = -1;
    dist = FloatAbs(XYFloatSquaredDist(&me->pos, &shipData[me->targetShip].pos));
    for (i = 0; i < kMaxWeapTypes; i++) {
        if (me->weap[i].count > 0
#if NOVA_VER <= 10000
            && (me->weap[i].ammo > 0 || me->weap[i].ammo == -1)
#endif
            && weaponStats[i].guidance == kGuidanceHoming
            && SuitableMissileType(i, &shipData[me->targetShip])
            && (shipClass[shipData[me->targetShip].type].flags & kShipPlanetType)
                   == (weaponStats[i].flags2 & kWeapPlanetType)
            && WeaponHasAmmo(me, i)) {
#if NOVA_VER <= 10004
            range = kAIShotLifeScale * (weaponStats[i].speed100 * weaponStats[i].lifetime);
#else
            range = weaponStats[i].totalRange;
#endif
            if (range * range >= dist * kRangeMargin) {
                best = i;
                break;
            }
        }
    }
    if (best != -1 && me->weap[best].reloadTimer <= 0.0f) {
        me->selectedWeapon = best;
        me->fireQueued = 1;
    }
}

#define kRangeScale             2.5

/* the strongest gun in range; homing weapons if allowed or if it has only those */
// FUNCTION: EVNOVA 0x0040d470
// MAC: _AIFireGun i386 0x0007feb6 ppc 0x00089b98
void AIFireGun(ShipObj *ship, Boolean allowHoming)
{
    short bestWeap[kDamageTypes];
    short best[kDamageTypes];
    short i;
    short j;
    short score;
    Boolean sawUnguided;
    short pick;
    short dist;

    bestWeap[kMassDamage] = bestWeap[kEnergyDamage] = -1;
    best[kMassDamage] = best[kEnergyDamage] = 0;
    if (ship->targetShip == -1)
        return;
    if (ship->curSystem != shipData[ship->targetShip].curSystem
            || shipData[ship->targetShip].active == 0)
        return;
#if NOVA_VER > 10001
    if (!ShipVisibleToShip(&shipData[ship->targetShip], ship))
        return;
#endif

    sawUnguided = 0;
    pick = -1;
    for (i = 0; i < kMaxWeapTypes; i++) {
        if (ship->weap[i].count > 0
#if NOVA_VER <= 10000
                && ((ship->weap[i].ammo > 0 && weaponStats[i].ammoType > -kWeapAmmoFuelBase)
                    || (ship->fuel >= abs(weaponStats[i].ammoType) - kWeapAmmoFuelBase
                        && weaponStats[i].ammoType <= -kWeapAmmoFuelBase)
                    || weaponStats[i].ammoType == -1)
#endif
                && (weaponStats[i].guidance == kGuidanceUnguided
                    || weaponStats[i].guidance == kGuidanceBeam
                    || weaponStats[i].guidance == kGuidanceRocket
                    || (weaponStats[i].guidance == kGuidanceHoming
                        && allowHoming))
                && (shipClass[shipData[ship->targetShip].type].flags & kShipPlanetType)
                   == (weaponStats[i].flags2 & kWeapPlanetType)
                && WeaponHasAmmo(ship, i)) {
            if (weaponStats[i].guidance != kGuidanceHoming)
                sawUnguided = 1;
            if (ship->weap[i].reloadTimer <= 0.0f
                    && AIInGunRange(ship, &shipData[ship->targetShip], i)) {
                for (j = 0; j <= kDamageTypes - 1; j++) {
                    score = weaponStats[i].damage[j];
                    if (score <= 0)
                        score = 1;
                    if (weaponStats[i].guidance == kGuidanceRocket && weaponStats[i].proxRadius > 0) {
                        dist = FloatAbs(XYFloatSquaredDist(&ship->pos, &shipData[ship->targetShip].pos));
                        if (FloatAbs(ship->pos.x - shipData[ship->targetShip].pos.x)
                                    >= weaponStats[i].proxRadius * kRangeScale
                                && FloatAbs(ship->pos.y - shipData[ship->targetShip].pos.y)
                                    >= weaponStats[i].proxRadius * kRangeScale
                                && score > best[j]) {
                            best[j] = score;
                            bestWeap[j] = i;
                        }
                    } else if (score > best[j]) {
                        best[j] = score;
                        bestWeap[j] = i;
                    }
                }
            }
        }
    }

    if (shipData[ship->targetShip].shield >= 0.0f)
        pick = bestWeap[kEnergyDamage];
    else
        pick = bestWeap[kMassDamage];
    if (pick >= 0)
        ship->selectedWeapon = pick;
    if (ship->selectedWeapon != -1) {
        ship->fireQueued = 1;
    } else if (!sawUnguided && !allowHoming) {
        AIFireGun(ship, 1);
    }
}

/* at asteroids */
// FUNCTION: EVNOVA 0x0040d7e0
// MAC: _AIFireGunUntargeted i386 0x00080425 ppc 0x0008a164
void AIFireGunUntargeted(ShipObj *ship)
{
    short i;
    short massDmg;
    short bestWeap;
    short best;
    short pick;

    bestWeap = -1;
    best = 0;
    pick = -1;
    for (i = 0; i < kMaxWeapTypes; i++) {
        if (ship->weap[i].count <= 0)
            continue;
#if NOVA_VER <= 10000
        if (!((ship->weap[i].ammo > 0 && weaponStats[i].ammoType > -kWeapAmmoFuelBase)
                || (ship->fuel >= abs(weaponStats[i].ammoType) - kWeapAmmoFuelBase
                    && weaponStats[i].ammoType <= -kWeapAmmoFuelBase)
                || weaponStats[i].ammoType == -1))
            continue;
#endif
        if ((weaponStats[i].guidance == kGuidanceUnguided
                    || (weaponStats[i].guidance == kGuidanceBeam
                        && ((weaponStats[i].seeker & kWeapSeekPassesAsteroids) == 0
                            || (shipClass[ship->type].flags3 & kShipDestroysAsteroids) == 0))
                    || weaponStats[i].guidance == kGuidanceRocket
                    || (weaponStats[i].guidance == kGuidanceFrontQuad && ship->targetShip == -1))
                && (weaponStats[i].flags2 & kWeapPlanetType) == 0
                && WeaponHasAmmo(ship, i)
                && ship->weap[i].reloadTimer <= 0.0f) {
            massDmg = weaponStats[i].damage[kMassDamage];
            if (massDmg <= 0)
                massDmg = 1;
            if (massDmg > best) {
                best = massDmg;
                bestWeap = i;
            }
        }
    }
    pick = bestWeap;
    if (pick >= 0)
        ship->selectedWeapon = pick;
    if (ship->selectedWeapon != -1)
        ship->fireQueued = 1;
}

/* at targetStellar */
// FUNCTION: EVNOVA 0x0040d910
// MAC: _AIFirePlanetGun i386 0x00080536 ppc 0x0008a2c0
void AIFirePlanetGun(ShipObj *ship)
{
    short i;
    short bestWeap; /* written only, like best */
    short best;
    short pick;

    bestWeap = -1;
    best = 0;
    pick = -1;
    for (i = 0; i < kMaxWeapTypes; i++) {
        /* BUG: kWeapPlanetType is not asked: another weapon can be fired at the planet */
        if (ship->weap[i].count > 0
                && weaponStats[i].guidance != kGuidanceBeam
                && weaponStats[i].guidance != kGuidanceTurretBeam
                && weaponStats[i].guidance < kGuidanceRearQuad && WeaponHasAmmo(ship, i)
                && ship->weap[i].reloadTimer <= 0.0f)
            pick = i;
    }
    if (pick >= 0) {
        ship->selectedWeapon = pick;
        ship->fireQueued = 1;
    }
}

#define kLaunchSoundPriority 5

// FUNCTION: EVNOVA 0x0040d9a0
// MAC: _AILaunchFighter i386 0x00081372 ppc 0x0008b224
void AILaunchFighter(ShipObj *ship)
{
    short i;
    short j;

    if (ship->targetShip == -1)
        return;
    if (ship->curSystem != shipData[ship->targetShip].curSystem || !shipData[ship->targetShip].active)
        return;

    for (i = 0; i < kMaxWeapTypes; i++) {
        if (ship->weap[i].count <= 0)
            continue;
        if (ship->weap[i].ammo <= 0)
            continue;
        if (weaponStats[i].guidance != kGuidanceBay)
            continue;
#if NOVA_VER > 10004
        if (weaponStats[i].flags2 & kWeapFlagAIRestricted)
            continue;
#endif

        if (ship->weap[i].reloadTimer <= 0.0f) {
            ship->selectedWeapon = i;
            if (LaunchFighter(ship, i)) {
                PlaySoundDistance(-1, shotSnd[weaponStats[i].sound], kLaunchSoundPriority,
                                  &ship->pos, &shipData[0].pos);
                ship->weap[i].reloadTimer = weaponStats[i].reload / ship->weap[i].count;
                ship->weap[i].ammo--;
                if (weaponStats[i].flags3 & kWeapExclusive) {
                    for (j = 0; j < kMaxWeapTypes; j++) {
                        if (j == i)
                            continue;
                        if (ship->weap[j].reloadTimer < ship->weap[i].reloadTimer + 2.0f)
                            ship->weap[j].reloadTimer = ship->weap[i].reloadTimer + 2.0f;
                    }
                }
            }
        }
        break;
    }
}

// FUNCTION: EVNOVA 0x0040db70
// MAC: _DrawHighGoalAbbreviation i386 0x00081512 ppc 0x0008b420
void DrawHighGoalAbbreviation(short goal)
{
    if (goal == kAIStateHiJack)
        DrawLiteral("HiJack");
    if (goal == kAIStateGoStel)
        DrawLiteral("GoStel");
    if (goal == kAIStateHypOut)
        DrawLiteral("HypOut");
    if (goal == kAIStateDefRet)
        DrawLiteral("DefRet");
    if (goal == kAIStateFightSh)
        DrawLiteral("FightSh");
    if (goal == kAIStateGoHome)
        DrawLiteral("GoHome");
    if (goal == kAIStateWait)
        DrawLiteral("Wait");
    if (goal == kAIStateInspect)
        DrawLiteral("Inspect");
    if (goal == kAIStateJumpIn)
        DrawLiteral("JumpIn");
    if (goal == kAIStateRefuel)
        DrawLiteral("Refuel");
    if (goal == kAIStateFlyPr)
        DrawLiteral("FlyPr");
    if (goal == kAIStateHypPr)
        DrawLiteral("HypPr");
    if (goal == kAIStateProtect)
        DrawLiteral("Protect");
    if (goal == kAIStatePlunder)
        DrawLiteral("Plunder");
    if (goal == kAIStateRepair)
        DrawLiteral("Repair");
    if (goal == kAIStateUnPlunder)
        DrawLiteral("UnPlunder");
    if (goal == kAIStateAtkAster)
        DrawLiteral("AtkAster");
    if (goal == kAIStateScoop)
        DrawLiteral("Scoop");
    if (goal == kAIStateDestStel)
        DrawLiteral("DestStel");
    if (goal == kAIStateConfused)
        DrawLiteral("Confused");
    if (goal == kAIStateGoHGate)
        DrawLiteral("GoHGate");
    if (goal == kAIStateEmerge)
        DrawLiteral("Emerge");
#if NOVA_VER > 10000
    if (goal == kAIStateCountWait)
        DrawLiteral("CountWait");
#endif
}

// FUNCTION: EVNOVA 0x0040ddc0
// MAC: _DrawLowGoalAbbreviation i386 0x0008169e ppc 0x0008b5ec
void DrawLowGoalAbbreviation(short goal)
{
    if (goal == kSubLoJack)
        DrawLiteral("LoJack");
    if (goal == kSubKillSpd)
        DrawLiteral("KillSpd");
    if (goal == kSubFlyStel)
        DrawLiteral("FlyStel");
    if (goal == kSubFlyHypD)
        DrawLiteral("FlyHypD");
    if (goal == kSubHypJmp)
        DrawLiteral("HypJmp");
    if (goal == kSubRunAwy)
        DrawLiteral("RunAwy");
    if (goal == kSubTF)
        DrawLiteral("T+F");
    if (goal == kSubMissile)
        DrawLiteral("Missle");
    if (goal == kSubDock)
        DrawLiteral("Dock");
    if (goal == kSubChase)
        DrawLiteral("Chase");
    if (goal == kSubZoom)
        DrawLiteral("Zoom");
    if (goal == kSubChasSlw)
        DrawLiteral("ChasSlw");
    if (goal == kSubFormFly)
        DrawLiteral("FormFly");
    if (goal == kSubJmpPar)
        DrawLiteral("JmpPar");
    if (goal == kSubWaitTarg)
        DrawLiteral("WaitTarg");
    if (goal == kSubBoard)
        DrawLiteral("Board");
    if (goal == kSubVeerOff)
        DrawLiteral("VeerOff");
    if (goal == kSubAfterBurn)
        DrawLiteral("AfterBurn");
    if (goal == kSubChaseSwarm)
        DrawLiteral("ChaseSwarm");
    if (goal == kSubChaseAst)
        DrawLiteral("ChaseAst");
    if (goal == kSubKillAst)
        DrawLiteral("KillAst");
    if (goal == kSubScoop)
        DrawLiteral("Scoop");
    if (goal == kSubAttkStel)
        DrawLiteral("AttkStel");
    if (goal == kSubEnterHG)
        DrawLiteral("EnterHG");
}

// FUNCTION: EVNOVA 0x0040e020
// MAC: _SelectWarshipTarget i386 0x00089d5e ppc 0x000951f0
void SelectWarshipTarget(ShipObj *ship)
{
    short i;
    short t;
    short s;
    short threats;
    short count;
    short myStrength;
    int32_t dx;
    int32_t dy;
    short range;
    float fdx;
    float fdy;
    Boolean inRange;
    Boolean enforcesAbroad;
    Boolean hasDestroying;
    Boolean neverAttacks;
    int32_t best;
    int32_t bestMass;
    int32_t dist[kMaxShips];
    short strength[kMaxShips];
    CodeCheckFlag mismatch[kWarshipCodes];
    Boolean cand[kMaxShips];

    CHECK_WARSHIP_CODES(mismatch, shipData[kLicenseCodeShip].licenseCode);
    for (i = 0; i < kWarshipCodes; i++) {
        if (mismatch[i] == 0) {
            AIMakeShipAttackPlayer(ship);
            return;
        }
    }

    if (ship->targetShip != -1 &&
        (ship->aiState == kAIStateFightSh ||
         ship->aiState == kAIStateDefRet) &&
        shipData[ship->targetShip].active != 0)
        return;

    if (ship->persType != -1) {
        if (ship->persType == kPersBountyHunter) {
            AIMakeShipAttackPlayer(ship);
            return;
        }
        if ((personData[ship->persType].flags & kPersHoldsGrudge) != 0 &&
#if NOVA_VER <= 10004
            personData[ship->persType].grudge != 0) {
#else
            personData[ship->persType].grudge != 0 &&
            ShipVisibleToShip(shipData, ship)) {
#endif
            AIMakeShipAttackPlayer(ship);
            return;
        }
    }

    if (ship->specialMission != -1 && currentMissionObjectives[ship->specialMission].active != 0) {
        if (currentMissions[ship->specialMission].specialShipBehavior == kShipBehavAttackPlayer &&
            ShipVisibleToShip(shipData, ship)) {
            AIMakeShipAttackPlayer(ship);
            return;
        }
        if (currentMissions[ship->specialMission].specialShipBehavior == kShipBehavProtectPlayer) {
            if (ship->targetShip == 0)
                ship->targetShip = -1;
            if (ship->targetShip == -1) {
                AIFightThreatToPlayer(ship);
                if (ship->targetShip == -1) {
                    ship->aiState = kAIStateProtect;
                    ship->targetStellar = 0;
                }
            }
            return;
        }
    }

    if (AIShipIsOutOfAmmo(ship) == 2)
        return;

    hasDestroying = AIHasDestroyingWeapons(ship);
    for (i = 0; i < kMaxShips; i++) {
        cand[i] = 0;
        strength[i] = 0;
    }
    myStrength = 0;

    if (ship->govt != -1) {
        if ((govtData[ship->govt].flags & kGovtXenophobic) != 0) {
            count = 0;
            for (i = 0; i < kMaxShips; i++) {
                if (IsDying(&shipData[i]))
                    continue;
                if (IsDisabled(&shipData[i]))
                    continue;
                if (!ShipVisibleToShip(&shipData[i], ship))
                    continue;
                if (shipData[i].type == kShipTypeEscapePod)
                    continue;
                if (i == 0) {
                    neverAttacks = govtData[ship->govt].flags & kGovtNeverAttacksPlayer;
                    if (!ShipVisibleToShip(shipData, ship))
                        continue;
                    if (neverAttacks)
                        continue;
                    if (systemData[shipData->curSystem].govt == ship->govt) {
                        if (playerRecord[shipData->curSystem] > 0)
                            continue;
                        if (PlayerBlessedByGovt(ship->govt, kBlessNotAttacked) != 0)
                            continue;
                        cand[i] = 1;
                        count++;
                    } else {
                        if (PlayerBlessedByGovt(ship->govt, kBlessNotAttacked) != 0)
                            continue;
                        cand[i] = 1;
                        count++;
                    }
                } else {
                    if (i == ship->index)
                        continue;
                    if (IsDisabled(&shipData[i]))
                        continue;
                    if (shipData[i].active == 0)
                        continue;
                    if (shipData[i].parentShip == ship->index)
                        continue;
                    if (shipData[i].curSystem != ship->curSystem)
                        continue;
                    if (shipData[i].defenseStellar != -1)
                        continue;
                    if (shipData[i].persType == kPersCaptainHector)
                        continue;
                    if (shipData[i].type == kShipTypeEscapePod)
                        continue;
#if NOVA_VER > 10004
                    if (GovtAllies(ship->govt, shipData[i].govt))
                        continue;
#endif
                    if (!IsShipMyEnemy(ship, &shipData[i]))
                        continue;
                    cand[i] = 1;
                    count++;
                }
            }
            if (count > 0) {
                myStrength = AIShipFriendStrength(ship);
                for (i = 0; i < kMaxShips; i++) {
                    if (cand[i] != 0) {
                        strength[i] = AIShipFriendStrength(&shipData[i]);
                        dx = abs(shipData[i].pos.x - ship->pos.x);
                        dy = abs(shipData[i].pos.y - ship->pos.y);
                        dist[i] = dx * dx + dy * dy;
                    }
                }
                for (i = 0; i < kMaxShips; i++) {
                    if (cand[i] != 0 && strength[i] > myStrength * govtData[ship->govt].maxOdds) {
                        cand[i] = 0;
                        count--;
                    }
                }
            }
            if (count > 0) {
                best = -1;
                for (i = 0; i < kMaxShips; i++) {
                    if (cand[i] != 0) {
                        if (dist[i] < best || best < 0) {
                            best = dist[i];
                            ship->targetShip = i;
                        }
                    }
                }
                if (ship->targetShip == 0)
                    AIMakeShipAttackPlayer(ship);
            }
        } else {
            if (ship->aiType <= kAITypeInterceptor) {
                myStrength = -1;
                for (i = 1; i < kMaxShips; i++) {
                    if (i == ship->index)
                        continue;
                    if (shipData[i].active == 0)
                        continue;
                    if (shipData[i].govt == -1)
                        continue;
                    if (shipData[i].targetShip == -1)
                        continue;
                    if (!(shipData[i].aiState == kAIStateFightSh ||
                          shipData[i].aiState == kAIStateDefRet))
                        continue;
                    if (!GovtAllies(ship->govt, shipData[i].govt))
                        continue;
                    t = shipData[i].targetShip;
                    if (t == 0 || shipData[t].parentShip == 0) {
                        if (PlayerBlessedByGovt(ship->govt, kBlessNotAttacked) != 0)
                            continue;
                    }
#if NOVA_VER > 10004
                    if (!ShipVisibleToShip(&shipData[t], ship))
                        continue;
#endif
                    s = AIShipFriendStrength(&shipData[t]);
                    if (myStrength < 0)
                        myStrength = AIShipFriendStrength(ship);
                    if (s <= myStrength * govtData[ship->govt].maxOdds) {
                        ship->targetShip = t;
                        ship->aiState = kAIStateFightSh;
                        return;
                    }
                }
            }

            inRange = 0;
            enforcesAbroad = govtData[ship->govt].flags & kGovtEnforcesAbroad;
            count = 0;
            fdx = FloatAbs(ship->pos.x - shipData->pos.x);
            fdy = FloatAbs(ship->pos.y - shipData->pos.y);
            range = ship->aggression * kScanRangeStep;
            if (PlayerBlessedByGovt(ship->govt, kBlessNotAttacked) == 0) {
                if (fdx <= range && fdy <= range &&
                    ShipVisibleToShip(shipData, ship) &&
                    !IsDying(shipData))
                    inRange = 1;
            }
            neverAttacks = govtData[ship->govt].flags & kGovtNeverAttacksPlayer;
#if NOVA_VER <= 10004
            if (inRange && !neverAttacks) {
#else
            if (inRange && !neverAttacks && ShipVisibleToShip(shipData, ship)) {
#endif
                if (systemData[shipData->curSystem].govt == ship->govt) {
                    if (playerRecord[shipData->curSystem] < -govtData[ship->govt].crimeTol)
                        cand[0] = 1;
                } else if (systemData[shipData->curSystem].govt >= 0) {
                    if (GovtEnemies(ship->govt, systemData[shipData->curSystem].govt)) {
                        if (playerRecord[shipData->curSystem] > govtData[ship->govt].crimeTol)
                            cand[0] = 1;
                    } else if (GovtAllies(ship->govt, systemData[shipData->curSystem].govt)) {
                        if (playerRecord[shipData->curSystem] < -govtData[ship->govt].crimeTol * 1.5)
                            cand[0] = 1;
                    } else if (enforcesAbroad) {
                        if (playerRecord[shipData->curSystem] < -govtData[ship->govt].crimeTol * 2)
                            cand[0] = 1;
                    }
                } else {
                    if (enforcesAbroad &&
                        playerRecord[shipData->curSystem] <
                            -govtData[ship->govt].crimeTol * 2)
                        cand[0] = 1;
                }
            }

            if (ship->parentShip != 0 && ship->govt != -1 &&
                ship->specialMission == -1 && ship->auxMission == -1 &&
                shipClass[shipData->type].inherentGovt != -1 &&
                GovtEnemies(ship->govt, shipClass[shipData->type].inherentGovt) &&
                Rand(50) == 0 && !IsDying(shipData) &&
                ShipVisibleToShip(shipData, ship))
                cand[0] = 1;

        }
        if (ship->govt != -1 && govtData[ship->govt].iffScrambled != 0)
            cand[0] = 0;

        if (PlayerBlessedByGovt(ship->govt, kBlessNotAttacked) != 0)
            cand[0] = 0;

        bestMass = -1;
        count = 0;
        if (cand[0] != 0)
            count++;
        for (i = 1; i < kMaxShips; i++) {
            if (i == ship->index)
                continue;
            if (!ShipVisibleToShip(&shipData[i], ship))
                continue;
            if (shipData[i].active == 0)
                continue;
            if (!hasDestroying && IsDisabled(&shipData[i]))
                continue;
            if (!IsShipMyEnemy(ship, &shipData[i]))
                continue;
            cand[i] = 1;
            count++;
        }

        if (count > 0) {
            myStrength = AIShipFriendStrength(ship);
            for (i = 0; i < kMaxShips; i++) {
                if (cand[i] != 0) {
                    strength[i] = AIShipFriendStrength(&shipData[i]);
                    dx = abs(shipData[i].pos.x - ship->pos.x);
                    dy = abs(shipData[i].pos.y - ship->pos.y);
                    dist[i] = dx * dx + dy * dy;
                }
            }
            for (i = 0; i < kMaxShips; i++) {
                if (cand[i] != 0) {
                    if (strength[i] > myStrength * govtData[ship->govt].maxOdds) {
                        cand[i] = 0;
                        count--;
                    } else if (ship->hasEscorts != 0) {
                        if (bestMass == -1 || shipClass[shipData[i].type].mass > bestMass)
                            bestMass = shipClass[shipData[i].type].mass;
                    }
                }
            }
        }

        if (count > 0) {
            best = -1;
            for (i = 0; i < kMaxShips; i++) {
                if (cand[i] != 0) {
                    if (dist[i] < best || best < 0) {
                        if (bestMass == -1 || bestMass == shipClass[shipData[i].type].mass) {
                            best = dist[i];
                            ship->targetShip = i;
                        }
                    }
                }
            }
            if (ship->targetShip == 0)
                AIMakeShipAttackPlayer(ship);
        }

        if (ship->targetShip == -1) {
            best = -1;
            for (i = 0; i < kMaxShips; i++) {
                if (i == ship->index)
                    continue;
                if (shipData[i].active == 0)
                    continue;
                if (!ShipVisibleToShip(&shipData[i], ship))
                    continue;
                if (!ExtendedIsThreatToShip(ship, &shipData[i]))
                    continue;
                if (cand[i] == 0) {
                    dx = abs(shipData[i].pos.x - ship->pos.x);
                    dy = abs(shipData[i].pos.y - ship->pos.y);
                    dist[i] = dx * dx + dy * dy;
                }
                if (dist[i] < best || best < 0) {
                    best = dist[i];
                    ship->targetShip = i;
                }
            }
        }

    }

    if (ship->aiType == kAITypeEscort && ship->targetShip == -1) {
        threats = 0;
        count = ship->aggression * kScanRangeStep; /* written only */
        for (i = 1; i < kMaxShips; i++)
            cand[i] = 0;
        for (i = 1; i < kMaxShips; i++) {
            if (shipData[i].active != 0 && i != ship->index
                && i != shipData[ship->parentShip].index
                && ExtendedIsThreatToShip(ship, &shipData[i])
                && shipData[i].curSystem == ship->curSystem) {
                if (cand[i] == 0) {
                    cand[i] = 1;
                    dx = abs(shipData[i].pos.x - ship->pos.x);
                    dy = abs(shipData[i].pos.y - ship->pos.y);
                    dist[i] = dx * dx + dy * dy;
                }
                threats++;
            } else
                cand[i] = 0;
        }
        if (threats > 0) {
            best = -1;
            for (i = 1; i < kMaxShips; i++) {
                if (dist[i] < best || best < 0) { /* BUG: cand[i] is not asked: no threat, dist unset */
                    best = dist[i];
                    ship->targetShip = i;
                    ship->aiState = kAIStateFightSh;
                }
            }
        }
    }
}

/* it attacks the player or a ship of his */
// FUNCTION: EVNOVA 0x0040f6d0
// MAC: _IsThreatToPlayer i386 0x0007f501 ppc 0x00088ff8
Bool IsThreatToPlayer(ShipObj *ship)
{
    if (ship->active != 0 && ship->aiTimer <= 0.0f && !IsDisabled(ship) && ship->targetShip >= 0
            && ship->aiState != kAIStateInspect && ship->aiState != kAIStateRefuel
            && ship->aiState != kAIStateRepair && ship->aiState != kAIStateFlyPr
            && ship->aiState != kAIStateHypPr && ship->aiState != kAIStateGoHome
            && ship->aiState != kAIStateProtect && ship->aiState != kAIStateDestStel) {
        if (ship->targetShip == 0)
            return 1;
        if (ship->targetShip < kMaxShips && shipData[ship->targetShip].parentShip == 0)
            return 1;
    }
    return 0;
}

/* the same, or its escorts do, or a stellar has launched it */
// FUNCTION: EVNOVA 0x0040f780
// MAC: _ExtendedIsThreatToPlayer i386 0x00081b70 ppc 0x0008bba0
Boolean ExtendedIsThreatToPlayer(ShipObj *ship)
{
    short i;

    if (ship->active != 0 && !IsDisabled(ship) && ship->parentShip != 0
            && ship->targetShip != -1 && ShipVisibleToShip(ship, shipData)) {
        if (ship->defenseStellar != -1)
            return 1;
        if (ship->targetShip == 0 && ship->aiTimer <= 0.0f
                && ship->aiState != kAIStateInspect && ship->aiState != kAIStateRefuel
                && ship->aiState != kAIStateRepair && ship->aiState != kAIStateFlyPr
                && ship->aiState != kAIStateHypPr && ship->aiState != kAIStateGoHome
                && ship->aiState != kAIStateProtect && ship->aiState != kAIStateDestStel)
            return 1;
        if (shipData[ship->targetShip].parentShip == 0 && ship->aiTimer <= 0.0f
                && ship->aiState != kAIStateInspect && ship->aiState != kAIStateRefuel
                && ship->aiState != kAIStateRepair && ship->aiState != kAIStateFlyPr
                && ship->aiState != kAIStateHypPr && ship->aiState != kAIStateGoHome
                && ship->aiState != kAIStateProtect && ship->aiState != kAIStateDestStel)
            return 1;
        if (ship->targetShip != -1 && ship->aiTimer <= 0.0f
                && ship->aiState != kAIStateInspect && ship->aiState != kAIStateRefuel
                && ship->aiState != kAIStateRepair && ship->aiState != kAIStateFlyPr
                && ship->aiState != kAIStateHypPr && ship->aiState != kAIStateGoHome
                && ship->aiState != kAIStateProtect && ship->aiState != kAIStateDestStel
                && shipData[ship->targetShip].parentShip == 0)
            return 1;
        for (i = 1; i < kMaxShips; i++) {
            if (shipData[i].parentShip == ship->index && shipData[i].aiTimer <= 0.0f
                    && shipData[i].active != 0 && !IsDisabled(&shipData[i])) {
                if (shipData[i].targetShip == 0
                        /* BUG: ship's state is tested here and below; the escort's is meant */
                        && ship->aiState != kAIStateInspect && ship->aiState != kAIStateRefuel
                        && ship->aiState != kAIStateRepair && ship->aiState != kAIStateFlyPr
                        && ship->aiState != kAIStateHypPr && ship->aiState != kAIStateGoHome
                        && ship->aiState != kAIStateProtect && ship->aiState != kAIStateDestStel)
                    return 1;
                if (shipData[i].targetShip != -1
                        && ship->aiState != kAIStateInspect && ship->aiState != kAIStateRefuel
                        && ship->aiState != kAIStateRepair && ship->aiState != kAIStateFlyPr
                        && ship->aiState != kAIStateHypPr && ship->aiState != kAIStateGoHome
                        && ship->aiState != kAIStateProtect && ship->aiState != kAIStateDestStel
                        && shipData[shipData[i].targetShip].parentShip == 0)
                    return 1;
            }
        }
    }
    return 0;
}

/* other attacks self or a ship that self leads; if other is the player: self attacks him */
// FUNCTION: EVNOVA 0x0040faa0
// MAC: _ExtendedIsThreatToShip i386 0x00081a27 ppc 0x0008ba0c
Boolean ExtendedIsThreatToShip(ShipObj *self, ShipObj *other)
{
    short n;

    if (other->active != 0 && !IsDisabled(other) && other->parentShip != self->index) {
        if (other->index == 0) {
            if (PlayerBlessedByGovt(self->govt, kBlessNotAttacked) != 0)
                return 0;
            return IsThreatToPlayer(self);
        }
        if (other->targetShip == self->index
                && other->aiState != kAIStateInspect && other->aiState != kAIStateRefuel
                && other->aiState != kAIStateRepair && other->aiState != kAIStateFlyPr
                && other->aiState != kAIStateHypPr && other->aiState != kAIStateGoHome
                && other->aiState != kAIStateProtect && other->aiState != kAIStateDestStel)
            return 1;
        for (n = 1; n < kMaxShips; n++) {
            if (shipData[n].active != 0 && self->index == shipData[n].parentShip
                    && other->targetShip == n && n != other->index
                    && other->aiState != kAIStateInspect && other->aiState != kAIStateRefuel
                    && other->aiState != kAIStateRepair && other->aiState != kAIStateFlyPr
                    && other->aiState != kAIStateHypPr && other->aiState != kAIStateGoHome
                    && other->aiState != kAIStateProtect && other->aiState != kAIStateDestStel)
                return 1;
        }
    }
    return 0;
}

/* unused */
// MAC: _IsThreatToShip i386 0x00081faf ppc 0x0008c0c8
Boolean IsThreatToShip(ShipObj *self, ShipObj *other)
{
    if (other->active != 0 && !IsDisabled(other) && other->parentShip != self->index) {
        if (other->index == 0) {
            if (PlayerBlessedByGovt(self->govt, kBlessNotAttacked))
                return 0;
            return IsThreatToPlayer(self);
        }
        if (other->targetShip == self->index
                && other->aiState != kAIStateInspect && other->aiState != kAIStateRefuel
                && other->aiState != kAIStateRepair && other->aiState != kAIStateFlyPr
                && other->aiState != kAIStateHypPr && other->aiState != kAIStateGoHome
                && other->aiState != kAIStateProtect && other->aiState != kAIStateDestStel)
            return 1;
    }
    return 0;
}

// FUNCTION: EVNOVA 0x0040fc00
// MAC: _IsShipThreatened i386 0x00082068 ppc 0x0008c1ac
Boolean IsShipThreatened(ShipObj *ship)
{
    short i;

    if (ship->active != 0 && !IsDisabled(ship)) {
        for (i = 1; i < kMaxShips; i++) {
            /* BUG: tests whether the ship targets itself, not whether shipData[i] targets it */
            if (shipData[i].active != 0 && ship->targetShip == ship->index
                    && i != ship->index
                    && shipData[i].aiState != kAIStateInspect
                    && shipData[i].aiState != kAIStateRefuel
                    && shipData[i].aiState != kAIStateRepair
                    && shipData[i].aiState != kAIStateFlyPr
                    && shipData[i].aiState != kAIStateHypPr
                    && shipData[i].aiState != kAIStateGoHome
                    && shipData[i].aiState != kAIStateProtect)
                return 1;
        }
    }
    return 0;
}

// FUNCTION: EVNOVA 0x0040fca0
// MAC: _IsRefuellingPlayer i386 0x000820fd ppc 0x0008c298
Boolean IsRefuellingPlayer(ShipObj *ship)
{
    if (ship->active != 0) {
        if (!IsDisabled(ship) && ship->targetShip == 0 && ship->aiState == kAIStateRefuel)
            return 1;
    }
    return 0;
}

// FUNCTION: EVNOVA 0x0040fce0
// MAC: _IsRepairingPlayer i386 0x0008213a ppc 0x0008c304
Boolean IsRepairingPlayer(ShipObj *ship)
{
    if (ship->active != 0) {
        if (!IsDisabled(ship) && ship->targetShip == 0 && ship->aiState == kAIStateRepair)
            return 1;
    }
    return 0;
}

// FUNCTION: EVNOVA 0x0040fd20
// MAC: _AIDoesShipLikePlayer i386 0x00082177 ppc 0x0008c370
Boolean AIDoesShipLikePlayer(ShipObj *ship)
{
    Boolean xenophobe;
    Boolean enforcesAbroad;

    if (ExtendedIsThreatToPlayer(ship))
        return 0;
    if (ship->parentShip == 0)
        return 1;
    if (PlayerBlessedByGovt(ship->govt, kBlessNotAttacked) != 0)
        return 1;

    if (ship->specialMission != -1) {
        if (currentMissionObjectives[ship->specialMission].active != 0) {
            if (currentMissions[ship->specialMission].specialShipGoal != kMissionGoalEscort
                    && currentMissions[ship->specialMission].specialShipGoal != kMissionGoalObserve)
                return 0;
            if (currentMissions[ship->specialMission].specialShipBehavior != -1) {
                if (currentMissions[ship->specialMission].specialShipBehavior == kShipBehavProtectPlayer)
                    return 1;
                if (currentMissions[ship->specialMission].specialShipBehavior == kShipBehavAttackPlayer)
                    return 0;
            }
        }
    } else if (ship->govt != -1) {
        xenophobe = govtData[ship->govt].flags & kGovtXenophobic;
        enforcesAbroad = govtData[ship->govt].flags & kGovtEnforcesAbroad;
        if (xenophobe) {
            if (ship->govt == systemData[shipData[0].curSystem].govt) {
                if (playerRecord[shipData[0].curSystem]
                        > govtData[systemData[shipData[0].curSystem].govt].crimeTol)
                    return 1;
            } else if (systemData[shipData[0].curSystem].govt >= 0) {
                if (playerRecord[shipData[0].curSystem]
                        > govtData[systemData[shipData[0].curSystem].govt].crimeTol)
                    return 0;
            } else {
                if (playerRecord[shipData[0].curSystem] > govtData[0].crimeTol) /* BUG: ship->govt's is meant */
                    return 0;
            }
        }

        if (systemData[shipData[0].curSystem].govt >= 0) {
            if (GovtAllies(systemData[shipData[0].curSystem].govt, ship->govt)) {
                if (playerRecord[shipData[0].curSystem]
                        >= -govtData[systemData[shipData[0].curSystem].govt].crimeTol)
                    return 1;
            } else if (GovtEnemies(systemData[shipData[0].curSystem].govt, ship->govt)) {
                if (playerRecord[shipData[0].curSystem]
                        < -govtData[systemData[shipData[0].curSystem].govt].crimeTol)
                    return 1;
            } else if (enforcesAbroad) {
                if (playerRecord[shipData[0].curSystem]
                        >= -govtData[systemData[shipData[0].curSystem].govt].crimeTol)
                    return 1;
            } else {
                return 1;
            }
        } else {
            if (enforcesAbroad) {
                if (playerRecord[shipData[0].curSystem] >= -govtData[ship->govt].crimeTol)
                    return 1;
            } else {
                return 1;
            }
        }

        if (govtData[ship->govt].iffScrambled != 0)
            return 1;
    } else {
        return 1;
    }
    return 0;
}

// FUNCTION: EVNOVA 0x00410060
// MAC: _IsPlayerThreatened i386 0x00082442 ppc 0x0008c6b0
Bool IsPlayerThreatened(void)
{
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    int i;
    ShipObj *ship;

    ship = &shipData[1];
    i = kMaxShips - 1;
    do {
        if (IsThreatToPlayer(ship))
            return 1;
        ship++;
    } while (--i);
#else
    short i;

    for (i = 1; i < kMaxShips; i++) {
        if (IsThreatToPlayer(&shipData[i]))
            return 1;
    }
#endif
    return 0;
}

/* one of the ships that threaten him is an enemy of ship's government */
// FUNCTION: EVNOVA 0x004100a0
// MAC: _IsPlayerThreatenedByMyEnemy i386 0x00082483 ppc 0x0008c71c
Boolean IsPlayerThreatenedByMyEnemy(ShipObj *ship)
{
    short i;

    for (i = 1; i < kMaxShips; i++) {
        if (shipData[i].active != 0 && i != ship->index
            && ExtendedIsThreatToPlayer(&shipData[i])
            && IsShipMyEnemy(ship, &shipData[i]))
            return 1;
    }
    return 0;
}

/* likewise for any ship; true also when that ship threatens the player */
// FUNCTION: EVNOVA 0x00410110
// MAC: _IsShipThreatenedByMyEnemy i386 0x000824f6 ppc 0x0008c7c0
Boolean IsShipThreatenedByMyEnemy(ShipObj *ship, ShipObj *me)
{
    short i;

    if (ship->index == 0)
        return IsPlayerThreatenedByMyEnemy(me);
    if (ExtendedIsThreatToPlayer(ship))
        return 1;
    for (i = 1; i < kMaxShips; i++) {
        if (shipData[i].active == 0 || i == me->index || i == ship->index)
            continue;
        if (ExtendedIsThreatToShip(&shipData[i], ship) && IsShipMyEnemy(me, &shipData[i]))
            return 1;
    }
    return 0;
}

/* by their governments */
// FUNCTION: EVNOVA 0x004101d0
// MAC: _IsShipMyEnemy i386 0x0008196c ppc 0x0008b93c
Boolean IsShipMyEnemy(ShipObj *ship, ShipObj *other)
{
    if (ship->index == other->index)
        return 0;
    if (ship->active == 0 || other->active == 0)
        return 0;
    if (other->persType == kPersCaptainHector)
        return 0;
    if (ship->govt != -1 && other->govt != -1) {
        if (ship->govt == other->govt)
            return 0;
        if (GovtEnemies(ship->govt, other->govt)
                || ((govtData[other->govt].flags & kGovtXenophobic) != 0
                    && !GovtAllies(ship->govt, other->govt)))
            return 1;
    }
    return 0;
}

// FUNCTION: EVNOVA 0x004102b0
// MAC: _IsShipFightingMe i386 0x000827fa ppc 0x0008cb68
Boolean IsShipFightingMe(ShipObj *ship, ShipObj *other)
{
    if (ship->targetShip == other->index && ship->aiState == kAIStateFightSh)
        return 1;
    return 0;
}

/* warships that are at peace with the victim turn on its attacker */
// FUNCTION: EVNOVA 0x004102e0
// MAC: _DoGoodSamaritan i386 0x00082823 ppc 0x0008cb94
void DoGoodSamaritan(ShipObj *victim, ShipObj *attacker)
{
    short i;
    Boolean allied;
    Boolean enforcesAbroad;
    Boolean help;
    Boolean xenophobe;

    if (victim == NULL || attacker == NULL)
        return;
    if (victim->persType == kPersCaptainHector || attacker->persType == kPersBountyHunter)
        return;
    if (victim->govt >= 0 && victim->govt < kMaxGovts &&
        (govtData[victim->govt].flags & kGovtAlwaysDisabled))
        return;

    help = 0;
    for (i = 1; i < kMaxShips; i++) {
        if (!(shipData[i].aiType == kAITypeWarship || shipData[i].aiType == kAITypeInterceptor))
            continue;
        if (shipData[i].aiState == kAIStateFightSh)
            continue;
        if (shipData[i].persType != kPersCaptainHector)
            help = 1;
        else
            help = 0;
        if (IsShipMyEnemy(&shipData[i], victim))
#if NOVA_VER <= 10001
            return;
#else
            continue;
#endif
        if (shipData[i].govt != -1 && victim->govt != -1) {
            if (GovtEnemies(shipData[i].govt, victim->govt))
                help = 0;
            xenophobe = govtData[victim->govt].flags & kGovtXenophobic;
            if (xenophobe && victim->govt != shipData[i].govt)
                help = 0;
            enforcesAbroad = govtData[shipData[i].govt].flags & kGovtEnforcesAbroad;
            allied = 0;
            if (attacker->index == 0 || attacker->parentShip == 0) {
                if (PlayerBlessedByGovt(shipData[i].govt, kBlessNotAttacked))
                    help = 0;
            }
            if (GovtAllies(shipData[i].govt, victim->govt))
                allied = 1;
            if (GovtAllies(victim->govt, shipData[i].govt))
                allied = 1;
            if (!enforcesAbroad && !allied)
                help = 0;
            if (GovtAllies(shipData[i].govt, attacker->govt))
                help = 0;
        }
        if (shipData[i].govt != -1 && victim->govt == -1) {
            enforcesAbroad = govtData[shipData[i].govt].flags & kGovtEnforcesAbroad;
            if (!enforcesAbroad)
                help = 0;
        }
        if (victim->govt != -1) {
            if (govtData[victim->govt].flags & kGovtAlwaysDisabled)
                help = 0;
            if (govtData[victim->govt].flags & kGovtIgnoredByNosy)
                help = 0;
        }
        if (shipData[i].govt == -1) {
            if (victim->govt != -1) {
                xenophobe = govtData[victim->govt].flags & kGovtXenophobic;
                if (xenophobe)
                    help = 0;
            }
        }
#if NOVA_VER > 10001
        if (shipData[i].parentShip != -1) {
            if (attacker->index == shipData[i].parentShip)
                help = 0;
            else if (attacker->index == shipData[shipData[i].parentShip].parentShip)
                help = 0;
        }
#endif
        if (help) {
            shipData[i].aiState = kAIStateFightSh;
            shipData[i].targetShip = attacker->index;
        }
    }
}

// FUNCTION: EVNOVA 0x00410670
// MAC: _AIMakeShipLeave i386 0x0007e2b0 ppc 0x00087eb8
void AIMakeShipLeave(ShipObj *ship)
{
    ship->aiState = kAIStateHypOut;
    if (ship->jumpTimer < 0.0f)
        ship->jumpTimer = 0.0f;
    ship->targetShip = -1;
    ship->jumpTick = ReadTick();
}

// FUNCTION: EVNOVA 0x004106b0
// MAC: _AIMakeShipJumpWithParent i386 0x00082bb6 ppc 0x0008ced0
void AIMakeShipJumpWithParent(ShipObj *ship)
{
    ship->aiState = kAIStateHypPr;
    ship->grudge = 0;
    ship->targetShip = -1;
    if (ship->jumpTimer <= 0.0f) {
        ship->jumpTimer = 1.0f;
        ship->jumpTick = ReadTick();
    }
}

// FUNCTION: EVNOVA 0x00410700
// MAC: _AIMakeShipAttackPlayer i386 0x00089c3e ppc 0x000950b0
void AIMakeShipAttackPlayer(ShipObj *ship)
{
    if (!ExtendedIsThreatToPlayer(ship) && ship->persType != -1
        && ship->specialMission == -1
        && (personData[ship->persType].flags & kPersQuoteOnAttack) != 0
#if NOVA_VER <= 10000
        && !IsDisabled(ship)) {
#else
        && !IsDisabled(ship) && !IsDying(shipData)) {
#endif
        offeringShipIndex = ship->index;
        commCount = -1;
        ShowPersonHailQuote(personData[ship->persType].hailQuote);
#if NOVA_VER > 10000
        ship->hailed = 1;
#endif
        offeringShipIndex = -1;
    }
    if (AIIsShipJumping(ship))
        ship->aiSubstate = kSubLoJack;
    ship->aiState = kAIStateFightSh;
    ship->targetStellar = -1;
    ship->targetShip = 0;
}

/* takes a ship that threatens the player for its target, at random */
// FUNCTION: EVNOVA 0x004107e0
// MAC: _AIFightThreatToPlayer i386 0x0008183c ppc 0x0008b7cc
void AIFightThreatToPlayer(ShipObj *ship)
{
    short i;
    short count;

    count = 0;
    for (i = 1; i < kMaxShips; i++) {
        if (i != ship->index && i != 0
                && !IsDisabled(&shipData[i]) && !IsDying(&shipData[i])
                && shipData[i].curSystem == ship->curSystem
                && IsThreatToPlayer(&shipData[i]))
            count++;
    }
    if (count > 0) {
        for (;;) {
            i = Rand(kMaxShips - 1) + 1;
            if (i != ship->index && i != 0
                    && !IsDisabled(&shipData[i]) && !IsDying(&shipData[i])
                    && shipData[i].curSystem == ship->curSystem
                    && IsThreatToPlayer(&shipData[i]))
                break;
        }
        ship->targetStellar = -1;
        ship->targetShip = i;
        ship->aiState = kAIStateFightSh;
    } else {
        ship->targetShip = -1;
    }
}

/* likewise for the ship it escorts */
// FUNCTION: EVNOVA 0x00410900
// MAC: _AIFightThreatToParent i386 0x00081de6 ppc 0x0008becc
void AIFightThreatToParent(ShipObj *ship)
{
    short i;
    short count;

    count = 0;
    for (i = 0; i < kMaxShips; i++) {
        if (i != ship->index && i != ship->parentShip
                && !IsDisabled(&shipData[i])
                && shipData[i].curSystem == ship->curSystem) {
            if (i != 0) {
                if (ship->parentShip == 0) {
                    if (ExtendedIsThreatToPlayer(&shipData[i]))
                        count++;
                } else if (ExtendedIsThreatToShip(&shipData[ship->parentShip], &shipData[i])) {
                    count++;
                }
            } else if (ExtendedIsThreatToPlayer(&shipData[ship->parentShip])) {
                count++;
            }
        }
    }
    if (count > 0) {
        for (;;) {
            i = Rand(kMaxShips);
            if (i == ship->index || i == ship->parentShip
                    || !shipData[i].active
                    || shipData[i].curSystem != ship->curSystem
                    || IsDisabled(&shipData[i]))
                continue;
            if (i != 0) {
                if (ship->parentShip == 0) {
                    if (ExtendedIsThreatToPlayer(&shipData[i])) {
                        ship->targetStellar = -1;
                        ship->targetShip = i;
                        ship->aiState = kAIStateFightSh;
                        break;
                    }
                } else if (ExtendedIsThreatToShip(&shipData[ship->parentShip], &shipData[i])) {
                    ship->targetStellar = -1;
                    ship->targetShip = i;
                    ship->aiState = kAIStateFightSh;
                    break;
                }
            } else if (ExtendedIsThreatToPlayer(&shipData[ship->parentShip])) {
                ship->targetStellar = -1;
                ship->targetShip = 0;
                ship->aiState = kAIStateFightSh;
                break;
            }
        }
    } else {
        ship->targetShip = -1;
    }
}

/* unused */
// MAC: _AIMakeShipAttackShip i386 0x00082c44 ppc 0x0008cf84
void AIMakeShipAttackShip(ShipObj *ship, ShipObj *target)
{
    ship->aiState = kAIStateFightSh;
    ship->targetShip = target->index;
}

/* unused */
// MAC: _AIMakeShipWait i386 0x00082c63 ppc 0x0008cf9c
void AIMakeShipWait(ShipObj *ship)
{
    ship->aiState = kAIStateWait;
    ship->targetShip = -1;
    ship->targetStellar = -1;
}

/* only those whose target is the player himself */
// FUNCTION: EVNOVA 0x00410b00
// MAC: _AIFightEnemyThreatToPlayer i386 0x00082c80 ppc 0x0008cfb8
void AIFightEnemyThreatToPlayer(ShipObj *ship)
{
    short count;
    short i;

    count = 0;
    for (i = 1; i < kMaxShips; i++) {
        if (i != ship->index && i != 0
                && !IsDisabled(&shipData[i]) && !IsDying(&shipData[i])
                && shipData[i].targetShip == 0
                && (shipData[i].aiState == kAIStateFightSh
                    || shipData[i].aiState == kAIStateDefRet)
                && shipData[i].curSystem == ship->curSystem)
            count++;
    }
    if (count > 0) {
        for (;;) {
            i = Rand(kMaxShips - 1) + 1;
            if (i != ship->index && i != 0
                    && !IsDisabled(&shipData[i]) && !IsDying(&shipData[i])
                    && shipData[i].targetShip == 0
                    && (shipData[i].aiState == kAIStateFightSh
                        || shipData[i].aiState == kAIStateDefRet)
                    && shipData[i].curSystem == ship->curSystem)
                break;
        }
        ship->targetShip = i;
        ship->aiState = kAIStateFightSh;
    } else {
        ship->targetShip = -1;
    }
}

// FUNCTION: EVNOVA 0x00410c30
// MAC: _AIMakeShipRefuelPlayer i386 0x00082dbb ppc 0x0008d150
void AIMakeShipRefuelPlayer(ShipObj *ship)
{
    ship->grudge = 0;
    ship->jumpTimer = 0.0f;
    ship->targetShip = 0;
    ship->aiState = kAIStateRefuel;
    ship->aiSubstate = kSubLoJack;
    ship->aiTimer = -1.0f;
}

// FUNCTION: EVNOVA 0x00410c70
// MAC: _AIMakeShipRepairPlayer i386 0x00082df2 ppc 0x0008d184
void AIMakeShipRepairPlayer(ShipObj *ship)
{
    ship->grudge = 0;
    ship->jumpTimer = 0.0f;
    ship->targetShip = 0;
    ship->aiState = kAIStateRepair;
    ship->aiSubstate = kSubLoJack;
    ship->aiTimer = -1.0f;
}

// FUNCTION: EVNOVA 0x00410cb0
// MAC: _AIMakeFighterReturn i386 0x00082e29 ppc 0x0008d1b8
void AIMakeFighterReturn(ShipObj *ship)
{
    ship->targetShip = -1;
    ship->targetStellar = ship->parentShip;
    ship->aiState = kAIStateGoHome;
    ship->aiSubstate = kSubLoJack;
}

// FUNCTION: EVNOVA 0x00410ce0
// MAC: _AIIsFighterReturning i386 0x00082e54 ppc 0x0008d1e0
Boolean AIIsFighterReturning(ShipObj *ship)
{
    if (ship->aiType == kAITypeFighter && ship->aiState == kAIStateGoHome)
        return 1;
    return 0;
}

// FUNCTION: EVNOVA 0x00410d10
// MAC: _AIMakeEscortFlyInForm i386 0x00089b8e ppc 0x00094fe8
void AIMakeEscortFlyInForm(ShipObj *ship)
{
    short i;

    ship->targetShip = -1;
    ship->targetStellar = ship->parentShip;
    if (ship->aiType == kAITypeFighter)
        ship->aiState = kAIStateFlyPr;
    else if (ship->parentShip == 0)
        ship->aiState = kAIStateProtect;
    else
        ship->aiState = kAIStateFlyPr;
    for (i = 1; i < kMaxShips; i++) {
        if (shipData[i].active != 0 && i != ship->index
            && ship->index == shipData[i].parentShip
            && shipData[i].aiType == kAITypeFighter)
            AIMakeFighterReturn(&shipData[i]);
    }
}

// FUNCTION: EVNOVA 0x00410dd0
// MAC: _AIMakeShipStopJumping i386 0x00082e77 ppc 0x0008d208
void AIMakeShipStopJumping(ShipObj *ship)
{
    if (ship->aiState != kAIStateRefuel && ship->aiState != kAIStateRepair) {
        ship->aiState = kAIStateHiJack;
        ship->aiSubstate = kSubLoJack;
    }
    ship->targetStellar = -1;
    ship->jumpTimer = 0.0f;
    ship->thrust = 0.0f;
    ship->speedLimit = 0.0f;
}

// FUNCTION: EVNOVA 0x00410e20
// MAC: _AIMakeShipJumpIn i386 0x00082ebb ppc 0x0008d248
void AIMakeShipJumpIn(ShipObj *ship)
{
    ship->aiState = kAIStateJumpIn;
    ship->jumpTimer = kJumpingIn;
    ship->foldDir = 1;
    ship->foldSet = 0;
    ship->frameTimer = -Rand(10);
    ship->weapGlow = 0;
}

// FUNCTION: EVNOVA 0x00410e80
// MAC: _AIIsShipJumping i386 0x00082bf9 ppc 0x0008cf40
Boolean AIIsShipJumping(ShipObj *ship)
{
    if (ship->aiState == kAIStateHypOut || ship->aiState == kAIStateHypPr
        || ship->aiState == kAIStateDefRet) {
        if (ship->aiSubstate == kSubHypJmp || ship->aiSubstate == kSubJmpPar)
            return 1;
    }
    return 0;
}

// FUNCTION: EVNOVA 0x00410ec0
// MAC: _AIIsShipJumpingIn i386 0x00082f12 ppc 0x0008d2d4
Boolean AIIsShipJumpingIn(ShipObj *ship)
{
    if (ship->aiState == kAIStateJumpIn)
        return 1;
    return 0;
}

/* unused */
// MAC: _IsShipDocking i386 0x00082f28 ppc 0x0008d2ec
Boolean IsShipDocking(ShipObj *ship)
{
    return ship->aiState == kAIStateGoHome;
}

/* unused */
// MAC: _IsShipInForm i386 0x00082f3e ppc 0x0008d304
Boolean IsShipInForm(ShipObj *ship)
{
    return ship->aiState == kAIStateFlyPr;
}

// FUNCTION: EVNOVA 0x00410ee0
// MAC: _IsShipInCloseForm i386 0x00082f54 ppc 0x0008d31c
Boolean IsShipInCloseForm(ShipObj *ship)
{
    if (ship->aiSubstate == kSubFormFly)
        return 1;
    return 0;
}

// FUNCTION: EVNOVA 0x00410f00
// MAC: _IsShipAttacking i386 0x00082f6a ppc 0x0008d334
Boolean IsShipAttacking(ShipObj *ship)
{
    if (ship->aiState == kAIStateFightSh)
        return 1;
    return 0;
}

/* unused */
// MAC: _IsShipRetreating i386 0x00082f80 ppc 0x0008d34c
Boolean IsShipRetreating(ShipObj *ship)
{
    return ship->aiState == kAIStateDefRet;
}

/* unused */
// MAC: _IsShipWaiting i386 0x00082f96 ppc 0x0008d364
Boolean IsShipWaiting(ShipObj *ship)
{
    return ship->aiState == kAIStateWait;
}

/* the target runs away as fast, beyond every missile */
// FUNCTION: EVNOVA 0x00410f20
// MAC: _AIEvalHopelessChase i386 0x00080ea9 ppc 0x0008ad04
Boolean AIEvalHopelessChase(ShipObj *ship)
{
    FloatPoint zero;
    FloatPoint delta;
    short drift;
    short bearing;
    short i;
    short found;
    float range;
    float absDistSq;

    if (ship->targetShip == -1)
        return 0;
    if (ship->curSystem != shipData[ship->targetShip].curSystem || !shipData[ship->targetShip].active)
        return 0;
    if (shipData[ship->targetShip].index != 0 && shipData[ship->targetShip].aiState != kAIStateDefRet)
        return 0;
    if (shipClass[ship->type].mass < kMediumShipMass)
        return 0;

    zero.x = zero.y = 0;
    delta.x = shipData[ship->targetShip].vel.x - ship->vel.x;
    delta.y = shipData[ship->targetShip].vel.y - ship->vel.y;
    if (FloatAbs(delta.x) <= kStandStill && FloatAbs(delta.y) <= kStandStill)
        return 0;

    drift = CalcInterceptAngle(&zero, &delta);
    bearing = CalcInterceptAngle(&shipData[ship->targetShip].pos, &ship->pos);
    if (abs(drift - bearing) < kQuarterCircle) /* BUG: the difference does not wrap at 360 */
        return 0;

    found = -1;

    absDistSq = FloatAbs(XYFloatSquaredDist(&ship->pos, &shipData[ship->targetShip].pos));
    for (i = 0; i < kMaxWeapTypes; i++) {
        if (ship->weap[i].count > 0
                && (ship->weap[i].ammo > 0 || ship->weap[i].ammo == -1)
                && weaponStats[i].guidance == kGuidanceHoming
                && SuitableMissileType(i, &shipData[ship->targetShip])
                && WeaponHasAmmo(ship, i)) {
#if NOVA_VER <= 10004
            range = kAIShotLifeScale * (weaponStats[i].speed100 * weaponStats[i].lifetime);
#else
            range = weaponStats[i].totalRange;
#endif
            if (range * range >= absDistSq * 0.8) {
                found = i;
                break;
            }
        }
    }

    if (found == -1) {
        if (shipClass[ship->type].maxSpeed > shipClass[shipData[ship->targetShip].type].maxSpeed)
            return 0;
        return 1;
    } else {
        if (shipClass[ship->type].maxSpeed >= shipClass[shipData[ship->targetShip].type].maxSpeed)
            return 0;
        return 1;
    }
}

// FUNCTION: EVNOVA 0x00411270
// MAC: _AIIsShipBusy i386 0x00082fac ppc 0x0008d37c
Boolean AIIsShipBusy(ShipObj *ship)
{
    if (ship->aiState != kAIStateHiJack && ship->aiState != kAIStateHypOut
        && ship->aiState != kAIStateGoStel
            && ship->aiState != kAIStateGoHGate && ship->aiState != kAIStateInspect)
        return 1;
    return 0;
}

// FUNCTION: EVNOVA 0x004112a0
// MAC: _AIIsShipLeaving i386 0x00082fe5 ppc 0x0008d3b8
Boolean AIIsShipLeaving(ShipObj *ship)
{
    if (ship->aiState == kAIStateHypOut)
        return 1;
    return 0;
}

/* only words, to a player it likes */
// FUNCTION: EVNOVA 0x004112c0
// MAC: _AICallForHelp i386 0x00082ffb ppc 0x0008d3d0
void AICallForHelp(ShipObj *ship)
{
    char msg[255];
    char name[256];

    if (ship->persType != -1)
        return;
    if (ship->govt != -1 && (govtData[ship->govt].flags2 & kGovtSilent))
        return;
    if (shipClass[ship->type].inherentGovtB != -1
            && (govtData[shipClass[ship->type].inherentGovtB].flags2 & kGovtSilent))
        return;
    if (commCount <= 0 && AIDoesShipLikePlayer(ship)
            && !ExtendedIsThreatToShip(ship, shipData)
            && !IsDying(shipData) && !ShipIsCloaked(ship)) {
        PlaySound(beepSnd[kBeepMessage], 1, gSoundVolume, gSoundVolume);
        strncpy(name, (char *)shipClass[ship->type].name, 63);
        if (ship->specialMission != -1) {
            if (currentMissions[ship->specialMission].shipName[0] > 0)
                strncpy(name, currentMissions[ship->specialMission].shipName, 63);
        } else if (ship->persType != -1) { /* unreachable: such a ship returned above */
            strncpy(name, personData[ship->persType].name, 63);
        } else {
            strncpy(name, (char *)shipClass[ship->type].name, 63);
        }
        PtoCstr((unsigned char *)name);
        strcpy(msg, name);
        strcat(msg, kSpeakerColon);
        pstrcpy((unsigned char *)name, shipHelpRequests[Rand(kHelpCount)]);
        PtoCstr((unsigned char *)name);
        strcat(msg, name);
        CtoPstr(msg);
        DisplayComm(msg, kCommFrames, 0, kCommTextSize, &rgbWhite, 0, 0);
    }
}

/* unused */
// MAC: _IsShipScanningPlayer i386 0x00083258 ppc 0x0008d638
Boolean IsShipScanningPlayer(ShipObj *ship)
{
    if (ship->active != 0 && ship->aiState == kAIStateInspect && ship->targetShip == 0
            && WithinSquare(ship->pos, shipData->pos, kScanRange))
        return 1;
    return 0;
}

/* turrets alone, on the way */
// FUNCTION: EVNOVA 0x00411540
// MAC: _AIEscortFireUnprovoked i386 0x00080e4f ppc 0x0008ac68
void AIEscortFireUnprovoked(ShipObj *ship)
{
    if (ship->aiType < kAITypeFighter)
        return;
    if (ship->targetShip != -1) {
        if (shipData[ship->targetShip].active != 0 && !IsDisabled(&shipData[ship->targetShip]))
            AIFireTurret(ship);
        else
            ship->targetShip = -1;
    }
}

// FUNCTION: EVNOVA 0x004115a0
// MAC: _AIIsShipAttemptingDisable i386 0x000832e6 ppc 0x0008d6ec
Boolean AIIsShipAttemptingDisable(ShipObj *ship)
{
    if (ship->aiState == kAIStatePlunder)
        return 1;
    return 0;
}

/* unused */
// MAC: _AIPlunderIfPossible i386 0x000832fc ppc 0x0008d704
void AIPlunderIfPossible(ShipObj *ship)
{
    short target;

    target = ship->targetShip;
    if (target >= 0 && ship->govt != -1
            && (govtData[ship->govt].flags & kGovtPlunders) != 0
            && shipClass[ship->type].crew > 0
            && (target == 0 || (shipData[target].aiType <= kAITypeBraveTrader
                                && shipData[target].specialMission == -1
                                && shipData[target].boarded == 0)))
        ship->aiState = kAIStatePlunder;
}

// FUNCTION: EVNOVA 0x004115c0
// MAC: _AIMakeShipStopRefuelling i386 0x0008339b ppc 0x0008d7b8
void AIMakeShipStopRefuelling(ShipObj *ship)
{
    if (ship->aiState == kAIStateRefuel || ship->aiState == kAIStateRepair) {
        ship->targetStellar = -1;
        ship->targetShip = -1;
        ship->aiTimer = 0.0f;
        ship->aiState = kAIStateHiJack;
        ship->aiSubstate = kSubLoJack;
    }
}

#define kRangeSlack          32

/* weapType -1: with any gun of the ship's type */
// FUNCTION: EVNOVA 0x00411600
// MAC: _AIInGunRange i386 0x0007f9d5 ppc 0x000895dc
Boolean AIInGunRange(ShipObj *me, ShipObj *target, short weapType)
{
    int32_t distSq;
    int32_t dx;
    int32_t dy;
    int32_t range;
    int32_t i;

    dx = abs(me->pos.x - target->pos.x);
    dy = abs(me->pos.y - target->pos.y);
    distSq = dx * dx + dy * dy;
    if (weapType == -1) {
        for (i = 0; i < kMaxWeapTypes; i++) {
            if (weaponStats[i].guidance <= kGuidanceRearQuad && shipClass[me->type].weapCount[i] > 0) {
                if (weaponStats[i].guidance == kGuidanceBeam
                    || weaponStats[i].guidance == kGuidanceTurretBeam)
                    range = weaponStats[i].beamLength + kRangeSlack;
                else
#if NOVA_VER <= 10004
                    range = weaponStats[i].lifetime * weaponStats[i].speed100 + kRangeSlack;
#else
                    range = weaponStats[i].totalRange + kRangeSlack;
#endif
                range *= range;
                if (distSq <= range)
                    return 1;
            }
        }
    } else {
        if (weaponStats[weapType].guidance == kGuidanceBeam
            || weaponStats[weapType].guidance == kGuidanceTurretBeam)
            range = weaponStats[weapType].beamLength + kRangeSlack;
        else
#if NOVA_VER <= 10004
            range = weaponStats[weapType].lifetime * weaponStats[weapType].speed100 + kRangeSlack;
#else
            range = weaponStats[weapType].totalRange + kRangeSlack;
#endif
        range *= range;
        if (distSq <= range)
            return 1;
    }
    return 0;
}

#define kMinShieldWeight        0.25
#define kMaxShieldWeight        1.0

/* ship and its friends here, weighted by their shields */
// FUNCTION: EVNOVA 0x00411800
// MAC: _AIShipFriendStrength i386 0x000825a8 ppc 0x0008c89c
short AIShipFriendStrength(ShipObj *ship)
{
    short i;
    short strength;
    short total;
    float ratio;
    float cap;

    cap = ShipShieldCapacity(ship);
    if (cap > 0.0f)
        ratio = ship->shield / cap;
    else
        ratio = ship->shield;
    if (ratio > kMaxShieldWeight)
        ratio = kMaxShieldWeight;
    if (ratio < kMinShieldWeight)
        ratio = kMinShieldWeight;
    total = ratio * shipClass[ship->type].strength;

    for (i = 0; i < kMaxShips; i++) {
        if (i != ship->index && shipData[i].active != 0 && !IsDying(&shipData[i])) {
            strength = 0;
            if (shipData[i].parentShip == ship->index) {
                strength = shipClass[shipData[i].type].strength;
            } else if (ship->index == 0) {
                if (GovtAllies(shipClass[ship->type].inherentGovt, shipData[i].govt))
                    strength = shipClass[shipData[i].type].strength;
            } else if (GovtAllies(ship->govt, shipData[i].govt)) {
                strength = shipClass[shipData[i].type].strength;
            }

            cap = ShipShieldCapacity(&shipData[i]);
            if (cap > 0.0f) /* BUG: without shields ratio keeps the last ship's value */
                ratio = shipData[i].shield / cap;
            if (ratio > kMaxShieldWeight)
                ratio = kMaxShieldWeight;
            if (ratio < kMinShieldWeight)
                ratio = kMinShieldWeight;
            if (strength > 0 && IsShipThreatenedByMyEnemy(&shipData[i], ship))
                strength *= 2;
            total += strength * ratio;
        }
    }
    return total;
}

/* false: it leads the swarm or belongs to none */
// FUNCTION: EVNOVA 0x00411ae0
// MAC: _AIDoSwarming i386 0x00080250 ppc 0x00089f54
Boolean AIDoSwarming(ShipObj *ship)
{
#if NOVA_VER <= 10000
    if ((shipClass[ship->type].flags2 & kShipSwarms) == 0)
#else
    if ((shipClass[ship->type].flags2 & kShipSwarms) == 0 || ship->defenseStellar != -1)
#endif
        return 0;
    if (ship->swarmLeader > 0 && ship->swarmLeader != ship->parentShip) {
        ship->aiSubstate = kSubChaseSwarm;
        return 1;
    }
    return 0;
}

/* true for a ship outside any swarm too */
// FUNCTION: EVNOVA 0x00411b40
// MAC: _AIVerifySwarmLeader i386 0x0007e2fe ppc 0x00087f2c
Boolean AIVerifySwarmLeader(ShipObj *ship)
{
    short leader;

    if ((shipClass[ship->type].flags2 & kShipSwarms) == 0)
        return 1;
    if (ship->swarmLeader >= 1 && ship->swarmLeader < ship->index) {
        leader = ship->swarmLeader;
        if (shipData[leader].active != 0
            && (shipClass[shipData[leader].type].flags2 & kShipSwarms) != 0
            && ship->targetShip == shipData[leader].targetShip
            && ((shipData[leader].govt == ship->govt && ship->govt != -1)
                || (shipData[leader].parentShip == ship->parentShip
                    && ship->parentShip != -1)))
            return 1;
    }
    return 0;
}

/* the first ship of the swarm in shipData[]; -1: this one leads */
// FUNCTION: EVNOVA 0x00411c20
// MAC: _AIFindSwarmLeader i386 0x0007e39e ppc 0x00087ffc
short AIFindSwarmLeader(ShipObj *ship)
{
    short i;

    ship->swarmLeader = -1;
    for (i = 1; i < ship->index; i++) {
        if (shipData[i].active != 0
            && (shipClass[shipData[i].type].flags2 & kShipSwarms) != 0
            && ship->targetShip == shipData[i].targetShip
            && ((shipData[i].govt == ship->govt && ship->govt != -1)
                || (shipData[i].parentShip == ship->parentShip
                    && ship->parentShip != -1))) {
            ship->swarmLeader = i;
            return i;
        }
    }
    return -1;
}

#define kCloakDistance          165.0f

// FUNCTION: EVNOVA 0x00411d00
// MAC: _AIHandleCloaking i386 0x000833e1 ppc 0x0008d7f4
void AIHandleCloaking(ShipObj *ship)
{
    Boolean wantCloak;
    Boolean found;
    short i;
    short usage;

    if (!HasCloak(ship) || IsDisabled(ship)) {
        if (ship->cloak > 0.0f)
            DoShipUncloak(ship);
        return;
    }
    usage = CloakFuelUsage(ship);
    if (usage > 0 && ship->fuel <= 0.0f) {
        DoShipUncloak(ship);
        return;
    }
    usage = CloakShieldUsage(ship);
    if (usage > 0 && ship->shield <= 0.0f) {
        DoShipUncloak(ship);
        return;
    }

    wantCloak = 0;
    if (shipClass[ship->type].flags2 & kShipCloaksToReload) {
        found = 0;
        for (i = 0; i < kMaxWeapTypes; i++) {
            if (ship->weap[i].count > 0 && ship->weap[i].reloadTimer > weaponStats[i].reload) {
                found = 1;
                break;
            }
        }
        if (found)
            wantCloak = 1;
    }
    if (shipClass[ship->type].flags2 & kShipCloaksToFlee) {
        if (ship->aiState == kAIStateDefRet)
            wantCloak = 1;
        if (ship->aiState == kAIStateAtkAster && ship->aiSubstate == kSubChaseAst)
            wantCloak = 1;
    }
    if (shipClass[ship->type].flags2 & kShipCloaksToJump) {
        if (ship->aiSubstate == kSubHypJmp || ship->aiState == kAIStateJumpIn
                || ship->aiState == kAIStateHypPr)
            wantCloak = 1;
    }
    if (shipClass[ship->type].flags2 & kShipCloaksCruising) {
        if (ship->aiState == kAIStateGoStel || ship->aiState == kAIStateWait
                || ship->aiState == kAIStateGoHGate || ship->aiState == kAIStateInspect
                || ship->aiState == kAIStateFlyPr)
            wantCloak = 1;
    }
    if (shipClass[ship->type].flags2 & kShipStaysCloaked) {
        if (ShipIsCloaked(ship) && ship->targetShip != -1 && ship->aiState == kAIStateFightSh
                && OutsideSquare(ship->pos, shipData[ship->targetShip].pos, kCloakDistance))
            wantCloak = 1;
        if (ShipIsCloaked(ship) && ship->aiState == kAIStateAtkAster && ship->aiSubstate != kSubKillAst)
            wantCloak = 1;
    }
    if (shipClass[ship->type].flags2 & kShipCloaksIdle) {
        if (ship->aiState == kAIStateHiJack)
            wantCloak = 1;
    }
    if (ship->aiType >= kAITypeFighter && ship->parentShip != -1 && ship->aiSubstate == kSubFormFly
            && ShipIsCloaked(&shipData[ship->parentShip]))
        wantCloak = 1;

    if (wantCloak)
        DoShipCloak(ship);
    else
        DoShipUncloak(ship);
}

// FUNCTION: EVNOVA 0x00412030
// MAC: _FindNearestThreatToParent i386 0x00083861 ppc 0x0008dd60
short FindNearestThreatToParent(ShipObj *me, short range)
{
    short i;
    short best;
    int32_t bestScore;
    int32_t score;

    best = -1;
    bestScore = -1;
    for (i = 0; i < kMaxShips; i++) {
        score = IsShipANearbyThreatToParent(&shipData[i], me, range);
        if (score > 0 && (score < bestScore || bestScore < 0)) {
            bestScore = score;
            best = i;
        }
    }
    return best;
}

/* 0: no; the smaller, the more pressing */
// FUNCTION: EVNOVA 0x00412090
// MAC: _IsShipANearbyThreatToParent i386 0x000836a4 ppc 0x0008db5c
int32_t IsShipANearbyThreatToParent(ShipObj *ship, ShipObj *me, short range)
{
    int32_t dist;
    int32_t score;
    short theirType;
    short myType;
    Boolean threat;

    if (ship->index != me->index
            && ship->index != ship->parentShip
            && ship->index != me->parentShip
            && ship->parentShip != me->parentShip
            && ship->active
            && ShipVisibleToShip(ship, me)
            && (!IsDisabled(ship) || ship->escortOrder == kOrderAttack)) {
        if (me->parentShip == 0)
            threat = ExtendedIsThreatToPlayer(ship);
        else
            threat = ExtendedIsThreatToShip(&shipData[me->parentShip], ship);
        if (threat) {
            dist = XYFloatSquaredDist(&shipData[me->parentShip].pos, &ship->pos);
            theirType = shipClass[ship->type].escortType;
            myType = shipClass[me->type].escortType;
            if (range <= 0) {
                score = XYFloatSquaredDist(&me->pos, &ship->pos);
                if (theirType != myType) {
                    score /= 2;
                    if (theirType == kEscortFighter && myType == kEscortWarship)
                        score /= 2;
                }
                if (score < 1)
                    score = 1;
                return score;
            } else {
                if (dist <= range * range) {
                    score = dist + XYFloatSquaredDist(&me->pos, &ship->pos);
                    if (theirType != myType) {
                        score /= 2;
                        if (theirType == kEscortFighter && myType == kEscortWarship)
                            score /= 2;
                    }
                    if (score < 1)
                        score = 1;
                    return score;
                }
            }
        }
    }
    return 0;
}

// FUNCTION: EVNOVA 0x00412330
// MAC: _AIFindShipToPlunder i386 0x0007fd10 ppc 0x000899e0
void AIFindShipToPlunder(ShipObj *ship)
{
    short i;
    short best;
    int32_t bestDist;
    int32_t dist;
    Boolean armed;

    best = -1;
    armed = AIHasDestroyingWeapons(ship);
    for (i = 0; i < kMaxShips; i++) {
        if (
#if NOVA_VER > 10001
                i != ship->index && shipData[i].parentShip != ship->index &&
#endif
                shipData[i].active != 0 && shipData[i].boarded == 0
                && IsDisabled(&shipData[i]) && shipData[i].specialMission == -1
                && (i == 0 || shipData[i].formerEscort >= 0
                    || shipData[i].aiType <= kAITypeBraveTrader
                    || shipClass[shipData[i].type].inherentAI <= kAITypeBraveTrader || armed)
#if NOVA_VER > 10000
                && shipClass[shipData[i].type].crew > 0
#endif
#if NOVA_VER > 10001 && NOVA_VER <= 10004
                && (shipData[i].parentShip <= 0 || !GovtAllies(ship->govt, shipData[i].govt))
#elif NOVA_VER > 10004
                && (shipData[i].parentShip == 0 || !GovtAllies(ship->govt, shipData[i].govt))
#endif
                ) {
            dist = XYFloatSquaredDist(&ship->pos, &shipData[i].pos);
            if (dist < bestDist || best == -1) {
                bestDist = dist;
                best = i;
            }
        }
    }
    if (best != -1) {
        ship->targetShip = best;
        ship->aiState = kAIStatePlunder;
        ship->aiSubstate = kSubLoJack;
    }
}

// FUNCTION: EVNOVA 0x004124f0
// MAC: _AIShipIsPlunderingShip i386 0x00083f5e ppc 0x0008e5cc
Boolean AIShipIsPlunderingShip(ShipObj *ship, ShipObj *other)
{
    if ((ship->aiState == kAIStatePlunder
                || (ship->aiState == kAIStateFightSh && ship->aiSubstate == kSubBoard))
            && ship->targetShip == other->index)
        return 1;
    return 0;
}

/* it draws alongside a ship to board it */
// FUNCTION: EVNOVA 0x00412530
// MAC: _AIShipIsDocking i386 0x00083f95 ppc 0x0008e60c
Boolean AIShipIsDocking(ShipObj *ship)
{
    if (ship->aiSubstate == kSubBoard)
        return 1;
    return 0;
}

/* the first Windows port has this in single precision */
#if !TARGET_OS_MAC && NOVA_VER <= 10006
#define kCapturedArmor          0.66f
#else
#define kCapturedArmor          0.66
#endif

/* takes cargo, of the player credits too; any other ship may be captured */
// FUNCTION: EVNOVA 0x00412550
// MAC: _AIPlunderShipContents i386 0x00083fab ppc 0x0008e624
void AIPlunderShipContents(ShipObj *me, ShipObj *target)
{
    unsigned char msg[256];
    unsigned char buf2[256];
    short j;
    short i;
    short avail;
    short room;
    short maxTake;
    short taken;
    short myStr;
    short targStr;
    int32_t credits;
    short odds;

    if (IsDying(target) || target->active == 0)
        return;
    avail = 0;
    taken = 0;
    room = shipClass[me->type].cargo;
    if (target->index == 0)
        maxTake = ShipTotalHolds();
    else
        maxTake = shipClass[target->type].cargo;
    for (i = 0; i < kCargoTypes; i++) {
        if (me->cargo[i] > 0)
            room -= me->cargo[i];
        if (target->cargo[i] > 0)
            avail += target->cargo[i];
    }
    if (avail > maxTake)
        avail = maxTake;
    myStr = shipClass[me->type].strength;
    targStr = shipClass[target->type].strength;
    /* BUG: all four defOutfID loops weigh outfitSystem[i].modVal[j], not the tested outfit's */
    for (i = 0; i < kDefaultOutfitSlots; i++) {
        if (shipClass[me->type].defOutfCount[i] > 0) {
            for (j = 0; j < kOutfMods; j++) {
                if (outfitSystem[shipClass[me->type].defOutfID[i]].modType[j] == kOutfModPlunder
                        && outfitSystem[shipClass[me->type].defOutfID[i]].modVal[j] > 0)
                    myStr += outfitSystem[i].modVal[j] * shipClass[me->type].defOutfCount[i];
            }
        }
    }
    if (target->index == 0) {
        for (i = 0; i < kMaxOutfits; i++) {
            for (j = 0; j < kOutfMods; j++) {
                if (outfitSystem[i].modType[j] == kOutfModPlunder && outfitSystem[i].modVal[j] > 0)
                    targStr += outfitSystem[i].modVal[j] * shipSystems[i];
            }
        }
    } else {
        for (i = 0; i < kDefaultOutfitSlots; i++) {
            if (shipClass[target->type].defOutfCount[i] > 0) {
                for (j = 0; j < kOutfMods; j++) {
                    if (outfitSystem[shipClass[target->type].defOutfID[i]].modType[j] == kOutfModPlunder
                            && outfitSystem[shipClass[target->type].defOutfID[i]].modVal[j] > 0)
                        targStr += outfitSystem[i].modVal[j] * shipClass[target->type].defOutfCount[i];
                }
            }
        }
    }
    if (targStr <= 0)
        targStr = 1;
    odds = (myStr * 100.0) / (float)(targStr * 2.0);
    for (i = 0; i < kDefaultOutfitSlots; i++) {
        if (shipClass[me->type].defOutfCount[i] > 0) {
            for (j = 0; j < kOutfMods; j++) {
                if (outfitSystem[shipClass[me->type].defOutfID[i]].modType[j] == kOutfModPlunder
                        && outfitSystem[shipClass[me->type].defOutfID[i]].modVal[j] < 0)
                    odds -= outfitSystem[i].modVal[j] * shipClass[me->type].defOutfCount[i];
            }
        }
    }
    if (target->index == 0) {
        for (i = 0; i < kMaxOutfits; i++) {
            for (j = 0; j < kOutfMods; j++) {
                if (outfitSystem[i].modType[j] == kOutfModPlunder && outfitSystem[i].modVal[j] < 0)
                    odds += outfitSystem[i].modVal[j] * shipSystems[i];
            }
        }
    } else {
        for (i = 0; i < kDefaultOutfitSlots; i++) {
            if (shipClass[target->type].defOutfCount[i] > 0) {
                for (j = 0; j < kOutfMods; j++) {
                    if (outfitSystem[shipClass[target->type].defOutfID[i]].modType[j] == kOutfModPlunder
                            && outfitSystem[shipClass[target->type].defOutfID[i]].modVal[j] < 0)
                        odds += outfitSystem[i].modVal[j] * shipClass[target->type].defOutfCount[i];
                }
            }
        }
    }
    odds += 10 - Rand(21);
    if (odds < 10)
        odds = 10;
    if (odds > 100)
        odds = 100;
    while (room > 0 && avail > 0) {
        i = Rand(kCargoTypes);
        if (target->cargo[i] > 0) {
            short amount;

            amount = target->cargo[i];
            if (amount > room)
                amount = room;
            if (amount + taken > maxTake)
                amount = maxTake - taken;
            if (amount < 0)
                amount = 0;
            target->cargo[i] -= amount;
            me->cargo[i] += amount;
            avail -= amount;
            room -= amount;
            taken += amount;
        }
    }
    if (target->index == 0) {
        credits = target->credits * (odds * 30 * 0.01) * 0.01;
        me->credits += credits;
        target->credits -= credits;
    } else {
        target->credits = 0;
        credits = 0;
    }
    if (target->index == 0
            || (target->parentShip == -1 && target->specialMission == -1
                && target->formerEscort >= kFormerHired)) {
        statusRedraw[kRedrawCargo] = 1;
        strcpy((char *)msg, "");
        if (taken > 0 || credits > 0) {
            if (taken > 0) {
                StrcatCommaNumber(taken, (char *)msg);
                strcat((char *)msg, " ");
                if (taken == 1)
                    pstrcpy(buf2, tonString);
                else
                    pstrcpy(buf2, tonsString);
                PtoCstr(buf2);
                strcat((char *)msg, (char *)buf2);
                strcat((char *)msg, " ");
                StrcatIndCString((char *)msg, kGameStrList, kStrOf);
                strcat((char *)msg, " ");
                StrcatIndCString((char *)msg, kGameStrList, kStrCargo);
                strcat((char *)msg, " ");
                if (credits > 0) {
                    StrcatIndCString((char *)msg, kGameStrList, kStrAnd);
                    strcat((char *)msg, " ");
                }
            }
            if (credits > 0) {
                if (taken <= 0)
                    strcpy((char *)msg, "");
                StrcatCommaNumber(credits, (char *)msg);
                strcat((char *)msg, " ");
                if (credits > 1)
                    strcat((char *)msg, creditsCString);
                else
                    strcat((char *)msg, creditCString);
                strcat((char *)msg, " ");
            }
            StrcatIndCString((char *)msg, kGameStrList, kStrStolen);
            CtoPstr((char *)msg);
            ST_PlaySound(beepSnd[kBeepAttention], 1, gSoundVolume);
            DisplayComm((char *)msg, kCommFramesHail, 0, kCommTextSize, &rgbWhite, 0, 0);
        }
    }
    if (target->index != 0 && target->specialMission == -1
#if NOVA_VER <= 10001
            && odds > 40 && Rand(101) <= odds * 0.5) {
#else
            && ((odds > 40 && Rand(101) <= odds * 0.5) || cheatsActive != 0)) {
#endif
        if (target->parentShip == 0 || target->formerEscort >= 0) {
            if (target->formerEscort == kFormerFighter)
                GetIndString(msg, kGameStrList, kStrFighter);
            else
                GetIndString(msg, kGameStrList, kStrEscort);
            for (i = 1; i < kMaxShips; i++) {
                if (shipData[i].active != 0 && shipData[i].targetShip == target->index) {
                    shipData[i].targetShip = -1;
                    shipData[i].targetStellar = -1;
                    shipData[i].aiState = kAIStateHiJack;
                    shipData[i].aiSubstate = kSubLoJack;
                    shipData[i].grudge = 0;
                }
            }
            PtoCstr(msg);
            strcat((char *)msg, " ");
            StrcatIndCString((char *)msg, kGameStrList, kStrStolen);
            CtoPstr((char *)msg);
            ST_PlaySound(beepSnd[kBeepAttention], 1, gSoundVolume);
            DisplayComm((char *)msg, kCommFramesHail, 0, kCommTextSize, &rgbWhite, 0, 0);
        }
        target->parentShip = me->index;
        target->govt = me->govt;
        target->persType = -1;
        target->aiType = kAITypeEscort;
        target->formerEscort = kFormerNone;
        target->aiState = kAIStateHiJack;
        target->aiSubstate = kSubLoJack;
        target->boarded = 0;
#if NOVA_VER <= 10000
        target->aiTimer = 100.0f;
#else
        target->aiTimer = 150.0f;
#endif
        target->armor = ShipArmorCapacity(target) * kCapturedArmor;
        target->shield = 0;
    }
    if (target->index == 0) {
        for (i = 0; i < kMaxActiveMissions; i++) {
            if (currentMissionObjectives[i].active != 0
                    && currentMissionObjectives[i].missionFailed == 0
                    && (currentMissions[i].flags & kMissionFailIfBoarded) != 0)
                DoMissionFailure(i);
        }
    }
}

#define kKillsPerStrength 6400

/* sets odds */
// FUNCTION: EVNOVA 0x004133f0
// MAC: _AICalculateOddsAgainst i386 0x00084a2e ppc 0x0008f038
void AICalculateOddsAgainst(ShipObj *ship)
{
    float playerWeight;
    short i;
    short friendly;
    short enemy;

    friendly = shipClass[ship->type].strength;
    enemy = 0;
    if (ExtendedIsThreatToShip(ship, shipData)) {
        playerWeight = playerKills / (shipClass[0].strength * kKillsPerStrength);
        if (playerWeight < 1.0)
            playerWeight = 1.0;
        if (playerWeight > 2.0)
            playerWeight = 2.0;
        enemy += shipClass[shipData->type].strength * playerWeight;
    }

    for (i = 1; i < kMaxShips; i++) {
        if (i != ship->index && shipData[i].active && !IsDisabled(&shipData[i])) {
            if (GovtAllies(shipData[i].govt, ship->govt)) {
                friendly += shipClass[shipData[i].type].strength;
            } else if (GovtEnemies(shipData[i].govt, ship->govt)
                       || (shipData[i].targetShip == ship->index
                           && shipData[i].aiState == kAIStateFightSh)) {
                enemy += shipClass[shipData[i].type].strength;
            }
        }
    }

    if (friendly == 0)
        friendly = 1;
    ship->odds = enemy / (float)friendly;
}

/* true: the system's reinforceFleet is on its way; force: whatever the odds */
// FUNCTION: EVNOVA 0x00413610
// MAC: _AICallForReinforcements i386 0x0007f5a1 ppc 0x000890ec
Boolean AICallForReinforcements(ShipObj *ship, Boolean force)
{
    float threshold;
    Boolean inhibited;

    if (ship->govt == -1)
        return 0;

    if (systemData[ship->curSystem].reinforceFleet == -1)
        return 0;

    if (systemData[ship->curSystem].reinforceTimer > 0.0f)
        return 0;

    if (systemData[ship->curSystem].reinforceDaysLeft > 0)
        return 0;

    if (ship->odds <= 0.0f)
        return 0;

    if (!GovtAllies(ship->govt, fleetData[systemData[ship->curSystem].reinforceFleet].govt))
        return 0;

    threshold = govtData[fleetData[systemData[ship->curSystem].reinforceFleet].govt].maxOdds * 0.5;
    if (ship->odds > threshold || force) {
        inhibited = allReinforcementsInhibited;
        if (!inhibited) {
            if (ship->govt != -1 && govtData[ship->govt].reinfInhibited != 0)
                inhibited = 1;
        }
        if (!inhibited) {
            if (fleetData[systemData[ship->curSystem].reinforceFleet].govt != -1
                    && govtData[fleetData[systemData[ship->curSystem].reinforceFleet].govt].reinfInhibited
                != 0)
                inhibited = 1;
        }
        if (inhibited) {
            systemData[ship->curSystem].reinforceDaysLeft = 1;
            return 0;
        }
        systemData[ship->curSystem].reinforceTimer = systemData[ship->curSystem].reinforceTime;
        return 1;
    }
    return 0;
}

/* its weapons begin with an empty burst */
// FUNCTION: EVNOVA 0x00413810
// MAC: _AIForceBurstReload i386 0x00084c37 ppc 0x0008f2d0
void AIForceBurstReload(ShipObj *ship)
{
    short i;

    for (i = 0; i < kMaxWeapTypes; i++) {
        if (shipClass[ship->type].weapCount[i] > 0
            && weaponStats[i].burstCount > 0 && weaponStats[i].burstReload > 0) {
            ship->weap[i].burstCount = 0;
            ship->weap[i].reloadTimer = weaponStats[i].burstReload;
        }
    }
}

/* 0: it has ammunition; 1: only weapons that need none; 2: all are empty */
// FUNCTION: EVNOVA 0x004138a0
// MAC: _AIShipIsOutOfAmmo i386 0x0007f71f ppc 0x0008928c
short AIShipIsOutOfAmmo(ShipObj *ship)
{
    short i;
    short out = 0;
    short ammoUsing = 0;
    short present = 0;

    for (i = 0; i < kMaxWeapTypes; i++) {
        if (ship->weap[i].count > 0) {
            present++;
            if (weaponStats[i].ammoType >= 0 || weaponStats[i].ammoType < -kWeapAmmoFuelBase) {
                ammoUsing++;
                if (weaponStats[i].ammoType >= 0) {
                    if (ship->weap[i].ammo <= 0)
                        out++;
                } else if (ship->fuel < abs(weaponStats[i].ammoType) - kWeapAmmoFuelBase) {
                    /* BUG: a tenth is meant, as in WeaponHasAmmo */
                    out++;
                }
            }
        }
    }
    if (present == 0)
        return 2;
    if (out > 0 && out == present)
        return 2;
    if (out > 0 && out == ammoUsing)
        return 1;
    return 0;
}

/* the places of all that follow ship; recalc: they are put there at once */
// FUNCTION: EVNOVA 0x00413990
// MAC: _AICalcFormationPositions i386 0x00085040 ppc 0x0008ffb8
void AICalcFormationPositions(ShipObj *ship, Boolean recalc)
{
    short escortCount;
    short validCount;
    short i;
    short spacing;
    short width;

    validCount = 1;
    spacing = 64;
    if (ship->type >= 0 && ship->type < kMaxShipTypes) {
        if (shipClass[ship->type].spriteIndex >= 0 && shipClass[ship->type].spriteIndex < kMaxShipTypes)
            spacing = GetMasterShipSpriteXSize(ship->type);
    }

    for (i = 1; i < kMaxShips; i++) {
        if (i != ship->index && shipData[i].active && shipData[i].formLeader == ship->index) {
            width = GetMasterShipSpriteXSize(shipData[i].type);
            if (spacing < width)
                spacing = width;
            validCount++;
        }
    }

    if (validCount == 1)
        return;

    escortCount = 1;
    spacing *= 0.6;
    if (spacing > 60)
        spacing = 60;
    if (spacing < 24)
        spacing = 24;

    for (i = 1; i < kMaxShips; i++) {
        if (i != ship->index && shipData[i].active && shipData[i].formLeader == ship->index) {
            escortCount++;
            AICalcShipFormPos(&shipData[i], ship, escortCount, validCount, spacing);
            if (recalc && shipData[i].aiState != kAIStateEmerge)
                AIMaintainFormation(&shipData[i], 1);
        }
    }
}


/* one place: rows behind the leader, by the number of ships */
// FUNCTION: EVNOVA 0x00413b60
// MAC: _AICalcShipFormPos i386 0x00084cb8 ppc 0x0008f394
void AICalcShipFormPos(ShipObj *escort, ShipObj *leader, short escortIndex,
                       short escortCount, short spacing)
{
    float behind;
    float lateral;

    lateral = behind = 0.0f;
    if (escortCount % 2 == 0) {
        if (escortIndex == 1) {
            lateral = 0.0f;
            behind = 0.0f;
        } else if (escortIndex == 2) {
            lateral = -spacing;
            behind = -spacing;
        } else if (escortIndex == 3) {
            lateral = spacing;
            behind = -spacing;
        } else if (escortIndex == 4) {
            lateral = 0.0f;
            behind = spacing * -2;
        } else if (escortIndex == 5) {
            lateral = spacing * -2;
            behind = spacing * -2;
        } else if (escortIndex == 6) {
            lateral = spacing * 2;
            behind = spacing * -2;
        } else if (escortIndex == 7) {
            lateral = -spacing;
            behind = spacing * -3;
        } else if (escortIndex == 8) {
            lateral = spacing;
            behind = spacing * -3;
        } else if (escortIndex == 9) {
            lateral = spacing * -3;
            behind = spacing * -3;
        } else if (escortIndex == 10) {
            lateral = spacing * 3;
            behind = spacing * -3;
        } else if (escortIndex == 11) {
            lateral = 0.0f;
            behind = spacing * -4;
        } else if (escortIndex == 12) {
            lateral = spacing * -2;
            behind = spacing * -4;
        } else if (escortIndex == 13) {
            lateral = spacing * 2;
            behind = spacing * -4;
        } else if (escortIndex == 14) {
            lateral = spacing * -4;
            behind = spacing * -4;
        } else if (escortIndex == 15) {
            lateral = spacing * 4;
            behind = spacing * -4;
        } else if (escortIndex == 16) {
            lateral = -spacing;
            behind = spacing * -5;
        } else if (escortIndex == 17) {
            lateral = spacing;
            behind = spacing * -5;
        } else if (escortIndex == 18) {
            lateral = spacing * -3;
            behind = spacing * -5;
        } else if (escortIndex == 19) {
            lateral = spacing * 3;
            behind = spacing * -5;
        } else if (escortIndex == 20) {
            lateral = spacing * -5;
            behind = spacing * -5;
        } else if (escortIndex == 21) {
            lateral = spacing * 5;
            behind = spacing * -5;
        }
    } else {
        if (escortIndex == 1) {
            lateral = 0.0f;
            behind = 0.0f;
        } else if (escortIndex == 2) {
            lateral = -spacing;
            behind = -spacing;
        } else if (escortIndex == 3) {
            lateral = spacing;
            behind = -spacing;
        } else if (escortIndex == 4) {
            lateral = spacing * -2;
            behind = spacing * -2;
        } else if (escortIndex == 5) {
            lateral = spacing * 2;
            behind = spacing * -2;
        } else if (escortIndex == 6) {
            lateral = -spacing;
            behind = spacing * -3;
        } else if (escortIndex == 7) {
            lateral = spacing;
            behind = spacing * -3;
        } else if (escortIndex == 8) {
            lateral = 0.0f;
            behind = spacing * -2;
        } else if (escortIndex == 9) {
            lateral = spacing * -3;
            behind = spacing * -3;
        } else if (escortIndex == 10) {
            lateral = spacing * 3;
            behind = spacing * -3;
        } else if (escortIndex == 11) {
            lateral = 0.0f;
            behind = spacing * -4;
        } else if (escortIndex == 12) {
            lateral = spacing * -2;
            behind = spacing * -4;
        } else if (escortIndex == 13) {
            lateral = spacing * 2;
            behind = spacing * -4;
        } else if (escortIndex == 14) {
            lateral = spacing * -4;
            behind = spacing * -4;
        } else if (escortIndex == 15) {
            lateral = spacing * 4;
            behind = spacing * -4;
        } else if (escortIndex == 16) {
            lateral = -spacing;
            behind = spacing * -5;
        } else if (escortIndex == 17) {
            lateral = spacing;
            behind = spacing * -5;
        } else if (escortIndex == 18) {
            lateral = spacing * -3;
            behind = spacing * -5;
        } else if (escortIndex == 19) {
            lateral = spacing * 3;
            behind = spacing * -5;
        } else if (escortIndex == 20) {
            lateral = spacing * -5;
            behind = spacing * -5;
        } else if (escortIndex == 21) {
            lateral = spacing * 5;
            behind = spacing * -5;
        }
    }

    escort->formPos.x = 0.0f;
    escort->formPos.y = 0.0f;
    Accel((short)leader->heading, behind, &escort->formPos);
    Accel((short)(leader->heading + kQuarterCircle) % kFullCircle, lateral, &escort->formPos);
    escort->formPos.x += leader->pos.x;
    escort->formPos.y += leader->pos.y;
}

#define kDeadband               8.0f
#define kDampCap                0.8
/* the first Windows port has this in single precision */
#if !TARGET_OS_MAC && NOVA_VER <= 10006
#define kFormationAccel         10.0f
#else
#define kFormationAccel         10.0
#endif

/* moves ship toward its place; snap: during a jump too */
// FUNCTION: EVNOVA 0x00414390
// MAC: _AIMaintainFormation i386 0x00084f04 ppc 0x0008fe50
void AIMaintainFormation(ShipObj *ship, Boolean snap)
{
    FloatPoint step;
    float band;
    float damp;

    if (ship->jumpTimer > 0.0f && !snap)
        return;
    if (ship->formLeader < 0 || ship->formLeader >= kMaxShips)
        return;
    step.x = ShipAccelRate(ship) * kFormationAccel;
    if (ship->ionization > 0.0f) {
        damp = ShipIonizationFactor(ship);
        if (damp > kDampCap)
            damp = kDampCap;
        step.x *= 1.0 - damp;
    }
    step.y = step.x;
    step.x *= gSpeedMult;
    step.y *= gSpeedMult;
    band = kDeadband;
    if (snap) {
        ship->pos = ship->formPos;
    } else {
        if (ship->pos.x <= ship->formPos.x - band)
            ship->pos.x += step.x;
        else if (ship->pos.x >= ship->formPos.x + band)
            ship->pos.x -= step.x;
        if (ship->pos.y <= ship->formPos.y - band)
            ship->pos.y += step.y;
        else if (ship->pos.y >= ship->formPos.y + band)
            ship->pos.y -= step.y;
    }
}

// FUNCTION: EVNOVA 0x00414530
// MAC: _AIShipIsScooping i386 0x00088727 ppc 0x00093824
Boolean AIShipIsScooping(ShipObj *ship)
{
    if (ship->aiState == kAIStateScoop)
        return 1;
    return 0;
}

#define kGunSoundPriority     4

// FUNCTION: EVNOVA 0x00414550
// MAC: _FireAIShipWeapon i386 0x0008873d ppc 0x0009383c
void FireAIShipWeapon(ShipObj *ship)
{
    short ammoUsed;
    short shot;
    short i;
    short maxShots;
    short range;
    short shotsFired;
    short bearing;
    short offAxis;
    float reload;

    ship->fireTick = ReadTick();
    if ((shipClass[ship->type].shanFlags & kShanFoldingParts) != 0
            && (shipClass[ship->type].shanFlags & kShanUnfoldsWhenFiring) != 0
            && ship->foldSet > 0
            && shipClass[ship->type].baseSets > 1) {
        ship->foldDir = -1;
        return;
    }
    if (gameFrozen != 0)
        return;

    shotsFired = 0;
    if (ship->weap[ship->selectedWeapon].reloadTimer <= 0.0f && ship->weap[ship->selectedWeapon].count > 0) {
#if NOVA_VER <= 10004
        if ((weaponStats[ship->selectedWeapon].flags & kWeapFireSimultaneously) != 0)
            maxShots = ship->weap[ship->selectedWeapon].count;
        else
            maxShots = 1;
#else
        maxShots = WeaponMaxSimultShots(ship, ship->selectedWeapon);
#endif
        for (shot = 0; shot < maxShots; shot++) {
            if (WeaponHasAmmo(ship, ship->selectedWeapon)) {
                if (ship->targetShip != -1) {
                    if (weaponStats[ship->selectedWeapon].guidance == kGuidanceTurretBeam
                            || weaponStats[ship->selectedWeapon].guidance == kGuidanceTurret) {
                        if (!TurretBlindSpot(ship,
                                CalcInterceptAngle(&ship->pos,
                                    &shipData[ship->targetShip].pos),
                                ship->selectedWeapon)) {
                            if (weaponStats[ship->selectedWeapon].guidance == kGuidanceTurretBeam)
                                range = weaponStats[ship->selectedWeapon].beamLength + kRangeSlack;
                            else if (weaponStats[ship->selectedWeapon].guidance == kGuidanceTurret)
#if NOVA_VER <= 10004
                                range = weaponStats[ship->selectedWeapon].speed100
                                        * weaponStats[ship->selectedWeapon].lifetime + kRangeSlack;
#else
                                range = weaponStats[ship->selectedWeapon].totalRange + kRangeSlack;
#endif
                            if (FloatAbs(ship->pos.x
                                            - shipData[ship->targetShip].pos.x) < range
                                    && FloatAbs(ship->pos.y
                                            - shipData[ship->targetShip].pos.y) < range) {
                                if (weaponStats[ship->selectedWeapon].guidance == kGuidanceTurretBeam) {
                                    SpawnBeam(ship->index, ship->targetShip,
                                        ship->selectedWeapon,
                                        CalcInterceptAngle(
                                            &ship->pos,
                                            &shipData[ship->targetShip].pos),
                                        -1, -1);
                                } else {
                                    SpawnShot(ship->index, ship->targetShip, ship->selectedWeapon, 0);
                                }
                                shotsFired++;
                            }
                        }
                    }
                }

                if (ship->targetShip != -1) {
                    if (weaponStats[ship->selectedWeapon].guidance == kGuidanceFrontQuad
                            || weaponStats[ship->selectedWeapon].guidance == kGuidanceRearQuad) {
#if NOVA_VER <= 10004
                        range = kAIShotLifeScale * (weaponStats[ship->selectedWeapon].speed100
                                * weaponStats[ship->selectedWeapon].lifetime);
#else
                        range = weaponStats[ship->selectedWeapon].totalRange + kRangeSlack;
#endif
                        if (FloatAbs(ship->pos.x
                                        - shipData[ship->targetShip].pos.x) < range
                                && FloatAbs(ship->pos.y
                                        - shipData[ship->targetShip].pos.y) < range) {
                            bearing = CalcInterceptAngle(&ship->pos, &shipData[ship->targetShip].pos);
                            /* BUG: the difference does not wrap at 360: a target across north reads as far off */
#if TARGET_OS_MAC || NOVA_VER <= 10006
                            if (weaponStats[ship->selectedWeapon].guidance == kGuidanceFrontQuad)
                                offAxis = abs(bearing - ship->heading) % kFullCircle;
                            if (weaponStats[ship->selectedWeapon].guidance == kGuidanceRearQuad)
                                offAxis = abs(bearing - ((short)ship->heading + kHalfCircle) % kFullCircle)
                                        % kFullCircle;
#else
                            if (weaponStats[ship->selectedWeapon].guidance == kGuidanceFrontQuad)
                                offAxis = (short)abs(bearing - ship->heading) % kFullCircle;
                            if (weaponStats[ship->selectedWeapon].guidance == kGuidanceRearQuad)
                                offAxis = (short)abs(bearing
                                           - ((short)ship->heading + kHalfCircle)
                                             % kFullCircle) % kFullCircle;
#endif
                            if (offAxis <= 45) {
                                SpawnShot(ship->index, ship->targetShip, ship->selectedWeapon, 0);
                                shotsFired++;
                            }
                        }
                    }
                }

                if (ship->targetShip == -1) {
                    if (weaponStats[ship->selectedWeapon].guidance == kGuidanceFrontQuad) {
                        SpawnShot(ship->index, -1, ship->selectedWeapon, 0);
                        shotsFired++;
                    }
                }
                if (ship->targetShip != -1) {
                    if (weaponStats[ship->selectedWeapon].guidance == kGuidanceHoming) {
                        SpawnShot(ship->index, ship->targetShip, ship->selectedWeapon, 0);
                        shotsFired++;
                    }
                }

                if (weaponStats[ship->selectedWeapon].guidance == kGuidanceUnguided
                        || weaponStats[ship->selectedWeapon].guidance == kGuidanceBeam
                        || weaponStats[ship->selectedWeapon].guidance == kGuidanceRocket) {
                    /* the range is unused */
                    if (weaponStats[ship->selectedWeapon].guidance == kGuidanceBeam)
                        range = weaponStats[ship->selectedWeapon].beamLength + kRangeSlack;
#if NOVA_VER <= 10004
                    if (weaponStats[ship->selectedWeapon].guidance == kGuidanceUnguided
                            || weaponStats[ship->selectedWeapon].guidance == kGuidanceRocket)
                        range = kAIShotLifeScale * (weaponStats[ship->selectedWeapon].speed100
                                * weaponStats[ship->selectedWeapon].lifetime);
#else
                    else if (weaponStats[ship->selectedWeapon].guidance == kGuidanceUnguided
                            || weaponStats[ship->selectedWeapon].guidance == kGuidanceRocket)
                        range = weaponStats[ship->selectedWeapon].totalRange + kRangeSlack;
#endif
                    if (weaponStats[ship->selectedWeapon].guidance == kGuidanceBeam)
                        SpawnBeam(ship->index, ship->targetShip, ship->selectedWeapon,
                                  ship->heading, -1, -1);
                    else
                        SpawnShot(ship->index, ship->targetShip, ship->selectedWeapon, 0);
                    shotsFired++;
                }

#if NOVA_VER <= 10004
                if (weaponStats[ship->selectedWeapon].ammoType != -1
                        && ship->persType != kPersCaptainHector) {
                    if (weaponStats[ship->selectedWeapon].ammoType >= 0
                            && weaponStats[ship->selectedWeapon].ammoType < kMaxWeapTypes) {
                        if ((weaponStats[ship->selectedWeapon].flags3 & kWeapAmmoAtBurstEnd) == 0)
                            ship->weap[ship->selectedWeapon].ammo--;
                    } else if (weaponStats[ship->selectedWeapon].ammoType <= -kWeapAmmoFuelBase) {
                        ship->fuel -= (abs(weaponStats[ship->selectedWeapon].ammoType)
                                          - kWeapAmmoFuelBase) * kFuelPerAmmoUnit;
                    }
                }
#else
                if (weaponStats[ship->selectedWeapon].ammoType != -1
                        && ship->persType != kPersCaptainHector
                        && (weaponStats[ship->selectedWeapon].flags3 & kWeapAmmoAtBurstEnd) == 0) {
                    if (weaponStats[ship->selectedWeapon].guidance == kGuidanceBay
                            || (weaponStats[ship->selectedWeapon].ammoType >= 0
                                && weaponStats[ship->selectedWeapon].ammoType < kMaxWeapTypes)) {
                        ship->weap[ship->selectedWeapon].ammo--;
                    } else if (weaponStats[ship->selectedWeapon].ammoType <= -kWeapAmmoFuelBase) {
                        ship->fuel -= (abs(weaponStats[ship->selectedWeapon].ammoType)
                                          - kWeapAmmoFuelBase) * kFuelPerAmmoUnit;
                        if (ship->fuel < 0.0f)
                            ship->fuel = 0.0f;
                    }
                }
#endif
            }
        }
    }

    if (shotsFired > 0) {
        if ((weaponStats[ship->selectedWeapon].flags2 & kWeapUsesShipSprite) != 0)
            ship->weapGlow = kFullGlow;
        if (weaponStats[ship->selectedWeapon].sound >= 0) {
            if ((weaponStats[ship->selectedWeapon].flags & kWeapLoopSound) != 0) {
                if (!ST_IsSoundPlaying(shotSnd[weaponStats[ship->selectedWeapon].sound]))
                    PlaySoundDistance(-1, shotSnd[weaponStats[ship->selectedWeapon].sound],
                                      kGunSoundPriority, &ship->pos,
                                      &shipData[0].pos);
            } else if (weaponStats[ship->selectedWeapon].guidance == kGuidanceBeam
                       || weaponStats[ship->selectedWeapon].guidance == kGuidanceTurretBeam) {
                PlaySoundDistance(3, shotSnd[weaponStats[ship->selectedWeapon].sound],
                                  kGunSoundPriority, &ship->pos,
                                  &shipData[0].pos);
            } else {
                PlaySoundDistance(-1, shotSnd[weaponStats[ship->selectedWeapon].sound],
                                  kGunSoundPriority, &ship->pos,
                                  &shipData[0].pos);
            }
        }

        if (weaponStats[ship->selectedWeapon].recoil > 0 || weaponStats[ship->selectedWeapon].recoil < -1) {
            AdjustedAccel((short)(ship->heading + kHalfTurn) % kFullCircle,
                          (float)weaponStats[ship->selectedWeapon].recoil
                              / (float)shipClass[ship->type].mass,
                          &ship->vel,
                          shipClass[ship->type].maxSpeed);
        }

#if NOVA_VER > 10004
        if ((weaponStats[ship->selectedWeapon].flags & kWeapFireSimultaneously) != 0)
            reload = weaponStats[ship->selectedWeapon].reload;
        else
#endif
            reload = shotsFired
                    * (weaponStats[ship->selectedWeapon].reload
                       / (float)ship->weap[ship->selectedWeapon].count);

        if (ship->targetShip == 0) {
            if (playerKills < shipClass->strength * 100)
                reload *= 1.75;
            else if (playerKills < shipClass->strength * 400)
                reload *= 1.5;
            else if (playerKills < shipClass->strength * 800)
                reload *= 1.25;
            else if (playerKills < shipClass->strength * 1600)
                reload *= 1.1;
        }

        if (weaponStats[ship->selectedWeapon].burstCount > 0) {
            ship->weap[ship->selectedWeapon].burstCount++;
#if NOVA_VER > 10004
            if ((weaponStats[ship->selectedWeapon].flags3 & kWeapAmmoAtBurstEnd) != 0
                    && ship->weap[ship->selectedWeapon].burstCount
                        % weaponStats[ship->selectedWeapon].burstCount == 0) {
                if ((weaponStats[ship->selectedWeapon].flags & kWeapFireSimultaneously) != 0)
                    ammoUsed = shotsFired;
                else
                    ammoUsed = 1;
                if (weaponStats[ship->selectedWeapon].guidance == kGuidanceBay
                        || (ship->weap[ship->selectedWeapon].ammo > 0
                            && (weaponStats[ship->selectedWeapon].flags3 & kWeapAmmoAtBurstEnd) != 0)) {
                    ship->weap[ship->selectedWeapon].ammo -= ammoUsed;
                    if (ship->weap[ship->selectedWeapon].ammo < 0)
                        ship->weap[ship->selectedWeapon].ammo = 0;
                } else if (weaponStats[ship->selectedWeapon].ammoType <= -kWeapAmmoFuelBase) {
                    ship->fuel -= (abs(weaponStats[ship->selectedWeapon].ammoType) - kWeapAmmoFuelBase)
                            * kFuelPerAmmoUnit * ammoUsed;
                    if (ship->fuel < 0.0f)
                        ship->fuel = 0.0f;
                }
            }
#endif
#if NOVA_VER <= 10000
            if (ship->weap[ship->selectedWeapon].burstCount
                    >= weaponStats[ship->selectedWeapon].burstCount) {
#else
            if (ship->weap[ship->selectedWeapon].burstCount
                    >= WeaponBurstInterval(ship->selectedWeapon,
                           ship->weap[ship->selectedWeapon].count)) {
#endif
                ship->weap[ship->selectedWeapon].burstCount = 0;
                reload = weaponStats[ship->selectedWeapon].burstReload;
#if NOVA_VER <= 10004
                if (ship->weap[ship->selectedWeapon].ammo > 0
                        && (weaponStats[ship->selectedWeapon].flags3 & kWeapAmmoAtBurstEnd) != 0)
                    ship->weap[ship->selectedWeapon].ammo -= 1;
#endif
            }
        }

        ship->weap[ship->selectedWeapon].reloadTimer = reload;
        if ((weaponStats[ship->selectedWeapon].flags3 & kWeapExclusive) != 0) {
            for (i = 0; i < kMaxWeapTypes; i++) {
                if (i != ship->selectedWeapon
                        && ship->weap[i].reloadTimer
                            < ship->weap[ship->selectedWeapon].reloadTimer + 2.0f)
                    ship->weap[i].reloadTimer = ship->weap[ship->selectedWeapon].reloadTimer + 2.0f;
            }
        }
        if (weaponStats[ship->selectedWeapon].guidance == kGuidanceUnguided
                || weaponStats[ship->selectedWeapon].guidance == kGuidanceRocket)
            ship->aimWeapon = ship->selectedWeapon;
    }
}

/* a computer's ship tells its escorts what to do, by escortType */
// FUNCTION: EVNOVA 0x004152e0
// MAC: _AIIssueEscortOrders i386 0x0008986d ppc 0x00094c04
void AIIssueEscortOrders(ShipObj *ship)
{
    short advice[kEscortTypes];
    Boolean theyCanHurtMe;
    Boolean iCanHurtThem;
    Boolean preyDisabled;
    Boolean fighting; /* written only */
    short i;

    for (i = 0; i < kEscortTypes; i++)
        advice[i] = -1;
    if (ship->aiType <= kAITypeBraveTrader) {
        if (ship->shield < ShipShieldCapacity(ship) * 0.66) {
            advice[kEscortFighter] = kOrderDefend;
        } else {
            advice[kEscortFighter] = kOrderAttack;
        }
        advice[kEscortMediumShip] = kOrderDefend;
        advice[kEscortWarship] = kOrderDefend;
        advice[kEscortFreighter] = kOrderFormation;
    } else {
        theyCanHurtMe = 0;
        iCanHurtThem = 0;
        preyDisabled = 0;
        fighting = 0;
        if (ship->targetShip != -1) {
            if (IsShipFightingMe(&shipData[ship->targetShip], ship)) {
                /* BUG: weapon 1 alone; -1, any weapon, is meant */
                theyCanHurtMe = AIInGunRange(&shipData[ship->targetShip], ship, 1);
                iCanHurtThem = AIInGunRange(ship, &shipData[ship->targetShip], 1);
                fighting = 1;
            }
            preyDisabled = IsDisabled(&shipData[ship->targetShip]);
        }

        if (preyDisabled && ship->aiState == kAIStatePlunder) {
            advice[kEscortFighter] = kOrderRegroup;
            advice[kEscortMediumShip] = kOrderRegroup;
            advice[kEscortWarship] = kOrderRegroup;
        } else if (ship->shield < ShipShieldCapacity(ship) * 0.33) {
            if (preyDisabled) {
                advice[kEscortFighter] = kOrderAttack;
                advice[kEscortMediumShip] = kOrderAttack;
            } else if (theyCanHurtMe && !iCanHurtThem) {
                advice[kEscortFighter] = kOrderAttack;
                advice[kEscortMediumShip] = kOrderAttack;
            } else {
                advice[kEscortFighter] = kOrderDefend;
                advice[kEscortMediumShip] = kOrderDefend;
            }
            advice[kEscortWarship] = kOrderDefend;
        } else if (ship->shield < ShipShieldCapacity(ship) * 0.66) {
            if (preyDisabled) {
                advice[kEscortFighter] = kOrderAttack;
            } else if (theyCanHurtMe && !iCanHurtThem) {
                advice[kEscortFighter] = kOrderAttack;
            } else {
                advice[kEscortFighter] = kOrderDefend;
            }
            advice[kEscortMediumShip] = kOrderAttack;
            advice[kEscortWarship] = kOrderDefend;
        } else {
            if (preyDisabled)
                advice[kEscortFighter] = kOrderAttack;
            else if (iCanHurtThem)
                advice[kEscortFighter] = kOrderDefend;
            else
                advice[kEscortFighter] = kOrderAttack;
            advice[kEscortMediumShip] = kOrderAttack;
            if (ship->odds >= 0.0 && ship->odds < 0.5) {
                advice[kEscortWarship] = kOrderAttack;
            } else {
                advice[kEscortWarship] = kOrderFormation;
            }
        }
        advice[kEscortFreighter] = kOrderFormation;
    }

    if (ship->aiState != kAIStateDefRet && ship->aiState != kAIStateFightSh
            && ship->aiState != kAIStatePlunder && ship->aiState != kAIStateConfused) {
        advice[kEscortFighter] = kOrderRegroup;
        advice[kEscortMediumShip] = kOrderRegroup;
        advice[kEscortWarship] = kOrderRegroup;
        advice[kEscortFreighter] = kOrderRegroup;
    }
    if (ship->aiState == kAIStateDefRet) {
        if (ship->aiSubstate == kSubHypJmp || ship->aiSubstate == kSubKillSpd) {
            advice[kEscortFighter] = kOrderRegroup;
            advice[kEscortMediumShip] = kOrderRegroup;
            advice[kEscortWarship] = kOrderRegroup;
            advice[kEscortFreighter] = kOrderRegroup;
        } else {
            advice[kEscortFighter] = kOrderDefend;
            advice[kEscortMediumShip] = kOrderDefend;
        }
    }
    if (ship->aiState == kAIStateHypOut) {
        advice[kEscortFighter] = kOrderRegroup;
        advice[kEscortMediumShip] = kOrderRegroup;
        advice[kEscortWarship] = kOrderRegroup;
        advice[kEscortFreighter] = kOrderRegroup;
    }

    for (i = 1; i < kMaxShips; i++) {
        if (i != ship->index && ship->index == shipData[i].parentShip
                && shipData[i].aiType >= kAITypeFighter) {
            shipData[i].escortOrder = advice[shipClass[shipData[i].type].escortType];
            shipData[i].escortMayAttack = 1;
        }
    }
}

/* when the leader is gone, a new one from its other escorts, or none */
// FUNCTION: EVNOVA 0x004156a0
// MAC: _AICheckParentExists i386 0x0008926a ppc 0x000944cc
void AICheckParentExists(ShipObj *ship)
{
    short i;
    short chosen;
    int32_t best;
    int32_t mass;

#if NOVA_VER <= 10001
    if (ship->parentShip == -1)
#else
    if (ship->parentShip < 0 || ship->parentShip >= kMaxShips)
#endif
        return;
    if (shipData[ship->parentShip].active == 0 || IsDisabled(&shipData[ship->parentShip])) {
        chosen = -1;
        for (i = 1; i < kMaxShips; i++) {
            if (shipData[i].active == 0)
                continue;
            if (prevParent[i] != ship->parentShip)
                continue;
            if (IsDisabled(&shipData[i]))
                continue;
            mass = shipClass[shipData[i].type].mass;
            if (mass > best || chosen == -1) {
                best = mass;
                chosen = i;
            }
        }

        if (chosen != -1) {
            if (chosen == ship->index) {
                ship->aiType = shipClass[ship->type].inherentAI;
                ship->jumpTimer = -1.0f;
                if (ship->govt != -1 && ship->govt == shipData[ship->parentShip].govt) {
                    ship->targetShip = shipData[ship->parentShip].targetShip;
                    ship->targetStellar = shipData[ship->parentShip].targetStellar;
                    ship->aiState = shipData[ship->parentShip].aiState;
                    ship->aiSubstate = shipData[ship->parentShip].aiSubstate;
                } else {
                    if (ship->aiState == kAIStateGoHome || ship->aiState == kAIStateFlyPr
                            || ship->aiState == kAIStateProtect) {
                        ship->aiState = kAIStateHiJack;
                        ship->aiSubstate = kSubLoJack;
                    } else if (ship->aiState == kAIStateHypPr) {
                        ship->aiState = kAIStateHypOut;
                        ship->aiSubstate = kSubHypJmp;
                    } else if (ship->targetShip != -1 && ship->aiState != kAIStateInspect
                            /* BUG: kAIStateRepair is meant: an escort at repairs is sent to fight */
                            && ship->aiState != kAIStateInspect
                            && ship->aiState != kAIStateRefuel) {
                        ship->aiState = kAIStateFightSh;
                        ship->aiSubstate = kSubLoJack;
                    } else {
                        ship->aiState = kAIStateHiJack;
                        ship->aiSubstate = kSubLoJack;
                    }
                }
                ship->parentShip = -1;
            } else {
                ship->parentShip = chosen;
                if (ship->aiType == kAITypeFighter)
                    ship->aiType = kAITypeEscort;
                if (ship->jumpTimer < 0.0f)
                    ship->aiState = kAIStateConfused;
            }
        } else {
            ship->parentShip = -1;
            ship->aiType = shipClass[ship->type].inherentAI;
            ship->aiState = kAIStateConfused;
            ship->aiSubstate = kSubLoJack;
            ship->jumpTimer = -1.0f;
        }
    }
}

#define kDockRange               16.0f

// FUNCTION: EVNOVA 0x004159a0
// MAC: _AIShipIsEnteringHypergate i386 0x00089502 ppc 0x000947a0
Boolean AIShipIsEnteringHypergate(ShipObj *ship)
{
    if (ship->aiSubstate == kSubEnterHG)
        return 1;
    return 0;
}

// FUNCTION: EVNOVA 0x004159c0
// MAC: _AIShipIsEmergingFromHypergate i386 0x0007e2e8 ppc 0x00087f14
Boolean AIShipIsEmergingFromHypergate(ShipObj *ship)
{
    if (ship->aiState == kAIStateEmerge)
        return 1;
    return 0;
}

/* a gate's custSndID is the heading of the ships that come out of it */
// FUNCTION: EVNOVA 0x004159e0
// MAC: _AIMakeShipEmergeFromHyperGate i386 0x00089518 ppc 0x000947b8
void AIMakeShipEmergeFromHyperGate(ShipObj *ship, short stellar)
{
    ship->aiState = kAIStateEmerge;
    ship->aiSubstate = kSubLoJack;
    ship->targetShip = -1;
    ship->targetStellar = stellar;
    ship->aiTimer = 60.0f;
    ship->jumpTimer = -1.0f;
    if (stellar >= 0 && stellar < kMaxStellars) {
        if (ShipFuelCapacity(ship) > 0)
            ship->lastStellar = stellar;
        else
            ship->lastStellar = -2;
        if (stellarData[stellar].custSndID >= 0 &&
            stellarData[stellar].custSndID <= kFullCircle - 1)
            ship->heading = stellarData[stellar].custSndID;
        else
            ship->heading = Rand(kFullCircle);
    }
    if (ship->parentShip == 0)
        ship->speedLimit = -15.0f;
    else
        ship->speedLimit = -30.0f;
    ship->thrust = -3.0f;
}

// FUNCTION: EVNOVA 0x00415ad0
// MAC: _AIShipIsShipGoingToStellar i386 0x000895d6 ppc 0x000948e8
Boolean AIShipIsShipGoingToStellar(ShipObj *ship, short stellar)
{
    if (ship->aiState == kAIStateGoStel || ship->aiState == kAIStateGoHGate) {
        if (ship->targetStellar == stellar)
            return 1;
    }
    return 0;
}

// FUNCTION: EVNOVA 0x00415b00
// MAC: _AIShipIsDockedWithShip i386 0x0008960a ppc 0x00094918
Boolean AIShipIsDockedWithShip(ShipObj *ship, ShipObj *other)
{
    if (ship->aiSubstate == kSubBoard) {
        if (ship->targetShip == other->index || ship->targetStellar == other->index) {
            if (WithinSquare(ship->pos, other->pos, kDockRange))
                return 1;
        }
    }
    return 0;
}

// FUNCTION: EVNOVA 0x00415b80
// MAC: _AIShipHasFuelForJump i386 0x0007f48f ppc 0x00088f68
Boolean AIShipHasFuelForJump(ShipObj *ship)
{
    if (shipClass[ship->type].fuel < kJumpFuel)
        return 0;
    if (ship->tractorShip != -1 && ship->tractorShip != ship->index)
        return 0;
    if (ship->persType != -1) {
        if ((personData[ship->persType].flags2 & kPersStartsNoFuel) != 0) {
            if (ship->fuel < kHyperFuelUnitF)
                return 0;
        }
    }
    return 1;
}

// FUNCTION: EVNOVA 0x00415c10
// MAC: _AIHasDestroyingWeapons i386 0x0007fc7c ppc 0x00089908
Boolean AIHasDestroyingWeapons(ShipObj *ship)
{
    short i;

    for (i = 0; i < kMaxWeapTypes; i++) {
        if (ship->weap[i].count > 0 && weaponStats[i].damage[kMassDamage] > 0
                && (weaponStats[i].flags2 & kWeapNotDestroying) == 0
#if NOVA_VER <= 10000
                && ((ship->weap[i].ammo > 0 && weaponStats[i].ammoType > -kWeapAmmoFuelBase)
                    || (ship->fuel >= abs(weaponStats[i].ammoType) - kWeapAmmoFuelBase
                        && weaponStats[i].ammoType <= -kWeapAmmoFuelBase)
                    || weaponStats[i].ammoType == -1)
#endif
                && (weaponStats[i].guidance == kGuidanceUnguided
                    || weaponStats[i].guidance == kGuidanceBeam
                    || weaponStats[i].guidance == kGuidanceTurretBeam
                    || weaponStats[i].guidance == kGuidanceTurret
                    || weaponStats[i].guidance == kGuidanceRocket
                    || weaponStats[i].guidance == kGuidanceFrontQuad
                    || weaponStats[i].guidance == kGuidanceRearQuad)
                && WeaponHasAmmo(ship, i))
            return 1;
    }
    return 0;
}

/* ships that were after it forget it, and it forgets who it was */
// FUNCTION: EVNOVA 0x00415cb0
// MAC: _AIShipCapturedByPlayer i386 0x00089693 ppc 0x000949c8
void AIShipCapturedByPlayer(ShipObj *ship)
{
    short i;

    for (i = 1; i < kMaxShips; i++) {
        if (i != ship->index) {
            if (shipData[i].targetShip == ship->index) {
                shipData[i].aiState = kAIStateHiJack;
                shipData[i].aiSubstate = kSubLoJack;
                shipData[i].targetShip = -1;
                shipData[i].targetStellar = -1;
                shipData[i].grudge = 0;
                shipData[i].defenseStellar = -1;
            }
        }
    }
    ship->aiState = kAIStateHiJack;
    ship->aiSubstate = kSubLoJack;
    ship->targetShip = -1;
    ship->targetStellar = -1;
    ship->grudge = 0;
    ship->defenseStellar = -1;
    ship->persType = -1;
    ship->voiceClass = Rand(2);
    if (shipClass[ship->type].inherentGovtB != -1) {
        if (govtData[shipClass[ship->type].inherentGovtB].voiceClass != -1)
            ship->voiceClass = govtData[shipClass[ship->type].inherentGovtB].voiceClass;
    }
}

/* the others leave it to him */
// FUNCTION: EVNOVA 0x00415dc0
// MAC: _AIShipBoardedByPlayer i386 0x000897a8 ppc 0x00094b0c
void AIShipBoardedByPlayer(ShipObj *ship)
{
    short i;

    for (i = 1; i < kMaxShips; i++) {
        if (shipData[i].active != 0 && i != ship->index
                && (ship->index == shipData[i].targetShip
                    || ship->index == shipData[i].targetStellar)) {
            shipData[i].aiState = kAIStateHiJack;
            shipData[i].aiSubstate = kSubLoJack;
            shipData[i].targetShip = -1;
            shipData[i].targetStellar = -1;
            shipData[i].grudge = 0;
        }
    }
}

// FUNCTION: EVNOVA 0x00415e60
// MAC: _AIShipIsAttackingAsteroid i386 0x0008982b ppc 0x00094bbc
Boolean AIShipIsAttackingAsteroid(ShipObj *ship)
{
    if (ship->aiState == kAIStateAtkAster)
        return 1;
    return 0;
}

// FUNCTION: EVNOVA 0x00415e80
// MAC: _AIShipIsPlundering i386 0x00089841 ppc 0x00094bd4
Boolean AIShipIsPlundering(ShipObj *ship)
{
    if (ship->aiState == kAIStatePlunder)
        return 1;
    return 0;
}

/* into the bay: the ship becomes ammunition again */
// FUNCTION: EVNOVA 0x00415ea0
// MAC: _AIAddFighterToParent i386 0x000802a5 ppc 0x00089fb8
void AIAddFighterToParent(ShipObj *fighter)
{
    short i;
#if NOVA_VER > 10001
    short slot;
#endif

    if (fighter->parentShip < 0 || fighter->parentShip >= kMaxShips)
        return;
#if NOVA_VER <= 10001
    for (i = 0; i < kMaxWeapTypes; i++) {
        if (weaponStats[i].ammoType == shipClass[fighter->type].spriteIndex + kFirstResourceID &&
            weaponStats[i].guidance == kGuidanceBay) {
            if (shipData[fighter->parentShip].weap[i].ammo == 0) {
                if (shipData[fighter->parentShip].weap[i].reloadTimer < weaponStats[i].reload)
                    shipData[fighter->parentShip].weap[i].reloadTimer = weaponStats[i].reload;
            }
            shipData[fighter->parentShip].weap[i].ammo++;
            if (fighter->parentShip == 0)
                statusRedraw[kRedrawWeap] = 1;
            fighter->active = 0;
            fighter->parentShip = -1;
            fighter->aiType = -1;
            break;
        }
    }
#else
    slot = -1;
    for (i = 0; i < kMaxWeapTypes; i++) {
        if (weaponStats[i].ammoType == fighter->type + kFirstResourceID &&
            weaponStats[i].guidance == kGuidanceBay &&
            shipData[fighter->parentShip].weap[i].count > 0) {
            slot = i;
            break;
        }
    }
    if (slot == -1) {
        for (i = 0; i < kMaxWeapTypes; i++) {
            if (weaponStats[i].ammoType == shipClass[fighter->type].spriteIndex + kFirstResourceID &&
                weaponStats[i].guidance == kGuidanceBay &&
                shipData[fighter->parentShip].weap[i].count > 0) {
                slot = i;
                break;
            }
        }
    }
    if (slot != -1) {
        if (shipData[fighter->parentShip].weap[slot].ammo == 0) {
            if (shipData[fighter->parentShip].weap[slot].reloadTimer < weaponStats[slot].reload)
                shipData[fighter->parentShip].weap[slot].reloadTimer = weaponStats[slot].reload;
        }
        shipData[fighter->parentShip].weap[slot].ammo++;
        if (fighter->parentShip == 0)
            statusRedraw[kRedrawWeap] = 1;
        fighter->active = 0;
        fighter->parentShip = -1;
        fighter->aiType = -1;
    }
#endif
}

// FUNCTION: EVNOVA 0x00416070
// MAC: _AIIsShipDoingCountWait i386 0x00089857 ppc 0x00094bec
Boolean AIIsShipDoingCountWait(ShipObj *ship)
{
    if (ship->aiState == kAIStateCountWait)
        return 1;
    return 0;
}

EXTERN_C_END
