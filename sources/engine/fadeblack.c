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
void ShowSplashScreen(void)
{
    PicHandle pic;
    Rect box;

    pic = GetPicture(kSplashPictID);
    SetGWorldContainer(&loadPort);
    RGBForeColor(blackColor);
    PaintRect(&loadPort.bounds);
    box = loadPort.bounds;
    if (pic != 0) {
        CenterPict(pic, &box);
        DrawPicHandle(pic, &box);
        QDReleaseResource(pic);
    }
    UnsetGWorldContainer(&loadPort);
    SWSetPortToWindow(gSpriteWorld);
    RGBForeColor(blackColor);
    PaintRect(GetCWindowPortRect(gWind));
    CopyBits(GetGWCPixMap(&loadPort),
             GetPortBitMapForCopyBits(GetCWindowGrafPort(gWind)),
             &loadPort.bounds, GetCWindowPortRect(gWind), 0, 0);
    ScreenEndScene();
}

// FUNCTION: EVNOVA 0x004ab070
void ShowAmbrosiaLogo(void)
{
    PicHandle pic;
    Rect box;

    pic = GetPicture(kAmbrosiaLogoPictID);
    SetGWorldContainer(&loadPort);
    box = loadPort.bounds;
    CenterPict(pic, &box);
    RGBForeColor(blackColor);
    PaintRect(&loadPort.bounds);
    DrawPicHandle(pic, &box);
    UnsetGWorldContainer(&loadPort);
    SWSetPortToWindow(gSpriteWorld);
    CopyRect(&box, GetCWindowPortRect(gWind));
    CenterPict(pic, &box);
    RGBForeColor(blackColor);
    PaintRect(GetCWindowPortRect(gWind));
    DrawPicHandle(pic, &box);
    if (pic != 0)
        QDReleaseResource(pic);
    FadeScreenIn();
}

// FUNCTION: EVNOVA 0x004ab180
void HideAmbrosiaLogo(void)
{
    FadeScreenOut();
    RGBForeColor(blackColor);
    PaintRect(GetCWindowPortRect(gWind));
}
