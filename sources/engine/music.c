// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* the main screen's music: Nova Music, by QuickTime */
#include <stdio.h>

#include "macport.h"
#include "game.h"
#include "sound.h"
#include "player.h"
#include "render.h"
#include "burger.h"
#include "gameutil.h"
#include "cefix.h"
#include "qterrors.h"

#if TARGET_OS_MAC
#include <assert.h>
#if NOVA_VER > 10010
#include <pthread.h>
#endif
#endif

#define kMusicIdleTicks   40     /* HandleIntroMusic services at most this often */
#define kMaxVolume        256    /* a plain int: Apple's kFullVolume makes the 68k's compares unsigned */
#define kVolumeScale      32     /* pref units -> QuickTime volume */
#define kFadeStep         8      /* volume shed per tick while fading out */
#define kStartVolumeScale 48     /* SetupIntroMusic starts louder than the fade */

#define kIntroSongName    2
#define kExtensionCount   3

/* the globals of the load bar and the intro music */
#if NOVA_VER > 10006
Boolean introMovieFinished;
#endif
NOVA_STATIC Rect progressRect;
NOVA_STATIC Rect fireOffRect[18];
#if !TARGET_OS_MAC && NOVA_VER <= 10006
IntRect progressDefRect;
#else
Rect progressDefRect;
#endif
NOVA_STATIC double progressCount;
#if !TARGET_OS_MAC && NOVA_VER <= 10006
NOVA_STATIC int32_t progressMax;
#else
NOVA_STATIC double progressMax;
#endif
#if NOVA_VER > 10006
int32_t musicChannel;
PixMapHandle loadPixMap;
PixMapHandle partsPixMap;
PixMapHandle winPixMap;
PixMapHandle workPixMap;
CTabHandle splashClut;
#endif
NOVA_STATIC short fireEndIndex;
NOVA_STATIC GWorldContainer firePartsPort;
NOVA_STATIC GWorldContainer progressLoadPort;
RGBColor progressColor[3];
NOVA_STATIC uint32_t lastMoviesTaskTime;
#if TARGET_OS_MAC
Boolean introMusicPaused = false;
Movie introMusicMovie = NULL;
#if NOVA_VER > 10010
static Boolean gStopMusic;
#endif
#else
Movie introMusicMovie;

/* "", ".mov", ".mp3" — tried in turn under each folder */
NOVA_STATIC char *gMusicExtensions[kExtensionCount] = { "", ".mov", ".mp3" }; /* 0x00575a70 */
#endif

#if TARGET_OS_MAC
#if NOVA_VER > 10010
static void *MusicThread(void *arg);

/* <assert.h>'s assert as the 1.1.1 Intro.c expands it: the build machine's __FILE__, the original's line */
#define IntroAssert(e, line) \
    ((__builtin_expect(!(e), 0) ? __assert(#e, kEngineSourceDir "Intro.c", line) : 0))

// MAC: _SpawnIntroMusicThread i386 0x00061a5c ppc 0x00069810
void SpawnIntroMusicThread(void)
{
    pthread_attr_t attr;
    pthread_t thread;

    if (settings.introMusic) {
        IntroAssert(!pthread_attr_init(&attr), 468);
        IntroAssert(!pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED), 469);
        pthread_create(&thread, &attr, MusicThread, NULL);
        pthread_attr_destroy(&attr);
    }
}
#endif
#endif

// FUNCTION: EVNOVA 0x004ab5d0
// MAC: _SetupIntroMusic i386 0x00061af8 ppc 0x000698d4
void SetupIntroMusic(void)
{
#if NOVA_VER <= 10010
    short fileRef;
    short resID;
#if TARGET_OS_MAC
    short vRefNum;
    int32_t dirID;
#else
#if NOVA_VER <= 10006
    int i;
    char iniName[256];
#else
    short i;
#endif
    char path[256];
#endif
    Str255 songName;
#if !TARGET_OS_MAC
    char name[256];
#endif
    FSSpec spec;
    OSErr err;
    short volume;
#else
    Handle dataRef = NULL;
    OSType dataRefType;
    short resID = -1;
    FSRef ref;
    Str255 songName;
    HFSUniStr255 uniName;
#endif

#if NOVA_VER > 10010
    introMusicMovie = NULL;
#endif
    if (settings.introMusic == 0)
        return;
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    GetIniIndString(iniName, kFilenameStrList, kIntroSongName);
    CStr2PStr((char *)songName, iniName);
#else
    GetIndString(songName, kFilenameStrList, kIntroSongName);
#endif
#if NOVA_VER <= 10010
    introMusicMovie = NULL;
#endif

#if !TARGET_OS_MAC
    i = 0;
    do {
        PStr2CStr(name, songName);
        sprintf(path, "9:Nova Plug-ins:%s%s", name, gMusicExtensions[i]);
#ifdef CEFIX /* F07.05 */
        CE_ExpandPlugInsPath(path, path);
#else
        ExpandAPathToBufferNative(path, path);
#endif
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
#ifdef CEFIX /* F07.06 */
            CE_ExpandFilesPath(path, path);
#else
            ExpandAPathToBufferNative(path, path);
#endif
            CStr2PStr(path, path);
            err = FSMakeFSSpec(0, 0, (StringPtr)path, &spec);
            if (err == noErr)
                err = OpenMovieFile(&spec, &fileRef, fsRdPerm);
        } while (err != noErr && ++i < kExtensionCount);
        if (err != noErr)
            return;
    }
#elif NOVA_VER <= 10010
    err = GetPluginSubfolder(gARef, "\pNova Plug-Ins", &dirID, &vRefNum);
    if (err != noErr)
        err = GetPluginSubfolder(gARef, "\pNova Files", &dirID, &vRefNum);
    if (err != noErr)
        return;
    FSMakeFSSpec(vRefNum, dirID, songName, &spec);
    err = OpenMovieFile(&spec, &fileRef, fsRdPerm);
    if (err != noErr) {
        err = GetPluginSubfolder(gARef, "\pNova Files", &dirID, &vRefNum);
        if (err != noErr)
            return;
        FSMakeFSSpec(vRefNum, dirID, songName, &spec);
        err = OpenMovieFile(&spec, &fileRef, fsRdPerm);
        if (err != noErr)
            return;
    }
#else
    HFSNameGetUnicodeName(songName, kTextEncodingUnknown, &uniName);
    if (FSMakeFSRefUnicode(&pluginsFolder, uniName.length, uniName.unicode, kTextEncodingUnknown, &ref)
        == noErr
        || FSMakeFSRefUnicode(&novaFilesFolder, uniName.length, uniName.unicode, kTextEncodingUnknown,
                              &ref) == noErr) {
        if (QTNewDataReferenceFromFSRef(&ref, 0, &dataRef, &dataRefType) == noErr)
            NewMovieFromDataRef(&introMusicMovie, newMovieActive, &resID, dataRef, dataRefType);
    }
    if (dataRef != NULL)
        DisposeHandle(dataRef);
#endif

#if NOVA_VER <= 10010
    resID = 0;
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    err = NewMovieFromFile(&introMusicMovie, fileRef, &resID, NULL, newMovieActive, NULL);
#else
    /* BUG: the result is not kept, so the test below reads the open's */
    NewMovieFromFile(&introMusicMovie, fileRef, &resID, NULL, newMovieActive, NULL);
#endif
    CloseMovieFile(fileRef);
    if (err != noErr)
        return;
    volume = settings.volume * kStartVolumeScale;
    if (volume > kMaxVolume)
        volume = kMaxVolume;
    SetMovieVolume(introMusicMovie, volume);
    StartMovie(introMusicMovie);
    lastMoviesTaskTime = 0;
#endif
}

#if NOVA_VER > 10010
// MAC: _StartIntroMusic i386 0x00061c29 ppc 0x000699ec
void StartIntroMusic(void)
{
    short volume;

    volume = settings.volume * kStartVolumeScale;
    if (volume > kMaxVolume)
        volume = kMaxVolume;
    SetMovieVolume(introMusicMovie, volume);
    StartMovie(introMusicMovie);
    lastMoviesTaskTime = 0;
}

// MAC: _CancelMusicThread i386 0x00061c76 ppc 0x00069a60
void CancelMusicThread(void)
{
    gStopMusic = true;
}
#endif

// FUNCTION: EVNOVA 0x004ab820
// MAC: _StopIntroMusic i386 0x00061c82 ppc 0x00069a70
void StopIntroMusic(Boolean fade)
{
    short volume;
    int32_t start;
#if NOVA_VER > 10010
    EventRecord event;
#endif

    if (introMusicMovie != 0) {
        if (fade && !IsMovieDone(introMusicMovie)) {
            volume = settings.volume * kVolumeScale;
            if (volume > kMaxVolume)
                volume = kMaxVolume;
            while (volume > 0) {
                SetMovieVolume(introMusicMovie, volume);
                start = ReadTick();
#if TARGET_OS_MAC && NOVA_VER <= 10010
                while (TickCount() <= start)
                    BusyIdle();
#elif TARGET_OS_MAC
                while (TickCount() <= start)
                    WaitNextEvent(0, &event, (gameLoaded && inBackground) ? kBackgroundSleep : 0, NULL);
#else
                do {
                    BusyIdle();
                } while (start == ReadTick());
#endif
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
// MAC: _HandleIntroMusic i386 0x00061d68 ppc 0x00069b78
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

#if NOVA_VER > 10010
// MAC: _MusicThread i386 0x00061e10 ppc 0x00069c40
static void *MusicThread(void *arg)
{
    EnterMoviesOnThread(0);
    StartIntroMusic();
    while (!IsMovieDone(introMusicMovie) && !gStopMusic && !introMusicPaused)
        HandleIntroMusic(1);
    StopIntroMusic(1);
    ExitMoviesOnThread();
    return NULL;
}
#endif

#ifdef __cplusplus
/* stands for the empty initialiser the C++ compiler makes for this file */
// FUNCTION: EVNOVA 0x004ab960
void CrtInitHook8(void)
{
}
#endif
