// WIN106 ORDER: MissionListDefinition before InitMissions
// WIN106 ORDER: MissionFilter before DoMissionDialog
// WIN106 ORDER: MissionInfoFilter before DoMissionInfoDialog
// WIN106 ORDER: OfferOneMission before SingleMissionDialogUpdate
// WIN106 ORDER: DumpMissionBitLog last
#include "int32.h"
static pascal void MissionListDefinition(short lMessage, Boolean lSelect, Rect *lRect, int32_t lCell,
                         short lDataOffset, short lDataLen, ListHandle lHandle);
#include "../../engine/mission.c"
#include "../../engine/missionbits.c"
#include "../../engine/missionbiteffects.c"
#include "../../engine/offermissionfromport.c"
#include "../../engine/listdefdraw.c"
