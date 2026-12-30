/* the main screen's music: Nova Music, by QuickTime */
#include <stdio.h>

#include "macport.h"
#include "game.h"
#include "sound.h"
#include "player.h"
#include "render.h"
#include "burger.h"
#include "gameutil.h"
#include "ce.h"

#define kMusicIdleTicks   40     /* HandleIntroMusic services at most this often */
#define kMaxVolume        256
#define kVolumeScale      32     /* pref units -> QuickTime volume */
#define kFadeStep         8      /* volume shed per tick while fading out */
#define kStartVolumeScale 48     /* SetupIntroMusic starts louder than the fade */

#define kIntroSongName    2
#define kExtensionCount   3

/* the globals of the load bar and the intro music */
Boolean introMovieFinished;
Rect progressRect;
Rect fireOffRect[18];
Rect progressDefRect;
double progressCount;
double progressMax;
int32_t musicChannel;
PixMapHandle loadPixMap;
PixMapHandle partsPixMap;
PixMapHandle winPixMap;
PixMapHandle workPixMap;
CTabHandle splashClut;
short fireEndIndex;
GWorldContainer firePartsPort;
GWorldContainer progressLoadPort;
RGBColor progressColor[3];
uint32_t lastMoviesTaskTime;
Movie introMusicMovie;

/* "", ".mov", ".mp3" — tried in turn under each folder */
char *gMusicExtensions[kExtensionCount] = { "", ".mov", ".mp3" }; /* 0x00575a70 */

// FUNCTION: EVNOVA 0x004ab5d0
void SetupIntroMusic(void)
{
    short fileRef;
    short resID;
    short i;
    char path[256];
    Str255 songName;
    char name[256];
    FSSpec spec;
    OSErr err;
    short volume;

    if (settings.introMusic == 0)
        return;
    GetIndString(songName, kFilenameStrList, kIntroSongName);
    introMusicMovie = NULL;

    i = 0;
    do {
        PStr2CStr(name, songName);
        sprintf(path, "9:Nova Plug-ins:%s%s", name, gMusicExtensions[i]);
        CE_ExpandPlugInsPath(path, path); /* F07.05 */
        CStr2PStr(path, path);
        err = FSMakeFSSpec(0, 0, (StringPtr)path, &spec);
        if (err == noErr)
            err = OpenMovieFile(&spec, &fileRef, fsRdPerm);
    } while (err != noErr && ++i < kExtensionCount);
    if (err != noErr) {
        i = 0;
        do {
            PStr2CStr(name, songName);
            sprintf(path, "9:Nova Files:%s%s", name, gMusicExtensions[i]);
            CE_ExpandFilesPath(path, path); /* F07.06 */
            CStr2PStr(path, path);
            err = FSMakeFSSpec(0, 0, (StringPtr)path, &spec);
            if (err == noErr)
                err = OpenMovieFile(&spec, &fileRef, fsRdPerm);
        } while (err != noErr && ++i < kExtensionCount);
        if (err != noErr)
            return;
    }

    resID = 0;
    /* BUG: the result is not kept, so the test below reads the open's */
    NewMovieFromFile(&introMusicMovie, fileRef, &resID, NULL, newMovieActive, NULL);
    CloseMovieFile(fileRef);
    if (err != noErr)
        return;
    volume = settings.volume * kStartVolumeScale;
    if (volume > kMaxVolume)
        volume = kMaxVolume;
    SetMovieVolume(introMusicMovie, volume);
    StartMovie(introMusicMovie);
    lastMoviesTaskTime = 0;
}

// FUNCTION: EVNOVA 0x004ab820
void StopIntroMusic(Boolean fade)
{
    short volume;
    int32_t start;

    if (introMusicMovie != 0) {
        if (fade && !IsMovieDone(introMusicMovie)) {
            volume = settings.volume * kVolumeScale;
            if (volume > kMaxVolume)
                volume = kMaxVolume;
            while (volume > 0) {
                SetMovieVolume(introMusicMovie, volume);
                start = ReadTick();
                do {
                    BusyIdle();
                } while (start == ReadTick());
                volume -= kFadeStep;
                if (volume < 0)
                    volume = 0;
            }
        }
        StopMovie(introMusicMovie);
        DisposeMovie(introMusicMovie);
        introMusicMovie = 0;
    }
}

// FUNCTION: EVNOVA 0x004ab8d0
void HandleIntroMusic(Boolean force)
{
    short volume;

    if (introMusicMovie != 0) {
        if (force || TicksReached(lastMoviesTaskTime, kMusicIdleTicks)) {
            if (IsMovieDone(introMusicMovie)) {
                DisposeMovie(introMusicMovie);
                introMusicMovie = 0;
            } else {
                volume = settings.volume * kVolumeScale;
                if (volume > kMaxVolume)
                    volume = kMaxVolume;
                SetMovieVolume(introMusicMovie, volume);
                MoviesTask(introMusicMovie, 0);
                lastMoviesTaskTime = ReadTick();
            }
        }
    }
}

/* stands for the empty initialiser the C++ compiler makes for this file */
// FUNCTION: EVNOVA 0x004ab960
void CrtInitHook8(void)
{
}
