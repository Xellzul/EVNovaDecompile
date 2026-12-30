/* the missions: offers, the mission computer, goals, pay, the briefings' text. What stands where, in the order of the file:
   at the start                                       InitMissions, MissionPostLoadValidCheck
   the mission computer                               DoMissionDialog, SetupMissionList
   what is rolled for an offer                        RandomizeMissionData to SetMissionDeadline
   accepted                                           DoMissionAccept, LoadCurrentMissionData, DoMissionCargoPickup
   the end                                            DoMissionSuccess to QuickMissionFailure
   the computer's window                              MissionFilter, MissionDialogUpdate
   may it be offered                                  IsMissionAvailable
   an offer in the bar, at a landing, from a person   OfferOneMission
   checks at a landing and on the way                 MissionHandler to MissionObjectivesCheck
   names and dates put into a text                    MungeBriefing, MungeForSymbol
   the list of missions under way                     SetupMissionInfoList to MissionInfoDialogUpdate
   the window of one offer                            SingleMissionFilter, SingleMissionDialogUpdate
   systems and bits                                   ValidAuxShipSystem to EvalMissionBitTestString */
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include <stddef.h>

#include "gametypes.h"
#include "gameconst.h"
#include "ai.h"
#include "dialogs.h"
#include "game.h"
#include "burger.h"
#include "macport.h"
#include "gameutil.h"
#include "player.h"
#include "crashlog.h"
#include "missions.h"
#include "shipobj.h"
#include "resources.h"
#include "render.h"
#include "ships.h"
#include "ce.h"
#include "sound.h"
#include "space.h"
#include "stellar.h"
#include "endianswap.h"

/* travelStel and returnStel */
#define kStellarNone        -1
#define kStellarRandom      -2
#define kStellarRandomUninh -3
#define kStellarNoneAlt     -4

/* shipSyst */
#define kSystemCurrent       -1     /* where the mission is accepted */
#define kSystemRandom        -2
#define kSystemOfTravelStel  -3
#define kSystemOfReturnStel  -4
#define kSystemAdjacent      -5     /* one jump away */

/* auxShipSyst counts the two stellars differently */
#define kAuxSystOfTravelStel -2
#define kAuxSystOfReturnStel -3

/* a stellar or a system by its government: the base plus the govt's ID */
#define kSelLinked          5000    /* next to the system of this ID */
#define kSelIndependent     9999    /* kSelGovt + govt -1 */
#define kSelGovt            10000
#define kSelAllied          15000
#define kSelNotGovt         20000
#define kSelEnemy           25000
#define kSelClass           30000
#define kSelNotClass        31000
#define kSelEnd             32000

#define kNameMax            250     /* of a Str255 */
#define kTokenMax           63      /* of a briefing's char[64] */

// FUNCTION: EVNOVA 0x0043bbb0
void InitMissions(void)
{
    short i;
    short j;
    short resID;
    uint32_t resType;
    short numLoaded;
    short numMisns;
    unsigned char name[256];

    lastMissionStellar = -1;
    offeringFromShip = 0;
    offeringShipIndex = -1;
    missionDialog = NULL;
    greenMissionSyst = -1;
    multiArrowsOnSingleSystem = 1;
    forceRandom = EVBugResourceFieldTest(kEBugForceRandom);
    currentMissionIndexForSetParser = -1;
    if (EVBugResourceFieldTest(kEBugNoMissions))
        return;

    if (!EVBugResourceFieldTest(kEBugKeepMissionState)) {
        for (j = 0; j < kMaxActiveMissions; j++) {
            currentMissionObjectives[j].active = 0;
            currentMissionObjectives[j].missionFailed = 0;
        }
        for (i = 0; i < kMaxMissionBits; i++)
            missionBit[i] = 0;
        for (i = 0; i < kMaxMissions; i++) {
            missionAvailData[i].availStel = kAvailStelSentinel;
            missionAvailData[i].travelStel = -1;
            missionAvailData[i].returnStel = -1;
            missionAvailData[i].availRandom = 0;
            missionAvailData[i].availLoc = -1;
            missionAvailData[i].availShipType = -1;
            missionAvailData[i].cargoType = -1;
            missionAvailData[i].cargoQty = -1;
            missionAvailData[i].requires[0] = 0;
            missionAvailData[i].requires[1] = 0;
            missionAvailData[i].payment = 0;
            missionAvailData[i].dispWeight = 0;
            strcpy(missionAvailData[i].availBits, "");
        }
    }

    numLoaded = 0;
    numMisns = CountResources(kMisnType);
    for (i = 0; i < kMaxMissions; i++) {
        missionFileHand = NULL;
        missionFileHand = (MisnRes **)GetResource(kMisnType, i + kFirstResourceID);
        if (missionFileHand != NULL) {
            numLoaded++;
            missionAvailData[i].availStel = (*missionFileHand)->availStel;
            missionAvailData[i].availLoc = (*missionFileHand)->availLoc;
            missionAvailData[i].availRecord = (*missionFileHand)->availRecord;
            missionAvailData[i].availRating = (*missionFileHand)->availRating;
            missionAvailData[i].availRandom = (*missionFileHand)->availRandom;
            missionAvailData[i].cargoQty = (*missionFileHand)->cargoQty;
            missionAvailData[i].cargoType = (*missionFileHand)->cargoType;
            missionAvailData[i].travelStel = (*missionFileHand)->travelStel;
            missionAvailData[i].returnStel = (*missionFileHand)->returnStel;
            missionAvailData[i].timeLimit = (*missionFileHand)->timeLimit;
            missionAvailData[i].flags = (*missionFileHand)->flags;
            missionAvailData[i].flags2 = (*missionFileHand)->flags2;
            missionAvailData[i].availShipType = (*missionFileHand)->availShipType;
            missionAvailData[i].requires[0] = (*missionFileHand)->require1;
            missionAvailData[i].requires[1] = (*missionFileHand)->require2;
            missionAvailData[i].payment = (*missionFileHand)->payVal;
            missionAvailData[i].dispWeight = (*missionFileHand)->dispWeight;
            if (missionAvailData[i].availStel < -1) {
                LogWarning("mission", i, "has invalid AvailStel value\n");
                missionAvailData[i].availStel = -1;
            }
            if ((*missionFileHand)->shipDude >= kFirstResourceID
                    && (*missionFileHand)->shipDude < kFirstResourceID + kMaxDudes) {
                if (dudeData[(*missionFileHand)->shipDude - kFirstResourceID].loaded == 0) {
                    LogBadReference("mission", i, kDudeResName, (*missionFileHand)->shipDude);
                }
            } else if ((*missionFileHand)->shipCount > 0) {
                LogBadReference("mission", i, kDudeResName, (*missionFileHand)->shipDude);
            }
            if ((*missionFileHand)->auxShipDude >= kFirstResourceID
                    && (*missionFileHand)->auxShipDude < kFirstResourceID + kMaxDudes) {
                if (dudeData[(*missionFileHand)->auxShipDude - kFirstResourceID].loaded == 0) {
                    LogBadReference("mission", i, kDudeResName, (*missionFileHand)->auxShipDude);
                }
            } else if ((*missionFileHand)->auxShipCount > 0) {
                LogBadReference("mission", i, kDudeResName, (*missionFileHand)->auxShipDude);
            }
            if ((*missionFileHand)->travelStel >= kFirstResourceID
                    && (*missionFileHand)->travelStel < kFirstResourceID + kMaxStellars) {
                if (stellarData[(*missionFileHand)->travelStel - kFirstResourceID].prepared == 0) {
                    LogBadReference("mission", i, kSpobResName, (*missionFileHand)->travelStel);
                }
            }
            if ((*missionFileHand)->returnStel >= kFirstResourceID
                    && (*missionFileHand)->returnStel < kFirstResourceID + kMaxStellars) {
                if (stellarData[(*missionFileHand)->returnStel - kFirstResourceID].prepared == 0) {
                    LogBadReference("mission", i, kSpobResName, (*missionFileHand)->returnStel);
                }
            }
            strcpy(missionAvailData[i].availBits, (*missionFileHand)->availBits);
            AdjustHandleSize((Handle)missionFileHand, sizeof(MisnRes));
            if (missionAvailData[i].availLoc < 0)
                missionAvailData[i].availLoc = 0;
            GetResInfo((Handle)missionFileHand, &resID, &resType, name);
            TrimResourceName(name);
            strncpy((char *)missionName[i], (char *)name, kNameMax);
            ReleaseResource((Handle)missionFileHand);
            if (i % 5 == 0)
                IterateInGameEventLoop(10);
        }
        if (numLoaded >= numMisns)
            break;
    }

    for (i = 0; i < kMaxMissions; i++)
        suppressMissionOffer[i] = 0;
    lastPortMissionLoc = -1;
}

/* writes a warning into the log for each mission whose stellars are missing */
// FUNCTION: EVNOVA 0x0043c3e0
void MissionPostLoadValidCheck(void)
{
    short i;

    if (crashlog_isactive()) {
        for (i = 0; i < kMaxMissions; i++) {
            if (missionAvailData[i].travelStel == kStellarRandom
                    || missionAvailData[i].travelStel == kStellarRandomUninh
                    || missionAvailData[i].travelStel > 0)
                SelectMissionStellar(missionAvailData[i].travelStel, -1, -1, i);
            if (missionAvailData[i].returnStel == kStellarRandom
                    || missionAvailData[i].returnStel == kStellarRandomUninh
                    || missionAvailData[i].returnStel > 0)
                SelectMissionStellar(missionAvailData[i].returnStel, -1, -1, i);
        }
    }
}

#define kMissionDlogID       1006
#define kMissionPictID       8505

/* DLOG 1006's items; 1 is kItemAccept */
#define kItemMissionList          2
#define kItemWideList             3     /* the list when it needs no scroll bar */
#define kItemBriefing             4
#define kItemMissionName          5
#define kItemMap                  6
#define kItemDone                 7
#define kItemListTitle            8
#define kItemPlayerInfo           9
#define kItemMissionInfo          10
#define kItemDate                 11

// FUNCTION: EVNOVA 0x0043c470
void DoMissionDialog(void)
{
    Str255 msg;
    short itemHit;
    Str255 numBuf;
    short i;
    short j;
    short count;
    short savedTarget;
    short savedTargetKind;
    Boolean accepted;
    Boolean done;

    done = 0;
    missionsOutside = 0;
    count = 0;
    for (i = 0; i < kMaxActiveMissions; i++) {
        if (currentMissionObjectives[i].active == 0)
            count++;
    }
    if (count <= 0) {
        if (reenterMissionDialog != 0) {
            reenterMissionDialog = 0;
        } else {
            strcpy((char *)msg, "");
            StrcatIndCString((char *)msg, kGameStrList, kStrAlreadyOn);
            strcat((char *)msg, " ");
            NumToString(kMaxActiveMissions, numBuf);
            PtoCstr(numBuf);
            strcat((char *)msg, (char *)numBuf);
            strcat((char *)msg, " ");
            StrcatIndCString((char *)msg, kGameStrList, kStrTooManyMissions);
            strncpy(textShowString, (char *)msg, kNameMax);
            ShowTextDialog(0, 0, 0);
            SetDialogGWorld(portDialog);
        }
        return;
    }
    greenMissionSyst = -1;
    multiArrowsOnSingleSystem = 1;
    count = 0;
    for (j = 0; j < kMaxMissions; j++) {
        if (dockedPortMissions[kComputerMissions][j] != -1) {
            if (IsMissionAvailable(dockedPortMissions[kComputerMissions][j], 1))
                count++;
        }
    }
    if (count <= 0) {
        if (reenterMissionDialog != 0) {
            reenterMissionDialog = 0;
        } else {
            strcpy(textShowString, "");
            StrcatIndCString(textShowString, kGameStrList, kStrNoMissionsHere);
            ShowTextDialog(0, 0, 0);
        }
        SetDialogGWorld(portDialog);
        return;
    }
    missionDialog = NULL;
    missionDialog = GetNewDialog(kMissionDlogID, MissionDialogUpdate,
                                 MissionFilter);
    if (missionDialog == NULL)
        return;
    missionBackgroundPic[0] = GetPicture(kMissionPictID);
    CenterWindow(FrontWindow(missionDialog), gWind);
    ShowWindowNoFlash(FrontWindow(missionDialog));
    SetDialogGWorld(missionDialog);
    FlushEvents(everyEvent - diskMask, 0);
    reenterMissionDialog = 0;
    RGBForeColor(blackColor);
    RedrawDialog(missionDialog);
    SetupMissionList();
    ShowTheCursor();
    strncpy(briefingTextPtr, "", 3);
    if (selMissionListItem != -1) {
        LoadDescription(briefingTextPtr,
                        (dockedPortMissions[kComputerMissions][selMissionListItem]
                                + kMissionDescBase));
        MungeBriefing(1, dockedPortMissions[kComputerMissions][selMissionListItem]);
    }
    MissionDialogUpdate();
    SelectWindow(FrontWindow(missionDialog));
    BringToFront(FrontWindow(missionDialog));
    do {
        if (gQuit != 0)
            done = 1;
        MyModalDialog(missionDialog, MissionFilter, &itemHit, 0);
        if (itemHit == kItemAccept) {
            FlushInput();
            if (selMissionListItem != -1)
                accepted = DoMissionAccept(
                    dockedPortMissions[kComputerMissions][selMissionListItem]);
            if (selMissionListItem != -1)
                LoadDescription(briefingTextPtr,
                                (dockedPortMissions[kComputerMissions][selMissionListItem]
                                        + kMissionDescBase));
            /* BUG: accepted is unset when no mission is selected */
            if (accepted) {
                reenterMissionDialog = 1;
                done = 1;
            } else if (selMissionListItem != -1) {
                LoadDescription(briefingTextPtr,
                                (dockedPortMissions[kComputerMissions][selMissionListItem]
                                        + kMissionDescBase));
                MungeBriefing(1,
                              dockedPortMissions[kComputerMissions][selMissionListItem]);
            }
            MissionDialogUpdate();
        }
        if (itemHit == kItemDone) {
            reenterMissionDialog = 0;
            done = 1;
        }
        if (itemHit == kItemMap) {
            FlushInput();
            greenMissionSyst = -1;
            multiArrowsOnSingleSystem = 1;
            if (selMissionListItem != -1) {
                if ((missionAvailData[dockedPortMissions[kComputerMissions][selMissionListItem]].flags
                     & kMissionBriefingArrow) != 0) {
                    if (briefMissionInfo[dockedPortMissions[kComputerMissions][selMissionListItem]].destStellar
                        != -1) {
                        greenMissionSyst = stellarData[briefMissionInfo[
                            dockedPortMissions[kComputerMissions][selMissionListItem]].destStellar].system;
                    } else if (briefMissionInfo[dockedPortMissions[kComputerMissions][selMissionListItem]].returnStellar
                               != -1) {
                        greenMissionSyst = stellarData[briefMissionInfo[
                            dockedPortMissions[kComputerMissions][selMissionListItem]].returnStellar].system;
                    }
                }
            }
            savedTarget = shipData->targetStellar;
            savedTargetKind = shipData->navTargetKind;
            hypergateMapMode = 0;
            SetDialogGWorld(missionDialog);
            DoSystemMap();
            greenMissionSyst = -1;
            shipData->targetStellar = savedTarget;
            shipData->navTargetKind = savedTargetKind;
            statusRedraw[kRedrawNav] = 1;
            DrawStatus();
            SetDialogGWorld(portDialog);
            RedrawDialog(portDialog);
            PortDialogUpdate();
            SetDialogGWorld(missionDialog);
            RedrawDialog(missionDialog);
        }
        if (itemHit == kItemMissionInfo) {
            FlushInput();
            count = 0;
            for (j = 0; j < kMaxActiveMissions; j++) {
                if (currentMissionObjectives[j].active != 0) {
                    if ((currentMissionObjectives[j].flags & kMissionHidden) == 0)
                        count++;
                }
            }
            if (count > 0)
                DoMissionInfoDialog();
            if (selMissionListItem != -1) {
                LoadDescription(briefingTextPtr,
                                (dockedPortMissions[kComputerMissions][selMissionListItem]
                                        + kMissionDescBase));
                MungeBriefing(1,
                              dockedPortMissions[kComputerMissions][selMissionListItem]);
            }
            SetDialogGWorld(portDialog);
            RedrawDialog(portDialog);
            PortDialogUpdate();
            SetDialogGWorld(missionDialog);
            RedrawDialog(missionDialog);
        }
        if (itemHit == kItemPlayerInfo) {
            FlushInput();
            DoPlayerInfoDialog();
            SetDialogGWorld(portDialog);
            RedrawDialog(portDialog);
            PortDialogUpdate();
            SetDialogGWorld(missionDialog);
            RedrawDialog(missionDialog);
        }
    } while (!done);
    if (missionBackgroundPic[0] != NULL) {
        QDReleaseResource(missionBackgroundPic[0]);
        missionBackgroundPic[0] = NULL;
    }
    if (missionList != NULL)
        LDispose(missionList);
    DisposeDialogNoFlash(missionDialog);
    missionDialog = NULL;
}

/* fills the mission computer's list */
// FUNCTION: EVNOVA 0x0043cc20
void SetupMissionList(void)
{
    short i;
    short count;
    int32_t len;
    Rect wideBox;
    Rect box;
    Rect cellBounds;
    short itemType;
    Handle itemHandle;
    unsigned char hasScrollbar;
    Point cellSize;
    Str255 buf;
    Point rowPt;

    selMissionListItem = 0;

    count = 0;
    for (i = 0; i < kMaxMissions; i++) {
        if (dockedPortMissions[kComputerMissions][i] != -1)
            count++;
    }

    SetDialogGWorld(missionDialog);
    GetDialogItem(missionDialog, kItemMissionList, &itemType, &itemHandle, &box);
    SetRect(&cellBounds, 0, 0, 1, count);

    TextFont(smallTextFont);
    TextSize(smallTextSize);

    cellSize.v = (ceListItemBaseHeight * 1.5); /* F12.01 */
    if (cellSize.v * count <= box.bottom - box.top) {
        hasScrollbar = 0;
        GetDialogItem(missionDialog, kItemWideList, &itemType, &itemHandle, &wideBox);
        box.right = wideBox.right;
    } else {
        hasScrollbar = 1;
    }
    cellSize.h = box.right - box.left;

    missionList = LNew(&box, &cellBounds, cellSize,
        (ListDrawProcPtr)MissionListDefinition, (CGrafPtr)missionDialog, hasScrollbar);
    LockAHandle((Handle)missionList);
    UnlockAHandle((Handle)missionList);
    LSetDrawingMode(0, missionList);

    rowPt.h = 0;
    for (rowPt.v = 0; rowPt.v < count; rowPt.v++) {
        if (dockedPortMissions[kComputerMissions][rowPt.v] != -1) {
            strncpy((char *)buf, (char *)missionName[dockedPortMissions[kComputerMissions][rowPt.v]], kNameMax);
            PtoCstr(buf);
            strncpy(briefingTextPtr, (char *)buf, kNameMax);
            MungeBriefing(1, dockedPortMissions[kComputerMissions][rowPt.v]);
            strncpy((char *)buf, briefingTextPtr, kNameMax);
        } else {
            strncpy((char *)buf, "", 3);
        }
        len = strlen((char *)buf);
        LSetCell(buf, len, rowPt, missionList);
    }

    rowPt.h = rowPt.v = 0;
    LSetSelect(1, rowPt, missionList);
    LSetDrawingMode(1, missionList);
    LAutoScroll(missionList);
}

/* which missions are offered here, in the bar and elsewhere, the greatest dispWeight first */
// FUNCTION: EVNOVA 0x0043cf00
void RandomizeMissionData(void)
{
    short i;
    short j;
    short list;
    short count;
    short saved;
    short best;
    short next;
    short n;
    short place;
    Boolean hit;

    PropagateMissionBitEffects();
    saved = missionsOutside;
    for (list = 0; list <= kMissionLists - 1; list++) {
        missionsOutside = list;
        for (i = 0; i < kMaxMissions; i++)
            dockedPortMissions[list][i] = -1;
        count = 0;
        for (i = 0; i < kMaxMissions; i++) {
            hit = 0;
            for (j = 0; j < kMaxActiveMissions; j++) {
                if (currentMissionObjectives[j].active != 0) {
                    if (currentMissions[j].misnIndex == i) {
                        hit = 1;
                        break;
                    }
                }
            }
            if (!hit) {
                if (IsMissionAvailable(i, 0)) {
                    dockedPortMissions[list][count] = i;
                    count++;
                }
            }
        }
        for (i = 0; i < kMaxMissions; i++) {
            if (dockedPortMissions[list][i] != -1)
                RandomizeOneMission(dockedPortMissions[list][i]);
        }
    }
    missionsOutside = saved;

    for (i = 0; i < kMaxMissions; i++)
        tempMissions[i] = -1;

    for (list = 0; list <= kMissionLists - 1; list++) {
        n = 0;
        for (i = 0; i < kMaxMissions; i++) {
            if (dockedPortMissions[list][i] != -1) {
                tempMissions[n] = dockedPortMissions[list][i];
                dockedPortMissions[list][i] = -1;
                /* BUG: the slot was just set to -1, so this reads missionAvailData[-1] */
                if (missionAvailData[dockedPortMissions[list][i]].dispWeight > best || n == 0)
                    best = missionAvailData[dockedPortMissions[list][i]].dispWeight;
                n++;
            }
        }
        place = 0;
        do {
            n = 0;
            for (i = 0; i < kMaxMissions; i++) {
                if (tempMissions[i] != -1) {
                    if (missionAvailData[tempMissions[i]].dispWeight >= best) {
                        dockedPortMissions[list][place] = tempMissions[i];
                        tempMissions[i] = -1;
                        place++;
                    } else if (missionAvailData[tempMissions[i]].dispWeight > next || n == 0) {
                        next = missionAvailData[tempMissions[i]].dispWeight;
                    }
                    n++;
                }
            }
            best = next;
        } while (n > 0);
    }

    n = 0;
    for (i = 0; i < kMaxMissions; i++) {
        if (dockedPortMissions[kOutsideMissions][i] != -1)
            n++;
    }
    if (n > 0)
        nextPortMission = 0;
    else
        nextPortMission = -1;
}

/* rolls its stellars, cargo and deadline into briefMissionInfo[] */
// FUNCTION: EVNOVA 0x0043d240
void RandomizeOneMission(short mission)
{
    short stellar;
    short i;
    short loc;

    if (offeringFromShip != 0) {
        loc = 0;
        for (i = 0; i < kNavSlots; i++) {
            if (systemData[shipData->curSystem].navDefault[i] != -1) {
                loc = systemData[shipData->curSystem].navDefault[i];
                break;
            }
        }
    } else {
        loc = shipData->targetStellar;
    }

    stellar = missionAvailData[mission].travelStel;
    if (stellar == -1) {
        briefMissionInfo[mission].destStellar = -1;
        briefMissionInfo[mission].destSystem = -1;
    } else {
        briefMissionInfo[mission].destStellar =
            SelectMissionStellar(stellar, loc, -1, mission);
        if (briefMissionInfo[mission].destStellar >= 0
                && briefMissionInfo[mission].destStellar < kMaxStellars) {
            briefMissionInfo[mission].destSystem = FindActiveCoLocatedSystem(
                stellarData[briefMissionInfo[mission].destStellar].system);
            if (briefMissionInfo[mission].destSystem == -1)
                briefMissionInfo[mission].destSystem =
                    FindSystemFromStellar(briefMissionInfo[mission].destStellar);
        } else {
            briefMissionInfo[mission].destSystem = -1;
        }
    }

    stellar = missionAvailData[mission].returnStel;
    if (stellar == -1) {
        briefMissionInfo[mission].returnStellar = briefMissionInfo[mission].destStellar;
    } else {
        briefMissionInfo[mission].returnStellar =
            SelectMissionStellar(stellar, loc,
                         briefMissionInfo[mission].destStellar, mission);
    }
    if (briefMissionInfo[mission].returnStellar >= 0
            && briefMissionInfo[mission].returnStellar < kMaxStellars) {
        briefMissionInfo[mission].returnSystem =
            stellarData[briefMissionInfo[mission].returnStellar].system;
        if (briefMissionInfo[mission].returnSystem == -1)
            briefMissionInfo[mission].returnSystem =
                FindSystemFromStellar(briefMissionInfo[mission].returnStellar);
    } else {
        briefMissionInfo[mission].returnSystem = -1;
    }

    briefMissionInfo[mission].cargoType = SelectMissionCargoType(missionAvailData[mission].cargoType);
    briefMissionInfo[mission].cargoUnits = SelectMissionCargoQty(missionAvailData[mission].cargoQty);
    briefMissionInfo[mission].payment = missionAvailData[mission].payment;
    SetMissionDeadline(&briefMissionInfo[mission].dueDate,
                  missionAvailData[mission].timeLimit);
}

#define kRandomCargo    1000

/* kRandomCargo: any */
// FUNCTION: EVNOVA 0x0043d490
short SelectMissionCargoType(short choice)
{
    if (choice >= 0 && choice < kRandomCargo)
        return choice;
    if (choice == kRandomCargo)
        return Rand(kCargoTypes);
    return -1;
}

/* below -1: around that many */
// FUNCTION: EVNOVA 0x0043d4c0
short SelectMissionCargoQty(short choice)
{
    short spread;

    if (choice >= 0)
        return choice;
    if (choice <= -2) {
        spread = abs(choice);
        return Rand(spread) + spread / 2;
    }
    return 0;
}

/* ends the warning: the stellar taken in place of the one asked for */
#define LogFallbackStellar(stellar) \
    { \
        if ((stellar) != kStellarNone) { \
            crashlog_print(", using "); \
            crashlog_print_pstr((StringPtr)stellarData[stellar].name); \
            crashlog_print(" instead"); \
        } \
        crashlog_print("\n"); \
    }

/* sel: as in the resource; loc: where it is offered, the answer when all others fail; avoid: the one to leave out */
// FUNCTION: EVNOVA 0x0043d510
short SelectMissionStellar(short sel, short loc, short avoid, short mission)
{
    short i;
    short stellar;
    short count;
    Boolean allowUninhabited;
    Boolean ok;

    stellar = loc;
    if (sel == kStellarNone || sel == kStellarNoneAlt) {
        stellar = loc; /* again */
    } else {
        if (sel == kStellarRandom) {
            count = 0;
            for (i = 0; i < kMaxStellars; i++) {
                if (i != avoid && i != loc
                        && stellarData[i].loaded
                        && StellarIsNormalLandable(&stellarData[i])
                        && (stellarData[i].flags & kSpobUninhabited) == 0
                        && StellarsAreDistant(i, loc))
                    count++;
                if (count >= 1)
                    break;
            }
            if (count <= 0) {
                LogWarning("mission", mission, "failed to find a valid nontransient random stellar");
                LogFallbackStellar(loc);
                return loc;
            } else {
                /* BUG: the distance term tests the scan's leftover i, not the rolled stellar */
                do {
                    stellar = Rand(kMaxStellars);
                } while (stellar == avoid || stellar == loc
                        || !stellarData[stellar].loaded
                        || !SystemVisible(stellarData[stellar].system)
                        || !StellarIsNormalLandable(&stellarData[stellar])
                        || (stellarData[stellar].flags & kSpobUninhabited) != 0
                        || (stellarData[stellar].flags & kSpobIsStation) != 0
                        || !StellarsAreDistant(i, loc));
            }
        }
        if (sel == kStellarRandomUninh) {
            count = 0;
            for (i = 0; i < kMaxStellars; i++) {
                if (i != avoid && i != loc
                        && stellarData[i].loaded
                        && SystemVisible(stellarData[i].system)
                        && (stellarData[i].flags & kSpobUninhabited) != 0
                        && StellarIsNormalLandable(&stellarData[i])
                        && (stellarData[i].flags & kSpobIsStation) == 0
                        && StellarsAreDistant(i, loc))
                    count++;
                if (count >= 1)
                    break;
            }
            if (count <= 0) {
                LogWarning("mission", mission,
                           "failed to find a valid nontransient random uninhabited stellar");
                LogFallbackStellar(loc);
                return loc;
            } else {
                do {
                    stellar = Rand(kMaxStellars);
                } while (stellar == avoid || stellar == loc
                        || !stellarData[stellar].loaded
                        || !SystemVisible(stellarData[stellar].system)
                        || (stellarData[stellar].flags & kSpobUninhabited) == 0
                        || !StellarIsNormalLandable(&stellarData[stellar])
                        || (stellarData[stellar].flags & kSpobIsStation) != 0
                        || !StellarsAreDistant(stellar, loc));
            }
        }
        if (sel > 0 && sel < kFirstResourceID) {
            LogWarning("mission", mission, "failed to find stellar with ID of ");
            crashlog_print_num(sel);
            crashlog_print("\n");
            return loc;
        }
        if (sel >= kFirstResourceID && sel < kFirstResourceID + kMaxStellars) {
            stellar = sel - kFirstResourceID;
        }
        /* 9999 is a stellar of no government */
        if (sel >= kSelIndependent && sel < kSelAllied) {
            allowUninhabited = 0;
            if (sel >= kSelGovt
                    && (govtData[sel - kSelGovt].flags & kGovtAlwaysDisabled) != 0)
                allowUninhabited = 1;
            count = 0;
            for (i = 0; i < kMaxStellars; i++) {
                if (i != avoid && i != loc
                        && stellarData[i].loaded
                        && SystemVisible(stellarData[i].system)
                        && stellarData[i].govt == sel - kSelGovt
                        && ((stellarData[i].flags & kSpobUninhabited) == 0 || allowUninhabited)
                        && StellarIsNormalLandable(&stellarData[i])
                        && StellarsAreDistant(i, loc))
                    count++;
                if (count >= 1)
                    break;
            }
            if (count <= 0) {
                LogWarning("mission", mission, "failed to find a valid nontransient random stellar of govt ");
                crashlog_print_num(sel - kSelGovt + kFirstResourceID);
                LogFallbackStellar(loc);
                return loc;
            } else {
                do {
                    stellar = Rand(kMaxStellars);
                } while (stellar == avoid || stellar == loc
                        || !stellarData[stellar].loaded
                        || !SystemVisible(stellarData[stellar].system)
                        || stellarData[stellar].govt != sel - kSelGovt
                        || ((stellarData[stellar].flags & kSpobUninhabited) != 0 && !allowUninhabited)
                        || !StellarIsNormalLandable(&stellarData[stellar])
                        || !StellarsAreDistant(stellar, loc));
            }
        }
        if (sel >= kSelAllied && sel < kSelNotGovt) {
            count = 0;
            for (i = 0; i < kMaxStellars; i++) {
                ok = 0;
                if (stellarData[i].govt != -1
                        && stellarData[i].govt != sel - kSelAllied) {
                    if (systemData[i].govt == sel - kSelAllied) /* BUG: i is a stellar, not a system */
                        ok = 1;
                    if (GovtAllies(stellarData[i].govt, sel - kSelAllied))
                        ok = 1;
                }
                if (i != avoid && i != loc
                        && stellarData[i].loaded
                        && SystemVisible(stellarData[i].system)
                        && ok
                        && (stellarData[i].flags & kSpobUninhabited) == 0
                        && StellarIsNormalLandable(&stellarData[i])
                        && StellarsAreDistant(i, loc))
                    count++;
                if (count >= 1)
                    break;
            }
            if (count <= 0) {
                LogWarning("mission", mission,
                           "failed to find a valid nontransient random stellar allied with govt ");
                crashlog_print_num(sel - kSelAllied + kFirstResourceID);
                LogFallbackStellar(loc);
                return loc;
            } else {
                do {
                    stellar = Rand(kMaxStellars);
                    ok = 0;
                    if (stellarData[stellar].govt != -1
                            && stellarData[stellar].govt != sel - kSelAllied) {
                        if (systemData[stellar].govt == sel - kSelAllied) /* BUG: a stellar, not a system */
                            ok = 1;
                        if (GovtAllies(stellarData[stellar].govt, sel - kSelAllied))
                            ok = 1;
                    }
                } while (stellar == avoid || stellar == loc
                        || !stellarData[stellar].loaded
                        || !SystemVisible(stellarData[stellar].system)
                        || !ok
                        || (stellarData[stellar].flags & kSpobUninhabited) != 0
                        || !StellarIsNormalLandable(&stellarData[stellar])
                        || !StellarsAreDistant(stellar, loc));
            }
        }
        if (sel >= kSelNotGovt && sel < kSelEnemy) {
            count = 0;
            for (i = 0; i < kMaxStellars; i++) {
                if (i != avoid && i != loc
                        && stellarData[i].loaded
                        && SystemVisible(stellarData[i].system)
                        && stellarData[i].govt != sel - kSelNotGovt
                        && (stellarData[i].flags & kSpobUninhabited) == 0
                        && StellarIsNormalLandable(&stellarData[i])
                        && StellarsAreDistant(i, loc))
                    count++;
                if (count >= 1)
                    break;
            }
            if (count <= 0) {
                LogWarning("mission", mission,
                           "failed to find a valid nontransient random stellar not of govt ");
                crashlog_print_num(sel - kSelNotGovt + kFirstResourceID);
                LogFallbackStellar(loc);
                return loc;
            }
            do {
                stellar = Rand(kMaxStellars);
            } while (stellar == avoid
                    || !stellarData[stellar].loaded
                    || !SystemVisible(stellarData[stellar].system)
                    || stellarData[stellar].govt == sel - kSelNotGovt
                    || (stellarData[stellar].flags & kSpobUninhabited) != 0
                    || !StellarIsNormalLandable(&stellarData[stellar])
                    || !StellarsAreDistant(stellar, loc));
        }
        if (sel >= kSelEnemy && sel < kSelClass) {
            count = 0;
            for (i = 0; i < kMaxStellars; i++) {
                ok = 0;
                if (stellarData[i].govt != -1
                        && stellarData[i].govt != sel - kSelEnemy) {
                    if (GovtEnemies(stellarData[i].govt, sel - kSelEnemy))
                        ok = 1;
                }
                if (i != avoid && i != loc
                        && stellarData[i].loaded
                        && SystemVisible(stellarData[i].system)
                        && ok
                        && (stellarData[i].flags & kSpobUninhabited) == 0
                        && StellarIsNormalLandable(&stellarData[i])
                        && StellarsAreDistant(i, loc))
                    count++;
                if (count >= 1)
                    break;
            }
            if (count <= 0) {
                LogWarning("mission", mission,
                           "failed to find a valid nontransient random stellar that is enemy of govt ");
                crashlog_print_num(sel - kSelEnemy + kFirstResourceID);
                LogFallbackStellar(loc);
                return loc;
            } else {
                do {
                    stellar = Rand(kMaxStellars);
                    ok = 0;
                    if (stellarData[stellar].govt != -1
                            && stellarData[stellar].govt != sel - kSelEnemy) {
                        if (GovtEnemies(stellarData[stellar].govt, sel - kSelEnemy))
                            ok = 1;
                    }
                } while (stellar == avoid || stellar == loc
                        || !stellarData[stellar].loaded
                        || !SystemVisible(stellarData[stellar].system)
                        || !ok
                        || (stellarData[stellar].flags & kSpobUninhabited) != 0
                        || !StellarIsNormalLandable(&stellarData[stellar])
                        || !StellarsAreDistant(stellar, loc));
            }
        }
        if (sel >= kSelClass && sel < kSelNotClass) {
            /* BUG: an exact govt match is rejected, so the band never picks the govt it names */
            count = 0;
            for (i = 0; i < kMaxStellars; i++) {
                ok = 0;
                if (stellarData[i].govt != -1
                        && stellarData[i].govt != sel - kSelClass) {
                    if (GovtSharedClass(stellarData[i].govt, sel - kSelClass))
                        ok = 1;
                }
                if (i != avoid && i != loc
                        && stellarData[i].loaded
                        && SystemVisible(stellarData[i].system)
                        && ok
                        && (stellarData[i].flags & kSpobUninhabited) == 0
                        && StellarIsNormalLandable(&stellarData[i])
                        && StellarsAreDistant(i, loc))
                    count++;
                if (count >= 1)
                    break;
            }
            if (count <= 0) {
                LogWarning("mission", mission, "failed to find a valid nontransient random stellar of govt ");
                crashlog_print_num(sel - kSelClass + kFirstResourceID);
                crashlog_print(" or a govt of same class");
                LogFallbackStellar(loc);
                return loc;
            } else {
                do {
                    stellar = Rand(kMaxStellars);
                    ok = 0;
                    if (stellarData[stellar].govt != -1
                            && stellarData[stellar].govt != sel - kSelClass) {
                        if (GovtSharedClass(stellarData[stellar].govt, sel - kSelClass))
                            ok = 1;
                    }
                } while (stellar == avoid || stellar == loc
                        || !stellarData[stellar].loaded
                        || !SystemVisible(stellarData[stellar].system)
                        || !ok
                        || (stellarData[stellar].flags & kSpobUninhabited) != 0
                        || !StellarIsNormalLandable(&stellarData[stellar])
                        || !StellarsAreDistant(stellar, loc));
            }
        }
        if (sel >= kSelNotClass && sel < kSelEnd) {
            count = 0;
            for (i = 0; i < kMaxStellars; i++) {
                ok = 0;
                if (stellarData[i].govt != -1
                        && stellarData[i].govt != sel - kSelNotClass) {
                    if (!GovtSharedClass(stellarData[i].govt, sel - kSelNotClass))
                        ok = 1;
                }
                if (i != avoid && i != loc
                        && stellarData[i].loaded
                        && SystemVisible(stellarData[i].system)
                        && ok
                        && (stellarData[i].flags & kSpobUninhabited) == 0
                        && StellarIsNormalLandable(&stellarData[i])
                        && StellarsAreDistant(i, loc))
                    count++;
                if (count >= 1)
                    break;
            }
            if (count <= 0) {
                LogWarning("mission", mission,
                           "failed to find a valid nontransient random stellar not of govt ");
                crashlog_print_num(sel - kSelNotClass + kFirstResourceID);
                crashlog_print(" or a govt of same class");
                LogFallbackStellar(loc);
                return loc;
            }
            do {
                stellar = Rand(kMaxStellars);
                ok = 0;
                if (stellarData[stellar].govt != -1
                        && stellarData[stellar].govt != sel - kSelNotClass) {
                    if (!GovtSharedClass(stellarData[stellar].govt,
                            sel - kSelNotClass))
                        ok = 1;
                }
            } while (stellar == avoid || stellar == loc
                    || !stellarData[stellar].loaded
                    || !SystemVisible(stellarData[stellar].system)
                    || !ok
                    || (stellarData[stellar].flags & kSpobUninhabited) != 0
                    || !StellarIsNormalLandable(&stellarData[stellar])
                    || !StellarsAreDistant(stellar, loc));
        }
    }
    return stellar;
}

/* the same question twice: SystemVisible answers loaded */
#define IsActiveSystem(sys) (systemData[sys].loaded && SystemVisible(sys))
#define IsAwayFromPlayer(sys) \
    (FindFirstCoLocatedSystem(sys) != FindFirstCoLocatedSystem(shipData->curSystem))
#define kNoSystem -1

/* sel: as in the resource */
// FUNCTION: EVNOVA 0x0043e6f0
short SelectMissionSystem(short sel, short curSystem)
{
    short sys;
    short i;
    short count;
    Boolean ok;
    short link;
    short j;

    sys = curSystem;
    if (sel == kSystemRandom) {
        count = 0;
        for (i = 0; i < kMaxSystems; i++) {
            if (IsActiveSystem(i) && IsAwayFromPlayer(i))
                count++;
            if (count >= 1)
                break;
        }
        if (count <= 0) {
            return kNoSystem;
        } else {
            do {
                sys = Rand(kMaxSystems);
            } while (!IsActiveSystem(sys) || !IsAwayFromPlayer(sys));
        }
    } else if (sel == kSystemAdjacent) {
        /* BUG: hangs when no adjacent system is visible */
        while (1) {
            j = Rand(kMaxSystemLinks);
            if (systemData[curSystem].links[j] != -1) {
                link = FindActiveCoLocatedSystem(systemData[curSystem].links[j]);
                if (link != -1 && SystemVisible(link))
                    break;
            }
        }
        sys = link;
    } else if (sel >= kFirstResourceID && sel < kFirstResourceID + kMaxSystems) {
        sys = sel - kFirstResourceID;
    } else if (sel >= kSelIndependent && sel < kSelAllied) {
        count = 0;
        for (i = 0; i < kMaxSystems; i++) {
            if (IsActiveSystem(i) && systemData[i].govt == sel - kSelGovt && IsAwayFromPlayer(i))
                count++;
            if (count >= 1)
                break;
        }
        if (count <= 0) {
            return kNoSystem;
        } else {
            do {
                sys = Rand(kMaxSystems);
            } while (!IsActiveSystem(sys) || systemData[sys].govt != sel - kSelGovt
                     || !IsAwayFromPlayer(sys));
        }
    } else if (sel >= kSelAllied && sel < kSelNotGovt) {
        count = 0;
        for (i = 0; i < kMaxSystems; i++) {
            ok = 0;
            if (GovtAllies(systemData[i].govt, sel - kSelAllied))
                ok = 1;
            if (IsActiveSystem(i) && ok && IsAwayFromPlayer(i))
                count++;
            if (count >= 1)
                break;
        }
        if (count <= 0) {
            return kNoSystem;
        } else {
            do {
                sys = Rand(kMaxSystems);
                ok = 0;
                if (systemData[sys].govt >= 0
                        /* BUG: the count above takes the government's own systems too: hangs when there are no others */
                        && systemData[sys].govt != sel - kSelAllied) {
                    if (GovtAllies(systemData[sys].govt, sel - kSelAllied))
                        ok = 1;
                }
            } while (!IsActiveSystem(sys) || !ok || !IsAwayFromPlayer(sys));
        }
    } else if (sel >= kSelNotGovt && sel < kSelEnemy) {
        count = 0;
        for (i = 0; i < kMaxSystems; i++) {
            if (IsActiveSystem(i) && systemData[i].govt != sel - kSelNotGovt && IsAwayFromPlayer(i))
                count++;
            if (count >= 1)
                break;
        }
        if (count <= 0) {
            return kNoSystem;
        } else {
            do {
                sys = Rand(kMaxSystems);
                ok = 0;
            } while (!IsActiveSystem(sys) || systemData[sys].govt == sel - kSelNotGovt
                     || !IsAwayFromPlayer(sys));
        }
    } else if (sel >= kSelEnemy && sel < kSelClass) {
        count = 0;
        for (i = 0; i < kMaxSystems; i++) {
            ok = 0;
            if (GovtEnemies(systemData[i].govt, sel - kSelEnemy))
                ok = 1;
            if (IsActiveSystem(i) && ok && IsAwayFromPlayer(i))
                count++;
            if (count >= 1)
                break;
        }
        if (count <= 0) {
            return kNoSystem;
        } else {
            do {
                sys = Rand(kMaxSystems);
                ok = 0;
                if (GovtEnemies(systemData[sys].govt, sel - kSelEnemy))
                    ok = 1;
            } while (!IsActiveSystem(sys) || !ok || !IsAwayFromPlayer(sys));
        }
    } else if (sel >= kSelClass && sel < kSelNotClass) {
        count = 0;
        for (i = 0; i < kMaxSystems; i++) {
            ok = 0;
            if (GovtSharedClass(systemData[i].govt, sel - kSelClass))
                ok = 1;
            if (IsActiveSystem(i) && ok && IsAwayFromPlayer(i))
                count++;
            if (count >= 1)
                break;
        }
        if (count <= 0) {
            return kNoSystem;
        } else {
            do {
                sys = Rand(kMaxSystems);
                ok = 0;
                if (GovtSharedClass(systemData[sys].govt, sel - kSelClass))
                    ok = 1;
            } while (!IsActiveSystem(sys) || !ok || !IsAwayFromPlayer(sys));
        }
    } else if (sel >= kSelNotClass && sel < kSelEnd) {
        count = 0;
        for (i = 0; i < kMaxSystems; i++) {
            ok = 0;
            if (!GovtSharedClass(systemData[i].govt, sel - kSelNotClass))
                ok = 1;
            if (IsActiveSystem(i) && ok && IsAwayFromPlayer(i))
                count++;
            if (count >= 1)
                break;
        }
        if (count <= 0) {
            return kNoSystem;
        } else {
            do {
                sys = Rand(kMaxSystems);
                ok = 0;
                if (!GovtSharedClass(systemData[sys].govt, sel - kSelNotClass))
                    ok = 1;
            } while (!IsActiveSystem(sys) || !ok || !IsAwayFromPlayer(sys));
        }
    }
    return sys;
}

/* days of 0 or below leave out as it is */
// FUNCTION: EVNOVA 0x0043f080
void SetMissionDeadline(DateTimeRec *out, short days)
{
    GameDate d;
    short i;

    d.month = gameTime.month;
    d.day = gameTime.day;
    d.year = gameTime.year;
    if (days <= 0)
        return;
    for (i = 0; i < days; i++)
        IncrementDate(&d, 0);
    out->month = d.month;
    out->day = d.day;
    out->year = d.year;
}

#define kBriefingTextMax    8190
#define kMissionNameMax     127

/* a text of the active mission in slot, by the ID of its description */
#define ShowMissionText(slot, desc) \
    (strncpy(briefingTextPtr, "", 3), \
     LoadDescription(briefingTextPtr, desc), \
     MungeBriefing(0, slot), \
     strncpy(textShowString, briefingTextPtr, kBriefingTextMax), \
     ShowTextDialog(0, 0, 1))

/* pay below this takes the rest from the player */
#define kMissionCostFloor   (-50000)

/* false: no free slot or no room for the cargo */
// FUNCTION: EVNOVA 0x0043f100
Boolean DoMissionAccept(short mission)
{
    short i;
    short n;
    short savedVenue;
    short slot;
    short list[kMaxMissions];

    slot = -1;
    for (i = 0; i < kMaxActiveMissions; i++) {
        if (currentMissionObjectives[i].active == 0) {
            slot = i;
            break;
        }
    }
    if (slot == -1)
        return 0;

    if (briefMissionInfo[mission].cargoUnits > 0) {
        if (ShipTotalHolds() < briefMissionInfo[mission].cargoUnits) {
            strcpy(textShowString, "");
            StrcatIndCString(textShowString, kGameStrList, kStrAcceptNoCargoSpace);
            ShowTextDialog(0, 0, 0);
            return 0;
        }
        if (TotalMissionCargoSpace() < briefMissionInfo[mission].cargoUnits) {
            strcpy(textShowString, "");
            StrcatIndCString(textShowString, kGameStrList, kStrAcceptNoFreeSpace);
            ShowTextDialog(0, 0, 0);
            return 0;
        }
    }

    currentMissionObjectives[slot].active = 1;
    currentMissionObjectives[slot].missionFailed = 0;
    currentMissionObjectives[slot].travelObjComplete = 0;
    currentMissionObjectives[slot].shipObjComplete = 0;
    currentMissions[slot].specialShipsKilled = 0;
    currentMissions[slot].specialShipsJumpedOut = 0;
    currentMissions[slot].specialShipsJumpedIn = 0;
    currentMissions[slot].specialShipsBoarded = 0;
    currentMissions[slot].specialShipsDisabled = 0;
    strncpy(currentMissions[slot].name, (char *)missionName[mission], kMissionNameMax);
    LoadCurrentMissionData(mission, slot);
    currentMissions[slot].misnIndex = mission;
    if (currentMissions[slot].timeLeft > 0)
        SetMissionDeadline(&currentMissionObjectives[slot].dueDate, currentMissions[slot].timeLeft);
    currentMissionObjectives[slot].flags = currentMissions[slot].flags;
    crashlog_mission_bit_set("beginning mission", currentMissions[slot].name, 1,
                             currentMissions[slot].misnIndex + kFirstResourceID,
                             currentMissions[slot].beginSetString);
    EvalCurrentMissionBitSetString(currentMissions[slot].beginSetString, slot);
    if (currentMissions[slot].pay < kMissionCostFloor) {
        shipData->credits -= kMissionCostFloor - currentMissions[slot].pay;
        if (shipData->credits < 0)
            shipData->credits = 0;
        statusRedraw[kRedrawCargo] = 1;
    }
    if (missionDialog != NULL)
        SetDialogVisible(missionDialog, 0);
    if (currentMissions[slot].briefDesc != -1) {
        strncpy(briefingTextPtr, "", 3);
        LoadDescription(briefingTextPtr, currentMissions[slot].briefDesc);
        MungeBriefing(0, slot);
        strncpy(textShowString, briefingTextPtr, kBriefingTextMax);
        if (missionDialog != NULL)
            SetDialogVisible(missionDialog, 0);
        greenMissionSyst = -1;
        multiArrowsOnSingleSystem = 1;
        if (currentMissions[slot].flags & kMissionBriefingArrow) {
            if (currentMissions[slot].destStellar != -1)
                greenMissionSyst = stellarData[currentMissions[slot].destStellar].system;
            else if (currentMissions[slot].returnStellar != -1)
                greenMissionSyst = stellarData[currentMissions[slot].returnStellar].system;
        }
        if (portDialog != NULL && !offeringFromShip)
            PortDialogUpdate();
        ShowTextDialog(1, 0, 1);
        greenMissionSyst = -1;
    }
    if (currentMissions[slot].pickupMode == kPickupAtStart) {
        currentMissions[slot].cargoLoaded = 1;
        if (currentMissions[slot].loadCargoDesc != -1) {
            ShowMissionText(slot, currentMissions[slot].loadCargoDesc);
            RefreshSAT();
        }
    }
    if ((currentMissions[slot].destStellar == shipData->targetStellar && missionDialog != NULL)
        || currentMissions[slot].destStellar == -1)
        currentMissionObjectives[slot].travelObjComplete = 1;
    if (!offeringFromShip && missionDialog != NULL) {
        savedVenue = missionsOutside;
        for (missionsOutside = 0; missionsOutside <= kMissionLists - 1; missionsOutside++) {
            n = 0;
            for (i = 0; i < kMaxMissions; i++)
                list[i] = -1;
            for (i = 0; i < kMaxMissions; i++) {
                if (mission != dockedPortMissions[missionsOutside][i]
                    && dockedPortMissions[missionsOutside][i] != -1) {
                    if (IsMissionAvailable(dockedPortMissions[missionsOutside][i], 1)) {
                        list[n] = dockedPortMissions[missionsOutside][i];
                        n++;
                    } else {
                        crashlog_print("suppressing previously available mission ");
                        crashlog_print_num(dockedPortMissions[missionsOutside][i] + kFirstResourceID);
                        crashlog_print("\n");
                    }
                }
            }
            for (i = 0; i < kMaxMissions; i++)
                dockedPortMissions[missionsOutside][i] = list[i];
        }
        missionsOutside = savedVenue;
    }
    if (playerIsLanded && !offeringFromShip
        && (currentMissions[slot].flags & kMissionAutoAbort)
        && currentMissionObjectives[slot].travelObjComplete
        && currentMissions[slot].specialShipCount == 0
        && currentMissions[slot].returnStellar == -1)
        AutoAbortMission(slot);
    missionRandom[mission] = 0;
    return 1;
}

/* copies the resource and what was rolled into slot */
// FUNCTION: EVNOVA 0x0043f8c0
void LoadCurrentMissionData(short mission, short slot)
{
    short strCount;
    Str255 buf;
    Handle h;
    short n;

    currentMissions[slot].destStellar = briefMissionInfo[mission].destStellar;
    currentMissions[slot].returnStellar = briefMissionInfo[mission].returnStellar;
    currentMissions[slot].cargoType = briefMissionInfo[mission].cargoType;
    currentMissions[slot].cargoQty = briefMissionInfo[mission].cargoUnits;

    missionFileHand = (MisnRes **)GetResource(kMisnType, mission + kFirstResourceID);
    if (missionFileHand != NULL) {
        LockAHandle((Handle)missionFileHand);
        currentMissions[slot].flags = (*missionFileHand)->flags;
        currentMissions[slot].flags2 = (*missionFileHand)->flags2;
        currentMissions[slot].pickupMode = (*missionFileHand)->pickupMode;
        currentMissions[slot].dropoffMode = (*missionFileHand)->dropOffMode;
        currentMissions[slot].scanMask = (*missionFileHand)->scanMask;
        currentMissions[slot].pay = (*missionFileHand)->payVal;
        currentMissions[slot].specialShipCount = (*missionFileHand)->shipCount;
        currentMissions[slot].initialShipCount = currentMissions[slot].specialShipCount;
        currentMissions[slot].specialShipDude = (*missionFileHand)->shipDude;
        if (currentMissions[slot].specialShipDude > 0)
            currentMissions[slot].specialShipDude -= kFirstResourceID;
        currentMissions[slot].specialShipGoal = (*missionFileHand)->shipGoal;
        currentMissions[slot].specialShipBehavior = (*missionFileHand)->shipBehav;
        currentMissions[slot].specialShipStart = (*missionFileHand)->shipStart;
        if ((currentMissions[slot].flags & kMissionFixedShipType)
                && currentMissions[slot].specialShipDude >= 0) {
            currentMissions[slot].specialShipPreselectType =
                SelectShipFieldFromDude(&dudeData[currentMissions[slot].specialShipDude], 0);
            if (currentMissions[slot].specialShipPreselectType == -1)
                currentMissions[slot].specialShipPreselectType =
                    SelectShipFieldFromDude(&dudeData[currentMissions[slot].specialShipDude], 1);
        } else {
            currentMissions[slot].specialShipPreselectType = -1;
        }
        currentMissions[slot].compGovt = (*missionFileHand)->compGovt;
        currentMissions[slot].compReward = (*missionFileHand)->compReward;
        if (currentMissions[slot].compGovt >= kFirstResourceID
            && currentMissions[slot].compGovt < kFirstResourceID + kMaxGovts)
            currentMissions[slot].compGovt -= kFirstResourceID;
        else
            currentMissions[slot].compGovt = -1;
        if (currentMissions[slot].compGovt < 0 || currentMissions[slot].compGovt >= kMaxGovts)
            currentMissions[slot].compReward = 0;
        currentMissions[slot].briefDesc = (*missionFileHand)->briefText;
        currentMissions[slot].quickBriefDesc = (*missionFileHand)->quickBrief;
        currentMissions[slot].loadCargoDesc = (*missionFileHand)->loadCargText;
        currentMissions[slot].dropCargoDesc = (*missionFileHand)->dumpCargoText;
        currentMissions[slot].compDesc = (*missionFileHand)->compText;
        currentMissions[slot].failDesc = (*missionFileHand)->failText;
        currentMissions[slot].shipDoneDesc = (*missionFileHand)->shipDoneText;
        currentMissions[slot].refuseDesc = (*missionFileHand)->refuseText;
        currentMissions[slot].timeLeft = (*missionFileHand)->timeLimit;
        currentMissions[slot].datePostIncrement = (*missionFileHand)->datePostInc;
        if (currentMissions[slot].briefDesc <= 0)
            currentMissions[slot].briefDesc = -1;
        if (currentMissions[slot].quickBriefDesc <= 0)
            currentMissions[slot].quickBriefDesc = -1;
        if (currentMissions[slot].loadCargoDesc <= 0)
            currentMissions[slot].loadCargoDesc = -1;
        if (currentMissions[slot].dropCargoDesc <= 0)
            currentMissions[slot].dropCargoDesc = -1;
        if (currentMissions[slot].compDesc <= 0)
            currentMissions[slot].compDesc = -1;
        if (currentMissions[slot].failDesc <= 0)
            currentMissions[slot].failDesc = -1;
        if (currentMissions[slot].shipDoneDesc <= 0)
            currentMissions[slot].shipDoneDesc = -1;
        if (currentMissions[slot].refuseDesc <= 0)
            currentMissions[slot].refuseDesc = -1;
        currentMissions[slot].auxShipDude = (*missionFileHand)->auxShipDude;
        currentMissions[slot].auxShipCount = (*missionFileHand)->auxShipCount;
        currentMissions[slot].auxShipSyst = (*missionFileHand)->auxShipSyst;
        currentMissions[slot].auxShipDelay = RollAuxShipDelay();
        currentMissions[slot].auxShipsLeft = currentMissions[slot].auxShipCount;
        if (currentMissions[slot].auxShipDude >= kFirstResourceID
            && currentMissions[slot].auxShipDude < kFirstResourceID + kMaxDudes) {
            currentMissions[slot].auxShipDude -= kFirstResourceID;
        } else {
            currentMissions[slot].auxShipDude = -1;
            currentMissions[slot].auxShipCount = 0;
        }
        if (currentMissions[slot].auxShipCount <= 0) {
            currentMissions[slot].auxShipCount = -1;
            currentMissions[slot].auxShipsLeft = -1;
        }
        if (currentMissions[slot].specialShipStart > 0) {
            if (currentMissions[slot].specialShipBehavior == kShipBehavProtectPlayer
                && currentMissions[slot].specialShipGoal == kMissionGoalEscort)
                currentMissions[slot].shipDelay = 30;
            else
                currentMissions[slot].shipDelay = Rand(100) + 100;
        } else {
            currentMissions[slot].shipDelay = -1;
        }
        currentMissions[slot].specialShipNameStrID = -1;
        currentMissions[slot].specialShipNameIndex = -1;
        currentMissions[slot].specialShipSubtitleStrID = -1;
        currentMissions[slot].specialShipSubtitleIndex = -1;
        if (currentMissions[slot].timeLeft <= 0)
            currentMissions[slot].timeLeft = kNoTimeLimit;
        if ((*missionFileHand)->canAbort != 0)
            currentMissions[slot].canAbort = 1;
        else
            currentMissions[slot].canAbort = 0;
        n = (*missionFileHand)->shipSyst;
        if (n == kSystemCurrent) {
            currentMissions[slot].specialShipSyst = shipData->curSystem;
        } else if (n == kSystemRandom) {
            currentMissions[slot].specialShipSyst = SelectMissionSystem(n, shipData->curSystem);
        } else if (n == kSystemOfTravelStel) {
            if (briefMissionInfo[mission].destStellar >= 0
                    && briefMissionInfo[mission].destStellar < kMaxStellars) {
                currentMissions[slot].specialShipSyst =
                    stellarData[briefMissionInfo[mission].destStellar].system;
            } else if (briefMissionInfo[mission].returnStellar >= 0
                    && briefMissionInfo[mission].returnStellar < kMaxStellars) {
                currentMissions[slot].specialShipSyst =
                    stellarData[briefMissionInfo[mission].returnStellar].system;
            } else {
                currentMissions[slot].specialShipSyst = -1;
                LogWarning("mission", mission,
                           "failed to find a suitable system for special ships (TravelStel doesn't exist!)\n");
            }
        } else if (n == kSystemOfReturnStel) {
            if (briefMissionInfo[mission].returnStellar >= 0
                    && briefMissionInfo[mission].returnStellar < kMaxStellars) {
                currentMissions[slot].specialShipSyst =
                    stellarData[briefMissionInfo[mission].returnStellar].system;
            } else {
                currentMissions[slot].specialShipSyst = -1;
                LogWarning("mission", mission,
                           "failed to find a suitable system for special ships (ReturnStel doesn't exist!)\n");
            }
        } else if (n == kSystemWithPlayer) {
            currentMissions[slot].specialShipSyst = kSystemWithPlayer;
        } else if (n == kSystemAdjacent || n >= kSelIndependent) {
            currentMissions[slot].specialShipSyst = SelectMissionSystem(n, shipData->curSystem);
        } else if (n >= kFirstResourceID) {
            currentMissions[slot].specialShipSyst = n - kFirstResourceID;
        } else {
            if (currentMissions[slot].specialShipCount > 0) {
                LogWarning("mission", mission, "contained invalid special ship system reference\n");
            }
            currentMissions[slot].specialShipSyst = -1;
        }
        strncpy(currentMissions[slot].shipName, (char *)"\p", 3);
        strncpy(currentMissions[slot].shipSubtitle, (char *)"\p", 3);
        if ((*missionFileHand)->shipNameID != -1) {
            currentMissions[slot].specialShipNameStrID = (*missionFileHand)->shipNameID;
            h = GetResource(kStringListType, currentMissions[slot].specialShipNameStrID);
            if (h != NULL) {
                LockAHandle(h);
                strCount = SwapEndianShort((const unsigned short *)*h);
                UnlockAHandle(h);
                ReleaseResource(h);
                n = Rand(strCount) + 1;
                GetIndString(buf, (*missionFileHand)->shipNameID, n);
                strncpy(currentMissions[slot].shipName, (char *)buf, kTokenMax);
                currentMissions[slot].specialShipNameIndex = n;
            }
        }
        if ((*missionFileHand)->shipSubtitle != -1) {
            currentMissions[slot].specialShipSubtitleStrID = (*missionFileHand)->shipSubtitle;
            h = GetResource(kStringListType, currentMissions[slot].specialShipSubtitleStrID);
            if (h != NULL) {
                LockAHandle(h);
                strCount = SwapEndianShort((const unsigned short *)*h);
                UnlockAHandle(h);
                ReleaseResource(h);
                n = Rand(strCount) + 1;
                GetIndString(buf, (*missionFileHand)->shipSubtitle, n);
                strncpy(currentMissions[slot].shipSubtitle, (char *)buf, kTokenMax);
                currentMissions[slot].specialShipSubtitleIndex = n;
            }
        }
        strcpy(currentMissions[slot].beginSetString, (*missionFileHand)->onAccept);
        strcpy(currentMissions[slot].refuseSetString, (*missionFileHand)->onRefuse);
        strcpy(currentMissions[slot].succSetString, (*missionFileHand)->onSuccess);
        strcpy(currentMissions[slot].failSetString, (*missionFileHand)->onFailure);
        strcpy(currentMissions[slot].abortSetString, (*missionFileHand)->onAbort);
        strcpy(currentMissions[slot].shipDoneSetString, (*missionFileHand)->onShipDone);
        currentMissions[slot].cargoLoaded = 0;
        currentMissions[slot].specialShipsKilled = 0;
        currentMissions[slot].specialShipsBoarded = 0;
        currentMissions[slot].specialShipsDisabled = 0;
        currentMissions[slot].specialShipsJumpedOut = 0;
        if (currentMissions[slot].specialShipStart == kShipStartJumpIn)
            currentMissions[slot].specialShipsJumpedIn = 0;
        else
            currentMissions[slot].specialShipsJumpedIn = currentMissions[slot].initialShipCount;
        currentMissions[slot].auxShipsSpawned = 0;
        UnlockAHandle((Handle)missionFileHand);
        ReleaseResource((Handle)missionFileHand);
    }
    currentMissions[slot].misnIndex = mission;
}

/* may the mission's cargo come aboard? If it must stay behind, says why */
// FUNCTION: EVNOVA 0x00440370
Boolean DoMissionCargoPickup(short unused, short needed)
{
    if (needed > 0) {
        if (ShipTotalHolds() < needed) {
            strcpy(textShowString, "");
            StrcatIndCString(textShowString, kGameStrList, kStrLoadNoCargoSpace);
            ShowTextDialog(0, 0, 0);
            return 0;
        }
        if (TotalMissionCargoSpace() < needed) {
            strcpy(textShowString, "");
            StrcatIndCString(textShowString, kGameStrList, kStrLoadNoFreeSpace);
            ShowTextDialog(0, 0, 0);
            return 0;
        }
    }
    statusRedraw[kRedrawCargo] = 1;
    ResetPlayerPrecalcedValues();
    return 1;
}

// FUNCTION: EVNOVA 0x00440410
void DoMissionSuccess(short slot)
{
    short i;

    if (currentMissions[slot].compDesc != -1) {
        ShowTheCursor();
        ShowMissionText(slot, currentMissions[slot].compDesc);
    }
    currentMissionObjectives[slot].active = 0;
    crashlog_mission_bit_set("mission success", currentMissions[slot].name, 1,
                             currentMissions[slot].misnIndex + kFirstResourceID,
                             currentMissions[slot].succSetString);
    EvalCurrentMissionBitSetString(currentMissions[slot].succSetString, slot);
    if (currentMissions[slot].datePostIncrement > 0) {
        crashlog_print_mdy(&gameTime);
        crashlog_print(": incrementing date ");
        crashlog_print_num(currentMissions[slot].datePostIncrement);
        crashlog_print(" days for mission ");
        crashlog_print_num(currentMissions[slot].misnIndex + kFirstResourceID);
        crashlog_print(" completion post increment\n");
        for (i = 0; i < currentMissions[slot].datePostIncrement; i++)
            IncrementGameTime();
    }
    if (currentMissions[slot].compGovt >= 0 && currentMissions[slot].compGovt < kMaxGovts) {
        for (i = 0; i < kMaxSystems; i++) {
            if (systemData[i].govt == currentMissions[slot].compGovt)
                playerRecord[i] += currentMissions[slot].compReward;
            else if (systemData[i].govt != -1) {
                if (GovtEnemies(systemData[i].govt, currentMissions[slot].compGovt))
                    playerRecord[i] -= currentMissions[slot].compReward * 0.5;
                else if (GovtAllies(systemData[i].govt, currentMissions[slot].compGovt))
                    playerRecord[i] += currentMissions[slot].compReward * 0.5;
            }
        }
    }
    ApplyMissionPay(currentMissions[slot].pay);
    lastMissionStellar = -1;
}

/* pay -(10000 + govt's ID) clears the legal record there */
#define kPayClearGovt   10000L
#define kPayClearAllies 20000L
#define kPayClearClass  30000L
#define kPctOfCashBase  40000   /* pay -40001 to -40099 takes 1% to 99% of the player's cash */

/* credits; the ranges below 0 clear the legal record with governments or take a share */
// FUNCTION: EVNOVA 0x00440750
void ApplyMissionPay(int32_t amount)
{
    int32_t i;
    int32_t govt;

    if (amount > 0) {
        shipData[0].credits += amount;
        statusRedraw[kRedrawCargo] = 1;
    } else if (amount <= -kPayClearGovt && amount > -kPayClearAllies) {
        govt = abs(amount) - (kPayClearGovt + kFirstResourceID);
        for (i = 0; i < kMaxSystems; i++) {
            if (govt == systemData[i].govt && playerRecord[i] < 0)
                playerRecord[i] = 0;
        }
    } else if (amount <= -kPayClearAllies && amount > -kPayClearClass) {
        govt = abs(amount) - (kPayClearAllies + kFirstResourceID);
        for (i = 0; i < kMaxSystems; i++) {
            if (GovtAllies(systemData[i].govt, govt) && playerRecord[i] < 0)
                playerRecord[i] = 0;
        }
    } else if (amount <= -kPayClearClass && amount > -kPctOfCashBase) {
        govt = abs(amount) - (kPayClearClass + kFirstResourceID);
        for (i = 0; i < kMaxSystems; i++) {
            if (GovtSharedClass(systemData[i].govt, govt) && playerRecord[i] < 0)
                playerRecord[i] = 0;
        }
    } else if (amount <= -(kPctOfCashBase + 1) && amount > -(kPctOfCashBase + 100)) {
        i = abs(amount) - kPctOfCashBase;
        shipData[0].credits -= shipData[0].credits * ((float)i * 0.01);
    }
}

// FUNCTION: EVNOVA 0x00440930
void DoMissionFailure(short slot)
{
    short i;

    crashlog_mission_bit_set("mission failure", currentMissions[slot].name, 1,
                             currentMissions[slot].misnIndex + kFirstResourceID,
                             currentMissions[slot].failSetString);
    EvalCurrentMissionBitSetString(currentMissions[slot].failSetString, slot);
    if (currentMissions[slot].compGovt != -1) {
        for (i = 0; i < kMaxSystems; i++) {
            if (systemData[i].govt == currentMissions[slot].compGovt)
                playerRecord[i] -= currentMissions[slot].compReward / 2;
        }
    }
    currentMissionObjectives[slot].active = 0;
    if (currentMissions[slot].failDesc != -1) {
        ShowTheCursor();
        ShowMissionText(slot, currentMissions[slot].failDesc);
    }
    AbortMission(slot, 0);
    lastMissionStellar = -1;
}

/* ends it as aborted; evalBits: abortSetString is carried out */
// FUNCTION: EVNOVA 0x00440aa0
void AbortMission(short slot, Boolean evalBits)
{
    short i;

    for (i = 1; i < kMaxShips; i++) {
        if (shipData[i].active != 0 && shipData[i].specialMission == slot) {
            shipData[i].specialMission = -1;
            if (shipData[i].parentShip != -1) {
                shipData[i].aiType = shipClass[shipData[i].type].inherentAI;
                shipData[i].parentShip = -1;
                AIMakeShipLeave(&shipData[i]);
            }
            if (portDialog != NULL)
                shipData[i].active = 0;
        }
    }
    if (evalBits) {
        crashlog_mission_bit_set("aborting mission", currentMissions[slot].name, 1,
                                 currentMissions[slot].misnIndex + kFirstResourceID,
                                 currentMissions[slot].abortSetString);
        EvalCurrentMissionBitSetString(currentMissions[slot].abortSetString, slot);
    }
    currentMissions[slot].cargoLoaded = 0;
    currentMissionObjectives[slot].active = 0;
    lastMissionStellar = -1;
}

/* DoMissionFailure in silence */
// FUNCTION: EVNOVA 0x00440bf0
void QuickMissionFailure(short slot)
{
    crashlog_mission_bit_set("quick mission failure", currentMissions[slot].name, 1,
                             currentMissions[slot].misnIndex + kFirstResourceID,
                             currentMissions[slot].failSetString);
    EvalCurrentMissionBitSetString(currentMissions[slot].failSetString, slot);
    currentMissionObjectives[slot].missionFailed = 1;
    if (currentMissions[slot].canAbort != 0)
        AbortMission(slot, 0);
    lastMissionStellar = -1;
}

// FUNCTION: EVNOVA 0x00440c90
Boolean MissionFilter(int32_t unused, EventRecord *ev, short *itemHit)
{
    int key;
    Rect box;
    short itemType;
    Point where;
    Point cell;
    Handle item;
    short old;
    short button;

    if (absquatulateStr[0] != 0) {
        ev->what = kMouseDown;
        *itemHit = kItemDone;
        return 1;
    }
    if (ev->what == kKeyDown || ev->what == kAutoKey) {
        QuickKeyCheckHandler();
        if (QuickKeyCheck(keyPrefs.map) && mapDialog == NULL) {
            *itemHit = kItemMap;
            return 1;
        }
        if (QuickKeyCheck(keyPrefs.playerInfo) && infoDialog == NULL) {
            *itemHit = kItemPlayerInfo;
            return 1;
        }
        if (QuickKeyCheck(keyPrefs.missions) && missionInfoDialog == NULL) {
            *itemHit = kItemMissionInfo;
            return 1;
        }
        key = ev->message & charCodeMask;
        key = tolower(key);
        if (ev->what == kKeyDown) {
            if (IsDoneKey(key)) {
                *itemHit = kItemDone;
                return 1;
            }
            if (key == 'l') {
                *itemHit = kItemDone;
                return 1;
            }
            if (key == 'a' && selMissionListItem != -1) {
                *itemHit = kItemAccept;
                return 1;
            }
        }
        if (key == kTabChar) {
            cell.h = 0;
            cell.v = selMissionListItem;
            if (selMissionListItem != -1) {
                LSetSelect(0, cell, missionList);
                GetListCellRect(&box, cell, missionList);
                if (box.bottom >= (*missionList)->rView.bottom)
                    LScroll(0, 1, missionList);
            }
            old = selMissionListItem;
            selMissionListItem++;
            if (dockedPortMissions[missionsOutside][selMissionListItem] == -1)
                selMissionListItem = 0;
            strncpy(briefingTextPtr, "", 3);
            if (selMissionListItem != -1) { /* always; the next arm too */
                LoadDescription(briefingTextPtr,
                                dockedPortMissions[missionsOutside][selMissionListItem]
                                    + kMissionDescBase);
                MungeBriefing(1,
                              dockedPortMissions[missionsOutside][selMissionListItem]);
                cell.v = selMissionListItem;
                LSetSelect(1, cell, missionList);
                LAutoScroll(missionList);
            }
            if (selMissionListItem != old) {
                InvalDialogItem(missionDialog, kItemBriefing);
                InvalDialogItem(missionDialog, kItemMissionName);
            }
            cell.v = selMissionListItem; /* again */
            LSetSelect(1, cell, missionList);
            LAutoScroll(missionList);
        }
        if (key == kDownArrowChar) {
            if (selMissionListItem + 1 < kMaxMissions) {
                cell.h = 0;
                cell.v = selMissionListItem;
                if (selMissionListItem != -1) {
                    LSetSelect(0, cell, missionList);
                    GetListCellRect(&box, cell, missionList);
                    if (box.bottom >= (*missionList)->rView.bottom)
                        LScroll(0, 1, missionList);
                }
                old = selMissionListItem;
                selMissionListItem++;
                if (dockedPortMissions[missionsOutside][selMissionListItem] == -1)
                    selMissionListItem = 0;
                strncpy(briefingTextPtr, "", 3);
                if (selMissionListItem != -1) {
                    LoadDescription(briefingTextPtr,
                                    dockedPortMissions[missionsOutside]
                                                      [selMissionListItem]
                                        + kMissionDescBase);
                    MungeBriefing(1,
                                  dockedPortMissions[missionsOutside]
                                                    [selMissionListItem]);
                    cell.v = selMissionListItem;
                    LSetSelect(1, cell, missionList);
                    LAutoScroll(missionList);
                }
                if (selMissionListItem != old) {
                    InvalDialogItem(missionDialog, kItemBriefing);
                    InvalDialogItem(missionDialog, kItemMissionName);
                }
            }
        }
        if (key == kUpArrowChar) {
            if (selMissionListItem == -1) {
                selMissionListItem = kMaxMissions - 1;
                while (dockedPortMissions[missionsOutside]
                                         [selMissionListItem - 1] == -1
                       && selMissionListItem > 1)
                    selMissionListItem--;
            }
            if (selMissionListItem != -1) {
                cell.h = 0;
                cell.v = selMissionListItem;
                if (selMissionListItem != -1) { /* always */
                    LSetSelect(0, cell, missionList);
                    GetListCellRect(&box, cell, missionList);
                    if (box.top <= (*missionList)->rView.top)
                        LScroll(0, -1, missionList);
                }
                old = selMissionListItem;
                selMissionListItem--;
                if (selMissionListItem < 0) {
                    selMissionListItem = kMaxMissions - 1;
                    while (dockedPortMissions[missionsOutside]
                                             [selMissionListItem] == -1
                           && selMissionListItem > 0)
                        selMissionListItem--;
                } else if (dockedPortMissions[missionsOutside]
                                             [selMissionListItem] == -1) {
                    selMissionListItem = -1;
                }
                strncpy(briefingTextPtr, "", 3);
                if (selMissionListItem != -1) {
                    LoadDescription(briefingTextPtr,
                                    dockedPortMissions[missionsOutside]
                                                      [selMissionListItem]
                                        + kMissionDescBase);
                    MungeBriefing(1,
                                  dockedPortMissions[missionsOutside]
                                                    [selMissionListItem]);
                    cell.v = selMissionListItem;
                    LSetSelect(1, cell, missionList);
                    LAutoScroll(missionList);
                }
                if (selMissionListItem != old) {
                    InvalDialogItem(missionDialog, kItemBriefing);
                    InvalDialogItem(missionDialog, kItemMissionName);
                }
            }
        }
    }
    if (ev->what == kMouseDown) {
        where = ev->where;
        GetDialogItem(missionDialog, kItemMissionList, &itemType, &item, &box);
        if (PtInRectPoint(where, &box)) {
            LClick(where, ev->modifiers, missionList);
            old = selMissionListItem;
            selMissionListItem = -1;
            cell.h = 0;
            for (cell.v = 0; cell.v < (*missionList)->dataBounds.bottom; cell.v++) {
                if (LGetSelect(0, &cell, missionList)) {
                    selMissionListItem = cell.v;
                    break;
                }
            }
            strncpy(briefingTextPtr, "", 3);
            if (selMissionListItem != -1) {
                LoadDescription(briefingTextPtr,
                                dockedPortMissions[missionsOutside][selMissionListItem]
                                    + kMissionDescBase);
                MungeBriefing(1,
                              dockedPortMissions[missionsOutside][selMissionListItem]);
            }
            if (selMissionListItem != old) {
                InvalDialogItem(missionDialog, kItemBriefing);
                InvalDialogItem(missionDialog, kItemMissionName);
            }
        }
        GetDialogItem(missionDialog, kItemWideList, &itemType, &item, &box);
        if (PtInRectPoint(where, &box))
            LClick(where, ev->modifiers, missionList);
        MissionDialogUpdate();
        button = TrackMissionButtons(where);
        if (button == 0) {
            *itemHit = kItemAccept;
            return 1;
        }
        if (button == 1) {
            *itemHit = kItemDone;
            return 1;
        }
        *itemHit = -1;
        return 1;
    }
    if (ev->what == kUpdateEvt) {
        SetDialogGWorld(missionDialog);
        MissionDialogUpdate();
    }
    return 0;
}

#define kBriefingSize 8192

// FUNCTION: EVNOVA 0x00441620
void MissionDialogUpdate(void)
{
    char savedBriefing[kBriefingSize];
    short itemType;
    Str255 text;
    Rect box;
    Handle item;
    Rect bounds;

    SetGWorldContainer(&loadPort);
    RGBForeColor(blackColor);
    PaintDialogBackground(missionDialog, missionBackgroundPic[0]);
    GetDialogItem(missionDialog, kItemListTitle, &itemType, &item, &box);
    if (RectInRgn(&box, GetCWindowVisRgn(FrontWindow(missionDialog)))) {
        TextFont(smallTextFont);
        TextSize(smallTextSize);
        RGBForeColor(&rgbLightGrey);
        CE_SetPen(box.left, box.top + CE_Scale(12)); /* F12.02 */
        DrawIndString(kGameStrList, kStrMissionsAvailable);
        RGBForeColor(blackColor);
    }
    GetDialogItem(missionDialog, kItemMissionName, &itemType, &item, &box);
    if (RectInRgn(&box, GetCWindowVisRgn(FrontWindow(missionDialog)))) {
        if (selMissionListItem != -1) {
            RGBForeColor(whiteColor); /* F23.01 */
            TextFont(timesFont);
            TextSize(18);
            strncpy((char *)text, (char *)missionName[dockedPortMissions[missionsOutside]
                                                               [selMissionListItem]], kNameMax);
            PtoCstr((unsigned char *)text);
            strncpy(savedBriefing, briefingTextPtr, kBriefingTextMax);
            strncpy(briefingTextPtr, (char *)text, kNameMax);
            MungeBriefing(1, dockedPortMissions[missionsOutside][selMissionListItem]);
            strncpy((char *)text, briefingTextPtr, kNameMax);
            strncpy(briefingTextPtr, savedBriefing, kBriefingTextMax);
            CE_SetPen(box.left, box.top + CurrentGrafPort->txSize); /* F23.02-03 */
            DrawTextRun(text, strlen((char *)text), NULL, 0, 0);
        } else {
            RGBForeColor(blackColor);
            PaintRect(&box);
        }
    }
    GetDialogItem(missionDialog, kItemBriefing, &itemType, &item, &box);
    if (RectInRgn(&box, GetCWindowVisRgn(FrontWindow(missionDialog)))) {
        if (selMissionListItem != -1) {
            RGBForeColor(blackColor);
            TextFont(smallTextFont);
            TextSize(smallTextSize);
            TETextBox(briefingTextPtr, strlen(briefingTextPtr), &box, 0);
            InvertRect(&box);
        } else {
            RGBForeColor(blackColor);
            PaintRect(&box);
        }
    }
    GetDialogItem(missionDialog, kItemDate, &itemType, &item, &box);
    RGBForeColor(&rgbDarkGrey);
    DateToMedString(gameTime, (char *)text);
    CtoPstr((char *)text);
    MoveTo(box.left, box.bottom);
    DrawString((unsigned char *)text);
    RGBForeColor(blackColor);
    DrawMissionButtons(-1);
    if (missionList != NULL)
        LUpdate(missionList);
    SWSetPortToWindow(gSpriteWorld);
    SetDialogGWorld(missionDialog);
    RGBForeColor(blackColor);
    CopyLoadPortToDialog(missionDialog, GetCWindowVisRgn(FrontWindow(missionDialog)));
    TextFont(smallTextFont);
    TextSize(smallTextSize);
    if (missionList != NULL) {
        SetDialogGWorld(missionDialog);
        LUpdate(missionList);
    }
}

/* what a mission asks before it is offered */
#define kCondStellar         0
#define kCondBits            1
#define kCondRecord          2
#define kCondRating          3
#define kCondRandom          4
#define kCondCargo           5
#define kCondRequire         6
#define kCondShipType        7
#define kCondShipAI          8
#define kCondCredits         9
#define kMissionConds        10

/* availRecord: the player dominates */
#define kRecordDominatedHere -32000
#define kRecordDominatedAny  -32001

/* mïsn ship-type requirement classes (ResClassBase) */
#define kAvailNotShipType   1
#define kAvailShipGovt      2
#define kAvailNotShipGovt   3

// FUNCTION: EVNOVA 0x00441b40
Boolean IsMissionAvailable(short mission, Boolean offer)
{
    Boolean cond[kMissionConds];
    short n;
    short syst;

    if (missionAvailData[mission].availStel <= kAvailStelSentinel)
        return 0;
    if (missionAvailData[mission].availRandom <= 0)
        return 0;
    if (missionAvailData[mission].availLoc == -1)
        return 0;
    if (missionAvailData[mission].availLoc != kShipVenue) {
        if (offeringFromShip != 0)
            return 0;
        if (missionsOutside != 0 && missionAvailData[mission].availLoc == 0)
            return 0;
        if (missionsOutside == 0 && missionAvailData[mission].availLoc != 0)
            return 0;
    } else {
        if (offeringFromShip == 0)
            return 0;
    }

    if (missionAvailData[mission].availStel < kFirstResourceID
        || missionAvailData[mission].availStel >= kFirstResourceID + kMaxStellars) {
        if (missionAvailData[mission].travelStel >= kFirstResourceID
            && missionAvailData[mission].travelStel < kFirstResourceID + kMaxStellars) {
            syst = stellarData[missionAvailData[mission].travelStel - kFirstResourceID].system;
            if (syst < 0 || syst >= kMaxSystems)
                syst = FindSystemFromStellar(
                    missionAvailData[mission].travelStel - kFirstResourceID);
            if (syst >= 0 && syst < kMaxSystems) {
                if (FindFirstCoLocatedSystem(syst)
                    == FindFirstCoLocatedSystem(shipData->curSystem))
                    return 0;
            }
        }
        if (missionAvailData[mission].returnStel >= kFirstResourceID
            && missionAvailData[mission].returnStel < kFirstResourceID + kMaxStellars) {
            syst = stellarData[missionAvailData[mission].returnStel - kFirstResourceID].system;
            if (syst < 0 || syst >= kMaxSystems)
                syst = FindSystemFromStellar(
                    missionAvailData[mission].returnStel - kFirstResourceID);
            if (syst >= 0 && syst < kMaxSystems) {
                if (FindFirstCoLocatedSystem(syst)
                    == FindFirstCoLocatedSystem(shipData->curSystem))
                    return 0;
            }
        }
    }

    if ((missionAvailData[mission].flags & kMissionTakesFuel) != 0
        && shipData->fuel < kHyperFuelUnitF)
        return 0;

    for (n = 0; n < kMissionConds; n++)
        cond[n] = 0;

    if (missionAvailData[mission].availStel == -1 || offeringFromShip != 0) {
        cond[kCondStellar] = 1;
    } else if (missionAvailData[mission].availStel >= kFirstResourceID && missionAvailData[mission].availStel < kSelLinked) {
        if (missionAvailData[mission].availStel - kFirstResourceID == shipData->targetStellar)
            cond[kCondStellar] = 1;
    } else if (missionAvailData[mission].availStel >= kSelLinked && missionAvailData[mission].availStel < kSelIndependent) {
        for (n = 0; n < kMaxSystemLinks; n++) {
            if (systemData[shipData->curSystem].links[n]
                == missionAvailData[mission].availStel - kSelLinked) {
                cond[kCondStellar] = 1;
                break;
            }
        }
    } else if (missionAvailData[mission].availStel >= kSelIndependent
               && missionAvailData[mission].availStel < kSelAllied) {
        if (missionAvailData[mission].availStel - kSelGovt == dockedPort->govt)
            cond[kCondStellar] = 1;
    } else if (missionAvailData[mission].availStel >= kSelAllied && missionAvailData[mission].availStel < kSelNotGovt) {
        if (dockedPort->govt != -1
            && GovtAllies(missionAvailData[mission].availStel - kSelAllied, dockedPort->govt))
            cond[kCondStellar] = 1;
    } else if (missionAvailData[mission].availStel >= kSelNotGovt
               && missionAvailData[mission].availStel < kSelEnemy) {
        if (missionAvailData[mission].availStel - kSelNotGovt != dockedPort->govt)
            cond[kCondStellar] = 1;
    } else if (missionAvailData[mission].availStel >= kSelEnemy && missionAvailData[mission].availStel < kSelClass) {
        if (dockedPort->govt != -1
            && GovtEnemies(missionAvailData[mission].availStel - kSelEnemy, dockedPort->govt))
            cond[kCondStellar] = 1;
    } else if (missionAvailData[mission].availStel >= kSelClass && missionAvailData[mission].availStel < kSelNotClass) {
        if (GovtSharedClass(missionAvailData[mission].availStel - kSelClass, dockedPort->govt))
            cond[kCondStellar] = 1;
    } else if (missionAvailData[mission].availStel >= kSelNotClass && missionAvailData[mission].availStel < kSelEnd) {
        if (dockedPort->govt != -1
            /* BUG: kSelNotClass is meant: the class asked for is 1000 too high, so every government passes */
            && !GovtSharedClass(missionAvailData[mission].availStel - kSelClass, dockedPort->govt))
            cond[kCondStellar] = 1;
    }

    if (offer)
        missionAvailData[mission].avail =
            EvalMissionBitTestString(missionAvailData[mission].availBits);
    if (missionAvailData[mission].avail != 0)
        cond[kCondBits] = 1;

    cond[kCondRequire] = PlayerMeetsRequirements(missionAvailData[mission].requires[0],
                                                 missionAvailData[mission].requires[1]);

    if (missionAvailData[mission].availRecord == 0) {
        cond[kCondRecord] = 1;
    } else if (missionAvailData[mission].availRecord <= kRecordDominatedHere
               && offeringFromShip == 0) {
        if (missionAvailData[mission].availRecord == kRecordDominatedHere
            && stellarData[shipData->targetStellar].dominated != 0) {
            cond[kCondRecord] = 1;
        } else if (missionAvailData[mission].availRecord == kRecordDominatedAny) {
            for (n = 0; n < kMaxStellars; n++) {
                if (stellarData[n].loaded != 0 && stellarData[n].dominated != 0) {
                    cond[kCondRecord] = 1;
                    break;
                }
            }
        }
    } else if (missionAvailData[mission].availRecord > 0) {
        if (playerRecord[shipData->curSystem]
            >= missionAvailData[mission].availRecord)
            cond[kCondRecord] = 1;
    } else if (playerRecord[shipData->curSystem]
               <= missionAvailData[mission].availRecord) {
        cond[kCondRecord] = 1;
    }

    if (missionAvailData[mission].availRating <= 0)
        cond[kCondRating] = 1;
    else if (playerKills >= missionAvailData[mission].availRating)
        cond[kCondRating] = 1;

    if (missionAvailData[mission].availRandom >= kDailyRollRange)
        cond[kCondRandom] = 1;
    else if (missionRandom[mission] <= missionAvailData[mission].availRandom)
        cond[kCondRandom] = 1;

    if (offeringFromShip != 0) {
        if (missionAvailData[mission].cargoQty <= 0)
            cond[kCondCargo] = 1;
        else if (TotalMissionCargoSpace() < missionAvailData[mission].cargoQty)
            cond[kCondCargo] = 0;
        else
            cond[kCondCargo] = 1;
    } else if ((missionAvailData[mission].flags2 & kMissionNeedsCargoSpace) != 0) {
        if (TotalMissionCargoSpace() < missionAvailData[mission].cargoQty)
            cond[kCondCargo] = 0;
        else
            cond[kCondCargo] = 1;
    } else {
        cond[kCondCargo] = 1;
    }

    if (forceRandom != 0)
        cond[kCondRandom] = 1;

    if (missionAvailData[mission].availShipType >= kFirstResourceID
        && missionAvailData[mission].availShipType <= kFirstResourceID + kMaxShipTypes) {
        if (shipData->type == missionAvailData[mission].availShipType - kFirstResourceID)
            cond[kCondShipType] = 1;
    } else if (missionAvailData[mission].availShipType >= ResClassBase(kAvailNotShipType)
               && missionAvailData[mission].availShipType
                  <= ResClassBase(kAvailNotShipType) + kMaxShipTypes) {
        if (shipData->type != missionAvailData[mission].availShipType - ResClassBase(kAvailNotShipType))
            cond[kCondShipType] = 1;
    } else if (missionAvailData[mission].availShipType >= ResClassBase(kAvailShipGovt)
               && missionAvailData[mission].availShipType <= ResClassBase(kAvailShipGovt) + kMaxGovts) {
        if (shipClass[shipData->type].inherentGovt
                == missionAvailData[mission].availShipType - ResClassBase(kAvailShipGovt)
            || shipClass[shipData->type].inherentGovtB
                == missionAvailData[mission].availShipType - ResClassBase(kAvailShipGovt))
            cond[kCondShipType] = 1;
    } else if (missionAvailData[mission].availShipType >= ResClassBase(kAvailNotShipGovt)
               && missionAvailData[mission].availShipType <= ResClassBase(kAvailNotShipGovt) + kMaxGovts) {
        if (shipClass[shipData->type].inherentGovt
                != missionAvailData[mission].availShipType - ResClassBase(kAvailNotShipGovt)
            && shipClass[shipData->type].inherentGovtB
                != missionAvailData[mission].availShipType - ResClassBase(kAvailNotShipGovt))
            cond[kCondShipType] = 1;
    } else {
        cond[kCondShipType] = 1;
    }

    cond[kCondShipAI] = 1;
    if ((missionAvailData[mission].flags & kMissionNotForFreighters) != 0
        && shipClass[shipData->type].inherentAI <= kAITypeBraveTrader)
        cond[kCondShipAI] = 0;
    if ((missionAvailData[mission].flags & kMissionNotForWarships) != 0
        && shipClass[shipData->type].inherentAI >= kAITypeWarship)
        cond[kCondShipAI] = 0;

    if (missionAvailData[mission].payment < kMissionCostFloor) {
        if (shipData->credits >= kMissionCostFloor - missionAvailData[mission].payment)
            cond[kCondCredits] = 1;
        else
            cond[kCondCredits] = 0;
    } else {
        cond[kCondCredits] = 1;
    }

    for (n = 0; n < kMissionConds; n++) {
        if (cond[n] == 0)
            return 0;
    }

    if ((missionAvailData[mission].travelStel == kStellarRandom
         || missionAvailData[mission].travelStel == kStellarRandomUninh
         || missionAvailData[mission].travelStel > 0)
        && SelectMissionStellar(missionAvailData[mission].travelStel,
                                -1, -1, mission) == -1)
        return 0;
    if ((missionAvailData[mission].returnStel == kStellarRandom
         || missionAvailData[mission].returnStel == kStellarRandomUninh
         || missionAvailData[mission].returnStel > 0)
        && SelectMissionStellar(missionAvailData[mission].returnStel,
                                -1, -1, mission) == -1)
        return 0;

    for (n = 0; n < kMaxActiveMissions; n++) {
        if (currentMissionObjectives[n].active != 0
            && currentMissions[n].misnIndex == mission)
            return 0;
    }
    return 1;
}

#define kWideDlogID               1020
#define kNarrowDlogID             1016
#define kWidePictID               8528
#define kNarrowPictBase           8521

#define kStrAcceptRefusable           50
#define kStrAcceptOnly                27
#define kStrRefuse                    51
#define kButtonPadding                40
#define kMinButtonWidth               100
#define kMinTextHeight                48
#define kTextMargin                   16

#define kItemRefuse                    2
#define kItemBriefText                 3
#define kBriefItemMap                  4
#define kBriefItemPlayerInfo           5
#define kItemDivider                   6
#define kBriefItemMissionInfo          7
#define kItemOfferPict                 8
#define kItemScrollUp                  9
#define kItemScrollDown                10
#define kScrollStep                    250

#define kBriefScrollStep               10

// FUNCTION: EVNOVA 0x00442510
short OfferOneMission(short mission)
{
    Rect box;
    short itemHit;
    DialogItemType itemType;
    Handle item;
    short refuseDescID;
    char setString[255];
    short i;
    short extent;
    short shift;
    short widest;
    short savedTarget;
    short savedTargetKind;
    short shown;
    Boolean savedUp;
    Boolean savedDown;
    Boolean refused;
    Boolean accepted;
    Boolean done;

    refused = 0;
    accepted = 0;
    done = 0;
    if (mission < 0 || mission >= kMaxMissions)
        return 0;

    if ((missionAvailData[mission].flags & kMissionCantRefuse) != 0)
        canRefuseMission = 0;
    else
        canRefuseMission = 1;

    crashlog_print("offering mission ");
    crashlog_print_pstr(missionName[mission]);
    crashlog_print(" (");
    crashlog_print_num(mission + kFirstResourceID);
    crashlog_print(")\n");

    strncpy(briefingTextPtr, "", 3);
    LoadDescription(briefingTextPtr, mission + kMissionDescBase);

    if (descMovieName[0] != 0 && settings.noMovies == 0
        && (descFlags & kDescMovieAfter) == 0)
        PlayQTMovie(descMovieName, descFlags & kDescMovieDoubled,
                    descFlags & kDescMovieFade);

    if (screenFaded != 0) {
        UpdateAllPortDialogs();
        RefreshSAT();
        RedrawStatus(1);
        FadeScreenIn();
        LoadDescription(briefingTextPtr, mission + kMissionDescBase);
    }

    if (canRefuseMission == 0 && strlen(briefingTextPtr) == 0) {
        accepted = DoMissionAccept(mission);
        if (accepted)
            return 1;
        return -1;
    }

    strcat(briefingTextPtr, "\r");

    missionDialog = NULL;
    if (descResourcePictId >= kFirstResourceID)
        missionDialog = GetNewDialog(kWideDlogID, SingleMissionDialogUpdate,
                                     SingleMissionFilter);
    else
        missionDialog = GetNewDialog(kNarrowDlogID, SingleMissionDialogUpdate,
                                     SingleMissionFilter);
    if (missionDialog == NULL)
        return 0;

    if (descResourcePictId >= kFirstResourceID) {
        missionBackgroundPic[0] = GetPicture(kWidePictID);
        missionBackgroundPic[1] = NULL;
        missionBackgroundPic[2] = NULL;
    } else {
        for (i = 0; i < kBackdropPicts; i++)
            missionBackgroundPic[i] = GetPicture(kNarrowPictBase + i);
    }

    CenterWindow(FrontWindow(missionDialog), gWind);
    MungeBriefing(1, mission);
    SetDialogGWorld(missionDialog);

    GetDialogItem(missionDialog, kItemBriefText, &itemType, &item, &box);
    offerTextHandle = TENew(&box, &box);
    if (offerTextHandle != NULL) {
        (*offerTextHandle)->txFont = smallTextFont;
        (*offerTextHandle)->txSize = smallTextSize;
        TextFont((*offerTextHandle)->txFont);
        TextSize((*offerTextHandle)->txSize);
        TESetText(briefingTextPtr, strlen(briefingTextPtr), offerTextHandle);

        shown = (*offerTextHandle)->height;
        extent = box.bottom - box.top;
        if (shown < extent) {
            if (descResourcePictId < kFirstResourceID) {
                short dv;

                shown = shown < kMinTextHeight
                             ? (short)kMinTextHeight : shown;
                CopyRect(&box, GetDialogPortRect(missionDialog));
                shift = extent - shown - kTextMargin;
                box.bottom -= shift;
                SizeDialogWindow(missionDialog, box.right - box.left,
                             box.bottom - box.top, true);
                dv = 0;
                dv += shift * 0.3;
                OffsetDialogWindow(missionDialog, 0, dv, 1);

                GetDialogItem(missionDialog, kItemAccept, &itemType, &item, &box);
                OffsetRect(&box, 0, -shift);
                SetDialogItem(missionDialog, kItemAccept, itemType, item, &box);

                GetDialogItem(missionDialog, kItemRefuse, &itemType, &item, &box);
                OffsetRect(&box, 0, -shift);
                SetDialogItem(missionDialog, kItemRefuse, itemType, item, &box);

                GetDialogItem(missionDialog, kItemDivider, &itemType, &item, &box);
                OffsetRect(&box, 0, -shift);
                SetDialogItem(missionDialog, kItemDivider, itemType, item, &box);

                GetDialogItem(missionDialog, kItemBriefText, &itemType, &item, &box);
                box.bottom -= shift;
                SetDialogItem(missionDialog, kItemBriefText, itemType, item, &box);
            }
            GetDialogItem(missionDialog, kItemBriefText, &itemType, &item, &(*offerTextHandle)->destRect);
            GetDialogItem(missionDialog, kItemBriefText, &itemType, &item, &(*offerTextHandle)->viewRect);
            TECalText(offerTextHandle);
        }
    }

    strcpy((char *)missionButtonLabel[0], "");
    strcpy((char *)missionButtonLabel[1], "");

    missionFileHand = NULL;
    missionFileHand = (MisnRes **)GetResource(kMisnType, mission + kFirstResourceID);
    if (missionFileHand != NULL) {
        strcpy((char *)missionButtonLabel[0], (*missionFileHand)->acceptButton);
        strcpy((char *)missionButtonLabel[1], (*missionFileHand)->refuseButton);
        for (i = 0; i <= kMissionButtonLabelCount - 1; i++) {
            if (tolower(missionButtonLabel[i][0]) < 'a' || tolower(missionButtonLabel[i][0]) > 'z')
                strcpy((char *)missionButtonLabel[i], "");
        }
        refuseDescID = (*missionFileHand)->refuseText;
        strcpy(setString, (*missionFileHand)->onRefuse);
        ReleaseResource((Handle)missionFileHand);
    } else {
        refuseDescID = -1;
        strcpy(setString, "");
    }

    if (strlen((char *)missionButtonLabel[0]) == 0) {
        if (canRefuseMission != 0)
            GetIndString(missionButtonLabel[0], kButtonStrList,
                         kStrAcceptRefusable);
        else
            GetIndString(missionButtonLabel[0], kButtonStrList,
                         kStrAcceptOnly);
    } else {
        CtoPstr((char *)missionButtonLabel[0]);
    }
    if (strlen((char *)missionButtonLabel[1]) == 0)
        GetIndString(missionButtonLabel[1], kButtonStrList, kStrRefuse);
    else
        CtoPstr((char *)missionButtonLabel[1]);

    SetDialogGWorld(missionDialog);
    TextFont(0);
    TextSize(12);
    widest = StringWidth(missionButtonLabel[0]);
    extent = StringWidth(missionButtonLabel[1]);
    if (widest > extent)
        extent = widest;
    extent += kButtonPadding;
    if (extent < kMinButtonWidth)
        extent = kMinButtonWidth;

    GetDialogItem(missionDialog, kItemAccept, &itemType, &item, &box);
    box.right = box.left + extent;
    SetDialogItem(missionDialog, kItemAccept, itemType, item, &box);

    GetDialogItem(missionDialog, kItemRefuse, &itemType, &item, &box);
    box.left = box.right - extent;
    SetDialogItem(missionDialog, kItemRefuse, itemType, item, &box);

    GetDialogItem(missionDialog, kItemDivider, &itemType, &item, &box);
    widest = (box.left + box.right) / 2;
    box.left = box.right = widest;
    InsetRect(&box, -extent / 2, 0);
    SetDialogItem(missionDialog, kItemDivider, itemType, item, &box);

    lastTextScrollTime = ReadTick();
    canScrollTextUp = 0;
    canScrollTextDown = 1;
    extent = (*offerTextHandle)->destRect.bottom;
    TEPinScroll(0, -1, offerTextHandle);
    if ((*offerTextHandle)->destRect.bottom == extent)
        canScrollTextDown = 0;
    TEPinScroll(0, 1, offerTextHandle);
    savedUp = canScrollTextUp;
    savedDown = canScrollTextDown;

    ShowWindowNoFlash(FrontWindow(missionDialog));
    SetDialogGWorld(missionDialog);
    FlushEvents(everyEvent - diskMask, 0);
    RGBForeColor(blackColor);
    RedrawDialog(missionDialog);
    SingleMissionDialogUpdate();
    SelectWindow(FrontWindow(missionDialog));
    BringToFront(FrontWindow(missionDialog));

    do {
        if (gQuit != 0)
            done = 1;
        MyModalDialog(missionDialog, SingleMissionFilter, &itemHit, 0);
        if (canRefuseMission != 0) {
            if (itemHit == kItemAccept) {
                FlushInput();
                SetDialogVisible(missionDialog, 0);
                accepted = DoMissionAccept(mission);
                SingleMissionDialogUpdate();
                LoadDescription(briefingTextPtr, mission + kMissionDescBase);
                MungeBriefing(1, mission);
                SetDialogGWorld(missionDialog);
                done = 1;
            }
            if (itemHit == kItemRefuse) {
                if (refuseDescID != -1) {
                    SetDialogVisible(missionDialog, 0);
                    strncpy(briefingTextPtr, "", 3);
                    LoadDescription(briefingTextPtr, refuseDescID);
                    MungeBriefing(0, -1);
                    strncpy(textShowString, briefingTextPtr, kBriefingTextMax);
                    ShowTextDialog(0, 0, 1);
                }
                crashlog_mission_bit_set("refusing mission", NULL, 0,
                                         mission + kFirstResourceID, setString);
                EvalMissionBitSetString(setString);
                refused = 1;
                done = 1;
            }
        } else if (itemHit == kItemAccept || itemHit == kItemRefuse) {
            FlushInput();
            accepted = DoMissionAccept(mission);
            LoadDescription(briefingTextPtr, mission + kMissionDescBase);
            MungeBriefing(1, mission);
            SingleMissionDialogUpdate();
            done = 1;
        }
        if (itemHit == kBriefItemMap) {
            FlushInput();
            greenMissionSyst = -1;
            multiArrowsOnSingleSystem = 1;
            if ((missionAvailData[mission].flags & kMissionBriefingArrow) != 0) {
                if (briefMissionInfo[mission].destStellar != -1) {
                    greenMissionSyst =
                        stellarData[briefMissionInfo[mission].destStellar].system;
                } else {
                    if (briefMissionInfo[mission].returnStellar != -1)
                        greenMissionSyst =
                            stellarData[briefMissionInfo[mission].returnStellar].system;
                }
            }
            savedTarget = shipData->targetStellar;
            savedTargetKind = shipData->navTargetKind;
            hypergateMapMode = 0;
            DoSystemMap();
            shipData->targetStellar = savedTarget;
            shipData->navTargetKind = savedTargetKind;
            greenMissionSyst = -1;
            if (offeringFromShip == 0 && playerIsLanded != 0) {
                SetDialogGWorld(portDialog);
                RedrawDialog(portDialog);
                PortDialogUpdate();
            }
            SetDialogGWorld(missionDialog);
            RedrawDialog(missionDialog);
        }
        if (itemHit == kBriefItemPlayerInfo) {
            FlushInput();
            DoPlayerInfoDialog();
            if (offeringFromShip == 0 && playerIsLanded != 0) {
                SetDialogGWorld(portDialog);
                RedrawDialog(portDialog);
                PortDialogUpdate();
            }
            SetDialogGWorld(missionDialog);
            RedrawDialog(missionDialog);
        }
        if (itemHit == kBriefItemMissionInfo) {
            widest = 0;
            for (i = 0; i < kMaxActiveMissions; i++) {
                if (currentMissionObjectives[i].active != 0) {
                    if ((currentMissionObjectives[i].flags & kMissionHidden) == 0)
                        widest++;
                }
            }
            if (widest > 0) {
                FlushInput();
                DoMissionInfoDialog();
                LoadDescription(briefingTextPtr, mission + kMissionDescBase);
                MungeBriefing(1, mission);
                if (offeringFromShip == 0 && playerIsLanded != 0) {
                    SetDialogGWorld(portDialog);
                    RedrawDialog(portDialog);
                    PortDialogUpdate();
                }
                SetDialogGWorld(missionDialog);
                RedrawDialog(missionDialog);
            }
        }
        if (itemHit == kItemScrollUp) {
            if (canScrollTextUp != 0)
                ScrollDialogText(missionDialog, kItemBriefText, offerTextHandle,
                                 kBriefScrollStep, 1);
        }
        if (itemHit == kItemScrollDown) {
            if (canScrollTextDown != 0)
                ScrollDialogText(missionDialog, kItemBriefText, offerTextHandle,
                                 -kBriefScrollStep, 1);
        }
        if (canScrollTextUp != savedUp) {
            InvalDialogItem(missionDialog, kItemScrollUp);
            savedUp = canScrollTextUp;
        }
        if (canScrollTextDown != savedDown) {
            InvalDialogItem(missionDialog, kItemScrollDown);
            savedDown = canScrollTextDown;
        }
    } while (!done);

    if (descMovieName[0] != 0 && settings.noMovies == 0
        && (descFlags & kDescMovieAfter) != 0)
        PlayQTMovie(descMovieName, descFlags & kDescMovieDoubled,
                    descFlags & kDescMovieFade);

    for (i = 0; i < kBackdropPicts; i++) {
        if (missionBackgroundPic[i] != NULL) {
            QDReleaseResource(missionBackgroundPic[i]);
            missionBackgroundPic[i] = NULL;
        }
    }
    if (offerTextHandle != NULL)
        TEDispose(offerTextHandle);
    while (KeyCheck(keyPrefs.missions))
        BusyIdle();

    DisposeDialogNoFlash(missionDialog);
    missionDialog = NULL;
    if (screenFaded != 0) {
        if (playerIsLanded != 0)
            UpdateAllPortDialogs();
        RedrawStatus(1);
        FadeScreenIn();
    }
    FlushEvents(kClickEvents, 0);
    if (refused)
        return 0;
    if (accepted)
        return 1;
    return -1;
}

// FUNCTION: EVNOVA 0x00443760
void MissionHandler(void)
{
    short i;

    for (i = 0; i < kMaxActiveMissions; i++)
        MissionObjectivesCheck(i);
}

/* at each landing: all missions */
// FUNCTION: EVNOVA 0x00443780
void MissionLandCheck(void)
{
    short i;
    short stel;
    Boolean anySuccess;

    anySuccess = 0;
    lastPortMissionLoc = -1;
    stel = shipData[0].targetStellar;
    for (i = 0; i < kMaxActiveMissions; i++) {
        if (currentMissionObjectives[i].active != 0) {
            MissionObjectivesCheck(i);
            MissionLandCargoCheck(i, stel);
            if (StellarsAreIdentical(currentMissions[i].returnStellar, stel)) {
                if (currentMissions[i].returnStellar == currentMissions[i].destStellar)
                    currentMissionObjectives[i].travelObjComplete = 1;
                if (currentMissions[i].destStellar == -1)
                    currentMissionObjectives[i].travelObjComplete = 1;
                if (currentMissionObjectives[i].missionFailed != 0) {
                    DoMissionFailure(i);
                } else {
                    if (currentMissions[i].specialShipGoal == kMissionGoalEscort
                        && currentMissions[i].specialShipsKilled <= 0)
                        currentMissionObjectives[i].shipObjComplete = 1;
                    if (currentMissionObjectives[i].travelObjComplete != 0
                            && currentMissionObjectives[i].shipObjComplete != 0) {
                        DoMissionSuccess(i);
                        anySuccess = 1;
                    }
                }
            }
            MissionObjectivesCheck(i);
        }
    }
    PropagateMissionBitEffects();
    if (anySuccess)
        RandomizeMissionData();
}

/* loads or unloads what belongs to this stellar */
// FUNCTION: EVNOVA 0x004438d0
void MissionLandCargoCheck(short slot, short stel)
{
    if (StellarsAreIdentical(currentMissions[slot].destStellar, stel)) {
        if (currentMissions[slot].pickupMode == kPickupAtTravelStel && currentMissions[slot].cargoLoaded == 0) {
            if (DoMissionCargoPickup(currentMissions[slot].cargoType, currentMissions[slot].cargoQty)) {
                currentMissions[slot].cargoLoaded = 1;
                currentMissionObjectives[slot].travelObjComplete = 1;
                crashlog_mission_bit_set("doing mission cargo pickup",
                                         currentMissions[slot].name, 1,
                                         currentMissions[slot].misnIndex + kFirstResourceID, "");
                if (currentMissions[slot].loadCargoDesc != -1) {
                    ShowTheCursor();
                    ShowMissionText(slot, currentMissions[slot].loadCargoDesc);
                }
            }
        } else {
            currentMissionObjectives[slot].travelObjComplete = 1;
        }
        if (currentMissions[slot].dropoffMode == kDropOffAtTravelStel && currentMissions[slot].cargoLoaded != 0) {
            currentMissions[slot].cargoLoaded = 0;
            crashlog_mission_bit_set("doing mission cargo dropoff",
                                     currentMissions[slot].name, 1,
                                     currentMissions[slot].misnIndex + kFirstResourceID, "");
            if (currentMissions[slot].dropCargoDesc != -1) {
                ShowTheCursor();
                ShowMissionText(slot, currentMissions[slot].dropCargoDesc);
                ResetPlayerPrecalcedValues();
            }
            statusRedraw[kRedrawCargo] = 1;
        }
    }
    if (StellarsAreIdentical(currentMissions[slot].returnStellar, stel)) {
        if (currentMissions[slot].dropoffMode == kDropOffAtMissionEnd && currentMissions[slot].cargoLoaded != 0) {
            if (currentMissionObjectives[slot].shipObjComplete != 0
                || currentMissions[slot].specialShipGoal == kMissionGoalNone
                || (currentMissions[slot].specialShipGoal == kMissionGoalEscort
                    && currentMissions[slot].specialShipsKilled <= 0)) {
                currentMissions[slot].cargoLoaded = 0;
                crashlog_mission_bit_set("doing mission cargo dropoff",
                                         currentMissions[slot].name, 1,
                                         currentMissions[slot].misnIndex + kFirstResourceID, "");
                if (currentMissions[slot].dropCargoDesc != -1) {
                    ShowTheCursor();
                    ShowMissionText(slot, currentMissions[slot].dropCargoDesc);
                }
                statusRedraw[kRedrawCargo] = 1;
            }
        }
    }
}

/* what is reached, what has failed */
// FUNCTION: EVNOVA 0x00443c60
void MissionObjectivesCheck(short slot)
{
    Str255 buf;
    Rect vis;
    Rect shipRect;
    Boolean prevDone;
    short i;
    short count;
    short syst;

    if (currentMissionObjectives[slot].active == 0)
        return;
    if (currentMissions[slot].specialShipGoal == kMissionGoalNone
            && currentMissions[slot].specialShipCount > 0
            && currentMissions[slot].specialShipsJumpedIn <= 0
            && (currentMissions[slot].flags & kMissionAutoAbort) != 0)
        currentMissionObjectives[slot].shipObjComplete = 0;
    prevDone = currentMissionObjectives[slot].shipObjComplete;
    if (currentMissions[slot].specialShipGoal == kMissionGoalNone
            && currentMissions[slot].initialShipCount <= 0) {
        currentMissionObjectives[slot].shipObjComplete = 1;
    } else if (currentMissions[slot].initialShipCount > 0) {
        if (currentMissions[slot].specialShipGoal == kMissionGoalNone) {
            if ((currentMissions[slot].flags & kMissionAutoAbort) != 0) {
                if (currentMissions[slot].specialShipsJumpedIn > 0
                        || currentMissions[slot].specialShipStart != kShipStartJumpIn)
                    currentMissionObjectives[slot].shipObjComplete = 1;
            } else {
                currentMissionObjectives[slot].shipObjComplete = 1;
            }
        } else if (currentMissions[slot].specialShipsJumpedIn >= currentMissions[slot].initialShipCount
                || currentMissions[slot].specialShipCount == 0) {
            if (currentMissions[slot].specialShipGoal == kMissionGoalDestroy
                    && currentMissions[slot].specialShipsKilled >= currentMissions[slot].initialShipCount)
                currentMissionObjectives[slot].shipObjComplete = 1;
            if (currentMissions[slot].specialShipGoal == kMissionGoalDisable) {
                if (currentMissions[slot].specialShipsKilled > 0)
                    currentMissionObjectives[slot].missionFailed = 1;
                else if (currentMissions[slot].specialShipsDisabled >= currentMissions[slot].initialShipCount)
                    currentMissionObjectives[slot].shipObjComplete = 1;
            }
            if ((currentMissions[slot].specialShipGoal == kMissionGoalBoard
                 || currentMissions[slot].specialShipGoal == kMissionGoalRescue)
                    && currentMissions[slot].specialShipsBoarded >= currentMissions[slot].initialShipCount)
                currentMissionObjectives[slot].shipObjComplete = 1;
            if (currentMissions[slot].specialShipGoal == kMissionGoalEscort) {
                if (currentMissions[slot].specialShipsKilled > 0
                        || currentMissions[slot].specialShipsDisabled > 0) {
                    currentMissionObjectives[slot].missionFailed = 1;
                } else {
                    count = 0;
                    for (i = 1; i < kMaxShips; i++) {
                        if (slot == shipData[i].specialMission
                                && shipData[i].active != 0)
                            count++;
                    }
                    if (count == 0)
                        currentMissionObjectives[slot].shipObjComplete = 0;
                    else
                        currentMissionObjectives[slot].shipObjComplete = 1;
                }
            }
            if (currentMissions[slot].specialShipGoal == kMissionGoalObserve
                    && currentMissionObjectives[slot].shipObjComplete == 0
                    && gPause == 0) {
                if (currentMissions[slot].specialShipSyst >= 0
                        && currentMissions[slot].specialShipSyst < kMaxSystems)
                    syst = FindActiveCoLocatedSystem(currentMissions[slot].specialShipSyst);
                else
                    syst = -1;
                if ((syst == shipData[0].curSystem
                        || currentMissions[slot].specialShipSyst == kSystemWithPlayer)
                        && currentMissions[slot].specialShipsJumpedIn
                            >= currentMissions[slot].specialShipCount) {
                    for (i = 1; i < kMaxShips; i++) {
                        if (shipData[i].active != 0
                                && slot == shipData[i].specialMission
                                && shipData[i].sprite != 0
                                && ShipVisibleToShip(&shipData[i], shipData)) {
                            if (ShipCanCloak(&shipData[i])) {
                                vis = gSpriteWorld->windRect;
                                shipRect = shipData[i].sprite->destFrameRect;
                                InsetRect(&vis,
                                          ((shipRect.right - shipRect.left) * 0.75),
                                          ((shipRect.bottom - shipRect.top) * 0.75));
                                if (SectRect(&vis, &shipRect, &shipRect) != 0) {
                                    currentMissionObjectives[slot].shipObjComplete = 1;
                                    break;
                                }
                            } else {
                                currentMissionObjectives[slot].shipObjComplete = 1;
                                break;
                            }
                        }
                    }
                }
            }
            if (currentMissions[slot].specialShipGoal == kMissionGoalChaseOff) {
                if (currentMissions[slot].specialShipsKilled + currentMissions[slot].specialShipsJumpedOut
                        >= currentMissions[slot].initialShipCount)
                    currentMissionObjectives[slot].shipObjComplete = 1;
                else
                    currentMissionObjectives[slot].shipObjComplete = 0;
            }
        } else {
            currentMissionObjectives[slot].shipObjComplete = 0;
        }
    } else {
        currentMissionObjectives[slot].shipObjComplete = 1;
    }
    if (currentMissionObjectives[slot].missionFailed == 0 && currentMissions[slot].timeLeft <= 0
            && currentMissions[slot].timeLeft > kNoTimeLimit && portDialog == 0) {
        currentMissionObjectives[slot].missionFailed = 1;
        if ((currentMissionObjectives[slot].flags & kMissionHidden) == 0) {
            PlaySound(beepSnd[kBeepDenied], 1, gSoundVolume, gSoundVolume);
            GetIndString(buf, kGameStrList, kStrTimeLimitExceeded);
            DisplayComm((char *)buf, kCommFrames, 0, kCommTextSize, &rgbWhite, 0, 0);
        }
        QuickMissionFailure(slot);
    }
    if (currentMissionObjectives[slot].missionFailed == 0
            && currentMissionObjectives[slot].shipObjComplete != 0
            && prevDone != currentMissionObjectives[slot].shipObjComplete) {
        if (currentMissions[slot].shipDoneDesc != -1) {
            ShowTheCursor();
            ShowMissionText(slot, currentMissions[slot].shipDoneDesc);
        }
        if (currentMissions[slot].specialShipGoal != kMissionGoalNone) {
            crashlog_mission_bit_set("mission ship goal complete",
                                     currentMissions[slot].name, 1,
                                     currentMissions[slot].misnIndex + kFirstResourceID,
                                     currentMissions[slot].shipDoneSetString);
            EvalCurrentMissionBitSetString(currentMissions[slot].shipDoneSetString, slot);
        }
        if ((currentMissions[slot].flags & kMissionAutoAbort) != 0)
            AutoAbortMission(slot);
    }
}

/* puts names, cargo and dates in place of <DST>, <RST> and the like; briefing: which is on offer, else a slot */
// FUNCTION: EVNOVA 0x004444f0
void MungeBriefing(Boolean briefing, short which)
{
    char tokenStr[64];
    char destStelStr[64];
    char destSysStr[64];
    char retStelStr[64];
    char retSysStr[64];
    char cargoStr[64];
    char cargoQtyStr[64];
    char shipMsgStr[64];
    char deadlineStr[64];
    char playerNameStr[64];
    char nickStr[64];
    char playerShipStr[64];
    char personStr[64];
    char shipTypeStr[64];
    char prkStr[64];
    char srkStr[64];
    char payStr[64];
    char prkGovtStr[64];
    char srkGovtStr[64];
    char rrkStr[128];
    Str255 numStr;
    short i;
    short sys;
    short misn;
    short bestIdx;
    short bestVal;
    short len;
    int32_t pay;

    stringHandle = NULL;
    stringHandle = (Handle)AllocAHandle2(strlen(briefingTextPtr), 0);
    if (stringHandle == NULL)
        return;
    memmove(*stringHandle, briefingTextPtr, GetAHandleSize(stringHandle));
    len = kBriefingSize;
    for (i = 0; i < len; i++)
        briefingTextPtr[i] = '\0';

    strncpy(destStelStr, "[Error]", 10);
    strncpy(destSysStr, "[Error]", 10);
    strncpy(retStelStr, "[Error]", 10);
    strncpy(retSysStr, "[Error]", 10);
    strncpy(cargoStr, "[Error]", 10);
    strncpy(cargoQtyStr, "[Error]", 10);
    strncpy(shipMsgStr, "[Error]", 10);
    strncpy(deadlineStr, "[Error]", 10);
    strncpy(personStr, "[Error]", 10);
    strncpy(shipTypeStr, "[Error]", 10);
    strncpy(prkStr, "[Error]", 10);
    strncpy(srkStr, "[Error]", 10);
    strncpy(prkGovtStr, "[Error]", 10);
    strncpy(srkGovtStr, "[Error]", 10);
    strncpy(rrkStr, "[Error]", 10);
    strncpy(payStr, "[Error]", 10);

    if (briefing) {
        misn = which;
        if (misn != -1) {
            if (briefMissionInfo[misn].destStellar >= 0 &&
                briefMissionInfo[misn].destStellar < kMaxStellars) {
                strncpy(destStelStr, stellarData[briefMissionInfo[misn].destStellar].name, kTokenMax);
                PtoCstr((unsigned char *)destStelStr);
            }
            if (briefMissionInfo[misn].destSystem >= 0 &&
                briefMissionInfo[misn].destSystem < kMaxSystems) {
                sys = FindActiveCoLocatedSystem(briefMissionInfo[misn].destSystem);
                if (sys == -1)
                    sys = FindFirstCoLocatedSystem(briefMissionInfo[misn].destSystem);
                if (sys != -1) {
                    strncpy(destSysStr, (char *)systemData[sys].name, kTokenMax);
                    PtoCstr((unsigned char *)destSysStr);
                }
            }
            if (briefMissionInfo[misn].returnStellar >= 0 &&
                briefMissionInfo[misn].returnStellar < kMaxStellars) {
                strncpy(retStelStr, stellarData[briefMissionInfo[misn].returnStellar].name, kTokenMax);
                PtoCstr((unsigned char *)retStelStr);
            }
            if (briefMissionInfo[misn].returnSystem >= 0 &&
                briefMissionInfo[misn].returnSystem < kMaxSystems) {
                sys = FindActiveCoLocatedSystem(briefMissionInfo[misn].returnSystem);
                if (sys == -1)
                    sys = FindFirstCoLocatedSystem(briefMissionInfo[misn].returnSystem);
                if (sys != -1) {
                    strncpy(retSysStr, (char *)systemData[sys].name, kTokenMax);
                    PtoCstr((unsigned char *)retSysStr);
                }
            }

            if (strcmp(destStelStr, "[Error]") == 0) {
                if (strcmp(retStelStr, "[Error]") != 0)
                    strcpy(destStelStr, retStelStr);
            }
            if (strcmp(destSysStr, "[Error]") == 0) {
                if (strcmp(retSysStr, "[Error]") != 0)
                    strcpy(destSysStr, retSysStr);
            }

            if (briefMissionInfo[misn].cargoType >= 0 &&
                briefMissionInfo[misn].cargoType < kMaxCargo) {
                strncpy(cargoStr, (char *)lcCargoName[briefMissionInfo[misn].cargoType], kTokenMax);
                PtoCstr((unsigned char *)cargoStr);
                if (cargoStr[0] == '*') {
                    sys = strlen(cargoStr);
                    for (i = 0; i < sys; i++)
                        cargoStr[i] = cargoStr[i + 1];
                }
                NumToString(briefMissionInfo[misn].cargoUnits, numStr);
                strncpy(cargoQtyStr, (char *)numStr, kTokenMax);
                PtoCstr((unsigned char *)cargoQtyStr);
            }

            if (briefMissionInfo[misn].dueDate.month != gameTime.month ||
                briefMissionInfo[misn].dueDate.day != gameTime.day ||
                briefMissionInfo[misn].dueDate.year != gameTime.year)
                DateToLongString(briefMissionInfo[misn].dueDate, deadlineStr);

            pay = 0;
            if (briefMissionInfo[misn].payment > 0) {
                pay = briefMissionInfo[misn].payment;
            } else if (briefMissionInfo[misn].payment <= -(kPctOfCashBase + 1) &&
                       briefMissionInfo[misn].payment > -(kPctOfCashBase + 100)) {
                pay = abs(briefMissionInfo[misn].payment) - kPctOfCashBase;
                pay = (shipData[0].credits * (pay * 0.01));
            } else if (briefMissionInfo[misn].payment < kMissionCostFloor) {
                pay = kMissionCostFloor - briefMissionInfo[misn].payment;
            }
            if (pay >= 0) {
                payStr[0] = '\0';
                StrcatCommaNumber(pay, payStr);
            }
        }
    } else if (which != -1 && currentMissionObjectives[which].active != 0) {
        if (currentMissions[which].destStellar >= 0 &&
            currentMissions[which].destStellar < kMaxStellars) {
            strncpy(destStelStr, stellarData[currentMissions[which].destStellar].name, kTokenMax);
            PtoCstr((unsigned char *)destStelStr);
            if (stellarData[currentMissions[which].destStellar].system >= 0 &&
                stellarData[currentMissions[which].destStellar].system < kMaxSystems) {
                sys = FindActiveCoLocatedSystem(
                          stellarData[currentMissions[which].destStellar].system);
                if (sys == -1)
                    sys = FindFirstCoLocatedSystem(
                              stellarData[currentMissions[which].destStellar].system);
            } else {
                sys = -1;
            }
            if (sys == -1)
                sys = FindSystemFromStellar(currentMissions[which].destStellar);
            if (sys != -1) {
                strncpy(destSysStr, (char *)systemData[sys].name, kTokenMax);
                PtoCstr((unsigned char *)destSysStr);
            }
        }
        if (currentMissions[which].returnStellar >= 0 &&
            currentMissions[which].returnStellar < kMaxStellars) {
            strncpy(retStelStr, stellarData[currentMissions[which].returnStellar].name, kTokenMax);
            PtoCstr((unsigned char *)retStelStr);
            if (stellarData[currentMissions[which].returnStellar].system >= 0 &&
                stellarData[currentMissions[which].returnStellar].system < kMaxSystems) {
                sys = FindActiveCoLocatedSystem(
                          stellarData[currentMissions[which].returnStellar].system);
                if (sys == -1)
                    sys = FindFirstCoLocatedSystem(
                              stellarData[currentMissions[which].returnStellar].system);
            } else {
                sys = -1;
            }
            if (sys == -1)
                sys = FindSystemFromStellar(currentMissions[which].returnStellar);
            if (sys != -1) {
                strncpy(retSysStr, (char *)systemData[sys].name, kTokenMax);
                PtoCstr((unsigned char *)retSysStr);
            }
        }

        if (strcmp(destStelStr, "[Error]") == 0) {
            if (strcmp(retStelStr, "[Error]") != 0)
                strcpy(destStelStr, retStelStr);
        }
        if (strcmp(destSysStr, "[Error]") == 0) {
            if (strcmp(retSysStr, "[Error]") != 0)
                strcpy(destSysStr, retSysStr);
        }

        if (currentMissions[which].cargoType >= 0 &&
            currentMissions[which].cargoType < kMaxCargo) {
            strncpy(cargoStr, (char *)lcCargoName[currentMissions[which].cargoType], kTokenMax);
            PtoCstr((unsigned char *)cargoStr);
            if (cargoStr[0] == '*') {
                sys = strlen(cargoStr);
                for (i = 0; i < sys; i++)
                    cargoStr[i] = cargoStr[i + 1];
            }
            NumToString(currentMissions[which].cargoQty, numStr);
            strncpy(cargoQtyStr, (char *)numStr, kTokenMax);
            PtoCstr((unsigned char *)cargoQtyStr);
        }

        if (currentMissionObjectives[which].dueDate.month != gameTime.month ||
            currentMissionObjectives[which].dueDate.day != gameTime.day ||
            currentMissionObjectives[which].dueDate.year != gameTime.year)
            DateToLongString(currentMissionObjectives[which].dueDate, deadlineStr);

        strncpy(shipMsgStr, currentMissions[which].shipName, kTokenMax);
        PtoCstr((unsigned char *)shipMsgStr);

        /* BUG: pay is unset when the mission pays nothing: <PAY> shows a stray number */
        if (currentMissions[which].pay > 0) {
            pay = currentMissions[which].pay;
        } else if (currentMissions[which].pay <= -(kPctOfCashBase + 1) &&
                   currentMissions[which].pay > -(kPctOfCashBase + 100)) {
            pay = abs(currentMissions[which].pay) - kPctOfCashBase;
            pay = (shipData[0].credits * (pay * 0.01));
        } else if (currentMissions[which].pay < kMissionCostFloor) {
            pay = kMissionCostFloor - currentMissions[which].pay;
        }
        if (pay >= 0) {
            payStr[0] = '\0';
            StrcatCommaNumber(pay, payStr);
        }
    }

    if (offeringShipIndex >= 0 && offeringShipIndex < kMaxShips &&
        (shipData[offeringShipIndex].persType >= 0 &&
         shipData[offeringShipIndex].persType < kMaxPersons)) {
        strncpy(personStr,
                personData[shipData[offeringShipIndex].persType].name, kTokenMax);
        PtoCstr((unsigned char *)personStr);
    }

    strncpy(playerNameStr, (char *)playerName, kTokenMax);
    PtoCstr((unsigned char *)playerNameStr);
    if (playerNickname[0] != 0) {
        strncpy(nickStr, (char *)playerNickname, kTokenMax);
        PtoCstr((unsigned char *)nickStr);
    } else {
        strncpy(nickStr, (char *)playerName, kTokenMax); /* BUG: no PtoCstr: the length byte shows */
    }
    strncpy(playerShipStr, (char *)shipName, kTokenMax);
    PtoCstr((unsigned char *)playerShipStr);
    strncpy(shipTypeStr, (char *)shipClass[shipData[0].type].name, kTokenMax);
    PtoCstr((unsigned char *)shipTypeStr);

    bestIdx = -1;
    for (i = 0; i < kMaxRanks; i++) {
        if (rankData[i].active != 0 && rankData[i].loaded != 0 &&
            strlen(rankData[i].convName) != 0 &&
            (rankData[i].priority > bestVal || bestIdx == -1)) {
            bestIdx = i;
            bestVal = rankData[i].priority;
        }
    }
    if (bestIdx != -1) {
        strcpy(prkStr, rankData[bestIdx].convName);
    } else {
        strcpy(prkStr, "");
        StrcatIndCString(prkStr, kGameStrList, kStrCaptain);
    }

    bestIdx = -1;
    for (i = 0; i < kMaxRanks; i++) {
        if (rankData[i].active != 0 && rankData[i].loaded != 0 &&
            strlen(rankData[i].shortName) != 0 &&
            (rankData[i].priority > bestVal || bestIdx == -1)) {
            bestIdx = i;
            bestVal = rankData[i].priority;
        }
    }
    if (bestIdx != -1) {
        strcpy(srkStr, rankData[bestIdx].shortName);
    } else {
        strcpy(srkStr, "");
        StrcatIndCString(srkStr, kGameStrList, kStrCaptain);
    }

    bestIdx = -1;
    /* BUG: the two are swapped: <PRKn> shows the rank of <SRKn>'s government, or "captain" */
    if (descRankGovt[0] != -1) {
        for (i = 0; i < kMaxRanks; i++) {
            if (rankData[i].active != 0 && rankData[i].loaded != 0 &&
                descRankGovt[0] == rankData[i].govt &&
                strlen(rankData[i].shortName) != 0 &&
                (rankData[i].priority > bestVal || bestIdx == -1)) {
                bestIdx = i;
                bestVal = rankData[i].priority;
            }
        }
    }
    if (bestIdx != -1) {
        strcpy(prkGovtStr, rankData[bestIdx].shortName);
    } else {
        strcpy(prkGovtStr, "");
        StrcatIndCString(prkGovtStr, kGameStrList, kStrCaptain);
    }

    bestIdx = -1;
    if (descRankGovt[1] != -1) {
        for (i = 0; i < kMaxRanks; i++) {
            if (rankData[i].active != 0 && rankData[i].loaded != 0 &&
                descRankGovt[1] == rankData[i].govt &&
                strlen(rankData[i].shortName) != 0 &&
                (rankData[i].priority > bestVal || bestIdx == -1)) {
                bestIdx = i;
                bestVal = rankData[i].priority;
            }
        }
    }
    if (bestIdx != -1) {
        strcpy(srkGovtStr, rankData[bestIdx].shortName);
    } else {
        strcpy(srkGovtStr, "");
        StrcatIndCString(srkGovtStr, kGameStrList, kStrCaptain);
    }

    if (recentActivatedRank != -1) {
        strcpy(rrkStr, rankData[recentActivatedRank].name);
    } else {
        strcpy(rrkStr, "");
        StrcatIndCString(rrkStr, kGameStrList, kStrCaptain);
    }

    MungeForSymbol("<DST>", destStelStr);
    MungeForSymbol("<DSY>", destSysStr);
    MungeForSymbol("<RST>", retStelStr);
    MungeForSymbol("<RSY>", retSysStr);
    MungeForSymbol("<CT>", cargoStr);
    MungeForSymbol("<CQ>", cargoQtyStr);
    MungeForSymbol("<SN>", shipMsgStr);
    MungeForSymbol("<DL>", deadlineStr);
    MungeForSymbol("<PN>", playerNameStr);
    MungeForSymbol("<PNN>", nickStr);
    MungeForSymbol("<PSN>", playerShipStr);
    MungeForSymbol("<PST>", shipTypeStr);
    MungeForSymbol("<OSN>", personStr);
    MungeForSymbol("<PRK>", prkStr);
    MungeForSymbol("<SRK>", srkStr);
    MungeForSymbol("<RRK>", rrkStr);
    MungeForSymbol("<PAY>", payStr);
    MungeForSymbol("<REG>", RT3_GetDisplayName());

    if (descRankGovt[0] != -1) {
        sprintf(tokenStr, "<PRK%i>", descRankGovt[0] + kFirstResourceID);
        MungeForSymbol(tokenStr, srkGovtStr);
    }
    if (descRankGovt[1] != -1) {
        sprintf(tokenStr, "<SRK%i>", descRankGovt[1] + kFirstResourceID);
        MungeForSymbol(tokenStr, prkGovtStr);
    }

    if (leetMode != 0) {
        MungeForSymbol("you", "j00");
        MungeForSymbol("You", "j00");
        MungeForSymbol("ck", "x0r");
        MungeForSymbol("i", "1");
        MungeForSymbol("I", "1");
        MungeForSymbol("e", "3");
        MungeForSymbol("E", "3");
        MungeForSymbol("l", "7");
        MungeForSymbol("L", "7");
    }

    if (GetAHandleSize(stringHandle) <= kBriefingSize) {
        memmove(briefingTextPtr, *stringHandle, GetAHandleSize(stringHandle));
    } else {
        memmove(briefingTextPtr, *stringHandle, kBriefingSize);
    }
    DeallocAHandle(stringHandle);
    stringHandle = NULL;
}

/* each needle in stringHandle becomes replacement */
// FUNCTION: EVNOVA 0x00445d70
void MungeForSymbol(char *needle, char *replacement)
{
    short needleLen;
    short replLen;
    short at;

    needleLen = strlen(needle);
    replLen = strlen(replacement);
    at = 0;
    do {
        at = ReplaceInHandle(stringHandle, at, needle, needleLen, replacement, replLen);
    } while (at >= 0);
}

#define kMissionInfoDlogID   1012
#define kMissionInfoPictID   8517

/* DLOG 1012's items */
#define kInfoItemDone        1
#define kInfoItemList        2
#define kInfoItemTitle       3
#define kInfoItemBriefing    4
#define kInfoItemAbort       5
#define kInfoItemMap         6
#define kInfoItemDate        7

/* fills the list of missions under way */
// FUNCTION: EVNOVA 0x00445dc0
void SetupMissionInfoList(void)
{
    char nameBuf[256];
    char marker[256];
    short i;
    short count;
    short itemType;
    Handle itemHandle;
    unsigned char hasScrollbar;
    Point cellSize;
    Rect box;
    Point rowPt;
    Rect cellBounds;
    int32_t len;

    for (i = 0; i < kMaxActiveMissions; i++)
        activeMissions[i] = -1;

    count = 0;
    for (i = 0; i < kMaxActiveMissions; i++) {
        if (currentMissionObjectives[i].active != 0
                && (currentMissionObjectives[i].flags & kMissionHidden) == 0) {
            activeMissions[count] = i;
            count++;
        }
    }

    SetDialogGWorld(missionInfoDialog);
    GetDialogItem(missionInfoDialog, kInfoItemList, &itemType, &itemHandle, &box);
    SetRect(&cellBounds, 0, 0, 1, count);

    TextFont(smallTextFont);
    TextSize(smallTextSize);

    cellSize.v = (ceListItemBaseHeight * 1.5); /* F12.03 */
    if (cellSize.v * count <= box.bottom - box.top) {
        hasScrollbar = 0;
    } else {
        box.right -= kScrollBarWidth;
        hasScrollbar = 1;
    }
    cellSize.h = box.right - box.left;
    missionInfoList = LNew(&box, &cellBounds, cellSize,
        (ListDrawProcPtr)MissionListDefinition, (CGrafPtr)missionInfoDialog, hasScrollbar);
    LockAHandle((Handle)missionInfoList);
    UnlockAHandle((Handle)missionInfoList);

    rowPt.h = rowPt.v = 0;
    for (i = 0; i < kMaxActiveMissions; i++) {
        if (currentMissionObjectives[i].active == 0
                || (currentMissionObjectives[i].flags & kMissionHidden) != 0)
            continue;

        strncpy(marker, "", 3);
        if (currentMissionObjectives[i].missionFailed != 0)
            strncpy(marker, "\xa5 ", 4);

        strncpy(nameBuf, currentMissions[i].name, kNameMax);
        PtoCstr((unsigned char *)nameBuf);
        strncpy(briefingTextPtr, nameBuf, kNameMax);
        MungeBriefing(0, i);
        strncpy(nameBuf, briefingTextPtr, kNameMax);
        strcat(marker, nameBuf);
        len = strlen(marker);
        LSetCell(marker, len, rowPt, missionInfoList);
        rowPt.v++;
    }

    rowPt.h = rowPt.v = 0;
    LSetSelect(1, rowPt, missionInfoList);
    LSetDrawingMode(1, missionInfoList);
    LAutoScroll(missionInfoList);
}

// FUNCTION: EVNOVA 0x00446150
void DoMissionInfoDialog(void)
{
    Point cell;
    short itemHit;
    short i;
    short count;
    short n;
    short savedStellar;
    short savedTargetKind;
    Boolean done;
    short halfH;
    short unused;
    Rect bounds;

    done = 0;
    if (screenFaded != 0)
        return;
    PlaySound(beepSnd[kBeepAttention], 1, gSoundVolume, gSoundVolume);
    unused = 0;
    missionInfoDialog = NULL;
    missionInfoDialog = GetNewDialog(kMissionInfoDlogID, MissionInfoDialogUpdate,
                                     MissionInfoFilter);
    if (missionInfoDialog == NULL)
        return;
    missionInfoBackgroundPic = GetPicture(kMissionInfoPictID);
    CenterWindow(FrontWindow(missionInfoDialog), gWind);
    ShowWindowNoFlash(FrontWindow(missionInfoDialog));
    SetDialogGWorld(missionInfoDialog);
    FlushEvents(everyEvent - diskMask, 0);
    RedrawDialog(missionInfoDialog);
    SetupMissionInfoList();
    selMissionInfoListItem = 0;
    LoadDescription(briefingTextPtr,
                    currentMissions[activeMissions[selMissionInfoListItem]].quickBriefDesc);
    MungeBriefing(0, activeMissions[selMissionInfoListItem]);
    showAbortMissionButton =
        currentMissions[activeMissions[selMissionInfoListItem]].canAbort;
    MissionInfoDialogUpdate();
    SelectWindow(FrontWindow(missionInfoDialog));
    BringToFront(FrontWindow(missionInfoDialog));
    do {
        if (gQuit != 0)
            done = 1;
        MyModalDialog(missionInfoDialog, MissionInfoFilter, &itemHit, 0);
        if (itemHit == kInfoItemDone)
            done = 1;
        if (itemHit == kInfoItemMap && missionDialog == NULL) {
            greenMissionSyst = -1;
            multiArrowsOnSingleSystem = 0;
            if (selMissionInfoListItem != -1) {
                if ((currentMissions[activeMissions[selMissionInfoListItem]].flags & kMissionBriefingArrow)
                    != 0) {
                    if (currentMissions[activeMissions[selMissionInfoListItem]].destStellar != -1) {
                        greenMissionSyst = stellarData[
                            currentMissions[activeMissions[selMissionInfoListItem]].destStellar].system;
                    } else if (currentMissions[activeMissions[selMissionInfoListItem]].returnStellar != -1) {
                        greenMissionSyst = stellarData[
                            currentMissions[activeMissions[selMissionInfoListItem]].returnStellar].system;
                    }
                }
            }
            savedStellar = shipData[0].targetStellar;
            savedTargetKind = shipData[0].navTargetKind;
            hypergateMapMode = 0;
            DoSystemMap();
            /* BUG: never true here, so a route picked on the map replaces the docked stellar */
            if (missionDialog != NULL) {
                shipData[0].targetStellar = savedStellar;
                shipData[0].navTargetKind = savedTargetKind;
            }
            if (portDialog != NULL) {
                SetDialogGWorld(portDialog);
                RedrawDialog(portDialog);
                PortDialogUpdate();
            }
            greenMissionSyst = -1;
            multiArrowsOnSingleSystem = 1;
            SetDialogGWorld(missionInfoDialog);
            RedrawDialog(missionInfoDialog);
            MissionInfoDialogUpdate();
        }
        if (itemHit == kInfoItemAbort) {
            if (selMissionInfoListItem == -1) {
                PlaySound(beepSnd[kBeepDenied], 1, gSoundVolume, gSoundVolume);
                DrawMissionInfoButtons(-1);
            } else {
                if (currentMissions[activeMissions[selMissionInfoListItem]].canAbort != 0) {
                    if ((currentMissions[activeMissions[selMissionInfoListItem]].flags & kMissionAbortPenalty)
                        != 0 && currentMissions[activeMissions[selMissionInfoListItem]].compGovt != -1) {
                        for (i = 0; i < kMaxSystems; i++) {
                            if (systemData[i].govt
                                == currentMissions[activeMissions[selMissionInfoListItem]].compGovt)
                                playerRecord[i] -=
                                    currentMissions[activeMissions[selMissionInfoListItem]].compReward * 5;
                        }
                    }
                    AbortMission(activeMissions[selMissionInfoListItem], 1);
                    count = 0;
                    for (i = 0; i < kMaxActiveMissions; i++) {
                        if (currentMissionObjectives[i].active != 0)
                            count++;
                    }
                    if (count > 0) {
                        if (missionInfoList != NULL)
                            LDispose(missionInfoList);
                        SetupMissionInfoList();
                        selMissionInfoListItem = -1;
                        RedrawDialog(missionInfoDialog);
                        cell.h = cell.v = 0;
                        while (cell.v < (*missionInfoList)->dataBounds.bottom) {
                            LSetSelect(0, cell, missionInfoList);
                            cell.v++;
                        }
                        LAutoScroll(missionInfoList);
                        for (i = 0; i < kMaxActiveMissions; i++)
                            activeMissions[i] = -1;
                        n = 0;
                        for (i = 0; i < kMaxActiveMissions; i++) {
                            /* BUG: takes the hidden ones too: the rows of the list no longer agree */
                            if (currentMissionObjectives[i].active != 0) {
                                activeMissions[n] = i;
                                n++;
                            }
                        }
                    } else {
                        done = 1;
                    }
                    DrawStatusCargo();
                    SetDialogGWorld(missionInfoDialog);
                }
            }
        }
    } while (!done);
    if (missionInfoList != NULL)
        LDispose(missionInfoList);
    GetDialogHalfSize(missionInfoDialog, count, halfH);
    DisposeDialogNoFlash(missionInfoDialog);
    missionInfoDialog = NULL;
    if (missionInfoBackgroundPic != NULL) {
        QDReleaseResource(missionInfoBackgroundPic);
        missionInfoBackgroundPic = NULL;
    }
    RedrawDialogs(1);
    PlaySound(beepSnd[kBeepShort], 1, gSoundVolume, gSoundVolume);
}

// FUNCTION: EVNOVA 0x00446770
Boolean MissionInfoFilter(int32_t unused, EventRecord *ev, short *itemHit)
{
    Rect box;
    short itemType;
    Point where;
    Point cell;
    Handle item;
    int c;
    short old;
    short i;
    short count;

    if (ev->what == kKeyDown || ev->what == kAutoKey) {
        QuickKeyCheckHandler();
        if (QuickKeyCheck(keyPrefs.map)) {
            *itemHit = kInfoItemMap;
            return 1;
        }
        c = ev->message & charCodeMask;
        if (ev->what == kKeyDown) {
            if (IsDoneKey(c) || KeyCheck(keyPrefs.missions)) {
                *itemHit = kInfoItemDone;
                return 1;
            }
        }
        if (c == kTabChar || c == kDownArrowChar) {
            cell.h = 0;
            cell.v = selMissionInfoListItem;
            if (selMissionInfoListItem != -1) {
                LSetSelect(0, cell, missionInfoList);
                GetListCellRect(&box, cell, missionInfoList);
                if (box.bottom >= (*missionInfoList)->rView.bottom)
                    LScroll(0, 1, missionInfoList);
            }
            old = selMissionInfoListItem;
            count = 0;
            for (i = 0; i < kMaxActiveMissions; i++) {
                if (currentMissionObjectives[i].active != 0)
                    count++;
            }
            if (count > 0) {
                do {
                    selMissionInfoListItem++;
                    if (selMissionInfoListItem >= kMaxActiveMissions)
                        selMissionInfoListItem = 0;
                } while (activeMissions[selMissionInfoListItem] == -1);
            }
            strncpy(briefingTextPtr, "", 3);
            if (selMissionInfoListItem != -1) {
                LoadDescription(briefingTextPtr,
                                currentMissions[activeMissions[selMissionInfoListItem]].quickBriefDesc);
                MungeBriefing(0, activeMissions[selMissionInfoListItem]);
                cell.v = selMissionInfoListItem;
                LSetSelect(1, cell, missionInfoList);
                LAutoScroll(missionInfoList);
                showAbortMissionButton =
                    currentMissions[activeMissions[selMissionInfoListItem]].canAbort;
            } else {
                showAbortMissionButton = 0;
            }
            if (selMissionInfoListItem != old) {
                InvalDialogItem(missionInfoDialog, kInfoItemBriefing);
                InvalDialogItem(missionInfoDialog, kInfoItemAbort);
            }
        }
        if (c == kUpArrowChar) {
            cell.h = 0;
            cell.v = selMissionInfoListItem;
            if (selMissionInfoListItem != -1) {
                LSetSelect(0, cell, missionInfoList);
                GetListCellRect(&box, cell, missionInfoList);
                if (box.top <= (*missionInfoList)->rView.top)
                    LScroll(0, -1, missionInfoList);
            }
            old = selMissionInfoListItem;
            count = 0;
            for (i = 0; i < kMaxActiveMissions; i++) {
                if (currentMissionObjectives[i].active != 0)
                    count++;
            }
            if (count > 0) {
                do {
                    selMissionInfoListItem--;
                    if (selMissionInfoListItem < 0)
                        selMissionInfoListItem = kMaxActiveMissions - 1;
                } while (activeMissions[selMissionInfoListItem] == -1);
            }
            strncpy(briefingTextPtr, "", 3);
            if (selMissionInfoListItem != -1) {
                LoadDescription(briefingTextPtr,
                                currentMissions[activeMissions[selMissionInfoListItem]].quickBriefDesc);
                MungeBriefing(0, activeMissions[selMissionInfoListItem]);
                cell.v = selMissionInfoListItem;
                LSetSelect(1, cell, missionInfoList);
                LAutoScroll(missionInfoList);
                showAbortMissionButton =
                    currentMissions[activeMissions[selMissionInfoListItem]].canAbort;
            } else {
                showAbortMissionButton = 0;
            }
            if (selMissionInfoListItem != old) {
                InvalDialogItem(missionInfoDialog, kInfoItemBriefing);
                InvalDialogItem(missionInfoDialog, kInfoItemAbort);
            }
        }
    }
    if (ev->what == kMouseDown) {
        where = ev->where;
        GetDialogItem(missionInfoDialog, kInfoItemList, &itemType, &item, &box);
        if (PtInRectPoint(where, &box)) {
            LClick(where, ev->modifiers, missionInfoList);
            old = selMissionInfoListItem;
            selMissionInfoListItem = -1;
            cell.h = 0;
            for (cell.v = 0; cell.v < (*missionInfoList)->dataBounds.bottom; cell.v++) {
                if (LGetSelect(0, &cell, missionInfoList)) {
                    selMissionInfoListItem = cell.v;
                    break;
                }
            }
            strncpy(briefingTextPtr, "", 3);
            if (selMissionInfoListItem != -1) {
                LoadDescription(briefingTextPtr,
                                currentMissions[activeMissions[selMissionInfoListItem]].quickBriefDesc);
                MungeBriefing(0, activeMissions[selMissionInfoListItem]);
                showAbortMissionButton =
                    currentMissions[activeMissions[selMissionInfoListItem]].canAbort;
            } else {
                showAbortMissionButton = 0;
            }
            if (selMissionInfoListItem != old) {
                InvalDialogItem(missionInfoDialog, kInfoItemBriefing);
                InvalDialogItem(missionInfoDialog, kInfoItemAbort);
            }
        }
        MissionInfoDialogUpdate();
        count = TrackMissionInfoButtons(where);
        if (count == 0) {
            *itemHit = kInfoItemDone;
            return 1;
        }
        if (count == 1) {
            *itemHit = kInfoItemAbort;
            return 1;
        }
        *itemHit = -1;
        return 1;
    }
    if (ev->what == kUpdateEvt) {
        SetDialogGWorld(missionInfoDialog);
        MissionInfoDialogUpdate();
    }
    return 0;
}

// FUNCTION: EVNOVA 0x00446e00
void MissionInfoDialogUpdate(void)
{
    short itemType;
    Handle item;
    char text[256];
    Rect box;
    Rect bounds;

    SetGWorldContainer(&loadPort);
    TextFont(smallTextFont);
    TextSize(smallTextSize);
    RGBForeColor(blackColor);
    PaintDialogBackground(missionInfoDialog, missionInfoBackgroundPic);
    RGBForeColor(blackColor);
    GetDialogItem(missionInfoDialog, kInfoItemTitle, &itemType, &item, &box);
    RGBForeColor(&rgbMedGrey);
    MoveTo(box.left, box.bottom);
    DrawIndString(kGameStrList, kStrActiveMissions);
    RGBForeColor(blackColor);
    RGBForeColor(&rgbDarkGrey);
    DateToMedString(gameTime, text);
    CtoPstr(text);
    GetDialogItem(missionInfoDialog, kInfoItemDate, &itemType, &item, &box);
    CE_SetPen((box.right + box.left) / 2 - StringWidth((unsigned char *)text) / 2, /* F12.04 */
              box.top + smallTextSize - 9 + CE_Scale(9));
    DrawString((unsigned char *)text);
    RGBForeColor(blackColor);
    GetDialogItem(missionInfoDialog, kInfoItemBriefing, &itemType, &item, &box);
    if (RectInRgn(&box, GetCWindowVisRgn(FrontWindow(missionInfoDialog)))) {
        if (selMissionInfoListItem != -1) {
            RGBForeColor(blackColor);
            TextFont(smallTextFont);
            TextSize(smallTextSize);
            TETextBox(briefingTextPtr, strlen(briefingTextPtr), &box, 0);
            InvertRect(&box);
        } else {
            RGBForeColor(blackColor);
            PaintRect(&box);
        }
    }
    DrawMissionInfoButtons(-1);
    if (missionInfoList != NULL)
        LUpdate(missionInfoList);
    SWSetPortToWindow(gSpriteWorld);
    SetDialogGWorld(missionInfoDialog);
    CopyLoadPortToDialog(missionInfoDialog, GetCWindowVisRgn(FrontWindow(missionInfoDialog)));
    TextFont(smallTextFont);
    TextSize(smallTextSize);
    RGBForeColor(blackColor);
    if (missionInfoList != NULL) {
        SetDialogGWorld(missionInfoDialog);
        LUpdate(missionInfoList);
    }
}

// FUNCTION: EVNOVA 0x00447170
Boolean SingleMissionFilter(int32_t unused, EventRecord *ev, short *itemHit)
{
    Rect box;
    short itemType;
    Point where;
    Handle item;
    short button;
    int c;

    QuickKeyCheckHandler();
    if (QuickKeyCheck(keyPrefs.map) && mapDialog == NULL) {
        *itemHit = kBriefItemMap;
        return 1;
    }
    if (QuickKeyCheck(keyPrefs.playerInfo) && infoDialog == NULL) {
        *itemHit = kBriefItemPlayerInfo;
        return 1;
    }
    if (QuickKeyCheck(keyPrefs.missions) && missionInfoDialog == NULL) {
        *itemHit = kBriefItemMissionInfo;
        return 1;
    }
    if (ev->what == kKeyDown || ev->what == kAutoKey) {
        c = ev->message & charCodeMask;
        c = tolower(c);
        if (ev->what == kKeyDown) {
            if (IsReturnChar(c)) {
                *itemHit = kItemAccept;
                return 1;
            }
            if (tolower(missionButtonLabel[0][1]) != tolower(missionButtonLabel[1][1])) {
                if (c == tolower(missionButtonLabel[0][1])) {
                    *itemHit = kItemAccept;
                    return 1;
                }
                if (canRefuseMission != 0 && c == tolower(missionButtonLabel[1][1])) {
                    *itemHit = kItemRefuse;
                    return 1;
                }
            }
        }
        if (canScrollTextUp != 0) {
            if (c == kUpArrowChar) {
                *itemHit = kItemScrollUp;
                return 1;
            }
            if (c == kHomeChar) {
                ScrollDialogText(missionDialog, kItemBriefText, offerTextHandle, kScrollToEnd, 1);
                *itemHit = -1;
                canScrollTextUp = 0;
                return 1;
            }
            if (c == kPageUpChar) {
                ScrollDialogText(missionDialog, kItemBriefText, offerTextHandle, kScrollStep, 1);
                *itemHit = -1;
                return 1;
            }
        }
        if (canScrollTextDown != 0) {
            if (c == kDownArrowChar) {
                *itemHit = kItemScrollDown;
                return 1;
            }
            if (c == kEndChar) {
                ScrollDialogText(missionDialog, kItemBriefText, offerTextHandle, -kScrollToEnd, 1);
                *itemHit = -1;
                canScrollTextDown = 0;
                return 1;
            }
            if (c == kPageDownChar) {
                ScrollDialogText(missionDialog, kItemBriefText, offerTextHandle, -kScrollStep, 1);
                *itemHit = -1;
                return 1;
            }
        }
    }
    if (ev->what == kMouseDown) {
        where = ev->where;
        if (canScrollTextUp != 0) {
            GetDialogItem(missionDialog, kItemScrollUp, &itemType, &item, &box);
            if (PtInRectPoint(where, &box) && canScrollTextUp != 0) {
                lastTextScrollTime = ReadTick();
                while (StillDown()) {
                    BusyIdle();
                    ScrollDialogText(missionDialog, kItemBriefText, offerTextHandle, 1, 1);
                    SetDialogGWorld(missionDialog);
                    DrawSingleMissionButtons(2);
                    while (lastTextScrollTime == ReadTick() && StillDown())
                        BusyIdle();
                }
                SetDialogGWorld(missionDialog);
                DrawSingleMissionButtons(-1);
                *itemHit = -1;
                return 1;
            }
        }
        if (canScrollTextDown != 0) {
            GetDialogItem(missionDialog, kItemScrollDown, &itemType, &item, &box);
            if (PtInRectPoint(where, &box) && canScrollTextDown != 0) {
                lastTextScrollTime = ReadTick();
                while (StillDown()) {
                    BusyIdle();
                    ScrollDialogText(missionDialog, kItemBriefText, offerTextHandle, -1, 1);
                    SetDialogGWorld(missionDialog);
                    DrawSingleMissionButtons(3);
                    while (lastTextScrollTime == ReadTick() && StillDown())
                        BusyIdle();
                }
                SetDialogGWorld(missionDialog);
                DrawSingleMissionButtons(-1);
                *itemHit = -1;
                return 1;
            }
        }
        SingleMissionDialogUpdate();
        button = TrackSingleMissionButtons(where);
        if (button == 0) {
            *itemHit = kItemAccept;
            return 1;
        }
        if (button == 1) {
            *itemHit = kItemRefuse;
            return 1;
        }
        *itemHit = -1;
        return 1;
    }
    if (ev->what == kUpdateEvt) {
        SetDialogGWorld(missionDialog);
        SingleMissionDialogUpdate();
    }
    return 0;
}

// FUNCTION: EVNOVA 0x00447680
void SingleMissionDialogUpdate(void)
{
    PicHandle loaded;
    Rect r;
    Rect r2;
    short itemType;
    Handle item;

    SetGWorldContainer(&loadPort);
    TextFont(smallTextFont);
    TextSize(smallTextSize);
    RGBForeColor(blackColor);
    PaintRect(GetDialogPortRect(missionDialog));
    if (descResourcePictId < kFirstResourceID) {
        if (missionBackgroundPic[kBackdropMiddle] != NULL) {
            QDGetPictureBounds(missionBackgroundPic[kBackdropMiddle], &r);
            OffsetRect(&r, -r.left, -r.top);
            if (missionBackgroundPic[kBackdropTop] != NULL) {
                QDGetPictureBounds(missionBackgroundPic[kBackdropTop], &r2);
                OffsetRect(&r2, -r2.left, -r2.top);
                OffsetRect(&r, 0, r2.bottom);
            }
            CE_ScaleOffsetRect(&r, GetDialogPortRect(missionDialog)->left, /* F12.05 */
                               GetDialogPortRect(missionDialog)->top);
            DrawPicHandle(missionBackgroundPic[kBackdropMiddle], &r);
        }
        if (missionBackgroundPic[kBackdropTop] != NULL) {
            QDGetPictureBounds(missionBackgroundPic[kBackdropTop], &r);
            OffsetRect(&r, -r.left, -r.top);
            CE_ScaleOffsetRect(&r, GetDialogPortRect(missionDialog)->left, /* F12.06 */
                               GetDialogPortRect(missionDialog)->top);
            DrawPicHandle(missionBackgroundPic[kBackdropTop], &r);
        }
        if (missionBackgroundPic[kBackdropBottom] != NULL) {
            QDGetPictureBounds(missionBackgroundPic[kBackdropBottom], &r);
            OffsetRect(&r, -r.left, -r.top);
            CE_ScaleOffsetRectBottom(&r, GetDialogPortRect(missionDialog)->left, /* F12.07 */
                                     GetDialogPortRect(missionDialog)->bottom - (r.bottom - r.top));
            DrawPicHandle(missionBackgroundPic[kBackdropBottom], &r);
        }
    } else if (missionBackgroundPic[0] != NULL) {
        DrawPicHandle(missionBackgroundPic[0], GetDialogPortRect(missionDialog));
    }
    DrawSingleMissionButtons(-1);
    if (descResourcePictId >= kFirstResourceID) {
        GetDialogItem(missionDialog, kItemOfferPict, &itemType, &item, &r);
        if (RectInRgn(&r, GetCWindowVisRgn(FrontWindow(missionDialog)))) {
            loaded = GetPicture(descResourcePictId);
            if (loaded != NULL) {
                DrawPicHandle(loaded, &r);
                QDReleaseResource(loaded);
            }
        }
    }
    (*offerTextHandle)->inPort = (GrafPtr)loadPort.world;
    GetDialogItem(missionDialog, kItemBriefText, &itemType, &item, &r);
    RGBForeColor(whiteColor);
    BackColor(blackColor);
    TEUpdate(&r, offerTextHandle);
    RGBForeColor(blackColor);
    BackColor(whiteColor);
    (*offerTextHandle)->inPort = (GrafPtr)GetDialogPort(missionDialog);
    SWSetPortToWindow(gSpriteWorld);
    SetDialogGWorld(missionDialog);
    CopyLoadPortToDialog(missionDialog, GetCWindowVisRgn(FrontWindow(missionDialog)));
}

/* the auxiliary ships of the mission belong into sys */
// FUNCTION: EVNOVA 0x00447a30
Boolean ValidAuxShipSystem(short sys, short slot)
{
    short spec;
    short i;

    spec = currentMissions[slot].auxShipSyst;
    if (spec == kSystemCurrent || spec == kSystemWithPlayer) {
        if (sys == shipData->curSystem)
            return 1;
    } else if (spec == kAuxSystOfTravelStel) {
        if (currentMissions[slot].destStellar != -1) {
            if (sys == stellarData[currentMissions[slot].destStellar].system)
                return 1;
        }
    } else if (spec == kAuxSystOfReturnStel) {
        if (currentMissions[slot].returnStellar != -1) {
            if (sys == stellarData[currentMissions[slot].returnStellar].system)
                return 1;
        }
    } else if (spec >= kFirstResourceID && spec < kFirstResourceID + kMaxSystems) {
        if (sys == spec - kFirstResourceID)
            return 1;
        if (sys == FindActiveCoLocatedSystem(spec - kFirstResourceID))
            return 1;
    } else if (spec >= kSelLinked && spec < kSelIndependent) {
        if (sys == spec - kSelLinked)
            return 1;
        for (i = 0; i < kMaxSystemLinks; i++) {
            if (sys == systemData[spec - kSelLinked].links[i])
                return 1;
        }
    } else if (spec >= kSelIndependent && spec < kSelAllied) {
        if (systemData[sys].govt == spec - kSelGovt)
            return 1;
    } else if (spec >= kSelAllied && spec < kSelNotGovt) {
        if (systemData[sys].govt >= 0) {
            if (systemData[sys].govt == spec - kSelAllied)
                return 1;
            if (GovtAllies(systemData[sys].govt, spec - kSelAllied))
                return 1;
        }
    } else if (spec >= kSelNotGovt && spec < kSelEnemy) {
        if (systemData[sys].govt != spec - kSelNotGovt)
            return 1;
    } else if (spec >= kSelEnemy && spec < kSelClass) {
        if (systemData[sys].govt >= 0) {
            if ((govtData[spec - kSelEnemy].flags & kGovtXenophobic) > 0U &&
                systemData[sys].govt != spec - kSelEnemy &&
                !GovtAllies(systemData[sys].govt, spec - kSelEnemy))
                return 1;
            if (GovtEnemies(systemData[sys].govt, spec - kSelEnemy))
                return 1;
        }
    } else if (spec >= kSelClass && spec < kSelNotClass) {
        if (systemData[sys].govt >= 0) {
            if (GovtSharedClass(systemData[sys].govt, spec - kSelClass))
                return 1;
        }
    } else if (spec >= kSelNotClass && spec < kSelEnd) {
        if (systemData[sys].govt >= 0) {
            if (!GovtSharedClass(systemData[sys].govt, spec - kSelNotClass))
                return 1;
        }
    }
    return 0;
}

/* one that ends by itself as soon as it has begun, for its strings alone */
// FUNCTION: EVNOVA 0x00447d90
void AutoAbortMission(short slot)
{
    short i;

    crashlog_mission_bit_set("auto-aborting mission", currentMissions[slot].name, 1,
                             currentMissions[slot].misnIndex + kFirstResourceID,
                             currentMissions[slot].abortSetString);
    EvalCurrentMissionBitSetString(currentMissions[slot].abortSetString, slot);
    if (currentMissions[slot].datePostIncrement > 0) {
        crashlog_print_mdy(&gameTime);
        crashlog_print(": incrementing date ");
        crashlog_print_num(currentMissions[slot].datePostIncrement);
        crashlog_print(" days for mission ");
        crashlog_print_num(currentMissions[slot].misnIndex + kFirstResourceID);
        crashlog_print(" auto-abort post increment\n");
        for (i = 0; i < currentMissions[slot].datePostIncrement; i++)
            IncrementGameTime();
    }
    if (currentMissions[slot].flags & kMissionTakesFuel) {
        shipData[0].fuel -= kHyperFuelUnitF;
        statusRedraw[kRedrawFuel] = 1;
    }
    if (currentMissions[slot].flags2 & kMissionPaysOnAbort)
        ApplyMissionPay(currentMissions[slot].pay);
    AbortMission(slot, 0);
}

/* it exists now */
// FUNCTION: EVNOVA 0x00447f00
Boolean SystemVisible(short sys)
{
    return systemData[sys].loaded;
}

/* true if expr is empty */
// FUNCTION: EVNOVA 0x00447f20
Boolean EvalMissionBitTestString(char *expr)
{
    ExpInt i;
    ExpInt out;
    ExpInt len;
    char prev;
    ExpInt err;
    ExpInt result;

    if (strlen(expr) == 0)
        return 1;
    if (expr[0] != 'b' && expr[0] != 'B' && expr[0] != '(' && expr[0] != '!'
            && expr[0] != 'P' && expr[0] != 'p' && expr[0] != 'G' && expr[0] != 'g'
            && expr[0] != 'O' && expr[0] != 'o' && expr[0] != 'E' && expr[0] != 'e')
        return 0;
    len = strlen(expr);
    prev = ' ';
    out = 0;
    for (i = 0; i < len; i++) {
        if (expr[i] == '(' && prev == '(') {
            parseBuffer[out] = ' ';
            out++;
        }
        parseBuffer[out] = expr[i];
        prev = expr[i];
        out++;
    }
    parseBuffer[out] = 0;
    err = 0;
    result = EvalTestExp(&err);
    return (result == 1) ? true : false;
}
