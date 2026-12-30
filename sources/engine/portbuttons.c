// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* a disabled button is drawn with kButtonDisabled, the selected one with the hilite flag */
#include <stddef.h>

#include "macport.h"
#include "shipobj.h"
#include "resources.h"
#include "gameconst.h"
#include "dialogs.h"
#include "game.h"
#include "ships.h"
#include "gametypes.h"
#include "stellar.h"


/* button slots: the index into the spaceport's Rect array */
#define kPortLeaveButton 0
#define kPortRefuelButton 1
#define kPortTradeButton 2
#define kPortOutfitButton 3
#define kPortShipyardButton 4
#define kPortMissionsButton 5
#define kPortBarButton 6

// FUNCTION: EVNOVA 0x0049fe10
// MAC: _TrackPlanetButtons i386 0x0002996f ppc 0x0002df5c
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
    GetDialogItemRect(portDialog, kPortLeaveItem, &itemType, &item, &box[kPortLeaveButton]);
    GetDialogItemRect(portDialog, kPortRefuelItem, &itemType, &item, &box[kPortRefuelButton]);
    GetDialogItemRect(portDialog, kPortTradeItem, &itemType, &item, &box[kPortTradeButton]);
    GetDialogItemRect(portDialog, kPortOutfitItem, &itemType, &item, &box[kPortOutfitButton]);
    GetDialogItemRect(portDialog, kPortShipyardItem, &itemType, &item, &box[kPortShipyardButton]);
    GetDialogItemRect(portDialog, kPortMissionsItem, &itemType, &item, &box[kPortMissionsButton]);
    GetDialogItemRect(portDialog, kPortBarItem, &itemType, &item, &box[kPortBarButton]);

    uninhabited = (dockedPort->flags & kSpobUninhabited);
    hit = -1;
    for (i = 0; i <= kPortButtons - 1; i++) {
        if (PtInRectPoint(where, &box[i])) {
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
        UpdateDialogWindow(0);
        while (StillDown()) {
            BusyIdle();
            GetMouse(&pt);
            over = -1;
            if (PtInRectPoint(pt, &box[kPortLeaveButton]))
                over = kPortLeaveButton;
            if (PtInRectPoint(pt, &box[kPortRefuelButton]) && !uninhabited
                && shipData->credits > 0
                && shipData->fuel < ShipFuelCapacity(shipData))
                over = kPortRefuelButton;
            if (PtInRectPoint(pt, &box[kPortTradeButton])
                && (dockedPort->flags & kSpobTradeCenter) != 0)
                over = kPortTradeButton;
            if (PtInRectPoint(pt, &box[kPortOutfitButton])
                && (dockedPort->flags & kSpobHasOutfitter) != 0)
                over = kPortOutfitButton;
            if (PtInRectPoint(pt, &box[kPortShipyardButton])
                && (dockedPort->flags & kSpobHasShipyard) != 0)
                over = kPortShipyardButton;
            if (PtInRectPoint(pt, &box[kPortMissionsButton]) && canDoMissions != 0)
                over = kPortMissionsButton;
            if (PtInRectPoint(pt, &box[kPortBarButton])
                && (dockedPort->flags & kSpobHasBar) != 0)
                over = kPortBarButton;
            if (over != hit && over != orig)
                over = -1;
            if (over != hit) {
                DrawPlanetButtons(over);
                UpdateDialogWindow(0);
            }
            hit = over;
        }
    }
    return hit;
}

// FUNCTION: EVNOVA 0x004a0220
// MAC: _DrawPlanetButtons i386 0x0002968d ppc 0x0002dc84
void DrawPlanetButtons(short selected)
{
    Rect box[kPortButtons];
    Boolean live[kPortButtons];
    short itemType;
    Handle item;
    short i;
    Boolean uninhabited;

    ForeColor(blackColor);
    GetDialogItemRect(portDialog, kPortLeaveItem, &itemType, &item, &box[kPortLeaveButton]);
    GetDialogItemRect(portDialog, kPortRefuelItem, &itemType, &item, &box[kPortRefuelButton]);
    GetDialogItemRect(portDialog, kPortTradeItem, &itemType, &item, &box[kPortTradeButton]);
    GetDialogItemRect(portDialog, kPortOutfitItem, &itemType, &item, &box[kPortOutfitButton]);
    GetDialogItemRect(portDialog, kPortShipyardItem, &itemType, &item, &box[kPortShipyardButton]);
    GetDialogItemRect(portDialog, kPortMissionsItem, &itemType, &item, &box[kPortMissionsButton]);
    GetDialogItemRect(portDialog, kPortBarItem, &itemType, &item, &box[kPortBarButton]);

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
