/* the status bar: set up, and its state in this frame */
#include <stddef.h>

#include "macport.h"
#include "shipobj.h"
#include "resources.h"
#include "player.h"
#include "render.h"
#include "gameutil.h"

// FUNCTION: EVNOVA 0x0045cfc0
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

// FUNCTION: EVNOVA 0x0045d030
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
