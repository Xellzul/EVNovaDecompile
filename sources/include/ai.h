/* what an AI ship decides to do: targets, threats, escorts, orders */
#ifndef AI_H
#define AI_H
#include "gametypes.h"
#include "burgertypes.h"
#include "resources.h"
#include "shipobj.h"

/* ai.c */
extern void AIDispatch(ShipObj *ship, unsigned char noBrains);
extern void AISetup(ShipObj *ship);
extern void WimpyTraderAI(ShipObj *ship);
extern void MinerAI(ShipObj *ship);
extern void BraveTraderAI(ShipObj *ship);
extern void WarshipAI(ShipObj *ship);
extern void PirateWarshipAI(ShipObj *ship);
extern void InterceptorAI(ShipObj *ship);
extern void EscortAI(ShipObj *ship);
extern void DefenseShipAI(ShipObj *ship);
extern void DeathStarAI(ShipObj *ship);
extern void HighLevelAIHandler(ShipObj *ship);
extern void LowLevelAIHandler(ShipObj *ship);
extern short SelectRandomStellarDest(ShipObj *ship, unsigned char allowUninhabited,
                                     Boolean plainOnly);
extern void AIFireMissile(ShipObj *me);
extern void AIFireGun(ShipObj *ship, Boolean allowHoming);
extern void AIFireGunUntargeted(ShipObj *ship);
extern void AIFirePlanetGun(ShipObj *ship);
extern void AILaunchFighter(ShipObj *ship);
extern void SelectWarshipTarget(ShipObj *ship);
extern unsigned char IsThreatToPlayer(ShipObj *ship);
extern Boolean ExtendedIsThreatToPlayer(ShipObj *ship);
extern Boolean ExtendedIsThreatToShip(ShipObj *self, ShipObj *other);
extern Boolean IsShipThreatened(ShipObj *ship);
extern Boolean IsRefuellingPlayer(ShipObj *ship);
extern Boolean IsRepairingPlayer(ShipObj *ship);
extern Boolean AIDoesShipLikePlayer(ShipObj *ship);
extern unsigned char IsPlayerThreatened(void);
extern Boolean IsPlayerThreatenedByMyEnemy(ShipObj *ship);
extern Boolean IsShipThreatenedByMyEnemy(ShipObj *ship,
                                      ShipObj *me);
extern Boolean IsShipMyEnemy(ShipObj *ship, ShipObj *other);
extern Boolean IsShipFightingMe(ShipObj *ship, ShipObj *other);
extern void DoGoodSamaritan(ShipObj *victim, ShipObj *attacker);
extern void AIMakeShipLeave(ShipObj *ship);
extern void AIMakeShipJumpWithParent(ShipObj *ship);
extern void AIMakeShipAttackPlayer(ShipObj *ship);
extern void AIFightThreatToPlayer(ShipObj *ship);
extern void AIFightThreatToParent(ShipObj *ship);
extern void AIFightEnemyThreatToPlayer(ShipObj *ship);
extern void AIMakeShipRefuelPlayer(ShipObj *ship);
extern void AIMakeShipRepairPlayer(ShipObj *ship);
extern Boolean AIIsFighterReturning(ShipObj *ship);
extern void AIMakeEscortFlyInForm(ShipObj *ship);
extern void AIMakeShipStopJumping(ShipObj *ship);
extern void AIMakeShipJumpIn(ShipObj *ship);
extern Boolean AIIsShipJumping(ShipObj *ship);
extern Boolean AIIsShipJumpingIn(ShipObj *ship);
extern Boolean IsShipInCloseForm(ShipObj *ship);
extern Boolean IsShipAttacking(ShipObj *ship);
extern Boolean AIEvalHopelessChase(ShipObj *ship);
extern Boolean AIIsShipBusy(ShipObj *ship);
extern Boolean AIIsShipLeaving(ShipObj *ship);
extern void AICallForHelp(ShipObj *ship);
extern void AIEscortFireUnprovoked(ShipObj *ship);
extern Boolean AIIsShipAttemptingDisable(ShipObj *ship);
extern void AIMakeShipStopRefuelling(ShipObj *ship);
extern Boolean AIInGunRange(ShipObj *me, ShipObj *target,
                         short weapType);
extern short AIShipFriendStrength(ShipObj *ship);
extern Boolean AIDoSwarming(ShipObj *ship);
extern Boolean AIVerifySwarmLeader(ShipObj *ship);
extern short AIFindSwarmLeader(ShipObj *ship);
extern void AIHandleCloaking(ShipObj *ship);
extern short FindNearestThreatToParent(ShipObj *me, short range);
extern int32_t IsShipANearbyThreatToParent(ShipObj *ship, ShipObj *me,
                                        short range);
extern void AIFindShipToPlunder(ShipObj *ship);
extern Boolean AIShipIsPlunderingShip(ShipObj *ship, ShipObj *other);
extern Boolean AIShipIsDocking(ShipObj *ship);
extern void AIPlunderShipContents(ShipObj *me, ShipObj *target);
extern Boolean AICallForReinforcements(ShipObj *ship, Boolean force);
extern void AIForceBurstReload(ShipObj *ship);
extern short AIShipIsOutOfAmmo(ShipObj *ship);
extern void AICalcFormationPositions(ShipObj *ship, Boolean recalc);
extern void AICalcShipFormPos(ShipObj *escort, ShipObj *leader, short escortIndex,
                          short escortCount, short spacing);
extern void AIMaintainFormation(ShipObj *ship, Boolean snap);
extern Boolean AIShipIsScooping(ShipObj *ship);
extern void FireAIShipWeapon(ShipObj *ship);
extern void AIIssueEscortOrders(ShipObj *ship);
extern void AICheckParentExists(ShipObj *ship);
extern Boolean AIShipIsEnteringHypergate(ShipObj *ship);
extern Boolean AIShipIsEmergingFromHypergate(ShipObj *ship);
extern void AIMakeShipEmergeFromHyperGate(ShipObj *ship, short stellar);
extern Boolean AIShipIsShipGoingToStellar(ShipObj *ship, short stellar);
extern Boolean AIShipIsDockedWithShip(ShipObj *ship, ShipObj *other);
extern Boolean AIShipHasFuelForJump(ShipObj *ship);
extern Boolean AIHasDestroyingWeapons(ShipObj *ship);
extern void AIShipCapturedByPlayer(ShipObj *ship);
extern void AIShipBoardedByPlayer(ShipObj *ship);
extern Boolean AIShipIsAttackingAsteroid(ShipObj *ship);
extern Boolean AIShipIsPlundering(ShipObj *ship);
extern void AIAddFighterToParent(ShipObj *fighter);
extern Boolean AIIsShipDoingCountWait(ShipObj *ship);

/* engineutils.c */
extern short FindNearestShipToPlayer(void);
extern unsigned char IsThreatToStellar(ShipObj *ship, SpobRecord *spob);
extern unsigned char CanHireEscorts(void);
extern short SelectFleetFromSystem(SystRecord *syst);
extern short FindNearestValidShotTarget(ShotObj *shot);

/* gameloop.c */
extern void HandleNavTargetSprites(void);
extern void HandleWeapTargetSprites(void);

/* handleplayer.c */
extern void HandlePlayerDockApproach(void);
extern void HandlePlayerBoardAttempt(void);
extern Boolean IssueNewEscortCommand(short escortType, short cmd, Boolean quiet);

/* initevnova.c */
extern void RespawnEscort(ShipObj *ship, unsigned char full);
extern void DoEscortLand(void);
extern void DoEscortPayment(short days);
extern void SpawnBountyHunter(void);

/* nexttarget.c */
extern short FindNextShipInSystem(short cur, short system);

/* prevtarget.c */
extern short FindPrevShipInSystem(short cur, short system);

/* the variables, by the file that defines them */

/* ai.c */
extern Boolean scanActive;
extern short aiComplexity;

/* handleplayer.c */
extern Boolean dockTryFlag;
extern Boolean boardTryFlag;

/* initevnova.c */
extern SoundRef hardDockSnd;
extern char creditCString[32];
extern Boolean miningShipsActive;
extern Boolean miningBoxesActive;
extern float hyperGamma;

#endif
