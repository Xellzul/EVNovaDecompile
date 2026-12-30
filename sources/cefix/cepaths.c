// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0
/* data, plug-in, movie and music paths relative to the current directory, and unencrypted pilot files */
#ifdef CEFIX

#include <stddef.h>
#include "macport.h"
#include "gameconst.h"
#include "burger.h"
#include "gameutil.h"
#include "player.h"
#include "cefix.h"

#define kExeFolder          "9:"        /* BurgerLib prefix 9: the exe's folder */
#define kNovaPrefix         "Nova "     /* "Nova Plug-Ins" is "Plug-Ins" on the Mac */
#define kNovaFilesFolder    "Nova Files"

static unsigned char ceNovaFilesFallback;   /* Nova Files was found beside the exe */
static unsigned char cePlugInsFallback;     /* the plug-ins folder is "Plug-Ins" */

/* F02: pilot files are plain; those of 1.0.10 are encrypted. The first word of a plain record is a
   stellar's index, below kMaxStellars; a greater one shows an encrypted record. */
int32_t CE_DecryptIfNecessary(void *buf, uint32_t len, uint32_t key)
{
    if (*(unsigned short *)buf >= kMaxStellars)
        return DoEncryption(buf, len, key);
    return 0;
}

/* F07: the current folder has no Nova Files: opens the one beside the exe */
short CE_OpenNovaFilesFallback(const char *path, const char *ext, evn_FILE *log)
{
    ceNovaFilesFallback = 1;
    return OpenEVPlugins(kExeFolder kNovaFilesFolder, ext, log);
}

/* F07: opens Nova Plug-Ins in the current folder or, failing that, Plug-Ins, the Mac's name. The
   game creates an empty folder after both have failed. */
short CE_OpenPlugInsFallback(const char *path, const char *ext, evn_FILE *log)
{
    short err;

    err = OpenEVPlugins(path, ext, log);
    if (err != 0) {
        err = OpenEVPlugins(path + sizeof(kNovaPrefix) - 1, ext, log);
        cePlugInsFallback = err == 0;
    }
    return err;
}

/* F07: decides whether the start screen says that it opens the plug-ins */
short CE_CountPlugIns(const char *path, const char *ext, evn_FILE *log)
{
    short count;

    count = CountEVPlugins(path, ext, log);
    if (count == 0)
        count = CountEVPlugins(path + sizeof(kNovaPrefix) - 1, ext, log);
    return count;
}

/* F07: movies and music are asked for as "9:Nova Files:<name>"; they are where OpenDataFiles
   found Nova Files */
void CE_ExpandFilesPath(char *dst, const char *path)
{
    if (!ceNovaFilesFallback)
        path += sizeof(kExeFolder) - 1;
    ExpandAPathToBufferNative(dst, path);
}

/* F07: ... and as "9:Nova Plug-ins:<name>", where OpenDataFiles found the plug-ins */
void CE_ExpandPlugInsPath(char *dst, const char *path)
{
    if (cePlugInsFallback)
        path += sizeof(kExeFolder kNovaPrefix) - 1;
    else
        path += sizeof(kExeFolder) - 1;
    ExpandAPathToBufferNative(dst, path);
}

#endif
