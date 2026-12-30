// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* what the main loop does in each frame */
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stddef.h>

#include "burgermath.h"
#include "macport.h"
#include "gametypes.h"
#include "shipobj.h"
#include "resources.h"
#include "gameconst.h"
#include "sound.h"
#include "space.h"
#include "dialogs.h"
#include "player.h"
#include "render.h"
#include "ships.h"
#include "spriteworld.h"
#include "burger.h"
#include "ai.h"
#include "game.h"
#include "stellar.h"
#include "cefix.h"
#include "missions.h"
#include "crashlog.h"
#include "gameutil.h"

#define kSpriteSizeSlots    6
#define kNoHilite           (-32)

#define kEngineHoldTicks    45

#define MIN(a, b) ((a) < (b) ? (a) : (b))

#define HideShipSprite(shipSprite) \
    { \
        if (shipSprite != NULL && shipSprite->isVisible != 0) \
            SWSetSpriteVisible(shipSprite, 0); \
    }
#define PlaceShipSprite(shipSprite, ship, w, h) \
    { \
        w = GetSpriteXSize(shipSprite); \
        h = GetSpriteYSize(shipSprite); \
        SWSetSpriteLocation(shipSprite, \
            (short)(ship->pos.x - shipData[0].pos.x) + screenCenter.h - w / 2, \
            (short)(ship->pos.y - shipData[0].pos.y) + screenCenter.v - h / 2); \
    }

// FUNCTION: EVNOVA 0x00428340
// MAC: _HandleShipDisplay i386 0x0002b514 ppc 0x0002fb54
SW_FUNC void HandleShipDisplay(ShipObj *ship)
{
#if !TARGET_OS_MAC || NOVA_VER > 10010
    int32_t impact;
#endif
    unsigned char msg[256];
    unsigned short red;
    unsigned short green;
    unsigned short blue;
    FloatPoint explod;
    short sizes[kSpriteSizeSlots];
    FloatPoint delta;
    short h;
    short best;
    short i;
    short n;
    short w;
    short blastRadius;
#if TARGET_OS_MAC && NOVA_VER <= 10010
    short impact;
#endif
    short damage;
    short nFrames;
    short frame;
    Boolean hasGlow;
    Boolean hasAlt;
    Boolean hasLight;
    Boolean hasWeap;
    Boolean hasShield;
    Boolean altTimed;
    Boolean advanceAlt;
    Boolean disabled;
    Boolean hideAll;
    float f;
    float angleScale;

    altTimed = advanceAlt = 0;

    if (ship->active == 0) {
        if (shipData[0].targetShip == ship->index) {
            shipData[0].targetShip = -1;
            statusRedraw[kRedrawTarg] = 1;
        }
        HideShipSprite(ship->sprite);
        HideShipSprite(ship->altSprite);
        HideShipSprite(ship->lightSprite);
        HideShipSprite(ship->weapSprite);
        HideShipSprite(ship->glowSprite);
        HideShipSprite(ship->shieldSprite);
        return;
    }

    for (i = 0; i < kSpriteSizeSlots; i++)
        sizes[i] = 0;
    disabled = IsDisabled(ship);
    hasGlow = hasLight = hasAlt = hasWeap = hasShield = 0;
    hideAll = 0;

    if (masterShipGlowSprite[ship->type]) {
        hasGlow = 1;
    } else if (ship->glowSprite != NULL && ship->glowSprite->isVisible != 0) {
        SWSetSpriteVisible(ship->glowSprite, 0);
    }
    if (masterShipLightSprite[ship->type]) {
        hasLight = 1;
    } else if (ship->lightSprite != NULL && ship->lightSprite->isVisible != 0) {
        SWSetSpriteVisible(ship->lightSprite, 0);
    }
    if (masterShipAltSprite[ship->type] != NULL) {
        if ((shipClass[ship->type].shanFlags & kShanHideAltDisabled) != 0 && disabled)
            hasAlt = 0;
        else
            hasAlt = 1;
    } else if (ship->altSprite != NULL && ship->altSprite->isVisible != 0) {
        SWSetSpriteVisible(ship->altSprite, 0);
    }
    if (masterShipWeaponSprite[ship->type]) {
        hasWeap = 1;
    } else if (ship->weapSprite != NULL && ship->weapSprite->isVisible != 0) {
        SWSetSpriteVisible(ship->weapSprite, 0);
    }
    if (masterShipShieldSprite[ship->type]) {
        hasShield = 1;
    } else if (ship->shieldSprite != NULL && ship->shieldSprite->isVisible != 0) {
        SWSetSpriteVisible(ship->shieldSprite, 0);
    }

    nFrames = shipClass[ship->type].framesPer;
    angleScale = (float)nFrames / 360.0;

    if (ship->curSystem == shipData[0].curSystem && ship->active != 0) {
        if (shipClass[ship->type].cost != -1) {
            SWSetSpriteVisible(ship->sprite, 1);
            SWCloneFramesFromMaster(ship->sprite, masterShipSprite[ship->type]);
            w = 0; /* here the set of frames: banking, folded, animated */
            if (ship->sprite->numFrames > nFrames) {
                if ((shipClass[ship->type].shanFlags & kShanBanks) != 0) {
                    if (ship->bankDir < 0)
                        w = 1;
                    else if (ship->bankDir > 0)
                        w = 2;
                } else if ((shipClass[ship->type].shanFlags & kShanFoldingParts) != 0) {
                    if (ship->foldDir > 0) {
                        ship->frameTimer += gSpeedMult;
                        if (ship->frameTimer > shipClass[ship->type].animDelay) {
                            ship->frameTimer = 0;
                            ship->foldSet++;
                            if (ship->foldSet >= shipClass[ship->type].baseSets) {
                                ship->foldSet = shipClass[ship->type].baseSets - 1;
                                ship->foldDir = 0;
                            }
                        }
                    } else if (ship->foldDir < 0) {
                        ship->frameTimer += gSpeedMult;
                        if (ship->frameTimer > shipClass[ship->type].animDelay) {
                            ship->frameTimer = 0;
                            ship->foldSet--;
                            if (ship->foldSet <= 0) {
                                ship->foldSet = 0;
                                ship->foldDir = 0;
                            }
                        }
                    } else {
                        ship->frameTimer = 0;
                    }
                    if ((shipClass[ship->type].shanFlags & kShanUnfoldsWhenFiring) != 0
                            && ship->foldDir < 1
                            && ship->foldSet < shipClass[ship->type].baseSets - 1
                            && TicksReached(ship->fireTick, kEngineHoldTicks))
                        ship->foldDir = 1;
                    w = ship->foldSet;
                } else if ((shipClass[ship->type].shanFlags & kShanKeyCarriedFrames) != 0) {
                    if (KeyCarriedShipTypeOnboard(ship))
                        w = 1;
                } else if ((shipClass[ship->type].shanFlags & kShanAnimatedBase) != 0) {
                    altTimed = 1;
                    if ((shipClass[ship->type].shanFlags & kShanStopAnimDisabled) == 0 || !disabled)
                        ship->animTimer += gSpeedMult;
                    if (ship->animTimer > shipClass[ship->type].animDelay) {
                        advanceAlt = 1;
                        if (shipClass[ship->type].animDelay >= 1) {
                            while (ship->animTimer > shipClass[ship->type].animDelay)
                                ship->animTimer -= shipClass[ship->type].animDelay;
                        } else
                            ship->animTimer = 0;
                        if (ship->animSet < 0)
                            ship->animSet = 0;
                        ship->animSet++;
                        if (ship->animSet >= shipClass[ship->type].baseSets)
                            ship->animSet = 0;
                    }
                    w = ship->animSet;
                }
            }
            if ((shipClass[ship->type].shanFlags & kShanSkewCorrect) != 0) {
                if (shipClass[ship->type].frameAngles) {
                    frame = nFrames - 1;
                    i = nFrames - 1;
                    while (i >= 0) {
                        if (shipClass[ship->type].frameAngles[i] < ship->heading) {
                            frame = i;
                            break;
                        }
                        i--;
                    }
                } else {
                    frame = ship->heading * angleScale;
                }
            } else {
                frame = ship->heading * angleScale;
            }
            SWSetCurrentFrameIndex(ship->sprite, (w * nFrames + frame));
            if (hasGlow) {
                SWCloneFramesFromMaster(ship->glowSprite, masterShipGlowSprite[ship->type]);
                SWSetCurrentFrameIndex(ship->glowSprite, (w * nFrames + frame));
            }
            if (hasLight) {
                SWCloneFramesFromMaster(ship->lightSprite, masterShipLightSprite[ship->type]);
                SWSetCurrentFrameIndex(ship->lightSprite, (w * nFrames + frame));
            }
            if (hasWeap) {
                SWCloneFramesFromMaster(ship->weapSprite, masterShipWeaponSprite[ship->type]);
                SWSetCurrentFrameIndex(ship->weapSprite, (w * nFrames + frame));
            }
            if (hasShield) {
                SWCloneFramesFromMaster(ship->shieldSprite, masterShipShieldSprite[ship->type]);
                if (ship->shieldSprite->numFrames > nFrames)
                    SWSetCurrentFrameIndex(ship->shieldSprite, (w * nFrames + frame));
                else if (ship->shieldSprite->numFrames > 1)
                    SWSetCurrentFrameIndex(ship->shieldSprite, frame);
                else
                    SWSetCurrentFrameIndex(ship->shieldSprite, 0);
            }
            if (disabled) {
                PutSpriteInLayer(ship->sprite, disabledShipLayer);
                PutSpriteInLayer(ship->glowSprite, disabledShipLayer);
                PutSpriteInLayer(ship->lightSprite, disabledShipLayer);
                PutSpriteInLayer(ship->weapSprite, disabledShipLayer);
                PutSpriteInLayer(ship->altSprite, disabledShipLayer);
                PutSpriteInLayer(ship->shieldSprite, disabledShipLayer);
            } else if (ship->parentShip == 0) {
                PutSpriteInLayer(ship->sprite, escortLayer);
                PutSpriteInLayer(ship->glowSprite, escortLayer);
                PutSpriteInLayer(ship->lightSprite, escortLayer);
                PutSpriteInLayer(ship->weapSprite, escortLayer);
                PutSpriteInLayer(ship->altSprite, escortLayer);
                PutSpriteInLayer(ship->shieldSprite, escortLayer);
            } else {
                PutSpriteInLayer(ship->sprite, shipLayer);
                PutSpriteInLayer(ship->glowSprite, shipLayer);
                PutSpriteInLayer(ship->lightSprite, shipLayer);
                PutSpriteInLayer(ship->weapSprite, shipLayer);
                PutSpriteInLayer(ship->altSprite, shipLayer);
                PutSpriteInLayer(ship->shieldSprite, shipLayer);
            }

            ship->sprite->translucency = shipClass[ship->type].transparency;
            if (ship->index == 0) {
                if (playerEffectiveMurk < 0)
                    playerEffectiveMurk = PlayerEffectiveMurk();
                ship->sprite->tintMode = 0;
                ship->sprite->tintColor = systemData[ship->curSystem].mapPixel;
            } else {
                HandleSpriteMurkiness(ship->pos.x, ship->pos.y, ship->sprite);
            }
            ship->sprite->tintRed = kNoHilite;
            ship->sprite->tintGreen = kNoHilite;
            ship->sprite->tintBlue = kNoHilite;
            GetShipPaintColor(ship, &red, &green, &blue);
            ship->sprite->tintRed += red;
            ship->sprite->tintGreen += green;
            ship->sprite->tintBlue += blue;

            if (ship->ionization > 0.0F) {
                f = ShipIonizationFactor(ship);
                if (f >= 0.33) {
#if NOVA_VER <= 10004
                    w = f *= 0.24;
#else
                    w = f * 24.0F * 0.01;
#endif
                    /* BUG: w is 0 here: the tint is always 16, however strong the ionization */
                    if (w > 24)
                        w = 24;
                    if (w < 16)
                        w = 16;
                    w += Rand(5) - 2;
                    if (w > ship->sprite->tintMode || ship->sprite->tintMode < 8) {
                        ship->sprite->tintMode = w;
                        ship->sprite->tintColor = ship->ionColor;
                    } else if (gSpriteWorld->pixelDepth == 8) {
                        ship->sprite->tintColor = ship->ionColor;
                    } else {
                        ship->sprite->tintColor = kHiliteFull - ship->sprite->tintMode;
                    }
                }
            } else {
                ship->ionColor = 0;
            }

            if (ship->index != 0) {
                if (AIShipIsEnteringHypergate(ship)) {
                    ship->sprite->translucency = 32.0F - ship->aiTimer * 2.0F;
                    if (ship->sprite->translucency < 0)
                        ship->sprite->translucency = 0;
                    if (ship->sprite->translucency > kHiliteFull)
                        ship->sprite->translucency = kHiliteFull;
                    if (gSpriteWorld->pixelDepth == 16) {
                        ship->sprite->tintMode = ship->sprite->translucency * 2;
                        if (ship->sprite->tintMode > kHiliteFull)
                            ship->sprite->tintMode = kHiliteFull;
                        ship->sprite->tintColor = 0xffff;
                    }
                    if (ship->aiTimer < 1.0F) {
                        ship->active = 0;
                        ship->parentShip = -1;
                    }
                } else if (AIShipIsEmergingFromHypergate(ship)) {
                    if (ship->aiTimer <= 16.0F && gSpriteWorld->pixelDepth == 16) {
                        w = 16.0F - ship->aiTimer; /* how much of it is out already */
                        if (w < 0)
                            w = 0;
                        if (w > 16)
                            w = 16;
                        ship->sprite->translucency = kHiliteFull - w * 2;
                        if (ship->sprite->translucency < 0)
                            ship->sprite->translucency = 0;
                        if (ship->sprite->translucency > kHiliteFull)
                            ship->sprite->translucency = kHiliteFull;
                        ship->sprite->tintMode = ship->sprite->translucency * 2;
                        if (ship->sprite->tintMode > kHiliteFull)
                            ship->sprite->tintMode = kHiliteFull;
                        ship->sprite->tintColor = 0xffff;
                    } else {
                        hideAll = 1;
                    }
                }
            }

            if (hasGlow) {
                SWSetSpriteVisible(ship->glowSprite, 1);
                w = ship->engineGlow - 4 + Rand(6); /* from here on the brightness of a light */
                if (w <= 1) {
                    SWSetSpriteVisible(ship->glowSprite, 0);
                } else {
                    if (w > kHiliteFull)
                        w = kHiliteFull;
                    if (ship->index == 0) {
                        ship->glowSprite->tintMode = 0;
                        ship->glowSprite->tintColor = systemData[ship->curSystem].mapPixel;
                    } else {
                        ship->glowSprite->tintColor = ship->sprite->tintColor;
                        ship->glowSprite->tintMode = ship->sprite->tintMode;
                        if (w > 32.0 - ship->glowSprite->tintMode * 1.5)
                            w = 32.0 - ship->glowSprite->tintMode * 1.5;
                        if (w < 0)
                            w = 0;
                    }
                    if (gSpriteWorld->pixelDepth == 8) {
                        ship->glowSprite->translucency = kHiliteFull - w;
                    } else {
                        ship->glowSprite->translucency = kHiliteFull;
                        ship->glowSprite->tintRed = w;
                        ship->glowSprite->tintGreen = w;
                        ship->glowSprite->tintBlue = w;
                    }
                }
            }

            if (hasLight) {
                if (shipClass[ship->type].blinkMode == kBlinkSquare) {
                    if (ship->lightTimer
                        > (shipClass[ship->type].blinkValue[1] > shipClass[ship->type].blinkValue[3]
                                ? shipClass[ship->type].blinkValue[1]
                                : shipClass[ship->type].blinkValue[3]))
                        ship->lightTimer =
                            (shipClass[ship->type].blinkValue[1] > shipClass[ship->type].blinkValue[3]
                                ? shipClass[ship->type].blinkValue[1]
                                : shipClass[ship->type].blinkValue[3]);
                    if (ship->blinkCount < shipClass[ship->type].blinkValue[2]) {
                        if (ship->lightTimer < 0.0F) {
                            if (ship->lightLevel > 0.0F) {
                                ship->lightLevel = 0;
                                ship->blinkCount++;
                                ship->lightTimer = shipClass[ship->type].blinkValue[0];
                            } else {
                                ship->lightLevel = kFullGlow;
                                ship->lightTimer = shipClass[ship->type].blinkValue[1];
                            }
                        } else {
                            ship->lightTimer -= gSpeedMult;
                        }
                    } else if (ship->lightTimer < 0.0F) {
                        ship->blinkCount = 0;
                        ship->lightLevel = 0;
                        ship->lightTimer = shipClass[ship->type].blinkValue[3];
                    } else {
                        ship->lightTimer -= gSpeedMult;
                    }
                } else if (shipClass[ship->type].blinkMode == kBlinkTriangle) {
                    if (ship->blinkCount == 0) {
                        if (ship->lightLevel >= shipClass[ship->type].blinkValue[2]) {
                            ship->lightLevel = shipClass[ship->type].blinkValue[2];
                            ship->blinkCount = 1;
                        } else {
                            ship->lightLevel += shipClass[ship->type].blinkValue[1] * 0.01 * gSpeedMult;
                        }
                    } else if (ship->lightLevel <= shipClass[ship->type].blinkValue[0]) {
                        ship->lightLevel = shipClass[ship->type].blinkValue[0];
                        ship->blinkCount = 0;
                    } else {
                        ship->lightLevel -= shipClass[ship->type].blinkValue[3] * 0.01 * gSpeedMult;
                    }
                } else if (shipClass[ship->type].blinkMode == kBlinkRandom) {
                    if (ship->lightTimer <= 0.0F) {
                        ship->lightLevel = shipClass[ship->type].blinkValue[0]
                                           + Rand(shipClass[ship->type].blinkValue[1] + 1
                                                  - shipClass[ship->type].blinkValue[0]);
                        ship->lightTimer = shipClass[ship->type].blinkValue[2];
                    } else {
                        ship->lightTimer -= gSpeedMult;
                        if (ship->lightTimer > shipClass[ship->type].blinkValue[2])
                            ship->lightTimer = shipClass[ship->type].blinkValue[2];
                    }
                } else {
                    ship->lightLevel = kFullGlow;
                }
                if ((shipClass[ship->type].shanFlags & kShanHideLightsDisabled) != 0 && disabled)
                    ship->lightLevel = 0;
                if (ship->lightLevel > 1.0F) {
                    SWSetSpriteVisible(ship->lightSprite, 1);
                    w = ship->lightLevel;
                    if (ship->index == 0) {
                        ship->lightSprite->tintMode = 0;
                    } else {
                        ship->lightSprite->tintColor = ship->sprite->tintColor;
                        ship->lightSprite->tintMode = ship->sprite->tintMode * 0.333;
                        if (w > 32.0 - ship->lightSprite->tintMode * 1.5)
                            w = 32.0 - ship->lightSprite->tintMode * 1.5;
                        if (w < 0)
                            w = 0;
                    }
                    if (gSpriteWorld->pixelDepth == 8) {
                        ship->lightSprite->translucency = kHiliteFull - w;
                    } else {
                        ship->lightSprite->translucency = kHiliteFull;
                        ship->lightSprite->tintRed = w;
                        ship->lightSprite->tintGreen = w;
                        ship->lightSprite->tintBlue = w;
                    }
                } else {
                    SWSetSpriteVisible(ship->lightSprite, 0);
                }
            }

            if (hasWeap) {
                if (ship->weapGlow > 0.0F) {
                    SWSetSpriteVisible(ship->weapSprite, 1);
                    if (ship->weapGlow > kFullGlow)
                        ship->weapGlow = kFullGlow;
                    w = ship->weapGlow;
                    if (ship->index == 0) {
                        ship->weapSprite->tintMode = 0;
                    } else {
                        ship->weapSprite->tintColor = ship->sprite->tintColor;
                        ship->weapSprite->tintMode = ship->sprite->tintMode;
                        if (w > 32.0 - ship->weapSprite->tintMode * 1.5)
                            w = 32.0 - ship->weapSprite->tintMode * 1.5;
                        if (w < 0)
                            w = 0;
                    }
                    if (gSpriteWorld->pixelDepth == 8) {
                        ship->weapSprite->translucency = kHiliteFull - w;
                    } else {
                        ship->weapSprite->translucency = kHiliteFull;
                        ship->weapSprite->tintRed = w;
                        ship->weapSprite->tintGreen = w;
                        ship->weapSprite->tintBlue = w;
                    }
                    ship->weapGlow -= shipClass[ship->type].weapDecay * gSpeedMult;
                    if (ship->weapGlow < -1.0F)
                        ship->weapGlow = -1.0F;
                } else {
                    SWSetSpriteVisible(ship->weapSprite, 0);
                }
            }

            if (hasShield) {
                if (ship->shieldGlow > 0.0F && ship->shield > 0.0F) {
                    SWSetSpriteVisible(ship->shieldSprite, 1);
                    ship->shieldSprite->translucency = kHiliteFull;
                    w = ship->shieldGlow;
                    h = ship->shield * 32.0 / (float)shipClass[ship->type].shield;
                    if (h > kHiliteFull)
                        h = kHiliteFull;
                    if (h < 4)
                        h = 4;
                    if (ship->shieldGlow > h)
                        ship->shieldGlow = h;
                    if (w > h)
                        w = h;
                    else if (w < 1)
                        w = 1;
                    ship->shieldSprite->tintRed = w;
                    ship->shieldSprite->tintGreen = w;
                    ship->shieldSprite->tintBlue = w;
                    ship->shieldSprite->tintMode = ship->sprite->tintMode;
                    ship->shieldSprite->tintColor = ship->sprite->tintColor;
                } else {
                    SWSetSpriteVisible(ship->shieldSprite, 0);
                }
            }

            if (ship->shieldGlow > 0.0F)
                ship->shieldGlow -= gSpeedMult;

            if (hasAlt) {
                if ((shipClass[ship->type].shanFlags & kShanStopAnimDisabled) == 0 || !disabled)
                    ship->animTimer += gSpeedMult;
                if (!altTimed && ship->animTimer > shipClass[ship->type].animDelay) {
                    ship->animTimer = 0;
                    advanceAlt = 1;
                }
                if (advanceAlt) {
                    ship->altSet++;
                    if (ship->altSet >= shipClass[ship->type].altSets)
                        ship->altSet = 0;
                }
                SWSetSpriteVisible(ship->altSprite, 1);
                SWCloneFramesFromMaster(ship->altSprite, masterShipAltSprite[ship->type]);
                SWSetCurrentFrameIndex(ship->altSprite, (nFrames * ship->altSet + frame));
                ship->altSprite->translucency = ship->sprite->translucency;
                ship->altSprite->tintColor = ship->sprite->tintColor;
                ship->altSprite->tintMode = ship->sprite->tintMode;
                ship->altSprite->tintRed = ship->sprite->tintRed;
                ship->altSprite->tintGreen = ship->sprite->tintGreen;
                ship->altSprite->tintBlue = ship->sprite->tintBlue;
            }

            if (ship->sprite != NULL)
                ship->sprite->onTop = 1;
            if (ship->altSprite != NULL)
                ship->altSprite->onTop = 1;
            if (ship->glowSprite != NULL)
                ship->glowSprite->onTop = 1;
            if (ship->weapSprite != NULL)
                ship->weapSprite->onTop = 1;
            if (ship->lightSprite != NULL)
                ship->lightSprite->onTop = 1;
            if (ship->shieldSprite != NULL)
                ship->shieldSprite->onTop = 1;

            if (ship->sprite != NULL)
                sizes[0] = GetFrameBiggestSize(ship->sprite->curFrameP);
            if (hasAlt && ship->altSprite->isVisible != 0)
                sizes[1] = GetFrameBiggestSize(ship->altSprite->curFrameP);
            if (hasGlow && ship->glowSprite->isVisible != 0)
                sizes[2] = GetFrameBiggestSize(ship->glowSprite->curFrameP);
            if (hasWeap && ship->weapSprite->isVisible != 0)
                sizes[3] = GetFrameBiggestSize(ship->weapSprite->curFrameP);
            if (hasLight && ship->lightSprite->isVisible != 0)
                sizes[4] = GetFrameBiggestSize(ship->lightSprite->curFrameP);
            if (hasShield && ship->shieldSprite->isVisible != 0)
                sizes[5] = GetFrameBiggestSize(ship->shieldSprite->curFrameP);

            best = -1;
            w = 0; /* here the greatest size */
            for (i = 0; i < kSpriteSizeSlots; i++) {
                if (sizes[i] > w) {
                    best = i;
                    w = sizes[i];
                }
            }
            if (best == 1)
                ship->altSprite->onTop = 0;
            else if (best == 2)
                ship->glowSprite->onTop = 0;
            else if (best == 3)
                ship->weapSprite->onTop = 0;
            else if (best == 4)
                ship->lightSprite->onTop = 0;
            else if (best == 5)
                ship->shieldSprite->onTop = 0;
            else
                ship->sprite->onTop = 0;
        } else {
            SWSetSpriteVisible(ship->sprite, 0);
            if (hasGlow)
                SWSetSpriteVisible(ship->glowSprite, 0);
            if (hasLight)
                SWSetSpriteVisible(ship->lightSprite, 0);
            if (hasAlt)
                SWSetSpriteVisible(ship->altSprite, 0);
            if (hasWeap)
                SWSetSpriteVisible(ship->weapSprite, 0);
            if (hasShield)
                SWSetSpriteVisible(ship->shieldSprite, 0);
        }

        PlaceShipSprite(ship->sprite, ship, w, h);
        if (hasGlow)
            PlaceShipSprite(ship->glowSprite, ship, w, h);
        if (hasLight)
            PlaceShipSprite(ship->lightSprite, ship, w, h);
        if (hasAlt)
            PlaceShipSprite(ship->altSprite, ship, w, h);
        if (hasWeap)
            PlaceShipSprite(ship->weapSprite, ship, w, h);
        if (hasShield)
            PlaceShipSprite(ship->shieldSprite, ship, w, h);

        if (ship->cloakDir != 0) {
            if ((shipClass[ship->type].flags2 & kShipSwarms) != 0)
                f = 1.5F;
            else
                f = 0.75F;
            ship->cloak += ship->cloakDir * f * gSpeedMult;
            if (ship->cloak <= 0.0F && ship->cloakDir < 0) {
                ship->cloak = 0;
                ship->cloakDir = 0;
            }
            if (ship->cloak >= kFullCloak && ship->cloakDir > 0) {
                ship->cloak = kFullCloak;
                ship->cloakDir = 0;
            }
        } else if (ship->cloak < kFullCloak && ship->cloak > 0.0F) {
            ship->cloak -= 1.0F;
        }

        if (ship->cloak > 0.0F) {
            if (IsDying(ship))
                ship->cloakDir = -2;
            if (ship->cloak >= kFullCloak) {
                if (ship->index == 0)
                    ship->sprite->translucency = 30;
                else if (shipData[0].seesCloaked[0] == 1 || ship->parentShip == 0)
                    ship->sprite->translucency = 30;
                else
                    ship->sprite->translucency = 64;
                if (red >= 16)
                    ship->sprite->tintRed = 2;
                else
                    ship->sprite->tintRed = 0;
                if (green >= 16)
                    ship->sprite->tintGreen = 2;
                else
                    ship->sprite->tintGreen = 0;
                if (blue >= 16)
                    ship->sprite->tintBlue = 2;
                else
                    ship->sprite->tintBlue = 0;
                if (hasAlt)
                    ship->altSprite->translucency = ship->sprite->translucency;
                if (hasGlow)
                    SWSetSpriteVisible(ship->glowSprite, 0);
                if (hasLight)
                    SWSetSpriteVisible(ship->lightSprite, 0);
                if (hasShield)
                    SWSetSpriteVisible(ship->shieldSprite, 0);
                w = h = 0;
            } else if (ship->sprite != NULL) {
                n = ship->cloak / 10.0F;
                w = n - Rand(n * 2 + 1); /* w, h: the trembling of a cloaked ship */
                h = n - Rand(n * 2 + 1);
                OffsetRect(&ship->sprite->destFrameRect, w, h);
                if (gSpriteWorld->pixelDepth == 16)
                    ship->sprite->translucency = kHiliteFull;
                else
                    ship->sprite->translucency = 16;
                ship->sprite->tintRed = red - ship->cloak;
                ship->sprite->tintGreen = green - ship->cloak;
                ship->sprite->tintBlue = blue - ship->cloak;
                if (ship->sprite->tintRed < 2) {
                    if (red >= 16)
                        ship->sprite->tintRed = 2;
                    else
                        ship->sprite->tintRed = 0;
                }
                if (ship->sprite->tintGreen < 2) {
                    if (green >= 16)
                        ship->sprite->tintGreen = 2;
                    else
                        ship->sprite->tintGreen = 0;
                }
                if (ship->sprite->tintBlue < 2) {
                    if (blue >= 16)
                        ship->sprite->tintBlue = 2;
                    else
                        ship->sprite->tintBlue = 0;
                }
                if (hasAlt && ship->altSprite != NULL) {
                    OffsetRect(&ship->altSprite->destFrameRect, w, h);
                    ship->altSprite->translucency = ship->sprite->translucency;
                    ship->altSprite->tintRed = ship->sprite->tintRed;
                    ship->altSprite->tintGreen = ship->sprite->tintGreen;
                    ship->altSprite->tintBlue = ship->sprite->tintBlue;
                }
                if (hasGlow && ship->glowSprite != NULL) {
                    OffsetRect(&ship->glowSprite->destFrameRect, w, h);
                    ship->glowSprite->translucency = kHiliteFull;
                    ship->glowSprite->tintRed = MIN(ship->glowSprite->tintRed, kFullCloak - ship->cloak);
                    ship->glowSprite->tintGreen = MIN(ship->glowSprite->tintGreen, kFullCloak - ship->cloak);
                    ship->glowSprite->tintBlue = MIN(ship->glowSprite->tintBlue, kFullCloak - ship->cloak);
                }
                if (hasLight && ship->lightSprite != NULL) {
                    OffsetRect(&ship->lightSprite->destFrameRect, w, h);
                    ship->lightSprite->translucency = kHiliteFull;
                    ship->lightSprite->tintRed = MIN(ship->lightSprite->tintRed, kFullCloak - ship->cloak);
                    ship->lightSprite->tintGreen = MIN(ship->lightSprite->tintGreen, kFullCloak - ship->cloak);
                    ship->lightSprite->tintBlue = MIN(ship->lightSprite->tintBlue, kFullCloak - ship->cloak);
                }
            }
            if (hasWeap && ship->weapSprite != NULL) {
                if (gSpriteWorld->pixelDepth == 8) {
                    SWSetSpriteVisible(ship->weapSprite, 0);
                } else {
                    OffsetRect(&ship->weapSprite->destFrameRect, w, h);
                    ship->weapSprite->translucency = kHiliteFull;
                    ship->weapSprite->tintRed = MIN(ship->weapSprite->tintRed, 40.0F - ship->cloak);
                    ship->weapSprite->tintGreen = MIN(ship->weapSprite->tintGreen, 40.0F - ship->cloak);
                    ship->weapSprite->tintBlue = MIN(ship->weapSprite->tintBlue, 40.0F - ship->cloak);
                }
            }
        }

        if (hideAll) {
            HideShipSprite(ship->sprite);
            HideShipSprite(ship->altSprite);
            HideShipSprite(ship->lightSprite);
            HideShipSprite(ship->weapSprite);
            HideShipSprite(ship->glowSprite);
            HideShipSprite(ship->shieldSprite);
        }

        if (IsDying(ship) && ship->type != kShipTypeEscapePod) {
            if (ship->deathTimer <= 0.0F) {
                ship->deathTimer = shipClass[ship->type].deathDelay;
                if (ship->index == 0)
                    ship->deathTimer *= 3.0F;
            } else if (ship->deathTimer <= 2.0F) {
                if (ship->index == 0) {
                    if (ST_IsSoundPlaying(klaxxonSnd) != 0)
                        ST_HaltSound(klaxxonSnd);
                    if (ST_IsSoundPlaying(warpUpSnd[0]) != 0)
                        ST_HaltSound(warpUpSnd[0]);
                    if (ST_IsSoundPlaying(warpUpSnd[1]) != 0)
                        ST_HaltSound(warpUpSnd[1]);
                    if (ST_IsSoundPlaying(warpOutSnd) != 0)
                        ST_HaltSound(warpOutSnd);
                }
#if NOVA_VER > 10000
                if ((shipClass[ship->type].flags & kShipPlanetType) == 0)
#endif
                {
                    if (shipClass[ship->type].mass < kMediumShipMass) {
                        blastRadius = 0;
                        impact = 1;
                        damage = 0;
                    } else {
#if NOVA_VER <= 10000
                        blastRadius = shipClass[ship->type].mass * 0.15 + 50.0;
                        impact = 1000;
                        damage = shipClass[ship->type].mass * 0.075 + 25.0;
#else
                        blastRadius = shipClass[ship->type].mass * 0.075 + 50.0;
                        impact = 750;
                        damage = shipClass[ship->type].mass * 0.0375 + 25.0;
#endif
                    }
                    if (blastRadius > 0) {
                        for (i = 0; i < kMaxShips; i++) {
                            if (i != ship->index && shipData[i].active != 0) {
                                delta.x = FloatAbs(shipData[i].pos.x - ship->pos.x);
                                delta.y = FloatAbs(shipData[i].pos.y - ship->pos.y);
                                if (delta.x <= blastRadius && delta.y <= blastRadius
                                        && ship->persType != kPersCaptainHector)
                                    DamageShip(&shipData[i], &ship->pos,
                                               impact, damage, damage, ship->index,
                                               0, 0, 1, 1, 0, 0);
                            }
                        }
                    }
                }
                if (ship->specialMission != -1 && ship->index != 0) {
                    if (currentMissionObjectives[ship->specialMission].active != 0
                            && currentMissions[ship->specialMission].specialShipsKilled == 0) {
                        if (currentMissions[ship->specialMission].specialShipGoal == kMissionGoalDisable
                                || (currentMissions[ship->specialMission].specialShipGoal == kMissionGoalBoard
                                    && ship->boarded == 0)
                                || (currentMissions[ship->specialMission].specialShipGoal
                                    == kMissionGoalRescue
                                    && ship->boarded == 0)
                                || currentMissions[ship->specialMission].specialShipGoal
                                    == kMissionGoalEscort) {
                            if (currentMissionObjectives[ship->specialMission].missionFailed == 0
                                    && (currentMissionObjectives[ship->specialMission].flags
                                        & kMissionHidden) == 0) {
                                PlaySound(beepSnd[kBeepAttention], 1, gSoundVolume, gSoundVolume);
                                GetIndString(msg, kGameStrList, kStrMissionFailed);
                                DisplayComm((char *)msg, kCommFrames, 0, kCommTextSize, &rgbWhite, 0, 0);
                                QuickMissionFailure(ship->specialMission);
                            }
                        }
                    }
                    currentMissions[ship->specialMission].specialShipsKilled++;
                    if (currentMissions[ship->specialMission].specialShipCount > 0)
                        currentMissions[ship->specialMission].specialShipCount--;
                }
                if (ship->parentShip == 0 && ship->aiType == kAITypeEscort && ship->specialMission == -1
                        && shipClass[ship->type].inherentAI <= kAITypeBraveTrader) {
                    DestroyPartialFleetCargo(ship->index);
                    ShipStatsToSystemInfo();
                    statusRedraw[kRedrawCargo] = 1;
                }
                if (ship->persType != -1) {
                    if (ship->persType == kPersBountyHunter) {
                        if (Rand(8) == 0)
                            personData[ship->persType].loaded = 0;
                    } else if ((personData[ship->persType].flags & kPersEscapePod) == 0) {
                        personData[ship->persType].loaded = 0;
                    }
                }
                CreateExplosion(ship->pos, shipClass[ship->type].explode2, blastRadius, 1);
                SWSetSpriteVisible(ship->sprite, 0);
                ship->active = 0;
                ship->parentShip = -1;
            } else {
                if (ship->deathTimer < 20.0F) /* one explosion in w frames */
                    w = 1;
                else if (ship->deathTimer < 40.0F)
                    w = 2;
                else if (ship->deathTimer < 60.0F)
                    w = 4;
                else
                    w = 8;
                if (Rand(w) == 0) {
                    h = GetSpriteXSize(ship->sprite) * 0.25;
                    if (h <= 0)
                        h = 1;
                    explod.x = ship->pos.x + Rand(h * 2) - h;
                    explod.y = ship->pos.y + Rand(h * 2) - h;
                    if (w <= 2 && shipClass[ship->type].deathDelay >= 60)
                        n = Rand(2);
                    else
                        n = 0;
                    if (Rand(4) == 0)
                        CreateExplosion(explod, shipClass[ship->type].explode1, 0, 1);
                    else
                        CreateExplosion(explod, shipClass[ship->type].explode1, 0, 0);
                }
            }
        }
    } else if (gameFrozen == 0) {
        ship->active = 0;
        ship->parentShip = -1;
    }

    if (ship->active != 0 && ship->curSystem == shipData[0].curSystem) {
        for (i = 0; i <= 1; i++) {
            if (ship->seesCloaked[i] < 0) {
                if (ShipCanSeeCloakedShips(ship, i))
                    ship->seesCloaked[i] = 1;
                else
                    ship->seesCloaked[i] = 0;
            }
        }
        if (ship->decloaksWhenHit < 0) {
            if (ShipDecloaksWhenHit(ship))
                ship->decloaksWhenHit = 1;
            else
                ship->decloaksWhenHit = 0;
        }
    } else {
        ship->seesCloaked[0] = ship->seesCloaked[1] = -1;
        ship->decloaksWhenHit = -1;
    }
}

#define kSpinWrap               36.0f
#define kFadeStart              32.0f
#define kMaxFade                31

/* one frame of all boxes, like the other Handle...s here */
// FUNCTION: EVNOVA 0x0042c1b0
// MAC: _HandleBoxes i386 0x0002df85 ppc 0x00032d4c
void HandleBoxes(void)
{
    short i;
    short fade;

    miningBoxesActive = 0;
    for (i = 0; i < kMaxBoxes; i++) {
        if (boxData[i].timer < 0.0f || killBoxes != 0) {
            boxData[i].timer = -2.0f;
            if (boxData[i].sprite != 0)
                SWSetSpriteVisible(boxData[i].sprite, 0);
            continue;
        }

        boxData[i].angle += boxData[i].spin * gSpeedMult;
        while (boxData[i].angle >= kSpinWrap)
            boxData[i].angle -= kSpinWrap;
        while (boxData[i].angle < 0.0f)
            boxData[i].angle += kSpinWrap;

        boxData[i].timer -= gSpeedMult;
        boxData[i].pos.x += boxData[i].vel.x * gSpeedMult;
        boxData[i].pos.y += boxData[i].vel.y * gSpeedMult;
        SWCloneFramesFromMaster(boxData[i].sprite, masterBoxSprite[boxData[i].pict]);

        if (boxData[i].sprite != 0) {
            boxData[i].sprite->tintRed = boxData[i].sprite->tintGreen = boxData[i].sprite->tintBlue = 0;
            if (boxData[i].timer >= kFadeStart) {
                boxData[i].sprite->translucency = 0;
            } else {
                fade = kFadeStart - boxData[i].timer;
                if (fade > kMaxFade)
                    fade = kMaxFade;
                boxData[i].sprite->translucency = fade;
            }
            HandleSpriteMurkiness(boxData[i].pos.x, boxData[i].pos.y, boxData[i].sprite);
            SWSetSpriteVisible(boxData[i].sprite, 1);
            SWSetCurrentFrameIndex(boxData[i].sprite, boxData[i].angle);
            SWSetSpriteLocation(boxData[i].sprite, (short)(boxData[i].pos.x - shipData[0].pos.x)
                    + screenCenter.h - GetSpriteXSize(boxData[i].sprite),
                (short)(boxData[i].pos.y - shipData[0].pos.y)
                    + screenCenter.v - GetSpriteYSize(boxData[i].sprite));
            boxData[i].sprite->userData = i;
        }
        if (boxData[i].mining != 0)
            miningBoxesActive = 1;
    }
}

#define kFadeSpan               16.0f
#define kFadeBase               32.0f
#define kAgeRate                0.25

// FUNCTION: EVNOVA 0x0042c660
// MAC: _HandleSmoke i386 0x0002e29f ppc 0x000330d4
void HandleSmoke(void)
{
    short i;
    short frame;
    short fade;
    short halfY;

    for (i = 0; i < kMaxSmoke; i++) {
        if (smokeData[i].timer >= 0.0f && killSmoke == 0 && smokeData[i].sprite != 0) {
            SWSetSpriteVisible(smokeData[i].sprite, 1);
            fade = kFadeBase - smokeData[i].timer / smokeData[i].sprite->numFrames * kFadeSpan;
            if (fade < 0)
                fade = 0;
            if (fade > kHiliteFull)
                fade = kHiliteFull;
            smokeData[i].sprite->translucency = fade; /* lost: overwritten below */
            HandleSpriteMurkiness(smokeData[i].pos.x, smokeData[i].pos.y, smokeData[i].sprite);
            smokeData[i].sprite->tintRed = kHiliteFull;
            smokeData[i].sprite->tintGreen = kHiliteFull;
            smokeData[i].sprite->tintBlue = kHiliteFull;
            smokeData[i].sprite->translucency = kHiliteFull;

            if (gameFrozen == 0)
                smokeData[i].timer += gSpeedMult * kAgeRate;

            if (smokeData[i].type == kSmokeSmall || smokeData[i].type == kSmokeSmall + kSmokePersistent) {
                if (smokeData[i].type == kSmokeSmall + kSmokePersistent)
                    frame = (short)smokeData[i].timer / 2;
                else
                    frame = smokeData[i].timer;
                if (frame <= 2) {
                    SWSetCurrentFrameIndex(smokeData[i].sprite, frame);
                } else if (frame <= 5) {
                    SWSetCurrentFrameIndex(smokeData[i].sprite, 5 - frame);
                } else {
                    SWSetSpriteVisible(smokeData[i].sprite, 0);
                    smokeData[i].timer = -1.0f;
                }
            } else {
                if (smokeData[i].type == kSmokeBig + kSmokePersistent)
                    frame = (short)smokeData[i].timer / 2;
                else
                    frame = smokeData[i].timer;
                if (frame < 8) {
                    SWSetCurrentFrameIndex(smokeData[i].sprite, frame);
                } else {
                    SWSetSpriteVisible(smokeData[i].sprite, 0);
                    smokeData[i].timer = -1.0f;
                }
            }

            frame = GetSpriteXSize(smokeData[i].sprite) / 2;
            halfY = GetSpriteYSize(smokeData[i].sprite) / 2;
            SWSetSpriteLocation(smokeData[i].sprite, (short)(smokeData[i].pos.x - shipData[0].pos.x)
                    + screenCenter.h - frame,
                (short)(smokeData[i].pos.y - shipData[0].pos.y)
                    + screenCenter.v - halfY);
        } else if (smokeData[i].sprite != 0) {
            SWSetSpriteVisible(smokeData[i].sprite, 0);
            smokeData[i].timer = -1.0f;
        }
    }
    if (killSmoke != 0) {
        ClearParticles(1);
        UpdateParticlesInWindow(gSpriteWorld);
        ClearParticles(0);
    }
}

/* the sign that the game runs at double speed */
// FUNCTION: EVNOVA 0x0042cbb0
// MAC: _HandleDoubleTimeSprite i386 0x0002e5a7 ppc 0x0003347c
void HandleDoubleTimeSprite(void)
{
    SWSetSpriteVisible(doubleTimeSprite, doubleTime);
    SWSetSpriteLocation(doubleTimeSprite, 0, 0);
    doubleTimeSprite->translucency = kHiliteFull;
    doubleTimeSprite->tintRed = doubleTimeSprite->tintGreen = doubleTimeSprite->tintBlue = kHiliteFull;
    doubleTimeSprite->tintMode = 0;
}

/* the sign that blinks when an enemy comes, shown only if the sound is off or nearly so */
// FUNCTION: EVNOVA 0x0042cc30
// MAC: _HandleAlertSprite i386 0x0002e61d ppc 0x000334f8
void HandleAlertSprite(void)
{
    if (alertSpritePending > 0) {
        SWSetSpriteVisible(alertSprite, 1);
        alertSprite->translucency = kHiliteFull;
        alertSprite->tintRed = alertSprite->tintGreen = alertSprite->tintBlue = kHiliteFull;
        alertSprite->tintMode = 0;
        if (alertSpritePending % 2 == 0)
            SWSetCurrentFrameIndex(alertSprite, 0);
        else
            SWSetCurrentFrameIndex(alertSprite, 1);
        if (frameCounter % 5 == 0)
            alertSpritePending--;
    } else {
        SWSetSpriteVisible(alertSprite, 0);
    }
}

#define kApproachSpan       1.1

// FUNCTION: EVNOVA 0x0042cd10
// MAC: _HandleStellarSprites i386 0x0002e6f1 ppc 0x00033600
void HandleStellarSprites(void)
{
    short i;
    short k;
    short j;
    short type;
    short open;
    short n;
    short h;
    short reach;
    Boolean animate;
    Boolean approach;

    for (i = 0; i < kStellarSprites; i++) {
        if (stellarSprite[i] != NULL && stellarSprite[i]->isVisible != 0
            && stellarSprite[i]->userData >= 0
            && stellarSprite[i]->userData < kMaxStellars) {
            SWSetSpriteVisible(stellarSprite[i], 1);
            k = stellarSprite[i]->userData;
            if (StellarIsDestroyed(&stellarData[k])) {
                if ((stellarData[k].flags2 & kSpobAnimWhenDestroyed) != 0)
                    animate = 1;
                else
                    animate = 0;
                type = stellarData[k].deadType;
            } else {
                if ((stellarData[k].flags2 & kSpobAnimWhenDestroyed) != 0)
                    animate = 0;
                else
                    animate = 1;
                type = stellarData[k].type;
            }
            if (!masterStellarSprite[type])
                LoadMasterStellarSprite(type);
            SWCloneFramesFromMaster(stellarSprite[i], masterStellarSprite[type]);
            if (animate && stellarData[k].numFrames > 1) {
                stellarData[k].frameTimer += gSpeedMult;
                if ((stellarData[k].flags2 & kSpobHypergate) != 0) {
                    approach = 0;
                    /* a gate's custPicID is the frame in which it stands open */
                    if (stellarData[k].custPicID >= 1
                        && stellarData[k].custPicID < stellarData[k].numFrames - 1)
                        open = stellarData[k].custPicID;
                    else
                        open = stellarData[k].numFrames / 2;
                    if (dockTarget == k && dockPermission > 0) {
                        approach = 1;
                    } else {
                        for (j = 1; j < kMaxShips; j++) {
                            if (shipData[j].active != 0 && !IsDisabled(&shipData[j])) {
                                if (AIShipIsEmergingFromHypergate(&shipData[j])
                                    && k == shipData[j].targetStellar) {
                                    approach = 1;
                                    break;
                                }
                                if (AIShipIsShipGoingToStellar(&shipData[j], k)) {
                                    reach = GetSpriteXSize(stellarSprite[i]) * 2;
                                    if (stellarData[k].curFrame >= open)
                                        reach *= kApproachSpan;
                                    if (FloatAbs(shipData[j].pos.x - stellarData[k].pos.h) < reach) {
                                        if (FloatAbs(shipData[j].pos.y - stellarData[k].pos.v)
                                                < reach) {
                                            approach = 1;
                                            break;
                                        }
                                    }
                                }
                            }
                        }
                    }
                    if (approach) {
                        if (stellarData[k].curFrame == open && stellarData[k].frame0Bias > 1)
                            n = stellarData[k].animDelay * stellarData[k].frame0Bias;
                        else
                            n = stellarData[k].animDelay;
                        if (stellarData[k].frameTimer >= n) {
                            stellarData[k].frameTimer = 0.0F;
                            if (stellarData[k].curFrame < open) {
                                stellarData[k].curFrame++;
                                stellarData[k].nextFrame = stellarData[k].curFrame;
                            } else if ((stellarData[k].flags2 & kSpobFrame0Between) != 0) {
                                if (open == stellarData[k].curFrame) {
                                    stellarData[k].curFrame = stellarData[k].nextFrame;
                                    if ((stellarData[k].flags2 & kSpobRandomFrames) != 0) {
                                        do {
                                            stellarData[k].nextFrame =
                                                Rand(stellarData[k].numFrames - open) + open;
                                        } while (open == stellarData[k].nextFrame
                                                 || stellarData[k].nextFrame == stellarData[k].curFrame);
                                    } else {
                                        stellarData[k].nextFrame = (stellarData[k].nextFrame + 1)
                                                % stellarData[k].numFrames;
                                        if (stellarData[k].nextFrame < open)
                                            stellarData[k].nextFrame = open + 1;
                                    }
                                } else {
                                    stellarData[k].curFrame = open;
                                }
                            } else {
                                stellarData[k].curFrame = stellarData[k].nextFrame;
                                if ((stellarData[k].flags2 & kSpobRandomFrames) != 0) {
                                    do {
                                        stellarData[k].nextFrame =
                                            Rand(stellarData[k].numFrames - open) + open;
                                    } while (stellarData[k].nextFrame
                                             == stellarData[k].curFrame);
                                } else {
                                    stellarData[k].nextFrame = (stellarData[k].nextFrame + 1)
                                            % stellarData[k].numFrames;
                                    if (stellarData[k].nextFrame < open)
                                        stellarData[k].nextFrame = open;
                                }
                            }
                        }
                    } else {
                        n = stellarData[k].animDelay;
                        if (stellarData[k].frameTimer >= n) {
                            stellarData[k].frameTimer = 0.0F;
                            if (stellarData[k].curFrame >= open) {
                                if ((stellarData[k].flags2 & kSpobRandomFrames) != 0) {
                                    stellarData[k].curFrame = open - 1;
                                } else if (stellarData[k].curFrame < stellarData[k].numFrames - 1) {
                                    stellarData[k].curFrame++;
                                } else {
                                    stellarData[k].curFrame = open - 1;
                                }
                            } else if (stellarData[k].curFrame > 0) {
                                stellarData[k].curFrame--;
                            }
                        }
                    }
                    SWSetCurrentFrameIndex(stellarSprite[i], stellarData[k].curFrame);
                } else {
                    if (stellarData[k].curFrame == 0 && stellarData[k].frame0Bias > 1)
                        n = stellarData[k].animDelay * stellarData[k].frame0Bias;
                    else
                        n = stellarData[k].animDelay;
                    if (stellarData[k].frameTimer >= n) {
                        stellarData[k].frameTimer = 0.0F;
                        if ((stellarData[k].flags2 & kSpobFrame0Between) != 0) {
                            if (stellarData[k].curFrame == 0) {
                                stellarData[k].curFrame = stellarData[k].nextFrame;
                                if ((stellarData[k].flags2 & kSpobRandomFrames) != 0) {
                                    do {
                                        do {
                                            stellarData[k].nextFrame = Rand(stellarData[k].numFrames);
                                        } while (stellarData[k].nextFrame == 0);
                                    } while (stellarData[k].nextFrame
                                             == stellarData[k].curFrame);
                                } else {
                                    stellarData[k].nextFrame = (stellarData[k].nextFrame + 1)
                                            % stellarData[k].numFrames;
                                    if (stellarData[k].nextFrame == 0)
                                        stellarData[k].nextFrame++;
                                }
                            } else {
                                stellarData[k].curFrame = 0;
                            }
                        } else {
                            stellarData[k].curFrame = stellarData[k].nextFrame;
                            if ((stellarData[k].flags2 & kSpobRandomFrames) != 0) {
                                do {
                                    stellarData[k].nextFrame = Rand(stellarData[k].numFrames);
                                } while (stellarData[k].nextFrame
                                         == stellarData[k].curFrame);
                            } else {
                                stellarData[k].nextFrame = (stellarData[k].nextFrame + 1)
                                        % stellarData[k].numFrames;
                            }
                        }
                        SWSetCurrentFrameIndex(stellarSprite[i], stellarData[k].curFrame);
                    }
                }
            } else {
                SWSetCurrentFrameIndex(stellarSprite[i], 0);
            }
            n = GetSpriteXSize(stellarSprite[i]) / 2;
            h = GetSpriteYSize(stellarSprite[i]) / 2;
            stellarSprite[i]->translucency = 0;
            stellarSprite[i]->tintRed = 0;
            stellarSprite[i]->tintGreen = 0;
            stellarSprite[i]->tintBlue = 0;
            HandleSpriteMurkiness(stellarData[k].pos.h, stellarData[k].pos.v, stellarSprite[i]);
            SWSetSpriteLocation(stellarSprite[i], (short)(stellarData[k].pos.h - shipData[0].pos.x)
                    + screenCenter.h - n,
                (short)(stellarData[k].pos.v - shipData[0].pos.y)
                    + screenCenter.v - h);
        }
    }
}

#define kShotSpinRange          36

/* stellars fire at ships */
// FUNCTION: EVNOVA 0x0042d890
// MAC: _HandleStellarWeapons i386 0x0002ef3a ppc 0x00033eac
void HandleStellarWeapons(void)
{
    FloatPoint pos;
    short i;
    short j;
    short k;
    short stel;
    short reload;
    short target;
    float dist;
    float range;
    float best;
    unsigned char disableOnly;

    if (gameFrozen != 0)
        return;

    for (i = 0; i < kNavSlots; i++) {
        stel = systemData[shipData->curSystem].navDefault[i];
        if (stel == -1)
            continue;
        if (stellarData[stel].loaded == 0)
            continue;
        if (stellarData[stel].weapon == -1)
            continue;
#if NOVA_VER > 10004
        if (StellarIsDestroyed(&stellarData[stel]))
            continue;
#endif
        if (stellarData[stel].reloadTimer <= 0.0) {
            target = -1;
#if NOVA_VER <= 10004
            range = weaponStats[stellarData[stel].weapon].speed100
                    * weaponStats[stellarData[stel].weapon].lifetime;
#else
            range = weaponStats[stellarData[stel].weapon].totalRange;
#endif
            range *= range;
            if ((weaponStats[stellarData[stel].weapon].flags2 & kWeapNotDestroying) != 0
                    || weaponStats[stellarData[stel].weapon].damage[kMassDamage] == 0)
                disableOnly = 1;
            else
                disableOnly = 0;

            pos.x = stellarData[stel].pos.h;
            pos.y = stellarData[stel].pos.v;
            for (k = 0; k < kMaxShips; k++) {
                if (shipData[k].active == 0)
                    continue;
                if (ShipIsCloaked(&shipData[k]))
                    continue;
                if (!IsThreatToStellar(&shipData[k], &stellarData[stel]))
                    continue;
                dist = XYFloatSquaredDist(&pos, &shipData[k].pos);
                if (dist <= range) {
                    if (disableOnly != 0 && IsDisabled(&shipData[k]))
                        continue;
                    if (dist < best || target == -1) {
                        target = k;
                        best = dist;
                    }
                }
            }
            if (target == -1)
                continue;

            j = -1;
            for (k = 0; k < kMaxShots; k++) {
                if (shotData[k].life < kShotSpentLife) {
                    j = k;
                    break;
                }
            }
            if (j == -1)
                continue;

            shotData[j].pos.x = stellarData[stel].pos.h;
            shotData[j].pos.y = stellarData[stel].pos.v;
            shotData[j].vel.x = 0.0f;
            shotData[j].vel.y = 0.0f;
            shotData[j].weapType = stellarData[stel].weapon;
            shotData[j].owner = -1;
            shotData[j].target = target;
            shotData[j].disableOnly = WeaponDisableOnly(shotData[j].weapType);
            shotData[j].life = weaponStats[shotData[j].weapType].lifetime;
            shotData[j].subDepth = 0;
            shotData[j].fade = 0;
            if ((weaponStats[shotData[j].weapType].flags & kWeapCycleFromFirstFrame) != 0)
                shotData[j].frame = 0;
            else
                shotData[j].frame = Rand(kShotSpinRange);
            shotData[j].frameTimer = 0;
            shotData[j].decayCount = 0;
            if (weaponStats[shotData[j].weapType].decay > 0)
                shotData[j].decayTimer = 0.0f;
            else
                shotData[j].decayTimer = -1.0f;
            shotData[j].curSystem = shipData->curSystem;
            shotData[j].guidanceState = kShotStateNormal;
            if (weaponStats[shotData[j].weapType].durability > 0)
                shotData[j].durabilityLeft = weaponStats[shotData[j].weapType].durability;
            else
                shotData[j].durabilityLeft = 0;
            shotData[j].angle = CalcSpobLeadAngle(&stellarData[stel], &shipData[target]);
            if (weaponStats[shotData[j].weapType].inaccuracy > 0) {
                shotData[j].angle += Rand(weaponStats[shotData[j].weapType].inaccuracy * 2)
                        - weaponStats[shotData[j].weapType].inaccuracy;
                if (shotData[j].angle < 0.0f)
                    shotData[j].angle += kFullCircleF;
                if (shotData[j].angle >= kFullCircleF)
                    shotData[j].angle -= kFullCircleF;
            }
            Accel(shotData[j].angle, weaponStats[shotData[j].weapType].speed100, &shotData[j].vel);
            for (k = 0; k < kJamTypes; k++) {
                if (weaponStats[shotData[j].weapType].jamVuln[k] > 0)
                    shotData[j].jamRoll[k] = Rand(weaponStats[shotData[j].weapType].jamVuln[k] + 1);
                else
                    shotData[j].jamRoll[k] = 0;
            }
            PutSpriteInLayer(shotData[j].sprite, shotLayer);
            SWSetSpriteCollideProc(shotData[j].sprite, 0);
            SWCloneFramesFromMaster(shotData[j].sprite,
                         masterShotSprite[weaponStats[shotData[j].weapType].graphic]);

            reload = weaponStats[stellarData[stel].weapon].reload;
            if (weaponStats[stellarData[stel].weapon].burstCount > 0) {
                stellarData[stel].burstShots++;
                if (stellarData[stel].burstShots
#if NOVA_VER <= 10000
                        >= weaponStats[stellarData[stel].weapon].burstCount) {
#else
                        >= WeaponBurstInterval(stellarData[stel].weapon, 1)) {
#endif
                    stellarData[stel].burstShots = 0;
                    reload = weaponStats[stellarData[stel].weapon].burstReload;
                }
            }
            stellarData[stel].reloadTimer = reload;
            PlaySoundDistance(-1, shotSnd[weaponStats[shotData[j].weapType].sound], 5,
                            &shotData[j].pos, &shipData->pos);
        } else {
            stellarData[stel].reloadTimer -= gSpeedMult;
        }
    }
}

#define kSlotFree           (-1.0)

#define kAlphaMax           29
#define kAlphaMin           2
#define kStarMurkScale      0.9

// FUNCTION: EVNOVA 0x0042e160
// MAC: _HandleExplods i386 0x0002f5d2 ppc 0x000346c8
void HandleExplods(void)
{
    short i;
    short w;
    short h;
    short fade;

    for (i = 0; i < kMaxExplods; i++) {
        if (explodData[i].timer >= 0.0F && killExplods == 0) {
            if (explodData[i].delay > 0.0F) {
                SWSetSpriteVisible(explodData[i].sprite, 0);
                if (gameFrozen == 0)
                    explodData[i].delay -=
                        explodType[explodData[i].type].frameRate * gSpeedMult;
            } else {
                SWSetSpriteVisible(explodData[i].sprite, 1);
                SWSetCurrentFrameIndex(explodData[i].sprite, explodData[i].timer);
                w = GetSpriteXSize(explodData[i].sprite) / 2;
                h = GetSpriteYSize(explodData[i].sprite) / 2;
                SWSetSpriteLocation(explodData[i].sprite, (short)(explodData[i].pos.x - shipData[0].pos.x)
                        + screenCenter.h - w,
                    (short)(explodData[i].pos.y - shipData[0].pos.y)
                        + screenCenter.v - h);
                fade = kFadeBase - explodData[i].timer / explodData[i].sprite->numFrames * kFadeSpan;
                if (fade < 0)
                    fade = 0;
                if (fade > kHiliteFull)
                    fade = kHiliteFull;
                explodData[i].sprite->translucency = fade; /* lost: overwritten below */
                HandleSpriteMurkiness(explodData[i].pos.x, explodData[i].pos.y, explodData[i].sprite);
                explodData[i].sprite->tintRed = kHiliteFull;
                explodData[i].sprite->tintGreen = kHiliteFull;
                explodData[i].sprite->tintBlue = kHiliteFull;
                explodData[i].sprite->translucency = kHiliteFull;
                if (gameFrozen == 0)
                    explodData[i].timer +=
                        explodType[explodData[i].type].frameRate * gSpeedMult;
                if ((short)explodData[i].timer >= explodData[i].sprite->numFrames)
                    explodData[i].timer = kSlotFree;
            }
        } else {
            SWSetSpriteVisible(explodData[i].sprite, 0);
            explodData[i].timer = kSlotFree;
        }
    }
}

// FUNCTION: EVNOVA 0x0042e590
// MAC: _HandleStars i386 0x0002f87d ppc 0x00034a14
void HandleStars(void)
{
    short i;
    short x;
    short y;
    short viewW;
    short viewH;
    short w;
    short h;
    short alpha;
    Boolean wrapped;

    viewW = gSpriteWorld->windRect.right - gSpriteWorld->windRect.left;
    viewH = gSpriteWorld->windRect.bottom - gSpriteWorld->windRect.top;
    if (systemData[shipData[0].curSystem].murk == 0) {
        alpha = kHiliteFull;
    } else {
        alpha = systemData[shipData[0].curSystem].murk * kStarMurkScale;
        if (alpha > kAlphaMax)
            alpha = kAlphaMax;
        if (alpha < kAlphaMin)
            alpha = kAlphaMin;
    }
    for (i = 0; i < kMaxStars; i++) {
        if (starData[i].live != 0) {
            SWSetSpriteVisible(starData[i].sprite, 1);
            SWSetCurrentFrameIndex(starData[i].sprite, starData[i].frame);
            SWSetSpriteDrawProc(starData[i].sprite, BlitPixieRLETranslucentDrawProc);
            if (gSpriteWorld->pixelDepth == kDepth16) {
                starData[i].sprite->translucency = kHiliteFull;
                starData[i].sprite->tintMode = 0;
                starData[i].sprite->tintRed = alpha;
                starData[i].sprite->tintGreen = alpha;
                starData[i].sprite->tintBlue = alpha;
            } else {
                if (alpha == kHiliteFull)
                    starData[i].sprite->translucency = 0;
                else
                    starData[i].sprite->translucency = alpha;
                starData[i].sprite->tintMode = 0;
                starData[i].sprite->tintRed = 0;
                starData[i].sprite->tintGreen = 0;
                starData[i].sprite->tintBlue = 0;
            }
            if (doubleTime) { /* BUG: no effect: the two lines below measure again */
                w = GetSpriteXSize(starData[i].sprite);
                h = GetSpriteYSize(starData[i].sprite);
            } else {
                w = GetSpriteXSize(starData[i].sprite) / 2;
                h = GetSpriteYSize(starData[i].sprite) / 2;
            }
            w = GetSpriteXSize(starData[i].sprite);
            h = GetSpriteYSize(starData[i].sprite);
            wrapped = 0;
            x = w / 2 + starData[i].sprite->destFrameRect.left;
            y = h / 2 + starData[i].sprite->destFrameRect.top;
            if (x < -w * 2) {
                starData[i].pos.x += viewW + w * 2;
                starData[i].pos.y = shipData[0].pos.y + Rand(viewH) - viewH / 2;
                wrapped = 1;
            } else if (x > viewW + w * 2) {
                starData[i].pos.x -= viewW + w * 2;
                starData[i].pos.y = shipData[0].pos.y + Rand(viewH) - viewH / 2;
                wrapped = 1;
            }
            if (y < -h * 2) {
                starData[i].pos.y += viewH + h * 2;
                starData[i].pos.x = shipData[0].pos.x + Rand(viewW) - viewW / 2;
                wrapped = 1;
            } else if (y > viewH + h * 2) {
                starData[i].pos.y -= viewH + h * 2;
                starData[i].pos.x = shipData[0].pos.x + Rand(viewW) - viewW / 2;
                wrapped = 1;
            }
            x = screenCenter.h + (short)(starData[i].pos.x - shipData[0].pos.x);
            y = screenCenter.v + (short)(starData[i].pos.y - shipData[0].pos.y);
            SWSetSpriteLocation(starData[i].sprite, x - w, y - h);
        } else {
            SWSetSpriteVisible(starData[i].sprite, 0);
        }
    }
}

#define kNavTargetCorners   4
#define kNoSpriteHalfSize   64

#define kFrameNormal        0
#define kFrameDominated     4

/* the four corners around the player's target stellar */
// FUNCTION: EVNOVA 0x0042eac0
// MAC: _HandleNavTargetSprites i386 0x0002fcaf ppc 0x00034f18
void HandleNavTargetSprites(void)
{
    short i;
    short frame;
    short half;
    ShortPoint pt;

    if (shipData[0].targetStellar != -1 && shipData[0].navTargetKind == kNavTargetStellar) {
        if (navTargetExpand > 0.0F)
            navTargetExpand -= gSpeedMult * kExpandRate;
        if (navTargetExpand < 0.0F)
            navTargetExpand = 0.0F;
        for (i = 0; i < kNavTargetCorners; i++)
            SWSetSpriteVisible(navTargetSprite[i], 1);
        if (stellarData[shipData[0].targetStellar].dominated != 0)
            frame = kFrameDominated;
        else
            frame = kFrameNormal;
        for (i = 0; i < kNavTargetCorners; i++)
            SWSetCurrentFrameIndex(navTargetSprite[i], i + frame);
        pt.h = (stellarData[shipData[0].targetStellar].pos.h - (short)shipData[0].pos.x)
                + screenCenter.h;
        pt.v = (stellarData[shipData[0].targetStellar].pos.v - (short)shipData[0].pos.y)
                + screenCenter.v;
        half = kNoSpriteHalfSize;
        for (frame = 0; frame < kStellarSprites; frame++) {
            if (stellarSprite[frame]->isVisible != 0
                && stellarSprite[frame]->userData == shipData[0].targetStellar) {
                half = (GetSpriteXSize(stellarSprite[frame]) > GetSpriteYSize(stellarSprite[frame])
                        ? GetSpriteXSize(stellarSprite[frame])
                        : GetSpriteYSize(stellarSprite[frame])) / 2;
                break;
            }
        }
        half += (short)navTargetExpand;
        SWSetSpriteLocation(navTargetSprite[0], pt.h - half - kBracketInset, pt.v - half - kBracketInset);
        SWSetSpriteLocation(navTargetSprite[1], pt.h + half, pt.v - half - kBracketInset);
        SWSetSpriteLocation(navTargetSprite[2], pt.h + half, pt.v + half);
        SWSetSpriteLocation(navTargetSprite[3], pt.h - half - kBracketInset, pt.v + half);
    } else {
        navTargetExpand = 0.0F;
        for (i = 0; i < kNavTargetCorners; i++)
            SWSetSpriteVisible(navTargetSprite[i], 0);
    }
}

#define kWeapTargetCorners  4

#define kFrameHostile       0
#define kFrameNeutral       4
#define kFrameAlly          8
#define kFrameDisabled      12

/* the four corners around his target ship */
// FUNCTION: EVNOVA 0x0042ede0
// MAC: _HandleWeapTargetSprites i386 0x0002ff1a ppc 0x00035200
void HandleWeapTargetSprites(void)
{
    short i;
    short frame;
    ShortPoint pt;
    short half;

    if (shipData[0].targetShip != -1) {
        if (weapTargetExpand > 0.0F)
            weapTargetExpand -= gSpeedMult * kExpandRate;
        if (weapTargetExpand < 0.0F)
            weapTargetExpand = 0.0F;
        for (i = 0; i < kWeapTargetCorners; i++)
            SWSetSpriteVisible(weapTargetSprite[i], 1);
        if (IsDisabled(&shipData[shipData[0].targetShip])) {
            frame = kFrameDisabled;
        } else {
            if (shipData[shipData[0].targetShip].parentShip == 0
                && shipData[shipData[0].targetShip].defenseStellar == -1) {
                frame = kFrameAlly;
            } else if (IsThreatToPlayer(&shipData[shipData[0].targetShip])) {
                frame = kFrameHostile;
            } else {
                frame = kFrameNeutral;
            }
            if (shipData[shipData[0].targetShip].parentShip > 0
                && shipData[shipData[shipData[0].targetShip].parentShip].parentShip == 0)
                frame = kFrameAlly;
        }
        for (i = 0; i < kWeapTargetCorners; i++)
            SWSetCurrentFrameIndex(weapTargetSprite[i], i + frame);
        pt.h = (short)(shipData[shipData[0].targetShip].pos.x - shipData[0].pos.x) + screenCenter.h;
        pt.v = (short)(shipData[shipData[0].targetShip].pos.y - shipData[0].pos.y) + screenCenter.v;
        half = (GetSpriteXSize(shipData[shipData[0].targetShip].sprite)
                    > GetSpriteYSize(shipData[shipData[0].targetShip].sprite)
                ? GetSpriteXSize(shipData[shipData[0].targetShip].sprite)
                : GetSpriteYSize(shipData[shipData[0].targetShip].sprite)) / 2;
        half += (short)weapTargetExpand;
        SWSetSpriteLocation(weapTargetSprite[0], pt.h - half - kBracketInset, pt.v - half - kBracketInset);
        SWSetSpriteLocation(weapTargetSprite[1], pt.h + half, pt.v - half - kBracketInset);
        SWSetSpriteLocation(weapTargetSprite[2], pt.h + half, pt.v + half);
        SWSetSpriteLocation(weapTargetSprite[3], pt.h - half - kBracketInset, pt.v + half);
    } else {
        weapTargetExpand = 0.0F;
        for (i = 0; i < kWeapTargetCorners; i++)
            SWSetSpriteVisible(weapTargetSprite[i], 0);
    }
}

#if NOVA_VER <= 10000
#define kFloatingMapTicks 300
#else
#define kFloatingMapTicks 500
#endif

/* takes the message line and the floating map away when their time is over */
// FUNCTION: EVNOVA 0x0042f1b0
// MAC: _HandleComm i386 0x000301b9 ppc 0x00035524
void HandleComm(void)
{
    if (commCount >= 0) {
        commCount--;
        if (commCount <= 0) {
            SWSetPortToBackground(gSpriteWorld);
            SetSystemBackgroundColor();
            PaintRect(&commRect);
            ForeColor(blackColor);
            SWSetPortToWindow(gSpriteWorld);
            CopyBits(GetPortPixMapBits(
                         gSpriteWorld->backFrameP->framePort),
                     GetPortPixMapBits(gSpriteWorld->workFrameP->framePort),
                     &commRect, &commRect, srcCopy, NULL);
        }
    }
    if (showFloatingMap > 0) {
        if (TicksPassed(floatingMapStartTime, kFloatingMapTicks))
            showFloatingMap = 0;
    }
}

#define kMaxCoronaFrames 16
#define kBeamParticleSpread 25
#define kRockDamageScale 10
#define kRockSpeedLimit 2.0f

// FUNCTION: EVNOVA 0x0042f270
// MAC: _HandleBeams i386 0x00030295 ppc 0x0003561c
void HandleBeams(unsigned char advance)
{
    FloatPoint off;
    short shipAngle;
    FloatPoint drawPt;
    short i;
    short j;
    short angle;
    FloatPoint muzzle;
    short massDmg;
    short energyDmg;
    short impact;
    short ownerType;
    short size;
    short diff;
    short hitAngle;
    short pullAngle;
    short parent;
    short best;
    short bestRoid;
    int32_t range;
    int32_t dist;
    int32_t len;
    int32_t bestDist;
    short frame;
    short unused;
    Boolean notSelf;
    Boolean corona;
    Boolean isAlly;
    Boolean reachable;
    Boolean eligible;

    for (i = 0; i < kMaxBeams; i++) {
        if (beamData[i].state > -1 && beamData[i].owner != -1) {
            corona = 0;
            if (beamData[i].state == 0 && weaponStats[beamData[i].weapType].decay > 0) {
                beamData[i].frame++;
                frame = weaponStats[beamData[i].weapType].coronaFalloff + beamData[i].frame;
                if (frame < kMaxCoronaFrames)
                    corona = 1;
            }
            if (!corona && gameFrozen == 0 && (beamData[i].state > 0 || advance))
                beamData[i].state--;
            if (killShots)
                beamData[i].state = -1;
            if (advance) {
                beamData[i].lastHead = beamData[i].head;
                beamData[i].lastTail = beamData[i].tail;
            }
            if (advance) {
                angle = shipData[beamData[i].owner].sprite->curFrameIndex
                        % shipClass[shipData[beamData[i].owner].type].framesPer;
                angle *= 360.0 / (float)shipClass[shipData[beamData[i].owner].type].framesPer;
                shipAngle = angle;

#if NOVA_VER <= 10000
                if (beamData[i].target != -1) {
                    if (weaponStats[beamData[i].weapType].guidance == kGuidancePDBeam
                        && beamData[i].targetIsShot == 1) {
                        if (shotData[beamData[i].target].life >= 0.0f) {
                            off.x = shipData[beamData[i].owner].pos.x;
                            off.y = shipData[beamData[i].owner].pos.y;
                            if (beamData[i].owner != -1
                                && beamData[i].lane >= 0 && beamData[i].lane <= kExitLanes - 1
                                && beamData[i].mount >= 0 && beamData[i].mount <= kWeapExits - 1) {
                                ownerType = shipData[beamData[i].owner].type;
                                Accel(shipAngle, shipClass[ownerType]
                                          .weapPos[beamData[i].mount][beamData[i].lane].v,
                                      &off);
                                Accel((shipAngle + kQuarterCircle) % kFullCircle, shipClass[ownerType]
                                          .weapPos[beamData[i].mount][beamData[i].lane].h,
                                      &off);
                                if (off.y < 0.0) {
                                    off.x *= shipClass[ownerType].compress[0].x;
                                    off.y *= shipClass[ownerType].compress[0].y;
                                } else {
                                    off.x *= shipClass[ownerType].compress[1].x;
                                    off.y *= shipClass[ownerType].compress[1].y;
                                }
                                off.y -= shipClass[ownerType].weapPosZ[beamData[i].mount][beamData[i].lane];
                            }
                            angle = CalcInterceptAngle(&off, &shotData[beamData[i].target].pos);
                        } else {
                            beamData[i].state = -1;
                            beamData[i].target = -1;
                        }
                    } else {
                        if (shipData[beamData[i].target].active)
                            angle = CalcInterceptAngle(&shipData[beamData[i].owner].pos,
                                &shipData[beamData[i].target].pos);
                        else
                            beamData[i].state = -1;
                    }
                }

#else
                if (beamData[i].target != -1
                    && weaponStats[beamData[i].weapType].guidance != kGuidanceBeam) {
                    off.x = off.y = 0.0f;
                    if (beamData[i].owner != -1
                        && beamData[i].lane >= 0 && beamData[i].lane <= kExitLanes - 1
                        && beamData[i].mount >= 0 && beamData[i].mount <= kWeapExits - 1) {
                        ownerType = shipData[beamData[i].owner].type;
                        Accel(shipAngle, shipClass[ownerType]
                                  .weapPos[beamData[i].mount][beamData[i].lane].v,
                              &off);
                        Accel((shipAngle + kQuarterCircle) % kFullCircle, shipClass[ownerType]
                                  .weapPos[beamData[i].mount][beamData[i].lane].h,
                              &off);
                        if (off.y < 0.0) {
                            off.x *= shipClass[ownerType].compress[0].x;
                            off.y *= shipClass[ownerType].compress[0].y;
                        } else {
                            off.x *= shipClass[ownerType].compress[1].x;
                            off.y *= shipClass[ownerType].compress[1].y;
                        }
                        off.y -= shipClass[ownerType].weapPosZ[beamData[i].mount][beamData[i].lane];
                    }
                    off.x += shipData[beamData[i].owner].pos.x;
                    off.y += shipData[beamData[i].owner].pos.y;

                    if (weaponStats[beamData[i].weapType].guidance == kGuidancePDBeam
                        && beamData[i].targetIsShot == 1) {
                        if (shotData[beamData[i].target].life >= 0.0f)
                            angle = CalcInterceptAngle(&off, &shotData[beamData[i].target].pos);
                        else {
                            beamData[i].state = -1;
                            beamData[i].target = -1;
                        }
                    } else {
                        if (shipData[beamData[i].target].active)
                            angle = CalcInterceptAngle(&off, &shipData[beamData[i].target].pos);
                        else
                            beamData[i].state = -1;
                    }
                }

#endif
                if (weaponStats[beamData[i].weapType].inaccuracy > 0
                    && weaponStats[beamData[i].weapType].guidance != kGuidancePDBeam)
                    angle += Rand(weaponStats[beamData[i].weapType].inaccuracy * 2)
                            - weaponStats[beamData[i].weapType].inaccuracy;

                muzzle.x = shipData[beamData[i].owner].pos.x;
                muzzle.y = shipData[beamData[i].owner].pos.y;
                if (beamData[i].owner != -1
                    && beamData[i].lane >= 0 && beamData[i].lane <= kExitLanes - 1
                    && beamData[i].mount >= 0 && beamData[i].mount <= kWeapExits - 1) {
                    off.x = off.y = 0.0f;
                    ownerType = shipData[beamData[i].owner].type;
                    Accel(shipAngle, shipClass[ownerType]
                              .weapPos[beamData[i].mount][beamData[i].lane].v,
                          &off);
                    Accel((shipAngle + kQuarterCircle) % kFullCircle, shipClass[ownerType]
                              .weapPos[beamData[i].mount][beamData[i].lane].h,
                          &off);
                    if (off.y < 0.0) {
                        off.x *= shipClass[ownerType].compress[0].x;
                        off.y *= shipClass[ownerType].compress[0].y;
                    } else {
                        off.x *= shipClass[ownerType].compress[1].x;
                        off.y *= shipClass[ownerType].compress[1].y;
                    }
                    off.y -= shipClass[ownerType].weapPosZ[beamData[i].mount][beamData[i].lane];
                    muzzle.x += off.x;
                    muzzle.y += off.y;
                }

                drawPt.x = muzzle.x - shipData[0].pos.x + screenCenter.h;
                drawPt.y = muzzle.y - shipData[0].pos.y + screenCenter.v;
                beamData[i].head.h = drawPt.x;
                beamData[i].head.v = drawPt.y;

                if (beamData[i].state >= 0) {
                    if (weaponStats[beamData[i].weapType].guidance == kGuidancePDBeam
                        && beamData[i].targetIsShot == 1) {
                        if (beamData[i].target != -1) {
                            beamData[i].tail.h = shotData[beamData[i].target].pos.x - shipData[0].pos.x
                                    + screenCenter.h;
                            beamData[i].tail.v = shotData[beamData[i].target].pos.y - shipData[0].pos.y
                                    + screenCenter.v;
                            massDmg = weaponStats[beamData[i].weapType].damage[kMassDamage];
                            energyDmg = weaponStats[beamData[i].weapType].damage[kEnergyDamage] / 2;
#if NOVA_VER > 10000 && NOVA_VER <= 10009
                            if (weaponStats[beamData[i].weapType].lifetime
                                    >= weaponStats[beamData[i].weapType].reload
                                && beamData[i].owner >= 0 && beamData[i].owner < kMaxShips
                                && shipData[beamData[i].owner].weap[beamData[i].weapType].count > 1) {
                                massDmg *= shipData[beamData[i].owner].weap[beamData[i].weapType].count;
                                energyDmg *= shipData[beamData[i].owner].weap[beamData[i].weapType].count;
                            }
#endif
                            if (doubleTime) {
                                massDmg *= 2;
                                energyDmg *= 2;
                            }
                            if (shotData[beamData[i].target].durabilityLeft > 0)
                                shotData[beamData[i].target].durabilityLeft -= massDmg + energyDmg;
                            else {
                                shotData[beamData[i].target].life = 0;
                                SWSetSpriteVisible(shotData[beamData[i].target].sprite, 0);
                                SpawnExplod(shotData[beamData[i].target].pos, beamData[i].owner, 0, 0);
                            }
                        }
                    } else {
                        if (weaponStats[beamData[i].weapType].flags2 & kWeapUsesShipSprite)
                            shipData[beamData[i].owner].weapGlow = kFullGlow;
#if NOVA_VER > 10008 /* BUG: 1.0.8 stamps no fireTick, so a ship folds up under a long-lived beam */
                        shipData[beamData[i].owner].fireTick = ReadTick();
#endif

                        best = -1;
                        for (j = 0; j < kMaxShips; j++) {
                            notSelf = 1;
                            eligible = 1;
                            if (shipData[j].parentShip != -1) {
                                if (shipData[j].parentShip == beamData[i].owner)
                                    notSelf = 0;
                                if (AlliedWithPlayer(&shipData[j])
                                    && AlliedWithPlayer(&shipData[beamData[i].owner]))
                                    notSelf = 0;
                            }
                            if (j == 0)
                                isAlly = 1;
                            else
                                isAlly = AlliedWithPlayer(&shipData[j]);

                            reachable = 0;
                            parent = beamData[i].owner;
                            do {
                                if (parent == 0) {
                                    reachable = 1;
                                    break;
                                }
                                if (parent == -1)
                                    break;
                                parent = shipData[parent].parentShip;
                            } while (parent != -1);

                            if (eligible && reachable && shipData[j].dude != -1
                                && (dudeData[shipData[j].dude].flags
                                    & kDudeUntouchable))
                                eligible = 0;
                            if (eligible && isAlly) {
                                if (shipData[beamData[i].owner].dude != -1) {
                                    if (dudeData[shipData[beamData[i].owner].dude].flags
                                        & kDudeUntouchable)
                                        eligible = 0;
                                } else if (shipData[beamData[i].owner].parentShip != -1
                                           && shipData[shipData[beamData[i].owner].parentShip]
                                                  .dude != -1
                                           && (dudeData[shipData[shipData[beamData[i].owner]
                                                   .parentShip].dude].flags
                                               & kDudeUntouchable))
                                    eligible = 0;
                            }
                            if (j == shipData[beamData[i].owner].parentShip)
                                notSelf = 0;
                            if ((weaponStats[beamData[i].weapType].flags & kWeapBigSmoke)
                                != (shipClass[shipData[j].type].flags & kShipPlanetType)) /* BUG: Flags, not Flags2 */
                                eligible = 0;

                            if (j != beamData[i].owner && notSelf && eligible
                                && shipData[j].active
                                && shipData[j].curSystem
                                   == shipData[beamData[i].owner].curSystem
                                && shipData[j].type != kShipTypeEscapePod) {
                                size = GetMasterShipSpriteXSize(shipData[j].type) * 0.66;
                                range = weaponStats[beamData[i].weapType].beamLength + size / 2;
                                if (XYFloatSquaredDist(&shipData[j].pos, &muzzle) <= range * range) {
                                    unused = 0;
                                    off.x = shipData[beamData[i].owner].pos.x;
                                    off.y = shipData[beamData[i].owner].pos.y;
#if NOVA_VER <= 10001
                                    diff = CalcInterceptAngle(&shipData[beamData[i].owner].pos,
                                        &shipData[j].pos);
#else
                                    diff = CalcInterceptAngle(&muzzle, &shipData[j].pos);
#endif
                                    hitAngle = size * 10 / 32;
                                    if (abs(diff - angle) <= hitAngle) {
#if NOVA_VER <= 10001
                                        dist = XYFloatSquaredDist(
                                            &shipData[j].pos,
                                            &shipData[beamData[i].owner].pos);
#else
                                        dist = XYFloatSquaredDist(&shipData[j].pos, &muzzle);
#endif
                                        if (dist < bestDist || best == -1) {
                                            bestDist = dist;
                                            best = j;
                                        }
                                    }
                                }
                            }
                        }

#if NOVA_VER <= 10000
                        if (best > 0 && AIShipIsAttackingAsteroid(&shipData[best]))
#else
                        if (beamData[i].owner > 0 && best != -1
                            && AIShipIsAttackingAsteroid(&shipData[beamData[i].owner]))
#endif
                            best = -1;

                        if (best != -1) {
                            j = best;
                            off = muzzle;
                            len = sqrt(XYFloatSquaredDist(&muzzle, &shipData[best].pos))
                                    - GetMasterShipSpriteXSize(shipData[best].type) * 0.2;
                            Accel(angle, len, &off);
                            CreateExplosion(off,
                                weaponStats[beamData[i].weapType].explodType,
                                weaponStats[beamData[i].weapType].blastRadius, 1);
#if NOVA_VER <= 10006
                            if (weaponStats[beamData[i].weapType].ionization > 0) {
                                shipData[j].ionization += weaponStats[beamData[i].weapType].ionization;
                                if (gSpriteWorld->pixelDepth == 8) {
                                    if (shipData[j].ionColor == 0)
                                        shipData[j].ionColor =
                                            weaponStats[beamData[i].weapType].ionizeColor;
                                } else
                                    shipData[j].ionColor |= weaponStats[beamData[i].weapType].ionizeColor;
                            }
#else
                            IonizeShip(&shipData[j], &weaponStats[beamData[i].weapType], 0);
#endif
                            if (weaponStats[beamData[i].weapType].hitParticles > 0)
                                SpawnParticles(off.x, off.y,
                                    weaponStats[beamData[i].weapType].hitPartVel, kBeamParticleSpread,
                                    weaponStats[beamData[i].weapType].hitPartLife,
                                    weaponStats[beamData[i].weapType].hitPartLife * kParticleLifeScale,
                                    weaponStats[beamData[i].weapType].hitPartColor, kHiliteFull,
                                    weaponStats[beamData[i].weapType].hitParticles, 0);

                            massDmg = weaponStats[beamData[i].weapType].damage[kMassDamage];
                            energyDmg = weaponStats[beamData[i].weapType].damage[kEnergyDamage];
                            impact = weaponStats[beamData[i].weapType].impact;
#if NOVA_VER > 10000 && NOVA_VER <= 10006
                            if (weaponStats[beamData[i].weapType].lifetime
                                    >= weaponStats[beamData[i].weapType].reload
                                && beamData[i].owner >= 0 && beamData[i].owner < kMaxShips
                                && shipData[beamData[i].owner].weap[beamData[i].weapType].count > 1) {
                                massDmg *= shipData[beamData[i].owner].weap[beamData[i].weapType].count;
                                energyDmg *= shipData[beamData[i].owner].weap[beamData[i].weapType].count;
                                impact *= shipData[beamData[i].owner].weap[beamData[i].weapType].count;
                            }
#endif
                            if (doubleTime) {
                                massDmg *= 2;
                                energyDmg *= 2;
                            }
                            if (shipData[j].persType != kPersCaptainHector) {
                                if (impact < 0 && beamData[i].owner != -1) {
                                    if (shipClass[shipData[j].type].mass > 0
                                        && (shipClass[shipData[j].type].flags
                                            & kShipPlanetType) == 0) {
                                        if (shipClass[shipData[beamData[i].owner].type].mass
                                                >= shipClass[shipData[j].type].mass * 0.75) {
                                            shipData[j].tractorShip = beamData[i].owner;
                                            shipData[j].tractorTick = ReadTick();
                                        } else {
                                            if (shipData[beamData[i].owner].tractorShip == -1)
                                                shipData[beamData[i].owner].tractorShip = beamData[i].owner;
                                            shipData[beamData[i].owner].tractorTick = ReadTick();
#if NOVA_VER <= 10001
                                            if ((FloatAbs(shipData[beamData[i].owner].pos.x
                                                         - shipData[j].pos.x) >= 50.0f
                                                 || FloatAbs(shipData[beamData[i].owner].pos.y
                                                         - shipData[j].pos.y) >= 50.0f)
#else
                                            if ((FloatAbs(muzzle.x - shipData[j].pos.x) >= 50.0f
                                                 || FloatAbs(muzzle.y - shipData[j].pos.y) >= 50.0f)
#endif
                                                && shipClass[shipData[beamData[i].owner]
                                                       .type].mass > 0
                                                && (shipClass[shipData[beamData[i].owner]
                                                        .type].flags & kShipPlanetType) == 0) {
#if NOVA_VER <= 10001
                                                pullAngle = CalcInterceptAngle(
                                                    &shipData[j].pos,
                                                    &shipData[beamData[i].owner].pos);
#else
                                                pullAngle = CalcInterceptAngle(&shipData[j].pos, &muzzle);
#endif
                                                AdjustedAccel(pullAngle, (float)impact / (float)shipClass[
                                                        shipData[beamData[i].owner].type].mass,
                                                    &shipData[beamData[i].owner].vel,
                                                    shipClass[shipData[beamData[i].owner]
                                                        .type].maxSpeed);
                                                SpeedLimit(
                                                    &shipData[beamData[i].owner].vel,
                                                    ShipMaxSpeed(&shipData[beamData[i].owner]));
                                            }
                                            impact = 0;
                                        }
                                    } else
                                        impact = 0;
                                }
                                if (beamData[i].target != -1) {
                                    if (j == beamData[i].target)
                                        DamageShip(&shipData[j],
#if NOVA_VER <= 10001
                                            &shipData[beamData[i].owner].pos,
#else
                                            &muzzle,
#endif
                                            impact,
                                            massDmg, energyDmg, beamData[i].owner, 1, 1,
                                            beamData[i].disableOnly, 0,
                                            weaponStats[beamData[i].weapType].flags
                                                & kWeapPassesShields, 1);
                                    else
                                        DamageShip(&shipData[j],
#if NOVA_VER <= 10001
                                            &shipData[beamData[i].owner].pos,
#else
                                            &muzzle,
#endif
                                            impact,
                                            massDmg, energyDmg, beamData[i].owner, 1, 0,
                                            beamData[i].disableOnly, 0,
                                            weaponStats[beamData[i].weapType].flags
                                                & kWeapPassesShields, 1);
                                } else {
                                    if (j == shipData[beamData[i].owner].targetShip)
                                        DamageShip(&shipData[j],
#if NOVA_VER <= 10001
                                            &shipData[beamData[i].owner].pos,
#else
                                            &muzzle,
#endif
                                            impact,
                                            massDmg, energyDmg, beamData[i].owner, 1, 1,
                                            beamData[i].disableOnly, 0,
                                            weaponStats[beamData[i].weapType].flags
                                                & kWeapPassesShields, 1);
                                    else
                                        DamageShip(&shipData[j],
#if NOVA_VER <= 10001
                                            &shipData[beamData[i].owner].pos,
#else
                                            &muzzle,
#endif
                                            impact,
                                            massDmg, energyDmg, beamData[i].owner, 1, 0,
                                            beamData[i].disableOnly, 0,
                                            weaponStats[beamData[i].weapType].flags
                                                & kWeapPassesShields, 1);
                                }
                            }
                            if (j == 0)
                                statusRedraw[kRedrawShield] = 1;
                        } else {
                            bestRoid = -1;
                            if ((weaponStats[beamData[i].weapType].seeker
                                 & kWeapSeekPassesAsteroids) == 0) {
                                for (j = 0; j < kMaxAsteroids; j++) {
                                    if (asteroidData[j].active) {
                                        size = GetSpriteYSize(masterAsteroidSprite[asteroidData[j].type]);
                                        range = weaponStats[beamData[i].weapType].beamLength + size / 2;
                                        if (XYFloatSquaredDist(
                                                &asteroidData[j].pos,
                                                &muzzle) <= range * range) {
                                            unused = 0;
#if NOVA_VER <= 10001
                                            off.x = shipData[beamData[i].owner].pos.x;
                                            off.y = shipData[beamData[i].owner].pos.y;
                                            diff = CalcInterceptAngle(&shipData[beamData[i].owner].pos,
                                                &asteroidData[j].pos);
#else
                                            off.x = muzzle.x;
                                            off.y = muzzle.y;
                                            diff = CalcInterceptAngle(&muzzle, &asteroidData[j].pos);
#endif
                                            hitAngle = size * 10 / 32;
                                            if (abs(diff - angle) <= hitAngle) {
                                                /* BUG: measures to ship slot j, not to asteroid j,
                                                   so a beam can hit a farther asteroid */
                                                dist = XYFloatSquaredDist(
#if NOVA_VER <= 10001
                                                    &shipData[j].pos,
                                                    &shipData[beamData[i].owner].pos);
#else
                                                    &shipData[j].pos,
                                                    &muzzle);
#endif
                                                if (dist < bestDist || bestRoid == -1) {
                                                    bestDist = dist;
                                                    bestRoid = j;
                                                }
                                            }
                                        }
                                    }
                                }
                            }

                            if (bestRoid != -1) {
                                off = muzzle;
                                len = sqrt(XYFloatSquaredDist(&muzzle, &asteroidData[bestRoid].pos))
                                      - GetSpriteYSize(masterAsteroidSprite[asteroidData[bestRoid].type])
                                        * 0.2;
                                Accel(angle, len, &off);
                                CreateExplosion(off,
                                    weaponStats[beamData[i].weapType].explodType,
                                    weaponStats[beamData[i].weapType].blastRadius, 1);
                                if (weaponStats[beamData[i].weapType].hitParticles > 0)
                                    SpawnParticles(off.x, off.y,
                                        weaponStats[beamData[i].weapType].hitPartVel, kBeamParticleSpread,
                                        weaponStats[beamData[i].weapType].hitPartLife,
                                        weaponStats[beamData[i].weapType].hitPartLife * kParticleLifeScale,
                                        weaponStats[beamData[i].weapType].hitPartColor, kHiliteFull,
                                        weaponStats[beamData[i].weapType].hitParticles, 0);

                                massDmg = weaponStats[beamData[i].weapType].damage[kMassDamage];
                                impact = weaponStats[beamData[i].weapType].impact;
#if NOVA_VER > 10000 && NOVA_VER <= 10009
                                if (weaponStats[beamData[i].weapType].lifetime
                                        >= weaponStats[beamData[i].weapType].reload
                                    && beamData[i].owner >= 0 && beamData[i].owner < kMaxShips
                                    && shipData[beamData[i].owner].weap[beamData[i].weapType].count > 1) {
                                    massDmg *= shipData[beamData[i].owner].weap[beamData[i].weapType].count;
                                    impact *= shipData[beamData[i].owner].weap[beamData[i].weapType].count;
                                }
#endif
                                if (doubleTime)
                                    massDmg *= 2;
                                if (weaponStats[beamData[i].weapType].flags2 & kWeapBigRockDamage)
                                    massDmg *= kRockDamageScale;
                                asteroidData[bestRoid].strength -= massDmg;
                                if (asteroidData[bestRoid].strength < 0)
                                    DestroyAsteroid(&asteroidData[bestRoid]);
                                else if (impact != 0
                                         && asteroidType[asteroidData[bestRoid].type].mass > 0) {
                                    if (impact < 0 && beamData[i].owner != -1
                                        && shipClass[shipData[beamData[i].owner].type]
                                               .mass
                                           < asteroidType[asteroidData[bestRoid].type].mass * 0.5
                                        && shipClass[shipData[beamData[i].owner].type]
                                               .mass > 0
                                        && (shipClass[shipData[beamData[i].owner].type]
                                                .flags & kShipPlanetType) == 0) {
#if NOVA_VER <= 10001
                                        if ((FloatAbs(shipData[beamData[i].owner].pos.x
                                                     - asteroidData[bestRoid].pos.x) >= 50.0f
                                             || FloatAbs(shipData[beamData[i].owner].pos.y
                                                     - asteroidData[bestRoid].pos.y) >= 50.0f)
#else
                                        if ((FloatAbs(muzzle.x - asteroidData[bestRoid].pos.x) >= 50.0f
                                             || FloatAbs(muzzle.y - asteroidData[bestRoid].pos.y) >= 50.0f)
#endif
                                            && shipClass[shipData[beamData[i].owner]
                                                   .type].mass > 0
                                            && (shipClass[shipData[beamData[i].owner]
                                                    .type].flags & kShipPlanetType) == 0) {
#if NOVA_VER <= 10001
                                            pullAngle = CalcInterceptAngle(
                                                &asteroidData[bestRoid].pos,
                                                &shipData[beamData[i].owner].pos);
#else
                                            pullAngle = CalcInterceptAngle(
                                                &asteroidData[bestRoid].pos, &muzzle);
#endif
                                            AdjustedAccel(pullAngle, (float)impact / (float)shipClass[
                                                    shipData[beamData[i].owner].type].mass,
                                                &shipData[beamData[i].owner].vel,
                                                shipClass[shipData[beamData[i].owner]
                                                    .type].maxSpeed);
                                            SpeedLimit(
                                                &shipData[beamData[i].owner].vel,
                                                ShipMaxSpeed(&shipData[beamData[i].owner]));
                                        }
                                        if (shipData[beamData[i].owner].tractorShip == -1)
                                            shipData[beamData[i].owner].tractorShip = beamData[i].owner;
                                        shipData[beamData[i].owner].tractorTick = ReadTick();
                                        impact = 0;
                                    } else {
                                        AdjustedAccel(angle, (float)impact / (float)asteroidType[
                                                asteroidData[bestRoid].type].mass,
                                            &asteroidData[bestRoid].vel, kRockSpeedLimit);
                                        SpeedLimit(&asteroidData[bestRoid].vel, kRockSpeedLimit);
                                    }
                                }
                            } else {
                                len = weaponStats[beamData[i].weapType].beamLength;
                            }
                        }

                        off = drawPt;
                        Accel(angle, len, &off);
                        beamData[i].tail.h = off.x;
                        beamData[i].tail.v = off.y;
                    }
                }
            }
        } else if (beamData[i].state == -1) {
            if (advance)
                beamData[i].state--;
        } else {
            beamData[i].owner = -1;
        }
    }
}

/* plays pendingVoiceMsg when the voice before it has ended */
// FUNCTION: EVNOVA 0x004311f0
// MAC: _HandleVoiceSound i386 0x00031e20 ppc 0x0003728c
void HandleVoiceSound(void)
{
    short id;
    short voice;

    if (voiceSnd != NULL) {
        if (ST_IsSoundPlaying(voiceSnd) == 0) {
#if TARGET_OS_MAC && NOVA_VER <= 10009
            DisposePtr((Ptr)voiceSnd);
#else
            ST_DisposeSound(voiceSnd);
#endif
            voiceSnd = NULL;
        }
    }
    if (pendingVoiceMsg != -1) {
        if (voiceSnd != NULL) {
            if (ST_IsSoundPlaying(voiceSnd) != 0) {
                ST_HaltSound(voiceSnd);
            } else {
#if TARGET_OS_MAC && NOVA_VER <= 10009
                DisposePtr((Ptr)voiceSnd);
#else
                ST_DisposeSound(voiceSnd);
#endif
                voiceSnd = NULL;
            }
        } else {
            if (pendingVoiceMsg >= 0 && pendingVoiceMsg < kVoiceMessages) {
                if (pendingVoiceGovt >= 0 && pendingVoiceGovt < kMaxGovts)
                    voice = govtData[pendingVoiceGovt].voiceType;
                else
                    voice = 0;
                if (voice != -1) {
                    if (voiceResourceCount[voice][pendingVoiceMsg] > 0) {
                        id = kFirstVoiceID + voice * kVoiceSetStride
                             + pendingVoiceMsg * kVoiceMsgStride;
                        if (pendingVoiceParity >= 0 && pendingVoiceParity <= 1
                                && voiceResourceCount[voice][pendingVoiceMsg] % 2 == 0) {
                            if (voiceResourceCount[voice][pendingVoiceMsg] == 2)
                                id += pendingVoiceParity;
                            else
                                id += Rand(voiceResourceCount[voice][pendingVoiceMsg] >> 1) * 2 + pendingVoiceParity;
                        } else {
                            id += Rand(voiceResourceCount[voice][pendingVoiceMsg]);
                        }
                        voiceSnd = ST_LoadSndResource(id);
                        PlaySound(voiceSnd, 15, gSoundVolume, gSoundVolume);
                    }
                }
            }
            pendingVoiceMsg = -1;
        }
    }
}

// FUNCTION: EVNOVA 0x004313c0
// MAC: _KillVoiceSound i386 0x00031f95 ppc 0x0003743c
void KillVoiceSound(void)
{
    if (voiceSnd != NULL) {
        ST_HaltSound(voiceSnd);
#if NOVA_VER <= 10002
        ST_IsSoundPlaying(voiceSnd); /* the result is dropped */
        ST_DisposeSound(voiceSnd);
        voiceSnd = NULL;
#else
        if (ST_IsSoundPlaying(voiceSnd) == 0) {
            ST_DisposeSound(voiceSnd);
            voiceSnd = NULL;
        }
#endif
    }
    pendingVoiceMsg = -1;
    pendingVoiceGovt = -1;
    pendingVoiceParity = -1;
}

/* at the end of the sound of winding up: the sound of the jump */
// FUNCTION: EVNOVA 0x00431420
// MAC: _WarpUpCallback i386 0x00031ff3 ppc 0x000374c4
void WarpUpCallback(int32_t which, int32_t a, Ptr b)
{
    if (which != 1)
        return;
    if (warpSoundDone == 0) {
        warpSoundDone = 1;
#if NOVA_VER > 10004
        if (ST_IsSoundPlaying(warpOutSnd) != 0)
            ST_HaltSound(warpOutSnd);
#endif
        PlaySound(warpOutSnd, 50, gSoundVolume, gSoundVolume);
    }
}

#define kPriceFluxMin 85
#define kPriceFluxMax 115

/* the values drift from day to day; only the pilot file keeps them */
// FUNCTION: EVNOVA 0x00431480
// MAC: _HandleGlobalPriceFlux i386 0x00032054 ppc 0x00037554
void HandleGlobalPriceFlux(void)
{
    short i;
    short step;

    for (i = 0; i <= 1; i++) {
        step = Rand(3);
        if (step == 0)
            globalPriceFlux[i]--;
        if (step == 1)
            globalPriceFlux[i]++;
        if (globalPriceFlux[i] > kPriceFluxMax)
            globalPriceFlux[i] = kPriceFluxMax;
        if (globalPriceFlux[i] < kPriceFluxMin)
            globalPriceFlux[i] = kPriceFluxMin;
    }
}

/* new at each arrival, and unused */
// FUNCTION: EVNOVA 0x00431500
// MAC: _HandleLocalPriceFlux i386 0x000320a6 ppc 0x000375f4
void HandleLocalPriceFlux(void)
{
    short i;

    for (i = 0; i <= 1; i++)
        localPriceFlux[i] = Rand(21) + 90;
}

/* turns a homing shot toward its target, unless it is jammed or out-turned */
// FUNCTION: EVNOVA 0x00431530
// MAC: _HandleShotGuidance i386 0x000320dc ppc 0x00037640
void HandleShotGuidance(ShotObj *shot)
{
    short i;
    short g;
    FloatPoint prev;
    float turn;
    short dir;
    short diff;
    short lock;
    short delta;
    FloatPoint v;

    if (weaponStats[shot->weapType].guidance == kGuidancePointDef)
        return;

    if (shot->guidanceState == kShotStateNormal) {
#if NOVA_VER <= 10001
        if (shot->target == -1 ||
            (shot->target != -1 && shipData[shot->target].active != 0 &&
             shipData[shot->target].curSystem == shot->curSystem)) {
            if (weaponStats[shot->weapType].guidance == kGuidanceHoming) {
#else
        if (weaponStats[shot->weapType].guidance == kGuidanceHoming) {
            if (shot->target == -1 ||
                (shot->target != -1 && shipData[shot->target].active != 0 &&
                 shipData[shot->target].curSystem == shot->curSystem)) {
#endif
                if (shot->target != -1)
                    dir = CalcInterceptAngle(&shot->pos, &shipData[shot->target].pos);
                else
                    dir = shot->angle;
                turn = weaponStats[shot->weapType].guidedTurn;
                if (kAIShotLifeScale * weaponStats[shot->weapType].lifetime - shot->life
                        > 15.0 * gSpeedMult) {
                    if (shot->target != -1) {
                        for (g = 0; g <= kJamTypes - 1; g++) {
                            if (shot->jamRoll[g] > 0) {
                                if (ShipECM(&shipData[shot->target], g) > 100 - shot->jamRoll[g]) {
                                    if (turn > 0.0f) {
                                        if ((weaponStats[shot->weapType].seeker &
                                             kWeapSeekTurnsAwayJammed) != 0)
                                            turn *= -1.0f;
                                        else
                                            turn = 0.0f;
                                    }
                                    if ((weaponStats[shot->weapType].seeker &
                                         kWeapSeekAttacksParent) != 0 && Rand(500) == 0 &&
#if NOVA_VER <= 10002
                                        shot->owner != -1) {
#else
                                        (shot->owner >= 0 && shot->owner < kMaxShips)) {
#endif
                                        shot->target = shot->owner;
                                        shot->owner = -1;
                                    }
                                    break;
                                }
                            }
                        }
                    }
                    if (shot->guidanceState == kShotStateNormal) {
                        if (shot->target != -1 &&
#if NOVA_VER > 10002
                            shot->owner >= 0 && shot->owner < kMaxShips &&
#endif
                            ShipVisibleToShip(&shipData[shot->target], &shipData[shot->owner]) == 0) {
                            turn = 0.0f;
                            if ((weaponStats[shot->weapType].seeker &
                                 kWeapSeekAttacksParent) != 0 && Rand(1000) == 0 &&
                                shot->owner != -1) {
                                shot->target = shot->owner;
                                shot->owner = -1;
                            }
                        }
                        if ((weaponStats[shot->weapType].seeker & kWeapSeekLosesLock) != 0 &&
                            shot->target != -1 &&
                            abs((short)(shipData[shot->target].pos.x - shot->pos.x)) < 250 &&
                            abs((short)(shipData[shot->target].pos.y - shot->pos.y)) < 250) {
                            /* BUG: the difference does not wrap at 360: a target across north reads as far off */
#if TARGET_OS_MAC || NOVA_VER <= 10006
                            lock = abs(CalcInterceptAngle(&shot->pos, &shipData[shot->target].pos) -
                                shot->angle) % kFullCircle;
#else
                            lock = (short)abs(CalcInterceptAngle(&shot->pos, &shipData[shot->target].pos) -
                                shot->angle) % kFullCircle;
#endif
                            if (lock > 45)
                                shot->target = -1;
                        }
                    }
                    diff = abs(AngularDifference(dir, shot->angle));
                    if (diff > abs((short)turn)) {
                        delta = dir - (int)shot->angle;
                        if (delta >= kFullCircle)
                            delta -= kFullCircle;
                        if (delta < 0)
                            delta += kFullCircle;
                        if (delta > kHalfCircle)
                            shot->angle -= turn * gSpeedMult;
                        else
                            shot->angle += turn * gSpeedMult;
                    }
                }
                if (shot->angle >= kFullCircleF)
                    shot->angle -= kFullCircleF;
                if (shot->angle < 0.0f)
                    shot->angle += kFullCircleF;
                shot->vel.x = shot->vel.y = 0.0f;
                Accel(shot->angle, weaponStats[shot->weapType].speed100, &shot->vel);
                SpeedLimit(&shot->vel, weaponStats[shot->weapType].speed100);
            }
        }
#if NOVA_VER <= 10001
        else
            shot->target = -1;
#endif
        if (weaponStats[shot->weapType].guidance == kGuidanceHoming &&
            (weaponStats[shot->weapType].seeker & kWeapSeekDecoyedByAsteroids) != 0 && Rand(10) == 0) {
            for (i = 0; i < kMaxAsteroids; i++) {
                if (asteroidData[i].active != 0) {
                    if (abs((short)(asteroidData[i].pos.x - shot->pos.x)) < 200 &&
                        abs((short)(asteroidData[i].pos.y - shot->pos.y)) < 200) {
                        /* BUG: the difference does not wrap at 360: a target across north reads as far off */
#if TARGET_OS_MAC || NOVA_VER <= 10006
                        lock = abs(CalcInterceptAngle(&shot->pos, &asteroidData[i].pos) -
                            shot->angle) % kFullCircle;
#else
                        lock = (short)abs(CalcInterceptAngle(&shot->pos, &asteroidData[i].pos) -
                            shot->angle) % kFullCircle;
#endif
                        if (lock <= 15) {
                            shot->guidanceState = kShotStateRock;
                            shot->target = i;
                            break;
                        }
                    }
                }
            }
        }
    } else if (shot->guidanceState == kShotStateWobble) {
        if (kAIShotLifeScale * weaponStats[shot->weapType].lifetime - shot->life > 15.0) {
            /* BUG: gSpeedMult is missing: the turn depends on the frame rate */
            turn = weaponStats[shot->weapType].guidedTurn; /* unused below */
            if (frameCounter % 300 < 150)
                shot->angle -= weaponStats[shot->weapType].guidedTurn;
            else
                shot->angle += weaponStats[shot->weapType].guidedTurn;
        }
        if (shot->angle >= kFullCircleF)
            shot->angle -= kFullCircleF;
        if (shot->angle < 0.0f)
            shot->angle += kFullCircleF;
        shot->vel.x = shot->vel.y = 0.0f;
        Accel(shot->angle, weaponStats[shot->weapType].speed100, &shot->vel);
        SpeedLimit(&shot->vel, weaponStats[shot->weapType].speed100);
        if ((weaponStats[shot->weapType].seeker & kWeapSeekAttacksParent) != 0 &&
#if NOVA_VER <= 10002
            Rand(1000) == 0 && shot->owner != -1) {
#else
            Rand(1000) == 0 && (shot->owner >= 0 && shot->owner < kMaxShips)) {
#endif
            shot->guidanceState = kShotStateNormal;
            shot->target = shot->owner;
            shot->owner = -1;
        }
#if NOVA_VER > 10001
    } else if (shot->guidanceState == kShotStateHeld) {
        dir = shot->angle;
#endif
    } else {
        if (shot->guidanceState == kShotStateRock) {
            if (shot->target != -1) {
                if (asteroidData[shot->target].active != 0)
                    dir = CalcInterceptAngle(&shot->pos, &asteroidData[shot->target].pos);
                else
                    shot->target = -1; /* BUG: dir is unset: the shot turns to a leftover direction */
            } else {
                dir = shot->angle;
            }
        }
        if (kAIShotLifeScale * weaponStats[shot->weapType].lifetime - shot->life > 15.0) {
            diff = abs(AngularDifference(dir, shot->angle));
            turn = weaponStats[shot->weapType].guidedTurn; /* BUG: gSpeedMult is missing, as above */
            if (diff > weaponStats[shot->weapType].guidedTurn) {
                delta = dir - shot->angle;
                if (delta >= kFullCircle)
                    delta -= kFullCircle;
                if (delta < 0)
                    delta += kFullCircle;
                if (delta > kHalfCircle)
                    shot->angle -= turn;
                else
                    shot->angle += turn;
            }
        }
        if (shot->angle >= kFullCircleF)
            shot->angle -= kFullCircleF;
        if (shot->angle < 0.0f)
            shot->angle += kFullCircleF;
        shot->vel.x = shot->vel.y = 0.0f;
        Accel(shot->angle, weaponStats[shot->weapType].speed100, &shot->vel);
        SpeedLimit(&shot->vel, weaponStats[shot->weapType].speed100);
    }

    if (weaponStats[shot->weapType].guidance == kGuidanceRocket) {
        prev.x = shot->vel.x;
        prev.y = shot->vel.y;
        v.x = v.y = 0.0f;
        Accel(shot->angle, weaponStats[shot->weapType].speed100, &v);
        shot->vel.x = (prev.x * 95.0f + v.x * 5.0f) * 0.01;
        shot->vel.y = (prev.y * 95.0f + v.y * 5.0f) * 0.01;
    }
    if (weaponStats[shot->weapType].guidance == kGuidanceFreefall) {
        prev.x = prev.y = 0.0f;
        v.x = shot->vel.x * 1000.0;
        v.y = shot->vel.y * 1000.0;
        dir = CalcInterceptAngle(&prev, &v);
        diff = abs(AngularDifference(dir, shot->angle));
        if (diff > 0) {
            delta = dir - shot->angle;
            if (delta >= kFullCircle)
                delta -= kFullCircle;
            if (delta < 0)
                delta += kFullCircle;
            if (delta > kHalfCircle)
                shot->angle -= 1.0f;
            else
                shot->angle += 1.0f;
        }
    }
}

/* after a jump or a change of mission bits: which systems and stellars exist, which are known, their sprites */
// FUNCTION: EVNOVA 0x00432470
// MAC: _HandleStellarSystemVisibility i386 0x00032aa5 ppc 0x000382cc
void HandleStellarSystemVisibility(void)
{
    short i;
    short j;
    short other;
    short sprID;
    Boolean fresh;
    Boolean used[kMasterStellarSprites];
    short err;

    for (j = 0; j < kMaxHyperRoute; j++) {
        i = hyperRoute[j];
        if (i != -1 && !systemData[i].loaded) {
            hyperRoute[j] = FindActiveCoLocatedSystem(i);
            if (hyperRoute[j] == -1) {
                for (other = j; other < kMaxHyperRoute; other++)
                    hyperRoute[other] = -1;
                break;
            }
        }
    }

    for (i = 0; i < kMaxSystems; i++) {
        if (systemData[i].prepared) {
            other = FindFirstCoLocatedSystem(i);
            if (other != i && other >= 0 && other < kMaxSystems) {
                if (systemData[i].exploreLevel < systemData[other].exploreLevel)
                    systemData[i].exploreLevel = systemData[other].exploreLevel;
            }
        }
        systemData[i].known = 0;
    }

    for (i = 0; i < kMaxSystems; i++) {
        if (systemData[i].loaded && systemData[i].prepared && systemData[i].exploreLevel > kSystemUnexplored) {
            systemData[i].known = 1;
            for (j = 0; j < kMaxSystemLinks; j++) {
                if (systemData[i].links[j] != -1) {
                    other = FindActiveCoLocatedSystem(systemData[i].links[j]);
                    if (other != -1)
                        systemData[other].known = 1;
                }
            }
        }
    }

    for (i = 0; i < kMasterStellarSprites; i++)
        used[i] = 0;

    for (i = 0; i < kMaxStellars; i++) {
        stellarData[i].loaded = 0;
        if (stellarData[i].prepared) {
            if (stellarData[i].system < 0 || stellarData[i].system >= kMaxSystems) {
                for (j = 0; j < kNavSlots; j++) {
                    if (systemData[shipData[0].curSystem].navDefault[j] == i) {
                        stellarData[i].system = shipData[0].curSystem;
                        break;
                    }
                }
            }
            if (stellarData[i].system >= 0 && stellarData[i].system < kMaxSystems) {
                if (systemData[stellarData[i].system].loaded) {
                    stellarData[i].loaded = 1;
                    if (stellarData[i].flags2 & kSpobAlwaysDominated)
                        stellarData[i].dominated = 1;
                }
            }
        }
        if (stellarData[i].loaded) {
            if (stellarData[i].system == shipData[0].curSystem && stellarData[i].system != -1) {
                if (StellarIsDestroyed(&stellarData[i]))
                    sprID = stellarData[i].deadType;
                else
                    sprID = stellarData[i].type;
                if (masterStellarSprite[sprID] != NULL)
                    used[sprID] = 1;
            }
        }
        stellarData[i].defenseActive = 0;
    }

    for (i = 0; i < kMasterStellarSprites; i++) {
        if (masterStellarSprite[i] != NULL && used[i] == 0) {
            SWUnlockSprite(masterStellarSprite[i]);
            if (masterStellarSprite[i]->frameArray != NULL) {
                if (masterStellarSprite[i]->rleDataH != NULL) {
#if TARGET_OS_MAC || NOVA_VER <= 10006
                    UnlockAHandle((Handle)masterStellarSprite[i]->rleDataH);
#endif
                    DeallocAHandle(masterStellarSprite[i]->rleDataH);
                    masterStellarSprite[i]->rleDataH = NULL;
                }
                for (j = 0; j < masterStellarSprite[i]->numFrames; j++) {
                    DeallocAPointer(masterStellarSprite[i]->frameArray[j]);
                    masterStellarSprite[i]->frameArray[j] = NULL;
                }
                masterStellarSprite[i]->numFrames = 0;
                DeallocAPointer(masterStellarSprite[i]->frameArray);
                masterStellarSprite[i]->frameArray = NULL;
            }
            SWDisposeSprite(&masterStellarSprite[i]);
            masterStellarSprite[i] = NULL;
        }
    }

    for (i = 0; i < kStellarSprites; i++) {
        if (stellarSprite[i] != NULL) {
            if (stellarSprite[i]->isEmptySprite) {
                stellarSprite[i]->frameArray = NULL;
                stellarSprite[i]->curFrameP = NULL;
                stellarSprite[i]->rleDataH = NULL;
            }
            stellarSprite[i]->userData = -1;
            SWSetSpriteVisible(stellarSprite[i], 0);
        }
    }

    j = 0;
    for (i = 0; i < kMaxStellars; i++) {
        if (stellarData[i].loaded &&
            stellarData[i].system == shipData[0].curSystem &&
            stellarData[i].system != -1) {
            if (StellarIsDestroyed(&stellarData[i]))
                sprID = stellarData[i].deadType;
            else
                sprID = stellarData[i].type;
            if (masterStellarSprite[sprID] == NULL)
                LoadMasterStellarSprite(sprID);
            fresh = 0;
            if (stellarSprite[j] == NULL) {
                fresh = 1;
                err = SWCreateEmptySprite(&stellarSprite[j], NULL);
                if (err != noErr)
                    ReportSpriteLoadError(1, 0, err);
            }
            stellarData[i].sprite = stellarSprite[j];
            stellarSprite[j]->userData = i;
            if (masterStellarSprite[sprID] != NULL)
                SWCloneFramesFromMaster(stellarSprite[j], masterStellarSprite[sprID]);
            SWLockSprite(stellarSprite[j]);
            if (fresh)
                SWAddSprite(stellarLayer, stellarSprite[j]);
            SWSetSpriteDrawProc(stellarSprite[j], BlitPixieRLETranslucentDrawProc);
            SWSetSpriteVisible(stellarSprite[j], 1);
            SWSetCurrentFrameIndex(stellarSprite[j], stellarData[i].curFrame);
            SWSetSpriteLocation(stellarSprite[j],
                (stellarData[i].pos.h - shipData[0].pos.x + screenCenter.h
                       - GetSpriteXSize(stellarSprite[j]) / 2),
                (stellarData[i].pos.v - shipData[0].pos.y + screenCenter.v
                       - GetSpriteYSize(stellarSprite[j]) / 2));
            stellarData[i].numFrames = stellarSprite[j]->numFrames;
            if (fresh) {
                stellarData[i].frameTimer = 0;
                stellarData[i].curFrame = 0;
                stellarData[i].nextFrame = 1;
            }
            j++;
            if (j >= kStellarSprites)
                break;
        }
    }

    for (i = 0; i < kStellarSprites; i++) {
        if (stellarSprite[i] == NULL)
            continue;
        if (stellarSprite[i]->frameArray == NULL || stellarSprite[i]->rleDataH == NULL) {
            if (stellarSprite[i]->userData >= 0 && stellarSprite[i]->userData < kMaxStellars) {
                crashlog_print("warning: stellar sprite ");
                crashlog_print_num(i);
                crashlog_print(" (spob ID ");
                crashlog_print_num(stellarSprite[i]->userData + kFirstResourceID);
                crashlog_print(") had no data\n");
            }
            if (masterStellarSprite[0] == NULL)
                LoadMasterStellarSprite(0);
            SWCloneFramesFromMaster(stellarSprite[i], masterStellarSprite[0]);
            SWSetCurrentFrameIndex(stellarSprite[i], 0);
        }
        if (stellarSprite[i]->curFrameP == NULL) {
            crashlog("warning: stellar sprite had invalid frame pointer");
            SWSetCurrentFrameIndex(stellarSprite[i], 0);
        } else if (stellarSprite[i]->curFrameP->isFrameLocked == 0) {
            crashlog("warning: stellar sprite frame was not locked");
        }
        SWLockSprite(stellarSprite[i]);
    }
}

#define kFramesPerMs 0.03 /* 30 a second */

/* sets gSpeedMult by the time the last frame took, and aiComplexity by gSpeedMult */
// FUNCTION: EVNOVA 0x00432ea0
// MAC: _HandleTimeAdjustment i386 0x00033332 ppc 0x00038be0
void HandleTimeAdjustment(void)
{
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    uint32_t now;
#else
    UnsignedWide now;
#endif
    uint32_t ms;
    float rate;

#if NOVA_VER > 10010 /* 1.1.1 drops the 21 ms frame wait */
    Microseconds(&now);
    if (now.hi > lastFrameMicroseconds.hi)
        ms = (0xffffffff - (lastFrameMicroseconds.lo - now.lo)) / 1000;
    else
        ms = (now.lo - lastFrameMicroseconds.lo) / 1000;
    if (ms < 10 && (shipData[0].jumpTimer <= 0.0f || shipData[0].active == 0)) {
        IterateInGameEventLoop(1);
        lastEventLoopTime = ReadTick();
    }
#else
    do {
#if !TARGET_OS_MAC && NOVA_VER <= 10006
        now = ReadTickMicroseconds();
        ms = (now - lastFrameMicroseconds) / 1000;
#else
        Microseconds(&now);
        if (now.hi > lastFrameMicroseconds.hi)
            ms = (0xffffffff - (lastFrameMicroseconds.lo - now.lo)) / 1000;
        else
            ms = (now.lo - lastFrameMicroseconds.lo) / 1000;
#endif
        if (ms < 10 && (shipData[0].jumpTimer <= 0.0f || shipData[0].active == 0)) {
#if !TARGET_API_MAC_CARBON && (TARGET_OS_MAC || NOVA_VER > 10006)
            if (settings.yieldEvents != 0)
#endif
            {
                IterateInGameEventLoop(1);
                lastEventLoopTime = ReadTick();
            }
        }
    } while (ms <= 20);
#endif

    if (lastFrameTime == 0)
        rate = 1.0;
    else
        rate = ms * kFramesPerMs;
    if (rate >= 0.01 && rate < 10.0)
        gSpeedMult = (rate + gSpeedMult * 3.0) * 0.25;
    lastFrameTime += ms;
    lastFrameMicroseconds = now;
    if (gSpeedMult > 2.0)
        aiComplexity = 16; /* BUG: always overwritten by the chain below */
    if (gSpeedMult > 1.7)
        aiComplexity = 8;
    else if (gSpeedMult > 1.3)
        aiComplexity = 4;
    else if (gSpeedMult > 1.0)
        aiComplexity = 2;
    else
        aiComplexity = 1;
}

/* d: pixels a frame of a ship that starts its jump, as in HandlePlayer */
#define JumpDrift(d, ship, fast, push) \
    { \
        d = (ReadTick() - (ship)->jumpTick) \
            * (doubleTime ? fast : 1.0) \
            * shipClass[(ship)->type].mobilityFactor \
            / (WarpSoundDuration() * 0.01); \
        if (shipClass[(ship)->type].mobilityFactor != 0) \
            d -= push / shipClass[(ship)->type].mobilityFactor * 1.0; \
    }

#define LogShipWarning(ship, text) \
    (crashlog_print("warning: ship index "), \
     crashlog_print_num((ship)->index), \
     crashlog_print(" (type "), \
     crashlog_print_num((ship)->type + kFirstResourceID), \
     crashlog_print(") " text))

// FUNCTION: EVNOVA 0x00433050
// MAC: _HandleShip i386 0x00033581 ppc 0x00038f0c
void HandleShip(ShipObj *ship)
{
    float d;
    unsigned char msg[256];
    short dir;
    short i;
    Boolean ok;
    Boolean hailNow;
    Boolean disabled;
    Boolean cloaked;
    short ion;
    float delta;
    float maxSpeed;
    float v;
    FloatPoint tractorVel;
    short n;
    Boolean spawn;
    short fired;

    dir = 0;
    if (ship->type < 0 || ship->type >= kMaxShipTypes) {
        ship->active = 0;
        return;
    }
    if (shipClass[ship->type].techLevel == kResAbsent) {
        ship->active = 0;
        return;
    }
    if (ship->type < 0 || ship->type >= kMaxShipTypes) { /* unreachable: such a ship has left above */
        ship->type = 0;
        crashlog_print("warning: ship index ");
        crashlog_print_num(ship->index);
        crashlog_print(" had bad type, setting to 0\n");
    }
    if (ship->govt < -1 || ship->govt >= kMaxGovts) {
        ship->govt = -1;
        LogShipWarning(ship, "had bad govt, setting to -1\n");
    }
    if (ship->dude < -1 || ship->dude >= kMaxDudes) {
        ship->dude = -1;
        LogShipWarning(ship, "had bad dude class, setting to -1\n");
    }
    if (ship->persType < -1 || ship->persType >= kMaxPersons) {
        ship->persType = -1;
        LogShipWarning(ship, "had bad person class, setting to -1\n");
    }
    if (ship->parentShip < -1 || ship->parentShip >= kMaxShips) {
        ship->parentShip = -1;
        LogShipWarning(ship, "had bad parent, setting to -1\n");
    }
    /* BUG: range-checks defenseStellar but resets parentShip */
    if (ship->defenseStellar < -1 || ship->defenseStellar >= kMaxStellars) {
        ship->parentShip = -1;
        LogShipWarning(ship, "had bad defensive index, setting to -1\n");
    }
#if NOVA_VER > 10000
    if (ship->specialMission < -1 || ship->specialMission >= kMaxActiveMissions) {
        ship->specialMission = -1;
        LogShipWarning(ship, "was linked to invalid mission index, setting to -1\n");
    }
#endif
    if (ship->targetShip < -1 || ship->targetShip >= kMaxShips)
        ship->targetShip = -1;

    ion = ShipIonizationFactor(ship);
    disabled = IsDisabled(ship);
    cloaked = ShipIsCloaked(ship);

    if (ship->targetShip != -1 && !shipData[ship->targetShip].active)
        ship->targetShip = -1;

    for (i = 0; i < kMaxWeapTypes; i++) {
        if (ship->weap[i].count > 0) {
            if (ship->weap[i].reloadTimer > 0.0f)
                ship->weap[i].reloadTimer -= gSpeedMult;
            else
                ship->weap[i].reloadTimer = 0;
            if ((weaponStats[i].seeker & kWeapSeekNoFireIonized) && ion > 0)
                ship->weap[i].reloadTimer = 1.0f;
        }
    }
    if (ship->targetShip == -1) {
        for (i = 0; i < kMaxWeapTypes; i++) {
            if (weaponStats[i].guidance == kGuidanceBay && ship->weap[i].count > 0)
                ship->weap[i].reloadTimer = weaponStats[i].reload;
        }
    }

    if (disabled) {
        ship->vel.x *= 0.995;
        ship->vel.y *= 0.995;
        ship->inertialessSpeed *= 0.995;
        if (ship->specialMission == -1 && ship->defenseStellar == -1 && ship->parentShip == 0) {
            if (shipClass[ship->type].inherentAI <= kAITypeBraveTrader)
                DestroyPartialFleetCargo(ship->index);
            ship->parentShip = -1;
            ship->hired = 0;
            ship->boarded = 1;
            ship->aiType = shipClass[ship->type].inherentAI;
            ShipStatsToSystemInfo();
            statusRedraw[kRedrawCargo] = 1;
        } else if (ShipCanSelfRepair(ship)) {
            if (shipClass[ship->type].flags & kShipArmorDisableTenth)
                ship->armor = ShipArmorCapacity(ship) * kTenthArmorFraction + kArmorPoint;
            else
                ship->armor = ShipArmorCapacity(ship) * kDisableArmorFraction + kArmorPoint;
            if (shipData->targetShip == ship->index)
                statusRedraw[kRedrawTarg] = 1;
            if (ship->formerEscort >= 0) {
                ship->parentShip = 0;
                ship->shield = 0;
                ship->targetStellar = -1;
                ship->targetShip = -1;
                if (ship->formerEscort == kFormerFighter) {
                    ship->aiType = kAITypeFighter;
                    GetIndString(msg, kGameStrList, kStrFighterRepaired);
                    DisplayComm((char *)msg, kCommFramesNotice, 0, kCommTextSize, &rgbWhite, 0, 0);
                    PlaySound(beepSnd[kBeepMessage], 8, gSoundVolume, gSoundVolume);
                } else {
                    if (ship->formerEscort == kFormerHired)
                        ship->hired = 1;
                    else
#if NOVA_VER <= 10001 /* BUG: a captured escort comes back as a hired one */
                        ship->hired = 1;
#else
                        ship->hired = 0;
#endif
                    ship->aiType = kAITypeEscort;
                    GetIndString(msg, kGameStrList, kStrEscortRepaired);
                    DisplayComm((char *)msg, kCommFramesNotice, 0, kCommTextSize, &rgbWhite, 0, 0);
                    PlaySound(beepSnd[kBeepMessage], 8, gSoundVolume, gSoundVolume);
                }
            }
        }
    } else {
        ship->formerEscort = kFormerNone;
    }

    if (ship->persType != -1) {
        if (personData[ship->persType].shieldMod < 0.0f) {
            ship->shield = ShipShieldCapacity(ship);
            ship->armor = ShipArmorCapacity(ship);
        }
        if (personData[ship->persType].hailQuote != -1
                && personData[ship->persType].loaded != 0
                && shipData->jumpTimer <= 0.0f
                && ShipVisibleToShip(shipData, ship)
#if NOVA_VER <= 10008
                && !IsDisabled(ship)
#endif
                && !IsDying(ship)
                && !AIIsShipJumping(ship)) {
            ok = 1;
            hailNow = 0;
            if (IsDisabled(ship)) {
                if (!(personData[ship->persType].flags & kPersQuoteIfDisabled))
                    ok = 0;
            } else {
                if (personData[ship->persType].flags & kPersQuoteIfDisabled)
                    ok = 0;
            }
#if NOVA_VER <= 10008
            if (personData[ship->persType].flags & kPersQuoteOnAttack) {
#else
            if ((personData[ship->persType].flags & kPersQuoteOnAttack) && !IsDisabled(ship)) {
#endif
                if (ship->hailed == 0) {
                    if (IsThreatToPlayer(ship)) {
                        ok = 1;
                        hailNow = 1;
                    } else
                        ok = 0;
                } else
                    ok = 0;
            }
            if (personData[ship->persType].flags & kPersQuoteIfGrudge) {
                if (personData[ship->persType].grudge == 0)
                    ok = 0;
            }
            if (personData[ship->persType].flags & kPersQuoteIfLikes) {
                if (!AIDoesShipLikePlayer(ship))
                    ok = 0;
            }
            if (personData[ship->persType].linkMission != -1
                    && (personData[ship->persType].flags & kPersQuoteNeedsMission)) {
                offeringFromShip = 1;
                offeringShipIndex = ship->index;
#if NOVA_VER <= 10004
                if (!IsMissionAvailable(personData[ship->persType].linkMission))
#else
                if (!IsMissionAvailable(personData[ship->persType].linkMission, 0))
#endif
                    ok = 0;
                offeringFromShip = 0;
                offeringShipIndex = -1;
            }
            if (personData[ship->persType].flags & kPersLeavesOnAccept) {
                if (AIIsShipLeaving(ship))
                    ok = 0;
            }
            if (personData[ship->persType].flags & kPersNotForWimpyFreighter) {
                if (shipClass[shipData->type].inherentAI == kAITypeWimpyTrader)
                    ok = 0;
            }
            if (personData[ship->persType].flags & kPersNotForBeefyFreighter) {
                if (shipClass[shipData->type].inherentAI == kAITypeBraveTrader)
                    ok = 0;
            }
            if (personData[ship->persType].flags & kPersNotForWarship) {
                if (shipClass[shipData->type].inherentAI >= kAITypeWarship)
                    ok = 0;
            }
            if (personData[ship->persType].flags & kPersQuoteOnce) {
                if (ship->hailed != 0)
                    ok = 0;
            }
            if (ok) {
                if ((Rand(140) == 0 && commCount <= 0
                        && TicksPassed(ship->hailTick, 2700))
                        || hailNow) {
                    offeringShipIndex = ship->index;
                    ShowPersonHailQuote(personData[ship->persType].hailQuote);
                    offeringShipIndex = -1;
                    ship->hailed = 1;
                    ship->hailTick = ReadTick();
                }
            }
        }
    }

    if (ship->tractorShip != -1) {
        d = ShipAccelRate(shipData) * 0.25;
        if (ship->tractorShip == ship->index) {
            tractorVel.x = 0.0f;
            tractorVel.y = 0.0f;
        } else {
            tractorVel.x = shipData[ship->tractorShip].vel.x;
            tractorVel.y = shipData[ship->tractorShip].vel.y;
        }
        if (ship->vel.x > tractorVel.x + d)
            ship->vel.x -= d;
        if (ship->vel.x < tractorVel.x - d)
            ship->vel.x += d;
        if (ship->vel.y > tractorVel.y + d)
            ship->vel.y -= d;
        if (ship->vel.y < tractorVel.y - d)
            ship->vel.y += d;
        if (FloatAbs(ship->vel.x - tractorVel.x) < d)
            ship->vel.x = tractorVel.x;
        if (FloatAbs(ship->vel.y - tractorVel.y) < d)
            ship->vel.y = tractorVel.y;
    }
    if (cloaked) {
        if (!ShipCanCloak(ship))
            DoShipUncloak(ship);
        n = CloakFuelUsage(ship);
        if (n > 0) {
            ship->fuel -= n * kFrameSeconds * gSpeedMult;
            if (ship->fuel <= 0.0f)
                ship->fuel = 0;
        }
        n = CloakShieldUsage(ship);
        if (n > 0 && ship->shield >= n) {
            ship->shield -= n * kFrameSeconds * gSpeedMult;
            if (ship->shield <= 0.0f)
                ship->shield = 0;
        }
    }

    if (shipClass[ship->type].accel == 0.0f && shipClass[ship->type].maxSpeed == 0.0f) {
        ship->vel.x = 0;
        ship->vel.y = 0;
    } else {
        maxSpeed = ShipMaxSpeed(ship); /* unused */
        if (ShipIsInertialess(ship))
            AdjustInertialessShipVelocity(ship);
        if (gameFrozen == 0) {
            ship->pos.x += ship->vel.x * gSpeedMult;
            ship->pos.y += ship->vel.y * gSpeedMult;
        }
    }

    if (ship->ionization > 0.0f) {
        ship->ionization -= ShipDeionizationRate(ship) * gSpeedMult;
        d = ShipIonizationFactor(ship);
        if (d > 0.7)
            d = 0.7f;
        d = ShipMaxSpeed(ship) * (1.0f - d);
        if (ship->vel.x > d)
            ship->vel.x -= gSpeedMult * 0.025;
        if (ship->vel.x < -d)
            ship->vel.x += gSpeedMult * 0.025;
        if (ship->vel.y > d)
            ship->vel.y -= gSpeedMult * 0.025;
        if (ship->vel.y < -d)
            ship->vel.y += gSpeedMult * 0.025;
    } else {
        ship->ionization = 0;
    }

    if (!disabled && gameFrozen == 0) {
#if NOVA_VER <= 10000
        if (ship->aiTimer <= 0.0f) {
#else
        if (ship->aiTimer <= 0.0f || AIIsShipDoingCountWait(ship)) {
#endif
            delta = ship->desiredHeading - ship->heading;
            if (delta >= kFullCircleF)
                delta -= kFullCircleF;
            if (delta < 0.0f)
                delta += kFullCircleF;
            v = abs(AngularDifference(ship->desiredHeading, ship->heading));
            if (v > ShipTurnRate(ship) * gSpeedMult) {
                if (delta > kHalfTurn) {
                    ship->heading -= ShipTurnRate(ship) * gSpeedMult;
                    dir = -1;
                } else {
                    ship->heading += ShipTurnRate(ship) * gSpeedMult;
                    dir = 1;
                }
            } else {
                ship->heading = ship->desiredHeading;
            }
        }
        if (ship->shield < ShipShieldCapacity(ship))
            ship->shield += ShipShieldRechargeRate(ship) * gSpeedMult;
        if (ship->armor < ShipArmorCapacity(ship))
            ship->armor += ShipArmorRechargeRate(ship) * gSpeedMult;
    }
    if (ship->heading >= kFullCircleF)
        ship->heading -= kFullCircleF;
    if (ship->heading < 0.0f)
        ship->heading += kFullCircleF;

    if (ship->jumpTimer > 0.0f) {
        if (!IsDisabled(ship) && gameFrozen == 0) {
            if (abs(AngularDifference(ship->heading, ship->desiredHeading)) <= ShipTurnRate(ship)) {
                if (AIIsShipJumping(ship)) {
                    ship->vel.x *= 0.95;
                    ship->vel.y *= 0.95;
                    d = 0.0f;
                    if (ship->parentShip != -1)
                        ship->desiredHeading = shipData[ship->parentShip].desiredHeading;
                    if (ship->parentShip == 0) {
                        if (shipData->jumpTimer > 1.0f) {
                            JumpDrift(d, shipData, 0.667, 45.0);
                        }
                    } else {
                        JumpDrift(d, ship, 0.5, 35.0);
                    }
                    if (d > 50.0)
                        d = 50.0f;
                    if (d > 0.0) {
                        Accel(ship->heading, d * gSpeedMult, &ship->pos);
                        if (ship->engineGlow < kHiliteFull) {
                            ship->engineGlow += 3;
                            if (ship->engineGlow > kHiliteFull)
                                ship->engineGlow = kHiliteFull;
                        }
                    }
                } else {
                    ship->jumpTimer = 0;
                }
            } else {
                ship->jumpTick = ReadTick();
            }
        }
    }

#if NOVA_VER <= 10000
    if (ship->aiTimer <= 0.0f
#else
    if (ship->aiTimer <= 0.0f || AIIsShipDoingCountWait(ship)
#endif
            || ship->type == kShipTypeEscapePod) {
        if (ship->thrust != 0.0) {
            if (ship->speedLimit == 0.0) {
                if (ship->jumpTimer <= 0.0f) {
                    maxSpeed = ShipMaxSpeed(ship);
                    if (ShipIsInertialess(ship)) {
                        ship->inertialessSpeed += ship->thrust * gSpeedMult;
                        if (ship->inertialessSpeed > maxSpeed)
                            ship->inertialessSpeed = maxSpeed;
                        if (ship->inertialessSpeed < 0.0)
                            ship->inertialessSpeed = 0;
                    } else {
                        AdjustedAccel(ship->heading, ship->thrust * gSpeedMult, &ship->vel, maxSpeed);
                    }
                }
            } else if (ship->speedLimit > 0.0) {
                maxSpeed = (float)ship->speedLimit;
                if (ShipIsInertialess(ship)) {
                    ship->inertialessSpeed += ship->thrust * gSpeedMult;
                    if (ship->inertialessSpeed > maxSpeed)
                        ship->inertialessSpeed = maxSpeed;
                    if (ship->inertialessSpeed < 0.0)
                        ship->inertialessSpeed = 0;
                } else {
                    AdjustedAccel(ship->heading, ship->thrust * gSpeedMult, &ship->vel, maxSpeed);
                }
            } else {
                if (ShipIsInertialess(ship)) {
                    ship->inertialessSpeed = FloatAbs(ship->speedLimit);
                } else {
                    ship->vel.x = ship->vel.y = 0;
                    Accel(ship->heading, FloatAbs(ship->speedLimit), &ship->vel);
                }
                ship->speedLimit += FloatAbs(ship->thrust);
                if (ship->parentShip != -1 && ship->parentShip < kMaxShips) {
                    if (ShipMaxSpeed(ship) < ShipMaxSpeed(&shipData[ship->parentShip]))
                        d = ShipMaxSpeed(ship);
                    else
                        d = ShipMaxSpeed(&shipData[ship->parentShip]);
                } else
                    d = ShipMaxSpeed(ship);
                if (d < -1.0)
                    d = -1.0f;
                if (ship->speedLimit >= -d || ship->speedLimit >= 0.0f) {
                    AIMakeShipStopJumping(ship);
#if NOVA_VER > 10004
                    if (ShipIsInertialess(ship)) {
                        ship->speedLimit = d;
                        ship->vel.x = 0;
                        ship->vel.y = 0;
                    }
#endif
                    if (ship->parentShip == -1 && ship->persType != kPersCaptainHector)
                        ship->aiTimer = Rand(30) + 30;
                }
            }
        }
        if (shipClass[ship->type].shanFlags & kShanBanks) {
            if (dir == 1) {
                if (ship->frameTimer < 8.0f)
                    ship->frameTimer += gSpeedMult;
            } else if (dir == -1) {
                if (ship->frameTimer > -8.0f)
                    ship->frameTimer -= gSpeedMult;
            } else if (ship->frameTimer >= gSpeedMult) {
                ship->frameTimer -= gSpeedMult;
            } else if (ship->frameTimer <= -gSpeedMult) {
                ship->frameTimer += gSpeedMult;
            } else {
                ship->frameTimer = 0;
            }
            if (ship->frameTimer > 4.0f)
                ship->bankDir = 1;
            else if (ship->frameTimer < -4.0f)
                ship->bankDir = -1;
            else
                ship->bankDir = 0;
            if (ship->bankDir != 0) {
                if ((shipClass[ship->type].shanFlags & kShanFoldingParts) && ship->engineGlow < kThrustGlow)
                    ship->engineGlow += 2;
            }
        }
        if (ship->thrust > 0.0f
#if NOVA_VER <= 10000
                && ship->aiTimer <= 0.0f) {
#else
                && (ship->aiTimer <= 0.0f || AIIsShipDoingCountWait(ship))) {
#endif
            if (shipClass[ship->type].shanFlags & kShanBanks)
                ship->bankDir = dir;
            if (ship->thrust >= ShipAccelRate(ship) * 2.0f) {
                if (ship->engineGlow < kHiliteFull)
                    ship->engineGlow++;
            } else if (ship->engineGlow < kThrustGlow) {
                ship->engineGlow++;
            } else if (ship->engineGlow > kThrustGlow) {
                ship->engineGlow--;
            }
        } else if (ship->engineGlow > 0) {
            ship->engineGlow--;
        }
        fired = 0;
        if (ship->fireQueued != 0 && ship->selectedWeapon != -1) {
            if (weaponStats[ship->selectedWeapon].flags & kWeapSecondary) {
                FireAIShipWeapon(ship);
            } else {
                FireAIShipWeapon(ship);
                ship->selectedWeapon = -1;
                ship->fireQueued = 0;
            }
        }
#if NOVA_VER <= 10000
    } else {
        ship->aiTimer -= gSpeedMult;
        if (ship->engineGlow > 0)
            ship->engineGlow--;
    }
#else
    }
    if (ship->aiTimer > 0.0f && ship->type != kShipTypeEscapePod) {
        ship->aiTimer -= gSpeedMult;
        if (!AIIsShipDoingCountWait(ship) && ship->engineGlow > 0)
            ship->engineGlow--;
    }
#endif

    if (ship->deathTimer > 0.0f) {
        if (gameFrozen == 0)
            ship->deathTimer -= 1.0f;
        if (ship->parentShip == 0) {
            if (ship->aiType == kAITypeEscort) {
                if (shipClass[ship->type].inherentAI <= kAITypeBraveTrader) {
                    DestroyPartialFleetCargo(ship->index);
                    statusRedraw[kRedrawCargo] = 1;
                    DrawStatusCargo();
                }
            }
            ship->parentShip = -1;
            ship->aiType = shipClass[ship->type].inherentAI;
        }
        if (ship->deathTimer == shipClass[ship->type].deathDelay * 0.5) {
            if (ship->persType != -1) {
                if (personData[ship->persType].flags & kPersEscapePod) {
                    if (ship->govt != -1) {
                        if (govtData[ship->govt].flags & kGovtPersNoEscapePod)
                            spawn = 0;
                        else
                            spawn = 1;
                    } else
                        spawn = 1;
                } else
                    spawn = 0;
                if (spawn) {
                    SpawnEscapePod(ship);
                    PlaySoundDistance(-1, escapePodSnd, 5, &ship->pos, &shipData->pos);
                }
            }
        }
        if (ship->escapePods > 0
                && ship->deathTimer <= shipClass[ship->type].deathDelay * 0.5
                && shipClass[ship->type].podCount > 0) {
            n = shipClass[ship->type].deathDelay / shipClass[ship->type].podCount * 0.4;
            if (n < 10)
                n = 10;
            if (gSpeedMult > 0.0)
                n /= gSpeedMult;
            if (frameCounter % n == 0 || ship->escapePods == shipClass[ship->type].podCount) {
                ship->escapePods--;
                SpawnEscapePod(ship);
                PlaySoundDistance(-1, escapePodSnd, 5, &ship->pos, &shipData->pos);
            }
        }
    }

#if NOVA_VER <= 10000
    if (shipClass[ship->type].fuelRegen > 0 && Rand(abs(shipClass[ship->type].fuelRegen)) == 0)
        ship->fuel += 1.0f;
#else
    if (ShipFuelGenRate(ship, &d))
        ship->fuel += d * gSpeedMult;
#endif
    v = ShipFuelCapacity(ship);
    if (ship->fuel > v)
        ship->fuel = v;
    if (ship->fuel < 0.0f)
        ship->fuel = 0;
    if (ship->annoyance > 0.0f) {
        ship->annoyance -= gSpeedMult * 0.5;
        if (ship->annoyance < 0.0f)
            ship->annoyance = 0;
    }
    if (ship->tractorShip != -1) {
        if (ship->tractorShip != ship->index) {
            if (!shipData[ship->tractorShip].active
                    || IsDisabled(&shipData[ship->tractorShip])
                    || IsDying(&shipData[ship->tractorShip])) {
                ship->tractorShip = -1;
                ship->tractorTick = 0;
            }
        }
        if (TicksReached(ship->tractorTick, 30))
            ship->tractorShip = -1;
    }
#if NOVA_VER <= 10000
    if (ship->govt != -1 && (govtData[ship->govt].flags & kGovtAlwaysDisabled) != 0)
#else
    if (ShipIsDerelict(ship))
#endif
        ship->engineGlow = 0;

#if NOVA_VER > 10000
    if (IsDying(ship) && HasEscapeShip(ship)) {
        if (ship->deathTimer <= shipClass[ship->type].deathDelay * 0.5) {
            if (Rand(3) == 0) {
                n = LaunchFighter(ship, EscapeShipWeapType(ship)); /* BUG: 1 or 0, not the new ship's slot */
                if (n != -1) {
                    if (shipData[n].shield > 1.0f)
                        shipData[n].shield = Rand(shipData[n].shield);
                    shipData[n].vel.x *= 0.5;
                    shipData[n].vel.y *= 0.5;
                }
            }
            for (i = 0; i < kMaxWeapTypes; i++) {
                ship->weap[i].count = 0;
                ship->weap[i].ammo = 0;
            }
        }
    }
#endif
}

#define kFadeMin                4
#define kMinHiliteDepth         16      /* hilites only at 16-bit and deeper */
#define kShotKilledLife         (-32000.0f)
#define kProximityFuseFrames    30.0    /* gSpeedMult units before a fuse arms */

// FUNCTION: EVNOVA 0x00435830
// MAC: _HandleShot i386 0x00035586 ppc 0x0003ae1c
void HandleShot(ShotObj *shot)
{
    FloatPoint pt;
    short i;
    short frame;
    short half;
    Boolean armed;
    Boolean noSub;
    Boolean hit;
    Boolean spin;

    noSub = 0;
    if (shot->curSystem == shipData->curSystem && shot->life > 0.0f) {
        if (shot->owner < -1 || shot->owner >= kMaxShips)
            shot->owner = -1;
        if (shot->weapType < 0 || shot->weapType >= kMaxWeapTypes) {
            shot->life = kShotSpentLife;
            return;
        }
        if (weaponStats[shot->weapType].guidance == kGuidancePointDef)
            shot->target = -1;
#if NOVA_VER <= 10001
        else if (shot->target < -1 || shot->target >= kMaxShips)
            shot->target = -1;
#else
        else if (shot->target >= 0 && shot->target < kMaxShips) {
            if (shot->guidanceState == kShotStateNormal && shipData[shot->target].active == 0) {
                shot->guidanceState = kShotStateHeld;
                shot->target = -1;
            }
        } else
            shot->target = -1;
#endif

        armed = 0;
        if (weaponStats[shot->weapType].guidance == kGuidanceHoming
                && shot->owner != -1
                && shot->target > 0
                && shot->guidanceState == kShotStateNormal
                && kAIShotLifeScale * weaponStats[shot->weapType].lifetime - shot->life
                   > kProximityFuseFrames * gSpeedMult)
            armed = 1;

        if (gameFrozen == 0)
            shot->life -= gSpeedMult;
        if (killShots != 0) {
            noSub = 1;
            shot->life = kShotKilledLife;
        } else if (shot->life <= 0.0f) {
#if NOVA_VER > 10004
            shot->life = kShotSpentLife;
#endif
            if ((weaponStats[shot->weapType].flags2 & kWeapNoSubsOnExpire) != 0)
                noSub = 1; /* BUG: up to 1.0.6 forgotten by the next call, which is the one that launches them */
            else
                noSub = 0;
        }
        if (gameFrozen == 0) {
            HandleShotGuidance(shot);
            shot->pos.x += shot->vel.x * gSpeedMult;
            shot->pos.y += shot->vel.y * gSpeedMult;
        }

        if (gameFrozen == 0 && !armed && shot->owner != -1
                && weaponStats[shot->weapType].guidance == kGuidanceHoming
                && shot->target > 0
                && shot->guidanceState == kShotStateNormal
                && shipData[shot->target].parentShip != 0
#if NOVA_VER > 10001
                && shot->owner <= 0 /* BUG: >= is meant: only the player's shots alarm their target on the way */
                && shot->owner < kMaxShips
#endif
                && kAIShotLifeScale * weaponStats[shot->weapType].lifetime - shot->life
                   > kProximityFuseFrames * gSpeedMult
                && !ShipsShareParent(&shipData[shot->target], &shipData[shot->owner]))
            DamageShip(&shipData[shot->target],
                       &shipData[shot->target].pos,
                       0, kThreatDamage, kThreatDamage, shot->owner,
                       1, 1, 1, 1, 0,
                       weaponStats[shot->weapType].reload);

        spin = weaponStats[shot->weapType].flags & kWeapSpins;
        if (spin) {
            frame = shot->frame;
            shot->frameTimer += gSpeedMult;
            if (shot->frameTimer >= weaponStats[shot->weapType].beamWidth
                    || weaponStats[shot->weapType].beamWidth <= 0) {
                shot->frame++;
                shot->frameTimer = 0.0f;
            }
            if (shot->frame >= shot->sprite->numFrames) {
                if ((weaponStats[shot->weapType].flags2 & kWeapStopOnLastFrame) != 0)
                    shot->frame = shot->sprite->numFrames - 1;
                else
                    shot->frame = 0;
            }
            if ((weaponStats[shot->weapType].flags2 & kWeapHoldFirstFrame) != 0
                    && shot->life > weaponStats[shot->weapType].lifetime
                       - weaponStats[shot->weapType].proxSafety) {
                frame = 0;
                if ((weaponStats[shot->weapType].flags2 & kWeapStopOnLastFrame) != 0)
                    shot->frame = 0;
            }
        } else {
            frame = shot->angle * (float)shot->sprite->numFrames / 360.0;
        }
        if (frame >= shot->sprite->numFrames)
            frame = shot->sprite->numFrames - 1;
        if (frame < 0)
            frame = 0;

        if (killShots != 0)
            SWSetSpriteVisible(shot->sprite, 0);
        else
            SWSetSpriteVisible(shot->sprite, 1);
        SWSetCurrentFrameIndex(shot->sprite, frame);
        shot->sprite->translucency = 0;
        shot->sprite->tintRed = 0;
        shot->sprite->tintGreen = 0;
        shot->sprite->tintBlue = 0;
        shot->sprite->tintMode = 0;

        if (weaponStats[shot->weapType].fadeRate < 0 && shot->fade < 32.0f) {
            if ((weaponStats[shot->weapType].flags3 & kWeapTranslucent) != 0
                    && gSpriteWorld->pixelDepth >= kMinHiliteDepth) {
                /* BUG: fade never changes in this arm: the shot does not fade in */
                shot->sprite->translucency = kHiliteFull;
                shot->sprite->tintRed = shot->sprite->tintGreen = shot->sprite->tintBlue = shot->fade;
            } else {
                shot->sprite->translucency = 32.0f - shot->fade;
                shot->fade -= weaponStats[shot->weapType].fadeRate * gSpeedMult;
            }
        }
        if (weaponStats[shot->weapType].fadeRate > 0 && shot->life < 32.0f) {
            if ((weaponStats[shot->weapType].flags3 & kWeapTranslucent) != 0
                    && gSpriteWorld->pixelDepth >= kMinHiliteDepth) {
                shot->sprite->translucency = kHiliteFull;
                shot->sprite->tintRed = 32.0f - shot->fade;
                if (shot->sprite->tintRed < kFadeMin)
                    shot->sprite->tintRed = kFadeMin;
                shot->sprite->tintGreen = shot->sprite->tintBlue = shot->sprite->tintRed;
            } else {
                shot->sprite->translucency = shot->fade;
                if (shot->sprite->translucency > kMaxFade)
                    shot->sprite->translucency = kMaxFade;
            }
            if (shot->fade < 32.0f)
                shot->fade += weaponStats[shot->weapType].fadeRate * gSpeedMult;
        }
        if ((weaponStats[shot->weapType].flags3 & kWeapTranslucent) != 0
                && weaponStats[shot->weapType].fadeRate == 0
                && gSpriteWorld->pixelDepth >= kMinHiliteDepth) {
            shot->sprite->translucency = kHiliteFull;
            shot->sprite->tintRed = kHiliteFull;
            shot->sprite->tintGreen = kHiliteFull;
            shot->sprite->tintBlue = kHiliteFull;
        }
        if ((weaponStats[shot->weapType].flags3 & kWeapOneShotAtATime) != 0 && shot->owner != -1)
            shipData[shot->owner].weap[shot->weapType].reloadTimer = weaponStats[shot->weapType].reload;

        HandleSpriteMurkiness(shot->pos.x, shot->pos.y, shot->sprite);
        half = GetSpriteXSize(shot->sprite) / 2;
        SWSetSpriteLocation(shot->sprite, (short)(shot->pos.x - shipData->pos.x)
                            + screenCenter.h - half,
                            (short)(shot->pos.y - shipData->pos.y)
                            + screenCenter.v - half);

        if (updateSmokeThisFrame != 0 && gameFrozen == 0) {
            frame = -1;
            if ((weaponStats[shot->weapType].flags & kWeapSmallSmoke) != 0)
                frame = kSmokeSmall;
            else if ((weaponStats[shot->weapType].flags & kWeapBigSmoke) != 0)
                frame = kSmokeBig;
            if (frame != -1) {
                if ((weaponStats[shot->weapType].flags & kWeapPersistentSmoke) != 0)
                    frame += kSmokePersistent;
                SpawnSmoke(shot->pos, frame, weaponStats[shot->weapType].smokeSet);
            }
        }

        if (weaponStats[shot->weapType].particles > 0 && settings.noSmokeTrails == 0 && gameFrozen == 0) {
            pt = shot->pos;
            Accel((short)(shot->angle + kHalfTurn) % kFullCircle, GetSpriteXSize(shot->sprite) / 2, &pt);
            SpawnParticles(pt.x, pt.y,
                         weaponStats[shot->weapType].partVel[Rand(kPartShades)], 0,
                         weaponStats[shot->weapType].partLifeMin,
                         weaponStats[shot->weapType].partLifeMax,
                         weaponStats[shot->weapType].partColor[Rand(kPartShades)],
                         kHiliteFull - shot->sprite->translucency,
                         weaponStats[shot->weapType].particles, 0);
        }

        if (weaponStats[shot->weapType].decay > 0) {
            shot->decayTimer += gSpeedMult;
            if (shot->decayTimer > weaponStats[shot->weapType].decay) {
                shot->decayTimer = 0.0f;
                shot->decayCount++;
            }
        }
    } else {
        if (shot->curSystem == shipData->curSystem
                && shot->life > kShotKilledLife
                && shot->sprite->isVisible != 0) {
#if NOVA_VER > 10006
            if ((weaponStats[shot->weapType].flags2 & kWeapNoSubsOnExpire) != 0)
                noSub = 1;
#endif
            if (weaponStats[shot->weapType].subCount > 0 && !noSub)
                SpawnShotSubmunitions(shot, shot->target);
            if ((weaponStats[shot->weapType].flags & kWeapDetonatesAtEnd) != 0) {
                CreateExplosion(shot->pos,
                                weaponStats[shot->weapType].explodType,
                                weaponStats[shot->weapType].blastRadius, 1);
#if NOVA_VER <= 10000
                if (weaponStats[shot->weapType].blastRadius > 0) {
#else
                if (weaponStats[shot->weapType].blastRadius > 0
                        && (weaponStats[shot->weapType].flags2
                            & kWeapPlanetType) == 0) {
#endif
                    for (i = 0; i < kMaxShips; i++) {
                        hit = 1;
                        if (i == shot->owner
                                && ((weaponStats[shot->weapType].flags
                                     & kWeapBlastSparesPlayer) != 0
                                    || shot->owner != 0))
                            hit = 0;
#if NOVA_VER <= 10000
                        if (shipData[i].active != 0 && hit) {
#else
                        if (shipData[i].active != 0 && hit
                                && (shipClass[shipData[i].type].flags
                                    & kShipPlanetType) == 0) {
#endif
                            pt.x = FloatAbs(shipData[i].pos.x - shot->pos.x);
                            pt.y = FloatAbs(shipData[i].pos.y - shot->pos.y);
                            if (pt.x <= weaponStats[shot->weapType].blastRadius
                                    && pt.y <= weaponStats[shot->weapType].blastRadius) {
                                DamageShip(&shipData[i], &shot->pos,
                                           weaponStats[shot->weapType].impact,
                                           weaponStats[shot->weapType].damage[kMassDamage],
                                           weaponStats[shot->weapType].damage[kEnergyDamage],
                                           shot->owner, 0, 0, shot->disableOnly, 0,
                                           (weaponStats[shot->weapType].flags
                                                           & kWeapPassesShields),
                                           weaponStats[shot->weapType].reload);
#if NOVA_VER > 10006
                                IonizeShip(&shipData[i], &weaponStats[shot->weapType], &shot->pos);
#endif
                            }
                        }
                    }
                }
            } else if (weaponStats[shot->weapType].explodType >= 1) {
                SpawnExplod(shot->pos, 0, 0, 0);
            }
        }
        shot->life = kShotDeadLife;
        SWSetSpriteVisible(shot->sprite, 0);
    }
}

#define kMinSpriteSpan          8
#define kWrapMargin             32
#define kDeadStrength           (-32000)

// FUNCTION: EVNOVA 0x00436910
// MAC: _HandleAsteroids i386 0x000361ac ppc 0x0003bd5c
void HandleAsteroids(void)
{
    short i;
    short spriteW;
    short maxW;
    short maxH;
    short spriteH;
    Rect bounds;
    Boolean wrapped;

    if (miningShipsActive != 0 && asteroidData[0].active == 0) {
        for (i = 1; i < kMaxAsteroids; i++) {
            if (asteroidData[i].active != 0) {
                asteroidData[0].pos.x = asteroidData[i].pos.x;
                asteroidData[0].pos.y = asteroidData[i].pos.y;
                asteroidData[0].vel.x = asteroidData[i].vel.x;
                asteroidData[0].vel.y = asteroidData[i].vel.y;
#if NOVA_VER > 10000 /* BUG: 1.0.0 leaves the type behind */
                asteroidData[0].type = asteroidData[i].type;
#endif
                asteroidData[0].frame = asteroidData[i].frame;
                asteroidData[0].frameRate = asteroidData[i].frameRate;
                asteroidData[0].strength = asteroidData[i].strength;
                asteroidData[0].active = 1;
                asteroidData[i].active = 0;
                break;
            }
        }
    }

    maxW = maxH = kMinSpriteSpan;
    for (i = 0; i < kMaxRoidTypes; i++) {
        if (masterAsteroidSprite[i] != NULL) {
            spriteW = GetSpriteXSize(masterAsteroidSprite[i]);
            if (spriteW > maxW)
                maxW = spriteW;
            spriteH = GetSpriteYSize(masterAsteroidSprite[i]);
            if (spriteH > maxH)
                maxH = spriteH;
        }
    }
    for (i = 0; i < kMaxAsteroids; i++) {
        if (asteroidData[i].active == 0 || asteroidData[i].strength <= kDeadStrength
                || killAsteroids != 0) {
            asteroidData[i].active = 0;
            SWSetSpriteVisible(asteroidData[i].sprite, 0);
        } else {
            if (gameFrozen == 0) {
                asteroidData[i].pos.x += asteroidData[i].vel.x * gSpeedMult;
                asteroidData[i].pos.y += asteroidData[i].vel.y * gSpeedMult;
                asteroidData[i].frame += asteroidData[i].frameRate * gSpeedMult;
            }
            SWSetSpriteVisible(asteroidData[i].sprite, 1);
            SWCloneFramesFromMaster(asteroidData[i].sprite, masterAsteroidSprite[asteroidData[i].type]);
            if (asteroidData[i].frame < 0.0f)
                asteroidData[i].frame += (float)asteroidData[i].sprite->numFrames;
            if (asteroidData[i].frame >= asteroidData[i].sprite->numFrames)
                asteroidData[i].frame -= (float)asteroidData[i].sprite->numFrames;
            SWSetCurrentFrameIndex(asteroidData[i].sprite, asteroidData[i].frame);
            asteroidData[i].sprite->translucency = 0;
            HandleSpriteMurkiness(asteroidData[i].pos.x, asteroidData[i].pos.y, asteroidData[i].sprite);
            spriteW = GetSpriteXSize(asteroidData[i].sprite);
            spriteH = GetSpriteYSize(asteroidData[i].sprite);
            SWSetSpriteLocation(asteroidData[i].sprite, ((short)(asteroidData[i].pos.x - shipData->pos.x)
                                 + screenCenter.h - spriteW / 2),
                         ((short)(asteroidData[i].pos.y - shipData->pos.y)
                                 + screenCenter.v - spriteH / 2));
            /* unused: the tests below go by the sprite's place on the screen */
            bounds.left = -maxW * 2;
            bounds.right = screenCenter.h * 2;
            bounds.top = -maxH * 2;
            bounds.bottom = screenCenter.v * 2;
            if (i == 0 && miningShipsActive != 0) {
                bounds.left -= screenCenter.h * 2;
                bounds.right += screenCenter.h * 2;
                bounds.top -= screenCenter.v * 2;
                bounds.bottom += screenCenter.v * 2;
            }

            wrapped = 0;
            if (asteroidData[i].sprite->destFrameRect.left > screenCenter.h * 2 + kWrapMargin) {
                asteroidData[i].pos.x = shipData->pos.x - screenCenter.h - maxW * 2;
                wrapped = 1;
            }
            if (asteroidData[i].sprite->destFrameRect.left < -spriteW * 2 - kWrapMargin) {
                asteroidData[i].pos.x = shipData->pos.x + screenCenter.h + maxW * 2;
                wrapped = 1;
            }
            if (asteroidData[i].sprite->destFrameRect.top > screenCenter.v * 2 + kWrapMargin) {
                asteroidData[i].pos.y = shipData->pos.y - screenCenter.v - maxH * 2;
                wrapped = 1;
            }
            if (asteroidData[i].sprite->destFrameRect.top < -spriteH * 2 - kWrapMargin) {
                asteroidData[i].pos.y = shipData->pos.y + screenCenter.v + maxH * 2;
                wrapped = 1;
            }
            if (wrapped) {
                SWSetSpriteVisible(asteroidData[i].sprite, 0);
                asteroidData[i].active = 0;
            }
        }
    }
}

/* a SpriteWorld CollideProcPtr */

/* called by SpriteWorld for each asteroid and shot that overlap */
// FUNCTION: EVNOVA 0x00436f70
// MAC: _AsteroidCollisionHandler i386 0x000369c8 ppc 0x0003c79c
SW_FUNC void AsteroidCollisionHandler(SpriteRec *roidSpr, SpriteRec *otherSpr, Rect *sectRect)
{
    ShotObj *shot;

    shot = &shotData[otherSpr->userData];
    if ((weaponStats[shot->weapType].seeker & kWeapSeekPassesAsteroids) != 0)
        return;
    if (!SWRLECollision(roidSpr, otherSpr))
        return;
    HandleAsteroidHit(shot, &asteroidData[roidSpr->userData]);
}


// FUNCTION: EVNOVA 0x00436ff0
// MAC: _HandleAsteroidHit i386 0x00036637 ppc 0x0003c360
void HandleAsteroidHit(ShotObj *shot, AsteroidObj *roid)
{
    FloatPoint delta;
    short i;
    Boolean inRange;

    CreateExplosion(shot->pos,
                    weaponStats[shot->weapType].explodType,
                    weaponStats[shot->weapType].blastRadius, 1);
    if (weaponStats[shot->weapType].hitParticles > 0)
        SpawnParticles(shot->pos.x, shot->pos.y,
                     weaponStats[shot->weapType].hitPartVel, kParticleSpread,
                     weaponStats[shot->weapType].hitPartLife,
                     (weaponStats[shot->weapType].hitPartLife
                                   * kParticleLifeScale),
                     weaponStats[shot->weapType].hitPartColor, kHiliteFull,
                     weaponStats[shot->weapType].hitParticles, 0);
#if NOVA_VER <= 10000
    if (shot->owner == 0 && weaponStats[shot->weapType].blastRadius > 0) {
#else
    if (shot->owner == 0 && weaponStats[shot->weapType].blastRadius > 0
            && (weaponStats[shot->weapType].flags2 & kWeapPlanetType) == 0) {
#endif
        for (i = 0; i < kMaxShips; i++) {
            inRange = 1;
            if (i == shot->owner
                    && ((weaponStats[shot->weapType].flags & kWeapBlastSparesPlayer) != 0
                        || shot->owner != 0))
                inRange = 0;
#if NOVA_VER <= 10000
            if (shipData[i].active != 0 && inRange) {
#else
            if (shipData[i].active != 0 && inRange
                    && (shipClass[shipData[i].type].flags & kShipPlanetType) == 0) {
#endif
                delta.x = FloatAbs(shipData[i].pos.x - shot->pos.x);
                delta.y = FloatAbs(shipData[i].pos.y - shot->pos.y);
                if (delta.x <= weaponStats[shot->weapType].blastRadius
                        && delta.y <= weaponStats[shot->weapType].blastRadius) {
                    DamageShip(&shipData[i], &shot->pos,
                               weaponStats[shot->weapType].impact,
                               weaponStats[shot->weapType].damage[kMassDamage],
                               weaponStats[shot->weapType].damage[kEnergyDamage],
                               shot->owner, 0, 0, shot->disableOnly, 0,
                               (weaponStats[shot->weapType].flags & kWeapPassesShields),
                               weaponStats[shot->weapType].reload);
#if NOVA_VER > 10006
                    IonizeShip(&shipData[i], &weaponStats[shot->weapType], &shot->pos);
#endif
                }
            }
        }
    }

    if ((weaponStats[shot->weapType].flags2 & kWeapBigRockDamage) != 0)
        roid->strength -= weaponStats[shot->weapType].damage[kEnergyDamage] * kRockDamageScale;
    else
        roid->strength -= weaponStats[shot->weapType].damage[kEnergyDamage];
    if (roid->strength < 0) {
        DestroyAsteroid(roid);
    } else if (weaponStats[shot->weapType].impact != 0
               && asteroidType[roid->type].mass > 0) {
        AdjustedAccel(shot->angle, (float)weaponStats[shot->weapType].impact
                      / (float)asteroidType[roid->type].mass,
                      &roid->vel, kRockSpeedLimit);
        SpeedLimit(&roid->vel, kRockSpeedLimit);
    }
    shot->life = kShotSpentLife;
    SWSetSpriteVisible(shot->sprite, 0);
    shot->sprite->needsToBeErased = 1;
}


#define kBigSpriteWidth 32
#define kSlowFrame      2.0

/* called by SpriteWorld for each ship and shot or box that overlap */
// FUNCTION: EVNOVA 0x004374f0
// MAC: _ShipCollisionHandler i386 0x00036f87 ppc 0x0003cde8
SW_FUNC void ShipCollisionHandler(SpriteRec *shipSpr, SpriteRec *otherSpr, Rect *sectRect)
{
    ShipObj *ship;
    ShotObj *shot;
    BoxObj *box;

    if (shipSpr->userData < 0 || shipSpr->userData >= kMaxShips)
        return;
    ship = &shipData[shipSpr->userData];
    if (otherSpr->parentSpriteLayerP == shotLayer || otherSpr->parentSpriteLayerP == guidedShotLayer
        || otherSpr->parentSpriteLayerP == turretedShotLayer) {
        if (otherSpr->userData < 0 || otherSpr->userData >= kMaxShots)
            return;
        shot = &shotData[otherSpr->userData];
        if (!ShotCanHitShip(shot, ship))
            return;
        if (gSpeedMult >= kSlowFrame || GetSpriteXSize(shipSpr) <= kBigSpriteWidth) {
            if (!SWRadiusCollision(shipSpr, otherSpr))
                return;
        } else {
            if (!SWRLECollision(shipSpr, otherSpr))
                return;
        }
        if (weaponStats[shot->weapType].proxSafety > 0
            && shot->life > (weaponStats[shot->weapType].lifetime
                       - weaponStats[shot->weapType].proxSafety))
            return;
        HandleShipHit(shot, ship, 0);
    } else if (otherSpr->parentSpriteLayerP == boxLayer) {
        if ((ship->index == 0 && shipData[0].canScoop != 0)
            || (ship->index != 0 && AIShipIsScooping(ship))) {
            if (otherSpr->userData < 0 || otherSpr->userData >= kMaxBoxes)
                return;
            box = &boxData[otherSpr->userData];
            if (box->mining != 0 && SWRLECollision(shipSpr, otherSpr)) {
                box->timer = -1.0f;
                SWSetSpriteVisible(otherSpr, 0);
                if (box->cargoType >= 0 && box->cargoType <= kLastCommodity)
                    shipData[ship->index].cargo[box->cargoType]++;
                else if (ship->index == 0 && box->cargoType >= kJunkBase
                         && box->cargoType < kJunkBase + kMaxJunks)
                    junkData[box->cargoType - kJunkBase].held++;
                if (ship->index == 0) {
                    statusRedraw[kRedrawCargo] = 1;
                    ResetPlayerPrecalcedValues();
                }
            }
        }
    }
}

/* spawnSubs: the shot may split into its submunitions */
// FUNCTION: EVNOVA 0x00437780
// MAC: _HandleShipHit i386 0x00036a45 ppc 0x0003c84c
void HandleShipHit(ShotObj *shot, ShipObj *ship, Boolean spawnSubs)
{
    FloatPoint delta;
    short i;
    short armorDmg;
    short shieldDmg;
    Boolean wasDying;
    Boolean inRange;

    if (ship->type < 0 || ship->type >= kMaxShipTypes)
        return;
    if (shot->weapType < 0 || shot->weapType >= kMaxWeapTypes)
        return;

    CreateExplosion(shot->pos,
                    weaponStats[shot->weapType].explodType,
                    weaponStats[shot->weapType].blastRadius, 1);
    armorDmg = weaponStats[shot->weapType].damage[kMassDamage];
    shieldDmg = weaponStats[shot->weapType].damage[kEnergyDamage];
    wasDying = IsDying(ship);
    if (shot->decayCount > 0) {
        armorDmg -= shot->decayCount;
        shieldDmg -= shot->decayCount;
        if (armorDmg < 0)
            armorDmg = 0;
        if (shieldDmg < 0)
            shieldDmg = 0;
    }
#if NOVA_VER <= 10006
    if (weaponStats[shot->weapType].ionization > 0) {
        ship->ionization += weaponStats[shot->weapType].ionization;
        if (gSpriteWorld->pixelDepth == 8) {
            if (ship->ionColor == 0)
                ship->ionColor = weaponStats[shot->weapType].ionizeColor;
        } else
            ship->ionColor |= weaponStats[shot->weapType].ionizeColor;
    }
#else
    IonizeShip(ship, &weaponStats[shot->weapType], 0);
#endif
    if (weaponStats[shot->weapType].hitParticles > 0)
        SpawnParticles(shot->pos.x, shot->pos.y,
                     weaponStats[shot->weapType].hitPartVel, kParticleSpread,
                     weaponStats[shot->weapType].hitPartLife,
                     (weaponStats[shot->weapType].hitPartLife
                                   * kParticleLifeScale),
                     weaponStats[shot->weapType].hitPartColor, kHiliteFull,
                     weaponStats[shot->weapType].hitParticles, 0);
    if (shot->target == ship->index)
        DamageShip(ship, &shot->pos,
                   weaponStats[shot->weapType].impact, armorDmg, shieldDmg,
                   shot->owner, 1, 1, shot->disableOnly, 0,
                   (weaponStats[shot->weapType].flags & kWeapPassesShields),
                   weaponStats[shot->weapType].reload);
    else
        DamageShip(ship, &shot->pos,
                   weaponStats[shot->weapType].impact, armorDmg, shieldDmg,
                   shot->owner, 1, 0, shot->disableOnly, 0,
                   (weaponStats[shot->weapType].flags & kWeapPassesShields),
                   weaponStats[shot->weapType].reload);

    if (IsDying(ship) && !wasDying) {
        for (i = 1; i < kMaxShips; i++) {
            if (ship->index != i && shipData[i].active != 0
                    && shipData[i].parentShip == 0
                    && ship->index == shipData[i].targetShip
                    && shipData[i].aiType >= kAITypeWarship
                    && IsShipAttacking(&shipData[i])
                    && shipData[i].type >= 0 && shipData[i].type < kMaxShipTypes
                    && (shipClass[shipData[i].type].flags2 & kShipNoFighterVoice) == 0)
                SpeakVoiceMessage(kVoiceVictory,
                             shipClass[shipData[i].type].inherentGovtB,
                             shipData[i].voiceClass);
        }
    }

    if (weaponStats[shot->weapType].blastRadius > 0) {
        for (i = 0; i < kMaxShips; i++) {
            inRange = 1;
            if (i == shot->owner
                    && ((weaponStats[shot->weapType].flags & kWeapBlastSparesPlayer) != 0
                        || shot->owner != 0))
                inRange = 0;
            if (i != ship->index && shipData[i].active != 0 && inRange
                    && shipData[i].type >= 0 && shipData[i].type < kMaxShipTypes) {
                delta.x = FloatAbs(shipData[i].pos.x - shot->pos.x);
                delta.y = FloatAbs(shipData[i].pos.y - shot->pos.y);
                if (delta.x <= weaponStats[shot->weapType].blastRadius
                        && delta.y <= weaponStats[shot->weapType].blastRadius) {
                    DamageShip(&shipData[i], &shot->pos,
                               weaponStats[shot->weapType].impact,
                               weaponStats[shot->weapType].damage[kMassDamage],
                               weaponStats[shot->weapType].damage[kEnergyDamage],
                               shot->owner, 0, 0, shot->disableOnly, 0,
                               (weaponStats[shot->weapType].flags
                                               & kWeapPassesShields),
                               0);
#if NOVA_VER > 10006
                    IonizeShip(&shipData[i], &weaponStats[shot->weapType], &shot->pos);
#endif
                }
            }
        }
    }

    if (weaponStats[shot->weapType].subCount > 0 && spawnSubs)
        SpawnShotSubmunitions(shot, ship->index);
    shot->life = kShotSpentLife;
    if (shot->sprite != NULL && shot->sprite->curFrameP != 0) {
        SWSetSpriteVisible(shot->sprite, 0);
        shot->sprite->needsToBeErased = 1;
    }
}

#define kStellarPenaltyCount    10
#define kProxSpriteFraction     0.333

/* shots at stellars, and shots with a proximity fuse */
// FUNCTION: EVNOVA 0x00437e20
// MAC: _CheckShotProximities i386 0x000371bc ppc 0x0003d0f0
void CheckShotProximities(void)
{
    int32_t range;
    short i;
    short k;
    short j;
    int32_t dx;
    int32_t dy;
    short stel;
    Boolean done;

    for (i = 0; i < kMaxShots; i++) {
        if (shotData[i].life >= 0.0f
                && shotData[i].life < weaponStats[shotData[i].weapType].lifetime
                   - weaponStats[shotData[i].weapType].proxSafety) {
            if ((weaponStats[shotData[i].weapType].flags2 & kWeapPlanetType) != 0) {
                for (j = 0; j < kNavSlots; j++) {
                    stel = systemData[shipData->curSystem].navDefault[j];
                    if (stel != -1 && stellarData[stel].strength > 0
                            && !StellarIsDestroyed(&stellarData[stel])
                            && SWRLECollision(shotData[i].sprite, stellarData[stel].sprite)) {
                        stellarData[stel].strengthLeft -=
                            weaponStats[shotData[i].weapType].damage[kMassDamage]
                            + weaponStats[shotData[i].weapType].damage[kEnergyDamage];
                        CreateExplosion(shotData[i].pos,
                                        weaponStats[shotData[i].weapType].explodType,
                                        weaponStats[shotData[i].weapType].blastRadius, 1);
                        if (weaponStats[shotData[i].weapType].hitParticles > 0)
                            SpawnParticles(shotData[i].pos.x,
                                         shotData[i].pos.y,
                                         weaponStats[shotData[i].weapType].hitPartVel,
                                         kParticleSpread,
                                         weaponStats[shotData[i].weapType].hitPartLife,
                                         (weaponStats[shotData[i].weapType].hitPartLife
                                                       * kParticleLifeScale),
                                         weaponStats[shotData[i].weapType].hitPartColor,
                                         kHiliteFull,
                                         weaponStats[shotData[i].weapType].hitParticles, 0);
                        shotData[i].life = kShotSpentLife;
                        SWSetSpriteVisible(shotData[i].sprite, 0);
                        shotData[i].sprite->needsToBeErased = 1;
                        if (StellarIsDestroyed(&stellarData[stel])) {
                            if (stellarData[stel].explodType != -1)
                                CreateExplosion(
                                    XYShortToFloat(stellarData[stel].pos),
                                    stellarData[stel].explodType, 0, 1);
                            crashlog_mission_bit_set("destroying stellar", stellarData[stel].name, 1,
                                                     stel + kFirstResourceID,
                                                     stellarData[stel].onDestroy);
                            EvalMissionBitSetString(stellarData[stel].onDestroy);
                            stellarData[stel].strengthLeft = -1;
                            stellarData[stel].deadDaysLeft = stellarData[stel].deadDays;
                            if (shotData[i].owner == 0) {
                                for (k = 0; k < kStellarPenaltyCount; k++)
                                    SlapWithPenalty(shipData->curSystem, stellarData[stel].govt, kCrimeKilling, -1);
                            }
                        }
                        break;
                    }
                }
            }

            if (shotData[i].life >= 0.0f && weaponStats[shotData[i].weapType].proxRadius > 0) {
                done = 0;
                if ((weaponStats[shotData[i].weapType].seeker & kWeapSeekPassesAsteroids) != 0)
                    done = 1;
                for (j = 0; j < kMaxShips; j++) {
                    if (shipData[j].active != 0
                            && shipData[j].curSystem == shipData->curSystem
                            && ShotCanHitShip(&shotData[i], &shipData[j])) {
                        range = weaponStats[shotData[i].weapType].proxRadius;
                        range += GetSpriteXSize(shipData[j].sprite) * kProxSpriteFraction;
                        range *= range;
                        dx = abs((int32_t)shipData[j].pos.x - (int32_t)shotData[i].pos.x);
                        dy = abs((int32_t)shipData[j].pos.y - (int32_t)shotData[i].pos.y);
                        if (dx * dx + dy * dy <= range) {
                            HandleShipHit(&shotData[i], &shipData[j], 1);
                            done = 1;
                            break;
                        }
                    }
                }
                if (!done) {
                    for (j = 0; j < kMaxAsteroids; j++) {
                        if (asteroidData[j].active != 0) {
                            range = weaponStats[shotData[i].weapType].proxRadius;
                            range *= range;
                            dx = abs((asteroidData[j].pos.x - shotData[i].pos.x));
                            dy = abs((asteroidData[j].pos.y - shotData[i].pos.y));
                            if (dx * dx + dy * dy <= range) {
                                HandleAsteroidHit(&shotData[i], &asteroidData[j]);
                                break;
                            }
                        }
                    }
                }
            }
        }
    }
}

/* called by SpriteWorld for each shot of point defence and guided shot that overlap */
// FUNCTION: EVNOVA 0x00438630
// MAC: _PointDefenseCollisionHandler i386 0x00037776 ppc 0x0003d738
SW_FUNC void PointDefenseCollisionHandler(SpriteRec *shotSpr, SpriteRec *otherSpr, Rect *sectRect)
{
    ShotObj *shot1;
    ShotObj *shot2;

    shot1 = &shotData[shotSpr->userData];
    if (otherSpr->parentSpriteLayerP == guidedShotLayer) {
        shot2 = &shotData[otherSpr->userData];
        shot1->life = 0;
        if (shot2->durabilityLeft > 0) {
            shot2->durabilityLeft -= weaponStats[shot1->weapType].damage[kMassDamage]
                    + weaponStats[shot1->weapType].damage[kEnergyDamage] / 2;
        } else {
            shot2->life = 0;
            SWSetSpriteVisible(otherSpr, 0);
            SpawnExplod(shot1->pos, shot1->owner, 0, 0);
        }
        SWSetSpriteVisible(shotSpr, 0);
    }
}

/* this and the callbacks below: SpriteWorld calls them in the middle of drawing a frame */
// FUNCTION: EVNOVA 0x004386f0
// MAC: _BeamEraseCallback i386 0x0003785e ppc 0x0003d83c
#if TARGET_OS_MAC && NOVA_VER <= 10010
inline
#endif
void BeamEraseCallback(SpriteWorldPtr world)
{
    short i;
    Point p1, p2;

    i = 0;
    while (i < kMaxBeams) {
        if (beamData[i].state >= -1 && beamData[i].owner != -1) {
            p1.h = beamData[i].lastHead.h;
            p1.v = beamData[i].lastHead.v;
            p2.h = beamData[i].lastTail.h;
            p2.v = beamData[i].lastTail.v;
            if (weaponStats[beamData[i].weapType].lightningDensity > 0) {
                EraseLightningBeam(gSpriteWorld->backFrameP, gSpriteWorld->workFrameP, p1, p2,
                             weaponStats[beamData[i].weapType].beamWidth,
                             weaponStats[beamData[i].weapType].lightningDensity,
                             weaponStats[beamData[i].weapType].lightningAmplitude);
            } else {
                EraseBeam(gSpriteWorld->backFrameP, gSpriteWorld->workFrameP, p1, p2,
                             weaponStats[beamData[i].weapType].beamWidth,
                             weaponStats[beamData[i].weapType].coronaFalloff);
            }
        }
        i++;
    }
}

/* 1.1.1 without its old pipeline draws into the work area alone, which gets the beam again */
#if NOVA_VER > 10010
#define EraseScreenLightning(screen, p1, p2, width, density, amplitude) \
    { \
        if (useLegacyRenderingPipeline) \
            EraseLightningBeam(gSpriteWorld->workFrameP, screen, p1, p2, width, density, amplitude); \
        else \
            EraseLightningBeam(gSpriteWorld->workFrameP, gSpriteWorld->workFrameP, p1, p2, width, density, amplitude); \
    }
#define EraseScreenBeam(screen, p1, p2, width, falloff) \
    { \
        if (useLegacyRenderingPipeline) \
            EraseBeam(gSpriteWorld->workFrameP, screen, p1, p2, width, falloff); \
        else \
            EraseBeam(gSpriteWorld->workFrameP, gSpriteWorld->workFrameP, p1, p2, width, falloff); \
    }
#define DrawScreenLightning(screen, p1, p2, color, width, density, amplitude, fade) \
    { \
        if (useLegacyRenderingPipeline) \
            DrawLightningBeam(gSpriteWorld->workFrameP, screen, p1, p2, color, width, density, amplitude, fade); \
        else \
            DrawLightningBeam(gSpriteWorld->workFrameP, gSpriteWorld->workFrameP, p1, p2, color, width, density, amplitude, fade); \
    }
#define DrawScreenBeam(screen, p1, p2, color, width, corona, falloff) \
    { \
        if (useLegacyRenderingPipeline) \
            DrawBeam(screen, p1, p2, color, width, corona, falloff); \
        else \
            DrawBeam(gSpriteWorld->workFrameP, p1, p2, color, width, corona, falloff); \
    }
#else
#define EraseScreenLightning(screen, p1, p2, width, density, amplitude) \
    EraseLightningBeam(gSpriteWorld->workFrameP, screen, p1, p2, width, density, amplitude)
#define EraseScreenBeam(screen, p1, p2, width, falloff) \
    EraseBeam(gSpriteWorld->workFrameP, screen, p1, p2, width, falloff)
#define DrawScreenLightning(screen, p1, p2, color, width, density, amplitude, fade) \
    DrawLightningBeam(gSpriteWorld->workFrameP, screen, p1, p2, color, width, density, amplitude, fade)
#define DrawScreenBeam(screen, p1, p2, color, width, corona, falloff) \
    DrawBeam(screen, p1, p2, color, width, corona, falloff)
#endif

// FUNCTION: EVNOVA 0x00438810
// MAC: _BeamDrawCallback i386 0x00037952 ppc 0x0003d928
SW_FUNC void BeamDrawCallback(SpriteWorldPtr world)
{
    short i;
    Point p1, p2;

    if (world->fastBlit != 0) {
        i = 0;
        while (i < kMaxBeams) {
            if (beamData[i].state >= -1 && beamData[i].owner != -1) {
                p1.h = beamData[i].lastHead.h;
                p1.v = beamData[i].lastHead.v;
                p2.h = beamData[i].lastTail.h;
                p2.v = beamData[i].lastTail.v;
                if (weaponStats[beamData[i].weapType].lightningDensity > 0) {
                    EraseScreenLightning(gSpriteWorld->windowFrameP, p1, p2,
                                 weaponStats[beamData[i].weapType].beamWidth,
                                 weaponStats[beamData[i].weapType].lightningDensity,
                                 weaponStats[beamData[i].weapType].lightningAmplitude);
                } else {
                    EraseScreenBeam(gSpriteWorld->windowFrameP, p1, p2, 32, 16);
                }
            }
            i++;
        }
    }

    i = 0;
    while (i < kMaxBeams) {
        if (beamData[i].state >= 0 && beamData[i].owner != -1) {
            if ((weaponStats[beamData[i].weapType].flags2 & kWeapBeamUnderShip) != 0) {
                if (world->fastBlit != 0) {
                    p1.h = beamData[i].head.h;
                    p1.v = beamData[i].head.v;
                    p2.h = beamData[i].tail.h;
                    p2.v = beamData[i].tail.v;
                    if (weaponStats[beamData[i].weapType].lightningDensity > 0) {
                        EraseScreenLightning(gSpriteWorld->windowFrameP, p1, p2,
                                     weaponStats[beamData[i].weapType].beamWidth,
                                     weaponStats[beamData[i].weapType].lightningDensity,
                                     weaponStats[beamData[i].weapType].lightningAmplitude);
                    } else {
                        EraseScreenBeam(gSpriteWorld->windowFrameP, p1, p2,
                                     weaponStats[beamData[i].weapType].beamWidth,
                                     weaponStats[beamData[i].weapType].coronaFalloff);
                    }
                }
            } else {
                p1.h = beamData[i].head.h;
                p1.v = beamData[i].head.v;
                p2.h = beamData[i].tail.h;
                p2.v = beamData[i].tail.v;
                if (weaponStats[beamData[i].weapType].lightningDensity > 0) {
                    if (world->fastBlit != 0) {
                        DrawScreenLightning(gSpriteWorld->windowFrameP, p1, p2,
                                     weaponStats[beamData[i].weapType].beamColor,
                                     weaponStats[beamData[i].weapType].beamWidth,
                                     weaponStats[beamData[i].weapType].lightningDensity,
                                     weaponStats[beamData[i].weapType].lightningAmplitude,
                                     32 - beamData[i].frame);
                    } else {
                        DrawScreenLightning(0, p1, p2,
                                     weaponStats[beamData[i].weapType].beamColor,
                                     weaponStats[beamData[i].weapType].beamWidth,
                                     weaponStats[beamData[i].weapType].lightningDensity,
                                     weaponStats[beamData[i].weapType].lightningAmplitude,
                                     32 - beamData[i].frame);
                    }
                } else {
                    DrawBeam(gSpriteWorld->workFrameP, p1, p2,
                                 weaponStats[beamData[i].weapType].beamColor,
                                 weaponStats[beamData[i].weapType].beamWidth,
                                 weaponStats[beamData[i].weapType].coronaColor,
                                 weaponStats[beamData[i].weapType].coronaFalloff + beamData[i].frame);
                    if (world->fastBlit != 0) {
                        DrawScreenBeam(gSpriteWorld->windowFrameP, p1, p2,
                                     weaponStats[beamData[i].weapType].beamColor,
                                     weaponStats[beamData[i].weapType].beamWidth,
                                     weaponStats[beamData[i].weapType].coronaColor,
                                     weaponStats[beamData[i].weapType].coronaFalloff + beamData[i].frame);
                    }
                }
            }
        }
        i++;
    }
}

/* beams that lie under the ships */
// FUNCTION: EVNOVA 0x00438c40
// MAC: _BeamDrawOffscreenCallback i386 0x00037e90 ppc 0x0003dd70
SW_FUNC void BeamDrawOffscreenCallback(SpriteWorldPtr world)
{
    short i;
    Point p1, p2;

    i = 0;
    while (i < kMaxBeams) {
        if (beamData[i].state >= 0 &&
            beamData[i].owner != -1 &&
            (weaponStats[beamData[i].weapType].flags2 & kWeapBeamUnderShip) != 0) {
            p1.h = beamData[i].head.h;
            p1.v = beamData[i].head.v;
            p2.h = beamData[i].tail.h;
            p2.v = beamData[i].tail.v;
            if (weaponStats[beamData[i].weapType].lightningDensity > 0) {
                DrawLightningBeam(gSpriteWorld->workFrameP, 0, p1, p2,
                             weaponStats[beamData[i].weapType].beamColor,
                             weaponStats[beamData[i].weapType].beamWidth,
                             weaponStats[beamData[i].weapType].lightningDensity,
                             weaponStats[beamData[i].weapType].lightningAmplitude,
                             32 - beamData[i].frame);
            } else {
                DrawBeam(gSpriteWorld->workFrameP, p1, p2,
                             weaponStats[beamData[i].weapType].beamColor,
                             weaponStats[beamData[i].weapType].beamWidth,
                             weaponStats[beamData[i].weapType].coronaColor,
                             weaponStats[beamData[i].weapType].coronaFalloff +
                                 beamData[i].frame);
            }
        }
        i++;
    }
}

#define kMurkScale 1.2e-05
#define kMaxMurk 31
#define kMaxMurk8 24 /* in 256 colours */

/* tints a sprite the more, the farther it is from the player */
// FUNCTION: EVNOVA 0x00438db0
// MAC: _HandleSpriteMurkiness i386 0x0002b42f ppc 0x0002fa00
void HandleSpriteMurkiness(short x, short y, SpriteRec *sprite)
{
    int32_t dx, dy;
    int32_t dist;

    dx = abs((shipData->pos.x - x));
    dy = abs((shipData->pos.y - y));
    dist = dx * dx + dy * dy;
    sprite->tintMode = dist * playerEffectiveMurk * kMurkScale;
    if (gSpriteWorld->pixelDepth == 8) {
        if (sprite->tintMode > kMaxMurk8)
            sprite->tintMode = kMaxMurk8;
    } else {
        if (sprite->tintMode > kMaxMurk)
            sprite->tintMode = kMaxMurk;
    }
    if (sprite->tintMode < 0)
        sprite->tintMode = 0;
    sprite->tintColor = systemData[shipData->curSystem].mapPixel;
}

#define kCursorHiliteFull   28
#define kCursorFadeTicks    60
#define kCursorAnimTicks    3

/* the cursor over the game's window; it blinks over what can be chosen */
// FUNCTION: EVNOVA 0x00438f40
// MAC: _HandleMouse i386 0x00037fba ppc 0x0003de90
void HandleMouse(void)
{
    short stellar;
    Rect box;
    Boolean seesUntargetable;
    Boolean seesCloaked;
    Point mouse;
    short frame;
    short i;
    Boolean hit;
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    RECT client;
    POINT cursor;
#endif

    SWSetPortToWindow(gSpriteWorld);
    GetGlobalMouse(&mouse);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    GetClientRect((HWND)Win95MainWindow, &client);
    ClientToScreen((HWND)Win95MainWindow, (POINT *)&client.left);
    ClientToScreen((HWND)Win95MainWindow, (POINT *)&client.right);
    GetCursorPos(&cursor);
#endif
    CopyRect(&box, GetCWindowPortRect((WindowRef)gWind));
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    if ((PtInRect)(&client, cursor)) /* Win32's */
#else
    if (PtInRectPoint(mouse, &box))
#endif
        HideTheCursor();
    else
        ShowTheCursor();
    /* unused: box is set again before it is read */
#ifdef CEFIX /* F14.01 */
    box.right -= ceStatusBarWidth;
#else
    box.right -= kStatusBarWidth;
#endif

    if (mouse.h != lastMousePos.h || mouse.v != lastMousePos.v || Button()) {
        lastMousePos.h = mouse.h;
        lastMousePos.v = mouse.v;
        lastMouseMoveTime = ReadTick();
        cursorAlpha = kHiliteFull;
    }
    if (cursorAlpha < 0)
        cursorAlpha = 0;
    if (cursorAlpha > kHiliteFull)
        cursorAlpha = kHiliteFull;
    if (cursorSprite != NULL) {
        if (inBackground == 0 && cursorHidden > 0 && cursorAlpha > 0) {
            hit = 0;
            seesUntargetable = ShipCanTargetUntargetableShips(shipData);
            seesCloaked = ShipCanTargetCloakedShips(shipData);
            for (i = 0; i < kMaxShips; i++) {
                if (shipData[i].active == 0)
                    continue;
                if (IsDying(&shipData[i]))
                    continue;
                if (!ShipIsCloaked(&shipData[i]) || seesCloaked
                    || shipData[i].parentShip == 0 || i == 0) {
                    if (shipData[i].curSystem != shipData->curSystem)
                        continue;
                    if (!seesUntargetable
                        && (shipClass[shipData[i].type].flags2 & kShipUntargetable) != 0)
                        continue;
                    if (shipData[i].sprite == NULL)
                        continue;
                    box = shipData[i].sprite->destFrameRect;
                    if (box.right - box.left < kMinHotRectSize)
                        InsetRect(&box, kHotRectInset, kHotRectInset);
                    if (PtInRectPoint(mouse, &box)) {
                        if (shipData->targetShip != -1 || i != 0) {
                            hit = 1;
                            break;
                        }
                    }
                }
            }

            if (!hit && shipData->jumpTimer <= 0.0f) {
                for (i = 0; i < kStellarSprites; i++) {
                    if (stellarSprite[i] == NULL)
                        continue;
                    if (stellarSprite[i]->isVisible == 0)
                        continue;
                    stellar = stellarSprite[i]->userData;
                    if (stellarData[stellar].loaded == 0)
                        continue;
                    box = stellarSprite[i]->destFrameRect;
                    if (box.right - box.left < kMinHotRectSize)
                        InsetRect(&box, kHotRectInset, kHotRectInset);
                    if (PtInRectPoint(mouse, &box)) {
                        hit = 1;
                        break;
                    }
                }
            }

            if (hit) {
                frame = cursorSprite->curFrameIndex;
                if (TicksReached(lastCursorAnimTime, kCursorAnimTicks)) {
                    lastCursorAnimTime = ReadTick();
                    frame = (frame + 1) % cursorSprite->numFrames;
                }
            } else {
                frame = 0;
            }

            SWSetSpriteVisible(cursorSprite, 1);
            SWSetCurrentFrameIndex(cursorSprite, frame);
            SWSetSpriteLocation(cursorSprite,
                                (mouse.h - GetSpriteXSize(cursorSprite) / 2),
                                (mouse.v - GetSpriteYSize(cursorSprite) / 2));

            if (gSpriteWorld->pixelDepth == kDepth16) {
                cursorSprite->translucency = kCursorHiliteFull;
                cursorSprite->tintRed = (cursorAlpha < cursorSprite->translucency)
                    ? cursorAlpha : cursorSprite->translucency;
                cursorSprite->tintGreen = (cursorAlpha < cursorSprite->translucency)
                    ? cursorAlpha : cursorSprite->translucency;
                cursorSprite->tintBlue = (cursorAlpha < cursorSprite->translucency)
                    ? cursorAlpha : cursorSprite->translucency;
            } else {
                cursorSprite->translucency = kHiliteFull - cursorAlpha;
                cursorSprite->tintRed = 0;
                cursorSprite->tintGreen = 0;
                cursorSprite->tintBlue = 0;
            }

            if (TicksPassed(lastMouseMoveTime, kCursorFadeTicks) || keyPressedThisFrame != 0)
                cursorAlpha--;
        } else {
            SWSetSpriteVisible(cursorSprite, 0);
        }
    }
}

#define kCronIterationLimit    10000
#define kCronRandomRange       101

/* one day of the calendar events */
// FUNCTION: EVNOVA 0x00439500
// MAC: _CronEventHandler i386 0x0003874f ppc 0x0003e6d4
void CronEventHandler(void)
{
    short i;

    for (i = 0; i < kMaxCrons; i++) {
        if (cronEvent[i].duration < 0)
            continue;
        if (cronEvent[i].loaded == 0)
            continue;
        if (cronEvent[i].active != 0) {
            if (cronEvent[i].holdoffCounter > 0) {
                cronEvent[i].holdoffCounter--;
                if (cronEvent[i].holdoffCounter > 0)
                    continue;
                if (cronEvent[i].durationCounter >= 0) {
                    ActivateCron(i);
                    if (cronEvent[i].durationCounter == 0)
                        TerminateCron(i);
                    continue;
                }
                cronEvent[i].active = 0;
                continue;
            }
            cronEvent[i].durationCounter--;
            if (cronEvent[i].durationCounter > 0)
                continue;
            TerminateCron(i);
            if (cronEvent[i].postHoldoff > 0) {
                /* BUG: postHoldoff is meant: with no preHoldoff the event ends anew every day */
                cronEvent[i].holdoffCounter = cronEvent[i].preHoldoff;
                continue;
            }
            cronEvent[i].active = 0;
            continue;
        }
        if (Rand(kCronRandomRange) > cronEvent[i].random)
            continue;
        if (!CronDateInRange(&cronEvent[i]))
            continue;
        if (!PlayerMeetsRequirements(cronEvent[i].requires[0], cronEvent[i].requires[1]))
            continue;
        if (!EvalMissionBitTestString(cronEvent[i].enableOn))
            continue;
        cronEvent[i].active = 1;
        cronEvent[i].durationCounter = cronEvent[i].duration;
        if (cronEvent[i].preHoldoff > 0) {
            crashlog_print("preparing to activate cron ");
            crashlog_print_num(i + kFirstResourceID);
            crashlog_print(" in ");
            crashlog_print_num(cronEvent[i].preHoldoff);
            crashlog_print(" days\n");
            cronEvent[i].holdoffCounter = cronEvent[i].preHoldoff;
            continue;
        }
        cronEvent[i].holdoffCounter = 0;
        ActivateCron(i);
        if (cronEvent[i].duration != 0)
            continue;
        TerminateCron(i);
        cronEvent[i].durationCounter = -1;
        if (cronEvent[i].postHoldoff > 0)
            cronEvent[i].holdoffCounter = cronEvent[i].postHoldoff;
    }
}

// FUNCTION: EVNOVA 0x00439750
// MAC: _ActivateCron i386 0x000385db ppc 0x0003e564
void ActivateCron(short index)
{
    short count;

    count = 0;
    if ((cronEvent[index].flags & kCronIterateOnActivate) != 0) {
        while (PlayerMeetsRequirements(cronEvent[index].requires[0], cronEvent[index].requires[1])
               && EvalMissionBitTestString(cronEvent[index].enableOn)) {
            crashlog_mission_bit_set("iteratively activating cron", 0,
                                     (index + kFirstResourceID), -1,
                                     cronEvent[index].onStart);
            EvalMissionBitSetString(cronEvent[index].onStart);
            count++;
            if (count > kCronIterationLimit) {
                crashlog("warning: iterative cron activation is stuck in a loop, bailing out");
                break;
            }
        }
        crashlog_print("cron ");
        crashlog_print_num(index + kFirstResourceID);
        crashlog_print(" iterated ");
        crashlog_print_num(count);
        crashlog_print(" time");
        if (count != 1)
            crashlog_print("s");
        crashlog_print(" on activation\n");
    } else {
        crashlog_mission_bit_set("activating cron", 0,
                                 (index + kFirstResourceID), -1,
                                 cronEvent[index].onStart);
        EvalMissionBitSetString(cronEvent[index].onStart);
    }
}

// FUNCTION: EVNOVA 0x004398b0
// MAC: _TerminateCron i386 0x00038467 ppc 0x0003e3f4
void TerminateCron(short index)
{
    short count;

    count = 0;
    if ((cronEvent[index].flags & kCronIterateOnEnd) != 0) {
        while (PlayerMeetsRequirements(cronEvent[index].requires[0], cronEvent[index].requires[1])
               && EvalMissionBitTestString(cronEvent[index].enableOn)) {
            crashlog_mission_bit_set("iteratively terminating cron", 0,
                                     (index + kFirstResourceID), -1,
                                     cronEvent[index].onEnd);
            EvalMissionBitSetString(cronEvent[index].onEnd);
            count++;
            if (count > kCronIterationLimit) {
                crashlog("warning: iterative cron termination is stuck in a loop, bailing out");
                break;
            }
        }
        crashlog_print("cron ");
        crashlog_print_num(index + kFirstResourceID);
        crashlog_print(" iterated ");
        crashlog_print_num(count);
        crashlog_print(" time");
        if (count != 1)
            crashlog_print("s");
        crashlog_print(" on termination\n");
    } else {
        crashlog_mission_bit_set("terminating cron", 0,
                                 (index + kFirstResourceID), -1,
                                 cronEvent[index].onEnd);
        EvalMissionBitSetString(cronEvent[index].onEnd);
    }
}

/* one of the panels that float over the view, from frame to frame; straight only while the game is in front */
#define CopyFloater(src, dst, rect) \
    { \
        if (inBackground != 0 || gSpriteWorld->fastBlit == 0 || !AreWeFrontProcess()) \
            CopyBits(GetPortPixMapBits((src)->framePort), GetPortPixMapBits((dst)->framePort), \
                     rect, rect, srcCopy, NULL); \
        else \
            BlitPixieRectDrawProc(src, dst, rect, rect); \
    }

/* message line, floating map and escort menu, which float over the sprites */
// FUNCTION: EVNOVA 0x00439a10
// MAC: _FloaterEraseCallback i386 0x00038920 ppc 0x0003e924
SW_FUNC void FloaterEraseCallback(SpriteWorldPtr world)
{
    if (commCount >= 0)
        CopyFloater(gSpriteWorld->backFrameP, gSpriteWorld->workFrameP, &commRect);
    if (showFloatingMap >= 0)
        CopyFloater(gSpriteWorld->backFrameP, gSpriteWorld->workFrameP, &floatingMapRect);
    if (escortMenuOnscreen >= 0)
        CopyFloater(gSpriteWorld->backFrameP, gSpriteWorld->workFrameP, &escortMenuRect);
}

// FUNCTION: EVNOVA 0x00439bb0
// MAC: _FloaterDrawCallback i386 0x00038b2d ppc 0x0003eb98
SW_FUNC void FloaterDrawCallback(SpriteWorldPtr world)
{
    short blink;
    short tick;

    if (inBackground != 0 || world->fastBlit == 0)
        return;

    if (commCount >= 0) {
        BlitPixieFloatingRectDrawProc(gSpriteWorld->backFrameP, gSpriteWorld->workFrameP,
                     &commRect, &commRect, 0, gSpriteWorld->backgroundValue);
    }
    if (showFloatingMap > 0) {
        tick = (floatingMapStartTime + 150) - ReadTick();
        if (tick <= 0)
            blink = 32;
        else if (tick < 32)
            blink = 32 - tick;
        else
            blink = 0;
        BlitPixieFloatingRectDrawProc(floatingMapFrame, gSpriteWorld->workFrameP,
                     &floatingMapFrame->frameRect, &floatingMapRect, blink,
                     gSpriteWorld->backgroundValue);
    }
    if (escortMenuOnscreen > 0) {
        BlitPixieFloatingRectDrawProc(floatingEscortMenuFrame, gSpriteWorld->workFrameP,
                     &floatingEscortMenuFrame->frameRect, &escortMenuRect,
                     32 - escortMenuOnscreen, gSpriteWorld->backgroundValue);
        if (redrawEscortMenu != 0) {
#if TARGET_OS_MAC || NOVA_VER <= 10006
            DrawEscortMenuInFrame(-1);
#else
            DrawEscortMenuInFrame();
#endif
            redrawEscortMenu = 0;
        }
    }
}

// FUNCTION: EVNOVA 0x00439d00
// MAC: _PostDrawCallback i386 0x00038c80 ppc 0x0003ed10
SW_FUNC void PostDrawCallback(SpriteWorldPtr world)
{
    FloaterDrawCallback(world);
    DrawParticlesOffscreen(world);
}

// FUNCTION: EVNOVA 0x00439d20
// MAC: _PostEraseCallback i386 0x00038c9f ppc 0x0003ed40
SW_FUNC void PostEraseCallback(SpriteWorldPtr world)
{
    BeamEraseCallback(world);
    FloaterEraseCallback(world);
    EraseParticlesOffscreen(world);
}

// FUNCTION: EVNOVA 0x00439d40
// MAC: _PostAnimateHandler i386 0x00038cc6 ppc 0x0003ed78
void PostAnimateHandler(void)
{
    short i;

#if TARGET_OS_MAC && NOVA_VER > 10010
    if (useLegacyRenderingPipeline)
#endif
    {
        if (commCount >= 0) {
            if (inBackground != 0 || gSpriteWorld->fastBlit == 0 || !AreWeFrontProcess()) {
#if !TARGET_OS_MAC || NOVA_VER <= 10010
                SWSetPortToWindow(gSpriteWorld);
#endif
                CopyBits(GetPortPixMapBits(gSpriteWorld->workFrameP->framePort),
                         GetPortPixMapBits(gSpriteWorld->windowFrameP->framePort),
                         &commRect, &commRect, srcCopy, NULL);
            } else {
                BlitPixieRectDrawProc(gSpriteWorld->workFrameP, gSpriteWorld->windowFrameP,
                                      &commRect, &commRect);
            }
        }
        if (showFloatingMap >= 0) {
            CopyFloater(gSpriteWorld->workFrameP, gSpriteWorld->windowFrameP, &floatingMapRect);
            if (showFloatingMap == 0)
                showFloatingMap = -1;
        }
        if (escortMenuOnscreen >= 0) {
            CopyFloater(gSpriteWorld->workFrameP, gSpriteWorld->windowFrameP, &escortMenuRect);
            if (escortMenuOnscreen == 0)
                escortMenuOnscreen = -1;
        }
        UpdateParticlesInWindow(gSpriteWorld);
        for (i = 0; i < (doubleTime ? 2 : 1); i++)
            SetParticleScrollOffset((short)(shipData->pos.x - screenCenter.h),
                                    (short)(shipData->pos.y - screenCenter.v));
    }
#if TARGET_OS_MAC && NOVA_VER > 10010
    else {
        SWSetPortToWindow(gSpriteWorld);
        UpdateParticlesInWindow(gSpriteWorld);
        for (i = 0; i < (doubleTime ? 2 : 1); i++)
            SetParticleScrollOffset((short)(shipData->pos.x - screenCenter.h),
                                    (short)(shipData->pos.y - screenCenter.v));
        CopyBits(GetPortPixMapBits(gSpriteWorld->workFrameP->framePort),
                 GetPortPixMapBits(gSpriteWorld->windowFrameP->framePort),
                 &gSpriteWorld->workFrameP->frameRect,
                 &gSpriteWorld->windowFrameP->frameRect, srcCopy, NULL);
    }
#endif
}

#define kAnnounceFraction 0.25 /* of reinforceTime */

/* when reinforceTimer runs out: the fleet jumps in */
// FUNCTION: EVNOVA 0x0043a020
// MAC: _HandleReinforcements i386 0x00039048 ppc 0x0003f228
void HandleReinforcements(void)
{
    Str255 msg;
    Str255 govtName;
    short sys;

    sys = shipData[0].curSystem;
    if (systemData[sys].reinforceFleet != -1 && systemData[sys].reinforceTimer > 0.0F) {
        systemData[sys].reinforceTimer -= gSpeedMult;
        if (systemData[sys].reinforceTimer <= 0.0F) {
#if NOVA_VER > 10001
            HyperSpawnFleet(sys, systemData[sys].reinforceFleet, kAITypeInterceptor, 1);
#else
            HyperSpawnFleet(sys, systemData[sys].reinforceFleet, 1);
#endif
            systemData[sys].reinforceTimer = -1.0;
            systemData[sys].reinforceDaysLeft = systemData[sys].reinforceInterval;
            if (systemData[sys].reinforceDaysLeft < 1)
                systemData[sys].reinforceDaysLeft = 1;
        } else {
            if (systemData[sys].reinforceTimer
                    < systemData[sys].reinforceTime * kAnnounceFraction
                && systemData[sys].reinforceDaysLeft <= 0) {
                /* BUG: an independent fleet, govt -1, reads the name before the array */
                if (govtMediumNames[fleetData[systemData[sys].reinforceFleet].govt][0] != 0) {
                    strcpy((char *)msg, "");
                    StrcatIndCString((char *)msg, kGameStrList, kStrSensorsDetect);
                    strcat((char *)msg, " ");
                    pstrcpy(govtName, govtMediumNames[fleetData[systemData[sys].reinforceFleet].govt]);
                    PtoCstr(govtName);
                    strcat((char *)msg, (char *)govtName);
                    strcat((char *)msg, " ");
                    StrcatIndCString((char *)msg, kGameStrList, kStrReinforcementFleet);
                    CtoPstr((char *)msg);
                    PlaySound(beepSnd[kBeepMessage], 1, gSoundVolume, gSoundVolume);
                    DisplayComm((char *)msg, kCommFrames, 0, kCommTextSize, &rgbWhite, 0, 0);
                }
                systemData[sys].reinforceDaysLeft = systemData[sys].reinforceInterval;
                if (systemData[sys].reinforceDaysLeft < 1)
                    systemData[sys].reinforceDaysLeft = 1;
            }
        }
    }
}

#define kPDRangeSlack           1.5     /* times the weapon's range */

/* point defence weapons fire at shots, and at fighters */
// FUNCTION: EVNOVA 0x0043a310
// MAC: _HandleShipPointDefense i386 0x000392c4 ppc 0x0003f48c
void HandleShipPointDefense(ShipObj *ship)
{
    short i;
    short weap;
    short target;
    short angle;
    short targetIsShip;
    short bestAngle;
    int32_t dist;
    int32_t bestDist;
    int32_t range;
    short slot;
#if NOVA_VER > 10008
    Boolean fired;
#endif

    if (ship->jumpTimer > 0.0f)
        return;

    weap = -1;
    target = -1;
    targetIsShip = -1;
#if NOVA_VER > 10008
    fired = 0;
#endif
    for (i = 0; i < kMaxWeapTypes; i++) {
        if ((weaponStats[i].guidance == kGuidancePointDef
                    || weaponStats[i].guidance == kGuidancePDBeam)
                && ship->weap[i].count > 0
                && ship->weap[i].reloadTimer <= 0.0f
                && ((weaponStats[i].flags2 & kWeapFireWhileCloaked) != 0
                    || !ShipIsCloaked(ship))
                && WeaponHasAmmo(ship, i)) {
            weap = i;
            break;
        }
    }
    if (weap == -1)
        return;

    if (weaponStats[weap].guidance == kGuidancePointDef) {
#if NOVA_VER <= 10004
        range = weaponStats[weap].speed100 * weaponStats[weap].lifetime;
#else
        range = weaponStats[weap].totalRange;
#endif
        range *= kPDRangeSlack;
    } else {
        range = weaponStats[weap].beamLength;
    }
    range *= range;

    for (i = 0; i < kMaxShots; i++) {
        if (shotData[i].life > 0.0f
                && weaponStats[shotData[i].weapType].guidance == kGuidanceHoming
                && shotData[i].guidanceState == kShotStateNormal
#if NOVA_VER <= 10001 /* BUG: tests the fast-target flag, so kWeapNoPDTarget has no effect */
                && (weaponStats[shotData[i].weapType].flags & kWeapNoFastTargets) == 0
#else
                && (weaponStats[shotData[i].weapType].flags & kWeapNoPDTarget) == 0
#endif
                && (shotData[i].target == ship->index
                    || (ship->parentShip != -1
                        && ship->parentShip == shotData[i].target))) {
            dist = XYFloatSquaredDist(&shotData[i].pos, &ship->pos);
            if (dist > range)
                continue;
            if (dist < bestDist || target == -1) {
                angle = CalcInterceptAngle(&ship->pos, &shotData[i].pos);
                if (TurretBlindSpot(ship, angle, weap))
                    continue;
                bestDist = dist;
                bestAngle = angle;
                target = i;
                targetIsShip = 0;
            }
        }
    }

    if (target == -1) {
        for (i = 0; i < kMaxShips; i++) {
            if (i == ship->index)
                continue;
            if (shipData[i].active == 0)
                continue;
            if ((shipClass[shipData[i].type].flags2 & kShipPDTarget) == 0)
                continue;
            if (i == ship->parentShip)
                continue;
            if (IsDisabled(&shipData[i]))
                continue;
            if (!ShipVisibleToShip(&shipData[i], ship))
                continue;
            dist = XYFloatSquaredDist(&shipData[i].pos, &ship->pos);
            if (dist > range)
                continue;
            if (dist < bestDist || target == -1) {
#if NOVA_VER <= 10001 /* BUG: aims at shot i, not at ship i */
                angle = CalcInterceptAngle(&ship->pos, &shotData[i].pos);
#else
                angle = CalcInterceptAngle(&ship->pos, &shipData[i].pos);
#endif
                if (TurretBlindSpot(ship, angle, weap))
                    continue;
                if ((i == 0 && ExtendedIsThreatToPlayer(ship))
                        || (i != 0
                            && (IsShipFightingMe(&shipData[i], ship)
                                || (ship->parentShip != -1
                                    && IsShipFightingMe(&shipData[i], &shipData[ship->parentShip]))))) {
                    bestDist = dist;
                    bestAngle = angle;
                    target = i;
                    targetIsShip = 1;
                }
            }
        }
    }
    if (target == -1)
        return;

    if (weaponStats[weap].guidance == kGuidancePointDef) {
        i = SpawnShot(ship->index, -1, weap, 0);
        if (i != -1) {
            shotData[i].pos.x = ship->pos.x;
            shotData[i].pos.y = ship->pos.y;
            shotData[i].vel.x = ship->vel.x;
            shotData[i].vel.y = ship->vel.y;
            ModifyShotStartPosition(ship, &shotData[i].pos, weap, &shotData[target].pos);
            if (targetIsShip == 0)
                shotData[i].angle = CalcInterceptAngle(&shotData[i].pos, &shotData[target].pos);
            else if (targetIsShip == 1)
                shotData[i].angle = CalcLeadAngle(ship, &shipData[target], weap, &shotData[i].pos);
#if NOVA_VER > 10000
            if (weaponStats[weap].inaccuracy > 0)
                shotData[i].angle += Rand(weaponStats[weap].inaccuracy * 2)
                        - weaponStats[weap].inaccuracy;
            if (shotData[i].angle < 0.0f)
                shotData[i].angle += kFullCircleF;
            if (shotData[i].angle >= kFullCircleF)
                shotData[i].angle -= kFullCircleF;
#endif
            Accel(shotData[i].angle, weaponStats[weap].speed100, &shotData[i].vel);
#if NOVA_VER <= 10008
            ship->weap[weap].reloadTimer += weaponStats[weap].reload / (float)ship->weap[weap].count;
            if (weaponStats[weap].recoil > 0) {
                AdjustedAccel((short)(ship->heading + kHalfTurn) % kFullCircle, (float)weaponStats[weap].recoil
                                  / (float)shipClass[ship->type].mass,
                              &ship->vel,
                              shipClass[ship->type].maxSpeed);
            }
#else
            fired = 1;
#endif
            if (targetIsShip == 1)
                PutSpriteInLayer(shotData[i].sprite, shotLayer);
        }
    } else {
        if (targetIsShip == 0)
            SpawnBeam(ship->index, target, weap, bestAngle, -1, 1);
        else
            SpawnBeam(ship->index, target, weap, bestAngle, -1, -1);
#if NOVA_VER > 10008
        fired = 1;
#endif
    }

#if NOVA_VER <= 10008
    { /* BUG: a beam sets no reload, and a shot that found no slot still uses ammunition */
#else
    if (fired) {
        ship->weap[weap].reloadTimer += weaponStats[weap].reload / (float)ship->weap[weap].count;
#endif
        if (weaponStats[weap].sound >= 0) {
            if ((weaponStats[weap].flags & kWeapLoopSound) != 0) {
                if (!ST_IsSoundPlaying(shotSnd[weaponStats[weap].sound]))
                    PlaySoundDistance(-1, shotSnd[weaponStats[weap].sound], 3,
                                    &ship->pos, &shipData->pos);
            } else {
                PlaySoundDistance(-1, shotSnd[weaponStats[weap].sound], 3, &ship->pos, &shipData->pos);
            }
        }

        if (weaponStats[weap].ammoType != -1) {
            if (weaponStats[weap].ammoType >= 0) {
                if ((weaponStats[weap].flags3 & kWeapAmmoAtBurstEnd) == 0) {
                    if (ship->index == 0) {
                        if (weaponStats[weap].ammoType >= 0
                                && weaponStats[weap].ammoType < kMaxWeapTypes)
                            slot = weaponStats[weap].ammoType;
                        else
                            slot = -1;
                    } else {
                        slot = weap;
                    }
                    if (slot != -1) {
                        ship->weap[slot].ammo--;
                        if (ship->weap[slot].ammo < 0)
                            ship->weap[slot].ammo = 0;
                    }
                    statusRedraw[kRedrawWeap] = 1;
                }
            } else if (weaponStats[weap].ammoType <= -kWeapAmmoFuelBase) {
                ship->fuel -= (abs(weaponStats[weap].ammoType) - kWeapAmmoFuelBase) * kFuelPerAmmoUnit;
                if (ship->fuel < 0.0f)
                    ship->fuel = 0.0f;
                if (ship->index == 0)
                    statusRedraw[kRedrawFuel] = 1;
            }
        }

        if (weaponStats[weap].burstCount > 0) {
            ship->weap[weap].burstCount++;
            if (ship->weap[weap].burstCount
#if NOVA_VER <= 10000
                    >= weaponStats[weap].burstCount) {
#else
                    >= WeaponBurstInterval(weap, ship->weap[weap].count)) {
#endif
                ship->weap[weap].burstCount = 0;
                ship->weap[weap].reloadTimer = weaponStats[weap].burstReload;
                if ((weaponStats[weap].flags3 & kWeapAmmoAtBurstEnd) != 0
                        && (weaponStats[weap].ammoType >= 0
                            && weaponStats[weap].ammoType < kMaxWeapTypes)) {
                    if (ship->index == 0) {
                        ship->weap[weaponStats[weap].ammoType].ammo--;
                        statusRedraw[kRedrawWeap] = 1;
                    } else {
                        ship->weap[weap].ammo--;
                    }
                }
            }
        }
    }
}

/* stellars that attract ships */
// FUNCTION: EVNOVA 0x0043adb0
// MAC: _HandleGravity i386 0x00039bc3 ppc 0x0003fe94
void HandleGravity(void)
{
    short i;
    short j;
    short stellar;
    FloatPoint target;

    for (i = 0; i < kNavSlots; i++) {
        if (systemData[shipData[0].curSystem].navDefault[i] == -1)
            continue;
        stellar = systemData[shipData[0].curSystem].navDefault[i];
        if (stellarData[stellar].gravity == 0)
            continue;
        gravitySourcesPresent = 1;
        target.x = stellarData[stellar].pos.h;
        target.y = stellarData[stellar].pos.v;
        for (j = 0; j < kMaxShips; j++) {
            if (shipData[j].active == 0)
                continue;
            if (ShipResistsGravity(&shipData[j]))
                continue;
            ApplyGravity(&shipData[j].pos, &target,
                         stellarData[stellar].gravity * gSpeedMult,
                         &shipData[j].vel);
        }
    }
}

/* stellars that destroy what touches them */
// FUNCTION: EVNOVA 0x0043aed0
// MAC: _HandleDeadlyStellars i386 0x00039ccd ppc 0x00040058
void HandleDeadlyStellars(void)
{
    short i;
    short j;
    short stellar;

    for (i = 0; i < kNavSlots; i++) {
        if (systemData[shipData[0].curSystem].navDefault[i] == -1)
            continue;
        stellar = systemData[shipData[0].curSystem].navDefault[i];
        if (stellarData[stellar].sprite == NULL)
            continue;
        if ((stellarData[stellar].flags2 & kSpobDeadly) == 0)
            continue;
        for (j = 0; j < kMaxShips; j++) {
            if (shipData[j].active == 0)
                continue;
            if (IsDying(&shipData[j]))
                continue;
            if (ShipResistsDeadlyStellars(&shipData[j]))
                continue;
            if (!SWRLECollision(stellarData[stellar].sprite, shipData[j].sprite))
                continue;
            shipData[j].active = 0;
            shipData[j].armor = -1000.0f;
            shipData[j].deathTimer = 0;
            if (shipData[0].targetShip == j) {
                shipData[0].targetShip = -1;
                statusRedraw[kRedrawTarg] = 1;
            }
            CreateExplosion(shipData[j].pos, shipClass[shipData[j].type].explode2, 0, 1);
        }
    }
}

// FUNCTION: EVNOVA 0x0043b020
// MAC: _AdjustInertialessShipVelocity i386 0x0003349c ppc 0x00038e10
void AdjustInertialessShipVelocity(ShipObj *ship)
{
    FloatPoint vel;
    float limit;

    vel.x = ship->vel.x;
    vel.y = ship->vel.y;
    ship->vel.x = ship->vel.y = 0.0f;
    Accel(ship->heading, ship->inertialessSpeed, &ship->vel);
    limit = ShipAccelRate(ship) * 4.0f * gSpeedMult;
    if (vel.x <= ship->vel.x - limit)
        vel.x += limit;
    else if (vel.x >= ship->vel.x + limit)
        vel.x -= limit;
    else
        vel.x = ship->vel.x;
    if (vel.y <= ship->vel.y - limit)
        vel.y += limit;
    else if (vel.y >= ship->vel.y + limit)
        vel.y -= limit;
    else
        vel.y = ship->vel.y;
    ship->vel.x = vel.x;
    ship->vel.y = vel.y;
}

#define kPodFadeLife 32.0f

// FUNCTION: EVNOVA 0x0043b170
// MAC: _HandleEscapePods i386 0x00039e48 ppc 0x00040204
void HandleEscapePods(void)
{
    short i;
    short xSize;
    short ySize;

    for (i = 0; i < kMaxPods; i++) {
        if (podData[i].life >= 0.0f) {
            if (killShots != 0)
                podData[i].life = -1.0f;
            podData[i].pos.x += podData[i].vel.x * gSpeedMult;
            podData[i].pos.y += podData[i].vel.y * gSpeedMult;
            xSize = GetSpriteXSize(podData[i].sprite);
            ySize = GetSpriteYSize(podData[i].sprite);
            SWSetSpriteLocation(podData[i].sprite, ((short)(podData[i].pos.x - shipData->pos.x)
                        + screenCenter.h - xSize / 2),
                ((short)(podData[i].pos.y - shipData->pos.y)
                        + screenCenter.v - ySize / 2));
            podData[i].sprite->translucency = 0;
            HandleSpriteMurkiness(podData[i].pos.x, podData[i].pos.y, podData[i].sprite);
            podData[i].life -= gSpeedMult;
            if (podData[i].life >= kPodFadeLife) {
                podData[i].sprite->translucency = 0;
            } else {
                if (podData[i].life > 0.0f)
                    podData[i].sprite->translucency = kPodFadeLife - podData[i].life;
                else
                    SWSetSpriteVisible(podData[i].sprite, 0);
            }
        } else {
            SWSetSpriteVisible(podData[i].sprite, 0);
        }
    }
}
