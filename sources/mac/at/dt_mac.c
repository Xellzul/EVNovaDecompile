/* the draw tool's GWorld surfaces and pixel-map locking */
#include "burgertypes.h"
#include "burgerplat.h"
#include "burger.h"
#include "ambrosia.h"
#include "drawtool.h"
#include "atplatmac.h"

#define kScreenResolution (72 << 16) /* dots per inch, a Fixed */

#if TARGET_API_MAC_CARBON && NOVA_VER > 10006
int32_t gDrawMethod = 1;
#elif defined(AT_DEBUG)
int32_t gDrawMethod = 0;
#else
int32_t gDrawMethod;
#endif
#if TARGET_API_MAC_CARBON
#define kDeviceDrawMethod kDrawWindow
#else
#define kDeviceDrawMethod kDrawOffscreen
#endif

void _DT_PaletteToMacCTab(CTabHandle ctab, const ITPalette *palette);
void _DT_MacCTabToPalette(ITPalette *palette, CTabHandle ctab, unsigned char alpha);
void _DT_MacCTabToInverse(unsigned char *table, CTabHandle ctab);
AT_FUNC ITImage *DT_SurfaceCreateLikeWindow(WindowRef window, const ITRect *area);
#if NOVA_VER > 10008 /* 1.0.8 sets a surface up in each of its two makers */
int32_t _DT_SurfaceRefresh(ITImage *image, GWorldPtr world, GDHandle device, WindowRef window, ULong flags,
                           ULong drawMethod);
#endif
AT_FUNC int32_t DT_SurfaceCopyRects(ITImage *image, ULong count, const ITRect *src, const ITRect *dst);

#line 116
AT_FUNC PixMapHandle DT_CreateMacPixMap(const Rect *bounds, ULong depth, CTabHandle ctab, unsigned char temp)
{
    int32_t err;
    PixMapHandle pm;
    Handle data;
    unsigned short rowBytes;
    OSErr oserr;

    err = 0;
    data = 0;
    ASSERT(bounds != 0);

    ASSERT(bounds->left < bounds->right);

    ASSERT(bounds->top < bounds->bottom);


    ASSERT(depth == 1 || depth == 2 || depth == 4 || depth == 8 || depth == 16 || depth == 32);


    ASSERT_STATE(gDT_Open);
    rowBytes = (((bounds->right - bounds->left) * depth >> 3) + 31) & ~0x1f;


    THROW_IF_AS((pm = (PixMapHandle)NewHandleClear(sizeof(PixMap))) == 0, MemError(), kATErrNoMemory);
    if (temp) {

        THROW_IF_AS((data = TempNewHandle(rowBytes * (bounds->bottom - bounds->top), &oserr)) == 0, oserr, kATErrNoMemory);
    } else {

        THROW_IF_AS((data = NewHandleClear(rowBytes * (bounds->bottom - bounds->top))) == 0, MemError(), kATErrNoMemory);
    }
    if (ctab == 0) {
        if (depth <= 8) {

            THROW_IF((ctab = GetCTable(depth)) == 0, kATErrNoMemory);
        } else {


            THROW_IF_AS((ctab = (CTabHandle)NewHandleClear(sizeof(ColorTable) + sizeof(ColorSpec))) == 0, MemError(), kATErrNoMemory);
            (*ctab)->ctSeed = depth == 16 ? 15 : 24;
#if NOVA_VER <= 10008 /* BUG: counts one entry of the two */
            (*ctab)->ctSize = 0;
#else
            (*ctab)->ctSize = 1;
#endif
            (*ctab)->ctFlags = 0;
            (*ctab)->ctTable[0].rgb.red = 0xffff;
            (*ctab)->ctTable[0].rgb.green = 0xffff;
            (*ctab)->ctTable[0].rgb.blue = 0xffff;
            (*ctab)->ctTable[1].rgb.red = 0;
            (*ctab)->ctTable[1].rgb.green = 0;
            (*ctab)->ctTable[1].rgb.blue = 0;
        }
    }
    (*pm)->baseAddr = (Ptr)data;
    (*pm)->rowBytes = rowBytes | 0x8000;
    (*pm)->bounds = *bounds;
    (*pm)->pmVersion = 2;
    (*pm)->packType = 0;
    (*pm)->packSize = 0;
    (*pm)->hRes = kScreenResolution;
    (*pm)->vRes = kScreenResolution;
    (*pm)->pixelType = depth <= 8 ? 0 : RGBDirect;
    (*pm)->pixelSize = depth;
    (*pm)->cmpCount = depth <= 8 ? 1 : 3;
    (*pm)->cmpSize = depth <= 8 ? depth : depth == 16 ? 5 : 8;
#if TARGET_API_MAC_CARBON
    (*pm)->pmTable = ctab;
#else
    (*pm)->planeBytes = 0;
    (*pm)->pmTable = ctab;
    (*pm)->pmReserved = 0;
#endif
done:
    if (err != 0) {
        if (pm != 0)
            DisposeHandle((Handle)pm);
        if (data != 0)
            DisposeHandle(data);
        pm = 0;
    }
    return pm;
}

#line 204
AT_FUNC void DT_DisposeMacPixMap(PixMapHandle pm)
{
    int32_t err;

    err = 0;
    ASSERT(pm != 0);


    ASSERT_STATE(gDT_Open);
    if ((*pm)->baseAddr != 0) {
        UnlockPixels(pm);
        DisposeHandle((Handle)(*pm)->baseAddr);
    }
    DisposePixMap(pm);
}

#line 547
void _DT_PaletteToMacCTab(CTabHandle ctab, const ITPalette *palette)
{
    int32_t err;
    ULong i;

    err = 0;
    ASSERT(ctab != 0);
    ASSERT(palette != 0);

    ASSERT(palette->count != 0 && palette->count <= 256);


    ASSERT_STATE(gDT_Open);


    ASSERT_STATE(GetHandleSize((Handle)ctab) >= sizeof(ColorTable) + (palette->count - 1) * sizeof(ColorSpec));
    (*ctab)->ctSeed = GetCTSeed();
    (*ctab)->ctSize = palette->count - 1;
    (*ctab)->ctFlags = 0;
    for (i = 0; i < palette->count; i++) {
        (*ctab)->ctTable[i].value = 0;
        (*ctab)->ctTable[i].rgb.red = (unsigned short)palette->entry[i].red
            | (unsigned short)palette->entry[i].red << 8;
        (*ctab)->ctTable[i].rgb.green = (unsigned short)palette->entry[i].green
            | (unsigned short)palette->entry[i].green << 8;
        (*ctab)->ctTable[i].rgb.blue = (unsigned short)palette->entry[i].blue
            | (unsigned short)palette->entry[i].blue << 8;
    }
}

#line 619
void _DT_MacCTabToPalette(ITPalette *palette, CTabHandle ctab, unsigned char alpha)
{
    int32_t err;
    ULong i;

    err = 0;
    ASSERT(palette != 0);
    ASSERT(ctab != 0);

    ASSERT((*ctab)->ctSize >= 1 && (*ctab)->ctSize < 256);


    ASSERT_STATE(gDT_Open);
    palette->count = (*ctab)->ctSize + 1;
    for (i = 0; i < palette->count; i++) {
        if (alpha)
            palette->entry[i].alpha = 0xff;
        palette->entry[i].red = (*ctab)->ctTable[i].rgb.red >> 8;
        palette->entry[i].green = (*ctab)->ctTable[i].rgb.green >> 8;
        palette->entry[i].blue = (*ctab)->ctTable[i].rgb.blue >> 8;
    }
}

#line 640
void _DT_MacCTabToInverse(unsigned char *table, CTabHandle ctab)
{
    int32_t err;
    ULong i;
    ULong j;
    ULong dist;
    ULong best;
    ULong bestDist;
    unsigned short r;
    unsigned short g;
    unsigned short b;
    unsigned short qr;
    unsigned short qg;
    unsigned short qb;

    err = 0;
    ASSERT(table != 0);
    ASSERT(ctab != 0);

    ASSERT((*ctab)->ctSize >= 1 && (*ctab)->ctSize < 256);


    ASSERT_STATE(gDT_Open);
    for (i = 0; i < kInverseTableSize; i++) {
        r = (i >> 8) & 0xf;
        r = r << 4 | r;
        g = (i >> 4) & 0xf;
        g = g << 4 | g;
        b = i & 0xf;
        b = b << 4 | b;
        for (j = best = 0, bestDist = -1; j <= (*ctab)->ctSize; j++) {
            qr = (*ctab)->ctTable[j].rgb.red >> 8;
            qg = (*ctab)->ctTable[j].rgb.green >> 8;
            qb = (*ctab)->ctTable[j].rgb.blue >> 8;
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

#if NOVA_VER <= 10006
#line 678
void _DT_MacCTabPrepareKeyColor(CTabHandle ctab, unsigned char index)
{
#else
unsigned char _DT_MacCTabPrepareKeyColor(CTabHandle ctab, unsigned char index)
{
    unsigned char changed;
#endif
    int32_t err;
    ULong n;
    RGBColor *rgb;
    RGBColor *other;
    ULong attempt;
    ULong j;
    unsigned char same;

#if NOVA_VER > 10006
    changed = 0;
#endif
    err = 0;
    ASSERT(ctab != 0);

    ASSERT((*ctab)->ctSize >= 1 && (*ctab)->ctSize < 256);

    ASSERT(index <= (*ctab)->ctSize);


    ASSERT_STATE(gDT_Open);
    rgb = &(*ctab)->ctTable[index].rgb;
    attempt = 0;
    same = 1;
    n = (*ctab)->ctSize;
    while (same) {
        for (j = 0, same = 0; !same && j < n; j++) {
            if (j != index) {
                other = &(*ctab)->ctTable[j].rgb;
                same = AsByte(other->red == rgb->red && other->green == rgb->green
                              && other->blue == rgb->blue);
            }
        }
        if (same) {
#if NOVA_VER > 10006
            changed = 1;
#endif
            switch (attempt % 3) {
            case 0:
                rgb->red ^= attempt / 3;
                break;
            case 1:
                rgb->green ^= attempt / 3;
                break;
            case 2:
                rgb->blue ^= attempt / 3;
                break;
            }
        }
        attempt++;
    }
#if NOVA_VER > 10006
    if (changed)
        CTabChanged(ctab);
    return changed;
#endif
}

GDHandle _DT_MacWindowToScreen(WindowRef window)
{
    GDHandle device;
    Rect box;
    int32_t err;
    GrafPtr old;
#if !TARGET_API_MAC_CARBON
    WindowPeek peek = (WindowPeek)window;
#endif

    err = 0;
#if TARGET_API_MAC_CARBON
    GetPort(&old);
    SetPortWindowPort(window);
    GetWindowPortBounds(window, &box);
    LocalToGlobal((Point *)&box.top);
    LocalToGlobal((Point *)&box.bottom);
    device = GetMaxDevice(&box);
    SetPort(old);
#else
    if (peek->visible && peek->contRgn != 0 && !EmptyRgn(peek->contRgn)) {
        box = (*peek->contRgn)->rgnBBox;
        device = GetMaxDevice(&box);
    } else {
        GetPort(&old);
        SetPort(window);
        box = window->portRect;
        LocalToGlobal((Point *)&box.top);
        LocalToGlobal((Point *)&box.bottom);
        device = GetMaxDevice(&box);
        SetPort(old);
    }
#endif
    if (device == 0) {
        SetRect(&box, -kRegionLimit, -kRegionLimit, kRegionLimit, kRegionLimit);
        device = GetMaxDevice(&box);
    }
    return device;
}

#line 816
AT_FUNC ITImage *DT_SurfaceCreateLikeScreen(GDHandle device, const ITRect *area)
{
    ITImage *image = 0;
    int32_t err = 0;
    ITPort *port = 0;
    ITPixels *pixels = 0;
    GDHandle gdevice = device;
    GWorldPtr world = 0;
    ULong depth;
    Rect box;

    ASSERT(device != 0);


    ASSERT_STATE(gDT_Open);



    THROW_IF((image = _DT_SurfaceCreate(&port, 0, &pixels)) == 0, kATErrNoMemory);
    ASSERT_STATE(pixels != 0);
    ASSERT_STATE(port != 0);
    depth = (*(*gdevice)->gdPMap)->pixelSize;
    if (area != 0)
        CopyDT_2SysRect(&box, area);
    else
        box = (*gdevice)->gdRect;
    err = NewGWorld(&world, depth, &box, 0, gdevice, (gInTempMem ? useTempMem : 0) | noNewDevice);
    if (err == 0) {
        err = QDError();
        if (err == 0 && (world == 0 || GetGWorldPixMap(world) == 0
                         || GetPixBaseAddr(GetGWorldPixMap(world)) == 0))
            err = memFullErr;
    }
#line 846
    THROW_ERR_AS(err, kATErrNoMemory);
#if NOVA_VER <= 10008
    AllowPurgePixels(GetGWorldPixMap(world));
    pixels->bytesPerPixel = _DT_ImageCalcFormat(depth, &pixels->formatFlag, pixels->bits,
                                                pixels->shift, pixels->mask, pixels->scale);
    pixels->depth = depth;
    pixels->flags = (area ? 0 : kPixelsWholeWindow) | (gInTempMem ? kPixelsTempMem : 0);
    if ((*gdevice)->gdType == fixedType)
        pixels->flags |= kPixelsFixedTable;
#if TARGET_API_MAC_CARBON
    CopySys2DT_Rect(&pixels->bounds, GetPortBounds(world, &box));
#else
    CopySys2DT_Rect(&pixels->bounds, &world->portRect);
#endif
    pixels->locks = 0;
    pixels->device = gdevice;
    pixels->window = 0;
    pixels->drawDC = world;
    pixels->dib = GetGWorldPixMap(world);
#if TARGET_API_MAC_CARBON
    pixels->rowBytes = GetPixRowBytes(pixels->dib);
#else
    pixels->rowBytes = (*pixels->dib)->rowBytes & kRowBytesMask;
#endif
    pixels->baseAddr = 0;
    world = 0;
    if (pixels->depth > 8) {
        pixels->palette.count = 0;
    } else {
        _DT_MacCTabToPalette(&pixels->palette, (*pixels->dib)->pmTable, 1);
        _DT_MacCTabToInverse(pixels->inverse, (*pixels->dib)->pmTable);
    }
    pixels->ctSeed = (*(*pixels->dib)->pmTable)->ctSeed;
    pixels->key = _DT_ImageCalcStamp(pixels);
#else
    THROW_ERR(_DT_SurfaceRefresh(image, world, gdevice, 0, (area ? 0 : kPixelsWholeWindow) | (gInTempMem ? kPixelsTempMem : 0),
                                 kDeviceDrawMethod));
    world = 0;




#endif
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
    if (world != 0)
        DisposeGWorld(world);
    return pixels ? pixels->link.owner2 : 0;
}

AT_FUNC ITImage *DT_SurfaceCreateFromWindow(DTSysWindow window)
{
    return DT_SurfaceCreateLikeWindow(window, 0);
}

#line 921
AT_FUNC ITImage *DT_SurfaceCreateLikeWindow(WindowRef window, const ITRect *area)
{
    ITImage *image = 0;
    ITPort *port = 0;
    ITPixels *pixels = 0;
    int32_t err = 0;
    ULong drawMethod = gDrawMethod;
    WindowRef win = window;
    GWorldPtr world = 0;
    GDHandle device = 0;
    ULong depth;
    Rect box;

    ASSERT(window != 0);


    ASSERT_STATE(gDT_Open);



    THROW_IF((image = _DT_SurfaceCreate(&port, 0, &pixels)) == 0, kATErrNoMemory);
    ASSERT_STATE(pixels != 0);
    ASSERT_STATE(port != 0);
#if TARGET_API_MAC_CARBON
    if (drawMethod == kDrawWindow && !QDIsPortBuffered(GetWindowPort(win)))
        drawMethod = kDrawOffscreen;




#endif
    device = _DT_MacWindowToScreen(win);
    ASSERT_STATE(device != 0);
    depth = (*(*device)->gdPMap)->pixelSize >= 8 ? (*(*device)->gdPMap)->pixelSize : 0;
    if (area != 0)
        CopyDT_2SysRect(&box, area);
    else
#if TARGET_API_MAC_CARBON
        GetWindowPortBounds(win, &box);
#if NOVA_VER <= 10008
    if (drawMethod != kDrawWindow)
#else
    if (drawMethod == kDrawWindow) {
        world = GetWindowPort(win);
    } else
#endif
#else
        box = win->portRect;
#endif
    {
#if NOVA_VER <= 10008
        err = NewGWorld(&world, depth, &box, depth < 16 ? (*(*device)->gdPMap)->pmTable : 0, 0,
                        gInTempMem ? useTempMem : 0);
#else
        err = NewGWorld(&world, depth, &box, 0, device, (gInTempMem ? useTempMem : 0) | noNewDevice);
#endif
        if (err == 0) {
            err = QDError();
            if (err == 0 && (world == 0 || GetGWorldPixMap(world) == 0
                             || GetPixBaseAddr(GetGWorldPixMap(world)) == 0))
                err = memFullErr;
        }
#line 974
        THROW_ERR_AS(err, kATErrNoMemory);
#if NOVA_VER <= 10008
        AllowPurgePixels(GetGWorldPixMap(world));
#endif
    }
#if NOVA_VER <= 10008
    pixels->bytesPerPixel = _DT_ImageCalcFormat(depth, &pixels->formatFlag, pixels->bits,
                                                pixels->shift, pixels->mask, pixels->scale);
    pixels->depth = depth;
    pixels->flags |= (area ? 0 : kPixelsWholeWindow) | (gInTempMem ? kPixelsTempMem : 0);
    CopySys2DT_Rect(&pixels->bounds, &box);
    pixels->locks = 0;
    pixels->device = device;
    pixels->window = win;
#if TARGET_API_MAC_CARBON
    if (drawMethod == kDrawWindow) {



        THROW_IF((pixels->drawDC = GetWindowPort(pixels->window)) == 0, kDTErrInternal);

        THROW_IF((pixels->dib = GetPortPixMap(pixels->drawDC)) == 0, kDTErrInternal);
    } else
#endif
    {
        pixels->drawDC = world;


        THROW_IF((pixels->dib = GetGWorldPixMap(world)) == 0, kDTErrInternal);
    }
#if TARGET_API_MAC_CARBON
    pixels->rowBytes = GetPixRowBytes(pixels->dib);
#else
    pixels->rowBytes = (*pixels->dib)->rowBytes & kRowBytesMask;
#endif
    pixels->baseAddr = 0;
    world = 0;
#if TARGET_API_MAC_CARBON
    if (drawMethod == kDrawScreen)
        AtomicMaskApply(&pixels->flags, kPixelsOnScreenBit);
#endif
    if (pixels->depth > 8) {
        pixels->palette.count = 0;
    } else {
        _DT_MacCTabToPalette(&pixels->palette, (*pixels->dib)->pmTable, 1);
        _DT_MacCTabToInverse(pixels->inverse, (*pixels->dib)->pmTable);
    }
    pixels->ctSeed = (*(*pixels->dib)->pmTable)->ctSeed;
    pixels->key = _DT_ImageCalcStamp(pixels);
    pixels->drawMethod = drawMethod;
#else
    THROW_ERR(_DT_SurfaceRefresh(image, world, device, win, (area ? 0 : kPixelsWholeWindow) | (gInTempMem ? kPixelsTempMem : 0), drawMethod));
    world = 0;



#endif
    THROW_ERR(_DT_ContextCreate(port, 0, pixels->drawDC, 0));
done:
    if (world != 0)
        DisposeGWorld(world);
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
    return pixels ? pixels->link.owner2 : 0;
}

#if NOVA_VER > 10008
int32_t _DT_SurfaceRefresh(ITImage *image, GWorldPtr world, GDHandle device, WindowRef window, ULong flags,
                           ULong drawMethod)
{
    ITPixels *pixels;
    int32_t err;
    unsigned short depth;
    Rect box;

    pixels = image->pixels;
    err = 0;
    depth = (*(*device)->gdPMap)->pixelSize;
#if TARGET_API_MAC_CARBON
    GetPortBounds(world, &box);
#else
    box = world->portRect;
#endif
    pixels->bytesPerPixel = _DT_ImageCalcFormat(depth, &pixels->formatFlag, pixels->bits,
                                                pixels->shift, pixels->mask, pixels->scale);
    pixels->depth = depth;
    pixels->flags = flags;
    if ((*device)->gdType == fixedType)
        pixels->flags |= kPixelsFixedTable;
    else
        pixels->flags &= ~kPixelsFixedTable;
    CopySys2DT_Rect(&pixels->bounds, &box);
    pixels->locks = 0;
    pixels->device = device;
    pixels->window = window;
#if TARGET_API_MAC_CARBON
    if (drawMethod == kDrawWindow) {
        THROW_IF((pixels->drawDC = GetWindowPort(pixels->window)) == 0, kDTErrInternal);
        THROW_IF((pixels->dib = GetPortPixMap(pixels->drawDC)) == 0, kDTErrInternal);
    } else {
        pixels->drawDC = world;
        THROW_IF((pixels->dib = GetGWorldPixMap(world)) == 0, kDTErrInternal);
    }
    pixels->rowBytes = GetPixRowBytes(pixels->dib);
    pixels->baseAddr = 0;
    if (drawMethod == kDrawScreen)
        AtomicMaskApply(&pixels->flags, kPixelsOnScreenBit);
    else
        AtomicMaskClear(&pixels->flags, kPixelsOnScreenBit);
#else
    pixels->drawDC = world;
    THROW_IF((pixels->dib = GetGWorldPixMap(world)) == 0, kDTErrInternal);
    pixels->rowBytes = (*pixels->dib)->rowBytes & kRowBytesMask;
    pixels->baseAddr = 0;
#endif
    if (pixels->depth > 8) {
        pixels->palette.count = 0;
    } else {
        _DT_MacCTabToPalette(&pixels->palette, (*pixels->dib)->pmTable, 1);
        _DT_MacCTabToInverse(pixels->inverse, (*pixels->dib)->pmTable);
    }
    pixels->ctSeed = (*(*pixels->dib)->pmTable)->ctSeed;
    pixels->key = _DT_ImageCalcStamp(pixels);
    pixels->drawMethod = drawMethod;
done:
    return err;
}
#endif

AT_FUNC void DT_SurfaceDispose(ITImage *image)
{
    _DT_SurfaceDispose(image, 0, 0, 0);
}

AT_FUNC int32_t DT_SurfaceBlitRects(ITImage *image, ULong count, const ITRect *rects)
{
    return DT_SurfaceCopyRects(image, count, rects, rects);
}

#if TARGET_API_MAC_CARBON
#line 1153
AT_FUNC int32_t DT_SurfaceCopyRects(ITImage *image, ULong count, const ITRect *src, const ITRect *dst)
{
    ITPort *context = _DT_SurfaceGetContext(image);
    ITPixels *pixels = _DT_SurfaceGetImage(image);
    int32_t err = 0;
    unsigned char locked = 0;
    CGrafPtr oldWorld;
    CGrafPtr port;
    GDHandle oldDevice;
    GDHandle device;
    Rect from;
    Rect to;
    RGBColor oldFore;
    RGBColor black = { 0, 0, 0 }; /* these two are unused */
    RGBColor oldBack;
    RGBColor white = { 0xffff, 0xffff, 0xffff };
    RgnHandle one = NewRgn();
    RgnHandle all = one ? NewRgn() : 0;
    PixMapHandle screen = 0;

    ASSERT(context != 0);
    ASSERT(pixels != 0);

    ASSERT(count == 0 || (src != 0 && dst != 0));


    ASSERT_STATE(gDT_Open);

    ASSERT_STATE(pixels->flags & kPixelsWholeWindow);



    ASSERT_STATE_TEXT(pixels->drawMethod != kDrawWindow || src == dst, "Cannot CopyRects() from a window buffer");




    if (AtomicMaskTest(&pixels->flags, kPixelsOnScreenBit))
        THROW_IF((screen = NewPixMap()) == 0, kATErrNoMemory);
    if (count != 0) {

#if NOVA_VER <= 10006
        THROW_ERR(DT_ImageLock(image->pixelsSelf, 0, 0, 0));
        locked = 1;
        port = GetWindowPort(pixels->window);
        device = pixels->device ? pixels->device : GetMainDevice();
        GetGWorld(&oldWorld, &oldDevice);
        SetGWorld(port, device);
        GetForeColor(&oldFore);
        ForeColor(blackColor);
        GetBackColor(&oldBack);
        BackColor(whiteColor);
#else
        port = GetWindowPort(pixels->window);
        device = pixels->device ? pixels->device : GetMainDevice();
        if (pixels->drawMethod != kDrawWindow) {
            THROW_ERR(DT_ImageLock(image->pixelsSelf, 0, 0, 0));
            locked = 1;
            GetGWorld(&oldWorld, &oldDevice);
            SetGWorld(port, device);
            GetForeColor(&oldFore);
            ForeColor(blackColor);
            GetBackColor(&oldBack);
            BackColor(whiteColor);
        }
#endif
        while (count--) {
#line 1213
            ASSERT_TEXT(src->right - src->left == dst->right - dst->left, kATErrBadParameter,
                        "Copied rects must be same size");
            ASSERT_TEXT(src->bottom - src->top == dst->bottom - dst->top, kATErrBadParameter,
                        "Copied rects must be same size");
            CopyDT_2SysRect(&from, src++);
            CopyDT_2SysRect(&to, dst++);
            if (screen != 0) {
                LocalToGlobal((Point *)&to.top);
                LocalToGlobal((Point *)&to.bottom);
            } else if (all != 0) {
                RectRgn(one, &to);
                UnionRgn(one, all, all);
            }
            if (pixels->drawMethod != kDrawWindow)
                CopyBits((BitMap *)*pixels->dib, screen ? (BitMap *)*screen
                         : GetPortBitMapForCopyBits(port), &from, &to, srcCopy, 0);
        }
#if NOVA_VER > 10006
        if (pixels->drawMethod != kDrawWindow)
#endif
        {
            RGBForeColor(&oldFore);
            RGBBackColor(&oldBack);
            SetGWorld(oldWorld, oldDevice);
        }
        if (screen == 0 && QDIsPortBuffered(port)) {
#if NOVA_VER > 10008
            QDGetDirtyRegion(port, one);
            UnionRgn(one, all, all);
#endif
#if NOVA_VER <= 10006
            QDFlushPortBuffer(port, all);
#else
            QDSetDirtyRegion(port, all);
            QDFlushPortBuffer(port, 0);
#endif
        }
    }
done:
    if (screen != 0)
        DisposePixMap(screen);
    if (one != 0)
        DisposeRgn(one);
    if (all != 0)
        DisposeRgn(all);
    if (locked)
        DT_ImageUnlock(image->pixelsSelf, 0);
    return err;
}
#else
AT_FUNC int32_t DT_SurfaceCopyRects(ITImage *image, ULong count, const ITRect *src, const ITRect *dst)
{
    ITPort *context;
    ITPixels *pixels;
    int32_t err;
    unsigned char locked;
    CGrafPtr port;
    GDHandle device;
    CGrafPtr wmgr;
    CGrafPtr oldWorld;
    GDHandle oldDevice;
    Rect from;
    Rect to;
    RGBColor oldFore;
    RGBColor oldBack;

    context = _DT_SurfaceGetContext(image);
    pixels = _DT_SurfaceGetImage(image);
    err = 0;
    locked = 0;
    ASSERT(context != 0);
    ASSERT(pixels != 0);
    ASSERT(count == 0 || (src != 0 && dst != 0));
    ASSERT_STATE(gDT_Open);
    ASSERT_STATE(pixels->flags & kPixelsWholeWindow);
    ASSERT_STATE_TEXT(pixels->drawMethod != kDrawWindow || src == dst, "Cannot CopyRects() from a window buffer");
    if (count != 0) {
#if NOVA_VER <= 10006
        THROW_ERR(DT_ImageLock(image->pixelsSelf, 0, 0, 0));
        locked = 1;
        GetCWMgrPort(&wmgr);
        port = pixels->window ? (CGrafPtr)pixels->window : wmgr;
        device = pixels->device ? pixels->device : GetMainDevice();
#else
        GetCWMgrPort(&wmgr);
        port = pixels->window ? (CGrafPtr)pixels->window : wmgr;
        device = pixels->device ? pixels->device : GetMainDevice();
        THROW_ERR(DT_ImageLock(image->pixelsSelf, 0, 0, 0));
        locked = 1;
#endif
        GetGWorld(&oldWorld, &oldDevice);
        SetGWorld(port, device);
        GetForeColor(&oldFore);
        ForeColor(blackColor);
        GetBackColor(&oldBack);
        BackColor(whiteColor);
        while (count--) {
            ASSERT_TEXT(src->right - src->left == dst->right - dst->left, kATErrBadParameter,
                        "Copied rects must be same size");
            ASSERT_TEXT(src->bottom - src->top == dst->bottom - dst->top, kATErrBadParameter,
                        "Copied rects must be same size");
            CopyDT_2SysRect(&from, src++);
            CopyDT_2SysRect(&to, dst++);
            CopyBits((BitMap *)*pixels->dib, (BitMap *)*port->portPixMap, &from, &to, srcCopy, 0);
        }
        RGBForeColor(&oldFore);
        RGBBackColor(&oldBack);
        SetGWorld(oldWorld, oldDevice);
    }
done:
    if (locked)
        DT_ImageUnlock(image->pixelsSelf, 0);
    return err;
}
#endif

#line 1291
AT_FUNC ITImage *DT_ImageCreate(ITRect *bounds, ULong format, const ITPalette *palette)
{
    ITImage *image;
    ITPixels *pixels;
    int32_t err;
    Handle unread;
    CTabHandle ctab;
    ULong i;
    Rect clamped;

    image = 0;
    pixels = 0;
    err = 0;
    unread = 0;
    ctab = 0;
    ASSERT(bounds != 0);

    ASSERT(format >= 8);



    ASSERT_STATE(format != 8 || palette != 0 || palette->count >= 2); /* BUG: counts no palette */

    ASSERT_STATE(bounds->left < bounds->right && bounds->top < bounds->bottom);


    ASSERT_STATE(palette != &gDT_AlphaPalette || format == 8);
    if (format == 8 && palette == 0)
        palette = &gDT_DefaultPalette;




    THROW_IF((image = _DT_SurfaceCreate(0, 0, &pixels)) == 0, kATErrNoMemory);
    ASSERT_STATE(pixels != 0);
    pixels->bytesPerPixel = _DT_ImageCalcFormat(format, &pixels->formatFlag, pixels->bits,
                                                pixels->shift, pixels->mask, pixels->scale);
    pixels->depth = pixels->bytesPerPixel << 3;
    pixels->flags = gInTempMem ? kPixelsTempMem : 0;
    pixels->bounds = *bounds;
    pixels->locks = 0;
    if (format == 8) {
#line 1339
        THROW_IF_AS((ctab = (CTabHandle)NewHandle(sizeof(ColorTable) + 255 * sizeof(ColorSpec))) == 0, MemError(), kATErrNoMemory);
        _DT_PaletteToMacCTab(ctab, palette);
    }
    CopyDT_2SysRect(&clamped, bounds);



    THROW_IF((pixels->dib = DT_CreateMacPixMap(&clamped, pixels->depth, ctab, gInTempMem)) == 0, kATErrNoMemory);
#if TARGET_API_MAC_CARBON
    pixels->rowBytes = GetPixRowBytes(pixels->dib);
#else
    pixels->rowBytes = (*pixels->dib)->rowBytes & kRowBytesMask;
#endif
    pixels->baseAddr = 0;
    ctab = 0;
    if (pixels->depth > 8) {
        pixels->palette.count = 0;
    } else {
        _DT_MacCTabToPalette(&pixels->palette, (*pixels->dib)->pmTable, 1);
        _DT_MacCTabToInverse(pixels->inverse, (*pixels->dib)->pmTable);
        if (palette != 0) {
            for (i = 0; i < pixels->palette.count; i++)
                pixels->palette.entry[i].alpha = palette->entry[i].alpha;
        }
    }
    pixels->ctSeed = (*(*pixels->dib)->pmTable)->ctSeed;
    pixels->key = palette == &gDT_AlphaPalette ? kPixelsKey : _DT_ImageCalcStamp(pixels);
done:
    if (ctab != 0)
        DisposeHandle((Handle)ctab);
    if (err != 0 && pixels != 0) {
        _DT_SurfaceDispose(image, 0, 0, 0);
        image = 0;
        pixels = 0;
    }
    return pixels ? pixels->link.self : 0;
}

AT_FUNC void DT_ImageDispose(ITImage *image)
{
    _DT_SurfaceDispose(image, 0, 0, 1);
}

#line 1391
void _DT_ImageDispose(ITPixels *pixels)
{
    int32_t err;

    err = 0;
    ASSERT(pixels != 0);
    if (pixels->drawDC != 0)
        DisposeGWorld(pixels->drawDC);
    else if (pixels->dib != 0)
        DT_DisposeMacPixMap(pixels->dib);
    pixels->device = 0;
    pixels->window = 0;
    pixels->drawDC = 0;
    pixels->dib = 0;
    pixels->baseAddr = 0;
}

#line 1409
AT_FUNC int32_t DT_SurfaceCheck(ITImage *image, unsigned char *rebuilt)
{
    ITPixels *pixels;
    int32_t err;
    unsigned char saved;
    unsigned char stale;
    unsigned char changed;
    ITImage *fresh;
    unsigned char swapped;
    ULong depth;
    Rect box;
    ITRect rect;
    ITPalette palette;
#if TARGET_API_MAC_CARBON
    Rect other;
#endif

    pixels = _DT_SurfaceGetImage(image);
    err = 0;
    saved = gInTempMem;
    stale = 0;
    changed = 0;
    fresh = 0;
    swapped = 0;
    ASSERT(pixels != 0);


    ASSERT_STATE(gDT_Open);

    ASSERT_STATE(pixels->dib != 0);
    if (rebuilt != 0)
        *rebuilt = 0;
#if TARGET_API_MAC_CARBON
    if (pixels->drawMethod == kDrawWindow && pixels->window != 0) {




        THROW_IF((pixels->drawDC = GetWindowPort(pixels->window)) == 0, kDTErrInternal);
        THROW_ERR(LockPortBits(pixels->drawDC));

        THROW_IF((pixels->dib = GetPortPixMap(pixels->drawDC)) == 0, kDTErrInternal);
        pixels->rowBytes = GetPixRowBytes(pixels->dib);
    }
#endif
    CopyDT_2SysRect(&box, &pixels->bounds);
    if (pixels->window != 0) {
#if TARGET_API_MAC_CARBON
#if NOVA_VER > 10006
        if ((pixels->flags & kPixelsWholeWindow) != 0 && pixels->drawMethod != kDrawWindow
            && !EqualRect(&box, &(*pixels->dib)->bounds))
            changed = 1;
#endif
        if ((pixels->flags & kPixelsWholeWindow) != 0 &&
            (
#if NOVA_VER <= 10006
             !EqualRect(&box, &(*pixels->dib)->bounds) ||
#endif
             !EqualRect(&box, GetPortBounds(pixels->drawDC, &other)) ||
             !EqualRect(&box, GetWindowPortBounds(pixels->window, &other))))
            changed = 1;
        CopySys2DT_Rect(&rect, GetWindowPortBounds(pixels->window, &other));
#else
#if NOVA_VER > 10006
        if ((pixels->flags & kPixelsWholeWindow) != 0 && !EqualRect(&box, &(*pixels->dib)->bounds))
            changed = 1;
#endif
        if ((pixels->flags & kPixelsWholeWindow) != 0 &&
            (
#if NOVA_VER <= 10006
             !EqualRect(&box, &(*pixels->dib)->bounds) ||
#endif
             !EqualRect(&box, &((GWorldPtr)pixels->drawDC)->portRect) ||
             !EqualRect(&box, &((CGrafPtr)pixels->window)->portRect)))
            changed = 1;
        CopySys2DT_Rect(&rect, &((CGrafPtr)pixels->window)->portRect);
#endif
        if (pixels->depth != (*pixels->dib)->pixelSize ||
            pixels->device != _DT_MacWindowToScreen(pixels->window) ||
            pixels->ctSeed != (*(*pixels->dib)->pmTable)->ctSeed)
            stale = 1;
        depth = (*pixels->dib)->pixelSize;
    } else if (pixels->device != 0) {
        if ((pixels->flags & kPixelsWholeWindow) != 0 &&
            (!EqualRect(&box, &(*pixels->dib)->bounds) || !EqualRect(&box, &(*pixels->device)->gdRect)))
            changed = 1;
        CopySys2DT_Rect(&rect, &(*pixels->device)->gdRect);
        if (pixels->depth != (*pixels->dib)->pixelSize || pixels->ctSeed != (*(*pixels->dib)->pmTable)->ctSeed)
            stale = 1;
        depth = (*pixels->dib)->pixelSize;
    } else {
        if (!EqualRect(&box, &(*pixels->dib)->bounds))
            changed = 1;
        CopySys2DT_Rect(&rect, &(*pixels->dib)->bounds);
        if (pixels->depth != (*pixels->dib)->pixelSize || pixels->ctSeed != (*(*pixels->dib)->pmTable)->ctSeed)
            stale = 1;
        depth = (*pixels->dib)->pixelSize;
    }
    if (changed || stale) {
#line 1514
        TRACE_MSG("Draw_Tool rebuilding surface back buffer");
#if TARGET_API_MAC_CARBON
        if (pixels->drawMethod == kDrawWindow && pixels->window != 0) {
            pixels->device = _DT_MacWindowToScreen(pixels->window);
            pixels->bytesPerPixel = _DT_ImageCalcFormat(depth, &pixels->formatFlag, pixels->bits,
                                                        pixels->shift, pixels->mask, pixels->scale);
            pixels->rowBytes = GetPixRowBytes(pixels->dib);
#if NOVA_VER > 10006
            pixels->bounds = rect;
#endif
            pixels->depth = depth;
#if NOVA_VER > 10008 /* BUG: 1.0.8 keeps the old palette and stamp */
            if (pixels->depth > 8) {
                pixels->palette.count = 0;
            } else {
                _DT_MacCTabToPalette(&pixels->palette, (*pixels->dib)->pmTable, 1);
                _DT_MacCTabToInverse(pixels->inverse, (*pixels->dib)->pmTable);
            }
            pixels->ctSeed = (*(*pixels->dib)->pmTable)->ctSeed;
            pixels->key = _DT_ImageCalcStamp(pixels);
#endif
        } else
#endif
        if (pixels->window != 0) {
#line 1531
            THROW_IF((fresh = DT_SurfaceCreateLikeWindow(pixels->window, (pixels->flags & kPixelsWholeWindow) != 0 ? 0 : &pixels->bounds)) == 0, kATErrNoMemory);
        } else if (pixels->device != 0) {


            THROW_IF((fresh = DT_SurfaceCreateLikeScreen(pixels->device, (pixels->flags & kPixelsWholeWindow) != 0 ? 0 : &pixels->bounds)) == 0, kATErrNoMemory);
        } else {
            palette.count = 0;
            if (depth == 8)
                _DT_MacCTabToPalette(&palette, (*pixels->dib)->pmTable, 1);
            gInTempMem = pixels->flags & kPixelsTempMem; /* BUG: the flag is bit 31, the byte gets 0 */
#line 1549
            THROW_IF((fresh = DT_ImageCreate(&rect, depth, &palette)) == 0, kATErrNoMemory);
            swapped = 1;
        }
        if (fresh != 0) {
            if (swapped)
                _DT_ImageReplace(image->pixelsSelf, fresh->pixelsSelf);
            else
                _DT_SurfaceReplace(image, fresh);
        }
    }
done:
#if TARGET_API_MAC_CARBON
    if (pixels->drawMethod == kDrawWindow && pixels->window != 0) {
#line 1568
        TRACE_IF((pixels->drawDC = GetWindowPort(pixels->window)) == 0, kDTErrInternal);
        TRACE_ERR(UnlockPortBits(pixels->drawDC));

        TRACE_IF((pixels->dib = GetPortPixMap(pixels->drawDC)) == 0, kDTErrInternal);
#if NOVA_VER > 10006
        CopySys2DT_Rect(&pixels->bounds, GetWindowPortBounds(pixels->window, &other));
#endif
        pixels->rowBytes = GetPixRowBytes(pixels->dib);
    }
#endif
    if (fresh != 0)
        _DT_SurfaceDispose(fresh, 0, 0, swapped);
    if (rebuilt != 0)
        *rebuilt = changed || stale;
    gInTempMem = saved;
    return err;
}

#line 1559
int32_t _DT_ImageLock(ITImage *image, void *other, unsigned char *rebuilt)
{
    ITPixels *pixels;
    ITPixels *otherPixels;
    int32_t err;
#if TARGET_API_MAC_CARBON && NOVA_VER > 10006
    PixMapPtr map;
#endif
#if NOVA_VER <= 10008
    GWorldFlags flags;
#else
    ITPort *port;
    WindowRef window;
    GDHandle device;
    WindowRef otherWindow;
    GDHandle otherDevice;
    GWorldPtr world;
    GWorldPtr otherWorld;
    GWorldFlags flags;
    GWorldFlags otherFlags;
#endif
#if TARGET_API_MAC_CARBON
    Rect bits;
#endif
#if NOVA_VER > 10008
    Rect box;
    Rect otherBox;
    unsigned char changed;
#endif
#if TARGET_API_MAC_CARBON && NOVA_VER > 10006
    char *base;
#endif

    pixels = _DT_ImageGetImage(image);
    otherPixels = _DT_ImageGetAlpha(other);
    err = 0;
#if NOVA_VER <= 10008
    flags = 0;
#endif
    ASSERT(pixels != 0);


    ASSERT_STATE(gDT_Open);

    ASSERT_STATE(pixels->dib != 0);
    if (rebuilt != 0)
        *rebuilt = 0;
#if NOVA_VER > 10008
    changed = 0;
#endif
    if (pixels->locks == 0) {
#if NOVA_VER <= 10008
        THROW_ERR(DT_SurfaceCheck(image, rebuilt));
#else
        THROW_ERR(DT_SurfaceCheck(image, &changed));
        if (changed)
            *rebuilt = 1; /* BUG: rebuilt may be 0 */
#endif
#if TARGET_API_MAC_CARBON
        if (pixels->drawMethod == kDrawScreen && pixels->window != 0) {
            unsigned char visible = 1;

            if (visible && !AtomicMaskApply(&pixels->flags, kPixelsOnScreenBit))
#line 1618
                TRACE_MSG("Window is not obscured: blitting to the screen");

            else if (!visible && AtomicMaskClear(&pixels->flags, kPixelsOnScreenBit))
                TRACE_MSG("Window is obscured: blitting to the backbuffer");
        }
        if (pixels->drawMethod == kDrawWindow && pixels->window != 0) {



            THROW_IF((pixels->drawDC = GetWindowPort(pixels->window)) == 0, kDTErrInternal);
            THROW_ERR(LockPortBits(pixels->drawDC));

            THROW_IF((pixels->dib = GetPortPixMap(pixels->drawDC)) == 0, kDTErrInternal);
            pixels->rowBytes = GetPixRowBytes(pixels->dib);
        } else
#endif
#if NOVA_VER <= 10008 /* lost pixels are allocated again, the port and its setup kept */
        if (!LockPixels(pixels->dib)) {


            ASSERT_STATE(pixels->drawDC != 0);
#if TARGET_API_MAC_CARBON
            flags = UpdateGWorld((GWorldPtr *)&pixels->drawDC, pixels->depth,
                                 GetPortBounds(pixels->drawDC, &bits), 0, 0,
                                 reallocPix | useTempMem);
#else
            flags = UpdateGWorld((GWorldPtr *)&pixels->drawDC, pixels->depth,
                                 &((GWorldPtr)pixels->drawDC)->portRect, 0, 0, reallocPix | useTempMem);


#endif
            THROW_IF_AS(flags & gwFlagErr, flags, kATErrNoMemory);

            THROW_IF(!LockPixels(pixels->dib), kDTErrInternal);
            if (rebuilt != 0)
                *rebuilt = 1;
        }


        if (otherPixels != 0)
            THROW_ERR(DT_SurfaceCheck(other, rebuilt));
        if (otherPixels != 0 && !LockPixels(otherPixels->dib)) {


            ASSERT_STATE(otherPixels->drawDC != 0);
#if TARGET_API_MAC_CARBON
            flags = UpdateGWorld((GWorldPtr *)&otherPixels->drawDC, otherPixels->depth,
                                 GetPortBounds(otherPixels->drawDC, &bits), 0, 0,
                                 reallocPix | useTempMem);
#else
            flags = UpdateGWorld((GWorldPtr *)&otherPixels->drawDC, otherPixels->depth,
                                 &((GWorldPtr)otherPixels->drawDC)->portRect, 0, 0, reallocPix | useTempMem);


#endif
            THROW_IF_AS(flags & gwFlagErr, flags, kATErrNoMemory);

            THROW_IF(!LockPixels(otherPixels->dib), kDTErrInternal);
            if (rebuilt != 0)
                *rebuilt = 1;
        }
#else
        if (changed || !LockPixels(pixels->dib)) {
            window = pixels->window;
            world = pixels->drawDC;
            device = pixels->device;
            GetPixelsState(pixels->dib);
            port = pixels->link.owner->port;
            if (window != 0)
                device = _DT_MacWindowToScreen(window);
            if ((pixels->flags & kPixelsWholeWindow) != 0) {
                if (window != 0)
#if TARGET_API_MAC_CARBON
                    GetWindowPortBounds(window, &box);
#else
                    box = window->portRect;
#endif
                else
                    box = (*device)->gdRect;
            } else {
#if TARGET_API_MAC_CARBON
                GetPortBounds(pixels->drawDC, &box);
#else
                box = ((GWorldPtr)pixels->drawDC)->portRect;
#endif
            }
            _DT_ContextDispose(port);
            flags = UpdateGWorld(&world, 0, &box, 0, device, 0);
            THROW_IF_AS(flags & gwFlagErr, flags, kATErrNoMemory);
            THROW_ERR(_DT_SurfaceRefresh(pixels->link.owner, world, device, window, pixels->flags,
                                         pixels->drawMethod));
            THROW_ERR(_DT_ContextCreate(port, 0, pixels->drawDC, 0));
            THROW_IF(!LockPixels(pixels->dib), kDTErrInternal);
            if (rebuilt != 0)
                *rebuilt = 1;
        }
        changed = 0;
        if (otherPixels != 0) {
            THROW_ERR(DT_SurfaceCheck(other, &changed));
            if (changed)
                *rebuilt = 1; /* BUG: rebuilt may be 0 */
        }
        if (otherPixels != 0 && (changed || !LockPixels(otherPixels->dib))) {
            otherWindow = pixels->window; /* BUG: pixels' own window and GWorld, not otherPixels', so a lost mask is rebuilt on the picture itself */
            otherWorld = pixels->drawDC;
            otherDevice = pixels->device;
            GetPixelsState(otherPixels->dib);
            port = otherPixels->link.owner->port;
            if (otherWindow != 0)
                otherDevice = _DT_MacWindowToScreen(otherWindow);
            if ((otherPixels->flags & kPixelsWholeWindow) != 0) {
                if (otherWindow != 0)
#if TARGET_API_MAC_CARBON
                    GetWindowPortBounds(otherWindow, &otherBox);
#else
                    otherBox = otherWindow->portRect;
#endif
                else
                    otherBox = (*otherDevice)->gdRect;
            } else {
#if TARGET_API_MAC_CARBON
                GetPortBounds(otherPixels->drawDC, &otherBox);
#else
                otherBox = ((GWorldPtr)otherPixels->drawDC)->portRect;
#endif
            }
            _DT_ContextDispose(port);
            otherFlags = UpdateGWorld(&otherWorld, 0, &otherBox, 0, otherDevice, 0);
            THROW_IF_AS(otherFlags & gwFlagErr, otherFlags, kATErrNoMemory);
            THROW_ERR(_DT_SurfaceRefresh(otherPixels->link.owner, otherWorld, otherDevice, otherWindow,
                                         otherPixels->flags, otherPixels->drawMethod));
            THROW_ERR(_DT_ContextCreate(port, 0, otherPixels->drawDC, 0));
            THROW_IF(!LockPixels(otherPixels->dib), kDTErrInternal);
            if (rebuilt != 0)
                *rebuilt = 1;
        }
#endif
#if TARGET_API_MAC_CARBON && NOVA_VER > 10006
        if (pixels->drawMethod == kDrawWindow && pixels->window != 0) {
            GetPortBounds(pixels->drawDC, &bits);
            map = *pixels->dib;
            base = GetPixBaseAddr(pixels->dib);
            pixels->baseAddr = (unsigned char *)base + pixels->rowBytes * (bits.top - map->bounds.top) +
                               pixels->bytesPerPixel * (bits.left - map->bounds.left);
        } else
#endif
        pixels->baseAddr = (unsigned char *)GetPixBaseAddr(pixels->dib);
        AtomicMaskClear(&pixels->flags, kPixelsStaleInverseBit);
        if (otherPixels != 0) {
            otherPixels->baseAddr = (unsigned char *)GetPixBaseAddr(otherPixels->dib);
            AtomicMaskClear(&otherPixels->flags, kPixelsStaleInverseBit);
        }
    }
    AtomicIncrement(&pixels->locks, 1);
    if (otherPixels != 0)
        AtomicIncrement(&otherPixels->locks, 1);
done:
    return err;
}

#line 1705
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
    if (otherPixels != 0 && AtomicIncrement(&otherPixels->locks, -1) == 1) {
        otherPixels->baseAddr = 0;
        AtomicMaskClear(&otherPixels->flags, kPixelsStaleInverseBit);
        UnlockPixels(otherPixels->dib);
    }
    if (AtomicIncrement(&pixels->locks, -1) == 1) {
        pixels->baseAddr = 0;
        AtomicMaskClear(&pixels->flags, kPixelsStaleInverseBit);
#if TARGET_API_MAC_CARBON
        if (pixels->drawMethod == kDrawWindow && pixels->window != 0) {
#line 1747
            TRACE_IF((pixels->drawDC = GetWindowPort(pixels->window)) == 0, kDTErrInternal);
            TRACE_ERR(UnlockPortBits(pixels->drawDC));

            TRACE_IF((pixels->dib = GetPortPixMap(pixels->drawDC)) == 0, kDTErrInternal);
            pixels->rowBytes = GetPixRowBytes(pixels->dib);
        } else
#endif
        UnlockPixels(pixels->dib);
    }
}
