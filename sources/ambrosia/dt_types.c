/* points, rectangles, colours and regions, the library's own and the system's */

#include "burgertypes.h"
#include "burgerplat.h"
#include "burger.h"
#include "ambrosia.h"
#include "drawtool.h"
#include "win32.h"

#define kGdiMaxExtent       32000
#define kGdiNearOrigin      8000

// FUNCTION: EVNOVA 0x00519cf0
ITColor DT_GetColorARGB(ULong argb)
{
    int32_t err;
    ITColor color;

    err = 0;
    color.alpha = (argb >> 24) & 0xff;
    color.red = (argb >> 16) & 0xff;
    color.green = (argb >> 8) & 0xff;
    color.blue = argb & 0xff;
    return color;
}

// FUNCTION: EVNOVA 0x00519d30
ITRect *DT_SetRect(ITRect *r, int32_t left, int32_t top, int32_t right, int32_t bottom)
{
    int32_t err;

    err = 0;
    ASSERT(r != 0);
    r->left = left;
    r->top = top;
    r->right = right;
    r->bottom = bottom;
    return r;
}

// FUNCTION: EVNOVA 0x00519d58
unsigned char DT_IsPointInRect(const ITPoint *pt, const ITRect *r)
{
    int32_t err;
    unsigned char inside;

    err = 0;
    inside = 0;
    ASSERT(pt != 0);
    ASSERT(r != 0);
    if (pt->h >= r->left && pt->v >= r->top && pt->h < r->right && pt->v < r->bottom)
        inside = 1;
    return inside;
}

/* empty: turned inside out, or a single point */
// FUNCTION: EVNOVA 0x00519d83
unsigned char DT_IsRectReallyEmpty(const ITRect *r)
{
    unsigned char none;
    int32_t err;

    err = 0;
    none = 0;
    ASSERT(r != 0);
    if (r->right < r->left || r->bottom < r->top ||
        (r->left == r->right && r->top == r->bottom))
        none = 1;
    return none;
}

// FUNCTION: EVNOVA 0x00519daf
unsigned char DT_IsRectEmpty(const ITRect *r)
{
    unsigned char empty;
    int32_t err;

    err = 0;
    empty = 0;
    ASSERT(r != 0);
    if (r->left >= r->right || r->top >= r->bottom)
        empty = 1;
    return empty;
}

// FUNCTION: EVNOVA 0x00519dcd
unsigned char DT_IsRectEqual(const ITRect *a, const ITRect *b)
{
    int32_t err;
    unsigned char equal;

    err = 0;
    equal = 0;
    ASSERT(a != 0);
    ASSERT(b != 0);
    if (a->left == b->left && a->top == b->top && a->right == b->right &&
        a->bottom == b->bottom)
        equal = 1;
    return equal;
}

// FUNCTION: EVNOVA 0x00519e00
ITRect *DT_RectOffset(ITRect *r, int32_t dh, int32_t dv)
{
    int32_t err;

    err = 0;
    ASSERT(r != 0);
    r->left += dh;
    r->top += dv;
    r->right += dh;
    r->bottom += dv;
    return r;
}

// FUNCTION: EVNOVA 0x00519e22
ITRect *DT_RectInset(ITRect *r, int32_t dh, int32_t dv)
{
    int32_t err;

    err = 0;
    ASSERT(r != 0);
    r->left += dh;
    r->top += dv;
    r->right -= dh;
    r->bottom -= dv;
    return r;
}

/* centred in `bounds' as if its origin were at 0 */
// FUNCTION: EVNOVA 0x00519e44
ITRect *DT_RectCenter(ITRect *r, const ITRect *size, const ITRect *bounds)
{
    int32_t width;
    int32_t height;
    int32_t err;

    err = 0;
    ASSERT(r != 0);
    ASSERT(size != 0);
    ASSERT(bounds != 0);
    width = size->right - size->left;
    height = size->bottom - size->top;
    r->right = width + (r->left = (bounds->right - bounds->left) / 2 - width / 2);
    r->bottom = height + (r->top = (bounds->bottom - bounds->top) / 2 - height / 2);
    return r;
}

/* SectRect, less the empty test */
// FUNCTION: EVNOVA 0x00519eb6
ITRect *DT_RectIntersect(ITRect *r, const ITRect *a, const ITRect *b)
{
    int32_t err;

    err = 0;
    ASSERT(r != 0);
    ASSERT(a != 0);
    ASSERT(b != 0);
    r->left = MAX(a->left, b->left);
    r->top = MAX(a->top, b->top);
    r->right = MIN(a->right, b->right);
    r->bottom = MIN(a->bottom, b->bottom);
    return r;
}

/* a bevel's light and dark shades of one component */
#define LIGHTER(c)  ((c) <= 0xa0 ? (c) + 0x40 : (c) <= 0xa0 ? (c) + (0xff - (c)) / 2 : 0xff) /* BUG: the middle arm never runs */
#define DARKER(c)   ((c) >= 0x60 ? (c) - 0x30 : (c) >= 0x30 ? (c) / 2 : 0)

// FUNCTION: EVNOVA 0x00519f06
ITColor *DT_ColorLighten(ITColor *color)
{
    int32_t err;

    err = 0;
    ASSERT(color != 0);
    color->red = LIGHTER(color->red);
    color->green = LIGHTER(color->green);
    color->blue = LIGHTER(color->blue);
    return color;
}

// FUNCTION: EVNOVA 0x00519fb1
ITColor *DT_ColorDarken(ITColor *color)
{
    int32_t err;

    err = 0;
    ASSERT(color != 0);
    color->red = DARKER(color->red);
    color->green = DARKER(color->green);
    color->blue = DARKER(color->blue);
    return color;
}

// FUNCTION: EVNOVA 0x0051a038
void *DT_RegionCreate(void)
{
    void *region;
    int32_t err;

    err = 0;
    region = 0;
    THROW_IF_AS((region = CreateRectRgn(0, 0, 0, 0)) == 0, GetLastError(), kATErrNoMemory);
done:
    return region;
}

// FUNCTION: EVNOVA 0x0051a064
void *DT_RegionClone(void *region)
{
    void *copy;
    int32_t err;

    err = 0;
    copy = 0;
    ASSERT(region != 0);
    THROW_IF_AS((copy = CreateRectRgn(0, 0, 0, 0)) == 0, GetLastError(), kATErrNoMemory);
    CombineRgn(copy, region, 0, RGN_COPY);
done:
    return copy;
}

// FUNCTION: EVNOVA 0x0051a0a1
void DT_RegionDispose(void *region)
{
    int32_t err;

    err = 0;
    ASSERT(region != 0);
    DeleteObject(region);
}

// FUNCTION: EVNOVA 0x0051a0b0
ITRect *DT_GetRegionRect(ITRect *box, void *region)
{
    int32_t err;

    err = 0;
    ASSERT(region != 0);
    ASSERT(box != 0);
    GetRgnBox(region, (RECT *)box);
    return box;
}

// FUNCTION: EVNOVA 0x0051a0c8
int32_t DT_SetRegionRect(void *region, const ITRect *r)
{
    int32_t err;
    RECT box;

    err = 0;
    ASSERT(region != 0);
    ASSERT(r != 0);
    CopyDT_2SysRect(&box, r);
    THROW_IF_AS(SetRectRgn(region, box.left, box.top, box.right, box.bottom) == 0, GetLastError(),
                kATErrNoMemory);
done:
    return err;
}

int32_t DT_RegionUnion(void *region, void *a, void *b)
{
    int32_t err;

    err = 0;
    ASSERT(region != 0);
    ASSERT(a != 0);
    ASSERT(b != 0);
    THROW_IF_AS(CombineRgn(region, a, b, RGN_OR) == 0, GetLastError(), kATErrNoMemory);
done:
    return err;
}

// FUNCTION: EVNOVA 0x0051a110
int32_t DT_RegionScale(void *region, const ITRect *from, const ITRect *to)
{
    void *rebuilt;
    int32_t err;
    RGNDATA *data;
    ULong size;
    ULong i;
    ULong fromW;
    ULong fromH;
    ULong toH;
    ULong toW;
    ULong dx;
    ULong dy;
    RECT *r;

    err = 0;
    rebuilt = 0;
    data = 0;
    ASSERT(region != 0);
    ASSERT(from != 0);
    ASSERT(to != 0);
    fromW = from->right - from->left;
    fromH = from->bottom - from->top;
    toW = to->right - to->left;
    toH = to->bottom - to->top;
    dx = to->left - from->left;
    dy = to->top - from->top;
    if (fromW == toW && fromH == toH) {
        OffsetRgn(region, dx, dy);
    } else {
        THROW_IF_AS((size = GetRegionData(region, 0, 0)) == 0, GetLastError(), kATErrNoMemory);
        THROW_IF((data = MemoryAllocate(size)) == 0, kATErrNoMemory);
        THROW_IF_AS(GetRegionData(region, size, data) == 0, GetLastError(), kATErrNoMemory);
        /* the bounds, and the rectangles behind them; BUG: scales the wrong way round, by from / to */
        for (i = 0, r = &data->rdh.rcBound; i < data->rdh.nCount + 1; i++, r++) {
            r->left = r->left * fromW / toW + dx;
            r->top = r->top * fromH / toH + dy;
            r->right = r->right * fromW / toW + dx;
            r->bottom = r->bottom * fromH / toH + dy;
        }
        /* BUG: the number of rectangles for the size in bytes: the call fails */
        THROW_IF_AS((rebuilt = ExtCreateRegion(0, data->rdh.nCount, data)) == 0, GetLastError(),
                    kATErrNoMemory);
        THROW_IF_AS(CombineRgn(region, rebuilt, 0, RGN_COPY) == 0, GetLastError(), kATErrNoMemory);
    }
done:
    if (rebuilt != 0)
        DeleteObject(rebuilt);
    if (data != 0)
        MemoryDeallocate(data);
    return err;
}

// FUNCTION: EVNOVA 0x0051a2c0
unsigned char DT_IsRegionEmpty(void *region)
{
    int32_t err;
    unsigned char empty;

    err = 0;
    empty = 0;
    ASSERT(region != 0);
    empty = AsByte(CombineRgn(region, region, 0, RGN_COPY) == NULLREGION);
    return empty;
}

// FUNCTION: EVNOVA 0x0051a2e6
ITPoint Sys2DT_Point(const DTSysPoint *pt)
{
    int32_t err;
    ITPoint copy;

    err = 0;
    ASSERT(pt != 0);
    copy.h = pt->x;
    copy.v = pt->y;
    return copy;
}

// FUNCTION: EVNOVA 0x0051a307
DTSysColor DT_2SysColor(const ITColor *color)
{
    int32_t err;
    DTSysColor c;

    err = 0;
    ASSERT(color != 0);
    c = RGB(color->red, color->green, color->blue);
    return c;
}

// FUNCTION: EVNOVA 0x0051a32b
ITPoint *CopySys2DT_Point(ITPoint *dst, const DTSysPoint *src)
{
    int32_t err;

    err = 0;
    ASSERT(dst != 0);
    ASSERT(src != 0);
    dst->h = src->x;
    dst->v = src->y;
    return dst;
}

// FUNCTION: EVNOVA 0x0051a346
DTSysPoint *CopyDT_2SysPoint(DTSysPoint *dst, const ITPoint *src)
{
    int32_t err;

    err = 0;
    ASSERT(dst != 0);
    ASSERT(src != 0);
    dst->x = src->h;
    dst->y = src->v;
    return dst;
}

// FUNCTION: EVNOVA 0x0051a361
ITRect *CopySys2DT_Rect(ITRect *dst, const DTSysRect *src)
{
    int32_t err;

    err = 0;
    ASSERT(dst != 0);
    ASSERT(src != 0);
    dst->left = src->left;
    dst->top = src->top;
    dst->right = src->right;
    dst->bottom = src->bottom;
    return dst;
}

/* an extent past GDI's 16 bits is cut to kGdiMaxExtent, from the edge near 0 or from the middle */
// FUNCTION: EVNOVA 0x0051a38a
DTSysRect *CopyDT_2SysRect(DTSysRect *dst, const ITRect *src)
{
    int32_t err;

    err = 0;
    ASSERT(dst != 0);
    ASSERT(src != 0);
    dst->left = src->left;
    dst->top = src->top;
    dst->right = src->right;
    dst->bottom = src->bottom;
    if (dst->right - dst->left > kGdiMaxExtent) {
        if (dst->left > -kGdiNearOrigin && dst->left < kGdiNearOrigin) {
            dst->right = dst->left + kGdiMaxExtent;
        } else if (dst->right > -kGdiNearOrigin && dst->right < kGdiNearOrigin) {
            dst->left = dst->right - kGdiMaxExtent;
        } else {
            dst->left = (dst->left + dst->right) / 2 - kGdiMaxExtent / 2;
            dst->right = dst->left + kGdiMaxExtent;
        }
    }
    if (dst->bottom - dst->top > kGdiMaxExtent) {
        if (dst->top > -kGdiNearOrigin && dst->top < kGdiNearOrigin) {
            dst->bottom = dst->top + kGdiMaxExtent;
        } else if (dst->bottom > -kGdiNearOrigin && dst->bottom < kGdiNearOrigin) {
            dst->top = dst->bottom - kGdiMaxExtent;
        } else {
            dst->top = (dst->top + dst->bottom) / 2 - kGdiMaxExtent / 2;
            dst->bottom = dst->top + kGdiMaxExtent;
        }
    }
    return dst;
}

// FUNCTION: EVNOVA 0x0051a48e
ITColor *CopySys2DT_Color(ITColor *color, const DTSysColor *ref)
{
    int32_t err;

    err = 0;
    ASSERT(color != 0);
    ASSERT(ref != 0);
    color->alpha = 0xff;
    color->red = *ref & 0xff;
    color->green = (*ref >> 8) & 0xff;
    color->blue = (*ref >> 16) & 0xff;
    return color;
}

// FUNCTION: EVNOVA 0x0051a4c0
DTSysColor *CopyDT_2SysColor(DTSysColor *ref, const ITColor *color)
{
    int32_t err;

    err = 0;
    ASSERT(ref != 0);
    ASSERT(color != 0);
    *ref = RGB(color->red, color->green, color->blue);
    return ref;
}
