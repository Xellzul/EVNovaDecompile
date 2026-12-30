/* drawing into a port, through GDI */
#include "burgertypes.h"

#include "burgerplat.h"
#include "burger.h"
#include "ambrosia.h"
#include "atfilestr.h"
#include "win32.h"
#include "drawtool.h"

#define kFaceMax            255

#define kNoWindow           ((HWND)-1)
#define kResetFontSize      12
#define kWhite              0x00ffffff
#define kBlack              0x00000000
#define kGray7f             0x007f7f7f
#define kGray80             0x00808080

int __stdcall DT_FontEnumProc(const LOGFONTA *font, const TEXTMETRICA *metric, DWORD type, LPARAM found);

/* NULL on failure */
// FUNCTION: EVNOVA 0x0050e7a4
ITImage *DT_ContextCreate(DTSysWindow window, unsigned char save)
{
    ITImage *image;
    ITPort *port;
    int32_t err;

    image = 0;
    port = 0;
    err = 0;
    ASSERT(window != 0);
    THROW_IF((image = _DT_SurfaceCreate(&port, 0, 0)) == 0, kATErrNoMemory);
    ASSERT_STATE(port != 0);

    THROW_ERR(_DT_ContextCreate(port, window, 0, save));
done:
    if (err != 0 && image != 0) {
        _DT_SurfaceDispose(image, 1, 0, 0);
        image = 0;
        port = 0;
    }
    return port ? port->link.self : 0;
}

/* NULL on failure */
// FUNCTION: EVNOVA 0x0050e828
ITImage *DT_ContextCreateRaw(DTSysContext dc, unsigned char save)
{
    ITImage *image;
    ITPort *port;
    int32_t err;

    image = 0;
    port = 0;
    err = 0;
    ASSERT(dc != 0);
    THROW_IF((image = _DT_SurfaceCreate(&port, 0, 0)) == 0, kATErrNoMemory);
    ASSERT_STATE(port != 0);

    THROW_ERR(_DT_ContextCreate(port, 0, dc, save));
done:
    if (err != 0 && image != 0) {
        _DT_SurfaceDispose(image, 1, 0, 0);
        image = 0;
        port = 0;
    }
    return port ? port->link.self : 0;
}

// FUNCTION: EVNOVA 0x0050e8ac
void DT_ContextDispose(ITImage *image)
{
    _DT_SurfaceDispose(image, 1, 0, 0);
}

/* on `dc', or on the window's own when that is 0 */
// FUNCTION: EVNOVA 0x0050e8bf
int32_t _DT_ContextCreate(ITPort *port, DTSysWindow window, DTSysContext dc, unsigned char save)
{
    int32_t err;

    err = 0;
    ASSERT(port != 0);
    if (dc != 0) {
        port->dc = dc;
        port->window = kNoWindow;
    } else {
        port->window = window;
        THROW_IF_AS((dc = port->dc = GetDC(window)) == 0, GetLastError(), kDTErrInternal);
    }
    if (save != 0) {
        THROW_IF_AS((port->savedIndex = SaveDC(dc)) == 0, GetLastError(), kATErrNoMemory);
    }
    port->savedDC = save;
    port->foreColor = 0;
    port->backColor = kWhite;
    THROW_IF((port->clip = DT_GetClipRegion(port->link.self)) == 0, kATErrNoMemory);
done:
    return err;
}

/* the port gets its saved state back */
// FUNCTION: EVNOVA 0x0050e965
void _DT_ContextDispose(ITPort *port)
{
    int32_t err;

    err = 0;
    ASSERT(port != 0);

    ASSERT_STATE(gDT_Open);

    ASSERT_STATE(port->dc != 0);
    if (port->ownPen != 0)
        DeleteObject(SelectObject(port->dc, GetStockObject(BLACK_PEN)));
    if (port->ownFont != 0)
        DeleteObject(SelectObject(port->dc, GetStockObject(ANSI_VAR_FONT)));
    if (port->ownBrush != 0)
        DeleteObject(SelectObject(port->dc, GetStockObject(BLACK_BRUSH)));
    if (port->savedDC != 0)
        TRACE_IF_TEXT(RestoreDC(port->dc, port->savedIndex) == 0, GetLastError(), 0);
    if (port->window != kNoWindow) {
        ReleaseDC(port->window, port->dc);
        GetLastError();
    }
    if (port->clip != 0)
        DT_RegionDispose(port->clip);
    port->window = 0;
    port->dc = 0;
}

/* before the system draws into a port: changed or locked pixels go into the bitmap */
// FUNCTION: EVNOVA 0x0050ea1f
int32_t _DT_ContextLock(ITPort *port)
{
    int32_t err;
    ITPixels *pixels;
    ULong locks;

    err = 0;
    pixels = 0;
    locks = 0;
    ASSERT(port != 0);
    if (port->link.owner2->pixelsSelf != 0) {
        pixels = _DT_SurfaceGetImage(port->link.owner2);
        locks = pixels->locks;
        _DT_ImageLock(pixels->link.owner2->pixelsSelf, 0, 0);
        if (locks != 0 || (pixels->flags & kPixelsBitsChanged) != 0) {
            THROW_ERR(DT_SyncDib(pixels->dib, 1, 0));
            pixels->flags &= ~kPixelsBitsChanged;
        }
    }
done:
    return err;
}

/* after the system drew into a port: pixels that stay locked are read back */
// FUNCTION: EVNOVA 0x0050ea84
void _DT_ContextUnlock(ITPort *port)
{
    int32_t err;
    ITPixels *pixels;

    err = 0;
    pixels = 0;
    ASSERT(port != 0);
    if (port->link.owner2->pixelsSelf != 0) {
        pixels = _DT_SurfaceGetImage(port->link.owner2);
        _DT_ImageUnlock(pixels->link.owner2->pixelsSelf, 0);
        if (pixels->locks != 0) {
            THROW_ERR(DT_SyncDib(pixels->dib, 0, 1));
            pixels->flags &= ~kPixelsInBitmap;
        } else {
            pixels->flags |= kPixelsInBitmap;
        }
    }
done:
    return;
}

int32_t DT_ContextFlush(ITImage *image)
{
    ITPort *port;
    int32_t err;

    port = _DT_ContextGetContext(image);
    err = 0;
    ASSERT(port != 0);
    THROW_IF_AS(GdiFlush() == 0, GetLastError(), kDTErrInternal);
done:
    return err;
}

/* each flag puts one group of attributes back to its default */
// FUNCTION: EVNOVA 0x0050ead7
int32_t DT_ResetAttributes(ITImage *image, unsigned char pen, unsigned char brush, unsigned char font,
                                   unsigned char clip, unsigned char origin)
{
    ITPort *port;
    int32_t err;
    HGDIOBJ oldPen;
    HGDIOBJ oldFont;
    HGDIOBJ oldBrush;
    TEXTMETRICA tm;

    port = _DT_ContextGetContext(image);
    err = 0;
    oldPen = 0;
    oldFont = 0;
    oldBrush = 0;
    ASSERT(port != 0);

    ASSERT_STATE(gDT_Open);

    ASSERT_STATE(port->dc != 0);
    THROW_IF_AS(!SetMapMode(port->dc, MM_TEXT), GetLastError(), kATErrNoMemory);
    THROW_IF_AS(!SetBkMode(port->dc, OPAQUE), GetLastError(), kATErrNoMemory);
    if (pen || brush) {
        THROW_IF_AS(SetBkColor(port->dc, kWhite) == CLR_INVALID, GetLastError(), kATErrNoMemory);
        THROW_IF_AS(!SetROP2(port->dc, R2_COPYPEN), GetLastError(), kATErrNoMemory);
        THROW_IF_AS((oldPen = SelectObject(port->dc, GetStockObject(BLACK_PEN))) == 0, GetLastError(),
                    kATErrNoMemory);
        THROW_IF_AS((oldBrush = SelectObject(port->dc, GetStockObject(BLACK_BRUSH))) == 0, GetLastError(),
                    kATErrNoMemory);
        port->pattern = gDT_PatternBlack;
        port->penPattern = 0;
        port->penWidth = 0;
        if (!port->ownPen) {
            oldPen = 0;
            port->ownPen = 1;
        }
        if (!port->ownBrush) {
            oldBrush = 0;
            port->ownBrush = 1;
        }
    }
    if (font) {
        THROW_IF_AS(SetTextColor(port->dc, kBlack) == CLR_INVALID, GetLastError(), kATErrNoMemory);
        THROW_IF_AS(SetTextAlign(port->dc, TA_BASELINE | TA_UPDATECP) == GDI_ERROR, GDI_ERROR,
                    kATErrNoMemory);
        THROW_IF_AS((oldFont = SelectObject(port->dc, GetStockObject(ANSI_VAR_FONT))) == 0, GetLastError(),
                    kATErrNoMemory);
        port->fontId = ANSI_VAR_FONT;
        port->fontSize = kResetFontSize;
        port->fontStyle = 0;
        port->textAlign = kAlignLeft;
        THROW_IF_AS(!GetTextMetricsA(port->dc, &tm), GetLastError(), kATErrNoMemory);
        port->text.ascent = tm.tmAscent;
        port->text.descent = tm.tmDescent;
        port->text.leading = tm.tmExternalLeading;
        port->text.height = tm.tmHeight;
        port->text.maxWidth = tm.tmMaxCharWidth;
        /* BUG: 0 where the pen and brush branches set 1, so the old font is never deleted */
        if (!port->ownFont) {
            oldFont = 0;
            port->ownFont = 0;
        }
    }
    if (clip && port->clip != 0)
        THROW_ERR(DT_SetClipRegion(image, port->clip));
    if (origin)
        THROW_IF_AS(!SetViewportOrgEx(port->dc, 0, 0, 0), GetLastError(), kATErrNoMemory);
done:
    if (oldPen != 0)
        DeleteObject(oldPen);
    if (oldFont != 0)
        DeleteObject(oldFont);
    if (oldBrush != 0)
        DeleteObject(oldBrush);
    return err;
}

/* each only when given; the solid pattern, like none, gives the brush the text colour */
// FUNCTION: EVNOVA 0x0050ecfa
int32_t DT_SetFillAttributes(ITImage *image, const ITColor *fore, const ITColor *back,
                                     const unsigned char *pattern)
{
    ITPort *port;
    int32_t err;
    HBRUSH brush;
    HBITMAP bitmap;
    ULong color;

    port = _DT_ContextGetContext(image);
    err = 0;
    brush = 0;
    bitmap = 0;
    ASSERT(port != 0);

    ASSERT_STATE(gDT_Open);

    ASSERT_STATE(port->dc != 0);
    if (fore != 0)
        THROW_IF_AS(SetTextColor(port->dc, DT_2SysColor(fore)) == CLR_INVALID, GetLastError(),
                    kATErrNoMemory);
    if (back != 0)
        THROW_IF_AS(SetBkColor(port->dc, DT_2SysColor(back)) == CLR_INVALID, GetLastError(), kATErrNoMemory);
    if (pattern != 0)
        port->pattern = pattern;
    if (port->pattern == gDT_PatternBlack) {
        color = GetTextColor(port->dc);
        switch (color) {
        case kBlack:
            brush = GetStockObject(BLACK_BRUSH);
            break;
        case kGray7f:
            brush = GetStockObject(GRAY_BRUSH);
            break;
        case kGray80:
            brush = GetStockObject(GRAY_BRUSH);
            break;
        case kWhite:
            brush = GetStockObject(WHITE_BRUSH);
            break;
        case CLR_INVALID:
            THROW_AS(GetLastError(), kATErrNoMemory);
            break;
        default:
            THROW_IF_AS((brush = CreateSolidBrush(color)) == 0, GetLastError(), kATErrNoMemory);
            break;
        }
    } else {
        THROW_IF_AS((bitmap = CreateBitmap(8, 8, 1, 1, port->pattern)) == 0, GetLastError(), kATErrNoMemory);
        THROW_IF_AS((brush = CreatePatternBrush(bitmap)) == 0, GetLastError(), kATErrNoMemory);
    }
    brush = SelectObject(port->dc, brush);
    TRACE_IF_TEXT(brush == 0, GetLastError(), 0);
    if (port->ownBrush == 0) {
        brush = 0;
        port->ownBrush = 1;
    }
done:
    if (brush != 0)
        DeleteObject(brush);
    if (bitmap != 0)
        DeleteObject(bitmap);
    return err;
}

// FUNCTION: EVNOVA 0x0050ee3a
int32_t DT_GetFillColor(ITImage *image, ITColor *fore)
{
    ITPort *port;
    int32_t err;
    DTSysColor color;

    port = _DT_ContextGetContext(image);
    err = 0;
    ASSERT(port != 0);
    ASSERT(fore != 0);

    ASSERT_STATE(gDT_Open);

    ASSERT_STATE(port->dc != 0);
    THROW_IF_AS((color = GetTextColor(port->dc)) == CLR_INVALID, GetLastError(), kATErrNoMemory);
    CopySys2DT_Color(fore, &color);
done:
    return err;
}

// FUNCTION: EVNOVA 0x0050ee82
int32_t DT_GetFillBackColor(ITImage *image, ITColor *back)
{
    ITPort *port;
    int32_t err;
    DTSysColor color;

    port = _DT_ContextGetContext(image);
    err = 0;
    ASSERT(port != 0);
    ASSERT(back != 0);

    ASSERT_STATE(gDT_Open);

    ASSERT_STATE(port->dc != 0);
    THROW_IF_AS((color = GetBkColor(port->dc)) == CLR_INVALID, GetLastError(), kATErrNoMemory);
    CopySys2DT_Color(back, &color);
done:
    return err;
}

// FUNCTION: EVNOVA 0x0050eeca
int32_t DT_SetFillBackColor(ITImage *image, const ITColor *back)
{
    ITPort *port;
    int32_t err;

    port = _DT_ContextGetContext(image);
    err = 0;
    ASSERT(port != 0);
    ASSERT(back != 0);

    ASSERT_STATE(gDT_Open);

    ASSERT_STATE(port->dc != 0);
    return DT_SetFillAttributes(image, 0, back, 0);
}

/* each only when given, `width' unless -1; a pattern needs a geometric pen on an 8 x 8 brush */
// FUNCTION: EVNOVA 0x0050eeed
int32_t DT_SetLineAttributes(ITImage *image, const ITColor *fore, const ITColor *back,
                                     const unsigned char *pattern, ULong width)
{
    ITPort *port;
    int32_t err;
    HPEN pen;
    HBRUSH brush;
    HBITMAP bitmap;

    port = _DT_ContextGetContext(image);
    err = 0;
    pen = 0;
    brush = 0;
    bitmap = 0;
    ASSERT(port != 0);

    ASSERT_STATE(gDT_Open);

    ASSERT_STATE(port->dc != 0);
    if (width != -1)
        port->penWidth = width;
    if (fore != 0)
        THROW_IF_AS(SetTextColor(port->dc, DT_2SysColor(fore)) == CLR_INVALID, GetLastError(),
                    kATErrNoMemory);
    if (back != 0)
        THROW_IF_AS(SetBkColor(port->dc, DT_2SysColor(back)) == CLR_INVALID, GetLastError(), kATErrNoMemory);
    if (pattern != 0)
        port->penPattern = pattern;
    if (port->penPattern == 0 || port->penPattern == gDT_PatternBlack) {
        THROW_IF_AS((pen = CreatePen(PS_SOLID, port->penWidth, GetTextColor(port->dc))) == 0, GetLastError(),
                    kATErrNoMemory);
        pen = SelectObject(port->dc, pen);
        /* BUG: a Win32 error code returned as the toolkit's (here and below) */
        TRACE_IF_TEXT(pen == 0, GetLastError(), 0);
        if (!port->ownPen) {
            pen = 0;
            port->ownPen = 1;
        }
        port->penPattern = 0;
    } else {
        THROW_IF_AS((pen = CreatePen(PS_GEOMETRIC, port->penWidth, kBlack)) == 0, GetLastError(),
                    kATErrNoMemory);
        pen = SelectObject(port->dc, pen);
        TRACE_IF_TEXT(pen == 0, GetLastError(), 0);
        /* BUG: deleted here and again at done */
        if (pen != 0)
            DeleteObject(pen);
        THROW_IF_AS((bitmap = CreateBitmap(8, 8, 1, 1, port->penPattern)) == 0, GetLastError(),
                    kATErrNoMemory);
        THROW_IF_AS((brush = CreatePatternBrush(bitmap)) == 0, GetLastError(), kATErrNoMemory);
        brush = SelectObject(port->dc, brush);
        TRACE_IF_TEXT(brush == 0, GetLastError(), 0);
        if (!port->ownBrush) {
            brush = 0;
            port->ownBrush = 1;
        }
    }
done:
    if (pen != 0)
        DeleteObject(pen);
    if (brush != 0)
        DeleteObject(brush);
    if (bitmap != 0)
        DeleteObject(bitmap);
    return err;
}

/* EnumFontFamiliesA found the family */
// FUNCTION: EVNOVA 0x0050f093
int __stdcall DT_FontEnumProc(const LOGFONTA *font, const TEXTMETRICA *metric, DWORD type, LPARAM found)
{
    *(unsigned char *)found = 1;
    return 0;
}

/* the first installed family of a FACE list, `_' read as a space; SANS, SERIF and the like stand for lists
   of fonts */
// FUNCTION: EVNOVA 0x0050f09f
char *_DT_GetFontByNameList(DTSysContext dc, const char *faces, char *out)
{
    const char *p;
    ULong length;
    ULong i;
    char name[256];
    unsigned char found;
    int32_t err;

    err = 0;
    p = 0;
    found = 0;
    ASSERT(faces != 0);
    ASSERT(out != 0);
    for (p = faces; *faces != 0; p++) {
        if ((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z') || *p == ' ' || *p == '_' ||
            *p == '-')
            continue;
        if (p != faces) {
            length = MIN(p - faces, kFaceMax);
            FTMemoryCopy(name, faces, length);
            name[length] = 0;
            for (i = 0; i < length; i++) {
                if (name[i] == '_')
                    name[i] = ' ';
            }
            EnumFontFamiliesA(dc, name, DT_FontEnumProc, (int32_t)&found);
            if (found)
                break;
        }
        String2UpperCopySafe(name, name, -1);
        if (FTStringCompare(name, "SYSTEM") == 0 &&
            _DT_GetFontByNameList(dc, "Charcoal,Lucida_Grande,Chicago", out) != 0)
            return out;
        if (FTStringCompare(name, "MONOSPACE") == 0 && _DT_GetFontByNameList(dc, "Monaco,Courier", out) != 0)
            return out;
        if (FTStringCompare(name, "FIXED") == 0 && _DT_GetFontByNameList(dc, "Monaco,Courier", out) != 0)
            return out;
        if (FTStringCompare(name, "SANS-SERIF") == 0 &&
            _DT_GetFontByNameList(dc, "Geneva,Arial,Verdana,Helvetica", out) != 0)
            return out;
        if (FTStringCompare(name, "SANS") == 0 &&
            _DT_GetFontByNameList(dc, "Geneva,Arial,Verdana,Helvetica", out) != 0)
            return out;
        if (FTStringCompare(name, "SERIF") == 0 &&
            _DT_GetFontByNameList(dc, "Palatino,Times New Roman,Times", out) != 0)
            return out;
        faces = *p ? p + 1 : p;
    }
    FTStringCopy(out, *faces ? name : "");
    return *out ? out : 0;
}

/* a stock font by number, or one made from a FACE list; the port keeps its metrics */
// FUNCTION: EVNOVA 0x0050f3bd
int32_t DT_SetTextAttributes(ITImage *image, const ITColor *color, const char *face, int32_t fontId,
                                     int32_t size, ULong style, int32_t align)
{
    ITPort *port;
    int32_t err;
    HFONT font;
    char name[256];
    TEXTMETRICA tm;

    port = _DT_ContextGetContext(image);
    err = 0;
    font = 0;
    ASSERT(port != 0);

    ASSERT_STATE(gDT_Open);

    ASSERT_STATE(port->dc != 0);
    if (face != 0)
        face = _DT_GetFontByNameList(port->dc, face, name);
    if (color != 0)
        THROW_IF_AS(SetTextColor(port->dc, DT_2SysColor(color)) == CLR_INVALID, GetLastError(),
                    kATErrNoMemory);
    switch (align) {
    case kAlignRight:
        THROW_IF_AS(SetTextAlign(port->dc, TA_BASELINE | TA_UPDATECP | TA_RIGHT) == GDI_ERROR, GDI_ERROR,
                    kATErrNoMemory);
        break;
    case kAlignCenter:
        THROW_IF_AS(SetTextAlign(port->dc, TA_BASELINE | TA_UPDATECP | TA_CENTER) == GDI_ERROR, GDI_ERROR,
                    kATErrNoMemory);
        break;
    case kAlignLeft:
    default:
        THROW_IF_AS(SetTextAlign(port->dc, TA_BASELINE | TA_UPDATECP) == GDI_ERROR, GDI_ERROR,
                    kATErrNoMemory);
        break;
    }
    switch (fontId) {
    case OEM_FIXED_FONT:
    case ANSI_FIXED_FONT:
    case ANSI_VAR_FONT:
    case SYSTEM_FONT:
    case DEVICE_DEFAULT_FONT:
    case SYSTEM_FIXED_FONT:
        font = GetStockObject(fontId);
        size = kResetFontSize;
        break;
    default:
        font = CreateFontA(size, 0, 0, 0, (style & kFontBold) ? FW_BOLD : FW_NORMAL,
                           AsByte(style & kFontItalic), AsByte(style & kFontUnderline), 0, 0, 0,
                           0, 0, 0, face != 0 && *face != 0 ? face : 0);
        if (font == 0) {
            TRACE_TEXT(GetLastError(), 0);
            font = GetStockObject(ANSI_VAR_FONT);
        }
        break;
    }
    font = SelectObject(port->dc, font);
    TRACE_IF_TEXT(font == 0, GetLastError(), 0);
    if (!port->ownFont) {
        font = 0;
        port->ownFont = 1;
    }
    StringCopySafe(port->fontFace, face != 0 ? face : "", sizeof(port->fontFace));
    port->fontId = fontId;
    port->fontSize = size;
    port->fontStyle = style;
    port->textAlign = align;
    THROW_IF_AS(GetTextMetricsA(port->dc, &tm) == 0, GetLastError(), kATErrNoMemory);
    port->text.ascent = tm.tmAscent;
    port->text.descent = tm.tmDescent;
    port->text.leading = tm.tmExternalLeading;
    port->text.height = tm.tmHeight;
    port->text.maxWidth = tm.tmMaxCharWidth;
done:
    if (font != 0)
        DeleteObject(font);
    return err;
}

// FUNCTION: EVNOVA 0x0050f601
int32_t DT_SetTextColor(ITImage *image, const ITColor *fore)
{
    ITPort *port;
    int32_t err;

    port = _DT_ContextGetContext(image);
    err = 0;
    ASSERT(port != 0);
    ASSERT(fore != 0);

    ASSERT_STATE(gDT_Open);

    ASSERT_STATE(port->dc != 0);
    THROW_IF_AS(SetTextColor(port->dc, DT_2SysColor(fore)) == CLR_INVALID, GetLastError(), kATErrNoMemory);
done:
    return err;
}

/* makes the font again when the size changes, minus its FACE */
// FUNCTION: EVNOVA 0x0050f63c
int32_t DT_SetTextSize(ITImage *image, int32_t size)
{
    ITPort *port;
    int32_t err;
    unsigned char changed;
    int32_t font;
    ULong style;
    int32_t align;

    port = _DT_ContextGetContext(image);
    err = 0;
    changed = 0;
    ASSERT(port != 0);

    ASSERT_STATE(gDT_Open);

    ASSERT_STATE(port->dc != 0);
    if (size != port->fontSize)
        changed = 1;
    font = port->fontId;
    style = port->fontStyle;
    align = port->textAlign;
    if (changed)
        err = DT_SetTextAttributes(image, 0, 0, font, size, style, align);
    return err;
}

// FUNCTION: EVNOVA 0x0050f681
int32_t DT_GetTextInfo(ITImage *image, ITTextInfo *info)
{
    ITPort *port;
    int32_t err;

    port = _DT_ContextGetContext(image);
    err = 0;
    ASSERT(port != 0);
    ASSERT(info != 0);

    ASSERT_STATE(gDT_Open);

    ASSERT_STATE(port->dc != 0);
    FTMemoryCopy(info, &port->text, sizeof(*info));
    return err;
}

/* in logical units, as every clip here; everything when the port has none; NULL on failure */
// FUNCTION: EVNOVA 0x0050f6a4
void *DT_GetClipRegion(ITImage *image)
{
    ITPort *port;
    int32_t err;
    void *region;
    RECT box;
    ITRect device;
    ITRect logical;

    port = _DT_ContextGetContext(image);
    err = 0;
    region = 0;
    ASSERT(port != 0);

    ASSERT_STATE(gDT_Open);

    ASSERT_STATE(port->dc != 0);

    THROW_IF((region = DT_RegionCreate()) == 0, kATErrNoMemory);
    switch (GetClipRgn(port->dc, region)) {
    case 1:
        GetRgnBox(region, &box);
        CopySys2DT_Rect(&device, &box);
        DPtoLP(port->dc, (POINT *)&box, 2);
        CopySys2DT_Rect(&logical, &box);
        if (DT_IsRectEqual(&device, &logical) == 0)
            THROW_ERR(DT_RegionScale(region, &logical, &device));
        break;
    case 0:
        THROW_IF_AS(SetRectRgn(region, kMinLong, kMinLong, kMaxLong, kMaxLong) == 0, GetLastError(),
                    kATErrNoMemory);
        break;
    case -1:
        THROW_AS(GetLastError(), kATErrNoMemory);
        break;
    default:
        THROW(kDTErrInternal);
        break;
    }
done:
    if (err != 0 && region != 0) {
        DT_RegionDispose(region);
        region = 0;
    }
    return region;
}

// FUNCTION: EVNOVA 0x0050f7ae
int32_t DT_AddClipRegion(ITImage *image, void *region)
{
    ITPort *port;
    int32_t err;
    void *copy;
    RECT box;
    ITRect logical;
    ITRect device;

    port = _DT_ContextGetContext(image);
    err = 0;
    copy = 0;
    ASSERT(port != 0);
    ASSERT(region != 0);
    ASSERT_STATE(gDT_Open);
    ASSERT_STATE(port->dc != 0);
    GetRgnBox(region, &box);
    CopySys2DT_Rect(&logical, &box);
    LPtoDP(port->dc, (POINT *)&box, 2);
    CopySys2DT_Rect(&device, &box);
    if (DT_IsRectEqual(&logical, &device) == 0) {
        THROW_IF((copy = DT_RegionClone(region)) == 0, kATErrNoMemory);
        THROW_ERR(DT_RegionScale(copy, &device, &logical));
        THROW_IF_AS(ExtSelectClipRgn(port->dc, copy, RGN_AND) == 0, GetLastError(), kATErrNoMemory);
    } else
        THROW_IF_AS(ExtSelectClipRgn(port->dc, region, RGN_AND) == 0, GetLastError(), kATErrNoMemory);
done:
    if (copy != 0)
        DT_RegionDispose(copy);
    return err;
}

// FUNCTION: EVNOVA 0x0050f892
int32_t DT_AddClipRect(ITImage *image, const ITRect *r)
{
    ITPort *port;
    int32_t err;
    void *region;

    port = _DT_ContextGetContext(image);
    err = 0;
    region = 0;
    ASSERT(port != 0);
    ASSERT(r != 0);
    ASSERT_STATE(gDT_Open);
    ASSERT_STATE(port->dc != 0);
    THROW_IF((region = DT_RegionCreate()) == 0, kATErrNoMemory);
    DT_SetRegionRect(region, r);
    THROW_ERR(DT_AddClipRegion(image, region));
done:
    if (region != 0)
        DT_RegionDispose(region);
    return err;
}

// FUNCTION: EVNOVA 0x0050f8e4
int32_t DT_SetClipRegion(ITImage *image, void *region)
{
    ITPort *port;
    int32_t err;
    void *copy;
    RECT box;
    ITRect logical;
    ITRect device;

    port = _DT_ContextGetContext(image);
    err = 0;
    copy = 0;
    ASSERT(port != 0);
    ASSERT(region != 0);

    ASSERT_STATE(gDT_Open);

    ASSERT_STATE(port->dc != 0);
    GetRgnBox(region, &box);
    CopySys2DT_Rect(&logical, &box);
    LPtoDP(port->dc, (POINT *)&box, 2);
    CopySys2DT_Rect(&device, &box);
    if (DT_IsRectEqual(&logical, &device) == 0) {
        THROW_IF((copy = DT_RegionClone(region)) == 0, kATErrNoMemory);
        THROW_ERR(DT_RegionScale(copy, &device, &logical));
        THROW_IF_AS(SelectClipRgn(port->dc, copy) == 0, GetLastError(), kATErrNoMemory);
    } else
        THROW_IF_AS(SelectClipRgn(port->dc, region) == 0, GetLastError(), kATErrNoMemory);
done:
    if (copy != 0)
        DT_RegionDispose(copy);
    return err;
}

// FUNCTION: EVNOVA 0x0050f9c4
int32_t DT_SetClipRect(ITImage *image, const ITRect *r)
{
    ITPort *port;
    int32_t err;
    void *region;
    ITRect device;
    DTSysRect box;

    port = _DT_ContextGetContext(image);
    err = 0;
    region = 0;
    ASSERT(port != 0);
    ASSERT(r != 0);

    ASSERT_STATE(gDT_Open);

    ASSERT_STATE(port->dc != 0);
    CopyDT_2SysRect(&box, r);
    LPtoDP(port->dc, (POINT *)&box, 2);
    CopySys2DT_Rect(&device, &box);
    r = &device;
    THROW_IF((region = DT_RegionCreate()) == 0, kATErrNoMemory);
    DT_SetRegionRect(region, r);
    THROW_IF_AS(SelectClipRgn(port->dc, region) == 0, GetLastError(), kATErrNoMemory);
done:
    if (region != 0)
        DT_RegionDispose(region);
    return err;
}

/* kATErrBadState for a port on no window */
// FUNCTION: EVNOVA 0x0050fa5d
int32_t DT_AddInvalidRect(ITImage *image, const ITRect *r)
{
    ITPort *port;
    int32_t err;
    DTSysRect box;

    port = _DT_ContextGetContext(image);
    err = 0;
    ASSERT(port != 0);
    ASSERT(r != 0);

    ASSERT_STATE(gDT_Open);

    ASSERT_STATE(port->dc != 0);

    THROW_IF(port->window == kNoWindow, kATErrBadState);
    if (IsWindowVisible(port->window) != 0) {
        CopyDT_2SysRect(&box, r);
        THROW_IF_AS(InvalidateRect(port->window, &box, 0) == 0, GetLastError(), kATErrNoMemory);
    }
done:
    return err;
}

// FUNCTION: EVNOVA 0x0050fac3
int32_t DT_AddValidRect(ITImage *image, const ITRect *r)
{
    ITPort *port;
    int32_t err;
    DTSysRect box;

    port = _DT_ContextGetContext(image);
    err = 0;
    ASSERT(port != 0);
    ASSERT(r != 0);

    ASSERT_STATE(gDT_Open);

    ASSERT_STATE(port->dc != 0);

    THROW_IF(port->window == kNoWindow, kATErrBadState);
    if (IsWindowVisible(port->window) != 0) {
        CopyDT_2SysRect(&box, r);
        THROW_IF_AS(ValidateRect(port->window, &box) == 0, GetLastError(), kATErrNoMemory);
    }
done:
    return err;
}

// FUNCTION: EVNOVA 0x0050fb26
int32_t DT_SetOrigin(ITImage *image, int32_t h, int32_t v, ITPoint *was)
{
    ITPort *port;
    int32_t err;
    DTSysPoint origin;

    port = _DT_ContextGetContext(image);
    err = 0;
    ASSERT(port != 0);

    ASSERT_STATE(gDT_Open);

    ASSERT_STATE(port->dc != 0);
    THROW_IF_AS(SetViewportOrgEx(port->dc, h, v, &origin) == 0, GetLastError(), kATErrNoMemory);
    if (was != 0)
        CopySys2DT_Point(was, &origin);
done:
    return err;
}

/* through the blitter when the port's image has pixels of its own, else as a DIB */
// FUNCTION: EVNOVA 0x0050fb7b
int32_t DT_DrawImage(ITImage *image, ITRect *dstRect, ITImage *src, void *mask,
                             const ITTransparent *trans, const ITRect *srcRect)
{
    ITPort *port;
    ITPixels *srcPixels;
    ITPixels *maskPixels;
    int32_t err;
    DTSysRect from;
    DTSysRect to;
    ITPixelInfo info;
    unsigned char rebuilt;
    unsigned char locked;
    unsigned char stored;

    port = _DT_ContextGetContext(image);
    srcPixels = _DT_ImageGetImage(src);
    maskPixels = _DT_ImageGetAlpha(mask);
    err = 0;
    locked = 0;
    stored = 0;
    ASSERT(port != 0);
    ASSERT(srcPixels != 0);

    ASSERT_STATE(gDT_Open);

    ASSERT_STATE(port->dc != 0);

    ASSERT_STATE(port->link.owner2 != srcPixels->link.owner2);

    ASSERT_STATE(maskPixels == 0 || DT_IsRectEqual(&srcPixels->bounds, &maskPixels->bounds));

    ASSERT_STATE(maskPixels == 0 || maskPixels->bytesPerPixel == 1);

    ASSERT_STATE(srcPixels->bytesPerPixel != 1 || trans == 0 || trans->mode != kTransparentKey
                 || trans->key.alpha < srcPixels->palette.count);

    THROW_ERR(_DT_ContextLock(port));
    stored = 1;
    THROW_ERR(DT_ImageLock(src, mask, &info, &rebuilt));
    locked = 1;
    if (port->link.owner2->pixelsSelf != 0) {
        THROW_ERR(DT_ImageCopy(port->link.owner2->pixelsSelf, dstRect, 0, src, mask, trans, srcRect));
    } else {
        CopyDT_2SysRect(&to, dstRect ? dstRect : &info.bounds);
        CopyDT_2SysRect(&from, srcRect ? srcRect : &info.bounds);
        THROW_ERR(DT_DrawDib(port->dc, &to, srcPixels->dib, maskPixels != 0 ? maskPixels->dib : 0, trans,
                             &from));
    }
done:
    if (locked)
        DT_ImageUnlock(src, mask);
    if (stored)
        _DT_ContextUnlock(port);
    return err;
}

/* clipped to `clip', or to the whole device; the tile is `srcRect' or the source's bounds */
// FUNCTION: EVNOVA 0x0050fd00
int32_t DT_DrawImageTile(ITImage *image, const ITRect *clip, const ITPoint *origin, ITImage *src,
                                 void *mask, const ITTransparent *trans, const ITRect *srcRect)
{
    ITPort *port;
    ITPixels *srcPixels;
    ITPixels *maskPixels;
    int32_t err;
    DTSysRect tile;
    DTSysRect area;
    ITPoint was;
    ITRect box;
    ITPixelInfo info;
    unsigned char rebuilt;
    unsigned char locked;
    unsigned char stored;
    unsigned char moved;
    int32_t col;
    int32_t col0;
    int32_t col1;
    int32_t row;
    int32_t row0;
    int32_t row1;
    void *saved;

    port = _DT_ContextGetContext(image);
    srcPixels = _DT_ImageGetImage(src);
    maskPixels = _DT_ImageGetAlpha(mask);
    err = 0;
    locked = 0;
    stored = 0;
    moved = 0;
    saved = 0;
    ASSERT(port != 0);
    ASSERT(srcPixels != 0);

    ASSERT_STATE(gDT_Open);

    ASSERT_STATE(port->dc != 0);

    ASSERT_STATE(maskPixels == 0 || DT_IsRectEqual(&srcPixels->bounds, &maskPixels->bounds));

    ASSERT_STATE(maskPixels == 0 || maskPixels->bytesPerPixel == 1);

    ASSERT_STATE(srcPixels->bytesPerPixel != 1 || trans == 0 || trans->mode != kTransparentKey
                 || trans->key.alpha < srcPixels->palette.count);
    THROW_ERR(_DT_ContextLock(port));
    stored = 1;
    THROW_ERR(DT_ImageLock(src, mask, &info, &rebuilt));
    locked = 1;
    if (clip != 0) {
        THROW_IF((saved = DT_GetClipRegion(image)) == 0, kATErrNoMemory);
        DT_GetRegionRect(&box, saved);
        THROW_ERR(DT_AddClipRect(image, clip));
        clip = DT_RectIntersect(&box, &box, clip);
    }
    if (origin != 0) {
        THROW_ERR(DT_SetOrigin(image, origin->h, origin->v, &was));
        moved = 1;
    }
    if (clip != 0)
        CopyDT_2SysRect(&area, clip);
    else
        SetRect(&area, 0, 0, GetDeviceCaps(port->dc, HORZRES), GetDeviceCaps(port->dc, VERTRES));
    CopyDT_2SysRect(&tile, srcRect ? srcRect : &info.bounds);
    if (area.left < 0)
        col0 = (area.left + 1) / (tile.right - tile.left) - 1;
    else
        col0 = area.left / (tile.right - tile.left);
    col1 = (area.right + tile.right - tile.left - 1) / (tile.right - tile.left);
    if (area.top < 0)
        row0 = (area.top + 1) / (tile.bottom - tile.top) - 1;
    else
        row0 = area.top / (tile.bottom - tile.top);
    row1 = (area.bottom + tile.bottom - tile.top - 1) / (tile.bottom - tile.top);
    area.top = row0 * tile.bottom; /* BUG: the tile's height is meant: wrong when srcRect does not begin at 0 */
    area.bottom = area.top + tile.bottom;
    for (row = row0; row < row1; row++) {
        area.left = col0 * tile.right;
        area.right = area.left + tile.right;
        for (col = col0; col < col1; col++) {
            THROW_ERR(DT_DrawDib(port->dc, &area, srcPixels->dib, maskPixels != 0 ? maskPixels->dib : 0, 0,
                                 &tile)); /* BUG: the transparency is not passed */
            area.left = area.right;
            area.right += tile.right;
        }
        area.top = area.bottom;
        area.bottom += tile.bottom;
    }
done:
    if (saved != 0) {
        DT_SetClipRegion(image, saved);
        DT_RegionDispose(saved);
    }
    if (locked)
        DT_ImageUnlock(src, 0); /* BUG: the mask stays locked */
    if (stored)
        _DT_ContextUnlock(port);
    if (moved)
        DT_SetOrigin(image, was.h, was.v, 0);
    return err;
}

// FUNCTION: EVNOVA 0x00510042
int32_t DT_SetPixel(ITImage *image, int32_t x, int32_t y, const ITColor *color)
{
    ITPort *port;
    int32_t err;
    unsigned char stored;

    port = _DT_ContextGetContext(image);
    err = 0;
    stored = 0;
    ASSERT(port != 0);
    ASSERT(color != 0);

    ASSERT_STATE(gDT_Open);

    ASSERT_STATE(port->dc != 0);

    THROW_ERR(_DT_ContextLock(port));
    stored = 1;
    THROW_IF_AS(!SetPixelV(port->dc, x, y, DT_2SysColor(color)), GetLastError(), kATErrNoMemory);
done:
    if (stored)
        _DT_ContextUnlock(port);
    return err;
}

int32_t DT_GetPenLocation(ITImage *image, ITPoint *where)
{
    ITPort *port;
    int32_t err;
    DTSysPoint pen;

    port = _DT_ContextGetContext(image);
    err = 0;
    ASSERT(port != 0);
    ASSERT(where != 0);
    ASSERT_STATE(gDT_Open);
    ASSERT_STATE(port->dc != 0);
    THROW_IF_AS(!GetCurrentPositionEx(port->dc, &pen), GetLastError(), kATErrNoMemory);
    CopySys2DT_Point(where, &pen);
done:
    return err;
}

// FUNCTION: EVNOVA 0x005100a4
int32_t DT_SetPenLocation(ITImage *image, int32_t x, int32_t y)
{
    ITPort *port;
    int32_t err;

    port = _DT_ContextGetContext(image);
    err = 0;
    ASSERT(port != 0);

    ASSERT_STATE(gDT_Open);

    ASSERT_STATE(port->dc != 0);
    THROW_IF_AS(!MoveToEx(port->dc, x, y, 0), GetLastError(), kATErrNoMemory);
done:
    return err;
}

/* a patterned pen strokes a widened path */
// FUNCTION: EVNOVA 0x005100d9
int32_t DT_DrawLineTo(ITImage *image, int32_t x, int32_t y)
{
    ITPort *port;
    int32_t err;
    unsigned char stored;
    int oldMode;

    port = _DT_ContextGetContext(image);
    err = 0;
    stored = 0;
    oldMode = 0;
    ASSERT(port != 0);

    ASSERT_STATE(gDT_Open);

    ASSERT_STATE(port->dc != 0);

    THROW_ERR(_DT_ContextLock(port));
    stored = 1;
    THROW_IF_AS((oldMode = SetBkMode(port->dc, TRANSPARENT)) == 0, GetLastError(), kATErrNoMemory);
    if (port->penPattern != 0)
        THROW_IF_AS(!BeginPath(port->dc), GetLastError(), kATErrNoMemory);
    THROW_IF_AS(!LineTo(port->dc, x, y), GetLastError(), kATErrNoMemory);
    if (port->penPattern != 0) {
        THROW_IF_AS(!EndPath(port->dc), GetLastError(), kATErrNoMemory);
        THROW_IF_AS(!WidenPath(port->dc), GetLastError(), kATErrNoMemory);
        THROW_IF_AS(!FillPath(port->dc), GetLastError(), kATErrNoMemory);
    }
done:
    if (stored)
        _DT_ContextUnlock(port);
    /* BUG: comes back here when it fails, for ever */
    if (oldMode != 0)
        THROW_IF_AS(!SetBkMode(port->dc, oldMode), GetLastError(), kATErrNoMemory);
    return err;
}

/* the pen runs on the inside of the edges */
// FUNCTION: EVNOVA 0x005101a6
int32_t DT_FrameRect(ITImage *image, const ITRect *r)
{
    ITPort *port;
    int32_t err;
    unsigned char stored;
    int oldMode;
    unsigned short size;

    port = _DT_ContextGetContext(image);
    err = 0;
    stored = 0;
    oldMode = 0;
    ASSERT(port != 0);
    ASSERT(r != 0);

    ASSERT_STATE(gDT_Open);

    ASSERT_STATE(port->dc != 0);

    THROW_ERR(_DT_ContextLock(port));
    stored = 1;
    size = port->penWidth ? port->penWidth : 1;
    THROW_IF_AS((oldMode = SetBkMode(port->dc, TRANSPARENT)) == 0, GetLastError(), kATErrNoMemory);
    THROW_IF_AS(!MoveToEx(port->dc, r->left + size / 2, r->top + size / 2, 0), GetLastError(),
                kATErrNoMemory);
    THROW_IF_AS(!LineTo(port->dc, r->right - (size + 1) / 2, r->top + size / 2), GetLastError(),
                kATErrNoMemory);
    THROW_IF_AS(!LineTo(port->dc, r->right - (size + 1) / 2, r->bottom - (size + 1) / 2), GetLastError(),
                kATErrNoMemory);
    THROW_IF_AS(!LineTo(port->dc, r->left + size / 2, r->bottom - (size + 1) / 2), GetLastError(),
                kATErrNoMemory);
    THROW_IF_AS(!LineTo(port->dc, r->left + size / 2, r->top + size / 2), GetLastError(), kATErrNoMemory);
done:
    if (stored)
        _DT_ContextUnlock(port);
    /* BUG: as in DT_DrawLineTo */
    if (oldMode != 0)
        THROW_IF_AS(!SetBkMode(port->dc, oldMode), GetLastError(), kATErrNoMemory);
    return err;
}

// FUNCTION: EVNOVA 0x00510302
int32_t DT_PaintRect(ITImage *image, const ITRect *r)
{
    ITPort *port;
    int32_t err;
    unsigned char stored;
    DTSysRect box;

    port = _DT_ContextGetContext(image);
    err = 0;
    stored = 0;
    ASSERT(port != 0);
    ASSERT(r != 0);

    ASSERT_STATE(gDT_Open);

    ASSERT_STATE(port->dc != 0);

    THROW_ERR(_DT_ContextLock(port));
    stored = 1;
    THROW_IF_AS(!FillRect(port->dc, CopyDT_2SysRect(&box, r), GetCurrentObject(port->dc, OBJ_BRUSH)),
                GetLastError(), kATErrNoMemory);
done:
    if (stored)
        _DT_ContextUnlock(port);
    return err;
}

// FUNCTION: EVNOVA 0x00510374
int32_t DT_EraseRect(ITImage *image, const ITRect *r)
{
    ITPort *port;
    int32_t err;
    unsigned char stored;
    HBRUSH brush;
    ULong color;
    DTSysRect box;

    port = _DT_ContextGetContext(image);
    err = 0;
    stored = 0;
    brush = 0;
    ASSERT(port != 0);
    ASSERT(r != 0);

    ASSERT_STATE(gDT_Open);

    ASSERT_STATE(port->dc != 0);

    THROW_ERR(_DT_ContextLock(port));
    stored = 1;
    THROW_IF_AS((color = GetBkColor(port->dc)) == CLR_INVALID, GetLastError(), kATErrNoMemory);
    switch (color) {
    case kBlack:
        brush = GetStockObject(BLACK_BRUSH);
        break;
    case kGray7f:
    case kGray80:
        brush = GetStockObject(GRAY_BRUSH);
        break;
    case kWhite:
        brush = GetStockObject(WHITE_BRUSH);
        break;
    default:
        THROW_IF_AS((brush = CreateSolidBrush(color)) == 0, GetLastError(), kATErrNoMemory);
        break;
    }
    THROW_IF_AS(FillRect(port->dc, CopyDT_2SysRect(&box, r), brush) == 0, GetLastError(),
                kATErrNoMemory);
done:
    if (brush != 0)
        DeleteObject(brush);
    if (stored)
        _DT_ContextUnlock(port);
    return err;
}

/* what is translucent goes through a copy of the ground */
int32_t DT_BlendRect(ITImage *image, const ITRect *r, const ITColor *color)
{
    ITPort *port;
    int32_t err;
    unsigned char stored;
    ITDib *dib;
    HDC memDC;
    HBITMAP bitmap;
    HGDIOBJ saved;
    HBRUSH brush;
    HDC dc;
    DTSysColor sysColor;
    DTSysRect box;
    RECT bounds;
    ITImageBlock block;
    int32_t width;
    int32_t height;
    int32_t depth;

    port = _DT_ContextGetContext(image);
    err = 0;
    stored = 0;
    dib = 0;
    memDC = 0;
    bitmap = 0;
    saved = 0;
    brush = 0;
    ASSERT(port != 0);
    ASSERT(r != 0);
    ASSERT(color != 0);
    ASSERT_STATE(gDT_Open);
    ASSERT_STATE(port->dc != 0);
    CopyDT_2SysColor(&sysColor, color);
    CopyDT_2SysRect(&box, r);
    if (color->alpha == 0 || DT_IsRectEmpty(r)) {
        goto done;
    } else if (color->alpha == 0xff) { /* BUG: goes on and blends as well */
        switch (sysColor) {
        case kBlack:
            brush = GetStockObject(BLACK_BRUSH);
            break;
        case kGray7f:
        case kGray80:
            brush = GetStockObject(GRAY_BRUSH);
            break;
        case kWhite:
            brush = GetStockObject(WHITE_BRUSH);
            break;
        default:
            THROW_IF_AS((brush = CreateSolidBrush(sysColor)) == 0, GetLastError(), kATErrNoMemory);
            break;
        }
        THROW_IF_AS(FillRect(port->dc, &box, brush) == 0, GetLastError(), kATErrNoMemory);
    }

    THROW_ERR(_DT_ContextLock(port));
    stored = 1;
    height = box.bottom - box.top;
    width = box.right - box.left;
    dc = port->dc;
    SetRect(&bounds, 0, 0, width, height);
    depth = GetDeviceCaps(dc, BITSPIXEL);
    if (depth < 16)
        depth = 16;
    THROW_IF_AS((memDC = CreateCompatibleDC(dc)) == 0, GetLastError(), kATErrNoMemory);
    THROW_IF_AS((bitmap = CreateBitmap(width, height, 1, depth, 0)) == 0, GetLastError(), kATErrNoMemory);
    saved = SelectObject(memDC, bitmap);
    THROW_IF_AS(GdiFlush() == 0, GetLastError(), kDTErrInternal);
    /* BUG: goes to box.left, box.top of a bitmap no larger than the box */
    THROW_IF_AS(BitBlt(memDC, box.left, box.top, width, height, dc, box.left, box.top, SRCCOPY) == 0,
                GetLastError(), kDTErrInternal);
    SelectObject(memDC, saved);
    saved = 0;
    THROW_IF((dib = DT_CreateMacPixMap(0, &box, depth, 0, 0)) == 0, kATErrNoMemory);
    THROW_IF_AS(GetDIBits(memDC, bitmap, 0, height, dib->bits, (BITMAPINFO *)&dib->header, DIB_RGB_COLORS) == 0,
                GetLastError(), kDTErrInternal);
    DeleteObject(bitmap);
    bitmap = 0;
    DeleteDC(memDC);
    memDC = 0;
    /* BUG: r is a place in the port, the copy begins at 0, 0 */
    THROW_ERR(DT_ImageBlend(_DT_StuffMacPixMap(dib, &block), r, color));
    THROW_ERR(DT_DrawDib(dc, &box, dib, 0, 0, &bounds));
done:
    if (brush != 0)
        DeleteObject(brush);
    if (dib != 0)
        DT_DisposeMacPixMap(dib);
    if (saved != 0)
        SelectObject(memDC, saved);
    if (bitmap != 0)
        DeleteObject(bitmap);
    if (bitmap != 0) /* BUG: means memDC */
        DeleteDC(memDC);
    if (stored)
        _DT_ContextUnlock(port);
    return err;
}

// FUNCTION: EVNOVA 0x0051044d
int32_t DT_InvertRect(ITImage *image, const ITRect *r)
{
    ITPort *port;
    int32_t err;
    unsigned char stored;
    DTSysRect box;

    port = _DT_ContextGetContext(image);
    err = 0;
    stored = 0;
    ASSERT(port != 0);
    ASSERT(r != 0);

    ASSERT_STATE(gDT_Open);

    ASSERT_STATE(port->dc != 0);

    THROW_ERR(_DT_ContextLock(port));
    stored = 1;
    THROW_IF_AS(!InvertRect(port->dc, CopyDT_2SysRect(&box, r)), GetLastError(), kATErrNoMemory);
done:
    if (stored)
        _DT_ContextUnlock(port);
    return err;
}

/* text drawn from here to the End has a selection's colours; `erase' lays its ground first */
int32_t DT_HiliteRectBegin(ITImage *image, const ITRect *r, unsigned char erase)
{
    ITPort *port;
    int32_t err;
    unsigned char stored;
    DTSysRect box;

    port = _DT_ContextGetContext(image);
    err = 0;
    stored = 0;
    ASSERT(port != 0);
    ASSERT(r != 0);
    ASSERT_STATE(gDT_Open);
    ASSERT_STATE(port->dc != 0);
    ASSERT_STATE(!port->hiliteOpen);
    THROW_ERR(_DT_ContextLock(port));
    stored = 1;
    /* BUG: the two change places, and the End sets them crossed */
    THROW_IF_AS((port->foreColor = SetBkColor(port->dc, GetSysColor(COLOR_HIGHLIGHT))) == CLR_INVALID,
                GetLastError(), kATErrNoMemory);
    THROW_IF_AS((port->backColor = SetTextColor(port->dc, GetSysColor(COLOR_HIGHLIGHTTEXT))) == CLR_INVALID,
                GetLastError(), kATErrNoMemory);
    if (erase)
        THROW_IF_AS(FillRect(port->dc, CopyDT_2SysRect(&box, r), (HBRUSH)(COLOR_HIGHLIGHT + 1)) == 0,
                    GetLastError(), kATErrNoMemory);
    port->hiliteOpen = 1;
done:
    if (stored)
        _DT_ContextUnlock(port);
    return err;
}

int32_t DT_HiliteRectEnd(ITImage *image, const ITRect *r)
{
    ITPort *port;
    int32_t err;
    unsigned char stored;

    port = _DT_ContextGetContext(image);
    err = 0;
    stored = 0;
    ASSERT(port != 0);
    ASSERT(r != 0);
    ASSERT_STATE(gDT_Open);
    ASSERT_STATE(port->dc != 0);
    ASSERT_STATE(port->hiliteOpen);
    THROW_ERR(_DT_ContextLock(port));
    stored = 1;
    port->hiliteOpen = 0;
    THROW_IF_AS(SetBkColor(port->dc, port->backColor) == CLR_INVALID, GetLastError(), kATErrNoMemory);
    THROW_IF_AS(SetTextColor(port->dc, port->foreColor) == CLR_INVALID, GetLastError(), kATErrNoMemory);
done:
    if (stored)
        _DT_ContextUnlock(port);
    return err;
}

int32_t DT_HiliteRegionBegin(ITImage *image, void *region, unsigned char erase)
{
    ITPort *port;
    int32_t err;
    unsigned char stored;

    port = _DT_ContextGetContext(image);
    err = 0;
    stored = 0;
    ASSERT(port != 0);
    ASSERT(region != 0);
    ASSERT_STATE(gDT_Open);
    ASSERT_STATE(port->dc != 0);
    ASSERT_STATE(!port->hiliteOpen);
    THROW_ERR(_DT_ContextLock(port));
    stored = 1;
    /* BUG: the two change places, and the End sets them crossed */
    THROW_IF_AS((port->foreColor = SetBkColor(port->dc, GetSysColor(COLOR_HIGHLIGHT))) == CLR_INVALID,
                GetLastError(), kATErrNoMemory);
    THROW_IF_AS((port->backColor = SetTextColor(port->dc, GetSysColor(COLOR_HIGHLIGHTTEXT))) == CLR_INVALID,
                GetLastError(), kATErrNoMemory);
    if (erase)
        THROW_IF_AS(FillRgn(port->dc, region, (HBRUSH)(COLOR_HIGHLIGHT + 1)) == 0,
                    GetLastError(), kATErrNoMemory);
    port->hiliteOpen = 1;
done:
    if (stored)
        _DT_ContextUnlock(port);
    return err;
}

int32_t DT_HiliteRegionEnd(ITImage *image, void *region)
{
    ITPort *port;
    int32_t err;
    unsigned char stored;

    port = _DT_ContextGetContext(image);
    err = 0;
    stored = 0;
    ASSERT(port != 0);
    ASSERT(region != 0);
    ASSERT_STATE(gDT_Open);
    ASSERT_STATE(port->dc != 0);
    ASSERT_STATE(port->hiliteOpen);
    THROW_ERR(_DT_ContextLock(port));
    stored = 1;
    port->hiliteOpen = 0;
    THROW_IF_AS(SetBkColor(port->dc, port->backColor) == CLR_INVALID, GetLastError(), kATErrNoMemory);
    THROW_IF_AS(SetTextColor(port->dc, port->foreColor) == CLR_INVALID, GetLastError(), kATErrNoMemory);
done:
    if (stored)
        _DT_ContextUnlock(port);
    return err;
}

/* what is drawn from here to DT_DefineRegionEnd makes the region */
int32_t DT_DefineRegionBegin(ITImage *image, void *region)
{
    ITPort *port;
    int32_t err;
    unsigned char stored;

    port = _DT_ContextGetContext(image);
    err = 0;
    stored = 0;
    ASSERT(port != 0);
    ASSERT(region != 0);
    ASSERT_STATE(gDT_Open);
    ASSERT_STATE(port->dc != 0);
    ASSERT_STATE(!port->regionOpen);
    THROW_ERR(_DT_ContextLock(port));
    stored = 1;
    THROW_IF_AS(SetRectRgn(region, 0, 0, 0, 0) == 0, GetLastError(), kATErrNoMemory);
    THROW_IF_AS(BeginPath(port->dc) == 0, GetLastError(), kATErrNoMemory);
    port->regionOpen = 1;
done:
    if (stored)
        _DT_ContextUnlock(port);
    return err;
}

int32_t DT_DefineRegionEnd(ITImage *image, void *region)
{
    ITPort *port;
    int32_t err;
    unsigned char stored;
    HRGN path;

    port = _DT_ContextGetContext(image);
    err = 0;
    stored = 0;
    path = 0;
    ASSERT(port != 0);
    ASSERT(region != 0);
    ASSERT_STATE(gDT_Open);
    ASSERT_STATE(port->dc != 0);
    ASSERT_STATE(port->regionOpen);
    THROW_ERR(_DT_ContextLock(port));
    stored = 1;
    port->regionOpen = 0;
    THROW_IF_AS(EndPath(port->dc) == 0, GetLastError(), kATErrNoMemory);
    THROW_IF_AS((path = PathToRegion(port->dc)) == 0, GetLastError(), kATErrNoMemory);
    THROW_IF_AS(CombineRgn(region, path, path, RGN_COPY) == 0, GetLastError(), kATErrNoMemory);
done:
    if (path != 0)
        DT_RegionDispose(path);
    if (stored)
        _DT_ContextUnlock(port);
    return err;
}

/* 0 on failure */
// FUNCTION: EVNOVA 0x005104b3
int32_t DT_GetTextWidth(ITImage *image, const char *text, ULong length)
{
    ITPort *port;
    int32_t err;
    SIZE size;
    int32_t width;

    port = _DT_ContextGetContext(image);
    err = 0;
    width = 0;
    ASSERT(port != 0);

    ASSERT(length == 0 || text != 0);

    ASSERT_STATE(gDT_Open);

    ASSERT_STATE(port->dc != 0);
    THROW_IF_AS(!GetTextExtentPoint32A(port->dc, text, length, &size), GetLastError(), kATErrNoMemory);
    width = size.cx;
done:
    return width;
}

// FUNCTION: EVNOVA 0x005104f9
int32_t DT_DrawText(ITImage *image, const char *text, int32_t length)
{
    ITPort *port;
    int32_t err;
    unsigned char stored;
    DTSysPoint pen;
    ITPoint where;

    port = _DT_ContextGetContext(image);
    err = 0;
    stored = 0;
    ASSERT(port != 0);
    ASSERT(length == 0 || text != 0);
    ASSERT_STATE(gDT_Open);
    ASSERT_STATE(port->dc != 0);
    THROW_ERR(_DT_ContextLock(port));
    stored = 1;
    THROW_IF_AS(!GetCurrentPositionEx(port->dc, &pen), GetLastError(), kATErrNoMemory);
    where.h = pen.x;
    where.v = pen.y;
    THROW_ERR(DT_DrawTextAt(image, where.h, where.v, text, length));
done:
    if (stored)
        _DT_ContextUnlock(port);
    return err;
}

/* leaves the background alone */
// FUNCTION: EVNOVA 0x00510579
int32_t DT_DrawTextAt(ITImage *image, int32_t x, int32_t y, const char *text, ULong length)
{
    ITPort *port;
    int32_t err;
    unsigned char stored;
    int oldMode;

    port = _DT_ContextGetContext(image);
    err = 0;
    stored = 0;
    ASSERT(port != 0);

    ASSERT(length == 0 || text != 0);

    ASSERT_STATE(gDT_Open);

    ASSERT_STATE(port->dc != 0);

    THROW_ERR(_DT_ContextLock(port));
    stored = 1;
    THROW_IF_AS((oldMode = SetBkMode(port->dc, TRANSPARENT)) == 0, GetLastError(), kATErrNoMemory);
    THROW_IF_AS(!MoveToEx(port->dc, x, y, 0), GetLastError(), kATErrNoMemory);
    THROW_IF_AS(!TextOutA(port->dc, x, y, text, length), GetLastError(), kATErrNoMemory);
done:
    if (stored)
        _DT_ContextUnlock(port);
    /* BUG: oldMode is read uninitialised when the port lock fails; a failed restore unlocks
       the port again and retries for as long as it fails */
    if (oldMode != 0)
        THROW_IF_AS(!SetBkMode(port->dc, oldMode), GetLastError(), kATErrNoMemory);
    return err;
}
