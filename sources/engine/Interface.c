/* the landing screen and its shops, the alerts, long texts, the player's record, movies, the escort menu.
   What stands where, in the order of the file:
   the commodity exchange                          DoTradeDialog to TradeDialogUpdate
   the outfitter                                   DoOutfitDialog to CanBuyOutfitItem
   the landing screen                              DoPortDialog, PortFilter, PortDialogUpdate
   the shipyard                                    DoShipyardDialog to ShipyardDialogUpdate
   a ship's description                            DoShipyardDescription to ShipDescDialogUpdate
   all of them                                     UpdateAllPortDialogs; IterateInGameEventLoop lets a dialog run
   alerts, a line of text asked for                EVNoteAlert, EVYesNoDialog, EVTextInputDialog
   to and from other programs                      SwitchedIn, SwitchedOut
   a captured ship                                 DoCapturedShipAssignmentDialog to CapturedAssignmentDialogUpdate
   a long text                                     ShowTextDialog
   what the player can buy; the grid of pictures   CalcShipCanBuy, SetupListRects
   its scrolling                                   ScrollDialogText to TextDialogUpdate
   the player's record                             DoPlayerInfoDialog to SetupPlayerInfoText
   prices at a port                                ApplyPriceAndTechnologyFlux
   movies                                          StartLoopingMovie to PlayQTMovieFromDesc
   the escort menu                                 DrawEscortMenuInFrame, ShowEscortMenu
   how many                                        DoQuantityDialog */
#include "piratedcodes.h"
#include "dialogs.h"
#include "game.h"
#include "stellar.h"
#include "crashlog.h"
#include "gameutil.h"
#include "missions.h"
#include "player.h"
#include "ships.h"
#include "sound.h"
#include "ai.h"
#include "space.h"
#include "MoreFilesX.h"

#define kMenuIconSize       32
#define kDoubleClickTicks   15
#define kMissionOfferSpread 30
#define kQuitQuestion       10  /* of STR# 140 */
#define kMaxIconLoads       3   /* an update; another one follows */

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
unsigned long lastClickTime;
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
unsigned long lastTextScrollTime;
unsigned long ambientNoiseDelay;
GWorldContainer iconsPort;
GWorldContainer planetPicContainer;
char playerInfoText[kInfoTexts][4096];
AEEventHandlerUPP OAPPHandlerUPP;
AEEventHandlerUPP ODOCHandlerUPP;
AEEventHandlerUPP PDOCHandlerUPP;
AEEventHandlerUPP QUITHandlerUPP;
AEEventHandlerUPP PREFHandlerUPP;
short nagCount;
short previewPicID;
RGBColor shopGridColor[2];

#define kTradeDlogID   1001
#define kTradePictID   8510
#define kMaxTradeQty   32000
#define kTradeLot      10  /* tons a click, the option key asks */
#define kMinTradePrice 5

#define kTradeMapItem         2
#define kTradeHoldsItem       3
#define kTradeFirstRowItem    4
#define kTradeLastRowItem     11
#define kTradeCargoItem       12
#define kTradeNewsItem        15  /* the disasters' prices; hit when a mission offer falls due */
#define kTradePlayerInfoItem  16
#define kTradeMissionInfoItem 17

/* the six commodities, then the junk sold here and the junk bought here */
#define kTradeRows    8
#define kLastTradeRow 7

/* the low price is the base divided by it, the high one multiplied */
#define kPriceSpread          1.25
#define kPriceSpreadUnliked   1.1
#define kPriceSpreadDominated 1.5

// i386 0x0005dbe1 ppc 0x000657f4
void DoTradeDialog(void)
{
    short i;
    short savedStellar;
    short savedTargetKind;
    short itemHit;
    short itemType;
    Handle item;
    Rect box;
    short mods;
    double mult;
    short j;
    short space;
    short maxSell;
    long afford;
    long qty;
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
    missionOfferTime = TickCount() + Rand(kMissionOfferSpread) + kMissionOfferSpread;
    tradeDialog = NULL;
    tradeDialog = GetNewDialog(kTradeDlogID, NULL, (WindowRef)-1L);
    if (tradeDialog == NULL)
        return;
    tradeBackgroundPic = GetPicture(kTradePictID);
    CenterWindow(GetDialogWindow(tradeDialog), GetDialogWindow(portDialog));
    selTradeItem = kLastTradeRow;
    TradeDialogTabKey(0);
    ShowWindowNoFlash(GetDialogWindow(tradeDialog));
    SetPort(GetDialogPort(tradeDialog));
    TradeDialogUpdate();
    SelectWindow(GetDialogWindow(tradeDialog));
    BringToFront(GetDialogWindow(tradeDialog));
    OfferMissionFromPort(kTradeVenue);
    InvalWindowRect(GetDialogWindow(tradeDialog), GetDialogPortRect(tradeDialog));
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
            SetPort(GetDialogPort(tradeDialog));
            InvalWindowRect(GetDialogWindow(tradeDialog), GetDialogPortRect(tradeDialog));
        }
        if (itemHit == kTradePlayerInfoItem) {
            DoPlayerInfoDialog();
            UpdateAllPortDialogs();
            SetPort(GetDialogPort(tradeDialog));
            InvalWindowRect(GetDialogWindow(tradeDialog), GetDialogPortRect(tradeDialog));
        }
        if (itemHit == kTradeMissionInfoItem) {
            CountListedMissions(qty, i);
            if (qty > 0) {
                DoMissionInfoDialog();
                SetPort(GetDialogPort(portDialog));
                /* BUG: invalidates the trade window by the port dialog's bounds */
                InvalWindowRect(GetDialogWindow(tradeDialog), GetDialogPortRect(portDialog));
                UpdateAllPortDialogs();
                SetPort(GetDialogPort(tradeDialog));
                InvalWindowRect(GetDialogWindow(tradeDialog), GetDialogPortRect(tradeDialog));
            }
        }
        if (itemHit == kTradeBuyItem) {
            InvalDialogItem(tradeDialog, kTradeBuyItem);
            InvalDialogItem(tradeDialog, kTradeSellItem);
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
                InvalDialogItem(tradeDialog, selTradeItem + kTradeFirstRowItem);
                statusRedraw[kRedrawCargo] = 1;
                DrawStatus();
                SetPort(GetDialogPort(tradeDialog));
            }
            InvalWindowRect(GetDialogWindow(tradeDialog), GetDialogPortRect(tradeDialog));
        }
        if (itemHit == kTradeSellItem) {
            InvalDialogItem(tradeDialog, kTradeBuyItem);
            InvalDialogItem(tradeDialog, kTradeSellItem);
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
                InvalDialogItem(tradeDialog, selTradeItem + kTradeFirstRowItem);
                statusRedraw[kRedrawCargo] = 1;
                DrawStatus();
                SetPort(GetDialogPort(tradeDialog));
            }
            InvalWindowRect(GetDialogWindow(tradeDialog), GetDialogPortRect(tradeDialog));
        }
        if (itemHit == kTradeNewsItem) {
            if (OfferMissionFromPort(kTradeVenue)) {
                SetPort(GetDialogPort(portDialog));
                UpdateAllPortDialogs();
            }
        }
    } while (!done);
    DisposeDialogNoFlash(tradeDialog);
    tradeDialog = NULL;
    if (tradeBackgroundPic != NULL) {
        ReleaseResource((Handle)tradeBackgroundPic);
        tradeBackgroundPic = NULL;
    }
    RefreshSAT();
    shipData->targetStellar = savedStellar;
    shipData->navTargetKind = savedTargetKind;
    statusRedraw[kRedrawNav] = 1;
    ResetMissionOfferVenue();
}

// i386 0x0004e092 ppc 0x00056d08
pascal Boolean TradeFilter(long unused, EventRecord *ev, short *itemHit)
{
    Rect box;
    short itemType;
    Point where;
    Point mouse;
    Handle item;
    short j;
    short last;
    short i;
    short key;
    short button;

    SetPort(GetDialogPort(tradeDialog));
    if (absquatulateStr[0] != 0) {
        ev->what = mouseDown;
        *itemHit = kTradeDoneItem;
        return 1;
    }
    if (ev->what == keyDown || ev->what == autoKey) {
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
        key = (ev->message & keyCodeMask) >> 8;
        if (ev->what == keyDown) {
            if (IsDoneKey(key)) {
                ev->what = mouseDown;
                *itemHit = kTradeDoneItem;
                return 1;
            }
        }
        if (key == kTabKeyCode) {
            if ((ev->modifiers & shiftKey) != 0)
                TradeDialogTabKey(1);
            else
                TradeDialogTabKey(0);
        }
        if (key == kDownArrowKeyCode)
            TradeDialogTabKey(0);
        if (key == kUpArrowKeyCode)
            TradeDialogTabKey(1);
        if (key == kBKeyCode) {
            *itemHit = kTradeBuyItem;
            return 1;
        }
        if (key == kSKeyCode) {
            *itemHit = kTradeSellItem;
            return 1;
        }
    }
    if (ev->what == mouseDown) {
        SetPort(GetDialogPort(tradeDialog));
        where = ev->where;
        GlobalToLocal(&where);
        for (i = kTradeFirstRowItem; i <= kTradeLastRowItem; i++) {
            GetDialogItem(tradeDialog, i, &itemType, &item, &box);
            if (PtInRect(where, &box) &&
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
                        if (PtInRect(mouse, &box) &&
                            tradePrice[j] != 0) {
                            last = selTradeItem;
                            selTradeItem = j;
                            break;
                        }
                    }
                }
                SetPort(GetDialogPort(tradeDialog));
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
    if (TickCount() >= missionOfferTime) {
        *itemHit = kTradeNewsItem;
        missionOfferTime = TickCount() + Rand(kMissionOfferSpread) + kMissionOfferSpread;
        return 1;
    }
    if (ev->what == updateEvt) {
        BeginUpdate(GetDialogWindow(tradeDialog));
        TradeDialogUpdate();
        EndUpdate(GetDialogWindow(tradeDialog));
        return 0;
    }
    return 0;
}

/* the next commodity, or the one before */
// i386 0x0004cd81 ppc 0x00055cc0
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
    InvalWindowRect(GetDialogWindow(tradeDialog), &bounds);
}

// i386 0x0004ceea ppc 0x00055e5c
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
    ForeColor(blackColor);
    PaintDialogBackground(tradeDialog, tradeBackgroundPic);

    ForeColor(blackColor);
    TextFont(smallTextFont);
    TextSize(smallTextSize);
    GetDialogItem(tradeDialog, kTradeHoldsItem, &itemType, &item, &box);
    if (RectInRgn(&box, GetWindowVisRgn(GetDialogWindow(tradeDialog)))) {
        RGBForeColor(&rgbDarkGrey);
        FrameRect(&box);
        RGBForeColor(&rgbLightGrey);
        MoveTo(box.left + 7, box.top + 12);
        DrawIndString(kGameStrList, kStrCommodity);
        MoveTo(box.right - 123, box.top + 12);
        if (TotalFleetHolds() > ShipTotalHolds())
            DrawIndString(kGameStrList, kStrInFleet);
        else
            DrawIndString(kGameStrList, kStrInHold);
        MoveTo(box.right - 70, box.top + 12);
        DrawIndString(kGameStrList, kStrPrice);
        ForeColor(blackColor);
    }

    for (i = 0; i <= kLastTradeRow; i++) {
        GetDialogItem(tradeDialog, i + kTradeFirstRowItem, &itemType, &item, &box);
        if (RectInRgn(&box, GetWindowVisRgn(GetDialogWindow(tradeDialog)))) {
            insetBox = box;
            InsetRect(&insetBox, 1, 1);
            if (i == selTradeItem)
                RGBForeColor((RGBColor *)&ldefColors[2]);
            else
                RGBForeColor((RGBColor *)&ldefColors[1]);
            PaintRect(&insetBox);
            ForeColor(blackColor);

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
                    MoveTo(box.left + 7, box.top + 10);
                    DrawString(cargoName[i]);
                    if (shipData->cargo[i] > 0) {
                        NumToString(shipData->cargo[i], (StringPtr)text);
                        MoveTo(box.right - (StringWidth((StringPtr)text) + 110), box.top + 10);
                        DrawString((StringPtr)text);
                    }
                } else if (junkType[i - kFirstJunkItem] != -1) {
                    MoveTo(box.left + 6, box.top + 10);
                    DrawString(junkData[junkType[i - kFirstJunkItem]].name);
                    if (junkData[junkType[i - kFirstJunkItem]].held > 0) {
                        NumToString(junkData[junkType[i - kFirstJunkItem]].held, (StringPtr)text);
                        MoveTo(box.right - (StringWidth((StringPtr)text) + 110), box.top + 10);
                        DrawString((StringPtr)text);
                    }
                }

                MoveTo(box.right - 70, box.top + 10);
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
                MoveTo(box.right - (StringWidth((StringPtr)text) + 10), box.top + 10);
                DrawString((StringPtr)text);
            }
            ForeColor(blackColor);
        }
    }

    GetDialogItem(tradeDialog, kTradeCargoItem, &itemType, &item, &box);
    if (RectInRgn(&box, GetWindowVisRgn(GetDialogWindow(tradeDialog)))) {
        ForeColor(blackColor);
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
        ForeColor(blackColor);
    }
    DrawTradeButtons(-1);

    GetDialogItem(tradeDialog, kTradeNewsItem, &itemType, &item, &box);
    if (RectInRgn(&box, GetWindowVisRgn(GetDialogWindow(tradeDialog)))) {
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
                ForeColor(blackColor);
                TextFont(smallTextFont);
                TextSize(smallTextSize);
                TETextBox(message, strlen(message), &box, 0);
                InvertRect(&box);
                break;
            }
        }
    }

    SWSetPortToWindow(gSpriteWorld);
    SetPort(GetDialogPort(tradeDialog));
    ForeColor(blackColor);
    CopyLoadPortToDialog(tradeDialog, GetWindowVisRgn(GetDialogWindow(tradeDialog)));
}

#define kStellarBackdropPictID 8500

/* loads the pictures of the landing screen */
// i386 0x0004e5c7 ppc 0x000571c0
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
        CreateGWorldContainer(&planetPicContainer, GetMainDevice(), gSpriteWorld->pixelDepth, &rect);
        if (planetPicContainer.world != NULL) {
            SetGWorldContainer(&planetPicContainer);
            ForeColor(blackColor);
            PaintRect(&planetPicContainer.bounds);
            DrawPicHandle(pic, &planetPicContainer.bounds);
            ReleaseResource((Handle)pic);
            UnsetGWorldContainer(&planetPicContainer);
        }
    }
}

/* the outfit dialog's items; the grid is kGridItem */
#define kOutfitMapItem         2
#define kOutfitDescItem        6
#define kOutfitPictItem        8
#define kOutfitOfferItem       8  /* a mission offer falls due */
#define kOutfitPricesItem      9
#define kOutfitMissionInfoItem 13

#define kOutfitDlogID 1002
#define kOutfitPictID 8502

// i386 0x0005bacf ppc 0x00063b20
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
    long cost;
    long qtyLimit;
    long mass;
    long freeMass;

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
    missionOfferTime = TickCount() + Rand(kMissionOfferSpread) + kMissionOfferSpread;
    outfitDialog = NULL;
    outfitDialog = GetNewDialog(kOutfitDlogID, NULL, (WindowRef)-1L);
    if (outfitDialog == NULL)
        return;
    outfitBackgroundPic = GetPicture(kOutfitPictID);
    CenterWindow(GetDialogWindow(outfitDialog), GetDialogWindow(portDialog));
    GetDialogItem(outfitDialog, kGridItem, &itemType, &item, &box);
    SetupListRects(&box);
    strncpy(dialogDescTextPtr, "", 3);
    ShowWindowNoFlash(GetDialogWindow(outfitDialog));
    SetPort(GetDialogPort(outfitDialog));
    FlushEvents(everyEvent - diskMask, 0);
    ForeColor(blackColor);
    OutfitDialogUpdate();
    SelectWindow(GetDialogWindow(outfitDialog));
    BringToFront(GetDialogWindow(outfitDialog));
    OfferMissionFromPort(kOutfitVenue);
    InvalWindowRect(GetDialogWindow(outfitDialog), GetDialogPortRect(outfitDialog));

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
            SetPort(GetDialogPort(portDialog));
            InvalWindowRect(GetDialogWindow(portDialog), GetDialogPortRect(portDialog));
            UpdateAllPortDialogs();
            SetPort(GetDialogPort(outfitDialog));
            InvalWindowRect(GetDialogWindow(outfitDialog), GetDialogPortRect(outfitDialog));
        }
        if (itemHit == kOutfitMissionInfoItem) {
            CountListedMissions(count, i);
            if (count > 0) {
                DoMissionInfoDialog();
                SetPort(GetDialogPort(portDialog));
                InvalWindowRect(GetDialogWindow(portDialog), GetDialogPortRect(portDialog));
                UpdateAllPortDialogs();
                SetPort(GetDialogPort(outfitDialog));
                InvalWindowRect(GetDialogWindow(portDialog), GetDialogPortRect(portDialog)); /* BUG: outfitDialog is meant */
            }
        }
        if (itemHit == kOutfitOfferItem) {
            if (OfferMissionFromPort(kOutfitVenue)) {
                SetPort(GetDialogPort(portDialog));
                UpdateAllPortDialogs();
                SetPort(GetDialogPort(outfitDialog));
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
                    InvalDialogItem(outfitDialog, kOutfitDescItem);
                    InvalDialogItem(outfitDialog, kOutfitPictItem);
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
                InvalDialogItem(outfitDialog, kOutfitSellItem);
                InvalDialogItem(outfitDialog, kGridItem);
                InvalDialogItem(outfitDialog, kOutfitBuyItem);
                InvalDialogItem(outfitDialog, kOutfitPricesItem);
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
                SetPort(GetDialogPort(outfitDialog));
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
                            InvalDialogItem(outfitDialog, kOutfitDescItem);
                            InvalDialogItem(outfitDialog, kOutfitPictItem);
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
            InvalDialogItem(outfitDialog, kOutfitSellItem);
            InvalDialogItem(outfitDialog, kGridItem);
            InvalDialogItem(outfitDialog, kOutfitBuyItem);
            InvalDialogItem(outfitDialog, kOutfitPricesItem);
            didOutfit = 1;
            statusRedraw[kRedrawCargo] = 1;
            DrawStatus();
            SetPort(GetDialogPort(outfitDialog));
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
            SetPort(GetDialogPort(outfitDialog));
            InvalDialogItem(outfitDialog, kOutfitSellItem);
            InvalDialogItem(outfitDialog, kOutfitBuyItem);
            InvalDialogItem(outfitDialog, kGridItem);
            InvalDialogItem(outfitDialog, kOutfitDescItem);
            InvalDialogItem(outfitDialog, kOutfitPictItem);
            InvalDialogItem(outfitDialog, kOutfitPricesItem);
            InvalDialogItem(outfitDialog, kOutfitScrollUpItem);
            InvalDialogItem(outfitDialog, kOutfitScrollDownItem);
            InvalDialogItem(outfitDialog, kOutfitMissionInfoItem);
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
                SetPort(GetDialogPort(outfitDialog));
                InvalDialogItem(outfitDialog, kOutfitSellItem);
                InvalDialogItem(outfitDialog, kOutfitBuyItem);
                InvalDialogItem(outfitDialog, kGridItem);
                InvalDialogItem(outfitDialog, kOutfitDescItem);
                InvalDialogItem(outfitDialog, kOutfitPictItem);
                InvalDialogItem(outfitDialog, kOutfitPricesItem);
                InvalDialogItem(outfitDialog, kOutfitScrollUpItem);
                InvalDialogItem(outfitDialog, kOutfitScrollDownItem);
                InvalDialogItem(outfitDialog, kOutfitMissionInfoItem);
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
        ReleaseResource((Handle)outfitBackgroundPic);
        outfitBackgroundPic = NULL;
    }
    if (previewPic != NULL) {
        HUnlock((Handle)previewPic);
        ReleaseResource((Handle)previewPic);
        previewPic = NULL;
    }
    SWSetPortToBackground(gSpriteWorld);
    SetSystemBackgroundColor();
    PaintRect(&gSpriteWorld->backFrameP->frameRect);
    ForeColor(blackColor);
    SWSetPortToWindow(gSpriteWorld);
    RefreshSAT();
    shipData->targetStellar = savedStellar;
    shipData->navTargetKind = savedTargetKind;
    statusRedraw[kRedrawNav] = 1;
    ResetMissionOfferVenue();
}

// i386 0x00058039 ppc 0x00060298
pascal Boolean OutfitFilter(long unused, EventRecord *ev, short *itemHit)
{
    Rect gridBox;
    Rect box;
    short itemType;
    Handle item;
    Point where;
    short c;
    short i;
    short n;
    short oldPos;
    short old;
    short row;

    if (absquatulateStr[0] != 0) {
        ev->what = mouseDown;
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
    if (ev->what == keyDown || ev->what == autoKey) {
        QuickKeyCheckHandler();
        if (QuickKeyCheck(keyPrefs.map) && mapDialog == NULL) {
            *itemHit = kOutfitMapItem;
            return 1;
        }
        if (QuickKeyCheck(keyPrefs.missions) && missionInfoDialog == NULL) {
            *itemHit = kOutfitMissionInfoItem;
            return 1;
        }
        c = (ev->message & keyCodeMask) >> 8;
        if (ev->what == keyDown && IsDoneKey(c)) {
            ev->what = mouseDown;
            *itemHit = kOutfitDoneItem;
            return 1;
        }
        if (c == kBKeyCode) {
            ev->what = mouseDown;
            *itemHit = kOutfitBuyItem;
            return 1;
        }
        if (c == kSKeyCode) {
            ev->what = mouseDown;
            *itemHit = kOutfitSellItem;
            return 1;
        }
        if (IsArrowKey(c) || c == kPageUpKeyCode || c == kPageDownKeyCode) {
            old = selOutfitItem;
            if (selOutfitListItem != -1) {
                n = 0;
                for (i = 0; i < kMaxOutfits; i++) {
                    if (dockedPortItems[i] != -1)
                        n++;
                }
                if (c == kRightArrowKeyCode) {
                    if (selOutfitListItem < kGridCells - 1) {
                        if (dockedPortItems[outfitScroll + selOutfitListItem
                                            + 1] != -1)
                            selOutfitListItem++;
                    } else if (outfitScroll < n - kGridCells) {
                        outfitScroll += kGridCols;
                        selOutfitListItem -= kGridCols - 1;
                    }
                } else if (c == kLeftArrowKeyCode) {
                    if (selOutfitListItem > 0) {
                        selOutfitListItem--;
                    } else if (outfitScroll > 0) {
                        outfitScroll -= kGridCols;
                        selOutfitListItem += kGridCols - 1;
                    }
                } else if (c == kUpArrowKeyCode || c == kPageUpKeyCode) {
                    if (selOutfitListItem >= kGridCols)
                        selOutfitListItem -= kGridCols;
                    else if (outfitScroll > 0)
                        outfitScroll -= kGridCols;
                } else if (c == kDownArrowKeyCode || c == kPageDownKeyCode) {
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
                if (c == kRightArrowKeyCode || c == kDownArrowKeyCode ||
                    c == kPageDownKeyCode)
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
                    InvalWindowRect(GetDialogWindow(outfitDialog), GetDialogPortRect(outfitDialog));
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
    if (ev->what == mouseDown) {
        SetPort(GetDialogPort(outfitDialog));
        InvalWindowRect(GetDialogWindow(outfitDialog), GetDialogPortRect(outfitDialog));
        where = ev->where;
        GlobalToLocal(&where);
        GetDialogItem(outfitDialog, kGridItem, &itemType, &item, &gridBox);
        if (PtInRect(where, &gridBox)) {
            /* BUG: the squares lie 83 by 54 apart: near an edge the click takes the one before */
            n = (where.h - gridBox.left) / kGridCellWide;
            row = (where.v - gridBox.top) / kGridCellHigh;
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
                    SetPort(GetDialogPort(outfitDialog));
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
    if (ev->what == updateEvt) {
        BeginUpdate(GetDialogWindow(outfitDialog));
        OutfitDialogUpdate();
        EndUpdate(GetDialogWindow(outfitDialog));
        return 1;
    }
    if (TickCount() >= missionOfferTime) {
        *itemHit = kOutfitOfferItem;
        missionOfferTime = TickCount() + Rand(kMissionOfferSpread) + kMissionOfferSpread;
        return 1;
    }
    return 0;
}

// i386 0x000572cb ppc 0x0005f680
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
    long cost;
    long mass;
    long needed;

    SetGWorldContainer(&loadPort);
    ForeColor(blackColor);
    PaintDialogBackground(outfitDialog, outfitBackgroundPic);
    ForeColor(blackColor);
    loaded = 0;
    GetDialogItem(outfitDialog, kGridItem, &itemType, &item, &box);
    if (RectInRgn(&box, GetWindowVisRgn(GetDialogWindow(outfitDialog)))) {
        TextFont(smallTextFont);
        TextSize(smallTextSize);
        ForeColor(blackColor);
        drawn = 0;
        for (i = outfitScroll; i < kMaxOutfits; i++) {
            if (drawn < kGridCells && (i >= 0 && dockedPortItems[i] != -1)) {
                if (loaded < kMaxIconLoads) {
                    if (i - outfitScroll >= 0 &&
                        i - outfitScroll < kGridCells) {
                        if (!RetrieveMenuIcon(dockedPortItems[i] + kOutfitPictBase,
                                            loadPort.world,
                                            &listPicScreenRect[i - outfitScroll]))
                            loaded++;
                    } else {
                        loaded++;
                    }
                } else {
                    InvalWindowRect(GetDialogWindow(outfitDialog), &box);
                    break;
                }
                if (shipSystems[dockedPortItems[i]] > 0) {
                    NumToString(shipSystems[dockedPortItems[i]], line1);
                    ForeColor(whiteColor);
                    MoveTo(listScreenRect[i - outfitScroll].right - (StringWidth(line1) + 3),
                           listScreenRect[i - outfitScroll].top + 12);
                    DrawString(line1);
                    ForeColor(blackColor);
                }
                if (cheatsActive) {
                    NumToString(dockedPortItems[i] + kFirstResourceID, line1);
                    ForeColor(whiteColor);
                    MoveTo((listScreenRect[i - outfitScroll].left
                               + listScreenRect[i - outfitScroll].right
                               - StringWidth(line1)) / 2,
                           listScreenRect[i - outfitScroll].top + 24);
                    DrawString(line1);
                    ForeColor(blackColor);
                }
                if (SplitTwoLineString(outfitShortNames[dockedPortItems[i]],
                                       line1, line2)) {
                    if (isalpha(line1[1]) || isdigit(line1[1]))
                        ForeColor(whiteColor);
                    else
                        RGBForeColor(&rgbLessDarkGrey);
                    MoveTo((listScreenRect[i - outfitScroll].left
                               + listScreenRect[i - outfitScroll].right) / 2
                               - StringWidth(line1) / 2,
                           listScreenRect[i - outfitScroll].bottom - 14);
                    DrawString(line1);
                    if (isalpha(line2[1]) || isdigit(line2[1]))
                        ForeColor(whiteColor);
                    else
                        RGBForeColor(&rgbLessDarkGrey);
                    MoveTo((listScreenRect[i - outfitScroll].left
                               + listScreenRect[i - outfitScroll].right) / 2
                               - StringWidth(line2) / 2,
                           listScreenRect[i - outfitScroll].bottom - 3);
                    DrawString(line2);
                    ForeColor(blackColor);
                } else {
                    MoveTo((listScreenRect[i - outfitScroll].left
                               + listScreenRect[i - outfitScroll].right) / 2
                               - StringWidth(line1) / 2,
                           listScreenRect[i - outfitScroll].bottom - 6);
                    ForeColor(whiteColor);
                    DrawString(line1);
                    ForeColor(blackColor);
                }
                RGBForeColor(&shopGridColor[1]);
                FrameRect(&listScreenRect[i - outfitScroll]);
                ForeColor(blackColor);
                drawn++;
            }
        }
        if (selOutfitListItem != -1) {
            RGBForeColor(&shopGridColor[0]);
            FrameRect(&listScreenRect[selOutfitListItem]);
            ForeColor(blackColor);
        }
    }
    if (selOutfitListItem != -1) {
        GetDialogItem(outfitDialog, kOutfitPictItem, &itemType, &item, &box);
        if (RectInRgn(&box, GetWindowVisRgn(GetDialogWindow(outfitDialog)))) {
            if (previewPicID != selOutfitItem + kOutfitPictBase) {
                if (previewPic != NULL) {
                    HUnlock((Handle)previewPic);
                    ReleaseResource((Handle)previewPic);
                    previewPic = NULL;
                }
                previewPicID = selOutfitItem + kOutfitPictBase;
                if (previewPicID >= kFirstResourceID) {
                    previewPic = GetPicture(previewPicID);
                    if (previewPic != NULL)
                        HLock((Handle)previewPic);
                }
            }
            if (previewPic != NULL) {
                ForeColor(blackColor);
                DrawPicHandle(previewPic, &box);
            } else {
                ForeColor(whiteColor);
                TextFont(smallTextFont);
                TextSize(smallTextSize);
                GetIndString(line1, kGameStrList, kStrNoPicture);
                DrawCenteredText(line1, box.left, box.right, (box.bottom + box.top) / 2 - 6);
                GetIndString(line1, kGameStrList, kStrAvailable);
                DrawCenteredText(line1, box.left, box.right, (box.bottom + box.top) / 2 + 6);
                ForeColor(blackColor);
            }
        }
        GetDialogItem(outfitDialog, kOutfitPricesItem, &itemType, &item, &box);
        if (RectInRgn(&box, GetWindowVisRgn(GetDialogWindow(outfitDialog)))) {
            TextFont(smallTextFont);
            TextSize(smallTextSize);
            ForeColor(whiteColor);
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
            ForeColor(blackColor);
        }
    }
    GetDialogItem(outfitDialog, kOutfitDescItem, &itemType, &item, &box);
    if (RectInRgn(&box, GetWindowVisRgn(GetDialogWindow(outfitDialog)))) {
        TextFont(smallTextFont);
        TextSize(smallTextSize);
        TETextBox(dialogDescTextPtr, strlen(dialogDescTextPtr), &box, 0);
        InvertRect(&box);
    }
    DrawOutfitButtons(-1);
    SWSetPortToWindow(gSpriteWorld);
    SetPort(GetDialogPort(outfitDialog));
    CopyLoadPortToDialog(outfitDialog, NULL);
    QDFlushPortBuffer(GetWindowGrafPort(GetDialogWindow(outfitDialog)), NULL);
}

#define kPortDlogID    1000
#define kShipBuyDays   4
#define kAllButtonsOff -8

#define kPortPlayerInfoItem  2
#define kPortMapItem         3
#define kPortNameItem        3
#define kPortPictItem        5
#define kPortDescItem        6
#define kPortMissionInfoItem 14
#define kPortOfferItem       15  /* a mission offer falls due */

#define SpobHasTrade(s)     ((s)->flags & kSpobTradeCenter)
#define SpobHasOutfitter(s) ((s)->flags & kSpobHasOutfitter)
#define SpobAmbientLoop(s)  ((s)->flags2 & kSpobLoopSound)

// i386 0x0004e7c4 ppc 0x00057448
Boolean CanBuyOutfitItem(short outfit)
{
    Boolean isCargo;
    Boolean isMap;
    short cargoDelta;
    long freeMass;
    long mass;
    long cost;
    Boolean can;
    Boolean isFakeID;
    Boolean avail;
    short i;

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

// i386 0x0005f911 ppc 0x000675a4
void DoPortDialog(SpobRecord *spob, short stellar)
{
    Boolean uninhabited;
    short i;
    short itemHit;
    short itemType;
    short savedStellar;
    short savedTargetKind;
    short n;
    short j;
    Boolean quit;
    Handle item;
    Rect box;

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
    portDialog = GetNewDialog(kPortDlogID, NULL, (WindowRef)-1L);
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
    CenterWindow(GetDialogWindow(portDialog), gWind);
    if (SpobUninhabited(dockedPort) != 0)
        canDoMissions = 0;
    else
        canDoMissions = 1;
    SetPort(GetDialogPort(portDialog));
    BackColor(blackColor);
    ShowWindowNoFlash(GetDialogWindow(portDialog));
    BackColor(whiteColor);
    SetPort(GetDialogPort(portDialog));
    FlushEvents(everyEvent - diskMask, 0);
    ForeColor(blackColor);
    InvalWindowRect(GetDialogWindow(portDialog), GetDialogPortRect(portDialog));
    PortDialogUpdate();
    SelectWindow(GetDialogWindow(portDialog));
    BringToFront(GetDialogWindow(portDialog));
    SWSetPortToWorkArea(gSpriteWorld);
    ForeColor(blackColor);
    PaintRect(&gSpriteWorld->workFrameP->frameRect);
    SWSetPortToWindow(gSpriteWorld);
    DrawStatusRadar(1);
    DrawStatusCargo();
    SetPort(GetDialogPort(portDialog));
    UpdateAllPortDialogs();
    MissionLandCheck();
    HandleStellarSystemVisibility();
    DrawStatusCargo();
    UpdateAllPortDialogs();
    missionsOutside = kPortVenue;
    offeringFromShip = 0;
    missionOfferTime = TickCount() + Rand(kMissionOfferSpread)
                       + kMissionOfferSpread;
    OfferMissionFromPort(kPortVenue);
    if (!useLegacyRenderingPipeline) {
        statusRedraw[kRedrawFuel] = 1;
        statusRedraw[kRedrawCargo] = 1;
        gSpriteWorld->fastBlit = 1; /* DrawStatus copies to the window only then */
        DrawStatus();
        gSpriteWorld->fastBlit = 0;
    }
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
            SetPort(GetDialogPort(portDialog));
            InvalWindowRect(GetDialogWindow(portDialog), GetDialogPortRect(portDialog));
        } else if (itemHit == kPortMapItem) {
            savedStellar = shipData->targetStellar;
            savedTargetKind = shipData->navTargetKind;
            hypergateMapMode = 0;
            DoSystemMap();
            shipData->targetStellar = savedStellar;
            shipData->navTargetKind = savedTargetKind;
            UpdateAllPortDialogs();
            SetPort(GetDialogPort(portDialog));
            InvalWindowRect(GetDialogWindow(portDialog), GetDialogPortRect(portDialog));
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
                SetPort(GetDialogPort(portDialog));
            }
            SetPort(GetDialogPort(portDialog));
            InvalWindowRect(GetDialogWindow(portDialog), GetDialogPortRect(portDialog));
        } else if (itemHit == kPortPictItem) {
            if (planetSnd != NULL
                    && SpobAmbientLoop(dockedPort) == 0)
                ST_PlaySoundParam(&planetSoundSpec);
        } else if (itemHit == kPortTradeItem) {
            if (SpobHasTrade(dockedPort) != 0) {
                SetPort(GetDialogPort(portDialog));
                DrawPlanetButtons(kAllButtonsOff);
                DoTradeDialog();
                statusRedraw[kRedrawCargo] = 1;
                DrawStatus();
                SetPort(GetDialogPort(portDialog));
                InvalWindowRect(GetDialogWindow(portDialog), GetDialogPortRect(portDialog));
            }
        } else if (itemHit == kPortOutfitItem) {
            if (SpobHasOutfitter(dockedPort) != 0) {
                InvalDialogItem(portDialog, kPortOutfitItem);
                UpdateAllPortDialogs();
                DoOutfitDialog();
                statusRedraw[kRedrawCargo] = 1;
                DrawStatus();
                SetPort(GetDialogPort(portDialog));
                InvalWindowRect(GetDialogWindow(portDialog), GetDialogPortRect(portDialog));
            }
        } else if (itemHit == kPortShipyardItem) {
            if (SpobHasShipyard(dockedPort) != 0) {
                InvalDialogItem(portDialog, kPortShipyardItem);
                UpdateAllPortDialogs();
                shipBuyMode = kModeBuyShip;
                DoShipyardDialog();
                statusRedraw[kRedrawCargo] = 1;
                SetPort(GetDialogPort(portDialog));
            }
        } else if (itemHit == kPortMissionsItem) {
            if (canDoMissions) {
                savedStellar = shipData->targetStellar;
                savedTargetKind = shipData->navTargetKind;
                SetPort(GetDialogPort(portDialog));
                InvalDialogItem(portDialog, kPortMissionsItem);
                UpdateAllPortDialogs();
                reenterMissionDialog = 0;
                do {
                    DoMissionDialog();
                    statusRedraw[kRedrawCargo] = 1;
                    statusRedraw[kRedrawNav] = 1;
                    DrawStatus();
                } while (reenterMissionDialog != 0);
                SetPort(GetDialogPort(portDialog));
                InvalWindowRect(GetDialogWindow(portDialog), GetDialogPortRect(portDialog));
                shipData->targetStellar = savedStellar;
                shipData->navTargetKind = savedTargetKind;
                statusRedraw[kRedrawCargo] = 1;
                statusRedraw[kRedrawNav] = 1;
                DrawStatus();
            }
        } else if (itemHit == kPortBarItem) {
            SetPort(GetDialogPort(portDialog));
            InvalDialogItem(portDialog, kPortBarItem);
            UpdateAllPortDialogs();
            if (SpobHasBar(dockedPort) != 0) {
                DoBarDialog();
                DrawStatusCargo();
                SetPort(GetDialogPort(portDialog));
                InvalWindowRect(GetDialogWindow(portDialog), GetDialogPortRect(portDialog));
            }
        } else if (itemHit == kPortMissionInfoItem) {
            CountListedMissions(n, i);
            if (n > 0) {
                DoMissionInfoDialog();
                SetPort(GetDialogPort(portDialog));
                InvalWindowRect(GetDialogWindow(portDialog), GetDialogPortRect(portDialog));
            }
        } else if (itemHit == kPortOfferItem) {
            if (OfferMissionFromPort(kPortVenue)) {
                SetPort(GetDialogPort(portDialog));
                UpdateAllPortDialogs();
            }
        }
    } while (!quit);
    DoEscortLand();
    if (planetPicContainer.world != NULL)
        DisposeGWorldContainer(&planetPicContainer);
    if (portBackgroundPic != NULL) {
        ReleaseResource((Handle)portBackgroundPic);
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

// i386 0x0004f041 ppc 0x00057c18
pascal Boolean PortFilter(long unused, EventRecord *ev, short *itemHit)
{
    Rect box;
    short itemType;
    Handle item;
    Point where;
    short button;
    short key;

    *itemHit = -1;
    if (absquatulateStr[0] != 0) {
        ev->what = mouseDown;
        *itemHit = kPortLeaveItem;
        return 1;
    }
    if (SpobUninhabited(dockedPort))
        canDoMissions = 0;
    else
        canDoMissions = 1;
    if (ev->what == activateEvt && ambientNoiseDelay != 0)
        ambientNoiseDelay = TickCount() + kAmbientPeriod + Rand(kAmbientPeriod);
    if (planetSnd != NULL) {
        if ((dockedPort->flags2 & kSpobLoopSound) != 0) {
            if (ST_IsSoundPlaying(planetSnd) == 0)
                ST_PlaySoundParam(&planetSoundSpec);
        } else if (TickCount() >= ambientNoiseDelay) {
            ST_PlaySoundParam(&planetSoundSpec);
            ambientNoiseDelay = TickCount() + kAmbientPeriod + Rand(kAmbientPeriod);
        }
    }
    *itemHit = -1;
    if (ev->what == activateEvt) /* a second time */
        ambientNoiseDelay = TickCount() + kAmbientPeriod + Rand(kAmbientPeriod);
    if (ev->what == keyDown) {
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
        key = (ev->message & keyCodeMask) >> 8;
        if (IsDoneKey(key)) {
            ev->what = mouseDown;
            *itemHit = kPortLeaveItem;
            return 1;
        }
        if (key == kRKeyCode || key == kFKeyCode) {
            *itemHit = kPortRefuelItem;
            return 1;
        }
        if (key == kCKeyCode || key == kTKeyCode) {
            *itemHit = kPortTradeItem;
            return 1;
        }
        if (key == kOKeyCode) {
            *itemHit = kPortOutfitItem;
            return 1;
        }
        if (key == kSKeyCode) {
            *itemHit = kPortShipyardItem;
            return 1;
        }
        if (key == kNKeyCode) {
            *itemHit = kPortMissionsItem;
            return 1;
        }
        if (key == kBKeyCode) {
            *itemHit = kPortBarItem;
            return 1;
        }
    }
    if (ev->what == mouseDown) {
        where = ev->where;
        GlobalToLocal(&where);
        PortDialogUpdate();
        button = TrackPlanetButtons(where);
        GetDialogItem(portDialog, kPortPictItem, &itemType, &item, &box);
        if (PtInRect(where, &box)) {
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
    if (ev->what == updateEvt) {
        BeginUpdate(GetDialogWindow(portDialog));
        PortDialogUpdate();
        EndUpdate(GetDialogWindow(portDialog));
        return 1;
    }
    return 0;
}

// i386 0x0004ebbd ppc 0x00057884
void PortDialogUpdate(void)
{
    Rect memBox;
    Str255 memText;
    Rect bounds;
    Rect box;
    short itemType;
    Handle item;

    SetGWorldContainer(&loadPort);
    ForeColor(blackColor);
    PaintDialogBackground(portDialog, portBackgroundPic);
    GetDialogItem(portDialog, kPortNameItem, &itemType, &item, &box);
    if (RectInRgn(&box, GetWindowVisRgn(GetDialogWindow(portDialog)))) {
        ForeColor(blackColor);
        PaintRect(&box);
        ForeColor(whiteColor);
        MoveTo(box.left, box.top + kNameBaseline);
        TextFont(kFontIDTimes);
        TextSize(kNameSize);
        DrawCenteredText((StringPtr)dockedPort->name, box.left, box.right, box.top + kNameBaseline);
        ForeColor(blackColor);
    }
    GetDialogItem(portDialog, kPortPictItem, &itemType, &item, &box);
    if (RectInRgn(&box, GetWindowVisRgn(GetDialogWindow(portDialog)))) {
        if (planetPicContainer.world != NULL)
            CopyBits(GetPortBitMapForCopyBits(planetPicContainer.world),
                     GetPortBitMapForCopyBits(loadPort.world),
                     &planetPicContainer.bounds, &box, srcCopy,
                     GetWindowVisRgn(GetDialogWindow(portDialog)));
        if (cheatsActive) {
            memBox.top = box.top + 3;
            memBox.left = box.left + 3;
            memBox.right = memBox.left + 64;
            memBox.bottom = memBox.top + 11;
            ForeColor(blackColor);
            PaintRect(&memBox);
            MoveTo(memBox.left + 3, memBox.top + 9);
            TextFont(smallTextFont);
            TextSize(smallTextSize);
            ForeColor(whiteColor);
            NumToString(FreeMem() / 1000, memText);
            DrawString(memText);
            DrawString("\pK free");
            ForeColor(blackColor);
        }
    }
    GetDialogItem(portDialog, kPortDescItem, &itemType, &item, &box);
    if (RectInRgn(&box, GetWindowVisRgn(GetDialogWindow(portDialog)))) {
        ForeColor(blackColor);
        TextFont(smallTextFont);
        TextSize(smallTextSize);
        TETextBox(descTextPtr, strlen(descTextPtr), &box, 0);
        InvertRect(&box);
    }
    SetGWorldContainer(&loadPort);
    DrawPlanetButtons(kAllButtonsOff);
    SWSetPortToWindow(gSpriteWorld);
    SetPort(GetDialogPort(portDialog));
    ForeColor(blackColor);
    CopyLoadPortToDialog(portDialog, NULL);
}

/* handles one event for the dialog; itemHit: the item, -1: none */
// i386 0x00059954 ppc 0x00061ac4
void MyModalDialog(DialogPtr dlg, void *eventProc, short *itemHit,
                    short *modifiers)
{
    EventRecord ev;
    Rect r;
    GrafPtr savedPort;
    WindowPtr window;
    Boolean gotEvent;

    *itemHit = -1;
    gotEvent = WaitNextEvent(everyEvent, &ev,
                             inBackground ? ((gameLoaded && inBackground) ? kBackgroundSleep : 0) : 0, NULL);
    if (ev.what == kHighLevelEvent)
        AEProcessAppleEvent(&ev);
    if (ev.what == activateEvt && (ev.modifiers & activeFlag))
        SwitchedIn(&ev);
    if (ev.what == osEvt && (ev.message & ((long)suspendResumeMessage << 24))) {
        if (ev.message & resumeFlag) {
            inBackground = 0;
            InitCursor();
            cursorHidden = 0;
            ShowTheCursor();
            if (!settings.windowed) {
                HideTheMenuBar();
                mBarHidden = 1;
                r = *GetCWindowPortRect(gWind);
                r.top -= 30;
                InvalWindowRect(gWind, &r);
                if (gSystemVersion < kMacOSXSystemVersion && mBarHidden
                    && SWIsWindowInForeground(gSpriteWorld))
                    KeepMenuBarHidden(gSpriteWorld->windowFrameP->framePort);
            }
            SwitchedIn(&ev);
        } else {
            if (!settings.windowed) {
                ShowTheMenuBar();
                mBarHidden = 0;
            }
            inBackground = 1;
            InitCursor();
            cursorHidden = 0;
            ShowTheCursor();
            SwitchedOut(&ev);
        }
    }
    if (!inBackground) {
        SelectWindow(GetDialogWindow(dlg));
        SetPort(GetDialogPort(dlg));
    }
    if (ev.what == updateEvt) {
        GetPort(&savedPort);
        window = (WindowPtr)ev.message;
        BeginUpdate(window);
        if (window == gWind) {
            SetPort(GetCWindowGrafPort(gWind));
            if (gPause) {
                if (showingIntroText) {
                    SetGWorldContainer(&loadPort);
                    ForeColor(blackColor);
                    PaintRect(&loadPort.bounds);
                    SWSetPortToWindow(gSpriteWorld);
                    ForeColor(blackColor);
                    PaintRect(GetWindowPortRect(gWind));
                } else {
                    mainScreenBackgroundDirty = 1;
                    MainScreenUpdate(kUpdateWindow);
                }
            } else {
                RedrawStatus(0);
                RefreshSAT();
            }
        }
        if (portDialog != NULL && window == GetDialogWindow(portDialog)) {
            SetPort(GetDialogPort(portDialog));
            PortDialogUpdate();
        }
        if (shipyardDialog != NULL && window == GetDialogWindow(shipyardDialog)) {
            SetPort(GetDialogPort(shipyardDialog));
            ShipyardDialogUpdate();
        }
        if (shipDescDialog != NULL && window == GetDialogWindow(shipDescDialog)) {
            SetPort(GetDialogPort(shipDescDialog));
            ShipDescDialogUpdate();
        }
        if (outfitDialog != NULL && window == GetDialogWindow(outfitDialog)) {
            SetPort(GetDialogPort(outfitDialog));
            OutfitDialogUpdate();
        }
        if (tradeDialog != NULL && window == GetDialogWindow(tradeDialog)) {
            SetPort(GetDialogPort(tradeDialog));
            TradeDialogUpdate();
        }
        if (textDialog != NULL && window == GetDialogWindow(textDialog)) {
            SetPort(GetDialogPort(textDialog));
            TextDialogUpdate();
        }
        if (infoDialog != NULL && window == GetDialogWindow(infoDialog)) {
            SetPort(GetDialogPort(infoDialog));
            PlayerInfoDialogUpdate();
        }
        if (missionDialog != NULL && window == GetDialogWindow(missionDialog)) {
            SetPort(GetDialogPort(missionDialog));
            if (missionsOutside == 0 && portDialog != NULL)
                MissionDialogUpdate();
            else
                SingleMissionDialogUpdate();
        }
        if (missionInfoDialog != NULL && window == GetDialogWindow(missionInfoDialog)) {
            SetPort(GetDialogPort(missionInfoDialog));
            MissionInfoDialogUpdate();
        }
        if (barDialog != NULL && window == GetDialogWindow(barDialog)) {
            SetPort(GetDialogPort(barDialog));
            BarDialogUpdate();
        }
        if (raceDialog != NULL && window == GetDialogWindow(raceDialog)) {
            SetPort(GetDialogPort(raceDialog));
            RaceDialogUpdate();
        }
        if (newsDialog != NULL && window == GetDialogWindow(newsDialog)) {
            SetPort(GetDialogPort(newsDialog));
            NewsDialogUpdate();
        }
        if (commDialog != NULL && window == GetDialogWindow(commDialog)) {
            SetPort(GetDialogPort(commDialog));
            if (commDialogMode == kCommModePlanet) {
                PlanetCommDialogUpdate();
            } else if (commShip != NULL) {
                if (commDialogMode == kCommModeEscort)
                    EscortDialogUpdate();
                else
                    CommDialogUpdate();
            }
        }
        if (haggleDialog != NULL && window == GetDialogWindow(haggleDialog)) {
            SetPort(GetDialogPort(haggleDialog));
            HaggleDialogUpdate();
        }
        if (plunderDialog != NULL && window == GetDialogWindow(plunderDialog)) {
            SetPort(GetDialogPort(plunderDialog));
            PlunderDialogUpdate();
        }
        if (mapDialog != NULL && window == GetDialogWindow(mapDialog)) {
            SetPort(GetDialogPort(mapDialog));
            MapDialogUpdate();
        }
        if (captureDialog != NULL && window == GetDialogWindow(captureDialog)) {
            SetPort(GetDialogPort(captureDialog));
            CapturedAssignmentDialogUpdate();
        }
        if (newsDialog != NULL && window == GetDialogWindow(newsDialog)) { /* a second time */
            SetPort(GetDialogPort(newsDialog));
            NewsDialogUpdate();
        }
        if (keyDialog != NULL && window == GetDialogWindow(keyDialog)) {
            SetPort(GetDialogPort(keyDialog));
            KeyDialogUpdate();
        }
        EndUpdate(window);
        SetPort(savedPort);
    }
    if (ev.what != osEvt && !inBackground) {
        if (eventProc != NULL) {
            ((ModalFilterProcPtr)eventProc)(dlg, &ev, itemHit);
            if (modifiers != NULL)
                *modifiers = ev.modifiers;
        }
    }
}

#define kShipyardDlogID 1004
#define kShipyardPictID 8501

/* the shipyard dialog's items; the grid is kGridItem */
#define kShipyardMapItem         3
#define kShipyardPlayerInfoItem  4
#define kShipyardDescItem        6
#define kMovieItem               8
#define kShipyardOfferItem       8  /* a mission offer falls due */
#define kShipyardPricesItem      9
#define kShipyardMissionInfoItem 11

// i386 0x0005e679 ppc 0x00066438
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
    long cost;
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
    missionOfferTime = TickCount() + Rand(kMissionOfferSpread) + kMissionOfferSpread;
    shipyardDialog = NULL;
    shipyardDialog = GetNewDialog(kShipyardDlogID, NULL, (WindowRef)-1L);
    if (shipyardDialog == NULL)
        return;
    shipyardBackgroundPic = GetPicture(kShipyardPictID);
    CenterWindow(GetDialogWindow(shipyardDialog), GetDialogWindow(portDialog));
    GetDialogItem(shipyardDialog, kGridItem, &itemType, &item, &box);
    SetupListRects(&box);
    strncpy(dialogDescTextPtr, "", 3);
    ShowWindowNoFlash(GetDialogWindow(shipyardDialog));
    SetPort(GetDialogPort(shipyardDialog));
    FlushEvents(everyEvent - diskMask, 0);
    ForeColor(blackColor);
    ShipyardDialogUpdate();
    SelectWindow(GetDialogWindow(shipyardDialog));
    BringToFront(GetDialogWindow(shipyardDialog));
    if (shipBuyMode == kModeBuyShip)
        OfferMissionFromPort(kShipyardVenue);
    InvalWindowRect(GetDialogWindow(shipyardDialog), GetDialogPortRect(shipyardDialog));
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
                        InvalWindowRect(GetDialogWindow(shipyardDialog), GetDialogPortRect(shipyardDialog));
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
                        RefreshSAT();
                        SetPort(GetDialogPort(shipyardDialog));
                        InvalWindowRect(GetDialogWindow(shipyardDialog), GetDialogPortRect(shipyardDialog));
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
                            SetPort(GetDialogPort(shipyardDialog));
                            done = 1;
                        }
                        /* BUG: rolled also when the naming dialog was cancelled: the ship may leave the yard */
                        shipClass[selShipyardItem].dailySaleRoll = Rand(100) + 1;
                        SetPort(GetDialogPort(shipyardDialog));
                        InvalWindowRect(GetDialogWindow(shipyardDialog), GetDialogPortRect(shipyardDialog));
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
            SetPort(GetDialogPort(portDialog));
            InvalWindowRect(GetDialogWindow(portDialog), GetDialogPortRect(portDialog));
            UpdateAllPortDialogs();
            SetPort(GetDialogPort(shipyardDialog));
            InvalWindowRect(GetDialogWindow(shipyardDialog), GetDialogPortRect(shipyardDialog));
        }
        if (itemHit == kShipyardPlayerInfoItem) {
            DoPlayerInfoDialog();
            SetPort(GetDialogPort(portDialog));
            InvalWindowRect(GetDialogWindow(portDialog), GetDialogPortRect(portDialog));
            UpdateAllPortDialogs();
            SetPort(GetDialogPort(shipyardDialog));
            InvalWindowRect(GetDialogWindow(shipyardDialog), GetDialogPortRect(shipyardDialog));
        }
        if (itemHit == kShipyardOfferItem && shipBuyMode == kModeBuyShip) {
            if (OfferMissionFromPort(kShipyardVenue)) {
                SetPort(GetDialogPort(portDialog));
                UpdateAllPortDialogs(portDialog);
                SetPort(GetDialogPort(shipyardDialog));
                ShipyardDialogUpdate(shipyardDialog);
            }
        }
        if (itemHit == kShipyardMissionInfoItem) {
            CountListedMissions(n, i);
            if (n > 0) {
                DoMissionInfoDialog();
                SetPort(GetDialogPort(portDialog));
                InvalWindowRect(GetDialogWindow(portDialog), GetDialogPortRect(portDialog));
                PortDialogUpdate();
                SetPort(GetDialogPort(shipyardDialog));
                InvalWindowRect(GetDialogWindow(shipyardDialog), GetDialogPortRect(shipyardDialog));
            }
        }
        if (itemHit == kShipyardShipInfoItem && selShipyardItem != -1) {
            ShipyardDialogUpdate();
            DoShipyardDescription(selShipyardItem);
            SetPort(GetDialogPort(shipyardDialog));
            InvalWindowRect(GetDialogWindow(shipyardDialog), GetDialogPortRect(shipyardDialog));
        }
        if (itemHit == kShipyardScrollUpItem && shipyardScroll >= kGridCols) {
            shipyardScroll -= kGridCols;
            selShipyardItem = selShipListItem = -1;
            strncpy(dialogDescTextPtr, "", 3);
            EndLoopingMovie();
            InvalWindowRect(GetDialogWindow(shipyardDialog), GetDialogPortRect(shipyardDialog));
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
                InvalWindowRect(GetDialogWindow(shipyardDialog), GetDialogPortRect(shipyardDialog));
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
        ReleaseResource((Handle)shipyardBackgroundPic);
        shipyardBackgroundPic = NULL;
    }
    if (previewPic != NULL) {
        HUnlock((Handle)previewPic);
        ReleaseResource((Handle)previewPic);
        previewPic = NULL;
    }
    if (shipBuyMode != kModeBuyShip) {
        box.left = box.right = ((GetCWindowPortRect(gWind)->left +
                             GetCWindowPortRect(gWind)->right) / 2);
        box.top = box.bottom = ((GetCWindowPortRect(gWind)->top +
                              GetCWindowPortRect(gWind)->bottom) / 2);
        InsetRect(&box, n - 1, halfHeight - 1);
        SWSetPortToWindow(gSpriteWorld);
        ForeColor(blackColor);
        PaintRect(&box);
        RedrawStatus(1);
        RedrawComm(0);
    }
    SWSetPortToBackground(gSpriteWorld);
    SetSystemBackgroundColor();
    PaintRect(&gSpriteWorld->backFrameP->frameRect);
    ForeColor(blackColor);
    RedrawStatus(0);
    SWSetPortToWindow(gSpriteWorld);
    RefreshSAT();
    shipData->targetStellar = savedStellar;
    shipData->navTargetKind = savedTargetKind;
    statusRedraw[kRedrawNav] = 1;
    ResetMissionOfferVenue();
}

// i386 0x00060449 ppc 0x00068154
pascal Boolean ShipyardFilter(long unused, EventRecord *ev, short *itemHit)
{
    Rect gridBox;
    Rect box;
    short itemType;
    Handle item;
    Point where;
    short c;
    short i;
    short n;
    short row;
    short old;

    if (absquatulateStr[0] != 0) {
        ev->what = mouseDown;
        *itemHit = kShipyardDoneItem;
        return 1;
    }
    LoopingMovieIdle();
    *itemHit = -1;
    CalcShipCanBuy();
    if (ev->what == keyDown || ev->what == autoKey) {
        c = (ev->message & keyCodeMask) >> 8;
        if (ev->what == keyDown) {
            if (IsDoneKey(c)) {
                ev->what = mouseDown;
                *itemHit = kShipyardDoneItem;
                return 1;
            }
            if ((c == kBKeyCode && shipBuyMode == kModeBuyShip) || (c == kHKeyCode && shipBuyMode == kModeHireShip)) {
                ev->what = mouseDown;
                *itemHit = kShipyardBuyItem;
                return 1;
            }
            if (c == kSpaceKeyCode) {
                ev->what = mouseDown;
                *itemHit = kShipyardShipInfoItem;
                return 1;
            }
        }
        if (IsArrowKey(c) || c == kPageUpKeyCode || c == kPageDownKeyCode) {
            old = selShipyardItem;
            if (selShipListItem != -1) {
                n = 0;
                /* BUG: not kMaxShipTypes: with over 512 ships for sale the keys stop scrolling early */
                for (i = 0; i < 512; i++) {
                    if (dockedPortShipTypes[i] != -1)
                        n++;
                }
                if (c == kRightArrowKeyCode) {
                    if (selShipListItem < kGridCells - 1) {
                        if (dockedPortShipTypes[shipyardScroll + selShipListItem
                                                + 1] != -1)
                            selShipListItem++;
                    } else if (shipyardScroll < n - kGridCells) {
                        shipyardScroll += kGridCols;
                        selShipListItem -= kGridCols - 1;
                    }
                } else if (c == kLeftArrowKeyCode) {
                    if (selShipListItem > 0) {
                        selShipListItem--;
                    } else if (shipyardScroll > 0) {
                        shipyardScroll -= kGridCols;
                        selShipListItem += kGridCols - 1;
                    }
                } else if (c == kUpArrowKeyCode || c == kPageUpKeyCode) {
                    if (selShipListItem >= kGridCols)
                        selShipListItem -= kGridCols;
                    else if (shipyardScroll > 0)
                        shipyardScroll -= kGridCols;
                } else if (c == kDownArrowKeyCode || c == kPageDownKeyCode) {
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
                if (c == kRightArrowKeyCode || c == kDownArrowKeyCode ||
                    c == kPageDownKeyCode)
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
                    InvalWindowRect(GetDialogWindow(shipyardDialog), GetDialogPortRect(shipyardDialog));
                    CalcShipCanBuy();
                    EndLoopingMovie();
                    if (selShipyardItem != -1 &&
                        shipMovieFilenames[selShipyardItem][0] != 0) {
                        GetDialogItem(shipyardDialog, kMovieItem, &itemType,
                                      &item, &box);
                        StartLoopingMovie(shipMovieFilenames[selShipyardItem],
                                          GetDialogWindow(shipyardDialog),
                                          &box);
                    }
                } else {
                    canBuy = 0;
                }
            }
        }
    }
    if (ev->what == keyDown || ev->what == autoKey) {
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
        return 0;
    }
    if (ev->what == mouseDown) {
        where = ev->where;
        GlobalToLocal(&where);
        GetDialogItem(shipyardDialog, kGridItem, &itemType, &item, &gridBox);
        if (PtInRect(where, &gridBox)) {
            /* BUG: the squares lie 83 by 54 apart: near an edge the click takes the one before */
            n = (where.h - gridBox.left) / kGridCellWide;
            row = (where.v - gridBox.top) / kGridCellHigh;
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
                                          GetDialogWindow(shipyardDialog),
                                          &box);
                    }
                }
                if (selShipListItem == lastClickItem && selShipListItem != -1 &&
                    ev->when - lastClickTime <= kDoubleClickTicks) {
                    ShipyardDialogUpdate();
                    DoShipyardDescription(selShipyardItem);
                    SetPort(GetDialogPort(shipyardDialog));
                    InvalWindowRect(GetDialogWindow(shipyardDialog), GetDialogPortRect(shipyardDialog));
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
        if (TickCount() >= missionOfferTime) {
            *itemHit = kShipyardOfferItem;
            missionOfferTime = TickCount() + Rand(kMissionOfferSpread) + kMissionOfferSpread;
            return 1;
        }
    }
    if (ev->what == updateEvt) {
        BeginUpdate(GetDialogWindow(shipyardDialog));
        ShipyardDialogUpdate();
        EndUpdate(GetDialogWindow(shipyardDialog));
        return 0;
    }
    return 0;
}

#define ShipyardPictID(shipType) (shipClass[shipType].shipyardPictID)

// i386 0x00058a10 ppc 0x00060d04
void ShipyardDialogUpdate(void)
{
    long net;
    short i;
    unsigned char line1[256];
    short itemType;
    Handle item;
    Rect bounds;
    Rect box;
    unsigned char line2[256];
    short drawn;
    short loaded;
    long price;
    long tradeIn;

    SetGWorldContainer(&loadPort);
    ForeColor(blackColor);
    PaintDialogBackground(shipyardDialog, shipyardBackgroundPic);
    loaded = 0;
    GetDialogItem(shipyardDialog, kGridItem, &itemType, &item, &box);
    box.right++;
    box.bottom++;
    if (RectInRgn(&box, GetWindowVisRgn(GetDialogWindow(shipyardDialog)))) {
        TextFont(smallTextFont);
        TextSize(smallTextSize);
        ForeColor(blackColor);
        drawn = 0;
        for (i = shipyardScroll; i < kMaxShipTypes; i++) {
            if (RectInRgn(&listScreenRect[i - shipyardScroll],
                          GetWindowVisRgn(GetDialogWindow(shipyardDialog))) &&
                drawn < kGridCells && (i >= 0 &&
                dockedPortShipTypes[i] != -1)) {
                if (loaded < kMaxIconLoads) {
                    if (i - shipyardScroll >= 0 &&
                        i - shipyardScroll < kGridCells) {
                        if (!RetrieveMenuIcon(
                                ShipyardPictID(dockedPortShipTypes[i]),
                                loadPort.world, &listPicScreenRect[i - shipyardScroll]))
                            loaded++;
                    } else {
                        loaded++;
                    }
                } else {
                    InvalWindowRect(GetDialogWindow(shipyardDialog), &box);
                    break;
                }
                if (cheatsActive) {
                    NumToString(dockedPortShipTypes[i] + kFirstResourceID,
                                line1);
                    ForeColor(whiteColor);
                    MoveTo((listScreenRect[i - shipyardScroll].left
                               + listScreenRect[i - shipyardScroll].right
                               - StringWidth(line1)) / 2,
                           listScreenRect[i - shipyardScroll].top + 24);
                    DrawString(line1);
                    ForeColor(blackColor);
                }
                if (SplitTwoLineString(shipyardShortNames[dockedPortShipTypes[i]],
                                       line1, line2)) {
                    if (isalpha(line1[1]) || isdigit(line1[1]))
                        ForeColor(whiteColor);
                    else
                        RGBForeColor(&rgbLessDarkGrey);
                    MoveTo((listScreenRect[i - shipyardScroll].left
                               + listScreenRect[i - shipyardScroll].right) / 2
                               - StringWidth(line1) / 2,
                           listScreenRect[i - shipyardScroll].bottom - 14);
                    DrawString(line1);
                    if (isalpha(line2[1]) || isdigit(line2[1]))
                        ForeColor(whiteColor);
                    else
                        RGBForeColor(&rgbLessDarkGrey);
                    MoveTo((listScreenRect[i - shipyardScroll].left
                               + listScreenRect[i - shipyardScroll].right) / 2
                               - StringWidth(line2) / 2,
                           listScreenRect[i - shipyardScroll].bottom - 3);
                    DrawString(line2);
                    ForeColor(blackColor);
                } else {
                    MoveTo((listScreenRect[i - shipyardScroll].left
                               + listScreenRect[i - shipyardScroll].right) / 2
                               - StringWidth(line1) / 2,
                           listScreenRect[i - shipyardScroll].bottom - 6);
                    ForeColor(whiteColor);
                    DrawString(line1);
                    ForeColor(blackColor);
                }
                RGBForeColor(&shopGridColor[1]);
                FrameRect(&listScreenRect[i - shipyardScroll]);
                ForeColor(blackColor);
                drawn++;
            }
        }
        if (selShipListItem != -1) {
            RGBForeColor(&shopGridColor[0]);
            FrameRect(&listScreenRect[selShipListItem]);
            ForeColor(blackColor);
        }
    }
    if (selShipyardItem != -1) {
        GetDialogItem(shipyardDialog, kMovieItem, &itemType, &item, &box);
        if (RectInRgn(&box, GetWindowVisRgn(GetDialogWindow(shipyardDialog)))) {
            if (loopingMovie != NULL) {
                CopyBits(GetPortBitMapForCopyBits(
                             GetDialogPort(shipyardDialog)),
                         GetPortBitMapForCopyBits(loadPort.world), &box, &box, srcCopy,
                         GetWindowVisRgn(GetDialogWindow(shipyardDialog)));
            } else {
                if (previewPicID != ShipyardPictID(selShipyardItem)) {
                    if (previewPic != NULL) {
                        HUnlock((Handle)previewPic);
                        ReleaseResource((Handle)previewPic);
                        previewPic = NULL;
                    }
                    previewPicID = ShipyardPictID(selShipyardItem);
                    if (previewPicID >= kFirstResourceID) {
                        previewPic = GetPicture(previewPicID);
                        if (previewPic != NULL)
                            HLock((Handle)previewPic);
                    }
                }
                if (previewPic != NULL) {
                    ForeColor(blackColor);
                    DrawPicHandle(previewPic, &box);
                } else {
                    ForeColor(whiteColor);
                    TextFont(smallTextFont);
                    TextSize(smallTextSize);
                    GetIndString(line1, kGameStrList, kStrNoPicture);
                    DrawCenteredText(line1, box.left, box.right, (box.bottom + box.top) / 2 - 6);
                    GetIndString(line1, kGameStrList, kStrAvailable);
                    DrawCenteredText(line1, box.left, box.right, (box.bottom + box.top) / 2 + 6);
                    ForeColor(blackColor);
                }
            }
        }
        GetDialogItem(shipyardDialog, kShipyardPricesItem, &itemType, &item, &box);
        if (RectInRgn(&box, GetWindowVisRgn(GetDialogWindow(shipyardDialog)))) {
            TextFont(smallTextFont);
            TextSize(smallTextSize);
            if (shipBuyMode == kModeBuyShip && selShipyardItem != shipData->type) {
                ForeColor(whiteColor);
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
                ForeColor(blackColor);
            } else if (shipBuyMode != kModeBuyShip) {
                ForeColor(whiteColor);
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
                ForeColor(blackColor);
            }
        }
    }
    GetDialogItem(shipyardDialog, kShipyardDescItem, &itemType, &item, &box);
    if (RectInRgn(&box, GetWindowVisRgn(GetDialogWindow(shipyardDialog)))) {
        TextFont(smallTextFont);
        TextSize(smallTextSize);
        TETextBox(dialogDescTextPtr, strlen(dialogDescTextPtr), &box, 0);
        InvertRect(&box);
    }
    DrawShipyardButtons(-1);
    SWSetPortToWindow(gSpriteWorld);
    SetPort(GetDialogPort(shipyardDialog));
    CopyLoadPortToDialog(shipyardDialog, GetWindowVisRgn(GetDialogWindow(shipyardDialog)));
}

#define kShipDescDlogID      1019  /* with room for a picture */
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

// i386 0x0005b6d2 ppc 0x00063764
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
        shipDescDialog = GetNewDialog(kShipDescDlogID, NULL, (WindowRef)-1L);
    else
        shipDescDialog = GetNewDialog(kPlainShipDescDlogID, NULL, (WindowRef)-1L);
    if (shipDescDialog == NULL)
        return;
    if (descResourcePictId >= kFirstResourceID)
        shipDescBackgroundPic = GetPicture(kShipDescPictID);
    else
        shipDescBackgroundPic = GetPicture(kPlainShipDescPictID);
    CenterWindow(GetDialogWindow(shipDescDialog), GetDialogWindow(portDialog));
    ShowWindowNoFlash(GetDialogWindow(shipDescDialog));
    SetPort(GetDialogPort(shipDescDialog));
    FlushEvents(everyEvent - diskMask, 0);
    ForeColor(blackColor);
    InvalWindowRect(GetDialogWindow(shipDescDialog), GetDialogPortRect(shipDescDialog));
    ShipDescDialogUpdate();
    SelectWindow(GetDialogWindow(shipDescDialog));
    BringToFront(GetDialogWindow(shipDescDialog));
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
            SetPort(GetDialogPort(portDialog));
            InvalWindowRect(GetDialogWindow(shipDescDialog), GetDialogPortRect(shipDescDialog)); /* BUG: portDialog is meant */
            PortDialogUpdate();
            SetPort(GetDialogPort(shipDescDialog));
            InvalWindowRect(GetDialogWindow(shipDescDialog), GetDialogPortRect(shipDescDialog));
        }
        if (itemHit == kShipDescPlayerInfoItem) {
            DoPlayerInfoDialog();
            SetPort(GetDialogPort(portDialog));
            InvalWindowRect(GetDialogWindow(portDialog), GetDialogPortRect(portDialog));
            PortDialogUpdate();
            SetPort(GetDialogPort(shipDescDialog));
            InvalWindowRect(GetDialogWindow(shipDescDialog), GetDialogPortRect(shipDescDialog));
        }
        if (itemHit == kShipDescMissionInfoItem) {
            CountListedMissions(shown, i);
            if (shown > 0) {
                DoMissionInfoDialog();
                SetPort(GetDialogPort(portDialog));
                InvalWindowRect(GetDialogWindow(portDialog), GetDialogPortRect(portDialog));
                PortDialogUpdate();
                SetPort(GetDialogPort(shipDescDialog));
                InvalWindowRect(GetDialogWindow(shipDescDialog), GetDialogPortRect(shipDescDialog));
            }
        }
    } while (!done);
    DisposeDialogNoFlash(shipDescDialog);
    shipDescDialog = NULL;
    if (shipDescBackgroundPic != NULL) {
        ReleaseResource((Handle)shipDescBackgroundPic);
        shipDescBackgroundPic = NULL;
    }
    if (bigShipPic != NULL)
        ReleaseResource((Handle)bigShipPic);
    bigShipPic = NULL;
    RefreshSAT();
}

// i386 0x000510e5 ppc 0x00059a0c
pascal Boolean ShipDescFilter(long unused, EventRecord *ev, short *itemHit)
{
    short itemType;
    Handle item;
    Point where;
    unsigned char label[256];
    Rect box;
    short lastHit;
    short hit;
    short key;

    if (ev->what == keyDown) {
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
        key = (ev->message & keyCodeMask) >> 8;
        if (IsDoneKey(key) || key == kSpaceKeyCode) {
            ev->what = mouseDown;
            *itemHit = kShipDescDoneItem;
            return 1;
        }
    }
    if (ev->what == updateEvt) {
        BeginUpdate(GetDialogWindow(shipDescDialog));
        DrawDialog(shipDescDialog);
        ShipDescDialogUpdate();
        EndUpdate(GetDialogWindow(shipDescDialog));
        return 0;
    }
    if (ev->what == mouseDown) {
        where = ev->where;
        GlobalToLocal(&where);
        GetDialogItem(shipDescDialog, kShipDescDoneItem, &itemType, &item, &box);
        if (PtInRect(where, &box)) {
            GetIndString(label, kButtonStrList, kDoneButtonStr);
            DrawButton(GetDialogPort(shipDescDialog), &box, label, 0, 1, 0);
            lastHit = 1;
            while (StillDown()) {
                BusyIdle();
                GetMouse(&where);
                if (PtInRect(where, &box))
                    hit = 1;
                else
                    hit = -1;
                if (hit != lastHit) {
                    if (hit == 1)
                        DrawButton(GetDialogPort(shipDescDialog), &box, label, 0, 1, 0);
                    else
                        DrawButton(GetDialogPort(shipDescDialog), &box, label, 0, 0, 0);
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
        ForeColor(whiteColor); \
        MoveTo(h + 45, box.top + y); \
    }

// i386 0x0004f915 ppc 0x00058710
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
    long freeMass;
    long mass;

    SetGWorldContainer(&loadPort);
    ForeColor(blackColor);
    PaintDialogBackground(shipDescDialog, shipDescBackgroundPic);
    if (descResourcePictId >= kFirstResourceID)
        hasPict = 1;
    else
        hasPict = 0;
    ForeColor(blackColor);
    GetDialogItem(shipDescDialog, kShipDescNameItem, &itemType, &item, &box);
    if (RectInRgn(&box, GetWindowVisRgn(GetDialogWindow(shipDescDialog)))) {
        TextFont(kFontIDTimes);
        TextSize(18);
        MoveTo(box.left, box.top + 18);
        ForeColor(whiteColor);
        if (hasPict)
            DrawCenteredText(shipyardLongNames[selShipyardItem], box.left, box.right, box.top + 18);
        else
            DrawCenteredText(shipClass[selShipyardItem].name, box.left, box.right, box.top + 18);
        ForeColor(blackColor);
    }
    GetDialogItem(shipDescDialog, kShipDescStatsItem, &itemType, &item, &box);
    if (RectInRgn(&box, GetWindowVisRgn(GetDialogWindow(shipDescDialog)))) {
        sel = selShipyardItem;
        ForeColor(blackColor);
        PaintRect(&box);
        ForeColor(whiteColor);
        TextFont(smallTextFont);
        TextSize(smallTextSize);

        DrawShipDescLabel(box.left, 12, DrawIndString(kGameStrList, kStrSpeed));
        NumToString(shipClass[sel].maxSpeed * 100.0, buf);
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
                    if (outfitSystem[j].modType[0] == kOutfModAmmo
                        && i == outfitSystem[j].modVal[0]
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
        ForeColor(whiteColor);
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
            ForeColor(whiteColor);
            if (hasPict) {
                GetDialogItem(shipDescDialog, kShipDescWeaponsItem, &itemType, &item, &weaponsBox);
                MoveTo(weaponsBox.left, weaponsBox.top + 12);
            } else {
                MoveTo(box.left, box.top + 108);
            }
            DrawIndString(kGameStrList, kStrNoStandardWeapons);
        } else {
            ForeColor(whiteColor);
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
                ForeColor(blackColor);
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
    if (RectInRgn(&box, GetWindowVisRgn(GetDialogWindow(shipDescDialog)))) {
        GetIndString(buf, kButtonStrList, kDoneButtonStr);
        DrawButton(GetDialogPort(shipDescDialog), &box, buf, 0, 0, 0);
    }
    if (bigShipPic != NULL) {
        GetDialogItem(shipDescDialog, kShipDescPictItem, &itemType, &item, &box);
        if (RectInRgn(&box, GetWindowVisRgn(GetDialogWindow(shipDescDialog))))
            DrawPicHandle(bigShipPic, &box);
    }
    SWSetPortToWindow(gSpriteWorld);
    SetPort(GetDialogPort(shipDescDialog));
    ForeColor(blackColor);
    CopyLoadPortToDialog(shipDescDialog, NULL);
}

/* draws those that are open */
// i386 0x000598a6 ppc 0x000619d8
void UpdateAllPortDialogs(void)
{
    if (portDialog != NULL) {
        SetPort(GetDialogPort(portDialog));
        PortDialogUpdate();
    }
    if (shipyardDialog != NULL) {
        SetPort(GetDialogPort(shipyardDialog));
        ShipyardDialogUpdate();
    }
    if (outfitDialog != NULL) {
        SetPort(GetDialogPort(outfitDialog));
        OutfitDialogUpdate();
    }
    if (missionDialog != NULL) {
        SetPort(GetDialogPort(missionDialog));
        if (missionsOutside != 0)
            SingleMissionDialogUpdate();
        else if (portDialog != NULL)
            MissionDialogUpdate();
    }
}

/* handles the events that wait; tickCount above 0: at most so many */
// i386 0x00056859 ppc 0x0005ebe0
void IterateInGameEventLoop(short tickCount)
{
    EventRecord ev;
    WindowPtr window;
    Rect dragBounds;
    Str255 str;
    short i;
    Boolean exitLoop;
    Boolean gotEvent;
    Boolean depthMismatch;
    long menuChoice;
    short part;

    exitLoop = false;
    i = 0;
    while (!exitLoop) {
        gotEvent = WaitNextEvent(everyEvent, &ev, (gameLoaded && inBackground) ? kBackgroundSleep : 0, NULL);
        i++;
        if (!gotEvent && ev.what != nullEvent)
            continue;
        switch (ev.what) {
        case kHighLevelEvent:
            AEProcessAppleEvent(&ev);
            break;
        case mouseDown:
            part = FindWindow(ev.where, &window);
            switch (part) {
            case inDrag:
                if (gameInProgress && gameLoaded)
                    RefreshSAT();
                if (window == gWind) {
                    if (useLegacyRenderingPipeline) {
                        GetWindowDragBounds(&dragBounds, ev.where);
                        if (dragBounds.right > dragBounds.left && dragBounds.bottom > dragBounds.top) {
                            DragWindow(window, ev.where, &dragBounds);
                            ForceWindowOnscreen();
                            SWWindowMoved(gSpriteWorld);
                            if (gameInProgress && gameLoaded)
                                RefreshSAT();
                        }
                    } else {
                        DragWindow(window, ev.where, NULL);
                        ForceWindowOnscreen();
                        SWWindowMoved(gSpriteWorld);
                        if (gameInProgress && gameLoaded)
                            RefreshSAT();
                    }
                }
                break;
            case inMenuBar:
                InitCursor();
                cursorHidden = 0;
                ShowTheCursor();
                AdjustMenus();
                DoMenuClick(MenuSelect(ev.where));
                break;
            case inGoAway:
                if (gameLoaded) {
                    if (FrontWindow() == gWind && !screenFaded) {
                        ShowTheCursor();
                        GetIndString(str, kRuntimeErrorStrList, kQuitQuestion);
                        if (EVYesNoDialog(str))
                            gQuit = 1;
                        else
                            RedrawStatus(1);
                    }
                } else {
                    SysBeep(0);
                }
                break;
            }
            break;
        case keyDown:
        case autoKey:
            if (ev.modifiers & cmdKey) {
                AdjustMenus();
                MenuKey(ev.message);
            }
            break;
        case updateEvt:
            depthMismatch = 0;
            if (useLegacyRenderingPipeline && gSpriteWorld->mainSWGDH != NULL
                    && (*(*gSpriteWorld->mainSWGDH)->gdPMap)->pixelSize
                        != gSpriteWorld->pixelDepth)
                depthMismatch = 1;
            if (depthMismatch)
                break;
            SWSetPortToWindow(gSpriteWorld);
            BeginUpdate(gWind);
            if (!creatingPilotFile) {
                if (gameInProgress && gameLoaded) {
                    if (onPlanet || inBackground) {
                        if (useLegacyRenderingPipeline) {
                            RedrawStatus(1);
                            RefreshSAT();
                            RedrawComm(1);
                        } else {
                            RedrawStatus(0);
                            RefreshSAT();
                            RedrawComm(0);
                        }
                    }
                } else {
                    CopyBits(GetPortBitMapForCopyBits(loadPort.world),
                             GetPortBitMapForCopyBits(GetCWindowGrafPort(gWind)),
                             GetCWindowPortRect(gWind), GetCWindowPortRect(gWind),
                             srcCopy, NULL);
                }
            }
            SWSetPortToWindow(gSpriteWorld);
            EndUpdate(gWind);
            SWSetPortToWindow(gSpriteWorld);
            ValidWindowRect(gWind, GetWindowPortRect(gWind));
            break;
        case osEvt:
            if (ev.message & ((long)suspendResumeMessage << 24)) {
                if (ev.message & resumeFlag) {
                    inBackground = 0;
                    InitCursor();
                    cursorHidden = 0;
                    ShowTheCursor();
                    if (gSystemVersion < kMacOSXSystemVersion && mBarHidden
                        && SWIsWindowInForeground(gSpriteWorld))
                        KeepMenuBarHidden(gSpriteWorld->windowFrameP->framePort);
                    SwitchedIn(&ev);
                    if (gameLoaded) {
                        RefreshSAT();
                        RedrawStatus(1);
                    }
                } else {
                    inBackground = 1;
                    InitCursor();
                    cursorHidden = 0;
                    ShowTheCursor();
                    SwitchedOut(&ev);
                    if (gameInProgress && gameLoaded)
                        RefreshSAT();
                }
            }
            break;
        case nullEvent:
            if (gSystemVersion < kMacOSXSystemVersion && mBarHidden && SWIsWindowInForeground(gSpriteWorld))
                KeepMenuBarHidden(gSpriteWorld->windowFrameP->framePort);
            exitLoop = true;
            break;
        }
        if (tickCount > 0 && i >= tickCount)
            exitLoop = true;
    }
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
// i386 0x00055710 ppc 0x0005d994
void EVNoteAlert(const unsigned char *text)
{
    Boolean done;
    Rect box;
    short itemHit;
    short itemType;
    Handle item;
    Str255 str;

    done = 0;
    alertDialog = NULL;
    alertDialog = GetNewDialog(kNoteAlertDlogID, NULL, (WindowRef)-1L);
    if (alertDialog == NULL)
        return;
    SetPort(GetDialogPort(alertDialog));
    SetDialogDefaultItem(alertDialog, kAlertOKItem);
    ShowWindow(GetDialogWindow(alertDialog));
    SetPort(GetDialogPort(alertDialog));
    SelectWindow(GetDialogWindow(alertDialog));
    SetPort(GetDialogPort(alertDialog));
    DrawDialog(alertDialog);
    FrameDefaultButton(alertDialog, kAlertOKItem);
    strncpy((char *)str, (const char *)text, 254);
    GetDialogItem(alertDialog, kAlertTextItem, &itemType, &item, &box);
    SetDialogItemText(item, str);
    FlushEvents(everyEvent - diskMask, 0);
    ShowTheCursor();
    do {
        ModalDialog(NULL, &itemHit);
        if (itemHit == kAlertOKItem)
            done = 1;
    } while (!done);
    HideWindow(GetDialogWindow(alertDialog));
    DisposeDialog(alertDialog);
    alertDialog = NULL;
}

// i386 0x0005558c ppc 0x0005d84c
Boolean EVYesNoDialog(unsigned char *text)
{
    Boolean done;
    Boolean result;
    Rect box;
    short itemHit;
    short itemType;
    Handle item;
    Str255 str;

    done = 0;
    alertDialog = NULL;
    alertDialog = GetNewDialog(kYesNoDlogID, NULL, (WindowRef)-1L);
    if (alertDialog == NULL)
        return 0;
    SetDialogDefaultItem(alertDialog, kAlertOKItem);
    ShowWindow(GetDialogWindow(alertDialog));
    SelectWindow(GetDialogWindow(alertDialog));
    SetPort(GetDialogPort(alertDialog));
    FrameDefaultButton(alertDialog, kAlertOKItem);
    strncpy((char *)str, (const char *)text, 254);
    GetDialogItem(alertDialog, kAlertTextItem, &itemType, &item, &box);
    SetDialogItemText(item, str);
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
    HideWindow(GetDialogWindow(alertDialog));
    DisposeDialog(alertDialog);
    alertDialog = NULL;
    SWSetPortToWindow(gSpriteWorld);
    return result;
}

// i386 0x000552a3 ppc 0x0005d610
Boolean EVTextInputDialog(unsigned char *prompt, unsigned char *initial, short maxLen)
{
    Boolean result;
    Boolean done;
    Str255 text;
    short itemHit;
    Rect box;
    Handle item;
    short itemType;
    short len;

    done = 0;
    alertDialog = NULL;
    alertDialog = GetNewDialog(kTextInputDlogID, NULL, (WindowRef)-1L);
    if (alertDialog == NULL)
        return 0;
    SetDialogDefaultItem(alertDialog, kAlertOKItem);
    ShowWindow(GetDialogWindow(alertDialog));
    SelectWindow(GetDialogWindow(alertDialog));
    SetPort(GetDialogPort(alertDialog));
    FrameDefaultButton(alertDialog, kAlertOKItem);
    GetDialogItem(alertDialog, kAlertTextItem, &itemType, &item, &box);
    SetDialogItemText(item, prompt);
    strncpy((char *)text, (const char *)initial, 254);
    GetDialogItem(alertDialog, kInputTextItem, &itemType, &item, &box);
    SetDialogItemText(item, text);
    SelectDialogItemText(alertDialog, kInputTextItem, 0, 254);
    FlushEvents(everyEvent - diskMask, 0);
    ShowTheCursor();
    do {
        ModalDialog(NULL, &itemHit);
        if (itemHit == kAlertOKItem) {
            GetDialogItem(alertDialog, kInputTextItem, &itemType, &item, &box);
            GetDialogItemText(item, text);
            PtoCstr(text);
            len = strlen((char *)text);
            if (len <= maxLen) {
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
// i386 0x0004f425 ppc 0x000580cc
Boolean RetrieveMenuIcon(short picID, CGrafPtr dest, Rect *destRect)
{
    short i;
    short slot;
    unsigned long oldest;
    PicHandle pic;
    CGrafPtr savedPort;
    Boolean noPicture;

    noPicture = false;
    slot = -1;
    for (i = 0; i < kPictCacheSlots; i++) {
        if (iconCache[i].picID == -1)
            slot = i;
        if (iconCache[i].picID == picID) {
            CopyBits(GetPortBitMapForCopyBits(iconsPort.world), GetPortBitMapForCopyBits(dest),
                     &listPicOffRect[i], destRect, srcCopy, NULL);
            iconCache[i].stamp = TickCount();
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
    SetPort(iconsPort.world);
    ForeColor(blackColor);
    pic = GetPicture(picID);
    if (pic != NULL) {
        DrawPicHandle(pic, &listPicOffRect[slot]);
        ReleaseResource((Handle)pic);
        iconCache[slot].picID = picID;
        iconCache[slot].stamp = TickCount();
        noPicture = false;
    } else {
        PaintRect(&listPicOffRect[slot]);
        noPicture = true;
    }
    SetPort(savedPort);
    CopyBits(GetPortBitMapForCopyBits(iconsPort.world), GetPortBitMapForCopyBits(dest),
             &listPicOffRect[slot], destRect, srcCopy, NULL);
    return noPicture;
}

/* the game comes to the front */
// i386 0x000513a4 ppc 0x00059ca0
void SwitchedIn(EventRecord *ev)
{
    ProcessSerialNumber psn;

    if (GetCurrentProcess(&psn) != procNotFound)
        SetFrontProcess(&psn);
    inBackground = 0;
    lastFPSUpdateTime = 0;
    fpsCounter = 0;
    gSpeedMult = 1.0;
    InitCursor();
    cursorHidden = 0;
    ShowTheCursor();
    if (introMusicMovie != NULL)
        introMusicPaused = 0;
}

/* another program comes to the front */
// i386 0x0004f381 ppc 0x00057ff8
void SwitchedOut(EventRecord *ev)
{
    inBackground = 1;
    if (introMusicMovie != NULL)
        introMusicPaused = 1;
    if (warpUpSnd[0] != NULL && ST_IsSoundPlaying(warpUpSnd[0]) != 0)
        ST_HaltSound(warpUpSnd[0]);
    if (warpUpSnd[1] != NULL && ST_IsSoundPlaying(warpUpSnd[1]) != 0)
        ST_HaltSound(warpUpSnd[1]);
    InitCursor();
    cursorHidden = 0;
    ShowTheCursor();
    SWSetPortToWindow(gSpriteWorld);
    ForeColor(blackColor);
    BackColor(whiteColor);
}

// i386 0x00051420 ppc 0x00059d54
void RefreshWindowBuffer(void)
{
    SWSetPortToWorkArea(gSpriteWorld);
    if (gameLoaded && gameInProgress)
        SetSystemBackgroundColor();
    else
        ForeColor(blackColor);
    PaintRect(&gSpriteWorld->workFrameP->frameRect);
    ForeColor(blackColor);
    SWSetPortToWindow(gSpriteWorld);
    if (useLegacyRenderingPipeline) {
        SetRetainedWindow(gWind, false);
        CopyBits((BitMapPtr)*GetPortPixMap(gSpriteWorld->workFrameP->framePort),
                 (BitMapPtr)*GetPortPixMap(GetWindowPort(gWind)),
                 &gSpriteWorld->workFrameP->frameRect,
                 &gSpriteWorld->windowFrameP->frameRect,
                 srcCopy, NULL);
        QDFlushPortBuffer(GetWindowPort(gWind), NULL);
        SetRetainedWindow(gWind, true);
        QDFlushPortBuffer(GetWindowPort(gWind), NULL);
    } else {
        QDFlushPortBuffer(GetWindowPort(gWind), NULL);
    }
}

pascal Boolean CapturedAssignmentFilter(long unused, EventRecord *ev, short *itemHit);

#define kCaptureDlogID 1018
#define kCapturePictID 8516
#define kCaptureStrIdx 118

#define kCaptureOwnItem    1
#define kCaptureEscortItem 2
#define kCaptureTextItem   3

/* true: the player takes the ship for his own, false: as an escort */
// i386 0x0005b508 ppc 0x000635a8
Boolean DoCapturedShipAssignmentDialog(void)
{
    Boolean done;
    Boolean result;
    short itemHit;

    done = 0;
    captureDialog = NULL;
    captureDialog = GetNewDialog(kCaptureDlogID, NULL, (WindowRef)-1L);
    if (captureDialog == NULL)
        return 0;
    captureBackgroundPic = GetPicture(kCapturePictID);
    CenterWindow(GetDialogWindow(captureDialog), gWind);
    ShowWindowNoFlash(GetDialogWindow(captureDialog));
    SetPort(GetDialogPort(captureDialog));
    CapturedAssignmentDialogUpdate();
    SelectWindow(GetDialogWindow(captureDialog));
    BringToFront(GetDialogWindow(captureDialog));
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
        ReleaseResource((Handle)captureBackgroundPic);
        captureBackgroundPic = NULL;
    }
    return result;
}

// i386 0x00051782 ppc 0x0005a024
pascal Boolean CapturedAssignmentFilter(long unused, EventRecord *ev, short *itemHit)
{
    Point where;
    short button;
    short key;

    if (ev->what == keyDown) {
        key = (ev->message & keyCodeMask) >> 8;
        if (key == kMKeyCode) {
            *itemHit = kCaptureOwnItem;
            return 1;
        }
        if (key == kEKeyCode) {
            *itemHit = kCaptureEscortItem;
            return 1;
        }
    }
    if (ev->what == mouseDown) {
        where = ev->where;
        GlobalToLocal(&where);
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
    if (ev->what == updateEvt) {
        BeginUpdate(GetDialogWindow(captureDialog));
        CapturedAssignmentDialogUpdate();
        EndUpdate(GetDialogWindow(captureDialog));
    }
    return 0;
}

// i386 0x0005157d ppc 0x00059e90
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
    ForeColor(blackColor);
    PaintDialogBackground(captureDialog, captureBackgroundPic);
    ForeColor(whiteColor);
    BackColor(blackColor);
    GetDialogItem(captureDialog, kCaptureTextItem, &itemType, &item, &box);
    strcpy(text, "");
    StrcatIndCString(text, kGameStrList, kCaptureStrIdx);
    TETextBox(text, strlen(text), &box, 0);
    ForeColor(blackColor);
    BackColor(whiteColor);
    DrawCapAssignButtons(-1);
    SWSetPortToWindow(gSpriteWorld);
    SetPort(GetDialogPort(captureDialog));
    ForeColor(blackColor);
    CopyLoadPortToDialog(captureDialog, GetWindowVisRgn(GetDialogWindow(captureDialog)));
}

#define kTextPictDlogID        3004  /* with room for a picture */
#define kTextPlainDlogID       3003
#define kTextDlgBackdropPictID 8524  /* top, middle and bottom */
#define kTextDlgSinglePictID   8527
#define kTextDlgMinHeight      48
#define kTextDlgSlackMargin    16
#define kTextDlgRecentre       0.3
#define kScrollLineStep        10

#define kTextPictItem 2
#define kTextTextItem 3
#define kTextMapItem  4

/* what lies behind a text dialog while the game is paused */
#define RepaintMainScreen() \
    { \
        if (showingIntroText) { \
            SetGWorldContainer(&loadPort); \
            ForeColor(blackColor); \
            PaintRect(&loadPort.bounds); \
            SWSetPortToWindow(gSpriteWorld); \
            ForeColor(blackColor); \
            PaintRect(GetWindowPortRect(gWind)); \
        } else { \
            mainScreenBackgroundDirty = 1; \
            MainScreenUpdate(kUpdateWindow); \
        } \
    }

/* shows textShowString; allowMap: with a button for the map */
// i386 0x0005a752 ppc 0x000628d4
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
    FontInfo fontInfo;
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
                RefreshSAT();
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
        textDialog = GetNewDialog(kTextPictDlogID, NULL, (WindowRef)-1L);
    } else {
        textDialog = GetNewDialog(kTextPlainDlogID, NULL, (WindowRef)-1L);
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
    SetPort(GetDialogPort(textDialog));
    GetDialogItem(textDialog, kTextTextItem, &itemType, &item, &box);
    textDialogTextHandle = TENew(&box, &box);
    (*textDialogTextHandle)->txFont = smallTextFont;
    (*textDialogTextHandle)->txSize = smallTextSize;
    TextFont((*textDialogTextHandle)->txFont);
    TextSize((*textDialogTextHandle)->txSize);
    TESetLineMetrics(textDialogTextHandle, fontInfo);
    TESetText(textShowString, strlen(textShowString), textDialogTextHandle);
    textHeight = TEGetHeight((*textDialogTextHandle)->nLines, 1, textDialogTextHandle);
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
        SizeWindow(GetDialogWindow(textDialog), box.right - box.left, box.bottom - box.top, true);
        pt.h = pt.v = 0;
        LocalToGlobal(&pt);
        pt.v += slack * kTextDlgRecentre;
        MoveWindow(GetDialogWindow(textDialog), pt.h, pt.v, true);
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
    CenterWindow(GetDialogWindow(textDialog), gWind);
    ShowWindowNoFlash(GetDialogWindow(textDialog));
    SetPort(GetDialogPort(textDialog));
    lastTextScrollTime = TickCount();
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
    SelectWindow(GetDialogWindow(textDialog));
    BringToFront(GetDialogWindow(textDialog));
    ShowTheCursor();

    if (gPause)
        RepaintMainScreen();
    if (screenFaded) {
        if (gPause) {
            RepaintMainScreen();
        } else {
            RefreshSAT();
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
                SetPort(GetDialogPort(portDialog));
                InvalWindowRect(GetDialogWindow(portDialog), GetDialogPortRect(portDialog));
                PortDialogUpdate();
            }
            if (redrawMission) {
                SetPort(GetDialogPort(missionDialog));
                InvalWindowRect(GetDialogWindow(missionDialog), GetDialogPortRect(missionDialog));
            }
            SetPort(GetDialogPort(textDialog));
            InvalWindowRect(GetDialogWindow(textDialog), GetDialogPortRect(textDialog));
            TextDialogUpdate();
        }
        SetPort(GetDialogPort(textDialog));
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
            ReleaseResource((Handle)textDialogBackgroundPic[i]);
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
                RefreshSAT();
                RedrawStatus(1);
            }
            FadeScreenIn();
        }
    }
}

/* sets canBuy for selShipyardItem */
// i386 0x0004f5eb ppc 0x000582b4
void CalcShipCanBuy(void)
{
    long price;
    long need;
    long tradeIn;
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
// i386 0x00051a2c ppc 0x0005a340
void SetupListRects(Rect *box)
{
    short i;
    short col;
    short row;

    for (i = 0; i < kGridCells; i++) {
        row = i / kGridCols;
        col = i % kGridCols;
        SetRect(&listScreenRect[i], col * kGridStepWide + box->left, row * kGridStepHigh + box->top,
                (col + 1) * kGridStepWide + box->left + 1,
                (row + 1) * kGridStepHigh + box->top + 1);
        col = (listScreenRect[i].right + listScreenRect[i].left) / 2;
        row = (listScreenRect[i].top + listScreenRect[i].bottom) / 2;
        SetRect(&listPicScreenRect[i], col - 16, row - 24, col + 16, row + 8);
    }
    for (i = 0; i < kPictCacheSlots; i++)
        SetRect(&listPicOffRect[i], i * kMenuIconSize, 0, (i + 1) * kMenuIconSize, kMenuIconSize);
}

#define kScrollTicksToLines 0.01667 /* about 1/60 */

// i386 0x00051839 ppc 0x0005a10c
void ScrollDialogText(DialogPtr dlg, short item, TEHandle hTE, short dv, Boolean force)
{
    Rect box;
    short type;
    Handle handle;
    short savedTop;
    short delta;

    if (!force) {
        delta = dv * (float)(TickCount() - lastTextScrollTime) * kScrollTicksToLines;
        dv = delta;
        if (dv == 0)
            return;
    }

    SetGWorldContainer(&loadPort);
    savedTop = (*hTE)->destRect.top;
    (*hTE)->inPort = loadPort.world;
    ForeColor(whiteColor);
    BackColor(blackColor);
    TEPinScroll(0, dv, hTE);
    ForeColor(blackColor);
    BackColor(whiteColor);
    (*hTE)->inPort = GetDialogPort(textDialog); /* BUG: dlg is meant: a mission's offer has no textDialog */
    lastTextScrollTime = TickCount();
    SetPort(GetDialogPort(dlg));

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
    SetPort(GetDialogPort(dlg));
    ForeColor(blackColor);
    CopyBits(GetPortBitMapForCopyBits(loadPort.world), GetPortBitMapForCopyBits(GetDialogPort(dlg)),
             &box, &box, srcCopy, NULL);
}

#define kScrollPageStep 250

// i386 0x00051f77 ppc 0x0005a820
pascal Boolean TextDialogFilter(long unused, EventRecord *ev, short *itemHit)
{
    Rect box;
    Point where;
    short itemType;
    Handle item;
    short button;
    short key;

    if (ev->what == keyDown || ev->what == autoKey) {
        QuickKeyCheckHandler();
        if (QuickKeyCheck(keyPrefs.map)) {
            *itemHit = kTextMapItem;
            return 1;
        }
        key = (ev->message & keyCodeMask) >> 8;
        if (ev->what == keyDown) {
            if (IsDoneKey(key)) {
                *itemHit = kTextOkItem;
                return 1;
            }
        }
        if (canScrollTextUp) {
            if (key == kUpArrowKeyCode) {
                *itemHit = kTextScrollUpItem;
                return 1;
            }
            if (key == kHomeKeyCode) {
                ScrollDialogText(textDialog, kTextTextItem, textDialogTextHandle, kScrollToEnd, 1);
                *itemHit = -1;
                canScrollTextUp = 0;
                return 1;
            }
            if (key == kPageUpKeyCode) {
                ScrollDialogText(textDialog, kTextTextItem, textDialogTextHandle, kScrollPageStep, 1);
                *itemHit = -1;
                return 1;
            }
        }
        if (canScrollTextDown) {
            if (key == kDownArrowKeyCode) {
                *itemHit = kTextScrollDownItem;
                return 1;
            }
            if (key == kEndKeyCode) {
                ScrollDialogText(textDialog, kTextTextItem, textDialogTextHandle, -kScrollToEnd, 1);
                *itemHit = -1;
                canScrollTextDown = 0;
                return 1;
            }
            if (key == kPageDownKeyCode) {
                ScrollDialogText(textDialog, kTextTextItem, textDialogTextHandle, -kScrollPageStep, 1);
                *itemHit = -1;
                return 1;
            }
        }
    }
    if (ev->what == mouseDown) {
        SetPort(GetDialogPort(textDialog));
        where = ev->where;
        GlobalToLocal(&where);
        if (canScrollTextUp) {
            GetDialogItem(textDialog, kTextScrollUpItem, &itemType, &item, &box);
            if (PtInRect(where, &box) && canScrollTextUp) {
                lastTextScrollTime = TickCount();
                while (StillDown()) {
                    BusyIdle();
                    ScrollDialogText(textDialog, kTextTextItem, textDialogTextHandle, 1, 1);
                    SetPort(GetDialogPort(textDialog));
                    DrawTextButtons(1);
                    while (lastTextScrollTime == TickCount() && StillDown())
                        BusyIdle();
                }
                SetPort(GetDialogPort(textDialog));
                DrawTextButtons(-1);
                *itemHit = -1;
                return 1;
            }
        }
        if (canScrollTextDown) {
            GetDialogItem(textDialog, kTextScrollDownItem, &itemType, &item, &box);
            if (PtInRect(where, &box) && canScrollTextDown) {
                lastTextScrollTime = TickCount();
                while (StillDown()) {
                    BusyIdle();
                    ScrollDialogText(textDialog, kTextTextItem, textDialogTextHandle, -1, 1);
                    SetPort(GetDialogPort(textDialog));
                    DrawTextButtons(2);
                    while (lastTextScrollTime == TickCount() && StillDown())
                        BusyIdle();
                }
                SetPort(GetDialogPort(textDialog));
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
        SetPort(GetDialogPort(textDialog));
        DrawTextButtons(-1);
        return 1;
    }
    if (ev->what == updateEvt) {
        if (gPause != 0)
            mainScreenBackgroundDirty = 1;
        BeginUpdate(GetDialogWindow(textDialog));
        TextDialogUpdate();
        EndUpdate(GetDialogWindow(textDialog));
    }
    return 0;
}

// i386 0x00051b40 ppc 0x0005a474
void TextDialogUpdate(void)
{
    PicHandle loaded;
    Rect r;
    Rect r2;
    short itemType;
    Handle item;

    SetGWorldContainer(&loadPort);
    ForeColor(blackColor);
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
            OffsetRectToDialog(&r, textDialog);
            DrawPicHandle(textDialogBackgroundPic[kBackdropMiddle], &r);
        }
        if (textDialogBackgroundPic[kBackdropTop] != NULL) {
            QDGetPictureBounds(textDialogBackgroundPic[kBackdropTop], &r);
            OffsetRect(&r, -r.left, -r.top);
            OffsetRectToDialog(&r, textDialog);
            DrawPicHandle(textDialogBackgroundPic[kBackdropTop], &r);
        }
        if (textDialogBackgroundPic[kBackdropBottom] != NULL) {
            QDGetPictureBounds(textDialogBackgroundPic[kBackdropBottom], &r);
            OffsetRect(&r, -r.left, -r.top);
            OffsetRectToDialogBottom(&r, textDialog);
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
            ReleaseResource((Handle)loaded);
        }
    }
    (*textDialogTextHandle)->inPort = loadPort.world;
    GetDialogItem(textDialog, kTextTextItem, &itemType, &item, &r);
    ForeColor(whiteColor);
    BackColor(blackColor);
    TEUpdate(&r, textDialogTextHandle);
    ForeColor(blackColor);
    BackColor(whiteColor);
    (*textDialogTextHandle)->inPort = GetDialogPort(textDialog);
    SWSetPortToWindow(gSpriteWorld);
    SetPort(GetDialogPort(textDialog));
    GetDialogItem(textDialog, kTextOkItem, &itemType, &item, &r);
    ForeColor(blackColor);
    CopyLoadPortToDialog(textDialog, NULL);
}

#define kPlayerInfoDlogID      1017
#define kPlayerInfoFirstPictID 8518  /* top, middle and bottom */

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

/* unused */
// i386 0x0005a749 ppc 0x000628d0
void MyModalDialogIsland(DialogPtr dlg, void *eventProc, short *itemHit, short *modifiers)
{
    MyModalDialog(dlg, eventProc, itemHit, modifiers);
}

// i386 0x0005a00a ppc 0x00062244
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
    FontInfo fontInfo;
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
    infoDialog = GetNewDialog(kPlayerInfoDlogID, NULL, (WindowRef)-1L);
    if (infoDialog == NULL)
        return;
    for (i = 0; i < kBackdropPicts; i++)
        playerInfoBackgroundPic[i] = GetPicture(kPlayerInfoFirstPictID + i);
    SetPort(GetDialogPort(infoDialog));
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
    TESetLineMetrics(textDialogTextHandle, fontInfo);
    tallest = -1;
    for (i = 0; i < kInfoTexts; i++) {
        TESetText(&playerInfoText[i], strlen((char *)&playerInfoText[i]), textDialogTextHandle);
        TECalText(textDialogTextHandle);
        height = ((*textDialogTextHandle)->nLines + 2) * (*textDialogTextHandle)->lineHeight;
        if (height > tallest || tallest <= 0)
            tallest = height;
    }
    TEDispose(textDialogTextHandle);
    boxHeight = textBox.bottom - textBox.top;
    if (tallest > boxHeight) {
        delta = tallest - boxHeight + 4;
        r = windowRect;
        r.bottom += delta;
        SizeWindow(GetDialogWindow(infoDialog), r.right - r.left, r.bottom - r.top, true);
        pt.h = pt.v = 0;
        LocalToGlobal(&pt);
        pt.v -= delta * 0.5;
        MoveWindow(GetDialogWindow(infoDialog), pt.h, pt.v, true);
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
    CenterWindow(GetDialogWindow(infoDialog), gWind);
    ShowWindowNoFlash(GetDialogWindow(infoDialog));
    SetPort(GetDialogPort(infoDialog));
    FlushEvents(everyEvent - diskMask, 0);
    InvalWindowRect(GetDialogWindow(infoDialog), GetDialogPortRect(infoDialog));
    PlayerInfoDialogUpdate();
    SelectWindow(GetDialogWindow(infoDialog));
    BringToFront(GetDialogWindow(infoDialog));
    do {
        if (gQuit != 0)
            done = 1;
        MyModalDialog(infoDialog, PlayerInfoFilter, &itemHit, 0);
        if (itemHit == kInfoDoneItem)
            done = 1;
        if (itemHit >= kInfoGeneralPageItem && itemHit <= kInfoRanksPageItem) {
            selPlayerInfoMode = itemHit - 1;
            InvalWindowRect(GetDialogWindow(infoDialog), GetDialogPortRect(infoDialog));
        }
        if (itemHit == kInfoJettisonItem && selPlayerInfoMode == kInfoCargoPage) {
            if (PlayerHasJettisonableCargo()) {
                GetIndString(buf, kGameStrList, kStrJettisonQuestion);
                if (EVYesNoDialog(buf)) {
                    JettisonCargo(1);
                    done = 1;
                }
            }
            InvalWindowRect(GetDialogWindow(infoDialog), GetDialogPortRect(infoDialog));
        }
    } while (!done);
    SWSetPortToWindow(gSpriteWorld);
    while (KeyCheck(keyPrefs.playerInfo))
        BusyIdle();
    DisposeDialogNoFlash(infoDialog);
    infoDialog = NULL;
    for (i = 0; i < kBackdropPicts; i++) {
        if (playerInfoBackgroundPic[i] != NULL) {
            ReleaseResource((Handle)playerInfoBackgroundPic[i]);
            playerInfoBackgroundPic[i] = NULL;
        }
    }
    SWSetPortToWindow(gSpriteWorld);
    RefreshSAT();
    FlushEvents(kClickEvents, 0);
}

// i386 0x00053ae9 ppc 0x0005c1b8
pascal Boolean PlayerInfoFilter(long unused, EventRecord *ev, short *itemHit)
{
    Point where;
    short button;
    short key;

    if (ev->what == keyDown || ev->what == autoKey) {
        key = (ev->message & keyCodeMask) >> 8;
        if (key == kTabKeyCode) {
            if ((ev->modifiers & shiftKey) != 0)
                selPlayerInfoMode--;
            else
                selPlayerInfoMode++;
            if (selPlayerInfoMode > kPlayerInfoPages)
                selPlayerInfoMode = 1;
            if (selPlayerInfoMode < 1)
                selPlayerInfoMode = kPlayerInfoPages;
            InvalWindowRect(GetDialogWindow(infoDialog), GetDialogPortRect(infoDialog));
            *itemHit = selPlayerInfoMode + 1;
            return 1;
        }
        if (ev->what == keyDown) {
            if (key == kEnterKeyCode || key == kReturnKeyCode || key == kEscapeKeyCode || KeyCheck(keyPrefs.playerInfo)) {
                *itemHit = kInfoDoneItem;
                return 1;
            }
        }
    }
    if (ev->what == mouseDown) {
        where = ev->where;
        GlobalToLocal(&where);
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
    if (ev->what == updateEvt) {
        BeginUpdate(GetDialogWindow(infoDialog));
        PlayerInfoDialogUpdate();
        EndUpdate(GetDialogWindow(infoDialog));
        return 0;
    }
    return 0;
}

#define DrawPlayerInfoLabel(h, y, drawLabel) \
    { \
        RGBForeColor(&rgbLightGrey); \
        MoveTo(box.left + h, box.top + y); \
        drawLabel; \
        ForeColor(whiteColor); \
        MoveTo(box.left + h + 75, box.top + y); \
    }

// i386 0x0005244f ppc 0x0005ac78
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
    long stellarWorth;
    long escortWorth;
    short n;
    short count;
    Boolean onMission;

    SetGWorldContainer(&loadPort);
    ForeColor(blackColor);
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
        OffsetRectToDialog(&box, infoDialog);
        DrawPicHandle(playerInfoBackgroundPic[kBackdropMiddle], &box);
    }

    if (playerInfoBackgroundPic[kBackdropTop] != NULL) {
        QDGetPictureBounds(playerInfoBackgroundPic[kBackdropTop], &box);
        OffsetRect(&box, -box.left, -box.top);
        OffsetRectToDialog(&box, infoDialog);
        DrawPicHandle(playerInfoBackgroundPic[kBackdropTop], &box);
    }

    if (playerInfoBackgroundPic[kBackdropBottom] != NULL) {
        QDGetPictureBounds(playerInfoBackgroundPic[kBackdropBottom], &box);
        OffsetRect(&box, -box.left, -box.top);
        OffsetRectToDialogBottom(&box, infoDialog);
        DrawPicHandle(playerInfoBackgroundPic[kBackdropBottom], &box);
    }

    TextFont(smallTextFont);
    TextSize(smallTextSize);
    GetDialogItem(infoDialog, kInfoTextItem, &itemType, &itemHandle, &box);
    if (RectInRgn(&box, GetWindowVisRgn(GetDialogWindow(infoDialog)))) {
        if (selPlayerInfoMode == kInfoGeneralPage) {
            DrawPlayerInfoLabel(5, 12, DrawIndString(kGameStrList, kStrPilotName));
            DrawString(playerName);

            DrawPlayerInfoLabel(5, 28, DrawIndString(kGameStrList, kStrCurrentDate));
            DateToMedString(gameTime, buf);
            CtoPstr((char *)buf);
            DrawString((const unsigned char *)buf);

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
            NumToString(ShipTurnRate(shipData) * 30.0f, (StringPtr)buf);
            DrawString((const unsigned char *)buf);
            DrawIndString(kGameStrList, kStrDegreesPerSec);

            DrawPlayerInfoLabel(205, 60, DrawIndString(kGameStrList, kStrAccelRate));
            NumToString(ShipAccelRate(shipData) * 2500.0, (StringPtr)buf);
            DrawString((const unsigned char *)buf);

            DrawPlayerInfoLabel(205, 76, DrawIndString(kGameStrList, kStrMaxSpeed));
            if (strictPlay)
                NumToString(ShipMaxSpeed(shipData) * 100.0f, (StringPtr)buf);
            else /* the type's own speed: ShipMaxSpeed gives the player 1.5 times as much */
                NumToString(ShipMaxSpeed(shipData) * 100.0f * (2.0 / 3.0), (StringPtr)buf);
            DrawString((const unsigned char *)buf);

            RGBForeColor(&rgbLightGrey);
            MoveTo(box.left + 205, box.top + 92);
            pstrcpy((StringPtr)buf, creditsString);
            if (buf[0] > 0)
                buf[1] = toupper(buf[1]);
            DrawString((const unsigned char *)buf);
            DrawString("\p:");
            ForeColor(whiteColor);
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
                    ForeColor(whiteColor);
                    DrawCommaNumber(escortWorth - stellarWorth);
                } else if (escortWorth != 0) {
                    DrawIndString(kGameStrList, kStrNet);
                    DrawString("\p ");
                    DrawIndString(kGameStrList, kStrIncome);
                    DrawString("\p  ");
                    ForeColor(whiteColor);
                    DrawCommaNumber(stellarWorth - escortWorth);
                } else {
                    DrawIndString(kGameStrList, kStrIncome);
                    DrawString("\p  ");
                    ForeColor(whiteColor);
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
                ForeColor(blackColor);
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
                DrawCenteredText((StringPtr)buf, box.left, box.right, box.top + 55);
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
                ForeColor(blackColor);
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
                DrawCenteredText((StringPtr)buf, box.left, box.right, box.top + 55);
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
                ForeColor(blackColor);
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
                DrawCenteredText((StringPtr)buf, box.left, box.right, box.top + 55);
            }
        }
    }

    DrawPlayerInfoButtons(selPlayerInfoMode, -1);
    SWSetPortToWindow(gSpriteWorld);
    SetPort(GetDialogPort(infoDialog));
    ForeColor(blackColor);
    CopyLoadPortToDialog(infoDialog, GetWindowVisRgn(GetDialogWindow(infoDialog)));
}

// i386 0x00053cb8 ppc 0x0005c3e4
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
    long tradeIn;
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
                        StrcatIndCString(playerInfoText[1], kDateNumberStrList, 2 + kNumberWordBase);
                    } else if (outfitQty[i] == 3) {
                        StrcatIndCString(playerInfoText[1], kDateNumberStrList, 3 + kNumberWordBase);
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
                    StrcatIndCString(playerInfoText[2], kDateNumberStrList, 2 + kNumberWordBase);
                } else if (outfitQty[i] == 3) {
                    StrcatIndCString(playerInfoText[2], kDateNumberStrList, 3 + kNumberWordBase);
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

/* before Mac OS X alone, which marks the button itself */
// i386 0x00055200 ppc 0x0005d578
void FrameDefaultButton(DialogPtr dlg, short itemNo)
{
    short itemType;
    Handle item;
    Rect box;

    if (gSystemVersion < kMacOSXSystemVersion) {
        SetPort(GetDialogPort(dlg));
        GetDialogItem(dlg, itemNo, &itemType, &item, &box);
        PenSize(3, 3);
        InsetRect(&box, -4, -4);
        FrameRoundRect(&box, 16, 16);
    }
}

/* the price at a port: lower where the port's technology is above the item's, rounded */
// i386 0x0004e6cd ppc 0x000572e4
long ApplyPriceAndTechnologyFlux(long cost, float multiplier, short itemTech, short portTech)
{
    long price;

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

// i386 0x000558b2 ppc 0x0005dae4
void HideTheMenuBar(void)
{
    if (!settings.windowed)
        SetSystemUIMode(kUIModeAllHidden, kUIOptionAutoShowMenuBar);
}

// i386 0x0005588b ppc 0x0005dac4
void ShowTheMenuBar(void)
{
    if (!settings.windowed)
        SetSystemUIMode(kUIModeNormal, 0);
}

// i386 0x00060266 ppc 0x00067fb8
void StartLoopingMovie(const unsigned char *name, void *window, Rect *box)
{
    HFSUniStr255 uniName;
    FSRef ref;
    Handle dataRef;
    OSType dataRefType;
    TimeBase timeBase;
    long flags;
    short movieResId = -1;

    introMusicMovie = NULL; /* already so: the intro's music is long over */
    if (settings.noMovies != 0)
        return;
    if (loopingMovie != NULL)
        EndLoopingMovie();

    HFSNameGetUnicodeName(name, kTextEncodingUnknown, &uniName);
    if ((FSMakeFSRefUnicode(&pluginsFolder, uniName.length, uniName.unicode,
                            kTextEncodingUnknown, &ref) == noErr
         || FSMakeFSRefUnicode(&novaFilesFolder, uniName.length, uniName.unicode,
                               kTextEncodingUnknown, &ref) == noErr)
        && QTNewDataReferenceFromFSRef(&ref, 0, &dataRef, &dataRefType) == noErr
        && NewMovieFromDataRef(&loopingMovie, newMovieActive, &movieResId, dataRef, dataRefType) == noErr) {

        SetMovieGWorld(loopingMovie, GetCWindowGrafPort(window), 0);
        SetMovieBox(loopingMovie, box);
        SetMoviePlayHints(loopingMovie, hintsLoop, hintsLoop);
        timeBase = GetMovieTimeBase(loopingMovie);
        flags = GetTimeBaseFlags(timeBase);
        flags |= loopTimeBase;
        SetTimeBaseFlags(timeBase, flags);
        GoToBeginningOfMovie(loopingMovie);
        SetMovieRate(loopingMovie, 0x10000);
        StartMovie(loopingMovie);
    } else
        loopingMovie = NULL;
}

/* to be called often while such a movie runs */
// i386 0x000558d9 ppc 0x0005db04
void LoopingMovieIdle(void)
{
    EventRecord ev;

    if (loopingMovie != NULL) {
        MoviesTask(loopingMovie, 0);
        WaitNextEvent(0, &ev, gameLoaded && inBackground ? kBackgroundSleep : 0, NULL);
    }
}

// i386 0x00055934 ppc 0x0005db80
void EndLoopingMovie(void)
{
    if (loopingMovie != NULL) {
        DisposeMovie(loopingMovie);
        loopingMovie = NULL;
    }
}

// i386 0x00055957 ppc 0x0005dbc4
void PlayQTMovie(unsigned char *name, unsigned char doubled, unsigned char fade)
{
    short dw;
    short dh;
    short w;
    short h;
    HFSUniStr255 uniName;
    FSRef ref;
    Handle dataRef;
    OSType dataRefType;
    Movie movie;
    short movieResId = -1;
    Rect scaled;
    Rect r;
    Rect box;
    WindowRef win;
    float ratio;
    unsigned long last;
    EventRecord ev;
    OSErr err;

    if (settings.noMovies != 0)
        return;
    HFSNameGetUnicodeName(name, kTextEncodingUnknown, &uniName);
    if (FSMakeFSRefUnicode(&pluginsFolder, uniName.length, uniName.unicode,
                           kTextEncodingUnknown, &ref) != noErr
        && FSMakeFSRefUnicode(&novaFilesFolder, uniName.length, uniName.unicode,
                              kTextEncodingUnknown, &ref) != noErr)
        return;
    if (QTNewDataReferenceFromFSRef(&ref, 0, &dataRef, &dataRefType) != noErr)
        return;
    if (NewMovieFromDataRef(&movie, newMovieActive, &movieResId, dataRef,
                            dataRefType) != noErr)
        return;

    if (fade != 0) {
        FadeScreenOut();
        HideTheCursor();
    }
    GetMovieBox(movie, &box);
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
    SetMovieBox(movie, &box);

    if (fade != 0)
        r = *GetCWindowPortRect(gWind);
    else
        r = box;
    win = NewCWindow(NULL, &r, "\p", false, plainDBox, NULL, true, -1);
    CenterWindow(win, gWind);
    ShowWindowNoFlash(win);
    SetPort(GetWindowPort(win));
    ForeColor(blackColor);
    PaintRect(GetWindowPortRect(win));
    QDFlushPortBuffer(GetWindowPort(win), NULL);
    SelectWindow(win);
    BringToFront(win);
    ForeColor(blackColor);
    PaintRect(GetWindowPortRect(win));
    QDFlushPortBuffer(GetWindowPort(win), NULL);
    SetMovieGWorld(movie, GetCWindowGrafPort(win), 0);
    w = GetWindowPortRect(win)->right - GetWindowPortRect(win)->left;
    h = GetWindowPortRect(win)->bottom - GetWindowPortRect(win)->top;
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
    CenterRect(&box, GetWindowPortRect(win));
    SetMovieBox(movie, &box);

    GoToBeginningOfMovie(movie);
    LoadMovieIntoRam(movie, 0, GetMovieDuration(movie), 0);
    if (fade != 0)
        FadeScreenIn();
    last = 0;
    StartMovie(movie);
    while (!IsMovieDone(movie)) {
        if (TickCount() > last + 6) {
            last = TickCount();
            MoviesTask(movie, 0);
            WaitNextEvent(0, &ev, (gameLoaded != 0 && inBackground != 0) ? kBackgroundSleep : 0, NULL);
        }
        if (Button() || KeyCheck(kSpaceKeyCode) || KeyCheck(kReturnKeyCode) || KeyCheck(kEnterKeyCode)) {
            FlushEvents(kClickAndKeyEvents, 0);
            break;
        }
    }
    StopMovie(movie);
    if (fade != 0) {
        FadeScreenOut();
        ShowTheCursor();
    }
    HideWindow(win);
    DisposeWindow(win);
    if (fade != 0)
        FadeScreenIn();
    DisposeMovie(movie);
    SWSetPortToWindow(gSpriteWorld);
    ForeColor(blackColor);
}

/* the movie that a description names, if any */
// i386 0x00055f11 ppc 0x0005e194
void PlayQTMovieFromDesc(short id)
{
    strcpy(descTextPtr, (char *)"");
    LoadDescription(descTextPtr, id);
    if (descMovieName[0] != 0)
        PlayQTMovie(descMovieName, descFlags & kDescMovieDoubled, descFlags & kDescMovieFade);
}

#define kSoundDoneMsg 1

pascal OSErr DummyAEVTHandler(const AppleEvent *ev, AppleEvent *reply, long refCon);
pascal OSErr PrefAEVTHandler(const AppleEvent *ev, AppleEvent *reply, long refCon);
pascal OSErr QuitAEVTHandler(const AppleEvent *ev, AppleEvent *reply, long refCon);

/* unused */
// i386 0x00055f5d ppc 0x0005e210
void PlanetSoundCallback(long message)
{
    if (message == kSoundDoneMsg && dockedPort != NULL && (dockedPort->flags2 & kSpobLoopSound))
        PlaySound(planetSnd, 10, gSoundVolume, gSoundVolume);
}

/* the system's requests: open, print, quit, preferences */
// i386 0x00055fa3 ppc 0x0005e25c
void InitAEVTHandlers(void)
{
    OSErr err;
    long response;

    err = noErr;
    if (err == noErr) {
        OAPPHandlerUPP = NewAEEventHandlerUPP((AEEventHandlerProcPtr)DummyAEVTHandler);
        err = AEInstallEventHandler(kCoreEventClass, kAEOpenApplication, OAPPHandlerUPP, 0, false);
    }
    if (err == noErr) {
        ODOCHandlerUPP = NewAEEventHandlerUPP((AEEventHandlerProcPtr)DummyAEVTHandler);
        err = AEInstallEventHandler(kCoreEventClass, kAEOpenDocuments, ODOCHandlerUPP, 0, false);
    }
    if (err == noErr) {
        PDOCHandlerUPP = NewAEEventHandlerUPP((AEEventHandlerProcPtr)DummyAEVTHandler);
        err = AEInstallEventHandler(kCoreEventClass, kAEPrintDocuments, PDOCHandlerUPP, 0, false);
    }
    if (err == noErr) {
        QUITHandlerUPP = NewAEEventHandlerUPP((AEEventHandlerProcPtr)QuitAEVTHandler);
        err = AEInstallEventHandler(kCoreEventClass, kAEQuitApplication, QUITHandlerUPP, 0, false);
    }
    if (err == noErr) {
        Gestalt(gestaltMenuMgrAttr, &response);
        if (response & gestaltMenuMgrAquaLayoutMask) {
            PREFHandlerUPP = NewAEEventHandlerUPP((AEEventHandlerProcPtr)PrefAEVTHandler);
            AEInstallEventHandler(kCoreEventClass, kAEShowPreferences, PREFHandlerUPP, 0, false);
        } else {
            PREFHandlerUPP = NULL;
        }
    }
}

/* unused */
// i386 0x0005611d ppc 0x0005e3f4
OSErr GotRequiredAEVTParams(const AppleEvent *ev)
{
    DescType returnedType;
    Size actualSize;
    OSErr err;
    OSErr result;

    err = AEGetAttributePtr(ev, keyMissedKeywordAttr, typeWildCard, &returnedType, NULL, 0,
                            &actualSize);
    if (err == errAEDescNotFound)
        result = noErr;
    else if (err == noErr)
        result = errAEEventNotHandled;
    else
        result = err;
    return result;
}

// i386 0x00056174 ppc 0x0005e454
pascal OSErr DummyAEVTHandler(const AppleEvent *ev, AppleEvent *reply, long refCon)
{
    return noErr;
}

// i386 0x0005617b ppc 0x0005e45c
pascal OSErr PrefAEVTHandler(const AppleEvent *ev, AppleEvent *reply, long refCon)
{
    DoPrefsDialog();
    AdjustSoundVolume();
    if (!gPause)
        RefreshSAT();
    return noErr;
}

// i386 0x0005619e ppc 0x0005e49c
pascal OSErr QuitAEVTHandler(const AppleEvent *ev, AppleEvent *reply, long refCon)
{
    Str255 text;

    crashlog("got quit Apple event");
    if (gPause) {
        gQuit = 1;
    } else {
        SetRetainedWindow(gWind, false);
        if (gameLoaded && gameInProgress && !gPause)
            RefreshSAT();
        GetIndString(text, kRuntimeErrorStrList, kQuitQuestion);
        if (EVYesNoDialog(text)) {
            gQuit = 1;
        } else {
            InvalWindowRect(gWind, GetWindowPortRect(gWind));
            SetRetainedWindow(gWind, true);
            RefreshSAT();
        }
    }
    return noErr;
}

#define kEscortMenuTextInset 7
#define kEscortMenuTextBase  40  /* of the first line */

// i386 0x00056268 ppc 0x0005e590
void DrawEscortMenuInFrame(void)
{
    Rect bar;
    Rect box;
    Boolean present[kEscortTypes];
    Str255 str;
    short i;

    SWSetPortToFrame(floatingEscortMenuFrame);
    box = floatingEscortMenuFrame->frameRect;

    ForeColor(blackColor);
    PaintRect(&box);

    for (i = 0; i < kEscortTypes; i++)
        present[i] = 0;

    RGBForeColor(&floatingBorderColor);
    FrameRect(&box);

    ForeColor(whiteColor);
    TextFont(smallTextFont);
    TextSize(smallTextSize);

    GetIndString(str, kGameStrList, kStrEscortCommands);
    MoveTo((box.left + box.right) / 2 - StringWidth(str) / 2, box.top + 15);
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
            PaintRect(&bar);
        }

        if (i == -1)
            ForeColor(whiteColor);
        else if (present[i] != 0)
            ForeColor(whiteColor);
        else
            RGBForeColor(&rgbDarkGrey);

        MoveTo(box.left + kEscortMenuTextInset, box.top + kEscortMenuTextBase + (i + 1) * kEscortMenuStepHigh);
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
            ForeColor(whiteColor);
            MoveTo(box.right - StringWidth(str) - kEscortMenuTextInset,
                   box.top + kEscortMenuTextBase + (i + 1) * kEscortMenuStepHigh);
            DrawString(str);
        }
    }

    ForeColor(blackColor);
    SWSetPortToWindow(gSpriteWorld);
}

#define kEscortMenuFadeFrames 32

// i386 0x0005664a ppc 0x0005e980
void ShowEscortMenu(void)
{
    escortMenuOnscreen = kEscortMenuFadeFrames;
    DrawEscortMenuInFrame();
}

/* how far the user may move the game's window */
// i386 0x0005665d ppc 0x0005e994
void GetWindowDragBounds(Rect *bounds, Point where)
{
    Point origin;
    Rect portRect;

    bounds->left = bounds->right = bounds->top = bounds->bottom = 0;
    if (useLegacyRenderingPipeline && gSpriteWorld != NULL && gSpriteWorld->mainSWGDH != NULL) {
        *bounds = (*gSpriteWorld->mainSWGDH)->gdRect;
        SWSetPortToWindow(gSpriteWorld);
        origin.v = 0;
        origin.h = 0;
        LocalToGlobal(&origin);
        portRect = *GetCWindowPortRect(gWind);
        OffsetRect(&portRect, -portRect.left, -portRect.top);
        OffsetRect(&portRect, origin.h, origin.v);
        bounds->left = where.h - portRect.left;
        bounds->right -= portRect.right - where.h;
        bounds->top = GetMBarHeight() + where.v - portRect.top;
        bounds->bottom -= portRect.bottom - where.v;
    }
}

// i386 0x0005677b ppc 0x0005eae4
void ForceWindowOnscreen(void)
{
    Rect bounds;
    Point newPt;
    Rect screen;
    Point pt;

    if (useLegacyRenderingPipeline) {
        GetWindowBounds(gWind, kWindowContentRgn, &bounds);
        pt.h = bounds.left;
        pt.v = bounds.top;
        screen = (*GetMainDevice())->gdRect;
        newPt.h = pt.h;
        newPt.v = pt.v;
        if (bounds.left < screen.left)
            newPt.h += screen.left - bounds.left;
        if (bounds.top < screen.top)
            newPt.v += screen.top - bounds.top;
        if (bounds.right > screen.right)
            newPt.h -= bounds.right - screen.right;
        if (bounds.bottom > screen.bottom)
            newPt.v -= bounds.bottom - screen.bottom;
        if (newPt.h != pt.h || newPt.v != pt.v)
            MoveWindow(gWind, newPt.h, newPt.v, false);
    }
}

#define kQtyDlogID 1003

#define kQtyOKItem     1
#define kQtyPromptItem 2
#define kQtyTextItem   3
#define kQtyCancelItem 4

// i386 0x00056d5b ppc 0x0005f1e4
long DoQuantityDialog(long maxCount, short mode)
{
    long value;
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
    long result;

    qtyDialog = NULL;
    qtyDialog = GetNewDialog(kQtyDlogID, NULL, (WindowRef)-1L);
    if (qtyDialog == NULL)
        return 0;

    CenterWindow(GetDialogWindow(qtyDialog), gWind);
    ShowWindow(GetDialogWindow(qtyDialog));
    SelectWindow(GetDialogWindow(qtyDialog));
    SetPort(GetDialogPort(qtyDialog));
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
            }
        }
    } while (!done);

    DisposeDialogNoFlash(qtyDialog);
    qtyDialog = NULL;
    return result;
}

#define kMenuIconStripWide (kPictCacheSlots * kMenuIconSize)

// i386 0x0005715d ppc 0x0005f500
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
    SetRect(&r, 0, 0, kMenuIconStripWide, kMenuIconSize);
    CreateGWorldContainer(&iconsPort, GetMainDevice(), 0, &r);
}

// i386 0x000572b0 ppc 0x0005f668
void DisposeDialogs(void)
{
    if (iconsPort.world != NULL)
        DisposeGWorldContainer(&iconsPort);
}
