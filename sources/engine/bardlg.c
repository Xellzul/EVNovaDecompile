// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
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
#include "cefix.h"
#include "../mac/include/rt3_ev_nova.h"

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

NOVA_STATIC PicHandle newsPic;
NOVA_STATIC PicHandle barPic;
NOVA_STATIC PicHandle barBackgroundPic;
NOVA_STATIC PicHandle raceBackgroundPic;
PicHandle raceButtonPic[kRacers][kRacerPicts];
DialogPtr barDialog;
DialogPtr newsDialog;
DialogPtr raceDialog;
NOVA_STATIC char barDescText[2048];
NOVA_STATIC char newsString[2048];
#if !TARGET_OS_MAC && NOVA_VER <= 10006
NOVA_STATIC char sponsorString[255];
#else
NOVA_STATIC char sponsorString[256];
#endif
#if NOVA_VER > 10006
Rect slotOffRect;
#endif
NOVA_STATIC short racePick;
short raceWinner;
NOVA_STATIC short lastRaceWinner;
short raceCount;
#if NOVA_VER > 10006
SoundRef slotBlipSnd;
SoundRef slotLockSnd;
#endif
NOVA_STATIC int32_t raceBetAmount;

EXTERN_C_BEGIN

// FUNCTION: EVNOVA 0x0047c8e0
// MAC: _DoBarDialog i386 0x00048ef5 ppc 0x00051898
void DoBarDialog(void)
{
    short itemHit;
#if NOVA_VER > 10000
    short savedStellar;
    short savedTargetKind;
#endif
    Boolean done;
#if NOVA_VER > 10000
    short i;
    short shown;
#endif

    done = 0;
#if NOVA_VER > 10000
    savedStellar = shipData->targetStellar;
    savedTargetKind = shipData->navTargetKind;
#endif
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
                RefreshBehindDialog();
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
#if TARGET_OS_MAC
                PortDialogUpdate();
                SetDialogGWorld(barDialog);
                BarDialogUpdate();
#else
                RedrawDialogs(1);
#endif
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
#if NOVA_VER > 10000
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
#endif
    } while (!done);
    if (barBackgroundPic != NULL) {
        QDReleaseResource(barBackgroundPic);
        barBackgroundPic = NULL;
    }
    if (barPic != NULL) {
        QDReleaseResource(barPic);
#if NOVA_VER > 10008
        barPic = NULL;
#endif
    }
    DisposeDialogNoFlash(barDialog);
    barDialog = NULL;
    RefreshBehindDialog();
#if NOVA_VER > 10000
    ResetMissionOfferVenue();
#endif
}

#define kCommercialStrList   8100
#define kGenericNewsStrList  8101    /* used when there is no other news */
#define kStrDisasterAt       60

#define kNewsDlogID          1014
#define kRaceDlogID          1023
#define kDefaultNewsPictID   9000
#define kRaceBackdropPict    8529
#define kRaceRunnerPict      8530    /* +i per racer, +10 per animation frame */
#define kNewsDoneItem        1
#define kRaceDoneItem        1
#define kRaceHelpItem        2
#define kRaceFirstButton     3       /* itemHit 3..6 pick a racer */
#define kRaceHelpDesc        32764
#define kRaceResultDesc      32760   /* + the winning racer */
#define kRacePayoutOdds      4
#define kMaxRaceBet          10000
#define kQuickRaceBet        1000
#define kTitleTop     140
#define kTitleBottom  180
#define kBodyTop      170
#define kTextInset    10
#define kBodyMargin   4

/* a key that acts like a click leaves as a mouseDown */

// FUNCTION: EVNOVA 0x0047cdb0
// MAC: _BarFilter i386 0x00047a4b ppc 0x000503e8
pascal Boolean BarFilter(int32_t unused, EventRecord *ev, short *itemHit)
{
    Point where;
    short button;
    EventChar key;

    if (absquatulateStr[0] != 0) {
        ev->what = kMouseDown;
        *itemHit = kBarLeaveItem;
        return 1;
    }
    if (ev->what == kKeyDown) {
#if NOVA_VER > 10000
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
#endif
        key = FilterKeyOf(ev);
        if (IsDoneKey(key)) {
            *itemHit = kBarLeaveItem;
            return 1;
        }
#if NOVA_VER > 10004 && NOVA_VER <= 10010
        key = tolower(key);
#endif
        if (key == kGKey || key == kRKey) {
            ev->what = kMouseDown;
            *itemHit = kBarRaceItem;
            return 1;
        }
        if (key == kWKey || key == kNKey) {
            ev->what = kMouseDown;
            *itemHit = kBarNewsItem;
            return 1;
        }
        if (key == kHKey || key == kEKey) {
            ev->what = kMouseDown;
            *itemHit = kBarHireItem;
            return 1;
        }
    }
    if (ev->what == kMouseDown) {
        CopyPoint(where, ev->where);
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
    if (ReadTick() >= missionOfferTime) {
        *itemHit = kBarOfferItem;
        missionOfferTime = ReadTick() + Rand(30) + 30;
        return 1;
    }
    if (ev->what == kUpdateEvt) {
        BeginUpdate(GetDialogWindow(barDialog));
        BarDialogUpdate();
        EndUpdate(GetDialogWindow(barDialog));
        return 0;
    }
    return 0;
}

// FUNCTION: EVNOVA 0x0047cfe0
// MAC: _BarDialogUpdate i386 0x000477e8 ppc 0x0005020c
void BarDialogUpdate(void)
{
    Rect box;
    short itemType;
    Handle item;

    SetGWorldContainer(&loadPort);
    TextFont(smallTextFont);
    TextSize(smallTextSize);
    ForeColor(blackColor);
    PaintDialogBackground(barDialog, barBackgroundPic, &box);
    if (barPic != NULL) {
        GetDialogItemRect(barDialog, kBarPortraitItem, &itemType, &item, &box);
        ForeColor(blackColor);
        DrawPicHandle(barPic, &box);
    }
    GetDialogItemRect(barDialog, kBarDescItem, &itemType, &item, &box);
    ForeColor(blackColor);
    TextFont(smallTextFont);
    TextSize(smallTextSize);
    TETextBox(barDescText, strlen(barDescText), &box, 0);
    InvertRect(&box);
    ForeColor(blackColor);
    DrawBarButtons(-1);
    SWSetPortToWindow(gSpriteWorld);
    SetDialogGWorld(barDialog);
    ForeColor(blackColor);
    CopyLoadPortToDialog(barDialog, NULL, DialogPortRect(barDialog, &box));
#if TARGET_OS_MAC
    QDFlushPortBuffer(GetWindowGrafPort(GetDialogWindow(barDialog)), NULL);
#endif
}

// FUNCTION: EVNOVA 0x0047d180
// MAC: _DoNewsDialog i386 0x00047f0a ppc 0x000508b8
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
#if TARGET_OS_MAC || NOVA_VER > 10006
    newsDialog = NULL;
#endif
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
#if TARGET_OS_MAC
    HPurge((Handle)newsPic);
#endif
    QDReleaseResource(newsPic);
#if NOVA_VER > 10008
    newsPic = NULL;
#endif
    DisposeDialogNoFlash(newsDialog);
    newsDialog = NULL;
    FlushAllInput();
    PlaySound(beepSnd[kBeepShort], 1, gSoundVolume, gSoundVolume);
    RefreshBehindDialog();
}

// FUNCTION: EVNOVA 0x0047d370
// MAC: _NewsDialogUpdate i386 0x00047c57 ppc 0x00050688
void NewsDialogUpdate(void)
{
    Rect box;
    Rect bounds;

    SetGWorldContainer(&loadPort);
    TextFont(smallTextFont);
    TextSize(smallTextSize);
    ForeColor(blackColor);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    GetDialogPortRect(newsDialog, &bounds);
    PaintRect(&bounds);
    DrawPicHandle(newsPic, &bounds);
    SetRect(&box, bounds.left + kTextInset, bounds.top + kTitleTop,
            bounds.right - kTextInset, bounds.top + kTitleBottom);
#else
    PaintRect(GetDialogPortRect(newsDialog));
    DrawPicHandle(newsPic, GetDialogPortRect(newsDialog));
#ifdef CEFIX /* F12.40 */
    SetRect(&box, GetDialogPortRect(newsDialog)->left + CE_Scale(kTextInset),
            GetDialogPortRect(newsDialog)->top + CE_Scale(kTitleTop),
            GetDialogPortRect(newsDialog)->right - CE_Scale(kTextInset),
            GetDialogPortRect(newsDialog)->top + CE_Scale(kTitleBottom));
#else
    SetRect(&box, GetDialogPortRect(newsDialog)->left + kTextInset,
            GetDialogPortRect(newsDialog)->top + kTitleTop,
            GetDialogPortRect(newsDialog)->right - kTextInset,
            GetDialogPortRect(newsDialog)->top + kTitleBottom);
#endif
#endif
    TETextBox(sponsorString, strlen(sponsorString), &box, 0);
    InvertRect(&box);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    SetRect(&box, bounds.left + kTextInset, bounds.top + kBodyTop,
            bounds.right - kTextInset, bounds.bottom - kBodyMargin);
#elif defined(CEFIX) /* F12.41 */
    SetRect(&box, GetDialogPortRect(newsDialog)->left + CE_Scale(kTextInset),
            GetDialogPortRect(newsDialog)->top + CE_Scale(kBodyTop),
            GetDialogPortRect(newsDialog)->right - CE_Scale(kTextInset),
            GetDialogPortRect(newsDialog)->bottom - CE_Scale(kBodyMargin));
#else
    SetRect(&box, GetDialogPortRect(newsDialog)->left + kTextInset,
            GetDialogPortRect(newsDialog)->top + kBodyTop,
            GetDialogPortRect(newsDialog)->right - kTextInset,
            GetDialogPortRect(newsDialog)->bottom - kBodyMargin);
#endif
    TETextBox(newsString, strlen(newsString), &box, 0);
    InvertRect(&box);
    SWSetPortToWindow(gSpriteWorld);
    SetDialogGWorld(newsDialog);
    ForeColor(blackColor);
    CopyLoadPortToDialog(newsDialog, NULL, &bounds);
#if TARGET_OS_MAC
    QDFlushPortBuffer(GetDialogPort(newsDialog), NULL);
#endif
}

// FUNCTION: EVNOVA 0x0047d560
// MAC: _NewsDialogFilter i386 0x00048160 ppc 0x00050acc
pascal Boolean NewsDialogFilter(int32_t unused, EventRecord *ev, short *itemHit)
{
    EventChar key;
    Point where;
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    Rect box;
#endif

    *itemHit = -1;
    if (ev->what == kKeyDown) {
        key = FilterKeyOf(ev);
        if (IsDoneKey(key)) {
            *itemHit = kNewsDoneItem;
            return 1;
        }
    }
    if (ev->what == kMouseDown) {
        where = ev->where;
        SetDialogGWorld(newsDialog);
        GlobalToLocal(&where);
        if (PtInRectPoint(where, DialogPortRect(newsDialog, &box)) != 0) {
            *itemHit = kNewsDoneItem;
            return 1;
        }
    }
    if (ev->what == kUpdateEvt) {
        BeginUpdate(GetDialogWindow(newsDialog));
        NewsDialogUpdate();
        EndUpdate(GetDialogWindow(newsDialog));
        return 0;
    }
    return 0;
}

// FUNCTION: EVNOVA 0x0047d600
// MAC: _RandomizeNewsDialog i386 0x00048238 ppc 0x00050bd0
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
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    short newsID;
#endif

    CODE_PARITY(i, fakeLicenseCode); /* unused */

    GetRandomIndString((unsigned char *)sponsorString, kCommercialStrList);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    if (sponsorString[0] == 0) {
#else
    if ((unsigned char)sponsorString[0] != 0) {
        PtoCstr((unsigned char *)sponsorString);
    } else {
#endif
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
#if !TARGET_OS_MAC && NOVA_VER <= 10006
        pstrcpy(line, (unsigned char *)"\0");
#else
        pstrcpy(line, "\p");
#endif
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
#if NOVA_VER <= 10008
                    break;
#endif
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
#if !TARGET_OS_MAC && NOVA_VER <= 10006
            do {
                newsID = cronNewsID[Rand(kMaxCrons)];
            } while (newsID <= 0);
            GetRandomIndString((unsigned char *)newsString, newsID);
#else
            do {
                i = Rand(kMaxCrons);
            } while (cronNewsID[i] <= 0);
            GetRandomIndString((unsigned char *)newsString, cronNewsID[i]);
#endif
        } else {
            do {
                i = Rand(kMaxCrons);
            } while (cronActive[i] == 0);
            GetRandomIndString((unsigned char *)newsString, cronEvent[i].indNewsStr);
        }
#if TARGET_OS_MAC || NOVA_VER > 10006
        PtoCstr((unsigned char *)newsString);
#endif
    }
    if (strlen(newsString) == 0) {
        GetRandomIndString((unsigned char *)newsString, kGenericNewsStrList);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
        if (!newsString[0] > 0) { /* sic: the same as !newsString[0] */
#else
        if ((unsigned char)newsString[0] != 0) {
            PtoCstr((unsigned char *)newsString);
        } else {
#endif
            strcpy(newsString, (char *)"");
            StrcatIndCString(newsString, kGameStrList, kStrNoNews);
        }
    }
}

// FUNCTION: EVNOVA 0x0047dc50
// MAC: _DoRaceDialog i386 0x000489ca ppc 0x00051360
void DoRaceDialog(void)
{
    short itemHit;
    Boolean done;
    short i;
    short j;
    int32_t payout;
    int32_t credits;

#if TARGET_OS_MAC || NOVA_VER > 10006
    raceDialog = NULL;
#endif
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
#if NOVA_VER > 10008
                raceButtonPic[i][j] = NULL;
#endif
            }
        }
    }
    DisposeDialogNoFlash(raceDialog);
    raceDialog = NULL;
}

// FUNCTION: EVNOVA 0x0047e150
// MAC: _RaceFilter i386 0x0004890e ppc 0x00051284
pascal Boolean RaceFilter(int32_t unused, EventRecord *ev, short *itemHit)
{
    EventChar key;
    Point where;
    short button;

    if (ev->what == kKeyDown) {
        key = FilterKeyOf(ev);
        if (IsDoneKey(key)) {
            *itemHit = kRaceDoneItem;
            return 1;
        }
#if NOVA_VER > 10010
        return 0;
#endif
    }
    if (ev->what == kMouseDown) {
        CopyPoint(where, ev->where);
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
    if (ev->what == kUpdateEvt) {
        BeginUpdate(GetDialogWindow(raceDialog));
        RaceDialogUpdate();
        EndUpdate(GetDialogWindow(raceDialog));
        return 0;
    }
    return 0;
}

// FUNCTION: EVNOVA 0x0047e1e0
// MAC: _RaceDialogUpdate i386 0x0004879d ppc 0x0005115c
void RaceDialogUpdate(void)
{
    Rect bounds;

    SetGWorldContainer(&loadPort);
    TextFont(smallTextFont);
    TextSize(smallTextSize);
    ForeColor(blackColor);
    PaintDialogBackground(raceDialog, raceBackgroundPic, &bounds);
    ForeColor(blackColor);
    DrawRaceButtons(-1);
    SWSetPortToWindow(gSpriteWorld);
    SetDialogGWorld(raceDialog);
    ForeColor(blackColor);
    CopyLoadPortToDialog(raceDialog, NULL, &bounds);
#if TARGET_OS_MAC
    QDFlushPortBuffer(GetWindowGrafPort(GetDialogWindow(raceDialog)), NULL);
#endif
}

EXTERN_C_END
