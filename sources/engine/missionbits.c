/* the set strings of missions, ships and outfits, run by parser.c */
#include <stdio.h>

#include "burger.h"
#include "missions.h"
#include "player.h"
#include "game.h"

// FUNCTION: EVNOVA 0x00448020
void EvalMissionBitSetString(char *expr)
{
    if (strlen(expr) == 0)
        return;
    strcpy(parseBuffer, expr);
    EvalSetExp();
    ResetPlayerPrecalcedValues();
}

// FUNCTION: EVNOVA 0x00448050
void EvalCurrentMissionBitSetString(char *expr, short mission)
{
    if (strlen(expr) == 0)
        return;
    strcpy(parseBuffer, expr);
    currentMissionIndexForSetParser = mission;
    EvalSetExp();
    currentMissionIndexForSetParser = -1;
    ResetPlayerPrecalcedValues();
}

/* unused */
void DumpMissionBitLog(void)
{
    FILE *log;
    short i;

    log = fopen("ncb_log.txt", "w");
    fprintf(log, "EV Nova control bit state:\n\n");
    for (i = 0; i < kMaxMissionBits; i++) {
        fprintf(log, "%i   ", i);
        if (i < 10000)
            fprintf(log, " ");
        if (i < 1000)
            fprintf(log, " ");
        if (i < 100)
            fprintf(log, " ");
        if (i < 10)
            fprintf(log, " ");
        if (missionBit[i])
            fprintf(log, "1\n");
        else
            fprintf(log, "0\n");
    }
    fclose(log);
}
