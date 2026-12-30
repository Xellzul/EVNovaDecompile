// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* debuglog.txt: what the game does, for finding a fault; written only if the file is there already */
#include <stdio.h>

#include "burger.h"
#include "macport.h"
#include "crashlog.h"

EXTERN_C_BEGIN

#if TARGET_OS_MAC && NOVA_VER <= 10010
FILE *logfile;
#else
static FILE *logfile; /* 0x007cdab0 */
#endif

// FUNCTION: EVNOVA 0x00470000
// MAC: _crashlog_open i386 0x000a4778 ppc 0x000b02bc
void crashlog_open(char *name)
{
    GameDate dtr;

#if !TARGET_OS_MAC && NOVA_VER <= 10006
    logfile = OpenAFile(name, "r");
    if (logfile) {
        fclose(logfile);
        logfile = OpenAFile(name, "w");
        if (logfile) {
#else
    logfile = fopen(name, "r");
    if (logfile == NULL)
        return;
    fclose(logfile);
    logfile = fopen(name, "w");
    if (logfile) {
#endif
        fprintf(logfile, "EV Nova debug log\n\n");
        GetCurrentDate(&dtr);
        fprintf(logfile, "Output on %i/%i/%i at ", dtr.month, dtr.day, dtr.year);
        if (dtr.hour < 12)
            fprintf(logfile, "%i:%02i AM", dtr.hour, dtr.minute);
        else if (dtr.hour == 12)
            fprintf(logfile, "%i:%02i PM", dtr.hour, dtr.minute);
        else
            fprintf(logfile, "%i:%02i PM", dtr.hour - 12, dtr.minute);
        fprintf(logfile, "\n\n");
    }
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    }
#endif
}

// FUNCTION: EVNOVA 0x00470100
// MAC: _crashlog_close i386 0x000a48a9 ppc 0x000b03c8
void crashlog_close(void)
{
    if (logfile) {
        fclose(logfile);
        logfile = NULL;
    }
}

// FUNCTION: EVNOVA 0x00470120
// MAC: _crashlog_print i386 0x000a48cc ppc 0x000b040c
void crashlog_print(const char *str)
{
    if (logfile) {
        fprintf(logfile, "%s", str);
        fflush(logfile);
    }
}

#if TARGET_OS_MAC
/* the win port calls the Toolbox PtoCstr */
void PtoCstring(unsigned char *s);
#undef PtoCstr
#define PtoCstr PtoCstring
#endif

// FUNCTION: EVNOVA 0x00470150
// MAC: _crashlog_print_pstr i386 0x000a4a44 ppc 0x000b0660
void crashlog_print_pstr(StringPtr pstr)
{
    char buf[256];

#if NOVA_VER > 10010
    strncpy(buf, (char *)pstr, 255);
    PtoCstr((unsigned char *)buf);
    if (logfile) {
#elif !TARGET_OS_MAC && NOVA_VER <= 10006
    if (logfile) {
        PStr2CStr(buf, pstr);
#else
    if (logfile) {
        strncpy(buf, (char *)pstr, 255);
        PtoCstr((unsigned char *)buf);
#endif
        fprintf(logfile, "%s", buf);
        fflush(logfile);
    }
}

// FUNCTION: EVNOVA 0x004701b0
// MAC: _crashlog_print_mdy i386 0x000a4923 ppc 0x000b049c
void crashlog_print_mdy(GameDate *dtr)
{
    if (logfile) {
        fprintf(logfile, "%02i/%02i/%i", dtr->month, dtr->day, dtr->year);
        fflush(logfile);
    }
}

// FUNCTION: EVNOVA 0x004701f0
// MAC: _crashlog_print_num i386 0x000a496d ppc 0x000b050c
void crashlog_print_num(int num)
{
    if (logfile) {
#if !TARGET_OS_MAC && NOVA_VER <= 10006
        fprintf(logfile, "%d", num);
#else
        fprintf(logfile, "%i", num);
#endif
        fflush(logfile);
    }
}

#if TARGET_OS_MAC || NOVA_VER > 10006
// MAC: _crashlog_print_ostype i386 0x000a49a3 ppc 0x000b056c
void crashlog_print_ostype(OSType type)
{
#if NOVA_VER <= 10004
    int i;

    if (logfile) {
        for (i = 0; i < 4; i++) {
            fprintf(logfile, "%c", ((char *)&type)[i]);
            fflush(logfile);
        }
    }
#else
    short i;

    for (i = 0; i < 4; i++) {
        if (logfile) {
            fprintf(logfile, "%c", ((char *)&type)[i]);
            fflush(logfile);
        }
    }
#endif
}
#endif

// FUNCTION: EVNOVA 0x00470220
// MAC: _crashlog_mission_bit_set i386 0x000a4ab9 ppc 0x000b06f0
#if !TARGET_OS_MAC && NOVA_VER <= 10006
void crashlog_mission_bit_set(char *action, char *name, int num, int id, char *setString)
#else
void crashlog_mission_bit_set(char *action, char *name, short num, short id, char *setString)
#endif
{
    char buf[255];

#if NOVA_VER > 10010
    if (setString) {
        if (strlen(setString) && logfile)
            fprintf(logfile, "evaluating ncb set string '%s'", setString);
        if (action && strlen(action)) {
            if (*setString) {
                if (logfile)
                    fprintf(logfile, " (%s", action);
            } else if (logfile)
                fprintf(logfile, "%s", action);
            if (name) {
                if (strlen(name)) {
                    strcpy(buf, name);
                    if (num)
                        PtoCstr((unsigned char *)buf);
                    if (logfile)
                        fprintf(logfile, " %s", buf);
                    if (id > 0 && logfile)
                        fprintf(logfile, " (%i)", id);
                }
            } else if (num && logfile)
                fprintf(logfile, " %i", num);
            if (*setString && logfile)
                fprintf(logfile, ")");
        }
        if (logfile) {
            fprintf(logfile, "\n");
            fflush(logfile);
        }
    }
#else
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
#if !TARGET_OS_MAC && NOVA_VER <= 10006
                        if (num)
                            PStr2CStr(buf, (unsigned char *)name);
                        else
                            strcpy(buf, name);
#else
                        strcpy(buf, name);
                        if (num)
                            PtoCstr((unsigned char *)buf);
#endif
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
#endif
}

// FUNCTION: EVNOVA 0x00470390
// MAC: _crashlog i386 0x000a49e2 ppc 0x000b05cc
void crashlog(char *str)
{
    if (logfile) {
        fprintf(logfile, "%s\n", str);
        fflush(logfile);
    }
}

// FUNCTION: EVNOVA 0x004703c0
// MAC: _crashlog_isactive i386 0x000a4a18 ppc 0x000b062c
Bool crashlog_isactive(void)
{
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    if (logfile)
        return 1;
    return 0;
#else
    return logfile ? 1 : 0;
#endif
}

/* for OpenEVPlugins on the Mac */
// MAC: _crashlog_get_file i386 0x000a4a29 ppc 0x000b0640
FILE *crashlog_get_file(void)
{
#if NOVA_VER <= 10010
    return logfile;
#else
    return logfile ? logfile : stderr;
#endif
}

#if TARGET_OS_MAC
// MAC: _PtoCstring i386 0x000a48fa ppc 0x000b0464
void PtoCstring(unsigned char *s)
{
    short len = s[0];
    short i;

    for (i = 0; i < len; i++)
        s[i] = s[i + 1];
    s[len] = 0;
}
#endif

EXTERN_C_END
