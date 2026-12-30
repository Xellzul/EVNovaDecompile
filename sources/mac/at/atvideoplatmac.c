/* the Monitor Tool's Toolbox layer: the menu bar, colour and gamma tables, the Display Manager */
#include "burgertypes.h"
#if !TARGET_API_MAC_CARBON
#include "atvideomac.h"
#include "aterrors.h"
#include "atfilestr.h"
#if TARGET_CPU_68K
#include <ControlStrip.h>
#endif

static RGBColor gVTBlack;
#define kStateLocked    (1L << 7) /* HGetState's */
static unsigned char sVTStripShown = 1;
static short sVTSavedBarHeight;
static RgnHandle sVTSavedGray;
static unsigned char VT_HasDisplayManager(void);
static int32_t VT_DisplayManagerVersion(void);
static pascal void VT_ModeProc(void *user, DMListIndexType index, DMDisplayModeListEntryPtr info);
#if TARGET_CPU_68K
static DMDisplayModeListIteratorUPP sVTModeUPP = VT_ModeProc;

/* the Display Manager destroys d3 */
#pragma parameter __D0 VT_CallSave
int32_t VT_CallSave(void) = 0x2003;              /* move.l d3, d0 */
#pragma parameter VT_CallRestore(__D0)
void VT_CallRestore(int32_t value) = 0x2600;     /* move.l d0, d3 */
#define VT_StripVisible() SBIsControlStripVisible()
#define VT_StripShow(show) SBShowHideControlStrip(show)
#else
static RoutineDescriptor sVTModeProcRD = BUILD_ROUTINE_DESCRIPTOR(uppDMDisplayModeListIteratorProcInfo,
                                                                           VT_ModeProc);
static DMDisplayModeListIteratorUPP sVTModeUPP = &sVTModeProcRD;
/* 68K code: the first two read and set the caller's d3, the others are ControlStrip.h's
   SBIsControlStripVisible and SBShowHideControlStrip */
static unsigned short kVTSaveCode[12] = { 0x41fa, 0x0010, 0x209f, 0x2003, 0x41fa, 0x0008, 0x2f10, 0x4e75 };
static unsigned short kVTRestoreCode[12] = { 0x41fa, 0x0010, 0x209f, 0x2600, 0x41fa, 0x0008, 0x2f10, 0x4e75 };
static unsigned short kVTStripVisibleCode[12] = { 0x41fa, 0x0012, 0x209f, 0x7000, 0xaaf2, 0x41fa, 0x0008,
    0x2f10, 0x4e75 };
static unsigned short kVTStripShowCode[13] = { 0x41fa, 0x0014, 0x209f, 0x303c, 0x0101, 0xaaf2, 0x41fa, 0x0008,
    0x2f10, 0x4e75 };

int32_t VT_CallSave(void)
{
    return CallUniversalProc((UniversalProcPtr)kVTSaveCode,
                             kRegisterBased | RESULT_SIZE(SIZE_CODE(sizeof(int32_t))));
}

void VT_CallRestore(int32_t value)
{
    CallUniversalProc((UniversalProcPtr)kVTRestoreCode,
                      kRegisterBased | REGISTER_ROUTINE_PARAMETER(1, kRegisterD0, SIZE_CODE(sizeof(int32_t))), value);
}

unsigned char VT_StripVisible(void)
{
    return CallUniversalProc((UniversalProcPtr)kVTStripVisibleCode,
                             kD0DispatchedPascalStackBased | RESULT_SIZE(SIZE_CODE(sizeof(Boolean)))
                                 | DISPATCHED_STACK_ROUTINE_SELECTOR_SIZE(kFourByteCode), 0);
}

void VT_StripShow(unsigned char show)
{
    CallUniversalProc((UniversalProcPtr)kVTStripShowCode,
                      kD0DispatchedPascalStackBased | DISPATCHED_STACK_ROUTINE_SELECTOR_SIZE(kFourByteCode)
                          | DISPATCHED_STACK_ROUTINE_PARAMETER(1, SIZE_CODE(sizeof(Boolean))), 1, show);
}
#endif

int32_t _ShowMenuBar(void)
{
    int32_t err;
    RgnHandle shown;
    RgnHandle bar;
    GrafPtr wmgr;
    RgnHandle gray;
    GrafPtr port;
    RgnHandle clip;
    Rect r;
    int32_t response;
    RGBColor fore;
    RGBColor black;
    EventRecord event;
    WindowPtr front;
    short height;

    err = 0;
    shown = 0;
    bar = 0;
    clip = 0;
    black = gVTBlack;
    height = GetMBarHeight();
    if (height <= 0 && sVTSavedBarHeight > 0) {
        THROW_IF((shown = NewRgn()) == 0, kATErrNoMemory);
        THROW_IF((bar = NewRgn()) == 0, kATErrNoMemory);
        THROW_IF((clip = NewRgn()) == 0, kATErrNoMemory);
        gray = GetGrayRgn();
        GetPort(&port);
        GetWMgrPort(&wmgr);
        LMSetMBarHeight(sVTSavedBarHeight);
        if (sVTSavedGray != 0) {
            r = (*GetMainDevice())->gdRect;
            r.bottom = r.top + sVTSavedBarHeight;
            RectRgn(bar, &r);
            DiffRgn(gray, sVTSavedGray, shown);
            DiffRgn(shown, bar, shown);
            SetPort(wmgr);
            GetClip(clip);
            SetClip(shown);
            GetForeColor(&fore);
            RGBForeColor(&black);
            PaintRgn(shown);
            RGBForeColor(&fore);
            SetClip(clip);
            SetPort(port);
            UnionRgn(shown, bar, shown);
            CopyRgn(sVTSavedGray, gray);
            DisposeRgn(sVTSavedGray);
            sVTSavedGray = 0;
        }
        if ((front = FrontWindow()) != 0) {
            PaintBehind(front, shown);
            CalcVisBehind(front, shown);
        }
        DrawMenuBar();
        SetPort(port);
        sVTSavedBarHeight = 0;
        if (Gestalt(gestaltControlStripAttr, &response) == 0 && (response & (1 << gestaltControlStripExists)) != 0) {
            if (sVTStripShown) {
                if (!VT_StripVisible())
                    VT_StripShow(1);
            }
            sVTStripShown = 1;
        }
        /* the other processes draw what has come free */
        EventAvail(0, &event);
        EventAvail(0, &event);
        EventAvail(0, &event);
        EventAvail(0, &event);
    }
done:
    if (shown != 0)
        DisposeRgn(shown);
    if (bar != 0)
        DisposeRgn(bar);
    if (clip != 0)
        DisposeRgn(clip);
    return err;
}

int32_t _HideMenuBar(void)
{
    int32_t err;
    short height;
    RgnHandle hidden;
    RgnHandle saved;
    RgnHandle gray;
    GDHandle gd;
    GrafPtr port;
    int32_t response;
    EventRecord event;
    WindowPtr front;

    err = 0;
    hidden = 0;
    saved = 0;
    height = GetMBarHeight();
    if (height > 0) {
        THROW_IF((saved = NewRgn()) == 0, kATErrNoMemory);
        THROW_IF((hidden = NewRgn()) == 0, kATErrNoMemory);
        THROW_IF((sVTSavedGray = NewRgn()) == 0, kATErrNoMemory);
        gray = GetGrayRgn();
        GetPort(&port);
        CopyRgn(gray, saved);
        if (Gestalt(gestaltControlStripAttr, &response) == 0 && (response & (1 << gestaltControlStripExists)) != 0) {
            if ((sVTStripShown = VT_StripVisible()) != 0)
                VT_StripShow(0);
        }
        DiffRgn(gray, saved, hidden);
        CopyRgn(gray, sVTSavedGray);
        sVTSavedBarHeight = height;
        LMSetMBarHeight(0);
        for (gd = GetDeviceList(); gd != 0; gd = GetNextDevice(gd)) {
            if (TestDeviceAttribute(gd, screenDevice) && TestDeviceAttribute(gd, screenActive)) {
                RectRgn(saved, &(*gd)->gdRect);
                DiffRgn(saved, gray, saved);
                UnionRgn(saved, hidden, hidden);
            }
        }
        UnionRgn(hidden, gray, gray);
        if ((front = FrontWindow()) != 0) {
            PaintBehind(front, hidden);
            CalcVisBehind(front, hidden);
        }
        SetPort(port);
        /* the other processes draw what has come free */
        EventAvail(0, &event);
        EventAvail(0, &event);
        EventAvail(0, &event);
        EventAvail(0, &event);
    }
done:
    if (saved != 0)
        DisposeRgn(saved);
    if (hidden != 0)
        DisposeRgn(hidden);
    return err;
}

void VT_LockDevices(void)
{
    GDHandle gd;

    for (gd = GetDeviceList(); gd != 0; gd = GetNextDevice(gd)) {
        if (TestDeviceAttribute(gd, screenDevice) && TestDeviceAttribute(gd, screenActive)) {
            if ((HGetState((Handle)gd) & kStateLocked) == 0)
                HLock((Handle)gd);
        }
    }
}

/* the Window Manager's list of open ports, from low memory */
#pragma options align=mac68k
typedef struct PortList {
    short count;
    CGrafPtr port[1];
} PortList;
#pragma options align=reset
#define LMPortList (*(PortList ***)0x0d66)

unsigned char VT_CheckScreens(void)
{
    PortList **list;
    ULong i;
    void *ref;
    GrafPtr port;
    CGrafPtr cport;
    CGrafPtr wmgr;
    PixMapHandle pixMap;
    Ptr addr;
    Ptr base;
    Rect r;
    int32_t err;

    list = LMPortList;
    SLDisable();
    GetCWMgrPort(&wmgr);
    base = GetPixBaseAddr(wmgr->portPixMap);
    for (i = 0; i < (*list)->count; i++) {
        ref = (*list)->port[i];
        cport = (CGrafPtr)ref;
        port = (GrafPtr)ref;
        if (port->device != 0)
            break;
        if (port->portBits.rowBytes & 0x8000) {
            pixMap = cport->portPixMap;
            if (pixMap == 0)
                break;
            if (*pixMap == 0)
                break;
            if (HandleZone((Handle)pixMap) == 0)
                break;
            if ((err = MemError()) != 0)
                break;
            addr = GetPixBaseAddr(cport->portPixMap);
            if ((ULong)addr > (ULong)base)
                break;
        } else {
            if (port->portBits.baseAddr == 0)
                break;
            if ((ULong)port->portBits.baseAddr > (ULong)base)
                break;
        }
        r = port->portRect;
        if (r.left > r.right)
            break;
        if (r.top > r.bottom)
            break;
        if (port->visRgn == 0)
            break;
        if (*port->visRgn == 0)
            break;
        if (HandleZone((Handle)port->visRgn) == 0)
            break;
        if ((err = MemError()) != 0)
            break;
        if (port->clipRgn == 0)
            break;
        if (*port->clipRgn == 0)
            break;
        if (HandleZone((Handle)port->clipRgn) == 0)
            break;
        if ((err = MemError()) != 0)
            break;
    }
    SLEnable();
    return 1; /* BUG: the walk's break is dropped, a bad port still reads as good */
}

VTClut *VT_ClutCopy(VTDevice *device)
{
    VTClut *clut;
    ULong count;
    CTabHandle table;
    ULong i;

    clut = 0;
    if ((*(*device->gd)->gdPMap)->pixelSize <= 8) {
        count = 1 << (*(*device->gd)->gdPMap)->pixelSize;
        if ((clut = MemoryAllocate((count - 1) * sizeof(VTColor) + sizeof(VTClut))) != 0) {
            clut->count = count;
            table = (*(*device->gd)->gdPMap)->pmTable;
            for (i = 0; i < count; i++) {
                clut->entries[i].red = (*table)->ctTable[i].rgb.red << 16;
                clut->entries[i].green = (*table)->ctTable[i].rgb.green << 16;
                clut->entries[i].blue = (*table)->ctTable[i].rgb.blue << 16;
            }
        }
    }
    return clut;
}

int32_t VT_ClutSet(VTDevice *device, VTClut *clut)
{
    GDHandle saved;
    CTabHandle table;
    ULong count;
    ULong i;
    SInt8 state;

    saved = GetGDevice();
    SetGDevice(device->gd);
    table = (*(*device->gd)->gdPMap)->pmTable;
    count = (*table)->ctSize + 1;
    if (clut != 0) {
        for (i = 0; i < count; i++) {
            (*table)->ctTable[i].value = i;
            (*table)->ctTable[i].rgb.red = clut->entries[i].red >> 16;
            (*table)->ctTable[i].rgb.green = clut->entries[i].green >> 16;
            (*table)->ctTable[i].rgb.blue = clut->entries[i].blue >> 16;
        }
    } else {
        RestoreDeviceClut(device->gd);
        goto done;
    }
    state = HGetState((Handle)table);
    HLock((Handle)table);
    SetEntries(-1, count - 1, (*table)->ctTable);
    HSetState((Handle)table, state);
    MakeITable(0, 0, 0);
    (*table)->ctSeed = GetCTSeed();
done:
    if (saved != 0)
        SetGDevice(saved);
    return 0;
}

GammaTblPtr VT_GammaGet(VTDevice *device)
{
    GammaTblPtr copy;
    ULong size;
    ULong data;
    ULong head;
    GammaTblPtr table;
    int32_t err;
    CntrlParam pb;

    table = 0;
    copy = 0;
    MemoryClear(&pb, sizeof(CntrlParam));
    pb.csCode = cscGetGamma;
    pb.ioCRefNum = (*device->gd)->gdRefNum;
    *(GammaTblPtr **)pb.csParam = &table;
    if ((err = PBStatusSync((ParmBlkPtr)&pb)) != 0)
        goto done;
    head = table->gFormulaSize + kGammaHead;
#if NOVA_VER <= 10000 /* BUG: no round-up to whole bytes */
    data = table->gDataCnt * table->gDataWidth / 8;
#else
    data = table->gDataCnt * ((table->gDataWidth + 7) / 8);
#endif
    size = head + table->gChanCnt * data;
    if ((copy = MemoryAllocate(head + data * 3)) == 0)
        goto done;
    MemoryCopy(copy, table, size);
    if (table->gChanCnt == 1 && copy->gChanCnt != 3) {
        copy->gChanCnt = 3;
        MemoryCopy((char *)copy + head + data, (char *)table + head, data);
        MemoryCopy((char *)copy + head + data * 2, (char *)table + head, data);
    }
done:
    return copy;
}

int32_t VT_GammaSet(VTDevice *device, GammaTblPtr table)
{
    int32_t err;
    char state;
    GDHandle saved;
    CTabHandle clut;
    CntrlParam pb;

    err = 0;
    MemoryClear(&pb, sizeof(CntrlParam));
    pb.csCode = cscSetGamma;
    pb.ioCRefNum = (*device->gd)->gdRefNum;
    *(GammaTblPtr **)pb.csParam = &table;
    THROW_ERR_AS(PBControlSync((ParmBlkPtr)&pb), kVTErrUnexpected);
    saved = GetGDevice();
    SetGDevice(device->gd);
    clut = (*(*device->gd)->gdPMap)->pmTable;
    state = HGetState((Handle)clut);
    HLock((Handle)clut);
    SetEntries(0, (*clut)->ctSize, (*clut)->ctTable);
    HSetState((Handle)clut, state);
    SetGDevice(saved);
done:
    return err;
}

GammaTblPtr VT_GammaCopy(VTDevice *device, void *ref)
{
    GammaTblPtr table;
    GammaTblPtr copy;
    ULong size;

    table = ref;
#if NOVA_VER <= 10000 /* BUG: no round-up to whole bytes */
    size = kGammaHead + table->gFormulaSize + table->gChanCnt * table->gDataCnt * table->gDataWidth / 8;
#else
    size = kGammaHead + table->gFormulaSize + ((table->gDataWidth + 7) / 8)
        * (table->gChanCnt * table->gDataCnt);
#endif
    if ((copy = MemoryAllocate(size)) != 0)
        MemoryCopy(copy, table, size);
    return copy;
}

void VT_GammaFree(VTDevice *device, GammaTblPtr table)
{
    MemoryDeallocate(table);
}

void VT_GammaBlend(VTDevice *device, void *outRef, void *fromRef, void *toRef, ULong num, ULong den)
{
    GammaTblPtr from = fromRef;
    GammaTblPtr to = toRef;
    GammaTblPtr out = outRef;
    ULong most;
    int32_t head;
    unsigned char *a;
    unsigned char *b;
    unsigned char *o;
    ULong chan;
    ULong i;
    ULong delta;

    /* presumed: the old Mac programs keep these two reads of `out' and drop what they were compared with */
    ASSERT(from->gFormulaSize == out->gFormulaSize && to->gFormulaSize == out->gFormulaSize);
    ASSERT(from->gDataWidth == out->gDataWidth && to->gDataWidth == out->gDataWidth);
    most = (1 << out->gDataWidth) - 1;
    head = out->gFormulaSize + kGammaHead;
    a = (unsigned char *)from + head;
    b = (unsigned char *)to + head;
    o = (unsigned char *)out + head;
    if (den > most + 1) {
        num = ((most + 1) * num) / den;
        den = most + 1;
    }
    if (out->gDataWidth <= 8 * sizeof(unsigned char)) {
        for (chan = 0; chan < out->gChanCnt; chan++) {
            for (i = 0; i < out->gDataCnt; i++) {
                delta = (*b++ - *a) * num;
                *o++ = *a++ + delta / den;
            }
        }
    } else if (out->gDataWidth <= 8 * sizeof(unsigned short)) {
        for (chan = 0; chan < out->gChanCnt; chan++) {
            for (i = 0; i < out->gDataCnt; i++) {
                delta = (*((unsigned short *)b)++ - *(unsigned short *)a) * num;
                *((unsigned short *)o)++ = *((unsigned short *)a)++ + delta / den;
            }
        }
    } else {
        for (chan = 0; chan < out->gChanCnt; chan++) {
            for (i = 0; i < out->gDataCnt; i++) {
                delta = (*((ULong *)b)++ - *(ULong *)a) * num;
                *((ULong *)o)++ = *((ULong *)a)++ + delta / den;
            }
        }
    }
}

void VT_GammaFill(VTDevice *device, void *ref, const VTColor *color)
{
    GammaTblPtr table = ref;
    unsigned char *o;
    ULong chan;
    ULong i;
    ULong level[3];
    ULong width;
    ULong head;

    head = table->gFormulaSize + kGammaHead;
    o = (unsigned char *)table + head;
    level[0] = color->red;
    level[1] = color->green;
    level[2] = color->blue;
    if ((width = table->gDataWidth) <= 8) {
        for (chan = 0; chan < table->gChanCnt; chan++) {
            for (i = 0; i < table->gDataCnt; i++)
                *o++ = level[chan] >> (32 - table->gDataWidth);
        }
    } else if (width <= 16) {
        for (chan = 0; chan < table->gChanCnt; chan++) {
            for (i = 0; i < table->gDataCnt; i++) {
                *((unsigned short *)o)++ = level[chan] >> (32 - table->gDataWidth);
            }
        }
    } else {
        for (chan = 0; chan < table->gChanCnt; chan++) {
            for (i = 0; i < table->gDataCnt; i++) {
                *((ULong *)o)++ = level[chan] >> (32 - table->gDataWidth);
            }
        }
    }
}

int32_t VT_DeviceModes(VTDevice *device)
{
    int32_t err;
    DMListType list;
    DMListIndexType count;
    ULong i;
    VTModeEntry *entry;
    ULong depth;
    VDResolutionInfoRec resolution;
    CntrlParam pb;

    err = 0;
    list = 0;
    if (VT_HasDisplayManager()) {
        THROW_ERR_AS(DMGetDisplayIDByGDevice(device->gd, &device->displayID, 0), kVTErrUnexpected);
        THROW_ERR_AS(DMNewDisplayModeList(device->displayID, 0, 0, &count, &list), kVTErrUnexpected);
        THROW_IF((device->modes = MemoryAllocate(count * sizeof(VTModeEntry))) == 0, kATErrNoMemory);
        MemoryClear(device->modes, count * sizeof(VTModeEntry));
        device->modeCount = count;
        for (i = 0; i < count; i++)
            THROW_ERR_AS(DMGetIndexedDisplayModeFromList(list, i, 0, sVTModeUPP, device), kVTErrUnexpected);
    } else {
        THROW_IF((device->modes = MemoryAllocate(sizeof(VTModeEntry))) == 0, kATErrNoMemory);
        MemoryClear(device->modes, sizeof(VTModeEntry));
        device->modeCount = 1;
        entry = device->modes;
        entry->width = (*device->gd)->gdRect.right - (*device->gd)->gdRect.left;
        entry->height = (*device->gd)->gdRect.bottom - (*device->gd)->gdRect.top;
        entry->rate = 0;
        entry->displayMode = (*device->gd)->gdMode;
        entry->depthMin = 32;
        entry->depthMax = 1;
        for (depth = 1; depth <= 32; depth *= 2) {
            if (HasDepth(device->gd, depth, 0, 0) != 0) {
                entry->depths |= depth;
                if (entry->depthMin > depth)
                    entry->depthMin = depth;
                if (entry->depthMax < depth)
                    entry->depthMax = depth;
            }
        }
        MemoryClear(&pb, sizeof(CntrlParam));
        pb.csCode = cscGetNextResolution;
        pb.ioCRefNum = (*device->gd)->gdRefNum;
        *(VDResolutionInfoRec **)pb.csParam = &resolution;
        MemoryClear(&resolution, sizeof(VDResolutionInfoRec));
        resolution.csPreviousDisplayModeID = 0;
        TRACE_ERR(PBStatusSync((ParmBlkPtr)&pb));
        entry->rate = err == 0 ? Fix2Long(resolution.csRefreshRate) : 60;
        StringFromNumber(entry->name, entry->width);
        StringAppend(entry->name, " x ");
        StringFromNumber(entry->name + StringGetLength(entry->name), entry->height);
        if (err == 0) {
            StringAppend(entry->name, ", ");
            StringFromNumber(entry->name + StringGetLength(entry->name), entry->rate);
        }
        err = 0;
    }
done:
    if (list != 0)
        DMDisposeList(list);
    if (err != 0 && device->modes != 0) {
        MemoryDeallocate(device->modes);
        device->modes = 0;
        device->modeCount = 0;
    }
    return err;
}

int32_t VT_DMCurrentMode(VTDevice *device, VTMode *mode)
{
    int32_t err;
    ULong i;
    VDSwitchInfoRec info;

    err = 0;
    MemoryClear(mode, sizeof(VTMode));
    mode->index = 0;
    mode->depth = (*(*device->gd)->gdPMap)->pixelSize;
    mode->hasColor = AsByte(TestDeviceAttribute(device->gd, gdDevType));
    if (VT_HasDisplayManager()) {
        THROW_ERR_AS(DMGetDisplayMode(device->gd, &info), kVTErrUnexpected);
        for (i = 0; i < device->modeCount; i++) {
            if (info.csData == (device->modes)[i].displayMode)
                break;
        }
        THROW_IF(i == device->modeCount, kVTErrUnexpected);
        mode->index = i;
    }
done:
    return err;
}

int32_t VT_DMSetMode(VTDevice *device, VTMode *mode)
{
    Handle token;
    ULong depth;
    int32_t err;
    unsigned char color;
    volatile int32_t saved;                      /* the call it spans destroys registers */

    err = 0;
    token = 0;
    if (VT_HasDisplayManager() && (gVTDeviceCount == 1 || VT_DisplayManagerVersion() >= 0x20000UL)) {
        THROW_ERR_AS(DMBeginConfigureDisplays(&token), kVTErrUnexpected);
        if (device->mode.index != mode->index) {
            depth = mode->depth;
            err = DMSetDisplayMode(device->gd, device->modes[mode->index].displayMode, &depth,
                                   (uint32_t)&device->modes[mode->index].info, token);
            if (err == kDMDriverNotDisplayMgrAwareErr)
                err = 0;
            THROW_ERR_AS(err, kVTErrUnexpected);
        } else {
            depth = (*(*device->gd)->gdPMap)->pixelSize;
        }
    } else {
        depth = (*(*device->gd)->gdPMap)->pixelSize;
    }
    color = TestDeviceAttribute(device->gd, gdDevType) ? 1 : 0;
    if (mode->depth != depth || mode->hasColor != color) {
        THROW_ERR_AS(SetDepth(device->gd, mode->depth, mode->hasColor != color ? 1 : 0, mode->hasColor ? 1 : 0),
                     kVTErrUnexpected);
    }
done:
    if (token != 0) {
        saved = VT_CallSave();
        DMEndConfigureDisplays(token);
        VT_CallRestore(saved);
        token = 0;
    }
    return err;
}

static unsigned char VT_HasDisplayManager(void)
{
    unsigned char has;
    int32_t response;

    has = 0;
    if (!Gestalt(gestaltDisplayMgrAttr, &response) && (response & (1 << gestaltDisplayMgrPresent)) != 0
#if !TARGET_CPU_68K
        && DMGetDisplayMode != 0
#endif
        )
        has = 1;
    return has;
}

static int32_t VT_DisplayManagerVersion(void)
{
    int32_t response;

    if (Gestalt(gestaltDisplayMgrVers, &response) != 0)
        response = 0;
    return response;
}

static pascal void VT_ModeProc(void *user, DMListIndexType index, DMDisplayModeListEntryPtr info)
{
    VTDevice *device;
    VTModeEntry *entry;
    ULong flags;
    unsigned char valid; /* unused */
    unsigned char safe;
    ULong i;
    ULong count;
    VPBlockPtr block;
    char cname[256];

    device = user;
    entry = device->modes + index;
    flags = info->displayModeTimingInfo->csTimingFlags;
    valid = AsByte(flags & (1 << kModeValid));
    safe = AsByte(flags & (1 << kModeSafe));
    P2CStringCopy(cname, info->displayModeName);
    StringCopySafe(entry->name, cname, sizeof(entry->name));
    entry->width = info->displayModeResolutionInfo->csHorizontalPixels;
    entry->height = info->displayModeResolutionInfo->csVerticalLines;
    entry->rate = Fix2Long(info->displayModeResolutionInfo->csRefreshRate);
    entry->depthMin = 32;
    entry->depthMax = 1;
    entry->unsafe = safe ? (unsigned char)0 : (unsigned char)1;
    entry->info = *info->displayModeSwitchInfo;
    entry->displayMode = info->displayModeSwitchInfo->csData;
    entry->depthMin = 32;
    entry->depthMax = 1;
    count = info->displayModeDepthBlockInfo->depthBlockCount;
    block = info->displayModeDepthBlockInfo->depthVPBlock->depthVPBlock;
    for (i = 0; i < count; i++) {
        entry->depths |= block[i].vpPixelSize;
        if (entry->depthMin > block[i].vpPixelSize)
            entry->depthMin = block[i].vpPixelSize;
        if (entry->depthMax < block[i].vpPixelSize)
            entry->depthMax = block[i].vpPixelSize;
    }
}

#endif
