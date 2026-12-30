/* the preferences file: GetIndString finds the engine's STR# lists there,
   a group for each resource ID and a key "S1", "S2" .. for each string */
#include <stddef.h>
#include <string.h>
#include "gameconst.h"
#include "gametypes.h"
#include "render.h"
#include "player.h"
#include "dialogs.h"
#include "game.h"
#include "gameutil.h"
#include "stellar.h"

PrefsFileRec gPrefs;

static void FlushPrefs(void);

static const char kPrefsFileName[] = "9:EVNova.ini"; /* 9: the game's folder */

// FUNCTION: EVNOVA 0x004bcfa0
void OpenPrefs(void)
{
    PrefsFileRec *p;

    p = &gPrefs;
    if (p->file == NULL) {
        p->file = PrefFileNewFromFile(kPrefsFileName);
        p->dirty = 0;
    }
}

// FUNCTION: EVNOVA 0x004bcfd0
void ClosePrefs(void)
{
    PrefsFileRec *p;

    FlushPrefs();
    p = &gPrefs;
    if (p->file != NULL) {
        PrefFileDelete(p->file);
        p->file = NULL;
    }
}

// FUNCTION: EVNOVA 0x004bd000
void GetIniIndString(char *out, int32_t listID, int32_t index)
{
    char group[kPrefStringMax];
    char key[64];
    struct PrefFileSection_t *found;

    if (out != NULL) {
        out[0] = 0;
        ToAscii(group, listID, 0);
        found = PrefFileFindSection(gPrefs.file, group);
        if (found != NULL) {
            key[0] = 'S';
            ToAscii(&key[1], index, 0);
            PrefFileSectionGetString(found, key, "", out, kPrefStringMax);
        }
    }
}

// FUNCTION: EVNOVA 0x004bd090
static void FlushPrefs(void)
{
    PrefsFileRec *p;

    p = &gPrefs;
    if (p->file != NULL && p->dirty != 0) {
        PrefFileSaveFile(p->file, kPrefsFileName);
        p->dirty = 0;
    }
}
