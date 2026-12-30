// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* tradedlg.c -- the trade, outfit, port, shipyard, description, text and player-info dialogs, the alerts,
   the movies, the escort menu and the quantity dialog */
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
#include "cefix.h"
#include "ai.h"
#include "space.h"
#include "../mac/include/rt3_ev_nova.h"
#include "qterrors.h"

#define kMenuIconSize       32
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
#if TARGET_OS_MAC || NOVA_VER > 10006
DialogPtr loadingDialog;
#endif
DialogPtr tradeDialog;
DialogPtr portDialog;
#if !TARGET_OS_MAC && NOVA_VER <= 10006
static SoundRef planetSnd;
#endif
NOVA_STATIC DialogPtr qtyDialog;
DialogPtr textDialog;
DialogPtr outfitDialog;
#if TARGET_OS_MAC || NOVA_VER > 10006
DialogPtr outfitDescDialog;
#endif
DialogPtr shipyardDialog;
NOVA_STATIC DialogPtr shipDescDialog;
DialogPtr infoDialog;
DialogPtr captureDialog;
NOVA_STATIC char dialogDescTextPtr[8192];
NOVA_STATIC short planetPicId;
#if !TARGET_OS_MAC && NOVA_VER <= 10006
static short previewPicID;
static char playerInfoText[kInfoTexts][4096];
static float priceFluxMult[2];
static uint32_t lastClickTime;
static uint32_t ambientNoiseDelay;
#endif
short selOutfitItem;
short selShipyardItem;
short selOutfitListItem;
short selPlayerInfoMode;
short selShipListItem;
short lastClickItem;
short outfitScroll;
short shipyardScroll;
short shipBuyMode;
NOVA_STATIC short loopingMovieResRefNum;
short junkType[2];
NOVA_STATIC uint32_t lastClickTime;
NOVA_STATIC float priceFluxMult[2];
NOVA_STATIC PicHandle portBackgroundPic;
NOVA_STATIC PicHandle bigShipPic;
NOVA_STATIC PicHandle shipyardBackgroundPic;
NOVA_STATIC PicHandle outfitBackgroundPic;
NOVA_STATIC PicHandle shipDescBackgroundPic;
#if !TARGET_OS_MAC && NOVA_VER <= 10006
static PicHandle previewPic;
#endif
NOVA_STATIC PicHandle captureBackgroundPic;
NOVA_STATIC PicHandle tradeBackgroundPic;
NOVA_STATIC PicHandle playerInfoBackgroundPic[kBackdropPicts];
NOVA_STATIC PicHandle textDialogBackgroundPic[kBackdropPicts];
NOVA_STATIC PicHandle previewPic;
NOVA_STATIC SoundRef planetSnd;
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
NOVA_STATIC Movie loopingMovie = NULL;
TEHandle textDialogTextHandle;
uint32_t lastTextScrollTime;
NOVA_STATIC uint32_t ambientNoiseDelay;
GWorldContainer iconsPort;
GWorldContainer planetPicContainer;
NOVA_STATIC char playerInfoText[kInfoTexts][4096];
#if TARGET_OS_MAC
AEEventHandlerUPP OAPPHandlerUPP;
AEEventHandlerUPP ODOCHandlerUPP;
AEEventHandlerUPP PDOCHandlerUPP;
AEEventHandlerUPP QUITHandlerUPP;
AEEventHandlerUPP PREFHandlerUPP;
#endif
short nagCount;
NOVA_STATIC short previewPicID;
RGBColor shopGridColor[2];
#if !TARGET_OS_MAC
QTGWorldPtr gMovieBoxGWorld;
#if NOVA_VER > 10006
Rect gMovieBox;
#endif
#endif
#if TARGET_OS_MAC
#include "../mac/include/macengine.h"
#endif

/* the menu icon cache draws into a port on mac, into the port's container on win */
#if TARGET_OS_MAC
#define MenuIconPort(gwc) ((gwc)->world)
#define MenuIconBits(port) GetPortBitMapForCopyBits(port)
#else
#define MenuIconPort(gwc) (gwc)
#define MenuIconBits(port) GetGWCPixMap(port)
#endif

EXTERN_C_BEGIN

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
// MAC: _DoTradeDialog i386 0x0005dbe1 ppc 0x000657f4
void DoTradeDialog(void)
{
    short i;
    short savedStellar;
    short savedTargetKind;
    short itemHit;
#if TARGET_OS_MAC
    short itemType;
    Handle item;
    Rect box;
#endif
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
#if !TARGET_OS_MAC && NOVA_VER <= 10006
        ModalDialog(NULL, &itemHit);
        mods = GetKeyModifiers();
#else
        MyModalDialog(tradeDialog, TradeFilter, &itemHit, &mods);
#endif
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
#if TARGET_OS_MAC
                /* BUG: invalidates the trade window by the port dialog's bounds */
                InvalWindowRect(GetDialogWindow(tradeDialog), GetDialogPortRect(portDialog));
#elif NOVA_VER <= 10006
                RedrawDialog(portDialog);
#else
                RedrawDialog(tradeDialog);
#endif
                UpdateAllPortDialogs();
                SetDialogGWorld(tradeDialog);
                RedrawDialog(tradeDialog);
            }
        }
        if (itemHit == kTradeBuyItem) {
#if TARGET_OS_MAC
            InvalDialogItem(tradeDialog, kTradeBuyItem);
            InvalDialogItem(tradeDialog, kTradeSellItem);
#else
            RedrawDialog(tradeDialog);
#endif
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
#if TARGET_OS_MAC
                InvalDialogItem(tradeDialog, selTradeItem + kTradeFirstRowItem);
#else
                RedrawDialog(tradeDialog);
#endif
                statusRedraw[kRedrawCargo] = 1;
                DrawStatus();
                SetDialogGWorld(tradeDialog);
            }
            RedrawDialog(tradeDialog);
        }
        if (itemHit == kTradeSellItem) {
#if TARGET_OS_MAC
            InvalDialogItem(tradeDialog, kTradeBuyItem);
            InvalDialogItem(tradeDialog, kTradeSellItem);
#else
            RedrawDialog(tradeDialog);
#endif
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
#if TARGET_OS_MAC
                InvalDialogItem(tradeDialog, selTradeItem + kTradeFirstRowItem);
#else
                RedrawDialog(tradeDialog);
#endif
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
    RefreshBehindDialog();
    shipData->targetStellar = savedStellar;
    shipData->navTargetKind = savedTargetKind;
    statusRedraw[kRedrawNav] = 1;
#if NOVA_VER > 10000
    ResetMissionOfferVenue();
#endif
}

// FUNCTION: EVNOVA 0x0048d190
// MAC: _TradeFilter i386 0x0004e092 ppc 0x00056d08
pascal Boolean TradeFilter(int32_t unused, EventRecord *ev, short *itemHit)
{
    Rect box;
    short itemType;
    Point where;
    Point mouse;
    Handle item;
    short j;
    short last;
    short i;
    FilterKey key;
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
        key = FilterKeyOf(ev);
        if (ev->what == kKeyDown) {
            if (IsDoneKey(key)) {
                ev->what = kMouseDown;
                *itemHit = kTradeDoneItem;
                return 1;
            }
        }
        if (key == kTabKey) {
            if ((ev->modifiers & shiftKey) != 0)
                TradeDialogTabKey(1);
            else
                TradeDialogTabKey(0);
        }
        if (key == kDownArrowKey)
            TradeDialogTabKey(0);
        if (key == kUpArrowKey)
            TradeDialogTabKey(1);
#if NOVA_VER <= 10010
        key = tolower(key);
#endif
        if (key == kBKey) {
            *itemHit = kTradeBuyItem;
            return 1;
        }
        if (key == kSKey) {
            *itemHit = kTradeSellItem;
            return 1;
        }
    }
    if (ev->what == kMouseDown) {
        SetDialogGWorld(tradeDialog);
        CopyPoint(where, ev->where);
        GlobalToLocal(&where);
        for (i = kTradeFirstRowItem; i <= kTradeLastRowItem; i++) {
            GetDialogItemRect(tradeDialog, i, &itemType, &item, &box);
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
                        GetDialogItemRect(tradeDialog, j + kTradeFirstRowItem, &itemType,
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
        BeginUpdate(GetDialogWindow(tradeDialog));
        TradeDialogUpdate();
        EndUpdate(GetDialogWindow(tradeDialog));
        return 0;
    }
    return 0;
}

/* the next commodity, or the one before */
// FUNCTION: EVNOVA 0x0048d5a0
// MAC: _TradeDialogTabKey i386 0x0004cd81 ppc 0x00055cc0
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
    GetDialogItemRect(tradeDialog, kTradeHoldsItem, &itemType, &item, &box);
    bounds = box;
    GetDialogItemRect(tradeDialog, kTradeCargoItem, &itemType, &item, &box);
    bounds.bottom = box.bottom;
    InvalDialogRect(tradeDialog, &bounds);
}

// FUNCTION: EVNOVA 0x0048d6f0
// MAC: _TradeDialogUpdate i386 0x0004ceea ppc 0x00055e5c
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
    PaintDialogBackground(tradeDialog, tradeBackgroundPic, &insetBox);

    ForeColor(blackColor);
    TextFont(smallTextFont);
    TextSize(smallTextSize);
    GetDialogItemRect(tradeDialog, kTradeHoldsItem, &itemType, &item, &box);
    if (RectInRgn(&box, GetWindowVisRgn(FrontWindow(tradeDialog)))) {
        RGBForeColor(&rgbDarkGrey);
        FrameRect(&box);
        RGBForeColor(&rgbLightGrey);
#ifdef CEFIX /* F12.42 */
        CE_SetPen(box.left + CE_Scale(7), box.top + CE_Scale(12));
#else
        MoveTo(box.left + 7, box.top + 12);
#endif
        DrawIndString(kGameStrList, kStrCommodity);
#ifdef CEFIX /* F12.43 */
        CE_SetPen(box.right - CE_Scale(123), box.top + CE_Scale(12));
#else
        MoveTo(box.right - 123, box.top + 12);
#endif
        if (TotalFleetHolds() > ShipTotalHolds())
            DrawIndString(kGameStrList, kStrInFleet);
        else
            DrawIndString(kGameStrList, kStrInHold);
#ifdef CEFIX /* F12.44 */
        CE_SetPen(box.right - CE_Scale(70), box.top + CE_Scale(12));
#else
        MoveTo(box.right - 70, box.top + 12);
#endif
        DrawIndString(kGameStrList, kStrPrice);
        ForeColor(blackColor);
    }

    for (i = 0; i <= kLastTradeRow; i++) {
        GetDialogItemRect(tradeDialog, i + kTradeFirstRowItem, &itemType, &item, &box);
        if (RectInRgn(&box, GetWindowVisRgn(FrontWindow(tradeDialog)))) {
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
#ifdef CEFIX /* F12.49 */
                    CE_SetPen(box.left + CE_Scale(7), box.top + CE_Scale(10));
#else
                    MoveTo(box.left + 7, box.top + 10);
#endif
                    DrawString(cargoName[i]);
                    if (shipData->cargo[i] > 0) {
                        NumToString(shipData->cargo[i], (StringPtr)text);
#ifdef CEFIX /* F12.50 */
                        CE_SetPen(box.right - (StringWidth((StringPtr)text) + CE_Scale(110)),
                                  box.top + CE_Scale(10));
#else
                        MoveTo(box.right - (StringWidth((StringPtr)text) + 110), box.top + 10);
#endif
                        DrawString((StringPtr)text);
                    }
                } else if (junkType[i - kFirstJunkItem] != -1) {
#ifdef CEFIX /* F12.45 */
                    CE_SetPen(box.left + CE_Scale(6), box.top + CE_Scale(10));
#else
                    MoveTo(box.left + 6, box.top + 10);
#endif
                    DrawString(junkData[junkType[i - kFirstJunkItem]].name);
                    if (junkData[junkType[i - kFirstJunkItem]].held > 0) {
                        NumToString(junkData[junkType[i - kFirstJunkItem]].held, (StringPtr)text);
#ifdef CEFIX /* F12.46 */
                        CE_SetPen(box.right - (StringWidth((StringPtr)text) + CE_Scale(110)),
                                  box.top + CE_Scale(10));
#else
                        MoveTo(box.right - (StringWidth((StringPtr)text) + 110), box.top + 10);
#endif
                        DrawString((StringPtr)text);
                    }
                }

#ifdef CEFIX /* F12.47 */
                CE_SetPen(box.right - CE_Scale(70), box.top + CE_Scale(10));
#else
                MoveTo(box.right - 70, box.top + 10);
#endif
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
#ifdef CEFIX /* F12.48 */
                CE_SetPen(box.right - (StringWidth((StringPtr)text) + CE_Scale(10)),
                          box.top + CE_Scale(10));
#else
                MoveTo(box.right - (StringWidth((StringPtr)text) + 10), box.top + 10);
#endif
                DrawString((StringPtr)text);
            }
            ForeColor(blackColor);
        }
    }

    GetDialogItemRect(tradeDialog, kTradeCargoItem, &itemType, &item, &box);
    if (RectInRgn(&box, GetWindowVisRgn(FrontWindow(tradeDialog)))) {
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

    GetDialogItemRect(tradeDialog, kTradeNewsItem, &itemType, &item, &box);
    if (RectInRgn(&box, GetWindowVisRgn(FrontWindow(tradeDialog)))) {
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
    SetDialogGWorld(tradeDialog);
    ForeColor(blackColor);
    CopyLoadPortToDialog(tradeDialog, GetWindowVisRgn(FrontWindow(tradeDialog)),
                         DialogPortRect(tradeDialog, &insetBox));
}

#define kStellarBackdropPictID 8500

/* loads the pictures of the landing screen */
// FUNCTION: EVNOVA 0x0048e970
// MAC: _PreloadPortDialog i386 0x0004e5c7 ppc 0x000571c0
void PreloadPortDialog(SpobRecord *spob, short stellar)
{
    Rect rect;
    PicHandle pic;

    portBackgroundPic = GetPicture(kStellarBackdropPictID);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    DisposeGWorldContainer(&planetPicContainer);
#else
    planetPicContainer.world = NULL;
#endif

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
            ForeColor(blackColor);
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
// MAC: _DoOutfitDialog i386 0x0005bacf ppc 0x00063b20
void DoOutfitDialog(void)
{
    Rect box;
    short itemHit;
    short itemType;
    short mods;
#if NOVA_VER > 10003
    short maxAfford;
#endif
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
    GetDialogItemRect(outfitDialog, kGridItem, &itemType, &item, &box);
    SetupListRects(&box);
    strncpy(dialogDescTextPtr, "", 3);
    ShowWindowNoFlash(FrontWindow(outfitDialog));
    SetDialogGWorld(outfitDialog);
    FlushEvents(everyEvent - diskMask, 0);
    ForeColor(blackColor);
    OutfitDialogUpdate();
    SelectWindow(FrontWindow(outfitDialog));
    BringToFront(FrontWindow(outfitDialog));
    OfferMissionFromPort(kOutfitVenue);
    RedrawDialog(outfitDialog);

    do {
        if (gQuit)
            done = 1;
#if !TARGET_OS_MAC && NOVA_VER <= 10006
        ModalDialog(NULL, &itemHit);
        mods = GetKeyModifiers();
#else
        MyModalDialog(outfitDialog, OutfitFilter, &itemHit, &mods);
#endif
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
#if NOVA_VER <= 10006
                    /* BUG: divides by zero for an outfit that costs nothing */
                    qtyLimit = shipData->credits / cost;
                    if (qtyLimit > kMaxTradeQty)
                        qtyLimit = kMaxTradeQty;
#else
                    if (cost > 0) {
                        qtyLimit = shipData->credits / cost;
                        if (qtyLimit > kMaxTradeQty)
                            qtyLimit = kMaxTradeQty;
                    } else
                        qtyLimit = kMaxTradeQty;
#endif
#if NOVA_VER > 10004
                    if (outfitSystem[selOutfitItem].maxCount > shipSystems[selOutfitItem])
#endif
                        if (qtyLimit > outfitSystem[selOutfitItem].maxCount - shipSystems[selOutfitItem])
                            qtyLimit = outfitSystem[selOutfitItem].maxCount - shipSystems[selOutfitItem];
#if NOVA_VER > 10003
                    if (qtyLimit > 1) {
                        HasMaxOfItem(selOutfitItem, 0, &maxAfford);
                        if (maxAfford < qtyLimit)
                            qtyLimit = maxAfford;
                        if (maxAfford - shipSystems[selOutfitItem] < qtyLimit)
                            qtyLimit = maxAfford - shipSystems[selOutfitItem];
                    }
#endif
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
#if NOVA_VER <= 10001
                    canBuy = CanBuyOutfitItem(selOutfitItem);
#else
                    if (selOutfitItem != -1)
                        canBuy = CanBuyOutfitItem(selOutfitItem);
                    else
                        canBuy = 0;
#endif
                }
                SystemInfoToShipStats();
                if (SetupPortAvailableItems(dockedPort)) {
                    selOutfitItem = 0;
                    selOutfitListItem = -1;
                    outfitScroll = 0;
                    canBuy = canSell = 0;
                    strncpy(dialogDescTextPtr, "", 3);
#if TARGET_OS_MAC
                    InvalDialogItem(outfitDialog, kOutfitDescItem);
                    InvalDialogItem(outfitDialog, kOutfitPictItem);
#else
                    RedrawDialog(outfitDialog);
#endif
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
#if TARGET_OS_MAC
                InvalDialogItem(outfitDialog, kOutfitSellItem);
                InvalDialogItem(outfitDialog, kGridItem);
                InvalDialogItem(outfitDialog, kOutfitBuyItem);
                InvalDialogItem(outfitDialog, kOutfitPricesItem);
#else
                RedrawDialog(outfitDialog);
#endif
                didOutfit = 1;
#if NOVA_VER > 10001
                if (shipSystems[selOutfitItem] > 0) {
                    if ((outfitSystem[selOutfitItem].flags & kOutfCantSell) != 0)
                        canSell = 0;
                    else
                        canSell = 1;
                } else
                    canSell = 0;
#endif
                statusRedraw[kRedrawCargo] = 1;
                DrawStatus();
                SetDialogGWorld(outfitDialog);
#if NOVA_VER > 10001
                DrawOutfitButtons(-1);
#endif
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
#if NOVA_VER > 10004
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
#endif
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
#if NOVA_VER <= 10000
                        if (shortfall > 0) {
#else
                        if (shortfall > 0 && ammo > 0) {
#endif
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
#if TARGET_OS_MAC
                            InvalDialogItem(outfitDialog, kOutfitDescItem);
                            InvalDialogItem(outfitDialog, kOutfitPictItem);
#else
                            RedrawDialog(outfitDialog);
#endif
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
#if NOVA_VER > 10001
            if (selOutfitItem != -1)
                canBuy = CanBuyOutfitItem(selOutfitItem);
            else
                canBuy = 0;
#endif
#if TARGET_OS_MAC
            InvalDialogItem(outfitDialog, kOutfitSellItem);
            InvalDialogItem(outfitDialog, kGridItem);
            InvalDialogItem(outfitDialog, kOutfitBuyItem);
            InvalDialogItem(outfitDialog, kOutfitPricesItem);
#else
            RedrawDialog(outfitDialog);
#endif
            didOutfit = 1;
            statusRedraw[kRedrawCargo] = 1;
            DrawStatus();
            SetDialogGWorld(outfitDialog);
#if NOVA_VER > 10001
            DrawOutfitButtons(-1);
#endif
        }
        if (itemHit == kOutfitScrollUpItem && outfitScroll >= kGridCols) {
            outfitScroll -= kGridCols;
#if NOVA_VER <= 10000
            /* BUG: with nothing selected (-1) this selects an item */
            if (selOutfitListItem < kGridCells - kGridCols) {
#else
            if (selOutfitListItem >= 0 && selOutfitListItem < kGridCells - kGridCols) {
#endif
                selOutfitListItem += kGridCols;
                selOutfitItem =
                    dockedPortItems[outfitScroll + selOutfitListItem];
                LoadDescription(dialogDescTextPtr, selOutfitItem + kOutfitDescBase);
            } else {
                selOutfitItem = selOutfitListItem = -1;
                strncpy(dialogDescTextPtr, "", 3);
            }
            SetDialogGWorld(outfitDialog);
#if TARGET_OS_MAC
            InvalDialogItem(outfitDialog, kOutfitSellItem);
            InvalDialogItem(outfitDialog, kOutfitBuyItem);
            InvalDialogItem(outfitDialog, kGridItem);
            InvalDialogItem(outfitDialog, kOutfitDescItem);
            InvalDialogItem(outfitDialog, kOutfitPictItem);
            InvalDialogItem(outfitDialog, kOutfitPricesItem);
            InvalDialogItem(outfitDialog, kOutfitScrollUpItem);
            InvalDialogItem(outfitDialog, kOutfitScrollDownItem);
            InvalDialogItem(outfitDialog, kOutfitMissionInfoItem);
#else
            RedrawDialog(outfitDialog);
#endif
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
#if TARGET_OS_MAC
                InvalDialogItem(outfitDialog, kOutfitSellItem);
                InvalDialogItem(outfitDialog, kOutfitBuyItem);
                InvalDialogItem(outfitDialog, kGridItem);
                InvalDialogItem(outfitDialog, kOutfitDescItem);
                InvalDialogItem(outfitDialog, kOutfitPictItem);
                InvalDialogItem(outfitDialog, kOutfitPricesItem);
                InvalDialogItem(outfitDialog, kOutfitScrollUpItem);
                InvalDialogItem(outfitDialog, kOutfitScrollDownItem);
                InvalDialogItem(outfitDialog, kOutfitMissionInfoItem);
#else
                RedrawDialog(outfitDialog);
#endif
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
#if TARGET_OS_MAC && NOVA_VER > 10000
        HUnlock((Handle)previewPic);
#endif
        QDReleaseResource(previewPic);
        previewPic = NULL;
    }
    SWSetPortToBackground(gSpriteWorld);
    SetSystemBackgroundColor();
    PaintRect(&gSpriteWorld->backFrameP->frameRect);
    ForeColor(blackColor);
#if !TARGET_API_MAC_CARBON
    RedrawStatus(0);
#endif
    SWSetPortToWindow(gSpriteWorld);
    RefreshBehindDialog();
    shipData->targetStellar = savedStellar;
    shipData->navTargetKind = savedTargetKind;
    statusRedraw[kRedrawNav] = 1;
#if NOVA_VER > 10000
    ResetMissionOfferVenue();
#endif
}

// FUNCTION: EVNOVA 0x004903c0
// MAC: _OutfitFilter i386 0x00058039 ppc 0x00060298
pascal Boolean OutfitFilter(int32_t unused, EventRecord *ev, short *itemHit)
{
    Rect gridBox;
#if TARGET_OS_MAC
    Rect box;
#endif
    short itemType;
    Handle item;
    Point where;
    FilterKey c;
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
        c = FilterKeyOf(ev);
#if NOVA_VER <= 10004
        if (ev->what == kKeyDown) {
            if (IsDoneKey(c)) {
                ev->what = kMouseDown;
                *itemHit = kOutfitDoneItem;
                return 1;
            }
#if NOVA_VER > 10001
            c = tolower(c);
#endif
            if (c == kBKey) {
                ev->what = kMouseDown;
                *itemHit = kOutfitBuyItem;
                return 1;
            }
            if (c == kSKey) {
                ev->what = kMouseDown;
                *itemHit = kOutfitSellItem;
                return 1;
            }
        }
#else
#if TARGET_OS_MAC
        if (ev->what == kKeyDown && IsDoneKey(c)) {
#else
        if ((ev->what == kKeyDown && IsReturnChar(c)) || c == kEscapeKey) {
#endif
            ev->what = kMouseDown;
            *itemHit = kOutfitDoneItem;
            return 1;
        }
#if NOVA_VER <= 10010
        c = tolower(c);
#endif
        if (c == kBKey) {
            ev->what = kMouseDown;
            *itemHit = kOutfitBuyItem;
            return 1;
        }
        if (c == kSKey) {
            ev->what = kMouseDown;
            *itemHit = kOutfitSellItem;
            return 1;
        }
#endif
        if (IsArrowKey(c) || c == kPageUpKey || c == kPageDownKey) {
            old = selOutfitItem;
            if (selOutfitListItem != -1) {
                n = 0;
                for (i = 0; i < kMaxOutfits; i++) {
                    if (dockedPortItems[i] != -1)
                        n++;
                }
                if (c == kRightArrowKey) {
                    if (selOutfitListItem < kGridCells - 1) {
                        if (dockedPortItems[outfitScroll + selOutfitListItem
                                            + 1] != -1)
                            selOutfitListItem++;
                    } else if (outfitScroll < n - kGridCells) {
                        outfitScroll += kGridCols;
                        selOutfitListItem -= kGridCols - 1;
                    }
                } else if (c == kLeftArrowKey) {
                    if (selOutfitListItem > 0) {
                        selOutfitListItem--;
                    } else if (outfitScroll > 0) {
                        outfitScroll -= kGridCols;
                        selOutfitListItem += kGridCols - 1;
                    }
                } else if (c == kUpArrowKey || c == kPageUpKey) {
                    if (selOutfitListItem >= kGridCols)
                        selOutfitListItem -= kGridCols;
                    else if (outfitScroll > 0)
                        outfitScroll -= kGridCols;
                } else if (c == kDownArrowKey || c == kPageDownKey) {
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
                if (c == kRightArrowKey || c == kDownArrowKey ||
                    c == kPageDownKey)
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
        CopyPoint(where, ev->where);
        GlobalToLocal(&where);
        GetDialogItemRect(outfitDialog, kGridItem, &itemType, &item, &gridBox);
        if (PtInRectPoint(where, &gridBox)) {
#ifdef CEFIX /* F13.01 */
            n = CE_GridDivide(where.h - gridBox.left, ceGridCellWidth);
            row = CE_GridDivide(where.v - gridBox.top, ceGridCellHeight);
#else
            /* BUG: the squares lie 83 by 54 apart: near an edge the click takes the one before */
            n = (where.h - gridBox.left) / kGridCellWide;
            row = (where.v - gridBox.top) / kGridCellHigh;
#endif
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
        BeginUpdate(GetDialogWindow(outfitDialog));
        OutfitDialogUpdate();
        EndUpdate(GetDialogWindow(outfitDialog));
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
// MAC: _OutfitDialogUpdate i386 0x000572cb ppc 0x0005f680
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
    ForeColor(blackColor);
    PaintDialogBackground(outfitDialog, outfitBackgroundPic, &bounds);
    ForeColor(blackColor);
    loaded = 0;
    GetDialogItemRect(outfitDialog, kGridItem, &itemType, &item, &box);
    if (RectInRgn(&box, GetWindowVisRgn(FrontWindow(outfitDialog)))) {
        TextFont(smallTextFont);
        TextSize(smallTextSize);
        ForeColor(blackColor);
        drawn = 0;
        for (i = outfitScroll; i < kMaxOutfits; i++) {
#if NOVA_VER <= 10000
            if (drawn < kGridCells && dockedPortItems[i] != -1) {
#else
            if (drawn < kGridCells && (i >= 0 && dockedPortItems[i] != -1)) {
#endif
                if (loaded < kMaxIconLoads) {
#if NOVA_VER <= 10000
                    if (!RetrieveMenuIcon(dockedPortItems[i] + kOutfitPictBase,
                                        MenuIconPort(&loadPort),
                                        &listPicScreenRect[i - outfitScroll]))
                        loaded++;
#else
                    if (i - outfitScroll >= 0 &&
                        i - outfitScroll < kGridCells) {
                        if (!RetrieveMenuIcon(dockedPortItems[i] + kOutfitPictBase,
                                            MenuIconPort(&loadPort),
                                            &listPicScreenRect[i - outfitScroll]))
                            loaded++;
                    } else {
                        loaded++;
                    }
#endif
                } else {
                    InvalDialogRect(outfitDialog, &box);
                    break;
                }
                if (shipSystems[dockedPortItems[i]] > 0) {
                    NumToString(shipSystems[dockedPortItems[i]], line1);
                    ForeColor(whiteColor);
#ifdef CEFIX /* F12.54 */
                    CE_SetPen(listScreenRect[i - outfitScroll].right
                                  - (StringWidth(line1) + CE_Scale(3)),
                              listScreenRect[i - outfitScroll].top + CE_Scale(12));
#else
                    MoveTo(listScreenRect[i - outfitScroll].right - (StringWidth(line1) + 3),
                           listScreenRect[i - outfitScroll].top + 12);
#endif
                    DrawString(line1);
                    ForeColor(blackColor);
                }
#if NOVA_VER > 10000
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
#endif
                if (SplitTwoLineString(outfitShortNames[dockedPortItems[i]],
                                       line1, line2)) {
                    if (isalpha(line1[1]) || isdigit(line1[1]))
                        ForeColor(whiteColor);
                    else
#if NOVA_VER <= 10000
                        RGBForeColor(&rgbDarkGrey);
#else
                        RGBForeColor(&rgbLessDarkGrey);
#endif
#ifdef CEFIX /* F12.51 */
                    CE_SetPen((listScreenRect[i - outfitScroll].left
                                   + listScreenRect[i - outfitScroll].right) / 2
                                  - StringWidth(line1) / 2,
                              listScreenRect[i - outfitScroll].bottom - CE_Scale(14));
#else
                    MoveTo((listScreenRect[i - outfitScroll].left
                               + listScreenRect[i - outfitScroll].right) / 2
                               - StringWidth(line1) / 2,
                           listScreenRect[i - outfitScroll].bottom - 14);
#endif
                    DrawString(line1);
                    if (isalpha(line2[1]) || isdigit(line2[1]))
                        ForeColor(whiteColor);
                    else
#if NOVA_VER <= 10000
                        RGBForeColor(&rgbDarkGrey);
#else
                        RGBForeColor(&rgbLessDarkGrey);
#endif
#ifdef CEFIX /* F12.52 */
                    CE_SetPen((listScreenRect[i - outfitScroll].left
                                   + listScreenRect[i - outfitScroll].right) / 2
                                  - StringWidth(line2) / 2,
                              listScreenRect[i - outfitScroll].bottom - CE_Scale(3));
#else
                    MoveTo((listScreenRect[i - outfitScroll].left
                               + listScreenRect[i - outfitScroll].right) / 2
                               - StringWidth(line2) / 2,
                           listScreenRect[i - outfitScroll].bottom - 3);
#endif
                    DrawString(line2);
                    ForeColor(blackColor);
                } else {
#ifdef CEFIX /* F12.53 */
                    CE_SetPen((listScreenRect[i - outfitScroll].left
                                   + listScreenRect[i - outfitScroll].right) / 2
                                  - StringWidth(line1) / 2,
                              listScreenRect[i - outfitScroll].bottom - CE_Scale(6));
#else
                    MoveTo((listScreenRect[i - outfitScroll].left
                               + listScreenRect[i - outfitScroll].right) / 2
                               - StringWidth(line1) / 2,
                           listScreenRect[i - outfitScroll].bottom - 6);
#endif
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
        GetDialogItemRect(outfitDialog, kOutfitPictItem, &itemType, &item, &box);
        if (RectInRgn(&box, GetWindowVisRgn(FrontWindow(outfitDialog)))) {
            if (previewPicID != selOutfitItem + kOutfitPictBase) {
                if (previewPic != NULL) {
#if TARGET_OS_MAC && NOVA_VER > 10000
                    HUnlock((Handle)previewPic);
#endif
                    QDReleaseResource(previewPic);
                    previewPic = NULL;
                }
                previewPicID = selOutfitItem + kOutfitPictBase;
#if NOVA_VER <= 10000
                previewPic = GetPicture(previewPicID);
#else
                if (previewPicID >= kFirstResourceID) {
                    previewPic = GetPicture(previewPicID);
#if TARGET_OS_MAC
                    if (previewPic != NULL)
                        HLock((Handle)previewPic);
#endif
                }
#endif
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
        GetDialogItemRect(outfitDialog, kOutfitPricesItem, &itemType, &item, &box);
        if (RectInRgn(&box, GetWindowVisRgn(FrontWindow(outfitDialog)))) {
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
            DrawLiteral(" ");
            DrawIndString(kGameStrList, kStrCr);
            MoveTo(box.left, box.top + 24);
            DrawIndString(kGameStrList, kStrYouHave);
            MoveTo(box.left + 70, box.top + 24);
            DrawCommaNumber(shipData->credits);
            DrawLiteral(" ");
            DrawIndString(kGameStrList, kStrCr);
            if (outfitSystem[selOutfitItem].mass > 0) {
                MoveTo(box.left, box.top + 48);
                DrawIndString(kGameStrList, kStrItemMass);
                MoveTo(box.left + 70, box.top + 48);
                mass = AdjustedItemMass(&outfitSystem[selOutfitItem],
                                        &shipClass[shipData->type]);
                DrawCommaNumber(mass);
                DrawLiteral(" ");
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
                DrawLiteral(" ");
                if (mass == 1)
                    DrawString(tonString);
                else
                    DrawString(tonsString);
            }
            MoveTo(box.left, box.top + 93);
#if NOVA_VER <= 10003
            if (HasMaxOfItem(selOutfitItem, NULL)) {
#else
            if (HasMaxOfItem(selOutfitItem, NULL, NULL)) {
#endif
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
    GetDialogItemRect(outfitDialog, kOutfitDescItem, &itemType, &item, &box);
    if (RectInRgn(&box, GetWindowVisRgn(FrontWindow(outfitDialog)))) {
        TextFont(smallTextFont);
        TextSize(smallTextSize);
        TETextBox(dialogDescTextPtr, strlen(dialogDescTextPtr), &box, 0);
        InvertRect(&box);
    }
    DrawOutfitButtons(-1);
    SWSetPortToWindow(gSpriteWorld);
    SetDialogGWorld(outfitDialog);
    CopyLoadPortToDialog(outfitDialog, NULL, DialogPortRect(outfitDialog, &bounds));
#if TARGET_OS_MAC
    QDFlushPortBuffer(GetWindowGrafPort(FrontWindow(outfitDialog)), NULL);
#endif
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
// MAC: _CanBuyOutfitItem i386 0x0004e7c4 ppc 0x00057448
Boolean CanBuyOutfitItem(short outfit)
{
#if NOVA_VER > 10000
    Boolean isCargo;
    Boolean isMap;
#endif
#if NOVA_VER > 10010
    short cargoDelta;
#endif
    int32_t freeMass;
    int32_t mass;
    int32_t cost;
    Boolean can;
#if NOVA_VER > 10000
    Boolean isFakeID;
#endif
    Boolean avail;
    short i;
#if NOVA_VER > 10000 && NOVA_VER <= 10010
    short cargoDelta;
#endif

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
#if NOVA_VER <= 10003
        if (!HasMaxOfItem(outfit, 0)
#else
        if (!HasMaxOfItem(outfit, 0, 0)
#endif
                && (freeMass >= mass || mass <= 0)) {
#if NOVA_VER > 10000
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
#endif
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
#if NOVA_VER <= 10000
            } else if (outfitSystem[outfit].modType[0] == kOutfModCargo) {
                if (outfitSystem[outfit].modVal[0] < 0) {
#else
            } else if (isCargo) {
                if (cargoDelta < 0) {
#endif
                    if (shipClass[shipData[0].type].massExpansionsAllowed == 0) {
                        can = 0;
#if NOVA_VER <= 10000
                    } else if (ShipTotalHolds() - TotalCargo(shipData) > abs(outfitSystem[outfit].modVal[0])) {
#elif NOVA_VER <= 10001
                    } else if (ShipTotalHolds() - TotalCargo(shipData) > abs(cargoDelta)) {
#else
                    } else if (ShipTotalHolds() - TotalCargo(shipData) >= abs(cargoDelta)) {
#endif
                        can = 1;
                    } else {
                        can = 0;
                    }
                } else {
                    can = 1;
                }
#if NOVA_VER <= 10000
            } else if (outfitSystem[outfit].modType[0] == kOutfModMap) {
#else
            } else if (isMap) {
#endif
                if (!boughtMap)
                    can = 1;
                else
                    can = 0;
#if NOVA_VER <= 10000
            } else if (outfitSystem[outfit].modType[0] == kOutfModFakeID) {
#else
            } else if (isFakeID) {
#endif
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
// MAC: _DoPortDialog i386 0x0005f911 ppc 0x000675a4
void DoPortDialog(SpobRecord *spob, short stellar)
{
    Boolean uninhabited;
    short i;
    short itemHit;
#if TARGET_OS_MAC
    short itemType;
#endif
    short savedStellar;
    short savedTargetKind;
    short n;
    short j;
    Boolean quit;
#if TARGET_OS_MAC
    Handle item;
    Rect box;
#endif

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
    ForeColor(blackColor);
    RedrawDialog(portDialog);
    PortDialogUpdate();
    SelectWindow(FrontWindow(portDialog));
    BringToFront(FrontWindow(portDialog));
    SWSetPortToWorkArea(gSpriteWorld);
    ForeColor(blackColor);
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
#if NOVA_VER > 10010
    if (!useLegacyRenderingPipeline) {
        statusRedraw[kRedrawFuel] = 1;
        statusRedraw[kRedrawCargo] = 1;
        gSpriteWorld->fastBlit = 1; /* DrawStatus copies to the window only then */
        DrawStatus();
        gSpriteWorld->fastBlit = 0;
    }
#endif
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
#if TARGET_OS_MAC || NOVA_VER > 10006
                InvalDialogItem(portDialog, kPortOutfitItem);
#endif
                UpdateAllPortDialogs();
                DoOutfitDialog();
                statusRedraw[kRedrawCargo] = 1;
                DrawStatus();
                SetDialogGWorld(portDialog);
                RedrawDialog(portDialog);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
                RedrawDialog(portDialog);
#endif
            }
        } else if (itemHit == kPortShipyardItem) {
            if (SpobHasShipyard(dockedPort) != 0) {
#if TARGET_OS_MAC || NOVA_VER > 10006
                InvalDialogItem(portDialog, kPortShipyardItem);
#endif
                UpdateAllPortDialogs();
                shipBuyMode = kModeBuyShip;
                DoShipyardDialog();
                statusRedraw[kRedrawCargo] = 1;
                SetDialogGWorld(portDialog);
#if !TARGET_OS_MAC
                RedrawDialog(portDialog);
#endif
            }
        } else if (itemHit == kPortMissionsItem) {
            if (canDoMissions) {
                savedStellar = shipData->targetStellar;
                savedTargetKind = shipData->navTargetKind;
                SetDialogGWorld(portDialog);
#if TARGET_OS_MAC
                InvalDialogItem(portDialog, kPortMissionsItem);
#else
                RedrawDialog(portDialog);
#endif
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
#if TARGET_OS_MAC
            InvalDialogItem(portDialog, kPortBarItem);
#else
            RedrawDialog(portDialog);
#endif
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
#if TARGET_OS_MAC || NOVA_VER > 10006
    if (planetPicContainer.world != NULL)
#endif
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
// MAC: _PortFilter i386 0x0004f041 ppc 0x00057c18
pascal Boolean PortFilter(int32_t unused, EventRecord *ev, short *itemHit)
{
    Rect box;
    short itemType;
    Handle item;
    Point where;
    short button;
    FilterKey key;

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
        key = FilterKeyOf(ev);
#if NOVA_VER <= 10010
        key = tolower(key);
#endif
        if (IsDoneKey(key)) {
            ev->what = kMouseDown;
            *itemHit = kPortLeaveItem;
            return 1;
        }
        if (key == kRKey || key == kFKey) {
            *itemHit = kPortRefuelItem;
            return 1;
        }
        if (key == kCKey || key == kTKey) {
            *itemHit = kPortTradeItem;
            return 1;
        }
        if (key == kOKey) {
            *itemHit = kPortOutfitItem;
            return 1;
        }
        if (key == kSKey) {
            *itemHit = kPortShipyardItem;
            return 1;
        }
        if (key == kNKey) {
            *itemHit = kPortMissionsItem;
            return 1;
        }
        if (key == kBKey) {
            *itemHit = kPortBarItem;
            return 1;
        }
    }
    if (ev->what == kMouseDown) {
        CopyPoint(where, ev->where);
        GlobalToLocal(&where);
        PortDialogUpdate();
        button = TrackPlanetButtons(where);
        GetDialogItemRect(portDialog, kPortPictItem, &itemType, &item, &box);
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
        BeginUpdate(GetDialogWindow(portDialog));
        PortDialogUpdate();
        EndUpdate(GetDialogWindow(portDialog));
        return 1;
    }
    return 0;
}

// FUNCTION: EVNOVA 0x00492c40
// MAC: _PortDialogUpdate i386 0x0004ebbd ppc 0x00057884
void PortDialogUpdate(void)
{
#if TARGET_OS_MAC
    Rect memBox;
    Str255 memText;
#endif
    Rect bounds;
    Rect box;
    short itemType;
    Handle item;

    SetGWorldContainer(&loadPort);
    ForeColor(blackColor);
    PaintDialogBackground(portDialog, portBackgroundPic, &bounds);
    GetDialogItemRect(portDialog, kPortNameItem, &itemType, &item, &box);
    if (RectInRgn(&box, GetWindowVisRgn(FrontWindow(portDialog)))) {
        ForeColor(blackColor);
        PaintRect(&box);
        ForeColor(whiteColor);
        MoveTo(box.left, box.top + kNameBaseline);
        TextFont(timesFont);
        TextSize(kNameSize);
#ifdef CEFIX /* F12.55 */
        DrawCenteredText((StringPtr)dockedPort->name, box.left, box.right,
                         box.top + CE_Scale(kNameBaseline));
#else
        DrawCenteredText((StringPtr)dockedPort->name, box.left, box.right, box.top + kNameBaseline);
#endif
        ForeColor(blackColor);
    }
    GetDialogItemRect(portDialog, kPortPictItem, &itemType, &item, &box);
    if (RectInRgn(&box, GetWindowVisRgn(FrontWindow(portDialog)))) {
        if (planetPicContainer.world != NULL)
            CopyBits(GWorldContainerBits(&planetPicContainer),
                     GWorldContainerBits(&loadPort),
                     &planetPicContainer.bounds, &box, srcCopy,
                     GetWindowVisRgn(FrontWindow(portDialog)));
#if TARGET_OS_MAC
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
#endif
    }
    GetDialogItemRect(portDialog, kPortDescItem, &itemType, &item, &box);
    if (RectInRgn(&box, GetWindowVisRgn(FrontWindow(portDialog)))) {
        ForeColor(blackColor);
        TextFont(smallTextFont);
        TextSize(smallTextSize);
        TETextBox(descTextPtr, strlen(descTextPtr), &box, 0);
        InvertRect(&box);
    }
    SetGWorldContainer(&loadPort);
    DrawPlanetButtons(kAllButtonsOff);
    SWSetPortToWindow(gSpriteWorld);
    SetDialogGWorld(portDialog);
    ForeColor(blackColor);
    CopyLoadPortToDialog(portDialog, NULL, &bounds);
}

/* win takes the dialog and its filter from the dialog record, GetNewDialog has put them there */
// FUNCTION: EVNOVA 0x00492f10
// MAC: _MyModalDialog i386 0x00059954 ppc 0x00061ac4
#if TARGET_OS_MAC || NOVA_VER > 10006
void MyModalDialog(DialogPtr dlg, void *eventProc, short *itemHit,
                    short *modifiers)
#if TARGET_OS_MAC
{
    EventRecord ev;
    Rect r;
    GrafPtr savedPort;
    WindowPtr window;
    Boolean gotEvent;

    *itemHit = -1;
    ServiceIntroMusic(0);
    gotEvent = WaitNextEvent(everyEvent, &ev,
                             inBackground ? ((gameLoaded && inBackground) ? kBackgroundSleep : 0) : 0, NULL);
    if (ev.what == kHighLevelEvent)
        AEProcessAppleEvent(&ev);
    if (ev.what == activateEvt && (ev.modifiers & activeFlag))
        SwitchedIn(&ev);
    if (ev.what == osEvt && (ev.message & ((int32_t)suspendResumeMessage << 24))) {
        if (ev.message & resumeFlag) {
            inBackground = 0;
            InitCursor();
            cursorHidden = 0;
            ShowTheCursor();
            if (!settings.windowed) {
                HideTheMenuBar();
                mBarHidden = 1;
                r = *GetCWindowPortRect((WindowRef)gWind);
                r.top -= 30;
                InvalWindowRect((WindowRef)gWind, &r);
                if (gSystemVersion < kMacOSXSystemVersion && mBarHidden
                    && SWIsWindowInForeground(gSpriteWorld))
                    KeepMenuBarHidden((GrafPtr)gSpriteWorld->windowFrameP->framePort);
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
        SetPort((GrafPtr)GetDialogPort(dlg));
    }
    if (ev.what == updateEvt) {
        GetPort(&savedPort);
        window = (WindowPtr)ev.message;
        BeginUpdate(window);
        if (window == (WindowPtr)gWind) {
            SetPort((GrafPtr)GetCWindowGrafPort((WindowRef)gWind));
            if (gPause) {
                if (showingIntroText) {
                    SetGWorldContainer(&loadPort);
                    ForeColor(blackColor);
                    PaintRect(&loadPort.bounds);
                    SWSetPortToWindow(gSpriteWorld);
                    ForeColor(blackColor);
                    PaintRect(GetWindowPortRect((WindowRef)gWind));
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
            SetPort((GrafPtr)GetDialogPort(portDialog));
            PortDialogUpdate();
        }
        if (shipyardDialog != NULL && window == GetDialogWindow(shipyardDialog)) {
            SetPort((GrafPtr)GetDialogPort(shipyardDialog));
            ShipyardDialogUpdate();
        }
        if (shipDescDialog != NULL && window == GetDialogWindow(shipDescDialog)) {
            SetPort((GrafPtr)GetDialogPort(shipDescDialog));
            ShipDescDialogUpdate();
        }
        if (outfitDialog != NULL && window == GetDialogWindow(outfitDialog)) {
            SetPort((GrafPtr)GetDialogPort(outfitDialog));
            OutfitDialogUpdate();
        }
        if (tradeDialog != NULL && window == GetDialogWindow(tradeDialog)) {
            SetPort((GrafPtr)GetDialogPort(tradeDialog));
            TradeDialogUpdate();
        }
        if (textDialog != NULL && window == GetDialogWindow(textDialog)) {
            SetPort((GrafPtr)GetDialogPort(textDialog));
            TextDialogUpdate();
        }
        if (infoDialog != NULL && window == GetDialogWindow(infoDialog)) {
            SetPort((GrafPtr)GetDialogPort(infoDialog));
            PlayerInfoDialogUpdate();
        }
        if (missionDialog != NULL && window == GetDialogWindow(missionDialog)) {
            SetPort((GrafPtr)GetDialogPort(missionDialog));
            if (missionsOutside == 0 && portDialog != NULL)
                MissionDialogUpdate();
            else
                SingleMissionDialogUpdate();
        }
        if (missionInfoDialog != NULL && window == GetDialogWindow(missionInfoDialog)) {
            SetPort((GrafPtr)GetDialogPort(missionInfoDialog));
            MissionInfoDialogUpdate();
        }
        if (barDialog != NULL && window == GetDialogWindow(barDialog)) {
            SetPort((GrafPtr)GetDialogPort(barDialog));
            BarDialogUpdate();
        }
        if (raceDialog != NULL && window == GetDialogWindow(raceDialog)) {
            SetPort((GrafPtr)GetDialogPort(raceDialog));
            RaceDialogUpdate();
        }
        if (newsDialog != NULL && window == GetDialogWindow(newsDialog)) {
            SetPort((GrafPtr)GetDialogPort(newsDialog));
            NewsDialogUpdate();
        }
        if (commDialog != NULL && window == GetDialogWindow(commDialog)) {
            SetPort((GrafPtr)GetDialogPort(commDialog));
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
            SetPort((GrafPtr)GetDialogPort(haggleDialog));
            HaggleDialogUpdate();
        }
        if (plunderDialog != NULL && window == GetDialogWindow(plunderDialog)) {
            SetPort((GrafPtr)GetDialogPort(plunderDialog));
            PlunderDialogUpdate();
        }
        if (mapDialog != NULL && window == GetDialogWindow(mapDialog)) {
            SetPort((GrafPtr)GetDialogPort(mapDialog));
            MapDialogUpdate();
        }
        if (captureDialog != NULL && window == GetDialogWindow(captureDialog)) {
            SetPort((GrafPtr)GetDialogPort(captureDialog));
            CapturedAssignmentDialogUpdate();
        }
        if (newsDialog != NULL && window == GetDialogWindow(newsDialog)) { /* a second time */
            SetPort((GrafPtr)GetDialogPort(newsDialog));
            NewsDialogUpdate();
        }
        if (keyDialog != NULL && window == GetDialogWindow(keyDialog)) {
            SetPort((GrafPtr)GetDialogPort(keyDialog));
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
#else
{
    ModalDialog(NULL, itemHit);
    if (modifiers != NULL)
        *modifiers = GetKeyModifiers();
}
#endif
#endif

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
// MAC: _DoShipyardDialog i386 0x0005e679 ppc 0x00066438
void DoShipyardDialog(void)
{
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    Rect bounds;
    char digitBuf[256];
#endif
    short itemHit;
    Rect box;
    short itemType;
    short halfHeight;
    Handle item;
    unsigned char msgText[256];
    unsigned char defaultName[256];
#if TARGET_OS_MAC || NOVA_VER > 10006
    char digitBuf[256];
#endif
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
    GetDialogItemRect(shipyardDialog, kGridItem, &itemType, &item, &box);
    SetupListRects(&box);
    strncpy(dialogDescTextPtr, "", 3);
    ShowWindowNoFlash(FrontWindow(shipyardDialog));
    SetDialogGWorld(shipyardDialog);
    FlushEvents(everyEvent - diskMask, 0);
    ForeColor(blackColor);
    ShipyardDialogUpdate();
    SelectWindow(FrontWindow(shipyardDialog));
    BringToFront(FrontWindow(shipyardDialog));
    if (shipBuyMode == kModeBuyShip)
        OfferMissionFromPort(kShipyardVenue);
    RedrawDialog(shipyardDialog);
    GetDialogItemRect(shipyardDialog, kMovieItem, &itemType, &item, &box);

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
                        RefreshBehindDialog();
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
#if NOVA_VER <= 10001
                                    shipData[i].aiType = kAITypeEscort;
                                    shipData[i].hired = 1;
#else
                                    shipData[i].active = 0;
#endif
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
#if NOVA_VER > 10000
                            LoadIntfResource();
#endif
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
#if TARGET_OS_MAC || NOVA_VER <= 10006
                UpdateAllPortDialogs(portDialog);
                SetDialogGWorld(shipyardDialog);
                ShipyardDialogUpdate(shipyardDialog);
#else
                UpdateAllPortDialogs();
                SetDialogGWorld(shipyardDialog);
                ShipyardDialogUpdate();
#endif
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
#if !TARGET_OS_MAC && NOVA_VER <= 10006
        GetDialogPortRect(shipyardDialog, &bounds);
        n = (bounds.right - bounds.left) / -2;
        halfHeight = (bounds.bottom - bounds.top) / -2;
#else
        n = (GetDialogPortRect(shipyardDialog)->right - GetDialogPortRect(shipyardDialog)->left) / -2;
        halfHeight = (GetDialogPortRect(shipyardDialog)->bottom - GetDialogPortRect(shipyardDialog)->top) / -2;
#endif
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
#if TARGET_OS_MAC && NOVA_VER > 10000
        HUnlock((Handle)previewPic);
#endif
        QDReleaseResource(previewPic);
        previewPic = NULL;
    }
    if (shipBuyMode != kModeBuyShip) {
        box.left = box.right = ((GetCWindowPortRect((WindowRef)gWind)->left +
                             GetCWindowPortRect((WindowRef)gWind)->right) / 2);
        box.top = box.bottom = ((GetCWindowPortRect((WindowRef)gWind)->top +
                              GetCWindowPortRect((WindowRef)gWind)->bottom) / 2);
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
    RefreshBehindDialog();
    shipData->targetStellar = savedStellar;
    shipData->navTargetKind = savedTargetKind;
    statusRedraw[kRedrawNav] = 1;
#if NOVA_VER > 10000
    ResetMissionOfferVenue();
#endif
}

// FUNCTION: EVNOVA 0x00493fc0
// MAC: _ShipyardFilter i386 0x00060449 ppc 0x00068154
pascal Boolean ShipyardFilter(int32_t unused, EventRecord *ev, short *itemHit)
{
    Rect gridBox;
    Rect box;
    short itemType;
    Handle item;
    Point where;
    FilterKey c;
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
        c = FilterKeyOf(ev);
        if (ev->what == kKeyDown) {
            if (IsDoneKey(c)) {
                ev->what = kMouseDown;
                *itemHit = kShipyardDoneItem;
                return 1;
            }
#if NOVA_VER > 10001 && NOVA_VER <= 10010
            c = tolower(c);
#endif
#if NOVA_VER <= 10004
            if (c == kBKey) {
#else
            if ((c == kBKey && shipBuyMode == kModeBuyShip) || (c == kHKey && shipBuyMode == kModeHireShip)) {
#endif
                ev->what = kMouseDown;
                *itemHit = kShipyardBuyItem;
                return 1;
            }
#if NOVA_VER > 10010
            if (c == kSpaceKeyCode) {
                ev->what = kMouseDown;
                *itemHit = kShipyardShipInfoItem;
                return 1;
            }
#endif
#ifdef CEFIX /* F19.01 */
            if (c == ' ') {
                ev->what = kMouseDown;
                *itemHit = kShipyardShipInfoItem;
                return 1;
            }
#endif
        }
        if (IsArrowKey(c) || c == kPageUpKey || c == kPageDownKey) {
            old = selShipyardItem;
            if (selShipListItem != -1) {
                n = 0;
                /* BUG: not kMaxShipTypes: with over 512 ships for sale the keys stop scrolling early */
                for (i = 0; i < 512; i++) {
                    if (dockedPortShipTypes[i] != -1)
                        n++;
                }
                if (c == kRightArrowKey) {
                    if (selShipListItem < kGridCells - 1) {
                        if (dockedPortShipTypes[shipyardScroll + selShipListItem
                                                + 1] != -1)
                            selShipListItem++;
                    } else if (shipyardScroll < n - kGridCells) {
                        shipyardScroll += kGridCols;
                        selShipListItem -= kGridCols - 1;
                    }
                } else if (c == kLeftArrowKey) {
                    if (selShipListItem > 0) {
                        selShipListItem--;
                    } else if (shipyardScroll > 0) {
                        shipyardScroll -= kGridCols;
                        selShipListItem += kGridCols - 1;
                    }
                } else if (c == kUpArrowKey || c == kPageUpKey) {
                    if (selShipListItem >= kGridCols)
                        selShipListItem -= kGridCols;
                    else if (shipyardScroll > 0)
                        shipyardScroll -= kGridCols;
                } else if (c == kDownArrowKey || c == kPageDownKey) {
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
                if (c == kRightArrowKey || c == kDownArrowKey ||
                    c == kPageDownKey)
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
#if NOVA_VER <= 10009
                    if (shipMovieFilenames[selShipyardItem][0] != 0) {
#else
                    if (selShipyardItem != -1 &&
                        shipMovieFilenames[selShipyardItem][0] != 0) {
#endif
                        GetDialogItemRect(shipyardDialog, kMovieItem, &itemType,
                                      &item, &box);
                        StartLoopingMovie(shipMovieFilenames[selShipyardItem],
#if !TARGET_OS_MAC && NOVA_VER <= 10006
                                          shipyardDialog,
#else
#ifdef CEFIX /* F33.01 */
                                          shipyardDialog,
#else
                                          FrontWindow(shipyardDialog),
#endif
#endif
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
#if NOVA_VER <= 10010
        c = EventCharOf(ev); /* c is unused */
        c = tolower(c);
#endif
        return 0;
    }
    if (ev->what == kMouseDown) {
        CopyPoint(where, ev->where);
        GlobalToLocal(&where);
        GetDialogItemRect(shipyardDialog, kGridItem, &itemType, &item, &gridBox);
        if (PtInRectPoint(where, &gridBox)) {
#ifdef CEFIX /* F13.02 */
            n = CE_GridDivide(where.h - gridBox.left, ceGridCellWidth);
            row = CE_GridDivide(where.v - gridBox.top, ceGridCellHeight);
#else
            /* BUG: the squares lie 83 by 54 apart: near an edge the click takes the one before */
            n = (where.h - gridBox.left) / kGridCellWide;
            row = (where.v - gridBox.top) / kGridCellHigh;
#endif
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
#if NOVA_VER <= 10009 /* BUG: an empty square reads shipMovieFilenames[-1] */
                    if (shipMovieFilenames[selShipyardItem][0] != 0) {
#else
                    if (selShipyardItem != -1 &&
                        shipMovieFilenames[selShipyardItem][0] != 0) {
#endif
                        GetDialogItemRect(shipyardDialog, kMovieItem, &itemType,
                                      &item, &box);
                        StartLoopingMovie(shipMovieFilenames[selShipyardItem],
#if !TARGET_OS_MAC && NOVA_VER <= 10006
                                          shipyardDialog,
#else
#ifdef CEFIX /* F33.02 */
                                          shipyardDialog,
#else
                                          FrontWindow(shipyardDialog),
#endif
#endif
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
#ifdef CEFIX /* F33.06 */
        /* no mission offer while a movie plays: each one redraws the dialog */
        if ((loopingMovie != NULL ? 0 : ReadTick()) >= missionOfferTime) {
#else
        if (ReadTick() >= missionOfferTime) {
#endif
            *itemHit = kShipyardOfferItem;
            missionOfferTime = ReadTick() + Rand(kMissionOfferSpread) + kMissionOfferSpread;
            return 1;
        }
    }
    if (ev->what == kUpdateEvt) {
        BeginUpdate(GetDialogWindow(shipyardDialog));
        ShipyardDialogUpdate();
        EndUpdate(GetDialogWindow(shipyardDialog));
        return 0;
    }
    return 0;
}

#if NOVA_VER <= 10000
#define ShipyardPictID(shipType) (shipClass[shipType].spriteIndex + kShipyardPictBase)
#else
#define ShipyardPictID(shipType) (shipClass[shipType].shipyardPictID)
#endif

// FUNCTION: EVNOVA 0x004948b0
// MAC: _ShipyardDialogUpdate i386 0x00058a10 ppc 0x00060d04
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
    ForeColor(blackColor);
    PaintDialogBackground(shipyardDialog, shipyardBackgroundPic, &bounds);
    loaded = 0;
    GetDialogItemRect(shipyardDialog, kGridItem, &itemType, &item, &box);
    box.right++;
    box.bottom++;
    if (RectInRgn(&box, GetWindowVisRgn(FrontWindow(shipyardDialog)))) {
        TextFont(smallTextFont);
        TextSize(smallTextSize);
        ForeColor(blackColor);
        drawn = 0;
        for (i = shipyardScroll; i < kMaxShipTypes; i++) {
            if (RectInRgn(&listScreenRect[i - shipyardScroll],
                          GetWindowVisRgn(FrontWindow(shipyardDialog))) &&
#if NOVA_VER <= 10000
                drawn < kGridCells && dockedPortShipTypes[i] != -1) {
#else
                drawn < kGridCells && (i >= 0 &&
                dockedPortShipTypes[i] != -1)) {
#endif
                if (loaded < kMaxIconLoads) {
#if NOVA_VER <= 10000
                    if (!RetrieveMenuIcon(
                            ShipyardPictID(dockedPortShipTypes[i]),
                            MenuIconPort(&loadPort), &listPicScreenRect[i - shipyardScroll]))
                        loaded++;
#else
                    if (i - shipyardScroll >= 0 &&
                        i - shipyardScroll < kGridCells) {
                        if (!RetrieveMenuIcon(
                                ShipyardPictID(dockedPortShipTypes[i]),
                                MenuIconPort(&loadPort), &listPicScreenRect[i - shipyardScroll]))
                            loaded++;
                    } else {
                        loaded++;
                    }
#endif
                } else {
                    InvalDialogRect(shipyardDialog, &box);
                    break;
                }
#if NOVA_VER > 10000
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
#endif
                if (SplitTwoLineString(shipyardShortNames[dockedPortShipTypes[i]],
                                       line1, line2)) {
                    if (isalpha(line1[1]) || isdigit(line1[1]))
                        ForeColor(whiteColor);
                    else
#if NOVA_VER <= 10000
                        RGBForeColor(&rgbDarkGrey);
#else
                        RGBForeColor(&rgbLessDarkGrey);
#endif
#ifdef CEFIX /* F12.56 */
                    CE_SetPen((listScreenRect[i - shipyardScroll].left
                                   + listScreenRect[i - shipyardScroll].right) / 2
                                  - StringWidth(line1) / 2,
                              listScreenRect[i - shipyardScroll].bottom - CE_Scale(14));
#else
                    MoveTo((listScreenRect[i - shipyardScroll].left
                               + listScreenRect[i - shipyardScroll].right) / 2
                               - StringWidth(line1) / 2,
                           listScreenRect[i - shipyardScroll].bottom - 14);
#endif
                    DrawString(line1);
                    if (isalpha(line2[1]) || isdigit(line2[1]))
                        ForeColor(whiteColor);
                    else
#if NOVA_VER <= 10000
                        RGBForeColor(&rgbDarkGrey);
#else
                        RGBForeColor(&rgbLessDarkGrey);
#endif
#ifdef CEFIX /* F12.57 */
                    CE_SetPen((listScreenRect[i - shipyardScroll].left
                                   + listScreenRect[i - shipyardScroll].right) / 2
                                  - StringWidth(line2) / 2,
                              listScreenRect[i - shipyardScroll].bottom - CE_Scale(3));
#else
                    MoveTo((listScreenRect[i - shipyardScroll].left
                               + listScreenRect[i - shipyardScroll].right) / 2
                               - StringWidth(line2) / 2,
                           listScreenRect[i - shipyardScroll].bottom - 3);
#endif
                    DrawString(line2);
                    ForeColor(blackColor);
                } else {
#ifdef CEFIX /* F12.58 */
                    CE_SetPen((listScreenRect[i - (int32_t)shipyardScroll].left
                                   + listScreenRect[i - (int32_t)shipyardScroll].right) / 2
                                  - StringWidth(line1) / 2,
                              listScreenRect[i - (int32_t)shipyardScroll].bottom - CE_Scale(6));
#else
                    MoveTo((listScreenRect[i - shipyardScroll].left
                               + listScreenRect[i - shipyardScroll].right) / 2
                               - StringWidth(line1) / 2,
                           listScreenRect[i - shipyardScroll].bottom - 6);
#endif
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
        GetDialogItemRect(shipyardDialog, kMovieItem, &itemType, &item, &box);
        if (RectInRgn(&box, GetWindowVisRgn(FrontWindow(shipyardDialog)))) {
            if (loopingMovie != NULL) {
#ifdef CEFIX /* F33.05 */
                /* a frame before the copy, or the box shows white while the movie loads */
                shipyardDialog->needsUpdate = 0;
                MoviesTask(loopingMovie, 0);
#endif
                CopyBits(GetPortBitMapForCopyBits(
                             GetDialogPort(shipyardDialog)),
                         GWorldContainerBits(&loadPort), &box, &box, srcCopy,
                         GetWindowVisRgn(FrontWindow(shipyardDialog)));
            } else {
                if (previewPicID != ShipyardPictID(selShipyardItem)) {
                    if (previewPic != NULL) {
#if TARGET_OS_MAC && NOVA_VER > 10000
                        HUnlock((Handle)previewPic);
#endif
                        QDReleaseResource(previewPic);
                        previewPic = NULL;
                    }
                    previewPicID = ShipyardPictID(selShipyardItem);
#if NOVA_VER <= 10000
                    previewPic = GetPicture(previewPicID);
#else
                    if (previewPicID >= kFirstResourceID) {
                        previewPic = GetPicture(previewPicID);
#if TARGET_OS_MAC
                        if (previewPic != NULL)
                            HLock((Handle)previewPic);
#endif
                    }
#endif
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
        GetDialogItemRect(shipyardDialog, kShipyardPricesItem, &itemType, &item, &box);
        if (RectInRgn(&box, GetWindowVisRgn(FrontWindow(shipyardDialog)))) {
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
                DrawLiteral(" ");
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
                DrawLiteral(" ");
                DrawIndString(kGameStrList, kStrCr);
                net = price - tradeIn;
                if (net < 0)
                    net = 0;
                MoveTo(box.left, box.top + 48);
                DrawIndString(kGameStrList, kStrFinalPrice);
                MoveTo(box.left + 70, box.top + 48);
                DrawCommaNumber(net);
                DrawLiteral(" ");
                DrawIndString(kGameStrList, kStrCr);
                MoveTo(box.left, box.top + 72);
                DrawIndString(kGameStrList, kStrYouHave);
                MoveTo(box.left + 70, box.top + 72);
                DrawCommaNumber(shipData->credits);
                DrawLiteral(" ");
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
                DrawLiteral(" ");
                DrawIndString(kGameStrList, kStrCr);
                MoveTo(box.left, box.top + 36);
                DrawIndString(kGameStrList, kStrYouHave);
                MoveTo(box.left + 70, box.top + 36);
                DrawCommaNumber(shipData->credits);
                DrawLiteral(" ");
                DrawIndString(kGameStrList, kStrCr);
                ForeColor(blackColor);
            }
        }
    }
    GetDialogItemRect(shipyardDialog, kShipyardDescItem, &itemType, &item, &box);
    if (RectInRgn(&box, GetWindowVisRgn(FrontWindow(shipyardDialog)))) {
        TextFont(smallTextFont);
        TextSize(smallTextSize);
        TETextBox(dialogDescTextPtr, strlen(dialogDescTextPtr), &box, 0);
        InvertRect(&box);
    }
    DrawShipyardButtons(-1);
    SWSetPortToWindow(gSpriteWorld);
    SetDialogGWorld(shipyardDialog);
    CopyLoadPortToDialog(shipyardDialog, GetWindowVisRgn(FrontWindow(shipyardDialog)), &bounds);
}

#if NOVA_VER <= 10000
/* V100 stand-in, stripped by 1.0.0's linker; its body is EV Override's function at this place */
#define kShipIconSheetPictID 5100 /* the ships' icons in one picture; 5101 and up: one icon each */
#define kShipIcons           64

void LoadShipIcons(void)
{
    PicHandle pic;
    short i;
    short wide;
    short high;
    Rect box;

    SetGWorldContainer(&iconsPort);
    pic = GetPicture(kShipIconSheetPictID);
    if (pic != NULL) {
        wide = (*pic)->picFrame.right - (*pic)->picFrame.left;
        high = (*pic)->picFrame.bottom - (*pic)->picFrame.top;
        SetRect(&box, 0, 0, wide, high);
        DrawPicture(pic, &box);
        HPurge((Handle)pic);
        QDReleaseResource(pic);
    }
    for (i = 0; i < kShipIcons; i++) {
        pic = GetPicture(kShipIconSheetPictID + 1 + i);
        if (pic != NULL) {
            DrawPicture(pic, &listPicOffRect[i]);
            HPurge((Handle)pic);
            QDReleaseResource(pic);
        }
    }
    SWSetPortToWindow(gSpriteWorld);
}
#endif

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
// MAC: _DoShipyardDescription i386 0x0005b6d2 ppc 0x00063764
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
    ForeColor(blackColor);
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
    RefreshBehindDialog();
}

// FUNCTION: EVNOVA 0x004959d0
// MAC: _ShipDescFilter i386 0x000510e5 ppc 0x00059a0c
pascal Boolean ShipDescFilter(int32_t unused, EventRecord *ev, short *itemHit)
{
    short itemType;
    Handle item;
    Point where;
    unsigned char label[256];
    Rect box;
    short lastHit;
    short hit;
    FilterKey key;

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
        key = FilterKeyOf(ev);
#if NOVA_VER > 10010
        if (IsDoneKey(key) || key == kSpaceKey) {
#else
        key = tolower(key);
#ifdef CEFIX /* F19.02 */
        if (IsDoneKey(key) || key == kSpaceKey) {
#else
        if (IsDoneKey(key)) {
#endif
#endif
            ev->what = kMouseDown;
            *itemHit = kShipDescDoneItem;
            return 1;
        }
    }
    if (ev->what == kUpdateEvt) {
        BeginUpdate(GetDialogWindow(shipDescDialog));
        DrawDialog(shipDescDialog);
        ShipDescDialogUpdate();
        EndUpdate(GetDialogWindow(shipDescDialog));
        return 0;
    }
    if (ev->what == kMouseDown) {
        where = ev->where;
        GlobalToLocal(&where);
        GetDialogItemRect(shipDescDialog, kShipDescDoneItem, &itemType, &item, &box);
        if (PtInRectPoint(where, &box)) {
            GetIndString(label, kButtonStrList, kDoneButtonStr);
            DrawButton(GetDialogPort(shipDescDialog), &box, label, 0, 1, 0);
#if !TARGET_OS_MAC
            UpdateDialogWindow(0);
#endif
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
#if !TARGET_OS_MAC && NOVA_VER > 10006
                    UpdateDialogWindow(0);
#endif
                }
#if !TARGET_OS_MAC && NOVA_VER <= 10006
                UpdateDialogWindow(0);
#endif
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

// FUNCTION: EVNOVA 0x00495c80
// MAC: _ShipDescDialogUpdate i386 0x0004f915 ppc 0x00058710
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
    ForeColor(blackColor);
    PaintDialogBackground(shipDescDialog, shipDescBackgroundPic, &bounds);
    if (descResourcePictId >= kFirstResourceID)
        hasPict = 1;
    else
        hasPict = 0;
    ForeColor(blackColor);
    GetDialogItemRect(shipDescDialog, kShipDescNameItem, &itemType, &item, &box);
    if (RectInRgn(&box, GetWindowVisRgn(FrontWindow(shipDescDialog)))) {
        TextFont(timesFont);
        TextSize(18);
        MoveTo(box.left, box.top + 18);
        ForeColor(whiteColor);
#ifdef CEFIX /* F12.59 */
        if (hasPict)
            DrawCenteredText(shipyardLongNames[selShipyardItem], box.left,
                             box.right, box.top + CE_Scale(18));
        else
            DrawCenteredText(shipClass[selShipyardItem].name, box.left,
                             box.right, box.top + CE_Scale(18));
#else
        if (hasPict)
            DrawCenteredText(shipyardLongNames[selShipyardItem], box.left, box.right, box.top + 18);
        else
            DrawCenteredText(shipClass[selShipyardItem].name, box.left, box.right, box.top + 18);
#endif
        ForeColor(blackColor);
    }
    GetDialogItemRect(shipDescDialog, kShipDescStatsItem, &itemType, &item, &box);
    if (RectInRgn(&box, GetWindowVisRgn(FrontWindow(shipDescDialog)))) {
        sel = selShipyardItem;
        ForeColor(blackColor);
        PaintRect(&box);
        ForeColor(whiteColor);
        TextFont(smallTextFont);
        TextSize(smallTextSize);

        DrawShipDescLabel(box.left, 12, DrawIndString(kGameStrList, kStrSpeed));
#ifdef CEFIX /* F29.01 */
        NumToString(CE_RoundD(shipClass[sel].maxSpeed * 100.0), buf);
#else
        NumToString(shipClass[sel].maxSpeed * 100.0, buf);
#endif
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
            DrawLiteral(" ");
            DrawString(buf);
        } else
            DrawIndString(kGameStrList, kStrNone);

        DrawShipDescLabel(box.left, 84, DrawIndString(kGameStrList, kStrTurrets));
        if (shipClass[sel].maxTurrets > 0) {
            NumToString(shipClass[sel].maxTurrets, buf);
            DrawIndString(kGameStrList, kStrMaximumOf);
            DrawLiteral(" ");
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
#ifdef CEFIX /* F29.06 */
                    if (outfitSystem[j].modType[0] == kOutfModAmmo
                        && (weaponStats[i].guidance == kGuidanceBay ? i : weaponStats[i].ammoType)
                               == outfitSystem[j].modVal[0]
                        && outfitSystem[j].techLevel < kOutfTechAbsent) {
#else
                    if (outfitSystem[j].modType[0] == kOutfModAmmo
                        && i == outfitSystem[j].modVal[0]
                        && outfitSystem[j].techLevel < kOutfTechAbsent) {
#endif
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
        DrawLiteral(" ");
        if (freeMass == 1)
            DrawString(tonString);
        else
            DrawString(tonsString);

        DrawShipDescLabel(box.left + 130, 24, DrawIndString(kGameStrList, kStrCargoColon));
        NumToString(shipClass[sel].cargo, buf);
        DrawString(buf);
        DrawLiteral(" ");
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
            DrawLiteral(" ");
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
                GetDialogItemRect(shipDescDialog, kShipDescWeaponsItem, &itemType, &item, &weaponsBox);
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
                GetDialogItemRect(shipDescDialog, kShipDescWeaponsItem, &itemType, &item, &weaponsBox);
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
                            DrawLiteral(" ");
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
                                DrawLiteral("s");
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
                                DrawLiteral(" + ");
                                DrawString(buf);
                                DrawLiteral(" ");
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
                            DrawLiteral(" ");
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
                                DrawLiteral("s");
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
        DrawLiteral(" ");
        DrawIndString(kGameStrList, kStrMeters);

        DrawShipDescLabel(box.left + 130, 60, DrawIndString(kGameStrList, kStrMass));
        NumToString(shipClass[sel].mass, buf);
        DrawString(buf);
        DrawLiteral(" ");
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
    GetDialogItemRect(shipDescDialog, kShipDescDoneItem, &itemType, &item, &box);
    if (RectInRgn(&box, GetWindowVisRgn(FrontWindow(shipDescDialog)))) {
        GetIndString(buf, kButtonStrList, kDoneButtonStr);
        DrawButton(GetDialogPort(shipDescDialog), &box, buf, 0, 0, 0);
    }
    if (bigShipPic != NULL) {
        GetDialogItemRect(shipDescDialog, kShipDescPictItem, &itemType, &item, &box);
        if (RectInRgn(&box, GetWindowVisRgn(FrontWindow(shipDescDialog))))
            DrawPicHandle(bigShipPic, &box);
    }
    SWSetPortToWindow(gSpriteWorld);
    SetDialogGWorld(shipDescDialog);
    ForeColor(blackColor);
    CopyLoadPortToDialog(shipDescDialog, NULL, &bounds);
}

/* draws those that are open */
// FUNCTION: EVNOVA 0x00497430
// MAC: _UpdateAllPortDialogs i386 0x000598a6 ppc 0x000619d8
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
#if NOVA_VER <= 10001
        else
#else
        else if (portDialog != NULL)
#endif
            MissionDialogUpdate();
    }
#if !TARGET_OS_MAC
    if (portDialog != NULL || shipyardDialog != NULL || outfitDialog != NULL
            || missionDialog != NULL)
        UpdateDialogWindow(1);
#endif
}

/* handles the events that wait; tickCount above 0: at most so many */
// FUNCTION: EVNOVA 0x00497500
// MAC: _IterateInGameEventLoop i386 0x00056859 ppc 0x0005ebe0
void IterateInGameEventLoop(short tickCount)
#if TARGET_OS_MAC
{
    EventRecord ev;
    WindowPtr window;
    Rect dragBounds;
    Str255 str;
    short i;
    Boolean exitLoop;
    Boolean gotEvent;
    Boolean depthMismatch;
    int32_t menuChoice;
    short part;
#if !TARGET_API_MAC_CARBON
    Point where;
#endif

    exitLoop = false;
    i = 0;
    while (!exitLoop) {
#if !TARGET_API_MAC_CARBON
        HandleIntroMusic(0);
#endif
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
                if (window == (WindowPtr)gWind) {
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
                    if ((FrontWindow)() == (WindowRef)gWind && !screenFaded) {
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
#if !TARGET_API_MAC_CARBON
            case inSysWindow:
                SystemClick(&ev, window);
                break;
#endif
            }
            break;
        case keyDown:
        case autoKey:
            if (ev.modifiers & cmdKey) {
                AdjustMenus();
#if NOVA_VER <= 10010
                menuChoice = MenuKey(ev.message);
                if ((short)(menuChoice >> 16) == kFileMenu && (short)menuChoice == kQuitItem && gameInProgress
                    && gameLoaded) {
                    PlaySound(beepSnd[kBeepMessage], 1, gSoundVolume, gSoundVolume);
                    ShowTheCursor();
                    HideCursorSprite();
                    RefreshSAT();
                    if (!screenFaded) {
                        GetIndString(str, kRuntimeErrorStrList, kQuitQuestion);
                        if (EVYesNoDialog(str))
                            gQuit = 1;
                        else
                            RedrawStatus(1);
                    }
                    RefreshSAT();
                }
#else
                MenuKey(ev.message);
#endif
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
            BeginUpdate((WindowRef)gWind);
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
                    CopyBits(GWorldContainerBits(&loadPort),
                             GetPortBitMapForCopyBits(GetCWindowGrafPort((WindowRef)gWind)),
                             GetCWindowPortRect((WindowRef)gWind), GetCWindowPortRect((WindowRef)gWind),
                             srcCopy, NULL);
                }
            }
            SWSetPortToWindow(gSpriteWorld);
            EndUpdate((WindowRef)gWind);
            SWSetPortToWindow(gSpriteWorld);
#if !TARGET_API_MAC_CARBON
            ValidRect(GetCWindowPortRect((WindowRef)gWind));
#else
            ValidWindowRect(gWind, GetWindowPortRect(gWind));
#endif
            break;
#if !TARGET_API_MAC_CARBON
        case diskEvt:
            if (HiWord(ev.message)) {
                where.v = where.h = 100;
                DILoad();
                DIBadMount(where, ev.message);
                DIUnload();
            }
            break;
#endif
        case osEvt:
            if (ev.message & ((int32_t)suspendResumeMessage << 24)) {
                if (ev.message & resumeFlag) {
#if NOVA_VER <= 10010
                    HideTheMenuBar();
#endif
                    inBackground = 0;
                    InitCursor();
                    cursorHidden = 0;
                    ShowTheCursor();
                    if (gSystemVersion < kMacOSXSystemVersion && mBarHidden
                        && SWIsWindowInForeground(gSpriteWorld))
                        KeepMenuBarHidden((GrafPtr)gSpriteWorld->windowFrameP->framePort);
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
                KeepMenuBarHidden((GrafPtr)gSpriteWorld->windowFrameP->framePort);
            exitLoop = true;
            break;
        }
        if (tickCount > 0 && i >= tickCount)
            exitLoop = true;
    }
}
#else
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
                        CopyBits(GWorldContainerBits(&loadPort),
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
#if NOVA_VER <= 10006
                GetIniIndString((char *)str, kRuntimeErrorStrList, kQuitQuestion);
                if (EVYesNoDialogCString(str))
#else
                GetIndString(str, kRuntimeErrorStrList, kQuitQuestion);
                if (EVYesNoDialog(str))
#endif
                    gQuit = 1;
            }
        } else {
            exitLoop = 1;
        }
        if (tickCount > 0 && i >= tickCount)
            exitLoop = 1;
    } while (!exitLoop);
}
#endif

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
// MAC: _EVNoteAlert i386 0x00055710 ppc 0x0005d994
void EVNoteAlert(const unsigned char *text)
{
    Boolean done;
    Rect box;
    short itemHit;
    short itemType;
    Handle item;
#if TARGET_OS_MAC
    Str255 str;
#endif

    done = 0;
#if TARGET_OS_MAC || NOVA_VER > 10006
    alertDialog = NULL;
#endif
    alertDialog = GetNewDialog(kNoteAlertDlogID, NULL, NULL);
    if (alertDialog == NULL)
        return;
    SetDialogGWorld(alertDialog);
    SetDialogDefaultItem(alertDialog, kAlertOKItem);
#if TARGET_OS_MAC || NOVA_VER > 10006
    ShowMacWindow(FrontWindow(alertDialog));
    SetDialogGWorld(alertDialog);
    SelectWindow(FrontWindow(alertDialog));
    SetDialogGWorld(alertDialog);
#endif
    DrawDialog(alertDialog);
    FrameDefaultButton(alertDialog, kAlertOKItem);
#if TARGET_OS_MAC
    strncpy((char *)str, (const char *)text, 254);
#endif
    GetDialogItemHandle(alertDialog, kAlertTextItem, &itemType, &item, &box);
#if TARGET_OS_MAC
    SetDialogItemText(item, str);
#elif NOVA_VER <= 10006
    SetControlText((ControlPtr)item, (const char *)text);
#else
    SetDialogItemText(item, text);
#endif
    FlushEvents(everyEvent - diskMask, 0);
    ShowTheCursor();
    do {
        ModalDialog(NULL, &itemHit);
        if (itemHit == kAlertOKItem)
            done = 1;
    } while (!done);
#if TARGET_OS_MAC
    HideWindow(GetDialogWindow(alertDialog));
#endif
    DisposeDialog(alertDialog);
    alertDialog = NULL;
}

#if !TARGET_OS_MAC && NOVA_VER <= 10006
/* EVNoteAlert for a text of the ini file */
// WIN106: 0x00459b60
void EVNoteAlertCString(const unsigned char *text)
{
    unsigned char buf[256];

    strcpy((char *)buf, (const char *)text);
    EVNoteAlert(buf);
}
#endif

// FUNCTION: EVNOVA 0x004977d0
// MAC: _EVYesNoDialog i386 0x0005558c ppc 0x0005d84c
Boolean EVYesNoDialog(unsigned char *text)
{
    Boolean done;
    Boolean result;
    Rect box;
    short itemHit;
    short itemType;
    Handle item;
#if TARGET_OS_MAC
    Str255 str;
#endif

    done = 0;
#if TARGET_OS_MAC || NOVA_VER > 10006
    alertDialog = NULL;
#endif
    alertDialog = GetNewDialog(kYesNoDlogID, NULL, NULL);
    if (alertDialog == NULL)
#if NOVA_VER <= 10002
        return; /* BUG: no value is returned */
#else
        return 0;
#endif
    SetDialogDefaultItem(alertDialog, kAlertOKItem);
    ShowMacWindow(FrontWindow(alertDialog));
    SelectWindow(FrontWindow(alertDialog));
    SetDialogGWorld(alertDialog);
    FrameDefaultButton(alertDialog, kAlertOKItem);
#if TARGET_OS_MAC
    strncpy((char *)str, (const char *)text, 254);
#endif
    GetDialogItemHandle(alertDialog, kAlertTextItem, &itemType, &item, &box);
#if TARGET_OS_MAC
    SetDialogItemText(item, str);
#elif NOVA_VER <= 10006
    SetControlText((ControlPtr)item, (const char *)text);
#else
    SetDialogItemText(item, text);
#endif
    FlushEvents(everyEvent - diskMask, 0);
    ShowTheCursor();
    do {
        ModalDialog(NULL, &itemHit);
        if (itemHit == kAlertOKItem) {
            result = 1;
            done = 1;
        }
#if !TARGET_OS_MAC && NOVA_VER <= 10006
        else if (itemHit == kAlertNoItem) {
#else
        if (itemHit == kAlertNoItem) {
#endif
            result = 0;
            done = 1;
        }
    } while (!done);
    SWSetPortToWindow(gSpriteWorld);
#if TARGET_OS_MAC
    HideWindow(GetDialogWindow(alertDialog));
#endif
    DisposeDialog(alertDialog);
    alertDialog = NULL;
    SWSetPortToWindow(gSpriteWorld);
    return result;
}

#if !TARGET_OS_MAC && NOVA_VER <= 10006
/* EVYesNoDialog for a text of the ini file */
// WIN106: 0x00459d00
Boolean EVYesNoDialogCString(const unsigned char *text)
{
    unsigned char buf[256];

    strcpy((char *)buf, (const char *)text);
    return EVYesNoDialog(buf);
}
#endif

// FUNCTION: EVNOVA 0x00497900
// MAC: _EVTextInputDialog i386 0x000552a3 ppc 0x0005d610
Boolean EVTextInputDialog(unsigned char *prompt, unsigned char *initial, short maxLen)
{
    Boolean result;
    Boolean done;
    Str255 text;
    short itemHit;
    Rect box;
    Handle item;
    short itemType;
#if TARGET_OS_MAC || NOVA_VER <= 10006
    short len;
#endif

    done = 0;
#if TARGET_OS_MAC || NOVA_VER > 10006
    alertDialog = NULL;
#endif
    alertDialog = GetNewDialog(kTextInputDlogID, NULL, NULL);
    if (alertDialog == NULL)
#if NOVA_VER <= 10002
        return; /* BUG: no value is returned */
#else
        return 0;
#endif
    SetDialogDefaultItem(alertDialog, kAlertOKItem);
    ShowMacWindow(FrontWindow(alertDialog));
    SelectWindow(FrontWindow(alertDialog));
    SetDialogGWorld(alertDialog);
    FrameDefaultButton(alertDialog, kAlertOKItem);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    PStr2CStr((char *)text, prompt);
#endif
    GetDialogItemHandle(alertDialog, kAlertTextItem, &itemType, &item, &box);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    SetControlText((ControlPtr)item, (const char *)text);
    PStr2CStr((char *)text, initial);
    GetDialogItemHandle(alertDialog, kInputTextItem, &itemType, &item, &box);
    SetControlText((ControlPtr)item, (const char *)text);
#else
    SetDialogItemText(item, prompt);
#if TARGET_OS_MAC
    strncpy((char *)text, (const char *)initial, 254);
    GetDialogItem(alertDialog, kInputTextItem, &itemType, &item, &box);
    SetDialogItemText(item, text);
#else
    GetDialogItemHandle(alertDialog, kInputTextItem, &itemType, &item, &box);
    SetDialogItemText(item, initial);
#endif
#endif
    SelectDialogItemText(alertDialog, kInputTextItem, 0, 254);
    FlushEvents(everyEvent - diskMask, 0);
    ShowTheCursor();
    do {
        ModalDialog(NULL, &itemHit);
        if (itemHit == kAlertOKItem) {
            GetDialogItemHandle(alertDialog, kInputTextItem, &itemType, &item, &box);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
            GetControlText((ControlPtr)item, (char *)text);
#else
            GetDialogItemText(item, text);
#endif
#if TARGET_OS_MAC
            PtoCstr(text);
#endif
#if TARGET_OS_MAC || NOVA_VER <= 10006
            len = strlen((char *)text);
            if (len <= maxLen) {
#else
            if (text[0] <= maxLen) {
#endif
                result = 1;
                done = 1;
            } else {
                SysBeep(0);
                SelectDialogItemText(alertDialog, kInputTextItem, 0, maxLen - 1);
            }
        }
#if !TARGET_OS_MAC && NOVA_VER <= 10006
        else if (itemHit == kInputCancelItem) {
#else
        if (itemHit == kInputCancelItem) {
#endif
            result = 0;
            done = 1;
        }
    } while (!done);
    GetDialogItemHandle(alertDialog, kInputTextItem, &itemType, &item, &box);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    GetControlText((ControlPtr)item, (char *)text);
    CStr2PStr((char *)textInputString, (const char *)text);
#else
    GetDialogItemText(item, textInputString);
#endif
    SWSetPortToWindow(gSpriteWorld);
    DisposeDialog(alertDialog);
    alertDialog = NULL;
    SWSetPortToWindow(gSpriteWorld);
    return result;
}

/* true when everything was loaded already */
// FUNCTION: EVNOVA 0x00497b70
// MAC: _RetrieveMenuIcon i386 0x0004f425 ppc 0x000580cc
#if TARGET_OS_MAC
Boolean RetrieveMenuIcon(short picID, CGrafPtr dest, Rect *destRect)
#else
Boolean RetrieveMenuIcon(short picID, GWorldContainer *dest, Rect *destRect)
#endif
{
    short i;
    short slot;
    uint32_t oldest;
    PicHandle pic;
    CGrafPtr savedPort;
#if NOVA_VER > 10000
    Boolean noPicture;
#endif

#if NOVA_VER > 10000
    noPicture = false;
#endif
    slot = -1;
    for (i = 0; i < kPictCacheSlots; i++) {
        if (iconCache[i].picID == -1)
            slot = i;
        if (iconCache[i].picID == picID) {
            CopyBits(GWorldContainerBits(&iconsPort), MenuIconBits(dest),
                     &listPicOffRect[i], destRect, srcCopy, NULL);
            iconCache[i].stamp = TickCount();
#if NOVA_VER > 10000
            noPicture = true;
#endif
            return true;
        }
    }
    if (slot == -1) {
#if NOVA_VER <= 10000
        slot = 0;
        oldest = iconCache[i].stamp; /* BUG: i is kPictCacheSlots here, one past the last slot */
        for (i = 1; i < kPictCacheSlots; i++) {
#else
        oldest = iconCache[0].stamp;
        for (i = 0; i < kPictCacheSlots; i++) {
#endif
            if (iconCache[i].stamp < oldest) {
                oldest = iconCache[i].stamp;
                slot = i;
            }
        }
    }
    if (slot < 0 || slot >= kPictCacheSlots)
        slot = 0;
    GetPort((GrafPtr *)&savedPort);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    GWorldContainerSetPort(&iconsPort);
#else
    SetPort((GrafPtr)iconsPort.world);
#endif
    ForeColor(blackColor);
    pic = GetPicture(picID);
    if (pic != NULL) {
        DrawPicHandle(pic, &listPicOffRect[slot]);
        QDReleaseResource(pic);
#if NOVA_VER <= 10000
    } else {
        PaintRect(&listPicOffRect[slot]);
    }
    iconCache[slot].picID = picID;
    iconCache[slot].stamp = TickCount();
#else
        iconCache[slot].picID = picID;
        iconCache[slot].stamp = TickCount();
        noPicture = false;
    } else {
        PaintRect(&listPicOffRect[slot]);
        noPicture = true;
    }
#endif
    SetPort((GrafPtr)savedPort);
    CopyBits(GWorldContainerBits(&iconsPort), MenuIconBits(dest),
             &listPicOffRect[slot], destRect, srcCopy, NULL);
#if NOVA_VER <= 10000
    return false;
#else
    return noPicture;
#endif
}

/* the game comes to the front */
// FUNCTION: EVNOVA 0x00497cf0
// MAC: _SwitchedIn i386 0x000513a4 ppc 0x00059ca0
void SwitchedIn(EventRecord *ev)
{
#if TARGET_API_MAC_CARBON
    ProcessSerialNumber psn;

    if (GetCurrentProcess(&psn) != procNotFound)
        SetFrontProcess(&psn);
#endif
    inBackground = 0;
    lastFPSUpdateTime = 0;
    fpsCounter = 0;
    gSpeedMult = 1.0;
    OSCursorReset();
    cursorHidden = 0;
    ShowTheCursor();
    if (introMusicMovie != NULL)
#if NOVA_VER > 10010
        introMusicPaused = 0;
#else
        StartMovie(introMusicMovie);
#endif
}

/* another program comes to the front */
// FUNCTION: EVNOVA 0x00497d50
// MAC: _SwitchedOut i386 0x0004f381 ppc 0x00057ff8
void SwitchedOut(EventRecord *ev)
{
    inBackground = 1;
    if (introMusicMovie != NULL)
#if NOVA_VER > 10010
        introMusicPaused = 1;
#else
        StopMovie(introMusicMovie);
#endif
#if !TARGET_OS_MAC || TARGET_API_MAC_CARBON
    if (warpUpSnd[0] != NULL && ST_IsSoundPlaying(warpUpSnd[0]) != 0)
        ST_HaltSound(warpUpSnd[0]);
    if (warpUpSnd[1] != NULL && ST_IsSoundPlaying(warpUpSnd[1]) != 0)
        ST_HaltSound(warpUpSnd[1]);
#endif
    OSCursorReset();
    cursorHidden = 0;
    ShowTheCursor();
    SWSetPortToWindow(gSpriteWorld);
    ForeColor(blackColor);
    BackColor(whiteColor);
}

// FUNCTION: EVNOVA 0x00497df0
// MAC: _RefreshWindowBuffer i386 0x00051420 ppc 0x00059d54
void RefreshWindowBuffer(void)
{
#if !TARGET_OS_MAC || TARGET_API_MAC_CARBON
    SWSetPortToWorkArea(gSpriteWorld);
    if (gameLoaded && gameInProgress)
        SetSystemBackgroundColor();
    else
        ForeColor(blackColor);
    PaintRect(&gSpriteWorld->workFrameP->frameRect);
    ForeColor(blackColor);
    SWSetPortToWindow(gSpriteWorld);
#if TARGET_OS_MAC
    if (useLegacyRenderingPipeline) {
        SetRetainedWindow(gWind, false);
        CopyBits(GetPortPixMapBits(gSpriteWorld->workFrameP->framePort),
                 GetPortPixMapBits(GetWindowPort(gWind)),
                 &gSpriteWorld->workFrameP->frameRect,
                 &gSpriteWorld->windowFrameP->frameRect,
                 srcCopy, NULL);
        QDFlushPortBuffer(GetWindowPort(gWind), NULL);
        SetRetainedWindow(gWind, true);
        QDFlushPortBuffer(GetWindowPort(gWind), NULL);
    } else {
        QDFlushPortBuffer(GetWindowPort(gWind), NULL);
    }
#else
    CopyBits(GetPortBitMapForCopyBits(
                 gSpriteWorld->workFrameP->framePort),
#if NOVA_VER <= 10006
             GetPortBitMapForCopyBits((CGrafPtr)gWind),
#else
             GetPortBitMapForCopyBits(GetCWindowGrafPort(gWind)),
#endif
             &gSpriteWorld->workFrameP->frameRect,
             &gSpriteWorld->windowFrameP->frameRect,
             srcCopy, NULL);
    ScreenEndScene();
#endif
#endif
}

pascal Boolean CapturedAssignmentFilter(int32_t unused, EventRecord *ev, short *itemHit);

#define kCaptureDlogID 1018
#define kCapturePictID 8516
#define kCaptureStrIdx 118

#define kCaptureOwnItem    1
#define kCaptureEscortItem 2
#define kCaptureTextItem   3

/* true: the player takes the ship for his own, false: as an escort */
// FUNCTION: EVNOVA 0x00497eb0
// MAC: _DoCapturedShipAssignmentDialog i386 0x0005b508 ppc 0x000635a8
Boolean DoCapturedShipAssignmentDialog(void)
{
    Boolean done;
    Boolean result;
    short itemHit;

    done = 0;
#if TARGET_OS_MAC || NOVA_VER > 10006
    captureDialog = NULL;
#endif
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
#if !TARGET_OS_MAC && NOVA_VER <= 10006
        else if (itemHit == kCaptureEscortItem) {
#else
        if (itemHit == kCaptureEscortItem) {
#endif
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
// MAC: _CapturedAssignmentFilter i386 0x00051782 ppc 0x0005a024
pascal Boolean CapturedAssignmentFilter(int32_t unused, EventRecord *ev, short *itemHit)
{
    Point where;
    short button;
    FilterKey key;

    if (ev->what == kKeyDown) {
        key = FilterKeyOf(ev);
#if NOVA_VER <= 10010
        key = tolower(key);
#endif
        if (key == kMKey) {
            *itemHit = kCaptureOwnItem;
            return 1;
        }
        if (key == kEKey) {
            *itemHit = kCaptureEscortItem;
            return 1;
        }
    }
    if (ev->what == kMouseDown) {
        CopyPoint(where, ev->where);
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
    if (ev->what == kUpdateEvt) {
        BeginUpdate(GetDialogWindow(captureDialog));
        CapturedAssignmentDialogUpdate();
        EndUpdate(GetDialogWindow(captureDialog));
    }
    return 0;
}

// FUNCTION: EVNOVA 0x00498110
// MAC: _CapturedAssignmentDialogUpdate i386 0x0005157d ppc 0x00059e90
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
    PaintDialogBackground(captureDialog, captureBackgroundPic, &bounds);
    ForeColor(whiteColor);
    BackColor(blackColor);
    GetDialogItemRect(captureDialog, kCaptureTextItem, &itemType, &item, &box);
    strcpy(text, "");
    StrcatIndCString(text, kGameStrList, kCaptureStrIdx);
    TETextBox(text, strlen(text), &box, 0);
    ForeColor(blackColor);
    BackColor(whiteColor);
    DrawCapAssignButtons(-1);
    SWSetPortToWindow(gSpriteWorld);
    SetDialogGWorld(captureDialog);
    ForeColor(blackColor);
    CopyLoadPortToDialog(captureDialog, GetWindowVisRgn(FrontWindow(captureDialog)), &bounds);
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

/* the mac ShowTextDialog paints gWind through GetWindowPortRect */
#if TARGET_OS_MAC
#define GetCWindowPortRect(w) GetWindowPortRect(w)
#endif

/* what lies behind a text dialog while the game is paused */
#define RepaintMainScreen() \
    { \
        if (showingIntroText) { \
            SetGWorldContainer(&loadPort); \
            ForeColor(blackColor); \
            PaintRect(&loadPort.bounds); \
            SWSetPortToWindow(gSpriteWorld); \
            ForeColor(blackColor); \
            PaintRect(GetCWindowPortRect((WindowRef)gWind)); \
        } else { \
            mainScreenBackgroundDirty = 1; \
            MainScreenUpdate(kUpdateWindow); \
        } \
    }

/* shows textShowString; allowMap: with a button for the map */
// FUNCTION: EVNOVA 0x004982a0
// MAC: _ShowTextDialog i386 0x0005a752 ppc 0x000628d4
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
#if TARGET_OS_MAC
    FontInfo fontInfo;
#endif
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
                RefreshBehindDialog();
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
    GetDialogItemHandle(textDialog, kTextTextItem, &itemType, &item, &box);
    textDialogTextHandle = TENew(&box, &box);
    (*textDialogTextHandle)->txFont = smallTextFont;
    (*textDialogTextHandle)->txSize = smallTextSize;
    TextFont((*textDialogTextHandle)->txFont);
    TextSize((*textDialogTextHandle)->txSize);
    TESetLineMetrics(textDialogTextHandle, fontInfo);
    TESetText(textShowString, strlen(textShowString), textDialogTextHandle);
    textHeight = TEMeasureText(textDialogTextHandle, box.right - box.left);
    GetDialogItemHandle(textDialog, kTextTextItem, &itemType, &item, &box);
    viewHeight = box.bottom - box.top;
    if (textHeight < viewHeight && descResourcePictId < kFirstResourceID) {
        if (textHeight >= kTextDlgMinHeight)
            minHeight = textHeight;
        else
            minHeight = kTextDlgMinHeight;
#if !TARGET_OS_MAC && NOVA_VER <= 10006
        GetDialogPortRect(textDialog, &box);
#else
        box = *GetDialogPortRect(textDialog);
#endif
        slack = viewHeight - minHeight - kTextDlgSlackMargin;
        box.bottom -= slack;
        SizeDialogWindow(textDialog, box.right - box.left, box.bottom - box.top, true);
        pt.h = pt.v = 0;
#if TARGET_OS_MAC
        LocalToGlobal(&pt);
#endif
        pt.v += slack * kTextDlgRecentre;
#if TARGET_OS_MAC
        MoveWindow(GetDialogWindow(textDialog), pt.h, pt.v, true);
#else
        OffsetDialogWindow(textDialog, pt.h, pt.v, true);
#endif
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
        GetDialogItemRect(textDialog, kTextTextItem, &itemType, &item,
                      &(*textDialogTextHandle)->destRect);
        GetDialogItemRect(textDialog, kTextTextItem, &itemType, &item,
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
            RefreshBehindDialog();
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
                RefreshBehindDialog();
                RedrawStatus(1);
            }
            FadeScreenIn();
        }
    }
}

#if TARGET_OS_MAC
#undef GetCWindowPortRect
#endif

/* sets canBuy for selShipyardItem */
// FUNCTION: EVNOVA 0x00498dc0
// MAC: _CalcShipCanBuy i386 0x0004f5eb ppc 0x000582b4
void CalcShipCanBuy(void)
{
    int32_t price;
    int32_t need;
    int32_t tradeIn;
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    int i;
#else
    short i;
#endif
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
// MAC: _SetupListRects i386 0x00051a2c ppc 0x0005a340
void SetupListRects(Rect *box)
{
#ifdef CEFIX /* F12.60 */
    int i;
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
#else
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
#endif
}

#define kScrollTicksToLines 0.01667 /* about 1/60 */

// FUNCTION: EVNOVA 0x00499270
// MAC: _ScrollDialogText i386 0x00051839 ppc 0x0005a10c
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
    ForeColor(whiteColor);
    BackColor(blackColor);
    TEPinScroll(0, dv, hTE);
    ForeColor(blackColor);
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

    GetDialogItemRect(dlg, item, &type, &handle, &box);
    SWSetPortToWindow(gSpriteWorld);
    SetDialogGWorld(dlg);
    ForeColor(blackColor);
    CopyBits(GWorldContainerBits(&loadPort), GetPortBitMapForCopyBits(GetDialogPort(dlg)),
             &box, &box, srcCopy, NULL);
}

#define kScrollPageStep 250

// FUNCTION: EVNOVA 0x00499440
// MAC: _TextDialogFilter i386 0x00051f77 ppc 0x0005a820
pascal Boolean TextDialogFilter(int32_t unused, EventRecord *ev, short *itemHit)
{
    Rect box;
    Point where;
    short itemType;
    Handle item;
    short button;
    FilterKey key;

    if (ev->what == kKeyDown || ev->what == kAutoKey) {
        QuickKeyCheckHandler();
        if (QuickKeyCheck(keyPrefs.map)) {
            *itemHit = kTextMapItem;
            return 1;
        }
        key = FilterKeyOf(ev);
        if (ev->what == kKeyDown) {
            if (IsDoneKey(key)) {
                *itemHit = kTextOkItem;
                return 1;
            }
        }
        if (canScrollTextUp) {
            if (key == kUpArrowKey) {
                *itemHit = kTextScrollUpItem;
                return 1;
            }
            if (key == kHomeKey) {
                ScrollDialogText(textDialog, kTextTextItem, textDialogTextHandle, kScrollToEnd, 1);
                *itemHit = -1;
                canScrollTextUp = 0;
                return 1;
            }
            if (key == kPageUpKey) {
                ScrollDialogText(textDialog, kTextTextItem, textDialogTextHandle, kScrollPageStep, 1);
                *itemHit = -1;
                return 1;
            }
        }
        if (canScrollTextDown) {
            if (key == kDownArrowKey) {
                *itemHit = kTextScrollDownItem;
                return 1;
            }
            if (key == kEndKey) {
                ScrollDialogText(textDialog, kTextTextItem, textDialogTextHandle, -kScrollToEnd, 1);
                *itemHit = -1;
                canScrollTextDown = 0;
                return 1;
            }
            if (key == kPageDownKey) {
                ScrollDialogText(textDialog, kTextTextItem, textDialogTextHandle, -kScrollPageStep, 1);
                *itemHit = -1;
                return 1;
            }
        }
    }
    if (ev->what == kMouseDown) {
        SetDialogGWorld(textDialog);
        CopyPoint(where, ev->where);
        GlobalToLocal(&where);
        if (canScrollTextUp) {
            GetDialogItemRect(textDialog, kTextScrollUpItem, &itemType, &item, &box);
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
            GetDialogItemRect(textDialog, kTextScrollDownItem, &itemType, &item, &box);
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
        BeginUpdate(GetDialogWindow(textDialog));
        TextDialogUpdate();
        EndUpdate(GetDialogWindow(textDialog));
    }
    return 0;
}

// FUNCTION: EVNOVA 0x00499870
// MAC: _TextDialogUpdate i386 0x00051b40 ppc 0x0005a474
void TextDialogUpdate(void)
{
    PicHandle loaded;
    Rect r;
    Rect r2;
    short itemType;
    Handle item;

    SetGWorldContainer(&loadPort);
    ForeColor(blackColor);
    PaintRect(DialogPortRect(textDialog, &r2));
    if (descResourcePictId < kFirstResourceID) {
        if (textDialogBackgroundPic[kBackdropMiddle] != NULL) {
            QDGetPictureBounds(textDialogBackgroundPic[kBackdropMiddle], &r);
            OffsetRect(&r, -r.left, -r.top);
            if (textDialogBackgroundPic[kBackdropTop] != NULL) {
                QDGetPictureBounds(textDialogBackgroundPic[kBackdropTop], &r2);
                OffsetRect(&r2, -r2.left, -r2.top);
                OffsetRect(&r, 0, r2.bottom);
            }
#ifdef CEFIX /* F12.61 */
            CE_ScaleOffsetRect(&r, GetDialogPortRect(textDialog)->left,
                               GetDialogPortRect(textDialog)->top);
#else
            OffsetRectToDialog(&r, textDialog, &r2);
#endif
            DrawPicHandle(textDialogBackgroundPic[kBackdropMiddle], &r);
        }
        if (textDialogBackgroundPic[kBackdropTop] != NULL) {
            QDGetPictureBounds(textDialogBackgroundPic[kBackdropTop], &r);
            OffsetRect(&r, -r.left, -r.top);
#ifdef CEFIX /* F12.62 */
            CE_ScaleOffsetRect(&r, GetDialogPortRect(textDialog)->left,
                               GetDialogPortRect(textDialog)->top);
#else
            OffsetRectToDialog(&r, textDialog, &r2);
#endif
            DrawPicHandle(textDialogBackgroundPic[kBackdropTop], &r);
        }
        if (textDialogBackgroundPic[kBackdropBottom] != NULL) {
            QDGetPictureBounds(textDialogBackgroundPic[kBackdropBottom], &r);
            OffsetRect(&r, -r.left, -r.top);
#ifdef CEFIX /* F12.63 */
            CE_ScaleOffsetRectBottom(&r, GetDialogPortRect(textDialog)->left,
                                     GetDialogPortRect(textDialog)->bottom - (r.bottom - r.top));
#else
            OffsetRectToDialogBottom(&r, textDialog, &r2);
#endif
            DrawPicHandle(textDialogBackgroundPic[kBackdropBottom], &r);
        }
    } else if (textDialogBackgroundPic[0] != NULL) {
        DrawPicHandle(textDialogBackgroundPic[0], DialogPortRect(textDialog, &r2));
    }
    DrawTextButtons(-1);
    TextFont(smallTextFont);
    TextSize(smallTextSize);
    if (descResourcePictId >= kFirstResourceID) {
        loaded = GetPicture(descResourcePictId);
        if (loaded != NULL) {
            GetDialogItemRect(textDialog, kTextPictItem, &itemType, &item, &r);
            DrawPicHandle(loaded, &r);
            QDReleaseResource(loaded);
        }
    }
    (*textDialogTextHandle)->inPort = (GrafPtr)loadPort.world;
    GetDialogItemRect(textDialog, kTextTextItem, &itemType, &item, &r);
    ForeColor(whiteColor);
    BackColor(blackColor);
    TEUpdate(&r, textDialogTextHandle);
    ForeColor(blackColor);
    BackColor(whiteColor);
    (*textDialogTextHandle)->inPort = (GrafPtr)GetDialogPort(textDialog);
    SWSetPortToWindow(gSpriteWorld);
    SetDialogGWorld(textDialog);
    GetDialogItemRect(textDialog, kTextOkItem, &itemType, &item, &r);
    ForeColor(blackColor);
    CopyLoadPortToDialog(textDialog, NULL, DialogPortRect(textDialog, &r2));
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

#if TARGET_OS_MAC
/* unused */
// MAC: _MyModalDialogIsland i386 0x0005a749 ppc 0x000628d0
void MyModalDialogIsland(DialogPtr dlg, void *eventProc, short *itemHit, short *modifiers)
{
    MyModalDialog(dlg, eventProc, itemHit, modifiers);
}
#endif

// FUNCTION: EVNOVA 0x00499c10
// MAC: _DoPlayerInfoDialog i386 0x0005a00a ppc 0x00062244
void DoPlayerInfoDialog(void)
{
    Rect r;
    Rect windowRect;
#if NOVA_VER > 10002
    Rect buttonBox[2];
#else
    Rect buttonBox[1];
#endif
    Rect textBox;
    short itemHit;
#if TARGET_OS_MAC || NOVA_VER > 10006
    short itemType;
#else
    DialogItemType itemType;
#endif
    Handle item;
    Point pt;
#if TARGET_OS_MAC
    FontInfo fontInfo;
#endif
#if NOVA_VER > 10000
    unsigned char buf[256];
#endif
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    char text[256];
#endif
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
#if TARGET_OS_MAC || NOVA_VER > 10006
    infoDialog = NULL;
#endif
    infoDialog = GetNewDialog(kPlayerInfoDlogID, PlayerInfoDialogUpdate, PlayerInfoFilter);
    if (infoDialog == NULL)
        return;
    for (i = 0; i < kBackdropPicts; i++)
        playerInfoBackgroundPic[i] = GetPicture(kPlayerInfoFirstPictID + i);
    SetDialogGWorld(infoDialog);
    SetupPlayerInfoText();
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    GetDialogPortRect(infoDialog, &windowRect);
#else
    windowRect = *GetDialogPortRect(infoDialog);
#endif
    GetDialogItemHandle(infoDialog, kInfoTextItem, &itemType, &item, &textBox);
    GetDialogItemHandle(infoDialog, kInfoDoneItem, &itemType, &item, &buttonBox[0]);
#if NOVA_VER > 10002
    GetDialogItemHandle(infoDialog, kInfoJettisonItem, &itemType, &item, &buttonBox[1]);
#endif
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
        height = TEWrappedHeight(textDialogTextHandle);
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
#if TARGET_OS_MAC
        LocalToGlobal(&pt);
#endif
        pt.v -= delta * 0.5;
#if TARGET_OS_MAC
        MoveWindow(GetDialogWindow(infoDialog), pt.h, pt.v, true);
#else
        OffsetDialogWindow(infoDialog, pt.h, pt.v, true);
#endif
        r = buttonBox[0];
        OffsetRect(&r, 0, delta);
        GetDialogItem(infoDialog, kInfoDoneItem, &itemType, &item, &buttonBox[0]);
        SetDialogItem(infoDialog, kInfoDoneItem, itemType, item, &r);
#if NOVA_VER > 10002
        r = buttonBox[1];
        GetDialogItem(infoDialog, kInfoJettisonItem, &itemType, &item, &buttonBox[1]);
        OffsetRect(&r, 0, delta);
        SetDialogItem(infoDialog, kInfoJettisonItem, itemType, item, &r);
#elif NOVA_VER > 10001
        r = buttonBox[0]; /* BUG: item 7 is moved onto item 1 */
        OffsetRect(&r, 0, delta);
        GetDialogItem(infoDialog, kInfoJettisonItem, &itemType, &item, &buttonBox[0]);
        SetDialogItem(infoDialog, kInfoJettisonItem, itemType, item, &r);
#endif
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
#if NOVA_VER > 10000
        if (itemHit == kInfoJettisonItem && selPlayerInfoMode == kInfoCargoPage) {
            if (PlayerHasJettisonableCargo()) {
                GetIndString(buf, kGameStrList, kStrJettisonQuestion);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
                PStr2CStr(text, buf);
                if (EVYesNoDialog((unsigned char *)text)) {
#else
                if (EVYesNoDialog(buf)) {
#endif
                    JettisonCargo(1);
                    done = 1;
                }
            }
            RedrawDialog(infoDialog);
        }
#endif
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
#if TARGET_OS_MAC
    RefreshSAT();
#elif NOVA_VER <= 10006
    RedrawDialogs(1);
#endif
    FlushEvents(kClickEvents, 0);
}

// FUNCTION: EVNOVA 0x0049a3a0
// MAC: _PlayerInfoFilter i386 0x00053ae9 ppc 0x0005c1b8
pascal Boolean PlayerInfoFilter(int32_t unused, EventRecord *ev, short *itemHit)
{
    Point where;
    short button;
    FilterKey key;

    if (ev->what == kKeyDown || ev->what == kAutoKey) {
        key = FilterKeyOf(ev);
        if (key == kTabKey) {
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
#if TARGET_OS_MAC
            if (key == kEnterKey || key == kReturnKey || key == kEscapeKey || KeyCheck(keyPrefs.playerInfo)) {
#else
            if (IsDoneKey(key) || KeyCheck(keyPrefs.playerInfo)) {
#endif
                *itemHit = kInfoDoneItem;
                return 1;
            }
        }
    }
    if (ev->what == kMouseDown) {
        CopyPoint(where, ev->where);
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
#if NOVA_VER > 10000
        if (button == 5) {
            *itemHit = kInfoJettisonItem;
            return 1;
        }
#endif
        *itemHit = -1;
        return 1;
    }
    if (ev->what == kUpdateEvt) {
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

// FUNCTION: EVNOVA 0x0049a540
// MAC: _PlayerInfoDialogUpdate i386 0x0005244f ppc 0x0005ac78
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
    ForeColor(blackColor);
    PaintRect(DialogPortRect(infoDialog, &box2));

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
#if !TARGET_OS_MAC && NOVA_VER <= 10006
            GetDialogPortRect(infoDialog, &bounds);
            box.bottom = (bounds.bottom - bounds.top) - (box2.bottom - box2.top);
#else
            box.bottom = (GetDialogPortRect(infoDialog)->bottom -
                             GetDialogPortRect(infoDialog)->top) -
                            (box2.bottom - box2.top);
#endif
        }
        QDGetPictureBounds(playerInfoBackgroundPic[kBackdropMiddle], &box2);
        if (box.bottom - box.top < box2.bottom - box2.top)
            box.bottom = box.top + (box2.bottom - box2.top);
#ifdef CEFIX /* F12.64 */
        CE_ScaleOffsetRect(&box, GetDialogPortRect(infoDialog)->left,
                           GetDialogPortRect(infoDialog)->top);
#else
        OffsetRectToDialog(&box, infoDialog, &box2);
#endif
        DrawPicHandle(playerInfoBackgroundPic[kBackdropMiddle], &box);
    }

    if (playerInfoBackgroundPic[kBackdropTop] != NULL) {
        QDGetPictureBounds(playerInfoBackgroundPic[kBackdropTop], &box);
        OffsetRect(&box, -box.left, -box.top);
#ifdef CEFIX /* F12.65 */
        CE_ScaleOffsetRect(&box, GetDialogPortRect(infoDialog)->left,
                           GetDialogPortRect(infoDialog)->top);
#else
        OffsetRectToDialog(&box, infoDialog, &box2);
#endif
        DrawPicHandle(playerInfoBackgroundPic[kBackdropTop], &box);
    }

    if (playerInfoBackgroundPic[kBackdropBottom] != NULL) {
        QDGetPictureBounds(playerInfoBackgroundPic[kBackdropBottom], &box);
        OffsetRect(&box, -box.left, -box.top);
#ifdef CEFIX /* F12.66 */
        CE_ScaleOffsetRectBottom(&box, GetDialogPortRect(infoDialog)->left,
                                 GetDialogPortRect(infoDialog)->bottom -
                                 (box.bottom - box.top));
#else
        OffsetRectToDialogBottom(&box, infoDialog, &box2);
#endif
        DrawPicHandle(playerInfoBackgroundPic[kBackdropBottom], &box);
    }

    TextFont(smallTextFont);
    TextSize(smallTextSize);
    GetDialogItemRect(infoDialog, kInfoTextItem, &itemType, &itemHandle, &box);
    if (RectInRgn(&box, GetWindowVisRgn(FrontWindow(infoDialog)))) {
        if (selPlayerInfoMode == kInfoGeneralPage) {
            DrawPlayerInfoLabel(5, 12, DrawIndString(kGameStrList, kStrPilotName));
            DrawString(playerName);

            DrawPlayerInfoLabel(5, 28, DrawIndString(kGameStrList, kStrCurrentDate));
            DateToMedString(gameTime, buf);
            DrawCText(buf);

            DrawPlayerInfoLabel(5, 44, DrawIndString(kGameStrList, kStrSystem));
            DrawString(systemData[shipData->curSystem].name);
            if (cheatsActive) {
                DrawLiteral(" (");
                NumToString(shipData->curSystem + kFirstResourceID, cheatBuf);
                DrawString(cheatBuf);
                DrawLiteral(")");
            }

            DrawPlayerInfoLabel(5, 60, DrawIndString(kGameStrList, kStrLegalStatus));
            if (SystemIsInhabited(shipData->curSystem)) {
                DrawLegalStatusString(shipData->curSystem);
                if (cheatsActive) {
                    DrawLiteral(" (");
                    NumToString(playerRecord[shipData->curSystem], cheatBuf);
                    DrawString(cheatBuf);
                    DrawLiteral(")");
                }
            } else {
                DrawIndString(kGameStrList, kStrNA);
            }

            DrawPlayerInfoLabel(5, 76, DrawIndString(kGameStrList, kStrCombatRating));
            DrawCombatRatingString();
            if (cheatsActive) {
                DrawLiteral(" (");
                NumToString(playerKills, cheatBuf);
                DrawString(cheatBuf);
                DrawLiteral(")");
            }

            DrawPlayerInfoLabel(205, 12, DrawIndString(kGameStrList, kStrShipName));
            DrawString(shipName);

            DrawPlayerInfoLabel(205, 28, DrawIndString(kGameStrList, kStrShipClass));
            DrawString(shipClass[shipData->type].name);
            if (cheatsActive) {
                DrawLiteral(" (");
                NumToString(shipData->type + kFirstResourceID, cheatBuf);
                DrawString(cheatBuf);
                DrawLiteral(")");
            }

            DrawPlayerInfoLabel(205, 44, DrawIndString(kGameStrList, kStrTurnRate));
#ifdef CEFIX /* F29.02 */
            NumToString(CE_TruncF32(ShipTurnRate(shipData) * 30.0f), (StringPtr)buf);
#else
            NumToString(ShipTurnRate(shipData) * 30.0f, (StringPtr)buf);
#endif
            DrawString((const unsigned char *)buf);
            DrawIndString(kGameStrList, kStrDegreesPerSec);

            DrawPlayerInfoLabel(205, 60, DrawIndString(kGameStrList, kStrAccelRate));
#ifdef CEFIX /* F29.03 */
            NumToString(CE_TruncF32(ShipAccelRate(shipData) * 2500.0), (StringPtr)buf);
#else
            NumToString(ShipAccelRate(shipData) * 2500.0, (StringPtr)buf);
#endif
            DrawString((const unsigned char *)buf);

            DrawPlayerInfoLabel(205, 76, DrawIndString(kGameStrList, kStrMaxSpeed));
#ifdef CEFIX /* F29.04-05 */
            if (strictPlay)
                NumToString(CE_TruncF32(ShipMaxSpeed(shipData) * 100.0f), (StringPtr)buf);
            else /* the type's own speed: ShipMaxSpeed gives the player 1.5 times as much */
                NumToString(CE_TruncF32(ShipMaxSpeed(shipData) * 100.0f *
                                        (2.0 / 3.0)), (StringPtr)buf);
#else
            if (strictPlay)
                NumToString(ShipMaxSpeed(shipData) * 100.0f, (StringPtr)buf);
            else /* the type's own speed: ShipMaxSpeed gives the player 1.5 times as much */
                NumToString(ShipMaxSpeed(shipData) * 100.0f * (2.0 / 3.0), (StringPtr)buf);
#endif
            DrawString((const unsigned char *)buf);

            RGBForeColor(&rgbLightGrey);
            MoveTo(box.left + 205, box.top + 92);
            pstrcpy((StringPtr)buf, creditsString);
            if (buf[0] > 0)
                buf[1] = toupper(buf[1]);
            DrawString((const unsigned char *)buf);
            DrawLiteral(":");
            ForeColor(whiteColor);
            MoveTo(box.left + 280, box.top + 92);
            DrawCommaNumber(shipData->credits);

            DrawPlayerInfoLabel(5, 92, DrawString(shieldString[kShieldStatusLabel]));
#if NOVA_VER > 10000
            if (ShipShieldCapacity(shipData) > 0.0) {
#endif
                if (shipData->shield >= 0.0f) {
                    if (shipData->shield <= ShipShieldCapacity(shipData)) {
                        NumToString(shipData->shield / ShipShieldCapacity(shipData) * 100.0, (StringPtr)buf);
                        DrawString((const unsigned char *)buf);
                        DrawLiteral("%");
                    } else {
                        DrawLiteral("100%");
                    }
                } else {
                    DrawLiteral("0%");
                }
#if NOVA_VER > 10000
            } else {
                DrawIndString(kGameStrList, kStrNA);
            }
#endif

            DrawPlayerInfoLabel(5, 108, DrawString(armorString[kArmorStatusLabel]));
            if (IsDying(shipData)) {
                DrawIndString(kGameStrList, kStrFailed);
#if NOVA_VER <= 10000
            } else {
#elif !TARGET_OS_MAC && NOVA_VER <= 10006
            } else if (ShipArmorCapacity(shipData) > 0.0f) {
#else
            } else if (ShipArmorCapacity(shipData) > 0.0) {
#endif
                if (shipData->armor <= ShipArmorCapacity(shipData)) {
#if !TARGET_OS_MAC && NOVA_VER <= 10006
                    NumToString(shipData->armor / ShipArmorCapacity(shipData) * 100.0f, (StringPtr)buf);
#else
                    NumToString(shipData->armor / ShipArmorCapacity(shipData) * 100.0, (StringPtr)buf);
#endif
                    DrawString((const unsigned char *)buf);
                    DrawLiteral("%");
                } else {
                    DrawLiteral("100%");
                }
#if NOVA_VER > 10000
            } else {
                DrawIndString(kGameStrList, kStrNA);
#endif
            }

            DrawPlayerInfoLabel(5, 124, DrawString(fuelString[kFuelEnergyStatus]));
#if NOVA_VER <= 10000
            if (ShipFuelCapacity(shipData) == 0) {
#else
            if (ShipFuelCapacity(shipData) <= 0.0) {
#endif
                DrawIndString(kGameStrList, kStrNone);
            } else {
                NumToString(shipData->fuel / (float)ShipFuelCapacity(shipData) * 100.0, (StringPtr)buf);
                DrawString((const unsigned char *)buf);
                DrawLiteral("%");
                n = shipData->fuel / kHyperFuelUnit;
                if (n > 0) {
                    DrawLiteral("  (");
                    NumToString(n, (StringPtr)buf);
                    DrawString((const unsigned char *)buf);
                    DrawLiteral(" ");
                    if (n > 1)
                        DrawIndString(kGameStrList, kStrJumps);
                    else
                        DrawIndString(kGameStrList, kStrJump);
                    if ((short)shipData->fuel % kJumpFuel > 0) {
                        DrawLiteral(" ");
                        DrawIndString(kGameStrList, kStrPlus);
                        DrawLiteral(" ");
                        DrawString(fuelString[kFuelManeuvering]);
                    }
                    DrawLiteral(")");
                } else if (shipData->fuel > 0.0f) {
                    DrawLiteral("  (");
                    DrawString(fuelString[kFuelManeuvering]);
                    DrawLiteral(" ");
                    DrawIndString(kGameStrList, kStrOnly);
                    DrawLiteral(")");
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

#if NOVA_VER > 10006
            if (stellarWorth < 0) {
                escortWorth -= stellarWorth;
                stellarWorth = 0;
            }
#endif
            if (escortWorth > 0 || stellarWorth > 0) {
                RGBForeColor(&rgbLightGrey);
                MoveTo(box.left + 5, box.top + 140);
                if (escortWorth > stellarWorth) {
                    DrawIndString(kGameStrList, kStrExpenses);
                    DrawLiteral("  ");
                    ForeColor(whiteColor);
                    DrawCommaNumber(escortWorth - stellarWorth);
                } else if (escortWorth != 0) {
                    DrawIndString(kGameStrList, kStrNet);
                    DrawLiteral(" ");
                    DrawIndString(kGameStrList, kStrIncome);
                    DrawLiteral("  ");
                    ForeColor(whiteColor);
                    DrawCommaNumber(stellarWorth - escortWorth);
                } else {
                    DrawIndString(kGameStrList, kStrIncome);
                    DrawLiteral("  ");
                    ForeColor(whiteColor);
                    DrawCommaNumber(stellarWorth);
                }
                DrawLiteral(" ");
                DrawString(creditsString);
                RGBForeColor(&rgbLightGrey);
                DrawLiteral(" ");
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
#ifdef CEFIX /* F12.67 */
                DrawCenteredText((StringPtr)buf, box.left, box.right, box.top + CE_Scale(55));
#else
                DrawCenteredText((StringPtr)buf, box.left, box.right, box.top + 55);
#endif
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
#ifdef CEFIX /* F12.67 */
                DrawCenteredText((StringPtr)buf, box.left, box.right, box.top + CE_Scale(55));
#else
                DrawCenteredText((StringPtr)buf, box.left, box.right, box.top + 55);
#endif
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
#ifdef CEFIX /* F12.67 */
                DrawCenteredText((StringPtr)buf, box.left, box.right, box.top + CE_Scale(55));
#else
                DrawCenteredText((StringPtr)buf, box.left, box.right, box.top + 55);
#endif
            }
        }
    }

    DrawPlayerInfoButtons(selPlayerInfoMode, -1);
    SWSetPortToWindow(gSpriteWorld);
    SetDialogGWorld(infoDialog);
    ForeColor(blackColor);
    CopyLoadPortToDialog(infoDialog, GetWindowVisRgn(FrontWindow(infoDialog)),
                         DialogPortRect(infoDialog, &box2));
}

// FUNCTION: EVNOVA 0x0049c050
// MAC: _SetupPlayerInfoText i386 0x00053cb8 ppc 0x0005c3e4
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
#if NOVA_VER > 10000
            if (outfitQty[type] == 0) {
                if (outfitSystem[type].dispWeight > highest || count == 0)
                    highest = outfitSystem[type].dispWeight;
                count++;
            }
            outfitQty[type] += shipSystems[i];
#else
            if (outfitSystem[type].dispWeight > highest || count == 0)
                highest = outfitSystem[type].dispWeight;
            outfitQty[type] += shipSystems[i];
            count++;
#endif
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
// MAC: _FrameDefaultButton i386 0x00055200 ppc 0x0005d578
#if TARGET_OS_MAC || NOVA_VER > 10006
void FrameDefaultButton(DialogPtr dlg, short itemNo)
{
#if TARGET_OS_MAC
    short itemType;
    Handle item;
    Rect box;

    if (gSystemVersion < kMacOSXSystemVersion) {
        SetPort((GrafPtr)GetDialogPort(dlg));
        GetDialogItem(dlg, itemNo, &itemType, &item, &box);
        PenSize(3, 3);
        InsetRect(&box, -4, -4);
        FrameRoundRect(&box, 16, 16);
    }
#endif
}
#endif

/* the price at a port: lower where the port's technology is above the item's, rounded */
// FUNCTION: EVNOVA 0x0049d640
// MAC: _ApplyPriceAndTechnologyFlux i386 0x0004e6cd ppc 0x000572e4
int32_t ApplyPriceAndTechnologyFlux(int32_t cost, float multiplier, short itemTech, short portTech)
{
    int32_t price;

#if NOVA_VER > 10000
    if (cost <= 0)
        return 0;

#endif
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
// MAC: _HideTheMenuBar i386 0x000558b2 ppc 0x0005dae4
void HideTheMenuBar(void)
{
#if TARGET_OS_MAC
    if (!settings.windowed)
#if NOVA_VER > 10010
        SetSystemUIMode(kUIModeAllHidden, kUIOptionAutoShowMenuBar);
#else
        HideMenuBar();
#endif
#endif
}

// FUNCTION: EVNOVA 0x0049d7b0
// MAC: _ShowTheMenuBar i386 0x0005588b ppc 0x0005dac4
void ShowTheMenuBar(void)
{
#if TARGET_OS_MAC
    if (!settings.windowed)
#if NOVA_VER > 10010
        SetSystemUIMode(kUIModeNormal, 0);
#else
        ShowMenuBar();
#endif
#endif
}

#if !TARGET_OS_MAC
#define hintsLoop      2
#define loopTimeBase   1
#define VideoMediaType 0x76696465   /* 'vide' */
#endif

// FUNCTION: EVNOVA 0x0049d7c0
// MAC: _StartLoopingMovie i386 0x00060266 ppc 0x00067fb8
void StartLoopingMovie(const unsigned char *name, void *window, Rect *box)
{
#if !TARGET_OS_MAC
    short err;
    CGrafPtr port;
    void *timeBase;
    int32_t flags;
    char nameBuf[256];
    char pathBuf[256];
    FSSpec spec;
    short movieResId = 0;
    DialogPtr dialog = (DialogPtr)window;
#if NOVA_VER <= 10006
    Rect movieBox;
#endif
#elif NOVA_VER <= 10010
    short movieResId;
    short vRefNum;
    int32_t dirID;
    FSSpec spec;
#if NOVA_VER > 10001
    TimeBase timeBase = NULL;
#endif
    OSErr err;
#if NOVA_VER > 10001
    int32_t flags;
#endif
#else
    HFSUniStr255 uniName;
    FSRef ref;
    Handle dataRef;
    OSType dataRefType;
    TimeBase timeBase;
    int32_t flags;
    short movieResId = -1;
#endif

#if NOVA_VER > 10010
    introMusicMovie = NULL; /* already so: the intro's music is long over */
#endif
    if (settings.noMovies != 0)
        return;
    if (loopingMovie != NULL)
        EndLoopingMovie();

#if !TARGET_OS_MAC
#if NOVA_VER <= 10006
    movieBox.left = box->left;
    movieBox.right = box->right;
    movieBox.top = box->top;
    movieBox.bottom = box->bottom;
#else
    gMovieBox.left = box->left;
    gMovieBox.right = box->right;
    gMovieBox.top = box->top;
    gMovieBox.bottom = box->bottom;
#endif
    port = dialog->gwc.world;
#ifdef CEFIX /* F33.03 */
    QTNewGWorldFromPtr(&gMovieBoxGWorld, k16LE555PixelFormat, &gMovieBox, 0, 0, 0,
                       port->pix.image.ImagePtr + box->top * port->pix.image.RowBytes
                           + box->left * (CurrentGrafPort->pix.pixelSize / 8),
                       port->pix.image.RowBytes);
#elif NOVA_VER <= 10006
    QTNewGWorldFromPtr(&gMovieBoxGWorld, k16BE555PixelFormat, &movieBox, 0, 0, 0,
                       port->pix.image.ImagePtr, port->pix.image.RowBytes);
#else
    QTNewGWorldFromPtr(&gMovieBoxGWorld, k16BE555PixelFormat, &gMovieBox, 0, 0, 0,
                       port->pix.image.ImagePtr, port->pix.image.RowBytes);
#endif

    PStr2CStr(nameBuf, name);
    sprintf(pathBuf, "9:Nova Plug-ins:%s", nameBuf);
#ifdef CEFIX /* F07.01 */
    CE_ExpandPlugInsPath(pathBuf, pathBuf);
#else
    ExpandAPathToBufferNative(pathBuf, pathBuf);
#endif
    CStr2PStr(pathBuf, pathBuf);
    err = FSMakeFSSpec(0, 0, (StringPtr)pathBuf, &spec);
    if (err == noErr)
        err = OpenMovieFile(&spec, &loopingMovieResRefNum, fsRdPerm);
    if (err != noErr) {
        PStr2CStr(nameBuf, name);
        sprintf(pathBuf, "9:Nova Files:%s", nameBuf);
#ifdef CEFIX /* F07.02 */
        CE_ExpandFilesPath(pathBuf, pathBuf);
#else
        ExpandAPathToBufferNative(pathBuf, pathBuf);
#endif
        CStr2PStr(pathBuf, pathBuf);
        err = FSMakeFSSpec(0, 0, (StringPtr)pathBuf, &spec);
        if (err == noErr)
            err = OpenMovieFile(&spec, &loopingMovieResRefNum, fsRdPerm);
        if (err != noErr)
            return;
    }
    err = NewMovieFromFile(&loopingMovie, loopingMovieResRefNum, &movieResId, NULL, newMovieActive, NULL);
#elif NOVA_VER <= 10010
    err = GetPluginSubfolder(gARef, "\pNova Plug-Ins", &dirID, &vRefNum);
    if (err != noErr) {
        err = GetPluginSubfolder(gARef, "\pNova Files", &dirID, &vRefNum);
        if (err != noErr)
            return;
    }
    FSMakeFSSpec(vRefNum, dirID, name, &spec);
    err = OpenMovieFile(&spec, &loopingMovieResRefNum, fsRdPerm);
    if (err != noErr) {
        err = GetPluginSubfolder(gARef, "\pNova Files", &dirID, &vRefNum);
        if (err != noErr)
            return;
        FSMakeFSSpec(vRefNum, dirID, name, &spec);
        err = OpenMovieFile(&spec, &loopingMovieResRefNum, fsRdPerm);
        if (err != noErr)
            return;
    }
    movieResId = 0;
    /* BUG: the result is not kept, so the test below reads the open's */
    NewMovieFromFile(&loopingMovie, loopingMovieResRefNum, &movieResId, NULL, newMovieActive, NULL);
#endif
#if NOVA_VER <= 10010
    CloseMovieFile(loopingMovieResRefNum);
    if (err != noErr) {
        loopingMovie = NULL;
        return;
    }
#else
    HFSNameGetUnicodeName(name, kTextEncodingUnknown, &uniName);
    if ((FSMakeFSRefUnicode(&pluginsFolder, uniName.length, uniName.unicode,
                            kTextEncodingUnknown, &ref) == noErr
         || FSMakeFSRefUnicode(&novaFilesFolder, uniName.length, uniName.unicode,
                               kTextEncodingUnknown, &ref) == noErr)
        && QTNewDataReferenceFromFSRef(&ref, 0, &dataRef, &dataRefType) == noErr
        && NewMovieFromDataRef(&loopingMovie, newMovieActive, &movieResId, dataRef, dataRefType) == noErr) {
#endif

#if !TARGET_OS_MAC
    SetMovieGWorld(loopingMovie, gMovieBoxGWorld, 0);
#elif NOVA_VER > 10002 && TARGET_API_MAC_CARBON
    SetMovieGWorld(loopingMovie, GetCWindowGrafPort(window), 0);
#else
    SetMovieGWorld(loopingMovie, window, 0);
#endif
#if TARGET_OS_MAC
    SetMovieBox(loopingMovie, box);
#elif NOVA_VER <= 10006
    SetMovieBox(loopingMovie, &movieBox);
#else
    SetMovieBox(loopingMovie, &gMovieBox);
#endif
#if NOVA_VER > 10001
    SetMoviePlayHints(loopingMovie, hintsLoop, hintsLoop);
    timeBase = GetMovieTimeBase(loopingMovie);
    flags = GetTimeBaseFlags(timeBase);
    flags |= loopTimeBase;
    SetTimeBaseFlags(timeBase, flags);
#endif
    GoToBeginningOfMovie(loopingMovie);
    SetMovieRate(loopingMovie, 0x10000);
    StartMovie(loopingMovie);
#if NOVA_VER > 10010
    } else
        loopingMovie = NULL;
#endif
}

/* to be called often while such a movie runs */
// FUNCTION: EVNOVA 0x0049da80
// MAC: _LoopingMovieIdle i386 0x000558d9 ppc 0x0005db04
void LoopingMovieIdle(void)
{
#if NOVA_VER > 10010
    EventRecord ev;

#endif
    if (loopingMovie != NULL) {
#if NOVA_VER <= 10001
        if (IsMovieDone(loopingMovie)) {
            GoToBeginningOfMovie(loopingMovie);
            StartMovie(loopingMovie);
        }
#endif
#ifdef CEFIX /* F33.04 */
        /* the dialog loop asks for a redraw every 15 ticks to blink a text cursor, and there is none */
        shipyardDialog->needsUpdate = 0;
#endif
        MoviesTask(loopingMovie, 0);
#if TARGET_OS_MAC
#if NOVA_VER > 10010
        WaitNextEvent(0, &ev, gameLoaded && inBackground ? kBackgroundSleep : 0, NULL);
#endif
#else
        UpdateDialogWindow(0);
        ScreenEndScene();
#endif
    }
}

// FUNCTION: EVNOVA 0x0049dab0
// MAC: _EndLoopingMovie i386 0x00055934 ppc 0x0005db80
void EndLoopingMovie(void)
{
    if (loopingMovie != NULL) {
        DisposeMovie(loopingMovie);
        loopingMovie = NULL;
#if !TARGET_OS_MAC
        QTDisposeGWorld(gMovieBoxGWorld);
        gMovieBoxGWorld = NULL;
#endif
    }
}

#if !TARGET_OS_MAC
// FUNCTION: EVNOVA 0x0049daf0
OSErr IntroMovieIdleProc(void *track, int32_t refCon)
{
    ScreenEndScene();
    return 0;
}
#endif

// FUNCTION: EVNOVA 0x0049db00
// MAC: _PlayQTMovie i386 0x00055957 ppc 0x0005dbc4
void PlayQTMovie(unsigned char *name, unsigned char doubled, unsigned char fade)
{
#if !TARGET_OS_MAC
    char nameBuf[256];
#endif
    short dw;
    short dh;
    short w;
    short h;
#if NOVA_VER <= 10010
    FSSpec spec;
    Rect box;
    Rect r;
    Rect scaled;
    Movie movie;
    short fileRef;
    short movieResId;
#if TARGET_OS_MAC
    short vRefNum;
    int32_t dirID;
    short savedPaintWhite;
    WindowRef win;
#else
    Rect screen;
#if NOVA_VER <= 10006
    Rect centered;
#endif
    char pathBuf[2048];
    void *track;
    CGrafPtr port;
#endif
#else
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
#endif
    float ratio;
#if TARGET_OS_MAC
    uint32_t last;
    EventRecord ev;
#endif
    OSErr err;

    if (settings.noMovies != 0)
        return;
#if !TARGET_OS_MAC
    PStr2CStr(nameBuf, name);
    sprintf(pathBuf, "9:Nova Plug-ins:%s", nameBuf);
#ifdef CEFIX /* F07.03 */
    CE_ExpandPlugInsPath(pathBuf, pathBuf);
#else
    ExpandAPathToBufferNative(pathBuf, pathBuf);
#endif
    CStr2PStr(pathBuf, pathBuf);
    err = FSMakeFSSpec(0, 0, (StringPtr)pathBuf, &spec);
    if (err == noErr)
        err = OpenMovieFile(&spec, &fileRef, fsRdPerm);
    if (err != noErr) {
        PStr2CStr(nameBuf, name);
        sprintf(pathBuf, "9:Nova Files:%s", nameBuf);
#ifdef CEFIX /* F07.04 */
        CE_ExpandFilesPath(pathBuf, pathBuf);
#else
        ExpandAPathToBufferNative(pathBuf, pathBuf);
#endif
        CStr2PStr(pathBuf, pathBuf);
        err = FSMakeFSSpec(0, 0, (StringPtr)pathBuf, &spec);
        if (err == noErr)
            err = OpenMovieFile(&spec, &fileRef, fsRdPerm);
        if (err != noErr)
            return;
    }
#elif NOVA_VER <= 10010
    err = GetPluginSubfolder(gARef, "\pNova Plug-Ins", &dirID, &vRefNum);
    if (err != noErr)
        return;
    FSMakeFSSpec(vRefNum, dirID, name, &spec);
    err = OpenMovieFile(&spec, &fileRef, fsRdPerm);
    if (err != noErr) {
        err = GetPluginSubfolder(gARef, "\pNova Files", &dirID, &vRefNum);
        if (err != noErr)
            return;
        FSMakeFSSpec(vRefNum, dirID, name, &spec);
        err = OpenMovieFile(&spec, &fileRef, fsRdPerm);
        if (err != noErr)
            return;
    }
#endif
#if NOVA_VER <= 10010
    /* BUG: the result is not kept, so the test below reads the open's */
    movieResId = 0;
    NewMovieFromFile(&movie, fileRef, &movieResId, NULL, newMovieActive, NULL);
    CloseMovieFile(fileRef);
    if (err != noErr)
        return;
#else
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
#endif

    if (fade != 0) {
        FadeScreenOut();
        HideTheCursor();
    }
#if TARGET_OS_MAC
    GetMovieBox(movie, &box);
    OffsetRect(&box, -box.left, -box.top);
#elif NOVA_VER <= 10006
    GetMovieBox(movie, &box);
    box.right -= box.left;
    box.left = 0;
    box.bottom -= box.top;
    box.top = 0;
#else
    GetMovieBox(movie, &gMovieBox);
    box.left = gMovieBox.left;
    box.top = gMovieBox.top;
    box.right = gMovieBox.right;
    box.bottom = gMovieBox.bottom;
    OffsetRect(&box, -box.left, -box.top);
#endif
    if (doubled != 0) {
        scaled.left = 0;
        scaled.top = 0;
        scaled.right = (box.right - box.left) * 2;
        scaled.bottom = (box.bottom - box.top) * 2;
        scaled.right++;
        scaled.bottom++;
#if !TARGET_OS_MAC && NOVA_VER <= 10006
        scaled.right -= scaled.left;
        scaled.left = 0;
        scaled.bottom -= scaled.top;
        scaled.top = 0;
#else
        OffsetRect(&scaled, -scaled.left, -scaled.top);
#endif
        box = scaled;
    }
#if !TARGET_OS_MAC && NOVA_VER > 10006
    gMovieBox.left = box.left;
    gMovieBox.top = box.top;
    gMovieBox.right = box.right;
    gMovieBox.bottom = box.bottom;
    SetMovieBox(movie, &gMovieBox);
#else
    SetMovieBox(movie, &box);
#endif

    if (fade != 0)
#if !TARGET_OS_MAC && NOVA_VER <= 10006
        r = GetCWindowGrafPort(gWind)->pix.bounds;
#else
        r = *GetCWindowPortRect((WindowRef)gWind);
#endif
    else
        r = box;
#if TARGET_OS_MAC
    win = NewCWindow(NULL, &r, "\p", false, plainDBox, NULL, true, -1);
    CenterWindow(win, gWind);
    ShowWindowNoFlash(win);
    SetPort((GrafPtr)GetWindowPort(win));
    ForeColor(blackColor);
    PaintRect(GetWindowPortRect(win));
#if NOVA_VER > 10010
    QDFlushPortBuffer(GetWindowPort(win), NULL);
#endif
#if !TARGET_API_MAC_CARBON
    savedPaintWhite = LMGetPaintWhite();
    LMSetPaintWhite(0);
#endif
    SelectWindow(win);
    BringToFront(win);
    ForeColor(blackColor);
    PaintRect(GetWindowPortRect(win));
#if NOVA_VER > 10010
    QDFlushPortBuffer(GetWindowPort(win), NULL);
#endif
#if !TARGET_API_MAC_CARBON || NOVA_VER <= 10002
    SetMovieGWorld(movie, GetWindowPort(win), 0);
#else
    SetMovieGWorld(movie, GetCWindowGrafPort(win), 0);
#endif
    w = GetWindowPortRect(win)->right - GetWindowPortRect(win)->left;
    h = GetWindowPortRect(win)->bottom - GetWindowPortRect(win)->top;
#else
#if NOVA_VER > 10006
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
#endif
    w = ScreenWidth;
    h = ScreenHeight;
#endif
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
#if TARGET_OS_MAC
    CenterRect(&box, GetWindowPortRect(win));
    SetMovieBox(movie, &box);
#elif NOVA_VER <= 10006
    centered.left = box.left;
    centered.right = box.right;
    centered.top = box.top;
    centered.bottom = box.bottom;
    screen.top = 0;
    screen.left = 0;
    screen.bottom = ScreenHeight;
    screen.right = ScreenWidth;
    CenterRect(&centered, &screen);
    box.left = centered.left;
    box.right = centered.right;
    box.top = centered.top;
    box.bottom = centered.bottom;
    SetMovieBox(movie, &box);
    port = GetCWindowGrafPort(gWind);
    QTNewGWorldFromPtr(&gMovieBoxGWorld, k16LE555PixelFormat, &box, 0, 0, 0,
                       port->pix.image.ImagePtr + box.top * port->pix.image.RowBytes
                           + (port->pix.pixelSize >> 3) * box.left,
                       port->pix.image.RowBytes);
    SetMovieGWorld(movie, gMovieBoxGWorld, 0);
    track = GetMovieIndTrackType(movie, 1, VideoMediaType, 1);
    SetTrackGWorld(track, gMovieBoxGWorld, 0, IntroMovieIdleProc, 0);
#else
    InsetRect(&box, -1, -1);
    FrameRect(&box);
#endif

    GoToBeginningOfMovie(movie);
    LoadMovieIntoRam(movie, 0, GetMovieDuration(movie), 0);
    if (fade != 0)
        FadeScreenIn();
#if TARGET_OS_MAC
    last = 0;
#endif
    StartMovie(movie);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    InsetRect(&centered, -1, -1);
    FrameRect(&centered);
#endif
    while (!IsMovieDone(movie)) {
#if TARGET_OS_MAC
        if (TickCount() > last + 6) {
            last = TickCount();
            MoviesTask(movie, 0);
#if NOVA_VER <= 10010
            BusyIdle();
#else
            WaitNextEvent(0, &ev, (gameLoaded != 0 && inBackground != 0) ? kBackgroundSleep : 0, NULL);
#endif
        }
        if (Button() || KeyCheck(SC_SPACE) || KeyCheck(SC_RETURN) || KeyCheck(SC_KEYPADENTER)) {
            FlushEvents(kClickAndKeyEvents, 0);
            break;
        }
#else
        MoviesTask(movie, 0);
        KeyboardKbhit();
        if (MouseReadButtons() || KeyboardIsPressed(SC_SPACE) || KeyboardIsPressed(SC_RETURN)
            || KeyboardIsPressed(SC_KEYPADENTER)) {
            FlushEvents(kClickAndKeyEvents, 0);
            break;
        }
        LastTick = ReadTick();
        WaitTicks(2);
#endif
    }
    StopMovie(movie);
    if (fade != 0) {
        FadeScreenOut();
        ShowTheCursor();
    }
#if TARGET_OS_MAC
    HideWindow(win);
    DisposeWindow(win);
#if !TARGET_API_MAC_CARBON
    LMSetPaintWhite(savedPaintWhite);
#elif NOVA_VER > 10010
    if (fade != 0)
        FadeScreenIn();
#endif
#endif
    DisposeMovie(movie);
#if !TARGET_OS_MAC
    QTDisposeGWorld(gMovieBoxGWorld);
    gMovieBoxGWorld = NULL;
#endif
    SWSetPortToWindow(gSpriteWorld);
    ForeColor(blackColor);
#if !TARGET_OS_MAC
    RedrawDialogs(1);
#endif
}

/* the movie that a description names, if any */
// FUNCTION: EVNOVA 0x0049e3c0
// MAC: _PlayQTMovieFromDesc i386 0x00055f11 ppc 0x0005e194
void PlayQTMovieFromDesc(short id)
{
    strcpy(descTextPtr, (char *)"");
    LoadDescription(descTextPtr, id);
    if (descMovieName[0] != 0)
        PlayQTMovie(descMovieName, descFlags & kDescMovieDoubled, descFlags & kDescMovieFade);
}

#if TARGET_OS_MAC
#define kSoundDoneMsg 1

pascal OSErr DummyAEVTHandler(const AppleEvent *ev, AppleEvent *reply, int32_t refCon);
pascal OSErr PrefAEVTHandler(const AppleEvent *ev, AppleEvent *reply, int32_t refCon);
pascal OSErr QuitAEVTHandler(const AppleEvent *ev, AppleEvent *reply, int32_t refCon);

/* unused */
// MAC: _PlanetSoundCallback i386 0x00055f5d ppc 0x0005e210
void PlanetSoundCallback(int32_t message)
{
    if (message == kSoundDoneMsg && dockedPort != NULL && (dockedPort->flags2 & kSpobLoopSound))
        PlaySound(planetSnd, 10, gSoundVolume, gSoundVolume);
}

// MAC: _InitAEVTHandlers i386 0x00055fa3 ppc 0x0005e25c
void InitAEVTHandlers(void)
{
    OSErr err;
    int32_t response;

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
#if !TARGET_API_MAC_CARBON
        PREFHandlerUPP = NULL;
#else
        Gestalt(gestaltMenuMgrAttr, &response);
        if (response & gestaltMenuMgrAquaLayoutMask) {
            PREFHandlerUPP = NewAEEventHandlerUPP((AEEventHandlerProcPtr)PrefAEVTHandler);
            AEInstallEventHandler(kCoreEventClass, kAEShowPreferences, PREFHandlerUPP, 0, false);
        } else {
            PREFHandlerUPP = NULL;
        }
#endif
    }
}

/* unused */
// MAC: _GotRequiredAEVTParams i386 0x0005611d ppc 0x0005e3f4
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

// MAC: _DummyAEVTHandler i386 0x00056174 ppc 0x0005e454
pascal OSErr DummyAEVTHandler(const AppleEvent *ev, AppleEvent *reply, int32_t refCon)
{
    return noErr;
}

// MAC: _PrefAEVTHandler i386 0x0005617b ppc 0x0005e45c
pascal OSErr PrefAEVTHandler(const AppleEvent *ev, AppleEvent *reply, int32_t refCon)
{
    DoPrefsDialog();
    AdjustSoundVolume();
    if (!gPause)
        RefreshSAT();
    return noErr;
}

// MAC: _QuitAEVTHandler i386 0x0005619e ppc 0x0005e49c
pascal OSErr QuitAEVTHandler(const AppleEvent *ev, AppleEvent *reply, int32_t refCon)
{
#if NOVA_VER > 10000 && TARGET_API_MAC_CARBON
    Str255 text;

    crashlog("got quit Apple event");
    if (gPause) {
        gQuit = 1;
    } else {
#if NOVA_VER > 10001
        SetRetainedWindow(gWind, false);
#if NOVA_VER > 10008
        if (gameLoaded && gameInProgress && !gPause)
#endif
            RefreshSAT();
#endif
        GetIndString(text, kRuntimeErrorStrList, kQuitQuestion);
        if (EVYesNoDialog(text)) {
            gQuit = 1;
        } else {
            InvalWindowRect(gWind, GetWindowPortRect(gWind));
#if NOVA_VER > 10001
            SetRetainedWindow(gWind, true);
            RefreshSAT();
#endif
        }
    }
#else
    crashlog("got quit Apple event");
    gQuit = 1;
#endif
    return noErr;
}
#endif

#if !TARGET_OS_MAC
/* empty on Windows */
// FUNCTION: EVNOVA 0x0049e420
void InitAEVTHandlers(void)
{
}
#endif

#define kEscortMenuTextInset 7
#define kEscortMenuTextBase  40 /* of the first line */

// FUNCTION: EVNOVA 0x0049e430
// MAC: _DrawEscortMenuInFrame i386 0x00056268 ppc 0x0005e590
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
#ifdef CEFIX /* F12.68 */
    CE_SetPen((box.left + box.right) / 2 - StringWidth(str) / 2, CE_Scale(box.top + 15));
#else
    MoveTo((box.left + box.right) / 2 - StringWidth(str) / 2, box.top + 15);
#endif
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
#ifdef CEFIX /* F12.71 */
            bar.top = CE_Scale(bar.top);
            bar.bottom = CE_Scale(bar.bottom);
            PaintRect(&bar);
#else
            PaintRect(&bar);
#endif
        }

        if (i == -1)
            ForeColor(whiteColor);
        else if (present[i] != 0)
            ForeColor(whiteColor);
        else
            RGBForeColor(&rgbDarkGrey);

#ifdef CEFIX /* F12.69 */
        CE_SetPen(box.left + kEscortMenuTextInset,
                  CE_Scale(box.top + kEscortMenuTextBase + (i + 1) * kEscortMenuStepHigh));
#else
        MoveTo(box.left + kEscortMenuTextInset, box.top + kEscortMenuTextBase + (i + 1) * kEscortMenuStepHigh);
#endif
        NumToString(i + 2, str);
        DrawString(str);
        DrawLiteral(") ");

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
#ifdef CEFIX /* F12.70 */
            CE_SetPen(box.right - StringWidth(str) - kEscortMenuTextInset,
                      CE_Scale(box.top + kEscortMenuTextBase + (i + 1) * kEscortMenuStepHigh));
#else
            MoveTo(box.right - StringWidth(str) - kEscortMenuTextInset,
                   box.top + kEscortMenuTextBase + (i + 1) * kEscortMenuStepHigh);
#endif
            DrawString(str);
        }
    }

    ForeColor(blackColor);
    SWSetPortToWindow(gSpriteWorld);
}

#define kEscortMenuFadeFrames 32

// FUNCTION: EVNOVA 0x0049e8d0
// MAC: _ShowEscortMenu i386 0x0005664a ppc 0x0005e980
void ShowEscortMenu(void)
{
    escortMenuOnscreen = kEscortMenuFadeFrames;
    DrawEscortMenuInFrame();
}

#if TARGET_OS_MAC
/* how far the user may move the game's window */
// MAC: _GetWindowDragBounds i386 0x0005665d ppc 0x0005e994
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
        portRect = *GetCWindowPortRect((WindowRef)gWind);
        OffsetRect(&portRect, -portRect.left, -portRect.top);
        OffsetRect(&portRect, origin.h, origin.v);
        bounds->left = where.h - portRect.left;
        bounds->right -= portRect.right - where.h;
        bounds->top = GetMBarHeight() + where.v - portRect.top;
        bounds->bottom -= portRect.bottom - where.v;
    }
}

// MAC: _ForceWindowOnscreen i386 0x0005677b ppc 0x0005eae4
void ForceWindowOnscreen(void)
{
    Rect bounds;
    Point newPt;
    Rect screen;
    Point pt;

    if (useLegacyRenderingPipeline) {
#if !TARGET_API_MAC_CARBON
        bounds = *GetCWindowPortRect((WindowRef)gWind);
        OffsetRect(&bounds, -bounds.left, -bounds.top);
        pt.v = 0;
        pt.h = 0;
        SetPort((GrafPtr)gWind);
        LocalToGlobal(&pt);
        OffsetRect(&bounds, pt.h, pt.v);
#else
        GetWindowBounds(gWind, kWindowContentRgn, &bounds);
        pt.h = bounds.left;
        pt.v = bounds.top;
#endif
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
            MoveWindow((WindowRef)gWind, newPt.h, newPt.v, false);
    }
}
#endif

#define kQtyDlogID 1003

#define kQtyOKItem     1
#define kQtyPromptItem 2
#define kQtyTextItem   3
#define kQtyCancelItem 4

// FUNCTION: EVNOVA 0x0049e8e0
// MAC: _DoQuantityDialog i386 0x00056d5b ppc 0x0005f1e4
int32_t DoQuantityDialog(int32_t maxCount, short mode)
{
    int32_t value;
    short itemHit;
    Handle item;
    short itemType;
    Str255 text;
    Str255 digits;
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    char buf[256];
#endif
    Rect box;
    Boolean done;
    Boolean allDigits;
    short i;
    short destIdx;
    int32_t result;

#if TARGET_OS_MAC || NOVA_VER > 10006
    qtyDialog = NULL;
#endif
    qtyDialog = GetNewDialog(kQtyDlogID, NULL, NULL);
    if (qtyDialog == NULL)
        return 0;

    CenterWindow(FrontWindow(qtyDialog), gWind);
    ShowMacWindow(FrontWindow(qtyDialog));
    SelectWindow(FrontWindow(qtyDialog));
    SetDialogGWorld(qtyDialog);
    FrameDefaultButton(qtyDialog, kQtyOKItem);
    SelectDialogItemText(qtyDialog, kQtyTextItem, 0, 0x7fff);

    GetDialogItemHandle(qtyDialog, kQtyOKItem, &itemType, &item, &box);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    if (mode == kQtySell) {
        PStr2CStr(buf, buttonLabel[kSellButtonLabel]);
        SetControlTitle((ControlRef)item, (unsigned char *)buf);
    } else if (mode == kQtyBet) {
        PStr2CStr(buf, buttonLabel[kBetButtonLabel]);
        SetControlTitle((ControlRef)item, (unsigned char *)buf);
    } else {
        PStr2CStr(buf, buttonLabel[kBuyButtonLabel]);
        SetControlTitle((ControlRef)item, (unsigned char *)buf);
    }
#else
    if (mode == kQtySell)
        SetControlTitle((ControlRef)item, buttonLabel[kSellButtonLabel]);
    else if (mode == kQtyBet)
        SetControlTitle((ControlRef)item, buttonLabel[kBetButtonLabel]);
    else
        SetControlTitle((ControlRef)item, buttonLabel[kBuyButtonLabel]);
#endif
    if (mode == kQtyBet)
        GetIndString(text, kGameStrList, kStrAmountToBet);
    else
        GetIndString(text, kGameStrList, kStrEnterQuantity);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    PStr2CStr(buf, text);
#endif

    GetDialogItemHandle(qtyDialog, kQtyPromptItem, &itemType, &item, &box);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    SetControlText((ControlPtr)item, buf);
#else
    SetDialogItemText(item, text);
#endif

    GetDialogItemHandle(qtyDialog, kQtyTextItem, &itemType, &item, &box);
    NumToString(maxCount, text);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    PStr2CStr(buf, text);
    SetControlText((ControlPtr)item, buf);
#else
    SetDialogItemText(item, text);
#endif

    done = 0;
    result = 0;
    do {
        ModalDialog(0, &itemHit);
        if (itemHit == kQtyCancelItem) {
            done = 1;
        } else if (itemHit == kQtyOKItem) {
            GetDialogItemHandle(qtyDialog, kQtyTextItem, &itemType, &item, &box);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
            GetControlText((ControlPtr)item, buf);
            CStr2PStr((char *)text, buf);
#else
            GetDialogItemText(item, text);
#endif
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
#if !TARGET_OS_MAC && NOVA_VER <= 10006
                        PStr2CStr(buf, text);
                        SetControlText((ControlPtr)item, buf);
#else
                        SetDialogItemText(item, text);
#endif
                        SelectDialogItemText(qtyDialog, kQtyTextItem, 0, 0x7fff);
                    }
                } else {
#if !TARGET_OS_MAC && NOVA_VER <= 10006
                    PStr2CStr(buf, digits);
                    SysBeep(0);
                    SetControlText((ControlPtr)item, buf);
#else
                    SysBeep(0);
                    SetDialogItemText(item, digits);
#endif
                    SelectDialogItemText(qtyDialog, kQtyTextItem, 0, 0x7fff);
                }
            } else {
                SysBeep(0);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
                SetControlText((ControlPtr)item, "");
#else
                SetDialogItemText(item, (const unsigned char *)"\p");
#endif
#if !TARGET_OS_MAC && NOVA_VER > 10006
                SelectDialogItemText(qtyDialog, kQtyTextItem, 0, 0x7fff);
#endif
            }
        }
    } while (!done);

    DisposeDialogNoFlash(qtyDialog);
    qtyDialog = NULL;
    return result;
}

#define kMenuIconStripWide (kPictCacheSlots * kMenuIconSize)

// FUNCTION: EVNOVA 0x0049ed00
// MAC: _SetupDialogs i386 0x0005715d ppc 0x0005f500
void SetupDialogs(void)
{
    Rect r;
    short i;

    alertDialog = NULL;
#if TARGET_OS_MAC || NOVA_VER > 10006
    depthDialog = NULL;
    loadingDialog = NULL;
#endif
    tradeDialog = NULL;
    portDialog = NULL;
    outfitDialog = NULL;
#if TARGET_OS_MAC || NOVA_VER > 10006
    outfitDescDialog = NULL;
#endif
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
#if TARGET_OS_MAC || NOVA_VER > 10006
    nagCount = 0;
#endif
#ifdef CEFIX /* F12.72 */
    SetRect(&r, 0, 0, ceGridThumbSize * kPictCacheSlots, ceGridThumbSize);
#else
    SetRect(&r, 0, 0, kMenuIconStripWide, kMenuIconSize);
#endif
    CreateGWorldContainer(&iconsPort, kOffscreenDevice, 0, &r);
}

// FUNCTION: EVNOVA 0x0049eec0
// MAC: _DisposeDialogs i386 0x000572b0 ppc 0x0005f668
void DisposeDialogs(void)
{
#if TARGET_OS_MAC || NOVA_VER > 10006
    if (iconsPort.world != NULL)
#endif
        DisposeGWorldContainer(&iconsPort);
}

#ifdef __cplusplus
/* stands for the empty initialiser the C++ compiler makes for this file */
// FUNCTION: EVNOVA 0x0049eee0
void CrtInitHook5(void)
{
}
#endif

EXTERN_C_END
