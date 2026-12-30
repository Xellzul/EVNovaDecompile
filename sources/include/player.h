/* the player's record, standing, pilot file and preferences */
#ifndef PLAYER_H
#define PLAYER_H
#include "AmbrosiaTools.h"
#include "gameconst.h"
#include "gametypes.h"
#include "toolbox.h"
#include "shipobj.h"
#include "pilotfile.h"

struct RankRecord;

/* AI.c */
extern void ScanPlayer(ShipObj *ship);

/* Communications.c */
extern void LoadResponse(short which);
extern void LoadStellarResponse(short which);

/* Escape Velocity.c */
extern void ActivateRank(struct RankRecord *rank);
extern void DeactivateRank(struct RankRecord *rank);
extern void CheckForPiratedCodes(void);

/* Files.c */
extern short SavePilotFile(short stellar);
extern short WritePilotData(short stellar);
extern Boolean OpenPilotFile(char *missingResource);
extern void OpenLastPilotFile(void);
extern short LoadPilotData(const FSRef *ref);
extern void DeletePilotFile(const unsigned char *name);
extern void ActivateCharResource(const unsigned char *name, Boolean applyStats);
extern void DumpPilotLog(void);

/* Player.c */
extern void HandlePlayer(ShipObj *player);
extern void HandlePlayerCommunication(void);
extern void HandlePlayerDockRequest(void);
extern void SetAllKeyCmdFlags(void);

/* Setup.c */
extern void ResetPlayer(Boolean newPilot);
extern void ResetPlayerRecord(Boolean newPilot);

/* SimpleCrypt.c */
extern OSErr DoEncryption(void *buf, unsigned long len, unsigned long key);

/* Util.c */
extern long ShipFreeMass(void);
extern Boolean HasAfterburner(ShipObj *ship);
extern Boolean HasCloak(ShipObj *ship);
extern Boolean HasAreaCloak(ShipObj *ship);
extern Boolean CloakZeroesShields(ShipObj *ship);
extern Boolean ShipDecloaksWhenHit(ShipObj *ship);
extern short CloakShieldUsage(ShipObj *ship);
extern Boolean ShipCloakVisibleOnRadar(ShipObj *ship);
extern Boolean ShipCanSeeCloakedShips(ShipObj *ship, short which);
extern Boolean HasDensityScanner(ShipObj *ship);
extern Boolean HasIFF(ShipObj *ship);
extern short ShipHyperTransitTime(ShipObj *ship);
extern long ShipHyperSafeDist(ShipObj *ship);
extern void SlapWithPenalty(short sys, short govt, short crime,
                            short mission);
extern void RecursivePenaltySlap(short sys, short govt, short type,
                                 double amount);
extern void DrawLegalStatusString(short sys);
extern void DrawCombatRatingString(void);
extern void QuickKeyCheckHandler(void);
extern unsigned char QuickKeyCheck(short scanCode);
extern unsigned char QuickKeyCheckPlusEscorts(short scanCode);
extern short ShipAntiInterference(void);
extern float ShipDeionizationRate(ShipObj *ship);
extern float ShipIonizationFactor(ShipObj *ship);
extern short PlayerEffectiveMurk(void);
extern unsigned char ShipCanTargetUntargetableShips(ShipObj *ship);
extern unsigned char ShipCanTargetCloakedShips(ShipObj *ship);
extern Boolean ShipCanScoop(ShipObj *ship);
extern short ShipJumpsPerJump(ShipObj *ship);
extern Boolean ShipCanExpiditeJumps(ShipObj *ship);
extern void ResetPlayerPrecalcedValues(void);
extern Boolean ShipIsInertialess(ShipObj *ship);
extern float ShipAfterburnerFuelUsage(ShipObj *ship);
extern short ShipResistsGravity(ShipObj *ship);
extern short ShipResistsDeadlyStellars(ShipObj *ship);

/* EVPrefsDialogWrapper.m */
extern void LoadPrefs(Boolean loadMajor);

/* the variables, by the file that defines them */

/* Communications.c */
extern short adviceRandom;
extern short bribeRandom;

/* Files.c */
extern Boolean noSavePilotFiles;
extern Boolean noUpdatePilotData;
extern PilotRec **playerFileHand;
extern PilotRec2 **altPlayerFileHand;
extern PrefsRecord **prefsFileHand;
extern FSRef pilotsFolder;

/* Globals.c */
extern Settings settings;
extern KeyPrefs keyPrefs;
extern Boolean killBoxes;
extern Boolean killExplods;
extern Boolean killAsteroids;
extern Boolean killSmoke;
extern Boolean strictPlay;
extern Boolean weapLawFlag;
extern Boolean smuggleFlag;
extern Boolean fadePending[2];
extern Boolean seenIntroScreen;
extern Boolean playerThreatened;
extern Boolean oldPlayerThreatened;
extern Boolean cheatsActive;
extern unsigned long lastEscortMenuTime;
extern short dockPermission;
extern short dockTarget;
extern FloatPoint playerMaxVel;
extern unsigned char shipName[256];
extern short playerRecord[kMaxSystems];
extern short newKeyPrefs[40];
extern short alertSpritePending;
extern short playerGender;
extern short lastMissionStellar;
extern short antiEscortDelay;
extern short globalPriceFlux[2];
extern short localPriceFlux[2];
extern long playerKills;
extern double gSpeedMult;
extern double userSpeedSetting;
extern Boolean showMMMWarning;
extern float navTargetExpand;
extern float weapTargetExpand;
extern float destructCount;
extern float playerRepairInhibit;
extern Boolean leetMode;
extern Boolean playerIsLanded;
extern Boolean quickKeyCheckResult;
extern short recentActivatedRank;
extern float playerShieldCapacity;
extern float playerShieldRechargeRate;
extern float playerIonizeMax;
extern float playerDeionizeRate;
extern float playerABFuelUsage;
extern short playerHasAfterburner;
extern short playerHasDensityScanner;
extern short playerHasIFF;
extern short playerAntiInterference;
extern short playerCanTargetUntargetableShips;
extern short playerCanTargetCloakedShips;
extern short playerHasInertialDamper;
extern short playerResistsGravity;
extern short playerResistsDeadlyStellars;
extern short playerHasAreaCloak;
extern short playerSabotaged;
extern Boolean playerHasIllegalJunk;
extern Boolean playerHasIllegalOutfits;
extern Boolean playerHasTribbles;
extern Boolean playerHasPerishableJunk;

/* Player.c */
extern Boolean playerTurnedThisFrame;
extern Boolean dontMovePlayerAfterLanding;
extern short newbieFlag;
extern float sabotageCounter;
extern Boolean dockLand;
extern Boolean lastJumpDistOk;
extern Boolean ackCommFlag;
extern Boolean navModeSelectFlag;
extern Boolean navTargetSelectFlag;
extern Boolean navDefaultSelectFlag;
extern Boolean helpKeyFlag;
extern Boolean cloakFlag;
extern Boolean fighterCommandFlag;
extern Boolean weapModeSelectFlag;
extern Boolean weapTargetSelectFlag;
extern Boolean weapDefaultSelectFlag;
extern Boolean playerInfoFlag;
extern Boolean mapTryFlag;
extern Boolean jumpTryFlag;
extern Boolean weapSelectFlag;
extern Boolean spawnShipFlag;
extern Boolean weapCloseTargFlag;
extern Boolean missionInfoFlag;
extern Boolean commTryFlag;
extern Boolean mapZoomFlag;
extern Boolean framerateFlag;
extern Boolean escortMenuFlag;
extern Boolean escortGroupFlag[kEscortTypes + 1];
extern Boolean escortCommandFlag[];
extern short selEscortGroup;
extern short lastEscortCount;

/* Util.c */
extern Boolean systemFlag[kMaxSystems];

#endif
