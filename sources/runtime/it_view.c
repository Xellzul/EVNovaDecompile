// COMPILE: -opt level=2,intrinsics,space -enum min -align 8 -Cpp_exceptions off
// COMPILER: mwccsym2 2.4.7 build 335 + MSL 2001
// COMPILE-WHY: AmbrosiaTools' line
/* the window records and their events */

#include "burgertypes.h"
#include "burgerplat.h"
#include "burger.h"
#include "ambrosia.h"
#if TARGET_OS_MAC
#include "../mac/at/atplatmac.h"
#else
#include "win32.h"
#endif
#include "ittoolkit.h"

#ifdef IT_UNICODE
static unsigned short sNameW[] = { 'N', 'A', 'M', 'E', 0 };
#endif

#if NOVA_VER > 10008
int32_t _IT_ViewChange(void *windowRef, struct FolderSpec **folder, const char *file,
                  const char *path, const char *anchor, void *localization);
int32_t _IT_ParseTupleCreate(WindowNode *window, ITSource *source, int32_t where, const char *file,
                  struct ITElement *localization);
void _IT_ParseTupleDispose(ITSource *source);
#endif
int32_t _IT_ViewPreloadIdle(WindowNode *window);
int32_t _IT_ViewPreload(WindowNode *window, ITElement *root);
int32_t _IT_ViewCheckPage(WindowNode *window, unsigned char *may);
int32_t _IT_ViewGoToPage(WindowNode *window, ITPage *page);
AT_FUNC unsigned char IT_ViewExists(void *windowRef);
#if !TARGET_OS_MAC
BOOL __stdcall IT_DialogProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
#endif

/* Win32's DLGTEMPLATE, which Windows reads packed: 18 bytes */
typedef struct Win32DialogTemplate {
    ULong style;
    ULong exStyle;
    unsigned short items;
    short x;
    short y;
    short cx;
    short cy;
} Win32DialogTemplate;

#if TARGET_OS_MAC
#define kITWindowKind 0x4954
extern int32_t _IT_WindowInstall(WindowNode *window, DTSysWindow hwnd);
pascal Boolean _IT_ModalFilter(DialogPtr dialog, EventRecord *event, short *item);

#if NOVA_VER > 10008 && !TARGET_CPU_68K
#pragma options align=mac68k
#endif
typedef struct ITSoundNode {
    struct ITSoundNode *next;
    unsigned char done;
    Handle sound;
    SndChannelPtr channel;
    SndCallBackUPP callback;
} ITSoundNode;
#pragma options align=reset
#endif

/* the dialog procedure's creation parameter */
typedef struct DialogParams {
    void *folder;
    const char *file;
#if TARGET_OS_MAC || NOVA_VER > 10006
    const char *path;
#endif
    ITWindowProc proc;
    int32_t refcon;
    char *result;
} DialogParams;

#define kDialogStyle        (WS_POPUP | WS_VISIBLE | WS_CAPTION | DS_CENTER | DS_MODALFRAME)
#define kDialogTemplateSize 18
#define kOffScreen          32000
#define kDialogWidth        400
#define kDialogHeight       300

#define kNoHwnd             ((DTSysWindow)-1)
#define kNoTitleBar         ((const char *)-1)
#define kPreloadGap         500        /* ms between two preloads */
#define kIdleTimer          0x4d4a5321 /* 'MJS!' */
#define kIdleTimerMs        100

#ifdef IT_UNICODE
int32_t IT_ViewSetLanguageHint(WindowNode *window, const char *hint);
#endif

/* with kNoHwnd the record in `*out' is set up again; a child shares its root's port image */
// FUNCTION: EVNOVA 0x0051a4ee
#line 28
AT_FUNC int32_t IT_ViewCreate(DTSysWindow hwnd, ITRect *bounds, ITWindowProc proc, int32_t refcon,
                          void *script, WindowNode **out)
{
    int32_t err;
    WindowNode *window;
    WindowNode *root;
#if TARGET_OS_MAC
    Rect client;
#else
    RECT client;
#endif

    err = 0;
    window = 0;
    root = 0;
    ASSERT(hwnd != 0);
    ASSERT(out != 0);


    ASSERT_STATE(gIT_Open);

    CHECK_WINDOWS(0);



    ASSERT_STATE_TEXT(script == 0, "Cannot attach JavaScript contexts to Interface_Tool LITE");

    if (hwnd == kNoHwnd) {
#line 61
        ASSERT(*out != 0);
        window = *out;
        hwnd = window->hwnd;
    } else {
        *out = 0;
#if NOVA_VER <= 10008
#line 73
        THROW_IF((window = MemoryAllocate(sizeof(WindowNode))) == 0, kATErrNoMemory);
        MemoryClear(window, sizeof(WindowNode));
#else
        THROW_IF((window = MemoryAllocateClear(sizeof(WindowNode))) == 0, kATErrNoMemory);
#endif
        window->next = gIT_ViewList;
        gIT_ViewList = window;
        window->parent = gIT_CurrentView;
        window->hwnd = hwnd;
#if !TARGET_OS_MAC
        THROW_IF_AS((window->dc = GetDC(window->hwnd)) == 0, GetLastError(), kATErrNoMemory);
        THROW_IF_AS(!GetClientRect(window->hwnd, &client), GetLastError(), kATErrNoMemory);
#elif TARGET_API_MAC_CARBON
        window->dc = GetWindowPort(window->hwnd);
        GetWindowPortBounds(window->hwnd, &client);
#else
        window->dc = (CGrafPtr)window->hwnd;
        client = window->hwnd->portRect;
#endif
        if (bounds != 0)
            window->bounds = *bounds;
        else
            CopySys2DT_Rect(&window->bounds, &client);
    }
#if TARGET_API_MAC_CARBON
    if (GetWindowKind(hwnd) != kITWindowKind) {
        window->savedKind = GetWindowKind(hwnd);
        SetWindowKind(hwnd, kITWindowKind);
    }
#elif TARGET_OS_MAC
    if (((WindowPeek)hwnd)->windowKind != kITWindowKind) {
        THROW_ERR(_IT_WindowInstall(window, hwnd));
        window->savedKind = ((WindowPeek)hwnd)->windowKind;
        ((WindowPeek)hwnd)->windowKind = kITWindowKind;
    }
#endif
    window->fore = gDT_ColorBlack;
    window->back = gDT_ColorWhite;
    window->visible = 1;
    window->enabled = 1;
    window->dirty = 1;
    window->proc = proc;
    window->refcon = refcon;
#line 137
    THROW_IF((window->focusables = IndirectAllocate(0)) == 0, kATErrNoMemory);
    for (root = window; root->parent != 0; root = root->parent)
        ;
    if (window == root) {
        window->focusRecord.root = window;
        window->focusRecord.index = -1;
    }
    window->focus = &root->focusRecord;
    if (window != root) {
        window->image = root->image;
    } else {
#line 203
        THROW_IF((window->image = DT_ContextCreate(window->hwnd, 0)) == 0, kATErrNoMemory);
    }
    if (window->parent == 0 && !window->unbuffered) {
#line 209
        THROW_IF((window->buffer = DT_SurfaceCreateFromWindow(window->hwnd)) == 0, kATErrNoMemory);
    }


    THROW_ERR(_IT_ViewCallback(window, 0, 0, kViewEventCreate));
#ifdef IT_UNICODE
    if (window->parent != 0 && window->parent->languageHint[0] != 0)
        IT_ViewSetLanguageHint(window, window->parent->languageHint);
    else if (gIT_LanguageHint != 0)
        IT_ViewSetLanguageHint(window, gIT_LanguageHint);
#endif
done:
    if (err != 0 && window != 0 && !window->titled) {
        IT_ViewDispose(window);
        window = 0;
    }
    *out = window;
    return err;
}

#if TARGET_OS_MAC
#define kItemListEmpty -1
#else
#endif

/* a page in a window of its own; if `bounds' is NULL, as large as the page, in the middle of the screen */
#line 222
AT_FUNC int32_t IT_ViewCreateParam(const char *title, unsigned char closeBox, unsigned char show,
                          ITRect *bounds, WindowNode *spare, void *folder, const char *file,
                          const char *path, const char *anchor, ITWindowProc proc, int32_t refcon,
                          void *script, WindowNode **out)
{
    int32_t err;
#if TARGET_OS_MAC
    Handle items;
    short procID;
    Str255 name;
#else
    ULong style;
#endif
    WindowNode *window;
    ITRect client;
    DTSysRect rect;
    int32_t offset;
#if NOVA_VER > 10006
    unsigned char draw;
#endif

    err = 0;
    window = 0;
#if TARGET_OS_MAC
    items = 0;
    procID = plainDBox;
#else
    style = 0;
#endif
    ASSERT(out != 0);


    ASSERT_STATE(gIT_Open);

    CHECK_WINDOWS(0);



    ASSERT_STATE_TEXT(script == 0, "Cannot attach JavaScript contexts to Interface_Tool LITE");

    *out = 0;
#if NOVA_VER <= 10008
#line 269
    THROW_IF((window = MemoryAllocate(sizeof(WindowNode))) == 0, kATErrNoMemory);
    MemoryClear(window, sizeof(WindowNode));
#else
    THROW_IF((window = MemoryAllocateClear(sizeof(WindowNode))) == 0, kATErrNoMemory);
#endif
    window->next = gIT_ViewList;
    gIT_ViewList = window;
    window->parent = gIT_CurrentView;
#if TARGET_OS_MAC
    rect = (*GetMainDevice())->gdRect;
#else
    THROW_IF_AS(!GetClientRect(GetDesktopWindow(), &rect), GetLastError(), kATErrNoMemory);
#endif
    CopySys2DT_Rect(&client, &rect);
    if (bounds != 0) {
        CopyDT_2SysRect(&rect, bounds);
    } else {
        window->unbuffered = 1;
        SetRect(&rect, kOffScreen, kOffScreen, kOffScreen + 300, kOffScreen + 400); /* the interface sets its own size */
    }
#if TARGET_OS_MAC
    if (title == kNoTitleBar) {
        procID = dBoxProc;
        C2PStringCopy(name, "");
    } else if (title != 0 && *title != 0) {
        procID = noGrowDocProc;
        C2PStringCopy(name, title);
    } else {
        procID = closeBox ? noGrowDocProc : plainDBox;
        C2PStringCopy(name, "");
    }
#line 310
    THROW_IF((items = NewHandle(sizeof(short))) == 0, kATErrNoMemory);
    **(short **)items = kItemListEmpty;

    THROW_IF((window->modal = NewColorDialog(0, &rect, name, false, procID, (WindowPtr)-1, closeBox, 0,
                                             items)) == 0, kATErrNoMemory);
    items = 0;
#if TARGET_API_MAC_CARBON
    window->hwnd = GetDialogWindow(window->modal);
    window->dc = GetWindowPort(window->hwnd);
    GetWindowPortBounds(window->hwnd, &rect);
#else
    window->hwnd = window->modal;
    window->dc = (CGrafPtr)window->hwnd;
    rect = window->hwnd->portRect;
#endif
#else
    if (title != 0 && *title != 0 || closeBox) /* BUG: reads kNoTitleBar as a text */
        style = WS_CAPTION | WS_SYSMENU;
    else
        style = WS_POPUP | WS_BORDER;
    THROW_IF_AS(!AdjustWindowRect(&rect, style, 0), GetLastError(), kITErrUnexpected);
    THROW_IF_AS((window->hwnd = CreateWindowExA(0,
                    closeBox ? "interface_tool_closebox" : "interface_tool",
                    title != 0 ? title : "", style, rect.left, rect.top, rect.right - rect.left,
                    rect.bottom - rect.top, 0, 0, GetModuleHandleA(0), window)) == 0,
                GetLastError(), kATErrNoMemory);
    THROW_IF_AS((window->dc = GetDC(window->hwnd)) == 0, GetLastError(), kATErrNoMemory);
    THROW_IF_AS(!GetClientRect(window->hwnd, &rect), GetLastError(), kATErrNoMemory);
#endif
    CopySys2DT_Rect(&window->bounds, &rect);
    window->titled = 1;
#line 370
    THROW_ERR(IT_ViewCreate(kNoHwnd, 0, proc, refcon, script, &window));
#line 374
    THROW_ERR(IT_ViewChange(window, folder, file, path, anchor));
    if (window->unbuffered) {
        offset = (client.top - client.bottom) / 6;
        DT_RectCenter(&client, &window->frame, &client);
        if (title == kNoTitleBar)
            DT_RectOffset(&client, 0, offset);
#if TARGET_OS_MAC
        SizeWindow(window->hwnd, client.right - client.left, client.bottom - client.top, false);
        MoveWindow(window->hwnd, client.left, client.top, false);
#if TARGET_API_MAC_CARBON
        GetWindowPortBounds(window->hwnd, &rect);
#else
        rect = window->hwnd->portRect;
#endif
#else
        CopyDT_2SysRect(&rect, &client);
        THROW_IF_AS(!AdjustWindowRect(&rect, style, 0), GetLastError(), kITErrUnexpected);
        CopySys2DT_Rect(&client, &rect);
        MoveWindow(window->hwnd, client.left, client.top, client.right - client.left,
                   client.bottom - client.top, 0);
        THROW_IF_AS(!GetClientRect(window->hwnd, &rect), GetLastError(), kATErrNoMemory);
#endif
        CopySys2DT_Rect(&window->bounds, &rect);
    }
    if (window->parent == 0 && window->unbuffered) {
#line 411
        THROW_IF((window->buffer = DT_SurfaceCreateFromWindow(window->hwnd)) == 0, kATErrNoMemory);
    }
    if (show) {
#if NOVA_VER <= 10006
        if (window->buffer != 0) {

            THROW_ERR(_IT_ViewHandleDraw(window, 0, 0));
        }
#else
#if TARGET_OS_MAC
        draw = AsByte(window->buffer && !SystemMacOSXOrLater());
#else
        draw = AsByte(window->buffer != 0);
#endif
        if (draw) {
            THROW_ERR(_IT_ViewHandleDraw(window, 0, 0));
        }
#endif
#if TARGET_OS_MAC
        ShowWindow(window->hwnd);
#else
        ShowWindow(window->hwnd, SW_SHOWNORMAL);
        SelectClipRgn(window->dc, 0);
#endif
#if NOVA_VER <= 10006
        if (window->buffer != 0) {
#line 425
            THROW_ERR(DT_SurfaceBlitRects(window->buffer, 1, &window->bounds));
            THROW_ERR(DT_AddValidRect(window->image, &window->bounds));
        } else {
            THROW_ERR(_IT_ViewHandleDraw(window, 0, 0));
        }
#else
        if (!draw) {
            THROW_ERR(_IT_ViewHandleDraw(window, 0, 0));
        } else {
            THROW_ERR(DT_SurfaceBlitRects(window->buffer, 1, &window->bounds));
#if NOVA_VER > 10008
            THROW_ERR(DT_AddValidRect(window->image, &window->bounds));
#endif
        }
#endif
    }
done:
#if TARGET_OS_MAC
    if (items != 0)
        DisposeHandle(items);
#endif
    if (err != 0 && window != 0) {
        if (window != 0)
            IT_ViewDispose(window);
        window = 0;
    }
    *out = window;
    return err;
}

/* an empty dialog off the screen, whose IT_DialogProc builds the window; `result' gets the NAME of the
   control that closed it */
// FUNCTION: EVNOVA 0x0051a695
#if !TARGET_OS_MAC
AT_FUNC int32_t IT_ViewCreateModal(void *folder, const char *file, const char *path, ITWindowProc proc,
                          int32_t refcon, char *result)
{
    int32_t err;
    WindowNode *view;
    unsigned short none;
    unsigned short ordinal;
    void **handle;
    int32_t closed;
    Win32DialogTemplate dlg;
    DialogParams params;

    err = 0;
    view = 0;
    none = 0;
    ordinal = 0xffff;
    handle = 0;
    closed = 0;
    ASSERT_STATE(gIT_Open);
    if (result != 0)
        *result = 0;
    THROW_IF((handle = IndirectAllocate(0)) == 0, kATErrNoMemory);
    dlg.style = kDialogStyle;
    dlg.exStyle = 0;
    dlg.items = 0;
    dlg.x = MulDiv(kOffScreen, 4, GetDialogBaseUnits());
    dlg.y = MulDiv(kOffScreen, 8, GetDialogBaseUnits());
    dlg.cx = MulDiv(kDialogWidth, 4, GetDialogBaseUnits());
    dlg.cy = MulDiv(kDialogHeight, 8, GetDialogBaseUnits());
    THROW_ERR(IndirectAppendData(handle, &dlg, kDialogTemplateSize));
    THROW_ERR(IndirectAppendData(handle, &none, sizeof(none)));
    if (0) { /* the authors': a class of their own, unused */
        THROW_ERR(IndirectAppendData(handle, &ordinal, sizeof(ordinal)));
        THROW_ERR(IndirectAppendData(handle, L"interface_tool_parent", sizeof(L"interface_tool_parent")));
    } else {
        THROW_ERR(IndirectAppendData(handle, &none, sizeof(none)));
    }
    THROW_ERR(IndirectAppendData(handle, &none, sizeof(none)));
    THROW_ERR(IndirectAppendData(handle, &none, sizeof(none)));
    THROW_ERR(IndirectAppendData(handle, &none, sizeof(none)));
    params.folder = folder;
    params.file = file;
#if NOVA_VER > 10008
    params.path = path;
#endif
    params.proc = proc;
    params.refcon = refcon;
    params.result = result;
    IndirectSetLock(handle, 1);
    closed = DialogBoxIndirectParamA(GetModuleHandleA(0), *handle, _PlatformGetWindow(), IT_DialogProc,
                                     (int32_t)&params);
    THROW_IF_AS(closed == -1, GetLastError(), kITErrUnexpected);
done:
    if (view != 0 && IT_ViewExists(view))
        IT_ViewDispose(view);
    if (handle != 0)
        IndirectDeallocate(handle);
    return err;
}
#else
#line 454
AT_FUNC int32_t IT_ViewCreateModal(void *folder, const char *file, const char *path, ITWindowProc proc,
                          int32_t refcon, char *result)
{
    int32_t err;
    ModalFilterUPP filter;
    WindowNode *view;
    int32_t spare;
    short item;

    err = 0;
    view = 0;
    filter = 0;
    spare = 0;
    item = 0;
    ASSERT_STATE(gIT_Open);

    CHECK_WINDOWS(0);
    if (result != 0)
        *result = 0;
    IT_SetCursor(0);
#line 479
    THROW_IF((filter = NewModalFilterUPP(_IT_ModalFilter)) == 0, kATErrNoMemory);


    THROW_ERR(IT_ViewCreateParam(kNoTitleBar, 0, 1, 0, 0, folder, file, path, 0, proc, refcon, 0, &view));
    view->result = result;
    do {
        ModalDialog(filter, &item);
    } while (item == 0);
    IT_SetCursor(0);
done:
    if (view != 0 && IT_ViewExists(view))
        IT_ViewDispose(view);
    if (filter != 0)
        DisposeModalFilterUPP(filter);
    return err;
}
#endif

#if NOVA_VER <= 10008
#line 549
AT_FUNC int32_t IT_ViewChange(void *windowRef, struct FolderSpec **folder, const char *file,
                          const char *path, const char *anchor)
{
    WindowNode *window = windowRef;
    int32_t err = 0;
    int32_t err2 = 0;
    char *value = 0;
    void **data = 0;
    unsigned char may = 1;
    ITPage *page = 0;
    void *saved = 0;
    ITRect clip = {0, 0, 0, 0};
    struct FolderSpec **current = 0;
    FTFileInfo info;
    char message[256];

    ASSERT(windowRef != 0);


    ASSERT_STATE(gIT_Open);

    CHECK_WINDOWS(window);
#line 574
    THROW_ERR(_IT_ViewCheckPage(window, &may));
    if (!may)
        goto done;


    THROW_IF((saved = DT_GetClipRegion(window->image)) == 0, kATErrNoMemory);
    THROW_ERR(DT_SetClipRect(window->image, &clip));
    _IT_ViewUnload(window);
    window->fore = gDT_ColorBlack;
    window->back = gDT_ColorWhite;
    window->title[0] = 0;
    if (folder != 0 || file != 0) {
#line 592
        THROW_ERR(FT_FileGetFlags((int32_t)folder, file, &info, 1));
        if (info.flags[kFTInfoFolder]) {


            THROW_ERR(FT_PathCreate(folder, file, &window->source.folder));
            err = FT_FileGetFlags((int32_t)window->source.folder, kIndexFile, &info, 0);
#line 601
            THROW_IF(err == kFTErrFileNotFound, kITErrNoIndex);
            THROW_ERR(err);
        } else {
#line 607
            THROW_ERR(FT_PathCreate(0, 0, &current));
            THROW_ERR(FT_PathCurrent((const char *)folder, 0));

            THROW_ERR(FT_PathCreate((void *)file, (const char *)kParentFolder, &window->source.folder));
            THROW_ERR(FT_PathCurrent((const char *)current, 0));
            FT_PathDispose(current);
            current = 0;
        }
        THROW_IF((window->source.file = StringDuplicate(info.name)) == 0, kATErrNoMemory);

        THROW_ERR(FT_FileLoad((int32_t)window->source.folder, window->source.file, kChunkMax, 1, &data));

        THROW_ERR(PT_ParseTreeLoad(data, "SCRIPT", "LI BR P", 0, &window->source.root));
        IndirectDeallocate(data);
        data = 0;


        THROW_IF((window->source.interfaceElement = _IT_ParseTreeFindNextTag(window->source.root,
                                                 window->source.interfaceElement, "INTERFACE", 0)) == 0, kITErrNotInterface);
        if ((value = _IT_SimpleFindAttribute(window->source.interfaceElement, "RECT")) != 0) {
            window->frame = IT_ItemCallbackGetRect(value);
        } else {
            DT_SetRect(&window->frame, 0, 0, kDialogWidth, kDialogHeight);
            if ((value = _IT_SimpleFindAttribute(window->source.interfaceElement, "WIDTH")) != 0)
                window->frame.right = IT_ItemCallbackGetNumber(value);
            if ((value = _IT_SimpleFindAttribute(window->source.interfaceElement, "HEIGHT")) != 0)
                window->frame.bottom = IT_ItemCallbackGetNumber(value);
        }
        if ((value = _IT_SimpleFindAttribute(window->source.interfaceElement, "TITLE")) != 0)
            StringCopySafe(window->title, value, sizeof(window->title));
        if ((value = _IT_SimpleFindAttribute(window->source.interfaceElement, "FGCOLOR")) != 0)
            window->fore = IT_ItemCallbackGetColor(value);
        if ((value = _IT_SimpleFindAttribute(window->source.interfaceElement, "BGCOLOR")) != 0)
            window->back = IT_ItemCallbackGetColor(value);
        if ((value = _IT_SimpleFindAttribute(window->source.interfaceElement, "BACKGROUND")) != 0) {
            err = FT_FileGetFlags((int32_t)window->source.folder, value, 0, 0);
            if (err == 0) {
#line 647
                THROW_ERR(FT_FileLoad((int32_t)window->source.folder, value, kChunkMax, 1, &data));

                THROW_ERR(DT_ImageFileLoad(data, &window->backdrop, 0, 0, 0));
                IndirectDeallocate(data);
                data = 0;
                THROW_ERR(DT_ImagePreflightTile(window->backdrop, 0));
            } else if (err == kFTErrFileNotFound) { /* BUG: every other error is dropped */
                window->backdrop = 0;
                StringFormatSafe(message, sizeof(message), "Unable to load background '%s'", value);
#line 663
                THROW_IF_TEXT(err != kFTErrFileNotFound && err != kFTErrBadName && err != kFTErrPathNotFound, err, message);
                TRACE_TEXT(err, message);
                err = 0;
            }
        }
#line 672
        THROW_IF((window->pages = _IT_PageListCreate(window->source.interfaceElement->child)) == 0, kATErrNoMemory);
        if (anchor != 0 && *anchor != 0)
            page = _IT_GetPageByName(window->pages, anchor);
        else
            page = _IT_GetPageByIndex(window->pages, 0);


        THROW_ERR(_IT_ViewGoToPage(window, page));
    }


    THROW_ERR(DT_SetClipRegion(window->image, saved));
    DT_RegionDispose(saved);
    saved = 0;

    if (window->dirty)
        THROW_ERR(_IT_ViewValidate(window));
done:
    if (current != 0) {
#line 694
        THROW_ERR(FT_PathCurrent((const char *)current, 0));
        FT_PathDispose(current);
    }
    if (err != 0)
        _IT_ViewUnload(window);
    if (saved != 0) {
        DT_SetClipRegion(window->image, saved);
        DT_RegionDispose(saved);
    }
    return err;
}
#else

/* drawing is clipped away meanwhile; with neither folder nor file the window is only reset */
// FUNCTION: EVNOVA 0x0051a847
int32_t _IT_ViewChange(void *windowRef, struct FolderSpec **folder, const char *file,
                  const char *path, const char *anchor, void *localization)
{
    WindowNode *window = windowRef;
    int32_t err = 0;
    ITElement *element = 0;
    char *value = 0;
    struct FolderSpec **spec = 0;
    void **data = 0;
    unsigned char may = 1;
    unsigned char found = 0;
    ITPage *page = 0;
    void *saved = 0;
    ITRect clip = {0, 0, 0, 0};
    char upper[256];
    char name[256];
    char message[256];
#ifdef IT_UNICODE
    unsigned short *wide;
#endif

    ASSERT(windowRef != 0);
    ASSERT_STATE(gIT_Open);
    CHECK_WINDOWS(window);
    THROW_ERR(_IT_ViewCheckPage(window, &may));
    if (!may)
        goto done;
    THROW_IF((saved = DT_GetClipRegion(window->image)) == 0, kATErrNoMemory);
    THROW_ERR(DT_SetClipRect(window->image, &clip));
#ifdef IT_UNICODE
    if (localization != 0 && localization == window->localization)
        window->localization = 0;
#endif
    _IT_ViewUnload(window);
    window->fore = gDT_ColorBlack;
    window->back = gDT_ColorWhite;
    window->title[0] = 0;
    if (folder != 0 || file != 0) {
        if (path != 0 && path != window->path)
            String2UpperCopySafe(window->path, path, sizeof(window->path));
        else if (path == 0)
            window->path[0] = 0;
        THROW_ERR(_IT_ParseTupleCreate(window, &window->source, (int32_t)folder, file, localization));
        element = window->source.interfaceElement;
        while ((element = _IT_ParseTreeFindNextTag(window->source.root, element, "INTERFACE",
                                       AsByte(element != 0))) != 0) {
            found = 1;
            if (window->path[0] == 0)
                break;
#ifdef IT_UNICODE
            if (element->wide) {
                wide = HashLookupUnicode(element->attributes, sNameW, 0);
                if (wide == 0 || *wide == 0)
                    break;
                U2CStringCopySafe(upper, wide, sizeof(upper), -1);
            } else
#endif
            {
                value = HashLookup(element->attributes, "NAME", 0);
                if (value == 0 || *value != 0) /* BUG: == 0 is meant */
                    break;
            }
            /* BUG: the narrow arm never fills upper, so its NAME test upper-cases an uninitialised buffer */
            if (StringCompare(String2Upper(upper), window->path) != 0)
                break;
        }
        THROW_IF(!found, kITErrNotInterface);
        THROW_IF((window->source.interfaceElement = element) == 0, kATErrNotFound);
        THROW_IF(_IT_ParseTreeFindNextTag(window->source.root, element, "PAGE", 0) == 0, kITErrNotInterface);
        if ((value = _IT_SimpleFindAttribute(window->source.interfaceElement, "RECT")) != 0) {
            window->frame = _IT_ParseAttributeGetRect(window->source.interfaceElement->wide, value);
        } else {
            DT_SetRect(&window->frame, 0, 0, kDialogWidth, kDialogHeight);
            if ((value = _IT_SimpleFindAttribute(window->source.interfaceElement, "WIDTH")) != 0)
                window->frame.right = _IT_ParseAttributeGetNumber(window->source.interfaceElement->wide,
                                                   value);
            if ((value = _IT_SimpleFindAttribute(window->source.interfaceElement, "HEIGHT")) != 0)
                window->frame.bottom = _IT_ParseAttributeGetNumber(window->source.interfaceElement->wide,
                                                    value);
        }
#ifdef IT_UNICODE
        if ((value = _IT_SimpleFindAttribute(window->source.interfaceElement, "TITLE")) != 0) {
            if (window->source.interfaceElement->wide)
                UnicodeCopySafe(window->title, (const unsigned short *)value, sizeof(window->title), -1);
            else
                C2UStringCopySafe(window->title, value, sizeof(window->title), -1);
        }
#else
        if ((value = _IT_SimpleFindAttribute(window->source.interfaceElement, "TITLE")) != 0)
            StringCopySafe(window->title, value, sizeof(window->title));
#endif
        if ((value = _IT_SimpleFindAttribute(window->source.interfaceElement, "FGCOLOR")) != 0)
            window->fore = _IT_ParseAttributeGetColor(window->source.interfaceElement->wide, value);
        if ((value = _IT_SimpleFindAttribute(window->source.interfaceElement, "BGCOLOR")) != 0)
            window->back = _IT_ParseAttributeGetColor(window->source.interfaceElement->wide, value);
        if ((value = _IT_SimpleFindAttribute(window->source.interfaceElement, "BACKGROUND")) != 0) {
#ifdef IT_UNICODE
            if (window->source.interfaceElement->wide)
                U2CStringCopySafe(name, (unsigned short *)value, sizeof(name), -1);
            else
#endif
            StringCopySafe(name, value, sizeof(name));
            err = FT_FileGetFlags((int32_t)window->source.folder, name, 0, 0);
            if (err == 0) {
                THROW_ERR(FT_FileLoad((int32_t)window->source.folder, name, kChunkMax, 1, &data));
                THROW_ERR(DT_ImageFileLoad(data, &window->backdrop, 0, 0, 0));
                IndirectDeallocate(data);
                data = 0;
                THROW_ERR(DT_ImagePreflightTile(window->backdrop, 0));
            } else if (err == kFTErrFileNotFound) { /* BUG: every other error is dropped */
                window->backdrop = 0;
                StringFormatSafe(message, sizeof(message), "Unable to load background '%s'", name);
                THROW_IF_TEXT(err != kFTErrFileNotFound && err != kFTErrBadName && err != kFTErrPathNotFound,
                              err, message);
                TRACE_TEXT(err, message);
                err = 0;
            }
        }
        THROW_IF((window->pages = _IT_PageListCreate(window->source.interfaceElement->child)) == 0,
                 kATErrNoMemory);
        if (anchor != 0 && *anchor != 0)
            page = _IT_GetPageByName(window->pages, anchor);
        else
            page = _IT_GetPageByIndex(window->pages, 0);
        THROW_ERR(_IT_ViewGoToPage(window, page));
    }
    THROW_ERR(DT_SetClipRegion(window->image, saved));
    DT_RegionDispose(saved);
    saved = 0;
    THROW_ERR(_IT_ViewValidate(window));
done:
    if (spec != 0)
        FT_PathDispose(spec);
    if (err != 0)
        _IT_ViewUnload(window);
    if (saved != 0) {
        DT_SetClipRegion(window->image, saved);
        DT_RegionDispose(saved);
    }
    return err;
}

// FUNCTION: EVNOVA 0x0051ad55
AT_FUNC int32_t IT_ViewChange(void *window, struct FolderSpec **folder, const char *file,
                          const char *path, const char *anchor)
{
    return _IT_ViewChange(window, folder, file, path, anchor, 0);
}
#endif

// FUNCTION: EVNOVA 0x0051ad74
#line 705
AT_FUNC int32_t IT_ViewGoToPage(void *windowRef, const char *name)
{
    WindowNode *window;
    int32_t err;
    ITPage *page;
    unsigned char may;

    window = windowRef;
    err = 0;
    may = 0;
    page = 0;
    ASSERT(windowRef != 0);

    ASSERT(name != 0 && *name != 0);


    ASSERT_STATE(gIT_Open);

    CHECK_WINDOWS(window);
#line 727
    THROW_ERR(_IT_ViewCheckPage(window, &may));
    if (may) {
        page = _IT_GetPageByName(window->pages, name);
        THROW_ERR(_IT_ViewGoToPage(window, page));
    }
#if NOVA_VER <= 10008
    if (window->dirty)
#endif
#line 734
        THROW_ERR(_IT_ViewValidate(window));
done:
    return err;
}

#if TARGET_API_MAC_CARBON
static const Rect kOffscreenBounds = { 20000, 20000, 20050, 20050 };
#endif

// FUNCTION: EVNOVA 0x0051add8
#line 738
AT_FUNC void IT_ViewDispose(void *windowRef)
{
    WindowNode *window = windowRef;
    int32_t err;
    ControlType *type;
    ITPreload *preload;
    WindowNode **link;
#if TARGET_API_MAC_CARBON
    WindowRef temp;
    WindowRef front;
    Rect bounds;
#endif

    err = 0;
    ASSERT(windowRef != 0);


    ASSERT_STATE(gIT_Open);

    ASSERT_STATE(gIT_CurrentView != window);

    CHECK_WINDOWS(window);
    if (window->hwnd != 0 && window->titled) {
#if TARGET_OS_MAC
        HideWindow(window->hwnd);
#else
        ShowWindow(window->hwnd, SW_HIDE);
#endif
#if TARGET_API_MAC_CARBON
        if (SystemMacOSXOrLater() && FrontWindow() != 0) {
            bounds = kOffscreenBounds;
            front = FrontWindow();
#if NOVA_VER <= 10008
            if ((temp = NewWindow(0, &bounds, "\p", true, 0, (WindowRef)-1, false, 0)) != 0) {
#else
            if ((temp = NewWindow(0, &bounds, (const unsigned char *)"", true, 0, (WindowRef)-1, false, 0))
                != 0) {
#endif
                SelectWindow(front);
                DisposeWindow(temp);
            } else {
                SelectWindow(front);
            }
        }
#endif
    }
#line 789
    TRACE_ERR(_IT_ViewCallback(window, window->page, 0, kViewEventLeave));

    TRACE_ERR(_IT_ViewCallback(window, 0, 0, kViewEventClose));
    _IT_ViewUnload(window);
    if (window->hwnd != 0 && window->titled) {
        window->closing = 1;
#if TARGET_OS_MAC
        DisposeDialog(window->modal);
#else
        if (window->modal)
            TRACE_IF_TEXT(!EndDialog(window->hwnd, 0), GetLastError(), 0);
        else
            TRACE_IF_TEXT(!DestroyWindow(window->hwnd), GetLastError(), 0);
#endif
        window->closing = 0;
#if TARGET_API_MAC_CARBON
    } else if (window->hwnd != 0) {
        SetWindowKind(window->hwnd, window->savedKind);
#elif TARGET_OS_MAC
    } else if (window->hwnd != 0) {
        ((WindowPeek)window->hwnd)->windowKind = window->savedKind;
#endif
    }
#if TARGET_OS_MAC && !TARGET_API_MAC_CARBON && NOVA_VER > 10008
    if (window->colors != 0) {
        DisposeHandle(window->colors);
        window->colors = 0;
    }
#endif
    window->hwnd = 0;
    window->dc = 0;
    window->titled = 0;
    if (window->variables != 0) {
        HashDispose(window->variables);
        window->variables = 0;
    }
    if (window->buffer != 0) {
        DT_SurfaceDispose(window->buffer);
        window->buffer = 0;
    }
    if (window->image != 0) {
        if (window->parent == 0)
            DT_ContextDispose(window->image);
        window->image = 0;
    }
    if (window->focusables != 0) {
        IndirectDeallocate(window->focusables);
        window->focusables = 0;
    }
    while ((type = window->controlTypes) != 0) {
        window->controlTypes = type->next;
        MemoryDeallocate(type);
    }
    while ((preload = window->preloads) != 0) {
        window->preloads = preload->next;
        if (preload->image != 0)
            DT_ImageDispose(preload->image);
#if NOVA_VER > 10008
        if (preload->mask != 0)
            DT_ImageDispose(preload->mask);
#endif
        MemoryDeallocate(preload);
    }
    for (link = &gIT_ViewList; *link != 0; link = &(*link)->next) {
        if (*link == window) {
            *link = window->next;
            window->next = 0;
            break;
        }
    }
    MemoryDeallocate(window);
    window = 0;
}

// FUNCTION: EVNOVA 0x0051af54
#line 882
AT_FUNC unsigned char IT_ViewExists(void *windowRef)
{
    WindowNode *window = windowRef;
    WindowNode *w;
    int32_t err;

    err = 0;
    w = 0;
    ASSERT(window != 0);

    CHECK_WINDOWS(window);
    for (w = gIT_ViewList; w != 0 && w != window; w = w->next)
        ;
    return AsByte(w != 0);
}

/* a titled window first, then a child, then any */
// FUNCTION: EVNOVA 0x0051af7d
#line 926
AT_FUNC WindowNode *IT_WindowFindView(DTSysWindow hwnd)
{
    WindowNode *w;
    int32_t err;

    err = 0;
    w = 0;
    ASSERT(hwnd != 0);

    CHECK_WINDOWS(0);
    for (w = gIT_ViewList; w != 0; w = w->next)
        if (w->titled && hwnd == w->hwnd)
            break;
    if (w == 0) {
        for (w = gIT_ViewList; w != 0; w = w->next)
            if (w->parent != 0 && hwnd == w->hwnd)
                break;
    }
    if (w == 0) {
        for (w = gIT_ViewList; w != 0; w = w->next)
            if (hwnd == w->hwnd)
                break;
    }
    return w;
}

#ifdef IT_UNICODE
#define kCursorWatch 4

unsigned char IT_ViewGetUnicode(WindowNode *window)
{
    ITElement *root = window->source.root;
    unsigned char wide = 0;

    if (root != 0 && root->wide)
        wide = 1;
    return wide;
}

int32_t IT_ViewSetLanguageHint(WindowNode *window, const char *hint)
{
    int32_t err;
    struct FolderSpec **folder;
    char *file;
    char *page;
    char *path;

    err = 0;
    file = 0;
    page = 0;
    path = 0;
    folder = 0;
    if (window != 0) {
        StringCopySafe(window->languageHint, hint, sizeof(window->languageHint));
        if (window->page != 0) {
            IT_SetCursor(kCursorWatch);
            if (window->source.folder != 0)
                THROW_ERR(FT_PathCreate(window->source.folder, 0, &folder));
            if (window->source.file != 0) {
                THROW_IF((file = StringDuplicate(window->source.file)) == 0, kATErrNoMemory);
            }
            if (window->page->name != 0) {
                THROW_IF((page = StringDuplicate(window->page->name)) == 0, kATErrNoMemory);
            }
            THROW_IF((path = StringDuplicate(window->path)) == 0, kATErrNoMemory);
            THROW_ERR(_IT_ViewCallback(window, 0, 0, kViewEventLanguage));
            THROW_ERR(_IT_ViewChange(window, folder, file, path, page, window->localization));
        } else
            THROW_ERR(_IT_ViewCallback(window, 0, 0, kViewEventLanguage));
    } else {
        StringCopySafe(gIT_LanguageHint, hint, sizeof(gIT_LanguageHint));
    }
done:
    if (folder != 0)
        FT_PathDispose(folder);
    if (file != 0)
        MemoryDeallocate(file);
    if (page != 0)
        MemoryDeallocate(page);
    if (path != 0)
        MemoryDeallocate(path);
    return err;
}
#endif

/* a root window also preloads one image every kPreloadGap */
// FUNCTION: EVNOVA 0x0051afd6
#line 1018
int32_t _IT_ViewHandleIdle(WindowNode *window)
{
    int32_t err;
    ULong elapsed;

    err = 0;
    ASSERT(window != 0);


    ASSERT_STATE(gIT_Open);

    CHECK_WINDOWS(window);
    if (window->page != 0)
#line 1034
        TRACE_ERR(_IT_ViewCallback(window, window->page, 0, kViewEventIdle));
    if (window->controls != 0)
        THROW_ERR(_IT_ItemListHandleIdle(window, window->controls));
    if (window->parent == 0 && window->preloads != 0) {
        elapsed = TimerGetTicks() - window->preloadTicks;
        elapsed = elapsed * kMillisPerSecond / TimerGetTickRate();
        if (elapsed >= kPreloadGap) {
            _IT_ViewPreloadIdle(window);
            window->preloadTicks = TimerGetTicks();
        }
    }
done:
    return err;
}

/* only a top window follows the link */
// FUNCTION: EVNOVA 0x0051b060
#line 1055
int32_t _IT_ViewHandleKey(WindowNode *window, ITKeyEvent *key, ITClick *click)
{
    unsigned char isChild;
    int32_t err;

    err = 0;
    isChild = 0;
    ASSERT(window != 0);
    ASSERT(key != 0);
    ASSERT(click != 0);


    ASSERT_STATE(gIT_Open);

    MemoryClear(click, sizeof(ITClick));
    isChild = AsByte(window->parent);
    if (window->controls != 0)
#line 1078
        THROW_ERR(_IT_ItemListHandleKey(window, window->controls, key, click));
    if (!isChild) {
        if (click->window != 0 && click->control != 0) {
#ifdef IT_UNICODE
            if (click->hasLanguage) {
                THROW_ERR(IT_ViewSetLanguageHint(click->window, click->language));
            } else
#endif
            {
#line 1084
                THROW_ERR(_IT_ItemExecute(click->window, click->control, click->link));
            }
        }
#if TARGET_OS_MAC
        if (!click->followed)
            SysBeep(kBeepTicks);
#endif
        if (IT_ViewExists(window) && window->dirty)
#line 1097
            THROW_ERR(_IT_ViewValidate(window));
    }
done:
    return err;
}

/* `event' is kEditUndo to kEditSelectAll */
// FUNCTION: EVNOVA 0x0051b0f7
#line 1107
int32_t _IT_ViewHandleEdit(WindowNode *window, short event, ITClick *click)
{
    int32_t err;
    unsigned char isChild;

    err = 0;
    isChild = 0;
    ASSERT(window != 0);
    ASSERT(click != 0);


    ASSERT_STATE(gIT_Open);

    MemoryClear(click, sizeof(ITClick));
    isChild = AsByte(window->parent);
    if (window->controls != 0 && window->focus->control != 0) {
#line 1129
        THROW_ERR(_IT_ItemListHandleEdit(window->focus->window, window->focus->window->controls,
                                         event, click));
    } else if (window->controls != 0) {

        THROW_ERR(_IT_ItemListHandleEdit(window, window->controls, event, click));
    }
    if (!isChild) {
        if (click->window != 0 && click->control != 0) {
#ifdef IT_UNICODE
            if (click->hasLanguage) {
                THROW_ERR(IT_ViewSetLanguageHint(click->window, click->language));
            } else
#endif
            {
#line 1139
                THROW_ERR(_IT_ItemExecute(click->window, click->control, click->link));
            }
        }

        if (IT_ViewExists(window) && window->dirty)
            THROW_ERR(_IT_ViewValidate(window));
    }
done:
    return err;
}

// FUNCTION: EVNOVA 0x0051b1b1
#line 1154
int32_t _IT_ViewHandleClick(WindowNode *window, ITInputEvent *event, ITClick *click)
{
    unsigned char isChild;
    int32_t err;

    err = 0;
    isChild = 0;
    ASSERT(window != 0);
    ASSERT(event != 0);
    ASSERT(click != 0);


    ASSERT_STATE(gIT_Open);

    MemoryClear(click, sizeof(ITClick));
    isChild = AsByte(window->parent);
    if (window->controls != 0)
#line 1177
        THROW_ERR(_IT_ItemListHandleClick(window, window->controls, event, click));
    if (!isChild) {
        if (click->window != 0 && click->control != 0) {
#ifdef IT_UNICODE
            if (click->hasLanguage) {
                THROW_ERR(IT_ViewSetLanguageHint(click->window, click->language));
            } else
#endif
            {
#line 1183
                THROW_ERR(_IT_ItemExecute(click->window, click->control, click->link));
            }
        }

        if (IT_ViewExists(window) && window->dirty)
            THROW_ERR(_IT_ViewValidate(window));
    }
done:
    return err;
}

/* as a click on the control that holds `item' */
// FUNCTION: EVNOVA 0x0051b248
int32_t _IT_ViewHandleHit(WindowNode *window, void *item, ITClick *click)
{
    int32_t err;
    unsigned char isChild;

    err = 0;
    isChild = 0;
    ASSERT(window != 0);
    ASSERT(item != 0);
    ASSERT(click != 0);
    ASSERT_STATE(gIT_Open);
    MemoryClear(click, sizeof(ITClick));
    isChild = AsByte(window->parent);
    if (window->controls != 0)
        THROW_ERR(_IT_GetObjectItem(window, window->controls, item, &click->window, &click->control));
    if (!isChild) {
        if (click->window != 0 && click->control != 0) {
#ifdef IT_UNICODE
            if (click->hasLanguage) {
                THROW_ERR(IT_ViewSetLanguageHint(click->window, click->language));
            } else
#endif
            {
                THROW_ERR(_IT_ItemExecute(click->window, click->control, click->link));
            }
        }
        if (IT_ViewExists(window) && window->dirty)
            THROW_ERR(_IT_ViewValidate(window));
    }
done:
    return err;
}

// FUNCTION: EVNOVA 0x0051b2ec
#line 1243
int32_t _IT_ViewHandleTest(WindowNode *window, void *item, unsigned char *hit)
{
    int32_t err;

    err = 0;
    ASSERT(window != 0);
    ASSERT(item != 0);
    ASSERT(hit != 0);


    ASSERT_STATE(gIT_Open);

    *hit = 0;
    if (window->controls != 0)
#line 1260
        THROW_ERR(_IT_ItemListHandleTest(window, window->controls, item, hit));
done:
    return err;
}

/* into the root's buffer when it has one, but straight into the window while a control is served; `noBlit'
   keeps the buffer off the screen */
// FUNCTION: EVNOVA 0x0051b31e
#line 1266
int32_t _IT_ViewHandleDraw(WindowNode *window, const ITRect *area, unsigned char noBlit)
{
    int32_t err;
    unsigned char rebuilt;
    WindowNode *root;
    ITPixelInfo info;
    void *saved;
    ITImage *target;
    ITColor back;

    err = 0;
    root = window;
    rebuilt = 0;
    saved = 0;
    ASSERT(window != 0);


    ASSERT_STATE(gIT_Open);

    if (gIT_CurrentItem == 0) {
        for (root = window; root->parent != 0; root = root->parent)
            ;
    }
    if (root->buffer != 0)
#line 1289
        THROW_ERR(DT_ImageLock(root->buffer->pixelsSelf, 0, &info, &rebuilt));
    target = root->buffer != 0 ? root->buffer->portSelf : window->image;


    THROW_IF((saved = DT_GetClipRegion(target)) == 0, kATErrNoMemory);

    THROW_ERR(DT_SetClipRect(target, area ? area : &window->bounds));
    if (window->backdrop != 0) {
        DT_DrawImageTile(target, area, 0, window->backdrop, 0, 0, 0);
    } else {
#line 1302
        THROW_ERR(DT_GetFillBackColor(target, &back));
        THROW_ERR(DT_SetFillBackColor(target, &window->back));
        THROW_ERR(DT_EraseRect(target, &window->bounds));
        THROW_ERR(DT_SetFillBackColor(target, &back));
    }
    if (window->controls != 0)
#line 1325
        THROW_ERR(_IT_ItemListHandleDraw(window, window->controls, area));
    if (saved != 0) {


        THROW_ERR(DT_SetClipRegion(target, saved));
        DT_RegionDispose(saved);
        saved = 0;
    }
    if (root->buffer != 0) {


        if (!noBlit)
            THROW_ERR(DT_SurfaceBlitRects(root->buffer, 1, area ? area : &window->bounds));
        DT_ImageUnlock(root->buffer->pixelsSelf, 0);
    }
#line 1343
    THROW_ERR(DT_AddValidRect(window->image, area ? area : &window->bounds));
done: /* BUG: after an error buffer stays locked */
    if (saved != 0) {
        DT_SetClipRegion(target, saved);
        DT_RegionDispose(saved);
    }
    return err;
}

// FUNCTION: EVNOVA 0x0051b520
#line 1358
int32_t _IT_ViewHandleActivate(WindowNode *window, unsigned char active)
{
    int32_t err;

    err = 0;
    ASSERT(window != 0);


    ASSERT_STATE(gIT_Open);



    if (window->controls != 0)
        THROW_ERR(_IT_ItemListHandleActivate(window, window->controls, active));
done:
    return err;
}

// FUNCTION: EVNOVA 0x0051b549
#line 1381
int32_t _IT_ViewHandleCursor(WindowNode *window, ITInputEvent *event, short *cursor)
{
    int32_t err;

    err = 0;
    ASSERT(window != 0);
    ASSERT(event != 0);
    ASSERT(cursor != 0);


    ASSERT_STATE(gIT_Open);

    if (DT_IsPointInRect(&event->where, &window->bounds))
        *cursor = 0;
    if (window->controls != 0)
        THROW_ERR(_IT_ItemListHandleCursor(window, window->controls, event, cursor));
done:
    return err;
}

/* none, -1 and none when another window has the focus */
// FUNCTION: EVNOVA 0x0051b596
#line 1407
int32_t _IT_ViewGetFocus(WindowNode *window, ITControl **control, int32_t *index, void **item)
{
    int32_t err;

    err = 0;
    ASSERT(window != 0);
    ASSERT(control != 0);
    ASSERT(item != 0);


    ASSERT_STATE(gIT_Open);

    ASSERT_STATE(_IT_ViewValidateFocus(window, 0));

    if (window->focus->window == window) {
        if (control != 0)
            *control = window->focus->control;
        if (index != 0)
            *index = window->focus->index;
        if (item != 0)
            *item = window->focus->item;
    } else {
        if (control != 0)
            *control = 0;
        if (index != 0)
            *index = -1;
        if (item != 0)
            *item = 0;
    }
    return err;
}

/* the old holder may refuse; with `keep' the focus then stays there */
// FUNCTION: EVNOVA 0x0051b60a
#line 1439
int32_t _IT_ViewSetFocus(WindowNode *window, ITControl *control, void *item, unsigned char keep)
{
    WindowNode *owner;
    int32_t err;

    err = 0;
    owner = window;
    ASSERT(window != 0);


    ASSERT_STATE(gIT_Open);

    ASSERT_STATE(_IT_ViewValidateFocus(window, 0));

    if (control != 0 && item == 0 && IndirectGetSize(control->items) != 0) {
        item = *(void **)*control->items;
#line 1458
        THROW_ERR(_IT_GetObjectItem(window, window->controls, item, &owner, &control));
    } else if (item != 0 && control == 0)
#line 1463
        THROW_ERR(_IT_GetObjectItem(window, window->controls, item, &owner, &control));
    while (window->parent != 0)
        window = window->parent;
#line 1470
    ASSERT_STATE(owner != 0);

    ASSERT_STATE(control == 0 || item != 0);

    ASSERT_STATE(control != 0 || item == 0);
    if (owner->controls != 0) {
        if (window->focus->item != 0 && item != window->focus->item) {
            err = _IT_ViewCallback(window->focus->window, 0, window->focus->control, kViewEventBlur);
            if (err == kITErrInvalidData) {
#line 1485
                TRACE_MSG("User has entered invalid data on page");
                err = 0;
                if (keep) {
                    control = window->focus->control;
                    item = window->focus->item;
                }
            }


            THROW_ERR(err);
#line 1498
            THROW_ERR(_IT_ItemCallback(window->focus->window, window->focus->control, kMsgFocus, 0, 0));
            window->focus->window = 0;
            window->focus->control = 0;
            window->focus->item = 0;
            window->focus->index = -1;
        }
#line 1507
        ASSERT_STATE(_IT_ViewValidateFocus(window, 0));
        if (item != 0 && item != window->focus->item) {
#line 1513
            THROW_ERR(_IT_ItemCallback(owner, control, kMsgFocus, item, 0));
            window->focus->window = owner;
            window->focus->control = control;
            window->focus->item = item;
            window->focus->index = _IT_GetItemIndex(owner->controls, control);
#line 1522
            THROW_ERR(_IT_ViewCallback(owner, 0, control, kViewEventFocus));
        }
    }

    if (window->dirty != 0)
        THROW_ERR(_IT_ViewValidate(window));
#line 1531
    ASSERT_STATE(_IT_ViewValidateFocus(window, 0));
done:
    return err;
}

/* wraps; skips the items of `skipWindow' and `skipControl', and with `only' all others; no focus when none
   is left */
// FUNCTION: EVNOVA 0x0051b7fc
#line 1534
int32_t _IT_ViewMoveFocus(WindowNode *window, unsigned char forward, WindowNode *skipWindow,
                  ITControl *skipControl, void *only)
{
    int32_t err;
    ULong i;
    ULong count;
    ULong start;
    void *item;
    ULong j;
    ULong n;
    unsigned char clear;

    err = 0;
    clear = 0;
    ASSERT(window != 0);


    ASSERT_STATE(gIT_Open);

    ASSERT_STATE(_IT_ViewValidateFocus(window, 0));

    while (window->parent != 0)
        window = window->parent;
    if (window->controls != 0 && IndirectGetSize(window->focusables) != 0) {
        i = count = IndirectGetSize(window->focusables) / sizeof(void *);
        if (window->focus->item != 0) {
            for (i = 0; i < count; i++)
                if (((void **)*window->focusables)[i] == window->focus->item)
                    break;
        }
        if (i >= count) {
            i = forward ? count - 1 : 0;
        }
        start = i;
        while (start != (i = (i + count + (forward ? 1 : -1)) % count)) {
            item = ((void **)*window->focusables)[i];
            if (only != 0 && only != item)
                continue;
            if (skipControl != 0) {
                n = IndirectGetSize(skipControl->items) / sizeof(void *);
                for (j = 0; j < n; j++)
                    if (item == ((void **)*skipControl->items)[j])
                        break;
                if (j < n)
                    continue;
            }
            if (skipWindow != 0) {
                n = IndirectGetSize(skipWindow->focusables) / sizeof(void *);
                for (j = 0; j < n; j++)
                    if (item == ((void **)*skipWindow->focusables)[j])
                        break;
                if (j < n)
                    continue;
            }
            break;
        }
        if (start != i) {
#line 1599
            THROW_ERR(_IT_ViewSetFocus(window, 0, ((void **)*window->focusables)[i], 0));
        } else if (skipWindow != 0 || skipControl != 0 || only != 0) {


            THROW_ERR(_IT_ViewSetFocus(window, 0, 0, 1));
        }
    }
#line 1609
    ASSERT_STATE(_IT_ViewValidateFocus(window, 0));
done:
    return err;
}

/* and appends it to `out' */
// FUNCTION: EVNOVA 0x0051b9a9
#line 1618
int32_t _IT_ViewQueryFocus(WindowNode *window, void **out)
{
    int32_t err;

    err = 0;
    ASSERT(window != 0);


    ASSERT_STATE(gIT_Open);

    ASSERT_STATE(_IT_ViewValidateFocus(window, 0));


    THROW_ERR(IndirectSetSize(window->focusables, 0));

    THROW_ERR(_IT_ItemListQueryFocus(window, window->controls, window->focusables));


    if (out != 0)
        THROW_ERR(IndirectAppend(out, window->focusables));
done:
    return err;
}

/* always true: only the debug build reads its checks */
// FUNCTION: EVNOVA 0x0051ba0e
#line 1644
unsigned char _IT_ViewValidateFocus(WindowNode *window, WindowNode *self)
{
    WindowNode *root;
    int32_t err;
    unsigned char found;

    err = 0;
    found = false;
    root = 0;
    ASSERT(window != 0);



    ASSERT_STATE(window->focus != 0);

    ASSERT_STATE(window->focus->root != 0);

    ASSERT_STATE(window->focusables != 0);
    for (root = window; root->parent != 0; root = root->parent)
        ;


    ASSERT_STATE(root == window->focus->root);
    if (self == 0)
        window = root;
    if (window == window->focus->root) {
        if (window->focus->window != 0) {


            ASSERT_STATE(window->focusRecord.control != 0);

            ASSERT_STATE(window->focusRecord.index != -1);

            ASSERT_STATE(window->focusRecord.item != 0);


            ASSERT_STATE(window->focusRecord.control->list == window->focusRecord.window->controls);
        } else {
#line 1686
            ASSERT_STATE(window->focusRecord.control == 0);

            ASSERT_STATE(window->focusRecord.index == -1);

            ASSERT_STATE(window->focusRecord.item == 0);
        }
    } else {
#line 1696
        ASSERT_STATE(window->focusRecord.root == 0);

        ASSERT_STATE(window->focusRecord.window == 0);

        ASSERT_STATE(window->focusRecord.control == 0);

        ASSERT_STATE(window->focusRecord.index == 0);

        ASSERT_STATE(window->focusRecord.item == 0);
    }
#line 1712
    ASSERT_STATE(window != window->focus->window || window->focus->control->proc != IT_FrameHandler);
    found = true;
    return found;
}

// FUNCTION: EVNOVA 0x0051ba41
#line 1726
int32_t _IT_ViewInvalidate(WindowNode *window)
{
    int32_t err;
    ITRect everything;

    err = 0;
    ASSERT(window != 0);

    window->dirty = 1;
    DT_SetRect(&everything, kMinLong, kMinLong, kMaxLong, kMaxLong);
#line 1739
    THROW_ERR(DT_AddInvalidRect(window->image, &everything));
done:
    return err;
}

#ifdef IT_UNICODE
static unsigned short kTitleSepW[] = { ' ', '/', ' ', 0 };
#endif

/* the caption is the title, " / " and the page's title */
// FUNCTION: EVNOVA 0x0051ba8d
#ifdef IT_UNICODE
int32_t _IT_ViewValidate(WindowNode *window)
{
    int32_t err;
    WindowRef hwnd;
    CFStringRef title;
    GrafPtr savedPort;
    RGBColor oldText;
    RGBColor textColor;
    RGBColor oldBack;
    RGBColor backColor;
    unsigned short caption[256];

    err = 0;
    title = 0;
    ASSERT(window != 0);

    if ((hwnd = window->hwnd) != 0)
        THROW_ERR(DT_AddInvalidRect(window->image, &window->bounds));
    if (window->titled) {
        UnicodeCopySafe(caption, window->title, sizeof(caption), -1);
        if (window->page != 0) {
            if (caption[0] != 0 && window->page->title[0] != 0)
                UnicodeAppendSafe(caption, kTitleSepW, sizeof(caption), -1);
            UnicodeAppendSafe(caption, window->page->title, sizeof(caption), -1);
        }
        THROW_IF((title = CFStringCreateFromUnicode(caption, -1)) == 0, kATErrNoMemory);
        TRACE_ERR(SetWindowTitleWithCFString(hwnd, title));
        CFRelease(title);
        title = 0;
        textColor = DT_2SysColor(&window->fore);
        backColor = DT_2SysColor(&window->back);
        GetPortForeColor(GetWindowPort(window->hwnd), &oldText);
        GetWindowContentColor(window->hwnd, &oldBack);
        if (textColor.red != oldText.red || textColor.green != oldText.green || textColor.blue != oldText.blue ||
            backColor.blue != oldBack.blue || backColor.green != oldBack.green || backColor.red != oldBack.red) {
            GetPort(&savedPort);
            SetWindowContentColor(window->hwnd, &backColor);
            SetPortWindowPort(window->hwnd);
            RGBForeColor(&textColor);
            RGBBackColor(&backColor);
            SetPort(savedPort);
        }
    }
    window->dirty = 0;
done:
    if (title != 0)
        CFRelease(title);
    return err;
}
#elif TARGET_OS_MAC
#line 1746
int32_t _IT_ViewValidate(WindowNode *window)
{
    int32_t err = 0;
    GrafPtr savedPort;
    RGBColor oldText;
    RGBColor textColor;
    RGBColor oldBack;
    RGBColor backColor;
#if NOVA_VER <= 10008
    char caption[256] = "";
    char current[256];
    DTSysWindow hwnd = 0;
#else
    DTSysWindow hwnd = 0;
    char current[256];
    char caption[256];
#endif

    ASSERT(window != 0);


    if ((hwnd = window->hwnd) != 0)
        THROW_ERR(DT_AddInvalidRect(window->image, &window->bounds));
    if (window->titled) {
        StringCopySafe(caption, window->title, sizeof(caption));
        if (window->page != 0) {
            if (caption[0] != 0 && window->page->title[0] != 0)
                StringAppendSafe(caption, " / ", sizeof(caption));
            StringAppendSafe(caption, window->page->title, sizeof(caption));
        }
        GetWTitle(hwnd, (unsigned char *)current);
        P2CString((unsigned char *)current);
#if NOVA_VER <= 10008
        if (caption[0] != 0 && StringCompare(caption, current) != 0)
#else
        if (StringCompare(caption, current) != 0)
#endif
            SetWTitle(hwnd, C2PString(caption));
#if !TARGET_API_MAC_CARBON
        if (window->colors == 0) {
            THROW_IF_AS((window->colors = GetResource('wctb', 0)) == 0, ResError(), kATErrNoMemory);
            err = HandToHand(&window->colors);
            if (err != 0) {
                window->colors = 0;
                THROW(kATErrNoMemory);
            }
            HNoPurge(window->colors);
        }
#endif
        textColor = DT_2SysColor(&window->fore);
        backColor = DT_2SysColor(&window->back);
#if TARGET_API_MAC_CARBON
        GetPortForeColor(GetWindowPort(window->hwnd), &oldText);
        GetWindowContentColor(window->hwnd, &oldBack);
#else
        oldText = (*(CTabHandle)window->colors)->ctTable[wTextColor].rgb;
        oldBack = (*(CTabHandle)window->colors)->ctTable[wContentColor].rgb;
#endif
        if (textColor.red != oldText.red || textColor.green != oldText.green || textColor.blue != oldText.blue
            || backColor.blue != oldBack.blue || backColor.green != oldBack.green
            || backColor.red != oldBack.red) {
            GetPort(&savedPort);
#if TARGET_API_MAC_CARBON
            SetWindowContentColor(window->hwnd, &backColor);
            SetPortWindowPort(window->hwnd);
#else
            (*(CTabHandle)window->colors)->ctTable[wTextColor].rgb = textColor;
            (*(CTabHandle)window->colors)->ctTable[wContentColor].rgb = backColor;
            SetWinColor(window->hwnd, (WCTabHandle)window->colors);
            SetPort(window->hwnd);
#endif
            RGBForeColor(&textColor);
            RGBBackColor(&backColor);
            SetPort(savedPort);
        }
    }
    window->dirty = 0;
done:
    return err;
}
#else
int32_t _IT_ViewValidate(WindowNode *window)
{
    int32_t err = 0;
    HWND hwnd;
    HDC dc;
    ULong textColor;
    ULong backColor;
#if NOVA_VER <= 10006
    char caption[256] = "";
    char current[256];
#else
    char current[256];
    char caption[256];
#endif

    hwnd = 0;
    ASSERT(window != 0);

    if ((hwnd = window->hwnd) != 0)
        THROW_ERR(DT_AddInvalidRect(window->image, &window->bounds));
    if (window->titled) {
        StringCopySafe(caption, window->title, sizeof(caption));
        if (window->page != 0) {
            if (caption[0] != 0 && window->page->title[0] != 0)
                StringAppendSafe(caption, " / ", sizeof(caption));
            StringAppendSafe(caption, window->page->title, sizeof(caption));
        }
        GetWindowTextA(hwnd, current, sizeof(current) - 1);
        if (StringCompare(caption, current) != 0)
            THROW_IF_AS(!SetWindowTextA(hwnd, caption), GetLastError(), kATErrNoMemory);
        dc = GetDC(window->hwnd);
        if (dc != 0) {
            textColor = DT_2SysColor(&window->fore);
            backColor = DT_2SysColor(&window->back);
            SetTextColor(dc, textColor);
            SetBkColor(dc, backColor);
            ReleaseDC(window->hwnd, dc);
        }
    }
    window->dirty = 0;
done:
    return err;
}
#endif

/* the callback and the focus holder may refuse with kITErrInvalidData */
// FUNCTION: EVNOVA 0x0051bbec
#line 1861
int32_t _IT_ViewCheckPage(WindowNode *window, unsigned char *may)
{
    int32_t err;

    err = 0;
    ASSERT(window != 0);
    ASSERT(may != 0);

    *may = 1;
    if (window->page != 0) {
        if (*may) {
            err = _IT_ViewCallback(window, window->page, 0, kViewEventLeave);
            if (err == kITErrInvalidData) {
                err = 0;
                *may = 0;
            }
#line 1881
            THROW_ERR(err);
        }
        if (*may) {
            err = _IT_ViewSetFocus(window, 0, 0, 0);
            if (err == kITErrInvalidData) {
                err = 0;
                *may = 0;
            }


            THROW_ERR(err);
        }
    }
done:
    return err;
}

// FUNCTION: EVNOVA 0x0051bc51
#line 1902
void _IT_ViewUnload(WindowNode *window)
{
    int32_t err;

    err = 0;
    ASSERT(window != 0);

    if (window->pages != 0) {
        _IT_PageListDispose(window->pages);
        window->pages = 0;
        window->page = 0;
    }
    if (window->controls != 0) {
        _IT_ItemListDispose(window, window->controls);
        window->controls = 0;
    }
    if (window->backdrop != 0) {
        DT_ImageDispose(window->backdrop);
        window->backdrop = 0;
    }
#if NOVA_VER <= 10008
    if (window->source.root != 0) {
        PT_ParseTreeDispose(window->source.root);
        window->source.root = 0;
        window->source.interfaceElement = 0;
    }
    if (window->source.folder != 0) {
        FT_PathDispose(window->source.folder);
        window->source.folder = 0;
    }
    if (window->source.file != 0) {
        MemoryDeallocate(window->source.file);
        window->source.file = 0;
    }
#else
    _IT_ParseTupleDispose(&window->source);
#endif
#ifdef IT_UNICODE
    if (window->localization != 0) {
        PT_LocalizationDispose(window->localization);
        window->localization = 0;
    }
    window->path[0] = 0;
#endif
}

/* drawing is clipped away meanwhile */
// FUNCTION: EVNOVA 0x0051bcbe
#line 1949
int32_t _IT_ViewGoToPage(WindowNode *window, ITPage *page)
{
    int32_t err = 0;
    int32_t result = 0;
    void *saved = 0;
    ITRect clip = {0, 0, 0, 0};
    unsigned char first = true;

    ASSERT(window != 0);


    ASSERT_STATE(gIT_Open);



    THROW_IF((saved = DT_GetClipRegion(window->image)) == 0, kATErrNoMemory);
    THROW_ERR(DT_SetClipRect(window->image, &clip));
    if (window->page != 0 && window->page != page) {


        THROW_ERR(DT_AddInvalidRect(window->image, &window->bounds));
        if (window->controls != 0)
            _IT_ItemListDispose(window, window->controls);
        window->controls = 0;
        window->page = 0;
    }
    if (page != 0 && page->element != 0 && window->page != page) {
#if NOVA_VER > 10008
        window->page = page;
        THROW_ERR(_IT_ViewCallback(window, page, 0, kViewEventPageOpen));
#endif
#line 1977
        THROW_ERR(DT_AddInvalidRect(window->image, &window->bounds));

        THROW_IF(_IT_ItemListCreate(window, page->element->child) == 0, kATErrNoMemory);
#if NOVA_VER <= 10008
        window->page = page;
#endif
#line 1986
        THROW_ERR(_IT_ViewCallback(window, page, 0, kViewEventPageShown));


        if (gIT_CurrentView == 0 || gIT_CurrentView->focus->control == 0)
            THROW_ERR(_IT_ViewMoveFocus(window, 1, 0, 0, 0));


        THROW_ERR(_IT_ViewPreload(window, page->element->child));
    }


    THROW_ERR(DT_SetClipRegion(window->image, saved));
    DT_RegionDispose(saved);
    saved = 0;

    if (window->dirty)
        THROW_ERR(_IT_ViewValidate(window));
done:
    if (saved != 0) {
        DT_SetClipRegion(window->image, saved);
        DT_RegionDispose(saved);
    }
    return err;
}

/* the controls move along */
// FUNCTION: EVNOVA 0x0051be77
#line 2017
int32_t _IT_ViewSetRect(WindowNode *window, const ITRect *bounds)
{
    int32_t err;
    ULong n;
    ITRect r;

    err = 0;
    ASSERT(window != 0);
    ASSERT(bounds != 0);


    ASSERT_STATE(gIT_Open);

    if (bounds->left != window->bounds.left || bounds->top != window->bounds.top) {
        n = IT_ViewGetItemCount(window);
        while (n--) {
            IT_ViewGetItemRect(window, n, &r);
            DT_RectOffset(&r, bounds->left - window->bounds.left,
                         bounds->top - window->bounds.top);
            IT_ViewSetItemRect(window, n, &r);
        }
    }
    window->bounds = *bounds;
    return err;
}

// FUNCTION: EVNOVA 0x0051bef0
#line 2048
int32_t _IT_ViewSetEnabled(WindowNode *window, unsigned char visible, unsigned char enabled)
{
    ULong n;
    unsigned char on;
    int32_t err;

    err = 0;
    ASSERT(window != 0);


    ASSERT_STATE(gIT_Open);

    window->visible = visible;
    window->enabled = enabled;
    n = IT_ViewGetItemCount(window);
    while (n--) {
        IT_ViewGetItemEnabled(window, n, &on);
        IT_ViewSetItemEnabled(window, n, on);
    }
    return err;
}

// FUNCTION: EVNOVA 0x0051bf40
int32_t _IT_ViewGetItemColor(WindowNode *window, void *item, ITColor *fore, ITColor *back, unsigned char *hit)
{
    int32_t err;

    err = 0;
    ASSERT(window != 0);
    ASSERT(item != 0);
    ASSERT(fore != 0);
    ASSERT(back != 0);
    ASSERT(hit != 0);
    ASSERT_STATE(gIT_Open);
    *hit = 0;
    if (window->controls != 0)
        THROW_ERR(_IT_GetItemColor(window, window->controls, item, fore, back, hit));
done:
    return err;
}

/* no window or control is served meanwhile */
// FUNCTION: EVNOVA 0x0051bf7a
#line 2096
int32_t _IT_ViewCallback(WindowNode *window, ITPage *page, ITControl *control, ULong event)
{
    int32_t err;
    int32_t index;
    void *where;
#if NOVA_VER > 10008
    char buffer[256];
#endif
    char *name;
    WindowNode *savedWindow;
    ITControl *savedControl;

    err = 0;
    index = -1;
#if NOVA_VER <= 10008
    name = 0;
#endif
    where = 0;
    ASSERT(window != 0);


    ASSERT_STATE(gIT_Open);

    ASSERT_STATE(event <= kViewEventReleased);
    if (window->proc != 0) {
        savedWindow = gIT_CurrentView;
        savedControl = gIT_CurrentItem;
        gIT_CurrentView = 0;
        gIT_CurrentItem = 0;
        if (page != 0)
            where = page->name;
        else if (window->page != 0)
            where = window->page->name;
        if (control != 0) {
            index = _IT_GetItemIndex(window->controls, control);
#ifdef IT_UNICODE
            if ((name = _IT_SimpleFindAttribute(control->element, "NAME")) != 0) {
                if (control->element->wide)
                    U2CStringCopySafe(buffer, (unsigned short *)name, sizeof(buffer), -1);
                else
                    StringCopySafe(buffer, name, sizeof(buffer));
            }
#elif NOVA_VER > 10008
            if ((name = _IT_SimpleFindAttribute(control->element, "NAME")) != 0)
                StringCopySafe(buffer, name, sizeof(buffer));
#else
            name = _IT_SimpleFindAttribute(control->element, "NAME");
#endif
        }
#if NOVA_VER <= 10008
        err = window->proc(window, window->refcon, event, where, index, name);
#else
        err = window->proc(window, window->refcon, event, where, index,
                              control != 0 && name != 0 ? buffer : 0);
#endif
#line 2174
        ASSERT_STATE(gIT_CurrentView == 0);

        ASSERT_STATE(gIT_CurrentItem == 0);
        gIT_CurrentView = savedWindow;
        gIT_CurrentItem = savedControl;
    }

    THROW_IF_TEXT(err != 0 && err != kITErrInvalidData, err, "Error handling interface view event");
done:
    return err;
}

/* a PRELOAD element with an IMG or IMAGE attribute; the list is the root's */
// FUNCTION: EVNOVA 0x0051c06e
#line 2183
int32_t _IT_ViewPreload(WindowNode *window, ITElement *root)
{
    int32_t n;
    int32_t err;
    char *src;
    ITPreload *p;
    ITElement *e;
    WindowNode *top;
#if NOVA_VER > 10008
    char name[256];
#endif

    err = 0;
    src = 0;
    n = 0;
    e = 0;
    p = 0;
    ASSERT(window != 0);

    for (top = window; top->parent != 0; top = top->parent)
        ;
    while ((e = _IT_ParseTreeFindNextTag(root, e, "PRELOAD", 1)) != 0) {
        src = _IT_SimpleFindAttribute(e, "SRC");
#ifdef IT_UNICODE
        if (src == 0)
            continue;
        if (e->wide) {
            if (*(unsigned short *)src == 0)
                continue;
            U2CStringCopySafe(name, (unsigned short *)src, sizeof(name), -1);
        } else {
            if (*src == 0)
                continue;
            StringCopySafe(name, src, sizeof(name));
        }
#else
        if (src == 0 || *src == 0)
            continue;
#if NOVA_VER > 10008
        StringCopySafe(name, src, sizeof(name));
#endif
#endif
        if (_IT_SimpleFindAttribute(e, "IMG") == 0 && _IT_SimpleFindAttribute(e, "IMAGE") == 0)
            continue;
#if NOVA_VER <= 10008
        for (p = top->preloads; p != 0 && StringCompare(src, p->name) != 0; p = p->next)
            ;
#else
        for (p = top->preloads; p != 0 && StringCompare(name, p->name) != 0; p = p->next)
            ;
#endif
        if (p == 0) {
#if NOVA_VER <= 10008
#line 2217
            THROW_IF((p = MemoryAllocate(StringGetLength(src) + sizeof(ITPreload))) == 0, kATErrNoMemory);
            MemoryClear(p, sizeof(ITPreload));
            StringCopy(p->name, src);
#else
            THROW_IF((p = MemoryAllocateClear(StringGetLength(name) + sizeof(ITPreload)))
                     == 0, kATErrNoMemory);
            StringCopy(p->name, name);
#endif
            p->next = top->preloads;
            top->preloads = p;
            p->pending = 1;
        }
        p = 0;
    }
done:
    return err;
}

/* a missing file only drops the request */
// FUNCTION: EVNOVA 0x0051c181
#line 2236
int32_t _IT_ViewPreloadIdle(WindowNode *window)
{
    void **data;
    int32_t err;
    ITPreload *p;
    char message[256];

    err = 0;
    p = 0;
    data = 0;
    ASSERT(window != 0);

    for (p = window->preloads; p != 0 && !p->pending; p = p->next)
        ;
    if (p != 0 && p->pending) {
#line 2254
        ASSERT_STATE(p->image == 0);
        err = FT_FileGetFlags((int32_t)window->source.folder, p->name, 0, 0);
        if (err == 0) {
#line 2260
            THROW_ERR(FT_FileLoad((int32_t)window->source.folder, p->name, kChunkMax, 1, &data));

            THROW_ERR(DT_ImageFileLoad(data, &p->image, &p->mask, &p->transparent, 0));
        } else {
            p->pending = 0;
            p->image = 0;
            StringFormatSafe(message, sizeof(message), "Unable to preload image '%s'", p->name);
#line 2274
            THROW_IF_TEXT(err != kFTErrFileNotFound && err != kFTErrBadName && err != kFTErrPathNotFound, err, message);
            TRACE_TEXT(err, message);
            err = 0;
        }
#if NOVA_VER <= 10006
        p->stamp = SystemGetTime();
#else
        p->stamp = TimerGetElapsedSeconds();
#endif
        p->pending = 0;
    }
done:
    if (data != 0)
        IndirectDeallocate(data);
    return err;
}

/* `#anchor' alone names the window's own file; a URL is refused */
// FUNCTION: EVNOVA 0x0051c289
#line 2294
int32_t _IT_ViewDissectLink(WindowNode *window, const char *link, char **file, char **anchor)
{
    char *hash;
    int32_t err;

    err = 0;
    hash = 0;
    ASSERT(window != 0);
    ASSERT(link != 0);
    ASSERT(file != 0);
    ASSERT(anchor != 0);



    ASSERT_STATE(window->source.file != 0 && *window->source.file != 0);

    *file = 0;
    *anchor = 0;
#line 2316
    THROW_IF_TEXT(link != 0 && StringFindString(link, "://") != 0, kITErrUnexpected,
                  "Interface Tool doesn't support network protocols");
    if (link != 0 && *link == '#') {
#line 2322
        THROW_IF((*file = StringDuplicate(window->source.file)) == 0, kATErrNoMemory);
        if (link[1] != 0)
            THROW_IF((*anchor = StringDuplicate(link + 1)) == 0, kATErrNoMemory);
    } else if (link != 0 && *link != 0) {
        hash = StringFindDelimiter(link, "#");
        if (hash != 0) {
#line 2331
            THROW_IF((*file = MemoryAllocate(hash - link + 1)) == 0, kATErrNoMemory);
            if (hash[1] != 0)
                THROW_IF((*anchor = StringDuplicate(hash + 1)) == 0, kATErrNoMemory);
            StringCopySafe(*file, link, hash - link + 1);
        } else {
#line 2338
            THROW_IF((*file = StringDuplicate(link)) == 0, kATErrNoMemory);
        }
    }
done:
    if (err != 0 && *file != 0) {
        MemoryDeallocate(*file);
        *file = 0;
    }
    if (err != 0 && *anchor != 0) {
        MemoryDeallocate(*anchor);
        *anchor = 0;
    }
    return err;
}

#if NOVA_VER > 10008
/* a folder stands for its index.iml; SCRIPT stays raw, LI, BR and P take no end tag */
// FUNCTION: EVNOVA 0x0051c3c1
int32_t _IT_ParseTupleCreate(WindowNode *window, ITSource *source, int32_t where, const char *file,
                  struct ITElement *localization)
{
    int32_t err;
    void **data;
    struct FolderSpec **current;
    FTFileInfo info;
#ifdef IT_UNICODE
    char found[256];
#endif

    err = 0;
    data = 0;
    current = 0;
    ASSERT(source != 0);
#ifdef IT_UNICODE
    window->localization = localization;
    if (localization == 0)
        PT_LocalizationLoad(where, file, &window->localization, &source->root);
    if (window->localization != 0
        && PT_InterfaceLookup(window->localization, window->path, window->languageHint, found, 0, 0, 0, 0) == 0)
        file = found;
    else if (window->localization != 0 && window->languageHint[0] != 0
             && PT_InterfaceLookup(window->localization, window->path, "", found, 0, 0, 0, 0) == 0)
        file = found;
#endif
    if (source->root != 0) {
        THROW_ERR(FT_PathCreate((void *)where, 0, &source->folder));
        THROW_IF((source->file = StringDuplicate(kIndexFile)) == 0, kATErrNoMemory);
    } else {
        THROW_ERR(FT_FileGetFlags(where, file, &info, 1));
        if (info.flags[kFTInfoFolder]) {
            THROW_ERR(FT_PathCreate((void *)where, file, &source->folder));
            err = FT_FileGetFlags((int32_t)source->folder, kIndexFile, &info, 0);
            THROW_IF(err == kFTErrFileNotFound, kITErrNoIndex);
            THROW_ERR(err);
        } else {
            THROW_ERR(FT_PathCreate(0, 0, &current));
            THROW_ERR(FT_PathCurrent((const char *)where, 0));
            THROW_ERR(FT_PathCreate((void *)file, (const char *)kParentFolder, &source->folder));
            THROW_ERR(FT_PathCurrent((const char *)current, 0));
            FT_PathDispose(current);
            current = 0;
        }
        THROW_IF((source->file = StringDuplicate(info.name)) == 0, kATErrNoMemory);
        THROW_ERR(FT_FileLoad((int32_t)source->folder, source->file, kChunkMax, 1, &data));
        if (!IndirectIsNormalizedEncoding(data)) {
#ifndef IT_UNICODE
            THROW_IF(IndirectIsUnicode(data, 0), kITErrNoUnicode);
#endif
            THROW_ERR(IndirectNormalizeEncoding(data, 0));
        }
        THROW_ERR(PT_ParseTreeLoad(data, "SCRIPT", "LI BR P", 0, &source->root));
        IndirectDeallocate(data);
        data = 0;
    }
done:
    if (current != 0) {
        THROW_ERR(FT_PathCurrent((const char *)current, 0));
        FT_PathDispose(current);
    }
    return err;
}

// FUNCTION: EVNOVA 0x0051c5c9
void _IT_ParseTupleDispose(ITSource *source)
{
    int32_t err;

    err = 0;
    ASSERT(source != 0);
    if (source->root != 0) {
        PT_ParseTreeDispose(source->root);
        source->root = 0;
        source->interfaceElement = 0;
    }
    if (source->folder != 0) {
        FT_PathDispose(source->folder);
        source->folder = 0;
    }
    if (source->file != 0) {
        MemoryDeallocate(source->file);
        source->file = 0;
    }
}
#endif

#if TARGET_OS_MAC && !TARGET_API_MAC_CARBON
#define kStubJump 0x207a0004    /* movea.l 4(pc),a0 */
#define kStubJmp 0x4ed0         /* jmp (a0) */

#pragma options align=mac68k
typedef struct WindowDefStub {
    ULong load;
    unsigned short jump;
    int32_t proc;
} WindowDefStub;
#pragma options align=reset

pascal int32_t IT_WindowDefProc(short varCode, WindowPtr hwnd, short message, int32_t param);

int32_t _IT_WindowInstall(WindowNode *window, DTSysWindow hwnd)
{
    int32_t err;
    Handle stub;

    err = 0;
    THROW_IF((stub = NewHandle(sizeof(WindowDefStub))) == 0, kATErrNoMemory);
    HLockHi(stub);
    (*(WindowDefStub **)stub)->load = kStubJump;
    (*(WindowDefStub **)stub)->jump = kStubJmp;
    THROW_IF(((*(WindowDefStub **)stub)->proc = (int32_t)NewWindowDefUPP(IT_WindowDefProc)) == 0, kATErrNoMemory);
    window->tracking = ((WindowPeek)hwnd)->windowDefProc;
    ((WindowPeek)hwnd)->windowDefProc = stub;
done:
    if (err != 0 && stub != 0)
        DisposeHandle(stub);
    return err;
}

pascal int32_t IT_WindowDefProc(short varCode, WindowPtr hwnd, short message, int32_t param)
{
    WindowNode *window;
    WindowDefUPP def;
    int32_t err;

    window = IT_WindowFindView(hwnd);
    def = *(WindowDefUPP *)window->tracking;
    /* presumed: the 68k program keeps a dead test of `message' here; the words are _IT_CheckForMissingWindows' */
    TRACE_IF_TEXT(message == wDispose && !window->closing, kATErrBadState, "DisposeWindow without IT_ViewDispose");
    if (message == wDispose) {
        window->hwnd = 0;
        window->titled = 0;
        if (!window->closing)
            IT_ViewDispose(window);
    }
    return InvokeWindowDefUPP(varCode, hwnd, message, param, def);
}
#endif

#if !TARGET_OS_MAC
// FUNCTION: EVNOVA 0x0051c610
LRESULT __stdcall IT_WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    int32_t result;
    int32_t err;

    err = 0;
    result = 0;
    if (!IT_HandleWinEvent(hwnd, 0, msg, wParam, lParam, &result))
        result = DefWindowProcA(hwnd, msg, wParam, lParam);
    return result;
}

// FUNCTION: EVNOVA 0x0051c664
BOOL __stdcall IT_DialogProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    int32_t handled;
    int32_t err;
    int32_t result;
    WindowNode *window;
    DialogParams *params;
    ITRect r;
    RECT client;

    err = handled = 0;
    result = 0;
    window = 0;
    params = 0;
    switch (msg) {
    case WM_INITDIALOG:
#if NOVA_VER <= 10008
        THROW_IF((window = MemoryAllocate(sizeof(WindowNode))) == 0, kATErrNoMemory);
        MemoryClear(window, sizeof(WindowNode));
#else
        THROW_IF((window = MemoryAllocateClear(sizeof(WindowNode))) == 0, kATErrNoMemory);
#endif
        window->next = gIT_ViewList;
        gIT_ViewList = window;
        window->hwnd = hwnd;
        THROW_IF_AS((window->dc = GetDC(window->hwnd)) == 0, GetLastError(), kATErrNoMemory);
        THROW_IF_AS(!GetClientRect(window->hwnd, &client), GetLastError(), kATErrNoMemory);
        CopySys2DT_Rect(&window->bounds, &client);
        window->titled = 1;
        window->modal = 1;
        window->unbuffered = 1;
        params = (DialogParams *)lParam;
        window->result = params->result;
        THROW_ERR(IT_ViewCreate(kNoHwnd, 0, params->proc, params->refcon, 0, &window));
        THROW_ERR(IT_ViewChange(window, params->folder, params->file, params->path, 0));
        THROW_IF_AS(!GetClientRect(GetDesktopWindow(), &client), GetLastError(), kATErrNoMemory);
        CopySys2DT_Rect(&r, &client);
        DT_RectCenter(&r, &window->frame, &r);
        DT_RectOffset(&r, 0, (client.top - client.bottom) / 6);
        CopyDT_2SysRect(&client, &r);
        THROW_IF_AS(!AdjustWindowRect(&client, WS_CAPTION, 0), GetLastError(), kITErrUnexpected);
        CopySys2DT_Rect(&r, &client);
        MoveWindow(window->hwnd, r.left, r.top, r.right - r.left, r.bottom - r.top, 0);
        SendMessageA(hwnd, DM_REPOSITION, 0, 0);
        THROW_IF_AS(!GetClientRect(window->hwnd, &client), GetLastError(), kITErrUnexpected);
        CopySys2DT_Rect(&window->bounds, &client);
        THROW_IF((window->buffer = DT_SurfaceCreateFromWindow(window->hwnd)) == 0, kATErrNoMemory);
        THROW_ERR(_IT_ViewHandleDraw(window, 0, 0));
        SetForegroundWindow(window->hwnd);
        SetTimer(hwnd, kIdleTimer, kIdleTimerMs, 0);
        break;
    case WM_TIMER:
        if (wParam == kIdleTimer) {
            SystemIdle();
            SetTimer(hwnd, kIdleTimer, kIdleTimerMs, 0);
            break;
        }
        /* any other timer is the window's */
    default:
        IT_HandleWinEvent(hwnd, 0, msg, wParam, lParam, &result);
        if (result != 0)
            handled = 1;
        break;
    }
done:
    return handled; /* BUG: a failed WM_INITDIALOG leaves an empty dialog open */
}
#endif

#if TARGET_API_MAC_CARBON
#line 2413
void _IT_CheckForMissingWindows(WindowNode *window)
{
    static unsigned char recurse;
    int32_t err;
    WindowNode *w;
    WindowRef h;

    err = 0;
    if (recurse == 0) {
        recurse = 1;
        for (w = gIT_ViewList; w != 0; w = w != 0 ? w->next : gIT_ViewList) {
            if (w->hwnd != 0) {
                for (h = GetFrontWindowOfClass(kAllWindowClasses, false); h != 0 && h != w->hwnd; h = GetNextWindow(h))
                    ;
                if (h == 0) {
                    ASSERT_STATE_TEXT(w != gIT_CurrentView, "That view has been disposed already!");

                    ASSERT_STATE_TEXT(w != window, "That view has been disposed already!");

                    TRACE_IF_TEXT(!w->closing, kATErrBadState, "DisposeWindow without IT_ViewDispose");
                    w->hwnd = 0;
                    w->titled = 0;
                    if (!w->closing)
                        IT_ViewDispose(w);
                    w = 0;
                }
            }
        }
        recurse = 0;
    }
}
#endif

#if TARGET_OS_MAC
pascal void _IT_ViewEraseRect(signed char verb, const Rect *r)
{
    int32_t err = 0;

    CHECK_WINDOWS(0);
    if (verb != kQDGrafVerbErase)
        StdRect(verb, r);
}

pascal void _IT_ViewEraseRgn(signed char verb, RgnHandle rgn)
{
    int32_t err = 0;

    CHECK_WINDOWS(0);
    if (verb != kQDGrafVerbErase)
        StdRgn(verb, rgn);
}

pascal Boolean _IT_ModalFilter(DialogPtr dialog, EventRecord *event, short *item)
{
    int32_t err = 0;
    Boolean handled = 0;
    WindowNode *view = 0;
    WindowNode *current = 0;
    WindowPtr hit = 0;
    short cursor;
#if TARGET_API_MAC_CARBON
    WindowPtr window = GetDialogWindow(dialog);
#endif

#if TARGET_API_MAC_CARBON
    if ((view = IT_WindowFindView(window)) != 0) {
#else
    if ((view = IT_WindowFindView(dialog)) != 0) {
#endif
        current = view;
        if (event->what == mouseDown) {
            FindWindow(event->where, &hit);
#if TARGET_API_MAC_CARBON
            if (hit != window)
#else
            if (hit != dialog)
#endif
                SysBeep(kBeepTicks);
        }
        cursor = -1;
        IT_HandleMacEvent(event, 0, &cursor);
        if (cursor != -1)
            IT_SetCursor(cursor);
        if (!IT_ViewExists(view))
            *item = 1;
        handled = 1;
    }
    return handled;
}

void _IT_SoundDispose(unsigned char wait)
{
    ITSoundNode *node;
    ITSoundNode **link;

    link = &gIT_SoundList;
    while (*link != 0) {
        node = *link;
        while (!node->done && wait)
            SystemIdle();
        if (node->done) {
            if (node->channel != 0) {
                SndDisposeChannel(node->channel, true);
                node->channel = 0;
            }
            if (node->callback != 0) {
                DisposeSndCallBackUPP(node->callback);
                node->callback = 0;
            }
            if (node->sound != 0) {
                DisposeHandle(node->sound);
                node->sound = 0;
            }
            *link = (*link)->next;
            MemoryDeallocate(node);
            node = 0;
            link = 0;
        }
        link = link != 0 ? &(*link)->next : &gIT_SoundList;
    }
}
#endif
