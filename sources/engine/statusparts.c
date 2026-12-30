// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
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
#include "cefix.h"
#include "burgermath.h"

// FUNCTION: EVNOVA 0x0045e400
// MAC: _DrawStatusNav i386 0x00049f43 ppc 0x00052bcc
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
    ForeColor(blackColor);
    CopyRect(&srcRect, &statusOffRect[kNavRect]);
    dstRect = srcRect;
#ifdef CEFIX /* F14.07 */
    OffsetRect(&dstRect, GetCWindowPortRect(gWind)->right - ceStatusBarWidth, 0);
#else
    OffsetRect(&dstRect, GetCWindowPortRect((WindowRef)gWind)->right - kStatusBarWidth, 0);
#endif
    CopyBits(GWorldContainerPixMap(&statusOffPort), GWorldContainerBits(&loadPort),
             &srcRect, &dstRect, srcCopy, NULL);
    TextFont(statusFontID);
    TextSize(statusFontSize[0]);

    if (shipData[0].navTargetKind == -1) {
        RGBForeColor(statusDimColor);
        GetIndString(buf, kGameStrList, kStrNavSystemOff);
#ifdef CEFIX /* F12.11 */
        DrawCenteredText(buf, dstRect.left, dstRect.right, dstRect.top + CE_Scale(22));
#else
        DrawCenteredText(buf, dstRect.left, dstRect.right, dstRect.top + 22);
#endif
    }
    if (shipData[0].navTargetKind == kNavTargetStellar) {
        RGBForeColor(statusDimColor);
        GetIndString(buf, kGameStrList, kStrStellarNavigation);
#ifdef CEFIX /* F12.12 */
        DrawCenteredText(buf, dstRect.left, dstRect.right, dstRect.top + CE_Scale(12));
#else
        DrawCenteredText(buf, dstRect.left, dstRect.right, dstRect.top + 12);
#endif
        if (shipData[0].targetStellar != -1) {
            RGBForeColor(statusBrightColor);
#ifdef CEFIX /* F12.13 */
            DrawCenteredText((StringPtr)stellarData[shipData[0].targetStellar].name,
                             dstRect.left, dstRect.right, dstRect.top + CE_Scale(29));
#else
            DrawCenteredText((StringPtr)stellarData[shipData[0].targetStellar].name,
                             dstRect.left, dstRect.right, dstRect.top + 29);
#endif
        } else {
            RGBForeColor(statusDimColor);
            GetIndString(buf, kGameStrList, kStrNoDestination);
#ifdef CEFIX /* F12.14 */
            DrawCenteredText(buf, dstRect.left, dstRect.right, dstRect.top + CE_Scale(29));
#else
            DrawCenteredText(buf, dstRect.left, dstRect.right, dstRect.top + 29);
#endif
        }
    }
    if (shipData[0].navTargetKind == kNavTargetLink) {
        if (shipData[0].jumpTimer > 0.0f)
            RGBForeColor(statusBrightColor);
        else
            RGBForeColor(statusDimColor);
        GetIndString(buf, kGameStrList, kStrHyperspace);
#ifdef CEFIX /* F12.10 */
        DrawCenteredText(buf, dstRect.left, dstRect.right, dstRect.top + CE_Scale(12));
#else
        DrawCenteredText(buf, dstRect.left, dstRect.right, dstRect.top + 12);
#endif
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
#ifdef CEFIX /* F12.15 */
                DrawCenteredText(systemData[systemData[shipData[0].curSystem]
                                       .links[shipData[0].targetStellar]].name,
                                 dstRect.left, dstRect.right, dstRect.top + CE_Scale(29));
#else
                DrawCenteredText(systemData[i].name,
                                 dstRect.left, dstRect.right, dstRect.top + 29);
#endif
            } else {
                GetIndString(buf, kGameStrList, kStrUnexploredSystem);
#ifdef CEFIX /* F12.15 */
                DrawCenteredText(buf, dstRect.left, dstRect.right, dstRect.top + CE_Scale(29));
#else
                DrawCenteredText(buf, dstRect.left, dstRect.right, dstRect.top + 29);
#endif
            }
        } else {
            RGBForeColor(statusDimColor);
            GetIndString(buf, kGameStrList, kStrNoDestination);
#ifdef CEFIX /* F12.15 */
            DrawCenteredText(buf, dstRect.left, dstRect.right, dstRect.top + CE_Scale(29));
#else
            DrawCenteredText(buf, dstRect.left, dstRect.right, dstRect.top + 29);
#endif
        }
    }

    ForeColor(blackColor);
    SWSetPortToWindow(gSpriteWorld);
    if (preventStatusCopy == 0)
        CopyBits(GWorldContainerBits(&loadPort),
                 GetPortBitMapForCopyBits(GetCWindowGrafPort((WindowRef)gWind)),
                 &dstRect, &dstRect, srcCopy, NULL);
}

// FUNCTION: EVNOVA 0x0045e9c0
// MAC: _DrawStatusShield i386 0x0004a452 ppc 0x000530b8
void DrawStatusShield(void)
{
    Rect dstRect;
    Rect srcRect;
    Rect barRect;
    float cap;

    SetGWorldContainer(&loadPort);
    if (statusOffRect[kShieldRect].right > statusOffRect[kShieldRect].left &&
        statusOffRect[kShieldRect].bottom > statusOffRect[kShieldRect].top) {
#if !TARGET_OS_MAC && NOVA_VER <= 10006
        srcRect.top = statusOffRect[kShieldRect].top;
        srcRect.left = statusOffRect[kShieldRect].left;
        srcRect.bottom = statusOffRect[kShieldRect].bottom;
        srcRect.right = statusOffRect[kShieldRect].right;
#else
        CopyRect(&srcRect, &statusOffRect[kShieldRect]);
#endif
        dstRect = srcRect;
#ifdef CEFIX /* F14.08 */
        OffsetRect(&dstRect, GetCWindowPortRect(gWind)->right - ceStatusBarWidth, 0);
#else
        OffsetRect(&dstRect, GetCWindowPortRect((WindowRef)gWind)->right - kStatusBarWidth, 0);
#endif
        CopyBits(GWorldContainerPixMap(&statusOffPort), GWorldContainerBits(&loadPort),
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
            ForeColor(blackColor);
        }
        ForeColor(blackColor);
        SWSetPortToWindow(gSpriteWorld);
        if (gSpriteWorld->fastBlit != 0 && preventStatusCopy == 0) {
            barRect = dstRect;
#if TARGET_API_MAC_CARBON
            OffsetRect(&barRect, GetCWindowPortRect(gWind)->left, GetCWindowPortRect(gWind)->top);
#endif
            CopyBits(GWorldContainerBits(&loadPort),
                     GetPortBitMapForCopyBits(GetCWindowGrafPort((WindowRef)gWind)),
                     &dstRect, &barRect, srcCopy, NULL);
        }
    }

    SetGWorldContainer(&loadPort);
    if (statusOffRect[kArmorRect].right > statusOffRect[kArmorRect].left &&
        statusOffRect[kArmorRect].bottom > statusOffRect[kArmorRect].top) {
#if !TARGET_OS_MAC && NOVA_VER <= 10006
        srcRect.top = statusOffRect[kArmorRect].top;
        srcRect.right = statusOffRect[kArmorRect].right;
        srcRect.bottom = statusOffRect[kArmorRect].bottom;
        srcRect.left = statusOffRect[kArmorRect].left;
#else
        CopyRect(&srcRect, &statusOffRect[kArmorRect]);
#endif
        dstRect = srcRect;
#ifdef CEFIX /* F14.09 */
        OffsetRect(&dstRect, GetCWindowPortRect(gWind)->right - ceStatusBarWidth, 0);
#else
        OffsetRect(&dstRect, GetCWindowPortRect((WindowRef)gWind)->right - kStatusBarWidth, 0);
#endif
        CopyBits(GWorldContainerPixMap(&statusOffPort), GWorldContainerBits(&loadPort),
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
            ForeColor(blackColor);
        }
        ForeColor(blackColor);
        SWSetPortToWindow(gSpriteWorld);
        if (gSpriteWorld->fastBlit != 0 && preventStatusCopy == 0) {
            barRect = dstRect;
#if TARGET_API_MAC_CARBON
            OffsetRect(&barRect, GetCWindowPortRect(gWind)->left, GetCWindowPortRect(gWind)->top);
#endif
            CopyBits(GWorldContainerBits(&loadPort),
                     GetPortBitMapForCopyBits(GetCWindowGrafPort((WindowRef)gWind)),
                     &dstRect, &barRect, srcCopy, NULL);
        }
    }
}

// FUNCTION: EVNOVA 0x0045efe0
// MAC: _DrawStatusFuel i386 0x0004a8ff ppc 0x0005366c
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
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    srcRect.top = statusOffRect[kFuelRect].top;
    srcRect.right = statusOffRect[kFuelRect].right;
    srcRect.bottom = statusOffRect[kFuelRect].bottom;
    srcRect.left = statusOffRect[kFuelRect].left;
#else
    CopyRect(&srcRect, &statusOffRect[kFuelRect]);
#endif
    dstRect = srcRect;
#ifdef CEFIX /* F14.10 */
    OffsetRect(&dstRect, GetCWindowPortRect(gWind)->right - ceStatusBarWidth, 0);
#else
    OffsetRect(&dstRect, GetCWindowPortRect((WindowRef)gWind)->right - kStatusBarWidth, 0);
#endif
    CopyBits(GWorldContainerPixMap(&statusOffPort), GWorldContainerBits(&loadPort),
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
    ForeColor(blackColor);
    SWSetPortToWindow(gSpriteWorld);
    if (gSpriteWorld->fastBlit != 0 && preventStatusCopy == 0) {
        barRect = dstRect;
#if TARGET_API_MAC_CARBON
        OffsetRect(&barRect, GetCWindowPortRect(gWind)->left, GetCWindowPortRect(gWind)->top);
#endif
        CopyBits(GWorldContainerBits(&loadPort),
                 GetPortBitMapForCopyBits(GetCWindowGrafPort((WindowRef)gWind)),
                 &dstRect, &barRect, srcCopy, NULL);
    }
}

// FUNCTION: EVNOVA 0x0045f530
// MAC: _DrawStatusTarg i386 0x0004ace1 ppc 0x00053ba4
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
#if NOVA_VER > 10001
    Boolean waiting;
#endif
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

#if !TARGET_OS_MAC && NOVA_VER <= 10006
    srcRect.top = statusOffRect[kTargRect].top;
    srcRect.right = statusOffRect[kTargRect].right;
    srcRect.bottom = statusOffRect[kTargRect].bottom;
    srcRect.left = statusOffRect[kTargRect].left;
#else
    srcRect = statusOffRect[kTargRect];
#endif
    dstRect = srcRect;
#ifdef CEFIX /* F14.11 */
    OffsetRect(&dstRect, GetCWindowPortRect(gWind)->right - ceStatusBarWidth, 0);
#else
    OffsetRect(&dstRect, GetCWindowPortRect((WindowRef)gWind)->right - kStatusBarWidth, 0);
#endif
    ForeColor(blackColor);
    CopyBits(GWorldContainerPixMap(&statusOffPort), GWorldContainerBits(&loadPort),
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
        DrawLiteral("hg: ");
        RGBForeColor(statusBrightColor);
        DrawHighGoalAbbreviation(shipData[shipData[0].targetShip].aiState);

        MoveTo(dstRect.left + 70, dstRect.top + 40);
        RGBForeColor(statusDimColor);
        DrawLiteral("lg: ");
        RGBForeColor(statusBrightColor);
        DrawLowGoalAbbreviation(shipData[shipData[0].targetShip].aiSubstate);

        MoveTo(dstRect.left + 5, dstRect.top + 55);
        RGBForeColor(statusDimColor);
        DrawLiteral("tnav: ");
        RGBForeColor(statusBrightColor);
        NumToString(shipData[shipData[0].targetShip].targetStellar, numBuf);
        DrawString(numBuf);

        MoveTo(dstRect.left + 70, dstRect.top + 55);
        RGBForeColor(statusDimColor);
        DrawLiteral("twep: ");
        RGBForeColor(statusBrightColor);
        NumToString(shipData[shipData[0].targetShip].targetShip, numBuf);
        DrawString(numBuf);

        MoveTo(dstRect.left + 5, dstRect.top + 70);
        RGBForeColor(statusDimColor);
        DrawLiteral("cnt: ");
        RGBForeColor(statusBrightColor);
        NumToString(shipData[shipData[0].targetShip].aiTimer, numBuf);
        DrawString(numBuf);

        MoveTo(dstRect.left + 70, dstRect.top + 70);
        RGBForeColor(statusDimColor);
        DrawLiteral("wp: ");
        RGBForeColor(statusBrightColor);
        NumToString(shipData[shipData[0].targetShip].selectedWeapon, numBuf);
        DrawString(numBuf);

        MoveTo(dstRect.left + 5, dstRect.top + 85);
        RGBForeColor(statusDimColor);
        DrawLiteral("swl: ");
        RGBForeColor(statusBrightColor);
        NumToString(AIFindSwarmLeader(&shipData[shipData[0].targetShip]), numBuf);
        DrawString(numBuf);

        MoveTo(dstRect.left + 55, dstRect.top + 85);
        RGBForeColor(statusDimColor);
        DrawLiteral("ai: ");
        RGBForeColor(statusBrightColor);
        NumToString(shipData[shipData[0].targetShip].aiType, numBuf);
        DrawString(numBuf);
        if (shipData[shipData[0].targetShip].defenseStellar != -1) {
            DrawLiteral("d");
        } else {
            if ((shipClass[shipData[shipData[0].targetShip].type].flags3 & kShipMiner) != 0 &&
                shipData[shipData[0].targetShip].parentShip == -1) {
                DrawLiteral("m");
            } else if (shipData[shipData[0].targetShip].aiType == kAITypeWarship &&
                       shipData[shipData[0].targetShip].govt != -1 &&
                       (govtData[shipData[shipData[0].targetShip].govt].flags & kGovtPlunders) != 0) {
                DrawLiteral("p");
            }
        }

        MoveTo(dstRect.left + 120, dstRect.top + 85);
        RGBForeColor(statusDimColor);
        DrawLiteral("fl: ");
        RGBForeColor(statusBrightColor);
        NumToString(shipData[shipData[0].targetShip].formLeader, numBuf);
        DrawString(numBuf);

        MoveTo(dstRect.left + 150, dstRect.top + 85);
        RGBForeColor(statusDimColor);
        DrawLiteral("sl: ");
        RGBForeColor(statusBrightColor);
        NumToString(shipData[shipData[0].targetShip].swarmLeader, numBuf);
        DrawString(numBuf);

        if (shipData[shipData[0].targetShip].parentShip != -1) {
            MoveTo(dstRect.left + 85, dstRect.top + 85);
            if (shipData[shipData[0].targetShip].parentShip == 0)
                ForeColor(cyanColor);
            else
                RGBForeColor(statusDimColor);
            DrawLiteral("or: ");
            RGBForeColor(statusBrightColor);
            if (shipData[shipData[0].targetShip].escortOrder == kOrderFormation)
                DrawLiteral("form");
            else if (shipData[shipData[0].targetShip].escortOrder == kOrderDefend)
                DrawLiteral("def");
            else if (shipData[shipData[0].targetShip].escortOrder == kOrderAttack)
                DrawLiteral("atk");
            else if (shipData[shipData[0].targetShip].escortOrder == kOrderHold)
                DrawLiteral("wait");
            else if (shipData[shipData[0].targetShip].escortOrder == kOrderRegroup)
                DrawLiteral("ret");
            else {
                NumToString(shipData[shipData[0].targetShip].escortOrder, numBuf);
                DrawString(numBuf);
            }
        }

        MoveTo(dstRect.left + 45, dstRect.top + 100);
        RGBForeColor(statusBrightColor);
        if (shipData[shipData[0].targetShip].defenseStellar != -1) {
            DrawLiteral("Df "); /* BUG: "gov: " is drawn over it, and over "Sp" */
        } else {
            if (shipData[shipData[0].targetShip].specialMission != -1)
                DrawLiteral("Sp");
        }

        MoveTo(dstRect.left + 45, dstRect.top + 100);
        RGBForeColor(statusDimColor);
        DrawLiteral("gov: ");
        RGBForeColor(statusBrightColor);
        NumToString(shipData[shipData[0].targetShip].govt, numBuf);
        DrawString(numBuf);

        MoveTo(dstRect.left + 5, dstRect.top + 100);
        RGBForeColor(statusDimColor);
        DrawLiteral("t: ");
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
#ifdef CEFIX /* F12.16 */
            DrawCenteredText((unsigned char *)
                             currentMissions[shipData[shipData[0].targetShip].specialMission].shipName,
                             dstRect.left, dstRect.right,
                             dstRect.top + CE_Scale(16));
#else
            DrawCenteredText((unsigned char *)
                             currentMissions[shipData[shipData[0].targetShip].specialMission].shipName,
                             dstRect.left, dstRect.right,
                             dstRect.top + 16);
#endif
        } else {
#ifdef CEFIX /* F12.21-22 */
            if (shipData[shipData[0].targetShip].persType != -1)
                DrawCenteredText((unsigned char *)
                                 personData[shipData[shipData[0].targetShip].persType].name,
                                 dstRect.left, dstRect.right,
                                 dstRect.top + CE_Scale(16));
            else
                DrawCenteredText(shipClass[shipData[shipData[0].targetShip].type].name, dstRect.left,
                                 dstRect.right, dstRect.top + CE_Scale(16));
#else
            if (shipData[shipData[0].targetShip].persType != -1)
                DrawCenteredText((unsigned char *)
                                 personData[shipData[shipData[0].targetShip].persType].name,
                                 dstRect.left, dstRect.right,
                                 dstRect.top + 16);
            else
                DrawCenteredText(shipClass[shipData[shipData[0].targetShip].type].name, dstRect.left,
                                 dstRect.right, dstRect.top + 16);
#endif
        }

        h = (dstRect.left + dstRect.right) / 2;
        v = (dstRect.top + dstRect.bottom) / 2;
#ifdef CEFIX /* F12.17 */
        SetRect(&picRect, h - CE_Scale(64), v - CE_Scale(32), h + CE_Scale(64), v + CE_Scale(32));
#else
        SetRect(&picRect, h - 64, v - 32, h + 64, v + 32);
#endif
        ForeColor(blackColor);
#if NOVA_VER > 10000
        h = shipClass[shipData[shipData[0].targetShip].type].targetPictID;
#else
        h = shipClass[shipData[shipData[0].targetShip].type].spriteIndex;
#endif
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
#ifdef CEFIX /* F12.18 */
        DrawCenteredText(buf, dstRect.left, dstRect.right, dstRect.top + CE_Scale(29));
#else
        DrawCenteredText(buf, dstRect.left, dstRect.right, dstRect.top + 29);
#endif
        TextSize(statusFontSize[0]);
        ForeColor(blackColor);

        if (shipData[shipData[0].targetShip].persType == kPersCaptainHector) {
            RGBForeColor(statusBrightColor);
#ifdef CEFIX /* F12.23 */
            DrawLiteralCentered("Ambrosia", dstRect.left, dstRect.right, dstRect.bottom - CE_Scale(6));
#else
            DrawLiteralCentered("Ambrosia", dstRect.left, dstRect.right, dstRect.bottom - 6);
#endif
        } else if ((shipClass[shipData[shipData[0].targetShip].type].flags & kShipHideStatus) != 0) {
            if (shipData[shipData[0].targetShip].govt >= 0) {
                RGBForeColor(statusDimColor);
                MoveTo(dstRect.left + 87, dstRect.bottom - 6); /* unused: DrawCenteredText moves the pen */
#ifdef CEFIX /* F12.19 */
                DrawCenteredText(govtTargStrings[shipData[shipData[0].targetShip].govt], dstRect.left,
                                 dstRect.right, dstRect.bottom - CE_Scale(6));
#else
                DrawCenteredText(govtTargStrings[shipData[shipData[0].targetShip].govt], dstRect.left,
                                 dstRect.right, dstRect.bottom - 6);
#endif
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
#ifdef CEFIX /* F12.24 */
                    DrawCenteredText(govtTargStrings[shipData[shipData[0].targetShip].govt], dstRect.left,
                                     dstRect.right, dstRect.bottom - CE_Scale(6));
#else
                    DrawCenteredText(govtTargStrings[shipData[shipData[0].targetShip].govt], dstRect.left,
                                     dstRect.right, dstRect.bottom - 6);
#endif
                }
            } else {
#ifdef CEFIX /* F12.25 */
                CE_SetPen(dstRect.left + CE_Scale(5), dstRect.bottom - CE_Scale(6));
#else
                MoveTo(dstRect.left + 5, dstRect.bottom - 6);
#endif
                if (shipData[shipData[0].targetShip].shield <= 0.0f
                    || IsDisabled(&shipData[shipData[0].targetShip])) {
                    RGBForeColor(statusBrightColor);
#ifdef CEFIX /* F12.27 */
                    CE_SetPen(dstRect.left + CE_Scale(5), dstRect.bottom - CE_Scale(6));
#else
                    MoveTo(dstRect.left + 5, dstRect.bottom - 6);
#endif
                    if (IsDisabled(&shipData[shipData[0].targetShip])) {
#if NOVA_VER > 10001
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
                            DrawStatusString(kStrWaiting);
                        else
#endif
                            DrawStatusString(kStrDisabled);
                    } else {
                        if ((shipClass[shipData[shipData[0].targetShip].type].flags & kShipShowArmorPercent)
                            != 0) {
                            RGBForeColor(statusDimColor);
                            DrawString(armorString[kArmorLabel]);
                            DrawLiteral(" ");
                            RGBForeColor(statusBrightColor);
                            capacity = ShipArmorCapacity(&shipData[shipData[0].targetShip]);
                            if (capacity > 0.0) {
#if NOVA_VER > 10000
#if NOVA_VER <= 10004
                                if (shipData[shipData[0].targetShip].armor < 0.0f) {
#else
                                if (shipData[shipData[0].targetShip].armor <= 0.0f) {
#endif
                                    DrawLiteral("0%");
                                } else
#endif
                                if (shipData[shipData[0].targetShip].armor <= capacity) {
                                    NumToString(shipData[shipData[0].targetShip].armor * 100.0f / capacity,
                                                numBuf);
                                    DrawString(numBuf);
                                    DrawLiteral("%");
                                } else {
                                    DrawLiteral("100%");
                                }
                            } else {
                                DrawStatusString(kStrNA);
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
                    DrawLiteral(" ");
                    RGBForeColor(statusBrightColor);
                    capacity = ShipShieldCapacity(&shipData[shipData[0].targetShip]);
                    if (shipData[shipData[0].targetShip].shield <= capacity) {
                        NumToString(shipData[shipData[0].targetShip].shield / capacity * 100.0, numBuf);
                        DrawString(numBuf);
                        DrawLiteral("%");
                    } else {
                        DrawLiteral("100%");
                    }
                }

                if (shipData[shipData[0].targetShip].govt >= 0) {
                    RGBForeColor(statusDimColor);
#ifdef CEFIX /* F12.28 */
                    CE_SetPen(dstRect.right - CE_Scale(7)
                              - StringWidth(govtTargStrings[shipData[shipData[0].targetShip].govt]),
                              dstRect.bottom - CE_Scale(6));
#else
                    MoveTo(dstRect.right - 7
                           - StringWidth(govtTargStrings[shipData[shipData[0].targetShip].govt]),
                           dstRect.bottom - 6);
#endif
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
#ifdef CEFIX /* F12.26 */
                        CE_SetPen(dstRect.right - CE_Scale(7) - StringWidth(numBuf),
                                  dstRect.bottom - CE_Scale(6));
#else
                        MoveTo(dstRect.right - 7 - StringWidth(numBuf), dstRect.bottom - 6);
#endif
                        DrawString(numBuf);
                    }
                }
            }
        }
    } else {
        RGBForeColor(statusDimColor);
        GetIndString(numBuf, kGameStrList, kStrNoTarget);
#ifdef CEFIX /* F12.20 */
        DrawCenteredText(numBuf, dstRect.left, dstRect.right, dstRect.top + CE_Scale(47));
#else
        DrawCenteredText(numBuf, dstRect.left, dstRect.right, dstRect.top + 47);
#endif
    }

    ForeColor(blackColor);
    SWSetPortToWindow(gSpriteWorld);
    ForeColor(blackColor);
    if (preventStatusCopy == 0)
        CopyBits(GWorldContainerBits(&loadPort),
                 GetPortBitMapForCopyBits(GetCWindowGrafPort((WindowRef)gWind)),
                 &dstRect, &dstRect, srcCopy, NULL);
}

// FUNCTION: EVNOVA 0x00460ec0
// MAC: _DrawStatusWeap i386 0x0004c00a ppc 0x00054e90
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
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    srcRect.top = statusOffRect[kWeapRect].top;
    srcRect.right = statusOffRect[kWeapRect].right;
    srcRect.bottom = statusOffRect[kWeapRect].bottom;
    srcRect.left = statusOffRect[kWeapRect].left;
#else
    srcRect = statusOffRect[kWeapRect];
#endif
    dstRect = srcRect;
#ifdef CEFIX /* F14.12 */
    OffsetRect(&dstRect, GetCWindowPortRect(gWind)->right - ceStatusBarWidth, 0);
#else
    OffsetRect(&dstRect, GetCWindowPortRect((WindowRef)gWind)->right - kStatusBarWidth, 0);
#endif
    CopyBits(GWorldContainerPixMap(&statusOffPort), GWorldContainerBits(&loadPort),
             &srcRect, &dstRect, srcCopy, NULL);
    if (shipData[0].selectedWeapon == -1) {
        RGBForeColor(statusDimColor);
        GetIndString(buf, kGameStrList, kStrNoSecondaryWeapon);
#ifdef CEFIX /* F12.29 */
        DrawCenteredText(buf, dstRect.left, dstRect.right, dstRect.top + CE_Scale(12));
#else
        DrawCenteredText(buf, dstRect.left, dstRect.right, dstRect.top + 12);
#endif
    } else {
        RGBForeColor(statusBrightColor);
        if (weaponStats[shipData[0].selectedWeapon].ammoType == -1 ||
            (weaponStats[shipData[0].selectedWeapon].flags2 & kWeapNoAmmoDisplay) != 0) {
#ifdef CEFIX /* F12.31 */
            DrawCenteredText(weapName[shipData[0].selectedWeapon], dstRect.left,
                             dstRect.right, dstRect.top + CE_Scale(12));
#else
            DrawCenteredText(weapName[shipData[0].selectedWeapon], dstRect.left,
                             dstRect.right, dstRect.top + 12);
#endif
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
#ifdef CEFIX /* F12.32 */
            DrawCenteredText(buf, dstRect.left, dstRect.right,
                             dstRect.top + CE_Scale(12));
#else
            DrawCenteredText(buf, dstRect.left, dstRect.right,
                             dstRect.top + 12);
#endif
        } else if (weaponStats[shipData[0].selectedWeapon].ammoType <= -kWeapAmmoFuelBase) {
#ifdef CEFIX /* F12.30 */
            DrawCenteredText(weapName[shipData[0].selectedWeapon], dstRect.left,
                             dstRect.right, dstRect.top + CE_Scale(12));
#else
            DrawCenteredText(weapName[shipData[0].selectedWeapon], dstRect.left,
                             dstRect.right, dstRect.top + 12);
#endif
        }
    }
    ForeColor(blackColor);
    SWSetPortToWindow(gSpriteWorld);
    if (preventStatusCopy == 0) {
        CopyBits(GWorldContainerBits(&loadPort),
                 GetPortBitMapForCopyBits(GetCWindowGrafPort((WindowRef)gWind)),
                 &dstRect, &dstRect, srcCopy, NULL);
    }
}

// FUNCTION: EVNOVA 0x004612c0
// MAC: _DrawStatusCargo i386 0x0004c313 ppc 0x00055174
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
    ForeColor(blackColor);
    TextFont(statusFontID);
    TextSize(statusFontSize[0]);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    srcRect.left = statusOffRect[kCargoRect].left;
    srcRect.top = statusOffRect[kCargoRect].top;
    srcRect.right = statusOffRect[kCargoRect].right;
    srcRect.bottom = statusOffRect[kCargoRect].bottom;
#else
    srcRect = statusOffRect[kCargoRect];
#endif
    dstRect = srcRect;
#ifdef CEFIX /* F14.13 */
    OffsetRect(&dstRect, GetCWindowPortRect(gWind)->right - ceStatusBarWidth, 0);
#else
    OffsetRect(&dstRect, GetCWindowPortRect((WindowRef)gWind)->right - kStatusBarWidth, 0);
#endif
    CopyBits(GWorldContainerPixMap(&statusOffPort), GWorldContainerBits(&loadPort),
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
#ifdef CEFIX /* F12.33 */
    CE_SetPen(dstRect.left + CE_Scale(77), dstRect.top + CE_Scale(12));
#else
    MoveTo(dstRect.left + 77, dstRect.top + 12);
#endif
    RGBForeColor(statusDimColor);
    DrawStatusString(kStrFree);
#ifdef CEFIX /* F12.34 */
    CE_SetPen(dstRect.left + CE_Scale(110), dstRect.top + CE_Scale(12));
#else
    MoveTo(dstRect.left + 110, dstRect.top + 12);
#endif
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
#ifdef CEFIX /* F12.37 */
        CE_SetPen(dstRect.left + CE_Scale(77), dstRect.top + CE_Scale(30));
#else
        MoveTo(dstRect.left + 77, dstRect.top + 30);
#endif
        RGBForeColor(statusDimColor);
        DrawStatusString(kStrSpecial);
#ifdef CEFIX /* F12.38 */
        CE_SetPen(dstRect.left + CE_Scale(87), dstRect.top + CE_Scale(46));
#else
        MoveTo(dstRect.left + 87, dstRect.top + 46);
#endif
        RGBForeColor(statusBrightColor);
        if (missionCargoCount == 1) {
            DrawString(cargoAbbrev[missionCargoType]);
        } else {
            if (junkCount == 1) {
#if !TARGET_OS_MAC && NOVA_VER <= 10006
                DrawCString(junkData[junkIndex].abbrev);
#else
                strcpy((char *)buf, junkData[junkIndex].abbrev);
                CtoPstr((char *)buf);
                DrawString(buf);
#endif
            } else {
                DrawStatusString(kStrMultiple);
            }
        }
    }
#ifdef CEFIX /* F12.35 */
    CE_SetPen(dstRect.left + CE_Scale(77), dstRect.top + CE_Scale(66));
#else
    MoveTo(dstRect.left + 77, dstRect.top + 66);
#endif
    RGBForeColor(statusDimColor);
    pstrcpy(buf, creditsString);
    if (buf[0] != 0)
        buf[1] = toupper(buf[1]);
    DrawString(buf);
    DrawLiteral(":");
#ifdef CEFIX /* F12.36 */
    CE_SetPen(dstRect.left + CE_Scale(87), dstRect.top + CE_Scale(82));
#else
    MoveTo(dstRect.left + 87, dstRect.top + 82);
#endif
    RGBForeColor(statusBrightColor);
    DrawCommaNumber(shipData[0].credits);
    ForeColor(blackColor);
    SWSetPortToWindow(gSpriteWorld);
    if (preventStatusCopy == 0) {
        CopyBits(GWorldContainerBits(&loadPort),
                 GetPortBitMapForCopyBits(GetCWindowGrafPort((WindowRef)gWind)),
                 &dstRect, &dstRect, srcCopy, NULL);
    }
#if NOVA_VER > 10010
    if (!useLegacyRenderingPipeline)
        QDFlushPortBuffer(GetWindowPort(gWind), NULL);
#endif
}
