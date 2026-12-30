/* the globals of the missions, and the drawing of their list */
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
#include "ce.h"

#define lDrawMsg    1
#define lHiliteMsg  2

unsigned char missionName[kMaxMissions][256]; /* 0x007356e8 */
Boolean forceRandom;
Boolean canRefuseMission;
Boolean offeringFromShip; /* 0x00773eea */
Boolean showAbortMissionButton;
Boolean reenterMissionDialog;
Boolean suppressMissionOffer[kMaxMissions];
PicHandle missionBackgroundPic[kBackdropPicts];
PicHandle missionInfoBackgroundPic;
short activeMissions[kMaxActiveMissions];
short missionsOutside; /* 0: the mission computer; else k...Venue, or kOutsideMissions for all of them */
short selMissionListItem;
short selMissionInfoListItem;
short offeringShipIndex; /* 0x0077430e */
short tempMissions[kMaxMissions];
short nextPortMission;
short lastPortMissionLoc;
DialogPtr missionDialog = NULL;
DialogPtr missionInfoDialog;
ScrollRec **missionList;
ScrollRec **missionInfoList;
char briefingTextPtr[8192];
uint32_t missionOfferTime;
Handle stringHandle;
TEHandle offerTextHandle;
short currentMissionIndexForSetParser; /* 0x00776b00 */
BriefMissionRec briefMissionInfo[kMaxMissions];
MisnRes missionFileData;
MisnRes **missionFileHand; /* 0x0077efb8 */
unsigned char oldMissionFileData[1642]; /* an older, shorter record, its fields unknown */
Handle oldMissionFileHand;
MissionAvailRec missionAvailData[kMaxMissions]; /* 0x0077f62c */

/* sets the countdowns of the missions' ships for a system the player enters */
// FUNCTION: EVNOVA 0x00448910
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
                        if (currentMissions[i].specialShipBehavior == kShipBehavProtectPlayer
                            && currentMissions[i].specialShipGoal == kMissionGoalEscort)
                            currentMissions[i].shipDelay = 30;
                        else
                            currentMissions[i].shipDelay = Rand(100) + 100;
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
void MissionListDefinition(short lMessage, Boolean lSelect, Rect *lRect, int32_t lCell,
                   short lDataOffset, short lDataLen, ScrollRec **lHandle)
{
    short h;
    void *text;
    short v;

    text = *(*lHandle)->cells;
    switch (lMessage) {
    case lDrawMsg:
        if (lSelect)
            RGBForeColor((RGBColor *)&ldefColors[2]);
        else
            RGBForeColor((RGBColor *)&ldefColors[1]);
        PaintRect(lRect);
        RGBForeColor(blackColor);
        if (lDataLen <= 0)
            break;
        h = lRect->left + (*lHandle)->indent.h + 4;
        v = lRect->top + (*lHandle)->indent.v;
        CE_SetPen(lRect->left + (*lHandle)->indent.h + CE_Scale(4), /* F12.08 */
                  v + smallTextSize - 9 + CE_Scale(9));
        TextFace(0);
        RGBForeColor((RGBColor *)&ldefColors[0]);
        DrawText(text, lDataOffset, lDataLen);
        RGBForeColor(blackColor);
        break;
    case lHiliteMsg:
        if (lSelect)
            RGBForeColor((RGBColor *)&ldefColors[2]);
        else
            RGBForeColor((RGBColor *)&ldefColors[1]);
        PaintRect(lRect);
        RGBForeColor(blackColor);
        if (lDataLen > 0) {
            h = lRect->left + (*lHandle)->indent.h + 4;
            v = lRect->top + (*lHandle)->indent.v;
            CE_SetPen(lRect->left + (*lHandle)->indent.h + CE_Scale(4), /* F12.09 */
                      v + smallTextSize - 9 + CE_Scale(9));
            TextFace(0);
            RGBForeColor((RGBColor *)&ldefColors[0]);
            DrawText(text, lDataOffset, lDataLen);
            RGBForeColor(blackColor);
        }
        break;
    }
}

/* stands for the empty initialiser the C++ compiler makes for this file */
// FUNCTION: EVNOVA 0x00448b90
void CrtInitHook2(void)
{
}
