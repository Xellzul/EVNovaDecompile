/* the scenario's little languages: test and set expressions on the mission bits, and the {..} in descriptions */
#include <stddef.h>

#include "burger.h"
#include "gametypes.h"
#include "shipobj.h"
#include "resources.h"
#include "gameutil.h"
#include "ships.h"
#include "space.h"
#include "game.h"
#include "macport.h"
#include "missions.h"
#include "player.h"
#include "render.h"
#include "stellar.h"

#define kParseBufSize 8192

// FUNCTION: EVNOVA 0x00448ba0
void Trim(short *pos)
{
    while (parseBuffer[*pos] == ' ') {
        *pos += 1;
        if (*pos >= strlen(parseBuffer))
            break;
    }
}

/* the digits at parseBuffer[pos] go into num, counted with i; pos goes behind them */
#define ReadNumber(num, pos, i) \
    { \
        i = pos; \
        while (i < strlen(parseBuffer)) { \
            if (parseBuffer[i] < '0' || parseBuffer[i] > '9') \
                break; \
            num = num * 10 + parseBuffer[i] - '0'; \
            pos += 1; \
            i++; \
        } \
    }

// FUNCTION: EVNOVA 0x00448be0
char GetToken(short *pos)
{
    short i;

    if (parseBuffer[*pos] == '(') {
        *pos += 1;
        return '(';
    } else if (parseBuffer[*pos] == ')') {
        *pos += 1;
        return ')';
    } else if (parseBuffer[*pos] == '[') {
        *pos += 1;
        return '[';
    } else if (parseBuffer[*pos] == ']') {
        *pos += 1;
        return ']';
    } else if (parseBuffer[*pos] == '!') {
        *pos += 1;
        return '!';
    } else if (parseBuffer[*pos] == '&') {
        while (parseBuffer[*pos] == '&')
            *pos += 1;
        return '&';
    } else if (parseBuffer[*pos] == '|') {
        while (parseBuffer[*pos] == '|')
            *pos += 1;
        return '|';
    } else if (parseBuffer[*pos] == 'p' || parseBuffer[*pos] == 'P') {
        short num;

        num = 0;
        *pos += 1;
        ReadNumber(num, *pos, i);
        if (IS_REGISTERED() || totalDaysPlayed < num)
            return '1';
        return '0';
    } else if (parseBuffer[*pos] == 'g' || parseBuffer[*pos] == 'G') {
        *pos += 1;
        if (playerGender == 1)
            return '1';
        return '0';
    } else if (parseBuffer[*pos] == '<' || parseBuffer[*pos] == '>' || parseBuffer[*pos] == '=') {
        *pos += 1;
        return parseBuffer[*pos - 1];
    } else if (parseBuffer[*pos] == 'b' || parseBuffer[*pos] == 'B') {
        short num;
        char r;

        num = 0;
        *pos += 1;
        ReadNumber(num, *pos, i);
        r = '0';
        if (num < kMaxMissionBits && missionBit[num] != 0)
            r = '1';
        return r;
    } else if (parseBuffer[*pos] == 'o' || parseBuffer[*pos] == 'O') {
        char r;
        short num;

        num = 0;
        *pos += 1;
        ReadNumber(num, *pos, i);
        r = '0';
        if (num >= kFirstResourceID && num < kFirstResourceID + kMaxOutfits) {
            if (shipSystems[num - kFirstResourceID] > 0
                    || PlayerHasFightersOfOutfitType(num - kFirstResourceID) > 0)
                r = '1';
        }
        return r;
    } else if (parseBuffer[*pos] == 'e' || parseBuffer[*pos] == 'E') {
        short num;
        char r;

        num = 0;
        *pos += 1;
        ReadNumber(num, *pos, i);
        r = '0';
        if (num >= kFirstResourceID && num < kFirstResourceID + kMaxSystems
                && systemData[num - kFirstResourceID].exploreLevel > kSystemUnexplored)
            r = '1';
        return r;
    } else if (parseBuffer[*pos] >= '0' && parseBuffer[*pos] <= '9') {
        short num;

        num = 0;
        ReadNumber(num, *pos, i);
        lastInteger = num;
        return '#';
    }
    *pos += 1;
    return '?';
}

// FUNCTION: EVNOVA 0x00449020
ExpInt EvalTestExp(ExpInt *pos)
{
    ExpInt end;
    ExpInt j;
    ExpInt opens;
    ExpInt closes;
    ExpInt count;
    ExpInt lastVal;
    ExpInt result;
    Boolean negate;
    char op;
    ExpInt sub;
    ExpInt i;
    char tok;
    ExpInt start;

    start = *pos;
    i = *pos;
    if (parseBuffer[*pos] != '(' && parseBuffer[*pos] != '[')
        opens = 1;
    else
        opens = 0;
    closes = 0;
    end = -1;
    j = *pos;
    while (j < strlen(parseBuffer)) {
        if (parseBuffer[j] == '(' || parseBuffer[j] == '[')
            opens++;
        else if (parseBuffer[j] == ')' || parseBuffer[j] == ']')
            closes++;
        if (closes == opens) {
            end = j - 1;
            break;
        }
        j++;
    }
    if (end == -1)
        end = j;

    result = 1;
    lastVal = 0;
    negate = 0;
    count = 0;
    op = '?';
    i = *pos;
    while (i < strlen(parseBuffer)) {
        if (parseBuffer[i] == ' ') {
            Trim(&i);
        } else {
            tok = GetToken(&i);
            if (tok == '(' || tok == '[') {
                sub = EvalTestExp(&i);
                if (negate) {
                    negate = 0;
                    if (sub == 0)
                        sub = 1;
                    else
                        sub = 0;
                }
                if (op == '&') {
                    if (sub == 0)
                        lastVal = 0;
                    result = lastVal;
                } else if (op == '|') {
                    if (sub == 1)
                        lastVal = 1;
                    result = lastVal;
                } else {
                    lastVal = sub;
                }
            } else if (tok == ']') {
                op = '+';
                result = count;
                break;
            } else if (tok == ')') {
                break;
            } else if ((tok == '1' && !negate)
                    || (tok == '0' && negate)) {
                count++;
                if (op == '|')
                    result = 1;
                if (negate)
                    negate = 0;
                lastVal = 1;
            } else if ((tok == '0' && !negate)
                    || (tok == '1' && negate)) {
                if (op == '&')
                    result = 0;
                if (negate)
                    negate = 0;
                lastVal = 0;
            } else if (tok == '|') {
                op = '|';
                result = lastVal;
            } else if (tok == '&') {
                op = '&';
                result = lastVal;
            } else if (tok == '<' || tok == '>' || tok == '=') {
                op = tok;
                result = 0;
            } else if (tok == '#') {
                if (op == '<') {
                    if (lastVal < lastInteger)
                        result = 1;
                    else
                        result = 0;
                } else if (op == '>') {
                    if (lastVal > lastInteger)
                        result = 1;
                    else
                        result = 0;
                } else if (op == '=') {
                    if (lastVal == lastInteger)
                        result = 1;
                    else
                        result = 0;
                }
            } else if (tok == '!') {
                negate = 1;
            }
        }
    }
    if (op == '?')
        result = lastVal;
    *pos = end + 2;
    return result;
}

// FUNCTION: EVNOVA 0x00449370
void EvalSetExp(void)
{
    ExpInt max;
    unsigned char str[256];
    char op;
    void *saved;
    ExpInt i;
    ExpInt k;
    ExpInt n;
    ExpInt seen;
    ExpInt pick;
    Boolean armed;
    unsigned char out[256];
    ExpInt num;
    Boolean wasSet;
    ExpInt m;

    op = '?';
    pick = -1;
    seen = 0;
    num = 0;
    saved = NULL;
    i = 0;
    while (i <= strlen(parseBuffer)) {
        armed = 0;
        switch (toupper(parseBuffer[i])) {
        case 'B':
            num = 0;
            if (op == '?')
                op = ' ';
            break;
        case '!':
        case 'A':
        case 'C':
        case 'D':
        case 'E':
        case 'F':
        case 'G':
        case 'H':
        case 'K':
        case 'L':
        case 'M':
        case 'N':
        case 'P':
        case 'Q':
        case 'S':
        case 'T':
        case 'U':
        case 'X':
        case 'Y':
        case '^':
            num = 0;
            op = toupper(parseBuffer[i]);
            break;
        case 'R':
            seen = 0;
            op = '?';
            pick = Rand(2);
            break;
        default:
            if (parseBuffer[i] >= '0' && parseBuffer[i] <= '9') {
                num = num * 10 + parseBuffer[i] - '0';
            } else if (pick != -1 && seen == pick) {
                if (seen == 0)
                    i++;
                else
                    seen++;
                pick = -1;
                op = '?';
            } else {
                armed = 1;
            }
            break;
        }
        if (armed) {
            switch (op) {
            case ' ':
                if (num < kMaxMissionBits)
                    missionBit[num] = 1;
                break;
            case '!':
                if (num < kMaxMissionBits)
                    missionBit[num] = 0;
                break;
            case '^':
                if (num < kMaxMissionBits) {
                    if (missionBit[num] != 0)
                        missionBit[num] = 0;
                    else
                        missionBit[num] = 1;
                }
                break;
            case 'A':
                if (num >= kFirstResourceID && num < kFirstResourceID + kMaxMissions) {
                    for (k = 0; k < kMaxActiveMissions; k++) {
                        if (currentMissionObjectives[k].active != 0
                                && currentMissions[k].misnIndex == num - kFirstResourceID) {
                            saved = SaveBuffer();
                            AbortMission(k, 1);
                            RestoreBuffer(saved);
                        }
                    }
                }
                break;
            case 'F':
                if (num >= kFirstResourceID && num < kFirstResourceID + kMaxMissions) {
                    for (k = 0; k < kMaxActiveMissions; k++) {
                        if (currentMissionObjectives[k].active != 0
                                && currentMissions[k].misnIndex == num - kFirstResourceID)
                            currentMissionObjectives[k].missionFailed = 1;
                    }
                }
                break;
            case 'S':
                if (num >= kFirstResourceID && num < kFirstResourceID + kMaxMissions) {
                    wasSet = offeringFromShip;
                    if (playerIsLanded != 0)
                        offeringFromShip = 0;
                    else
                        offeringFromShip = 1;
                    saved = SaveBuffer();
                    RandomizeOneMission(num - kFirstResourceID);
                    DoMissionAccept(num - kFirstResourceID);
                    offeringFromShip = wasSet;
                    RestoreBuffer(saved);
                }
                break;
            case 'G':
                if (num >= kFirstResourceID && num < kFirstResourceID + kMaxOutfits) {
                    saved = SaveBuffer();
                    ShipStatsToSystemInfo();
                    GrantOutfitItem(num - kFirstResourceID);
                    SystemInfoToShipStats();
                    RestoreBuffer(saved);
                }
                break;
            case 'D':
                if (num >= kFirstResourceID && num < kFirstResourceID + kMaxOutfits) {
                    saved = SaveBuffer();
                    ShipStatsToSystemInfo();
                    if (shipSystems[num - kFirstResourceID] > 0)
                        shipSystems[num - kFirstResourceID]--;
                    SystemInfoToShipStats();
                    RestoreBuffer(saved);
                }
                break;
            case 'C':
            case 'E':
            case 'H':
                if (num >= kFirstResourceID && num < kFirstResourceID + kMaxShipTypes) {
                    saved = SaveBuffer();
                    ShipStatsToSystemInfo();
                    if (op == 'H') {
                        for (k = 0; k < kMaxOutfits; k++) {
                            if ((outfitSystem[k].flags & (kOutfPersistent | kOutfMissionPersistent)) == 0)
                                shipSystems[k] = 0;
                        }
                    }
                    SystemInfoToShipStats();
                    shipData->type = num - kFirstResourceID;
                    if (op == 'E' || op == 'H') {
                        for (k = 0; k < kMaxWeapTypes; k++) {
                            shipData->weap[k].count +=
                                shipClass[shipData->type].weapCount[k];
                            if (weaponStats[k].ammoType >= 0 && weaponStats[k].ammoType < kMaxWeapTypes)
                                shipData->weap[weaponStats[k].ammoType].ammo +=
                                    shipClass[shipData->type].weapAmmo[k];
                            else
                                shipData->weap[k].ammo +=
                                    shipClass[shipData->type].weapAmmo[k];
                        }
                        for (k = 0; k < kDefaultOutfitSlots; k++) {
                            if (shipClass[shipData->type].defOutfCount[k] > 0)
                                shipSystems[shipClass[shipData->type].defOutfID[k]] +=
                                    shipClass[shipData->type].defOutfCount[k];
                        }
                        ShipStatsToSystemInfo();
                        for (k = 0; k < kMaxOutfits; k++) {
                            if (shipSystems[k] > 0) {
                                HasMaxOfItem(k, &max, 0);
                                if (max > 0 && shipSystems[k] > max)
                                    shipSystems[k] = max;
                            }
                        }
                    }
                    SystemInfoToShipStats();
                    while (IsDisabled(shipData)
                            && shipData->armor < ShipArmorCapacity(shipData))
                        shipData->armor += 1.0f;
                    LoadIntfResource();
                    RestoreBuffer(saved);
                }
                break;
            case 'M':
                n = num - kFirstResourceID;
                if (n >= 0 && n < kMaxSystems) {
                    shipData->curSystem = n;
                    shipData->targetStellar = -1;
                    for (k = 0; k < kNavSlots; k++) {
                        if (systemData[n].navDefault[k] != -1) {
                            if (playerIsLanded != 0) {
                                shipData->targetStellar = systemData[n].navDefault[k];
                            } else {
                                shipData->pos.x =
                                    stellarData[systemData[n].navDefault[k]].pos.h;
                                shipData->pos.y =
                                    stellarData[systemData[n].navDefault[k]].pos.v;
                                shipData->vel.x = 0;
                                shipData->vel.y = 0;
                                shipData->targetStellar = -1;
                            }
                            break;
                        }
                    }
                    for (k = 1; k < kMaxShips; k++) {
                        if (shipData[k].active != 0 && shipData[k].parentShip == 0)
                            shipData[k].curSystem = shipData->curSystem;
                    }
                    if (playerIsLanded != 0) {
                        for (k = 0; k < kMaxMissions; k++) {
                            dockedPortMissions[kComputerMissions][k] = -1;
                            dockedPortMissions[kOutsideMissions][k] = -1;
                        }
                    } else {
                        killShots = 1;
                        killBoxes = 1;
                        killExplods = 1;
                        killSmoke = 1;
                        killAsteroids = 1;
                        shipData->targetShip = -1;
                        HandleStellarSystemVisibility();
                        MissionHandlePlayerEnteredNewSystem();
                    }
                }
                break;
            case 'N':
                n = num - kFirstResourceID;
                if (n >= 0 && n < kMaxSystems) {
                    shipData->curSystem = n;
                    shipData->targetStellar = -1;
                    dontMovePlayerAfterLanding = 1;
                    for (k = 1; k < kMaxShips; k++) {
                        if (shipData[k].active != 0 && shipData[k].parentShip == 0)
                            shipData[k].curSystem = shipData->curSystem;
                    }
                }
                if (playerIsLanded != 0) {
                    for (k = 0; k < kMaxMissions; k++) {
                        dockedPortMissions[kComputerMissions][k] = -1;
                        dockedPortMissions[kOutsideMissions][k] = -1;
                    }
                } else {
                    killShots = 1;
                    killBoxes = 1;
                    killExplods = 1;
                    killSmoke = 1;
                    killAsteroids = 1;
                    shipData->targetShip = -1;
                    HandleStellarSystemVisibility();
                    MissionHandlePlayerEnteredNewSystem();
                }
                break;
            case 'K':
                n = num - kFirstResourceID;
                if (n >= 0 && n < kMaxRanks) {
                    saved = SaveBuffer();
                    ActivateRank(&rankData[n]);
                    RestoreBuffer(saved);
                }
                break;
            case 'L':
                n = num - kFirstResourceID;
                if (n >= 0 && n < kMaxRanks) {
                    saved = SaveBuffer();
                    DeactivateRank(&rankData[n]);
                    RestoreBuffer(saved);
                }
                break;
            case 'P':
                missionSoundID = num;
                break;
            case 'Y':
                n = num - kFirstResourceID;
                if (n >= 0 && n < kMaxStellars) {
                    if (stellarData[n].system == shipData->curSystem) {
                        if (!StellarIsDestroyed(&stellarData[n])
                                && stellarData[n].explodType != -1)
                            CreateExplosion(
                                XYShortToFloat(stellarData[n].pos),
                                stellarData[n].explodType, 0, 1);
                    }
                    if (stellarData[n].deadDays >= 0)
                        stellarData[n].deadDaysLeft = stellarData[n].deadDays;
                    else
                        stellarData[n].deadDaysLeft = 1;
                    stellarData[n].strengthLeft = -1;
                }
                break;
            case 'U':
                n = num - kFirstResourceID;
                if (n >= 0 && n < kMaxStellars) {
                    stellarData[n].deadDaysLeft = -1;
                    stellarData[n].strengthLeft = stellarData[n].strength;
                }
                break;
            case 'T':
                GetRandomIndString(str, num);
                if (str[0] != 0) {
                    out[0] = 0;
                    for (k = 1; k <= str[0]; k++) {
                        if (str[k] == '*') {
                            for (m = 1; m <= shipName[0]; m++) {
                                out[0]++;
                                out[out[0]] = shipName[m];
                            }
                        } else {
                            out[0]++;
                            out[out[0]] = str[k];
                        }
                    }
                    for (k = 0; k <= out[0]; k++)
                        shipName[k] = out[k];
                }
                break;
            case 'Q':
                GetRandomIndString((unsigned char *)absquatulateStr, num);
                if (currentMissionIndexForSetParser >= 0
                        && currentMissionIndexForSetParser < kMaxActiveMissions) {
                    saved = SaveBuffer();
                    PtoCstr((unsigned char *)absquatulateStr);
                    strcpy(briefingTextPtr, (char *)absquatulateStr);
                    MungeBriefing(0, currentMissionIndexForSetParser);
                    strcpy((char *)absquatulateStr, briefingTextPtr);
                    CtoPstr((char *)absquatulateStr);
                    RestoreBuffer(saved);
                }
                break;
            case 'X':
                n = num - kFirstResourceID;
                if (n >= 0 && n < kMaxSystems) {
                    if (systemData[n].exploreLevel < kSystemExplored)
                        systemData[n].exploreLevel = kSystemExplored;
                }
                break;
            default:
                break;
            }
            if (op != '?') {
                op = '?';
                seen++;
            }
        }
        i++;
    }
}

/* ParseTextDescription's states: a description holds {test "shown if true" "shown if false"} */
#define kText          0
#define kTestStart     1
#define kTestNumber    2
#define kBeforeShown   3
#define kShown         4
#define kBeforeHidden  5
#define kHidden        6
#define kAfterHidden   7
#define kSkipToEnd     8

#define kRankTagLen    5 /* <PRK> or <SRK> */

// FUNCTION: EVNOVA 0x0044a4d0
void ParseTextDescription(void)
{
    char out[kParseBufSize];
    char kind;
    int i;
    int outLen;
    int num;
    int state;
    Boolean negate;
    Boolean escape;
    int j;
    int k;
    int rankGovt;
    Boolean keep;

    state = kText;
    outLen = 0;
    num = 0;
    escape = 0;
    negate = 0;
    kind = '?';
    for (i = 0; i < strlen(parseBuffer); i++) {
        if (state == kTestStart) {
            if (parseBuffer[i] == 'g' || parseBuffer[i] == 'G') {
                if (negate) {
                    if (playerGender == 1)
                        state = kBeforeHidden;
                    else
                        state = kBeforeShown;
                } else {
                    if (playerGender == 1)
                        state = kBeforeShown;
                    else
                        state = kBeforeHidden;
                }
            } else if (parseBuffer[i] == 'p' || parseBuffer[i] == 'P') {
                kind = 'P';
                num = 0;
                state = kTestNumber;
            } else if (parseBuffer[i] == 'b' || parseBuffer[i] == 'B') {
                kind = 'B';
                num = 0;
                state = kTestNumber;
            } else if (parseBuffer[i] == '!') {
                negate = 1; /* BUG: never cleared: negates every later test of the text too */
            }
        } else if (state == kTestNumber) {
            if (parseBuffer[i] >= '0' && parseBuffer[i] <= '9') {
                num = num * 10 + parseBuffer[i] - '0';
            } else {
                if (kind == 'P') {
                    if (IS_REGISTERED())
                        keep = 1;
                    else if (totalDaysPlayed < num)
                        keep = 1;
                    else
                        keep = 0;
                } else if (num < kMaxMissionBits) {
                    keep = missionBit[num];
                } else {
                    keep = 0;
                }
                if (negate)
                    keep = !keep;
                if (keep) {
                    if (parseBuffer[i] == '"')
                        state = kShown;
                    else
                        state = kBeforeShown;
                } else {
                    if (parseBuffer[i] == '"')
                        state = kHidden;
                    else
                        state = kBeforeHidden;
                }
                kind = '?';
            }
        } else if (state == kBeforeShown) {
            if (parseBuffer[i] == '"')
                state = kShown;
        } else if (state == kShown) {
            if (parseBuffer[i] == '\\') {
                escape = 1;
            } else if (parseBuffer[i] == '"' && !escape) {
                state = kSkipToEnd;
            } else {
                out[outLen] = parseBuffer[i];
                outLen++;
                escape = 0;
            }
        } else if (state == kBeforeHidden) {
            if (parseBuffer[i] == '"')
                state = kHidden;
        } else if (state == kHidden) {
            if (parseBuffer[i] == '\\') {
                escape = 1;
            } else if (parseBuffer[i] == '"' && !escape) {
                state = kAfterHidden;
            } else {
                escape = 0;
            }
        } else if (state == kAfterHidden) {
            if (parseBuffer[i] == '}')
                state = kText;
            else if (parseBuffer[i] == '"')
                state = kShown;
        } else if (state == kSkipToEnd) {
            if (parseBuffer[i] == '}')
                state = kText;
        } else {
            if (parseBuffer[i] == '{') {
                state = kTestStart;
            } else {
                out[outLen] = parseBuffer[i];
                outLen++;
            }
        }
    }
    out[outLen] = 0;
    strcpy(parseBuffer, out);
    if (strlen(parseBuffer) > kRankTagLen) {
        for (i = 0; i < strlen(parseBuffer) - kRankTagLen; i++) {
            if (parseBuffer[i] == '<') {
                j = i + 1;
                if (parseBuffer[j] == 'P' || parseBuffer[j] == 'S') {
                    k = i + 2;
                    if (parseBuffer[k] == 'R') {
                        k = i + 3;
                        if (parseBuffer[k] == 'K') {
                            k = i + 4;
                            if (parseBuffer[k] != '>') {
                                rankGovt = 0;
                                for (outLen = i + 4; outLen < strlen(parseBuffer); outLen++) {
                                    if (parseBuffer[outLen] < '0' || parseBuffer[outLen] > '9')
                                        break;
                                    rankGovt = rankGovt * 10 + parseBuffer[outLen] - '0';
                                }
                                if (rankGovt >= kFirstResourceID && rankGovt < kFirstResourceID + kMaxGovts) {
                                    if (parseBuffer[j] == 'P')
                                        descRankGovt[0] = rankGovt - kFirstResourceID;
                                    else
                                        descRankGovt[1] = rankGovt - kFirstResourceID;
                                } else {
                                    if (parseBuffer[j] == 'P')
                                        descRankGovt[0] = -1;
                                    else
                                        descRankGovt[1] = -1;
                                }
                                i += 4;
                            }
                        }
                    }
                }
            }
        }
    }
}

// FUNCTION: EVNOVA 0x0044a980
void *SaveBuffer(void)
{
    void *saved;

    saved = AllocAPointer(kParseBufSize);
    if (saved == NULL)
        SWAssertFail("Parser.c", 1116);
    BlockMove(parseBuffer, saved, kParseBufSize);
    return saved;
}

// FUNCTION: EVNOVA 0x0044a9d0
void RestoreBuffer(void *saved)
{
    if (saved == NULL)
        SWAssertFail("Parser.c", 1126);
    BlockMove(saved, parseBuffer, kParseBufSize);
    DeallocAPointer(saved);
}

char parseBuffer[kParseBufSize];
ExpInt lastInteger; /* 0x007caa10 */
