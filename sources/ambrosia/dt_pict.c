
#include <stddef.h>
#include "burgertypes.h"
#include "burgerplat.h"
#include "burger.h"
#include "ambrosia.h"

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
#define kTagPackBytes       'pack'
#define kTagPackWords       'PACK'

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
    const char *name;
} PictOpcode;

#define PICT_OP(length, handler)  { length, handler, "" }
#define PICT_DRAW_OP(length)      { length, NULL, "" }
#define SET_PICT_OP(op, size, text) \
    (op).length = (size); (op).handler = NULL; (op).name = (text)

static int32_t _PICT_SkipPixPat(ITStream *stream, PictState *s, const PictOpcode *op, ULong opcode);
static int32_t _PICT_HandleBits(ITStream *stream, PictState *s, const PictOpcode *op, ULong opcode);

/* the opcodes below 0xa2 (Inside Macintosh: Imaging With QuickDraw, A-22) */
static PictOpcode gDT_PictOpTable[kPictLastTableOp + 1] = {
    PICT_OP(0, NULL),                           /* 0x00 */
    PICT_OP(kOpWordSize, NULL),                 /* 0x01 */
    PICT_OP(8, NULL),                           /* 0x02 */
    PICT_OP(2, NULL),                           /* 0x03 */
    PICT_OP(1, NULL),                           /* 0x04 */
    PICT_OP(2, NULL),                           /* 0x05 */
    PICT_OP(4, NULL),                           /* 0x06 */
    PICT_OP(4, NULL),                           /* 0x07 */
    PICT_OP(2, NULL),                           /* 0x08 */
    PICT_OP(8, NULL),                           /* 0x09 */
    PICT_OP(8, NULL),                           /* 0x0a */
    PICT_OP(4, NULL),                           /* 0x0b */
    PICT_OP(4, NULL),                           /* 0x0c */
    PICT_OP(2, NULL),                           /* 0x0d */
    PICT_OP(4, NULL),                           /* 0x0e */
    PICT_OP(4, NULL),                           /* 0x0f */
    PICT_OP(8, NULL),                           /* 0x10 */
    PICT_OP(1, NULL),                           /* 0x11 */
    PICT_OP(kOpHandler, _PICT_SkipPixPat),      /* 0x12 */
    PICT_OP(kOpHandler, _PICT_SkipPixPat),      /* 0x13 */
    PICT_OP(kOpHandler, _PICT_SkipPixPat),      /* 0x14 */
    PICT_OP(2, NULL),                           /* 0x15 */
    PICT_OP(2, NULL),                           /* 0x16 */
    PICT_OP(0, NULL),                           /* 0x17 */
    PICT_OP(0, NULL),
    PICT_OP(0, NULL),
    PICT_OP(6, NULL),                           /* 0x1a */
    PICT_OP(6, NULL),                           /* 0x1b */
    PICT_OP(0, NULL),                           /* 0x1c */
    PICT_OP(6, NULL),                           /* 0x1d */
    PICT_OP(0, NULL),                           /* 0x1e */
    PICT_OP(6, NULL),                           /* 0x1f */
    PICT_DRAW_OP(8),                            /* 0x20 */
    PICT_DRAW_OP(4),                            /* 0x21 */
    PICT_DRAW_OP(6),                            /* 0x22 */
    PICT_DRAW_OP(2),                            /* 0x23 */
    PICT_DRAW_OP(kOpWordLength),                /* 0x24 */
    PICT_DRAW_OP(kOpWordLength),
    PICT_DRAW_OP(kOpWordLength),
    PICT_DRAW_OP(kOpWordLength),
    PICT_DRAW_OP(kOpLongText),                  /* 0x28 */
    PICT_DRAW_OP(kOpDHText),                    /* 0x29 */
    PICT_DRAW_OP(kOpDHText),                    /* 0x2a */
    PICT_DRAW_OP(kOpDHDVText),                  /* 0x2b */
    PICT_OP(kOpLongText, NULL),                 /* 0x2c */
    PICT_OP(10, NULL),                          /* 0x2d */
    PICT_OP(8, NULL),                           /* 0x2e */
    PICT_OP(kOpWordLength, NULL),               /* 0x2f */
    PICT_DRAW_OP(8),                            /* 0x30 */
    PICT_DRAW_OP(8),                            /* 0x31 */
    PICT_OP(8, NULL),                           /* 0x32 */
    PICT_DRAW_OP(8),                            /* 0x33 */
    PICT_DRAW_OP(8),                            /* 0x34 */
    PICT_DRAW_OP(8),                            /* 0x35 */
    PICT_DRAW_OP(8),
    PICT_DRAW_OP(8),
    PICT_DRAW_OP(0),                            /* 0x38 */
    PICT_DRAW_OP(0),                            /* 0x39 */
    PICT_DRAW_OP(0),                            /* 0x3a */
    PICT_DRAW_OP(0),                            /* 0x3b */
    PICT_DRAW_OP(0),                            /* 0x3c */
    PICT_DRAW_OP(0),                            /* 0x3d */
    PICT_DRAW_OP(0),
    PICT_DRAW_OP(0),
    PICT_DRAW_OP(8),                            /* 0x40 */
    PICT_DRAW_OP(8),                            /* 0x41 */
    PICT_DRAW_OP(8),                            /* 0x42 */
    PICT_DRAW_OP(8),                            /* 0x43 */
    PICT_DRAW_OP(8),                            /* 0x44 */
    PICT_DRAW_OP(8),                            /* 0x45 */
    PICT_DRAW_OP(8),
    PICT_DRAW_OP(8),
    PICT_DRAW_OP(0),                            /* 0x48 */
    PICT_DRAW_OP(0),                            /* 0x49 */
    PICT_DRAW_OP(0),                            /* 0x4a */
    PICT_DRAW_OP(0),                            /* 0x4b */
    PICT_DRAW_OP(0),                            /* 0x4c */
    PICT_DRAW_OP(0),                            /* 0x4d */
    PICT_DRAW_OP(0),
    PICT_DRAW_OP(0),
    PICT_DRAW_OP(8),                            /* 0x50 */
    PICT_DRAW_OP(8),                            /* 0x51 */
    PICT_DRAW_OP(8),                            /* 0x52 */
    PICT_DRAW_OP(8),                            /* 0x53 */
    PICT_DRAW_OP(8),                            /* 0x54 */
    PICT_DRAW_OP(8),                            /* 0x55 */
    PICT_DRAW_OP(8),
    PICT_DRAW_OP(8),
    PICT_DRAW_OP(0),                            /* 0x58 */
    PICT_DRAW_OP(0),                            /* 0x59 */
    PICT_DRAW_OP(0),                            /* 0x5a */
    PICT_DRAW_OP(0),                            /* 0x5b */
    PICT_DRAW_OP(0),                            /* 0x5c */
    PICT_DRAW_OP(0),                            /* 0x5d */
    PICT_DRAW_OP(0),
    PICT_DRAW_OP(0),
    PICT_DRAW_OP(12),                           /* 0x60 */
    PICT_DRAW_OP(12),                           /* 0x61 */
    PICT_DRAW_OP(12),                           /* 0x62 */
    PICT_DRAW_OP(12),                           /* 0x63 */
    PICT_DRAW_OP(12),                           /* 0x64 */
    PICT_DRAW_OP(12),                           /* 0x65 */
    PICT_DRAW_OP(12),
    PICT_DRAW_OP(12),
    PICT_DRAW_OP(4),                            /* 0x68 */
    PICT_DRAW_OP(4),                            /* 0x69 */
    PICT_DRAW_OP(4),                            /* 0x6a */
    PICT_DRAW_OP(4),                            /* 0x6b */
    PICT_DRAW_OP(4),                            /* 0x6c */
    PICT_DRAW_OP(4),                            /* 0x6d */
    PICT_DRAW_OP(4),
    PICT_DRAW_OP(4),
    PICT_DRAW_OP(kOpWordSize),                  /* 0x70 */
    PICT_DRAW_OP(kOpWordSize),                  /* 0x71 */
    PICT_DRAW_OP(kOpWordSize),                  /* 0x72 */
    PICT_DRAW_OP(kOpWordSize),                  /* 0x73 */
    PICT_DRAW_OP(kOpWordSize),                  /* 0x74 */
    PICT_DRAW_OP(kOpWordLength),                /* 0x75 */
    PICT_DRAW_OP(kOpWordLength),
    PICT_DRAW_OP(kOpWordLength),
    PICT_DRAW_OP(0),                            /* 0x78 */
    PICT_DRAW_OP(0),                            /* 0x79 */
    PICT_DRAW_OP(0),                            /* 0x7a */
    PICT_DRAW_OP(0),                            /* 0x7b */
    PICT_DRAW_OP(0),                            /* 0x7c */
    PICT_DRAW_OP(0),                            /* 0x7d */
    PICT_DRAW_OP(0),
    PICT_DRAW_OP(0),
    PICT_DRAW_OP(kOpWordSize),                  /* 0x80 */
    PICT_DRAW_OP(kOpWordSize),                  /* 0x81 */
    PICT_DRAW_OP(kOpWordSize),                  /* 0x82 */
    PICT_DRAW_OP(kOpWordSize),                  /* 0x83 */
    PICT_DRAW_OP(kOpWordSize),                  /* 0x84 */
    PICT_DRAW_OP(kOpWordLength),                /* 0x85 */
    PICT_DRAW_OP(kOpWordLength),
    PICT_DRAW_OP(kOpWordLength),
    PICT_DRAW_OP(0),                            /* 0x88 */
    PICT_DRAW_OP(0),                            /* 0x89 */
    PICT_DRAW_OP(0),                            /* 0x8a */
    PICT_DRAW_OP(0),                            /* 0x8b */
    PICT_DRAW_OP(0),                            /* 0x8c */
    PICT_DRAW_OP(0),                            /* 0x8d */
    PICT_DRAW_OP(0),
    PICT_DRAW_OP(0),
    PICT_OP(kOpHandler, _PICT_HandleBits),      /* 0x90 */
    PICT_OP(kOpHandler, _PICT_HandleBits),      /* 0x91 */
    PICT_OP(kOpWordLength, NULL),               /* 0x92 */
    PICT_OP(kOpWordLength, NULL),
    PICT_OP(kOpWordLength, NULL),
    PICT_OP(kOpWordLength, NULL),
    PICT_OP(kOpWordLength, NULL),
    PICT_OP(kOpWordLength, NULL),
    PICT_OP(kOpHandler, _PICT_HandleBits),      /* 0x98 */
    PICT_OP(kOpHandler, _PICT_HandleBits),      /* 0x99 */
    PICT_OP(kOpHandler, _PICT_HandleBits),/* 0x9a */
    PICT_OP(kOpHandler, _PICT_HandleBits),      /* 0x9b */
    PICT_OP(kOpWordLength, NULL),               /* 0x9c */
    PICT_OP(kOpWordLength, NULL),
    PICT_OP(kOpWordLength, NULL),
    PICT_OP(kOpWordLength, NULL),
    PICT_OP(2, NULL),                           /* 0xa0 */
    PICT_OP(kOpLongComment, NULL)               /* 0xa1 */
};

// FUNCTION: EVNOVA 0x00515931
int32_t _DeferredImageCreate(PictState *s, ULong format,
                             const ITPalette *palette,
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
    THROW_IF((s->image = DT_ImageCreate(&s->bounds, format, palette)) == NULL, kATErrNoMemory);
    if (s->bg != NULL) {
        s->bg->format = kFormatPict;
        s->bg->gamma = kPictGamma;
    }

    THROW_ERR(DT_ImageLock(s->image, s->mask, &s->info, NULL));
    s->locked = 1;
    if (white) {
        height = s->bounds.bottom - s->bounds.top;
        width = s->bounds.right - s->bounds.left;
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
void _DeferredImageDispose(PictState *s)
{
    int32_t err;

    err = 0;
    ASSERT(s != NULL);

    ASSERT(s->image == NULL); /* BUG: != is meant */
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
        THROW_ERR(DT_BufferRead(stream, &b, 1));
        *opcode = b;
    } else {
        if ((stream->pos & 1) != 0)
            THROW_ERR(DT_BufferRead(stream, &b, 1));
        THROW_ERR(DT_BufferRead(stream, &w, 2));
        *opcode = Swap16(w);
    }
done:
    return err;
}

// FUNCTION: EVNOVA 0x00515ac9
int32_t _PICT_ReadRect(ITStream *stream, PictRect *rect)
{
    int32_t err;

    err = 0;
    ASSERT(stream != NULL);
    ASSERT(rect != NULL);

    THROW_ERR(DT_BufferRead(stream, rect, sizeof(*rect)));
    rect->top = Swap16(rect->top);
    rect->left = Swap16(rect->left);
    rect->bottom = Swap16(rect->bottom);
    rect->right = Swap16(rect->right);
done:
    return err;
}

/* less its baseAddr */
// FUNCTION: EVNOVA 0x00515b5f
int32_t _PICT_ReadPixMap(ITStream *stream, PictPixMap *map)
{
    int32_t err;

    err = 0;
    ASSERT(stream != NULL);
    ASSERT(map != NULL);
    ReadWord(map->rowBytes);

    THROW_ERR(_PICT_ReadRect(stream, &map->bounds));

    ReadWord(map->pmVersion);
    ReadWord(map->packType);
    ReadLong(map->packSize);
    ReadLong(map->hRes);
    ReadLong(map->vRes);
    ReadWord(map->pixelType);
    ReadWord(map->pixelSize);
    ReadWord(map->cmpCount);
    ReadWord(map->cmpSize);
    ReadLong(map->planeBytes);
    ReadLong(map->pmTable);
    ReadLong(map->pmReserved);
done:
    return err;
}

/* kDTErrBadImage past 256 entries */
// FUNCTION: EVNOVA 0x00515eb8
int32_t _PICT_ReadColorTable(ITStream *stream, PictColorTable *table)
{
    int32_t err;
    ULong i;
    ULong last;

    err = 0;
    ASSERT(stream != NULL);
    ASSERT(table != NULL);
    THROW_ERR(DT_BufferRead(stream, &table->seed, 4));
    FixBE32(table->seed);

    THROW_ERR(DT_BufferRead(stream, &table->flags, 2));
    FixBE16(table->flags);

    THROW_ERR(DT_BufferRead(stream, &table->size, 2));
    FixBE16(table->size);
    THROW_IF(table->size > kColorTableMax, kDTErrBadImage);
    for (i = 0, last = table->size; i <= last; i++) {
        THROW_ERR(DT_BufferRead(stream, &table->entry[i], sizeof(PictColorSpec)));
        table->entry[i].value = Swap16(table->entry[i].value);
        table->entry[i].red = Swap16(table->entry[i].red);
        table->entry[i].green = Swap16(table->entry[i].green);
        table->entry[i].blue = Swap16(table->entry[i].blue);
    }
done:
    return err;
}

// FUNCTION: EVNOVA 0x00516046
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
    THROW_ERR(DT_BufferRead(stream, header, kRegionHeader));
    header[0] = Swap16(header[0]);
    header[1] = Swap16(header[1]);
    header[2] = Swap16(header[2]);
    header[3] = Swap16(header[3]);
    header[4] = Swap16(header[4]);
    THROW_IF((h = IndirectAllocate(header[0])) == NULL, kATErrNoMemory);
    IndirectSetLock(h, 1);
    /* BUG: 11 header bytes copied, the rest read from offset 10: the 11th byte is read twice
       and the handle's last byte is never written */
    MemoryCopy(*h, header, kRegionHeader);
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
static int32_t _PICT_SkipPixPat(ITStream *stream, PictState *s, const PictOpcode *op, ULong opcode)
{
    int32_t err;
    unsigned short patType;
    unsigned char skip[kPatRGBSkip];

    err = 0;
    THROW_ERR(DT_BufferRead(stream, &patType, 2));
    FixBE16(patType);
    THROW_IF_TEXT(patType == kPatTypeFull, kATErrUnsupported, "Unsupported picture opcode");
    if (patType == kPatTypeRGB)
        THROW_ERR(DT_BufferRead(stream, skip, kPatRGBSkip));

    else
        THROW(kDTErrNotImage);
done:
    return err;
}

/* BitsRect / BitsRgn, PackBitsRect / PackBitsRgn, DirectBitsRect /
   DirectBitsRgn; rows that fall short of the picture's frame are skipped */
// FUNCTION: EVNOVA 0x00516201
static int32_t _PICT_HandleBits(ITStream *stream, PictState *s, const PictOpcode *op, ULong opcode)
{
    int32_t err;
    unsigned char fits;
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
    ITPalette palette;
    unsigned short packType;
    short mode;
    unsigned char count8;
    unsigned short count16;

    err = 0;
    fits = 0;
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
        THROW_ERR(_PICT_ReadPixMap(stream, &map));
        THROW_ERR(_PICT_ReadColorTable(stream, &table));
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
        THROW_ERR(_PICT_ReadPixMap(stream, &map));
        THROW_ERR(_PICT_ReadColorTable(stream, &table));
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
        table.size = -1;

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
        ASSERT_FAIL(kATErrBadState);
        break;
    }

    height = map.bounds.bottom - map.bounds.top;
    width = map.bounds.right - map.bounds.left;
    rowBytes = map.rowBytes & kRowBytesMask;
    DT_SetRect(&src, srcRect.left, srcRect.top, srcRect.right, srcRect.bottom);

    /* BUG: built from srcRect again (dstRect is never used), so "fits" is srcRect == frame */
    DT_SetRect(&dst, srcRect.left, srcRect.top, srcRect.right, srcRect.bottom);

    if (DT_IsRectEqual(&src, &s->bounds) && DT_IsRectEqual(&src, &dst))
        fits = 1;

    if (fits) {
        switch (map.pixelSize) {
        case 1:
        case 2:
        case 4:
        case 8:
            /* BUG: DirectBits with an 8-bit PixMap gives 65536 entries, overrunning the
               256-entry local palette */
            palette.count = table.size + 1;
            for (y = 0; y < palette.count; y++) {
                palette.entry[y].alpha = 0xff;
                palette.entry[y].red = table.entry[y].red >> 8;
                palette.entry[y].green = table.entry[y].green >> 8;
                palette.entry[y].blue = table.entry[y].blue >> 8;
            }
            if (s->image != NULL && s->info.depth != 8)
                _DeferredImageDispose(s);
            if (s->image == NULL) {
                THROW_ERR(_DeferredImageCreate(s, 8, palette.count ? &palette : NULL, 0));
            }
            THROW_IF((row = MemoryAllocate(rowBytes)) == NULL, kATErrNoMemory);
            break;
        case 16:
        case 32:
            if (s->image != NULL && s->info.depth != map.pixelSize)
                _DeferredImageDispose(s);
            if (s->image == NULL) {

                THROW_ERR(_DeferredImageCreate(s, map.pixelSize, NULL, 0));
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
            THROW_IF((packed = IndirectAllocate(n)) == NULL, kATErrNoMemory);
            IndirectSetLock(packed, 1);
        }
        for (y = 0; y < height; y++) {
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
                    v = Swap16(((unsigned short *)*packed)[x]);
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
            THROW_IF((packed = IndirectAllocate(n)) == NULL, kATErrNoMemory);
            IndirectSetLock(packed, 1);
        }
        for (y = 0; y < height; y++) {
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
            THROW_IF((packed = IndirectAllocate(0)) == NULL, kATErrNoMemory);
        }
        for (y = 0; y < height; y++) {
            if (rowBytes <= kPackCountByte) {
                THROW_ERR(DT_BufferRead(stream, &count8, 1));
                n = count8;
            } else {
                THROW_ERR(DT_BufferRead(stream, &count16, 2));
                n = Swap16(count16);
            }

            THROW_ERR(IndirectSetSize(packed, n));
            IndirectSetLock(packed, 1);

            THROW_ERR(DT_BufferRead(stream, *packed, n));
            IndirectSetLock(packed, 0);
            if (fits && map.pixelSize == 32) {
                THROW_ERR(IndirectDecompress(packed, kTagPackBytes, NULL));
                for (x = 0; x < width; x++) {
                    rgb[x].alpha = 0xff;
                    rgb[x].red = HandleBytes(packed)[x];
                    rgb[x].green = HandleBytes(packed)[x + (rowBytes >> 2)];
                    rgb[x].blue = HandleBytes(packed)[x + (rowBytes >> 1)];
                }
                DT_ImageSetRawColors(s->image, s->mask, y, rgb);
            } else if (fits && map.pixelSize == 16) {
                THROW_ERR(IndirectDecompress(packed, kTagPackWords, NULL));
                for (x = 0; x < width; x++) {
                    v = Swap16(((unsigned short *)*packed)[x]);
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
                THROW_ERR(IndirectDecompress(packed, kTagPackBytes, NULL));
                MemoryCopy(row, *packed, width);
                DT_ImageSetRawPixels(s->image, s->mask, y, row);
            }
        }
        break;
    default:
        THROW(kDTErrNotImage);
    }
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
    if (ATSwap16(frame.top) >= ATSwap16(frame.bottom))
        return 0;
    if (ATSwap16(frame.left) >= ATSwap16(frame.right))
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

/* at the start, or after a 512-byte file header */
// FUNCTION: EVNOVA 0x00516d6b
unsigned char PICT_CheckFileType(const void *buffer, ULong size)
{
    if (_PICT_CheckFileType(buffer, size) != 0)
        return 1;
    if (size > kPictFileHeader &&
        _PICT_CheckFileType((const unsigned char *)buffer + kPictFileHeader, size - kPictFileHeader) != 0)
        return 1;
    return 0;
}

// FUNCTION: EVNOVA 0x00516dac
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
    if (!_PICT_CheckFileType(*stream->data, stream->size))
    {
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
    s.trans = trans;
    s.bg = bg;

    while (1) {
        PictOpcode wordData = PICT_OP(kOpWordLength, NULL);
        PictOpcode longData = PICT_OP(kOpLongLength, NULL);
        PictOpcode noData = PICT_OP(0, NULL);
        PictOpcode wordFixed = PICT_OP(2, NULL);
        PictOpcode longFixed = PICT_OP(4, NULL);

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
        } else if (opcode == kPictOpUncompressedQT) {
            SET_PICT_OP(entry, kOpLongLength, "uncompressedQuicktime");
        } else
            /* BUG: 0x8001..0x80ff take a long length too, where Apple gives them no data */
            entry = longData;

        if (entry.handler != NULL) {

            THROW_ERR(entry.handler(stream, &s, &entry, opcode));
        } else {
            int32_t length;

            if (entry.length == kOpHandler) {
                ASSERT_FAIL(kATErrBadState);
                THROW(kDTErrNotImage);
            }
            if (entry.length == kOpWordLength) {
                unsigned short wordLength;

                THROW_ERR(DT_BufferRead(stream, &wordLength, 2));
                THROW_IF((length = Swap16(wordLength) - 2) < 0, kDTErrNotImage); /* BUG: the length does not count itself */
            } else if (entry.length == kOpLongLength) {
                ULong longLength;

                THROW_ERR(DT_BufferRead(stream, &longLength, 4));
                THROW_IF((length = Swap32(longLength) - 4) < 0, kDTErrNotImage); /* BUG: the length does not count itself */
            }
            if (entry.length == kOpWordSize) {
                unsigned short wordSize;

                THROW_ERR(DT_BufferRead(stream, &wordSize, 2));
                length = Swap16(wordSize) - 2;
            } else if (entry.length == kOpLongSize) {
                ULong longSize;

                THROW_ERR(DT_BufferRead(stream, &longSize, 4));
                length = Swap32(longSize) - 4;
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
                length = Swap16(commentSize);
            } else
                /* BUG: also overwrites the -2 / -3 lengths read above, so their skip runs on 0xfffffffe / 0xfffffffd until a stream error */
                length = entry.length;

            while (length > sizeof(skip)) {
                THROW_ERR(DT_BufferRead(stream, skip, sizeof(skip)));
                length -= sizeof(skip);
            }
            THROW_ERR(DT_BufferRead(stream, skip, length));
        }
    }

    if (s.image == NULL) {
        THROW_ERR(_DeferredImageCreate(&s, kPictBlankDepth, NULL, 1));
    }
done:
    if (s.locked)
        DT_ImageUnlock(s.image, s.mask);
    if (err != 0 && s.image != NULL)
        DT_ImageDispose(s.image);
    if (err != 0 && s.mask != NULL)
        DT_ImageDispose(s.mask);
    if (err == 0) {
        *imageOut = s.image;
        if (maskOut != NULL)
            *maskOut = s.mask;
    }
    return err;
}
