/* missions, crons, mission bits and the comm traffic they drive */
#ifndef MISSIONS_H
#define MISSIONS_H
#include "burger.h"
#include "macport.h"
#include "resources.h"
#include "shipobj.h"
#include "gametypes.h"

/* the integer of the mission bit expressions */
typedef short ExpInt;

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

/* ai.c */
extern void DrawHighGoalAbbreviation(short goal);
extern void DrawLowGoalAbbreviation(short goal);

/* engineutils.c */
extern Boolean CronDateInRange(CronRecord *cron);
extern Boolean PlayerMeetsRequirements(uint32_t reqLo, uint32_t reqHi);

/* gameloop.c */
extern void HandleComm(void);
extern void CronEventHandler(void);

/* initevnova.c */
extern void DisasterHandler(void);

/* mission.c */
extern void MissionPostLoadValidCheck(void);
extern void SetupMissionList(void);
extern void RandomizeMissionData(void);
extern void RandomizeOneMission(short mission);
extern short SelectMissionStellar(short sel, short loc, short avoid, short mission);
extern short SelectMissionSystem(short sel, short curSystem);
extern Boolean DoMissionAccept(short mission);
extern void LoadCurrentMissionData(short mission, short slot);
extern Boolean DoMissionCargoPickup(short unused, short needed);
extern void DoMissionSuccess(short slot);
extern void ApplyMissionPay(int32_t amount);
extern void DoMissionFailure(short slot);
extern void QuickMissionFailure(short slot);
/* the mission lists' ModalDialog filters */
extern Boolean MissionFilter(int32_t unused, EventRecord *ev, short *itemHit);
extern Boolean IsMissionAvailable(short mission, Boolean offer);
extern short OfferOneMission(short mission);
extern void MissionHandler(void);
extern void MissionLandCheck(void);
void MissionLandCargoCheck(short slot, short stel);
extern void MissionObjectivesCheck(short slot);
extern Boolean SingleMissionFilter(int32_t unused, EventRecord *ev,
                                short *itemHit);

/* missionbits.c */
extern void EvalCurrentMissionBitSetString(char *expr, short mission);

/* parser.c */
extern ExpInt EvalTestExp(ExpInt *pos);
extern void EvalSetExp(void);
extern void RestoreBuffer(void *saved);

/* the variables, by the file that defines them */

/* initevnova.c */
extern MissionRecord *currentMissions;
extern char commMsg[2048];
extern Boolean playerKilledByHector;

/* listdefdraw.c */
extern unsigned char missionName[][256];
extern Boolean offeringFromShip;
extern short activeMissions[kMaxActiveMissions];
extern short offeringShipIndex;
extern short tempMissions[];
extern ScrollRec **missionInfoList;
extern short currentMissionIndexForSetParser;
extern struct MisnRes **missionFileHand;
extern MissionAvailRec missionAvailData[];

/* parser.c */
extern ExpInt lastInteger;

#endif
