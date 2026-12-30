// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0
/* GDI+ bicubic blitters in the CopyBits and CopyMask tables, and the true row stride of a new GWorld */
#ifdef CEFIX

#include <stdlib.h>
#include <string.h>
#include "macport.h"
#include "cefix.h"
#include "cegdiplus.h"

#define kGdipRowAlign       4           /* GDI+ wants every scan line on a 4-byte boundary */
#define kAlpha1555High      0x80        /* bit 15 of a 1555 pixel, in its high byte */

typedef struct WinBitmap {              /* Win32 BITMAP */
    int32_t bmType;
    int32_t bmWidth;
    int32_t bmHeight;
    int32_t bmWidthBytes;
    unsigned short bmPlanes;
    unsigned short bmBitsPixel;
    void *bmBits;
} WinBitmap;

__declspec(dllimport) int __stdcall GetObjectA(HGDIOBJ object, int size, void *out);

static uint32_t ceGdiplusToken;

static void StartupGdiplus(void)
{
    GdiplusStartupInput input;

    if (ceGdiplusToken != 0)
        return;
    input.GdiplusVersion = kGdiplusVersion;
    input.DebugEventCallback = NULL;
    input.SuppressBackgroundThread = 0;
    input.SuppressExternalCodecs = 0;
    GdiplusStartup(&ceGdiplusToken, &input, NULL);
}

static int PixelFormatOf(int32_t pixelSize)
{
    switch (pixelSize) {
    case 16:
        return PixelFormat16bppRGB555;
    case 24:
        return PixelFormat24bppRGB;
    default:
        return PixelFormat32bppRGB;
    }
}

/* F10: srcRect of src, scaled smoothly into dstRect of dst's own pixels */
static void DrawBitmap(GpBitmap *src, PixMapPtr dst, const Rect *srcRect, const Rect *dstRect)
{
    GpBitmap *target;
    GpGraphics *graphics;

    target = NULL;
    GdipCreateBitmapFromScan0(dst->image.Width, dst->image.Height, dst->image.RowBytes,
                              PixelFormatOf(dst->pixelSize), dst->image.ImagePtr, &target);
    graphics = NULL;
    GdipGetImageGraphicsContext(target, &graphics);
    GdipSetInterpolationMode(graphics, InterpolationModeHighQualityBicubic);
    GdipSetPixelOffsetMode(graphics, PixelOffsetModeHighQuality);
    GdipDrawImageRectRectI(graphics, src,
                           dstRect->left, dstRect->top,
                           dstRect->right - dstRect->left, dstRect->bottom - dstRect->top,
                           srcRect->left, srcRect->top,
                           srcRect->right - srcRect->left, srcRect->bottom - srcRect->top,
                           UnitPixel, NULL, NULL, NULL);
    GdipDeleteGraphics(graphics);
    GdipDisposeImage(target);
}

/* F10: GDI+ needs rows of a multiple of 4 bytes; any other source is drawn from an aligned copy */
static void Blit16(PixMapPtr src, PixMapPtr dst, Rect *srcRect, Rect *dstRect, int alpha)
{
    GpBitmap *bitmap;
    unsigned char *buffer;
    unsigned char *out;
    unsigned char *in;
    int format;
    int32_t stride;
    int32_t y;

    StartupGdiplus();
    format = alpha ? PixelFormat16bppARGB1555 : PixelFormat16bppRGB555;
    stride = src->image.RowBytes;
    bitmap = NULL;
    if (stride % kGdipRowAlign != 0) {
        stride += kGdipRowAlign - stride % kGdipRowAlign;
        buffer = malloc(stride * src->image.Height);
        out = buffer;
        in = src->image.ImagePtr;
        for (y = 0; y < src->image.Height; y++) {
            memcpy(out, in, src->image.RowBytes);
            out += stride;
            in += src->image.RowBytes;
        }
        GdipCreateBitmapFromScan0(src->image.Width, src->image.Height, stride, format, buffer,
                                  &bitmap);
        DrawBitmap(bitmap, dst, srcRect, dstRect);
        GdipDisposeImage(bitmap);
        free(buffer);
    } else {
        GdipCreateBitmapFromScan0(src->image.Width, src->image.Height, stride, format,
                                  src->image.ImagePtr, &bitmap);
        DrawBitmap(bitmap, dst, srcRect, dstRect);
        GdipDisposeImage(bitmap);
    }
}

void CE_Blit16(PixMapPtr src, PixMapPtr dst, Rect *srcRect, Rect *dstRect)
{
    Blit16(src, dst, srcRect, dstRect, 0);
}

/* F10: GDI+ keeps a pixel as B, G, R; the source has R, G, B, so an aligned copy has them swapped */
void CE_Blit24(PixMapPtr src, PixMapPtr dst, Rect *srcRect, Rect *dstRect)
{
    GpBitmap *bitmap;
    unsigned char *buffer;
    unsigned char *out;
    unsigned char *in;
    int32_t stride;
    int32_t x;
    int32_t y;

    StartupGdiplus();
    stride = src->image.RowBytes;
    if (stride % kGdipRowAlign != 0)
        stride += kGdipRowAlign - stride % kGdipRowAlign;
    buffer = malloc(stride * src->image.Height);
    out = buffer;
    in = src->image.ImagePtr;
    for (y = 0; y < src->image.Height; y++) {
        for (x = 0; x < src->image.Width; x++) {
            out[x * 3 + 0] = in[x * 3 + 2];
            out[x * 3 + 1] = in[x * 3 + 1];
            out[x * 3 + 2] = in[x * 3 + 0];
        }
        out += stride;
        in += src->image.RowBytes;
    }
    bitmap = NULL;
    GdipCreateBitmapFromScan0(src->image.Width, src->image.Height, stride,
                              PixelFormat24bppRGB, buffer, &bitmap);
    DrawBitmap(bitmap, dst, srcRect, dstRect);
    GdipDisposeImage(bitmap);
    free(buffer);
}

void CE_Blit32(PixMapPtr src, PixMapPtr dst, Rect *srcRect, Rect *dstRect)
{
    GpBitmap *bitmap;

    StartupGdiplus();
    bitmap = NULL;
    GdipCreateBitmapFromScan0(src->image.Width, src->image.Height, src->image.RowBytes,
                              PixelFormat32bppRGB, src->image.ImagePtr, &bitmap);
    DrawBitmap(bitmap, dst, srcRect, dstRect);
    GdipDisposeImage(bitmap);
}

/* F10: a black pixel of the mask makes the source's pixel opaque, in the source itself; maskRect is
   unused */
void CE_Blit16Mask(PixMapPtr src, PixMapPtr mask, PixMapPtr dst, Rect *srcRect,
                   Rect *maskRect, Rect *dstRect)
{
    unsigned char *pixels;
    unsigned char *maskPixels;
    int32_t x;
    int32_t y;

    pixels = src->image.ImagePtr;
    maskPixels = mask->image.ImagePtr;
    for (y = 0; y < src->image.Height; y++) {
        for (x = 0; x < src->image.Width; x++) {
            if (maskPixels[y * mask->image.RowBytes + x * 2] == 0)
                pixels[y * src->image.RowBytes + x * 2 + 1] |= kAlpha1555High;
        }
    }
    Blit16(src, dst, srcRect, dstRect, 1);
}

/* F11: takes the length of a row from the bitmap, which rounds it up to 4 bytes: pictures of an odd width are straight */
short CE_NewGWorld(CGrafPtr *out, int depth, const Rect *bounds, void *theGDH)
{
    WinBitmap bm;
    short err;

    err = NewGWorld(out, depth, bounds, theGDH);
    GetObjectA((*out)->pix.bitmap, sizeof(bm), &bm);
    (*out)->pix.image.RowBytes = bm.bmWidthBytes;
    return err;
}

#endif
