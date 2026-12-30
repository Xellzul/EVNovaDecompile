// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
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
// MAC: _FindNextShipInSystem i386 0x0000a5b1 ppc 0x0000cc80
#if !TARGET_OS_MAC && NOVA_VER <= 10006
int FindNextShipInSystem(int cur, int system)
{
    int i;
    int mission;
    int parent;
    ShipObj *ship;
    unsigned char onEscortMission[kMaxShips];
    unsigned char isEscortsShip[kMaxShips];
    unsigned char isEscort[kMaxShips];
    int wantEscorts;
    int seesUntargetable;
    int seesCloaked;

    if (AltKeyCheck())
        wantEscorts = 1;
    else
        wantEscorts = 0;
    seesUntargetable = ShipCanTargetUntargetableShips(shipData);
    seesCloaked = ShipCanTargetCloakedShips(shipData);

    for (i = 1, ship = &shipData[1]; i < kMaxShips; ship++, i++) {
        onEscortMission[i] = 0;
        isEscortsShip[i] = 0;
        isEscort[i] = 0;
        mission = ship->specialMission;
        if (mission != -1) {
            if (currentMissionObjectives[mission].active != 0
                    && currentMissions[mission].specialShipBehavior == kShipBehavProtectPlayer)
                onEscortMission[i] = 1;
        } else {
            parent = ship->parentShip;
            if (parent != -1 && parent != 0 && ship->defenseStellar == -1
                    && shipData[parent].parentShip == 0)
                isEscortsShip[i] = 1;
        }
        if (onEscortMission[i] == 0) {
            if (ship->parentShip == 0
                || (isEscortsShip[i] != 0 && onEscortMission[ship->parentShip] == 0))
                isEscort[i] = 1;
        }
    }

    if (cur != -1 && cur < kMaxShips - 1) {
        i = cur + 1;
        ship = &shipData[i];
        do {
            if (ship->active != 0 && !IsDying(ship)) {
                if (!ShipIsCloaked(ship) || seesCloaked != 0
                    || (isEscort[i] != 0 && wantEscorts != 0)) {
                    if (ship->curSystem == system
                        && !AIShipIsEmergingFromHypergate(ship)
                        && ((shipClass[ship->type].flags2 & kShipUntargetable) == 0 || seesUntargetable != 0)
                        && isEscort[i] == wantEscorts)
                        return i;
                }
            }
            ship++;
        } while (++i < kMaxShips);
    } else {
        for (i = 1, ship = &shipData[1]; i < kMaxShips; ship++, i++) {
            if (ship->active != 0 && !IsDying(ship)) {
                if (!ShipIsCloaked(ship) || seesCloaked != 0
                    || (isEscort[i] != 0 && wantEscorts != 0)) {
                    if (ship->curSystem == system
                        && !AIShipIsEmergingFromHypergate(ship)
                        && ((shipClass[ship->type].flags2 & kShipUntargetable) == 0 || seesUntargetable != 0)
                        && isEscort[i] == wantEscorts)
                        return i;
                }
            }
        }
    }
    return cur;
}
#else
short FindNextShipInSystem(short cur, short system)
{
    short i;
    Boolean onEscortMission[kMaxShips];
    Boolean isEscortsShip[kMaxShips];
    Boolean isEscort[kMaxShips];
    Boolean wantEscorts;
    Boolean seesUntargetable;
    Boolean seesCloaked;

#if TARGET_OS_MAC
    if (AltKeyCheck())
#else
    if (CtrlKeyCheck())
#endif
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
#endif
