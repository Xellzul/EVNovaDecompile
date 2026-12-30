// COMPILE: -opt level=2,intrinsics,space -enum min -align 8 -Cpp_exceptions off
// COMPILER: mwccsym2 2.4.7 build 335 + MSL 2001
// COMPILE-WHY: AmbrosiaTools' line

#include <stddef.h>
#include "burgertypes.h"
#include "burgerplat.h"
#include "burger.h"
#include "ambrosia.h"
#include "macport.h"

#if TARGET_OS_MAC && NOVA_VER > 10009
#define IMAGE_RECT imageBounds
#else
#define IMAGE_RECT bounds
#endif

#define kPictFrameOffset    2
#define kPictVersionOp      0x11
#define kPictVersion1       0x01
#define kPictVersion2       0x02
#define kPictVersion2Tail   0xff
#define kPictFileHeader     512

#define kColorTableMax      0xff

#define kPictGamma          1.7
#define kFormatPict         0x50494354    /* 'PICT' */
#define kPatTypeRGB         2             /* a PixPat that is one RGB colour */
#define kPatTypeFull        1
#define kPatRGBSkip         14            /* pat1Data and the RGBColor */
#define kRegionHeader       11            /* read as 11 bytes, the size and bounding box */
#define kRegionData         10

#define kOpBitsRect         0x90
#define kOpBitsRgn          0x91
#define kOpPackBitsRect     0x98
#define kOpPackBitsRgn      0x99
#define kOpDirectBitsRect   0x9a
#define kOpDirectBitsRgn    0x9b
#define kPackMinRowBytes    8             /* narrower rows are always unpacked */
#define kPackCountByte      250           /* wider packed rows carry a word count */
#define kPackTypeDefault    0
#define kPackTypeNone       1
#define kPackTypeNoAlpha    2
#define kPackTypeWords      3
#define kPackTypeChannels   4
#define kTagPackBytes       TagCode('pack')
#define kTagPackWords       TagCode('PACK')

#define HandleBytes(h)  (*(unsigned char **)(h))

/* an opcode entry's length: its data size, or how the size is found */
#define kOpHandler          -1            /* the handler reads it; none is bad data */
#define kOpWordLength       -2            /* a word length, then the data */
#define kOpLongLength       -3            /* a long length, then the data */
#define kOpWordSize         -4            /* a word size counting itself (regions, polygons) */
#define kOpLongSize         -5
#define kOpDHText           -6            /* a byte, then a counted string */
#define kOpDHDVText         -7            /* two bytes, then a counted string */
#define kOpLongText         -8            /* four bytes, then a counted string */
#define kOpLongComment      -9            /* a kind word, then a word length */

#define kPictLastTableOp        0xa1
#define kPictLastWordData       0xaf
#define kPictLastNoData         0xcf
#define kPictLastLongData       0xfe
#define kPictOpEndPic           0x00ff
#define kPictOpVersion          0x02ff
#define kPictOpHeader           0x0c00
#define kPictHeaderLength       24
#define kPictLastReserved       0x7fff
#define kPictLastReservedNoData 0x8000
#define kPictOpCompressedQT     0x8200
#define kPictOpUncompressedQT   0x8201
#define kPictLastOpcode         0xffff
#define kPictSkipChunk          512
#define kPictBlankDepth         32 /* the image of a picture with no bits opcode */

/* QuickDraw's PixMap as the bits opcodes carry it (Fixed resolutions, signed) */
typedef struct PictPixMap {
    int32_t baseAddr;
    unsigned short rowBytes;
    PictRect bounds;
    short pmVersion;
    short packType;
    int32_t packSize;
    int32_t hRes;
    int32_t vRes;
    short pixelType;
    short pixelSize;
    short cmpCount;
    short cmpSize;
    int32_t planeBytes;
    int32_t pmTable;
    int32_t pmReserved;
} PictPixMap;

typedef struct PictState {
    ITRect bounds;
    short version;
#if TARGET_OS_MAC && NOVA_VER > 10009
    ITRect imageBounds;
#endif
    ITImage *image;
    ITImage *mask;
    ITTransparent *trans;
    ITBackground *bg;
    ITPixelInfo info;
    unsigned char locked;
} PictState;

/* a length below 0 is one of the rules above */
struct PictOpcode;
typedef int32_t (*PictHandler)(ITStream *stream, PictState *s, const struct PictOpcode *op,
                            ULong opcode);
typedef struct PictOpcode {
    ULong length;
    PictHandler handler;
#if TARGET_OS_MAC && NOVA_VER > 10009
    unsigned char unsupported; /* the ops that draw: the decoder refuses a picture holding one */
#endif
    const char *name;
} PictOpcode;

/* the debug library alone keeps the names */
#ifdef AT_DEBUG
#define PICT_NAME(name)                name
#else
#define PICT_NAME(name)                ""
#endif
#if TARGET_OS_MAC && NOVA_VER > 10009
#define PICT_OP(length, handler, name) { length, handler, 0, PICT_NAME(name) }
#define PICT_DRAW_OP(length, name)     { length, NULL, 1, PICT_NAME(name) }
#define SET_PICT_OP(op, size, text) \
    (op).length = (size); (op).handler = NULL; (op).unsupported = 0; (op).name = (text)
#else
#define PICT_OP(length, handler, name)  { length, handler, PICT_NAME(name) }
#define PICT_DRAW_OP(length, name)      { length, NULL, PICT_NAME(name) }
#define SET_PICT_OP(op, size, text) \
    (op).length = (size); (op).handler = NULL; (op).name = (text)
#endif

static int32_t _PICT_SkipPixPat(ITStream *stream, PictState *s, const PictOpcode *op, ULong opcode);
static int32_t _PICT_HandleBits(ITStream *stream, PictState *s, const PictOpcode *op, ULong opcode);
#include "../runtime/pictoptable.inc"

// FUNCTION: EVNOVA 0x00515931
#line 218
int32_t _DeferredImageCreate(PictState *s, ULong format,
#if NOVA_VER > 10006
                             const ITPalette *palette,
#endif
                             unsigned char white)
{
    int32_t err;
    ULong x;
    ULong width;
    ULong y;
    ULong height;
    unsigned char *p;

    err = 0;
    ASSERT(s != NULL);

    ASSERT(format == 8 || format == 16 || format == 32);

    ASSERT(s->image == NULL);
#if NOVA_VER <= 10006
#line 241
    THROW_IF((s->image = DT_ImageCreate(&s->bounds, format, NULL)) == NULL, kATErrNoMemory);
#else
    THROW_IF((s->image = DT_ImageCreate(&s->IMAGE_RECT, format, palette)) == NULL, kATErrNoMemory);
#endif
    if (s->bg != NULL) {
        s->bg->format = kFormatPict;
        s->bg->gamma = kPictGamma;
    }


    THROW_ERR(DT_ImageLock(s->image, s->mask, &s->info, NULL));
    s->locked = 1;
    if (white) {
        height = s->IMAGE_RECT.bottom - s->IMAGE_RECT.top;
        width = s->IMAGE_RECT.right - s->IMAGE_RECT.left;
        width *= s->info.bytesPerPixel;
        p = s->info.bits;
        for (y = 0; y < height; y++) {
            for (x = 0; x < width; p[x++] = 0xff)
                ;
            p += s->info.rowBytes;
        }
    }
done:
    return err;
}

// FUNCTION: EVNOVA 0x005159d6
#line 273
void _DeferredImageDispose(PictState *s)
{
    int32_t err;

    err = 0;
    ASSERT(s != NULL);

    ASSERT(s->image == NULL); /* BUG: != is meant */
#if TARGET_OS_MAC && NOVA_VER > 10009
    s->imageBounds = s->bounds;
#endif
    DT_ImageDispose(s->image);
    s->image = NULL;
    if (s->mask != NULL) {
        DT_ImageDispose(s->mask);
        s->mask = NULL;
    }
    if (s->trans != NULL)
        MemoryClear(s->trans, sizeof(*s->trans));
    if (s->bg != NULL)
        MemoryClear(s->bg, sizeof(*s->bg));
    MemoryClear(&s->info, sizeof(s->info));
    s->locked = 0;
}

/* one byte in a version 1 picture, else a word at an even offset */
// FUNCTION: EVNOVA 0x00515a39
#line 350
int32_t _PICT_ReadOpCode(ITStream *stream, unsigned short version, unsigned short *opcode)
{
    int32_t err;
    unsigned char b;
    unsigned short w;

    err = 0;
    ASSERT(stream != NULL);
    ASSERT(opcode != NULL);

    ASSERT(version == kPictVersion1 || version == kPictVersion2);
    if (version == kPictVersion1) {
#line 365
        THROW_ERR(DT_BufferRead(stream, &b, 1));
        *opcode = b;
    } else {
        if ((stream->pos & 1) != 0)
#line 372
            THROW_ERR(DT_BufferRead(stream, &b, 1));
#line 376
        THROW_ERR(DT_BufferRead(stream, &w, 2));
        *opcode = FromBE16(w);
    }
done:
    return err;
}

// FUNCTION: EVNOVA 0x00515ac9
#line 387
int32_t _PICT_ReadRect(ITStream *stream, PictRect *rect)
{
    int32_t err;

    err = 0;
    ASSERT(stream != NULL);
    ASSERT(rect != NULL);


    THROW_ERR(DT_BufferRead(stream, rect, sizeof(*rect)));
    rect->top = FromBE16(rect->top);
    rect->left = FromBE16(rect->left);
    rect->bottom = FromBE16(rect->bottom);
    rect->right = FromBE16(rect->right);
done:
    return err;
}



#if TARGET_OS_MAC && NOVA_VER > 10009
#define kPictPixMapFlag     0x8000          /* rowBytes: a PixMap; else a BitMap */
#define kPict72Dpi          0x00480000      /* Fixed */

int32_t _PICT_ReadPixMapTable(ITStream *stream, PictPixMap *map, PictColorTable *table)
{
    int32_t err;
    ULong last;
    ULong i;

    err = 0;
    ASSERT(stream != NULL);
    ASSERT(map != NULL);
    ASSERT(table != NULL);
    THROW_ERR(DT_BufferRead(stream, &map->rowBytes, 2));
    THROW_ERR(_PICT_ReadRect(stream, &map->bounds));
    if (map->rowBytes & kPictPixMapFlag) {
        THROW_ERR(DT_BufferRead(stream, &map->pmVersion, 2));
        THROW_ERR(DT_BufferRead(stream, &map->packType, 2));
        THROW_ERR(DT_BufferRead(stream, &map->packSize, 4));
        THROW_ERR(DT_BufferRead(stream, &map->hRes, 4));
        THROW_ERR(DT_BufferRead(stream, &map->vRes, 4));
        THROW_ERR(DT_BufferRead(stream, &map->pixelType, 2));
        THROW_ERR(DT_BufferRead(stream, &map->pixelSize, 2));
        THROW_ERR(DT_BufferRead(stream, &map->cmpCount, 2));
        THROW_ERR(DT_BufferRead(stream, &map->cmpSize, 2));
        THROW_ERR(DT_BufferRead(stream, &map->planeBytes, 4));
        THROW_ERR(DT_BufferRead(stream, &map->pmTable, 4));
        THROW_ERR(DT_BufferRead(stream, &map->pmReserved, 4));
        THROW_ERR(DT_BufferRead(stream, &table->seed, 4));
        THROW_ERR(DT_BufferRead(stream, &table->flags, 2));
        THROW_ERR(DT_BufferRead(stream, &table->size, 2));
        THROW_IF(table->size > kColorTableMax, kDTErrBadImage);
        for (i = 0, last = table->size; i <= last; i++)
            THROW_ERR(DT_BufferRead(stream, &table->entry[i], sizeof(PictColorSpec)));
    } else {
        map->pmVersion = 0;
        map->packType = 0;
        map->packSize = 0;
        map->hRes = kPict72Dpi;
        map->vRes = kPict72Dpi;
        map->pixelType = 0;
        map->pixelSize = 1;
        map->cmpCount = 1;
        map->cmpSize = 1;
        map->planeBytes = 0;
        map->pmTable = 0;
        map->pmReserved = 0;
        table->seed = 0;
        table->size = 1;
        table->flags = 0;
        table->entry[0].value = 0;
        table->entry[0].red = 0xffff;
        table->entry[0].green = 0xffff;
        table->entry[0].blue = 0xffff;
        table->entry[1].value = 1;
        table->entry[1].red = 0;
        table->entry[1].green = 0;
        table->entry[1].blue = 0;
    }
done:
    return err;
}
#endif

/* less its baseAddr */
// FUNCTION: EVNOVA 0x00515b5f
#line 410
int32_t _PICT_ReadPixMap(ITStream *stream, PictPixMap *map)
{
    int32_t err;

    err = 0;
    ASSERT(stream != NULL);
    ASSERT(map != NULL);
#line 420
    ReadWord(map->rowBytes);


    THROW_ERR(_PICT_ReadRect(stream, &map->bounds));


    ReadWord(map->pmVersion);
#line 430
    ReadWord(map->packType);
#line 434
    ReadLong(map->packSize);
#line 438
    ReadLong(map->hRes);
#line 442
    ReadLong(map->vRes);
#line 446
    ReadWord(map->pixelType);
#line 450
    ReadWord(map->pixelSize);
#line 454
    ReadWord(map->cmpCount);
#line 458
    ReadWord(map->cmpSize);
#line 462
    ReadLong(map->planeBytes);
#line 466
    ReadLong(map->pmTable);
#line 470
    ReadLong(map->pmReserved);
done:
    return err;
}

/* kDTErrBadImage past 256 entries */
// FUNCTION: EVNOVA 0x00515eb8
#line 481
int32_t _PICT_ReadColorTable(ITStream *stream, PictColorTable *table)
{
    int32_t err;
    ULong i;
    ULong last;

    err = 0;
    ASSERT(stream != NULL);
    ASSERT(table != NULL);
#line 493
    THROW_ERR(DT_BufferRead(stream, &table->seed, 4));
    FixBE32(table->seed);


    THROW_ERR(DT_BufferRead(stream, &table->flags, 2));
    FixBE16(table->flags);


    THROW_ERR(DT_BufferRead(stream, &table->size, 2));
    FixBE16(table->size);
#if NOVA_VER > 10008 /* BUG: 1.0.8 takes any size, past the 256 entries of the caller's table */
    THROW_IF(table->size > kColorTableMax, kDTErrBadImage);
#endif
    for (i = 0, last = table->size; i <= last; i++) {
        THROW_ERR(DT_BufferRead(stream, &table->entry[i], sizeof(PictColorSpec)));
        table->entry[i].value = FromBE16(table->entry[i].value);
        table->entry[i].red = FromBE16(table->entry[i].red);
        table->entry[i].green = FromBE16(table->entry[i].green);
        table->entry[i].blue = FromBE16(table->entry[i].blue);
    }
done:
    return err;
}

// FUNCTION: EVNOVA 0x00516046
#line 522
int32_t _PICT_ReadRegion(ITStream *stream, void ***regionOut)
{
    int32_t err;
    void **h;
    short header[6];

    err = 0;
    h = NULL;
    ASSERT(stream != NULL);
    ASSERT(regionOut != NULL);
    *regionOut = NULL;
#line 538
    THROW_ERR(DT_BufferRead(stream, header, kRegionHeader));
    header[0] = FromBE16(header[0]);
    header[1] = FromBE16(header[1]);
    header[2] = FromBE16(header[2]);
    header[3] = FromBE16(header[3]);
    header[4] = FromBE16(header[4]);
#line 547
    THROW_IF((h = IndirectAllocate(header[0])) == NULL, kATErrNoMemory);
    IndirectSetLock(h, 1);
    /* BUG: 11 header bytes copied, the rest read from offset 10: the 11th byte is read twice
       and the handle's last byte is never written */
    MemoryCopy(*h, header, kRegionHeader);
#line 551
    THROW_ERR(DT_BufferRead(stream, (char *)*h + kRegionData, header[0] - kRegionHeader));
    IndirectSetLock(h, 0);
    *regionOut = h;
    h = NULL;
done:
    if (h != NULL)
        IndirectDeallocate(h);
    return err;
}

/* a one-colour PixPat is skipped, a full one refused */
// FUNCTION: EVNOVA 0x00516187
#line 577
static int32_t _PICT_SkipPixPat(ITStream *stream, PictState *s, const PictOpcode *op, ULong opcode)
{
    int32_t err;
    unsigned short patType;
    unsigned char skip[kPatRGBSkip];

    err = 0;
    THROW_ERR(DT_BufferRead(stream, &patType, 2));
    FixBE16(patType);
#line 590
    THROW_IF_TEXT(patType == kPatTypeFull, kATErrUnsupported, "Unsupported picture opcode");
    if (patType == kPatTypeRGB)
#line 596
        THROW_ERR(DT_BufferRead(stream, skip, kPatRGBSkip));


    else
        THROW(kDTErrNotImage);
done:
    return err;
}

/* BitsRect / BitsRgn, PackBitsRect / PackBitsRgn, DirectBitsRect /
   DirectBitsRgn; rows that fall short of the picture's frame are skipped */
// FUNCTION: EVNOVA 0x00516201
#line 591
static int32_t _PICT_HandleBits(ITStream *stream, PictState *s, const PictOpcode *op, ULong opcode)
{
    int32_t err;
#if TARGET_OS_MAC && NOVA_VER > 10009
    ULong depth;
#else
    unsigned char fits;
#endif
    void **packed;
    unsigned char *row;
    ITColor *rgb;
    void **region;
    ULong rowBytes;
    ULong height;
    ULong width;
    ULong y;
    ULong n;
    ULong x;
    ULong v;
    ULong c;
    PictPixMap map;
    PictColorTable table;
    PictRect srcRect;
    PictRect dstRect;
    ITRect src;
    ITRect dst;
#if NOVA_VER > 10006
    ITPalette palette;
#endif
    unsigned short packType;
    short mode;
    unsigned char count8;
    unsigned short count16;

    err = 0;
#if !TARGET_OS_MAC || NOVA_VER <= 10009
    fits = 0;
#endif
    packed = NULL;
    row = NULL;
    rgb = NULL;
    region = NULL;
    packType = -1;
    ASSERT(stream != NULL);
    ASSERT(s != NULL);
    ASSERT(op != NULL);
    switch (opcode) {
    case kOpBitsRect:
    case kOpBitsRgn:
        map.baseAddr = 0;
#if TARGET_OS_MAC && NOVA_VER > 10009
        THROW_ERR(_PICT_ReadPixMapTable(stream, &map, &table));
#else
#line 642
        THROW_ERR(_PICT_ReadPixMap(stream, &map));
        THROW_ERR(_PICT_ReadColorTable(stream, &table));
#endif
#line 644
        THROW_ERR(_PICT_ReadRect(stream, &srcRect));
        THROW_ERR(_PICT_ReadRect(stream, &dstRect));

        THROW_ERR(DT_BufferRead(stream, &mode, 2));
        if (opcode == kOpBitsRgn)
            THROW_ERR(_PICT_ReadRegion(stream, &region));
        packType = kPackTypeNone;
        break;
    case kOpPackBitsRect:
    case kOpPackBitsRgn:
        map.baseAddr = 0;
#if TARGET_OS_MAC && NOVA_VER > 10009
        THROW_ERR(_PICT_ReadPixMapTable(stream, &map, &table));
#else
        THROW_ERR(_PICT_ReadPixMap(stream, &map));
        THROW_ERR(_PICT_ReadColorTable(stream, &table));
#endif
#line 660
        THROW_ERR(_PICT_ReadRect(stream, &srcRect));
        THROW_ERR(_PICT_ReadRect(stream, &dstRect));

        THROW_ERR(DT_BufferRead(stream, &mode, 2));
        if (opcode == kOpPackBitsRgn)
            THROW_ERR(_PICT_ReadRegion(stream, &region));
        if ((map.rowBytes & kRowBytesMask) < kPackMinRowBytes)
            packType = kPackTypeNone;
        else
            packType = kPackTypeDefault;
        break;
    case kOpDirectBitsRect:
    case kOpDirectBitsRgn:
#if NOVA_VER > 10006
        table.size = -1;

#endif
        THROW_ERR(DT_BufferRead(stream, &map.baseAddr, 4));
        THROW_ERR(_PICT_ReadPixMap(stream, &map));
        THROW_ERR(_PICT_ReadRect(stream, &srcRect));
        THROW_ERR(_PICT_ReadRect(stream, &dstRect));

        THROW_ERR(DT_BufferRead(stream, &mode, 2));
        if (opcode == kOpDirectBitsRgn)
            THROW_ERR(_PICT_ReadRegion(stream, &region));
        if (map.packType == kPackTypeNone || (map.rowBytes & kRowBytesMask) < kPackMinRowBytes)
            packType = kPackTypeNone;
        else
            packType = map.packType;
        break;
    default:
#line 694
        ASSERT_FAIL(kATErrBadState);
        break;
    }

    height = map.bounds.bottom - map.bounds.top;
    width = map.bounds.right - map.bounds.left;
    rowBytes = map.rowBytes & kRowBytesMask;
    DT_SetRect(&src, srcRect.left, srcRect.top, srcRect.right, srcRect.bottom);

    /* BUG: built from srcRect again (dstRect is never used), so "fits" is srcRect == frame */
    DT_SetRect(&dst, srcRect.left, srcRect.top, srcRect.right, srcRect.bottom);

#if TARGET_OS_MAC && NOVA_VER > 10009
    if (!DT_IsRectEqual(&src, &s->imageBounds)) {
        if (s->image != NULL)
            _DeferredImageDispose(s);
        s->imageBounds = src;
    }

    switch (map.pixelSize) {
    case 1:
    case 2:
    case 4:
    case 8:
        palette.count = table.size + 1;
        for (y = 0; y < palette.count; y++) {
            palette.entry[y].alpha = 0xff;
            palette.entry[y].red = table.entry[y].red >> 8;
            palette.entry[y].green = table.entry[y].green >> 8;
            palette.entry[y].blue = table.entry[y].blue >> 8;
        }
        if (s->image != NULL && s->info.depth != 8)
            _DeferredImageDispose(s);
        if (s->image == NULL)
            THROW_ERR(_DeferredImageCreate(s, 8, palette.count ? &palette : NULL, 0));
        THROW_IF((row = MemoryAllocate(rowBytes * 8 / map.pixelSize)) == NULL, kATErrNoMemory);
        break;
    case 16:
    case 32:
        if (s->image != NULL && s->info.depth != map.pixelSize)
            _DeferredImageDispose(s);
        if (s->image == NULL)
            THROW_ERR(_DeferredImageCreate(s, map.pixelSize, NULL, 0));
        THROW_IF((rgb = MemoryAllocate((rowBytes / s->info.bytesPerPixel + 1) * sizeof(ITColor))) == NULL,
                 kATErrNoMemory);
        break;
    default:
        THROW(kDTErrNotImage);
    }

    switch (packType) {
    case kPackTypeNone:
        n = rowBytes;
        THROW_IF((packed = IndirectAllocate(n)) == NULL, kATErrNoMemory);
        IndirectSetLock(packed, 1);
        for (y = 0; y < height; y++) {
            THROW_ERR(DT_BufferRead(stream, *packed, n));
            if (map.pixelSize == 32) {
                /* BUG: steps x by the byte stride, so only every 4th pixel is written and rgb overruns */
                for (x = 0; x < width; x += 4) {
                    rgb[x].alpha = 0xff;
                    rgb[x].red = HandleBytes(packed)[x + 1];
                    rgb[x].green = HandleBytes(packed)[x + 2];
                    rgb[x].blue = HandleBytes(packed)[x + 3];
                }
                DT_ImageSetRawColors(s->image, s->mask, y, rgb);
            } else if (map.pixelSize == 16) {
                for (x = 0; x < width; x++) {
                    v = FromBE16(((unsigned short *)*packed)[x]);
                    rgb[x].alpha = 0xff;
                    c = (v >> 10) & 0x1f;
                    rgb[x].red = Expand5(c);
                    c = (v >> 5) & 0x1f;
                    rgb[x].green = Expand5(c);
                    c = v & 0x1f;
                    rgb[x].blue = Expand5(c);
                }
                DT_ImageSetRawColors(s->image, s->mask, y, rgb);
            } else if (map.pixelSize == 8) {
                MemoryCopy(row, *packed, width);
                DT_ImageSetRawPixels(s->image, s->mask, y, row);
            } else {
                /* BUG: depth * 2 - 1 is the 4-bit mask 7, not 15 */
                for (x = 0, depth = map.pixelSize; x * 8 < width * depth; x++) {
                    v = ((unsigned char *)*packed)[x];
                    for (c = 0; c * depth < 8; c++, v <<= depth)
                        row[x * 8 / depth + c] = (v >> (8 - depth)) & (depth * 2 - 1);
                }
                DT_ImageSetRawPixels(s->image, s->mask, y, row);
            }
        }
        break;
    case kPackTypeNoAlpha:
        n = rowBytes * 3 / 4;
        THROW_IF((packed = IndirectAllocate(n)) == NULL, kATErrNoMemory);
        IndirectSetLock(packed, 1);
        for (y = 0; y < height; y++) {
            THROW_ERR(DT_BufferRead(stream, *packed, n));
            /* BUG: steps x by the byte stride, so only every 3rd pixel is written and rgb overruns */
            for (x = 0; x < width; x += 3) {
                rgb[x].alpha = 0xff;
                rgb[x].red = HandleBytes(packed)[x];
                rgb[x].green = HandleBytes(packed)[x + 1];
                rgb[x].blue = HandleBytes(packed)[x + 2];
            }
            DT_ImageSetRawColors(s->image, s->mask, y, rgb);
        }
        break;
    case kPackTypeDefault:
    case kPackTypeWords:
    case kPackTypeChannels:
        THROW_IF((packed = IndirectAllocate(0)) == NULL, kATErrNoMemory);
        for (y = 0; y < height; y++) {
            if (rowBytes <= kPackCountByte) {
                THROW_ERR(DT_BufferRead(stream, &count8, 1));
                n = count8;
            } else {
                THROW_ERR(DT_BufferRead(stream, &count16, 2));
                n = FromBE16(count16);
            }
            THROW_ERR(IndirectSetSize(packed, n));
            IndirectSetLock(packed, 1);
            THROW_ERR(DT_BufferRead(stream, *packed, n));
            IndirectSetLock(packed, 0);
            if (map.pixelSize == 32) {
                THROW_ERR(IndirectDecompress(packed, kTagPackBytes, NULL));
                if (map.cmpCount == 3) {
                    for (x = 0; x < width; x++) {
                        rgb[x].alpha = 0xff;
                        rgb[x].red = HandleBytes(packed)[x];
                        rgb[x].green = HandleBytes(packed)[(rowBytes >> 2) + x];
                        rgb[x].blue = HandleBytes(packed)[(rowBytes >> 1) + x];
                    }
                } else {
                    for (x = 0; x < width; x++) {
                        rgb[x].alpha = 0xff;
                        rgb[x].red = HandleBytes(packed)[(rowBytes >> 2) + x];
                        rgb[x].green = HandleBytes(packed)[(rowBytes >> 1) + x];
                        rgb[x].blue = HandleBytes(packed)[rowBytes * 3 / 4 + x];
                    }
                }
                DT_ImageSetRawColors(s->image, s->mask, y, rgb);
            } else if (map.pixelSize == 16) {
                THROW_ERR(IndirectDecompress(packed, kTagPackWords, NULL));
                for (x = 0; x < width; x++) {
                    v = FromBE16(((unsigned short *)*packed)[x]);
                    rgb[x].alpha = 0xff;
                    c = (v >> 10) & 0x1f;
                    rgb[x].red = Expand5(c);
                    c = (v >> 5) & 0x1f;
                    rgb[x].green = Expand5(c);
                    c = v & 0x1f;
                    rgb[x].blue = Expand5(c);
                }
                DT_ImageSetRawColors(s->image, s->mask, y, rgb);
            } else if (map.pixelSize == 8) {
                THROW_ERR(IndirectDecompress(packed, kTagPackBytes, NULL));
                MemoryCopy(row, *packed, width);
                DT_ImageSetRawPixels(s->image, s->mask, y, row);
            } else {
                THROW_ERR(IndirectDecompress(packed, kTagPackBytes, NULL));
                for (x = 0, depth = map.pixelSize; x * 8 < width * depth; x++) {
                    v = ((unsigned char *)*packed)[x];
                    for (c = 0; c * depth < 8; c++, v <<= depth)
                        row[x * 8 / depth + c] = (v >> (8 - depth)) & (depth * 2 - 1);
                }
                DT_ImageSetRawPixels(s->image, s->mask, y, row);
            }
        }
        break;
    default:
        THROW(kDTErrNotImage);
    }
#else
    if (DT_IsRectEqual(&src, &s->bounds) && DT_IsRectEqual(&src, &dst))
        fits = 1;

    if (fits) {
        switch (map.pixelSize) {
        case 1:
        case 2:
        case 4:
        case 8:
#if NOVA_VER > 10006
            /* BUG: DirectBits with an 8-bit PixMap gives 65536 entries, overrunning the
               256-entry local palette */
            palette.count = table.size + 1;
            for (y = 0; y < palette.count; y++) {
                palette.entry[y].alpha = 0xff;
                palette.entry[y].red = table.entry[y].red >> 8;
                palette.entry[y].green = table.entry[y].green >> 8;
                palette.entry[y].blue = table.entry[y].blue >> 8;
            }
#endif
            if (s->image != NULL && s->info.depth != 8)
                _DeferredImageDispose(s);
            if (s->image == NULL) {
#if NOVA_VER <= 10006
#line 721
                THROW_ERR(_DeferredImageCreate(s, 8, 0));
#else
                THROW_ERR(_DeferredImageCreate(s, 8, palette.count ? &palette : NULL, 0));
#endif
            }
#line 725
            THROW_IF((row = MemoryAllocate(rowBytes)) == NULL, kATErrNoMemory);
            break;
        case 16:
        case 32:
            if (s->image != NULL && s->info.depth != map.pixelSize)
                _DeferredImageDispose(s);
            if (s->image == NULL) {


#if NOVA_VER <= 10006
                THROW_ERR(_DeferredImageCreate(s, map.pixelSize, 0));
#else
                THROW_ERR(_DeferredImageCreate(s, map.pixelSize, NULL, 0));
#endif
            }

            THROW_IF((rgb = MemoryAllocate((rowBytes / s->info.bytesPerPixel + 1) * sizeof(ITColor))) == NULL, kATErrNoMemory);
            break;
        default:

            THROW(kDTErrNotImage);
        }
    }

    /* BUG: when the bits do not fit, packed stays NULL: plain and packType 2 rows are read
       through it and PackBits rows resize it */
    switch (packType) {
    case kPackTypeNone:
        n = rowBytes;
        if (fits) {
#line 758
            THROW_IF((packed = IndirectAllocate(n)) == NULL, kATErrNoMemory);
            IndirectSetLock(packed, 1);
        }
        for (y = 0; y < height; y++) {
#line 765
            THROW_ERR(DT_BufferRead(stream, *packed, n));
            if (fits && map.pixelSize == 32) {
                /* BUG: steps x by the byte stride, so only every 4th pixel is written and rgb overruns */
                for (x = 0; x < width; x += 4) {
                    rgb[x].alpha = 0xff;
                    rgb[x].red = HandleBytes(packed)[x + 1];
                    rgb[x].green = HandleBytes(packed)[x + 2];
                    rgb[x].blue = HandleBytes(packed)[x + 3];
                }
                DT_ImageSetRawColors(s->image, s->mask, y, rgb);
            } else if (fits && map.pixelSize == 16) {
                for (x = 0; x < width; x++) {
                    v = FromBE16(((unsigned short *)*packed)[x]);
                    rgb[x].alpha = 0xff;
                    c = (v >> 10) & 0x1f;
                    rgb[x].red = Expand5(c);
                    c = (v >> 5) & 0x1f;
                    rgb[x].green = Expand5(c);
                    c = v & 0x1f;
                    rgb[x].blue = Expand5(c);
                }
                DT_ImageSetRawColors(s->image, s->mask, y, rgb);
            } else if (fits && map.pixelSize == 8) {
                MemoryCopy(row, *packed, width);
                DT_ImageSetRawPixels(s->image, s->mask, y, row);
            }
        }
        break;
    case kPackTypeNoAlpha:
        n = rowBytes * 3 / 4;
        if (fits) {
#line 806
            THROW_IF((packed = IndirectAllocate(n)) == NULL, kATErrNoMemory);
            IndirectSetLock(packed, 1);
        }
        for (y = 0; y < height; y++) {
#line 813
            THROW_ERR(DT_BufferRead(stream, *packed, n));
            if (fits) {
                /* BUG: steps x by the byte stride, so only every 3rd pixel is written and rgb overruns */
                for (x = 0; x < width; x += 3) {
                    rgb[x].alpha = 0xff;
                    rgb[x].red = HandleBytes(packed)[x];
                    rgb[x].green = HandleBytes(packed)[x + 1];
                    rgb[x].blue = HandleBytes(packed)[x + 2];
                }
                DT_ImageSetRawColors(s->image, s->mask, y, rgb);
            }
        }
        break;
    case kPackTypeDefault:
    case kPackTypeWords:
    case kPackTypeChannels:
        if (fits) {
#line 833
            THROW_IF((packed = IndirectAllocate(0)) == NULL, kATErrNoMemory);
        }
        for (y = 0; y < height; y++) {
            if (rowBytes <= kPackCountByte) {
#line 842
                THROW_ERR(DT_BufferRead(stream, &count8, 1));
                n = count8;
            } else {
#line 848
                THROW_ERR(DT_BufferRead(stream, &count16, 2));
                n = FromBE16(count16);
            }


            THROW_ERR(IndirectSetSize(packed, n));
            IndirectSetLock(packed, 1);

            THROW_ERR(DT_BufferRead(stream, *packed, n));
            IndirectSetLock(packed, 0);
            if (fits && map.pixelSize == 32) {
#line 862
                THROW_ERR(IndirectDecompress(packed, kTagPackBytes, NULL));
                for (x = 0; x < width; x++) {
                    rgb[x].alpha = 0xff;
                    rgb[x].red = HandleBytes(packed)[x];
                    rgb[x].green = HandleBytes(packed)[x + (rowBytes >> 2)];
                    rgb[x].blue = HandleBytes(packed)[x + (rowBytes >> 1)];
                }
                DT_ImageSetRawColors(s->image, s->mask, y, rgb);
            } else if (fits && map.pixelSize == 16) {
#line 876
                THROW_ERR(IndirectDecompress(packed, kTagPackWords, NULL));
                for (x = 0; x < width; x++) {
                    v = FromBE16(((unsigned short *)*packed)[x]);
                    rgb[x].alpha = 0xff;
                    c = (v >> 10) & 0x1f;
                    rgb[x].red = Expand5(c);
                    c = (v >> 5) & 0x1f;
                    rgb[x].green = Expand5(c);
                    c = v & 0x1f;
                    rgb[x].blue = Expand5(c);
                }
                DT_ImageSetRawColors(s->image, s->mask, y, rgb);
            } else if (fits && map.pixelSize == 8) {
#line 894
                THROW_ERR(IndirectDecompress(packed, kTagPackBytes, NULL));
                MemoryCopy(row, *packed, width);
                DT_ImageSetRawPixels(s->image, s->mask, y, row);
            }
        }
        break;
    default:
#line 906
        THROW(kDTErrNotImage);
    }
#endif
done:
    if (row != NULL)
        MemoryDeallocate(row);
    if (rgb != NULL)
        MemoryDeallocate(rgb);
    if (packed != NULL)
        IndirectDeallocate(packed);
    if (region != NULL)
        IndirectDeallocate(region);
    return err;
}

#if NOVA_VER > 10006
/* a frame with an area, then zeros up to a version opcode */
// FUNCTION: EVNOVA 0x00516c7d
unsigned char _PICT_CheckFileType(const void *buffer, ULong size)
{
    const unsigned char *data = buffer;
    PictRect frame;

    data += kPictFrameOffset;
    size -= kPictFrameOffset;
    MemoryCopy(&frame, data, sizeof(frame));
    data += sizeof(frame);
    size -= sizeof(frame);
    if (ATFromBE16(frame.top) >= ATFromBE16(frame.bottom))
        return 0;
    if (ATFromBE16(frame.left) >= ATFromBE16(frame.right))
        return 0;
    while (size != 0 && *data == 0) {
        data++;
        size--;
    }
    if (size == 0 || *data != kPictVersionOp)
        return 0;
    data++;
    size--;
    if (*data == kPictVersion1)
        return 1;
    if (*data == kPictVersion2) {
        data++;
        size--;
        if (*data == kPictVersion2Tail)
            return 1;
    }
    return 0;
}
#endif

/* at the start, or after a 512-byte file header */
// FUNCTION: EVNOVA 0x00516d6b
unsigned char PICT_CheckFileType(const void *buffer, ULong size)
#if NOVA_VER <= 10006
{
    const unsigned char *data = buffer;
    PictRect frame;

    if (size <= kPictFileHeader)
        return 0;
    data += kPictFileHeader + kPictFrameOffset;
    size -= kPictFileHeader + kPictFrameOffset;
    MemoryCopy(&frame, data, sizeof(frame));
    data += sizeof(frame);
    size -= sizeof(frame);
    if (ATFromBE16(frame.top) >= ATFromBE16(frame.bottom))
        return 0;
    if (ATFromBE16(frame.left) >= ATFromBE16(frame.right))
        return 0;
    while (size != 0 && *data == 0) {
        data++;
        size--;
    }
    if (size == 0 || *data != kPictVersionOp)
        return 0;
    data++;
    size--;
    if (*data == kPictVersion1)
        return 1;
    if (*data == kPictVersion2) {
        data++;
        size--;
        if (*data == kPictVersion2Tail)
            return 1;
    }
    return 0;
}
#else
{
    if (_PICT_CheckFileType(buffer, size) != 0)
        return 1;
    if (size > kPictFileHeader &&
        _PICT_CheckFileType((const unsigned char *)buffer + kPictFileHeader, size - kPictFileHeader) != 0)
        return 1;
    return 0;
}
#endif

// FUNCTION: EVNOVA 0x00516dac
#line 965
int32_t PICT_Decode(ITStream *stream, ITImage **imageOut, ITImage **maskOut, ITTransparent *trans,
                  ITBackground *bg)
{
    int32_t err;
    unsigned char locked;
    unsigned char skip[kPictSkipChunk];
    unsigned short picSize;
    unsigned short version;
    PictRect frame;
    unsigned short opcode;
    char b;
    PictState s;
    PictOpcode entry;

    err = 0;
    locked = 0;
    picSize = 0;
    version = 0;
    ASSERT(stream != NULL);
    ASSERT(imageOut != NULL);
    *imageOut = NULL;
    if (maskOut != NULL)
        *maskOut = NULL;
    if (trans != NULL)
        DT_AlphaInfoDefaults(trans);
    if (bg != NULL)
        DT_FileInfoDefaults(bg);
    MemoryClear(&s, sizeof(s));
#if NOVA_VER > 10006
    if (!_PICT_CheckFileType(*stream->data, stream->size))
#endif
    {
#line 996
        THROW_ERR(DT_BufferRead(stream, skip, kPictFileHeader));
    }
    THROW_ERR(DT_BufferRead(stream, &picSize, 2));
    FixBE16(picSize);
    THROW_ERR(_PICT_ReadRect(stream, &frame));


    do {
        THROW_ERR(DT_BufferRead(stream, &b, 1));
    } while (b == 0);

    THROW_IF(b != kPictVersionOp, kDTErrNotImage);

    THROW_ERR(DT_BufferRead(stream, &b, 1));
    switch (b) {
    case kPictVersion1:
        version = 1;
        break;
    case kPictVersion2:


        THROW_ERR(DT_BufferRead(stream, &b, 1));

        THROW_IF(b != (char)kPictVersion2Tail, kDTErrNotImage);
        version = 2;
        break;
    default:
        THROW(kDTErrNotImage);
    }
    s.version = version;
    DT_SetRect(&s.bounds, frame.left, frame.top, frame.right, frame.bottom);
#if TARGET_OS_MAC && NOVA_VER > 10009
    s.imageBounds = s.bounds;
#endif
    s.trans = trans;
    s.bg = bg;

    while (1) {
        PictOpcode wordData = PICT_OP(kOpWordLength, NULL, "reserved");
        PictOpcode longData = PICT_OP(kOpLongLength, NULL, "reserved");
        PictOpcode noData = PICT_OP(0, NULL, "reserved");
        PictOpcode wordFixed = PICT_OP(2, NULL, "reserved");
        PictOpcode longFixed = PICT_OP(4, NULL, "reserved");

#line 1045
        THROW_ERR(_PICT_ReadOpCode(stream, version, &opcode));
        if (opcode <= kPictLastTableOp)
            entry = gDT_PictOpTable[opcode];
        else if (opcode <= kPictLastWordData)
            entry = wordData;
        else if (opcode <= kPictLastNoData)
            entry = noData;
        else if (opcode <= kPictLastLongData)
            entry = longData;
        else if (opcode == kPictOpEndPic)
            break;
        else if (opcode == kPictOpVersion) {
            SET_PICT_OP(entry, 2, "versionOp");
        } else if (opcode == kPictOpHeader) {
            SET_PICT_OP(entry, kPictHeaderLength, "headerOp");
        } else if (opcode <= kPictLastReserved) {
            SET_PICT_OP(entry, (opcode & 0x7f00) >> 7, "reserved");
        } else if (opcode <= kPictLastReservedNoData)
            entry = noData;
        else if (opcode == kPictOpCompressedQT) {
            SET_PICT_OP(entry, kOpLongLength, "compressedQuicktime");
#if TARGET_OS_MAC && NOVA_VER > 10009
            THROW(kATErrUnsupported);
#endif
        } else if (opcode == kPictOpUncompressedQT) {
            SET_PICT_OP(entry, kOpLongLength, "uncompressedQuicktime");
#if TARGET_OS_MAC && NOVA_VER > 10009
            THROW(kATErrUnsupported);
#endif
#if NOVA_VER <= 10006
        } else if (opcode <= kPictLastOpcode)
#else
        } else
#endif
            /* BUG: 0x8001..0x80ff take a long length too, where Apple gives them no data */
            entry = longData;

#if TARGET_OS_MAC && NOVA_VER > 10009
        THROW_IF(entry.unsupported != 0, kATErrUnsupported);
#endif
        if (entry.handler != NULL) {

            THROW_ERR(entry.handler(stream, &s, &entry, opcode));
        } else {
            int32_t length;

            if (entry.length == kOpHandler) {
#line 1091
                ASSERT_FAIL(kATErrBadState);
                THROW(kDTErrNotImage);
            }
            if (entry.length == kOpWordLength) {
                unsigned short wordLength;

#line 1102
                THROW_ERR(DT_BufferRead(stream, &wordLength, 2));
#if TARGET_OS_MAC && NOVA_VER > 10009
                THROW_IF((length = FromBE16(wordLength)) < 0, kDTErrNotImage);
#else
#line 1104
                THROW_IF((length = FromBE16(wordLength) - 2) < 0, kDTErrNotImage); /* BUG: the length does not count itself */
#endif
            } else if (entry.length == kOpLongLength) {
                ULong longLength;


                THROW_ERR(DT_BufferRead(stream, &longLength, 4));
#if TARGET_OS_MAC && NOVA_VER > 10009
                THROW_IF((length = FromBE32(longLength)) < 0, kDTErrNotImage);
#else
#line 1112
                THROW_IF((length = FromBE32(longLength) - 4) < 0, kDTErrNotImage); /* BUG: the length does not count itself */
#endif
            }
#if TARGET_OS_MAC && NOVA_VER > 10009
            else
#endif
            if (entry.length == kOpWordSize) {
                unsigned short wordSize;

#line 1118
                THROW_ERR(DT_BufferRead(stream, &wordSize, 2));
                length = FromBE16(wordSize) - 2;
            } else if (entry.length == kOpLongSize) {
                ULong longSize;



                THROW_ERR(DT_BufferRead(stream, &longSize, 4));
                length = FromBE32(longSize) - 4;
            } else if (entry.length == kOpDHText) {


                THROW_ERR(DT_BufferRead(stream, &b, 1));
                THROW_ERR(DT_BufferRead(stream, &b, 1));
                length = (unsigned char)b;
            } else if (entry.length == kOpDHDVText) {


                THROW_ERR(DT_BufferRead(stream, &b, 1));
                THROW_ERR(DT_BufferRead(stream, &b, 1));
                THROW_ERR(DT_BufferRead(stream, &b, 1));
                length = (unsigned char)b;
            } else if (entry.length == kOpLongText) {


                THROW_ERR(DT_BufferRead(stream, &b, 1));
                THROW_ERR(DT_BufferRead(stream, &b, 1));
                THROW_ERR(DT_BufferRead(stream, &b, 1));
                THROW_ERR(DT_BufferRead(stream, &b, 1));
                THROW_ERR(DT_BufferRead(stream, &b, 1));
                length = (unsigned char)b;
            } else if (entry.length == kOpLongComment) {
                unsigned short commentSize;


                THROW_ERR(DT_BufferRead(stream, &b, 1));
                THROW_ERR(DT_BufferRead(stream, &b, 1));

                THROW_ERR(DT_BufferRead(stream, &commentSize, 2));
                length = FromBE16(commentSize);
            } else
                /* BUG, before mac 1.0.10: also overwrites the -2 / -3 lengths read above, so
                   their skip runs on 0xfffffffe / 0xfffffffd until a stream error */
                length = entry.length;

            while (length > sizeof(skip)) {
#line 1163
                THROW_ERR(DT_BufferRead(stream, skip, sizeof(skip)));
                length -= sizeof(skip);
            }
            THROW_ERR(DT_BufferRead(stream, skip, length));
        }
    }

    if (s.image == NULL) {
#if NOVA_VER <= 10006
        THROW_ERR(_DeferredImageCreate(&s, kPictBlankDepth, 1));
#else
        THROW_ERR(_DeferredImageCreate(&s, kPictBlankDepth, NULL, 1));
#endif
    }
#if TARGET_OS_MAC && NOVA_VER > 10009
    if (!DT_IsRectEqual(&s.bounds, &s.imageBounds)) {
        if (s.locked) {
            DT_ImageUnlock(s.image, s.mask);
            s.locked = 0;
        }
        THROW_ERR(DT_ImageResize(s.image, s.mask, &s.bounds));
    }
#endif
done:
    if (s.locked)
        DT_ImageUnlock(s.image, s.mask);
    if (err != 0 && s.image != NULL)
        DT_ImageDispose(s.image);
    if (err != 0 && s.mask != NULL)
        DT_ImageDispose(s.mask);
    if (err == 0) {
        *imageOut = s.image;
#if NOVA_VER > 10006
        if (maskOut != NULL)
#endif
            *maskOut = s.mask;
    }
    return err;
}
