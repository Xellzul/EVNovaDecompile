// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* the two startup screens */
#include "macport.h"
#include "gameutil.h"
#include "render.h"
#include "stellar.h"
#include "dialogs.h"
#include "game.h"

#define kSplashPictID       131
#define kAmbrosiaLogoPictID 8100

// FUNCTION: EVNOVA 0x004aaf60
// MAC: _ShowSplashScreen i386 0x00060e68 ppc 0x00068bfc
void ShowSplashScreen(void)
{
    PicHandle pic;
    Rect box;

    pic = GetPicture(kSplashPictID);
    SetGWorldContainer(&loadPort);
    ForeColor(blackColor);
    PaintRect(&loadPort.bounds);
    box = loadPort.bounds;
    if (pic != 0) {
        CenterPict(pic, &box);
        DrawPicHandle(pic, &box);
#if TARGET_OS_MAC
        HPurge((Handle)pic);
#endif
        QDReleaseResource(pic);
    }
    UnsetGWorldContainer(&loadPort);
    SWSetPortToWindow(gSpriteWorld);
    ForeColor(blackColor);
    PaintRect(GetCWindowPortRect((WindowRef)gWind));
    CopyBits(GWorldContainerBits(&loadPort),
             GetPortBitMapForCopyBits(GetCWindowGrafPort((WindowRef)gWind)),
#if TARGET_OS_MAC || NOVA_VER <= 10006
             &loadPort.bounds, GetCWindowPortRect((WindowRef)gWind), srcCopy, NULL);
#else
             &loadPort.bounds, GetCWindowPortRect(gWind), 0, 0);
#endif
#if !TARGET_OS_MAC
    ScreenEndScene();
#endif
}

#if TARGET_OS_MAC
/* unused */
// MAC: _HideSplashScreen i386 0x00060f76 ppc 0x00068d04
void HideSplashScreen(void)
{
    SWSetPortToWindow(gSpriteWorld);
    ForeColor(blackColor);
    PaintRect(GetCWindowPortRect((WindowRef)gWind));
}
#endif

// FUNCTION: EVNOVA 0x004ab070
// MAC: _ShowAmbrosiaLogo i386 0x00060fb0 ppc 0x00068d54
void ShowAmbrosiaLogo(void)
{
    PicHandle pic;
    Rect box;

    pic = GetPicture(kAmbrosiaLogoPictID);
    SetGWorldContainer(&loadPort);
    box = loadPort.bounds;
    CenterPict(pic, &box);
    ForeColor(blackColor);
    PaintRect(&loadPort.bounds);
    DrawPicHandle(pic, &box);
    UnsetGWorldContainer(&loadPort);
    SWSetPortToWindow(gSpriteWorld);
    CopyRect(&box, GetCWindowPortRect((WindowRef)gWind));
    CenterPict(pic, &box);
    ForeColor(blackColor);
    PaintRect(GetCWindowPortRect((WindowRef)gWind));
    DrawPicHandle(pic, &box);
    if (pic != 0)
        QDReleaseResource(pic);
#if NOVA_VER <= 10010
    FadeScreenIn();
#endif
}

// FUNCTION: EVNOVA 0x004ab180
// MAC: _HideAmbrosiaLogo i386 0x0006108f ppc 0x00068e40
void HideAmbrosiaLogo(void)
{
#if NOVA_VER <= 10010
    FadeScreenOut();
#endif
    ForeColor(blackColor);
    PaintRect(GetCWindowPortRect((WindowRef)gWind));
}
