/* the pilot save file's on-disk records */
#include "gametypes.h"

#ifndef PILOTFILE_H
#define PILOTFILE_H

#define kPilotEscortHired 1000 /* added to the type of a hired escort */

#pragma options align=mac68k

/* the first resource: the player record */
typedef struct PilotRec {
    short stellar; /* the spob the player is parked at */
    short shipType;
    short cargo[kCargoTypes];
    short shield;
    short fuel;
    short month;
    short day;
    short year;
    short explore[kMaxSystems];
    short outfits[kMaxOutfits];
    short legalStatus[kMaxSystems];
    short weapCount[kMaxWeapTypes];
    short weapAmmo[kMaxWeapTypes];
    int32_t credits;
    MissionState objectives[kMaxActiveMissions];
    MissionRecord missions[kMaxActiveMissions];
    char missionBits[kMaxMissionBits];
    Boolean stellarDominated[kMaxStellars];
    short escortType[kMaxShips];
    short fighterType[kMaxShips];
    short escortUpgrade[kMaxShips];
    short escortSell[kMaxShips];
    short fighterVoice[kMaxShips];
    int32_t kills;
} PilotRec;

/* the second resource: the galaxy record */
typedef struct PilotRec2 {
    short version;
    short strict;
    short gender;
    short defShipsLeft[kMaxStellars];
    short persActive[kMaxPersons];
    short persGrudge[kMaxPersons];
    short reserved[64]; /* written as zeros */
    short daysDominated[kMaxStellars];
    Boolean seenIntro;
    short disasterCountdown[kMaxDisasters];
    short disasterStellar[kMaxDisasters];
    short junkHeld[kMaxJunks];
    short priceFlux[2][2]; /* global, local */
    short cronDaysLeft[kMaxCrons];
    short cronHoldoffLeft[kMaxCrons];
    short reinforceDaysLeft[kMaxSystems];
    short stellarDeadDays[kMaxStellars];
    short escortOrders[kEscortTypes];
    char nickname[64];
    RGBColor paint;
    short rankOwned[kMaxRanks];
    char datePrefix[16];
    char dateSuffix[16];
    short reserved2[1024]; /* written as zeros */
} PilotRec2;

#pragma options align=reset

#endif
