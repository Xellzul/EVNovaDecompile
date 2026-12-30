// COMPILE: -opt level=2,intrinsics,space -enum min -align 8 -Cpp_exceptions off
// COMPILER: mwccsym2 2.4.7 build 335 + MSL 2001
// COMPILE-WHY: AmbrosiaTools' line

#include <stddef.h>
#include "burgertypes.h"
#include "burgerplat.h"
#include "burger.h"
#include "ambrosia.h"

typedef struct GIFScreen {
    unsigned short width;
    unsigned short height;
    unsigned char bits;
    unsigned char resolution;
    unsigned char background;
    unsigned char hasMap;
    short mapSize;
    unsigned char map[256 * 3];
} GIFScreen;

typedef struct GIFImage {
    unsigned short top;
    unsigned short left;
    unsigned short width;
    unsigned short height;
    unsigned char bits;
    unsigned char transparent;
    unsigned char hasTransparent;
    unsigned char interlaced;
    unsigned char hasMap;
    short mapSize;
    unsigned char map[256 * 3];
} GIFImage;

#define kLzwCodes           4096
#define kLzwMaxBits         12

/* allocated with room for a row of pixels after it */
typedef struct GIFCodeReader {
    short codeSize;
    short maxCode;
    short clearCode;
    short endCode;
    short firstFree;
    short freeCode;
    short bitsLeft;
    unsigned char blockLeft;
    unsigned char current;
    unsigned char block[260];
    unsigned char *next;
    unsigned short prefix[kLzwCodes];
    unsigned char suffix[kLzwCodes];
    unsigned char stack[kLzwCodes];
    unsigned char row[4];
} GIFCodeReader;

/* where the decoded rows go */
typedef struct GIFRows {
    unsigned char transparent;
    unsigned char hasTransparent;
    unsigned char interlaced;
    unsigned short pass;
    unsigned short width;
    unsigned short height;
    unsigned short column;
    unsigned short row;
    unsigned short rowsDone;
    ULong pixelsLeft;         /* the encoder's */
    const ITPalette *palette; /* the encoder's; 0: the image's own */
} GIFRows;

#define kGifSignatureSize   6
#define kGifImageSeparator  ','
#define kGifExtension       '!'
#define kGifGraphicControl  0xf9
#define kGifHasTransparent  0x01
#define kGifMapBits         0x07
#define kGifResolution      0x70
#define kGifInterlaced      0x40
#define kGifHasMap          0x80
#define kGifPasses          4
#define kFormatGif          0x47494666 /* 'GIFf' */

static int32_t _ReadByte(ITStream *stream, unsigned char *b);
static int32_t _ReadVersion(ITStream *stream, char *signature);
static int32_t _ReadScreenHeader(ITStream *stream, GIFScreen *screen);
static int32_t _ReadImageHeader(ITStream *stream, GIFImage *image);
static int32_t _ReadNextCode(ITStream *stream, GIFCodeReader *r, short *code);
static int32_t _WriteImageLine(GIFRows *rows, ITImage *image, const unsigned char *pixels, short count);
static int32_t _LZW_Decompress(GIFRows *rows, ITStream *stream, ITImage *image);

static char kSignature87[] = "GIF87a";
static char kSignature89[] = "GIF89a";

// FUNCTION: EVNOVA 0x00513794
unsigned char GIF_CheckFileType(const void *buffer, ULong size)
{
    char signature[kGifSignatureSize + 2];

    if (size >= kGifSignatureSize) {
        MemoryCopy(signature, buffer, kGifSignatureSize);
        signature[kGifSignatureSize] = 0;
        if (StringCompare(signature, kSignature87) == 0)
            return 1;
        if (StringCompare(signature, kSignature89) == 0)
            return 1;
    }
    return 0;
}

/* 0x00579b18 / 0x00579b20: each interlace pass's row step and first row */
static unsigned short gDT_GifRowStep[kGifPasses] = { 8, 8, 4, 2 };
static unsigned short gDT_GifRowStart[kGifPasses] = { 0, 4, 2, 1 };

/* 0x00579b28: the low n bits, n = 0..16 */
static ULong gDT_GifCodeMask[17] = {
    0x0000, 0x0001, 0x0003, 0x0007, 0x000f, 0x001f, 0x003f, 0x007f, 0x00ff,
    0x01ff, 0x03ff, 0x07ff, 0x0fff, 0x1fff, 0x3fff, 0x7fff, 0xffff
};

/* the first image alone, over its own colour map or the global one */
// FUNCTION: EVNOVA 0x005137eb
#line 41
int32_t GIF_Decode(ITStream *stream, ITImage **imageOut, ITImage **maskOut,
                  ITTransparent *trans, ITBackground *bg)
{
    int32_t err;
    unsigned short mapSize;
    unsigned char locked;
    char signature[kGifSignatureSize + 2];
    ITRect bounds;
    ITPalette palette;
    GIFScreen screen;
    GIFImage image;
    GIFRows rows;
    unsigned char *map;
    unsigned short depth;
    ULong i;

    err = 0;
    locked = 0;
    ASSERT(stream != 0);
    ASSERT(imageOut != 0);
    *imageOut = NULL;
    if (maskOut != NULL)
        *maskOut = NULL;
    if (trans != NULL)
        DT_AlphaInfoDefaults(trans);
    if (bg != NULL)
        DT_FileInfoDefaults(bg);

    THROW_ERR(_ReadVersion(stream, signature));


    THROW_IF(StringCompare(signature, kSignature87) != 0 && StringCompare(signature, kSignature89) != 0, kDTErrNotImage);
    THROW_ERR(_ReadScreenHeader(stream, &screen));
    THROW_ERR(_ReadImageHeader(stream, &image));
    if (image.hasMap) {
        mapSize = image.mapSize;
        map = image.map;
        depth = (1 << image.bits) <= mapSize ? image.bits : kIndexedDepth;
    } else if (screen.hasMap) {
        mapSize = screen.mapSize;
        map = screen.map;
        depth = (1 << screen.bits) <= mapSize ? screen.bits : kIndexedDepth;
    } else {
#line 89
        THROW(kDTErrNotImage);
    }

    rows.hasTransparent = AsByte(!StringCompare(signature, kSignature89) &&
                                 (screen.hasMap || image.hasTransparent)); /* BUG: a global map alone does not make the background colour transparent */
    rows.transparent = image.hasTransparent ? image.transparent : screen.background;
    rows.interlaced = image.interlaced;
    rows.pass = 0;
    rows.column = rows.row = 0;
    rows.rowsDone = 0;
    rows.height = image.height;
    rows.width = image.width;
    rows.palette = 0;
    DT_SetRect(&bounds, image.left, image.top, image.left + image.width,
                 image.top + image.height);
    palette.count = mapSize;
    for (i = 0; i < mapSize; i++) {
        palette.entry[i].alpha = 0xff;
        palette.entry[i].red = map[i * 3];
        palette.entry[i].green = map[i * 3 + 1];
        palette.entry[i].blue = map[i * 3 + 2];
    }
    if (rows.hasTransparent)
        palette.entry[rows.transparent].alpha = 0;
#line 120
    THROW_IF((*imageOut = DT_ImageCreate(&bounds, kIndexedDepth, &palette)) == NULL, kATErrNoMemory);
    THROW_ERR(DT_ImageLock(*imageOut, NULL, NULL, NULL));
    locked = 1;
    if (bg != NULL) {
        bg->format = kFormatGif;
        bg->interlaced = AsByte(rows.interlaced);
#if NOVA_VER > 10008
        bg->gamma = 0.0;
#endif
    }
    if (trans != NULL && rows.hasTransparent) {
        trans->mode = kTransparentKey;
        trans->key.alpha = rows.transparent;
    }
#line 142
    THROW_ERR(_LZW_Decompress(&rows, stream, *imageOut));
done:
    if (locked)
        DT_ImageUnlock(*imageOut, NULL);
    if (err != 0 && *imageOut != NULL) {
        DT_ImageDispose(*imageOut);
        *imageOut = NULL;
    }
    return err;
}

// FUNCTION: EVNOVA 0x00513bb1
#line 161
static int32_t _LZW_Decompress(GIFRows *rows, ITStream *stream, ITImage *image)
{
    int32_t err;
    GIFCodeReader *d;
    short bad;
    unsigned char *sp;
    unsigned char *out;
    short firstChar;
    unsigned char codeSize;
    short code;
    short cur;
    short oldCode;
    short left;

    err = 0;
    d = NULL;
    bad = 0;
    ASSERT(rows != 0);
    ASSERT(image != 0);
    ASSERT(stream != 0);


    THROW_ERR(_ReadByte(stream, &codeSize));

    THROW_IF(codeSize < 2 || codeSize > 9, kDTErrNotImage);
#line 189
    THROW_IF((d = MemoryAllocate(sizeof(GIFCodeReader) + rows->width)) == NULL, kATErrNoMemory);
    d->codeSize = codeSize + 1;
    d->maxCode = 1 << d->codeSize;
    d->clearCode = 1 << codeSize;
    d->endCode = d->clearCode + 1;
    d->freeCode = d->firstFree = d->endCode + 1;
    d->blockLeft = d->bitsLeft = 0;
    oldCode = firstChar = 0;
    sp = d->stack;
    out = d->row;
    left = rows->width;

    while ((err = _ReadNextCode(stream, d, &code)) == 0 && code != d->endCode) {
        if (code == d->clearCode) {
            d->codeSize = codeSize + 1;
            d->freeCode = d->firstFree;
            d->maxCode = 1 << d->codeSize;
            do {
                err = _ReadNextCode(stream, d, &code);
            } while (err == 0 && code == d->clearCode);
#line 227
            THROW_ERR(err);
            if (code == d->endCode)
                break;
            if (code >= d->freeCode)
                code = 0;
            oldCode = firstChar = code;
            *out++ = code;
            if (--left == 0) {
#line 246
                THROW_ERR(_WriteImageLine(rows, image, d->row, rows->width));
                out = d->row;
                left = rows->width;
            }
            continue;
        }
        cur = code;
        if (cur >= d->freeCode) {
            if (cur > d->freeCode)
                bad++;
            cur = oldCode;
            *sp++ = firstChar;
        }
        while (cur >= d->firstFree) {
            *sp++ = d->suffix[cur];
            cur = d->prefix[cur];
        }
        *sp++ = cur;
        if (d->freeCode < d->maxCode) {
            d->suffix[d->freeCode] = firstChar = cur;
            d->prefix[d->freeCode++] = oldCode;
            oldCode = code;
        }
        if (d->freeCode >= d->maxCode && d->codeSize < kLzwMaxBits) {
            d->maxCode <<= 1;
            d->codeSize++;
        }
        while (sp > d->stack) {
            *out++ = *--sp;
            if (--left == 0) {
#line 301
                THROW_ERR(_WriteImageLine(rows, image, d->row, rows->width));
                out = d->row;
                left = rows->width;
            }
        }
    }

    THROW_ERR(err);
    if (left != rows->width)
#line 313
        THROW_ERR(_WriteImageLine(rows, image, d->row, rows->width - left));
    THROW_IF(bad > 0, kDTErrNotImage);
done:
    if (d != NULL)
        MemoryDeallocate(d);
    return err;
}

// FUNCTION: EVNOVA 0x00513ebd
static int32_t _ReadByte(ITStream *stream, unsigned char *b)
{
    return DT_BufferRead(stream, b, 1);
}

/* little-endian */
// FUNCTION: EVNOVA 0x00513ed0
#line 335
static int32_t _ReadWord(ITStream *stream, unsigned short *w)
{
    int32_t err;

    err = 0;
    THROW_ERR(DT_BufferRead(stream, w, 2));
    FixLE16(*w);
done:
    return err;
}

// FUNCTION: EVNOVA 0x00513eef
static int32_t _ReadData(ITStream *stream, unsigned char *dst, ULong count)
{
    return DT_BufferRead(stream, dst, count);
}

// FUNCTION: EVNOVA 0x00513f04
#line 359
static int32_t _ReadVersion(ITStream *stream, char *signature)
{
    int32_t err;

    err = 0;
    THROW_ERR(DT_BufferRead(stream, signature, kGifSignatureSize));
    signature[kGifSignatureSize] = 0;
done:
    return err;
}

// FUNCTION: EVNOVA 0x00513f2d
#line 374
static int32_t _ReadScreenHeader(ITStream *stream, GIFScreen *screen)
{
    int32_t err;
    unsigned char flags;

    err = 0;
    THROW_ERR(_ReadWord(stream, &screen->width));
    THROW_ERR(_ReadWord(stream, &screen->height));


    THROW_ERR(_ReadByte(stream, &flags));
    screen->resolution = ((flags & kGifResolution) >> 4) + 1;
    screen->bits = (flags & kGifMapBits) + 1;
    screen->mapSize = 1 << screen->bits;
    screen->hasMap = AsByte(flags & kGifHasMap);


    THROW_ERR(_ReadByte(stream, &screen->background));


    THROW_ERR(_ReadByte(stream, &flags));


    if (screen->hasMap != 0)
        THROW_ERR(_ReadData(stream, screen->map, screen->mapSize * 3));
done:
    return err;
}

/* past the extensions; of those only a graphic control's transparent index is kept */
// FUNCTION: EVNOVA 0x00513ff7
#line 410
static int32_t _ReadImageHeader(ITStream *stream, GIFImage *image)
{
    int32_t err;
    unsigned char hasTransparent;
    unsigned char transparent;
    unsigned char b;
    unsigned char block[256];

    err = 0;
    hasTransparent = 0;
    transparent = 0;
    while (1) {
        THROW_ERR(_ReadByte(stream, &b));

        if (b == kGifImageSeparator)
            break;
        else if (b == kGifExtension) {

            THROW_ERR(_ReadByte(stream, &b));
            switch (b) {
            case kGifGraphicControl:

                THROW_ERR(_ReadByte(stream, &b));

                THROW_ERR(_ReadData(stream, block, b + 1));
                if (b >= 4 && (block[0] & kGifHasTransparent) != 0) {
                    transparent = block[3];
                    hasTransparent = 1;
                }
                break;
            default:
                THROW_ERR(_ReadByte(stream, &b));
                while (b != 0) {

                    THROW_ERR(_ReadData(stream, block, b));
                    THROW_ERR(_ReadByte(stream, &b));
                }
                break;
            }
        }
    }
#line 453
    THROW_ERR(_ReadWord(stream, &image->left));
    THROW_ERR(_ReadWord(stream, &image->top));
    THROW_ERR(_ReadWord(stream, &image->width));
    THROW_ERR(_ReadWord(stream, &image->height));


    THROW_ERR(_ReadByte(stream, &b));
    image->bits = (b & kGifMapBits) + 1;
    image->mapSize = 1 << image->bits;
    image->interlaced = AsByte(b & kGifInterlaced);
    image->hasMap = AsByte(b & kGifHasMap);
    image->transparent = transparent;
    image->hasTransparent = hasTransparent;


    if (image->hasMap != 0)
        THROW_ERR(_ReadData(stream, image->map, image->mapSize * 3));
done:
    return err;
}

/* low bit first, across the data sub-blocks */
// FUNCTION: EVNOVA 0x005141b8
#line 480
static int32_t _ReadNextCode(ITStream *stream, GIFCodeReader *r, short *code)
{
    int32_t err;
    ULong bits;

    err = 0;
    if (r->bitsLeft == 0) {
        if (r->blockLeft <= 0) {
            r->next = r->block;
            THROW_ERR(_ReadByte(stream, &r->blockLeft));

            THROW_ERR(_ReadData(stream, r->block, r->blockLeft));
        }
        r->current = *r->next++;
        r->bitsLeft = 8;
        r->blockLeft--;
    }
    bits = r->current >> (8 - r->bitsLeft);
    while (r->codeSize > r->bitsLeft) {
        if (r->blockLeft <= 0) {
            r->next = r->block;
#line 505
            THROW_ERR(_ReadByte(stream, &r->blockLeft));

            THROW_ERR(_ReadData(stream, r->block, r->blockLeft));
        }
        r->current = *r->next++;
        bits |= r->current << r->bitsLeft;
        r->bitsLeft += 8;
        r->blockLeft--;
    }
    r->bitsLeft -= r->codeSize;
    bits &= gDT_GifCodeMask[r->codeSize];
    *code = bits;
done:
    return err;
}

/* `count' is ignored */
// FUNCTION: EVNOVA 0x005142be
#line 529
static int32_t _WriteImageLine(GIFRows *rows, ITImage *image, const unsigned char *pixels, short count)
{
    int32_t err;

    err = 0;
    THROW_IF(rows->rowsDone >= rows->height, kDTErrBadImage);
    if (!rows->interlaced) {
        DT_ImageSetRawPixels(image, NULL, rows->row, pixels);
        rows->row++;
        rows->rowsDone++;
    } else {
        if (rows->rowsDone++ != 0)
            rows->row += gDT_GifRowStep[rows->pass];
        if (rows->row >= rows->height) {
            rows->pass++;
            if (rows->pass < kGifPasses)
                rows->row = gDT_GifRowStart[rows->pass];
        }
        DT_ImageSetRawPixels(image, NULL, rows->row, pixels);
    }
done:
    return err;
}
