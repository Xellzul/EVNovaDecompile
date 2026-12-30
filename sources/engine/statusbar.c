/* the status bar: drawn whole, or the parts that have changed */
#include "macport.h"
#include "shipobj.h"
#include "game.h"
#include "dialogs.h"
#include "ships.h"
#include "player.h"
#include "render.h"
#include "burger.h"
#include "ce.h"

#define kNotDrawnYet 0x8001 /* no ship's class or shields */

short lastTargetedShipClass;
short lastTargetedShipShields;
short radarCount;
unsigned char lastDebugTargInfoState;
unsigned char targKeyOnNow;
uint32_t lastJumpFlash;
uint32_t lastRadarUpdateTime;
uint32_t lastJumpHilite;
Boolean preventStatusCopy;
RGBColor *statusBrightColor;
RGBColor *statusDimColor;
RGBColor *shieldStatusColor;
RGBColor *armorStatusColor;
RGBColor *fuelStatusColor[2];
RGBColor *radarStatusColor[2];
short interferenceThisFrame;

// FUNCTION: EVNOVA 0x0045d0a0
void RedrawStatus(Boolean copyToScreen)
{
    Rect box;
    Rect box2;

    if (creatingPilotFile || gPause)
        return;
    SetRect(&box, GetCWindowPortRect(gWind)->right - ceStatusBarWidth, /* F14.03 */
            GetCWindowPortRect(gWind)->top, GetCWindowPortRect(gWind)->right,
            GetCWindowPortRect(gWind)->bottom);
    CopyBits(GetGWCPixMap(&statusOffPort), GetGWCPixMap(&loadPort),
             &statusOffPort.bounds, &box, srcCopy, NULL);
    if (HasIFF(shipData)) {
        SetGWorldContainer(&loadPort);
        CopyRect(&box2, &statusOffRect[kRadarRect]);
        OffsetRect(&box, GetCWindowPortRect(gWind)->right - ceStatusBarWidth, 0); /* F14.04 BUG: box2 is meant */
        RGBForeColor(blackColor);
        PaintRect(&box2);
        SWSetPortToWindow(gSpriteWorld);
    }
    statusRedraw[kRedrawNav] = 1;
    statusRedraw[kRedrawShield] = 1;
    statusRedraw[kRedrawCargo] = 1;
    statusRedraw[kRedrawWeap] = 1;
    statusRedraw[kRedrawFuel] = 1;
    statusRedraw[kRedrawRadar] = 1;
    statusRedraw[kRedrawTarg] = 1;
    lastTargetedShipClass = kNotDrawnYet;
    lastTargetedShipShields = kNotDrawnYet;
    lastDebugTargInfoState = 0;
    preventStatusCopy = 1;
    DrawStatus();
    preventStatusCopy = 0;
    if (copyToScreen) {
        CopyRect(&box, GetCWindowPortRect(gWind));
        box.left = box.right - ceStatusBarWidth; /* F14.05 */
        if (gSpriteWorld->fastBlit) {
            CopyBits(GetGWCPixMap(&loadPort),
                     GetPortBitMapForCopyBits(GetCWindowGrafPort(gWind)),
                     &box, &box, srcCopy, NULL);
        } else {
            CopyBits(GetGWCPixMap(&loadPort),
                     GetPortBitMapForCopyBits(GetCWindowGrafPort(gWind)),
                     &box, &box, srcCopy, GetCWindowVisRgn(gWind));
        }
    }
}

// FUNCTION: EVNOVA 0x0045d320
void DrawStatus(void)
{
    Boolean drew;

    if (fadePending[0] || fadePending[1] || creatingPilotFile)
        return;
    if (shipData[0].navTargetKind != -1 && ReadTick() % 30 == 0)
        statusRedraw[kRedrawNav] = 1;
    if (shipData[0].targetShip != -1) {
        if (ReadTick() % 45 == 0)
            statusRedraw[kRedrawTarg] = statusRedraw[kRedrawCargo] = 1;
    }
    if (CtrlKeyQuick())
        targKeyOnNow = 1;
    else
        targKeyOnNow = 0;
    drew = 0;
    if (TicksReached(lastRadarUpdateTime, 15)) {
        lastRadarUpdateTime = ReadTick();
        radarCount = (radarCount + 1) % 2;
        if (shipData[0].targetShip != -1) {
            if (shipData[shipData[0].targetShip].shield != lastTargetedShipShields ||
                shipData[shipData[0].targetShip].type != lastTargetedShipClass)
                statusRedraw[kRedrawTarg] = 1;
            if (lastDebugTargInfoState != targKeyOnNow || targKeyOnNow)
                statusRedraw[kRedrawTarg] = 1;
        } else {
            lastTargetedShipClass = lastTargetedShipShields = kNotDrawnYet;
        }
        statusRedraw[kRedrawRadar] = 1;
        drew = 1;
    }
    if (statusRedraw[kRedrawTarg]) {
        DrawStatusTarg();
        statusRedraw[kRedrawTarg] = 0;
        drew = 1;
    }
    if (statusRedraw[kRedrawRadar]) {
        if (!onPlanet && !playerIsLanded)
            DrawStatusRadar(0);
        else
            DrawStatusRadar(1);
        statusRedraw[kRedrawRadar] = 0;
        drew = 1;
    }
    if (statusRedraw[kRedrawWeap]) {
        DrawStatusWeap();
        statusRedraw[kRedrawWeap] = 0;
        drew = 1;
    }
    if (statusRedraw[kRedrawNav]) {
        DrawStatusNav();
        statusRedraw[kRedrawNav] = 0;
        drew = 1;
    }
    if (statusRedraw[kRedrawShield]) {
        DrawStatusShield();
        statusRedraw[kRedrawShield] = 0;
        drew = 1;
    }
    if (statusRedraw[kRedrawFuel]) {
        DrawStatusFuel();
        statusRedraw[kRedrawFuel] = 0;
        drew = 1;
    }
    if (statusRedraw[kRedrawCargo]) {
        DrawStatusCargo();
        statusRedraw[kRedrawCargo] = 0;
        drew = 1;
    }
}
