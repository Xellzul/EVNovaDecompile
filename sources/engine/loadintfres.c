// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* the interface resource: the looks of the status bar for the player's government */
#include <stddef.h>
#include <string.h>

#include "macport.h"
#include "shipobj.h"
#include "resources.h"
#include "gameconst.h"
#include "render.h"
#include "burger.h"
#include "cefix.h"

#define SetStatusColor(i, color) \
    { \
        statusColor[i].blue = ((color) & 0xff) * 256; \
        statusColor[i].green = ((color) >> 8 & 0xff) * 256; \
        statusColor[i].red = ((color) >> 16 & 0xff) * 256; \
    }

// FUNCTION: EVNOVA 0x004cda50
// MAC: _LoadIntfResource i386 0x000735f2 ppc 0x0007c470
void LoadIntfResource(void)
{
    short id;
    short picID;
    PicHandle pict;
    Rect pictRect;
    char fontName[256];

    id = kFirstResourceID;
    if (shipData->type >= 0 && shipData->type < kMaxShipTypes) {
        if (shipClass[shipData->type].inherentGovtB != -1) {
            if (govtData[shipClass[shipData->type].inherentGovtB].interfaceID >= kFirstResourceID)
                id = govtData[shipClass[shipData->type].inherentGovtB].interfaceID;
        } else if (shipClass[shipData->type].inherentGovt != -1) {
            if (govtData[shipClass[shipData->type].inherentGovt].interfaceID >= kFirstResourceID)
                id = govtData[shipClass[shipData->type].inherentGovt].interfaceID;
        }
    }
    if (id != lastIntfResourceID) {
        intfFileHand = (IntfRes **)GetResource(kIntfType, id);
        if (intfFileHand != NULL) {
            LockAHandle((Handle)intfFileHand);

            SetStatusColor(kBrightTextColor, (*intfFileHand)->brightText);
            SetStatusColor(kDimTextColor, (*intfFileHand)->dimText);
            SetStatusColor(kBrightRadarColor, (*intfFileHand)->brightRadar);
            SetStatusColor(kDimRadarColor, (*intfFileHand)->dimRadar);
            SetStatusColor(kShieldColor, (*intfFileHand)->shieldColor);
            SetStatusColor(kArmorColor, (*intfFileHand)->armorColor);
            SetStatusColor(kFuelFullColor, (*intfFileHand)->fuelFull);
            SetStatusColor(kFuelPartialColor, (*intfFileHand)->fuelPartial);

            statusOffRect[kRadarRect] = (*intfFileHand)->radarArea;
            statusOffRect[kShieldRect] = (*intfFileHand)->shieldArea;
            statusOffRect[kArmorRect] = (*intfFileHand)->armorArea;
            statusOffRect[kFuelRect] = (*intfFileHand)->fuelArea;
            statusOffRect[kNavRect] = (*intfFileHand)->navArea;
            statusOffRect[kWeapRect] = (*intfFileHand)->weapArea;
            statusOffRect[kTargRect] = (*intfFileHand)->targArea;
            statusOffRect[kCargoRect] = (*intfFileHand)->cargoArea;

            strcpy(fontName, (*intfFileHand)->statusFont);
            CtoPstr(fontName);
            GetFNum((StringPtr)fontName, &statusFontID);

            statusFontSize[0] = (*intfFileHand)->statFontSize[0];
            statusFontSize[1] = (*intfFileHand)->statFontSize[1];

            picID = (*intfFileHand)->statusBkgnd;
            if (picID < kFirstResourceID)
                picID = kFirstResourceID;

#ifdef CEFIX /* F12.84 */
            CE_ScaleStatusRects();
#endif
#if TARGET_OS_MAC
            HUnlock((Handle)intfFileHand);
            HPurge((Handle)intfFileHand);
#else
            UnlockAHandle((Handle)intfFileHand);
#endif
            ReleaseResource((Handle)intfFileHand);
        } else {
            picID = kFirstResourceID;
        }

        pict = GetPicture(picID);
        if (pict != NULL) {
            SetGWorldContainer(&statusOffPort);
#if TARGET_OS_MAC
            ForeColor(blackColor);
#else
            RGBForeColor(&rgbBlack);
#endif
            PaintRect(&statusOffPort.bounds);
            QDGetPictureBounds(pict, &pictRect);
            OffsetRect(&pictRect, -pictRect.left, -pictRect.top);
#ifdef CEFIX /* F12.85 */
            CE_ScaleOffsetRect(&pictRect, -statusOffPort.bounds.left, -statusOffPort.bounds.top);
#else
            OffsetRect(&pictRect, -statusOffPort.bounds.left, -statusOffPort.bounds.top);
#endif
            DrawPicHandle(pict, &pictRect);
#if TARGET_OS_MAC
            HPurge((Handle)pict);
#endif
            QDReleaseResource(pict);
            UnsetGWorldContainer(&statusOffPort);
            RedrawStatus(1);
        }
        lastIntfResourceID = id;
    }
}

#if TARGET_OS_MAC
void DumpPilotLog(void)
#include "../engine/dumppilotlog.inc"

// MAC: _ColorSearchProc i386 0x000767b4 ppc 0x0007f604
pascal Boolean ColorSearchProc(RGBColor *rgb, int32_t *position)
{
    CTabHandle ctab = GetCTable(40);
    Rect bounds = { 0, 0, 10, 10 };
    GWorldPtr world;
    GWorldPtr savedWorld;

    GetGWorld(&savedWorld, NULL);
    (NewGWorld)(&world, 16, &bounds, ctab, NULL, kNativeEndianPixMap);
    SetGWorld(world, NULL);
    *position = Color2Index(rgb);
    SetGWorld(savedWorld, NULL);
    DisposeGWorld(world);
    DisposeCTable(ctab);
    return 1;
}
#endif
