#include <stddef.h>

#include "macport.h"
#include "gametypes.h"
#include "shipobj.h"
#include "resources.h"
#include "gameconst.h"
#include "ai.h"
#include "player.h"
#include "ships.h"
#include "missions.h"

// FUNCTION: EVNOVA 0x00461bd0
short FindNextShipInSystem(short cur, short system)
{
    short i;
    Boolean onEscortMission[kMaxShips];
    Boolean isEscortsShip[kMaxShips];
    Boolean isEscort[kMaxShips];
    Boolean wantEscorts;
    Boolean seesUntargetable;
    Boolean seesCloaked;

    if (CtrlKeyCheck())
        wantEscorts = 1;
    else
        wantEscorts = 0;
    seesUntargetable = ShipCanTargetUntargetableShips(shipData);
    seesCloaked = ShipCanTargetCloakedShips(shipData);

    for (i = 1; i < kMaxShips; i++) {
        onEscortMission[i] = 0;
        isEscortsShip[i] = 0;
        isEscort[i] = 0;
        if (shipData[i].specialMission != -1) {
            if (currentMissionObjectives[shipData[i].specialMission].active != 0
                    && currentMissions[shipData[i].specialMission].specialShipBehavior
                        == kShipBehavProtectPlayer)
                onEscortMission[i] = 1;
        } else if (shipData[i].parentShip != -1 && shipData[i].parentShip != 0
                && shipData[i].defenseStellar == -1
                && shipData[shipData[i].parentShip].parentShip == 0)
            isEscortsShip[i] = 1;
        if (onEscortMission[i] == 0) {
            if (shipData[i].parentShip == 0
                || (isEscortsShip[i] != 0
                    && onEscortMission[shipData[i].parentShip] == 0))
                isEscort[i] = 1;
        }
    }

    if (cur != -1) {
        for (i = cur + 1; i < kMaxShips; i++) {
            if (shipData[i].active != 0 && !IsDying(&shipData[i])) {
                if (!ShipIsCloaked(&shipData[i]) || seesCloaked != 0
                    || (isEscort[i] != 0 && wantEscorts != 0)) {
                    if (shipData[i].curSystem == system
                        && !AIShipIsEmergingFromHypergate(&shipData[i])
                        && ((shipClass[shipData[i].type].flags2
                             & kShipUntargetable) == 0 || seesUntargetable != 0)
                        && isEscort[i] == wantEscorts)
                        return i;
                }
            }
        }
    } else {
        for (i = 1; i < kMaxShips; i++) {
            if (shipData[i].active != 0 && !IsDying(&shipData[i])) {
                if (!ShipIsCloaked(&shipData[i]) || seesCloaked != 0
                    || (isEscort[i] != 0 && wantEscorts != 0)) {
                    if (shipData[i].curSystem == system
                        && !AIShipIsEmergingFromHypergate(&shipData[i])
                        && ((shipClass[shipData[i].type].flags2
                             & kShipUntargetable) == 0 || seesUntargetable != 0)
                        && isEscort[i] == wantEscorts)
                        return i;
                }
            }
        }
    }
    return cur;
}
