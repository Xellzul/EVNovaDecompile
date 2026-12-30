/* the interface resource: the looks of the status bar for the player's government */
#include <stddef.h>
#include <string.h>

#include "macport.h"
#include "shipobj.h"
#include "resources.h"
#include "gameconst.h"
#include "render.h"
#include "burger.h"
#include "ce.h"

#define SetStatusColor(i, color) \
    { \
        statusColor[i].blue = ((color) & 0xff) * 256; \
        statusColor[i].green = ((color) >> 8 & 0xff) * 256; \
        statusColor[i].red = ((color) >> 16 & 0xff) * 256; \
    }

// FUNCTION: EVNOVA 0x004cda50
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

            CE_ScaleStatusRects(); /* F12.84 */
            UnlockAHandle((Handle)intfFileHand);
            ReleaseResource((Handle)intfFileHand);
        } else {
            picID = kFirstResourceID;
        }

        pict = GetPicture(picID);
        if (pict != NULL) {
            SetGWorldContainer(&statusOffPort);
            RGBForeColor(&rgbBlack);
            PaintRect(&statusOffPort.bounds);
            QDGetPictureBounds(pict, &pictRect);
            OffsetRect(&pictRect, -pictRect.left, -pictRect.top);
            CE_ScaleOffsetRect(&pictRect, -statusOffPort.bounds.left, -statusOffPort.bounds.top); /* F12.85 */
            DrawPicHandle(pict, &pictRect);
            QDReleaseResource(pict);
            UnsetGWorldContainer(&statusOffPort);
            RedrawStatus(1);
        }
        lastIntfResourceID = id;
    }
}
