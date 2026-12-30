// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* the missions a port offers of itself */
#include "dialogs.h"
#include "game.h"
#include "gameutil.h"
#include "missions.h"

// FUNCTION: EVNOVA 0x00448660
// MAC: _ResetMissionOfferVenue i386 0x00099f02 ppc 0x000a5d00
#if NOVA_VER > 10000
void ResetMissionOfferVenue(void)
{
    lastPortMissionLoc = -1;
}
#endif

// FUNCTION: EVNOVA 0x00448670
// MAC: _OfferMissionFromPort i386 0x000a369e ppc 0x000af148
Boolean OfferMissionFromPort(short loc)
{
    short slot;
    short i;
#if NOVA_VER > 10000
    short result;
#endif

#if NOVA_VER > 10000
    if (loc != lastPortMissionLoc) {
        if (loc != kPortVenue) {
            for (i = 0; i < kMaxMissions; i++)
                suppressMissionOffer[i] = 0;
        }
        lastPortMissionLoc = loc;
    }
#endif
    if (dockedPortMissions[kOutsideMissions][0] < 0
            || dockedPortMissions[kOutsideMissions][0] >= kMaxMissions)
        return 0;

    slot = -1;
    for (i = 0; i < kMaxMissions; i++) {
        if (dockedPortMissions[kOutsideMissions][i] != -1
                && loc == missionAvailData[dockedPortMissions[kOutsideMissions][i]].availLoc
#if NOVA_VER > 10000
                && suppressMissionOffer[dockedPortMissions[kOutsideMissions][i]] == 0
#endif
#if NOVA_VER > 10004
                && IsMissionAvailable(dockedPortMissions[kOutsideMissions][i], 1)
#endif
                ) {
            slot = i;
            break;
        }
    }
    if (slot == -1)
        return 0;

#if NOVA_VER <= 10000
    OfferOneMission(dockedPortMissions[kOutsideMissions][slot]);
    for (i = slot; i < kMaxMissions - 1; i++)
        dockedPortMissions[kOutsideMissions][i] = dockedPortMissions[kOutsideMissions][i + 1];
#else
    result = OfferOneMission(dockedPortMissions[kOutsideMissions][slot]);
    if (result == -1) {
        suppressMissionOffer[dockedPortMissions[kOutsideMissions][slot]] = 1;
    } else {
        for (i = slot; i < kMaxMissions - 1; i++)
            dockedPortMissions[kOutsideMissions][i] = dockedPortMissions[kOutsideMissions][i + 1];
    }
#endif
    missionOfferTime = ReadTick() + Rand(30) + 30;
    return 1;
}
