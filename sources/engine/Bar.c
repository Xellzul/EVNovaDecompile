/* the spaceport bar, its news and its race */
#include "ai.h"
#include "dialogs.h"
#include "sound.h"
#include "game.h"
#include "stellar.h"
#include "gameutil.h"
#include "missions.h"
#include "player.h"
#include "ships.h"

#define kBarDlogID          1021  /* with a portrait */
#define kPlainBarDlogID     1013
#define kBarPictID          8504
#define kPlainBarPictID     8503
#define kBarLeaveItem       1
#define kBarRaceItem        2
#define kBarNewsItem        3
#define kBarHireItem        5
#define kBarOfferItem       6     /* a mission offer falls due */
#define kBarDescItem        7
#define kBarPortraitItem    8
#define kBarMapItem         8     /* the map quick key */
#define kBarPlayerInfoItem  9
#define kBarMissionInfoItem 10

PicHandle newsPic;
PicHandle barPic;
PicHandle barBackgroundPic;
PicHandle raceBackgroundPic;
PicHandle raceButtonPic[kRacers][kRacerPicts];
DialogPtr barDialog;
DialogPtr newsDialog;
DialogPtr raceDialog;
char barDescText[2048];
char newsString[2048];
char sponsorString[256];
Rect slotOffRect;
short racePick;
short raceWinner;
short lastRaceWinner;
short raceCount;
SoundRef slotBlipSnd;
SoundRef slotLockSnd;
long raceBetAmount;

// i386 0x00048ef5 ppc 0x00051898
void DoBarDialog(void)
{
    short itemHit;
    short savedStellar;
    short savedTargetKind;
    Boolean done;
    short i;
    short shown;

    done = 0;
    savedStellar = shipData->targetStellar;
    savedTargetKind = shipData->navTargetKind;
    RandomizeNewsDialog();
    missionsOutside = kBarVenue;
    offeringFromShip = 0;
    if (dockedPortMissions[kOutsideMissions][0] == -1)
        nextPortMission = -1;
    else
        nextPortMission = 0;
    missionOfferTime = TickCount() + 15;
    lastRaceWinner = -1;
    strncpy(barDescText, "", 3);
    LoadDescription(barDescText, shipData->targetStellar + kBarDescBase);
    barPic = NULL;
    if (descResourcePictId >= kFirstResourceID)
        barPic = GetPicture(descResourcePictId);
    barDialog = NULL;
    if (barPic != NULL)
        barDialog = GetNewDialog(kBarDlogID, NULL, (WindowRef)-1L);
    else
        barDialog = GetNewDialog(kPlainBarDlogID, NULL, (WindowRef)-1L);
    if (barDialog == NULL)
        return;
    if (barPic != NULL)
        barBackgroundPic = GetPicture(kBarPictID);
    else
        barBackgroundPic = GetPicture(kPlainBarPictID);
    CenterWindow(GetDialogWindow(barDialog), GetDialogWindow(portDialog));
    ShowWindowNoFlash(GetDialogWindow(barDialog));
    FlushEvents(everyEvent - diskMask, 0);
    SetPort(GetDialogPort(barDialog));
    InvalWindowRect(GetDialogWindow(barDialog), GetDialogPortRect(barDialog));
    BarDialogUpdate();
    SelectWindow(GetDialogWindow(barDialog));
    BringToFront(GetDialogWindow(barDialog));
    do {
        if (gQuit != 0)
            done = 1;
        MyModalDialog(barDialog, BarFilter, &itemHit, NULL);
        if (itemHit == kBarLeaveItem)
            done = 1;
        if (itemHit == kBarRaceItem) {
            if (shipData->credits > 0) {
                DoRaceDialog();
            } else {
                strcpy(textShowString, "");
                StrcatIndCString(textShowString, kGameStrList, kStrNotEnoughToBet);
                ShowTextDialog(0, 0, 0);
                RefreshSAT();
            }
            PortDialogUpdate();
            SetPort(GetDialogPort(barDialog));
            BarDialogUpdate();
        }
        if (itemHit == kBarNewsItem) {
            SetPort(GetDialogPort(barDialog));
            DrawBarButtons(-1);
            DoNewsDialog();
            PortDialogUpdate();
            SetPort(GetDialogPort(barDialog));
            BarDialogUpdate();
        }
        if (itemHit == kBarHireItem) {
            if (CanHireEscorts()) {
                SetPort(GetDialogPort(barDialog));
                DrawBarButtons(-1);
                shipBuyMode = kModeHireShip;
                DoShipyardDialog();
                ShipStatsToSystemInfo();
                DrawStatusCargo();
                PortDialogUpdate();
                SetPort(GetDialogPort(barDialog));
                BarDialogUpdate();
            }
        }
        if (itemHit == kBarOfferItem) {
            if (OfferMissionFromPort(kBarVenue)) {
                SetPort(GetDialogPort(portDialog));
                PortDialogUpdate();
                SetPort(GetDialogPort(barDialog));
                BarDialogUpdate();
            }
        }
        if (itemHit == kBarMapItem) {
            hypergateMapMode = 0;
            DoSystemMap();
            shipData->targetStellar = savedStellar;
            shipData->navTargetKind = savedTargetKind;
            UpdateAllPortDialogs();
            SetPort(GetDialogPort(barDialog));
            InvalWindowRect(GetDialogWindow(barDialog), GetDialogPortRect(barDialog));
        }
        if (itemHit == kBarPlayerInfoItem) {
            DoPlayerInfoDialog();
            UpdateAllPortDialogs();
            SetPort(GetDialogPort(barDialog));
            InvalWindowRect(GetDialogWindow(barDialog), GetDialogPortRect(barDialog));
        }
        if (itemHit == kBarMissionInfoItem) {
            CountListedMissions(shown, i);
            if (shown > 0) {
                DoMissionInfoDialog();
                SetPort(GetDialogPort(portDialog));
                InvalWindowRect(GetDialogWindow(portDialog), GetDialogPortRect(portDialog));
                UpdateAllPortDialogs();
                SetPort(GetDialogPort(barDialog));
                InvalWindowRect(GetDialogWindow(barDialog), GetDialogPortRect(barDialog));
            }
        }
    } while (!done);
    if (barBackgroundPic != NULL) {
        ReleaseResource((Handle)barBackgroundPic);
        barBackgroundPic = NULL;
    }
    if (barPic != NULL) {
        ReleaseResource((Handle)barPic);
        barPic = NULL;
    }
    DisposeDialogNoFlash(barDialog);
    barDialog = NULL;
    RefreshSAT();
    ResetMissionOfferVenue();
}

#define kCommercialStrList  8100
#define kGenericNewsStrList 8101  /* used when there is no other news */
#define kStrDisasterAt      60

#define kNewsDlogID        1014
#define kRaceDlogID        1023
#define kDefaultNewsPictID 9000
#define kRaceBackdropPict  8529
#define kRaceRunnerPict    8530   /* +i per racer, +10 per animation frame */
#define kNewsDoneItem      1
#define kRaceDoneItem      1
#define kRaceHelpItem      2
#define kRaceFirstButton   3      /* itemHit 3..6 pick a racer */
#define kRaceHelpDesc      32764
#define kRaceResultDesc    32760  /* + the winning racer */
#define kRacePayoutOdds    4
#define kMaxRaceBet        10000
#define kQuickRaceBet      1000
#define kTitleTop          140
#define kTitleBottom       180
#define kBodyTop           170
#define kTextInset         10
#define kBodyMargin        4

/* a key that acts like a click leaves as a mouseDown */

// i386 0x00047a4b ppc 0x000503e8
pascal Boolean BarFilter(long unused, EventRecord *ev, short *itemHit)
{
    Point where;
    short button;
    char key;

    if (absquatulateStr[0] != 0) {
        ev->what = mouseDown;
        *itemHit = kBarLeaveItem;
        return 1;
    }
    if (ev->what == keyDown) {
        QuickKeyCheckHandler();
        if (QuickKeyCheck(keyPrefs.map)) {
            ev->what = mouseDown;
            *itemHit = kBarMapItem;
            return 1;
        }
        if (QuickKeyCheck(keyPrefs.playerInfo) && infoDialog == NULL) {
            ev->what = mouseDown;
            *itemHit = kBarPlayerInfoItem;
            return 1;
        }
        if (QuickKeyCheck(keyPrefs.missions) && missionInfoDialog == NULL) {
            ev->what = mouseDown;
            *itemHit = kBarMissionInfoItem;
            return 1;
        }
        key = (ev->message & keyCodeMask) >> 8;
        if (IsDoneKey(key)) {
            *itemHit = kBarLeaveItem;
            return 1;
        }
        if (key == kGKeyCode || key == kRKeyCode) {
            ev->what = mouseDown;
            *itemHit = kBarRaceItem;
            return 1;
        }
        if (key == kWKeyCode || key == kNKeyCode) {
            ev->what = mouseDown;
            *itemHit = kBarNewsItem;
            return 1;
        }
        if (key == kHKeyCode || key == kEKeyCode) {
            ev->what = mouseDown;
            *itemHit = kBarHireItem;
            return 1;
        }
    }
    if (ev->what == mouseDown) {
        where = ev->where;
        GlobalToLocal(&where);
        BarDialogUpdate();
        button = TrackBarButtons(where);
        if (button == 0) {
            *itemHit = kBarLeaveItem;
            return 1;
        }
        if (button == 1) {
            *itemHit = kBarRaceItem;
            return 1;
        }
        if (button == 2) {
            *itemHit = kBarNewsItem;
            return 1;
        }
        if (button == 4) {
            *itemHit = kBarHireItem;
            return 1;
        }
        *itemHit = -1;
        return 1;
    }
    if (TickCount() >= missionOfferTime) {
        *itemHit = kBarOfferItem;
        missionOfferTime = TickCount() + Rand(30) + 30;
        return 1;
    }
    if (ev->what == updateEvt) {
        BeginUpdate(GetDialogWindow(barDialog));
        BarDialogUpdate();
        EndUpdate(GetDialogWindow(barDialog));
        return 0;
    }
    return 0;
}

// i386 0x000477e8 ppc 0x0005020c
void BarDialogUpdate(void)
{
    Rect box;
    short itemType;
    Handle item;

    SetGWorldContainer(&loadPort);
    TextFont(smallTextFont);
    TextSize(smallTextSize);
    ForeColor(blackColor);
    PaintDialogBackground(barDialog, barBackgroundPic);
    if (barPic != NULL) {
        GetDialogItem(barDialog, kBarPortraitItem, &itemType, &item, &box);
        ForeColor(blackColor);
        DrawPicHandle(barPic, &box);
    }
    GetDialogItem(barDialog, kBarDescItem, &itemType, &item, &box);
    ForeColor(blackColor);
    TextFont(smallTextFont);
    TextSize(smallTextSize);
    TETextBox(barDescText, strlen(barDescText), &box, 0);
    InvertRect(&box);
    ForeColor(blackColor);
    DrawBarButtons(-1);
    SWSetPortToWindow(gSpriteWorld);
    SetPort(GetDialogPort(barDialog));
    ForeColor(blackColor);
    CopyLoadPortToDialog(barDialog, NULL);
    QDFlushPortBuffer(GetWindowGrafPort(GetDialogWindow(barDialog)), NULL);
}

// i386 0x00047f0a ppc 0x000508b8
void DoNewsDialog(void)
{
    Boolean done;
    short pictID;
    short itemHit;

    PlaySound(beepSnd[kBeepAttention], 1, gSoundVolume, gSoundVolume);
    pictID = kDefaultNewsPictID;
    if (dockedPort->govt != -1) {
        if (govtData[dockedPort->govt].newsPict != -1)
            pictID = govtData[dockedPort->govt].newsPict;
    }
    newsPic = GetPicture(pictID);
    if (newsPic == NULL && pictID != kDefaultNewsPictID)
        newsPic = GetPicture(kDefaultNewsPictID);
    newsDialog = NULL;
    newsDialog = GetNewDialog(kNewsDlogID, NULL, (WindowRef)-1L);
    if (newsDialog == NULL)
        return;
    CenterWindow(GetDialogWindow(newsDialog), GetDialogWindow(barDialog));
    ShowWindowNoFlash(GetDialogWindow(newsDialog));
    SetPort(GetDialogPort(newsDialog));
    FlushEvents(everyEvent - diskMask, 0);
    NewsDialogUpdate();
    SelectWindow(GetDialogWindow(newsDialog));
    BringToFront(GetDialogWindow(newsDialog));
    done = 0;
    do {
        if (gQuit != 0)
            done = 1;
        MyModalDialog(newsDialog, NewsDialogFilter, &itemHit, NULL);
        if (itemHit == kNewsDoneItem)
            done = 1;
    } while (!done);
    HPurge((Handle)newsPic);
    ReleaseResource((Handle)newsPic);
    newsPic = NULL;
    DisposeDialogNoFlash(newsDialog);
    newsDialog = NULL;
    FlushAllInput();
    PlaySound(beepSnd[kBeepShort], 1, gSoundVolume, gSoundVolume);
    RefreshSAT();
}

// i386 0x00047c57 ppc 0x00050688
void NewsDialogUpdate(void)
{
    Rect box;
    Rect bounds;

    SetGWorldContainer(&loadPort);
    TextFont(smallTextFont);
    TextSize(smallTextSize);
    ForeColor(blackColor);
    PaintRect(GetDialogPortRect(newsDialog));
    DrawPicHandle(newsPic, GetDialogPortRect(newsDialog));
    SetRect(&box, GetDialogPortRect(newsDialog)->left + kTextInset,
            GetDialogPortRect(newsDialog)->top + kTitleTop,
            GetDialogPortRect(newsDialog)->right - kTextInset,
            GetDialogPortRect(newsDialog)->top + kTitleBottom);
    TETextBox(sponsorString, strlen(sponsorString), &box, 0);
    InvertRect(&box);
    SetRect(&box, GetDialogPortRect(newsDialog)->left + kTextInset,
            GetDialogPortRect(newsDialog)->top + kBodyTop,
            GetDialogPortRect(newsDialog)->right - kTextInset,
            GetDialogPortRect(newsDialog)->bottom - kBodyMargin);
    TETextBox(newsString, strlen(newsString), &box, 0);
    InvertRect(&box);
    SWSetPortToWindow(gSpriteWorld);
    SetPort(GetDialogPort(newsDialog));
    ForeColor(blackColor);
    CopyLoadPortToDialog(newsDialog, NULL);
    QDFlushPortBuffer(GetDialogPort(newsDialog), NULL);
}

// i386 0x00048160 ppc 0x00050acc
pascal Boolean NewsDialogFilter(long unused, EventRecord *ev, short *itemHit)
{
    char key;
    Point where;

    *itemHit = -1;
    if (ev->what == keyDown) {
        key = (ev->message & keyCodeMask) >> 8;
        if (IsDoneKey(key)) {
            *itemHit = kNewsDoneItem;
            return 1;
        }
    }
    if (ev->what == mouseDown) {
        where = ev->where;
        SetPort(GetDialogPort(newsDialog));
        GlobalToLocal(&where);
        if (PtInRect(where, GetDialogPortRect(newsDialog)) != 0) {
            *itemHit = kNewsDoneItem;
            return 1;
        }
    }
    if (ev->what == updateEvt) {
        BeginUpdate(GetDialogWindow(newsDialog));
        NewsDialogUpdate();
        EndUpdate(GetDialogWindow(newsDialog));
        return 0;
    }
    return 0;
}

// i386 0x00048238 ppc 0x00050bd0
void RandomizeNewsDialog(void)
{
    short i;
    short j;
    short cronNewsID[kMaxCrons];
    Str255 line;
    Str255 tmp;
    Boolean cronActive[kMaxCrons];
    short eligible;
    short matching;
    Boolean anyGovtNews;
    Boolean anyActiveCron;

    CODE_PARITY(i, fakeLicenseCode); /* unused */

    GetRandomIndString((unsigned char *)sponsorString, kCommercialStrList);
    if ((unsigned char)sponsorString[0] != 0) {
        PtoCstr((unsigned char *)sponsorString);
    } else {
        strcpy(sponsorString, "");
        StrcatIndCString(sponsorString, kGameStrList, kStrTopNews);
    }

    strcpy(newsString, "");
    eligible = 0;
    matching = 0;
    for (i = 0; i < kMaxDisasters; i++) {
        if (disasterData[i].loaded != 0 && disasterData[i].countdown > 1) {
            eligible++;
            if (disasterData[i].stellarID == shipData[0].targetStellar || disasterData[i].stellar == -2)
                matching++;
        }
    }
    if (eligible > 0) {
        if (matching > 0) {
            do {
                i = Rand(kMaxDisasters);
            } while (disasterData[i].loaded == 0 || disasterData[i].countdown <= 1 ||
                     (disasterData[i].stellarID != shipData[0].targetStellar &&
                      disasterData[i].stellar != -2));
        } else {
            do {
                i = Rand(kMaxDisasters);
            } while (disasterData[i].loaded == 0 || disasterData[i].countdown <= 1);
        }
        pstrcpy(line, "\p");
        if (disasterData[i].stellarID != -1 && disasterData[i].name[0] != 0) {
            strcpy((char *)line, "");
            StrcatIndCString((char *)line, kGameStrList, kStrTopNews);
            strcat((char *)line, " ");
            pstrcpy(tmp, disasterData[i].name);
            PtoCstr(tmp);
            strcat((char *)line, (char *)tmp);
            strcat((char *)line, " ");
            StrcatIndCString((char *)line, kGameStrList, kStrHas);
            strcat((char *)line, " ");
            if (disasterData[i].amount > 0)
                StrcatIndCString((char *)line, kGameStrList, kStrRaised);
            else
                StrcatIndCString((char *)line, kGameStrList, kStrLowered);
            strcat((char *)line, " ");
            StrcatIndCString((char *)line, kGameStrList, kStrThePriceOf);
            strcat((char *)line, " ");
            pstrcpy(tmp, lcCargoName[disasterData[i].commodity]);
            PtoCstr(tmp);
            strcat((char *)line, (char *)tmp);
            strcat((char *)line, " ");
            StrcatIndCString((char *)line, kGameStrList, kStrDisasterAt);
            strcat((char *)line, " ");
            pstrcpy(tmp, (StringPtr)stellarData[disasterData[i].stellarID].name);
            PtoCstr(tmp);
            strcat((char *)line, (char *)tmp);
            strcat((char *)line, ".");
            strcpy(newsString, (char *)line);
        }
    }

    anyGovtNews = 0;
    anyActiveCron = 0;
    for (i = 0; i < kMaxCrons; i++) {
        cronNewsID[i] = -2;
        cronActive[i] = 0;
        if (cronEvent[i].active != 0 && cronEvent[i].loaded != 0 && cronEvent[i].holdoffCounter <= 0) {
            for (j = 0; j < kCronGovts; j++) {
                if (cronEvent[i].govts[j] != -1 &&
                    GovtAllies(cronEvent[i].govts[j], stellarData[shipData[0].targetStellar].govt)) {
                    cronNewsID[i] = cronEvent[i].govtValues[j];
                    if (cronNewsID[i] > 0)
                        anyGovtNews = 1;
                }
            }
            if (cronNewsID[i] < -1 && cronEvent[i].indNewsStr > 0) {
                cronActive[i] = 1;
                anyActiveCron = 1;
            }
        }
    }
    if (anyGovtNews || anyActiveCron) {
        if (anyGovtNews) {
            do {
                i = Rand(kMaxCrons);
            } while (cronNewsID[i] <= 0);
            GetRandomIndString((unsigned char *)newsString, cronNewsID[i]);
        } else {
            do {
                i = Rand(kMaxCrons);
            } while (cronActive[i] == 0);
            GetRandomIndString((unsigned char *)newsString, cronEvent[i].indNewsStr);
        }
        PtoCstr((unsigned char *)newsString);
    }
    if (strlen(newsString) == 0) {
        GetRandomIndString((unsigned char *)newsString, kGenericNewsStrList);
        if ((unsigned char)newsString[0] != 0) {
            PtoCstr((unsigned char *)newsString);
        } else {
            strcpy(newsString, (char *)"");
            StrcatIndCString(newsString, kGameStrList, kStrNoNews);
        }
    }
}

// i386 0x000489ca ppc 0x00051360
void DoRaceDialog(void)
{
    short itemHit;
    Boolean done;
    short i;
    short j;
    long payout;
    long credits;

    raceDialog = NULL;
    raceDialog = GetNewDialog(kRaceDlogID, NULL, (WindowRef)-1L);
    if (raceDialog == NULL)
        return;
    raceWinner = -1;
    racePick = -1;
    raceCount = 0;
    raceBackgroundPic = GetPicture(kRaceBackdropPict);
    for (i = 0; i < kRacers; i++) {
        raceButtonPic[i][0] = GetPicture(kRaceRunnerPict + i);
        raceButtonPic[i][1] = GetPicture(kRaceRunnerPict + 10 + i);
        raceButtonPic[i][2] = GetPicture(kRaceRunnerPict + 20 + i);
        raceButtonPic[i][3] = GetPicture(kRaceRunnerPict + 30 + i);
    }
    CenterWindow(GetDialogWindow(raceDialog), GetDialogWindow(portDialog));
    ShowWindowNoFlash(GetDialogWindow(raceDialog));
    FlushEvents(everyEvent - diskMask, 0);
    SetPort(GetDialogPort(raceDialog));
    InvalWindowRect(GetDialogWindow(raceDialog), GetDialogPortRect(raceDialog));
    RaceDialogUpdate();
    SelectWindow(GetDialogWindow(raceDialog));
    BringToFront(GetDialogWindow(raceDialog));
    done = 0;
    do {
        if (gQuit != 0)
            done = 1;
        MyModalDialog(raceDialog, RaceFilter, &itemHit, NULL);
        if (itemHit == kRaceDoneItem)
            done = 1;
        if (itemHit == kRaceHelpItem) {
            LoadDescription(textShowString, kRaceHelpDesc);
            ShowTextDialog(0, 0, 0);
            SetPort(GetDialogPort(raceDialog));
            RaceDialogUpdate();
        }
        if (itemHit >= kRaceFirstButton && itemHit < kRaceFirstButton + kRacers) {
            if (KeyCheck(kOptionKeyCode)) {
                if (shipData[0].credits > kMaxRaceBet)
                    credits = kMaxRaceBet;
                else
                    credits = shipData[0].credits;
                raceBetAmount = DoQuantityDialog(credits, kQtyBet);
            } else if (shipData[0].credits >= kQuickRaceBet)
                raceBetAmount = kQuickRaceBet;
            else
                raceBetAmount = shipData[0].credits;
            if (raceWinner == -1 && raceBetAmount > 0) {
                racePick = itemHit - kRaceFirstButton;
                shipData[0].credits -= raceBetAmount;
                statusRedraw[kRedrawCargo] = 1;
                DrawStatus();
                raceWinner = Rand(kRacers);
                if (raceWinner == lastRaceWinner) {
                    do {
                        raceWinner = Rand(kRacers);
                    } while (raceWinner == lastRaceWinner ||
                             raceWinner == racePick);
                }
                lastRaceWinner = raceWinner;
                raceCount++;
                InvalWindowRect(GetDialogWindow(raceDialog), GetDialogPortRect(raceDialog));
                LoadDescription(textShowString, raceWinner + kRaceResultDesc);
                if (raceWinner == racePick) {
                    payout = raceBetAmount * kRacePayoutOdds;
                    strcat(textShowString, "\r\r");
                    StrcatIndCString(textShowString, kGameStrList, kStrYourWinnings);
                    strcat(textShowString, ":  ");
                    StrcatCommaNumber(payout, textShowString);
                    strcat(textShowString, " ");
                    if (payout == 1)
                        strcat(textShowString, creditCString);
                    else
                        strcat(textShowString, creditsCString);
                    strcat(textShowString, ".");
                }
                ShowTextDialog(0, 0, 1);
                if (raceWinner == racePick) {
                    shipData[0].credits += payout;
                    statusRedraw[kRedrawCargo] = 1;
                    DrawStatus();
                }
            } else {
                raceWinner = -1;
                racePick = -1;
            }
            SetPort(GetDialogPort(raceDialog));
            InvalWindowRect(GetDialogWindow(raceDialog), GetDialogPortRect(raceDialog));
            RaceDialogUpdate();
        }
    } while (!done);
    if (raceBackgroundPic != NULL) {
        ReleaseResource((Handle)raceBackgroundPic);
        raceBackgroundPic = NULL;
    }
    for (i = 0; i < kRacers; i++) {
        for (j = 0; j <= kRacerPicts - 1; j++) {
            if (raceButtonPic[i][j] != NULL) {
                ReleaseResource((Handle)raceButtonPic[i][j]);
                raceButtonPic[i][j] = NULL;
            }
        }
    }
    DisposeDialogNoFlash(raceDialog);
    raceDialog = NULL;
}

// i386 0x0004890e ppc 0x00051284
pascal Boolean RaceFilter(long unused, EventRecord *ev, short *itemHit)
{
    char key;
    Point where;
    short button;

    if (ev->what == keyDown) {
        key = (ev->message & keyCodeMask) >> 8;
        if (IsDoneKey(key)) {
            *itemHit = kRaceDoneItem;
            return 1;
        }
        return 0;
    }
    if (ev->what == mouseDown) {
        where = ev->where;
        GlobalToLocal(&where);
        RaceDialogUpdate();
        button = TrackRaceButtons(where);
        if (button >= 0 && button < kRaceButtons) {
            *itemHit = button + 1;
            return 1;
        }
        *itemHit = -1;
        return 1;
    }
    if (ev->what == updateEvt) {
        BeginUpdate(GetDialogWindow(raceDialog));
        RaceDialogUpdate();
        EndUpdate(GetDialogWindow(raceDialog));
        return 0;
    }
    return 0;
}

// i386 0x0004879d ppc 0x0005115c
void RaceDialogUpdate(void)
{
    Rect bounds;

    SetGWorldContainer(&loadPort);
    TextFont(smallTextFont);
    TextSize(smallTextSize);
    ForeColor(blackColor);
    PaintDialogBackground(raceDialog, raceBackgroundPic);
    ForeColor(blackColor);
    DrawRaceButtons(-1);
    SWSetPortToWindow(gSpriteWorld);
    SetPort(GetDialogPort(raceDialog));
    ForeColor(blackColor);
    CopyLoadPortToDialog(raceDialog, NULL);
    QDFlushPortBuffer(GetWindowGrafPort(GetDialogWindow(raceDialog)), NULL);
}
