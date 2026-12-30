/* sprites, GWorlds, the status bar and everything that draws */
#ifndef RENDER_H
#define RENDER_H
#include "AmbrosiaTools.h"
#include "gametypes.h"
#include "toolbox.h"
#include "spriteworld.h"

typedef struct GWorldContainer {
    CGrafPtr world;
    Rect bounds;
    PixMapPtr pixMap;
} GWorldContainer;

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

/* Escape Velocity.c */
extern void DoPlayGameWork(Boolean advance);
extern void PrepareAllSprites(void);

/* Files.c */
extern void DrawIndString(short strListID, short index);
extern void LoadIntfResource(void);

/* GWorldContainer.c */
extern void CreateGWorldContainer(GWorldContainer *gwc, GDHandle device, short depth,
                                  Rect *bounds);
extern void CreateGWorldContainerFromPictResource(GWorldContainer *gwc, GDHandle device,
                          short depth, short picID);
extern void SetGWorldContainer(GWorldContainer *gwc);
extern void UnsetGWorldContainer(GWorldContainer *gwc);
extern void DisposeGWorldContainer(GWorldContainer *gwc);
extern PixMapHandle GetGWCPixMap(GWorldContainer *gwc);

/* Handlers.c */
extern void HandleStellarSprites(void);
extern void BeamEraseCallback(SpriteWorldPtr world);
extern void HandleSpriteMurkiness(short x, short y, SpriteRec *sprite);
extern void FloaterEraseCallback(SpriteWorldPtr world);
extern void FloaterDrawCallback(SpriteWorldPtr world);
extern void PostAnimateHandler(void);

/* Interface.c */
extern void TradeDialogTabKey(Boolean back);
extern void PreloadPortDialog(SpobRecord *spob, short stellar);
extern Boolean RetrieveMenuIcon(short picID, CGrafPtr dest, Rect *destRect);
extern void SetupListRects(Rect *box);
extern void StartLoopingMovie(const unsigned char *name, void *window,
                              Rect *box);
extern void LoopingMovieIdle(void);
extern void EndLoopingMovie(void);

/* Intro.c */
extern void ShowSplashScreen(void);
extern void ShowAmbrosiaLogo(void);
extern void HideAmbrosiaLogo(void);
extern void InitIntroProgressBar(void);
extern void DeltaIntroProgressBar(double amount);
extern void DrawIntroProgressBar(void);

/* Main Screen.c */
extern void DoMainScreen(void);
extern void MainScreenChoice(short which);
void MainScreenKey(char key, unsigned char code, short modifiers);
extern void MainScreenUpdate(short which);
extern void SetupInterfaceBackground(void);
extern void ShowIntroScreen(void);
extern void MainScreenAppearStart(void);
extern void MainScreenAppear(void);
extern void DisposeMainScreenSounds(void);
extern void PlayMainScreenClickSound(void);
extern void LoadMainScreenAnim(void);
extern void DisposeMainScreenAnim(void);
extern void MainScreenAnimIdle(void);
extern void MainScreenRolloverIdle(void);
extern void MainScreenAnimDraw(void);
extern void MainScreenRolloverDraw(void);

/* SWGameUtils.c */
extern void CenterRect(Rect *r, Rect *bounds);

/* Setup.c */
extern void InitOffscreen(void);
extern void InitColors(void);
extern void LoadSprites(void);
extern void LoadShipSprites(void);
extern void LoadMasterStellarSprite(short type);
extern void SetupMonitor(void);
extern Boolean GetSpriteInfo(short id, short *spriteID, short *maskID, short *xSize,
                          short *ySize, short *xTiles, short *yTiles);
extern short LoadExtendedShipSprites(short shipType);
extern short FindPriorLoadedShipSprite(short spriteID, short count, short which);
extern void DisposeClonedSprite(SpritePtr *p);

/* SpriteWorld.c */
extern Boolean AreWeFrontProcess(void);

/* Status.c */
extern void RedrawStatus(Boolean copyToScreen);
extern void DrawStatus(void);
extern void DrawStatusRadar(Boolean blank);
extern void DrawStatusNav(void);
extern void DrawStatusShield(void);
extern void DrawStatusFuel(void);
extern void DrawStatusTarg(void);
extern void DrawStatusWeap(void);
extern void DrawStatusCargo(void);

/* Util.c */
extern void DrawCenteredText(const unsigned char *str, short left, short right, short v);
extern short GetFrameBiggestSize(SWFrameRec *frame);
extern short GetSpriteXSize(SpriteRec *spr);
extern short GetSpriteYSize(SpriteRec *spr);
extern short GetStellarSpriteXSize(short id);
extern short GetMasterShipSpriteXSize(short id);
extern void RefreshSAT(void);
extern void HideTheCursor(void);
extern void ShowTheCursor(void);
extern short DrawPicHandle(PicHandle pic, Rect *dstRect);

/* the variables, by the file that defines them */

/* Escape Velocity.c */
extern unsigned char useLegacyRenderingPipeline;

/* Files.c */
extern struct IntfRes **intfFileHand;

/* Globals.c */
extern SpriteRec *navTargetSprite[kMaxNavTargets];
extern SpriteRec *weapTargetSprite[4];
extern SpriteRec *masterShipSprite[768];
extern SpriteRec *masterShipGlowSprite[768];
extern SpriteRec *masterShipShieldSprite[768];
extern SpriteRec *masterShipLightSprite[768];
extern SpriteRec *masterShipWeaponSprite[768];
extern SpriteRec *masterShipAltSprite[768];
extern SpriteRec *masterExplodSprite[kMaxExplodTypes];
extern SpriteRec *masterSmokeSprite[kMaxSmokeSets];
extern SpriteRec *masterBoxSprite[kBoxSprites];
extern SpriteWorldPtr gSpriteWorld;
extern SWFrameRec *floatingMapFrame;
extern SWFrameRec *floatingEscortMenuFrame;
extern CWindowPtr gWind;
extern PicHandle targetInfoPic[kMaxShipTypes];
extern GWorldContainer statusOffPort;
extern GWorldContainer loadPort;
extern unsigned long tix;
extern long lastFPSUpdateTime;
extern ShortPoint screenCenter;
extern unsigned char weapName[kMaxWeapTypes][256];
extern RGBColor bkgndGreen;
extern RGBColor brightGreen;
extern RGBColor dimGreen;
extern RGBColor dimmerGreen;
extern RGBColor rgbWhite;
extern RGBColor playerPaint;
extern RGBColor rgbLightGrey;
extern RGBColor rgbMedGrey;
extern RGBColor rgbDarkGrey;
extern RGBColor rgbLessDarkGrey;
extern RGBColor rgbRealDarkGrey;
extern RGBColor rgbRealDarkBlue;
extern RGBColor rgbBlack;
extern PixPatHandle staticPat[kRadarStaticFrames];
extern Rect commRect;
extern Rect floatingMapRect;
extern Rect escortMenuRect;
extern RgnHandle tempRgn;
extern short gSoundVolume;
extern GDHandle mainScreenDevice;
extern short showFloatingMap;
extern short lastIntfResourceID;
extern Rect statusOffRect[8];
extern RGBColor statusColor[kStatusColors];
extern unsigned short ldefColors[3][3]; /* RGBColors */
extern short statusFontID;
extern short statusFontSize[2];
extern short smallTextFont;
extern short smallTextSize;

/* Interface.c */
extern short planetPicId;
extern short loopingMovieResRefNum;
extern Rect listPicOffRect[];
extern Movie loopingMovie;
extern GWorldContainer iconsPort;

/* Intro.c */
extern Rect progressRect;
extern double progressCount;
extern double progressMax;
extern GWorldContainer progressLoadPort;
extern RGBColor progressColor[3];

/* Main Screen.c */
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
extern unsigned long lastLogoAnimTime;
extern unsigned long lastRolloverAnimTime;
extern unsigned long lastSlideAnimTime;
extern long reggieStarted;
extern Rect screenMinusDockRect;

/* Setup.c */
extern short shipSpriteLoaded[][kShipSprites];
extern Rect mainDeviceInitBounds;

/* Status.c */
extern short lastTargetedShipClass;
extern short lastTargetedShipShields;
extern short radarCount;
extern unsigned char lastDebugTargInfoState;
extern unsigned char targKeyOnNow;
extern unsigned long lastRadarUpdateTime;
extern Boolean preventStatusCopy;
extern RGBColor *statusBrightColor;
extern RGBColor *statusDimColor;
extern RGBColor *shieldStatusColor;
extern RGBColor *armorStatusColor;
extern RGBColor *fuelStatusColor[2];
extern RGBColor *radarStatusColor[2];
extern short interferenceThisFrame;

#endif
