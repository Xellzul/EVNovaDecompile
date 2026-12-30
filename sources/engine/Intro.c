/* the two startup screens */
#include "gameutil.h"
#include "stellar.h"
#include "dialogs.h"
#include "game.h"
#include "player.h"
#include "MoreFilesX.h"
#include "rt3.h"
#include <pthread.h>

#define kSplashPictID       131
#define kAmbrosiaLogoPictID 8100

// i386 0x00060e68 ppc 0x00068bfc
void ShowSplashScreen(void)
{
    PicHandle pic;
    Rect box;

    pic = GetPicture(kSplashPictID);
    SetGWorldContainer(&loadPort);
    ForeColor(blackColor);
    PaintRect(&loadPort.bounds);
    box = loadPort.bounds;
    if (pic != 0) {
        CenterPict(pic, &box);
        DrawPicHandle(pic, &box);
        HPurge((Handle)pic);
        ReleaseResource((Handle)pic);
    }
    UnsetGWorldContainer(&loadPort);
    SWSetPortToWindow(gSpriteWorld);
    ForeColor(blackColor);
    PaintRect(GetCWindowPortRect(gWind));
    CopyBits(GetPortBitMapForCopyBits(loadPort.world),
             GetPortBitMapForCopyBits(GetCWindowGrafPort(gWind)),
             &loadPort.bounds, GetCWindowPortRect(gWind), srcCopy, NULL);
}

/* unused */
// i386 0x00060f76 ppc 0x00068d04
void HideSplashScreen(void)
{
    SWSetPortToWindow(gSpriteWorld);
    ForeColor(blackColor);
    PaintRect(GetCWindowPortRect(gWind));
}

// i386 0x00060fb0 ppc 0x00068d54
void ShowAmbrosiaLogo(void)
{
    PicHandle pic;
    Rect box;

    pic = GetPicture(kAmbrosiaLogoPictID);
    SetGWorldContainer(&loadPort);
    box = loadPort.bounds;
    CenterPict(pic, &box);
    ForeColor(blackColor);
    PaintRect(&loadPort.bounds);
    DrawPicHandle(pic, &box);
    UnsetGWorldContainer(&loadPort);
    SWSetPortToWindow(gSpriteWorld);
    box = *GetCWindowPortRect(gWind);
    CenterPict(pic, &box);
    ForeColor(blackColor);
    PaintRect(GetCWindowPortRect(gWind));
    DrawPicHandle(pic, &box);
    if (pic != 0)
        ReleaseResource((Handle)pic);
}

// i386 0x0006108f ppc 0x00068e40
void HideAmbrosiaLogo(void)
{
    ForeColor(blackColor);
    PaintRect(GetCWindowPortRect(gWind));
}

#define kBarWidth 198.0 /* the filled part, in pixels */

/* the bars and texts shown while the game loads */

// i386 0x00061263 ppc 0x0006904c
void InitIntroProgressBar(void)
{
    Rect line;
    Rect fill;
    short midH;
    short midV;

    progressMax = CountResources(kShipType);
    progressCount = 0;

    midH = (GetCWindowPortRect(gWind)->left
            + GetCWindowPortRect(gWind)->right) / 2;
    midV = (GetCWindowPortRect(gWind)->top
            + GetCWindowPortRect(gWind)->bottom) / 2;

    progressRect = progressDefRect;
    OffsetRect(&progressRect, midH, midV);

    line = progressRect;
    InsetRect(&line, 0, (line.bottom - line.top) / 2);

    while (line.bottom <= progressRect.bottom) {
        RGBForeColor(&progressColor[2]);
        FrameRect(&line);
        ForeColor(blackColor);
        fill = line;
        InsetRect(&fill, 1, 1);
        PaintRect(&fill);
        InsetRect(&line, 0, -1);
        Delay(2, &tix);
    }
    DrawIntroProgressBar();
}

// i386 0x000613ef ppc 0x00069200
void DisposeIntroProgressBar(void)
{
}

// i386 0x000613f4 ppc 0x00069204
void DeltaIntroProgressBar(double amount)
{
    progressCount += amount;
    DrawIntroProgressBar();
}

// i386 0x000610ba ppc 0x00068e7c
void DrawIntroProgressBar(void)
{
    Rect box;
    box = progressLoadPort.bounds;
    box.right = box.left + 30;

    SetGWorldContainer(&loadPort);
    ForeColor(blackColor);
    RGBForeColor(&progressColor[2]);
    FrameRect(&progressRect);

    box = progressRect;
    InsetRect(&box, 1, 1);

    box.right = box.left + progressCount / progressMax * kBarWidth;
    if (box.right >= progressRect.right)
        box.right = progressRect.right - 1;

    RGBForeColor(&progressColor[0]);
    InsetRect(&box, 1, 1);
    PaintRect(&box);
    RGBForeColor(&progressColor[1]);
    InsetRect(&box, -1, -1);
    FrameRect(&box);
    ForeColor(blackColor);
    box.left = box.right;
    box.right = progressRect.right - 1;
    PaintRect(&box);

    SWSetPortToWindow(gSpriteWorld);
    ForeColor(blackColor);
    CopyBits(GetPortBitMapForCopyBits(loadPort.world),
             GetPortBitMapForCopyBits(GetCWindowGrafPort(gWind)),
             &progressRect, &progressRect, srcCopy, NULL);
}

#define kMaxScrollLines   128
#define kScrollLineHeight 30
#define kScrollFadeRange  32

/* a line "<REG>" becomes the registered name */
// i386 0x0006140f ppc 0x0006921c
unsigned char ShowScrollingText(short strListID)
{
    Handle strs;
    short count;
    Rect view;
    Rect box;
    Rect screen;
    RGBColor shade;
    Str255 text;
    char *line[kMaxScrollLines];
    short offset;
    short width;
    short i;
    short y;
    short maxWidth;
    short fade;
    unsigned long startTicks;
    short delay;
    unsigned char shown;
    unsigned char finished;

    strs = GetResource('STR#', strListID);
    if (strs == 0)
        return 0;
    HLock(strs);
    memmove(&count, *strs, 2);
    HUnlock(strs);
    HPurge(strs);
    ReleaseResource(strs);
    if (count <= 0)
        return 0;

    SWSetPortToWindow(gSpriteWorld);
    ForeColor(blackColor);
    screen = *GetCWindowPortRect(gWind);
    screen.top -= 20;
    PaintRect(&screen);
    PaintRect(&screen);
    TextFont(kFontIDTimes);
    TextSize(24);

    if (count > kMaxScrollLines)
        count = kMaxScrollLines;
    maxWidth = 0;
    for (i = 0; i < count; i++) {
        GetIndString(text, strListID, i + 1);
        width = StringWidth(text);
        if (maxWidth < width)
            maxWidth = width;
        line[i] = 0;
        line[i] = NewPtr(256);
        if (line[i] != 0) {
            if (text[1] == '<' && text[2] == 'R' && text[3] == 'E' && text[4] == 'G'
                && text[5] == '>') {
                strcpy((char *)text, "   ");
                strcat((char *)text, RT3_GetDisplayName());
                CtoPstr((char *)text);
            }
            strncpy(line[i], (char *)text, 250);
        }
    }
    if (maxWidth < 32)
        maxWidth = 32;

    box.left = box.right = (GetCWindowPortRect(gWind)->left
                            + GetCWindowPortRect(gWind)->right) / 2;
    box.top = box.bottom = (GetCWindowPortRect(gWind)->top
                            + GetCWindowPortRect(gWind)->bottom) / 2;
    InsetRect(&box, -8 - maxWidth / 2, -160);
    OffsetRect(&box, -10, 0);
    view = box;

    SetGWorldContainer(&loadPort);
    TextFont(kFontIDTimes);
    TextSize(24);
    ForeColor(blackColor);
    PaintRect(&loadPort.bounds);

    finished = 1;
    for (offset = 0; offset <= count * kScrollLineHeight + (view.bottom - view.top); offset++) {
        startTicks = TickCount();
        for (i = 0; i < count; i++) {
            y = view.bottom - offset + i * kScrollLineHeight;
            if (y < box.top || y > box.bottom + 24)
                continue;
            ForeColor(whiteColor);
            shown = 1;
            if (y - box.bottom >= -kScrollFadeRange && y - box.bottom <= kScrollFadeRange) {
                shown = 0;
                if (y < box.bottom) {
                    fade = abs(y - box.bottom) / 32.0 * 65535.0;
                    shade.green = shade.blue = shade.red = fade;
                    RGBForeColor(&shade);
                    shown = 1;
                }
            }
            if (y - box.top >= -8 && y - box.top <= 56) {
                if (y <= box.top + 24)
                    continue;
                fade = abs(y - box.top - 24) / 32.0 * 65535.0;
                shade.green = shade.blue = shade.red = fade;
                RGBForeColor(&shade);
            }
            if (!shown)
                continue;
            MoveTo(view.left + 10, y);
            DrawString((unsigned char *)line[i]);
        }
        SWSetPortToWindow(gSpriteWorld);
        ForeColor(blackColor);
        CopyBits(GetPortBitMapForCopyBits(loadPort.world),
                 GetPortBitMapForCopyBits(GetCWindowGrafPort(gWind)), &view, &box, srcCopy, NULL);
        SetGWorldContainer(&loadPort);
        ForeColor(blackColor);
        PaintRect(&view);
        QDFlushPortBuffer(GetWindowPort(gWind), 0);
        QuickKeyCheckHandler();
        BusyIdle();
        if (Button() || QuickKeyCheck(kReturnKeyCode) || QuickKeyCheck(kSpaceKeyCode)) {
            finished = 0;
            break;
        }
        if (QuickKeyCheck(kDownArrowKeyCode))
            delay = 4;
        else if (QuickKeyCheck(kUpArrowKeyCode))
            delay = 0;
        else
            delay = 2;
        while (TickCount() - startTicks < delay)
            ;
    }

    for (i = 0; i < count; i++) {
        if (line[i] != 0)
            DisposePtr(line[i]);
    }
    SWSetPortToWindow(gSpriteWorld);
    return finished;
}

#define kMusicIdleTicks   40  /* HandleIntroMusic services at most this often */
#define kMaxVolume        256
#define kVolumeScale      32  /* pref units -> QuickTime volume */
#define kFadeStep         8   /* volume shed per tick while fading out */
#define kStartVolumeScale 48  /* SetupIntroMusic starts louder than the fade */

#define kIntroSongName    2

/* the globals of the load bar and the intro music */
Boolean introMovieFinished;
Rect progressRect;
Rect fireOffRect[18];
Rect progressDefRect;
double progressCount;
double progressMax;
long musicChannel;
PixMapHandle loadPixMap;
PixMapHandle partsPixMap;
PixMapHandle winPixMap;
PixMapHandle workPixMap;
CTabHandle splashClut;
short fireEndIndex;
GWorldContainer firePartsPort;
GWorldContainer progressLoadPort;
RGBColor progressColor[3];
unsigned long lastMoviesTaskTime;
Boolean introMusicPaused = false;
Movie introMusicMovie = NULL;
static Boolean gStopMusic;

static void *MusicThread(void *arg);

/* <assert.h>'s assert, with the original's file and line */
#define IntroAssert(e, line) \
    ((__builtin_expect(!(e), 0) ? __assert(#e, kEngineSourceDir "Intro.c", line) : 0))

/* the main screen's music: Nova Music, by QuickTime */

// i386 0x00061a5c ppc 0x00069810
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

// i386 0x00061af8 ppc 0x000698d4
void SetupIntroMusic(void)
{
    Handle dataRef = NULL;
    OSType dataRefType;
    short resID = -1;
    FSRef ref;
    Str255 songName;
    HFSUniStr255 uniName;

    introMusicMovie = NULL;
    if (settings.introMusic == 0)
        return;
    GetIndString(songName, kFilenameStrList, kIntroSongName);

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

}

// i386 0x00061c29 ppc 0x000699ec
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

// i386 0x00061c76 ppc 0x00069a60
void CancelMusicThread(void)
{
    gStopMusic = true;
}

// i386 0x00061c82 ppc 0x00069a70
void StopIntroMusic(Boolean fade)
{
    short volume;
    long start;
    EventRecord event;

    if (introMusicMovie != 0) {
        if (fade && !IsMovieDone(introMusicMovie)) {
            volume = settings.volume * kVolumeScale;
            if (volume > kMaxVolume)
                volume = kMaxVolume;
            while (volume > 0) {
                SetMovieVolume(introMusicMovie, volume);
                start = TickCount();
                while (TickCount() <= start)
                    WaitNextEvent(0, &event, (gameLoaded && inBackground) ? kBackgroundSleep : 0, NULL);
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

// i386 0x00061d68 ppc 0x00069b78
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
                lastMoviesTaskTime = TickCount();
            }
        }
    }
}

// i386 0x00061e10 ppc 0x00069c40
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
