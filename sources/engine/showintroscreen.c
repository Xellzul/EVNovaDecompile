// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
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
// MAC: _ShowIntroScreen i386 0x00016cf1 ppc 0x0001a9bc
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

#if NOVA_VER <= 10010
    HandleIntroMusic(1);
#endif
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
        ForeColor(blackColor);
        PaintRect(&loadPort.bounds);

        rect = loadPort.bounds;

        if (picHandle != NULL) {
            CenterPict(picHandle, &rect);
            DrawPicHandle(picHandle, &rect);
#if TARGET_OS_MAC
            HPurge((Handle)picHandle);
#endif
            QDReleaseResource(picHandle);
        }

        UnsetGWorldContainer(&loadPort);

        SWSetPortToWindow(gSpriteWorld);
        ForeColor(blackColor);
        PaintRect(GetCWindowPortRect((WindowRef)gWind));
        CopyBits(GWorldContainerBits(&loadPort),
                 GetPortBitMapForCopyBits(GetCWindowGrafPort((WindowRef)gWind)), &rect, &rect, srcCopy, NULL);
        QDFlushPortBuffer(GetWindowPort(gWind), NULL);

        SWSetPortToWindow(gSpriteWorld);

        if (introPictID[i] > 0) {
            snd = NULL;
            snd = ST_LoadSndResource(kIntroPictSndID);
            if (snd != NULL) {
#if NOVA_VER > 10010
                CancelMusicThread();
#endif
                PlaySound(snd, 10, gSoundVolume, gSoundVolume);
            }

#if NOVA_VER <= 10010
            HandleIntroMusic(1);
#endif
            FadeScreenIn();

            while (Button() || KeyCheck(SC_RETURN) || KeyCheck(SC_SPACE) || KeyCheck(keyPrefs.pause)) {
                BusyIdle();
#if NOVA_VER <= 10010
                HandleIntroMusic(0);
#endif
            }

            hit = 0;
            startTick = ReadTick();

            while (ReadTick() - startTick < introPictDelay[i] * kTicksPerSecond
                   && !hit && !KeyCheck(SC_RETURN) && !KeyCheck(SC_SPACE) && !pictSkipped) {
                BusyIdle();
#if NOVA_VER <= 10010
                HandleIntroMusic(0);
#endif
                if (Button()) {
                    CopyRect(&rect, GetCWindowPortRect((WindowRef)gWind));
#if TARGET_API_MAC_CARBON
                    SectRect(&rect, &screenMinusDockRect, &rect);
#endif
                    GetGlobalMouse(&pt);
                    if (PtInRectPoint(pt, &rect)) {
                        hit = 1;
                    } else {
                        while (Button()) {
                            BusyIdle();
#if NOVA_VER <= 10010
                            HandleIntroMusic(0);
#endif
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

#if NOVA_VER <= 10010
            HandleIntroMusic(1);
#endif
            FadeScreenOut();

            if (pictSkipped)
                break;
        }
    }

#if NOVA_VER <= 10010
    HandleIntroMusic(1);
#endif
    if (!pictSkipped) {
#if NOVA_VER > 10010
        CancelMusicThread();
#else
        StopIntroMusic(1);
#endif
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
    ForeColor(blackColor);
    SWSetPortToWindow(gSpriteWorld);
    ForeColor(blackColor);
}

// FUNCTION: EVNOVA 0x0048b230
// MAC: _MainScreenAppearStart i386 0x00018af1 ppc 0x0001c6f4
void MainScreenAppearStart(void)
{
    MainScreenAnimDraw();
    MainScreenUpdate(kUpdateWindow);
#if NOVA_VER <= 10010
    HandleIntroMusic(1);
    FadeScreenIn();
#endif
}

// FUNCTION: EVNOVA 0x0048b250
// MAC: _MainScreenAppear i386 0x00016c7e ppc 0x0001a910
void MainScreenAppear(void)
{
    short i;

    for (i = 0; i < kMainScreenSounds; i++)
        mainScreenSnd[i] = ST_LoadSndResource(i + kFirstMainScreenSound);
}
