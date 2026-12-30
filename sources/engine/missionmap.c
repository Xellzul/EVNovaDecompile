// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* which systems the map marks for missions */
#include "gametypes.h"
#include "resources.h"
#include "gameconst.h"
#include "missions.h"
#include "stellar.h"

// FUNCTION: EVNOVA 0x004aa980
// MAC: _RecalcMissionSystsForMap i386 0x0000e1b5 ppc 0x00011924
void RecalcMissionSystsForMap(void)
{
    short i;
    short count;
    short result;
    short sys;

    for (i = 0; i < kMaxMissionSysts; i++)
        missionSyst[i] = -1;

    count = 0;
    for (i = 0; i < kMaxActiveMissions; i++) {
        if (currentMissionObjectives[i].active == 0)
            continue;

        result = -1;
        if (currentMissions[i].destStellar >= 0 &&
            stellarData[currentMissions[i].destStellar].loaded != 0) {
            result = stellarData[currentMissions[i].destStellar].system;
        }
        if (currentMissions[i].returnStellar >= 0 &&
            currentMissions[i].destStellar != currentMissions[i].returnStellar &&
            currentMissionObjectives[i].travelObjComplete != 0 &&
            stellarData[currentMissions[i].returnStellar].loaded != 0) {
            result = stellarData[currentMissions[i].returnStellar].system;
        }
        if (result != -1 && (currentMissions[i].flags & kMissionNoDestArrows) == 0) {
            missionSyst[count] = result;
            count++;
        }

        if ((currentMissions[i].flags & kMissionExtraArrow) != 0 &&
            (currentMissions[i].flags & kMissionNoDestArrows) == 0 &&
            currentMissions[i].specialShipCount > 0 &&
            currentMissions[i].specialShipSyst >= 0) {
            sys = FindActiveCoLocatedSystem(currentMissions[i].specialShipSyst);
            if (sys != -1) {
                missionSyst[count] = sys;
                count++;
            }
        }
    }
}
