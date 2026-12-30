/* the spaceport bar, its news and its race */
#include <stddef.h>
#include <string.h>

#include "macport.h"
#include "gametypes.h"
#include "shipobj.h"
#include "resources.h"
#include "gameconst.h"
#include "ai.h"
#include "dialogs.h"
#include "sound.h"
#include "game.h"
#include "stellar.h"
#include "gameutil.h"
#include "missions.h"
#include "player.h"
#include "render.h"
#include "ships.h"
#include "burger.h"
#include "ce.h"
#include "rt3_ev_nova.h"

#define kBarDlogID          1021    /* with a portrait */
#define kPlainBarDlogID     1013
#define kBarPictID          8504
#define kPlainBarPictID     8503
#define kBarLeaveItem       1
#define kBarRaceItem        2
#define kBarNewsItem        3
#define kBarHireItem        5
#define kBarOfferItem       6       /* a mission offer falls due */
#define kBarDescItem        7
#define kBarPortraitItem    8
#define kBarMapItem         8       /* the map quick key */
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
int32_t raceBetAmount;

// FUNCTION: EVNOVA 0x0047c8e0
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
    missionOfferTime = ReadTick() + 15;
    lastRaceWinner = -1;
    strncpy(barDescText, "", 3);
    LoadDescription(barDescText, shipData->targetStellar + kBarDescBase);
    barPic = NULL;
    if (descResourcePictId >= kFirstResourceID)
        barPic = GetPicture(descResourcePictId);
    barDialog = NULL;
    if (barPic != NULL)
        barDialog = GetNewDialog(kBarDlogID, BarDialogUpdate, BarFilter);
    else
        barDialog = GetNewDialog(kPlainBarDlogID, BarDialogUpdate, BarFilter);
    if (barDialog == NULL)
        return;
    if (barPic != NULL)
        barBackgroundPic = GetPicture(kBarPictID);
    else
        barBackgroundPic = GetPicture(kPlainBarPictID);
    CenterWindow(FrontWindow(barDialog), FrontWindow(portDialog));
    ShowWindowNoFlash(FrontWindow(barDialog));
    FlushEvents(everyEvent - diskMask, 0);
    SetDialogGWorld(barDialog);
    RedrawDialog(barDialog);
    BarDialogUpdate();
    SelectWindow(FrontWindow(barDialog));
    BringToFront(FrontWindow(barDialog));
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
            }
            PortDialogUpdate();
            SetDialogGWorld(barDialog);
            BarDialogUpdate();
        }
        if (itemHit == kBarNewsItem) {
            SetDialogGWorld(barDialog);
            DrawBarButtons(-1);
            DoNewsDialog();
            PortDialogUpdate();
            SetDialogGWorld(barDialog);
            BarDialogUpdate();
        }
        if (itemHit == kBarHireItem) {
            if (CanHireEscorts()) {
                SetDialogGWorld(barDialog);
                DrawBarButtons(-1);
                shipBuyMode = kModeHireShip;
                DoShipyardDialog();
                ShipStatsToSystemInfo();
                DrawStatusCargo();
                RedrawDialogs(1);
            }
        }
        if (itemHit == kBarOfferItem) {
            if (OfferMissionFromPort(kBarVenue)) {
                SetDialogGWorld(portDialog);
                PortDialogUpdate();
                SetDialogGWorld(barDialog);
                BarDialogUpdate();
            }
        }
        if (itemHit == kBarMapItem) {
            hypergateMapMode = 0;
            DoSystemMap();
            shipData->targetStellar = savedStellar;
            shipData->navTargetKind = savedTargetKind;
            UpdateAllPortDialogs();
            SetDialogGWorld(barDialog);
            RedrawDialog(barDialog);
        }
        if (itemHit == kBarPlayerInfoItem) {
            DoPlayerInfoDialog();
            UpdateAllPortDialogs();
            SetDialogGWorld(barDialog);
            RedrawDialog(barDialog);
        }
        if (itemHit == kBarMissionInfoItem) {
            CountListedMissions(shown, i);
            if (shown > 0) {
                DoMissionInfoDialog();
                SetDialogGWorld(portDialog);
                RedrawDialog(portDialog);
                UpdateAllPortDialogs();
                SetDialogGWorld(barDialog);
                RedrawDialog(barDialog);
            }
        }
    } while (!done);
    if (barBackgroundPic != NULL) {
        QDReleaseResource(barBackgroundPic);
        barBackgroundPic = NULL;
    }
    if (barPic != NULL) {
        QDReleaseResource(barPic);
        barPic = NULL;
    }
    DisposeDialogNoFlash(barDialog);
    barDialog = NULL;
    ResetMissionOfferVenue();
}

#define kCommercialStrList   8100
#define kGenericNewsStrList  8101    /* used when there is no other news */
#define kStrDisasterAt       60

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

// FUNCTION: EVNOVA 0x0047cdb0
Boolean BarFilter(int32_t unused, EventRecord *ev, short *itemHit)
{
    Point where;
    short button;
    int key;

    if (absquatulateStr[0] != 0) {
        ev->what = kMouseDown;
        *itemHit = kBarLeaveItem;
        return 1;
    }
    if (ev->what == kKeyDown) {
        QuickKeyCheckHandler();
        if (QuickKeyCheck(keyPrefs.map)) {
            ev->what = kMouseDown;
            *itemHit = kBarMapItem;
            return 1;
        }
        if (QuickKeyCheck(keyPrefs.playerInfo) && infoDialog == NULL) {
            ev->what = kMouseDown;
            *itemHit = kBarPlayerInfoItem;
            return 1;
        }
        if (QuickKeyCheck(keyPrefs.missions) && missionInfoDialog == NULL) {
            ev->what = kMouseDown;
            *itemHit = kBarMissionInfoItem;
            return 1;
        }
        key = ev->message & charCodeMask;
        if (IsDoneKey(key)) {
            *itemHit = kBarLeaveItem;
            return 1;
        }
        key = tolower(key);
        if (key == 'g' || key == 'r') {
            ev->what = kMouseDown;
            *itemHit = kBarRaceItem;
            return 1;
        }
        if (key == 'w' || key == 'n') {
            ev->what = kMouseDown;
            *itemHit = kBarNewsItem;
            return 1;
        }
        if (key == 'h' || key == 'e') {
            ev->what = kMouseDown;
            *itemHit = kBarHireItem;
            return 1;
        }
    }
    if (ev->what == kMouseDown) {
        where = ev->where;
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
    if (ReadTick() >= missionOfferTime) {
        *itemHit = kBarOfferItem;
        missionOfferTime = ReadTick() + Rand(30) + 30;
        return 1;
    }
    if (ev->what == kUpdateEvt) {
        BarDialogUpdate();
        return 0;
    }
    return 0;
}

// FUNCTION: EVNOVA 0x0047cfe0
void BarDialogUpdate(void)
{
    Rect box;
    short itemType;
    Handle item;

    SetGWorldContainer(&loadPort);
    TextFont(smallTextFont);
    TextSize(smallTextSize);
    RGBForeColor(blackColor);
    PaintDialogBackground(barDialog, barBackgroundPic);
    if (barPic != NULL) {
        GetDialogItem(barDialog, kBarPortraitItem, &itemType, &item, &box);
        RGBForeColor(blackColor);
        DrawPicHandle(barPic, &box);
    }
    GetDialogItem(barDialog, kBarDescItem, &itemType, &item, &box);
    RGBForeColor(blackColor);
    TextFont(smallTextFont);
    TextSize(smallTextSize);
    TETextBox(barDescText, strlen(barDescText), &box, 0);
    InvertRect(&box);
    RGBForeColor(blackColor);
    DrawBarButtons(-1);
    SWSetPortToWindow(gSpriteWorld);
    SetDialogGWorld(barDialog);
    RGBForeColor(blackColor);
    CopyLoadPortToDialog(barDialog, NULL);
}

// FUNCTION: EVNOVA 0x0047d180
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
    newsDialog = GetNewDialog(kNewsDlogID, NewsDialogUpdate, NewsDialogFilter);
    if (newsDialog == NULL)
        return;
    CenterWindow(FrontWindow(newsDialog), FrontWindow(barDialog));
    ShowWindowNoFlash(FrontWindow(newsDialog));
    SetDialogGWorld(newsDialog);
    FlushEvents(everyEvent - diskMask, 0);
    NewsDialogUpdate();
    SelectWindow(FrontWindow(newsDialog));
    BringToFront(FrontWindow(newsDialog));
    done = 0;
    do {
        if (gQuit != 0)
            done = 1;
        MyModalDialog(newsDialog, NewsDialogFilter, &itemHit, NULL);
        if (itemHit == kNewsDoneItem)
            done = 1;
    } while (!done);
    QDReleaseResource(newsPic);
    newsPic = NULL;
    DisposeDialogNoFlash(newsDialog);
    newsDialog = NULL;
    FlushAllInput();
    PlaySound(beepSnd[kBeepShort], 1, gSoundVolume, gSoundVolume);
}

// FUNCTION: EVNOVA 0x0047d370
void NewsDialogUpdate(void)
{
    Rect box;
    Rect bounds;

    SetGWorldContainer(&loadPort);
    TextFont(smallTextFont);
    TextSize(smallTextSize);
    RGBForeColor(blackColor);
    PaintRect(GetDialogPortRect(newsDialog));
    DrawPicHandle(newsPic, GetDialogPortRect(newsDialog));
    SetRect(&box, GetDialogPortRect(newsDialog)->left + CE_Scale(kTextInset), /* F12.40 */
            GetDialogPortRect(newsDialog)->top + CE_Scale(kTitleTop),
            GetDialogPortRect(newsDialog)->right - CE_Scale(kTextInset),
            GetDialogPortRect(newsDialog)->top + CE_Scale(kTitleBottom));
    TETextBox(sponsorString, strlen(sponsorString), &box, 0);
    InvertRect(&box);
    SetRect(&box, GetDialogPortRect(newsDialog)->left + CE_Scale(kTextInset), /* F12.41 */
            GetDialogPortRect(newsDialog)->top + CE_Scale(kBodyTop),
            GetDialogPortRect(newsDialog)->right - CE_Scale(kTextInset),
            GetDialogPortRect(newsDialog)->bottom - CE_Scale(kBodyMargin));
    TETextBox(newsString, strlen(newsString), &box, 0);
    InvertRect(&box);
    SWSetPortToWindow(gSpriteWorld);
    SetDialogGWorld(newsDialog);
    RGBForeColor(blackColor);
    CopyLoadPortToDialog(newsDialog, NULL);
}

// FUNCTION: EVNOVA 0x0047d560
Boolean NewsDialogFilter(int32_t unused, EventRecord *ev, short *itemHit)
{
    int key;
    Point where;

    *itemHit = -1;
    if (ev->what == kKeyDown) {
        key = ev->message & charCodeMask;
        if (IsDoneKey(key)) {
            *itemHit = kNewsDoneItem;
            return 1;
        }
    }
    if (ev->what == kMouseDown) {
        where = ev->where;
        SetDialogGWorld(newsDialog);
        if (PtInRectPoint(where, GetDialogPortRect(newsDialog)) != 0) {
            *itemHit = kNewsDoneItem;
            return 1;
        }
    }
    if (ev->what == kUpdateEvt) {
        NewsDialogUpdate();
        return 0;
    }
    return 0;
}

// FUNCTION: EVNOVA 0x0047d600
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

// FUNCTION: EVNOVA 0x0047dc50
void DoRaceDialog(void)
{
    short itemHit;
    Boolean done;
    short i;
    short j;
    int32_t payout;
    int32_t credits;

    raceDialog = NULL;
    raceDialog = GetNewDialog(kRaceDlogID, RaceDialogUpdate, RaceFilter);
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
    CenterWindow(FrontWindow(raceDialog), FrontWindow(portDialog));
    ShowWindowNoFlash(FrontWindow(raceDialog));
    FlushEvents(everyEvent - diskMask, 0);
    SetDialogGWorld(raceDialog);
    RedrawDialog(raceDialog);
    RaceDialogUpdate();
    SelectWindow(FrontWindow(raceDialog));
    BringToFront(FrontWindow(raceDialog));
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
            SetDialogGWorld(raceDialog);
            RaceDialogUpdate();
        }
        if (itemHit >= kRaceFirstButton && itemHit < kRaceFirstButton + kRacers) {
            if (AltKeyCheck()) {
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
                RedrawDialog(raceDialog);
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
            SetDialogGWorld(raceDialog);
            RedrawDialog(raceDialog);
            RaceDialogUpdate();
        }
    } while (!done);
    if (raceBackgroundPic != NULL) {
        QDReleaseResource(raceBackgroundPic);
        raceBackgroundPic = NULL;
    }
    for (i = 0; i < kRacers; i++) {
        for (j = 0; j <= kRacerPicts - 1; j++) {
            if (raceButtonPic[i][j] != NULL) {
                QDReleaseResource(raceButtonPic[i][j]);
                raceButtonPic[i][j] = NULL;
            }
        }
    }
    DisposeDialogNoFlash(raceDialog);
    raceDialog = NULL;
}

// FUNCTION: EVNOVA 0x0047e150
Boolean RaceFilter(int32_t unused, EventRecord *ev, short *itemHit)
{
    int key;
    Point where;
    short button;

    if (ev->what == kKeyDown) {
        key = ev->message & charCodeMask;
        if (IsDoneKey(key)) {
            *itemHit = kRaceDoneItem;
            return 1;
        }
    }
    if (ev->what == kMouseDown) {
        where = ev->where;
        RaceDialogUpdate();
        button = TrackRaceButtons(where);
        if (button >= 0 && button < kRaceButtons) {
            *itemHit = button + 1;
            return 1;
        }
        *itemHit = -1;
        return 1;
    }
    if (ev->what == kUpdateEvt) {
        RaceDialogUpdate();
        return 0;
    }
    return 0;
}

// FUNCTION: EVNOVA 0x0047e1e0
void RaceDialogUpdate(void)
{
    Rect bounds;

    SetGWorldContainer(&loadPort);
    TextFont(smallTextFont);
    TextSize(smallTextSize);
    RGBForeColor(blackColor);
    PaintDialogBackground(raceDialog, raceBackgroundPic);
    RGBForeColor(blackColor);
    DrawRaceButtons(-1);
    SWSetPortToWindow(gSpriteWorld);
    SetDialogGWorld(raceDialog);
    RGBForeColor(blackColor);
    CopyLoadPortToDialog(raceDialog, NULL);
}
