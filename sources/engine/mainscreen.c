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
#include "ce.h"
#include "reggiesession.h"
#include "rt3_ev_nova.h"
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

/* in kRuntimeErrorStrList */
#define kStrNewPilotConfirm   8
#define kStrMissingResource   52

#define kStrVersionURL        5
#define kStartupIterations    50

uint32_t LastTick;                       /* 0x008700f0 */

/* with shift held it speaks: silent on Windows, where SpeakIt is empty */
// FUNCTION: EVNOVA 0x00486120
void DoAboutBox(void)
{
    StopIntroMusic(1);
    if ((KeyCheck(SC_LEFTSHIFT) != 0 || KeyCheck(SC_RIGHTSHIFT) != 0) && didSpeak == 0 && gPause == 0) {
        CheckSpeechMgr();
        SpeakIt("Greetings professor Follkinn. Would you like to play a game?", 1);
        didSpeak = 1;
        return;
    } else {
        LoadDescription(briefingTextPtr, kAboutDescID);
        MungeBriefing(0, -1);
        strcpy(textShowString, briefingTextPtr);
        ShowTextDialog(0, 0, 1);
    }
}

#define kButtonSoundPriority 10

/* the button under the mouse at release, or -1 */
// FUNCTION: EVNOVA 0x004861b0
short TrackMainScreenButtons(Point mouse)
{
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
                RGBForeColor(blackColor);
                CopyBits(GetPortBitMapForCopyBits(gSpriteWorld->workFrameP->framePort),
                         GetPortBitMapForCopyBits(GetCWindowGrafPort(gWind)),
                         &box, &box, srcCopy, NULL);
                ScreenEndScene();
            }
        }
        SWSetPortToWindow(gSpriteWorld);
        while (Button()) {
            BusyIdle();
            HandleIntroMusic(0);
            GetGlobalMouse(&pt);
            CopyBits(GetGWCPixMap(&loadPort),
                     GetPortBitMapForCopyBits(gSpriteWorld->workFrameP->framePort),
                     &rolloverDestRect, &rolloverDestRect, srcCopy, NULL);
            MainScreenRolloverIdle();
            MainScreenRolloverDraw();
            CopyBits(GetPortBitMapForCopyBits(gSpriteWorld->workFrameP->framePort),
                     GetPortBitMapForCopyBits(GetCWindowGrafPort(gWind)),
                     &rolloverDestRect, &rolloverDestRect, srcCopy, NULL);
            over = -1;
            for (i = 0; i < kMainButtons; i++) {
                if (menuButtonSprite[i] != NULL
                    && SWRLECollisionWithPoint(menuButtonSprite[i], &pt)) {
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
                    RGBForeColor(blackColor);
                    CopyBits(GetPortBitMapForCopyBits(gSpriteWorld->workFrameP->framePort),
                             GetPortBitMapForCopyBits(GetCWindowGrafPort(gWind)),
                             &box, &box, srcCopy, NULL);
                    ScreenEndScene();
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
                    RGBForeColor(blackColor);
                    CopyBits(GetPortBitMapForCopyBits(gSpriteWorld->workFrameP->framePort),
                             GetPortBitMapForCopyBits(GetCWindowGrafPort(gWind)),
                             &box, &box, srcCopy, NULL);
                    ScreenEndScene();
                }
            }
            hit = over;
        }
    }
    if (hit != -1)
        PlaySound(mainScreenSnd[kButtonUpSnd], kButtonSoundPriority, gSoundVolume, gSoundVolume);
    return hit;
}

// FUNCTION: EVNOVA 0x00486790
void InitMainScreen(void)
{
    short i;

    didSpeak = 0;
    onPlanet = 0;
    doMainScreenAnim = 1;

    standardPicRect.left = (GetCWindowPortRect(gWind)->left
                      + GetCWindowPortRect(gWind)->right) / 2 - kViewWidth / 2;
    standardPicRect.top = (GetCWindowPortRect(gWind)->top
                     + GetCWindowPortRect(gWind)->bottom) / 2 - kViewHeight / 2;
    standardPicRect.right = standardPicRect.left + kViewWidth;
    standardPicRect.bottom = standardPicRect.top + kViewHeight;

    introTextID = -1;
    for (i = 0; i < kIntroSlides; i++)
        introPictID[i] = -1;

    creatingPilotFile = 0;
    majorPrefsChange = 0;
}

// FUNCTION: EVNOVA 0x00486880
void DoMainScreen(void)
{
    VideoSaveState_t mode;
    Str255 versionURL;
    short sleep;
    short i;
    int32_t err;
    int32_t mouseH;
    int32_t mouseV;
    Str255 confirm;
    Point where;
    int key;
    int upper;
    int buttons;
    Boolean animCut;

    crashlog("preparing main screen");
    mainScreenBackgroundDirty = 0;
    showingIntroText = 0;
    logoPort.world = NULL;
    logoIndex = 0;
    if (menuRolloverSprite != NULL)
        rolloverIndex = menuRolloverSprite->numFrames - 1;
    else
        rolloverIndex = 0;
    rolloverAlpha = 0;
    for (i = 0; i < kMainSlides; i++) {
        slidePort[i].world = NULL;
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
        RGBForeColor(blackColor);
        SWSetPortToWorkArea(gSpriteWorld);
        SetSystemBackgroundColor();
        PaintRect(&gSpriteWorld->windRect);
        RGBForeColor(blackColor);
        SWSetPortToWindow(gSpriteWorld);
    }

    if (settings.noVersionCheck == 0) {
        crashlog("checking network stack");
        if (NetworkStackGetActive(0)) {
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
    }

    crashlog("setting up main screen graphics");
    SetupInterfaceBackground();
    ShowTheCursor();
    crashlog("doing main screen");
    LoadMainScreenAnim();
    MainScreenAnimDraw();
    MainScreenAppearStart();
    MainScreenAppear();
    SWSetPortToWindow(gSpriteWorld);
    InvalWindowPortRect(gWind);
    regNoticeShown = 1;
    if (!RT3_IsRegistered()) {
        VideoGetCurrentMode(&mode);
        if ((mode.Flags & SETDISPLAYFULLSCREEN) != 0) {
            ReleaseScreenDC();
            SetDisplayToSize(mode.Width, mode.Height, mode.Depth, mode.Flags & ~SETDISPLAYFULLSCREEN);
            AcquireScreenDC();
            MainScreenUpdate(kUpdateWindow);
            ScreenEndScene();
        }
        _PlatformSetWindow((HWND)Win95MainWindow);
        RT3_DisplayNotice(0, 0);
        SetForegroundWindow((HWND)Win95MainWindow);
        SetFocus((HWND)Win95MainWindow);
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

    InvalWindowPortRect(gWind);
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
            where.h = mouseH;
            where.v = mouseV;
            MainScreenChoice(TrackMainScreenButtons(where));
        } else if (key != 0) {
            MainScreenKey(upper, 0, 0);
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
                GetIndString(confirm, kRuntimeErrorStrList, kStrQuitConfirm);
                if (EVYesNoDialog(confirm))
                    gQuit = 1;
            }
        }
    }

    DisposeMainScreenAnim();
    DisposeMainScreenSounds();
}

/* empty on Windows */
// FUNCTION: EVNOVA 0x00486ec0
void SetupGameMenus(void)
{
}

// FUNCTION: EVNOVA 0x00486ed0
void MainScreenChoice(short which)
{
    Boolean confirmed;
    Boolean missingResource;
    unsigned char msg[256];
    short i;
    short j;

    if (which == kMainScreenNew) {
        if (gameInProgress) {
            GetIndString(msg, kRuntimeErrorStrList, kStrNewPilotConfirm);
            confirmed = EVYesNoDialog(msg);
            MainScreenAnimDraw();
            MainScreenUpdate(kUpdateWindow);
        } else {
            confirmed = 1;
        }
        if (confirmed) {
            DoNewPilot();
            SWSetPortToWindow(gSpriteWorld);
            InvalWindowPortRect(gWind);
            SWHideAllSprites(gSpriteWorld);
        }
    }

    if (which == kMainScreenOpen) {
        crashlog("opening pilot file");
        confirmed = OpenPilotFile((char *)&missingResource);
        if (confirmed) {
            if (missingResource) {
                crashlog("showing missing resource warning");
                MainScreenAnimDraw();
                MainScreenUpdate(kUpdateWindow);
                GetIndString(msg, kRuntimeErrorStrList, kStrMissingResource);
                EVNoteAlert(msg);
            }
            crashlog("preparing universe");
            gameInProgress = 1;
            InvalWindowPortRect(gWind);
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
    }

    if (which == kMainScreenEnter) {
        if (gameInProgress) {
            if (!IsDying(shipData)) {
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
        InvalWindowPortRect(gWind);
        AdjustSoundVolume();
    }

    if (which == kMainScreenAbout || which == 6) { /* no button is 6 */
        DoAboutBox();
        SWSetPortToWindow(gSpriteWorld);
        MainScreenAnimDraw();
        MainScreenUpdate(kUpdateWindow);
        SWSetPortToWindow(gSpriteWorld);
        InvalWindowPortRect(gWind);
    }

    if (!gQuit) {
        MainScreenAnimDraw();
        MainScreenUpdate(kUpdateWindow);
    }
    RT3_Idle();
}

// FUNCTION: EVNOVA 0x004872a0
void MainScreenKey(char key, int32_t code, int32_t modifiers)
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
    RGBForeColor(blackColor);
    if (which == kUpdateSlides) {
        CopyBits(GetGWCPixMap(&loadPort),
                 GetPortBitMapForCopyBits(gSpriteWorld->workFrameP->framePort),
                 &rolloverDestRect, &rolloverDestRect, srcCopy, NULL);
        for (i = 0; i < kMainSlides; i++) {
            if (slidePort[i].world != NULL && slideIndex[i] < slideFrameCount[i]) {
                CopyBits(GetGWCPixMap(&loadPort),
                         GetPortBitMapForCopyBits(
                             gSpriteWorld->workFrameP->framePort),
                         &slideDestRect[i], &slideDestRect[i], srcCopy, NULL);
            }
        }
    } else {
        CopyBits(GetGWCPixMap(&loadPort),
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
                RGBForeColor(blackColor);
                i = shipClass[shipData->type].targetPictID;
                if (targetInfoPic[i] != NULL) {
                    SWSetPortToBackground(gSpriteWorld);
                    RGBForeColor(blackColor);
                    QDGetPictureBounds(targetInfoPic[i], &box);
                    OffsetRect(&box, -box.left, -box.top);
                    OffsetRect(&box,
                               mainMenuCenter.h - (box.right - box.left) / 2,
                               mainMenuCenter.v + 280);
                    DrawPicHandle(targetInfoPic[i], &box);
                    SWSetPortToWorkArea(gSpriteWorld);
                    RGBForeColor(blackColor);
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
                    DrawCenteredText("\pOh my God! They killed Kenny!", mainMenuCenter.h - 150,
                                     mainMenuCenter.h + 150, mainMenuCenter.v + y);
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
    RGBForeColor(blackColor);
    SWSetPortToWindow(gSpriteWorld);
    RGBForeColor(blackColor);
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
    MainScreenRolloverDraw();
    if (which == kUpdateWindow) {
        CopyBits(GetPortBitMapForCopyBits(
                     gSpriteWorld->workFrameP->framePort),
                 GetPortBitMapForCopyBits(GetCWindowGrafPort(gWind)),
                 &gSpriteWorld->workFrameP->frameRect,
                 &gSpriteWorld->workFrameP->frameRect, srcCopy, NULL);
        /* and the status bar */
        box = loadPort.bounds;
        box.left = box.right - ceStatusBarWidth; /* F14.15 */
        CopyRect(&dst, GetCWindowPortRect(gWind));
        dst.left = dst.right - ceStatusBarWidth; /* F14.16 */
        CopyBits(GetGWCPixMap(&loadPort),
                 GetPortBitMapForCopyBits(GetCWindowGrafPort(gWind)),
                 &box, &dst, srcCopy, NULL);
    }
}

#define kUpgradePrompt  51
#define kUrlIndex       6
#define kPollTimeout    5
#define kHotStripHeight 20
#define kBarHeight      30

// FUNCTION: EVNOVA 0x00488080
void MainScreenIdle(void)
{
    Rect strip;
    Point mouse;
    void *reply = NULL;
    char *latest;
    Boolean wanted;
    unsigned char text[256];

    if (reggieStarted != 0 && reggieVersion[0] == 0 &&
        slideIndex[2] >= kAnimDone && inBackground == 0) {
        strcpy((char *)text, "EV Nova PC");
        reply = ReggieVersionCheck(0, (char *)text);
        if (reply != NULL) {
            latest = HashLookup(reply, "$VERSION", 0);
            if (latest != NULL) {
                crashlog_print("latest version is ");
                crashlog_print(latest);
                crashlog_print("\n");
                strcpy(reggieVersion, latest);
                reggieSuccess = 1;
                reggieStarted = 0;
                if (strcmp(reggieVersion, kGameVersion) > 0) {
                    GetIndString(text, kRuntimeErrorStrList, kUpgradePrompt);
                    wanted = EVYesNoDialog(text);
                    MainScreenUpdate(kUpdateWindow);
                    if (wanted) {
                        GetIndString(text, kFilenameStrList, kUrlIndex);
                        PtoCstr(text);
                        IT_OpenBrowser((char *)text);
                    }
                }
            }
        }
        else {
            crashlog("reggie version check returned nil");
        }
        if (!reggieSuccess) {
            if ((unsigned int)(TimerGetSeconds() - reggieStarted) > kPollTimeout) {
                crashlog("timeout contacting version server");
                reggieStarted = 0;
            }
        }
    }
    HandleIntroMusic(0);
    MainScreenAnimIdle();
    CopyRect(&strip, GetCWindowPortRect(gWind));
    strip.bottom = strip.top + kHotStripHeight;
    GetGlobalMouse(&mouse);
    if (PtInRectPoint(mouse, &strip)) {
        if (mBarHidden != 0) {
            ShowTheMenuBar();
            InvalWindowPortRect(gWind);
            mBarHidden = 0;
        }
    } else if (mBarHidden == 0 && inBackground == 0 &&
               settings.windowed == 0) {
        HideTheMenuBar();
        InvalWindowPortRect(gWind);
        SetPortWindowPort(gWind);
        RGBForeColor(blackColor);
        CopyRect(&strip, GetCWindowPortRect(gWind));
        strip.bottom = strip.top + kBarHeight;
        PaintRect(&strip);
        mBarHidden = 1;
    }
}

#define kInterfacePictID    8000
#define kMinFullHeight      768
#define kMinFullWidth       640
#define kSmallScreenNudge   60
#define kMenuHalfWidth      512
#define kMenuHalfHeight     384

// FUNCTION: EVNOVA 0x00488380
void SetupInterfaceBackground(void)
{
    PicHandle pic;

    SetGWorldContainer(&loadPort);
    RGBForeColor(blackColor);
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
        RGBForeColor(blackColor);
        PaintRect(&loadPort.bounds);
        DrawPicHandle(pic, &interfacePicRect);
        CE_DrawVersion(); /* F28.01 */
        QDReleaseResource(pic);
    }
    SWSetPortToWindow(gSpriteWorld);
}

#define kItemRestartNote 3 /* a changed setting counts at the next start */
#define kItemMemoryText  19
#define kStrRestartNote  16

// FUNCTION: EVNOVA 0x004884f0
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
        DrawIndString(kRuntimeErrorStrList, kStrRestartNote);
    }
}

#define kPrefsDlogID       4003
#define kMusicVolStrList   136
#define kGammaStrList      139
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

#define SetCheckBox(number, on) \
    { \
        GetDialogItem(prefsDialog, number, &itemType, &item, &box); \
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

// FUNCTION: EVNOVA 0x00488650
void DoPrefsDialog(void)
{
    Settings saved;
    Rect box;
    short itemHit;
    Str255 volText;
    Handle item;
    DialogItemType itemType;
    ControlRef ctl;
    Boolean done;

    prefsDialog = NULL;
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
    GetDialogItem(prefsDialog, kItemYieldEvents, NULL, &item, &box);
    DisableControl((ControlRef)item);
    GetDialogItem(prefsDialog, kItemHyperGamma, NULL, &item, &box);
    /* F22.04: this box stays enabled */

    do {
        SetDialogGWorld(prefsDialog);
        TextFont(smallTextFont);
        TextSize(smallTextSize);
        RGBForeColor(blackColor);

        GetDialogItem(prefsDialog, kItemYieldEvents, &itemType, &item, &box);
        ctl = (ControlRef)item;
        if (gSystemVersion >= kMacOSXSystemVersion) {
            SetControlValue(ctl, 1);
        } else if (settings.yieldEvents != 0) {
            SetControlValue(ctl, 1);
        } else {
            SetControlValue(ctl, 0);
        }

        if (settings.windowed != 0 && gameLoaded != 0) {
            GetDialogItem(prefsDialog, kItemHyperGamma, &itemType, &item, &box);
            ctl = (ControlRef)item;
            SetControlValue(ctl, 0);
        }

        SetCheckBox(kItemMusic, settings.introMusic != 0);
        GetDialogItem(prefsDialog, kItemWindowed, &itemType, &item, &box);
        ctl = (ControlRef)item;
        ceRunInAWindow = CE_IsWindowed(); /* F04.01 */
        SetControlValue(ctl, ceRunInAWindow);
        SetCheckBox(kItemMovies, settings.noMovies == 0);
        SetCheckBox(kItemDebris, settings.noSmokeTrails == 0);
        SetCheckBox(kItemShipAnimations, settings.shipAnimations != 0);
        SetCheckBox(kItemEngineGlows, settings.engineGlows != 0);
        SetCheckBox(kItemRunningLights, settings.runningLights != 0);
        SetCheckBox(kItemWeaponGlows, settings.weaponEffects != 0);
        SetCheckBox(kItemParallaxStars, settings.parallaxStars != 0);
        SetCheckBox(kItemAmbientSounds, settings.ambientSounds != 0);
        SetCheckBox(kItemHyperGamma, settings.noHyperGamma == 0);
        SetCheckBox(kItemVersionCheck, settings.noVersionCheck == 0);
        GetDialogItem(prefsDialog, kItemMusicVolText, &itemType, &item, &box);
        if (settings.volume >= 0 && settings.volume <= kMaxMusicVol) {
            GetIndString(volText, kMusicVolStrList, settings.volume + 1);
            SetDialogItemText(item, volText);
        } else {
            SetDialogItemText(item, "\p???");
        }

        GetDialogItem(prefsDialog, kItemGammaText, NULL, &item, &box);
        if (item != NULL) {
            if (settings.gamma <= kMaxGamma) {
                GetIndString(volText, kGammaStrList, settings.gamma + 1);
                SetDialogItemText(item, volText);
            } else {
                SetDialogItemText(item, "\p???");
            }
        }

        majorPrefsChange = 0;
        if (settings.windowedPending != settings.windowed)
            majorPrefsChange = 1;
        if (gameLoaded != 0) {
            if (settings.shipAnimations != saved.shipAnimations || settings.engineGlows != saved.engineGlows
                || settings.runningLights != saved.runningLights
                || settings.weaponEffects != saved.weaponEffects
                || settings.gamma != saved.gamma
            )
                majorPrefsChange = 1;
        }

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
            ceRunInAWindow = (ceRunInAWindow == 0); /* F04.02-04 */
            CE_ToggleFullscreen();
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
        ToggleCheckBoxIfHit(kItemHyperGamma, settings.noHyperGamma);
        ToggleCheckBoxIfHit(kItemVersionCheck, settings.noVersionCheck);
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
    } while (!done);

    if (gWind != NULL)
        SWSetPortToWindow(gSpriteWorld);
    DisposeDialog(prefsDialog);
    prefsDialog = NULL;
    if (settings.introMusic == 0)
        StopIntroMusic(0);
}

// FUNCTION: EVNOVA 0x00489210
void EnterGameFromMainScreen(void)
{
    Rect box;
    Str255 pilotName;

    crashlog("---");
    crashlog("entering game");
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
    CheckForPiratedCodes();
    StopIntroMusic(1);
    LOAD_LICENSE_CODE();
    crashlog("drawing stuff");
    LoadIntfResource();
    SWSetPortToWorkArea(gSpriteWorld);
    SetSystemBackgroundColor();
    PaintRect(&gSpriteWorld->workFrameP->frameRect);
    RGBForeColor(blackColor);
    SWSetPortToBackground(gSpriteWorld);
    SetSystemBackgroundColor();
    PaintRect(&gSpriteWorld->backFrameP->frameRect);
    RGBForeColor(blackColor);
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
    UPDATE_REGISTERED();
    ResetPlayerPrecalcedValues();

    RT3_CHECK_LICENSE_BLOCK1(shipClass[gameIsHackedIndex].hacked);

    HandleStellarSystemVisibility();
    HandleStellarSprites();
    totalDaysPlayed = RT3_GetDaysHad();
    PrepareAllSprites();
    gameFrozen = 1;
    ignoreKeys = 1;
    DoPlayGameWork(1);
    ignoreKeys = 0;
    gameFrozen = 0;
    RedrawStatus(1);
    RefreshSAT();
    SWUpdateSpriteWorld(gSpriteWorld, 1);
    RedrawComm(0);
    statusRedraw[kRedrawCargo] = 1;
    escortMenuOnscreen = 0;
    mBarHidden = 1;
    gPause = 0;
    SWSetPortToWindow(gSpriteWorld);
    AdjustSoundVolume();
    fpsCounter = 0;
    lastFPSUpdateTime = ReadTick();
    DisposeMainScreenAnim();
    OSCursorReset();
    cursorHidden = 0;
    ShowTheCursor();
    HideTheCursor();
    GetGlobalMouse(&lastMousePos);
    lastMouseMoveTime = ReadTick();
    crashlog("changing window attributes");
    IterateInGameEventLoop(-1);
    RefreshWindowBuffer();
    crashlog("playing game");
    if (!EVBugResourceFieldTest(kEBugNoGame))
        PlayGame();
    crashlog("paused");
    crashlog("resetting window attributes");
    if (!settings.windowed)
        HideTheMenuBar();
    if (strictPlay && IsDying(shipData) && shipData->type != kShipTypeEscapePod) {
        crashlog("deleting pilot file due to strict play death");
        pstrcpy(pilotName, playerName);
        DeletePilotFile(PtoCstr(pilotName));
    }
    crashlog("restoring stuff");
    KillVoiceSound();
    RestoreOrigClut();
    SWSetPortToWindow(gSpriteWorld);
    RGBForeColor(blackColor);
    PaintRect(GetCWindowPortRect(gWind));
    SetRect(&box, 0, 0, GetCWindowPortRect(gWind)->right, kHotStripHeight);
    PaintRect(&box);
    InvalWindowPortRect(gWind);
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
    RGBForeColor(blackColor);
    PaintRect(GetCWindowPortRect(gWind));
    if (!gQuit) {
        crashlog("showing main screen again");
        InvalWindowPortRect(gWind);
        MainScreenAppearStart();
        MainScreenAppear();
        SetupInterfaceBackground();
        MainScreenAnimDraw();
        MainScreenUpdate(kUpdateWindow);
    }
    FlushInput();
    crashlog("---");
}

#define kNewNameStrList    128
#define kNewNames          3    /* each of names, nicknames, ship names */
#define kFirstNewPilotName 1
#define kFirstNewNickname  4
#define kFirstNewShipName  7
#define kStrPilotExists    9    /* "A pilot file by that name .." */

// FUNCTION: EVNOVA 0x00489d70
void DoNewPilot(void)
{
    Str255 prompt;
    Str255 defaultName;
    Str255 newShipName;
    uint32_t resType;
    Boolean wantStrictPlay;
    char path[2048];
    short i;
    Handle h;
    short j;
    short stellar;
    Boolean ok;

    SWSetPortToWindow(gSpriteWorld);
    InvalWindowPortRect(gWind);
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
    strcpy(path, pilotsFolder);
    PStr2CStr((char *)prompt, newPlayerName[0]);
    strcat(path, (char *)prompt);
    strcat(path, ".plt");
    if (DoesPilotExist(path)) {
        SWSetPortToWindow(gSpriteWorld);
        MainScreenAnimDraw();
        MainScreenUpdate(kUpdateWindow);
        GetIndString(prompt, kRuntimeErrorStrList, kStrPilotExists);
        ok = EVYesNoDialog(prompt);
        if (!ok)
            return;
        MainScreenAnimDraw();
        MainScreenUpdate(kUpdateWindow);
    }
    if (newPilotPopupChoice[0][0] == 0) {
        h = GetIndResource(kCharType, 1);
        if (h != NULL) {
            GetResInfo(h, &i, &resType, newPilotPopupChoice[0]);
            ReleaseResource(h);
        }
    }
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
    for (i = 0; i < kMaxStellars; i++) {
        if ((stellarData[i].flags2 & kSpobAlwaysDominated) != 0)
            stellarData[i].dominated = 1;
        else
            stellarData[i].dominated = 0;
        if ((stellarData[i].flags2 & kSpobStartsDestroyed) != 0) {
            stellarData[i].strengthLeft = -1;
            if (stellarData[i].deadDays >= 0)
                stellarData[i].deadDaysLeft = stellarData[i].deadDays;
            else
                stellarData[i].deadDaysLeft = 1;
        } else {
            stellarData[i].strengthLeft = stellarData[i].strength;
            stellarData[i].deadDaysLeft = 0;
        }
    }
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
