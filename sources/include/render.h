/* sprites, GWorlds, the status bar and everything that draws */
#ifndef RENDER_H
#define RENDER_H
#include "burger.h"
#include "gametypes.h"
#include "macport.h"
#include "spriteworld.h"

static __inline void CopyRect(Rect *d, const Rect *s)
{
    d->top = s->top;
    d->left = s->left;
    d->bottom = s->bottom;
    d->right = s->right;
}

#define kOffscreenDevice 0
/* how much MainScreenUpdate draws: into the work area only, all of it to the window, the moving parts */
#define kUpdateWorkArea 0
#define kUpdateWindow   1
#define kUpdateSlides   2
#define kBrightTextColor  0
#define kDimTextColor     1
#define kBrightRadarColor 2
#define kDimRadarColor    3
#define kShieldColor      4
#define kArmorColor       5
#define kFuelFullColor    6
#define kFuelPartialColor 7
#define kStatusColors     8

/* centerrect.c */
extern void CenterRect(Rect *r, Rect *bounds);

/* dlgsound.c */
extern void DisposeMainScreenSounds(void);
extern void PlayMainScreenClickSound(void);
extern void LoadMainScreenAnim(void);
extern void DisposeMainScreenAnim(void);
extern void MainScreenAnimIdle(void);

/* drawtext.c */
extern void DrawCenteredText(const unsigned char *str, short left, short right, short v);

/* engineutils.c */
extern void RefreshSAT(void);
extern void HideTheCursor(void);
extern void ShowTheCursor(void);

/* fadeblack.c */
extern void ShowSplashScreen(void);
extern void ShowAmbrosiaLogo(void);
extern void HideAmbrosiaLogo(void);

/* gameloop.c */
extern void HandleStellarSprites(void);
extern void BeamEraseCallback(SpriteWorldPtr world);
extern void HandleSpriteMurkiness(short x, short y, SpriteRec *sprite);
extern void FloaterEraseCallback(SpriteWorldPtr world);
extern void FloaterDrawCallback(SpriteWorldPtr world);
extern void PostAnimateHandler(void);

/* gworld.c */
extern void CreateGWorldContainer(GWorldContainer *gwc, GDHandle device, short depth,
                                  Rect *bounds);
extern void CreateGWorldContainerFromPictResource(GWorldContainer *gwc, GDHandle device,
                          short depth, short picID);
extern void SetGWorldContainer(GWorldContainer *gwc);
extern void UnsetGWorldContainer(GWorldContainer *gwc);
extern void DisposeGWorldContainer(GWorldContainer *gwc);

/* initevnova.c */
extern void DoPlayGameWork(Boolean advance);
extern void PrepareAllSprites(void);

/* loadbar.c */
extern void InitIntroProgressBar(void);
extern void DeltaIntroProgressBar(double amount);
extern void DrawIntroProgressBar(void);

/* loaddata.c */
extern void DrawIndString(short strListID, short index);

/* loadintfres.c */
extern void LoadIntfResource(void);

/* mainscreen.c */
extern void DoMainScreen(void);
extern void MainScreenChoice(short which);
void MainScreenKey(char key, int32_t code, int32_t modifiers);
extern void MainScreenUpdate(short which);
extern void SetupInterfaceBackground(void);

/* mainscreenpict.c */
extern void MainScreenAnimDraw(void);

/* mainscreenrollover.c */
extern void MainScreenRolloverDraw(void);

/* setup.c */
extern void InitOffscreen(void);
extern void InitColors(void);
extern void LoadSprites(void);
extern void LoadShipSprites(void);
extern void LoadMasterStellarSprite(short type);
extern Boolean GetSpriteInfo(short id, short *spriteID, short *maskID, short *xSize,
                          short *ySize, short *xTiles, short *yTiles);
extern short LoadExtendedShipSprites(short shipType);

/* showintroscreen.c */
extern void ShowIntroScreen(void);
extern void MainScreenAppearStart(void);
extern void MainScreenAppear(void);

/* sprites.c */
extern short GetStellarSpriteXSize(short id);
extern short GetMasterShipSpriteXSize(short id);

/* spriteworld.c */
extern Boolean AreWeFrontProcess(void);

/* statusbar.c */
extern void RedrawStatus(Boolean copyToScreen);
extern void DrawStatus(void);

/* statusparts.c */
extern void DrawStatusNav(void);
extern void DrawStatusShield(void);
extern void DrawStatusFuel(void);
extern void DrawStatusTarg(void);
extern void DrawStatusWeap(void);
extern void DrawStatusCargo(void);

/* statusradar.c */
extern void DrawStatusRadar(Boolean blank);

/* trackmainscreenhilite.c */
extern void MainScreenRolloverIdle(void);

/* tradedlg.c */
extern void TradeDialogTabKey(Boolean back);
extern void PreloadPortDialog(SpobRecord *spob, short stellar);
extern Boolean RetrieveMenuIcon(short picID, GWorldContainer *dest,
                           Rect *destRect);
extern void SetupListRects(Rect *box);
extern void StartLoopingMovie(const unsigned char *name, void *window,
                              Rect *box);
extern void LoopingMovieIdle(void);
extern void EndLoopingMovie(void);
extern OSErr IntroMovieIdleProc(void *track, int32_t refCon);

/* the variables, by the file that defines them */

/* initevnova.c */
extern SpriteRec *navTargetSprite[kMaxNavTargets];
extern SpriteRec *weapTargetSprite[4];
extern SpriteRec *masterShipSprite[kMaxShipTypes];
extern SpriteRec *masterShipGlowSprite[kMaxShipTypes];
extern SpriteRec *masterShipShieldSprite[kMaxShipTypes];
extern SpriteRec *masterShipLightSprite[kMaxShipTypes];
extern SpriteRec *masterShipWeaponSprite[kMaxShipTypes];
extern SpriteRec *masterShipAltSprite[kMaxShipTypes];
extern SpriteRec *masterExplodSprite[kMaxExplodTypes];
extern SpriteRec *masterSmokeSprite[kMaxSmokeSets];
extern SpriteRec *masterBoxSprite[kBoxSprites];
extern SpriteWorldPtr gSpriteWorld;
extern SWFrameRec *floatingMapFrame;
extern SWFrameRec *floatingEscortMenuFrame;
extern PicHandle targetInfoPic[kMaxShipTypes];
extern GWorldContainer statusOffPort;
extern uint32_t tix;
extern int32_t lastFPSUpdateTime;
extern ShortPoint screenCenter;
extern unsigned char weapName[kMaxWeapTypes][256];
extern PixPatHandle staticPat[kRadarStaticFrames];
extern Rect commRect;
extern Rect floatingMapRect;
extern Rect escortMenuRect;
extern short gSoundVolume;
extern short showFloatingMap;
extern short lastIntfResourceID;
extern Rect statusOffRect[8];
extern RGBColor statusColor[kStatusColors];
extern unsigned short ldefColors[3][3]; /* RGBColors */
extern short statusFontID;
extern short statusFontSize[2];
extern short smallTextFont;
extern short smallTextSize;

/* loaddata.c */
extern struct IntfRes **intfFileHand;

/* mainscreenrollover.c */
extern Rect interfacePicRect;
extern Rect logoDestRect;
extern Rect rolloverDestRect;
extern Rect slideDestRect[kMainSlides];
extern Boolean gUpdateFlag;
extern Boolean regNoticeShown;
extern Boolean showingIntroText;
extern SoundRef mainScreenSnd[kMainScreenSounds];
extern ShortPoint mainMenuCenter;
extern GWorldContainer logoPort;
extern GWorldContainer slidePort[kMainSlides];
extern short logoIndex;
extern short rolloverIndex;
extern short slideIndex[];
extern short rolloverAlpha;
extern AnimDelta logoFrameSize;
extern ShortPoint logoDestPoint;
extern ShortPoint rolloverDestPoint;
extern AnimDelta slideFrameSize[kMainSlides];
extern ShortPoint slideDestPoint[kMainSlides];
extern short logoFrameCount;
extern short slideFrameCount[];
extern uint32_t lastLogoAnimTime;
extern uint32_t lastRolloverAnimTime;
extern uint32_t lastSlideAnimTime;
extern int32_t reggieStarted;

/* music.c */
extern Rect progressRect;
extern double progressCount;
extern double progressMax;
extern GWorldContainer progressLoadPort;
extern RGBColor progressColor[3];

/* setup.c */
extern short shipSpriteLoaded[][kShipSprites];

/* statusbar.c */
extern short lastTargetedShipClass;
extern short lastTargetedShipShields;
extern short radarCount;
extern unsigned char lastDebugTargInfoState;
extern unsigned char targKeyOnNow;
extern uint32_t lastRadarUpdateTime;
extern Boolean preventStatusCopy;
extern RGBColor *statusBrightColor;
extern RGBColor *statusDimColor;
extern RGBColor *shieldStatusColor;
extern RGBColor *armorStatusColor;
extern RGBColor *fuelStatusColor[2];
extern RGBColor *radarStatusColor[2];
extern short interferenceThisFrame;

/* tradedlg.c */
extern short planetPicId;
extern short loopingMovieResRefNum;
extern Rect listPicOffRect[];
extern Movie loopingMovie;
extern QTGWorldPtr gMovieBoxGWorld;
extern Rect gMovieBox;

#endif
