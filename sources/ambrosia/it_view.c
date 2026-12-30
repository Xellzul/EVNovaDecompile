/* the window records and their events */

#include "burgertypes.h"
#include "burgerplat.h"
#include "burger.h"
#include "ambrosia.h"
#include "win32.h"
#include "ittoolkit.h"

int32_t _IT_ViewChange(void *windowRef, struct FolderSpec **folder, const char *file,
                  const char *path, const char *anchor, void *localization);
int32_t _IT_ParseTupleCreate(WindowNode *window, ITSource *source, int32_t where, const char *file,
                  struct ITElement *localization);
void _IT_ParseTupleDispose(ITSource *source);
int32_t _IT_ViewPreloadIdle(WindowNode *window);
int32_t _IT_ViewPreload(WindowNode *window, ITElement *root);
int32_t _IT_ViewCheckPage(WindowNode *window, unsigned char *may);
int32_t _IT_ViewGoToPage(WindowNode *window, ITPage *page);
unsigned char IT_ViewExists(void *windowRef);
BOOL __stdcall IT_DialogProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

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

/* the dialog procedure's creation parameter */
typedef struct DialogParams {
    void *folder;
    const char *file;
    const char *path;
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

/* with kNoHwnd the record in `*out' is set up again; a child shares its root's port image */
// FUNCTION: EVNOVA 0x0051a4ee
int32_t IT_ViewCreate(DTSysWindow hwnd, ITRect *bounds, ITWindowProc proc, int32_t refcon,
                          void *script, WindowNode **out)
{
    int32_t err;
    WindowNode *window;
    WindowNode *root;
    RECT client;

    err = 0;
    window = 0;
    root = 0;
    ASSERT(hwnd != 0);
    ASSERT(out != 0);

    ASSERT_STATE(gIT_Open);

    ASSERT_STATE_TEXT(script == 0, "Cannot attach JavaScript contexts to Interface_Tool LITE");

    if (hwnd == kNoHwnd) {
        ASSERT(*out != 0);
        window = *out;
        hwnd = window->hwnd;
    } else {
        *out = 0;
        THROW_IF((window = MemoryAllocateClear(sizeof(WindowNode))) == 0, kATErrNoMemory);
        window->next = gIT_ViewList;
        gIT_ViewList = window;
        window->parent = gIT_CurrentView;
        window->hwnd = hwnd;
        THROW_IF_AS((window->dc = GetDC(window->hwnd)) == 0, GetLastError(), kATErrNoMemory);
        THROW_IF_AS(!GetClientRect(window->hwnd, &client), GetLastError(), kATErrNoMemory);
        if (bounds != 0)
            window->bounds = *bounds;
        else
            CopySys2DT_Rect(&window->bounds, &client);
    }
    window->fore = gDT_ColorBlack;
    window->back = gDT_ColorWhite;
    window->visible = 1;
    window->enabled = 1;
    window->dirty = 1;
    window->proc = proc;
    window->refcon = refcon;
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
        THROW_IF((window->image = DT_ContextCreate(window->hwnd, 0)) == 0, kATErrNoMemory);
    }
    if (window->parent == 0 && !window->unbuffered) {
        THROW_IF((window->buffer = DT_SurfaceCreateFromWindow(window->hwnd)) == 0, kATErrNoMemory);
    }

    THROW_ERR(_IT_ViewCallback(window, 0, 0, kViewEventCreate));
done:
    if (err != 0 && window != 0 && !window->titled) {
        IT_ViewDispose(window);
        window = 0;
    }
    *out = window;
    return err;
}

/* a page in a window of its own; if `bounds' is NULL, as large as the page, in the middle of the screen */
int32_t IT_ViewCreateParam(const char *title, unsigned char closeBox, unsigned char show,
                          ITRect *bounds, WindowNode *spare, void *folder, const char *file,
                          const char *path, const char *anchor, ITWindowProc proc, int32_t refcon,
                          void *script, WindowNode **out)
{
    int32_t err;
    ULong style;
    WindowNode *window;
    ITRect client;
    DTSysRect rect;
    int32_t offset;
    unsigned char draw;

    err = 0;
    window = 0;
    style = 0;
    ASSERT(out != 0);

    ASSERT_STATE(gIT_Open);

    ASSERT_STATE_TEXT(script == 0, "Cannot attach JavaScript contexts to Interface_Tool LITE");

    *out = 0;
    THROW_IF((window = MemoryAllocateClear(sizeof(WindowNode))) == 0, kATErrNoMemory);
    window->next = gIT_ViewList;
    gIT_ViewList = window;
    window->parent = gIT_CurrentView;
    THROW_IF_AS(!GetClientRect(GetDesktopWindow(), &rect), GetLastError(), kATErrNoMemory);
    CopySys2DT_Rect(&client, &rect);
    if (bounds != 0) {
        CopyDT_2SysRect(&rect, bounds);
    } else {
        window->unbuffered = 1;
        SetRect(&rect, kOffScreen, kOffScreen, kOffScreen + 300, kOffScreen + 400); /* the interface sets its own size */
    }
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
    CopySys2DT_Rect(&window->bounds, &rect);
    window->titled = 1;
    THROW_ERR(IT_ViewCreate(kNoHwnd, 0, proc, refcon, script, &window));
    THROW_ERR(IT_ViewChange(window, folder, file, path, anchor));
    if (window->unbuffered) {
        offset = (client.top - client.bottom) / 6;
        DT_RectCenter(&client, &window->frame, &client);
        if (title == kNoTitleBar)
            DT_RectOffset(&client, 0, offset);
        CopyDT_2SysRect(&rect, &client);
        THROW_IF_AS(!AdjustWindowRect(&rect, style, 0), GetLastError(), kITErrUnexpected);
        CopySys2DT_Rect(&client, &rect);
        MoveWindow(window->hwnd, client.left, client.top, client.right - client.left,
                   client.bottom - client.top, 0);
        THROW_IF_AS(!GetClientRect(window->hwnd, &rect), GetLastError(), kATErrNoMemory);
        CopySys2DT_Rect(&window->bounds, &rect);
    }
    if (window->parent == 0 && window->unbuffered) {
        THROW_IF((window->buffer = DT_SurfaceCreateFromWindow(window->hwnd)) == 0, kATErrNoMemory);
    }
    if (show) {
        draw = AsByte(window->buffer != 0);
        if (draw) {
            THROW_ERR(_IT_ViewHandleDraw(window, 0, 0));
        }
        ShowWindow(window->hwnd, SW_SHOWNORMAL);
        SelectClipRgn(window->dc, 0);
        if (!draw) {
            THROW_ERR(_IT_ViewHandleDraw(window, 0, 0));
        } else {
            THROW_ERR(DT_SurfaceBlitRects(window->buffer, 1, &window->bounds));
            THROW_ERR(DT_AddValidRect(window->image, &window->bounds));
        }
    }
done:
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
int32_t IT_ViewCreateModal(void *folder, const char *file, const char *path, ITWindowProc proc,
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
    params.path = path;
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

    ASSERT(windowRef != 0);
    ASSERT_STATE(gIT_Open);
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
        if ((value = _IT_SimpleFindAttribute(window->source.interfaceElement, "TITLE")) != 0)
            StringCopySafe(window->title, value, sizeof(window->title));
        if ((value = _IT_SimpleFindAttribute(window->source.interfaceElement, "FGCOLOR")) != 0)
            window->fore = _IT_ParseAttributeGetColor(window->source.interfaceElement->wide, value);
        if ((value = _IT_SimpleFindAttribute(window->source.interfaceElement, "BGCOLOR")) != 0)
            window->back = _IT_ParseAttributeGetColor(window->source.interfaceElement->wide, value);
        if ((value = _IT_SimpleFindAttribute(window->source.interfaceElement, "BACKGROUND")) != 0) {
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
int32_t IT_ViewChange(void *window, struct FolderSpec **folder, const char *file,
                          const char *path, const char *anchor)
{
    return _IT_ViewChange(window, folder, file, path, anchor, 0);
}

// FUNCTION: EVNOVA 0x0051ad74
int32_t IT_ViewGoToPage(void *windowRef, const char *name)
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

    THROW_ERR(_IT_ViewCheckPage(window, &may));
    if (may) {
        page = _IT_GetPageByName(window->pages, name);
        THROW_ERR(_IT_ViewGoToPage(window, page));
    }
    THROW_ERR(_IT_ViewValidate(window));
done:
    return err;
}

// FUNCTION: EVNOVA 0x0051add8
void IT_ViewDispose(void *windowRef)
{
    WindowNode *window = windowRef;
    int32_t err;
    ControlType *type;
    ITPreload *preload;
    WindowNode **link;

    err = 0;
    ASSERT(windowRef != 0);

    ASSERT_STATE(gIT_Open);

    ASSERT_STATE(gIT_CurrentView != window);

    if (window->hwnd != 0 && window->titled) {
        ShowWindow(window->hwnd, SW_HIDE);
    }
    TRACE_ERR(_IT_ViewCallback(window, window->page, 0, kViewEventLeave));

    TRACE_ERR(_IT_ViewCallback(window, 0, 0, kViewEventClose));
    _IT_ViewUnload(window);
    if (window->hwnd != 0 && window->titled) {
        window->closing = 1;
        if (window->modal)
            TRACE_IF_TEXT(!EndDialog(window->hwnd, 0), GetLastError(), 0);
        else
            TRACE_IF_TEXT(!DestroyWindow(window->hwnd), GetLastError(), 0);
        window->closing = 0;
    }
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
        if (preload->mask != 0)
            DT_ImageDispose(preload->mask);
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
unsigned char IT_ViewExists(void *windowRef)
{
    WindowNode *window = windowRef;
    WindowNode *w;
    int32_t err;

    err = 0;
    w = 0;
    ASSERT(window != 0);

    for (w = gIT_ViewList; w != 0 && w != window; w = w->next)
        ;
    return AsByte(w != 0);
}

/* a titled window first, then a child, then any */
// FUNCTION: EVNOVA 0x0051af7d
WindowNode *IT_WindowFindView(DTSysWindow hwnd)
{
    WindowNode *w;
    int32_t err;

    err = 0;
    w = 0;
    ASSERT(hwnd != 0);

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

/* a root window also preloads one image every kPreloadGap */
// FUNCTION: EVNOVA 0x0051afd6
int32_t _IT_ViewHandleIdle(WindowNode *window)
{
    int32_t err;
    ULong elapsed;

    err = 0;
    ASSERT(window != 0);

    ASSERT_STATE(gIT_Open);

    if (window->page != 0)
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
        THROW_ERR(_IT_ItemListHandleKey(window, window->controls, key, click));
    if (!isChild) {
        if (click->window != 0 && click->control != 0) {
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

/* `event' is kEditUndo to kEditSelectAll */
// FUNCTION: EVNOVA 0x0051b0f7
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
        THROW_ERR(_IT_ItemListHandleEdit(window->focus->window, window->focus->window->controls,
                                         event, click));
    } else if (window->controls != 0) {

        THROW_ERR(_IT_ItemListHandleEdit(window, window->controls, event, click));
    }
    if (!isChild) {
        if (click->window != 0 && click->control != 0) {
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

// FUNCTION: EVNOVA 0x0051b1b1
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
        THROW_ERR(_IT_ItemListHandleClick(window, window->controls, event, click));
    if (!isChild) {
        if (click->window != 0 && click->control != 0) {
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
        THROW_ERR(_IT_ItemListHandleTest(window, window->controls, item, hit));
done:
    return err;
}

/* into the root's buffer when it has one, but straight into the window while a control is served; `noBlit'
   keeps the buffer off the screen */
// FUNCTION: EVNOVA 0x0051b31e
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
        THROW_ERR(DT_ImageLock(root->buffer->pixelsSelf, 0, &info, &rebuilt));
    target = root->buffer != 0 ? root->buffer->portSelf : window->image;

    THROW_IF((saved = DT_GetClipRegion(target)) == 0, kATErrNoMemory);

    THROW_ERR(DT_SetClipRect(target, area ? area : &window->bounds));
    if (window->backdrop != 0) {
        DT_DrawImageTile(target, area, 0, window->backdrop, 0, 0, 0);
    } else {
        THROW_ERR(DT_GetFillBackColor(target, &back));
        THROW_ERR(DT_SetFillBackColor(target, &window->back));
        THROW_ERR(DT_EraseRect(target, &window->bounds));
        THROW_ERR(DT_SetFillBackColor(target, &back));
    }
    if (window->controls != 0)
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
    THROW_ERR(DT_AddValidRect(window->image, area ? area : &window->bounds));
done: /* BUG: after an error buffer stays locked */
    if (saved != 0) {
        DT_SetClipRegion(target, saved);
        DT_RegionDispose(saved);
    }
    return err;
}

// FUNCTION: EVNOVA 0x0051b520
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
        THROW_ERR(_IT_GetObjectItem(window, window->controls, item, &owner, &control));
    } else if (item != 0 && control == 0)
        THROW_ERR(_IT_GetObjectItem(window, window->controls, item, &owner, &control));
    while (window->parent != 0)
        window = window->parent;
    ASSERT_STATE(owner != 0);

    ASSERT_STATE(control == 0 || item != 0);

    ASSERT_STATE(control != 0 || item == 0);
    if (owner->controls != 0) {
        if (window->focus->item != 0 && item != window->focus->item) {
            err = _IT_ViewCallback(window->focus->window, 0, window->focus->control, kViewEventBlur);
            if (err == kITErrInvalidData) {
                TRACE_MSG("User has entered invalid data on page");
                err = 0;
                if (keep) {
                    control = window->focus->control;
                    item = window->focus->item;
                }
            }

            THROW_ERR(err);
            THROW_ERR(_IT_ItemCallback(window->focus->window, window->focus->control, kMsgFocus, 0, 0));
            window->focus->window = 0;
            window->focus->control = 0;
            window->focus->item = 0;
            window->focus->index = -1;
        }
        ASSERT_STATE(_IT_ViewValidateFocus(window, 0));
        if (item != 0 && item != window->focus->item) {
            THROW_ERR(_IT_ItemCallback(owner, control, kMsgFocus, item, 0));
            window->focus->window = owner;
            window->focus->control = control;
            window->focus->item = item;
            window->focus->index = _IT_GetItemIndex(owner->controls, control);
            THROW_ERR(_IT_ViewCallback(owner, 0, control, kViewEventFocus));
        }
    }

    if (window->dirty != 0)
        THROW_ERR(_IT_ViewValidate(window));
    ASSERT_STATE(_IT_ViewValidateFocus(window, 0));
done:
    return err;
}

/* wraps; skips the items of `skipWindow' and `skipControl', and with `only' all others; no focus when none
   is left */
// FUNCTION: EVNOVA 0x0051b7fc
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
            THROW_ERR(_IT_ViewSetFocus(window, 0, ((void **)*window->focusables)[i], 0));
        } else if (skipWindow != 0 || skipControl != 0 || only != 0) {

            THROW_ERR(_IT_ViewSetFocus(window, 0, 0, 1));
        }
    }
    ASSERT_STATE(_IT_ViewValidateFocus(window, 0));
done:
    return err;
}

/* and appends it to `out' */
// FUNCTION: EVNOVA 0x0051b9a9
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
            ASSERT_STATE(window->focusRecord.control == 0);

            ASSERT_STATE(window->focusRecord.index == -1);

            ASSERT_STATE(window->focusRecord.item == 0);
        }
    } else {
        ASSERT_STATE(window->focusRecord.root == 0);

        ASSERT_STATE(window->focusRecord.window == 0);

        ASSERT_STATE(window->focusRecord.control == 0);

        ASSERT_STATE(window->focusRecord.index == 0);

        ASSERT_STATE(window->focusRecord.item == 0);
    }
    ASSERT_STATE(window != window->focus->window || window->focus->control->proc != IT_FrameHandler);
    found = true;
    return found;
}

// FUNCTION: EVNOVA 0x0051ba41
int32_t _IT_ViewInvalidate(WindowNode *window)
{
    int32_t err;
    ITRect everything;

    err = 0;
    ASSERT(window != 0);

    window->dirty = 1;
    DT_SetRect(&everything, kMinLong, kMinLong, kMaxLong, kMaxLong);
    THROW_ERR(DT_AddInvalidRect(window->image, &everything));
done:
    return err;
}

/* the caption is the title, " / " and the page's title */
// FUNCTION: EVNOVA 0x0051ba8d
int32_t _IT_ViewValidate(WindowNode *window)
{
    int32_t err = 0;
    HWND hwnd;
    HDC dc;
    ULong textColor;
    ULong backColor;
    char current[256];
    char caption[256];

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

/* the callback and the focus holder may refuse with kITErrInvalidData */
// FUNCTION: EVNOVA 0x0051bbec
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
    _IT_ParseTupleDispose(&window->source);
}

/* drawing is clipped away meanwhile */
// FUNCTION: EVNOVA 0x0051bcbe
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
        window->page = page;
        THROW_ERR(_IT_ViewCallback(window, page, 0, kViewEventPageOpen));
        THROW_ERR(DT_AddInvalidRect(window->image, &window->bounds));

        THROW_IF(_IT_ItemListCreate(window, page->element->child) == 0, kATErrNoMemory);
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
int32_t _IT_ViewCallback(WindowNode *window, ITPage *page, ITControl *control, ULong event)
{
    int32_t err;
    int32_t index;
    void *where;
    char buffer[256];
    char *name;
    WindowNode *savedWindow;
    ITControl *savedControl;

    err = 0;
    index = -1;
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
            if ((name = _IT_SimpleFindAttribute(control->element, "NAME")) != 0)
                StringCopySafe(buffer, name, sizeof(buffer));
        }
        err = window->proc(window, window->refcon, event, where, index,
                              control != 0 && name != 0 ? buffer : 0);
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
int32_t _IT_ViewPreload(WindowNode *window, ITElement *root)
{
    int32_t n;
    int32_t err;
    char *src;
    ITPreload *p;
    ITElement *e;
    WindowNode *top;
    char name[256];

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
        if (src == 0 || *src == 0)
            continue;
        StringCopySafe(name, src, sizeof(name));
        if (_IT_SimpleFindAttribute(e, "IMG") == 0 && _IT_SimpleFindAttribute(e, "IMAGE") == 0)
            continue;
        for (p = top->preloads; p != 0 && StringCompare(name, p->name) != 0; p = p->next)
            ;
        if (p == 0) {
            THROW_IF((p = MemoryAllocateClear(StringGetLength(name) + sizeof(ITPreload)))
                     == 0, kATErrNoMemory);
            StringCopy(p->name, name);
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
        ASSERT_STATE(p->image == 0);
        err = FT_FileGetFlags((int32_t)window->source.folder, p->name, 0, 0);
        if (err == 0) {
            THROW_ERR(FT_FileLoad((int32_t)window->source.folder, p->name, kChunkMax, 1, &data));

            THROW_ERR(DT_ImageFileLoad(data, &p->image, &p->mask, &p->transparent, 0));
        } else {
            p->pending = 0;
            p->image = 0;
            StringFormatSafe(message, sizeof(message), "Unable to preload image '%s'", p->name);
            THROW_IF_TEXT(err != kFTErrFileNotFound && err != kFTErrBadName && err != kFTErrPathNotFound, err, message);
            TRACE_TEXT(err, message);
            err = 0;
        }
        p->stamp = TimerGetElapsedSeconds();
        p->pending = 0;
    }
done:
    if (data != 0)
        IndirectDeallocate(data);
    return err;
}

/* `#anchor' alone names the window's own file; a URL is refused */
// FUNCTION: EVNOVA 0x0051c289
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
    THROW_IF_TEXT(link != 0 && StringFindString(link, "://") != 0, kITErrUnexpected,
                  "Interface Tool doesn't support network protocols");
    if (link != 0 && *link == '#') {
        THROW_IF((*file = StringDuplicate(window->source.file)) == 0, kATErrNoMemory);
        if (link[1] != 0)
            THROW_IF((*anchor = StringDuplicate(link + 1)) == 0, kATErrNoMemory);
    } else if (link != 0 && *link != 0) {
        hash = StringFindDelimiter(link, "#");
        if (hash != 0) {
            THROW_IF((*file = MemoryAllocate(hash - link + 1)) == 0, kATErrNoMemory);
            if (hash[1] != 0)
                THROW_IF((*anchor = StringDuplicate(hash + 1)) == 0, kATErrNoMemory);
            StringCopySafe(*file, link, hash - link + 1);
        } else {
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

/* a folder stands for its index.iml; SCRIPT stays raw, LI, BR and P take no end tag */
// FUNCTION: EVNOVA 0x0051c3c1
int32_t _IT_ParseTupleCreate(WindowNode *window, ITSource *source, int32_t where, const char *file,
                  struct ITElement *localization)
{
    int32_t err;
    void **data;
    struct FolderSpec **current;
    FTFileInfo info;

    err = 0;
    data = 0;
    current = 0;
    ASSERT(source != 0);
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
            THROW_IF(IndirectIsUnicode(data, 0), kITErrNoUnicode);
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
        THROW_IF((window = MemoryAllocateClear(sizeof(WindowNode))) == 0, kATErrNoMemory);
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
