/* the status bar: radar, shield, target, weapon and cargo */
#include "player.h"
#include "gameutil.h"
#include "game.h"
#include "dialogs.h"
#include "ships.h"
#include "stellar.h"
#include "space.h"
#include "ai.h"
#include "missions.h"

// i386 0x00049470 ppc 0x00051e08
void InitStatus(void)
{
    statusBrightColor = &statusColor[kBrightTextColor];
    statusDimColor = &statusColor[kDimTextColor];
    radarStatusColor[1] = &statusColor[kBrightRadarColor];
    radarStatusColor[0] = &statusColor[kDimRadarColor];
    shieldStatusColor = &statusColor[kShieldColor];
    armorStatusColor = &statusColor[kArmorColor];
    fuelStatusColor[0] = &statusColor[kFuelFullColor];
    fuelStatusColor[1] = &statusColor[kFuelPartialColor];
    lastRadarUpdateTime = 0;
    radarCount = 0;
}

// i386 0x000494d7 ppc 0x00051eb0
void HandleStatus(void)
{
    short chance;

    chance = systemData[shipData->curSystem].interference - ShipAntiInterference();
    if (chance > 100)
        chance = 100;
    if (chance < 0)
        chance = 0;
    if (Rand(100) + 1 <= chance)
        interferenceThisFrame = 1;
    else
        interferenceThisFrame = 0;
}

/* unused */
// i386 0x00049550 ppc 0x00051f4c
void BlitStatusArea(void)
{
    Rect box;
    PixMapHandle srcPix;
    PixMapHandle dstPix;
    long srcRowBytes;
    long dstRowBytes;
    char *src;
    char *srcBase;
    long width;
    long height;
    long top;
    short left;
    FramePtr frame;

    if (useLegacyRenderingPipeline) {
        SWSetPortToWindow(gSpriteWorld);
        box = *GetCWindowPortRect(gWind);
        box.left = box.right - kStatusBarWidth;
        ForeColor(blackColor);
        if (gSpriteWorld->fastBlit) {
            srcPix = GetPortPixMap(loadPort.world);
            dstPix = GetCWindowPixMap(gWind);
            srcRowBytes = GetPixRowBytes(srcPix);
            dstRowBytes = GetPixRowBytes(dstPix);
            srcBase = (*srcPix)->baseAddr;
            top = box.top;
            left = box.left;
            height = box.bottom - top;
            frame = gSpriteWorld->windowFrameP;
            if (frame->frameDepth == 16) {
                src = srcBase + left * 2;
                width = (box.right - left) * 2;
            } else {
                src = srcBase + left;
                width = box.right - left;
            }
            BlitPixieRect((unsigned char *)src,
                          (unsigned char *)SW_PIXELPTR(frame, left, top),
                          srcRowBytes, dstRowBytes, width, height);
        } else {
            CopyBits(GetPortBitMapForCopyBits(loadPort.world),
                     GetPortBitMapForCopyBits(GetCWindowGrafPort(gWind)),
                     &box, &box, srcCopy, NULL);
        }
    }
}

#define kNotDrawnYet 0x8001 /* no ship's class or shields */

short lastTargetedShipClass;
short lastTargetedShipShields;
short radarCount;
unsigned char lastDebugTargInfoState;
unsigned char targKeyOnNow;
unsigned long lastJumpFlash;
unsigned long lastRadarUpdateTime;
unsigned long lastJumpHilite;
Boolean preventStatusCopy;
RGBColor *statusBrightColor;
RGBColor *statusDimColor;
RGBColor *shieldStatusColor;
RGBColor *armorStatusColor;
RGBColor *fuelStatusColor[2];
RGBColor *radarStatusColor[2];
short interferenceThisFrame;

// i386 0x0004cac0 ppc 0x00055a18
void RedrawStatus(Boolean copyToScreen)
{
    Rect box;
    Rect box2;

    if (creatingPilotFile || gPause)
        return;
    SetRect(&box, GetCWindowPortRect(gWind)->right - kStatusBarWidth,
            GetCWindowPortRect(gWind)->top, GetCWindowPortRect(gWind)->right,
            GetCWindowPortRect(gWind)->bottom);
    CopyBits((BitMapPtr)*GetPortPixMap(statusOffPort.world), GetPortBitMapForCopyBits(loadPort.world),
             &statusOffPort.bounds, &box, srcCopy, NULL);
    if (HasIFF(shipData)) {
        SetGWorldContainer(&loadPort);
        box2 = statusOffRect[kRadarRect];
        OffsetRect(&box, GetCWindowPortRect(gWind)->right - kStatusBarWidth, 0); /* BUG: box2 is meant */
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
        box = *GetCWindowPortRect(gWind);
        box.left = box.right - kStatusBarWidth;
        if (gSpriteWorld->fastBlit) {
            CopyBits(GetPortBitMapForCopyBits(loadPort.world),
                     GetPortBitMapForCopyBits(GetCWindowGrafPort(gWind)),
                     &box, &box, srcCopy, NULL);
        } else {
            CopyBits(GetPortBitMapForCopyBits(loadPort.world),
                     GetPortBitMapForCopyBits(GetCWindowGrafPort(gWind)),
                     &box, &box, srcCopy, GetCWindowVisRgn(gWind));
        }
    }
    if (!useLegacyRenderingPipeline)
        QDFlushPortBuffer(GetWindowPort(gWind), NULL);
}

// i386 0x0004c85d ppc 0x00055688
void DrawStatus(void)
{
    Boolean drew;

    if (fadePending[0] || fadePending[1] || creatingPilotFile)
        return;
    if (shipData[0].navTargetKind != -1 && TickCount() % 30 == 0)
        statusRedraw[kRedrawNav] = 1;
    if (shipData[0].targetShip != -1) {
        if (TickCount() % 45 == 0)
            statusRedraw[kRedrawTarg] = statusRedraw[kRedrawCargo] = 1;
    }
    if (QuickKeyCheck(kControlKeyCode))
        targKeyOnNow = 1;
    else
        targKeyOnNow = 0;
    drew = 0;
    if (TicksReached(lastRadarUpdateTime, 15)) {
        lastRadarUpdateTime = TickCount();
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
    if (drew)
        QDFlushPortBuffer(GetCWindowGrafPort(gWind), NULL);
}

#define kRadarScale     0.03125    /* 1/32: system units to radar pixels */
#define kRadarArrowDist 7000000.0  /* squared: farther out, an arrow shows the way back */

/* the status bar's radar */
// i386 0x000496e0 ppc 0x000520ec
void DrawStatusRadar(Boolean blank)
{
    Rect dstRect;
    Rect srcRect;
    Rect blipRect;
    FloatPoint tip;
    FloatPoint barb;
    float dist;
    RGBColor color;
    long cx;
    long cy;
    Boolean hasIFF;
    Boolean hasDensity;
    Boolean visible;
    long i;
    long stellar;
    long n;
    long stellars;

    if (statusOffRect[kRadarRect].left >= statusOffRect[kRadarRect].right ||
        statusOffRect[kRadarRect].top >= statusOffRect[kRadarRect].bottom)
        return;
    if (playerIsLanded)
        blank = 1;
    hasIFF = HasIFF(shipData);
    hasDensity = HasDensityScanner(shipData);
    SetGWorldContainer(&loadPort);
    srcRect = statusOffRect[kRadarRect];
    dstRect = srcRect;
    OffsetRect(&dstRect, GetCWindowPortRect(gWind)->right - kStatusBarWidth, 0);
    if (!blank && interferenceThisFrame != 0) {
        cx = Rand(kRadarStaticFrames);
        if (staticPat[cx] != NULL)
            FillCRect(&dstRect, staticPat[cx]);
    } else {
        ForeColor(blackColor);
        if (hasIFF)
            PaintRect(&dstRect);
        else
            CopyBits((BitMapPtr)*GetPortPixMap(statusOffPort.world), GetPortBitMapForCopyBits(loadPort.world),
                     &srcRect, &dstRect, srcCopy, NULL);
        cx = (dstRect.left + dstRect.right) * 0.5;
        cy = (dstRect.top + dstRect.bottom) * 0.5;
        if (!blank) {
            for (i = 0; i < kNavSlots; i++) {
                stellar = systemData[shipData[0].curSystem].navDefault[i];
                if (stellar != -1) {
                    blipRect.left = blipRect.right =
                        cx + (long)(stellarData[stellar].pos.h - shipData[0].pos.x) * kRadarScale;
                    blipRect.top = blipRect.bottom =
                        cy + (long)(stellarData[stellar].pos.v - shipData[0].pos.y) * kRadarScale;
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
                            cx + (long)(shipData[i].pos.x - shipData[0].pos.x) * kRadarScale;
                        blipRect.top = blipRect.bottom =
                            cy + (long)(shipData[i].pos.y - shipData[0].pos.y) * kRadarScale;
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
        CopyBits(GetPortBitMapForCopyBits(loadPort.world),
                 GetPortBitMapForCopyBits(GetCWindowGrafPort(gWind)),
                 &dstRect, &dstRect, srcCopy, NULL);
}

/* the parts of the status bar: navigation, shields, fuel, target, weapon, cargo */

// i386 0x00049f43 ppc 0x00052bcc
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
    srcRect = statusOffRect[kNavRect];
    dstRect = srcRect;
    OffsetRect(&dstRect, GetCWindowPortRect(gWind)->right - kStatusBarWidth, 0);
    CopyBits((BitMapPtr)*GetPortPixMap(statusOffPort.world), GetPortBitMapForCopyBits(loadPort.world),
             &srcRect, &dstRect, srcCopy, NULL);
    TextFont(statusFontID);
    TextSize(statusFontSize[0]);

    if (shipData[0].navTargetKind == -1) {
        RGBForeColor(statusDimColor);
        GetIndString(buf, kGameStrList, kStrNavSystemOff);
        DrawCenteredText(buf, dstRect.left, dstRect.right, dstRect.top + 22);
    }
    if (shipData[0].navTargetKind == kNavTargetStellar) {
        RGBForeColor(statusDimColor);
        GetIndString(buf, kGameStrList, kStrStellarNavigation);
        DrawCenteredText(buf, dstRect.left, dstRect.right, dstRect.top + 12);
        if (shipData[0].targetStellar != -1) {
            RGBForeColor(statusBrightColor);
            DrawCenteredText((StringPtr)stellarData[shipData[0].targetStellar].name,
                             dstRect.left, dstRect.right, dstRect.top + 29);
        } else {
            RGBForeColor(statusDimColor);
            GetIndString(buf, kGameStrList, kStrNoDestination);
            DrawCenteredText(buf, dstRect.left, dstRect.right, dstRect.top + 29);
        }
    }
    if (shipData[0].navTargetKind == kNavTargetLink) {
        if (shipData[0].jumpTimer > 0.0f)
            RGBForeColor(statusBrightColor);
        else
            RGBForeColor(statusDimColor);
        GetIndString(buf, kGameStrList, kStrHyperspace);
        DrawCenteredText(buf, dstRect.left, dstRect.right, dstRect.top + 12);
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
                DrawCenteredText(systemData[i].name,
                                 dstRect.left, dstRect.right, dstRect.top + 29);
            } else {
                GetIndString(buf, kGameStrList, kStrUnexploredSystem);
                DrawCenteredText(buf, dstRect.left, dstRect.right, dstRect.top + 29);
            }
        } else {
            RGBForeColor(statusDimColor);
            GetIndString(buf, kGameStrList, kStrNoDestination);
            DrawCenteredText(buf, dstRect.left, dstRect.right, dstRect.top + 29);
        }
    }

    ForeColor(blackColor);
    SWSetPortToWindow(gSpriteWorld);
    if (preventStatusCopy == 0)
        CopyBits(GetPortBitMapForCopyBits(loadPort.world),
                 GetPortBitMapForCopyBits(GetCWindowGrafPort(gWind)),
                 &dstRect, &dstRect, srcCopy, NULL);
}

// i386 0x0004a452 ppc 0x000530b8
void DrawStatusShield(void)
{
    Rect dstRect;
    Rect srcRect;
    Rect barRect;
    float cap;

    SetGWorldContainer(&loadPort);
    if (statusOffRect[kShieldRect].right > statusOffRect[kShieldRect].left &&
        statusOffRect[kShieldRect].bottom > statusOffRect[kShieldRect].top) {
        srcRect = statusOffRect[kShieldRect];
        dstRect = srcRect;
        OffsetRect(&dstRect, GetCWindowPortRect(gWind)->right - kStatusBarWidth, 0);
        CopyBits((BitMapPtr)*GetPortPixMap(statusOffPort.world), GetPortBitMapForCopyBits(loadPort.world),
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
            OffsetRect(&barRect, GetCWindowPortRect(gWind)->left, GetCWindowPortRect(gWind)->top);
            CopyBits(GetPortBitMapForCopyBits(loadPort.world),
                     GetPortBitMapForCopyBits(GetCWindowGrafPort(gWind)),
                     &dstRect, &barRect, srcCopy, NULL);
        }
    }

    SetGWorldContainer(&loadPort);
    if (statusOffRect[kArmorRect].right > statusOffRect[kArmorRect].left &&
        statusOffRect[kArmorRect].bottom > statusOffRect[kArmorRect].top) {
        srcRect = statusOffRect[kArmorRect];
        dstRect = srcRect;
        OffsetRect(&dstRect, GetCWindowPortRect(gWind)->right - kStatusBarWidth, 0);
        CopyBits((BitMapPtr)*GetPortPixMap(statusOffPort.world), GetPortBitMapForCopyBits(loadPort.world),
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
            OffsetRect(&barRect, GetCWindowPortRect(gWind)->left, GetCWindowPortRect(gWind)->top);
            CopyBits(GetPortBitMapForCopyBits(loadPort.world),
                     GetPortBitMapForCopyBits(GetCWindowGrafPort(gWind)),
                     &dstRect, &barRect, srcCopy, NULL);
        }
    }
}

// i386 0x0004a8ff ppc 0x0005366c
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
    srcRect = statusOffRect[kFuelRect];
    dstRect = srcRect;
    OffsetRect(&dstRect, GetCWindowPortRect(gWind)->right - kStatusBarWidth, 0);
    CopyBits((BitMapPtr)*GetPortPixMap(statusOffPort.world), GetPortBitMapForCopyBits(loadPort.world),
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
        OffsetRect(&barRect, GetCWindowPortRect(gWind)->left, GetCWindowPortRect(gWind)->top);
        CopyBits(GetPortBitMapForCopyBits(loadPort.world),
                 GetPortBitMapForCopyBits(GetCWindowGrafPort(gWind)),
                 &dstRect, &barRect, srcCopy, NULL);
    }
}

// i386 0x0004ace1 ppc 0x00053ba4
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
    OffsetRect(&dstRect, GetCWindowPortRect(gWind)->right - kStatusBarWidth, 0);
    ForeColor(blackColor);
    CopyBits((BitMapPtr)*GetPortPixMap(statusOffPort.world), GetPortBitMapForCopyBits(loadPort.world),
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
                ForeColor(cyanColor);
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
            DrawCenteredText((unsigned char *)
                             currentMissions[shipData[shipData[0].targetShip].specialMission].shipName,
                             dstRect.left, dstRect.right,
                             dstRect.top + 16);
        } else {
            if (shipData[shipData[0].targetShip].persType != -1)
                DrawCenteredText((unsigned char *)
                                 personData[shipData[shipData[0].targetShip].persType].name,
                                 dstRect.left, dstRect.right,
                                 dstRect.top + 16);
            else
                DrawCenteredText(shipClass[shipData[shipData[0].targetShip].type].name, dstRect.left,
                                 dstRect.right, dstRect.top + 16);
        }

        h = (dstRect.left + dstRect.right) / 2;
        v = (dstRect.top + dstRect.bottom) / 2;
        SetRect(&picRect, h - 64, v - 32, h + 64, v + 32);
        ForeColor(blackColor);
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
        DrawCenteredText(buf, dstRect.left, dstRect.right, dstRect.top + 29);
        TextSize(statusFontSize[0]);
        ForeColor(blackColor);

        if (shipData[shipData[0].targetShip].persType == kPersCaptainHector) {
            RGBForeColor(statusBrightColor);
            DrawCenteredText("\pAmbrosia", dstRect.left, dstRect.right, dstRect.bottom - 6);
        } else if ((shipClass[shipData[shipData[0].targetShip].type].flags & kShipHideStatus) != 0) {
            if (shipData[shipData[0].targetShip].govt >= 0) {
                RGBForeColor(statusDimColor);
                MoveTo(dstRect.left + 87, dstRect.bottom - 6); /* unused: DrawCenteredText moves the pen */
                DrawCenteredText(govtTargStrings[shipData[shipData[0].targetShip].govt], dstRect.left,
                                 dstRect.right, dstRect.bottom - 6);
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
                    DrawCenteredText(govtTargStrings[shipData[shipData[0].targetShip].govt], dstRect.left,
                                     dstRect.right, dstRect.bottom - 6);
                }
            } else {
                MoveTo(dstRect.left + 5, dstRect.bottom - 6);
                if (shipData[shipData[0].targetShip].shield <= 0.0f
                    || IsDisabled(&shipData[shipData[0].targetShip])) {
                    RGBForeColor(statusBrightColor);
                    MoveTo(dstRect.left + 5, dstRect.bottom - 6);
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
                    MoveTo(dstRect.right - 7
                           - StringWidth(govtTargStrings[shipData[shipData[0].targetShip].govt]),
                           dstRect.bottom - 6);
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
                        MoveTo(dstRect.right - 7 - StringWidth(numBuf), dstRect.bottom - 6);
                        DrawString(numBuf);
                    }
                }
            }
        }
    } else {
        RGBForeColor(statusDimColor);
        GetIndString(numBuf, kGameStrList, kStrNoTarget);
        DrawCenteredText(numBuf, dstRect.left, dstRect.right, dstRect.top + 47);
    }

    ForeColor(blackColor);
    SWSetPortToWindow(gSpriteWorld);
    ForeColor(blackColor);
    if (preventStatusCopy == 0)
        CopyBits(GetPortBitMapForCopyBits(loadPort.world),
                 GetPortBitMapForCopyBits(GetCWindowGrafPort(gWind)),
                 &dstRect, &dstRect, srcCopy, NULL);
}

// i386 0x0004c00a ppc 0x00054e90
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
    OffsetRect(&dstRect, GetCWindowPortRect(gWind)->right - kStatusBarWidth, 0);
    CopyBits((BitMapPtr)*GetPortPixMap(statusOffPort.world), GetPortBitMapForCopyBits(loadPort.world),
             &srcRect, &dstRect, srcCopy, NULL);
    if (shipData[0].selectedWeapon == -1) {
        RGBForeColor(statusDimColor);
        GetIndString(buf, kGameStrList, kStrNoSecondaryWeapon);
        DrawCenteredText(buf, dstRect.left, dstRect.right, dstRect.top + 12);
    } else {
        RGBForeColor(statusBrightColor);
        if (weaponStats[shipData[0].selectedWeapon].ammoType == -1 ||
            (weaponStats[shipData[0].selectedWeapon].flags2 & kWeapNoAmmoDisplay) != 0) {
            DrawCenteredText(weapName[shipData[0].selectedWeapon], dstRect.left,
                             dstRect.right, dstRect.top + 12);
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
            DrawCenteredText(buf, dstRect.left, dstRect.right,
                             dstRect.top + 12);
        } else if (weaponStats[shipData[0].selectedWeapon].ammoType <= -kWeapAmmoFuelBase) {
            DrawCenteredText(weapName[shipData[0].selectedWeapon], dstRect.left,
                             dstRect.right, dstRect.top + 12);
        }
    }
    ForeColor(blackColor);
    SWSetPortToWindow(gSpriteWorld);
    if (preventStatusCopy == 0) {
        CopyBits(GetPortBitMapForCopyBits(loadPort.world),
                 GetPortBitMapForCopyBits(GetCWindowGrafPort(gWind)),
                 &dstRect, &dstRect, srcCopy, NULL);
    }
}

// i386 0x0004c313 ppc 0x00055174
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
    srcRect = statusOffRect[kCargoRect];
    dstRect = srcRect;
    OffsetRect(&dstRect, GetCWindowPortRect(gWind)->right - kStatusBarWidth, 0);
    CopyBits((BitMapPtr)*GetPortPixMap(statusOffPort.world), GetPortBitMapForCopyBits(loadPort.world),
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
    MoveTo(dstRect.left + 77, dstRect.top + 12);
    RGBForeColor(statusDimColor);
    DrawIndString(kGameStrList, kStrFree);
    MoveTo(dstRect.left + 110, dstRect.top + 12);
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
        MoveTo(dstRect.left + 77, dstRect.top + 30);
        RGBForeColor(statusDimColor);
        DrawIndString(kGameStrList, kStrSpecial);
        MoveTo(dstRect.left + 87, dstRect.top + 46);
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
    MoveTo(dstRect.left + 77, dstRect.top + 66);
    RGBForeColor(statusDimColor);
    pstrcpy(buf, creditsString);
    if (buf[0] != 0)
        buf[1] = toupper(buf[1]);
    DrawString(buf);
    DrawString("\p:");
    MoveTo(dstRect.left + 87, dstRect.top + 82);
    RGBForeColor(statusBrightColor);
    DrawCommaNumber(shipData[0].credits);
    ForeColor(blackColor);
    SWSetPortToWindow(gSpriteWorld);
    if (preventStatusCopy == 0) {
        CopyBits(GetPortBitMapForCopyBits(loadPort.world),
                 GetPortBitMapForCopyBits(GetCWindowGrafPort(gWind)),
                 &dstRect, &dstRect, srcCopy, NULL);
    }
    if (!useLegacyRenderingPipeline)
        QDFlushPortBuffer(GetWindowPort(gWind), NULL);
}
