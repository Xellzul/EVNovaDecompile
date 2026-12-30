/* the drawing tool: images, surfaces and drawing, and the picture files it reads */
#ifndef DRAWTOOL_H
#define DRAWTOOL_H

#include "burgertypes.h"
#include "burgerplat.h"

#ifdef __cplusplus
extern "C" {
#endif

/* rectangles, colours and regions */
extern AT_FUNC unsigned char DT_IsRectReallyEmpty(const ITRect *r);
extern AT_FUNC ITRect *DT_RectCenter(ITRect *r, const ITRect *size, const ITRect *bounds);
extern AT_FUNC ITColor DT_GetColorARGB(ULong argb);
extern AT_FUNC ITColor *DT_ColorLighten(ITColor *color);
extern AT_FUNC ITColor *DT_ColorDarken(ITColor *color);
extern void *DT_RegionClone(void *region);
extern int32_t DT_RegionScale(void *region, const ITRect *from, const ITRect *to);

/* drawing contexts */
#if !TARGET_OS_MAC && !defined(__cplusplus)
/* user32's; win32.h leaves them out for the units with macport.h's QuickDraw functions of these names */
__declspec(dllimport) BOOL __stdcall SetRect(RECT *r, int left, int top, int right, int bottom);
__declspec(dllimport) BOOL __stdcall InvertRect(HDC hdc, const RECT *r);
__declspec(dllimport) BOOL __stdcall LineTo(HDC hdc, int x, int y);
#endif
extern AT_FUNC ITImage *DT_ContextCreate(DTSysWindow window, unsigned char save);
extern AT_FUNC int32_t DT_AddValidRect(ITImage *image, const ITRect *r);

/* their attributes */
extern AT_FUNC int32_t DT_SetFillAttributes(ITImage *image, const ITColor *fore, const ITColor *back,
                                            const unsigned char *pattern);
extern AT_FUNC int32_t DT_GetFillColor(ITImage *image, ITColor *fore);
extern AT_FUNC int32_t DT_SetTextColor(ITImage *image, const ITColor *fore);
extern AT_FUNC int32_t DT_SetTextSize(ITImage *image, int32_t size);
extern AT_FUNC int32_t DT_GetTextInfo(ITImage *image, ITTextInfo *info);

/* drawing */
extern AT_FUNC int32_t DT_DrawImage(ITImage *image, ITRect *dstRect, ITImage *src, void *mask,
                                    const ITTransparent *trans, const ITRect *srcRect);
extern AT_FUNC int32_t DT_SetPixel(ITImage *image, int32_t x, int32_t y, const ITColor *color);
extern AT_FUNC int32_t DT_SetPenLocation(ITImage *image, int32_t x, int32_t y);
extern AT_FUNC int32_t DT_DrawLineTo(ITImage *image, int32_t x, int32_t y);
extern AT_FUNC int32_t DT_FrameRect(ITImage *image, const ITRect *r);
extern AT_FUNC int32_t DT_PaintRect(ITImage *image, const ITRect *r);
extern AT_FUNC int32_t DT_InvertRect(ITImage *image, const ITRect *r);
extern AT_FUNC int32_t DT_GetTextWidth(ITImage *image, const char *text, ULong length);
extern int32_t DT_DrawText(ITImage *image, const char *text, int32_t length);
extern AT_FUNC int32_t DT_DrawTextAt(ITImage *image, int32_t x, int32_t y, const char *text, ULong length);
#if TARGET_OS_MAC
extern int32_t DT_GetUnicodeWidth(ITImage *image, const unsigned short *text, int32_t length);
extern int32_t DT_DrawUnicodeAt(ITImage *image, int32_t x, int32_t y, const unsigned short *text,
                                ULong length);
#if NOVA_VER > 10006
extern unsigned char _DT_MacCTabPrepareKeyColor(CTabHandle ctab, unsigned char index);
#else
extern void _DT_MacCTabPrepareKeyColor(CTabHandle ctab, unsigned char index);
#endif
#endif

/* surfaces */
extern AT_FUNC ITImage *DT_SurfaceCreateFromWindow(DTSysWindow window);
extern AT_FUNC int32_t DT_SurfaceBlitRects(ITImage *image, ULong count, const ITRect *rects);
extern AT_FUNC void DT_SurfaceDispose(ITImage *image);
#if !TARGET_OS_MAC
extern void *gGDIDIBSectionFunc;                /* GDI32's CreateDIBSection */
extern void *gMsimgTransparentBlit;              /* MSIMG32's TransparentBlt */
#endif

/* the picture files */
extern unsigned char BMP_CheckFileType(const void *buffer, ULong size);
extern unsigned char GIF_CheckFileType(const void *buffer, ULong size);
extern unsigned char JPEG_CheckFileType(const void *buffer, ULong size);
extern unsigned char PNG_CheckFileType(const void *buffer, ULong size);
extern unsigned char PICT_CheckFileType(const void *buffer, ULong size);
extern unsigned char PPAT_CheckFileType(const unsigned char *data, ULong size);
extern unsigned char TGA_CheckFileType(const void *buffer, ULong size);

#ifdef __cplusplus
}
#endif

#endif
