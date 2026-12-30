/* the globals of the mission code: the Mac has them before its first function, Windows in listdefdraw.c */
NOVA_STATIC unsigned char missionName[kMaxMissions][256];
NOVA_STATIC Boolean forceRandom;
Boolean canRefuseMission;
Boolean offeringFromShip;
Boolean showAbortMissionButton;
Boolean reenterMissionDialog;
NOVA_STATIC Boolean suppressMissionOffer[kMaxMissions];
NOVA_STATIC PicHandle missionBackgroundPic[kBackdropPicts];
NOVA_STATIC PicHandle missionInfoBackgroundPic;
NOVA_STATIC short activeMissions[kMaxActiveMissions];
short missionsOutside; /* 0: the mission computer; else k...Venue, or kOutsideMissions for all of them */
short selMissionListItem;
NOVA_STATIC short selMissionInfoListItem;
short offeringShipIndex;
NOVA_STATIC short tempMissions[kMaxMissions];
short nextPortMission;
NOVA_STATIC short lastPortMissionLoc;
DialogPtr missionDialog = NULL;
DialogPtr missionInfoDialog;
NOVA_STATIC ScrollRec **missionList;
NOVA_STATIC ScrollRec **missionInfoList;
char briefingTextPtr[8192];
uint32_t missionOfferTime;
#if !TARGET_OS_MAC && NOVA_VER <= 10006
static TEHandle offerTextHandle; /* the first Windows port's order of the two */
#endif
NOVA_STATIC Handle stringHandle;
NOVA_STATIC TEHandle offerTextHandle;
short currentMissionIndexForSetParser;
BriefMissionRec briefMissionInfo[kMaxMissions];
#if !TARGET_OS_MAC
MisnRes missionFileData;
#endif
MisnRes **missionFileHand;
#if !TARGET_OS_MAC
unsigned char oldMissionFileData[1642]; /* an older, shorter record, its fields unknown */
Handle oldMissionFileHand;
#endif
MissionAvailRec missionAvailData[kMaxMissions];
