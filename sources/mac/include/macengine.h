/* what the engine and the Mac port's files share, and only the Mac has */
#ifndef MACENGINE_H
#define MACENGINE_H

/* the engine: gameutils.c, prevtarget.c, engineutils.c, setup.c, loaddata.c, loadintfres.c, music.c */
extern void PointToXYShort(Point pt, ShortPoint *xy);
extern void XYShortToPoint(ShortPoint xy, Point *pt);
extern short FindNextStellarInSystem(short cur, short system);
extern void FadeWhiteIn(void);
extern void FadeWhiteOut(void);
extern void InitCluts(void);
extern void SetupToolbox(void);
extern void CheckSystem(void);
extern void SelectNovaSupport(void);
extern pascal Boolean ColorSearchProc(RGBColor *rgb, int32_t *position);
extern void SpawnIntroMusicThread(void);
extern FSRef *novaSupportFolder;                 /* the user's own folder of plug-ins and pilots */
extern int32_t startupMemoryFree;
extern short startupDepth;
extern short oldDepth;
extern Boolean introMusicPaused;

/* windows and ports: evcarbonhack.c */
extern void CarbonHackInit(void);
extern void CarbonHackCleanup(void);
extern void SetRetainedWindow(WindowRef window, Boolean retained);

/* the byte order of the resources: resourcetypes.c */
extern OSStatus EVInstallEndianFlippers(void);
extern OSStatus FlipNpil(short resID, void *data, int32_t size, Boolean toDisk);

/* the preferences: evprefsdialogwrapper.m */
#if NOVA_VER > 10010
extern CFStringRef relative2absolute(CFStringRef path);
extern CFStringRef CFStringCreateFromString(const char *str, int32_t len);   /* the registration library's */
#endif
extern void SaveMapBordersState(void);

/* SpriteWorld's utilities and BlitPixie */
extern void KeepMenuBarHidden(GrafPtr port);
extern void HideControlStrip(void);
#if TARGET_API_MAC_OS8
#include <ControlStrip.h>
extern Boolean gControlStripWasVisible;
#endif
extern void BlitPixieDitherInit(void);
#if TARGET_RT_LITTLE_ENDIAN
extern void BlitPixieRLESwap(unsigned char *tokens, RLEPixelData *header);
#endif

/* the window server's private calls */
extern int _CGSDefaultConnection(void);
extern int CGSGetWindowCount(int cid, int owner, int *count);
extern int CGSGetWindowList(int cid, int owner, int size, int *list, int *count);
extern int CGSSetWindowLevel(int cid, int window, int level);
extern int CGSSetWindowDepthLimit(int cid, int window, int depth);
extern int CGSSetWindowDepth(int cid, int window, int depth);
extern int32_t QDGetNativeWindowFromPort(CGrafPtr port);

#endif
