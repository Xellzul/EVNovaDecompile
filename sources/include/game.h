/* starting, running and stopping a game */
#ifndef GAME_H
#define GAME_H
#include "AmbrosiaTools.h"
#include "gametypes.h"
#include "toolbox.h"
#include "resources.h"
#include "shipobj.h"
#include "gameconst.h"
#include "spriteworld.h"

/* the sprites' resources, 'rlë8' and 'rlëD' */
#define kRLE8ResType 0x726c9138UL
#define kRLEDResType 0x726c9144UL

typedef unsigned long long LicenseCode;
/* odd = 1 if the code has an odd number of bits set */
#define CODE_PARITY(odd, licenseCode) \
    do { \
        LicenseCode code; \
        unsigned long bits; \
        long parity; \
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

/* AI.c */
extern short SelectNearestAnyStellar(ShipObj *ship, short exclude);
extern Boolean RecentlyVisitedStellarInSystem(ShipObj *ship, short sys);
extern void AIFireTurret(ShipObj *ship);

/* BlitPixieRLETranslucent.c */
extern void Dispose8BitAlphaTable(void);

/* Communications.c */
extern void DisplayComm(char *msg, short count, short font, short size,
                        RGBColor *color, unsigned char italic, unsigned char noBlit);

/* EVEventLoop.c */
extern OSStatus MoreAECreateAppleEventSelfTarget(AEEventClass eventClass, AEEventID eventID,
                                                 AppleEvent *event);
extern void CERunPrefsDialog(void);

/* Escape Velocity.c */
extern int EVPlatformInit(void);
extern void InitEVNova(void);
extern void PlayGame(void);
extern void DeleteAllComputerShips(Boolean force, Boolean keepPlayer);
extern void CreateExplosion(FloatPoint pt, short type, short size, Boolean sound);
extern void SpawnExplod(FloatPoint pos, short owner, short type, short delay);
extern Boolean SufficentTargetedDamage(ShipObj *ship);
extern void MakeEscortsHyperWithParent(ShipObj *ship);
extern void DoStellarTimePassage(void);
extern short SpawnPerson(short sys, Boolean noDisabled, short person);
extern void SpeakVoiceMessage(short msg, short govt, short parity);

/* Files.c */
extern void SelectNovaSupport(void);
extern void InitDataFiles(void);
extern void OpenDataFiles(void);
extern void MakeAlias(const FSRef *target);
extern Boolean DoesPilotExist(ConstStr255Param name);
extern pascal Boolean ColorSearchProc(RGBColor *rgb, long *position);

/* Handlers.c */
extern void HandleDoubleTimeSprite(void);
extern void HandleAlertSprite(void);
extern void KillVoiceSound(void);
extern void WarpUpCallback(long which, long a, Ptr b);
extern void HandleGlobalPriceFlux(void);
extern void HandleLocalPriceFlux(void);
extern void HandleTimeAdjustment(void);
extern void AsteroidCollisionHandler(SpriteRec *roidSpr, SpriteRec *otherSpr, Rect *sectRect);
extern void ShipCollisionHandler(SpriteRec *shipSpr, SpriteRec *otherSpr, Rect *sectRect);
extern void PointDefenseCollisionHandler(SpriteRec *shotSpr, SpriteRec *otherSpr,
                         Rect *sectRect);
extern void BeamDrawCallback(SpriteWorldPtr world);
extern void BeamDrawOffscreenCallback(SpriteWorldPtr world);
extern void HandleMouse(void);
void ActivateCron(short index);
void TerminateCron(short index);
extern void PostDrawCallback(SpriteWorldPtr world);
extern void PostEraseCallback(SpriteWorldPtr world);

/* Interface.c */
extern void UpdateAllPortDialogs(); /* empty parentheses: DoShipyardDialog passes it the port dialog */
extern void IterateInGameEventLoop(short tickCount);
extern void SwitchedIn(EventRecord *ev);
extern void SwitchedOut(EventRecord *ev);
extern void RefreshWindowBuffer(void);
extern void FrameDefaultButton(DialogPtr dlg, short itemNo);
extern void HideTheMenuBar(void);
extern void ShowTheMenuBar(void);
extern void InitAEVTHandlers(void);
extern void GetWindowDragBounds(Rect *bounds, Point where);
extern void ForceWindowOnscreen(void);

/* Intro.c */
extern void DisposeIntroProgressBar(void);
extern void CancelMusicThread(void);

/* Main Screen.c */
extern void DoAboutBox(void);
extern short TrackMainScreenButtons(Point mouse);
extern void InitMainScreen(void);
extern void MainScreenMouse(EventRecord *event);
extern void MainScreenActivate(Boolean activate);
extern void MainScreenIdle(void);
extern void MainScreenClose(void);
extern void MainScreenClobber(void);
extern void DoMenuClick(long menuChoice);
extern void EnterGameFromMainScreen(void);
extern void DoNewPilot(void);
extern void AdjustMenus(void);

/* Map.c */
extern void CreateMapTriggerRgn(void);
extern void RedrawNebulaeOffscreen(void);

/* MathUtil.c */
extern short CalcInterceptAngle(FloatPoint *from, FloatPoint *to);
extern void SpeedLimit(FloatPoint *p, float mag);

/* Missions.c */
extern void InitMissions(void);
extern short SelectMissionCargoType(short choice);
extern short SelectMissionCargoQty(short choice);
extern void SetMissionDeadline(DateTimeRec *out, short days);
extern void AbortMission(short slot, Boolean evalBits);
extern void AutoAbortMission(short slot);
extern Boolean SystemVisible(short sys);
extern Boolean EvalMissionBitTestString(char *expr);
extern void EvalMissionBitSetString(char *expr);
extern void PropagateMissionBitEffects(void);
extern void ResetMissionOfferVenue(void);
extern Boolean OfferMissionFromPort(short loc);
extern void MissionHandlePlayerEnteredNewSystem(void);

/* MyProfile.c */
extern void MyProfileInit(void);
void MyProfileReset(void);
extern void MyProfileSetName(short slot, const char *slotName);
extern void MyProfileEnter(short slot);
extern void MyProfileExit(short slot);
extern void MyProfileDump(const char *path);

/* Parser.c */
extern void Trim(short *pos);

/* ResourceTypes.c */
extern short EVOpenResourceFile(const FSRef *ref, SInt8 permission);
extern OSStatus EVInstallEndianFlippers(void);
extern OSStatus FlipNpil(short resID, void *data, long size, Boolean toDisk);

/* SWGameUtils.c */
extern void RestoreControlStrip(void);

/* SWParticles.c */
extern void DisposeParticles(void);
extern void ClearParticles(Boolean on);
extern void DrawParticlesOffscreen(SpriteWorldPtr spriteWorldP);

/* Setup.c */
extern void SetupToolbox(void);
extern void SetupSpriteWorld(void);
extern void SetupWind(void);
extern void InitArrays(void);
extern void Bye(void);
extern void InitSprites(void);
extern void InitObjects(void);
extern void CheckSystem(void);
extern void ResetGameData(void);
extern short ConvertSpriteToRLE(SpriteRec *set);
extern void ReportSpriteLoadError(short message, short resID, short err);
extern void FatalStartupError(short index);
extern long PreflightMemoryUsageTotal(void);
extern void PreflightMemoryUsage(long *base, long *engineGlow, long *runningLights,
                                 long *weaponGlow);

/* SpriteWorld.c */
extern void SWExitSpriteWorld(void);

/* TrigTable.c */
extern void TableSin(short angle);
extern void TableCos(short angle);

/* Util.c */
extern Boolean SuitableMissileType(short weap, ShipObj *target);
extern short EscapeShipWeapType(ShipObj *ship);
extern Boolean HasAutoEject(ShipObj *ship);
extern Boolean CanBuyGoods(short item);
extern Boolean CanSellGoods(short item);
extern Boolean DupKeyCheck(short value, short skip);
extern void IncrementDate(DateTimeRec *date, Boolean unused);
extern void IncrementGameTime(void);
extern void ExploreNebulaeFromSystem(short sys);
extern void FadeWhiteIn(void);
extern void FadeWhiteOut(void);
extern void OnTheFlyWhiteFade(short pct);
/* starting up, the data files, the screen */
extern void InitCluts(void);
extern void DoShipCloak(ShipObj *ship);
extern Boolean PlayerCanUseAmmoType(short weapIndex);
extern void CheckSpeechMgr(void);
extern void SpeakIt(char *msg, short flag);
extern short TotalFleetHolds(void);
extern void FlushKeys(void);
extern short ScanForKeys(void);
extern short TotalCargo(ShipObj *ship);
extern Boolean PlayerHasAnyCargo(void);
extern short ShipTotalHolds(void);
extern void AdjustWarpSoundSpeed(double rate);
extern short AngularDifference(short a, short b);
extern Boolean AIHasAfterburner(ShipObj *ship);
extern Boolean AIPerformsComplexManeuvers(ShipObj *ship);
extern short SelectDudeFieldFromSystem(SystRecord *syst);
extern Boolean GovtSharedClass(short a, short b);
extern Boolean WeaponDisableOnly(short weap);
extern void BusyIdle(void);
extern Boolean PlayerHasJettisonableCargo(void);
extern void AddToPlayerKills(long amount);
extern short WeaponBurstInterval(short weap, short count);

/* EVPrefsDialogWrapper.m */
extern void SaveMapBordersState(void);
extern void RunPrefsDialog(void);
extern void InitCocoa(void);

/* the variables, by the file that defines them */

/* Communications.c */
extern short salvageAmmoType;

/* Escape Velocity.c */
extern short oldVolume;
extern short pluginCount;
extern unsigned long lastSmokeUpdateTime;
extern unsigned long lastKeypressTime;
extern unsigned long lastEventLoopTime;

/* Files.c */
extern FSRef pluginsFolder;
extern FSRef novaFilesFolder;
extern FSRef *novaSupportFolder;                 /* the user's own folder of plug-ins and pilots */

/* Globals.c */
extern SoundRef warpUpSnd[2];
extern SoundRef warpOutSnd;
extern SoundRef redAlertSnd;
extern SoundRef beepSnd[kBeepSounds];
extern SoundRef explodSnd[];
extern SoundRef klaxxonSnd;
extern SoundRef escapePodSnd;
extern SoundRef cloakSnd[2];
extern SoundRef voiceSnd;
extern SoundRef clickSnd;
extern SoundRef missionSnd;
extern SpriteRec *doubleTimeSprite;
extern SpriteRec *alertSprite;
extern SpriteRec *cursorSprite;
extern SpriteRec *masterStarSprite;
extern SpriteRec *masterStellarSprite[kMasterStellarSprites];
extern SpriteRec *masterShotSprite[kMaxWeapTypes];
extern SpriteRec *masterAsteroidSprite[kMaxRoidTypes];
extern SpriteRec *menuRolloverSprite;
extern SpriteRec *stellarSprite[kStellarSprites];
extern SpriteRec *menuButtonSprite[kMainButtons];
extern SpriteRec *masterWeapTargetSprite;
extern SpriteRec *masterNavTargetSprite;
extern SpriteLayerRec *shipLayer;
extern SpriteLayerRec *stellarLayer;
extern SpriteLayerRec *explodLayer;
extern SpriteLayerRec *targetLayer;
extern SpriteLayerRec *asteroidLayer;
extern SpriteLayerRec *smokeLayer;
extern SpriteLayerRec *disabledShipLayer;
extern SpriteLayerRec *boxLayer;
extern SpriteLayerRec *starLayer;
extern SpriteLayerRec *escortLayer;
extern Boolean gameLoaded;
extern Boolean gameInProgress;
extern Boolean mBarHidden;
extern Boolean doubleTime;
extern Boolean gPause;
extern Boolean gameFrozen;
extern Boolean ignoreKeys;
extern unsigned long floatingMapStartTime;
extern unsigned long lastMouseMoveTime;
extern unsigned long lastFrameTime;
extern long startupMemoryFree;
extern unsigned long lastLoMemWarningTime;
extern unsigned long lastCursorAnimTime;
extern short frameCounter;
extern short lastShipAIDispatched;
extern short cursorHidden;
extern short oldDepth;
extern short commCount;
extern FloatPoint lastFramePlayerPos;
extern unsigned char lastPlayerName[256];
extern Rect spriteClipRect;
extern short missionSoundID;
extern DateTimeRec gameTime;
extern Boolean inBackground;
extern Boolean showFPS;
extern Boolean keyPressedThisFrame;
extern Boolean redrawEscortMenu;
extern Point lastMousePos;
extern short escortMenuOnscreen;
extern short fpsCounter;
extern short cursorAlpha;
extern unsigned char absquatulateStr[];
extern UnsignedWide lastFrameMicroseconds;
extern RGBColor menuTextColor[2];
extern short menuFontID;
extern short menuTextSize;
extern short playerEffectiveMurk;
extern LicenseCode fakeLicenseCode;
extern short gameIsRegisteredIndex;
extern short gameIsHackedIndex;
extern short startupDepth;

/* Interface.c */
extern Boolean onPlanet;

/* Intro.c */
extern Rect progressDefRect;
extern Movie introMusicMovie;

/* Main Screen.c */
extern short introTextID;
extern short introPictID[kIntroSlides];
extern short introPictDelay[kIntroSlides];
extern Rect standardPicRect;
extern Boolean didSpeak;
extern Boolean doMainScreenAnim;
extern Boolean creatingPilotFile;
extern EventRecord gEvent;
extern Str255 newPlayerName[2];
extern Str255 newPilotPopupChoice[2];
extern char reggieVersion[];
extern Boolean reggieSuccess;

/* Map.c */
extern CIconHandle redMapArrow;
extern CIconHandle greenMapArrow;

/* Missions.c */
extern Boolean forceRandom;
extern Boolean suppressMissionOffer[];
extern short lastPortMissionLoc;
extern Handle stringHandle;

/* Player.c */
extern Boolean warpSoundDone;
extern Boolean pauseKeyFlag;

/* Setup.c */
extern short firstShipGlowIndex;
extern short firstShipLightIndex;
extern short firstShipAltIndex;
extern short firstShipWeapIndex;
extern short firstShipShieldIndex;
extern Rect mainWindRect;
extern Ptr fullScreenRestore;

/* TrigTable.c */
extern float tableSin[kFullCircle];
extern float tableCos[kFullCircle];
extern float trigResult; /* what TableSin, TableCos and TableTan return */

#endif
