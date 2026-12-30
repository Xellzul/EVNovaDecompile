/* missions, crons, mission bits and the comm traffic they drive */
#ifndef MISSIONS_H
#define MISSIONS_H
#include "AmbrosiaTools.h"
#include "toolbox.h"
#include "resources.h"
#include "shipobj.h"
#include "gametypes.h"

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

/* AI.c */
extern void DrawHighGoalAbbreviation(short goal);
extern void DrawLowGoalAbbreviation(short goal);

/* Escape Velocity.c */
extern void DisasterHandler(void);

/* Handlers.c */
extern void HandleComm(void);
extern void CronEventHandler(void);

/* Missions.c */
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
extern void ApplyMissionPay(long amount);
extern void DoMissionFailure(short slot);
extern void QuickMissionFailure(short slot);
/* the mission lists' ModalDialog filters */
extern pascal Boolean MissionFilter(long unused, EventRecord *ev, short *itemHit);
extern Boolean IsMissionAvailable(short mission, Boolean offer);
extern void MissionHandler(void);
extern void MissionLandCheck(void);
void MissionLandCargoCheck(short slot, short stel);
extern void MissionObjectivesCheck(short slot);
extern short OfferOneMission(short mission);
extern pascal Boolean SingleMissionFilter(long unused, EventRecord *ev,
                                short *itemHit);
extern void EvalCurrentMissionBitSetString(char *expr, short mission);

/* Parser.c */
extern short EvalTestExp(short *pos);
extern void EvalSetExp(void);
extern void RestoreBuffer(void *saved);

/* Util.c */
extern Boolean CronDateInRange(CronRecord *cron);
extern Boolean PlayerMeetsRequirements(unsigned long reqLo, unsigned long reqHi);

/* the variables, by the file that defines them */

/* Globals.c */
extern MissionRecord *currentMissions;
extern char commMsg[2048];
extern Boolean playerKilledByHector;

/* Missions.c */
extern unsigned char missionName[][256];
extern Boolean offeringFromShip;
extern short activeMissions[kMaxActiveMissions];
extern short offeringShipIndex;
extern short tempMissions[];
extern ListHandle missionInfoList;
extern short currentMissionIndexForSetParser;
extern struct MisnRes **missionFileHand;
extern MissionAvailRec missionAvailData[];

/* Parser.c */
extern short lastInteger;

#endif
