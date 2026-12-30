
#include "burgerplat.h"
#include "burger.h"
#include "atfilestr.h"
#include "win32.h"

typedef struct ITPrinterInfo {
    ITRect page;
    int32_t status;
    int32_t pages;
} ITPrinterInfo;

int32_t _DT_PrinterCreate(ITDevice *device);
void DT_PrinterGetInfo(ITImage *printer, ITPrinterInfo *info);
#define kPointsPerInch  72
#define kTenthMmPerInch 254
BOOL __stdcall _DT_PrinterAbortProc(HDC dc, int error);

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
    }
    return _DT_SurfaceDispose(printer, 0, 1, 0);
}

int32_t DT_PrinterNewPage(ITImage *printer)
{
    ITDevice *device;
    int32_t err;

    device = _DT_PrinterGetPrinter(printer);
    err = 0;
    ASSERT(device != 0);
    THROW_ERR(device->status);
    THROW_IF_AS_TEXT(EndPage(device->dc) == 0, GetLastError(), kDTErrPrintStart, 0);
    THROW_IF_AS(ResetDCA(device->dc, device->devMode) == 0, GetLastError(), kDTErrInternal);
    THROW_IF_AS_TEXT(StartPage(device->dc) == 0, GetLastError(), kDTErrPrintStart, 0);
    THROW_IF_AS(SetMapMode(device->dc, MM_ISOTROPIC) == 0, GetLastError(), kDTErrInternal);
    THROW_IF_AS(SetViewportExtEx(device->dc, device->width, device->height, 0) == 0, GetLastError(),
                kDTErrInternal);
    device->pages++;
done:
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
    FTMemoryClear(info, sizeof(*info));
    info->page = device->page;
    info->status = device->status;
    info->pages = device->pages;
}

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
    FTMemoryClear(&doc, sizeof(doc));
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

// FUNCTION: EVNOVA 0x00510634
void _DT_PrinterDispose(ITDevice *device)
{
    int32_t err;

    err = 0;
    ASSERT(device != 0);

    ASSERT_STATE(gDT_Open);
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
    gDT_Printers--;
}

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
