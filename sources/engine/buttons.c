/* the picture buttons that lie over the dialogs' own items */
#include "macport.h"

#include "gametypes.h"
#include "shipobj.h"
#include "resources.h"
#include "ai.h"
#include "dialogs.h"
#include "game.h"
#include "render.h"
#include "burger.h"
#include "missions.h"
#include "ce.h"

#define kButtonPictID         7500
#define kButtonMaskPictID     7600

/* the dialogs' items under the buttons */
#define kCommGreetItem         2       /* where the ship takes no requests */
#define kCommUnusedItem        4
#define kMissionAcceptItem     1
#define kMissionLeaveItem      7
#define kMissionInfoDoneItem   1
#define kMissionInfoAbortItem  5
#define kMissionYesItem        1       /* then No */
#define kMissionOkItem         6
#define kMissionScrollUpItem   9       /* then down */
#define kMissionScrollDownItem 10
#define kHaggleYesItem         1
#define kHaggleNoItem          2
#define kRaceRunnerItem        3       /* the first of four */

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

// FUNCTION: EVNOVA 0x004a04d0
short TrackTradeButtons(Point where)
{
    short drawnButton;
    short downButton;
    short overButton;
    Rect box[kTradeButtons];
    short itemType;
    Handle item;
    Point mouse;

    RGBForeColor(blackColor);
    GetDialogItem(tradeDialog, kTradeDoneItem, &itemType, &item, &box[kTradeDoneButton]);
    GetDialogItem(tradeDialog, kTradeBuyItem, &itemType, &item, &box[kTradeBuyButton]);
    GetDialogItem(tradeDialog, kTradeSellItem, &itemType, &item, &box[kTradeSellButton]);
    drawnButton = -1;
    if (PtInRectPoint(where, &box[kTradeDoneButton]) != 0)
        drawnButton = kTradeDoneButton;
    if (PtInRectPoint(where, &box[kTradeBuyButton]) != 0)
        drawnButton = kTradeBuyButton;
    if (PtInRectPoint(where, &box[kTradeSellButton]) != 0)
        drawnButton = kTradeSellButton;
    downButton = drawnButton;
    if (drawnButton != -1) {
        DrawTradeButtons(drawnButton);
        UpdateDialogWindow(0);
        while (StillDown()) {
            BusyIdle();
            GetMouse(&mouse);
            overButton = -1;
            if (PtInRectPoint(mouse, &box[kTradeDoneButton]) != 0)
                overButton = kTradeDoneButton;
            if (PtInRectPoint(mouse, &box[kTradeBuyButton]) != 0 && CanBuyGoods(selTradeItem))
                overButton = kTradeBuyButton;
            if (PtInRectPoint(mouse, &box[kTradeSellButton]) != 0 && CanSellGoods(selTradeItem))
                overButton = kTradeSellButton;
            if (overButton != drawnButton && overButton != downButton)
                overButton = -1;
            if (overButton != drawnButton) {
                DrawTradeButtons(overButton);
                UpdateDialogWindow(0);
            }
            drawnButton = overButton;
        }
    }
    return drawnButton;
}

// FUNCTION: EVNOVA 0x004a06a0
void DrawTradeButtons(short hilited)
{
    Rect box[kTradeButtons];
    short itemType;
    Handle item;
    Boolean enabled[kTradeButtons];
    short i;

    RGBForeColor(blackColor);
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

// FUNCTION: EVNOVA 0x004a0810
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
        if (PtInRectPoint(where, &box[i]) != 0) {
            drawnButton = i;
            break;
        }
    }
    downButton = drawnButton;
    if (drawnButton != -1) {
        DrawCapAssignButtons(drawnButton);
        UpdateDialogWindow(0);
        while (StillDown()) {
            BusyIdle();
            overButton = -1;
            GetMouse(&mouse);
            for (i = 0; i <= 1; i++) {
                if (PtInRectPoint(mouse, &box[i]) != 0) {
                    overButton = i;
                    break;
                }
            }
            if (overButton != drawnButton && overButton != downButton)
                overButton = -1;
            if (overButton != drawnButton) {
                DrawCapAssignButtons(overButton);
                UpdateDialogWindow(0);
            }
            drawnButton = overButton;
        }
    }
    return drawnButton;
}

// FUNCTION: EVNOVA 0x004a0950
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

// FUNCTION: EVNOVA 0x004a09e0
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
        if (PtInRectPoint(where, &box[i]) != 0) {
            drawnButton = i;
            break;
        }
    }
    downButton = drawnButton;
    if (drawnButton != -1) {
        DrawCommDialogButtons(drawnButton);
        UpdateDialogWindow(0);
        while (StillDown()) {
            BusyIdle();
            overButton = -1;
            GetMouse(&mouse);
            for (i = 0; i <= kCommButtons - 1; i++) {
                if (PtInRectPoint(mouse, &box[i]) != 0) {
                    overButton = i;
                    break;
                }
            }
            if (overButton != drawnButton && overButton != downButton)
                overButton = -1;
            if (overButton != drawnButton) {
                DrawCommDialogButtons(overButton);
                UpdateDialogWindow(0);
            }
            drawnButton = overButton;
        }
    }
    return drawnButton;
}

// FUNCTION: EVNOVA 0x004a0bc0
void DrawCommDialogButtons(short hilited)
{
    Rect box[kCommButtons];
    Boolean hasMission;
    Boolean wontTalk;
    short itemType;
    Handle item;
    short i;
    Boolean enabled[4]; /* only three are used */

    RGBForeColor(blackColor);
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

// FUNCTION: EVNOVA 0x004a0e50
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
        if (PtInRectPoint(where, &box[i]) != 0) {
            drawnButton = i;
            break;
        }
    }
    downButton = drawnButton;
    if (drawnButton != -1) {
        DrawPlanetCommDialogButtons(drawnButton);
        UpdateDialogWindow(0);
        while (StillDown()) {
            BusyIdle();
            overButton = -1;
            GetMouse(&mouse);
            for (i = 0; i <= kStellarCommButtons - 1; i++) {
                if (PtInRectPoint(mouse, &box[i]) != 0) {
                    overButton = i;
                    break;
                }
            }
            if (overButton != drawnButton && overButton != downButton)
                overButton = -1;
            if (overButton != drawnButton) {
                DrawPlanetCommDialogButtons(overButton);
                UpdateDialogWindow(0);
            }
            drawnButton = overButton;
        }
    }
    return drawnButton;
}

// FUNCTION: EVNOVA 0x004a0f90
void DrawPlanetCommDialogButtons(short hilited)
{
    short i;
    Rect box[kStellarCommButtons];
    short itemType;
    Handle item;
    Boolean enabled[kStellarCommButtons];

    RGBForeColor(blackColor);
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
    RGBForeColor(blackColor);
}

// FUNCTION: EVNOVA 0x004a1130
short TrackMissionButtons(Point where)
{
    short drawnButton;
    short downButton;
    short overButton;
    Rect box[2];
    short itemType;
    Handle item;
    Point mouse;

    RGBForeColor(blackColor);
    GetDialogItem(missionDialog, kMissionAcceptItem, &itemType, &item, &box[kMissionAcceptButton]);
    GetDialogItem(missionDialog, kMissionLeaveItem, &itemType, &item, &box[kMissionLeaveButton]);
    drawnButton = -1;
    if (PtInRectPoint(where, &box[kMissionAcceptButton]) != 0 && selMissionListItem != -1)
        drawnButton = kMissionAcceptButton;
    else if (PtInRectPoint(where, &box[kMissionLeaveButton]) != 0)
        drawnButton = kMissionLeaveButton;
    downButton = drawnButton;
    if (drawnButton != -1) {
        DrawMissionButtons(drawnButton);
        UpdateDialogWindow(0);
        while (StillDown()) {
            BusyIdle();
            GetMouse(&mouse);
            overButton = -1;
            if (PtInRectPoint(mouse, &box[kMissionAcceptButton]) != 0 && selMissionListItem != -1)
                overButton = kMissionAcceptButton;
            else if (PtInRectPoint(mouse, &box[kMissionLeaveButton]) != 0)
                overButton = kMissionLeaveButton;
            if (overButton != drawnButton && overButton != downButton)
                overButton = -1;
            if (overButton != drawnButton) {
                DrawMissionButtons(overButton);
                UpdateDialogWindow(0);
            }
            drawnButton = overButton;
        }
    }
    return drawnButton;
}

// FUNCTION: EVNOVA 0x004a1290
void DrawMissionButtons(short hilited)
{
    short i;
    Rect box[2];
    short itemType;
    Handle item;
    Boolean enabled[2];

    RGBForeColor(blackColor);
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

// FUNCTION: EVNOVA 0x004a13c0
short TrackMissionInfoButtons(Point where)
{
    short drawnButton;
    short downButton;
    short overButton;
    Rect box[2];
    short itemType;
    Handle item;
    Point mouse;

    RGBForeColor(blackColor);
    GetDialogItem(missionInfoDialog, kMissionInfoDoneItem, &itemType, &item,
                      &box[kMissionInfoDoneButton]);
    GetDialogItem(missionInfoDialog, kMissionInfoAbortItem, &itemType, &item,
                      &box[kMissionInfoAbortButton]);
    drawnButton = -1;
    if (PtInRectPoint(where, &box[kMissionInfoDoneButton]) != 0)
        drawnButton = kMissionInfoDoneButton;
    if (PtInRectPoint(where, &box[kMissionInfoAbortButton]) != 0 && selMissionListItem != -1)
        drawnButton = kMissionInfoAbortButton;
    downButton = drawnButton;
    if (drawnButton != -1) {
        DrawMissionInfoButtons(drawnButton);
        UpdateDialogWindow(0);
        while (StillDown()) {
            BusyIdle();
            GetMouse(&mouse);
            overButton = -1;
            if (PtInRectPoint(mouse, &box[kMissionInfoDoneButton]) != 0)
                overButton = kMissionInfoDoneButton;
            if (PtInRectPoint(mouse, &box[kMissionInfoAbortButton]) != 0 && selMissionListItem != -1)
                overButton = kMissionInfoAbortButton;
            if (overButton != drawnButton && overButton != downButton)
                overButton = -1;
            if (overButton != drawnButton) {
                DrawMissionInfoButtons(overButton);
                UpdateDialogWindow(0);
            }
            drawnButton = overButton;
        }
    }
    return drawnButton;
}

// FUNCTION: EVNOVA 0x004a1520
void DrawMissionInfoButtons(short hilited)
{
    short i;
    Rect box[2];
    short itemType;
    Handle item;
    Boolean enabled[2];

    RGBForeColor(blackColor);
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

// FUNCTION: EVNOVA 0x004a1670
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

    RGBForeColor(blackColor);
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
        if (PtInRectPoint(where, &box[i]) != 0)
            drawnButton = i;
    }
    downButton = drawnButton;
    if (drawnButton != -1) {
        DrawSingleMissionButtons(drawnButton);
        UpdateDialogWindow(0);
        while (StillDown()) {
            BusyIdle();
            GetMouse(&mouse);
            overButton = -1;
            for (i = 0; i <= kSingleMissionButtons - 1; i++) {
                if (PtInRectPoint(mouse, &box[i]) != 0)
                    overButton = i;
            }
            if (overButton != drawnButton && overButton != downButton)
                overButton = -1;
            if (overButton != drawnButton) {
                DrawSingleMissionButtons(overButton);
                UpdateDialogWindow(0);
            }
            drawnButton = overButton;
        }
    }
    return drawnButton;
}

// FUNCTION: EVNOVA 0x004a1820
void DrawSingleMissionButtons(short hilited)
{
    short itemType;
    short i;
    Handle item;
    Rect box[kSingleMissionButtons];
    short dimmed[kSingleMissionButtons];

    RGBForeColor(blackColor);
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

// FUNCTION: EVNOVA 0x004a1ae0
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

    RGBForeColor(blackColor);
    for (i = 0; i <= 4; i++)
        GetDialogItem(infoDialog, i + 1, &itemType, &item, (Rect *)&box + i);
    GetDialogItem(infoDialog, kInfoJettisonItem, &itemType, &item, &box[5]);
    drawnButton = -1;
    for (i = 0; i <= kPlayerInfoButtonCount - 1; i++) {
        if (PtInRectPoint(where, &box[i]) != 0) {
            drawnButton = i;
            break;
        }
    }
    downButton = drawnButton;
    if (drawnButton != -1) {
        DrawPlayerInfoButtons(page, drawnButton);
        UpdateDialogWindow(0);
        while (StillDown()) {
            BusyIdle();
            GetMouse(&mouse);
            overButton = -1;
            for (i = 0; i <= kPlayerInfoButtonCount - 1; i++) {
                if (PtInRectPoint(mouse, &box[i]) != 0) {
                    overButton = i;
                    break;
                }
            }
            if (overButton != drawnButton && overButton != downButton)
                overButton = -1;
            if (overButton != drawnButton) {
                DrawPlayerInfoButtons(page, overButton);
                UpdateDialogWindow(0);
            }
            drawnButton = overButton;
        }
    }
    return drawnButton;
}

// FUNCTION: EVNOVA 0x004a1c40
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
    RGBForeColor(blackColor);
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

// FUNCTION: EVNOVA 0x004a1d90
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

    RGBForeColor(blackColor);
    for (i = 0; i <= kEscortButtons - 1; i++)
        GetDialogItem(commDialog, i + 1, &itemType, &item, (Rect *)&box + i);
    drawnButton = -1;
    for (i = 0; i <= kEscortButtons - 1; i++) {
        if (PtInRectPoint(where, &box[i]) != 0) {
            drawnButton = i;
            break;
        }
    }
    downButton = drawnButton;
    if (drawnButton != -1) {
        DrawEscortButtons(drawnButton);
        UpdateDialogWindow(0);
        while (StillDown()) {
            BusyIdle();
            GetMouse(&mouse);
            overButton = -1;
            for (i = 0; i <= kEscortButtons - 1; i++) {
                if (PtInRectPoint(mouse, &box[i]) != 0) {
                    overButton = i;
                    break;
                }
            }
            if (overButton != drawnButton && overButton != downButton)
                overButton = -1;
            if (overButton != drawnButton) {
                DrawEscortButtons(overButton);
                UpdateDialogWindow(0);
            }
            drawnButton = overButton;
        }
    }
    return drawnButton;
}

// FUNCTION: EVNOVA 0x004a1ed0
void DrawEscortButtons(short hilited)
{
    short i;
    Rect box[kEscortButtons];
    short itemType;
    Handle item;
    Boolean enabled[kEscortButtons];

    RGBForeColor(blackColor);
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

// FUNCTION: EVNOVA 0x004a2090
short TrackHaggleButtons(Point where)
{
    short drawnButton;
    short downButton;
    short overButton;
    Rect box[2];
    short itemType;
    Handle item;
    Point mouse;

    RGBForeColor(blackColor);
    GetDialogItem(haggleDialog, kHaggleYesItem, &itemType, &item, &box[kHaggleYesButton]);
    GetDialogItem(haggleDialog, kHaggleNoItem, &itemType, &item, &box[kHaggleNoButton]);
    drawnButton = -1;
    if (PtInRectPoint(where, &box[kHaggleYesButton]) != 0)
        drawnButton = kHaggleYesButton;
    if (PtInRectPoint(where, &box[kHaggleNoButton]) != 0)
        drawnButton = kHaggleNoButton;
    downButton = drawnButton;
    if (drawnButton != -1) {
        DrawHaggleButtons(drawnButton);
        UpdateDialogWindow(0);
        while (StillDown()) {
            BusyIdle();
            GetMouse(&mouse);
            overButton = -1;
            if (PtInRectPoint(mouse, &box[kHaggleYesButton]) != 0)
                overButton = kHaggleYesButton;
            if (PtInRectPoint(mouse, &box[kHaggleNoButton]) != 0)
                overButton = kHaggleNoButton;
            if (overButton != drawnButton && overButton != downButton)
                overButton = -1;
            if (overButton != drawnButton) {
                DrawHaggleButtons(overButton);
                UpdateDialogWindow(0);
            }
            drawnButton = overButton;
        }
    }
    return drawnButton;
}

// FUNCTION: EVNOVA 0x004a21e0
void DrawHaggleButtons(short hilited)
{
    short i;
    Rect box[2];
    short itemType;
    Handle item;

    RGBForeColor(blackColor);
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

// FUNCTION: EVNOVA 0x004a22e0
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

    RGBForeColor(blackColor);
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
        if (enabled[i] != 0 && PtInRectPoint(where, &box[i]) != 0)
            drawnButton = i;
    }
    downButton = drawnButton;
    if (drawnButton != -1) {
        DrawPlunderButtons(drawnButton);
        UpdateDialogWindow(0);
        while (StillDown()) {
            BusyIdle();
            GetMouse(&mouse);
            over = -1;
            for (i = 0; i <= kPlunderButtons - 1; i++) {
                if (enabled[i] != 0 && PtInRectPoint(mouse, &box[i]) != 0)
                    over = i;
            }
            if (over != drawnButton && over != downButton)
                over = -1;
            if (over != drawnButton) {
                DrawPlunderButtons(over);
                UpdateDialogWindow(0);
            }
            drawnButton = over;
        }
    }
    return drawnButton;
}

// FUNCTION: EVNOVA 0x004a24e0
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
    RGBForeColor(blackColor);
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

// FUNCTION: EVNOVA 0x004a26e0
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

    RGBForeColor(blackColor);
    for (i = 0; i <= kBarButtons - 1; i++)
        GetDialogItem(barDialog, i + 1, &itemType, &item, (Rect *)&box + i);
    drawnButton = -1;
    for (i = 0; i <= kBarButtons - 1; i++) {
        if (PtInRectPoint(where, &box[i]) != 0)
            drawnButton = i;
    }
    downButton = drawnButton;
    if (drawnButton != -1) {
        DrawBarButtons(drawnButton);
        UpdateDialogWindow(0);
        while (StillDown()) {
            BusyIdle();
            GetMouse(&mouse);
            overButton = -1;
            for (i = 0; i <= kBarButtons - 1; i++) {
                if (PtInRectPoint(mouse, &box[i]) != 0)
                    overButton = i;
            }
            if (overButton != drawnButton && overButton != downButton)
                overButton = -1;
            if (overButton != drawnButton) {
                DrawBarButtons(overButton);
                UpdateDialogWindow(0);
            }
            drawnButton = overButton;
        }
    }
    return drawnButton;
}

// FUNCTION: EVNOVA 0x004a2810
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
    RGBForeColor(blackColor);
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
Boolean TrackOkButton(Rect box)
{
    Point mouse;
    Boolean inside;
    Boolean nowInside;

    GetMouse(&mouse);
    inside = PtInRectPoint(mouse, &box) != 0;
    DrawOkButton(box, inside);
    while (StillDown()) {
        BusyIdle();
        GetMouse(&mouse);
        nowInside = PtInRectPoint(mouse, &box) != 0;
        if (nowInside != inside)
            DrawOkButton(box, nowInside);
        inside = nowInside;
    }
    return inside;
}

void DrawOkButton(Rect box, Boolean hilited)
{
    CGrafPtr port;

    GetPort((GrafPtr *)&port);
    if (hilited)
        DrawButton(port, &box, buttonLabel[kOkButtonLabel], 0, 1, 0);
    else
        DrawButton(port, &box, buttonLabel[kOkButtonLabel], 0, 0, 0);
}

// FUNCTION: EVNOVA 0x004a2960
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

    RGBForeColor(blackColor);
    GetDialogItem(textDialog, kTextOkItem, &itemType, &item, &box[0]);
    GetDialogItem(textDialog, kTextScrollUpItem, &itemType, &item, &box[1]);
    GetDialogItem(textDialog, kTextScrollDownItem, &itemType, &item, &box[2]);
    drawnButton = -1;
    for (i = 0; i < kTextButtons; i++) {
        if (PtInRectPoint(where, &box[i]) != 0)
            drawnButton = i;
    }
    downButton = drawnButton;
    if (drawnButton != -1) {
        DrawTextButtons(drawnButton);
        UpdateDialogWindow(0);
        while (StillDown()) {
            BusyIdle();
            GetMouse(&mouse);
            overButton = -1;
            for (i = 0; i < kTextButtons; i++) {
                if (PtInRectPoint(mouse, &box[i]) != 0)
                    overButton = i;
            }
            if (overButton != drawnButton && overButton != downButton)
                overButton = -1;
            if (overButton != drawnButton) {
                DrawTextButtons(overButton);
                UpdateDialogWindow(0);
            }
            drawnButton = overButton;
        }
    }
    return drawnButton;
}

// FUNCTION: EVNOVA 0x004a2ac0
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
    RGBForeColor(blackColor);
    for (i = 0; i < kTextButtons; i++) {
        if (hilited == i)
            DrawButton(GetDialogPort(textDialog), &box[i],
                       buttonLabel[textButtonTable[i]], dimmed[i], 1, 0);
        else
            DrawButton(GetDialogPort(textDialog), &box[i],
                       buttonLabel[textButtonTable[i]], dimmed[i], 0, 0);
    }
}

// FUNCTION: EVNOVA 0x004a2c30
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

// FUNCTION: EVNOVA 0x004a2de0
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
        if (PtInRectPoint(where, &box[i]) != 0) {
            drawnButton = i;
            break;
        }
    }
    downButton = drawnButton;
    if (drawnButton != -1) {
        DrawRaceButtons(drawnButton);
        UpdateDialogWindow(0);
        while (StillDown()) {
            BusyIdle();
            GetMouse(&mouse);
            over = -1;
            for (i = 0; i < kRaceButtons; i++) {
                if (PtInRectPoint(mouse, &box[i]) != 0) {
                    over = i;
                    break;
                }
            }
            if (over != drawnButton && over != downButton)
                over = -1;
            if (over != drawnButton) {
                DrawRaceButtons(over);
                UpdateDialogWindow(0);
            }
            drawnButton = over;
        }
    }
    return drawnButton;
}

// FUNCTION: EVNOVA 0x004a2f50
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
    CreateGWorldContainer(&buttonImagePort, kOffscreenDevice, gSpriteWorld->pixelDepth, &bounds);
    CreateGWorldContainer(&buttonMaskPort, kOffscreenDevice, 1, &bounds);
    SetGWorldContainer(&buttonImagePort);
    RGBForeColor(blackColor);
    for (n = 0; n < kButtonPieceCount; n++) {
        PaintRect(&buttonPieceRect[n]);
        if (buttonPic[n] != NULL)
            DrawPicHandle(buttonPic[n], &buttonPieceRect[n]);
    }
    UnsetGWorldContainer(&buttonImagePort);
    SetGWorldContainer(&buttonMaskPort);
    RGBForeColor(blackColor);
    for (n = 0; n < kButtonPieceCount; n++) {
        PaintRect(&buttonPieceRect[n]);
        if (buttonMaskPic[n] != NULL)
            DrawPicHandle(buttonMaskPic[n], &buttonPieceRect[n]);
    }
    UnsetGWorldContainer(&buttonMaskPort);
    for (n = 0; n < kButtonPieceCount; n++) {
        if (buttonPic[n] != NULL)
            QDReleaseResource(buttonPic[n]);
        if (buttonMaskPic[n] != NULL)
            QDReleaseResource(buttonMaskPic[n]);
    }
    for (n = 0; n < kButtonLabelCount; n++)
        GetIndString(buttonLabel[n], kButtonStrList, n + 1);
    buttonColor[0].red = buttonColor[0].green = buttonColor[0].blue = 0xffff;
    buttonColor[1].red = buttonColor[1].green = buttonColor[1].blue = 0x8000;
    buttonColor[2].red = buttonColor[2].green = buttonColor[2].blue = 0x8000;
    SetRect(&bounds, 0, 0, 500, 75); /* F12.73-74 */
    CreateGWorldContainer(&buttonPort, kOffscreenDevice, gSpriteWorld->pixelDepth, &bounds);
}

// FUNCTION: EVNOVA 0x004a3300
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
// FUNCTION: EVNOVA 0x004a3340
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
        SetGWorldContainer(&loadPort);
        RGBForeColor(blackColor);
        DrawPicHandle(pic, bounds);
        SetPort((GrafPtr)savedPort);
        RGBForeColor(blackColor);
        CopyBits(GetGWCPixMap(&loadPort), GetPortBitMapForCopyBits(savedPort),
                 bounds, bounds, srcCopy, GetPortVisRgn(port));
    } else {
        SetGWorldContainer(&buttonPort);
        RGBForeColor(blackColor);
        mid = box = *bounds;
        OffsetRect(&box, -box.left, -box.top);
        OffsetRect(&mid, -mid.left, -mid.top);
        CopyBits(GetGWCPixMap(&loadPort), GetGWCPixMap(&buttonPort),
                 bounds, &box, srcCopy, NULL);
        if (state == 0 || state == kButtonDim) {
            piece = buttonPieceRect[mode * 3];
            OffsetRect(&piece, -piece.left, -piece.top);
            OffsetRect(&piece, box.left, box.top);
            piece.bottom = box.bottom;
            piece.right = piece.left + CE_Scale(piece.right - piece.left); /* F12.75 */
            CopyMask(GetGWCPixMap(&buttonImagePort), GetGWCPixMap(&buttonMaskPort),
                     GetGWCPixMap(&buttonPort), &buttonPieceRect[mode * 3],
                     &buttonPieceRect[mode * 3], &piece);
            mid.left = piece.right;
            piece = buttonPieceRect[mode * 3 + 2];
            OffsetRect(&piece, -piece.left, -piece.top);
            OffsetRect(&piece, box.right - piece.right, box.top);
            piece.bottom = box.bottom;
            piece.left = piece.right - CE_Scale(piece.right - piece.left); /* F12.76 */
            CopyMask(GetGWCPixMap(&buttonImagePort), GetGWCPixMap(&buttonMaskPort),
                     GetGWCPixMap(&buttonPort), &buttonPieceRect[mode * 3 + 2],
                     &buttonPieceRect[mode * 3 + 2], &piece);
            mid.right = piece.left;
            CopyBits(GetGWCPixMap(&buttonImagePort), GetGWCPixMap(&buttonPort),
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
                CE_SetPen((box.left + box.right) / 2 - StringWidth(label) / 2, /* F12.77 */
                          (box.top + box.bottom) / 2 + CE_Scale(5));
                DrawString(label);
            }
        }
        SetPort((GrafPtr)savedPort);
        RGBForeColor(blackColor);
        CopyBits(GetGWCPixMap(&buttonPort), GetPortBitMapForCopyBits(savedPort),
                 &box, bounds, srcCopy, GetPortVisRgn(port));
    }
}

/* stands for the empty initialiser the C++ compiler makes for this file */
// FUNCTION: EVNOVA 0x004a3a90
void CrtInitHook6(void)
{
}
