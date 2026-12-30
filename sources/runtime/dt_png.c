// COMPILE: -opt level=2,intrinsics,space -enum min -align 8 -Cpp_exceptions off
// COMPILER: mwccsym2 2.4.7 build 335 + MSL 2001
// COMPILE-WHY: AmbrosiaTools' line
/* PNG files through libpng 1.2.7 */

#include <stddef.h>
#include "png.h"
#include "burgertypes.h"
#include "burgerplat.h"
#include "burger.h"
#include "ambrosia.h"

#define kPngSignatureBytes  4
#define kFormatPng          0x504e4766        /* 'PNGf' */
#define kScreenGamma        2.2
#if TARGET_OS_MAC
#define kDisplayGamma       1.7
#else
#define kDisplayGamma       kScreenGamma
#endif
#define kFormatDirect       0x8888
#define kDirectDepth        32
#define kMaxImageSide       4096
#define kMetresPerInch      0.0254
#define kPointsPerInch      72.0
#define kPpmAt72Dpi         2835              /* 72 dpi in pixels per metre */
#define kMicronsPerInch     25400.0
#if TARGET_OS_MAC
#define kAlphaSide          PNG_FILLER_BEFORE /* the Mac's pixels are ARGB */
#define PixelAlpha(p, x)    (((ITColor *)(p))[x].alpha)
#else
#define kAlphaSide          PNG_FILLER_AFTER  /* Windows' are BGRA */
#define PixelAlpha(p, x)    ((p)[(x) * 4 + 3])
#endif

static png_voidp DT_png_malloc(png_structp png_ptr, png_size_t size)
{
    png_voidp ptr;

    ptr = MemoryAllocate(size);
    if (ptr == NULL)
        png_error(png_ptr, "Out of memory.");
    return ptr;
}

static void DT_png_free(png_structp png_ptr, png_voidp ptr)
{
    if (ptr != NULL)
        MemoryDeallocate(ptr);
}

/* the authors' name, though libpng has a png_default_read_data too; DT_png_read_data in 1.1.1 */
// FUNCTION: EVNOVA 0x0051491d
static void png_default_read_data(png_structp png_ptr, png_bytep data, png_size_t length)
{
    int32_t err;

    err = 0;
    err = DT_BufferRead(png_ptr->io_ptr, data, length);
    if (err != 0)
        png_error(png_ptr, "Read Error");
}

/* DT_png_write_data and DT_png_flush in 1.1.1's framework */
static void png_default_write_data(png_structp png_ptr, png_bytep data, png_size_t length)
{
    int32_t err;

    err = 0;
    err = DT_BufferWrite(png_ptr->io_ptr, data, length);
    if (err != 0)
        png_error(png_ptr, "Write Error");
}

static void png_default_flush(png_structp png_ptr)
{
}

// FUNCTION: EVNOVA 0x0051494c
unsigned char PNG_CheckFileType(const void *buffer, ULong size)
{
    if (size >= kPngSignatureBytes && png_sig_cmp((png_bytep)buffer, 0, kPngSignatureBytes) == 0)
        return 1;
    return 0;
}

/* palettes and greys in 8 bits, colour in 32, alpha in a mask; then the pHYs aspect and the oFFs offsets */
// FUNCTION: EVNOVA 0x0051496d
#line 65
int32_t PNG_Decode(ITStream *stream, ITImage **imageOut, ITImage **maskOut,
                  ITTransparent *trans, ITBackground *bg)
{
    int32_t err;
    png_structp png_ptr;
    png_infop info_ptr;
    png_uint_32 width;
    png_uint_32 height;
    int bit_depth;
    int color_type;
    int interlace_type;
    int intent;
    int num_trans;
    int passes;
#if NOVA_VER > 10006
    png_bytep trans_alpha;
    png_color_16p trans_values;
#endif
    png_color_16 my_background;
    png_color_16p image_background;
    double screen_gamma;
    double image_gamma;
    ITPixelInfo info;
    ITPalette palette;
#if NOVA_VER > 10006
    ITColor transColor;
#endif
    ITRect bounds;
    png_bytepp rows;
    unsigned char locked;
#if NOVA_VER > 10006
    int32_t transMode;
#endif
    ULong format;
    ITImage *noMask;
    int i;
    int j;
#if NOVA_VER > 10006
    int32_t best;
#endif
    int32_t x;
    int32_t y;
    float hScale;
    float vScale;
    float ratio;
    float scale;
    unsigned char first;

    err = 0;
    png_ptr = NULL;
    info_ptr = NULL;
    num_trans = 0;
#if NOVA_VER > 10006
    trans_alpha = NULL;
#endif
    image_background = &my_background;
    rows = NULL;
    locked = 0;
#if NOVA_VER > 10006
    transMode = kTransparentNone;
#endif
#line 156
    ASSERT(stream != 0);
    ASSERT(imageOut != 0);
    *imageOut = NULL;
    if (maskOut != NULL)
        *maskOut = NULL;
    if (trans != NULL)
        DT_AlphaInfoDefaults(trans);
    if (bg != NULL)
        DT_FileInfoDefaults(bg);

#if TARGET_OS_MAC && NOVA_VER > 10008
    THROW_IF((png_ptr = png_create_read_struct_2(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL, NULL, DT_png_malloc,
                                                 DT_png_free)) == NULL,
        kATErrNoMemory);
#else
#line 169
    THROW_IF((png_ptr = png_create_read_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL)) == NULL, kATErrNoMemory);


#endif
    THROW_IF((info_ptr = png_create_info_struct(png_ptr)) == NULL, kATErrNoMemory);
#line 177
    THROW_ERR_AS(setjmp(png_ptr->jmpbuf), kDTErrBadImage);
    png_set_read_fn(png_ptr, stream, png_default_read_data);
    png_read_info(png_ptr, info_ptr);
    png_get_IHDR(png_ptr, info_ptr, &width, &height, &bit_depth, &color_type,
                 &interlace_type, NULL, NULL);

    screen_gamma = kDisplayGamma;
    if (bg != NULL) {
        bg->format = kFormatPng;
        if (png_get_bKGD(png_ptr, info_ptr, &image_background)) {
            bg->hasColor = 1;
            if ((color_type & PNG_COLOR_MASK_COLOR) != 0) {
                bg->color.alpha = 0xff;
                bg->color.red = image_background->red; /* BUG: right for samples of 8 bits alone */
                bg->color.green = image_background->green;
                bg->color.blue = image_background->blue;
            } else {
                bg->color.alpha = 0xff;
                bg->color.red = image_background->gray;
                bg->color.green = image_background->gray;
                bg->color.blue = image_background->gray;
            }
        }
        if (png_get_sRGB(png_ptr, info_ptr, &intent)) {
            png_set_sRGB(png_ptr, info_ptr, intent);
            bg->gamma = kScreenGamma;
        } else if (png_get_gAMA(png_ptr, info_ptr, &image_gamma)) {
            png_set_gamma(png_ptr, screen_gamma, image_gamma);
            bg->gamma = 1.0 / image_gamma;
        } else {
            bg->gamma = kScreenGamma;
            image_gamma = 1.0 / bg->gamma;
            png_set_gamma(png_ptr, screen_gamma, image_gamma);
        }
    } else {
        if (png_get_sRGB(png_ptr, info_ptr, &intent)) {
            png_set_sRGB(png_ptr, info_ptr, intent);
        } else {
            image_gamma = 1.0 / screen_gamma;
            if (png_get_gAMA(png_ptr, info_ptr, &image_gamma))
                png_set_gamma(png_ptr, screen_gamma, image_gamma);
            else
                png_set_gamma(png_ptr, screen_gamma, 1.0 / kScreenGamma);
        }
    }

#if NOVA_VER > 10006
    if ((color_type == PNG_COLOR_TYPE_GRAY || color_type == PNG_COLOR_TYPE_RGB) &&
        png_get_valid(png_ptr, info_ptr, PNG_INFO_tRNS)) {
        png_set_expand(png_ptr);
        color_type |= PNG_COLOR_MASK_ALPHA;
    }
#endif
    switch (color_type) {
    case PNG_COLOR_TYPE_PALETTE: {
        int num_palette;
#if NOVA_VER <= 10006
        png_bytep trans_alpha = NULL;
#endif
        png_colorp palette_ptr;
        png_uint_16p histogram;
#if NOVA_VER <= 10006
        png_color_16p trans_values;
#endif

        palette_ptr = NULL;
        histogram = NULL;
#line 261
        THROW_IF(!png_get_PLTE(png_ptr, info_ptr, &palette_ptr, &num_palette), kDTErrInternal);
        png_get_hIST(png_ptr, info_ptr, &histogram);
        png_set_dither(png_ptr, palette_ptr, num_palette, 1 << bit_depth, histogram, 0);
        for (i = 0; i < num_palette; i++) {
            palette.entry[i].alpha = 0xff;
            palette.entry[i].red = palette_ptr[i].red;
            palette.entry[i].green = palette_ptr[i].green;
            palette.entry[i].blue = palette_ptr[i].blue;
        }
        for (; i < 1 << bit_depth; i++) {
            palette.entry[i].alpha = 0xff;
            palette.entry[i].red = 0;
            palette.entry[i].green = 0;
            palette.entry[i].blue = 0;
        }
#if NOVA_VER <= 10006
        if (png_get_tRNS(png_ptr, info_ptr, &trans_alpha, &num_trans, &trans_values)) {
            for (i = 0; i < num_trans; i++)
                palette.entry[i].alpha = trans_alpha[i];
        }
#else
        if (png_get_tRNS(png_ptr, info_ptr, &trans_alpha, &num_trans, &trans_values) &&
            num_trans != 0) {
            for (i = best = 0; i < num_trans; i++) {
                palette.entry[i].alpha = trans_alpha[i];
                if (palette.entry[best].alpha < palette.entry[i].alpha)
                    best = i;
            }
            if (palette.entry[best].alpha != 0xff) {
                transMode = kTransparentKey;
                transColor = palette.entry[best];
            }
        }
#endif
        if (bit_depth < 8)
            png_set_packing(png_ptr);
        format = kIndexedDepth;
        break;
    }
    case PNG_COLOR_TYPE_GRAY: {
        png_color grey_palette[256];
        int count;
        int32_t step;
        int32_t bump;

        if (bit_depth < 8)
            png_set_packing(png_ptr);
        if (bit_depth == 16) {
            png_set_strip_16(png_ptr);
            bit_depth = 8;
        }
        count = 1 << bit_depth;
        step = 0xff / (count - 1);
        bump = step % 2 != 0 ? 0L : 1L;
        for (j = 0; j < count / 2; j++) {
            palette.entry[j].alpha = 0xff;
            palette.entry[j].red = palette.entry[j].green = palette.entry[j].blue =
                grey_palette[j].red = grey_palette[j].green = grey_palette[j].blue =
                j * step;
        }
        for (; j < count; j++) {
            palette.entry[j].alpha = 0xff;
            palette.entry[j].red = palette.entry[j].green = palette.entry[j].blue =
                grey_palette[j].red = grey_palette[j].green = grey_palette[j].blue =
                j * step + bump;
        }
        for (; j < 1 << bit_depth; j++) {
            palette.entry[j].alpha = 0xff;
            palette.entry[j].red = palette.entry[j].green = palette.entry[j].blue =
                grey_palette[j].red = grey_palette[j].green = grey_palette[j].blue = 0;
        }
        png_set_dither(png_ptr, grey_palette, count, count, NULL, 1);
        format = kIndexedDepth;
        break;
    }
    case PNG_COLOR_TYPE_GRAY_ALPHA:
        if (bit_depth == 16)
            png_set_strip_16(png_ptr);
        if (!png_get_valid(png_ptr, info_ptr, PNG_INFO_tRNS))
            png_set_filler(png_ptr, 0xff, kAlphaSide);
#if TARGET_OS_MAC
        png_set_swap_alpha(png_ptr);
#endif
        png_set_gray_to_rgb(png_ptr);
        bit_depth = kDirectDepth;
        format = kFormatDirect;
#if NOVA_VER > 10006
        transMode = kTransparentMask;
#endif
        break;
    case PNG_COLOR_TYPE_RGB:
    case PNG_COLOR_TYPE_RGB_ALPHA:
        if (bit_depth == 16)
            png_set_strip_16(png_ptr);
#if TARGET_OS_MAC
        png_set_filler(png_ptr, 0xff, kAlphaSide);
        png_set_swap_alpha(png_ptr);
#else
        png_set_bgr(png_ptr);
        png_set_filler(png_ptr, 0xff, kAlphaSide);
#endif
        bit_depth = kDirectDepth;
        format = kFormatDirect;
#if NOVA_VER > 10006
        if ((color_type & PNG_COLOR_MASK_ALPHA) != 0)
            transMode = kTransparentMask;
#endif
        break;
    default:
#line 386
        ASSERT_FAIL(kDTErrInternal);
        break;
    }
    passes = png_set_interlace_handling(png_ptr);
    png_read_update_info(png_ptr, info_ptr);

    DT_SetRect(&bounds, 0, 0, width, height);
    if (bit_depth <= 8) {
        palette.count = 1 << bit_depth;
        bit_depth = 8;
    } else {
        palette.count = 0;
    }
#line 404
    THROW_IF((*imageOut = DT_ImageCreate(&bounds, format, &palette)) == NULL, kATErrNoMemory);
#if NOVA_VER <= 10006
    if (maskOut != NULL && (num_trans != 0 || (color_type & PNG_COLOR_MASK_ALPHA) != 0)) {


        THROW_IF((*maskOut = DT_ImageCreate(&bounds, kIndexedDepth, &gDT_AlphaPalette)) == NULL, kATErrNoMemory);
        if (trans != NULL) {
            trans->mode = kTransparentMask;
            trans->key.alpha = 0xff;
        }
    } else {
        maskOut = &noMask;
        noMask = NULL;
    }
#else
    switch (transMode) {
    case kTransparentNone:
        break;
    case kTransparentMask:
        if (maskOut != NULL) {
            THROW_IF((*maskOut = DT_ImageCreate(&bounds, kIndexedDepth, &gDT_AlphaPalette)) == NULL,
                     kATErrNoMemory);
            if (trans != NULL) {
                trans->mode = kTransparentMask;
                trans->key.alpha = 0xff;
            }
        }
        break;
    case kTransparentKey:
        if (trans != NULL) {
            trans->mode = kTransparentKey;
            trans->key = transColor;
        }
        break;
    }
    if (maskOut == NULL) {
        maskOut = &noMask;
        noMask = NULL;
    }
#endif
#line 419
    THROW_ERR(DT_ImageLock(*imageOut, *maskOut, &info, NULL));
    locked = 1;
#line 426
    THROW_IF((rows = MemoryAllocate(height * sizeof(png_bytep))) == NULL, kATErrNoMemory);
    for (y = 0; y < height; y++)
        rows[y] = (png_bytep)info.bits + y * info.rowBytes;
    png_read_image(png_ptr, rows);
    png_read_end(png_ptr, info_ptr);

    if (info.otherBits != NULL) {
        unsigned char *src;
        unsigned char *dst;
        ULong srcRowBytes;
        ULong dstRowBytes;

        src = info.bits;
        dst = info.otherBits;
        srcRowBytes = info.rowBytes;
        dstRowBytes = info.otherRowBytes;
        if (bit_depth == 8) {
            for (y = 0; y < height; y++) {
                for (x = 0; x < width; x++)
                    dst[x] = palette.entry[src[x]].alpha;
                src += srcRowBytes;
                dst += dstRowBytes;
            }
        } else {
            for (y = 0; y < height; y++) {
                for (x = 0; x < width; x++)
                    dst[x] = PixelAlpha(src, x);
                src += srcRowBytes;
                dst += dstRowBytes;
            }
        }
    }

    if ((info_ptr->valid & PNG_INFO_pHYs) != 0 && info_ptr->x_pixels_per_unit != 0 &&
        info_ptr->y_pixels_per_unit != 0) {
        hScale = 1.0f;
        vScale = 1.0f;
        ratio = 1.0f;
        scale = 1.0f;
        first = 1;
        ratio = (float)info_ptr->y_pixels_per_unit / (float)info_ptr->x_pixels_per_unit;
        scale = 1.0f;
        switch (info_ptr->phys_unit_type) {
        case PNG_RESOLUTION_UNKNOWN:
            hScale = ratio / scale > 1.0 ? ratio / scale : 1.0;
            vScale = scale / ratio > 1.0 ? scale / ratio : 1.0;
            break;
        case PNG_RESOLUTION_METER:
            if (info_ptr->x_pixels_per_unit != kPpmAt72Dpi)
                hScale = (float)info_ptr->x_pixels_per_unit * kMetresPerInch / kPointsPerInch; /* BUG: 72 / dpi is meant */
            if (info_ptr->y_pixels_per_unit != kPpmAt72Dpi)
                vScale = (float)info_ptr->y_pixels_per_unit * kMetresPerInch / kPointsPerInch; /* BUG: 72 / dpi is meant */
            break;
        default:
#line 490
            TRACE_MSG("Unexpected PNG resolution");
            hScale = vScale = 1.0f;
            break;
        }
        if (hScale != 1.0 || vScale != 1.0) {
            width = ((float)(bounds.right - bounds.left) * hScale + 0.5);
            height = ((float)(bounds.bottom - bounds.top) * vScale + 0.5);
            /* BUG: halving both scales never changes ratio / scale, so an image still 4096 wide or tall hangs here */
            while (width >= kMaxImageSide || height >= kMaxImageSide) {
                hScale = ratio / scale > 1.0 ? ratio / scale : 1.0;
                vScale = scale / ratio > 1.0 ? scale / ratio : 1.0;
                width = ((float)(bounds.right - bounds.left) * hScale + 0.5);
                height = ((float)(bounds.bottom - bounds.top) * vScale + 0.5);


                if (first)
                    TRACE_MSG("Ignoring bogus scale hint");
                first = 0;
                ratio /= 2.0;
                scale /= 2.0;
            }
        }
        if (hScale != 1.0 || vScale != 1.0) {
            bounds.right = bounds.left + width;
            bounds.bottom = bounds.top + height;
            DT_ImageUnlock(*imageOut, *maskOut);
            locked = 0;
#line 520
            THROW_ERR(DT_ImageResize(*imageOut, *maskOut, &bounds));

            THROW_ERR(DT_ImageLock(*imageOut, *maskOut, NULL, NULL));
            locked = 1;
        }
    }

    {
        int32_t dh;
        int32_t dv;

        dh = 0;
        dv = 0;
        if (info_ptr->offset_unit_type == PNG_OFFSET_MICROMETER) {
            dh = ((double)png_get_x_offset_microns(png_ptr, info_ptr) * kPointsPerInch /
                        kMicronsPerInch + 0.5);
            dv = ((double)png_get_y_offset_microns(png_ptr, info_ptr) * kPointsPerInch /
                        kMicronsPerInch + 0.5);
        } else if (info_ptr->offset_unit_type == PNG_OFFSET_PIXEL) {
            dh = png_get_x_offset_pixels(png_ptr, info_ptr);
            dv = png_get_y_offset_pixels(png_ptr, info_ptr);
        }
        if (dh != 0 || dv != 0) {
            DT_ImageUnlock(*imageOut, *maskOut);
            locked = 0;
            DT_RectOffset(DT_ImageGetRect(*imageOut, &bounds), dh, dv);
#line 552
            THROW_ERR(DT_ImageResize(*imageOut, *maskOut, &bounds));

            THROW_ERR(DT_ImageLock(*imageOut, *maskOut, NULL, NULL));
            locked = 1;
        }
    }

done:
    if (png_ptr != NULL)
        png_destroy_read_struct(&png_ptr, info_ptr ? &info_ptr : NULL, NULL);
    if (rows != NULL)
        MemoryDeallocate(rows);
    if (locked)
        DT_ImageUnlock(*imageOut, *maskOut);
    if (err != 0) {
#if NOVA_VER <= 10006
        if (*imageOut != NULL) {
            DT_ImageDispose(*imageOut);
            *imageOut = NULL;
        }
        if (*maskOut != NULL) { /* BUG: maskOut may be NULL */
            DT_ImageDispose(*maskOut);
            *maskOut = NULL;
        }
#else
        if (imageOut != NULL && *imageOut != NULL) {
            DT_ImageDispose(*imageOut);
            *imageOut = NULL;
        }
        if (maskOut != NULL && *maskOut != NULL) {
            DT_ImageDispose(*maskOut);
            *maskOut = NULL;
        }
        if (trans != NULL)
            DT_AlphaInfoDefaults(trans);
        if (bg != NULL)
            DT_FileInfoDefaults(bg);
#endif
    }
    return err;
}

/* save an image as a PNG on a stream */
int32_t PNG_Encode(ITStream *stream, ITImage *image, ITImage *mask, ITTransparent *trans, ITBackground *bg)
{
    int32_t err;
    png_structp png_ptr;
    png_infop info_ptr;
    png_colorp palette;
    ULong height;
    ULong width;
    unsigned short bit_depth;
    unsigned short color_type;
    int pass;
    int passes;
    png_bytep row;
    png_bytepp rows;
    ULong num_palette;
    ULong i;
    unsigned char locked;
    int32_t x;
    int32_t y;
    png_color_8 sig_bit;
    ITPixelInfo info;
    ITColor color;

    err = 0;
    png_ptr = NULL;
    info_ptr = NULL;
    palette = NULL;
    row = NULL;
    rows = NULL;
    locked = 0;
    ASSERT(stream != NULL);
    ASSERT(image != NULL);
    THROW_ERR(DT_ImageLock(image, mask, &info, NULL));
    locked = 1;
#if TARGET_OS_MAC && NOVA_VER > 10008
    THROW_IF((png_ptr = png_create_write_struct_2(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL, NULL,
                                                  DT_png_malloc, DT_png_free)) == NULL,
        kATErrNoMemory);
#else
    THROW_IF((png_ptr = png_create_write_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL)) == NULL,
        kATErrNoMemory);
#endif
    THROW_IF((info_ptr = png_create_info_struct(png_ptr)) == NULL, kATErrNoMemory);
    THROW_ERR_AS(setjmp(png_ptr->jmpbuf), kDTErrBadImage);
    png_set_write_fn(png_ptr, stream, png_default_write_data, png_default_flush);

    /* BUG: more than 256 colours leave both unset */
    if (info.palette == NULL || info.palette->count == 0) {
        bit_depth = 8;
        color_type = PNG_COLOR_TYPE_RGB;
    } else if (info.palette->count <= 2) {
        bit_depth = 1;
        color_type = PNG_COLOR_TYPE_PALETTE;
    } else if (info.palette->count <= 4) {
        bit_depth = 2;
        color_type = PNG_COLOR_TYPE_PALETTE;
    } else if (info.palette->count <= 16) {
        bit_depth = 4;
        color_type = PNG_COLOR_TYPE_PALETTE;
    } else if (info.palette->count <= 256) {
        bit_depth = 8;
        color_type = PNG_COLOR_TYPE_PALETTE;
    } else {
        ASSERT_FAIL(kATErrBadState);
    }
    width = info.bounds.right - info.bounds.left;
    height = info.bounds.bottom - info.bounds.top;
    png_set_IHDR(png_ptr, info_ptr, width, height, bit_depth, color_type,
                 bg != NULL && bg->interlaced ? PNG_INTERLACE_ADAM7 : PNG_INTERLACE_NONE,
                 PNG_COMPRESSION_TYPE_BASE, PNG_FILTER_TYPE_BASE);
    if (color_type & PNG_COLOR_MASK_PALETTE) {
        num_palette = 1 << bit_depth;
        palette = png_malloc(png_ptr, num_palette * sizeof(png_color));
        for (i = 0; i < num_palette; i++) {
            palette[i].red = info.palette->entry[i].red;
            palette[i].green = info.palette->entry[i].green;
            palette[i].blue = info.palette->entry[i].blue;
        }
        png_set_PLTE(png_ptr, info_ptr, palette, num_palette);
    }
    if (info.palette == NULL || info.palette->count == 0) {
        sig_bit.gray = info.depth;
        sig_bit.red = info.channelBits[1];
        sig_bit.green = info.channelBits[2];
        sig_bit.blue = info.channelBits[3];
        sig_bit.alpha = 0;
        png_set_sBIT(png_ptr, info_ptr, &sig_bit);
    }
    if (bg != NULL && bg->gamma != 1.0 && bg->gamma != 0.0)
        png_set_gAMA(png_ptr, info_ptr, 1.0 / bg->gamma);
    png_write_info(png_ptr, info_ptr);
    if (info.palette == NULL || info.palette->count == 0) {
#if TARGET_OS_MAC
        png_set_filler(png_ptr, 0xff, kAlphaSide);
        png_set_swap_alpha(png_ptr);
#else
        png_set_bgr(png_ptr);
        png_set_filler(png_ptr, 0xff, kAlphaSide);
#endif
    }
    if (info.palette != NULL && info.palette->count <= 16)
        png_set_packing(png_ptr);
    png_set_packing(png_ptr); /* whatever the palette */
    if (bg != NULL && bg->interlaced)
        passes = png_set_interlace_handling(png_ptr);
    else
        passes = 1;

    if (info.bytesPerPixel == 2) {
        THROW_IF((rows = MemoryAllocate(sizeof(png_bytep))) == NULL, kATErrNoMemory);
        THROW_IF((row = MemoryAllocate(width * 4)) == NULL, kATErrNoMemory);
        rows[0] = row;
        for (pass = 0; pass < passes; pass++) {
            for (y = 0; y < height; y++) {
                for (x = 0; x < width; x++) {
                    DT_ImageGetRawColor(image, NULL, x, y, &color);
#if TARGET_OS_MAC
                    row[x * 4] = color.alpha;
                    row[x * 4 + 1] = color.red;
                    row[x * 4 + 2] = color.green;
                    row[x * 4 + 3] = color.blue;
#else
                    row[x * 4] = color.blue;
                    row[x * 4 + 1] = color.green;
                    row[x * 4 + 2] = color.red;
                    row[x * 4 + 3] = color.alpha;
#endif
                }
                png_write_rows(png_ptr, rows, 1);
            }
        }
    } else {
        THROW_IF((rows = MemoryAllocate(height * sizeof(png_bytep))) == NULL, kATErrNoMemory);
        for (y = 0; y < height; y++)
            rows[y] = (png_bytep)info.bits + y * info.rowBytes;
        png_write_image(png_ptr, rows);
    }
    png_write_end(png_ptr, info_ptr);
done:
    if (palette != NULL)
        png_free(png_ptr, palette);
    if (png_ptr != NULL)
        png_destroy_write_struct(&png_ptr, info_ptr ? &info_ptr : NULL);
    if (row != NULL)
        MemoryDeallocate(row);
    if (rows != NULL)
        MemoryDeallocate(rows);
    if (locked)
        DT_ImageUnlock(image, mask);
    if (err != 0)
        DT_BufferReset(stream);
    return err;
}
