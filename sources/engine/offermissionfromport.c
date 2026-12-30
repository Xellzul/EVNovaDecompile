/* the missions a port offers of itself */
#include "dialogs.h"
#include "game.h"
#include "gameutil.h"
#include "missions.h"

// FUNCTION: EVNOVA 0x00448660
void ResetMissionOfferVenue(void)
{
    lastPortMissionLoc = -1;
}

// FUNCTION: EVNOVA 0x00448670
Boolean OfferMissionFromPort(short loc)
{
    short slot;
    short i;
    short result;

    if (loc != lastPortMissionLoc) {
        if (loc != kPortVenue) {
            for (i = 0; i < kMaxMissions; i++)
                suppressMissionOffer[i] = 0;
        }
        lastPortMissionLoc = loc;
    }
    if (dockedPortMissions[kOutsideMissions][0] < 0
            || dockedPortMissions[kOutsideMissions][0] >= kMaxMissions)
        return 0;

    slot = -1;
    for (i = 0; i < kMaxMissions; i++) {
        if (dockedPortMissions[kOutsideMissions][i] != -1
                && loc == missionAvailData[dockedPortMissions[kOutsideMissions][i]].availLoc
                && suppressMissionOffer[dockedPortMissions[kOutsideMissions][i]] == 0
                && IsMissionAvailable(dockedPortMissions[kOutsideMissions][i], 1)
                ) {
            slot = i;
            break;
        }
    }
    if (slot == -1)
        return 0;

    result = OfferOneMission(dockedPortMissions[kOutsideMissions][slot]);
    if (result == -1) {
        suppressMissionOffer[dockedPortMissions[kOutsideMissions][slot]] = 1;
    } else {
        for (i = slot; i < kMaxMissions - 1; i++)
            dockedPortMissions[kOutsideMissions][i] = dockedPortMissions[kOutsideMissions][i + 1];
    }
    missionOfferTime = ReadTick() + Rand(30) + 30;
    return 1;
}
