// COMPILE: -opt level=2,space -enum min -align 8 -Cpp_exceptions off
// COMPILER: mwccsym2 2.4.7 build 335 + MSL 2001
// COMPILE-WHY: AmbrosiaTools' line for drawing and sound: memset is a call
/* printers: the Mac's Printing Manager and its Carbon sessions, GDI documents on Windows */
#include "burgertypes.h"
#if TARGET_OS_MAC && !TARGET_API_MAC_CARBON
#include "../mac/include/classicprinting.h"
#endif

#include "burgerplat.h"
#include "burger.h"
#include "ambrosia.h"
#if !TARGET_OS_MAC
#include "atfilestr.h"
#include "win32.h"
#endif

#if TARGET_API_MAC_CARBON
/* missing in these Interfaces */
#define kPMCancel 0x80
typedef void *PMPrintSession;
typedef void *PMPrintSettings;
typedef void *PMPageFormat;
typedef struct PMRect {
    double top;
    double left;
    double bottom;
    double right;
} PMRect;

extern OSStatus PMSessionEndPage(PMPrintSession session);
extern OSStatus PMSessionEndDocument(PMPrintSession session);
extern OSStatus PMSessionError(PMPrintSession session);
extern OSStatus PMRelease(void *object);
extern OSStatus PMCreateSession(PMPrintSession *session);
extern OSStatus PMCreatePageFormat(PMPageFormat *format);
extern OSStatus PMSessionDefaultPageFormat(PMPrintSession session, PMPageFormat format);
extern OSStatus PMCreatePrintSettings(PMPrintSettings *settings);
extern OSStatus PMSessionDefaultPrintSettings(PMPrintSession session, PMPrintSettings settings);
extern OSStatus PMSetPageRange(PMPrintSettings settings, UInt32 first, UInt32 last);
extern OSStatus PMSessionPrintDialog(PMPrintSession session, PMPrintSettings settings, PMPageFormat format,
                                     Boolean *accepted);
extern OSStatus PMSessionBeginDocument(PMPrintSession session, PMPrintSettings settings, PMPageFormat format);
extern OSStatus PMGetAdjustedPageRect(PMPageFormat format, PMRect *page);
extern OSStatus PMSessionBeginPage(PMPrintSession session, PMPageFormat format, const PMRect *page);
extern OSStatus PMSessionGetGraphicsContext(PMPrintSession session, CFStringRef type, void **context);
extern OSStatus PMSessionSetError(PMPrintSession session, OSStatus error);

#define kFirstPage  1
#define kLastPage   9999
#endif

#if !TARGET_OS_MAC || TARGET_API_MAC_CARBON
typedef struct ITPrinterInfo {
    ITRect page;
    int32_t status;
    int32_t pages;
} ITPrinterInfo;

int32_t _DT_PrinterCreate(ITDevice *device);
void DT_PrinterGetInfo(ITImage *printer, ITPrinterInfo *info);
#if !TARGET_OS_MAC
#define kPointsPerInch  72
#define kTenthMmPerInch 254
BOOL __stdcall _DT_PrinterAbortProc(HDC dc, int error);
#endif

#line 60
int32_t DT_PrinterCreate(ITImage **printer, ITPrinterInfo *info)
{
    ITImage *image;
    ITDevice *device;
    ITPort *port;
    int32_t err;

    image = 0;
    device = 0;
    port = 0;
    err = 0;
    ASSERT(printer != 0);
    *printer = 0;
    THROW_IF((image = _DT_SurfaceCreate(&port, &device, 0)) == 0, kATErrNoMemory);
    ASSERT_STATE(port != 0);
    ASSERT_STATE(device != 0);
    THROW_ERR(_DT_PrinterCreate(device));
    THROW_ERR(_DT_ContextCreate(port, 0, device->dc, 0));
    if (info != 0)
        DT_PrinterGetInfo(device->link.self, info);
done:
    if (err != 0 && image != 0) {
        if (device->status == 0)
            device->status = err;
        _DT_SurfaceDispose(image, 0, 1, 0);
        image = 0;
        device = 0;
        port = 0;
    }
    if (device != 0)
        *printer = device->link.self;
    return err;
}

int32_t DT_PrinterDispose(ITImage *printer, unsigned char cancel)
{
    ITDevice *device;

    device = _DT_PrinterGetPrinter(printer);
    if (cancel && device != 0 && device->status == 0) {
        device->status = kATErrCancelled;
#if TARGET_OS_MAC
        PMSessionSetError(device->record, kPMCancel);
#endif
    }
    return _DT_SurfaceDispose(printer, 0, 1, 0);
}

int32_t DT_PrinterNewPage(ITImage *printer)
{
    ITDevice *device;
    int32_t err;
#if TARGET_OS_MAC
    int32_t result;
    GrafPtr old;
    PMRect page;
#endif

    device = _DT_PrinterGetPrinter(printer);
    err = 0;
#if TARGET_OS_MAC
    old = 0;
#endif
    ASSERT(device != 0);
    THROW_ERR(device->status);
#if TARGET_OS_MAC
    GetPort(&old);
    SetPort(device->dc);
    result = PMSessionEndPage(device->record);
    device->pageOpen = 0;
    if (result != 0)
        THROW_AS_TEXT(result, kDTErrPrintStart, 0);
    THROW_ERR_AS(PMGetAdjustedPageRect(device->format, &page), kDTErrInternal);
    THROW_ERR_AS_TEXT(PMSessionBeginPage(device->record, device->format, &page), kDTErrPrintStart, 0);
    device->pageOpen = 1;
#else
    THROW_IF_AS_TEXT(EndPage(device->dc) == 0, GetLastError(), kDTErrPrintStart, 0);
    THROW_IF_AS(ResetDCA(device->dc, device->devMode) == 0, GetLastError(), kDTErrInternal);
    THROW_IF_AS_TEXT(StartPage(device->dc) == 0, GetLastError(), kDTErrPrintStart, 0);
    THROW_IF_AS(SetMapMode(device->dc, MM_ISOTROPIC) == 0, GetLastError(), kDTErrInternal);
    THROW_IF_AS(SetViewportExtEx(device->dc, device->width, device->height, 0) == 0, GetLastError(),
                kDTErrInternal);
#endif
    device->pages++;
done:
#if TARGET_OS_MAC
    if (old != 0)
        SetPort(old);
#endif
    return err;
}

void DT_PrinterGetInfo(ITImage *printer, ITPrinterInfo *info)
{
    ITDevice *device;
    int32_t err;

    device = _DT_PrinterGetPrinter(printer);
    err = 0;
    ASSERT(device != 0);
    ASSERT(info != 0);
    MemoryClear(info, sizeof(*info));
    info->page = device->page;
    info->status = device->status;
    info->pages = device->pages;
}

#if TARGET_OS_MAC
int32_t _DT_PrinterCreate(ITDevice *device)
{
    int32_t err;
    int32_t result;
    Boolean accepted;
    GrafPtr old;
    PMRect page;

    err = 0;
    old = 0;
    accepted = 0;
    ASSERT(device != 0);
    THROW_IF_TEXT(gDT_Printers != 0, kDTErrPrinterBusy, 0);
    THROW_ERR_AS_TEXT(PMCreateSession(&device->record), kDTErrNoPrinter, 0);
    gDT_Printers++;
    InitCursor();
    THROW_ERR_AS_TEXT(PMCreatePageFormat(&device->format), kDTErrPrintStart, 0);
    THROW_ERR_AS_TEXT(PMSessionDefaultPageFormat(device->record, device->format), kDTErrPrintStart, 0);
    THROW_ERR_AS_TEXT(PMCreatePrintSettings(&device->settings), kDTErrPrintStart, 0);
    THROW_ERR_AS_TEXT(PMSessionDefaultPrintSettings(device->record, device->settings), kDTErrPrintStart, 0);
    THROW_ERR_AS_TEXT(PMSetPageRange(device->settings, kFirstPage, kLastPage), kDTErrPrintStart, 0);
    result = PMSessionPrintDialog(device->record, device->settings, device->format, &accepted);
    THROW_IF(!accepted, kATErrCancelled);
    if (result != 0)
        THROW_AS_TEXT(result, kDTErrPrintStart, 0);
    GetPort(&old);
    THROW_ERR_AS_TEXT(PMSessionBeginDocument(device->record, device->settings, device->format), kDTErrPrintStart, 0);
    device->docOpen = 1;
    THROW_ERR_AS(PMGetAdjustedPageRect(device->format, &page), kDTErrInternal);
    THROW_ERR_AS_TEXT(PMSessionBeginPage(device->record, device->format, &page), kDTErrPrintStart, 0);
    device->pageOpen = 1;
    THROW_ERR_AS(PMSessionGetGraphicsContext(device->record, CFSTR("com.apple.graphicscontext.quickdraw"), (void **)&device->dc), kDTErrInternal);
    DT_SetRect(&device->page, page.left, page.top, page.right, page.bottom);
    device->pages = 1;
done:
    if (old != 0)
        SetPort(old);
    return err;
}
#else
int32_t _DT_PrinterCreate(ITDevice *device)
{
    int32_t err;
    DOCINFOA doc;

    err = 0;
    ASSERT(device != 0);
    gDT_Printers++;
    device->dialog.lStructSize = sizeof(device->dialog);
    device->dialog.Flags = PD_RETURNDEFAULT;
    if (!PrintDlgA(&device->dialog)) {
        THROW_IF(CommDlgExtendedError() == 0, kATErrCancelled);
        THROW_AS_TEXT(CommDlgExtendedError(), kDTErrNoPrinter, 0);
    }
    device->dialog.Flags &= ~PD_RETURNDEFAULT;
    device->dialog.Flags |= PD_RETURNDC;
    if (!PrintDlgA(&device->dialog)) {
        THROW_IF(CommDlgExtendedError() == 0, kATErrCancelled);
        THROW_AS_TEXT(CommDlgExtendedError(), kDTErrNoPrinter, 0);
    }
    device->dc = device->dialog.hDC;
    THROW_IF_AS(SetAbortProc(device->dc, _DT_PrinterAbortProc) == SP_ERROR, GetLastError(), kDTErrInternal);
    THROW_IF_AS((device->devMode = GlobalLock(device->dialog.hDevMode)) == 0, GetLastError(), kDTErrInternal);
    MemoryClear(&doc, sizeof(doc));
    doc.cbSize = sizeof(doc);
    doc.lpszDocName = "";
    doc.lpszOutput = 0;
    THROW_IF_AS_TEXT(StartDocA(device->dc, &doc) <= 0, GetLastError(), kDTErrPrintStart, 0);
    device->docOpen = 1;
    THROW_IF_AS_TEXT(StartPage(device->dc) == 0, GetLastError(), kDTErrPrintStart, 0);
    device->width = GetDeviceCaps(device->dc, HORZRES) * kPointsPerInch
                    / GetDeviceCaps(device->dc, LOGPIXELSX);
    device->height = GetDeviceCaps(device->dc, VERTRES) * kPointsPerInch
                     / GetDeviceCaps(device->dc, LOGPIXELSY);
    THROW_IF_AS(SetMapMode(device->dc, MM_ISOTROPIC) == 0, GetLastError(), kDTErrInternal);
    /* millimetres to points */
    THROW_IF_AS(SetWindowExtEx(device->dc,
                               GetDeviceCaps(device->dc, HORZSIZE) * (kPointsPerInch * 10) / kTenthMmPerInch,
                               GetDeviceCaps(device->dc, VERTSIZE) * (kPointsPerInch * 10) / kTenthMmPerInch, 0) == 0,
                GetLastError(), kDTErrInternal);
    THROW_IF_AS(SetViewportExtEx(device->dc, GetDeviceCaps(device->dc, HORZRES),
                                 GetDeviceCaps(device->dc, VERTRES), 0) == 0,
                GetLastError(), kDTErrInternal);
    DT_SetRect(&device->page, 0, 0, device->width, device->height);
    device->pages = 1;
done:
    return err;
}
#endif
#endif

// FUNCTION: EVNOVA 0x00510634
#line 445
void _DT_PrinterDispose(ITDevice *device)
{
#if TARGET_OS_MAC
    GrafPtr old;
#endif
    int32_t err;
#if TARGET_OS_MAC && !TARGET_API_MAC_CARBON
    TPrStatus status;
#endif

#if NOVA_VER > 10000
    err = 0;
#endif
#if TARGET_OS_MAC
    old = 0;
#endif
    ASSERT(device != 0);


    ASSERT_STATE(gDT_Open);
#if !TARGET_OS_MAC
    if (device->dc != 0) {
        if (device->docOpen) {
            if (device->status == kATErrCancelled) {
                TRACE_IF_TEXT(AbortDoc(device->dc) <= 0, GetLastError(), 0);
            } else {
                TRACE_IF_TEXT(EndDoc(device->dc) <= 0, GetLastError(), 0);
            }
        }
        if (device->dialog.hDevMode != 0) {
            GlobalUnlock(device->dialog.hDevMode);
            device->dialog.hDevMode = 0;
        }
        TRACE_IF_TEXT(DeleteDC(device->dc) == 0, GetLastError(), 0);
        device->dc = 0;
    }
#else
    if (device->dc != 0) {
        GetPort(&old);
        SetPort((GrafPtr)device->dc);
    }
#if !TARGET_API_MAC_CARBON
    if (device->pageOpen) {
        PrClosePage(device->printPort);
        if (device->status == 0 && PrError() != 0) {
            TRACE_AS_TEXT(PrError(), kDTErrPrintFailed, 0);
            device->status = err;
        }
        device->pageOpen = 0;
    }
    if (device->docOpen) {
        PrCloseDoc(device->printPort);
        if (device->status == 0 && PrError() != 0) {
            TRACE_AS_TEXT(PrError(), kDTErrPrintFailed, 0);
            device->status = err;
        }
        device->docOpen = 0;
        device->printPort = 0;
    }
    if (device->status == 0 && (*(THPrint)device->record)->prJob.bJDocLoop == bSpoolLoop) {
        PrPicFile(device->record, 0, 0, 0, &status);
        if (device->status == 0 && PrError() != 0) {
            TRACE_AS_TEXT(PrError(), kDTErrPrintFailed, 0);
            device->status = err;
        }
    }
    if (PrError() != noErr && device->status == 0)
        device->status = PrError() == userCanceledErr ? (short)kATErrCancelled : (short)kDTErrPrintFailed;
    if (device->record != 0) {
        IndirectDeallocate(device->record);
        device->record = 0;
    }
#else
    if (device->pageOpen) {
        err = PMSessionEndPage(device->record);
        if (device->status == 0 && err != 0) {
#line 519
            TRACE_AS_TEXT(err, kDTErrPrintFailed, 0);
            device->status = err;
        }
        device->pageOpen = 0;
    }
    if (device->docOpen) {
        err = PMSessionEndDocument(device->record);
        if (device->status == 0 && err != 0) {
            TRACE_AS_TEXT(err, kDTErrPrintFailed, 0);
            device->status = err;
        }
        device->docOpen = 0;
    }
    if (PMSessionError(device->record) != 0 && device->status == 0)
        device->status = PMSessionError(device->record) == kPMCancel ? (short)kATErrCancelled
                         : (short)kDTErrPrintFailed;
    if (device->record != 0) {
        err = PMRelease(device->record);
        if (device->status == 0 && err != 0) {
#line 540
            TRACE_AS_TEXT(err, kDTErrPrintFailed, 0);
            device->status = err;
        }
        device->record = 0;
    }
#endif
    if (old != 0)
        SetPort(old);
#if !TARGET_API_MAC_CARBON
    if (gDT_Printers == 1)
        PrClose();
#endif
#endif
    gDT_Printers--;
}

#if !TARGET_OS_MAC
/* called by GDI while the document is printed */
BOOL __stdcall _DT_PrinterAbortProc(HDC dc, int error)
{
    MSG msg;

    while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    return 1;
}
#endif
