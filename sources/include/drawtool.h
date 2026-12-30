/* the drawing tool: images, surfaces and drawing, and the picture files it reads */
#ifndef DRAWTOOL_H
#define DRAWTOOL_H

#include "burgertypes.h"
#include "burgerplat.h"

#ifdef __cplusplus
extern "C" {
#endif

/* rectangles, colours and regions */
extern unsigned char DT_IsRectReallyEmpty(const ITRect *r);
extern ITRect *DT_RectCenter(ITRect *r, const ITRect *size, const ITRect *bounds);
extern ITColor DT_GetColorARGB(ULong argb);
extern ITColor *DT_ColorLighten(ITColor *color);
extern ITColor *DT_ColorDarken(ITColor *color);
extern void *DT_RegionClone(void *region);
extern int32_t DT_RegionScale(void *region, const ITRect *from, const ITRect *to);

/* drawing contexts */
#ifndef __cplusplus
/* user32's; win32.h leaves them out for the units with macport.h's QuickDraw functions of these names */
__declspec(dllimport) BOOL __stdcall SetRect(RECT *r, int left, int top, int right, int bottom);
__declspec(dllimport) BOOL __stdcall InvertRect(HDC hdc, const RECT *r);
__declspec(dllimport) BOOL __stdcall LineTo(HDC hdc, int x, int y);
#endif
extern ITImage *DT_ContextCreate(DTSysWindow window, unsigned char save);
extern int32_t DT_AddValidRect(ITImage *image, const ITRect *r);

/* their attributes */
extern int32_t DT_SetFillAttributes(ITImage *image, const ITColor *fore, const ITColor *back,
                                            const unsigned char *pattern);
extern int32_t DT_GetFillColor(ITImage *image, ITColor *fore);
extern int32_t DT_SetTextColor(ITImage *image, const ITColor *fore);
extern int32_t DT_SetTextSize(ITImage *image, int32_t size);
extern int32_t DT_GetTextInfo(ITImage *image, ITTextInfo *info);

/* drawing */
extern int32_t DT_DrawImage(ITImage *image, ITRect *dstRect, ITImage *src, void *mask,
                                    const ITTransparent *trans, const ITRect *srcRect);
extern int32_t DT_SetPixel(ITImage *image, int32_t x, int32_t y, const ITColor *color);
extern int32_t DT_SetPenLocation(ITImage *image, int32_t x, int32_t y);
extern int32_t DT_DrawLineTo(ITImage *image, int32_t x, int32_t y);
extern int32_t DT_FrameRect(ITImage *image, const ITRect *r);
extern int32_t DT_PaintRect(ITImage *image, const ITRect *r);
extern int32_t DT_InvertRect(ITImage *image, const ITRect *r);
extern int32_t DT_GetTextWidth(ITImage *image, const char *text, ULong length);
extern int32_t DT_DrawText(ITImage *image, const char *text, int32_t length);
extern int32_t DT_DrawTextAt(ITImage *image, int32_t x, int32_t y, const char *text, ULong length);

/* surfaces */
extern ITImage *DT_SurfaceCreateFromWindow(DTSysWindow window);
extern int32_t DT_SurfaceBlitRects(ITImage *image, ULong count, const ITRect *rects);
extern void DT_SurfaceDispose(ITImage *image);
extern void *gGDIDIBSectionFunc;     /* GDI32's CreateDIBSection */
extern void *gMsimgTransparentBlit;  /* MSIMG32's TransparentBlt */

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
