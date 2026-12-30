// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* open and count the plug-in files of a folder */
#include <stdio.h>

#include "macport.h"
#include "gameutil.h"
#include "burgerplat.h"
#include "crashlog.h"

EXTERN_C_BEGIN

// FUNCTION: EVNOVA 0x0046f500
#if NOVA_VER <= 10006
short OpenEVPlugins(const char *path, const char *ext)
#else
short OpenEVPlugins(const char *path, const char *ext, FILE *log)
#endif
{
    DirectorySearch_t dir;
    char buf[2048];

    if (OpenADirectory(&dir, path) != 0)
        return -1;
#if NOVA_VER > 10006
    if (ext != NULL && *ext == '.')
        ext++;
#endif
    while (GetADirectoryEntryExtension(&dir, ext) == 0) {
        if (dir.Dir == 0) {
            crashlog_print("  ");
            crashlog_print(dir.Name);
#if NOVA_VER > 10006
            if (log != NULL) {
                fprintf(log, "  %s", dir.Name);
                fflush(log);
            }
#endif
            strcpy(buf, path);
            if (buf[strlen(buf) - 1] != ':')
                strcat(buf, ":");
            strcat(buf, dir.Name);
            if (EVOpenResourceFile(buf) == -1) {
                crashlog_print(" - failed or has no resource fork");
#if NOVA_VER > 10006
                if (log != NULL)
                    fprintf(log, " - failed or has no resource fork");
#endif
            }
            crashlog_print("\n");
#if NOVA_VER > 10006
            if (log != NULL) {
                fprintf(log, "\n");
                fflush(log);
            }
#endif
        }
    }
    CloseADirectory(&dir);
    return 0;
}

// FUNCTION: EVNOVA 0x0046f690
#if NOVA_VER <= 10006
short CountEVPlugins(const char *path, const char *ext)
#else
short CountEVPlugins(const char *path, const char *ext, FILE *log)
#endif
{
    DirectorySearch_t dir;
    Word count;

    if (OpenADirectory(&dir, path) != 0)
        return 0;
    count = 0;
#if NOVA_VER > 10006
    if (ext != NULL && *ext == '.')
        ext++;
#endif
    while (GetADirectoryEntryExtension(&dir, ext) == 0) {
        if (dir.Dir == 0) {
#if NOVA_VER > 10006
            if (log != NULL) {
                fprintf(log, "  %s\n", dir.Name);
                fflush(log);
            }
#endif
            count++;
        }
    }
    CloseADirectory(&dir);
    return count;
}

EXTERN_C_END
