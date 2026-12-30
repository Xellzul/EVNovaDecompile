/* the pictures that introduce a scenario, and the main screen's entrance */
#include "dialogs.h"
#include "sound.h"
#include "stellar.h"
#include "gameutil.h"
#include "player.h"
#include "render.h"
#include "game.h"

#define kIntroPictSndID       30003
#define kFirstMainScreenSound 600

// FUNCTION: EVNOVA 0x0048adc0
void ShowIntroScreen(void)
{
    int32_t startTick;
    short i;
    Boolean pictSkipped;
    Boolean hit;
    PicHandle picHandle;
    SoundRef snd;
    Rect rect;
    Point pt;

    HandleIntroMusic(1);
    FadeScreenOut();

    pictSkipped = 0;
    if (KeyCheck(keyPrefs.pause))
        pictSkipped = 1;

    if (!settings.windowed)
        HideTheCursor();

    for (i = 0; i < kIntroSlides; i++) {
        if (introPictID[i] > 0)
            picHandle = GetPicture(introPictID[i]);
        else
            picHandle = NULL;

        SetGWorldContainer(&loadPort);
        RGBForeColor(blackColor);
        PaintRect(&loadPort.bounds);

        rect = loadPort.bounds;

        if (picHandle != NULL) {
            CenterPict(picHandle, &rect);
            DrawPicHandle(picHandle, &rect);
            QDReleaseResource(picHandle);
        }

        UnsetGWorldContainer(&loadPort);

        SWSetPortToWindow(gSpriteWorld);
        RGBForeColor(blackColor);
        PaintRect(GetCWindowPortRect(gWind));
        CopyBits(GetGWCPixMap(&loadPort),
                 GetPortBitMapForCopyBits(GetCWindowGrafPort(gWind)), &rect, &rect, srcCopy, NULL);
        ScreenEndScene();

        SWSetPortToWindow(gSpriteWorld);

        if (introPictID[i] > 0) {
            snd = NULL;
            snd = ST_LoadSndResource(kIntroPictSndID);
            if (snd != NULL) {
                PlaySound(snd, 10, gSoundVolume, gSoundVolume);
            }

            HandleIntroMusic(1);
            FadeScreenIn();

            while (Button() || KeyCheck(SC_RETURN) || KeyCheck(SC_SPACE) || KeyCheck(keyPrefs.pause)) {
                BusyIdle();
                HandleIntroMusic(0);
            }

            hit = 0;
            startTick = ReadTick();

            while (ReadTick() - startTick < introPictDelay[i] * kTicksPerSecond
                   && !hit && !KeyCheck(SC_RETURN) && !KeyCheck(SC_SPACE) && !pictSkipped) {
                BusyIdle();
                HandleIntroMusic(0);
                if (Button()) {
                    CopyRect(&rect, GetCWindowPortRect(gWind));
                    GetGlobalMouse(&pt);
                    if (PtInRectPoint(pt, &rect)) {
                        hit = 1;
                    } else {
                        while (Button()) {
                            BusyIdle();
                            HandleIntroMusic(0);
                            if (ReadTick() - startTick > introPictDelay[i] * kTicksPerSecond)
                                break;
                            if (KeyCheck(SC_RETURN) || KeyCheck(SC_SPACE))
                                break;
                            if (KeyCheck(keyPrefs.pause)) {
                                pictSkipped = 1;
                                break;
                            }
                        }
                    }
                }
                if (KeyCheck(keyPrefs.pause))
                    pictSkipped = 1;
            }

            if (snd != NULL) {
                ST_HaltSound(snd);
                ST_DisposeSound(snd);
            }

            HandleIntroMusic(1);
            FadeScreenOut();

            if (pictSkipped)
                break;
        }
    }

    HandleIntroMusic(1);
    if (!pictSkipped) {
        StopIntroMusic(1);
        if (introTextID != -1) {
            ShowTheCursor();
            showingIntroText = 1;
            LoadDescription(briefingTextPtr, introTextID);
            MungeBriefing(0, -1);
            strcpy(textShowString, briefingTextPtr);
            ShowTextDialog(0, 0, 1);
            showingIntroText = 0;
        }
    }

    FlushInput();
    RGBForeColor(blackColor);
    SWSetPortToWindow(gSpriteWorld);
    RGBForeColor(blackColor);
}

// FUNCTION: EVNOVA 0x0048b230
void MainScreenAppearStart(void)
{
    MainScreenAnimDraw();
    MainScreenUpdate(kUpdateWindow);
    HandleIntroMusic(1);
    FadeScreenIn();
}

// FUNCTION: EVNOVA 0x0048b250
void MainScreenAppear(void)
{
    short i;

    for (i = 0; i < kMainScreenSounds; i++)
        mainScreenSnd[i] = ST_LoadSndResource(i + kFirstMainScreenSound);
}
