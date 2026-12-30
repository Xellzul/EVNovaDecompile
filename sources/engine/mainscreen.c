// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* the main screen and its buttons and keys */
#include <stddef.h>
#include <string.h>

#include "resources.h"
#include "shipobj.h"
#include "gametypes.h"
#include "gameconst.h"
#include "macport.h"
#include "dialogs.h"
#include "sound.h"
#include "space.h"
#include "stellar.h"
#include "burger.h"
#include "gameutil.h"
#include "missions.h"
#include "player.h"
#include "render.h"
#include "ships.h"
#include "crashlog.h"
#include "game.h"
#include "cefix.h"
#if TARGET_OS_MAC
#include "../mac/include/ASWRegistrationCarbonAPI.h"
#include "../mac/include/macengine.h"
#endif
#include "reggiesession.h"
#include "../mac/include/rt3_ev_nova.h"
/* this file's copies of the static steps in rt3_ev_nova.h */
// FUNCTION: EVNOVA 0x004860b0 RegScramA
// FUNCTION: EVNOVA 0x004860c0 RegScramB
// FUNCTION: EVNOVA 0x004860d0 RegScramC
// FUNCTION: EVNOVA 0x004860f0 RegScramF
// FUNCTION: EVNOVA 0x00486100 RegScramD
// FUNCTION: EVNOVA 0x00486110 RegScramE

#define kViewWidth  640
#define kViewHeight 480

#define kAboutDescID   32767

#define kMainScreenNew      0
#define kMainScreenOpen     1
#define kMainScreenQuit     2
#define kMainScreenEnter    3
#define kMainScreenPrefs    4
#define kMainScreenAbout    5

#define kCreditsTextID      32766

#define kAppleMenu            1000
#define kEditMenu             129
#define kAboutItem            1
#define kPrefsItem            7

/* in kRuntimeErrorStrList */
#define kStrNewPilotConfirm   8
#define kStrMissingResource   52

#define kStrVersionURL        5
#define kStartupIterations    50

#if !TARGET_OS_MAC
uint32_t LastTick;                       /* 0x008700f0 */
#endif
#if !TARGET_OS_MAC && NOVA_VER <= 10006
struct SessionContext *reggieConn; /* 0x00863128 */
#endif

#if TARGET_OS_MAC
#define kStrDepth256         17
#define kStrDepthThousands   18
#define kStrResolution       19
#define kStrResolutionTail   20
#endif

/* with shift held it speaks: silent on Windows, where SpeakIt is empty */
// FUNCTION: EVNOVA 0x00486120
// MAC: _DoAboutBox i386 0x00015fb7 ppc 0x00019cc8
void DoAboutBox(void)
{
#if NOVA_VER > 10010
    CancelMusicThread();
#else
    StopIntroMusic(1);
#endif
#if TARGET_OS_MAC
    if (KeyCheck(SC_LEFTSHIFT) && didSpeak == 0 && gPause == 0) {
        CheckSpeechMgr();
#if NOVA_VER <= 10010
        SpeakIt("Greetings professor Follkinn. Would you like to play a game?", 1);
#else
        SpeakIt("\pGreetings professor Follkinn. Would you like to play a game?", 1);
#endif
#else
    if ((KeyCheck(SC_LEFTSHIFT) != 0 || KeyCheck(SC_RIGHTSHIFT) != 0) && didSpeak == 0 && gPause == 0) {
        CheckSpeechMgr();
        SpeakIt("Greetings professor Follkinn. Would you like to play a game?", 1);
#endif
        didSpeak = 1;
        return;
    } else {
#if TARGET_OS_MAC
        mainScreenBackgroundDirty = 1;
#endif
        LoadDescription(briefingTextPtr, kAboutDescID);
        MungeBriefing(0, -1);
        strcpy(textShowString, briefingTextPtr);
        ShowTextDialog(0, 0, 1);
#if TARGET_OS_MAC
        mainScreenBackgroundDirty = 1;
#endif
    }
}

#define kButtonSoundPriority 10

/* the button under the mouse at release, or -1 */
// FUNCTION: EVNOVA 0x004861b0
// MAC: _TrackMainScreenButtons i386 0x000195b9 ppc 0x0001d30c
#if !TARGET_OS_MAC && NOVA_VER <= 10006
short TrackMainScreenButtons(int h, int v)
{
    RLEPoint mouse;
#else
short TrackMainScreenButtons(Point mouse)
{
#endif
    Rect box;
    Point pt;
    short i;
    short over;
    short hit;

    SWSetPortToWindow(gSpriteWorld);
    for (i = 0; i < kMainButtons; i++)
        SWSetSpriteLocation(menuButtonSprite[i], menuTopCorner.h + menuButtonPos[i].h,
                            menuTopCorner.v + menuButtonPos[i].v);
    hit = -1;
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    mouse.h = h;
    mouse.v = v;
#endif
    for (i = 0; i < kMainButtons; i++) {
        if (menuButtonSprite[i] != NULL
            && SWRLECollisionWithPoint(menuButtonSprite[i], &mouse)) {
            hit = i;
            break;
        }
    }
    if (hit != -1) {
        PlaySound(mainScreenSnd[kButtonDownSnd], kButtonSoundPriority, gSoundVolume, gSoundVolume);
        for (i = 0; i < kMainButtons; i++) {
            if (menuButtonSprite[i] != NULL) {
                box = menuButtonSprite[i]->frameArray[0]->frameRect;
                OffsetRect(&box, menuTopCorner.h + menuButtonPos[i].h,
                           menuTopCorner.v + menuButtonPos[i].v);
                SWSetSpriteLocation(menuButtonSprite[i], menuTopCorner.h + menuButtonPos[i].h,
                                    menuTopCorner.v + menuButtonPos[i].v);
                if (hit == i)
                    BlitPixieRLEDrawProc(menuButtonSprite[i]->frameArray[1],
                                         gSpriteWorld->workFrameP, &box, &box);
                else
                    BlitPixieRLEDrawProc(menuButtonSprite[i]->frameArray[0],
                                         gSpriteWorld->workFrameP, &box, &box);
                ForeColor(blackColor);
                CopyBits(GetPortPixMapBits(gSpriteWorld->workFrameP->framePort),
                         GetPortBitMapForCopyBits(GetCWindowGrafPort((WindowRef)gWind)),
                         &box, &box, srcCopy, NULL);
                QDFlushPortBuffer(GetCWindowGrafPort(gWind), NULL);
            }
        }
        SWSetPortToWindow(gSpriteWorld);
        while (Button()) {
            BusyIdle();
#if !TARGET_OS_MAC
            HandleIntroMusic(0);
#endif
            GetGlobalMouse(&pt);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
            mouse.h = pt.h;
            mouse.v = pt.v;
#endif
            CopyBits(GWorldContainerBits(&loadPort),
                     GetPortBitMapForCopyBits(gSpriteWorld->workFrameP->framePort),
                     &rolloverDestRect, &rolloverDestRect, srcCopy, NULL);
            MainScreenRolloverIdle();
            MainScreenRolloverDraw();
            CopyBits(GetPortBitMapForCopyBits(gSpriteWorld->workFrameP->framePort),
                     GetPortBitMapForCopyBits(GetCWindowGrafPort((WindowRef)gWind)),
                     &rolloverDestRect, &rolloverDestRect, srcCopy, NULL);
            over = -1;
            for (i = 0; i < kMainButtons; i++) {
                if (menuButtonSprite[i] != NULL
#if !TARGET_OS_MAC && NOVA_VER <= 10006
                    && SWRLECollisionWithPoint(menuButtonSprite[i], &mouse)) {
#else
                    && SWRLECollisionWithPoint(menuButtonSprite[i], &pt)) {
#endif
                    over = i;
                    break;
                }
            }
            if (over != hit) {
                if (over <= kMainButtons - 1 && over >= 0) {
                    PlaySound(mainScreenSnd[kButtonDownSnd], kButtonSoundPriority, gSoundVolume, gSoundVolume);
                    box = menuButtonSprite[over]->frameArray[0]->frameRect;
                    OffsetRect(&box, menuTopCorner.h + menuButtonPos[over].h,
                               menuTopCorner.v + menuButtonPos[over].v);
                    SWSetSpriteLocation(menuButtonSprite[over], menuTopCorner.h + menuButtonPos[over].h,
                                        menuTopCorner.v + menuButtonPos[over].v);
                    BlitPixieRLEDrawProc(menuButtonSprite[over]->frameArray[1],
                                         gSpriteWorld->workFrameP, &box, &box);
                    ForeColor(blackColor);
                    CopyBits(GetPortPixMapBits(gSpriteWorld->workFrameP->framePort),
                             GetPortBitMapForCopyBits(GetCWindowGrafPort((WindowRef)gWind)),
                             &box, &box, srcCopy, NULL);
#if TARGET_OS_MAC || NOVA_VER > 10006
                    QDFlushPortBuffer(GetCWindowGrafPort(gWind), NULL);
#endif
                } else {
                    PlaySound(mainScreenSnd[kButtonUpSnd], kButtonSoundPriority, gSoundVolume, gSoundVolume);
                }
                if (hit <= kMainButtons - 1 && hit >= 0) {
                    box = menuButtonSprite[hit]->frameArray[0]->frameRect;
                    OffsetRect(&box, menuTopCorner.h + menuButtonPos[hit].h,
                               menuTopCorner.v + menuButtonPos[hit].v);
                    SWSetSpriteLocation(menuButtonSprite[hit], menuTopCorner.h + menuButtonPos[hit].h,
                                        menuTopCorner.v + menuButtonPos[hit].v);
                    BlitPixieRLEDrawProc(menuButtonSprite[hit]->frameArray[0],
                                         gSpriteWorld->workFrameP, &box, &box);
                    ForeColor(blackColor);
                    CopyBits(GetPortPixMapBits(gSpriteWorld->workFrameP->framePort),
                             GetPortBitMapForCopyBits(GetCWindowGrafPort((WindowRef)gWind)),
                             &box, &box, srcCopy, NULL);
#if TARGET_OS_MAC || NOVA_VER > 10006
                    QDFlushPortBuffer(GetCWindowGrafPort(gWind), NULL);
#endif
                }
            }
            hit = over;
#if !TARGET_OS_MAC && NOVA_VER <= 10006
            ScreenEndScene();
#endif
        }
    }
    if (hit != -1)
        PlaySound(mainScreenSnd[kButtonUpSnd], kButtonSoundPriority, gSoundVolume, gSoundVolume);
    return hit;
}

// FUNCTION: EVNOVA 0x00486790
// MAC: _InitMainScreen i386 0x00016071 ppc 0x00019d9c
void InitMainScreen(void)
{
    short i;

    didSpeak = 0;
    onPlanet = 0;
    doMainScreenAnim = 1;

    standardPicRect.left = (GetCWindowPortRect((WindowRef)gWind)->left
                      + GetCWindowPortRect((WindowRef)gWind)->right) / 2 - kViewWidth / 2;
    standardPicRect.top = (GetCWindowPortRect((WindowRef)gWind)->top
                     + GetCWindowPortRect((WindowRef)gWind)->bottom) / 2 - kViewHeight / 2;
    standardPicRect.right = standardPicRect.left + kViewWidth;
    standardPicRect.bottom = standardPicRect.top + kViewHeight;

    introTextID = -1;
    for (i = 0; i < kIntroSlides; i++)
        introPictID[i] = -1;

    creatingPilotFile = 0;
    majorPrefsChange = 0;
}

// FUNCTION: EVNOVA 0x00486880
// MAC: _DoMainScreen i386 0x0001af02 ppc 0x0001ee70
void DoMainScreen(void)
{
#if !TARGET_OS_MAC
    VideoSaveState_t mode;
#endif
#if !TARGET_CPU_68K
    Str255 versionURL;
#endif
    short sleep;
    short i;
#if !TARGET_CPU_68K
    int32_t err;
#endif
#if !TARGET_OS_MAC
    int32_t mouseH;
    int32_t mouseV;
    Str255 confirm;
#if NOVA_VER > 10006
    Point where;
#else
    short choice;
#endif
    int key;
    int upper;
    int buttons;
    Boolean animCut;
#else
#if TARGET_API_MAC_OS8
    Point diskPt;
#endif
    Boolean gotEvent;
    int32_t menuChoice;
#endif

    crashlog("preparing main screen");
    mainScreenBackgroundDirty = 0;
    showingIntroText = 0;
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    DisposeGWorldContainer(&logoPort);
#else
    logoPort.world = NULL;
#endif
    logoIndex = 0;
    if (menuRolloverSprite != NULL)
        rolloverIndex = menuRolloverSprite->numFrames - 1;
    else
        rolloverIndex = 0;
    rolloverAlpha = 0;
    for (i = 0; i < kMainSlides; i++) {
#if !TARGET_OS_MAC && NOVA_VER <= 10006
        DisposeGWorldContainer(&slidePort[i]);
#else
        slidePort[i].world = NULL;
#endif
        slideIndex[i] = 0;
    }
    for (i = 0; i < kMainScreenSounds; i++)
        mainScreenSnd[i] = NULL;
    crashlog("setting up world");

    if (gameInProgress) {
        DeleteAllComputerShips(0, 1);
        PropagateMissionBitEffects();
        SetupShipsInSystem(shipData->curSystem, 1);
        CreateAsteroids();
        ExploreNebulaeFromSystem(shipData->curSystem);
        HandleStellarSystemVisibility();
        MissionPostLoadValidCheck();
        onPlanet = 0;
        killShots = killBoxes = killExplods = killSmoke = killAsteroids = 1;
        missionSoundID = -1;
        SWSetPortToBackground(gSpriteWorld);
        SetSystemBackgroundColor();
        PaintRect(&gSpriteWorld->windRect);
        ForeColor(blackColor);
        SWSetPortToWorkArea(gSpriteWorld);
        SetSystemBackgroundColor();
        PaintRect(&gSpriteWorld->windRect);
        ForeColor(blackColor);
        SWSetPortToWindow(gSpriteWorld);
    }

#if NOVA_VER > 10000 && NOVA_VER <= 10010 && !TARGET_CPU_68K
    if (settings.noVersionCheck == 0) {
        crashlog("checking network stack");
        if (NetworkStackGetActive(0)) {
#if NOVA_VER <= 10008
            crashlog("creating connection");
#if NOVA_VER <= 10006
            err = ReggieCreate((void **)&reggieConn, NULL, NULL);
#else
            GetIndString(versionURL, kFilenameStrList, kStrVersionURL);
            PtoCstr(versionURL);
            err = ReggieCreate(&reggieConn, NULL, NULL, NULL, 1, (char *)versionURL, NULL, NULL);
#endif
            if (err == 0) {
                crashlog("beginning version check");
#if !TARGET_OS_MAC && NOVA_VER <= 10006
                GetIniIndString((char *)versionURL, kFilenameStrList, kStrVersionURL);
#else
                GetIndString(versionURL, kFilenameStrList, kStrVersionURL);
                PtoCstr(versionURL);
#endif
                err = ReggieVersionBegin(reggieConn, (char *)versionURL);
                if (err == 0) {
                    reggieStarted = TimerGetSeconds();
                } else {
                    crashlog_print("couldn't begin version check (error code ");
                    crashlog_print_num(err);
                    crashlog_print(")\n");
                }
            } else {
                crashlog_print("couldn't create connection (error code ");
                crashlog_print_num(err);
                crashlog_print(")\n");
            }
        }
#else
            crashlog("beginning version check");
            GetIndString(versionURL, kFilenameStrList, kStrVersionURL);
            PtoCstr(versionURL);
            err = ReggieVersionBegin(0, (char *)versionURL);
            if (err == 0) {
                reggieStarted = TimerGetSeconds();
            } else {
                crashlog_print("couldn't begin version check (error code ");
                crashlog_print_num(err);
                crashlog_print(")\n");
            }
        } else {
            crashlog("network stack not active");
        }
#endif
    }
#endif

    crashlog("setting up main screen graphics");
    SetupInterfaceBackground();
    ShowTheCursor();
    crashlog("doing main screen");
    LoadMainScreenAnim();
    MainScreenAnimDraw();
    MainScreenAppearStart();
    MainScreenAppear();
    SWSetPortToWindow(gSpriteWorld);
    InvalWindowPortRect((WindowRef)gWind);
#if TARGET_OS_MAC
#if NOVA_VER > 10010
    FadeScreenIn();
#endif
    if (!inBackground) {
        regNoticeShown = 1;
        if (!RT3_IsRegistered()) {
#if NOVA_VER <= 10006
            RT3_DisplayNotice(0);
#elif NOVA_VER <= 10010
            RT3_DisplayNotice(0, 0);
#endif
            MainScreenUpdate(kUpdateWindow);
        }
    } else {
        regNoticeShown = 0;
    }
#else
    regNoticeShown = 1;
#if NOVA_VER <= 10006
    if (RT3_GetDaysHad() >= kTrialGraceDays && !RT3_IsRegistered()) {
#else
    if (!RT3_IsRegistered()) {
#endif
        VideoGetCurrentMode(&mode);
        if ((mode.Flags & SETDISPLAYFULLSCREEN) != 0) {
            ReleaseScreenDC();
            SetDisplayToSize(mode.Width, mode.Height, mode.Depth, mode.Flags & ~SETDISPLAYFULLSCREEN);
            AcquireScreenDC();
            MainScreenUpdate(kUpdateWindow);
            ScreenEndScene();
        }
        _PlatformSetWindow((HWND)Win95MainWindow);
#if NOVA_VER <= 10006
        RT3_DisplayNotice(0);
#else
        RT3_DisplayNotice(0, 0);
        SetForegroundWindow((HWND)Win95MainWindow);
        SetFocus((HWND)Win95MainWindow);
#endif
        while (Win95ApplsActive == 0) {
            Sleep(0);
            KeyboardKbhit();
        }
        if ((mode.Flags & SETDISPLAYFULLSCREEN) != 0) {
            ReleaseScreenDC();
            VideoSetMode(&mode);
            AcquireScreenDC();
        }
        MainScreenUpdate(kUpdateWindow);
    }
#endif

    InvalWindowPortRect((WindowRef)gWind);
    AdjustSoundVolume();
    ShowTheCursor();
    RT3_Idle();
    IterateInGameEventLoop(kStartupIterations);
    gUpdateFlag = 0;

    while (gQuit == 0) {
        if (gUpdateFlag)
            MainScreenUpdate(kUpdateWindow);

        if (slideIndex[0] < kAnimDone || slideIndex[1] < kAnimDone
            || slideIndex[2] < kAnimDone)
            sleep = 0;
        else
            sleep = (gameLoaded && inBackground) ? kBackgroundSleep : 0;
#if TARGET_OS_MAC
#if TARGET_API_MAC_OS8
        if (slideIndex[2] < kAnimDone) {
            gotEvent = 0;
            gEvent.what = nullEvent;
        } else
#endif
            gotEvent = WaitNextEvent(everyEvent, &gEvent, sleep, NULL);
        if (!gotEvent && gEvent.what == nullEvent) {
            MainScreenIdle();
            continue;
        }
        switch (gEvent.what) {
        case kHighLevelEvent:
            AEProcessAppleEvent(&gEvent);
            break;
        case mouseDown:
            MainScreenMouse(&gEvent);
            break;
        case keyDown:
        case autoKey:
            if (gEvent.modifiers & cmdKey) {
                AdjustMenus();
                menuChoice = MenuKey(gEvent.message);
                if (HiWord(menuChoice) != 0) {
                    if (HiWord(menuChoice) == kFileMenu && LoWord(menuChoice) == kQuitItem)
                        gQuit = 1;
                } else {
                    MainScreenKey(gEvent.message & charCodeMask, gEvent.message, gEvent.modifiers);
                }
            } else {
                MainScreenKey(gEvent.message & charCodeMask, gEvent.message, gEvent.modifiers);
            }
            break;
        case updateEvt:
            SWSetPortToWindow(gSpriteWorld);
            BeginUpdate((WindowRef)gWind);
            MainScreenAnimDraw();
            MainScreenUpdate(kUpdateWindow);
            EndUpdate((WindowRef)gWind);
            break;
#if TARGET_API_MAC_OS8
        case diskEvt:
            if (HiWord(gEvent.message)) {
                diskPt.v = diskPt.h = 100;
                DILoad();
                DIBadMount(diskPt, gEvent.message);
                DIUnload();
            }
            break;
#endif
        case osEvt:
            if (gEvent.message & ((int32_t)suspendResumeMessage << 24)) {
                if (gEvent.message & resumeFlag) {
                    MainScreenActivate(true);
                    InvalWindowPortRect((WindowRef)gWind);
                    SwitchedIn(&gEvent);
                } else {
                    MainScreenActivate(false);
                    InitCursor();
                    cursorHidden = 0;
                    ShowTheCursor();
                    SwitchedOut(&gEvent);
                }
            }
            break;
        }
#else
        if (sleep != 0) {
            LastTick = ReadTick();
            WaitTicks(sleep);
        }

        key = KeyboardGet();
        upper = toupper(key);
        buttons = MouseReadButtons();
        MainScreenIdle();
        if (buttons != 0) {
            animCut = 0;
            MouseClicked = 0;
            for (i = 0; i < kMainSlides; i++) {
                if (slideIndex[i] < kAnimDone) {
                    slideIndex[i] = kAnimDone;
                    animCut = 1;
                }
            }
            SWSetPortToWindow(gSpriteWorld);
            MouseReadAbs(&mouseH, &mouseV);
            if (animCut) {
                SetupInterfaceBackground();
                MainScreenAnimDraw();
                MainScreenUpdate(kUpdateWindow);
            } else {
                MainScreenAnimDraw();
                MainScreenUpdate(kUpdateWorkArea);
                ScreenEndScene();
            }
#if NOVA_VER <= 10006
            choice = TrackMainScreenButtons(mouseH, mouseV);
            MainScreenChoice(choice);
#else
            where.h = mouseH;
            where.v = mouseV;
            MainScreenChoice(TrackMainScreenButtons(where));
#endif
        } else if (key != 0) {
#if NOVA_VER <= 10006
            MainScreenKey(upper);
#else
            MainScreenKey(upper, 0, 0);
#endif
        }

        if (gNeedUpdateFlag != 0) {
            MainScreenAnimDraw();
            MainScreenUpdate(kUpdateWindow);
            gNeedUpdateFlag = 0;
        }
        if (gRequestQuit != 0) {
            gRequestQuit = 0;
            if (screenFaded == 0) {
                ShowTheCursor();
#if NOVA_VER <= 10006
                GetIniIndString((char *)confirm, kRuntimeErrorStrList, kStrQuitConfirm);
                if (EVYesNoDialogCString(confirm))
#else
                GetIndString(confirm, kRuntimeErrorStrList, kStrQuitConfirm);
                if (EVYesNoDialog(confirm))
#endif
                    gQuit = 1;
            }
        }
#endif
    }

    DisposeMainScreenAnim();
    DisposeMainScreenSounds();
}

#if TARGET_OS_MAC && NOVA_VER <= 10010
/* empty on win */
#define kMainMenuBar 128
#define kAquaMenuBar 129
void SetupGameMenus(void)
{
    Handle bar;
    MenuHandle menu;
#if TARGET_API_MAC_CARBON
    int32_t response;

    Gestalt(gestaltMenuMgrAttr, &response);
    if (response & gestaltMenuMgrAquaLayoutMask)
        bar = GetNewMBar(kAquaMenuBar);
    else
        bar = GetNewMBar(kMainMenuBar);
#else

    bar = NULL;
    bar = GetNewMBar(kMainMenuBar);
#endif
    if (bar != NULL) {
        SetMenuBar(bar);
        menu = NULL;
        menu = GetMenuHandle(kAppleMenu);
        if (menu != NULL)
            AppendResMenu(menu, 'DRVR');
    }
    DrawMenuBar();
}
#elif !TARGET_OS_MAC
/* empty on Windows */
// FUNCTION: EVNOVA 0x00486ec0
void SetupGameMenus(void)
{
}
#endif

// FUNCTION: EVNOVA 0x00486ed0
// MAC: _MainScreenChoice i386 0x0001a72a ppc 0x0001e614
void MainScreenChoice(short which)
{
    Boolean confirmed;
#if NOVA_VER > 10004
    Boolean missingResource;
#endif
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    unsigned char text[256];
#endif
    unsigned char msg[256];
    short i;
    short j;
#if NOVA_VER > 10010
    AppleEvent quitEvent;
    OSErr err;
#endif

    if (which == kMainScreenNew) {
        if (gameInProgress) {
#if !TARGET_OS_MAC && NOVA_VER <= 10006
            GetIniIndString((char *)text, kRuntimeErrorStrList, kStrNewPilotConfirm);
            confirmed = EVYesNoDialogCString(text);
#else
            GetIndString(msg, kRuntimeErrorStrList, kStrNewPilotConfirm);
            confirmed = EVYesNoDialog(msg);
#endif
            MainScreenAnimDraw();
            MainScreenUpdate(kUpdateWindow);
        } else {
            confirmed = 1;
        }
        if (confirmed) {
            DoNewPilot();
            SWSetPortToWindow(gSpriteWorld);
            InvalWindowPortRect((WindowRef)gWind);
            SWHideAllSprites(gSpriteWorld);
        }
    }

    if (which == kMainScreenOpen) {
        crashlog("opening pilot file");
#if NOVA_VER <= 10004
        confirmed = OpenPilotFile();
        if (confirmed) {
#else
        confirmed = OpenPilotFile((char *)&missingResource);
        if (confirmed) {
            if (missingResource) {
                crashlog("showing missing resource warning");
                MainScreenAnimDraw();
                MainScreenUpdate(kUpdateWindow);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
                /* BUG: EVNoteAlert takes a Pascal string */
                GetIniIndString((char *)msg, kRuntimeErrorStrList, kStrMissingResource);
#else
                GetIndString(msg, kRuntimeErrorStrList, kStrMissingResource);
#endif
                EVNoteAlert(msg);
            }
#endif
            crashlog("preparing universe");
            gameInProgress = 1;
            InvalWindowPortRect((WindowRef)gWind);
            DeleteAllComputerShips(0, 1);
            PropagateMissionBitEffects();
            SetupShipsInSystem(shipData->curSystem, 1);
            HandleStellarSystemVisibility();
            CreateAsteroids();

            for (i = 0; i < kMaxSystems; i++) {
                if (systemData[i].loaded != 0 && systemData[i].exploreLevel > kSystemUnexplored)
                    ExploreNebulaeFromSystem(i);
            }

            crashlog("preparing missions");
            for (j = 0; j < kMaxActiveMissions; j++) {
                if (currentMissionObjectives[j].active != 0) {
                    if ((currentMissions[j].flags & kMissionInfiniteAuxShips) != 0)
                        currentMissions[j].auxShipsLeft = currentMissions[j].auxShipCount;
                    if (currentMissions[j].auxShipsLeft > 0) {
                        currentMissions[j].auxShipDelay = RollAuxShipDelay();
                        currentMissions[j].auxShipsSpawned = 0;
                    }
                }
            }

            onPlanet = 0;
            killShots = killBoxes = killExplods = killSmoke = killAsteroids = 1;
            missionSoundID = -1;
            SWHideAllSprites(gSpriteWorld);
            crashlog("finished opening pilot file");
        }
    }

    if (which == kMainScreenQuit) {
        Delay(15, &tix);
        gQuit = 1;
#if NOVA_VER > 10010
        err = MoreAECreateAppleEventSelfTarget(kCoreEventClass, kAEQuitApplication, &quitEvent);
        if (err != noErr)
            ExitToShell();
        AESendMessage(&quitEvent, NULL, kAENoReply, kNoTimeOut);
#endif
    }

    if (which == kMainScreenEnter) {
        if (gameInProgress) {
            if (!IsDying(shipData)) {
#if NOVA_VER > 10010
                FlushKeys();
#endif
                EnterGameFromMainScreen();
            } else {
                PlaySound(beepSnd[kBeepDenied], 10, gSoundVolume, gSoundVolume);
                MainScreenAnimDraw();
                MainScreenUpdate(kUpdateWindow);
            }
        } else {
            PlaySound(beepSnd[kBeepDenied], 10, gSoundVolume, gSoundVolume);
            MainScreenAnimDraw();
            MainScreenUpdate(kUpdateWindow);
        }
    }

    if (which == kMainScreenPrefs) {
        DoPrefsDialog();
        SWSetPortToWindow(gSpriteWorld);
        MainScreenAnimDraw();
        MainScreenUpdate(kUpdateWindow);
        SWSetPortToWindow(gSpriteWorld);
        InvalWindowPortRect((WindowRef)gWind);
        AdjustSoundVolume();
    }

    if (which == kMainScreenAbout || which == 6) { /* no button is 6 */
        DoAboutBox();
        SWSetPortToWindow(gSpriteWorld);
        MainScreenAnimDraw();
        MainScreenUpdate(kUpdateWindow);
        SWSetPortToWindow(gSpriteWorld);
        InvalWindowPortRect((WindowRef)gWind);
    }

    if (!gQuit) {
        MainScreenAnimDraw();
        MainScreenUpdate(kUpdateWindow);
    }
    RT3_Idle();
}

#if TARGET_OS_MAC
// MAC: _MainScreenMouse i386 0x0001aced ppc 0x0001ec14
void MainScreenMouse(EventRecord *event)
{
    Rect dragBounds;
    WindowPtr window;
    Point where;
    BitMap screenBits;
    Str255 prompt;
    short i;
    Boolean animCut;
    short button;
    short part;
    short modifiers;
    int32_t when;

    where = event->where;
    when = event->when;
    modifiers = event->modifiers;
    part = FindWindow(where, &window);
    switch (part) {
    case inDesk:
        SysBeep(1);
        break;
    case inDrag:
        if (window == (WindowPtr)gWind) {
            if (useLegacyRenderingPipeline) {
                GetWindowDragBounds(&dragBounds, event->where);
                if (dragBounds.right <= dragBounds.left || dragBounds.bottom <= dragBounds.top)
                    break;
                DragWindow(window, event->where, &dragBounds);
            } else {
                DragWindow(window, event->where, NULL);
            }
            ForceWindowOnscreen();
            SWWindowMoved(gSpriteWorld);
        } else {
            if (useLegacyRenderingPipeline) {
#if !TARGET_API_MAC_CARBON
                DragWindow(window, event->where, &qd.screenBits.bounds);
#else
                GetQDGlobalsScreenBits(&screenBits);
                DragWindow(window, event->where, &screenBits.bounds);
#endif
            } else {
                DragWindow(window, event->where, NULL);
            }
            ForceWindowOnscreen();
        }
        break;
    case inMenuBar:
        InitCursor();
        cursorHidden = 0;
        ShowTheCursor();
        AdjustMenus();
        DoMenuClick(MenuSelect(event->where));
        break;
#if !TARGET_API_MAC_CARBON
    case inSysWindow:
        SystemClick(event, window);
        break;
#endif
    case inContent:
        animCut = 0;
        for (i = 0; i < kMainSlides; i++) {
            if (slideIndex[i] < kAnimDone) {
                slideIndex[i] = kAnimDone;
                animCut = 1;
            }
        }
        SWSetPortToWindow(gSpriteWorld);
        GlobalToLocal(&where);
        if (animCut) {
            SetupInterfaceBackground();
            MainScreenAnimDraw();
            MainScreenUpdate(kUpdateWindow);
        } else {
            MainScreenAnimDraw();
            MainScreenUpdate(kUpdateWorkArea);
        }
        button = TrackMainScreenButtons(where);
        MainScreenChoice(button);
        break;
    case inGoAway:
        if ((FrontWindow)() == (WindowRef)gWind) { /* the Toolbox's own */
            ShowTheCursor();
            GetIndString(prompt, kRuntimeErrorStrList, kStrQuitConfirm);
            if (EVYesNoDialog(prompt))
                gQuit = 1;
        }
        break;
    }
}
#endif

// FUNCTION: EVNOVA 0x004872a0
// MAC: _MainScreenKey i386 0x0001aba0 ppc 0x0001eabc
#if TARGET_OS_MAC
void MainScreenKey(char key, unsigned char code, short modifiers)
#elif NOVA_VER <= 10006
void MainScreenKey(char key)
#else
void MainScreenKey(char key, int32_t code, int32_t modifiers)
#endif
{
    key = tolower(key);
    if (key == 'n') {
        PlayMainScreenClickSound();
        MainScreenChoice(kMainScreenNew);
    }
    if (key == 'o') {
        if (KeyCheck(SC_S) == 0 && KeyCheck(SC_L) == 0) {
            PlayMainScreenClickSound();
            MainScreenChoice(kMainScreenOpen);
        }
    }
    if (key == 'q') {
        PlayMainScreenClickSound();
        MainScreenChoice(kMainScreenQuit);
    }
    if (key == 'e') {
#if NOVA_VER > 10010
        do
            QuickKeyCheckHandler();
        while (QuickKeyCheck(SC_E));
#endif
        PlayMainScreenClickSound();
        MainScreenChoice(kMainScreenEnter);
    }
    if (key == 'p') {
        PlayMainScreenClickSound();
        MainScreenChoice(kMainScreenPrefs);
    }
    if (key == 'a') {
        PlayMainScreenClickSound();
        MainScreenChoice(kMainScreenAbout);
    }
    if (key == 'x') {
        PlayMainScreenClickSound();
        mainScreenBackgroundDirty = 1;
        LoadDescription(briefingTextPtr, kCreditsTextID);
        MungeBriefing(0, -1);
        strcpy(textShowString, briefingTextPtr);
        ShowTextDialog(0, 0, 1);
        mainScreenBackgroundDirty = 1;
    }
}

// FUNCTION: EVNOVA 0x004873b0
// MAC: _MainScreenUpdate i386 0x00017c0d ppc 0x0001b8e8
void MainScreenUpdate(short which)
{
    unsigned char text[256];
    Rect box;
    Rect dst;
    Boolean shown[kMainButtons];
    short i;
    short y;
    short leftX;
    short rightX;
    RGBColor *valueColor;
    RGBColor *labelColor;

    if (mainScreenBackgroundDirty != 0) {
        SetupInterfaceBackground();
        MainScreenAnimDraw();
        mainScreenBackgroundDirty = 0;
    }
    SetGWorldContainer(&loadPort);
    SWSetPortToWorkArea(gSpriteWorld);
    ForeColor(blackColor);
    if (which == kUpdateSlides) {
        CopyBits(GWorldContainerBits(&loadPort),
                 GetPortBitMapForCopyBits(gSpriteWorld->workFrameP->framePort),
                 &rolloverDestRect, &rolloverDestRect, srcCopy, NULL);
        for (i = 0; i < kMainSlides; i++) {
            if (slidePort[i].world != NULL && slideIndex[i] < slideFrameCount[i]) {
                CopyBits(GWorldContainerBits(&loadPort),
                         GetPortBitMapForCopyBits(
                             gSpriteWorld->workFrameP->framePort),
                         &slideDestRect[i], &slideDestRect[i], srcCopy, NULL);
            }
        }
    } else {
        CopyBits(GWorldContainerBits(&loadPort),
                 GetPortBitMapForCopyBits(gSpriteWorld->workFrameP->framePort),
                 &gSpriteWorld->workFrameP->frameRect,
                 &gSpriteWorld->workFrameP->frameRect, srcCopy, NULL);
    }
    /* unused: box is set again before it is read */
    SetRect(&box, standardPicRect.left + 277, standardPicRect.top + 266,
            standardPicRect.left + 369, standardPicRect.top + 446);
    leftX = 190;
    rightX = 120;
    y = 250;
    valueColor = &menuTextColor[0];
    labelColor = &menuTextColor[1];
    TextFont(menuFontID);
    TextSize(menuTextSize);
    if (creatingPilotFile != 0) {
        y = 310;
        RGBForeColor(labelColor);
        GetIndString(text, kGameStrList, kStrCreatingPilot);
        DrawCenteredText(text, mainMenuCenter.h - 150,
                         mainMenuCenter.h + 150,
                         mainMenuCenter.v + y);
    } else {
        if (gameInProgress) {
            if (!IsDying(shipData)) {
                MoveTo(mainMenuCenter.h - leftX, mainMenuCenter.v + y);
                RGBForeColor(labelColor);
                DrawIndString(kGameStrList, kStrPilotName);
                MoveTo(mainMenuCenter.h - leftX + 5, mainMenuCenter.v + y + 12);
                RGBForeColor(valueColor);
                DrawString(playerName);
                MoveTo(mainMenuCenter.h - leftX, mainMenuCenter.v + y + 36);
                RGBForeColor(labelColor);
                DrawIndString(kGameStrList, kStrShipName);
                MoveTo(mainMenuCenter.h - leftX + 5, mainMenuCenter.v + y + 48);
                RGBForeColor(valueColor);
                DrawString(shipName);
                MoveTo(mainMenuCenter.h - leftX, mainMenuCenter.v + y + 72);
                RGBForeColor(labelColor);
                DrawIndString(kGameStrList, kStrShipClass);
                MoveTo(mainMenuCenter.h - leftX + 5, mainMenuCenter.v + y + 84);
                RGBForeColor(valueColor);
                DrawString(shipClass[shipData->type].name);
                MoveTo(mainMenuCenter.h - leftX + 5, mainMenuCenter.v + y + 96);
                RGBForeColor(valueColor);
                DrawString(shipClass[shipData->type].subtitle);
                RGBForeColor(labelColor);
                MoveTo(mainMenuCenter.h + rightX, mainMenuCenter.v + y);
                DrawIndString(kGameStrList, kStrLegalStatusIn);
                MoveTo(mainMenuCenter.h + rightX + 5, mainMenuCenter.v + y + 12);
                DrawIndString(kGameStrList, kStrCurrentSystemEnd);
                MoveTo(mainMenuCenter.h + rightX + 5, mainMenuCenter.v + y + 24);
                RGBForeColor(valueColor);
                if (SystemIsInhabited(shipData->curSystem))
                    DrawLegalStatusString(shipData->curSystem);
                else
                    DrawIndString(kGameStrList, kStrNA);
                MoveTo(mainMenuCenter.h + rightX, mainMenuCenter.v + y + 48);
                RGBForeColor(labelColor);
                DrawIndString(kGameStrList, kStrCombatRating);
                MoveTo(mainMenuCenter.h + rightX + 5, mainMenuCenter.v + y + 60);
                RGBForeColor(valueColor);
                DrawCombatRatingString();
                MoveTo(mainMenuCenter.h + rightX, mainMenuCenter.v + y + 84);
                RGBForeColor(labelColor);
                DrawIndString(kGameStrList, kStrCurrentDate);
                MoveTo(mainMenuCenter.h + rightX + 5, mainMenuCenter.v + y + 96);
                RGBForeColor(valueColor);
                DateToMedString(gameTime, (char *)text);
                DrawCText(text);
                ForeColor(blackColor);
#if NOVA_VER > 10000
                i = shipClass[shipData->type].targetPictID;
#else
                i = shipClass[shipData->type].spriteIndex;
#endif
                if (targetInfoPic[i] != NULL) {
                    SWSetPortToBackground(gSpriteWorld);
                    ForeColor(blackColor);
                    QDGetPictureBounds(targetInfoPic[i], &box);
                    OffsetRect(&box, -box.left, -box.top);
                    OffsetRect(&box,
                               mainMenuCenter.h - (box.right - box.left) / 2,
                               mainMenuCenter.v + 280);
                    DrawPicHandle(targetInfoPic[i], &box);
                    SWSetPortToWorkArea(gSpriteWorld);
                    ForeColor(blackColor);
                    CopyBits(GetPortBitMapForCopyBits(
                                 gSpriteWorld->backFrameP->framePort),
                             GetPortBitMapForCopyBits(
                                 gSpriteWorld->workFrameP->framePort),
                             &box, &box, addOver, NULL);
                }
            } else {
                RGBForeColor(labelColor);
                y = 310;
                if (playerName[1] == 'K' && playerName[2] == 'e' &&
                    playerName[3] == 'n' && playerName[4] == 'n' &&
                    playerName[5] == 'y') {
                    DrawLiteralCentered("Oh my God! They killed Kenny!",
                                        mainMenuCenter.h - 150,
                                        mainMenuCenter.h + 150,
                                        mainMenuCenter.v + y);
                } else {
                    pstrcpy(text, playerName);
                    PtoCstr(text);
                    strcat((char *)text, " ");
                    StrcatIndCString((char *)text, kGameStrList, kStrHasBeenKilled);
                    CtoPstr((char *)text);
                    DrawCenteredText(text, mainMenuCenter.h - 150,
                                     mainMenuCenter.h + 150,
                                     mainMenuCenter.v + y);
                }
            }
        } else if (slideIndex[2] >= slideFrameCount[2]) {
            y = 310;
            RGBForeColor(labelColor);
            GetIndString(text, kGameStrList, kStrNoPilotLoaded);
            DrawCenteredText(text, mainMenuCenter.h - 150,
                             mainMenuCenter.h + 150,
                             mainMenuCenter.v + y);
        }
    }

    if (slideIndex[0] >= slideFrameCount[0])
        shown[0] = shown[3] = 1;
    else
        shown[0] = shown[3] = 0;
    if (slideIndex[1] >= slideFrameCount[1])
        shown[1] = shown[4] = 1;
    else
        shown[1] = shown[4] = 0;
    if (slideIndex[2] >= slideFrameCount[2])
        shown[2] = shown[5] = 1;
    else
        shown[2] = shown[5] = 0;

    for (i = 0; i < kMainButtons; i++) {
        if (menuButtonSprite[i] != NULL && shown[i] != 0) {
            box = menuButtonSprite[i]->frameArray[0]->frameRect;
            OffsetRect(&box, menuTopCorner.h + menuButtonPos[i].h,
                       menuTopCorner.v + menuButtonPos[i].v);
            SWSetSpriteLocation(menuButtonSprite[i],
                         menuTopCorner.h + menuButtonPos[i].h,
                         menuTopCorner.v + menuButtonPos[i].v);
            BlitPixieRLEDrawProc(
                menuButtonSprite[i]->frameArray[0],
                gSpriteWorld->workFrameP, &box, &box);
        }
    }
    ForeColor(blackColor);
    SWSetPortToWindow(gSpriteWorld);
    ForeColor(blackColor);
    /* BUG: the same six buttons into the same frame a second time */
    for (i = 0; i < kMainButtons; i++) {
        if (menuButtonSprite[i] != NULL && shown[i] != 0) {
            box = menuButtonSprite[i]->frameArray[0]->frameRect;
            OffsetRect(&box, menuTopCorner.h + menuButtonPos[i].h,
                       menuTopCorner.v + menuButtonPos[i].v);
            SWSetSpriteLocation(menuButtonSprite[i],
                         menuTopCorner.h + menuButtonPos[i].h,
                         menuTopCorner.v + menuButtonPos[i].v);
            BlitPixieRLEDrawProc(
                menuButtonSprite[i]->frameArray[0],
                gSpriteWorld->workFrameP, &box, &box);
        }
    }
#if TARGET_OS_MAC
    if (!useLegacyRenderingPipeline)
        ForeColor(blackColor);
#endif
    MainScreenRolloverDraw();
    if (which == kUpdateWindow) {
        CopyBits(GetPortBitMapForCopyBits(
                     gSpriteWorld->workFrameP->framePort),
                 GetPortBitMapForCopyBits(GetCWindowGrafPort((WindowRef)gWind)),
                 &gSpriteWorld->workFrameP->frameRect,
                 &gSpriteWorld->workFrameP->frameRect, srcCopy, NULL);
        /* and the status bar */
        box = loadPort.bounds;
#ifdef CEFIX /* F14.15 */
        box.left = box.right - ceStatusBarWidth;
#else
        box.left = box.right - kStatusBarWidth;
#endif
        CopyRect(&dst, GetCWindowPortRect((WindowRef)gWind));
#ifdef CEFIX /* F14.16 */
        dst.left = dst.right - ceStatusBarWidth;
#else
        dst.left = dst.right - kStatusBarWidth;
#endif
        CopyBits(GWorldContainerBits(&loadPort),
                 GetPortBitMapForCopyBits(GetCWindowGrafPort((WindowRef)gWind)),
                 &box, &dst, srcCopy, NULL);
#if TARGET_OS_MAC
        QDFlushPortBuffer(GetCWindowGrafPort(gWind), NULL);
#elif NOVA_VER <= 10006
        ScreenEndScene();
#endif
    }
}

#define kUpgradePrompt  51
#define kUrlIndex       6
#define kPollTimeout    5
#define kHotStripHeight 20
#define kBarHeight      30

#if TARGET_OS_MAC
// MAC: _MainScreenActivate i386 0x000193ea ppc 0x0001d0cc
void MainScreenActivate(Boolean activate)
{
#if NOVA_VER > 10010
    if (gWind == NULL)
        return;
#endif
    inBackground = !activate;
    if (activate) {
        InitCursor();
        cursorHidden = 0;
        ShowTheCursor();
        SWSetPortToWindow(gSpriteWorld);
        if (!settings.windowed) {
            HideTheMenuBar();
            mBarHidden = 1;
            ShowWindow((WindowRef)gWind);
        }
        SelectWindow((WindowRef)gWind);
        SWSetPortToWindow(gSpriteWorld);
        InvalWindowPortRect((WindowRef)gWind);
        MainScreenAnimDraw();
        if (useLegacyRenderingPipeline)
            MainScreenUpdate(kUpdateWindow);
        if (!regNoticeShown) {
            regNoticeShown = 1;
            if (!RT3_IsRegistered()) {
#if NOVA_VER > 10010
                ASWReg_ShowDialogWithOptions(true, true);
#elif NOVA_VER <= 10006
                RT3_DisplayNotice(0);
#else
                RT3_DisplayNotice(0, 0);
#endif
                if (useLegacyRenderingPipeline)
                    MainScreenUpdate(kUpdateWindow);
            }
        }
    } else if (!settings.windowed) {
        ShowTheMenuBar();
        HideWindow((WindowRef)gWind);
    }
}
#endif

// FUNCTION: EVNOVA 0x00488080
// MAC: _MainScreenIdle i386 0x00018ae8 ppc 0x0001c6f0
void MainScreenIdle(void)
{
#if NOVA_VER <= 10010
    Rect strip;
    Point mouse;
#if NOVA_VER > 10000
    void *reply = NULL;
    char *latest;
    Boolean wanted;
    unsigned char text[256];
#endif
#if NOVA_VER > 10000 && NOVA_VER <= 10008
    Boolean reggieSuccess = 0;
#endif

#if NOVA_VER > 10000 && !TARGET_CPU_68K
#if NOVA_VER <= 10008
    if (reggieConn != NULL && reggieVersion[0] == 0 &&
#else
    if (reggieStarted != 0 && reggieVersion[0] == 0 &&
#endif
        slideIndex[2] >= kAnimDone && inBackground == 0) {
#if NOVA_VER <= 10008
#if !TARGET_OS_MAC
        reply = ReggieVersionCheck(reggieConn, "EV Nova PC");
#else
        reply = ReggieVersionCheck(reggieConn, "EV Nova");
#endif
#else
#if TARGET_OS_MAC
        GetIndString(text, kFilenameStrList, kStrVersionURL);
        PtoCstr(text);
#else
        strcpy((char *)text, "EV Nova PC");
#endif
        reply = ReggieVersionCheck(0, (char *)text);
#endif
        if (reply != NULL) {
            latest = HashLookup(reply, "$VERSION", 0);
            if (latest != NULL) {
                crashlog_print("latest version is ");
                crashlog_print(latest);
                crashlog_print("\n");
                strcpy(reggieVersion, latest);
#if NOVA_VER <= 10008
                ReggieDispose(reggieConn, 1);
                reggieConn = NULL;
                reggieSuccess = 1;
#else
                reggieSuccess = 1;
                reggieStarted = 0;
#endif
                if (strcmp(reggieVersion, kGameVersion) > 0) {
#if !TARGET_OS_MAC && NOVA_VER <= 10006
                    GetIniIndString((char *)text, kRuntimeErrorStrList, kUpgradePrompt);
                    wanted = EVYesNoDialogCString(text);
                    MainScreenUpdate(kUpdateWindow);
                    if (wanted) {
                        char url[256];

                        GetIniIndString(url, kFilenameStrList, kUrlIndex);
                        IT_OpenBrowser(url);
                    }
#else
                    GetIndString(text, kRuntimeErrorStrList, kUpgradePrompt);
                    wanted = EVYesNoDialog(text);
                    MainScreenUpdate(kUpdateWindow);
                    if (wanted) {
                        GetIndString(text, kFilenameStrList, kUrlIndex);
                        PtoCstr(text);
                        IT_OpenBrowser((char *)text);
                    }
#endif
                }
            }
        }
#if NOVA_VER > 10006
        else {
            crashlog("reggie version check returned nil");
        }
#endif
        if (!reggieSuccess) {
            if ((unsigned int)(TimerGetSeconds() - reggieStarted) > kPollTimeout) {
                crashlog("timeout contacting version server");
#if NOVA_VER <= 10008
                ReggieDispose(reggieConn, 1);
                reggieConn = NULL;
#else
                reggieStarted = 0;
#endif
            }
        }
    }
#endif
    HandleIntroMusic(0);
#endif
    MainScreenAnimIdle();
#if NOVA_VER <= 10010
#if !TARGET_API_MAC_CARBON
    CopyRect(&strip, GetCWindowPortRect((WindowRef)gWind));
    strip.bottom = strip.top + kHotStripHeight;
    GetGlobalMouse(&mouse);
    if (PtInRectPoint(mouse, &strip)) {
#else
    GetMouse(&mouse);
    if (!PtInRectPoint(mouse, &screenMinusDockRect)) {
#endif
        if (mBarHidden != 0) {
            ShowTheMenuBar();
            InvalWindowPortRect((WindowRef)gWind);
            mBarHidden = 0;
        }
    } else if (mBarHidden == 0 && inBackground == 0 &&
               settings.windowed == 0) {
        HideTheMenuBar();
        InvalWindowPortRect((WindowRef)gWind);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
        SetPort(GetCWindowGrafPort((WindowRef)gWind));
#else
        SetPortWindowPort((WindowRef)gWind);
#endif
        ForeColor(blackColor);
        CopyRect(&strip, GetCWindowPortRect((WindowRef)gWind));
        strip.bottom = strip.top + kBarHeight;
        PaintRect(&strip);
        mBarHidden = 1;
    }
#endif
}

#define kInterfacePictID    8000
#define kMinFullHeight      768
#define kMinFullWidth       640
#define kSmallScreenNudge   60
#define kMenuHalfWidth      512
#define kMenuHalfHeight     384

#if TARGET_OS_MAC
/* empty, unused */
// MAC: _MainScreenClose i386 0x00016313 ppc 0x0001a0ac
void MainScreenClose(void)
{
}

/* empty, unused */
// MAC: _MainScreenClobber i386 0x00016318 ppc 0x0001a0b0
void MainScreenClobber(void)
{
}

// MAC: _DoMenuClick i386 0x00019c49 ppc 0x0001d8f8
void DoMenuClick(int32_t menuChoice)
{
    short menu;
    short item;
#if !TARGET_API_MAC_CARBON
    Str255 name;
#endif

    menu = HiWord(menuChoice);
    item = LoWord(menuChoice);
    if (menu == kAppleMenu) {
        if (item == kAboutItem)
            DoAboutBox();
#if !TARGET_API_MAC_CARBON
        else {
            GetMenuItemText(GetMenuHandle(kAppleMenu), item, name);
            OpenDeskAcc(name);
        }
#endif
    } else if (menu == kFileMenu) {
        if (item == kQuitItem)
            gQuit = 1;
    } else if (menu == kEditMenu) {
        if (item == kPrefsItem && gameLoaded)
            DoPrefsDialog();
    }
    HiliteMenu(0);
}
#endif

// FUNCTION: EVNOVA 0x00488380
// MAC: _SetupInterfaceBackground i386 0x0001631d ppc 0x0001a0b4
void SetupInterfaceBackground(void)
{
    PicHandle pic;

    SetGWorldContainer(&loadPort);
    ForeColor(blackColor);
    pic = GetPicture(kInterfacePictID);
    if (pic != 0) {
        interfacePicRect = loadPort.bounds;
        CenterPict(pic, &interfacePicRect);
        if (loadPort.bounds.bottom - loadPort.bounds.top < kMinFullHeight)
            OffsetRect(&interfacePicRect, 0, -kSmallScreenNudge);
        if (loadPort.bounds.right - loadPort.bounds.left <= kMinFullWidth)
            OffsetRect(&interfacePicRect, -kSmallScreenNudge, 0);
        mainMenuCenter.h = (interfacePicRect.left + interfacePicRect.right) / 2;
        mainMenuCenter.v = (interfacePicRect.top + interfacePicRect.bottom) / 2;
        menuTopCorner.h = mainMenuCenter.h - kMenuHalfWidth;
        menuTopCorner.v = mainMenuCenter.v - kMenuHalfHeight;
        ForeColor(blackColor);
        PaintRect(&loadPort.bounds);
        DrawPicHandle(pic, &interfacePicRect);
#ifdef CEFIX /* F28.01 */
        CE_DrawVersion();
#endif
        QDReleaseResource(pic);
    }
    SWSetPortToWindow(gSpriteWorld);
}

#define kItemRestartNote 3 /* a changed setting counts at the next start */
#define kItemMemoryText  19
#define kStrNeedsMore    11 /* "Nova needs another" N "megs" "to run properly." */
#define kStrMeg          12
#define kStrMegs         13
#define kStrToRun        14
#define kStrEnoughMemory 15
#define kStrRestartNote  16
#define kBytesPerMB     1000000
#define kMemorySlack    (10 * kBytesPerMB)

// FUNCTION: EVNOVA 0x004884f0
#if NOVA_VER <= 10010
void PrefsDialogUpdate(void)
{
    Rect box;

    SetDialogGWorld(prefsDialog);
    GetDialogItem(prefsDialog, kItemMemoryText, NULL, NULL, &box);
    RGBForeColor(&rgbBlack);
    EraseRect(&box);
    MoveTo(box.left, box.bottom - 10);
    if (gameLoaded != 0 || gWind == NULL) {
        TextFont(0);
        TextSize(12);
        DrawIndString(kGameStrList, kStrPreferences);
    } else {
        TextFont(smallTextFont);
        TextSize(smallTextSize);
    }
    PenSize(1, 1);
    MoveTo(box.left, box.bottom);
    LineTo(box.right, box.bottom);
    TextFont(smallTextFont);
    TextSize(smallTextSize);
    if (majorPrefsChange != 0 && gWind != NULL) {
        GetDialogItem(prefsDialog, kItemRestartNote, NULL, NULL, &box);
        EraseRect(&box);
        MoveTo(box.left, box.bottom - 5);
        DrawIniIndString(kRuntimeErrorStrList, kStrRestartNote);
    }
}
#endif

#define kPrefsDlogID       4003
#define kMusicVolStrList   136
#if !TARGET_OS_MAC && NOVA_VER <= 10006
#define kGammaStrList      138
#else
#define kGammaStrList      139
#endif
#define kMaxMusicVol       8
#define kBeepPriority      1

#define kItemDone            1
#define kItemYieldEvents     2
#define kItemMusicVolText    5
#define kItemMusicDown       6
#define kItemMusicUp         7
#define kItemMusic           8
#define kItemMovies          9
#define kItemDebris          10
#define kItemWindowed        11
#define kItemShipAnimations  12
#define kItemEngineGlows     13
#define kItemRunningLights   14
#define kItemWeaponGlows     15
#define kItemKeys            16
#define kItemParallaxStars   18
#define kItemAmbientSounds   20
#define kItemHyperGamma      21
#define kItemVersionCheck    22
#define kItemGammaText       24
#define kItemGammaDown       25
#define kItemGammaUp         26

// FUNCTION: EVNOVA 0x00488650
// MAC: _DoPrefsDialog i386 0x00016459 ppc 0x0001a1ec
#if NOVA_VER > 10010
void DoPrefsDialog(void)
{
    CERunPrefsDialog();
}
#else
#define SetCheckBox(number, on) \
    { \
        GetDialogItemHandle(prefsDialog, number, &itemType, &item, &box); \
        ctl = (ControlRef)item; \
        if (on) \
            SetControlValue(ctl, 1); \
        else \
            SetControlValue(ctl, 0); \
    }
#define ToggleCheckBoxIfHit(number, on) \
    { \
        if (itemHit == (number)) { \
            on = !on; \
            RedrawDialog(prefsDialog); \
        } \
    }

void DoPrefsDialog(void)
{
#if TARGET_OS_MAC
    GDHandle device;
    PixMapHandle pixMap;
    short height;
#endif
    Settings saved;
    Rect box;
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    char gammaText[256];
#endif
    short itemHit;
    Str255 volText;
    Handle item;
    DialogItemType itemType;
    ControlRef ctl;
    Boolean done;
#if TARGET_OS_MAC
    int32_t baseSize;
    int32_t engineGlowSize;
    int32_t lightsSize;
    int32_t weaponGlowSize;
    int32_t needed;
    int32_t size;
#endif

#if TARGET_OS_MAC || NOVA_VER > 10006
    prefsDialog = NULL;
#endif
    prefsDialog = GetNewDialog(kPrefsDlogID, PrefsDialogUpdate, NULL);
    if (prefsDialog == NULL)
        return;

    if (gWind != NULL)
        CenterWindow(FrontWindow(prefsDialog), gWind);
    ShowMacWindow(FrontWindow(prefsDialog));
    SelectWindow(FrontWindow(prefsDialog));
    SetDialogGWorld(prefsDialog);
    RedrawDialog(prefsDialog);
    FrameDefaultButton(prefsDialog, 1);

    saved = settings;
    done = 0;
#if TARGET_OS_MAC
    PreflightMemoryUsage(&baseSize, &engineGlowSize, &lightsSize, &weaponGlowSize);
    device = GetMainDevice();
    pixMap = (*device)->gdPMap;
    height = (*pixMap)->bounds.bottom - (*pixMap)->bounds.top;
#else
    GetDialogItemHandle(prefsDialog, kItemYieldEvents, NULL, &item, &box);
    DisableControl((ControlRef)item);
    GetDialogItemHandle(prefsDialog, kItemHyperGamma, NULL, &item, &box);
#ifndef CEFIX /* F22.04 */
    DisableControl((ControlRef)item);
#endif
#endif

    do {
        SetDialogGWorld(prefsDialog);
        TextFont(smallTextFont);
        TextSize(smallTextSize);
        ForeColor(blackColor);

        GetDialogItemHandle(prefsDialog, kItemYieldEvents, &itemType, &item, &box);
        ctl = (ControlRef)item;
        if (gSystemVersion >= kMacOSXSystemVersion) {
            SetControlValue(ctl, 1);
#if TARGET_OS_MAC
            HiliteControl(ctl, kControlInactivePart);
#endif
        } else if (settings.yieldEvents != 0) {
            SetControlValue(ctl, 1);
        } else {
            SetControlValue(ctl, 0);
        }

#if NOVA_VER <= 10001
#if NOVA_VER > 10000
        if (height < 600 && settings.windowed == 0) {
#else
        if (height < 600) {
#endif
            GetDialogItem(prefsDialog, kItemWindowed, &itemType, &item, &box);
            ctl = (ControlRef)item;
            SetControlValue(ctl, 0);
            HiliteControl(ctl, kControlInactivePart);
        }
#endif
#if NOVA_VER > 10000
        if (settings.windowed != 0 && gameLoaded != 0) {
            /* BUG: win 1.0.6 does not fetch the handle here, so this clears the full-screen box */
            GetDialogItemRect(prefsDialog, kItemHyperGamma, &itemType, &item, &box);
            ctl = (ControlRef)item;
            SetControlValue(ctl, 0);
#if TARGET_OS_MAC
            HiliteControl(ctl, kControlInactivePart);
#endif
        }
#endif

#if TARGET_CPU_68K && NOVA_VER > 10000
        GetDialogItem(prefsDialog, kItemVersionCheck, &itemType, &item, &box);
        ctl = (ControlRef)item;
        HideControl(ctl);
#endif

        SetCheckBox(kItemMusic, settings.introMusic != 0);
        GetDialogItemHandle(prefsDialog, kItemWindowed, &itemType, &item, &box);
        ctl = (ControlRef)item;
#ifdef CEFIX /* F04.01 */
        ceRunInAWindow = CE_IsWindowed();
        SetControlValue(ctl, ceRunInAWindow);
#else
        if (settings.windowedPending != 0)
            SetControlValue(ctl, 1);
        else
            SetControlValue(ctl, 0);
#endif
#if NOVA_VER <= 10003
        if (mainWindRect.right - mainWindRect.left < 800)
            HiliteControl(ctl, kControlInactivePart);
#endif
        SetCheckBox(kItemMovies, settings.noMovies == 0);
        SetCheckBox(kItemDebris, settings.noSmokeTrails == 0);
        SetCheckBox(kItemShipAnimations, settings.shipAnimations != 0);
        SetCheckBox(kItemEngineGlows, settings.engineGlows != 0);
        SetCheckBox(kItemRunningLights, settings.runningLights != 0);
        SetCheckBox(kItemWeaponGlows, settings.weaponEffects != 0);
        SetCheckBox(kItemParallaxStars, settings.parallaxStars != 0);
        SetCheckBox(kItemAmbientSounds, settings.ambientSounds != 0);
#if NOVA_VER > 10000
        SetCheckBox(kItemHyperGamma, settings.noHyperGamma == 0);
#if !TARGET_CPU_68K
        SetCheckBox(kItemVersionCheck, settings.noVersionCheck == 0);
#endif
#endif
        GetDialogItemHandle(prefsDialog, kItemMusicVolText, &itemType, &item, &box);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
        if (settings.volume >= 0 && settings.volume <= kMaxMusicVol) {
            GetIniIndString((char *)volText, kMusicVolStrList, settings.volume + 1);
            SetControlText((ControlRef)item, (char *)volText);
        } else {
            SetControlText((ControlRef)item, "???");
        }
#else
        if (settings.volume >= 0 && settings.volume <= kMaxMusicVol) {
            GetIndString(volText, kMusicVolStrList, settings.volume + 1);
            SetDialogItemText(item, volText);
        } else {
            SetDialogItemText(item, "\p???");
        }
#endif

#if !TARGET_OS_MAC
        GetDialogItemHandle(prefsDialog, kItemGammaText, NULL, &item, &box);
#if NOVA_VER <= 10006
        if (settings.gamma <= kMaxGamma) {
            GetIniIndString(gammaText, kGammaStrList, settings.gamma + 1);
            SetControlText((ControlRef)item, gammaText);
        } else {
            SetControlText((ControlRef)item, "???");
        }
#else
        if (item != NULL) {
            if (settings.gamma <= kMaxGamma) {
                GetIndString(volText, kGammaStrList, settings.gamma + 1);
                SetDialogItemText(item, volText);
            } else {
                SetDialogItemText(item, "\p???");
            }
        }
#endif
#endif

        majorPrefsChange = 0;
        if (settings.windowedPending != settings.windowed)
            majorPrefsChange = 1;
        if (gameLoaded != 0) {
            if (settings.shipAnimations != saved.shipAnimations || settings.engineGlows != saved.engineGlows
                || settings.runningLights != saved.runningLights
                || settings.weaponEffects != saved.weaponEffects
#if !TARGET_OS_MAC
                || settings.gamma != saved.gamma
#endif
            )
                majorPrefsChange = 1;
        }

#if TARGET_OS_MAC
        SetDialogGWorld(prefsDialog);
        GetDialogItem(prefsDialog, kItemMemoryText, &itemType, &item, &box);
        ForeColor(blackColor);
        EraseRect(&box);
        MoveTo(box.left, box.bottom - 10);
        if (gameLoaded != 0 || gWind == NULL) {
            TextFont(0);
            TextSize(12);
            DrawIndString(kGameStrList, kStrPreferences);
        } else {
            TextFont(smallTextFont);
            TextSize(smallTextSize);
#if !TARGET_API_MAC_CARBON
            size = baseSize;
            if (settings.runningLights != 0)
                size += lightsSize;
            if (settings.engineGlows != 0)
                size += engineGlowSize;
            if (settings.weaponEffects != 0)
                size += weaponGlowSize;
            needed = size + kMemorySlack;
            if ((uint32_t)needed > startupMemoryFree) {
                needed -= startupMemoryFree;
                needed = needed / kBytesPerMB + 1;
                NumToString(needed, volText);
                DrawIndString(kRuntimeErrorStrList, kStrNeedsMore);
                DrawString("\p ");
                DrawString(volText);
                DrawString("\p ");
                if (needed == 1)
                    DrawIndString(kRuntimeErrorStrList, kStrMeg);
                else
                    DrawIndString(kRuntimeErrorStrList, kStrMegs);
                DrawString("\p ");
                DrawIndString(kRuntimeErrorStrList, kStrToRun);
            } else {
                DrawIndString(kRuntimeErrorStrList, kStrEnoughMemory);
                DrawString("\p ");
                DrawIndString(kRuntimeErrorStrList, kStrToRun);
            }
#endif
        }
        PenSize(1, 1);
        MoveTo(box.left, box.bottom);
        LineTo(box.right, box.bottom);
        TextFont(smallTextFont);
        TextSize(smallTextSize);
        if (majorPrefsChange != 0 && gWind != NULL) {
            GetDialogItem(prefsDialog, kItemRestartNote, &itemType, &item, &box);
            EraseRect(&box);
            MoveTo(box.left, box.bottom - 5);
            DrawIndString(kRuntimeErrorStrList, kStrRestartNote);
        }
#endif

        ModalDialog(NULL, &itemHit);

        if (itemHit == kItemDone) {
            SavePrefs();
            done = 1;
        }
        ToggleCheckBoxIfHit(kItemMusic, settings.introMusic);
        if (itemHit == kItemYieldEvents && gSystemVersion < kMacOSXSystemVersion) {
            settings.yieldEvents = !settings.yieldEvents;
            RedrawDialog(prefsDialog);
        }
        if (itemHit == kItemWindowed) {
#ifdef CEFIX /* F04.02-04 */
            ceRunInAWindow = (ceRunInAWindow == 0);
            CE_ToggleFullscreen();
#else
            settings.windowedPending = !settings.windowedPending;
#endif
            RedrawDialog(prefsDialog);
        }
        ToggleCheckBoxIfHit(kItemMovies, settings.noMovies);
        ToggleCheckBoxIfHit(kItemDebris, settings.noSmokeTrails);
        ToggleCheckBoxIfHit(kItemShipAnimations, settings.shipAnimations);
        ToggleCheckBoxIfHit(kItemEngineGlows, settings.engineGlows);
        ToggleCheckBoxIfHit(kItemRunningLights, settings.runningLights);
        ToggleCheckBoxIfHit(kItemWeaponGlows, settings.weaponEffects);
        ToggleCheckBoxIfHit(kItemParallaxStars, settings.parallaxStars);
        ToggleCheckBoxIfHit(kItemAmbientSounds, settings.ambientSounds);
#if NOVA_VER > 10000
        ToggleCheckBoxIfHit(kItemHyperGamma, settings.noHyperGamma);
#if !TARGET_CPU_68K
        ToggleCheckBoxIfHit(kItemVersionCheck, settings.noVersionCheck);
#endif
#endif
        if (itemHit == kItemKeys) {
            DoKeyDialog();
            RedrawDialog(prefsDialog);
            if (gameLoaded != 0 && gPause != 0) {
                MainScreenAnimDraw();
                MainScreenUpdate(kUpdateWindow);
            }
            FrameDefaultButton(prefsDialog, 1);
        }
        if (itemHit == kItemMusicUp) {
            if (settings.volume < kMaxMusicVol) {
                settings.volume++;
                RedrawDialog(prefsDialog);
            } else {
                settings.volume = kMaxMusicVol;
            }
            HandleIntroMusic(1);
            AdjustSoundVolume();
            PlaySound(beepSnd[kBeepMessage], kBeepPriority, gSoundVolume, gSoundVolume);
        }
        if (itemHit == kItemMusicDown) {
            if (settings.volume > 0) {
                settings.volume--;
                RedrawDialog(prefsDialog);
            } else {
                settings.volume = 0;
            }
            HandleIntroMusic(1);
            AdjustSoundVolume();
            PlaySound(beepSnd[kBeepMessage], kBeepPriority, gSoundVolume, gSoundVolume);
        }
#if !TARGET_OS_MAC
        if (itemHit == kItemGammaUp) {
            if (settings.gamma < kMaxGamma) {
                settings.gamma++;
                RedrawDialog(prefsDialog);
            } else {
                settings.gamma = kMaxGamma;
            }
        }
        if (itemHit == kItemGammaDown) {
            if (settings.gamma > 0) {
                settings.gamma--;
                RedrawDialog(prefsDialog);
            } else {
                settings.gamma = 0;
            }
        }
#endif
    } while (!done);

    if (gWind != NULL)
        SWSetPortToWindow(gSpriteWorld);
    DisposeDialog(prefsDialog);
    prefsDialog = NULL;
    if (settings.introMusic == 0)
        StopIntroMusic(0);
}
#endif

// FUNCTION: EVNOVA 0x00489210
// MAC: _EnterGameFromMainScreen i386 0x00019ca7 ppc 0x0001d988
void EnterGameFromMainScreen(void)
{
    Rect box;
#if TARGET_OS_MAC
    Size grow;
    Str255 msg;
    Str255 num;
#else
    Str255 pilotName;
#endif

    crashlog("---");
    crashlog("entering game");
#if TARGET_OS_MAC
    if (useLegacyRenderingPipeline) {
        if (gSpriteWorld->mainSWGDH != NULL) {
            if ((*(*gSpriteWorld->mainSWGDH)->gdPMap)->pixelSize != gSpriteWorld->pixelDepth) {
                if (gSpriteWorld->pixelDepth == 8)
                    GetIndString(msg, kRuntimeErrorStrList, kStrDepth256);
                else
                    GetIndString(msg, kRuntimeErrorStrList, kStrDepthThousands);
                EVNoteAlert(msg);
                return;
            }
            box = (*(*gSpriteWorld->mainSWGDH)->gdPMap)->bounds;
            if (box.right - box.left != mainDeviceInitBounds.right - mainDeviceInitBounds.left
                || box.bottom - box.top != mainDeviceInitBounds.bottom - mainDeviceInitBounds.top) {
                strcpy((char *)msg, "");
                StrcatIndCString((char *)msg, kRuntimeErrorStrList, kStrResolution);
                strcat((char *)msg, " ");
                NumToString(mainDeviceInitBounds.right - mainDeviceInitBounds.left, num);
                PtoCstr(num);
                strcat((char *)msg, (char *)num);
                strcat((char *)msg, "x");
                NumToString(mainDeviceInitBounds.bottom - mainDeviceInitBounds.top, num);
                PtoCstr(num);
                strcat((char *)msg, (char *)num);
                strcat((char *)msg, " ");
                StrcatIndCString((char *)msg, kRuntimeErrorStrList, kStrResolutionTail);
                CtoPstr((char *)msg);
                EVNoteAlert(msg);
                return;
            }
        }
    }
#endif
    SWWindowMoved(gSpriteWorld);
    playerIsLanded = 0;
    crashlog("adjusting sounds");
    AdjustSoundVolume();
    LOAD_LICENSE_NAME();
    DisposeMainScreenSounds();
    crashlog("showing intro screen");
    if (!seenIntroScreen) {
        ShowIntroScreen();
        FadeScreenOut();
        seenIntroScreen = 1;
    } else {
        FadeScreenOut();
    }
#if NOVA_VER > 10000
    CheckForPiratedCodes();
#endif
#if NOVA_VER > 10010
    CancelMusicThread();
#else
    StopIntroMusic(1);
#endif
#if TARGET_OS_MAC
    MaxMem(&grow);
#endif
    LOAD_LICENSE_CODE();
    crashlog("drawing stuff");
    LoadIntfResource();
    SWSetPortToWorkArea(gSpriteWorld);
    SetSystemBackgroundColor();
    PaintRect(&gSpriteWorld->workFrameP->frameRect);
    ForeColor(blackColor);
    SWSetPortToBackground(gSpriteWorld);
    SetSystemBackgroundColor();
    PaintRect(&gSpriteWorld->backFrameP->frameRect);
    ForeColor(blackColor);
    SWSetPortToWindow(gSpriteWorld);
    if (!settings.windowed)
        HideTheMenuBar();
    RandomizeStars();
    PropagateMissionBitEffects();
    if (systemData[shipData->curSystem].murk < 0)
        ClearStarfield();
    DrawMapInFloatingFrame();
    LOAD_LICENSE_COPIES();
    crashlog("drawing more stuff");
#if NOVA_VER <= 10002
    ResetPlayerPrecalcedValues();
    HandleStellarSystemVisibility();
    HandleStellarSprites();
    PrepareAllSprites();
    gameFrozen = 1;
    ignoreKeys = 1;
    DoPlayGameWork(1);
    ignoreKeys = 0;
    gameFrozen = 0;
#if !TARGET_API_MAC_CARBON
    RedrawStatus(1);
    RefreshSAT();
    SWUpdateSpriteWorld(gSpriteWorld, 1);
    RedrawComm(0);
#endif
    statusRedraw[kRedrawCargo] = 1;
    escortMenuOnscreen = 0;
    mBarHidden = 1;
    gPause = 0;
    SWSetPortToWindow(gSpriteWorld);
#endif
    UPDATE_REGISTERED();
#if NOVA_VER > 10002
    ResetPlayerPrecalcedValues();
#else
    AdjustSoundVolume();
    fpsCounter = 0;
    lastFPSUpdateTime = TickCount();
    totalDaysPlayed = RT3_GetDaysHad();
    DisposeMainScreenAnim();
#endif

#if NOVA_VER > 10001
    RT3_CHECK_LICENSE_BLOCK1(shipClass[gameIsHackedIndex].hacked);
#else
    RT3_CHECK_LICENSE_BLOCK1(gameIsHacked);
#endif

#if NOVA_VER > 10002
    HandleStellarSystemVisibility();
    HandleStellarSprites();
    totalDaysPlayed = RT3_GetDaysHad();
    PrepareAllSprites();
    gameFrozen = 1;
    ignoreKeys = 1;
    DoPlayGameWork(1);
    ignoreKeys = 0;
    gameFrozen = 0;
#if !TARGET_API_MAC_CARBON
    RedrawStatus(1);
    RefreshSAT();
    SWUpdateSpriteWorld(gSpriteWorld, 1);
    RedrawComm(0);
#endif
    statusRedraw[kRedrawCargo] = 1;
    escortMenuOnscreen = 0;
    mBarHidden = 1;
    gPause = 0;
    SWSetPortToWindow(gSpriteWorld);
    AdjustSoundVolume();
    fpsCounter = 0;
    lastFPSUpdateTime = TickCount();
    DisposeMainScreenAnim();
#endif
    OSCursorReset();
    cursorHidden = 0;
    ShowTheCursor();
    HideTheCursor();
    GetGlobalMouse(&lastMousePos);
    lastMouseMoveTime = TickCount();
    crashlog("changing window attributes");
#if TARGET_OS_MAC
    SetRetainedWindow((WindowRef)gWind, true);
#endif
    IterateInGameEventLoop(-1);
    RefreshWindowBuffer();
    crashlog("playing game");
    if (!EVBugResourceFieldTest(kEBugNoGame))
        PlayGame();
    crashlog("paused");
    crashlog("resetting window attributes");
#if TARGET_OS_MAC
    SetRetainedWindow((WindowRef)gWind, false);
#endif
    if (!settings.windowed)
        HideTheMenuBar();
    if (strictPlay && IsDying(shipData) && shipData->type != kShipTypeEscapePod) {
        crashlog("deleting pilot file due to strict play death");
#if TARGET_OS_MAC || NOVA_VER <= 10006
        DeletePilotFile(playerName);
#else
        pstrcpy(pilotName, playerName);
        DeletePilotFile(PtoCstr(pilotName));
#endif
    }
    crashlog("restoring stuff");
    KillVoiceSound();
    RestoreOrigClut();
    SWSetPortToWindow(gSpriteWorld);
    ForeColor(blackColor);
    PaintRect(GetCWindowPortRect((WindowRef)gWind));
    SetRect(&box, 0, 0, GetCWindowPortRect((WindowRef)gWind)->right, kHotStripHeight);
    PaintRect(&box);
    InvalWindowPortRect((WindowRef)gWind);
    if (!gQuit) {
        SetupInterfaceBackground();
        LoadMainScreenAnim();
        while (StillDown())
            BusyIdle();
        FlushInput();
    }
    ShowTheCursor();
    if (!settings.windowed)
        HideTheMenuBar();
    SWSetPortToWindow(gSpriteWorld);
    ForeColor(blackColor);
    PaintRect(GetCWindowPortRect((WindowRef)gWind));
    if (!gQuit) {
        crashlog("showing main screen again");
        InvalWindowPortRect((WindowRef)gWind);
#if NOVA_VER > 10010
        FadeScreenIn();
#endif
        MainScreenAppearStart();
        MainScreenAppear();
        SetupInterfaceBackground();
        MainScreenAnimDraw();
        MainScreenUpdate(kUpdateWindow);
    }
    FlushInput();
    crashlog("---");
}

#define kNewNameStrList 128
#define kNewNames 3 /* each of names, nicknames, ship names */
#define kFirstNewPilotName 1
#define kFirstNewNickname 4
#define kFirstNewShipName 7
#define kStrPilotExists 9   /* "A pilot file by that name .." */

// FUNCTION: EVNOVA 0x00489d70
// MAC: _DoNewPilot i386 0x00018b0a ppc 0x0001c720
void DoNewPilot(void)
{
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    unsigned char msg[256];
#endif
    Str255 prompt;
    Str255 defaultName;
    Str255 newShipName;
    uint32_t resType;
    Boolean wantStrictPlay;
#if !TARGET_OS_MAC
    char path[2048];
#endif
    short i;
    Handle h;
    short j;
    short stellar;
    Boolean ok;

    SWSetPortToWindow(gSpriteWorld);
    InvalWindowPortRect((WindowRef)gWind);
    wantStrictPlay = 0;
    GetIndString(newPlayerName[0], kNewNameStrList, Rand(kNewNames) + kFirstNewPilotName);
    GetIndString(newPlayerName[1], kNewNameStrList, Rand(kNewNames) + kFirstNewNickname);
    ok = DoNewPilotNameDialog(&wantStrictPlay);
    if (!ok)
        return;
    MainScreenAnimDraw();
    MainScreenUpdate(kUpdateWindow);
    CullNameString(newPlayerName[0]);
    CullNameString(newPlayerName[1]);
    TrimResourceName(newPlayerName[0]);
    TrimResourceName(newPlayerName[1]);
#if TARGET_OS_MAC
    if (DoesPilotExist(newPlayerName[0])) {
#else
    strcpy(path, pilotsFolder);
    PStr2CStr((char *)prompt, newPlayerName[0]);
    strcat(path, (char *)prompt);
    strcat(path, ".plt");
    if (DoesPilotExist(path)) {
#endif
        SWSetPortToWindow(gSpriteWorld);
        MainScreenAnimDraw();
        MainScreenUpdate(kUpdateWindow);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
        GetIniIndString((char *)msg, kRuntimeErrorStrList, kStrPilotExists);
        ok = EVYesNoDialogCString(msg);
#else
        GetIndString(prompt, kRuntimeErrorStrList, kStrPilotExists);
        ok = EVYesNoDialog(prompt);
#endif
        if (!ok)
            return;
        MainScreenAnimDraw();
        MainScreenUpdate(kUpdateWindow);
    }
#if NOVA_VER > 10000
    if (newPilotPopupChoice[0][0] == 0) {
        h = GetIndResource(kCharType, 1);
        if (h != NULL) {
            GetResInfo(h, &i, &resType, newPilotPopupChoice[0]);
            ReleaseResource(h);
        }
    }
#endif
    i = GetCharResourceShipType(newPilotPopupChoice[0]);
    strcpy((char *)prompt, "");
    StrcatIndCString((char *)prompt, kGameStrList, kStrChristenYourNew);
    strcat((char *)prompt, " ");
    pstrcpy(defaultName, shipyardLongNames[i]);
    PtoCstr(defaultName);
    strcat((char *)prompt, (char *)defaultName);
    strcat((char *)prompt, ": ");
    CtoPstr((char *)prompt);
    GetIndString(defaultName, kNewNameStrList, Rand(kNewNames) + kFirstNewShipName);
    ok = EVTextInputDialog(prompt, defaultName, 64);
    if (!ok)
        return;
    creatingPilotFile = 1;
    if (tolower(newPilotPopupChoice[1][1]) == 'm')
        playerGender = 1;
    else
        playerGender = 0;
    MainScreenAnimDraw();
    MainScreenUpdate(kUpdateWindow);
    onPlanet = 0;
    ResetPlayer(1);
    ResetPlayerRecord(1);
    ResetGameData();
    for (i = 0; i < kMaxOutfits; i++)
        shipSystems[i] = 0;
    for (i = 0; i < kMaxWeapTypes; i++) {
        shipData->weap[i].count = 0;
        shipData->weap[i].ammo = 0;
    }
    ActivateCharResource(newPilotPopupChoice[0], 1);
    for (i = 0; i < kMaxSystems; i++)
        systemData[i].exploreLevel = kSystemUnexplored;
    for (i = 0; i < kMaxWeapTypes; i++) {
        shipData->weap[i].count = shipClass[shipData->type].weapCount[i];
        if (shipClass[shipData->type].weapAmmo[i] > 0) {
            /* BUG: a bay's ammoType is a ship class: its fighters go to the weapon of that number */
            if (weaponStats[i].ammoType >= 0 && weaponStats[i].ammoType < kMaxWeapTypes)
                shipData->weap[weaponStats[i].ammoType].ammo =
                    shipClass[shipData->type].weapAmmo[i];
            else
                shipData->weap[i].ammo = shipClass[shipData->type].weapAmmo[i];
        }
    }
    ShipStatsToSystemInfo();
    for (j = 0; j < kDefaultOutfitSlots; j++) {
        if (shipClass[shipData->type].defOutfCount[j] > 0)
            shipSystems[shipClass[shipData->type].defOutfID[j]] +=
                shipClass[shipData->type].defOutfCount[j];
    }
    for (i = 0; i < kMaxSystemLinks; i++) {
        if (systemData[shipData->curSystem].links[i] != -1
            && systemData[systemData[shipData->curSystem].links[i]].loaded != 0) {
            j = FindFirstCoLocatedSystem(systemData[shipData->curSystem].links[i]);
            if (j >= 0 && j < kMaxSystems)
                systemData[j].exploreLevel = kSystemExplored;
        }
    }
    j = FindFirstCoLocatedSystem(shipData->curSystem);
    if (j >= 0 && j < kMaxSystems)
        systemData[j].exploreLevel = kSystemExplored;
    mapScroll.h = systemData[shipData->curSystem].pos.h;
    mapScroll.v = systemData[shipData->curSystem].pos.v;
    systemData[shipData->curSystem].reinforceTimer = -1.0f;
    systemData[shipData->curSystem].reinforceDaysLeft = 0;
    shipData->shield = ShipShieldCapacity(shipData);
    shipData->armor = ShipArmorCapacity(shipData);
    shipData->fuel = ShipFuelCapacity(shipData);
    LoadObjectData();
    DeleteAllComputerShips(1, 1);
    ExploreNebulaeFromSystem(shipData->curSystem);
    mapScroll.h = systemData[shipData->curSystem].pos.h;
    mapScroll.v = systemData[shipData->curSystem].pos.v;
    missionSoundID = -1;
    killShots = killBoxes = killExplods = killSmoke =
        killAsteroids = 1;
    pstrcpy(newShipName, textInputString);
    CullNameString(newShipName);
    pstrcpy(shipName, newShipName);
    pstrcpy(playerName, newPlayerName[0]);
    pstrcpy(playerNickname, newPlayerName[1]);
    gameTime = scenarioStartDate;
    gameInProgress = 1;
    strictPlay = wantStrictPlay;
    shipData->deathTimer = -1.0f;
    shipData->ionization = 0.0f;
    shipData->ionColor = 0;
    shipData->frameTimer = 0.0f;
    shipData->bankDir = 0;
    shipData->escapePods = -1;
    newbieFlag = kNewbieNotWelcomed;
    PropagateMissionBitEffects();
    stellar = -1;
    stellar = FindNearestStellar(shipData);
    if (stellar == -1) {
        for (j = 0; j < kNavSlots; j++) {
            if (systemData[shipData->curSystem].navDefault[j] != -1) {
                stellar = systemData[shipData->curSystem].navDefault[j];
                break;
            }
        }
    }
#if NOVA_VER > 10002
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
#endif
    ActivateCharResource(newPilotPopupChoice[0], 0);
    if (stellar != -1)
        SavePilotFile(stellar);
    else
        SavePilotFile(0);
    SetupShipsInSystem(shipData->curSystem, 1);
    HandleStellarSystemVisibility();
    CreateAsteroids();
    GetCharResourceIntroIDs(newPilotPopupChoice[0], &introTextID, introPictID, introPictDelay);
    SWHideAllSprites(gSpriteWorld);
    creatingPilotFile = 0;
    SetupInterfaceBackground();
    MainScreenAnimDraw();
    MainScreenUpdate(kUpdateWindow);
}
