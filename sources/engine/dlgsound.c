/* the main screen's sounds, logo and button animations */
#include "gametypes.h"

#include <stddef.h>

#include "macport.h"
#include "burger.h"
#include "render.h"
#include "game.h"
#include "gameutil.h"
#include "sound.h"
#include "crashlog.h"
#include "dialogs.h"

#define kLogoSpinID     606
#define kSlideSpinBase  608

// FUNCTION: EVNOVA 0x0048bbb0
void DisposeMainScreenSounds(void)
{
    short i;

    for (i = 0; i < kMainScreenSounds; i++) {
        if (mainScreenSnd[i] != NULL) {
            while (ST_IsSoundPlaying(mainScreenSnd[i]) != 0)
                BusyIdle();
            ST_HaltSound(mainScreenSnd[i]);
            ST_DisposeSound(mainScreenSnd[i]);
            mainScreenSnd[i] = NULL;
        }
    }
}

// FUNCTION: EVNOVA 0x0048bc20
void PlayMainScreenClickSound(void)
{
    PlaySound(mainScreenSnd[kButtonDownSnd], 10, gSoundVolume, gSoundVolume);
    while (ST_IsSoundPlaying(mainScreenSnd[kButtonDownSnd]) != 0)
        BusyIdle();
    PlaySound(mainScreenSnd[kButtonUpSnd], 10, gSoundVolume, gSoundVolume);
}

// FUNCTION: EVNOVA 0x0048bc90
void LoadMainScreenAnim(void)
{
    short spriteID;
    short xTiles;
    short i;

    if (GetSpriteInfo(kLogoSpinID, &spriteID, NULL, &logoFrameSize.width, &logoFrameSize.height,
                      &xTiles, &logoFrameCount)) {
        if (xTiles != 1)
            crashlog("warning: logo animation image has wrong dimensions");
        CreateGWorldContainerFromPictResource(&logoPort, GetMainDevice(), 0, spriteID);
    }

    for (i = 0; i < kMainSlides; i++) {
        if (GetSpriteInfo(kSlideSpinBase + i, &spriteID, NULL, &slideFrameSize[i].width, &slideFrameSize[i].height,
                          &xTiles, &slideFrameCount[i])) {
            if (xTiles != 1)
                crashlog("warning: button slide animation image has wrong dimensions");
            CreateGWorldContainerFromPictResource(&slidePort[i], GetMainDevice(), 0, spriteID);
        }
        if (inBackground) {
            slideIndex[i] = slideFrameCount[i];
        } else if (i == 0) {
            slideIndex[i] = -1;
        } else {
            slideIndex[i] = slideIndex[i - 1] - slideFrameCount[i - 1] * 0.5;
        }
    }

    if (inBackground) {
        if (menuRolloverSprite != NULL)
            rolloverIndex = menuRolloverSprite->numFrames - 1;
        else
            rolloverIndex = 0;
        rolloverAlpha = kHiliteFull;
    } else {
        rolloverAlpha = 0;
    }

    logoDestRect.left = menuTopCorner.h + logoDestPoint.h;
    logoDestRect.top = menuTopCorner.v + logoDestPoint.v;
    rolloverDestRect.left = menuTopCorner.h + rolloverDestPoint.h;
    rolloverDestRect.top = menuTopCorner.v + rolloverDestPoint.v;
    for (i = 0; i < kMainSlides; i++) {
        slideDestRect[i].left = menuTopCorner.h + slideDestPoint[i].h;
        slideDestRect[i].top = menuTopCorner.v + slideDestPoint[i].v;
    }

    lastLogoAnimTime = lastSlideAnimTime = ReadTick();
    lastRolloverAnimTime = 0;
}

// FUNCTION: EVNOVA 0x0048bf40
void DisposeMainScreenAnim(void)
{
    short i;

    if (logoPort.world != NULL) {
        DisposeGWorldContainer(&logoPort);
        logoPort.world = NULL;
    }
    for (i = 0; i < kMainSlides; i++) {
        if (slidePort[i].world) {
            DisposeGWorldContainer(&slidePort[i]);
            slidePort[i].world = NULL;
        }
    }
}

// FUNCTION: EVNOVA 0x0048bfb0
void MainScreenAnimIdle(void)
{
    short i;
    short oldFrame;

    if (!inBackground) {
        if (TicksReached(lastLogoAnimTime, 5)) {
            lastLogoAnimTime = ReadTick();
            oldFrame = logoIndex;
            do {
                logoIndex = Rand(logoFrameCount);
            } while (logoIndex == oldFrame);
        }
    }

    if (!inBackground) {
        if (TicksReached(lastSlideAnimTime, 1)) {
            lastSlideAnimTime = ReadTick();
            for (i = 0; i < kMainSlides; i++) {
                if (slideIndex[i] < slideFrameCount[i]) {
                    if (slideIndex[i] == 0)
                        PlaySound(mainScreenSnd[kSlideStartSnd], 50, gSoundVolume, gSoundVolume);
                    slideIndex[i]++;
                    if (slideIndex[i] == slideFrameCount[i]) {
                        PlaySound(mainScreenSnd[kSlideEndSnd], 50, gSoundVolume, gSoundVolume);
                        if (i == kMainSlides - 1)
                            MainScreenUpdate(kUpdateWindow);
                    }
                }
            }
        }
    }

    MainScreenRolloverIdle();
    MainScreenAnimDraw();
    MainScreenUpdate(kUpdateSlides);

    SetPortWindowPort(gWind);
    RGBForeColor(blackColor);
    CopyBits(GetGWCPixMap(&loadPort), GetPortBitMapForCopyBits(GetCWindowGrafPort(gWind)),
             &logoDestRect, &logoDestRect, srcCopy, NULL);

    CopyBits(GetPortBitMapForCopyBits(gSpriteWorld->workFrameP->framePort),
             GetPortBitMapForCopyBits(GetCWindowGrafPort(gWind)),
             &rolloverDestRect, &rolloverDestRect, srcCopy, NULL);

    for (i = 0; i < kMainSlides; i++) {
        if (slidePort[i].world != NULL && slideIndex[i] < kAnimDone) {
            CopyBits(GetPortBitMapForCopyBits(gSpriteWorld->workFrameP->framePort),
                     GetPortBitMapForCopyBits(GetCWindowGrafPort(gWind)),
                     &slideDestRect[i], &slideDestRect[i], srcCopy, NULL);
            if (slideIndex[i] >= slideFrameCount[i])
                slideIndex[i] = kAnimDone;
        }
    }

    ScreenEndScene();
}
