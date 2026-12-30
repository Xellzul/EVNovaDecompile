/* what the Community Edition adds to the game: the functions of sources/ce/, by the file that has them */
#ifndef CE_H
#define CE_H

#include <stdio.h>
#include "int32.h"
#include "burgertypes.h"
#include "win32.h"

using std::_FILE;
struct Rect;
struct RGBColor;
struct DialogRecord;
struct PixMap;
struct CGrafPort;
struct Image_t;

extern "C" {                    /* its files are C: `#pragma cplusplus off' behind their includes */

/* the faults CE's own code takes (the CE bug sites) */
#define kCEIntDivideByZero       0xc0000094UL   /* STATUS_INTEGER_DIVIDE_BY_ZERO */
#define kCEIntOverflow           0xc0000095UL   /* STATUS_INTEGER_OVERFLOW: a DIV quotient too wide */
#define kCEPrivilegedInstruction 0xc0000096UL   /* STATUS_PRIVILEGED_INSTRUCTION */

/* cestartup.c */
#define kCEMaxPath          260
#define kCEIniSection       "EV Nova"
#define kCEMemoryPoolSize   (2040UL * 1024 * 1024) /* WinMain's pool: under 2 GiB, every size reads positive */

extern char ceIniPath[kCEMaxPath];
extern int ceX2Hotkey;
extern unsigned char ceRunInAWindow;

int CE_Startup(char *cmdLine, int cmdShow);
double CE_IniDouble(const char *key, const char *def);
void CE_ReadX2Hotkey(void);
void CE_InitializeMonitor(void);
unsigned char CE_IsWindowed(void);
void CE_ToggleFullscreen(void);
LRESULT __stdcall CE_WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

/* uiscale.c */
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

/* gamepaths.c */
int32_t CE_DecryptIfNecessary(void *buf, uint32_t len, uint32_t key);
short CE_OpenNovaFilesFallback(const char *path, const char *ext, struct _FILE *log);
short CE_OpenPlugInsFallback(const char *path, const char *ext, struct _FILE *log);
short CE_CountPlugIns(const char *path, const char *ext, struct _FILE *log);
void CE_ExpandFilesPath(char *dst, const char *path);
void CE_ExpandPlugInsPath(char *dst, const char *path);

/* unicodetext.c */
#define kCEFontMapCount     1   /* of fontcache.c's gFontMap: Times becomes Times New Roman */

int CE_MacRomanToWide(const void *text, uint32_t count, char *out, uint32_t outCount);
int CE_DrawTextW(HDC hdc, const char *text, int count, RECT *r, UINT format);
void CE_DrawVersion(void);

/* rounding.c */
int32_t CE_TruncF32(float value);
int32_t CE_RoundD(double value);

/* gdiplusblit.c */
void CE_Blit16(struct PixMap *src, struct PixMap *dst, struct Rect *srcRect, struct Rect *dstRect);
void CE_Blit24(struct PixMap *src, struct PixMap *dst, struct Rect *srcRect, struct Rect *dstRect);
void CE_Blit32(struct PixMap *src, struct PixMap *dst, struct Rect *srcRect, struct Rect *dstRect);
void CE_Blit16Mask(struct PixMap *src, struct PixMap *mask, struct PixMap *dst,
                   struct Rect *srcRect, struct Rect *maskRect, struct Rect *dstRect);
short CE_NewGWorld(struct CGrafPort **out, int depth, const struct Rect *bounds, void *theGDH);

/* debugmode.c */
#define kCEScanNone         0xff /* a key that is always up: KeyboardIsPressed is false from 0x80 on */

unsigned char CE_CheckDebugKeys(short scanCode);
char *CE_NumberToAscii(char *dst, int32_t value, uint32_t flags);
void CE_SetFlashColor(const struct RGBColor *color);

/* ppatdecoder.c */
int CE_ImageParsePPat(struct Image_t *image, const void *ppat);

/* mapborders.c */
extern int ceMapBordersVisibleWidth;
extern int ceMapBordersVisibleHeight;

void CE_RecalcMapInfluence(int32_t left, int32_t top, int32_t right, int32_t bottom, struct Rect *r);

/* scaledpen.c */
void CE_ScaleStatusRects(void);
void CE_MoveTo(short h, short v);

}

#endif
