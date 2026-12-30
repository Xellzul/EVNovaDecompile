// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* the drawing of the lists of missions, and the globals of the missions */
#include <stddef.h>

#include "macport.h"
#include "gametypes.h"
#include "shipobj.h"
#include "render.h"
#include "gameutil.h"
#include "stellar.h"
#include "gameconst.h"
#include "dialogs.h"
#include "game.h"
#include "missions.h"
#include "cefix.h"

#if !TARGET_OS_MAC
#define lDrawMsg    1
#define lHiliteMsg  2
#endif

#if !TARGET_OS_MAC
#include "../engine/missionglobals.inc"
#endif

/* sets the countdowns of the missions' ships for a system the player enters */
// FUNCTION: EVNOVA 0x00448910
// MAC: _MissionHandlePlayerEnteredNewSystem i386 0x00099f11 ppc 0x000a5d14
void MissionHandlePlayerEnteredNewSystem(void)
{
    short i;
    short sys;

    for (i = 0; i < kMaxActiveMissions; i++) {
        if (currentMissionObjectives[i].active != 0) {
            if (currentMissions[i].specialShipSyst >= 0 && currentMissions[i].specialShipSyst < kMaxSystems)
                sys = FindActiveCoLocatedSystem(currentMissions[i].specialShipSyst);
            else
                sys = -1;
            if (currentMissions[i].specialShipCount > 0) {
                if (sys == shipData[0].curSystem ||
                    currentMissions[i].specialShipSyst == kSystemWithPlayer) {
                    if (currentMissions[i].specialShipStart == kShipStartJumpIn) {
#if NOVA_VER <= 10001
                        currentMissions[i].shipDelay = Rand(100) + 100;
#else
                        if (currentMissions[i].specialShipBehavior == kShipBehavProtectPlayer
                            && currentMissions[i].specialShipGoal == kMissionGoalEscort)
                            currentMissions[i].shipDelay = 30;
                        else
                            currentMissions[i].shipDelay = Rand(100) + 100;
#endif
                        currentMissions[i].specialShipsJumpedIn = 0;
                    }
                }
            }
            if ((currentMissions[i].flags & kMissionInfiniteAuxShips) != 0)
                currentMissions[i].auxShipsLeft = currentMissions[i].auxShipCount;
            currentMissions[i].auxShipDelay = RollAuxShipDelay();
            currentMissions[i].auxShipsSpawned = 0;
        }
    }
}

// FUNCTION: EVNOVA 0x00448a30
// MAC: _MissionListDefinition i386 0x0009a018 ppc 0x000a5e68
pascal void MissionListDefinition(short lMessage, Boolean lSelect, Rect *lRect, int32_t lCell,
                   short lDataOffset, short lDataLen, ScrollRec **lHandle)
{
#if TARGET_OS_MAC
    SInt32 penMode;
#endif
    short h;
    void *text;
    short v;
#if TARGET_OS_MAC
    FontInfo fontInfo;
    GrafPtr port;
#endif

    text = *(*lHandle)->cells;
    switch (lMessage) {
    case lDrawMsg:
#if TARGET_OS_MAC
        GetFontInfo(&fontInfo);
#endif
        if (lSelect)
            RGBForeColor((RGBColor *)&ldefColors[2]);
        else
            RGBForeColor((RGBColor *)&ldefColors[1]);
        PaintRect(lRect);
        ForeColor(blackColor);
        if (lDataLen <= 0)
            break;
        h = lRect->left + (*lHandle)->indent.h + 4;
        v = lRect->top + (*lHandle)->indent.v;
#if TARGET_OS_MAC
        GetFontInfo(&fontInfo);
        MoveTo(h, v + fontInfo.ascent);
#else
#ifdef CEFIX /* F12.08 */
        CE_SetPen(lRect->left + (*lHandle)->indent.h + CE_Scale(4),
                  v + smallTextSize - 9 + CE_Scale(9));
#else
        MoveTo(h, v + smallTextSize);
#endif
#endif
        TextFace(0);
#if TARGET_OS_MAC
        if (TextWidth(text, lDataOffset, lDataLen) > lRect->right - h)
            TextFace(condense);
#endif
        RGBForeColor((RGBColor *)&ldefColors[0]);
        DrawText(text, lDataOffset, lDataLen);
        ForeColor(blackColor);
        break;
    case lHiliteMsg:
#if TARGET_OS_MAC
        GetPort(&port);
        penMode = GetPortPenMode((CGrafPtr)port);
#endif
        if (lSelect)
            RGBForeColor((RGBColor *)&ldefColors[2]);
        else
            RGBForeColor((RGBColor *)&ldefColors[1]);
        PaintRect(lRect);
        ForeColor(blackColor);
        if (lDataLen > 0) {
            h = lRect->left + (*lHandle)->indent.h + 4;
            v = lRect->top + (*lHandle)->indent.v;
#if TARGET_OS_MAC
            GetFontInfo(&fontInfo);
            MoveTo(h, v + fontInfo.ascent);
#else
#ifdef CEFIX /* F12.09 */
            CE_SetPen(lRect->left + (*lHandle)->indent.h + CE_Scale(4),
                      v + smallTextSize - 9 + CE_Scale(9));
#else
            MoveTo(h, v + smallTextSize);
#endif
#endif
            TextFace(0);
#if TARGET_OS_MAC
            if (TextWidth(text, lDataOffset, lDataLen) > lRect->right - h)
                TextFace(condense);
#endif
            RGBForeColor((RGBColor *)&ldefColors[0]);
            DrawText(text, lDataOffset, lDataLen);
            ForeColor(blackColor);
        }
#if TARGET_OS_MAC
        SetPortPenMode((CGrafPtr)port, penMode);
#endif
        break;
    }
}

#ifdef __cplusplus
/* stands for the empty initialiser the C++ compiler makes for this file */
// FUNCTION: EVNOVA 0x00448b90
void CrtInitHook2(void)
{
}
#endif
