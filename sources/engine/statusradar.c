// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* the status bar's radar */
#include <math.h>
#include <stddef.h>

#include "macport.h"
#include "gametypes.h"
#include "shipobj.h"
#include "gameconst.h"
#include "dialogs.h"
#include "gameutil.h"
#include "player.h"
#include "render.h"
#include "ships.h"
#include "stellar.h"
#include "space.h"
#include "resources.h"
#include "ai.h"
#include "game.h"
#include "missions.h"
#include "cefix.h"

#define kRadarScale         0.03125     /* 1/32: system units to radar pixels */
#define kRadarArrowDist     7000000.0   /* squared: farther out, an arrow shows the way back */

// FUNCTION: EVNOVA 0x0045d600
// MAC: _DrawStatusRadar i386 0x000496e0 ppc 0x000520ec
void DrawStatusRadar(Boolean blank)
{
    Rect dstRect;
    Rect srcRect;
    Rect blipRect;
    FloatPoint tip;
    FloatPoint barb;
    float dist;
    RGBColor color;
    int32_t cx;
    int32_t cy;
    Boolean hasIFF;
    Boolean hasDensity;
    Boolean visible;
    int32_t i;
    int32_t stellar;
    int32_t n;
    int32_t stellars;

    if (statusOffRect[kRadarRect].left >= statusOffRect[kRadarRect].right ||
        statusOffRect[kRadarRect].top >= statusOffRect[kRadarRect].bottom)
        return;
    if (playerIsLanded)
        blank = 1;
    hasIFF = HasIFF(shipData);
    hasDensity = HasDensityScanner(shipData);
    SetGWorldContainer(&loadPort);
    CopyRect(&srcRect, &statusOffRect[kRadarRect]);
    dstRect = srcRect;
#ifdef CEFIX /* F14.06 */
    OffsetRect(&dstRect, GetCWindowPortRect(gWind)->right - ceStatusBarWidth, 0);
#else
    OffsetRect(&dstRect, GetCWindowPortRect((WindowRef)gWind)->right - kStatusBarWidth, 0);
#endif
    if (!blank && interferenceThisFrame != 0) {
        cx = Rand(kRadarStaticFrames);
        if (staticPat[cx] != NULL)
            FillCRect(&dstRect, staticPat[cx]);
    } else {
        ForeColor(blackColor);
        if (hasIFF)
            PaintRect(&dstRect);
        else
            CopyBits(GWorldContainerPixMap(&statusOffPort), GWorldContainerBits(&loadPort),
                     &srcRect, &dstRect, srcCopy, NULL);
        cx = (dstRect.left + dstRect.right) * 0.5;
        cy = (dstRect.top + dstRect.bottom) * 0.5;
        if (!blank) {
            for (i = 0; i < kNavSlots; i++) {
                stellar = systemData[shipData[0].curSystem].navDefault[i];
                if (stellar != -1) {
                    blipRect.left = blipRect.right =
                        cx + (int32_t)(stellarData[stellar].pos.h - shipData[0].pos.x) * kRadarScale;
                    blipRect.top = blipRect.bottom =
                        cy + (int32_t)(stellarData[stellar].pos.v - shipData[0].pos.y) * kRadarScale;
                    if ((stellarData[stellar].flags & kSpobIsStation) != 0 ||
                        (stellarData[stellar].flags2 & kSpobGateOrWormhole) != 0) {
                        if (hasIFF) {
                            ColorCodeStellar(&stellarData[stellar], &color);
                            RGBForeColor(&color);
                        } else {
                            RGBForeColor(radarStatusColor[0]);
                        }
                        InsetRect(&blipRect, -1, -1);
                        SectRect(&blipRect, &dstRect, &blipRect);
                        /* BUG: bottom is meant for the second left, here and below; no harm */
                        if (blipRect.left != 0 || blipRect.top != 0 ||
                            blipRect.left != 0 || blipRect.right != 0)
                            FrameRect(&blipRect);
                    } else {
                        if (hasIFF) {
                            ColorCodeStellar(&stellarData[stellar], &color);
                            RGBForeColor(&color);
                        } else {
                            RGBForeColor(radarStatusColor[0]);
                        }
                        n = 32;
                        if (masterStellarSprite[stellarData[stellar].type] != NULL &&
                            masterStellarSprite[stellarData[stellar].type]->frameArray != NULL)
                            n = GetSpriteXSize(masterStellarSprite[stellarData[stellar].type]);
                        if (n >= 200)
                            InsetRect(&blipRect, -3, -3);
                        else if (n >= 90)
                            InsetRect(&blipRect, -2, -2);
                        else
                            InsetRect(&blipRect, -1, -1);
                        SectRect(&blipRect, &dstRect, &blipRect);
                        if (blipRect.left != 0 || blipRect.top != 0 ||
                            blipRect.left != 0 || blipRect.right != 0)
                            FrameOval(&blipRect);
                    }
                }
            }
            for (i = 1; i < kMaxShips; i++) {
                if (shipData[i].active != 0 &&
                    shipData[i].curSystem == shipData[0].curSystem) {
                    if (ShipIsCloaked(&shipData[i])) {
                        if (ShipCloakVisibleOnRadar(&shipData[i]) ||
                            shipData[0].seesCloaked[1] == 1)
                            visible = 1;
                        else
                            visible = 0;
                    } else
                        visible = 1;
                    if (visible) {
                        blipRect.left = blipRect.right =
                            cx + (int32_t)(shipData[i].pos.x - shipData[0].pos.x) * kRadarScale;
                        blipRect.top = blipRect.bottom =
                            cy + (int32_t)(shipData[i].pos.y - shipData[0].pos.y) * kRadarScale;
                        if (shipData[0].targetShip == i) {
                            if (radarCount != 0) {
                                if (hasIFF) {
                                    RGBForeColor(&rgbLightGrey);
                                } else {
                                    RGBForeColor(radarStatusColor[1]);
                                }
                            } else if (hasIFF) {
                                ColorCodeShip(&shipData[i], &color);
                                RGBForeColor(&color);
                            } else {
                                RGBForeColor(radarStatusColor[0]);
                            }
                        } else if (hasIFF) {
                            ColorCodeShip(&shipData[i], &color);
                            RGBForeColor(&color);
                        } else {
                            RGBForeColor(radarStatusColor[0]);
                        }
                        if (hasDensity &&
                            shipClass[shipData[i].type].mass >= kMediumShipMass) {
                            InsetRect(&blipRect, -1, -1);
                            SectRect(&blipRect, &dstRect, &blipRect);
                            if (blipRect.left != 0 || blipRect.top != 0 ||
                                blipRect.left != 0 || blipRect.right != 0)
                                FrameRect(&blipRect);
                        } else {
                            if (blipRect.left >= dstRect.left &&
                                blipRect.left <= dstRect.right &&
                                blipRect.top >= dstRect.top &&
                                blipRect.top <= dstRect.bottom) {
                                MoveTo(blipRect.left, blipRect.top);
                                Line(0, 0);
                            }
                        }
                    }
                }
            }
        }
    }
    if (hasIFF) {
        ColorCodeShip(shipData, &color);
        RGBForeColor(&color);
    } else {
        RGBForeColor(radarStatusColor[1]);
    }
    MoveTo(cx, cy);
    Line(0, 0);
    if (radarCount != 0 && shipData[0].navTargetKind != kNavTargetLink) {
        stellars = 0;
        for (i = 0; i < kNavSlots; i++) {
            if (systemData[shipData[0].curSystem].navDefault[i] != -1)
                stellars++;
        }
        if (stellars > 0) {
            tip.x = tip.y = 0.0f;
            dist = XYFloatSquaredDist(&shipData[0].pos, &tip);
            if (dist > kRadarArrowDist) {
                n = CalcInterceptAngle(&shipData[0].pos, &tip);
                tip.x = barb.x = cx;
                tip.y = barb.y = cy;
                Accel(n, 25.0f, &tip);
                Accel(n, 50.0f, &barb);
                RGBForeColor(radarStatusColor[0]);
                MoveTo(tip.x, tip.y);
                LineTo(barb.x, barb.y);
                tip.x = barb.x;
                tip.y = barb.y;
                Accel(n + 135, 6.0f, &tip);
                MoveTo(barb.x, barb.y);
                LineTo(tip.x, tip.y);
                tip.x = barb.x;
                tip.y = barb.y;
                Accel(n - 135, 6.0f, &tip);
                MoveTo(barb.x, barb.y);
                LineTo(tip.x, tip.y);
                ForeColor(blackColor);
            }
        }
    }
    ForeColor(blackColor);
    SWSetPortToWindow(gSpriteWorld);
    if (preventStatusCopy == 0)
        CopyBits(GWorldContainerBits(&loadPort),
                 GetPortBitMapForCopyBits(GetCWindowGrafPort((WindowRef)gWind)),
                 &dstRect, &dstRect, srcCopy, NULL);
}
