/* starting, running and stopping a game */
#ifndef GAME_H
#define GAME_H
#include "gametypes.h"
#include "macport.h"
#include "resources.h"
#include "shipobj.h"
#include "gameconst.h"
#include "spriteworld.h"

#ifdef __cplusplus
extern "C" {
#endif

extern Boolean AIHasAfterburner(ShipObj *ship);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
extern void AbortMission(int slot, Boolean evalBits);
#elif NOVA_VER > 10000
extern void AbortMission(short slot, Boolean evalBits);
#else
extern void AbortMission(short slot);
#endif
void ActivateCron(short index);
extern void AutoAbortMission(short slot);
extern void Bye(void);
extern SW_FUNC void ClearParticles(Boolean on);
#if NOVA_VER <= 10010 /* the 1.1.1 Setup.c calls it undeclared (implicit int) */
extern OSErr Construct8BitAlphaTable(void);
#endif
#if !TARGET_OS_MAC && NOVA_VER <= 10006
extern void TableCos(int angle);
#else
extern void TableCos(short angle);
#endif
#pragma cplusplus on
EXTERN_CPP_BEGIN
extern short commCount;
extern uint32_t floatingMapStartTime;
extern short oldVolume;
extern SpriteRec *masterStellarSprite[kMasterStellarSprites];
extern SpriteRec *masterShotSprite[kMaxWeapTypes];
EXTERN_CPP_END
#pragma cplusplus reset
extern void CreateExplosion(FloatPoint pt, short type, short size, Boolean sound);
extern void SpawnExplod(FloatPoint pos, short owner, short type, short delay);
#pragma cplusplus on
EXTERN_CPP_BEGIN
extern Handle stringHandle;
EXTERN_CPP_END
#pragma cplusplus reset
extern short ConvertSpriteToRLE(SpriteRec *set);
#pragma cplusplus on
EXTERN_CPP_BEGIN
extern SpriteRec *masterNavTargetSprite;
extern SpriteRec *masterWeapTargetSprite;
extern short salvageAmmoType;
extern SpriteRec *masterStarSprite;
extern SpriteRec *menuRolloverSprite;
extern SpriteRec *masterAsteroidSprite[kMaxRoidTypes];
extern SpriteRec *menuButtonSprite[kMainButtons];
extern SpriteRec *alertSprite;
extern SpriteRec *cursorSprite;
extern SpriteRec *doubleTimeSprite;
extern SoundRef redAlertSnd;
extern SoundRef explodSnd[];
extern SoundRef klaxxonSnd;
extern SoundRef clickSnd;
extern short lastShipAIDispatched;
extern short gameIsHackedIndex;
#if NOVA_VER <= 10001
extern Boolean gameIsHacked;
#endif
EXTERN_CPP_END
#pragma cplusplus reset
extern unsigned int DeleteAFile(const char *path);
extern void DisplayComm(char *msg, short count, short font, short size,
                        RGBColor *color, unsigned char italic, unsigned char noBlit);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
extern void DisplayCommCString(const char *msg, short count, short font, short size,
                               RGBColor *color, unsigned char italic, unsigned char noBlit);
#endif
extern void Dispose8BitAlphaTable(void);
extern void DoNewPilot(void);
extern void DoShipCloak(ShipObj *ship);
extern void DoStellarTimePassage(void);
#if TARGET_OS_MAC
extern Boolean DoesPilotExist(ConstStr255Param name);
#else
extern Boolean DoesPilotExist(const char *path);
#endif
extern SW_FUNC void DrawParticlesOffscreen(SpriteWorldPtr spriteWorldP);
extern void EnterGameFromMainScreen(void);
extern short EscapeShipWeapType(ShipObj *ship);
extern Boolean EvalMissionBitTestString(char *expr);
extern void EvalMissionBitSetString(char *expr);
extern short SelectNearestAnyStellar(ShipObj *ship, short exclude);
extern Boolean RecentlyVisitedStellarInSystem(ShipObj *ship, short sys);
extern Boolean SufficentTargetedDamage(ShipObj *ship);
extern void MakeEscortsHyperWithParent(ShipObj *ship);
extern void HandleLocalPriceFlux(void);
extern SW_FUNC void PointDefenseCollisionHandler(SpriteRec *shotSpr, SpriteRec *otherSpr,
                         Rect *sectRect);
extern SW_FUNC void ShipCollisionHandler(SpriteRec *shipSpr, SpriteRec *otherSpr, Rect *sectRect);
extern SW_FUNC void AsteroidCollisionHandler(SpriteRec *roidSpr, SpriteRec *otherSpr, Rect *sectRect);
extern SW_FUNC void BeamDrawCallback(SpriteWorldPtr world);
extern SW_FUNC void BeamDrawOffscreenCallback(SpriteWorldPtr world);
extern SW_FUNC void PostDrawCallback(SpriteWorldPtr world);
extern SW_FUNC void PostEraseCallback(SpriteWorldPtr world);
extern short SelectMissionCargoType(short choice);
extern short SelectMissionCargoQty(short choice);
extern void ResetMissionOfferVenue(void);
#if TARGET_OS_MAC || NOVA_VER > 10006
extern void Trim(short *pos);
#endif
extern Boolean HasAutoEject(ShipObj *ship);
extern Boolean DupKeyCheck(short value, short skip);
extern void CheckSpeechMgr(void);
extern Boolean PlayerHasAnyCargo(void);
extern void AddToPlayerKills(int32_t amount);
#if !TARGET_OS_MAC && NOVA_VER <= 10006 /* that port has none */
#define FrameDefaultButton(dlg, itemNo) ((void)0)
#else
extern void FrameDefaultButton(DialogPtr dlg, short itemNo);
#endif
extern SW_FUNC void SWExitSpriteWorld(void);
extern void RestoreControlStrip(void);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
extern void HideControlStrip(void);
#endif
#if NOVA_VER <= 10010 /* the 1.1.1 Setup.c calls it undeclared (implicit int) */
extern SW_FUNC OSErr InitParticles(int32_t maxNumParticles, int32_t gravity);
#endif
extern void DisposeParticles(void);
extern void DoAboutBox(void);
extern void InitMainScreen(void);
extern void SetupGameMenus(void);
extern void ShowTheMenuBar(void);
extern void InitAEVTHandlers(void);
extern void CreateMapTriggerRgn(void);
extern void RedrawNebulaeOffscreen(void);
extern void DisposeIntroProgressBar(void);
extern void *ReggieVersionCheck(void *ref, const char *name);
extern short ScanForKeys(void);
extern Boolean GovtSharedClass(short a, short b);
extern void HandleAlertSprite(void);
extern void HandleDoubleTimeSprite(void);
extern void HandleGlobalPriceFlux(void);
extern void HandleMouse(void);
extern void HandleTimeAdjustment(void);
extern void HideTheMenuBar(void);
extern void IncrementGameTime(void);
extern void InitArrays(void);
extern void InitEVNova(void);
extern void InitMemory(void);
extern void InitMissions(void);
extern void InitObjects(void);
extern void InitSprites(void);
extern void KillVoiceSound(void);
extern void MainScreenIdle(void);
extern void MissionHandlePlayerEnteredNewSystem(void);
extern unsigned int MouseInit(void);
extern void MyProfileDump(const char *path);
/* the profiler's slots, depths and counters: ints in 1.0.6's port */
#if !TARGET_OS_MAC && NOVA_VER <= 10006
typedef int ProfileInt;
#else
typedef short ProfileInt;
#endif
extern void MyProfileEnter(ProfileInt slot);
extern void MyProfileExit(ProfileInt slot);
extern void MyProfileInit(void);
void MyProfileReset(void);
extern void MyProfileSetName(ProfileInt slot, const char *slotName);
extern Boolean OfferMissionFromPort(short loc);
extern void PlayGame(void);
extern Boolean PlayerCanUseAmmoType(short weapIndex);
extern Boolean PlayerHasJettisonableCargo(void);
extern void RefreshWindowBuffer(void);
extern void ReportSpriteLoadError(short message, short resID, short err);
extern void ResetGameData(void);
extern short SelectDudeFieldFromSystem(SystRecord *syst);
extern void AdjustWarpSoundSpeed(double rate);
extern void SetupSpriteWorld(void);
extern void SetupWind(void);
extern short ShipTotalHolds(void);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
extern void TableSin(int angle);
#else
extern void TableSin(short angle);
#endif
extern short SpawnPerson(short sys, Boolean noDisabled, short person);
extern void SpeakVoiceMessage(short msg, short govt, short parity);
extern void SpeedLimit(FloatPoint *p, float mag);
extern Boolean SuitableMissileType(short weap, ShipObj *target);
extern Boolean SystemVisible(short sys);
void TerminateCron(short index);
extern short TotalCargo(ShipObj *ship);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
extern short TrackMainScreenButtons(int h, int v);
#else
extern short TrackMainScreenButtons(Point mouse);
#endif
extern void UpdateAllPortDialogs(); /* unprototyped: 1.1.1's DoShipyardDialog passes it the port dialog */
extern short WeaponBurstInterval(short weap, short count);
extern Boolean WeaponDisableOnly(short weap);
#pragma cplusplus on
EXTERN_CPP_BEGIN
extern unsigned char absquatulateStr[];
extern SpriteLayerRec *asteroidLayer;
extern SpriteLayerRec *boxLayer;
extern float tableCos[kFullCircle];
extern short cursorAlpha;
extern short cursorHidden;
extern SpriteLayerRec *disabledShipLayer;
extern Boolean doubleTime;
extern SpriteLayerRec *escortLayer;
extern short escortMenuOnscreen;
extern SpriteLayerRec *explodLayer;
extern short firstShipAltIndex;
extern short firstShipGlowIndex;
extern short firstShipLightIndex;
#if !TARGET_OS_MAC && NOVA_VER <= 10006 && NOVA_REV == 0
typedef long long LicenseCode;
#else
typedef unsigned long long LicenseCode;
#endif
extern LicenseCode fakeLicenseCode;
/* odd = 1 if the code has an odd number of bits set */
#define CODE_PARITY(odd, licenseCode) \
    do { \
        LicenseCode code; \
        uint32_t bits; \
        int32_t parity; \
\
        code = licenseCode; \
        bits = code; \
        parity = 0; \
        bits ^= code >> 32; \
        while (bits) { \
            bits &= bits - 1; \
            parity = 1 - parity; \
        } \
        odd = parity; \
    } while (0)
extern short firstShipShieldIndex;
extern short firstShipWeapIndex;
extern Boolean forceRandom;
extern short fpsCounter;
extern short frameCounter;
extern Ptr fullScreenRestore;
extern SoundRef escapePodSnd;
extern SoundRef cloakSnd[2];
extern Boolean redrawEscortMenu;
extern char reggieVersion[];
extern SoundRef warpUpSnd[2];
extern short playerEffectiveMurk;
extern Boolean warpSoundDone;
extern Boolean gPause;
extern short pluginCount;
extern Boolean majorPrefsChange;
extern Boolean reggieSuccess;
extern Boolean didSpeak;
extern Boolean doMainScreenAnim;
extern Rect standardPicRect;
extern Boolean gameFrozen;
extern short gameIsRegisteredIndex;
#if NOVA_VER <= 10001
extern Boolean gameIsRegistered;
#endif
#if !TARGET_OS_MAC && NOVA_VER <= 10006 /* spelled like this in 1.0.6.x, by its link order */
#define gameTime GameTime
#define progressDefRect progressDefrect
#endif
extern GameDate gameTime;
extern CIconHandle greenMapArrow;
extern Boolean ignoreKeys;
extern Boolean keyPressedThisFrame;
extern uint32_t lastEventLoopTime;
#if !TARGET_OS_MAC && NOVA_VER <= 10006
extern uint32_t lastFrameMicroseconds;
#else
extern UnsignedWide lastFrameMicroseconds;
#endif
extern FloatPoint lastFramePlayerPos;
extern uint32_t lastKeypressTime;
extern uint32_t lastLoMemWarningTime;
extern uint32_t lastMouseMoveTime;
extern Point lastMousePos;
extern short lastPortMissionLoc;
extern uint32_t lastSmokeUpdateTime;
extern Boolean mBarHidden;
extern Rect mainWindRect;
extern short menuFontID;
extern RGBColor menuTextColor[2];
extern SoundRef missionSnd;
extern short missionSoundID;
extern Str255 newPilotPopupChoice[2];
extern Str255 newPlayerName[2];
extern Boolean pauseKeyFlag;
#if !TARGET_OS_MAC && NOVA_VER <= 10006
extern IntRect progressDefRect;
#else
extern Rect progressDefRect;
#endif
extern CIconHandle redMapArrow;
extern SpriteLayerRec *shipLayer;
extern Boolean showFPS;
extern float tableSin[kFullCircle];
extern SpriteLayerRec *smokeLayer;
extern Rect spriteClipRect;
extern SpriteLayerRec *starLayer;
extern SpriteLayerRec *stellarLayer;
extern Boolean suppressMissionOffer[];
extern SpriteLayerRec *targetLayer;
extern float trigResult; /* what TableSin, TableCos and TableTan return */
extern SoundRef voiceSnd;
extern SoundRef warpOutSnd;

extern Movie introMusicMovie;

extern unsigned char lastPlayerName[256];
EXTERN_CPP_END
#pragma cplusplus reset

extern void IterateInGameEventLoop(short tickCount);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
extern int CalcInterceptAngle(FloatPoint *from, FloatPoint *to);
#else
extern short CalcInterceptAngle(FloatPoint *from, FloatPoint *to);
#endif
extern short AngularDifference(short a, short b);
extern Boolean AIPerformsComplexManeuvers(ShipObj *ship);
extern void AIFireTurret(ShipObj *ship);
extern void SetMissionDeadline(DateTimeRec *out, short days);
extern void SwitchedIn(EventRecord *ev);
extern void SwitchedOut(EventRecord *ev);
extern void WarpUpCallback(int32_t which, int32_t a, Ptr b);
extern void SpeakIt(char *msg, short flag);
extern Boolean CanBuyGoods(short item);
extern Boolean CanSellGoods(short item);
extern void PropagateMissionBitEffects(void);
extern void OnTheFlyWhiteFade(short pct);
extern void ExploreNebulaeFromSystem(short sys);
#pragma cplusplus on
#if TARGET_OS_MAC
extern EventRecord gEvent;
extern void MainScreenMouse(EventRecord *event);
extern void DoMenuClick(int32_t menuChoice);
extern void MainScreenActivate(Boolean activate);
extern void AdjustMenus(void);
extern void MainScreenClose(void);
extern void MainScreenClobber(void);
extern void CERunPrefsDialog(void);
#if NOVA_VER > 10010
extern int EVPlatformInit(void);
extern void RunPrefsDialog(void);
extern void InitCocoa(void);
#endif
extern void GetWindowDragBounds(Rect *bounds, Point where);
extern void ForceWindowOnscreen(void);
extern void FlushKeys(void);
extern void CancelMusicThread(void);
extern void PreflightMemoryUsage(int32_t *base, int32_t *engineGlow, int32_t *runningLights,
                                 int32_t *weaponGlow);
extern int32_t PreflightMemoryUsageTotal(void);
extern OSStatus MoreAECreateAppleEventSelfTarget(AEEventClass eventClass, AEEventID eventID,
                                                 AppleEvent *event);
#endif
EXTERN_CPP_BEGIN
extern short introTextID;
extern short introPictID[kIntroSlides];
extern short introPictDelay[kIntroSlides];
extern short menuTextSize;
extern uint32_t lastCursorAnimTime;
extern uint32_t lastFrameTime;
EXTERN_CPP_END
#pragma cplusplus reset
extern short TotalFleetHolds(void);
extern void DeleteAllComputerShips(Boolean force, Boolean keepPlayer);
#pragma cplusplus on
EXTERN_CPP_BEGIN
extern SoundRef beepSnd[kBeepSounds];

extern SpriteRec *stellarSprite[kStellarSprites];
EXTERN_CPP_END
#pragma cplusplus reset

#ifdef __cplusplus
}
#endif

#endif
