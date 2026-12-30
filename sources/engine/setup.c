// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* setup.c -- SpriteWorld and sprite setup, loading, cleanup and game-state reset */
#if NOVA_VER > 10010
#define IMPLICIT_RESOURCEEXISTS
#define IMPLICIT_SWGWORLDS
#endif
#if !TARGET_OS_MAC && NOVA_VER <= 10006
#define SW_LINEWIN(n) ((n) < 400 ? (n) - 21 : (n) < 500 ? (n) - 19 : (n))
#elif NOVA_VER <= 10009
#define SW_LINEWIN(n) ((n) - 2)
#endif
#include <math.h>
#include <stddef.h>

#include "burgerplat.h"
#include "macport.h"
#include "burger.h"
#include "game.h"
#include "render.h"
#include "stellar.h"
#include "crashlog.h"
#include "spriteworld.h"
#include "dialogs.h"
#include "cefix.h"
#include "shipobj.h"
#include "resources.h"
#include "space.h"
#include "gametypes.h"
#include "gameconst.h"
#include "ai.h"
#include "gameutil.h"
#include "missions.h"
#include "player.h"
#include "ships.h"
#include "sound.h"
#if NOVA_VER <= 10001
/* the file the sprite resources come from */
extern short spriteInfoResFile;
extern short spriteResFile;
extern short oldResFile;
#endif
#if TARGET_OS_MAC
#include "../mac/include/macengine.h"
#endif

/* the resource type names in the log lines: UTF-8 in 1.1.1, MacRoman before it */
#if NOVA_VER > 10010
#define kSpinTypeName "sp\xc3\xafn"
#define kShanTypeName "sh\xc3\xa4n"
#else
#define kSpinTypeName "sp\x95n"
#define kShanTypeName "sh\x8an"
#endif

#if TARGET_OS_MAC && NOVA_VER <= 10004
#define kSmokeSets          8       /* and how many are loaded */
#else
#define kSmokeSets          2
#endif
#define kSmokeFrames        8

/* spïn */
#define kExplodSpinBase     400
#define kBoxSpinBase        500
#define kMainButtonSpinBase 600
#define kRolloverSpinID     607
#define kCursorSpinID       650
#define kStarSpinID         700
#define kAsteroidSpinBase   800
#define kShotSpinBase       3000

/* cicn */
#define kSmokeCicnBase      1000
#define kNavTargetCicnID    10000
#define kWeapTargetCicnID   10008
#define kRedMapArrowCicnID  15000
#define kGreenMapArrowCicnID 15001
#define kAlertCicnID        18000
#define kDoubleTimeCicnID   20000

/* PICT, ppat */
#define kTargetPictBase     3000
#define kStaticPatBase      128

/* snd */
#define kWarpUpSndID        128
#define kWarpUpFastSndID    129     /* in double time */
#define kWarpOutSndID       130
#define kRedAlertSndID      370
#define kKlaxonSndID        371
#define kEscapePodSndID     372
#define kCloakOffSndID      380
#define kCloakOnSndID       381
#define kHardDockSndID      390
#define kClickSndID         600

/* ALRT */
#define kFatalAlertID       128
#define kSpriteAlertID      131

/* kRuntimeErrorStrList: the sprite errors */
#define kSpriteError        1
#define kRLELoadError       2
#define kPictLoadError      3
#define kRLEConvertError    4
#define kCicnLoadError      5
#define kAlphaTableError    6

/* kRuntimeErrorStrList: fatal errors */
#define kSpriteWorldAlert   36
#define kModeFailAlert      37
#define kSmallScreenAlert   38      /* asks */
#define kNoMemoryAlert      39
#define kNeedsMacOSAlert    40
#define kNeedsCarbonLibAlert 41
#define kNeedsQuickTimeAlert 42
#define kMonitorFailAlert   43
#define kSetModeFailAlert   44
#define kMonitorToolAlert   45
#define kNoDepthAlert       46
#define kSetDepthFailAlert  47

/* kErrorStrList */
#define kStrResNotFound     1
#define kStrEndOfFile       2
#define kStrPictTooSmall    3
#define kStrOutOfMemory     4

/* the sprites of a ship: the second index of shipSpriteLoaded[] */
#define kBaseSprite         0
#define kAltSprite          1
#define kGlowSprite         2
#define kLightSprite        3
#define kWeaponSprite       4
#define kShieldSprite       5

#define kMinWidth           800
#define kMinHeight          600

#if TARGET_OS_MAC
// MAC: _SetupToolbox i386 0x0001b389 ppc 0x0001f3f8
void SetupToolbox(void)
{
    short i;

#if !TARGET_API_MAC_CARBON
    InitGraf(&qd.thePort);
    InitFonts();
    InitWindows();
    InitMenus();
    TEInit();
    InitDialogs(NULL);
#endif
    InitCursor();
    FlushEvents(everyEvent, 0);
#if !TARGET_API_MAC_CARBON
    MaxApplZone();
    for (i = 0; i < 6; i++)
        MoreMasters();
#elif NOVA_VER <= 10010
    for (i = 0; i < 6; i++)
        MoreMasterPointers(64);
#else
    for (i = 0; i < 6; i++)
        MoreMasterPointers(128);
#endif
    Rand(0);
}
#endif

#if NOVA_VER > 10010
/* 1.1.1's Bye repeats this */
// MAC: _DestroySpriteWorld i386 0x000240a7 ppc 0x00028450
void DestroySpriteWorld(void)
{
    int32_t i;
    int32_t j;

    SetPort(GetCWindowGrafPort(gWind));
    DisposeButtons();
    ShowTheMenuBar();

    for (i = 0; i < kMaxShips; i++) {
        if (shipData[i].sprite)
            DisposeClonedSprite(&shipData[i].sprite);
        if (shipData[i].altSprite)
            DisposeClonedSprite(&shipData[i].altSprite);
        if (shipData[i].glowSprite)
            DisposeClonedSprite(&shipData[i].glowSprite);
        if (shipData[i].lightSprite)
            DisposeClonedSprite(&shipData[i].lightSprite);
        if (shipData[i].weapSprite)
            DisposeClonedSprite(&shipData[i].weapSprite);
        if (shipData[i].shieldSprite)
            DisposeClonedSprite(&shipData[i].shieldSprite);
    }
    for (i = 0; i < kMaxPods; i++) {
        if (podData[i].sprite)
            DisposeClonedSprite(&podData[i].sprite);
    }
    for (i = 0; i < kMaxShipTypes; i++) {
        if (masterShipSprite[i])
            SWDisposeSprite(&masterShipSprite[i]);
        if (masterShipGlowSprite[i])
            SWDisposeSprite(&masterShipGlowSprite[i]);
        if (masterShipLightSprite[i])
            SWDisposeSprite(&masterShipLightSprite[i]);
        if (masterShipWeaponSprite[i])
            SWDisposeSprite(&masterShipWeaponSprite[i]);
        if (masterShipAltSprite[i])
            SWDisposeSprite(&masterShipAltSprite[i]);
        if (masterShipShieldSprite[i])
            SWDisposeSprite(&masterShipShieldSprite[i]);
        if (shipClass[i].frameAngles != NULL)
            DeallocAPointer(shipClass[i].frameAngles);
    }
    for (i = 0; i < kStellarSprites; i++) {
        if (stellarSprite[i] != NULL)
            DeallocAPointer(stellarSprite[i]);
    }
    for (i = 0; i < kMasterStellarSprites; i++) {
        if (masterStellarSprite[i] != NULL) {
            if (masterStellarSprite[i]->frameArray != NULL) {
                for (j = 0; j < masterStellarSprite[i]->numFrames; j++) {
                    DeallocAPointer(masterStellarSprite[i]->frameArray[j]);
                    masterStellarSprite[i]->frameArray[j] = NULL;
                }
                masterStellarSprite[i]->numFrames = 0;
                DeallocAPointer(masterStellarSprite[i]->frameArray);
                masterStellarSprite[i]->frameArray = NULL;
            }
            SWDisposeSprite(&masterStellarSprite[i]);
        }
    }
    for (i = 0; i < kMaxExplods; i++) {
        if (explodData[i].sprite)
            DisposeClonedSprite(&explodData[i].sprite);
    }
    for (i = 0; i < kMaxExplodTypes; i++) {
        if (masterExplodSprite[i])
            SWDisposeSprite(&masterExplodSprite[i]);
    }
    for (i = 0; i < kMaxShots; i++) {
        if (shotData[i].sprite)
            DisposeClonedSprite(&shotData[i].sprite);
    }
    for (i = 0; i < kMaxWeapTypes; i++) {
        if (masterShotSprite[i])
            SWDisposeSprite(&masterShotSprite[i]);
    }
    for (i = 0; i < kMaxSmoke; i++) {
        if (smokeData[i].sprite)
            DisposeClonedSprite(&smokeData[i].sprite);
    }
    for (i = 0; i < kMaxSmokeSets; i++) {
        if (masterSmokeSprite[i])
            SWDisposeSprite(&masterSmokeSprite[i]);
    }
    for (i = 0; i < kMaxAsteroids; i++) {
        if (asteroidData[i].sprite)
            DisposeClonedSprite(&asteroidData[i].sprite);
    }
    for (i = 0; i < kMaxRoidTypes; i++) {
        if (masterAsteroidSprite[i])
            SWDisposeSprite(&masterAsteroidSprite[i]);
    }
    for (i = 0; i < kMainButtons; i++) {
        if (menuButtonSprite[i])
            SWDisposeSprite(&menuButtonSprite[i]);
    }
    if (menuRolloverSprite != NULL)
        SWDisposeSprite(&menuRolloverSprite);
    for (i = 0; i < kMaxBoxes; i++) {
        if (boxData[i].sprite)
            DisposeClonedSprite(&boxData[i].sprite);
    }
    for (i = 0; i < kBoxSprites; i++) {
        if (masterBoxSprite[i])
            SWDisposeSprite(&masterBoxSprite[i]);
    }
    for (i = 0; i < kMaxStars; i++) {
        if (starData[i].sprite)
            DisposeClonedSprite(&starData[i].sprite);
    }
    if (masterStarSprite != NULL)
        SWDisposeSprite(&masterStarSprite);
    if (alertSprite != NULL)
        SWDisposeSprite(&alertSprite);
    if (doubleTimeSprite != NULL)
        SWDisposeSprite(&doubleTimeSprite);
    if (cursorSprite != NULL)
        SWDisposeSprite(&cursorSprite);
    for (i = 0; i < kMaxNavTargets; i++) {
        if (navTargetSprite[i])
            DisposeClonedSprite(&navTargetSprite[i]);
    }
    for (i = 0; i < kMaxNavTargets; i++) {
        if (weapTargetSprite[i])
            DisposeClonedSprite(&weapTargetSprite[i]);
    }
    if (masterNavTargetSprite != NULL)
        SWDisposeSprite(&masterNavTargetSprite);
    if (masterWeapTargetSprite != NULL)
        SWDisposeSprite(&masterWeapTargetSprite);
    if (redMapArrow != NULL)
        DisposeCIcon(redMapArrow);
    if (greenMapArrow != NULL)
        DisposeCIcon(greenMapArrow);

    DisposeParticles();
    SWDisposeFrame(&floatingMapFrame);
    SWDisposeFrame(&floatingEscortMenuFrame);

    if (gSpriteWorld->pixelDepth == 8)
        Dispose8BitAlphaTable();
    for (i = 0; i < kRadarStaticFrames; i++) {
        if (staticPat[i] != NULL)
            DisposePixPat(staticPat[i]);
    }
    for (i = 0; i < kMaxShipTypes; i++) {
        if (targetInfoPic[i] != NULL) {
            QDReleaseResource(targetInfoPic[i]);
            targetInfoPic[i] = NULL;
        }
    }

    if (shipLayer != NULL)
        SWDisposeSpriteLayer(&shipLayer);
    if (stellarLayer != NULL)
        SWDisposeSpriteLayer(&stellarLayer);
    if (explodLayer != NULL)
        SWDisposeSpriteLayer(&explodLayer);
    if (shotLayer != NULL)
        SWDisposeSpriteLayer(&shotLayer);
    if (guidedShotLayer != NULL)
        SWDisposeSpriteLayer(&guidedShotLayer);
    if (pointDefenseLayer != NULL)
        SWDisposeSpriteLayer(&pointDefenseLayer);
    if (targetLayer != NULL)
        SWDisposeSpriteLayer(&targetLayer);
    if (asteroidLayer != NULL)
        SWDisposeSpriteLayer(&asteroidLayer);
    if (smokeLayer != NULL)
        SWDisposeSpriteLayer(&smokeLayer);
    if (disabledShipLayer != NULL)
        SWDisposeSpriteLayer(&disabledShipLayer);
    if (escortLayer != NULL)
        SWDisposeSpriteLayer(&escortLayer);
    if (boxLayer != NULL)
        SWDisposeSpriteLayer(&boxLayer);
    if (starLayer != NULL)
        SWDisposeSpriteLayer(&starLayer);
    if (turretedShotLayer != NULL)
        SWDisposeSpriteLayer(&turretedShotLayer);
    if (gSpriteWorld != NULL) {
        if (gSpriteWorld->deadSpriteLayerP != NULL)
            SWDisposeSpriteLayer(&gSpriteWorld->deadSpriteLayerP);
        SWDisposeFrame(&gSpriteWorld->backFrameP);
        SWDisposeFrame(&gSpriteWorld->workFrameP);
        SWDisposeFrame(&gSpriteWorld->extraBackFrameP);
    }

    if (gSpriteWorld != NULL)
        DeallocAPointer(gSpriteWorld);
    SWExitSpriteWorld();

    DisposeGWorldContainer(&loadPort);
    DisposeGWorldContainer(&statusOffPort);
    if (tempRgn != NULL)
        DisposeRgn(tempRgn);

    DeallocAPointer(shipData);
    DeallocAPointer(shotData);
    DeallocAPointer(govtData);
    DeallocAPointer(dudeData);
    DeallocAPointer(beamData);
    DeallocAPointer(stellarData);
    DeallocAPointer(systemData);
    DeallocAPointer(shipClass);
    DeallocAPointer(weaponStats);
    DeallocAPointer(explodData);
    DeallocAPointer(explodType);
    DeallocAPointer(smokeData);
    DeallocAPointer(outfitSystem);
    DeallocAPointer(personData);
    DeallocAPointer(asteroidData);
    DeallocAPointer(disasterData);
    DeallocAPointer(nebulaData);
    DeallocAPointer(fleetData);
    DeallocAPointer(boxData);
    DeallocAPointer(podData);
    DeallocAPointer(junkData);
    DeallocAPointer(cronEvent);
    DeallocAPointer(rankData);
    DeallocAPointer(starData);
    DeallocAPointer(missionBit);
    DeallocAPointer(currentMissions);
    DeallocAPointer(currentMissionObjectives);
}

/* CheckSystem repeats its body */
// MAC: _changeWindowModes i386 0x0001b402 ppc 0x0001f480
void changeWindowModes(void)
{
    CGRect bounds;

    bounds = CGDisplayBounds(CGMainDisplayID());
    mainWindRect.top = bounds.origin.x; /* BUG: x and y are swapped; both are 0 on the main display */
    mainWindRect.left = bounds.origin.y;
    mainWindRect.bottom = bounds.size.height;
    mainWindRect.right = bounds.size.width;
}
#endif

#define LogAndReportError(text, kind, id, err) \
    (LogNumber(text, id), \
     ReportSpriteLoadError(kind, id, err))
#define LogAndReportCloneError(name, index, err) \
    (LogNumber("error cloning " name " sprite, #", index), \
     ReportSpriteLoadError(kSpriteError, 0, err))

// FUNCTION: EVNOVA 0x004ab980
// MAC: _SetupSpriteWorld i386 0x00021b3a ppc 0x00025fac
void SetupSpriteWorld(void)
{
    short i;
    short err;
#if TARGET_OS_MAC || NOVA_VER > 10006
    Str255 str;
#endif
    Rect windRect;
    RGBColor color;

    mBarHidden = 1;
    windRect = mainWindRect;
#ifdef CEFIX /* F14.18 */
    windRect.right -= ceStatusBarWidth;
#else
    windRect.right -= kStatusBarWidth;
#endif
    SetPortWindowPort((WindowRef)gWind);
    err = SWCreateSpriteWorldFromWindow(&gSpriteWorld, gWind, &windRect, &windRect, 0);
    if (err != noErr) {
        FadeScreenIn();
        NoteRuntimeError(str, kSpriteWorldAlert);
        ST_Close();
        ExitToShell();
    }
    if (useLegacyRenderingPipeline) {
        if (gSpriteWorld->pixelDepth != 8 && gSpriteWorld->pixelDepth != 16) {
            FadeScreenIn();
            NoteRuntimeError(str, kModeFailAlert);
            ST_Close();
            ExitToShell();
        }
    }

    SWCreateSpriteLayer(&starLayer);
    SWCreateSpriteLayer(&stellarLayer);
    SWCreateSpriteLayer(&asteroidLayer);
    SWCreateSpriteLayer(&disabledShipLayer);
    SWCreateSpriteLayer(&boxLayer);
    SWCreateSpriteLayer(&smokeLayer);
    SWCreateSpriteLayer(&shotLayer);
    SWCreateSpriteLayer(&guidedShotLayer);
    SWCreateSpriteLayer(&pointDefenseLayer);
    SWCreateSpriteLayer(&escortLayer);
    SWCreateSpriteLayer(&shipLayer);
    SWCreateSpriteLayer(&turretedShotLayer);
    SWCreateSpriteLayer(&explodLayer);
    SWCreateSpriteLayer(&targetLayer);

    SWAddSpriteLayer(gSpriteWorld, starLayer);
    SWAddSpriteLayer(gSpriteWorld, stellarLayer);
    SWAddSpriteLayer(gSpriteWorld, asteroidLayer);
    SWAddSpriteLayer(gSpriteWorld, disabledShipLayer);
    SWAddSpriteLayer(gSpriteWorld, boxLayer);
    SWAddSpriteLayer(gSpriteWorld, smokeLayer);
    SWAddSpriteLayer(gSpriteWorld, pointDefenseLayer);
    SWAddSpriteLayer(gSpriteWorld, guidedShotLayer);
    SWAddSpriteLayer(gSpriteWorld, shotLayer);
    SWAddSpriteLayer(gSpriteWorld, escortLayer);
    SWAddSpriteLayer(gSpriteWorld, shipLayer);
    SWAddSpriteLayer(gSpriteWorld, turretedShotLayer);
    SWAddSpriteLayer(gSpriteWorld, explodLayer);
    SWAddSpriteLayer(gSpriteWorld, targetLayer);

    SWSetLayerCallBack(stellarLayer, BeamDrawOffscreenCallback);
    SWSetLayerCallBack(targetLayer, BeamDrawCallback);
    SWSetSpriteWorldMaxFPS(gSpriteWorld, 0);
#if TARGET_API_MAC_CARBON
    SWSetSpriteWorldScreenDrawProc(gSpriteWorld, SWCopyBitsDrawProc);
#endif

    crashlog("creating scratch frames");
#if NOVA_VER > 10000
    windRect.top = 0;
    windRect.left = 0;
    windRect.right = (mainWindRect.right - mainWindRect.left) * 0.25;
    if (windRect.right < 200)
        windRect.right = 200;
    windRect.bottom = windRect.right;
#else
    SetRect(&windRect, 0, 0, 200, 200);
#endif
    SWCreateFrame(GetGDevice(), &floatingMapFrame, &windRect, gSpriteWorld->pixelDepth, 1);
    SWLockFrame(floatingMapFrame);
#if NOVA_VER > 10000
    floatingMapRect = windRect;
#else
    SetRect(&floatingMapRect, 0, 0, 200, 200);
#endif
#ifdef CEFIX /* F14.19 */
    OffsetRect(&floatingMapRect,
            GetCWindowPortRect(gWind)->right - GetCWindowPortRect(gWind)->left
            - (windRect.right - windRect.left + ceStatusBarWidth + 16), 150);
#elif NOVA_VER > 10000
    OffsetRect(&floatingMapRect,
            GetCWindowPortRect((WindowRef)gWind)->right - GetCWindowPortRect((WindowRef)gWind)->left
            - (windRect.right - windRect.left + 210), 150);
#else
    OffsetRect(&floatingMapRect,
            GetCWindowPortRect((WindowRef)gWind)->right - GetCWindowPortRect((WindowRef)gWind)->left
            - 410, 150);
#endif
#ifdef CEFIX /* F12.79 */
    SetRect(&windRect, 0, 0, CE_Scale(160), CE_Scale(120));
#else
    SetRect(&windRect, 0, 0, 160, 120);
#endif
    SWCreateFrame(GetGDevice(), &floatingEscortMenuFrame, &windRect, gSpriteWorld->pixelDepth, 1);
    SWLockFrame(floatingEscortMenuFrame);
    escortMenuRect = floatingEscortMenuFrame->frameRect;
    OffsetRect(&escortMenuRect, -escortMenuRect.left, -escortMenuRect.top);
    OffsetRect(&escortMenuRect, 15, 150);

    color.red = color.green = color.blue = 0;
    SWSetBackgroundColor(gSpriteWorld, &color);
#if TARGET_OS_MAC
    BlitPixieDitherInit();
#endif
    SWSetPostEraseCallBack(gSpriteWorld, PostEraseCallback);
    SWSetPostDrawCallBack(gSpriteWorld, PostDrawCallback);
    SWSetSpriteWorldMaxFPS(gSpriteWorld, 0);
    SWLockSpriteWorld(gSpriteWorld);
    SWSetPortToWindow(gSpriteWorld);
    ForeColor(blackColor);
    PaintRect(GetCWindowPortRect((WindowRef)gWind));

    spriteClipRect = windRect;
    spriteClipRect.top -= 75;
    spriteClipRect.left -= 75;

    for (i = 0; i < kMaxShipTypes; i++) {
        masterShipSprite[i] = 0;
        masterShipGlowSprite[i] = 0;
        masterShipLightSprite[i] = 0;
        masterShipWeaponSprite[i] = 0;
        masterShipAltSprite[i] = 0;
        masterShipShieldSprite[i] = 0;
    }
    for (i = 0; i < kMasterStellarSprites; i++)
        masterStellarSprite[i] = 0;
    for (i = 0; i < kMaxExplodTypes; i++)
        masterExplodSprite[i] = 0;
    for (i = 0; i < kMaxWeapTypes; i++)
        masterShotSprite[i] = 0;

#ifdef CEFIX /* F25.01 */
    err = InitParticles(100000, 0);
#else
    err = InitParticles(1024, 0);
#endif
    if (err != noErr)
        EV_ASSERT_FAIL("Setup.c", 307, 583);
    SWSetPortToBackground(gSpriteWorld);
    if (gSpriteWorld->pixelDepth == 8) {
        err = Construct8BitAlphaTable();
        if (err != noErr) {
            LogAndReportError("error loading color table, ID ", kAlphaTableError, kFirstResourceID, err);
            ExitToShell();
        }
    }
}

// FUNCTION: EVNOVA 0x004ac380
// MAC: _SetupWind i386 0x0001b462 ppc 0x0001f524
void SetupWind(void)
{
#if TARGET_OS_MAC
    Rect bounds;
#if NOVA_VER > 10010
    int32_t window;
#elif TARGET_API_MAC_CARBON
    short width, height;
#endif
#if NOVA_VER <= 10000
    Str255 msg;
#endif

    fullScreenRestore = NULL;
#if NOVA_VER <= 10000
    if (mainWindRect.right - mainWindRect.left < kMinWidth
            || mainWindRect.bottom - mainWindRect.top < kMinHeight) {
        GetIndString(msg, kRuntimeErrorStrList, kSmallScreenAlert);
        if (!EVYesNoDialog(msg))
            ExitToShell();
    }
#endif
    if (settings.windowed) {
        bounds = mainWindRect;
        if (mainWindRect.right - mainWindRect.left > 832
                && mainWindRect.bottom - mainWindRect.top > 624)
            SetRect(&mainWindRect, 0, 0, 832, 604);
        else if (mainWindRect.right - mainWindRect.left > 800
                && mainWindRect.bottom - mainWindRect.top > 600)
            SetRect(&mainWindRect, 0, 0, 800, 580);
        else {
            mainWindRect.left += 5;
            mainWindRect.right -= 5;
            mainWindRect.top += 45;
            mainWindRect.bottom -= 5;
        }
        bounds.top += 20;
        CenterRect(&mainWindRect, &bounds);
        if (mainWindRect.bottom - mainWindRect.top < 600)
            OffsetRect(&mainWindRect, 0, 8);
#if !TARGET_API_MAC_CARBON
        gWind = (CWindowPtr)NewCWindow(NULL, &mainWindRect, "\pEV Nova", false, documentProc, NULL, true, -1);
#else
        CreateNewWindow(kDocumentWindowClass, kWindowCloseBoxAttribute, &mainWindRect, &gWind);
#if NOVA_VER > 10010
        window = QDGetNativeWindowFromPort(GetWindowPort(gWind));
        CGSSetWindowDepthLimit(_CGSDefaultConnection(), window, 3);
        CGSSetWindowDepth(_CGSDefaultConnection(), window, 3);
#endif
        SetWTitle(gWind, "\pEV Nova");
#endif
        OffsetRect(&mainWindRect, -mainWindRect.left, -mainWindRect.top);
    } else {
#if NOVA_VER > 10010
        bounds = mainWindRect;
        CreateNewWindow(kPlainWindowClass, kWindowNoAttributes, &mainWindRect, &gWind);
        window = QDGetNativeWindowFromPort(GetWindowPort(gWind));
        CGSSetWindowDepthLimit(_CGSDefaultConnection(), window, 3);
        CGSSetWindowDepth(_CGSDefaultConnection(), window, 3);
#elif TARGET_API_MAC_CARBON
        CreateNewWindow(kPlainWindowClass, kWindowNoAttributes, &mainWindRect, &gWind);
        height = width = 0;
        BeginFullScreen(&fullScreenRestore, NULL, &width, &height, NULL, &rgbBlack, 0);
#else
        gWind = (CWindowPtr)NewCWindow(NULL, &mainWindRect, "\pEV Nova", false, plainDBox, NULL, true, -1);
#endif
    }
#if NOVA_VER <= 10010
    crashlog_print("main window rect: ("); /* BUG: bounds is unset when full screen */
    crashlog_print_num(bounds.left);
    crashlog_print(", ");
    crashlog_print_num(bounds.top);
    crashlog_print(", ");
    crashlog_print_num(bounds.right);
    crashlog_print(", ");
    crashlog_print_num(bounds.bottom);
    crashlog_print(")\n");
#endif
    ShowWindowNoFlash((WindowRef)gWind);
    SetPort((GrafPtr)GetCWindowGrafPort((WindowRef)gWind));
    ForeColor(blackColor);
    PaintRect(GetCWindowPortRect((WindowRef)gWind));
    SelectWindow((WindowRef)gWind);
    BringToFront((WindowRef)gWind);
    if (!useLegacyRenderingPipeline)
        QDFlushPortBuffer(GetCWindowGrafPort(gWind), NULL);
    if (settings.windowed == 0) {
        HideTheMenuBar();
        mBarHidden = 1;
    }
    screenCenter.h = (GetCWindowPortRect((WindowRef)gWind)->right
            - GetCWindowPortRect((WindowRef)gWind)->left - kStatusBarWidth) * 0.5;
    screenCenter.v = (GetCWindowPortRect((WindowRef)gWind)->bottom
            - GetCWindowPortRect((WindowRef)gWind)->top) * 0.5;
#else
    Rect bounds;

    fullScreenRestore = NULL;
    gWind = OpenGamePort(&mainWindRect, PStrLiteral("EV Nova"));
    bounds = mainWindRect;
    crashlog_print("main window rect: (");
    crashlog_print_num(bounds.left);
    crashlog_print(", ");
    crashlog_print_num(bounds.top);
    crashlog_print(", ");
    crashlog_print_num(bounds.right);
    crashlog_print(", ");
    crashlog_print_num(bounds.bottom);
    crashlog_print(")\n");
    (ShowWindowNoFlash)(gWind); /* in brackets: the function, past macport.h's empty macro */
    SetPortWindowPort(gWind);
    ForeColor(blackColor);
    PaintRect(GetCWindowPortRect(gWind));
#if NOVA_VER <= 10006
    (SelectWindow)(gWind);
    (BringToFront)(gWind);
#endif
    if (settings.windowed == 0) {
        HideTheMenuBar();
        mBarHidden = 1;
    }
#ifdef CEFIX /* F14.20 */
    screenCenter.h = (GetCWindowPortRect(gWind)->right - GetCWindowPortRect(gWind)->left - ceStatusBarWidth)
            * 0.5;
#else
    screenCenter.h = (GetCWindowPortRect(gWind)->right - GetCWindowPortRect(gWind)->left - kStatusBarWidth)
            * 0.5;
#endif
    screenCenter.v = (GetCWindowPortRect(gWind)->bottom - GetCWindowPortRect(gWind)->top) * 0.5;
#endif
}

#define AllocFailed(var) (!(void *)(var))

// FUNCTION: EVNOVA 0x004ac560
// MAC: _InitArrays i386 0x0001b796 ppc 0x0001f8b4
void InitArrays(void)
{
#if TARGET_OS_MAC
    Str255 msg;
    Str255 num;
#endif

    shipData = (ShipObj *)AllocAPointer(sizeof(ShipObj) * kMaxShips);
    if (AllocFailed(shipData))
        EV_ASSERT_FAIL("Setup.c", 438, 747);
    stellarData = (SpobRecord *)AllocAPointer(sizeof(SpobRecord) * kMaxStellars);
    if (AllocFailed(stellarData))
        EV_ASSERT_FAIL("Setup.c", 439, 748);
    systemData = (SystRecord *)AllocAPointer(sizeof(SystRecord) * kMaxSystems);
    if (AllocFailed(systemData))
        EV_ASSERT_FAIL("Setup.c", 440, 749);
    shipClass = (ShipRec *)AllocAPointer(sizeof(ShipRec) * kMaxShipTypes);
    if (AllocFailed(shipClass))
        EV_ASSERT_FAIL("Setup.c", 441, 750);
    weaponStats = (WeapRecord *)AllocAPointer(sizeof(WeapRecord) * kMaxWeapTypes);
    if (AllocFailed(weaponStats))
        EV_ASSERT_FAIL("Setup.c", 442, 751);
    explodData = (BoomSlot *)AllocAPointer(sizeof(BoomSlot) * kMaxExplods);
    if (AllocFailed(explodData))
        EV_ASSERT_FAIL("Setup.c", 443, 752);
    explodType = (BoomRecord *)AllocAPointer(sizeof(BoomRecord) * kMaxExplodTypes);
    if (AllocFailed(explodType))
        EV_ASSERT_FAIL("Setup.c", 444, 753);
    smokeData = (SmokeSlot *)AllocAPointer(sizeof(SmokeSlot) * kMaxSmoke);
    if (AllocFailed(smokeData))
        EV_ASSERT_FAIL("Setup.c", 445, 754);
    beamData = (BeamRecord *)AllocAPointer(sizeof(BeamRecord) * kMaxBeams);
    if (AllocFailed(beamData))
        EV_ASSERT_FAIL("Setup.c", 446, 755);
    outfitSystem = (OutfRecord *)AllocAPointer(sizeof(OutfRecord) * kMaxOutfits);
    if (AllocFailed(outfitSystem))
        EV_ASSERT_FAIL("Setup.c", 447, 756);
    dudeData = (DudeRecord *)AllocAPointer(sizeof(DudeRecord) * kMaxDudes);
    if (AllocFailed(dudeData))
        EV_ASSERT_FAIL("Setup.c", 448, 757);
    govtData = (GovtRecord *)AllocAPointer(sizeof(GovtRecord) * kMaxGovts);
    if (AllocFailed(govtData))
        EV_ASSERT_FAIL("Setup.c", 449, 758);
    personData = (PersRecord *)AllocAPointer(sizeof(PersRecord) * kMaxPersons);
    if (AllocFailed(personData))
        EV_ASSERT_FAIL("Setup.c", 450, 759);
    asteroidData = (AsteroidObj *)AllocAPointer(sizeof(AsteroidObj) * kMaxAsteroids);
    if (AllocFailed(asteroidData))
        EV_ASSERT_FAIL("Setup.c", 451, 760);
    disasterData = (OopsRecord *)AllocAPointer(sizeof(OopsRecord) * kMaxDisasters);
    if (AllocFailed(disasterData))
        EV_ASSERT_FAIL("Setup.c", 452, 761);
    nebulaData = (NebuRecord *)AllocAPointer(sizeof(NebuRecord) * kMaxNebulae);
    if (AllocFailed(nebulaData))
        EV_ASSERT_FAIL("Setup.c", 453, 762);
    fleetData = (FletRecord *)AllocAPointer(sizeof(FletRecord) * kMaxFleets);
    if (AllocFailed(fleetData))
        EV_ASSERT_FAIL("Setup.c", 454, 763);
    boxData = (BoxObj *)AllocAPointer(sizeof(BoxObj) * kMaxBoxes);
    if (AllocFailed(boxData))
        EV_ASSERT_FAIL("Setup.c", 455, 764);
    podData = (PodObj *)AllocAPointer(sizeof(PodObj) * kMaxPods);
    if (AllocFailed(podData))
        EV_ASSERT_FAIL("Setup.c", 456, 765);
    shotData = (ShotObj *)AllocAPointer(sizeof(ShotObj) * kMaxShots);
    if (AllocFailed(shotData))
        EV_ASSERT_FAIL("Setup.c", 457, 766);
    junkData = (JunkRecord *)AllocAPointer(sizeof(JunkRecord) * kMaxJunks);
    if (AllocFailed(junkData))
        EV_ASSERT_FAIL("Setup.c", 458, 767);
    cronEvent = (CronRecord *)AllocAPointer(sizeof(CronRecord) * kMaxCrons);
    if (AllocFailed(cronEvent))
        EV_ASSERT_FAIL("Setup.c", 459, 768);
    rankData = (RankRecord *)AllocAPointer(sizeof(RankRecord) * kMaxRanks);
    if (AllocFailed(rankData))
        EV_ASSERT_FAIL("Setup.c", 460, 769);
    starData = (StarSlot *)AllocAPointer(sizeof(StarSlot) * kMaxStars);
    if (AllocFailed(starData))
        EV_ASSERT_FAIL("Setup.c", 461, 770);
    missionBit = (Boolean *)AllocAPointer(sizeof(Boolean) * kMaxMissionBits);
    if (AllocFailed(missionBit))
        EV_ASSERT_FAIL("Setup.c", 462, 771);
    currentMissions = (MissionRecord *)AllocAPointer(sizeof(MissionRecord) * kMaxActiveMissions);
    if (AllocFailed(currentMissions))
        EV_ASSERT_FAIL("Setup.c", 463, 772);
    currentMissionObjectives = (MissionState *)AllocAPointer(sizeof(MissionState) * kMaxActiveMissions);
    if (AllocFailed(currentMissionObjectives))
        EV_ASSERT_FAIL("Setup.c", 464, 773);
#if TARGET_OS_MAC
    if (EVBugResourceFieldTest(kEBugShowStack)) {
        strcpy((char *)msg, "After creating arrays, stackspace is ");
        NumToString(StackSpace(), num);
        PtoCstr(num);
        strcat((char *)msg, (char *)num);
        strcat((char *)msg, " bytes");
        CtoPstr((char *)msg);
        DebugStr(msg);
    }
#endif
}

// FUNCTION: EVNOVA 0x004ac950
// MAC: _InitOffscreen i386 0x0001bd21 ppc 0x0001fe24
void InitOffscreen(void)
{
#if TARGET_OS_MAC || NOVA_VER > 10006
    unsigned char msg[256];
#endif
    Rect r;

    CopyRect(&r, GetCWindowPortRect((WindowRef)gWind));
    OffsetRect(&r, -r.left, -r.top);
    CreateGWorldContainer(&loadPort, GetMainDevice(), 0, &r);
    if (loadPort.world == NULL) {
        HideWindow((WindowRef)gWind);
        ShowTheMenuBar();
        ShowTheCursor();
        FadeScreenIn();
        NoteRuntimeError(msg, kNoMemoryAlert);
        ST_Close();
        ExitToShell();
    }
#ifdef CEFIX /* F14.21 */
    r.right = r.left + ceStatusBarWidth;
#else
    r.right = r.left + kStatusBarWidth;
#endif
    CreateGWorldContainer(&statusOffPort, GetMainDevice(), 0, &r);
    if (statusOffPort.world == NULL) {
        HideWindow((WindowRef)gWind);
        ShowTheMenuBar();
        ShowTheCursor();
        FadeScreenIn();
        NoteRuntimeError(msg, kNoMemoryAlert);
        ST_Close();
        ExitToShell();
    }
    SWSetPortToWindow(gSpriteWorld);
}

#define kVoiceClipsMax       9
#define kDefaultLoopTicks    350
#define kFirstBeepID         150
#define kFirstShotID         200
#define kFirstExplodID       300
#define kHighPriority        32000

/* 1.1.1 logs no shutdown steps */
#if NOVA_VER > 10010
#define ByeLog(s)
#else
#define ByeLog(s) crashlog(s)
#endif

// FUNCTION: EVNOVA 0x004acac0
// MAC: _Bye i386 0x00024b6b ppc 0x00029044
void Bye(void)
{
    short i;
    short j;

    ByeLog("doing cleanup");
    DisposeIntroProgressBar();
    FlushEvents(everyEvent - diskMask, 0);
#if NOVA_VER > 10010
    CancelMusicThread();
#endif

    ByeLog("disposing sounds");
    ST_HaltSound(0);
    if (warpUpSnd[0] != NULL)
        ST_DisposeSound(warpUpSnd[0]);
    if (warpUpSnd[1] != NULL)
        ST_DisposeSound(warpUpSnd[1]);
    if (warpOutSnd != NULL)
        ST_DisposeSound(warpOutSnd);
    for (i = 0; i <= kBeepSounds - 1; i++) {
        if (beepSnd[i] != NULL)
            ST_DisposeSound(beepSnd[i]);
    }
    for (i = 0; i < kShotSounds; i++) {
        if (shotSnd[i] != NULL)
            ST_DisposeSound(shotSnd[i]);
    }
    for (i = 0; i < kMaxExplodTypes; i++) {
        if (explodSnd[i] != NULL)
            ST_DisposeSound(explodSnd[i]);
    }
    if (redAlertSnd != NULL)
        ST_DisposeSound(redAlertSnd);
    if (klaxxonSnd != NULL)
        ST_DisposeSound(klaxxonSnd);
    if (escapePodSnd != NULL)
        ST_DisposeSound(escapePodSnd);
    if (cloakSnd[0] != NULL)
        ST_DisposeSound(cloakSnd[0]);
    if (cloakSnd[1] != NULL)
        ST_DisposeSound(cloakSnd[1]);
    if (hardDockSnd != NULL)
        ST_DisposeSound(hardDockSnd);
    if (clickSnd != NULL)
        ST_DisposeSound(clickSnd);
    if (missionSnd != NULL)
        ST_DisposeSound(missionSnd);
    if (voiceSnd != NULL)
        ST_DisposeSound(voiceSnd);

    ByeLog("disposing buttons");
    SetPortWindowPort((WindowRef)gWind);
    DisposeButtons();
    ShowTheMenuBar();

    ByeLog("disposing sprites");
    for (i = 0; i < kMaxShips; i++) {
        if (shipData[i].sprite)
            DisposeClonedSprite(&shipData[i].sprite);
        if (shipData[i].altSprite)
            DisposeClonedSprite(&shipData[i].altSprite);
        if (shipData[i].glowSprite)
            DisposeClonedSprite(&shipData[i].glowSprite);
        if (shipData[i].lightSprite)
            DisposeClonedSprite(&shipData[i].lightSprite);
        if (shipData[i].weapSprite)
            DisposeClonedSprite(&shipData[i].weapSprite);
        if (shipData[i].shieldSprite)
            DisposeClonedSprite(&shipData[i].shieldSprite);
    }
    for (i = 0; i < kMaxPods; i++) {
        if (podData[i].sprite)
            DisposeClonedSprite(&podData[i].sprite);
    }
    for (i = 0; i < kMaxShipTypes; i++) {
        if (masterShipSprite[i])
            SWDisposeSprite(&masterShipSprite[i]);
        if (masterShipGlowSprite[i])
            SWDisposeSprite(&masterShipGlowSprite[i]);
        if (masterShipLightSprite[i])
            SWDisposeSprite(&masterShipLightSprite[i]);
        if (masterShipWeaponSprite[i])
            SWDisposeSprite(&masterShipWeaponSprite[i]);
        if (masterShipAltSprite[i])
            SWDisposeSprite(&masterShipAltSprite[i]);
        if (masterShipShieldSprite[i])
            SWDisposeSprite(&masterShipShieldSprite[i]);
        if (shipClass[i].frameAngles != NULL)
            DeallocAPointer(shipClass[i].frameAngles);
    }
    for (i = 0; i < kStellarSprites; i++) {
        if (stellarSprite[i] != NULL)
            DeallocAPointer(stellarSprite[i]);
    }
    for (i = 0; i < kMasterStellarSprites; i++) {
        if (masterStellarSprite[i] != NULL) {
            if (masterStellarSprite[i]->frameArray != NULL) {
                for (j = 0; j < masterStellarSprite[i]->numFrames; j++) {
                    DeallocAPointer(masterStellarSprite[i]->frameArray[j]);
                    masterStellarSprite[i]->frameArray[j] = NULL;
                }
                masterStellarSprite[i]->numFrames = 0;
                DeallocAPointer(masterStellarSprite[i]->frameArray);
                masterStellarSprite[i]->frameArray = NULL;
            }
            SWDisposeSprite(&masterStellarSprite[i]);
        }
    }
    for (i = 0; i < kMaxExplods; i++) {
        if (explodData[i].sprite)
            DisposeClonedSprite(&explodData[i].sprite);
    }
    for (i = 0; i < kMaxExplodTypes; i++) {
        if (masterExplodSprite[i])
            SWDisposeSprite(&masterExplodSprite[i]);
    }
    for (i = 0; i < kMaxShots; i++) {
        if (shotData[i].sprite)
            DisposeClonedSprite(&shotData[i].sprite);
    }
    for (i = 0; i < kMaxWeapTypes; i++) {
        if (masterShotSprite[i])
            SWDisposeSprite(&masterShotSprite[i]);
    }
    for (i = 0; i < kMaxSmoke; i++) {
        if (smokeData[i].sprite)
            DisposeClonedSprite(&smokeData[i].sprite);
    }
    for (i = 0; i < kMaxSmokeSets; i++) {
        if (masterSmokeSprite[i])
            SWDisposeSprite(&masterSmokeSprite[i]);
    }
    for (i = 0; i < kMaxAsteroids; i++) {
        if (asteroidData[i].sprite)
            DisposeClonedSprite(&asteroidData[i].sprite);
    }
    for (i = 0; i < kMaxRoidTypes; i++) {
        if (masterAsteroidSprite[i])
            SWDisposeSprite(&masterAsteroidSprite[i]);
    }
    for (i = 0; i < kMainButtons; i++) {
        if (menuButtonSprite[i])
            SWDisposeSprite(&menuButtonSprite[i]);
    }
    if (menuRolloverSprite != NULL)
        SWDisposeSprite(&menuRolloverSprite);
    for (i = 0; i < kMaxBoxes; i++) {
        if (boxData[i].sprite)
            DisposeClonedSprite(&boxData[i].sprite);
    }
    for (i = 0; i < kBoxSprites; i++) {
        if (masterBoxSprite[i])
            SWDisposeSprite(&masterBoxSprite[i]);
    }
    for (i = 0; i < kMaxStars; i++) {
        if (starData[i].sprite)
            DisposeClonedSprite(&starData[i].sprite);
    }
    if (masterStarSprite != NULL)
        SWDisposeSprite(&masterStarSprite);
    if (alertSprite != NULL)
        SWDisposeSprite(&alertSprite);
    if (doubleTimeSprite != NULL)
        SWDisposeSprite(&doubleTimeSprite);
    if (cursorSprite != NULL)
        SWDisposeSprite(&cursorSprite);
    for (i = 0; i < kMaxNavTargets; i++) {
        if (navTargetSprite[i])
            DisposeClonedSprite(&navTargetSprite[i]);
    }
    for (i = 0; i < kMaxNavTargets; i++) {
        if (weapTargetSprite[i])
            DisposeClonedSprite(&weapTargetSprite[i]);
    }
    if (masterNavTargetSprite != NULL)
        SWDisposeSprite(&masterNavTargetSprite);
    if (masterWeapTargetSprite != NULL)
        SWDisposeSprite(&masterWeapTargetSprite);
    if (redMapArrow != NULL)
        DisposeCIcon(redMapArrow);
    if (greenMapArrow != NULL)
        DisposeCIcon(greenMapArrow);

    ByeLog("disposing particles");
    DisposeParticles();
    SWDisposeFrame(&floatingMapFrame);
    SWDisposeFrame(&floatingEscortMenuFrame);

    ByeLog("disposing patterns & picts");
    if (gSpriteWorld->pixelDepth == 8)
        Dispose8BitAlphaTable();
    for (i = 0; i < kRadarStaticFrames; i++) {
        if (staticPat[i] != NULL)
            DisposePixPat(staticPat[i]);
    }
    for (i = 0; i < kMaxShipTypes; i++) {
        if (targetInfoPic[i] != NULL) {
            QDReleaseResource(targetInfoPic[i]);
#if NOVA_VER > 10008
            targetInfoPic[i] = NULL;
#endif
        }
    }

    ByeLog("disposing sprite layers");
    if (shipLayer != NULL)
        SWDisposeSpriteLayer(&shipLayer);
    if (stellarLayer != NULL)
        SWDisposeSpriteLayer(&stellarLayer);
    if (explodLayer != NULL)
        SWDisposeSpriteLayer(&explodLayer);
    if (shotLayer != NULL)
        SWDisposeSpriteLayer(&shotLayer);
    if (guidedShotLayer != NULL)
        SWDisposeSpriteLayer(&guidedShotLayer);
    if (pointDefenseLayer != NULL)
        SWDisposeSpriteLayer(&pointDefenseLayer);
    if (targetLayer != NULL)
        SWDisposeSpriteLayer(&targetLayer);
    if (asteroidLayer != NULL)
        SWDisposeSpriteLayer(&asteroidLayer);
    if (smokeLayer != NULL)
        SWDisposeSpriteLayer(&smokeLayer);
    if (disabledShipLayer != NULL)
        SWDisposeSpriteLayer(&disabledShipLayer);
    if (escortLayer != NULL)
        SWDisposeSpriteLayer(&escortLayer);
    if (boxLayer != NULL)
        SWDisposeSpriteLayer(&boxLayer);
    if (starLayer != NULL)
        SWDisposeSpriteLayer(&starLayer);
    if (turretedShotLayer != NULL)
        SWDisposeSpriteLayer(&turretedShotLayer);
    if (gSpriteWorld != NULL) {
        if (gSpriteWorld->deadSpriteLayerP != NULL)
            SWDisposeSpriteLayer(&gSpriteWorld->deadSpriteLayerP);
        SWDisposeFrame(&gSpriteWorld->backFrameP);
        SWDisposeFrame(&gSpriteWorld->workFrameP);
        SWDisposeFrame(&gSpriteWorld->extraBackFrameP);
#if NOVA_VER <= 10010
        SWDisposeWindowFrame(&gSpriteWorld->windowFrameP);
#endif
    }

    ByeLog("disposing sprite world");
    if (gSpriteWorld != NULL)
        DeallocAPointer(gSpriteWorld);
    SWExitSpriteWorld();

    ByeLog("disposing offscreen buffers");
    DisposeGWorldContainer(&loadPort);
    DisposeGWorldContainer(&statusOffPort);
#if TARGET_OS_MAC
    if (tempRgn != NULL)
        DisposeRgn(tempRgn);
#endif

    ByeLog("disposing array pointers");
    DeallocAPointer(shipData);
    DeallocAPointer(shotData);
    DeallocAPointer(govtData);
    DeallocAPointer(dudeData);
    DeallocAPointer(beamData);
    DeallocAPointer(stellarData);
    DeallocAPointer(systemData);
    DeallocAPointer(shipClass);
    DeallocAPointer(weaponStats);
    DeallocAPointer(explodData);
    DeallocAPointer(explodType);
    DeallocAPointer(smokeData);
    DeallocAPointer(outfitSystem);
    DeallocAPointer(personData);
    DeallocAPointer(asteroidData);
    DeallocAPointer(disasterData);
    DeallocAPointer(nebulaData);
    DeallocAPointer(fleetData);
    DeallocAPointer(boxData);
    DeallocAPointer(podData);
    DeallocAPointer(junkData);
    DeallocAPointer(cronEvent);
    DeallocAPointer(rankData);
    DeallocAPointer(starData);
    DeallocAPointer(missionBit);
    DeallocAPointer(currentMissions);
    DeallocAPointer(currentMissionObjectives);

    ByeLog("disposing dialog buffer");
    DisposeDialogs();
#if TARGET_API_MAC_CARBON
    if (fullScreenRestore != NULL)
        EndFullScreen(fullScreenRestore, 0);
#endif

#if !TARGET_API_MAC_CARBON
    ByeLog("disposing window");
#endif
    HideWindow((WindowRef)gWind);
#if TARGET_OS_MAC && !TARGET_API_MAC_CARBON
    CloseWindow((WindowRef)gWind);
#else
    DisposeWindow(gWind);
#endif
    gWind = NULL;

    ByeLog("closing QuickTime");
    ExitMovies();

    ByeLog("carbon cleanup");
#if TARGET_OS_MAC
    CarbonHackCleanup();
    ShowCursor();
#else
    ShowTheCursor();
#endif
#if NOVA_VER > 10010
    FadeScreenIn();
#endif

#if TARGET_API_MAC_CARBON && NOVA_VER <= 10010
    ByeLog("closing RezLib");
    if (gScreenRef != kNoScreen) {
        FadeToGamma(gScreenRef, &gOrigGamma, 0.1f);
        DisposeScreenRef(gScreenRef);
    }
#else
    ByeLog("closing MT");
#endif
#if TARGET_OS_MAC && !TARGET_API_MAC_CARBON
    FadeScreenIn();
    DisposeGammaTools();
#endif

    ByeLog("closing other tools");
    ST_Close();
    RT3_Close();
    IT_Close();
    DT_Close();
    FT_Close();
    PlatformClose();
#if NOVA_VER > 10010
    free(novaSupportFolder);
#else
#if !TARGET_API_MAC_CARBON
    crashlog("showing control strip");
    RestoreControlStrip();
#endif
    crashlog("clean exit");
    crashlog("\n\n- end of log -");
    crashlog_close();
    ExitToShell();
#endif
}

// FUNCTION: EVNOVA 0x004ad7c0
// MAC: _InitColors i386 0x0001be73 ppc 0x0001ff78
void InitColors(void)
{
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    bkgndGreen.red = 0;
    bkgndGreen.blue = 0;
    bkgndGreen.green = 0x2200;
    dimGreen.red = 0;
    dimGreen.blue = 0;
    dimGreen.green = 0x9900;
    dimmerGreen.red = 0;
    dimmerGreen.blue = 0;
    dimmerGreen.green = 0x6666;
    brightGreen.red = brightGreen.blue = 0;
    brightGreen.green = 0xffff;
    rgbWhite.red = rgbWhite.green = rgbWhite.blue = 0xffff;
    rgbDarkGrey.red = rgbDarkGrey.green = rgbDarkGrey.blue = 0x4000;
    rgbRealDarkGrey.red = rgbRealDarkGrey.green = rgbRealDarkGrey.blue = 0xfa0;
    SetRGB(rgbMedGrey, 0x8000, 0x8000, 0x8000);
    SetRGB(rgbLessDarkGrey, 0x4e20, 0x4e20, 0x4e20);
    SetRGB(rgbLightGrey, 0xc000, 0xc000, 0xc000);
    SetRGB(rgbRealDarkBlue, 0, 0, 0x428f);
    SetRGB(rgbBlack, 0, 0, 0);
    rgbRed.red = 0xffff;
    rgbRed.green = rgbRed.blue = 0;
    SetRGB(rgbCyan, 0, 0xffff, 0xffff);
#else
    bkgndGreen.red = bkgndGreen.blue = 0;
    bkgndGreen.green = 0x2200;
    dimGreen.red = dimGreen.blue = 0;
    dimGreen.green = 0x9900;
    dimmerGreen.red = dimmerGreen.blue = 0;
    dimmerGreen.green = 0x6666;
    brightGreen.red = brightGreen.blue = 0;
    brightGreen.green = 0xffff;
    rgbWhite.red = rgbWhite.green = rgbWhite.blue = 0xffff;
    rgbDarkGrey.red = rgbDarkGrey.green = rgbDarkGrey.blue = 0x4000;
    rgbRealDarkGrey.red = rgbRealDarkGrey.green = rgbRealDarkGrey.blue = 0xfa0;
    rgbMedGrey.red = rgbMedGrey.green = rgbMedGrey.blue = 0x8000;
#if NOVA_VER > 10000
    rgbLessDarkGrey.red = rgbLessDarkGrey.green = rgbLessDarkGrey.blue = 0x4e20;
#endif
    rgbLightGrey.red = rgbLightGrey.green = rgbLightGrey.blue = 0xc000;
    rgbRealDarkBlue.red = rgbRealDarkBlue.green = 0;
    rgbRealDarkBlue.blue = 0x428f;
    rgbBlack.red = rgbBlack.green = rgbBlack.blue = 0;
#endif
}

// FUNCTION: EVNOVA 0x004ad960
// MAC: _LoadSprites i386 0x00020541 ppc 0x00024ca0
void LoadSprites(void)
{
    short spriteID, maskID;
    short xSize, ySize;
    short xTiles, yTiles;
    short err;
    short i;
    short savedResFile;

#if NOVA_VER <= 10001
    spriteResFile = CurResFile();
    oldResFile = spriteResFile;
#endif
    savedResFile = 0;
    for (i = 0; i < kMaxWeapTypes; i++) {
        if (GetSpriteInfo(i + kShotSpinBase, &spriteID, &maskID, &xSize, &ySize, &xTiles, &yTiles)) {
            if (ResourceExists((gSpriteWorld->pixelDepth == 16) ? kRLEDResType : kRLE8ResType, spriteID)) {
                err = SWCreateSpriteFromRLEResource(&masterShotSprite[i], NULL, spriteID, xTiles * yTiles, 0);
                if (err != noErr)
                    LogAndReportError("error loading sprite from RLE resource, " kSpinTypeName " ID ",
                                      kRLELoadError, i + kShotSpinBase, err);
            } else {
                err = SWCreateSpriteFromSinglePictXY(gSpriteWorld, &masterShotSprite[i], NULL, spriteID,
                                                     maskID, xSize, ySize, 0, 0, 0, 1);
                if (err != noErr)
                    LogAndReportError("error loading sprite from PICT resource, " kSpinTypeName " ID ",
                                      kPictLoadError, i + kShotSpinBase, err);
                SWLockSprite(masterShotSprite[i]);
                err = ConvertSpriteToRLE(masterShotSprite[i]);
                if (err != noErr)
                    LogAndReportError("error converting sprite to RLE, " kSpinTypeName " ID ",
                                      kRLEConvertError, i + kShotSpinBase, err);
                masterShotSprite[i]->numFrames = xTiles * yTiles;
            }
            IterateInGameEventLoop(1);
        }
    }

    for (i = 0; i < kMaxExplodTypes; i++) {
        if (GetSpriteInfo(i + kExplodSpinBase, &spriteID, &maskID, &xSize, &ySize, &xTiles, &yTiles)) {
            if (ResourceExists((gSpriteWorld->pixelDepth == 16) ? kRLEDResType : kRLE8ResType, spriteID)) {
                err = SWCreateSpriteFromRLEResource(&masterExplodSprite[i], NULL, spriteID, xTiles * yTiles,
                                                    0);
                if (err != noErr)
                    LogAndReportError("error loading sprite from RLE, " kSpinTypeName " ID ",
                                      kRLELoadError, i + kExplodSpinBase, err);
            } else {
                err = SWCreateSpriteFromSinglePictXY(gSpriteWorld, &masterExplodSprite[i], NULL, spriteID,
                                                     maskID, xSize, ySize, 0, 0, 0, 1);
                if (err != noErr)
                    LogAndReportError("error loading sprite from PICT, " kSpinTypeName " ID ",
                                      kPictLoadError, i + kExplodSpinBase, err);
                SWLockSprite(masterExplodSprite[i]);
                err = ConvertSpriteToRLE(masterExplodSprite[i]);
                if (err != noErr)
                    LogAndReportError("error converting sprite to RLE, " kSpinTypeName " ID ",
                                      kRLEConvertError, i + kExplodSpinBase, err);
                masterExplodSprite[i]->numFrames = xTiles * yTiles;
            }
            IterateInGameEventLoop(1);
        }
    }

    for (i = 0; i < kBoxSprites; i++) {
        if (GetSpriteInfo(i + kBoxSpinBase, &spriteID, &maskID, &xSize, &ySize, &xTiles, &yTiles)) {
            masterBoxSprite[i] = 0;
            if (ResourceExists((gSpriteWorld->pixelDepth == 16) ? kRLEDResType : kRLE8ResType, spriteID)) {
                err = SWCreateSpriteFromRLEResource(&masterBoxSprite[i], NULL, spriteID, xTiles * yTiles, 0);
                if (err != noErr)
                    LogAndReportError("error loading sprite from RLE, " kSpinTypeName " ID ",
                                      kRLELoadError, i + kBoxSpinBase, err);
            } else {
                err = SWCreateSpriteFromSinglePictXY(gSpriteWorld, &masterBoxSprite[i], NULL, spriteID,
                                                     maskID, xSize, ySize, 0, 0, 0, 1);
                if (err != noErr)
                    LogAndReportError("error loading sprite from PICT, " kSpinTypeName " ID ",
                                      kPictLoadError, i + kBoxSpinBase, err);
                SWLockSprite(masterBoxSprite[i]);
                err = ConvertSpriteToRLE(masterBoxSprite[i]);
                if (err != noErr)
                    LogAndReportError("error converting sprite to RLE, " kSpinTypeName " ID ",
                                      kRLEConvertError, i + kBoxSpinBase, err);
                masterBoxSprite[i]->numFrames = xTiles * yTiles;
            }
            IterateInGameEventLoop(1);
        } else {
            LogAndReportError("resource not found, " kSpinTypeName " ID ",
                              kSpriteError, i + kBoxSpinBase, resNotFound);
        }
    }

    for (i = 0; i < kMaxRoidTypes; i++) {
        masterAsteroidSprite[i] = 0;
        if (GetSpriteInfo(i + kAsteroidSpinBase, &spriteID, &maskID, &xSize, &ySize, &xTiles, &yTiles)) {
            if (ResourceExists((gSpriteWorld->pixelDepth == 16) ? kRLEDResType : kRLE8ResType, spriteID)) {
                err = SWCreateSpriteFromRLEResource(&masterAsteroidSprite[i], NULL, spriteID, xTiles * yTiles,
                                                    0);
                if (err != noErr)
                    LogAndReportError("error loading sprite from RLE, " kSpinTypeName " ID ",
                                      kRLELoadError, i + kAsteroidSpinBase, err);
            } else {
                err = SWCreateSpriteFromSinglePictXY(gSpriteWorld, &masterAsteroidSprite[i], NULL, spriteID,
                                                     maskID, xSize, ySize, 0, 0, 0, 1);
                if (err != noErr)
                    LogAndReportError("error loading sprite from PICT, " kSpinTypeName " ID ",
                                      kPictLoadError, i + kAsteroidSpinBase, err);
                SWLockSprite(masterAsteroidSprite[i]);
                err = ConvertSpriteToRLE(masterAsteroidSprite[i]);
                if (err != noErr)
                    LogAndReportError("error converting sprite to RLE, " kSpinTypeName " ID ",
                                      kRLEConvertError, i + kAsteroidSpinBase, err);
                masterAsteroidSprite[i]->numFrames = xTiles * yTiles;
            }
            IterateInGameEventLoop(1);
        } else {
            masterAsteroidSprite[i] = 0;
            if (i == 0) {
                LogAndReportError("resource not found, " kSpinTypeName " ID ",
                                  kSpriteError, i + kAsteroidSpinBase, resNotFound);
            }
        }
    }

    for (i = 0; i < kMainButtons; i++) {
        menuButtonSprite[i] = 0;
        if (GetSpriteInfo(i + kMainButtonSpinBase, &spriteID, &maskID, &xSize, &ySize, &xTiles, &yTiles)) {
            if (ResourceExists((gSpriteWorld->pixelDepth == 16) ? kRLEDResType : kRLE8ResType, spriteID)) {
                err = SWCreateSpriteFromRLEResource(&menuButtonSprite[i], NULL, spriteID, xTiles * yTiles, 0);
                if (err != noErr)
                    LogAndReportError("error loading sprite from RLE, " kSpinTypeName " ID ",
                                      kRLELoadError, i + kMainButtonSpinBase, err);
            } else {
                err = SWCreateSpriteFromSinglePictXY(gSpriteWorld, &menuButtonSprite[i], NULL, spriteID,
                                                     maskID, xSize, ySize, 0, 0, 0, 1);
                if (err != noErr)
                    LogAndReportError("error loading sprite from PICT, " kSpinTypeName " ID ",
                                      kPictLoadError, i + kMainButtonSpinBase, err);
                err = ConvertSpriteToRLE(menuButtonSprite[i]);
                if (err != noErr)
                    LogAndReportError("error converting sprite to RLE, " kSpinTypeName " ID ",
                                      kRLEConvertError, i + kMainButtonSpinBase, err);
                menuButtonSprite[i]->numFrames = xTiles * yTiles;
            }
            SWLockSprite(menuButtonSprite[i]);
            SWSetCurrentFrameIndex(menuButtonSprite[i], 0);
            IterateInGameEventLoop(1);
        } else
            menuButtonSprite[i] = 0;
    }

    if (GetSpriteInfo(kStarSpinID, &spriteID, &maskID, &xSize, &ySize, &xTiles, &yTiles)) {
        if (ResourceExists((gSpriteWorld->pixelDepth == 16) ? kRLEDResType : kRLE8ResType, spriteID)) {
            err = SWCreateSpriteFromRLEResource(&masterStarSprite, NULL, spriteID, xTiles * yTiles, 0);
            if (err != noErr)
                LogAndReportError("error loading sprite from RLE, " kSpinTypeName " ID ",
                                  kRLELoadError, kStarSpinID, err);
        } else {
            err = SWCreateSpriteFromSinglePictXY(gSpriteWorld, &masterStarSprite, NULL, spriteID,
                                                 maskID, xSize, ySize, 0, 0, 0, 1);
            if (err != noErr)
                LogAndReportError("error loading sprite from PICT, " kSpinTypeName " ID ",
                                  kPictLoadError, kStarSpinID, err);
            err = ConvertSpriteToRLE(masterStarSprite);
            if (err != noErr)
                LogAndReportError("error converting sprite to RLE, " kSpinTypeName " ID ",
                                  kRLEConvertError, kStarSpinID, err);
            masterStarSprite->numFrames = xTiles * yTiles;
        }
        SWLockSprite(masterStarSprite);
        SWSetCurrentFrameIndex(masterStarSprite, 0);
        IterateInGameEventLoop(1);
    } else {
        masterStarSprite = NULL;
        /* BUG: i is left at 6 by the button loop, so a missing star, rollover or cursor sprite is never
           reported */
        if (i == 0) {
            LogAndReportError("resource not found, " kSpinTypeName " ID ",
                              kSpriteError, kStarSpinID, resNotFound);
        }
    }

    if (GetSpriteInfo(kRolloverSpinID, &spriteID, &maskID, &xSize, &ySize, &xTiles, &yTiles)) {
        if (ResourceExists((gSpriteWorld->pixelDepth == 16) ? kRLEDResType : kRLE8ResType, spriteID)) {
            err = SWCreateSpriteFromRLEResource(&menuRolloverSprite, NULL, spriteID, xTiles * yTiles, 0);
            if (err != noErr) {
                menuRolloverSprite = NULL;
                LogNumber("error loading sprite from RLE, " kSpinTypeName " ID ", kRolloverSpinID);
            }
        } else {
            err = SWCreateSpriteFromSinglePictXY(gSpriteWorld, &menuRolloverSprite, NULL, spriteID,
                                                 maskID, xSize, ySize, 0, 0, 0, 1);
            if (err != noErr) {
                menuRolloverSprite = NULL;
                LogNumber("error loading sprite from PICT, " kSpinTypeName " ID ", kRolloverSpinID);
            }
            err = ConvertSpriteToRLE(menuRolloverSprite);
            if (err != noErr) {
                LogNumber("error converting sprite to RLE, " kSpinTypeName " ID ", kRolloverSpinID);
            }
            menuRolloverSprite->numFrames = xTiles * yTiles;
        }
        if (menuRolloverSprite != NULL) {
            SWLockSprite(menuRolloverSprite);
            SWSetCurrentFrameIndex(menuRolloverSprite, 0);
        }
        IterateInGameEventLoop(1);
    } else {
        menuRolloverSprite = NULL;
        /* BUG: i is left at 6 by the button loop, so a missing star, rollover or cursor sprite is never
           reported */
        if (i == 0) {
            LogNumber("resource not found, " kSpinTypeName " ID ", kRolloverSpinID);
        }
    }

    if (GetSpriteInfo(kCursorSpinID, &spriteID, &maskID, &xSize, &ySize, &xTiles, &yTiles)) {
        if (ResourceExists((gSpriteWorld->pixelDepth == 16) ? kRLEDResType : kRLE8ResType, spriteID)) {
            err = SWCreateSpriteFromRLEResource(&cursorSprite, NULL, spriteID, xTiles * yTiles, 0);
            if (err != noErr) {
                cursorSprite = NULL;
                LogNumber("error loading sprite from RLE, " kSpinTypeName " ID ", kCursorSpinID);
            }
        } else {
            err = SWCreateSpriteFromSinglePictXY(gSpriteWorld, &cursorSprite, NULL, spriteID,
                                                 maskID, xSize, ySize, 0, 0, 0, 1);
            if (err != noErr) {
                LogNumber("error loading sprite from PICT, " kSpinTypeName " ID ", kCursorSpinID);
            }
            err = ConvertSpriteToRLE(cursorSprite);
            if (err != noErr) {
                LogNumber("error converting sprite to RLE, " kSpinTypeName " ID ", kCursorSpinID);
            }
            cursorSprite->numFrames = xTiles * yTiles;
        }
        if (cursorSprite != NULL) {
            SWLockSprite(cursorSprite);
            SWSetCurrentFrameIndex(cursorSprite, 0);
        }
        IterateInGameEventLoop(1);
    } else {
        cursorSprite = NULL;
        /* BUG: i is left at 6 by the button loop, so a missing star, rollover or cursor sprite is never
           reported */
        if (i == 0) {
            LogNumber("resource not found, " kSpinTypeName " ID ", kCursorSpinID);
        }
    }

    err = SWCreateSpriteFromCicnResource(gSpriteWorld, &masterNavTargetSprite, NULL, kNavTargetCicnID, 8, 1);
    if (err != noErr)
        LogAndReportError("error loading sprite from cicn, ID ", kCicnLoadError, kNavTargetCicnID, err);
    SWLockSprite(masterNavTargetSprite);
    err = SWCreateRLEData(masterNavTargetSprite, 0);
    if (err != noErr)
        LogAndReportError("error converting cicn sprite to RLE, ID ",
                          kRLEConvertError, kNavTargetCicnID, err);

    err = SWCreateSpriteFromCicnResource(gSpriteWorld, &masterWeapTargetSprite, NULL,
                                         kWeapTargetCicnID, 16, 1);
    if (err != noErr)
        LogAndReportError("error loading sprite from cicn, ID ", kCicnLoadError, kWeapTargetCicnID, err);
    SWLockSprite(masterWeapTargetSprite);
    err = SWCreateRLEData(masterWeapTargetSprite, 0);
    if (err != noErr)
        LogAndReportError("error converting cicn sprite to RLE, ID ",
                          kRLEConvertError, kWeapTargetCicnID, err);
    IterateInGameEventLoop(1);

    for (i = 0; i < kMaxShipTypes; i++) {
        targetInfoPic[i] = GetPicture(i + kTargetPictBase);
#if TARGET_OS_MAC && NOVA_VER > 10000
        if (targetInfoPic[i] != NULL)
            HNoPurge((Handle)targetInfoPic[i]);
#endif
    }

    for (i = 0; i < kRadarStaticFrames; i++)
        staticPat[i] = GetPixPat(i + kStaticPatBase);
    IterateInGameEventLoop(1);

    for (i = 0; i < kSmokeSets; i++) {
        masterSmokeSprite[i] = 0;
        err = SWCreateSpriteFromCicnResource(gSpriteWorld, &masterSmokeSprite[i], NULL,
                                             i * kSmokeFrames + kSmokeCicnBase, kSmokeFrames, 1);
        if (err == noErr && masterSmokeSprite[i] != NULL) {
            SWLockSprite(masterSmokeSprite[i]);
            err = SWCreateRLEData(masterSmokeSprite[i], 0);
            if (err != noErr)
                LogAndReportError("error converting sprite to RLE, " kSpinTypeName " ID ",
                                  kRLEConvertError, i * kSmokeFrames + kSmokeCicnBase, err);
#if NOVA_VER <= 10004
            masterSmokeSprite[i]->rleDataH = masterSmokeSprite[i]->frameArray[0]->rleDataH;
#endif
        } else
            masterSmokeSprite[i] = 0;
    }
    IterateInGameEventLoop(1);

    err = SWCreateSpriteFromCicnResource(gSpriteWorld, &alertSprite, NULL, kAlertCicnID, 2, 1);
    if (err != noErr)
        LogAndReportError("error loading sprite from cicn, ID ", kCicnLoadError, kAlertCicnID, err);
    SWLockSprite(alertSprite);
    err = SWCreateRLEData(alertSprite, 0);
    if (err != noErr)
        LogAndReportError("error converting cicn sprite to RLE, ID ", kRLEConvertError, kAlertCicnID, err);
    SWSetSpriteDrawProc(alertSprite, BlitPixieRLETranslucentDrawProc);

    err = SWCreateSpriteFromCicnResource(gSpriteWorld, &doubleTimeSprite, NULL, kDoubleTimeCicnID, 1, 1);
    if (err != noErr)
        LogAndReportError("error loading sprite from cicn, ID ", kCicnLoadError, kDoubleTimeCicnID, err);
    SWLockSprite(doubleTimeSprite);
    err = SWCreateRLEData(doubleTimeSprite, 0);
    if (err != noErr)
        LogAndReportError("error converting cicn sprite to RLE, ID ",
                          kRLEConvertError, kDoubleTimeCicnID, err);
    SWSetSpriteDrawProc(doubleTimeSprite, BlitPixieRLETranslucentDrawProc);
    IterateInGameEventLoop(1);

    redMapArrow = GetCIcon(kRedMapArrowCicnID);
    greenMapArrow = GetCIcon(kGreenMapArrowCicnID);
#if NOVA_VER <= 10001
    UseResFile(spriteResFile);
#endif
}

// FUNCTION: EVNOVA 0x004aeda0
// MAC: _LoadShipSprites i386 0x00023e3e ppc 0x000281a4
void LoadShipSprites(void)
{
    short k;
    short shipType;
    short count;

    for (shipType = 0; shipType < kMaxShipTypes; shipType++) {
        for (k = 0; k < kShipSprites; k++)
            shipSpriteLoaded[shipType][k] = -1;
        masterShipSprite[shipType] = 0;
        masterShipGlowSprite[shipType] = 0;
        masterShipLightSprite[shipType] = 0;
        masterShipWeaponSprite[shipType] = 0;
        masterShipAltSprite[shipType] = 0;
        masterShipShieldSprite[shipType] = 0;
    }

    for (shipType = 0; shipType < kMaxShipTypes; shipType++) {
        ServiceIntroMusic(0);
        count = LoadExtendedShipSprites(shipType);
        if (count > 0) {
            DeltaIntroProgressBar(1.0);

#if NOVA_VER > 10000
            if (targetInfoPic[shipType]) {
                shipClass[shipType].targetPictID = shipType;
            } else {
                shipClass[shipType].targetPictID = shipClass[shipType].spriteIndex;
                if (shipType != kShipTypeEscapePod && crashlog_isactive()
                        && targetInfoPic[shipClass[shipType].targetPictID] == 0) {
                    LogNamedWarning(shipClass[shipType].name, shipType, "lacks target picture\n");
                }
            }

            if (ResourceExists(kPictType, shipType + kShipyardPictBase)) {
                shipClass[shipType].shipyardPictID = shipType + kShipyardPictBase;
            } else {
                shipClass[shipType].shipyardPictID = shipClass[shipType].spriteIndex + kShipyardPictBase;
                if (crashlog_isactive()
                        && (shipClass[shipType].buyRandom != 0 || shipClass[shipType].hireRandom != 0)
                        && !ResourceExists(kPictType, shipClass[shipType].spriteIndex + kShipyardPictBase)) {
                    LogNamedWarning(shipClass[shipType].name, shipType, "lacks shipyard picture\n");
                }
            }
#else
            if (shipType != kShipTypeEscapePod) {
                if (crashlog_isactive()) {
                    if (targetInfoPic[shipClass[shipType].spriteIndex] == 0) {
                        LogNamedWarning(shipClass[shipType].name, shipType, "lacks target picture\n");
                    }
                    if (shipClass[shipType].buyRandom != 0 || shipClass[shipType].hireRandom != 0) {
                        if (!ResourceExists(kPictType, shipClass[shipType].spriteIndex + kShipyardPictBase)) {
                            LogNamedWarning(shipClass[shipType].name, shipType, "lacks shipyard picture\n");
                        }
                    }
                }
            }
#endif
        }

        IterateInGameEventLoop(1);
    }
}

#define kCommArea 29470 /* square pixels: the narrower the window, the higher the box */

// FUNCTION: EVNOVA 0x004af020
// MAC: _InitSprites i386 0x0001eda2 ppc 0x0002365c
void InitSprites(void)
{
    FloatPoint vel;
    FloatPoint origin;
    float step;
    float angle;
    short i;
    short j;
    short err;
    short heading;

    SWUnlockSpriteLayer(starLayer);
    SWUnlockSpriteLayer(shipLayer);
    SWUnlockSpriteLayer(escortLayer);
    SWUnlockSpriteLayer(stellarLayer);
    SWUnlockSpriteLayer(asteroidLayer);
    SWUnlockSpriteLayer(boxLayer);
    SWUnlockSpriteLayer(smokeLayer);
    SWUnlockSpriteLayer(shotLayer);
    SWUnlockSpriteLayer(explodLayer);
    SWUnlockSpriteLayer(targetLayer);

    firstShipGlowIndex = firstShipLightIndex = firstShipAltIndex =
        firstShipWeapIndex = firstShipShieldIndex = -1;

    origin.x = origin.y = 0.0f;

    for (i = 0; i < kMaxShipTypes; i++) {
        if (masterShipGlowSprite[i] != NULL && firstShipGlowIndex == -1)
            firstShipGlowIndex = i;
        if (masterShipLightSprite[i] != NULL && firstShipLightIndex == -1)
            firstShipLightIndex = i;
        if (masterShipWeaponSprite[i] != NULL && firstShipWeapIndex == -1)
            firstShipWeapIndex = i;
        if (masterShipAltSprite[i] != NULL && firstShipAltIndex == -1)
            firstShipAltIndex = i;
        if (masterShipShieldSprite[i] != NULL && firstShipShieldIndex == -1)
            firstShipShieldIndex = i;

        if ((shipClass[i].shanFlags & kShanSkewCorrect) && shipClass[i].framesPer > 0) {
            shipClass[i].frameAngles = (short *)AllocAPointer(shipClass[i].framesPer * sizeof(short));
            if (shipClass[i].frameAngles == NULL)
                EV_ASSERT_FAIL("Setup.c", 1740, 2035);
            step = 360.0 / (float)shipClass[i].framesPer;
            for (j = 0; j < shipClass[i].framesPer; j++) {
                angle = step * (float)j;
                vel.x = vel.y = 0.0f;
                Accel(angle, 100.0, &vel);
                if (angle <= 90.0 || angle > 270.0) {
                    vel.x *= shipClass[i].compress[0].x;
                    vel.y *= shipClass[i].compress[0].y;
                } else {
                    vel.x *= shipClass[i].compress[1].x;
                    vel.y *= shipClass[i].compress[1].y;
                }
                heading = CalcInterceptAngle(&origin, &vel);
                shipClass[i].frameAngles[j] = heading;
            }
        }
    }

    IterateInGameEventLoop(1);

    for (i = kMaxShips - 1; i >= 0; i--) {
        ServiceIntroMusic(0);
        err = SWCloneSprite(masterShipSprite[0], &shipData[i].sprite, NULL);
        if (err != noErr)
            LogAndReportCloneError("ship base", i, err);
        SWCloneFramesFromMaster(shipData[i].sprite, masterShipSprite[0]);
        SWAddSprite(shipLayer, shipData[i].sprite);
        SWSetSpriteVisible(shipData[i].sprite, 0);
        SWSetCurrentFrameIndex(shipData[i].sprite, 0);
        SWSetSpriteDrawProc(shipData[i].sprite, BlitPixieRLETranslucentDrawProc);
        SWSetSpriteCollideProc(shipData[i].sprite, ShipCollisionHandler);
        shipData[i].sprite->userData = i;
        SWLockSprite(shipData[i].sprite);

        if (firstShipAltIndex != -1) {
            err = SWCloneSprite(masterShipAltSprite[firstShipAltIndex], &shipData[i].altSprite, NULL);
            if (err != noErr)
                LogAndReportCloneError("ship alt", i, err);
            SWAddSprite(shipLayer, shipData[i].altSprite);
            SWSetSpriteVisible(shipData[i].altSprite, 0);
            SWSetCurrentFrameIndex(shipData[i].altSprite, 0);
            SWSetSpriteDrawProc(shipData[i].altSprite, BlitPixieRLETranslucentDrawProc);
            shipData[i].altSprite->userData = i;
            SWSetSpriteCollideProc(shipData[i].altSprite, ShipCollisionHandler);
            SWLockSprite(shipData[i].altSprite);
            shipData[i].altSprite->translucency = 0;
            shipData[i].altSprite->tintMode = 0;
        }
        if (firstShipGlowIndex != -1) {
            err = SWCloneSprite(masterShipGlowSprite[firstShipGlowIndex], &shipData[i].glowSprite, NULL);
            if (err != noErr)
                LogAndReportCloneError("ship glow", i, err);
            SWAddSprite(shipLayer, shipData[i].glowSprite);
            SWSetSpriteVisible(shipData[i].glowSprite, 0);
            SWSetCurrentFrameIndex(shipData[i].glowSprite, 0);
            SWSetSpriteDrawProc(shipData[i].glowSprite, BlitPixieRLETranslucentDrawProc);
            SWLockSprite(shipData[i].glowSprite);
            shipData[i].glowSprite->translucency = kHiliteFull;
            shipData[i].glowSprite->tintRed = kHiliteFull;
            shipData[i].glowSprite->tintGreen = kHiliteFull;
            shipData[i].glowSprite->tintBlue = kHiliteFull;
            shipData[i].glowSprite->tintMode = 0;
            shipData[i].glowSprite->collisionsDisabled = 1;
        }
        if (firstShipLightIndex != -1) {
            err = SWCloneSprite(masterShipLightSprite[firstShipLightIndex], &shipData[i].lightSprite, NULL);
            if (err != noErr)
                LogAndReportCloneError("ship light", i, err);
            SWAddSprite(shipLayer, shipData[i].lightSprite);
            SWSetSpriteVisible(shipData[i].lightSprite, 0);
            SWSetCurrentFrameIndex(shipData[i].lightSprite, 0);
            SWSetSpriteDrawProc(shipData[i].lightSprite, BlitPixieRLETranslucentDrawProc);
            SWLockSprite(shipData[i].lightSprite);
            shipData[i].lightSprite->translucency = kHiliteFull;
            shipData[i].lightSprite->tintRed = kHiliteFull;
            shipData[i].lightSprite->tintGreen = kHiliteFull;
            shipData[i].lightSprite->tintBlue = kHiliteFull;
            shipData[i].lightSprite->tintMode = 0;
            shipData[i].lightSprite->collisionsDisabled = 1;
        }
        if (firstShipWeapIndex != -1) {
            err = SWCloneSprite(masterShipWeaponSprite[firstShipWeapIndex], &shipData[i].weapSprite, NULL);
            if (err != noErr)
                LogAndReportCloneError("ship weapon", i, err);
            SWAddSprite(shipLayer, shipData[i].weapSprite);
            SWSetSpriteVisible(shipData[i].weapSprite, 0);
            SWSetCurrentFrameIndex(shipData[i].weapSprite, 0);
            SWSetSpriteDrawProc(shipData[i].weapSprite, BlitPixieRLETranslucentDrawProc);
            SWLockSprite(shipData[i].weapSprite);
            shipData[i].weapSprite->translucency = kHiliteFull;
            shipData[i].weapSprite->tintRed = kHiliteFull;
            shipData[i].weapSprite->tintGreen = kHiliteFull;
            shipData[i].weapSprite->tintBlue = kHiliteFull;
            shipData[i].weapSprite->tintMode = 0;
            shipData[i].weapSprite->collisionsDisabled = 1;
        }
        if (firstShipShieldIndex != -1) {
            err = SWCloneSprite(masterShipShieldSprite[firstShipShieldIndex],
                                &shipData[i].shieldSprite, NULL);
            if (err != noErr)
                LogAndReportCloneError("ship shield", i, err);
            SWAddSprite(shipLayer, shipData[i].shieldSprite);
            SWSetSpriteVisible(shipData[i].shieldSprite, 0);
            SWSetCurrentFrameIndex(shipData[i].shieldSprite, 0);
            SWSetSpriteDrawProc(shipData[i].shieldSprite, BlitPixieRLETranslucentDrawProc);
            SWLockSprite(shipData[i].shieldSprite);
            shipData[i].shieldSprite->translucency = kHiliteFull;
            shipData[i].shieldSprite->tintRed = kHiliteFull;
            shipData[i].shieldSprite->tintGreen = kHiliteFull;
            shipData[i].shieldSprite->tintBlue = kHiliteFull;
            shipData[i].shieldSprite->tintMode = 0;
        }
    }

    for (i = 0; i < kMasterStellarSprites; i++)
        masterStellarSprite[i] = NULL;

    ServiceIntroMusic(0);
    LoadMasterStellarSprite(0);

    for (i = 0; i < kStellarSprites; i++) {
        err = SWCreateEmptySprite(&stellarSprite[i], NULL);
        if (err != noErr)
            ReportSpriteLoadError(kSpriteError, 0, err);
        SWCloneFramesFromMaster(stellarSprite[i], masterStellarSprite[0]);
        SWAddSprite(stellarLayer, stellarSprite[i]);
        SWSetCurrentFrameIndex(stellarSprite[i], 0);
        SWSetSpriteVisible(stellarSprite[i], 0);
        SWSetSpriteDrawProc(stellarSprite[i], BlitPixieRLETranslucentDrawProc);
        SWLockSprite(stellarSprite[i]);
    }

    ServiceIntroMusic(0);

    for (i = 0; i < kMaxExplods; i++) {
        err = SWCloneSprite(masterExplodSprite[0], &explodData[i].sprite, NULL);
        if (err != noErr)
            LogAndReportCloneError("explosion", i, err);
        SWAddSprite(explodLayer, explodData[i].sprite);
        SWSetCurrentFrameIndex(explodData[i].sprite, 0);
        SWSetSpriteVisible(explodData[i].sprite, 0);
        SWSetSpriteDrawProc(explodData[i].sprite, BlitPixieRLETranslucentDrawProc);
        explodData[i].sprite->translucency = kHiliteFull;
        explodData[i].sprite->tintRed = kHiliteFull;
        explodData[i].sprite->tintGreen = kHiliteFull;
        explodData[i].sprite->tintBlue = kHiliteFull;
        explodData[i].sprite->tintMode = 0;
        SWLockSprite(explodData[i].sprite);
    }

    ServiceIntroMusic(0);

    for (i = 0; i < kMaxShots; i++) {
        err = SWCloneSprite(masterShotSprite[0], &shotData[i].sprite, NULL);
        if (err != noErr)
            LogAndReportCloneError("shot", i, err);
        SWAddSprite(shotLayer, shotData[i].sprite);
        SWSetCurrentFrameIndex(shotData[i].sprite, 0);
        SWSetSpriteVisible(shotData[i].sprite, 0);
        SWSetSpriteDrawProc(shotData[i].sprite, BlitPixieRLETranslucentDrawProc);
        shotData[i].sprite->userData = i;
        SWLockSprite(shotData[i].sprite);
    }

    ServiceIntroMusic(0);

    for (i = 0; i < kMaxBoxes; i++) {
        err = SWCloneSprite(masterBoxSprite[0], &boxData[i].sprite, NULL);
        if (err != noErr)
            LogAndReportCloneError("box", i, err);
        SWAddSprite(boxLayer, boxData[i].sprite);
        SWSetCurrentFrameIndex(boxData[i].sprite, 0);
        SWSetSpriteVisible(boxData[i].sprite, 0);
        SWSetSpriteDrawProc(boxData[i].sprite, BlitPixieRLETranslucentDrawProc);
        SWLockSprite(boxData[i].sprite);
    }

    for (i = 0; i < kMaxPods; i++) {
        err = SWCloneSprite(masterShipSprite[kShipTypeEscapePod], &podData[i].sprite, NULL);
        if (err != noErr)
            LogAndReportCloneError("pod", i, err);
        SWAddSprite(boxLayer, podData[i].sprite);
        SWSetCurrentFrameIndex(podData[i].sprite, 0);
        SWSetSpriteVisible(podData[i].sprite, 0);
        SWSetSpriteDrawProc(podData[i].sprite, BlitPixieRLETranslucentDrawProc);
        SWLockSprite(podData[i].sprite);
    }

    for (i = 0; i < kMaxStars; i++) {
        err = SWCloneSprite(masterStarSprite, &starData[i].sprite, NULL);
        if (err != noErr)
            LogAndReportCloneError("star", i, err);
        starData[i].sprite->tintRed = 0;
        starData[i].sprite->tintGreen = 0;
        starData[i].sprite->tintBlue = 0;
        SWAddSprite(starLayer, starData[i].sprite);
        SWSetCurrentFrameIndex(starData[i].sprite, 0);
        SWSetSpriteVisible(starData[i].sprite, 0);
        SWSetSpriteDrawProc(starData[i].sprite, BlitPixieRLEDrawProc);
        SWLockSprite(starData[i].sprite);
    }

    if (masterSmokeSprite[0] != NULL) {
        for (i = 0; i < kMaxSmoke; i++) {
            err = SWCloneSprite(masterSmokeSprite[0], &smokeData[i].sprite, NULL);
            if (err != noErr)
                LogAndReportCloneError("smoke", i, err);
            SWAddSprite(smokeLayer, smokeData[i].sprite);
            SWSetCurrentFrameIndex(smokeData[i].sprite, 0);
            SWSetSpriteVisible(smokeData[i].sprite, 0);
            SWSetSpriteDrawProc(smokeData[i].sprite, BlitPixieRLETranslucentDrawProc);
#if NOVA_VER <= 10004
            smokeData[i].sprite->rleDataH = masterSmokeSprite[0]->rleDataH;
#endif
            SWLockSprite(smokeData[i].sprite);
        }
    } else {
        for (i = 0; i < kMaxSmoke; i++)
            smokeData[i].sprite = NULL;
    }

    ServiceIntroMusic(0);

    for (i = 0; i < kMaxAsteroids; i++) {
        err = SWCloneSprite(masterAsteroidSprite[0], &asteroidData[i].sprite, NULL);
        if (err != noErr)
            LogAndReportCloneError("asteroid", i, err);
        SWAddSprite(asteroidLayer, asteroidData[i].sprite);
        SWSetCurrentFrameIndex(asteroidData[i].sprite, 0);
        SWSetSpriteVisible(asteroidData[i].sprite, 0);
        SWSetSpriteDrawProc(asteroidData[i].sprite, BlitPixieRLETranslucentDrawProc);
        SWSetSpriteCollideProc(asteroidData[i].sprite, AsteroidCollisionHandler);
        SWLockSprite(asteroidData[i].sprite);
        asteroidData[i].sprite->userData = i;
    }

    for (i = 0; i < kMaxNavTargets; i++) {
        err = SWCloneSprite(masterNavTargetSprite, &navTargetSprite[i], NULL);
        if (err != noErr)
            LogAndReportCloneError("nav target", i, err);
        SWAddSprite(targetLayer, navTargetSprite[i]);
        SWSetSpriteVisible(navTargetSprite[i], 0);
        SWSetSpriteDrawProc(navTargetSprite[i], BlitPixieRLETranslucentDrawProc);
        navTargetSprite[i]->tintMode = 0;
        navTargetSprite[i]->translucency = kHiliteFull;
        navTargetSprite[i]->tintRed = kHiliteFull;
        navTargetSprite[i]->tintGreen = kHiliteFull;
        navTargetSprite[i]->tintBlue = kHiliteFull;
        SWLockSprite(navTargetSprite[i]);
    }

    for (i = 0; i < kMaxNavTargets; i++) {
        err = SWCloneSprite(masterWeapTargetSprite, &weapTargetSprite[i], NULL);
        if (err != noErr)
            LogAndReportCloneError("weap target", i, err);
        SWAddSprite(targetLayer, weapTargetSprite[i]);
        SWSetSpriteVisible(weapTargetSprite[i], 0);
        SWSetSpriteDrawProc(weapTargetSprite[i], BlitPixieRLETranslucentDrawProc);
        weapTargetSprite[i]->tintMode = 0;
        weapTargetSprite[i]->translucency = kHiliteFull;
        weapTargetSprite[i]->tintRed = kHiliteFull;
        weapTargetSprite[i]->tintGreen = kHiliteFull;
        weapTargetSprite[i]->tintBlue = kHiliteFull;
        SWLockSprite(weapTargetSprite[i]);
    }

    if (cursorSprite != NULL) {
        SWAddSprite(targetLayer, cursorSprite);
        SWSetSpriteVisible(cursorSprite, 0);
        SWSetSpriteDrawProc(cursorSprite, BlitPixieRLETranslucentDrawProc);
        cursorSprite->tintMode = 0;
        cursorSprite->translucency = kHiliteFull;
        cursorSprite->tintRed = kHiliteFull;
        cursorSprite->tintGreen = kHiliteFull;
        cursorSprite->tintBlue = kHiliteFull;
        SWLockSprite(cursorSprite);
    }

    ServiceIntroMusic(0);

    SWAddSprite(targetLayer, alertSprite);
    SWSetCurrentFrameIndex(alertSprite, 0);
    SWSetSpriteVisible(alertSprite, 0);
    SWSetSpriteDrawProc(alertSprite, BlitPixieRLETranslucentDrawProc);
    if (useLegacyRenderingPipeline)
        SWLockSprite(alertSprite);
    SWSetSpriteLocation(alertSprite, screenCenter.h * 2 - GetSpriteXSize(alertSprite), 0);

    SWAddSprite(targetLayer, doubleTimeSprite);
    SWSetCurrentFrameIndex(doubleTimeSprite, 0);
    SWSetSpriteVisible(doubleTimeSprite, 0);
    SWSetSpriteDrawProc(doubleTimeSprite, BlitPixieRLETranslucentDrawProc);
    SWLockSprite(doubleTimeSprite);
    SWSetSpriteLocation(doubleTimeSprite, 0, 0);

    SWLockSpriteLayer(starLayer);
    SWLockSpriteLayer(shipLayer);
    SWLockSpriteLayer(escortLayer);
    SWLockSpriteLayer(shotLayer);
    SWLockSpriteLayer(stellarLayer);
    SWLockSpriteLayer(asteroidLayer);
    SWLockSpriteLayer(boxLayer);
    SWLockSpriteLayer(smokeLayer);
    SWLockSpriteLayer(explodLayer);
    SWLockSpriteLayer(targetLayer);

    ServiceIntroMusic(0);

#ifdef CEFIX /* F12.80-81 */
    commRect.left = GetCWindowPortRect(gWind)->left + 25;
    commRect.right = GetCWindowPortRect(gWind)->right - ceStatusBarWidth - 50;
    commRect.bottom = GetCWindowPortRect(gWind)->bottom - 5;
    commRect.top = commRect.bottom - CE_Scale(26) - 4;
    /* CE bug: a division whose result nobody uses: the game crashes when the message line has no width */
    if (commRect.right - commRect.left == 0)
        RaiseException(kCEIntDivideByZero, 0, 0, NULL);
#else
    SetRect(&commRect, GetCWindowPortRect((WindowRef)gWind)->left + 25,
            GetCWindowPortRect((WindowRef)gWind)->bottom - 5,
            GetCWindowPortRect((WindowRef)gWind)->right - (kStatusBarWidth + 50),
            GetCWindowPortRect((WindowRef)gWind)->bottom - 5);
    commRect.top -= kCommArea / (commRect.right - commRect.left);
#endif
#if TARGET_OS_MAC
    tempRgn = NewRgn();
#endif
}

// FUNCTION: EVNOVA 0x004b0740
// MAC: _LoadSounds i386 0x0001c036 ppc 0x000201a4
void LoadSounds(void)
{
    short msg;
    short i;
    short set;
#if TARGET_OS_MAC
    SoundComponentData info;
    uint32_t frames;
    uint32_t offset;
#else
    RawSound_t info;
#endif
    Handle h;

    for (set = 0; set < kVoiceSets; set++) {
        for (msg = 0; msg < kVoiceMessages; msg++) {
            voiceResourceCount[set][msg] = 0;
            i = 0;
            do {
                if (!ResourceExists(kSoundType,
                                   kFirstVoiceID + set * kVoiceSetStride + msg * kVoiceMsgStride + i))
                    break;
                voiceResourceCount[set][msg]++;
                i++;
            } while (i < kVoiceClipsMax);
        }
    }

    for (msg = 0; msg <= 1; msg++) {
        jumpSoundLength[msg] = kDefaultLoopTicks;
        h = GetResource(kSoundType, msg + kFirstResourceID);
        if (h != NULL) {
#if TARGET_OS_MAC
            ParseSndHeader((SndListHandle)h, &info, &frames, &offset);
            jumpSoundLength[msg] = info.sampleCount * kTicksPerSecond / ((info.sampleRate >> 16) & 0xffff);
#else
            LockAHandle(h);
            if (ParseSoundFileImage(&info, (Word8 *)*h, GetAHandleSize(h)) == 0)
                jumpSoundLength[msg] = info.SampleCount * kTicksPerSecond / info.SampleRate;
#endif
            ReleaseResource(h);
        }
    }

    warpUpSnd[0] = ST_LoadSndResource(kWarpUpSndID);
    warpUpSnd[1] = ST_LoadSndResource(kWarpUpFastSndID);
    warpOutSnd = ST_LoadSndResource(kWarpOutSndID);

    warpUpSoundSpec.handle = warpUpSnd[0];
    warpUpSoundSpec.rate = kUnityRate;
    warpUpSoundSpec.done = NULL;
    warpUpSoundSpec.priority = kHighPriority;
    warpUpSoundSpec.leftLevel = gSoundVolume;
    warpUpSoundSpec.rightLevel = gSoundVolume;
    planetSoundSpec.handle = NULL;
    planetSoundSpec.rate = kUnityRate;
    planetSoundSpec.done = NULL;
    planetSoundSpec.priority = kHighPriority;
    planetSoundSpec.leftLevel = gSoundVolume;
    planetSoundSpec.rightLevel = gSoundVolume;

    for (msg = 0; msg <= kBeepSounds - 1; msg++)
        beepSnd[msg] = ST_LoadSndResource(msg + kFirstBeepID);

    for (msg = 0; msg < kShotSounds; msg++)
        shotSnd[msg] = ST_LoadSndResource(msg + kFirstShotID);

    for (msg = 0; msg < kMaxExplodTypes; msg++)
        explodSnd[msg] = ST_LoadSndResource(msg + kFirstExplodID);

    redAlertSnd = ST_LoadSndResource(kRedAlertSndID);
    klaxxonSnd = ST_LoadSndResource(kKlaxonSndID);
    escapePodSnd = ST_LoadSndResource(kEscapePodSndID);
    cloakSnd[0] = ST_LoadSndResource(kCloakOffSndID);
    cloakSnd[1] = ST_LoadSndResource(kCloakOnSndID);
    hardDockSnd = ST_LoadSndResource(kHardDockSndID);
    clickSnd = ST_LoadSndResource(kClickSndID);
    missionSoundID = -1;
    missionSnd = NULL;
    voiceSnd = NULL;
    pendingVoiceMsg = -1;
    pendingVoiceGovt = -1;
    pendingVoiceParity = -1;
}

#define kStellarSpinResBase 1000

// FUNCTION: EVNOVA 0x004b0a30
// MAC: _LoadMasterStellarSprite i386 0x0001eb72 ppc 0x00023474
void LoadMasterStellarSprite(short type)
{
    short spriteID, maskID, xSize, ySize, xTiles, yTiles;
    short err;

    if (GetSpriteInfo(type + kStellarSpinResBase, &spriteID, &maskID, &xSize, &ySize, &xTiles, &yTiles)) {
        if (ResourceExists((gSpriteWorld->pixelDepth == 16) ? kRLEDResType : kRLE8ResType, spriteID)) {
            err = SWCreateSpriteFromRLEResource(&masterStellarSprite[type], NULL, spriteID,
                                                xTiles * yTiles, 0);
            if (err != noErr) {
                LogNumber("error loading stellar sprite from RLE, type ", type);
                ReportSpriteLoadError(kRLELoadError, type + kStellarSpinResBase, err);
            }
            SWLockSprite(masterStellarSprite[type]);
        } else {
            err = SWCreateSpriteFromSinglePictXY(gSpriteWorld, &masterStellarSprite[type], NULL,
                                                 spriteID, maskID, xSize, ySize, 0, 0, 0, 1);
            if (err != noErr) {
                LogNumber("error loading stellar sprite from PICT, type ", type);
                ReportSpriteLoadError(kPictLoadError, type + kStellarSpinResBase, err);
            }
            SWLockSprite(masterStellarSprite[type]);
            err = ConvertSpriteToRLE(masterStellarSprite[type]);
            if (err != noErr) {
                LogNumber("error converting stellar sprite to RLE, type ", type);
                ReportSpriteLoadError(kRLEConvertError, type + kStellarSpinResBase, err);
            }
        }
        if (masterStellarSprite[type] != NULL)
            masterStellarSprite[type]->numFrames = xTiles * yTiles;
    }
}

#define kBasePriceStringID  9300     /* a plug-in's STR for each price, else the list below */
#define kBasePriceListID    4004
#define kSystemGovtUnset    (-32767)
#define kRoidGrey           0x8012   /* an asteroid's colour in 256 colours */
#define kRoidPixel          0x1ce7   /* and in thousands */

#if !TARGET_OS_MAC && NOVA_VER <= 10006
#define InitRect(r, x1, y1, x2, y2) \
    { \
        r.left = x1; \
        r.top = y1; \
        r.right = x2; \
        r.bottom = y2; \
    }
#else
#define InitRect(r, x1, y1, x2, y2) SetRect(&r, x1, y1, x2, y2)
#endif

// FUNCTION: EVNOVA 0x004b0c20
// MAC: _InitObjects i386 0x0001c2e5 ppc 0x000204b8
void InitObjects(void)
{
    short i, j, k;
    RGBColor c;
    Str255 buf;
    int32_t value;

    for (i = 0; i < kMaxShips; i++) {
        shipData[i].index = i;
        shipData[i].heading = 0.0f;
        shipData[i].desiredHeading = 0;
        shipData[i].curSystem = -1;
        shipData[i].type = 0;
        shipData[i].boarded = 0;
        shipData[i].active = 0;
        shipData[i].cloakDir = 0;
        shipData[i].cloak = 0.0f;
        shipData[i].credits = 0;
        shipData[i].defenseStellar = -1;
        shipData[i].targetKind = kTargetShip;
        shipData[i].targetShip = -1;
        shipData[i].selectedWeapon = -1;
        shipData[i].shield = 0.0f;
        shipData[i].armor = 0.0f;
        shipData[i].aiType = 0;
        shipData[i].aiTimer = 0.0f;
        shipData[i].navTargetKind = -1;
        shipData[i].targetStellar = -1;
        shipData[i].lastInspected = -1;
        shipData[i].lastStellar = -2;
        shipData[i].jumpTimer = 0.0f;
        shipData[i].fuel = 100.0f;
        shipData[i].parentShip = -1;
        shipData[i].deathTimer = 0.0f;
        shipData[i].ionization = 0.0f;
        shipData[i].ionColor = 0;
        shipData[i].lightLevel = 0;
        shipData[i].blinkCount = 0;
        shipData[i].skill = 1.0f;
        shipData[i].unk9C = 0;
        shipData[i].formerEscort = kFormerNone;
        shipData[i].sprite = 0;
        shipData[i].glowSprite = 0;
        shipData[i].weapSprite = 0;
        shipData[i].lightSprite = 0;
        shipData[i].altSprite = 0;
        shipData[i].shieldSprite = 0;
        shipData[i].bankDir = 0;
        shipData[i].foldDir = 0;
        shipData[i].foldSet = 0;
        shipData[i].frameTimer = 0.0f;
        shipData[i].shieldGlow = 0;
        shipData[i].weapGlow = 0;
        shipData[i].annoyance = 0;
        for (j = 0; j < kMaxWeapTypes; j++) {
            shipData[i].weap[j].reloadTimer = 0.0f;
            shipData[i].weap[j].burstCount = 0;
            shipData[i].weap[j].count = 0;
            shipData[i].weap[j].ammo = 0;
        }
        for (j = 0; j <= kCargoTypes - 1; j++)
            shipData[i].cargo[j] = 0;
        /* the sprites a second time */
        shipData[i].sprite = 0;
        shipData[i].altSprite = 0;
        shipData[i].glowSprite = 0;
        shipData[i].lightSprite = 0;
        shipData[i].weapSprite = 0;
        shipData[i].shieldSprite = 0;
    }

    for (i = 0; i < kMaxShipTypes; i++) {
        shipClass[i].techLevel = kResUnloaded;
        shipClass[i].shield = 1;
        shipClass[i].armor = 1;
        shipClass[i].strength = 1;
        shipClass[i].dispWeight = 1;
        shipClass[i].upgradeTo = -1;
        shipClass[i].altSets = 0;
        shipClass[i].baseSets = 0;
        shipClass[i].transparency = 0;
        shipClass[i].keyCarried = -1;
        shipClass[i].shanFlags = 0;
        shipClass[i].contributes[0] = 0;
        shipClass[i].contributes[1] = 0;
        shipClass[i].spriteIndex = i;
        shipClass[i].mass = -1;
        shipClass[i].hireRandom = 100;
        shipClass[i].buyRandom = 100;
        shipClass[i].dailyHireRoll = 50;
        shipClass[i].dailySaleRoll = 50;
        for (j = 0; j < kMaxWeapTypes; j++) {
            shipClass[i].weapCount[j] = 0;
            shipClass[i].weapAmmo[j] = 0;
        }
        for (j = 0; j < kWeapExits; j++) {
            for (k = 0; k < kExitLanes; k++) {
                shipClass[i].weapPos[j][k].h = 0;
                shipClass[i].weapPos[j][k].v = 0;
                shipClass[i].weapPosZ[j][k] = 0;
            }
        }
        for (j = 0; j < 2; j++) {
            shipClass[i].compress[j].x = 1.0f;
            shipClass[i].compress[j].y = 0.71f;
        }
        shipClass[i].frameAngles = 0;
        masterShipSprite[i] = 0;
        masterShipGlowSprite[i] = 0;
        masterShipLightSprite[i] = 0;
        masterShipWeaponSprite[i] = 0;
        masterShipAltSprite[i] = 0;
        masterShipShieldSprite[i] = 0;
    }

    for (i = 0; i < kMaxOutfits; i++) {
        outfitSystem[i].techLevel = kOutfTechAbsent;
        outfitSystem[i].dispWeight = 0;
        outfitSystem[i].contributes[0] = 0;
        outfitSystem[i].contributes[1] = 0;
        outfitSystem[i].requires[0] = 0;
        outfitSystem[i].requires[1] = 0;
        outfitSystem[i].itemClass = -1;
        outfitSystem[i].scanMask = 0;
        outfitSystem[i].buyRandom = 0;
        outfitSystem[i].dailyRoll = 50;
        outfitSystem[i].sameNameIndex = i;
        outfitSystem[i].govtRestrict = -1;
    }

    for (i = 0; i < kMaxStellars; i++) {
        stellarData[i].index = i;
        stellarData[i].loaded = 0;
        stellarData[i].prepared = 0;
        stellarData[i].type = 0;
        stellarData[i].techLevel = 0;
        stellarData[i].dominated = 0;
        stellarData[i].daysDominated = 0;
        stellarData[i].system = -1;
        stellarData[i].numFrames = 1;
        stellarData[i].curFrame = 0;
        stellarData[i].frameTimer = 0;
        stellarData[i].gravity = 0;
        stellarData[i].deadDays = 0;
        stellarData[i].frame0Bias = 1;
        stellarData[i].reloadTimer = 0;
        stellarData[i].burstShots = 0;
        stellarData[i].strengthLeft = 0;
        stellarData[i].strength = 0;
        stellarData[i].deadDays = 0; /* again */
        stellarData[i].deadDaysLeft = 0;
        stellarData[i].tribute = 1000;
        stellarData[i].landingFee = 0;
        for (j = 0; j < kSpobHyperLinks; j++)
            stellarData[i].hyperLinks[j] = -1;
        for (j = 0; j < kSpecialTechs; j++)
            stellarData[i].specialTech[j] = 0;
    }

    for (i = 0; i < kMaxSystems; i++) {
        systemData[i].loaded = 0;
        systemData[i].prepared = 0;
        systemData[i].govt = kSystemGovtUnset; /* lost: -1 follows */
        systemData[i].asteroidCount = 0;
        systemData[i].astTypes = 0;
        systemData[i].interference = 0;
        systemData[i].exploreLevel = kSystemUnexplored;
        systemData[i].govt = -1;
        systemData[i].pos.h = systemData[i].pos.v = 0;
        for (j = 0; j < kMaxSystemLinks; j++)
            systemData[i].links[j] = -1;
        for (j = 0; j < kNavSlots; j++)
            systemData[i].navDefault[j] = -1;
        for (j = 0; j < kSystemDudes; j++) {
            systemData[i].fleets[j] = -1;
            systemData[i].dudeTypes[j] = -1;
            systemData[i].dudeProbs[j] = 0;
        }
        systemData[i].fleetCount = 0;
        systemData[i].fleetProbTotal = 0;
        systemData[i].known = 0;
        systemData[i].colocNext = -1;
        systemData[i].colocGroup = -1;
        SetRGB(systemData[i].rgb, 0, 0, 0);
        systemData[i].murk = 0;
        systemData[i].reinforceFleet = -1;
        systemData[i].reinforceTime = 0;
        systemData[i].reinforceDaysLeft = 0;
        systemData[i].reinforceInterval = 0;
        systemData[i].reinforceTimer = 0.0f;
#if !TARGET_OS_MAC && NOVA_VER <= 10006
        strncpy((char *)systemData[i].name, "\0", 31);
#else
        strncpy((char *)systemData[i].name, (char *)"\p", 31);
#endif
    }

    for (i = 0; i < kMaxDudes; i++) {
        dudeData[i].loaded = 0;
        for (j = 0; j < kDudeShipSlots; j++)
            dudeData[i].shipTypes[j] = -1;
    }

    for (i = 0; i < kMaxPersons; i++) {
        personData[i].loaded = 0;
        personData[i].canAppear = 0;
        personData[i].prepared = 0;
        personData[i].linkSyst = 0;
        personData[i].grantClass = -1;
        personData[i].grantProb = 0;
        personData[i].grantCount = 0;
        for (j = 0; j < kMaxWeapTypes; j++) {
            personData[i].weapCount[j] = 0;
            personData[i].weapAmmo[j] = 0;
        }
        personData[i].subtitle[0] = 0;
    }

    for (i = 0; i < kMaxFleets; i++) {
        fleetData[i].leadShipType = -1;
        fleetData[i].govt = -1;
        fleetData[i].usable = 0;
    }

    for (i = 0; i < kMaxRanks; i++) {
        rankData[i].index = i;
        rankData[i].active = 0;
        rankData[i].govt = -1;
        rankData[i].flags = 0;
    }

    for (i = 0; i < kMaxAsteroids; i++)
        asteroidData[i].active = 0;

    for (i = 0; i < kMaxRoidTypes; i++) {
        asteroidType[i].strength = 100;
        asteroidType[i].yieldQty = 0;
        asteroidType[i].yieldType = -1;
        asteroidType[i].fragType[0] = -1;
        asteroidType[i].fragType[1] = -1;
        asteroidType[i].fragCount = 0;
        asteroidType[i].partCount = 50;
        asteroidType[i].frameRate = 1.0f;
        if (gSpriteWorld->pixelDepth == 8) {
            c.red = c.green = c.blue = kRoidGrey;
            asteroidType[i].color = Color2Index(&c);
        } else {
            asteroidType[i].color = kRoidPixel;
        }
    }

    for (i = 0; i < kMaxNebulae; i++) {
        nebulaData[i].loaded = 0;
        nebulaData[i].explored = 0;
    }

    for (i = 0; i < kMaxJunks; i++) {
        junkData[i].scanMask = 0;
        for (j = 0; j < kJunkPorts; j++) {
            junkData[i].boughtAt[j] = -1;
            junkData[i].soldAt[j] = -1;
#if !TARGET_OS_MAC && NOVA_VER <= 10006
            pstrcpy(junkData[i].name, (unsigned char *)"\0");
            pstrcpy((unsigned char *)junkData[i].abbrev, (unsigned char *)"\0");
            pstrcpy((unsigned char *)junkData[i].lcName, (unsigned char *)"\0");
#else
            pstrcpy(junkData[i].name, "\p");
            pstrcpy((unsigned char *)junkData[i].abbrev, "\p");
            pstrcpy((unsigned char *)junkData[i].lcName, "\p");
#endif
        }
    }

    for (i = 0; i < kMaxShots; i++) {
        shotData[i].weapType = 0;
        shotData[i].life = kShotDeadLife;
    }

    for (i = 0; i < kMaxBoxes; i++)
        boxData[i].timer = -2.0f;

    for (i = 0; i < kMaxStars; i++) {
        starData[i].live = 0;
        starData[i].frame = 0;
        starData[i].depth = 1.0f;
    }

    for (i = 0; i < kMaxPods; i++)
        podData[i].life = -1.0f;

    for (i = 0; i < kMaxBeams; i++) {
        beamData[i].state = -2;
        beamData[i].owner = -1;
    }

    for (i = 0; i < kMaxWeapTypes; i++) {
        weaponStats[i].guidance = kResAbsent;
        for (j = 0; j < kJamTypes; j++)
            weaponStats[i].jamVuln[j] = 0;
    }

    for (i = 0; i < kEscortTypes; i++)
        playerEscortOrders[i] = -1;

    for (i = 0; i < kMaxHyperRoute; i++)
        hyperRoute[i] = -1;

    for (i = 0; i <= kCargoTypes - 1; i++) {
        if (!LoadPluginString(i + kBasePriceStringID, (char *)buf))
            GetIndString(buf, kBasePriceListID, i + 1);
        StringToNum(buf, &value);
        basePrice[i] = value;
    }

    for (i = 0; i < kMaxMissions; i++)
        missionRandom[i] = Rand(kDailyRollRange) + 1;

    for (i = 0; i < kMaxCrons; i++)
        cronEvent[i].loaded = 0;

    for (i = 0; i < kMaxDisasters; i++)
        disasterData[i].loaded = 0;

    for (i = 0; i < kMaxGovts; i++) {
        for (j = 0; j < kGovtClasses; j++) {
            govtData[i].allies[j] = -1;
            govtData[i].enemies[j] = -1;
            govtData[i].classes[j] = -1;
        }
        for (j = 0; j < kJamTypes; j++)
            govtData[i].inhJam[j] = 0;
        govtData[i].maxOdds = 2.0f;
        govtData[i].skillMult = 1.0f;
        govtData[i].scanFine = 0;
        govtData[i].iffScrambled = 0;
        govtData[i].reinfInhibited = 0;
        govtData[i].voiceType = -1;
        govtData[i].voiceClass = -1;
        govtData[i].interfaceID = -1;
        govtData[i].loaded = 0;
    }

    strictPlay = 1;
    allReinforcementsInhibited = 0;
    alertSpritePending = -1;
    dockPermission = dockTarget = -1;
    GetCurrentDate(&gameTime);
    gameTime.year += kGameYearOffset;
    CopyLiteral(lastPlayerName, "");
    CopyLiteral(playerName, "No Name");
    CopyLiteral(shipName, "No Name");
    descResourcePictId = 0;
    CopyLiteral(descMovieName, "");
    leetMode = 0;
    escortMenuOnscreen = 0;
    showFloatingMap = -1;
    showFPS = 0;
    playerSabotaged = 0;
    recentActivatedRank = -1;
    lastCursorAnimTime = 0;
    lastFrameTime = 0;
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    lastFrameMicroseconds = ReadTickMicroseconds();
#elif TARGET_OS_MAC
    lastFrameMicroseconds.lo = lastFrameMicroseconds.hi = 0;
#else
    Microseconds(&lastFrameMicroseconds);
#endif
    InitRect(statusOffRect[kRadarRect], 30, 8, 163, 142);
    InitRect(statusOffRect[kShieldRect], 99, 155, 173, 161);
    InitRect(statusOffRect[kArmorRect], 99, 170, 173, 176);
    InitRect(statusOffRect[kFuelRect], 99, 185, 173, 191);
    InitRect(statusOffRect[kNavRect], 9, 204, 184, 239);
    InitRect(statusOffRect[kWeapRect], 9, 251, 184, 268);
    InitRect(statusOffRect[kTargRect], 9, 280, 184, 395);
    InitRect(statusOffRect[kCargoRect], 9, 407, 184, 495);
    InitRect(progressDefRect, -95, -15, 95, 15);
    SetRGB(statusColor[kBrightTextColor], 0xffff, 0xffff, 0xffff);
    SetRGB(statusColor[kDimTextColor], 0x7fff, 0x7fff, 0x7fff);
    SetRGB(statusColor[kBrightRadarColor], 0xffff, 0xffff, 0xffff);
    SetRGB(statusColor[kDimRadarColor], 0x7fff, 0x7fff, 0x7fff);
    SetRGB(statusColor[kShieldColor], 0xbd00, 0, 0);
    SetRGB(statusColor[kArmorColor], 0xa600, 0xa600, 0xa600);
    SetRGB(statusColor[kFuelFullColor], 0x4c00, 0x5c00, 0x6f00);
    SetRGB(statusColor[kFuelPartialColor], 0x3c00, 0x4900, 0x5800);
    SetRGB(menuTextColor[0], 0xffff, 0, 0);
    SetRGB(menuTextColor[1], 0x84d0, 0, 0);
    statusFontID = 0;
#if NOVA_VER <= 10006 || (TARGET_OS_MAC && NOVA_VER <= 10010) /* BUG: overwritten by the next line */
    statusFontSize[0] = 12;
#endif
    statusFontSize[0] = 11;
    menuFontID = kFontIDGeneva;
    menuTextSize = 9;
    playerIsLanded = 0;
    ignoreKeys = 0;
    GetFNum(PStrLiteral("Geneva"), &smallTextFont);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    smallTextSize = 10;
#else
    smallTextSize = 9;
#endif
#if NOVA_VER > 10003
    hypergateMapMode = 0;
    hypergateMapModeStellar = -1;
#endif
}

#define kStartingCredits  10000
#define kPriceFluxBase    100       /* per cent: no price has moved yet */
#define kPlayerPaintLevel 32        /* the untinted ship */

#define kStartY           50.0f
#define kNoDeathTimer     (-999.0f)
#define kFreeSlot         (-1.0f) /* a timer below 0: unused */

// FUNCTION: EVNOVA 0x004b3350
// MAC: _ResetPlayer i386 0x0001d40d ppc 0x000219c8
void ResetPlayer(Boolean newPilot)
{
    short i;
    short sys;
    short j;

    shipData->pos.x = shipData->pos.y = kStartY;
    shipData->vel.x = shipData->vel.y = 0.0f;
    shipData->inertialessSpeed = 0.0f;
    shipData->heading = 0.0f;
    shipData->type = 0;
    shipData->active = 1;
    shipData->cloakDir = 0;
    shipData->cloak = 0.0f;
    shipData->navTargetKind = -1;
    shipData->govt = -1;
    shipData->aiType = -1;
    shipData->curSystem = 0;
    shipData->shield = ShipShieldCapacity(shipData);
    shipData->armor = ShipArmorCapacity(shipData);
    shipData->fuel = ShipFuelCapacity(shipData);
    shipData->targetShip = -1;
    shipData->targetStellar = -1;
    shipData->navTargetKind = -1;
    shipData->selectedWeapon = -1;
    shipData->parentShip = -1;
    shipData->specialMission = -1;
    shipData->persType = -1;
    shipData->aiState = shipData->aiSubstate = kSubLoJack;
    shipData->deathTimer = kNoDeathTimer;
    shipData->ionization = 0.0f;
    shipData->ionColor = 0;
    shipData->lightLevel = 0.0f;
    shipData->blinkCount = 0;
    shipData->altSet = 0;
    shipData->animSet = 0;
    shipData->foldDir = 1;
    shipData->foldSet = 0;
    shipData->frameTimer = 0.0f;
    shipData->bankDir = 0;
    shipData->shieldGlow = 0;
    shipData->weapGlow = 0;
    shipData->annoyance = 0.0f;
    shipData->animTimer = 0.0f;
    shipData->skill = 1.0f;
    shipData->jumpTimer = 0.0f;
    shipData->prevSystem = -1;
    shipData->engineGlow = 0;
    shipData->fireTick = 0;
    shipData->tractorShip = -1;
    shipData->tractorTick = 0;

    for (i = 0; i < kMaxWeapTypes; i++) {
        shipData->weap[i].count = 0;
        shipData->weap[i].ammo = 0;
    }
    for (i = 0; i < kMaxWeapTypes; i++) {
        shipData->weap[i].count = shipClass[shipData->type].weapCount[i];
        if (shipClass[shipData->type].weapAmmo[i] > 0) {
            /* BUG: a bay's ammoType is a ship class: its fighters go to the weapon of that number */
            if (weaponStats[i].ammoType >= 0 && weaponStats[i].ammoType < kMaxWeapTypes)
                shipData->weap[weaponStats[i].ammoType].ammo = shipClass[shipData->type].weapAmmo[i];
            else
                shipData->weap[i].ammo = shipClass[shipData->type].weapAmmo[i];
        }
    }
    for (i = 0; i < kMaxHyperRoute; i++)
        hyperRoute[i] = -1;
    for (i = 0; i < kMaxOutfits; i++) {
        if (newPilot || outfitSystem[i].persistent == 0)
            shipSystems[i] = 0;
    }
    for (i = 0; i <= kCargoTypes - 1; i++)
        shipData->cargo[i] = 0;
    for (i = 0; i < kMaxJunks; i++)
        junkData[i].held = 0;

    antiEscortDelay = -1;
    lastMissionStellar = -1;
    shipData->escapePods = -1;
    destructCount = kFreeSlot;
    dockTarget = -1;
    dockPermission = -1;
    adviceRandom = Rand(kAdviceRange);
    bribeRandom = -1;
    playerThreatened = oldPlayerThreatened = 0;
    fadePending[0] = fadePending[1] = 0;
    newbieFlag = kNewbieHintsOff;
    alertSpritePending = -1;

    for (i = 0; i < kMaxMissions; i++)
        missionRandom[i] = Rand(kDailyRollRange) + 1;
    for (i = 0; i < kMaxExplods; i++) {
        explodData[i].timer = kFreeSlot;
        explodData[i].delay = 0.0f;
    }
    for (i = 0; i < kMaxSmoke; i++) {
        smokeData[i].timer = kFreeSlot;
        smokeData[i].angle = 0.0f;
    }
    for (i = 0; i < kMaxShipTypes; i++) {
        shipClass[i].dailyHireRoll = Rand(kDailyRollRange) + 1;
        shipClass[i].dailySaleRoll = Rand(kDailyRollRange) + 1;
    }
    for (i = 0; i < kMaxOutfits; i++)
        outfitSystem[i].dailyRoll = Rand(kDailyRollRange) + 1;

    killShots = 1;
    killBoxes = 1;
    killExplods = 1;
    killSmoke = 1;
    weapLawFlag = 0;
    smuggleFlag = 0;
    greenMissionSyst = -1;
    commCount = 0;
    missionSoundID = -1;

    for (j = 0; j < kMaxActiveMissions; j++) {
        if (currentMissionObjectives[j].active != 0)
#if NOVA_VER > 10000
            AbortMission(j, 0);
#else
            AbortMission(j);
#endif
        currentMissionObjectives[j].active = 0;
    }
    for (j = 0; j < kMaxMissions; j++)
        missionRandom[j] = Rand(kDailyRollRange) + 1;

    for (i = 0; i <= 1; i++) {
        globalPriceFlux[i] = kPriceFluxBase;
        localPriceFlux[i] = kPriceFluxBase;
    }

    if (newPilot) {
        shipData->credits = kStartingCredits;
        for (i = 0; i < kMaxSystems; i++) {
            systemData[i].exploreLevel = kSystemUnexplored;
            if (systemData[i].govt >= 0 && systemData[i].govt < kMaxGovts)
                playerRecord[i] = govtData[systemData[i].govt].initialRec;
            else
                playerRecord[i] = 0;
            systemData[i].reinforceDaysLeft = 0;
            systemData[i].reinforceTimer = 0.0f;
        }
        for (i = 0; i < kMaxSystemLinks; i++) {
            if (systemData[shipData->curSystem].links[i] != -1
                && systemData[systemData[shipData->curSystem].links[i]].loaded != 0) {
                sys = systemData[shipData->curSystem].links[i];
                systemData[sys].exploreLevel = kSystemExplored;
                sys = FindFirstCoLocatedSystem(sys);
                if (sys >= 0 && sys < kMaxSystems)
                    systemData[sys].exploreLevel = kSystemExplored;
            }
        }
        for (i = 0; i < kMaxNebulae; i++)
            nebulaData[i].explored = 0;
        for (i = 0; i < kMaxPersons; i++)
            personData[i].grudge = 0;
        for (i = 0; i < kEscortTypes; i++)
            playerEscortOrders[i] = -1;
    }
    mapScroll.h = systemData[shipData->curSystem].pos.h;
    mapScroll.v = systemData[shipData->curSystem].pos.v;
    systemData[shipData->curSystem].reinforceTimer = kFreeSlot;
    systemData[shipData->curSystem].reinforceDaysLeft = 0;
    lastMissionStellar = -1;
    recentActivatedRank = -1;
    playerPaint.red = playerPaint.green = playerPaint.blue = kPlayerPaintLevel;
    ResetPlayerPrecalcedValues();
}

// FUNCTION: EVNOVA 0x004b4220
// MAC: _ResetPlayerRecord i386 0x0001db70 ppc 0x0002231c
void ResetPlayerRecord(Boolean newPilot)
{
    short i;

    if (newPilot)
        playerKills = 0;

    for (i = 0; i < kMaxSystems; i++) {
        short minStatus;

        if (systemData[i].govt >= 0)
            minStatus = govtData[systemData[i].govt].initialRec;
        else
            minStatus = 0;
        if (playerRecord[i] < minStatus)
            playerRecord[i] = minStatus;
    }
    for (i = 0; i < kMaxStellars; i++) {
        if ((stellarData[i].flags2 & kSpobAlwaysDominated) != 0)
            stellarData[i].dominated = 1;
        else
            stellarData[i].dominated = 0;
    }
    recentActivatedRank = -1;
}

#if TARGET_OS_MAC
#define kMinSystemVersion    0x810       /* Mac OS 8.1 */
#define kMinCarbonVersion    0x131       /* CarbonLib 1.3.1, before Mac OS X */
#define kMinQuickTimeVersion 0x3000000   /* QuickTime 3.0 */

// MAC: _CheckSystem i386 0x0001dc00 ppc 0x000223e8
void CheckSystem(void)
{
    Str255 msg;
    int32_t response;
    OSErr err;
#if NOVA_VER > 10010
    CGRect bounds;
#endif

    err = Gestalt(gestaltSystemVersion, &gSystemVersion);
    crashlog_print("system software version is ");
    sprintf((char *)msg, "%04X", gSystemVersion);
    crashlog_print((char *)msg);
    crashlog_print("\n");
    if (gSystemVersion < kMinSystemVersion || err != noErr) {
        FadeScreenIn();
        NoteRuntimeError(msg, kNeedsMacOSAlert);
        ShowTheMenuBar();
        ST_Close();
        ExitToShell();
    }
#if TARGET_API_MAC_CARBON
    if (gSystemVersion < kMacOSXSystemVersion) {
        Gestalt(gestaltCarbonVersion, &response);
        if (response < kMinCarbonVersion) {
            FadeScreenIn();
            NoteRuntimeError(msg, kNeedsCarbonLibAlert);
            ShowTheMenuBar();
            ST_Close();
            ExitToShell();
        }
    }
#endif
    oldDepth = 8;
    err = Gestalt(gestaltQuickTimeVersion, &response);
    if (response < kMinQuickTimeVersion || err != noErr) {
        FadeScreenIn();
        NoteRuntimeError(msg, kNeedsQuickTimeAlert);
        ShowTheMenuBar();
        ST_Close();
        ExitToShell();
    }
#if NOVA_VER > 10010
    bounds = CGDisplayBounds(CGMainDisplayID());
    mainWindRect.top = bounds.origin.x; /* BUG: x and y are swapped; both are 0 on the main display */
    mainWindRect.left = bounds.origin.y;
    mainWindRect.bottom = bounds.size.height;
    mainWindRect.right = bounds.size.width;
#else
    mainWindRect = (*mainScreenDevice)->gdRect;
#if NOVA_VER > 10000
    if (mainWindRect.right - mainWindRect.left < kMinWidth
            || mainWindRect.bottom - mainWindRect.top < kMinHeight) {
        GetIndString(msg, kRuntimeErrorStrList, kSmallScreenAlert);
        if (!EVYesNoDialog(msg))
            ExitToShell();
    }
#endif
#endif
}

/* unused */
// MAC: _BailCheck i386 0x0001ddd0 ppc 0x000225e0
void BailCheck(void)
{
    if (KeyCheck(SC_ESCAPE)) {
        FlushEvents(everyEvent - diskMask, 0);
        ShowTheMenuBar();
        ST_Close();
        ExitToShell();
    }
}
#endif

#if !TARGET_OS_MAC
// FUNCTION: EVNOVA 0x004b42f0
void ResetScreenRect(void)
{
    mainWindRect.top = 0;
    mainWindRect.left = 0;
    mainWindRect.bottom = ScreenHeight;
    mainWindRect.right = ScreenWidth;
}
#endif

#if !TARGET_OS_MAC || NOVA_VER <= 10010
// FUNCTION: EVNOVA 0x004b4320
void DefaultPrefs(void)
{
    short depth;

    if (gSpriteWorld != NULL)
        depth = gSpriteWorld->pixelDepth;
    else
#if TARGET_OS_MAC
        depth = (*(*GetMainDevice())->gdPMap)->pixelSize;
#else
        depth = 16;
#endif

    settings.introMusic = 1;
    settings.voicesOn = 1;
    settings.volume = 5;
    settings.clipping = 0;
    settings.noMovies = 0;
    settings.noSmokeTrails = 0;
    settings.windowed = 0;
    settings.yieldEvents = 1;
    settings.unused = 0;
    settings.shipAnimations = 1;
    settings.engineGlows = 1;
    settings.parallaxStars = 1;
    settings.ambientSounds = 1;
#if NOVA_VER > 10000
    settings.noHyperGamma = 0;
#if !TARGET_OS_MAC && NOVA_VER > 10006
    settings.noVersionCheck = 1;
#else
    settings.noVersionCheck = 0;
#endif
#endif
    settings.showMapBorders = 0;
    if (depth >= 16) {
        settings.weaponEffects = 1;
        settings.runningLights = 1;
    } else {
        settings.weaponEffects = 0;
        settings.runningLights = 0;
    }
#if !TARGET_OS_MAC
    settings.gamma = kDefaultGamma;
#endif
    showMMMWarning = 1;
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    pstrcpy(lastPlayerName, (unsigned char *)"\0");
#else
    pstrcpy(lastPlayerName, "\p");
#endif
}

// FUNCTION: EVNOVA 0x004b4400
void DefaultKeys(void)
{
    keyPrefs.selectSecondary      = SC_W;
    keyPrefs.deselectSecondary    = SC_S;
    keyPrefs.firePrimary          = SC_SPACE;
    keyPrefs.fireSecondary        = SC_LEFTCONTROL;
    keyPrefs.hail                 = SC_Y;
    keyPrefs.land                 = SC_L;
    keyPrefs.dismiss              = SC_RETURN;
    keyPrefs.faceTarget           = SC_A;
#if TARGET_OS_MAC
    keyPrefs.clearTarget          = SC_TILDE;
#else
    keyPrefs.clearTarget          = SC_N;
#endif
    keyPrefs.map                  = SC_M;
#if TARGET_OS_MAC
    keyPrefs.targetNext           = SC_TAB;
#else
    keyPrefs.targetNext           = SC_TILDE;
#endif
    keyPrefs.targetNearest        = SC_R;
    keyPrefs.hyperspace           = SC_H;
    keyPrefs.nextSystem           = SC_BACKSLASH;
    keyPrefs.jump                 = SC_J;
    keyPrefs.board                = SC_B;
    keyPrefs.turnLeft             = SC_LEFTARROW;
    keyPrefs.turnRight            = SC_RIGHTARROW;
    keyPrefs.accelerate           = SC_UPARROW;
    keyPrefs.reverse              = SC_DOWNARROW;
    keyPrefs.pause                = SC_ESCAPE;
    keyPrefs.afterburner          = SC_Z;
    keyPrefs.playerInfo           = SC_P;
    keyPrefs.navPreset[0]         = SC_F1;
    keyPrefs.navPreset[1]         = SC_F2;
    keyPrefs.navPreset[2]         = SC_F3;
    keyPrefs.navPreset[3]         = SC_F4;
    keyPrefs.cheatSpawn           = SC_INSERT;   /* the Mac's Help key */
    keyPrefs.cheatKill            = SC_DELETE;
    keyPrefs.cheatRevive          = SC_HOME;
#ifdef CEFIX /* F21.11-13 */
    keyPrefs.cheatArmor = kCEScanNone;
    keyPrefs.cheatDamage = kCEScanNone;
    keyPrefs.cheatAmmo = SC_F6;
#else
    keyPrefs.cheatArmor           = SC_PAGEUP;
    keyPrefs.cheatDamage          = SC_PAGEDOWN;
    keyPrefs.cheatAmmo            = SC_KEYPADASTERISK;
#endif
    keyPrefs.cheatCredits         = SC_4;
    keyPrefs.cheatSpare           = SC_END;
#ifdef CEFIX /* F21.14-15 */
    keyPrefs.cheatShipNext = SC_PAGEUP;
    keyPrefs.cheatShipPrev = SC_PAGEDOWN;
#else
    keyPrefs.cheatShipNext        = SC_KEYPADPLUS;
    keyPrefs.cheatShipPrev        = SC_KEYPADMINUS;
#endif
    keyPrefs.missions             = SC_I;
    keyPrefs.cloak                = SC_U;
    keyPrefs.toggleFPS            = SC_F12;
    keyPrefs.escortMenu           = SC_E;
    keyPrefs.jettison             = SC_K;
    keyPrefs.eject                = SC_X;
    keyPrefs.selfDestruct         = SC_MINUS;
    keyPrefs.quickKey[0]          = SC_1;
    keyPrefs.quickKey[1]          = SC_2;
    keyPrefs.quickKey[2]          = SC_3;
    keyPrefs.quickKey[3]          = SC_4;
    keyPrefs.quickKey[4]          = SC_5;
    keyPrefs.escortOrder[0]       = SC_F;
    keyPrefs.escortOrder[1]       = SC_D;
    keyPrefs.escortOrder[2]       = SC_V;
    keyPrefs.escortOrder[3]       = SC_C;
}
#endif

#define kModeDepth        15

// FUNCTION: EVNOVA 0x004b45e0
// MAC: _SetupMonitor i386 0x0001e699 ppc 0x00022fcc
void SetupMonitor(void)
{
#if TARGET_OS_MAC && NOVA_VER <= 10010
#if TARGET_API_MAC_CARBON
    OSStatus err;
    RLInfo setting;
    short depths;

    mainScreenDevice = GetMainDevice();
    crashlog("getting available window positioning bounds");
    GetAvailableWindowPositioningBounds(mainScreenDevice, &screenMinusDockRect);
    crashlog("opening RezLib");
    gScreenRef = NewScreenRef(NULL, &err);
    if (err != 0) {
        LogNumber("NewScreenRef returned ", err);
        FatalStartupError(kMonitorFailAlert);
    }
    setting._unused = 0;
    err = GetCurrentSetting(gScreenRef, &setting);
    if (err != 0) {
        LogNumber("GetCurrentSetting returned ", err);
        FatalStartupError(kMonitorFailAlert);
    }
    startupDepth = (*(*mainScreenDevice)->gdPMap)->pixelSize;
    crashlog_print("main display at startup was ");
    crashlog_print_num(setting.width);
    crashlog_print("x");
    crashlog_print_num(setting.height);
    crashlog_print(" / ");
    crashlog_print_num(startupDepth);
    crashlog_print(" bits / ");
    crashlog_print_num(setting.refreshRate >> 16);
    crashlog_print(" Hz\n");
    if (startupDepth != 8 && startupDepth != 16) {
        depths = GetColorDepthsAtThisResolution(gScreenRef);
        err = GetGamma(gScreenRef, &gFadeGamma);
        if (err != 0) {
            LogNumber("GetGamma returned ", err);
            FatalStartupError(kMonitorFailAlert);
        }
        err = 0;
        if (depths & 16) {
            crashlog("switching to 16 bits");
            err = SetColorDepth(gScreenRef, 16);
            Delay(30, &tix);
            if (err != 0) {
                LogNumber("SetColorDepth returned ", err);
            }
        } else if (depths & 8) {
            crashlog("switching to 8 bits");
            err = SetColorDepth(gScreenRef, 8);
            Delay(30, &tix);
            if (err != 0) {
                LogNumber("SetColorDepth returned ", err);
            }
        } else
            FatalStartupError(kNoDepthAlert);
        if (err != 0) {
            LogNumber("SetColorDepth returned ", err);
            FatalStartupError(kSetDepthFailAlert);
        }
    }
    GetGamma(gScreenRef, &gOrigGamma);
    mainScreenDevice = GetMainDevice();
    if ((*(*mainScreenDevice)->gdPMap)->pixelSize != 8
            && (*(*mainScreenDevice)->gdPMap)->pixelSize != 16)
        FatalStartupError(kModeFailAlert);
    mainDeviceInitBounds = (*(*mainScreenDevice)->gdPMap)->bounds;
    InitCluts();
#else
    VTRequest wanted;
    VTRequest current;
    uint32_t ticks = 0;
    short err;

    crashlog("opening monitor tool");
    err = MT_Open();
    if (err != noErr) {
        LogNumber("MT_Open returned ", err);
        FatalStartupError(kMonitorToolAlert);
    }
    mainScreenDevice = GetMainDevice();
    MemoryClear(&wanted, sizeof(VTRequest));
    err = MT_GetMode(kMainScreen, &current);
    if (err == noErr) {
        crashlog_print("main display at startup was ");
        crashlog_print_num(current.width);
        crashlog_print("x");
        crashlog_print_num(current.height);
        crashlog_print(" / ");
        crashlog_print_num(current.depth);
        crashlog_print(" bits / ");
        crashlog_print_num(current.rate);
        crashlog_print(" Hz\n");
        wanted.rate = current.rate;
        wanted.rateRule = kVTExact;
        wanted.depth = current.depth;
        wanted.width = current.width;
        wanted.height = current.height;
    } else {
        crashlog_print("MT_GetMode returned ");
        crashlog_print_num(err);
        crashlog_print(", ignoring refresh rate\n");
        wanted.rateRule = kVTAny;
        wanted.rate = 0;
        wanted.width = (*(*mainScreenDevice)->gdPMap)->bounds.right
            - (*(*mainScreenDevice)->gdPMap)->bounds.left;
        wanted.height = (*(*mainScreenDevice)->gdPMap)->bounds.bottom
            - (*(*mainScreenDevice)->gdPMap)->bounds.top;
        wanted.depth = (*(*mainScreenDevice)->gdPMap)->pixelSize;
    }
    if (wanted.width < kMinWidth && wanted.height < kMinHeight) {
        wanted.width = kMinWidth;
        wanted.height = kMinHeight;
    }
    if (wanted.depth < 8)
        wanted.depth = 8;
    if (wanted.depth > 16)
        wanted.depth = 16;
    wanted.sizeRule = kVTExact;
    wanted.depthRule = kVTExact;
    wanted.colorRule = kVTAny;
    wanted.color = 1;
    crashlog_print("attempting to set main display to ");
    crashlog_print_num(wanted.width);
    crashlog_print("x");
    crashlog_print_num(wanted.height);
    crashlog_print(" / ");
    crashlog_print_num(wanted.depth);
    crashlog_print(" bits / ");
    if (wanted.rateRule != kVTAny) {
        crashlog_print_num(wanted.rate);
        crashlog_print(" Hz\n");
    } else
        crashlog_print(" any refresh rate\n");
    if ((*(*mainScreenDevice)->gdPMap)->pixelSize < 8 || (*(*mainScreenDevice)->gdPMap)->pixelSize > 16) {
        crashlog_print("setting main display to ");
        crashlog_print_num(wanted.width);
        crashlog_print("x");
        crashlog_print_num(wanted.height);
        crashlog_print(" / ");
        crashlog_print_num(wanted.depth);
        crashlog_print(" bits / ");
        if (wanted.rateRule != kVTAny) {
            crashlog_print_num(wanted.rate);
            crashlog_print(" Hz\n");
        } else
            crashlog_print(" any refresh rate\n");
        err = MT_SetMode(kMainScreen, &wanted);
        if (err != noErr) {
            crashlog_print("MT_SetMode returned ");
            crashlog_print_num(err);
            crashlog_print(", trying again\n");
#if NOVA_VER > 10000
            wanted.rateRule = kVTAny;
#else
            wanted.sizeRule = kVTAny;
#endif
            crashlog_print("setting main display to ");
            crashlog_print_num(wanted.width);
            crashlog_print("x");
            crashlog_print_num(wanted.height);
            crashlog_print(" / ");
            crashlog_print_num(wanted.depth);
            crashlog_print(" bits / any refresh rate (using main screen device)\n");
            err = MT_SetMode(kMainScreen, &wanted);
            if (err != noErr) {
#if NOVA_VER > 10000
                crashlog_print("MT_SetMode returned ");
                crashlog_print_num(err);
                crashlog_print(", trying again\n");
                wanted.sizeRule = kVTAny;
                crashlog_print("setting main display to ");
                crashlog_print_num(wanted.depth);
                crashlog_print(" bits / any resolution / any refresh rate (using main screen device)\n");
                err = MT_SetMode(kMainScreen, &wanted);
                if (err != noErr) {
                    crashlog_print("MT_SetMode returned ");
                    crashlog_print_num(err);
                    crashlog_print(", exiting\n");
                    FatalStartupError(kSetModeFailAlert);
                }
#else
                crashlog_print("MT_SetMode returned ");
                crashlog_print_num(err);
                crashlog_print(", exiting\n");
                FatalStartupError(kSetModeFailAlert);
#endif
            }
        }
    }
    mainScreenDevice = GetMainDevice();
    if ((*(*mainScreenDevice)->gdPMap)->pixelSize != 8
            && (*(*mainScreenDevice)->gdPMap)->pixelSize != 16)
        FatalStartupError(kModeFailAlert);
    mainDeviceInitBounds = (*(*mainScreenDevice)->gdPMap)->bounds;
    InitCluts();
#endif
#elif TARGET_OS_MAC
    CGDisplayConfigRef config;
    CFNumberRef refreshNumber;
    int32_t refreshRate;
    boolean_t exactMatch;
    CFNumberRef depthNumber;
    int32_t depth;
    CGRect bounds;
    CFDictionaryRef mode;

    if (useLegacyRenderingPipeline) {
        mainScreenDevice = GetMainDevice();
        crashlog("getting available window positioning bounds");
        GetAvailableWindowPositioningBounds(mainScreenDevice, &screenMinusDockRect);
        startupDepth = CGDisplayBitsPerPixel(CGMainDisplayID());
        bounds = CGDisplayBounds(CGMainDisplayID());
        mode = CGDisplayCurrentMode(CGMainDisplayID());
        if (mode != NULL) {
            CFDictionaryGetValueIfPresent(mode, CFSTR("RefreshRate"), (const void **)&refreshNumber);
            if (refreshNumber != NULL)
                CFNumberGetValue(refreshNumber, kCFNumberIntType, &refreshRate);
        }
        crashlog_print("main display at startup was ");
        crashlog_print_num(bounds.size.width);
        crashlog_print("x");
        crashlog_print_num(bounds.size.height);
        crashlog_print(" / ");
        crashlog_print_num(startupDepth);
        crashlog_print(" bits / ");
        crashlog_print_num(refreshRate);
        crashlog_print(" Hz\n");
        if (startupDepth != 8 && startupDepth != 16) {
            exactMatch = 0;
            mode = CGDisplayBestModeForParameters(CGMainDisplayID(), 16, bounds.size.width,
                                                  bounds.size.height, &exactMatch);
            if (mode != NULL) {
                CFDictionaryGetValueIfPresent(mode, CFSTR("BitsPerPixel"), (const void **)&depthNumber);
                if (depthNumber != NULL) {
                    CFNumberGetValue(depthNumber, kCFNumberIntType, &depth);
                    if (depth != 16) {
                        mode = CGDisplayBestModeForParameters(CGMainDisplayID(), 8, bounds.size.width,
                                                              bounds.size.height, &exactMatch);
                        if (mode != NULL) {
                            /* BUG: passes the CFNumberRef, not its address */
                            CFDictionaryGetValueIfPresent(mode, CFSTR("BitsPerPixel"),
                                                          (const void **)depthNumber);
                            if (depthNumber != NULL)
                                CFNumberGetValue(depthNumber, kCFNumberIntType, &depth);
                        }
                    }
                    if ((exactMatch || depth == 16 || depth == 8)
                            && CGBeginDisplayConfiguration(&config) == kCGErrorSuccess) {
                        FadeScreenOut();
                        CGConfigureDisplayMode(config, CGMainDisplayID(), mode);
                        CGCompleteDisplayConfiguration(config, kCGConfigureForAppOnly);
                    } else {
                        CGCancelDisplayConfiguration(config);
                        FatalStartupError(kNoDepthAlert);
                    }
                }
            }
        }
    } else {
        mainScreenDevice = GetMainDevice();
        GetAvailableWindowPositioningBounds(mainScreenDevice, &screenMinusDockRect);
        startupDepth = (*(*mainScreenDevice)->gdPMap)->pixelSize;
    }
    mainScreenDevice = GetMainDevice();
    if (useLegacyRenderingPipeline) {
        if ((*(*mainScreenDevice)->gdPMap)->pixelSize != 8
                && (*(*mainScreenDevice)->gdPMap)->pixelSize != 16)
            FatalStartupError(kModeFailAlert);
    }
    GetPixBounds((*mainScreenDevice)->gdPMap, &mainDeviceInitBounds);
    InitCluts();
#else
    int32_t flags;
    int32_t width;
    int32_t height;
    Boolean fits;

    flags = (settings.windowed != 0 ? 0 : SETDISPLAYFULLSCREEN) | SETDISPLAYOFFSCREEN;
    width = GetSystemMetrics(SM_CXSCREEN);
    height = GetSystemMetrics(SM_CYSCREEN);
    fits = (flags & SETDISPLAYFULLSCREEN) || width > 1024;
    if (!fits || SetDisplayToSize(1024, 768, kModeDepth, flags) != 0) {
        if (SetDisplayToSize(kMinWidth, kMinHeight, kModeDepth, flags) != 0)
            FatalStartupError(kModeFailAlert);
    }
    mainDeviceInitBounds.top = 0;
    mainDeviceInitBounds.left = 0;
    mainDeviceInitBounds.bottom = ScreenHeight;
    mainDeviceInitBounds.right = ScreenWidth;
#endif
}

// FUNCTION: EVNOVA 0x004b4690
// MAC: _ResetGameData i386 0x0001de0c ppc 0x00022640
void ResetGameData(void)
{
    short i;

    for (i = 0; i < kMaxPersons; i++) {
        if (personData[i].aiType >= 1) {
            personData[i].loaded = 1;
            personData[i].grudge = 0;
        }
    }
    for (i = 0; i < kMaxStellars; i++) {
        if ((stellarData[i].flags2 & kSpobAlwaysDominated) != 0)
            stellarData[i].dominated = 1;
        else
            stellarData[i].dominated = 0;
        if ((stellarData[i].flags2 & kSpobStartsDestroyed) != 0) {
            stellarData[i].strengthLeft = -1;
#if NOVA_VER <= 10008
            stellarData[i].deadDaysLeft = stellarData[i].deadDays;
#else
            if (stellarData[i].deadDays >= 0)
                stellarData[i].deadDaysLeft = stellarData[i].deadDays;
            else
                stellarData[i].deadDaysLeft = 1;
#endif
        } else {
            stellarData[i].strengthLeft = stellarData[i].strength;
            stellarData[i].deadDaysLeft = 0;
        }
    }
    for (i = 0; i < kMaxMissionBits; i++)
        missionBit[i] = 0;
    for (i = 0; i < kMaxDisasters; i++)
        disasterData[i].countdown = 0;
    for (i = 0; i < kMaxBeams; i++)
        beamData[i].state = -2;
    for (i = 0; i < kMaxShots; i++)
        shotData[i].life = kShotDeadLife;
    for (i = 0; i < kMaxBoxes; i++)
        boxData[i].timer = -2.0f;
    for (i = 0; i < kMaxNebulae; i++) {
        nebulaData[i].explored = 0;
        nebulaData[i].loaded = 0;
    }
    RandomizeStars();
    dockPermission = dockTarget = -1;
    GetCurrentDate(&gameTime);
    gameTime.year += kGameYearOffset;
    CopyLiteral(lastPlayerName, "");
    CopyLiteral(playerName, "No Name");
    CopyLiteral(shipName, "No Name");
    lastShipAIDispatched = 1;
    hypergateMapMode = 0;
    seenIntroScreen = 0;
}

#if TARGET_OS_MAC
/* unused */
// MAC: _MeasureProcessorSpeed i386 0x0001dfea ppc 0x00022904
void MeasureProcessorSpeed(void)
{
    int32_t counts[10];
    int32_t total;
    uint32_t start;
    int32_t average;
    int32_t i;

    total = 0;
    for (i = 0; i < 10; i++) {
        counts[i] = 0;
        start = TickCount();
        while (TickCount() <= start + 2)
            counts[i]++;
        total += counts[i];
    }
    average = total / 10.0;
    userSpeedSetting = 7200.0f / average;
    if (userSpeedSetting > 3.0)
        userSpeedSetting = 3.0;
    else if (userSpeedSetting < 1.05)
        userSpeedSetting = 1.0;
}

/* unused */
// MAC: _EmergencyBail i386 0x0001e091 ppc 0x00022a18
void EmergencyBail(void)
{
    ST_Close();
}

/* unused */
// MAC: _SWAddFramesFromSinglePictXY i386 0x0001e09a ppc 0x00022a1c
short SWAddFramesFromSinglePictXY(SpriteWorldPtr destSpriteWorldP, SpritePtr srcSpriteP,
        short pictResID, short maskResID, short frameWidth, short frameHeight,
        short borderWidth, short borderHeight, short maxFrames, MaskType maskType)
{
    short err;
    PicHandle tempPic;
    CGrafPtr tempPictGWorldP;
    CGrafPtr tempMaskGWorldP;
    CGrafPtr tempTempMaskGWorldP;
    FramePtr newFrameP;
    Rect frameRect;
    short frame;
    Boolean needToInvertMask;

    err = noErr;

    if (destSpriteWorldP == NULL)
        SWAssertFail(kEngineSourceDir "Setup.c", 4047);

    tempPictGWorldP = NULL;
    tempMaskGWorldP = NULL;
    needToInvertMask = true;

    tempPic = GetPicture(pictResID);
    if (tempPic == NULL) {
        err = MemError();
        if (err == noErr)
            err = resNotFound;
    } else {
        ReleaseResource((Handle)tempPic);
    }

    if (err == noErr) {
        err = SWCreateGWorldFromPictResource(destSpriteWorldP, &tempPictGWorldP, pictResID);
        if (err == noErr && maskType != kNoMask)
            err = SWCreateGWorldFromPictResource(destSpriteWorldP, &tempMaskGWorldP, maskResID);

        if (err == noErr) {
            if (pictResID == maskResID && tempMaskGWorldP != NULL) {
                err = SWCreatePixelMaskFromGWorld(tempPictGWorldP, tempMaskGWorldP, NULL);
                needToInvertMask = false;
                if (destSpriteWorldP->pixelDepth <= 8 && (maskType & kRegionMask) != 0) {
                    SWInvertGWorld(tempMaskGWorldP);
                    needToInvertMask = true;
                }
            } else if ((maskType & kPixelMask) != 0) {
                SWFixImageGWorld(tempPictGWorldP, tempMaskGWorldP, NULL);
                SetPort((GrafPtr)tempMaskGWorldP);
                ForeColor(blackColor);
                BackColor(whiteColor);
                InvertRect(GetWindowPortRect(GetWindowFromPort(tempMaskGWorldP)));
                needToInvertMask = true;
            }
        }

        if (maxFrames == 0) {
            maxFrames = (GetWindowPortRect(GetWindowFromPort(tempPictGWorldP))->right / frameWidth) *
                        (GetWindowPortRect(GetWindowFromPort(tempPictGWorldP))->bottom / frameHeight);
        }

        if (err == noErr)
            err = SWCreateFrameFromGWorldAndRectStart(&tempTempMaskGWorldP, frameWidth,
                    frameHeight, maskType);

        if (err == noErr) {
            frameRect.left = 0;
            frameRect.top = 0;
            frameRect.right = frameWidth;
            frameRect.bottom = frameHeight;

            for (frame = 0; frame < maxFrames; frame++) {
                err = SWCreateFrameFromGWorldAndRectPartial(&newFrameP, tempPictGWorldP,
                        tempMaskGWorldP, tempTempMaskGWorldP, &frameRect, maskType);

                if (err == noErr) {
                    err = SWAddFrame(srcSpriteP, newFrameP);
                    if (frame < maxFrames - 1) {
                        frameRect.left += frameWidth + borderWidth;
                        frameRect.right = frameRect.left + frameWidth;
                        if (frameRect.right >
                                GetWindowPortRect(GetWindowFromPort(tempPictGWorldP))->right) {
                            frameRect.left = 0;
                            frameRect.right = frameWidth;
                            frameRect.top += frameHeight + borderHeight;
                            frameRect.bottom = frameRect.top + frameHeight;

                            if (frameRect.bottom >
                                    GetWindowPortRect(GetWindowFromPort(tempPictGWorldP))->bottom)
                                err = kOutOfRangeErr;
                        }
                    }
                }

                if (err != noErr) {
                    SWDisposeFrame(&newFrameP);
                    break;
                }
            }

            SWCreateFrameFromGWorldAndRectFinish(tempTempMaskGWorldP);
        }

        if (err == noErr) {
            if ((maskType & kPixelMask) != 0) {
                if (destSpriteWorldP->pixelDepth <= 8 && needToInvertMask)
                    SWInvertGWorld(tempMaskGWorldP);
            } else {
                if (tempMaskGWorldP != NULL) {
                    DisposeGWorld(tempMaskGWorldP);
                    tempMaskGWorldP = NULL;
                }
            }

            SWSetSpriteFrameRange(srcSpriteP, 0, maxFrames - 1);
            SWSetCurrentFrameIndex(srcSpriteP, 0);
        }
    }

    SWSetStickyIfError(err);
    return err;
}

#endif

// FUNCTION: EVNOVA 0x004b4cf0
// MAC: _ConvertSpriteToRLE i386 0x0001e489 ppc 0x00022d98
short ConvertSpriteToRLE(SpriteRec *set)
{
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    Rect *r;
#else
    Rect r;
#endif
    short i;
    short err;

    if (set->frameArray[0]->framePort != NULL) {
#if !TARGET_OS_MAC && NOVA_VER <= 10006
        r = GetCPortPortRect(set->frameArray[0]->framePort);
        if ((r->right - r->left) * (r->bottom - r->top) !=
#else
        r = *GetCPortPortRect(set->frameArray[0]->framePort);
        if ((int32_t)(r.right - r.left) * (r.bottom - r.top) !=
#endif
            (set->frameArray[0]->frameRect.right - set->frameArray[0]->frameRect.left) * set->numFrames *
            (set->frameArray[0]->frameRect.bottom - set->frameArray[0]->frameRect.top)) {
            crashlog("error - bad sprite image size");
            return -1;
        }
    }
    err = SWCreateRLEData(set, 0);
    if (err != noErr)
        return err;
    if (set->frameArray[0]->framePort != NULL)
        DisposeGWorld(set->frameArray[0]->framePort);
    if (set->frameArray[0]->maskPort != NULL)
        DisposeGWorld(set->frameArray[0]->maskPort);
#if TARGET_OS_MAC
    if (set->frameArray[0]->maskRgn != NULL)
        DisposeRgn(set->frameArray[0]->maskRgn);
#endif
    for (i = 0; i < set->maxFrames; i++) {
        set->frameArray[i]->framePort = NULL;
#if TARGET_OS_MAC
        set->frameArray[i]->frameDevice = NULL;
        set->frameArray[i]->framePixHndl = NULL;
        set->frameArray[i]->maskPort = NULL;
        set->frameArray[i]->maskDevice = NULL;
        set->frameArray[i]->maskPixHndl = NULL;
        set->frameArray[i]->maskRgn = NULL;
#elif NOVA_VER <= 10006
        set->frameArray[i]->framePixHndl = NULL;
        set->frameArray[i]->maskPort = NULL;
        set->frameArray[i]->maskPixHndl = NULL;
#else
        set->frameArray[i]->framePix = NULL;
        set->frameArray[i]->maskPort = NULL;
        set->frameArray[i]->maskPix = NULL;
#endif
    }
    if (err == noErr) {
        set->sharedPictGWorld = NULL;
        set->sharedMaskGWorld = NULL;
    }
#if NOVA_VER > 10004
    SWLockSprite(set);
#endif
    return err;
}

#if TARGET_OS_MAC
extern SpinRes spriteInfo;
SpinHandle spriteInfoHand;
#else
SpinRes spriteInfo;
SpinHandle spriteInfoHand;
#endif

/* NULL for what the caller can spare */
// FUNCTION: EVNOVA 0x004b4e10
// MAC: _GetSpriteInfo i386 0x0001bf80 ppc 0x000200a0
Boolean GetSpriteInfo(short id, short *spriteID, short *maskID, short *xSize,
                  short *ySize, short *xTiles, short *yTiles)
{
    spriteInfoHand = (SpinHandle)GetResource(kSpinType, id);
    if (spriteInfoHand != NULL) {
        if (spriteID != NULL)
            *spriteID = (*spriteInfoHand)->spriteID;
        if (maskID != NULL)
            *maskID = (*spriteInfoHand)->maskID;
        if (xSize != NULL)
            *xSize = (*spriteInfoHand)->xSize;
        if (ySize != NULL)
            *ySize = (*spriteInfoHand)->ySize;
        if (xTiles != NULL)
            *xTiles = (*spriteInfoHand)->xTiles;
        if (yTiles != NULL)
            *yTiles = (*spriteInfoHand)->yTiles;
#if NOVA_VER <= 10001
        spriteInfoResFile = HomeResFile((Handle)spriteInfoHand);
        if (spriteInfoResFile <= 1)
            spriteInfoResFile = spriteResFile;
#endif
        ReleaseResource((Handle)spriteInfoHand);
        return 1;
    }
    return 0;
}

#if TARGET_OS_MAC
extern ShanRes shipSpriteInfo;
ShanRes **shipSpriteInfoHand;
#else
ShanRes shipSpriteInfo;
ShanRes **shipSpriteInfoHand;
#endif
short firstShipGlowIndex;
short firstShipLightIndex;
short firstShipAltIndex;
short firstShipWeapIndex;
short firstShipShieldIndex;
#if NOVA_VER <= 10001
short spriteInfoResFile;
short spriteResFile;
short oldResFile;
#endif
short shipSpriteLoaded[kMaxShipTypes][kShipSprites];
Rect mainWindRect;
Rect mainDeviceInitBounds;
Ptr fullScreenRestore;

// FUNCTION: EVNOVA 0x004b4ee0
// MAC: _LoadExtendedShipSprites i386 0x000226af ppc 0x00026b28
short LoadExtendedShipSprites(short shipType)
{
    short total;
    short spinID;
    short maskID;
    short xSize;
    short ySize;
    short setCount;
    short i;
    short err;
    short count;
    short j;

    total = 0;
    shipSpriteInfoHand = (ShanRes **)GetResource(kShanType, shipType + kFirstResourceID);
    if (shipSpriteInfoHand != NULL) {
        LockAHandle((Handle)shipSpriteInfoHand);

        spinID = (*shipSpriteInfoHand)->baseImageID;
        maskID = (*shipSpriteInfoHand)->baseMaskID;
        xSize = (*shipSpriteInfoHand)->baseXSize;
        ySize = (*shipSpriteInfoHand)->baseYSize;
#if NOVA_VER <= 10001
        spriteInfoResFile = HomeResFile((Handle)shipSpriteInfoHand);
        if (spriteInfoResFile <= 1)
            spriteInfoResFile = spriteResFile;
#endif
        shipClass[shipType].framesPer = (*shipSpriteInfoHand)->framesPer;
        if (shipClass[shipType].framesPer == 0)
            shipClass[shipType].framesPer = 36;
        setCount = (*shipSpriteInfoHand)->baseSetCount;
        if (setCount <= 0)
            setCount = 1;
        if (settings.shipAnimations != 0) {
            count = setCount * shipClass[shipType].framesPer;
        } else {
            count = shipClass[shipType].framesPer;
        }
        shipClass[shipType].weapDecay = (*shipSpriteInfoHand)->weapDecay * 0.333;

        i = FindPriorLoadedShipSprite(spinID, shipType, kBaseSprite);
        if (i != -1) {
            SWCloneSprite(masterShipSprite[i], &masterShipSprite[shipType], NULL);
            SWLockSprite(masterShipSprite[shipType]);
            shipSpriteLoaded[shipType][kBaseSprite] = spinID;
            shipClass[shipType].spriteIndex = i;
        } else {
            if (ResourceExists((gSpriteWorld->pixelDepth == 16) ? kRLEDResType : kRLE8ResType, spinID)) {
                err = SWCreateSpriteFromRLEResource(&masterShipSprite[shipType], NULL,
                                                    spinID, count, 0);
                if (err != noErr)
                    LogAndReportError("error loading ship base sprite from RLE, " kShanTypeName " ID ",
                                      kRLELoadError, shipType + kFirstResourceID, err);
                SWLockSprite(masterShipSprite[shipType]);
            } else {
                err = SWCreateSpriteFromSinglePictXY(gSpriteWorld, &masterShipSprite[shipType],
                                                     NULL, spinID, maskID, xSize, ySize, 0, 0,
                                                     shipClass[shipType].framesPer * setCount, 1);
                if (err != noErr)
                    LogAndReportError("error loading ship base sprite from PICT, " kShanTypeName " ID ",
                                      kPictLoadError, shipType + kFirstResourceID, err);
#if NOVA_VER <= 10004
                masterShipSprite[shipType]->numFrames = shipClass[shipType].framesPer * setCount;
#endif
                SWLockSprite(masterShipSprite[shipType]);
                err = ConvertSpriteToRLE(masterShipSprite[shipType]);
                if (err != noErr)
                    LogAndReportError("error converting ship base sprite to RLE, " kShanTypeName " ID ",
                                      kRLEConvertError, shipType + kFirstResourceID, err);
#if NOVA_VER > 10004
                masterShipSprite[shipType]->numFrames = shipClass[shipType].framesPer * setCount;
#endif
#if NOVA_VER <= 10001
                EmptySpriteLoadHook(spriteResFile);
#endif
            }
        }
        shipSpriteLoaded[shipType][kBaseSprite] = spinID;
        total += masterShipSprite[shipType]->numFrames;

        shipClass[shipType].shanFlags = (*shipSpriteInfoHand)->flags;
        shipClass[shipType].animDelay = (*shipSpriteInfoHand)->animDelay;
        shipClass[shipType].transparency = (int)(*shipSpriteInfoHand)->baseTransparency;
        if (settings.shipAnimations != 0)
            shipClass[shipType].baseSets = setCount;
        else
            shipClass[shipType].baseSets = 1;

        if ((*shipSpriteInfoHand)->altImageID > 0 && (*shipSpriteInfoHand)->altSetCount > 0) {
            if (settings.shipAnimations != 0)
                shipClass[shipType].altSets = (*shipSpriteInfoHand)->altSetCount;
            else
                shipClass[shipType].altSets = 1;
            spinID = (*shipSpriteInfoHand)->altImageID;
            maskID = (*shipSpriteInfoHand)->altMaskID;
            xSize = (*shipSpriteInfoHand)->altXSize;
            ySize = (*shipSpriteInfoHand)->altYSize;

            i = FindPriorLoadedShipSprite(spinID, shipType, kAltSprite);
            if (i != -1) {
                SWCloneSprite(masterShipAltSprite[i], &masterShipAltSprite[shipType], NULL);
                SWLockSprite(masterShipAltSprite[shipType]);
            } else {
                if (ResourceExists((gSpriteWorld->pixelDepth == 16) ? kRLEDResType : kRLE8ResType, spinID)) {
                    err = SWCreateSpriteFromRLEResource(&masterShipAltSprite[shipType], NULL,
                                                        spinID,
                                                        shipClass[shipType].altSets *
                                                            shipClass[shipType].framesPer, 0);
                    if (err != noErr)
                        LogAndReportError("error loading ship alt sprite from RLE, " kShanTypeName " ID ",
                                          kRLELoadError, shipType + kFirstResourceID, err);
                    SWLockSprite(masterShipAltSprite[shipType]);
                } else {
                    err = SWCreateSpriteFromSinglePictXY(gSpriteWorld,
                                                         &masterShipAltSprite[shipType], NULL,
                                                         spinID, maskID, xSize, ySize, 0, 0,
                                                         shipClass[shipType].framesPer *
                                                             shipClass[shipType].altSets, 1);
                    if (err != noErr)
                        LogAndReportError("error loading ship alt sprite from PICT, " kShanTypeName " ID ",
                                          kPictLoadError, shipType + kFirstResourceID, err);
                    masterShipAltSprite[shipType]->numFrames =
                        shipClass[shipType].framesPer * shipClass[shipType].altSets;
                    SWLockSprite(masterShipAltSprite[shipType]);
                    err = ConvertSpriteToRLE(masterShipAltSprite[shipType]);
                    if (err != noErr)
                        LogAndReportError("error converting ship alt sprite to RLE, " kShanTypeName " ID ",
                                          kRLEConvertError, shipType + kFirstResourceID, err);
                }
            }
            shipSpriteLoaded[shipType][kAltSprite] = spinID;
            total += masterShipAltSprite[shipType]->numFrames;
        }

        if ((*shipSpriteInfoHand)->glowImageID > 0 && settings.engineGlows != 0) {
            spinID = (*shipSpriteInfoHand)->glowImageID;
            maskID = (*shipSpriteInfoHand)->glowMaskID;
            xSize = (*shipSpriteInfoHand)->glowXSize;
            ySize = (*shipSpriteInfoHand)->glowYSize;

            i = FindPriorLoadedShipSprite(spinID, shipType, kGlowSprite);
            if (i != -1) {
                SWCloneSprite(masterShipGlowSprite[i], &masterShipGlowSprite[shipType], NULL);
                SWLockSprite(masterShipGlowSprite[shipType]);
            } else {
                if (ResourceExists((gSpriteWorld->pixelDepth == 16) ? kRLEDResType : kRLE8ResType, spinID)) {
                    err = SWCreateSpriteFromRLEResource(&masterShipGlowSprite[shipType], NULL,
                                                        spinID, count, 0);
                    if (err != noErr)
                        LogAndReportError("error loading ship glow sprite from RLE, " kShanTypeName " ID ",
                                          kRLELoadError, shipType + kFirstResourceID, err);
                    SWLockSprite(masterShipGlowSprite[shipType]);
                } else {
                    err = SWCreateSpriteFromSinglePictXY(gSpriteWorld,
                                                         &masterShipGlowSprite[shipType], NULL,
                                                         spinID, maskID, xSize, ySize, 0, 0,
                                                         shipClass[shipType].framesPer * setCount, 1);
                    if (err != noErr)
                        LogAndReportError("error loading ship glow sprite from PICT, " kShanTypeName " ID ",
                                          kPictLoadError, shipType + kFirstResourceID, err);
                    masterShipGlowSprite[shipType]->numFrames =
                        shipClass[shipType].framesPer * setCount;
                    SWLockSprite(masterShipGlowSprite[shipType]);
                    err = ConvertSpriteToRLE(masterShipGlowSprite[shipType]);
                    if (err != noErr)
                        LogAndReportError("error converting ship glow sprite to RLE, " kShanTypeName " ID ",
                                          kRLEConvertError, shipType + kFirstResourceID, err);
                }
            }
            shipSpriteLoaded[shipType][kGlowSprite] = spinID;
            total += masterShipGlowSprite[shipType]->numFrames;
        }

        if ((*shipSpriteInfoHand)->lightImageID > 0 && settings.runningLights != 0) {
            spinID = (*shipSpriteInfoHand)->lightImageID;
            maskID = (*shipSpriteInfoHand)->lightMaskID;
            xSize = (*shipSpriteInfoHand)->lightXSize;
            ySize = (*shipSpriteInfoHand)->lightYSize;

            i = FindPriorLoadedShipSprite(spinID, shipType, kLightSprite);
            if (i != -1) {
                SWCloneSprite(masterShipLightSprite[i], &masterShipLightSprite[shipType], NULL);
                SWLockSprite(masterShipLightSprite[shipType]);
            } else {
                if (ResourceExists((gSpriteWorld->pixelDepth == 16) ? kRLEDResType : kRLE8ResType, spinID)) {
                    err = SWCreateSpriteFromRLEResource(&masterShipLightSprite[shipType], NULL,
                                                        spinID, count, 0);
                    if (err != noErr)
                        LogAndReportError("error loading ship light sprite from RLE, " kShanTypeName " ID ",
                                          kRLELoadError, shipType + kFirstResourceID, err);
                    SWLockSprite(masterShipLightSprite[shipType]);
                } else {
                    err = SWCreateSpriteFromSinglePictXY(gSpriteWorld,
                                                         &masterShipLightSprite[shipType], NULL,
                                                         spinID, maskID, xSize, ySize, 0, 0,
                                                         shipClass[shipType].framesPer * setCount, 1);
                    if (err != noErr)
                        LogAndReportError("error loading ship light sprite from PICT, " kShanTypeName " ID ",
                                          kPictLoadError, shipType + kFirstResourceID, err);
                    masterShipLightSprite[shipType]->numFrames =
                        shipClass[shipType].framesPer * setCount;
                    SWLockSprite(masterShipLightSprite[shipType]);
                    err = ConvertSpriteToRLE(masterShipLightSprite[shipType]);
                    if (err != noErr)
                        LogAndReportError("error converting ship light sprite to RLE, " kShanTypeName " ID ",
                                          kRLEConvertError, shipType + kFirstResourceID, err);
                }
            }
            shipClass[shipType].blinkMode = (*shipSpriteInfoHand)->blinkMode;
            for (j = 0; j < kBlinkValues; j++)
                shipClass[shipType].blinkValue[j] = (*shipSpriteInfoHand)->blinkValue[j];
            if (shipClass[shipType].blinkMode == kBlinkTriangle && shipClass[shipType].blinkValue[2] > 31)
                shipClass[shipType].blinkValue[2] = 31;
            if (shipClass[shipType].blinkMode == kBlinkRandom && shipClass[shipType].blinkValue[1] > 31)
                shipClass[shipType].blinkValue[1] = 31;
            shipSpriteLoaded[shipType][kLightSprite] = spinID;
            total += masterShipLightSprite[shipType]->numFrames;
        }

        if ((*shipSpriteInfoHand)->weapImageID > 0 && settings.weaponEffects != 0) {
            spinID = (*shipSpriteInfoHand)->weapImageID;
            maskID = (*shipSpriteInfoHand)->weapMaskID;
            xSize = (*shipSpriteInfoHand)->weapXSize;
            ySize = (*shipSpriteInfoHand)->weapYSize;

            i = FindPriorLoadedShipSprite(spinID, shipType, kWeaponSprite);
            if (i != -1) {
                SWCloneSprite(masterShipWeaponSprite[i], &masterShipWeaponSprite[shipType], NULL);
                SWLockSprite(masterShipWeaponSprite[shipType]);
            } else {
                if (ResourceExists((gSpriteWorld->pixelDepth == 16) ? kRLEDResType : kRLE8ResType, spinID)) {
                    err = SWCreateSpriteFromRLEResource(&masterShipWeaponSprite[shipType], NULL,
                                                        spinID, count, 0);
                    if (err != noErr)
                        LogAndReportError("error loading ship weapon sprite from RLE, " kShanTypeName " ID ",
                                          kRLELoadError, shipType + kFirstResourceID, err);
                    SWLockSprite(masterShipWeaponSprite[shipType]);
                } else {
                    err = SWCreateSpriteFromSinglePictXY(gSpriteWorld,
                                                         &masterShipWeaponSprite[shipType], NULL,
                                                         spinID, maskID, xSize, ySize, 0, 0,
                                                         shipClass[shipType].framesPer * setCount, 1);
                    if (err != noErr)
                        LogAndReportError("error loading ship weapon sprite from PICT, " kShanTypeName " ID ",
                                          kPictLoadError, shipType + kFirstResourceID, err);
                    masterShipWeaponSprite[shipType]->numFrames =
                        shipClass[shipType].framesPer * setCount;
                    SWLockSprite(masterShipWeaponSprite[shipType]);
                    err = ConvertSpriteToRLE(masterShipWeaponSprite[shipType]);
                    if (err != noErr)
                        LogAndReportError("error converting ship weapon sprite to RLE, " kShanTypeName " ID ",
                                          kRLEConvertError, shipType + kFirstResourceID, err);
                }
            }
            shipSpriteLoaded[shipType][kWeaponSprite] = spinID;
            total += masterShipWeaponSprite[shipType]->numFrames;
        }

        if ((*shipSpriteInfoHand)->shieldImageID > 0) {
            spinID = (*shipSpriteInfoHand)->shieldImageID;
            maskID = (*shipSpriteInfoHand)->shieldMaskID;
            xSize = (*shipSpriteInfoHand)->shieldXSize;
            ySize = (*shipSpriteInfoHand)->shieldYSize;

            i = FindPriorLoadedShipSprite(spinID, shipType, kShieldSprite);
            if (i != -1) {
                SWCloneSprite(masterShipShieldSprite[i], &masterShipShieldSprite[shipType], NULL);
                SWLockSprite(masterShipShieldSprite[shipType]);
            } else {
                if (ResourceExists((gSpriteWorld->pixelDepth == 16) ? kRLEDResType : kRLE8ResType, spinID)) {
                    err = SWCreateSpriteFromRLEResource(&masterShipShieldSprite[shipType], NULL,
                                                        spinID, count, 0);
                    if (err != noErr)
                        LogAndReportError("error loading ship shield sprite from RLE, " kShanTypeName " ID ",
                                          kRLELoadError, shipType + kFirstResourceID, err);
                    SWLockSprite(masterShipShieldSprite[shipType]);
                } else {
                    err = SWCreateSpriteFromSinglePictXY(gSpriteWorld,
                                                         &masterShipShieldSprite[shipType], NULL,
                                                         spinID, maskID, xSize, ySize, 0, 0, 0, 1);
                    if (err != noErr)
                        LogAndReportError("error loading ship shield sprite from PICT, " kShanTypeName " ID ",
                                          kPictLoadError, shipType + kFirstResourceID, err);
                    SWLockSprite(masterShipShieldSprite[shipType]);
                    err = ConvertSpriteToRLE(masterShipShieldSprite[shipType]);
                    if (err != noErr)
                        LogAndReportError("error converting ship shield sprite to RLE, " kShanTypeName " ID ",
                                          kRLEConvertError, shipType + kFirstResourceID, err);
                }
            }
            shipSpriteLoaded[shipType][kShieldSprite] = spinID;
            total += masterShipShieldSprite[shipType]->numFrames;
        }

        shipClass[shipType].weapPos[0][0].h = (*shipSpriteInfoHand)->mountPos[0].x[0];
        shipClass[shipType].weapPos[0][0].v = (*shipSpriteInfoHand)->mountPos[0].y[0];
        shipClass[shipType].weapPos[0][1].h = (*shipSpriteInfoHand)->mountPos[0].x[1];
        shipClass[shipType].weapPos[0][1].v = (*shipSpriteInfoHand)->mountPos[0].y[1];
        shipClass[shipType].weapPos[0][2].h = (*shipSpriteInfoHand)->mountPos[0].x[2];
        shipClass[shipType].weapPos[0][2].v = (*shipSpriteInfoHand)->mountPos[0].y[2];
        shipClass[shipType].weapPos[0][3].h = (*shipSpriteInfoHand)->mountPos[0].x[3];
        shipClass[shipType].weapPos[0][3].v = (*shipSpriteInfoHand)->mountPos[0].y[3];
        shipClass[shipType].weapPos[1][0].h = (*shipSpriteInfoHand)->mountPos[1].x[0];
        shipClass[shipType].weapPos[1][0].v = (*shipSpriteInfoHand)->mountPos[1].y[0];
        shipClass[shipType].weapPos[1][1].h = (*shipSpriteInfoHand)->mountPos[1].x[1];
        shipClass[shipType].weapPos[1][1].v = (*shipSpriteInfoHand)->mountPos[1].y[1];
        shipClass[shipType].weapPos[1][2].h = (*shipSpriteInfoHand)->mountPos[1].x[2];
        shipClass[shipType].weapPos[1][2].v = (*shipSpriteInfoHand)->mountPos[1].y[2];
        shipClass[shipType].weapPos[1][3].h = (*shipSpriteInfoHand)->mountPos[1].x[3];
        shipClass[shipType].weapPos[1][3].v = (*shipSpriteInfoHand)->mountPos[1].y[3];
        shipClass[shipType].weapPos[2][0].h = (*shipSpriteInfoHand)->mountPos[2].x[0];
        shipClass[shipType].weapPos[2][0].v = (*shipSpriteInfoHand)->mountPos[2].y[0];
        shipClass[shipType].weapPos[2][1].h = (*shipSpriteInfoHand)->mountPos[2].x[1];
        shipClass[shipType].weapPos[2][1].v = (*shipSpriteInfoHand)->mountPos[2].y[1];
        shipClass[shipType].weapPos[2][2].h = (*shipSpriteInfoHand)->mountPos[2].x[2];
        shipClass[shipType].weapPos[2][2].v = (*shipSpriteInfoHand)->mountPos[2].y[2];
        shipClass[shipType].weapPos[2][3].h = (*shipSpriteInfoHand)->mountPos[2].x[3];
        shipClass[shipType].weapPos[2][3].v = (*shipSpriteInfoHand)->mountPos[2].y[3];
        shipClass[shipType].weapPos[3][0].h = (*shipSpriteInfoHand)->mountPos[3].x[0];
        shipClass[shipType].weapPos[3][0].v = (*shipSpriteInfoHand)->mountPos[3].y[0];
        shipClass[shipType].weapPos[3][1].h = (*shipSpriteInfoHand)->mountPos[3].x[1];
        shipClass[shipType].weapPos[3][1].v = (*shipSpriteInfoHand)->mountPos[3].y[1];
        shipClass[shipType].weapPos[3][2].h = (*shipSpriteInfoHand)->mountPos[3].x[2];
        shipClass[shipType].weapPos[3][2].v = (*shipSpriteInfoHand)->mountPos[3].y[2];
        shipClass[shipType].weapPos[3][3].h = (*shipSpriteInfoHand)->mountPos[3].x[3];
        shipClass[shipType].weapPos[3][3].v = (*shipSpriteInfoHand)->mountPos[3].y[3];

        shipClass[shipType].weapPosZ[0][0] = (*shipSpriteInfoHand)->mountPosZ[0][0];
        shipClass[shipType].weapPosZ[0][1] = (*shipSpriteInfoHand)->mountPosZ[0][1];
        shipClass[shipType].weapPosZ[0][2] = (*shipSpriteInfoHand)->mountPosZ[0][2];
        shipClass[shipType].weapPosZ[0][3] = (*shipSpriteInfoHand)->mountPosZ[0][3];
        shipClass[shipType].weapPosZ[1][0] = (*shipSpriteInfoHand)->mountPosZ[1][0];
        shipClass[shipType].weapPosZ[1][1] = (*shipSpriteInfoHand)->mountPosZ[1][1];
        shipClass[shipType].weapPosZ[1][2] = (*shipSpriteInfoHand)->mountPosZ[1][2];
        shipClass[shipType].weapPosZ[1][3] = (*shipSpriteInfoHand)->mountPosZ[1][3];
        shipClass[shipType].weapPosZ[2][0] = (*shipSpriteInfoHand)->mountPosZ[2][0];
        shipClass[shipType].weapPosZ[2][1] = (*shipSpriteInfoHand)->mountPosZ[2][1];
        shipClass[shipType].weapPosZ[2][2] = (*shipSpriteInfoHand)->mountPosZ[2][2];
        shipClass[shipType].weapPosZ[2][3] = (*shipSpriteInfoHand)->mountPosZ[2][3];
        shipClass[shipType].weapPosZ[3][0] = (*shipSpriteInfoHand)->mountPosZ[3][0];
        shipClass[shipType].weapPosZ[3][1] = (*shipSpriteInfoHand)->mountPosZ[3][1];
        shipClass[shipType].weapPosZ[3][2] = (*shipSpriteInfoHand)->mountPosZ[3][2];
        shipClass[shipType].weapPosZ[3][3] = (*shipSpriteInfoHand)->mountPosZ[3][3];

        shipClass[shipType].compress[0].x = (*shipSpriteInfoHand)->upCompressX * 0.01;
        shipClass[shipType].compress[0].y = (*shipSpriteInfoHand)->upCompressY * 0.01;
        shipClass[shipType].compress[1].x = (*shipSpriteInfoHand)->downCompressX * 0.01;
        shipClass[shipType].compress[1].y = (*shipSpriteInfoHand)->downCompressY * 0.01;

        for (i = 0; i <= 1; i++) {
            if (shipClass[shipType].compress[i].x <= 0.0f)
                shipClass[shipType].compress[i].x = 1.0f;
            if (shipClass[shipType].compress[i].y <= 0.0f)
                shipClass[shipType].compress[i].y = 1.0f;
        }

        AdjustHandleSize((Handle)shipSpriteInfoHand, sizeof(ShanRes));
        UnlockAHandle((Handle)shipSpriteInfoHand);
        ReleaseResource((Handle)shipSpriteInfoHand);
    }
    return total;
}

#if NOVA_VER <= 10001
/* empty */
void EmptySpriteLoadHook(short resFile)
{
}
#endif

EXTERN_C_BEGIN

// FUNCTION: EVNOVA 0x004b6620
// MAC: _ReportSpriteLoadError i386 0x0001ea6c ppc 0x0002337c
void ReportSpriteLoadError(short message, short resID, short err)
{
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    char messageText[256];
    unsigned char idText[256];
    unsigned char messagePStr[256];
    char errText[256];
    unsigned char errPStr[256];

    if (err != noErr) {
        GetIniIndString(messageText, kRuntimeErrorStrList, message);
        NumToString(resID, idText);
        if (err == resNotFound)
            GetIniIndString(errText, kErrorStrList, kStrResNotFound);
        else if (err == eofErr)
            GetIniIndString(errText, kErrorStrList, kStrEndOfFile);
        else if (err == kOutOfRangeErr)
            GetIniIndString(errText, kErrorStrList, kStrPictTooSmall);
        else if (err == memFullErr)
            GetIniIndString(errText, kErrorStrList, kStrOutOfMemory);
        else
            longToAscii(err, errText);
        CStr2PStr((char *)errPStr, errText);
        CStr2PStr((char *)messagePStr, messageText);
        ParamText(messagePStr, idText, errPStr, MakePStr("0"));
        StopAlert(kSpriteAlertID, 0);
    }
#else
    unsigned char messageText[256];
    unsigned char idText[256];
    unsigned char errText[256];
#if !TARGET_OS_MAC
    extern void NumToString(int value, unsigned char *str);
#endif

    if (err == noErr)
        return;
    GetIndString(messageText, kRuntimeErrorStrList, message);
    NumToString(resID, idText);
    if (err == resNotFound)
        GetIndString(errText, kErrorStrList, kStrResNotFound);
    else if (err == eofErr)
        GetIndString(errText, kErrorStrList, kStrEndOfFile);
    else if (err == kOutOfRangeErr)
        GetIndString(errText, kErrorStrList, kStrPictTooSmall);
    else if (err == memFullErr)
        GetIndString(errText, kErrorStrList, kStrOutOfMemory);
    else
        NumToString(err, errText);
    ParamText(messageText, idText, errText, "\p");
    StopAlert(kSpriteAlertID, 0);
#endif
}

EXTERN_C_END

// FUNCTION: EVNOVA 0x004b6760
// MAC: _FatalStartupError i386 0x0001e62f ppc 0x00022f78
void FatalStartupError(short index)
{
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    unsigned char pstr[256];
    char text[256];
    unsigned char *zero;

    GetIniIndString(text, kRuntimeErrorStrList, index);
    CStr2PStr((char *)pstr, text);
    zero = MakePStr("0");
    ParamText(pstr, zero, zero, zero);
#else
    unsigned char text[256];

#if TARGET_OS_MAC && !TARGET_API_MAC_CARBON
    DisposeGammaTools();
#endif
    GetIndString(text, kRuntimeErrorStrList, index);
    ParamText(text, "\p", "\p", "\p");
#endif
    StopAlert(kFatalAlertID, NULL);
    ExitToShell();
}

// FUNCTION: EVNOVA 0x004b67c0
// MAC: _FindPriorLoadedShipSprite i386 0x0001e5e4 ppc 0x00022f34
short FindPriorLoadedShipSprite(short spriteID, short count, short which)
{
    short i;

    for (i = 0; i < count; i++) {
        if (spriteID == shipSpriteLoaded[i][which])
            return i;
    }
    return -1;
}

#if TARGET_OS_MAC
// MAC: _PreflightMemoryUsageTotal i386 0x00022438 ppc 0x000268b0
int32_t PreflightMemoryUsageTotal(void)
{
    int32_t engineGlow;
    int32_t runningLights;
    int32_t weaponGlow;
    int32_t total;

    PreflightMemoryUsage(&total, &engineGlow, &runningLights, &weaponGlow);
    if (settings.runningLights)
        total += runningLights;
    if (settings.weaponEffects)
        total += weaponGlow;
    if (settings.engineGlows)
        total += engineGlow;
    return total;
}

// MAC: _PreflightMemoryUsage i386 0x00022214 ppc 0x00026624
void PreflightMemoryUsage(int32_t *base, int32_t *engineGlow, int32_t *runningLights, int32_t *weaponGlow)
{
    int32_t sizes[kShipSprites];
    short i;
    short j;
    short k;
    short id;
    Handle h;
    short baseSets;
    short altSets;
    int32_t total;

    for (i = 0; i < kMaxShipTypes; i++)
        for (k = 0; k < kShipSprites; k++)
            shipSpriteLoaded[i][k] = -1;
    *base = *engineGlow = *runningLights = *weaponGlow = 0;
    for (i = 0; i < kMaxShipTypes; i++) {
        shipSpriteInfoHand = NULL;
        shipSpriteInfoHand = (ShanRes **)GetResource(kShanType, i + kFirstResourceID);
        if (shipSpriteInfoHand == NULL)
            continue;
        baseSets = (*shipSpriteInfoHand)->baseSetCount;
        altSets = (*shipSpriteInfoHand)->altSetCount;
        if (baseSets < 1)
            baseSets = 1;
        if (altSets < 1)
            altSets = 1;
        for (j = 0; j < kShipSprites; j++) {
            sizes[j] = 0;
            if (j == kBaseSprite)
                id = (*shipSpriteInfoHand)->baseImageID;
            else if (j == kAltSprite)
                id = (*shipSpriteInfoHand)->altImageID;
            else if (j == kGlowSprite)
                id = (*shipSpriteInfoHand)->glowImageID;
            else if (j == kLightSprite)
                id = (*shipSpriteInfoHand)->lightImageID;
            else if (j == kWeaponSprite)
                id = (*shipSpriteInfoHand)->weapImageID;
            else if (j == kShieldSprite)
                id = (*shipSpriteInfoHand)->shieldImageID;
            if (id <= 0)
                continue;
            for (k = 0; k < i; k++) {
                if (shipSpriteLoaded[k][j] == id) {
                    id = -1;
                    break;
                }
            }
            if (id == -1)
                continue;
#if NOVA_VER <= 10010
            SetResLoad(false);
#endif
            h = GetResource((gSpriteWorld->pixelDepth == 16) ? kRLEDResType : kRLE8ResType, id);
            if (h != NULL) {
                sizes[j] = GetResourceSizeOnDisk(h);
                ReleaseResource(h);
            }
#if NOVA_VER <= 10010
            SetResLoad(true);
#endif
            shipSpriteLoaded[i][j] = id;
        }
        *base += sizes[kBaseSprite];
        *base += sizes[kAltSprite];
        *base += sizes[kShieldSprite];
        *engineGlow += sizes[kGlowSprite];
        *runningLights += sizes[kLightSprite];
        *weaponGlow += sizes[kWeaponSprite];
        total = 0;
        for (j = 0; j < kShipSprites; j++)
            total += sizes[j];
        ReleaseResource((Handle)shipSpriteInfoHand);
    }
}
#endif

// FUNCTION: EVNOVA 0x004b6810
// MAC: _DisposeClonedSprite i386 0x0001b3d0 ppc 0x0001f450
void DisposeClonedSprite(SpritePtr *p)
{
    SpritePtr q;

    if (p == NULL)
        return;
    q = *p;
    if (q == NULL)
        return;
    if (q->isEmptySprite != 0) {
        q->frameArray = NULL;
        q->numFrames = 0;
    }
    SWDisposeSprite(p);
}

#if TARGET_OS_MAC
#define kMemoryDlogID       5000
#define kDoneItem           1
#define kShipAnimsItem      3
#define kEngineGlowsItem    4
#define kRunningLightsItem  5
#define kWeaponGlowsItem    6

/* unused */
// MAC: _DoMemoryUsageDialog i386 0x00022492 ppc 0x0002693c
void DoMemoryUsageDialog(void)
{
    DialogPtr dlg;
    short itemHit;
    short itemType;
    Handle itemHand;
    Rect itemRect;
    Boolean done;
    ControlHandle ctl;

    dlg = GetNewDialog(kMemoryDlogID, NULL, -1);
    if (dlg == NULL)
        return;
    ShowWindow(GetDialogWindow(dlg));
    SetPort((GrafPtr)GetDialogPort(dlg));
    SelectWindow(GetDialogWindow(dlg));
    FrameDefaultButton(dlg, kDoneItem);
    done = false;
    do {
        GetDialogItem(dlg, kShipAnimsItem, &itemType, &itemHand, &itemRect);
        ctl = (ControlHandle)itemHand;
        if (settings.shipAnimations)
            SetControlValue(ctl, 1);
        else
            SetControlValue(ctl, 0);
        GetDialogItem(dlg, kEngineGlowsItem, &itemType, &itemHand, &itemRect);
        ctl = (ControlHandle)itemHand;
        if (settings.engineGlows)
            SetControlValue(ctl, 1);
        else
            SetControlValue(ctl, 0);
        GetDialogItem(dlg, kRunningLightsItem, &itemType, &itemHand, &itemRect);
        ctl = (ControlHandle)itemHand;
        if (settings.runningLights)
            SetControlValue(ctl, 1);
        else
            SetControlValue(ctl, 0);
        GetDialogItem(dlg, kWeaponGlowsItem, &itemType, &itemHand, &itemRect);
        ctl = (ControlHandle)itemHand;
        if (settings.weaponEffects)
            SetControlValue(ctl, 1);
        else
            SetControlValue(ctl, 0);
        ModalDialog(NULL, &itemHit);
        if (itemHit == kDoneItem)
            done = true;
        if (itemHit == kShipAnimsItem)
            settings.shipAnimations = !settings.shipAnimations;
        if (itemHit == kEngineGlowsItem)
            settings.engineGlows = !settings.engineGlows;
        if (itemHit == kRunningLightsItem)
            settings.runningLights = !settings.runningLights;
        if (itemHit == kWeaponGlowsItem)
            settings.weaponEffects = !settings.weaponEffects;
    } while (!done);
    DisposeDialog(dlg);
}
#endif
