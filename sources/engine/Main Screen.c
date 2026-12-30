/* the main screen and its buttons and keys */
#include "dialogs.h"
#include "sound.h"
#include "space.h"
#include "stellar.h"
#include "gameutil.h"
#include "missions.h"
#include "player.h"
#include "ships.h"
#include "crashlog.h"
#include "game.h"
#include "ASWRegistrationCarbonAPI.h"
#include "rt3_ev_nova.h"
#include "rt3.h"
#include "carbonstatics.h"

#define kViewWidth  640
#define kViewHeight 480

#define kAboutDescID   32767

#define kMainScreenNew   0
#define kMainScreenOpen  1
#define kMainScreenQuit  2
#define kMainScreenEnter 3
#define kMainScreenPrefs 4
#define kMainScreenAbout 5

#define kCreditsTextID      32766

#define kAppleMenu 1000
#define kEditMenu  129
#define kAboutItem 1
#define kPrefsItem 7

/* in kRuntimeErrorStrList */
#define kStrNewPilotConfirm 8
#define kStrMissingResource 52

#define kStartupIterations    50

#define kStrDepth256       17
#define kStrDepthThousands 18
#define kStrResolution     19
#define kStrResolutionTail 20

/* the first time with shift held it speaks */
// i386 0x00015fb7 ppc 0x00019cc8
void DoAboutBox(void)
{
    CancelMusicThread();
    if (KeyCheck(kShiftKeyCode) && didSpeak == 0 && gPause == 0) {
        CheckSpeechMgr();
        SpeakIt("\pGreetings professor Follkinn. Would you like to play a game?", 1);
        didSpeak = 1;
        return;
    } else {
        mainScreenBackgroundDirty = 1;
        LoadDescription(briefingTextPtr, kAboutDescID);
        MungeBriefing(0, -1);
        strcpy(textShowString, briefingTextPtr);
        ShowTextDialog(0, 0, 1);
        mainScreenBackgroundDirty = 1;
    }
}

#define kButtonSoundPriority 10

/* the button under the mouse at release, or -1 */
// i386 0x000195b9 ppc 0x0001d30c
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
                ForeColor(blackColor);
                CopyBits((BitMapPtr)*GetPortPixMap(gSpriteWorld->workFrameP->framePort),
                         GetPortBitMapForCopyBits(GetCWindowGrafPort(gWind)),
                         &box, &box, srcCopy, NULL);
                QDFlushPortBuffer(GetCWindowGrafPort(gWind), NULL);
            }
        }
        SWSetPortToWindow(gSpriteWorld);
        while (Button()) {
            BusyIdle();
            GetMouse(&pt);
            CopyBits(GetPortBitMapForCopyBits(loadPort.world),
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
                    ForeColor(blackColor);
                    CopyBits((BitMapPtr)*GetPortPixMap(gSpriteWorld->workFrameP->framePort),
                             GetPortBitMapForCopyBits(GetCWindowGrafPort(gWind)),
                             &box, &box, srcCopy, NULL);
                    QDFlushPortBuffer(GetCWindowGrafPort(gWind), NULL);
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
                    CopyBits((BitMapPtr)*GetPortPixMap(gSpriteWorld->workFrameP->framePort),
                             GetPortBitMapForCopyBits(GetCWindowGrafPort(gWind)),
                             &box, &box, srcCopy, NULL);
                    QDFlushPortBuffer(GetCWindowGrafPort(gWind), NULL);
                }
            }
            hit = over;
        }
    }
    if (hit != -1)
        PlaySound(mainScreenSnd[kButtonUpSnd], kButtonSoundPriority, gSoundVolume, gSoundVolume);
    return hit;
}

// i386 0x00016071 ppc 0x00019d9c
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

// i386 0x0001af02 ppc 0x0001ee70
void DoMainScreen(void)
{
    Str255 versionURL;
    short sleep;
    short i;
    long err;
    Boolean gotEvent;
    long menuChoice;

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
        ForeColor(blackColor);
        SWSetPortToWorkArea(gSpriteWorld);
        SetSystemBackgroundColor();
        PaintRect(&gSpriteWorld->windRect);
        ForeColor(blackColor);
        SWSetPortToWindow(gSpriteWorld);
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
    InvalWindowRect(gWind, GetCWindowPortRect(gWind));
    FadeScreenIn();
    if (!inBackground) {
        regNoticeShown = 1;
        if (!RT3_IsRegistered()) {
            MainScreenUpdate(kUpdateWindow);
        }
    } else {
        regNoticeShown = 0;
    }

    InvalWindowRect(gWind, GetCWindowPortRect(gWind));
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
            BeginUpdate(gWind);
            MainScreenAnimDraw();
            MainScreenUpdate(kUpdateWindow);
            EndUpdate(gWind);
            break;
        case osEvt:
            if (gEvent.message & ((long)suspendResumeMessage << 24)) {
                if (gEvent.message & resumeFlag) {
                    MainScreenActivate(true);
                    InvalWindowRect(gWind, GetCWindowPortRect(gWind));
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
    }

    DisposeMainScreenAnim();
    DisposeMainScreenSounds();
}

// i386 0x0001a72a ppc 0x0001e614
void MainScreenChoice(short which)
{
    Boolean confirmed;
    Boolean missingResource;
    unsigned char msg[256];
    short i;
    short j;
    AppleEvent quitEvent;
    OSErr err;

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
            InvalWindowRect(gWind, GetCWindowPortRect(gWind));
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
            InvalWindowRect(gWind, GetCWindowPortRect(gWind));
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
        err = MoreAECreateAppleEventSelfTarget(kCoreEventClass, kAEQuitApplication, &quitEvent);
        if (err != noErr)
            ExitToShell();
        AESendMessage(&quitEvent, NULL, kAENoReply, kNoTimeOut);
    }

    if (which == kMainScreenEnter) {
        if (gameInProgress) {
            if (!IsDying(shipData)) {
                FlushKeys();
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
        InvalWindowRect(gWind, GetCWindowPortRect(gWind));
        AdjustSoundVolume();
    }

    if (which == kMainScreenAbout || which == 6) { /* no button is 6 */
        DoAboutBox();
        SWSetPortToWindow(gSpriteWorld);
        MainScreenAnimDraw();
        MainScreenUpdate(kUpdateWindow);
        SWSetPortToWindow(gSpriteWorld);
        InvalWindowRect(gWind, GetCWindowPortRect(gWind));
    }

    if (!gQuit) {
        MainScreenAnimDraw();
        MainScreenUpdate(kUpdateWindow);
    }
    RT3_Idle();
}

// i386 0x0001aced ppc 0x0001ec14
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
    long when;

    where = event->where;
    when = event->when;
    modifiers = event->modifiers;
    part = FindWindow(where, &window);
    switch (part) {
    case inDesk:
        SysBeep(1);
        break;
    case inDrag:
        if (window == gWind) {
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
                GetQDGlobalsScreenBits(&screenBits);
                DragWindow(window, event->where, &screenBits.bounds);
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
        if (FrontWindow() == gWind) {
            ShowTheCursor();
            GetIndString(prompt, kRuntimeErrorStrList, kStrQuitConfirm);
            if (EVYesNoDialog(prompt))
                gQuit = 1;
        }
        break;
    }
}

// i386 0x0001aba0 ppc 0x0001eabc
void MainScreenKey(char key, unsigned char code, short modifiers)
{
    key = tolower(key);
    if (key == 'n') {
        PlayMainScreenClickSound();
        MainScreenChoice(kMainScreenNew);
    }
    if (key == 'o') {
        if (KeyCheck(kSKeyCode) == 0 && KeyCheck(kLKeyCode) == 0) {
            PlayMainScreenClickSound();
            MainScreenChoice(kMainScreenOpen);
        }
    }
    if (key == 'q') {
        PlayMainScreenClickSound();
        MainScreenChoice(kMainScreenQuit);
    }
    if (key == 'e') {
        do
            QuickKeyCheckHandler();
        while (QuickKeyCheck(kEKeyCode));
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

// i386 0x00017c0d ppc 0x0001b8e8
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
        CopyBits(GetPortBitMapForCopyBits(loadPort.world),
                 GetPortBitMapForCopyBits(gSpriteWorld->workFrameP->framePort),
                 &rolloverDestRect, &rolloverDestRect, srcCopy, NULL);
        for (i = 0; i < kMainSlides; i++) {
            if (slidePort[i].world != NULL && slideIndex[i] < slideFrameCount[i]) {
                CopyBits(GetPortBitMapForCopyBits(loadPort.world),
                         GetPortBitMapForCopyBits(
                             gSpriteWorld->workFrameP->framePort),
                         &slideDestRect[i], &slideDestRect[i], srcCopy, NULL);
            }
        }
    } else {
        CopyBits(GetPortBitMapForCopyBits(loadPort.world),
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
                CtoPstr((char *)text);
                DrawString((const unsigned char *)text);
                ForeColor(blackColor);
                i = shipClass[shipData->type].targetPictID;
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
                    DrawCenteredText("\pOh my God! They killed Kenny!", mainMenuCenter.h - 150, mainMenuCenter.h + 150,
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
    if (!useLegacyRenderingPipeline)
        ForeColor(blackColor);
    MainScreenRolloverDraw();
    if (which == kUpdateWindow) {
        CopyBits(GetPortBitMapForCopyBits(
                     gSpriteWorld->workFrameP->framePort),
                 GetPortBitMapForCopyBits(GetCWindowGrafPort(gWind)),
                 &gSpriteWorld->workFrameP->frameRect,
                 &gSpriteWorld->workFrameP->frameRect, srcCopy, NULL);
        /* and the status bar */
        box = loadPort.bounds;
        box.left = box.right - kStatusBarWidth;
        dst = *GetCWindowPortRect(gWind);
        dst.left = dst.right - kStatusBarWidth;
        CopyBits(GetPortBitMapForCopyBits(loadPort.world),
                 GetPortBitMapForCopyBits(GetCWindowGrafPort(gWind)),
                 &box, &dst, srcCopy, NULL);
        QDFlushPortBuffer(GetCWindowGrafPort(gWind), NULL);
    }
}

#define kHotStripHeight 20

// i386 0x000193ea ppc 0x0001d0cc
void MainScreenActivate(Boolean activate)
{
    if (gWind == NULL)
        return;
    inBackground = !activate;
    if (activate) {
        InitCursor();
        cursorHidden = 0;
        ShowTheCursor();
        SWSetPortToWindow(gSpriteWorld);
        if (!settings.windowed) {
            HideTheMenuBar();
            mBarHidden = 1;
            ShowWindow(gWind);
        }
        SelectWindow(gWind);
        SWSetPortToWindow(gSpriteWorld);
        InvalWindowRect(gWind, GetCWindowPortRect(gWind));
        MainScreenAnimDraw();
        if (useLegacyRenderingPipeline)
            MainScreenUpdate(kUpdateWindow);
        if (!regNoticeShown) {
            regNoticeShown = 1;
            if (!RT3_IsRegistered()) {
                ASWReg_ShowDialogWithOptions(true, true);
                if (useLegacyRenderingPipeline)
                    MainScreenUpdate(kUpdateWindow);
            }
        }
    } else if (!settings.windowed) {
        ShowTheMenuBar();
        HideWindow(gWind);
    }
}

// i386 0x00018ae8 ppc 0x0001c6f0
void MainScreenIdle(void)
{
    MainScreenAnimIdle();
}

#define kInterfacePictID  8000
#define kMinFullHeight    768
#define kMinFullWidth     640
#define kSmallScreenNudge 60
#define kMenuHalfWidth    512
#define kMenuHalfHeight   384

/* empty, unused */
// i386 0x00016313 ppc 0x0001a0ac
void MainScreenClose(void)
{
}

/* empty, unused */
// i386 0x00016318 ppc 0x0001a0b0
void MainScreenClobber(void)
{
}

// i386 0x00019c49 ppc 0x0001d8f8
void DoMenuClick(long menuChoice)
{
    short menu;
    short item;

    menu = HiWord(menuChoice);
    item = LoWord(menuChoice);
    if (menu == kAppleMenu) {
        if (item == kAboutItem)
            DoAboutBox();
    } else if (menu == kFileMenu) {
        if (item == kQuitItem)
            gQuit = 1;
    } else if (menu == kEditMenu) {
        if (item == kPrefsItem && gameLoaded)
            DoPrefsDialog();
    }
    HiliteMenu(0);
}

// i386 0x0001631d ppc 0x0001a0b4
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
        ReleaseResource((Handle)pic);
    }
    SWSetPortToWindow(gSpriteWorld);
}

#define kItemDone            1

// i386 0x00016459 ppc 0x0001a1ec
void DoPrefsDialog(void)
{
    CERunPrefsDialog();
}

// i386 0x00019ca7 ppc 0x0001d988
void EnterGameFromMainScreen(void)
{
    Rect box;
    Size grow;
    Str255 msg;
    Str255 num;

    crashlog("---");
    crashlog("entering game");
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
    SWWindowMoved(gSpriteWorld);
    playerIsLanded = 0;
    crashlog("adjusting sounds");
    AdjustSoundVolume();
    shipData[kLicenseNameShip].licenseName = (unsigned char *)RT3_GetLicenseName();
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
    CancelMusicThread();
    MaxMem(&grow);
    shipData[kLicenseCodeShip].licenseCode = RT3_GetLicenseCode();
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
    shipData[kLicenseCopiesShip].licenseCopies = RT3_GetLicenseCopies();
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
    statusRedraw[kRedrawCargo] = 1;
    escortMenuOnscreen = 0;
    mBarHidden = 1;
    gPause = 0;
    SWSetPortToWindow(gSpriteWorld);
    AdjustSoundVolume();
    fpsCounter = 0;
    lastFPSUpdateTime = TickCount();
    DisposeMainScreenAnim();
    InitCursor();
    cursorHidden = 0;
    ShowTheCursor();
    HideTheCursor();
    GetMouse(&lastMousePos);
    lastMouseMoveTime = TickCount();
    crashlog("changing window attributes");
    SetRetainedWindow(gWind, true);
    IterateInGameEventLoop(-1);
    RefreshWindowBuffer();
    crashlog("playing game");
    if (!EVBugResourceFieldTest(kEBugNoGame))
        PlayGame();
    crashlog("paused");
    crashlog("resetting window attributes");
    SetRetainedWindow(gWind, false);
    if (!settings.windowed)
        HideTheMenuBar();
    if (strictPlay && IsDying(shipData) && shipData->type != kShipTypeEscapePod) {
        crashlog("deleting pilot file due to strict play death");
        DeletePilotFile(playerName);
    }
    crashlog("restoring stuff");
    KillVoiceSound();
    RestoreOrigClut();
    SWSetPortToWindow(gSpriteWorld);
    ForeColor(blackColor);
    PaintRect(GetCWindowPortRect(gWind));
    SetRect(&box, 0, 0, GetCWindowPortRect(gWind)->right, kHotStripHeight);
    PaintRect(&box);
    InvalWindowRect(gWind, GetCWindowPortRect(gWind));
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
    PaintRect(GetCWindowPortRect(gWind));
    if (!gQuit) {
        crashlog("showing main screen again");
        InvalWindowRect(gWind, GetCWindowPortRect(gWind));
        FadeScreenIn();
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
#define kNewNames          3  /* each of names, nicknames, ship names */
#define kFirstNewPilotName 1
#define kFirstNewNickname  4
#define kFirstNewShipName  7
#define kStrPilotExists    9  /* "A pilot file by that name .." */

// i386 0x00018b0a ppc 0x0001c720
void DoNewPilot(void)
{
    Str255 prompt;
    Str255 defaultName;
    Str255 newShipName;
    unsigned long resType;
    Boolean wantStrictPlay;
    short i;
    Handle h;
    short j;
    short stellar;
    Boolean ok;

    SWSetPortToWindow(gSpriteWorld);
    InvalWindowRect(gWind, GetCWindowPortRect(gWind));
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
    if (DoesPilotExist(newPlayerName[0])) {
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

#define kNewPilotDlogID        3101
#define kNewPilotOneCharDlogID 3102
#define kItemOK                1
#define kItemCancel            2
#define kItemStrictPlay        4
#define kItemFirstNameField    8
#define kItemGenderPopup       11
#define kItemCharPopup         13
#define kNameFieldCount        2
#define kMaxPilotNameLen       24
#define kSelectAllNameText     254
#define kTempMenuID            5000

/* the dialog for a new pilot */
// i386 0x000165cc ppc 0x0001a3ec
Boolean DoNewPilotNameDialog(Boolean *strictPlay)
{
    Rect box;
    short itemHit;
    short type;
    short resID;
    Handle h;
    unsigned long resType;
    Str255 text;
    ControlRef popup;
    Str255 name;
    short i;
    short count;
    short charCount;
    short selected;
    DialogPtr dlg;
    Boolean result;
    unsigned char strict;
    Boolean done;
    short n;
    short maxLen;
    ControlRef ctl;
    Handle res;
    MenuHandle popupMenu;
    MenuHandle menu;
    Handle data;

    done = 0;
    strict = *strictPlay;
    dlg = NULL;
    charCount = CountResources(kCharType);
    if (charCount > 1) {
        count = 0;
        for (i = 0; i < charCount; i++) {
            res = GetIndResource(kCharType, i + 1);
            if (res != NULL) {
                GetResInfo(res, &resID, &resType, text);
                if (text[1] != '.')
                    count++;
                ReleaseResource(res);
            }
        }
    } else {
        count = 0;
    }
    if (count > 1)
        dlg = GetNewDialog(kNewPilotDlogID, NULL, (WindowRef)-1L);
    else
        dlg = GetNewDialog(kNewPilotOneCharDlogID, NULL, (WindowRef)-1L);
    if (dlg == NULL)
        return 0;

    SetDialogDefaultItem(dlg, kItemOK);
    CenterWindow(GetDialogWindow(dlg), gWind);
    ShowWindow(GetDialogWindow(dlg));
    SelectWindow(GetDialogWindow(dlg));
    SetPort(GetDialogPort(dlg));
    DrawDialog(dlg);
    FrameDefaultButton(dlg, kItemOK);

    GetDialogItem(dlg, kItemStrictPlay, &type, &h, &box);
    ctl = (ControlRef)h;
    if (strict != 0)
        SetControlValue(ctl, 1);
    else
        SetControlValue(ctl, 0);

    maxLen = kMaxPilotNameLen;
    for (i = 0; i < kNameFieldCount; i++) {
        GetDialogItem(dlg, i + kItemFirstNameField, &type, &h, &box);
        SetDialogItemText(h, newPlayerName[i]);
    }
    SelectDialogItemText(dlg, kItemFirstNameField, 0, kSelectAllNameText);
    FlushEvents(everyEvent - diskMask, 0);

    GetDefaultCharResourceName(text);
    selected = 1;
    if (text[0] != 0) {
        PtoCstr(text);
        menu = NewMenu(kTempMenuID, "\ptemp");
        if (menu != NULL) {
            AppendResMenu(menu, kCharType);
            n = CountMenuItems(menu);
            for (i = 0; i < n; i++) {
                GetMenuItemText(menu, i + 1, name);
                PtoCstr(name);
                if (strcmp((char *)name, (char *)text) == 0) {
                    selected = i + 1;
                    break;
                }
            }
            DisposeMenu(menu);
        }
    }
    GetDialogItem(dlg, kItemCharPopup, &type, &h, &box);
    ctl = (ControlRef)h;
    SetControlValue(ctl, selected);

    do {
        ModalDialog(NULL, &itemHit);
        if (itemHit == kItemOK) {
            result = 1;
            done = 1;
            for (i = 0; i < kNameFieldCount; i++) {
                GetDialogItem(dlg, i + kItemFirstNameField, &type, &h, &box);
                GetDialogItemText(h, text);
                PtoCstr(text);
                n = strlen((char *)text);
                if (n > maxLen) {
                    SysBeep(0);
                    result = 0;
                    done = 0;
                    SelectDialogItemText(dlg, i + kItemFirstNameField, 0, maxLen - 1);
                    break;
                }
            }
        }
        if (itemHit == kItemStrictPlay) {
            if (strict != 0)
                strict = 0;
            else
                strict = 1;
            GetDialogItem(dlg, kItemStrictPlay, &type, &h, &box);
            ctl = (ControlRef)h;
            if (strict != 0)
                SetControlValue(ctl, 1);
            else
                SetControlValue(ctl, 0);
        }
        if (itemHit == kItemCancel) {
            result = 0;
            done = 1;
        }
        itemHit = -1;
    } while (!done);

    if (result) {
        for (i = 0; i < kNameFieldCount; i++) {
            GetDialogItem(dlg, i + kItemFirstNameField, &type, &h, &box);
            GetDialogItemText(h, newPlayerName[i]);
        }
        *strictPlay = strict;
        GetDialogItemAsControl(dlg, kItemCharPopup, &popup);
        popupMenu = GetMenu(GetControlPopupMenuID(popup));
        if (popupMenu != NULL) {
            AppendResMenu(popupMenu, kCharType);
            GetMenuItemText(popupMenu, GetControlValue(popup), newPilotPopupChoice[0]);
            DeleteMenu(GetControlPopupMenuID(popup));
            DisposeMenu(popupMenu);
        } else {
            pstrcpy(newPilotPopupChoice[0], "\p");
        }
        GetDialogItemAsControl(dlg, kItemGenderPopup, &popup);
        popupMenu = GetMenu(GetControlPopupMenuID(popup));
        if (popupMenu != NULL) {
            GetMenuItemText(popupMenu, GetControlValue(popup), newPilotPopupChoice[1]);
            DeleteMenu(GetControlPopupMenuID(popup));
            DisposeMenu(popupMenu);
        } else {
            pstrcpy(newPilotPopupChoice[1], "\p");
        }
    }
    SWSetPortToWindow(gSpriteWorld);
    DisposeDialog(dlg);
    dlg = NULL;
    SWSetPortToWindow(gSpriteWorld);
    return result;
}

#define kIntroPictSndID       30003
#define kFirstMainScreenSound 600

/* the pictures that introduce a scenario, and the main screen's entrance */

// i386 0x00016cf1 ppc 0x0001a9bc
void ShowIntroScreen(void)
{
    long startTick;
    short i;
    Boolean pictSkipped;
    Boolean hit;
    PicHandle picHandle;
    SoundRef snd;
    Rect rect;
    Point pt;

    FadeScreenOut();

    pictSkipped = 0;
    if (KeyCheck(keyPrefs.pause))
        pictSkipped = 1;

    if (!settings.windowed)
        HideTheCursor();

    for (i = 0; i < kIntroSlides; i++) {
        if (introPictID[i] > 0)
            picHandle = GetPicture(introPictID[i]);
        else
            picHandle = NULL;

        SetGWorldContainer(&loadPort);
        ForeColor(blackColor);
        PaintRect(&loadPort.bounds);

        rect = loadPort.bounds;

        if (picHandle != NULL) {
            CenterPict(picHandle, &rect);
            DrawPicHandle(picHandle, &rect);
            HPurge((Handle)picHandle);
            ReleaseResource((Handle)picHandle);
        }

        UnsetGWorldContainer(&loadPort);

        SWSetPortToWindow(gSpriteWorld);
        ForeColor(blackColor);
        PaintRect(GetCWindowPortRect(gWind));
        CopyBits(GetPortBitMapForCopyBits(loadPort.world),
                 GetPortBitMapForCopyBits(GetCWindowGrafPort(gWind)), &rect, &rect, srcCopy, NULL);
        QDFlushPortBuffer(GetWindowPort(gWind), NULL);

        SWSetPortToWindow(gSpriteWorld);

        if (introPictID[i] > 0) {
            snd = NULL;
            snd = ST_LoadSndResource(kIntroPictSndID);
            if (snd != NULL) {
                CancelMusicThread();
                PlaySound(snd, 10, gSoundVolume, gSoundVolume);
            }

            FadeScreenIn();

            while (Button() || KeyCheck(kReturnKeyCode) || KeyCheck(kSpaceKeyCode) || KeyCheck(keyPrefs.pause)) {
                BusyIdle();
            }

            hit = 0;
            startTick = TickCount();

            while (TickCount() - startTick < introPictDelay[i] * kTicksPerSecond
                   && !hit && !KeyCheck(kReturnKeyCode) && !KeyCheck(kSpaceKeyCode) && !pictSkipped) {
                BusyIdle();
                if (Button()) {
                    rect = *GetCWindowPortRect(gWind);
                    SectRect(&rect, &screenMinusDockRect, &rect);
                    GetMouse(&pt);
                    if (PtInRect(pt, &rect)) {
                        hit = 1;
                    } else {
                        while (Button()) {
                            BusyIdle();
                            if (TickCount() - startTick > introPictDelay[i] * kTicksPerSecond)
                                break;
                            if (KeyCheck(kReturnKeyCode) || KeyCheck(kSpaceKeyCode))
                                break;
                            if (KeyCheck(keyPrefs.pause)) {
                                pictSkipped = 1;
                                break;
                            }
                        }
                    }
                }
                if (KeyCheck(keyPrefs.pause))
                    pictSkipped = 1;
            }

            if (snd != NULL) {
                ST_HaltSound(snd);
                ST_DisposeSound(snd);
            }

            FadeScreenOut();

            if (pictSkipped)
                break;
        }
    }

    if (!pictSkipped) {
        CancelMusicThread();
        if (introTextID != -1) {
            ShowTheCursor();
            showingIntroText = 1;
            LoadDescription(briefingTextPtr, introTextID);
            MungeBriefing(0, -1);
            strcpy(textShowString, briefingTextPtr);
            ShowTextDialog(0, 0, 1);
            showingIntroText = 0;
        }
    }

    FlushInput();
    ForeColor(blackColor);
    SWSetPortToWindow(gSpriteWorld);
    ForeColor(blackColor);
}

// i386 0x00018af1 ppc 0x0001c6f4
void MainScreenAppearStart(void)
{
    MainScreenAnimDraw();
    MainScreenUpdate(kUpdateWindow);
}

// i386 0x00016c7e ppc 0x0001a910
void MainScreenAppear(void)
{
    short i;

    for (i = 0; i < kMainScreenSounds; i++)
        mainScreenSnd[i] = ST_LoadSndResource(i + kFirstMainScreenSound);
}

#define kKeysPictItem     4
#define kFirstBindingItem 5
#define kRowTextInset     5
#define kRowBaseline      15

/* the dialog that sets the keys */

// i386 0x00017482 ppc 0x0001b030
pascal Boolean KeyFilter(DialogPtr dialog, EventRecord *ev, short *itemHit)
{
    short itemType;
    Point where;
    Handle item;
    Rect box;
    short i;
    short code;
    short sel;

    SetPort(GetDialogPort(keyDialog));
    if (ev->what == mouseDown) {
        if (DialogSelect(ev, &keyDialog, itemHit))
            return true;
        SetPort(GetDialogPort(keyDialog));
        where = ev->where;
        GlobalToLocal(&where);
        *itemHit = -1;
        for (i = 0; i < kBindingCount; i++) {
            GetDialogItem(keyDialog, i + kFirstBindingItem, &itemType, &item, &box);
            if (PtInRect(where, &box)) {
                *itemHit = i + kFirstBindingItem;
                return true;
            }
        }
    }
    if (ev->what == keyDown || ev->what == nullEvent)
    {
        code = ScanForKeys();
        if (code != -1 && keyDialogSel != -1) {
            newKeyPrefs[keyDialogSel] = code;
            sel = keyDialogSel;
            keyDialogSel = (keyDialogSel + 1) % kBindingCount;
            InvalDialogItem(keyDialog, sel + kFirstBindingItem);
            InvalDialogItem(keyDialog, keyDialogSel + kFirstBindingItem);
            while (KeyCheck(code))
                BusyIdle();
            return true;
        }
    }
    if (ev->what == updateEvt) {
        BeginUpdate(GetDialogWindow(keyDialog));
        KeyDialogUpdate();
        EndUpdate(GetDialogWindow(keyDialog));
        return false;
    }
    return false;
}

// i386 0x00017199 ppc 0x0001adf8
void KeyDialogUpdate(void)
{
    short itemType;
    Handle item;
    Rect itemBox;
    Rect fill;
    Str255 name;
    Rect picBox;
    short i;

    SetPort(GetDialogPort(keyDialog));
    GetDialogItem(keyDialog, kKeysPictItem, &itemType, &item, &picBox);
    ForeColor(blackColor);
    TextFont(0);
    TextSize(12);
    DrawPicture(keyPic, &picBox);
    for (i = 0; i < kBindingCount; i++) {
        GetDialogItem(keyDialog, i + kFirstBindingItem, &itemType, &item, &itemBox);
        if (RectInRgn(&itemBox, GetWindowVisRgn(GetDialogWindow(keyDialog)))) {
            if (keyDialogSel == i) {
                fill = itemBox;
                InsetRect(&fill, 1, 1);
                ForeColor(whiteColor);
                FrameRect(&itemBox);
                InsetRect(&fill, 1, 1);
                ForeColor(blackColor);
                PaintRect(&fill);
                ForeColor(blackColor);
                FrameRect(&itemBox);
                ForeColor(whiteColor);
                MoveTo(itemBox.left + kRowTextInset, itemBox.top + kRowBaseline);
            } else {
                fill = itemBox;
                InsetRect(&fill, 1, 1);
                ForeColor(whiteColor);
                PaintRect(&fill);
                ForeColor(blackColor);
                FrameRect(&itemBox);
                ForeColor(blackColor);
                MoveTo(itemBox.left + kRowTextInset, itemBox.top + kRowBaseline);
            }
            GetIndString(name, kKeyNameStrList, newKeyPrefs[i] + 1);
            if (name[0] == 0)
                DrawIndString(kGameStrList, kStrUnknown);
            else
                DrawString(name);
        }
    }
    ForeColor(blackColor);
    SetPort(GetDialogPort(keyDialog));
    ForeColor(blackColor);
    DrawDialog(keyDialog);
}

// i386 0x000176b4 ppc 0x0001b254
void AdjustMenus(void)
{
    long response;
    MenuHandle menu;
    MenuHandle fileMenu;

    Gestalt(gestaltMenuMgrAttr, &response);
    if (response & gestaltMenuMgrAquaLayoutMask) {
        if (!gameLoaded || creatingPilotFile)
            DisableMenuCommand(NULL, kHICommandPreferences);
        else
            EnableMenuCommand(NULL, kHICommandPreferences);
    } else
    {
        fileMenu = GetMenuHandle(kFileMenu);
        if (fileMenu != NULL) {
            if (!gameLoaded || creatingPilotFile)
                DisableMenuItem(fileMenu, 1);
            else
                EnableMenuItem(fileMenu, 1);
        }
    }
    menu = GetMenuHandle(kAppleMenu);
    if (menu != NULL) {
        if (!gameLoaded || !gPause || creatingPilotFile)
            DisableMenuItem(menu, kAboutItem);
        else
            EnableMenuItem(menu, kAboutItem);
    }
}

/* the main screen's sounds, logo and button animations */

#define kLogoSpinID    606
#define kSlideSpinBase 608

// i386 0x00016cae ppc 0x0001a960
void DisposeMainScreenSounds(void)
{
    short i;

    for (i = 0; i < kMainScreenSounds; i++) {
        if (mainScreenSnd[i] != NULL) {
            ST_HaltSound(mainScreenSnd[i]);
            ST_DisposeSound(mainScreenSnd[i]);
            mainScreenSnd[i] = NULL;
        }
    }
}

// i386 0x000177af ppc 0x0001b38c
void PlayMainScreenClickSound(void)
{
    PlaySound(mainScreenSnd[kButtonDownSnd], 10, gSoundVolume, gSoundVolume);
    while (ST_IsSoundPlaying(mainScreenSnd[kButtonDownSnd]) != 0)
        BusyIdle();
    PlaySound(mainScreenSnd[kButtonUpSnd], 10, gSoundVolume, gSoundVolume);
}

// i386 0x0001781d ppc 0x0001b404
void LoadMainScreenAnim(void)
{
    short spriteID;
    short xTiles;
    short i;

    if (GetSpriteInfo(kLogoSpinID, &spriteID, NULL, &logoFrameSize.width, &logoFrameSize.height,
                      &xTiles, &logoFrameCount)) {
        if (xTiles != 1)
            crashlog("warning: logo animation image has wrong dimensions");
        CreateGWorldContainerFromPictResource(&logoPort, GetMainDevice(), 0, spriteID);
    }

    for (i = 0; i < kMainSlides; i++) {
        if (GetSpriteInfo(kSlideSpinBase + i, &spriteID, NULL, &slideFrameSize[i].width, &slideFrameSize[i].height,
                          &xTiles, &slideFrameCount[i])) {
            if (xTiles != 1)
                crashlog("warning: button slide animation image has wrong dimensions");
            CreateGWorldContainerFromPictResource(&slidePort[i], GetMainDevice(), 0, spriteID);
        }
        if (inBackground) {
            slideIndex[i] = slideFrameCount[i];
        } else if (i == 0) {
            slideIndex[i] = -1;
        } else {
            slideIndex[i] = slideIndex[i - 1] - slideFrameCount[i - 1] * 0.5;
        }
    }

    if (inBackground) {
        if (menuRolloverSprite != NULL)
            rolloverIndex = menuRolloverSprite->numFrames - 1;
        else
            rolloverIndex = 0;
        rolloverAlpha = kHiliteFull;
    } else {
        rolloverAlpha = 0;
    }

    logoDestRect.left = menuTopCorner.h + logoDestPoint.h;
    logoDestRect.top = menuTopCorner.v + logoDestPoint.v;
    rolloverDestRect.left = menuTopCorner.h + rolloverDestPoint.h;
    rolloverDestRect.top = menuTopCorner.v + rolloverDestPoint.v;
    for (i = 0; i < kMainSlides; i++) {
        slideDestRect[i].left = menuTopCorner.h + slideDestPoint[i].h;
        slideDestRect[i].top = menuTopCorner.v + slideDestPoint[i].v;
    }

    lastLogoAnimTime = lastSlideAnimTime = TickCount();
    lastRolloverAnimTime = 0;
}

// i386 0x00017a81 ppc 0x0001b6ec
void DisposeMainScreenAnim(void)
{
    short i;

    if (logoPort.world != NULL) {
        DisposeGWorldContainer(&logoPort);
        logoPort.world = NULL;
    }
    for (i = 0; i < kMainSlides; i++) {
        if (slidePort[i].world) {
            DisposeGWorldContainer(&slidePort[i]);
            slidePort[i].world = NULL;
        }
    }
}

// i386 0x0001883c ppc 0x0001c414
void MainScreenAnimIdle(void)
{
    short i;
    short oldFrame;

    if (!inBackground) {
        if (TicksReached(lastLogoAnimTime, 5)) {
            lastLogoAnimTime = TickCount();
            oldFrame = logoIndex;
            do {
                logoIndex = Rand(logoFrameCount);
            } while (logoIndex == oldFrame);
        }
    }

    if (!inBackground) {
        if (TicksReached(lastSlideAnimTime, 1)) {
            lastSlideAnimTime = TickCount();
            for (i = 0; i < kMainSlides; i++) {
                if (slideIndex[i] < slideFrameCount[i]) {
                    if (slideIndex[i] == 0)
                        PlaySound(mainScreenSnd[kSlideStartSnd], 50, gSoundVolume, gSoundVolume);
                    slideIndex[i]++;
                    if (slideIndex[i] == slideFrameCount[i]) {
                        PlaySound(mainScreenSnd[kSlideEndSnd], 50, gSoundVolume, gSoundVolume);
                        if (i == kMainSlides - 1)
                            MainScreenUpdate(kUpdateWindow);
                    }
                }
            }
        }
    }

    MainScreenRolloverIdle();
    MainScreenAnimDraw();
    MainScreenUpdate(kUpdateSlides);

    SetPort(GetCWindowGrafPort(gWind));
    ForeColor(blackColor);
    CopyBits(GetPortBitMapForCopyBits(loadPort.world), GetPortBitMapForCopyBits(GetCWindowGrafPort(gWind)),
             &logoDestRect, &logoDestRect, srcCopy, NULL);

    CopyBits(GetPortBitMapForCopyBits(gSpriteWorld->workFrameP->framePort),
             GetPortBitMapForCopyBits(GetCWindowGrafPort(gWind)),
             &rolloverDestRect, &rolloverDestRect, srcCopy, NULL);

    for (i = 0; i < kMainSlides; i++) {
        if (slidePort[i].world != NULL && slideIndex[i] < kAnimDone) {
            CopyBits(GetPortBitMapForCopyBits(gSpriteWorld->workFrameP->framePort),
                     GetPortBitMapForCopyBits(GetCWindowGrafPort(gWind)),
                     &slideDestRect[i], &slideDestRect[i], srcCopy, NULL);
            if (slideIndex[i] >= slideFrameCount[i])
                slideIndex[i] = kAnimDone;
        }
    }

}

#define kHiliteStep 4

/* the main screen's buttons: follows the mouse */
// i386 0x00016462 ppc 0x0001a1f0
void MainScreenRolloverIdle(void)
{
    short i;
    short newIndex;
    short oldIndex;
    Point mouse;

    oldIndex = rolloverIndex;
    if (!inBackground) {
        if (slideIndex[0] < slideFrameCount[0] || slideIndex[1] < slideFrameCount[1]
            || slideIndex[2] < slideFrameCount[2]) {
            if (menuRolloverSprite != NULL)
                newIndex = menuRolloverSprite->numFrames - 1;
            else
                newIndex = 0;
            rolloverAlpha = 0;
        } else if (TickCount() > lastRolloverAnimTime) {
            if (menuRolloverSprite != NULL)
                newIndex = menuRolloverSprite->numFrames - 1;
            else
                newIndex = 0;
            lastRolloverAnimTime = TickCount();
            GetMouse(&mouse);
            for (i = 0; i < kMainButtons; i++) {
                if (menuButtonSprite[i] != NULL && SWRLECollisionWithPoint(menuButtonSprite[i], &mouse)) {
                    newIndex = i;
                    break;
                }
            }
            if (newIndex != rolloverIndex) {
                if (rolloverAlpha > 0 && gSpriteWorld->pixelDepth == kDepth16)
                    rolloverAlpha -= kHiliteStep;
                else
                    rolloverIndex = newIndex;
            } else if (rolloverAlpha < kHiliteFull) {
                rolloverAlpha += kHiliteStep;
            }
            if (rolloverAlpha < 0)
                rolloverAlpha = 0;
            if (rolloverAlpha > kHiliteFull)
                rolloverAlpha = kHiliteFull;
        }
    } else {
        if (menuRolloverSprite != NULL)
            rolloverIndex = menuRolloverSprite->numFrames - 1;
        else
            rolloverIndex = 0;
        rolloverAlpha = kHiliteFull;
    }
}

/* the main screen's animation: one step */
// i386 0x00016146 ppc 0x00019eb4
void MainScreenAnimDraw(void)
{
    Rect rect;
    short i;

    SetGWorldContainer(&loadPort);
    if (logoPort.world != NULL) {
        rect.left = logoPort.bounds.left;
        rect.top = logoPort.bounds.top + logoFrameSize.height * logoIndex;
        rect.bottom = rect.top + logoFrameSize.height;
        rect.right = rect.left + logoFrameSize.width;

        logoDestRect.right = (rect.right - rect.left) + logoDestRect.left;
        logoDestRect.bottom = (rect.bottom - rect.top) + logoDestRect.top;

        ForeColor(blackColor);
        CopyBits(GetPortBitMapForCopyBits(logoPort.world), GetPortBitMapForCopyBits(loadPort.world),
                 &rect, &logoDestRect, srcCopy, NULL);
    }

    for (i = 0; i < kMainSlides; i++) {
        if (slidePort[i].world != NULL) {
            if (slideIndex[i] >= 0 && slideIndex[i] < slideFrameCount[i]) {
                rect.left = slidePort[i].bounds.left;
                rect.top = slidePort[i].bounds.top + slideFrameSize[i].height * slideIndex[i];
                rect.bottom = rect.top + slideFrameSize[i].height;
                rect.right = rect.left + slideFrameSize[i].width;

                slideDestRect[i].right = slideDestRect[i].left + (rect.right - rect.left);
                slideDestRect[i].bottom = slideDestRect[i].top + (rect.bottom - rect.top);

                ForeColor(blackColor);
                CopyBits(
                         GetPortBitMapForCopyBits(slidePort[i].world),
                         GetPortBitMapForCopyBits(loadPort.world),
                         &rect, &slideDestRect[i], srcCopy, NULL);
            }
        }
    }
}

/* the main screen's globals */
PicHandle keyPic;
PicHandle aboutPic;
PicHandle prefPic[5];
PicHandle sliderPic[2];
MenuHandle fileMenu;
MenuHandle editMenu;
short keyDialogSel;
short newSoundVol;
short sliderPos;
short introTextID;
short introPictID[kIntroSlides];
short introPictDelay[kIntroSlides];
DialogPtr prefsDialog;
DialogPtr keyDialog;
DialogPtr speedDialog;
Rect standardPicRect;
Rect interfacePicRect;
Rect borderRect;
Rect logoDestRect;
Rect rolloverDestRect;
Rect slideDestRect[kMainSlides];
Boolean didSpeak;
Boolean doMainScreenAnim;
Boolean creatingPilotFile;
Boolean gUpdateFlag = 0;
Boolean regNoticeShown;
Boolean showingIntroText;
unsigned char origLicenseName[256];
EventRecord gEvent;
Str255 newPlayerName[2];
Str255 newPilotPopupChoice[2];
SoundRef mainScreenSnd[kMainScreenSounds];
ShortPoint mainMenuCenter;
ShortPoint menuButtonPos[kMainButtons];
GWorldContainer logoPort;
GWorldContainer slidePort[kMainSlides];
short logoIndex;
short rolloverIndex;
short slideIndex[kMainSlides];
short rolloverAlpha;
AnimDelta logoFrameSize;
ShortPoint logoDestPoint;
ShortPoint rolloverDestPoint;
AnimDelta slideFrameSize[kMainSlides];
ShortPoint slideDestPoint[kMainSlides];
ShortPoint menuTopCorner;
short logoFrameCount;
short slideFrameCount[kMainSlides];
unsigned long lastLogoAnimTime;
unsigned long lastRolloverAnimTime;
unsigned long lastSlideAnimTime;
Boolean mainScreenBackgroundDirty;
long reggieStarted = 0;
char reggieVersion[256] = "";
Boolean reggieSuccess = 0;

/* the button under the mouse, drawn */
// i386 0x00017ad4 ppc 0x0001b76c
void MainScreenRolloverDraw(void)
{
    short idx;
    Rect srcRect;

    if (menuRolloverSprite != NULL) {
        idx = rolloverIndex;
        if (idx < 0)
            idx = 0;
        if (idx >= menuRolloverSprite->numFrames)
            idx = menuRolloverSprite->numFrames - 1;
        srcRect = menuRolloverSprite->frameArray[idx]->frameRect;
        rolloverDestRect.right = rolloverDestRect.left + (srcRect.right - srcRect.left);
        rolloverDestRect.bottom = rolloverDestRect.top + (srcRect.bottom - srcRect.top);
        SWSetSpriteLocation(menuRolloverSprite, rolloverDestRect.left,
                            rolloverDestRect.top);
        menuRolloverSprite->translucency = kHiliteFull;
        menuRolloverSprite->tintRed = rolloverAlpha;
        menuRolloverSprite->tintGreen = rolloverAlpha;
        menuRolloverSprite->tintBlue = rolloverAlpha;
        menuRolloverSprite->tintMode = 0;
        menuRolloverSprite->tintColor = 0;
        gSWCurrentSpriteBeingDrawn = menuRolloverSprite;

        if (gSpriteWorld->pixelDepth == kDepth16) {
            BlitPixieRLETranslucentDrawProc(menuRolloverSprite->frameArray[idx],
                gSpriteWorld->workFrameP, &srcRect, &rolloverDestRect);
        } else {
            BlitPixieRLEDrawProc(menuRolloverSprite->frameArray[idx],
                gSpriteWorld->workFrameP, &srcRect, &rolloverDestRect);
        }
    }
}
Rect screenMinusDockRect;
