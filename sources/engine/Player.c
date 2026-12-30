/* the player's ship.
   What stands where, in the order of the file:
   one frame: keys, clicks, movement, weapons, jumps   HandlePlayer
   hails                                               HandlePlayerCommunication
   his weapons                                         FirePlayerWeapon
   arrivals at a stellar                               PlayerLandOnStellar, PlayerEnterHypergate, PlayerEnterWormhole
   permission to land                                  HandlePlayerDockRequest, HandlePlayerDockApproach
   boarding                                            HandlePlayerBoardAttempt
   too far from the centre                             WrapPlayerPosition, WrapObject
   command keys; orders to escorts                     SetAllKeyCmdFlags, IssueNewEscortCommand */
#include "piratedcodes.h"
#include "ai.h"
#include "dialogs.h"
#include "game.h"
#include "sound.h"
#include "space.h"
#include "stellar.h"
#include "gameutil.h"
#include "missions.h"
#include "player.h"
#include "ships.h"
#include "crashlog.h"
#include "rt3_ev_nova.h"
#include "rt3.h"

#define kAfterburnerSpeed    1.8
#define kAfterburnerThrust   2.75
#define kTargetExpandStart   256.0f  /* the brackets close in on a new target from here */
#define kDockPermissionRange 250     /* pixels, on each axis */
#define kLandRangeScale      1.75    /* times the stellar's width */
#define kNoSpriteLandRange   75

/* the keys of the cheats, by their virtual key codes */
#define kScanExploreCheat 0x51
#define kScanAttackCheat  0x4b
#define kScanWarpCheat    0x41
#define kScanSpawnCheat   0x61
#define kScanKillCheat    0x62
#define kScanKillCheat2   0x33
#define kScanArmorCheat   0x64
#define kScanDamageCheat  0x65
#define kScanCheatsOff    0x69
#define kScanInfoCheat    0x6d

Boolean warpSoundDone;
Boolean playerTurnedThisFrame;
Boolean dontMovePlayerAfterLanding;
Boolean abOn;
short newbieFlag;
float sabotageCounter;
long bankCounter;
Boolean dockLand;
Boolean dockTryFlag;
Boolean boardTryFlag;
FloatPoint wrapDelta;
Boolean lastJumpDistOk;
Boolean ackCommFlag;
Boolean navModeSelectFlag;
Boolean navTargetSelectFlag;
Boolean navDefaultSelectFlag;
Boolean helpKeyFlag;
Boolean cloakFlag;
Boolean fighterCommandFlag;
Boolean weapModeSelectFlag;
Boolean weapTargetSelectFlag;
Boolean weapDefaultSelectFlag;
Boolean playerInfoFlag;
Boolean mapTryFlag;
Boolean jumpTryFlag;
Boolean weapSelectFlag;
Boolean spawnShipFlag;
Boolean weapCloseTargFlag;
Boolean missionInfoFlag;
Boolean commTryFlag;
Boolean mapZoomFlag;
Boolean framerateFlag;
Boolean escortMenuFlag;
Boolean escortGroupFlag[kEscortTypes + 1];
Boolean escortCommandFlag[kEscortOrderKeys];
Boolean pauseKeyFlag;
short selEscortGroup;
short lastEscortCount;

#define kEscapePodDesc 13999
#define kMaxCredits    1610612735  /* 0x5fffffff */

/* takes the message back if it still stands there */
#define EraseCommMessage(string) \
    { \
        GetIndString(msg, kGameStrList, string); \
        if (pstrcmp(msg, (unsigned char *)commMsg) == 0) \
            DisplayComm((char *)"\p", 1, 0, kCommTextSize, &rgbWhite, 0, 0); \
    }

/* joins a Pascal string to the C string in msg, by way of name */
#define AppendPString(string) \
    { \
        pstrcpy(name, string); \
        PtoCstr(name); \
        strcat((char *)msg, (char *)name); \
    }

#define AppendKeyName(code) \
    { \
        GetIndString(name, kKeyNameStrList, code + 1); \
        PtoCstr(name); \
        strcat((char *)msg, (char *)name); \
    }

#define kNavNearest         16  /* behind the presets */
#define kBeyondSafeRangeSq  2000000.0
#define kNothingHereRangeSq 10000000.0

/* "Your .. has exploded" */
#define MakeExplodedMessage(outfitName, verb) \
    { \
        strcpy((char *)msg, ""); \
        StrcatIndCString((char *)msg, kGameStrList, kStrYour); \
        strcat((char *)msg, " "); \
        AppendPString(outfitName); \
        strcat((char *)msg, " "); \
        StrcatIndCString((char *)msg, kGameStrList, verb); \
        CtoPstr((char *)msg); \
    }

/* one frame of the player's ship: keys, clicks, movement, weapons, jumps */
// i386 0x00068390 ppc 0x00070b28
void HandlePlayer(ShipObj *player)
{
    short fuelCap;
    short i;
    short j;
    short n;
    short sys;
    short count;
    short days;
    short num;
    Boolean jumping;
    short turnStep;
    Point pt;
    float dist;
    float angle;
    Boolean ok;
    Rect box;
    Rect hit;
    Str255 msg;
    Str255 name;
    FloatPoint pos;
    FloatPoint dest;
    FloatPoint origin;
    short groupCount[kEscortTypes];
    float speed;
    float oldHeading;
    Boolean linked[kNavSlots];
    Boolean canJump;
    short dir;
    short val;
    Boolean found;
    Boolean closeEscortMenu;
    Boolean autoTurn;
    Boolean seesUntargetable;
    Boolean seesCloaked;
    Boolean disabled;
    Boolean dying;
    Boolean destructing;
    Boolean routeDone;
    Boolean hasEscorts;

    quickKeyCheckResult = 0;
    if (settings.windowed == 0 && settings.noHyperGamma == 0 && ignoreKeys == 0) {
        if (player->jumpTimer > 0.0f) {
            if (hyperGamma < 0.0)
                hyperGamma = 0;
            if (hyperGamma > 100.0)
                hyperGamma = 100.0f;
            if (!screenFaded && hyperGamma > 0.0)
                FadeWhiteIn();
        } else if (hyperGamma >= 0.0) {
            hyperGamma = -1.0f;
            FadeWhiteOut();
        }
    }
    if (cheatsActive == 0)
        gameFrozen = 0;

    /* held by a tractor beam: takes on the speed of that ship */
    if (player->tractorShip != -1) {
        if (player->tractorShip != player->index) {
            if (!shipData[player->tractorShip].active
                    || IsDisabled(&shipData[player->tractorShip])
                    || IsDying(&shipData[player->tractorShip])) {
                player->tractorShip = -1;
                player->tractorTick = 0;
            }
        }
        speed = ShipAccelRate(shipData) * 0.25;
        if (player->tractorShip == player->index) {
            pos.x = 0.0f;
            pos.y = 0.0f;
        } else {
            pos.x = shipData[player->tractorShip].vel.x;
            pos.y = shipData[player->tractorShip].vel.y;
        }
        if (player->vel.x > pos.x + speed)
            player->vel.x -= speed;
        if (player->vel.x < pos.x - speed)
            player->vel.x += speed;
        if (player->vel.y > pos.y + speed)
            player->vel.y -= speed;
        if (player->vel.y < pos.y - speed)
            player->vel.y += speed;
        if (FloatAbs(player->vel.x - pos.x) < speed)
            player->vel.x = pos.x;
        if (FloatAbs(player->vel.y - pos.y) < speed)
            player->vel.y = pos.y;
        if (TicksReached(player->tractorTick, 30))
            player->tractorShip = -1;
    }

    oldHeading = player->heading;
    playerTurnedThisFrame = 0;
    if (player->jumpTimer <= 0.0f)
        WrapPlayerPosition();
    if (player->targetKind == kTargetShip && player->targetShip != -1) {
        if (!shipData[player->targetShip].active
                || IsDying(&shipData[player->targetShip])
                || AIShipIsEmergingFromHypergate(&shipData[player->targetShip])
                || (ShipIsCloaked(&shipData[player->targetShip])
                    && shipData[player->targetShip].parentShip != 0
                    && !ShipCanTargetCloakedShips(player))) {
            player->targetShip = -1;
            statusRedraw[kRedrawTarg] = 1;
        }
    }

    /* the ship is gone: the game is over */
    if (!player->active) {
        player->targetShip = -1;
        player->targetStellar = -1;
        if (player->deathTimer > -240.0f) {
            player->deathTimer -= 1.0f;
        } else {
            if (playerSabotaged != 0) {
                for (i = 0; i < kMaxOutfits; i++) {
                    if (shipSystems[i] > 0) {
                        for (j = 0; j < kOutfMods; j++) {
                            if (outfitSystem[i].modType[j] == kOutfModBomb
                                    && outfitSystem[i].modVal[j] > 0) {
                                SetRetainedWindow(gWind, false);
                                HideCursorSprite();
                                RefreshSAT();
                                ShowTheCursor();
                                LoadDescription(textShowString, outfitSystem[i].modVal[j]);
                                ShowTextDialog(0, 0, 1);
                                SetRetainedWindow(gWind, true);
                                SetAllKeyCmdFlags();
                                break;
                            }
                        }
                    }
                }
            }
            gPause = 1;
        }
        if (QuickKeyCheck(keyPrefs.cheatRevive)) {
            ResetPlayer(1);
            player->targetShip = -1;
            player->selectedWeapon = -1;
            RedrawStatus(1);
            RedrawComm(0);
        }
        return;
    }

    disabled = IsDisabled(player);
    if (disabled && player->jumpTimer > 0.0f) {
        speed = (TickCount() - player->jumpTick) * shipClass[player->type].mobilityFactor
                / (WarpSoundDuration() * 0.01);
        if (shipClass[player->type].mobilityFactor != 0)
            speed -= 35.0 / shipClass[player->type].mobilityFactor;
        if (speed > 0.0) {
            if (speed > ShipMaxSpeed(player))
                speed = ShipMaxSpeed(player);
            player->vel.x = 0;
            player->vel.y = 0;
            Accel(player->heading, speed, &player->vel);
        }
        player->jumpTimer = -1.0f;
        GetIndString(msg, kGameStrList, kStrShipDisabledInJump);
        DisplayComm((char *)msg, kCommFramesNotice, 0, kCommTextSize, &rgbWhite, 0, 0);
        if (ST_IsSoundPlaying(warpUpSnd[0])) {
            ST_HaltSound(warpUpSnd[0]);
            warpSoundDone = 0;
        }
        if (ST_IsSoundPlaying(warpUpSnd[1])) {
            ST_HaltSound(warpUpSnd[1]);
            warpSoundDone = 0;
        }
        PlaySound(beepSnd[kBeepAttention], 50, gSoundVolume, gSoundVolume);
    }

    dying = IsDying(player);
    if (disabled) {
        player->vel.x *= 0.995;
        player->vel.y *= 0.995;
    } else {
        player->boarded = 0;
    }
    if (playerRepairInhibit >= 0.0)
        playerRepairInhibit -= gSpeedMult;
    if (disabled && playerRepairInhibit < 0.0 && ShipCanSelfRepair(player)) {
        if (shipClass[player->type].flags & kShipArmorDisableTenth)
            player->armor = ShipArmorCapacity(player) * kTenthArmorFraction + kArmorPoint;
        else
            player->armor = ShipArmorCapacity(player) * kDisableArmorFraction + kArmorPoint;
        GetIndString(msg, kGameStrList, kStrPropulsionRepaired);
        DisplayComm((char *)msg, kCommFramesNotice, 0, kCommTextSize, &rgbWhite, 0, 0);
        PlaySound(beepSnd[kBeepMessage], 1, gSoundVolume, gSoundVolume);
    }
    if (!disabled)
        HandleShipPointDefense(player);

    autoTurn = 0;
    if (frameCounter % 60 == 0) {
        oldPlayerThreatened = playerThreatened;
        playerThreatened = IsPlayerThreatened();
        if (playerThreatened && !oldPlayerThreatened && player->escapePods <= 0) {
            PlaySound(redAlertSnd, 5, gSoundVolume, gSoundVolume);
            if (settings.volume <= 1)
                alertSpritePending = 30;
        }
    }

    /* the escape pod is under way */
    if (player->escapePods > 0) {
        AdjustedAccel(player->heading,
                      ShipAccelRate(player) * gSpeedMult,
                      &player->vel, ShipMaxSpeed(player));
        player->pos.x += player->vel.x * gSpeedMult;
        player->pos.y += player->vel.y * gSpeedMult;
        player->escapePods--;
        if (player->escapePods == 0) {
            FadeScreenOut();
            ClearStarfield();
            ClearParticles(0);
            SWHideAllSprites(gSpriteWorld);
            SWSetPortToWindow(gSpriteWorld);
            ForeColor(blackColor);
            PaintRect(GetCWindowPortRect(gWind));
            FadeScreenIn();
            ShowTheCursor();
            SetRetainedWindow(gWind, false);
            SWSetPortToWindow(gSpriteWorld);
            ForeColor(blackColor);
            PaintRect(GetCWindowPortRect(gWind));
            ShowTheCursor();
            LoadDescription(textShowString, kEscapePodDesc);
            ShowTextDialog(0, 0, 1);
            SetRetainedWindow(gWind, true);
            SWSetPortToWindow(gSpriteWorld);
            ForeColor(blackColor);
            PaintRect(GetCWindowPortRect(gWind));
            FadeScreenOut();
            for (i = 0; i < kMaxActiveMissions; i++) {
                if (currentMissionObjectives[i].active) {
                    AbortMission(i, 1);
                    currentMissionObjectives[i].active = 0;
                }
            }
            n = player->curSystem;
            ResetPlayer(0);
            EvalMissionBitSetString(shipClass[shipData->type].onPurchase);
            DeleteAllComputerShips(1, 1);
            val = EscapeStellarSearch(n);
            if (val == -1)
                player->curSystem = 0;
            else
                player->curSystem = stellarData[val].system;
            mapScroll.h = systemData[player->curSystem].pos.h;
            mapScroll.v = systemData[player->curSystem].pos.v;
            for (i = 0; i < kMaxWeapTypes; i++) {
                player->weap[0].count = 0; /* BUG: clears weap[0] every pass, not weap[i] */
                player->weap[0].ammo = 0;
            }
            for (i = 0; i < kMaxWeapTypes; i++) {
                if (shipClass[player->type].weapAmmo[i] > 0) {
                    if (weaponStats[i].ammoType >= 0
                            && weaponStats[i].ammoType < kMaxWeapTypes
                            && weaponStats[i].guidance != kGuidanceBay)
                        player->weap[weaponStats[i].ammoType].ammo =
                            shipClass[player->type].weapAmmo[i];
                    else
                        player->weap[i].ammo = shipClass[player->type].weapAmmo[i];
                }
                player->weap[i].count = shipClass[player->type].weapCount[i];
                player->weap[i].reloadTimer = 0;
                player->weap[i].burstCount = 0;
            }
            AutoSetExploration(player->curSystem, 0, 1);
            RandomizeStars();
            player->fuel = ShipFuelCapacity(player);
            player->shield = ShipShieldCapacity(player);
            /* BUG: the shield's capacity, not the armor's */
            player->armor = ShipShieldCapacity(player);
            SetupShipsInSystem(player->curSystem, 1);
            n = Rand(30) + 15;
            for (i = 0; i < n; i++)
                IncrementGameTime();
            HandleStellarSystemVisibility();
            pstrcpy(shipName, shipClass->name);
            PtoCstr(shipName);
            strcat((char *)shipName, " ");
            for (i = 0; i <= 3; i++) {
                NumToString(Rand(9) + 1, msg);
                PtoCstr(msg);
                strcat((char *)shipName, (char *)msg);
            }
            CtoPstr((char *)shipName);
            ForeColor(blackColor);
            PaintRect(GetCWindowPortRect(gWind));
            SetSystemBackgroundColor();
            PaintRect(&gSpriteWorld->windowFrameP->frameRect);
            ForeColor(blackColor);
            RefreshSAT();
            RedrawStatus(1);
            RedrawComm(0);
            statusRedraw[kRedrawTarg] = statusRedraw[kRedrawNav] = statusRedraw[kRedrawWeap] =
                statusRedraw[kRedrawFuel] = statusRedraw[kRedrawShield] = 1;
            for (i = 0; i < kMaxSystems; i++) {
                if (systemData[i].govt >= 0)
                    playerRecord[i] = govtData[systemData[i].govt].initialRec;
                else
                    playerRecord[i] = 0;
            }
            if (strictPlay) {
                ok = 0;
                for (i = 0; i < kNavSlots; i++) {
                    if (systemData[player->curSystem].navDefault[i] != -1) {
                        SavePilotFile(systemData[player->curSystem].navDefault[i]);
                        ok = 1;
                        break;
                    }
                }
                if (!ok)
                    SavePilotFile(0);
            }
            FadeScreenIn();
        }
        return;
    }

    /* a bomb aboard */
    if (playerSabotaged != 0) {
        if (sabotageCounter < 0.0f) {
            sabotageCounter = Rand(100);
        } else if (!dying) {
            sabotageCounter += gSpeedMult;
            if (sabotageCounter > 300.0f) {
                PlaySound(explodSnd[0], 100, gSoundVolume, gSoundVolume);
                if (playerSabotaged == 1) {
                    player->armor = -1.0f;
                    player->shield = -1.0f;
                    player->jumpTimer = -1.0f;
                    msg[0] = 0;
                    for (i = 0; i < kMaxOutfits; i++) {
                        if (shipSystems[i] > 0) {
                            for (j = 0; j < kOutfMods; j++) {
                                if (outfitSystem[i].modType[j] == kOutfModBomb) {
                                    if (shipSystems[i] > 1 && lcPluralOutfitName[i][0]) {
                                        MakeExplodedMessage(lcPluralOutfitName[i], kStrHaveExploded);
                                    } else if (shipSystems[i] == 1
                                            && lcOutfitName[i][0]) {
                                        MakeExplodedMessage(lcOutfitName[i], kStrHasExploded);
                                    }
                                    break;
                                }
                            }
                        }
                        if (msg[0])
                            break;
                    }
                    if (ST_IsSoundPlaying(warpUpSnd[0])) {
                        ST_HaltSound(warpUpSnd[0]);
                        warpSoundDone = 0;
                    }
                    if (ST_IsSoundPlaying(warpUpSnd[1])) {
                        ST_HaltSound(warpUpSnd[1]);
                        warpSoundDone = 0;
                    }
                    if (!msg[0]) {
                        if (leetMode)
                            pstrcpy(msg, "\pSomeone set up us the bomb!");
                        else
                            GetIndString(msg, kGameStrList, kStrBombExploded);
                    }
                    DisplayComm((char *)msg, kCommFramesLong, 0, kCommTextSize, &rgbWhite, 0, 0);
                } else {
                    for (i = 0; i < kMaxOutfits; i++) {
                        if (shipSystems[i] > 0) {
                            for (j = 0; j < kOutfMods; j++) {
                                if (outfitSystem[i].modType[j] == kOutfModNonlethalBomb) {
                                    if (shipSystems[i] > 1) {
                                        MakeExplodedMessage(lcPluralOutfitName[i], kStrHaveExploded);
                                    } else {
                                        MakeExplodedMessage(lcOutfitName[i], kStrHasExploded);
                                    }
                                    DisplayComm((char *)msg, kCommFramesHail, 0, kCommTextSize,
                                                &rgbWhite, 0, 0);
                                    if (outfitSystem[i].modVal[j] >= kFirstResourceID
                                            && outfitSystem[i].modVal[j]
                                               < kFirstResourceID + kMaxExplodTypes)
                                        CreateExplosion(
                                            player->pos,
                                            outfitSystem[i].modVal[j] - kFirstResourceID, 0, 1);
                                    shipSystems[i] = 0;
                                    DamageShip(player, &player->pos, 0,
                                               Rand((ShipArmorCapacity(player) * kHalfArmorFraction
                                                     + kArmorPoint))
                                               + ShipArmorCapacity(player),
                                               0, -1, 0, 0, 1, 1, 1, 0);
                                    break;
                                }
                            }
                        }
                    }
                    statusRedraw[kRedrawShield] = 1;
                    ResetPlayerPrecalcedValues();
                }
            }
        }
    } else {
        sabotageCounter = 0;
    }

    /* keys and clicks: targets */
    if (QuickKeyCheck(keyPrefs.clearTarget) && KeyCheck(kOptionKeyCode)) {
        keyPressedThisFrame = 1;
        if (!navModeSelectFlag) {
            navModeSelectFlag = 1;
            if (player->targetShip != -1) {
                PlaySound(beepSnd[kBeepSelect], 1, gSoundVolume, gSoundVolume);
                player->targetShip = -1;
                statusRedraw[kRedrawTarg] = 1;
            }
        }
    }
    if (((QuickKeyCheck(keyPrefs.clearTarget) && !KeyCheck(kOptionKeyCode))
            || QuickKeyCheck(keyPrefs.hyperspace))
        && player->jumpTimer <= 0.0f) {
        keyPressedThisFrame = 1;
        if (!navModeSelectFlag) {
            navModeSelectFlag = 1;
            PlaySound(beepSnd[kBeepSelect], 1, gSoundVolume, gSoundVolume);
            statusRedraw[kRedrawNav] = 1;
            dockTarget = -1;
            dockPermission = -1;
            if (QuickKeyCheck(keyPrefs.clearTarget)) {
                player->navTargetKind = -1;
                player->targetStellar = -1;
                statusRedraw[kRedrawNav] = 1;
            }
            if (QuickKeyCheck(keyPrefs.hyperspace) && player->navTargetKind != kNavTargetLink) {
                player->navTargetKind = kNavTargetLink;
                player->targetStellar = -1;
                CueNextHyperRouteDest();
            }
        }
        if (QuickKeyCheck(keyPrefs.hyperspace))
            ShowFloatingMap();
    } else {
        navModeSelectFlag = 0;
    }

    if (QuickKeyCheck(keyPrefs.nextSystem)) {
        keyPressedThisFrame = 1;
        if (!navTargetSelectFlag && player->jumpTimer <= 0.0f) {
            navTargetSelectFlag = 1;
            statusRedraw[kRedrawNav] = 1;
            n = 0;
            for (i = 0; i < kNavSlots; i++) {
                linked[i] = 0;
                if (systemData[player->curSystem].links[i] != -1
                        && FindActiveCoLocatedSystem(systemData[player->curSystem].links[i])
                           != -1) {
                    linked[i] = 1;
                    n++;
                }
            }
            if (n > 0) {
                PlaySound(beepSnd[kBeepShort], 1, gSoundVolume, gSoundVolume);
                if (player->navTargetKind != kNavTargetLink)
                    player->targetStellar = -1;
                player->navTargetKind = kNavTargetLink;
                do {
                    player->targetStellar++;
                    if (player->targetStellar >= kNavSlots)
                        player->targetStellar = 0;
                    if (player->targetStellar < 0)
                        player->targetStellar = kNavSlots - 1;
                } while (!linked[player->targetStellar]);
            } else {
                player->targetStellar = -1;
            }
        }
        if (player->navTargetKind == kNavTargetLink)
            ShowFloatingMap();
    } else {
        navTargetSelectFlag = 0;
    }

    UPDATE_REGISTERED();

    if (player->jumpTimer <= 0.0f) {
        j = -1;
        if (QuickKeyCheck(k1KeyCode))
            j = 0;
        if (QuickKeyCheck(k2KeyCode))
            j = 1;
        if (QuickKeyCheck(k3KeyCode))
            j = 2;
        if (QuickKeyCheck(k4KeyCode))
            j = 3;
        for (i = 0; i <= kNavPresets - 1; i++) {
            if (QuickKeyCheck(keyPrefs.navPreset[i]))
                j = i;
        }
        if (QuickKeyCheck(kF5KeyCode) || (QuickKeyCheck(kCommandKeyCode) && QuickKeyCheck(k5KeyCode)))
            j = kNavNearest;
        if (j != -1) {
            keyPressedThisFrame = 1;
            if (!navDefaultSelectFlag) {
                navDefaultSelectFlag = 1;
                if (j != kNavNearest)
                    n = systemData[player->curSystem].navDefault[j];
                else
                    n = FindNearestStellar(shipData);
                if (n != -1 && stellarData[n].system == player->curSystem) {
                    PlaySound(beepSnd[kBeepSelect], 1, gSoundVolume, gSoundVolume);
                    if (player->navTargetKind != kNavTargetStellar || player->targetStellar != n) {
                        navTargetExpand = kTargetExpandStart;
                        player->targetStellar = n;
                        statusRedraw[kRedrawNav] = 1;
                        player->navTargetKind = kNavTargetStellar;
                        dockTarget = -1;
                        dockPermission = -1;
                    }
                }
            }
        } else {
            navDefaultSelectFlag = 0;
        }
    }

    if (QuickKeyCheck(keyPrefs.targetNext)) {
        keyPressedThisFrame = 1;
        if (!weapTargetSelectFlag) {
            weapTargetSelectFlag = 1;
            statusRedraw[kRedrawTarg] = 1;
            if (player->targetKind == kTargetShip) {
                PlaySound(beepSnd[kBeepShort], 1, gSoundVolume, gSoundVolume);
                if (QuickKeyCheck(kShiftKeyCode))
                    n = FindPrevShipInSystem(player->targetShip, player->curSystem);
                else
                    n = FindNextShipInSystem(player->targetShip, player->curSystem);
                if (n != player->targetShip && n != player->index) {
                    player->targetShip = n;
                    if (SWIsSpriteInRect(shipData[n].sprite, &gSpriteWorld->windRect))
                        weapTargetExpand = kTargetExpandStart;
                    else
                        weapTargetExpand = 0;
                } else {
                    player->targetShip = -1;
                }
            }
        }
    } else if (Button()) {
        if (!weapTargetSelectFlag) {
            weapTargetSelectFlag = 1;
            n = player->targetShip;
            SWSetPortToWindow(gSpriteWorld);
            GetMouse(&pt);
            box = *GetCWindowPortRect(gWind);
            box.right -= kStatusBarWidth;
            if (escortMenuOnscreen > 0 && PtInRect(pt, &escortMenuRect)) {
                for (i = 0; i < kEscortTypes + 1; i++) {
                    hit.left = escortMenuRect.left + kEscortMenuBarInset;
                    hit.right = escortMenuRect.right - kEscortMenuBarInset;
                    hit.top = escortMenuRect.top + kEscortMenuBarTop + i * kEscortMenuStepHigh;
                    hit.bottom = escortMenuRect.top + kEscortMenuBarBottom + i * kEscortMenuStepHigh;
                    if (PtInRect(pt, &hit)) {
                        if (selEscortGroup != i - 1) {
                            selEscortGroup = i - 1;
                            ShowEscortMenu();
                            lastEscortMenuTime = TickCount();
                        }
                        break;
                    }
                }
            } else if (showFloatingMap > 0 && player->jumpTimer <= 0.0f
                    && PtInRect(pt, &floatingMapRect)) {
                hit.left = hit.right = (floatingMapRect.left + floatingMapRect.right) / 2;
                hit.top = hit.bottom = (floatingMapRect.top + floatingMapRect.bottom) / 2;
                InsetRect(&hit, -8, -8);
                if (PtInRect(pt, &hit)) {
                    player->navTargetKind = kNavTargetLink;
                    player->targetStellar = -1;
                    statusRedraw[kRedrawNav] = 1;
                    ShowFloatingMap();
                    PlaySound(beepSnd[kBeepShort], 1, gSoundVolume, gSoundVolume);
                } else {
                    for (i = 0; i < kNavSlots; i++) {
                        if (systemData[player->curSystem].links[i] != -1
                                && FindActiveCoLocatedSystem(systemData[player->curSystem].links[i])
                                   != -1) {
                            hit.left = hit.right =
                                (floatingMapRect.left + floatingMapRect.right) / 2
                                + (systemData[systemData[player->curSystem].links[i]].pos.h
                                   - systemData[player->curSystem].pos.h)
                                  / floatingMapZoom
                                ;
                            hit.top = hit.bottom =
                                (floatingMapRect.top + floatingMapRect.bottom) / 2
                                + (systemData[systemData[player->curSystem].links[i]].pos.v
                                   - systemData[player->curSystem].pos.v)
                                  / floatingMapZoom
                                ;
                            if (floatingMapZoom <= 0.5)
                                InsetRect(&hit, -12, -12);
                            else
                                InsetRect(&hit, -8, -8);
                            if (PtInRect(pt, &hit)) {
                                player->targetStellar = i;
                                player->navTargetKind = kNavTargetLink;
                                statusRedraw[kRedrawNav] = 1;
                                ShowFloatingMap();
                                PlaySound(beepSnd[kBeepShort], 1, gSoundVolume, gSoundVolume);
                                break;
                            }
                        }
                    }
                }
            } else if (PtInRect(pt, &box)) {
                seesUntargetable = ShipCanTargetUntargetableShips(shipData);
                seesCloaked = ShipCanTargetCloakedShips(shipData);
                if (player->active && player->sprite != NULL) {
                    box = player->sprite->destFrameRect;
                    if (box.right - box.left < kMinHotRectSize)
                        InsetRect(&box, kHotRectInset, kHotRectInset);
                    if (PtInRect(pt, &box))
                        player->targetShip = -1;
                }
                for (i = 1; i < kMaxShips; i++) {
                    if (shipData[i].active
                            && !IsDying(&shipData[i])
                            && (!ShipIsCloaked(&shipData[i]) || seesCloaked
                                || shipData[i].parentShip == 0)
                            && shipData[i].curSystem == player->curSystem
                            && (seesUntargetable
                                || !(shipClass[shipData[i].type].flags2
                                     & kShipUntargetable))
                            && shipData[i].sprite != NULL) {
                        box = shipData[i].sprite->destFrameRect;
                        if (box.right - box.left < kMinHotRectSize)
                            InsetRect(&box, kHotRectInset, kHotRectInset);
                        if (PtInRect(pt, &box)) {
                            player->targetShip = i;
                            break;
                        }
                    }
                }
                if (player->targetShip != n) {
                    if (player->targetKind == kTargetShip) {
                        statusRedraw[kRedrawTarg] = 1;
                        if (player->targetShip != -1)
                            PlaySound(beepSnd[kBeepShort], 1, gSoundVolume, gSoundVolume);
                        else
                            PlaySound(beepSnd[kBeepSelect], 1, gSoundVolume, gSoundVolume);
                        if (player->targetShip != -1) {
                            if (SWIsSpriteInRect(shipData[player->targetShip].sprite,
                                    &gSpriteWorld->windRect))
                                weapTargetExpand = kTargetExpandStart;
                            else
                                weapTargetExpand = 0;
                        }
                    }
                } else if (player->jumpTimer <= 0.0f) {
                    for (i = 0; i < kNavSlots; i++) {
                        if (stellarSprite[i] != NULL && stellarSprite[i]->isVisible) {
                            j = stellarSprite[i]->userData;
                            if (stellarData[j].loaded) {
                                box = stellarSprite[i]->destFrameRect;
                                if (box.right - box.left < kMinHotRectSize)
                                    InsetRect(&box, kHotRectInset, kHotRectInset);
                                if (PtInRect(pt, &box)) {
                                    if (player->targetStellar != j
                                            || player->navTargetKind != kNavTargetStellar) {
                                        PlaySound(beepSnd[kBeepSelect], 1, gSoundVolume, gSoundVolume);
                                        player->targetStellar = j;
                                        navTargetExpand = kTargetExpandStart;
                                        statusRedraw[kRedrawNav] = 1;
                                        player->navTargetKind = kNavTargetStellar;
                                        dockTarget = -1;
                                        dockPermission = -1;
                                        break;
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    } else {
        weapTargetSelectFlag = 0;
    }

    /* keys: map, landing, boarding */
    if (QuickKeyCheck(keyPrefs.map)) {
        keyPressedThisFrame = 1;
        if (!mapTryFlag && player->jumpTimer <= 0.0f && shipData->deathTimer <= 0.0f
                && fadePending[0] == 0 && fadePending[1] == 0
                && frameCounter >= 0) {
            PlaySound(beepSnd[kBeepShort], 1, gSoundVolume, gSoundVolume);
            SetRetainedWindow(gWind, false);
            HideCursorSprite();
            RefreshSAT();
            ShowTheCursor();
            hypergateMapMode = 0;
            DoSystemMap();
            PlaySound(beepSnd[kBeepSelect], 1, gSoundVolume, gSoundVolume);
            SetRetainedWindow(gWind, true);
            SWSetPortToWindow(gSpriteWorld);
            RedrawStatus(1);
            RedrawComm(0);
            SetAllKeyCmdFlags();
        } else {
            mapTryFlag = 1;
        }
    } else {
        mapTryFlag = 0;
    }

    if (QuickKeyCheck(keyPrefs.land) && player->deathTimer <= 0.0f
            && player->escapePods <= 0 && player->jumpTimer <= 0.0f) {
        keyPressedThisFrame = 1;
        if (player->navTargetKind != kNavTargetStellar || player->targetStellar == -1) {
            n = FindNearestStellar(player);
            if (n != -1) {
                statusRedraw[kRedrawNav] = 1;
                player->navTargetKind = kNavTargetStellar;
                player->targetStellar = n;
                navTargetExpand = kTargetExpandStart;
            }
        }
        if (!dockTryFlag && player->navTargetKind == kNavTargetStellar
                && player->targetStellar != -1) {
            dockTryFlag = 1;
            HandlePlayerDockRequest();
        }
    } else {
        dockTryFlag = 0;
    }
    if (dockTarget != -1 && !dockTryFlag)
        HandlePlayerDockApproach();

    if (QuickKeyCheck(keyPrefs.board)) {
        keyPressedThisFrame = 1;
        HandlePlayerBoardAttempt();
    } else {
        boardTryFlag = 0;
    }

    if (QuickKeyCheck(keyPrefs.targetNearest)) {
        keyPressedThisFrame = 1;
        if (!weapCloseTargFlag) {
            if (QuickKeyCheck(kOptionKeyCode))
                n = FindNearestShipToPlayer();
            else
                n = FindNearestThreatToPlayer();
            weapCloseTargFlag = 1;
            if (n != -1 && player->targetKind == kTargetShip && n != player->targetShip) {
                PlaySound(beepSnd[kBeepShort], 1, gSoundVolume, gSoundVolume);
                statusRedraw[kRedrawTarg] = 1;
                player->targetKind = kTargetShip;
                player->targetShip = n;
                if (SWIsSpriteInRect(shipData[n].sprite, &gSpriteWorld->windRect))
                    weapTargetExpand = kTargetExpandStart;
                else
                    weapTargetExpand = 0;
            } else if (n == -1) {
                PlaySound(beepSnd[kBeepDenied], 1, gSoundVolume, gSoundVolume);
            }
        }
    } else {
        weapCloseTargFlag = 0;
    }

    /* keys: weapons */
    if (player->jumpTimer <= 0.0f && QuickKeyCheck(keyPrefs.firePrimary)
            && player->aiTimer <= 0.0f && !disabled) {
        keyPressedThisFrame = 1;
        for (i = 0; i < kMaxWeapTypes; i++) {
            if (player->weap[i].count > 0 && !(weaponStats[i].flags & kWeapSecondary))
                FirePlayerWeapon(i);
        }
    }
    if (player->jumpTimer <= 0.0f && QuickKeyCheck(keyPrefs.fireSecondary)
            && player->selectedWeapon != -1 && player->aiTimer <= 0.0f && !disabled) {
        keyPressedThisFrame = 1;
        FirePlayerWeapon(player->selectedWeapon);
    }
    /* BUG: tests Flags where Flags2 is meant */
    if (player->selectedWeapon != -1
            && (weaponStats[player->selectedWeapon].flags & kWeapPersistentSmoke)
            && !WeaponHasAmmo(player, player->selectedWeapon)) {
        player->selectedWeapon = -1;
        statusRedraw[kRedrawWeap] = 1;
    }

    if (QuickKeyCheck(keyPrefs.selectSecondary)) {
        keyPressedThisFrame = 1;
        if (!weapSelectFlag) {
            weapSelectFlag = 1;
            n = 0;
            for (i = 0; i < kMaxWeapTypes; i++) {
                if (player->weap[i].count > 0
                        && (weaponStats[i].flags & kWeapSecondary)
                        && (weaponStats[i].guidance < kGuidancePointDef
                            || weaponStats[i].guidance == kGuidanceBay)) {
                    if (weaponStats[i].flags2 & kWeapHideIfNoAmmo) {
                        if (WeaponHasAmmo(player, i))
                            n++;
                    } else {
                        n++;
                    }
                }
            }
            if (n > 0) {
                statusRedraw[kRedrawWeap] = 1;
                PlaySound(beepSnd[kBeepShort], 1, gSoundVolume, gSoundVolume);
                if (QuickKeyCheck(kOptionKeyCode))
                    val = -1;
                else
                    val = 1;
                ok = 0;
                while (!ok) {
                    player->selectedWeapon += val;
                    while (player->selectedWeapon >= kMaxWeapTypes)
                        player->selectedWeapon -= kMaxWeapTypes;
                    while (player->selectedWeapon < 0)
                        player->selectedWeapon += kMaxWeapTypes;
                    if (player->selectedWeapon >= 0 && player->selectedWeapon < kMaxWeapTypes) {
                        if (player->weap[player->selectedWeapon].count > 0
                                && (weaponStats[player->selectedWeapon].flags
                                    & kWeapSecondary)
                                && (weaponStats[player->selectedWeapon].guidance < kGuidancePointDef
                                    || weaponStats[player->selectedWeapon].guidance
                                       == kGuidanceBay)) {
                            if (weaponStats[player->selectedWeapon].flags2 & kWeapHideIfNoAmmo) {
                                if (WeaponHasAmmo(player, player->selectedWeapon))
                                    ok = 1;
                            } else
                                ok = 1;
                        }
                    } else {
                        ok = 0;
                    }
                }
            } else {
                PlaySound(beepSnd[kBeepDenied], 1, gSoundVolume, gSoundVolume);
            }
        }
    } else {
        weapSelectFlag = 0;
    }

    if (QuickKeyCheck(keyPrefs.deselectSecondary) && player->selectedWeapon != -1) {
        keyPressedThisFrame = 1;
        player->selectedWeapon = -1;
        statusRedraw[kRedrawWeap] = 1;
        PlaySound(beepSnd[kBeepShort], 1, gSoundVolume, gSoundVolume);
    }

    for (i = 0; i < kMaxWeapTypes; i++) {
        if (player->weap[i].count > 0) {
            if (player->weap[i].reloadTimer > 0.0f)
                player->weap[i].reloadTimer -= gSpeedMult;
            else
                player->weap[i].reloadTimer = 0;
            if ((weaponStats[i].seeker & kWeapSeekNoFireIonized)
                    && ShipIonizationFactor(player) > 0.0f)
                player->weap[i].reloadTimer = 1.0f;
        }
    }

    if (QuickKeyCheck(keyPrefs.faceTarget) && player->jumpTimer <= 0.0f) {
        keyPressedThisFrame = 1;
        if (player->targetShip != -1) {
            if (player->targetStellar == -1) {
                player->desiredHeading = CalcInterceptAngle(&player->pos,
                                                            &shipData[player->targetShip].pos);
            } else if (QuickKeyCheck(kOptionKeyCode)) {
                origin = XYShortToFloat(stellarData[player->targetStellar].pos);
                player->desiredHeading = CalcInterceptAngle(&player->pos, &origin);
            } else {
                player->desiredHeading = CalcInterceptAngle(&player->pos,
                                                            &shipData[player->targetShip].pos);
            }
            autoTurn = 1;
        } else if (player->targetStellar != -1) {
            origin = XYShortToFloat(stellarData[player->targetStellar].pos);
            player->desiredHeading = CalcInterceptAngle(&player->pos, &origin);
            autoTurn = 1;
        }
    }
    if (player->navTargetKind == kNavTargetLink) {
        dockTarget = -1;
        dockPermission = -1;
        if (player->targetStellar != -1 && player->jumpTimer > 0.0f
                && (ShipCanExpiditeJumps(player)
                    || (abs((short)player->vel.x) < 2
                        && abs((short)player->vel.y) < 2))) {
            pos.x = systemData[player->curSystem].pos.h;
            pos.y = systemData[player->curSystem].pos.v;
            j = systemData[player->curSystem].links[player->targetStellar];
            dest.x = systemData[j].pos.h;
            dest.y = systemData[j].pos.v;
            player->desiredHeading = CalcInterceptAngle(&pos, &dest);
            autoTurn = 1;
        }
    }

    /* the jump: its key, the charging, the arrival in the other system */
    jumping = 0;
    if ((QuickKeyCheck(keyPrefs.jump) && !IsDisabled(player)) || player->jumpTimer > 0.0f) {
        keyPressedThisFrame = 1;
        if (player->navTargetKind == kNavTargetLink
                && player->targetStellar != -1
                && player->jumpTimer != kJumpingIn
                && player->fuel >= kHyperFuelUnitF) {
            canJump = 1;
            for (i = 0; i < kNavSlots; i++) {
                if (systemData[player->curSystem].navDefault[i] != -1
                        && !(stellarData[systemData[player->curSystem].navDefault[i]].flags2
                             & kSpobGateOrWormhole)) {
                    origin.x = origin.y = 0;
                    dist = ShipHyperSafeDist(player);
                    if (FloatAbs(XYFloatSquaredDist(&origin, &player->pos)) <= dist)
                        canJump = 0;
                }
            }
            if (player->tractorShip != -1 && player->tractorShip != player->index)
                canJump = 0;
            if (canJump || player->jumpTimer > 0.0f) {
                if (commMsg[0] > 0) {
                    EraseCommMessage(kStrTooCloseToJump);
                    EraseCommMessage(kStrHeldByTractorBeam);
                    EraseCommMessage(kStrBeyondSafeRange);
                    EraseCommMessage(kStrNothingToFindHere);
                }
                if (canJump && player->jumpTimer <= 0.0f) {
                    num = 0;
                    n = -1;
                    for (i = 1; i < kMaxShips; i++) {
                        if (shipData[i].active
                                && shipData[i].parentShip == 0
                                && shipData[i].aiType == kAITypeFighter
                                && !AIShipHasFuelForJump(&shipData[i])
                                && !(shipClass[shipData[i].type].flags2
                                     & kShipNoFighterVoice)) {
                            num++;
                            n = shipData[i].type;
                        }
                    }
                    if (num > 0) {
                        pstrcpy(msg, shipClass[n].name);
                        PtoCstr(msg);
                        strcat((char *)msg, ":  ");
                        if (num == 1)
                            StrcatIndCString((char *)msg, kGameStrList,
                                             Rand(2) + kStrWaitForMeFirst);
                        else
                            StrcatIndCString((char *)msg, kGameStrList,
                                             Rand(2) + kStrWaitForUsFirst);
                        CtoPstr((char *)msg);
                        DisplayComm((char *)msg, kCommFramesNotice, 0,
                                    kCommTextSize, &rgbWhite, 0, 0);
                        PlaySound(beepSnd[kBeepMessage], 50, gSoundVolume, gSoundVolume);
                    }
                }
                if (ShipCanExpiditeJumps(player)
                        || (abs((short)player->vel.x) < 2
                            && abs((short)player->vel.y) < 2)) {
                    jumping = 1;
                    if ((shipClass[player->type].shanFlags & kShanFoldingParts)
                            && !(shipClass[player->type].shanFlags & kShanUnfoldsWhenFiring)
                            && player->foldSet > 0)
                        player->foldDir = -1;
                    if (player->jumpTimer <= 1.0f) {
                        player->jumpTimer = 2.0f;
                        player->jumpTick = TickCount();
                        statusRedraw[kRedrawNav] = 1;
                        newbieFlag = kNewbieHintsOff;
                        if (doubleTime) {
                            if (!ST_IsSoundPlaying(warpUpSnd[1])) {
                                warpUpSoundSpec.handle = warpUpSnd[1];
                                AdjustWarpSoundSpeed(shipClass[player->type].mobilityFactor);
                                ST_PlaySoundParam(&warpUpSoundSpec);
                                warpSoundDone = 0;
                            }
                        } else if (!ST_IsSoundPlaying(warpUpSnd[0])) {
                            warpUpSoundSpec.handle = warpUpSnd[0];
                            AdjustWarpSoundSpeed(shipClass[player->type].mobilityFactor);
                            ST_PlaySoundParam(&warpUpSoundSpec);
                            warpSoundDone = 0;
                        }
                    }
                } else {
                    player->jumpTick = TickCount();
                    player->jumpTimer = 1.0f;
                    if (ShipIsInertialess(player)) {
                        player->inertialessSpeed -= ShipAccelRate(player) * gSpeedMult;
                        if (player->inertialessSpeed < 0.0f)
                            player->inertialessSpeed = 0;
                    } else {
                        pos.x = pos.y = 0;
                        dest.x = player->vel.x * kVelocityScale;
                        dest.y = player->vel.y * kVelocityScale;
                        player->desiredHeading = CalcInterceptAngle(&dest, &pos);
                        autoTurn = 1;
                        if (abs(AngularDifference(player->desiredHeading, player->heading))
                                  < (ShipTurnRate(player) + 1.0f > 20.0f
                                     ? ShipTurnRate(player) + 1.0f : 20.0f)) {
                            Accel(player->heading, ShipAccelRate(player), &player->vel);
                            if (player->engineGlow < kThrustGlow)
                                player->engineGlow += 3;
                        }
                        player->vel.x *= 0.992;
                        player->vel.y *= 0.992;
                    }
                }
            } else {
                if (!jumpTryFlag) {
                    PlaySound(beepSnd[kBeepDenied], 1, gSoundVolume, gSoundVolume);
                    if (player->tractorShip != -1 && player->tractorShip != player->index)
                        GetIndString(msg, kGameStrList, kStrHeldByTractorBeam);
                    else
                        GetIndString(msg, kGameStrList, kStrTooCloseToJump);
                    DisplayComm((char *)msg, kCommFramesLong, 0, kCommTextSize, &rgbWhite, 0, 0);
                } else {
                    player->jumpTimer = 0;
                }
            }
        } else if (!jumpTryFlag) {
            if (newbieFlag <= kNewbieToldAll && !disabled
                    && newbieString[kNewbieSelectDestination][0] != 0) {
                if (player->navTargetKind != kNavTargetLink || player->targetStellar == -1) {
                    PlaySound(beepSnd[kBeepDenied], 1, gSoundVolume, gSoundVolume);
                    DisplayComm((char *)newbieString[kNewbieSelectDestination], kCommFramesLong, 0,
                                kCommTextSize, &rgbWhite, 0, 0);
                }
            } else if (player->navTargetKind == kNavTargetLink
                    && player->targetStellar != -1
                    && player->jumpTimer != kJumpingIn
                    && player->fuel < kHyperFuelUnitF) {
                PlaySound(beepSnd[kBeepDenied], 1, gSoundVolume, gSoundVolume);
                DisplayComm((char *)fuelString[kFuelTooLowToJump], kCommFrames, 0, kCommTextSize,
                            &rgbWhite, 0, 0);
            }
        }
        jumpTryFlag = 1;
    } else {
        jumpTryFlag = 0;
    }

    if ((jumping || player->jumpTimer > 1.0f) && !disabled) {
        MakeEscortsHyperWithParent(player);
        player->jumpTimer += gSpeedMult;
        if (!ShipCanExpiditeJumps(player)) {
            player->vel.x *= 0.98;
            player->vel.y *= 0.98;
        }
        if (player->jumpTimer > 30.0f) {
            if (!ST_IsSoundPlaying(warpUpSnd[0]) && !ST_IsSoundPlaying(warpUpSnd[1]))
                warpSoundDone = 1;
        }
        if (player->jumpTimer >= 30.0f && warpSoundDone) {
            warpSoundDone = 0;
            if (!ST_IsSoundPlaying(warpOutSnd))
                PlaySound(warpOutSnd, 50, gSoundVolume, gSoundVolume);
            player->pos.x = player->pos.y = 0;
            pos.x = systemData[systemData[player->curSystem].links[player->targetStellar]].pos.h;
            pos.y = systemData[systemData[player->curSystem].links[player->targetStellar]].pos.v;
            dest.x = systemData[player->curSystem].pos.h;
            dest.y = systemData[player->curSystem].pos.v;
            Accel(((CalcInterceptAngle(&dest, &pos) + kHalfCircle) % kFullCircle), 1350.0f,
                  &player->pos);
            player->vel.x = player->vel.y = 0;
            if (ShipIsInertialess(player))
                player->inertialessSpeed = ShipMaxSpeed(player);
            else
                Accel(player->heading, ShipMaxSpeed(player), &player->vel);
            sys = systemData[player->curSystem].links[player->targetStellar];
            player->prevSystem = player->curSystem;
            routeDone = 0;
            if (hyperRoute[1] != -1
                    && FindActiveCoLocatedSystem(sys)
                       == FindActiveCoLocatedSystem(hyperRoute[1])) {
                count = ShipJumpsPerJump(player);
                if (count > 1) {
                    for (i = 1; i < count; i++) {
                        sys = FindActiveCoLocatedSystem(hyperRoute[1]);
                        if (sys == -1)
                            break;
                        player->curSystem = sys;
                        ExploreNebulaeFromSystem(sys);
                        SpoolNextHyperRouteDest();
                        if (hyperRoute[1] == -1)
                            break;
                    }
                    routeDone = 1;
                }
            }
            player->curSystem = sys;
            ExploreNebulaeFromSystem(player->curSystem);
            player->navTargetKind = -1;
            player->targetStellar = -1;
            player->targetShip = -1;
            player->fuel -= kHyperFuelUnitF;
            SWSetPortToWorkArea(gSpriteWorld);
            ForeColor(whiteColor);
            PaintRect(&gSpriteWorld->workFrameP->frameRect);
            ForeColor(blackColor);
            if (useLegacyRenderingPipeline) {
                BlitPixieRectDrawProc(gSpriteWorld->workFrameP, gSpriteWorld->windowFrameP,
                             &gSpriteWorld->workFrameP->frameRect,
                             &gSpriteWorld->windowFrameP->frameRect);
            } else {
                SWSetPortToWindow(gSpriteWorld);
                CopyBits((BitMapPtr)*GetPortPixMap(gSpriteWorld->workFrameP->framePort),
                         (BitMapPtr)*GetPortPixMap(gSpriteWorld->windowFrameP->framePort),
                         &gSpriteWorld->workFrameP->frameRect,
                         &gSpriteWorld->windowFrameP->frameRect, srcCopy, NULL);
                QDFlushPortBuffer(gSpriteWorld->windowFrameP->framePort, NULL);
            }
            PropagateMissionBitEffects();
            if (systemData[shipData->curSystem].murk < 0)
                ClearStarfield();
            else
                RandomizeStars();
            ScrollStarfield(0.0f, 0.0f);
            EraseParticlesOffscreen(gSpriteWorld);
            ClearParticles(1);
            statusRedraw[kRedrawNav] = 1;
            statusRedraw[kRedrawTarg] = 1;
            statusRedraw[kRedrawCargo] = 1;
            statusRedraw[kRedrawWeap] = 1;
            statusRedraw[kRedrawFuel] = 1;
            dockTarget = -1;
            dockPermission = -1;
            lastMissionStellar = -1;
            bribeRandom = -1;
            adviceRandom = Rand(kAdviceRange);
            weapLawFlag = 0;
            smuggleFlag = 0;
            newbieFlag = kNewbieHintsOff;
            antiEscortDelay = Rand(30) + 30;
            SWSetSpriteVisible(alertSprite, 0);
            alertSpritePending = 0;
            for (i = 0; i < kMaxMissions; i++)
                missionRandom[i] = Rand(kDailyRollRange) + 1;
            mapScroll.h = systemData[player->curSystem].pos.h;
            mapScroll.v = systemData[player->curSystem].pos.v;
            days = ShipHyperTransitTime(player);
            num = 0;
            for (i = 1; i < kMaxShips; i++) {
                if (shipData[i].active && shipData[i].parentShip == 0
                        && !IsDisabled(&shipData[i])) {
                    if (shipData[i].aiType == kAITypeFighter
                            && !AIShipHasFuelForJump(&shipData[i])) {
                        shipData[i].active = 0;
                        num++;
                    }
                    if (shipData[i].active) {
                        val = ShipHyperTransitTime(&shipData[i]);
                        if (val > days)
                            days = val;
                    }
                }
            }
            for (i = 0; i < days; i++)
                IncrementGameTime();
            HandleGlobalPriceFlux();
            HandleLocalPriceFlux();
            MissionHandlePlayerEnteredNewSystem();
            sys = FindFirstCoLocatedSystem(player->curSystem);
            if (systemData[sys].exploreLevel < kSystemExplored)
                systemData[sys].exploreLevel = kSystemExplored;
            if (systemData[player->curSystem].exploreLevel < kSystemExplored)
                systemData[player->curSystem].exploreLevel = kSystemExplored;
            AutoSetExploration(player->curSystem, 0, 1);
            player->jumpTimer = kJumpingIn;
            SetupShipsInSystem(player->curSystem, 0);
            SpawnBountyHunter();
            HandleStellarSystemVisibility();
            player->jumpTimer = 0;
            crashlog_print("entering system ");
            crashlog_print_num(sys + kFirstResourceID);
            crashlog_print(" (");
            crashlog_print_pstr(systemData[sys].name);
            crashlog_print(")\n");
            if (systemData[sys].message != -1) {
                DisplayMessage(systemData[sys].message);
            } else {
                n = Rand(3);
                strcpy((char *)msg, "");
                StrcatIndCString((char *)msg, kGameStrList, n + kStrEnteringThe);
                strcat((char *)msg, " ");
                AppendPString(systemData[sys].name);
                strcat((char *)msg, " ");
                StrcatIndCString((char *)msg, kGameStrList, kStrSystemOn);
                strcat((char *)msg, " ");
                DateToLongString(gameTime, (char *)name);
                strcat((char *)msg, (char *)name);
                strcat((char *)msg, ".");
                n = 0;
                for (i = 0; i < kNavSlots; i++) {
                    if (systemData[player->curSystem].navDefault[i] != -1)
                        n++;
                }
                if (n == 0) {
                    strcat((char *)msg, " ");
                    StrcatIndCString((char *)msg, kGameStrList, kStrNoStellars);
                }
                if (num > 0) {
                    strcat((char *)msg, "  (");
                    StrcatOrdinalNumber(num, (char *)msg, 1);
                    strcat((char *)msg, " ");
                    if (num == 1)
                        StrcatIndCString((char *)msg, kGameStrList, kStrFighterAbandoned);
                    else
                        StrcatIndCString((char *)msg, kGameStrList, kStrFightersAbandoned);
                    strcat((char *)msg, ")");
                }
                CtoPstr((char *)msg);
                DisplayComm((char *)msg, kCommFrames, 0, kCommTextSize, &rgbWhite, 0, 0);
            }
            if (hyperRoute[1] != -1 && !routeDone) {
                n = FindActiveCoLocatedSystem(hyperRoute[1]);
                if (n != FindActiveCoLocatedSystem(shipData->curSystem)) {
                    for (i = 0; i < kMaxHyperRoute; i++)
                        hyperRoute[i] = -1;
                }
            }
            SpoolNextHyperRouteDest();
            CueNextHyperRouteDest();
            DrawMapInFloatingFrame();
            killShots = 1;
            killBoxes = 1;
            killExplods = 1;
            killSmoke = 1;
            killAsteroids = 1;
            missionSoundID = -1;
            escortMenuOnscreen = 0;
            CreateAsteroids(0);
            ResetPlayerPrecalcedValues();
            if (shipClass[player->type].shanFlags & kShanUnfoldsWhenFiring) {
                player->foldSet = shipClass[player->type].baseSets - 1;
                player->foldDir = 0;
            } else {
                player->foldSet = 0;
                player->foldDir = 1;
            }
            player->frameTimer = 0;
            player->shieldGlow = 0;
            player->weapGlow = 0;
            SWHideAllSprites(gSpriteWorld);
            HandleStellarSystemVisibility();
            PrepareAllSprites();
            if (useLegacyRenderingPipeline)
                SWSetPortToWorkArea(gSpriteWorld);
            else
                SWSetPortToBackground(gSpriteWorld);
            SetSystemBackgroundColor();
            PaintRect(&gSpriteWorld->backFrameP->frameRect);
            SWSetPortToWorkArea(gSpriteWorld);
            SetSystemBackgroundColor();
            PaintRect(&gSpriteWorld->workFrameP->frameRect);
            SWSetPortToWindow(gSpriteWorld);
            RefreshSAT();
            RedrawComm(1);
            DoEscortPayment(days);
            return;
        } else if (player->jumpTimer > 30.0f) {
            if ((TickCount() - player->jumpTick)
                    > WarpSoundDuration()
                      / shipClass[player->type].mobilityFactor) {
                if (ST_IsSoundPlaying(warpUpSnd[0]))
                    ST_HaltSound(warpUpSnd[0]);
                if (ST_IsSoundPlaying(warpUpSnd[1]))
                    ST_HaltSound(warpUpSnd[1]);
                if (!warpSoundDone) {
                    warpSoundDone = 1;
                    PlaySound(warpOutSnd, 50, gSoundVolume, gSoundVolume);
                }
            }
        }
    } else if (player->jumpTimer == kJumpingIn) {
        player->jumpTimer = 0;
    }

    /* keys: steering and thrust */
    if (QuickKeyCheck(keyPrefs.reverse) && player->jumpTimer <= 0.0f && !disabled) {
        keyPressedThisFrame = 1;
        if (ShipIsInertialess(player)) {
            player->inertialessSpeed -= ShipAccelRate(player) * gSpeedMult;
            if (player->inertialessSpeed < 0.0)
                player->inertialessSpeed = 0;
        } else if (FloatAbs(player->vel.x) >= 0.05 || FloatAbs(player->vel.y) >= 0.05) {
            pos.x = pos.y = 0;
            dest.x = player->vel.x * 100.0;
            dest.y = player->vel.y * 100.0;
            player->desiredHeading = (CalcInterceptAngle(&pos, &dest) + kHalfCircle) % kFullCircle;
            autoTurn = 1;
        }
    }

    turnStep = ShipTurnRate(player);
    dir = 0;
    if (autoTurn
            && abs(AngularDifference(player->desiredHeading, player->heading))
               > turnStep * gSpeedMult
            && !disabled) {
        angle = player->desiredHeading - player->heading;
        while (angle >= kFullCircleF)
            angle -= kFullCircleF;
        while (angle < 0.0f)
            angle += kFullCircleF;
        if (angle > kHalfTurn) {
            player->heading -= (float)turnStep * gSpeedMult;
            dir = -1;
        } else {
            player->heading += (float)turnStep * gSpeedMult;
            dir = 1;
        }
    } else if (player->jumpTimer <= 0.0f && !disabled && !autoTurn
            && (QuickKeyCheck(keyPrefs.turnLeft) || QuickKeyCheck(keyPrefs.turnRight))) {
        keyPressedThisFrame = 1;
        if (QuickKeyCheck(keyPrefs.turnLeft) && !QuickKeyCheck(keyPrefs.turnRight)) {
            player->heading -= (float)turnStep * gSpeedMult;
            dir = -1;
        } else if (QuickKeyCheck(keyPrefs.turnRight)
                && !QuickKeyCheck(keyPrefs.turnLeft)) {
            player->heading += (float)turnStep * gSpeedMult;
            dir = 1;
        }
    }
    if (player->heading >= 360.0)
        player->heading -= 360.0;
    if (player->heading < 0.0)
        player->heading += 360.0;

    abOn = 0;
    if (QuickKeyCheck(keyPrefs.afterburner) && !disabled) {
        keyPressedThisFrame = 1;
        if (HasAfterburner(player) && player->jumpTimer <= 0.0f
                && player->fuel > 0.0f && player->aiTimer <= 0.0f
                && player->fuel >= ShipAfterburnerFuelUsage(player))
            abOn = 1;
    }

    if (player->aiTimer <= 0.0f && QuickKeyCheck(keyPrefs.accelerate)
            && player->jumpTimer <= 0.0f && !disabled) {
        keyPressedThisFrame = 1;
        if (ShipIsInertialess(player)) {
            player->inertialessSpeed += ShipAccelRate(player) * gSpeedMult;
            if (player->inertialessSpeed > ShipMaxSpeed(player))
                player->inertialessSpeed = ShipMaxSpeed(player);
        } else if (abOn && !gravitySourcesPresent) {
            AdjustedAccel(player->heading,
                          ShipAccelRate(player) * gSpeedMult,
                          &player->vel,
                          ShipMaxSpeed(player) * kAfterburnerSpeed);
        } else {
            AdjustedAccel(player->heading,
                          ShipAccelRate(player) * gSpeedMult,
                          &player->vel, ShipMaxSpeed(player));
        }
        if (player->engineGlow < kThrustGlow)
            player->engineGlow++;
    } else if (player->engineGlow > 0) {
        player->engineGlow--;
    }

    player->bankDir = 0;
    if (shipClass[player->type].shanFlags & kShanBanks) {
        if (dir != 0) {
            if (dir > 0 && player->frameTimer < 16.0f)
                player->frameTimer += gSpeedMult;
            if (dir < 0 && player->frameTimer > -16.0f)
                player->frameTimer -= gSpeedMult;
        } else {
            if (player->frameTimer >= gSpeedMult * 2.0)
                player->frameTimer -= gSpeedMult * 2.0;
            else if (player->frameTimer <= -gSpeedMult * 2.0)
                player->frameTimer += gSpeedMult * 2.0;
            else
                player->frameTimer = 0;
        }
        if ((dir > 0 || autoTurn) && player->frameTimer > 6.0f)
            player->bankDir = 1;
        else if ((dir < 0 || autoTurn) && player->frameTimer < -6.0f)
            player->bankDir = -1;
        else
            player->bankDir = 0;
        if (player->bankDir != 0
                && (shipClass[player->type].shanFlags & kShanFoldingParts)
                && player->engineGlow < kThrustGlow)
            player->engineGlow += 2;
    }

    if (player->aiTimer > 0.0f || player->jumpTimer > 0.0f) {
        if ((shipClass[player->type].shanFlags & kShanBanks) && player->jumpTimer > 30.0f)
            player->frameTimer = 0;
        if (player->engineGlow > 0)
            player->engineGlow--;
    }

    /* repair */
    if (player->shield < ShipShieldCapacity(player) && !dying && !disabled) {
        player->shield += ShipShieldRechargeRate(player) * gSpeedMult;
        statusRedraw[kRedrawShield] = 1;
    }
    if (player->armor < ShipArmorCapacity(player) && !dying && !IsDisabled(player)
            && playerRepairInhibit < 0.0) {
        player->armor += ShipArmorRechargeRate(player) * gSpeedMult;
        statusRedraw[kRedrawShield] = 1;
    }

    if (player->jumpTimer > 1.0f && !disabled) {
        pos.x = systemData[player->curSystem].pos.h;
        pos.y = systemData[player->curSystem].pos.v;
        j = systemData[player->curSystem].links[player->targetStellar];
        dest.x = systemData[j].pos.h;
        dest.y = systemData[j].pos.v;
        n = CalcInterceptAngle(&pos, &dest);
        if (abs(AngularDifference(player->heading, n))
                  <= (ShipTurnRate(player) > 30.0f ? ShipTurnRate(player) : 30.0f)) {
            /* faster with each hundredth of the warp sound that has been played; a heavy ship begins later */
            speed = (TickCount() - player->jumpTick) * shipClass[player->type].mobilityFactor
                    / (WarpSoundDuration() * 0.01);
            if (shipClass[player->type].mobilityFactor != 0) {
                speed -= (doubleTime ? 1.5 : 1.0) * 35.0 / shipClass[player->type].mobilityFactor;
            }
            if (speed > 0.0) {
                if (settings.noHyperGamma == 0)
                    hyperGamma = 5.0f * (speed - 55.0f);
                if (speed > 50.0f)
                    speed = 50.0f;
                Accel(player->heading, speed * gSpeedMult, &player->pos);
                if (player->engineGlow < kHiliteFull) {
                    player->engineGlow += 4;
                    if (player->engineGlow > kHiliteFull)
                        player->engineGlow = kHiliteFull;
                }
            }
        }
    }

    /* the ship moves */
    if (ShipIsInertialess(player)) {
        if (player->inertialessSpeed > playerMaxVel.x)
            player->inertialessSpeed = playerMaxVel.x;
        if (disabled) {
            player->inertialessSpeed *= 0.985;
            if (player->engineGlow > 0)
                player->engineGlow--;
        } else {
            n = player->inertialessSpeed * 32.0f * 0.75 / ShipMaxSpeed(player);
            if (n > kThrustGlow)
                n = kThrustGlow;
            if (player->engineGlow < n)
                player->engineGlow++;
            else
                player->engineGlow--;
        }
        AdjustInertialessShipVelocity(player);
    }

    if (player->vel.x > playerMaxVel.x)
        player->vel.x = playerMaxVel.x;
    if (player->vel.x < -playerMaxVel.x)
        player->vel.x = -playerMaxVel.x;
    if (player->vel.y > playerMaxVel.y)
        player->vel.y = playerMaxVel.y;
    if (player->vel.y < -playerMaxVel.y)
        player->vel.y = -playerMaxVel.y;
    player->pos.x += player->vel.x * gSpeedMult;
    player->pos.y += player->vel.y * gSpeedMult;

    if (player->navTargetKind == kNavTargetLink && player->targetStellar != -1) {
        canJump = 1;
        for (i = 0; i < kNavSlots; i++) {
            if (systemData[player->curSystem].navDefault[i] != -1
                    && !(stellarData[systemData[player->curSystem].navDefault[i]].flags2
                         & kSpobGateOrWormhole)) {
                origin.x = origin.y = 0;
                dist = ShipHyperSafeDist(player);
                if (FloatAbs(XYFloatSquaredDist(&origin, &player->pos)) <= dist)
                    canJump = 0;
            }
        }
        if (canJump) {
            if (!lastJumpDistOk && player->jumpTimer <= 0.0f && player->fuel >= kHyperFuelUnit) {
                PlaySound(beepSnd[kBeepMessage], 1, gSoundVolume, gSoundVolume);
                statusRedraw[kRedrawNav] = 1;
                if (commMsg[0] > 0) {
                    EraseCommMessage(kStrTooCloseToJump);
                    EraseCommMessage(kStrHeldByTractorBeam);
                    EraseCommMessage(kStrBeyondSafeRange);
                    EraseCommMessage(kStrNothingToFindHere);
                }
            }
            lastJumpDistOk = 1;
        } else {
            lastJumpDistOk = 0;
        }
    }

    if (player->aiTimer > 0.0f)
        player->aiTimer -= 1.0f;
    if (player->deathTimer > 0.0f)
        player->deathTimer -= 1.0f;

    /* ions and fuel */
    if (player->ionization > 0.0f) {
        player->ionization -= ShipDeionizationRate(player) * gSpeedMult;
        speed = ShipIonizationFactor(player);
        if (speed > 0.7)
            speed = 0.7f;
        speed = ShipMaxSpeed(player) * (1.0f - speed);
        if (player->vel.x > speed)
            player->vel.x -= gSpeedMult * 0.025;
        if (player->vel.x < -speed)
            player->vel.x += gSpeedMult * 0.025;
        if (player->vel.y > speed)
            player->vel.y -= gSpeedMult * 0.025;
        if (player->vel.y < -speed)
            player->vel.y += gSpeedMult * 0.025;
    } else {
        player->ionization = 0;
    }

    if (ShipFuelGenRate(player, &speed)) {
        n = player->fuel;
        player->fuel += speed * gSpeedMult;
        if ((short)player->fuel != n)
            statusRedraw[kRedrawFuel] = 1;
    }
    fuelCap = ShipFuelCapacity(player);
    if (player->fuel > fuelCap)
        player->fuel = fuelCap;
    if (player->fuel < 0.0f)
        player->fuel = 0;

    if (QuickKeyCheck(kScanExploreCheat) && cheatsActive) {
        PlaySound(beepSnd[kBeepAttention], 1, gSoundVolume, gSoundVolume);
        if (QuickKeyCheck(kOptionKeyCode)) {
            for (i = 0; i < kMaxSystems; i++)
                systemData[i].exploreLevel = kSystemUnexplored;
            for (i = 0; i < kMaxNebulae; i++)
                nebulaData[i].explored = 0;
        } else
        {
            for (i = 0; i < kMaxSystems; i++)
                systemData[i].exploreLevel = kSystemLandedIn;
            for (i = 0; i < kMaxNebulae; i++)
                nebulaData[i].explored = 1;
        }
        HandleStellarSystemVisibility();
        while (KeyCheck(kScanExploreCheat))
            BusyIdle();
    }

    if (QuickKeyCheck(keyPrefs.cheatAmmo) && cheatsActive) {
        PlaySound(beepSnd[kBeepSelect], 1, gSoundVolume, gSoundVolume);
        for (i = 0; i < kMaxWeapTypes; i++) {
            if (shipClass[player->type].weapAmmo[i] > 0) {
                if (weaponStats[i].ammoType >= 0
                        && weaponStats[i].ammoType < kMaxWeapTypes
                        && weaponStats[i].guidance != kGuidanceBay)
                    player->weap[weaponStats[i].ammoType].ammo =
                        shipClass[player->type].weapAmmo[i];
                else
                    player->weap[i].ammo = shipClass[player->type].weapAmmo[i];
            }
        }
        if (QuickKeyCheck(kOptionKeyCode))
            player->fuel = 0;
        else
            player->fuel = ShipFuelCapacity(player);
        player->shield = ShipShieldCapacity(player);
        /* BUG: the shield's capacity, not the armor's */
        player->armor = ShipShieldCapacity(player);
        player->ionization = 0;
        player->ionColor = 0;
        player->deathTimer = -1.0f;
        shipSystems[106] = 1; /* Rebel Cloaking Device */
        shipSystems[69] = 1; /* Afterburner */
        shipSystems[60] = 1; /* Escape Pod */
        shipSystems[143] = 1; /* Asteroid Scoop */
        shipSystems[57] = 1; /* IFF Decoder */
        ActivateRank(&rankData[19]); /* hypergate access */
        SystemInfoToShipStats();
        statusRedraw[kRedrawFuel] = 1;
        statusRedraw[kRedrawShield] = 1;
        statusRedraw[kRedrawWeap] = 1;
        ResetPlayerPrecalcedValues();
    }

    if (cheatsActive && QuickKeyCheck(kScanAttackCheat) && player->targetShip != -1
            && shipData[player->targetShip].active) {
        if (QuickKeyCheck(kOptionKeyCode))
            AIMakeShipLeave(&shipData[player->targetShip]);
        else
            AIMakeShipAttackPlayer(&shipData[player->targetShip]);
    }

    /* keys: escorts */
    closeEscortMenu = 0;
    if (QuickKeyCheck(keyPrefs.dismiss)) {
        keyPressedThisFrame = 1;
        if (!ackCommFlag) {
            ackCommFlag = 1;
            if (commCount > 0)
                DisplayComm((char *)"\p", 1, 0, kCommTextSize, &rgbWhite, 0, 0);
            if (showFloatingMap > 0)
                showFloatingMap = 0;
            if (escortMenuOnscreen > 0)
                closeEscortMenu = 1;
        }
    } else {
        ackCommFlag = 0;
    }

    if (QuickKeyCheck(keyPrefs.escortMenu)) {
        if (!escortMenuFlag) {
            escortMenuFlag = 1;
            if (escortMenuOnscreen > 0) {
                closeEscortMenu = 1;
            } else {
                hasEscorts = 0;
                for (i = 1; i < kMaxShips; i++) {
                    if (shipData[i].active && shipData[i].parentShip == 0) {
                        hasEscorts = 1;
                        break;
                    }
                }
                if (hasEscorts) {
                    PlaySound(beepSnd[kBeepSelect], 1, gSoundVolume, gSoundVolume);
                    selEscortGroup = -1;
                    EraseCommMessage(kStrNoEscorts);
                    ShowEscortMenu();
                    lastEscortMenuTime = TickCount();
                } else {
                    GetIndString(msg, kGameStrList, kStrNoEscorts);
                    DisplayComm((char *)msg, kCommFramesNotice, 0, kCommTextSize, &rgbWhite, 0, 0);
                    PlaySound(beepSnd[kBeepDenied], 1, gSoundVolume, gSoundVolume);
                }
            }
        }
    } else {
        escortMenuFlag = 0;
    }

    if (escortMenuOnscreen > 0) {
        count = 0;
        for (j = 1; j < kMaxShips; j++) {
            if (shipData[j].active && shipData[j].parentShip == 0
                    && !IsDisabled(&shipData[j]) && !IsDying(&shipData[j]))
                count++;
        }
        if (count != lastEscortCount) {
            lastEscortCount = count;
            if (count == 0) {
                lastEscortMenuTime = 0;
                selEscortGroup = -1;
            }
            DrawEscortMenuInFrame();
        }
        if (TicksPassed(lastEscortMenuTime, 480)) {
            escortMenuOnscreen--;
            if (escortMenuOnscreen == 0)
                closeEscortMenu = 1;
        }
        if (closeEscortMenu) {
            escortMenuOnscreen = 0;
            if (QuickKeyCheck(keyPrefs.escortMenu))
                PlaySound(beepSnd[kBeepSelect], 1, gSoundVolume, gSoundVolume);
        } else {
            for (i = 0; i < kEscortTypes + 1; i++) {
                if (QuickKeyCheckPlusEscorts(keyPrefs.quickKey[i])) {
                    if (!escortGroupFlag[i]) {
                        escortGroupFlag[i] = 1;
                        if (i > 0) {
                            ok = 0;
                            for (j = 1; j < kMaxShips; j++) {
                                if (shipData[j].active
                                        && shipData[j].parentShip == 0
                                        && shipClass[shipData[j].type].escortType
                                           == i - 1)
                                    ok = 1;
                            }
                        } else {
                            ok = 1;
                        }
                        if (ok) {
                            selEscortGroup = i - 1;
                            ShowEscortMenu();
                            lastEscortMenuTime = TickCount();
                            PlaySound(beepSnd[kBeepShort], 1, gSoundVolume, gSoundVolume);
                        }
                        lastEscortMenuTime = TickCount();
                    }
                } else {
                    escortGroupFlag[i] = 0;
                }
            }
        }
    } else {
        lastEscortCount = -1;
    }

    for (i = 0; i < kEscortOrderKeys; i++) {
        if (QuickKeyCheck(keyPrefs.escortOrder[i])) {
            if (!escortCommandFlag[i]) {
                escortCommandFlag[i] = 1;
                if (i == 0) {
                    n = kOrderAttack;
                } else if (i == 1) {
                    n = kOrderDefend;
                } else if (i == 2) {
                    n = kOrderHold;
                } else if (i == 3) {
                    if (QuickKeyCheck(kOptionKeyCode))
                        n = kOrderRegroup;
                    else
                        n = kOrderFormation;
                }
                if (selEscortGroup == -1 || escortMenuOnscreen <= 0) {
                    for (j = 0; j < kEscortTypes; j++)
                        playerEscortOrders[j] = n;
                } else {
                    playerEscortOrders[selEscortGroup] = n;
                }
                if (escortMenuOnscreen > 0) {
                    if (IssueNewEscortCommand(selEscortGroup, n, 0)) {
                        ShowEscortMenu();
                        lastEscortMenuTime = TickCount();
                    }
                } else {
                    IssueNewEscortCommand(-1, n, 0);
                }
            }
        } else {
            escortCommandFlag[i] = 0;
        }
    }

    for (i = 0; i < kEscortTypes; i++) {
        if (playerEscortOrders[i] == kOrderRegroup) {
            found = 0;
            for (j = 1; j < kMaxShips; j++) {
                if (shipData[j].active && shipData[j].parentShip == 0
                        && shipClass[shipData[j].type].escortType == i
                        && shipData[j].aiType == kAITypeFighter
                        && shipData[j].escortMayAttack) {
                    found = 1;
                    break;
                }
            }
            if (!found) {
                playerEscortOrders[i] = kOrderFormation;
                if (escortMenuOnscreen > 0)
                    ShowEscortMenu();
            }
        }
    }

    for (i = 0; i < kEscortTypes; i++)
        groupCount[i] = 0;
    for (i = 1; i < kMaxShips; i++) {
        if (shipData[i].active && shipData[i].parentShip == 0 && shipData[i].escortMayAttack) {
            if (shipClass[shipData[i].type].escortType >= 0
                    && shipClass[shipData[i].type].escortType < kEscortTypes)
                groupCount[shipClass[shipData[i].type].escortType]++;
        }
    }
    for (i = 0; i < kEscortTypes; i++) {
        if (groupCount[i] == 0 && playerEscortOrders[i] != kOrderFormation) {
            playerEscortOrders[i] = kOrderFormation;
            if (escortMenuOnscreen > 0)
                ShowEscortMenu();
        }
    }

    if (QuickKeyCheck(keyPrefs.toggleFPS)) {
        if (!framerateFlag) {
            framerateFlag = 1;
            showFPS = !showFPS;
            if (showFPS) {
                lastFPSUpdateTime = 0;
                fpsCounter = 0;
                commCount = 0;
            } else {
                commCount = 1;
            }
        }
    } else {
        framerateFlag = 0;
    }

    /* cheats */
    if (cheatsActive) {
        static long stealQty;
        static long memFree;
        static Size grow;

        if (QuickKeyCheck(kScanWarpCheat)) {
            if (ST_IsSoundPlaying(warpUpSnd[0])) {
                ST_HaltSound(warpUpSnd[0]);
                WarpUpCallback(1, 0, NULL);
            } else if (ST_IsSoundPlaying(warpUpSnd[1])) {
                ST_HaltSound(warpUpSnd[1]);
                WarpUpCallback(1, 0, NULL);
            }
        }

        if (QuickKeyCheck(keyPrefs.cheatSpare) || QuickKeyCheck(kScanInfoCheat)) {
            memFree = MaxMem(&grow);
            NumToString(memFree, msg);
            PtoCstr(msg);
            strcat((char *)msg, " bytes free, gSpeedMult = ");
            NumToString(gSpeedMult * 100.0, name);
            PtoCstr(name);
            strcat((char *)msg, (char *)name);
            strcat((char *)msg, "%, ");
            strcat((char *)msg, "X:");
            NumToString(shipData->pos.x, name);
            PtoCstr(name);
            strcat((char *)msg, (char *)name);
            strcat((char *)msg, ", Y:");
            NumToString(shipData->pos.y, name);
            PtoCstr(name);
            strcat((char *)msg, (char *)name);
            CtoPstr((char *)msg);
            DisplayComm((char *)msg, 60, 0, kCommTextSize, &rgbWhite, 0, 0);
        }

        if (QuickKeyCheck(keyPrefs.cheatSpawn) || QuickKeyCheck(kScanSpawnCheat)) {
            if (!spawnShipFlag) {
                spawnShipFlag = 1;
                if (QuickKeyCheck(kOptionKeyCode)) {
                    if (QuickKeyCheck(kControlKeyCode)) {
                        HyperSpawnFleet(player->curSystem, 6, -1, 1); /* Pirate Raiders */
                    } else if (QuickKeyCheck(kCommandKeyCode)) {
                        HyperSpawnFleet(player->curSystem, 21, -1, 1); /* Rebels */
                    } else {
                        HyperSpawnFleet(player->curSystem, 1, -1, 1); /* Federation Carrier + Escorts */
                    }
                } else if (QuickKeyCheck(kControlKeyCode)) {
                    player->targetShip = SpawnPerson(player->curSystem, 1, 513); /* Hannah Chick */
                } else {
                    player->targetShip = HyperShipSpawn(player->curSystem);
                }
                statusRedraw[kRedrawTarg] = 1;
                PlaySound(beepSnd[kBeepSelect], 1, gSoundVolume, gSoundVolume);
            }
        } else {
            spawnShipFlag = 0;
        }

        if ((QuickKeyCheck(keyPrefs.cheatKill) || QuickKeyCheck(kScanKillCheat)
                || QuickKeyCheck(kScanKillCheat2)) && player->targetShip != -1) {
            shipData[player->targetShip].active = 0;
            statusRedraw[kRedrawTarg] = 1;
            PlaySound(beepSnd[kBeepSelect], 1, gSoundVolume, gSoundVolume);
        }

        if (QuickKeyCheck(keyPrefs.cheatArmor) || QuickKeyCheck(kScanArmorCheat)) {
            if (player->targetShip != -1) {
                if (QuickKeyCheck(kOptionKeyCode)) {
                    if (IsDisabled(&shipData[player->targetShip])) {
                        shipData[player->targetShip].armor =
                            shipClass[shipData[player->targetShip].type].armor;
                        shipData[player->targetShip].shield = 0;
                    }
                    shipData[player->targetShip].aiState = kAIStateHiJack;
                    shipData[player->targetShip].aiSubstate = kSubLoJack;
                    shipData[player->targetShip].targetShip = -1;
                    shipData[player->targetShip].targetStellar = -1;
                    shipData[player->targetShip].govt = -1;
                    shipData[player->targetShip].parentShip = 0;
                    shipData[player->targetShip].aiType = kAITypeEscort;
                    shipData[player->targetShip].sellOnLanding = 0;
                    shipData[player->targetShip].upgradeOnLanding = 0;
                    shipData[player->targetShip].fuelRegenState = -1;
                    if (QuickKeyCheck(kCommandKeyCode))
                        shipData[player->targetShip].hired = 1;
                    else
                        shipData[player->targetShip].hired = 0;
                    shipData[player->targetShip].armor =
                        ShipArmorCapacity(&shipData[player->targetShip]);
                    AISetup(&shipData[player->targetShip]);
                    AIShipCapturedByPlayer(&shipData[player->targetShip]);
                } else {
                    if (shipData[player->targetShip].parentShip == 0) {
                        if (shipData[player->targetShip].aiType == kAITypeEscort
                                && shipClass[shipData[player->targetShip].type]
                                   .inherentAI <= kAITypeBraveTrader) {
                            DestroyPartialFleetCargo(player->targetShip);
                            statusRedraw[kRedrawCargo] = 1;
                        }
                        if (shipData[player->targetShip].aiType == kAITypeFighter)
                            shipData[player->targetShip].formerEscort = kFormerFighter;
                        else if (shipData[player->targetShip].specialMission == -1)
                            shipData[player->targetShip].formerEscort = kFormerHired;
                        else
                            shipData[player->targetShip].formerEscort = kFormerNone;
                        shipData[player->targetShip].parentShip = -1;
                        shipData[player->targetShip].aiTimer = 500.0f;
                    }
                    DamageShip(&shipData[player->targetShip], NULL, 0, 32000, 32000,
                               -1, 0, 0, 1, 0, 1, 0);
                }
                statusRedraw[kRedrawTarg] = 1;
            } else {
                while (!IsDisabled(player) && !IsDying(player))
                    player->armor -= 1.0f;
                player->armor = 1.0f;
                playerRepairInhibit = 300.0f;
                statusRedraw[kRedrawShield] = 1;
            }
            PlaySound(beepSnd[kBeepSelect], 1, gSoundVolume, gSoundVolume);
        }

        if (QuickKeyCheck(keyPrefs.cheatDamage) || QuickKeyCheck(kScanDamageCheat)) {
            if (QuickKeyCheck(kOptionKeyCode)) {
                player->armor = 1.0f;
                statusRedraw[kRedrawShield] = 1;
            } else if (player->targetShip != -1
                    && shipData[player->targetShip].armor > 0.0f) {
                if (QuickKeyCheck(kShiftKeyCode)
                        && !ShipIsDerelict(&shipData[player->targetShip])
                        ) {
                    SlapWithPenalty(shipData->curSystem,
                                    shipData[player->targetShip].govt, kCrimeKilling,
                                    shipData[player->targetShip].specialMission);
                    AddToPlayerKills(shipClass[shipData[player->targetShip].type].strength);
                }
                if (shipData[player->targetShip].aiType == kAITypeEscort
                        && shipClass[shipData[player->targetShip].type]
                           .inherentAI <= kAITypeBraveTrader) {
                    DestroyPartialFleetCargo(player->targetShip);
                    statusRedraw[kRedrawCargo] = 1;
                    DrawStatusCargo();
                }
                shipData[player->targetShip].armor = -1.0f;
                statusRedraw[kRedrawTarg] = 1;
                PlaySound(beepSnd[kBeepSelect], 1, gSoundVolume, gSoundVolume);
            }
        }

        if (QuickKeyCheck(keyPrefs.cheatShipNext) || QuickKeyCheck(keyPrefs.cheatShipPrev)) {
            if (QuickKeyCheck(keyPrefs.cheatShipNext)) {
                do {
                    player->type++;
                    if (player->type >= kShipTypeEscapePod)
                        player->type = 0;
                } while (shipClass[player->type].mass < 0);
            } else {
                do {
                    player->type--;
                    if (player->type < 0)
                        player->type = kShipTypeEscapePod - 1;
                } while (shipClass[player->type].mass < 0);
            }
            while (KeyCheck(keyPrefs.cheatShipNext) || KeyCheck(keyPrefs.cheatShipPrev))
                ;
            PlaySound(beepSnd[kBeepSelect], 1, gSoundVolume, gSoundVolume);
            player->shield = ShipShieldCapacity(player);
            player->armor = ShipArmorCapacity(player);
            player->fuel = shipClass[player->type].fuel;
            player->foldSet = shipClass[player->type].baseSets - 1;
            player->foldDir = 0;
            player->frameTimer = 0;
            statusRedraw[kRedrawFuel] = statusRedraw[kRedrawShield] = statusRedraw[kRedrawWeap] =
                statusRedraw[kRedrawCargo] = 1;
            for (i = 0; i < kMaxOutfits; i++)
                shipSystems[i] = 0;
            for (i = 0; i < kMaxWeapTypes; i++) {
                player->weap[i].count = 0;
                player->weap[i].ammo = 0;
            }
            for (i = 0; i < kMaxWeapTypes; i++) {
                if (shipClass[player->type].weapCount[i] > 0)
                    player->weap[i].count = shipClass[player->type].weapCount[i];
                if (shipClass[player->type].weapAmmo[i] > 0) {
                    if (weaponStats[i].ammoType >= 0
                            && weaponStats[i].ammoType < kMaxWeapTypes
                            && weaponStats[i].guidance != kGuidanceBay)
                        player->weap[weaponStats[i].ammoType].ammo =
                            shipClass[player->type].weapAmmo[i];
                    else
                        player->weap[i].ammo = shipClass[player->type].weapAmmo[i];
                }
            }
            for (i = 0; i < kDefaultOutfitSlots; i++) {
                if (shipClass[player->type].defOutfCount[i] > 0)
                    shipSystems[shipClass[player->type].defOutfID[i]] +=
                        shipClass[player->type].defOutfCount[i];
            }
            ShipStatsToSystemInfo();
            LoadIntfResource();
            player->selectedWeapon = -1;
            ResetPlayerPrecalcedValues();
            player->armor = ShipArmorCapacity(player);
            player->shield = ShipShieldCapacity(player);
        }

        if (QuickKeyCheck(kShiftKeyCode) && QuickKeyCheck(keyPrefs.cheatCredits)) {
            PlaySound(beepSnd[kBeepSelect], 1, gSoundVolume, gSoundVolume);
            if (QuickKeyCheck(kOptionKeyCode)) {
                if (player->credits >= 10000)
                    player->credits -= 10000;
                else
                    player->credits = 0;
            } else {
                player->credits += 50000;
            }
            statusRedraw[kRedrawCargo] = 1;
        }

        if (QuickKeyCheck(kScanCheatsOff)) {
            PlaySound(beepSnd[kBeepSelect], 1, gSoundVolume, gSoundVolume);
            cheatsActive = 0;
        }
    }

    if (player->credits < 0) {
        player->credits = kMaxCredits;
        statusRedraw[kRedrawCargo] = 1;
    }
    if (player->credits > kMaxCredits) {
        player->credits = kMaxCredits;
        statusRedraw[kRedrawCargo] = 1;
    }
    if (player->hasFormation)
        AICalcFormationPositions(player, 0);
    if (player->deathTimer > 1.0f) {
        if (!ST_IsSoundPlaying(klaxxonSnd))
            PlaySound(klaxxonSnd, 15, gSoundVolume, gSoundVolume);
    }

    /* drifting, and the explosion */
    if (disabled || dying) {
        ok = 0;
        if (dying) {
            if (player->deathTimer <= shipClass[player->type].deathDelay * 0.5
                    || player->deathTimer <= 30.0f) {
                if (HasAutoEject(player))
                    ok = 1;
            }
        }
        if ((QuickKeyCheck(kCommandKeyCode) && QuickKeyCheck(keyPrefs.eject)) || ok) {
            keyPressedThisFrame = 1;
            if (HasEscapePod(player)) {
                n = GenericRandomShipSpawn(player->curSystem, 0);
                if (n != -1) {
                    shipData[n].aiType = -1;
                    shipData[n].pos = player->pos;
                    shipData[n].vel = player->vel;
                    shipData[n].heading = player->heading;
                    shipData[n].type = player->type;
                    shipData[n].deathTimer = player->deathTimer;
                    shipData[n].ionization = 0;
                    shipData[n].ionColor = 0;
                    shipData[n].lightLevel = 0;
                    shipData[n].blinkCount = 0;
                    shipData[n].altSet = 0;
                    shipData[n].animSet = 0;
                    shipData[n].bankDir = 0;
                    shipData[n].animTimer = 0;
                    shipData[n].shield = player->shield;
                    shipData[n].armor = player->armor;
                    shipData[n].boarded = 1;
                    SWCloneFramesFromMaster(shipData[n].sprite, masterShipSprite[shipData[n].type]);
                    SWSetCurrentFrameIndex(shipData[n].sprite, 0);
                    player->deathTimer = -1.0f;
                    player->targetShip = -1;
                    player->targetStellar = -1;
                    player->selectedWeapon = -1;
                    statusRedraw[kRedrawFuel] = statusRedraw[kRedrawNav] =
                        statusRedraw[kRedrawTarg] = statusRedraw[kRedrawCargo] =
                        statusRedraw[kRedrawWeap] = 1;
                    crashlog_mission_bit_set("retiring",
                        (char *)shipClass[shipData->type].name, 1,
                        shipData->type + kFirstResourceID,
                        shipClass[shipData->type].onRetire);
                    EvalMissionBitSetString(shipClass[shipData->type].onRetire);
                    if (HasEscapeShip(player)) {
                        player->type = EscapeShipType(player);
                        player->shield = shipClass[player->type].shield * (Rand(30) + 50) * 0.01;
                        player->armor = shipClass[player->type].armor * (Rand(30) + 50) * 0.01;
                        player->fuel = shipClass[player->type].fuel * (Rand(30) + 50) * 0.01;
                        player->escapePods = -1;
                        strcpy((char *)msg, "");
                        StrcatIndCString((char *)msg, kGameStrList, kStrEscapingIn);
                        strcat((char *)msg, " ");
                        AppendPString(shipyardLongNames[player->type]);
                        strcat((char *)msg, ".");
                        CtoPstr((char *)msg);
                        DisplayComm((char *)msg, kCommFramesNewbie, 0,
                                    kCommTextSize, &rgbWhite, 0, 0);
                    } else {
                        player->type = kShipTypeEscapePod;
                        player->shield = shipClass[player->type].shield;
                        player->armor = shipClass[player->type].armor;
                        player->escapePods = 350;
                        for (i = 1; i < kMaxShips; i++) {
                            if (shipData[i].active && shipData[i].targetShip == 0)
                                shipData[i].targetShip = -1;
                        }
                    }
                    for (i = 1; i < kMaxShips; i++) {
                        if (shipData[i].active) {
                            if (IsThreatToPlayer(&shipData[i])) {
                                if (shipData[i].targetShip == 0)
                                    shipData[i].targetShip = n;
                                if (shipData[i].targetStellar == 0)
                                    shipData[i].targetStellar = n;
                            } else if (shipData[i].parentShip == 0
                                    && player->type == kShipTypeEscapePod) {
                                shipData[i].parentShip = -1;
                            }
                        }
                    }
                    SWCloneFramesFromMaster(player->sprite, masterShipSprite[player->type]);
                    SWSetCurrentFrameIndex(player->sprite, 0);
                    player->vel.x = player->vel.y; /* BUG: neither is set to 0 */
                    Accel(player->heading, ShipMaxSpeed(player), &player->vel);
                    for (i = 0; i < kMaxOutfits; i++) {
                        if (!outfitSystem[i].persistent)
                            shipSystems[i] = 0;
                    }
                    for (i = 0; i < kMaxWeapTypes; i++) {
                        player->weap[i].count = 0;
                        player->weap[i].ammo = 0;
                    }
                    for (i = 0; i < kMaxWeapTypes; i++) {
                        player->weap[i].count = shipClass[player->type].weapCount[i];
                        if (shipClass[player->type].weapAmmo[i] > 0) {
                            if (weaponStats[i].ammoType >= 0
                                    && weaponStats[i].ammoType < kMaxWeapTypes
                                    && weaponStats[i].guidance != kGuidanceBay)
                                player->weap[weaponStats[i].ammoType].ammo =
                                    shipClass[player->type].weapAmmo[i];
                            else
                                player->weap[i].ammo = shipClass[player->type].weapAmmo[i];
                        }
                        player->weap[i].reloadTimer = 0;
                        player->weap[i].burstCount = 0;
                    }
                    ShipStatsToSystemInfo();
                    for (i = 0; i < kDefaultOutfitSlots; i++) {
                        if (shipClass[player->type].defOutfCount[i] > 0)
                            shipSystems[
                                shipClass[player->type].defOutfID[i]] +=
                                shipClass[player->type].defOutfCount[i];
                    }
                    PlaySound(escapePodSnd, 50, gSoundVolume, gSoundVolume);
                    if (ST_IsSoundPlaying(warpUpSnd[0]))
                        ST_HaltSound(warpUpSnd[0]);
                    if (ST_IsSoundPlaying(warpUpSnd[1]))
                        ST_HaltSound(warpUpSnd[1]);
                    player->jumpTimer = 0;
                    player->deathTimer = -1.0f;
                }
            }
        }
    }

    if (abOn) {
        if (!gravitySourcesPresent) {
            playerMaxVel.x = ShipMaxSpeed(player) * kAfterburnerSpeed;
            playerMaxVel.y = ShipMaxSpeed(player) * kAfterburnerSpeed;
        }
        if (ShipIsInertialess(player)) {
            player->inertialessSpeed += ShipAccelRate(player) * kAfterburnerThrust;
            if (player->inertialessSpeed > ShipMaxSpeed(player) * kAfterburnerSpeed)
                player->inertialessSpeed = ShipMaxSpeed(player) * kAfterburnerSpeed;
        } else {
            pos.x = pos.y = 0;
            dest.x = dest.y = 0;
            Accel(player->heading, ShipAccelRate(player) * kAfterburnerThrust, &pos);
            Accel(player->heading, ShipMaxSpeed(player) * kAfterburnerSpeed, &dest);
            if ((pos.y > 0.0f && player->vel.y < dest.y)
                    || (pos.y <= 0.0f && player->vel.y > dest.y))
                player->vel.y += pos.y;
            else
                player->vel.y *= 0.99;
            if ((pos.x > 0.0f && player->vel.x < dest.x)
                    || (pos.x <= 0.0f && player->vel.x > dest.x))
                player->vel.x += pos.x;
            else
                player->vel.x *= 0.99;
        }
        player->fuel -= ShipAfterburnerFuelUsage(player) * gSpeedMult;
        if (player->fuel < 0.0)
            player->fuel = 0;
        if (frameCounter % 4 == 0)
            statusRedraw[kRedrawFuel] = 1;
        if (player->engineGlow < kHiliteFull) {
            player->engineGlow++;
            if (!QuickKeyCheck(keyPrefs.accelerate))
                player->engineGlow++;
        }
        if (player->engineGlow > kHiliteFull)
            player->engineGlow--;
    } else {
        speed = ShipMaxSpeed(player);
        dist = ShipAccelRate(player) * 0.4;
        if (playerMaxVel.x > speed)
            playerMaxVel.x -= dist;
        if (playerMaxVel.y > speed)
            playerMaxVel.y -= dist;
        if (playerMaxVel.x < speed)
            playerMaxVel.x = speed;
        if (playerMaxVel.y < speed)
            playerMaxVel.y = speed;
        if (player->engineGlow > kThrustGlow)
            player->engineGlow--;
    }

    /* keys: jettison, self-destruct, dialogs, cloak */
    if (QuickKeyCheck(kCommandKeyCode) && QuickKeyCheck(keyPrefs.jettison)) {
        keyPressedThisFrame = 1;
        if (QuickKeyCheck(kOptionKeyCode))
            JettisonCargo(0);
        else
            JettisonCargo(1);
        statusRedraw[kRedrawCargo] = 1;
        ResetPlayerPrecalcedValues();
    }

    if (QuickKeyCheck(kCommandKeyCode) && QuickKeyCheck(keyPrefs.selfDestruct) && destructCount < 0.0f && !dying) {
        keyPressedThisFrame = 1;
        PlaySound(beepSnd[kBeepDenied], 15, gSoundVolume, gSoundVolume);
        strcpy((char *)msg, "");
        StrcatIndCString((char *)msg, kGameStrList, kStrSelfDestruct);
        strcat((char *)msg, " ");
        StrcatIndCString((char *)msg, kGameStrList, kStrSequenceInitiated);
        CtoPstr((char *)msg);
        DisplayComm((char *)msg, 40, 0, kCommTextSize, &rgbWhite, 0, 0);
        destructCount = 150.0f;
    }

    if (destructCount > 0.0f) {
        if (QuickKeyCheck(kCommandKeyCode) && QuickKeyCheck(keyPrefs.selfDestruct))
        {
            destructing = 1;
            if (destructCount >= 1.0)
                destructCount -= gSpeedMult;
            if ((short)destructCount % 30 == 0 && destructCount <= 120.0f) {
                strcpy((char *)msg, (char *)"");
                StrcatIndCString((char *)msg, kGameStrList, kStrSelfDestruct);
                strcat((char *)msg, " ");
                StrcatIndCString((char *)msg, kGameStrList, kStrIn);
                strcat((char *)msg, " ");
                NumToString(destructCount / 30.0f, name);
                PtoCstr(name);
                strcat((char *)msg, (char *)name);
                strcat((char *)msg, " ");
                if (destructCount > 30.0f)
                    StrcatIndCString((char *)msg, kGameStrList, kStrSeconds);
                else /* BUG: the last one reads "1 seconds" */
                    StrcatIndCString((char *)msg, kGameStrList, kStrSeconds);
                strcat((char *)msg, ".");
                CtoPstr((char *)msg);
                PlaySound(beepSnd[kBeepShort], 15, gSoundVolume, gSoundVolume);
                DisplayComm((char *)msg, 70, 0, kCommTextSize, &rgbWhite, 0, 0);
            }
        }
        else {
            PlaySound(beepSnd[kBeepAttention], 15, gSoundVolume, gSoundVolume);
            strcpy((char *)msg, (char *)"");
            StrcatIndCString((char *)msg, kGameStrList, kStrSelfDestruct);
            strcat((char *)msg, " ");
            StrcatIndCString((char *)msg, kGameStrList, kStrSequenceCancelled);
            CtoPstr((char *)msg);
            DisplayComm((char *)msg, 40, 0, kCommTextSize, &rgbWhite, 0, 0);
            destructing = 1;
            destructCount = -1.0f;
        }
    } else {
        destructing = 0;
    }

    if (destructCount <= 1.0f && destructing) {
        if (QuickKeyCheck(kCommandKeyCode) && QuickKeyCheck(keyPrefs.selfDestruct)) {
            keyPressedThisFrame = 1;
            PlaySound(beepSnd[kBeepAttention], 15, gSoundVolume, gSoundVolume);
            GetIndString(msg, kGameStrList, kStrHaveANiceDay);
            DisplayComm((char *)msg, 40, 0, kCommTextSize, &rgbWhite, 0, 0);
            player->shield = 0;
            player->armor = -1.0f;
            player->targetShip = -1;
            statusRedraw[kRedrawWeap] = 1;
            for (i = 1; i < kMaxShips; i++) {
                if (shipData[i].active && AIShipIsDockedWithShip(&shipData[i], player))
                    shipData[i].armor = -1.0f;
            }
        }
        destructCount = -1.0f;
    }

    if (QuickKeyCheck(keyPrefs.playerInfo)) {
        keyPressedThisFrame = 1;
        if (!playerInfoFlag) {
            playerInfoFlag = 1;
            if (player->jumpTimer <= 0.0f && player->escapePods <= 0
                    && frameCounter >= 0 && !dying) {
                SetRetainedWindow(gWind, false);
                HideCursorSprite();
                RefreshSAT();
                ShowTheCursor();
                DoPlayerInfoDialog();
                gSpeedMult = 0;
                RedrawStatus(1);
                RedrawComm(0);
                SetRetainedWindow(gWind, true);
                SetAllKeyCmdFlags();
            } else {
                PlaySound(beepSnd[kBeepDenied], 5, gSoundVolume, gSoundVolume);
            }
        }
    } else {
        playerInfoFlag = 0;
    }

    if (QuickKeyCheck(keyPrefs.hail)) {
        keyPressedThisFrame = 1;
        if (!commTryFlag) {
            commTryFlag = 1;
            HandlePlayerCommunication();
        }
    } else {
        commTryFlag = 0;
    }

    if (QuickKeyCheck(keyPrefs.missions) && player->jumpTimer <= 0.0f
            && player->escapePods <= 0 && !dying && player->deathTimer <= 0.0f
            && frameCounter >= 0) {
        keyPressedThisFrame = 1;
        if (!missionInfoFlag) {
            missionInfoFlag = 1;
            n = 0;
            for (i = 0; i < kMaxActiveMissions; i++) {
                if (currentMissionObjectives[i].active
                        && !(currentMissionObjectives[i].flags & kMissionHidden))
                    n++;
            }
            if (n > 0) {
                SetRetainedWindow(gWind, false);
                HideCursorSprite();
                RefreshSAT();
                ShowTheCursor();
                DoMissionInfoDialog();
                gSpeedMult = 0;
                SetRetainedWindow(gWind, true);
                RedrawStatus(1);
                RedrawComm(0);
                SetAllKeyCmdFlags();
            } else {
                PlaySound(beepSnd[kBeepDenied], 1, gSoundVolume, gSoundVolume);
                GetIndString(msg, kGameStrList, kStrNoActiveMissions);
                DisplayComm((char *)msg, kCommFrames, 0, kCommTextSize, &rgbWhite, 0, 0);
            }
        }
    } else {
        missionInfoFlag = 0;
    }

    if (QuickKeyCheck(keyPrefs.cloak) && player->deathTimer <= 0.0f
            && player->jumpTimer <= 0.0f && !disabled) {
        keyPressedThisFrame = 1;
        if (!cloakFlag) {
            cloakFlag = 1;
            if (ShipCanCloak(player)) {
                if (player->cloak > 0.0f || player->cloakDir > 0)
                    DoShipUncloak(player);
                else
                    DoShipCloak(player);
            } else {
                PlaySound(beepSnd[kBeepDenied], 1, gSoundVolume, gSoundVolume);
            }
        }
    } else {
        cloakFlag = 0;
    }

    if (ShipIsCloaked(player)) {
        if (!ShipCanCloak(player) || disabled)
            DoShipUncloak(player);
        n = CloakFuelUsage(player);
        if (n > 0) {
            player->fuel -= n * kFrameSeconds * gSpeedMult;
            if (frameCounter % 10 == 0)
                statusRedraw[kRedrawFuel] = 1;
            if (player->fuel <= 0.0f)
                player->fuel = 0;
        }
        if (CloakZeroesShields(player)) {
            player->shield = 0;
            if (frameCounter % 10 == 0)
                statusRedraw[kRedrawShield] = 1;
        } else
        {
            n = CloakShieldUsage(player);
            if (n > 0 && player->shield >= n) {
                player->shield -= n * kFrameSeconds * gSpeedMult;
                if (frameCounter % 10 == 0)
                    statusRedraw[kRedrawShield] = 1;
                if (player->shield <= 0.0f)
                    player->shield = 0;
            }
        }
    }

    /* cargo that grows or spoils */
    if (playerHasTribbles && frameCounter % 250 == 0) {
        n = TotalFleetHolds() - TotalCargo(player);
        for (i = 0; i < kMaxJunks; i++) {
            if ((junkData[i].flags & kJunkTribbles) && junkData[i].held > 0) {
                if (n > 0) {
                    junkData[i].held++;
                    statusRedraw[kRedrawCargo] = 1;
                }
            }
        }
    }
    if (playerHasPerishableJunk && frameCounter % 250 == 0) {
        for (i = 0; i < kMaxJunks; i++) {
            if ((junkData[i].flags & kJunkPerishable) && junkData[i].held > 0) {
                /* BUG: n is the tribbles' free hold space or a leftover, so perishable cargo
                   rots only when that is above 0 */
                if (n > 0) {
                    junkData[i].held--;
                    statusRedraw[kRedrawCargo] = 1;
                }
            }
        }
    }

    /* hints for a beginner */
    if (newbieFlag < kNewbieToldAll && frameCounter % 60 == 0) {
        origin.x = origin.y = 0;
        dist = FloatAbs(XYFloatSquaredDist(&player->pos, &origin));
        if (newbieFlag == kNewbieNotWelcomed && newbieString[kNewbieWelcomeDockAt][0]
                && newbieString[kNewbieWelcomeLandOn][0]) {
            n = FindNearestStellar(shipData);
            if (n != -1) {
                PlaySound(beepSnd[kBeepMessage], 1, gSoundVolume, gSoundVolume);
                if (stellarData[n].flags & kSpobIsStation)
                    pstrcpy(msg, newbieString[kNewbieWelcomeDockAt]);
                else
                    pstrcpy(msg, newbieString[kNewbieWelcomeLandOn]);
                PtoCstr(msg);
                strcat((char *)msg, " ");
                AppendPString((StringPtr)stellarData[n].name);
                strcat((char *)msg, " ");
                AppendPString(newbieString[kNewbieLookAround]);
                AppendKeyName(keyPrefs.land);
                AppendPString(newbieString[kNewbieRequestLanding]);
                CtoPstr((char *)msg);
                DisplayComm((char *)msg, kCommFramesNewbie, 0, kCommTextSize, &rgbWhite, 0, 0);
            }
            newbieFlag = kNewbieWelcomed;
        }
        if (newbieFlag == kNewbieTakenOff && newbieString[kNewbieNowHyperspace][0]) {
            n = FindNearestStellar(shipData);
            if (n != -1) {
                PlaySound(beepSnd[kBeepMessage], 1, gSoundVolume, gSoundVolume);
                pstrcpy(msg, newbieString[kNewbieNowHyperspace]);
                PtoCstr(msg);
                AppendKeyName(keyPrefs.map);
                AppendPString(newbieString[kNewbieAccessMap]);
                AppendKeyName(keyPrefs.jump);
                AppendPString(newbieString[kNewbieBeginJump]);
                CtoPstr((char *)msg);
                DisplayComm((char *)msg, kCommFramesNewbie, 0, kCommTextSize, &rgbWhite, 0, 0);
            }
            newbieFlag = kNewbieToldToJump;
        }
        if (dist > kBeyondSafeRangeSq && newbieFlag <= kNewbieToldToJump) {
            if (!disabled && newbieString[kNewbieBeyondSafeRange][0]) {
                PlaySound(beepSnd[kBeepMessage], 1, gSoundVolume, gSoundVolume);
                DisplayComm((char *)newbieString[kNewbieBeyondSafeRange], kCommFramesNewbie, 0,
                            kCommTextSize, &rgbWhite, 0, 0);
                newbieFlag = kNewbieToldRange;
            }
        } else if (dist > kNothingHereRangeSq && newbieFlag == kNewbieToldRange) {
            if (!disabled && newbieString[kNewbieNothingHere][0]) {
                PlaySound(beepSnd[kBeepMessage], 1, gSoundVolume, gSoundVolume);
                DisplayComm((char *)newbieString[kNewbieNothingHere], kCommFramesNewbie, 0,
                            kCommTextSize, &rgbWhite, 0, 0);
                newbieFlag = kNewbieToldAll;
            }
        }
    }

    if (player->credits < 0) {
        player->credits = 0;
        statusRedraw[kRedrawCargo] = 1;
    }
    if (player->fuel < 0.0f) {
        player->fuel = 0;
        statusRedraw[kRedrawFuel] = 1;
    }
    sys = FindFirstCoLocatedSystem(player->curSystem);
    if (systemData[sys].exploreLevel < kSystemExplored)
        systemData[sys].exploreLevel = kSystemExplored;
    if (systemData[player->curSystem].exploreLevel < kSystemExplored)
        systemData[player->curSystem].exploreLevel = kSystemExplored;
    if (player->heading != oldHeading)
        playerTurnedThisFrame = 1;

    if (showFloatingMap > 0 && !quickKeyCheckResult
            && !QuickKeyCheck(kShiftKeyCode) && !QuickKeyCheck(kOptionKeyCode)
            && !QuickKeyCheck(kControlKeyCode) && !QuickKeyCheck(kCommandKeyCode)) {
        if ((QuickKeyCheck(kMinusKeyCode) || QuickKeyCheck(kPadMinusKeyCode)) && !mapZoomFlag
                && floatingMapZoom < 2.0) {
            floatingMapZoom *= 1.333333;
            floatingMapStartTime = TickCount();
            DrawMapInFloatingFrame();
            PlaySound(beepSnd[kBeepSelect], 1, gSoundVolume, gSoundVolume);
        }
        if ((QuickKeyCheck(kEqualKeyCode) || QuickKeyCheck(kPadPlusKeyCode)) && !mapZoomFlag
                && floatingMapZoom > 0.5) {
            floatingMapZoom *= 0.75;
            floatingMapStartTime = TickCount();
            DrawMapInFloatingFrame();
            PlaySound(beepSnd[kBeepSelect], 1, gSoundVolume, gSoundVolume);
        }
        if (QuickKeyCheck(kEqualKeyCode) || QuickKeyCheck(kMinusKeyCode) || QuickKeyCheck(kPadMinusKeyCode)
                || QuickKeyCheck(kPadPlusKeyCode))
            mapZoomFlag = 1;
        else
            mapZoomFlag = 0;
    }
}

/* hails the target ship or stellar */
// i386 0x00061f48 ppc 0x00069e14
void HandlePlayerCommunication(void)
{
    ShipObj *me;
    short answer;
    Str255 buf;
    short found;
    Boolean canHail;
    short i;
    short newShip;
    Boolean canLand;

    me = shipData;

    if (!ShipIsCloaked(me) && !IsDying(me) && me->jumpTimer <= 0.0f) {
        if (me->targetShip == -1 || QuickKeyCheck(kOptionKeyCode)) {
            if (me->navTargetKind == kNavTargetStellar && me->targetStellar != -1) {
                canLand = !(stellarData[me->targetStellar].flags & kSpobUninhabited);
                if (!StellarIsLandable(&stellarData[me->targetStellar]))
                    canLand = 0;
                if ((stellarData[me->targetStellar].flags2 & kSpobGateOrWormhole) != 0)
                    canLand = 0;
                if (stellarData[me->targetStellar].loaded == 0 || !canLand) {
                    PlaySound(beepSnd[kBeepDenied], 5, gSoundVolume, gSoundVolume);
                    GetIndString(buf, kGameStrList, kStrNoResponse);
                    DisplayComm((char *)buf, kCommFrames, 0, kCommTextSize, &rgbWhite, 0, 0);
                } else {
                    SetRetainedWindow(gWind, false);
                    HideCursorSprite();
                    RefreshSAT();
                    ShowTheCursor();
                    DoPlanetCommDialog(me->targetStellar);
                    SetRetainedWindow(gWind, true);
                    SetAllKeyCmdFlags();
                }
            } else {
                PlaySound(beepSnd[kBeepDenied], 5, gSoundVolume, gSoundVolume);
            }
        } else if (shipData[me->targetShip].jumpTimer <= 0.0f) {
            canHail = 1;
            if (shipData[me->targetShip].parentShip != 0 ||
                    shipData[me->targetShip].specialMission != -1) {
                if (shipData[me->targetShip].govt != -1 &&
                        (govtData[shipData[me->targetShip].govt].flags
                            & kGovtNoComm) != 0)
                    canHail = 0;
                if (shipClass[shipData[me->targetShip].type].inherentGovtB != -1 &&
                        (govtData[shipClass[shipData[me->targetShip].type]
                            .inherentGovtB].flags & kGovtNoComm) != 0)
                    canHail = 0;
            }
            if (shipData[me->targetShip].type == kShipTypeEscapePod)
                canHail = 0;
            if (IsDisabled(&shipData[me->targetShip]))
                canHail = 0;
            if (shipData[me->targetShip].persType == kPersCaptainHector)
                canHail = 0;
            if (canHail) {
                if (shipData[me->targetShip].persType != -1) {
                    if (personData[shipData[me->targetShip].persType].linkMission != -1) {
                        if ((personData[shipData[me->targetShip].persType].flags & kPersOfferWhenBoarded) == 0) {
                            offeringFromShip = 1;
                            offeringShipIndex = me->targetShip;
                            if (IsMissionAvailable(
                                    personData[shipData[me->targetShip].persType].linkMission, 1)) {
                                PlaySound(beepSnd[kBeepMessage], 1, gSoundVolume, gSoundVolume);
                                SetRetainedWindow(gWind, false);
                                HideCursorSprite();
                                RefreshSAT();
                                ShowTheCursor();
                                answer = OfferOneMission(
                                    personData[shipData[me->targetShip].persType].linkMission);
                                SetRetainedWindow(gWind, true);
                                SetAllKeyCmdFlags();
                                RefreshSAT();
                                if (answer == 1) {
                                    if ((personData[shipData[me->targetShip].persType].flags
                                            & kPersDeactivateOnAccept) != 0)
                                        personData[shipData[me->targetShip].persType].loaded = 0;
                                    if ((personData[shipData[me->targetShip].persType].flags
                                            & kPersLeavesOnAccept) != 0)
                                        AIMakeShipLeave(&shipData[me->targetShip]);
                                    found = -1;
                                    for (i = 0; i < kMaxActiveMissions; i++) {
                                        if (currentMissionObjectives[i].active != 0 &&
                                                currentMissions[i].misnIndex ==
                                                    personData[shipData[me->targetShip]
                                                        .persType].linkMission) {
                                            found = i;
                                            break;
                                        }
                                    }
                                    if (found >= 0 &&
                                            (personData[shipData[me->targetShip].persType].flags
                                                & kPersSwapsShip) != 0 &&
                                            currentMissions[found].specialShipCount == 1) {
                                        newShip = MissionDudeSpawn(currentMissions[found].specialShipDude,
                                                               shipData[me->targetShip].type,
                                                               shipData->curSystem, found);
                                        if (newShip != -1) {
                                            shipData[newShip].pos.x = shipData[me->targetShip].pos.x;
                                            shipData[newShip].pos.y = shipData[me->targetShip].pos.y;
                                            shipData[newShip].vel.x = shipData[me->targetShip].vel.x;
                                            shipData[newShip].vel.y = shipData[me->targetShip].vel.y;
                                            shipData[newShip].heading = shipData[me->targetShip].heading;
                                            if (currentMissions[found].specialShipGoal == kMissionGoalEscort)
                                                AIMakeEscortFlyInForm(&shipData[newShip]);
                                            shipData[me->targetShip].active = 0;
                                            me->targetShip = newShip;
                                            weapTargetExpand = 0.0F;
                                            statusRedraw[kRedrawTarg] = 1;
                                        }
                                    }
                                }
                            } else {
                                SetRetainedWindow(gWind, false);
                                HideCursorSprite();
                                RefreshSAT();
                                ShowTheCursor();
                                DoCommDialog(me->targetShip);
                                SetRetainedWindow(gWind, true);
                                SetAllKeyCmdFlags();
                            }
                            offeringFromShip = 0;
                            offeringShipIndex = me->targetShip;
                        } else {
                            SetRetainedWindow(gWind, false);
                            HideCursorSprite();
                            RefreshSAT();
                            ShowTheCursor();
                            DoCommDialog(me->targetShip);
                            SetRetainedWindow(gWind, true);
                            SetAllKeyCmdFlags();
                        }
                    } else {
                        SetRetainedWindow(gWind, false);
                        HideCursorSprite();
                        RefreshSAT();
                        ShowTheCursor();
                        DoCommDialog(me->targetShip);
                        SetRetainedWindow(gWind, true);
                        SetAllKeyCmdFlags();
                    }
                } else {
                    SetRetainedWindow(gWind, false);
                    HideCursorSprite();
                    RefreshSAT();
                    ShowTheCursor();
                    DoCommDialog(me->targetShip);
                    SetRetainedWindow(gWind, true);
                    SetAllKeyCmdFlags();
                }
                RedrawStatus(1);
                RedrawComm(0);
            } else {
                PlaySound(beepSnd[kBeepDenied], 5, gSoundVolume, gSoundVolume);
                GetIndString(buf, kGameStrList, kStrNoResponse);
                DisplayComm((char *)buf, kCommFrames, 0, kCommTextSize, &rgbWhite, 0, 0);
            }
        } else if (IsDisabled(&shipData[me->targetShip])) {
            PlaySound(beepSnd[kBeepDenied], 5, gSoundVolume, gSoundVolume);
            GetIndString(buf, kGameStrList, kStrNoResponse);
            DisplayComm((char *)buf, kCommFrames, 0, kCommTextSize, &rgbWhite, 0, 0);
        } else {
            PlaySound(beepSnd[kBeepDenied], 1, gSoundVolume, gSoundVolume);
            GetIndString(buf, kGameStrList, kStrUnableToHail);
            DisplayComm((char *)buf, kCommFrames, 0, kCommTextSize, &rgbWhite, 0, 0);
        }
    } else {
        PlaySound(beepSnd[kBeepDenied], 1, gSoundVolume, gSoundVolume);
    }
}

// i386 0x00062702 ppc 0x0006a510
void FirePlayerWeapon(short w)
{
    char mismatch[kWeaponCodes];
    short i;
    Boolean soundOK;
    Boolean didFire;
    short slot;
    short shot;
    short n;
    short fired;
    short diff;
    short angle;
    short beamAngle;
    Boolean noSpread;

    CHECK_WEAPON_CODES(mismatch, shipData[kLicenseCodeShip].licenseCode);
    for (i = 0; i < kWeaponCodes; i++) {
        if (mismatch[i] == 0)
            return;
    }

    if (ShipIsCloaked(shipData)) {
        if ((weaponStats[w].flags2 & kWeapFireWhileCloaked) == 0)
            return;
    }

    shipData->fireTick = TickCount();

    if ((shipClass[shipData->type].shanFlags & kShanFoldingParts)
            && (shipClass[shipData->type].shanFlags & kShanUnfoldsWhenFiring)
            && shipData->foldSet > 0) {
        shipData->foldDir = -1;
        return;
    }

    if (shipData->weap[w].reloadTimer <= 0.0f && shipData->jumpTimer == 0.0f) {
        fired = 0;
        n = WeaponMaxSimultShots(shipData, w);
        for (shot = 0; shot < n; shot++) {
            didFire = 0;
            if (!WeaponHasAmmo(shipData, w))
                continue;

            if (weaponStats[w].guidance == kGuidanceUnguided
                    || weaponStats[w].guidance == kGuidanceHoming
                    || weaponStats[w].guidance == kGuidanceFreefall
                    || weaponStats[w].guidance == kGuidanceRocket) {
                SpawnShot(0, shipData->targetShip, w, 0);
                fired++;
                didFire = 1;
            }
            if (weaponStats[w].guidance == kGuidanceBeam) {
                noSpread = 1; /* unused: left from EV Override */
                SpawnBeam(0, shipData->targetShip, w, shipData->heading, -1, -1);
                fired++;
                didFire = 1;
            }
            if (weaponStats[w].guidance == kGuidanceTurretBeam && shipData->targetShip != -1) {
                beamAngle = CalcInterceptAngle(&shipData->pos, &shipData[shipData->targetShip].pos);
                if (!TurretBlindSpot(shipData, beamAngle, w)) {
                    SpawnBeam(0, shipData->targetShip, w, beamAngle, -1, -1);
                    fired++;
                    didFire = 1;
                }
            }
            if (weaponStats[w].guidance == kGuidanceTurret && shipData->targetShip != -1) {
                if (!TurretBlindSpot(shipData, CalcInterceptAngle(
                        &shipData->pos,
                        &shipData[shipData->targetShip].pos), w)) {
                    SpawnShot(0, shipData->targetShip, w, 0);
                    fired++;
                    didFire = 1;
                }
            }
            if (weaponStats[w].guidance == kGuidanceFrontQuad
                    || weaponStats[w].guidance == kGuidanceRearQuad) {
                if (shipData->targetShip != -1) {
                    angle = CalcInterceptAngle(&shipData->pos, &shipData[shipData->targetShip].pos);
                    if (weaponStats[w].guidance == kGuidanceFrontQuad)
                        diff = abs(AngularDifference(angle, shipData->heading));
                    if (weaponStats[w].guidance == kGuidanceRearQuad)
                        diff = abs(AngularDifference(
                            angle,
                            ((short)(shipData->heading + kHalfTurn) % kFullCircle)));
                    if (diff <= 45) {
                        SpawnShot(0, shipData->targetShip, w, 0);
                        fired++;
                        didFire = 1;
                    } else {
                        if (weaponStats[w].guidance == kGuidanceFrontQuad) {
                            SpawnShot(0, -1, w, 0);
                            fired++;
                            didFire = 1;
                        }
                    }
                } else {
                    if (weaponStats[w].guidance == kGuidanceFrontQuad) {
                        SpawnShot(0, -1, w, 0);
                        fired++;
                        didFire = 1;
                    }
                }
            }
            if (weaponStats[w].guidance == kGuidanceBay) {
                if (LaunchFighter(shipData, w)) {
                    fired++;
                    didFire = 1;
                }
            }
            if (!didFire)
                continue;

            if (weaponStats[w].flags2 & kWeapUsesShipSprite)
                shipData->weapGlow = kFullGlow;
            if (weaponStats[w].ammoType == -1)
                continue;
            if (weaponStats[w].flags3 & kWeapAmmoAtBurstEnd)
                continue;
            if (weaponStats[w].ammoType >= 0) {
                if (weaponStats[w].guidance == kGuidanceBay)
                    slot = w;
                else if (weaponStats[w].ammoType >= 0 && weaponStats[w].ammoType < kMaxWeapTypes)
                    slot = weaponStats[w].ammoType;
                else
                    slot = -1;
                if (slot != -1) {
                    shipData->weap[slot].ammo--;
                    if (shipData->weap[slot].ammo < 0)
                        shipData->weap[slot].ammo = 0;
                }
                statusRedraw[kRedrawWeap] = 1;
            } else if (weaponStats[w].ammoType <= -kWeapAmmoFuelBase) {
                shipData->fuel -= (abs(weaponStats[w].ammoType) - kWeapAmmoFuelBase) * kFuelPerAmmoUnit;
                if (shipData->fuel < 0.0f)
                    shipData->fuel = 0.0f;
                statusRedraw[kRedrawFuel] = 1;
            }
        }

        if (fired > 0) {
            soundOK = 1;
            if (weaponStats[w].flags & kWeapLoopSound) {
                if (weaponStats[w].sound >= 0) {
                    if (ST_IsSoundPlaying(shotSnd[weaponStats[w].sound]))
                        soundOK = 0;
                }
            }
            if (weaponStats[w].sound >= 0 && soundOK) {
                if (weaponStats[w].guidance == kGuidanceBeam
                        || weaponStats[w].guidance == kGuidanceTurretBeam) {
                    PlaySoundDistance(2, shotSnd[weaponStats[w].sound], 6,
                                      &shipData->pos, &shipData->pos);
                    soundOK = 0;
                }
            }
            if (weaponStats[w].sound < 0)
                soundOK = 0;
            if (soundOK) {
                if (weaponStats[w].guidance == kGuidanceBay)
                    PlaySoundDistance(-1, shotSnd[weaponStats[w].sound], 6,
                                      &shipData->pos, &shipData->pos);
                else if (weaponStats[w].flags & kWeapSecondary)
                    PlaySoundDistance(-1, shotSnd[weaponStats[w].sound], 6,
                                      &shipData->pos, &shipData->pos);
                else
                    PlaySoundDistance(-1, shotSnd[weaponStats[w].sound], 5,
                                      &shipData->pos, &shipData->pos);
            }

            if (weaponStats[w].recoil > 0) {
                AdjustedAccel(((short)(shipData->heading + kHalfTurn) % kFullCircle),
                              (float)weaponStats[w].recoil
                                  / (float)shipClass[shipData->type].mass,
                              &shipData->vel,
                              shipClass[shipData->type].maxSpeed);
            }

            if (weaponStats[w].flags & kWeapFireSimultaneously)
                shipData->weap[w].reloadTimer = weaponStats[w].reload;
            else
                shipData->weap[w].reloadTimer = fired * (weaponStats[w].reload / (float)shipData->weap[w].count);

            if (weaponStats[w].flags3 & kWeapExclusive) {
                for (i = 0; i < kMaxWeapTypes; i++) {
                    if (i != w) {
                        if (shipData->weap[i].reloadTimer < shipData->weap[w].reloadTimer + 2.0f)
                            shipData->weap[i].reloadTimer = shipData->weap[w].reloadTimer + 2.0f;
                    }
                }
            }

            if (weaponStats[w].burstCount > 0) {
                shipData->weap[w].burstCount++;

                if ((weaponStats[w].flags3 & kWeapAmmoAtBurstEnd)
                        && shipData->weap[w].burstCount
                            % weaponStats[w].burstCount == 0) {
                    if (weaponStats[w].flags & kWeapFireSimultaneously)
                        slot = fired;
                    else
                        slot = 1;
                    if (weaponStats[w].guidance == kGuidanceBay) {
                        shipData->weap[w].ammo -= slot;
                        if (shipData->weap[w].ammo < 0)
                            shipData->weap[w].ammo = 0;
                    } else {
                        if (weaponStats[w].ammoType >= 0 && weaponStats[w].ammoType < kMaxWeapTypes) {
                            shipData->weap[weaponStats[w].ammoType].ammo -= slot;
                            if (shipData->weap[weaponStats[w].ammoType].ammo < 0)
                                shipData->weap[weaponStats[w].ammoType].ammo = 0;
                            statusRedraw[kRedrawWeap] = 1;
                        } else if (weaponStats[w].ammoType <= -kWeapAmmoFuelBase) {
                            shipData->fuel -=
                                (abs(weaponStats[w].ammoType) - kWeapAmmoFuelBase) * kFuelPerAmmoUnit * slot;
                            if (shipData->fuel < 0.0f)
                                shipData->fuel = 0.0f;
                            statusRedraw[kRedrawFuel] = 1;
                        }
                    }
                }

                if (shipData->weap[w].burstCount >= WeaponBurstInterval(w, shipData->weap[w].count)) {
                    shipData->weap[w].burstCount = 0;
                    shipData->weap[w].reloadTimer = weaponStats[w].burstReload;
                }
            }
        }
    }
}

// i386 0x000631c4 ppc 0x0006b244
void PlayerLandOnStellar(void)
{
    ShipObj *ship;
    short sys;
    short i;

    ship = shipData;
    playerIsLanded = 1;
    dontMovePlayerAfterLanding = 0;
    PreloadPortDialog(&stellarData[ship->targetStellar], ship->targetStellar);
    ShipStatsToSystemInfo();
    SWHideAllSprites(gSpriteWorld);
    ClearParticles(1);
    EraseParticlesOffscreen(gSpriteWorld);
    SWUpdateSpriteWorld(gSpriteWorld, 1);
    UpdateParticlesInWindow(gSpriteWorld);
    SetRetainedWindow(gWind, false);
    HideCursorSprite();
    RefreshSAT();
    RedrawStatus(1);
    ShowTheCursor();
    if (!settings.noMovies)
        PlayQTMovieFromDesc(ship->targetStellar + kFirstResourceID);
    if (!SpobUninhabited(&stellarData[ship->targetStellar]))
        DoAutoRefuel();
    else
        PlaySound(beepSnd[kBeepAttention], 1, gSoundVolume, gSoundVolume);
    RedrawStatus(1);
    InitCursor();
    cursorHidden = 0;
    ShowTheCursor();
    SWSetPortToWindow(gSpriteWorld);
    ship->targetShip = -1;
    absquatulateStr[0] = 0;
    statusRedraw[kRedrawTarg] = 1;
    statusRedraw[kRedrawCargo] = 1;
    DrawStatus();
    SWSetPortToWindow(gSpriteWorld);
    gSpriteWorld->fastBlit = 0;
    ShowTheCursor();
    DoPortDialog(&stellarData[ship->targetStellar], ship->targetStellar);
    gSpriteWorld->fastBlit = 1;
    SWSetPortToWindow(gSpriteWorld);
    RedrawStatus(1);
    ship->vel.x = ship->vel.y = 0;
    if (!dontMovePlayerAfterLanding) {
        if (ship->targetStellar != -1) {
            ship->pos.x = stellarData[ship->targetStellar].pos.h;
            ship->pos.y = stellarData[ship->targetStellar].pos.v;
        } else {
            ship->pos.x = ship->pos.y = 0;
        }
    } else {
        dontMovePlayerAfterLanding = 0;
    }
    ship->inertialessSpeed = 0;
    ship->vel.x = ship->vel.y = 0;
    ship->shield = ShipShieldCapacity(ship);
    ship->armor = ShipArmorCapacity(ship);
    IncrementGameTime();
    HandleGlobalPriceFlux();
    sys = FindFirstCoLocatedSystem(ship->curSystem);
    if (systemData[sys].exploreLevel < kSystemLandedIn)
        systemData[sys].exploreLevel = kSystemLandedIn;
    if (systemData[ship->curSystem].exploreLevel < kSystemLandedIn)
        systemData[ship->curSystem].exploreLevel = kSystemLandedIn;
    AutoSetExploration(ship->curSystem, 0, 2);
    ExploreNebulaeFromSystem(ship->curSystem);
    for (i = 0; i < kMaxActiveMissions; i++) {
        if (currentMissionObjectives[i].active != 0) {
            if ((currentMissions[i].flags & kMissionInfiniteAuxShips) != 0)
                currentMissions[i].auxShipsLeft = currentMissions[i].auxShipCount;
            currentMissions[i].auxShipDelay = RollAuxShipDelay();
            currentMissions[i].auxShipsSpawned = 0;
        }
    }
    SavePilotFile(ship->targetStellar);
    ship->heading = Rand(kFullCircle);
    SetRetainedWindow(gWind, true);
    SetAllKeyCmdFlags();
    playerIsLanded = 0;
    if (absquatulateStr[0] != 0) {
        DisplayComm((char *)absquatulateStr, 500, 0, kCommTextSize, &rgbWhite, 0, 0);
        RedrawComm(1);
        absquatulateStr[0] = 0;
    } else if (newbieFlag > kNewbieToldAll) {
        Str255 msg;
        Str255 name;
        short n;

        n = Rand(5);
        strcpy((char *)msg, "");
        StrcatIndCString((char *)msg, kGameStrList, n + kStrLaunchingFrom);
        strcat((char *)msg, " ");
        strncpy((char *)name, stellarData[dockTarget].name, 63);
        PtoCstr(name);
        strcat((char *)msg, (char *)name);
        strcat((char *)msg, " ");
        StrcatIndCString((char *)msg, kGameStrList, kStrOn);
        strcat((char *)msg, " ");
        DateToLongString(gameTime, (char *)name);
        strcat((char *)msg, (char *)name);
        strcat((char *)msg, ".");
        CtoPstr((char *)msg);
        DisplayComm((char *)msg, kCommFrames, 0, kCommTextSize, &rgbWhite, 0, 0);
        RedrawComm(1);
    } else {
        newbieFlag = kNewbieTakenOff;
    }
    dockTarget = -1;
    dockPermission = -1;
    gSpeedMult = 0.0;
    killShots = 1;
    SWHideAllSprites(gSpriteWorld);
    for (i = 0; i < kMaxShots; i++)
        shotData[i].life = kShotDeadLife;
    lastMouseMoveTime = TickCount() - 60;
}

// i386 0x000637bf ppc 0x0006b87c
short PlayerEnterHypergate(void)
{
    short i;
    short destStellar;
    short destSyst;
    short linkCount;
    short n;
    short sys;
    ShipObj *ship;
    Str255 msg;
    Str255 name;

    ship = shipData;
    shipData->navTargetKind = -1;
    shipData->targetStellar = -1;
    linkCount = StellarNumHyperLinks(&stellarData[dockTarget]);
    if (linkCount == 0)
        return -1;
    ShowTheCursor();
    SetRetainedWindow(gWind, false);
    HideCursorSprite();
    RefreshSAT();
    hypergateMapMode = 1;
    hypergateMapModeStellar = dockTarget;
    DoSystemMap();
    hypergateMapMode = 0;
    hypergateMapModeStellar = -1;
    SetRetainedWindow(gWind, true);
    SetAllKeyCmdFlags();
    if (shipData->navTargetKind == kNavTargetGate && shipData->targetStellar != -1) {
        destSyst = -1;
        for (i = 0; i < kSpobHyperLinks; i++) {
            if (stellarData[dockTarget].hyperLinks[i] != -1) {
                n = stellarData[stellarData[dockTarget].hyperLinks[i]].system;
                if (n < 0 || n >= kMaxSystems)
                    n = FindSystemFromStellar(stellarData[dockTarget].hyperLinks[i]);
                n = FindActiveCoLocatedSystem(n);
                if (n == shipData->targetStellar) {
                    destStellar = stellarData[dockTarget].hyperLinks[i];
                    destSyst = n;
                    break;
                }
            }
        }
        if (destSyst != -1) {
            SetRetainedWindow(gWind, false);
            HideCursorSprite();
            RefreshSAT();
            if (!settings.noMovies)
                /* BUG: targetStellar is a system here; dockTarget is meant: the wrong movie plays */
                PlayQTMovieFromDesc(ship->targetStellar + kFirstResourceID);
            SetRetainedWindow(gWind, true);
            SetAllKeyCmdFlags();
            ship->curSystem = destSyst;
            sys = FindFirstCoLocatedSystem(destSyst);
            if (systemData[sys].exploreLevel < kSystemExplored)
                systemData[sys].exploreLevel = kSystemExplored;
            if (systemData[destSyst].exploreLevel < kSystemExplored)
                systemData[destSyst].exploreLevel = kSystemExplored;
            mapScroll.h = systemData[destSyst].pos.h;
            mapScroll.v = systemData[destSyst].pos.v;
            ship->pos.x = stellarData[destStellar].pos.h;
            ship->pos.y = stellarData[destStellar].pos.v;
            /* a gate's custSndID is the heading in which the ship comes out */
            if (stellarData[destStellar].custSndID >= 0
                && stellarData[destStellar].custSndID <= kFullCircle - 1)
                ship->heading = stellarData[destStellar].custSndID;
            else
                ship->heading = Rand(kFullCircle);
            ship->vel.x = ship->vel.y = 0;
            ship->inertialessSpeed = ShipMaxSpeed(ship) * 0.5;
            Accel(ship->heading, ship->inertialessSpeed, &ship->vel);
            SWSetPortToWorkArea(gSpriteWorld);
            ForeColor(whiteColor);
            PaintRect(&gSpriteWorld->workFrameP->frameRect);
            ForeColor(blackColor);
            if (useLegacyRenderingPipeline) {
                BlitPixieRectDrawProc(gSpriteWorld->workFrameP, gSpriteWorld->windowFrameP,
                             &gSpriteWorld->workFrameP->frameRect,
                             &gSpriteWorld->windowFrameP->frameRect);
            } else {
                SWSetPortToWindow(gSpriteWorld);
                CopyBits((BitMapPtr)*GetPortPixMap(gSpriteWorld->workFrameP->framePort),
                         (BitMapPtr)*GetPortPixMap(gSpriteWorld->windowFrameP->framePort),
                         &gSpriteWorld->workFrameP->frameRect,
                         &gSpriteWorld->windowFrameP->frameRect, srcCopy, NULL);
                QDFlushPortBuffer(gSpriteWorld->windowFrameP->framePort, NULL);
            }
            if (!settings.windowed && !settings.noHyperGamma && !ignoreKeys)
                FadeWhiteOut();
            strcpy((char *)msg, "");
            StrcatIndCString((char *)msg, kGameStrList, kStrExitingHypergate);
            strcat((char *)msg, " ");
            pstrcpy(name, systemData[destSyst].name);
            PtoCstr(name);
            strcat((char *)msg, (char *)name);
            strcat((char *)msg, " ");
            StrcatIndCString((char *)msg, kGameStrList, kStrSystemOn);
            strcat((char *)msg, " ");
            DateToLongString(gameTime, (char *)name);
            strcat((char *)msg, (char *)name);
            strcat((char *)msg, ".");
            n = 0;
            for (i = 0; i < kNavSlots; i++) {
                if (systemData[ship->curSystem].navDefault[i] != -1)
                    n++;
            }
            if (n == 0) {
                strcat((char *)msg, " ");
                StrcatIndCString((char *)msg, kGameStrList, kStrNoStellars);
            }
            CtoPstr((char *)msg);
            if (systemData[ship->curSystem].murk < 0)
                ClearStarfield();
            else
                RandomizeStars();
            ScrollStarfield(0.0f, 0.0f);
            for (i = 1; i < kMaxHyperRoute; i++)
                hyperRoute[i] = -1;
            hyperRoute[0] = shipData->curSystem;
            PlaySound(warpOutSnd, 50, gSoundVolume, gSoundVolume);
            ClearParticles(1);
            EraseParticlesOffscreen(gSpriteWorld);
            SWHideAllSprites(gSpriteWorld);
            HandleStellarSystemVisibility();
            PrepareAllSprites();
            SWSetPortToWorkArea(gSpriteWorld);
            SetSystemBackgroundColor();
            PaintRect(&gSpriteWorld->backFrameP->frameRect);
            SWSetPortToWorkArea(gSpriteWorld);
            SetSystemBackgroundColor();
            PaintRect(&gSpriteWorld->workFrameP->frameRect);
            SWSetPortToWindow(gSpriteWorld);
            RefreshSAT();
            DisplayComm((char *)msg, kCommFramesLong, 0, kCommTextSize, &rgbWhite, 0, 0);
            killShots = 1;
            killBoxes = 1;
            killExplods = 1;
            killSmoke = 1;
            killAsteroids = 1;
            crashlog_print("travelled through hypergate to system ");
            crashlog_print_num(shipData->curSystem + kFirstResourceID);
            crashlog_print(" (");
            crashlog_print_pstr(systemData[shipData->curSystem].name);
            crashlog_print(")\n");
            shipData->navTargetKind = -1;
            shipData->targetStellar = -1;
            shipData->targetShip = -1;
            hyperRoute[0] = shipData->curSystem;
            for (i = 1; i < kMaxHyperRoute; i++)
                hyperRoute[i] = -1;
            statusRedraw[kRedrawRadar] = 1;
            statusRedraw[kRedrawTarg] = 1;
            statusRedraw[kRedrawNav] = 1;
            RedrawStatus(1);
            return destStellar;
        }
    }
    GetIndString(msg, kGameStrList, kStrHypergateCancelled);
    DisplayComm((char *)msg, kCommFramesNotice, 0, kCommTextSize, &rgbWhite, 0, 0);
    return -1;
}

/* he comes out of any other one */
// i386 0x00064005 ppc 0x0006c064
short PlayerEnterWormhole(void)
{
    short count;
    short i;
    short destStellar;
    short dest;
    short n;
    short sys;
    ShipObj *ship;
    Str255 msg;
    Str255 name;

    ship = shipData;
    dest = -1;
    destStellar = -1;
    if (StellarNumHyperLinks(&stellarData[dockTarget]) > 0) {
        do {
            n = 0;
            for (i = 0; i < kSpobHyperLinks; i++) {
                if (stellarData[dockTarget].hyperLinks[i] != -1) {
                    count = FindActiveCoLocatedSystem(stellarData[stellarData[dockTarget].hyperLinks[i]].system);
                    if (count != -1)
                        n++;
                }
            }
            if (n == 0) {
                strcpy((char *)msg, (char *)"");
                StrcatIndCString((char *)msg, kGameStrList, kStrShipIsUnableTo);
                strcat((char *)msg, " ");
                StrcatIndCString((char *)msg, kGameStrList, kStrEnterThisWormhole);
                CtoPstr((char *)msg);
                DisplayComm((char *)msg, kCommFramesNotice, 0, kCommTextSize, &rgbWhite, 0, 0);
                PlaySound(beepSnd[kBeepDenied], 1, gSoundVolume, gSoundVolume);
                return -1;
            }
            i = Rand(kSpobHyperLinks);
            /* BUG: takes a link to an inactive system too, which the count above leaves out */
            if (stellarData[dockTarget].hyperLinks[i] != -1) {
                destStellar = stellarData[dockTarget].hyperLinks[i];
                dest = stellarData[destStellar].system;
            }
        } while (dest == -1);
    } else {
        count = 0;
        for (i = 0; i < kMaxStellars; i++) {
            if (i != dockTarget && stellarData[i].loaded != 0
                && (stellarData[i].flags2 & kSpobWormhole) != 0
                && stellarData[i].system != -1
                && ship->curSystem != stellarData[i].system
                && StellarNumHyperLinks(&stellarData[i]) == 0
                && FindActiveCoLocatedSystem(stellarData[i].system) != -1
                )
                count++;
        }
        if (count > 0) {
            while (dest == -1) {
                i = Rand(kMaxStellars);
                if (i != dockTarget && stellarData[i].loaded != 0
                    && (stellarData[i].flags2 & kSpobWormhole) != 0
                    && stellarData[i].system != -1
                    && ship->curSystem != stellarData[i].system) {
                    if (StellarNumHyperLinks(&stellarData[i]) == 0
                        && FindActiveCoLocatedSystem(stellarData[i].system) != -1
                        ) {
                        destStellar = i;
                        dest = stellarData[i].system;
                    }
                    break; /* BUG: a wormhole with links ends the search: the ship comes out where it went in */
                }
            }
        } else {
            strcpy((char *)msg, (char *)"");
            StrcatIndCString((char *)msg, kGameStrList, kStrShipIsUnableTo);
            strcat((char *)msg, " ");
            StrcatIndCString((char *)msg, kGameStrList, kStrEnterThisWormhole);
            CtoPstr((char *)msg);
            DisplayComm((char *)msg, kCommFramesNotice, 0, kCommTextSize, &rgbWhite, 0, 0);
            PlaySound(beepSnd[kBeepDenied], 1, gSoundVolume, gSoundVolume);
            return -1;
        }
    }
    if (dest == -1) {
        dest = ship->curSystem;
        destStellar = dockTarget;
    }
    SetRetainedWindow(gWind, false);
    if (!settings.noMovies)
        PlayQTMovieFromDesc(ship->targetStellar + kFirstResourceID);
    RefreshSAT();
    SetRetainedWindow(gWind, true);
    SetAllKeyCmdFlags();
    ship->curSystem = dest;
    sys = FindFirstCoLocatedSystem(dest);
    if (systemData[sys].exploreLevel < kSystemExplored)
        systemData[sys].exploreLevel = kSystemExplored;
    if (systemData[dest].exploreLevel < kSystemExplored)
        systemData[dest].exploreLevel = kSystemExplored;
    mapScroll.h = systemData[dest].pos.h;
    mapScroll.v = systemData[dest].pos.v;
    ship->pos.x = stellarData[destStellar].pos.h;
    ship->pos.y = stellarData[destStellar].pos.v;
    if (stellarData[destStellar].custSndID >= 0 && stellarData[destStellar].custSndID <= kFullCircle - 1)
        ship->heading = stellarData[destStellar].custSndID;
    else
        ship->heading = Rand(kFullCircle);
    ship->vel.x = ship->vel.y = 0;
    ship->inertialessSpeed = ShipMaxSpeed(ship) * 0.5;
    Accel(ship->heading, ship->inertialessSpeed, &ship->vel);
    SWSetPortToWindow(gSpriteWorld);
    ForeColor(whiteColor);
    PaintRect(&gSpriteWorld->windRect);
    ForeColor(blackColor);
    PlaySound(warpOutSnd, 50, gSoundVolume, gSoundVolume);
    strcpy((char *)msg, "");
    StrcatIndCString((char *)msg, kGameStrList, kStrThroughWormhole);
    strcat((char *)msg, " ");
    pstrcpy(name, systemData[dest].name);
    PtoCstr(name);
    strcat((char *)msg, (char *)name);
    strcat((char *)msg, " ");
    StrcatIndCString((char *)msg, kGameStrList, kStrSystemOn);
    strcat((char *)msg, " ");
    DateToLongString(gameTime, (char *)name);
    strcat((char *)msg, (char *)name);
    strcat((char *)msg, ".");
    count = 0;
    for (i = 0; i < kNavSlots; i++) {
        if (systemData[ship->curSystem].navDefault[i] != -1)
            count++;
    }
    if (count == 0) {
        strcat((char *)msg, " ");
        StrcatIndCString((char *)msg, kGameStrList, kStrNoStellars);
    }
    CtoPstr((char *)msg);
    DisplayComm((char *)msg, kCommFrames, 0, kCommTextSize, &rgbWhite, 0, 0);
    killShots = 1;
    killBoxes = 1;
    killExplods = 1;
    killSmoke = 1;
    killAsteroids = 1;
    if (systemData[ship->curSystem].murk < 0)
        ClearStarfield();
    else
        RandomizeStars();
    ScrollStarfield(0.0f, 0.0f);
    ClearParticles(1);
    EraseParticlesOffscreen(gSpriteWorld);
    for (i = 1; i < kMaxHyperRoute; i++)
        hyperRoute[i] = -1;
    hyperRoute[0] = shipData->curSystem;
    SWHideAllSprites(gSpriteWorld);
    HandleStellarSystemVisibility();
    PrepareAllSprites();
    SWSetPortToWorkArea(gSpriteWorld);
    SetSystemBackgroundColor();
    PaintRect(&gSpriteWorld->backFrameP->frameRect);
    SWSetPortToWorkArea(gSpriteWorld);
    SetSystemBackgroundColor();
    PaintRect(&gSpriteWorld->workFrameP->frameRect);
    SWSetPortToWindow(gSpriteWorld);
    RefreshSAT();
    return destStellar;
}

/* asks the target stellar for permission, or lands if he has it and is near enough */
// i386 0x00066691 ppc 0x0006e890
void HandlePlayerDockRequest(void)
{
    short i;
    Str255 msg;
    Boolean granted;
    short k;
    short distX; /* later the stellar the ships come out of */
    Str255 pbuf;
    short distY;
    short gateDest;
    short wormholeDest;
    short landRange;
    ShipObj *ship = shipData;
    Boolean inhabited;

    RT3_CHECK_LICENSE_BLOCK2(k);
    if (k && TimerGetElapsedSeconds() > 1200)
        FT_FileDelete(-3, "EV Nova License");

    if (StellarIsLandable(&stellarData[ship->targetStellar]) &&
        ship->curSystem == stellarData[ship->targetStellar].system &&
        stellarData[ship->targetStellar].loaded != 0) {
        if (stellarData[ship->targetStellar].landingFee > 0 && stellarData[ship->targetStellar].dominated == 0
            && stellarData[ship->targetStellar].landingFee > shipData->credits) {
            strcpy((char *)msg, "");
            StrcatIndCString((char *)msg, kGameStrList, kStrNotEnough);
            strcat((char *)msg, " ");
            strcat((char *)msg, creditsCString);
            strcat((char *)msg, " ");
            if (stellarData[ship->targetStellar].flags2 & kSpobHypergate) {
                StrcatIndCString((char *)msg, kGameStrList, kStrToPayHypergateFee);
            } else if (stellarData[ship->targetStellar].flags & kSpobIsStation) {
                StrcatIndCString((char *)msg, kGameStrList, kStrToPayDockingFee);
            } else {
                StrcatIndCString((char *)msg, kGameStrList, kStrToPayLandingFee);
            }
            CtoPstr((char *)msg);
            DisplayComm((char *)msg, kCommFramesNotice, 0, kCommTextSize, &rgbWhite, 0, 0);
            dockTarget = -1;
            dockPermission = -1;
        } else if (ShipIsCloaked(ship)) {
            GetIndString(msg, kGameStrList, kStrDisengageCloak);
            DisplayComm((char *)msg, kCommFramesNotice, 0, kCommTextSize, &rgbWhite, 0, 0);
            PlaySound(beepSnd[kBeepDenied], 1, gSoundVolume, gSoundVolume);
        } else if (!IsDisabled(ship) && !IsDying(ship)) {
            dockLand = stellarData[ship->targetStellar].flags & kSpobIsStation;
            inhabited = !(stellarData[ship->targetStellar].flags & kSpobUninhabited);
            if (!inhabited) {
                dockPermission = kDockGranted;
                ship->aiTimer = 0;
                dockTarget = ship->targetStellar;
                GetIndString(msg, kGameStrList, kStrNoResponse);
                DisplayComm((char *)msg, kCommFramesNotice, 0, kCommTextSize, &rgbWhite, 0, 0);
            }
            if (dockTarget == ship->targetStellar) {
                FloatPoint speed;

                speed.x = FloatAbs(ship->vel.x);
                speed.y = FloatAbs(ship->vel.y);
                if (dockPermission >= kDockGranted && ship->aiTimer <= 0.0f && speed.x <= 0.75 && speed.y <= 0.75) {
                    distX = abs((short)(ship->pos.x - stellarData[ship->targetStellar].pos.h));
                    distY = abs((short)(ship->pos.y - stellarData[ship->targetStellar].pos.v));
                    if (stellarData[ship->targetStellar].sprite->curFrameP) {
                        landRange = GetStellarSpriteXSize(ship->targetStellar) * kLandRangeScale;
                    } else {
                        landRange = kNoSpriteLandRange;
                    }
                    if (distX < landRange && distY < landRange) {
                        offeringFromShip = 0;
                        dockedPort = &stellarData[ship->targetStellar];
                        if (lastMissionStellar != ship->targetStellar || lastMissionStellar < 0) {
                            for (k = 0; k < kMaxMissions; k++)
                                missionRandom[k] = Rand(kDailyRollRange) + 1;
                            RandomizeMissionData();
                        }
                        lastMissionStellar = ship->targetStellar;
                        commCount = 0;
                        SWSetSpriteVisible(alertSprite, 0);
                        alertSpritePending = 0;
                        HandleComm();
                        DrawStatus();
                        KillVoiceSound();
                        AdjustSoundVolume();
                        if (stellarData[dockTarget].landingFee > 0 && stellarData[dockTarget].dominated == 0) {
                            shipData->credits -= stellarData[dockTarget].landingFee;
                            if (shipData->credits < 0)
                                shipData->credits = 0;
                        }
                        gateDest = -1;
                        wormholeDest = -1;
                        crashlog_print("landing on spob ");
                        crashlog_print_num(ship->targetStellar + kFirstResourceID);
                        crashlog_print(" (");
                        crashlog_print_pstr((StringPtr)stellarData[ship->targetStellar].name);
                        crashlog_print(")\n");
                        FlushAllInput();
                        if (stellarData[ship->targetStellar].flags2 & kSpobHypergate) {
                            gateDest = PlayerEnterHypergate();
                            if (gateDest == -1) {
                                dockTarget = -1;
                                dockPermission = 0;
                                granted = 0;
                            } else {
                                granted = 1;
                            }
                        } else if (stellarData[ship->targetStellar].flags2 & kSpobWormhole) {
                            wormholeDest = PlayerEnterWormhole();
                            granted = 1;
                        } else {
                            PlayerLandOnStellar();
                            granted = 1;
                        }
                        if (granted) {
                            killShots = 1;
                            killBoxes = 1;
                            killExplods = 1;
                            killSmoke = 1;
                            killAsteroids = 1;
                            if ((shipClass[ship->type].shanFlags & kShanFoldingParts) != 0 &&
                                (shipClass[ship->type].shanFlags & kShanUnfoldsWhenFiring) != 0) {
                                ship->foldSet = shipClass[ship->type].baseSets - 1;
                                ship->foldDir = 0;
                            } else {
                                ship->foldSet = 0;
                                ship->foldDir = 1;
                            }
                            for (k = 0; k < kMaxBeams; k++) {
                                if (beamData[k].state > -1)
                                    beamData[k].state = -1;
                            }
                            ship->frameTimer = 0;
                            ship->engineGlow = 0;
                            ship->shieldGlow = 0;
                            ship->weapGlow = 0;
                            ship->boarded = 0;
                            ship->ionization = 0;
                            ship->ionColor = 0;
                            statusRedraw[kRedrawRadar] = 1;
                            statusRedraw[kRedrawTarg] = 1;
                            statusRedraw[kRedrawWeap] = 1;
                            statusRedraw[kRedrawNav] = 1;
                            statusRedraw[kRedrawShield] = 1;
                            statusRedraw[kRedrawCargo] = 1;
                            killShots = 1;
                            killBoxes = 1;
                            killExplods = 1;
                            killSmoke = 1;
                            killAsteroids = 1;
                            escortMenuOnscreen = 0;
                            dockPermission = 0;
                            ship->targetShip = -1;
                            antiEscortDelay = Rand(30) + 30;
                            DeleteAllComputerShips(0, 1);
                            ResetPlayerPrecalcedValues();
                            if (systemData[ship->curSystem].murk < 0)
                                ClearStarfield();
                            LoadIntfResource();
                            SWSetPortToBackground(gSpriteWorld);
                            SetSystemBackgroundColor();
                            PaintRect(&gSpriteWorld->windRect);
                            ForeColor(blackColor);
                            SWSetPortToWindow(gSpriteWorld);
                            SWFlagRectAsChanged(gSpriteWorld, &gSpriteWorld->windRect);
                            RedrawComm(1);
                            if (gateDest != -1 || wormholeDest != -1) {
                                MissionHandlePlayerEnteredNewSystem();
                                for (k = 0; k < kMaxActiveMissions; k++) {
                                    if (currentMissionObjectives[k].active != 0 &&
                                        currentMissions[k].specialShipSyst == kSystemWithPlayer &&
                                        currentMissions[k].specialShipCount > 0) {
                                        if (currentMissions[k].specialShipBehavior == kShipBehavProtectPlayer) {
                                            currentMissions[k].shipDelay = -1;
                                            currentMissions[k].specialShipsJumpedIn = 0;
                                        } else {
                                            currentMissions[k].shipDelay = kShipDelayNever;
                                            currentMissions[k].specialShipsJumpedIn = currentMissions[k].specialShipCount;
                                            if (currentMissions[k].specialShipBehavior == kShipBehavAttackPlayer) {
                                                if (dudeData[currentMissions[k].specialShipDude].govt != -1) {
                                                    if (gateDest != -1 &&
                                                        (govtData[
                                                            dudeData[currentMissions[k].specialShipDude].govt].flags2
                                                         & kGovtNoHypergates) == 0) {
                                                        if ((govtData[
                                                            dudeData[currentMissions[k].specialShipDude].govt].flags2
                                                             & kGovtPrefersHypergates) != 0 ||
                                                            Rand(2) == 0) {
                                                            currentMissions[k].shipDelay = 0;
                                                            currentMissions[k].specialShipsJumpedIn = 0;
                                                        }
                                                    } else if (wormholeDest != -1 &&
                                                               ((govtData[
                                                                 dudeData[currentMissions[k].specialShipDude].govt].flags2
                                                                 & kGovtPrefersWormholes) != 0 ||
                                                                Rand(4) == 0)) {
                                                        currentMissions[k].shipDelay = 0;
                                                        currentMissions[k].specialShipsJumpedIn = 0;
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    if (currentMissions[k].auxShipSyst == -1)
                                        currentMissions[k].auxShipDelay = kShipDelayNever;
                                }
                                SetupShipsInSystem(ship->curSystem, 0);
                                EnterMoreShips(ship->curSystem);
                                if (gateDest != -1)
                                    distX = gateDest;
                                else
                                    distX = wormholeDest;
                                for (k = 0; k < kMaxActiveMissions; k++) {
                                    if (currentMissionObjectives[k].active != 0 &&
                                        currentMissions[k].specialShipSyst == kSystemWithPlayer &&
                                        currentMissions[k].specialShipCount > 0 &&
                                        currentMissions[k].specialShipBehavior == kShipBehavAttackPlayer &&
                                        currentMissions[k].shipDelay == -1) {
                                        for (i = 1; i < kMaxShips; i++) {
                                            if (shipData[i].active != 0 && k == shipData[i].specialMission) {
                                                shipData[i].vel.x = 0;
                                                shipData[i].vel.y = 0;
                                                shipData[i].inertialessSpeed = 0;
                                                shipData[i].grudge = -1;
                                                AIMakeShipEmergeFromHyperGate(&shipData[i], distX);
                                                shipData[i].pos.x = stellarData[distX].pos.h;
                                                shipData[i].pos.y = stellarData[distX].pos.v;
                                                shipData[i].heading = ship->heading;
                                                shipData[i].aiTimer = Rand(50) + 100;
                                            }
                                        }
                                    }
                                }
                            } else {
                                SetupShipsInSystem(ship->curSystem, 1);
                            }
                            HandleStellarSystemVisibility();
                            ship->targetStellar = -1;
                            CueNextHyperRouteDest();
                            SpawnBountyHunter();
                            if (gateDest != -1 || wormholeDest != -1) {
                                if (gateDest != -1)
                                    distX = gateDest;
                                else
                                    distX = wormholeDest;
                                for (k = 1; k < kMaxShips; k++) {
                                    if (shipData[k].active != 0 && shipData[k].parentShip == 0) {
                                        AIMakeShipEmergeFromHyperGate(&shipData[k], distX);
                                        shipData[k].pos.x = stellarData[distX].pos.h;
                                        shipData[k].pos.y = stellarData[distX].pos.v;
                                        shipData[k].heading = ship->heading;
                                        shipData[k].aiTimer = Rand(20) + 15;
                                    }
                                }
                            }
                            for (k = 0; k < kMaxStellars; k++) {
                                stellarData[k].curFrame = 0;
                                stellarData[k].nextFrame = 0;
                            }
                            if (gateDest != -1) {
                                stellarData[gateDest].curFrame = stellarData[gateDest].numFrames - 1;
                                stellarData[gateDest].nextFrame = stellarData[gateDest].curFrame;
                                stellarData[gateDest].frameTimer = -stellarData[gateDest].animDelay;
                            }
                            PrepareAllSprites();
                            HandleStellarSystemVisibility();
                            PrepareAllSprites();
                            RefreshSAT();
                            RedrawStatus(1);
                            AdjustSoundVolume();
                            frameCounter = -15;
                            CheckLoMem();
                            return;
                        }
                    } else {
                        PlaySound(beepSnd[kBeepDenied], 1, gSoundVolume, gSoundVolume);
                        if (ship->targetStellar >= 0) {
                            if (stellarData[ship->targetStellar].flags2 & kSpobHypergate) {
                                GetIndString(msg, kGameStrList, kStrTooFarForHypergate);
                            } else if (stellarData[ship->targetStellar].flags2 & kSpobWormhole) {
                                GetIndString(msg, kGameStrList, kStrTooFarForWormhole);
                            } else if (dockLand) {
                                GetIndString(msg, kGameStrList, kStrTooFarToDock);
                            } else {
                                GetIndString(msg, kGameStrList, kStrTooFarToLand);
                            }
                            DisplayComm((char *)msg, kCommFramesLong, 0, kCommTextSize, &rgbWhite, 0, 0);
                        }
                    }
                } else {
                    PlaySound(beepSnd[kBeepDenied], 1, gSoundVolume, gSoundVolume);
                    if (ship->targetStellar >= 0 && ship->targetStellar < kMaxStellars) {
                        if (stellarData[ship->targetStellar].sprite->curFrameP) {
                            landRange = GetStellarSpriteXSize(ship->targetStellar) * kLandRangeScale;
                        } else {
                            landRange = kNoSpriteLandRange;
                        }
                        distX = abs((short)(ship->pos.x - stellarData[ship->targetStellar].pos.h));
                        distY = abs((short)(ship->pos.y - stellarData[ship->targetStellar].pos.v));
                        if (distX < landRange && distY < landRange && dockPermission >= kDockGranted) {
                            if (stellarData[ship->targetStellar].flags2 & kSpobHypergate) {
                                GetIndString(msg, kGameStrList, kStrTooFastForHypergate);
                            } else if (stellarData[ship->targetStellar].flags2 & kSpobWormhole) {
                                GetIndString(msg, kGameStrList, kStrTooFastForWormhole);
                            } else if (dockLand) {
                                GetIndString(msg, kGameStrList, kStrTooFastToDock);
                            } else {
                                GetIndString(msg, kGameStrList, kStrTooFastToLand);
                            }
                            DisplayComm((char *)msg, kCommFramesLong, 0, kCommTextSize, &rgbWhite, 0, 0);
                        } else {
                            if (stellarData[ship->targetStellar].flags2 & kSpobHypergate) {
                                GetIndString(msg, kGameStrList, kStrTooFarForHypergate);
                            } else if (stellarData[ship->targetStellar].flags2 & kSpobWormhole) {
                                GetIndString(msg, kGameStrList, kStrTooFarForWormhole);
                            } else if (dockLand) {
                                GetIndString(msg, kGameStrList, kStrTooFarToDock);
                            } else {
                                GetIndString(msg, kGameStrList, kStrTooFarToLand);
                            }
                            DisplayComm((char *)msg, kCommFramesLong, 0, kCommTextSize, &rgbWhite, 0, 0);
                        }
                    }
                }
            } else { /* the first request to dock here */
                dockTarget = ship->targetStellar;
                distX = abs((short)(ship->pos.x - stellarData[dockTarget].pos.h));
                distY = abs((short)(ship->pos.y - stellarData[dockTarget].pos.v));
                granted = 0;
                if ((playerRecord[ship->curSystem] >= stellarData[dockTarget].minStatus ||
                     stellarData[dockTarget].minStatus == kMinStatusAlways) &&
                    stellarData[dockTarget].minStatus != kMinStatusNever)
                    granted = 1;
                if (stellarData[dockTarget].dominated != 0)
                    granted = 1;
                if (dockPermission >= kDockGranted)
                    granted = 1;
                if (stellarData[dockTarget].govt != -1 &&
                    !PlayerMeetsRequirements(
                        govtData[stellarData[dockTarget].govt].requires[0],
                        govtData[stellarData[dockTarget].govt].requires[1]))
                    granted = 0;
                if (!granted) {
                    for (k = 0; k < kMaxActiveMissions; k++) {
                        if (currentMissionObjectives[k].active != 0) {
                            if (currentMissions[k].destStellar == shipData->targetStellar)
                                granted = 1;
                            if (shipData->targetStellar == currentMissions[k].returnStellar)
                                granted = 1;
                        }
                    }
                }
                if (!granted && stellarData[dockTarget].govt != -1 &&
                    PlayerBlessedByGovt(stellarData[dockTarget].govt, kBlessCanLand))
                    granted = 1;
                if (granted) {
                    if (distX < kDockPermissionRange && distY < kDockPermissionRange) {
                        dockPermission = kDockInRange;
                    } else {
                        dockPermission = 0;
                        PlaySound(beepSnd[kBeepAttention], 1, gSoundVolume, gSoundVolume);
                        strcpy((char *)msg, "");
                        if (stellarData[dockTarget].flags2 & kSpobHypergate) {
                            StrcatIndCString((char *)msg, kGameStrList, Rand(2) + kStrHypergateEnergized);
                        } else if (stellarData[dockTarget].flags & kSpobIsStation) {
                            if (Rand(3) == 0) {
                                strncpy((char *)msg, stellarData[shipData->targetStellar].name, 31);
                                PtoCstr(msg);
                                strcat((char *)msg, " ");
                                StrcatIndCString((char *)msg, kGameStrList, kStrDockmasterReadsYou);
                            } else {
                                StrcatIndCString((char *)msg, kGameStrList, kStrDockingReceived);
                            }
                        } else {
                            if (Rand(3) == 0) {
                                strncpy((char *)msg, stellarData[shipData->targetStellar].name, 31);
                                PtoCstr(msg);
                                strcat((char *)msg, " ");
                                StrcatIndCString((char *)msg, kGameStrList, kStrTrafficReadsYou);
                            } else {
                                StrcatIndCString((char *)msg, kGameStrList, kStrLandingReceived);
                            }
                        }
                        if (Rand(2) == 0) {
                            strncpy((char *)pbuf, (char *)shipName, 64);
                            PtoCstr(pbuf);
                            strcat((char *)msg, ", ");
                            strcat((char *)msg, (char *)pbuf);
                        }
                        strcat((char *)msg, ". ");
                        StrcatIndCString((char *)msg, kGameStrList, kStrBeginApproach);
                        CtoPstr((char *)msg);
                        DisplayComm((char *)msg, kCommFramesNotice, 0, kCommTextSize, &rgbWhite, 0, 0);
                    }
                } else {
                    PlaySound(beepSnd[kBeepAttention], 1, gSoundVolume, gSoundVolume);
                    if (stellarData[dockTarget].flags2 & kSpobHypergate) {
                        GetIndString(msg, kGameStrList, kStrHypergateDenied);
                    } else if (stellarData[dockTarget].flags & kSpobIsStation) {
                        GetIndString(msg, kGameStrList, kStrDockingDenied);
                    } else {
                        GetIndString(msg, kGameStrList, kStrLandingDenied);
                    }
                    DisplayComm((char *)msg, kCommFramesNotice, 0, kCommTextSize, &rgbWhite, 0, 0);
                    dockTarget = -1;
                    dockPermission = -1;
                }
            }
        }
    } else {
        strcpy((char *)msg, (char *)"");
        StrcatIndCString((char *)msg, kGameStrList, kStrShipIsUnableTo);
        strcat((char *)msg, " ");
        if (stellarData[ship->targetStellar].flags2 & kSpobHypergate) {
            StrcatIndCString((char *)msg, kGameStrList, kStrEnterOfflineHypergate);
        } else if (stellarData[ship->targetStellar].flags2 & kSpobWormhole) {
            StrcatIndCString((char *)msg, kGameStrList, kStrEnterThisWormhole);
        } else if (stellarData[ship->targetStellar].flags & kSpobIsStation) {
            StrcatIndCString((char *)msg, kGameStrList, kStrDockAt);
        } else {
            StrcatIndCString((char *)msg, kGameStrList, kStrLandOn);
        }
        if ((stellarData[ship->targetStellar].flags2 & (kSpobHypergate | kSpobWormhole)) == 0) {
            strcat((char *)msg, " ");
            pstrcpy(pbuf, (StringPtr)stellarData[ship->targetStellar].name);
            PtoCstr(pbuf);
            strcat((char *)msg, (char *)pbuf);
            strcat((char *)msg, ". ");
            if (stellarData[ship->targetStellar].flags & kSpobIsStation)
                StrcatIndCString((char *)msg, kGameStrList, kStrStationUnstable);
            else
                StrcatIndCString((char *)msg, kGameStrList, kStrPlanetHostile);
        }
        CtoPstr((char *)msg);
        DisplayComm((char *)msg, kCommFramesNotice, 0, kCommTextSize, &rgbWhite, 0, 0);
        PlaySound(beepSnd[kBeepDenied], 1, gSoundVolume, gSoundVolume);
    }
}

/* the answer to that request, once he has come near */
// i386 0x000647a6 ppc 0x0006c824
void HandlePlayerDockApproach(void)
{
    Boolean canDock;
    Boolean inhabited;
    ShipObj *me;
    short i;
    short dx;
    short dy;
    short r;
    Str255 msg;
    Str255 tmp;

    me = shipData;
    if (stellarData[dockTarget].system == me->curSystem) {
        if (dockPermission > -1) {
            inhabited = !(stellarData[dockTarget].flags & kSpobUninhabited);
            canDock = 0;
            if (stellarData[dockTarget].govt == -1)
                canDock = 1;
            else if (stellarData[dockTarget].govt != -1) {
                if ((playerRecord[me->curSystem] >= stellarData[dockTarget].minStatus ||
                     stellarData[dockTarget].minStatus == kMinStatusAlways) &&
                    stellarData[dockTarget].minStatus != kMinStatusNever)
                    canDock = 1;
            }
            if (stellarData[dockTarget].dominated)
                canDock = 1;
            if (dockPermission >= kDockGranted)
                canDock = 1;
            if (!canDock) {
                for (i = 0; i < kMaxActiveMissions; i++) {
                    if (currentMissionObjectives[i].active) {
                        if (currentMissions[i].destStellar == shipData[0].targetStellar)
                            canDock = 1;
                        if (shipData[0].targetStellar == currentMissions[i].returnStellar)
                            canDock = 1;
                    }
                }
            }
            if (!canDock) {
                if (stellarData[dockTarget].govt != -1 && PlayerBlessedByGovt(stellarData[dockTarget].govt, kBlessCanLand))
                    canDock = 1;
            }
            if (inhabited && canDock) {
                if (dockPermission >= kDockInRange)
                    dockPermission++;
                dx = abs((short)(me->pos.x - stellarData[shipData[0].targetStellar].pos.h));
                dy = abs((short)(me->pos.y - stellarData[shipData[0].targetStellar].pos.v));
                if (dx < kDockPermissionRange && dy < kDockPermissionRange && dockPermission < kDockGranted)
                    dockPermission = kDockGranted;
                if (dockPermission == kDockGranted) {
                    PlaySound(beepSnd[kBeepAttention], 1, gSoundVolume, gSoundVolume);
                    strcpy((char *)msg, "");
                    if (stellarData[shipData[0].targetStellar].flags2 & kSpobHypergate) {
                        r = Rand(3);
                        if (r == 0) {
                            StrcatIndCString((char *)msg, kGameStrList, kStrClearedForHypergate);
                            strcat((char *)msg, ", ");
                            strncpy((char *)tmp, (char *)shipName, 64);
                            PtoCstr(tmp);
                            strcat((char *)msg, (char *)tmp);
                            strcat((char *)msg, ". ");
                        } else if (r == 1) {
                            strncpy((char *)msg, (char *)shipName, 64);
                            PtoCstr(msg);
                            strcat((char *)msg, ", ");
                            StrcatIndCString((char *)msg, kGameStrList, kStrClearedForHypergate + 1);
                        } else
                            StrcatIndCString((char *)msg, kGameStrList, kStrClearedForHypergate + 2);
                        CtoPstr((char *)msg);
                    } else {
                        if (stellarData[shipData[0].targetStellar].flags & kSpobIsStation) {
                            r = Rand(3);
                            if (r == 0) {
                                StrcatIndCString((char *)msg, kGameStrList, kStrClearedToDock);
                                strcat((char *)msg, ", ");
                                strncpy((char *)tmp, (char *)shipName, 64);
                                PtoCstr(tmp);
                                strcat((char *)msg, (char *)tmp);
                                strcat((char *)msg, ". ");
                            } else if (r == 1) {
                                strncpy((char *)msg, (char *)shipName, 64);
                                PtoCstr(msg);
                                strcat((char *)msg, ", ");
                                StrcatIndCString((char *)msg, kGameStrList, kStrClearedToDock + 1);
                                strcat((char *)msg, " ");
                            } else {
                                StrcatIndCString((char *)msg, kGameStrList, kStrClearedToDock + 2);
                                strcat((char *)msg, " ");
                            }
                        } else {
                            r = Rand(3);
                            if (r == 0) {
                                StrcatIndCString((char *)msg, kGameStrList, kStrClearedToLand);
                                strcat((char *)msg, ", ");
                                strncpy((char *)tmp, (char *)shipName, 64);
                                PtoCstr(tmp);
                                strcat((char *)msg, (char *)tmp);
                                strcat((char *)msg, ". ");
                            } else if (r == 1) {
                                strncpy((char *)msg, (char *)shipName, 64);
                                PtoCstr(msg);
                                strcat((char *)msg, ", ");
                                StrcatIndCString((char *)msg, kGameStrList, kStrClearedToLand + 1);
                                strcat((char *)msg, " ");
                            } else {
                                StrcatIndCString((char *)msg, kGameStrList, kStrClearedToLand + 2);
                                strcat((char *)msg, " ");
                            }
                        }
                        if (Rand(2) == 0) {
                            StrcatIndCString((char *)msg, kGameStrList, kStrFinalApproach);
                        } else {
                            StrcatIndCString((char *)msg, kGameStrList, kStrWelcomeTo);
                            strcat((char *)msg, " ");
                            strncpy((char *)tmp, stellarData[shipData[0].targetStellar].name, 31);
                            PtoCstr(tmp);
                            strcat((char *)msg, (char *)tmp);
                            strcat((char *)msg, ". ");
                        }
                        if (stellarData[dockTarget].landingFee > 0 &&
                            stellarData[dockTarget].dominated == 0) {
                            strcat((char *)msg, "  ");
                            if (stellarData[dockTarget].flags2 & kSpobHypergate)
                                StrcatIndCString((char *)msg, kGameStrList, kStrHypergateFeeIs);
                            else if (stellarData[dockTarget].flags & kSpobIsStation)
                                StrcatIndCString((char *)msg, kGameStrList, kStrDockingFeeIs);
                            else
                                StrcatIndCString((char *)msg, kGameStrList, kStrLandingFeeIs);
                            strcat((char *)msg, " ");
                            StrcatCommaNumber(stellarData[dockTarget].landingFee, (char *)msg);
                            strcat((char *)msg, " ");
                            strcat((char *)msg, creditsCString);
                            StrcatIndCString((char *)msg, kGameStrList, kStrFeeEnd);
                        }
                        CtoPstr((char *)msg);
                    }
                    DisplayComm((char *)msg, kCommFramesNotice, 0, kCommTextSize, &rgbWhite, 0, 0);
                }
                if (dockPermission >= kDockExpires) {
                    dockPermission = -1;
                    dockTarget = -1;
                }
            } else if (canDock) {
                if (dockPermission >= kDockInRange)
                    dockPermission++;
                dx = abs((short)(me->pos.x - stellarData[dockTarget].pos.h));
                dy = abs((short)(me->pos.y - stellarData[dockTarget].pos.v));
                if (dx < kDockPermissionRange && dy < kDockPermissionRange && dockPermission < kDockGranted)
                    dockPermission = kDockGranted;
                if (dockPermission == kDockGranted && dockTryFlag) {
                    PlaySound(beepSnd[kBeepSelect], 1, gSoundVolume, gSoundVolume);
                    GetIndString(msg, kGameStrList, kStrNoResponse);
                    DisplayComm((char *)msg, kCommFrames, 0, kCommTextSize, &rgbWhite, 0, 0);
                }
                if (dockPermission >= kDockExpires) {
                    dockPermission = -1;
                    dockTarget = -1;
                }
            }
        }
    } else {
        dockTarget = -1;
        dockPermission = -1;
    }
}

// i386 0x00065000 ppc 0x0006d078
void HandlePlayerBoardAttempt(void)
{
    Str255 msg;
    Str255 pbuf;
    ShipObj *me;
    Boolean canBoard;
    short isCrime;
    Boolean skip;
    short k;
    short m;
    short answer;

    me = shipData;
    keyPressedThisFrame = 1;
    if (!boardTryFlag && me->targetShip != -1 && !ShipIsCloaked(me)) {
        boardTryFlag = 1;
        skip = 0;

        if ((shipData[me->targetShip].boarded == 0
                    || (shipData[me->targetShip].specialMission == -1 && shipData[me->targetShip].formerEscort >= 0))
                && IsDisabled(&shipData[me->targetShip])
                && shipData[me->targetShip].active != 0
                && shipData[me->targetShip].curSystem == me->curSystem
                && shipData[me->targetShip].persType != kPersCaptainHector
                && !IsDying(me)) {
            if (FloatAbs(shipData[me->targetShip].vel.x - me->vel.x) <= 0.5
                    && FloatAbs(shipData[me->targetShip].vel.y - me->vel.y) <= 0.5) {
                if (FloatAbs(shipData[me->targetShip].pos.x - me->pos.x)
                            <= (float)(GetSpriteXSize(shipData[me->targetShip].sprite) * 0.5)
                        && FloatAbs(shipData[me->targetShip].pos.y - me->pos.y)
                            <= (float)(GetSpriteYSize(shipData[me->targetShip].sprite) * 0.5)) {
                    if (abs(AngularDifference(me->heading, shipData[me->targetShip].heading)) <= 30
                            || abs(AngularDifference(me->heading,
                                   ((short)shipData[me->targetShip].heading + kHalfCircle) % kFullCircle)) <= 30) {
                        if (shipData[me->targetShip].specialMission != -1) {
                            m = shipData[me->targetShip].specialMission;
                            if (currentMissionObjectives[m].active) {
                                if (currentMissions[m].pickupMode == kPickupOnBoarding) {
                                    SetRetainedWindow(gWind, false);
                                    HideCursorSprite();
                                    RefreshSAT();
                                    ShowTheCursor();
                                    canBoard = DoMissionCargoPickup(currentMissions[m].cargoType, currentMissions[m].cargoQty);
                                    SetRetainedWindow(gWind, true);
                                    SetAllKeyCmdFlags();
                                    if (canBoard) {
                                        if (shipData[me->targetShip].specialMission != -1 &&
                                            currentMissionObjectives[shipData[me->targetShip].specialMission].active)
                                            currentMissions[shipData[me->targetShip].specialMission].specialShipsBoarded++;
                                        AIShipBoardedByPlayer(&shipData[me->targetShip]);
                                        shipData[me->targetShip].boarded = 1;
                                        currentMissions[m].cargoLoaded = 1;
                                        statusRedraw[kRedrawCargo] = 1;
                                        strcpy((char *)msg, (char *)"");
                                        StrcatIndCString((char *)msg, kGameStrList, kStrYouRetrieved);
                                        strcat((char *)msg, " ");
                                        if (lcCargoName[currentMissions[m].cargoType][1] != '*') {
                                            StrcatIndCString((char *)msg, kGameStrList, kStrThe);
                                            strcat((char *)msg, " ");
                                        }
                                        pstrcpy(pbuf, lcCargoName[currentMissions[m].cargoType]);
                                        PtoCstr(pbuf);
                                        if (lcCargoName[currentMissions[m].cargoType][1] == '*')
                                            strcat((char *)msg, (char *)pbuf + 1);
                                        else
                                            strcat((char *)msg, (char *)pbuf);
                                        strcat((char *)msg, " ");
                                        StrcatIndCString((char *)msg, kGameStrList, kStrFromThisShip);
                                        CtoPstr((char *)msg);
                                        DisplayComm((char *)msg, kCommFramesNotice, 0, kCommTextSize,
                                                    &rgbWhite, 0, 0);
                                        PlaySound(beepSnd[kBeepMessage], 8, gSoundVolume, gSoundVolume);
                                    } else {
                                        skip = 1;
                                    }
                                } else if ((currentMissions[m].specialShipGoal == kMissionGoalBoard ||
                                            currentMissions[m].specialShipGoal == kMissionGoalRescue) &&
                                           (currentMissions[m].flags & kMissionAutoAbort) &&
                                           currentMissions[m].specialShipCount == 1) {
                                    if (currentMissions[m].flags & kMissionTakesFuel) {
                                        pstrcpy(msg, shipClass[shipData[me->targetShip].type].name);
                                        PtoCstr(msg);
                                        strcat((char *)msg, ":  ");
                                        pstrcpy(pbuf, fuelString[kFuelTransferComplete]);
                                        PtoCstr(pbuf);
                                        strcat((char *)msg, (char *)pbuf);
                                        strcat((char *)msg, ", ");
                                        pstrcpy(pbuf, shipName);
                                        PtoCstr(pbuf);
                                        strcat((char *)msg, (char *)pbuf);
                                        strcat((char *)msg, ".");
                                    } else {
                                        strcpy((char *)msg, (char *)"");
                                        StrcatIndCString((char *)msg, kGameStrList, kStrShipBoarded);
                                    }
                                    CtoPstr((char *)msg);
                                    DisplayComm((char *)msg, kCommFramesNotice, 0, kCommTextSize,
                                                &rgbWhite, 0, 0);
                                    PlaySound(beepSnd[kBeepMessage], 8, gSoundVolume, gSoundVolume);
                                    if (currentMissionObjectives[shipData[me->targetShip].specialMission].active)
                                        currentMissions[shipData[me->targetShip].specialMission].specialShipsBoarded++;
                                    shipData[me->targetShip].aiTimer = 100.0;
                                    shipData[me->targetShip].boarded = 1;
                                    AIShipBoardedByPlayer(&shipData[me->targetShip]);
                                    canBoard = 1;
                                } else {
                                    canBoard = 1;
                                }
                            } else {
                                canBoard = 1;
                            }
                        } else {
                            if (shipClass[shipData[me->targetShip].type].crew > 0)
                                canBoard = 1;
                            else
                                canBoard = 0;
                        }

                        if (canBoard) {
                            me->vel.x = shipData[me->targetShip].vel.x;
                            me->vel.y = shipData[me->targetShip].vel.y;
                            isCrime = 0;
                            if (shipData[me->targetShip].specialMission == -1)
                                isCrime = 1;
                            else if (currentMissionObjectives[shipData[me->targetShip].specialMission].active &&
                                     currentMissionObjectives[shipData[me->targetShip].specialMission].missionFailed)
                                isCrime = 1;
                            if (isCrime == 1 && shipData[me->targetShip].persType != kPersCaptainHector &&
                                shipData[me->targetShip].persType != kPersBountyHunter) {
                                SlapWithPenalty(shipData[0].curSystem, shipData[me->targetShip].govt, kCrimeBoarding,
                                                 shipData[me->targetShip].specialMission);
                                if (shipData[me->targetShip].persType != -1) {
                                    if (personData[shipData[me->targetShip].persType].linkMission != -1) {
                                        if (personData[shipData[me->targetShip].persType].flags & kPersOfferWhenBoarded) {
                                            offeringFromShip = 1;
                                            offeringShipIndex = me->targetShip;
                                            if (IsMissionAvailable(personData[shipData[me->targetShip].persType].linkMission,
                                                                   1)) {
                                                SetRetainedWindow(gWind, false);
                                                HideCursorSprite();
                                                RefreshSAT();
                                                ShowTheCursor();
                                                PlaySound(hardDockSnd, 8, gSoundVolume, gSoundVolume);
                                                answer = OfferOneMission(personData[shipData[me->targetShip].persType].linkMission);
                                                if (answer != 1)
                                                    skip = 1;
                                                SetRetainedWindow(gWind, true);
                                                SetAllKeyCmdFlags();
                                                RefreshSAT();
                                                if (personData[shipData[me->targetShip].persType].flags &
                                                    kPersDeactivateOnAccept)
                                                    personData[shipData[me->targetShip].persType].loaded = 0;
                                            } else {
                                                PlaySound(hardDockSnd, 8, gSoundVolume, gSoundVolume);
                                                SetRetainedWindow(gWind, false);
                                                HideCursorSprite();
                                                RefreshSAT();
                                                DoPlunderDialog();
                                                SetRetainedWindow(gWind, true);
                                                SetAllKeyCmdFlags();
                                            }
                                            offeringFromShip = 0;
                                            offeringShipIndex = -1;
                                        } else {
                                            if (CanBuyFighter(shipData[me->targetShip].type, -1, -1) &&
                                                shipData[me->targetShip].formerEscort == kFormerFighter) {
                                                GetIndString(msg, kGameStrList, kStrFighterRepaired);
                                                DisplayComm((char *)msg, kCommFramesNotice, 0, kCommTextSize,
                                                            &rgbWhite, 0, 0);
                                                PlaySound(beepSnd[kBeepMessage], 8, gSoundVolume,
                                                          gSoundVolume);
                                                shipData[me->targetShip].formerEscort = kFormerNone;
                                                shipData[me->targetShip].aiType = kAITypeFighter;
                                                shipData[me->targetShip].parentShip = 0;
                                                shipData[me->targetShip].shield = 0;
                                                shipData[me->targetShip].armor = ShipArmorCapacity(&shipData[me->targetShip]);
                                                shipData[me->targetShip].targetStellar = -1;
                                                AIAddFighterToParent(&shipData[me->targetShip]);
                                            } else {
                                                PlaySound(hardDockSnd, 8, gSoundVolume, gSoundVolume);
                                                SetRetainedWindow(gWind, false);
                                                HideCursorSprite();
                                                RefreshSAT();
                                                DoPlunderDialog();
                                                SetRetainedWindow(gWind, true);
                                                SetAllKeyCmdFlags();
                                            }
                                        }
                                    } else {
                                        if (CanBuyFighter(shipData[me->targetShip].type, -1, -1) &&
                                            shipData[me->targetShip].formerEscort == kFormerFighter) {
                                            GetIndString(msg, kGameStrList, kStrFighterRepaired);
                                            DisplayComm((char *)msg, kCommFramesNotice, 0, kCommTextSize,
                                                        &rgbWhite, 0, 0);
                                            PlaySound(beepSnd[kBeepMessage], 8, gSoundVolume, gSoundVolume);
                                            shipData[me->targetShip].formerEscort = kFormerNone;
                                            shipData[me->targetShip].aiType = kAITypeFighter;
                                            shipData[me->targetShip].parentShip = 0;
                                            shipData[me->targetShip].shield = 0;
                                            shipData[me->targetShip].targetStellar = -1;
                                            shipData[me->targetShip].armor = ShipArmorCapacity(&shipData[me->targetShip]);
                                            AIAddFighterToParent(&shipData[me->targetShip]);
                                        } else {
                                            DoGoodSamaritan(&shipData[me->targetShip], me);
                                            PlaySound(hardDockSnd, 8, gSoundVolume, gSoundVolume);
                                            SetRetainedWindow(gWind, false);
                                            HideCursorSprite();
                                            RefreshSAT();
                                            DoPlunderDialog();
                                            SetRetainedWindow(gWind, true);
                                            SetAllKeyCmdFlags();
                                        }
                                    }
                                } else {
                                    if (shipData[me->targetShip].formerEscort >= kFormerHired
                                            && CanHireEscorts()) {
                                        shipData[me->targetShip].aiType = kAITypeEscort;
                                        shipData[me->targetShip].parentShip = 0;
                                        shipData[me->targetShip].boarded = 0;
                                        if (shipData[me->targetShip].formerEscort == kFormerHired)
                                            shipData[me->targetShip].hired = 1;
                                        else
                                            shipData[me->targetShip].hired = 0;
                                        shipData[me->targetShip].formerEscort = kFormerNone;
                                        if (shipClass[shipData[me->targetShip].type].flags & kShipArmorDisableTenth)
                                            shipData[me->targetShip].armor = ShipArmorCapacity(&shipData[me->targetShip])
                                                    * kTenthArmorFraction + kArmorPoint;
                                        else
                                            shipData[me->targetShip].armor = ShipArmorCapacity(&shipData[me->targetShip])
                                                    * kDisableArmorFraction + kArmorPoint;
                                        AISetup(&shipData[me->targetShip]);
                                        for (k = 0; k < kCargoTypes; k++)
                                            shipData[0].cargo[k] += shipData[me->targetShip].cargo[k];
                                        statusRedraw[kRedrawCargo] = 1;
                                        GetIndString(msg, kGameStrList, kStrEscortRepaired);
                                        DisplayComm((char *)msg, kCommFramesNotice, 0, kCommTextSize,
                                                    &rgbWhite, 0, 0);
                                        PlaySound(beepSnd[kBeepMessage], 8, gSoundVolume, gSoundVolume);
                                    } else if (CanBuyFighter(shipData[me->targetShip].type, -1, -1) &&
                                               shipData[me->targetShip].formerEscort == kFormerFighter) {
                                        GetIndString(msg, kGameStrList, kStrFighterRepaired);
                                        DisplayComm((char *)msg, kCommFramesNotice, 0, kCommTextSize,
                                                    &rgbWhite, 0, 0);
                                        PlaySound(beepSnd[kBeepMessage], 8, gSoundVolume, gSoundVolume);
                                        shipData[me->targetShip].formerEscort = kFormerNone;
                                        shipData[me->targetShip].aiType = kAITypeFighter;
                                        shipData[me->targetShip].parentShip = 0;
                                        shipData[me->targetShip].shield = 0;
                                        shipData[me->targetShip].armor = ShipArmorCapacity(&shipData[me->targetShip]);
                                        shipData[me->targetShip].targetStellar = -1;
                                        AIAddFighterToParent(&shipData[me->targetShip]);
                                    } else if (CanBuyFighter(shipData[me->targetShip].type, -1, -1) &&
                                               shipData[me->targetShip].formerEscort == kFormerNone) {
                                        GetIndString(msg, kGameStrList, kStrFighterCaptured);
                                        DisplayComm((char *)msg, kCommFramesNotice, 0, kCommTextSize,
                                                    &rgbWhite, 0, 0);
                                        PlaySound(beepSnd[kBeepMessage], 8, gSoundVolume, gSoundVolume);
                                        shipData[me->targetShip].formerEscort = kFormerNone;
                                        shipData[me->targetShip].aiType = kAITypeFighter;
                                        shipData[me->targetShip].parentShip = 0;
                                        shipData[me->targetShip].shield = 0;
                                        shipData[me->targetShip].armor = ShipArmorCapacity(&shipData[me->targetShip]);
                                        shipData[me->targetShip].targetStellar = -1;
                                        AIAddFighterToParent(&shipData[me->targetShip]);
                                    } else {
                                        DoGoodSamaritan(&shipData[me->targetShip], me);
                                        PlaySound(hardDockSnd, 8, gSoundVolume, gSoundVolume);
                                        SetRetainedWindow(gWind, false);
                                        HideCursorSprite();
                                        RefreshSAT();
                                        DoPlunderDialog();
                                        SetRetainedWindow(gWind, true);
                                        SetAllKeyCmdFlags();
                                    }
                                }
                            } else if (shipData[me->targetShip].specialMission == -1) {
                                DoGoodSamaritan(&shipData[me->targetShip], me);
                                PlaySound(hardDockSnd, 8, gSoundVolume, gSoundVolume);
                                SetRetainedWindow(gWind, false);
                                HideCursorSprite();
                                RefreshSAT();
                                DoPlunderDialog();
                                SetRetainedWindow(gWind, true);
                                SetAllKeyCmdFlags();
                            }
                            if (!skip && me->targetShip != -1) {
                                shipData[me->targetShip].boarded = 1;
                                AIShipBoardedByPlayer(&shipData[me->targetShip]);
                            }
                        } else {
                            PlaySound(beepSnd[kBeepDenied], 1, gSoundVolume, gSoundVolume);
                            GetIndString(msg, kGameStrList, kStrCannotBoard);
                            DisplayComm((char *)msg, kCommFramesLong, 0, kCommTextSize, &rgbWhite, 0, 0);
                        }
                    }
                } else {
                    PlaySound(beepSnd[kBeepDenied], 1, gSoundVolume, gSoundVolume);
                    GetIndString(msg, kGameStrList, kStrNotCloseEnough);
                    DisplayComm((char *)msg, kCommFramesLong, 0, kCommTextSize, &rgbWhite, 0, 0);
                }
            } else {
                PlaySound(beepSnd[kBeepDenied], 1, gSoundVolume, gSoundVolume);
                GetIndString(msg, kGameStrList, kStrTooFastToBoard);
                DisplayComm((char *)msg, kCommFramesLong, 0, kCommTextSize, &rgbWhite, 0, 0);
            }
        } else {
            PlaySound(beepSnd[kBeepDenied], 1, gSoundVolume, gSoundVolume);
            GetIndString(msg, kGameStrList, kStrCannotBoard);
            DisplayComm((char *)msg, kCommFramesLong, 0, kCommTextSize, &rgbWhite, 0, 0);
        }
    }
}

#define kWrapTrigger 15000.0f
#define kWrapStep    25000.0f

/* far from the centre the player and all near him are moved back: the system has no edge */
// i386 0x00067efa ppc 0x00070490
void WrapPlayerPosition(void)
{
    short i;
    Boolean wrapped;

    wrapped = 0;
    wrapDelta.x = 0.0f;
    wrapDelta.y = 0.0f;
    if (shipData->pos.x > kWrapTrigger) {
        wrapped = 1;
        wrapDelta.x = -kWrapStep;
    } else if (shipData->pos.x < -kWrapTrigger) {
        wrapped = 1;
        wrapDelta.x = kWrapStep;
    }
    if (shipData->pos.y > kWrapTrigger) {
        wrapped = 1;
        wrapDelta.y = -kWrapStep;
    } else if (shipData->pos.y < -kWrapTrigger) {
        wrapped = 1;
        wrapDelta.y = kWrapStep;
    }
    if (!wrapped)
        return;

    for (i = 1; i < kMaxShips; i++)
        WrapObject(&shipData[i].pos);
    for (i = 0; i < kMaxShots; i++)
        WrapObject(&shotData[i].pos);
    for (i = 0; i < kMaxExplods; i++)
        WrapObject(&explodData[i].pos);
    for (i = 0; i < kMaxBoxes; i++)
        WrapObject(&boxData[i].pos);
    for (i = 0; i < kMaxSmoke; i++)
        WrapObject(&smokeData[i].pos);
    for (i = 0; i < kMaxPods; i++)
        WrapObject(&podData[i].pos);

    for (i = 0; i < kMaxBeams; i++) {
        beamData[i].head.h += wrapDelta.x;
        beamData[i].head.v += wrapDelta.y;
        beamData[i].tail.h += wrapDelta.x;
        beamData[i].tail.v += wrapDelta.y;
    }

    /* last: WrapObject measures from the player */
    shipData->pos.x += wrapDelta.x;
    shipData->pos.y += wrapDelta.y;
    lastFramePlayerPos.x += wrapDelta.x;
    lastFramePlayerPos.y += wrapDelta.y;
}

#define kWrapRange 15000

/* moves what is near the player along with him */
// i386 0x00066065 ppc 0x0006e268
void WrapObject(FloatPoint *pos)
{
    long dx;
    long dy;

    dx = pos->x - shipData->pos.x;
    dy = pos->y - shipData->pos.y;
    if (dx < 0)
        dx = -dx;
    if (dy < 0)
        dy = -dy;
    if (dx < kWrapRange && dy < kWrapRange) {
        pos->x += wrapDelta.x;
        pos->y += wrapDelta.y;
    }
}

/* takes all command keys for held down, so that none acts again until it is let go */
// i386 0x00061e6d ppc 0x00069cc8
void SetAllKeyCmdFlags(void)
{
    short i;

    navModeSelectFlag = 1;
    navTargetSelectFlag = 1;
    navDefaultSelectFlag = 1;
    helpKeyFlag = 1;
    cloakFlag = 1;
    fighterCommandFlag = 1;
    weapModeSelectFlag = 1;
    weapTargetSelectFlag = 1;
    weapDefaultSelectFlag = 1;
    playerInfoFlag = 1;
    mapTryFlag = 1;
    jumpTryFlag = 1;
    weapSelectFlag = 1;
    spawnShipFlag = 1;
    weapCloseTargFlag = 1;
    missionInfoFlag = 1;
    commTryFlag = 1;
    mapZoomFlag = 1;
    framerateFlag = 1;
    escortMenuFlag = 1;
    pauseKeyFlag = 1;
    ackCommFlag = 1;
    for (i = 0; i < kEscortTypes + 1; i++)
        escortGroupFlag[i] = 1;
    /* BUG: the second loop means escortCommandFlag, so an escort order key held through a dialog gives its
       order again */
    for (i = 0; i < kEscortOrderKeys; i++)
        escortGroupFlag[i] = 1;
}

/* cmd: kOrder...; true: something changed */
// i386 0x000660d5 ppc 0x0006e2f8
Boolean IssueNewEscortCommand(short escortType, short cmd, Boolean quiet)
{
    Boolean changed;
    Boolean sawVoice;
    short i;
    short govt;
    short voiceClass;
    short spoken;
    short oldOrder;
    Str255 msg;

    changed = 0;
    sawVoice = 0;
    spoken = cmd;
    govt = -2;
    voiceClass = -1;
    for (i = 1; i < kMaxShips; i++) {
        if (shipData[i].active == 0)
            continue;
        if (shipData[i].parentShip != 0)
            continue;
        if (escortType == shipClass[shipData[i].type].escortType || escortType == -1) {
            if (cmd != shipData[i].escortOrder) {
                oldOrder = shipData[i].escortOrder; /* unused */
                shipData[i].escortMayAttack = 1;
                if (shipData[i].aiType != kAITypeFighter) {
                    if (cmd == kOrderRegroup) {
                        if (shipData[i].escortOrder != kOrderFormation) {
                            shipData[i].escortOrder = kOrderFormation;
                            spoken = kOrderFormation;
                            changed = 1;
                            if ((shipClass[shipData[i].type].flags2 & kShipNoFighterVoice) == 0)
                                sawVoice = 1;
                        }
                    } else {
                        shipData[i].escortOrder = cmd;
                        changed = 1;
                        if ((shipClass[shipData[i].type].flags2 & kShipNoFighterVoice) == 0)
                            sawVoice = 1;
                    }
                } else {
                    shipData[i].escortOrder = cmd;
                    changed = 1;
                    if ((shipClass[shipData[i].type].flags2 & kShipNoFighterVoice) == 0)
                        sawVoice = 1;
                }
            }
            if (shipData[i].escortOrder == kOrderAttack && shipData[0].targetShip != -1 &&
                shipData[0].targetShip != shipData[i].targetShip &&
                !AlliedWithPlayer(&shipData[shipData[0].targetShip])) {
                shipData[i].targetShip = shipData[0].targetShip;
                changed = 1;
            }
            if (cmd != kOrderRegroup) {
                if (AIIsFighterReturning(&shipData[i])) {
                    shipData[i].targetShip = -1;
                    shipData[i].targetStellar = -1;
                    if (govt < -1 || Rand(2) == 0) {
                        govt = shipClass[shipData[i].type].inherentGovtB;
                        voiceClass = shipData[i].voiceClass;
                    }
                    changed = 1;
                }
            }
            if (changed &&
                (shipClass[shipData[i].type].flags2 & kShipNoFighterVoice) == 0 &&
                (govt < -1 || Rand(2) == 0)) {
                govt = shipClass[shipData[i].type].inherentGovtB;
                voiceClass = shipData[i].voiceClass;
            }
        }
    }
    if (changed && !quiet) {
        strcpy((char *)msg, "");
        StrcatIndCString((char *)msg, kGameStrList, kStrNewEscortOrders);
        if (escortType == kEscortFighter)
            StrcatIndCString((char *)msg, kGameStrList, kStrOrderFighters);
        else if (escortType == kEscortMediumShip)
            StrcatIndCString((char *)msg, kGameStrList, kStrOrderMediumShips);
        else if (escortType == kEscortWarship)
            StrcatIndCString((char *)msg, kGameStrList, kStrOrderWarships);
        else if (escortType == kEscortFreighter)
            StrcatIndCString((char *)msg, kGameStrList, kStrOrderFreighters);
        else
            StrcatIndCString((char *)msg, kGameStrList, kStrOrderAllShips);
        strcat((char *)msg, " ");
        if (shipData[0].jumpTimer > 0.0f) {
            if (spoken == kOrderRegroup)
                StrcatIndCString((char *)msg, kGameStrList, kStrWillReturnToHangar);
            else if (spoken == kOrderFormation)
                StrcatIndCString((char *)msg, kGameStrList, kStrWillReturnToFormation);
            else if (spoken == kOrderHold)
                StrcatIndCString((char *)msg, kGameStrList, kStrWillHold);
            else if (spoken == kOrderDefend)
                StrcatIndCString((char *)msg, kGameStrList, kStrWillDefend);
            else if (spoken == kOrderAttack)
                StrcatIndCString((char *)msg, kGameStrList, kStrWillAttack);
        } else {
            if (spoken == kOrderRegroup)
                StrcatIndCString((char *)msg, kGameStrList, kStrReturningToHangar);
            else if (spoken == kOrderFormation)
                StrcatIndCString((char *)msg, kGameStrList, kStrReturningToFormation);
            else if (spoken == kOrderHold)
                StrcatIndCString((char *)msg, kGameStrList, kStrHoldingPosition);
            else if (spoken == kOrderDefend)
                StrcatIndCString((char *)msg, kGameStrList, kStrDefending);
            else if (spoken == kOrderAttack) {
                if (shipData[0].targetShip != -1) {
                    if (shipData[shipData[0].targetShip].parentShip == 0)
                        StrcatIndCString((char *)msg, kGameStrList, kStrWillAttack);
                    else
                        StrcatIndCString((char *)msg, kGameStrList, kStrAttackingTarget);
                } else
                    StrcatIndCString((char *)msg, kGameStrList, kStrWillAttack);
            }
        }
        CtoPstr((char *)msg);
        DisplayComm((char *)msg, kCommFramesNotice, 0, kCommTextSize, &rgbWhite, 0, 0);
        PlaySound(beepSnd[kBeepAttention], 1, gSoundVolume, gSoundVolume);
        if (sawVoice) {
            if (govt < -1)
                govt = -1;
            if (spoken == kOrderAttack) {
                if (shipData[0].targetShip == -1)
                    SpeakVoiceMessage(kVoiceAcknowledge, govt, voiceClass);
                else if (shipData[shipData[0].targetShip].parentShip == 0)
                    SpeakVoiceMessage(kVoiceAcknowledge, govt, voiceClass);
                else
                    SpeakVoiceMessage(kVoiceTargeting, govt, voiceClass);
            } else {
                SpeakVoiceMessage(kVoiceAcknowledge, govt, voiceClass);
            }
        }
    }

    return changed;
}
