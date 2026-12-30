// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* the game's start and its main loop; damage; ships, fleets, escorts, shots, boxes and asteroids made */
#include <stdlib.h>
#include <math.h>
#include <stddef.h>
#include <string.h>

#include "macport.h"
#include "burgermath.h"
#include "burger.h"
#if !TARGET_OS_MAC
#include "win32.h"
#endif
#include "shipobj.h"
#include "resources.h"
#include "gameconst.h"
#include "piratedcodes.h"
#include "sound.h"
#include "ai.h"
#include "crashlog.h"
#include "dialogs.h"
#include "game.h"
#include "gameutil.h"
#include "missions.h"
#include "player.h"
#include "render.h"
#include "ships.h"
#include "space.h"
#include "stellar.h"
#include "cefix.h"
#include "gametypes.h"
#include "../mac/include/rt3_ev_nova.h"
/* this file's copies of the static steps in rt3_ev_nova.h */
// FUNCTION: EVNOVA 0x00416090 RegScramA
// FUNCTION: EVNOVA 0x004160a0 RegScramB
// FUNCTION: EVNOVA 0x004160b0 RegScramC
// FUNCTION: EVNOVA 0x004160d0 RegScramF
// FUNCTION: EVNOVA 0x004160e0 RegScramD
// FUNCTION: EVNOVA 0x004160f0 RegScramE
#if TARGET_OS_MAC
#include "../mac/include/ASWRegistrationCarbonAPI.h"
#include "../mac/include/macengine.h"
#endif

/* a ship that appears disabled; the test itself has kDisableArmorFraction */
#define kTenthArmor         0.1
#define kDisableArmor       0.33
#define kQuickTimeGestalt   'qtim'
#define kQuickTime5         0x05000000

#define kRLEDecompressor    'imdc'
#define kRLECodec           'rle '
#define kAppleManufacturer  'appl'
#define kComponentFlagsMask 0x20000000

/* kRuntimeErrorStrList */
#define kAlertQuickTime     21
#define kAlertPlatformOpen  22
#define kAlertFileOpen      23
#define kAlertDrawOpen      24
#define kAlertInterfaceOpen 25
#define kAlertPlugMismatch  27
#define kAlertNeedsMemory   28
#define kAlertPiratedCode   50
#define kAlertSupportFolder 53

#define kEventLoopTicks     10

#define kMemoryReserve      10000000 /* bytes to be free beside the ship sprites */

short oldVolume;
short pluginCount;
Rect backUpdateRect;
NOVA_STATIC uint32_t lastSmokeUpdateTime;
uint32_t lastKeypressTime;
uint32_t lastEventLoopTime;
#if NOVA_VER > 10010
unsigned char useLegacyRenderingPipeline;
#endif
#if !TARGET_OS_MAC
#include "../engine/globals.inc"
#endif

EXTERN_C_BEGIN

#if NOVA_VER > 10010
/* called by the handler of the open-application AppleEvent */
// MAC: _EVPlatformInit i386 0x0003a064 ppc 0x00040454
int EVPlatformInit(void)
{
    int32_t err;

    crashlog_print("opening platform tool");
    err = PlatformOpen();
    if (err != 0) {
        FatalStartupError(kAlertPlatformOpen);
        goto fail;
    }
    crashlog_print("opening file tool");
    err = FT_Open();
    if (err != 0) {
        FatalStartupError(kAlertFileOpen);
        goto fail;
    }
    crashlog_print("opening draw tool");
    err = DT_Open();
    if (err != 0) {
        FatalStartupError(kAlertDrawOpen);
        goto fail;
    }
    crashlog_print("opening interface tool");
    err = IT_Open();
    if (err != 0) {
        FatalStartupError(kAlertInterfaceOpen);
        goto fail;
    }
    crashlog_print("opening sound tool");
    err = ST_Open(8, 0);
    oldVolume = ST_GetSysVolume();
    return err;
fail:
    LogNumber("fail: ", err);
    ExitToShell();
    return err;
}
#endif

#if TARGET_OS_MAC && NOVA_VER <= 10010
#define InitEVNova main /* the program's own main there */
#endif

// FUNCTION: EVNOVA 0x00416100
// MAC: _InitEVNova i386 0x0004666c ppc 0x0004eb44
void InitEVNova(void)
#if NOVA_VER <= 10010
{
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    int32_t qtVersion;
#if NOVA_REV == 1
    ComponentDescription cd;
#endif
#endif
    unsigned char alertText[256];
#if TARGET_OS_MAC
    FSSpec licenseSpec;
#endif
#if NOVA_VER <= 10002
    Boolean mismatch0;
    Boolean mismatch1;
#elif NOVA_VER <= 10008
    Boolean mismatch[kPiratedCodeCount];
#else
    Boolean hit[kPiratedCodeCount];
#endif
    long grow;
#if TARGET_OS_MAC && !TARGET_API_MAC_CARBON
    uint32_t memNeeded;
#endif
#if !TARGET_OS_MAC && NOVA_VER > 10006
    int32_t qtVersion;
    ComponentDescription cd;
#endif
    int32_t err;
#if TARGET_OS_MAC
    GDHandle device;
    PixMapHandle pixMap;
#endif
    unsigned long long key;
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    int i;
#else
    short i;
#endif
#if NOVA_VER <= 10001
    short pluginCount;
#endif

    gameLoaded = gameInProgress = 0;
    preventStatusCopy = 0;
    gWind = 0;
    gSpriteWorld = 0;
    screenFaded = 0;

#if TARGET_OS_MAC
    SetupToolbox();
    CarbonHackInit();
#else
#if NOVA_VER <= 10006
    KeyboardInit();
    MouseInit();
    ScrambleRand();
#else
    ScrambleRand();
    PlatformOpen();
    KeyboardInit();
    MouseInit();
#endif
    InitMemory();
    SetDefaultPrefixs();
    OpenPrefs();
#endif

#if !TARGET_OS_MAC && NOVA_VER <= 10006
    crashlog_open("9:debuglog.txt");
#else
    crashlog_open("debuglog.txt");
#endif
    crashlog_print("game engine was compiled ");
    crashlog_print(kBuildDate);
#if NOVA_VER <= 10000
    crashlog_print("\n\n");
#else
    crashlog_print("\n");
#endif
#if NOVA_VER > 10001
    gameIsRegisteredIndex = Rand(kMaxShipTypes);
#endif
#if NOVA_VER > 10000
    crashlog_print("game engine version is ");
    crashlog_print(kGameVersion);
#if NOVA_VER > 10006
#if !TARGET_OS_MAC
    crashlog_print(" Windows");
#elif TARGET_API_MAC_CARBON
    crashlog_print(" Carbon");
#elif TARGET_CPU_68K
    crashlog_print(" 68k");
#else
    crashlog_print(" PPC");
#endif
#endif
    crashlog_print("\n\n");
#endif
#if NOVA_VER > 10001
    gameIsHackedIndex = Rand(kMaxShipTypes);
#endif

    crashlog("opening data files & loading prefs");
    InitDataFiles();
#ifdef CEFIX /* F20.01 */
    CE_ReadX2Hotkey();
#endif
    LoadPrefs();
#if TARGET_OS_MAC
    Microseconds((UnsignedWide *)&fakeLicenseCode);
#else
#if NOVA_VER <= 10006
    fakeLicenseCode = ReadTickMicroseconds();
#else
    fakeLicenseCode = TimerGetMicroseconds();
#endif
    Gestalt(kQuickTimeGestalt, &qtVersion);
    if (qtVersion < kQuickTime5) {
        ShowTheCursor();
        OkAlertMessage("QuickTime v5.0 or Newer Required",
                       "EV Nova requires QuickTime v5.0 or newer.  You can get the latest version of QuickTime from http://www.apple.com/quicktime/");
        ExitToShell();
    }

#if NOVA_VER > 10006 || NOVA_REV == 1
    cd.componentType = kRLEDecompressor;
    cd.componentSubType = kRLECodec;
    cd.componentManufacturer = kAppleManufacturer;
    cd.componentFlags = 0;
    cd.componentFlagsMask = kComponentFlagsMask;
    if (FindNextComponent(0, &cd) == 0) {
        ShowTheCursor();
        OkAlertMessage("QuickTime requires Internet Extras",
                       "EV Nova requires QuickTime v5.0 or newer with the Internet Extras component.  You can install the component from the QuickTime settings panel, under Update Check.");
        ExitToShell();
    }
#endif
#endif

    crashlog("initializing monitor");
#ifdef CEFIX /* F03.01 */
    CE_InitializeMonitor();
#else
    SetupMonitor();
#endif
#if TARGET_OS_MAC
    CheckSystem();
#else
    ResetScreenRect();
#endif

    crashlog("initializing QuickTime");
    err = EnterMovies();
    if (err != 0)
        FatalStartupError(kAlertQuickTime);

    crashlog("building trig table");
    BuildTrigTable();
#if !TARGET_OS_MAC
    if (settings.gamma > kMaxGamma)
        settings.gamma = kDefaultGamma;
    BuildGammaRamp(settings.gamma * 10.0 + 70.0);
#endif
    gWind = 0;
    SavePrefs();

#if TARGET_OS_MAC
    if (AltKeyCheck() && AreWeFrontProcess()) {
        crashlog("showing prefs dialog before window creation");
        smallTextFont = kFontIDGeneva;
        smallTextSize = 9;
        DoPrefsDialog();
        settings.windowed = settings.windowedPending;
    }
    device = GetMainDevice();
    pixMap = (*device)->gdPMap; /* unused */
#endif

    crashlog("opening platform tool");
    err = PlatformOpen();
    if (err != 0) {
        LogNumber("Platform_Open returned ", err);
        FatalStartupError(kAlertPlatformOpen);
    }

    crashlog("opening file tool");
    err = FT_Open();
    if (err != 0) {
        LogNumber("FT_Open returned ", err);
        FatalStartupError(kAlertFileOpen);
    }

    crashlog("opening draw tool");
    err = DT_Open();
    if (err != 0) {
        LogNumber("DT_Open returned ", err);
        FatalStartupError(kAlertDrawOpen);
    }

    crashlog("opening interface tool");
    err = IT_Open();
    if (err != 0) {
        LogNumber("IT_Open returned ", err);
        FatalStartupError(kAlertInterfaceOpen);
    }

    crashlog("opening registration tool");
    err = RT3_Open(true, kCodeVersion3, "EV Nova", "EV Nova");
    if (err != 0) {
        LogNumber("RT3_Open returned ", err);
        FatalStartupError(kAlertRegOpen);
    }

    crashlog("initializing arrays");
    InitArrays();
    IterateInGameEventLoop(kEventLoopTicks);

    crashlog("opening data files");
    LOAD_LICENSE_CODE();
    InitAEVTHandlers();
    LOAD_LICENSE_NAME();
    IterateInGameEventLoop(kEventLoopTicks);
    LOAD_LICENSE_COPIES();
    InitColors();

    UPDATE_REGISTERED();
    SetupDialogs();

    key = shipData[kLicenseCodeShip].licenseCode;

#if NOVA_VER > 10001
#if NOVA_VER <= 10004
    pluginCount = CountEVPlugins(gARef, "\pNova Plug-Ins", kPlugInFileType);
#elif TARGET_OS_MAC
    pluginCount = CountEVPlugins(gARef, "\pNova Plug-Ins", kPlugInFileType, 0);
#elif NOVA_VER <= 10006
    pluginCount = CountEVPlugins("9:Nova Plug-Ins", "rez");
#else
#ifdef CEFIX /* F07.14 */
    pluginCount = CE_CountPlugIns("Nova Plug-Ins", ".rez", 0);
#else
    pluginCount = CountEVPlugins("Nova Plug-Ins", ".rez", 0);
#endif
#endif
#endif
    OpenDataFiles();
#if NOVA_VER <= 10004
    pluginCount = CountEVPlugins(gARef, "\pNova Plug-Ins", kPlugInFileType);
#elif TARGET_OS_MAC
    pluginCount = CountEVPlugins(gARef, "\pNova Plug-Ins", kPlugInFileType, 0);
#elif NOVA_VER > 10006
    pluginCount = CountEVPlugins("Nova Plug-Ins", ".rez", 0);
#endif
#if TARGET_OS_MAC || NOVA_VER > 10006 /* 1.0.6 has it after SetupWind */
    if (pluginCount != 0) {
        if ((IS_REGISTERED() == 0) != (pluginCount == 0)) { /* pluginCount is set: the registration alone decides */
            ShowTheCursor();
            NoteRuntimeError(alertText, kAlertPlugMismatch);
        }
    }
#endif
    FadeScreenOut();

#if NOVA_VER <= 10002
    CodeMismatch(mismatch0, key, 0, 0);
    CodeMismatch(mismatch1, key, 1, 1);
#elif NOVA_VER <= 10008
    CHECK_ALL_CODES(mismatch, key);
#else
    FIND_PIRATED_CODES(hit, key);
#endif

#if NOVA_VER <= 10002
        if (!mismatch0 || !mismatch1) {
#elif NOVA_VER <= 10008
    for (i = 0; i < kPiratedCodeCount; i++)
        if (mismatch[i] == 0) {
#else
    for (i = 0; i < kPiratedCodeCount; i++)
        if (hit[i] != 0) {
#endif
#if TARGET_OS_MAC
            strcpy((char *)alertText, "EV Nova");
            strcat((char *)alertText, " License");
            CtoPstr((char *)alertText);
            if (FSMakeFSSpec(prefsVRefNum, prefsDirID, alertText, &licenseSpec) == noErr)
                FSpDelete(&licenseSpec);
#elif NOVA_VER <= 10006
            char path[2048];

            strcpy(path, "EV Nova");
            strcat(path, " License");
            strcat(path, ".lcs");
            FT_FileDelete(-3, path);
#else
            FT_FileDelete(-3, "EV Nova License.lcs");
#endif
#if NOVA_VER > 10002
            break;
#endif
        }

    cursorHidden = 0;
    if (settings.windowed == 0)
#if !TARGET_OS_MAC && NOVA_VER <= 10006
        OSCursorHide();
#else
        HideTheCursor();
#endif
    SetupGameMenus();
    CheckForPiratedCodes();
#if !TARGET_API_MAC_CARBON && (TARGET_OS_MAC || NOVA_VER <= 10006)
    if (settings.windowed == 0)
        HideControlStrip();
#endif
    ST_Open(8, 0);
    oldVolume = ST_GetSysVolume();

    crashlog("loading sounds");
    LoadSounds();
    SWEnterSpriteWorld();

    crashlog("creating window");
    SetupWind();
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    pluginCount = CountEVPlugins("9:Nova Plug-Ins", "rez");
    if (pluginCount != 0) {
        if ((IS_REGISTERED() == 0) != (pluginCount == 0)) { /* pluginCount is set: the registration alone decides */
            ShowTheCursor();
            NoteRuntimeError(alertText, kAlertPlugMismatch);
        }
    }
#endif

    crashlog("initializing sprite world");
    SetupSpriteWorld();
    inBackground = 0;
    AdjustSoundVolume();

    crashlog("creating offscreen buffers");
    InitOffscreen();

    crashlog("starting music");
    SetupIntroMusic();
    ShowAmbrosiaLogo();
    IterateInGameEventLoop(kEventLoopTicks);

    crashlog("initializing strings");
    LoadStrings();
    IterateInGameEventLoop(kEventLoopTicks);

    crashlog("initializing status bar");
    InitStatus();
    IterateInGameEventLoop(kEventLoopTicks);

    crashlog("initializing objects");
    InitObjects();
    IterateInGameEventLoop(kEventLoopTicks);

#if NOVA_VER > 10000
    crashlog("initializing buttons");
    InitButtons();
#endif

    crashlog("loading object data");
    LoadObjectData();
    IterateInGameEventLoop(kEventLoopTicks);

    crashlog("loading mission data");
    InitMissions();
    IterateInGameEventLoop(kEventLoopTicks);

    crashlog("propagating mission bit effects");
    PropagateMissionBitEffects();
#if NOVA_VER <= 10000

    crashlog("initializing buttons");
    InitButtons();
#endif
    IterateInGameEventLoop(kEventLoopTicks);

    HideAmbrosiaLogo();
    UPDATE_REGISTERED();

    crashlog("showing splash screen");
    ShowSplashScreen();
    HandleIntroMusic(1);
    FadeScreenIn();
    IterateInGameEventLoop(kEventLoopTicks);
    VerifyResourceChecksums();
    IterateInGameEventLoop(kEventLoopTicks);
    InitIntroProgressBar();

    crashlog("loading sprites");
    LoadSprites();

    crashlog("checking memory");
#if TARGET_OS_MAC
    grow = 0x7fffffff;
    startupMemoryFree = MaxMem(&grow);
#endif
#if TARGET_OS_MAC && !TARGET_API_MAC_CARBON
    memNeeded = PreflightMemoryUsageTotal() + kMemoryReserve;
    crashlog_print("free memory before loading ship sprites: ");
    crashlog_print_num(startupMemoryFree);
    crashlog_print(" bytes\n");
    crashlog_print("memory needed for ship sprites: ");
    crashlog_print_num(memNeeded);
    crashlog_print(" bytes\n");
    if (memNeeded > startupMemoryFree) {
        if (settings.shipAnimations || settings.engineGlows || settings.weaponEffects
                || settings.runningLights)
            DoPrefsDialog();
        CopyBits(GWorldContainerBits(&loadPort),
                 GetPortBitMapForCopyBits(GetCWindowGrafPort((WindowRef)gWind)),
                 GetCWindowPortRect((WindowRef)gWind), GetCWindowPortRect((WindowRef)gWind),
                 srcCopy, GetCWindowVisRgn((WindowRef)gWind));
        memNeeded = PreflightMemoryUsageTotal() + kMemoryReserve;
        if (memNeeded > startupMemoryFree) {
            GetIndString(alertText, kRuntimeErrorStrList, kAlertNeedsMemory);
            ParamText(alertText, "\p", "\p", "\p");
            StopAlert(128, 0);
            SWExitSpriteWorld();
            ExitMovies();
            CarbonHackCleanup();
            DisposeGammaTools();
            ST_Close();
            RT3_Close();
            IT_Close();
            DT_Close();
            FT_Close();
            PlatformClose();
            crashlog("out of memory bailout complete");
            crashlog("\n\n- end of log -");
            crashlog_close();
            ExitToShell();
        }
    }
#endif

    crashlog("loading ship sprites");
    LoadShipSprites();

    crashlog("configuring sprites");
    InitSprites();

    crashlog("initializing player");
    ResetPlayer(1);
    ResetPlayerRecord(1);
    gameLoaded = gameInProgress = 0;
    IterateInGameEventLoop(kEventLoopTicks);

    crashlog("initializing main screen");
    HandleIntroMusic(1);
    FadeScreenOut();
    DisposeIntroProgressBar();
    InitMainScreen();

    crashlog("opening last pilot file");
    OpenLastPilotFile();
    IterateInGameEventLoop(kEventLoopTicks);

    crashlog("propagating mission bit effects");
    PropagateMissionBitEffects();
    gameLoaded = 1;

    crashlog("---");
    gPause = 1;
    HandleIntroMusic(1);
    DoMainScreen();

    crashlog("main screen disposed");
#else
{
    unsigned char alertText[256];
    Boolean hit[kPiratedCodeCount];
    long long key;
    Size grow;
    char *path;
    char *envPath;
    char *dir;
    CFStringRef envStr;
    CFStringRef absStr;
    CFURLRef url;
    short i;

    SetResLoad(true);
    gameLoaded = gameInProgress = 0;
    preventStatusCopy = 0;
    gWind = 0;
    gSpriteWorld = 0;
    screenFaded = 0;

    SetupToolbox();
    CarbonHackInit();
    gameIsRegisteredIndex = Rand(kMaxShipTypes);
    gameIsHackedIndex = Rand(kMaxShipTypes);

    crashlog_print("initializing arrays\n");
    InitArrays();
    IterateInGameEventLoop(kEventLoopTicks);

    crashlog_print("opening data files\n");
    LOAD_LICENSE_CODE();
    LOAD_LICENSE_NAME();
    IterateInGameEventLoop(kEventLoopTicks);
    LOAD_LICENSE_COPIES();
    IterateInGameEventLoop(kEventLoopTicks);

    LoadPrefs(1);
    if (AltKeyCheck() && AreWeFrontProcess()) {
        crashlog_print("showing prefs dialog before window creation\n");
        smallTextFont = kFontIDGeneva;
        smallTextSize = 9;
        DoPrefsDialog();
        settings.windowed = settings.windowedPending;
        LoadPrefs(1);
    }
    IterateInGameEventLoop(kEventLoopTicks);

    UPDATE_REGISTERED();
    if (shipClass[gameIsRegisteredIndex].registered) {
        envPath = getenv("EVNOVA_SUPPORT_FOLDER_PATH");
        if (envPath != NULL) {
            novaSupportFolder = malloc(sizeof(FSRef));
            envStr = CFStringCreateFromString(envPath, strlen(envPath));
            if (envStr != NULL) {
                absStr = relative2absolute(envStr);
                if (absStr != NULL) {
                    url = CFURLCreateWithFileSystemPath(kCFAllocatorDefault, absStr,
                                                        kCFURLPOSIXPathStyle, true);
                    if (url != NULL) {
                        if (!CFURLGetFSRef(url, novaSupportFolder)) {
                            free(novaSupportFolder);
                            novaSupportFolder = NULL;
                        }
                        CFRelease(url);
                    }
                    CFRelease(absStr);
                }
                CFRelease(envStr);
            }
        }
        if (KeyCheck(SC_LEFTSHIFT) && AreWeFrontProcess()) { /* Shift */
            SelectNovaSupport();
            CountEVPlugins(*novaSupportFolder, 0);
        }
        if (novaSupportFolder != NULL && shipClass[gameIsRegisteredIndex].registered == 0) {
            ShowTheCursor();
            NoteRuntimeError(alertText, kAlertSupportFolder);
            free(novaSupportFolder);
            novaSupportFolder = NULL;
        }
    }
    InitDataFiles();
    VerifyResourceChecksums();
    if (EVInstallEndianFlippers() == 0) {
        if (novaSupportFolder != NULL) {
            dir = malloc(512);
            FSRefMakePath(novaSupportFolder, (UInt8 *)dir, 512);
            path = malloc(strlen(dir) + 13); /* BUG: no room for the NUL */
            sprintf(path, "%s/debuglog.txt", dir);
            free(dir);
        }
        /* BUG: path is never set when there is no support folder */
        crashlog_open(path);
        if (path != NULL)
            free(path);
        crashlog_print("game engine was compiled ");
        crashlog_print(kBuildDate);
        crashlog_print("\n");
        crashlog_print("game engine version is ");
        crashlog_print(kGameVersion);
#if TARGET_RT_LITTLE_ENDIAN
        crashlog_print(" x86");
#else
        crashlog_print(" PPC");
#endif
        crashlog_print("\n");
        crashlog_print("\n");

        crashlog_print("opening data files & loading prefs\n");
        Microseconds(&fakeLicenseCode);

        crashlog_print("initializing monitor\n");
        SetupMonitor();
        CheckSystem();

        crashlog_print("initializing QuickTime\n");
        if (EnterMovies() != 0)
            FatalStartupError(kAlertQuickTime);

        crashlog_print("building trig table\n");
        BuildTrigTable();
        gWind = 0;
        GetMainDevice();
        InitColors();
        UPDATE_REGISTERED();
        SetupDialogs();

        key = shipData[kLicenseCodeShip].licenseCode;

        pluginCount = CountEVPlugins(pluginsFolder, kPlugInFileType);
        OpenDataFiles();
        pluginCount = CountEVPlugins(pluginsFolder, kPlugInFileType);
        if (pluginCount != 0) {
            if (shipClass[gameIsRegisteredIndex].registered == 0) {
                ShowTheCursor();
                NoteRuntimeError(alertText, kAlertPlugMismatch);
            }
        }

        FIND_PIRATED_CODES(hit, key);

        for (i = 0; i < kPiratedCodeCount; i++) {
            if (hit[i] != 0) {
                HFSUniStr255 uniName;
                FSRef prefRef;
                FSRef licRef;

                HFSNameGetUnicodeName("\pEV Nova License", kTextEncodingUnknown, &uniName);
                if (FSFindFolder(kOnSystemDisk, kPreferencesFolderType, kCreateFolder, &prefRef) == noErr
                        && FSMakeFSRefUnicode(&prefRef, uniName.length, uniName.unicode,
                                              kTextEncodingUnknown, &licRef) == noErr)
                    FSDeleteObject(&licRef);
                break;
            }
        }

        cursorHidden = 0;
        if (settings.windowed == 0)
            HideTheCursor();
        CheckForPiratedCodes();
        if (!screenFaded)
            FadeScreenOut();

        crashlog_print("loading sounds\n");
        LoadSounds();
        SWEnterSpriteWorld();

        crashlog_print("creating window\n");
        SetupWind();

        crashlog_print("initializing sprite world\n");
        SetupSpriteWorld();
        inBackground = 0;
        AdjustSoundVolume();

        crashlog_print("creating offscreen buffers\n");
        InitOffscreen();

        crashlog_print("starting music\n");
        SetupIntroMusic();
        SpawnIntroMusicThread();
        ShowAmbrosiaLogo();
        FadeScreenIn();
        IterateInGameEventLoop(60);

        crashlog_print("initializing strings\n");
        LoadStrings();
        IterateInGameEventLoop(kEventLoopTicks);

        crashlog_print("initializing status bar\n");
        InitStatus();
        IterateInGameEventLoop(kEventLoopTicks);

        crashlog_print("initializing objects\n");
        InitObjects();
        IterateInGameEventLoop(kEventLoopTicks);

        crashlog_print("initializing buttons\n");
        InitButtons();

        crashlog_print("loading object data\n");
        LoadObjectData();
        IterateInGameEventLoop(kEventLoopTicks);

        crashlog_print("loading mission data\n");
        InitMissions();
        IterateInGameEventLoop(kEventLoopTicks);

        crashlog_print("propagating mission bit effects\n");
        PropagateMissionBitEffects();
        IterateInGameEventLoop(kEventLoopTicks);

        FadeScreenOut();
        HideAmbrosiaLogo();
        UPDATE_REGISTERED();

        crashlog_print("showing splash screen\n");
        ShowSplashScreen();
        FadeScreenIn();
        IterateInGameEventLoop(kEventLoopTicks);
        InitIntroProgressBar();

        crashlog_print("loading sprites\n");
        LoadSprites();

        crashlog_print("checking memory\n");
        grow = 0x7fffffff;
        startupMemoryFree = MaxMem(&grow);

        crashlog_print("loading ship sprites\n");
        LoadShipSprites();

        crashlog_print("configuring sprites\n");
        InitSprites();

        crashlog_print("initializing player\n");
        ResetPlayer(1);
        ResetPlayerRecord(1);
        gameLoaded = gameInProgress = 0;
        IterateInGameEventLoop(kEventLoopTicks);

        crashlog_print("initializing main screen\n");
        FadeScreenOut();
        DisposeIntroProgressBar();
        InitMainScreen();

        crashlog_print("opening last pilot file\n");
        OpenLastPilotFile();
        IterateInGameEventLoop(kEventLoopTicks);

        crashlog_print("propagating mission bit effects\n");
        PropagateMissionBitEffects();
        gameLoaded = 1;

        crashlog_print("---");
        gPause = 1;
        DoMainScreen();
    }

    crashlog_print("main screen disposed\n");
#endif
    RT3_CHECK_LICENSE_BLOCK2(grow);
    if (grow) {
#if !TARGET_OS_MAC
        if (settings.windowed == 0)
            ReleaseVideo();
#endif
#if NOVA_VER > 10010
        ASWReg_ShowDialogWithOptions(true, true);
#elif NOVA_VER <= 10006
        RT3_DisplayNotice(1);
#else
        RT3_DisplayNotice(1, 0);
#endif
    }

    FadeScreenOut();
    ShowTheCursor();
#if !TARGET_OS_MAC
    KeyboardDestroy();
    MouseDestroy();
#endif
    Bye();
#if !TARGET_OS_MAC
    ClosePrefs();
#endif
}

/* MyProfile's timers, named in PlayGame */
#define kProfGameLoop    0
#define kProfPreDraw     1
#define kProfDrawing     2
#define kProfPostDraw    3
#define kProfShip        4
#define kProfShipDisp    5
#define kProfAI          6
#define kProfShots       7
#define kProfSprites     8      /* "misc handlers" */
#define kProfCollide     9
#define kProfPlayer      10
#define kProfHandlers    11     /* "misc handlers2" */
#define kProfStatus      12
#define kProfProcessSW   13
#define kProfAnimateSW   14
#define kProfPostAnimate 15
#define kProfLocking     16
#define kProfErase       17
#define kProfDraw        18
#define kProfUpdate      19
#define kProfOdds        20

/* the game, from the main screen until gPause or gQuit; one turn of the loop is one frame */
// FUNCTION: EVNOVA 0x00417600
// MAC: _PlayGame i386 0x000457ba ppc 0x0004da00
void PlayGame(void)
{
    unsigned char str[256];
    FloatPoint scroll;
#if TARGET_OS_MAC
    Rect box;
#endif
    unsigned char numStr[256];
    DateTimeRec d;
    short doIt;

    GetTime(&d);
    RedrawStatus(1);
    RedrawComm(0);
    PropagateMissionBitEffects();
    HandleStellarSystemVisibility();
    gameFrozen = 1;
    ignoreKeys = 1;
    DoPlayGameWork(1);
    gameFrozen = 0;
    ignoreKeys = 0;
    hyperGamma = -1.0f;
    cursorAlpha = 0;
    playerKilledByHector = 0;
    PrepareAllSprites();
    RefreshWindowBuffer();
    SWUpdateSpriteWorld(gSpriteWorld, 1);
#if NOVA_VER > 10010
    if (useLegacyRenderingPipeline)
#endif
        RefreshSAT();
#if NOVA_VER <= 10010
    FadeScreenIn();
#endif
    lastLoMemWarningTime = 0;
    CheckLoMem();
    lastSmokeUpdateTime = ReadTick();
    lastEventLoopTime = ReadTick();
    lastKeypressTime = ReadTick();
#if NOVA_VER > 10010
    FadeScreenIn();
#endif
    AdjustSoundVolume();
    MyProfileInit();
    MyProfileSetName(kProfGameLoop, "game loop");
    MyProfileSetName(kProfPreDraw, "pre draw tasks");
    MyProfileSetName(kProfDrawing, "drawing");
    MyProfileSetName(kProfPostDraw, "post draw tasks");
    MyProfileSetName(kProfShip, "HandleShip");
    MyProfileSetName(kProfShipDisp, "HandleShipDisplay");
    MyProfileSetName(kProfAI, "AI routines");
    MyProfileSetName(kProfShots, "HandleShot");
    MyProfileSetName(kProfSprites, "misc handlers");
    MyProfileSetName(kProfCollide, "collisions");
    MyProfileSetName(kProfPlayer, "player");
    MyProfileSetName(kProfHandlers, "misc handlers2");
    MyProfileSetName(kProfStatus, "DrawStatus");
    MyProfileSetName(kProfProcessSW, "ProcessSpriteWorld");
    MyProfileSetName(kProfAnimateSW, "AnimateSpriteWorld");
    MyProfileSetName(kProfPostAnimate, "PostAnimate");
    MyProfileSetName(kProfLocking, "locking");
    MyProfileSetName(kProfErase, "erase");
    MyProfileSetName(kProfDraw, "draw");
    MyProfileSetName(kProfUpdate, "update");
    MyProfileSetName(kProfOdds, "calc AI odds");
    gSpriteWorld->fastBlit = 1;
    inBackground = 0;
    gPause = 0;
    FlushEvents(keyDownMask, 0);
    FlushEvents(kClickAndKeyEvents, 0);

    while (gQuit == 0 && gPause == 0) {
        MyProfileEnter(kProfGameLoop);
#if TARGET_OS_MAC
#if NOVA_VER > 10010
        if (useLegacyRenderingPipeline && gSpriteWorld->mainSWGDH != NULL) {
#else
        if (gSpriteWorld->mainSWGDH != NULL) {
#endif
            if ((*(*gSpriteWorld->mainSWGDH)->gdPMap)->pixelSize != gSpriteWorld->pixelDepth) {
                gPause = 1;
                break;
            }
            box = (*(*gSpriteWorld->mainSWGDH)->gdPMap)->bounds;
            if (box.right - box.left != mainDeviceInitBounds.right - mainDeviceInitBounds.left
                    || box.bottom - box.top != mainDeviceInitBounds.bottom - mainDeviceInitBounds.top) {
                gPause = 1;
                break;
            }
        }
#endif
        HandleTimeAdjustment();
        keyPressedThisFrame = 0;
        if (inBackground == 0) {
            if (gSpriteWorld->fastBlit != 0) {
                MyProfileEnter(kProfPreDraw);
                lastFramePlayerPos.x = shipData[0].pos.x;
                lastFramePlayerPos.y = shipData[0].pos.y;
                if (frameCounter % 3 == 0) {
                    updateSmokeThisFrame = 1;
                    lastSmokeUpdateTime = ReadTick();
                } else {
                    updateSmokeThisFrame = 0;
                }
                DoPlayGameWork(1);
                fpsCounter++;
                if (showFPS != 0) {
                    if (TicksPassed(lastFPSUpdateTime, 120)) {
                        if ((uint32_t)lastFPSUpdateTime == 0) {
                            GetIndString(str, kGameStrList, kStrCalculatingFPS);
                            DisplayComm((char *)str, 100, 0, kCommTextSize, &rgbWhite, 0, 0);
                        } else {
                            NumToString(fpsCounter * 60.0 / (float)(ReadTick() - lastFPSUpdateTime), numStr);
                            PtoCstr(numStr);
                            strcpy((char *)str, (char *)numStr);
                            strcat((char *)str, " ");
                            StrcatIndCString((char *)str, kGameStrList, kStrFps);
                            CtoPstr((char *)str);
                            DisplayComm((char *)str, 999, 0, kCommTextSize, &rgbWhite, 0, 0);
                        }
                        lastFPSUpdateTime = ReadTick();
                        fpsCounter = 0;
                    }
                } else {
                    lastFPSUpdateTime = ReadTick();
                }
                scroll.x = lastFramePlayerPos.x - shipData[0].pos.x;
                scroll.y = lastFramePlayerPos.y - shipData[0].pos.y;
                if (doubleTime != 0) {
                    scroll.x *= 2.0f;
                    scroll.y *= 2.0f;
                }
                ScrollStarfield(scroll.x, scroll.y);
                HandleMouse();
                MyProfileExit(kProfPreDraw);
                MyProfileEnter(kProfDrawing);
#if TARGET_API_MAC_CARBON
                MyProfileEnter(kProfLocking);
                LockPortBits(GetCWindowGrafPort(gWind));
                MyProfileExit(kProfLocking);
#endif
                MyProfileEnter(kProfProcessSW);
                SWProcessSpriteWorld(gSpriteWorld);
                MyProfileExit(kProfProcessSW);
                MyProfileEnter(kProfAnimateSW);
                SWAnimateSpriteWorld(gSpriteWorld);
                MyProfileExit(kProfAnimateSW);
                MyProfileEnter(kProfPostAnimate);
                PostAnimateHandler();
                MyProfileExit(kProfPostAnimate);
#if TARGET_API_MAC_CARBON
                MyProfileEnter(kProfLocking);
                UnlockPortBits(GetCWindowGrafPort(gWind));
                QDFlushPortBuffer(GetCWindowGrafPort(gWind), 0);
                MyProfileExit(kProfLocking);
#endif
#if !TARGET_OS_MAC
                ScreenEndScene();
#endif
                MyProfileExit(kProfDrawing);
                MyProfileEnter(kProfPostDraw);
                if (KeyCheck(keyPrefs.pause)) {
                    if (pauseKeyFlag == 0 && gPause == 0) {
                        pauseKeyFlag = 1;
                        if (shipData[0].jumpTimer <= 0.0f
                                && shipData[0].type != kShipTypeEscapePod
                                && shipData[0].deathTimer <= 0.0f
                                && shipData[0].escapePods <= 0) {
                            if (shipData[0].active != 0 || shipData[0].deathTimer < -250.0f)
                                gPause = 1;
                        }
                    }
                } else {
                    pauseKeyFlag = 0;
                }
                if (doubleTime != 0)
                    DoPlayGameWork(0);
                frameCounter++;
                if (frameCounter > 1024) {
                    frameCounter = 0;
                    if (d.day == 30 && d.month == 6 && commCount <= 0)
                        DisplayCommLiteral("Happy birthday Matt",
                                           5, 3, 9, &rgbDarkGrey, 0, 0);
                    RT3_CHECK_LICENSE_BLOCK1(doIt);
                    if (doIt) {
                        shipData[0].credits *= 0.1;
                        statusRedraw[kRedrawCargo] = 1;
                    }
                }
                if (missionSoundID != -1 && missionSnd == 0) {
                    missionSnd = ST_LoadSndResource(missionSoundID);
                    if (missionSnd != 0)
                        PlaySound(missionSnd, 50, gSoundVolume, gSoundVolume);
                    missionSoundID = -1;
                }
                if (missionSnd != 0 && ST_IsSoundPlaying(missionSnd) == 0) {
                    ST_DisposeSound(missionSnd);
                    missionSnd = 0;
                }
                killShots = 0;
                killBoxes = 0;
                killExplods = 0;
                killSmoke = 0;
                killAsteroids = 0;
                missionSoundID = -1;
                if (ST_IsSoundPlaying(warpUpSnd[1]) != 0) {
                    doubleTime = 1;
#ifdef CEFIX /* F20.02 */
                } else if (GetKeyState(ceX2Hotkey) & 1) {
#else
                } else if (CapsLockIsOn()) {
#endif
                    if (abs(AngularDifference(shipData[0].heading,
                                shipData[0].desiredHeading)) <= 10
                            && ST_IsSoundPlaying(warpUpSnd[0]) != 0) {
                        doubleTime = 0;
                    } else {
                        doubleTime = 1;
                    }
                } else {
                    doubleTime = 0;
                    gameFrozen = 0;
                }
                if (cheatsActive == 0)
                    gameFrozen = 0;
                if (keyPressedThisFrame != 0)
                    lastKeypressTime = ReadTick();
#if TARGET_OS_MAC
#if !TARGET_API_MAC_CARBON
                if (shipData[0].jumpTimer <= 0.0f || shipData[0].active == 0) {
                    if (Button() || (QuickKeyCheck(SC_Q) && QuickKeyCheck(SC_LEFTALT))) {
                        IterateInGameEventLoop(kEventLoopTicks);
                        lastEventLoopTime = ReadTick();
                    } else if (settings.windowed != 0) {
                        if (settings.yieldEvents != 0) {
                            IterateInGameEventLoop(1);
                            lastEventLoopTime = ReadTick();
                        }
                    } else if (settings.yieldEvents != 0) {
                        IterateInGameEventLoop(1);
                        lastEventLoopTime = ReadTick();
                    }
                }
#else
                if (shipData[0].jumpTimer <= 0.0f || shipData[0].active == 0) {
                    if (ReadTick() > lastEventLoopTime + 30
                            || (QuickKeyCheck(SC_Q) && QuickKeyCheck(SC_LEFTALT))) { /* Command-Q */
                        if (QuickKeyCheck(SC_Q) && QuickKeyCheck(SC_LEFTALT))
                            IterateInGameEventLoop(kEventLoopTicks);
                        else
                            IterateInGameEventLoop(1);
                        lastEventLoopTime = ReadTick();
                    }
                } else {
                    BusyIdle();
                }
#endif
#else
                if (shipData[0].jumpTimer <= 0.0f || shipData[0].active == 0) {
                    if (ReadTick() - lastEventLoopTime > 30) {
                        IterateInGameEventLoop(1);
                        lastEventLoopTime = ReadTick();
                    }
                } else {
                    BusyIdle();
                }
#endif
                MyProfileExit(kProfPostDraw);
            } else {
                SWUpdateSpriteWorld(gSpriteWorld, 0);
                IterateInGameEventLoop(3);
                if (gSpriteWorld->fastBlit != 0) {
                    RefreshSAT();
                    RedrawStatus(1);
                }
            }
        } else {
            IterateInGameEventLoop(-1);
            if (inBackground == 0)
                RefreshWindowBuffer();
        }
        if (absquatulateStr[0] != 0) {
            PlaySound(beepSnd[kBeepMessage], 1, gSoundVolume, gSoundVolume);
            DisplayCommText((char *)absquatulateStr, 500, 0, kCommTextSize, &rgbWhite, 0, 0);
            RedrawComm(1);
            absquatulateStr[0] = 0;
        }
        MyProfileExit(kProfGameLoop);
    }

    MyProfileDump("profile.txt");
    FadeScreenOut();
    ShowTheCursor();
    playerKilledByHector = 0;
    FlushEvents(everyEvent - diskMask, 0);
    SWSetPortToWindow(gSpriteWorld);
    ForeColor(blackColor);
    PaintRect(GetCWindowPortRect((WindowRef)gWind));
}

/* one frame; advance: missions, AI and status move on too */
// FUNCTION: EVNOVA 0x004186b0
// MAC: _DoPlayGameWork i386 0x00043de5 ppc 0x0004bbe4
void DoPlayGameWork(Boolean advance)
{
    short i;

    MyProfileEnter(kProfPlayer);
    QuickKeyCheckHandler();
    gravitySourcesPresent = 0;
    HandlePlayer(shipData);
    HandleShipDisplay(shipData);
    MyProfileExit(kProfPlayer);

    MyProfileEnter(kProfCollide);
    if (miningBoxesActive != 0)
        SWCollideSpriteLayer(gSpriteWorld, shipLayer, boxLayer);
    SWCollideSpriteLayer(gSpriteWorld, shipLayer, shotLayer);
    SWCollideSpriteLayer(gSpriteWorld, escortLayer, shotLayer);
    SWCollideSpriteLayer(gSpriteWorld, disabledShipLayer, shotLayer);
    SWCollideSpriteLayer(gSpriteWorld, asteroidLayer, shotLayer);
    SWCollideSpriteLayer(gSpriteWorld, shipLayer, guidedShotLayer);
    SWCollideSpriteLayer(gSpriteWorld, escortLayer, guidedShotLayer);
    SWCollideSpriteLayer(gSpriteWorld, disabledShipLayer, guidedShotLayer);
    SWCollideSpriteLayer(gSpriteWorld, asteroidLayer, guidedShotLayer);
    SWCollideSpriteLayer(gSpriteWorld, shipLayer, turretedShotLayer);
    SWCollideSpriteLayer(gSpriteWorld, escortLayer, turretedShotLayer);
    SWCollideSpriteLayer(gSpriteWorld, disabledShipLayer, turretedShotLayer);
    SWCollideSpriteLayer(gSpriteWorld, asteroidLayer, turretedShotLayer);
    SWCollideSpriteLayer(gSpriteWorld, asteroidLayer, pointDefenseLayer);
    SWCollideSpriteLayer(gSpriteWorld, pointDefenseLayer, guidedShotLayer);
    CheckShotProximities();
    MyProfileExit(kProfCollide);

    if (advance != 0) {
        MyProfileEnter(kProfStatus);
        HandleStatus();
        DrawStatus();
        MyProfileExit(kProfStatus);

        MyProfileEnter(kProfAI);
        for (i = 0; i < kMaxShips; i++) {
            shipData[i].hasEscorts = 0;
            shipData[i].hasSwarm = 0;
            shipData[i].hasFormation = 0;
        }
        for (i = 1; i < kMaxShips; i++)
            prevParent[i] = shipData[i].parentShip;
        for (i = 1; i < kMaxShips; i++) {
            if (shipData[i].active != 0 && shipData[i].aiType >= kAITypeFighter &&
                    shipData[i].curSystem == shipData[0].curSystem) {
                if (shipData[i].parentShip > 0) {
                    AICheckParentExists(&shipData[i]);
                    if (shipData[i].parentShip != -1)
                        shipData[shipData[i].parentShip].hasEscorts = 1;
                } else if (shipData[i].parentShip == 0) {
                    shipData[0].hasEscorts = 1;
                }
                if (shipData[i].swarmLeader > i && shipData[i].swarmLeader < kMaxShips)
                    shipData[shipData[i].swarmLeader].hasSwarm = 1;
                if (shipData[i].aiType >= kAITypeFighter) {
                    shipData[i].formLeader = -1;
                    if (shipData[i].targetShip != -1 && IsShipAttacking(&shipData[i]))
                        shipData[i].formLeader = shipData[i].swarmLeader;
                    if (shipData[i].formLeader == -1)
                        shipData[i].formLeader = shipData[i].parentShip;
                } else {
                    shipData[i].formLeader = shipData[i].swarmLeader;
                }
                if (shipData[i].formLeader >= 0 && shipData[i].formLeader < kMaxShips)
                    shipData[shipData[i].formLeader].hasFormation = 1;
            }
        }
        MyProfileExit(kProfAI);

        MyProfileEnter(kProfHandlers);
        MissionHandler();
        HandleVoiceSound();
        HandleComm();
        CalculateTargetedDamage();
        EnterMoreShips(shipData[0].curSystem);
        SpawnAsteroid(1);
        scanActive = 0;
        miningShipsActive = 0;
        MyProfileExit(kProfHandlers);

        MyProfileEnter(kProfAI);
        for (i = 1; i < kMaxShips; i++) {
            if (shipData[i].active != 0 && shipData[i].aiType >= 1 &&
                    shipData[i].curSystem == shipData[0].curSystem)
                AIDispatch(&shipData[i], 0);
        }
        MyProfileEnter(kProfOdds);
        for (i = 1; i < kMaxShips; i++) {
            if (shipData[i].odds < 0.0f) {
                if (i < kMaxShips - 1)
                    shipData[i + 1].odds = -1.0f;
                else
                    shipData[1].odds = -1.0f;
                if (shipData[i].active != 0 && shipData[i].aiType >= 1 &&
                        shipData[i].curSystem == shipData[0].curSystem) {
                    AICalculateOddsAgainst(&shipData[i]);
                    break;
                }
                shipData[i].odds = 0.0f;
            }
        }
        MyProfileExit(kProfOdds);
        MyProfileExit(kProfAI);
    }

    MyProfileEnter(kProfShots);
    for (i = 0; i < kMaxShots; i++) {
        if (shotData[i].life >= kShotSpentLife) {
            HandleShot(&shotData[i]);
        } else if (shotData[i].sprite != 0 && shotData[i].sprite->isVisible != 0) {
            HandleShot(&shotData[i]);
        }
    }
    UPDATE_REGISTERED();
    MyProfileExit(kProfShots);

    for (i = 0; i < kNavSlots; i++) {
        if (systemData[shipData[0].curSystem].navDefault[i] != -1)
            stellarData[systemData[shipData[0].curSystem].navDefault[i]].defenseActive = 0;
    }
    for (i = 1; i < kMaxShips; i++) {
        if (shipData[i].active != 0 && shipData[i].defenseStellar != -1)
            stellarData[shipData[i].defenseStellar].defenseActive = 1;
    }
    for (i = 1; i < kMaxShips; i++) {
        MyProfileEnter(kProfShip);
        if (shipData[i].active != 0 && shipData[i].curSystem == shipData[0].curSystem)
            HandleShip(&shipData[i]);
        MyProfileExit(kProfShip);
        MyProfileEnter(kProfShipDisp);
        HandleShipDisplay(&shipData[i]);
        MyProfileExit(kProfShipDisp);
    }

    MyProfileEnter(kProfSprites);
    HandleStellarSprites();
    HandleStellarWeapons();
    HandleDoubleTimeSprite();
    HandleExplods();
    HandleStars();
    HandleSmoke();
    HandleBoxes();
    HandleAsteroids();
    HandleNavTargetSprites();
    HandleWeapTargetSprites();
    HandleReinforcements();
    HandleGravity();
    HandleDeadlyStellars();
    HandleEscapePods();
    if (advance != 0)
        HandleAlertSprite();
    MyProfileExit(kProfSprites);
    HandleBeams(advance);
}

/* places all sprites while time stands still */
// FUNCTION: EVNOVA 0x00419210
// MAC: _PrepareAllSprites i386 0x0003a75a ppc 0x00040d04
void PrepareAllSprites(void)
{
    Boolean wasFrozen;
    short i;

    wasFrozen = gameFrozen;
    gameFrozen = 1;
    for (i = 0; i < kMaxShips; i++)
        HandleShipDisplay(&shipData[i]);
    for (i = 0; i < kMaxShots; i++) {
        if (shotData[i].life >= kShotSpentLife) {
            HandleShot(&shotData[i]);
        } else if (shotData[i].sprite != 0 && shotData[i].sprite->isVisible != 0) {
            HandleShot(&shotData[i]);
        }
    }
    HandleStellarSprites();
    HandleExplods();
    HandleSmoke();
    HandleBoxes();
    HandleAsteroids();
    HandleStars();
    HandleNavTargetSprites();
    HandleWeapTargetSprites();
    HandleEscapePods();
    gameFrozen = wasFrozen;
}

#define kGovtLegalScale         2 /* crimeTol is half a legal status */

#define kHectorTauntCount       6
#define kHectorCommFrames       5000

#define kImpactCancelRange      50.0f
#define kEscortDefendRange      320.0f
#define kMaxJumpCharge          20.0f
#define kShieldOvershoot        0.1
#define kPlayerKnockbackScale   1.8
#if NOVA_VER <= 10000
#define kProvocationScale       1.5
#else
#define kProvocationScale       1.75
#endif
#define kAnnoyanceThreshold     50.0f

/* the parameters: ships.h */
// FUNCTION: EVNOVA 0x004192d0
// MAC: _DamageShip i386 0x0003a807 ppc 0x00040df8
void DamageShip(ShipObj *ship, FloatPoint *from, short impact, short armorDmg,
                short shieldDmg, short attacker, Boolean fromAttack, Boolean deliberate,
                unsigned char disableOnly, Boolean clampArmor,
                unsigned char armorOnly, short provocation)
{
    char msg[256];
    short top[2]; /* the leader's leader: of the ship, of the attacker */
    Boolean enemy;
    Boolean wasDisabled;
    Boolean selfHit;
    Boolean wasDying;
    short i;
    Boolean hostile; /* takes the attack for a hostile act, then turns on the attacker */
    FloatPoint spob;
    short angle;
    float capacity;

    if (ship->index < 0 || ship->index >= kMaxShips)
        return;
    if (ship->type < 0 || ship->type >= kShipTypeEscapePod)
        return;
    if (ship->active == 0)
        return;

    if (fromAttack && attacker > 0 && attacker < kMaxShips) {
        if (shipData[attacker].persType == kPersCaptainHector) {
            if (totalDaysPlayed > 90) {
                armorDmg *= 5;
                shieldDmg *= 5;
            } else if (totalDaysPlayed > 60) {
                armorDmg *= 3;
                shieldDmg *= 3;
            } else if (totalDaysPlayed > 40) {
                armorDmg *= 2;
                shieldDmg *= 2;
            }
        }
        if (ship->index == shipData[attacker].targetShip) {
            if (AIShipIsPlundering(&shipData[attacker])) {
                disableOnly = 1;
            } else {
                if (shipData[attacker].parentShip > 0 && shipData[attacker].parentShip < kMaxShips
                        && AIShipIsPlundering(&shipData[shipData[attacker].parentShip]))
                    disableOnly = 1;
            }
        }
    }

    wasDisabled = IsDisabled(ship);

    if (impact < 0 && fromAttack && attacker >= 0 && attacker < kMaxShips) {
        if (FloatAbs(shipData[attacker].pos.x - ship->pos.x) < kImpactCancelRange
                || FloatAbs(shipData[attacker].pos.y - ship->pos.y) < kImpactCancelRange)
            impact = 0;
    }

    if (impact != 0 && ship->jumpTimer <= 0.0f && from != NULL) {
        angle = CalcInterceptAngle(from, &ship->pos);
        if (shipClass[ship->type].mass > 0
                && (shipClass[ship->type].flags & kShipPlanetType) == 0) {
            AdjustedAccel(angle, (float)impact / (float)shipClass[ship->type].mass,
                          &ship->vel, shipClass[ship->type].maxSpeed);
#if NOVA_VER <= 10004
            SpeedLimit(&ship->vel, ShipMaxSpeed(ship));
#else
            if (ship->index == 0 && abOn != 0 && gravitySourcesPresent == 0)
                SpeedLimit(&ship->vel, ShipMaxSpeed(ship) * kPlayerKnockbackScale);
            else
                SpeedLimit(&ship->vel, ShipMaxSpeed(ship));
#endif
        }
    }

    wasDying = IsDying(ship);

    if (armorOnly != 0) {
        if (armorDmg > 0) {
            if (disableOnly != 0 && ship->armor > 0.0f
                    && ship->armor - armorDmg <= 0.0f)
                ship->armor = 1.0f;
            else
                ship->armor -= armorDmg;
        }
    } else {
        if (shieldDmg > 0)
            ship->shield -= shieldDmg;
        if (ship->shield <= 0.0f) {
            if (armorDmg > 0) {
                if (disableOnly != 0 && ship->armor > 0.0f
                        && ship->armor - armorDmg <= 0.0f)
                    ship->armor = 1.0f;
                else
                    ship->armor -= armorDmg;
            }
            capacity = ShipShieldCapacity(ship);
            if (ship->shield < -capacity * kShieldOvershoot)
                ship->shield = -capacity * kShieldOvershoot;
        }
    }

    if (clampArmor && IsDisabled(ship) && !wasDisabled) {
        if ((shipClass[ship->type].flags & kShipArmorDisableTenth) != 0)
            ship->armor = ShipArmorCapacity(ship) * kTenthArmorFraction + kArmorPoint;
        else
            ship->armor = ShipArmorCapacity(ship) * kDisableArmorFraction + kArmorPoint;
    }

    enemy = 0;
    if (attacker == 0) {
        enemy = 1;
    } else if (attacker > 0 && attacker < kMaxShips
               && shipData[attacker].parentShip == 0) {
        enemy = 1;
    }
    if (enemy && ship->defenseStellar == -1 && ship->persType < kPersCaptainHector) {
        if (IsDisabled(ship) && !wasDisabled)
            SlapWithPenalty(shipData->curSystem, ship->govt, kCrimeDisabling, ship->specialMission);
#if NOVA_VER <= 10000
        if (ship->armor < 0.0f) {
#elif NOVA_VER <= 10001
        if (ship->armor < 0.0f && !ShipIsDerelict(ship)) {
#elif NOVA_VER <= 10004
        if (ship->armor < 0.0f && wasDying == 0 && !ShipIsDerelict(ship)) {
#else
        if (ship->armor <= 0.0f && wasDying == 0 && !ShipIsDerelict(ship)) {
#endif
            SlapWithPenalty(shipData->curSystem, ship->govt, kCrimeKilling, ship->specialMission);
#if NOVA_VER <= 10000
            if (playerKills + shipClass[ship->type].strength > 0
                    && playerKills + shipClass[ship->type].strength < 32000)
                playerKills += shipClass[ship->type].strength;
#else
            AddToPlayerKills(shipClass[ship->type].strength);
#endif
        }
    }

    if (IsDisabled(ship)) {
        if (ship->specialMission >= 0 && ship->specialMission < kMaxActiveMissions
                && ship->defenseStellar == -1 && !wasDisabled) {
            if (currentMissionObjectives[ship->specialMission].active != 0) {
                if (currentMissionObjectives[ship->specialMission].missionFailed == 0
                        && currentMissions[ship->specialMission].specialShipsDisabled == 0
                        && currentMissions[ship->specialMission].specialShipGoal == kMissionGoalEscort
                        && (currentMissions[ship->specialMission].flags & kMissionHidden) == 0) {
                    PlaySound(beepSnd[kBeepAttention], 1, gSoundVolume, gSoundVolume);
                    GetIndString((unsigned char *)msg, kGameStrList, kStrMissionFailed);
                    DisplayComm(msg, kCommFrames, 0, kCommTextSize,
                                &rgbWhite, 0, 0);
                    QuickMissionFailure(ship->specialMission);
                }
                currentMissions[ship->specialMission].specialShipsDisabled++;
            }
        }
#if NOVA_VER <= 10000
        if (ship->parentShip == 0 && ship->specialMission >= 0
                && ship->specialMission < kMaxActiveMissions) {
#else
        if (ship->parentShip == 0 && ship->specialMission == -1) {
#endif
            if (ship->aiType == kAITypeFighter)
                ship->formerEscort = kFormerFighter;
            else if (ship->hired != 0)
                ship->formerEscort = kFormerHired;
            else
                ship->formerEscort = kFormerCaptured;
            ship->parentShip = -1;
            if (ship->aiType == kAITypeEscort
                    && shipClass[ship->type].inherentAI <= kAITypeBraveTrader) {
                DestroyPartialFleetCargo(ship->index);
                statusRedraw[kRedrawCargo] = 1;
                DrawStatusCargo();
            }
            ship->aiType = shipClass[ship->type].inherentAI;
        }
        if (ship->index == 0 && !wasDisabled) {
            PlaySound(beepSnd[kBeepAttention], 1, gSoundVolume, gSoundVolume);
            GetIndString((unsigned char *)msg, kGameStrList, kStrShipDisabled);
            DisplayComm(msg, kCommFrames, 0, kCommTextSize,
                        &rgbWhite, 0, 0);
            playerRepairInhibit = 300.0f;
            ship->armor = (int32_t)ship->armor;
            for (i = 0; i < kMaxActiveMissions; i++) {
                if (currentMissionObjectives[i].active != 0 && currentMissionObjectives[i].missionFailed == 0
                        && (currentMissions[i].flags2 & kMissionFailIfDisabled) != 0) {
                    PlaySound(beepSnd[kBeepAttention], 1, gSoundVolume, gSoundVolume);
                    QuickMissionFailure(i);
                    GetIndString((unsigned char *)msg, kGameStrList, kStrMissionFailed);
                    DisplayComm(msg, kCommFrames, 0, kCommTextSize,
                                &rgbWhite, 0, 0);
                    break;
                }
            }
        }
    }

    if (ship->index == 0 && (IsDying(ship) & !wasDying)) {
        PlaySound(beepSnd[kBeepAttention], 1, gSoundVolume, gSoundVolume);
        if (fromAttack && attacker > 0 && attacker < kMaxShips
                && shipData[attacker].persType == kPersCaptainHector) {
            GetIndString((unsigned char *)msg, kNagStrList,
                         Rand(kHectorTauntCount) + kHectorTauntBase);
            DisplayComm(msg, kHectorCommFrames, 0, kCommTextSize,
                        &rgbWhite, 0, 0);
            playerKilledByHector = 1;
        }
        if (playerKilledByHector == 0) {
            GetIndString((unsigned char *)msg, kGameStrList, kStrShipDestroyed);
            DisplayComm(msg, kCommFrames, 0, kCommTextSize,
                        &rgbWhite, 0, 0);
        }
        for (i = 0; i < kMaxActiveMissions; i++) {
            if (currentMissionObjectives[i].active != 0 && currentMissionObjectives[i].missionFailed == 0
                    && (currentMissions[i].flags2 & kMissionFailIfDisabled) != 0) {
                PlaySound(beepSnd[kBeepAttention], 1, gSoundVolume, gSoundVolume);
                QuickMissionFailure(i);
                GetIndString((unsigned char *)msg, kGameStrList, kStrMissionFailed);
                DisplayComm(msg, kCommFrames, 0, kCommTextSize,
                            &rgbWhite, 0, 0);
                break;
            }
        }
    }

    selfHit = 0;
    enemy = 0;
    if (attacker != ship->index) {
        enemy = 1;
    } else if (ship->defenseStellar != -1) {
        enemy = 1;
        selfHit = 1;
    } else if (attacker >= 0 && attacker < kMaxShips
               && shipData[attacker].defenseStellar != -1) {
        enemy = 1;
        selfHit = 1;
    }

    if (enemy && fromAttack && ship->aiType > 0 && ship->jumpTimer <= 0.0f) {
        hostile = 0;
        if (selfHit) {
            if (attacker >= 0 && attacker < kMaxShips) {
                if (ship->defenseStellar != -1 && shipData[attacker].defenseStellar != -1)
                    hostile = 0;
                else
                    hostile = 1;
            } else
                hostile = 1;
        } else {
            if (attacker >= 0 && attacker < kMaxShips
                    && shipData[attacker].govt != ship->govt)
                hostile = 1;
            if (ship->parentShip >= 0 && ship->parentShip < kMaxShips) {
                if (attacker != ship->parentShip || attacker == -1)
                    hostile = 1;
                if (attacker >= 0 && attacker < kMaxShips
                        && shipData[attacker].parentShip != -1
                        && ship->parentShip != shipData[attacker].parentShip)
                    hostile = 1;
            }
            if (ship->govt < 0 || ship->govt >= kMaxGovts) {
                if (attacker >= 0 && attacker < kMaxShips
                        && (attacker == 0 || shipData[attacker].parentShip == 0))
                    hostile = 1;
            } else {
                if (systemData[shipData->curSystem].govt >= 0
                        && systemData[shipData->curSystem].govt < kMaxGovts
                        && shipData->targetShip != ship->index
                        && playerRecord[shipData->curSystem]
                           >= govtData[ship->govt].crimeTol * kGovtLegalScale) {
                    if (attacker == 0)
                        hostile = 0;
                    else if (attacker > 0 && attacker < kMaxShips
                                && shipData[attacker].parentShip == 0)
                        hostile = 0;
                }
                if (attacker >= 0 && attacker < kMaxShips
                        && ship->govt == shipData[attacker].govt)
                    hostile = 0;
            }
            if (ship->parentShip >= 0 && ship->parentShip < kMaxShips
                    && attacker >= 0 && attacker < kMaxShips
                    && ship->parentShip == shipData[attacker].parentShip
                    && shipData[attacker].defenseStellar != -1)
                hostile = 0;
            if (hostile && shieldDmg <= 0 && armorDmg <= 0
                    && shieldDmg > kThreatDamage && armorDmg > kThreatDamage)
                hostile = 0;
            if (!deliberate && hostile) {
                if (attacker == 0) {
                    if (shipData[attacker].targetShip >= 0
                            && shipData[attacker].targetShip < kMaxShips) {
                        if (ship->index == shipData[attacker].targetShip)
                            hostile = 1;
                        else if (IsShipMyEnemy(ship,
                                               &shipData[shipData[attacker].targetShip]))
                            hostile = 0;
                    }
                } else if (attacker > 0 && attacker < kMaxShips
                           && ship->index != shipData[attacker].targetShip) {
                    hostile = 0;
                }
                if (hostile && (ship->govt >= 0 && ship->govt < kMaxGovts
                        && attacker == 0
                        && govtData[ship->govt].penalties[kCrimeShooting] <= 0
#if NOVA_VER <= 10000
                        && Rand(25) != 0))
#else
                        && Rand(4) != 0))
#endif
                    hostile = 0;
                if (attacker == 0 && ship->annoyance < kAnnoyanceThreshold)
                    hostile = 0;
            }
            if (attacker == 0 && !deliberate)
                ship->annoyance += provocation * kProvocationScale;
            if (attacker >= 0 && attacker < kMaxShips) {
                if (shipData[attacker].parentShip == 0
                        && shipData[attacker].aiType == kAITypeFighter
                        && ship->targetShip == 0) {
                    if (FloatAbs(ship->pos.x - shipData->pos.x) <= kEscortDefendRange) {
                        if (FloatAbs(ship->pos.y - shipData->pos.y) <= kEscortDefendRange)
                            hostile = 0;
                    }
                }
                if (shipData[attacker].parentShip == ship->parentShip && ship->parentShip != -1)
                    hostile = 0;
            }
            if (ship->jumpTimer > 0.0f)
                hostile = 0;
            if (!deliberate && hostile
                    && attacker >= 0 && attacker < kMaxShips) {
                if (shipData[attacker].govt >= 0
                        && shipData[attacker].govt < kMaxGovts
                        && AlliedWithPlayer(&shipData[attacker])
                        && PlayerBlessedByGovt(shipData[attacker].govt, kBlessNotAttacked))
                    hostile = 0;
            }
            top[0] = top[1] = -1;
            if (ship->parentShip >= 0 && ship->parentShip < kMaxShips
                    && (shipData[ship->parentShip].parentShip >= 0
                        && shipData[ship->parentShip].parentShip < kMaxShips))
                top[0] = shipData[ship->parentShip].parentShip;
            if (attacker > 0 && attacker < kMaxShips
                    && (shipData[attacker].parentShip > 0
                        && shipData[attacker].parentShip < kMaxShips))
                top[1] = shipData[shipData[attacker].parentShip].parentShip;
            if (top[0] == top[1])
                if (top[0] >= 0)
                    if (top[0] < kMaxShips)
                        if (top[1] >= 0)
                            if (top[1] < kMaxShips)
                                hostile = 0;
        }

        if (ship->jumpTimer > 0.0f) {
            hostile = 0;
        } else {
            if (ship->parentShip > 0 && ship->parentShip < kMaxShips
                && shipData[ship->parentShip].jumpTimer > 0.0f)
                hostile = 0;
        }
        if (hostile && ship->index > 0 && attacker > 0 && attacker < kMaxShips
                && AIShipIsDocking(ship))
            hostile = 0;
        if (hostile && (attacker >= 0 && attacker < kMaxShips
                && shipClass[shipData[attacker].type].escortType == kEscortFighter
                && shipClass[ship->type].escortType != kEscortFighter
                && ship->targetShip != -1
                && IsShipAttacking(ship)))
            hostile = 0;

        if (hostile) {
            ship->annoyance = 0;
            if ((shipClass[ship->type].flags2 & kShipCloaksWhenAttacked) != 0
                    && (attacker >= 0 && attacker < kMaxShips
                        && ShipCanCloak(ship)
                        && !IsShipFightingMe(ship, &shipData[attacker]))) {
                AIForceBurstReload(ship);
                DoShipCloak(ship);
            }
            hostile = 0;
            if (ship->defenseStellar == -1) {
                hostile = 1;
                if (ship->targetShip != -1 && attacker >= 0 && attacker < kMaxShips
                        && IsShipAttacking(ship)) {
                    /* BUG: abs() takes the comparison, so any negative difference counts as aligned */
                    if (abs(AngularDifference(ship->heading, ship->desiredHeading) < 45)) {
                        if (XYFloatSquaredDist(&ship->pos, &shipData[attacker].pos)
                                  > XYFloatSquaredDist(&ship->pos, &shipData[ship->targetShip].pos) / 4)
                            hostile = 0;
                    }
                }
                if (hostile && ship->index != 0) {
                    if (armorDmg > 0)
                        ship->grudge += armorDmg;
                    if (shieldDmg > 0)
                        ship->grudge += shieldDmg;
                    if (attacker >= 0 && attacker < kMaxShips)
                        ship->targetShip = attacker;
                    if (ship->parentShip > 0 && ship->parentShip < kMaxShips
                            && shipData[ship->parentShip].defenseStellar == -1) {
                        if (armorDmg > 0)
                            shipData[ship->parentShip].grudge += armorDmg;
                        if (shieldDmg > 0)
                            shipData[ship->parentShip].grudge += shieldDmg;
                        if (attacker >= 0 && attacker < kMaxShips)
                            shipData[ship->parentShip].targetShip = attacker;
                    }
                }
            } else if (attacker >= 0 && attacker < kMaxShips) {
                spob.x = stellarData[ship->defenseStellar].pos.h;
                spob.y = stellarData[ship->defenseStellar].pos.v;
                if (XYFloatSquaredDist(&ship->pos, &shipData[attacker].pos)
                         < XYFloatSquaredDist(&ship->pos, &spob) / 2) {
                    if (ship->index != 0) {
                        if (armorDmg > 0)
                            ship->grudge += armorDmg * 30;
                        if (shieldDmg > 0)
                            ship->grudge += shieldDmg * 30;
                        ship->targetShip = attacker;
                    }
                    hostile = 1;
                }
            }
            if (hostile) {
                if (attacker == 0)
                    AIMakeShipAttackPlayer(ship);
                if (ship->aiTimer > kMaxJumpCharge)
                    ship->aiTimer = kMaxJumpCharge;
                if (attacker == 0 && ship->defenseStellar == -1) {
                    if (ship->persType != -1
                            && (personData[ship->persType].flags & kPersHoldsGrudge) != 0)
                        personData[ship->persType].grudge = 1;
                    if (ship->index != 0) {
                        AIMakeShipStopRefuelling(ship);
                        ship->targetShip = attacker;
                    }
                }
            }
            if (deliberate && attacker == 0)
                DoGoodSamaritan(ship, shipData);
        }
    }

    if (armorOnly == 0)
        ship->shieldGlow = kFullCloak;
    if (ship->index == 0)
        statusRedraw[kRedrawShield] = 1;
    if (fromAttack && ship->decloaksWhenHit == 1
            && (ship->cloak == kFullCloak || ship->cloakDir >= 1))
        DoShipUncloak(ship);
}

/* force: his escorts too; keepPlayer is ignored */
// FUNCTION: EVNOVA 0x0041ad50
// MAC: _DeleteAllComputerShips i386 0x0003bf5f ppc 0x00042594
void DeleteAllComputerShips(Boolean force, Boolean keepPlayer)
{
    short i;
    Boolean remove;

    for (i = 1; i < kMaxShips; i++) {
        remove = 1;
        if (shipData[i].aiType >= kAITypeFighter && shipData[i].parentShip == 0
                && shipData[i].defenseStellar == -1 && shipData[i].specialMission == -1) {
            if (IsDisabled(&shipData[i]))
                remove = 1;
            else if (!force)
                remove = 0;
        }
        if (remove) {
            if (shipData[i].active != 0 && shipData[i].auxMission != -1) {
                if (currentMissionObjectives[shipData[i].auxMission].active != 0)
                    currentMissions[shipData[i].auxMission].auxShipsLeft++;
                if (currentMissions[shipData[i].auxMission].auxShipsLeft
                        > currentMissions[shipData[i].auxMission].auxShipCount)
                    currentMissions[shipData[i].auxMission].auxShipsLeft =
                        currentMissions[shipData[i].auxMission].auxShipCount;
            } else if (shipData[i].active != 0 && shipData[i].defenseStellar != -1) {
                stellarData[shipData[i].defenseStellar].defShipsLeft++;
                if (stellarData[shipData[i].defenseStellar].defShipsLeft
                        > stellarData[shipData[i].defenseStellar].defCount)
                    stellarData[shipData[i].defenseStellar].defShipsLeft =
                        stellarData[shipData[i].defenseStellar].defCount;
            }
            shipData[i].active = 0;
            shipData[i].specialMission = -1;
            shipData[i].defenseStellar = -1;
            shipData[i].tractorShip = -1;
            shipData[i].hired = 0;
            shipData[i].hailed = 0;
            shipData[i].auxMission = -1;
            shipData[i].curSystem = -1;
            shipData[i].parentShip = -1;
        }
    }
}

#define kSpawnOdds              7

/* at an arrival or a take-off: escorts, ships of missions, traffic; full: escorts are as new */
// FUNCTION: EVNOVA 0x0041af90
// MAC: _SetupShipsInSystem i386 0x00042b61 ppc 0x0004a668
void SetupShipsInSystem(short sys, unsigned char full)
{
    float total;
    float step;
    short i;
    short j;
    short m;
    short k;
    short slot;
    short sysOf;
    short n;
    short navIndex;

    DeleteAllComputerShips(0, 1);

    for (i = 1; i < kMaxShips; i++) {
        if (shipData[i].parentShip == 0 && shipData[i].active != 0) {
            if (IsDisabled(&shipData[i])) {
                shipData[i].active = 0;
                if (shipData[i].parentShip == 0
                        && shipData[i].aiType == kAITypeEscort
                        && shipData[i].specialMission == -1
                        && shipClass[shipData[i].type].inherentAI <= kAITypeBraveTrader)
                    DestroyPartialFleetCargo(i);
            } else {
                if (shipData[i].specialMission == -1) {
                    if (IsDisabled(&shipData[i])) {
                        shipData[i].active = 0;
                        shipData[i].parentShip = -1;
                    } else {
                        RespawnEscort(&shipData[i], full);
                    }
                }
            }
        }
    }

    AICalcFormationPositions(shipData, 1);

    if (shipData->jumpTimer != 0.0f) {
        total = 0.0f;
        step = 45.0f;
        while (step > 0.0f) {
            total += step;
            step -= kJumpInBrake;
        }
        for (i = 1; i < kMaxShips; i++) {
            if (shipData[i].parentShip == 0 && shipData[i].active != 0) {
                Accel(((short)shipData[i].heading + kHalfCircle) % kFullCircle, total,
                      &shipData[i].pos);
                shipData[i].jumpTimer = kJumpingIn;
                shipData[i].jumpTick = 0;
                Accel(shipData[i].heading, kJumpInSpeed, &shipData[i].vel);
            }
        }
    }

    k = 0;
    for (m = 0; m < kMaxActiveMissions; m++) {
        if (currentMissionObjectives[m].active != 0) {
            if (currentMissions[m].specialShipSyst >= 0
                    && currentMissions[m].specialShipSyst < kMaxSystems)
                sysOf = FindActiveCoLocatedSystem(currentMissions[m].specialShipSyst);
            else
                sysOf = -1;
            if ((sysOf == sys || currentMissions[m].specialShipSyst == kSystemWithPlayer)
                    && currentMissions[m].specialShipCount > 0
                    && currentMissions[m].shipDelay < 0) {
                n = currentMissions[m].specialShipCount;
                if (currentMissions[m].specialShipSyst == kSystemWithPlayer
                        && currentMissions[m].specialShipBehavior == kShipBehavProtectPlayer) {
                    for (j = 1; j < kMaxShips; j++) {
                        if (shipData[j].active != 0 && m == shipData[j].specialMission)
                            n--;
                    }
                }
                if (n > 0) {
                    for (i = 0; i < n; i++) {
                        slot = MissionDudeSpawn(currentMissions[m].specialShipDude, -1, sys, m);
                        if (slot != -1) {
                            k++;
                            if (currentMissions[m].specialShipGoal == kMissionGoalEscort) {
                                shipData[slot].pos.x = Rand(512) - 256;
                                shipData[slot].pos.y = Rand(512) - 256;
                            }
                            if (currentMissions[m].specialShipGoal == kMissionGoalRescue) {
                                shipData[slot].heading = Rand(kFullCircle);
                                shipData[slot].vel.x = shipData[slot].vel.y = 0.0f;
                                shipData[slot].inertialessSpeed = 0.0f;
                                shipData[slot].shield = 0.0f;
                                if ((shipClass[shipData[slot].type].flags
                                        & kShipArmorDisableTenth) != 0)
                                    shipData[slot].armor =
                                        shipClass[shipData[slot].type].armor * kTenthArmor - 1.0;
                                else
                                    shipData[slot].armor =
                                        shipClass[shipData[slot].type].armor * kDisableArmor - 1.0;
                                if (currentMissions[m].timeLeft <= 0
                                        && currentMissions[m].timeLeft > kNoTimeLimit)
                                    shipData[slot].boarded = 1;
                            }
                            if (currentMissions[m].specialShipStart <= kShipStartNavFirst
                                    && currentMissions[m].specialShipStart >= kShipStartNavLast) {
                                navIndex = -currentMissions[m].specialShipStart - 1;
                                if (systemData[sys].navDefault[navIndex] != -1) {
                                    shipData[slot].pos.x = stellarData[
                                        systemData[sys].navDefault[navIndex]].pos.h;
                                    shipData[slot].pos.y = stellarData[
                                        systemData[sys].navDefault[navIndex]].pos.v;
                                }
                            }
                            if (currentMissions[m].specialShipBehavior == kShipBehavProtectPlayer) {
                                shipData[slot].aiType = kAITypeEscort;
                                shipData[slot].parentShip = 0;
                                shipData[slot].formLeader = 0;
                                shipData[slot].swarmLeader = 0;
                                if (full != 0)
                                    shipData[slot].heading = shipData->heading;
                            }
                            shipData[slot].lastStellar = -2;
                            if (currentMissions[m].specialShipStart == kShipStartCloaked)
                                DoShipCloak(&shipData[slot]);
                        } else {
                            LogNumber("warning: couldn't create ship for mission ID ",
                                      currentMissions[m].misnIndex + kFirstResourceID);
                        }
                    }
                    if ((currentMissions[m].flags & kMissionAutoAbort) != 0)
                        AutoAbortMission(m);
                }
            }
        }
    }

    if (full != 0)
        AICalcFormationPositions(shipData, 1);

    for (i = 0; i < systemData[sys].avgShips; i++) {
        n = -1;
        if (Rand(kSpawnOdds) == 0) {
            n = SpawnPerson(shipData->curSystem, 0, -1);
            if (n != -1) {
                if (shipData[n].govt != -1
                        && (govtData[shipData[n].govt].flags & kGovtAlwaysDisabled) != 0) {
                    shipData[n].inertialessSpeed = 0.0f;
                    shipData[n].vel.x = 0.0f;
                    shipData[n].vel.y = 0.0f;
                }
            }
        } else if (Rand(kSpawnOdds) == 0) {
            SpawnFleet(shipData->curSystem, 0);
        } else {
            n = RandomShipSpawn(sys, kSpawnReserve);
        }
        if (n != -1) {
            AdjustedAccel(shipData[n].heading, shipClass[shipData[n].type].maxSpeed,
                          &shipData[n].vel, shipClass[shipData[n].type].maxSpeed);
        }
    }

    for (i = 0; i < kSystemPersons; i++) {
        if (systemData[sys].persons[i] != -1
                && personData[systemData[sys].persons[i]].loaded != 0
                && EvalMissionBitTestString(personData[systemData[sys].persons[i]].activeOn)
                && Rand(100) + 1 <= systemData[sys].persProbs[i]) {
            n = SpawnPerson(shipData->curSystem, 0, systemData[sys].persons[i]);
            if (n != -1) {
                AdjustedAccel(shipData[n].heading, shipClass[shipData[n].type].maxSpeed,
                              &shipData[n].vel, shipClass[shipData[n].type].maxSpeed);
                if (shipData[n].govt != -1
                        && (govtData[shipData[n].govt].flags & kGovtAlwaysDisabled) != 0) {
                    shipData[n].vel.x = 0.0f;
                    shipData[n].vel.y = 0.0f;
                    shipData[n].inertialessSpeed = 0.0f;
                }
            }
        }
    }
}

#define kSpawnSpread     750     /* from the center, on each axis */
#define kSpawnNearPort   100.0f  /* an immobile warship's distance from the first nav default */
#define kSpawnCredits    10000

#define GiveClassWeapons(ship, i) \
    for (i = 0; i < kMaxWeapTypes; i++) { \
        (ship).weap[i].count = shipClass[(ship).type].weapCount[i]; \
        (ship).weap[i].ammo = shipClass[(ship).type].weapAmmo[i]; \
    }

/* a ship of the system's dudes, anywhere; reserve: slots to be left free; the slot, -1: none */
// FUNCTION: EVNOVA 0x0041ba80
// MAC: _RandomShipSpawn i386 0x0003c0f3 ppc 0x00042798
short RandomShipSpawn(short sys, short reserve)
{
    short slot;
    short dude;
    short pick;
    short i;
    short spread;

    reserve = abs(reserve);
    for (slot = 1; slot < kMaxShips - reserve; slot++) {
        if (shipData[slot].active != 0)
            continue;
        dude = SelectDudeFieldFromSystem(&systemData[sys]);
        if (dude == -1)
            continue;
        dude = systemData[sys].dudeTypes[dude];
        pick = SelectShipFieldFromDude(&dudeData[dude], 0);
        if (pick >= 0 && pick < kDudeShipSlots) {
            shipData[slot].active = 1;
            shipData[slot].curSystem = sys;
            spread = kSpawnSpread;
            shipData[slot].dude = dude;
            shipData[slot].type = dudeData[dude].shipTypes[pick];
            shipData[slot].govt = dudeData[dude].govt;
            if (dudeData[dude].aiType >= 1)
                shipData[slot].aiType = dudeData[dude].aiType;
            else
                shipData[slot].aiType = shipClass[shipData[slot].type].inherentAI;
            if (shipData[slot].aiType == kAITypeWarship &&
                systemData[shipData[slot].curSystem].navDefault[0] != -1 &&
                shipClass[shipData[slot].type].maxSpeed == 0.0) {
                shipData[slot].pos.x =
                    stellarData[systemData[shipData[slot].curSystem].navDefault[0]].pos.h;
                shipData[slot].pos.y =
                    stellarData[systemData[shipData[slot].curSystem].navDefault[0]].pos.v;
                Accel(Rand(kFullCircle), kSpawnNearPort, &shipData[slot].pos);
            } else {
                shipData[slot].pos.x = Rand(spread * 2) - spread;
                shipData[slot].pos.y = Rand(spread * 2) - spread;
            }
            shipData[slot].vel.x = shipData[slot].vel.y = 0;
            shipData[slot].inertialessSpeed = 0;
            shipData[slot].navTargetKind = -1;
            shipData[slot].jumpTimer = 0;
            shipData[slot].aiState = kAIStateHiJack;
            shipData[slot].aiSubstate = kSubLoJack;
            shipData[slot].boarded = 0;
            shipData[slot].formerEscort = kFormerNone;
            shipData[slot].cloakDir = 0;
            shipData[slot].cloak = 0;
            shipData[slot].specialMission = -1;
            shipData[slot].grudge = 0;
            shipData[slot].aiTimer = 0;
            shipData[slot].heading = Rand(kFullCircle);
            shipData[slot].parentShip = -1;
            shipData[slot].targetShip = -1;
            shipData[slot].targetStellar = -1;
            shipData[slot].deathTimer = 0;
            shipData[slot].ionization = 0;
            shipData[slot].ionColor = 0;
            shipData[slot].lightLevel = 0.0f;
            shipData[slot].blinkCount = 0;
            shipData[slot].altSet = 0;
            shipData[slot].animSet = 0;
            shipData[slot].escapePods = shipClass[shipData[slot].type].podCount;
            shipData[slot].foldSet =
                shipClass[shipData[slot].type].baseSets - 1;
            shipData[slot].foldDir = 0;
            shipData[slot].frameTimer = 0;
            shipData[slot].shieldGlow = 0;
            shipData[slot].weapGlow = 0;
            shipData[slot].annoyance = 0.0f;
            shipData[slot].bankDir = 0;
            shipData[slot].skill = RandomSkillLevel(shipData[slot].type);
            shipData[slot].credits = kSpawnCredits;
            shipData[slot].aggression = Rand(3) ^ 2; /* BUG: ^ is xor, not a power: 2, 3 or 0 */
            shipData[slot].shield = shipClass[shipData[slot].type].shield;
            shipData[slot].armor = shipClass[shipData[slot].type].armor;
            shipData[slot].fuel = shipClass[shipData[slot].type].fuel;
            shipData[slot].defenseStellar = -1;
            shipData[slot].tractorShip = -1;
            shipData[slot].hired = 0;
            shipData[slot].hailed = 0;
            shipData[slot].hasAfterburner = AIHasAfterburner(&shipData[slot]);
            shipData[slot].canScoop = ShipCanScoop(&shipData[slot]);
            shipData[slot].auxMission = -1;
            shipData[slot].escortOrder = -1;
            shipData[slot].persType = -1;
            shipData[slot].thrust = 0;
            shipData[slot].speedLimit = 0;
            shipData[slot].fireQueued = 0;
            shipData[slot].odds = -1.0f;
            shipData[slot].engineGlow = kHiliteFull;
            shipData[slot].aimWeapon = -1;
            shipData[slot].fireTick = 0;
            shipData[slot].hailTick = 0;
            shipData[slot].aimWeapon = -1;
            shipData[slot].seesCloaked[0] = -1;
            shipData[slot].seesCloaked[1] = -1;
            shipData[slot].decloaksWhenHit = -1;
            shipData[slot].animSet = 0;
            shipData[slot].animTimer = 0;
            shipData[slot].sellOnLanding = 0;
            shipData[slot].upgradeOnLanding = 0;
#if NOVA_VER > 10000
            shipData[slot].fuelRegenState = -1;
            shipData[slot].escortMayAttack = 0;
            shipData[slot].voiceClass = Rand(2);
#endif
            for (i = 0; i < kJamTypes; i++)
                shipData[slot].jamming[i] = -1;
            if (shipData[slot].govt != -1 &&
                (govtData[shipData[slot].govt].flags & kGovtAlwaysDisabled) != 0)
                shipData[slot].engineGlow = 0;
            if (shipClass[shipData[slot].type].baseSets > 0)
                shipData[slot].animSet =
                    Rand(shipClass[shipData[slot].type].baseSets);
            if (shipClass[shipData[slot].type].animDelay > 0)
                shipData[slot].animTimer =
                    Rand(shipClass[shipData[slot].type].animDelay);
            GiveClassWeapons(shipData[slot], i);
            AISetup(&shipData[slot]);
            return slot;
        }
        shipData[slot].active = 0;
        return -1;
    }
    return -1;
}

/* the way a ship makes while it brakes from its jump */
#define GetBrakingDistance(dist, speed) \
    { \
        dist = 0; \
        speed = kJumpInSpeed; \
        while (speed > 0) { \
            dist += speed; \
            speed -= kJumpInBrake; \
        } \
    }

/* a ship, a person or a fleet that arrives by a jump */
// FUNCTION: EVNOVA 0x0041c710
// MAC: _HyperShipSpawn i386 0x0004291a ppc 0x0004a36c
short HyperShipSpawn(short sys)
{
    short slot;
    short stellar;
    float speed;
    float dist;
    FloatPoint pt;

    if (Rand(kSpawnOdds) == 0) {
        slot = SpawnPerson(sys, 1, -1);
    } else if (Rand(kSpawnOdds) == 0) {
        slot = -1;
        SpawnFleet(sys, 1);
    } else {
        slot = RandomShipSpawn(sys, kSpawnReserve);
        if (slot != -1) {
            if (ShipFuelCapacity(&shipData[slot]) <= 0) {
                shipData[slot].active = 0;
                return -1;
            }
        }
    }
    if (slot != -1) {
        GetBrakingDistance(dist, speed);
        shipData[slot].pos.x = shipData[slot].pos.y = 0;
        Accel(Rand(kFullCircle), dist + kJumpInDistance, &shipData[slot].pos);
        pt.x = pt.y = 0;
        shipData[slot].heading =
            CalcInterceptAngle(&shipData[slot].pos, &pt);
        shipData[slot].lastStellar = -2;
        shipData[slot].prevSystem = -1;
        shipData[slot].vel.x = 0;
        shipData[slot].vel.y = 0;
        shipData[slot].inertialessSpeed = 0;
        stellar = PickEmergeStellar(&shipData[slot]);
        if (stellar != -1) {
            AIMakeShipEmergeFromHyperGate(&shipData[slot], stellar);
            shipData[slot].pos.x = stellarData[stellar].pos.h;
            shipData[slot].pos.y = stellarData[stellar].pos.v;
        } else {
            shipData[slot].jumpTimer = kJumpingIn;
            shipData[slot].jumpTick = ReadTick();
            Accel(shipData[slot].heading, kJumpInSpeed, &shipData[slot].vel);
            AIMakeShipJumpIn(&shipData[slot]);
        }
        return slot;
    }
    return -1;
}

/* a ship of this dude, for auxiliary ships and defenders of stellars */
// FUNCTION: EVNOVA 0x0041c9f0
// MAC: _SpecificDudeSpawn i386 0x0003d0eb ppc 0x00043c0c
short SpecificDudeSpawn(short dude, short sys, short reserve,
                        unsigned char allowAll)
{
    short slot;
    short pick;
    short i;

    slot = GenericRandomShipSpawn(sys, reserve);
    if (slot != -1) {
        pick = SelectShipFieldFromDude(&dudeData[dude], allowAll);
        if (pick >= 0 && pick < kDudeShipSlots) {
            shipData[slot].dude = dude;
            shipData[slot].type = dudeData[dude].shipTypes[pick];
            shipData[slot].govt = dudeData[dude].govt;
            if (dudeData[dude].aiType >= 1)
                shipData[slot].aiType = dudeData[dude].aiType;
            else
                shipData[slot].aiType = shipClass[shipData[slot].type].inherentAI;
            AISetup(&shipData[slot]);
            GiveClassWeapons(shipData[slot], i);
            shipData[slot].shield = shipClass[shipData[slot].type].shield;
            shipData[slot].armor = shipClass[shipData[slot].type].armor;
            return slot;
        }
        shipData[slot].active = 0;
        return -1;
    }
    return -1;
}

/* a special ship of a mission */
// FUNCTION: EVNOVA 0x0041cf40
// MAC: _MissionDudeSpawn i386 0x0003cd3b ppc 0x00043784
short MissionDudeSpawn(short dude, short wantType, short sys, short mission)
{
    short slot;
    short pick;
    short i;
    short roll;

    slot = GenericRandomShipSpawn(sys, kSpawnReserve);
    if (slot != -1) {
        roll = Rand(100) + 1;
        pick = -1;
        if (wantType != -1 &&
            (currentMissions[mission].flags & kMissionFixedShipType) != 0 &&
            currentMissions[mission].specialShipCount == 1) {
            for (i = 0; i < kDudeShipSlots; i++) {
                if (wantType == dudeData[dude].shipTypes[i]) {
                    currentMissions[mission].specialShipPreselectType = i;
                    break;
                }
            }
        }
        if (currentMissions[mission].specialShipPreselectType != -1)
            pick = currentMissions[mission].specialShipPreselectType;
        else {
            pick = SelectShipFieldFromDude(&dudeData[dude], 0);
#if NOVA_VER > 10000
            if (pick == -1)
                pick = SelectShipFieldFromDude(&dudeData[dude], 1);
#endif
        }
        if (pick >= 0 && pick <= kDudeShipSlots) {
            shipData[slot].specialMission = mission;
            shipData[slot].dude = dude;
            shipData[slot].type = dudeData[dude].shipTypes[pick];
            shipData[slot].govt = dudeData[dude].govt;
            shipData[slot].boarded = 0;
            shipData[slot].formerEscort = kFormerNone;
            shipData[slot].cloakDir = 0;
            shipData[slot].cloak = 0;
            shipData[slot].aiTimer = 0;
            if (dudeData[dude].aiType >= 1)
                shipData[slot].aiType = dudeData[dude].aiType;
            else
                shipData[slot].aiType = shipClass[shipData[slot].type].inherentAI;
            AISetup(&shipData[slot]);
            GiveClassWeapons(shipData[slot], i);
            shipData[slot].shield = shipClass[shipData[slot].type].shield;
            shipData[slot].armor = shipClass[shipData[slot].type].armor;
            shipData[slot].escapePods = shipClass[shipData[slot].type].podCount;
            shipData[slot].foldSet =
                shipClass[shipData[slot].type].baseSets - 1;
            shipData[slot].skill = RandomSkillLevel(shipData[slot].type);
            if (shipClass[shipData[slot].type].baseSets > 0)
                shipData[slot].animSet =
                    Rand(shipClass[shipData[slot].type].baseSets);
            if (shipClass[shipData[slot].type].animDelay > 0)
                shipData[slot].animTimer =
                    Rand(shipClass[shipData[slot].type].animDelay);
            if (currentMissions[mission].specialShipBehavior == kShipBehavAttackPlayer)
                AIMakeShipAttackPlayer(&shipData[slot]);
            return slot;
        }
        shipData[slot].active = 0;
        return -1;
    }
    return -1;
}

#define kMisnTimerMax       32000

#define kFleetOdds          500
#define kFleetProbRange     100
/* the fleet sent at a player whose escorts carry this much */
#define kEscortFleetHeavy   255
#define kEscortFleetLight   254
#define kEscortCargoHeavy   200
#define kEscortCargoLight   50

#define kEntryJitter        512
#define kEntryJitterBias    256.0f

/* from time to time: traffic, fleets, and what missions and stellars still have to send */
// FUNCTION: EVNOVA 0x0041d6e0
// MAC: _EnterMoreShips i386 0x00043459 ppc 0x0004b11c
void EnterMoreShips(short sys)
{
    FloatPoint spot;
    FloatPoint origin;
    short n;
    short i;
    short left;
    short j;
    short toSpawn;
    short count;
    short heading;
    FloatPoint dest;
    short cargo;
    short roll;
    short pick;
    float dist;
    float speed;

    count = 0;
    for (i = 0; i < kMaxActiveMissions; i++) {
        if (currentMissionObjectives[i].active) {
            if (currentMissions[i].auxShipDelay <= 0) {
                if (currentMissions[i].auxShipDude != -1
                    && currentMissions[i].auxShipsSpawned < currentMissions[i].auxShipsLeft) {
                    left = currentMissions[i].auxShipsLeft - currentMissions[i].auxShipsSpawned;
                    if (ValidAuxShipSystem(shipData[0].curSystem, i)
                        && left > 0) {
                        GetBrakingDistance(dist, speed);
                        heading = Rand(kFullCircle);
                        spot.x = spot.y = 0.0f;
                        Accel(heading, dist + kJumpInDistance, &spot);
                        for (n = 0; n < left; n++) {
                            count = SpecificDudeSpawn(currentMissions[i].auxShipDude, sys,
                                                      kSpawnReserve, 0);
                            if (count != -1) {
                                shipData[count].auxMission = i;
                                currentMissions[i].auxShipsSpawned++;
                                if ((currentMissions[i].flags & kMissionInfiniteAuxShips) == 0)
                                    currentMissions[i].auxShipsLeft--;
                                shipData[count].pos.x =
                                    spot.x + Rand(kEntryJitter) - kEntryJitterBias;
                                shipData[count].pos.y =
                                    spot.y + Rand(kEntryJitter) - kEntryJitterBias;
                                GetBrakingDistance(dist, speed);
                                origin.x = origin.y = 0.0f;
                                shipData[count].heading = CalcInterceptAngle(
                                    &shipData[count].pos, &origin);
                                shipData[count].lastStellar = -2;
                                shipData[count].prevSystem = -2;
                                shipData[count].vel.x = shipData[count].vel.y = 0;
                                shipData[count].inertialessSpeed = 0;
                                shipData[count].jumpTimer = kJumpingIn;
                                shipData[count].jumpTick = ReadTick();
                                Accel(shipData[count].heading, kJumpInSpeed,
                                      &shipData[count].vel);
                            }
                        }
                        if (currentMissions[i].flags & kMissionAutoAbort)
                            AutoAbortMission(i);
                    }
                }
            }
            count = 0;
            toSpawn = 0;
            if (currentMissions[i].specialShipSyst >= 0 && currentMissions[i].specialShipSyst < kMaxSystems)
                pick = FindActiveCoLocatedSystem(currentMissions[i].specialShipSyst);
            else
                pick = -1;
            if (currentMissions[i].specialShipSyst == kSystemWithPlayer
                || pick == shipData[0].curSystem)
                toSpawn = currentMissions[i].specialShipCount;
            if (currentMissions[i].specialShipStart == kShipStartJumpIn) {
                toSpawn = currentMissions[i].specialShipCount - currentMissions[i].specialShipsJumpedIn;
                if (currentMissions[i].specialShipSyst != kSystemWithPlayer
                    && pick != shipData[0].curSystem
                    && currentMissions[i].specialShipsJumpedIn <= 0)
                    toSpawn = 0;
            }
            if (toSpawn > 0) {
                if (currentMissions[i].shipDelay > 0)
                    if (currentMissions[i].shipDelay <= kMisnTimerMax)
                        currentMissions[i].shipDelay--;
                if (currentMissions[i].specialShipCount > 0 && currentMissions[i].shipDelay == 0) {
                    currentMissions[i].shipDelay = -1;
                    GetBrakingDistance(dist, speed);
                    if (shipData[0].prevSystem == -1) {
                        heading = Rand(kFullCircle);
                    } else {
                        origin.x =
                            systemData[shipData[0].curSystem].pos.h;
                        origin.y =
                            systemData[shipData[0].curSystem].pos.v;
                        dest.x =
                            systemData[shipData[0].prevSystem].pos.h;
                        dest.y =
                            systemData[shipData[0].prevSystem].pos.v;
                        heading = CalcInterceptAngle(&origin, &dest);
                    }
                    spot.x = spot.y = 0.0f;
                    Accel(heading, dist + kJumpInDistance, &spot);
                    for (n = 0; n < toSpawn; n++) {
                        /* BUG: reuses count for the ship index, so the tally below inherits it */
                        count = MissionDudeSpawn(currentMissions[i].specialShipDude, -1, sys, i);
                        if (count != -1) {
                            currentMissions[i].specialShipsJumpedIn++;
                            shipData[count].pos.x =
                                spot.x + Rand(kEntryJitter) - kEntryJitterBias;
                            shipData[count].pos.y =
                                spot.y + Rand(kEntryJitter) - kEntryJitterBias;
                            GetBrakingDistance(dist, speed);
                            origin.x = origin.y = 0.0f;
                            shipData[count].heading = CalcInterceptAngle(
                                &shipData[count].pos, &origin);
                            shipData[count].lastStellar = -2;
                            shipData[count].prevSystem = -2;
                            shipData[count].vel.x = shipData[count].vel.y = 0;
                            shipData[count].inertialessSpeed = 0;
                            shipData[count].jumpTimer = kJumpingIn;
                            shipData[count].jumpTick = ReadTick();
                            Accel(shipData[count].heading, kJumpInSpeed,
                                  &shipData[count].vel);
                        }
                    }
                    if (currentMissions[i].flags & kMissionAutoAbort)
                        AutoAbortMission(i);
                }
            }
            if (currentMissions[i].auxShipDelay > 0)
                if (currentMissions[i].auxShipDelay <= kMisnTimerMax)
                    currentMissions[i].auxShipDelay--;
        }
    }

    for (n = 1; n < kMaxShips; n++)
        if (shipData[n].active && sys == shipData[n].curSystem
            && shipData[n].parentShip != 0)
            count++;
    if (count < systemData[sys].avgShips) {
        roll = Rand(kFleetOdds);
        if (roll == 1) {
            if (systemData[sys].fleetCount > 0
                && Rand(kFleetProbRange) + 1 <= systemData[sys].fleetProbTotal) {
                pick = SelectFleetFromSystem(&systemData[sys]);
                if (pick != -1)
#if NOVA_VER > 10001
                    HyperSpawnFleet(sys, pick, -1, 1);
#else
                    HyperSpawnFleet(sys, pick, 1);
#endif
                else
                    roll = 0;
            } else {
                roll = 0;
            }
        }
        if (roll == 0) {
            pick = SelectDudeFieldFromSystem(&systemData[sys]);
            if (pick != -1)
                HyperShipSpawn(sys);
        }
    }

    for (j = 0; j < kNavSlots; j++) {
        if (systemData[sys].navDefault[j] != -1
            && stellarData[systemData[sys].navDefault[j]].defenseActive != 0
            && stellarData[systemData[sys].navDefault[j]].defShipsLeft > 0) {
            count = 0;
            for (n = 1; n < kMaxShips; n++)
                if (shipData[n].active && shipData[n].defenseStellar != -1
                    && shipData[n].defenseStellar == systemData[sys].navDefault[j])
                    count++;
            i = stellarData[systemData[sys].navDefault[j]].defCount % kDefWaveModulus;
            if (count < i) {
                SpawnStellarDefenseShip(systemData[sys].navDefault[j]);
                stellarData[systemData[sys].navDefault[j]].defShipsLeft--;
                break;
            }
        }
    }

    SpawnNagShip();
    if (antiEscortDelay == 0) {
        antiEscortDelay = -1;
        cargo = 0;
        for (n = 1; n < kMaxShips; n++)
            if (shipData[n].active && shipData[n].parentShip == 0
                && shipData[n].aiType == kAITypeEscort && shipData[n].specialMission == -1
                && shipClass[shipData[n].type].inherentAI <= kAITypeBraveTrader)
                cargo += shipClass[shipData[n].type].cargo;
        if (cargo >= kEscortCargoHeavy)
#if NOVA_VER > 10001
            HyperSpawnFleet(shipData[0].curSystem, kEscortFleetHeavy, kAITypeInterceptor, 1);
#else
            HyperSpawnFleet(shipData[0].curSystem, kEscortFleetHeavy, 1);
#endif
        else if (cargo >= kEscortCargoLight)
#if NOVA_VER > 10001
            HyperSpawnFleet(shipData[0].curSystem, kEscortFleetLight, kAITypeInterceptor, 1);
#else
            HyperSpawnFleet(shipData[0].curSystem, kEscortFleetLight, 1);
#endif
    } else {
        antiEscortDelay--;
    }
}

/* puts an escort beside the player again; full: as new */
// FUNCTION: EVNOVA 0x0041e240
// MAC: _RespawnEscort i386 0x0003d4b8 ppc 0x00044098
void RespawnEscort(ShipObj *ship, unsigned char full)
{
    short i;

    if (ship->parentShip != 0)
        return;

    ship->lastStellar = -2;
    ship->prevSystem = -2;
    ship->thrust = 0;
    ship->speedLimit = 0;
    ship->persType = -1;
    ship->fireQueued = 0;
    ship->odds = -1.0f;
    ship->engineGlow = 0;
    ship->fireTick = 0;
    ship->hailTick = 0;
    ship->aimWeapon = -1;
    ship->dude = -1;
    ship->persType = -1;
    ship->specialMission = -1;
    ship->ionization = 0;
    ship->escortMayAttack = 0;
    if (full) {
        ship->shield = ShipShieldCapacity(ship);
        ship->armor = ShipArmorCapacity(ship);
    }
    ship->curSystem = shipData->curSystem;
    ship->heading = shipData->heading;
    ship->swarmLeader = -1;
    ship->formLeader = 0;
    ship->formPos.x = 0;
    ship->formPos.y = 0;
    shipData->hasFormation = 1;
    ship->vel.x = ship->vel.y = 0;
    ship->inertialessSpeed = 0;
    if (full)
        GiveClassWeapons(*ship, i);
    for (i = 0; i < kCargoTypes; i++)
        ship->cargo[i] = 0;
    AIMakeEscortFlyInForm(ship);
}

/* weapType is a bay weapon of the parent: its ammoType is the ship */

// FUNCTION: EVNOVA 0x0041e640
// MAC: _LaunchFighter i386 0x0003d62d ppc 0x00044238
unsigned char LaunchFighter(ShipObj *parent, short weapType)
{
    short slot;
    short i;
    short n;
    short inaccuracy;

#if NOVA_VER <= 10000
    if (weapType == -1)
#else
    if (weapType < 0 || weapType > kMaxWeapTypes) /* BUG: admits kMaxWeapTypes, one past weaponStats */
#endif
#if NOVA_VER <= 10002
        return;
#else
        return 0;
#endif
    slot = GenericRandomShipSpawn(parent->curSystem, kSpawnReserve);
    if (slot != -1) {
        shipData[slot].active = 1;
        shipData[slot].curSystem = parent->curSystem;
        shipData[slot].pos.x = parent->pos.x;
        shipData[slot].pos.y = parent->pos.y;
        shipData[slot].vel.x = parent->vel.x;
        shipData[slot].vel.y = parent->vel.y;
        shipData[slot].inertialessSpeed = parent->inertialessSpeed;
        shipData[slot].type = weaponStats[weapType].ammoType - kFirstResourceID;
        shipData[slot].defenseStellar = -1;
        shipData[slot].tractorShip = -1;
        shipData[slot].hailed = 0;
        shipData[slot].hasAfterburner = AIHasAfterburner(&shipData[slot]);
        shipData[slot].canScoop = ShipCanScoop(&shipData[slot]);
        shipData[slot].hired = 0;
        shipData[slot].auxMission = -1;
        shipData[slot].aiType = kAITypeFighter;
        shipData[slot].govt = parent->govt;
        shipData[slot].navTargetKind = -1;
        shipData[slot].jumpTimer = 0;
        shipData[slot].aiState = kAIStateHiJack;
        shipData[slot].aiSubstate = kSubLoJack;
        shipData[slot].boarded = 0;
        shipData[slot].formerEscort = kFormerNone;
        shipData[slot].cloakDir = 0;
        shipData[slot].cloak = 0;
        shipData[slot].grudge = 0;
        shipData[slot].lastStellar = -2;
        shipData[slot].prevSystem = -2;
        shipData[slot].shield = shipClass[shipData[slot].type].shield;
        shipData[slot].armor = shipClass[shipData[slot].type].armor;
        shipData[slot].aiTimer = weaponStats[weapType].lifetime;
        shipData[slot].parentShip = parent->index;
        shipData[slot].heading = parent->heading;
        shipData[slot].persType = -1;
        shipData[slot].dude = -1;
        shipData[slot].specialMission = -1;
        shipData[slot].ionization = 0;
        shipData[slot].ionColor = 0;
        shipData[slot].lightLevel = 0;
        shipData[slot].blinkCount = 0;
        shipData[slot].altSet = 0;
        shipData[slot].animSet = 0;
        shipData[slot].escapePods = shipClass[shipData[slot].type].podCount;
        shipData[slot].foldSet =
            shipClass[shipData[slot].type].baseSets - 1;
        shipData[slot].foldDir = 0;
        shipData[slot].frameTimer = 0;
        shipData[slot].shieldGlow = 0;
        shipData[slot].weapGlow = 0;
        shipData[slot].annoyance = 0;
        shipData[slot].bankDir = 0;
        shipData[slot].animTimer = 0;
        shipData[slot].seesCloaked[0] = -1;
        shipData[slot].seesCloaked[1] = -1;
        shipData[slot].decloaksWhenHit = -1;
        shipData[slot].escortOrder = -1;
        shipData[slot].sellOnLanding = 0;
        shipData[slot].upgradeOnLanding = 0;
#if NOVA_VER > 10000
        shipData[slot].fuelRegenState = -1;
#endif
        shipData[slot].escortMayAttack = 0;
        shipData[slot].voiceClass = Rand(2);
        shipData[slot].shield = ShipShieldCapacity(&shipData[slot]);
        shipData[slot].armor = ShipArmorCapacity(&shipData[slot]);
        if (shipClass[shipData[slot].type].inherentGovtB != -1
            && govtData[shipClass[shipData[slot].type].inherentGovtB].voiceClass != -1)
            shipData[slot].voiceClass =
                govtData[shipClass[shipData[slot].type].inherentGovtB].voiceClass;
        for (i = 0; i < kJamTypes; i++)
            shipData[slot].jamming[i] = -1;
        if (shipClass[shipData[slot].type].baseSets > 0)
            shipData[slot].animSet =
                Rand(shipClass[shipData[slot].type].baseSets);
        if (shipClass[shipData[slot].type].animDelay > 0)
            shipData[slot].animTimer =
                Rand(shipClass[shipData[slot].type].animDelay);
        if (shipData[slot].parentShip == 0
            && shipClass[shipData[slot].type].escortType == kEscortFighter) {
            n = 0;
            for (i = 1; i < kMaxShips; i++) {
                if (i != slot && shipData[i].active != 0
                    && shipData[i].parentShip == shipData[slot].parentShip) {
                    n++;
                    break;
                }
            }
            if (n == 0 && playerEscortOrders[kEscortFighter] == kOrderRegroup)
                playerEscortOrders[kEscortFighter] = -1;
        } else {
            for (i = 1; i < kMaxShips; i++) {
                if (i != slot && shipData[i].active != 0
                    && shipData[i].parentShip == shipData[slot].parentShip
                    && shipClass[shipData[i].type].escortType ==
                       shipClass[shipData[slot].type].escortType
                    && shipData[i].escortOrder != -1) {
                    shipData[slot].escortOrder = shipData[i].escortOrder;
                    break;
                }
            }
        }
        if (parent->index == 0)
            shipData[slot].targetShip = -1;
        else
            shipData[slot].targetShip = parent->targetShip;
        inaccuracy = weaponStats[weapType].inaccuracy;
        if (inaccuracy > 0)
            shipData[slot].heading += Rand(inaccuracy * 2) - inaccuracy;
        AdjustedAccel(shipData[slot].heading, weaponStats[weapType].speed100,
                      &shipData[slot].vel,
                      ShipMaxSpeed(&shipData[slot]));
        GiveClassWeapons(shipData[slot], i);
        if (shipData[slot].targetShip != -1) {
            if (shipData[slot].parentShip == shipData[slot].targetShip
                || (shipData[slot].parentShip ==
                    shipData[shipData[slot].targetShip].parentShip
                    && shipData[slot].parentShip != -1))
                shipData[slot].targetShip = -1;
        }
        AISetup(&shipData[slot]);
        return 1;
    }
    return 0;
}

#define kUnitsPerBox        5.0
#define kMaxBoxesPerShip    12

#define kBoxFree            (-1.0F) /* timer: below this the slot is free */
#define kBoxFrames          36
#define kBoxSpins           4

/* withMissions: that of missions too, which then fail */
// FUNCTION: EVNOVA 0x0041f330
// MAC: _JettisonCargo i386 0x0003dffd ppc 0x00044e9c
void JettisonCargo(Boolean withMissions)
{
    short boxes;
    short total;
    short escortCargo;
    short share;
    double units;
    double holds;
    double fleetHolds;
    short i;
    short j;
    short k;
    unsigned char text[256];
    double portion;
    Boolean toldMission;

    toldMission = 0;
    total = 0;
    for (i = 0; i <= kLastCommodity; i++)
        total += shipData[0].cargo[i];
    for (i = 0; i < kMaxJunks; i++) {
        if (junkData[i].held > 0) {
            total += junkData[i].held;
            junkData[i].held = 0;
        }
    }
    escortCargo = share = total;
    if (withMissions != 0) {
        for (k = 0; k < kMaxActiveMissions; k++) {
            if (currentMissionObjectives[k].active != 0 && currentMissions[k].cargoLoaded != 0
                && currentMissions[k].cargoType != -1 && currentMissions[k].cargoQty >= 0
#if NOVA_VER > 10000
                && currentMissions[k].canAbort != 0
#endif
                ) {
                total += currentMissions[k].cargoQty;
                share += currentMissions[k].cargoQty;
                currentMissions[k].cargoLoaded = 0;
#if NOVA_VER <= 10000
                if ((currentMissions[k].flags & kMissionHidden) == 0) {
#else
                if ((currentMissions[k].flags & kMissionHidden) == 0
                    && playerIsLanded == 0) {
#endif
                    GetIndString(text, kGameStrList, kStrMissionFailed);
                    DisplayComm((char *)text, kCommFrames, 0, kCommTextSize, &rgbWhite, 0, 0);
                    toldMission = 1;
                }
                QuickMissionFailure(k);
                if (total == 0) {
                    total++;
                    share++;
                }
            }
        }
    }
    fleetHolds = TotalFleetHolds();
    for (i = 0; i < kMaxShips; i++) {
        if ((shipData[i].active != 0 && shipData[i].parentShip == 0
             && shipData[i].aiType == kAITypeEscort && shipData[i].specialMission == -1
             && shipClass[shipData[i].type].inherentAI <= kAITypeBraveTrader)
            || i == 0) {
            if (i == 0)
                holds = ShipTotalHolds();
            else
                holds = shipClass[shipData[i].type].cargo;
            portion = holds / fleetHolds;
            if (i == 0)
                units = share;
            else
                units = portion * escortCargo;
            if (units > 0.0) {
#if NOVA_VER > 10000
                if (playerIsLanded == 0)
#endif
                {
                    boxes = units / kUnitsPerBox;
                    if (boxes <= 0)
                        boxes += 1;
                    if (boxes > kMaxBoxesPerShip)
                        boxes = kMaxBoxesPerShip;
                    for (j = 0; j < boxes; j++)
                        SpawnBox(i);
                }
                statusRedraw[kRedrawCargo] = 1;
            }
        }
    }
    for (i = 0; i <= kLastCommodity; i++)
        shipData[0].cargo[i] = 0;
#if NOVA_VER <= 10000
    if (total > 0) {
#else
    if (total > 0 && playerIsLanded == 0) {
#endif
        PlaySound(beepSnd[kBeepMessage], 1, gSoundVolume, gSoundVolume);
        if (!toldMission) {
            if (withMissions)
                GetIndString(text, kGameStrList, kStrCargoJettisoned);
            else
                GetIndString(text, kGameStrList, kStrOtherCargoJettisoned);
            DisplayComm((char *)text, kCommFrames, 0, kCommTextSize, &rgbWhite, 0, 0);
        }
    }
    ResetPlayerPrecalcedValues();
}

// FUNCTION: EVNOVA 0x0041f800
// MAC: _SpawnBox i386 0x0003dd74 ppc 0x00044b44
void SpawnBox(short from)
{
    short slot;
    short i;
    short mag;
    short spin;

    slot = -1;
    for (i = 0; i < kMaxBoxes; i++) {
        if (boxData[i].timer < kBoxFree) {
            slot = i;
            break;
        }
    }
    if (slot == -1)
        return;

    boxData[slot].pos.x = shipData[from].pos.x;
    boxData[slot].pos.y = shipData[from].pos.y;
    boxData[slot].vel.x = shipData[from].vel.x;
    boxData[slot].vel.y = shipData[from].vel.y;
    boxData[slot].timer = Rand(90) + 180;
    boxData[slot].system = shipData[from].curSystem;
    boxData[slot].angle = Rand(kBoxFrames);
    boxData[slot].mining = 0;
    boxData[slot].pict = 0;
    spin = Rand(kBoxSpins);
    if (spin == 0)
        boxData[slot].spin = -1;
    if (spin == 1)
        boxData[slot].spin = 0;
    if (spin == 2)
        boxData[slot].spin = 0;
    if (spin == 3)
        boxData[slot].spin = 1;
    mag = GetSpriteXSize(shipData[from].sprite) * 0.5;
    Accel(((short)shipData[from].heading + kHalfCircle) % kFullCircle, mag, &boxData[slot].pos);
    Accel(((short)shipData[from].heading + kHalfCircle + Rand(30) - Rand(15)) % kFullCircle,
          (float)(Rand(40) + 30) / 100.0, &boxData[slot].vel);
}

/* what an asteroid leaves */
// FUNCTION: EVNOVA 0x0041fb50
// MAC: _SpawnScoopableBox i386 0x0003e3c5 ppc 0x00045328
void SpawnScoopableBox(FloatPoint *pos, short cargoType, short pict)
{
    short slot;
    short i;
    short spin;

    slot = -1;
    for (i = 0; i < kMaxBoxes; i++) {
        if (boxData[i].timer < kBoxFree) {
            slot = i;
            break;
        }
    }
    if (slot == -1)
        return;

    boxData[slot].pos.x = pos->x;
    boxData[slot].pos.y = pos->y;
    boxData[slot].timer = Rand(200) + 300;
    boxData[slot].system = shipData[0].curSystem;
    boxData[slot].angle = Rand(kBoxFrames);
    boxData[slot].mining = 1;
    boxData[slot].cargoType = cargoType;
    boxData[slot].pict = pict;
    spin = Rand(kBoxSpins);
    if (spin == 0)
        boxData[slot].spin = -1;
    if (spin == 1)
        boxData[slot].spin = 0;
    if (spin == 2)
        boxData[slot].spin = 0;
    if (spin == 3)
        boxData[slot].spin = 1;
    boxData[slot].vel.x = boxData[slot].vel.y = 0;
    Accel(Rand(kFullCircle), (Rand(81) + 60) * 0.2 * 0.01, &boxData[slot].vel);
}

// FUNCTION: EVNOVA 0x0041fd30
// MAC: _SpawnShot i386 0x0003e550 ppc 0x00045560
short SpawnShot(short ship, short target, short weapType, Boolean isSub)
{
    short slot;
    short i;
    short roll;
    short angle;
    short side;
#if NOVA_VER > 10004
    short lane;
#endif
    Boolean intercept;

    if (weapType < 0 || weapType >= kMaxWeapTypes) {
        return -1;
    }
    if (weaponStats[weapType].graphic < 0 || weaponStats[weapType].graphic >= kWeapTypeTop) {
        return -1;
    }

    /* a free slot */
    slot = -1;
    for (i = 0; i < kMaxShots; i++) {
        if (shotData[i].life < kShotSpentLife) {
            slot = i;
            break;
        }
    }
    if (slot == -1) {
        return -1;
    }
#if NOVA_VER > 10004
    side = 0;
#endif

    /* from the ship, with its course and speed */
    if (ship >= 0 && ship < kMaxShips && !isSub) {
        shotData[slot].pos.x = shipData[ship].pos.x;
        shotData[slot].pos.y = shipData[ship].pos.y;
        shotData[slot].vel.x = shipData[ship].vel.x;
        shotData[slot].vel.y = shipData[ship].vel.y;
        angle = shipData[ship].heading;
        intercept = 0;
        if (weaponStats[weapType].guidance == kGuidanceTurret
                || weaponStats[weapType].guidance == kGuidanceFrontQuad
                || weaponStats[weapType].guidance == kGuidanceRearQuad) {
            if (target != -1) {
                angle = CalcInterceptAngle(&shipData[ship].pos,
                                           &shipData[target].pos);
                intercept = 1;
            } else {
                if (weaponStats[weapType].guidance == kGuidanceFrontQuad) {
                    angle = shipData[ship].heading;
                }
            }
        }
        if (ship == 0) {
            if (weaponStats[weapType].guidance != kGuidanceTurret
                    && weaponStats[weapType].guidance != kGuidanceFrontQuad
                    && weaponStats[weapType].guidance != kGuidanceRearQuad) {
                shotData[slot].vel.x = shipData[ship].vel.x;
                shotData[slot].vel.y = shipData[ship].vel.y;
            }
            if (weaponStats[weapType].guidance == kGuidanceFreefall) {
                shotData[slot].vel.x *= 0.8;
                shotData[slot].vel.y *= 0.8;
            }
        }
    } else {
        shotData[slot].pos.x = 0;
        shotData[slot].pos.y = 0;
        shotData[slot].vel.x = 0;
        shotData[slot].vel.y = 0;
        angle = 0;
    }

    shotData[slot].weapType = weapType;
    shotData[slot].owner = ship;
    shotData[slot].target = target;
    shotData[slot].disableOnly = WeaponDisableOnly(weapType);
    shotData[slot].life = weaponStats[weapType].lifetime;
    shotData[slot].subDepth = 0;
    shotData[slot].fade = 0;

    /* a pirate spares the ship it means to board */
    if (shotData[slot].disableOnly == 0 && ship > 0 && ship < kMaxShips &&
        target != -1) {
        if (!IsDisabled(&shipData[target]) &&
            AIShipIsPlunderingShip(&shipData[ship], &shipData[target])) {
            shotData[slot].disableOnly = 1;
        }
    }

    /* a turret hits ships of this skill and more */
    if (ship >= 0 && ship < kMaxShips && !isSub) {
        if (weaponStats[weapType].guidance == kGuidanceTurret
                || weaponStats[weapType].guidance == kGuidancePointDef) {
            if (shipClass[shipData[ship].type].aiSkill > 0) {
                shotData[slot].hitRoll =
                    Rand(shipClass[shipData[ship].type].aiSkill) + 1;
            } else {
                shotData[slot].hitRoll = Rand(100) + 1;
            }
        } else {
            shotData[slot].hitRoll = -1;
        }
    }

    if ((weaponStats[weapType].flags & kWeapCycleFromFirstFrame) != 0)
        shotData[slot].frame = 0;
    else
        shotData[slot].frame = Rand(36);

    shotData[slot].frameTimer = 0;
    shotData[slot].decayCount = 0;
    if (weaponStats[weapType].decay > 0) {
        shotData[slot].decayTimer = 0.0f;
    } else {
        shotData[slot].decayTimer = -1.0f;
    }

    if (ship > 0 && ship < kMaxShips && AIIsShipAttemptingDisable(&shipData[ship]))
        shotData[slot].disableOnly = 1;
    if (ship > 0 && ship < kMaxShips && shipData[ship].parentShip != 0)
        shotData[slot].life *= kAIShotLifeScale;

    if (ship >= 0 && ship < kMaxShips) {
        shotData[slot].curSystem = shipData[ship].curSystem;
    } else {
        shotData[slot].curSystem = shipData[0].curSystem;
    }

    shotData[slot].angle = angle;
    shotData[slot].guidanceState = kShotStateNormal;

    /* the system's interference can throw the seeker off */
    if (weaponStats[weapType].guidance == kGuidanceHoming
            && (weaponStats[weapType].seeker & kWeapSeekConfusedByInterference) != 0) {
        if (gSpeedMult > 0.0) {
            roll = 100.0 / gSpeedMult;
        } else {
            roll = 100;
        }
        if (roll < 1) {
            roll = 1;
        }
        if (Rand(roll) + 1 <= systemData[shipData[0].curSystem].interference) {
            shotData[slot].guidanceState = kShotStateWobble;
        }
    }

    if (weaponStats[weapType].durability > 0) {
        shotData[slot].durabilityLeft = weaponStats[weapType].durability;
    } else {
        shotData[slot].durabilityLeft = 0;
    }

    if (ship >= 0 && ship < kMaxShips && !isSub) {
#if NOVA_VER <= 10004
        if (target != -1)
            ModifyShotStartPosition(&shipData[ship], &shotData[slot].pos, weapType,
                                    &shipData[target].pos);
        else
            ModifyShotStartPosition(&shipData[ship], &shotData[slot].pos, weapType, NULL);
#else
        if (target != -1)
            lane = ModifyShotStartPosition(&shipData[ship], &shotData[slot].pos, weapType,
                                           &shipData[target].pos);
        else
            lane = ModifyShotStartPosition(&shipData[ship], &shotData[slot].pos, weapType, NULL);
#endif
#if NOVA_VER > 10004
        if (weaponStats[weapType].inaccuracy < 0 && lane != -1
                && weaponStats[weapType].exitType >= 0 && weaponStats[weapType].exitType <= kWeapExits - 1) {
            roll = shipClass[shipData[ship].type].weapPos[weaponStats[weapType].exitType][lane].h;
            if (roll < 0)
                side = -1;
            else if (roll > 0)
                side = 1;
        }
#endif
        if (intercept)
            shotData[slot].angle = CalcLeadAngle(&shipData[ship], &shipData[target], weapType,
                                                 &shotData[slot].pos);
    }

    if (weaponStats[shotData[slot].weapType].inaccuracy > 0
            && weaponStats[shotData[slot].weapType].guidance != kGuidanceFreefall) {
        shotData[slot].angle += Rand(weaponStats[shotData[slot].weapType].inaccuracy * 2)
                    - weaponStats[shotData[slot].weapType].inaccuracy;
        if (shotData[slot].angle < 0.0f) {
            shotData[slot].angle += kFullCircleF;
        }
        if (shotData[slot].angle >= kFullCircleF) {
            shotData[slot].angle -= kFullCircleF;
        }
    }


#if NOVA_VER <= 10001
    if ((weaponStats[shotData[slot].weapType].guidance != kGuidanceFreefall
            && weaponStats[shotData[slot].weapType].guidance != kGuidanceRocket) || ship != 0) {
#else
    if ((weaponStats[shotData[slot].weapType].guidance != kGuidanceFreefall
            && weaponStats[shotData[slot].weapType].guidance != kGuidanceRocket) || ship > 0) {
#endif
#if NOVA_VER > 10004
        if (ship >= 0 && ship < kMaxShips && side != 0) {
            float f;
            if (side == 1) {
                f = shipData[ship].heading
                    + abs(weaponStats[shotData[slot].weapType].inaccuracy);
            } else {
                f = shipData[ship].heading
                    - abs(weaponStats[shotData[slot].weapType].inaccuracy);
            }
            while (f < 0.0) {
                f += 360.0;
            }
            while (f >= 360.0) {
                f -= 360.0;
            }
            Accel(f, weaponStats[weapType].speed100, &shotData[slot].vel);
        }
        else
#endif
            Accel(shotData[slot].angle, weaponStats[weapType].speed100, &shotData[slot].vel);
    }

    /* a freefall bomb's inaccuracy comes after its speed */
    if (weaponStats[shotData[slot].weapType].inaccuracy > 0
            && weaponStats[shotData[slot].weapType].guidance == kGuidanceFreefall) {
        shotData[slot].angle += Rand(weaponStats[shotData[slot].weapType].inaccuracy * 2)
                    - weaponStats[shotData[slot].weapType].inaccuracy;
        if (shotData[slot].angle < 0.0f) {
            shotData[slot].angle += kFullCircleF;
        }
        if (shotData[slot].angle >= kFullCircleF) {
            shotData[slot].angle -= kFullCircleF;
        }
    }

    /* firing this weapon destroys the ship */
    if (weaponStats[shotData[slot].weapType].ammoType == kWeapAmmoSelfDestruct &&
#if NOVA_VER <= 10001
        ship != -1 && !isSub) {
#else
        ship >= 0 && ship < kMaxShips && !isSub) {
#endif
        shipData[ship].shield = 0;
        shipData[ship].armor = 0;
        statusRedraw[kRedrawTarg] = 1;
    }

    for (i = 0; i < kJamTypes; i++) {
        if (weaponStats[shotData[slot].weapType].jamVuln[i] > 0)
            shotData[slot].jamRoll[i] = Rand(weaponStats[shotData[slot].weapType].jamVuln[i] + 1);
        else
            shotData[slot].jamRoll[i] = 0;
    }

    if (weaponStats[weapType].guidance == kGuidanceHoming) {
        PutSpriteInLayer(shotData[slot].sprite, guidedShotLayer);
    } else if (weaponStats[weapType].guidance == kGuidancePointDef) {
        PutSpriteInLayer(shotData[slot].sprite, pointDefenseLayer);
    } else if (weaponStats[weapType].guidance == kGuidanceTurret) {
        if (ship >= 0 && ship < kMaxShips) {
            if ((shipClass[shipData[ship].type].flags3 & kShipTurretShotsAbove) != 0)
                PutSpriteInLayer(shotData[slot].sprite, turretedShotLayer);
            else
                PutSpriteInLayer(shotData[slot].sprite, shotLayer);
        } else
            PutSpriteInLayer(shotData[slot].sprite, shotLayer);
    } else {
        PutSpriteInLayer(shotData[slot].sprite, shotLayer);
    }

    if (weaponStats[weapType].guidance == kGuidancePointDef) {
        SWSetSpriteCollideProc(shotData[slot].sprite, PointDefenseCollisionHandler);
    } else {
        SWSetSpriteCollideProc(shotData[slot].sprite, 0);
    }

    SWCloneFramesFromMaster(shotData[slot].sprite,
                 masterShotSprite[weaponStats[shotData[slot].weapType].graphic]);

    return slot;
}

// FUNCTION: EVNOVA 0x00420d30
// MAC: _SpawnShotSubmunitions i386 0x0003f1d5 ppc 0x00046360
void SpawnShotSubmunitions(ShotObj *shot, short target)
{
    short subType;
    short n;
    short slot;

    if (weaponStats[shot->weapType].subType == -1
            || weaponStats[shot->weapType].subCount <= 0)
        return;
    if (weaponStats[shot->weapType].subLimit > 0
            && shot->subDepth >= weaponStats[shot->weapType].subLimit)
        return;
    subType = weaponStats[shot->weapType].subType;

    /* one sound for them all */
    if (weaponStats[subType].sound >= 0 && weaponStats[subType].sound < kWeapTypeTop
            && shotSnd[weaponStats[subType].sound] != 0) {
        if ((weaponStats[subType].flags & kWeapLoopSound) != 0) {
            if (ST_IsSoundPlaying(shotSnd[weaponStats[subType].sound]) == 0)
                PlaySoundDistance(-1, shotSnd[weaponStats[subType].sound], 4,
                                &shot->pos, &shipData[0].pos);
        }
        else {
            PlaySoundDistance(-1, shotSnd[weaponStats[subType].sound], 4,
                            &shot->pos, &shipData[0].pos);
        }
    }

    for (n = 0; n < weaponStats[shot->weapType].subCount; n++) {
        slot = SpawnShot(shot->owner, target, subType, 1);
        if (slot == -1)
            break;

        shotData[slot].pos.x = shot->pos.x;
        shotData[slot].pos.y = shot->pos.y;
        shotData[slot].vel.x = 0;
        shotData[slot].vel.y = 0;
        shotData[slot].subDepth = shot->subDepth + 1;
        shotData[slot].angle = shot->angle;

#if NOVA_VER <= 10000
        if ((weaponStats[shot->weapType].flags2 & kWeapSubsSeekNearest) != 0
                && weaponStats[shot->weapType].guidance != kGuidancePointDef) {
#else
        if (weaponStats[shot->weapType].guidance == kGuidancePointDef) {
            shotData[slot].target = shot->target;
        }
        else if ((weaponStats[shot->weapType].flags2 & kWeapSubsSeekNearest) != 0) {
#endif
            shotData[slot].target = -1;
            shotData[slot].target = FindNearestValidShotTarget(&shotData[slot]);
            if (shotData[slot].target == -1)
                shotData[slot].target = target;
            if (shotData[slot].target != -1) {
                shotData[slot].angle = CalcInterceptAngle(
                    &shot->pos,
                    &shipData[shotData[slot].target].pos);
            }
            else {
                shotData[slot].angle = shot->angle;
            }
        }

        /* subTheta: the angle they spread over, or below 0 the angle between two */
        if (weaponStats[shot->weapType].subTheta > 0) {
            shotData[slot].angle += weaponStats[shot->weapType].subTheta
                   - Rand(weaponStats[shot->weapType].subTheta * 2 + 1);
        }
#if NOVA_VER > 10004
        else if (weaponStats[shot->weapType].subTheta < 0) {
            shotData[slot].angle -= abs(weaponStats[shot->weapType].subTheta)
                          * (weaponStats[shot->weapType].subCount - 1) / 2;
            shotData[slot].angle += abs(weaponStats[shot->weapType].subTheta) * n;
        }
#endif
        if (shotData[slot].angle < 0.0f)
            shotData[slot].angle += kFullCircleF;
        if (shotData[slot].angle >= kFullCircleF)
            shotData[slot].angle -= kFullCircleF;

        if (weaponStats[shotData[slot].weapType].guidance == kGuidanceRocket) {
            shotData[slot].vel = shot->vel;
        }
        else {
            Accel(shotData[slot].angle,
                  weaponStats[shotData[slot].weapType].speed100,
                  &shotData[slot].vel);
        }
    }
}

#define kBigScatterFraction     0.04
#define kSmallScatterFraction   0.16
#define kScatterSpread          0.5
#define kBigScatterSpread       0.25
#define kBigAngleRange          8
#define kBigAngleBase           4
#define kSmallAngleRange        16
#define kSmallAngleBase         8

// FUNCTION: EVNOVA 0x004211d0
// MAC: _CreateExplosion i386 0x0003f698 ppc 0x000468cc
void CreateExplosion(FloatPoint pt, short type, short size, Boolean sound)
{
    FloatPoint pos;
    short i;
    short sz;
    short count;

    if (type < 0 || type >= kBigBoomBase + kMaxExplodTypes
            || (type >= kMaxExplodTypes && type < kBigBoomBase))
        return;
    if (type >= kBigBoomBase) {
        type -= kBigBoomBase;
        sz = size;
        count = sz * kBigScatterFraction;
        for (i = 0; i < count; i++) {
            pos.x = pt.x + Rand(sz * kScatterSpread) - sz * kBigScatterSpread;
            pos.y = pt.y + Rand(sz * kScatterSpread) - sz * kBigScatterSpread;
            SpawnExplod(pos, -1, 1, Rand(kBigAngleRange) + kBigAngleBase);
        }
        count = sz * kSmallScatterFraction;
        for (i = 0; i < count; i++) {
            pos.x = pt.x + Rand(sz) - sz * kScatterSpread;
            pos.y = pt.y + Rand(sz) - sz * kScatterSpread;
            SpawnExplod(pos, -1, 0, Rand(kSmallAngleRange) + kSmallAngleBase);
        }
    }
    SpawnExplod(pt, -1, type, 0);
    if (sound && explodType[type].sound >= 0 && explodType[type].sound < kMaxExplodTypes)
        PlaySoundDistance(-1, explodSnd[explodType[type].sound], 6, &pt, &shipData->pos);
}

/* one picture of an explosion; CreateExplosion makes the whole */
// FUNCTION: EVNOVA 0x00421500
// MAC: _SpawnExplod i386 0x0003f5dc ppc 0x000467e8
void SpawnExplod(FloatPoint pos, short owner, short type, short delay)
{
    short i;

    for (i = 0; i < kMaxExplods; i++) {
        if (explodData[i].timer < 0.0f) {
            explodData[i].type = type;
            explodData[i].timer = 0;
            explodData[i].delay = delay;
            explodData[i].pos.x = pos.x;
            explodData[i].pos.y = pos.y;
            SWCloneFramesFromMaster(explodData[i].sprite,
                         masterExplodSprite[explodType[type].graphic]);
            break;
        }
    }
}

// FUNCTION: EVNOVA 0x004215d0
// MAC: _SpawnSmoke i386 0x0003f927 ppc 0x00046ba4
void SpawnSmoke(FloatPoint pos, short type, short sprite)
{
    short i;

    if (settings.noSmokeTrails != 0)
        return;
    for (i = 0; i < kMaxSmoke; i++) {
        if (smokeData[i].timer < 0.0f) {
#if NOVA_VER <= 10004
            if (masterSmokeSprite[type] != 0) { /* BUG: the sprite set is ignored */
#else
            if (masterSmokeSprite[sprite] != 0) {
#endif
                smokeData[i].type = type;
                smokeData[i].timer = 0;
                smokeData[i].angle = 0;
                smokeData[i].pos.x = pos.x;
                smokeData[i].pos.y = pos.y;
#if NOVA_VER <= 10004
                SWCloneFramesFromMaster(smokeData[i].sprite, masterSmokeSprite[type]);
#else
                SWCloneFramesFromMaster(smokeData[i].sprite, masterSmokeSprite[sprite]);
                SWLockSprite(smokeData[i].sprite);
#endif
                break;
            }
        }
    }
}

/* all those of the system, around the player */
// FUNCTION: EVNOVA 0x004216b0
// MAC: _CreateAsteroids i386 0x0003fa05 ppc 0x00046ca8
void CreateAsteroids(void)
{
    short i;
    short w;
    short h;

    if (systemData[shipData[0].curSystem].asteroidCount > 0) {
        for (i = 0; i < systemData[shipData[0].curSystem].asteroidCount; i++)
            SpawnAsteroid(0);
        w = screenCenter.h + 128;
        h = screenCenter.v + 128;
        for (i = 0; i < kMaxAsteroids; i++) {
            asteroidData[i].pos.x = shipData[0].pos.x + Rand(w) - w * 0.5;
            asteroidData[i].pos.y = shipData[0].pos.y + Rand(h) - h * 0.5;
            asteroidData[i].vel.x = (Rand(400) - 200) * 0.01;
            asteroidData[i].vel.y = (Rand(400) - 200) * 0.01;
        }
    } else {
        killAsteroids = 1;
    }
}

#ifdef CEFIX /* F01.01 */
#define kNotLicensed 1
#else
#define kNotLicensed 0
#endif

/* a good license code has an odd number of bits set */
#define CHECK_LICENSE_PARITY(hacked) \
    do { \
        LICENSE_OK ok = 0; \
        CODE_PARITY(ok, shipData[kLicenseCodeShip].licenseCode); \
        hacked = (shipData[kLicenseCopiesShip].licenseCopies != kNotLicensed && !ok) \
            ? LICENSE_YES : LICENSE_NO; \
    } while (0)

// FUNCTION: EVNOVA 0x00421830
// MAC: _SpawnAsteroid i386 0x0003a233 ppc 0x000406a0
void SpawnAsteroid(Boolean fromEdge)
{
    float radius;
    short i;
    short w; /* the most asteroids, then the width */
    short h;
    short active;

    if (systemData[shipData[0].curSystem].asteroidCount <= 0
        || systemData[shipData[0].curSystem].astTypes == 0)
        return;

    w = systemData[shipData[0].curSystem].asteroidCount;
    active = 0;
    for (i = 0; i < kMaxAsteroids; i++)
        if (asteroidData[i].active != 0)
            active++;

    if (active >= w)
        return;

#if NOVA_VER <= 10001
    CHECK_LICENSE_PARITY(gameIsHacked);
#else
    CHECK_LICENSE_PARITY(shipClass[gameIsHackedIndex].hacked);
#endif

    for (i = 0; i < kMaxAsteroids; i++) {
        if (asteroidData[i].active == 0) {
            asteroidData[i].active = 1;

            w = screenCenter.h + 128;
#ifdef CEFIX /* F26.01 */
            h = screenCenter.v;
#else
            h = screenCenter.v + 128;
#endif

            if (fromEdge != 0) {
#ifdef CEFIX /* F26.02-03 */
                radius = h;
#else
                if (w > h)
                    radius = w * 0.7;
                else
                    radius = h * 0.7;
#endif
                if (radius < 2.0f)
                    radius = 2.0f;

                if (Rand(2) == 0) {
                    asteroidData[i].pos.x = shipData[0].pos.x + radius + Rand(radius / 2.0f);
                    asteroidData[i].vel.x = Rand(200) * -0.01;
                } else {
                    asteroidData[i].pos.x = shipData[0].pos.x - radius - Rand(radius / 2.0f);
                    asteroidData[i].vel.x = Rand(200) * 0.01;
                }
                if (Rand(2) == 0) {
                    asteroidData[i].pos.y = shipData[0].pos.y + radius + Rand(radius / 2.0f);
                    asteroidData[i].vel.y = Rand(200) * -0.01;
                } else {
                    asteroidData[i].pos.y = shipData[0].pos.y - radius - Rand(radius / 2.0f);
                    asteroidData[i].vel.y = Rand(200) * 0.01;
                }
            } else {
                asteroidData[i].pos.x = shipData[0].pos.x + Rand(w) - w * 0.5;
                asteroidData[i].pos.y = shipData[0].pos.y + Rand(h) - h * 0.5;
                asteroidData[i].vel.x = (Rand(400) - 200) * 0.01;
                asteroidData[i].vel.y = (Rand(400) - 200) * 0.01;
            }

            do {
                asteroidData[i].type = Rand(kMaxRoidTypes);
            } while (!(systemData[shipData[0].curSystem].astTypes & (1 << asteroidData[i].type)));

            asteroidData[i].frame = Rand(masterAsteroidSprite[asteroidData[i].type]->numFrames);
            asteroidData[i].frameRate = asteroidType[asteroidData[i].type].frameRate * (Rand(41) + 80) * 0.01;
            if (Rand(2) == 0)
                asteroidData[i].frameRate *= -1.0;
            asteroidData[i].strength = asteroidType[asteroidData[i].type].strength;
            break;
        }
    }
}

/* a piece of one that was destroyed */
// FUNCTION: EVNOVA 0x00421e60
// MAC: _SpawnSubAsteroid i386 0x0003fbc7 ppc 0x00046ef4
void SpawnSubAsteroid(FloatPoint *pos, short type)
{
    short i;

    for (i = 0; i < kMaxAsteroids; i++) {
        if (asteroidData[i].active == 0) {
            asteroidData[i].active = 1;
            asteroidData[i].type = type;
            asteroidData[i].pos.x = pos->x;
            asteroidData[i].pos.y = pos->y;
            asteroidData[i].vel.x = (Rand(200) - 100) * 0.01;
            asteroidData[i].vel.y = (Rand(200) - 100) * 0.01;
            asteroidData[i].frame = Rand(masterAsteroidSprite[type]->numFrames);
            asteroidData[i].frameRate = asteroidType[type].frameRate * (Rand(41) + 80) * 0.01;
            if (Rand(2) == 0)
                asteroidData[i].frameRate *= -1.0;
            asteroidData[i].strength = asteroidType[type].strength;
            break;
        }
    }
}

// FUNCTION: EVNOVA 0x00421fd0
// MAC: _SpawnStellarDefenseShip i386 0x0003d2c9 ppc 0x00043e50
short SpawnStellarDefenseShip(short stellar)
{
    short ship;

    ship = -1;
    if (stellarData[stellar].defenseDude != -1) {
        ship = SpecificDudeSpawn(stellarData[stellar].defenseDude,
                                 stellarData[stellar].system, 2, 0);
        if (ship == -1)
            ship = SpecificDudeSpawn(stellarData[stellar].defenseDude,
                                     stellarData[stellar].system, 2, 1);
        if (ship != -1) {
            shipData[ship].defenseStellar = stellar;
            shipData[ship].boarded = 1;
            shipData[ship].cloakDir = 0;
            shipData[ship].cloak = 0;
            shipData[ship].aiTimer = 0;
            shipData[ship].aiType = kAITypeWarship;
            shipData[ship].specialMission = -1;
            shipData[ship].parentShip = -1;
            shipData[ship].govt = stellarData[stellar].govt;
            shipData[ship].pos.x = stellarData[stellar].pos.h;
            shipData[ship].pos.y = stellarData[stellar].pos.v;
            shipData[ship].heading = Rand(kFullCircle);
            shipData[ship].vel.x = shipData[ship].vel.y = 0;
            shipData[ship].inertialessSpeed = 0;
            Accel(shipData[ship].heading, ShipMaxSpeed(&shipData[ship]),
                  &shipData[ship].vel);
            AIMakeShipAttackPlayer(&shipData[ship]);
#if NOVA_VER > 10000
            stellarData[stellar].defenseActive = 1;
#endif
        }
    }
    return ship;
}

/* the shots under way are enough to destroy it */
// FUNCTION: EVNOVA 0x004221d0
// MAC: _SufficentTargetedDamage i386 0x0003fd22 ppc 0x000470f8
Boolean SufficentTargetedDamage(ShipObj *ship)
{
    if (ship->incomingDamage >= (ship->shield + ship->armor) * 1.05)
        return 1;
    return 0;
}

/* sets incomingDamage */
// FUNCTION: EVNOVA 0x00422210
// MAC: _CalculateTargetedDamage i386 0x0003a153 ppc 0x00040554
void CalculateTargetedDamage(void)
{
    short i;
    short j;

    for (i = 0; i < kMaxShips; i++) {
        if (shipData[i].active) {
            shipData[i].incomingDamage = 0;
            for (j = 0; j < kMaxShots; j++) {
                if (shotData[j].life > 0.0f && shotData[j].target == i
                    && shotData[j].guidanceState == kShotStateNormal)
                    shipData[i].incomingDamage +=
                        (weaponStats[shotData[j].weapType].damage[kMassDamage]
                         + weaponStats[shotData[j].weapType].damage[kEnergyDamage]) * 0.5;
            }
        }
    }
}

#define kNudgeBase        50
#define kNudgeSpread      50

// FUNCTION: EVNOVA 0x00422340
// MAC: _MakeEscortsHyperWithParent i386 0x0003fd54 ppc 0x0004714c
void MakeEscortsHyperWithParent(ShipObj *ship)
{
    short i;

    for (i = 1; i < kMaxShips; i++) {
        if (shipData[i].active != 0 && shipData[i].parentShip == ship->index &&
            shipData[i].defenseStellar == -1) {
            shipData[i].jumpTimer = shipData[shipData[i].parentShip].jumpTimer;
            shipData[i].jumpTick = shipData[shipData[i].parentShip].jumpTick;
            shipData[i].targetShip = -2;
            AIMakeShipJumpWithParent(&shipData[i]);
        }
    }
}

#if NOVA_VER > 10010
/* unused */
// MAC: _MakeEscortsCancelJump i386 0x0003fdeb ppc 0x00047218
void MakeEscortsCancelJump(ShipObj *ship)
{
    short i;

    for (i = 1; i < kMaxShips; i++) {
        if (shipData[i].active != 0 && shipData[i].parentShip == ship->index &&
            shipData[i].defenseStellar == -1) {
            shipData[i].jumpTimer = 0;
            shipData[i].targetShip = -2;
            AIMakeEscortFlyInForm(&shipData[i]);
        }
    }
}
#endif

/* fromSpob: the stellar where it was hired; -1: beside the player */
// FUNCTION: EVNOVA 0x00422400
// MAC: _SpawnEscort i386 0x0003fe5b ppc 0x000472bc
short SpawnEscort(short shipType, short fromSpob)
{
    short slot;
    short k;
    short j;

    slot = GenericRandomShipSpawn(shipData->curSystem, kSpawnReserve);
    if (slot != -1 && shipType > -1) {
        shipData[slot].type = shipType;
        shipData[slot].aiType = kAITypeEscort;
        shipData[slot].parentShip = 0;
        shipData[slot].govt = -1;
        shipData[slot].aggression = 2;
        shipData[slot].shield = shipClass[shipData[slot].type].shield;
        shipData[slot].armor = shipClass[shipData[slot].type].armor;
        shipData[slot].dude = -1;
        shipData[slot].hailed = 0;
        shipData[slot].hasAfterburner = AIHasAfterburner(&shipData[slot]);
        shipData[slot].canScoop = ShipCanScoop(&shipData[slot]);
        shipData[slot].hired = 1;
        shipData[slot].specialMission = -1;
        shipData[slot].auxMission = -1;
        shipData[slot].upgradeOnLanding = 0;
        shipData[slot].sellOnLanding = 0;
#if NOVA_VER > 10000
        shipData[slot].fuelRegenState = -1;
#endif
        shipData[slot].escortOrder = -1;
        for (j = 0; j < kJamTypes; j++)
            shipData[slot].jamming[j] = -1;

        if (fromSpob != -1) {
            shipData[slot].pos.x = stellarData[fromSpob].pos.h;
            shipData[slot].pos.y = stellarData[fromSpob].pos.v;
        } else {
            shipData[slot].pos.x = shipData->pos.x;
            shipData[slot].pos.y = shipData->pos.y;
            shipData[slot].heading = shipData->heading;
            Accel(Rand(kFullCircle), Rand(kNudgeSpread) + kNudgeBase, &shipData[slot].pos);
        }

        for (k = 0; k < kMaxWeapTypes; k++) {
            shipData[slot].weap[k].count = shipClass[shipType].weapCount[k];
            shipData[slot].weap[k].ammo = shipClass[shipType].weapAmmo[k];
        }

        AISetup(&shipData[slot]);
        AIMakeEscortFlyInForm(&shipData[slot]);
        return slot;
    }
    return -1;
}

/* those to be sold or upgraded, then a day's pay */
// FUNCTION: EVNOVA 0x004229d0
// MAC: _DoEscortLand i386 0x0004031f ppc 0x00047904
void DoEscortLand(void)
{
    short i;
    short j;
    short numSold;
    short numUpgraded;
    int32_t saleValue;
    int32_t upgradeCost;
    short days;
    Boolean onMission; /* written only */

    days = 0;
    numUpgraded = 0;
    numSold = 0;
    saleValue = 0;
    upgradeCost = 0;

    if (SpobHasShipyard(&stellarData[shipData[0].targetStellar])) {
        for (i = 1; i < kMaxShips; i++) {
            if (shipData[i].active
                && shipData[i].parentShip == 0
                && !IsDisabled(&shipData[i])
                && shipData[i].aiType == kAITypeEscort
                && shipData[i].sellOnLanding
                && shipData[i].specialMission == -1) {
                shipData[0].credits += shipClass[shipData[i].type].tradeIn;
                saleValue += shipClass[shipData[i].type].tradeIn;
                shipData[i].active = 0;
                shipData[i].parentShip = -1;
                statusRedraw[kRedrawCargo] = 1;
                numSold++;
            }
        }

        for (i = 1; i < kMaxShips; i++) {
            if (shipData[i].active
                && shipData[i].parentShip == 0
                && shipData[i].aiType == kAITypeEscort
                && shipData[i].upgradeOnLanding) {
                if (shipClass[shipData[i].type].upgradeTo != -1
                    && shipData[i].specialMission == -1
                    && shipData[0].credits >= shipClass[shipData[i].type].escUpgradeCost) {
                    numUpgraded++;
                    upgradeCost += shipClass[shipData[i].type].escUpgradeCost;
                    shipData[0].credits -= shipClass[shipData[i].type].escUpgradeCost;
                    statusRedraw[kRedrawCargo] = 1;
                    shipData[i].type = shipClass[shipData[i].type].upgradeTo;
                    for (j = 0; j < kMaxWeapTypes; j++) {
                        shipData[i].weap[j].count = 0;
                        shipData[i].weap[j].ammo = 0;
                    }
                    shipData[i].upgradeOnLanding = 0;
                }
            }
            /* BUG: outside the test above: every ship is restored when the player lands at a shipyard */
            shipData[i].shield = shipClass[shipData[i].type].shield;
            shipData[i].armor = shipClass[shipData[i].type].armor;
            for (j = 0; j < kMaxWeapTypes; j++)
                shipData[i].weap[j].ammo = shipClass[shipData[i].type].weapAmmo[j];
            onMission = 0;
            if (shipData[i].specialMission != -1
                && currentMissionObjectives[shipData[i].specialMission].active != 0
                && currentMissions[shipData[i].specialMission].specialShipBehavior
                    == kShipBehavProtectPlayer)
                onMission = 1;
        }

        if (numSold > 0 || numUpgraded > 0) {
            strcpy(textShowString, "");
            if (numSold > 0) {
                StrcatOrdinalNumber(numSold, textShowString, 1);
                strcat(textShowString, " ");
                if (numSold == 1)
                    StrcatIndCString(textShowString, kGameStrList, kStrEscortWas);
                else
                    StrcatIndCString(textShowString, kGameStrList, kStrEscortsWere);
                strcat(textShowString, " ");
                StrcatIndCString(textShowString, kGameStrList, kStrSoldForProfit);
                strcat(textShowString, " ");
                StrcatCommaNumber(saleValue, textShowString);
                strcat(textShowString, " ");
                if (saleValue > 1)
                    strcat(textShowString, creditsCString);
                else
                    strcat(textShowString, creditCString);
                strcat(textShowString, ".");
                if (numUpgraded > 0)
                    strcat(textShowString, "\r\r");
            }
            if (numUpgraded > 0) {
                StrcatOrdinalNumber(numUpgraded, textShowString, 1);
                strcat(textShowString, " ");
                if (numUpgraded == 1)
                    StrcatIndCString(textShowString, kGameStrList, kStrEscortWas);
                else
                    StrcatIndCString(textShowString, kGameStrList, kStrEscortsWere);
                strcat(textShowString, " ");
                StrcatIndCString(textShowString, kGameStrList, kStrUpgradedAtCost);
                strcat(textShowString, " ");
                StrcatCommaNumber(upgradeCost, textShowString);
                strcat(textShowString, " ");
                if (upgradeCost > 1)
                    strcat(textShowString, creditsCString);
                else
                    strcat(textShowString, creditCString);
                strcat(textShowString, ".");
            }
            ShowTextDialog(0, 0, 0);
            days = (numSold + numUpgraded) / 2;
            if (days > 0) {
                crashlog_print_mdy(&gameTime);
                crashlog_print(": incrementing date ");
                crashlog_print_num(days);
                crashlog_print(" days for upgrade/sale of ");
                crashlog_print_num(numSold + numUpgraded);
                crashlog_print(" escorts\n");
                for (i = 0; i < days; i++)
                    IncrementGameTime();
            }
        }
    }
    DoEscortPayment(1);
}

/* who is unpaid leaves */
// FUNCTION: EVNOVA 0x004232d0
// MAC: _DoEscortPayment i386 0x00040111 ppc 0x00047658
void DoEscortPayment(short days)
{
    short i;
    short day;
    short checked;
    short numDismissed;
    int32_t cost;
    Boolean skip;

    checked = 0;
    numDismissed = 0;
    for (day = 0; day < days; day++) {
        for (i = 1; i < kMaxShips; i++) {
            if (shipData[i].active == 0)
                continue;
            if (shipData[i].parentShip != 0)
                continue;
            if (shipData[i].aiType != kAITypeEscort)
                continue;
            if (IsDisabled(&shipData[i]))
                continue;

            skip = 0;
            if (shipData[i].specialMission != -1) {
                if (currentMissionObjectives[shipData[i].specialMission].active != 0) {
                    if (currentMissions[shipData[i].specialMission].specialShipBehavior
                            == kShipBehavProtectPlayer) {
                        skip = 1;
                    }
                }
            }
            if (!skip && shipData[i].hired) {
                cost = 0.01 * shipClass[shipData[i].type].cost;
                if (shipData[0].credits >= cost) {
                    shipData[0].credits -= cost;
                    statusRedraw[kRedrawCargo] = 1;
                } else {
                    numDismissed++;
                    if (shipData[i].aiType == kAITypeEscort && shipData[i].specialMission == -1
                            && shipClass[shipData[i].type].inherentAI <= kAITypeBraveTrader) {
                        DestroyPartialFleetCargo(i);
                    }
                    statusRedraw[kRedrawCargo] = 1;
                    shipData[i].active = 0;
                    shipData[i].parentShip = -1;
                    shipData[i].aiType = kAITypeWimpyTrader;
                }
            }
            checked++;
        }
    }

    if (numDismissed > 0) {
        if (hyperGamma >= 0.0) {
            hyperGamma = -1.0f;
#if !TARGET_OS_MAC
            FadeGammaTo(100, 0);
#elif NOVA_VER <= 10010 && TARGET_API_MAC_CARBON
            SetGamma(gScreenRef, &gOrigGamma);
#elif NOVA_VER <= 10010
            GammaFadeTo(kMainScreen, 100, 0);
#endif
        }
        strcpy(textShowString, "");
        if (numDismissed == 1) {
            StrcatIndCString(textShowString, kGameStrList, kStrEscortDefected);
        } else {
            StrcatIndCString(textShowString, kGameStrList, kStrEscortsDefected);
        }
        statusRedraw[kRedrawCargo] = 1;
        ShowTextDialog(0, 0, 0);
        RefreshBehindDialog();
        DrawStatus();
    }
}

/* one day of dominated stellars: tribute */
// FUNCTION: EVNOVA 0x00423540
// MAC: _DoStellarTimePassage i386 0x00040867 ppc 0x00047ee8
void DoStellarTimePassage(void)
{
    short i;

    for (i = 0; i < kMaxStellars; i++) {
        if (stellarData[i].loaded != 0 && stellarData[i].dominated != 0) {
            if ((stellarData[shipData[0].targetStellar].flags2 & kSpobAlwaysDominated) == 0) /* BUG: stellar i is meant */
                stellarData[i].daysDominated++;
            shipData[0].credits += stellarData[i].tribute;
            statusRedraw[kRedrawCargo] = 1;
        }
    }
}

/* linkSyst of a person or a fleet from here on: the systems of these governments */
#define kLinkIndependent 9999   /* of a person: kLinkGovt + govt -1 */
#define kLinkGovt       10000
#define kLinkAllies     15000
#define kLinkNotGovt    20000
#define kLinkEnemies    25000
#define kLinkTop        30000

// FUNCTION: EVNOVA 0x004235c0
// MAC: _SpawnPerson i386 0x000408d5 ppc 0x00047f84
short SpawnPerson(short sys, Boolean noDisabled, short person)
{
    short i;
    short slot;
    short pick;
    short n;
    short j;
    Boolean eligible[kMaxPersons];

    n = 0;
#if NOVA_VER <= 10002
    if (person >= 0 && person < kMaxPersons) {
        for (i = 0; i < kPersCaptainHector; i++)
#else
    eligible[kMaxPersons - 1] = 0;
    if (person >= 0 && person < kPersCaptainHector) {
        for (i = 0; i < kPersCaptainHector; i++)
#endif
            eligible[i] = 0;
        eligible[person] = 1;
        n = 1;
    } else {
        for (i = 0; i < kPersCaptainHector; i++) {
            eligible[i] = 0;
            if (personData[i].loaded != 0 && personData[i].aiType >= 1
                && personData[i].canAppear != 0 && personData[i].prepared != 0) {
                if (personData[i].linkSyst == -1)
                    eligible[i] = 1;
                if (personData[i].linkSyst == sys)
                    eligible[i] = 1;
                if (personData[i].linkSyst >= kFirstResourceID && personData[i].linkSyst < kLinkGovt
                    && personData[i].linkSyst - kFirstResourceID == sys)
                    eligible[i] = 1;
                if (personData[i].linkSyst >= kLinkIndependent && personData[i].linkSyst < kLinkAllies
                    && personData[i].linkSyst - kLinkGovt == systemData[sys].govt)
                    eligible[i] = 1;
                if (personData[i].linkSyst >= kLinkAllies && personData[i].linkSyst < kLinkNotGovt
                    && systemData[sys].govt >= 0
                    && GovtAllies(personData[i].linkSyst - kLinkAllies, systemData[sys].govt))
                    eligible[i] = 1;
                if (personData[i].linkSyst >= kLinkNotGovt && personData[i].linkSyst < kLinkEnemies
                    && systemData[sys].govt >= 0
                    && personData[i].linkSyst - kLinkNotGovt != systemData[sys].govt)
                    eligible[i] = 1;
                if (personData[i].linkSyst >= kLinkEnemies && personData[i].linkSyst < kLinkTop
                    && systemData[sys].govt >= 0
                    && GovtEnemies(personData[i].linkSyst - kLinkEnemies, systemData[sys].govt))
                    eligible[i] = 1;
                if (personData[i].govt >= 0
                    && (govtData[personData[i].govt].flags & kGovtAlwaysDisabled) != 0
                    && noDisabled != 0)
                    eligible[i] = 0;
                if (eligible[i] != 0) {
                    if (!EvalMissionBitTestString(personData[i].activeOn))
                        eligible[i] = 0;
                }
            }
            if (eligible[i] != 0)
                n++;
        }
    }
    for (i = 1; i < kMaxShips; i++) {
        if (shipData[i].active != 0 && shipData[i].specialMission == -1
            && (shipData[i].persType >= 0 && shipData[i].persType < kMaxPersons)) {
            for (j = 0; j < kMaxPersons; j++) {
                if (eligible[j] != 0
                    && personData[j].name[0] ==
                       personData[shipData[i].persType].name[0]
                    && personData[j].sameNameIndex ==
                       personData[shipData[i].persType].sameNameIndex) {
                    eligible[j] = 0;
                    n--;
                }
            }
        }
    }
    if (n > 0) {
        if (person != -1) {
            pick = person;
            eligible[pick] = 1;
            personData[pick].loaded = 1;
        } else {
            pick = Rand(kPersBountyHunter);
        }
        if (eligible[pick] != 0) {
            slot = GenericRandomShipSpawn(sys, kSpawnReserve);
            if (slot != -1) {
                shipData[slot].persType = pick;
                shipData[slot].type = personData[pick].shipType;
                shipData[slot].dude = -1;
                shipData[slot].govt = personData[pick].govt;
                shipData[slot].aiType = personData[pick].aiType;
                shipData[slot].aggression = personData[pick].aggression;
                shipData[slot].hailed = 0;
                shipData[slot].hasAfterburner = AIHasAfterburner(&shipData[slot]);
                shipData[slot].canScoop = ShipCanScoop(&shipData[slot]);
                shipData[slot].escortOrder = -1;
                if ((personData[pick].flags & kPersEscapePod) != 0)
                    shipData[slot].hasAfterburner = 1;
                if (shipData[slot].aggression < 1)
                    shipData[slot].aggression = 1;
                if (shipData[slot].aggression >= 3)
                    shipData[slot].aggression = 4;
                for (j = 0; j < kMaxWeapTypes; j++) {
                    shipData[slot].weap[j].count =
                        shipClass[shipData[slot].type].weapCount[j];
                    shipData[slot].weap[j].ammo =
                        shipClass[shipData[slot].type].weapAmmo[j];
                    shipData[slot].weap[j].count += personData[pick].weapCount[j];
                    shipData[slot].weap[j].ammo += personData[pick].weapAmmo[j];
                }
                shipData[slot].shield = shipClass[shipData[slot].type].shield;
                shipData[slot].armor = shipClass[shipData[slot].type].armor;
                if ((personData[pick].flags2 & kPersStartsNoFuel) != 0)
                    shipData[slot].fuel = 0;
                else
                    shipData[slot].fuel = shipClass[shipData[slot].type].fuel;
                if (personData[pick].shieldMod > 0) {
                    shipData[slot].shield *= personData[pick].shieldMod;
                    shipData[slot].armor *= personData[pick].shieldMod;
                }
                if (shipData[slot].govt != -1
                    && (govtData[shipData[slot].govt].flags & kGovtAlwaysDisabled) != 0) {
                    shipData[slot].shield = 0;
                    if ((shipClass[shipData[slot].type].flags & kShipArmorDisableTenth) != 0)
                        shipData[slot].armor =
                            shipClass[shipData[slot].type].armor * kTenthArmor - 1.0;
                    else
                        shipData[slot].armor =
                            shipClass[shipData[slot].type].armor * kDisableArmor - 1.0;
                    shipData[slot].vel.x = shipData[slot].vel.y = 0;
                    shipData[slot].inertialessSpeed = 0;
                }
                AISetup(&shipData[slot]);
                if (personData[shipData[slot].persType].linkMission != -1)
                    RandomizeOneMission(personData[shipData[slot].persType].linkMission);
                if (personData[pick].govt >= 0
                    && (govtData[personData[pick].govt].flags & kGovtAlwaysDisabled) != 0) {
                    shipData[slot].heading = Rand(kFullCircle);
                    /* BUG: vel.x is cleared twice and vel.y keeps whatever the slot held */
                    shipData[slot].vel.x = 0;
                    shipData[slot].vel.x = 0;
                    shipData[slot].inertialessSpeed = 0;
                    shipData[slot].engineGlow = 0;
                    if ((shipClass[shipData[slot].type].shanFlags & kShanFoldingParts) != 0)
                        shipData[slot].foldSet =
                            shipClass[shipData[slot].type].baseSets - 1;
                }
                return slot;
            }
        }
    }
    return -1;
}

/* the player takes ship for his own and his old one follows as an escort; asEscort is always 0 */
// FUNCTION: EVNOVA 0x00423fa0
// MAC: _DoShipCapture i386 0x00041120 ppc 0x0004889c
void DoShipCapture(ShipObj *ship, Boolean asEscort)
{
    unsigned char buf[256];
    short w;
    short m;
    short i;
    short slot;

    w = 0;
    slot = GenericRandomShipSpawn(shipData[0].curSystem, 1);
    if (slot != -1) {
        if (ship->persType != -1)
            personData[ship->persType].loaded = 0;
        shipData[slot].type = shipData[0].type;
        shipData[slot].dude = -1;
        shipData[slot].persType = -1;
        shipData[slot].pos = shipData[0].pos;
        shipData[slot].vel = shipData[0].vel;
        shipData[slot].heading = shipData[0].heading;
        shipData[slot].desiredHeading = shipData[slot].heading;
        shipData[slot].targetStellar = -1;
        shipData[slot].targetShip = -1;
        shipData[slot].selectedWeapon = -1;
        shipData[slot].curSystem = shipData[0].curSystem;
        shipData[slot].govt = -1;
        shipData[slot].hired = 0;
        shipData[slot].hailed = 0;
        shipData[slot].hasAfterburner = AIHasAfterburner(&shipData[slot]);
        shipData[slot].canScoop = ShipCanScoop(&shipData[slot]);
        shipData[slot].auxMission = -1;
        shipData[slot].escortOrder = -1;
        shipData[slot].index = slot;
        shipData[slot].voiceClass = Rand(2);
        if (shipClass[shipData[slot].type].inherentGovtB != -1
                && govtData[shipClass[shipData[slot].type].inherentGovtB].voiceClass != -1)
            shipData[slot].voiceClass =
                govtData[shipClass[shipData[slot].type].inherentGovtB].voiceClass;
        for (i = 0; i <= kLastCommodity; i++)
            shipData[slot].cargo[i] = shipData[0].cargo[i];
        for (i = 1; i < kMaxShips; i++) {
            if (shipData[i].active != 0 && i != ship->index && i != slot
                    && ship->index == shipData[i].parentShip) {
                shipData[i].targetShip = shipData[i].targetStellar = -1;
                shipData[i].grudge = 0;
                shipData[i].parentShip = -1;
                shipData[i].aiType = shipClass[shipData[i].type].inherentAI;
            }
        }
        shipData[slot].specialMission = -1;
        if (asEscort) {
            shipData[slot].shield = 0;
            shipData[slot].armor = 1.0f;
            shipData[slot].boarded = 1;
            shipData[slot].formerEscort = kFormerNone;
            shipData[slot].hired = 0;
            shipData[slot].hailed = 0;
            shipData[slot].parentShip = 0;
            shipData[slot].aiType = kAITypeEscort;
            DestroyPartialFleetCargo(slot);
            shipData[slot].parentShip = -1;
            shipData[slot].aiType = -1;
        } else {
            shipData[slot].deathTimer = 0;
            shipData[slot].parentShip = 0;
            shipData[slot].aiType = kAITypeEscort;
            shipData[slot].defenseStellar = -1;
            shipData[slot].grudge = 0;
            shipData[slot].fuel = ShipFuelCapacity(&shipData[slot]);
            if (IsDisabled(&shipData[slot])) {
                if ((shipClass[shipData[slot].type].flags & kShipArmorDisableTenth) != 0)
                    shipData[slot].armor =
                        ShipArmorCapacity(&shipData[slot]) * kTenthArmorFraction + kArmorPoint;
                else
                    shipData[slot].armor =
                        ShipArmorCapacity(&shipData[slot]) * kDisableArmorFraction + kArmorPoint;
            }
            prevParent[slot] = 0;
            AISetup(&shipData[slot]);
            AIMakeEscortFlyInForm(&shipData[slot]);
        }
        statusRedraw[kRedrawCargo] = 1;
        statusRedraw[kRedrawTarg] = 1;
        statusRedraw[kRedrawWeap] = 1;
        GiveClassWeapons(shipData[slot], i);
        crashlog_mission_bit_set("retiring", (char *)shipClass[shipData[0].type].name, 1,
                                 shipData[0].type + kFirstResourceID,
                                 shipClass[shipData[0].type].onRetire);
        EvalMissionBitSetString(shipClass[shipData[0].type].onRetire);
        crashlog_mission_bit_set("capturing", (char *)shipClass[ship->type].name, 1,
                                 ship->type + kFirstResourceID, shipClass[ship->type].onCapture);
        EvalMissionBitSetString(shipClass[ship->type].onCapture);
        shipData[0].type = ship->type;
        shipData[0].pos = ship->pos;
        shipData[0].vel = ship->vel;
        shipData[0].heading = ship->heading;
        shipData[0].desiredHeading = shipData[0].heading;
        shipData[0].targetStellar = -1;
        shipData[0].targetShip = -1;
        shipData[0].selectedWeapon = -1;
        GetShipPaintColor(ship, &playerPaint.red, &playerPaint.green,
                     &playerPaint.blue);
        for (i = 0; i <= kLastCommodity; i++)
            shipData[0].cargo[i] = ship->cargo[i];
#if NOVA_VER <= 10002
        shipData[0].fuel = Rand(ShipFuelCapacity(shipData));
#else
        if (ShipFuelCapacity(shipData) > 0)
            shipData[0].fuel = Rand(ShipFuelCapacity(shipData));
        else
            shipData[0].fuel = 0;
#endif
        shipData[0].aiType = -1;
        shipData[0].parentShip = -1;
        shipData[0].govt = -1;
        shipData[0].shield = 0;
        if ((shipClass[shipData[0].type].flags & kShipArmorDisableTenth) != 0)
            shipData[0].armor = shipClass[shipData[0].type].armor * kTenthArmor + 2.0;
        else
            shipData[0].armor = shipClass[shipData[0].type].armor * 0.3333 + 2.0;
        for (w = 0; w < kMaxWeapTypes; w++) {
            Boolean keep;

            keep = 0;
            for (i = 0; i < kMaxOutfits; i++) {
                for (m = 0; m < kOutfMods; m++) {
                    if (outfitSystem[i].modType[m] == kOutfModWeapon && w == outfitSystem[i].modVal[m]
                            && outfitSystem[i].persistent != 0) {
                        keep = 1;
                        break;
                    }
                }
            }
            if (!keep) {
                shipData[0].weap[w].count = 0;
                shipData[0].weap[w].ammo = 0;
            }
        }
        for (w = 0; w < kMaxWeapTypes; w++) {
            if (ship->weap[w].count > 0 && shipData[0].weap[w].count <= 0)
                shipData[0].weap[w].count = ship->weap[w].count;
            if (ship->weap[w].ammo > 0 && shipData[0].weap[w].ammo <= 0) {
#if NOVA_VER <= 10004
                shipData[0].weap[w].ammo = ship->weap[w].ammo;
#else
                if (weaponStats[w].guidance == kGuidanceBay) {
                    shipData[0].weap[w].ammo = ship->weap[w].ammo;
                } else if (weaponStats[w].ammoType >= 0 && weaponStats[w].ammoType < kMaxWeapTypes) {
                    shipData[0].weap[weaponStats[w].ammoType].ammo = ship->weap[w].ammo;
                }
#endif
            }
        }
        for (w = 0; w < kMaxOutfits; w++) {
            if (outfitSystem[w].persistent == 0)
                shipSystems[w] = 0;
        }
        ShipStatsToSystemInfo();
        for (i = 0; i < kDefaultOutfitSlots; i++) {
            if (shipClass[shipData[0].type].defOutfCount[i] > 0)
                shipSystems[shipClass[shipData[0].type].defOutfID[i]] +=
                    shipClass[shipData[0].type].defOutfCount[i];
        }
        SystemInfoToShipStats();
        ship->active = 0;
        GetIndString(buf, kGameStrList, kStrOldShipRetained);
        DisplayComm((char *)buf, kCommFramesLong, 0, kCommTextSize, &rgbWhite, 0, 0);
    } else {
        GetIndString(buf, kGameStrList, kStrOldShipNotRetained);
        DisplayComm((char *)buf, kCommFramesLong, 0, kCommTextSize, &rgbWhite, 0, 0);
    }
}

/* one day of the disasters */
// FUNCTION: EVNOVA 0x00424f90
// MAC: _DisasterHandler i386 0x00041ab9 ppc 0x00049324
void DisasterHandler(void)
{
    short i;
    short target;

    for (i = 0; i < kMaxDisasters; i++) {
        if (disasterData[i].loaded) {
            if (disasterData[i].countdown > 0) {
                disasterData[i].countdown--;
                continue;
            }
            /* BUG: active is never set, so a disaster of negative duration has no effect instead of
               lasting for ever */
            if (disasterData[i].active) {
                if (disasterData[i].duration >= 0)
                    continue;
                disasterData[i].countdown = 2;
                continue;
            }
            if (Rand(100) + 1 > disasterData[i].freq)
                continue;
            if (!EvalMissionBitTestString(disasterData[i].activateOn))
                continue;

            if (disasterData[i].stellar >= kFirstResourceID) {
                if (disasterData[i].active) {
                    disasterData[i].stellarID = disasterData[i].stellar - kFirstResourceID;
                    disasterData[i].countdown = disasterData[i].duration;
                } else {
                    disasterData[i].stellarID = disasterData[i].stellar - kFirstResourceID;
                    disasterData[i].countdown = disasterData[i].duration;
                }
            } else if (disasterData[i].stellar == -1) {
                do {
                    target = Rand(kMaxStellars);
                } while (!stellarData[target].loaded ||
                         (stellarData[target].flags & kSpobUninhabited) != 0);
                if (disasterData[i].active) {
                    disasterData[i].stellarID = target;
                    disasterData[i].countdown = disasterData[i].duration;
                } else {
                    disasterData[i].stellarID = target;
                    disasterData[i].countdown = disasterData[i].duration;
                }
            }
        } else {
            disasterData[i].stellarID = -1;
            disasterData[i].countdown = -1;
            disasterData[i].active = 0;
        }
    }
}

/* buys fuel at a landing, with the outfit for it */
// FUNCTION: EVNOVA 0x004250f0
// MAC: _DoAutoRefuel i386 0x00041bc5 ppc 0x0004949c
void DoAutoRefuel(void)
{
    Boolean found;
    short amount;
    short i;
    short j;

    found = 0;
    for (i = 0; i < kMaxOutfits; i++) {
#if NOVA_VER <= 10000
        if ((outfitSystem[i].modType[0] == kOutfModAutoRefuel
                || outfitSystem[i].modType[1] == kOutfModAutoRefuel) && shipSystems[i] > 0) {
            found = 1;
            break;
        }
#else
        if (shipSystems[i] > 0) {
            for (j = 0; j < kOutfMods; j++) {
                if (outfitSystem[i].modType[j] == kOutfModAutoRefuel) {
                    found = 1;
                    break;
                }
            }
        }
#endif
    }

    amount = ShipFuelCapacity(shipData);
    if (found) {
        if ((short)shipData->fuel < amount) {
            shipData->fuel = (short)shipData->fuel;
            amount -= shipData->fuel;
            if (amount > shipData->credits)
                amount = shipData->credits;
            shipData->credits -= amount;
            shipData->fuel += amount;
            statusRedraw[kRedrawFuel] = 1;
            statusRedraw[kRedrawCargo] = 1;
        }
    }
}

/* one of the fleets that may appear in sys */
// FUNCTION: EVNOVA 0x00425280
// MAC: _SpawnFleet i386 0x00042704 ppc 0x0004a164
void SpawnFleet(short sys, unsigned char arriving)
{
    short i;
    short count;
    short pick;
    Boolean ok[kMaxFleets];

    count = 0;
    for (i = 0; i < kMaxFleets; i++) {
        ok[i] = 0;
        if (fleetData[i].leadShipType != -1 && fleetData[i].usable != 0) {
            if (fleetData[i].linkSyst == -1)
                ok[i] = 1;
            if (sys == fleetData[i].linkSyst)
                ok[i] = 1;
            if (fleetData[i].linkSyst >= kFirstResourceID && fleetData[i].linkSyst < kLinkGovt &&
                fleetData[i].linkSyst - kFirstResourceID == sys)
                ok[i] = 1;
            if (fleetData[i].linkSyst >= kLinkGovt && fleetData[i].linkSyst < kLinkAllies &&
                fleetData[i].linkSyst - kLinkGovt == systemData[sys].govt)
                ok[i] = 1;
            if (fleetData[i].linkSyst >= kLinkAllies && fleetData[i].linkSyst < kLinkNotGovt &&
                systemData[sys].govt >= 0 &&
                GovtAllies(fleetData[i].linkSyst - kLinkAllies, systemData[sys].govt))
                ok[i] = 1;
            if (fleetData[i].linkSyst >= kLinkNotGovt && fleetData[i].linkSyst < kLinkEnemies &&
                systemData[sys].govt >= 0 &&
                fleetData[i].linkSyst - kLinkNotGovt != systemData[sys].govt)
                ok[i] = 1;
            if (fleetData[i].linkSyst >= kLinkEnemies && fleetData[i].linkSyst < kLinkTop &&
                systemData[sys].govt >= 0 &&
                GovtEnemies(fleetData[i].linkSyst - kLinkEnemies, systemData[sys].govt))
                ok[i] = 1;
            if (fleetData[i].usable == 0)
                ok[i] = 0;
        }
        if (ok[i])
            count++;
    }

    if (count > 0) {
        pick = Rand(kMaxFleets);
        if (ok[pick]) {
#if NOVA_VER > 10001
            HyperSpawnFleet(sys, pick, -1, arriving);
#else
            HyperSpawnFleet(sys, pick, arriving);
#endif
            return;
        }
    }
}

/* only a free slot, cleared, at a random place; the caller says what ship it is */
// FUNCTION: EVNOVA 0x004254b0
// MAC: _GenericRandomShipSpawn i386 0x0003c89f ppc 0x0004314c
short GenericRandomShipSpawn(short sys, short reserve)
{
    short n;
    short slot;
    short k;
    short spread;

    slot = -1;
    for (n = 1; n < kMaxShips - abs(reserve); n++) {
        if (shipData[n].active == 0) {
            slot = n;
            break;
        }
    }

    if (slot != -1) {
        shipData[slot].active = 1;
        shipData[slot].curSystem = sys;
        shipData[slot].dude = -1;
        shipData[slot].type = 0;
        shipData[slot].aiType = kAITypeWimpyTrader;
        shipData[slot].govt = -1;
        shipData[slot].vel.x = shipData[slot].vel.y = 0;
        shipData[slot].inertialessSpeed = 0;
        shipData[slot].navTargetKind = -1;
        shipData[slot].jumpTimer = 0;
        shipData[slot].aiState = kAIStateHiJack;
        shipData[slot].aiSubstate = kSubLoJack;
        shipData[slot].boarded = 0;
        shipData[slot].formerEscort = kFormerNone;
        shipData[slot].cloakDir = 0;
        shipData[slot].cloak = 0;
        shipData[slot].specialMission = -1;
        shipData[slot].grudge = 0;
        shipData[slot].aiTimer = 0;
        shipData[slot].parentShip = -1;
        shipData[slot].targetShip = -1;
        shipData[slot].targetStellar = -1;
        shipData[slot].deathTimer = 0;
        shipData[slot].ionization = 0;
        shipData[slot].ionColor = 0;
        shipData[slot].lightLevel = 0;
        shipData[slot].blinkCount = 0;
        shipData[slot].altSet = 0;
        shipData[slot].animSet = 0;
        shipData[slot].escapePods = shipClass[shipData[slot].type].podCount;
        shipData[slot].bankDir = 0;
        shipData[slot].frameTimer = 0;
        shipData[slot].shieldGlow = 0;
        shipData[slot].weapGlow = 0;
        shipData[slot].annoyance = 0;
        shipData[slot].bankDir = 0;
        shipData[slot].foldDir = 0;
        shipData[slot].foldSet = shipClass[shipData[slot].type].baseSets - 1;
        shipData[slot].animTimer = 0;
        shipData[slot].skill = RandomSkillLevel(shipData[slot].type);
        shipData[slot].credits = 0;
        shipData[slot].aggression = Rand(3) ^ 2; /* BUG: ^ is xor, not a power: 2, 3 or 0 */
        shipData[slot].defenseStellar = -1;
        shipData[slot].tractorShip = -1;
        shipData[slot].hired = 0;
        shipData[slot].hailed = 0;
        shipData[slot].auxMission = -1;
        shipData[slot].persType = -1;
        shipData[slot].thrust = 0;
        shipData[slot].speedLimit = 0;
        shipData[slot].fireQueued = 0;
        shipData[slot].odds = -1.0f;
        shipData[slot].engineGlow = kHiliteFull;
        shipData[slot].hasAfterburner = 0;
        shipData[slot].fireTick = 0;
        shipData[slot].hailTick = 0;
        shipData[slot].aimWeapon = -1;
        shipData[slot].escortOrder = -1;
        shipData[slot].sellOnLanding = 0;
        shipData[slot].upgradeOnLanding = 0;
        shipData[slot].seesCloaked[0] = -1;
        shipData[slot].seesCloaked[1] = -1;
        shipData[slot].decloaksWhenHit = -1;
#if NOVA_VER > 10000
        shipData[slot].fuelRegenState = -1;
#endif
        for (k = 0; k < kJamTypes; k++)
            shipData[slot].jamming[k] = -1;
        if (shipData[slot].govt != -1 &&
            (govtData[shipData[slot].govt].flags & kGovtAlwaysDisabled))
            shipData[slot].engineGlow = 0;
        if (shipClass[shipData[slot].type].baseSets > 0)
            shipData[slot].animSet = Rand(shipClass[shipData[slot].type].baseSets);
        if (shipClass[shipData[slot].type].animDelay > 0)
            shipData[slot].animTimer = Rand(shipClass[shipData[slot].type].animDelay);
        for (n = 0; n < kCargoTypes; n++)
            shipData[slot].cargo[n] = 0;
        spread = kSpawnSpread;
        shipData[slot].pos.x = Rand(spread * 2) - spread;
        shipData[slot].pos.y = Rand(spread * 2) - spread;
    }
    return slot;
}

/* this fleet; arriving: by a jump */
// FUNCTION: EVNOVA 0x004259b0
// MAC: _HyperSpawnFleet i386 0x00041c8d ppc 0x0004960c
#if NOVA_VER > 10001
void HyperSpawnFleet(short sys, short fleet, short aiType,
                     unsigned char arriving)
#else
void HyperSpawnFleet(short sys, short fleet, unsigned char arriving)
#endif
{
    short i;
    float speed;
    float dist;
    short j;
    short k;
    short slot;
    short count;
    short stellar;
    FloatPoint pt;
    unsigned char buf[256];
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    char cbuf[256];
#endif
    short esc;
    Boolean digit;

    if (fleetData[fleet].leadShipType == -1)
        return;
    if (fleetData[fleet].usable == 0)
        return;

    slot = GenericRandomShipSpawn(sys, kSpawnReserve);
    if (slot != -1) {
        shipData[slot].type = fleetData[fleet].leadShipType;
        shipData[slot].govt = fleetData[fleet].govt;
#if NOVA_VER > 10001
        if (aiType != -1)
            shipData[slot].aiType = aiType;
        else
#endif
            shipData[slot].aiType = shipClass[shipData[slot].type].inherentAI;
        shipData[slot].shield = shipClass[shipData[slot].type].shield;
        shipData[slot].armor = shipClass[shipData[slot].type].armor;
        shipData[slot].persType = -1;
        shipData[slot].specialMission = -1;
        shipData[slot].hasAfterburner = AIHasAfterburner(&shipData[slot]);
        shipData[slot].canScoop = ShipCanScoop(&shipData[slot]);
        AISetup(&shipData[slot]);
        if ((fleetData[fleet].flags & kFleetFlagRandomCargo) &&
            shipClass[shipData[slot].type].inherentAI <= kAITypeBraveTrader)
            shipData[slot].cargo[Rand(kCargoTypes)] =
                Rand(shipClass[shipData[slot].type].cargo) + 1;
        shipData[slot].lastStellar = -2;
        shipData[slot].prevSystem = -1;
        shipData[slot].vel.x = 0;
        shipData[slot].vel.y = 0;
        shipData[slot].inertialessSpeed = 0;
        stellar = PickEmergeStellar(&shipData[slot]);
        if (stellar != -1) {
            AIMakeShipEmergeFromHyperGate(&shipData[slot], stellar);
            shipData[slot].pos.x = stellarData[stellar].pos.h;
            shipData[slot].pos.y = stellarData[stellar].pos.v;
        } else {
            AIMakeShipJumpIn(&shipData[slot]);
            GetBrakingDistance(dist, speed);
            shipData[slot].pos.x = shipData[slot].pos.y = 0;
            Accel(Rand(kFullCircle), dist + kJumpInDistance, &shipData[slot].pos);
            pt.x = pt.y = 0;
            shipData[slot].heading =
                CalcInterceptAngle(&shipData[slot].pos, &pt);
            shipData[slot].jumpTimer = kJumpingIn;
            shipData[slot].jumpTick = ReadTick();
            Accel(shipData[slot].heading, kJumpInSpeed, &shipData[slot].vel);
        }
        for (k = 0; k < kMaxWeapTypes; k++) {
            shipData[slot].weap[k].count =
                shipClass[shipData[slot].type].weapCount[k];
            shipData[slot].weap[k].ammo =
                shipClass[shipData[slot].type].weapAmmo[k];
        }
        for (j = 0; j <= kFleetEscorts - 1; j++) {
            count = fleetData[fleet].escortMin[j] +
                    Rand(fleetData[fleet].escortMax[j] -
                         fleetData[fleet].escortMin[j] + 1);
#if NOVA_VER > 10004
            if (fleetData[fleet].escortTypes[j] == -1)
                count = 0;
            else if (shipClass[fleetData[fleet].escortTypes[j]].canAppear == 0)
                count = 0;
#endif
            if (count > 0) {
                for (k = 0; k < count; k++) {
                    esc = GenericRandomShipSpawn(sys, kSpawnReserve);
                    if (esc != -1) {
                        shipData[esc].aiType = kAITypeEscort;
                        shipData[esc].parentShip = slot;
                        shipData[esc].type = fleetData[fleet].escortTypes[j];
                        shipData[esc].dude = -1;
                        shipData[esc].persType = -1;
                        shipData[esc].govt = fleetData[fleet].govt;
                        shipData[esc].shield =
                            shipClass[shipData[esc].type].shield;
                        shipData[esc].armor =
                            shipClass[shipData[esc].type].armor;
                        AISetup(&shipData[esc]);
                        GiveClassWeapons(shipData[esc], i);
                        shipData[esc].heading = shipData[slot].heading;
                        shipData[esc].pos.x =
                            shipData[slot].pos.x + Rand(300) - 150.0f;
                        shipData[esc].pos.y =
                            shipData[slot].pos.y + Rand(300) - 150.0f;
                        shipData[esc].vel.x = shipData[slot].vel.x;
                        shipData[esc].vel.y = shipData[slot].vel.y;
                        shipData[esc].inertialessSpeed = shipData[slot].inertialessSpeed;
                        shipData[esc].lastStellar = -2;
                        shipData[esc].prevSystem = -2;
                        shipData[esc].swarmLeader = -1;
                        shipData[esc].formLeader = slot;
                        shipData[slot].hasFormation = 1;
                        if ((fleetData[fleet].flags & kFleetFlagRandomCargo) &&
                            shipClass[shipData[esc].type].inherentAI <= kAITypeBraveTrader)
                            shipData[esc].cargo[Rand(kCargoTypes)] =
                                Rand(shipClass[shipData[esc].type].cargo) + 1;
                        if (stellar != -1) {
                            AIMakeShipEmergeFromHyperGate(&shipData[esc],
                                                          stellar);
                            shipData[esc].pos.x = stellarData[stellar].pos.h;
                            shipData[esc].pos.y = stellarData[stellar].pos.v;
                            shipData[esc].heading = shipData[slot].heading;
                            shipData[esc].aiTimer += Rand(15) + 5;
                            shipData[esc].lastStellar = -2;
                        } else {
                            shipData[esc].jumpTimer = kJumpingIn;
                            shipData[esc].jumpTick = ReadTick();
                            AIMakeShipJumpIn(&shipData[esc]);
                        }
                    }
                }
            }
        }
        AICalcFormationPositions(&shipData[slot], 1);
        if (arriving && fleetData[fleet].quoteStrList > 0) {
#if !TARGET_OS_MAC && NOVA_VER <= 10006
            GetRandomIndString((unsigned char *)cbuf, fleetData[fleet].quoteStrList);
            CStr2PStr((char *)buf, cbuf);
#else
            GetRandomIndString(buf, fleetData[fleet].quoteStrList);
#endif
            digit = 0;
            for (j = 1; j <= buf[0]; j++) {
                if (buf[j] == '#') {
                    if (digit)
                        buf[j] = Rand(10) + '0';
                    else
                        buf[j] = Rand(9) + '1';
                    digit = 1;
                } else
                    digit = 0;
            }
            PlaySound(beepSnd[kBeepMessage], 1, gSoundVolume, gSoundVolume);
            DisplayComm((char *)buf, kCommFramesLong, 0, kCommTextSize, &rgbWhite, 0, 0);
        }
    }
}

/* HandleVoiceSound plays it */
// FUNCTION: EVNOVA 0x00426ce0
// MAC: _SpeakVoiceMessage i386 0x00044558 ppc 0x0004c3cc
void SpeakVoiceMessage(short msg, short govt, short parity)
{
    pendingVoiceMsg = msg;
    pendingVoiceGovt = govt;
    pendingVoiceParity = parity;
}

#define kHailQuoteStrList 7101
#define kHailQuoteResBase 4999 /* a plug-in's own quote: the resource of this number plus the line's */
#define kHailCommFrames   420

// FUNCTION: EVNOVA 0x00426d10
// MAC: _ShowPersonHailQuote i386 0x0004457e ppc 0x0004c3f4
void ShowPersonHailQuote(short persID)
{
    PlaySound(beepSnd[kBeepMessage], 1, gSoundVolume, gSoundVolume);
#if NOVA_VER <= 10008 /* BUG: a plug-in's quote goes to the buffer the strcpy below overwrites */
    if (!LoadPluginString(persID + kHailQuoteResBase, briefingTextPtr))
#else
    if (!LoadPluginString(persID + kHailQuoteResBase, parseBuffer))
#endif
        GetIndString((unsigned char *)parseBuffer, kHailQuoteStrList, persID);
    PtoCstr((unsigned char *)parseBuffer);
    ParseTextDescription();
    strcpy(briefingTextPtr, parseBuffer);
    MungeBriefing(0, -1);
    CtoPstr(briefingTextPtr);
    DisplayComm(briefingTextPtr, kHailCommFrames, 0, kCommTextSize,
                &rgbWhite, 0, 0);
}

/* at times, after a player who dominates stellars */
// FUNCTION: EVNOVA 0x00426dd0
// MAC: _SpawnBountyHunter i386 0x00044661 ppc 0x0004c4c4
void SpawnBountyHunter(void)
{
    short i;
    short eligible;
    Boolean doHail;
    short shipIndex;

    if (personData[kPersBountyHunter].loaded == 0 || personData[kPersBountyHunter].prepared == 0)
        return;

    eligible = 0;
    doHail = 0;
    for (i = 0; i < kMaxStellars; i++) {
        if (stellarData[i].loaded != 0 && stellarData[i].dominated != 0
            && (stellarData[i].flags2 & kSpobAlwaysDominated) == 0)
            eligible++;
    }

    if (eligible == 1) {
        if (Rand(10) == 0)
            doHail = 1;
    }
    if (eligible > 1) {
        if (Rand(5) == 0)
            doHail = 1;
    }

    if (doHail) {
        shipIndex = SpawnPerson(shipData->curSystem, 1, kPersBountyHunter);
        if (shipIndex != -1) {
            commCount = -1;
            AIMakeShipAttackPlayer(&shipData[shipIndex]);
            offeringShipIndex = shipIndex;
            ShowPersonHailQuote(personData[shipData[shipIndex].persType].hailQuote);
            offeringShipIndex = -1;
        }
    }
}

/* by whose shot it is and what it may hit */
// FUNCTION: EVNOVA 0x00426ef0
// MAC: _ShotCanHitShip i386 0x0004477e ppc 0x0004c60c
Boolean ShotCanHitShip(ShotObj *shot, ShipObj *ship)
{
    short reachesPlayer;
    short nearPlayer;
    short cur;

    if (shot == 0 || ship == 0)
        return 0;
    if (shot->weapType < 0 || shot->weapType >= kMaxWeapTypes)
        return 0;
    if (ship->type < 0 || ship->type >= kMaxShipTypes)
        return 0;
    if (shot->life > 0.0f && ship->type != kShipTypeEscapePod) {
        if (shot->owner == ship->index)
            return 0;
#if NOVA_VER > 10001
        if (shot->guidanceState == kShotStateHeld)
            return 0;
#endif
        if (ship->persType == kPersCaptainHector)
            return 0;

        if (weaponStats[shot->weapType].guidance == kGuidanceHoming
                && ship->index != shot->target
                && (weaponStats[shot->weapType].flags2 & kWeapProxHitsAnyShip) == 0)
            return 0;

        if (shot->owner >= 0 && shot->owner < kMaxShips) {
            if (shipData[shot->owner].parentShip != -1 && ship->parentShip != -1
                    && ship->parentShip == shipData[shot->owner].parentShip)
                return 0;
            if ((shipData[shot->owner].govt >= 0 && shipData[shot->owner].govt < kMaxGovts)
                    && ship->govt == shipData[shot->owner].govt)
                return 0;
            if (shipData[shot->owner].defenseStellar != -1
                    && ship->defenseStellar == shipData[shot->owner].defenseStellar)
                return 0;

            if (shot->hitRoll > shipClass[ship->type].aiSkill && !IsDisabled(ship))
                return 0;
            if (ship->index == 0)
                nearPlayer = 1;
            else if (AlliedWithPlayer(ship))
                nearPlayer = 1;
            else
                nearPlayer = 0;

            reachesPlayer = 0;
            cur = shot->owner;
            while (1) {
                if (cur == 0) {
                    reachesPlayer = 1;
                    cur = -1;
                    break;
                }
                if (cur < 0 || cur >= kMaxShips) {
                    cur = -1;
                    break;
                }
                cur = shipData[cur].parentShip;
                if (cur == -1)
                    break;
            }

            if (reachesPlayer && nearPlayer
                    && (ship->parentShip >= 0 && ship->parentShip < kMaxShips)
                    && shipData[ship->parentShip].parentShip == 0)
                return 0;
            if (reachesPlayer && shipData[shot->owner].govt >= 0 && shipData[shot->owner].govt < kMaxGovts
                    && (govtData[shipData[shot->owner].govt].flags & kGovtNeverAttacksPlayer) != 0)
                return 0;
            if (reachesPlayer && ship->govt >= 0 && ship->govt < kMaxGovts
                    && (govtData[ship->govt].flags & kGovtImmuneToPlayer) != 0)
                return 0;
            if (reachesPlayer && ship->dude >= 0 && ship->dude < kMaxDudes
                    && (dudeData[ship->dude].flags & kDudeUntouchable) != 0)
                return 0;

            if (nearPlayer) {
                if (shipData[shot->owner].dude >= 0 && shipData[shot->owner].dude < kMaxDudes) {
                    if ((dudeData[shipData[shot->owner].dude].flags & kDudeUntouchable) != 0)
                        return 0;
                } else if (shipData[shot->owner].parentShip >= 0
                        && shipData[shot->owner].parentShip < kMaxDudes /* kMaxShips is meant */
                        && (shipData[shipData[shot->owner].parentShip].dude >= 0
                            && shipData[shipData[shot->owner].parentShip].dude < kMaxDudes)
                        && (dudeData[shipData[shipData[shot->owner].parentShip].dude].flags
                            & kDudeUntouchable) != 0) {
                    return 0;
                }
            }

            if (shot->owner > 0 && AIShipIsAttackingAsteroid(&shipData[shot->owner]))
                return 0;
        } else {
            if (shot->target >= 0 && shot->target < kMaxShips
#if NOVA_VER <= 10001
                    && ship->index != shot->target && ship->parentShip != shot->target)
#else
                    /* BUG: defenseStellar is a stellar, shot->target a ship's slot */
                    && ship->index != shot->target && ship->defenseStellar != shot->target)
#endif
                return 0;
        }

        if ((shipClass[ship->type].flags & kShipPlanetType)
            != (weaponStats[shot->weapType].flags2 & kWeapPlanetType))
            return 0;

        if ((ship->govt >= 0 && ship->govt < kMaxGovts) && ship->index != 0
                && (govtData[ship->govt].flags & kGovtNeverAttacksPlayer) != 0) {
            if (shot->owner == 0)
                return 0;
            if (shot->owner > 0 && shot->owner < kMaxShips
                    && shipData[shot->owner].parentShip == 0)
                return 0;
        }

        if (shot->owner >= 0 && shot->owner < kMaxShips
                && ShipsShareParent(ship, &shipData[shot->owner]))
            return 0;

        return 1;
    }
    return 0;
}

#define kFixedOne 256.0f /* NewParticle's fixed point: 8 bits of fraction */

// FUNCTION: EVNOVA 0x004274d0
// MAC: _SpawnParticles i386 0x00044b70 ppc 0x0004cad4
void SpawnParticles(short x, short y, float speed, short spreadPct,
                  short minLife, short maxLife, int32_t color, short shade,
                  short count, short jitter)
{
    FloatPoint vel;
    FloatPoint pos;
    short i;
    short life;
    float mag;

    for (i = 0; i < count; i++) {
        vel.x = vel.y = 0;
        mag = speed;
        if (spreadPct > 0 && spreadPct < 100)
            mag *= (Rand(spreadPct * 2 + 1) + (100 - spreadPct)) * 0.01;
        Accel(Rand(kFullCircle), mag, &vel);

        life = minLife;
        if (maxLife > minLife)
            life += Rand(maxLife - minLife + 1);

        pos.x = x;
        pos.y = y;
        if (jitter > 0)
            Accel(Rand(kFullCircle), Rand(jitter * 100) * 0.01, &pos);

        NewParticle(color, (int32_t)pos.x << 8, (int32_t)pos.y << 8,
                    vel.x * kFixedOne, vel.y * kFixedOne, shade, life);
    }
}

#define kMapGovtClassBase 1000  /* a map's value from -1000 down: all systems of a government class */

// FUNCTION: EVNOVA 0x00427770
// MAC: _GrantOutfitItem i386 0x00044d4f ppc 0x0004cd00
#if !TARGET_OS_MAC && NOVA_VER <= 10006
void GrantOutfitItem(int outfit)
#else
void GrantOutfitItem(short outfit)
#endif
{
    short i;
    short s;
    short k;
    short govtClass;
    Boolean paintSet;
#if NOVA_VER > 10000
    Boolean fakeID;
#endif

    if (outfit < 0 || outfit >= kMaxOutfits)
        return;
    boughtMap = 0;
    boughtID = 0;
    paintSet = 0;
#if NOVA_VER > 10000
    fakeID = 0;
#endif
    for (i = 0; i < kOutfMods; i++) {
        if (outfitSystem[outfit].modType[i] == kOutfModMap) {
            if (outfitSystem[outfit].modVal[i] > 0) {
                AutoSetExploration(shipData[0].curSystem, outfitSystem[outfit].modVal[i], 2);
            } else if (outfitSystem[outfit].modVal[i] == -1) {
                for (s = 0; s < kMaxSystems; s++) {
                    if (systemData[s].loaded != 0 && systemData[s].govt == -1
                            && SystemIsInhabited(s))
                        AutoSetExploration(s, 0, 2);
                }
            } else if (outfitSystem[outfit].modVal[i] <= -kMapGovtClassBase) {
                govtClass = -1 * (outfitSystem[outfit].modVal[i] + kMapGovtClassBase);
                for (s = 0; s < kMaxSystems; s++) {
                    if (systemData[s].loaded != 0 && systemData[s].govt != -1) {
                        for (k = 0; k < kGovtClasses; k++) {
                            if (govtData[systemData[s].govt].classes[k]
                                    == govtClass) {
                                AutoSetExploration(s, 0, 2);
                                break;
                            }
                        }
                    }
                }
            }
            boughtMap = 1;
            break;
        }
    }
    for (i = 0; i < kOutfMods; i++) {
        if (outfitSystem[outfit].modType[i] == kOutfModPaint) {
            playerPaint.red =
                ((unsigned short)outfitSystem[outfit].modVal[i] >> 10) & 0x1f;
            playerPaint.green =
                ((unsigned short)outfitSystem[outfit].modVal[i] >> 5) & 0x1f;
            playerPaint.blue =
                (unsigned short)outfitSystem[outfit].modVal[i] & 0x1f;
            paintSet = 1;
            break;
        }
    }
#if NOVA_VER > 10000
    for (i = 0; i < kOutfMods; i++) {
        if (outfitSystem[outfit].modType[i] == kOutfModFakeID) {
            fakeID = 1;
            break;
        }
    }
#endif
    if (boughtMap == 0) {
        if (!paintSet) {
#if NOVA_VER <= 10000
            if (outfitSystem[outfit].modType[0] == kOutfModFakeID
                    || outfitSystem[outfit].modType[1] == kOutfModFakeID) {
                /* BUG: i is the index the last loop ended with */
#else
            if (fakeID) {
                for (i = 0; i < kOutfMods; i++)
#endif
                    if (outfitSystem[outfit].modType[i] == kOutfModFakeID) {
                        for (s = 0; s < kMaxSystems; s++) {
                            if (systemData[s].loaded != 0) {
                                if (outfitSystem[outfit].modVal[i] == -1) {
                                    if (playerRecord[s] < 0)
                                        playerRecord[s] = 0;
                                } else if (systemData[s].govt
                                        == outfitSystem[outfit].modVal[i]) {
                                    if (playerRecord[s] < 0)
                                        playerRecord[s] = 0;
                                }
                            }
                        }
                    }
                boughtID = 1;
            } else {
                shipSystems[outfit]++;
            }
        }
    }
}

// FUNCTION: EVNOVA 0x00427a90
// MAC: _SpawnBeam i386 0x00044ff3 ppc 0x0004d048
void SpawnBeam(short ship, short target, short weapType, short angle, short lane, short targetIsShot)
{
    short i;

    for (i = 0; i < kMaxBeams; i++) {
#if NOVA_VER <= 10009
#if NOVA_VER > 10006
        if (shipData[ship].weap[weapType].count == 1
                && beamData[i].state <= 0
#else
        if (beamData[i].state <= 0
#endif
                && beamData[i].owner == ship
                && beamData[i].target == target
                && beamData[i].weapType == weapType
                && beamData[i].frame == 0
                && beamData[i].targetIsShot == targetIsShot
                && beamData[i].lane
                    == (shipData[ship].weapGroupLane[weaponStats[weapType].exitType] + (kExitLanes - 1)) % kExitLanes) {
            beamData[i].state = weaponStats[weapType].lifetime;
            return;
        }
#endif
        if (beamData[i].state < -1) {
            beamData[i].state = weaponStats[weapType].lifetime;
            beamData[i].frame = 0;
            beamData[i].weapType = weapType;
            beamData[i].owner = ship;
            beamData[i].targetIsShot = targetIsShot;
            beamData[i].mount = weaponStats[weapType].exitType;
            if (lane >= 0 && lane <= kExitLanes - 1) {
                beamData[i].lane = lane;
            } else {
                if (shipData[ship].weapGroupLane[weaponStats[weapType].exitType] < 0
                        || shipData[ship].weapGroupLane[weaponStats[weapType].exitType] > kExitLanes - 1)
                    shipData[ship].weapGroupLane[weaponStats[weapType].exitType] = Rand(kExitLanes);
                if ((weaponStats[weapType].flags3 & kWeapClosestExit)
                        && ship != -1 && targetIsShot != 1 && target != -1) {
                    beamData[i].lane = SelectClosestShotStartPosition(
                        &shipData[ship], &shipData[ship].pos, weapType,
                        shipData[ship].heading, weaponStats[weapType].exitType,
                        &shipData[target].pos);
                    if (shipData[ship].weapGroupLane[weaponStats[weapType].exitType] < 0
                            || shipData[ship].weapGroupLane[weaponStats[weapType].exitType] > kExitLanes - 1)
                        shipData[ship].weapGroupLane[weaponStats[weapType].exitType] = Rand(kExitLanes);
                } else {
                    beamData[i].lane =
                        shipData[ship].weapGroupLane[weaponStats[weapType].exitType];
                }
                shipData[ship].weapGroupLane[weaponStats[weapType].exitType] =
                    (shipData[ship].weapGroupLane[weaponStats[weapType].exitType] + 1) % kExitLanes;
            }
#if NOVA_VER <= 10000
            if (weaponStats[weapType].guidance == kGuidanceTurretBeam
                    || weaponStats[weapType].guidance == kGuidancePDBeam)
                beamData[i].target = target;
            else
                beamData[i].target = -1;
#else
            beamData[i].target = target;
#endif
            beamData[i].disableOnly = WeaponDisableOnly(weapType);
            if (beamData[i].disableOnly == 0 && ship > 0 && targetIsShot != 1 && target != -1
                    && !IsDisabled(&shipData[target])
                    && AIShipIsPlunderingShip(&shipData[ship], &shipData[target]))
                beamData[i].disableOnly = 1;
            return;
        }
    }
}

// FUNCTION: EVNOVA 0x00427df0
// MAC: _ActivateRank i386 0x000452f0 ppc 0x0004d358
void ActivateRank(RankRecord *rank)
{
    short i;

    if (rank->active == 0) {
        crashlog_print("activating rank ");
        crashlog_print(rank->name);
        crashlog_print("\n");
        rank->active = 1;
        if ((rank->flags & kRankGrantDropsSameGovt) != 0) {
            for (i = 0; i < kMaxRanks; i++) {
                if (rankData[i].active != 0
                        && rankData[i].loaded != 0
                        && i != rank->index
                        && rankData[i].govt == rank->govt
                        && (rankData[i].flags & kRankNeverDropped) == 0) {
                    rankData[i].active = 0;
                    if (recentActivatedRank == i)
                        recentActivatedRank = -1;
                }
            }
        }
        if ((rank->flags & kRankGrantDropsLowerPriority) != 0) {
            for (i = 0; i < kMaxRanks; i++) {
                if (rankData[i].active != 0
                        && rankData[i].loaded != 0
                        && i != rank->index
                        && rankData[i].govt == rank->govt
                        && (rankData[i].flags & kRankNeverDropped) == 0
                        && rankData[i].priority < rank->priority) {
                    rankData[i].active = 0;
                    if (recentActivatedRank == i)
                        recentActivatedRank = -1;
                }
            }
        }
    }
    recentActivatedRank = rank->index;
}

// FUNCTION: EVNOVA 0x00427f40
// MAC: _DeactivateRank i386 0x0004541e ppc 0x0004d53c
void DeactivateRank(RankRecord *rank)
{
    short i;

    if (rank->active != 0) {
        crashlog_print("deactivating rank ");
        crashlog_print(rank->name);
        crashlog_print("\n");
        rank->active = 0;
        if ((rank->flags & kRankDropsSameGovt) != 0) {
            for (i = 0; i < kMaxRanks; i++) {
                if (rankData[i].active != 0
                        && rankData[i].loaded != 0
                        && rankData[i].govt == rank->govt
                        && (rankData[i].flags & kRankNeverDropped) == 0) {
                    rankData[i].active = 0;
                    if (recentActivatedRank == i)
                        recentActivatedRank = -1;
                }
            }
        }
        if ((rank->flags & kRankDropsLowerPriority) != 0) {
            for (i = 0; i < kMaxRanks; i++) {
                if (rankData[i].active != 0
                        && rankData[i].loaded != 0
                        && rankData[i].govt == rank->govt
                        && (rankData[i].flags & kRankNeverDropped) == 0
                        && rankData[i].priority < rank->priority) {
                    rankData[i].active = 0;
                    if (recentActivatedRank == i)
                        recentActivatedRank = -1;
                }
            }
        }
    }
    if (recentActivatedRank == rank->index)
        recentActivatedRank = -1;
}

// FUNCTION: EVNOVA 0x00428090
// MAC: _SpawnEscapePod i386 0x00045547 ppc 0x0004d704
void SpawnEscapePod(ShipObj *ship)
{
    short i;
    short angle;
    FloatPoint origin;
    FloatPoint drift;

    for (i = 0; i < kMaxPods; i++) {
        if (podData[i].life < 0.0f) {
            podData[i].life = Rand(100) + 150;
            podData[i].pos.x = ship->pos.x;
            podData[i].pos.y = ship->pos.y;
            podData[i].vel.x = ship->vel.x;
            podData[i].vel.y = ship->vel.y;

            angle = Rand(kFullCircle);
            SWSetSpriteVisible(podData[i].sprite, 1);
            Accel(angle, (Rand(10) + 10) * 0.1, &podData[i].vel);

            origin.x = origin.y = 0;
            drift.x = podData[i].vel.x * 100.0;
            drift.y = podData[i].vel.y * 100.0;
            angle = CalcInterceptAngle(&origin, &drift);
            SWSetCurrentFrameIndex(podData[i].sprite,
                                   angle * shipClass[kShipTypeEscapePod].framesPer / 360.0);
            break;
        }
    }
}

/* a published licence code ends the game */
// FUNCTION: EVNOVA 0x00428260
// MAC: _CheckForPiratedCodes i386 0x000456cd ppc 0x0004d910
void CheckForPiratedCodes(void)
{
    long long keys[kPiratedCodeCount] = { PIRATED_CODES };
#if NOVA_VER <= 10000
    DateTimeRec date;
    unsigned long now;
    unsigned long start;
    unsigned long week;
#else
    unsigned char msg[256];
#if !TARGET_OS_MAC && NOVA_VER <= 10006 && NOVA_REV == 0
    char text[256];
#endif
#endif
    short i;
    unsigned long long licenseCode;
    Boolean mismatch = 1;

#if NOVA_VER <= 10000
    date.month = 3;
    date.day = 21;
    date.year = 2002;
    date.hour = 0;
    date.minute = 0;
    date.second = 0;
    date.dayOfWeek = 0;
    DateToSeconds(&date, &start);
    GetDateTime(&now);
    week = 7L * 24 * 60 * 60;
    if (now >= start && now <= start + week)
        return;
#endif
    for (i = 0; i < kPiratedCodeCount; i++) {
        licenseCode = RT3_GetLicenseCode();
        CompareLicenseCodes(mismatch, licenseCode, keys[i]);
        if (!mismatch) {
#if NOVA_VER > 10000
            FadeScreenIn();
#if NOVA_VER > 10001
            ShowTheCursor();
#endif
#if !TARGET_OS_MAC && NOVA_VER <= 10006
            GetIniIndString((char *)msg, kRuntimeErrorStrList, kAlertPiratedCode);
#else
            GetIndString(msg, kRuntimeErrorStrList, kAlertPiratedCode);
#endif
#endif
#if TARGET_OS_MAC
#if NOVA_VER <= 10000
            ParamText("\pError: Invalid license code.", "\p", "\p", "\p");
#else
            ParamText(msg, "\p", "\p", "\p");
#endif
            StopAlert(128, NULL);
#else
#if NOVA_VER == 10006 && NOVA_REV == 1
            OkAlertMessage("", (char *)msg);
#elif NOVA_VER <= 10006 /* BUG: the message is made and never shown */
            CStr2PStr(text, (char *)msg);
#else
            OkAlertMessage("", PtoCstr(msg));
#endif
#endif
            ExitToShell();
        }
    }
}

#ifdef __cplusplus
/* stands for the empty initialiser the C++ compiler makes for this file */
// FUNCTION: EVNOVA 0x00428330
void CrtInitHook1(void)
{
}
#endif

EXTERN_C_END
