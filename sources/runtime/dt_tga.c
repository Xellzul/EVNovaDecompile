// COMPILE: -opt level=2,intrinsics,space -enum min -align 8 -Cpp_exceptions off
// COMPILER: mwccsym2 2.4.7 build 335 + MSL 2001
// COMPILE-WHY: AmbrosiaTools' line
/* Targa files */

#include <stddef.h>
#include "burgertypes.h"
#include "burgerplat.h"
#include "burger.h"
#include "ambrosia.h"

typedef struct TGAHeader {
    unsigned char idLength;
    unsigned char colorMapType;
    unsigned char imageType;
    unsigned short colorMapFirst;
    unsigned short colorMapLength;
    unsigned char colorMapDepth;
    short xOrigin;
    short yOrigin;
    unsigned short width;
    unsigned short height;
    unsigned char pixelDepth;
    unsigned char descriptor;
} TGAHeader;

#define kTGAFileHeaderSize  18
#define kTGANoImage         0
#define kTGAMapped          1
#define kTGATrueColor       2
#define kTGAGray            3
#define kTGAMappedRLE       9
#define kTGATrueColorRLE    10
#define kTGAGrayRLE         11
#define kTGANegative        0x8000
#define kTGAInterleave      0xc0

/* the Targa 2.0 footer and extension area */
typedef struct TGAFooter {
    ULong extensionOffset;
    ULong developerOffset;
    char signature[16];
    char dot;
    char terminator;
} TGAFooter;

typedef struct TGAExtension {
    unsigned short size;
    char authorName[41];
    char authorComment[324];
    unsigned short dateTime[6];
    char jobName[41];
    unsigned short jobTime[3];
    char softwareId[41];
    unsigned char softwareVersion[3];
    ULong keyColor;
    unsigned short pixelRatioNum;
    unsigned short pixelRatioDen;
    unsigned short gammaNum;
    unsigned short gammaDen;
    ULong colorCorrectionOffset;
    ULong postageStampOffset;
    ULong scanLineOffset;
    unsigned char attributesType;
} TGAExtension;

#define kTGAFooterSize      26
#define kTGAMinFooterFile   (kTGAFileHeaderSize + kTGAFooterSize)
#define kTGASignature       "TRUEVISION-XFILE."
#define kTGAExtensionSize   495
#define kTGAAttrMax         4
#define kTGAAttrAlpha       3             /* useful alpha data */
#define kTGARLE             8             /* image type bit */
#define kTGARunPacket       0x80
#define kTGARunCount        0x7f
#define kTGARightToLeft     0x10U
#define kTGATopToBottom     0x20U
#define kTGAAlphaBits       0x0f
#define kTGAAlpha16         0x8000
#define kFormatTarga        0x54504943    /* 'TPIC' */
#define kTGADefaultGamma    2.2
#define kKey5BitMask        0xf1 /* BUG: 0xf8 is meant */
#define kKey8BitMask        0xff
#define kMaskDepth          8
#define kPaletteMax         256

// FUNCTION: EVNOVA 0x00518757
int32_t DT_ReverseBytes(char *p, ULong n) /* BUG: returns nothing */
{
    ULong i;
    ULong j;
    char t;

    for (i = 0, j = n - 1; i < n >> 1; i++, j--) {
        t = p[i];
        p[i] = p[j];
        p[j] = p[i]; /* BUG: t was meant, so the second half becomes a mirror of the first */
    }
}

// FUNCTION: EVNOVA 0x00518786
int32_t _TGA_ReverseColors(ULong *p, ULong n) /* BUG: returns nothing */
{
    ULong i;
    ULong j;
    ITColor t;

    for (i = 0, j = n - 1; i < n >> 1; i++, j--) {
        t = ((ITColor *)p)[i];
        p[i] = p[j];
        p[j] = p[i]; /* BUG: as in DT_ReverseBytes */
    }
}

#if TARGET_OS_MAC
#define LE16(v) ((((v) >> 8) & 0xff) | (((v) & 0xff) << 8))
#else
#define LE16(v) (v)
#endif
#if TARGET_OS_MAC && NOVA_VER > 10008
#undef FixLE16
#undef FixLE32
#define FixLE16(v) (v) = Swap16(v)
#define FixLE32(v) (v) = Swap32(v)
#endif

// FUNCTION: EVNOVA 0x005187bd
unsigned char TGA_CheckFileType(const void *buffer, ULong size)
{
    const unsigned char *data = buffer;
    TGAHeader h;

    if (size >= kTGAFileHeaderSize) {
        MemoryClear(&h, sizeof(h));
        MemoryCopy(&h.idLength, data, 1);
        MemoryCopy(&h.colorMapType, data + 1, 1);
        MemoryCopy(&h.imageType, data + 2, 1);
        MemoryCopy(&h.colorMapFirst, data + 3, 2);
        FixLE16(h.colorMapFirst);
        MemoryCopy(&h.colorMapLength, data + 5, 2);
        FixLE16(h.colorMapLength);
        MemoryCopy(&h.colorMapDepth, data + 7, 1);
        MemoryCopy(&h.xOrigin, data + 8, 2);
        FixLE16(h.xOrigin);
        MemoryCopy(&h.yOrigin, data + 10, 2);
        FixLE16(h.yOrigin);
        MemoryCopy(&h.width, data + 12, 2);
        FixLE16(h.width);
        MemoryCopy(&h.height, data + 14, 2);
        FixLE16(h.height);
        MemoryCopy(&h.pixelDepth, data + 16, 1);
        MemoryCopy(&h.descriptor, data + 17, 1);

        if (h.colorMapType != 0 && h.colorMapType != 1)
            return 0;
        switch (h.imageType) {
        case kTGAMapped:
        case kTGAMappedRLE:
            if (h.colorMapType == 0)
                return 0;
            break;
        case kTGATrueColor:
        case kTGATrueColorRLE:
            break;
        case kTGAGray:
        case kTGAGrayRLE:
            if (h.colorMapType == 1)
                return 0;
            break;
        case kTGANoImage:
        default:
            return 0;
        }
        if (h.colorMapType == 1 && h.colorMapFirst >= h.colorMapLength)
            return 0;
        switch (h.colorMapDepth) {
        case 0:
            if (h.colorMapType == 1)
                return 0;
            break;
        case 15:
        case 16:
        case 24:
        case 32:
            if (h.colorMapType == 0)
                return 0;
            break;
        default:
            return 0;
        }
        if ((h.width & kTGANegative) != 0)
            return 0;
        if ((h.height & kTGANegative) != 0)
            return 0;
        switch (h.pixelDepth) {
        case 8:
            break;
        case 16:
        case 24:
        case 32:
            if (h.imageType == kTGAMapped || h.imageType == kTGAMappedRLE)
                return 0;
            break;
        default:
            return 0;
        }
        if ((h.descriptor & kTGAInterleave) != 0)
            return 0;
        return 1;
    }
    return 0;
}

/* a 5-bit channel at the top of a byte, its top bits repeated below */
#define Widen5(c) ((c) | (c) >> 5)

/* a field of the header, the footer or the extension */
#define ReadField(f) \
    do { THROW_ERR(DT_BufferRead(stream, &(f), sizeof(f))); } while (0)
#define ReadLEWord(f) \
    do { THROW_ERR(DT_BufferRead(stream, &(f), 2)); FixLE16(f); } while (0)
#define ReadLELong(f) \
    do { THROW_ERR(DT_BufferRead(stream, &(f), 4)); FixLE32(f); } while (0)

/* the colours into a new image, the alpha into an 8-bit mask */
// FUNCTION: EVNOVA 0x005189a5
int32_t TGA_Decode(ITStream *stream, ITImage **imageOut, ITImage **maskOut,
                  ITTransparent *trans, ITBackground *bg)
{
    int32_t err;
    char *cmap;
    char *row;
    ITColor *pixels;
    unsigned char locked;
    unsigned char hasAlpha;
    unsigned char rightToLeft;
    unsigned char topToBottom;
    ULong x;
    ULong y;
    ULong width;
    ULong height;
    ULong carry;
    ULong count;
    ULong i;
    ULong size;
    ULong k;
    ULong r;
    ULong g;
    ULong b;
    unsigned char keyMask;
    unsigned char id[255];
    unsigned char packet;
    TGAHeader h;
    TGAFooter footer;
    TGAExtension ext;
    ITPalette palette;
    ITRect bounds;
    ITColor color;
    unsigned char index;
    unsigned short word;

    err = 0;
    cmap = NULL;
    size = 0;
    row = NULL;
    pixels = NULL;
    locked = 0;
    hasAlpha = 0;
    rightToLeft = 0;
    topToBottom = 0;
    ASSERT(stream != NULL);
    ASSERT(imageOut != NULL);
    *imageOut = NULL;
    if (maskOut != NULL)
        *maskOut = NULL;
    if (trans != NULL)
        DT_AlphaInfoDefaults(trans);
    if (bg != NULL)
        DT_FileInfoDefaults(bg);

    MemoryClear(&h, sizeof(h));
    ReadField(h.idLength);
    ReadField(h.colorMapType);
    ReadField(h.imageType);
    ReadLEWord(h.colorMapFirst);
    ReadLEWord(h.colorMapLength);
    ReadField(h.colorMapDepth);
    ReadLEWord(h.xOrigin);
    ReadLEWord(h.yOrigin);
    ReadLEWord(h.width);
    ReadLEWord(h.height);
    ReadField(h.pixelDepth);
    ReadField(h.descriptor);

    MemoryClear(&footer, sizeof(footer));
    if (stream->size > kTGAMinFooterFile) {
        i = stream->pos;
        stream->pos = stream->size - kTGAFooterSize;
        ReadLELong(footer.extensionOffset);
        ReadLELong(footer.developerOffset);
        ReadField(footer.signature);
        ReadField(footer.dot);
        ReadField(footer.terminator);
        stream->pos = i;
        if (footer.terminator != 0 || StringCompare(footer.signature, kTGASignature) != 0)
            MemoryClear(&footer, sizeof(footer));
        THROW_IF(footer.extensionOffset >= stream->size, kDTErrBadImage);
        THROW_IF(footer.developerOffset >= stream->size, kDTErrBadImage);
    }

    MemoryClear(&ext, sizeof(ext));
    if (footer.extensionOffset != 0) {
        i = stream->pos;
        stream->pos = footer.extensionOffset;
        ReadLEWord(ext.size);
        if (ext.size == kTGAExtensionSize) {
            THROW_IF(footer.extensionOffset + ext.size >= stream->size, kDTErrBadImage);
            ReadField(ext.authorName);
            ReadField(ext.authorComment);
            for (i = 0; i < 6; i++) {
                ReadLEWord(ext.dateTime[i]);
            }
            ReadField(ext.jobName);
            for (i = 0; i < 3; i++) {
                ReadLEWord(ext.jobTime[i]);
            }
            ReadField(ext.softwareId);
            ReadField(ext.softwareVersion);
            ReadField(ext.keyColor);
            ReadLEWord(ext.pixelRatioNum);
            ReadLEWord(ext.pixelRatioDen);
            ReadLEWord(ext.gammaNum);
            ReadLEWord(ext.gammaDen);
            ReadLELong(ext.colorCorrectionOffset);
            ReadLELong(ext.postageStampOffset);
            ReadLELong(ext.scanLineOffset);
            ReadField(ext.attributesType);
        } else {
            MemoryClear(&ext, sizeof(ext));
        }
        stream->pos = i; /* BUG: the loops above used i: it is 3, the place is lost */
        THROW_IF(ext.attributesType >= kTGAAttrMax, kDTErrBadImage);
    }

    if (h.idLength != 0) {
        /* BUG: skips one byte of the image ID, not idLength */
        THROW_ERR(DT_BufferRead(stream, id, 1));
    }
    if (h.colorMapType == 1) {
        /* BUG: the depth is in bits, so 8x the map's bytes are allocated and read */
        size = h.colorMapLength * h.colorMapDepth;
        THROW_IF((cmap = MemoryAllocate(size)) == NULL, kATErrNoMemory);
        THROW_ERR(DT_BufferRead(stream, cmap, size));
    }

    palette.count = 0;
    if (cmap != NULL) {
        palette.count = h.colorMapLength - h.colorMapFirst;
        if (palette.count > kPaletteMax)
            palette.count = kPaletteMax;
        switch (h.colorMapDepth) {
        case 15:
        case 16:
            /* BUG: k is both the byte offset and the colour word it reads, and the bytes are
               read signed */
            for (i = k = 0; i < palette.count; i++, k += 2) {
                k = cmap[k] | (cmap[k + 1] << 8);
                palette.entry[i].alpha = 0xff;
                r = (k & 0x7c00) >> 7;
                palette.entry[i].red = Widen5(r);
                g = (k & 0x3e0) >> 2;
                palette.entry[i].green = Widen5(g);
                b = (k & 0x1f) << 3;
                palette.entry[i].blue = Widen5(b);
            }
            break;
        case 24:
        case 32:
            for (i = k = 0; i < palette.count; i++, k += h.colorMapDepth / 8) {
                palette.entry[i].alpha = 0xff;
                palette.entry[i].red = cmap[k + 2];
                palette.entry[i].green = cmap[k + 1];
                palette.entry[i].blue = cmap[k];
            }
            break;
        }
    } else if (h.imageType == kTGAGray || h.imageType == kTGAGrayRLE) {
        /* BUG: palette.count is 0 for a greyscale image, so the ramp is never built */
        for (i = 0; i < palette.count; i++) {
            palette.entry[i].alpha = 0xff;
            palette.entry[i].red = i;
            palette.entry[i].green = i;
            palette.entry[i].blue = i;
        }
    }

    DT_SetRect(&bounds, h.xOrigin, -h.yOrigin, h.width, h.height); /* BUG: right and bottom are meant, not the size */
    THROW_IF((*imageOut = DT_ImageCreate(&bounds, h.pixelDepth, palette.count ? &palette : NULL)) == NULL, kATErrNoMemory);
    if (bg != NULL) {
        bg->format = kFormatTarga;
        /* BUG: gammaDen / gammaDen, always 1.0; gammaNum is never read */
        if (ext.gammaDen != 0)
            bg->gamma = (double)ext.gammaDen / (double)ext.gammaDen;
        else
            bg->gamma = kTGADefaultGamma;
    }
    if (trans != NULL) {
        color.red = ((unsigned char *)&ext.keyColor)[2];
        color.green = ((unsigned char *)&ext.keyColor)[1];
        color.blue = ((unsigned char *)&ext.keyColor)[0];
        if (h.pixelDepth == 8) {
            keyMask = h.colorMapDepth <= 16 ? kKey5BitMask : kKey8BitMask;
            if (ext.keyColor != 0) {
                color.red &= keyMask;
                color.green &= keyMask;
                color.blue &= keyMask;
                for (i = 0; i < palette.count; i++) {
                    /* BUG: `entry & keyMask == key' is entry & (keyMask == key) */
                    if ((palette.entry[i].red & keyMask == color.red) &&
                        (palette.entry[i].green & keyMask == color.green) &&
                        (palette.entry[i].blue & keyMask == color.blue)) {
                        trans->mode = kTransparentKey;
                        trans->key.alpha = i;
                        break;
                    }
                }
            }
        } else if (h.pixelDepth == 24) {
            if (ext.keyColor != 0) {
                trans->mode = kTransparentKey;
                trans->key.alpha = 0;
                trans->key.red = color.red;
                trans->key.green = color.green;
                trans->key.blue = color.blue;
            }
        } else if (ext.attributesType == kTGAAttrAlpha) {
            trans->mode = kTransparentAlpha;
        } else if (ext.keyColor != 0) {
            trans->mode = kTransparentKey;
            trans->key.alpha = 0;
            trans->key.red = color.red;
            trans->key.green = color.green;
            trans->key.blue = color.blue;
        }
    }

    /* BUG: bits, not bytes: the row buffer is 8x too large */
    i = h.width * h.pixelDepth;
    width = h.width;
    height = h.height;
    if ((h.descriptor & kTGARightToLeft) != 0)
        rightToLeft = 1;
    if ((h.descriptor & kTGATopToBottom) != 0)
        topToBottom = 1;
    if ((h.descriptor & kTGAAlphaBits) != 0) {
        THROW_IF(h.pixelDepth == 8 || h.pixelDepth == 24, kDTErrBadImage);
        THROW_IF(h.pixelDepth == 16 && (h.descriptor & kTGAAlphaBits) > 1, kDTErrBadImage);
        THROW_IF(h.pixelDepth == 32 && (h.descriptor & kTGAAlphaBits) != 8, kDTErrBadImage);
        if (ext.attributesType > 1)
            hasAlpha = 1;
        else if (ext.size == 0)
            hasAlpha = 1;
    } else {
        if (ext.attributesType > 1)
            hasAlpha = 1;
        else if (ext.size == 0)
            hasAlpha = 1; /* BUG: the file has no alpha bits here */
    }
    if (hasAlpha && maskOut != NULL) {
        THROW_IF((*maskOut = DT_ImageCreate(&bounds, kMaskDepth, &gDT_AlphaPalette)) == NULL, kATErrNoMemory);
        if (trans != NULL) {
            trans->mode = kTransparentMask;
            trans->key.alpha = 0xff;
        }
    }
    THROW_IF((row = MemoryAllocate(i)) == NULL, kATErrNoMemory);
    if (h.pixelDepth > 8) {
        THROW_IF((pixels = MemoryAllocate(width * sizeof(ITColor))) == NULL, kATErrNoMemory);
    }
    /* BUG: *maskOut is read without the NULL test the entry makes on maskOut (here and below) */
    THROW_ERR(DT_ImageLock(*imageOut, *maskOut, NULL, NULL));
    locked = 1;

    switch (h.pixelDepth) {
    case 8:
        /* BUG: carry is only ever 0 (all three depths): a packet crossing the row end is
           rejected as bad data */
        carry = 0;
        for (y = 0; y < height; y++) {
            if (carry != 0) {
                count = carry;
                carry = 0;
            } else {
                count = (h.imageType & kTGARLE) != 0 ? 0 : width;
            }
            packet = 0;
            for (x = 0; x < width; ) {
                if (count == 0) {
                    THROW_ERR(DT_BufferRead(stream, &packet, 1));
                    count = (packet & kTGARunCount) + 1;
                }
                if (x + count > width) {
                    THROW(kDTErrBadImage);
                    carry = x + count - width;
                    count -= carry;
                }
                if ((packet & kTGARunPacket) != 0) {
                    THROW_ERR(DT_BufferRead(stream, &index, 1));
                    while (count--)
                        row[x++] = index;
                } else {
                    THROW_ERR(DT_BufferRead(stream, row + x, count));
                    x += count;
                }
                count = 0;
            }
            if (rightToLeft)
                DT_ReverseBytes(row, width);
            DT_ImageSetRawPixels(*imageOut, *maskOut, topToBottom ? y : height - y - 1, (unsigned char *)row);
        }
        break;
    case 16:
        carry = 0;
        for (y = 0; y < height; y++) {
            if (carry != 0) {
                count = carry;
                carry = 0;
            } else {
                count = (h.imageType & kTGARLE) != 0 ? 0 : width;
            }
            packet = 0;
            for (x = 0; x < width; ) {
                if (count == 0) {
                    THROW_ERR(DT_BufferRead(stream, &packet, 1));
                    count = (packet & kTGARunCount) + 1;
                }
                if (x + count > width) {
                    THROW(kDTErrBadImage);
                    carry = x + count - width;
                    count -= carry;
                }
                if ((packet & kTGARunPacket) != 0) {
                    THROW_ERR(DT_BufferRead(stream, &word, 2));
                    color.alpha = hasAlpha && (word & kTGAAlpha16) ? 0 : 0xff;
                    r = (word & 0x7c00) >> 7;
                    color.red = Widen5(r);
                    g = (word & 0x3e0) >> 2;
                    color.green = Widen5(g);
                    b = (word & 0x1f) << 3;
                    color.blue = Widen5(b);
                    while (count--)
                        pixels[x++] = color;
                } else {
                    THROW_ERR(DT_BufferRead(stream, row, count * 2));
                    for (k = 0; count--; k++) {
                        word = (long long)LE16(((unsigned short *)row)[k]);
                        b = hasAlpha && (word & kTGAAlpha16);
                        pixels[x].alpha = b ? 0 : 0xff;
                        r = (word & 0x7c00) >> 7;
                        pixels[x].red = Widen5(r);
                        g = (word & 0x3e0) >> 2;
                        pixels[x].green = Widen5(g);
                        b = (word & 0x1f) << 3;
                        pixels[x].blue = Widen5(b);
                        x++;
                    }
                }
                count = 0;
            }
            if (rightToLeft)
                _TGA_ReverseColors((ULong *)pixels, width);
            DT_ImageSetRawColors(*imageOut, *maskOut, topToBottom ? y : height - y - 1, pixels);
        }
        break;
    case 24:
        hasAlpha = 0;
        /* fall through */
    case 32:
        carry = 0;
        for (y = 0; y < height; y++) {
            if (carry != 0) {
                count = carry;
                carry = 0;
            } else {
                count = (h.imageType & kTGARLE) != 0 ? 0 : width;
            }
            packet = 0;
            for (x = 0; x < width; ) {
                if (count == 0) {
                    THROW_ERR(DT_BufferRead(stream, &packet, 1));
                    count = (packet & kTGARunCount) + 1;
                }
                if (x + count > width) {
                    THROW(kDTErrBadImage);
                    carry = x + count - width;
                    count -= carry;
                }
                if ((packet & kTGARunPacket) != 0) {
                    THROW_ERR(DT_BufferRead(stream, row, h.pixelDepth / 8));
                    color.alpha = hasAlpha ? ((unsigned char *)row)[3] : 0xff;
                    color.red = row[2];
                    color.green = row[1];
                    color.blue = row[0];
                    while (count--)
                        pixels[x++] = color;
                } else {
                    THROW_ERR(DT_BufferRead(stream, row, count * h.pixelDepth >> 3));
                    for (k = 0; count--; k += h.pixelDepth / 8) {
                        pixels[x].alpha = hasAlpha ? ((unsigned char *)row)[k + 3] : 0xff;
                        pixels[x].red = ((unsigned char *)row)[k + 2];
                        pixels[x].green = ((unsigned char *)row)[k + 1];
                        pixels[x].blue = ((unsigned char *)row)[k];
                        x++;
                    }
                }
                count = 0;
            }
            if (rightToLeft)
                _TGA_ReverseColors((ULong *)pixels, width);
            DT_ImageSetRawColors(*imageOut, *maskOut, topToBottom ? y : height - y - 1, pixels);
        }
        break;
    }

done:
    if (cmap != NULL)
        MemoryDeallocate(cmap);
    if (pixels != NULL)
        MemoryDeallocate(pixels);
    if (row != NULL)
        MemoryDeallocate(row);
    if (locked)
        DT_ImageUnlock(*imageOut, *maskOut);
    if (err != 0 && *imageOut != NULL) {
        DT_ImageDispose(*imageOut);
        *imageOut = NULL;
    }
    if (err != 0 && *maskOut != NULL) {
        DT_ImageDispose(*maskOut);
        *maskOut = NULL;
    }
    return err;
}
