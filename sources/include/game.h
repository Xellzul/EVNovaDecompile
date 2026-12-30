/* starting, running and stopping a game */
#ifndef GAME_H
#define GAME_H
#include "gametypes.h"
#include "macport.h"
#include "resources.h"
#include "shipobj.h"
#include "gameconst.h"
#include "spriteworld.h"

typedef unsigned long long LicenseCode;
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

/* ai.c */
extern short SelectNearestAnyStellar(ShipObj *ship, short exclude);
extern Boolean RecentlyVisitedStellarInSystem(ShipObj *ship, short sys);
extern void AIFireTurret(ShipObj *ship);

/* comm.c */
extern void DisplayComm(char *msg, short count, short font, short size,
                        RGBColor *color, unsigned char italic, unsigned char noBlit);

/* construct8bitalphatable.c */
extern OSErr Construct8BitAlphaTable(void);

/* dispose8bitalphatable.c */
extern void Dispose8BitAlphaTable(void);

/* dosystemmap.c */
extern void CreateMapTriggerRgn(void);
extern void RedrawNebulaeOffscreen(void);

/* engineutils.c */
extern Boolean SuitableMissileType(short weap, ShipObj *target);
extern short EscapeShipWeapType(ShipObj *ship);
extern Boolean HasAutoEject(ShipObj *ship);
extern Boolean CanBuyGoods(short item);
extern Boolean CanSellGoods(short item);
extern short ScanForKeys(void);
extern Boolean DupKeyCheck(short value, short skip);
extern void IncrementGameTime(void);
extern void ExploreNebulaeFromSystem(short sys);
extern void OnTheFlyWhiteFade(short pct);
extern void DoShipCloak(ShipObj *ship);
extern Boolean PlayerCanUseAmmoType(short weapIndex);
extern void CheckSpeechMgr(void);
extern void SpeakIt(char *msg, short flag);
extern short TotalFleetHolds(void);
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
extern Boolean PlayerHasJettisonableCargo(void);
extern void AddToPlayerKills(int32_t amount);
extern short WeaponBurstInterval(short weap, short count);

/* gameloop.c */
extern void HandleDoubleTimeSprite(void);
extern void HandleAlertSprite(void);
extern void KillVoiceSound(void);
extern void WarpUpCallback(int32_t which, int32_t a, Ptr b);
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

/* initevnova.c */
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

/* listdefdraw.c */
extern void MissionHandlePlayerEnteredNewSystem(void);

/* loadbar.c */
extern void DisposeIntroProgressBar(void);

/* loaddata.c */
extern Boolean DoesPilotExist(const char *path);

/* mainscreen.c */
extern void DoAboutBox(void);
extern short TrackMainScreenButtons(Point mouse);
extern void InitMainScreen(void);
extern void SetupGameMenus(void);
extern void MainScreenIdle(void);
extern void EnterGameFromMainScreen(void);
extern void DoNewPilot(void);

/* mission.c */
extern void InitMissions(void);
extern short SelectMissionCargoType(short choice);
extern short SelectMissionCargoQty(short choice);
extern void SetMissionDeadline(DateTimeRec *out, short days);
extern void AbortMission(short slot, Boolean evalBits);
extern void AutoAbortMission(short slot);
extern Boolean SystemVisible(short sys);
extern Boolean EvalMissionBitTestString(char *expr);

/* missionbiteffects.c */
extern void PropagateMissionBitEffects(void);

/* missionbits.c */
extern void EvalMissionBitSetString(char *expr);

/* offermissionfromport.c */
extern void ResetMissionOfferVenue(void);
extern Boolean OfferMissionFromPort(short loc);

/* parser.c */
extern void Trim(short *pos);

/* physics.c */
extern short CalcInterceptAngle(FloatPoint *from, FloatPoint *to);
extern void SpeedLimit(FloatPoint *p, float mag);

/* profile.c */
extern void MyProfileInit(void);
void MyProfileReset(void);
extern void MyProfileSetName(short slot, const char *slotName);
extern void MyProfileEnter(short slot);
extern void MyProfileExit(short slot);
extern void MyProfileDump(const char *path);

/* setup.c */
extern void SetupSpriteWorld(void);
extern void SetupWind(void);
extern void InitArrays(void);
extern void Bye(void);
extern void InitSprites(void);
extern void InitObjects(void);
extern void ResetGameData(void);
extern short ConvertSpriteToRLE(SpriteRec *set);
extern void ReportSpriteLoadError(short message, short resID, short err);

/* spriteworld.c */
extern void SWExitSpriteWorld(void);

/* swparticles.c */
extern void RestoreControlStrip(void);
extern OSErr InitParticles(int32_t maxNumParticles, int32_t gravity);
extern void DisposeParticles(void);
extern void ClearParticles(Boolean on);
extern void DrawParticlesOffscreen(SpriteWorldPtr spriteWorldP);

/* tradedlg.c */
extern void UpdateAllPortDialogs();
extern void IterateInGameEventLoop(short tickCount);
extern void SwitchedIn(EventRecord *ev);
extern void SwitchedOut(EventRecord *ev);
extern void RefreshWindowBuffer(void);
extern void FrameDefaultButton(DialogPtr dlg, short itemNo);
extern void HideTheMenuBar(void);
extern void ShowTheMenuBar(void);
extern void InitAEVTHandlers(void);

/* trigtables.c */
extern void TableSin(short angle);
extern void TableCos(short angle);

/* the variables, by the file that defines them */

/* commdlg.c */
extern short salvageAmmoType;

/* dosystemsearch.c */
extern CIconHandle redMapArrow;
extern CIconHandle greenMapArrow;

/* handleplayer.c */
extern Boolean warpSoundDone;
extern Boolean pauseKeyFlag;

/* initevnova.c */
extern short oldVolume;
extern short pluginCount;
extern uint32_t lastSmokeUpdateTime;
extern uint32_t lastKeypressTime;
extern uint32_t lastEventLoopTime;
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
extern Boolean mBarHidden;
extern Boolean doubleTime;
extern Boolean gPause;
extern Boolean gameFrozen;
extern Boolean ignoreKeys;
extern uint32_t floatingMapStartTime;
extern uint32_t lastMouseMoveTime;
extern uint32_t lastFrameTime;
extern uint32_t lastLoMemWarningTime;
extern uint32_t lastCursorAnimTime;
extern short frameCounter;
extern short lastShipAIDispatched;
extern short cursorHidden;
extern short commCount;
extern FloatPoint lastFramePlayerPos;
extern unsigned char lastPlayerName[256];
extern Rect spriteClipRect;
extern short missionSoundID;
extern GameDate gameTime;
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

/* listdefdraw.c */
extern Boolean forceRandom;
extern Boolean suppressMissionOffer[];
extern short lastPortMissionLoc;
extern Handle stringHandle;

/* mainscreenrollover.c */
extern short introTextID;
extern short introPictID[kIntroSlides];
extern short introPictDelay[kIntroSlides];
extern Rect standardPicRect;
extern Boolean didSpeak;
extern Boolean doMainScreenAnim;
extern Boolean majorPrefsChange;
extern Str255 newPlayerName[2];
extern Str255 newPilotPopupChoice[2];
extern char reggieVersion[];
extern Boolean reggieSuccess;

/* music.c */
extern Rect progressDefRect;
extern Movie introMusicMovie;

/* setup.c */
extern short firstShipGlowIndex;
extern short firstShipLightIndex;
extern short firstShipAltIndex;
extern short firstShipWeapIndex;
extern short firstShipShieldIndex;
extern Rect mainWindRect;
extern Ptr fullScreenRestore;

/* trigtables.c */
extern float tableSin[kFullCircle];
extern float tableCos[kFullCircle];
extern float trigResult; /* what TableSin, TableCos and TableTan return */

#endif
