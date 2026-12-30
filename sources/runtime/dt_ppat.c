// COMPILE: -opt level=2,intrinsics,space -enum min -align 8 -Cpp_exceptions off
// COMPILER: mwccsym2 2.4.7 build 335 + MSL 2001
// COMPILE-WHY: AmbrosiaTools' line
/* QuickDraw's pixel patterns */

#include <stddef.h>
#include "burgertypes.h"
#include "burgerplat.h"
#include "burger.h"
#include "ambrosia.h"

/* unpacked from the big-endian resource */
typedef struct PpatPixMap {
    int32_t baseAddr;
    unsigned short rowBytes;
    PictRect bounds;
    short pmVersion;
    short packType;
    int32_t packSize;
    ULong hRes;
    ULong vRes;
    short pixelType;
    short pixelSize;
    short cmpCount;
    short cmpSize;
    ULong planeBytes;
    ULong pmTable;
    int32_t pmReserved;
} PpatPixMap;

typedef struct PpatRecord {
    short patType;
    ULong patMap;
    ULong patData;
    int32_t patXData;
    short patXValid;
    int32_t patXMap;
    unsigned char pat1Data[8];
    PpatPixMap map;
    ULong unk54; /* stand-in: only the size and the place are known */
    PictColorTable table;
} PpatRecord;

#define kFormatPpat         0x70706174    /* 'ppat' */
#define kPpatGamma          1.7
#define kRowBytesInvalid    0x4003        /* flag bits and an odd or unaligned row */

#define kMinDepth           8

#define kPpatMinSize        78
#define kPpatColorType      1
#define kPpatMapOffset      28
#define kPpatMapAt          2
#define kPpatDataAt         6
#define kPpatHResAt         50
#define kPpatVResAt         54
#define kPpatPixelSizeAt    60
#define kFixed72            0x00480000

/* type 1, at 72 dpi, its PixMap at 0x1c */
// FUNCTION: EVNOVA 0x0051770e
unsigned char PPAT_CheckFileType(const unsigned char *data, ULong size)
{
    unsigned short type;
    ULong value;

    if (size >= kPpatMinSize) {
        MemoryCopy(&type, data, sizeof(type));
        if (ATFromBE16(type) != kPpatColorType)
            return 0;
        MemoryCopy(&value, data + kPpatMapAt, sizeof(value));
        if (ATFromBE32(value) != kPpatMapOffset)
            return 0;
        MemoryCopy(&value, data + kPpatDataAt, sizeof(value));
        if (ATFromBE32(value) < kPpatMinSize)
            return 0;
        MemoryCopy(&value, data + kPpatHResAt, sizeof(value));
        if (ATFromBE32(value) != kFixed72)
            return 0;
        MemoryCopy(&value, data + kPpatVResAt, sizeof(value));
        if (ATFromBE32(value) != kFixed72)
            return 0;
        MemoryCopy(&type, data + kPpatPixelSizeAt, sizeof(type));
        if (ATFromBE16(type) != 1 && ATFromBE16(type) != 2 && ATFromBE16(type) != 4 &&
            ATFromBE16(type) != 8 && ATFromBE16(type) != 16 && ATFromBE16(type) != 32)
            return 0;
        return 1;
    }
    return 0;
}

/* 1 to 8 bits a pixel through the palette, 16 and 32 direct */
// FUNCTION: EVNOVA 0x00517979
int32_t PPAT_Decode(ITStream *stream, ITImage **imageOut, ITImage **maskOut,
                  ITTransparent *trans, ITBackground *bg)
{
    int32_t err;
    ULong y;
    unsigned char locked;
    void *row;
    unsigned char *indices;
    ITColor *pixels;
    ULong width;
    ULong height;
    ULong rowBytes;
    ITPalette palette;
    ITRect bounds;
    PpatRecord rec;
    ULong depth;
    ULong x;
    ULong i;
    ULong bit;
    ULong v;
    ULong w;
    ULong index;

    err = 0;
    locked = 0;
    row = NULL;
    indices = NULL;
    pixels = NULL;
    ASSERT(stream != NULL);
    ASSERT(imageOut != NULL);
    *imageOut = NULL;
    if (maskOut != NULL)
        *maskOut = NULL;
    if (trans != NULL)
        DT_AlphaInfoDefaults(trans);
    if (bg != NULL)
        DT_FileInfoDefaults(bg);
    MemoryClear(&rec, sizeof(rec));

    ReadWord(rec.patType);
    ReadLong(rec.patMap);
    ReadLong(rec.patData);
    ReadLong(rec.patXData);
    ReadWord(rec.patXValid);
    ReadLong(rec.patXMap);
    THROW_ERR(DT_BufferRead(stream, rec.pat1Data, sizeof(rec.pat1Data)));
    ReadLong(rec.map.baseAddr);
    ReadWord(rec.map.rowBytes);
    THROW_ERR(_PICT_ReadRect(stream, &rec.map.bounds));
    width = rec.map.bounds.right - rec.map.bounds.left;
    height = rec.map.bounds.bottom - rec.map.bounds.top;
    rowBytes = rec.map.rowBytes & kRowBytesMask;
    ReadWord(rec.map.pmVersion);
    ReadWord(rec.map.packType);
    ReadLong(rec.map.packSize);
    ReadLong(rec.map.hRes);
    ReadLong(rec.map.vRes);
    ReadWord(rec.map.pixelType);
    ReadWord(rec.map.pixelSize);
    ReadWord(rec.map.cmpCount);
    ReadWord(rec.map.cmpSize);
    ReadLong(rec.map.planeBytes);
    ReadLong(rec.map.pmTable);
    ReadLong(rec.map.pmReserved);

    THROW_IF(rec.map.bounds.left >= rec.map.bounds.right, kDTErrBadImage);
    THROW_IF(rec.map.bounds.top >= rec.map.bounds.bottom, kDTErrBadImage);
    THROW_IF((rec.map.rowBytes & kRowBytesInvalid) != 0, kDTErrBadImage);
    THROW_IF(rec.map.pmTable > stream->size, kDTErrBadImage);
    if (rec.map.pmTable != 0 && rec.map.pmTable < stream->size) {
        stream->pos = rec.map.pmTable;
        THROW_ERR(_PICT_ReadColorTable(stream, &rec.table));
        MemoryClear(&palette, sizeof(palette));
        palette.count = 1 << rec.map.pixelSize;
        for (i = 0; i <= rec.table.size; i++) {
            index = rec.table.flags & kCtabIndexed ? i : rec.table.entry[i].value;
            if (index < palette.count) {
                palette.entry[index].alpha = 0xff;
                palette.entry[index].red = rec.table.entry[i].red >> 8;
                palette.entry[index].green = rec.table.entry[i].green >> 8;
                palette.entry[index].blue = rec.table.entry[i].blue >> 8;
            }
        }
    }
    THROW_IF(rec.patData > stream->size, kDTErrBadImage);
    THROW_IF(rowBytes * height + rec.patData > stream->size, kDTErrBadImage);
    THROW_IF(rec.map.packType != 0, kDTErrBadImage);

    DT_SetRect(&bounds, 0, 0, width, height);
    depth = rec.map.pixelSize < kMinDepth ? kMinDepth : rec.map.pixelSize;
    /* BUG: with no colour table, palette is passed uninitialised */
    THROW_IF((*imageOut = DT_ImageCreate(&bounds, depth, depth == kMinDepth ? &palette : NULL)) == NULL, kATErrNoMemory);
    if (bg != NULL) {
        bg->format = kFormatPpat;
        bg->gamma = kPpatGamma;
    }
    THROW_IF((row = MemoryAllocate(rowBytes)) == NULL, kATErrNoMemory);
    if (rec.map.pixelSize > kMinDepth) {
        THROW_IF((pixels = MemoryAllocate(width * sizeof(ITColor))) == NULL, kATErrNoMemory);
    } else {
        THROW_IF((indices = MemoryAllocate(width)) == NULL, kATErrNoMemory);
    }
    THROW_ERR(DT_ImageLock(*imageOut, NULL, NULL, NULL));
    locked = 1;
    stream->pos = rec.patData;

    switch (rec.map.pixelSize) {
    case 1:
        for (y = 0; y < height; y++) {
            THROW_ERR(DT_BufferRead(stream, row, rowBytes));
            for (x = 0; x < width; x += 8) {
                ULong c;

                c = ((unsigned char *)row)[x >> 3];
                for (bit = 0; bit < 8; bit++, c >>= 1)
                    indices[x + 7 - bit] = c & 1; /* BUG: past the row when width is no multiple of 8 */
            }
            DT_ImageSetRawPixels(*imageOut, NULL, y, indices);
        }
        break;
    case 2:
        for (y = 0; y < height; y++) {
            THROW_ERR(DT_BufferRead(stream, row, rowBytes));
            for (x = 0; x < width; x += 4) {
                ULong c;

                c = ((unsigned char *)row)[x >> 2];
                for (bit = 0; bit < 4; bit++, c >>= 2)
                    indices[x + 3 - bit] = c & 3;
            }
            DT_ImageSetRawPixels(*imageOut, NULL, y, indices);
        }
        break;
    case 4:
        for (y = 0; y < height; y++) {
            THROW_ERR(DT_BufferRead(stream, row, rowBytes));
            for (x = 0; x < width; x += 2) {
                indices[x] = (((unsigned char *)row)[x >> 1] >> 4) & 0xf;
                indices[x + 1] = ((unsigned char *)row)[x >> 1] & 0xf;
            }
            DT_ImageSetRawPixels(*imageOut, NULL, y, indices);
        }
        break;
    case 8:
        for (y = 0; y < height; y++) {
            THROW_ERR(DT_BufferRead(stream, row, rowBytes));
            DT_ImageSetRawPixels(*imageOut, NULL, y, row);
        }
        break;
    case 16:
        for (y = 0; y < height; y++) {
            THROW_ERR(DT_BufferRead(stream, row, rowBytes));
            for (x = 0; x < width; x++) {
                ULong c;

                /* BUG: read little-endian, where the pattern's words are big-endian */
                v = ((unsigned short *)row)[x];
                pixels[x].alpha = 0xff;
                c = (v >> 10) & 0x1f;
                pixels[x].red = Expand5(c);
                c = (v >> 5) & 0x1f;
                pixels[x].green = Expand5(c);
                c = v & 0x1f;
                pixels[x].blue = Expand5(c);
            }
            DT_ImageSetRawColors(*imageOut, NULL, y, pixels);
        }
        break;
    case 32:
        for (y = 0; y < height; y++) {
            THROW_ERR(DT_BufferRead(stream, row, rowBytes));
            for (x = 0; x < width; x++) {
                /* BUG: read little-endian, where the pattern's longs are big-endian */
                w = ((ULong *)row)[x];
                pixels[x].alpha = 0xff;
                pixels[x].red = (w >> 16) & 0xff;
                pixels[x].green = (w >> 8) & 0xff;
                pixels[x].blue = w & 0xff;
            }
            DT_ImageSetRawColors(*imageOut, NULL, y, pixels);
        }
        break;
    }

done:
    if (indices != NULL)
        MemoryDeallocate(indices);
    if (pixels != NULL)
        MemoryDeallocate(pixels);
    if (row != NULL)
        MemoryDeallocate(row);
    if (locked)
        DT_ImageUnlock(*imageOut, NULL);
    if (err != 0 && *imageOut != NULL) {
        DT_ImageDispose(*imageOut);
        *imageOut = NULL;
    }
    return err;
}
