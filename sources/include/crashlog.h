/* debug logging: written only if the log file already exists beside the game */
#ifndef CRASHLOG_H
#define CRASHLOG_H

#include "macport.h"

#ifdef __cplusplus
extern "C" {
#endif

extern void crashlog_open(char *name);
extern void crashlog_close(void);
extern void crashlog_print(const char *str);
extern void crashlog_print_pstr(StringPtr pstr);
extern void crashlog_print_mdy(GameDate *dtr);
extern void crashlog_print_num(int num);
#if NOVA_VER <= 10004
extern void crashlog_print_ostype(OSType type);
#endif
/* num: beside a name, whether that is a Pascal string; else the number to print */
#if !TARGET_OS_MAC && NOVA_VER <= 10006
extern void crashlog_mission_bit_set(char *action, char *name, int num, int id, char *setString);
#else
extern void crashlog_mission_bit_set(char *action, char *name, short num, short id, char *setString);
#endif
extern void crashlog(char *str);
#if TARGET_OS_MAC && NOVA_VER <= 10010
extern evn_FILE *crashlog_get_file(void);
#endif
extern Bool crashlog_isactive(void);

#define LogNumber(text, number) \
    (crashlog_print(text), \
     crashlog_print_num(number), \
     crashlog_print("\n"))
/* a resource by its kind, or by its own name; index counts from 0 */
#define LogWarning(kind, index, text) \
    (crashlog_print("warning: " kind " "), \
     crashlog_print_num((index) + kFirstResourceID), \
     crashlog_print(" " text))
#define LogResource(text, name, index) \
    (crashlog_print(text), \
     crashlog_print_pstr(name), \
     crashlog_print(" ("), \
     crashlog_print_num((index) + kFirstResourceID))
#define LogNamedWarning(name, index, text) \
    (LogResource("warning: ", name, index), \
     crashlog_print(") " text))
#define LogBadReference(kind, index, resource, id) \
    (LogWarning(kind, index, "makes reference to nonexistent " resource " resource "), \
     crashlog_print_num(id), \
     crashlog_print("\n"))

#ifdef __cplusplus
}
#endif

#endif
