/* RezLib 1.1.5a0, Copyright (c) 2001 by Ian Ollmann: names and types from his RezLib.h in OpenStrip 0.4, October 2000 */
#ifndef REZLIB_H
#define REZLIB_H

typedef struct RLInfo {
    UInt32 resolutionID;
    UInt32 refreshRate;     /* Hz, 16.16 */
    UInt32 height;
    UInt32 width;
    UInt32 colorDepths;     /* bits a pixel, ORed: 8 | 16 | 32 */
    UInt16 flags;           /* 1 stretched, 2 larger than the screen, 4 interlaced */
    Boolean isSafe;         /* needs no confirmation */
    char _unused;           /* 0, or GetCurrentSetting returns paramErr */
    Str31 name;
} RLInfo;

/* the record's name is a symbol of the library; its members' names and `seconds` are ours */
typedef struct RLGammaTable {
    float red[256];
    float green[256];
    float blue[256];
} RLGammaTable;

/* errors above 0; the Mac OS's own are below */
enum {
    rlDisplayManager2NotAvailable = 1,
    rlDirectDisplayAPINotAvailable,
    rlDataExtractorNotAvailable,
    rlInvalidDisplayLocation,
    rlUnableToFetchModeList,
    rlColorDepthNotAvailable,
    rlRezNotFound,
    rlOutOfMemory,
    rlInvalidScreenRef,
    rlSwitchResNotLoaded,       /* this name and the next are ours */
    rlRefreshRateNotAvailable
};

typedef struct RLDrawInfo {
    Ptr baseAddr;
    UInt32 rowBytes;
    UInt32 bitsPerPixel;
    Rect bounds;
    UInt32 reserved;
} RLDrawInfo;

typedef long ScreenRef;
#define kNoScreen 0

typedef long RetraceProcRef;
typedef void (*VerticalRetraceProcPtr)(long userData);

#ifdef __cplusplus
extern "C" {
#endif

/* the display that covers most of `where`; NULL is the main one */
extern ScreenRef NewScreenRef(const Rect *where, OSStatus *error);
extern void DisposeScreenRef(ScreenRef display);
/* the bounds of every display */
extern Rect *GetDisplayList(UInt32 *listSize);
extern void DisposeDisplayList(Rect *displayList);
/* colorDepths is the one depth in use */
extern OSStatus GetCurrentSetting(ScreenRef screen, RLInfo *info);
extern UInt32 GetColorDepthsAtThisResolution(ScreenRef screen);
extern RLInfo *GetResolutionList(ScreenRef screen, unsigned long *listEntryCount);
extern void DisposeResolutionList(ScreenRef screen, RLInfo *list);
extern OSStatus SetColorDepth(ScreenRef screen, UInt32 colorDepth);
extern OSStatus SetResolution(ScreenRef screen, UInt32 resolutionID);
extern OSStatus SetResolutionAndColorDepth(ScreenRef screen, UInt32 resolutionID, UInt32 colorDepth);
/* a dialog that gives up after five seconds; rlRezNotFound for no */
extern OSStatus AskIfNewResolutionWorks(ScreenRef screen);
extern OSStatus GetCurrentScreenDrawingInfo(ScreenRef screen, RLDrawInfo *info);
extern OSStatus WaitForVerticalRetrace(ScreenRef screen);
/* one procedure for a screen: a new one replaces the old */
extern RetraceProcRef InstallVerticalRetraceProcedure(ScreenRef screen, VerticalRetraceProcPtr proc, long userData);
extern void DisposeVerticalRetraceProcedure(RetraceProcRef proc);
extern OSStatus GetGamma(ScreenRef screen, RLGammaTable *gamma);
extern OSStatus SetGamma(ScreenRef screen, const RLGammaTable *gamma);
/* both return when the fade is over */
extern OSStatus FadeToColor(ScreenRef screen, const RGBColor *color, float seconds);
extern OSStatus FadeToGamma(ScreenRef screen, const RLGammaTable *gamma, float seconds);
/* a window over the whole screen, menu bar included; a NULL color is black */
extern OSStatus AcquireDesktop(ScreenRef screen, WindowRef *window, const RGBColor *color);
extern OSStatus ReleaseDesktop(ScreenRef screen);
/* RestoreIconPositions disposes of the Handle */
extern OSStatus SaveIconPositions(ScreenRef screen, Handle *iconPositions);
extern OSStatus RestoreIconPositions(ScreenRef screen, Handle iconPositions);
extern OSStatus GetRezLibVersion(NumVersion *version);

#ifdef __cplusplus
}
#endif

#endif
