/* the EV Nova Community Edition fixes */
#ifndef CEFIX_H
#define CEFIX_H

#ifdef CEFIX
#include "int32.h"
#include "burgertypes.h"

#ifdef __cplusplus
#include <stdio.h>
using std::_FILE;
extern "C" {
#endif

struct Rect;
struct DialogRecord;

/* the faults CE's own code takes (the CE bug sites) */
#define kCEIntDivideByZero       0xc0000094UL   /* STATUS_INTEGER_DIVIDE_BY_ZERO */
#define kCEIntOverflow           0xc0000095UL   /* STATUS_INTEGER_OVERFLOW: a DIV quotient too wide */
#define kCEPrivilegedInstruction 0xc0000096UL   /* STATUS_PRIVILEGED_INSTRUCTION */

__declspec(dllimport) void __stdcall RaiseException(uint32_t code, uint32_t flags,
    uint32_t count, const uint32_t *args);

/* startup */
#define kCEMaxPath          260
#define kCEIniSection       "EV Nova"
#define kCEMemoryPoolSize   (2040UL * 1024 * 1024) /* WinMain's pool: under 2 GiB, no size reads negative */

extern char ceIniPath[kCEMaxPath];
extern int ceX2Hotkey;
extern unsigned char ceRunInAWindow;

int CE_Startup(char *cmdLine, int cmdShow);
double CE_IniDouble(const char *key, const char *def);
void CE_ReadX2Hotkey(void);
void CE_InitializeMonitor(void);
unsigned char CE_IsWindowed(void);
void CE_ToggleFullscreen(void);
int32_t __stdcall CE_WndProc(struct HWND__ *hwnd, unsigned int msg, unsigned int wParam, int32_t lParam);

/* scaling */
extern double ceScaleFactor;
extern unsigned char ceScaleEnabled;
extern int ceControlLabelWidth;
extern int ceGridCellWidth;
extern int ceGridCellHeight;
extern int ceGridThumbSize;
extern int ceStatusBarWidth;
extern int ceListItemBaseHeight;

void CE_InitScaleFactor(void);
int CE_Round(double value);
int CE_Scale(int value);
int CE_GridDivide(int offset, int cell);
void CE_ScaleRect(struct Rect *r);
void CE_SetPen(short h, short v);
void CE_ScaleOffsetRect(struct Rect *r, int dh, int dv);
void CE_ScaleOffsetRectBottom(struct Rect *r, int dh, int dv);
int32_t CE_SetDialogTemplateBounds(struct DialogRecord *dlg, const unsigned short *tmpl);

/* paths */
#ifndef __cplusplus
struct _FILE;
#endif

int32_t CE_DecryptIfNecessary(void *buf, uint32_t len, uint32_t key);
short CE_OpenNovaFilesFallback(const char *path, const char *ext, evn_FILE *log);
short CE_OpenPlugInsFallback(const char *path, const char *ext, evn_FILE *log);
short CE_CountPlugIns(const char *path, const char *ext, evn_FILE *log);
void CE_ExpandFilesPath(char *dst, const char *path);
void CE_ExpandPlugInsPath(char *dst, const char *path);

/* text */
#define kCEFontMapCount 1 /* Times -> Times New Roman */

struct RECT;

int CE_MacRomanToWide(const void *text, uint32_t count, char *out, uint32_t outCount);
int CE_DrawTextW(struct HDC__ *hdc, const char *text, int count, struct RECT *r, unsigned int format);
void CE_DrawVersion(void);

/* dialogs */
int32_t CE_TruncF32(float value);
int32_t CE_RoundD(double value);

/* blitting */
struct PixMap;
struct CGrafPort;

void CE_Blit16(struct PixMap *src, struct PixMap *dst, struct Rect *srcRect, struct Rect *dstRect);
void CE_Blit24(struct PixMap *src, struct PixMap *dst, struct Rect *srcRect, struct Rect *dstRect);
void CE_Blit32(struct PixMap *src, struct PixMap *dst, struct Rect *srcRect, struct Rect *dstRect);
void CE_Blit16Mask(struct PixMap *src, struct PixMap *mask, struct PixMap *dst,
                   struct Rect *srcRect, struct Rect *maskRect, struct Rect *dstRect);
short CE_NewGWorld(struct CGrafPort **out, int depth, const struct Rect *bounds, void *theGDH);

/* debugging */
#define kCEScanNone         0xff /* no key: KeyboardIsPressed is false from 0x80 up */

struct RGBColor;

unsigned char CE_CheckDebugKeys(short scanCode);
char *CE_NumberToAscii(char *dst, int32_t value, uint32_t flags);
void CE_SetFlashColor(const struct RGBColor *color);

/* patterns */
struct Image_t;

int CE_ImageParsePPat(struct Image_t *image, const void *ppat);

/* the map */
#define kCEBordersWidth     860 /* the border grid in 2 px cells: maps up to 1720x1024 */
#define kCEBordersHeight    512

extern int ceMapBordersVisibleWidth;
extern int ceMapBordersVisibleHeight;

void CE_RecalcMapInfluence(int32_t left, int32_t top, int32_t right, int32_t bottom, struct Rect *r);

/* the status bar */
void CE_ScaleStatusRects(void);
void CE_MoveTo(short h, short v);

#ifdef __cplusplus
}
#endif

#endif

#endif
