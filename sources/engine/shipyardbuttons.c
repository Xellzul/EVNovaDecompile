// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* the buttons of the map, the shipyard and the outfitter: Draw and Track for each */
#include "macport.h"
#include "gameconst.h"
#include "dialogs.h"
#include "game.h"
#include "player.h"
#include "stellar.h"
#include "burger.h"
#include "gametypes.h"

#define kGridPageCells 20    /* items on one page */
#define kGridScrollStep 4    /* items in a row */

/* button slots: the index into a dialog's Rects */
#define kMapDoneButton 0
#define kMapZoomOutButton 1
#define kMapZoomInButton 2
#define kMapClearRouteButton 3
#define kMapBordersButton 4
#define kMapSearchButton 5
#define kShipyardDoneButton 0
#define kShipyardBuyButton 1
#define kShipyardInfoButton 2
#define kShipyardUpButton 3
#define kShipyardDownButton 4
#define kOutfitDoneButton 0
#define kOutfitBuyButton 1
#define kOutfitSellButton 2
#define kOutfitUpButton 3
#define kOutfitDownButton 4

// FUNCTION: EVNOVA 0x0049eef0
// MAC: _TrackMapButtons i386 0x0002aafa ppc 0x0002f048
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
    GetDialogItemRect(mapDialog, kItemAccept, &itemType, &item, &box[kMapDoneButton]);
    GetDialogItemRect(mapDialog, kMapZoomOutItem, &itemType, &item, &box[kMapZoomOutButton]);
    GetDialogItemRect(mapDialog, kMapZoomInItem, &itemType, &item, &box[kMapZoomInButton]);
    GetDialogItemRect(mapDialog, kMapClearRouteItem, &itemType, &item, &box[kMapClearRouteButton]);
    GetDialogItemRect(mapDialog, kMapBordersItem, &itemType, &item, &box[kMapBordersButton]);
    GetDialogItemRect(mapDialog, kMapSearchItem, &itemType, &item, &box[kMapSearchButton]);
    drawnButton = -1;
    if (PtInRectPoint(where, &box[kMapDoneButton]) != 0)
        drawnButton = kMapDoneButton;
    if (PtInRectPoint(where, &box[kMapZoomOutButton]) != 0 && canZoomOut != 0)
        drawnButton = kMapZoomOutButton;
    if (PtInRectPoint(where, &box[kMapZoomInButton]) != 0 && canZoomIn != 0)
        drawnButton = kMapZoomInButton;
    if (PtInRectPoint(where, &box[kMapClearRouteButton]) != 0 && showClearRouteButton != 0)
        drawnButton = kMapClearRouteButton;
    if (PtInRectPoint(where, &box[kMapBordersButton]) != 0)
        drawnButton = kMapBordersButton;
    if (PtInRectPoint(where, &box[kMapSearchButton]) != 0)
        drawnButton = kMapSearchButton;
    downButton = drawnButton;
    if (drawnButton != -1) {
        DrawMapButtons(drawnButton);
        UpdateDialogWindow(0);
        while (StillDown()) {
            BusyIdle();
            GetMouse(&mouse);
            overButton = -1;
            if (PtInRectPoint(mouse, &box[kMapDoneButton]) != 0)
                overButton = kMapDoneButton;
            if (PtInRectPoint(mouse, &box[kMapZoomOutButton]) != 0 && canZoomOut != 0)
                overButton = kMapZoomOutButton;
            if (PtInRectPoint(mouse, &box[kMapZoomInButton]) != 0 && canZoomIn != 0)
                overButton = kMapZoomInButton;
            if (PtInRectPoint(mouse, &box[kMapClearRouteButton]) != 0 && showClearRouteButton != 0)
                overButton = kMapClearRouteButton;
            if (PtInRectPoint(mouse, &box[kMapBordersButton]) != 0)
                overButton = kMapBordersButton;
            if (PtInRectPoint(mouse, &box[kMapSearchButton]) != 0)
                overButton = kMapSearchButton;
            if (overButton != drawnButton && overButton != downButton)
                overButton = -1;
            if (overButton != drawnButton) {
                DrawMapButtons(overButton);
                UpdateDialogWindow(0);
            }
            drawnButton = overButton;
        }
    }
    return drawnButton;
}

// FUNCTION: EVNOVA 0x0049f1f0
// MAC: _DrawMapButtons i386 0x0002a86e ppc 0x0002ee28
void DrawMapButtons(short hilited)
{
    short i;
    Rect box[kMapButtons];
    short itemType;
    Handle item;
    Boolean enabled[kMapButtons];

    ForeColor(blackColor);
    GetDialogItemRect(mapDialog, kItemAccept, &itemType, &item, &box[kMapDoneButton]);
    GetDialogItemRect(mapDialog, kMapZoomOutItem, &itemType, &item, &box[kMapZoomOutButton]);
    GetDialogItemRect(mapDialog, kMapZoomInItem, &itemType, &item, &box[kMapZoomInButton]);
    GetDialogItemRect(mapDialog, kMapClearRouteItem, &itemType, &item, &box[kMapClearRouteButton]);
    GetDialogItemRect(mapDialog, kMapBordersItem, &itemType, &item, &box[kMapBordersButton]);
    GetDialogItemRect(mapDialog, kMapSearchItem, &itemType, &item, &box[kMapSearchButton]);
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

// FUNCTION: EVNOVA 0x0049f3f0
// MAC: _TrackShipyardButtons i386 0x0002a54e ppc 0x0002eb08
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
    GetDialogItemRect(shipyardDialog, kShipyardDoneItem, &itemType, &item, &box[kShipyardDoneButton]);
    GetDialogItemRect(shipyardDialog, kShipyardBuyItem, &itemType, &item, &box[kShipyardBuyButton]);
    GetDialogItemRect(shipyardDialog, kShipyardShipInfoItem, &itemType, &item, &box[kShipyardInfoButton]);
    GetDialogItemRect(shipyardDialog, kShipyardScrollUpItem, &itemType, &item, &box[kShipyardUpButton]);
    GetDialogItemRect(shipyardDialog, kShipyardScrollDownItem, &itemType, &item, &box[kShipyardDownButton]);
    drawnButton = -1;
    if (PtInRectPoint(where, &box[kShipyardBuyButton]) != 0 && canBuy != 0)
        drawnButton = kShipyardBuyButton;
    if (PtInRectPoint(where, &box[kShipyardDoneButton]) != 0)
        drawnButton = kShipyardDoneButton;
    if (PtInRectPoint(where, &box[kShipyardInfoButton]) != 0 && selShipyardItem != -1)
        drawnButton = kShipyardInfoButton;
    if (PtInRectPoint(where, &box[kShipyardUpButton]) != 0
            && shipyardScroll >= kGridScrollStep)
        drawnButton = kShipyardUpButton;
    if (PtInRectPoint(where, &box[kShipyardDownButton]) != 0) {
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
        UpdateDialogWindow(0);
        while (StillDown()) {
            BusyIdle();
            GetMouse(&mouse);
            overButton = -1;
            if (PtInRectPoint(mouse, &box[kShipyardBuyButton]) != 0 && canBuy != 0)
                overButton = kShipyardBuyButton;
            if (PtInRectPoint(mouse, &box[kShipyardDoneButton]) != 0)
                overButton = kShipyardDoneButton;
            if (PtInRectPoint(mouse, &box[kShipyardInfoButton]) != 0 && selShipyardItem != -1)
                overButton = kShipyardInfoButton;
            if (PtInRectPoint(mouse, &box[kShipyardUpButton]) != 0
                    && shipyardScroll >= kGridScrollStep)
                overButton = kShipyardUpButton;
            if (PtInRectPoint(mouse, &box[kShipyardDownButton]) != 0) {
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
                UpdateDialogWindow(0);
            }
            drawnButton = overButton;
        }
    }
    return drawnButton;
}

// FUNCTION: EVNOVA 0x0049f6f0
// MAC: _DrawShipyardButtons i386 0x0002a2e2 ppc 0x0002e8b8
void DrawShipyardButtons(short hilited)
{
    short i;
    Rect box[kShipyardButtons];
    short itemType;
    Handle item;
    Boolean enabled[kShipyardButtons];
    short count;

    GetDialogItemRect(shipyardDialog, kShipyardDoneItem, &itemType, &item, &box[kShipyardDoneButton]);
    GetDialogItemRect(shipyardDialog, kShipyardBuyItem, &itemType, &item, &box[kShipyardBuyButton]);
    GetDialogItemRect(shipyardDialog, kShipyardShipInfoItem, &itemType, &item, &box[kShipyardInfoButton]);
    GetDialogItemRect(shipyardDialog, kShipyardScrollUpItem, &itemType, &item, &box[kShipyardUpButton]);
    GetDialogItemRect(shipyardDialog, kShipyardScrollDownItem, &itemType, &item, &box[kShipyardDownButton]);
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

// FUNCTION: EVNOVA 0x0049f8f0
// MAC: _TrackOutfitButtons i386 0x0002a029 ppc 0x0002e628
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
    GetDialogItemRect(outfitDialog, kOutfitDoneItem, &itemType, &item, &box[kOutfitDoneButton]);
    GetDialogItemRect(outfitDialog, kOutfitBuyItem, &itemType, &item, &box[kOutfitBuyButton]);
    GetDialogItemRect(outfitDialog, kOutfitSellItem, &itemType, &item, &box[kOutfitSellButton]);
    GetDialogItemRect(outfitDialog, kOutfitScrollUpItem, &itemType, &item, &box[kOutfitUpButton]);
    GetDialogItemRect(outfitDialog, kOutfitScrollDownItem, &itemType, &item, &box[kOutfitDownButton]);
    drawnButton = -1;
    if (PtInRectPoint(where, &box[kOutfitDoneButton]) != 0)
        drawnButton = kOutfitDoneButton;
    if (PtInRectPoint(where, &box[kOutfitBuyButton]) != 0)
        drawnButton = kOutfitBuyButton;
    if (PtInRectPoint(where, &box[kOutfitSellButton]) != 0)
        drawnButton = kOutfitSellButton;
    if (PtInRectPoint(where, &box[kOutfitUpButton]) != 0)
        drawnButton = kOutfitUpButton;
    if (PtInRectPoint(where, &box[kOutfitDownButton]) != 0)
        drawnButton = kOutfitDownButton;
    downButton = drawnButton;
    if (drawnButton != -1) {
        DrawOutfitButtons(drawnButton);
        UpdateDialogWindow(0);
        while (StillDown()) {
            BusyIdle();
            GetMouse(&mouse);
            overButton = -1;
            if (PtInRectPoint(mouse, &box[kOutfitDoneButton]) != 0)
                overButton = kOutfitDoneButton;
            if (PtInRectPoint(mouse, &box[kOutfitBuyButton]) != 0 && canBuy != 0)
                overButton = kOutfitBuyButton;
            if (PtInRectPoint(mouse, &box[kOutfitSellButton]) != 0 && canSell != 0)
                overButton = kOutfitSellButton;
            if (PtInRectPoint(mouse, &box[kOutfitUpButton]) != 0
                    && outfitScroll >= kGridScrollStep)
                overButton = kOutfitUpButton;
            if (PtInRectPoint(mouse, &box[kOutfitDownButton]) != 0) {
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
                UpdateDialogWindow(0);
            }
            drawnButton = overButton;
        }
    }
    return drawnButton;
}

// FUNCTION: EVNOVA 0x0049fbb0
// MAC: _DrawOutfitButtons i386 0x00029d6a ppc 0x0002e398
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
    GetDialogItemRect(outfitDialog, kOutfitDoneItem, &itemType, &item, &box[kOutfitDoneButton]);
    GetDialogItemRect(outfitDialog, kOutfitBuyItem, &itemType, &item, &box[kOutfitBuyButton]);
    GetDialogItemRect(outfitDialog, kOutfitSellItem, &itemType, &item, &box[kOutfitSellButton]);
    GetDialogItemRect(outfitDialog, kOutfitScrollUpItem, &itemType, &item, &box[kOutfitUpButton]);
    GetDialogItemRect(outfitDialog, kOutfitScrollDownItem, &itemType, &item, &box[kOutfitDownButton]);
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
