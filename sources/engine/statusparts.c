/* the parts of the status bar: navigation, shields, fuel, target, weapon, cargo */
#include <math.h>
#include <stddef.h>

#include "macport.h"
#include "gametypes.h"
#include "shipobj.h"
#include "gameconst.h"
#include "gameutil.h"
#include "player.h"
#include "render.h"
#include "ships.h"
#include "stellar.h"
#include "dialogs.h"
#include "space.h"
#include "resources.h"
#include "ai.h"
#include "game.h"
#include "missions.h"
#include "ce.h"
#include "burgermath.h"

// FUNCTION: EVNOVA 0x0045e400
void DrawStatusNav(void)
{
    Rect dstRect;
    Rect srcRect;
    FloatPoint origin;
    Str255 buf;
    float range;
    FloatPoint shipPos;
    float safeDist;
    short i;
    Boolean safe;
    short j;

    if (statusOffRect[kNavRect].left >= statusOffRect[kNavRect].right ||
        statusOffRect[kNavRect].top >= statusOffRect[kNavRect].bottom)
        return;
    SetGWorldContainer(&loadPort);
    RGBForeColor(blackColor);
    CopyRect(&srcRect, &statusOffRect[kNavRect]);
    dstRect = srcRect;
    OffsetRect(&dstRect, GetCWindowPortRect(gWind)->right - ceStatusBarWidth, 0); /* F14.07 */
    CopyBits(GetGWCPixMap(&statusOffPort), GetGWCPixMap(&loadPort),
             &srcRect, &dstRect, srcCopy, NULL);
    TextFont(statusFontID);
    TextSize(statusFontSize[0]);

    if (shipData[0].navTargetKind == -1) {
        RGBForeColor(statusDimColor);
        GetIndString(buf, kGameStrList, kStrNavSystemOff);
        DrawCenteredText(buf, dstRect.left, dstRect.right, dstRect.top + CE_Scale(22)); /* F12.11 */
    }
    if (shipData[0].navTargetKind == kNavTargetStellar) {
        RGBForeColor(statusDimColor);
        GetIndString(buf, kGameStrList, kStrStellarNavigation);
        DrawCenteredText(buf, dstRect.left, dstRect.right, dstRect.top + CE_Scale(12)); /* F12.12 */
        if (shipData[0].targetStellar != -1) {
            RGBForeColor(statusBrightColor);
            DrawCenteredText((StringPtr)stellarData[shipData[0].targetStellar].name, /* F12.13 */
                             dstRect.left, dstRect.right, dstRect.top + CE_Scale(29));
        } else {
            RGBForeColor(statusDimColor);
            GetIndString(buf, kGameStrList, kStrNoDestination);
            DrawCenteredText(buf, dstRect.left, dstRect.right, dstRect.top + CE_Scale(29)); /* F12.14 */
        }
    }
    if (shipData[0].navTargetKind == kNavTargetLink) {
        if (shipData[0].jumpTimer > 0.0f)
            RGBForeColor(statusBrightColor);
        else
            RGBForeColor(statusDimColor);
        GetIndString(buf, kGameStrList, kStrHyperspace);
        DrawCenteredText(buf, dstRect.left, dstRect.right, dstRect.top + CE_Scale(12)); /* F12.10 */
        if (shipData[0].targetStellar != -1) {
            origin.x = origin.y = 0.0f;
            shipPos.x = shipData[0].pos.x;
            shipPos.y = shipData[0].pos.y;
            safe = 1;
            safeDist = ShipHyperSafeDist(shipData);
            for (j = 0; j < kNavSlots; j++) {
                if (systemData[shipData[0].curSystem].navDefault[j] != -1
                        && (stellarData[systemData[shipData[0].curSystem].navDefault[j]].flags2
                            & kSpobGateOrWormhole) == 0) {
                    origin.x = origin.y = 0.0f;
                    range = ShipHyperSafeDist(shipData);
                    if (FloatAbs(XYFloatSquaredDist(&origin,
                                                     &shipData[0].pos)) <= range) {
                        safe = 0;
                        break;
                    }
                }
            }
            if ((safe && shipData[0].fuel >= kHyperFuelUnit) || shipData[0].jumpTimer > 0.0f)
                RGBForeColor(statusBrightColor);
            else
                RGBForeColor(statusDimColor);
            i = systemData[shipData[0].curSystem].links[shipData[0].targetStellar];
            if (systemData[i].exploreLevel > kSystemUnexplored) {
                DrawCenteredText(systemData[systemData[shipData[0].curSystem] /* F12.15 */
                                       .links[shipData[0].targetStellar]].name,
                                 dstRect.left, dstRect.right, dstRect.top + CE_Scale(29));
            } else {
                GetIndString(buf, kGameStrList, kStrUnexploredSystem);
                DrawCenteredText(buf, dstRect.left, dstRect.right, dstRect.top + CE_Scale(29)); /* F12.15 */
            }
        } else {
            RGBForeColor(statusDimColor);
            GetIndString(buf, kGameStrList, kStrNoDestination);
            DrawCenteredText(buf, dstRect.left, dstRect.right, dstRect.top + CE_Scale(29)); /* F12.15 */
        }
    }

    RGBForeColor(blackColor);
    SWSetPortToWindow(gSpriteWorld);
    if (preventStatusCopy == 0)
        CopyBits(GetGWCPixMap(&loadPort),
                 GetPortBitMapForCopyBits(GetCWindowGrafPort(gWind)),
                 &dstRect, &dstRect, srcCopy, NULL);
}

// FUNCTION: EVNOVA 0x0045e9c0
void DrawStatusShield(void)
{
    Rect dstRect;
    Rect srcRect;
    Rect barRect;
    float cap;

    SetGWorldContainer(&loadPort);
    if (statusOffRect[kShieldRect].right > statusOffRect[kShieldRect].left &&
        statusOffRect[kShieldRect].bottom > statusOffRect[kShieldRect].top) {
        CopyRect(&srcRect, &statusOffRect[kShieldRect]);
        dstRect = srcRect;
        OffsetRect(&dstRect, GetCWindowPortRect(gWind)->right - ceStatusBarWidth, 0); /* F14.08 */
        CopyBits(GetGWCPixMap(&statusOffPort), GetGWCPixMap(&loadPort),
                 &srcRect, &dstRect, srcCopy, NULL);
        if (shipData[0].shield > 0.0f) {
            barRect = dstRect;
            cap = ShipShieldCapacity(shipData);
            if (shipData[0].shield <= cap) {
                if (dstRect.right - dstRect.left > dstRect.bottom - dstRect.top) {
                    barRect.right = barRect.left + (float)(dstRect.right - dstRect.left) * (shipData[0].shield / cap);
                    if (barRect.right > dstRect.right)
                        barRect.right = dstRect.right;
                } else {
                    barRect.top = barRect.bottom - (float)(dstRect.bottom - dstRect.top) * (shipData[0].shield / cap);
                    if (barRect.top < dstRect.top)
                        barRect.top = dstRect.top;
                }
            }
            RGBForeColor(shieldStatusColor);
            PaintRect(&barRect);
            RGBForeColor(blackColor);
        }
        RGBForeColor(blackColor);
        SWSetPortToWindow(gSpriteWorld);
        if (gSpriteWorld->fastBlit != 0 && preventStatusCopy == 0) {
            barRect = dstRect;
            CopyBits(GetGWCPixMap(&loadPort),
                     GetPortBitMapForCopyBits(GetCWindowGrafPort(gWind)),
                     &dstRect, &barRect, srcCopy, NULL);
        }
    }

    SetGWorldContainer(&loadPort);
    if (statusOffRect[kArmorRect].right > statusOffRect[kArmorRect].left &&
        statusOffRect[kArmorRect].bottom > statusOffRect[kArmorRect].top) {
        CopyRect(&srcRect, &statusOffRect[kArmorRect]);
        dstRect = srcRect;
        OffsetRect(&dstRect, GetCWindowPortRect(gWind)->right - ceStatusBarWidth, 0); /* F14.09 */
        CopyBits(GetGWCPixMap(&statusOffPort), GetGWCPixMap(&loadPort),
                 &srcRect, &dstRect, srcCopy, NULL);
        if (shipData[0].armor > 0.0f) {
            barRect = dstRect;
            cap = ShipArmorCapacity(shipData);
            if (shipData[0].armor <= cap) {
                if (dstRect.right - dstRect.left > dstRect.bottom - dstRect.top) {
                    barRect.right = barRect.left + (float)(dstRect.right - dstRect.left) * (shipData[0].armor / cap);
                    if (barRect.right > dstRect.right)
                        barRect.right = dstRect.right;
                } else {
                    barRect.top = barRect.bottom - (float)(dstRect.bottom - dstRect.top) * (shipData[0].armor / cap);
                    if (barRect.top < dstRect.top)
                        barRect.top = dstRect.top;
                }
            }
            RGBForeColor(armorStatusColor);
            PaintRect(&barRect);
            RGBForeColor(blackColor);
        }
        RGBForeColor(blackColor);
        SWSetPortToWindow(gSpriteWorld);
        if (gSpriteWorld->fastBlit != 0 && preventStatusCopy == 0) {
            barRect = dstRect;
            CopyBits(GetGWCPixMap(&loadPort),
                     GetPortBitMapForCopyBits(GetCWindowGrafPort(gWind)),
                     &dstRect, &barRect, srcCopy, NULL);
        }
    }
}

// FUNCTION: EVNOVA 0x0045efe0
void DrawStatusFuel(void)
{
    Rect dstRect;
    Rect srcRect;
    Rect barRect;
    Rect jumpRect;
    short jumps;
    short partial;

    if (statusOffRect[kFuelRect].left >= statusOffRect[kFuelRect].right ||
        statusOffRect[kFuelRect].top >= statusOffRect[kFuelRect].bottom)
        return;
    SetGWorldContainer(&loadPort);
    CopyRect(&srcRect, &statusOffRect[kFuelRect]);
    dstRect = srcRect;
    OffsetRect(&dstRect, GetCWindowPortRect(gWind)->right - ceStatusBarWidth, 0); /* F14.10 */
    CopyBits(GetGWCPixMap(&statusOffPort), GetGWCPixMap(&loadPort),
             &srcRect, &dstRect, srcCopy, NULL);
    if (shipData[0].fuel > 0.0f && !IsDisabled(shipData)) {
        RGBForeColor(fuelStatusColor[0]);
        barRect = dstRect;
        if (srcRect.right - srcRect.left > srcRect.bottom - srcRect.top) {
            barRect.right = barRect.left + (float)(dstRect.right - dstRect.left) *
                                    (shipData[0].fuel / (float)ShipFuelCapacity(shipData));
            if (barRect.right > dstRect.right)
                barRect.right = dstRect.right;
        } else {
            barRect.top = barRect.bottom - (float)(dstRect.bottom - dstRect.top) *
                                  (shipData[0].fuel / (float)ShipFuelCapacity(shipData));
            if (barRect.top < dstRect.top)
                barRect.top = dstRect.top;
        }
        PaintRect(&barRect);
        jumps = shipData[0].fuel / kHyperFuelUnit;
        partial = shipData[0].fuel - jumps; /* BUG: less the number of jumps, not their fuel */
        if (partial > 0) {
            jumpRect = barRect;
            if (srcRect.right - srcRect.left > srcRect.bottom - srcRect.top) {
                jumpRect.left += (float)(dstRect.right - dstRect.left) *
                                 ((float)(jumps * kJumpFuel) / (float)ShipFuelCapacity(shipData));
            } else {
                jumpRect.bottom -= (float)(dstRect.bottom - dstRect.top) *
                                   ((float)(jumps * kJumpFuel) / (float)ShipFuelCapacity(shipData));
            }
            RGBForeColor(fuelStatusColor[1]);
            PaintRect(&jumpRect);
        }
    }
    RGBForeColor(blackColor);
    SWSetPortToWindow(gSpriteWorld);
    if (gSpriteWorld->fastBlit != 0 && preventStatusCopy == 0) {
        barRect = dstRect;
        CopyBits(GetGWCPixMap(&loadPort),
                 GetPortBitMapForCopyBits(GetCWindowGrafPort(gWind)),
                 &dstRect, &barRect, srcCopy, NULL);
    }
}

// FUNCTION: EVNOVA 0x0045f530
void DrawStatusTarg(void)
{
    short h;
    short v;
    Boolean found;
    Boolean unbreakable;
    Str255 numBuf;
    Rect dstRect;
    Str255 buf;
    Rect srcRect;
    double capacity;
    Boolean waiting;
    Rect picRect;

    if (statusOffRect[kTargRect].left >= statusOffRect[kTargRect].right ||
        statusOffRect[kTargRect].top >= statusOffRect[kTargRect].bottom)
        return;

    if (shipData[0].targetShip != -1) {
        lastTargetedShipShields = shipData[shipData[0].targetShip].shield;
        lastTargetedShipClass = shipData[shipData[0].targetShip].type;
    } else {
        lastTargetedShipShields = -1;
        lastTargetedShipClass = -1;
    }
    lastDebugTargInfoState = targKeyOnNow;

    SetGWorldContainer(&loadPort);
    TextFont(statusFontID);
    TextSize(statusFontSize[0]);

    srcRect = statusOffRect[kTargRect];
    dstRect = srcRect;
    OffsetRect(&dstRect, GetCWindowPortRect(gWind)->right - ceStatusBarWidth, 0); /* F14.11 */
    RGBForeColor(blackColor);
    CopyBits(GetGWCPixMap(&statusOffPort), GetGWCPixMap(&loadPort),
             &srcRect, &dstRect, srcCopy, NULL);

    if (targKeyOnNow != 0 && cheatsActive != 0) {
        TextFont(smallTextFont);
        TextSize(smallTextSize);
        if (shipData[0].targetShip == -1)
            shipData[0].targetShip = 0;

        MoveTo(dstRect.right - 15, dstRect.top + 20);
        RGBForeColor(statusDimColor); /* lost: the next one counts, here and below */
        RGBForeColor(statusBrightColor);
        NumToString(shipData[0].targetShip, numBuf);
        DrawString(numBuf);

        MoveTo(dstRect.left + 5, dstRect.top + 20);
        RGBForeColor(statusDimColor);
        RGBForeColor(statusBrightColor);
        NumToString(shipData[shipData[0].targetShip].index, numBuf);
        DrawString(numBuf);

        MoveTo(dstRect.left + 5, dstRect.top + 40);
        RGBForeColor(statusDimColor);
        DrawString("\phg: ");
        RGBForeColor(statusBrightColor);
        DrawHighGoalAbbreviation(shipData[shipData[0].targetShip].aiState);

        MoveTo(dstRect.left + 70, dstRect.top + 40);
        RGBForeColor(statusDimColor);
        DrawString("\plg: ");
        RGBForeColor(statusBrightColor);
        DrawLowGoalAbbreviation(shipData[shipData[0].targetShip].aiSubstate);

        MoveTo(dstRect.left + 5, dstRect.top + 55);
        RGBForeColor(statusDimColor);
        DrawString("\ptnav: ");
        RGBForeColor(statusBrightColor);
        NumToString(shipData[shipData[0].targetShip].targetStellar, numBuf);
        DrawString(numBuf);

        MoveTo(dstRect.left + 70, dstRect.top + 55);
        RGBForeColor(statusDimColor);
        DrawString("\ptwep: ");
        RGBForeColor(statusBrightColor);
        NumToString(shipData[shipData[0].targetShip].targetShip, numBuf);
        DrawString(numBuf);

        MoveTo(dstRect.left + 5, dstRect.top + 70);
        RGBForeColor(statusDimColor);
        DrawString("\pcnt: ");
        RGBForeColor(statusBrightColor);
        NumToString(shipData[shipData[0].targetShip].aiTimer, numBuf);
        DrawString(numBuf);

        MoveTo(dstRect.left + 70, dstRect.top + 70);
        RGBForeColor(statusDimColor);
        DrawString("\pwp: ");
        RGBForeColor(statusBrightColor);
        NumToString(shipData[shipData[0].targetShip].selectedWeapon, numBuf);
        DrawString(numBuf);

        MoveTo(dstRect.left + 5, dstRect.top + 85);
        RGBForeColor(statusDimColor);
        DrawString("\pswl: ");
        RGBForeColor(statusBrightColor);
        NumToString(AIFindSwarmLeader(&shipData[shipData[0].targetShip]), numBuf);
        DrawString(numBuf);

        MoveTo(dstRect.left + 55, dstRect.top + 85);
        RGBForeColor(statusDimColor);
        DrawString("\pai: ");
        RGBForeColor(statusBrightColor);
        NumToString(shipData[shipData[0].targetShip].aiType, numBuf);
        DrawString(numBuf);
        if (shipData[shipData[0].targetShip].defenseStellar != -1) {
            DrawString("\pd");
        } else {
            if ((shipClass[shipData[shipData[0].targetShip].type].flags3 & kShipMiner) != 0 &&
                shipData[shipData[0].targetShip].parentShip == -1) {
                DrawString("\pm");
            } else if (shipData[shipData[0].targetShip].aiType == kAITypeWarship &&
                       shipData[shipData[0].targetShip].govt != -1 &&
                       (govtData[shipData[shipData[0].targetShip].govt].flags & kGovtPlunders) != 0) {
                DrawString("\pp");
            }
        }

        MoveTo(dstRect.left + 120, dstRect.top + 85);
        RGBForeColor(statusDimColor);
        DrawString("\pfl: ");
        RGBForeColor(statusBrightColor);
        NumToString(shipData[shipData[0].targetShip].formLeader, numBuf);
        DrawString(numBuf);

        MoveTo(dstRect.left + 150, dstRect.top + 85);
        RGBForeColor(statusDimColor);
        DrawString("\psl: ");
        RGBForeColor(statusBrightColor);
        NumToString(shipData[shipData[0].targetShip].swarmLeader, numBuf);
        DrawString(numBuf);

        if (shipData[shipData[0].targetShip].parentShip != -1) {
            MoveTo(dstRect.left + 85, dstRect.top + 85);
            if (shipData[shipData[0].targetShip].parentShip == 0)
                RGBForeColor(cyanColor);
            else
                RGBForeColor(statusDimColor);
            DrawString("\por: ");
            RGBForeColor(statusBrightColor);
            if (shipData[shipData[0].targetShip].escortOrder == kOrderFormation)
                DrawString("\pform");
            else if (shipData[shipData[0].targetShip].escortOrder == kOrderDefend)
                DrawString("\pdef");
            else if (shipData[shipData[0].targetShip].escortOrder == kOrderAttack)
                DrawString("\patk");
            else if (shipData[shipData[0].targetShip].escortOrder == kOrderHold)
                DrawString("\pwait");
            else if (shipData[shipData[0].targetShip].escortOrder == kOrderRegroup)
                DrawString("\pret");
            else {
                NumToString(shipData[shipData[0].targetShip].escortOrder, numBuf);
                DrawString(numBuf);
            }
        }

        MoveTo(dstRect.left + 45, dstRect.top + 100);
        RGBForeColor(statusBrightColor);
        if (shipData[shipData[0].targetShip].defenseStellar != -1) {
            DrawString("\pDf "); /* BUG: "gov: " is drawn over it, and over "Sp" */
        } else {
            if (shipData[shipData[0].targetShip].specialMission != -1)
                DrawString("\pSp");
        }

        MoveTo(dstRect.left + 45, dstRect.top + 100);
        RGBForeColor(statusDimColor);
        DrawString("\pgov: ");
        RGBForeColor(statusBrightColor);
        NumToString(shipData[shipData[0].targetShip].govt, numBuf);
        DrawString(numBuf);

        MoveTo(dstRect.left + 5, dstRect.top + 100);
        RGBForeColor(statusDimColor);
        DrawString("\pt: ");
        RGBForeColor(statusBrightColor);
        NumToString(shipData[shipData[0].targetShip].type + kFirstResourceID, numBuf);
        DrawString(numBuf);

        if (shipData[0].targetShip == 0)
            shipData[0].targetShip = -1;
    } else if (shipData[0].targetShip != -1) {
        RGBForeColor(statusBrightColor);

        found = 0;
        if (shipData[shipData[0].targetShip].specialMission != -1) {
            if (currentMissions[shipData[shipData[0].targetShip].specialMission].shipName[0] > 0)
                found = 1;
        }
        if (found) {
            DrawCenteredText((unsigned char *) /* F12.16 */
                             currentMissions[shipData[shipData[0].targetShip].specialMission].shipName,
                             dstRect.left, dstRect.right,
                             dstRect.top + CE_Scale(16));
        } else {
            if (shipData[shipData[0].targetShip].persType != -1) /* F12.21-22 */
                DrawCenteredText((unsigned char *)
                                 personData[shipData[shipData[0].targetShip].persType].name,
                                 dstRect.left, dstRect.right,
                                 dstRect.top + CE_Scale(16));
            else
                DrawCenteredText(shipClass[shipData[shipData[0].targetShip].type].name, dstRect.left,
                                 dstRect.right, dstRect.top + CE_Scale(16));
        }

        h = (dstRect.left + dstRect.right) / 2;
        v = (dstRect.top + dstRect.bottom) / 2;
        SetRect(&picRect, h - CE_Scale(64), v - CE_Scale(32), h + CE_Scale(64), v + CE_Scale(32)); /* F12.17 */
        RGBForeColor(blackColor);
        h = shipClass[shipData[shipData[0].targetShip].type].targetPictID;
        if (targetInfoPic[h] != NULL)
            DrawPicHandle(targetInfoPic[h], &picRect);

        if (shipData[shipData[0].targetShip].specialMission != -1) {
            if (currentMissions[shipData[shipData[0].targetShip].specialMission].shipSubtitle[0] > 0)
                pstrcpy(buf, (unsigned char *)
                        currentMissions[shipData[shipData[0].targetShip].specialMission].shipSubtitle);
            else
                pstrcpy(buf, shipClass[shipData[shipData[0].targetShip].type].subtitle);
        } else {
            if (shipData[shipData[0].targetShip].persType != -1) {
                if (personData[shipData[shipData[0].targetShip].persType].subtitle[0] > 0)
                    pstrcpy(buf, (unsigned char *)
                            personData[shipData[shipData[0].targetShip].persType].subtitle);
                else
                    pstrcpy(buf, shipClass[shipData[shipData[0].targetShip].type].subtitle);
            } else {
                pstrcpy(buf, shipClass[shipData[shipData[0].targetShip].type].subtitle);
            }
        }
        TextSize(statusFontSize[1]);
        RGBForeColor(statusBrightColor);
        DrawCenteredText(buf, dstRect.left, dstRect.right, dstRect.top + CE_Scale(29)); /* F12.18 */
        TextSize(statusFontSize[0]);
        RGBForeColor(blackColor);

        if (shipData[shipData[0].targetShip].persType == kPersCaptainHector) {
            RGBForeColor(statusBrightColor);
            DrawCenteredText("\pAmbrosia", dstRect.left, dstRect.right, dstRect.bottom - CE_Scale(6)); /* F12.23 */
        } else if ((shipClass[shipData[shipData[0].targetShip].type].flags & kShipHideStatus) != 0) {
            if (shipData[shipData[0].targetShip].govt >= 0) {
                RGBForeColor(statusDimColor);
                MoveTo(dstRect.left + 87, dstRect.bottom - 6); /* unused: DrawCenteredText moves the pen */
                DrawCenteredText(govtTargStrings[shipData[shipData[0].targetShip].govt], dstRect.left, /* F12.19 */
                                 dstRect.right, dstRect.bottom - CE_Scale(6));
            }
        } else {
            unbreakable = 0;
            if (shipData[shipData[0].targetShip].persType != -1 &&
                personData[shipData[shipData[0].targetShip].persType].shieldMod < 0.0f)
                unbreakable = 1;
            if (unbreakable) {
                if (shipData[shipData[0].targetShip].govt >= 0) {
                    RGBForeColor(statusDimColor);
                    MoveTo(dstRect.left + 87, dstRect.bottom - 6);
                    DrawCenteredText(govtTargStrings[shipData[shipData[0].targetShip].govt], dstRect.left, /* F12.24 */
                                     dstRect.right, dstRect.bottom - CE_Scale(6));
                }
            } else {
                CE_SetPen(dstRect.left + CE_Scale(5), dstRect.bottom - CE_Scale(6)); /* F12.25 */
                if (shipData[shipData[0].targetShip].shield <= 0.0f
                    || IsDisabled(&shipData[shipData[0].targetShip])) {
                    RGBForeColor(statusBrightColor);
                    CE_SetPen(dstRect.left + CE_Scale(5), dstRect.bottom - CE_Scale(6)); /* F12.27 */
                    if (IsDisabled(&shipData[shipData[0].targetShip])) {
                        waiting = 0;
                        if (shipData[shipData[0].targetShip].specialMission != -1) {
                            if (currentMissionObjectives[shipData[shipData[0].targetShip].specialMission].active != 0 &&
                                currentMissions[shipData[shipData[0].targetShip].specialMission].specialShipGoal == kMissionGoalRescue &&
                                currentMissionObjectives[shipData[shipData[0].targetShip].specialMission].shipObjComplete == 0 &&
                                shipData[shipData[0].targetShip].boarded == 0) {
                                if ((shipClass[shipData[shipData[0].targetShip].type].flags
                                     & kShipArmorDisableTenth) != 0) {
                                    if (shipData[shipData[0].targetShip].armor * 100.0f >=
                                            ShipArmorCapacity(&shipData[shipData[0].targetShip])
                                                * kTenthArmorPercent)
                                        waiting = 1;
                                } else {
                                    if (shipData[shipData[0].targetShip].armor * 100.0f >=
                                            ShipArmorCapacity(&shipData[shipData[0].targetShip])
                                                * kDisableArmorPercent)
                                        waiting = 1;
                                }
                            }
                        }
                        if (waiting)
                            DrawIndString(kGameStrList, kStrWaiting);
                        else
                            DrawIndString(kGameStrList, kStrDisabled);
                    } else {
                        if ((shipClass[shipData[shipData[0].targetShip].type].flags & kShipShowArmorPercent)
                            != 0) {
                            RGBForeColor(statusDimColor);
                            DrawString(armorString[kArmorLabel]);
                            DrawString("\p ");
                            RGBForeColor(statusBrightColor);
                            capacity = ShipArmorCapacity(&shipData[shipData[0].targetShip]);
                            if (capacity > 0.0) {
                                if (shipData[shipData[0].targetShip].armor <= 0.0f) {
                                    DrawString("\p0%");
                                } else
                                if (shipData[shipData[0].targetShip].armor <= capacity) {
                                    NumToString(shipData[shipData[0].targetShip].armor * 100.0f / capacity,
                                                numBuf);
                                    DrawString(numBuf);
                                    DrawString("\p%");
                                } else {
                                    DrawString("\p100%");
                                }
                            } else {
                                DrawIndString(kGameStrList, kStrNA);
                            }
                        } else {
                            if (shipClass[shipData[shipData[0].targetShip].type].shield <= 0)
                                DrawString(shieldString[kShieldsNone]);
                            else
                                DrawString(shieldString[kShieldsDown]);
                        }
                    }
                } else {
                    RGBForeColor(statusDimColor);
                    DrawString(shieldString[kShieldPercentLabel]);
                    DrawString("\p ");
                    RGBForeColor(statusBrightColor);
                    capacity = ShipShieldCapacity(&shipData[shipData[0].targetShip]);
                    if (shipData[shipData[0].targetShip].shield <= capacity) {
                        NumToString(shipData[shipData[0].targetShip].shield / capacity * 100.0, numBuf);
                        DrawString(numBuf);
                        DrawString("\p%");
                    } else {
                        DrawString("\p100%");
                    }
                }

                if (shipData[shipData[0].targetShip].govt >= 0) {
                    RGBForeColor(statusDimColor);
                    CE_SetPen(dstRect.right - CE_Scale(7) /* F12.28 */
                              - StringWidth(govtTargStrings[shipData[shipData[0].targetShip].govt]),
                              dstRect.bottom - CE_Scale(6));
                    DrawString(govtTargStrings[shipData[shipData[0].targetShip].govt]);
                } else {
                    if (shipData[shipData[0].targetShip].parentShip == 0
                        || shipData[shipData[0].targetShip].formerEscort >= 0) {
                        if (shipData[shipData[0].targetShip].aiType == kAITypeFighter
                            || shipData[shipData[0].targetShip].formerEscort == kFormerFighter) {
                            if (shipClass[shipData[shipData[0].targetShip].type].mass >= kMediumShipMass)
                                GetIndString(numBuf, kGameStrList, kStrEscort);
                            else
                                GetIndString(numBuf, kGameStrList, kStrFighter);
                        } else {
                            GetIndString(numBuf, kGameStrList, kStrEscort);
                        }
                        RGBForeColor(statusDimColor);
                        CE_SetPen(dstRect.right - CE_Scale(7) - StringWidth(numBuf), /* F12.26 */
                                  dstRect.bottom - CE_Scale(6));
                        DrawString(numBuf);
                    }
                }
            }
        }
    } else {
        RGBForeColor(statusDimColor);
        GetIndString(numBuf, kGameStrList, kStrNoTarget);
        DrawCenteredText(numBuf, dstRect.left, dstRect.right, dstRect.top + CE_Scale(47)); /* F12.20 */
    }

    RGBForeColor(blackColor);
    SWSetPortToWindow(gSpriteWorld);
    RGBForeColor(blackColor);
    if (preventStatusCopy == 0)
        CopyBits(GetGWCPixMap(&loadPort),
                 GetPortBitMapForCopyBits(GetCWindowGrafPort(gWind)),
                 &dstRect, &dstRect, srcCopy, NULL);
}

// FUNCTION: EVNOVA 0x00460ec0
void DrawStatusWeap(void)
{
    Str255 buf;
    Str255 numBuf;
    Rect dstRect;
    Rect srcRect;

    if (statusOffRect[kWeapRect].left >= statusOffRect[kWeapRect].right ||
        statusOffRect[kWeapRect].top >= statusOffRect[kWeapRect].bottom)
        return;
    SetGWorldContainer(&loadPort);
    TextFont(statusFontID);
    TextSize(statusFontSize[0]);
    srcRect = statusOffRect[kWeapRect];
    dstRect = srcRect;
    OffsetRect(&dstRect, GetCWindowPortRect(gWind)->right - ceStatusBarWidth, 0); /* F14.12 */
    CopyBits(GetGWCPixMap(&statusOffPort), GetGWCPixMap(&loadPort),
             &srcRect, &dstRect, srcCopy, NULL);
    if (shipData[0].selectedWeapon == -1) {
        RGBForeColor(statusDimColor);
        GetIndString(buf, kGameStrList, kStrNoSecondaryWeapon);
        DrawCenteredText(buf, dstRect.left, dstRect.right, dstRect.top + CE_Scale(12)); /* F12.29 */
    } else {
        RGBForeColor(statusBrightColor);
        if (weaponStats[shipData[0].selectedWeapon].ammoType == -1 ||
            (weaponStats[shipData[0].selectedWeapon].flags2 & kWeapNoAmmoDisplay) != 0) {
            DrawCenteredText(weapName[shipData[0].selectedWeapon], dstRect.left, /* F12.31 */
                             dstRect.right, dstRect.top + CE_Scale(12));
        } else if (weaponStats[shipData[0].selectedWeapon].ammoType > -kWeapAmmoFuelBase) {
            pstrcpy(buf, weapName[shipData[0].selectedWeapon]);
            PtoCstr(buf);
            strcat((char *)buf, " - ");
            if (weaponStats[shipData[0].selectedWeapon].ammoType >= 0 &&
                weaponStats[shipData[0].selectedWeapon].ammoType < kMaxWeapTypes &&
                weaponStats[shipData[0].selectedWeapon].guidance != kGuidanceBay)
                NumToString(
                    shipData[0].weap[weaponStats[shipData[0].selectedWeapon].ammoType].ammo,
                    numBuf);
            else
                NumToString(shipData[0].weap[shipData[0].selectedWeapon].ammo, numBuf);
            PtoCstr(numBuf);
            strcat((char *)buf, (char *)numBuf);
            CtoPstr((char *)buf);
            DrawCenteredText(buf, dstRect.left, dstRect.right, /* F12.32 */
                             dstRect.top + CE_Scale(12));
        } else if (weaponStats[shipData[0].selectedWeapon].ammoType <= -kWeapAmmoFuelBase) {
            DrawCenteredText(weapName[shipData[0].selectedWeapon], dstRect.left, /* F12.30 */
                             dstRect.right, dstRect.top + CE_Scale(12));
        }
    }
    RGBForeColor(blackColor);
    SWSetPortToWindow(gSpriteWorld);
    if (preventStatusCopy == 0) {
        CopyBits(GetGWCPixMap(&loadPort),
                 GetPortBitMapForCopyBits(GetCWindowGrafPort(gWind)),
                 &dstRect, &dstRect, srcCopy, NULL);
    }
}

// FUNCTION: EVNOVA 0x004612c0
void DrawStatusCargo(void)
{
    Rect dstRect;
    Str255 buf;
    Rect srcRect;
    short i;
    short j;
    short missionCargoCount;
    short junkCount;
    short missionCargoType;
    short junkIndex;

    if (statusOffRect[kCargoRect].left >= statusOffRect[kCargoRect].right ||
        statusOffRect[kCargoRect].top >= statusOffRect[kCargoRect].bottom)
        return;
    SetGWorldContainer(&loadPort);
    RGBForeColor(blackColor);
    TextFont(statusFontID);
    TextSize(statusFontSize[0]);
    srcRect = statusOffRect[kCargoRect];
    dstRect = srcRect;
    OffsetRect(&dstRect, GetCWindowPortRect(gWind)->right - ceStatusBarWidth, 0); /* F14.13 */
    CopyBits(GetGWCPixMap(&statusOffPort), GetGWCPixMap(&loadPort),
             &srcRect, &dstRect, srcCopy, NULL);
    for (i = 0; i <= kLastCommodity; i++) {
        if (shipData[0].cargo[i] > 0) {
            RGBForeColor(statusDimColor);
            MoveTo(dstRect.left + 3, dstRect.top + (i + 1) * 14 - 2);
            DrawString(statusCargoName[i]);
            RGBForeColor(statusBrightColor);
            MoveTo(dstRect.left + 41, dstRect.top + (i + 1) * 14 - 2);
            NumToString(shipData[0].cargo[i], buf);
            DrawString(buf);
        }
    }
    CE_SetPen(dstRect.left + CE_Scale(77), dstRect.top + CE_Scale(12)); /* F12.33 */
    RGBForeColor(statusDimColor);
    DrawIndString(kGameStrList, kStrFree);
    CE_SetPen(dstRect.left + CE_Scale(110), dstRect.top + CE_Scale(12)); /* F12.34 */
    RGBForeColor(statusBrightColor);
    missionCargoCount = TotalFleetHolds() - TotalCargo(shipData);
    if (missionCargoCount < 0)
        missionCargoCount = 0;
    NumToString(missionCargoCount, buf);
    DrawString(buf);
    missionCargoCount = 0;
    junkCount = 0;
    missionCargoType = -1;
    junkIndex = -1;
    for (j = 0; j < kMaxActiveMissions; j++) {
        if (currentMissionObjectives[j].active != 0 && currentMissions[j].cargoLoaded != 0 &&
            currentMissions[j].cargoType != -1) {
            if (missionCargoCount == 0)
                missionCargoType = currentMissions[j].cargoType;
            missionCargoCount++;
        }
    }
    for (i = 0; i < kMaxJunks; i++) {
        if (junkData[i].held > 0) {
            if (junkCount == 0)
                junkIndex = i;
            junkCount++;
        }
    }
    if (missionCargoCount > 0 || junkCount > 0) {
        CE_SetPen(dstRect.left + CE_Scale(77), dstRect.top + CE_Scale(30)); /* F12.37 */
        RGBForeColor(statusDimColor);
        DrawIndString(kGameStrList, kStrSpecial);
        CE_SetPen(dstRect.left + CE_Scale(87), dstRect.top + CE_Scale(46)); /* F12.38 */
        RGBForeColor(statusBrightColor);
        if (missionCargoCount == 1) {
            DrawString(cargoAbbrev[missionCargoType]);
        } else {
            if (junkCount == 1) {
                strcpy((char *)buf, junkData[junkIndex].abbrev);
                CtoPstr((char *)buf);
                DrawString(buf);
            } else {
                DrawIndString(kGameStrList, kStrMultiple);
            }
        }
    }
    CE_SetPen(dstRect.left + CE_Scale(77), dstRect.top + CE_Scale(66)); /* F12.35 */
    RGBForeColor(statusDimColor);
    pstrcpy(buf, creditsString);
    if (buf[0] != 0)
        buf[1] = toupper(buf[1]);
    DrawString(buf);
    DrawString("\p:");
    CE_SetPen(dstRect.left + CE_Scale(87), dstRect.top + CE_Scale(82)); /* F12.36 */
    RGBForeColor(statusBrightColor);
    DrawCommaNumber(shipData[0].credits);
    RGBForeColor(blackColor);
    SWSetPortToWindow(gSpriteWorld);
    if (preventStatusCopy == 0) {
        CopyBits(GetGWCPixMap(&loadPort),
                 GetPortBitMapForCopyBits(GetCWindowGrafPort(gWind)),
                 &dstRect, &dstRect, srcCopy, NULL);
    }
}
