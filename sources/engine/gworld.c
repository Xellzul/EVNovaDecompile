/* GWorldContainer: an offscreen picture to draw into */
#include <stddef.h>
#include "macport.h"
#include "render.h"
#include "ce.h"

static CGrafPtr savedPort;
static GDHandle savedDevice;

// FUNCTION: EVNOVA 0x0046f740
void CreateGWorldContainer(GWorldContainer *gwc, GDHandle device, short depth, Rect *bounds)
{
    if (gwc != NULL) {
        RGBColor fore = { 0, 0, 0 };
        RGBColor back = { 0xffff, 0xffff, 0xffff };
        short useDepth;

        GetPort(&savedPort);
        if (depth < 8) /* takes 0 and the negatives too: the next two are unreachable */
            useDepth = 16;
        else if (depth == 0)
            useDepth = 16;
        else if (depth <= 0)
            useDepth = 8;
        else
            useDepth = depth;
        if (CE_NewGWorld(&gwc->world, useDepth, bounds, 0) != 0) { /* F11.01 */
            gwc->world = NULL;
            return;
        }
        gwc->bounds = *bounds;
        SetPort(gwc->world);
        RGBForeColor(&fore);
        BackColor(&back);
        TextFont(smallTextFont);
        TextFace(0);
        TextSize(smallTextSize);
        SetPort(savedPort);
    }
}

// FUNCTION: EVNOVA 0x0046f850
void CreateGWorldContainerFromPictResource(GWorldContainer *gwc, GDHandle device,
                                           short depth, short picID)
{
    PicHandle pic;
    Rect bounds;

    pic = GetPicture(picID);
    if (pic != NULL) {
        QDGetPictureBounds(pic, &bounds);
        OffsetRect(&bounds, -bounds.left, -bounds.top);
        CreateGWorldContainer(gwc, device, depth, &bounds);
        SetGWorldContainer(gwc);
        DrawPicHandle(pic, &gwc->bounds);
        UnsetGWorldContainer(gwc);
        QDReleaseResource(pic);
    } else {
        gwc->world = NULL;
    }
}

// FUNCTION: EVNOVA 0x0046f8e0
void SetGWorldContainer(GWorldContainer *gwc)
{
    GetPort(&savedPort);
    savedDevice = GetGWorldDevice(savedPort);
    if (gwc->world != NULL)
        SetPort(gwc->world);
}

// FUNCTION: EVNOVA 0x0046f910
void UnsetGWorldContainer(GWorldContainer *gwc)
{
    SetPort(savedPort);
}

// FUNCTION: EVNOVA 0x0046f920
void DisposeGWorldContainer(GWorldContainer *gwc)
{
    if (gwc->world != NULL) {
        DisposeGWorld(gwc->world);
    }
}

// FUNCTION: EVNOVA 0x0046f940
PixMapPtr GetGWCPixMap(GWorldContainer *gwc)
{
    if (gwc != NULL && gwc->world != NULL)
        return GetCWindowPixMap(gwc->world);
    return 0;
}
