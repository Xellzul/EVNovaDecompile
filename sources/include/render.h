/* sprites, GWorlds, the status bar and everything that draws */
#ifndef RENDER_H
#define RENDER_H
#include "burger.h"
#include "gametypes.h"
#include "macport.h"
#include "spriteworld.h"

#ifdef __cplusplus
extern "C" {
#endif

#if TARGET_OS_MAC
#define CopyRect(d, s) (*(d) = *(s))
#else
static __inline void CopyRect(Rect *d, const Rect *s)
{
    d->top = s->top;
    d->left = s->left;
    d->bottom = s->bottom;
    d->right = s->right;
}
#endif

extern void DeltaIntroProgressBar(double amount);
extern SW_FUNC Boolean AreWeFrontProcess(void);
extern void CenterRect(Rect *r, Rect *bounds);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
extern void CreateGWorldContainerFromPictResource(GWorldContainer *gwc, short depth, short picID);
#define CreateGWorldContainerFromPictResource(gwc, device, depth, picID) \
    (CreateGWorldContainerFromPictResource)(gwc, depth, picID)
#else
extern void CreateGWorldContainerFromPictResource(GWorldContainer *gwc, GDHandle device,
                          short depth, short picID);
#endif
#pragma cplusplus on
EXTERN_CPP_BEGIN
extern SpriteRec *weapTargetSprite[4];
extern SpriteRec *navTargetSprite[kMaxNavTargets];
extern SpriteRec *masterExplodSprite[kMaxExplodTypes];
extern SpriteRec *masterSmokeSprite[kMaxSmokeSets];
extern SpriteRec *masterBoxSprite[kBoxSprites];
extern Rect statusOffRect[8];
extern unsigned char targKeyOnNow;
extern short lastTargetedShipClass;
extern unsigned char lastDebugTargInfoState;
extern Boolean gUpdateFlag;
extern Boolean regNoticeShown;
EXTERN_CPP_END
#pragma cplusplus reset
extern void DisposeMainScreenAnim(void);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
extern void CreateGWorldContainer(GWorldContainer *gwc, short depth, Rect *bounds);
#define CreateGWorldContainer(gwc, device, depth, bounds) (CreateGWorldContainer)(gwc, depth, bounds)
#else
extern void CreateGWorldContainer(GWorldContainer *gwc, GDHandle device, short depth,
                                  Rect *bounds);
#endif
/* the port gives its offscreens no device */
#if TARGET_OS_MAC
#define kOffscreenDevice GetMainDevice()
#else
#define kOffscreenDevice 0
#endif
extern void DisposeGWorldContainer(GWorldContainer *gwc);
extern void DoMainScreen(void);
#if TARGET_OS_MAC
extern Boolean RetrieveMenuIcon(short picID, CGrafPtr dest, Rect *destRect);
#else
extern Boolean RetrieveMenuIcon(short picID, GWorldContainer *dest,
                           Rect *destRect);
#endif
extern void DrawIndString(short strListID, short index);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
extern void DrawIniIndString(short strListID, short index);
#else
/* the later port's GetIndString asks the INI file itself; the mac has none */
#define DrawIniIndString(strListID, index) DrawIndString(strListID, index)
#endif
extern void DrawIntroProgressBar(void);
extern void DrawStatus(void);
extern void DrawStatusCargo(void);
extern void DrawStatusFuel(void);
extern void DrawStatusNav(void);
extern void DrawStatusRadar(Boolean blank);
extern void DrawStatusShield(void);
extern void DrawStatusTarg(void);
extern void DrawStatusWeap(void);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
extern void DrawCenteredText(const unsigned char *str, int left, int right, int v);
extern void DrawCStringCentered(const char *text, int left, int right, int v);
#else
extern void DrawCenteredText(const unsigned char *str, short left, short right, short v);
#endif
extern void EndLoopingMovie(void);
extern SW_FUNC void FloaterEraseCallback(SpriteWorldPtr world);
extern void SetupListRects(Rect *box);
extern void InitOffscreen(void);
extern void HideAmbrosiaLogo(void);
extern void PostAnimateHandler(void);
#if NOVA_VER > 10010
extern unsigned char useLegacyRenderingPipeline;
#else
#define useLegacyRenderingPipeline 1
#endif
#if TARGET_OS_MAC
extern RgnHandle tempRgn;
#endif
extern Boolean GetSpriteInfo(short id, short *spriteID, short *maskID, short *xSize,
                          short *ySize, short *xTiles, short *yTiles);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
extern int GetStellarSpriteXSize(int id);
#else
extern short GetStellarSpriteXSize(short id);
#endif
extern void HandleStellarSprites(void);
extern void HideTheCursor(void);
extern void InitColors(void);
extern void InitIntroProgressBar(void);
extern OSErr IntroMovieIdleProc(void *track, int32_t refCon);
extern Word KeyboardGet(void);
extern short LoadExtendedShipSprites(short shipType);
#if NOVA_VER <= 10001
extern void EmptySpriteLoadHook(short resFile);
#endif
extern void LoadIntfResource(void);
extern void LoadMainScreenAnim(void);
extern void MainScreenAppear(void);
extern void LoadMasterStellarSprite(short type);
extern void LoadShipSprites(void);
extern void LoadSprites(void);
extern void LoopingMovieIdle(void);
extern void MainScreenAnimDraw(void);
extern void MainScreenChoice(short which);
extern void MainScreenAppearStart(void);
#if TARGET_OS_MAC
void MainScreenKey(char key, unsigned char code, short modifiers);
#elif NOVA_VER <= 10006
void MainScreenKey(char key);
#else
void MainScreenKey(char key, int32_t code, int32_t modifiers);
#endif
extern void MainScreenRolloverDraw(void);
/* how much MainScreenUpdate draws: into the work area only, all of it to the window, the moving parts */
#define kUpdateWorkArea 0
#define kUpdateWindow   1
#define kUpdateSlides   2
extern void MainScreenUpdate(short which);
extern Word MouseReadButtons(void);
extern void MouseReadAbs(int32_t *x, int32_t *y);
extern void PlayMainScreenClickSound(void);
extern void PrepareAllSprites(void);
extern void SetGWorldContainer(GWorldContainer *gwc);
extern void SetupInterfaceBackground(void);
extern void ShowAmbrosiaLogo(void);
extern void ShowIntroScreen(void);
extern void ShowSplashScreen(void);
extern void DisposeMainScreenSounds(void);
extern void MainScreenAnimIdle(void);
extern void MainScreenRolloverIdle(void);
extern void TradeDialogTabKey(Boolean back);
extern void UnsetGWorldContainer(GWorldContainer *gwc);
#pragma cplusplus on
EXTERN_CPP_BEGIN
extern RGBColor *armorStatusColor;
extern Rect commRect;
extern Rect escortMenuRect;
extern Rect floatingMapRect;
extern RGBColor *fuelStatusColor[2];
extern AnimDelta slideFrameSize[kMainSlides];
extern short slideFrameCount[];
extern short slideIndex[];
extern GWorldContainer logoPort;
extern GWorldContainer slidePort[kMainSlides];
extern uint32_t lastRolloverAnimTime;
extern short rolloverAlpha;
extern short rolloverIndex;
extern struct IntfRes **intfFileHand;
#if !TARGET_OS_MAC
extern QTGWorldPtr gMovieBoxGWorld;
EXTERN_CPP_END
#pragma cplusplus reset
extern OSErr QTNewGWorldFromPtr(QTGWorldPtr *gw, OSType pixelFormat, const Rect *boundsRect,
                               CTabHandle cTable, GDHandle aGDevice, uint32_t flags, void *baseAddr,
                               int32_t rowBytes);
#endif
#pragma cplusplus on
EXTERN_CPP_BEGIN
extern uint32_t lastLogoAnimTime;
extern uint32_t lastSlideAnimTime;
extern GWorldContainer progressLoadPort;
extern short logoFrameCount;
extern short logoIndex;
extern AnimDelta logoFrameSize;
extern short loopingMovieResRefNum;
extern short planetPicId;
#if NOVA_VER <= 10008
extern struct SessionContext *reggieConn;
#endif
#if TARGET_OS_MAC && NOVA_VER <= 10010
extern uint32_t reggieStarted;
#else
extern int32_t reggieStarted;
#endif
extern unsigned char weapName[kMaxWeapTypes][256];
extern Rect interfacePicRect;
extern short interferenceThisFrame;
extern short lastIntfResourceID;
extern int32_t lastFPSUpdateTime;
extern uint32_t lastRadarUpdateTime;
extern short lastTargetedShipShields;
extern unsigned short ldefColors[3][3]; /* RGBColors */
extern ShortPoint logoDestPoint;
extern Rect logoDestRect;
extern ShortPoint mainMenuCenter;
extern Rect listPicOffRect[];
extern Boolean preventStatusCopy;
extern RGBColor progressColor[3];
extern double progressCount;
#if !TARGET_OS_MAC && NOVA_VER <= 10006
extern int32_t progressMax;
#else
extern double progressMax;
#endif
extern Rect progressRect;
extern short radarCount;
extern RGBColor *radarStatusColor[2];
extern ShortPoint rolloverDestPoint;
extern Rect rolloverDestRect;
extern ShortPoint screenCenter;
extern RGBColor *shieldStatusColor;
extern short shipSpriteLoaded[][kShipSprites];
extern short showFloatingMap;
extern Boolean showingIntroText;
extern ShortPoint slideDestPoint[kMainSlides];
extern short smallTextFont;
extern short smallTextSize;
extern RGBColor *statusBrightColor;
#define kBrightTextColor  0
#define kDimTextColor     1
#define kBrightRadarColor 2
#define kDimRadarColor    3
#define kShieldColor      4
#define kArmorColor       5
#define kFuelFullColor    6
#define kFuelPartialColor 7
#define kStatusColors     8
extern RGBColor statusColor[kStatusColors];
extern RGBColor *statusDimColor;
extern short statusFontID;
extern GWorldContainer statusOffPort;
extern uint32_t tix;

extern Movie loopingMovie;

extern SoundRef mainScreenSnd[kMainScreenSounds];
extern Rect slideDestRect[kMainSlides];
extern PixPatHandle staticPat[kRadarStaticFrames];
extern PicHandle targetInfoPic[kMaxShipTypes];
EXTERN_CPP_END
#pragma cplusplus reset

extern void RefreshSAT(void);
extern void RedrawStatus(Boolean copyToScreen);
extern void ShowTheCursor(void);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
extern int GetMasterShipSpriteXSize(int id);
#else
extern short GetMasterShipSpriteXSize(short id);
#endif
#pragma cplusplus on
EXTERN_CPP_BEGIN
extern short gSoundVolume;

extern short statusFontSize[2];
EXTERN_CPP_END
#pragma cplusplus reset
extern void DoPlayGameWork(Boolean advance);
extern void HandleSpriteMurkiness(short x, short y, SpriteRec *sprite);
extern SW_FUNC void FloaterDrawCallback(SpriteWorldPtr world);
extern void BeamEraseCallback(SpriteWorldPtr world);
#pragma cplusplus on
EXTERN_CPP_BEGIN
extern Rect gMovieBox;
EXTERN_CPP_END
#pragma cplusplus reset
extern void StartLoopingMovie(const unsigned char *name, void *window,
                              Rect *box);
extern void PreloadPortDialog(SpobRecord *spob, short stellar);

#ifdef __cplusplus
}
#endif

#endif
