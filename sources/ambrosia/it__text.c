/* TEXTBOX: a read-only rich edit with links, or a plain EDIT */

#include "burgertypes.h"
#include "burgerplat.h"
#include "burger.h"
#include "ambrosia.h"
#include "ittoolkit.h"
#include "win32.h"
#include "richedit.h"

/* a run of one style, for the rich edit and for the plain EDIT */
typedef struct ITTextFormat {
    CHARFORMATA cf;
    LOGFONTA lf;
} ITTextFormat;

/* a followable run of the text: characters [start, start + length) and where it goes */
typedef struct ITTextLink {
    ULong start;
    ULong length;
    char *href;
} ITTextLink;

/* the control's data handle */
typedef struct ITTextBox {
    ITColor fore;
    ITColor back;
    ITColor link;
    unsigned char foreSet;
    unsigned char backSet;
    unsigned char editable;
    unsigned char wide;
    unsigned char single;      /* SINGLE, or too low for two lines */
    int32_t align;
    unsigned char aligned;
    unsigned char allow[256];  /* the characters accepted */
    ITRect bounds;
    unsigned char focused;
    unsigned char active;
    unsigned char visible;
    unsigned char enabled;
    void **links;              /* ITTextLink */
    HWND edit;
    HFONT font;                /* the plain EDIT's */
    int32_t depth;             /* the bitmaps' bits a pixel */
    RECT maskRect;
    HDC textDC;
    HDC maskDC;
    HBITMAP textBitmap;
    HGDIOBJ oldTextBitmap;
    HBITMAP maskBitmap;
    HGDIOBJ oldMaskBitmap;
} ITTextBox;

#define HAS_TEXT(t)         ((t)->edit != 0)
#define TEXT_EMPTY(p)       (*(const char *)(p) == 0)
#define KEEP_WIDE           0
#define kLineEnd            "\r\n"
#define kListItem           "\n\225 "
#define kFirstChildId       9900
#define kTwipsPerInch       1440

unsigned char gIT_ControlsOpen;                  /* 0x00870e0b */
unsigned char gIT_IsRich2;                       /* 0x00870e05 */
HMODULE gRichEdit;                               /* 0x00870704 */

int32_t IT_TextBoxMakeBuffers(ITTextBox *tb);
int32_t IT_TextBoxPaint(ITTextBox *tb, void *dc);
void IT_TextBoxFreeBuffers(ITTextBox *tb);

static int32_t _IT_TextAttach(void *hwnd, void *dc, ITTextBox *tb);
static int32_t _IT_TextFormat(void *hwnd, void *dc, ITTextBox *tb, void *ref, const char *face,
                  int32_t size, int32_t style, const ITColor *color, ULong order);
static int32_t _IT_TextPretty(void **out, unsigned char wideOut, const char *text, unsigned char wide,
                  unsigned char collapse, unsigned char afterSpace);
static int32_t _IT_TextCheck(void *hwnd, void *dc, ITTextBox *tb, DTSysPoint *pt, unsigned char track,
                  ITClick *click);
static void _IT_HiliteLink(void *hwnd, void *dc, ITTextBox *tb, const ITRect *r1, const ITRect *r2,
                  const ITRect *r3);

/* what ALLOW may name */
static char gAllowableChars[] =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz `1234567890~!@#$%^&*()-=_+[]\\{}|;':\",./<>?";

/* goes on until a child has the id in `*probe', which then becomes 0 */
// FUNCTION: EVNOVA 0x00521fd0
BOOL __stdcall IT_EditIdEnumProc(HWND child, LPARAM probe)
{
    int32_t *id;

    id = (int32_t *)probe;
    if (*id == GetDlgCtrlID(child))
        *id = 0;
    return AsByte(*id != 0);
}

// FUNCTION: EVNOVA 0x00521ff9
int32_t IT_FindFreeChildId(HWND parent)
{
    int32_t id;
    int32_t probe;

    id = kFirstChildId;
    /* BUG: probe starts at 0 and is overwritten after the first enumeration whatever it
       found, so the answer is always kFirstChildId + 1 */
    for (probe = 0; probe == 0; probe = ++id)
        EnumChildWindows(parent, IT_EditIdEnumProc, (int32_t)&probe);
    return probe;
}

// FUNCTION: EVNOVA 0x00522033
int32_t IT_EditTextLength(HWND edit, unsigned char richEdit20)
{
    GETTEXTLENGTHEX how = { GTL_PRECISE, 0 };

    if (richEdit20)
        return SendMessageA(edit, EM_GETTEXTLENGTHEX, (unsigned int)&how, 0);
    return SendMessageA(edit, WM_GETTEXTLENGTH, 0, 0);
}

/* a RichEdit 2.0 packs it into the answer, a 1.0 wants a POINTL */
// FUNCTION: EVNOVA 0x00522079
POINT IT_EditCharPos(HWND edit, ULong index, unsigned char richEdit20)
{
    POINT pt;
    ULong pos;

    if (richEdit20) {
        pos = SendMessageA(edit, EM_POSFROMCHAR, index, 0);
        pt.y = (pos >> 16) & 0xffff;
        pt.x = pos & 0xffff;
    } else {
        SendMessageA(edit, EM_POSFROMCHAR, (unsigned int)&pt, index);
    }
    return pt;
}

// FUNCTION: EVNOVA 0x005220d0
int32_t IT_TextHandler(void *hwnd, void *dc, ITElement *element, void **data, ULong msg, void *a,
                          void *b)
{
    ITTextBox *tb;
    int32_t err;
    unsigned char wide;
    void *value; /* narrow or wide text */
    ULong n;
    DTSysRect r;
    DTSysPoint pt;
    ULong i;
    POINT origin;
    ITClick click;
    unsigned char update;

    tb = *(ITTextBox **)data;
    wide = 0;
    err = 0;
    update = 0;
    ASSERT(data != 0);
    ASSERT(*data != 0);
    ASSERT_STATE(msg != kMsgCreate || IndirectGetSize(data) == 0);

    ASSERT_STATE(msg == kMsgCreate || IndirectGetSize(data) != 0);
    switch (msg) {
    case kMsgCreate:
        THROW_ERR(IndirectSetSize(data, sizeof(ITTextBox)));
        IndirectSetLock(data, 1);
        tb = *data;
        MemoryClear(*data, sizeof(ITTextBox));
        tb->fore = gDT_ColorBlack;
        tb->back = gDT_ColorWhite;
        tb->link = DT_GetColorARGB(kLinkColour);
        tb->enabled = 1;
        tb->visible = 1;
        tb->active = 1;
        tb->focused = 0;
        tb->wide = wide;
        tb->aligned = IT_ItemCallbackGetAlign(&tb->align);
        if ((value = IT_ItemCallbackGetParam("EDITABLE", 0)) != 0)
            tb->editable = IT_ItemCallbackGetFlag(value);
        if ((value = IT_ItemCallbackGetParam("FGCOLOR", 1)) != 0) {
            tb->fore = IT_ItemCallbackGetColor(value);
            tb->foreSet = 1;
        }
        if ((value = IT_ItemCallbackGetParam("BGCOLOR", 1)) != 0) {
            tb->back = IT_ItemCallbackGetColor(value);
            tb->backSet = 1;
        }
        if ((value = IT_ItemCallbackGetParam("ALLOW", 0)) != 0) {
            MemoryClear(tb->allow, sizeof(tb->allow));
            while ((i = *((unsigned char *)value)++) != 0) {
                for (n = 0; gAllowableChars[n] != 0 && gAllowableChars[n] != i; n++)
                    ;
                tb->allow[i] = AsByte(gAllowableChars[n]);
            }
        } else {
            MemoryFill(tb->allow, 1, sizeof(tb->allow));
        }
        break;
    case kMsgOpen:
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);

        THROW_ERR(_IT_TextAttach(hwnd, dc, tb));
        break;
    case kMsgClose:
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        if (tb->links != 0) {
            n = IndirectGetSize(tb->links) / sizeof(ITTextLink);
            for (i = 0; i < n; i++) {
                char *href = ((ITTextLink *)*tb->links)[i].href;

                if (href != 0)
                    MemoryDeallocate(href);
            }
            IndirectDeallocate(tb->links);
            tb->links = 0;
        }
        IT_TextBoxFreeBuffers(tb);
        if (tb->edit != 0)
            DestroyWindow(tb->edit);
        tb->edit = 0;
        if (tb->font != 0)
            DeleteObject(tb->font);
        tb->font = 0;
        break;
    case kMsgDispose:
        IndirectSetLock(data, 0);
        TRACE_ERR(IndirectSetSize(data, 0));
        break;
    case kMsgHitTest:
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        ASSERT(a != 0);
        ASSERT(b != 0);
        ASSERT_STATE(HAS_TEXT(tb));
        if (tb->edit == a)
            *(unsigned char *)b = 1;
        break;
    case kMsgClick:
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        ASSERT(a != 0);
        ASSERT(b != 0);
        if (!DT_IsRectEmpty(&tb->bounds) && DT_IsPointInRect(&((ITInputEvent *)a)->where, &tb->bounds))
            *(unsigned char *)b = 1;
        break;
    case kMsgPaint:
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        if (tb->edit != 0) {
            HDC windowDC;

            windowDC = GetDC(hwnd);
            SetViewportOrgEx(dc, tb->bounds.left, tb->bounds.top, &origin);
            if (tb->editable) {
                SendMessageA(tb->edit, dc == windowDC ? WM_PAINT : WM_PRINT, (unsigned int)dc,
                             PRF_CHECKVISIBLE | PRF_CLIENT | PRF_ERASEBKGND);
            } else
                THROW_ERR(IT_TextBoxPaint(tb, dc));
            SetViewportOrgEx(dc, origin.x, origin.y, &origin);
            ReleaseDC(hwnd, windowDC);
        }
        break;
    case kMsgIdle:
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        break;
    case kMsgUnsent:
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        break;
    case kMsgTrack:
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        ASSERT(a != 0);
        ASSERT(b != 0);
        CopyDT_2SysPoint(&pt, &((ITInputEvent *)a)->where);
        if (!tb->editable) {
            THROW_ERR(_IT_TextCheck(hwnd, dc, tb, &pt, 1, b));
            break;
        }
        if (!tb->enabled || !IT_ItemCallbackIsViewEnabled())
            break;
        break;
    case kMsgKey: {
        ITKeyEvent *event;
        unsigned char ok;

        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        ASSERT(a != 0);
        ASSERT(b != 0);
        if (!tb->editable || !tb->visible || !tb->focused || !tb->enabled || !IT_ItemCallbackIsViewEnabled())
            break;
        event = a;
        ok = 1;
        if (event->key == kKeyReturn)
            ok = tb->single ? false : true;
        else if (event->key == kKeyEscape)
            ok = 0;
        else if ((event->key >= kKeyInsert && event->key <= kKeyUpArrow) || event->key == kKeyBackspace)
            ok = 1;
        if (!ok)
            break;
        *(unsigned char *)b = 1;
        break;
    }
    case kMsgPress:
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        break;
    case kMsgCursor:
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        ASSERT(a != 0);
        ASSERT(b != 0);
        CopyDT_2SysPoint(&pt, &((ITInputEvent *)a)->where);
        if (tb->enabled && !tb->editable && tb->links != 0) {
            MemoryClear(&click, sizeof(click));
            THROW_ERR(_IT_TextCheck(hwnd, dc, tb, &pt, 0, &click));
            *(short *)b = click.followed ? IDC_HAND : 0;
        } else {
            *(short *)b = 0;
        }
        break;
    case kMsgEdit + kEditUndo:
    case kMsgEdit + kEditCut:
    case kMsgEdit + kEditCopy:
    case kMsgEdit + kEditPaste:
    case kMsgEdit + kEditClear:
    case kMsgEdit + kEditSelectAll:
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        break;
    case kMsgActivate:
    case kMsgDeactivate:
        tb->active = AsByte(msg == kMsgActivate);
        if (HAS_TEXT(tb))
            update = 1;
        break;
    case kMsgItems:
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        ASSERT(b != 0);
        if (tb->editable && tb->enabled && IT_ItemCallbackIsViewEnabled()) {
            THROW_ERR(IndirectAppendData(b, &tb->edit, sizeof(tb->edit)));
        }
        break;
    case kMsgFocus:
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        if (a != 0) {
            THROW_IF(!tb->editable, kATErrBadState);
            SetFocus(tb->edit);
            tb->focused = 1;
        } else {
            tb->focused = 0;
        }
        if (HAS_TEXT(tb))
            update = 1;
        break;
    case kMsgGetBounds:
        ASSERT(b != 0);
        *(ITRect *)b = tb->bounds;
        break;
    case kMsgBounds:
        ASSERT(a != 0);
        tb->bounds = *(const ITRect *)a;
        CopyDT_2SysRect(&r, &tb->bounds);
        if (tb->edit != 0)
            THROW_IF_AS(!MoveWindow(tb->edit, r.left, r.top, r.right - r.left, r.bottom - r.top, 1),
                        GetLastError(), kITErrUnexpected);
        break;
    case kMsgGetTitle:
        ASSERT(b != 0);
        TRACE_ERR(IndirectSetSize(b, 0));
        break;
    case kMsgTitle:
        ASSERT(a != 0);
        break;
    case kMsgGetText:
        ASSERT(b != 0);

        ASSERT(!IndirectGetLock(b));
        if (tb->edit == 0)
            break;
        i = GetWindowTextLengthA(tb->edit);
        if (i == 0)
            break;
        n = IndirectGetSize(b);
        THROW_ERR(IndirectSetSize(b, i + n + 1));
        IndirectSetLock(b, 1);
        TRACE_IF_TEXT(GetWindowTextA(tb->edit, *(char **)b + n, i + 1) == 0, GetLastError(), 0);
        IndirectSetLock(b, 0);
        THROW_ERR_AS(err, kATErrNoMemory);
        TRACE_ERR(IndirectSetSize(b, n + i));
        break;
    case kMsgSetText: {
        char nul;

        ASSERT(a != 0);

        ASSERT(!IndirectGetLock(a));
        if (tb->edit == 0)
            break;
        nul = 0;
        THROW_ERR(IndirectAppendData(a, &nul, 1));
        IndirectSetLock(a, 1);
        THROW_IF_AS(!SetWindowTextA(tb->edit, *(char **)a), GetLastError(), kITErrUnexpected);
        IndirectSetLock(a, 0);
        TRACE_ERR(IndirectSetSize(a, IndirectGetSize(a) - 1));
        break;
    }
    case kMsgGetValue:
        ASSERT(b != 0);
        *(int32_t *)b = 0;
        break;
    case kMsgSetValue:
        break;
    case kMsgVisible:
        ASSERT(b != 0);
        *(unsigned char *)b = tb->visible;
        break;
    case kMsgShow:
        tb->visible = AsByte(a != 0);
        if (!tb->visible && tb->focused) {
            THROW_ERR(IT_ItemCallbackGrabFocus(0));
        }
        if (tb->edit != 0)
            ShowWindow(tb->edit, tb->visible ? SW_SHOW : SW_HIDE);
        break;
    case kMsgEnabled:
        ASSERT(b != 0);
        *(unsigned char *)b = tb->enabled;
        break;
    case kMsgEnable:
        tb->enabled = AsByte(a != 0);
        if (!tb->enabled && tb->focused) {
            THROW_ERR(IT_ItemCallbackGrabFocus(0));
        }
        if (tb->edit != 0)
            update = 1;
        break;
    case kMsgGetFore:
    case kMsgGetBack:
        ASSERT(a != 0);
        ASSERT(b != 0);
        *(ITColor *)b = *(msg == kMsgGetFore ? &tb->fore : &tb->back);
        break;
    case kMsgFore:
    case kMsgBack:
        ASSERT(a != 0);
        ASSERT(b != 0);
        if (msg == kMsgFore) {
            tb->fore = *(ITColor *)b;
            tb->foreSet = 1;
        } else {
            tb->back = *(ITColor *)b;
            tb->backSet = 1;
        }
        break;
    }
    if (update) {
        if (tb->active && tb->editable && tb->focused && tb->visible && tb->enabled
            && IT_ItemCallbackIsViewEnabled()) {
        }
    }
done:
    return err;
}

static FARPROC sMaskBlt = (FARPROC)-1; /* 0x0057bc1c, looked up, then unused */

/* made again when the edit's size or the screen's depth has changed */
// FUNCTION: EVNOVA 0x00522a7f
int32_t IT_TextBoxMakeBuffers(ITTextBox *tb)
{
    int32_t err;
    void *windowDC;
    int32_t depth;
    int32_t width;
    int32_t height;
    RECT client;

    err = 0;
    windowDC = 0;
    THROW_IF_AS((windowDC = GetDC(tb->edit)) == 0, GetLastError(), kATErrNoMemory);
    depth = GetDeviceCaps(windowDC, BITSPIXEL);
    GetClientRect(tb->edit, &client);
    width = client.right - client.left;
    height = client.bottom - client.top;
    if (depth != tb->depth || !EqualRect(&client, &tb->maskRect))
        IT_TextBoxFreeBuffers(tb);
    if (tb->textDC == 0) {
        THROW_IF_AS((tb->textDC = CreateCompatibleDC(windowDC)) == 0, GetLastError(), kATErrNoMemory);
        THROW_IF_AS((tb->textBitmap = CreateBitmap(width, height, 1, depth, 0)) == 0, GetLastError(),
                    kATErrNoMemory);
        tb->oldTextBitmap = SelectObject(tb->textDC, tb->textBitmap);
        THROW_IF_AS((tb->maskDC = CreateCompatibleDC(windowDC)) == 0, GetLastError(), kATErrNoMemory);
        THROW_IF_AS((tb->maskBitmap = CreateBitmap(width, height, 1, 1, 0)) == 0, GetLastError(), kATErrNoMemory);
        tb->oldMaskBitmap = SelectObject(tb->maskDC, tb->maskBitmap);
        tb->maskRect = client;
        tb->depth = depth;
    }
done:
    if (err != 0)
        IT_TextBoxFreeBuffers(tb);
    if (windowDC != 0)
        ReleaseDC(tb->edit, windowDC);
    return err;
}

/* the edit's text formatted on white offscreen, masked, and drawn over the background */
// FUNCTION: EVNOVA 0x00522bfc
int32_t IT_TextBoxPaint(ITTextBox *tb, void *dc)
{
    int32_t err;
    void *windowDC;
    HMODULE gdi;
    ULong width;
    int32_t height;
    RECT area;
    FORMATRANGE range;

    err = 0;
    windowDC = 0;
    if (sMaskBlt == (FARPROC)-1) {
        gdi = LoadLibraryA("GDI32.DLL");
        if (gdi != 0)
            sMaskBlt = GetProcAddress(gdi, "MaskBlt");
    }
    THROW_ERR(IT_TextBoxMakeBuffers(tb));
    area = tb->maskRect;
    width = area.right - area.left;
    height = area.bottom - area.top;
    THROW_IF_AS((windowDC = GetDC(tb->edit)) == 0, GetLastError(), kATErrNoMemory);
    SetBkColor(tb->textDC, 0xffffff);
    SetTextColor(tb->textDC, 0);
    SetBkColor(tb->maskDC, 0xffffff);
    SetTextColor(tb->maskDC, 0);
    FillRect(tb->textDC, &area, GetStockObject(WHITE_BRUSH));
    FillRect(tb->maskDC, &area, GetStockObject(WHITE_BRUSH));
    range.hdc = tb->textDC;
    range.hdcTarget = windowDC;
    range.rc.left = 0;
    range.rc.top = 0;
    range.rc.right = width * kTwipsPerInch / GetDeviceCaps(tb->textDC, LOGPIXELSX);
    range.rc.bottom = (height * kTwipsPerInch) /
                      (ULong)GetDeviceCaps(tb->textDC, LOGPIXELSY);
    range.rcPage = range.rc;
    range.cpMin = 0;
    range.cpMax = -1;
    SendMessageA(tb->edit, EM_FORMATRANGE, 1, (int32_t)&range);
    SendMessageA(tb->edit, EM_FORMATRANGE, 0, 0);
    SetBkColor(tb->textDC, 0xffffff);
    SetTextColor(tb->textDC, 0);
    SetBkColor(tb->maskDC, 0xffffff);
    SetTextColor(tb->maskDC, 0);
    BitBlt(tb->maskDC, 0, 0, width, height, tb->textDC, 0, 0, SRCCOPY);
    BitBlt(tb->textDC, 0, 0, width, height, tb->maskDC, 0, 0, ROP_DSNA);
    BitBlt(dc, 0, 0, width, height, tb->maskDC, 0, 0, SRCAND);
    BitBlt(dc, 0, 0, width, height, tb->textDC, 0, 0, SRCPAINT);
done:
    if (windowDC != 0)
        ReleaseDC(tb->edit, windowDC);
    return err;
}

// FUNCTION: EVNOVA 0x00522eae
void IT_TextBoxFreeBuffers(ITTextBox *tb)
{
    if (tb->oldMaskBitmap != 0)
        SelectObject(tb->maskDC, tb->oldMaskBitmap);
    if (tb->maskBitmap != 0)
        DeleteObject(tb->maskBitmap);
    if (tb->maskDC != 0)
        DeleteDC(tb->maskDC);
    tb->oldMaskBitmap = 0;
    tb->maskBitmap = 0;
    tb->maskDC = 0;
    if (tb->oldTextBitmap != 0)
        SelectObject(tb->textDC, tb->oldTextBitmap);
    if (tb->textBitmap != 0)
        DeleteObject(tb->textBitmap);
    if (tb->textDC != 0)
        DeleteDC(tb->textDC);
    tb->oldTextBitmap = 0;
    tb->textBitmap = 0;
    tb->textDC = 0;
    tb->depth = 0;
}

/* filled run by run from the element's text; a RichEdit 1.0 where there is no 2.0 */
// FUNCTION: EVNOVA 0x00522f5f
static int32_t _IT_TextAttach(void *hwnd, void *dc, ITTextBox *tb)
{
    ITTextLink link;
    void **text;
    ITElement *node;
    ULong length;
    ULong count;
    int32_t start;
    int32_t end;
    char *face;
    int32_t size;
    int32_t style;
    ITColor color;
    char *href;
    ULong order;
    char *lastHref;
    int32_t err;
    void *piece; /* bytes or UTF-16 */
    unsigned char block;
    unsigned char afterSpace;
    void *window;
    void *port;
    unsigned char unread1; /* only set */
    unsigned char unread2;
    unsigned char unread3;
    ULong alignStyle;
    ULong lineStyle;
    HDC windowDC;
    ITTextFormat format;
    char c;
    char tag[256];

    err = 0;
    text = 0;
    lastHref = 0;
    order = 0;
    block = 0;
    afterSpace = 1;
    unread1 = 1;
    unread2 = 1;
    window = 0;
    port = 0;
    unread3 = 0;
    windowDC = 0;
    ASSERT(hwnd != 0);
    ASSERT(dc != 0);
    ASSERT(tb != 0);
    if ((piece = IT_ItemCallbackGetParam("SINGLE", 0)) != 0) {
        tb->single = IT_ItemCallbackGetFlag(piece);
    } else {
        while ((piece = IT_ItemCallbackGetNextRun(piece, 0, &size, 0, 0, 0, 0)) != 0 && TEXT_EMPTY(piece))
            ;
        if (piece == 0)
            IT_ItemCallbackGetFont(0, &size, 0, 0, 0);
        if (tb->bounds.bottom - tb->bounds.top <= size * 2)
            tb->single = 1;
    }
    ASSERT_STATE(tb->edit == 0);
    ASSERT_STATE(tb->links == 0);
    if (!gIT_ControlsOpen) {
        InitCommonControls();
        gIT_ControlsOpen = 1;
    }
    alignStyle = 0;
    if (tb->aligned)
    {
        switch (tb->align) {
        case kAlignCenter:
            alignStyle = ES_CENTER;
            break;
        case kAlignRight:
            alignStyle = ES_RIGHT;
            break;
        case kAlignLeft:
            alignStyle = 0;
            break;
        }
    }
    lineStyle = alignStyle | WS_CHILD | ES_SAVESEL |
                (tb->single ? ES_AUTOHSCROLL : ES_MULTILINE | ES_AUTOVSCROLL);
    if (tb->editable) {
        THROW_IF_AS((tb->edit = CreateWindowExA(
                 0, "EDIT", "",
                 alignStyle | WS_CHILD | WS_BORDER | WS_TABSTOP | ES_SAVESEL |
                     (tb->single ? ES_AUTOHSCROLL : ES_MULTILINE | ES_AUTOVSCROLL),
                 tb->bounds.left, tb->bounds.top, tb->bounds.right - tb->bounds.left,
                 tb->bounds.bottom - tb->bounds.top + 2, hwnd, (HMENU)IT_FindFreeChildId(hwnd),
                 (HINSTANCE)GetWindowLongA(hwnd, GWL_HINSTANCE), 0)) == 0, GetLastError(), kATErrNoMemory);
    } else {
        gRichEdit = LoadLibraryA("RICHED20.DLL"); /* anew for every box, and leaked */
        if (gRichEdit != 0) {
            THROW_IF_AS((tb->edit = CreateWindowExA(
                     WS_EX_TRANSPARENT, "RichEdit20A", "", lineStyle, tb->bounds.left,
                     tb->bounds.top, tb->bounds.right - tb->bounds.left,
                     tb->bounds.bottom - tb->bounds.top + 2, hwnd, (HMENU)IT_FindFreeChildId(hwnd),
                     (HINSTANCE)GetWindowLongA(hwnd, GWL_HINSTANCE), 0)) == 0, GetLastError(), kATErrNoMemory);
            EnableWindow(tb->edit, 0);
            GetLastError();
            gIT_IsRich2 = 1;
        } else {
            gRichEdit = LoadLibraryA("RICHED32.DLL");
            if (gRichEdit != 0) {
                THROW_IF_AS((tb->edit = CreateWindowExA(
                         0, "RICHEDIT", "", lineStyle, tb->bounds.left, tb->bounds.top,
                         tb->bounds.right - tb->bounds.left, tb->bounds.bottom - tb->bounds.top + 2,
                         hwnd, (HMENU)IT_FindFreeChildId(hwnd),
                         (HINSTANCE)GetWindowLongA(hwnd, GWL_HINSTANCE), 0)) == 0, GetLastError(),
                            kATErrNoMemory);
                EnableWindow(tb->edit, 0);
                GetLastError();
            } else {
                THROW(kATErrNoMemory);
            }
        }
    }
    SendMessageA(tb->edit, EM_SETBKGNDCOLOR, 0, DT_2SysColor(&tb->back));
    THROW_IF_AS((windowDC = GetDC(tb->edit)) == 0, GetLastError(), kATErrNoMemory);
    window = tb->edit;
    port = windowDC;
    THROW_IF((tb->links = IndirectAllocate(0)) == 0, kATErrNoMemory);

    THROW_IF((text = IndirectAllocate(0)) == 0, kATErrNoMemory);
    node = 0;
    while ((node = IT_ItemCallbackGetNextNode(node, &face, &size, &style, &color, &href, &order)) != 0) {
        switch (node->tag) {
        case kTagComment:
            piece = 0;
            block = 0;
            break;
        case kTagText:
            piece = node->text;
            block = 0;
            break;
        case 0:
            piece = 0;
            block = 0;
            break;
        case kTagElement:
        case kTagEnd:
                StringCopySafe(tag, node->name, sizeof(tag));
            if (StringCompare(tag, "P") == 0) {
                piece = "\n\n";
                block = 1;
            } else if (StringCompare(tag, "BR") == 0) {
                piece = "\n";
                block = 1;
            } else if (StringCompare(tag, "LI") == 0) {
                piece = kListItem;
                block = 1;
            } else if (StringCompare(tag, "DT") == 0) {
                piece = "\n";
                block = 1;
            } else if (StringCompare(tag, "DD") == 0) {
                piece = "\n";
                block = 1;
            } else {
                piece = 0;
            }
            break;
        default:
            piece = 0;
            block = 0;
            break;
        }
        if (piece != 0) {
            IndirectSetLock(text, 0);
            IndirectSetSize(text, 0);
            THROW_ERR(_IT_TextPretty(text, KEEP_WIDE, piece, tb->wide,
                                     (style & kStylePre) != 0 || block ? false : true, afterSpace));
            IndirectSetLock(text, 1);
            piece = *text;
        }
        if (piece == 0)
            continue;
            length = StringGetLength(piece);
        if (length == 0)
            continue;
        link.start = start = IT_EditTextLength(tb->edit, gIT_IsRich2);
        SendMessageA(tb->edit, EM_SETSEL, start, start);
        SendMessageA(tb->edit, EM_REPLACESEL, 0, (int32_t)piece);
        SendMessageA(tb->edit, EM_SETSEL, 0, 0);
        end = IT_EditTextLength(tb->edit, gIT_IsRich2);
        if (!tb->editable) {
            if ((style & kStyleLink) != 0 && href != 0) {
                if (href == lastHref) {
                    count = IndirectGetSize(tb->links) / sizeof(ITTextLink);
                    ASSERT_STATE(count != 0);
                    ((ITTextLink *)*tb->links)[count - 1].length += end - start;
                } else {
                    THROW_IF((link.href = MemoryAllocate(StringGetLength(href) + 1)) == 0,
                             kATErrNoMemory);
                    StringCopy(link.href, href);
                    link.length = end - start;
                    if ((err = IndirectAppendData(tb->links, &link, sizeof(link))) != 0) {
                        MemoryDeallocate(link.href);

                        THROW(err);
                    }
                }
            }
            THROW_ERR(_IT_TextFormat(window, port, tb, &format, face, size, style, &color, order));
            count = IT_EditTextLength(tb->edit, gIT_IsRich2);
            SendMessageA(tb->edit, EM_SETSEL, start, end);
            SendMessageA(tb->edit, EM_SETCHARFORMAT, SCF_SELECTION, (int32_t)&format.cf);
            SendMessageA(tb->edit, EM_SETSEL, 0, 0);
        }
        lastHref = href;
        {
            c = *((char *)piece + length - 1);
            afterSpace = AsByte(c == '\t' || c == '\n' || c == '\r' || c == ' ');
        }
    }
    if (tb->editable) {
        piece = 0;
        while ((piece = IT_ItemCallbackGetNextRun(piece, &face, &size, &style, &color, &href, &order)) != 0
               && TEXT_EMPTY(piece))
            ;
        if (piece == 0)
            IT_ItemCallbackGetFont(&face, &size, &style, &color, &href);
        style &= ~kStyleLink;
        THROW_ERR(_IT_TextFormat(window, port, tb, &format, face, size, style, &color, order));
        THROW_IF_AS((tb->font = CreateFontIndirectA(&format.lf)) == 0, GetLastError(), kATErrNoMemory);
        SendMessageA(tb->edit, WM_SETFONT, (unsigned int)tb->font, 0);
        SendMessageA(tb->edit, EM_SETSEL, 0, IT_EditTextLength(tb->edit, gIT_IsRich2));
    }
    else {
        count = IT_EditTextLength(tb->edit, gIT_IsRich2);
        SendMessageA(tb->edit, EM_SETSEL, count, count);
        SendMessageA(tb->edit, EM_REPLACESEL, 0, (int32_t)"\r\n");
        SendMessageA(tb->edit, EM_SETSEL, 0, 0);
        SendMessageA(tb->edit, EM_SETREADONLY, 1, 0);
    }
    ShowWindow(tb->edit, SW_SHOW);
done:
    if (text != 0)
        IndirectDeallocate(text);
    if (windowDC != 0)
        ReleaseDC(tb->edit, windowDC);
    return err;
}

/* the first installed FACE, else the system's font; 12 points when there is no SIZE */
// FUNCTION: EVNOVA 0x0052386d
static int32_t _IT_TextFormat(void *hwnd, void *dc, ITTextBox *tb, void *ref, const char *face,
                  int32_t size, int32_t style, const ITColor *color, ULong order)
{
    CHARFORMATA *cf;
    LOGFONTA *lf;
    int32_t err;
    char name[256];

    err = 0;
    cf = &((ITTextFormat *)ref)->cf;
    lf = &((ITTextFormat *)ref)->lf;
    ASSERT(hwnd != 0);
    ASSERT(dc != 0);
    ASSERT(tb != 0);
    ASSERT(ref != 0);
    MemoryClear(cf, sizeof(CHARFORMATA));
    cf->cbSize = sizeof(CHARFORMATA);
    cf->dwMask = CFM_SIZE | CFM_COLOR | CFM_FACE | CFM_BOLD | CFM_ITALIC | CFM_UNDERLINE;
    cf->dwEffects = style & (kStyleBold | kStyleItalic | kStyleUnderline);
    cf->yHeight = (size ? size : kDefaultPoints) * kTwipsPerInch / GetDeviceCaps(dc, LOGPIXELSY);
    cf->yOffset = 0;
    cf->crTextColor = DT_2SysColor((style & kStyleColor) != 0 ? color : &tb->fore);
    cf->bCharSet = 0;
    cf->bPitchAndFamily = 0;
    StringCopy(cf->szFaceName, "system");
    MemoryClear(lf, sizeof(LOGFONTA));
    lf->lfHeight = -size;
    lf->lfWidth = 0;
    lf->lfEscapement = 0;
    lf->lfOrientation = 0;
    lf->lfWeight = (style & kStyleBold) != 0 ? FW_BOLD : FW_NORMAL;
    lf->lfItalic = AsByte((style & kStyleItalic) != 0);
    lf->lfUnderline = AsByte((style & kStyleUnderline) != 0);
    lf->lfStrikeOut = 0;
    lf->lfCharSet = 0;
    lf->lfOutPrecision = 0;
    lf->lfClipPrecision = 0;
    lf->lfQuality = 0;
    lf->lfPitchAndFamily = 0;
    lf->lfFaceName[0] = 0;
    if (face != 0 && _DT_GetFontByNameList(dc, face, name) != 0) {
        cf->dwMask |= CFM_FACE;
        StringCopySafe(cf->szFaceName, name, sizeof(cf->szFaceName));
        StringCopySafe(lf->lfFaceName, name, sizeof(lf->lfFaceName));
    }
    if ((style & (kStyleTeletype | kStylePre)) != 0) {
        cf->bPitchAndFamily = FIXED_PITCH;
        lf->lfPitchAndFamily = FIXED_PITCH;
    }
    if ((style & kStyleLink) != 0) {
        cf->crTextColor = DT_2SysColor(&tb->link);
        cf->dwEffects |= CFE_UNDERLINE;
        lf->lfUnderline = 1;
    }
    return err;
}

/* with `collapse' runs of white space become one space, and none at the start after one; else a tab
   becomes four spaces and a line end the platform's */
// FUNCTION: EVNOVA 0x00523a35
static int32_t _IT_TextPretty(void **out, unsigned char wideOut, const char *text, unsigned char wide,
                  unsigned char collapse, unsigned char afterSpace)
{
    int32_t err;
    ULong c;

    err = 0;
    ASSERT(out != 0);
    ASSERT(text != 0);
    ASSERT(!wide && !wideOut);
    do {
        const char *here = text;
        const char *piece = text;
        unsigned char space = 0;
        ULong length;
        ULong n;
        char one[2] = { 0, 0 };

        {
            c = *here;
            text = here + 1;
            length = 1;
        }
        if (c == 0)
            break;
        switch (c) {
        case '\t':
            if (collapse)
                space = 1;
            else
                piece = "    ";
            break;
        case '\r':
            if (*text == '\n')
                continue;
        case '\n':
            if (collapse)
                space = 1;
            else
                piece = kLineEnd;
            break;
        case ' ':
            if (collapse)
                space = 1;
        default:
            if (wide && !wideOut) {
                one[0] = UnicodePoint2Char8(c);
                piece = one;
            } else if (!wide && wideOut) {
                one[0] = c;
                piece = one;
            }
            break;
        }
        if (space) {
            n = IndirectGetSize(out);
            if (n != 0) {
                    c = ((char *)*out)[(int32_t)n - 1];
                if (c == ' ')
                    continue;
            } else if (afterSpace) {
                continue;
            }
            piece = " ";
        }
        if (piece != here) {
                length = StringGetLength(piece);
        }
        THROW_ERR(IndirectAppendData(out, piece, length));
    } while (c != 0);
    {
        THROW_ERR(IndirectAppendData(out, "", 1));
    }
done:
    return err;
}

/* `track' follows the mouse with the link's outline while the button is down */
// FUNCTION: EVNOVA 0x00523b77
static int32_t _IT_TextCheck(void *hwnd, void *dc, ITTextBox *tb, DTSysPoint *pt, unsigned char track,
                  ITClick *click)
{
    int32_t err;
    HDC windowDC;
    ULong count;
    ULong index;
    ULong i;
    ULong start;
    ULong end;
    int32_t firstHeight;
    int32_t lastHeight;
    unsigned char inside;
    unsigned char lit;
    ULong first;
    ULong last;
    ULong lineStart;
    ULong next;
    ULong lineEnd;
    unsigned char unread; /* only cleared, for each link */
    RECT client;
    POINT pos;
    DTSysPoint a;
    DTSysPoint b;
    ITPoint p1;
    ITPoint p2;
    ITRect r1;
    ITRect r2;
    ITRect r3;
    DTSysRect rect;
    ITRect box;
    ITInputEvent event;
    ULong selStart;
    ULong selEnd;

    err = 0;
    windowDC = 0;
    ASSERT(hwnd != 0);
    ASSERT(dc != 0);
    ASSERT(tb != 0);
    ASSERT(pt != 0);
    ASSERT(click != 0);

    ASSERT_STATE(HAS_TEXT(tb));
    ASSERT_STATE(tb->links != 0);
    THROW_IF_AS(!ClientToScreen(hwnd, pt), GetLastError(), kATErrNoMemory);
    THROW_IF_AS(!ScreenToClient(tb->edit, pt), GetLastError(), kATErrNoMemory);
    THROW_ERR(IT_TextBoxMakeBuffers(tb));
    THROW_IF_AS((windowDC = GetDC(tb->edit)) == 0, GetLastError(), kATErrNoMemory);
    GetClientRect(tb->edit, &client);
    SendMessageA(tb->edit, EM_SETTARGETDEVICE, (unsigned int)windowDC,
                 (client.right - client.left) * kTwipsPerInch /
                 GetDeviceCaps(tb->textDC, LOGPIXELSX));
    pos.x = pt->x;
    pos.y = pt->y;
    index = SendMessageA(tb->edit, EM_CHARFROMPOS, 0, (int32_t)&pos);
    count = IndirectGetSize(tb->links) / sizeof(ITTextLink);
    for (i = 0; i < count; i++) {
        unread = 0;
        start = ((ITTextLink *)*tb->links)[i].start;
        end = start + ((ITTextLink *)*tb->links)[i].length;
        ASSERT_STATE(((ITTextLink *)*tb->links)[i].href != 0);
        if (index >= end)
            continue;
        if (index < start)
            break;
        DT_SetRect(&r1, 0, 0, 0, 0);
        DT_SetRect(&r2, 0, 0, 0, 0);
        DT_SetRect(&r3, 0, 0, 0, 0);
        {
            dc = windowDC;
            first = SendMessageA(tb->edit, EM_EXLINEFROMCHAR, 0, start);
            last = SendMessageA(tb->edit, EM_EXLINEFROMCHAR, 0, end);
            a = IT_EditCharPos(tb->edit, start, gIT_IsRich2);
            b = IT_EditCharPos(tb->edit, end, gIT_IsRich2);
            /* BUG: EM_LINEINDEX where EM_GETSEL was meant, so selStart / selEnd stay uninitialised */
            SendMessageA(tb->edit, EM_LINEINDEX, (unsigned int)&selStart, (int32_t)&selEnd);
            lineStart = SendMessageA(tb->edit, EM_LINEINDEX, last, 0);
            if (last < SendMessageA(tb->edit, EM_GETLINECOUNT, 0, 0))
                lineEnd = SendMessageA(tb->edit, EM_LINEINDEX, last + 1, 0);
            else
                lineEnd = IT_EditTextLength(tb->edit, gIT_IsRich2);
            next = lineEnd;
            a = IT_EditCharPos(tb->edit, lineStart, gIT_IsRich2);
            b = IT_EditCharPos(tb->edit, next, gIT_IsRich2);
            lastHeight = b.y - a.y;
            firstHeight = lastHeight;
            if (first < last) {
                lineStart = SendMessageA(tb->edit, EM_LINEINDEX, first, 0);
                next = SendMessageA(tb->edit, EM_LINEINDEX, first + 1, 0);
                a = IT_EditCharPos(tb->edit, lineStart, gIT_IsRich2);
                b = IT_EditCharPos(tb->edit, next, gIT_IsRich2);
                firstHeight = b.y - a.y;
            }
            SendMessageA(tb->edit, EM_SETSEL, selStart, selEnd);
            a = IT_EditCharPos(tb->edit, start, gIT_IsRich2);
            b = IT_EditCharPos(tb->edit, end, gIT_IsRich2);
            GetClientRect(tb->edit, &rect);
            CopySys2DT_Rect(&box, &rect);
            CopySys2DT_Point(&p1, &a);
            CopySys2DT_Point(&p2, &b);
            if (p1.v < p2.v) {
                DT_SetRect(&r1, p1.h - 2, p1.v, box.right, p1.v + firstHeight);
                DT_SetRect(&r2, box.left - 2, p1.v + firstHeight, box.right, p2.v);
                DT_SetRect(&r3, box.left - 2, p2.v, p2.h, p2.v + lastHeight);
            } else {
                DT_SetRect(&r1, 0, 0, 0, 0);
                DT_SetRect(&r2, p1.h - 2, p1.v, p2.h, p1.v + firstHeight);
                DT_SetRect(&r3, 0, 0, 0, 0);
            }
        }
        if (track) {
            POINT offset = { 0, 0 };

            MapWindowPoints(hwnd, tb->edit, &offset, 1);
            IT_ItemCallbackSoundEvent(kViewEventPressed);
            _IT_HiliteLink(hwnd, dc, tb, &r1, &r2, &r3);
            for (lit = inside = 1;
                 InputReadMouseState(hwnd, &event) && (event.modifiers & kModStillDown) != 0; lit = inside) {
                event.where.h += offset.x;
                event.where.v += offset.y;
                inside = DT_IsPointInRect(&event.where, &r1) || DT_IsPointInRect(&event.where, &r2)
                    || DT_IsPointInRect(&event.where, &r3);
                if (inside != lit) {
                    IT_ItemCallbackSoundEvent(inside ? kViewEventEntered : kViewEventLeft);
                    _IT_HiliteLink(hwnd, dc, tb, &r1, &r2, &r3);
                }
            }
            IT_ItemCallbackSoundEvent(kViewEventReleased);
            if (inside) {
                _IT_HiliteLink(hwnd, dc, tb, &r1, &r2, &r3);
                StringCopySafe(click->link, (*(ITTextLink **)tb->links)[i].href, kLinkMax);
                click->followed = 1;
            }
        } else {
            click->followed = 1;
            StringCopySafe(click->link, (*(ITTextLink **)tb->links)[i].href, kLinkMax);
        }
        break;
    }
done:
    GetClientRect(tb->edit, &client);
    SendMessageA(tb->edit, EM_SETTARGETDEVICE, (unsigned int)tb->textDC,
                 (client.right - client.left) * kTwipsPerInch /
                 GetDeviceCaps(tb->textDC, LOGPIXELSX));
    if (windowDC != 0)
        ReleaseDC(tb->edit, windowDC);
    return err;
}

/* inverts a link's outline; Windows ignores the window and the text box */
// FUNCTION: EVNOVA 0x005242e2
static void _IT_HiliteLink(void *hwnd, void *dc, ITTextBox *tb, const ITRect *r1, const ITRect *r2,
                  const ITRect *r3)
{
    DTSysRect r;

    InvertRect(dc, CopyDT_2SysRect(&r, r1));
    InvertRect(dc, CopyDT_2SysRect(&r, r2));
    InvertRect(dc, CopyDT_2SysRect(&r, r3));
}
