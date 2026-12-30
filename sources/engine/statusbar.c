// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* the status bar: drawn whole, or the parts that have changed */
#include "macport.h"
#include "shipobj.h"
#include "game.h"
#include "dialogs.h"
#include "ships.h"
#include "player.h"
#include "render.h"
#include "burger.h"
#include "cefix.h"

#define kNotDrawnYet 0x8001 /* no ship's class or shields */

NOVA_STATIC short lastTargetedShipClass;
NOVA_STATIC short lastTargetedShipShields;
NOVA_STATIC short radarCount;
NOVA_STATIC unsigned char lastDebugTargInfoState;
NOVA_STATIC unsigned char targKeyOnNow;
#if NOVA_VER > 10006
uint32_t lastJumpFlash;
#endif
NOVA_STATIC uint32_t lastRadarUpdateTime;
#if NOVA_VER > 10006
uint32_t lastJumpHilite;
#endif
Boolean preventStatusCopy;
#if !TARGET_OS_MAC && NOVA_VER <= 10006
static short interferenceThisFrame; /* the first Windows port's order */
#endif
NOVA_STATIC RGBColor *statusBrightColor;
NOVA_STATIC RGBColor *statusDimColor;
NOVA_STATIC RGBColor *shieldStatusColor;
NOVA_STATIC RGBColor *armorStatusColor;
NOVA_STATIC RGBColor *fuelStatusColor[2];
NOVA_STATIC RGBColor *radarStatusColor[2];
NOVA_STATIC short interferenceThisFrame;

// FUNCTION: EVNOVA 0x0045d0a0
// MAC: _RedrawStatus i386 0x0004cac0 ppc 0x00055a18
void RedrawStatus(Boolean copyToScreen)
{
    Rect box;
    Rect box2;

    if (creatingPilotFile || gPause)
        return;
#ifdef CEFIX /* F14.03 */
    SetRect(&box, GetCWindowPortRect(gWind)->right - ceStatusBarWidth,
            GetCWindowPortRect(gWind)->top, GetCWindowPortRect(gWind)->right,
            GetCWindowPortRect(gWind)->bottom);
#elif !TARGET_OS_MAC && NOVA_VER <= 10006
    box = *GetCWindowPortRect((WindowRef)gWind);
    box.left = box.right - kStatusBarWidth;
#else
    SetRect(&box, GetCWindowPortRect((WindowRef)gWind)->right - kStatusBarWidth,
            GetCWindowPortRect((WindowRef)gWind)->top, GetCWindowPortRect((WindowRef)gWind)->right,
            GetCWindowPortRect((WindowRef)gWind)->bottom);
#endif
    CopyBits(GWorldContainerPixMap(&statusOffPort), GWorldContainerBits(&loadPort),
             &statusOffPort.bounds, &box, srcCopy, NULL);
    if (HasIFF(shipData)) {
        SetGWorldContainer(&loadPort);
        CopyRect(&box2, &statusOffRect[kRadarRect]);
#ifdef CEFIX /* F14.04 */
        OffsetRect(&box, GetCWindowPortRect(gWind)->right - ceStatusBarWidth, 0);
#else
        OffsetRect(&box, GetCWindowPortRect((WindowRef)gWind)->right - kStatusBarWidth, 0); /* BUG: box2 is meant */
#endif
        ForeColor(blackColor);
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
        CopyRect(&box, GetCWindowPortRect((WindowRef)gWind));
#ifdef CEFIX /* F14.05 */
        box.left = box.right - ceStatusBarWidth;
#else
        box.left = box.right - kStatusBarWidth;
#endif
        if (gSpriteWorld->fastBlit) {
            CopyBits(GWorldContainerBits(&loadPort),
                     GetPortBitMapForCopyBits(GetCWindowGrafPort((WindowRef)gWind)),
                     &box, &box, srcCopy, NULL);
        } else {
            CopyBits(GWorldContainerBits(&loadPort),
                     GetPortBitMapForCopyBits(GetCWindowGrafPort((WindowRef)gWind)),
                     &box, &box, srcCopy, GetCWindowVisRgn((WindowRef)gWind));
        }
    }
#if NOVA_VER > 10010
    if (!useLegacyRenderingPipeline)
        QDFlushPortBuffer(GetWindowPort(gWind), NULL);
#endif
}

// FUNCTION: EVNOVA 0x0045d320
// MAC: _DrawStatus i386 0x0004c85d ppc 0x00055688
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
#if TARGET_OS_MAC || NOVA_VER <= 10006
    if (drew)
        QDFlushPortBuffer(GetCWindowGrafPort(gWind), NULL);
#endif
}
