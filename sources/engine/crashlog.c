/* debuglog.txt: what the game does, for finding a fault; written only if the file is there already */
static FILE *logfile; /* 0x007cdab0 */

// i386 0x000a4778 ppc 0x000b02bc
void crashlog_open(char *name)
{
    DateTimeRec dtr;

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

// i386 0x000a48a9 ppc 0x000b03c8
void crashlog_close(void)
{
    if (logfile) {
        fclose(logfile);
        logfile = NULL;
    }
}

// i386 0x000a48cc ppc 0x000b040c
void crashlog_print(const char *str)
{
    if (logfile) {
        fprintf(logfile, "%s", str);
        fflush(logfile);
    }
}

void PtoCstring(unsigned char *s);

// i386 0x000a4a44 ppc 0x000b0660
void crashlog_print_pstr(StringPtr pstr)
{
    char buf[256];

    strncpy(buf, (char *)pstr, 255);
    PtoCstring((unsigned char *)buf);
    if (logfile) {
        fprintf(logfile, "%s", buf);
        fflush(logfile);
    }
}

// i386 0x000a4923 ppc 0x000b049c
void crashlog_print_mdy(DateTimeRec *dtr)
{
    if (logfile) {
        fprintf(logfile, "%02i/%02i/%i", dtr->month, dtr->day, dtr->year);
        fflush(logfile);
    }
}

// i386 0x000a496d ppc 0x000b050c
void crashlog_print_num(int num)
{
    if (logfile) {
        fprintf(logfile, "%i", num);
        fflush(logfile);
    }
}

// i386 0x000a49a3 ppc 0x000b056c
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

// i386 0x000a4ab9 ppc 0x000b06f0
void crashlog_mission_bit_set(char *action, char *name, short num, short id, char *setString)
{
    char buf[255];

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
                        PtoCstring((unsigned char *)buf);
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
}

// i386 0x000a49e2 ppc 0x000b05cc
void crashlog(char *str)
{
    if (logfile) {
        fprintf(logfile, "%s\n", str);
        fflush(logfile);
    }
}

// i386 0x000a4a18 ppc 0x000b062c
Boolean crashlog_isactive(void)
{
    return logfile ? 1 : 0;
}

/* for OpenEVPlugins on the Mac */
// i386 0x000a4a29 ppc 0x000b0640
FILE *crashlog_get_file(void)
{
    return logfile ? logfile : stderr;
}

// i386 0x000a48fa ppc 0x000b0464
void PtoCstring(unsigned char *s)
{
    short len = s[0];
    short i;

    for (i = 0; i < len; i++)
        s[i] = s[i + 1];
    s[len] = 0;
}
