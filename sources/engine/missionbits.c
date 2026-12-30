// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* the set strings of missions, ships and outfits, run by parser.c */
#include <stdio.h>

#include "burger.h"
#include "missions.h"
#include "player.h"
#include "game.h"

EXTERN_C_BEGIN

// FUNCTION: EVNOVA 0x00448020
// MAC: _EvalMissionBitSetString i386 0x00099dc5 ppc 0x000a5b94
void EvalMissionBitSetString(char *expr)
{
    if (strlen(expr) == 0)
        return;
    strcpy(parseBuffer, expr);
    EvalSetExp();
    ResetPlayerPrecalcedValues();
}

// FUNCTION: EVNOVA 0x00448050
// MAC: _EvalCurrentMissionBitSetString i386 0x00099a43 ppc 0x000a5748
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
// MAC: _DumpMissionBitLog i386 0x00099df1 ppc 0x000a5bf4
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

EXTERN_C_END
