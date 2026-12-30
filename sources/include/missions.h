/* missions, crons, mission bits and the comm traffic they drive */
#ifndef MISSIONS_H
#define MISSIONS_H
#include "burger.h"
#include "macport.h"
#include "resources.h"
#include "shipobj.h"
#include "gametypes.h"

#ifdef __cplusplus
extern "C" {
#endif

extern Boolean CronDateInRange(CronRecord *cron);
extern void CronEventHandler(void);
extern void DisasterHandler(void);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
extern Boolean DoMissionAccept(int mission);
#else
extern Boolean DoMissionAccept(short mission);
#endif
extern void DoMissionFailure(short slot);
extern void DoMissionSuccess(short slot);
extern void DrawHighGoalAbbreviation(short goal);
extern void DrawLowGoalAbbreviation(short goal);
extern void EvalCurrentMissionBitSetString(char *expr, short mission);
extern void EvalSetExp(void);
/* the integer of the mission bit expressions */
#if !TARGET_OS_MAC && NOVA_VER <= 10006
typedef int ExpInt;
#else
typedef short ExpInt;
#endif
extern ExpInt EvalTestExp(ExpInt *pos);
extern Boolean DoMissionCargoPickup(short unused, short needed);
extern void ApplyMissionPay(int32_t amount);
extern void HandleComm(void);
extern void LoadCurrentMissionData(short mission, short slot);
extern void MissionHandler(void);
void MissionLandCargoCheck(short slot, short stel);
extern void MissionLandCheck(void);
extern void MissionObjectivesCheck(short slot);
extern void MissionPostLoadValidCheck(void);
#if NOVA_VER <= 10000
extern Boolean OfferOneMission(short mission);
#else
extern short OfferOneMission(short mission);
#endif
extern Boolean PlayerMeetsRequirements(uint32_t reqLo, uint32_t reqHi);
extern void QuickMissionFailure(short slot);
extern void RandomizeMissionData(void);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
extern void RandomizeOneMission(int mission);
#else
extern void RandomizeOneMission(short mission);
#endif
#if TARGET_OS_MAC || NOVA_VER > 10006
extern void RestoreBuffer(void *saved);
#endif
extern short SelectMissionStellar(short sel, short loc, short avoid, short mission);
extern short SelectMissionSystem(short sel, short curSystem);
extern void SetupMissionList(void);
#pragma cplusplus on
EXTERN_CPP_BEGIN
extern char commMsg[2048];                    /* 0x0073130c */
extern short currentMissionIndexForSetParser; /* 0x00776b00 */
extern MissionRecord *currentMissions;               /* 0x005914b4 */
extern ExpInt lastInteger;               /* 0x007caa10 */
extern struct MisnRes **missionFileHand;           /* 0x0077efb8 */
extern unsigned char missionName[][256]; /* 0x007356e8 */
extern Boolean offeringFromShip;         /* 0x00773eea */
extern short offeringShipIndex;          /* 0x0077430e */
extern Boolean playerKilledByHector;     /* 0x007354aa */
EXTERN_CPP_END
#pragma cplusplus reset

#if NOVA_VER <= 10004
extern Boolean IsMissionAvailable(short mission);
#else
extern Boolean IsMissionAvailable(short mission, Boolean offer);
#endif
#pragma cplusplus on
EXTERN_CPP_BEGIN
extern MissionAvailRec missionAvailData[]; /* 0x0077f62c */
extern short activeMissions[kMaxActiveMissions];
extern ScrollRec **missionInfoList;
extern short tempMissions[];
EXTERN_CPP_END
#pragma cplusplus reset

/* the active missions that the player's list shows, counted with i */
#define CountListedMissions(count, i) \
    { \
        count = 0; \
        for (i = 0; i < kMaxActiveMissions; i++) { \
            if (currentMissionObjectives[i].active != 0 \
                && (currentMissionObjectives[i].flags & kMissionHidden) == 0) \
                count++; \
        } \
    }

/* the mission lists' ModalDialog filters */
extern pascal Boolean MissionFilter(int32_t unused, EventRecord *ev, short *itemHit);
extern pascal Boolean SingleMissionFilter(int32_t unused, EventRecord *ev,
                                short *itemHit);

#ifdef __cplusplus
}
#endif

#endif
