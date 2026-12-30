/* the buttons of every dialog: drawn, and followed by the mouse */
#include "dialogs.h"
#include "game.h"
#include "player.h"
#include "stellar.h"
#include "ships.h"
#include "ai.h"
#include "missions.h"

#define kGridPageCells  20  /* items on one page */
#define kGridScrollStep 4   /* items in a row */

/* button slots: the index into a dialog's Rects */
#define kMapDoneButton       0
#define kMapZoomOutButton    1
#define kMapZoomInButton     2
#define kMapClearRouteButton 3
#define kMapBordersButton    4
#define kMapSearchButton     5
#define kShipyardDoneButton  0
#define kShipyardBuyButton   1
#define kShipyardInfoButton  2
#define kShipyardUpButton    3
#define kShipyardDownButton  4
#define kOutfitDoneButton    0
#define kOutfitBuyButton     1
#define kOutfitSellButton    2
#define kOutfitUpButton      3
#define kOutfitDownButton    4

// i386 0x0002aafa ppc 0x0002f048
short TrackMapButtons(Point where)
{
    short drawnButton;
    short downButton;
    short overButton;
    Rect box[kMapButtons];
    short itemType;
    Handle item;
    Point mouse;

    ForeColor(blackColor);
    GetDialogItem(mapDialog, kItemAccept, &itemType, &item, &box[kMapDoneButton]);
    GetDialogItem(mapDialog, kMapZoomOutItem, &itemType, &item, &box[kMapZoomOutButton]);
    GetDialogItem(mapDialog, kMapZoomInItem, &itemType, &item, &box[kMapZoomInButton]);
    GetDialogItem(mapDialog, kMapClearRouteItem, &itemType, &item, &box[kMapClearRouteButton]);
    GetDialogItem(mapDialog, kMapBordersItem, &itemType, &item, &box[kMapBordersButton]);
    GetDialogItem(mapDialog, kMapSearchItem, &itemType, &item, &box[kMapSearchButton]);
    drawnButton = -1;
    if (PtInRect(where, &box[kMapDoneButton]) != 0)
        drawnButton = kMapDoneButton;
    if (PtInRect(where, &box[kMapZoomOutButton]) != 0 && canZoomOut != 0)
        drawnButton = kMapZoomOutButton;
    if (PtInRect(where, &box[kMapZoomInButton]) != 0 && canZoomIn != 0)
        drawnButton = kMapZoomInButton;
    if (PtInRect(where, &box[kMapClearRouteButton]) != 0 && showClearRouteButton != 0)
        drawnButton = kMapClearRouteButton;
    if (PtInRect(where, &box[kMapBordersButton]) != 0)
        drawnButton = kMapBordersButton;
    if (PtInRect(where, &box[kMapSearchButton]) != 0)
        drawnButton = kMapSearchButton;
    downButton = drawnButton;
    if (drawnButton != -1) {
        DrawMapButtons(drawnButton);
        while (StillDown()) {
            BusyIdle();
            GetMouse(&mouse);
            overButton = -1;
            if (PtInRect(mouse, &box[kMapDoneButton]) != 0)
                overButton = kMapDoneButton;
            if (PtInRect(mouse, &box[kMapZoomOutButton]) != 0 && canZoomOut != 0)
                overButton = kMapZoomOutButton;
            if (PtInRect(mouse, &box[kMapZoomInButton]) != 0 && canZoomIn != 0)
                overButton = kMapZoomInButton;
            if (PtInRect(mouse, &box[kMapClearRouteButton]) != 0 && showClearRouteButton != 0)
                overButton = kMapClearRouteButton;
            if (PtInRect(mouse, &box[kMapBordersButton]) != 0)
                overButton = kMapBordersButton;
            if (PtInRect(mouse, &box[kMapSearchButton]) != 0)
                overButton = kMapSearchButton;
            if (overButton != drawnButton && overButton != downButton)
                overButton = -1;
            if (overButton != drawnButton) {
                DrawMapButtons(overButton);
            }
            drawnButton = overButton;
        }
    }
    return drawnButton;
}

// i386 0x0002a86e ppc 0x0002ee28
void DrawMapButtons(short hilited)
{
    short i;
    Rect box[kMapButtons];
    short itemType;
    Handle item;
    Boolean enabled[kMapButtons];

    ForeColor(blackColor);
    GetDialogItem(mapDialog, kItemAccept, &itemType, &item, &box[kMapDoneButton]);
    GetDialogItem(mapDialog, kMapZoomOutItem, &itemType, &item, &box[kMapZoomOutButton]);
    GetDialogItem(mapDialog, kMapZoomInItem, &itemType, &item, &box[kMapZoomInButton]);
    GetDialogItem(mapDialog, kMapClearRouteItem, &itemType, &item, &box[kMapClearRouteButton]);
    GetDialogItem(mapDialog, kMapBordersItem, &itemType, &item, &box[kMapBordersButton]);
    GetDialogItem(mapDialog, kMapSearchItem, &itemType, &item, &box[kMapSearchButton]);
    enabled[kMapDoneButton] = 1;
    enabled[kMapZoomOutButton] = canZoomOut;
    enabled[kMapZoomInButton] = canZoomIn;
    enabled[kMapClearRouteButton] = showClearRouteButton;
    enabled[kMapBordersButton] = 1;
    enabled[kMapSearchButton] = 1;
    mapButtonTable[kMapDoneButton] = kDoneButtonLabel;
    mapButtonTable[kMapZoomOutButton] = kMinusButtonLabel;
    mapButtonTable[kMapZoomInButton] = kPlusButtonLabel;
    mapButtonTable[kMapClearRouteButton] = kClearRouteButtonLabel;
    if (settings.showMapBorders != 0)
        mapButtonTable[kMapBordersButton] = kHideBordersButtonLabel;
    else
        mapButtonTable[kMapBordersButton] = kShowBordersButtonLabel;
    mapButtonTable[kMapSearchButton] = kFindButtonLabel;
    for (i = 0; i < kMapButtons; i++) {
        if (enabled[i] != 0) {
            if (i == hilited)
                DrawButton(GetDialogPort(mapDialog), &box[i],
                           buttonLabel[mapButtonTable[i]], 0, 1, 0);
            else
                DrawButton(GetDialogPort(mapDialog), &box[i],
                           buttonLabel[mapButtonTable[i]], 0, 0, 0);
        } else
            DrawButton(GetDialogPort(mapDialog), &box[i],
                       buttonLabel[mapButtonTable[i]], kButtonDim, 0, 0);
    }
}

// i386 0x0002a54e ppc 0x0002eb08
short TrackShipyardButtons(Point where)
{
    short drawnButton;
    short downButton;
    short overButton;
    short i;
    short count;
    Rect box[kShipyardButtons];
    short itemType;
    Handle item;
    Point mouse;

    ForeColor(blackColor);
    GetDialogItem(shipyardDialog, kShipyardDoneItem, &itemType, &item, &box[kShipyardDoneButton]);
    GetDialogItem(shipyardDialog, kShipyardBuyItem, &itemType, &item, &box[kShipyardBuyButton]);
    GetDialogItem(shipyardDialog, kShipyardShipInfoItem, &itemType, &item, &box[kShipyardInfoButton]);
    GetDialogItem(shipyardDialog, kShipyardScrollUpItem, &itemType, &item, &box[kShipyardUpButton]);
    GetDialogItem(shipyardDialog, kShipyardScrollDownItem, &itemType, &item, &box[kShipyardDownButton]);
    drawnButton = -1;
    if (PtInRect(where, &box[kShipyardBuyButton]) != 0 && canBuy != 0)
        drawnButton = kShipyardBuyButton;
    if (PtInRect(where, &box[kShipyardDoneButton]) != 0)
        drawnButton = kShipyardDoneButton;
    if (PtInRect(where, &box[kShipyardInfoButton]) != 0 && selShipyardItem != -1)
        drawnButton = kShipyardInfoButton;
    if (PtInRect(where, &box[kShipyardUpButton]) != 0
            && shipyardScroll >= kGridScrollStep)
        drawnButton = kShipyardUpButton;
    if (PtInRect(where, &box[kShipyardDownButton]) != 0) {
        count = 0;
        for (i = 0; i < kMaxShipTypes; i++)
            if (dockedPortShipTypes[i] != -1)
                count++;
        if (shipyardScroll < count - kGridPageCells)
            drawnButton = kShipyardDownButton;
    }
    downButton = drawnButton;
    if (drawnButton != -1) {
        DrawShipyardButtons(drawnButton);
        while (StillDown()) {
            BusyIdle();
            GetMouse(&mouse);
            overButton = -1;
            if (PtInRect(mouse, &box[kShipyardBuyButton]) != 0 && canBuy != 0)
                overButton = kShipyardBuyButton;
            if (PtInRect(mouse, &box[kShipyardDoneButton]) != 0)
                overButton = kShipyardDoneButton;
            if (PtInRect(mouse, &box[kShipyardInfoButton]) != 0 && selShipyardItem != -1)
                overButton = kShipyardInfoButton;
            if (PtInRect(mouse, &box[kShipyardUpButton]) != 0
                    && shipyardScroll >= kGridScrollStep)
                overButton = kShipyardUpButton;
            if (PtInRect(mouse, &box[kShipyardDownButton]) != 0) {
                count = 0;
                for (i = 0; i < kMaxShipTypes; i++)
                    if (dockedPortShipTypes[i] != -1)
                        count++;
                if (shipyardScroll < count - kGridPageCells)
                    overButton = kShipyardDownButton;
            }
            if (overButton != drawnButton && overButton != downButton)
                overButton = -1;
            if (overButton != drawnButton) {
                DrawShipyardButtons(overButton);
            }
            drawnButton = overButton;
        }
    }
    return drawnButton;
}

// i386 0x0002a2e2 ppc 0x0002e8b8
void DrawShipyardButtons(short hilited)
{
    short i;
    Rect box[kShipyardButtons];
    short itemType;
    Handle item;
    Boolean enabled[kShipyardButtons];
    short count;

    GetDialogItem(shipyardDialog, kShipyardDoneItem, &itemType, &item, &box[kShipyardDoneButton]);
    GetDialogItem(shipyardDialog, kShipyardBuyItem, &itemType, &item, &box[kShipyardBuyButton]);
    GetDialogItem(shipyardDialog, kShipyardShipInfoItem, &itemType, &item, &box[kShipyardInfoButton]);
    GetDialogItem(shipyardDialog, kShipyardScrollUpItem, &itemType, &item, &box[kShipyardUpButton]);
    GetDialogItem(shipyardDialog, kShipyardScrollDownItem, &itemType, &item, &box[kShipyardDownButton]);
    shipyardButtonTable[kShipyardDoneButton] = kDoneButtonLabel;
    if (shipBuyMode == kModeBuyShip)
        shipyardButtonTable[kShipyardBuyButton] = kBuyShipButtonLabel;
    else
        shipyardButtonTable[kShipyardBuyButton] = kHireEscortButtonLabel;
    shipyardButtonTable[kShipyardInfoButton] = kInfoButtonLabel;
    shipyardButtonTable[kShipyardUpButton] = kScrollUpButtonLabel;
    shipyardButtonTable[kShipyardDownButton] = kScrollDownButtonLabel;
    enabled[kShipyardDoneButton] = 1;
    enabled[kShipyardBuyButton] = canBuy;
    enabled[kShipyardInfoButton] = selShipyardItem != -1;
    enabled[kShipyardUpButton] = shipyardScroll >= kGridScrollStep;
    count = 0;
    for (i = 0; i < kMaxShipTypes; i++)
        if (dockedPortShipTypes[i] != -1)
            count++;
    enabled[kShipyardDownButton] = shipyardScroll < count - kGridPageCells;
    for (i = 0; i < kShipyardButtons; i++) {
        if (enabled[i] != 0) {
            if (i == hilited)
                DrawButton(GetDialogPort(shipyardDialog), &box[i],
                           buttonLabel[shipyardButtonTable[i]], 0, 1, 0);
            else
                DrawButton(GetDialogPort(shipyardDialog), &box[i],
                           buttonLabel[shipyardButtonTable[i]], 0, 0, 0);
        } else
            DrawButton(GetDialogPort(shipyardDialog), &box[i],
                       buttonLabel[shipyardButtonTable[i]], kButtonDim, 0, 0);
    }
}

// i386 0x0002a029 ppc 0x0002e628
short TrackOutfitButtons(Point where)
{
    short drawnButton;
    short downButton;
    short overButton;
    short count;
    short i;
    Rect box[kOutfitButtons];
    short itemType;
    Handle item;
    Point mouse;

    ForeColor(blackColor);
    GetDialogItem(outfitDialog, kOutfitDoneItem, &itemType, &item, &box[kOutfitDoneButton]);
    GetDialogItem(outfitDialog, kOutfitBuyItem, &itemType, &item, &box[kOutfitBuyButton]);
    GetDialogItem(outfitDialog, kOutfitSellItem, &itemType, &item, &box[kOutfitSellButton]);
    GetDialogItem(outfitDialog, kOutfitScrollUpItem, &itemType, &item, &box[kOutfitUpButton]);
    GetDialogItem(outfitDialog, kOutfitScrollDownItem, &itemType, &item, &box[kOutfitDownButton]);
    drawnButton = -1;
    if (PtInRect(where, &box[kOutfitDoneButton]) != 0)
        drawnButton = kOutfitDoneButton;
    if (PtInRect(where, &box[kOutfitBuyButton]) != 0)
        drawnButton = kOutfitBuyButton;
    if (PtInRect(where, &box[kOutfitSellButton]) != 0)
        drawnButton = kOutfitSellButton;
    if (PtInRect(where, &box[kOutfitUpButton]) != 0)
        drawnButton = kOutfitUpButton;
    if (PtInRect(where, &box[kOutfitDownButton]) != 0)
        drawnButton = kOutfitDownButton;
    downButton = drawnButton;
    if (drawnButton != -1) {
        DrawOutfitButtons(drawnButton);
        while (StillDown()) {
            BusyIdle();
            GetMouse(&mouse);
            overButton = -1;
            if (PtInRect(mouse, &box[kOutfitDoneButton]) != 0)
                overButton = kOutfitDoneButton;
            if (PtInRect(mouse, &box[kOutfitBuyButton]) != 0 && canBuy != 0)
                overButton = kOutfitBuyButton;
            if (PtInRect(mouse, &box[kOutfitSellButton]) != 0 && canSell != 0)
                overButton = kOutfitSellButton;
            if (PtInRect(mouse, &box[kOutfitUpButton]) != 0
                    && outfitScroll >= kGridScrollStep)
                overButton = kOutfitUpButton;
            if (PtInRect(mouse, &box[kOutfitDownButton]) != 0) {
                count = 0;
                for (i = 0; i < kMaxOutfits; i++)
                    if (dockedPortItems[i] != -1)
                        count++;
                if (outfitScroll < count - kGridPageCells)
                    overButton = kOutfitDownButton;
            }
            if (overButton != drawnButton && overButton != downButton)
                overButton = -1;
            if (overButton != drawnButton) {
                DrawOutfitButtons(overButton);
            }
            drawnButton = overButton;
        }
    }
    return drawnButton;
}

// i386 0x00029d6a ppc 0x0002e398
void DrawOutfitButtons(short hilited)
{
    short i;
    Rect box[kOutfitButtons];
    Boolean enabled[kOutfitButtons];
    Boolean shown[kOutfitButtons];
    short itemType;
    Handle item;
    short count;

    ForeColor(blackColor);
    GetDialogItem(outfitDialog, kOutfitDoneItem, &itemType, &item, &box[kOutfitDoneButton]);
    GetDialogItem(outfitDialog, kOutfitBuyItem, &itemType, &item, &box[kOutfitBuyButton]);
    GetDialogItem(outfitDialog, kOutfitSellItem, &itemType, &item, &box[kOutfitSellButton]);
    GetDialogItem(outfitDialog, kOutfitScrollUpItem, &itemType, &item, &box[kOutfitUpButton]);
    GetDialogItem(outfitDialog, kOutfitScrollDownItem, &itemType, &item, &box[kOutfitDownButton]);
    for (i = 0; i <= kOutfitButtons - 1; i++)
        enabled[i] = 1;
    if (canBuy == 0)
        enabled[kOutfitBuyButton] = 0;
    if (canSell == 0)
        enabled[kOutfitSellButton] = 0;
    if (outfitScroll < kGridScrollStep)
        enabled[kOutfitUpButton] = 0;
    count = 0;
    for (i = 0; i < kMaxOutfits; i++)
        if (dockedPortItems[i] != -1)
            count++;
    if (outfitScroll >= count - kGridPageCells)
        enabled[kOutfitDownButton] = 0;
    outfitButtonTable[kOutfitDoneButton] = kDoneButtonLabel;
    outfitButtonTable[kOutfitBuyButton] = kBuyButtonLabel;
    outfitButtonTable[kOutfitSellButton] = kSellButtonLabel;
    outfitButtonTable[kOutfitUpButton] = kScrollUpButtonLabel;
    outfitButtonTable[kOutfitDownButton] = kScrollDownButtonLabel;
    shown[kOutfitDoneButton] = 1;
    shown[kOutfitSellButton] = 1;
    shown[kOutfitUpButton] = 1;
    shown[kOutfitDownButton] = 1;
    if (portBuysNoOutfits != 0)
        shown[kOutfitBuyButton] = 0;
    else
        shown[kOutfitBuyButton] = 1;
    for (i = 0; i <= kOutfitButtons - 1; i++) {
        if (shown[i] != 0) {
            if (enabled[i] != 0) {
                if (i == hilited)
                    DrawButton(GetDialogPort(outfitDialog), &box[i],
                               buttonLabel[outfitButtonTable[i]], 0, 1, 0);
                else
                    DrawButton(GetDialogPort(outfitDialog), &box[i],
                               buttonLabel[outfitButtonTable[i]], 0, 0, 0);
            } else
                DrawButton(GetDialogPort(outfitDialog), &box[i],
                           buttonLabel[outfitButtonTable[i]], kButtonDim, 0, 0);
        }
    }
}

/* a disabled button is drawn with kButtonDisabled, the selected one with the hilite flag */

/* button slots: the index into the spaceport's Rect array */
#define kPortLeaveButton    0
#define kPortRefuelButton   1
#define kPortTradeButton    2
#define kPortOutfitButton   3
#define kPortShipyardButton 4
#define kPortMissionsButton 5
#define kPortBarButton      6

// i386 0x0002996f ppc 0x0002df5c
short TrackPlanetButtons(Point where)
{
    Rect box[kPortButtons];
    short itemType;
    Handle item;
    Point pt;
    short i;
    short hit;
    short orig;
    short over;
    Boolean uninhabited;

    ForeColor(blackColor);
    GetDialogItem(portDialog, kPortLeaveItem, &itemType, &item, &box[kPortLeaveButton]);
    GetDialogItem(portDialog, kPortRefuelItem, &itemType, &item, &box[kPortRefuelButton]);
    GetDialogItem(portDialog, kPortTradeItem, &itemType, &item, &box[kPortTradeButton]);
    GetDialogItem(portDialog, kPortOutfitItem, &itemType, &item, &box[kPortOutfitButton]);
    GetDialogItem(portDialog, kPortShipyardItem, &itemType, &item, &box[kPortShipyardButton]);
    GetDialogItem(portDialog, kPortMissionsItem, &itemType, &item, &box[kPortMissionsButton]);
    GetDialogItem(portDialog, kPortBarItem, &itemType, &item, &box[kPortBarButton]);

    uninhabited = (dockedPort->flags & kSpobUninhabited);
    hit = -1;
    for (i = 0; i <= kPortButtons - 1; i++) {
        if (PtInRect(where, &box[i])) {
            if (i == kPortLeaveButton)
                hit = i;
            if (i == kPortRefuelButton) {
                if (!uninhabited && shipData->credits > 0
                && shipData->fuel < ShipFuelCapacity(shipData))
                    hit = i;
            }
            if (i == kPortTradeButton) {
                if ((dockedPort->flags & kSpobTradeCenter) != 0)
                    hit = i;
            }
            if (i == kPortOutfitButton) {
                if ((dockedPort->flags & kSpobHasOutfitter) != 0)
                    hit = i;
            }
            if (i == kPortShipyardButton) {
                if ((dockedPort->flags & kSpobHasShipyard) != 0)
                    hit = i;
            }
            if (i == kPortMissionsButton) {
                if (canDoMissions != 0)
                    hit = i;
            }
            if (i == kPortBarButton) {
                if ((dockedPort->flags & kSpobHasBar) != 0)
                    hit = i;
            }
        }
    }

    orig = hit;
    if (hit != -1) {
        DrawPlanetButtons(hit);
        while (StillDown()) {
            BusyIdle();
            GetMouse(&pt);
            over = -1;
            if (PtInRect(pt, &box[kPortLeaveButton]))
                over = kPortLeaveButton;
            if (PtInRect(pt, &box[kPortRefuelButton]) && !uninhabited
                && shipData->credits > 0
                && shipData->fuel < ShipFuelCapacity(shipData))
                over = kPortRefuelButton;
            if (PtInRect(pt, &box[kPortTradeButton])
                && (dockedPort->flags & kSpobTradeCenter) != 0)
                over = kPortTradeButton;
            if (PtInRect(pt, &box[kPortOutfitButton])
                && (dockedPort->flags & kSpobHasOutfitter) != 0)
                over = kPortOutfitButton;
            if (PtInRect(pt, &box[kPortShipyardButton])
                && (dockedPort->flags & kSpobHasShipyard) != 0)
                over = kPortShipyardButton;
            if (PtInRect(pt, &box[kPortMissionsButton]) && canDoMissions != 0)
                over = kPortMissionsButton;
            if (PtInRect(pt, &box[kPortBarButton])
                && (dockedPort->flags & kSpobHasBar) != 0)
                over = kPortBarButton;
            if (over != hit && over != orig)
                over = -1;
            if (over != hit) {
                DrawPlanetButtons(over);
            }
            hit = over;
        }
    }
    return hit;
}

// i386 0x0002968d ppc 0x0002dc84
void DrawPlanetButtons(short selected)
{
    Rect box[kPortButtons];
    Boolean live[kPortButtons];
    short itemType;
    Handle item;
    short i;
    Boolean uninhabited;

    ForeColor(blackColor);
    GetDialogItem(portDialog, kPortLeaveItem, &itemType, &item, &box[kPortLeaveButton]);
    GetDialogItem(portDialog, kPortRefuelItem, &itemType, &item, &box[kPortRefuelButton]);
    GetDialogItem(portDialog, kPortTradeItem, &itemType, &item, &box[kPortTradeButton]);
    GetDialogItem(portDialog, kPortOutfitItem, &itemType, &item, &box[kPortOutfitButton]);
    GetDialogItem(portDialog, kPortShipyardItem, &itemType, &item, &box[kPortShipyardButton]);
    GetDialogItem(portDialog, kPortMissionsItem, &itemType, &item, &box[kPortMissionsButton]);
    GetDialogItem(portDialog, kPortBarItem, &itemType, &item, &box[kPortBarButton]);

    uninhabited = (dockedPort->flags & kSpobUninhabited);
    live[kPortLeaveButton] = 1;
    if (shipData->credits > 0 && !uninhabited
        && shipData->fuel < ShipFuelCapacity(shipData))
        live[kPortRefuelButton] = 1;
    else
        live[kPortRefuelButton] = 0;
    if ((dockedPort->flags & kSpobTradeCenter) != 0)
        live[kPortTradeButton] = 1;
    else
        live[kPortTradeButton] = 0;
    if ((dockedPort->flags & kSpobHasOutfitter) != 0)
        live[kPortOutfitButton] = 1;
    else
        live[kPortOutfitButton] = 0;
    if ((dockedPort->flags & kSpobHasShipyard) != 0)
        live[kPortShipyardButton] = 1;
    else
        live[kPortShipyardButton] = 0;
    live[kPortMissionsButton] = canDoMissions;
    if ((dockedPort->flags & kSpobHasBar) != 0)
        live[kPortBarButton] = 1;
    else
        live[kPortBarButton] = 0;

    planetButtonTable[kPortLeaveButton] = kLeaveButtonLabel;
    planetButtonTable[kPortRefuelButton] = kRechargeButtonLabel;
    planetButtonTable[kPortTradeButton] = kTradeCenterButtonLabel;
    planetButtonTable[kPortOutfitButton] = kOutfitterButtonLabel;
    planetButtonTable[kPortShipyardButton] = kShipyardButtonLabel;
    planetButtonTable[kPortMissionsButton] = kMissionBBSButtonLabel;
    planetButtonTable[kPortBarButton] = kBarButtonLabel;

    for (i = 0; i <= kPortButtons - 1; i++) {
        if (live[i] != 0) {
            if (i == selected)
                DrawButton(GetDialogPort(portDialog), &box[i],
                           buttonLabel[planetButtonTable[i]], 0, 1, NULL);
            else
                DrawButton(GetDialogPort(portDialog), &box[i],
                           buttonLabel[planetButtonTable[i]], 0, 0, NULL);
        } else
            DrawButton(GetDialogPort(portDialog), &box[i],
                       buttonLabel[planetButtonTable[i]], kButtonDisabled, 0, NULL);
    }
}

/* the picture buttons that lie over the dialogs' own items */

#define kButtonPictID     7500
#define kButtonMaskPictID 7600

/* the dialogs' items under the buttons */
#define kCommGreetItem         2  /* where the ship takes no requests */
#define kCommUnusedItem        4
#define kMissionAcceptItem     1
#define kMissionLeaveItem      7
#define kMissionInfoDoneItem   1
#define kMissionInfoAbortItem  5
#define kMissionYesItem        1  /* then No */
#define kMissionOkItem         6
#define kMissionScrollUpItem   9  /* then down */
#define kMissionScrollDownItem 10
#define kHaggleYesItem         1
#define kHaggleNoItem          2
#define kRaceRunnerItem        3  /* the first of four */

/* button slots: the index into a dialog's Rects */
#define kTradeDoneButton        0
#define kTradeBuyButton         1
#define kTradeSellButton        2
#define kMissionAcceptButton    0
#define kMissionLeaveButton     1
#define kMissionInfoDoneButton  0
#define kMissionInfoAbortButton 1
#define kHaggleYesButton        0
#define kHaggleNoButton         1

#define kPlayerInfoButtonCount 6 /* the sixth is Jettison */

GWorldContainer buttonPort;
GWorldContainer buttonImagePort;
GWorldContainer buttonMaskPort;
short mapButtonTable[kMapButtonSlots];
short shipyardButtonTable[kShipyardButtons];
short outfitButtonTable[kOutfitButtons];
short planetButtonTable[kPortButtons];
short tradeButtonTable[kTradeButtons];
short commButtonTable[kCommButtons];
short planetCommButtonTable[kStellarCommButtons];
short missionButtonTable[2];
short missionInfoButtonTable[2];
short escortButtonTable[kEscortButtons];
short haggleButtonTable[2];
short playerInfoButtonTable[kPlayerInfoButtonCount];
short barButtonTable[kBarButtons];
short plunderButtonTable[kPlunderButtons];
short capAssignButtonTable[2];
short textButtonTable[kTextButtons];
short singleMissionButtonTable[kSingleMissionButtons];
short raceButtonTable[kRaceButtons];
RGBColor buttonColor[3];
Rect buttonPieceRect[kButtonPieceCount];
unsigned char buttonLabel[kButtonLabelCount][256];
unsigned char missionButtonLabel[kMissionButtonLabelCount][256];

// i386 0x000294cd ppc 0x0002dae4
short TrackTradeButtons(Point where)
{
    short drawnButton;
    short downButton;
    short overButton;
    Rect box[kTradeButtons];
    short itemType;
    Handle item;
    Point mouse;

    ForeColor(blackColor);
    GetDialogItem(tradeDialog, kTradeDoneItem, &itemType, &item, &box[kTradeDoneButton]);
    GetDialogItem(tradeDialog, kTradeBuyItem, &itemType, &item, &box[kTradeBuyButton]);
    GetDialogItem(tradeDialog, kTradeSellItem, &itemType, &item, &box[kTradeSellButton]);
    drawnButton = -1;
    if (PtInRect(where, &box[kTradeDoneButton]) != 0)
        drawnButton = kTradeDoneButton;
    if (PtInRect(where, &box[kTradeBuyButton]) != 0)
        drawnButton = kTradeBuyButton;
    if (PtInRect(where, &box[kTradeSellButton]) != 0)
        drawnButton = kTradeSellButton;
    downButton = drawnButton;
    if (drawnButton != -1) {
        DrawTradeButtons(drawnButton);
        while (StillDown()) {
            BusyIdle();
            GetMouse(&mouse);
            overButton = -1;
            if (PtInRect(mouse, &box[kTradeDoneButton]) != 0)
                overButton = kTradeDoneButton;
            if (PtInRect(mouse, &box[kTradeBuyButton]) != 0 && CanBuyGoods(selTradeItem))
                overButton = kTradeBuyButton;
            if (PtInRect(mouse, &box[kTradeSellButton]) != 0 && CanSellGoods(selTradeItem))
                overButton = kTradeSellButton;
            if (overButton != drawnButton && overButton != downButton)
                overButton = -1;
            if (overButton != drawnButton) {
                DrawTradeButtons(overButton);
            }
            drawnButton = overButton;
        }
    }
    return drawnButton;
}

// i386 0x000292e2 ppc 0x0002d960
void DrawTradeButtons(short hilited)
{
    Rect box[kTradeButtons];
    short itemType;
    Handle item;
    Boolean enabled[kTradeButtons];
    short i;

    ForeColor(blackColor);
    GetDialogItem(tradeDialog, kTradeDoneItem, &itemType, &item, &box[kTradeDoneButton]);
    GetDialogItem(tradeDialog, kTradeBuyItem, &itemType, &item, &box[kTradeBuyButton]);
    GetDialogItem(tradeDialog, kTradeSellItem, &itemType, &item, &box[kTradeSellButton]);
    enabled[kTradeDoneButton] = 1;
    enabled[kTradeBuyButton] = CanBuyGoods(selTradeItem);
    enabled[kTradeSellButton] = CanSellGoods(selTradeItem);
    tradeButtonTable[kTradeDoneButton] = kDoneButtonLabel;
    tradeButtonTable[kTradeBuyButton] = kBuyButtonLabel;
    tradeButtonTable[kTradeSellButton] = kSellButtonLabel;
    for (i = 0; i < kTradeButtons; i++) {
        if (enabled[i] != 0) {
            if (i == hilited)
                DrawButton(GetDialogPort(tradeDialog), &box[i],
                           buttonLabel[tradeButtonTable[i]], 0, 1, 0);
            else
                DrawButton(GetDialogPort(tradeDialog), &box[i],
                           buttonLabel[tradeButtonTable[i]], 0, 0, 0);
        } else
            DrawButton(GetDialogPort(tradeDialog), &box[i],
                       buttonLabel[tradeButtonTable[i]], kButtonDim, 0, 0);
    }
}

// i386 0x000291c7 ppc 0x0002d824
short TrackCapAssignButtons(Point where)
{
    short drawnButton;
    short downButton;
    short i;
    short overButton;
    Rect box[2];
    short itemType;
    Handle item;
    Point mouse;

    for (i = 0; i <= 1; i++)
        GetDialogItem(captureDialog, i + 1, &itemType, &item, (Rect *)&box + i);
    drawnButton = -1;
    for (i = 0; i <= 1; i++) {
        if (PtInRect(where, &box[i]) != 0) {
            drawnButton = i;
            break;
        }
    }
    downButton = drawnButton;
    if (drawnButton != -1) {
        DrawCapAssignButtons(drawnButton);
        while (StillDown()) {
            BusyIdle();
            overButton = -1;
            GetMouse(&mouse);
            for (i = 0; i <= 1; i++) {
                if (PtInRect(mouse, &box[i]) != 0) {
                    overButton = i;
                    break;
                }
            }
            if (overButton != drawnButton && overButton != downButton)
                overButton = -1;
            if (overButton != drawnButton) {
                DrawCapAssignButtons(overButton);
            }
            drawnButton = overButton;
        }
    }
    return drawnButton;
}

// i386 0x000290c7 ppc 0x0002d738
void DrawCapAssignButtons(short hilited)
{
    short i;
    Rect box;
    short itemType;
    Handle item;

    capAssignButtonTable[0] = kUseAsMyShipButtonLabel;
    capAssignButtonTable[1] = kUseAsEscortButtonLabel;
    for (i = 0; i <= 1; i++) {
        GetDialogItem(captureDialog, i + 1, &itemType, &item, &box);
        if (i == hilited)
            DrawButton(GetDialogPort(captureDialog), &box, buttonLabel[capAssignButtonTable[i]], 0, 1, 0);
        else
            DrawButton(GetDialogPort(captureDialog), &box, buttonLabel[capAssignButtonTable[i]], 0, 0, 0);
    }
}

// i386 0x00028eff ppc 0x0002d55c
short TrackCommDialogButtons(Point where)
{
    Boolean wontTalk;
    short drawnButton;
    short downButton;
    short i;
    short overButton;
    Rect box[kCommButtons];
    short itemType;
    Handle item;
    Point mouse;

    wontTalk = 0;
    if (commShip != NULL && commShip->govt != -1
            && (govtData[commShip->govt].flags2 & kGovtNotTalkative) != 0)
        wontTalk = 1;
    if (wontTalk) {
        GetDialogItem(commDialog, kCommCloseItem, &itemType, &item, &box[0]);
        GetDialogItem(commDialog, kCommUnusedItem, &itemType, &item, &box[1]);
        GetDialogItem(commDialog, kCommGreetItem, &itemType, &item, &box[2]);
    } else {
        for (i = 0; i <= kCommButtons - 1; i++)
            GetDialogItem(commDialog, i + 1, &itemType, &item, &box[i]);
    }
    drawnButton = -1;
    for (i = 0; i <= kCommButtons - 1; i++) {
        if (PtInRect(where, &box[i]) != 0) {
            drawnButton = i;
            break;
        }
    }
    downButton = drawnButton;
    if (drawnButton != -1) {
        DrawCommDialogButtons(drawnButton);
        while (StillDown()) {
            BusyIdle();
            overButton = -1;
            GetMouse(&mouse);
            for (i = 0; i <= kCommButtons - 1; i++) {
                if (PtInRect(mouse, &box[i]) != 0) {
                    overButton = i;
                    break;
                }
            }
            if (overButton != drawnButton && overButton != downButton)
                overButton = -1;
            if (overButton != drawnButton) {
                DrawCommDialogButtons(overButton);
            }
            drawnButton = overButton;
        }
    }
    return drawnButton;
}

// i386 0x00028c43 ppc 0x0002d2a8
void DrawCommDialogButtons(short hilited)
{
    Rect box[kCommButtons];
    Boolean hasMission;
    Boolean wontTalk;
    short itemType;
    Handle item;
    short i;
    Boolean enabled[4]; /* only three are used */

    ForeColor(blackColor);
    wontTalk = 0;
    if (commShip != NULL && commShip->govt != -1
            && (govtData[commShip->govt].flags2 & kGovtNotTalkative) != 0)
        wontTalk = 1;
    if (wontTalk) {
        GetDialogItem(commDialog, kCommCloseItem, &itemType, &item, &box[0]);
        GetDialogItem(commDialog, kCommUnusedItem, &itemType, &item, &box[1]);
        GetDialogItem(commDialog, kCommGreetItem, &itemType, &item, &box[2]);
    } else {
        for (i = 0; i <= kCommButtons - 1; i++)
            GetDialogItem(commDialog, i + 1, &itemType, &item, &box[i]);
    }
    hasMission = 0;
    if (commShip != NULL && commShip->specialMission != -1
            && currentMissionObjectives[commShip->specialMission].active != 0
            && currentMissions[commShip->specialMission].specialShipBehavior == kShipBehavProtectPlayer)
        hasMission = 1;
    enabled[0] = 1;
    enabled[2] = 1;
    commButtonTable[0] = kCloseChannelButtonLabel;
    commButtonTable[2] = kGreetingsButtonLabel;
    if (wontTalk) {
        enabled[1] = 0;
    } else {
        enabled[1] = 1;
        if (commShip != NULL) {
            if (ExtendedIsThreatToPlayer(commShip))
                commButtonTable[1] = kBegMercyButtonLabel;
            else if (commShip->parentShip == 0 && commShip->aiType == kAITypeEscort &&
                     !hasMission)
                commButtonTable[1] = kReleaseButtonLabel;
            else
                commButtonTable[1] = kRequestAssistButtonLabel;
        } else {
            commButtonTable[1] = kRequestAssistButtonLabel;
        }
    }
    for (i = 0; i <= kCommButtons - 1; i++) {
        if (enabled[i] != 0) {
            if (i == hilited)
                DrawButton(GetDialogPort(commDialog), &box[i], buttonLabel[commButtonTable[i]], 0, 1, 0);
            else
                DrawButton(GetDialogPort(commDialog), &box[i], buttonLabel[commButtonTable[i]], 0, 0, 0);
        }
    }
}

// i386 0x00028b28 ppc 0x0002d16c
short TrackPlanetCommDialogButtons(Point where)
{
    short drawnButton;
    short downButton;
    short i;
    short overButton;
    Rect box[4]; /* only three are used */
    short itemType;
    Handle item;
    Point mouse;

    for (i = 0; i <= kStellarCommButtons - 1; i++)
        GetDialogItem(commDialog, i + 1, &itemType, &item, (Rect *)&box + i);
    drawnButton = -1;
    for (i = 0; i <= kStellarCommButtons - 1; i++) {
        if (PtInRect(where, &box[i]) != 0) {
            drawnButton = i;
            break;
        }
    }
    downButton = drawnButton;
    if (drawnButton != -1) {
        DrawPlanetCommDialogButtons(drawnButton);
        while (StillDown()) {
            BusyIdle();
            overButton = -1;
            GetMouse(&mouse);
            for (i = 0; i <= kStellarCommButtons - 1; i++) {
                if (PtInRect(mouse, &box[i]) != 0) {
                    overButton = i;
                    break;
                }
            }
            if (overButton != drawnButton && overButton != downButton)
                overButton = -1;
            if (overButton != drawnButton) {
                DrawPlanetCommDialogButtons(overButton);
            }
            drawnButton = overButton;
        }
    }
    return drawnButton;
}

// i386 0x0002893c ppc 0x0002cf8c
void DrawPlanetCommDialogButtons(short hilited)
{
    short i;
    Rect box[kStellarCommButtons];
    short itemType;
    Handle item;
    Boolean enabled[kStellarCommButtons];

    ForeColor(blackColor);
    for (i = 0; i < kStellarCommButtons; i++)
        GetDialogItem(commDialog, i + 1, &itemType, &item, &box[i]);
    enabled[0] = 1;
    enabled[1] = 1;
    planetCommButtonTable[0] = kCloseChannelButtonLabel;
    if (hatesPlayer != 0)
        planetCommButtonTable[1] = kOfferBribeButtonLabel;
    else
        planetCommButtonTable[1] = kGreetingsButtonLabel;
    if (stellarData[shipData[0].targetStellar].dominated != 0) {
        if ((stellarData[shipData[0].targetStellar].flags2 & kSpobAlwaysDominated) != 0) {
            enabled[2] = 0;
        } else {
            enabled[2] = 1;
            planetCommButtonTable[2] = kReleaseButtonLabel;
        }
    } else {
        enabled[2] = 1;
        planetCommButtonTable[2] = kDemandTributeButtonLabel;
    }
    for (i = 0; i < kStellarCommButtons; i++) {
        if (enabled[i] != 0) {
            if (i == hilited)
                DrawButton(GetDialogPort(commDialog), &box[i],
                           buttonLabel[planetCommButtonTable[i]], 0, 1, 0);
            else
                DrawButton(GetDialogPort(commDialog), &box[i],
                           buttonLabel[planetCommButtonTable[i]], 0, 0, 0);
        } else
            DrawButton(GetDialogPort(commDialog), &box[i],
                       buttonLabel[planetCommButtonTable[i]], kButtonDim, 0, 0);
    }
    ForeColor(blackColor);
}

// i386 0x000287f5 ppc 0x0002ce34
short TrackMissionButtons(Point where)
{
    short drawnButton;
    short downButton;
    short overButton;
    Rect box[2];
    short itemType;
    Handle item;
    Point mouse;

    ForeColor(blackColor);
    GetDialogItem(missionDialog, kMissionAcceptItem, &itemType, &item, &box[kMissionAcceptButton]);
    GetDialogItem(missionDialog, kMissionLeaveItem, &itemType, &item, &box[kMissionLeaveButton]);
    drawnButton = -1;
    if (PtInRect(where, &box[kMissionAcceptButton]) != 0 && selMissionListItem != -1)
        drawnButton = kMissionAcceptButton;
    else if (PtInRect(where, &box[kMissionLeaveButton]) != 0)
        drawnButton = kMissionLeaveButton;
    downButton = drawnButton;
    if (drawnButton != -1) {
        DrawMissionButtons(drawnButton);
        while (StillDown()) {
            BusyIdle();
            GetMouse(&mouse);
            overButton = -1;
            if (PtInRect(mouse, &box[kMissionAcceptButton]) != 0 && selMissionListItem != -1)
                overButton = kMissionAcceptButton;
            else if (PtInRect(mouse, &box[kMissionLeaveButton]) != 0)
                overButton = kMissionLeaveButton;
            if (overButton != drawnButton && overButton != downButton)
                overButton = -1;
            if (overButton != drawnButton) {
                DrawMissionButtons(overButton);
            }
            drawnButton = overButton;
        }
    }
    return drawnButton;
}

// i386 0x00028657 ppc 0x0002ccc8
void DrawMissionButtons(short hilited)
{
    short i;
    Rect box[2];
    short itemType;
    Handle item;
    Boolean enabled[2];

    ForeColor(blackColor);
    GetDialogItem(missionDialog, kMissionAcceptItem, &itemType, &item, &box[kMissionAcceptButton]);
    GetDialogItem(missionDialog, kMissionLeaveItem, &itemType, &item, &box[kMissionLeaveButton]);
    missionButtonTable[kMissionAcceptButton] = kAcceptButtonLabel;
    missionButtonTable[kMissionLeaveButton] = kLeaveButtonLabel;
    if (selMissionListItem == -1)
        enabled[kMissionAcceptButton] = 0;
    else
        enabled[kMissionAcceptButton] = 1;
    enabled[kMissionLeaveButton] = 1;
    for (i = 0; i <= 1; i++) {
        if (enabled[i] != 0) {
            if (i == hilited)
                DrawButton(GetDialogPort(missionDialog), &box[i],
                           buttonLabel[missionButtonTable[i]], 0, 1, 0);
            else
                DrawButton(GetDialogPort(missionDialog), &box[i],
                           buttonLabel[missionButtonTable[i]], 0, 0, 0);
        } else
            DrawButton(GetDialogPort(missionDialog), &box[i],
                       buttonLabel[missionButtonTable[i]], kButtonDim, 0, 0);
    }
}

// i386 0x0002850e ppc 0x0002cb74
short TrackMissionInfoButtons(Point where)
{
    short drawnButton;
    short downButton;
    short overButton;
    Rect box[2];
    short itemType;
    Handle item;
    Point mouse;

    ForeColor(blackColor);
    GetDialogItem(missionInfoDialog, kMissionInfoDoneItem, &itemType, &item,
                      &box[kMissionInfoDoneButton]);
    GetDialogItem(missionInfoDialog, kMissionInfoAbortItem, &itemType, &item,
                      &box[kMissionInfoAbortButton]);
    drawnButton = -1;
    if (PtInRect(where, &box[kMissionInfoDoneButton]) != 0)
        drawnButton = kMissionInfoDoneButton;
    if (PtInRect(where, &box[kMissionInfoAbortButton]) != 0 && selMissionListItem != -1)
        drawnButton = kMissionInfoAbortButton;
    downButton = drawnButton;
    if (drawnButton != -1) {
        DrawMissionInfoButtons(drawnButton);
        while (StillDown()) {
            BusyIdle();
            GetMouse(&mouse);
            overButton = -1;
            if (PtInRect(mouse, &box[kMissionInfoDoneButton]) != 0)
                overButton = kMissionInfoDoneButton;
            if (PtInRect(mouse, &box[kMissionInfoAbortButton]) != 0 && selMissionListItem != -1)
                overButton = kMissionInfoAbortButton;
            if (overButton != drawnButton && overButton != downButton)
                overButton = -1;
            if (overButton != drawnButton) {
                DrawMissionInfoButtons(overButton);
            }
            drawnButton = overButton;
        }
    }
    return drawnButton;
}

// i386 0x00028359 ppc 0x0002c9f4
void DrawMissionInfoButtons(short hilited)
{
    short i;
    Rect box[2];
    short itemType;
    Handle item;
    Boolean enabled[2];

    ForeColor(blackColor);
    GetDialogItem(missionInfoDialog, kMissionInfoDoneItem, &itemType, &item, &box[kMissionInfoDoneButton]);
    GetDialogItem(missionInfoDialog, kMissionInfoAbortItem, &itemType, &item, &box[kMissionInfoAbortButton]);
    enabled[kMissionInfoDoneButton] = 1;
    if (selMissionListItem == -1 || showAbortMissionButton == 0)
        enabled[kMissionInfoAbortButton] = 0;
    else
        enabled[kMissionInfoAbortButton] = 1;
    missionInfoButtonTable[kMissionInfoDoneButton] = kDoneButtonLabel;
    missionInfoButtonTable[kMissionInfoAbortButton] = kAbortButtonLabel;
    for (i = 0; i < 2; i++) {
        if (enabled[i] != 0) {
            if (i == hilited)
                DrawButton(GetDialogPort(missionInfoDialog), &box[i],
                           buttonLabel[missionInfoButtonTable[i]], 0, 1, 0);
            else
                DrawButton(GetDialogPort(missionInfoDialog), &box[i],
                           buttonLabel[missionInfoButtonTable[i]], 0, 0, 0);
        } else
            DrawButton(GetDialogPort(missionInfoDialog), &box[i],
                       buttonLabel[missionInfoButtonTable[i]], kButtonDim, 0, 0);
    }
}

// i386 0x00028188 ppc 0x0002c820
short TrackSingleMissionButtons(Point where)
{
    short drawnButton;
    short downButton;
    short overButton;
    short i;
    Rect box[kSingleMissionButtons];
    short itemType;
    Handle item;
    Point mouse;

    ForeColor(blackColor);
    if (canRefuseMission != 0) {
        for (i = 0; i <= 1; i++)
            GetDialogItem(missionDialog, i + kMissionYesItem, &itemType, &item, &box[i]);
    } else {
        GetDialogItem(missionDialog, kMissionOkItem, &itemType, &item, &box[0]);
        SetRect(&box[1], -1, -1, 0, 0);
    }
    for (i = 0; i <= 1; i++)
        GetDialogItem(missionDialog, i + kMissionScrollUpItem, &itemType, &item, &box[i + 2]);
    drawnButton = -1;
    for (i = 0; i <= kSingleMissionButtons - 1; i++) {
        if (PtInRect(where, &box[i]) != 0)
            drawnButton = i;
    }
    downButton = drawnButton;
    if (drawnButton != -1) {
        DrawSingleMissionButtons(drawnButton);
        while (StillDown()) {
            BusyIdle();
            GetMouse(&mouse);
            overButton = -1;
            for (i = 0; i <= kSingleMissionButtons - 1; i++) {
                if (PtInRect(mouse, &box[i]) != 0)
                    overButton = i;
            }
            if (overButton != drawnButton && overButton != downButton)
                overButton = -1;
            if (overButton != drawnButton) {
                DrawSingleMissionButtons(overButton);
            }
            drawnButton = overButton;
        }
    }
    return drawnButton;
}

// i386 0x00027db8 ppc 0x0002c4d8
void DrawSingleMissionButtons(short hilited)
{
    short itemType;
    short i;
    Handle item;
    Rect box[kSingleMissionButtons];
    short dimmed[kSingleMissionButtons];

    ForeColor(blackColor);
    singleMissionButtonTable[2] = kScrollUpButtonLabel;
    singleMissionButtonTable[3] = kScrollDownButtonLabel;
    if (canScrollTextUp != 0 || canScrollTextDown != 0) {
        if (canScrollTextUp != 0)
            dimmed[2] = 0;
        else
            dimmed[2] = kButtonDim;
        if (canScrollTextDown != 0)
            dimmed[3] = 0;
        else
            dimmed[3] = kButtonDim;
    } else {
        dimmed[2] = kButtonDisabled;
        dimmed[3] = kButtonDisabled;
    }
    GetDialogItem(missionDialog, kMissionScrollUpItem, &itemType, &item, &box[2]);
    GetDialogItem(missionDialog, kMissionScrollDownItem, &itemType, &item, &box[3]);
    if (canRefuseMission) {
        for (i = 0; i <= 1; i++)
            GetDialogItem(missionDialog, i + kMissionYesItem, &itemType, &item, &box[i]);
        singleMissionButtonTable[0] = kYesButtonLabel;
        singleMissionButtonTable[1] = kNoButtonLabel;
        dimmed[0] = 0;
        dimmed[1] = 0;
        for (i = 0; i <= 1; i++) {
            if (hilited == i)
                DrawButton(GetDialogPort(missionDialog), &box[i], missionButtonLabel[i], dimmed[i], 1, 0);
            else
                DrawButton(GetDialogPort(missionDialog), &box[i], missionButtonLabel[i], dimmed[i], 0, 0);
        }
    } else {
        GetDialogItem(missionDialog, kMissionOkItem, &itemType, &item, &box[0]);
        GetDialogItem(missionDialog, kMissionOkItem, &itemType, &item, &box[1]);
        singleMissionButtonTable[0] = kOkButtonLabel;
        dimmed[0] = 0;
        dimmed[1] = kButtonDisabled;
        if (hilited == 0)
            DrawButton(GetDialogPort(missionDialog), &box[0], missionButtonLabel[0], dimmed[0], 1, 0);
        else
            DrawButton(GetDialogPort(missionDialog), &box[0], missionButtonLabel[0], dimmed[0], 0, 0);
    }
    for (i = 2; i <= kSingleMissionButtons - 1; i++) {
        if (hilited == i)
            DrawButton(GetDialogPort(missionDialog), &box[i],
                       buttonLabel[singleMissionButtonTable[i]], dimmed[i], 1, 0);
        else
            DrawButton(GetDialogPort(missionDialog), &box[i],
                       buttonLabel[singleMissionButtonTable[i]], dimmed[i], 0, 0);
    }
}

// i386 0x00027c4d ppc 0x0002c370
short TrackPlayerInfoButtons(short page, Point where)
{
    short drawnButton;
    short downButton;
    short i;
    short overButton;
    Rect box[kPlayerInfoButtonCount];
    short itemType;
    Handle item;
    Point mouse;

    ForeColor(blackColor);
    for (i = 0; i <= 4; i++)
        GetDialogItem(infoDialog, i + 1, &itemType, &item, (Rect *)&box + i);
    GetDialogItem(infoDialog, kInfoJettisonItem, &itemType, &item, &box[5]);
    drawnButton = -1;
    for (i = 0; i <= kPlayerInfoButtonCount - 1; i++) {
        if (PtInRect(where, &box[i]) != 0) {
            drawnButton = i;
            break;
        }
    }
    downButton = drawnButton;
    if (drawnButton != -1) {
        DrawPlayerInfoButtons(page, drawnButton);
        while (StillDown()) {
            BusyIdle();
            GetMouse(&mouse);
            overButton = -1;
            for (i = 0; i <= kPlayerInfoButtonCount - 1; i++) {
                if (PtInRect(mouse, &box[i]) != 0) {
                    overButton = i;
                    break;
                }
            }
            if (overButton != drawnButton && overButton != downButton)
                overButton = -1;
            if (overButton != drawnButton) {
                DrawPlayerInfoButtons(page, overButton);
            }
            drawnButton = overButton;
        }
    }
    return drawnButton;
}

// i386 0x00027aae ppc 0x0002c1e4
void DrawPlayerInfoButtons(short page, short hilited)
{
    short itemType;
    short i;
    Handle item;
    Rect box[kPlayerInfoButtonCount];
    Boolean enabled[kPlayerInfoButtonCount];

    playerInfoButtonTable[0] = kDoneButtonLabel;
    playerInfoButtonTable[1] = kGeneralButtonLabel;
    playerInfoButtonTable[2] = kCargoButtonLabel;
    playerInfoButtonTable[3] = kExtrasButtonLabel;
    playerInfoButtonTable[4] = kHonorsButtonLabel;
    playerInfoButtonTable[5] = kJettisonButtonLabel;
    for (i = 0; i <= 4; i++) {
        enabled[i] = 1;
        GetDialogItem(infoDialog, i + 1, &itemType, &item, &box[i]);
    }
    GetDialogItem(infoDialog, kInfoJettisonItem, &itemType, &item, &box[5]);
    if (page == 2)
        enabled[5] = PlayerHasJettisonableCargo();
    else
        enabled[5] = 0;
    ForeColor(blackColor);
    for (i = 0; i <= kPlayerInfoButtonCount - 1; i++) {
        if (enabled[i] == 0)
            continue;
        if (hilited == i || page == i)
            DrawButton(GetDialogPort(infoDialog), &box[i],
                       buttonLabel[playerInfoButtonTable[i]], 0, 1, 0);
        else
            DrawButton(GetDialogPort(infoDialog), &box[i],
                       buttonLabel[playerInfoButtonTable[i]], 0, 0, 0);
    }
}

// i386 0x00027987 ppc 0x0002c0a0
short TrackEscortButtons(Point where)
{
    short drawnButton;
    short downButton;
    short i;
    short overButton;
    Rect box[kEscortButtons];
    short itemType;
    Handle item;
    Point mouse;

    ForeColor(blackColor);
    for (i = 0; i <= kEscortButtons - 1; i++)
        GetDialogItem(commDialog, i + 1, &itemType, &item, (Rect *)&box + i);
    drawnButton = -1;
    for (i = 0; i <= kEscortButtons - 1; i++) {
        if (PtInRect(where, &box[i]) != 0) {
            drawnButton = i;
            break;
        }
    }
    downButton = drawnButton;
    if (drawnButton != -1) {
        DrawEscortButtons(drawnButton);
        while (StillDown()) {
            BusyIdle();
            GetMouse(&mouse);
            overButton = -1;
            for (i = 0; i <= kEscortButtons - 1; i++) {
                if (PtInRect(mouse, &box[i]) != 0) {
                    overButton = i;
                    break;
                }
            }
            if (overButton != drawnButton && overButton != downButton)
                overButton = -1;
            if (overButton != drawnButton) {
                DrawEscortButtons(overButton);
            }
            drawnButton = overButton;
        }
    }
    return drawnButton;
}

// i386 0x000277a4 ppc 0x0002bea0
void DrawEscortButtons(short hilited)
{
    short i;
    Rect box[kEscortButtons];
    short itemType;
    Handle item;
    Boolean enabled[kEscortButtons];

    ForeColor(blackColor);
    for (i = 0; i < kEscortButtons; i++)
        GetDialogItem(commDialog, i + 1, &itemType, &item, &box[i]);
    enabled[0] = 1;
    enabled[1] = 1;
    if (canUpgradeEscort != 0)
        enabled[2] = 1;
    else
        enabled[2] = 0;
    if (canSellEscort != 0)
        enabled[3] = 1;
    else
        enabled[3] = 0;
    escortButtonTable[0] = kCloseChannelButtonLabel;
    escortButtonTable[1] = kReleaseButtonLabel;
    if (commShip != NULL) {
        if (commShip->upgradeOnLanding != 0)
            escortButtonTable[2] = kCancelUpgradeButtonLabel;
        else
            escortButtonTable[2] = kUpgradeEscortButtonLabel;
        if (commShip->sellOnLanding != 0)
            escortButtonTable[3] = kCancelSaleButtonLabel;
        else
            escortButtonTable[3] = kSellEscortButtonLabel;
    } else {
        escortButtonTable[2] = kUpgradeEscortButtonLabel;
        escortButtonTable[3] = kSellEscortButtonLabel;
    }
    for (i = 0; i < kEscortButtons; i++) {
        if (enabled[i] != 0) {
            if (i == hilited)
                DrawButton(GetDialogPort(commDialog), &box[i],
                           buttonLabel[escortButtonTable[i]], 0, 1, 0);
            else
                DrawButton(GetDialogPort(commDialog), &box[i],
                           buttonLabel[escortButtonTable[i]], 0, 0, 0);
        } else
            DrawButton(GetDialogPort(commDialog), &box[i],
                       buttonLabel[escortButtonTable[i]], kButtonDim, 0, 0);
    }
}

// i386 0x00027670 ppc 0x0002bd78
short TrackHaggleButtons(Point where)
{
    short drawnButton;
    short downButton;
    short overButton;
    Rect box[2];
    short itemType;
    Handle item;
    Point mouse;

    ForeColor(blackColor);
    GetDialogItem(haggleDialog, kHaggleYesItem, &itemType, &item, &box[kHaggleYesButton]);
    GetDialogItem(haggleDialog, kHaggleNoItem, &itemType, &item, &box[kHaggleNoButton]);
    drawnButton = -1;
    if (PtInRect(where, &box[kHaggleYesButton]) != 0)
        drawnButton = kHaggleYesButton;
    if (PtInRect(where, &box[kHaggleNoButton]) != 0)
        drawnButton = kHaggleNoButton;
    downButton = drawnButton;
    if (drawnButton != -1) {
        DrawHaggleButtons(drawnButton);
        while (StillDown()) {
            BusyIdle();
            GetMouse(&mouse);
            overButton = -1;
            if (PtInRect(mouse, &box[kHaggleYesButton]) != 0)
                overButton = kHaggleYesButton;
            if (PtInRect(mouse, &box[kHaggleNoButton]) != 0)
                overButton = kHaggleNoButton;
            if (overButton != drawnButton && overButton != downButton)
                overButton = -1;
            if (overButton != drawnButton) {
                DrawHaggleButtons(overButton);
            }
            drawnButton = overButton;
        }
    }
    return drawnButton;
}

// i386 0x0002750d ppc 0x0002bc34
void DrawHaggleButtons(short hilited)
{
    short i;
    Rect box[2];
    short itemType;
    Handle item;

    ForeColor(blackColor);
    GetDialogItem(haggleDialog, kHaggleYesItem, &itemType, &item, &box[kHaggleYesButton]);
    GetDialogItem(haggleDialog, kHaggleNoItem, &itemType, &item, &box[kHaggleNoButton]);
    if (haggleMode == 1) {
        haggleButtonTable[kHaggleYesButton] = kAcceptPaymentButtonLabel;
        haggleButtonTable[kHaggleNoButton] = kDemandMoreButtonLabel;
    } else {
        haggleButtonTable[kHaggleYesButton] = kAcceptPriceButtonLabel;
        haggleButtonTable[kHaggleNoButton] = kLowerPriceButtonLabel;
    }
    for (i = 0; i <= 1; i++) {
        if (i == hilited)
            DrawButton(GetDialogPort(haggleDialog), &box[i], buttonLabel[haggleButtonTable[i]], 0, 1, 0);
        else
            DrawButton(GetDialogPort(haggleDialog), &box[i], buttonLabel[haggleButtonTable[i]], 0, 0, 0);
    }
}

// i386 0x0002732a ppc 0x0002b9e0
short TrackPlunderButtons(Point where)
{
    short i;
    short drawnButton;
    short downButton;
    short over;
    Rect box[kPlunderButtons];
    short itemType;
    Handle item;
    Boolean enabled[kPlunderButtons];
    Point mouse;

    ForeColor(blackColor);
    for (i = 0; i <= 3; i++)
        GetDialogItem(plunderDialog, i + 1, &itemType, &item, (Rect *)&box + i);
    for (i = 4; i <= kPlunderButtons - 1; i++)
        GetDialogItem(plunderDialog, i + 2, &itemType, &item, &box[i]);
    enabled[0] = 1;
    if (salvageType != -1)
        enabled[1] = 1;
    else
        enabled[1] = 0;
    if (salvageCredits > 0)
        enabled[2] = 1;
    else
        enabled[2] = 0;
    if (salvageAmmoType != -1)
        enabled[3] = 1;
    else
        enabled[3] = 0;
    if (salvageFuelQty > 0)
        enabled[4] = 1;
    else
        enabled[4] = 0;
    if (captureOdds > 0)
        enabled[5] = 1;
    else
        enabled[5] = 0;
    drawnButton = -1;
    for (i = 0; i <= kPlunderButtons - 1; i++) {
        if (enabled[i] != 0 && PtInRect(where, &box[i]) != 0)
            drawnButton = i;
    }
    downButton = drawnButton;
    if (drawnButton != -1) {
        DrawPlunderButtons(drawnButton);
        while (StillDown()) {
            BusyIdle();
            GetMouse(&mouse);
            over = -1;
            for (i = 0; i <= kPlunderButtons - 1; i++) {
                if (enabled[i] != 0 && PtInRect(mouse, &box[i]) != 0)
                    over = i;
            }
            if (over != drawnButton && over != downButton)
                over = -1;
            if (over != drawnButton) {
                DrawPlunderButtons(over);
            }
            drawnButton = over;
        }
    }
    return drawnButton;
}

// i386 0x00027109 ppc 0x0002b784
void DrawPlunderButtons(short hilited)
{
    short i;
    Rect box[kPlunderButtons];
    short itemType;
    Handle item;
    Boolean enabled[kPlunderButtons];

    for (i = 0; i <= 3; i++)
        GetDialogItem(plunderDialog, i + 1, &itemType, &item, &box[i]);
    for (i = 4; i <= kPlunderButtons - 1; i++)
        GetDialogItem(plunderDialog, i + 2, &itemType, &item, &box[i]);
    plunderButtonTable[0] = kAbortButtonLabel;
    plunderButtonTable[1] = kPlunderCargoButtonLabel;
    plunderButtonTable[2] = kCreditsButtonLabel;
    plunderButtonTable[3] = kAmmoButtonLabel;
    plunderButtonTable[4] = kEnergyButtonLabel;
    plunderButtonTable[5] = kCaptureShipButtonLabel;
    enabled[0] = 1;
    if (salvageType != -1)
        enabled[1] = 1;
    else
        enabled[1] = 0;
    if (salvageCredits > 0)
        enabled[2] = 1;
    else
        enabled[2] = 0;
    if (salvageAmmoType != -1)
        enabled[3] = 1;
    else
        enabled[3] = 0;
    if (salvageFuelQty > 0)
        enabled[4] = 1;
    else
        enabled[4] = 0;
    if (captureOdds > 0)
        enabled[5] = 1;
    else
        enabled[5] = 0;
    ForeColor(blackColor);
    for (i = 0; i <= kPlunderButtons - 1; i++) {
        if (enabled[i] != 0) {
            if (i == hilited)
                DrawButton(GetDialogPort(plunderDialog), &box[i],
                           buttonLabel[plunderButtonTable[i]], 0, 1, 0);
            else
                DrawButton(GetDialogPort(plunderDialog), &box[i],
                           buttonLabel[plunderButtonTable[i]], 0, 0, 0);
        } else
            DrawButton(GetDialogPort(plunderDialog), &box[i],
                       buttonLabel[plunderButtonTable[i]], kButtonDim, 0, 0);
    }
}

// i386 0x00026fd5 ppc 0x0002b644
short TrackBarButtons(Point where)
{
    short i;
    short drawnButton;
    short downButton;
    short overButton;
    Rect box[kBarButtons];
    short itemType;
    Handle item;
    Point mouse;

    ForeColor(blackColor);
    for (i = 0; i <= kBarButtons - 1; i++)
        GetDialogItem(barDialog, i + 1, &itemType, &item, (Rect *)&box + i);
    drawnButton = -1;
    for (i = 0; i <= kBarButtons - 1; i++) {
        if (PtInRect(where, &box[i]) != 0)
            drawnButton = i;
    }
    downButton = drawnButton;
    if (drawnButton != -1) {
        DrawBarButtons(drawnButton);
        while (StillDown()) {
            BusyIdle();
            GetMouse(&mouse);
            overButton = -1;
            for (i = 0; i <= kBarButtons - 1; i++) {
                if (PtInRect(mouse, &box[i]) != 0)
                    overButton = i;
            }
            if (overButton != drawnButton && overButton != downButton)
                overButton = -1;
            if (overButton != drawnButton) {
                DrawBarButtons(overButton);
            }
            drawnButton = overButton;
        }
    }
    return drawnButton;
}

// i386 0x00026e1d ppc 0x0002b4d0
void DrawBarButtons(short hilited)
{
    short i;
    Rect box[kBarButtons];
    short itemType;
    Handle item;
    Boolean enabled[kBarButtons];

    for (i = 0; i <= kBarButtons - 1; i++)
        GetDialogItem(barDialog, i + 1, &itemType, &item, &box[i]);
    enabled[0] = 1;
    enabled[1] = 1;
    enabled[2] = 1;
    enabled[3] = 0;
    enabled[4] = CanHireEscorts();
    enabled[5] = 0;
    barButtonTable[0] = kLeaveButtonLabel;
    barButtonTable[1] = kGambleButtonLabel;
    barButtonTable[2] = kHolovidButtonLabel;
    barButtonTable[4] = kHireEscortButtonLabel;
    ForeColor(blackColor);
    for (i = 0; i < kBarButtons; i++) {
        if (enabled[i] != 0) {
            if (i == hilited)
                DrawButton(GetDialogPort(barDialog), &box[i], buttonLabel[barButtonTable[i]], 0, 1, 0);
            else
                DrawButton(GetDialogPort(barDialog), &box[i], buttonLabel[barButtonTable[i]], 0, 0, 0);
        } else
            DrawButton(GetDialogPort(barDialog), &box[i],
                       buttonLabel[barButtonTable[i]], kButtonDim, 0, 0);
    }
}

/* unused */
// i386 0x00026d7a ppc 0x0002b428
Boolean TrackOkButton(Rect box)
{
    Point mouse;
    Boolean inside;
    Boolean nowInside;

    GetMouse(&mouse);
    inside = PtInRect(mouse, &box) != 0;
    DrawOkButton(box, inside);
    while (StillDown()) {
        BusyIdle();
        GetMouse(&mouse);
        nowInside = PtInRect(mouse, &box) != 0;
        if (nowInside != inside)
            DrawOkButton(box, nowInside);
        inside = nowInside;
    }
    return inside;
}

// i386 0x00026d06 ppc 0x0002b3b0
void DrawOkButton(Rect box, Boolean hilited)
{
    CGrafPtr port;

    GetPort((GrafPtr *)&port);
    if (hilited)
        DrawButton(port, &box, buttonLabel[kOkButtonLabel], 0, 1, 0);
    else
        DrawButton(port, &box, buttonLabel[kOkButtonLabel], 0, 0, 0);
}

// i386 0x00026bb0 ppc 0x0002b25c
short TrackTextButtons(Point where)
{
    short i;
    short drawnButton;
    short downButton;
    short overButton;
    Rect box[kTextButtons];
    short itemType;
    Handle item;
    Point mouse;

    ForeColor(blackColor);
    GetDialogItem(textDialog, kTextOkItem, &itemType, &item, &box[0]);
    GetDialogItem(textDialog, kTextScrollUpItem, &itemType, &item, &box[1]);
    GetDialogItem(textDialog, kTextScrollDownItem, &itemType, &item, &box[2]);
    drawnButton = -1;
    for (i = 0; i < kTextButtons; i++) {
        if (PtInRect(where, &box[i]) != 0)
            drawnButton = i;
    }
    downButton = drawnButton;
    if (drawnButton != -1) {
        DrawTextButtons(drawnButton);
        while (StillDown()) {
            BusyIdle();
            GetMouse(&mouse);
            overButton = -1;
            for (i = 0; i < kTextButtons; i++) {
                if (PtInRect(mouse, &box[i]) != 0)
                    overButton = i;
            }
            if (overButton != drawnButton && overButton != downButton)
                overButton = -1;
            if (overButton != drawnButton) {
                DrawTextButtons(overButton);
            }
            drawnButton = overButton;
        }
    }
    return drawnButton;
}

// i386 0x000269ea ppc 0x0002b090
void DrawTextButtons(short hilited)
{
    short i;
    Rect box[kTextButtons];
    short itemType;
    Handle item;
    short dimmed[kTextButtons];

    GetDialogItem(textDialog, kTextOkItem, &itemType, &item, &box[0]);
    GetDialogItem(textDialog, kTextScrollUpItem, &itemType, &item, &box[1]);
    GetDialogItem(textDialog, kTextScrollDownItem, &itemType, &item, &box[2]);
    textButtonTable[0] = kOkButtonLabel;
    textButtonTable[1] = kScrollUpButtonLabel;
    textButtonTable[2] = kScrollDownButtonLabel;
    dimmed[0] = 0;
    if (canScrollTextUp != 0 || canScrollTextDown != 0) {
        if (canScrollTextUp != 0)
            dimmed[1] = 0;
        else
            dimmed[1] = kButtonDim;
        if (canScrollTextDown != 0)
            dimmed[2] = 0;
        else
            dimmed[2] = kButtonDim;
    } else {
        dimmed[1] = kButtonDisabled;
        dimmed[2] = kButtonDisabled;
    }
    ForeColor(blackColor);
    for (i = 0; i < kTextButtons; i++) {
        if (hilited == i)
            DrawButton(GetDialogPort(textDialog), &box[i],
                       buttonLabel[textButtonTable[i]], dimmed[i], 1, 0);
        else
            DrawButton(GetDialogPort(textDialog), &box[i],
                       buttonLabel[textButtonTable[i]], dimmed[i], 0, 0);
    }
}

// i386 0x00026617 ppc 0x0002acc4
void DrawRaceButtons(short hilited)
{
    short i;
    PicHandle pic;
    short dimmed[kRaceButtons];
    short itemType;
    Handle item;
    Rect box[kRaceButtons];

    for (i = 0; i <= 1; i++) {
        GetDialogItem(raceDialog, i + 1, &itemType, &item, &box[i]);
        dimmed[i] = 0;
    }
    if (raceWinner == -1 && raceCount == 0)
        raceButtonTable[0] = kCancelButtonLabel;
    else
        raceButtonTable[0] = kDoneButtonLabel;
    raceButtonTable[1] = kHelpButtonLabel;
    for (i = 0; i < kRacers; i++) {
        GetDialogItem(raceDialog, i + kRaceRunnerItem, &itemType, &item, &box[i + 2]);
        dimmed[i + 2] = kButtonPicture;
        raceButtonTable[i + 2] = 0;
    }
    for (i = 0; i < kRaceButtons; i++) {
        if (dimmed[i] == kButtonPicture) {
            if (raceWinner == i - 2)
                pic = raceButtonPic[i - 2][2];
            else if (raceWinner != -1)
                pic = raceButtonPic[i - 2][3];
            else if (hilited == i)
                pic = raceButtonPic[i - 2][1];
            else
                pic = raceButtonPic[i - 2][0];
        } else {
            pic = NULL;
        }
        if (hilited == i)
            DrawButton(GetDialogPort(raceDialog), &box[i],
                       buttonLabel[raceButtonTable[i]], dimmed[i], 1, pic);
        else
            DrawButton(GetDialogPort(raceDialog), &box[i],
                       buttonLabel[raceButtonTable[i]], dimmed[i], 0, pic);
    }
}

// i386 0x0002689d ppc 0x0002af18
short TrackRaceButtons(Point where)
{
    short drawnButton;
    short downButton;
    short i;
    short over;
    Rect box[kRaceButtons];
    short itemType;
    Handle item;
    Point mouse;

    for (i = 0; i <= 1; i++)
        GetDialogItem(raceDialog, i + 1, &itemType, &item, (Rect *)&box + i);
    for (i = 0; i < kRacers; i++)
        GetDialogItem(raceDialog, i + kRaceRunnerItem, &itemType, &item, &box[i + 2]);
    drawnButton = -1;
    for (i = 0; i < kRaceButtons; i++) {
        if (PtInRect(where, &box[i]) != 0) {
            drawnButton = i;
            break;
        }
    }
    downButton = drawnButton;
    if (drawnButton != -1) {
        DrawRaceButtons(drawnButton);
        while (StillDown()) {
            BusyIdle();
            GetMouse(&mouse);
            over = -1;
            for (i = 0; i < kRaceButtons; i++) {
                if (PtInRect(mouse, &box[i]) != 0) {
                    over = i;
                    break;
                }
            }
            if (over != drawnButton && over != downButton)
                over = -1;
            if (over != drawnButton) {
                DrawRaceButtons(over);
            }
            drawnButton = over;
        }
    }
    return drawnButton;
}

// i386 0x00025aa1 ppc 0x0002a1e0
void InitButtons(void)
{
    PicHandle buttonPic[kButtonPieceCount];
    PicHandle buttonMaskPic[kButtonPieceCount];
    Rect bounds;
    short n;

    for (n = 0; n < kButtonPieceCount; n++) {
        buttonPic[n] = GetPicture(n + kButtonPictID);
        buttonMaskPic[n] = GetPicture(n + kButtonMaskPictID);
        if (buttonPic[n] != NULL) {
            QDGetPictureBounds(buttonPic[n], &buttonPieceRect[n]);
            OffsetRect(&buttonPieceRect[n], -buttonPieceRect[n].left, -buttonPieceRect[n].top);
        } else {
            SetRect(&buttonPieceRect[n], 0, 0, 12, 24);
        }
    }
    OffsetRect(&buttonPieceRect[1], buttonPieceRect[0].right, 0);
    OffsetRect(&buttonPieceRect[2], buttonPieceRect[1].right, 0);
    OffsetRect(&buttonPieceRect[3], 0, buttonPieceRect[0].bottom);
    OffsetRect(&buttonPieceRect[4], buttonPieceRect[3].right, buttonPieceRect[0].bottom);
    OffsetRect(&buttonPieceRect[5], buttonPieceRect[4].right, buttonPieceRect[0].bottom);
    OffsetRect(&buttonPieceRect[6], 0, buttonPieceRect[3].bottom);
    OffsetRect(&buttonPieceRect[7], buttonPieceRect[6].right, buttonPieceRect[3].bottom);
    OffsetRect(&buttonPieceRect[8], buttonPieceRect[7].right, buttonPieceRect[3].bottom);
    bounds.left = bounds.top = 0;
    bounds.right = (buttonPieceRect[2].right > buttonPieceRect[5].right) ?
                    buttonPieceRect[2].right : buttonPieceRect[5].right;
    bounds.right = (bounds.right > buttonPieceRect[8].right) ?
                    bounds.right : buttonPieceRect[8].right;
    bounds.bottom = (buttonPieceRect[6].bottom > buttonPieceRect[7].bottom) ?
                     buttonPieceRect[6].bottom : buttonPieceRect[7].bottom;
    bounds.bottom = (bounds.bottom > buttonPieceRect[8].bottom) ?
                     bounds.bottom : buttonPieceRect[8].bottom;
    CreateGWorldContainer(&buttonImagePort, GetMainDevice(), gSpriteWorld->pixelDepth, &bounds);
    CreateGWorldContainer(&buttonMaskPort, GetMainDevice(), 1, &bounds);
    SetGWorldContainer(&buttonImagePort);
    ForeColor(blackColor);
    for (n = 0; n < kButtonPieceCount; n++) {
        PaintRect(&buttonPieceRect[n]);
        if (buttonPic[n] != NULL)
            DrawPicHandle(buttonPic[n], &buttonPieceRect[n]);
    }
    UnsetGWorldContainer(&buttonImagePort);
    SetGWorldContainer(&buttonMaskPort);
    ForeColor(blackColor);
    for (n = 0; n < kButtonPieceCount; n++) {
        PaintRect(&buttonPieceRect[n]);
        if (buttonMaskPic[n] != NULL)
            DrawPicHandle(buttonMaskPic[n], &buttonPieceRect[n]);
    }
    UnsetGWorldContainer(&buttonMaskPort);
    for (n = 0; n < kButtonPieceCount; n++) {
        if (buttonPic[n] != NULL)
            ReleaseResource((Handle)buttonPic[n]);
        if (buttonMaskPic[n] != NULL)
            ReleaseResource((Handle)buttonMaskPic[n]);
    }
    for (n = 0; n < kButtonLabelCount; n++)
        GetIndString(buttonLabel[n], kButtonStrList, n + 1);
    buttonColor[0].red = buttonColor[0].green = buttonColor[0].blue = 0xffff;
    buttonColor[1].red = buttonColor[1].green = buttonColor[1].blue = 0x8000;
    buttonColor[2].red = buttonColor[2].green = buttonColor[2].blue = 0x8000;
    SetRect(&bounds, 0, 0, 200, 50);
    CreateGWorldContainer(&buttonPort, GetMainDevice(), gSpriteWorld->pixelDepth, &bounds);
}

// i386 0x00025e67 ppc 0x0002a55c
void DisposeButtons(void)
{
    if (buttonPort.world != NULL)
        DisposeGWorldContainer(&buttonPort);
    if (buttonImagePort.world != NULL)
        DisposeGWorldContainer(&buttonImagePort);
    if (buttonMaskPort.world != NULL)
        DisposeGWorldContainer(&buttonMaskPort);
}

/* the labels that are drawn as a sign */
#define kGlyphUp    '^'
#define kGlyphDown  '&'
#define kGlyphPlus  '+'
#define kGlyphMinus '-'
// i386 0x00025ea8 ppc 0x0002a5dc
void DrawButton(CGrafPtr port, Rect *bounds, unsigned char *label,
                short state, short selected, PicHandle pic)
{
    Rect piece;
    Rect mid;
    Rect box;
    CGrafPtr savedPort;
    short mode;
    short size;

    if (state == 0) {
        if (selected == 0)
            mode = 0;
        else
            mode = 1;
    } else
        mode = 2;
    GetPort((GrafPtr *)&savedPort);
    if (state == kButtonPicture) {
        SetPort(loadPort.world);
        ForeColor(blackColor);
        DrawPicHandle(pic, bounds);
        SetPort(savedPort);
        ForeColor(blackColor);
        CopyBits(GetPortBitMapForCopyBits(loadPort.world), GetPortBitMapForCopyBits(savedPort),
                 bounds, bounds, srcCopy, GetPortVisRgn(port));
    } else {
        SetPort(buttonPort.world);
        ForeColor(blackColor);
        mid = box = *bounds;
        OffsetRect(&box, -box.left, -box.top);
        OffsetRect(&mid, -mid.left, -mid.top);
        CopyBits(GetPortBitMapForCopyBits(loadPort.world), GetPortBitMapForCopyBits(buttonPort.world),
                 bounds, &box, srcCopy, NULL);
        if (state == 0 || state == kButtonDim) {
            piece = buttonPieceRect[mode * 3];
            OffsetRect(&piece, -piece.left, -piece.top);
            OffsetRect(&piece, box.left, box.top);
            piece.bottom = box.bottom;
            CopyMask(GetPortBitMapForCopyBits(buttonImagePort.world), GetPortBitMapForCopyBits(buttonMaskPort.world),
                     GetPortBitMapForCopyBits(buttonPort.world), &buttonPieceRect[mode * 3],
                     &buttonPieceRect[mode * 3], &piece);
            mid.left = piece.right;
            piece = buttonPieceRect[mode * 3 + 2];
            OffsetRect(&piece, -piece.left, -piece.top);
            OffsetRect(&piece, box.right - piece.right, box.top);
            piece.bottom = box.bottom;
            CopyMask(GetPortBitMapForCopyBits(buttonImagePort.world), GetPortBitMapForCopyBits(buttonMaskPort.world),
                     GetPortBitMapForCopyBits(buttonPort.world), &buttonPieceRect[mode * 3 + 2],
                     &buttonPieceRect[mode * 3 + 2], &piece);
            mid.right = piece.left;
            CopyBits(GetPortBitMapForCopyBits(buttonImagePort.world), GetPortBitMapForCopyBits(buttonPort.world),
                     &buttonPieceRect[mode * 3 + 1], &mid, srcCopy, NULL);
            RGBForeColor(&buttonColor[mode]);
            if (label[1] == kGlyphUp) {
                size = (box.bottom - box.top) / 10;
                PenSize(2, 2);
                MoveTo((box.left + box.right) / 2, (box.bottom + box.top) / 2 - size);
                Line(size * -2, size * 2);
                MoveTo((box.left + box.right) / 2, (box.bottom + box.top) / 2 - size);
                Line(size * 2, size * 2);
                PenSize(1, 1);
            } else if (label[1] == kGlyphDown) {
                size = (box.bottom - box.top) / 10;
                PenSize(2, 2);
                MoveTo((box.left + box.right) / 2, (box.bottom + box.top) / 2 + size);
                Line(size * -2, size * -2);
                MoveTo((box.left + box.right) / 2, (box.bottom + box.top) / 2 + size);
                Line(size * 2, size * -2);
                PenSize(1, 1);
            } else if (label[1] == kGlyphPlus) {
                size = (box.bottom - box.top) / 8;
                PenSize(2, 2);
                MoveTo((box.left + box.right) / 2 - size, (box.bottom + box.top) / 2);
                Line(size * 2, 0);
                MoveTo((box.left + box.right) / 2, (box.bottom + box.top) / 2 - size);
                Line(0, size * 2);
                PenSize(1, 1);
            } else if (label[1] == kGlyphMinus) {
                size = (box.bottom - box.top) / 9;
                PenSize(2, 2);
                MoveTo((box.left + box.right) / 2 - size, (box.bottom + box.top) / 2);
                Line(size * 2, 0);
                PenSize(1, 1);
            } else {
                TextFont(buttonFontID);
                TextSize(buttonFontSize);
                MoveTo((box.left + box.right) / 2 - StringWidth(label) / 2,
                       (box.top + box.bottom) / 2 + 5);
                DrawString(label);
            }
        }
        SetPort(savedPort);
        ForeColor(blackColor);
        CopyBits(GetPortBitMapForCopyBits(buttonPort.world), GetPortBitMapForCopyBits(savedPort),
                 &box, bounds, srcCopy, GetPortVisRgn(port));
    }
}
