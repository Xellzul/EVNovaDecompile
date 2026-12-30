/* debuglog.txt: what the game does, for finding a fault; written only if the file is there already */
#include <stdio.h>

#include "burger.h"
#include "macport.h"
#include "crashlog.h"

/* 0x007cdab0 */
static FILE *logfile;

// FUNCTION: EVNOVA 0x00470000
void crashlog_open(char *name)
{
    GameDate dtr;

    logfile = fopen(name, "r");
    if (logfile == NULL)
        return;
    fclose(logfile);
    logfile = fopen(name, "w");
    if (logfile) {
        fprintf(logfile, "EV Nova debug log\n\n");
        GetTime(&dtr);
        fprintf(logfile, "Output on %i/%i/%i at ", dtr.month, dtr.day, dtr.year);
        if (dtr.hour < 12)
            fprintf(logfile, "%i:%02i AM", dtr.hour, dtr.minute);
        else if (dtr.hour == 12)
            fprintf(logfile, "%i:%02i PM", dtr.hour, dtr.minute);
        else
            fprintf(logfile, "%i:%02i PM", dtr.hour - 12, dtr.minute);
        fprintf(logfile, "\n\n");
    }
}

// FUNCTION: EVNOVA 0x00470100
void crashlog_close(void)
{
    if (logfile) {
        fclose(logfile);
        logfile = NULL;
    }
}

// FUNCTION: EVNOVA 0x00470120
void crashlog_print(const char *str)
{
    if (logfile) {
        fprintf(logfile, "%s", str);
        fflush(logfile);
    }
}

// FUNCTION: EVNOVA 0x00470150
void crashlog_print_pstr(StringPtr pstr)
{
    char buf[256];

    if (logfile) {
        strncpy(buf, (char *)pstr, 255);
        PtoCstr((unsigned char *)buf);
        fprintf(logfile, "%s", buf);
        fflush(logfile);
    }
}

// FUNCTION: EVNOVA 0x004701b0
void crashlog_print_mdy(GameDate *dtr)
{
    if (logfile) {
        fprintf(logfile, "%02i/%02i/%i", dtr->month, dtr->day, dtr->year);
        fflush(logfile);
    }
}

// FUNCTION: EVNOVA 0x004701f0
void crashlog_print_num(int num)
{
    if (logfile) {
        fprintf(logfile, "%i", num);
        fflush(logfile);
    }
}

void crashlog_print_ostype(OSType type)
{
    short i;

    for (i = 0; i < 4; i++) {
        if (logfile) {
            fprintf(logfile, "%c", ((char *)&type)[i]);
            fflush(logfile);
        }
    }
}

// FUNCTION: EVNOVA 0x00470220
void crashlog_mission_bit_set(char *action, char *name, short num, short id, char *setString)
{
    char buf[255];

    if (logfile && setString) {
        if (strlen(setString))
            fprintf(logfile, "evaluating ncb set string '%s'", setString);
        if (action) {
            if (strlen(action)) {
                if (*setString)
                    fprintf(logfile, " (%s", action);
                else
                    fprintf(logfile, "%s", action);
                if (name != NULL) {
                    if (strlen(name)) {
                        strcpy(buf, name);
                        if (num)
                            PtoCstr((unsigned char *)buf);
                        fprintf(logfile, " %s", buf);
                        if (id > 0)
                            fprintf(logfile, " (%i)", id);
                    }
                } else {
                    if (num)
                        fprintf(logfile, " %i", num);
                }
                if (*setString)
                    fprintf(logfile, ")");
            }
        }
        fprintf(logfile, "\n");
        fflush(logfile);
    }
}

// FUNCTION: EVNOVA 0x00470390
void crashlog(char *str)
{
    if (logfile) {
        fprintf(logfile, "%s\n", str);
        fflush(logfile);
    }
}

// FUNCTION: EVNOVA 0x004703c0
unsigned char crashlog_isactive(void)
{
    return logfile ? 1 : 0;
}

/* for OpenEVPlugins on the Mac */
FILE *crashlog_get_file(void)
{
    return logfile;
}
