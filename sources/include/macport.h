/* the part of the Mac OS Toolbox that the game uses, as sources/port/ carries it out on Windows */
#include "gametypes.h"
#include "win32.h"
#include "burgertypes.h"
#include <ctype.h>

#ifndef MACPORT_H
#define MACPORT_H

/* the Toolbox's types as the port has them */
typedef char *Ptr;
typedef unsigned char *StringPtr;
typedef uint32_t OSType;
typedef void *GDHandle; /* the port has no device records */

/* QuickDraw basics */
typedef struct Point {
    short v;
    short h;
} Point;

#pragma options align=packed
typedef struct EventRecord {
    unsigned short what;
    int32_t message;
    int32_t when;
    Point where;
    unsigned short modifiers;
} EventRecord;

typedef struct FSSpec {
    short vRefNum;
    int32_t parID;
    Str255 name;
} FSSpec;
#pragma options align=reset

typedef struct CGrafPort *CWindowPtr;

typedef struct ControlRecord {
    int32_t kind;
    int32_t itemNo;
    int32_t value;
    int32_t minValue;
    int32_t maxValue;
    Rect box;
    void *data;
    DialogPtr owner;
    Boolean enabled;
} ControlRecord;

typedef struct ControlRecord *ControlPtr;
/* the Toolbox names the port's records answer to */
typedef ControlPtr ControlRef;
typedef Image_t *CIconHandle;
typedef Image_t *PixPatHandle;
typedef struct MovieType **Movie;

typedef struct ComponentDescription {
    int32_t componentType;
    int32_t componentSubType;
    int32_t componentManufacturer;
    uint32_t componentFlags;
    uint32_t componentFlagsMask;
} ComponentDescription;

typedef struct PixMap {
    Rect bounds;
    int32_t pixelSize; /* image.DataType rounded up to a multiple of 8 */
    Image_t image;
    struct HDC__ *hdc;
    struct HBITMAP__ *bitmap;
} PixMap, *PixMapPtr;

/* CopyBits takes the same record */
typedef PixMapPtr BitMapPtr;

typedef struct CGrafPort {
    Boolean offscreen;
    PixMap pix;
    RGBColor foreColor;
    RGBColor backColor;
    Point pnLoc;
    Point pnSize;
    short txFont;
    short txFace;
    short txSize;
} CGrafPort, *CGrafPtr;

/* one record serves every kind of port: a GrafPtr is a CGrafPtr */
typedef CGrafPtr GrafPtr;
typedef CGrafPtr GWorldPtr;
/* its pixmap stays in place: the handle is the pointer */
typedef PixMapPtr PixMapHandle;
typedef struct ColorTable **CTabHandle;
typedef struct MenuInfo **MenuHandle;
typedef struct MacRegion **RgnHandle;
typedef long Size;
typedef short OSErr;
typedef CWindowPtr WindowRef;

typedef struct GWorldContainer {
    CGrafPtr world;
    Rect bounds;
} GWorldContainer;

/* the port's lists, text and dialogs */
typedef struct TERec {
    char                  *text;
    int32_t               textLength;
    short                 txFont;
    short                 txSize;
    Rect                  destRect;
    Rect                  viewRect;
    int32_t               height;
    CGrafPtr              inPort;
} TERec, **TEHandle;

struct ScrollRec;
typedef void (*ListDrawProcPtr)(short lMessage, unsigned char lSelect, Rect *lRect,
                                Point *lCell, short lDataOffset, short lDataLen,
                                struct ScrollRec **lHandle);
typedef struct ScrollRec {
    CGrafPtr port;
    Rect rView;
    Rect dataBounds;
    Point indent;
    Point cellSize;
    ListDrawProcPtr drawProc;
    Boolean hasScrollBar;
    int32_t scroll;
    char **cells;
    short *cellArray;
    short maxIndex;
    Point lastClick;
    int32_t clikTime;
    char unk3c[4]; /* stand-in: only the size and the place are known */
    Boolean drawIt;
} ScrollRec;

typedef short DialogItemType;

typedef struct DialogRecord {
    GWorldContainer gwc;
    Rect bounds;
    Rect portRect;
    int32_t itemCount;
    int32_t editItem;
    int32_t defaultItem;
    int32_t cancelItem;
    ControlRecord *items;
    void *updateProc;
    void *eventProc;
    int32_t needsUpdate;
    int32_t visible;
} DialogRecord;

enum { noErr = 0, paramErr = -50, memFullErr = -108 };
enum { eofErr = -39, resNotFound = -192 };
#define kNoVolume            0
#define kFullVolume          0x0100
#define srcCopy              0
#define addOver              34
#define adMax                37
#define noNewDevice          2          /* QuickTime GWorldFlags */
#define k16BE555PixelFormat  0x00000010 /* QuickTime pixel formats */
#define k16LE555PixelFormat  0x4c353535 /* 'L555' */
#define newMovieActive       1
#define fsRdPerm             1

extern "C" {
extern CGrafPtr CurrentGrafPort;
extern Boolean gNeedUpdateFlag;
extern int gDisableUpdatesMode;

/* QuickTime for Windows (qtmlClient.lib): movies, and the Toolbox calls the port takes from it */
extern void SetMovieVolume(Movie movie, short volume);
extern OSErr InitializeQTML(int32_t flags);
extern void TerminateQTML(void);
extern OSErr OpenMovieFile(const FSSpec *fileSpec, short *resRefNum, signed char permission);
extern OSErr NewMovieFromFile(Movie *movie, short resRefNum, short *resId, StringPtr resName,
                              short newMovieFlags, Boolean *dataRefWasChanged);
extern OSErr CloseMovieFile(short resRefNum);
extern OSErr LoadMovieIntoRam(Movie movie, int32_t time, int32_t duration, int32_t flags);
extern void DisposeMovie(Movie movie);
extern void GoToBeginningOfMovie(Movie movie);
extern void StartMovie(Movie movie);
extern void StopMovie(Movie movie);
extern Boolean IsMovieDone(Movie movie);
extern void MoviesTask(Movie movie, int32_t maxMs);
extern void GetMovieBox(Movie movie, Rect *box);
extern void SetMovieBox(Movie movie, const Rect *box);
extern int32_t GetMovieDuration(Movie movie);
extern void *GetMovieTimeBase(Movie movie);
extern void SetMovieRate(Movie movie, int32_t rate);
extern void SetMoviePlayHints(Movie movie, int32_t flags, int32_t flagsMask);
extern void SetMovieGWorld(Movie movie, QTGWorldPtr port, GDHandle gdh);
extern void *GetMovieIndTrackType(Movie movie, int32_t index, OSType trackType, int32_t flags);
extern OSErr QTNewGWorldFromPtr(QTGWorldPtr *gw, OSType pixelFormat, const Rect *boundsRect,
                               CTabHandle cTable, GDHandle aGDevice, uint32_t flags, void *baseAddr,
                               int32_t rowBytes);
extern void *FindNextComponent(void *prev, ComponentDescription *cd);
extern void BlockMove(const void *src, void *dst, Size len);
extern void DebugStr(const unsigned char *message);
extern OSErr FSMakeFSSpec(short vRefNum, int32_t dirID, const unsigned char *fileName, FSSpec *spec);
extern GDHandle GetMainDevice(void);
extern OSErr MemError(void);
extern void Microseconds(UnsignedWide *now);
extern short Random(void);
extern void StringToNum(const unsigned char *str, int32_t *value);

/* the C library's, for units that leave its headers out */
#ifndef _MSL_CSTDLIB
__declspec(noreturn) extern void exit(int status);
#endif
#ifndef _MSL_CSTRING
extern char *strrchr(const char *s, int c);
extern char *strcpy(char *dst, const char *src);
extern char *strncpy(char *dst, const char *src, unsigned int n);
extern char *strcat(char *dst, const char *src);
extern int strcmp(const char *a, const char *b);
#endif
#ifndef _MSL_CSTDIO
extern int sprintf(char *dst, const char *fmt, ...);
#endif

}

/* ports, GWorlds and their pixmaps */
extern BitMapPtr GetPortBitMapForCopyBits(CGrafPtr port);
extern RgnHandle GetPortVisRgn(CGrafPtr port);
extern OSErr NewGWorld(GWorldPtr *out, int depth, const Rect *bounds,
                       GDHandle theGDH);
extern PixMapPtr GetWindowPixMap(CWindowPtr window);
extern CGrafPtr GetCWindowGrafPort(CWindowPtr window);
extern Rect *GetWindowPortRect(CWindowPtr window);
extern Rect *GetCWindowPortRect(CWindowPtr window);
extern PixMapPtr GetCWindowPixMap(CWindowPtr window);
extern PixMapPtr GetGWCPixMap(GWorldContainer *gwc);
/* a depth in whole bytes: a pixel of 15 bits takes 16 */
#define PixelSizeOf(depth) (((depth) + 7) & ~7)
/* the first pixel of a rectangle in a picture */
#define PixelAddr(bits, rect, bytes) ((bits)->image.ImagePtr \
        + ((rect)->top - (bits)->bounds.top) * (bits)->image.RowBytes + ((rect)->left - (bits)->bounds.left) * (bytes))
/* a byte pointer stepped through a cast lvalue */
#define PtrAddBytes(p, n) ((char *)(p) += (n))
/* a 16-bit pixel pointer stepped by a byte count */
#define PixAddBytes(p, n) ((p) = (unsigned short *)((char *)(p) + (n)))
extern void GetPort(GrafPtr *port);
extern GDHandle GetGWorldDevice(GWorldPtr port);
extern void DisposeGWorld(GWorldPtr port);
extern GDHandle GetGDevice(void);
extern Ptr GetPixBaseAddr(PixMapHandle pm);
extern short GetPixRowBytes(PixMapHandle pm);
extern short GetPixDepth(PixMapHandle pm);
extern Rect *GetPixBounds(PixMapHandle pm);
extern GWorldContainer iconsPort;
extern CGrafPort windowPort;
extern CWindowPtr gWind;
extern GWorldContainer loadPort;

/* the screen */
extern void AcquireScreenDC(void);
extern void SetupMonitor(void);
extern void ReleaseScreenDC(void);
extern void ResetScreenRect(void);
extern void ScreenEndScene(void);
extern void BuildGammaRamp(float gamma);
extern void FadeGammaTo(uint32_t percent, uint32_t duration);
extern Rect mainDeviceInitBounds;
extern int32_t paintBlackFlag;
extern unsigned char gammaLUT[32];

/* copying pixels */
extern void CopyBits(BitMapPtr srcBits, BitMapPtr dstBits,
                     const Rect *srcRect, const Rect *dstRect,
                     int32_t mode, RgnHandle maskRgn);
extern void CopyMask(BitMapPtr srcBits, BitMapPtr maskBits, BitMapPtr dstBits,
                     const Rect *srcRect, const Rect *maskRect, const Rect *dstRect);
extern void CopyBitsNone(PixMapPtr src, PixMapPtr dst,
        Rect *srcRect, Rect *dstRect);
extern void CopyBitsCopy8(PixMapPtr src, PixMapPtr dst,
        Rect *srcRect, Rect *dstRect);
extern void CopyBitsOr8(PixMapPtr src, PixMapPtr dst,
        Rect *srcRect, Rect *dstRect);
extern void CopyBitsCopy16(PixMapPtr src, PixMapPtr dst,
        Rect *srcRect, Rect *dstRect);
extern void CopyBitsCopy24(PixMapPtr src, PixMapPtr dst,
        Rect *srcRect, Rect *dstRect);
extern void CopyBitsAddOver16(PixMapPtr src, PixMapPtr dst,
        Rect *srcRect, Rect *dstRect);
extern void CopyBitsAdMax16(PixMapPtr src, PixMapPtr dst,
        Rect *srcRect, Rect *dstRect);
extern void CopyBitsScale8(PixMapPtr src, PixMapPtr dst, Rect *srcRect, Rect *dstRect,
        int32_t xStep, int32_t yStep, int32_t xFrac, int32_t yFrac);
extern void CopyBitsScale16Average(PixMapPtr srcBits, PixMapPtr dstBits, Rect *srcRect,
        Rect *dstRect, int32_t xStep, int32_t yStep, int32_t xFrac,
        int32_t yFrac);
extern void CopyBitsScale24(PixMapPtr src, PixMapPtr dst, Rect *srcRect, Rect *dstRect,
        int32_t xStep, int32_t yStep, int32_t xFrac, int32_t yFrac);
extern void CopyMaskNone(PixMapPtr src, PixMapPtr mask, PixMapPtr dst,
        Rect *srcRect, Rect *maskRect, Rect *dstRect);
extern void CopyMask16(PixMapPtr srcBits, PixMapPtr maskBits, PixMapPtr dstBits,
        Rect *srcRect, Rect *maskRect, Rect *dstRect);
extern void CopyMaskScale16(PixMapPtr srcBits, PixMapPtr maskBits, PixMapPtr dstBits,
        Rect *srcRect, Rect *maskRect, Rect *dstRect,
        int32_t xStep, int32_t yStep, int32_t xFrac, int32_t yFrac);

/* points, rectangles and regions */
#define PtInRectPoint(pt, r) PtInRect((pt).h, (pt).v, r)
extern void InsetRect(Rect *r, int dh, int dv);
extern void OffsetRect(Rect *r, int dh, int dv);
extern int PtInRect(int h, int v, const Rect *r);
extern void PtToAngle(const Rect *r, Point pt, short *angle);
extern Boolean RectInRgn(const Rect *r, RgnHandle rgn);
extern int SectRect(const Rect *a, const Rect *b, Rect *dst);

/* drawing */
extern void FrameRect(const Rect *r);
extern void EraseRect(const Rect *r);
void DrawBevel(Rect *r, const RGBColor *fill, const RGBColor *light, const RGBColor *dark);
extern void FillRectWithColor(const Rect *r, const RGBColor *color);
extern void FrameOval(const Rect *r);
extern void InvertRect(const Rect *r);
extern void Line(short dh, short dv);
extern void LineTo(short h, short v);
extern void MoveTo(short h, short v);
extern void PaintOval(const Rect *r);
extern void PenSize(short width, short height);
extern void FillCRect(const Rect *dstRect, PixPatHandle pat);
extern void PaintRect(const Rect *r);

/* colours */
#define kBlue555          0x001f
#define kDepth16          16
#define kGreen555         0x03e0
#define kRed555           0x7c00
#define kWhite555         (kRed555 | kGreen555 | kBlue555)
#define SetRGB(color, r, g, b) \
    { \
        (color).red = r; \
        (color).green = g; \
        (color).blue = b; \
    }
extern void BackColor(const RGBColor *color);
extern void RGBForeColor(const RGBColor *color);
extern void ForeColor(int32_t color);
extern int32_t Color2Index(const RGBColor *color);
extern RGBColor *blackColor;
extern RGBColor *whiteColor;
extern RGBColor blackRGB;
extern RGBColor bkgndGreen;
extern RGBColor brightGreen;
extern RGBColor dimGreen;
extern RGBColor dimmerGreen;
extern RGBColor rgbWhite;
extern RGBColor playerPaint;
extern RGBColor rgbLightGrey;
extern RGBColor rgbMedGrey;
extern RGBColor rgbDarkGrey;
extern RGBColor rgbLessDarkGrey;
extern RGBColor rgbRealDarkGrey;
extern RGBColor rgbRealDarkBlue;
extern RGBColor rgbBlack;

/* text and fonts */
extern void GetFNum(const unsigned char *name, short *familyID);
extern void DrawTextRun(const void *text, uint32_t byteCount, const Rect *box,
                        Boolean clipped, int height);
extern void DrawCString(const char *text);
/* text is a Pascal string afterwards */
#define DrawCText(text) (CtoPstr((char *)(text)), DrawString((const unsigned char *)(text)))
extern void DrawString(const unsigned char *str);
extern void DrawText(const void *textBuf, int firstByte, int byteCount);
extern struct HFONT__ *GetFont(short familyID, short size, short style);
extern void InitFonts(void);
extern short MeasureCString(const char *text);
extern short StringWidth(const unsigned char *str);
extern void TETextBox(const void *text, int32_t length, const Rect *box, short just);
extern int MeasureWrappedText(const char *text, int byteCount, int width);
extern void TextFace(short face);
extern void TextFont(short font);
extern void TextSize(short size);
extern short TextWidth(const char *text, int byteCount);
extern TEHandle TENew(const Rect *destRect, const Rect *viewRect);
extern void TESetText(const void *text, int32_t length, TEHandle hTE);
extern void TECalText(TEHandle hTE);
extern void TEPinScroll(int dh, int dv, TEHandle hTE);
extern void TEUpdate(const Rect *rUpdate, TEHandle hTE);
extern void TEDispose(TEHandle hTE);
#define kFontIDGeneva 3
#define kFontIDTimes  20
extern short systemFont;

/* strings and numbers */
extern void GetIndString(unsigned char *str, int strListID, int index);
extern void GetIniIndString(char *out, int32_t listID, int32_t index);
extern char *PtoCstr(unsigned char *str);
extern unsigned char *CtoPstr(char *str);
extern void StrcatOrdinalNumber(short n, char *dst, Boolean capitalize);
extern void NumToString(int32_t value, unsigned char *str);
extern int32_t ReplaceInHandle(char **h, int32_t offset, const char *find, int32_t findLen,
                         const char *repl, int32_t replLen);
extern void ParamText(const unsigned char *p0, const unsigned char *p1,
                      const unsigned char *p2, const unsigned char *p3);
extern unsigned char SplitTwoLineString(const unsigned char *src, unsigned char *first,
                                        unsigned char *second);
extern char paramString0[];
extern char paramString1[];
extern char paramString2[];
extern char paramString3[];
extern void *gMacRomanToCP1252;

/* pictures, icons and patterns */
extern void QDGetCIconBounds(CIconHandle icon, Rect *r);
extern PicHandle GetPictureNoGamma(int picID);
extern void DisposeCIcon(CIconHandle icon);
extern void DrawPicHandle(PicHandle pic, const Rect *dstRect);
extern void DisposePixPat(PixPatHandle pat);
extern CIconHandle GetCIcon(short iconID);
extern PicHandle GetPicture(int picID);
extern PixPatHandle GetPixPat(short id);
extern void QDReleaseResource(PicHandle pic);
extern void QDGetPictureBounds(PicHandle pic, Rect *r);
extern void PlotCIcon(const Rect *dstRect, CIconHandle icon);

/* windows */
extern void ShowWindowNoFlash(WindowRef window);
extern WindowRef FrontWindow(DialogPtr dlg);
extern RgnHandle GetCWindowVisRgn(CWindowPtr window);
extern void HideWindow(WindowRef window);
extern void DisposeWindow(WindowRef window);
extern int32_t __stdcall WinGameWndProc(struct HWND__ *hwnd, unsigned int msg, unsigned int wParam, int32_t lParam);
extern void ShutdownWinGame(void);
extern void CreateGameWindow(struct HINSTANCE__ *hInstance, int32_t nCmdShow);
extern CGrafPtr OpenGamePort(Rect *bounds, const unsigned char *title);
/* the body is empty, but every caller passes an argument */
extern void ShowMacWindow(void *arg);
/* invalidate the whole game window: the port only raises its redraw flag */
#define InvalWindowPortRect(window) (GetCWindowPortRect(window), gNeedUpdateFlag = 1)

/* dialogs */
extern void UpdateDialogWindow(int all);
extern short Alert(short alertID, void *filterProc);
extern void DisposeDialogNoFlash(DialogPtr dlg);
extern Rect *GetDialogPortRect(DialogPtr dlg);
#define PaintDialogBackground(dlg, pic) \
    { \
        PaintRect(GetDialogPortRect(dlg)); \
        if (pic != NULL) \
            DrawPicHandle(pic, GetDialogPortRect(dlg)); \
    }
#define CopyLoadPortToDialog(dlg, rgn) \
    CopyBits(GetGWCPixMap(&loadPort), GetPortBitMapForCopyBits(GetDialogPort(dlg)), \
             GetDialogPortRect(dlg), GetDialogPortRect(dlg), srcCopy, rgn)
#define GetDialogHalfSize(dlg, halfW, halfH) \
    { \
        halfW = (GetDialogPortRect(dlg)->right - GetDialogPortRect(dlg)->left) / 2; \
        halfH = (GetDialogPortRect(dlg)->bottom - GetDialogPortRect(dlg)->top) / 2; \
    }
#define OffsetRectToDialog(r, dlg) \
    OffsetRect(r, GetDialogPortRect(dlg)->left, GetDialogPortRect(dlg)->top)
#define OffsetRectToDialogBottom(r, dlg) \
    OffsetRect(r, GetDialogPortRect(dlg)->left, \
               GetDialogPortRect(dlg)->bottom - ((r)->bottom - (r)->top))
extern DialogPtr GetNewDialog(short dlogID, void *updateProc,
                              void *eventProc);
extern void RedrawDialog(DialogPtr dlg);
extern void RedrawDialogs(int all);
extern void SetDialogDefaultItem(DialogPtr dlg, int32_t value);
extern void SetDialogVisible(DialogPtr dlg, unsigned char value);
extern void SizeDialogWindow(DialogPtr dlg, short width, short height,
                         Boolean update);
extern void OffsetDialogWindow(DialogPtr dlg, short dh, short dv, Boolean redraw);
extern void InvalDialogRect(DialogPtr dlg, const Rect *box);
extern void ModalDialog(void *filterProc, short *itemHitPtr);
extern void DisposeDialog(DialogPtr dlg);
extern CGrafPtr GetDialogPort(DialogPtr dlg);
extern DialogPtr gClickDialog;
extern ControlRecord *gClickItem;
extern uint32_t gClickTime;
extern int32_t gNumOpenDialogs;
extern DialogPtr gTopDialog;

/* their items, controls and lists */
extern void SelectDialogItemText(DialogPtr dlg, int32_t item, int32_t start, int32_t end);
extern void LoadMenuListItem(ControlRecord *rec, int32_t menuID, unsigned char *promptTitle,
                         int32_t resType);
extern void LoadControlResource(ControlRecord *rec, uint32_t resID);
extern int32_t PopUpListSelect(DialogPtr dlg, ControlRecord *rec);
extern void EditTextKey(ControlRecord *rec, int32_t key, int32_t mods);
extern void LUpdate(ScrollRec **list);
extern void GetMenuItemText(ControlPtr ctl, int index, unsigned char *text);
extern void GetListCellRect(Rect *box, Point cell, ScrollRec **list);
extern Boolean LClick(Point where, short modifiers, ScrollRec **list);
extern int32_t gCaretPhase;
extern void SetDialogItemText(Handle item, const unsigned char *text);
extern void GetDialogItemText(Handle item, unsigned char *text);
extern void DisableControl(ControlPtr ctl);
extern int32_t GetControlValue(ControlRef ctl);
extern void GetDialogItem(DialogPtr dlg, int32_t item, DialogItemType *type, Handle *handle,
                          Rect *box);
void GetControlText(ControlPtr ctl, char *text);
extern void InvalDialogItem(DialogPtr dlg, int32_t item);
/* redraws the item and fetches its rectangle */
#define InvalDialogItemGetRect(dlg, n, rect) (InvalDialogItem(dlg, n), \
                                              GetDialogItem(dlg, n, &itemType, &item, &rect))
void SetControlText(ControlPtr ctl, const char *text);
#define kScrollBarWidth 15
extern void SetControlValue(ControlRef ctl, int32_t value);
extern void SetDialogItem(DialogPtr dlg, int32_t item, DialogItemType type, Handle handle,
                          const Rect *box);
extern void SetControlTitle(ControlRef ctl, const unsigned char *text);
extern void LAutoScroll(ScrollRec **list);
extern void LScroll(short dCols, short dRows, ScrollRec **list);
extern void LSetSelect(int track, Point pt, ScrollRec **list);
extern void LSetDrawingMode(Boolean value, ScrollRec **list);
extern void LSetCell(const void *text, int32_t length, Point cell,
                     ScrollRec **list);
extern Boolean LGetSelect(Boolean unused, Point *pt, ScrollRec **list);
extern void LDispose(ScrollRec **list);
extern ScrollRec **LNew(const Rect *rView, const Rect *dataBounds,
                                Point cellSize, ListDrawProcPtr drawProc, CGrafPtr port,
                                unsigned char hasScrollBar);
extern int32_t cursorBlinkTick;

/* events, the mouse and characters */
#define kEscapeChar       0x1b
#define kReturnChar       0x0d
#define kTabChar          0x09
#define IsReturnChar(c)   ((c) == kReturnChar)
#define kDownArrowChar  0x0a
#define kEndChar        0x93
#define kHomeChar       0x91
#define kLeftArrowChar  0x96
#define kPageDownChar   0x94
#define kPageUpChar     0x92
#define kRightArrowChar 0x15
#define kUpArrowChar    0x0b

/* the event codes, EventRecord.what */
enum {
    kNullEvent   = 0,
    kMouseDown   = 1,
    kMouseUp     = 2,
    kKeyDown     = 3,
    kKeyUp       = 4,
    kAutoKey     = 5,
    kUpdateEvt   = 6,
    kActivateEvt = 8
};

/* BUG: event kinds passed as masks */
#define FlushInput() \
    (FlushEvents(kKeyDown, 0), \
     FlushEvents(kAutoKey, 0), \
     FlushEvents(kMouseDown, 0), \
     FlushEvents(kMouseUp, 0))
#define FlushAllInput() \
    (FlushEvents(kMouseDown, 0), \
     FlushEvents(kMouseUp, 0), \
     FlushEvents(kKeyDown, 0), \
     FlushEvents(kKeyUp, 0), \
     FlushEvents(kAutoKey, 0))
#define shiftKey     0x0200
#define optionKey    0x0800
#define controlKey   0x1000
#define charCodeMask 0xff
#define keyDownMask  0x0008
#define diskMask     0x0080
#define everyEvent   0xffff
/* with bit 0, the null event, for which Apple has no mask */
#define kClickEvents        0x0007
#define kClickAndKeyEvents  0x000f
extern Boolean Button(void);
extern void FlushEvents(unsigned short whichMask, unsigned short stopMask);
extern void GetGlobalMouse(Point *pt);
extern void GetMouse(Point *pt);
extern Boolean StillDown(void);

/* the keyboard */
#define CapsLockIsOn() (GetKeyState(VK_CAPITAL) & 1)
/* the engine's numbering of the keys: PC scan codes, and from 0x60 on the extended ones */
#define SC_ESCAPE         0x01
#define SC_1              0x02
#define SC_2              0x03
#define SC_3              0x04
#define SC_4              0x05
#define SC_5              0x06
#define SC_6              0x07
#define SC_7              0x08
#define SC_8              0x09
#define SC_9              0x0a
#define SC_0              0x0b
#define SC_MINUS          0x0c
#define SC_EQUALS         0x0d
#define SC_BACKSPACE      0x0e
#define SC_TAB            0x0f
#define SC_Q              0x10
#define SC_W              0x11
#define SC_E              0x12
#define SC_R              0x13
#define SC_T              0x14
#define SC_Y              0x15
#define SC_U              0x16
#define SC_I              0x17
#define SC_O              0x18
#define SC_P              0x19
#define SC_RIGHTBRACKET   0x1a
#define SC_LEFTBRACKET    0x1b
#define SC_RETURN         0x1c
#define SC_LEFTCONTROL    0x1d
#define SC_A              0x1e
#define SC_S              0x1f
#define SC_D              0x20
#define SC_F              0x21
#define SC_G              0x22
#define SC_H              0x23
#define SC_J              0x24
#define SC_K              0x25
#define SC_L              0x26
#define SC_SEMICOLON      0x27
#define SC_QUOTE          0x28
#define SC_TILDE          0x29
#define SC_LEFTSHIFT      0x2a
#define SC_BACKSLASH      0x2b
#define SC_Z              0x2c
#define SC_X              0x2d
#define SC_C              0x2e
#define SC_V              0x2f
#define SC_B              0x30
#define SC_N              0x31
#define SC_M              0x32
#define SC_COMMA          0x33
#define SC_PERIOD         0x34
#define SC_SLASH          0x35
#define SC_RIGHTSHIFT     0x36
#define SC_KEYPADASTERISK 0x37
#define SC_LEFTALT        0x38
#define SC_SPACE          0x39
#define SC_CAPSLOCK       0x3a
#define SC_F1             0x3b
#define SC_F2             0x3c
#define SC_F3             0x3d
#define SC_F4             0x3e
#define SC_F5             0x3f
#define SC_F6             0x40
#define SC_F7             0x41
#define SC_F8             0x42
#define SC_F9             0x43
#define SC_F10            0x44
#define SC_NUMLOCK        0x45
#define SC_SCROLLLOCK     0x46
#define SC_KEYPAD7        0x47
#define SC_KEYPAD8        0x48
#define SC_KEYPAD9        0x49
#define SC_KEYPADMINUS    0x4a
#define SC_KEYPAD4        0x4b
#define SC_KEYPAD5        0x4c
#define SC_KEYPAD6        0x4d
#define SC_KEYPADPLUS     0x4e
#define SC_KEYPAD1        0x4f
#define SC_KEYPAD2        0x50
#define SC_KEYPAD3        0x51
#define SC_KEYPAD0        0x52
#define SC_KEYPADPERIOD   0x53
#define SC_F11            0x57
#define SC_F12            0x58
#define SC_HOME           0x60
#define SC_UPARROW        0x61
#define SC_PAGEUP         0x62
#define SC_LEFTARROW      0x63
#define SC_RIGHTARROW     0x64
#define SC_END            0x65
#define SC_DOWNARROW      0x66
#define SC_PAGEDOWN       0x67
#define SC_INSERT         0x68
#define SC_DELETE         0x69
#define SC_KEYPADENTER    0x6a
#define SC_RIGHTCONTROL   0x6b
#define SC_KEYPADSLASH    0x6c
#define SC_PRINTSCREEN    0x6d
#define SC_PAUSE          0x6e
#define SC_RIGHTALT       0x6f
#define SC_RIGHTOPTION    0x70
#define SC_LEFTOPTION     0x71
/* the modifier keys: a PC has two of each */
#define ShiftKeyCheck()   (KeyCheck(SC_LEFTSHIFT) || KeyCheck(SC_RIGHTSHIFT))
#define ShiftKeyQuick()   (QuickKeyCheck(SC_LEFTSHIFT) || QuickKeyCheck(SC_RIGHTSHIFT))
#define CtrlKeyCheck()    (KeyCheck(SC_LEFTCONTROL) || KeyCheck(SC_RIGHTCONTROL))
#define CtrlKeyQuick()    (QuickKeyCheck(SC_LEFTCONTROL) || QuickKeyCheck(SC_RIGHTCONTROL))
#define AltKeyCheck()     (KeyCheck(SC_LEFTALT) || KeyCheck(SC_RIGHTALT))
#define AltKeyQuick()     (QuickKeyCheck(SC_LEFTALT) || QuickKeyCheck(SC_RIGHTALT))
extern int32_t __stdcall KeyboardHookProc(int code, unsigned int wParam, int32_t lParam);
extern unsigned char KeyCheck(short scanCode);
extern int32_t GetKeyModifiers(void);
extern void KeyboardScanCodeToString(char *StringPtr, Word StringSize, uint32_t ScanCode);
extern unsigned int KeyboardIsPressed(unsigned int scanCode);
extern Word KeyboardGet2(void);
extern int32_t gLastModifiers;
extern struct HHOOK__ *gKeyboardHook;
extern int32_t gUseKeyboardHook;

/* time and dates */
#define TicksReached(since, ticks) (ReadTick() >= (since) + (ticks))
#define TicksPassed(since, ticks)  (ReadTick() > (since) + (ticks))
extern void GetTime(DateTimeRec *dtr);
extern void IncrementDate(GameDate *date, Boolean unused);
extern void BusyIdle(void);
extern void Delay(uint32_t numTicks, uint32_t *finalTicks);

/* memory, files and resources */
#define kPictType         0x50494354   /* 'PICT' */
#define kCicnType         0x6369636e   /* 'cicn' */
#define kPpatType         0x70706174   /* 'ppat' */
#define kSoundType        0x736e6420   /* 'snd ' */
#define kStringType       0x53545220   /* 'STR ' */
#define kStringListType   0x53545223UL /* 'STR#' */
extern void ClosePrefs(void);
extern void InitDataFiles(void);
extern void MakeAlias(char *name);
extern short EVOpenResourceFile(const char *path);
extern void SwapEndianByDescriptor(unsigned char *data, unsigned short *desc);
extern void OpenDataFiles(void);
extern void OpenPrefs(void);
extern Ptr NewPtr(Size size);
extern void DisposePtr(Ptr ptr);
extern int32_t gRezOpenPending;
extern PrefsFileRec gPrefs;

/* sounds, movies and components */
extern SoundRef ST_LoadSndResource(short id);
extern void SetPort(GrafPtr port);
extern void SetPortWindowPort(WindowRef window);
extern void SetRect(Rect *r, int left, int top, int right, int bottom);
extern void SysBeep(int duration);

/* the game's state */
extern void ExitToShell(void);
extern void FatalStartupError(short index);
extern Boolean gameLoaded;
extern Boolean gameInProgress;
extern Boolean inBackground;
extern Boolean creatingPilotFile;
extern Boolean onPlanet;
extern Boolean gRequestQuit;

/* the port keeps no window order: SelectWindow and BringToFront keep only their argument */
#define SelectWindow(window) ((void)(window))
#define BringToFront(window) ((void)(window))

#endif
