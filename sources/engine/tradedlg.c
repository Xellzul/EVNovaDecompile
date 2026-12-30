/* the landing screen and its shops, the alerts, long texts, the player's record, movies, the escort menu. What stands where, in the order of the file:
   the commodity exchange                          DoTradeDialog to TradeDialogUpdate
   the outfitter                                   DoOutfitDialog to CanBuyOutfitItem
   the landing screen                              DoPortDialog, PortFilter, PortDialogUpdate
   the shipyard                                    DoShipyardDialog to ShipyardDialogUpdate
   a ship's description                            DoShipyardDescription to ShipDescDialogUpdate
   all of them                                     UpdateAllPortDialogs; IterateInGameEventLoop lets a dialog run
   alerts, a line of text asked for                EVNoteAlert, EVYesNoDialog, EVTextInputDialog
   to and from other programs                      SwitchedIn, SwitchedOut
   a captured ship                                 DoCapturedShipAssignmentDialog to CapturedAssignmentDialogUpdate
   a long text                                     ShowTextDialog; ScrollDialogText to TextDialogUpdate
   what the player can buy; the grid of pictures   CalcShipCanBuy, SetupListRects
   the player's record                             DoPlayerInfoDialog to SetupPlayerInfoText
   prices at a port                                ApplyPriceAndTechnologyFlux
   movies                                          StartLoopingMovie to PlayQTMovieFromDesc
   the escort menu                                 DrawEscortMenuInFrame, ShowEscortMenu
   how many                                        DoQuantityDialog */
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "macport.h"
#include "gametypes.h"
#include "shipobj.h"
#include "resources.h"
#include "gameconst.h"
#include "piratedcodes.h"
#include "dialogs.h"
#include "game.h"
#include "stellar.h"
#include "crashlog.h"
#include "gameutil.h"
#include "missions.h"
#include "player.h"
#include "render.h"
#include "ships.h"
#include "burger.h"
#include "sound.h"
#include "ce.h"
#include "ai.h"
#include "space.h"
#include "rt3_ev_nova.h"

#define kDoubleClickTicks   15
#define kMissionOfferSpread 30
#define kQuitQuestion       10      /* of STR# 140 */
#define kMaxIconLoads       3       /* an update; another one follows */

/* priceFluxMult[]: outfits and the ship traded in, ships bought or hired */
#define kOutfitPrices  0
#define kShipPrices    1
#define kLastPriceMult 1

PictCacheSlot iconCache[kPictCacheSlots];
DialogPtr alertDialog;
DialogPtr depthDialog;
DialogPtr loadingDialog;
DialogPtr tradeDialog;
DialogPtr portDialog;
DialogPtr qtyDialog;
DialogPtr textDialog;
DialogPtr outfitDialog;
DialogPtr outfitDescDialog;
DialogPtr shipyardDialog;
DialogPtr shipDescDialog;
DialogPtr infoDialog;
DialogPtr captureDialog;
char dialogDescTextPtr[8192];
short planetPicId;
short selOutfitItem;
short selShipyardItem;
short selOutfitListItem;
short selPlayerInfoMode;
short selShipListItem;
short lastClickItem;
short outfitScroll;
short shipyardScroll;
short shipBuyMode;
short loopingMovieResRefNum;
short junkType[2];
uint32_t lastClickTime;
float priceFluxMult[2];
PicHandle portBackgroundPic;
PicHandle bigShipPic;
PicHandle shipyardBackgroundPic;
PicHandle outfitBackgroundPic;
PicHandle shipDescBackgroundPic;
PicHandle captureBackgroundPic;
PicHandle tradeBackgroundPic;
PicHandle playerInfoBackgroundPic[kBackdropPicts];
PicHandle textDialogBackgroundPic[kBackdropPicts];
PicHandle previewPic;
SoundRef planetSnd;
Boolean canBuy;
Boolean canSell;
Boolean canDoMissions;
Boolean shipyardEgg;
Boolean didOutfit;
Boolean didBuyShip;
Boolean modKeyDown[2];
Boolean boughtMap;
Boolean boughtID;
Boolean onPlanet = 0;
Boolean canScrollTextUp;
Boolean canScrollTextDown;
Boolean portBuysNoOutfits;
unsigned char textInputString[256];
Rect listPicOffRect[kPictCacheSlots];
Rect listScreenRect[kGridCells];
Rect listPicScreenRect[kGridCells];
Movie loopingMovie = NULL;
TEHandle textDialogTextHandle;
uint32_t lastTextScrollTime;
uint32_t ambientNoiseDelay;
GWorldContainer iconsPort;
GWorldContainer planetPicContainer;
char playerInfoText[kInfoTexts][4096];
short nagCount;
short previewPicID;
RGBColor shopGridColor[2];
QTGWorldPtr gMovieBoxGWorld;
Rect gMovieBox;

#define kTradeDlogID   1001
#define kTradePictID   8510
#define kMaxTradeQty   32000
#define kTradeLot      10       /* tons a click, the option key asks */
#define kMinTradePrice 5

#define kTradeMapItem         2
#define kTradeHoldsItem       3
#define kTradeFirstRowItem    4
#define kTradeLastRowItem     11
#define kTradeCargoItem       12
#define kTradeNewsItem        15    /* the disasters' prices; hit when a mission offer falls due */
#define kTradePlayerInfoItem  16
#define kTradeMissionInfoItem 17

/* the six commodities, then the junk sold here and the junk bought here */
#define kTradeRows    8
#define kLastTradeRow 7

/* the low price is the base divided by it, the high one multiplied */
#define kPriceSpread          1.25
#define kPriceSpreadUnliked   1.1
#define kPriceSpreadDominated 1.5

// FUNCTION: EVNOVA 0x0048c730
void DoTradeDialog(void)
{
    short i;
    short savedStellar;
    short savedTargetKind;
    short itemHit;
    short mods;
    double mult;
    short j;
    short space;
    short maxSell;
    int32_t afford;
    int32_t qty;
    Boolean done;

    done = 0;
    savedStellar = shipData->targetStellar;
    savedTargetKind = shipData->navTargetKind;
    mult = kPriceSpread;
    if (dockedPort->govt != -1
        && playerRecord[dockedPort->system] < 0) {
        mult = kPriceSpreadUnliked;
    }
    if (dockedPort->dominated != 0) {
        mult = kPriceSpreadDominated;
    }
    for (i = 0; i <= kLastCommodity; i++) {
        portDemand[i] = CalcPortDemand(i, dockedPort->flags);
        tradePrice[i] = 0;
        if (portDemand[i] > 0) {
            if (portDemand[i] == kDemandLow)
                tradePrice[i] = basePrice[i] / mult;
            else if (portDemand[i] == kDemandMedium)
                tradePrice[i] = basePrice[i];
            else if (portDemand[i] == kDemandHigh)
                tradePrice[i] = basePrice[i] * mult;
            if (tradePrice[i] < kMinTradePrice)
                tradePrice[i] = kMinTradePrice;
        }
    }
    for (i = 0; i < kMaxDisasters; i++) {
        if (disasterData[i].loaded != 0 && disasterData[i].countdown > 0
            && disasterData[i].stellarID == shipData->targetStellar) {
            tradePrice[disasterData[i].commodity] =
                basePrice[disasterData[i].commodity];
            tradePrice[disasterData[i].commodity] += disasterData[i].amount;
            if (tradePrice[disasterData[i].commodity] < kMinTradePrice)
                tradePrice[disasterData[i].commodity] = kMinTradePrice;
        }
    }
    junkType[0] = -1;
    junkType[1] = -1;
    tradePrice[kFirstJunkItem] = tradePrice[kLastTradeRow] = 0;
    for (i = 0; i < kMaxJunks; i++) {
        for (j = 0; j < kJunkPorts; j++) {
            if (junkData[i].boughtAt[j] == shipData->targetStellar) {
                if (EvalMissionBitTestString(junkData[i].buyOn)) {
                    junkType[0] = i;
                    tradePrice[kFirstJunkItem] = junkData[i].basePrice * mult;
                    break;
                }
            }
        }
    }
    for (i = 0; i < kMaxJunks; i++) {
        for (j = 0; j < kJunkPorts; j++) {
            if (junkData[i].soldAt[j] == shipData->targetStellar) {
                if (EvalMissionBitTestString(junkData[i].sellOn)) {
                    junkType[1] = i;
                    tradePrice[kLastTradeRow] = junkData[i].basePrice / mult;
                    break;
                }
            }
        }
    }
    missionsOutside = kTradeVenue;
    offeringFromShip = 0;
    missionOfferTime = ReadTick() + Rand(kMissionOfferSpread) + kMissionOfferSpread;
    tradeDialog = NULL;
    tradeDialog = GetNewDialog(kTradeDlogID, TradeDialogUpdate, TradeFilter);
    if (tradeDialog == NULL)
        return;
    tradeBackgroundPic = GetPicture(kTradePictID);
    CenterWindow(FrontWindow(tradeDialog), FrontWindow(portDialog));
    selTradeItem = kLastTradeRow;
    TradeDialogTabKey(0);
    ShowWindowNoFlash(FrontWindow(tradeDialog));
    SetDialogGWorld(tradeDialog);
    TradeDialogUpdate();
    SelectWindow(FrontWindow(tradeDialog));
    BringToFront(FrontWindow(tradeDialog));
    OfferMissionFromPort(kTradeVenue);
    RedrawDialog(tradeDialog);
    do {
        if (gQuit)
            done = 1;
        MyModalDialog(tradeDialog, TradeFilter, &itemHit, &mods);
        if (itemHit == kTradeDoneItem)
            done = 1;
        if (itemHit == kTradeMapItem) {
            hypergateMapMode = 0;
            DoSystemMap();
            shipData->targetStellar = savedStellar;
            shipData->navTargetKind = savedTargetKind;
            UpdateAllPortDialogs();
            SetDialogGWorld(tradeDialog);
            RedrawDialog(tradeDialog);
        }
        if (itemHit == kTradePlayerInfoItem) {
            DoPlayerInfoDialog();
            UpdateAllPortDialogs();
            SetDialogGWorld(tradeDialog);
            RedrawDialog(tradeDialog);
        }
        if (itemHit == kTradeMissionInfoItem) {
            CountListedMissions(qty, i);
            if (qty > 0) {
                DoMissionInfoDialog();
                SetDialogGWorld(portDialog);
                RedrawDialog(tradeDialog);
                UpdateAllPortDialogs();
                SetDialogGWorld(tradeDialog);
                RedrawDialog(tradeDialog);
            }
        }
        if (itemHit == kTradeBuyItem) {
            RedrawDialog(tradeDialog);
            space = TotalFleetHolds() - TotalCargo(shipData);
            if (space > 0) {
                afford = shipData->credits / (float)tradePrice[selTradeItem];
                if ((mods & optionKey) != 0) {
                    if (afford > space)
                        qty = space;
                    else
                        qty = afford;
                    if (qty > kMaxTradeQty)
                        qty = kMaxTradeQty;
                    qty = DoQuantityDialog(qty, kQtyBuy);
                    TradeDialogUpdate();
                } else {
                    qty = kTradeLot;
                    if (qty > afford)
                        qty = afford;
                    if (qty > space)
                        qty = space;
                }
                if (qty > 0) {
                    if (selTradeItem <= kLastCommodity)
                        shipData->cargo[selTradeItem] += qty;
                    else if (junkType[selTradeItem - kFirstJunkItem] != -1)
                        junkData[junkType[selTradeItem - kFirstJunkItem]].held += qty;
                    shipData->credits -= tradePrice[selTradeItem] * qty;
                }
                RedrawDialog(tradeDialog);
                statusRedraw[kRedrawCargo] = 1;
                DrawStatus();
                SetDialogGWorld(tradeDialog);
            }
            RedrawDialog(tradeDialog);
        }
        if (itemHit == kTradeSellItem) {
            RedrawDialog(tradeDialog);
            /* BUG: an empty junk row leaves qty unset, so maxSell comes from garbage */
            if (selTradeItem <= kLastCommodity)
                qty = shipData->cargo[selTradeItem];
            else if (junkType[selTradeItem - kFirstJunkItem] != -1)
                qty = junkData[junkType[selTradeItem - kFirstJunkItem]].held;
            if (qty > kMaxTradeQty)
                maxSell = kMaxTradeQty;
            else
                maxSell = qty;
            qty = 0;
            if (maxSell > 0) {
                if ((mods & optionKey) != 0) {
                    qty = DoQuantityDialog(maxSell, kQtySell);
                    TradeDialogUpdate();
                } else {
                    qty = kTradeLot;
                    if (selTradeItem <= kLastCommodity) {
                        if (qty > shipData->cargo[selTradeItem])
                            qty = shipData->cargo[selTradeItem];
                    } else if (junkType[selTradeItem - kFirstJunkItem] != -1) {
                        if (qty > junkData[junkType[selTradeItem - kFirstJunkItem]].held)
                            qty = junkData[junkType[selTradeItem - kFirstJunkItem]].held;
                    }
                }
                if (qty > 0) {
                    if (selTradeItem <= kLastCommodity)
                        shipData->cargo[selTradeItem] -= qty;
                    else if (junkType[selTradeItem - kFirstJunkItem] != -1)
                        junkData[junkType[selTradeItem - kFirstJunkItem]].held -= qty;
                    shipData->credits += tradePrice[selTradeItem] * qty;
                }
                RedrawDialog(tradeDialog);
                statusRedraw[kRedrawCargo] = 1;
                DrawStatus();
                SetDialogGWorld(tradeDialog);
            }
            RedrawDialog(tradeDialog);
        }
        if (itemHit == kTradeNewsItem) {
            if (OfferMissionFromPort(kTradeVenue)) {
                SetDialogGWorld(portDialog);
                UpdateAllPortDialogs();
            }
        }
    } while (!done);
    DisposeDialogNoFlash(tradeDialog);
    tradeDialog = NULL;
    if (tradeBackgroundPic != NULL) {
        QDReleaseResource(tradeBackgroundPic);
        tradeBackgroundPic = NULL;
    }
    shipData->targetStellar = savedStellar;
    shipData->navTargetKind = savedTargetKind;
    statusRedraw[kRedrawNav] = 1;
    ResetMissionOfferVenue();
}

// FUNCTION: EVNOVA 0x0048d190
Boolean TradeFilter(int32_t unused, EventRecord *ev, short *itemHit)
{
    Rect box;
    short itemType;
    Point where;
    Point mouse;
    Handle item;
    short j;
    short last;
    short i;
    int key;
    short button;

    SetDialogGWorld(tradeDialog);
    if (absquatulateStr[0] != 0) {
        ev->what = kMouseDown;
        *itemHit = kTradeDoneItem;
        return 1;
    }
    if (ev->what == kKeyDown || ev->what == kAutoKey) {
        QuickKeyCheckHandler();
        if (QuickKeyCheck(keyPrefs.map)) {
            *itemHit = kTradeMapItem;
            return 1;
        }
        if (QuickKeyCheck(keyPrefs.playerInfo) && infoDialog == NULL) {
            *itemHit = kTradePlayerInfoItem;
            return 1;
        }
        if (QuickKeyCheck(keyPrefs.missions) && missionInfoDialog == NULL) {
            *itemHit = kTradeMissionInfoItem;
            return 1;
        }
        key = ev->message & charCodeMask;
        if (ev->what == kKeyDown) {
            if (IsDoneKey(key)) {
                ev->what = kMouseDown;
                *itemHit = kTradeDoneItem;
                return 1;
            }
        }
        if (key == kTabChar) {
            if ((ev->modifiers & shiftKey) != 0)
                TradeDialogTabKey(1);
            else
                TradeDialogTabKey(0);
        }
        if (key == kDownArrowChar)
            TradeDialogTabKey(0);
        if (key == kUpArrowChar)
            TradeDialogTabKey(1);
        key = tolower(key);
        if (key == 'b') {
            *itemHit = kTradeBuyItem;
            return 1;
        }
        if (key == 's') {
            *itemHit = kTradeSellItem;
            return 1;
        }
    }
    if (ev->what == kMouseDown) {
        SetDialogGWorld(tradeDialog);
        where = ev->where;
        for (i = kTradeFirstRowItem; i <= kTradeLastRowItem; i++) {
            GetDialogItem(tradeDialog, i, &itemType, &item, &box);
            if (PtInRectPoint(where, &box) &&
                tradePrice[i - kTradeFirstRowItem] != 0) {
                InvalDialogItem(tradeDialog, selTradeItem + kTradeFirstRowItem);
                InvalDialogItem(tradeDialog, kTradeBuyItem);
                InvalDialogItem(tradeDialog, kTradeSellItem);
                last = selTradeItem;
                selTradeItem = i - kTradeFirstRowItem;
                while (StillDown()) {
                    if (selTradeItem != last) {
                        InvalDialogItem(tradeDialog,
                                     selTradeItem + kTradeFirstRowItem);
                        InvalDialogItem(tradeDialog, last + kTradeFirstRowItem);
                        TradeDialogUpdate();
                    }
                    GetMouse(&mouse);
                    for (j = 0; j <= kLastTradeRow; j++) {
                        GetDialogItem(tradeDialog, j + kTradeFirstRowItem, &itemType,
                                      &item, &box);
                        if (PtInRectPoint(mouse, &box) &&
                            tradePrice[j] != 0) {
                            last = selTradeItem;
                            selTradeItem = j;
                            break;
                        }
                    }
                }
                SetDialogGWorld(tradeDialog);
                InvalDialogItem(tradeDialog, selTradeItem + kTradeFirstRowItem);
                return 0;
            }
        }
        TradeDialogUpdate();
        button = TrackTradeButtons(where);
        if (button == 0) {
            *itemHit = kTradeDoneItem;
            return 1;
        }
        if (button == 1) {
            *itemHit = kTradeBuyItem;
            return 1;
        }
        if (button == 2) {
            *itemHit = kTradeSellItem;
            return 1;
        }
        *itemHit = -1;
        return 1;
    }
    if (ReadTick() >= missionOfferTime) {
        *itemHit = kTradeNewsItem;
        missionOfferTime = ReadTick() + Rand(kMissionOfferSpread) + kMissionOfferSpread;
        return 1;
    }
    if (ev->what == kUpdateEvt) {
        TradeDialogUpdate();
        return 0;
    }
    return 0;
}

/* the next commodity, or the one before */
// FUNCTION: EVNOVA 0x0048d5a0
void TradeDialogTabKey(Boolean back)
{
    Rect box;
    Rect bounds;
    short itemType;
    Handle item;

    if (back)
        selTradeItem--;
    else
        selTradeItem++;
    if (selTradeItem > kTradeRows - 1)
        selTradeItem = 0;
    if (selTradeItem < 0)
        selTradeItem = kTradeRows - 1;
    while (tradePrice[selTradeItem] == 0) {
        if (back)
            selTradeItem--;
        else
            selTradeItem++;
        if (selTradeItem > kTradeRows - 1)
            selTradeItem = 0;
        if (selTradeItem < 0)
            selTradeItem = kTradeRows - 1;
    }
    InvalDialogItem(tradeDialog, kTradeBuyItem);
    InvalDialogItem(tradeDialog, kTradeSellItem);
    GetDialogItem(tradeDialog, kTradeHoldsItem, &itemType, &item, &box);
    bounds = box;
    GetDialogItem(tradeDialog, kTradeCargoItem, &itemType, &item, &box);
    bounds.bottom = box.bottom;
    InvalDialogRect(tradeDialog, &bounds);
}

// FUNCTION: EVNOVA 0x0048d6f0
void TradeDialogUpdate(void)
{
    Rect box;
    Boolean seen[kMaxCargo];
    short itemType;
    Handle item;
    short j;
    short available;
    short missionTons;
    short junkTons;
    short missionSlots;
    short junkSlots;
    Boolean junkSeen[kMaxJunks];
    short k;
    short listed; /* unused: the list of the names it counted is gone */
    Rect insetBox;
    unsigned char num[256];
    char message[255];
    char text[2048];
    short i;
    Boolean found;
    short fleetHolds;
    short holds;
    short totalCargo;
    short over;

    SetGWorldContainer(&loadPort);
    RGBForeColor(blackColor);
    PaintDialogBackground(tradeDialog, tradeBackgroundPic);

    RGBForeColor(blackColor);
    TextFont(smallTextFont);
    TextSize(smallTextSize);
    GetDialogItem(tradeDialog, kTradeHoldsItem, &itemType, &item, &box);
    if (RectInRgn(&box, GetCWindowVisRgn(FrontWindow(tradeDialog)))) {
        RGBForeColor(&rgbDarkGrey);
        FrameRect(&box);
        RGBForeColor(&rgbLightGrey);
        CE_SetPen(box.left + CE_Scale(7), box.top + CE_Scale(12)); /* F12.42 */
        DrawIndString(kGameStrList, kStrCommodity);
        CE_SetPen(box.right - CE_Scale(123), box.top + CE_Scale(12)); /* F12.43 */
        if (TotalFleetHolds() > ShipTotalHolds())
            DrawIndString(kGameStrList, kStrInFleet);
        else
            DrawIndString(kGameStrList, kStrInHold);
        CE_SetPen(box.right - CE_Scale(70), box.top + CE_Scale(12)); /* F12.44 */
        DrawIndString(kGameStrList, kStrPrice);
        RGBForeColor(blackColor);
    }

    for (i = 0; i <= kLastTradeRow; i++) {
        GetDialogItem(tradeDialog, i + kTradeFirstRowItem, &itemType, &item, &box);
        if (RectInRgn(&box, GetCWindowVisRgn(FrontWindow(tradeDialog)))) {
            insetBox = box;
            InsetRect(&insetBox, 1, 1);
            if (i == selTradeItem)
                RGBForeColor((RGBColor *)&ldefColors[2]);
            else
                RGBForeColor((RGBColor *)&ldefColors[1]);
            PaintRect(&insetBox);
            RGBForeColor(blackColor);

            RGBForeColor(&rgbDarkGrey);
            MoveTo(box.left, box.top);
            LineTo(box.left, box.bottom - 1);
            MoveTo(box.right - 1, box.top);
            LineTo(box.right - 1, box.bottom - 1);
            if (i == 0) {
                MoveTo(box.left, box.top);
                LineTo(box.right - 1, box.top);
            }
            if (i == kLastTradeRow) {
                MoveTo(box.left, box.bottom - 1);
                LineTo(box.right - 1, box.bottom - 1);
            }

            if (tradePrice[i] != 0) {
                RGBForeColor((RGBColor *)&ldefColors[0]);
                if (i <= kLastCommodity) {
                    CE_SetPen(box.left + CE_Scale(7), box.top + CE_Scale(10)); /* F12.49 */
                    DrawString(cargoName[i]);
                    if (shipData->cargo[i] > 0) {
                        NumToString(shipData->cargo[i], (StringPtr)text);
                        CE_SetPen(box.right - (StringWidth((StringPtr)text) + CE_Scale(110)), /* F12.50 */
                                  box.top + CE_Scale(10));
                        DrawString((StringPtr)text);
                    }
                } else if (junkType[i - kFirstJunkItem] != -1) {
                    CE_SetPen(box.left + CE_Scale(6), box.top + CE_Scale(10)); /* F12.45 */
                    DrawString(junkData[junkType[i - kFirstJunkItem]].name);
                    if (junkData[junkType[i - kFirstJunkItem]].held > 0) {
                        NumToString(junkData[junkType[i - kFirstJunkItem]].held, (StringPtr)text);
                        CE_SetPen(box.right - (StringWidth((StringPtr)text) + CE_Scale(110)), /* F12.46 */
                                  box.top + CE_Scale(10));
                        DrawString((StringPtr)text);
                    }
                }

                CE_SetPen(box.right - CE_Scale(70), box.top + CE_Scale(10)); /* F12.47 */
                found = 0;
                for (k = 0; k < kMaxDisasters; k++) {
                    if (disasterData[k].loaded != 0 && disasterData[k].countdown > 0 &&
                        disasterData[k].stellarID == shipData->targetStellar &&
                        i == disasterData[k].commodity) {
                        found = 1;
                        if (disasterData[k].amount > 0)
                            DrawIndString(kGameStrList, kStrHigher);
                        if (disasterData[k].amount < 0)
                            DrawIndString(kGameStrList, kStrLower);
                        break;
                    }
                }
                if (!found) {
                    if (i <= kLastCommodity) {
                        if (portDemand[i] == kDemandLow)
                            DrawIndString(kGameStrList, kStrLow);
                        if (portDemand[i] == kDemandMedium)
                            DrawIndString(kGameStrList, kStrMed);
                        if (portDemand[i] == kDemandHigh)
                            DrawIndString(kGameStrList, kStrHigh);
                    } else if (junkType[i - kFirstJunkItem] != -1) {
                        if (i == kFirstJunkItem)
                            DrawIndString(kGameStrList, kStrHigh);
                        if (i == kLastTradeRow)
                            DrawIndString(kGameStrList, kStrLow);
                    }
                }

                NumToString(tradePrice[i], (StringPtr)text);
                CE_SetPen(box.right - (StringWidth((StringPtr)text) + CE_Scale(10)), /* F12.48 */
                          box.top + CE_Scale(10));
                DrawString((StringPtr)text);
            }
            RGBForeColor(blackColor);
        }
    }

    GetDialogItem(tradeDialog, kTradeCargoItem, &itemType, &item, &box);
    if (RectInRgn(&box, GetCWindowVisRgn(FrontWindow(tradeDialog)))) {
        RGBForeColor(blackColor);
        insetBox = box;
        InsetRect(&insetBox, 5, 3);
        strcpy(text, (char *)"");

        available = 0;
        k = 0;
        missionTons = 0;
        junkTons = 0;
        missionSlots = 0;
        junkSlots = 0;

        for (i = 0; i < kMaxCargo; i++)
            seen[i] = 0;
        for (i = 0; i < kMaxJunks; i++)
            junkSeen[i] = 0;
        for (i = 0; i <= 1; i++)
            if (junkType[i] != -1)
                junkSeen[junkType[i]] = 1;
        for (j = 0; j < kMaxActiveMissions; j++) {
            if (currentMissionObjectives[j].active && currentMissions[j].cargoLoaded &&
                currentMissions[j].cargoType != -1 && currentMissions[j].cargoQty >= 0) {
                available++;
                missionSlots++;
                missionTons += currentMissions[j].cargoQty;
                if (seen[currentMissions[j].cargoType] == 0) {
                    seen[currentMissions[j].cargoType] = 1;
                    k++;
                }
            }
        }
        for (i = 0; i < kMaxJunks; i++) {
            if (junkData[i].held > 0 && i != junkType[0] && i != junkType[1]) {
                available++;
                junkTons += junkData[i].held;
                junkSlots++;
                k++;
            }
        }
        if (available > 0) {
            listed = 0;
            if (missionSlots + junkSlots > 0) {
                StrcatIndCString(text, kGameStrList, kStrOtherCargo);
                strcat(text, " ");
                if (missionTons + junkTons > 0) {
                    NumToString(missionTons + junkTons, num);
                    PtoCstr(num);
                    strcat(text, (char *)num);
                    strcat(text, " ");
                    if (missionTons + junkTons == 1)
                        pstrcpy(num, tonString);
                    else
                        pstrcpy(num, tonsString);
                    PtoCstr(num);
                    strcat(text, (char *)num);
                    strcat(text, " ");
                    StrcatIndCString(text, kGameStrList, kStrOf);
                    strcat(text, " ");
                }
                if (missionSlots > 0) {
                    StrcatIndCString(text, kGameStrList, kStrMissionCargo);
                    if (junkSlots > 0) {
                        strcat(text, " ");
                        StrcatIndCString(text, kGameStrList, kStrAnd);
                        strcat(text, " ");
                    }
                }
                if (junkSlots > 0)
                    StrcatIndCString(text, kGameStrList, kStrMiscGoods);
                strcat(text, "\r\r");
            }
        }

        holds = ShipTotalHolds();
        fleetHolds = TotalFleetHolds();
        totalCargo = TotalCargo(shipData);
        StrcatIndCString(text, kGameStrList, kStrFreeCargoSpace);
        if (fleetHolds > holds) {
            strcat(text, " ");
            StrcatIndCString(text, kGameStrList, kStrInYourShip);
        }
        strcat(text, ": ");
        if (fleetHolds > holds) {
            over = totalCargo - missionTons;
            over -= fleetHolds - holds;
            if (over < 0)
                over = 0;
            available = holds - (over + missionTons);
            if (available < 0)
                available = 0;
        } else {
            available = holds - totalCargo;
            if (available < 0)
                available = 0;
        }
        NumToString(available, num);
        PtoCstr(num);
        strcat(text, (char *)num);
        strcat(text, " ");
        if (available == 1)
            pstrcpy(num, tonString);
        else
            pstrcpy(num, tonsString);
        PtoCstr(num);
        strcat(text, (char *)num);
        if (fleetHolds > holds) {
            available = fleetHolds - totalCargo;
            if (available < 0)
                available = 0;
            strcat(text, "\r");
            StrcatIndCString(text, kGameStrList, kStrFreeCargoSpace);
            strcat(text, " ");
            StrcatIndCString(text, kGameStrList, kStrInYourFleet);
            strcat(text, ": ");
            NumToString(available, num);
            PtoCstr(num);
            strcat(text, (char *)num);
            strcat(text, " ");
            if (available == 1)
                pstrcpy(num, tonString);
            else
                pstrcpy(num, tonsString);
            PtoCstr(num);
            strcat(text, (char *)num);
        }

        TETextBox(text, strlen(text), &insetBox, 0);
        InvertRect(&insetBox);
        RGBForeColor(&rgbDarkGrey);
        FrameRect(&box);
        RGBForeColor(blackColor);
    }
    DrawTradeButtons(-1);

    GetDialogItem(tradeDialog, kTradeNewsItem, &itemType, &item, &box);
    if (RectInRgn(&box, GetCWindowVisRgn(FrontWindow(tradeDialog)))) {
        for (i = 0; i < kMaxDisasters; i++) {
            if (disasterData[i].loaded != 0 && disasterData[i].countdown > 0 &&
                disasterData[i].stellarID == shipData->targetStellar) {
                if (cheatsActive) {
                    strcpy(text, (char *)"Disaster ID ");
                    NumToString(i + kFirstResourceID, num);
                    PtoCstr(num);
                    strcat(text, (char *)num);
                } else {
                    strncpy(text, (char *)disasterData[i].name, 63);
                    PtoCstr((StringPtr)text);
                }
                strcat(text, " ");
                StrcatIndCString(text, kGameStrList, kStrHas);
                strcat(text, " ");
                if (disasterData[i].amount > 0)
                    StrcatIndCString(text, kGameStrList, kStrRaised);
                else
                    StrcatIndCString(text, kGameStrList, kStrLowered);
                strcat(text, " ");
                StrcatIndCString(text, kGameStrList, kStrThePriceOf);
                strcat(text, " ");
                strncpy((char *)num, (char *)lcCargoName[disasterData[i].commodity], 64);
                PtoCstr(num);
                strcat(text, (char *)num);
                strcat(text, ".");

                strcpy(message, text);
                RGBForeColor(blackColor);
                TextFont(smallTextFont);
                TextSize(smallTextSize);
                TETextBox(message, strlen(message), &box, 0);
                InvertRect(&box);
                break;
            }
        }
    }

    SWSetPortToWindow(gSpriteWorld);
    SetDialogGWorld(tradeDialog);
    RGBForeColor(blackColor);
    CopyLoadPortToDialog(tradeDialog, GetCWindowVisRgn(FrontWindow(tradeDialog)));
}

#define kStellarBackdropPictID 8500

/* loads the pictures of the landing screen */
// FUNCTION: EVNOVA 0x0048e970
void PreloadPortDialog(SpobRecord *spob, short stellar)
{
    Rect rect;
    PicHandle pic;

    portBackgroundPic = GetPicture(kStellarBackdropPictID);
    planetPicContainer.world = NULL;

    if (spob->custPicID >= kFirstResourceID)
        planetPicId = spob->custPicID;
    else
        planetPicId = spob->type + kLandingPictBase;

    pic = GetPicture(planetPicId);
    if (pic != NULL) {
        QDGetPictureBounds(pic, &rect);
        OffsetRect(&rect, -rect.left, -rect.top);
        CreateGWorldContainer(&planetPicContainer, kOffscreenDevice, gSpriteWorld->pixelDepth, &rect);
        if (planetPicContainer.world != NULL) {
            SetGWorldContainer(&planetPicContainer);
            RGBForeColor(blackColor);
            PaintRect(&planetPicContainer.bounds);
            DrawPicHandle(pic, &planetPicContainer.bounds);
            QDReleaseResource(pic);
            UnsetGWorldContainer(&planetPicContainer);
        }
    }
}

/* the outfit dialog's items; the grid is kGridItem */
#define kOutfitMapItem         2
#define kOutfitDescItem        6
#define kOutfitPictItem        8
#define kOutfitOfferItem       8        /* a mission offer falls due */
#define kOutfitPricesItem      9
#define kOutfitMissionInfoItem 13

#define kOutfitDlogID    1002
#define kOutfitPictID    8502

// FUNCTION: EVNOVA 0x0048ea70
void DoOutfitDialog(void)
{
    Rect box;
    short itemHit;
    short itemType;
    short mods;
    short maxAfford;
    short savedOutfits[kMaxOutfits];
    Handle item;
    unsigned char msg[256];
    unsigned char nameBuf[256];
    short i;
    short j;
    short count;
    short found;
    short slot;
    short k;
    short shortfall;
    short ammo;
    short savedStellar;
    short savedTargetKind;
    short weapID;
    Boolean shown;
    Boolean done;
    int32_t cost;
    int32_t qtyLimit;
    int32_t mass;
    int32_t freeMass;

    done = 0;
    for (i = 0; i < kMaxOutfits; i++)
        savedOutfits[i] = shipSystems[i];
    savedStellar = shipData->targetStellar;
    savedTargetKind = shipData->navTargetKind;
    selOutfitItem = -1;
    selOutfitListItem = -1;
    outfitScroll = 0;
    boughtMap = boughtID = 0;
    canBuy = canSell = 0;
    ShipStatsToSystemInfo();
    SetupPortAvailableItems(dockedPort);
    if (dockedPort->techLevel == 0) {
        portBuysNoOutfits = 1;
        for (i = 0; i < kSpecialTechs; i++) {
            if (dockedPort->specialTech[i] > 0) {
                portBuysNoOutfits = 0;
                break;
            }
        }
    } else
        portBuysNoOutfits = 0;
    found = 0;
    for (i = 0; i < kMaxOutfits; i++) {
        if (dockedPortItems[i] != -1) {
            found++;
            break;
        }
    }
    if (found == 0) {
        strcpy(textShowString, (char *)"");
        StrcatIndCString(textShowString, kGameStrList, kStrNoItemsForSale);
        ShowTextDialog(0, 0, 0);
        return;
    }
    previewPic = NULL;
    previewPicID = -1;
    missionsOutside = kOutfitVenue;
    offeringFromShip = 0;
    missionOfferTime = ReadTick() + Rand(kMissionOfferSpread) + kMissionOfferSpread;
    outfitDialog = NULL;
    outfitDialog = GetNewDialog(kOutfitDlogID, OutfitDialogUpdate, OutfitFilter);
    if (outfitDialog == NULL)
        return;
    outfitBackgroundPic = GetPicture(kOutfitPictID);
    CenterWindow(FrontWindow(outfitDialog), FrontWindow(portDialog));
    GetDialogItem(outfitDialog, kGridItem, &itemType, &item, &box);
    SetupListRects(&box);
    strncpy(dialogDescTextPtr, "", 3);
    ShowWindowNoFlash(FrontWindow(outfitDialog));
    SetDialogGWorld(outfitDialog);
    FlushEvents(everyEvent - diskMask, 0);
    RGBForeColor(blackColor);
    OutfitDialogUpdate();
    SelectWindow(FrontWindow(outfitDialog));
    BringToFront(FrontWindow(outfitDialog));
    OfferMissionFromPort(kOutfitVenue);
    RedrawDialog(outfitDialog);

    do {
        if (gQuit)
            done = 1;
        MyModalDialog(outfitDialog, OutfitFilter, &itemHit, &mods);
        if (itemHit == kOutfitDoneItem)
            done = 1;
        if (itemHit == kOutfitMapItem) {
            hypergateMapMode = 0;
            DoSystemMap();
            shipData->targetStellar = savedStellar;
            shipData->navTargetKind = savedTargetKind;
            SetDialogGWorld(portDialog);
            RedrawDialog(portDialog);
            UpdateAllPortDialogs();
            SetDialogGWorld(outfitDialog);
            RedrawDialog(outfitDialog);
        }
        if (itemHit == kOutfitMissionInfoItem) {
            CountListedMissions(count, i);
            if (count > 0) {
                DoMissionInfoDialog();
                SetDialogGWorld(portDialog);
                RedrawDialog(portDialog);
                UpdateAllPortDialogs();
                SetDialogGWorld(outfitDialog);
                RedrawDialog(portDialog); /* BUG: outfitDialog is meant */
            }
        }
        if (itemHit == kOutfitOfferItem) {
            if (OfferMissionFromPort(kOutfitVenue)) {
                SetDialogGWorld(portDialog);
                UpdateAllPortDialogs();
                SetDialogGWorld(outfitDialog);
            }
        }
        if (itemHit == kOutfitBuyItem) {
            if (selOutfitItem != -1)
                canBuy = CanBuyOutfitItem(selOutfitItem);
            else
                canBuy = 0;
            if (canBuy && selOutfitItem != -1) {
                count = 1;
                if ((mods & optionKey) != 0) {
                    /* BUG: the day's price is lost for every outfit: AdjustedItemCost starts from the plain one */
                    cost = ApplyPriceAndTechnologyFlux(
                        outfitSystem[selOutfitItem].cost, priceFluxMult[kOutfitPrices],
                        outfitSystem[selOutfitItem].techLevel,
                        stellarData[shipData->targetStellar].techLevel);
                    cost = AdjustedItemCost(&outfitSystem[selOutfitItem],
                                            &shipClass[shipData->type]);
                    if (cost > 0) {
                        qtyLimit = shipData->credits / cost;
                        if (qtyLimit > kMaxTradeQty)
                            qtyLimit = kMaxTradeQty;
                    } else
                        qtyLimit = kMaxTradeQty;
                    if (outfitSystem[selOutfitItem].maxCount > shipSystems[selOutfitItem])
                        if (qtyLimit > outfitSystem[selOutfitItem].maxCount - shipSystems[selOutfitItem])
                            qtyLimit = outfitSystem[selOutfitItem].maxCount - shipSystems[selOutfitItem];
                    if (qtyLimit > 1) {
                        HasMaxOfItem(selOutfitItem, 0, &maxAfford);
                        if (maxAfford < qtyLimit)
                            qtyLimit = maxAfford;
                        if (maxAfford - shipSystems[selOutfitItem] < qtyLimit)
                            qtyLimit = maxAfford - shipSystems[selOutfitItem];
                    }
                    if (qtyLimit > 1) {
                        count = DoQuantityDialog(qtyLimit, kQtyBuy);
                        OutfitDialogUpdate();
                    }
                }
                for (i = 0; i < count; i++) {
                    if (canBuy) {
                        cost = ApplyPriceAndTechnologyFlux(
                            outfitSystem[selOutfitItem].cost, priceFluxMult[kOutfitPrices],
                            outfitSystem[selOutfitItem].techLevel,
                            stellarData[shipData->targetStellar].techLevel);
                        cost = AdjustedItemCost(&outfitSystem[selOutfitItem],
                                                &shipClass[shipData->type]);
                        GrantOutfitItem(selOutfitItem);
                        shipData->credits -= cost;
                        crashlog_mission_bit_set(
                            "purchasing outfit",
                            (char *)outfitSystem[selOutfitItem].name, 1,
                            selOutfitItem + kFirstResourceID,
                            outfitSystem[selOutfitItem].onPurchase);
                        if (shipData->credits < 0) {
                            crashlog("warning: player's cash went below zero");
                            shipData->credits = 0;
                            i = count;
                        }
                        EvalMissionBitSetString(outfitSystem[selOutfitItem].onPurchase);
                    }
                    if (selOutfitItem != -1)
                        canBuy = CanBuyOutfitItem(selOutfitItem);
                    else
                        canBuy = 0;
                }
                SystemInfoToShipStats();
                if (SetupPortAvailableItems(dockedPort)) {
                    selOutfitItem = 0;
                    selOutfitListItem = -1;
                    outfitScroll = 0;
                    canBuy = canSell = 0;
                    strncpy(dialogDescTextPtr, "", 3);
                    RedrawDialog(outfitDialog);
                    found = 0;
                    for (i = 0; i < kMaxOutfits; i++) {
                        if (dockedPortItems[i] != -1) {
                            found++;
                            break;
                        }
                    }
                    if (found == 0)
                        done = 1;
                }
                RedrawDialog(outfitDialog);
                didOutfit = 1;
                if (shipSystems[selOutfitItem] > 0) {
                    if ((outfitSystem[selOutfitItem].flags & kOutfCantSell) != 0)
                        canSell = 0;
                    else
                        canSell = 1;
                } else
                    canSell = 0;
                statusRedraw[kRedrawCargo] = 1;
                DrawStatus();
                SetDialogGWorld(outfitDialog);
                DrawOutfitButtons(-1);
            }
        }
        if (itemHit == kOutfitSellItem && canSell) {
            count = 1;
            if ((mods & optionKey) != 0) {
                qtyLimit = shipSystems[selOutfitItem];
                if (qtyLimit > kMaxTradeQty)
                    qtyLimit = kMaxTradeQty;
                if (qtyLimit > 1) {
                    count = DoQuantityDialog(qtyLimit, kQtySell);
                    OutfitDialogUpdate();
                }
            }
            shown = 0;
            for (i = 0; i < count; i++) {
                if (canSell) {
                    mass = AdjustedItemMass(&outfitSystem[selOutfitItem],
                                            &shipClass[shipData->type]);
                    if (mass < 0 && ShipFreeMass() + mass < 0) {
                        if (!shown) {
                            GetIndString(msg, kGameStrList, kStrItemMassNeeded);
                            PtoCstr(msg);
                            strcpy(textShowString, (char *)msg);
                            ShowTextDialog(0, 0, 0);
                            shown = 1;
                        }
                        canSell = 0;
                    }
                }
                if (canSell) {
                    for (j = 0; j < kOutfMods; j++) {
                        if (outfitSystem[selOutfitItem].modType[j] == kOutfModRaiseMax
                            && outfitSystem[selOutfitItem].modVal[j] >= kFirstResourceID
                            && outfitSystem[selOutfitItem].modVal[j] < kFirstResourceID + kMaxOutfits) {
                            k = (shipSystems[selOutfitItem] - count)
                                * outfitSystem[outfitSystem[selOutfitItem].modVal[j]
                                               - kFirstResourceID].maxCount;
                            shortfall = shipSystems[outfitSystem[selOutfitItem].modVal[j] - kFirstResourceID]
                                - k;
                            if (shortfall > 0) {
                                if (!shown) {
                                    strcpy((char *)msg, "");
                                    StrcatIndCString((char *)msg, kGameStrList, kStrYouNeedToSell);
                                    strcat((char *)msg, " ");
                                    if (shortfall > 3)
                                        StrcatCommaNumber(shortfall, (char *)msg);
                                    else
                                        StrcatOrdinalNumber(shortfall, (char *)msg, 0);
                                    strcat((char *)msg, " ");
                                    if (shortfall > 1)
                                        pstrcpy(nameBuf,
                                            lcPluralOutfitName[outfitSystem[selOutfitItem].modVal[j]
                                                               - kFirstResourceID]);
                                    else
                                        pstrcpy(nameBuf,
                                            lcOutfitName[outfitSystem[selOutfitItem].modVal[j]
                                                         - kFirstResourceID]);
                                    PtoCstr(nameBuf);
                                    strcat((char *)msg, (char *)nameBuf);
                                    strcat((char *)msg, " ");
                                    StrcatIndCString((char *)msg, kGameStrList, kStrBeforeYouCanSell);
                                    strcat((char *)msg, " ");
                                    if (i < count - 1)
                                        pstrcpy(nameBuf, lcPluralOutfitName[selOutfitItem]);
                                    else
                                        pstrcpy(nameBuf, lcOutfitName[selOutfitItem]);
                                    PtoCstr(nameBuf);
                                    strcat((char *)msg, (char *)nameBuf);
                                    strcat((char *)msg, ".");
                                    strcpy(textShowString, (char *)msg);
                                    ShowTextDialog(0, 0, 0);
                                    shown = 1;
                                }
                                canSell = 0;
                            }
                        }
                    }
                    weapID = -1;
                    for (j = 0; j < kOutfMods; j++) {
                        if (outfitSystem[selOutfitItem].modType[j] == kOutfModWeapon) {
                            weapID = outfitSystem[selOutfitItem].modVal[j];
                            break;
                        }
                    }
                    if (weapID != -1 && weaponStats[weapID].maxAmmo > 0) {
                        if (weaponStats[weapID].ammoType >= 0
                            && weaponStats[weapID].ammoType < kMaxWeapTypes
                            && weaponStats[weapID].guidance != kGuidanceBay)
                            ammo = shipData->weap[weaponStats[weapID].ammoType].ammo;
                        else
                            ammo = shipData->weap[weapID].ammo;
                        if (weaponStats[weapID].guidance == kGuidanceBay) {
                            for (j = 1; j < kMaxShips; j++) {
                                if (shipData[j].active != 0
                                    && shipData[j].parentShip == 0
                                    && shipData[j].aiType == kAITypeFighter
                                    && shipData[j].type
                                       == weaponStats[weapID].ammoType - kFirstResourceID
                                    && !IsDisabled(&shipData[j]))
                                    ammo++;
                            }
                        }
                        shortfall = ammo
                            - ((shipSystems[selOutfitItem] - (i + 1))
                                      * weaponStats[weapID].maxAmmo);
                        if (shortfall > 0 && ammo > 0) {
                            if (!shown) {
                                strcpy((char *)msg, "");
                                StrcatIndCString((char *)msg, kGameStrList, kStrYouNeedToSell);
                                strcat((char *)msg, " ");
                                if (shortfall > 3)
                                    StrcatCommaNumber(shortfall, (char *)msg);
                                else
                                    StrcatOrdinalNumber(shortfall, (char *)msg, 0);
                                strcat((char *)msg, " ");
                                k = -1;
                                for (j = 0; j < kMaxOutfits; j++) {
                                    for (slot = 0; slot < kOutfMods; slot++) {
                                        if (outfitSystem[j].modType[slot] == kOutfModAmmo
                                            && outfitSystem[j].modVal[slot] == weapID) {
                                            k = j;
                                            break;
                                        }
                                    }
                                    if (k != -1)
                                        break;
                                }
                                if (k != -1) {
                                    if (shortfall > 1)
                                        pstrcpy(nameBuf, lcPluralOutfitName[k]);
                                    else
                                        pstrcpy(nameBuf, lcOutfitName[k]);
                                    PtoCstr(nameBuf);
                                    strcat((char *)msg, (char *)nameBuf);
                                } else {
                                    if (shortfall > 1)
                                        StrcatIndCString((char *)msg, kGameStrList, kStrUnits);
                                    else
                                        StrcatIndCString((char *)msg, kGameStrList, kStrUnit);
                                    strcat((char *)msg, " ");
                                    StrcatIndCString((char *)msg, kGameStrList, kStrOfAmmunition);
                                }
                                strcat((char *)msg, " ");
                                StrcatIndCString((char *)msg, kGameStrList, kStrBeforeYouCanSell);
                                strcat((char *)msg, " ");
                                if (i < count - 1)
                                    pstrcpy(nameBuf, lcPluralOutfitName[selOutfitItem]);
                                else
                                    pstrcpy(nameBuf, lcOutfitName[selOutfitItem]);
                                PtoCstr(nameBuf);
                                strcat((char *)msg, (char *)nameBuf);
                                strcat((char *)msg, ".");
                                strcpy(textShowString, (char *)msg);
                                ShowTextDialog(0, 0, 0);
                                shown = 1;
                            }
                            canSell = 0;
                        }
                    }
                }
                if (canSell) {
                    cost = ApplyPriceAndTechnologyFlux(
                        outfitSystem[selOutfitItem].cost, priceFluxMult[kOutfitPrices],
                        outfitSystem[selOutfitItem].techLevel,
                        stellarData[shipData->targetStellar].techLevel);
                    cost = AdjustedItemCost(&outfitSystem[selOutfitItem],
                                            &shipClass[shipData->type]);
                    if (shipSystems[selOutfitItem]
                        <= savedOutfits[selOutfitItem])
                        cost *= 0.5;
                    freeMass = ShipFreeMass();
                    shipSystems[selOutfitItem]--;
                    if (ShipFreeMass() < 0 && freeMass >= 0) {
                        shipSystems[selOutfitItem]++;
                        PlaySound(beepSnd[kBeepDenied], 1, gSoundVolume, gSoundVolume);
                        break;
                    } else {
                        shipData->credits += cost;
                        for (j = 0; j < kOutfMods; j++) {
                            if (shipSystems[selOutfitItem] <= 0) {
                                if (outfitSystem[selOutfitItem].modType[j] == kOutfModWeapon
                                    && shipData->selectedWeapon
                                       == outfitSystem[selOutfitItem].modVal[j]) {
                                    shipData->selectedWeapon = -1;
                                    statusRedraw[kRedrawWeap] = 1;
                                    break;
                                }
                            }
                        }
                        crashlog_mission_bit_set(
                            "selling outfit",
                            (char *)outfitSystem[selOutfitItem].name, 1,
                            selOutfitItem + kFirstResourceID,
                            outfitSystem[selOutfitItem].onSell);
                        EvalMissionBitSetString(outfitSystem[selOutfitItem].onSell);
                        SystemInfoToShipStats();
                        if (SetupPortAvailableItems(dockedPort)) {
                            selOutfitItem = 0;
                            selOutfitListItem = -1;
                            outfitScroll = 0;
                            canBuy = canSell = 0;
                            strncpy(dialogDescTextPtr, "", 3);
                            RedrawDialog(outfitDialog);
                            found = 0;
                            for (i = 0; i < kMaxOutfits; i++) {
                                if (dockedPortItems[i] != -1) {
                                    found++;
                                    break;
                                }
                            }
                            if (found == 0)
                                done = 1;
                        }
                    }
                }
                if (selOutfitItem != -1 && shipSystems[selOutfitItem] > 0) {
                    if ((outfitSystem[selOutfitItem].flags & kOutfCantSell) != 0)
                        canSell = 0;
                    else
                        canSell = 1;
                } else
                    canSell = 0;
            }
            if (selOutfitItem != -1)
                canBuy = CanBuyOutfitItem(selOutfitItem);
            else
                canBuy = 0;
            RedrawDialog(outfitDialog);
            didOutfit = 1;
            statusRedraw[kRedrawCargo] = 1;
            DrawStatus();
            SetDialogGWorld(outfitDialog);
            DrawOutfitButtons(-1);
        }
        if (itemHit == kOutfitScrollUpItem && outfitScroll >= kGridCols) {
            outfitScroll -= kGridCols;
            if (selOutfitListItem >= 0 && selOutfitListItem < kGridCells - kGridCols) {
                selOutfitListItem += kGridCols;
                selOutfitItem =
                    dockedPortItems[outfitScroll + selOutfitListItem];
                LoadDescription(dialogDescTextPtr, selOutfitItem + kOutfitDescBase);
            } else {
                selOutfitItem = selOutfitListItem = -1;
                strncpy(dialogDescTextPtr, "", 3);
            }
            SetDialogGWorld(outfitDialog);
            RedrawDialog(outfitDialog);
        }
        if (itemHit == kOutfitScrollDownItem) {
            count = 0;
            for (i = 0; i < kMaxOutfits; i++) {
                if (dockedPortItems[i] != -1)
                    count++;
            }
            if (outfitScroll < count - kGridCells) {
                outfitScroll += kGridCols;
                if (selOutfitListItem >= kGridCols) {
                    selOutfitListItem -= kGridCols;
                    selOutfitItem =
                        dockedPortItems[outfitScroll + selOutfitListItem];
                    LoadDescription(dialogDescTextPtr, selOutfitItem + kOutfitDescBase);
                } else {
                    selOutfitItem = selOutfitListItem = -1;
                    strncpy(dialogDescTextPtr, "", 3);
                }
                SetDialogGWorld(outfitDialog);
                RedrawDialog(outfitDialog);
            }
        }
    } while (!done);

    count = ShipFuelCapacity(shipData);
    if (shipData->fuel > count) {
        shipData->fuel = count;
        statusRedraw[kRedrawFuel] = 1;
    }
    count = ShipShieldCapacity(shipData);
    if (shipData->shield > count) {
        shipData->shield = count;
        statusRedraw[kRedrawShield] = 1;
    }
    count = ShipArmorCapacity(shipData);
    if (shipData->armor > count) {
        shipData->armor = count;
        statusRedraw[kRedrawShield] = 1;
    }
    for (i = 0; i < kMaxOutfits; i++) {
        if (shipSystems[i] > 0 && (outfitSystem[i].flags & kOutfRemoveAfterBuy) != 0)
            shipSystems[i] = 0;
    }
    SystemInfoToShipStats();
    DisposeDialogNoFlash(outfitDialog);
    outfitDialog = NULL;
    if (outfitBackgroundPic != NULL) {
        QDReleaseResource(outfitBackgroundPic);
        outfitBackgroundPic = NULL;
    }
    if (previewPic != NULL) {
        QDReleaseResource(previewPic);
        previewPic = NULL;
    }
    SWSetPortToBackground(gSpriteWorld);
    SetSystemBackgroundColor();
    PaintRect(&gSpriteWorld->backFrameP->frameRect);
    RGBForeColor(blackColor);
    RedrawStatus(0);
    SWSetPortToWindow(gSpriteWorld);
    shipData->targetStellar = savedStellar;
    shipData->navTargetKind = savedTargetKind;
    statusRedraw[kRedrawNav] = 1;
    ResetMissionOfferVenue();
}

// FUNCTION: EVNOVA 0x004903c0
Boolean OutfitFilter(int32_t unused, EventRecord *ev, short *itemHit)
{
    Rect gridBox;
    short itemType;
    Handle item;
    Point where;
    int c;
    short i;
    short n;
    short oldPos;
    short old;
    short row;

    if (absquatulateStr[0] != 0) {
        ev->what = kMouseDown;
        *itemHit = kOutfitDoneItem;
        return 1;
    }
    *itemHit = -1;
    if (selOutfitItem != -1) {
        canBuy = CanBuyOutfitItem(selOutfitItem);
        if (shipSystems[selOutfitItem] > 0) {
            if ((outfitSystem[selOutfitItem].flags & kOutfCantSell) != 0)
                canSell = 0;
            else
                canSell = 1;
        } else {
            canSell = 0;
        }
    } else {
        canSell = 0;
        canBuy = 0;
    }
    if (ev->what == kKeyDown || ev->what == kAutoKey) {
        QuickKeyCheckHandler();
        if (QuickKeyCheck(keyPrefs.map) && mapDialog == NULL) {
            *itemHit = kOutfitMapItem;
            return 1;
        }
        if (QuickKeyCheck(keyPrefs.missions) && missionInfoDialog == NULL) {
            *itemHit = kOutfitMissionInfoItem;
            return 1;
        }
        c = ev->message & charCodeMask;
        if ((ev->what == kKeyDown && IsReturnChar(c)) || c == kEscapeChar) {
            ev->what = kMouseDown;
            *itemHit = kOutfitDoneItem;
            return 1;
        }
        c = tolower(c);
        if (c == 'b') {
            ev->what = kMouseDown;
            *itemHit = kOutfitBuyItem;
            return 1;
        }
        if (c == 's') {
            ev->what = kMouseDown;
            *itemHit = kOutfitSellItem;
            return 1;
        }
        if (IsArrowKey(c) || c == kPageUpChar || c == kPageDownChar) {
            old = selOutfitItem;
            if (selOutfitListItem != -1) {
                n = 0;
                for (i = 0; i < kMaxOutfits; i++) {
                    if (dockedPortItems[i] != -1)
                        n++;
                }
                if (c == kRightArrowChar) {
                    if (selOutfitListItem < kGridCells - 1) {
                        if (dockedPortItems[outfitScroll + selOutfitListItem
                                            + 1] != -1)
                            selOutfitListItem++;
                    } else if (outfitScroll < n - kGridCells) {
                        outfitScroll += kGridCols;
                        selOutfitListItem -= kGridCols - 1;
                    }
                } else if (c == kLeftArrowChar) {
                    if (selOutfitListItem > 0) {
                        selOutfitListItem--;
                    } else if (outfitScroll > 0) {
                        outfitScroll -= kGridCols;
                        selOutfitListItem += kGridCols - 1;
                    }
                } else if (c == kUpArrowChar || c == kPageUpChar) {
                    if (selOutfitListItem >= kGridCols)
                        selOutfitListItem -= kGridCols;
                    else if (outfitScroll > 0)
                        outfitScroll -= kGridCols;
                } else if (c == kDownArrowChar || c == kPageDownChar) {
                    if (selOutfitListItem < kGridCells - kGridCols) {
                        if (dockedPortItems[outfitScroll + selOutfitListItem
                                            + kGridCols] != -1)
                            selOutfitListItem += kGridCols;
                    } else if (outfitScroll < n - kGridCells) {
                        outfitScroll += kGridCols;
                    }
                }
                selOutfitItem = dockedPortItems[outfitScroll + selOutfitListItem];
                while (selOutfitItem == -1 && selOutfitListItem > 0) {
                    selOutfitListItem--;
                    selOutfitItem = dockedPortItems[outfitScroll + selOutfitListItem];
                }
            } else {
                if (c == kRightArrowChar || c == kDownArrowChar ||
                    c == kPageDownChar)
                    selOutfitListItem = 0;
                else
                    selOutfitListItem = kGridCells - 1;
                selOutfitItem = dockedPortItems[outfitScroll + selOutfitListItem];
                while (selOutfitItem == -1 && selOutfitListItem > 0) {
                    selOutfitListItem--;
                    selOutfitItem = dockedPortItems[outfitScroll + selOutfitListItem];
                }
            }
            if (selOutfitItem != old) {
                if (selOutfitListItem != -1) {
                    LoadDescription(dialogDescTextPtr,
                                    selOutfitItem + kOutfitDescBase);
                    RedrawDialog(outfitDialog);
                    canBuy = CanBuyOutfitItem(selOutfitItem);
                    if (shipSystems[selOutfitItem] > 0) {
                        if ((outfitSystem[selOutfitItem].flags
                             & kOutfCantSell) != 0)
                            canSell = 0;
                        else
                            canSell = 1;
                    } else {
                        canSell = 0;
                    }
                } else {
                    canBuy = canSell = 0;
                }
            }
        }
    }
    if (ev->what == kMouseDown) {
        SetDialogGWorld(outfitDialog);
        RedrawDialog(outfitDialog);
        where = ev->where;
        GetDialogItem(outfitDialog, kGridItem, &itemType, &item, &gridBox);
        if (PtInRectPoint(where, &gridBox)) {
            n = CE_GridDivide(where.h - gridBox.left, ceGridCellWidth); /* F13.01 */
            row = CE_GridDivide(where.v - gridBox.top, ceGridCellHeight);
            if (n >= 0 && n <= kGridCols - 1 && row >= 0 &&
                row <= kGridCells / kGridCols - 1) {
                oldPos = selOutfitListItem;
                selOutfitListItem = row * kGridCols + n;
                if (dockedPortItems[selOutfitListItem + outfitScroll] == -1) {
                    selOutfitListItem = selOutfitItem = -1;
                } else {
                    selOutfitItem =
                        dockedPortItems[selOutfitListItem + outfitScroll];
                }
                if (selOutfitListItem != oldPos) {
                    SetDialogGWorld(outfitDialog);
                    InvalDialogItem(outfitDialog, kOutfitDoneItem);
                    InvalDialogItem(outfitDialog, kOutfitSellItem);
                    InvalDialogItem(outfitDialog, kOutfitBuyItem);
                    InvalDialogItem(outfitDialog, kGridItem);
                    InvalDialogItem(outfitDialog, kOutfitDescItem);
                    InvalDialogItem(outfitDialog, kOutfitPictItem);
                    InvalDialogItem(outfitDialog, kOutfitPricesItem);
                    InvalDialogItem(outfitDialog, kOutfitScrollUpItem);
                    InvalDialogItem(outfitDialog, kOutfitScrollDownItem);
                    if (selOutfitItem != -1) {
                        canBuy = CanBuyOutfitItem(selOutfitItem);
                        if (shipSystems[selOutfitItem] > 0) {
                            if ((outfitSystem[selOutfitItem].flags
                                 & kOutfCantSell) != 0)
                                canSell = 0;
                            else
                                canSell = 1;
                        } else {
                            canSell = 0;
                        }
                        LoadDescription(dialogDescTextPtr,
                                        selOutfitItem + kOutfitDescBase);
                    } else {
                        canBuy = canSell = 0;
                        strncpy(dialogDescTextPtr, "", 3);
                    }
                }
                lastClickItem = selOutfitListItem;
                lastClickTime = ev->when;
                *itemHit = -1;
                return 1;
            }
        }
        OutfitDialogUpdate();
        n = TrackOutfitButtons(where);
        if (n == 0) {
            *itemHit = kOutfitDoneItem;
            return 1;
        }
        if (n == 1) {
            *itemHit = kOutfitBuyItem;
            return 1;
        }
        if (n == 2) {
            *itemHit = kOutfitSellItem;
            return 1;
        }
        if (n == 3) {
            *itemHit = kOutfitScrollUpItem;
            return 1;
        }
        if (n == 4) {
            *itemHit = kOutfitScrollDownItem;
            return 1;
        }
        *itemHit = -1;
        return 1;
    }
    if (ev->what == kUpdateEvt) {
        OutfitDialogUpdate();
        return 1;
    }
    if (ReadTick() >= missionOfferTime) {
        *itemHit = kOutfitOfferItem;
        missionOfferTime = ReadTick() + Rand(kMissionOfferSpread) + kMissionOfferSpread;
        return 1;
    }
    return 0;
}

// FUNCTION: EVNOVA 0x00490c70
void OutfitDialogUpdate(void)
{
    short loaded;
    unsigned char line1[256];
    short itemType;
    Handle item;
    Rect bounds;
    Rect box;
    unsigned char line2[256];
    short i;
    short drawn;
    int32_t cost;
    int32_t mass;
    int32_t needed;

    SetGWorldContainer(&loadPort);
    RGBForeColor(blackColor);
    PaintDialogBackground(outfitDialog, outfitBackgroundPic);
    RGBForeColor(blackColor);
    loaded = 0;
    GetDialogItem(outfitDialog, kGridItem, &itemType, &item, &box);
    if (RectInRgn(&box, GetCWindowVisRgn(FrontWindow(outfitDialog)))) {
        TextFont(smallTextFont);
        TextSize(smallTextSize);
        RGBForeColor(blackColor);
        drawn = 0;
        for (i = outfitScroll; i < kMaxOutfits; i++) {
            if (drawn < kGridCells && (i >= 0 && dockedPortItems[i] != -1)) {
                if (loaded < kMaxIconLoads) {
                    if (i - outfitScroll >= 0 &&
                        i - outfitScroll < kGridCells) {
                        if (!RetrieveMenuIcon(dockedPortItems[i] + kOutfitPictBase,
                                            &loadPort,
                                            &listPicScreenRect[i - outfitScroll]))
                            loaded++;
                    } else {
                        loaded++;
                    }
                } else {
                    InvalDialogRect(outfitDialog, &box);
                    break;
                }
                if (shipSystems[dockedPortItems[i]] > 0) {
                    NumToString(shipSystems[dockedPortItems[i]], line1);
                    RGBForeColor(whiteColor);
                    CE_SetPen(listScreenRect[i - outfitScroll].right /* F12.54 */
                                  - (StringWidth(line1) + CE_Scale(3)),
                              listScreenRect[i - outfitScroll].top + CE_Scale(12));
                    DrawString(line1);
                    RGBForeColor(blackColor);
                }
                if (cheatsActive) {
                    NumToString(dockedPortItems[i] + kFirstResourceID, line1);
                    RGBForeColor(whiteColor);
                    MoveTo((listScreenRect[i - outfitScroll].left
                               + listScreenRect[i - outfitScroll].right
                               - StringWidth(line1)) / 2,
                           listScreenRect[i - outfitScroll].top + 24);
                    DrawString(line1);
                    RGBForeColor(blackColor);
                }
                if (SplitTwoLineString(outfitShortNames[dockedPortItems[i]],
                                       line1, line2)) {
                    if (isalpha(line1[1]) || isdigit(line1[1]))
                        RGBForeColor(whiteColor);
                    else
                        RGBForeColor(&rgbLessDarkGrey);
                    CE_SetPen((listScreenRect[i - outfitScroll].left /* F12.51 */
                                   + listScreenRect[i - outfitScroll].right) / 2
                                  - StringWidth(line1) / 2,
                              listScreenRect[i - outfitScroll].bottom - CE_Scale(14));
                    DrawString(line1);
                    if (isalpha(line2[1]) || isdigit(line2[1]))
                        RGBForeColor(whiteColor);
                    else
                        RGBForeColor(&rgbLessDarkGrey);
                    CE_SetPen((listScreenRect[i - outfitScroll].left /* F12.52 */
                                   + listScreenRect[i - outfitScroll].right) / 2
                                  - StringWidth(line2) / 2,
                              listScreenRect[i - outfitScroll].bottom - CE_Scale(3));
                    DrawString(line2);
                    RGBForeColor(blackColor);
                } else {
                    CE_SetPen((listScreenRect[i - outfitScroll].left /* F12.53 */
                                   + listScreenRect[i - outfitScroll].right) / 2
                                  - StringWidth(line1) / 2,
                              listScreenRect[i - outfitScroll].bottom - CE_Scale(6));
                    RGBForeColor(whiteColor);
                    DrawString(line1);
                    RGBForeColor(blackColor);
                }
                RGBForeColor(&shopGridColor[1]);
                FrameRect(&listScreenRect[i - outfitScroll]);
                RGBForeColor(blackColor);
                drawn++;
            }
        }
        if (selOutfitListItem != -1) {
            RGBForeColor(&shopGridColor[0]);
            FrameRect(&listScreenRect[selOutfitListItem]);
            RGBForeColor(blackColor);
        }
    }
    if (selOutfitListItem != -1) {
        GetDialogItem(outfitDialog, kOutfitPictItem, &itemType, &item, &box);
        if (RectInRgn(&box, GetCWindowVisRgn(FrontWindow(outfitDialog)))) {
            if (previewPicID != selOutfitItem + kOutfitPictBase) {
                if (previewPic != NULL) {
                    QDReleaseResource(previewPic);
                    previewPic = NULL;
                }
                previewPicID = selOutfitItem + kOutfitPictBase;
                if (previewPicID >= kFirstResourceID) {
                    previewPic = GetPicture(previewPicID);
                }
            }
            if (previewPic != NULL) {
                RGBForeColor(blackColor);
                DrawPicHandle(previewPic, &box);
            } else {
                RGBForeColor(whiteColor);
                TextFont(smallTextFont);
                TextSize(smallTextSize);
                GetIndString(line1, kGameStrList, kStrNoPicture);
                DrawCenteredText(line1, box.left, box.right, (box.bottom + box.top) / 2 - 6);
                GetIndString(line1, kGameStrList, kStrAvailable);
                DrawCenteredText(line1, box.left, box.right, (box.bottom + box.top) / 2 + 6);
                RGBForeColor(blackColor);
            }
        }
        GetDialogItem(outfitDialog, kOutfitPricesItem, &itemType, &item, &box);
        if (RectInRgn(&box, GetCWindowVisRgn(FrontWindow(outfitDialog)))) {
            TextFont(smallTextFont);
            TextSize(smallTextSize);
            RGBForeColor(whiteColor);
            MoveTo(box.left, box.top + 12);
            DrawIndString(kGameStrList, kStrItemPrice);
            MoveTo(box.left + 70, box.top + 12);
            /* dropped, as in DoOutfitDialog */
            cost = ApplyPriceAndTechnologyFlux(outfitSystem[selOutfitItem].cost, priceFluxMult[kOutfitPrices],
                            outfitSystem[selOutfitItem].techLevel,
                            stellarData[shipData->targetStellar].techLevel);
            cost = AdjustedItemCost(&outfitSystem[selOutfitItem], &shipClass[shipData->type]);
            DrawCommaNumber(cost);
            DrawString("\p ");
            DrawIndString(kGameStrList, kStrCr);
            MoveTo(box.left, box.top + 24);
            DrawIndString(kGameStrList, kStrYouHave);
            MoveTo(box.left + 70, box.top + 24);
            DrawCommaNumber(shipData->credits);
            DrawString("\p ");
            DrawIndString(kGameStrList, kStrCr);
            if (outfitSystem[selOutfitItem].mass > 0) {
                MoveTo(box.left, box.top + 48);
                DrawIndString(kGameStrList, kStrItemMass);
                MoveTo(box.left + 70, box.top + 48);
                mass = AdjustedItemMass(&outfitSystem[selOutfitItem],
                                        &shipClass[shipData->type]);
                DrawCommaNumber(mass);
                DrawString("\p ");
                if (mass == 1)
                    DrawString(tonString);
                else
                    DrawString(tonsString);
                MoveTo(box.left, box.top + 60);
                DrawIndString(kGameStrList, kStrAvailableCount);
                MoveTo(box.left + 70, box.top + 60);
                mass = ShipFreeMass();
                if (mass < 0)
                    mass = 0;
                DrawCommaNumber(mass);
                DrawString("\p ");
                if (mass == 1)
                    DrawString(tonString);
                else
                    DrawString(tonsString);
            }
            MoveTo(box.left, box.top + 93);
            if (HasMaxOfItem(selOutfitItem, NULL, NULL)) {
                if (shipSystems[selOutfitItem] > 0)
                    DrawIndString(kGameStrList, kStrCannotHaveMore);
                else
                    DrawIndString(kGameStrList, kStrCannotHaveAny);
            } else {
                needed = AdjustedItemMass(&outfitSystem[selOutfitItem],
                                        &shipClass[shipData->type]);
                if (needed > 0 && needed > ShipFreeMass()) {
                    if (shipSystems[selOutfitItem] > 0)
                        DrawIndString(kGameStrList, kStrCannotHoldMore);
                    else
                        DrawIndString(kGameStrList, kStrCannotHoldAny);
                }
            }
            RGBForeColor(blackColor);
        }
    }
    GetDialogItem(outfitDialog, kOutfitDescItem, &itemType, &item, &box);
    if (RectInRgn(&box, GetCWindowVisRgn(FrontWindow(outfitDialog)))) {
        TextFont(smallTextFont);
        TextSize(smallTextSize);
        TETextBox(dialogDescTextPtr, strlen(dialogDescTextPtr), &box, 0);
        InvertRect(&box);
    }
    DrawOutfitButtons(-1);
    SWSetPortToWindow(gSpriteWorld);
    SetDialogGWorld(outfitDialog);
    CopyLoadPortToDialog(outfitDialog, NULL);
}

#define kPortDlogID         1000
#define kShipBuyDays        4
#define kAllButtonsOff      -8

#define kPortPlayerInfoItem  2
#define kPortMapItem         3
#define kPortNameItem        3
#define kPortPictItem        5
#define kPortDescItem        6
#define kPortMissionInfoItem 14
#define kPortOfferItem       15     /* a mission offer falls due */

#define SpobHasTrade(s)     ((s)->flags & kSpobTradeCenter)
#define SpobHasOutfitter(s) ((s)->flags & kSpobHasOutfitter)
#define SpobAmbientLoop(s)  ((s)->flags2 & kSpobLoopSound)

// FUNCTION: EVNOVA 0x00491950
Boolean CanBuyOutfitItem(short outfit)
{
    Boolean isCargo;
    Boolean isMap;
    int32_t freeMass;
    int32_t mass;
    int32_t cost;
    Boolean can;
    Boolean isFakeID;
    Boolean avail;
    short i;
    short cargoDelta;

    if (outfit != -1) {
        freeMass = ShipFreeMass();
        if (outfitSystem[outfit].techLevel != -1) {
            can = 0;
            if (outfitSystem[outfit].techLevel <=
                    stellarData[shipData[0].targetStellar].techLevel) {
                can = 1;
            } else {
                for (i = 0; i < kSpecialTechs; i++) {
                    if (stellarData[shipData[0].targetStellar]
                                .specialTech[i] == outfitSystem[outfit].techLevel) {
                        can = 1;
                        break;
                    }
                }
            }
            if (!can)
                return 0;
        }
        mass = AdjustedItemMass(&outfitSystem[outfit],
                                &shipClass[shipData[0].type]);
        if (!HasMaxOfItem(outfit, 0, 0)
                && (freeMass >= mass || mass <= 0)) {
            isCargo = 0;
            cargoDelta = 0;
            isMap = 0;
            isFakeID = 0;
            for (i = 0; i < kOutfMods; i++) {
                if (outfitSystem[outfit].modType[i] == kOutfModCargo) {
                    isCargo = 1;
                    cargoDelta = outfitSystem[outfit].modVal[i];
                }
                if (outfitSystem[outfit].modType[i] == kOutfModMap)
                    isMap = 1;
                if (outfitSystem[outfit].modType[i] == kOutfModFakeID)
                    isFakeID = 1;
            }
            if (outfitSystem[outfit].modType[0] == kOutfModAmmo) {
                if (outfitSystem[outfit].modVal[0] >= 0) {
                    if (weaponStats[outfitSystem[outfit].modVal[0]].guidance ==
                            kGuidanceBay) {
                        if (CanBuyFighter(
                                weaponStats[outfitSystem[outfit].modVal[0]].ammoType
                                    - kFirstResourceID,
                                outfit, outfitSystem[outfit].modVal[0]))
                            can = 1;
                        else
                            can = 0;
                    } else {
                        can = 1;
                    }
                } else {
                    can = 1;
                }
            } else if (isCargo) {
                if (cargoDelta < 0) {
                    if (shipClass[shipData[0].type].massExpansionsAllowed == 0) {
                        can = 0;
                    } else if (ShipTotalHolds() - TotalCargo(shipData) >= abs(cargoDelta)) {
                        can = 1;
                    } else {
                        can = 0;
                    }
                } else {
                    can = 1;
                }
            } else if (isMap) {
                if (!boughtMap)
                    can = 1;
                else
                    can = 0;
            } else if (isFakeID) {
                if (!boughtID)
                    can = 1;
                else
                    can = 0;
            } else {
                can = 1;
            }
        } else {
            can = 0;
        }
        if (can) {
            avail = 1;
            if (playerIsLanded != 0) {
                if (shipData[0].targetStellar != -1) {
                    if (InGovtClass(outfitSystem[outfit].govtRestrict, kRestrictToGovt)) {
                        avail = 0;
                        if (stellarData[shipData[0].targetStellar].govt ==
                                outfitSystem[outfit].govtRestrict - ResClassBase(kRestrictToGovt))
                            avail = 1;
                        else if (stellarData[shipData[0].targetStellar].govt != -1
                                 && GovtAllies(stellarData[shipData[0].targetStellar].govt,
                                               outfitSystem[outfit].govtRestrict
                                                   - ResClassBase(kRestrictToGovt)))
                            avail = 1;
                    } else if (InGovtClass(outfitSystem[outfit].govtRestrict, kRestrictToGovtOrIndep)) {
                        avail = 0;
                        if (stellarData[shipData[0].targetStellar].govt ==
                                outfitSystem[outfit].govtRestrict - ResClassBase(kRestrictToGovtOrIndep)) {
                            avail = 1;
                        } else if (stellarData[shipData[0].targetStellar].govt != -1) {
                            if (GovtAllies(stellarData[shipData[0].targetStellar].govt,
                                           outfitSystem[outfit].govtRestrict
                                               - ResClassBase(kRestrictToGovtOrIndep)))
                                avail = 1;
                        } else {
                            avail = 1;
                        }
                    } else if (InGovtClass(outfitSystem[outfit].govtRestrict, kRestrictNotGovt)) {
                        avail = 1;
                        if (stellarData[shipData[0].targetStellar].govt ==
                                outfitSystem[outfit].govtRestrict - ResClassBase(kRestrictNotGovt))
                            avail = 0;
                        else if (stellarData[shipData[0].targetStellar].govt != -1
                                 && GovtAllies(stellarData[shipData[0].targetStellar].govt,
                                               outfitSystem[outfit].govtRestrict
                                                   - ResClassBase(kRestrictNotGovt)))
                            avail = 0;
                    } else if (InGovtClass(outfitSystem[outfit].govtRestrict, kRestrictNotGovtOrIndep)) {
                        avail = 1;
                        if (stellarData[shipData[0].targetStellar].govt ==
                                outfitSystem[outfit].govtRestrict - ResClassBase(kRestrictNotGovtOrIndep)) {
                            avail = 0;
                        } else if (stellarData[shipData[0].targetStellar].govt != -1) {
                            if (GovtAllies(stellarData[shipData[0].targetStellar].govt,
                                           outfitSystem[outfit].govtRestrict
                                               - ResClassBase(kRestrictNotGovtOrIndep)))
                                avail = 0;
                        } else {
                            avail = 0;
                        }
                    }
                }
            }
            if (avail) {
                if (!PlayerMeetsRequirements(outfitSystem[outfit].requires[0],
                                             outfitSystem[outfit].requires[1]))
                    can = 0;
            }
        }
        if (can) {
            if (!EvalMissionBitTestString(outfitSystem[outfit].availability))
                can = 0;
        }
        if (can) {
            /* BUG: the price is the selected outfit's, not `outfit's; every caller passes the selected one */
            cost = ApplyPriceAndTechnologyFlux(outfitSystem[selOutfitItem].cost, priceFluxMult[kOutfitPrices],
                                               outfitSystem[selOutfitItem].techLevel,
                                               stellarData[shipData[0].targetStellar].techLevel);
            cost = AdjustedItemCost(&outfitSystem[selOutfitItem], &shipClass[shipData[0].type]);
            if (shipData[0].credits < cost)
                can = 0;
        }
    } else {
        can = 0;
    }
    return can;
}

// FUNCTION: EVNOVA 0x00491f30
void DoPortDialog(SpobRecord *spob, short stellar)
{
    Boolean uninhabited;
    short i;
    short itemHit;
    short savedStellar;
    short savedTargetKind;
    short n;
    short j;
    Boolean quit;

    quit = 0;
    if (screenFaded != 0)
        return;
    onPlanet = 1;
    dockedPort = spob;
    didOutfit = didBuyShip = 0;
    strncpy(descTextPtr, "", 5);
    LoadDescription(descTextPtr, stellar + kFirstResourceID);
    for (i = 0; i <= kLastPriceMult; i++)
        priceFluxMult[i] = 1.0f;
    if (spob->govt != -1) {
        for (i = 0; i < kMaxRanks; i++) {
            if (rankData[i].active != 0 && rankData[i].loaded != 0
                    && GovtAllies(spob->govt, rankData[i].govt)) {
                for (j = 0; j <= kLastPriceMult; j++)
                    priceFluxMult[j] *= (float)rankData[i].priceMod
                                        * kPortPriceScale;
            }
        }
    }
    portDialog = NULL;
    portDialog = GetNewDialog(kPortDlogID, PortDialogUpdate,
                                  PortFilter);
    if (portDialog == NULL)
        return;
    if (spob->custSndID >= kFirstResourceID && settings.ambientSounds != 0) {
        planetSnd = ST_LoadSndResource(spob->custSndID);
        planetSoundSpec.handle = planetSnd;
        planetSoundSpec.leftLevel = gSoundVolume;
        planetSoundSpec.rightLevel = gSoundVolume;
        ambientNoiseDelay = 0;
    } else {
        planetSnd = NULL;
    }
    CenterWindow(FrontWindow(portDialog), gWind);
    if (SpobUninhabited(dockedPort) != 0)
        canDoMissions = 0;
    else
        canDoMissions = 1;
    SetDialogGWorld(portDialog);
    BackColor(blackColor);
    ShowWindowNoFlash(FrontWindow(portDialog));
    BackColor(whiteColor);
    SetDialogGWorld(portDialog);
    FlushEvents(everyEvent - diskMask, 0);
    RGBForeColor(blackColor);
    RedrawDialog(portDialog);
    PortDialogUpdate();
    SelectWindow(FrontWindow(portDialog));
    BringToFront(FrontWindow(portDialog));
    SWSetPortToWorkArea(gSpriteWorld);
    RGBForeColor(blackColor);
    PaintRect(&gSpriteWorld->workFrameP->frameRect);
    SWSetPortToWindow(gSpriteWorld);
    DrawStatusRadar(1);
    DrawStatusCargo();
    SetDialogGWorld(portDialog);
    UpdateAllPortDialogs();
    MissionLandCheck();
    HandleStellarSystemVisibility();
    DrawStatusCargo();
    UpdateAllPortDialogs();
    missionsOutside = kPortVenue;
    offeringFromShip = 0;
    missionOfferTime = ReadTick() + Rand(kMissionOfferSpread)
                       + kMissionOfferSpread;
    OfferMissionFromPort(kPortVenue);
    do {
        if (gQuit)
            quit = 1;
        MyModalDialog(portDialog, PortFilter, &itemHit, 0);
        if (gQuit)
            quit = 1;
        if (itemHit == kPortLeaveItem) {
            quit = 1;
        } else if (itemHit == kPortPlayerInfoItem) {
            DoPlayerInfoDialog();
            SetDialogGWorld(portDialog);
            RedrawDialog(portDialog);
        } else if (itemHit == kPortMapItem) {
            savedStellar = shipData->targetStellar;
            savedTargetKind = shipData->navTargetKind;
            hypergateMapMode = 0;
            DoSystemMap();
            shipData->targetStellar = savedStellar;
            shipData->navTargetKind = savedTargetKind;
            UpdateAllPortDialogs();
            SetDialogGWorld(portDialog);
            RedrawDialog(portDialog);
        } else if (itemHit == kPortRefuelItem) {
            uninhabited = SpobUninhabited(dockedPort);
            if (!uninhabited) {
                n = ShipFuelCapacity(shipData);
                shipData->fuel = (short)shipData->fuel;
                n -= shipData->fuel;
                if (dockedPort->dominated == 0) {
                    if (n > shipData->credits)
                        n = shipData->credits;
                    shipData->credits -= n;
                }
                shipData->fuel += n;
                statusRedraw[kRedrawFuel] = 1;
                statusRedraw[kRedrawCargo] = 1;
                gSpriteWorld->fastBlit = 1; /* DrawStatus copies to the window only then */
                DrawStatus();
                gSpriteWorld->fastBlit = 0;
                SetDialogGWorld(portDialog);
            }
            SetDialogGWorld(portDialog);
            RedrawDialog(portDialog);
        } else if (itemHit == kPortPictItem) {
            if (planetSnd != NULL
                    && SpobAmbientLoop(dockedPort) == 0)
                ST_PlaySoundParam(&planetSoundSpec);
        } else if (itemHit == kPortTradeItem) {
            if (SpobHasTrade(dockedPort) != 0) {
                SetDialogGWorld(portDialog);
                DrawPlanetButtons(kAllButtonsOff);
                DoTradeDialog();
                statusRedraw[kRedrawCargo] = 1;
                DrawStatus();
                SetDialogGWorld(portDialog);
                RedrawDialog(portDialog);
            }
        } else if (itemHit == kPortOutfitItem) {
            if (SpobHasOutfitter(dockedPort) != 0) {
                InvalDialogItem(portDialog, kPortOutfitItem);
                UpdateAllPortDialogs();
                DoOutfitDialog();
                statusRedraw[kRedrawCargo] = 1;
                DrawStatus();
                SetDialogGWorld(portDialog);
                RedrawDialog(portDialog);
            }
        } else if (itemHit == kPortShipyardItem) {
            if (SpobHasShipyard(dockedPort) != 0) {
                InvalDialogItem(portDialog, kPortShipyardItem);
                UpdateAllPortDialogs();
                shipBuyMode = kModeBuyShip;
                DoShipyardDialog();
                statusRedraw[kRedrawCargo] = 1;
                SetDialogGWorld(portDialog);
                RedrawDialog(portDialog);
            }
        } else if (itemHit == kPortMissionsItem) {
            if (canDoMissions) {
                savedStellar = shipData->targetStellar;
                savedTargetKind = shipData->navTargetKind;
                SetDialogGWorld(portDialog);
                RedrawDialog(portDialog);
                UpdateAllPortDialogs();
                reenterMissionDialog = 0;
                do {
                    DoMissionDialog();
                    statusRedraw[kRedrawCargo] = 1;
                    statusRedraw[kRedrawNav] = 1;
                    DrawStatus();
                } while (reenterMissionDialog != 0);
                SetDialogGWorld(portDialog);
                RedrawDialog(portDialog);
                shipData->targetStellar = savedStellar;
                shipData->navTargetKind = savedTargetKind;
                statusRedraw[kRedrawCargo] = 1;
                statusRedraw[kRedrawNav] = 1;
                DrawStatus();
            }
        } else if (itemHit == kPortBarItem) {
            SetDialogGWorld(portDialog);
            RedrawDialog(portDialog);
            UpdateAllPortDialogs();
            if (SpobHasBar(dockedPort) != 0) {
                DoBarDialog();
                DrawStatusCargo();
                SetDialogGWorld(portDialog);
                RedrawDialog(portDialog);
            }
        } else if (itemHit == kPortMissionInfoItem) {
            CountListedMissions(n, i);
            if (n > 0) {
                DoMissionInfoDialog();
                SetDialogGWorld(portDialog);
                RedrawDialog(portDialog);
            }
        } else if (itemHit == kPortOfferItem) {
            if (OfferMissionFromPort(kPortVenue)) {
                SetDialogGWorld(portDialog);
                UpdateAllPortDialogs();
            }
        }
    } while (!quit);
    DoEscortLand();
    if (planetPicContainer.world != NULL)
        DisposeGWorldContainer(&planetPicContainer);
    if (portBackgroundPic != NULL) {
        QDReleaseResource(portBackgroundPic);
        portBackgroundPic = NULL;
    }
    if (planetSnd != NULL) {
        ST_HaltSound(planetSnd);
        ST_DisposeSound(planetSnd);
    }
    if (didOutfit)
        IncrementGameTime();
    if (didBuyShip) {
        for (i = 0; i <= kShipBuyDays - 1; i++)
            IncrementGameTime();
    }
    if (didOutfit || didBuyShip) {
        shipData->targetShip = -1;
        statusRedraw[kRedrawWeap] = 1;
    }
    DisposeDialogNoFlash(portDialog);
    portDialog = NULL;
    onPlanet = 0;
}

#define kAmbientPeriod 480
#define kNameBaseline  18
#define kNameSize      18

// FUNCTION: EVNOVA 0x004928a0
Boolean PortFilter(int32_t unused, EventRecord *ev, short *itemHit)
{
    Rect box;
    short itemType;
    Handle item;
    Point where;
    short button;
    int key;

    *itemHit = -1;
    if (absquatulateStr[0] != 0) {
        ev->what = kMouseDown;
        *itemHit = kPortLeaveItem;
        return 1;
    }
    if (SpobUninhabited(dockedPort))
        canDoMissions = 0;
    else
        canDoMissions = 1;
    if (ev->what == kActivateEvt && ambientNoiseDelay != 0)
        ambientNoiseDelay = ReadTick() + kAmbientPeriod + Rand(kAmbientPeriod);
    if (planetSnd != NULL) {
        if ((dockedPort->flags2 & kSpobLoopSound) != 0) {
            if (ST_IsSoundPlaying(planetSnd) == 0)
                ST_PlaySoundParam(&planetSoundSpec);
        } else if (ReadTick() >= ambientNoiseDelay) {
            ST_PlaySoundParam(&planetSoundSpec);
            ambientNoiseDelay = ReadTick() + kAmbientPeriod + Rand(kAmbientPeriod);
        }
    }
    *itemHit = -1;
    if (ev->what == kActivateEvt) /* a second time */
        ambientNoiseDelay = ReadTick() + kAmbientPeriod + Rand(kAmbientPeriod);
    if (ev->what == kKeyDown) {
        if (KeyCheck(keyPrefs.map) && mapDialog == NULL) {
            *itemHit = kPortMapItem;
            return 1;
        }
        if (KeyCheck(keyPrefs.playerInfo) && infoDialog == NULL) {
            *itemHit = kPortPlayerInfoItem;
            return 1;
        }
        if (KeyCheck(keyPrefs.missions) && missionInfoDialog == NULL) {
            *itemHit = kPortMissionInfoItem;
            return 1;
        }
        key = ev->message & charCodeMask;
        key = tolower(key);
        if (IsDoneKey(key)) {
            ev->what = kMouseDown;
            *itemHit = kPortLeaveItem;
            return 1;
        }
        if (key == 'r' || key == 'f') {
            *itemHit = kPortRefuelItem;
            return 1;
        }
        if (key == 'c' || key == 't') {
            *itemHit = kPortTradeItem;
            return 1;
        }
        if (key == 'o') {
            *itemHit = kPortOutfitItem;
            return 1;
        }
        if (key == 's') {
            *itemHit = kPortShipyardItem;
            return 1;
        }
        if (key == 'n') {
            *itemHit = kPortMissionsItem;
            return 1;
        }
        if (key == 'b') {
            *itemHit = kPortBarItem;
            return 1;
        }
    }
    if (ev->what == kMouseDown) {
        where = ev->where;
        PortDialogUpdate();
        button = TrackPlanetButtons(where);
        GetDialogItem(portDialog, kPortPictItem, &itemType, &item, &box);
        if (PtInRectPoint(where, &box)) {
            *itemHit = kPortPictItem;
            return 1;
        }
        if (button == 0) {
            *itemHit = kPortLeaveItem;
            return 1;
        }
        if (button == 1) {
            *itemHit = kPortRefuelItem;
            return 1;
        }
        if (button == 2) {
            *itemHit = kPortTradeItem;
            return 1;
        }
        if (button == 3) {
            *itemHit = kPortOutfitItem;
            return 1;
        }
        if (button == 4) {
            *itemHit = kPortShipyardItem;
            return 1;
        }
        if (button == 5) {
            *itemHit = kPortMissionsItem;
            return 1;
        }
        if (button == 6) {
            *itemHit = kPortBarItem;
            return 1;
        }
        *itemHit = -1;
        return 1;
    }
    if (ev->what == kUpdateEvt) {
        PortDialogUpdate();
        return 1;
    }
    return 0;
}

// FUNCTION: EVNOVA 0x00492c40
void PortDialogUpdate(void)
{
    Rect bounds;
    Rect box;
    short itemType;
    Handle item;

    SetGWorldContainer(&loadPort);
    RGBForeColor(blackColor);
    PaintDialogBackground(portDialog, portBackgroundPic);
    GetDialogItem(portDialog, kPortNameItem, &itemType, &item, &box);
    if (RectInRgn(&box, GetCWindowVisRgn(FrontWindow(portDialog)))) {
        RGBForeColor(blackColor);
        PaintRect(&box);
        RGBForeColor(whiteColor);
        MoveTo(box.left, box.top + kNameBaseline);
        TextFont(timesFont);
        TextSize(kNameSize);
        DrawCenteredText((StringPtr)dockedPort->name, box.left, box.right, /* F12.55 */
                         box.top + CE_Scale(kNameBaseline));
        RGBForeColor(blackColor);
    }
    GetDialogItem(portDialog, kPortPictItem, &itemType, &item, &box);
    if (RectInRgn(&box, GetCWindowVisRgn(FrontWindow(portDialog)))) {
        if (planetPicContainer.world != NULL)
            CopyBits(GetGWCPixMap(&planetPicContainer),
                     GetGWCPixMap(&loadPort),
                     &planetPicContainer.bounds, &box, srcCopy,
                     GetCWindowVisRgn(FrontWindow(portDialog)));
    }
    GetDialogItem(portDialog, kPortDescItem, &itemType, &item, &box);
    if (RectInRgn(&box, GetCWindowVisRgn(FrontWindow(portDialog)))) {
        RGBForeColor(blackColor);
        TextFont(smallTextFont);
        TextSize(smallTextSize);
        TETextBox(descTextPtr, strlen(descTextPtr), &box, 0);
        InvertRect(&box);
    }
    SetGWorldContainer(&loadPort);
    DrawPlanetButtons(kAllButtonsOff);
    SWSetPortToWindow(gSpriteWorld);
    SetDialogGWorld(portDialog);
    RGBForeColor(blackColor);
    CopyLoadPortToDialog(portDialog, NULL);
}

/* both parameters are ignored: GetNewDialog has put them in the dialog record */
// FUNCTION: EVNOVA 0x00492f10
void MyModalDialog(DialogPtr dlg, void *eventProc, short *itemHit,
                    short *modifiers)
{
    ModalDialog(NULL, itemHit);
    if (modifiers != NULL)
        *modifiers = GetKeyModifiers();
}

#define kShipyardDlogID 1004
#define kShipyardPictID 8501

/* the shipyard dialog's items; the grid is kGridItem */
#define kShipyardMapItem         3
#define kShipyardPlayerInfoItem  4
#define kShipyardDescItem        6
#define kMovieItem               8
#define kShipyardOfferItem       8      /* a mission offer falls due */
#define kShipyardPricesItem      9
#define kShipyardMissionInfoItem 11

// FUNCTION: EVNOVA 0x00492f30
void DoShipyardDialog(void)
{
    short itemHit;
    Rect box;
    short itemType;
    short halfHeight;
    Handle item;
    unsigned char msgText[256];
    unsigned char defaultName[256];
    char digitBuf[256];
    short j;
    int32_t cost;
    short i;
    Boolean keepsWeapon;
    short savedStellar;
    short n;
    short savedTargetKind;
    Boolean confirmed;
    Boolean done;

    done = 0;
    SetupPortAvailableShipTypes(dockedPort);
    done = 1;
    for (i = 0; i < kMaxShipTypes; i++) {
        if (dockedPortShipTypes[i] != -1) {
            done = 0;
            break;
        }
    }
    if (done) {
        strcpy(textShowString, "");
        if (shipBuyMode == kModeBuyShip)
            StrcatIndCString(textShowString, kGameStrList, kStrNoShipsForSale);
        else
            StrcatIndCString(textShowString, kGameStrList, kStrNoShipsForHire);
        ShowTextDialog(0, 0, 0);
        return;
    }
    SWSetPortToWindow(gSpriteWorld);
    selShipyardItem = -1;
    selShipListItem = -1;
    lastClickItem = -1;
    shipyardScroll = 0;
    canBuy = 0;
    savedStellar = shipData->targetStellar;
    savedTargetKind = shipData->navTargetKind;
    previewPic = NULL;
    previewPicID = -1;
    missionsOutside = kShipyardVenue;
    offeringFromShip = 0;
    missionOfferTime = ReadTick() + Rand(kMissionOfferSpread) + kMissionOfferSpread;
    shipyardDialog = NULL;
    shipyardDialog = GetNewDialog(kShipyardDlogID, ShipyardDialogUpdate, ShipyardFilter);
    if (shipyardDialog == NULL)
        return;
    shipyardBackgroundPic = GetPicture(kShipyardPictID);
    CenterWindow(FrontWindow(shipyardDialog), FrontWindow(portDialog));
    GetDialogItem(shipyardDialog, kGridItem, &itemType, &item, &box);
    SetupListRects(&box);
    strncpy(dialogDescTextPtr, "", 3);
    ShowWindowNoFlash(FrontWindow(shipyardDialog));
    SetDialogGWorld(shipyardDialog);
    FlushEvents(everyEvent - diskMask, 0);
    RGBForeColor(blackColor);
    ShipyardDialogUpdate();
    SelectWindow(FrontWindow(shipyardDialog));
    BringToFront(FrontWindow(shipyardDialog));
    if (shipBuyMode == kModeBuyShip)
        OfferMissionFromPort(kShipyardVenue);
    RedrawDialog(shipyardDialog);
    GetDialogItem(shipyardDialog, kMovieItem, &itemType, &item, &box);

    do {
        if (gQuit)
            done = 1;
        MyModalDialog(shipyardDialog, ShipyardFilter, &itemHit, 0);
        if (itemHit == kShipyardBuyItem) {
            if (selShipyardItem != -1) {
                n = selShipyardItem;
                if (canBuy) {
                    if (shipBuyMode == kModeBuyShip) {
                        RedrawDialog(shipyardDialog);
                        strcpy((char *)msgText, (char *)"");
                        StrcatIndCString((char *)msgText, kGameStrList, kStrNameYourNew);
                        strcat((char *)msgText, " ");
                        strncpy((char *)defaultName, (char *)shipyardLongNames[n], 200);
                        PtoCstr(defaultName);
                        strcat((char *)msgText, (char *)defaultName);
                        strcat((char *)msgText, ": ");
                        CtoPstr((char *)msgText);
                        pstrcpy(defaultName,
                               shipClass[n].name);
                        PtoCstr(defaultName);
                        strcat((char *)defaultName, " ");
                        for (i = 0; i <= 2; i++) {
                            NumToString(Rand(9) + 1, (unsigned char *)digitBuf);
                            PtoCstr((unsigned char *)digitBuf);
                            strcat((char *)defaultName, digitBuf);
                        }
                        CtoPstr((char *)defaultName);
                        confirmed = EVTextInputDialog(msgText,
                                                      defaultName, 64);
                        SetDialogGWorld(shipyardDialog);
                        RedrawDialog(shipyardDialog);
                        if (confirmed) {
                            didBuyShip = 1;
                            cost = ApplyPriceAndTechnologyFlux(
                                PlayerShipTradeInPrice(), priceFluxMult[kOutfitPrices],
                                shipClass[shipData->type].techLevel,
                                stellarData[shipData->targetStellar].techLevel);
                            cost = ApplyPriceAndTechnologyFlux(
                                cost, priceFluxMult[kShipPrices],
                                shipClass[shipData->type].techLevel,
                                stellarData[shipData->targetStellar].techLevel);
                            shipData->credits += cost;
                            crashlog_mission_bit_set(
                                "retiring ship", (char *)shipClass[shipData->type].name,
                                1, shipData->type + kFirstResourceID,
                                shipClass[shipData->type].onRetire);
                            EvalMissionBitSetString(shipClass[shipData->type].onRetire);
                            shipData->type = n;
                            cost = ApplyPriceAndTechnologyFlux(
                                shipClass[n].cost, priceFluxMult[kShipPrices],
                                shipClass[n].techLevel,
                                stellarData[shipData->targetStellar].techLevel);
                            shipData->credits -= cost;
                            pstrcpy(shipName, textInputString);
                            CullNameString(shipName);
                            for (i = 1; i < kMaxShips; i++) {
                                if (shipData[i].active != 0 &&
                                    shipData[i].parentShip == 0 &&
                                    shipData[i].aiType == kAITypeFighter) {
                                    shipData[i].active = 0;
                                }
                            }
                            for (i = 0; i < kMaxWeapTypes; i++) {
                                keepsWeapon = 0;
                                for (j = 0; j < kMaxOutfits; j++) {
                                    if (outfitSystem[j].modType[0] == kOutfModWeapon &&
                                        outfitSystem[j].modVal[0] == i &&
                                        outfitSystem[j].persistent != 0) {
                                        keepsWeapon = 1;
                                        break;
                                    }
                                }
                                if (!keepsWeapon) {
                                    shipData->weap[i].count = 0;
                                    shipData->weap[i].ammo = 0;
                                }
                            }
                            for (i = 0; i < kMaxOutfits; i++) {
                                if (outfitSystem[i].persistent == 0)
                                    shipSystems[i] = 0;
                            }
                            for (j = 0; j < kDefaultOutfitSlots; j++) {
                                if (shipClass[shipData->type].defOutfCount[j] > 0)
                                    shipSystems[shipClass[shipData->type].defOutfID[j]] +=
                                        shipClass[shipData->type].defOutfCount[j];
                            }
                            SystemInfoToShipStats();
                            for (i = 0; i < kMaxWeapTypes; i++) {
                                if (shipClass[shipData->type].weapCount[i] >
                                    shipData->weap[i].count)
                                    shipData->weap[i].count =
                                        shipClass[shipData->type].weapCount[i];
                                if (shipClass[shipData->type].weapAmmo[i] > 0) {
                                    if (weaponStats[i].ammoType >= 0
                                        && weaponStats[i].ammoType < kMaxWeapTypes
                                        && weaponStats[i].guidance != kGuidanceBay)
                                        j = weaponStats[i].ammoType;
                                    else
                                        j = i;
                                    if (shipClass[shipData->type].weapAmmo[i] >
                                        shipData->weap[j].ammo)
                                        shipData->weap[j].ammo =
                                            shipClass[shipData->type].weapAmmo[i];
                                }
                            }
                            DestroyPartialFleetCargo(0);
                            crashlog_mission_bit_set(
                                "purchasing ship", (char *)shipClass[shipData->type].name,
                                1, shipData->type + kFirstResourceID,
                                shipClass[shipData->type].onPurchase);
                            EvalMissionBitSetString(shipClass[shipData->type].onPurchase);
                            shipData->targetShip = -1;
                            shipData->selectedWeapon = -1;
                            playerPaint.red = playerPaint.green =
                                playerPaint.blue = 0;
                            statusRedraw[kRedrawWeap] = 1;
                            statusRedraw[kRedrawNav] = 1;
                            statusRedraw[kRedrawTarg] = 1;
                            statusRedraw[kRedrawCargo] = 1;
                            shipData->shield = ShipShieldCapacity(shipData);
                            shipData->armor = ShipArmorCapacity(shipData);
                            shipData->fuel = ShipFuelCapacity(shipData);
                            shipData->pos.x = dockedPort->pos.h;
                            shipData->pos.y = dockedPort->pos.v;
                            statusRedraw[kRedrawCargo] = 1;
                            LoadIntfResource();
                            DrawStatus();
                            SetDialogGWorld(shipyardDialog);
                            done = 1;
                        }
                        /* BUG: rolled also when the naming dialog was cancelled: the ship may leave the yard */
                        shipClass[selShipyardItem].dailySaleRoll = Rand(100) + 1;
                        SetDialogGWorld(shipyardDialog);
                        RedrawDialog(shipyardDialog);
                    } else {
                        cost = ApplyPriceAndTechnologyFlux(shipClass[selShipyardItem].cost,
                                                   priceFluxMult[kShipPrices],
                                                   shipClass[selShipyardItem].techLevel,
                                                   stellarData[shipData->targetStellar].techLevel);
                        shipData->credits -= cost * 0.1;
                        statusRedraw[kRedrawCargo] = 1;
                        SpawnEscort(selShipyardItem, shipData->targetStellar);
                        shipClass[selShipyardItem].dailyHireRoll = Rand(100) + 1;
                        done = 1;
                    }
                } else {
                    PlaySound(beepSnd[kBeepDenied], 1, gSoundVolume, gSoundVolume);
                }
            } else {
                PlaySound(beepSnd[kBeepDenied], 1, gSoundVolume, gSoundVolume);
            }
        }
        if (itemHit == kShipyardMapItem) {
            savedStellar = shipData->targetStellar;
            savedTargetKind = shipData->navTargetKind;
            hypergateMapMode = 0;
            DoSystemMap();
            shipData->targetStellar = savedStellar;
            shipData->navTargetKind = savedTargetKind;
            SetDialogGWorld(portDialog);
            RedrawDialog(portDialog);
            UpdateAllPortDialogs();
            SetDialogGWorld(shipyardDialog);
            RedrawDialog(shipyardDialog);
        }
        if (itemHit == kShipyardPlayerInfoItem) {
            DoPlayerInfoDialog();
            SetDialogGWorld(portDialog);
            RedrawDialog(portDialog);
            UpdateAllPortDialogs();
            SetDialogGWorld(shipyardDialog);
            RedrawDialog(shipyardDialog);
        }
        if (itemHit == kShipyardOfferItem && shipBuyMode == kModeBuyShip) {
            if (OfferMissionFromPort(kShipyardVenue)) {
                SetDialogGWorld(portDialog);
                UpdateAllPortDialogs();
                SetDialogGWorld(shipyardDialog);
                ShipyardDialogUpdate();
            }
        }
        if (itemHit == kShipyardMissionInfoItem) {
            CountListedMissions(n, i);
            if (n > 0) {
                DoMissionInfoDialog();
                SetDialogGWorld(portDialog);
                RedrawDialog(portDialog);
                PortDialogUpdate();
                SetDialogGWorld(shipyardDialog);
                RedrawDialog(shipyardDialog);
            }
        }
        if (itemHit == kShipyardShipInfoItem && selShipyardItem != -1) {
            ShipyardDialogUpdate();
            DoShipyardDescription(selShipyardItem);
            SetDialogGWorld(shipyardDialog);
            RedrawDialog(shipyardDialog);
        }
        if (itemHit == kShipyardScrollUpItem && shipyardScroll >= kGridCols) {
            shipyardScroll -= kGridCols;
            selShipyardItem = selShipListItem = -1;
            strncpy(dialogDescTextPtr, "", 3);
            EndLoopingMovie();
            RedrawDialog(shipyardDialog);
        }
        if (itemHit == kShipyardScrollDownItem) {
            n = 0;
            for (i = 0; i < kMaxShipTypes; i++) {
                if (dockedPortShipTypes[i] != -1)
                    n++;
            }
            if (shipyardScroll < n - kGridCells) {
                shipyardScroll += kGridCols;
                selShipyardItem = selShipListItem = -1;
                strncpy(dialogDescTextPtr, "", 3);
                EndLoopingMovie();
                RedrawDialog(shipyardDialog);
            }
        }
        if (itemHit == kShipyardDoneItem)
            done = 1;
    } while (!done);

    if (shipBuyMode != kModeBuyShip) {
        n = (GetDialogPortRect(shipyardDialog)->right - GetDialogPortRect(shipyardDialog)->left) / -2;
        halfHeight = (GetDialogPortRect(shipyardDialog)->bottom - GetDialogPortRect(shipyardDialog)->top) / -2;
    }
    EndLoopingMovie();
    DisposeDialogNoFlash(shipyardDialog);
    shipyardDialog = NULL;
    shipyardEgg = 0;
    if (shipyardBackgroundPic != NULL) {
        QDReleaseResource(shipyardBackgroundPic);
        shipyardBackgroundPic = NULL;
    }
    if (previewPic != NULL) {
        QDReleaseResource(previewPic);
        previewPic = NULL;
    }
    if (shipBuyMode != kModeBuyShip) {
        box.left = box.right = ((GetCWindowPortRect(gWind)->left +
                             GetCWindowPortRect(gWind)->right) / 2);
        box.top = box.bottom = ((GetCWindowPortRect(gWind)->top +
                              GetCWindowPortRect(gWind)->bottom) / 2);
        InsetRect(&box, n - 1, halfHeight - 1);
        SWSetPortToWindow(gSpriteWorld);
        RGBForeColor(blackColor);
        PaintRect(&box);
        RedrawStatus(1);
        RedrawComm(0);
    }
    SWSetPortToBackground(gSpriteWorld);
    SetSystemBackgroundColor();
    PaintRect(&gSpriteWorld->backFrameP->frameRect);
    RGBForeColor(blackColor);
    RedrawStatus(0);
    SWSetPortToWindow(gSpriteWorld);
    shipData->targetStellar = savedStellar;
    shipData->navTargetKind = savedTargetKind;
    statusRedraw[kRedrawNav] = 1;
    ResetMissionOfferVenue();
}

// FUNCTION: EVNOVA 0x00493fc0
Boolean ShipyardFilter(int32_t unused, EventRecord *ev, short *itemHit)
{
    Rect gridBox;
    Rect box;
    short itemType;
    Handle item;
    Point where;
    int c;
    short i;
    short n;
    short row;
    short old;

    if (absquatulateStr[0] != 0) {
        ev->what = kMouseDown;
        *itemHit = kShipyardDoneItem;
        return 1;
    }
    LoopingMovieIdle();
    *itemHit = -1;
    CalcShipCanBuy();
    if (ev->what == kKeyDown || ev->what == kAutoKey) {
        c = ev->message & charCodeMask;
        if (ev->what == kKeyDown) {
            if (IsDoneKey(c)) {
                ev->what = kMouseDown;
                *itemHit = kShipyardDoneItem;
                return 1;
            }
            c = tolower(c);
            if ((c == 'b' && shipBuyMode == kModeBuyShip) || (c == 'h' && shipBuyMode == kModeHireShip)) {
                ev->what = kMouseDown;
                *itemHit = kShipyardBuyItem;
                return 1;
            }
            if (c == ' ') { /* F19.01 */
                ev->what = kMouseDown;
                *itemHit = kShipyardShipInfoItem;
                return 1;
            }
        }
        if (IsArrowKey(c) || c == kPageUpChar || c == kPageDownChar) {
            old = selShipyardItem;
            if (selShipListItem != -1) {
                n = 0;
                /* BUG: not kMaxShipTypes: with over 512 ships for sale the keys stop scrolling early */
                for (i = 0; i < 512; i++) {
                    if (dockedPortShipTypes[i] != -1)
                        n++;
                }
                if (c == kRightArrowChar) {
                    if (selShipListItem < kGridCells - 1) {
                        if (dockedPortShipTypes[shipyardScroll + selShipListItem
                                                + 1] != -1)
                            selShipListItem++;
                    } else if (shipyardScroll < n - kGridCells) {
                        shipyardScroll += kGridCols;
                        selShipListItem -= kGridCols - 1;
                    }
                } else if (c == kLeftArrowChar) {
                    if (selShipListItem > 0) {
                        selShipListItem--;
                    } else if (shipyardScroll > 0) {
                        shipyardScroll -= kGridCols;
                        selShipListItem += kGridCols - 1;
                    }
                } else if (c == kUpArrowChar || c == kPageUpChar) {
                    if (selShipListItem >= kGridCols)
                        selShipListItem -= kGridCols;
                    else if (shipyardScroll > 0)
                        shipyardScroll -= kGridCols;
                } else if (c == kDownArrowChar || c == kPageDownChar) {
                    if (selShipListItem < kGridCells - kGridCols) {
                        if (dockedPortShipTypes[shipyardScroll + selShipListItem
                                                + kGridCols] != -1)
                            selShipListItem += kGridCols;
                    } else if (shipyardScroll < n - kGridCells) {
                        shipyardScroll += kGridCols;
                    }
                }
                selShipyardItem = dockedPortShipTypes[shipyardScroll + selShipListItem];
                while (selShipyardItem == -1 && selShipListItem > 0) {
                    selShipListItem--;
                    selShipyardItem = dockedPortShipTypes[shipyardScroll + selShipListItem];
                }
            } else {
                if (c == kRightArrowChar || c == kDownArrowChar ||
                    c == kPageDownChar)
                    selShipListItem = 0;
                else
                    selShipListItem = kGridCells - 1;
                selShipyardItem = dockedPortShipTypes[shipyardScroll + selShipListItem];
                while (selShipyardItem == -1 && selShipListItem > 0) {
                    selShipListItem--;
                    selShipyardItem = dockedPortShipTypes[shipyardScroll + selShipListItem];
                }
            }
            if (selShipyardItem != old) {
                if (selShipyardItem != -1) {
                    if (shipBuyMode != kModeBuyShip)
                        LoadDescription(dialogDescTextPtr, selShipyardItem + kHireDescBase);
                    else
                        LoadDescription(dialogDescTextPtr, selShipyardItem + kShipDescBase);
                    RedrawDialog(shipyardDialog);
                    CalcShipCanBuy();
                    EndLoopingMovie();
                    if (selShipyardItem != -1 &&
                        shipMovieFilenames[selShipyardItem][0] != 0) {
                        GetDialogItem(shipyardDialog, kMovieItem, &itemType,
                                      &item, &box);
                        StartLoopingMovie(shipMovieFilenames[selShipyardItem],
                                          shipyardDialog, /* F33.01 */
                                          &box);
                    }
                } else {
                    canBuy = 0;
                }
            }
        }
    }
    if (ev->what == kKeyDown || ev->what == kAutoKey) {
        QuickKeyCheckHandler();
        if (QuickKeyCheck(keyPrefs.map) && mapDialog == NULL) {
            *itemHit = kShipyardMapItem;
            return 1;
        }
        if (QuickKeyCheck(keyPrefs.playerInfo) && infoDialog == NULL) {
            *itemHit = kShipyardPlayerInfoItem;
            return 1;
        }
        if (QuickKeyCheck(keyPrefs.missions) && missionInfoDialog == NULL) {
            *itemHit = kShipyardMissionInfoItem;
            return 1;
        }
        c = ev->message & charCodeMask; /* c is unused */
        c = tolower(c);
        return 0;
    }
    if (ev->what == kMouseDown) {
        where = ev->where;
        GetDialogItem(shipyardDialog, kGridItem, &itemType, &item, &gridBox);
        if (PtInRectPoint(where, &gridBox)) {
            n = CE_GridDivide(where.h - gridBox.left, ceGridCellWidth); /* F13.02 */
            row = CE_GridDivide(where.v - gridBox.top, ceGridCellHeight);
            if (n >= 0 && n <= kGridCols - 1 && row >= 0 &&
                row <= kGridCells / kGridCols - 1) {
                old = selShipListItem;
                selShipListItem = row * kGridCols + n;
                if (dockedPortShipTypes[selShipListItem + shipyardScroll] == -1) {
                    selShipyardItem = selShipListItem = -1;
                } else {
                    selShipyardItem =
                        dockedPortShipTypes[selShipListItem + shipyardScroll];
                }
                if (selShipListItem != old) {
                    InvalDialogItem(shipyardDialog, kShipyardBuyItem);
                    InvalDialogItem(shipyardDialog, kGridItem);
                    InvalDialogItem(shipyardDialog, kShipyardDescItem);
                    InvalDialogItem(shipyardDialog, kMovieItem);
                    InvalDialogItem(shipyardDialog, kShipyardPricesItem);
                    InvalDialogItem(shipyardDialog, kShipyardShipInfoItem);
                    if (selShipListItem != -1) {
                        if (shipBuyMode != kModeBuyShip)
                            LoadDescription(dialogDescTextPtr, selShipyardItem + kHireDescBase);
                        else
                            LoadDescription(dialogDescTextPtr, selShipyardItem + kShipDescBase);
                    } else {
                        strncpy(dialogDescTextPtr, "", 3);
                    }
                    CalcShipCanBuy();
                    EndLoopingMovie();
                    if (selShipyardItem != -1 &&
                        shipMovieFilenames[selShipyardItem][0] != 0) {
                        GetDialogItem(shipyardDialog, kMovieItem, &itemType,
                                      &item, &box);
                        StartLoopingMovie(shipMovieFilenames[selShipyardItem],
                                          shipyardDialog, /* F33.02 */
                                          &box);
                    }
                }
                if (selShipListItem == lastClickItem && selShipListItem != -1 &&
                    ev->when - lastClickTime <= kDoubleClickTicks) {
                    ShipyardDialogUpdate();
                    DoShipyardDescription(selShipyardItem);
                    SetDialogGWorld(shipyardDialog);
                    RedrawDialog(shipyardDialog);
                }
                lastClickItem = selShipListItem;
                lastClickTime = ev->when;
            }
        }
        ShipyardDialogUpdate();
        n = TrackShipyardButtons(where);
        if (n == 0) {
            *itemHit = kShipyardDoneItem;
            return 1;
        }
        if (n == 1) {
            *itemHit = kShipyardBuyItem;
            return 1;
        }
        if (n == 2) {
            *itemHit = kShipyardShipInfoItem;
            return 1;
        }
        if (n == 3) {
            *itemHit = kShipyardScrollUpItem;
            return 1;
        }
        if (n == 4) {
            *itemHit = kShipyardScrollDownItem;
            return 1;
        }
        *itemHit = -1;
        return 1;
    }
    if (shipBuyMode == kModeBuyShip) {
        /* a mission offer redraws the dialog, so it waits for the end of a movie */
        if ((loopingMovie != NULL ? 0 : ReadTick()) >= missionOfferTime) { /* F33.06 */
            *itemHit = kShipyardOfferItem;
            missionOfferTime = ReadTick() + Rand(kMissionOfferSpread) + kMissionOfferSpread;
            return 1;
        }
    }
    if (ev->what == kUpdateEvt) {
        ShipyardDialogUpdate();
        return 0;
    }
    return 0;
}

// FUNCTION: EVNOVA 0x004948b0
void ShipyardDialogUpdate(void)
{
    int32_t net;
    short i;
    unsigned char line1[256];
    short itemType;
    Handle item;
    Rect bounds;
    Rect box;
    unsigned char line2[256];
    short drawn;
    short loaded;
    int32_t price;
    int32_t tradeIn;

    SetGWorldContainer(&loadPort);
    RGBForeColor(blackColor);
    PaintDialogBackground(shipyardDialog, shipyardBackgroundPic);
    loaded = 0;
    GetDialogItem(shipyardDialog, kGridItem, &itemType, &item, &box);
    box.right++;
    box.bottom++;
    if (RectInRgn(&box, GetCWindowVisRgn(FrontWindow(shipyardDialog)))) {
        TextFont(smallTextFont);
        TextSize(smallTextSize);
        RGBForeColor(blackColor);
        drawn = 0;
        for (i = shipyardScroll; i < kMaxShipTypes; i++) {
            if (RectInRgn(&listScreenRect[i - shipyardScroll],
                          GetCWindowVisRgn(FrontWindow(shipyardDialog))) &&
                drawn < kGridCells && (i >= 0 &&
                dockedPortShipTypes[i] != -1)) {
                if (loaded < kMaxIconLoads) {
                    if (i - shipyardScroll >= 0 &&
                        i - shipyardScroll < kGridCells) {
                        if (!RetrieveMenuIcon(
                                shipClass[dockedPortShipTypes[i]].shipyardPictID,
                                &loadPort, &listPicScreenRect[i - shipyardScroll]))
                            loaded++;
                    } else {
                        loaded++;
                    }
                } else {
                    InvalDialogRect(shipyardDialog, &box);
                    break;
                }
                if (cheatsActive) {
                    NumToString(dockedPortShipTypes[i] + kFirstResourceID,
                                line1);
                    RGBForeColor(whiteColor);
                    MoveTo((listScreenRect[i - shipyardScroll].left
                               + listScreenRect[i - shipyardScroll].right
                               - StringWidth(line1)) / 2,
                           listScreenRect[i - shipyardScroll].top + 24);
                    DrawString(line1);
                    RGBForeColor(blackColor);
                }
                if (SplitTwoLineString(shipyardShortNames[dockedPortShipTypes[i]],
                                       line1, line2)) {
                    if (isalpha(line1[1]) || isdigit(line1[1]))
                        RGBForeColor(whiteColor);
                    else
                        RGBForeColor(&rgbLessDarkGrey);
                    CE_SetPen((listScreenRect[i - shipyardScroll].left /* F12.56 */
                                   + listScreenRect[i - shipyardScroll].right) / 2
                                  - StringWidth(line1) / 2,
                              listScreenRect[i - shipyardScroll].bottom - CE_Scale(14));
                    DrawString(line1);
                    if (isalpha(line2[1]) || isdigit(line2[1]))
                        RGBForeColor(whiteColor);
                    else
                        RGBForeColor(&rgbLessDarkGrey);
                    CE_SetPen((listScreenRect[i - shipyardScroll].left /* F12.57 */
                                   + listScreenRect[i - shipyardScroll].right) / 2
                                  - StringWidth(line2) / 2,
                              listScreenRect[i - shipyardScroll].bottom - CE_Scale(3));
                    DrawString(line2);
                    RGBForeColor(blackColor);
                } else {
                    CE_SetPen((listScreenRect[i - (int32_t)shipyardScroll].left /* F12.58 */
                                   + listScreenRect[i - (int32_t)shipyardScroll].right) / 2
                                  - StringWidth(line1) / 2,
                              listScreenRect[i - (int32_t)shipyardScroll].bottom - CE_Scale(6));
                    RGBForeColor(whiteColor);
                    DrawString(line1);
                    RGBForeColor(blackColor);
                }
                RGBForeColor(&shopGridColor[1]);
                FrameRect(&listScreenRect[i - shipyardScroll]);
                RGBForeColor(blackColor);
                drawn++;
            }
        }
        if (selShipListItem != -1) {
            RGBForeColor(&shopGridColor[0]);
            FrameRect(&listScreenRect[selShipListItem]);
            RGBForeColor(blackColor);
        }
    }
    if (selShipyardItem != -1) {
        GetDialogItem(shipyardDialog, kMovieItem, &itemType, &item, &box);
        if (RectInRgn(&box, GetCWindowVisRgn(FrontWindow(shipyardDialog)))) {
            if (loopingMovie != NULL) {
                /* a frame before the copy, or the box shows white while the movie loads */
                shipyardDialog->needsUpdate = 0; /* F33.05 */
                MoviesTask(loopingMovie, 0);
                CopyBits(GetPortBitMapForCopyBits(
                             GetDialogPort(shipyardDialog)),
                         GetGWCPixMap(&loadPort), &box, &box, srcCopy,
                         GetCWindowVisRgn(FrontWindow(shipyardDialog)));
            } else {
                if (previewPicID != (shipClass[selShipyardItem].shipyardPictID)) {
                    if (previewPic != NULL) {
                        QDReleaseResource(previewPic);
                        previewPic = NULL;
                    }
                    previewPicID = shipClass[selShipyardItem].shipyardPictID;
                    if (previewPicID >= kFirstResourceID) {
                        previewPic = GetPicture(previewPicID);
                    }
                }
                if (previewPic != NULL) {
                    RGBForeColor(blackColor);
                    DrawPicHandle(previewPic, &box);
                } else {
                    RGBForeColor(whiteColor);
                    TextFont(smallTextFont);
                    TextSize(smallTextSize);
                    GetIndString(line1, kGameStrList, kStrNoPicture);
                    DrawCenteredText(line1, box.left, box.right, (box.bottom + box.top) / 2 - 6);
                    GetIndString(line1, kGameStrList, kStrAvailable);
                    DrawCenteredText(line1, box.left, box.right, (box.bottom + box.top) / 2 + 6);
                    RGBForeColor(blackColor);
                }
            }
        }
        GetDialogItem(shipyardDialog, kShipyardPricesItem, &itemType, &item, &box);
        if (RectInRgn(&box, GetCWindowVisRgn(FrontWindow(shipyardDialog)))) {
            TextFont(smallTextFont);
            TextSize(smallTextSize);
            if (shipBuyMode == kModeBuyShip && selShipyardItem != shipData->type) {
                RGBForeColor(whiteColor);
                MoveTo(box.left, box.top + 12);
                DrawIndString(kGameStrList, kStrShipPrice);
                MoveTo(box.left + 70, box.top + 12);
                price = ApplyPriceAndTechnologyFlux(
                    shipClass[selShipyardItem].cost, priceFluxMult[kShipPrices],
                    shipClass[selShipyardItem].techLevel,
                    stellarData[shipData->targetStellar].techLevel);
                DrawCommaNumber(price);
                DrawString("\p ");
                DrawIndString(kGameStrList, kStrCr);
                MoveTo(box.left, box.top + 24);
                DrawIndString(kGameStrList, kStrTradeIn);
                MoveTo(box.left + 70, box.top + 24);
                tradeIn = ApplyPriceAndTechnologyFlux(
                    PlayerShipTradeInPrice(), priceFluxMult[kOutfitPrices],
                    shipClass[shipData->type].techLevel,
                    stellarData[shipData->targetStellar].techLevel);
                tradeIn = ApplyPriceAndTechnologyFlux(
                    tradeIn, priceFluxMult[kShipPrices],
                    shipClass[shipData->type].techLevel,
                    stellarData[shipData->targetStellar].techLevel);
                DrawCommaNumber(tradeIn);
                DrawString("\p ");
                DrawIndString(kGameStrList, kStrCr);
                net = price - tradeIn;
                if (net < 0)
                    net = 0;
                MoveTo(box.left, box.top + 48);
                DrawIndString(kGameStrList, kStrFinalPrice);
                MoveTo(box.left + 70, box.top + 48);
                DrawCommaNumber(net);
                DrawString("\p ");
                DrawIndString(kGameStrList, kStrCr);
                MoveTo(box.left, box.top + 72);
                DrawIndString(kGameStrList, kStrYouHave);
                MoveTo(box.left + 70, box.top + 72);
                DrawCommaNumber(shipData->credits);
                DrawString("\p ");
                DrawIndString(kGameStrList, kStrCr);
                RGBForeColor(blackColor);
            } else if (shipBuyMode != kModeBuyShip) {
                RGBForeColor(whiteColor);
                MoveTo(box.left, box.top + 12);
                DrawIndString(kGameStrList, kStrHiringPrice);
                MoveTo(box.left + 70, box.top + 12);
                price = ApplyPriceAndTechnologyFlux(
                    shipClass[selShipyardItem].cost, priceFluxMult[kShipPrices],
                    shipClass[selShipyardItem].techLevel,
                    stellarData[shipData->targetStellar].techLevel);
                DrawCommaNumber(0.1 * price);
                DrawString("\p ");
                DrawIndString(kGameStrList, kStrCr);
                MoveTo(box.left, box.top + 36);
                DrawIndString(kGameStrList, kStrYouHave);
                MoveTo(box.left + 70, box.top + 36);
                DrawCommaNumber(shipData->credits);
                DrawString("\p ");
                DrawIndString(kGameStrList, kStrCr);
                RGBForeColor(blackColor);
            }
        }
    }
    GetDialogItem(shipyardDialog, kShipyardDescItem, &itemType, &item, &box);
    if (RectInRgn(&box, GetCWindowVisRgn(FrontWindow(shipyardDialog)))) {
        TextFont(smallTextFont);
        TextSize(smallTextSize);
        TETextBox(dialogDescTextPtr, strlen(dialogDescTextPtr), &box, 0);
        InvertRect(&box);
    }
    DrawShipyardButtons(-1);
    SWSetPortToWindow(gSpriteWorld);
    SetDialogGWorld(shipyardDialog);
    CopyLoadPortToDialog(shipyardDialog, GetCWindowVisRgn(FrontWindow(shipyardDialog)));
}

#define kShipDescDlogID      1019   /* with room for a picture */
#define kPlainShipDescDlogID 1005
#define kShipDescPictID      8507
#define kPlainShipDescPictID 8506

#define kShipDescDoneItem        1
#define kShipDescPlayerInfoItem  2
#define kShipDescNameItem        3
#define kShipDescMapItem         4
#define kShipDescStatsItem       5
#define kShipDescMissionInfoItem 6
#define kShipDescPictItem        7
#define kShipDescWeaponsItem     8

#define kDoneButtonStr 5            /* of STR# 150 */

// FUNCTION: EVNOVA 0x004956a0
void DoShipyardDescription(short ship)
{
    Boolean done;
    short itemHit;
    short savedStellar;
    short savedTargetKind;
    short i;
    short shown;

    done = 0;
    shipDescDialog = NULL;
    bigShipPic = NULL;
    if (descResourcePictId >= kFirstResourceID)
        bigShipPic = GetPicture(descResourcePictId);
    if (bigShipPic != NULL)
        shipDescDialog = GetNewDialog(kShipDescDlogID, ShipDescDialogUpdate, ShipDescFilter);
    else
        shipDescDialog = GetNewDialog(kPlainShipDescDlogID, ShipDescDialogUpdate, ShipDescFilter);
    if (shipDescDialog == NULL)
        return;
    if (descResourcePictId >= kFirstResourceID)
        shipDescBackgroundPic = GetPicture(kShipDescPictID);
    else
        shipDescBackgroundPic = GetPicture(kPlainShipDescPictID);
    CenterWindow(FrontWindow(shipDescDialog), FrontWindow(portDialog));
    ShowWindowNoFlash(FrontWindow(shipDescDialog));
    SetDialogGWorld(shipDescDialog);
    FlushEvents(everyEvent - diskMask, 0);
    RGBForeColor(blackColor);
    RedrawDialog(shipDescDialog);
    ShipDescDialogUpdate();
    SelectWindow(FrontWindow(shipDescDialog));
    BringToFront(FrontWindow(shipDescDialog));
    do {
        if (gQuit)
            done = 1;
        MyModalDialog(shipDescDialog, ShipDescFilter, &itemHit, 0);
        if (itemHit == kShipDescDoneItem)
            done = 1;
        if (itemHit == kShipDescMapItem) {
            savedStellar = shipData->targetStellar;
            savedTargetKind = shipData->navTargetKind;
            hypergateMapMode = 0;
            DoSystemMap();
            shipData->targetStellar = savedStellar;
            shipData->navTargetKind = savedTargetKind;
            SetDialogGWorld(portDialog);
            RedrawDialog(shipDescDialog); /* BUG: portDialog is meant */
            PortDialogUpdate();
            SetDialogGWorld(shipDescDialog);
            RedrawDialog(shipDescDialog);
        }
        if (itemHit == kShipDescPlayerInfoItem) {
            DoPlayerInfoDialog();
            SetDialogGWorld(portDialog);
            RedrawDialog(portDialog);
            PortDialogUpdate();
            SetDialogGWorld(shipDescDialog);
            RedrawDialog(shipDescDialog);
        }
        if (itemHit == kShipDescMissionInfoItem) {
            CountListedMissions(shown, i);
            if (shown > 0) {
                DoMissionInfoDialog();
                SetDialogGWorld(portDialog);
                RedrawDialog(portDialog);
                PortDialogUpdate();
                SetDialogGWorld(shipDescDialog);
                RedrawDialog(shipDescDialog);
            }
        }
    } while (!done);
    DisposeDialogNoFlash(shipDescDialog);
    shipDescDialog = NULL;
    if (shipDescBackgroundPic != NULL) {
        QDReleaseResource(shipDescBackgroundPic);
        shipDescBackgroundPic = NULL;
    }
    if (bigShipPic != NULL)
        QDReleaseResource(bigShipPic);
    bigShipPic = NULL;
}

// FUNCTION: EVNOVA 0x004959d0
Boolean ShipDescFilter(int32_t unused, EventRecord *ev, short *itemHit)
{
    short itemType;
    Handle item;
    Point where;
    unsigned char label[256];
    Rect box;
    short lastHit;
    short hit;
    int key;

    if (ev->what == kKeyDown) {
        QuickKeyCheckHandler();
        if (QuickKeyCheck(keyPrefs.map) && mapDialog == NULL) {
            *itemHit = kShipDescMapItem;
            return 1;
        }
        if (QuickKeyCheck(keyPrefs.playerInfo) && infoDialog == NULL) {
            *itemHit = kShipDescPlayerInfoItem;
            return 1;
        }
        if (QuickKeyCheck(keyPrefs.missions) && missionInfoDialog == NULL) {
            *itemHit = kShipDescMissionInfoItem;
            return 1;
        }
        key = ev->message & charCodeMask;
        key = tolower(key);
        if (IsDoneKey(key) || key == ' ') { /* F19.02 */
            ev->what = kMouseDown;
            *itemHit = kShipDescDoneItem;
            return 1;
        }
    }
    if (ev->what == kUpdateEvt) {
        DrawDialog(shipDescDialog);
        ShipDescDialogUpdate();
        return 0;
    }
    if (ev->what == kMouseDown) {
        where = ev->where;
        GetDialogItem(shipDescDialog, kShipDescDoneItem, &itemType, &item, &box);
        if (PtInRectPoint(where, &box)) {
            GetIndString(label, kButtonStrList, kDoneButtonStr);
            DrawButton(GetDialogPort(shipDescDialog), &box, label, 0, 1, 0);
            UpdateDialogWindow(0);
            lastHit = 1;
            while (StillDown()) {
                BusyIdle();
                GetMouse(&where);
                if (PtInRectPoint(where, &box))
                    hit = 1;
                else
                    hit = -1;
                if (hit != lastHit) {
                    if (hit == 1)
                        DrawButton(GetDialogPort(shipDescDialog), &box, label, 0, 1, 0);
                    else
                        DrawButton(GetDialogPort(shipDescDialog), &box, label, 0, 0, 0);
                    UpdateDialogWindow(0);
                }
                lastHit = hit;
            }
            if (lastHit == 1) {
                *itemHit = kShipDescDoneItem;
                return 1;
            }
            *itemHit = -1;
            return 1;
        }
    }
    return 0;
}

#define DrawShipDescLabel(h, y, drawLabel) \
    { \
        RGBForeColor(&rgbMedGrey); \
        MoveTo(h, box.top + y); \
        drawLabel; \
        RGBForeColor(whiteColor); \
        MoveTo(h + 45, box.top + y); \
    }

// FUNCTION: EVNOVA 0x00495c80
void ShipDescDialogUpdate(void)
{
    short numWeapTypes;
    short drawn;
    short sel;
    Rect bounds;
    short itemType;
    Rect box;
    Handle item;
    Boolean hasPict;
    char line[1024];
    unsigned char buf[256];
    Rect weaponsBox;
    short i;
    short j;
    int32_t freeMass;
    int32_t mass;

    SetGWorldContainer(&loadPort);
    RGBForeColor(blackColor);
    PaintDialogBackground(shipDescDialog, shipDescBackgroundPic);
    if (descResourcePictId >= kFirstResourceID)
        hasPict = 1;
    else
        hasPict = 0;
    RGBForeColor(blackColor);
    GetDialogItem(shipDescDialog, kShipDescNameItem, &itemType, &item, &box);
    if (RectInRgn(&box, GetCWindowVisRgn(FrontWindow(shipDescDialog)))) {
        TextFont(timesFont);
        TextSize(18);
        MoveTo(box.left, box.top + 18);
        RGBForeColor(whiteColor);
        if (hasPict) /* F12.59 */
            DrawCenteredText(shipyardLongNames[selShipyardItem], box.left,
                             box.right, box.top + CE_Scale(18));
        else
            DrawCenteredText(shipClass[selShipyardItem].name, box.left,
                             box.right, box.top + CE_Scale(18));
        RGBForeColor(blackColor);
    }
    GetDialogItem(shipDescDialog, kShipDescStatsItem, &itemType, &item, &box);
    if (RectInRgn(&box, GetCWindowVisRgn(FrontWindow(shipDescDialog)))) {
        sel = selShipyardItem;
        RGBForeColor(blackColor);
        PaintRect(&box);
        RGBForeColor(whiteColor);
        TextFont(smallTextFont);
        TextSize(smallTextSize);

        DrawShipDescLabel(box.left, 12, DrawIndString(kGameStrList, kStrSpeed));
        NumToString(CE_RoundD(shipClass[sel].maxSpeed * 100.0), buf); /* F29.01 */
        DrawString(buf);

        DrawShipDescLabel(box.left, 24, DrawIndString(kGameStrList, kStrAccel));
        if (shipClass[sel].accel > 0.073)
            DrawIndString(kGameStrList, kStrExcellent);
        else if (shipClass[sel].accel > 0.055)
            DrawIndString(kGameStrList, kStrVeryGood);
        else if (shipClass[sel].accel > 0.038)
            DrawIndString(kGameStrList, kStrGood);
        else if (shipClass[sel].accel > 0.025)
            DrawIndString(kGameStrList, kStrAverage);
        else if (shipClass[sel].accel > 0.013)
            DrawIndString(kGameStrList, kStrPoor);
        else if (shipClass[sel].accel > 0.0)
            DrawIndString(kGameStrList, kStrTerrible);
        else
            DrawIndString(kGameStrList, kStrNA);

        DrawShipDescLabel(box.left, 36, DrawIndString(kGameStrList, kStrTurn));
        if (shipClass[sel].turnRate <= 0.0f)
            DrawIndString(kGameStrList, kStrNA);
        else if (shipClass[sel].turnRate <= 1.0f)
            DrawIndString(kGameStrList, kStrTerrible);
        else if (shipClass[sel].turnRate <= 2.0f)
            DrawIndString(kGameStrList, kStrPoor);
        else if (shipClass[sel].turnRate <= 3.0f)
            DrawIndString(kGameStrList, kStrAverage);
        else if (shipClass[sel].turnRate <= 4.0f)
            DrawIndString(kGameStrList, kStrGood);
        else if (shipClass[sel].turnRate <= 5.0f)
            DrawIndString(kGameStrList, kStrVeryGood);
        else
            DrawIndString(kGameStrList, kStrExcellent);

        DrawShipDescLabel(box.left, 48, DrawString(shieldString[kShieldsLabel]));
        if (shipClass[sel].shield > 0)
            DrawCommaNumber(shipClass[sel].shield);
        else
            DrawIndString(kGameStrList, kStrNone);

        DrawShipDescLabel(box.left, 60, DrawString(armorString[kArmorLabel]));
        if (shipClass[sel].armor > 0)
            DrawCommaNumber(shipClass[sel].armor);
        else
            DrawIndString(kGameStrList, kStrNone);

        DrawShipDescLabel(box.left, 72, DrawIndString(kGameStrList, kStrGuns));
        if (shipClass[sel].maxGuns > 0) {
            NumToString(shipClass[sel].maxGuns, buf);
            DrawIndString(kGameStrList, kStrMaximumOf);
            DrawString("\p ");
            DrawString(buf);
        } else
            DrawIndString(kGameStrList, kStrNone);

        DrawShipDescLabel(box.left, 84, DrawIndString(kGameStrList, kStrTurrets));
        if (shipClass[sel].maxTurrets > 0) {
            NumToString(shipClass[sel].maxTurrets, buf);
            DrawIndString(kGameStrList, kStrMaximumOf);
            DrawString("\p ");
            DrawString(buf);
        } else
            DrawIndString(kGameStrList, kStrNone);

        freeMass = shipClass[sel].freeMass;
        for (i = 0; i < kMaxWeapTypes; i++) {
            if (shipClass[sel].weapCount[i] > 0) {
                for (j = 0; j < kMaxOutfits; j++) {
                    if (outfitSystem[j].modType[0] == kOutfModWeapon
                        && i == outfitSystem[j].modVal[0]
                        && outfitSystem[j].techLevel < kOutfTechAbsent) {
                        mass = AdjustedItemMass(&outfitSystem[j], &shipClass[sel]);
                        mass *= shipClass[sel].weapCount[i];
                        if (mass > freeMass)
                            freeMass = 0;
                        else
                            freeMass -= mass;
                        break;
                    }
                }
            }
            if (shipClass[sel].weapAmmo[i] > 0) {
                for (j = 0; j < kMaxOutfits; j++) {
                    if (outfitSystem[j].modType[0] == kOutfModAmmo /* F29.06 */
                        && (weaponStats[i].guidance == kGuidanceBay ? i : weaponStats[i].ammoType)
                               == outfitSystem[j].modVal[0]
                        && outfitSystem[j].techLevel < kOutfTechAbsent) {
                        mass = AdjustedItemMass(&outfitSystem[j], &shipClass[sel]);
                        mass *= shipClass[sel].weapAmmo[i];
                        if (mass > freeMass)
                            freeMass = 0;
                        else
                            freeMass -= mass;
                        break;
                    }
                }
            }
        }
        for (i = 0; i < kDefaultOutfitSlots; i++) {
            if (shipClass[sel].defOutfID[i] != -1
                && shipClass[sel].defOutfCount[i] > 0
                && outfitSystem[shipClass[sel].defOutfID[i]].techLevel < kOutfTechAbsent) {
                mass = AdjustedItemMass(&outfitSystem[shipClass[sel].defOutfID[i]],
                                        &shipClass[sel]);
                mass *= shipClass[sel].defOutfCount[i];
                if (mass > freeMass)
                    freeMass = 0;
                else
                    freeMass -= mass;
            }
        }

        MoveTo(box.left + 130, box.top + 12);
        RGBForeColor(&rgbMedGrey);
        DrawIndString(kGameStrList, kStrSpace);
        RGBForeColor(whiteColor);
        MoveTo(box.left + 175, box.top + 12);
        NumToString(freeMass, buf);
        DrawString(buf);
        DrawString("\p ");
        if (freeMass == 1)
            DrawString(tonString);
        else
            DrawString(tonsString);

        DrawShipDescLabel(box.left + 130, 24, DrawIndString(kGameStrList, kStrCargoColon));
        NumToString(shipClass[sel].cargo, buf);
        DrawString(buf);
        DrawString("\p ");
        if (shipClass[sel].cargo == 1)
            DrawString(tonString);
        else
            DrawString(tonsString);

        DrawShipDescLabel(box.left + 130, 36, DrawString(fuelString[kFuelEnergyLabel]));
        if (shipClass[sel].fuel == 0)
            DrawIndString(kGameStrList, kStrNone);
        else {
            numWeapTypes = shipClass[sel].fuel / kJumpFuel;
            NumToString(numWeapTypes, buf);
            DrawString(buf);
            DrawString("\p ");
            if (numWeapTypes == 1)
                DrawIndString(kGameStrList, kStrJump);
            else
                DrawIndString(kGameStrList, kStrJumps);
        }

        numWeapTypes = 0;
        for (i = 0; i < kMaxWeapTypes; i++) {
            if (shipClass[sel].weapCount[i] > 0)
                numWeapTypes++;
        }
        if (numWeapTypes == 0) {
            RGBForeColor(whiteColor);
            if (hasPict) {
                GetDialogItem(shipDescDialog, kShipDescWeaponsItem, &itemType, &item, &weaponsBox);
                MoveTo(weaponsBox.left, weaponsBox.top + 12);
            } else {
                MoveTo(box.left, box.top + 108);
            }
            DrawIndString(kGameStrList, kStrNoStandardWeapons);
        } else {
            RGBForeColor(whiteColor);
            drawn = 0;
            if (hasPict) {
                strcpy(line, "");
                GetDialogItem(shipDescDialog, kShipDescWeaponsItem, &itemType, &item, &weaponsBox);
                MoveTo(weaponsBox.left, weaponsBox.top + 12);
                weaponsBox.top += 16;
            } else {
                MoveTo(box.left, box.top + 108);
            }
            DrawIndString(kGameStrList, kStrStandardWeapons);
            for (i = 0; i < kMaxWeapTypes; i++) {
                if (shipClass[sel].weapCount[i] > 0) {
                    if (!hasPict)
                        MoveTo(box.left + 8, box.top + 120 + drawn * 12);
                    if (weaponStats[i].guidance != kGuidanceBay) {
                        NumToString(shipClass[sel].weapCount[i], buf);
                        if (hasPict) {
                            PtoCstr(buf);
                            strcat(line, (char *)buf);
                            strcat(line, " ");
                        } else {
                            DrawString(buf);
                            DrawString("\p ");
                        }
                        for (j = 0; j < kMaxOutfits; j++) {
                            if (outfitSystem[j].modType[0] == kOutfModWeapon
                                && i == outfitSystem[j].modVal[0]) {
                                if (hasPict) {
                                    pstrcpy(buf, outfitSystem[j].name);
                                    PtoCstr(buf);
                                    strcat(line, (char *)buf);
                                } else {
                                    DrawString(outfitSystem[j].name);
                                }
                                break;
                            }
                        }
                        if (shipClass[sel].weapCount[i] > 1) {
                            if (hasPict)
                                strcat(line, "s");
                            else
                                DrawString("\ps");
                        }
                        if (shipClass[sel].weapAmmo[i] > 0) {
                            NumToString(shipClass[sel].weapAmmo[i], buf);
                            if (hasPict) {
                                strcat(line, " + ");
                                PtoCstr(buf);
                                strcat(line, (char *)buf);
                                strcat(line, " ");
                                StrcatIndCString(line, kGameStrList, kStrAmmo);
                            } else {
                                DrawString("\p + ");
                                DrawString(buf);
                                DrawString("\p ");
                                DrawIndString(kGameStrList, kStrAmmo);
                            }
                        }
                    } else {
                        NumToString(shipClass[sel].weapAmmo[i], buf);
                        if (hasPict) {
                            PtoCstr(buf);
                            strcat(line, (char *)buf);
                            strcat(line, " ");
                        } else {
                            DrawString(buf);
                            DrawString("\p ");
                        }
                        for (j = 0; j < kMaxOutfits; j++) {
                            if (outfitSystem[j].modType[0] == kOutfModAmmo
                                && i == outfitSystem[j].modVal[0]) {
                                if (hasPict) {
                                    pstrcpy(buf, outfitSystem[j].name);
                                    PtoCstr(buf);
                                    strcat(line, (char *)buf);
                                } else {
                                    DrawString(outfitSystem[j].name);
                                }
                                break;
                            }
                        }
                        if (shipClass[sel].weapAmmo[i] > 1) {
                            if (hasPict)
                                strcat(line, "s");
                            else
                                DrawString("\ps");
                        }
                    }
                    if (hasPict && numWeapTypes > 1
                        && drawn < numWeapTypes - 1)
                        strcat(line, ", ");
                    drawn++;
                }
            }
            if (hasPict) {
                RGBForeColor(blackColor);
                TETextBox(line, strlen(line), &weaponsBox, 0);
                InvertRect(&weaponsBox);
            }
        }

        DrawShipDescLabel(box.left + 130, 48, DrawIndString(kGameStrList, kStrLength));
        NumToString(shipClass[sel].shipLength, buf);
        DrawString(buf);
        DrawString("\p ");
        DrawIndString(kGameStrList, kStrMeters);

        DrawShipDescLabel(box.left + 130, 60, DrawIndString(kGameStrList, kStrMass));
        NumToString(shipClass[sel].mass, buf);
        DrawString(buf);
        DrawString("\p ");
        if (shipClass[sel].mass == 1)
            DrawString(tonString);
        else
            DrawString(tonsString);

        if (shipClass[sel].crew > 0) {
            DrawShipDescLabel(box.left + 130, 72, DrawIndString(kGameStrList, kStrCrew));
            NumToString(shipClass[sel].crew, buf);
            DrawString(buf);
        }
    }
    GetDialogItem(shipDescDialog, kShipDescDoneItem, &itemType, &item, &box);
    if (RectInRgn(&box, GetCWindowVisRgn(FrontWindow(shipDescDialog)))) {
        GetIndString(buf, kButtonStrList, kDoneButtonStr);
        DrawButton(GetDialogPort(shipDescDialog), &box, buf, 0, 0, 0);
    }
    if (bigShipPic != NULL) {
        GetDialogItem(shipDescDialog, kShipDescPictItem, &itemType, &item, &box);
        if (RectInRgn(&box, GetCWindowVisRgn(FrontWindow(shipDescDialog))))
            DrawPicHandle(bigShipPic, &box);
    }
    SWSetPortToWindow(gSpriteWorld);
    SetDialogGWorld(shipDescDialog);
    RGBForeColor(blackColor);
    CopyLoadPortToDialog(shipDescDialog, NULL);
}

/* draws those that are open */
// FUNCTION: EVNOVA 0x00497430
void UpdateAllPortDialogs(void)
{
    if (portDialog != NULL) {
        SetDialogGWorld(portDialog);
        PortDialogUpdate();
    }
    if (shipyardDialog != NULL) {
        SetDialogGWorld(shipyardDialog);
        ShipyardDialogUpdate();
    }
    if (outfitDialog != NULL) {
        SetDialogGWorld(outfitDialog);
        OutfitDialogUpdate();
    }
    if (missionDialog != NULL) {
        SetDialogGWorld(missionDialog);
        if (missionsOutside != 0)
            SingleMissionDialogUpdate();
        else if (portDialog != NULL)
            MissionDialogUpdate();
    }
    if (portDialog != NULL || shipyardDialog != NULL || outfitDialog != NULL
            || missionDialog != NULL)
        UpdateDialogWindow(1);
}

/* handles the events that wait; tickCount above 0: at most so many */
// FUNCTION: EVNOVA 0x00497500
void IterateInGameEventLoop(short tickCount)
{
    Boolean exitLoop;
    Boolean depthMismatch;
    short i;
    Str255 str;

    exitLoop = 0;
    i = 0;
    do {
        HandleIntroMusic(0);
        ResetLastTick();
        WaitTicks((gameLoaded && inBackground) ? kBackgroundSleep : 0);
        i++;
        if (gNeedUpdateFlag) {
            depthMismatch = 0;
            if (PixelSizeOf(VideoColorDepth) != gSpriteWorld->pixelDepth)
                depthMismatch = 1;
            if (!depthMismatch) {
                SWSetPortToWindow(gSpriteWorld);
                if (!creatingPilotFile) {
                    if (gameInProgress && gameLoaded) {
                        if (onPlanet || inBackground) {
                            RedrawStatus(1);
                            RefreshSAT();
                            RedrawComm(1);
                        }
                    } else {
                        CopyBits(GetGWCPixMap(&loadPort),
                                 GetPortBitMapForCopyBits(GetCWindowGrafPort(gWind)),
                                 GetCWindowPortRect(gWind), GetCWindowPortRect(gWind),
                                 srcCopy, NULL);
                    }
                }
                SWSetPortToWindow(gSpriteWorld);
                gNeedUpdateFlag = 0;
            }
        } else if (gRequestQuit) {
            gRequestQuit = 0;
            if (!screenFaded) {
                ShowTheCursor();
                GetIndString(str, kRuntimeErrorStrList, kQuitQuestion);
                if (EVYesNoDialog(str))
                    gQuit = 1;
            }
        } else {
            exitLoop = 1;
        }
        if (tickCount > 0 && i >= tickCount)
            exitLoop = 1;
    } while (!exitLoop);
}

#define kNoteAlertDlogID 3000
#define kTextInputDlogID 3001
#define kYesNoDlogID     3002

/* the items of the three alerts */
#define kAlertOKItem     1
#define kAlertTextItem   3
#define kAlertNoItem     5
#define kInputTextItem   5
#define kInputCancelItem 6

/* a text and an OK button */
// FUNCTION: EVNOVA 0x004976b0
void EVNoteAlert(const unsigned char *text)
{
    Boolean done;
    Rect box;
    short itemHit;
    short itemType;
    Handle item;

    done = 0;
    alertDialog = NULL;
    alertDialog = GetNewDialog(kNoteAlertDlogID, NULL, NULL);
    if (alertDialog == NULL)
        return;
    SetDialogGWorld(alertDialog);
    SetDialogDefaultItem(alertDialog, kAlertOKItem);
    ShowMacWindow(FrontWindow(alertDialog));
    SetDialogGWorld(alertDialog);
    SelectWindow(FrontWindow(alertDialog));
    SetDialogGWorld(alertDialog);
    DrawDialog(alertDialog);
    FrameDefaultButton(alertDialog, kAlertOKItem);
    GetDialogItem(alertDialog, kAlertTextItem, &itemType, &item, &box);
    SetDialogItemText(item, text);
    FlushEvents(everyEvent - diskMask, 0);
    ShowTheCursor();
    do {
        ModalDialog(NULL, &itemHit);
        if (itemHit == kAlertOKItem)
            done = 1;
    } while (!done);
    DisposeDialog(alertDialog);
    alertDialog = NULL;
}

// FUNCTION: EVNOVA 0x004977d0
Boolean EVYesNoDialog(unsigned char *text)
{
    Boolean done;
    Boolean result;
    Rect box;
    short itemHit;
    short itemType;
    Handle item;

    done = 0;
    alertDialog = NULL;
    alertDialog = GetNewDialog(kYesNoDlogID, NULL, NULL);
    if (alertDialog == NULL)
        return 0;
    SetDialogDefaultItem(alertDialog, kAlertOKItem);
    ShowMacWindow(FrontWindow(alertDialog));
    SelectWindow(FrontWindow(alertDialog));
    SetDialogGWorld(alertDialog);
    FrameDefaultButton(alertDialog, kAlertOKItem);
    GetDialogItem(alertDialog, kAlertTextItem, &itemType, &item, &box);
    SetDialogItemText(item, text);
    FlushEvents(everyEvent - diskMask, 0);
    ShowTheCursor();
    do {
        ModalDialog(NULL, &itemHit);
        if (itemHit == kAlertOKItem) {
            result = 1;
            done = 1;
        }
        if (itemHit == kAlertNoItem) {
            result = 0;
            done = 1;
        }
    } while (!done);
    SWSetPortToWindow(gSpriteWorld);
    DisposeDialog(alertDialog);
    alertDialog = NULL;
    SWSetPortToWindow(gSpriteWorld);
    return result;
}

// FUNCTION: EVNOVA 0x00497900
Boolean EVTextInputDialog(unsigned char *prompt, unsigned char *initial, short maxLen)
{
    Boolean result;
    Boolean done;
    Str255 text;
    short itemHit;
    Rect box;
    Handle item;
    short itemType;

    done = 0;
    alertDialog = NULL;
    alertDialog = GetNewDialog(kTextInputDlogID, NULL, NULL);
    if (alertDialog == NULL)
        return 0;
    SetDialogDefaultItem(alertDialog, kAlertOKItem);
    ShowMacWindow(FrontWindow(alertDialog));
    SelectWindow(FrontWindow(alertDialog));
    SetDialogGWorld(alertDialog);
    FrameDefaultButton(alertDialog, kAlertOKItem);
    GetDialogItem(alertDialog, kAlertTextItem, &itemType, &item, &box);
    SetDialogItemText(item, prompt);
    GetDialogItem(alertDialog, kInputTextItem, &itemType, &item, &box);
    SetDialogItemText(item, initial);
    SelectDialogItemText(alertDialog, kInputTextItem, 0, 254);
    FlushEvents(everyEvent - diskMask, 0);
    ShowTheCursor();
    do {
        ModalDialog(NULL, &itemHit);
        if (itemHit == kAlertOKItem) {
            GetDialogItem(alertDialog, kInputTextItem, &itemType, &item, &box);
            GetDialogItemText(item, text);
            if (text[0] <= maxLen) {
                result = 1;
                done = 1;
            } else {
                SysBeep(0);
                SelectDialogItemText(alertDialog, kInputTextItem, 0, maxLen - 1);
            }
        }
        if (itemHit == kInputCancelItem) {
            result = 0;
            done = 1;
        }
    } while (!done);
    GetDialogItem(alertDialog, kInputTextItem, &itemType, &item, &box);
    GetDialogItemText(item, textInputString);
    SWSetPortToWindow(gSpriteWorld);
    DisposeDialog(alertDialog);
    alertDialog = NULL;
    SWSetPortToWindow(gSpriteWorld);
    return result;
}

/* true when everything was loaded already */
// FUNCTION: EVNOVA 0x00497b70
Boolean RetrieveMenuIcon(short picID, GWorldContainer *dest, Rect *destRect)
{
    short i;
    short slot;
    uint32_t oldest;
    PicHandle pic;
    CGrafPtr savedPort;
    Boolean noPicture;

    noPicture = false;
    slot = -1;
    for (i = 0; i < kPictCacheSlots; i++) {
        if (iconCache[i].picID == -1)
            slot = i;
        if (iconCache[i].picID == picID) {
            CopyBits(GetGWCPixMap(&iconsPort), GetGWCPixMap(dest),
                     &listPicOffRect[i], destRect, srcCopy, NULL);
            iconCache[i].stamp = ReadTick();
            noPicture = true;
            return true;
        }
    }
    if (slot == -1) {
        oldest = iconCache[0].stamp;
        for (i = 0; i < kPictCacheSlots; i++) {
            if (iconCache[i].stamp < oldest) {
                oldest = iconCache[i].stamp;
                slot = i;
            }
        }
    }
    if (slot < 0 || slot >= kPictCacheSlots)
        slot = 0;
    GetPort((GrafPtr *)&savedPort);
    SetPort((GrafPtr)iconsPort.world);
    RGBForeColor(blackColor);
    pic = GetPicture(picID);
    if (pic != NULL) {
        DrawPicHandle(pic, &listPicOffRect[slot]);
        QDReleaseResource(pic);
        iconCache[slot].picID = picID;
        iconCache[slot].stamp = ReadTick();
        noPicture = false;
    } else {
        PaintRect(&listPicOffRect[slot]);
        noPicture = true;
    }
    SetPort((GrafPtr)savedPort);
    CopyBits(GetGWCPixMap(&iconsPort), GetGWCPixMap(dest),
             &listPicOffRect[slot], destRect, srcCopy, NULL);
    return noPicture;
}

/* the game comes to the front */
// FUNCTION: EVNOVA 0x00497cf0
void SwitchedIn(EventRecord *ev)
{
    inBackground = 0;
    lastFPSUpdateTime = 0;
    fpsCounter = 0;
    gSpeedMult = 1.0;
    OSCursorReset();
    cursorHidden = 0;
    ShowTheCursor();
    if (introMusicMovie != NULL)
        StartMovie(introMusicMovie);
}

/* another program comes to the front */
// FUNCTION: EVNOVA 0x00497d50
void SwitchedOut(EventRecord *ev)
{
    inBackground = 1;
    if (introMusicMovie != NULL)
        StopMovie(introMusicMovie);
    if (warpUpSnd[0] != NULL && ST_IsSoundPlaying(warpUpSnd[0]) != 0)
        ST_HaltSound(warpUpSnd[0]);
    if (warpUpSnd[1] != NULL && ST_IsSoundPlaying(warpUpSnd[1]) != 0)
        ST_HaltSound(warpUpSnd[1]);
    OSCursorReset();
    cursorHidden = 0;
    ShowTheCursor();
    SWSetPortToWindow(gSpriteWorld);
    RGBForeColor(blackColor);
    BackColor(whiteColor);
}

// FUNCTION: EVNOVA 0x00497df0
void RefreshWindowBuffer(void)
{
    SWSetPortToWorkArea(gSpriteWorld);
    if (gameLoaded && gameInProgress)
        SetSystemBackgroundColor();
    else
        RGBForeColor(blackColor);
    PaintRect(&gSpriteWorld->workFrameP->frameRect);
    RGBForeColor(blackColor);
    SWSetPortToWindow(gSpriteWorld);
    CopyBits(GetPortBitMapForCopyBits(
                 gSpriteWorld->workFrameP->framePort),
             GetPortBitMapForCopyBits(GetCWindowGrafPort(gWind)),
             &gSpriteWorld->workFrameP->frameRect,
             &gSpriteWorld->windowFrameP->frameRect,
             srcCopy, NULL);
    ScreenEndScene();
}

Boolean CapturedAssignmentFilter(int32_t unused, EventRecord *ev, short *itemHit);

#define kCaptureDlogID 1018
#define kCapturePictID 8516
#define kCaptureStrIdx 118

#define kCaptureOwnItem    1
#define kCaptureEscortItem 2
#define kCaptureTextItem   3

/* true: the player takes the ship for his own, false: as an escort */
// FUNCTION: EVNOVA 0x00497eb0
Boolean DoCapturedShipAssignmentDialog(void)
{
    Boolean done;
    Boolean result;
    short itemHit;

    done = 0;
    captureDialog = NULL;
    captureDialog = GetNewDialog(kCaptureDlogID, CapturedAssignmentDialogUpdate,
                                 CapturedAssignmentFilter);
    if (captureDialog == NULL)
        return 0;
    captureBackgroundPic = GetPicture(kCapturePictID);
    CenterWindow(FrontWindow(captureDialog), gWind);
    ShowWindowNoFlash(FrontWindow(captureDialog));
    SetDialogGWorld(captureDialog);
    CapturedAssignmentDialogUpdate();
    SelectWindow(FrontWindow(captureDialog));
    BringToFront(FrontWindow(captureDialog));
    FlushEvents(everyEvent - diskMask, 0);
    do {
        if (gQuit)
            done = 1;
        MyModalDialog(captureDialog, CapturedAssignmentFilter, &itemHit, 0);
        if (itemHit == kCaptureOwnItem) {
            PlaySound(beepSnd[kBeepAttention], 1, gSoundVolume, gSoundVolume);
            result = 1;
            done = 1;
        }
        if (itemHit == kCaptureEscortItem) {
            PlaySound(beepSnd[kBeepAttention], 1, gSoundVolume, gSoundVolume);
            result = 0;
            done = 1;
        }
    } while (!done);
    SWSetPortToWindow(gSpriteWorld);
    DisposeDialogNoFlash(captureDialog);
    captureDialog = NULL;
    if (captureBackgroundPic != NULL) {
        QDReleaseResource(captureBackgroundPic);
        captureBackgroundPic = NULL;
    }
    return result;
}

// FUNCTION: EVNOVA 0x00498040
Boolean CapturedAssignmentFilter(int32_t unused, EventRecord *ev, short *itemHit)
{
    Point where;
    short button;
    int key;

    if (ev->what == kKeyDown) {
        key = ev->message & charCodeMask;
        key = tolower(key);
        if (key == 'm') {
            *itemHit = kCaptureOwnItem;
            return 1;
        }
        if (key == 'e') {
            *itemHit = kCaptureEscortItem;
            return 1;
        }
    }
    if (ev->what == kMouseDown) {
        where = ev->where;
        CapturedAssignmentDialogUpdate();
        button = TrackCapAssignButtons(where);
        if (button == 0) {
            *itemHit = kCaptureOwnItem;
            return 1;
        }
        if (button == 1) {
            *itemHit = kCaptureEscortItem;
            return 1;
        }
        *itemHit = -1;
        return 1;
    }
    if (ev->what == kUpdateEvt) {
        CapturedAssignmentDialogUpdate();
    }
    return 0;
}

// FUNCTION: EVNOVA 0x00498110
void CapturedAssignmentDialogUpdate(void)
{
    short itemType;
    Handle item;
    Rect bounds;
    Rect box;
    char text[255];

    SetGWorldContainer(&loadPort);
    TextFont(smallTextFont);
    TextSize(smallTextSize);
    RGBForeColor(blackColor);
    PaintDialogBackground(captureDialog, captureBackgroundPic);
    RGBForeColor(whiteColor);
    BackColor(blackColor);
    GetDialogItem(captureDialog, kCaptureTextItem, &itemType, &item, &box);
    strcpy(text, "");
    StrcatIndCString(text, kGameStrList, kCaptureStrIdx);
    TETextBox(text, strlen(text), &box, 0);
    RGBForeColor(blackColor);
    BackColor(whiteColor);
    DrawCapAssignButtons(-1);
    SWSetPortToWindow(gSpriteWorld);
    SetDialogGWorld(captureDialog);
    RGBForeColor(blackColor);
    CopyLoadPortToDialog(captureDialog, GetCWindowVisRgn(FrontWindow(captureDialog)));
}

#define kTextPictDlogID        3004      /* with room for a picture */
#define kTextPlainDlogID       3003
#define kTextDlgBackdropPictID 8524      /* top, middle and bottom */
#define kTextDlgSinglePictID   8527
#define kTextDlgMinHeight      48
#define kTextDlgSlackMargin    16
#define kTextDlgRecentre       0.3
#define kScrollLineStep        10

#define kTextPictItem       2
#define kTextTextItem       3
#define kTextMapItem        4

/* what lies behind a text dialog while the game is paused */
#define RepaintMainScreen() \
    { \
        if (showingIntroText) { \
            SetGWorldContainer(&loadPort); \
            RGBForeColor(blackColor); \
            PaintRect(&loadPort.bounds); \
            SWSetPortToWindow(gSpriteWorld); \
            RGBForeColor(blackColor); \
            PaintRect(GetCWindowPortRect(gWind)); \
        } else { \
            mainScreenBackgroundDirty = 1; \
            MainScreenUpdate(kUpdateWindow); \
        } \
    }

/* shows textShowString; allowMap: with a button for the map */
// FUNCTION: EVNOVA 0x004982a0
void ShowTextDialog(Boolean allowMap, Boolean redrawMission, Boolean showMovie)
{
    Rect box;
    short savedStellar;
    short itemHit;
    short savedTargetKind;
    DialogItemType itemType;
    Handle item;
    Boolean savedUp;
    Boolean savedDown;
    short viewHeight;
    Point pt;
    Boolean done;
    short slack;
    short textHeight;
    short minHeight;
    short i;

    done = 0;
    if (showMovie && settings.noMovies == 0 && descMovieName[0] != 0
        && (descFlags & kDescMovieAfter) == 0)
        PlayQTMovie(descMovieName, descFlags & kDescMovieDoubled, descFlags & kDescMovieFade);

    if (strlen(textShowString) == 0) {
        if (screenFaded) {
            if (gPause) {
                RepaintMainScreen();
            } else {
                UpdateAllPortDialogs();
                RedrawStatus(1);
            }
            if (showingIntroText == 0)
                FadeScreenIn();
        }
        return;
    }

    strcat(textShowString, "\r");
    textDialog = NULL;
    if (descResourcePictId >= kFirstResourceID && showMovie) {
        textDialog = GetNewDialog(kTextPictDlogID, TextDialogUpdate, TextDialogFilter);
    } else {
        textDialog = GetNewDialog(kTextPlainDlogID, TextDialogUpdate, TextDialogFilter);
        descResourcePictId = -1;
    }
    if (textDialog == NULL)
        return;

    if (descResourcePictId >= kFirstResourceID && showMovie) {
        textDialogBackgroundPic[0] = GetPicture(kTextDlgSinglePictID);
        textDialogBackgroundPic[1] = NULL;
        textDialogBackgroundPic[2] = NULL;
    } else {
        for (i = 0; i < kBackdropPicts; i++)
            textDialogBackgroundPic[i] = GetPicture(kTextDlgBackdropPictID + i);
    }
    SetDialogGWorld(textDialog);
    GetDialogItem(textDialog, kTextTextItem, &itemType, &item, &box);
    textDialogTextHandle = TENew(&box, &box);
    (*textDialogTextHandle)->txFont = smallTextFont;
    (*textDialogTextHandle)->txSize = smallTextSize;
    TextFont((*textDialogTextHandle)->txFont);
    TextSize((*textDialogTextHandle)->txSize);
    TESetText(textShowString, strlen(textShowString), textDialogTextHandle);
    textHeight = MeasureWrappedText((*textDialogTextHandle)->text, (*textDialogTextHandle)->textLength,
                                    (box.right - box.left));
    GetDialogItem(textDialog, kTextTextItem, &itemType, &item, &box);
    viewHeight = box.bottom - box.top;
    if (textHeight < viewHeight && descResourcePictId < kFirstResourceID) {
        if (textHeight >= kTextDlgMinHeight)
            minHeight = textHeight;
        else
            minHeight = kTextDlgMinHeight;
        box = *GetDialogPortRect(textDialog);
        slack = viewHeight - minHeight - kTextDlgSlackMargin;
        box.bottom -= slack;
        SizeDialogWindow(textDialog, box.right - box.left, box.bottom - box.top, true);
        pt.h = pt.v = 0;
        pt.v += slack * kTextDlgRecentre;
        OffsetDialogWindow(textDialog, pt.h, pt.v, true);
        GetDialogItem(textDialog, kTextOkItem, &itemType, &item, &box);
        OffsetRect(&box, 0, -slack);
        SetDialogItem(textDialog, kTextOkItem, itemType, item, &box);
        GetDialogItem(textDialog, kTextScrollUpItem, &itemType, &item, &box);
        OffsetRect(&box, 0, -slack);
        SetDialogItem(textDialog, kTextScrollUpItem, itemType, item, &box);
        GetDialogItem(textDialog, kTextScrollDownItem, &itemType, &item, &box);
        OffsetRect(&box, 0, -slack);
        SetDialogItem(textDialog, kTextScrollDownItem, itemType, item, &box);
        GetDialogItem(textDialog, kTextTextItem, &itemType, &item, &box);
        box.bottom -= slack;
        SetDialogItem(textDialog, kTextTextItem, itemType, item, &box);
        GetDialogItem(textDialog, kTextTextItem, &itemType, &item,
                      &(*textDialogTextHandle)->destRect);
        GetDialogItem(textDialog, kTextTextItem, &itemType, &item,
                      &(*textDialogTextHandle)->viewRect);
        TECalText(textDialogTextHandle);
    }
    UpdateAllPortDialogs();
    CenterWindow(FrontWindow(textDialog), gWind);
    ShowWindowNoFlash(FrontWindow(textDialog));
    SetDialogGWorld(textDialog);
    lastTextScrollTime = ReadTick();
    FlushEvents(everyEvent - diskMask, 0);
    canScrollTextUp = 0;
    canScrollTextDown = 1;
    viewHeight = (*textDialogTextHandle)->destRect.bottom;
    TEPinScroll(0, -1, textDialogTextHandle);
    if ((*textDialogTextHandle)->destRect.bottom == viewHeight)
        canScrollTextDown = 0;
    TEPinScroll(0, 1, textDialogTextHandle);
    savedUp = canScrollTextUp;
    savedDown = canScrollTextDown;
    TextDialogUpdate();
    SelectWindow(FrontWindow(textDialog));
    BringToFront(FrontWindow(textDialog));
    ShowTheCursor();

    if (gPause)
        RepaintMainScreen();
    if (screenFaded) {
        if (gPause) {
            RepaintMainScreen();
        } else {
            RedrawStatus(1);
        }
        FadeScreenIn();
    }

    do {
        if ((*textDialogTextHandle)->viewRect.top
            > (*textDialogTextHandle)->destRect.top)
            canScrollTextUp = 1;
        else
            canScrollTextUp = 0;
        if (gQuit != 0)
            done = 1;
        MyModalDialog(textDialog, TextDialogFilter, &itemHit, 0);
        if (itemHit == kTextOkItem)
            done = 1;
        if (itemHit == kTextScrollUpItem && canScrollTextUp)
            ScrollDialogText(textDialog, kTextTextItem, textDialogTextHandle, kScrollLineStep, 1);
        if (itemHit == kTextScrollDownItem && canScrollTextDown)
            ScrollDialogText(textDialog, kTextTextItem, textDialogTextHandle, -kScrollLineStep, 1);
        if (itemHit == kTextMapItem && allowMap) {
            savedStellar = shipData->targetStellar;
            savedTargetKind = shipData->navTargetKind;
            hypergateMapMode = 0;
            DoSystemMap();
            shipData->targetStellar = savedStellar;
            shipData->navTargetKind = savedTargetKind;
            if (portDialog != NULL) {
                SetDialogGWorld(portDialog);
                RedrawDialog(portDialog);
                PortDialogUpdate();
            }
            if (redrawMission) {
                SetDialogGWorld(missionDialog);
                RedrawDialog(missionDialog);
            }
            SetDialogGWorld(textDialog);
            RedrawDialog(textDialog);
            TextDialogUpdate();
        }
        SetDialogGWorld(textDialog);
        if (canScrollTextUp != savedUp) {
            InvalDialogItem(textDialog, kTextScrollUpItem);
            savedUp = canScrollTextUp;
        }
        if (canScrollTextDown != savedDown) {
            InvalDialogItem(textDialog, kTextScrollDownItem);
            savedDown = canScrollTextDown;
        }
    } while (!done);

    for (i = 0; i < kBackdropPicts; i++) {
        if (textDialogBackgroundPic[i] != NULL) {
            QDReleaseResource(textDialogBackgroundPic[i]);
            textDialogBackgroundPic[i] = NULL;
        }
    }
    TEDispose(textDialogTextHandle);
    SWSetPortToWindow(gSpriteWorld);
    DisposeDialogNoFlash(textDialog);
    textDialog = NULL;

    if (gPause) {
        RepaintMainScreen();
    } else {
        UpdateAllPortDialogs();
    }
    if (descMovieName[0] != 0 && settings.noMovies == 0
        && (descFlags & kDescMovieAfter) != 0) {
        PlayQTMovie(descMovieName, descFlags & kDescMovieDoubled, descFlags & kDescMovieFade);
        if (screenFaded) {
            if (gPause) {
                RepaintMainScreen();
            } else {
                UpdateAllPortDialogs();
                RedrawStatus(1);
            }
            FadeScreenIn();
        }
    }
}

/* sets canBuy for selShipyardItem */
// FUNCTION: EVNOVA 0x00498dc0
void CalcShipCanBuy(void)
{
    int32_t price;
    int32_t need;
    int32_t tradeIn;
    short i;
    Boolean mismatch[kShipyardCodes];

    CHECK_SHIPYARD_CODES(mismatch, shipData[kLicenseCodeShip].licenseCode);
    for (i = 0; i < kShipyardCodes; i++) {
        if (mismatch[i] == 0) {
            canBuy = 0;
            return;
        }
    }

    if (shipBuyMode == kModeBuyShip) {
        if (selShipyardItem != -1) {
            if (shipData[0].type == selShipyardItem) {
                canBuy = 0;
            } else {
                price = ApplyPriceAndTechnologyFlux(
                            shipClass[selShipyardItem].cost, priceFluxMult[kShipPrices],
                            shipClass[selShipyardItem].techLevel,
                            stellarData[shipData[0].targetStellar].techLevel);
                tradeIn = ApplyPriceAndTechnologyFlux(
                            PlayerShipTradeInPrice(), priceFluxMult[kOutfitPrices],
                            shipClass[shipData[0].type].techLevel,
                            stellarData[shipData[0].targetStellar].techLevel);
                tradeIn = ApplyPriceAndTechnologyFlux(
                            tradeIn, priceFluxMult[kShipPrices],
                            shipClass[shipData[0].type].techLevel,
                            stellarData[shipData[0].targetStellar].techLevel);
                need = price - tradeIn;
                if (need < 0)
                    need = 0;
                if (shipData[0].credits >= need)
                    canBuy = 1;
                else
                    canBuy = 0;
            }
        } else {
            canBuy = 0;
        }
        if (canBuy) {
            if (!PlayerMeetsRequirements(shipClass[selShipyardItem].requires[0],
                                        shipClass[selShipyardItem].requires[1]))
                canBuy = 0;
        }
    } else {
        if (selShipyardItem != -1) {
            price = ApplyPriceAndTechnologyFlux(
                        shipClass[selShipyardItem].cost, priceFluxMult[kShipPrices],
                        shipClass[selShipyardItem].techLevel,
                        stellarData[shipData[0].targetStellar].techLevel);
            need = price * 0.1;
            if (shipData[0].credits >= need)
                canBuy = 1;
            else
                canBuy = 0;
        } else {
            canBuy = 0;
        }
    }
    if (canBuy) {
        if (!EvalMissionBitTestString(shipClass[selShipyardItem].availability))
            canBuy = 0;
    }
}

/* the grid of pictures of outfits or ships */
// FUNCTION: EVNOVA 0x00499150
void SetupListRects(Rect *box)
{
    int i; /* F12.60 */
    Rect *cell;
    Rect *icon;

    for (i = 0; i < kGridCells; i++) {
        cell = &listScreenRect[i];
        cell->left = i % kGridCols * ceGridCellWidth + box->left;
        cell->top = i / kGridCols * ceGridCellHeight + box->top;
        cell->right = cell->left + ceGridCellWidth + 1;
        cell->bottom = cell->top + ceGridCellHeight + 1;
        icon = &listPicScreenRect[i];
        icon->left = (cell->left + cell->right - ceGridThumbSize) / 2;
        icon->bottom = (cell->top + cell->bottom + ceGridThumbSize / 2) / 2;
        icon->right = icon->left + ceGridThumbSize;
        icon->top = icon->bottom - ceGridThumbSize;
    }
    for (i = 0; i < kPictCacheSlots; i++) {
        listPicOffRect[i].left = ceGridThumbSize * i;
        listPicOffRect[i].top = 0;
        listPicOffRect[i].right = listPicOffRect[i].left + ceGridThumbSize;
        listPicOffRect[i].bottom = ceGridThumbSize;
    }
}

#define kScrollTicksToLines 0.01667 /* about 1/60 */

// FUNCTION: EVNOVA 0x00499270
void ScrollDialogText(DialogPtr dlg, short item, TEHandle hTE, short dv, Boolean force)
{
    Rect box;
    short type;
    Handle handle;
    short savedTop;
    short delta;

    if (!force) {
        delta = dv * (float)(ReadTick() - lastTextScrollTime) * kScrollTicksToLines;
        dv = delta;
        if (dv == 0)
            return;
    }

    SetGWorldContainer(&loadPort);
    savedTop = (*hTE)->destRect.top;
    (*hTE)->inPort = (GrafPtr)loadPort.world;
    RGBForeColor(whiteColor);
    BackColor(blackColor);
    TEPinScroll(0, dv, hTE);
    RGBForeColor(blackColor);
    BackColor(whiteColor);
    (*hTE)->inPort = (GrafPtr)GetDialogPort(textDialog); /* BUG: dlg is meant: a mission's offer has no textDialog */
    lastTextScrollTime = ReadTick();
    SetDialogGWorld(dlg);

    if ((*hTE)->viewRect.top > (*hTE)->destRect.top)
        canScrollTextUp = 1;
    else
        canScrollTextUp = 0;

    if ((*hTE)->destRect.top == savedTop && dv < 0)
        canScrollTextDown = 0;
    else if ((*hTE)->viewRect.bottom > (*hTE)->destRect.top) /* BUG: always true: Down stays lit at the end */
        canScrollTextDown = 1;

    GetDialogItem(dlg, item, &type, &handle, &box);
    SWSetPortToWindow(gSpriteWorld);
    SetDialogGWorld(dlg);
    RGBForeColor(blackColor);
    CopyBits(GetGWCPixMap(&loadPort), GetPortBitMapForCopyBits(GetDialogPort(dlg)),
             &box, &box, srcCopy, NULL);
}

#define kScrollPageStep 250

// FUNCTION: EVNOVA 0x00499440
Boolean TextDialogFilter(int32_t unused, EventRecord *ev, short *itemHit)
{
    Rect box;
    Point where;
    short itemType;
    Handle item;
    short button;
    int key;

    if (ev->what == kKeyDown || ev->what == kAutoKey) {
        QuickKeyCheckHandler();
        if (QuickKeyCheck(keyPrefs.map)) {
            *itemHit = kTextMapItem;
            return 1;
        }
        key = ev->message & charCodeMask;
        if (ev->what == kKeyDown) {
            if (IsDoneKey(key)) {
                *itemHit = kTextOkItem;
                return 1;
            }
        }
        if (canScrollTextUp) {
            if (key == kUpArrowChar) {
                *itemHit = kTextScrollUpItem;
                return 1;
            }
            if (key == kHomeChar) {
                ScrollDialogText(textDialog, kTextTextItem, textDialogTextHandle, kScrollToEnd, 1);
                *itemHit = -1;
                canScrollTextUp = 0;
                return 1;
            }
            if (key == kPageUpChar) {
                ScrollDialogText(textDialog, kTextTextItem, textDialogTextHandle, kScrollPageStep, 1);
                *itemHit = -1;
                return 1;
            }
        }
        if (canScrollTextDown) {
            if (key == kDownArrowChar) {
                *itemHit = kTextScrollDownItem;
                return 1;
            }
            if (key == kEndChar) {
                ScrollDialogText(textDialog, kTextTextItem, textDialogTextHandle, -kScrollToEnd, 1);
                *itemHit = -1;
                canScrollTextDown = 0;
                return 1;
            }
            if (key == kPageDownChar) {
                ScrollDialogText(textDialog, kTextTextItem, textDialogTextHandle, -kScrollPageStep, 1);
                *itemHit = -1;
                return 1;
            }
        }
    }
    if (ev->what == kMouseDown) {
        SetDialogGWorld(textDialog);
        where = ev->where;
        if (canScrollTextUp) {
            GetDialogItem(textDialog, kTextScrollUpItem, &itemType, &item, &box);
            if (PtInRectPoint(where, &box) && canScrollTextUp) {
                lastTextScrollTime = ReadTick();
                while (StillDown()) {
                    BusyIdle();
                    ScrollDialogText(textDialog, kTextTextItem, textDialogTextHandle, 1, 1);
                    SetDialogGWorld(textDialog);
                    DrawTextButtons(1);
                    while (lastTextScrollTime == ReadTick() && StillDown())
                        BusyIdle();
                }
                SetDialogGWorld(textDialog);
                DrawTextButtons(-1);
                *itemHit = -1;
                return 1;
            }
        }
        if (canScrollTextDown) {
            GetDialogItem(textDialog, kTextScrollDownItem, &itemType, &item, &box);
            if (PtInRectPoint(where, &box) && canScrollTextDown) {
                lastTextScrollTime = ReadTick();
                while (StillDown()) {
                    BusyIdle();
                    ScrollDialogText(textDialog, kTextTextItem, textDialogTextHandle, -1, 1);
                    SetDialogGWorld(textDialog);
                    DrawTextButtons(2);
                    while (lastTextScrollTime == ReadTick() && StillDown())
                        BusyIdle();
                }
                SetDialogGWorld(textDialog);
                DrawTextButtons(-1);
                *itemHit = -1;
                return 1;
            }
        }
        TextDialogUpdate();
        button = TrackTextButtons(where);
        if (button == 0)
            *itemHit = kTextOkItem;
        else if (button == 1)
            *itemHit = kTextScrollUpItem;
        else if (button == 2)
            *itemHit = kTextScrollDownItem;
        else
            *itemHit = -1;
        SetDialogGWorld(textDialog);
        DrawTextButtons(-1);
        return 1;
    }
    if (ev->what == kUpdateEvt) {
        if (gPause != 0)
            mainScreenBackgroundDirty = 1;
        TextDialogUpdate();
    }
    return 0;
}

// FUNCTION: EVNOVA 0x00499870
void TextDialogUpdate(void)
{
    PicHandle loaded;
    Rect r;
    Rect r2;
    short itemType;
    Handle item;

    SetGWorldContainer(&loadPort);
    RGBForeColor(blackColor);
    PaintRect(GetDialogPortRect(textDialog));
    if (descResourcePictId < kFirstResourceID) {
        if (textDialogBackgroundPic[kBackdropMiddle] != NULL) {
            QDGetPictureBounds(textDialogBackgroundPic[kBackdropMiddle], &r);
            OffsetRect(&r, -r.left, -r.top);
            if (textDialogBackgroundPic[kBackdropTop] != NULL) {
                QDGetPictureBounds(textDialogBackgroundPic[kBackdropTop], &r2);
                OffsetRect(&r2, -r2.left, -r2.top);
                OffsetRect(&r, 0, r2.bottom);
            }
            CE_ScaleOffsetRect(&r, GetDialogPortRect(textDialog)->left, /* F12.61 */
                               GetDialogPortRect(textDialog)->top);
            DrawPicHandle(textDialogBackgroundPic[kBackdropMiddle], &r);
        }
        if (textDialogBackgroundPic[kBackdropTop] != NULL) {
            QDGetPictureBounds(textDialogBackgroundPic[kBackdropTop], &r);
            OffsetRect(&r, -r.left, -r.top);
            CE_ScaleOffsetRect(&r, GetDialogPortRect(textDialog)->left, /* F12.62 */
                               GetDialogPortRect(textDialog)->top);
            DrawPicHandle(textDialogBackgroundPic[kBackdropTop], &r);
        }
        if (textDialogBackgroundPic[kBackdropBottom] != NULL) {
            QDGetPictureBounds(textDialogBackgroundPic[kBackdropBottom], &r);
            OffsetRect(&r, -r.left, -r.top);
            CE_ScaleOffsetRectBottom(&r, GetDialogPortRect(textDialog)->left, /* F12.63 */
                                     GetDialogPortRect(textDialog)->bottom - (r.bottom - r.top));
            DrawPicHandle(textDialogBackgroundPic[kBackdropBottom], &r);
        }
    } else if (textDialogBackgroundPic[0] != NULL) {
        DrawPicHandle(textDialogBackgroundPic[0], GetDialogPortRect(textDialog));
    }
    DrawTextButtons(-1);
    TextFont(smallTextFont);
    TextSize(smallTextSize);
    if (descResourcePictId >= kFirstResourceID) {
        loaded = GetPicture(descResourcePictId);
        if (loaded != NULL) {
            GetDialogItem(textDialog, kTextPictItem, &itemType, &item, &r);
            DrawPicHandle(loaded, &r);
            QDReleaseResource(loaded);
        }
    }
    (*textDialogTextHandle)->inPort = (GrafPtr)loadPort.world;
    GetDialogItem(textDialog, kTextTextItem, &itemType, &item, &r);
    RGBForeColor(whiteColor);
    BackColor(blackColor);
    TEUpdate(&r, textDialogTextHandle);
    RGBForeColor(blackColor);
    BackColor(whiteColor);
    (*textDialogTextHandle)->inPort = (GrafPtr)GetDialogPort(textDialog);
    SWSetPortToWindow(gSpriteWorld);
    SetDialogGWorld(textDialog);
    GetDialogItem(textDialog, kTextOkItem, &itemType, &item, &r);
    RGBForeColor(blackColor);
    CopyLoadPortToDialog(textDialog, NULL);
}

#define kPlayerInfoDlogID      1017
#define kPlayerInfoFirstPictID 8518     /* top, middle and bottom */

#define kInfoDoneItem        1
#define kInfoGeneralPageItem 2
#define kInfoCargoPageItem   3
#define kInfoExtrasPageItem  4
#define kInfoRanksPageItem   5
#define kInfoTextItem        6

/* selPlayerInfoMode; playerInfoText[] holds the text of the last three */
#define kInfoGeneralPage 1
#define kInfoCargoPage   2
#define kInfoExtrasPage  3
#define kInfoRanksPage   4
#define kPlayerInfoPages 4

// FUNCTION: EVNOVA 0x00499c10
void DoPlayerInfoDialog(void)
{
    Rect r;
    Rect windowRect;
    Rect buttonBox[2];
    Rect textBox;
    short itemHit;
    short itemType;
    Handle item;
    Point pt;
    unsigned char buf[256];
    short delta;
    short i;
    short tallest;
    Boolean done;
    short height;
    short boxHeight;

    done = 0;
    if (screenFaded != 0)
        return;
    if (shipData[0].jumpTimer != 0)
        return;
    if (shipData[0].deathTimer > 0.0f)
        return;
    if (fadePending[0] != 0 || fadePending[1] != 0)
        return;
    ShipStatsToSystemInfo();
    selPlayerInfoMode = kInfoGeneralPage;
    infoDialog = NULL;
    infoDialog = GetNewDialog(kPlayerInfoDlogID, PlayerInfoDialogUpdate, PlayerInfoFilter);
    if (infoDialog == NULL)
        return;
    for (i = 0; i < kBackdropPicts; i++)
        playerInfoBackgroundPic[i] = GetPicture(kPlayerInfoFirstPictID + i);
    SetDialogGWorld(infoDialog);
    SetupPlayerInfoText();
    windowRect = *GetDialogPortRect(infoDialog);
    GetDialogItem(infoDialog, kInfoTextItem, &itemType, &item, &textBox);
    GetDialogItem(infoDialog, kInfoDoneItem, &itemType, &item, &buttonBox[0]);
    GetDialogItem(infoDialog, kInfoJettisonItem, &itemType, &item, &buttonBox[1]);
    textDialogTextHandle = TENew(&textBox, &textBox);
    (*textDialogTextHandle)->txFont = smallTextFont;
    (*textDialogTextHandle)->txSize = smallTextSize;
    TextFont((*textDialogTextHandle)->txFont);
    TextSize((*textDialogTextHandle)->txSize);
    tallest = -1;
    for (i = 0; i < kInfoTexts; i++) {
        TESetText(&playerInfoText[i], strlen((char *)&playerInfoText[i]), textDialogTextHandle);
        TECalText(textDialogTextHandle);
        height = (*textDialogTextHandle)->height;
        if (height > tallest || tallest <= 0)
            tallest = height;
    }
    TEDispose(textDialogTextHandle);
    boxHeight = textBox.bottom - textBox.top;
    if (tallest > boxHeight) {
        delta = tallest - boxHeight + 4;
        r = windowRect;
        r.bottom += delta;
        SizeDialogWindow(infoDialog, r.right - r.left, r.bottom - r.top, true);
        pt.h = pt.v = 0;
        pt.v -= delta * 0.5;
        OffsetDialogWindow(infoDialog, pt.h, pt.v, true);
        r = buttonBox[0];
        OffsetRect(&r, 0, delta);
        GetDialogItem(infoDialog, kInfoDoneItem, &itemType, &item, &buttonBox[0]);
        SetDialogItem(infoDialog, kInfoDoneItem, itemType, item, &r);
        r = buttonBox[1];
        GetDialogItem(infoDialog, kInfoJettisonItem, &itemType, &item, &buttonBox[1]);
        OffsetRect(&r, 0, delta);
        SetDialogItem(infoDialog, kInfoJettisonItem, itemType, item, &r);
        r = textBox;
        r.bottom += delta;
        GetDialogItem(infoDialog, kInfoTextItem, &itemType, &item, &textBox);
        SetDialogItem(infoDialog, kInfoTextItem, itemType, item, &r);
    }
    CenterWindow(FrontWindow(infoDialog), gWind);
    ShowWindowNoFlash(FrontWindow(infoDialog));
    SetDialogGWorld(infoDialog);
    FlushEvents(everyEvent - diskMask, 0);
    RedrawDialog(infoDialog);
    PlayerInfoDialogUpdate();
    SelectWindow(FrontWindow(infoDialog));
    BringToFront(FrontWindow(infoDialog));
    do {
        if (gQuit != 0)
            done = 1;
        MyModalDialog(infoDialog, PlayerInfoFilter, &itemHit, 0);
        if (itemHit == kInfoDoneItem)
            done = 1;
        if (itemHit >= kInfoGeneralPageItem && itemHit <= kInfoRanksPageItem) {
            selPlayerInfoMode = itemHit - 1;
            RedrawDialog(infoDialog);
        }
        if (itemHit == kInfoJettisonItem && selPlayerInfoMode == kInfoCargoPage) {
            if (PlayerHasJettisonableCargo()) {
                GetIndString(buf, kGameStrList, kStrJettisonQuestion);
                if (EVYesNoDialog(buf)) {
                    JettisonCargo(1);
                    done = 1;
                }
            }
            RedrawDialog(infoDialog);
        }
    } while (!done);
    SWSetPortToWindow(gSpriteWorld);
    while (KeyCheck(keyPrefs.playerInfo))
        BusyIdle();
    DisposeDialogNoFlash(infoDialog);
    infoDialog = NULL;
    for (i = 0; i < kBackdropPicts; i++) {
        if (playerInfoBackgroundPic[i] != NULL) {
            QDReleaseResource(playerInfoBackgroundPic[i]);
            playerInfoBackgroundPic[i] = NULL;
        }
    }
    SWSetPortToWindow(gSpriteWorld);
    FlushEvents(kClickEvents, 0);
}

// FUNCTION: EVNOVA 0x0049a3a0
Boolean PlayerInfoFilter(int32_t unused, EventRecord *ev, short *itemHit)
{
    Point where;
    short button;
    int key;

    if (ev->what == kKeyDown || ev->what == kAutoKey) {
        key = ev->message & charCodeMask;
        if (key == kTabChar) {
            if ((ev->modifiers & shiftKey) != 0)
                selPlayerInfoMode--;
            else
                selPlayerInfoMode++;
            if (selPlayerInfoMode > kPlayerInfoPages)
                selPlayerInfoMode = 1;
            if (selPlayerInfoMode < 1)
                selPlayerInfoMode = kPlayerInfoPages;
            RedrawDialog(infoDialog);
            *itemHit = selPlayerInfoMode + 1;
            return 1;
        }
        if (ev->what == kKeyDown) {
            if (IsDoneKey(key) || KeyCheck(keyPrefs.playerInfo)) {
                *itemHit = kInfoDoneItem;
                return 1;
            }
        }
    }
    if (ev->what == kMouseDown) {
        where = ev->where;
        PlayerInfoDialogUpdate();
        button = TrackPlayerInfoButtons(selPlayerInfoMode, where);
        if (button == 0) {
            *itemHit = kInfoDoneItem;
            return 1;
        }
        if (button == 1) {
            *itemHit = kInfoGeneralPageItem;
            return 1;
        }
        if (button == 2) {
            *itemHit = kInfoCargoPageItem;
            return 1;
        }
        if (button == 3) {
            *itemHit = kInfoExtrasPageItem;
            return 1;
        }
        if (button == 4) {
            *itemHit = kInfoRanksPageItem;
            return 1;
        }
        if (button == 5) {
            *itemHit = kInfoJettisonItem;
            return 1;
        }
        *itemHit = -1;
        return 1;
    }
    if (ev->what == kUpdateEvt) {
        PlayerInfoDialogUpdate();
        return 0;
    }
    return 0;
}

#define DrawPlayerInfoLabel(h, y, drawLabel) \
    { \
        RGBForeColor(&rgbLightGrey); \
        MoveTo(box.left + h, box.top + y); \
        drawLabel; \
        RGBForeColor(whiteColor); \
        MoveTo(box.left + h + 75, box.top + y); \
    }

// FUNCTION: EVNOVA 0x0049a540
void PlayerInfoDialogUpdate(void)
{
    Rect box;
    Rect box2;
    Rect bounds;
    short itemType;
    Handle itemHandle;
    unsigned char cheatBuf[256];
    char buf[2048];
    short i;
    int32_t stellarWorth;
    int32_t escortWorth;
    short n;
    short count;
    Boolean onMission;

    SetGWorldContainer(&loadPort);
    RGBForeColor(blackColor);
    PaintRect(GetDialogPortRect(infoDialog));

    if (playerInfoBackgroundPic[kBackdropMiddle] != NULL) {
        QDGetPictureBounds(playerInfoBackgroundPic[kBackdropMiddle], &box);
        OffsetRect(&box, -box.left, -box.top);
        if (playerInfoBackgroundPic[kBackdropTop] != NULL) {
            QDGetPictureBounds(playerInfoBackgroundPic[kBackdropTop], &box2);
            OffsetRect(&box2, -box2.left, -box2.top);
            OffsetRect(&box, 0, box2.bottom);
        }
        if (playerInfoBackgroundPic[kBackdropBottom] != NULL) {
            QDGetPictureBounds(playerInfoBackgroundPic[kBackdropBottom], &box2);
            box.bottom = (GetDialogPortRect(infoDialog)->bottom -
                             GetDialogPortRect(infoDialog)->top) -
                            (box2.bottom - box2.top);
        }
        QDGetPictureBounds(playerInfoBackgroundPic[kBackdropMiddle], &box2);
        if (box.bottom - box.top < box2.bottom - box2.top)
            box.bottom = box.top + (box2.bottom - box2.top);
        CE_ScaleOffsetRect(&box, GetDialogPortRect(infoDialog)->left, /* F12.64 */
                           GetDialogPortRect(infoDialog)->top);
        DrawPicHandle(playerInfoBackgroundPic[kBackdropMiddle], &box);
    }

    if (playerInfoBackgroundPic[kBackdropTop] != NULL) {
        QDGetPictureBounds(playerInfoBackgroundPic[kBackdropTop], &box);
        OffsetRect(&box, -box.left, -box.top);
        CE_ScaleOffsetRect(&box, GetDialogPortRect(infoDialog)->left, /* F12.65 */
                           GetDialogPortRect(infoDialog)->top);
        DrawPicHandle(playerInfoBackgroundPic[kBackdropTop], &box);
    }

    if (playerInfoBackgroundPic[kBackdropBottom] != NULL) {
        QDGetPictureBounds(playerInfoBackgroundPic[kBackdropBottom], &box);
        OffsetRect(&box, -box.left, -box.top);
        CE_ScaleOffsetRectBottom(&box, GetDialogPortRect(infoDialog)->left, /* F12.66 */
                                 GetDialogPortRect(infoDialog)->bottom -
                                 (box.bottom - box.top));
        DrawPicHandle(playerInfoBackgroundPic[kBackdropBottom], &box);
    }

    TextFont(smallTextFont);
    TextSize(smallTextSize);
    GetDialogItem(infoDialog, kInfoTextItem, &itemType, &itemHandle, &box);
    if (RectInRgn(&box, GetCWindowVisRgn(FrontWindow(infoDialog)))) {
        if (selPlayerInfoMode == kInfoGeneralPage) {
            DrawPlayerInfoLabel(5, 12, DrawIndString(kGameStrList, kStrPilotName));
            DrawString(playerName);

            DrawPlayerInfoLabel(5, 28, DrawIndString(kGameStrList, kStrCurrentDate));
            DateToMedString(gameTime, buf);
            DrawCText(buf);

            DrawPlayerInfoLabel(5, 44, DrawIndString(kGameStrList, kStrSystem));
            DrawString(systemData[shipData->curSystem].name);
            if (cheatsActive) {
                DrawString("\p (");
                NumToString(shipData->curSystem + kFirstResourceID, cheatBuf);
                DrawString(cheatBuf);
                DrawString("\p)");
            }

            DrawPlayerInfoLabel(5, 60, DrawIndString(kGameStrList, kStrLegalStatus));
            if (SystemIsInhabited(shipData->curSystem)) {
                DrawLegalStatusString(shipData->curSystem);
                if (cheatsActive) {
                    DrawString("\p (");
                    NumToString(playerRecord[shipData->curSystem], cheatBuf);
                    DrawString(cheatBuf);
                    DrawString("\p)");
                }
            } else {
                DrawIndString(kGameStrList, kStrNA);
            }

            DrawPlayerInfoLabel(5, 76, DrawIndString(kGameStrList, kStrCombatRating));
            DrawCombatRatingString();
            if (cheatsActive) {
                DrawString("\p (");
                NumToString(playerKills, cheatBuf);
                DrawString(cheatBuf);
                DrawString("\p)");
            }

            DrawPlayerInfoLabel(205, 12, DrawIndString(kGameStrList, kStrShipName));
            DrawString(shipName);

            DrawPlayerInfoLabel(205, 28, DrawIndString(kGameStrList, kStrShipClass));
            DrawString(shipClass[shipData->type].name);
            if (cheatsActive) {
                DrawString("\p (");
                NumToString(shipData->type + kFirstResourceID, cheatBuf);
                DrawString(cheatBuf);
                DrawString("\p)");
            }

            DrawPlayerInfoLabel(205, 44, DrawIndString(kGameStrList, kStrTurnRate));
            NumToString(CE_TruncF32(ShipTurnRate(shipData) * 30.0f), (StringPtr)buf); /* F29.02 */
            DrawString((const unsigned char *)buf);
            DrawIndString(kGameStrList, kStrDegreesPerSec);

            DrawPlayerInfoLabel(205, 60, DrawIndString(kGameStrList, kStrAccelRate));
            NumToString(CE_TruncF32(ShipAccelRate(shipData) * 2500.0), (StringPtr)buf); /* F29.03 */
            DrawString((const unsigned char *)buf);

            DrawPlayerInfoLabel(205, 76, DrawIndString(kGameStrList, kStrMaxSpeed));
            if (strictPlay) /* F29.04-05 */
                NumToString(CE_TruncF32(ShipMaxSpeed(shipData) * 100.0f), (StringPtr)buf);
            else /* the type's own speed: ShipMaxSpeed gives the player 1.5 times as much */
                NumToString(CE_TruncF32(ShipMaxSpeed(shipData) * 100.0f *
                                        (2.0 / 3.0)), (StringPtr)buf);
            DrawString((const unsigned char *)buf);

            RGBForeColor(&rgbLightGrey);
            MoveTo(box.left + 205, box.top + 92);
            pstrcpy((StringPtr)buf, creditsString);
            if (buf[0] > 0)
                buf[1] = toupper(buf[1]);
            DrawString((const unsigned char *)buf);
            DrawString("\p:");
            RGBForeColor(whiteColor);
            MoveTo(box.left + 280, box.top + 92);
            DrawCommaNumber(shipData->credits);

            DrawPlayerInfoLabel(5, 92, DrawString(shieldString[kShieldStatusLabel]));
            if (ShipShieldCapacity(shipData) > 0.0) {
                if (shipData->shield >= 0.0f) {
                    if (shipData->shield <= ShipShieldCapacity(shipData)) {
                        NumToString(shipData->shield / ShipShieldCapacity(shipData) * 100.0, (StringPtr)buf);
                        DrawString((const unsigned char *)buf);
                        DrawString("\p%");
                    } else {
                        DrawString("\p100%");
                    }
                } else {
                    DrawString("\p0%");
                }
            } else {
                DrawIndString(kGameStrList, kStrNA);
            }

            DrawPlayerInfoLabel(5, 108, DrawString(armorString[kArmorStatusLabel]));
            if (IsDying(shipData)) {
                DrawIndString(kGameStrList, kStrFailed);
            } else if (ShipArmorCapacity(shipData) > 0.0) {
                if (shipData->armor <= ShipArmorCapacity(shipData)) {
                    NumToString(shipData->armor / ShipArmorCapacity(shipData) * 100.0, (StringPtr)buf);
                    DrawString((const unsigned char *)buf);
                    DrawString("\p%");
                } else {
                    DrawString("\p100%");
                }
            } else {
                DrawIndString(kGameStrList, kStrNA);
            }

            DrawPlayerInfoLabel(5, 124, DrawString(fuelString[kFuelEnergyStatus]));
            if (ShipFuelCapacity(shipData) <= 0.0) {
                DrawIndString(kGameStrList, kStrNone);
            } else {
                NumToString(shipData->fuel / (float)ShipFuelCapacity(shipData) * 100.0, (StringPtr)buf);
                DrawString((const unsigned char *)buf);
                DrawString("\p%");
                n = shipData->fuel / kHyperFuelUnit;
                if (n > 0) {
                    DrawString("\p  (");
                    NumToString(n, (StringPtr)buf);
                    DrawString((const unsigned char *)buf);
                    DrawString("\p ");
                    if (n > 1)
                        DrawIndString(kGameStrList, kStrJumps);
                    else
                        DrawIndString(kGameStrList, kStrJump);
                    if ((short)shipData->fuel % kJumpFuel > 0) {
                        DrawString("\p ");
                        DrawIndString(kGameStrList, kStrPlus);
                        DrawString("\p ");
                        DrawString(fuelString[kFuelManeuvering]);
                    }
                    DrawString("\p)");
                } else if (shipData->fuel > 0.0f) {
                    DrawString("\p  (");
                    DrawString(fuelString[kFuelManeuvering]);
                    DrawString("\p ");
                    DrawIndString(kGameStrList, kStrOnly);
                    DrawString("\p)");
                }
            }

            /* the daily income and expenses */
            stellarWorth = 0;
            escortWorth = 0;
            n = 0;
            for (i = 1; i < kMaxShips; i++) {
                if (shipData[i].active == 0)
                    continue;
                if (shipData[i].parentShip != 0)
                    continue;
                onMission = 0;
                if (shipData[i].specialMission != -1 &&
                    currentMissionObjectives[shipData[i].specialMission].active != 0 &&
                    currentMissions[shipData[i].specialMission].specialShipBehavior
                        == kShipBehavProtectPlayer)
                    onMission = 1;
                if (onMission)
                    continue;
                if (shipData[i].hired == 0)
                    continue;
                escortWorth += shipClass[shipData[i].type].cost * 0.01;
            }

            for (i = 0; i < kMaxStellars; i++) {
                if (stellarData[i].loaded == 0 || stellarData[i].dominated == 0)
                    continue;
                if (stellarData[i].system < 0 || stellarData[i].system >= kMaxSystems)
                    continue;
                if (systemData[stellarData[i].system].loaded == 0
                    || systemData[stellarData[i].system].prepared == 0)
                    continue;
                stellarWorth += stellarData[i].tribute;
            }

            for (i = 0; i < kMaxRanks; i++) {
                if (rankData[i].active == 0 || rankData[i].loaded == 0)
                    continue;
                if (rankData[i].salary == 0)
                    continue;
                if (shipData->credits < rankData[i].salaryCap || rankData[i].salaryCap <= 0)
                    stellarWorth += rankData[i].salary;
            }

            if (stellarWorth < 0) {
                escortWorth -= stellarWorth;
                stellarWorth = 0;
            }
            if (escortWorth > 0 || stellarWorth > 0) {
                RGBForeColor(&rgbLightGrey);
                MoveTo(box.left + 5, box.top + 140);
                if (escortWorth > stellarWorth) {
                    DrawIndString(kGameStrList, kStrExpenses);
                    DrawString("\p  ");
                    RGBForeColor(whiteColor);
                    DrawCommaNumber(escortWorth - stellarWorth);
                } else if (escortWorth != 0) {
                    DrawIndString(kGameStrList, kStrNet);
                    DrawString("\p ");
                    DrawIndString(kGameStrList, kStrIncome);
                    DrawString("\p  ");
                    RGBForeColor(whiteColor);
                    DrawCommaNumber(stellarWorth - escortWorth);
                } else {
                    DrawIndString(kGameStrList, kStrIncome);
                    DrawString("\p  ");
                    RGBForeColor(whiteColor);
                    DrawCommaNumber(stellarWorth);
                }
                DrawString("\p ");
                DrawString(creditsString);
                RGBForeColor(&rgbLightGrey);
                DrawString("\p ");
                DrawIndString(kGameStrList, kStrPerDay);
            }
        } else if (selPlayerInfoMode == kInfoCargoPage) {
            if (PlayerHasAnyCargo()) {
                RGBForeColor(blackColor);
                box2 = box;
                box2.bottom -= 10;
                box2.right -= 5;
                box2.left += 5;
                box2.top += 5;
                TETextBox(playerInfoText[0], strlen(playerInfoText[0]), &box2, 0);
                InvertRect(&box2);
            } else {
                RGBForeColor(&rgbLightGrey);
                if (TotalFleetHolds() > ShipTotalHolds())
                    GetIndString((StringPtr)buf, kGameStrList, kStrNoCargoInFleet);
                else
                    GetIndString((StringPtr)buf, kGameStrList, kStrNoCargoInShip);
                DrawCenteredText((StringPtr)buf, box.left, box.right, box.top + CE_Scale(55)); /* F12.67 */
            }
        } else if (selPlayerInfoMode == kInfoExtrasPage) {
            count = 0;
            for (i = 0; i < kMaxOutfits; i++) {
                if (shipSystems[i] > 0 && lcOutfitName[i][0] != 0 &&
                        (outfitSystem[i].flags & kOutfShowInRanks) == 0) {
                    count++;
                    break;
                }
            }
            if (count > 0) {
                RGBForeColor(blackColor);
                box2 = box;
                box2.bottom -= 10;
                box2.right -= 5;
                box2.left += 5;
                box2.top += 5;
                TETextBox(playerInfoText[1], strlen(playerInfoText[1]), &box2, 0);
                InvertRect(&box2);
            } else {
                RGBForeColor(&rgbLightGrey);
                GetIndString((StringPtr)buf, kGameStrList, kStrNoExtras);
                DrawCenteredText((StringPtr)buf, box.left, box.right, box.top + CE_Scale(55)); /* F12.67 */
            }
        } else if (selPlayerInfoMode == kInfoRanksPage) {
            count = 0;
            for (i = 0; i < kMaxRanks; i++) {
                if (rankData[i].active != 0 && rankData[i].loaded != 0) {
                    count++;
                    break;
                }
            }
            for (i = 0; i < kMaxOutfits; i++) {
                if (shipSystems[i] > 0 && lcOutfitName[i][0] != 0 &&
                        (outfitSystem[i].flags & kOutfShowInRanks) != 0)
                    count++;
            }
            if (count > 0) {
                RGBForeColor(blackColor);
                box2 = box;
                box2.bottom -= 10;
                box2.right -= 5;
                box2.left += 5;
                box2.top += 5;
                TETextBox(playerInfoText[2], strlen(playerInfoText[2]), &box2, 0);
                InvertRect(&box2);
            } else {
                RGBForeColor(&rgbLightGrey);
                GetIndString((StringPtr)buf, kGameStrList, kStrNoRanks);
                DrawCenteredText((StringPtr)buf, box.left, box.right, box.top + CE_Scale(55)); /* F12.67 */
            }
        }
    }

    DrawPlayerInfoButtons(selPlayerInfoMode, -1);
    SWSetPortToWindow(gSpriteWorld);
    SetDialogGWorld(infoDialog);
    RGBForeColor(blackColor);
    CopyLoadPortToDialog(infoDialog, GetCWindowVisRgn(FrontWindow(infoDialog)));
}

// FUNCTION: EVNOVA 0x0049c050
void SetupPlayerInfoText(void)
{
    Boolean rankShown[kMaxRanks];
    short i;
    short shown;
    short count;
    short numTypes;
    short numJunk;
    short freeSpace;
    short space;
    short len;
    short highest;
    short n;
    short type;
    int32_t tradeIn;
    short j;
    char c;
    short missionCount;
    short missionTons;
    short junkTons;
    Boolean starred;
    short cargoQty[kMaxCargo];
    short outfitQty[kMaxOutfits];
    unsigned char str[256];
    Boolean seen[kMaxCargo];

    for (i = 0; i < kInfoTexts; i++)
        playerInfoText[i][0] = 0;
    freeSpace = 0;
    type = 0;
    missionTons = 0;
    junkTons = 0;
    missionCount = 0;
    numJunk = 0;
    numTypes = 0;
    for (i = 0; i < kMaxCargo; i++) {
        seen[i] = 0;
        cargoQty[i] = -1;
    }

    for (i = 0; i <= kLastCommodity; i++) {
        if (shipData->cargo[i] > 0) {
            if (cargoQty[i] < 0)
                cargoQty[i] = 0;
            cargoQty[i] += shipData->cargo[i];
        }
    }

    for (j = 0; j < kMaxActiveMissions; j++) {
        if (currentMissionObjectives[j].active != 0 && currentMissions[j].cargoLoaded != 0 &&
            currentMissions[j].cargoType != -1 && currentMissions[j].cargoQty >= 0) {
            if (cargoQty[currentMissions[j].cargoType] < 0)
                cargoQty[currentMissions[j].cargoType] = 0;
            cargoQty[currentMissions[j].cargoType] += currentMissions[j].cargoQty;
            missionCount++;
            missionTons += currentMissions[j].cargoQty;
        }
    }

    for (i = 0; i < kMaxCargo; i++) {
        if (cargoQty[i] >= 0)
            numTypes++;
    }

    for (i = 0; i < kMaxJunks; i++) {
        if (junkData[i].held > 0) {
            junkTons += junkData[i].held;
            numJunk++;
            numTypes++;
        }
    }

    StrcatIndCString(playerInfoText[0], kGameStrList, kStrCurrentCargo);
    strcat(playerInfoText[0], " ");
    if (TotalFleetHolds() > ShipTotalHolds())
        StrcatIndCString(playerInfoText[0], kGameStrList, kStrInYourFleet);
    else
        StrcatIndCString(playerInfoText[0], kGameStrList, kStrInYourShip);
    strcat(playerInfoText[0], ":\r\r");
    len = strlen(playerInfoText[0]);

    if (numTypes > 0) {
        shown = 0;
        for (i = 0; i < kMaxCargo; i++) {
            if (cargoQty[i] >= 0) {
                if (lcCargoName[i][1] == '*')
                    starred = 1;
                else
                    starred = 0;
                if (cargoQty[i] > 0 && !starred) {
                    if (shown == 0)
                        StrcatOrdinalNumber(cargoQty[i], playerInfoText[0], 1);
                    else
                        StrcatOrdinalNumber(cargoQty[i], playerInfoText[0], 0);
                    strcat(playerInfoText[0], " ");
                    if (cargoQty[i] == 1)
                        pstrcpy(str, tonString);
                    else
                        pstrcpy(str, tonsString);
                    PtoCstr(str);
                    strcat(playerInfoText[0], (char *)str);
                    strcat(playerInfoText[0], " ");
                    StrcatIndCString(playerInfoText[0], kGameStrList, kStrOf);
                    strcat(playerInfoText[0], " ");
                }
                /* BUG: copies 64 bytes of a Pascal name, so a name over 63 characters keeps stale bytes */
                strncpy((char *)str, (char *)lcCargoName[i], 64);
                PtoCstr(str);
                if (lcCargoName[i][1] == '*')
                    strcat(playerInfoText[0], (char *)&str[1]);
                else
                    strcat(playerInfoText[0], (char *)str);
                if (shown < numTypes - 2) {
                    strcat(playerInfoText[0], ", ");
                } else if (shown == numTypes - 2) {
                    if (starred) {
                        strcat(playerInfoText[0], ", ");
                    } else {
                        if (numTypes >= 3)
                            strcat(playerInfoText[0], ",");
                        strcat(playerInfoText[0], " ");
                        StrcatIndCString(playerInfoText[0], kGameStrList, kStrAnd);
                        strcat(playerInfoText[0], " ");
                    }
                }
                shown++;
            }
        }

        if (numJunk > 0) {
            for (i = 0; i < kMaxJunks; i++) {
                if (junkData[i].held > 0) {
                    if (shown == 0)
                        StrcatOrdinalNumber(junkData[i].held, playerInfoText[0], 1);
                    else
                        StrcatOrdinalNumber(junkData[i].held, playerInfoText[0], 0);
                    strcat(playerInfoText[0], " ");
                    if (junkData[i].held == 1)
                        pstrcpy(str, tonString);
                    else
                        pstrcpy(str, tonsString);
                    PtoCstr(str);
                    strcat(playerInfoText[0], (char *)str);
                    strcat(playerInfoText[0], " ");
                    StrcatIndCString(playerInfoText[0], kGameStrList, kStrOf);
                    strcat(playerInfoText[0], " ");
                    /* BUG: a junk name of 64+ characters is left unterminated for the strcat below */
                    strncpy((char *)str, junkData[i].lcName, 64);
                    strcat(playerInfoText[0], (char *)str);
                    if (shown < numTypes - 2)
                        strcat(playerInfoText[0], ", ");
                    if (shown == numTypes - 2) {
                        if (numTypes >= 3)
                            strcat(playerInfoText[0], ",");
                        strcat(playerInfoText[0], " ");
                        StrcatIndCString(playerInfoText[0], kGameStrList, kStrAnd);
                        strcat(playerInfoText[0], " ");
                    }
                    shown++;
                }
            }
        }

        if (len != -1)
            playerInfoText[0][len] = toupper(playerInfoText[0][len]);
        strcat(playerInfoText[0], ".");
        strcat(playerInfoText[0], "\r\r");

        freeSpace = TotalFleetHolds() - TotalCargo(shipData);
        if (freeSpace > 0) {
            if (freeSpace < 0) /* unreachable */
                freeSpace = 0;
            NumToString(freeSpace, str);
            if (TotalFleetHolds() > ShipTotalHolds()) {
                StrcatIndCString(playerInfoText[0], kGameStrList, kStrFreeCargoSpace);
                strcat(playerInfoText[0], " ");
                StrcatIndCString(playerInfoText[0], kGameStrList, kStrInYourFleet);
                strcat(playerInfoText[0], ":  ");
                PtoCstr(str);
                strcat(playerInfoText[0], (char *)str);
                strcat(playerInfoText[0], " ");
                if (freeSpace == 1)
                    pstrcpy(str, tonString);
                else
                    pstrcpy(str, tonsString);
                PtoCstr(str);
                strcat(playerInfoText[0], (char *)str);
                space = TotalMissionCargoSpace();
                if (space < 0)
                    space = 0;
                if (space != freeSpace && space > 0) {
                    strcat(playerInfoText[0], "  (");
                    NumToString(space, str);
                    PtoCstr(str);
                    strcat(playerInfoText[0], (char *)str);
                    strcat(playerInfoText[0], " ");
                    if (space == 1)
                        pstrcpy(str, tonString);
                    else
                        pstrcpy(str, tonsString);
                    PtoCstr(str);
                    strcat(playerInfoText[0], (char *)str);
                    strcat(playerInfoText[0], " ");
                    StrcatIndCString(playerInfoText[0], kGameStrList, kStrFreeInYourShip);
                    strcat(playerInfoText[0], ")");
                } else if (space == 0 && freeSpace > 0) {
                    strcat(playerInfoText[0], "(");
                    StrcatIndCString(playerInfoText[0], kGameStrList, kStrNoneLower);
                    strcat(playerInfoText[0], " ");
                    StrcatIndCString(playerInfoText[0], kGameStrList, kStrFreeInYourShip);
                    strcat(playerInfoText[0], ")");
                }
            } else {
                StrcatIndCString(playerInfoText[0], kGameStrList, kStrFreeCargoSpace);
                strcat(playerInfoText[0], ": ");
                PtoCstr(str);
                strcat(playerInfoText[0], (char *)str);
                strcat(playerInfoText[0], " ");
                if (freeSpace == 1)
                    pstrcpy(str, tonString);
                else
                    pstrcpy(str, tonsString);
                PtoCstr(str);
                strcat(playerInfoText[0], (char *)str);
            }
        }
    }

    StrcatIndCString(playerInfoText[1], kGameStrList, kStrCurrentExtras);
    strcat(playerInfoText[1], "\r\r");

    for (i = 0; i < kMaxOutfits; i++)
        outfitQty[i] = 0;

    count = 0;
    for (i = 0; i < kMaxOutfits; i++) {
        if (shipSystems[i] > 0 && lcOutfitName[i][0] != 0 &&
            (outfitSystem[i].flags & kOutfShowInRanks) == 0) {
            if (outfitSystem[i].sameNameIndex >= 0 && outfitSystem[i].sameNameIndex < i)
                type = outfitSystem[i].sameNameIndex;
            else
                type = i;
            if (outfitQty[type] == 0) {
                if (outfitSystem[type].dispWeight > highest || count == 0)
                    highest = outfitSystem[type].dispWeight;
                count++;
            }
            outfitQty[type] += shipSystems[i];
        }
    }

    shown = 0;
    len = strlen(playerInfoText[1]);
    do {
        freeSpace = 0;
        space = 0;
        n = 0;
        for (i = 0; i < kMaxOutfits; i++) {
            if (outfitQty[i] > 0 && lcOutfitName[i][0] != 0 &&
                (outfitSystem[i].flags & kOutfShowInRanks) == 0) {
                if (highest == outfitSystem[i].dispWeight) {
                    freeSpace++;
                    if (outfitQty[i] == 1) {
                        c = tolower(lcOutfitName[i][1]);
                        if (c == 'a' || c == 'e' || c == 'i' || c == 'o' || c == 'u')
                            StrcatIndCString(playerInfoText[1], kGameStrList, kStrAn);
                        else
                            StrcatIndCString(playerInfoText[1], kGameStrList, kStrA);
                    } else if (outfitQty[i] == 2) {
                        StrcatNumberWord(playerInfoText[1], 2);
                    } else if (outfitQty[i] == 3) {
                        StrcatNumberWord(playerInfoText[1], 3);
                    } else if (outfitQty[i] > 3) {
                        NumToString(outfitQty[i], str);
                        PtoCstr(str);
                        strcat(playerInfoText[1], (char *)str);
                    }
                    strcat(playerInfoText[1], " ");
                    if (outfitQty[i] <= 3 && len > 0)
                        playerInfoText[1][len] = toupper(playerInfoText[1][len]);
                    len = -1;
                    if (outfitQty[i] > 1)
                        pstrcpy(str, lcPluralOutfitName[i]);
                    else
                        pstrcpy(str, lcOutfitName[i]);
                    PtoCstr(str);
                    strcat(playerInfoText[1], (char *)str);
                    shown++;
                    if (shown <= count - 1 && count > 2)
                        strcat(playerInfoText[1], ",");
                    if (shown < count - 1) {
                        strcat(playerInfoText[1], " ");
                    } else if (shown == count - 1) {
                        strcat(playerInfoText[1], " ");
                        StrcatIndCString(playerInfoText[1], kGameStrList, kStrAnd);
                        strcat(playerInfoText[1], " ");
                    }
                    outfitQty[i] = 0;
                } else if (outfitSystem[i].dispWeight < highest) {
                    if (outfitSystem[i].dispWeight > n || space == 0)
                        n = outfitSystem[i].dispWeight;
                }
                space++;
            }
        }
        highest = n;
    } while (freeSpace > 0);

    strcat(playerInfoText[1], ".\r\r");

    tradeIn = PlayerShipTradeInPrice();
    if (tradeIn > 0) {
        StrcatIndCString(playerInfoText[1], kGameStrList, kStrTradeInValue);
        strcat(playerInfoText[1], " ");
        StrcatCommaNumber(tradeIn, playerInfoText[1]);
        strcat(playerInfoText[1], " ");
        if (tradeIn == 1)
            strcat(playerInfoText[1], creditCString);
        else
            strcat(playerInfoText[1], creditsCString);
        strcat(playerInfoText[1], "\r");
    }

    count = 0;
    for (i = 0; i < kMaxRanks; i++) {
        rankShown[i] = 0;
        if (rankData[i].active != 0 && rankData[i].loaded != 0 &&
            strlen(rankData[i].name) != 0) {
            if (rankData[i].priority > highest || count == 0)
                highest = rankData[i].priority;
            count++;
        }
    }

    for (i = 0; i < kMaxOutfits; i++)
        outfitQty[i] = 0;

    for (i = 0; i < kMaxOutfits; i++) {
        if (shipSystems[i] > 0 && lcOutfitName[i][0] != 0 &&
            (outfitSystem[i].flags & kOutfShowInRanks) != 0) {
            if (outfitSystem[i].sameNameIndex >= 0 && outfitSystem[i].sameNameIndex < i)
                type = outfitSystem[i].sameNameIndex;
            else
                type = i;
            outfitQty[type] += shipSystems[i];
        }
    }

    for (i = 0; i < kMaxOutfits; i++) {
        if (outfitQty[i] > 0 && lcOutfitName[i][0] != 0 &&
            (outfitSystem[i].flags & kOutfShowInRanks) != 0)
            count++;
    }

    if (count > 0) {
        strcpy(playerInfoText[2], "");
        StrcatIndCString(playerInfoText[2], kGameStrList, kStrRanksAndHonors);
        strcat(playerInfoText[2], "\r\r");
        shown = 0;
        do {
            for (i = 0; i < kMaxRanks; i++) {
                if (rankData[i].active != 0 && rankData[i].loaded != 0 &&
                    strlen(rankData[i].name) != 0 &&
                    rankData[i].priority >= highest && rankShown[i] == 0) {
                    strcat(playerInfoText[2], rankData[i].name);
                    shown++;
                    rankShown[i] = 1;
                    if (shown <= count - 1)
                        strcat(playerInfoText[2], ",");
                    if (shown < count - 1) {
                        strcat(playerInfoText[2], " ");
                    } else if (shown == count - 1) {
                        strcat(playerInfoText[2], " ");
                        StrcatIndCString(playerInfoText[2], kGameStrList, kStrAnd);
                        strcat(playerInfoText[2], " ");
                    }
                }
            }
            type = 0;
            for (i = 0; i < kMaxRanks; i++) {
                if (rankData[i].active != 0 && rankData[i].loaded != 0 &&
                    strlen(rankData[i].name) != 0 && rankShown[i] == 0) {
                    if (rankData[i].priority > highest || type == 0)
                        highest = rankData[i].priority;
                    type++;
                }
            }
        } while (type > 0);

        if (shown == 0)
            len = strlen(playerInfoText[2]);
        else
            len = -1;

        for (i = 0; i < kMaxOutfits; i++) {
            if (outfitQty[i] > 0 && lcOutfitName[i][0] != 0 &&
                (outfitSystem[i].flags & kOutfShowInRanks) != 0) {
                if (outfitQty[i] == 1) {
                    c = tolower(lcOutfitName[i][1]);
                    if (c == 'a' || c == 'e' || c == 'i' || c == 'o' || c == 'u')
                        StrcatIndCString(playerInfoText[2], kGameStrList, kStrAn);
                    else
                        StrcatIndCString(playerInfoText[2], kGameStrList, kStrA);
                } else if (outfitQty[i] == 2) {
                    StrcatNumberWord(playerInfoText[2], 2);
                } else if (outfitQty[i] == 3) {
                    StrcatNumberWord(playerInfoText[2], 3);
                } else if (outfitQty[i] > 3) {
                    NumToString(outfitQty[i], str);
                    PtoCstr(str);
                    strcat(playerInfoText[2], (char *)str);
                }
                strcat(playerInfoText[2], " ");
                if (outfitQty[i] <= 3 && len > 0)
                    playerInfoText[2][len] = toupper(playerInfoText[2][len]);
                len = -1;
                if (outfitQty[i] > 1)
                    pstrcpy(str, lcPluralOutfitName[i]);
                else
                    pstrcpy(str, lcOutfitName[i]);
                PtoCstr(str);
                strcat(playerInfoText[2], (char *)str);
                shown++;
                if (shown <= count - 1)
                    strcat(playerInfoText[2], ", ");
            }
        }
        strcat(playerInfoText[2], "\r");
    }
}

/* empty on Windows */
// FUNCTION: EVNOVA 0x0049d630
void FrameDefaultButton(DialogPtr dlg, short itemNo)
{
}

/* the price at a port: lower where the port's technology is above the item's, rounded */
// FUNCTION: EVNOVA 0x0049d640
int32_t ApplyPriceAndTechnologyFlux(int32_t cost, float multiplier, short itemTech, short portTech)
{
    int32_t price;

    if (cost <= 0)
        return 0;

    price = cost;
    if (itemTech <= 5 && portTech <= 5 && itemTech < portTech && price >= 100)
        price *= (100 - (portTech - itemTech) * 3) * kPortPriceScale;

    price *= multiplier;

    if (price > 100000) {
        price /= 1000;
        price *= 1000;
    } else if (price > 10000) {
        price /= 100;
        price *= 100;
    } else if (price > 100) {
        price /= 10;
        price *= 10;
    }

    if (cost > 0 && price <= 0)
        price = 1;

    return price;
}

// FUNCTION: EVNOVA 0x0049d7a0
void HideTheMenuBar(void)
{
}

// FUNCTION: EVNOVA 0x0049d7b0
void ShowTheMenuBar(void)
{
}

#define hintsLoop      2
#define loopTimeBase   1
#define VideoMediaType 0x76696465   /* 'vide' */

// FUNCTION: EVNOVA 0x0049d7c0
void StartLoopingMovie(const unsigned char *name, void *window, Rect *box)
{
    short err;
    CGrafPtr port;
    void *timeBase;
    int32_t flags;
    char nameBuf[256];
    char pathBuf[256];
    FSSpec spec;
    short movieResId = 0;
    DialogPtr dialog = (DialogPtr)window;

    if (settings.noMovies != 0)
        return;
    if (loopingMovie != NULL)
        EndLoopingMovie();

    gMovieBox.left = box->left;
    gMovieBox.right = box->right;
    gMovieBox.top = box->top;
    gMovieBox.bottom = box->bottom;
    port = dialog->gwc.world;
    QTNewGWorldFromPtr(&gMovieBoxGWorld, k16LE555PixelFormat, &gMovieBox, 0, 0, 0, /* F33.03 */
                       port->pix.image.ImagePtr + box->top * port->pix.image.RowBytes
                           + box->left * (CurrentGrafPort->pix.pixelSize / 8),
                       port->pix.image.RowBytes);

    PStr2CStr(nameBuf, name);
    sprintf(pathBuf, "9:Nova Plug-ins:%s", nameBuf);
    CE_ExpandPlugInsPath(pathBuf, pathBuf); /* F07.01 */
    CStr2PStr(pathBuf, pathBuf);
    err = FSMakeFSSpec(0, 0, (StringPtr)pathBuf, &spec);
    if (err == noErr)
        err = OpenMovieFile(&spec, &loopingMovieResRefNum, fsRdPerm);
    if (err != noErr) {
        PStr2CStr(nameBuf, name);
        sprintf(pathBuf, "9:Nova Files:%s", nameBuf);
        CE_ExpandFilesPath(pathBuf, pathBuf); /* F07.02 */
        CStr2PStr(pathBuf, pathBuf);
        err = FSMakeFSSpec(0, 0, (StringPtr)pathBuf, &spec);
        if (err == noErr)
            err = OpenMovieFile(&spec, &loopingMovieResRefNum, fsRdPerm);
        if (err != noErr)
            return;
    }
    err = NewMovieFromFile(&loopingMovie, loopingMovieResRefNum, &movieResId, NULL, newMovieActive, NULL);
    CloseMovieFile(loopingMovieResRefNum);
    if (err != noErr) {
        loopingMovie = NULL;
        return;
    }

    SetMovieGWorld(loopingMovie, gMovieBoxGWorld, 0);
    SetMovieBox(loopingMovie, &gMovieBox);
    SetMoviePlayHints(loopingMovie, hintsLoop, hintsLoop);
    timeBase = GetMovieTimeBase(loopingMovie);
    flags = GetTimeBaseFlags(timeBase);
    flags |= loopTimeBase;
    SetTimeBaseFlags(timeBase, flags);
    GoToBeginningOfMovie(loopingMovie);
    SetMovieRate(loopingMovie, 0x10000);
    StartMovie(loopingMovie);
}

/* to be called often while such a movie runs */
// FUNCTION: EVNOVA 0x0049da80
void LoopingMovieIdle(void)
{
    if (loopingMovie != NULL) {
        /* takes back the redraw that the dialog loop asks for every 15 ticks, to blink a text cursor */
        shipyardDialog->needsUpdate = 0; /* F33.04 */
        MoviesTask(loopingMovie, 0);
        UpdateDialogWindow(0);
        ScreenEndScene();
    }
}

// FUNCTION: EVNOVA 0x0049dab0
void EndLoopingMovie(void)
{
    if (loopingMovie != NULL) {
        DisposeMovie(loopingMovie);
        loopingMovie = NULL;
        QTDisposeGWorld(gMovieBoxGWorld);
        gMovieBoxGWorld = NULL;
    }
}

// FUNCTION: EVNOVA 0x0049daf0
OSErr IntroMovieIdleProc(void *track, int32_t refCon)
{
    ScreenEndScene();
    return 0;
}

// FUNCTION: EVNOVA 0x0049db00
void PlayQTMovie(unsigned char *name, unsigned char doubled, unsigned char fade)
{
    char nameBuf[256];
    short dw;
    short dh;
    short w;
    short h;
    FSSpec spec;
    Rect box;
    Rect r;
    Rect scaled;
    Movie movie;
    short fileRef;
    short movieResId;
    Rect screen;
    char pathBuf[2048];
    void *track;
    CGrafPtr port;
    float ratio;
    OSErr err;

    if (settings.noMovies != 0)
        return;
    PStr2CStr(nameBuf, name);
    sprintf(pathBuf, "9:Nova Plug-ins:%s", nameBuf);
    CE_ExpandPlugInsPath(pathBuf, pathBuf); /* F07.03 */
    CStr2PStr(pathBuf, pathBuf);
    err = FSMakeFSSpec(0, 0, (StringPtr)pathBuf, &spec);
    if (err == noErr)
        err = OpenMovieFile(&spec, &fileRef, fsRdPerm);
    if (err != noErr) {
        PStr2CStr(nameBuf, name);
        sprintf(pathBuf, "9:Nova Files:%s", nameBuf);
        CE_ExpandFilesPath(pathBuf, pathBuf); /* F07.04 */
        CStr2PStr(pathBuf, pathBuf);
        err = FSMakeFSSpec(0, 0, (StringPtr)pathBuf, &spec);
        if (err == noErr)
            err = OpenMovieFile(&spec, &fileRef, fsRdPerm);
        if (err != noErr)
            return;
    }
    /* BUG: the result is not kept, so the test below reads the open's */
    movieResId = 0;
    NewMovieFromFile(&movie, fileRef, &movieResId, NULL, newMovieActive, NULL);
    CloseMovieFile(fileRef);
    if (err != noErr)
        return;

    if (fade != 0) {
        FadeScreenOut();
        HideTheCursor();
    }
    GetMovieBox(movie, &gMovieBox);
    box.left = gMovieBox.left;
    box.top = gMovieBox.top;
    box.right = gMovieBox.right;
    box.bottom = gMovieBox.bottom;
    OffsetRect(&box, -box.left, -box.top);
    if (doubled != 0) {
        scaled.left = 0;
        scaled.top = 0;
        scaled.right = (box.right - box.left) * 2;
        scaled.bottom = (box.bottom - box.top) * 2;
        scaled.right++;
        scaled.bottom++;
        OffsetRect(&scaled, -scaled.left, -scaled.top);
        box = scaled;
    }
    gMovieBox.left = box.left;
    gMovieBox.top = box.top;
    gMovieBox.right = box.right;
    gMovieBox.bottom = box.bottom;
    SetMovieBox(movie, &gMovieBox);

    if (fade != 0)
        r = *GetCWindowPortRect(gWind);
    else
        r = box;
    screen.top = 0;
    screen.left = 0;
    screen.bottom = ScreenHeight;
    screen.right = ScreenWidth;
    CenterRect(&box, &screen);
    gMovieBox.left = box.left;
    gMovieBox.top = box.top;
    gMovieBox.right = box.right;
    gMovieBox.bottom = box.bottom;
    SetMovieBox(movie, &gMovieBox);
    port = GetCWindowGrafPort(gWind);
    QTNewGWorldFromPtr(&gMovieBoxGWorld, k16LE555PixelFormat, &gMovieBox, 0, 0, 0,
                       port->pix.image.ImagePtr + box.top * port->pix.image.RowBytes
                           + (port->pix.pixelSize >> 3) * box.left,
                       port->pix.image.RowBytes);
    SetMovieGWorld(movie, gMovieBoxGWorld, 0);
    track = GetMovieIndTrackType(movie, 1, VideoMediaType, 1);
    SetTrackGWorld(track, gMovieBoxGWorld, 0, IntroMovieIdleProc, 0);
    w = ScreenWidth;
    h = ScreenHeight;
    dw = box.right - box.left;
    dh = box.bottom - box.top;
    /* BUG: both letterbox fits compute the new bottom from box.left, not box.top */
    if (dw > w) {
        ratio = (float)w / (float)dw;
        box.right = box.left + dw * ratio;
        box.bottom = box.left + dh * ratio;
    }
    dw = box.right - box.left;
    dh = box.bottom - box.top;
    if (dh > h) {
        ratio = (float)h / (float)dh;
        box.right = box.left + dw * ratio;
        box.bottom = box.left + dh * ratio;
    }
    InsetRect(&box, -1, -1);
    FrameRect(&box);

    GoToBeginningOfMovie(movie);
    LoadMovieIntoRam(movie, 0, GetMovieDuration(movie), 0);
    if (fade != 0)
        FadeScreenIn();
    StartMovie(movie);
    while (!IsMovieDone(movie)) {
        MoviesTask(movie, 0);
        KeyboardKbhit();
        if (MouseReadButtons() || KeyboardIsPressed(SC_SPACE) || KeyboardIsPressed(SC_RETURN)
            || KeyboardIsPressed(SC_KEYPADENTER)) {
            FlushEvents(kClickAndKeyEvents, 0);
            break;
        }
        LastTick = ReadTick();
        WaitTicks(2);
    }
    StopMovie(movie);
    if (fade != 0) {
        FadeScreenOut();
        ShowTheCursor();
    }
    DisposeMovie(movie);
    QTDisposeGWorld(gMovieBoxGWorld);
    gMovieBoxGWorld = NULL;
    SWSetPortToWindow(gSpriteWorld);
    RGBForeColor(blackColor);
    RedrawDialogs(1);
}

/* the movie that a description names, if any */
// FUNCTION: EVNOVA 0x0049e3c0
void PlayQTMovieFromDesc(short id)
{
    strcpy(descTextPtr, (char *)"");
    LoadDescription(descTextPtr, id);
    if (descMovieName[0] != 0)
        PlayQTMovie(descMovieName, descFlags & kDescMovieDoubled, descFlags & kDescMovieFade);
}

/* empty on Windows */
// FUNCTION: EVNOVA 0x0049e420
void InitAEVTHandlers(void)
{
}

#define kEscortMenuTextInset 7
#define kEscortMenuTextBase  40 /* of the first line */

// FUNCTION: EVNOVA 0x0049e430
void DrawEscortMenuInFrame(void)
{
    Rect bar;
    Rect box;
    Boolean present[kEscortTypes];
    Str255 str;
    short i;

    SWSetPortToFrame(floatingEscortMenuFrame);
    box = floatingEscortMenuFrame->frameRect;

    RGBForeColor(blackColor);
    PaintRect(&box);

    for (i = 0; i < kEscortTypes; i++)
        present[i] = 0;

    RGBForeColor(&floatingBorderColor);
    FrameRect(&box);

    RGBForeColor(whiteColor);
    TextFont(smallTextFont);
    TextSize(smallTextSize);

    GetIndString(str, kGameStrList, kStrEscortCommands);
    CE_SetPen((box.left + box.right) / 2 - StringWidth(str) / 2, CE_Scale(box.top + 15)); /* F12.68 */
    DrawString(str);

    for (i = 1; i < kMaxShips; i++) {
        if (!shipData[i].active)
            continue;
        if (shipData[i].parentShip != 0)
            continue;
        if (shipClass[shipData[i].type].escortType < 0 || shipClass[shipData[i].type].escortType > kEscortFreighter)
            continue;
        present[shipClass[shipData[i].type].escortType] = 1;
    }

    for (i = -1; i < kEscortTypes; i++) {
        if (selEscortGroup == i) {
            bar.left = box.left + kEscortMenuBarInset;
            bar.right = box.right - kEscortMenuBarInset;
            bar.top = box.top + kEscortMenuBarTop + (i + 1) * kEscortMenuStepHigh;
            bar.bottom = box.top + kEscortMenuBarBottom + (i + 1) * kEscortMenuStepHigh;
            RGBForeColor(&escortMenuColor);
            bar.top = CE_Scale(bar.top); /* F12.71 */
            bar.bottom = CE_Scale(bar.bottom);
            PaintRect(&bar);
        }

        if (i == -1)
            RGBForeColor(whiteColor);
        else if (present[i] != 0)
            RGBForeColor(whiteColor);
        else
            RGBForeColor(&rgbDarkGrey);

        CE_SetPen(box.left + kEscortMenuTextInset, /* F12.69 */
                  CE_Scale(box.top + kEscortMenuTextBase + (i + 1) * kEscortMenuStepHigh));
        NumToString(i + 2, str);
        DrawString(str);
        DrawString("\p) ");

        if (i == -1)
            DrawIndString(kGameStrList, kStrMenuAllShips);
        else if (i == kEscortFighter)
            DrawIndString(kGameStrList, kStrMenuFighters);
        else if (i == kEscortMediumShip)
            DrawIndString(kGameStrList, kStrMenuMediumShips);
        else if (i == kEscortWarship)
            DrawIndString(kGameStrList, kStrMenuWarships);
        else if (i == kEscortFreighter)
            DrawIndString(kGameStrList, kStrMenuFreighters);

        if (i != -1 && present[i] != 0) {
            strcpy((char *)str, "");
            if (playerEscortOrders[i] == kOrderDefend)
                GetIndString(str, kGameStrList, kStrMenuDefend);
            else if (playerEscortOrders[i] == kOrderAttack)
                GetIndString(str, kGameStrList, kStrMenuAttack);
            else if (playerEscortOrders[i] == kOrderHold)
                GetIndString(str, kGameStrList, kStrMenuHoldPosition);
            else if (playerEscortOrders[i] == kOrderRegroup)
                GetIndString(str, kGameStrList, kStrMenuReturnToHangar);
            else
                GetIndString(str, kGameStrList, kStrMenuFormation);
            RGBForeColor(whiteColor);
            CE_SetPen(box.right - StringWidth(str) - kEscortMenuTextInset, /* F12.70 */
                      CE_Scale(box.top + kEscortMenuTextBase + (i + 1) * kEscortMenuStepHigh));
            DrawString(str);
        }
    }

    RGBForeColor(blackColor);
    SWSetPortToWindow(gSpriteWorld);
}

#define kEscortMenuFadeFrames 32

// FUNCTION: EVNOVA 0x0049e8d0
void ShowEscortMenu(void)
{
    escortMenuOnscreen = kEscortMenuFadeFrames;
    DrawEscortMenuInFrame();
}

#define kQtyDlogID 1003

#define kQtyOKItem     1
#define kQtyPromptItem 2
#define kQtyTextItem   3
#define kQtyCancelItem 4

// FUNCTION: EVNOVA 0x0049e8e0
int32_t DoQuantityDialog(int32_t maxCount, short mode)
{
    int32_t value;
    short itemHit;
    Handle item;
    short itemType;
    Str255 text;
    Str255 digits;
    Rect box;
    Boolean done;
    Boolean allDigits;
    short i;
    short destIdx;
    int32_t result;

    qtyDialog = NULL;
    qtyDialog = GetNewDialog(kQtyDlogID, NULL, NULL);
    if (qtyDialog == NULL)
        return 0;

    CenterWindow(FrontWindow(qtyDialog), gWind);
    ShowMacWindow(FrontWindow(qtyDialog));
    SelectWindow(FrontWindow(qtyDialog));
    SetDialogGWorld(qtyDialog);
    FrameDefaultButton(qtyDialog, kQtyOKItem);
    SelectDialogItemText(qtyDialog, kQtyTextItem, 0, 0x7fff);

    GetDialogItem(qtyDialog, kQtyOKItem, &itemType, &item, &box);
    if (mode == kQtySell)
        SetControlTitle((ControlRef)item, buttonLabel[kSellButtonLabel]);
    else if (mode == kQtyBet)
        SetControlTitle((ControlRef)item, buttonLabel[kBetButtonLabel]);
    else
        SetControlTitle((ControlRef)item, buttonLabel[kBuyButtonLabel]);
    if (mode == kQtyBet)
        GetIndString(text, kGameStrList, kStrAmountToBet);
    else
        GetIndString(text, kGameStrList, kStrEnterQuantity);

    GetDialogItem(qtyDialog, kQtyPromptItem, &itemType, &item, &box);
    SetDialogItemText(item, text);

    GetDialogItem(qtyDialog, kQtyTextItem, &itemType, &item, &box);
    NumToString(maxCount, text);
    SetDialogItemText(item, text);

    done = 0;
    result = 0;
    do {
        ModalDialog(0, &itemHit);
        if (itemHit == kQtyCancelItem) {
            done = 1;
        } else if (itemHit == kQtyOKItem) {
            GetDialogItem(qtyDialog, kQtyTextItem, &itemType, &item, &box);
            GetDialogItemText(item, text);
            if (text[0] != 0) {
                allDigits = 1;
                digits[0] = 0;
                destIdx = 1;
                for (i = 0; i < text[0]; i++) {
                    if (text[i + 1] >= '0' && text[i + 1] <= '9') {
                        digits[0]++;
                        digits[destIdx] = text[i + 1];
                        destIdx++;
                    } else {
                        allDigits = 0;
                    }
                }
                if (allDigits) {
                    StringToNum(text, &value);
                    if (value >= 0 && value <= maxCount) {
                        result = value;
                        done = 1;
                    } else {
                        SysBeep(0);
                        if (value < 0)
                            NumToString(0, text);
                        else
                            NumToString(maxCount, text);
                        SetDialogItemText(item, text);
                        SelectDialogItemText(qtyDialog, kQtyTextItem, 0, 0x7fff);
                    }
                } else {
                    SysBeep(0);
                    SetDialogItemText(item, digits);
                    SelectDialogItemText(qtyDialog, kQtyTextItem, 0, 0x7fff);
                }
            } else {
                SysBeep(0);
                SetDialogItemText(item, (const unsigned char *)"\p");
                SelectDialogItemText(qtyDialog, kQtyTextItem, 0, 0x7fff);
            }
        }
    } while (!done);

    DisposeDialogNoFlash(qtyDialog);
    qtyDialog = NULL;
    return result;
}

// FUNCTION: EVNOVA 0x0049ed00
void SetupDialogs(void)
{
    Rect r;
    short i;

    alertDialog = NULL;
    depthDialog = NULL;
    loadingDialog = NULL;
    tradeDialog = NULL;
    portDialog = NULL;
    outfitDialog = NULL;
    outfitDescDialog = NULL;
    shipyardDialog = NULL;
    shipDescDialog = NULL;
    infoDialog = NULL;
    missionDialog = NULL;
    barDialog = NULL;
    raceDialog = NULL;
    newsDialog = NULL;
    commDialog = NULL;
    haggleDialog = NULL;
    plunderDialog = NULL;
    mapDialog = NULL;
    captureDialog = NULL;
    for (i = 0; i < kPictCacheSlots; i++) {
        iconCache[i].picID = -1;
        iconCache[i].stamp = 0;
    }
    nagCount = 0;
    SetRect(&r, 0, 0, ceGridThumbSize * kPictCacheSlots, ceGridThumbSize); /* F12.72 */
    CreateGWorldContainer(&iconsPort, kOffscreenDevice, 0, &r);
}

// FUNCTION: EVNOVA 0x0049eec0
void DisposeDialogs(void)
{
    if (iconsPort.world != NULL)
        DisposeGWorldContainer(&iconsPort);
}

/* stands for the empty initialiser the C++ compiler makes for this file */
// FUNCTION: EVNOVA 0x0049eee0
void CrtInitHook5(void)
{
}
