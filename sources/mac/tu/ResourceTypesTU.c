#include "../port/resourcetypes.c"
#include "gameconst.h"
#include "missions.h"
BriefMissionRec briefMissionInfo[kMaxMissions];
EBugRes bugData;
EBugRes **bugHandle;
MissionAvailRec missionAvailData[kMaxMissions];
MisnRes missionFileData;
MisnRes **missionFileHand;
unsigned char oldMissionFileData[1642]; /* an older, shorter record, its fields unknown */
Handle oldMissionFileHand;
