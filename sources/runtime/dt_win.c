// COMPILE: -opt level=2,space -enum min -align 8 -Cpp_exceptions off
// COMPILER: mwccsym2 2.4.7 build 335 + MSL 2001
// COMPILE-WHY: AmbrosiaTools' line for drawing and sound: memset is a call
/* bitmaps and surfaces over GDI */
#include "burgertypes.h"
#include "burgerplat.h"
#include "burger.h"
#include "ambrosia.h"
#include "drawtool.h"
#include "atfilestr.h"
#include "win32.h"

/* here because win32.h would meet macport.h's Toolbox SetRect */

typedef HBITMAP (__stdcall *CreateDIBSectionProc)(HDC dc, const BITMAPINFO *info, UINT usage,
                                                void **bits, void *section, ULong offset);

void _DT_PaletteToMacCTab(RGBQUAD *quads, ULong *count, const ITPalette *palette);
ULong DT_DCFormatKey(HDC dc);

ITImage *DT_SurfaceCreateLikeWindow(HWND window, const ITRect *area);
ULong DT_DibHeaderFormatKey(const BITMAPINFOHEADER *info);
void _DT_MacCTabToPalette(ITPalette *palette, const RGBQUAD *quads, ULong count);
void _DT_MacCTabToInverse(unsigned char *table, const RGBQUAD *quads, ULong count);
int32_t DT_SurfaceCopyRects(ITImage *image, ULong count, const ITRect *src, const ITRect *dst);
ULong DT_DibFormatKey(const ITDib *dib);

/* of a DIB's row, in whole ULongs */
#define DibRowBytes(bits)   (((bits) + 31) / 32 * 32 / 8)

/* the masks of BI_BITFIELDS stand in the colour table */
#define DIB_MASKS(dib)      ((ULong *)(dib)->colors)

/* a DIB section where Windows has them, else a compatible bitmap when asked for, else bits alone; NULL on
   failure */
// FUNCTION: EVNOVA 0x005106b0
ITDib *DT_CreateMacPixMap(DTSysContext dc, const RECT *bounds, ULong format, const RGBQUAD *colors,
                    int withBitmap)
{
    ULong count;
    int32_t err;
    HBITMAP bitmap;
    void *data;
    ULong screenKey;
    ITDib *dib;
    ULong depth;
    int32_t width;
    int32_t height;
    ULong rowBytes;
    unsigned char flag[4];
    unsigned char bits[4];
    unsigned char shift[4];
    unsigned char mask[4];
    unsigned short scale[4];

    err = 0;
    bitmap = 0;
    dib = 0;
    data = 0;
    screenKey = 0;
    ASSERT(bounds != 0);
    ASSERT(bounds->left < bounds->right);
    ASSERT(bounds->top < bounds->bottom);
    ASSERT(format >= 8);
    ASSERT(format != 8 || colors != 0);
    ASSERT_STATE(gDT_Open);
    if (dc != 0)
        screenKey = DT_DCFormatKey(dc);
    depth = _DT_ImageCalcFormat(format, flag, bits, shift, mask, scale) * 8;
    width = bounds->right - bounds->left;
    height = bounds->bottom - bounds->top;
    rowBytes = DibRowBytes(width * depth);
    count = 1 << depth;
    THROW_IF((dib = MemoryAllocate(sizeof(ITDib))) == 0, kATErrNoMemory);
    MemoryClear(dib, sizeof(*dib));
    dib->header.biSize = sizeof(BITMAPINFOHEADER);
    dib->header.biWidth = width;
    dib->header.biHeight = -height;
    dib->header.biPlanes = 1;
    dib->header.biBitCount = depth;
    dib->header.biCompression = BI_RGB;
    dib->header.biSizeImage = 0;
    dib->header.biClrUsed = 0;
    dib->header.biClrImportant = 0;
    if (depth <= 8) {
        if (dc != 0) {
            THROW_IF_AS(GetDIBColorTable(dc, 0, 256, dib->colors) == 0, GetLastError(), kDTErrInternal);
        } else if (colors != 0) {
            MemoryCopy(dib->colors, colors, count * sizeof(RGBQUAD));
        } else {
            _DT_PaletteToMacCTab(dib->colors, 0, &gDT_DefaultPalette);
        }
#if NOVA_VER <= 10006
    } else if (depth == 16 && !(bits[1] == 5 && (bits[2] == 5 || bits[2] == 6) && bits[3] == 5)) {
#else
    } else if (depth == 16 && screenKey != format) {
#endif
        dib->header.biCompression = BI_BITFIELDS;
        DIB_MASKS(dib)[0] = mask[1] << shift[1];
        DIB_MASKS(dib)[1] = mask[2] << shift[2];
        DIB_MASKS(dib)[2] = mask[3] << shift[3];
#if NOVA_VER <= 10006
    } else if (depth == 32 && !(bits[1] == 8 && bits[2] == 8 && bits[3] == 8)) {
#else
    } else if (depth == 32 && screenKey != format) {
#endif
        dib->header.biCompression = BI_BITFIELDS;
        DIB_MASKS(dib)[0] = mask[1] << shift[1];
        DIB_MASKS(dib)[1] = mask[2] << shift[2];
        DIB_MASKS(dib)[2] = mask[3] << shift[3];
    }
    if (dc != 0 && gGDIDIBSectionFunc != 0 && dib->header.biCompression == BI_RGB) {
        THROW_IF_AS((dib->dc = CreateCompatibleDC(dc)) == 0, GetLastError(), kATErrNoMemory);
        dib->borrowedBits = 1;
        THROW_IF_AS((bitmap = ((CreateDIBSectionProc)gGDIDIBSectionFunc)(dib->dc, (BITMAPINFO *)&dib->header,
                                                                         DIB_RGB_COLORS,
                                                                   &dib->bits, 0, 0)) == 0, GetLastError(),
                    kATErrNoMemory);
        THROW_IF_AS((dib->original = SelectObject(dib->dc, bitmap)) == 0, GetLastError(), kDTErrInternal);
        bitmap = 0;
    } else if (dc != 0 && withBitmap != 0) {
        THROW_IF_AS((dib->dc = CreateCompatibleDC(dc)) == 0, GetLastError(), kATErrNoMemory);
        THROW_IF_AS((bitmap = CreateCompatibleBitmap(dc, width, height)) == 0, GetLastError(),
                    kATErrNoMemory);
        THROW_IF_AS((dib->original = SelectObject(dib->dc, bitmap)) == 0, GetLastError(), kDTErrInternal);
        bitmap = 0;
        THROW_IF((dib->bits = MemoryAllocate(rowBytes * height)) == 0, kATErrNoMemory);
    } else {
        THROW_IF((dib->bits = MemoryAllocate(rowBytes * height)) == 0, kATErrNoMemory);
    }
done:
    if (err != 0 && dib != 0) {
        DT_DisposeMacPixMap(dib);
        dib = 0;
    }
    if (bitmap != 0)
        DeleteObject(bitmap);
    return dib;
}

// FUNCTION: EVNOVA 0x00510a09
void DT_DisposeMacPixMap(ITDib *dib)
{
    int32_t err;

    err = 0;
    ASSERT(dib != 0);
    ASSERT_STATE(gDT_Open);
    if (dib->dc != 0) {
        if (dib->original != 0)
            DeleteObject(SelectObject(dib->dc, dib->original));
        DeleteDC(dib->dc);
        if (dib->borrowedBits != 0)
            dib->bits = 0;
    }
    if (dib->bits != 0)
        MemoryDeallocate(dib->bits);
    MemoryClear(dib, sizeof(*dib));
    MemoryDeallocate(dib);
}

/* a mask blends in a DIB read back from the destination; an alpha between 0 and 0xff is left out */
// FUNCTION: EVNOVA 0x00510a6b
int32_t DT_DrawDib(DTSysContext dc, const RECT *dst, ITDib *src, ITDib *mask,
                  const ITTransparent *trans, const RECT *srcRect)
{
    int32_t err;
    int32_t kind;
    ULong srcWidth;
    ULong srcHeight;
    ULong dstWidth;
    ULong dstHeight;
    ULong depth;
    ULong scans;
    int32_t y;
    char *bits;
    ITDib *dib;
    HBITMAP bitmap;
    HGDIOBJ saved;
    HDC memDC;
    HDC colourDC;
    HBITMAP colourBitmap;
    HGDIOBJ colourSaved;
    HDC maskDC;
    HBITMAP maskBitmap;
    HGDIOBJ maskSaved;
    RECT whole;
    RECT original;
    ITImageBlock dstBlock;
    ITImageBlock srcBlock;
    ITImageBlock maskBlock;
    ITRect from;
    ITRect to;
    ULong key;
    RGBQUAD quad;

    err = 0;
    srcWidth = srcRect->right - srcRect->left;
    dstWidth = dst->right - dst->left;
    srcHeight = srcRect->bottom - srcRect->top;
    dstHeight = dst->bottom - dst->top;
    dib = 0;
    memDC = 0;
    bitmap = 0;
    saved = 0;
    colourDC = 0;
    colourBitmap = 0;
    colourSaved = 0;
    maskDC = 0;
    maskBitmap = 0;
    maskSaved = 0;
    ASSERT(dc != 0);
    ASSERT(src != 0);
    ASSERT(dst != 0);
    ASSERT(srcRect != 0);
    ASSERT_STATE(gDT_Open);
    ASSERT_STATE(src->bits != 0);
    ASSERT_STATE(mask == 0 || mask->bits != 0);
    if (trans != 0) {
        kind = trans->mode;
        switch (kind) {
        case kTransparentNone:
            mask = 0;
            break;
        case kTransparentMask:
            ASSERT_STATE(mask != 0);
            break;
        case kTransparentAlpha:
            ASSERT_FAIL(kATErrUnsupported);
            break;
        case kTransparentBlend:
            if (trans->key.alpha == 0)
                goto done;
            if (trans->key.alpha == 0xff)
                kind = kTransparentNone;
            else
                ASSERT_FAIL(kATErrUnsupported);
            break;
        case kTransparentMaskBlend:
            ASSERT_STATE(mask != 0);
            if (trans->key.alpha == 0)
                goto done;
            if (trans->key.alpha == 0xff)
                kind = kTransparentMask;
            else
                ASSERT_FAIL(kATErrUnsupported);
            break;
        case kTransparentKey:
            ASSERT_STATE(src->header.biBitCount != 8 || src->header.biClrUsed == 0
                         || trans->key.alpha < src->header.biClrUsed);
            break;
        default:
            ASSERT_FAIL(kATErrBadState);
            break;
        }
    } else {
        kind = mask != 0 ? kTransparentMask : kTransparentNone;
    }
    if (kind == kTransparentMask) {
        SetRect(&whole, 0, 0, srcWidth, srcHeight);
        original = *srcRect;
        srcRect = &whole;
        if (srcWidth == dstWidth && srcHeight == dstHeight && GetObjectType(dc) == OBJ_MEMDC) {
            depth = GetDeviceCaps(dc, BITSPIXEL) <= 16 ? 16 : 24;
            THROW_IF_AS((bitmap = CreateCompatibleBitmap(dc, 1, 1)) == 0, GetLastError(), kATErrNoMemory);
            saved = SelectObject(dc, bitmap);
            THROW_IF((dib = DT_CreateMacPixMap(0, srcRect, depth, 0, 0)) == 0, kATErrNoMemory);
            THROW_IF_AS(!GetDIBits(dc, saved, 0, srcHeight, dib->bits, (BITMAPINFO *)&dib->header, DIB_RGB_COLORS),
                        GetLastError(), kDTErrInternal);
            SelectObject(dc, saved);
            saved = 0;
            DeleteObject(bitmap);
            bitmap = 0;
        } else {
            depth = GetDeviceCaps(dc, BITSPIXEL) <= 16 ? 16 : 24;
            THROW_IF_AS((memDC = CreateCompatibleDC(dc)) == 0, GetLastError(), kATErrNoMemory);
            THROW_IF_AS((bitmap = CreateBitmap(srcWidth, srcHeight, 1, depth, 0)) == 0, GetLastError(),
                        kATErrNoMemory);
            saved = SelectObject(memDC, bitmap);
            THROW_IF_AS(!GdiFlush(), GetLastError(), kDTErrInternal);
            if (srcWidth == dstWidth && srcHeight == dstHeight)
                THROW_IF_AS(BitBlt(memDC, srcRect->left, srcRect->top, srcWidth, srcHeight, dc,
                                   dst->left, dst->top, SRCCOPY) == 0, GetLastError(), kDTErrInternal);
            else
                /* BUG: the source origin and size arguments are (dstWidth, dstHeight, left, top) */
                THROW_IF_AS(StretchBlt(memDC, srcRect->left, srcRect->top, srcWidth, srcHeight, dc,
                                       dstWidth, dstHeight, dst->left, dst->top, SRCCOPY) == 0,
                            GetLastError(), kDTErrInternal);
            SelectObject(memDC, saved);
            saved = 0;
            THROW_IF((dib = DT_CreateMacPixMap(0, srcRect, depth, 0, 0)) == 0, kATErrNoMemory);
            THROW_IF_AS(!GetDIBits(memDC, bitmap, 0, srcHeight, dib->bits, (BITMAPINFO *)&dib->header,
                           DIB_RGB_COLORS), GetLastError(), kDTErrInternal);
            DeleteObject(bitmap);
            bitmap = 0;
            DeleteDC(memDC);
            memDC = 0;
        }
        CopySys2DT_Rect(&from, &original);
        CopySys2DT_Rect(&to, &whole);
        THROW_ERR(DT_ImageCopy(_DT_StuffMacPixMap(dib, &dstBlock), &to, 0,
                         _DT_StuffMacPixMap(src, &srcBlock),
                         _DT_StuffMacPixMap(mask, &maskBlock), 0, &from));
        src = dib;
    }
    if (kind == kTransparentNone || kind == kTransparentMask) {
        THROW_IF_AS(!GdiFlush(), GetLastError(), kDTErrInternal);
        scans = ABS(src->header.biHeight);
        y = scans - srcHeight - srcRect->top;
        if (srcWidth == dstWidth && srcHeight == dstHeight && GetMapMode(dc) == MM_TEXT) {
            THROW_IF_AS(SetDIBitsToDevice(dc, dst->left, dst->top, dstWidth, dstHeight, srcRect->left,
                                          y, 0, scans, src->bits, (BITMAPINFO *)&src->header, DIB_RGB_COLORS) == 0,
                        GetLastError(), kDTErrInternal);
        } else {
            bits = (char *)src->bits +
                   DibRowBytes(src->header.biBitCount * src->header.biWidth) * srcRect->top;
            THROW_IF_AS(StretchDIBits(dc, dst->left, dst->top, dstWidth, dstHeight, srcRect->left, 0,
                                      srcWidth, srcHeight, bits, (BITMAPINFO *)&src->header, DIB_RGB_COLORS,
                                      SRCCOPY) == 0,
                        GetLastError(), kDTErrInternal);
        }
    } else if (kind == kTransparentKey) {
        if (src->header.biBitCount <= 8) {
            quad = src->colors[trans->key.alpha];
            key = RGB(quad.red, quad.green, quad.blue);
        } else {
            CopyDT_2SysColor(&key, &trans->key);
        }
        depth = GetDeviceCaps(dc, BITSPIXEL);
        THROW_IF((colourDC = CreateCompatibleDC(dc)) == 0, kATErrNoMemory);
        THROW_IF((colourBitmap = CreateBitmap(srcWidth, srcHeight, 1, depth, 0)) == 0, kATErrNoMemory);
        colourSaved = SelectObject(colourDC, colourBitmap);
        THROW_IF((maskDC = CreateCompatibleDC(colourDC)) == 0, kATErrNoMemory);
        THROW_IF((maskBitmap = CreateBitmap(srcWidth, srcHeight, 1, 1, 0)) == 0, kATErrNoMemory);
        maskSaved = SelectObject(maskDC, maskBitmap);
        THROW_IF_AS(!GdiFlush(), GetLastError(), kDTErrInternal);
        scans = ABS(src->header.biHeight);
        y = scans - srcHeight - srcRect->top;
        THROW_IF_AS(!SetDIBitsToDevice(colourDC, 0, 0, srcWidth, srcHeight, srcRect->left, y, 0, scans,
                                       src->bits, (BITMAPINFO *)&src->header, DIB_RGB_COLORS),
                        GetLastError(), kDTErrInternal);
        SetBkColor(colourDC, key);
        THROW_IF_AS(!GdiFlush(), GetLastError(), kDTErrInternal);
        BitBlt(maskDC, 0, 0, srcWidth, srcHeight, colourDC, 0, 0, SRCCOPY);
        BitBlt(colourDC, 0, 0, srcWidth, srcHeight, maskDC, 0, 0, ROP_DSNA);
        if (srcWidth == dstWidth && srcHeight == dstHeight) {
            BitBlt(dc, dst->left, dst->top, dstWidth, dstHeight, maskDC, 0, 0, SRCAND);
            BitBlt(dc, dst->left, dst->top, dstWidth, dstHeight, colourDC, 0, 0, SRCPAINT);
        } else {
            StretchBlt(dc, dst->left, dst->top, dstWidth, dstHeight, maskDC, 0, 0, srcWidth,
                       srcHeight, SRCAND);
            StretchBlt(dc, dst->left, dst->top, dstWidth, dstHeight, colourDC, 0, 0, srcWidth,
                       srcHeight, SRCPAINT);
        }
    }
done:
    if (dib != 0)
        DT_DisposeMacPixMap(dib);
    /* BUG: restores into memDC even when saved came from `dc', so the 1x1 stand-in stays
       selected there */
    if (saved != 0)
        SelectObject(memDC, saved);
    if (bitmap != 0)
        DeleteObject(bitmap);
    /* BUG: memDC is deleted under the bitmap's test */
    if (bitmap != 0)
        DeleteDC(memDC);
    if (colourSaved != 0)
        SelectObject(colourDC, colourSaved);
    if (colourBitmap != 0)
        DeleteObject(colourBitmap);
    if (colourDC != 0)
        DeleteDC(colourDC);
    if (maskSaved != 0)
        SelectObject(maskDC, maskSaved);
    if (maskBitmap != 0)
        DeleteObject(maskBitmap);
    if (maskDC != 0)
        DeleteDC(maskDC);
    return err;
}

/* an image over a DIB that exists, in the caller's ITImageBlock; the greyscale palette has the key
   kPixelsKey */
// FUNCTION: EVNOVA 0x005113c6
ITImage *_DT_StuffMacPixMap(ITDib *dib, ITImageBlock *block)
{
    ITPixels *pixels;
    int32_t err;
    ULong i;
    unsigned char grey;

    err = 0;
    pixels = 0;
    i = 0;
    grey = 0;
    ASSERT(dib != 0);
    ASSERT(block != 0);
    ASSERT_STATE(gDT_Open);
    MemoryClear(block, sizeof(*block));
    block->image.pixels = &block->pixels;
    pixels = block->image.pixels;
    block->image.pixelsSelf = &block->image;
    pixels->link.owner2 = &block->image;
    pixels->link.owner = &block->image;
    pixels->bytesPerPixel = _DT_ImageCalcFormat(DT_DibFormatKey(dib), &pixels->formatFlag, pixels->bits,
                                         pixels->shift, pixels->mask, pixels->scale);
    pixels->depth = dib->header.biBitCount;
    pixels->flags = 0;
    DT_SetRect(&pixels->bounds, 0, 0, dib->header.biWidth,
                 ABS(dib->header.biHeight));
    pixels->locks = 0;
    pixels->device = 0;
    pixels->window = 0;
    pixels->drawDC = dib->dc;
    pixels->dib = dib;
    pixels->rowBytes = DibRowBytes(pixels->bounds.right * pixels->depth);
    pixels->baseAddr = 0;
    if (pixels->depth > 8) {
        pixels->palette.count = 0;
    } else {
        i = dib->header.biClrUsed != 0 ? dib->header.biClrUsed : 1 << dib->header.biBitCount;
        _DT_MacCTabToPalette(&pixels->palette, dib->colors, i);
        _DT_MacCTabToInverse(pixels->inverse, dib->colors, i);
        for (i = 0; i < gDT_AlphaPalette.count; i++) {
            if (gDT_AlphaPalette.entry[i].red != pixels->palette.entry[i].red
                || gDT_AlphaPalette.entry[i].green != pixels->palette.entry[i].green
                || gDT_AlphaPalette.entry[i].blue != pixels->palette.entry[i].blue)
                break;
        }
        if (i == gDT_AlphaPalette.count)
            grey = 1;
    }
    pixels->key = grey ? kPixelsKey : _DT_ImageCalcStamp(pixels);
    return &block->image;
}

/* from bits to bitmap with `store', else back */
// FUNCTION: EVNOVA 0x00511546
int32_t DT_SyncDib(ITDib *dib, unsigned char store, unsigned char load)
{
    int32_t err;
    int32_t width;
    unsigned int lines;
    HGDIOBJ old;

    err = 0;
    ASSERT(dib != 0);
    ASSERT(store != load);
    ASSERT_STATE(dib->bits != 0);
    if (dib->dc != 0 && dib->borrowedBits == 0) {
        width = dib->header.biWidth;
        lines = ABS(dib->header.biHeight);
        THROW_IF_AS(GdiFlush() == 0, GetLastError(), kDTErrInternal);
        if (store != 0) {
            old = SelectObject(dib->dc, dib->original);
            THROW_IF_AS(SetDIBits(dib->dc, old, 0, lines, dib->bits, (BITMAPINFO *)&dib->header,
                          DIB_RGB_COLORS) == 0, GetLastError(), kDTErrInternal);
            SelectObject(dib->dc, old);
        } else {
            old = SelectObject(dib->dc, dib->original);
            THROW_IF_AS(GetDIBits(dib->dc, old, 0, lines, dib->bits, (BITMAPINFO *)&dib->header,
                          DIB_RGB_COLORS) == 0, GetLastError(), kDTErrInternal);
            SelectObject(dib->dc, old);
        }
    }
done:
    return err;
}

// FUNCTION: EVNOVA 0x00511600
void _DT_PaletteToMacCTab(RGBQUAD *quads, ULong *count, const ITPalette *palette)
{
    int32_t err;
    ULong i;

    err = 0;
    ASSERT(quads != 0);
    ASSERT(palette != 0);
    ASSERT(palette->count != 0 && palette->count <= 256);
    ASSERT_STATE(gDT_Open);
    if (count != 0)
        *count = palette->count;
    for (i = 0; i < palette->count; i++) {
        quads[i].blue = palette->entry[i].blue;
        quads[i].green = palette->entry[i].green;
        quads[i].red = palette->entry[i].red;
        quads[i].reserved = 0;
    }
}

// FUNCTION: EVNOVA 0x00511643
void _DT_MacCTabToPalette(ITPalette *palette, const RGBQUAD *quads, ULong count)
{
    ULong i;
    int32_t err;

    err = 0;
    ASSERT(palette != 0);
    ASSERT(quads != 0);
    ASSERT(count >= 2);
    ASSERT_STATE(gDT_Open);
    palette->count = count;
    for (i = 0; i < count; i++) {
        palette->entry[i].alpha = 0xff;
        palette->entry[i].red = quads[i].red;
        palette->entry[i].green = quads[i].green;
        palette->entry[i].blue = quads[i].blue;
    }
}

// FUNCTION: EVNOVA 0x00511681
void _DT_MacCTabToInverse(unsigned char *table, const RGBQUAD *quads, ULong count)
{
    ULong i;
    ULong j;
    ULong best;
    int32_t err;
    ULong bestDist;
    ULong dist;
    unsigned short qb;
    unsigned short qg;
    unsigned short qr;
    unsigned short r;
    unsigned short g;
    unsigned short b;

    err = 0;
    ASSERT(table != 0);
    ASSERT(quads != 0);
    ASSERT(count >= 2);
    ASSERT_STATE(gDT_Open);
    for (i = 0; i < kInverseTableSize; i++) {
        r = (i >> 8) & 0xf;
        r = r << 4 | r;
        g = (i >> 4) & 0xf;
        g = g << 4 | g;
        b = i & 0xf;
        b = b << 4 | b;
        j = best = 0;
        bestDist = 0xffffffff;
        for (; j < count; j++) {
            qr = quads[j].red;
            qg = quads[j].green;
            qb = quads[j].blue;
            dist = (r - qr) * (r - qr);
            dist += (g - qg) * (g - qg);
            dist += (b - qb) * (b - qb);
            if (dist < bestDist) {
                best = j;
                bestDist = dist;
            }
        }
        table[i] = best;
    }
}

/* of a bit-field mask; the masks follow the header */
#define COUNT_BITS(n, i)                        \
    m = ((const ULong *)(info + 1))[i];         \
    if ((n = m) != 0)                           \
        for (n = 1; (m &= m - 1) != 0; n++)     \
            ;

/* the bit count, or the bit fields' widths as nibbles, alpha taking the rest */
// FUNCTION: EVNOVA 0x00511774
ULong DT_DibHeaderFormatKey(const BITMAPINFOHEADER *info)
{
    ULong key;
    int32_t err;
    ULong r;
    ULong g;
    ULong b;
    ULong m;

    err = 0;
    ASSERT(info != 0);
    key = info->biBitCount;
    switch (key) {
    case 0:
        ASSERT_FAIL(kDTErrBadDepth);
        break;
    case 1:
    case 2:
    case 4:
        ASSERT_FAIL(kDTErrBadDepth);
        break;
    case 8:
        break;
    case 16:
        switch (info->biCompression) {
        case BI_RGB:
            break;
        case BI_BITFIELDS:
            COUNT_BITS(r, 0)
            COUNT_BITS(g, 1)
            COUNT_BITS(b, 2)
            key = r << 8 | g << 4 | b;
#if NOVA_VER > 10006
            key |= (16 - r - g - b) << 12;
#endif
            break;
        default:
            ASSERT_FAIL(kDTErrBadDepth);
            break;
        }
        break;
    case 24:
        break;
    case 32:
        switch (info->biCompression) {
        case BI_RGB:
            break;
        case BI_BITFIELDS:
            COUNT_BITS(r, 0)
            COUNT_BITS(g, 1)
            COUNT_BITS(b, 2)
            key = r << 8 | g << 4 | b;
#if NOVA_VER > 10006
            key |= (32 - r - g - b) << 12;
#endif
            break;
        default:
            ASSERT_FAIL(kDTErrBadDepth);
            break;
        }
        break;
    default:
        ASSERT_FAIL(kDTErrBadDepth);
        break;
    }
    return key;
}

// FUNCTION: EVNOVA 0x00511899
ULong DT_DibFormatKey(const ITDib *dib)
{
    int32_t err;

    err = 0;
    ASSERT(dib != 0);
    return DT_DibHeaderFormatKey(&dib->header);
}

/* 0 when GDI refuses */
// FUNCTION: EVNOVA 0x005118ac
ULong DT_DCFormatKey(HDC dc)
{
    ULong key;
    HBITMAP bitmap;
    BitmapInfoPal8 info;
    int32_t err;

    err = 0;
    key = 0;
    bitmap = 0;
    ASSERT(dc != 0);
    THROW_IF((bitmap = CreateCompatibleBitmap(dc, 1, 1)) == 0, kATErrNoMemory);
    MemoryClear(&info, sizeof(info));
    info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    /* the first call fills the header, the second the colour masks */
    THROW_IF_AS(GetDIBits(dc, bitmap, 0, 1, 0, (BITMAPINFO *)&info, DIB_RGB_COLORS) == 0, GetLastError(),
                kDTErrInternal);
    THROW_IF_AS(GetDIBits(dc, bitmap, 0, 1, 0, (BITMAPINFO *)&info, DIB_RGB_COLORS) == 0, GetLastError(),
                kDTErrInternal);
    key = DT_DibHeaderFormatKey(&info.bmiHeader);
done:
    if (bitmap != 0)
        DeleteObject(bitmap);
    return key;
}

// FUNCTION: EVNOVA 0x0051195d
ITImage *DT_SurfaceCreateFromWindow(HWND window)
{
    return DT_SurfaceCreateLikeWindow(window, 0);
}

/* of the window's client area, or of `area'; NULL on failure */
// FUNCTION: EVNOVA 0x0051196b
ITImage *DT_SurfaceCreateLikeWindow(HWND window, const ITRect *area)
{
    ITImage *image;
    ITPort *port;
    ITPixels *pixels;
    HWND owner;
    int32_t err;
    HDC dc;
    ULong key;
    ULong n;
    int32_t width;
    int32_t height;
    RGBQUAD quads[256];
    RECT rect;

    image = 0;
    port = 0;
    pixels = 0;
    err = 0;
    owner = window;
    dc = 0;
    ASSERT_STATE(gDT_Open);
    THROW_IF((image = _DT_SurfaceCreate(&port, 0, &pixels)) == 0, kATErrNoMemory);
    ASSERT_STATE(pixels != 0);
    ASSERT_STATE(port != 0);
    THROW_IF_AS((dc = GetDC(owner)) == 0, GetLastError(), kDTErrInternal);
    if (area != 0)
        CopyDT_2SysRect(&rect, area);
    else
        GetClientRect(owner, &rect);
    width = rect.right - rect.left;
    height = rect.bottom - rect.top;
    THROW_IF((key = DT_DCFormatKey(dc)) == 0, kDTErrInternal);
#if NOVA_VER <= 10006
    if (key == kFormatRgb565)
        key = kFormatRgb555;
#endif
    pixels->bytesPerPixel = _DT_ImageCalcFormat(key, &pixels->formatFlag, pixels->bits,
                                         pixels->shift, pixels->mask, pixels->scale);
    pixels->depth = pixels->bytesPerPixel << 3;
    pixels->flags = kPixelsWholeWindow;
    CopySys2DT_Rect(&pixels->bounds, &rect);
    pixels->locks = 0;
    THROW_IF((pixels->dib = DT_CreateMacPixMap(dc, &rect, key, quads, 1)) == 0, kATErrNoMemory);
    pixels->device = owner;
    pixels->window = owner;
    pixels->drawDC = pixels->dib->dc;
    pixels->rowBytes = DibRowBytes((rect.right - rect.left) * pixels->depth);
    pixels->baseAddr = 0;
    MemoryCopy(&pixels->info, &pixels->dib->header, sizeof(pixels->info));
    if (pixels->depth > 8) {
        pixels->palette.count = 0;
    } else {
        THROW_IF_AS((n = GetDIBColorTable(pixels->drawDC, 0, 256, pixels->dib->colors)) == 0,
                    GetLastError(), kDTErrInternal);
        pixels->dib->header.biClrUsed = n;
        _DT_MacCTabToPalette(&pixels->palette, pixels->dib->colors, n);
        _DT_MacCTabToInverse(pixels->inverse, pixels->dib->colors, n);
    }
    pixels->key = _DT_ImageCalcStamp(pixels);
    THROW_ERR(_DT_ContextCreate(port, 0, pixels->drawDC, 0));
done:
    if (err != 0 && image != 0) {
        if (port->dc == 0) {
            image->port = 0;
            image->portSelf = 0;
        }
        _DT_SurfaceDispose(image, 0, 0, 0);
        image = 0;
        port = 0;
        pixels = 0;
    }
    if (dc != 0)
        ReleaseDC(owner, dc);
    return pixels != 0 ? pixels->link.owner2 : 0;
}

// FUNCTION: EVNOVA 0x00511c66
void DT_SurfaceDispose(ITImage *image)
{
    _DT_SurfaceDispose(image, 0, 0, 0);
}

/* NULL on failure */
// FUNCTION: EVNOVA 0x00511c79
ITImage *DT_ImageCreate(ITRect *bounds, ULong format, const ITPalette *palette)
{
    ITImage *image;
    ITPixels *pixels;
    int32_t err;
    RGBQUAD quads[256];
    RECT clamped;

    image = 0;
    pixels = 0;
    err = 0;
    ASSERT(bounds != 0);
    ASSERT(format >= 8);
    ASSERT_STATE(format != 8 || palette != 0 || palette->count >= 2); /* BUG: counts no palette */
    ASSERT_STATE(bounds->left < bounds->right && bounds->top < bounds->bottom);
    ASSERT_STATE(palette != &gDT_AlphaPalette || format == 8);
    THROW_IF((image = _DT_SurfaceCreate(0, 0, &pixels)) == 0, kATErrNoMemory);
    ASSERT_STATE(pixels != 0);
    pixels->bytesPerPixel = _DT_ImageCalcFormat(format, &pixels->formatFlag, pixels->bits,
                                         pixels->shift, pixels->mask, pixels->scale);
    pixels->depth = pixels->bytesPerPixel << 3;
    pixels->flags = 0;
    pixels->bounds = *bounds;
    pixels->locks = 0;
    CopyDT_2SysRect(&clamped, bounds);
    if (palette != 0 && palette->count != 0)
        _DT_PaletteToMacCTab(quads, 0, palette);
    /* BUG: quads is passed even when no palette filled it (uninitialised colours) */
    THROW_IF((pixels->dib = DT_CreateMacPixMap(0, &clamped, pixels->depth, quads, 0)) == 0, kATErrNoMemory);
    pixels->device = 0;
    pixels->window = 0;
    pixels->drawDC = 0;
    pixels->rowBytes = DibRowBytes((bounds->right - bounds->left) * pixels->depth);
    pixels->baseAddr = 0;
    MemoryCopy(&pixels->info, &pixels->dib->header, sizeof(pixels->info));
    if (pixels->depth > 8) {
        pixels->palette.count = 0;
    } else {
        MemoryCopy(&pixels->palette, palette, sizeof(pixels->palette));
        _DT_PaletteToInverse(pixels->inverse, palette);
    }
    pixels->key = palette == &gDT_AlphaPalette ? kPixelsKey : _DT_ImageCalcStamp(pixels);
done:
    if (err != 0 && pixels != 0) {
        _DT_SurfaceDispose(image, 0, 0, 0);
        image = 0;
        pixels = 0;
    }
    return pixels != 0 ? pixels->link.self : 0;
}

// FUNCTION: EVNOVA 0x00511ea4
void DT_ImageDispose(ITImage *image)
{
    _DT_SurfaceDispose(image, 0, 0, 1);
}

// FUNCTION: EVNOVA 0x00511eb7
void _DT_ImageDispose(ITPixels *pixels)
{
    int32_t err;

    err = 0;
    ASSERT(pixels != 0);
    if (pixels->dib != 0)
        DT_DisposeMacPixMap(pixels->dib);
    pixels->device = 0;
    pixels->window = 0;
    pixels->drawDC = 0;
    pixels->dib = 0;
    pixels->baseAddr = 0;
}

// FUNCTION: EVNOVA 0x00511ee9
int32_t DT_SurfaceBlitRects(ITImage *image, ULong count, const ITRect *rects)
{
    return DT_SurfaceCopyRects(image, count, rects, rects);
}

/* from each `src' to the top left of its `dst' */
// FUNCTION: EVNOVA 0x00511f00
int32_t DT_SurfaceCopyRects(ITImage *image, ULong count, const ITRect *src, const ITRect *dst)
{
    ITPort *port;
    ITPixels *pixels;
    int32_t err;
    int32_t width;
    HDC dc;
    unsigned char locked;
    int32_t srcY;
    int32_t lines;
    int32_t height;

    port = _DT_SurfaceGetContext(image);
    pixels = _DT_SurfaceGetImage(image);
    err = 0;
    locked = 0;
    dc = 0;
    ASSERT(port != 0);
    ASSERT(pixels != 0);
    ASSERT(count == 0 || (src != 0 && dst != 0));
    ASSERT_STATE(gDT_Open);
    if (count != 0) {
        THROW_ERR(DT_ImageLock(image->pixelsSelf, 0, 0, 0));
        locked = 1;
        THROW_IF_AS((dc = GetDC(pixels->window)) == 0, GetLastError(), kDTErrInternal);
        THROW_IF_AS(GdiFlush() == 0, GetLastError(), kDTErrInternal);
        while (count--) {
            ASSERT_TEXT(src->right - src->left == dst->right - dst->left, kATErrBadParameter,
                        "Copied rects must be same size");
            ASSERT_TEXT(src->bottom - src->top == dst->bottom - dst->top, kATErrBadParameter,
                        "Copied rects must be same size");
            width = src->right - src->left;
            height = src->bottom - src->top;
            lines = ABS(pixels->dib->header.biHeight);
            lines = pixels->bounds.bottom - pixels->bounds.top;
            srcY = lines - height - src->top;
            THROW_IF_AS(SetDIBitsToDevice(dc, dst->left, dst->top, width, height, src->left, srcY, 0, lines,
                                  pixels->baseAddr, (BITMAPINFO *)&pixels->dib->header,
                                  DIB_RGB_COLORS) == 0, GetLastError(), kDTErrInternal);
            src++;
            dst++;
        }
    }
done:
    if (dc != 0)
        ReleaseDC(pixels->window, dc);
    if (locked)
        DT_ImageUnlock(image->pixelsSelf, 0);
    return err;
}

/* makes an image again when its window, the screen's depth or its pixel map has changed */
// FUNCTION: EVNOVA 0x00512061
int32_t DT_SurfaceCheck(ITImage *image, unsigned char *rebuilt)
{
    ITPixels *pixels;
    int32_t err;
    unsigned char changed;
    unsigned char swapped;
    ITImage *fresh;
    HDC dc;
    ULong depth;
    ITPalette palette;
    ITRect rect;
    RECT client;
    RGBQUAD quads[256];

    pixels = _DT_SurfaceGetImage(image);
    err = 0;
    changed = 0;
    swapped = 0;
    fresh = 0;
    ASSERT(pixels != 0);
    ASSERT_STATE(gDT_Open);
    ASSERT_STATE(pixels->dib != 0);
    if (rebuilt != 0)
        *rebuilt = 0;
    if (pixels->window != 0) {
        dc = 0;
        THROW_IF_AS((dc = GetDC(pixels->window)) == 0, GetLastError(), kDTErrInternal);
        GetClientRect(pixels->window, &client);
        CopySys2DT_Rect(&rect, &client);
        depth = GetDeviceCaps(dc, BITSPIXEL);
        if (pixels->depth != depth || DT_IsRectEqual(&pixels->bounds, &rect) == 0)
            changed = 1;
        if (pixels->depth != GetDeviceCaps(pixels->drawDC, BITSPIXEL))
            changed = 1;
        if (pixels->depth != pixels->dib->header.biBitCount ||
            pixels->dib->header.biWidth != rect.right - rect.left ||
            rect.bottom - rect.top != ABS(pixels->dib->header.biHeight))
            changed = 1;
        if (changed != 0 && depth == 8)
            _DT_MacCTabToPalette(&palette, quads, GetDIBColorTable(dc, 0, 256, quads));
        else
            palette.count = 0;
        ReleaseDC(pixels->window, dc);
    } else {
        DT_SetRect(&rect, 0, 0, pixels->dib->header.biWidth,
                     ABS(pixels->dib->header.biHeight));
        depth = pixels->dib->header.biBitCount;
        if (pixels->depth != depth ||
            pixels->bounds.right - pixels->bounds.left != rect.right - rect.left ||
            pixels->bounds.bottom - pixels->bounds.top != rect.bottom - rect.top)
            changed = 1;
        if (changed != 0 && depth == 8)
            _DT_MacCTabToPalette(&palette, pixels->dib->colors,
                         pixels->dib->header.biClrUsed != 0 ? pixels->dib->header.biClrUsed : 1 << depth);
        else
            palette.count = 0;
    }
    if (changed != 0) {
        if (pixels->window != 0) {
            THROW_IF((fresh = DT_SurfaceCreateLikeWindow(pixels->window, (pixels->flags & kPixelsWholeWindow)
                                                         ? 0 : &pixels->bounds)) == 0, kATErrNoMemory);
            _DT_SurfaceReplace(image, fresh);
        } else {
            THROW_IF((fresh = DT_ImageCreate(&rect, depth, &palette)) == 0, kATErrNoMemory);
            _DT_ImageReplace(image->pixelsSelf, fresh->pixelsSelf);
            swapped = 1;
        }
    }
done:
    if (fresh != 0)
        _DT_SurfaceDispose(fresh, 0, 0, swapped);
    if (rebuilt != 0)
        *rebuilt = changed;
    return err;
}

/* the first lock makes a stale DIB and a stale inverse table again */
// FUNCTION: EVNOVA 0x0051231a
int32_t _DT_ImageLock(ITImage *image, void *other, unsigned char *rebuilt)
{
    ITPixels *pixels;
    ITPixels *otherPixels;
    int32_t err;
    ULong flags; /* only set */

    pixels = _DT_ImageGetImage(image);
    otherPixels = _DT_ImageGetAlpha(other);
    err = 0;
    flags = 0;
    ASSERT(pixels != 0);
    ASSERT_STATE(gDT_Open);
    ASSERT_STATE(pixels->dib != 0);
    if (rebuilt != 0)
        *rebuilt = 0;
    if (gGDIDIBSectionFunc != 0)
        THROW_IF_AS(GdiFlush() == 0, GetLastError(), kDTErrInternal);
    if (pixels->locks == 0) {
        THROW_ERR(DT_SurfaceCheck(image, rebuilt));
        if (AtomicMaskClear(&pixels->flags, kPixelsStaleInverseBit) != 0)
            _DT_PaletteToInverse(pixels->inverse, &pixels->palette);
        if (otherPixels != 0 && AtomicMaskClear(&otherPixels->flags, kPixelsStaleInverseBit) != 0)
            _DT_PaletteToInverse(otherPixels->inverse, &otherPixels->palette);
    }
    AtomicIncrement(&pixels->locks, 1);
    pixels->baseAddr = pixels->dib->bits;
    if (otherPixels != 0) {
        AtomicIncrement(&otherPixels->locks, 1);
        otherPixels->baseAddr = otherPixels->dib->bits;
    }
done:
    return err;
}

// FUNCTION: EVNOVA 0x00512411
void _DT_ImageUnlock(ITImage *image, void *other)
{
    ITPixels *pixels;
    ITPixels *otherPixels;
    int32_t err;

    pixels = _DT_ImageGetImage(image);
    otherPixels = _DT_ImageGetAlpha(other);
    err = 0;
    ASSERT(pixels != 0);
    ASSERT_STATE(gDT_Open);
    ASSERT_STATE_TEXT(pixels->locks != 0, "Can't unlock an unlocked image");
    ASSERT_STATE(pixels->dib != 0 && pixels->baseAddr != 0);
    if (otherPixels != 0) {
        ASSERT_STATE_TEXT(otherPixels->locks != 0, "Can't unlock an unlocked image");
        ASSERT_STATE(otherPixels->dib != 0 && otherPixels->baseAddr != 0);
    }
    if (otherPixels != 0 && AtomicIncrement(&otherPixels->locks, -1) == 0) {
        otherPixels->baseAddr = 0;
        AtomicMaskClear(&otherPixels->flags, kPixelsStaleInverseBit);
    }
    if (AtomicIncrement(&pixels->locks, -1) == 0) {
        pixels->baseAddr = 0;
        AtomicMaskClear(&pixels->flags, kPixelsStaleInverseBit);
    }
}
