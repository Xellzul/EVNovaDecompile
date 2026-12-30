// COMPILE: -opt level=2,space -enum min -align 8 -Cpp_exceptions off
// COMPILER: mwccsym2 2.4.7 build 335 + MSL 2001
// COMPILE-WHY: AmbrosiaTools' line for drawing and sound: memset is a call
/* the palettes, the image records and the blitter */

#include <stddef.h>
#include "burgertypes.h"
#include "burgerplat.h"
#include "burger.h"
#if !TARGET_OS_MAC
#include "win32.h"
#endif
#include "ambrosia.h"
#include "drawtool.h"
#include "atfilestr.h"


void *gGDIDIBSectionFunc; /* 0x00870dd0 */

#define kRampCount      4
#define kOpaque         0xff

ITPalette gDT_AlphaPalette;                          /* 0x008701c4 a ramp of greys */
ITPalette gDT_DefaultPalette;                        /* 0x0087097c */
void *gMsimgTransparentBlit;                         /* 0x008706fc */

unsigned char gDT_Open = 0;                          /* 0x00870e0a */
/* 0x00576d00: the factor that widens a channel of n bits to 16 */
uint32_t gDT_Mults[9] = {
    0x00000000, 0x0000ffff, 0x00005555, 0x00002492, 0x00001111,
    0x00000842, 0x00000410, 0x00000204, 0x00000101
};
ULong gDT_Printers = 0;                              /* 0x008705c8 open printer devices */
ITColor gDT_ColorWhite = { 0xff, 0xff, 0xff, 0xff }; /* 0x00576d24 */
ITColor gDT_ColorLtGray = { 0xff, 0xc0, 0xc0, 0xc0 }; /* 0x00576d28 */
ITColor gDT_ColorMdGray = { 0xff, 0x80, 0x80, 0x80 }; /* 0x00576d2c */
ITColor gDT_ColorDkGray = { 0xff, 0x40, 0x40, 0x40 }; /* 0x00576d30 */
ITColor gDT_ColorBlack = { 0xff, 0x00, 0x00, 0x00 }; /* 0x00576d34 */
#if TARGET_OS_MAC
unsigned char gDT_PatternWhite[8] = { 0 };
unsigned char gDT_PatternLtGray[8] = { 0x88, 0x22, 0x88, 0x22, 0x88, 0x22, 0x88, 0x22 };
unsigned char gDT_PatternMdGray[8] = { 0xaa, 0x55, 0xaa, 0x55, 0xaa, 0x55, 0xaa, 0x55 };
unsigned char gDT_PatternDkGray[8] = { 0x77, 0xdd, 0x77, 0xdd, 0x77, 0xdd, 0x77, 0xdd };
unsigned char gDT_PatternBlack[8] = { 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff };
unsigned char gInTempMem = 0; /* the next GWorld goes into temporary memory */
#else
unsigned char gDT_PatternWhite[16] = {              /* 0x00576d38 */
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff
};
unsigned char gDT_PatternLtGray[16] = {             /* 0x00576d48 */
    0x77, 0x77, 0xdd, 0xdd, 0x77, 0x77, 0xdd, 0xdd,
    0x77, 0x77, 0xdd, 0xdd, 0x77, 0x77, 0xdd, 0xdd
};
unsigned char gDT_PatternMdGray[16] = {             /* 0x00576d58 */
    0xaa, 0xaa, 0x55, 0x55, 0xaa, 0xaa, 0x55, 0x55,
    0xaa, 0xaa, 0x55, 0x55, 0xaa, 0xaa, 0x55, 0x55
};
unsigned char gDT_PatternDkGray[16] = {             /* 0x00576d68 */
    0x88, 0x88, 0x22, 0x22, 0x88, 0x88, 0x22, 0x22,
    0x88, 0x88, 0x22, 0x22, 0x88, 0x88, 0x22, 0x22
};
unsigned char gDT_PatternBlack[16] = { 0 };         /* 0x00576d78 */
#endif

// FUNCTION: EVNOVA 0x004db31b
#line 88
AT_FUNC int32_t DT_Open(void)
{
    int32_t err = 0;
    unsigned char cube[] = { 0xff, 0xcc, 0x99, 0x66, 0x33, 0x00 };
    unsigned char levels[] = {
        0xee, 0xee, 0xbb, 0xaa, 0x88, 0x77, 0x55, 0x44, 0x22, 0x11
    };
    int32_t i;
    int32_t r;
    int32_t g;
    int32_t b;
    int32_t ramp;
    int32_t step;

    if (!gDT_Open) {
        THROW_ERR_TEXT(PlatformOpen(), "Error opening Platform library");

        gDT_DefaultPalette.count = kPaletteEntries;

        i = 0;
        for (r = 0; r < sizeof(cube); r++) {
            for (g = 0; g < sizeof(cube); g++) {
                for (b = 0; b < sizeof(cube); b++) {
                    gDT_DefaultPalette.entry[i].alpha = kOpaque;
                    gDT_DefaultPalette.entry[i].red = cube[r];
                    gDT_DefaultPalette.entry[i].green = cube[g];
                    gDT_DefaultPalette.entry[i].blue = cube[b];
                    i++;
                }
            }
        }
        i--;

        for (ramp = 0; ramp < kRampCount; ramp++) {
            for (step = 0; step < sizeof(levels); step++) {
                gDT_DefaultPalette.entry[i].alpha = kOpaque;
                gDT_DefaultPalette.entry[i].red =
                    (ramp == 0 || ramp == 3) ? levels[step] : 0;
                gDT_DefaultPalette.entry[i].green =
                    (ramp == 1 || ramp == 3) ? levels[step] : 0;
                gDT_DefaultPalette.entry[i].blue =
                    (ramp == 2 || ramp == 3) ? levels[step] : 0;
                i++;
            }
        }

        gDT_DefaultPalette.entry[i].alpha = kOpaque;
        gDT_DefaultPalette.entry[i].red = 0;
        gDT_DefaultPalette.entry[i].green = 0;
        gDT_DefaultPalette.entry[i].blue = 0;

        gDT_AlphaPalette.count = kPaletteEntries;
        for (i = 0; i < kPaletteEntries; i++) {
            gDT_AlphaPalette.entry[i].alpha = kOpaque;
#if TARGET_OS_MAC /* the ramp runs the other way: 0 is white */
            gDT_AlphaPalette.entry[i].red = gDT_AlphaPalette.entry[i].green =
                gDT_AlphaPalette.entry[i].blue = ~i;
#else
            gDT_AlphaPalette.entry[i].red = gDT_AlphaPalette.entry[i].green =
                gDT_AlphaPalette.entry[i].blue = i;
#endif
        }

#if !TARGET_OS_MAC
        gMsimgTransparentBlit = GetProcAddress(GetModuleHandleA("MSIMG32.DLL"),
                                      "TransparentBlt");
        gGDIDIBSectionFunc = GetProcAddress(GetModuleHandleA("GDI32.DLL"),
                                            "CreateDIBSection");
#endif
        gDT_Open = 1;
    }
done:
    return err;
}

// FUNCTION: EVNOVA 0x004db4df
#line 165
void DT_Close(void)
{
    int32_t err;

    err = 0;
    ASSERT_STATE(gDT_Open);

    ASSERT_STATE_TEXT(gDT_Printers == 0, "DT_Close() with active printing contexts");
#if !TARGET_OS_MAC
    gGDIDIBSectionFunc = 0;
#endif
    gDT_Open = 0;
}

// FUNCTION: EVNOVA 0x004db4f3
AT_FUNC unsigned char DT_IsOpen(void)
{
    return gDT_Open;
}

#define kSniffHead          16
#define kSniffPict          612
#define kSniffPpat          78
#define kSniffTga           18

#define kIndexedBytes       1

#if NOVA_VER <= 10006
AT_FUNC void *DT_PeekAtSysImage(ITImage *image);
#endif

/* port and device, port and pixels, pixels alone or port alone, as the pointers are given; NULL when out of
   memory */
// FUNCTION: EVNOVA 0x004db4f9
#line 192
ITImage *_DT_SurfaceCreate(ITPort **portOut, ITDevice **deviceOut, ITPixels **pixelsOut)
{
    int32_t err;
    ITImage *image;
    char *mem;
    ULong size;

    err = 0;
    image = 0;
    mem = 0;
    size = 0;
    ASSERT(portOut != 0 || pixelsOut != 0);

    ASSERT(deviceOut == 0 || portOut != 0);

    ASSERT(deviceOut == 0 || pixelsOut == 0);
    if (portOut != 0 && deviceOut != 0) {
        *portOut = 0;
        *deviceOut = 0;
        size = sizeof(ITImage) + sizeof(ITPort) + sizeof(ITDevice);
#line 217
        THROW_IF((mem = MemoryAllocate(size)) == 0, kATErrNoMemory);
        MemoryClear(mem, size);
        image = (ITImage *)mem;
        *portOut = (ITPort *)(mem + sizeof(ITImage));
        *deviceOut = (ITDevice *)(mem + (sizeof(ITImage) + sizeof(ITPort)));
        image->portSelf = image;
        image->port = *portOut;
        image->deviceSelf = image;
        image->device = *deviceOut;
        image->pixelsSelf = 0;
        image->pixels = 0;
        (*portOut)->link.owner = image;
        (*portOut)->link.owner2 = image;
        (*portOut)->link.self = image->portSelf;
        (*deviceOut)->link.owner = image;
        (*deviceOut)->link.owner2 = image;
        (*deviceOut)->link.self = image->deviceSelf;
    } else if (portOut != 0 && pixelsOut != 0) {
        *portOut = 0;
        *pixelsOut = 0;
        size = sizeof(ITImage) + sizeof(ITPort) + sizeof(ITPixels);
#line 246
        THROW_IF((mem = MemoryAllocate(size)) == 0, kATErrNoMemory);
        MemoryClear(mem, size);
        image = (ITImage *)mem;
        *portOut = (ITPort *)(mem + sizeof(ITImage));
        *pixelsOut = (ITPixels *)(mem + (sizeof(ITImage) + sizeof(ITPort)));
        image->portSelf = image;
        image->port = *portOut;
        image->deviceSelf = 0;
        image->device = 0;
        image->pixelsSelf = image;
        image->pixels = *pixelsOut;
        (*portOut)->link.owner = image;
        (*portOut)->link.owner2 = image;
        (*portOut)->link.self = image->portSelf;
        (*pixelsOut)->link.owner = image;
        (*pixelsOut)->link.owner2 = image;
        (*pixelsOut)->link.self = image->pixelsSelf;
    } else if (portOut == 0) {
        *pixelsOut = 0;
        size = sizeof(ITImage) + sizeof(ITPixels);
#line 273
        THROW_IF((mem = MemoryAllocate(size)) == 0, kATErrNoMemory);
        MemoryClear(mem, size);
        image = (ITImage *)mem;
        *pixelsOut = (ITPixels *)(mem + sizeof(ITImage));
        image->portSelf = 0;
        image->port = 0;
        image->deviceSelf = 0;
        image->device = 0;
        image->pixelsSelf = image;
        image->pixels = *pixelsOut;
        (*pixelsOut)->link.owner = image;
        (*pixelsOut)->link.owner2 = image;
        (*pixelsOut)->link.self = image->pixelsSelf;
    } else if (pixelsOut == 0) {
        *portOut = 0;
        size = sizeof(ITImage) + sizeof(ITPort);
#line 295
        THROW_IF((mem = MemoryAllocate(size)) == 0, kATErrNoMemory);
        MemoryClear(mem, size);
        image = (ITImage *)mem;
        *portOut = (ITPort *)(mem + sizeof(ITImage));
        image->portSelf = image;
        image->port = *portOut;
        image->deviceSelf = 0;
        image->device = 0;
        image->pixelsSelf = 0;
        image->pixels = 0;
        (*portOut)->link.owner = image;
        (*portOut)->link.owner2 = image;
        (*portOut)->link.self = image->portSelf;
    }
done:
    return image;
}

/* answers the printer device's status */
// FUNCTION: EVNOVA 0x004db721
#line 319
int32_t _DT_SurfaceDispose(ITImage *image, unsigned char fromPort, unsigned char fromDevice,
                  unsigned char fromPixels)
{
    int32_t err;

    err = 0;
    ASSERT(image != 0);
#line 329
    ASSERT_STATE(image->pixels == 0 || !fromPort || fromPixels);

    ASSERT_STATE(image->port == 0 || !fromPixels || fromPort);

    ASSERT_STATE(image->device == 0 || fromDevice);

    ASSERT_STATE(!fromDevice || !fromPixels);
    if (image->port != 0) {
        image->port->link.owner = 0;
        image->port->link.owner2 = 0;
        image->port->link.self = 0;
        if (image->port->dc != 0)
            _DT_ContextDispose(image->port);
        image->port = 0;
        image->portSelf = 0;
    }
    if (image->device != 0) {
        image->device->link.owner = 0;
        image->device->link.owner2 = 0;
        image->device->link.self = 0;
        _DT_PrinterDispose(image->device);
        err = image->device->status;
        image->device = 0;
        image->deviceSelf = 0;
    }
    if (image->pixels != 0) {
        image->pixels->link.owner = 0;
        image->pixels->link.owner2 = 0;
        image->pixels->link.self = 0;
        _DT_ImageDispose(image->pixels);
        image->pixels = 0;
        image->pixelsSelf = 0;
    }
    MemoryDeallocate(image);
    return err;
}

// FUNCTION: EVNOVA 0x004db7cb
#line 375
ITPort *_DT_SurfaceGetContext(void *imageRef)
{
    ITImage *image = imageRef;
    int32_t err;

    err = 0;
    ASSERT(imageRef != 0);
#line 385
    ASSERT_STATE(image->port != 0);

    ASSERT_STATE(image->port->link.owner == image);

    ASSERT_STATE(image->port->link.owner2 == imageRef);
    return image->port;
}

#line 397
ITDevice *_DT_SurfaceGetPrinter(void *imageRef)
{
    ITImage *image = imageRef;
    int32_t err;

    err = 0;
    ASSERT(imageRef != 0);

    ASSERT_STATE(image->device != 0);

    ASSERT_STATE(image->device->link.owner == image);

    ASSERT_STATE(image->device->link.owner2 == imageRef);

    ASSERT_STATE(image->port != 0);
    return image->device;
}

// FUNCTION: EVNOVA 0x004db7d9
#line 423
ITPixels *_DT_SurfaceGetImage(void *imageRef)
{
    ITImage *image = imageRef;
    int32_t err;

    err = 0;
    ASSERT(imageRef != 0);
#line 433
    ASSERT_STATE(image->pixels != 0);

    ASSERT_STATE(image->pixels->link.owner == image);

    ASSERT_STATE(image->pixels->link.owner2 == imageRef);
    return image->pixels;
}

/* NULL for no image */
// FUNCTION: EVNOVA 0x004db7e7
#line 449
ITPixels *_DT_SurfaceGetAlpha(void *imageRef)
{
    ITImage *image = imageRef;
    int32_t err;

    err = 0;
    if (image != 0) {
        ASSERT_STATE(image->pixels != 0);

        ASSERT_STATE(image->pixels->link.owner == image);

        ASSERT_STATE(image->pixels->link.owner2 == imageRef);


        ASSERT_STATE(image->pixels->bytesPerPixel == 1);

        ASSERT_STATE(image->pixels->depth == kIndexedDepth);


        TRACE_IF_TEXT(image->pixels->key != kPixelsKey, kATErrBadState, "Non-alpha bitmap passed as alpha");
    }
    return image != 0 ? image->pixels : 0;
}

// FUNCTION: EVNOVA 0x004db810
ITPort *_DT_ContextGetContext(ITImage *image)
{
    return _DT_SurfaceGetContext(image);
}

ITDevice *_DT_PrinterGetPrinter(ITImage *image)
{
    return _DT_SurfaceGetPrinter(image);
}

// FUNCTION: EVNOVA 0x004db81b
ITPixels *_DT_ImageGetImage(ITImage *image)
{
    return _DT_SurfaceGetImage(image);
}

// FUNCTION: EVNOVA 0x004db826
ITPixels *_DT_ImageGetAlpha(ITImage *image)
{
    return _DT_SurfaceGetAlpha(image);
}

/* a type code, 0 when none fits */
// FUNCTION: EVNOVA 0x004db831
#line 508
AT_FUNC ULong DT_ImageFileFormat(void **handle)
{
    unsigned char pict[kSniffPict];
    unsigned char ppat[kSniffPpat];
    unsigned char tga[kSniffTga];
    unsigned char head[kSniffHead];
    int32_t err;
    ULong type;

    err = 0;
    type = 0;
    ASSERT(handle != 0);


    ASSERT_STATE(gDT_Open);
    if (IndirectGetSize(handle) >= kSniffHead) {
        MemoryCopy(head, *handle, kSniffHead);
        if (BMP_CheckFileType(head, kSniffHead) != 0)
            return 'BMPf';
        if (GIF_CheckFileType(head, kSniffHead) != 0)
            return 'GIFf';
        if (JPEG_CheckFileType(head, kSniffHead) != 0)
            return 'JPEG';
        if (PNG_CheckFileType(head, kSniffHead) != 0)
            return 'PNGf';
    }
    if (IndirectGetSize(handle) >= kSniffPict) {
        MemoryCopy(pict, *handle, kSniffPict);
        if (PICT_CheckFileType(pict, kSniffPict) != 0)
            return 'PICT';
    }
#if NOVA_VER > 10008
#if TARGET_OS_MAC
    else if (IndirectGetSize(handle) >= kSniffHead) {
        MemoryCopy(head, *handle, kSniffHead);
        if (PICT_CheckFileType(head, kSniffHead) != 0)
            return 'PICT';
    }
#endif
    if (IndirectGetSize(handle) >= kSniffPpat) {
        MemoryCopy(ppat, *handle, kSniffPpat);
        if (PPAT_CheckFileType(ppat, kSniffPpat) != 0)
            return 'ppat';
    }
    if (IndirectGetSize(handle) >= kSniffTga) {
        MemoryCopy(tga, *handle, kSniffTga);
        /* BUG: sniffs the PICT buffer, not the one just filled */
        if (TGA_CheckFileType(pict, kSniffTga) != 0)
            return 'TPIC';
    }
#endif
    return type;
}

// FUNCTION: EVNOVA 0x004db9b0
#line 548
AT_FUNC int32_t DT_ImageFileLoad(void **handle, ITImage **imageOut, ITImage **maskOut, ITTransparent *trans,
                          ITBackground *bg)
{
    int32_t err;
    ITStream stream;

    err = 0;
    ASSERT(handle != 0);
    ASSERT(imageOut != 0);


    ASSERT_STATE(gDT_Open);
    *imageOut = NULL;
    if (maskOut != NULL)
        *maskOut = NULL;
    if (trans != NULL)
        DT_AlphaInfoDefaults(trans);
    if (bg != NULL)
        DT_FileInfoDefaults(bg);
    stream.data = handle;
    stream.size = IndirectGetSize(handle);
    stream.pos = 0;
    switch (DT_ImageFileFormat(handle)) {
    case 'BMP ':
    case 'BMPf':
#line 577
        THROW_ERR(BMP_Decode(&stream, imageOut, maskOut, trans, bg));
        break;
    case 'GIF ':
    case 'GIFf':

        THROW_ERR(GIF_Decode(&stream, imageOut, maskOut, trans, bg));
        break;
    case 'JFIF':
    case 'JPEG':

        THROW_ERR(JPEG_Decode(&stream, imageOut, maskOut, trans, bg));
        break;
    case 'PICT':

        THROW_ERR(PICT_Decode(&stream, imageOut, maskOut, trans, bg));
        break;
    case 'PNG ':
    case 'PNGf':

        THROW_ERR(PNG_Decode(&stream, imageOut, maskOut, trans, bg));
        break;
#if NOVA_VER > 10008
    case 'ppat':
        THROW_ERR(PPAT_Decode(&stream, imageOut, maskOut, trans, bg));
        break;
    case 'TGA ':
    case 'TPIC':
        THROW_ERR(TGA_Decode(&stream, imageOut, maskOut, trans, bg));
        break;
#endif
    case 0:
#line 599
        THROW(kDTErrNotImage);
    default:


        THROW(kDTErrNotImage);
    }
#if TARGET_OS_MAC
#if NOVA_VER <= 10006
    if (trans != NULL && trans->mode == kTransparentKey) {
        PixMapHandle pixMap = DT_PeekAtSysImage(*imageOut);

        _DT_MacCTabPrepareKeyColor((*pixMap)->pmTable, trans->key.alpha);
    }
#else
    if (trans != NULL && trans->mode == kTransparentKey) {
        ITPixels *pixels = _DT_ImageGetImage(*imageOut);

        _DT_MacCTabPrepareKeyColor((*pixels->dib)->pmTable, trans->key.alpha);
        pixels->ctSeed = (*(*pixels->dib)->pmTable)->ctSeed;
    }
#endif
#endif
done:
    return err;
}

// FUNCTION: EVNOVA 0x004dbb13
#line 752
AT_FUNC ITRect *DT_ImageGetRect(ITImage *image, ITRect *bounds)
{
    ITPixels *pixels;
    int32_t err;

    pixels = _DT_ImageGetImage(image);
    err = 0;
    ASSERT(pixels != 0);
    ASSERT(bounds != 0);
    *bounds = pixels->bounds;
    return bounds;
}

/* the part of an image that shows, by `trans' as in DT_ImageCopy: where the mask or the alpha channel
   reaches `threshold'; NULL on failure */
void *DT_ImageGetMask(ITImage *image, void *mask, const ITTransparent *trans, unsigned char threshold)
{
    ITPixels *pixels;
    ITPixels *maskPixels;
    int32_t err;
    unsigned char locked;
    void *region;
    void *span;
    ULong kind;
    ITPixelInfo info;
    ULong width, height, x, y;
    unsigned char *row;
    unsigned char inside;
    ITRect r;
    ITColor key;
    ULong pixel, alpha, red, green, blue;

    pixels = _DT_ImageGetImage(image);
    maskPixels = _DT_ImageGetAlpha(mask);
    err = 0;
    locked = 0;
    region = NULL;
    span = NULL;
    ASSERT(pixels != 0);
    ASSERT(threshold != 0);
    THROW_IF((region = DT_RegionCreate()) == NULL, kATErrNoMemory);
    THROW_IF((span = DT_RegionCreate()) == NULL, kATErrNoMemory);

    if (trans != NULL) {
        switch (kind = trans->mode) {
        case kTransparentNone:
            break;
        case kTransparentMask:
            ASSERT_STATE(maskPixels != 0);
            break;
        case kTransparentAlpha:
            break;
        case kTransparentBlend:
            if (trans->key.alpha == 0)
                goto done;
            if (trans->key.alpha == kOpaque) {
                kind = kTransparentNone;
            } else {
                if (trans->key.alpha < threshold)
                    goto done;
                threshold = kOpaque;
            }
            break;
        case kTransparentMaskBlend:
            ASSERT_STATE(maskPixels != 0);
            if (trans->key.alpha == 0)
                goto done;
            if (trans->key.alpha == kOpaque) {
                kind = kTransparentMask;
            } else {
                kind = kTransparentMask;
                /* BUG: the cast takes the quotient, which leaves a multiple of 255 */
                threshold = (unsigned char)((threshold / 255.0) / (trans->key.alpha / 255.0)) * 255.0;
            }
            break;
        case kTransparentKey:
            break;
        default:
            ASSERT_FAIL(kATErrBadState);
            break;
        }
    } else {
        kind = maskPixels != NULL ? kTransparentMask : kTransparentNone;
    }

    switch (kind) {
    case kTransparentNone:
        DT_SetRegionRect(region, &pixels->bounds);
        break;
    case kTransparentMask: /* BUG: `trans' may be NULL, `threshold' is not asked, r has no top or bottom */
        THROW_ERR(DT_ImageLock(image, mask, &info, NULL));
        locked = 1;
        width = info.bounds.right - info.bounds.left;
        height = info.bounds.bottom - info.bounds.top;
        row = info.otherBits;
        for (y = 0; y < height; y++, row += info.otherRowBytes) {
            for (x = 0, inside = 0; x < width; x++) {
                if (!inside && row[x] >= trans->key.alpha) {
                    inside = 1;
                    r.left = x + info.bounds.left;
                } else if (inside && row[x] < trans->key.alpha) {
                    inside = 0;
                    r.right = x + info.bounds.left;
                    DT_SetRegionRect(span, &r);
                    DT_RegionUnion(region, region, span);
                }
            }
            if (inside) {
                inside = 0;
                r.right = info.bounds.right;
                DT_SetRegionRect(span, &r);
                DT_RegionUnion(region, region, span);
            }
        }
        break;
    case kTransparentAlpha: /* BUG: r has no top or bottom */
        THROW_ERR(DT_ImageLock(image, mask, &info, NULL));
        locked = 1;
        threshold = threshold >> (8 - pixels->bits[0]) & pixels->mask[0];
        width = info.bounds.right - info.bounds.left;
        height = info.bounds.bottom - info.bounds.top;
        row = info.bits;
        for (y = 0; y < height; y++, row += info.rowBytes) {
            for (x = 0, inside = 0; x < width; x++) {
                pixel = info.bytesPerPixel == 2 ? ((unsigned short *)row)[x] : ((ULong *)row)[x];
                alpha = pixel >> pixels->shift[0] & pixels->mask[0];
                if (!inside && alpha >= threshold) {
                    inside = 1;
                    r.left = x + info.bounds.left;
                } else if (inside && alpha < threshold) {
                    inside = 0;
                    r.right = x + info.bounds.left;
                    DT_SetRegionRect(span, &r);
                    DT_RegionUnion(region, region, span);
                }
            }
            if (inside) {
                inside = 0;
                r.right = info.bounds.right;
                DT_SetRegionRect(span, &r);
                DT_RegionUnion(region, region, span);
            }
        }
        break;
    case kTransparentKey:
        THROW_ERR(DT_ImageLock(image, mask, &info, NULL));
        locked = 1;
        if (info.palette == NULL) {
            key = trans->key;
            key.red = key.red >> (8 - pixels->bits[1]) & pixels->mask[1];
            key.green = key.green >> (8 - pixels->bits[2]) & pixels->mask[2];
            key.blue = key.blue >> (8 - pixels->bits[3]) & pixels->mask[3];
        }
        width = info.bounds.right - info.bounds.left;
        height = info.bounds.bottom - info.bounds.top;
        row = info.bits;
        for (y = 0; y < height; y++, row += info.rowBytes) {
            r.top = y + info.bounds.top;
            r.bottom = r.top + 1;
            if (info.palette != NULL) {
                for (x = 0, inside = 0; x < width; x++) {
                    if (!inside && row[x] != trans->key.alpha) {
                        inside = 1;
                        r.left = x + info.bounds.left;
                    } else if (inside && row[x] == trans->key.alpha) {
                        inside = 0;
                        r.right = x + info.bounds.left;
                        DT_SetRegionRect(span, &r);
                        DT_RegionUnion(region, region, span);
                    }
                }
            } else {
                for (x = 0, inside = 0; x < width; x++) { /* BUG: takes the key's own pixels */
                    pixel = info.bytesPerPixel == 2 ? ((unsigned short *)row)[x] : ((ULong *)row)[x];
                    red = pixel >> pixels->shift[1] & pixels->mask[1];
                    green = pixel >> pixels->shift[2] & pixels->mask[2];
                    blue = pixel >> pixels->shift[3] & pixels->mask[3];
                    if (!inside && red == key.red && green == key.green && blue == key.blue) {
                        inside = 1;
                        r.left = x + info.bounds.left;
                    } else if (inside && (red != key.red || green != key.green || blue != key.blue)) {
                        inside = 0;
                        r.right = x + info.bounds.left;
                        DT_SetRegionRect(span, &r);
                        DT_RegionUnion(region, region, span);
                    }
                }
            }
            if (inside) {
                inside = 0;
                r.right = info.bounds.right;
                DT_SetRegionRect(span, &r);
                DT_RegionUnion(region, region, span);
            }
        }
        break;
    default:
        ASSERT_FAIL(kATErrBadState);
        break;
    }

done:
    if (locked)
        DT_ImageUnlock(image, mask);
    if (err != 0 && region != NULL) {
        DT_RegionDispose(region);
        region = NULL;
    }
    DT_RegionDispose(span);
    return region;
}

/* answers whether the image is locked */
// FUNCTION: EVNOVA 0x004dbb37
#line 1006
AT_FUNC unsigned char DT_ImageGetInfo(void *imageRef, void *other, ITPixelInfo *info)
{
    ITImage *image;
    ITPixels *pixels;
    ITPixels *otherPixels;
    int32_t err;
    unsigned char locked;
    ULong i;

    image = imageRef;
    pixels = _DT_ImageGetImage(imageRef);
    otherPixels = _DT_ImageGetAlpha(other);
    err = 0;
    locked = 0;
    ASSERT(pixels != 0);
    ASSERT(info != 0);


    ASSERT_STATE(gDT_Open);
    MemoryClear(info, sizeof(*info));
    locked = AsByte(pixels->locks);
    info->bytesPerPixel = pixels->bytesPerPixel;
    info->depth = pixels->depth;
    info->rowBytes = pixels->rowBytes;
    info->otherRowBytes = otherPixels ? otherPixels->rowBytes : 0;
    info->bounds = pixels->bounds;
    info->bits = pixels->baseAddr;
    info->otherBits = otherPixels ? otherPixels->baseAddr : 0;
    info->dib = pixels->dib;
    info->image = imageRef;
    if (image->port != 0) {
        info->dc = DT_PeekAtSysContext(image->portSelf);
        info->portImage = image->portSelf;
    }
    info->formatFlag = pixels->formatFlag;
    for (i = 0; i < 4; i++) {
        info->channelBits[i] = pixels->bits[i];
        info->shift[i] = pixels->shift[i];
        info->mask[i] = pixels->mask[i];
        info->scale[i] = pixels->scale[i];
    }
    if (pixels->bytesPerPixel == 1) {
        info->palette = &pixels->palette;
        info->inverse = pixels->inverse;
    }
#if NOVA_VER > 10008
    info->key = pixels->key;
#endif
    return locked;
}

/* pixels GDI wrote are read back from the bitmap first */
// FUNCTION: EVNOVA 0x004dbc5e
#line 1062
AT_FUNC int32_t DT_ImageLock(ITImage *image, void *other, ITPixelInfo *info, unsigned char *rebuilt)
{
    ITPixels *pixels;
    ITPixels *otherPixels;
    int32_t err;
    int32_t result;

    pixels = _DT_ImageGetImage(image);
    otherPixels = _DT_ImageGetAlpha(other);
    err = 0;
    result = 0;
    ASSERT(pixels != 0);


    ASSERT_STATE(gDT_Open);

    ASSERT_STATE(pixels->dib != 0);
    if (rebuilt != 0)
        *rebuilt = 0;
#line 1084
    THROW_ERR(_DT_ImageLock(image, other, rebuilt));
#if TARGET_OS_MAC
    if ((pixels->flags & kPixelsInBitmap) != 0)
        pixels->flags &= ~kPixelsInBitmap;
#else
    if ((pixels->flags & kPixelsInBitmap) != 0) {
        THROW_ERR(DT_SyncDib(pixels->dib, 0, 1));
        pixels->flags &= ~kPixelsInBitmap;
    }
#endif
    pixels->flags |= kPixelsBitsChanged;
    if (info != 0)
        DT_ImageGetInfo(image, other, info);
done:
    return err;
}

// FUNCTION: EVNOVA 0x004dbce3
#line 1106
AT_FUNC void DT_ImageUnlock(ITImage *image, void *other)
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
    pixels->flags |= kPixelsBitsChanged;
    _DT_ImageUnlock(image, other);
}

#if NOVA_VER <= 10006
/* the PixMapHandle for QuickDraw; its pixels count as changed */
#line 1177
AT_FUNC void *DT_PeekAtSysImage(ITImage *image)
{
    ITPort *port;
    ITPixels *pixels;
    int32_t err;

    pixels = _DT_ImageGetImage(image);
    err = 0;
    ASSERT(pixels != 0);


    ASSERT_STATE(gDT_Open);
    if (pixels->link.owner2->portSelf != 0) {
        port = _DT_SurfaceGetContext(pixels->link.owner2);
        if ((pixels->flags & kPixelsInBitmap) != 0)
            pixels->flags &= ~kPixelsInBitmap;
        pixels->flags |= kPixelsBitsChanged;
    }
    return pixels->dib;
}
#endif

/* changed or locked pixels go into the bitmap first */
// FUNCTION: EVNOVA 0x004dbd13
#line 1212
AT_FUNC DTSysContext DT_PeekAtSysContext(ITImage *image)
{
    ITPort *port;
    ITPixels *pixels;
    int32_t err;

    port = _DT_ContextGetContext(image);
    err = 0;
    ASSERT(port != 0);


    ASSERT_STATE(gDT_Open);
    if (port->link.owner2->pixelsSelf != 0) {
        pixels = _DT_SurfaceGetImage(port->link.owner2);
        if (pixels->locks != 0 || (pixels->flags & kPixelsBitsChanged) != 0) {
#if !TARGET_OS_MAC
            THROW_ERR(DT_SyncDib(pixels->dib, 1, 0));
#endif
            pixels->flags &= ~kPixelsBitsChanged;
        }
        pixels->flags |= kPixelsInBitmap;
    }
done:
    return port->dc;
}

/* what becomes of the destination's alpha channel */
#define kAlphaOpaque        0
#define kAlphaKeep          1
#define kAlphaSet           2

typedef void (*ITSpanRows)(ITPixels *dst, ITPixels *src, ITPixels *mask, unsigned char *dstRow,
                           unsigned char *srcRow, unsigned char *maskRow, ULong height,
                           ULong width, ULong *dstClut, unsigned char *inverse, ULong *srcClut,
                           ULong extra);
typedef void (*ITSpanScaled)(ITPixels *dst, ITPixels *src, ITPixels *mask, unsigned char *dstRow,
                             unsigned char *srcRow, unsigned char *maskRow, ULong height,
                             ULong width, ULong yErr, ULong xErr, ULong dstHeight,
                             ULong dstWidth, ULong srcHeight, ULong srcWidth, ULong *dstClut,
                             unsigned char *inverse, ULong *srcClut, ULong extra);
typedef void (*ITSpanTiled)(ITPixels *dst, ITPixels *src, ITPixels *mask, unsigned char *dstRow,
                            unsigned char *srcRow, unsigned char *maskRow, ULong height,
                            ULong width, ULong yPhase, ULong xPhase, ULong srcHeight,
                            ULong srcWidth, ULong *dstClut, unsigned char *inverse,
                            ULong *srcClut, ULong extra);

static ITPoint gDT_TileOrigin; /* 0x00865b08 */

#if TARGET_OS_MAC /* big-endian: the low byte is the last */
#define STORE_BYTES(p, v)                                                       \
    i = dst->bytesPerPixel;                                                     \
    while (i--) {                                                               \
        (p)[i] = (v);                                                           \
        v >>= 8;                                                                \
    }
#else
#define STORE_BYTES(p, v)                                                       \
    for (i = 0; i < dst->bytesPerPixel; i++, v >>= 8)                           \
        (p)[i] = (v);
#endif

/* one pixel of any format */

#define BYTE_AT(p, n) ((unsigned char *)(p))[n]

#if TARGET_OS_MAC
#define CASE_3(rv, p)                                                           \
        case 3:                                                                 \
            rv = BYTE_AT(p, 0) << 16;                                           \
            rv |= BYTE_AT(p, 1) << 8;                                           \
            rv |= BYTE_AT(p, 2);                                                \
            break;
#else
#define CASE_3(rv, p)                                                           \
        case 3:                                                                 \
            rv = BYTE_AT(p, 0);                                                 \
            rv |= BYTE_AT(p, 1) << 8;                                           \
            rv |= BYTE_AT(p, 2) << 16;                                          \
            break;
#endif

#define READ_PIXEL(pix, p, clut, out)                                           \
    {                                                                           \
        ITPixels *rp = (pix);                                                   \
        ULong *rc = (clut);                                                     \
        unsigned char *rq = (p);                                                \
        ULong rv;                                                               \
        switch (rp->bytesPerPixel) {                                            \
        case 1: rv = rc[*rq]; break;                                            \
        case 2: rv = *(unsigned short *)rq; break;                              \
        CASE_3(rv, rq)                                                          \
        case 4: rv = *(ULong *)rq; break;                                       \
        }                                                                       \
        out = rv;                                                               \
    }

/* channel n (0 alpha, 1 red, 2 green, 3 blue), widened to 8 bits, into x */
#define CHANNEL_INTO(x, pix, v, n)                                              \
    x = (v) >> (pix)->shift[n] & (pix)->mask[n];                                \
    x = (unsigned short)x * (pix)->scale[n] >> 8;

/* an 8-bit channel narrowed into its place in the pixel */
#define FIELD(pix, c, n)    (((c) >> (8 - (pix)->bits[n])) << (pix)->shift[n])

#define SOURCE_RGB()                                                            \
    CHANNEL_INTO(r, src, v, 1)                                                  \
    CHANNEL_INTO(g, src, v, 2)                                                  \
    CHANNEL_INTO(b, src, v, 3)

#define DEST_RGB()                                                              \
    CHANNEL_INTO(dr, dst, dv, 1)                                                \
    CHANNEL_INTO(dg, dst, dv, 2)                                                \
    CHANNEL_INTO(db, dst, dv, 3)

/* through dv: the inverse table's index, or the packed pixel */
#define WRITE_PIXEL(p, r, g, b, alpha)                                          \
    if (dstClut != NULL) {                                                      \
        dv = ((r) & 0xf0) << 4 | ((g) & 0xf0) | ((b) & 0xf0) >> 4;              \
        *(p) = inverse[dv];                                                     \
    } else {                                                                    \
        dv = (alpha) | FIELD(dst, r, 1) | FIELD(dst, g, 2) | FIELD(dst, b, 3);  \
        STORE_BYTES(p, dv)                                                      \
    }

/* the destination channel moved toward the source by a / 256 */
#define BLEND_CHANNEL(dc, sc) \
    dc += (short)a * (short)(sc - dc) / 256;

#define BLEND_RGB()                                                             \
    BLEND_CHANNEL(dr, r)                                                        \
    BLEND_CHANNEL(dg, g)                                                        \
    BLEND_CHANNEL(db, b)

/* a coverage of 0..255 taken to 0..256 */
#define FULL_SCALE(a) ((a) + ((a) >> 7 & 1))

/* OPAQUE writes full alpha bits, KEEP the destination's own alpha, SET the coverage */
#if NOVA_VER <= 10006
#define ALPHA_FULL          dst->mask[0] << dst->shift[0]
#define COPY_VALUE          a = 0xff; dv = v;
#define COPY_OUT            dv
#else
#define ALPHA_FULL          alphaBits
#define COPY_VALUE          dv = v; a = 0xff; v |= alphaBits;
#define COPY_OUT            v
#endif

/* a PIXEL macro opens the inner loop, so it may declare its locals */
#define PIXEL_COPY_OPAQUE                                                       \
    ULong v, dv, a, r, g, b, da, dr, dg, db;                                    \
    READ_PIXEL(src, s, srcClut, v);                                             \
    a = 0xff;                                                                   \
    SOURCE_RGB();                                                               \
    da = a; dr = r; dg = g; db = b;                                             \
    WRITE_PIXEL(d, dr, dg, db, ALPHA_FULL);

#define PIXEL_SET(coverage)                                                     \
    ULong v, dv, a, r, g, b, da, dr, dg, db;                                    \
    READ_PIXEL(src, s, srcClut, v);                                             \
    coverage                                                                    \
    SOURCE_RGB();                                                               \
    da = a; dr = r; dg = g; db = b;                                             \
    WRITE_PIXEL(d, dr, dg, db, FIELD(dst, da, 0));

#if NOVA_VER <= 10008 /* a pixel of no coverage is blended like any other */
#define IF_COVERED
#else
#define IF_COVERED if (a != 0)
#endif

#define PIXEL_COVER(coverage, dalpha, alpha, blend)                             \
    ULong v, dv, a, r, g, b, da, dr, dg, db;                                    \
    READ_PIXEL(src, s, srcClut, v);                                             \
    coverage                                                                    \
    IF_COVERED {                                                                \
        SOURCE_RGB();                                                           \
        READ_PIXEL(dst, d, dstClut, dv);                                        \
        dalpha                                                                  \
        a = FULL_SCALE(a);                                                      \
        DEST_RGB();                                                             \
        blend();                                                                \
        WRITE_PIXEL(d, dr, dg, db, alpha);                                      \
    }

#define COV_UNIFORM         a = extra;

#define PIXEL_BLEND(dalpha, alpha, blend)                                       \
    ULong v, dv, a, r, g, b, da, dr, dg, db;                                    \
    READ_PIXEL(src, s, srcClut, v);                                             \
    COV_UNIFORM                                                                 \
    SOURCE_RGB();                                                               \
    READ_PIXEL(dst, d, dstClut, dv);                                            \
    dalpha                                                                      \
    DEST_RGB();                                                                 \
    blend();                                                                    \
    WRITE_PIXEL(d, dr, dg, db, alpha);

#if NOVA_VER <= 10006 /* BUG: == binds first, so the key is met only by white */
#define KEY_MET             v & 0x00ffffff == extra
#else
#define KEY_MET             (v & keyMask) == extra
#endif

#define PIXEL_KEY(alpha)                                                        \
    ULong v, dv, a, r, g, b, da, dr, dg, db;                                    \
    READ_PIXEL(src, s, srcClut, v);                                             \
    a = 0xff;                                                                   \
    if (srcClut != NULL) {                                                      \
        if (*s == extra)                                                        \
            goto skip;                                                          \
    } else if (KEY_MET)                                                         \
        goto skip;                                                              \
    SOURCE_RGB();                                                               \
    da = a; dr = r; dg = g; db = b;                                             \
    WRITE_PIXEL(d, dr, dg, db, alpha);                                          \
skip:

#define DEST_ALPHA          FIELD(dst, da, 0)
#define DA_OPAQUE           da = 0xff;
#define DA_KEEP             CHANNEL_INTO(da, dst, dv, 0)
#define COV_OPAQUE          a = 0xff;
#define COV_MASK            a = *m;
#define COV_ALPHA           CHANNEL_INTO(a, src, v, 0)
#define COV_MASKBLEND       a = FULL_SCALE((unsigned short)*m) * FULL_SCALE((unsigned short)extra) / 256;

#define PIXEL_COPY_SET          PIXEL_SET(COV_OPAQUE)
#define PIXEL_MASK_OPAQUE       PIXEL_COVER(COV_MASK, DA_OPAQUE, ALPHA_FULL, BLEND_RGB)
#define PIXEL_MASK_KEEP         PIXEL_COVER(COV_MASK, DA_KEEP, DEST_ALPHA, BLEND_RGB)
#define PIXEL_ALPHA_OPAQUE      PIXEL_COVER(COV_ALPHA, DA_OPAQUE, ALPHA_FULL, BLEND_RGB)
#define PIXEL_ALPHA_KEEP        PIXEL_COVER(COV_ALPHA, DA_KEEP, DEST_ALPHA, BLEND_RGB)
#define PIXEL_BLEND_OPAQUE      PIXEL_BLEND(DA_OPAQUE, ALPHA_FULL, BLEND_RGB)
#define PIXEL_BLEND_KEEP        PIXEL_BLEND(DA_KEEP, DEST_ALPHA, BLEND_RGB)
#define PIXEL_MASKBLEND_OPAQUE  PIXEL_COVER(COV_MASKBLEND, DA_OPAQUE, ALPHA_FULL, BLEND_RGB)
#define PIXEL_MASKBLEND_KEEP    PIXEL_COVER(COV_MASKBLEND, DA_KEEP, DEST_ALPHA, BLEND_RGB)
#define PIXEL_KEY_OPAQUE        PIXEL_KEY(ALPHA_FULL)
#define PIXEL_KEY_KEEP          PIXEL_KEY(DEST_ALPHA)

#if NOVA_VER <= 10008 /* Set blends as Keep does, and tests the key */
#define DA_COVER                da = a;
#define PIXEL_MASK_SET          PIXEL_COVER(COV_MASK, DA_COVER, DEST_ALPHA, BLEND_RGB)
#define PIXEL_ALPHA_SET         PIXEL_COVER(COV_ALPHA, DA_COVER, DEST_ALPHA, BLEND_RGB)
#define PIXEL_BLEND_SET         PIXEL_BLEND(DA_COVER, DEST_ALPHA, BLEND_RGB)
#define PIXEL_MASKBLEND_SET     PIXEL_COVER(COV_MASKBLEND, DA_COVER, DEST_ALPHA, BLEND_RGB)
#define PIXEL_KEY_SET           PIXEL_KEY(DEST_ALPHA)
#else
#define PIXEL_MASK_SET          PIXEL_SET(COV_MASK)
#define PIXEL_ALPHA_SET         PIXEL_SET(COV_ALPHA)
#define PIXEL_BLEND_SET         PIXEL_SET(COV_UNIFORM)
#define PIXEL_MASKBLEND_SET     PIXEL_SET(COV_MASKBLEND)
#define PIXEL_KEY_SET           PIXEL_SET(COV_OPAQUE)
#endif

/* source and destination of one format */

#define PIXEL_COPY_8                                                            \
    ULong v, dv, a;                                                             \
    v = *s; a = 0xff; dv = v; *d = dv;
#define PIXEL_COPY_16                                                           \
    ULong v, dv, a;                                                             \
    v = *(unsigned short *)s; COPY_VALUE *(unsigned short *)d = COPY_OUT;
#define PIXEL_COPY_24                                                           \
    ULong v, dv, a;                                                             \
    v = *(ULong *)s; COPY_VALUE STORE_BYTES(d, COPY_OUT)
#define PIXEL_COPY_32                                                           \
    ULong v, dv, a;                                                             \
    v = *(ULong *)s; COPY_VALUE *(ULong *)d = COPY_OUT;

#define PIXEL_KEY_8                                                             \
    ULong v, dv, a;                                                             \
    v = *s; a = 0xff;                                                           \
    if (*s != extra) { dv = v; *d = dv; }
#define KEY_SETUP_15        keyMask = 0x7fff;
#define KEY_SETUP_16        keyMask = 0xffff;
#if TARGET_OS_MAC /* big-endian: the colour is the low three bytes */
#define KEY_SETUP_24        keyMask = 0x00ffffff;
#define KEY_SETUP_32        keyMask = 0x00ffffff;
#else
#define KEY_SETUP_24        keyMask = 0xffffff00; /* BUG: 0x00ffffff is meant, here and below */
#define KEY_SETUP_32        keyMask = 0xffffff00;
#endif

#define PIXEL_KEY_16                                                            \
    ULong v, a, wv;                                                             \
    v = *(unsigned short *)s; a = 0xff;                                         \
    if ((v & keyMask) != extra) {                                               \
        wv = v;                                                                 \
        wv |= alphaBits;                                                        \
        *(unsigned short *)d = wv;                                              \
    }
#define PIXEL_KEY_24                                                            \
    ULong v, a, wv;                                                             \
    v = *(ULong *)s; a = 0xff;                                                  \
    if ((v & keyMask) != extra) {                                               \
        wv = v;                                                                 \
        wv |= alphaBits;                                                        \
        STORE_BYTES(d, wv)                                                      \
    }
#define PIXEL_KEY_32                                                            \
    ULong v, a, wv;                                                             \
    v = *(ULong *)s; a = 0xff;                                                  \
    if ((v & keyMask) != extra) {                                               \
        wv = v;                                                                 \
        wv |= alphaBits;                                                        \
        *(ULong *)d = wv;                                                       \
    }

/* a masked blend in one fixed layout; UNPACK gives the channels in its own order */
#define PIXEL_MASK_FIXED(READ_SRC, READ_DST, UNPACK, BLEND, STORE)              \
    ULong v, dv, a, r, g, b, da, dr, dg, db, wv;                                \
    v = READ_SRC;                                                               \
    a = *m;                                                                     \
    IF_COVERED {                                                                \
        UNPACK(v, r, g, b, COPY_TO_WV);                                         \
        dv = READ_DST;                                                          \
        da = 0xff;                                                              \
        a = FULL_SCALE(a);                                                      \
        UNPACK(dv, dr, dg, db, NO_COPY);                                        \
        BLEND();                                                                \
        STORE;                                                                  \
    }
#define COPY_TO_WV(x) wv = (x);
#define NO_COPY(x)

#define WIDEN5(x)           ((x) << 3 | (x) >> 2)
#define WIDEN6(x)           ((x) << 2 | (x) >> 4)

#if TARGET_OS_MAC /* big-endian: red is the high channel */
#define UNPACK_ARGB(p, c1, c2, c3, K) \
    K(p) c1 = (p) >> 24 & 0xff; K(c1) c2 = (p) >> 16 & 0xff; K(c2) c3 = (p) >> 8 & 0xff; K(c3)
#define UNPACK_555(p, c1, c2, c3, K) \
    K(p) c1 = (p) >> 10 & 0x1f; c2 = (p) >> 5 & 0x1f; c3 = (p) & 0x1f; \
    c1 = WIDEN5(c1); c2 = WIDEN5(c2); c3 = WIDEN5(c3);
#define UNPACK_565(p, c1, c2, c3, K) \
    K(p) c1 = (p) >> 11 & 0x1f; c2 = (p) >> 5 & 0x3f; c3 = (p) & 0x1f; \
    c1 = WIDEN5(c1); c2 = WIDEN6(c2); c3 = WIDEN5(c3);
#define UNPACK_8888(p, c1, c2, c3, K) \
    K(p) c1 = (p) >> 16 & 0xff; K(c1) c2 = (p) >> 8 & 0xff; K(c2) c3 = (p) & 0xff; K(c3)
#else /* red and blue change places here; a blend treats them alike */
#define UNPACK_ARGB(p, c1, c2, c3, K) \
    K(p) c1 = (p) >> 8 & 0xff; K(c1) c2 = (p) >> 16 & 0xff; K(c2) c3 = (p) >> 24 & 0xff; K(c3)
#define UNPACK_555(p, c1, c2, c3, K) \
    K(p) c1 = (p) & 0x1f; c2 = (p) >> 5 & 0x1f; c3 = (p) >> 10 & 0x1f; \
    c1 = WIDEN5(c1); c2 = WIDEN5(c2); c3 = WIDEN5(c3);
#define UNPACK_565(p, c1, c2, c3, K) \
    K(p) c1 = (p) & 0x1f; c2 = (p) >> 5 & 0x3f; c3 = (p) >> 11 & 0x1f; \
    c1 = WIDEN5(c1); c2 = WIDEN6(c2); c3 = WIDEN5(c3);
#define UNPACK_8888(p, c1, c2, c3, K) \
    K(p) c1 = (p) & 0xff; K(c1) c2 = (p) >> 8 & 0xff; K(c2) c3 = (p) >> 16 & 0xff; K(c3)
#endif

#define STORE_INDEX                                                             \
    dv = (dr & 0xf0) << 4 | (dg & 0xf0) | (db & 0xf0) >> 4;                     \
    *d = inverse[dv]
#if TARGET_OS_MAC /* big-endian: red is the high channel */
#define STORE_555                                                               \
    dv = r = 0x8000 | (dr & 0x1f) << 10 | (dg & 0x1f) << 5 | (db & 0x1f);       \
    *(unsigned short *)d = r
#define STORE_565                                                               \
    dv = r = (dr & 0x1f) << 11 | (dg & 0x3f) << 5 | (db & 0x1f);                \
    *(unsigned short *)d = r
#define STORE_24                                                                \
    dv = 0xff000000 | (dr & 0xff) << 16 | (dg & 0xff) << 8 | (db & 0xff);       \
    STORE_BYTES(d, dv)
#define STORE_32                                                                \
    dv = 0xff000000 | (dr & 0xff) << 16 | (dg & 0xff) << 8 | (db & 0xff);       \
    *(ULong *)d = dv
#else
#define STORE_555                                                               \
    dv = r = 0x8000 | (dr & 0x1f) | (dg & 0x1f) << 5 | (db & 0x1f) << 10;       \
    *(unsigned short *)d = r
#define STORE_565                                                               \
    dv = r = (dr & 0x1f) | (dg & 0x3f) << 5 | (db & 0x1f) << 11;                \
    *(unsigned short *)d = r
#define STORE_24                                                                \
    dv = 0xff000000 | (dr & 0xff) | (dg & 0xff) << 8 | (db & 0xff) << 16;       \
    STORE_BYTES(d, dv)
#define STORE_32                                                                \
    dv = 0xff000000 | (dr & 0xff) | (dg & 0xff) << 8 | (db & 0xff) << 16;       \
    *(ULong *)d = dv
#endif

#define PIXEL_MASK_8        PIXEL_MASK_FIXED(srcClut[*s], dstClut[*d], UNPACK_ARGB, BLEND_RGB, STORE_INDEX)
#define PIXEL_MASK_15       PIXEL_MASK_FIXED(*(unsigned short *)s, *(unsigned short *)d, UNPACK_555, \
                                             BLEND_RGB, STORE_555)
#define PIXEL_MASK_16 PIXEL_MASK_FIXED(*(unsigned short *)s, *(unsigned short *)d, UNPACK_565, \
                                       BLEND_RGB, STORE_565)
#define PIXEL_MASK_24       PIXEL_MASK_FIXED(*(ULong *)s, *(ULong *)d, UNPACK_ARGB, BLEND_RGB, STORE_24) /* BUG: UNPACK_8888 is meant on Windows */
#define PIXEL_MASK_32       PIXEL_MASK_FIXED(*(ULong *)s, *(ULong *)d, UNPACK_8888, BLEND_RGB, STORE_32)


#define NO_LOCALS
#define NO_SETUP
#if NOVA_VER <= 10006
#define ERR_LOCAL
#define ALPHA_BITS
#define KEY_MASK
#define KEY_SETUP
#else
#define ERR_LOCAL           int32_t err = 0;
#define ALPHA_BITS          ULong alphaBits = dst->mask[0] << dst->shift[0];
#define KEY_MASK            ULong keyMask;
#define KEY_SETUP                                                               \
    keyMask = src->mask[1] << src->shift[1] | src->mask[2] << src->shift[2] |   \
              src->mask[3] << src->shift[3];
#endif

#define ANY_DST             dst->bytesPerPixel
#define ANY_SRC             src->bytesPerPixel

#define ROWS_PARAMS                                                             \
    ITPixels *dst, ITPixels *src, ITPixels *mask, unsigned char *dstRow,        \
    unsigned char *srcRow, unsigned char *maskRow, ULong height, ULong width,   \
    ULong *dstClut, unsigned char *inverse, ULong *srcClut, ULong extra
#define ROWS_BODY(PIXEL, DSTEP, SSTEP, LOCALS, SETUP)                           \
{                                                                               \
    ERR_LOCAL                                                                   \
    unsigned char *s = srcRow, *m = maskRow, *d = dstRow;                       \
    ULong x, y, i;                                                              \
    LOCALS                                                                      \
    if (mask == NULL)                                                           \
        mask = src;                                                             \
    SETUP                                                                       \
    for (y = 0; y < height; y++) {                                              \
        for (x = 0; x < width; x++) {                                           \
            PIXEL                                                               \
            d += DSTEP;                                                         \
            s += SSTEP;                                                         \
            m++;                                                                \
        }                                                                       \
        dstRow += dst->rowBytes;                                                \
        d = dstRow;                                                             \
        srcRow += src->rowBytes;                                                \
        maskRow += mask->rowBytes;                                              \
        s = srcRow;                                                             \
        m = maskRow;                                                            \
    }                                                                           \
}

/* the error terms step the source by srcWidth / dstWidth */
#define SCALED_PARAMS                                                           \
    ITPixels *dst, ITPixels *src, ITPixels *mask, unsigned char *dstRow,        \
    unsigned char *srcRow, unsigned char *maskRow, ULong height, ULong width,   \
    ULong yErr, ULong xErr, ULong dstHeight, ULong dstWidth, ULong srcHeight,   \
    ULong srcWidth, ULong *dstClut, unsigned char *inverse, ULong *srcClut,     \
    ULong extra
#define SCALED_BODY(PIXEL, DSTEP, SSTEP, LOCALS, SETUP)                         \
{                                                                               \
    ERR_LOCAL                                                                   \
    unsigned char *s = srcRow, *m = maskRow, *d = dstRow;                       \
    ULong x, y, i;                                                              \
    LOCALS                                                                      \
    ULong ye, xe;                                                               \
    if (mask == NULL)                                                           \
        mask = src;                                                             \
    SETUP                                                                       \
    ye = yErr;                                                                  \
    for (y = 0; y < height; y++) {                                              \
        xe = xErr;                                                              \
        for (x = 0; x < width; x++) {                                           \
            PIXEL                                                               \
            d += DSTEP;                                                         \
            for (xe += srcWidth; xe >= dstWidth; xe -= width) { /* BUG: dstWidth is meant */ \
                s += SSTEP;                                                     \
                m++;                                                            \
            }                                                                   \
        }                                                                       \
        dstRow += dst->rowBytes;                                                \
        d = dstRow;                                                             \
        for (ye += srcHeight; ye >= dstHeight; ye -= height) { /* BUG: dstHeight is meant */ \
            srcRow += src->rowBytes;                                            \
            maskRow += mask->rowBytes;                                          \
        }                                                                       \
        s = srcRow;                                                             \
        m = maskRow;                                                            \
    }                                                                           \
}

/* the source's rows and columns wrap at srcHeight and srcWidth */
#define TILED_PARAMS                                                            \
    ITPixels *dst, ITPixels *src, ITPixels *mask, unsigned char *dstRow,        \
    unsigned char *srcRow, unsigned char *maskRow, ULong height, ULong width,   \
    ULong yPhase, ULong xPhase, ULong srcHeight, ULong srcWidth,                \
    ULong *dstClut, unsigned char *inverse, ULong *srcClut, ULong extra
#define TILED_BODY(PIXEL, DSTEP, SSTEP, LOCALS, SETUP)                          \
{                                                                               \
    ERR_LOCAL                                                                   \
    unsigned char *s = srcRow, *m = maskRow, *d = dstRow;                       \
    ULong x, y, i;                                                              \
    LOCALS                                                                      \
    ULong ty, tx;                                                               \
    if (mask == NULL)                                                           \
        mask = src;                                                             \
    SETUP                                                                       \
    ty = yPhase;                                                                \
    for (y = 0; y < height; y++) {                                              \
        tx = xPhase;                                                            \
        for (x = 0; x < width; x++) {                                           \
            PIXEL                                                               \
            d += DSTEP;                                                         \
            s += SSTEP;                                                         \
            m++;                                                                \
            if (++tx == srcWidth) {                                             \
                s -= srcWidth * src->bytesPerPixel;                             \
                m -= srcWidth;                                                  \
                tx = 0;                                                         \
            }                                                                   \
        }                                                                       \
        dstRow += dst->rowBytes;                                                \
        d = dstRow;                                                             \
        srcRow += src->rowBytes;                                                \
        maskRow += mask->rowBytes;                                              \
        s = srcRow;                                                             \
        m = maskRow;                                                            \
        if (++ty == srcHeight) {                                                \
            srcRow -= srcHeight * src->rowBytes;                                \
            s = srcRow;                                                         \
            maskRow -= srcHeight * mask->rowBytes;                              \
            m = maskRow;                                                        \
            ty = 0;                                                             \
        }                                                                       \
    }                                                                           \
}

// FUNCTION: EVNOVA 0x004dbd6a
static void _DT_ImageBlitNoneIgnore(ROWS_PARAMS)
ROWS_BODY(PIXEL_COPY_OPAQUE, ANY_DST, ANY_SRC, ALPHA_BITS, NO_SETUP)
// FUNCTION: EVNOVA 0x004dbfcc
static void _DT_ImageBlitNoneIgnore_8(ROWS_PARAMS)
ROWS_BODY(PIXEL_COPY_8, 1, 1, ALPHA_BITS, NO_SETUP)
// FUNCTION: EVNOVA 0x004dc069
static void _DT_ImageBlitNoneIgnore_15(ROWS_PARAMS)
ROWS_BODY(PIXEL_COPY_16, 2, 2, ALPHA_BITS, NO_SETUP)
// FUNCTION: EVNOVA 0x004dc110
static void _DT_ImageBlitNoneIgnore_16(ROWS_PARAMS)
ROWS_BODY(PIXEL_COPY_16, 2, 2, ALPHA_BITS, NO_SETUP)
// FUNCTION: EVNOVA 0x004dc1b7
static void _DT_ImageBlitNoneIgnore_24(ROWS_PARAMS)
ROWS_BODY(PIXEL_COPY_24, 3, 3, ALPHA_BITS, NO_SETUP)
// FUNCTION: EVNOVA 0x004dc26f
static void _DT_ImageBlitNoneIgnore_32(ROWS_PARAMS)
ROWS_BODY(PIXEL_COPY_32, 4, 4, ALPHA_BITS, NO_SETUP)
// FUNCTION: EVNOVA 0x004dc314
static void _DT_ImageBlitCopyIgnore(ROWS_PARAMS)
ROWS_BODY(PIXEL_COPY_SET, ANY_DST, ANY_SRC, NO_LOCALS, NO_SETUP)
// FUNCTION: EVNOVA 0x004dc55c
static void _DT_ImageScaleNoneIgnore(SCALED_PARAMS)
SCALED_BODY(PIXEL_COPY_OPAQUE, ANY_DST, ANY_SRC, ALPHA_BITS, NO_SETUP)
// FUNCTION: EVNOVA 0x004dc80e
static void _DT_ImageScaleNoneIgnore_8(SCALED_PARAMS)
SCALED_BODY(PIXEL_COPY_8, 1, 1, ALPHA_BITS, NO_SETUP)
// FUNCTION: EVNOVA 0x004dc8f6
static void _DT_ImageScaleNoneIgnore_15(SCALED_PARAMS)
SCALED_BODY(PIXEL_COPY_16, 2, 2, ALPHA_BITS, NO_SETUP)
// FUNCTION: EVNOVA 0x004dc9f8
static void _DT_ImageScaleNoneIgnore_16(SCALED_PARAMS)
SCALED_BODY(PIXEL_COPY_16, 2, 2, ALPHA_BITS, NO_SETUP)
// FUNCTION: EVNOVA 0x004dcafa
static void _DT_ImageScaleNoneIgnore_24(SCALED_PARAMS)
SCALED_BODY(PIXEL_COPY_24, 3, 3, ALPHA_BITS, NO_SETUP)
// FUNCTION: EVNOVA 0x004dcc0d
static void _DT_ImageScaleNoneIgnore_32(SCALED_PARAMS)
SCALED_BODY(PIXEL_COPY_32, 4, 4, ALPHA_BITS, NO_SETUP)
// FUNCTION: EVNOVA 0x004dcd0d
static void _DT_ImageScaleCopyIgnore(SCALED_PARAMS)
SCALED_BODY(PIXEL_COPY_SET, ANY_DST, ANY_SRC, NO_LOCALS, NO_SETUP)
// FUNCTION: EVNOVA 0x004dcfa9
static void _DT_ImageTileNoneIgnore(TILED_PARAMS)
TILED_BODY(PIXEL_COPY_OPAQUE, ANY_DST, ANY_SRC, ALPHA_BITS, NO_SETUP)
// FUNCTION: EVNOVA 0x004dd278
static void _DT_ImageTileNoneIgnore_8(TILED_PARAMS)
TILED_BODY(PIXEL_COPY_8, 1, 1, ALPHA_BITS, NO_SETUP)
// FUNCTION: EVNOVA 0x004dd37e
static void _DT_ImageTileNoneIgnore_15(TILED_PARAMS)
TILED_BODY(PIXEL_COPY_16, 2, 2, ALPHA_BITS, NO_SETUP)
// FUNCTION: EVNOVA 0x004dd489
static void _DT_ImageTileNoneIgnore_16(TILED_PARAMS)
TILED_BODY(PIXEL_COPY_16, 2, 2, ALPHA_BITS, NO_SETUP)
// FUNCTION: EVNOVA 0x004dd594
static void _DT_ImageTileNoneIgnore_24(TILED_PARAMS)
TILED_BODY(PIXEL_COPY_24, 3, 3, ALPHA_BITS, NO_SETUP)
// FUNCTION: EVNOVA 0x004dd6b4
static void _DT_ImageTileNoneIgnore_32(TILED_PARAMS)
TILED_BODY(PIXEL_COPY_32, 4, 4, ALPHA_BITS, NO_SETUP)
// FUNCTION: EVNOVA 0x004dd7bd
static void _DT_ImageTileCopyIgnore(TILED_PARAMS)
TILED_BODY(PIXEL_COPY_SET, ANY_DST, ANY_SRC, NO_LOCALS, NO_SETUP)
// FUNCTION: EVNOVA 0x004dda76
static void _DT_ImageBlitNoneBitmap(ROWS_PARAMS)
ROWS_BODY(PIXEL_MASK_OPAQUE, ANY_DST, ANY_SRC, ALPHA_BITS, NO_SETUP)
#if NOVA_VER > 10006
// FUNCTION: EVNOVA 0x004dde59
static void _DT_ImageBlitNoneBitmap_8(ROWS_PARAMS)
ROWS_BODY(PIXEL_MASK_8, 1, 1, ALPHA_BITS, NO_SETUP)
// FUNCTION: EVNOVA 0x004de038
static void _DT_ImageBlitNoneBitmap_15(ROWS_PARAMS)
ROWS_BODY(PIXEL_MASK_15, 2, 2, ALPHA_BITS, NO_SETUP)
// FUNCTION: EVNOVA 0x004de233
static void _DT_ImageBlitNoneBitmap_16(ROWS_PARAMS)
ROWS_BODY(PIXEL_MASK_16, 2, 2, ALPHA_BITS, NO_SETUP)
// FUNCTION: EVNOVA 0x004de429
static void _DT_ImageBlitNoneBitmap_24(ROWS_PARAMS)
ROWS_BODY(PIXEL_MASK_24, 3, 3, ALPHA_BITS, NO_SETUP)
// FUNCTION: EVNOVA 0x004de603
static void _DT_ImageBlitNoneBitmap_32(ROWS_PARAMS)
ROWS_BODY(PIXEL_MASK_32, 4, 4, ALPHA_BITS, NO_SETUP)
#endif
// FUNCTION: EVNOVA 0x004de7c7
static void _DT_ImageScaleNoneBitmap(SCALED_PARAMS)
SCALED_BODY(PIXEL_MASK_OPAQUE, ANY_DST, ANY_SRC, ALPHA_BITS, NO_SETUP)
// FUNCTION: EVNOVA 0x004dec1b
static void _DT_ImageTileNoneBitmap(TILED_PARAMS)
TILED_BODY(PIXEL_MASK_OPAQUE, ANY_DST, ANY_SRC, ALPHA_BITS, NO_SETUP)
// FUNCTION: EVNOVA 0x004df096
static void _DT_ImageBlitSaveBitmap(ROWS_PARAMS)
ROWS_BODY(PIXEL_MASK_KEEP, ANY_DST, ANY_SRC, NO_LOCALS, NO_SETUP)
// FUNCTION: EVNOVA 0x004df4bd
static void _DT_ImageScaleSaveBitmap(SCALED_PARAMS)
SCALED_BODY(PIXEL_MASK_KEEP, ANY_DST, ANY_SRC, NO_LOCALS, NO_SETUP)
// FUNCTION: EVNOVA 0x004df955
static void _DT_ImageTileSaveBitmap(TILED_PARAMS)
TILED_BODY(PIXEL_MASK_KEEP, ANY_DST, ANY_SRC, NO_LOCALS, NO_SETUP)
// FUNCTION: EVNOVA 0x004dfe0d
static void _DT_ImageBlitCopyBitmap(ROWS_PARAMS)
ROWS_BODY(PIXEL_MASK_SET, ANY_DST, ANY_SRC, NO_LOCALS, NO_SETUP)
// FUNCTION: EVNOVA 0x004e006b
static void _DT_ImageScaleCopyBitmap(SCALED_PARAMS)
SCALED_BODY(PIXEL_MASK_SET, ANY_DST, ANY_SRC, NO_LOCALS, NO_SETUP)
// FUNCTION: EVNOVA 0x004e0326
static void _DT_ImageTileCopyBitmap(TILED_PARAMS)
TILED_BODY(PIXEL_MASK_SET, ANY_DST, ANY_SRC, NO_LOCALS, NO_SETUP)
// FUNCTION: EVNOVA 0x004e05f5
static void _DT_ImageBlitNoneInline(ROWS_PARAMS)
ROWS_BODY(PIXEL_ALPHA_OPAQUE, ANY_DST, ANY_SRC, ALPHA_BITS, NO_SETUP)
// FUNCTION: EVNOVA 0x004e09f8
static void _DT_ImageScaleNoneInline(SCALED_PARAMS)
SCALED_BODY(PIXEL_ALPHA_OPAQUE, ANY_DST, ANY_SRC, ALPHA_BITS, NO_SETUP)
// FUNCTION: EVNOVA 0x004e0e6c
static void _DT_ImageTileNoneInline(TILED_PARAMS)
TILED_BODY(PIXEL_ALPHA_OPAQUE, ANY_DST, ANY_SRC, ALPHA_BITS, NO_SETUP)
// FUNCTION: EVNOVA 0x004e1307
static void _DT_ImageBlitSaveInline(ROWS_PARAMS)
ROWS_BODY(PIXEL_ALPHA_KEEP, ANY_DST, ANY_SRC, NO_LOCALS, NO_SETUP)
// FUNCTION: EVNOVA 0x004e174c
static void _DT_ImageScaleSaveInline(SCALED_PARAMS)
SCALED_BODY(PIXEL_ALPHA_KEEP, ANY_DST, ANY_SRC, NO_LOCALS, NO_SETUP)
// FUNCTION: EVNOVA 0x004e1c02
static void _DT_ImageTileSaveInline(TILED_PARAMS)
TILED_BODY(PIXEL_ALPHA_KEEP, ANY_DST, ANY_SRC, NO_LOCALS, NO_SETUP)
// FUNCTION: EVNOVA 0x004e20d8
static void _DT_ImageBlitCopyInline(ROWS_PARAMS)
ROWS_BODY(PIXEL_ALPHA_SET, ANY_DST, ANY_SRC, NO_LOCALS, NO_SETUP)
// FUNCTION: EVNOVA 0x004e2356
static void _DT_ImageScaleCopyInline(SCALED_PARAMS)
SCALED_BODY(PIXEL_ALPHA_SET, ANY_DST, ANY_SRC, NO_LOCALS, NO_SETUP)
// FUNCTION: EVNOVA 0x004e2631
static void _DT_ImageTileCopyInline(TILED_PARAMS)
TILED_BODY(PIXEL_ALPHA_SET, ANY_DST, ANY_SRC, NO_LOCALS, NO_SETUP)
// FUNCTION: EVNOVA 0x004e2920
static void _DT_ImageBlitNoneUniform(ROWS_PARAMS)
ROWS_BODY(PIXEL_BLEND_OPAQUE, ANY_DST, ANY_SRC, ALPHA_BITS, NO_SETUP)
// FUNCTION: EVNOVA 0x004e2cf8
static void _DT_ImageScaleNoneUniform(SCALED_PARAMS)
SCALED_BODY(PIXEL_BLEND_OPAQUE, ANY_DST, ANY_SRC, ALPHA_BITS, NO_SETUP)
// FUNCTION: EVNOVA 0x004e3141
static void _DT_ImageTileNoneUniform(TILED_PARAMS)
TILED_BODY(PIXEL_BLEND_OPAQUE, ANY_DST, ANY_SRC, ALPHA_BITS, NO_SETUP)
// FUNCTION: EVNOVA 0x004e35ad
static void _DT_ImageBlitSaveUniform(ROWS_PARAMS)
ROWS_BODY(PIXEL_BLEND_KEEP, ANY_DST, ANY_SRC, NO_LOCALS, NO_SETUP)
// FUNCTION: EVNOVA 0x004e39aa
static void _DT_ImageScaleSaveUniform(SCALED_PARAMS)
SCALED_BODY(PIXEL_BLEND_KEEP, ANY_DST, ANY_SRC, NO_LOCALS, NO_SETUP)
// FUNCTION: EVNOVA 0x004e3e1b
static void _DT_ImageTileSaveUniform(TILED_PARAMS)
TILED_BODY(PIXEL_BLEND_KEEP, ANY_DST, ANY_SRC, NO_LOCALS, NO_SETUP)
// FUNCTION: EVNOVA 0x004e42af
static void _DT_ImageBlitCopyUniform(ROWS_PARAMS)
ROWS_BODY(PIXEL_BLEND_SET, ANY_DST, ANY_SRC, NO_LOCALS, NO_SETUP)
// FUNCTION: EVNOVA 0x004e44f4
static void _DT_ImageScaleCopyUniform(SCALED_PARAMS)
SCALED_BODY(PIXEL_BLEND_SET, ANY_DST, ANY_SRC, NO_LOCALS, NO_SETUP)
// FUNCTION: EVNOVA 0x004e4796
static void _DT_ImageTileCopyUniform(TILED_PARAMS)
TILED_BODY(PIXEL_BLEND_SET, ANY_DST, ANY_SRC, NO_LOCALS, NO_SETUP)
// FUNCTION: EVNOVA 0x004e4a4c
static void _DT_ImageBlitNoneCombined(ROWS_PARAMS)
ROWS_BODY(PIXEL_MASKBLEND_OPAQUE, ANY_DST, ANY_SRC, ALPHA_BITS, NO_SETUP)
// FUNCTION: EVNOVA 0x004e4e5b
static void _DT_ImageScaleNoneCombined(SCALED_PARAMS)
SCALED_BODY(PIXEL_MASKBLEND_OPAQUE, ANY_DST, ANY_SRC, ALPHA_BITS, NO_SETUP)
// FUNCTION: EVNOVA 0x004e52db
static void _DT_ImageTileNoneCombined(TILED_PARAMS)
TILED_BODY(PIXEL_MASKBLEND_OPAQUE, ANY_DST, ANY_SRC, ALPHA_BITS, NO_SETUP)
// FUNCTION: EVNOVA 0x004e577e
static void _DT_ImageBlitSaveCombined(ROWS_PARAMS)
ROWS_BODY(PIXEL_MASKBLEND_KEEP, ANY_DST, ANY_SRC, NO_LOCALS, NO_SETUP)
// FUNCTION: EVNOVA 0x004e5bc3
static void _DT_ImageScaleSaveCombined(SCALED_PARAMS)
SCALED_BODY(PIXEL_MASKBLEND_KEEP, ANY_DST, ANY_SRC, NO_LOCALS, NO_SETUP)
// FUNCTION: EVNOVA 0x004e6079
static void _DT_ImageTileSaveCombined(TILED_PARAMS)
TILED_BODY(PIXEL_MASKBLEND_KEEP, ANY_DST, ANY_SRC, NO_LOCALS, NO_SETUP)
// FUNCTION: EVNOVA 0x004e654f
static void _DT_ImageBlitCopyCombined(ROWS_PARAMS)
ROWS_BODY(PIXEL_MASKBLEND_SET, ANY_DST, ANY_SRC, NO_LOCALS, NO_SETUP)
// FUNCTION: EVNOVA 0x004e67df
static void _DT_ImageScaleCopyCombined(SCALED_PARAMS)
SCALED_BODY(PIXEL_MASKBLEND_SET, ANY_DST, ANY_SRC, NO_LOCALS, NO_SETUP)
// FUNCTION: EVNOVA 0x004e6acb
static void _DT_ImageTileCopyCombined(TILED_PARAMS)
TILED_BODY(PIXEL_MASKBLEND_SET, ANY_DST, ANY_SRC, NO_LOCALS, NO_SETUP)
// FUNCTION: EVNOVA 0x004e6dcb
static void _DT_ImageBlitNoneColorKey(ROWS_PARAMS)
ROWS_BODY(PIXEL_KEY_OPAQUE, ANY_DST, ANY_SRC, KEY_MASK ALPHA_BITS, KEY_SETUP)
#if NOVA_VER > 10006
// FUNCTION: EVNOVA 0x004e708a
static void _DT_ImageBlitNoneColorKey_8(ROWS_PARAMS)
ROWS_BODY(PIXEL_KEY_8, 1, 1, ALPHA_BITS, NO_SETUP)
// FUNCTION: EVNOVA 0x004e7135
static void _DT_ImageBlitNoneColorKey_15(ROWS_PARAMS)
ROWS_BODY(PIXEL_KEY_16, 2, 2, KEY_MASK ALPHA_BITS, KEY_SETUP_15)
// FUNCTION: EVNOVA 0x004e71f4
static void _DT_ImageBlitNoneColorKey_16(ROWS_PARAMS)
ROWS_BODY(PIXEL_KEY_16, 2, 2, KEY_MASK ALPHA_BITS, KEY_SETUP_16)
// FUNCTION: EVNOVA 0x004e72b3
static void _DT_ImageBlitNoneColorKey_24(ROWS_PARAMS)
ROWS_BODY(PIXEL_KEY_24, 3, 3, KEY_MASK ALPHA_BITS, KEY_SETUP_24)
// FUNCTION: EVNOVA 0x004e7389
static void _DT_ImageBlitNoneColorKey_32(ROWS_PARAMS)
ROWS_BODY(PIXEL_KEY_32, 4, 4, KEY_MASK ALPHA_BITS, KEY_SETUP_32)
#endif
// FUNCTION: EVNOVA 0x004e7446
static void _DT_ImageScaleNoneColorKey(SCALED_PARAMS)
SCALED_BODY(PIXEL_KEY_OPAQUE, ANY_DST, ANY_SRC, KEY_MASK ALPHA_BITS, KEY_SETUP)
// FUNCTION: EVNOVA 0x004e7767
static void _DT_ImageTileNoneColorKey(TILED_PARAMS)
TILED_BODY(PIXEL_KEY_OPAQUE, ANY_DST, ANY_SRC, KEY_MASK ALPHA_BITS, KEY_SETUP)
// FUNCTION: EVNOVA 0x004e7a99
static void _DT_ImageBlitSaveColorKey(ROWS_PARAMS)
ROWS_BODY(PIXEL_KEY_KEEP, ANY_DST, ANY_SRC, KEY_MASK, KEY_SETUP)
// FUNCTION: EVNOVA 0x004e7d39
static void _DT_ImageScaleSaveColorKey(SCALED_PARAMS)
SCALED_BODY(PIXEL_KEY_KEEP, ANY_DST, ANY_SRC, KEY_MASK, KEY_SETUP)
// FUNCTION: EVNOVA 0x004e803f
static void _DT_ImageTileSaveColorKey(TILED_PARAMS)
TILED_BODY(PIXEL_KEY_KEEP, ANY_DST, ANY_SRC, KEY_MASK, KEY_SETUP)
// FUNCTION: EVNOVA 0x004e8356
static void _DT_ImageBlitCopyColorKey(ROWS_PARAMS)
ROWS_BODY(PIXEL_KEY_SET, ANY_DST, ANY_SRC, KEY_MASK, KEY_SETUP)
// FUNCTION: EVNOVA 0x004e85c2
static void _DT_ImageScaleCopyColorKey(SCALED_PARAMS)
SCALED_BODY(PIXEL_KEY_SET, ANY_DST, ANY_SRC, KEY_MASK, KEY_SETUP)
// FUNCTION: EVNOVA 0x004e8882
static void _DT_ImageTileCopyColorKey(TILED_PARAMS)
TILED_BODY(PIXEL_KEY_SET, ANY_DST, ANY_SRC, KEY_MASK, KEY_SETUP)

/* 0x00576de8: a depth's column in the tables below; 0 for none, 1 is the Set column */
static ULong gDT_BlitLookup[40] = {
    0, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 3,
#if TARGET_OS_MAC
    3, 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 0, 0, 0,
#else
    4, 0, 0, 0, 0, 0, 0, 0, 5, 0, 0, 0, 0, 0, 0, 0,
#endif
    6
};

#define SAME_FORMAT_COLUMNS(none, copy) \
    none, copy, none##_8, none##_15, none##_16, none##_24, none##_32

/* 0x00576e88 .. 0x00576ef8 */
static ITSpanRows gDT_BlitIgnore[7] = { SAME_FORMAT_COLUMNS(_DT_ImageBlitNoneIgnore, _DT_ImageBlitCopyIgnore) };
static ITSpanTiled gDT_TileIgnore[7] = { SAME_FORMAT_COLUMNS(_DT_ImageTileNoneIgnore, _DT_ImageTileCopyIgnore) };
static ITSpanScaled gDT_ScaleIgnore[7] = { SAME_FORMAT_COLUMNS(_DT_ImageScaleNoneIgnore,
                                                               _DT_ImageScaleCopyIgnore) };
#if NOVA_VER > 10006
static ITSpanRows gDT_BlitBitmap[7] = { SAME_FORMAT_COLUMNS(_DT_ImageBlitNoneBitmap, _DT_ImageBlitCopyBitmap) };
static ITSpanRows gDT_BlitColorKey[7] = { SAME_FORMAT_COLUMNS(_DT_ImageBlitNoneColorKey, _DT_ImageBlitCopyColorKey) };
#endif

/* the fast path of two equal formats, else 0 */
#define SPAN_COLUMN(src, dst) \
    gDT_BlitLookup[(src)->key == (dst)->key && (src)->depth == (dst)->depth ? (src)->depth : 0]

#define ROWS_ARGS(extra)                                                        \
    (dstPixels, srcPixels, maskPixels, dstRow, srcRow, maskRow, height, width,  \
     dstClut, inverse, srcClut, extra)
#define SCALED_ARGS(extra)                                                      \
    (dstPixels, srcPixels, maskPixels, dstRow, srcRow, maskRow, height, width,  \
     yErr, xErr, dstHeight, dstWidth, yDen, xDen, dstClut, inverse, srcClut, extra)
#define TILED_ARGS(extra)                                                       \
    (dstPixels, srcPixels, maskPixels, dstRow, srcRow, maskRow, height, width,  \
     yPhase, xPhase, srcHeight, srcWidth, dstClut, inverse, srcClut, extra)

/* a key colour in the source's own format */
#if NOVA_VER <= 10006
#define KEY_VALUE           (srcClut ? trans->key.alpha : *(ULong *)&trans->key)
#define KEY_ARG             KEY_VALUE
#else
#define KEY_VALUE                                                               \
    (srcClut != NULL ? trans->key.alpha                                         \
     : (trans->key.red >> (8 - srcPixels->bits[1])) << srcPixels->shift[1]      \
     | (trans->key.green >> (8 - srcPixels->bits[2])) << srcPixels->shift[2]    \
     | (trans->key.blue >> (8 - srcPixels->bits[3])) << srcPixels->shift[3])
#define KEY_ARG             key
#endif

/* an edge moved in proportion when the other rectangle is clipped */
#if NOVA_VER <= 10008 /* BUG: the edge is replaced by its shift */
#define ADVANCE(edge, by)   (edge) = (by)
#define RETREAT(edge, by)   (edge) = (by)
#else
#define ADVANCE(edge, by)   (edge) += (by)
#define RETREAT(edge, by)   (edge) -= (by)
#endif

/* `copy' carries the source's coverage into the destination's alpha; stretched when the two sizes differ */
// FUNCTION: EVNOVA 0x004e8b5f
#line 1758
AT_FUNC int32_t DT_ImageCopy(ITImage *dst, ITRect *dstRect, unsigned char copy, ITImage *src,
                          void *srcMask, const ITTransparent *trans, const ITRect *srcRect)
{
    ITPixels *dstPixels;
    ITPixels *srcPixels;
    ITPixels *maskPixels;
    int32_t err;
    ITRect dr;
    ITRect sr;
    ULong height, dstHeight, yErr, yDen;
    ULong width, dstWidth, xErr, xDen;
    unsigned char alpha;
    unsigned char *dstRow, *srcRow, *maskRow;
    ULong *dstClut, *srcClut;
    unsigned char *inverse;
    unsigned char scaled, dstLocked, srcLocked;
    ULong column;
    ULong kind, key;

    dstPixels = _DT_ImageGetImage(dst);
    srcPixels = _DT_ImageGetImage(src);
    maskPixels = _DT_ImageGetAlpha(srcMask);
    err = 0;
    yErr = 0;
    yDen = 0; /* BUG: and stays 0 when only the width is scaled: one row is read */
    xErr = 0;
    xDen = 0; /* BUG: and stays 0 when only the height is scaled: one column is read */
    alpha = kAlphaOpaque;
    dstClut = NULL;
    srcClut = NULL;
    inverse = NULL;
    scaled = 0;
    dstLocked = 0;
    srcLocked = 0;
#line 1821
    ASSERT(dstPixels != NULL);
    ASSERT(srcPixels != NULL);


    ASSERT_STATE(gDT_Open);

    ASSERT_STATE(maskPixels == NULL || DT_IsRectEqual(&srcPixels->bounds, &maskPixels->bounds));

    ASSERT_STATE(maskPixels == NULL || maskPixels->bytesPerPixel == kIndexedBytes);


    ASSERT_STATE(srcPixels->bytesPerPixel != kIndexedBytes || trans == NULL ||
                 trans->mode != kTransparentKey || trans->key.alpha < srcPixels->palette.count);

    if (trans != NULL) {
        switch (kind = trans->mode) {
        case kTransparentNone:
            break;
        case kTransparentMask:

            ASSERT_STATE(maskPixels != NULL);
            break;
        case kTransparentAlpha:
            break;
        case kTransparentBlend:
            if (trans->key.alpha == 0)
                goto done;
            if (trans->key.alpha == kOpaque)
                kind = kTransparentNone;
            break;
        case kTransparentMaskBlend:

            ASSERT_STATE(maskPixels != NULL);
            if (trans->key.alpha == 0)
                goto done;
            if (trans->key.alpha == kOpaque)
                kind = kTransparentMask;
            break;
        case kTransparentKey:
            break;
        default:
            ASSERT_FAIL(kATErrBadState);
            break;
        }
#if NOVA_VER <= 10008
    } else {
        kind = maskPixels != NULL ? kTransparentMask : kTransparentNone;
    }
#else
    } else if (maskPixels != NULL) {
        kind = kTransparentMask;
    } else if (srcPixels->bits[0] != 0) {
        kind = kTransparentAlpha;
    } else {
        kind = kTransparentNone;
    }
#endif

    if (copy && maskPixels != NULL)
        alpha = kAlphaSet;
#if NOVA_VER <= 10008
    else if (copy && trans != NULL && trans == NULL) /* BUG: never true, as in DT_ImageTile */
        alpha = kAlphaSet;
#else
    else if (copy && trans != NULL && trans->mode == kTransparentNone)
        alpha = kAlphaSet;
    else if (copy && trans != NULL && trans->mode == kTransparentAlpha)
        alpha = kAlphaSet;
    else if (copy && trans == NULL && srcPixels->bits[0] != 0)
        alpha = kAlphaSet;
#endif
    else if (!copy && dstPixels->bits[0] != 0)
        alpha = kAlphaKeep;

    if (dstRect == NULL)
        dstRect = &dstPixels->bounds;
    if (srcRect == NULL)
        srcRect = &srcPixels->bounds;
    dr = *dstRect;
    sr = *srcRect;
#if NOVA_VER > 10008
    if (sr.bottom < srcPixels->bounds.top || sr.top > srcPixels->bounds.bottom ||
        sr.right < srcPixels->bounds.left || sr.left > srcPixels->bounds.right)
        goto done;
    if (dr.bottom < dstPixels->bounds.top || dr.top > dstPixels->bounds.bottom ||
        dr.right < dstPixels->bounds.left || dr.left > dstPixels->bounds.right)
        goto done;
#endif

#line 1882
    THROW_ERR(DT_ImageLock(dst, NULL, NULL, NULL));
    dstLocked = 1;
    THROW_ERR(DT_ImageLock(src, srcMask, NULL, NULL));
    srcLocked = 1;

    if (dstPixels->bytesPerPixel == kIndexedBytes) {
        dstClut = (ULong *)dstPixels->palette.entry;
        inverse = dstPixels->inverse;
    }
    if (srcPixels->bytesPerPixel == kIndexedBytes)
        srcClut = (ULong *)srcPixels->palette.entry;

    /* clip the source to its map, moving the destination in proportion, then the reverse */
    if (sr.top < srcPixels->bounds.top) {
        ADVANCE(dr.top, (dstRect->bottom - dstRect->top) * (srcPixels->bounds.top - sr.top) /
                        (srcRect->bottom - srcRect->top));
        sr.top = srcPixels->bounds.top;
    }
    if (sr.left < srcPixels->bounds.left) {
        ADVANCE(dr.left, (dstRect->right - dstRect->left) * (srcPixels->bounds.left - sr.left) /
                         (srcRect->right - srcRect->left));
        sr.left = srcPixels->bounds.left;
    }
    if (sr.bottom > srcPixels->bounds.bottom) {
        RETREAT(dr.bottom, (dstRect->bottom - dstRect->top) *
                           (sr.bottom - srcPixels->bounds.bottom) /
                           (srcRect->bottom - srcRect->top));
        sr.bottom = srcPixels->bounds.bottom;
    }
    if (sr.right > srcPixels->bounds.right) {
        RETREAT(dr.right, (dstRect->right - dstRect->left) * (sr.right - srcPixels->bounds.right) /
                          (srcRect->right - srcRect->left));
        sr.right = srcPixels->bounds.right;
    }
    if (dr.top < dstPixels->bounds.top) {
        ADVANCE(sr.top, (srcRect->bottom - srcRect->top) * (dstPixels->bounds.top - dr.top) /
                        (dstRect->bottom - dstRect->top));
        dr.top = dstPixels->bounds.top;
    }
    if (dr.left < dstPixels->bounds.left) {
        ADVANCE(sr.left, (srcRect->right - srcRect->left) * (dstPixels->bounds.left - dr.left) /
                         (dstRect->right - dstRect->left));
        dr.left = dstPixels->bounds.left;
    }
    if (dr.bottom > dstPixels->bounds.bottom) {
        RETREAT(sr.bottom, (srcRect->bottom - srcRect->top) *
                           (dr.bottom - dstPixels->bounds.bottom) /
                           (dstRect->bottom - dstRect->top));
        dr.bottom = dstPixels->bounds.bottom;
    }
    if (dr.right > dstPixels->bounds.right) {
        RETREAT(sr.right, (srcRect->right - srcRect->left) * (dr.right - dstPixels->bounds.right) /
                          (dstRect->right - dstRect->left));
        dr.right = dstPixels->bounds.right;
    }

    /* the error terms start mid-pixel, advanced to the clipped first row and column */
    if (dstRect->bottom - dstRect->top != srcRect->bottom - srcRect->top) {
        yDen = srcRect->bottom - srcRect->top;
        yErr = yDen * (dr.top - dstRect->top) + (yDen >> 1);
        yErr %= dstRect->bottom - dstRect->top;
        scaled = 1;
    }
    if (dstRect->right - dstRect->left != srcRect->right - srcRect->left) {
        xDen = srcRect->right - srcRect->left;
        xErr = xDen * (dr.left - dstRect->left) + (xDen >> 1);
        xErr %= dstRect->right - dstRect->left;
        scaled = 1;
    }

    dstRow = dstPixels->baseAddr +
             (dr.left - dstPixels->bounds.left) * dstPixels->bytesPerPixel +
             (dr.top - dstPixels->bounds.top) * dstPixels->rowBytes;
    srcRow = srcPixels->baseAddr +
             (sr.left - srcPixels->bounds.left) * srcPixels->bytesPerPixel +
             (sr.top - srcPixels->bounds.top) * srcPixels->rowBytes;
    maskRow = !maskPixels ? NULL :
              maskPixels->baseAddr +
              (sr.left - srcPixels->bounds.left) +
              (sr.top - srcPixels->bounds.top) * maskPixels->rowBytes;
    height = dr.bottom - dr.top;
    width = dr.right - dr.left;
    dstHeight = dstRect->bottom - dstRect->top;
    dstWidth = dstRect->right - dstRect->left;

    switch (kind) {
    case kTransparentNone:
        column = alpha == kAlphaSet ? 1 : SPAN_COLUMN(srcPixels, dstPixels);
        if (!scaled)
            gDT_BlitIgnore[column] ROWS_ARGS(0);
        else
            gDT_ScaleIgnore[column] SCALED_ARGS(0);
        goto done;
    case kTransparentMask:
#if NOVA_VER > 10006
        if (!scaled && alpha == kAlphaOpaque) {
            column = SPAN_COLUMN(srcPixels, dstPixels);
            gDT_BlitBitmap[column] ROWS_ARGS(0);
        } else
#endif
        if (!scaled) {
            ITSpanRows spans[3] = { _DT_ImageBlitNoneBitmap, _DT_ImageBlitSaveBitmap,
                _DT_ImageBlitCopyBitmap };
            spans[alpha] ROWS_ARGS(0);
        } else {
            ITSpanScaled spans[3] = { _DT_ImageScaleNoneBitmap, _DT_ImageScaleSaveBitmap,
                                      _DT_ImageScaleCopyBitmap };
            spans[alpha] SCALED_ARGS(0);
        }
        goto done;
    case kTransparentAlpha:
        if (!scaled) {
            ITSpanRows spans[3] = { _DT_ImageBlitNoneInline, _DT_ImageBlitSaveInline,
                _DT_ImageBlitCopyInline };
            spans[alpha] ROWS_ARGS(0);
        } else {
            ITSpanScaled spans[3] = { _DT_ImageScaleNoneInline, _DT_ImageScaleSaveInline,
                                      _DT_ImageScaleCopyInline };
            spans[alpha] SCALED_ARGS(0);
        }
        goto done;
    case kTransparentBlend:
        if (!scaled) {
            ITSpanRows spans[3] = { _DT_ImageBlitNoneUniform, _DT_ImageBlitSaveUniform,
                _DT_ImageBlitCopyUniform };
            spans[alpha] ROWS_ARGS(trans->key.alpha);
        } else {
            ITSpanScaled spans[3] = { _DT_ImageScaleNoneUniform, _DT_ImageScaleSaveUniform,
                                      _DT_ImageScaleCopyUniform };
            spans[alpha] SCALED_ARGS(trans->key.alpha);
        }
        goto done;
    case kTransparentMaskBlend:
        if (!scaled) {
            ITSpanRows spans[3] = { _DT_ImageBlitNoneCombined, _DT_ImageBlitSaveCombined,
                                    _DT_ImageBlitCopyCombined };
            spans[alpha] ROWS_ARGS(trans->key.alpha);
        } else {
            ITSpanScaled spans[3] = { _DT_ImageScaleNoneCombined, _DT_ImageScaleSaveCombined,
                                      _DT_ImageScaleCopyCombined };
            spans[alpha] SCALED_ARGS(trans->key.alpha);
        }
        goto done;
    case kTransparentKey:
#if NOVA_VER > 10006
        key = KEY_VALUE;
        if (!scaled && alpha == kAlphaOpaque) {
            column = SPAN_COLUMN(srcPixels, dstPixels);
            gDT_BlitColorKey[column] ROWS_ARGS(key);
        } else
#endif
        if (!scaled) {
            ITSpanRows spans[3] = { _DT_ImageBlitNoneColorKey, _DT_ImageBlitSaveColorKey,
                _DT_ImageBlitCopyColorKey };
            spans[alpha] ROWS_ARGS(KEY_ARG);
        } else {
            ITSpanScaled spans[3] = { _DT_ImageScaleNoneColorKey, _DT_ImageScaleSaveColorKey,
                                      _DT_ImageScaleCopyColorKey };
            spans[alpha] SCALED_ARGS(KEY_ARG);
        }
        goto done;
    default:
#line 2133
        ASSERT_FAIL(kATErrBadState);
        break;
    }

done:
    if (dstLocked)
        DT_ImageUnlock(dst, NULL);
    if (srcLocked)
        DT_ImageUnlock(src, srcMask);
    return err;
}

/* `src' is repeated from `origin'; `copy' as in DT_ImageCopy */
// FUNCTION: EVNOVA 0x004e97fa
#line 2145
AT_FUNC int32_t DT_ImageTile(ITImage *dst, ITRect *dstRect, const ITPoint *origin, unsigned char copy,
                          ITImage *src, void *srcMask, const ITTransparent *trans)
{
    ITPixels *dstPixels;
    ITPixels *srcPixels;
    ITPixels *maskPixels;
    int32_t err;
    ITRect dr;
    ITRect sb;
    ITPoint home;
    ULong height, srcHeight, yPhase;
    ULong width, srcWidth, xPhase;
    ITRect *srcBounds;
    unsigned char alpha;
    unsigned char *dstRow, *srcRow, *maskRow;
    ULong *dstClut, *srcClut;
    unsigned char *inverse;
    unsigned char scaled, dstLocked, srcLocked;
    int32_t column, row;
    ULong kind, key;

    dstPixels = _DT_ImageGetImage(dst);
    srcPixels = _DT_ImageGetImage(src);
    maskPixels = _DT_ImageGetAlpha(srcMask);
    err = 0;
    srcBounds = &srcPixels->bounds;
    alpha = kAlphaOpaque;
    home = gDT_TileOrigin;
    dstClut = NULL;
    srcClut = NULL;
    inverse = NULL;
    scaled = 0;
    dstLocked = 0;
    srcLocked = 0;
    ASSERT(dstPixels != NULL);
    ASSERT(srcPixels != NULL);


    ASSERT_STATE(gDT_Open);

    ASSERT_STATE(maskPixels == NULL || DT_IsRectEqual(&srcPixels->bounds, &maskPixels->bounds));

    ASSERT_STATE(maskPixels == NULL || maskPixels->bytesPerPixel == kIndexedBytes);


    ASSERT_STATE(srcPixels->bytesPerPixel != kIndexedBytes || trans == NULL ||
                 trans->mode != kTransparentKey || trans->key.alpha < srcPixels->palette.count);

    if (trans != NULL) {
        switch (kind = trans->mode) {
        case kTransparentNone:
            break;
        case kTransparentMask:

            ASSERT_STATE(maskPixels != NULL);
            break;
        case kTransparentAlpha:
            break;
        case kTransparentBlend:
            if (trans->key.alpha == 0)
                goto done;
            if (trans->key.alpha == kOpaque)
                kind = kTransparentNone;
            break;
        case kTransparentMaskBlend:

            ASSERT_STATE(maskPixels != NULL);
            if (trans->key.alpha == 0)
                goto done;
            if (trans->key.alpha == kOpaque)
                kind = kTransparentMask;
            break;
        case kTransparentKey:
            break;
        default:
            ASSERT_FAIL(kATErrBadState);
            break;
        }
    } else {
        kind = maskPixels != NULL ? kTransparentMask : kTransparentNone;
    }

    /* BUG: trans != NULL && trans == NULL is never true, so `copy' with a transparency never sets alpha */
    if (copy && maskPixels != NULL)
        alpha = kAlphaSet;
    else if (copy && trans != NULL && trans == NULL)
        alpha = kAlphaSet;
    else if (!copy && dstPixels->bits[0] != 0)
        alpha = kAlphaKeep;

    if (dstRect == NULL)
        dstRect = &dstPixels->bounds;
    if (origin == NULL)
        origin = &home;
    dr = *dstRect;
    sb = *srcBounds;
#if NOVA_VER > 10008
    if (dr.bottom < dstPixels->bounds.top || dr.top > dstPixels->bounds.bottom ||
        dr.right < dstPixels->bounds.left || dr.left > dstPixels->bounds.right)
        goto done;
#endif

#line 2240
    THROW_ERR(DT_ImageLock(dst, NULL, NULL, NULL));
    dstLocked = 1;
    THROW_ERR(DT_ImageLock(src, srcMask, NULL, NULL));
    srcLocked = 1;

    if (dstPixels->bytesPerPixel == kIndexedBytes) {
        dstClut = (ULong *)dstPixels->palette.entry;
        inverse = dstPixels->inverse;
    }
    if (srcPixels->bytesPerPixel == kIndexedBytes)
        srcClut = (ULong *)srcPixels->palette.entry;

    if (dr.top < dstPixels->bounds.top)
        dr.top = dstPixels->bounds.top;
    if (dr.left < dstPixels->bounds.left)
        dr.left = dstPixels->bounds.left;
    if (dr.bottom > dstPixels->bounds.bottom)
        dr.bottom = dstPixels->bounds.bottom;
    if (dr.right > dstPixels->bounds.right)
        dr.right = dstPixels->bounds.right;

    /* where in the source the first row and column fall */
    for (row = dr.top - origin->v; row < 0; row += sb.bottom - sb.top)
        ;
    yPhase = row % (sb.bottom - sb.top);
#if NOVA_VER <= 10006 /* BUG: what is left of the last row, not where the first starts */
    if (yPhase != 0)
        yPhase = sb.bottom - sb.top - yPhase;
#endif
    for (column = dr.left - origin->h; column < 0; column += sb.right - sb.left)
        ;
    xPhase = column % (sb.right - sb.left);
#if NOVA_VER <= 10006 /* BUG: what is left of the last column, not where the first starts */
    if (xPhase != 0)
        xPhase = sb.right - sb.left - xPhase;
#endif

    dstRow = dstPixels->baseAddr +
             (dr.left - dstPixels->bounds.left) * dstPixels->bytesPerPixel +
             (dr.top - dstPixels->bounds.top) * dstPixels->rowBytes;
    srcRow = srcPixels->baseAddr +
             (sb.left + xPhase) * srcPixels->bytesPerPixel + /* BUG: less srcPixels->bounds.left, and top below */
             (sb.top + yPhase) * srcPixels->rowBytes;
    maskRow = !maskPixels ? NULL :
              maskPixels->baseAddr + (sb.left + xPhase) +
              (sb.top + yPhase) * maskPixels->rowBytes;
    height = dr.bottom - dr.top;
    width = dr.right - dr.left;
    srcHeight = sb.bottom - sb.top;
    srcWidth = sb.right - sb.left;

    switch (kind) {
    case kTransparentNone:
        column = alpha == kAlphaSet ? 1 : SPAN_COLUMN(srcPixels, dstPixels);
        gDT_TileIgnore[column] TILED_ARGS(0);
        goto done;
    case kTransparentMask: {
        ITSpanTiled spans[3] = { _DT_ImageTileNoneBitmap, _DT_ImageTileSaveBitmap, _DT_ImageTileCopyBitmap };
        spans[alpha] TILED_ARGS(0);
        goto done;
    }
    case kTransparentAlpha: {
        ITSpanTiled spans[3] = { _DT_ImageTileNoneInline, _DT_ImageTileSaveInline, _DT_ImageTileCopyInline };
        spans[alpha] TILED_ARGS(0);
        goto done;
    }
    case kTransparentBlend: {
        ITSpanTiled spans[3] = { _DT_ImageTileNoneUniform, _DT_ImageTileSaveUniform,
            _DT_ImageTileCopyUniform };
        spans[alpha] TILED_ARGS(trans->key.alpha);
        goto done;
    }
    case kTransparentMaskBlend: {
        ITSpanTiled spans[3] = { _DT_ImageTileNoneCombined, _DT_ImageTileSaveCombined,
                                 _DT_ImageTileCopyCombined };
        spans[alpha] TILED_ARGS(trans->key.alpha);
        goto done;
    }
    case kTransparentKey: {
        ITSpanTiled spans[3] = { _DT_ImageTileNoneColorKey, _DT_ImageTileSaveColorKey,
            _DT_ImageTileCopyColorKey };

#if NOVA_VER > 10006
        key = KEY_VALUE;
#endif
        spans[alpha] TILED_ARGS(KEY_ARG);
        goto done;
    }
    default:
#line 2335
        ASSERT_FAIL(kATErrBadState);
        break;
    }

done:
    if (dstLocked)
        DT_ImageUnlock(dst, NULL);
    if (srcLocked)
        DT_ImageUnlock(src, srcMask);
    return err;
}

/* `r' of the image (NULL: all of it) goes toward `color' by the colour's alpha */
int32_t DT_ImageBlend(ITImage *image, const ITRect *r, const ITColor *color)
{
    ITPixels *dst;
    int32_t err;
    unsigned char locked;
    ULong height, width;
    unsigned char *d;
    ULong *dstClut;
    unsigned char *inverse;
    ULong x, y, i;
    ULong alpha, red, green, blue;
    unsigned char *row;
    ITRect box;
    ULong dv, da, dr, dg, db;
    short table[511]; /* the step for a difference of -255 to 255 */
    short value;

    dst = _DT_ImageGetImage(image);
    err = 0;
    locked = 0;
    dstClut = NULL;
    inverse = NULL;
    ASSERT(dst != NULL);
    ASSERT(color != NULL);
    ASSERT_STATE(gDT_Open);

    if (r == NULL)
        r = &dst->bounds;
    box = *r;
    THROW_ERR(DT_ImageLock(image, NULL, NULL, NULL));
    locked = 1;
    if (dst->bytesPerPixel == kIndexedBytes) {
        dstClut = (ULong *)dst->palette.entry;
        inverse = dst->inverse;
    }

    if (box.top < dst->bounds.top)
        box.top = dst->bounds.top;
    if (box.left < dst->bounds.left)
        box.left = dst->bounds.left;
    if (box.bottom > dst->bounds.bottom)
        box.bottom = dst->bounds.bottom;
    if (box.right > dst->bounds.right)
        box.right = dst->bounds.right;
    d = dst->baseAddr + (box.left - dst->bounds.left) * dst->bytesPerPixel +
        (box.top - dst->bounds.top) * dst->rowBytes;
    height = box.bottom - box.top;
    width = box.right - box.left;

    row = d;
    alpha = color->alpha;
    red = color->red;
    green = color->green;
    blue = color->blue;
    for (i = value = 0; i < 256; table[255 - i++] = value / 256, value -= alpha)
        ;
    for (i = value = 0; i < 256; table[255 + i++] = value / 256, value += alpha)
        ;

    for (y = 0; y < height; y++) {
        for (x = 0; x < width; x++) {
            READ_PIXEL(dst, d, dstClut, dv);
            CHANNEL_INTO(da, dst, dv, 0)
            CHANNEL_INTO(dr, dst, dv, 1)
            CHANNEL_INTO(dg, dst, dv, 2)
            CHANNEL_INTO(db, dst, dv, 3)
            /* BUG: 255 is the middle; the largest difference reads behind the table */
            dr += table[256 + red - dr];
            dg += table[256 + green - dg];
            db += table[256 + blue - db];
            WRITE_PIXEL(d, dr, dg, db, FIELD(dst, da, 0));
            d += dst->bytesPerPixel;
        }
        row += dst->rowBytes;
        d = row;
    }

done:
    if (locked)
        DT_ImageUnlock(image, NULL);
    return err;
}

#define kPixelsState        (offsetof(ITPixels, palette) - offsetof(ITPixels, bytesPerPixel))
#define kPortState          (sizeof(ITPort) - offsetof(ITPort, textAlign))

#define kFormatRgb888       0x888
#define kFormatArgb1555     0x1555
#define kFormatArgb4444     0x4444
#define kFormatArgb8888     0x8888
#define kFormatRgba4444     0x80004444
#define kFormatRgba8888     0x80008888
#define kFormatReversed     (int32_t)0x80000000
#define kMinTileSide        128

/* the nearest palette index of each 4-4-4 colour */
// FUNCTION: EVNOVA 0x004e9f32
void _DT_PaletteToInverse(unsigned char *table, const ITPalette *palette)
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
    ASSERT(table != NULL);
    ASSERT(palette != NULL);
    ASSERT(palette->count >= 2 && palette->count <= 256);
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
        for (; j < palette->count; j++) {
            qr = palette->entry[j].red;
            qg = palette->entry[j].green;
            qb = palette->entry[j].blue;
            dist = (r - qr) * (r - qr) + (g - qg) * (g - qg) + (b - qb) * (b - qb);
            if (dist < bestDist) {
                best = j;
                bestDist = dist;
            }
        }
        table[i] = best;
    }
}

/* answers the bytes a pixel, -1 for an unknown format; the arrays run a r g b */
// FUNCTION: EVNOVA 0x004ea028
#line 2525
int32_t _DT_ImageCalcFormat(ULong format, unsigned char *flag, unsigned char *bits,
                  unsigned char *shift, unsigned char *mask, unsigned short *scale)
{
    int32_t err;
    ULong a;
    ULong r;
    ULong g;
    ULong b;
    ULong aShift;
    ULong rShift;
    ULong gShift;
    ULong bShift;
    ULong i;
    int32_t bytes;

    err = 0;
    bytes = -1;
    ASSERT(bits != 0);
    ASSERT(shift != 0);
    ASSERT(mask != 0);
    ASSERT(scale != 0);
    if (format > 32) { /* no depth: the widths of a, r, g, b as nibbles */
        a = (format >> 12) & 0xf;
        r = (format >> 8) & 0xf;
        g = (format >> 4) & 0xf;
        b = format & 0xf;
    }
#if TARGET_OS_MAC
    switch (format) {
    case 8:
        bytes = 1;
        bits[0] = 8;
        bits[1] = 8;
        bits[2] = 8;
        bits[3] = 8;
        shift[0] = 24;
        shift[1] = 16;
        shift[2] = 8;
        shift[3] = 0;
        break;
    case 15:
    case 16:
#if NOVA_VER <= 10006
        a = 0;
#else
        a = format - 15;
#endif
        r = g = b = 5;
    case kFormatRgb555:
    case kFormatArgb1555:
    case kFormatArgb4444:
        bytes = 2;
        aShift = r + (rShift = g + (gShift = b + (bShift = 0)));
        bits[0] = a;
        bits[1] = r;
        bits[2] = g;
        bits[3] = b;
        shift[0] = aShift;
        shift[1] = rShift;
        shift[2] = gShift;
        shift[3] = bShift;
        break;
    case kFormatRgba4444:
        bytes = 2;
        rShift = g + (gShift = b + (bShift = a + (aShift = 0)));
        bits[0] = a;
        bits[1] = r;
        bits[2] = g;
        bits[3] = b;
        shift[0] = aShift;
        shift[1] = rShift;
        shift[2] = gShift;
        shift[3] = bShift;
        break;
    case 24:
    case 32:
#if NOVA_VER <= 10006
        a = 0;
#else
        a = format - 24;
#endif
        r = g = b = 8;
    case kFormatRgb888:
    case kFormatArgb8888:
        bytes = 4;
        aShift = r + (rShift = g + (gShift = b + (bShift = 0)));
        bits[0] = a;
        bits[1] = r;
        bits[2] = g;
        bits[3] = b;
        shift[0] = aShift;
        shift[1] = rShift;
        shift[2] = gShift;
        shift[3] = bShift;
        break;
    case kFormatRgba8888:
        bytes = 4;
        rShift = g + (gShift = b + (bShift = a + (aShift = 0)));
        bits[0] = a;
        bits[1] = r;
        bits[2] = g;
        bits[3] = b;
        shift[0] = aShift;
        shift[1] = rShift;
        shift[2] = gShift;
        shift[3] = bShift;
        break;
    default:
#line 2652
        ASSERT_FAIL(kDTErrBadDepth);
        break;
    }
#else
    switch (format) {
    case 8:
        bytes = 1;
        bits[0] = 8;
        bits[1] = 8;
        bits[2] = 8;
        bits[3] = 8;
        shift[0] = 0;
        shift[1] = 8;
        shift[2] = 16;
        shift[3] = 24;
        break;
    case 15:
    case 16:
        a = 0;
        r = g = b = 5;
        if (format == 16)
            g++;
    case kFormatRgb555:
    case kFormatRgb565:
    case kFormatArgb1555:
    case kFormatArgb4444:
        bytes = 2;
        aShift = r + (rShift = g + (gShift = b + (bShift = 0)));
        bits[0] = a;
        bits[1] = r;
        bits[2] = g;
        bits[3] = b;
        shift[0] = aShift;
        shift[1] = rShift;
        shift[2] = gShift;
        shift[3] = bShift;
        break;
    case kFormatRgba4444:
        bytes = 2;
        rShift = g + (gShift = b + (bShift = a + (aShift = 0)));
        bits[0] = a;
        bits[1] = r;
        bits[2] = g;
        bits[3] = b;
        shift[0] = aShift;
        shift[1] = rShift;
        shift[2] = gShift;
        shift[3] = bShift;
        break;
    case 24:
        a = 0;
        r = g = b = 8;
    case kFormatRgb888:
        bytes = 3;
        aShift = r + (rShift = g + (gShift = b + (bShift = 0)));
        bits[0] = a;
        bits[1] = r;
        bits[2] = g;
        bits[3] = b;
        shift[0] = aShift;
        shift[1] = rShift;
        shift[2] = gShift;
        shift[3] = bShift;
        break;
    case 32:
        a = 0;
        r = g = b = 8;
    case kFormatArgb8888:
        bytes = 4;
        aShift = r + (rShift = g + (gShift = b + (bShift = 0)));
        bits[0] = a;
        bits[1] = r;
        bits[2] = g;
        bits[3] = b;
        shift[0] = aShift;
        shift[1] = rShift;
        shift[2] = gShift;
        shift[3] = bShift;
        break;
    case kFormatRgba8888:
        bytes = 4;
        aShift = b + (bShift = g + (gShift = r + (rShift = 0)));
        bits[0] = a;
        bits[1] = r;
        bits[2] = g;
        bits[3] = b;
        shift[0] = aShift;
        shift[1] = rShift;
        shift[2] = gShift;
        shift[3] = bShift;
        break;
    default:
        ASSERT_FAIL(kDTErrBadDepth);
        break;
    }
#endif
    /* BUG: an unknown key leaves bits[] unwritten, so its masks and scales come from
       whatever the caller's buffer held */
    for (i = 0; i < 4; i++) {
        mask[i] = (1 << bits[i]) - 1;
        scale[i] = gDT_Mults[bits[i]];
    }
#if TARGET_OS_MAC
    *flag = bytes - 4;
#else
    *flag = 0;
#endif
    return bytes;
}

/* a new one for each indexed image, else the channel widths as nibbles; bit 31 for shifts that run the
   other way */
// FUNCTION: EVNOVA 0x004ea377
ULong _DT_ImageCalcStamp(const ITPixels *info)
{
    static ULong nextStamp = 0x888a;
    ULong key;

    if (info->depth == kIndexedDepth) {
#if NOVA_VER <= 10008
        key = nextStamp++;
#else
        return nextStamp++;
#endif
    } else {
        key = info->bits[0] << 12 | info->bits[1] << 8 |
              info->bits[2] << 4 | info->bits[3];
#if NOVA_VER > 10008
#if TARGET_OS_MAC /* big-endian */
        if (info->shift[1] > info->shift[2] && info->shift[2] > info->shift[3] &&
            info->shift[3] > info->shift[0])
#else
        if (info->shift[0] > info->shift[3] && info->shift[3] > info->shift[2] &&
            info->shift[2] > info->shift[1])
#endif
            key |= kFormatReversed;
        return key;
#endif
    }
    return key;
}

/* all but the link and the tables */
// FUNCTION: EVNOVA 0x004ea3c9
#line 2686
void _DT_ImageReplace(ITImage *a, ITImage *b)
{
    ITPixels *pa;
    ITPixels *pb;
    ITPixels saved;
    int32_t err;

    pa = _DT_ImageGetImage(a);
    pb = _DT_ImageGetImage(b);
    err = 0;
    ASSERT(pa != 0);
    ASSERT(pb != 0);
#line 2701
    ASSERT_STATE(pa->link.owner->port == 0);

    ASSERT_STATE(pb->link.owner->port == 0);
    MemoryCopy(&saved, pa, sizeof(saved));
    MemoryCopy(&pa->bytesPerPixel, &pb->bytesPerPixel, kPixelsState);
    MemoryCopy(&pb->bytesPerPixel, &saved.bytesPerPixel, kPixelsState);
}

/* the ports' and the pixels' state, and the DCs */
// FUNCTION: EVNOVA 0x004ea43e
#line 2724
void _DT_SurfaceReplace(ITImage *a, ITImage *b)
{
    ITPort *portA;
    ITPort *portB;
    ITPixels *pixA;
    ITPixels *pixB;
    ITPort savedPort;
    ITPixels savedPixels;
    int32_t err;

    portA = _DT_SurfaceGetContext(a);
    portB = _DT_SurfaceGetContext(b);
    pixA = _DT_SurfaceGetImage(a);
    pixB = _DT_SurfaceGetImage(b);
    err = 0;
    ASSERT(portA != 0);
    ASSERT(portB != 0);
    ASSERT(pixA != 0);
    ASSERT(pixB != 0);
    MemoryCopy(&savedPort, portA, sizeof(savedPort));
    MemoryCopy(&portA->textAlign, &portB->textAlign, kPortState);
    MemoryCopy(&portB->textAlign, &savedPort.textAlign, kPortState);
    MemoryCopy(&savedPixels, pixA, sizeof(savedPixels));
    MemoryCopy(&pixA->bytesPerPixel, &pixB->bytesPerPixel, kPixelsState);
    MemoryCopy(&pixB->bytesPerPixel, &savedPixels.bytesPerPixel, kPixelsState);
    pixA->drawDC = (portA->dc = portB->dc);
    pixB->drawDC = (portB->dc = savedPort.dc);
}

#if TARGET_OS_MAC
/* a new GWorld takes the temporary-memory setting of the one it replaces */
#define TempMemSave(v)      ((v) = gInTempMem)
#define TempMemLike(p)      (gInTempMem = (p)->flags & kPixelsTempMem) /* BUG: the flag is bit 31, the byte gets 0 */
#define TempMemRestore(v)   (gInTempMem = (v))
#else
#define TempMemSave(v)
#define TempMemLike(p)
#define TempMemRestore(v)
#endif

/* a frame of the same size only moves; else each is drawn into a new image of its format */
// FUNCTION: EVNOVA 0x004ea528
#line 2769
AT_FUNC int32_t DT_ImageResize(ITImage *image, void *mask, ITRect *bounds)
{
    ITPixels *pixels;
    ITPixels *maskPixels;
    ULong format;
    int32_t err;
    unsigned char saved;
    ITImage *fresh;

    pixels = _DT_ImageGetImage(image);
    maskPixels = _DT_ImageGetAlpha(mask);
    err = 0;
    TempMemSave(saved);
    fresh = NULL;
    ASSERT(pixels != NULL);
    ASSERT(bounds != NULL);

    ASSERT(bounds->left < bounds->right && bounds->top < bounds->bottom);


    ASSERT_STATE(gDT_Open);

    ASSERT_STATE(pixels->link.owner2->portSelf == NULL);

    ASSERT_STATE(!(pixels->flags & kPixelsWholeWindow));

    ASSERT_STATE(maskPixels == NULL || DT_IsRectEqual(&pixels->bounds, &maskPixels->bounds));

    ASSERT_STATE(maskPixels == NULL || maskPixels->bytesPerPixel == kIndexedBytes);
    THROW_IF(pixels->locks != 0, kDTErrLocked);
    if (bounds->right - bounds->left == pixels->bounds.right - pixels->bounds.left &&
        bounds->bottom - bounds->top == pixels->bounds.bottom - pixels->bounds.top) {
        pixels->bounds = *bounds;
#if TARGET_OS_MAC
        if (pixels->dib != NULL)
            CopyDT_2SysRect(&(*pixels->dib)->bounds, bounds);
#endif
    } else {
        format = pixels->bytesPerPixel == 1 ? kIndexedDepth :
                 pixels->bits[0] << 12 | pixels->bits[1] << 8 | pixels->bits[2] << 4 |
                 pixels->bits[3];
        TempMemLike(pixels);
#line 2822
        THROW_IF((fresh = DT_ImageCreate(bounds, format, &pixels->palette)) == NULL, kATErrNoMemory);
        DT_ImageCopy(fresh, NULL, 1, image, NULL, NULL, NULL); /* BUG: an error is dropped */
        _DT_ImageReplace(image, fresh);
        if (maskPixels != NULL) {
            DT_ImageDispose(fresh);
            fresh = NULL;
            TempMemLike(maskPixels);
#line 2842
            THROW_IF((fresh = DT_ImageCreate(bounds, kIndexedDepth, &gDT_AlphaPalette)) == NULL, kATErrNoMemory);


#if NOVA_VER <= 10008
            THROW_ERR(DT_ImageCopy(fresh, NULL, 0, mask, NULL, NULL, NULL));
#else
            THROW_ERR(DT_ImageCopy(fresh, NULL, 1, mask, NULL, NULL, NULL));
#endif
            _DT_ImageReplace(mask, fresh);
        }
    }
done:
    if (fresh != NULL)
        DT_ImageDispose(fresh);
    TempMemRestore(saved);
    return err;
}

/* at least kMinTileSide on each side, by tiling */
// FUNCTION: EVNOVA 0x004ea683
#line 3054
AT_FUNC int32_t DT_ImagePreflightTile(ITImage *image, void *mask)
{
    ITPixels *pixels;
    ITPixels *maskPixels;
    int32_t err;
    ITRect bounds;
    ULong format;
    int32_t nx;
    int32_t ny;
    unsigned char saved;
    ITImage *fresh;

    pixels = _DT_ImageGetImage(image);
    maskPixels = _DT_ImageGetAlpha(mask);
    err = 0;
    TempMemSave(saved);
    fresh = NULL;
    ASSERT(pixels != NULL);


    ASSERT_STATE(gDT_Open);

    ASSERT_STATE(pixels->link.owner2->portSelf == NULL);

    ASSERT_STATE(!(pixels->flags & kPixelsWholeWindow));
    THROW_IF(pixels->locks != 0, kDTErrLocked);
    if (pixels->bounds.right - pixels->bounds.left < kMinTileSide ||
        pixels->bounds.bottom - pixels->bounds.top < kMinTileSide) {
        bounds.top = pixels->bounds.top;
        bounds.left = pixels->bounds.left;
        bounds.right = pixels->bounds.right;
        for (nx = 1; bounds.right - bounds.left < kMinTileSide;
             bounds.right += pixels->bounds.right - pixels->bounds.left, nx++)
            ;
        bounds.bottom = pixels->bounds.bottom;
        for (ny = 1; bounds.bottom - bounds.top < kMinTileSide;
             bounds.bottom += pixels->bounds.bottom - pixels->bounds.top, ny++)
            ;
        format = pixels->bytesPerPixel == 1 ? kIndexedDepth :
                 pixels->bits[0] << 12 | pixels->bits[1] << 8 | pixels->bits[2] << 4 |
                 pixels->bits[3];
        TempMemLike(pixels);
#line 3106
        THROW_IF((fresh = DT_ImageCreate(&bounds, format, &pixels->palette)) == NULL, kATErrNoMemory);
#line 3110
        THROW_ERR(DT_ImageTile(fresh, NULL, NULL, 0, image, NULL, NULL));
        _DT_ImageReplace(image, fresh);
        if (maskPixels != NULL) {
            DT_ImageDispose(fresh);
            fresh = NULL;
            TempMemLike(maskPixels);
#line 3127
            THROW_IF((fresh = DT_ImageCreate(&bounds, kIndexedDepth, &gDT_AlphaPalette)) == NULL, kATErrNoMemory);
#line 3131
            THROW_ERR(DT_ImageTile(fresh, NULL, NULL, 0, mask, NULL, NULL));
            _DT_ImageReplace(mask, fresh);
        }
    }
done:
    if (fresh != NULL)
        DT_ImageDispose(fresh);
    TempMemRestore(saved);
    return err;
}

/* kDTErrBadImage past the end */
// FUNCTION: EVNOVA 0x004ea80c
#undef DT_BufferRead
#line 3217
AT_FUNC int32_t DT_BufferRead(ITStream *stream, unsigned char *dst, ULong count)
{
    int32_t err;

    err = 0;
    ASSERT(stream != 0);
    ASSERT(dst != 0);
#line 3227
    ASSERT_STATE(stream->data != 0);

    ASSERT_STATE(stream->pos <= stream->size);
#line 3233
    THROW_IF(stream->pos + count > stream->size, kDTErrBadImage);
    if (count != 0) {
        MemoryCopy(dst, (char *)*stream->data + stream->pos, count);
        stream->pos += count;
    }
done:
    return err;
}

/* the palette's alpha goes into `mask' */
// FUNCTION: EVNOVA 0x004ea850
#line 3409
AT_FUNC void DT_ImageSetRawPixels(ITImage *image, void *mask, ULong row, const unsigned char *src)
{
    ITPixels *pixels;
    ITPixels *maskPixels;
    int32_t err;
    ULong i;
    ULong count;
    unsigned char *dst;
    unsigned char locked;

    pixels = _DT_ImageGetImage(image);
    maskPixels = _DT_ImageGetAlpha(mask);
    err = 0;
    locked = 0;
    ASSERT(pixels != 0);
    ASSERT(src != 0);
#line 3428
    ASSERT_STATE(pixels->bytesPerPixel == 1);

    ASSERT(row < pixels->bounds.bottom - pixels->bounds.top);
    if (pixels->baseAddr == 0) {


        TRACE_ERR(DT_ImageLock(image, mask, 0, 0));
        locked = 1;
    }

    ASSERT_STATE(pixels->baseAddr != 0);

    ASSERT_STATE(maskPixels == 0 || maskPixels->baseAddr != 0);
    dst = row * pixels->rowBytes + pixels->baseAddr;
    MemoryCopy(dst, src, pixels->bounds.right - pixels->bounds.left);
    if (maskPixels != 0) {
        count = pixels->bounds.right - pixels->bounds.left;
        dst = row * maskPixels->rowBytes + maskPixels->baseAddr;
        for (i = 0; i < count; dst[i] = pixels->palette.entry[src[i]].alpha, i++)
            ;
    }
    if (locked != 0)
        DT_ImageUnlock(image, mask);
}

/* the alpha goes into `mask' */
// FUNCTION: EVNOVA 0x004ea90b
#line 3455
AT_FUNC void DT_ImageSetRawColors(ITImage *image, void *mask, ULong row, ITColor *src)
{
    ITPixels *pixels;
    ITPixels *maskPixels;
    int32_t err;
    unsigned char *dst;
    unsigned char *maskRow;
    ULong i;
    ULong b;
    ULong width;
    unsigned char locked;
    ULong value;

    pixels = _DT_ImageGetImage(image);
    maskPixels = _DT_ImageGetAlpha(mask);
    err = 0;
    maskRow = 0;
    locked = 0;
    ASSERT(pixels != 0);
    ASSERT(src != 0);
#line 3478
    ASSERT_STATE(pixels->bytesPerPixel > 1);

    ASSERT(row < pixels->bounds.bottom - pixels->bounds.top);
    if (pixels->baseAddr == 0) {


        TRACE_ERR(DT_ImageLock(image, mask, 0, 0));
        locked = 1;
    }

    ASSERT_STATE(pixels->baseAddr != 0);

    ASSERT_STATE(maskPixels == 0 || maskPixels->baseAddr != 0);
    width = pixels->bounds.right - pixels->bounds.left;
    dst = row * pixels->rowBytes + pixels->baseAddr;
    if (maskPixels != 0)
        maskRow = row * maskPixels->rowBytes + maskPixels->baseAddr;
    for (i = 0; i < width; i++, dst += pixels->bytesPerPixel) {
        value = pixels->mask[0] << pixels->shift[0] |
                (src[i].red >> (8 - pixels->bits[1])) << pixels->shift[1] |
                (src[i].green >> (8 - pixels->bits[2])) << pixels->shift[2] |
                (src[i].blue >> (8 - pixels->bits[3])) << pixels->shift[3];
#if TARGET_OS_MAC /* big-endian: the low byte is the last */
        b = pixels->bytesPerPixel;
        while (b-- != 0) {
            dst[b] = value;
            value >>= 8;
        }
#else
        for (b = 0; b < pixels->bytesPerPixel; b++, value >>= 8)
            dst[b] = value;
#endif
        if (maskRow != 0)
            maskRow[i] = src[i].alpha;
    }
    if (locked != 0)
        DT_ImageUnlock(image, mask);
}

// FUNCTION: EVNOVA 0x004eaa61
#line 3520
AT_FUNC void DT_AlphaInfoDefaults(ITTransparent *t)
{
    int32_t err;

    err = 0;
    ASSERT(t != 0);
    MemoryClear(t, sizeof(*t));
    t->mode = kTransparentNone;
    t->key.alpha = 0xff;
}

// FUNCTION: EVNOVA 0x004eaa81
#line 3537
AT_FUNC void DT_FileInfoDefaults(ITBackground *bg)
{
    int32_t err;

    err = 0;
    ASSERT(bg != 0);
    MemoryClear(bg, sizeof(*bg));
    bg->format = 0;
    bg->gamma = 0.0;
    bg->color = gDT_ColorWhite;
    bg->hasColor = 0;
    bg->interlaced = 0;
    bg->compression = 0;
}
