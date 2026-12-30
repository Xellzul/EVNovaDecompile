// COMPILE: -opt level=2,intrinsics,space -enum min -align 8 -Cpp_exceptions off
// COMPILER: mwccsym2 2.4.7 build 335 + MSL 2001
// COMPILE-WHY: AmbrosiaTools' line
/* Windows and OS/2 bitmaps */

#include <stddef.h>
#include "burgertypes.h"
#include "burgerplat.h"
#include "burger.h"
#include "ambrosia.h"

#define kRleEndOfLine       0
#define kRleEndOfBitmap     1
#define kRleDelta           2
#define kBmpMinSize         14
#define kBmpSizeOffset      2
#define kBmpBitsOffset      10
#define kBmpWinMinFile      54U
#define kBmpOs2MinFile      40U

/* `odd' starts on a low nibble; answers whether it stopped halfway through a byte */
// FUNCTION: EVNOVA 0x0051247c
unsigned char _BMP_ExpandNibbles(unsigned char *dst, const unsigned char *src, ULong count,
                           unsigned char odd)
{
    if (odd != 0 && count != 0) {
        *dst++ = *src++ & 0xf;
        count--;
    }
    while (count > 1) {
        *dst++ = (*src >> 4) & 0xf;
        *dst++ = *src++ & 0xf;
        count -= 2;
    }
    if (count != 0)
        *dst++ = (*src >> 4) & 0xf;
    return count;
}

/* bottom-up unless the height is negative */
#define RowAt(y) (height < 0 ? (y) : rows - (y) - 1)

/* BI_RLE8 and BI_RLE4 */
// FUNCTION: EVNOVA 0x005124d2
#line 47
int32_t _BMP_DecodePixels(ITStream *stream, ITImage *image, void *buf, unsigned char *row,
                  int32_t width, int32_t height, unsigned char rle4, ULong rows)
{
    int32_t err;
    ULong x;
    ULong y;
    ULong count;
    unsigned char odd;

    err = 0;
    x = 0;
    y = 0;
    ASSERT(stream != 0);
    ASSERT(image != 0);
    ASSERT(buf != 0);
    ASSERT(row != 0);
    ASSERT(width != 0);
    ASSERT(height != 0);
    ASSERT(rows != 0);


    do {
        THROW_ERR(DT_BufferRead(stream, buf, 2));
        if ((count = ((unsigned char *)buf)[0]) != 0) {
            if (rle4) {
                ((unsigned char *)buf)[0] = (((unsigned char *)buf)[1] >> 4) & 0xf;
                ((unsigned char *)buf)[1] = ((unsigned char *)buf)[1] & 0xf;
            }
            do {
                if (rle4) {
                    /* BUG: count runs down, so an odd run starts on the low nibble */
                    do
                        row[x++] = ((unsigned char *)buf)[count % 2];
                    while (--count != 0 && x < width);
                } else {
                    do
                        row[x++] = ((unsigned char *)buf)[1];
                    while (--count != 0 && x < width);
                }
                if (x == width) {
                    DT_ImageSetRawPixels(image, NULL, RowAt(y), row);
                    x = 0;
                    y++;
                }
            } while (count != 0 && y < rows);
            continue;
        }
        count = ((unsigned char *)buf)[1];
        switch (count) {
        case kRleEndOfLine:
            do
                row[x++] = 0;
            while (x < width);
            DT_ImageSetRawPixels(image, NULL, RowAt(y), row);
            x = 0;
            y++;
            break;
        case kRleEndOfBitmap:
            do
                row[x++] = 0;
            while (x < width);
            DT_ImageSetRawPixels(image, NULL, RowAt(y), row);
            x = 0;
            y++;
            MemoryClear(row, width);
            while (y < rows) {
                DT_ImageSetRawPixels(image, NULL, RowAt(y), row);
                x = 0;
                y++;
            }
            break;
        case kRleDelta:
#line 114
            THROW_ERR(DT_BufferRead(stream, buf, 2));
            count = x + ((unsigned char *)buf)[0];
            if (((unsigned char *)buf)[1] != 0) {
                do
                    row[x++] = 0;
                while (x < width);
                DT_ImageSetRawPixels(image, NULL, RowAt(y), row);
                x = 0;
                y++;
                ((unsigned char *)buf)[1]--;
            }
            MemoryClear(row, width);
            while (((unsigned char *)buf)[1] != 0 && y < rows) {
                DT_ImageSetRawPixels(image, NULL, RowAt(y), row);
                x = 0;
                y++;
                ((unsigned char *)buf)[1]--;
            }
            x = count;
            break;
        default:
            if (rle4) {
                odd = 0;


                THROW_ERR(DT_BufferRead(stream, buf, (count + 3) >> 2 << 1));
                while (x + count >= width && y < rows) {
                    odd = _BMP_ExpandNibbles(row + x, buf, width - x, odd);
                    /* BUG: += where -= was meant, and each row unpacks from the start of buf again */
                    count += width - x;
                    DT_ImageSetRawPixels(image, NULL, RowAt(y), row);
                    x = 0;
                    y++;
                }
                odd = _BMP_ExpandNibbles(row + x, buf, count, odd);
                x += count * 2 + (odd ? 1 : 0); /* BUG: count is in pixels: x += count is meant */
            } else {
#line 154
                THROW_ERR(DT_BufferRead(stream, buf, count + count % 2));
                while (x + count >= width && y < rows) {
                    MemoryCopy(row + x, buf, width - x);
                    /* BUG: += where -= was meant, and each row copies from the start of buf again */
                    count += width - x;
                    DT_ImageSetRawPixels(image, NULL, RowAt(y), row);
                    x = 0;
                    y++;
                }
                MemoryCopy(row + x, buf, count);
                x += count;
            }
            break;
        }
    } while (y < rows);
done:
    return err;
}

/* "BM", or "BA" for an OS/2 array */
// FUNCTION: EVNOVA 0x00512903
unsigned char BMP_CheckFileType(const void *buffer, ULong size)
{
    const unsigned char *data = buffer;
    int32_t fileSize;

    fileSize = 0;
    if (size > 6) {
        MemoryCopy(&fileSize, data + kBmpSizeOffset, sizeof(fileSize));
        FixLE32(fileSize);
    }
    if (size >= kBmpMinSize && data[0] == 'B' && data[1] == 'M' && fileSize > kBmpWinMinFile &&
        (data[kBmpBitsOffset] != 0 || data[kBmpBitsOffset + 1] != 0 ||
         data[kBmpBitsOffset + 2] != 0 || data[kBmpBitsOffset + 3] != 0))
        return 1;
    if (size >= kBmpMinSize && data[0] == 'B' && data[1] == 'A' && fileSize >= kBmpOs2MinFile &&
        (data[kBmpBitsOffset] != 0 || data[kBmpBitsOffset + 1] != 0 ||
         data[kBmpBitsOffset + 2] != 0 || data[kBmpBitsOffset + 3] != 0))
        return 1;
    return 0;
}

/* BITMAPFILEHEADER, and BITMAPINFOHEADER with the masks of BI_BITFIELDS, as the loader unpacks them */
typedef struct BmpFileHeader {
    short bfType;
    int32_t bfSize;
    short bfReserved1;
    short bfReserved2;
    int32_t bfOffBits;
} BmpFileHeader;

typedef struct BmpArrayHeader {
    short type;
    int32_t size;
    int32_t next;
    short cx;
    short cy;
} BmpArrayHeader;

typedef struct BmpInfoHeader {
    int32_t biSize;
    int32_t biWidth;
    int32_t biHeight;
    short biPlanes;
    short biBitCount;
    int32_t biCompression;
    int32_t biSizeImage;
    int32_t biXPelsPerMeter;
    int32_t biYPelsPerMeter;
    int32_t biClrUsed;
    int32_t biClrImportant;
    ULong redMask;
    ULong greenMask;
    ULong blueMask;
    ULong alphaMask;
} BmpInfoHeader;

#define kBmpTypeBM          0x424d        /* "BM" */
#define kBmpTypeBA          0x4241        /* "BA", an OS/2 bitmap array */
#define kBmpArrayEntry      40U
#define kBmpRGB             0
#define kBmpRLE8            1
#define kBmpRLE4            2
#define kBmpBitFields       3
#define kBmpSkipChunk       256
#define kFormatBmp          0x424d5066    /* 'BMPf' */
#define kBmpGamma           2.2

/* a mask's shift, and the factor that widens its width to 16 bits */
#define MaskShape(m, mask, shift, scale)                    \
    m = (mask);                                             \
    if (m != 0) {                                           \
        for (shift = 0; (m & 1) == 0; shift++)              \
            m >>= 1;                                        \
        for (scale = 0; m != 0; scale++)                    \
            m >>= 1;                                        \
        scale = gDT_Mults[scale];                           \
    }

#undef RowAt
#define RowAt(y) (info.biHeight < 0 ? (y) : rows - (y) - 1)

/* the first bitmap of an OS/2 array */
// FUNCTION: EVNOVA 0x0051299a
#line 179
int32_t BMP_Decode(ITStream *stream, ITImage **imageOut, ITImage **maskOut,
                  ITTransparent *trans, ITBackground *bg)
{
    int32_t err;
    ULong y;
    ULong rShift;
    ULong gShift;
    ULong bShift;
    ULong aShift;
    unsigned short rScale;
    ULong n;
    unsigned short gScale;
    unsigned short bScale;
    unsigned short aScale;
    unsigned char locked;
    unsigned char triples;
    void *row;
    unsigned char *indices;
    ITColor *pixels;
    ULong consumed;
    ULong rows;
    ULong width4;
    ULong x;
    ULong k;
    ULong depth;
    ULong bit;
    unsigned char quads[256 * 4];
    unsigned char scratch[kBmpSkipChunk];
    BmpArrayHeader array;
    BmpFileHeader file;
    BmpInfoHeader info;
    ITPalette palette;
    ITRect bounds;

    err = 0;
    rShift = 0;
    gShift = 0;
    bShift = 0;
    aShift = 0;
    rScale = 0;
    gScale = 0;
    bScale = 0;
    aScale = 0;
    locked = 0;
    triples = 0;
    row = NULL;
    indices = NULL;
    pixels = NULL;
    consumed = 0;
    width4 = 0;
    ASSERT(stream != 0);
    ASSERT(imageOut != 0);
    *imageOut = NULL;
    if (maskOut != NULL)
        *maskOut = NULL;
    if (trans != NULL)
        DT_AlphaInfoDefaults(trans);
    if (bg != NULL)
        DT_FileInfoDefaults(bg);

    MemoryClear(&array, sizeof(array));
    do {
        MemoryClear(&file, sizeof(file));


        THROW_ERR(DT_BufferRead(stream, &file.bfType, 2));

        THROW_ERR(DT_BufferRead(stream, &file.bfSize, 4));

        THROW_ERR(DT_BufferRead(stream, &file.bfReserved1, 2));

        THROW_ERR(DT_BufferRead(stream, &file.bfReserved2, 2));

        THROW_ERR(DT_BufferRead(stream, &file.bfOffBits, 4));
        file.bfType = FromBE16(file.bfType);
        if (file.bfType == kBmpTypeBA) {
#line 258
            THROW_IF(array.type != 0, kDTErrNotImage);
            ASSERT(sizeof(array) == sizeof(file));
            MemoryCopy(&array, &file, sizeof(array));
            FixLE32(array.size);
            FixLE32(array.next);
            FixLE16(array.cx);
            FixLE16(array.cy);
#line 269
            THROW_IF(array.size != kBmpArrayEntry, kDTErrNotImage);
        } else if (file.bfType == kBmpTypeBM) {
            FixLE32(file.bfSize);
            FixLE16(file.bfReserved1);
            FixLE16(file.bfReserved2);
            FixLE32(file.bfOffBits);
#line 278
            THROW_IF(file.bfSize <= kBmpWinMinFile, kDTErrNotImage);


            THROW_IF(file.bfOffBits < kBmpWinMinFile, kDTErrNotImage);
        } else {
            THROW(kDTErrNotImage);
        }
    } while (file.bfType == kBmpTypeBA);

    MemoryClear(&info, sizeof(info));
#line 292
    THROW_ERR(DT_BufferRead(stream, &info.biSize, 4));
    FixLE32(info.biSize);
    if (info.biSize <= sizeof(info)) {
#line 298
        THROW_ERR(DT_BufferRead(stream, &info.biWidth, info.biSize - sizeof(info.biSize)));
        consumed = info.biSize;
    } else {
#line 304
        THROW_ERR(DT_BufferRead(stream, &info.biWidth, sizeof(info) - sizeof(info.biSize)));
        consumed = sizeof(info);
    }
    FixLE32(info.biWidth);
    FixLE32(info.biHeight);
    FixLE16(info.biPlanes);
    FixLE16(info.biBitCount);
    FixLE32(info.biCompression);
    FixLE32(info.biSizeImage);
    FixLE32(info.biXPelsPerMeter);
    FixLE32(info.biYPelsPerMeter);
    FixLE32(info.biClrUsed);
    FixLE32(info.biClrImportant);
    FixLE32(info.redMask);
    FixLE32(info.greenMask);
    FixLE32(info.blueMask);
    FixLE32(info.alphaMask);
#line 326
    THROW_IF(info.biWidth == 0, kDTErrBadImage);
    THROW_IF(info.biHeight == 0, kDTErrBadImage);


    THROW_IF(info.biBitCount != 1 && info.biBitCount != 4 && info.biBitCount != 8 &&
        info.biBitCount != 16 && info.biBitCount != 24 && info.biBitCount != 32, kDTErrBadImage);
#line 335
    THROW_IF(info.biCompression != kBmpRGB && info.biCompression != kBmpRLE8 &&
        info.biCompression != kBmpRLE4 && info.biCompression != kBmpBitFields, kDTErrBadImage);

    THROW_IF(info.biCompression == kBmpRLE8 && info.biBitCount != 8, kDTErrBadImage);

    THROW_IF(info.biCompression == kBmpRLE4 && info.biBitCount != 4, kDTErrBadImage);


    THROW_IF(info.biCompression == kBmpBitFields && info.biBitCount != 16 && info.biBitCount != 32, kDTErrBadImage);

    THROW_IF(info.biCompression == kBmpBitFields &&
        (info.redMask == 0 || info.greenMask == 0 || info.blueMask == 0), kDTErrBadImage);

    THROW_IF(info.biClrUsed > 1 << info.biBitCount, kDTErrBadImage);
    if (info.biBitCount == 16 && info.biCompression == kBmpRGB) {
        info.biCompression = kBmpBitFields;
        info.redMask = 0x7c00;
        info.greenMask = 0x3e0;
        info.blueMask = 0x1f;
    } else if (info.biBitCount == 32 && info.biCompression == kBmpRGB) {
        info.biCompression = kBmpBitFields;
        info.redMask = 0xff0000;
        info.greenMask = 0xff00;
        info.blueMask = 0xff;
    }
    MaskShape(n, info.redMask, rShift, rScale)
    MaskShape(n, info.greenMask, gShift, gScale)
    MaskShape(n, info.blueMask, bShift, bScale)
    MaskShape(n, info.alphaMask, aShift, aScale)

    while ((n = info.biSize - consumed) != 0) {
        if (n > kBmpSkipChunk)
            n = kBmpSkipChunk;
#line 390
        THROW_ERR(DT_BufferRead(stream, scratch, n));
        consumed = consumed + n;
    }
    if (info.biBitCount <= 8) {
        if (info.biClrUsed == 0)
            info.biClrUsed = 1 << info.biBitCount;
#line 399
        THROW_ERR(DT_BufferRead(stream, quads, info.biClrUsed * (triples ? 3 : 4))); /* BUG: nobody sets triples for an OS/2 file */
    } else {
        info.biClrUsed = 0;
    }
#line 408
    THROW_IF(file.bfOffBits < stream->pos, kDTErrBadImage);
    while ((n = file.bfOffBits - stream->pos) != 0) {
        if (n > kBmpSkipChunk)
            n = kBmpSkipChunk;
#line 411
        THROW_ERR(DT_BufferRead(stream, scratch, n));
    }

    palette.count = info.biClrUsed;
    for (n = k = 0; n < palette.count; n++, k += triples ? 3 : 4) {
        palette.entry[n].alpha = 0xff;
        palette.entry[n].red = quads[k + 2];
        palette.entry[n].green = quads[k + 1];
        palette.entry[n].blue = quads[k];
    }
    DT_SetRect(&bounds, 0, 0, info.biWidth, ABS(info.biHeight));
    depth = info.biBitCount < 8 ? kIndexedDepth : info.biBitCount;
#line 426
    THROW_IF((*imageOut = DT_ImageCreate(&bounds, depth, palette.count ? &palette : NULL)) == NULL, kATErrNoMemory);
    n = (info.biWidth * info.biBitCount + 31) / 32 * 32 / 8;
    width4 = (info.biWidth + 3) / 4 * 4;
    rows = ABS(info.biHeight);
    if (bg != NULL) {
        bg->format = kFormatBmp;
        bg->gamma = kBmpGamma;
    }
#line 439
    THROW_IF((row = MemoryAllocate(n)) == NULL, kATErrNoMemory);
    if (info.biBitCount > 8) {

        THROW_IF((pixels = MemoryAllocate(width4 * sizeof(ITColor))) == NULL, kATErrNoMemory);
    } else {

        THROW_IF((indices = MemoryAllocate(width4)) == NULL, kATErrNoMemory);
    }

    THROW_ERR(DT_ImageLock(*imageOut, NULL, NULL, NULL));
    locked = 1;

    switch (info.biBitCount) {
    case 1:
        for (y = 0; y < rows; y++) {


            THROW_ERR(DT_BufferRead(stream, row, n));
            for (x = 0; x < info.biWidth; x += 8) {
                ULong c = ((unsigned char *)row)[x >> 3];

                for (bit = 0; bit < 8; bit++, c >>= 1)
                    indices[x + 7 - bit] = c & 1; /* BUG: past the row when the width is no multiple of 8 */
            }
            DT_ImageSetRawPixels(*imageOut, NULL, RowAt(y), indices);
        }
        break;
    case 4:
        if (info.biCompression == kBmpRLE4) {
#line 471
            THROW_ERR(_BMP_DecodePixels(stream, *imageOut, row, indices, width4, info.biHeight, 1, rows));
            break;
        }
        for (y = 0; y < rows; y++) {
            THROW_ERR(DT_BufferRead(stream, row, n));
            _BMP_ExpandNibbles(indices, row, info.biWidth, 0);
            DT_ImageSetRawPixels(*imageOut, NULL, RowAt(y), indices);
        }
        break;
    case 8:
        if (info.biCompression == kBmpRLE8) {
#line 488
            THROW_ERR(_BMP_DecodePixels(stream, *imageOut, row, indices, width4, info.biHeight, 0, rows));
            break;
        }
        for (y = 0; y < rows; y++) {
            THROW_ERR(DT_BufferRead(stream, row, n));
            DT_ImageSetRawPixels(*imageOut, NULL, RowAt(y), row);
        }
        break;
    case 16:
        for (y = 0; y < rows; y++) {
#line 503
            THROW_ERR(DT_BufferRead(stream, row, n));
            for (x = 0; x < info.biWidth; x++) {
                ULong t;
                ULong v = ((unsigned short *)row)[x];

                t = (v & info.redMask) >> rShift;
                pixels[x].red = (unsigned short)t * rScale >> 8;
                t = (v & info.greenMask) >> gShift;
                pixels[x].green = (unsigned short)t * gScale >> 8;
                t = (v & info.blueMask) >> bShift;
                pixels[x].blue = (unsigned short)t * bScale >> 8;
                /* BUG: alpha is read with the blue mask and shift (here and in the 32-bit rows) */
                t = (v & info.blueMask) >> bShift;
                pixels[x].alpha = (unsigned short)t * aScale >> 8;
            }
            DT_ImageSetRawColors(*imageOut, NULL, RowAt(y), pixels);
        }
        break;
    case 24:
        for (y = 0; y < rows; y++) {


            THROW_ERR(DT_BufferRead(stream, row, n));
            for (x = 0; x < info.biWidth; x++) {
                pixels[x].blue = ((unsigned char *)row)[x * 3];
                pixels[x].green = ((unsigned char *)row)[x * 3 + 1];
                pixels[x].red = ((unsigned char *)row)[x * 3 + 2];
                pixels[x].alpha = 0xff;
            }
            DT_ImageSetRawColors(*imageOut, NULL, RowAt(y), pixels);
        }
        break;
    case 32:
        for (y = 0; y < rows; y++) {
#line 541
            THROW_ERR(DT_BufferRead(stream, row, n));
            for (x = 0; x < info.biWidth; x++) {
                ULong t;
                ULong w = ((ULong *)row)[x];

                t = (w & info.redMask) >> rShift;
                pixels[x].red = (unsigned short)t * rScale >> 8;
                t = (w & info.greenMask) >> gShift;
                pixels[x].green = (unsigned short)t * gScale >> 8;
                t = (w & info.blueMask) >> bShift;
                pixels[x].blue = (unsigned short)t * bScale >> 8;
                t = (w & info.blueMask) >> bShift;
                pixels[x].alpha = (unsigned short)t * aScale >> 8;
            }
            DT_ImageSetRawColors(*imageOut, NULL, RowAt(y), pixels);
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
