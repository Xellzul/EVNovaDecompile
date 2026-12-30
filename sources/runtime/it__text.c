// COMPILE: -opt level=2,intrinsics,space -enum min -align 8 -Cpp_exceptions off
// COMPILER: mwccsym2 2.4.7 build 335 + MSL 2001
// COMPILE-WHY: AmbrosiaTools' line
/* TEXTBOX: TextEdit, and ATSUI for Carbon's read-only text; on Windows a read-only rich edit with links, or a
   plain EDIT */

#include "burgertypes.h"
#include "burgerplat.h"
#include "burger.h"
#include "ambrosia.h"
#include "ittoolkit.h"
#if TARGET_OS_MAC
#include <TextEdit.h>
#include <Scrap.h>
#include <LowMem.h>
#include <Fonts.h>
#include "../mac/at/atplatmac.h"
#ifdef IT_UNICODE
#include "../mac/at/itatsui.h"
#endif
#else
#include "win32.h"
#include "richedit.h"
#endif

#if TARGET_OS_MAC
#ifdef IT_UNICODE
typedef struct ITTextStyleNode {
    struct ITTextStyleNode *next;
    ULong order;
    ATSUStyle style;
} ITTextStyleNode;
#endif
#else
/* a run of one style, for the rich edit and for the plain EDIT */
typedef struct ITTextFormat {
    CHARFORMATA cf;
    LOGFONTA lf;
} ITTextFormat;
#endif

/* a followable run of the text: characters [start, start + length) and where it goes */
typedef struct ITTextLink {
    ULong start;
    ULong length;
    char *href;
} ITTextLink;

/* the control's data handle */
#if TARGET_OS_MAC && !TARGET_CPU_68K && NOVA_VER > 10008
#pragma options align=mac68k
#endif
typedef struct ITTextBox {
    ITColor fore;
    ITColor back;
    ITColor link;
    unsigned char foreSet;
    unsigned char backSet;
    unsigned char editable;
#if NOVA_VER <= 10008
    unsigned char single;                        /* SINGLE, or too low for two lines */
    short align;
#else
    unsigned char wide;                          /* the element's text is UTF-16; Carbon only */
    unsigned char single;                        /* SINGLE, or too low for two lines */
    int32_t align;
    unsigned char aligned;
#endif
    unsigned char allow[256];                    /* the characters accepted */
    ITRect bounds;
    unsigned char focused;
    unsigned char active;
    unsigned char visible;
    unsigned char enabled;
    void **links; /* ITTextLink */
#if TARGET_OS_MAC
    TEHandle edit;
    unsigned char clicking;
#ifdef IT_UNICODE
    ATSUTextLayout layout;
    void **text;
    void *textPointer;
    void **lines;
    int32_t rotation;
    ITTextStyleNode *styles;
#endif
#else
    HWND edit;
    HFONT font;                                  /* the plain EDIT's */
    int32_t depth;                               /* the bitmaps' bits a pixel */
    RECT maskRect;
    HDC textDC;
    HDC maskDC;
    HBITMAP textBitmap;
    HGDIOBJ oldTextBitmap;
    HBITMAP maskBitmap;
    HGDIOBJ oldMaskBitmap;
#endif
} ITTextBox;
#if TARGET_OS_MAC && !TARGET_CPU_68K && NOVA_VER > 10008
#pragma options align=reset
#endif

#if NOVA_VER <= 10008
#define NODE_NAME           (node->name)
#else
#define NODE_NAME           tag                  /* the name as bytes */
#endif
#ifdef IT_UNICODE
#define HAS_LAYOUT(t)       ((t)->layout != 0)
#define HAS_TEXT(t)         ((t)->layout != 0 || (t)->edit != 0)
#define TEXT_EMPTY(p)       ((tb->wide && *(const unsigned short *)(p) == 0) \
                             || (!tb->wide && *(const char *)(p) == 0))
#define KEEP_WIDE           (!tb->editable)
#else
#define HAS_LAYOUT(t)       0
#define HAS_TEXT(t)         ((t)->edit != 0)
#define TEXT_EMPTY(p)       (*(const char *)(p) == 0)
#define KEEP_WIDE           0
#endif
#if TARGET_OS_MAC
#define kBackspace          8
#define kCursorIBeam        1
#define kOffRight           32000
#define kHiliteMask         (1UL << hiliteBit)
#define kSystemFace         "SYSTEM"         /* the system font is drawn bold */
#define kLucidaGrande       "LUCIDA GRANDE"
#define kLineEnd            "\r"
#define kListItem           "\n\245 "
#ifdef IT_UNICODE
#define kLineOptions        0x01000000
#endif
#else
#define kLineEnd            "\r\n"
#if NOVA_VER <= 10006
#define kListItem           "\n* "
#else
#define kListItem           "\n\225 "
#endif
#define kFirstChildId       9900
#define kTwipsPerInch       1440


unsigned char gIT_ControlsOpen;                  /* 0x00870e0b */
unsigned char gIT_IsRich2;                       /* 0x00870e05 */
HMODULE gRichEdit;                               /* 0x00870704 */

int32_t IT_TextBoxMakeBuffers(ITTextBox *tb);
int32_t IT_TextBoxPaint(ITTextBox *tb, void *dc);
void IT_TextBoxFreeBuffers(ITTextBox *tb);
#endif

static int32_t _IT_TextAttach(void *hwnd, void *dc, ITTextBox *tb);
#if NOVA_VER <= 10008
static int32_t _IT_TextFormat(void *hwnd, void *dc, ITTextBox *tb, void *ref, const char *face,
                  int32_t size, int32_t style, const ITColor *color);
static int32_t _IT_TextPretty(void **out, const char *text, unsigned char collapse,
                  unsigned char afterSpace);
#else
static int32_t _IT_TextFormat(void *hwnd, void *dc, ITTextBox *tb, void *ref, const char *face,
                  int32_t size, int32_t style, const ITColor *color, ULong order);
static int32_t _IT_TextPretty(void **out, unsigned char wideOut, const char *text, unsigned char wide,
                  unsigned char collapse, unsigned char afterSpace);
#endif
static int32_t _IT_TextCheck(void *hwnd, void *dc, ITTextBox *tb, DTSysPoint *pt, unsigned char track,
                  ITClick *click);
static void _IT_HiliteLink(void *hwnd, void *dc, ITTextBox *tb, const ITRect *r1, const ITRect *r2,
                  const ITRect *r3);

/* what ALLOW may name */
static char gAllowableChars[] =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz `1234567890~!@#$%^&*()-=_+[]\\{}|;':\",./<>?";

#if !TARGET_OS_MAC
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
#endif

// FUNCTION: EVNOVA 0x005220d0
#line 68
AT_FUNC int32_t IT_TextHandler(void *hwnd, void *dc, ITElement *element, void **data, ULong msg, void *a,
                          void *b)
{
    ITTextBox *tb;
    int32_t err;
#ifdef IT_UNICODE
    void **converted;
#endif
#if NOVA_VER > 10008
    unsigned char wide;
#endif
#if NOVA_VER <= 10008
    char *value;
#else
    void *value; /* narrow or wide text */
#endif
    ULong n;
    DTSysRect r;
    DTSysPoint pt;
    ULong i;
#if TARGET_OS_MAC
    CGrafPtr savedPort;
    GDHandle savedDevice;
    TextStyle format;
    RGBColor savedFore;
    RGBColor savedBack;
    RGBColor rgb;
    void *owner;
    void *procs;
#else
    POINT origin;
#endif
    ITClick click;
#ifdef IT_UNICODE
    char allowText[256];
#endif
    unsigned char update;

    tb = *(ITTextBox **)data;
#ifdef IT_UNICODE
    converted = 0;
#endif
#if NOVA_VER > 10008
    wide = 0;
#endif
    err = 0;
    update = 0;
#ifdef IT_UNICODE
    wide = element->wide;
#endif
    ASSERT(data != 0);
    ASSERT(*data != 0);
#line 123
    ASSERT_STATE(msg != kMsgCreate || IndirectGetSize(data) == 0);

    ASSERT_STATE(msg == kMsgCreate || IndirectGetSize(data) != 0);
#ifdef IT_UNICODE
    ASSERT_STATE(IndirectGetSize(data) == sizeof(ITTextBox) || msg == kMsgCreate);
#endif
#if TARGET_OS_MAC
    GetGWorld(&savedPort, &savedDevice);
    if (dc != 0)
        SetGWorld(dc, GetMainDevice());
#endif
    switch (msg) {
    case kMsgCreate:
#line 138
        THROW_ERR(IndirectSetSize(data, sizeof(ITTextBox)));
        IndirectSetLock(data, 1);
        tb = *data;
        MemoryClear(*data, sizeof(ITTextBox));
        tb->fore = gDT_ColorBlack;
        tb->back = gDT_ColorWhite;
        tb->link = DT_GetColorARGB(kLinkColour);
#if NOVA_VER <= 10008
        tb->align = 0;
#endif
        tb->enabled = 1;
        tb->visible = 1;
        tb->active = 1;
        tb->focused = 0;
#if NOVA_VER <= 10008
        tb->align = IT_ItemCallbackGetAlign();
#else
        tb->wide = wide;
        tb->aligned = IT_ItemCallbackGetAlign(&tb->align);
#endif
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
#if NOVA_VER <= 10008
        MemoryClear(tb->allow, sizeof(tb->allow));
        value = IT_ItemCallbackGetParam("ALLOW", 0);
#if NOVA_VER <= 10006
        if (value == 0)
            value = gAllowableChars;
#else
        if (value == 0) {
            MemoryFill(tb->allow, 1, sizeof(tb->allow));
        } else
#endif
        {
            while ((i = *(unsigned char *)value++) != 0) {
                for (n = 0; gAllowableChars[n] != 0 && gAllowableChars[n] != i; n++)
                    ;
                tb->allow[i] = AsByte(gAllowableChars[n]);
            }
        }
#else
        if ((value = IT_ItemCallbackGetParam("ALLOW", 0)) != 0) {
#ifdef IT_UNICODE
            if (wide)
                value = U2CStringCopySafe(allowText,
                                                  (const unsigned short *)value, sizeof(allowText), -1);
#endif
            MemoryClear(tb->allow, sizeof(tb->allow));
            while ((i = *((unsigned char *)value)++) != 0) {
                for (n = 0; gAllowableChars[n] != 0 && gAllowableChars[n] != i; n++)
                    ;
                tb->allow[i] = AsByte(gAllowableChars[n]);
            }
        } else {
            MemoryFill(tb->allow, 1, sizeof(tb->allow));
        }
#endif
        break;
    case kMsgOpen:
#line 180
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);

        THROW_ERR(_IT_TextAttach(hwnd, dc, tb));
        break;
    case kMsgClose:
#line 191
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
#if TARGET_OS_MAC
#ifdef IT_UNICODE
        if (tb->layout != 0)
            ATSUDisposeTextLayout(tb->layout);
        tb->layout = 0;
        if (tb->text != 0)
            IndirectDeallocate(tb->text);
        tb->text = 0;
        tb->textPointer = 0;
        if (tb->lines != 0)
            IndirectDeallocate(tb->lines);
        tb->lines = 0;
        {
            ITTextStyleNode *node;

            while ((node = tb->styles) != 0) {
                tb->styles = node->next;
                if (node->style != 0) {
                    TRACE_ERR(ATSUDisposeStyle(node->style));
                }
                MemoryDeallocate(node);
            }
        }
#endif
        if (tb->edit != 0)
            TEDispose(tb->edit);
        tb->edit = 0;
#else
        IT_TextBoxFreeBuffers(tb);
        if (tb->edit != 0)
            DestroyWindow(tb->edit);
        tb->edit = 0;
        if (tb->font != 0)
            DeleteObject(tb->font);
        tb->font = 0;
#endif
        break;
    case kMsgDispose:
        IndirectSetLock(data, 0);
#line 221
        TRACE_ERR(IndirectSetSize(data, 0));
        break;
    case kMsgHitTest:
#line 230
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        ASSERT(a != 0);
        ASSERT(b != 0);
#line 238
        ASSERT_STATE(HAS_TEXT(tb));
#ifdef IT_UNICODE
        if (tb->layout != 0 && &tb->layout == a) {
            *(unsigned char *)b = 1;
            break;
        }
#endif
#if !TARGET_OS_MAC || NOVA_VER <= 10008
        if (tb->edit == a)
#else
        if (tb->edit != 0 && tb->edit == a)
#endif
            *(unsigned char *)b = 1;
        break;
    case kMsgClick:
#line 258
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        ASSERT(a != 0);
        ASSERT(b != 0);
        if (!DT_IsRectEmpty(&tb->bounds) && DT_IsPointInRect(&((ITInputEvent *)a)->where, &tb->bounds))
            *(unsigned char *)b = 1;
        break;
    case kMsgPaint:
#line 275
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
#if TARGET_OS_MAC
        if (!HAS_TEXT(tb))
            break;
        GetForeColor(&savedFore);
        GetBackColor(&savedBack);
        if (tb->foreSet)
            RGBForeColor(CopyDT_2SysColor(&rgb, &tb->fore));
        if (tb->backSet)
            RGBBackColor(CopyDT_2SysColor(&rgb, &tb->back));
        if (tb->editable) {
            SetRect(&r, tb->bounds.left - 2, tb->bounds.top - 2, tb->bounds.right + 2, tb->bounds.bottom + 1);
            EraseRect(&r);
            FrameRect(&r);
        }
#ifdef IT_UNICODE
        if (tb->layout != 0) {
            TRACE_ERR(atsuDrawTextInBoxAndRecordLineInfo(tb->layout, CopyDT_2SysRect(&r, &tb->bounds),
                                                         (Handle)tb->lines));
            atsuGetOneLayoutControl(tb->layout, kATSULineRotationTag, sizeof(tb->rotation), &tb->rotation);
        } else
#endif
        {
            owner = (*tb->edit)->inPort;
            (*tb->edit)->inPort = dc;
#if TARGET_API_MAC_CARBON
            procs = GetPortGrafProcs(dc);
            SetPortGrafProcs(dc, &gIT_EraseProcs);
#else
            procs = ((CGrafPtr)dc)->grafProcs;
            ((CGrafPtr)dc)->grafProcs = &gIT_EraseProcs;
#endif
            CopyDT_2SysRect(&r, &tb->bounds);
            TEUpdate(&r, tb->edit);
#if TARGET_API_MAC_CARBON
            SetPortGrafProcs(dc, procs);
#else
            ((CGrafPtr)dc)->grafProcs = procs;
#endif
            (*tb->edit)->inPort = owner;
        }
        RGBForeColor(&savedFore);
        RGBBackColor(&savedBack);
#else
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
#endif
        break;
    case kMsgIdle:
#line 340
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
#if TARGET_OS_MAC
        if (HAS_LAYOUT(tb) && tb->editable && tb->focused)
            break;
        if (tb->edit != 0 && tb->editable && tb->focused)
            TEIdle(tb->edit);
#endif
        break;
    case kMsgUnsent:
#line 357
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        break;
    case kMsgTrack:
#line 369
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        ASSERT(a != 0);
        ASSERT(b != 0);
        CopyDT_2SysPoint(&pt, &((ITInputEvent *)a)->where);
        if (!tb->editable) {
#line 379
            THROW_ERR(_IT_TextCheck(hwnd, dc, tb, &pt, 1, b));
            break;
        }
        if (!tb->enabled || !IT_ItemCallbackIsViewEnabled())
            break;
#if TARGET_OS_MAC
        GetForeColor(&savedFore);
        GetBackColor(&savedBack);
        if (tb->foreSet)
            RGBForeColor(CopyDT_2SysColor(&rgb, &tb->fore));
        if (tb->backSet)
            RGBBackColor(CopyDT_2SysColor(&rgb, &tb->back));
        tb->clicking = 1;
        err = IT_ItemCallbackGrabFocus(tb->edit);
        tb->clicking = 0;
#line 392
        THROW_ERR(err);
        if (!HAS_LAYOUT(tb))
            TEClick(pt, ((ITInputEvent *)a)->modifiers & kModShift, tb->edit);
        RGBForeColor(&savedFore);
        RGBBackColor(&savedBack);
#endif
        break;
    case kMsgKey: {
        ITKeyEvent *event;
        unsigned char ok;

#line 410
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        ASSERT(a != 0);
        ASSERT(b != 0);
        if (!tb->editable || !tb->visible || !tb->focused || !tb->enabled || !IT_ItemCallbackIsViewEnabled())
            break;
#if TARGET_OS_MAC && NOVA_VER <= 10008
        if (tb->edit == 0)
            break;
#endif
        event = a;
        ok = 1;
        if (event->key == kKeyReturn)
            ok = tb->single ? false : true;
#if !TARGET_OS_MAC
        else if (event->key == kKeyEscape)
            ok = 0;
#endif
        else if ((event->key >= kKeyInsert && event->key <= kKeyUpArrow) || event->key == kKeyBackspace)
            ok = 1;
#if TARGET_OS_MAC
        else
            ok = tb->allow[(unsigned char)event->ch];
#if NOVA_VER > 10008
        if (!HAS_TEXT(tb))
            break;
#endif
#endif
        if (!ok)
            break;
#if TARGET_OS_MAC
        GetForeColor(&savedFore);
        GetBackColor(&savedBack);
        if (tb->foreSet)
            RGBForeColor(CopyDT_2SysColor(&rgb, &tb->fore));
        if (tb->backSet)
            RGBBackColor(CopyDT_2SysColor(&rgb, &tb->back));
        if (!HAS_LAYOUT(tb))
            TEKey(((ITKeyEvent *)a)->ch, tb->edit);
#endif
        *(unsigned char *)b = 1;
#if TARGET_OS_MAC
        RGBForeColor(&savedFore);
        RGBBackColor(&savedBack);
#endif
        break;
    }
    case kMsgPress:
#line 475
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        break;
    case kMsgCursor:
#line 487
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        ASSERT(a != 0);
        ASSERT(b != 0);
        CopyDT_2SysPoint(&pt, &((ITInputEvent *)a)->where);
#if TARGET_OS_MAC
        if (tb->enabled && tb->editable) {
            *(short *)b = kCursorIBeam;
        } else
#endif
        if (tb->enabled && !tb->editable && tb->links != 0) {
            MemoryClear(&click, sizeof(click));
#line 504
            THROW_ERR(_IT_TextCheck(hwnd, dc, tb, &pt, 0, &click));
            *(short *)b = click.followed ? kCursorHand : 0;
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
#line 535
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
#if TARGET_OS_MAC
        if (!tb->editable)
            break;
        if (HAS_LAYOUT(tb))
            break;
        if (tb->edit == 0)
            break;
        switch (msg) {
        case kMsgEdit + kEditUndo:
        case kMsgEdit + kEditLine1:
        case kMsgEdit + kEditLine2:
            break;
        case kMsgEdit + kEditCut:
            TECut(tb->edit);
#if !TARGET_API_MAC_CARBON
            ZeroScrap();
#endif
            TEToScrap();
            *(unsigned char *)b = 1;
            break;
        case kMsgEdit + kEditCopy:
            TECopy(tb->edit);
#if !TARGET_API_MAC_CARBON
            ZeroScrap();
#endif
            TEToScrap();
            *(unsigned char *)b = 1;
            break;
        case kMsgEdit + kEditPaste: {
#if TARGET_API_MAC_CARBON
            ScrapRef scrap = 0;
#endif
            void **text = 0;
            Size size = 0;
#if NOVA_VER > 10008
            unsigned char ch;
#endif

#line 569
            THROW_IF((text = IndirectAllocate(0)) == 0, kATErrNoMemory); /* BUG: text is lost after an error below */

#if TARGET_API_MAC_CARBON
            THROW_ERR_AS(GetCurrentScrap(&scrap), kATErrNoMemory);


            THROW_ERR_AS(GetScrapFlavorSize(scrap, 'TEXT', (Size *)&i), kATErrNoMemory);
            THROW_ERR(IndirectSetSize(text, i));
            IndirectSetLock(text, 1);


            THROW_ERR_AS(GetScrapFlavorData(scrap, 'TEXT', (Size *)&i, *text), kATErrNoMemory);
#else
            size = GetScrap((Handle)text, 'TEXT', (int32_t *)&i);
            THROW_IF(size < 0, kATErrNoMemory);
#endif
            for (i = 0; i < IndirectGetSize(text); i++) {
#if NOVA_VER <= 10008
                if (!tb->allow[(*(unsigned char **)text)[i]])
                    break;
#else
                ch = (*(unsigned char **)text)[i];
                if (!tb->allow[ch])
                    break;
                if (tb->single && (ch == '\r' || ch == '\n'))
                    break;
#endif
            }
            if (i < IndirectGetSize(text)) {
                SysBeep(kBeepTicks);
            } else {
                TEFromScrap();
                TEPaste(tb->edit);
            }
            IndirectDeallocate(text);
            text = 0;
            *(unsigned char *)b = 1;
            break;
        }
        case kMsgEdit + kEditClear:
            TEDelete(tb->edit);
            *(unsigned char *)b = 1;
            break;
        case kMsgEdit + kEditSelectAll:
            TESetSelect(0, (*tb->edit)->teLength, tb->edit);
            *(unsigned char *)b = 1;
            break;
        }
#endif
        break;
    case kMsgActivate:
    case kMsgDeactivate:
        tb->active = AsByte(msg == kMsgActivate);
        if (HAS_TEXT(tb))
            update = 1;
        break;
    case kMsgItems:
#line 634
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        ASSERT(b != 0);
        if (tb->editable && tb->enabled && IT_ItemCallbackIsViewEnabled()) {
#ifdef IT_UNICODE
            if (tb->layout != 0) {
                THROW_ERR(IndirectAppendData(b, tb->layout, sizeof(tb->layout))); /* BUG: &tb->layout is meant */
                break;
            }
#endif
#line 643
            THROW_ERR(IndirectAppendData(b, &tb->edit, sizeof(tb->edit)));
        }
        break;
    case kMsgFocus:
#line 656
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        if (a != 0) {
#line 662
            THROW_IF(!tb->editable, kATErrBadState);
#if !TARGET_OS_MAC
            SetFocus(tb->edit);
#else
            if (!tb->clicking && !HAS_LAYOUT(tb))
                TESetSelect(0, (*tb->edit)->teLength, tb->edit);
#endif
            tb->focused = 1;
        } else {
            tb->focused = 0;
        }
        if (HAS_TEXT(tb))
            update = 1;
        break;
    case kMsgGetBounds:
#line 688
        ASSERT(b != 0);
        *(ITRect *)b = tb->bounds;
        break;
    case kMsgBounds:
#line 699
        ASSERT(a != 0);
        tb->bounds = *(const ITRect *)a;
        CopyDT_2SysRect(&r, &tb->bounds);
#if TARGET_OS_MAC
        if (HAS_LAYOUT(tb))
            break;
        if (tb->edit != 0) {
            (*tb->edit)->viewRect = r;
            (*tb->edit)->destRect = r;
        }
#else
        if (tb->edit != 0)
            THROW_IF_AS(!MoveWindow(tb->edit, r.left, r.top, r.right - r.left, r.bottom - r.top, 1),
                        GetLastError(), kITErrUnexpected);
#endif
        break;
    case kMsgGetTitle:
#line 724
        ASSERT(b != 0);
#if NOVA_VER <= 10008
        *(char *)b = 0;
#else
        TRACE_ERR(IndirectSetSize(b, 0));
#endif
        break;
    case kMsgTitle:
#line 735
        ASSERT(a != 0);
        break;
    case kMsgGetText:
#line 744
        ASSERT(b != 0);

        ASSERT(!IndirectGetLock(b));
#if TARGET_OS_MAC
#ifdef IT_UNICODE
        if (tb->layout != 0) {
            THROW_ERR(IndirectAppend(b, tb->text));
            break;
        }
#endif
        if (tb->edit != 0) {
            HLock((*tb->edit)->hText);
            err = IndirectAppendData(b, *(*tb->edit)->hText, (*tb->edit)->teLength);
            HUnlock((*tb->edit)->hText);
#line 755
            THROW_ERR(err);
        }
#else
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
#endif
        break;
    case kMsgSetText: {
#if TARGET_OS_MAC && NOVA_VER > 10008
        void **text;
#endif
#if TARGET_OS_MAC
        char *run;
        char *face;
        int32_t size;
        int32_t style;
        ITColor color;
#if NOVA_VER > 10008
        ULong order;
#endif
#else
        char nul;
#endif

#line 781
        ASSERT(a != 0);

        ASSERT(!IndirectGetLock(a));
#if TARGET_OS_MAC
#ifdef IT_UNICODE
        if (tb->layout == 0 && tb->edit == 0)
            break;
        if (IndirectIsNormalizedUnicode(a) && tb->layout == 0) {
            THROW_IF((a = converted = IndirectAllocateU2C(a)) == 0, kATErrNoMemory);
        } else if (!IndirectIsNormalizedUnicode(a) && tb->layout != 0) {
            THROW_IF((a = converted = IndirectAllocateC2U(a, 0)) == 0, kATErrNoMemory);
        }
#else
        if (tb->edit == 0)
            break;
#endif
#if NOVA_VER <= 10008
        IndirectSetLock(a, 1);
        TESetText(*(void **)a, IndirectGetSize(a), tb->edit);
        IndirectSetLock(a, 0);
#else
        text = a;
        IndirectSetLock(text, 1);
#ifdef IT_UNICODE
        if (tb->layout != 0) {
            IndirectSetLock(tb->text, 0);
            THROW_ERR(IndirectReplace(tb->text, text));
            IndirectSetLock(tb->text, 1);
            n = IndirectGetSize(tb->text) >> 1;
            THROW_ERR(ATSUSetTextPointerLocation(tb->layout, tb->textPointer = *tb->text, 0, n, n));
        } else {
            TESetText(*text, IndirectGetSize(text), tb->edit);
        }
#else
        TESetText(*text, IndirectGetSize(text), tb->edit);
#endif
        IndirectSetLock(text, 0);
#endif
        run = 0;
#if NOVA_VER <= 10008
        while ((run = IT_ItemCallbackGetNextRun(run, &face, &size, &style, &color, 0)) != 0
               && TEXT_EMPTY(run))
#else
        while ((run = IT_ItemCallbackGetNextRun(run, &face, &size, &style, &color, 0, &order)) != 0
               && TEXT_EMPTY(run))
#endif
            ;
        if (run == 0)
            IT_ItemCallbackGetFont(&face, &size, &style, &color, 0);
        style &= ~kStyleLink;
#if NOVA_VER <= 10008
#line 811
        THROW_ERR(_IT_TextFormat(hwnd, dc, tb, &format, face, size, style, &color));
#else
        THROW_ERR(_IT_TextFormat(hwnd, dc, tb, &format, face, size, style, &color, order));
#endif
#ifdef IT_UNICODE
        if (tb->layout != 0) {
            THROW_ERR_AS(ATSUSetRunStyle(tb->layout, *(ATSUStyle *)&format, kATSUFromTextBeginning,
                                         kATSUToTextEnd), kITErrUnexpected);
            break;
        }
#endif
        TESetSelect(0, (*tb->edit)->teLength, tb->edit);
        TESetStyle(doAll, &format, false, tb->edit);
        TESetSelect(0, 0, tb->edit);
        TEKey(' ', tb->edit);
        TEKey(kBackspace, tb->edit);
        TESetSelect(0, (*tb->edit)->teLength, tb->edit);
#else
        if (tb->edit == 0)
            break;
        nul = 0;
        THROW_ERR(IndirectAppendData(a, &nul, 1));
        IndirectSetLock(a, 1);
        THROW_IF_AS(!SetWindowTextA(tb->edit, *(char **)a), GetLastError(), kITErrUnexpected);
        IndirectSetLock(a, 0);
        TRACE_ERR(IndirectSetSize(a, IndirectGetSize(a) - 1));
#endif
        break;
    }
    case kMsgGetValue:
#line 845
        ASSERT(b != 0);
        *(int32_t *)b = 0;
        break;
    case kMsgSetValue:
        break;
    case kMsgVisible:
#line 862
        ASSERT(b != 0);
        *(unsigned char *)b = tb->visible;
        break;
    case kMsgShow:
        tb->visible = AsByte(a != 0);
        if (!tb->visible && tb->focused) {
#line 876
            THROW_ERR(IT_ItemCallbackGrabFocus(0));
        }
#if !TARGET_OS_MAC
        if (tb->edit != 0)
            ShowWindow(tb->edit, tb->visible ? SW_SHOW : SW_HIDE);
#endif
        break;
    case kMsgEnabled:
#line 891
        ASSERT(b != 0);
        *(unsigned char *)b = tb->enabled;
        break;
    case kMsgEnable:
        tb->enabled = AsByte(a != 0);
        if (!tb->enabled && tb->focused) {
#line 904
            THROW_ERR(IT_ItemCallbackGrabFocus(0));
        }
        if (tb->edit != 0)
            update = 1;
        break;
    case kMsgGetFore:
    case kMsgGetBack:
#line 920
        ASSERT(a != 0);
        ASSERT(b != 0);
        *(ITColor *)b = *(msg == kMsgGetFore ? &tb->fore : &tb->back);
        break;
    case kMsgFore:
    case kMsgBack:
#line 934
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
#if TARGET_OS_MAC
            if (!HAS_LAYOUT(tb))
                TEActivate(tb->edit);
        } else {
            if (!HAS_LAYOUT(tb))
                TEDeactivate(tb->edit);
#endif
        }
#ifdef IT_UNICODE
        if (SystemMacOSXOrLater() && tb->edit != 0) {
            r = (*tb->edit)->viewRect;
            InvalWindowRect(hwnd, &r);
        }
#endif
    }
done:
#ifdef IT_UNICODE
    if (converted != 0)
        IndirectDeallocate(converted);
#endif
#if TARGET_OS_MAC
    SetGWorld(savedPort, savedDevice);
#endif
    return err;
}

#if !TARGET_OS_MAC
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
#endif

/* filled run by run from the element's text; on Windows a RichEdit 1.0 where there is no 2.0 */
// FUNCTION: EVNOVA 0x00522f5f
#line 1114
static int32_t _IT_TextAttach(void *hwnd, void *dc, ITTextBox *tb)
{
    ITTextLink link;
#if TARGET_OS_MAC
    TextStyle format;
    Rect view;
    Rect dest;
#endif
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
#if TARGET_OS_MAC && NOVA_VER <= 10008
    int32_t align;
#endif
    char *href;
#if NOVA_VER > 10008
    ULong order;
#endif
    char *lastHref;
    int32_t err;
#if NOVA_VER <= 10008
    char *piece;
#else
    void *piece; /* bytes or UTF-16 */
#endif
    unsigned char block;
    unsigned char afterSpace;
    void *window;
    void *port;
    unsigned char unread1; /* only set */
    unsigned char unread2;
#if !TARGET_OS_MAC
    unsigned char unread3;
    ULong alignStyle;
    ULong lineStyle;
    HDC windowDC;
    ITTextFormat format;
#endif
#if NOVA_VER > 10008
    char c;
    char tag[256];
#endif
#ifdef IT_UNICODE
    unsigned short widePiece[256];
#endif

    err = 0;
    text = 0;
    lastHref = 0;
#if NOVA_VER > 10008
    order = 0;
#endif
    block = 0;
    afterSpace = 1;
    unread1 = 1;
    unread2 = 1;
    window = 0;
    port = 0;
#if !TARGET_OS_MAC
    unread3 = 0;
    windowDC = 0;
#endif
    ASSERT(hwnd != 0);
    ASSERT(dc != 0);
    ASSERT(tb != 0);
    if ((piece = IT_ItemCallbackGetParam("SINGLE", 0)) != 0) {
        tb->single = IT_ItemCallbackGetFlag(piece);
    } else {
#if NOVA_VER <= 10008
        while ((piece = IT_ItemCallbackGetNextRun(piece, 0, &size, 0, 0, 0)) != 0 && TEXT_EMPTY(piece))
#else
        while ((piece = IT_ItemCallbackGetNextRun(piece, 0, &size, 0, 0, 0, 0)) != 0 && TEXT_EMPTY(piece))
#endif
            ;
        if (piece == 0)
            IT_ItemCallbackGetFont(0, &size, 0, 0, 0);
        if (tb->bounds.bottom - tb->bounds.top <= size * 2)
            tb->single = 1;
    }
#line 1200
    ASSERT_STATE(tb->edit == 0);
    ASSERT_STATE(tb->links == 0);
#if TARGET_OS_MAC
#ifdef IT_UNICODE
    if (!tb->editable) {
        THROW_ERR_AS(ATSUCreateTextLayout(&tb->layout), kATErrNoMemory);
        THROW_IF((tb->text = IndirectAllocate(0)) == 0, kATErrNoMemory);
        THROW_IF((tb->lines = IndirectAllocate(0)) == 0, kATErrNoMemory);
        IndirectSetLock(tb->text, 1);
        THROW_ERR(ATSUSetTextPointerLocation(tb->layout, tb->textPointer = *tb->text, 0, 0, 0));
        ATSUSetTransientFontMatching(tb->layout, 1);
        atsuSetLayoutOptions(tb->layout, kLineOptions);
        if (tb->aligned) {
            switch (tb->align) {
            case kAlignCenter:
                atsuSetFixedLayoutControl(tb->layout, kATSUCenterAlignment, kATSULineFlushFactorTag);
                break;
            case kAlignRight:
                atsuSetFixedLayoutControl(tb->layout, kATSUEndAlignment, kATSULineFlushFactorTag);
                break;
            case kAlignLeft:
                atsuSetFixedLayoutControl(tb->layout, kATSUStartAlignment, kATSULineFlushFactorTag);
                break;
            }
        }
        err = 0;
    } else
#endif
    {
#if NOVA_VER <= 10008
        switch (tb->align) {
        case kAlignCenter:
            align = teCenter;
            break;
        case kAlignRight:
            align = teFlushRight;
            break;
        case kAlignLeft:
            align = teFlushLeft;
            break;
        default:
            align = teFlushLeft;
            break;
        }
#endif
        CopyDT_2SysRect(&view, &tb->bounds);
        CopyDT_2SysRect(&dest, &tb->bounds);
        if (tb->editable && tb->single)
            dest.right = kOffRight;
#line 1215
        THROW_IF((tb->edit = TEStyleNew(&dest, &view)) == 0, kATErrNoMemory);
#if NOVA_VER <= 10008
        TESetAlignment(align, tb->edit);
#else
        if (tb->aligned) {
            switch (tb->align) {
            case kAlignLeft:
                TESetAlignment(teFlushLeft, tb->edit);
                break;
            case kAlignCenter:
                TESetAlignment(teCenter, tb->edit);
                break;
            case kAlignRight:
                TESetAlignment(teFlushRight, tb->edit);
                break;
            }
        }
#endif
    }
    window = hwnd;
    port = dc;
#else
    if (!gIT_ControlsOpen) {
        InitCommonControls();
        gIT_ControlsOpen = 1;
    }
#if NOVA_VER > 10008
    alignStyle = 0;
    if (tb->aligned)
#endif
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
#if NOVA_VER <= 10008
        default:
            alignStyle = 0;
            break;
#endif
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
#endif
#line 1281
    THROW_IF((tb->links = IndirectAllocate(0)) == 0, kATErrNoMemory);

    THROW_IF((text = IndirectAllocate(0)) == 0, kATErrNoMemory);
    node = 0;
#if NOVA_VER <= 10008
    while ((node = IT_ItemCallbackGetNextNode(node, &face, &size, &style, &color, &href)) != 0) {
#else
    while ((node = IT_ItemCallbackGetNextNode(node, &face, &size, &style, &color, &href, &order)) != 0) {
#endif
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
#if NOVA_VER > 10008
#ifdef IT_UNICODE
            if (tb->wide)
                U2CStringCopySafe(tag, (const unsigned short *)node->name, sizeof(tag), -1);
            else
#endif
                StringCopySafe(tag, node->name, sizeof(tag));
#endif
            if (StringCompare(NODE_NAME, "P") == 0) {
                piece = "\n\n";
                block = 1;
            } else if (StringCompare(NODE_NAME, "BR") == 0) {
                piece = "\n";
                block = 1;
            } else if (StringCompare(NODE_NAME, "LI") == 0) {
                piece = kListItem;
                block = 1;
            } else if (StringCompare(NODE_NAME, "DT") == 0) {
                piece = "\n";
                block = 1;
            } else if (StringCompare(NODE_NAME, "DD") == 0) {
                piece = "\n";
                block = 1;
            } else {
                piece = 0;
            }
#ifdef IT_UNICODE
            if (tb->wide && block && piece != 0)
                piece = C2UStringCopySafe(widePiece, piece, sizeof(widePiece), -1);
#endif
            break;
        default:
            piece = 0;
            block = 0;
            break;
        }
        if (piece != 0) {
            IndirectSetLock(text, 0);
            IndirectSetSize(text, 0);
#if NOVA_VER <= 10008
#line 1335
            THROW_ERR(_IT_TextPretty(text, piece, block || (style & kStylePre) != 0 ? false : true,
                                     afterSpace));
#else
            THROW_ERR(_IT_TextPretty(text, KEEP_WIDE, piece, tb->wide,
                                     (style & kStylePre) != 0 || block ? false : true, afterSpace));
#endif
            IndirectSetLock(text, 1);
            piece = *text;
        }
#if NOVA_VER <= 10008
        if (piece == 0 || *piece == 0)
            continue;
        length = StringGetLength(piece);
#else
        if (piece == 0)
            continue;
#ifdef IT_UNICODE
        if (!tb->editable)
            length = UnicodeGetCharCount(piece);
        else
#endif
            length = StringGetLength(piece);
        if (length == 0)
            continue;
#endif
#if TARGET_OS_MAC
#if TARGET_API_MAC_CARBON && NOVA_VER > 10006
        if (!SystemMacOSXOrLater() && !gIT_InternetConfig)
#else
        if (!gIT_InternetConfig)
#endif
            style &= ~kStyleLink;
#ifdef IT_UNICODE
        if (tb->layout != 0) {
            UniCharArrayOffset from, to;

            IndirectSetLock(tb->text, 0);
            from = IndirectGetSize(tb->text) >> 1;
            err = IndirectAppendData(tb->text, piece, UnicodeGetByteCount(piece));
            IndirectSetLock(tb->text, 1);
            to = IndirectGetSize(tb->text) >> 1;
            if (tb->textPointer != *tb->text) {
                THROW_ERR(ATSUTextMoved(tb->layout, tb->textPointer = *tb->text));
            }
            THROW_ERR(ATSUTextInserted(tb->layout, from, to - from));
            link.start = start = from;
            end = to;
        } else
#endif
        {
            link.start = start = (*tb->edit)->teLength;
            (*tb->edit)->selStart = start;
            (*tb->edit)->selEnd = start;
            TEInsert(piece, length, tb->edit);
            end = (*tb->edit)->teLength;
        }
#else
        link.start = start = IT_EditTextLength(tb->edit, gIT_IsRich2);
        SendMessageA(tb->edit, EM_SETSEL, start, start);
        SendMessageA(tb->edit, EM_REPLACESEL, 0, (int32_t)piece);
        SendMessageA(tb->edit, EM_SETSEL, 0, 0);
        end = IT_EditTextLength(tb->edit, gIT_IsRich2);
#endif
        if (!tb->editable) {
            if ((style & kStyleLink) != 0 && href != 0) {
                if (href == lastHref) {
                    count = IndirectGetSize(tb->links) / sizeof(ITTextLink);
#line 1368
                    ASSERT_STATE(count != 0);
                    ((ITTextLink *)*tb->links)[count - 1].length += end - start;
                } else {
#line 1375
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
#if NOVA_VER <= 10008
#line 1393
            THROW_ERR(_IT_TextFormat(window, port, tb, &format, face, size, style, &color));
#else
            THROW_ERR(_IT_TextFormat(window, port, tb, &format, face, size, style, &color, order));
#endif
#if TARGET_OS_MAC
#ifdef IT_UNICODE
            if (tb->layout != 0) {
                THROW_ERR_AS(ATSUSetRunStyle(tb->layout, *(ATSUStyle *)&format, start, end - start),
                             kITErrUnexpected);
            } else
#endif
            {
                (*tb->edit)->selStart = start;
                (*tb->edit)->selEnd = end;
                if ((count = format.tsFace) != 0) {
                    format.tsFace = 0;
                    TESetStyle(doAll, &format, false, tb->edit);
                    format.tsFace = count;
                }
                TESetStyle(doAll, &format, false, tb->edit);
            }
#else
            count = IT_EditTextLength(tb->edit, gIT_IsRich2);
            SendMessageA(tb->edit, EM_SETSEL, start, end);
            SendMessageA(tb->edit, EM_SETCHARFORMAT, SCF_SELECTION, (int32_t)&format.cf);
            SendMessageA(tb->edit, EM_SETSEL, 0, 0);
#endif
        }
        lastHref = href;
#ifdef IT_UNICODE
        if (!tb->editable) {
            ULong u = UnicodeGetCharByIndex(piece, length - 1);

            afterSpace = AsByte(u == '\t' || u == '\n' || u == '\r' || u == ' ');
        } else
#endif
        {
#if NOVA_VER <= 10008
            afterSpace = AsByte(piece[length - 1] == '\t' || piece[length - 1] == '\n'
                                || piece[length - 1] == '\r' || piece[length - 1] == ' ');
#else
            c = *((char *)piece + length - 1);
            afterSpace = AsByte(c == '\t' || c == '\n' || c == '\r' || c == ' ');
#endif
        }
    }
    if (tb->editable) {
        piece = 0;
#if NOVA_VER <= 10008
        while ((piece = IT_ItemCallbackGetNextRun(piece, &face, &size, &style, &color, &href)) != 0
               && TEXT_EMPTY(piece))
#else
        while ((piece = IT_ItemCallbackGetNextRun(piece, &face, &size, &style, &color, &href, &order)) != 0
               && TEXT_EMPTY(piece))
#endif
            ;
        if (piece == 0)
            IT_ItemCallbackGetFont(&face, &size, &style, &color, &href);
        style &= ~kStyleLink;
#if NOVA_VER <= 10008
#line 1443
        THROW_ERR(_IT_TextFormat(window, port, tb, &format, face, size, style, &color));
#else
        THROW_ERR(_IT_TextFormat(window, port, tb, &format, face, size, style, &color, order));
#endif
#if TARGET_OS_MAC
#ifdef IT_UNICODE
        if (tb->layout != 0) {
            THROW_ERR_AS(ATSUSetRunStyle(tb->layout, *(ATSUStyle *)&format, kATSUFromTextBeginning,
                                         kATSUToTextEnd), kITErrUnexpected);
        } else
#endif
        {
            if ((*tb->edit)->teLength == 0) {
                TEInsert(" ", 1, tb->edit);
                TESetSelect(0, (*tb->edit)->teLength, tb->edit);
                TESetStyle(doAll, &format, false, tb->edit);
                TEDelete(tb->edit);
            } else {
                TESetSelect(0, (*tb->edit)->teLength, tb->edit);
                TESetStyle(doAll, &format, false, tb->edit);
            }
            TESetSelect(0, 0, tb->edit);
            TEKey(' ', tb->edit);
            TEKey(kBackspace, tb->edit);
            TESetSelect(0, (*tb->edit)->teLength, tb->edit);
        }
#else
        THROW_IF_AS((tb->font = CreateFontIndirectA(&format.lf)) == 0, GetLastError(), kATErrNoMemory);
        SendMessageA(tb->edit, WM_SETFONT, (unsigned int)tb->font, 0);
        SendMessageA(tb->edit, EM_SETSEL, 0, IT_EditTextLength(tb->edit, gIT_IsRich2));
#endif
    }
#if TARGET_OS_MAC
    if (HAS_LAYOUT(tb))
        goto done;
    TECalText(tb->edit);
    if (tb->editable)
        TEAutoView(true, tb->edit);
#else
    else {
        count = IT_EditTextLength(tb->edit, gIT_IsRich2);
        SendMessageA(tb->edit, EM_SETSEL, count, count);
        SendMessageA(tb->edit, EM_REPLACESEL, 0, (int32_t)"\r\n");
        SendMessageA(tb->edit, EM_SETSEL, 0, 0);
        SendMessageA(tb->edit, EM_SETREADONLY, 1, 0);
    }
    ShowWindow(tb->edit, SW_SHOW);
#endif
done:
    if (text != 0)
        IndirectDeallocate(text);
#if !TARGET_OS_MAC
    if (windowDC != 0)
        ReleaseDC(tb->edit, windowDC);
#endif
    return err;
}

/* the first installed FACE, else the system's font; 12 points when there is no SIZE */
// FUNCTION: EVNOVA 0x0052386d
#line 1481
static int32_t _IT_TextFormat(void *hwnd, void *dc, ITTextBox *tb, void *ref, const char *face,
#if NOVA_VER <= 10008
                  int32_t size, int32_t style, const ITColor *color)
#else
                  int32_t size, int32_t style, const ITColor *color, ULong order)
#endif
{
#ifdef IT_UNICODE
    ATSUStyle *atsu;
#endif
#if TARGET_OS_MAC
    TextStyle *format;
#else
    CHARFORMATA *cf;
    LOGFONTA *lf;
#endif
    int32_t err;
#ifdef IT_UNICODE
    ITTextStyleNode *node;
#endif
    char name[256];
#ifdef IT_UNICODE
    RGBColor rgb;
    ATSUFontID font;
    short fontFace;
#endif
#if TARGET_OS_MAC && NOVA_VER > 10008
    short number;
#endif

    err = 0;
#if TARGET_OS_MAC
#ifdef IT_UNICODE
    atsu = ref;
#endif
    format = ref;
#else
    cf = &((ITTextFormat *)ref)->cf;
    lf = &((ITTextFormat *)ref)->lf;
#endif
    ASSERT(hwnd != 0);
    ASSERT(dc != 0);
    ASSERT(tb != 0);
    ASSERT(ref != 0);
#if TARGET_OS_MAC
#ifdef IT_UNICODE
    if (tb->layout != 0) {
        *atsu = 0;
        if (order != 0) {
            for (node = tb->styles; node != 0; node = node->next) {
                if (node->order == order) {
                    *atsu = node->style;
                    goto done;
                }
            }
        }
        THROW_ERR(ATSUCreateStyle(atsu));
        THROW_IF(*atsu == 0, kATErrNoMemory);
        THROW_IF((node = MemoryAllocateClear(sizeof(ITTextStyleNode))) == 0, kATErrNoMemory);
        node->order = order;
        node->style = *atsu;
        node->next = tb->styles;
        tb->styles = node;
        TRACE_ERR(atsuFONDtoFontID(applFont, style & (kStyleBold | kStyleItalic | kStyleUnderline), &font,
                                   &fontFace));
        TRACE_ERR(atsuSetIntAttribute(*atsu, font, kATSUFontTag));
        TRACE_ERR(atsuSetFixedAttribute(*atsu, size ? size << 16 : kDefaultPoints << 16, kATSUSizeTag));
        TRACE_ERR(atsuSetQDStyleBits(*atsu, (fontFace | style)
                                            & (kStyleBold | kStyleItalic | kStyleUnderline)));
        rgb = DT_2SysColor((style & kStyleColor) != 0 ? color : &tb->fore);
        TRACE_ERR(atsuSetColor(*atsu, rgb));
    } else
#endif
    {
        MemoryClear(format, sizeof(TextStyle));
        format->tsFont = applFont;
        format->tsFace = style & (kStyleBold | kStyleItalic | kStyleUnderline);
        format->tsSize = size ? size : kDefaultPoints;
#if NOVA_VER <= 10008
        CopyDT_2SysColor(&format->tsColor, (style & kStyleColor) != 0 ? color : &tb->fore);
#else
        format->tsColor = DT_2SysColor((style & kStyleColor) != 0 ? color : &tb->fore);
#endif
    }
#else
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
#endif
    if (face != 0 && _DT_GetFontByNameList(dc, face, name) != 0) {
#if TARGET_OS_MAC && NOVA_VER > 10006
        char upper[256];
        char family[256];
#endif

#if TARGET_OS_MAC
#if NOVA_VER > 10006
        String2UpperCopySafe(upper, face, sizeof(upper));
        String2UpperCopySafe(family, name, sizeof(family));
        if (StringFindString(upper, kSystemFace) != 0 && StringCompare(family, kLucidaGrande) == 0) {
#ifdef IT_UNICODE
            if (tb->layout != 0) {
                atsuSetBooleanAttribute(*atsu, 1, kATSUQDBoldfaceTag);
                err = 0;
            } else
#endif
                format->tsFace |= bold;
        }
#endif
#if NOVA_VER <= 10008
        GetFNum(C2PString(name), &format->tsFont);
#else
        GetFNum(C2PString(name), &number);
#ifdef IT_UNICODE
        if (tb->layout != 0) {
            atsuFONDtoFontID(number, 0, &font, &fontFace);
            atsuSetIntAttribute(*atsu, font, kATSUFontTag);
            err = 0;
        } else
#endif
            format->tsFont = number;
#endif
#else
        cf->dwMask |= CFM_FACE;
        StringCopySafe(cf->szFaceName, name, sizeof(cf->szFaceName));
        StringCopySafe(lf->lfFaceName, name, sizeof(lf->lfFaceName));
#endif
    }
    if ((style & (kStyleTeletype | kStylePre)) != 0) {
#if TARGET_OS_MAC
#ifdef IT_UNICODE
        if (tb->layout != 0) {
            atsuFONDtoFontID(kFontIDMonaco, 0, &font, &fontFace);
            atsuSetIntAttribute(*atsu, font, kATSUFontTag);
            err = 0;
        } else
#endif
            format->tsFont = kFontIDMonaco;
#else
        cf->bPitchAndFamily = FIXED_PITCH;
        lf->lfPitchAndFamily = FIXED_PITCH;
#endif
    }
    if ((style & kStyleLink) != 0) {
#if TARGET_OS_MAC
#ifdef IT_UNICODE
        if (tb->layout != 0) {
            atsuSetBooleanAttribute(*atsu, 1, kATSUQDUnderlineTag);
            atsuSetColor(*atsu, DT_2SysColor(&tb->link));
            err = 0;
            goto done;
        }
#endif
        format->tsColor = DT_2SysColor(&tb->link);
        format->tsFace |= underline;
#else
        cf->crTextColor = DT_2SysColor(&tb->link);
        cf->dwEffects |= CFE_UNDERLINE;
        lf->lfUnderline = 1;
#endif
    }
#ifdef IT_UNICODE
done:
#endif
    return err;
}

/* with `collapse' runs of white space become one space, and none at the start after one; else a tab
   becomes four spaces and a line end the platform's */
// FUNCTION: EVNOVA 0x00523a35
#if NOVA_VER <= 10008
#line 1604
static int32_t _IT_TextPretty(void **out, const char *text, unsigned char collapse,
                  unsigned char afterSpace)
{
    int32_t err;
    const char *piece;
    ULong length;
    unsigned char space;
    ULong n;

    err = 0;
    ASSERT(out != 0);
    ASSERT(text != 0);
    do {
        piece = text;
        length = 1;
        space = 0;
        switch (*text) {
        case '\t':
            if (collapse) {
                space = 1;
            } else {
                length = StringGetLength(piece = "    ");
            }
            break;
        case '\r':
            if (text[1] == '\n')
                continue;
        case '\n':
            if (collapse) {
                space = 1;
            } else {
                length = StringGetLength(piece = kLineEnd);
            }
            break;
        case ' ':
            if (collapse)
                space = 1;
            break;
        }
        if (space) {
            n = IndirectGetSize(out);
            if (n != 0) {
                char last = (*(char **)out)[n - 1];

                if (last == ' ')
                    continue;
            } else if (afterSpace) {
                continue;
            }
            length = StringGetLength(piece = " ");
        }
#line 1658
        THROW_ERR(IndirectAppendData(out, piece, length));
    } while (*++text != 0);


    THROW_ERR(IndirectAppendData(out, "", 1));
done:
    return err;
}
#else
static int32_t _IT_TextPretty(void **out, unsigned char wideOut, const char *text, unsigned char wide,
                  unsigned char collapse, unsigned char afterSpace)
{
    int32_t err;
    ULong c;
#ifdef IT_UNICODE
    unsigned short buffer[256];
#endif

    err = 0;
    ASSERT(out != 0);
    ASSERT(text != 0);
#ifndef IT_UNICODE
    ASSERT(!wide && !wideOut);
#endif
    do {
        const char *here = text;
        const char *piece = text;
        unsigned char space = 0;
        ULong length;
        ULong n;
        char one[2] = { 0, 0 };

#ifdef IT_UNICODE
        if (wide) {
            UnicodeAdvancePtr((const unsigned short **)&text, &c);
            length = 2;
        } else
#endif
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
#ifdef IT_UNICODE
            if (wide) {
                if (*(const unsigned short *)text == '\n')
                    continue;
            } else
#endif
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
#ifdef IT_UNICODE
                if (wideOut) {
                    n = UnicodeGetCharCountFromBytes(*out, n);
                    c = UnicodeGetCharByIndex(*out, n - 1);
                } else
#endif
                    c = ((char *)*out)[(int32_t)n - 1];
                if (c == ' ')
                    continue;
            } else if (afterSpace) {
                continue;
            }
            piece = " ";
        }
        if (piece != here) {
#ifdef IT_UNICODE
            if (wideOut) {
                C2UStringCopySafe(buffer, piece, sizeof(buffer), -1);
                piece = (const char *)buffer;
                length = UnicodeGetByteCount((const unsigned short *)piece);
            } else
#endif
                length = StringGetLength(piece);
        }
        THROW_ERR(IndirectAppendData(out, piece, length));
    } while (c != 0);
#ifdef IT_UNICODE
    if (wideOut) {
        THROW_ERR(IndirectAppendData(out, L"", sizeof(L"")));
    } else
#endif
    {
        THROW_ERR(IndirectAppendData(out, "", 1));
    }
done:
    return err;
}
#endif

/* `track' follows the mouse with the link's outline while the button is down */
// FUNCTION: EVNOVA 0x00523b77
#line 1594
static int32_t _IT_TextCheck(void *hwnd, void *dc, ITTextBox *tb, DTSysPoint *pt, unsigned char track,
                  ITClick *click)
{
#ifdef IT_UNICODE
    ULong index;
    ULong count;
    ULong i;
    ULong start;
    ULong end;
    ULong first;
    ULong last;
    int32_t firstHeight;
    int32_t lastHeight;
    ULong lines;
    unsigned char inside;
    unsigned char lit;
    int32_t err;
    ULong lineIndex;
    ULong lineCount;
    ULong line2Index;
    ULong line2Count;
    unsigned char found;
    unsigned char done;
    ATSULine line;
    ITInputEvent event;
    ATSULine line2;
    ITRect r1;
    ITRect r2;
    ITRect r3;
    ITRect box;
    ATSUCaret start1;
    ATSUCaret start2;
    ATSUCaret end1;
    ATSUCaret end2;
    Rect view;
    Rect lineRect;
    ITPoint p1;
    ITPoint p2;
    Rect rect;
    Rect lineRect2;
    UniCharArrayOffset offset;
    UniCharArrayOffset offset2;
    Point a;
    Point b;
    Boolean leading2;
    Boolean leading;
#else
    int32_t err;
#if TARGET_OS_MAC
    ULong lines;
#else
    HDC windowDC;
#endif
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
#if !TARGET_OS_MAC
    ULong lineStart;
    ULong next;
    ULong lineEnd;
    unsigned char unread; /* only cleared, for each link */
    RECT client;
    POINT pos;
#endif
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
#if !TARGET_OS_MAC
    ULong selStart;
    ULong selEnd;
#endif
#endif

    err = 0;
#if !TARGET_OS_MAC
    windowDC = 0;
#endif
    ASSERT(hwnd != 0);
    ASSERT(dc != 0);
    ASSERT(tb != 0);
    ASSERT(pt != 0);
    ASSERT(click != 0);



    ASSERT_STATE(HAS_TEXT(tb));
    ASSERT_STATE(tb->links != 0);
#if !TARGET_OS_MAC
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
#else
#ifdef IT_UNICODE
    if (tb->layout != 0) {
        lineCount = 0;
        if (tb->lines != 0)
            lineCount = IndirectGetSize(tb->lines) / sizeof(ATSULine);
        view = DT_2SysRect(&tb->bounds);
        for (lineIndex = 0; lineIndex < lineCount; lineIndex++) {
            line = (*(ATSULine **)tb->lines)[lineIndex];
            lineRect = view;
            if (tb->rotation == 0) {
                lineRect.top = view.top + SFix32_To_SInt32(line.offset - line.ascent);
                lineRect.bottom = view.top + SFix32_To_SInt32(line.offset + line.descent);
            } else {
                lineRect.right = view.right - SFix32_To_SInt32(line.offset + line.ascent);
                lineRect.left = view.right - SFix32_To_SInt32(line.offset - line.descent);
            }
            if (PtInRect(*pt, &lineRect))
                break;
        }
        if (lineIndex < lineCount) {
            offset = offset2 = line.start;
            if (tb->rotation == 0) {
                Fixed y = line.offset - SInt32_To_SFix32(pt->v - view.top);

                ATSUPositionToOffset(tb->layout, SInt32_To_SFix32(pt->h - lineRect.left), y, &offset,
                                     &leading2, &offset2);
            } else {
                Fixed x = SInt32_To_SFix32(pt->v - lineRect.right); /* BUG: lineRect.top is meant */

                ATSUPositionToOffset(tb->layout, SInt32_To_SFix32(view.right - pt->h) - line.offset, x,
                                     &offset, &leading2, &offset2);
            }
            index = offset;
            err = 0;
        }
    } else
#endif
        index = TEGetOffset(*pt, tb->edit);
#endif
    count = IndirectGetSize(tb->links) / sizeof(ITTextLink);
    for (i = 0; i < count; i++) {
#if !TARGET_OS_MAC
        unread = 0;
#endif
        start = ((ITTextLink *)*tb->links)[i].start;
        end = start + ((ITTextLink *)*tb->links)[i].length;
#line 1748
        ASSERT_STATE(((ITTextLink *)*tb->links)[i].href != 0);
        if (index >= end)
            continue;
        if (index < start)
            break;
#if NOVA_VER > 10008
        DT_SetRect(&r1, 0, 0, 0, 0);
        DT_SetRect(&r2, 0, 0, 0, 0);
        DT_SetRect(&r3, 0, 0, 0, 0);
#endif
#ifdef IT_UNICODE
        if (tb->layout != 0) {
            line2Count = 0;
            found = 0;
            done = 0;
            if (tb->lines != 0)
                line2Count = IndirectGetSize(tb->lines) / sizeof(ATSULine);
            rect = DT_2SysRect(&tb->bounds);
            for (line2Index = 0; line2Index < line2Count && !done; line2Index++) {
                line2 = (*(ATSULine **)tb->lines)[line2Index];
                lineRect2 = rect;
                if (tb->rotation == 0) {
                    lineRect2.top = rect.top + SFix32_To_SInt32(line2.offset - line2.ascent);
                    lineRect2.bottom = rect.top + SFix32_To_SInt32(line2.offset + line2.descent);
                } else {
                    lineRect2.right = rect.right - SFix32_To_SInt32(line2.offset + line2.ascent);
                    lineRect2.left = rect.right - SFix32_To_SInt32(line2.offset - line2.descent);
                }
                if (!found && start < line2.end) {
                    found = 1;
                    if (end <= line2.end) {
                        done = 1;
                        ATSUOffsetToPosition(tb->layout, start, true, &start1, &start2, &leading);
                        ATSUOffsetToPosition(tb->layout, end, false, &end1, &end2, &leading);
                    } else {
                        ATSUOffsetToPosition(tb->layout, start, true, &start1, &start2, &leading);
                        ATSUOffsetToPosition(tb->layout, line2.end, false, &end1, &end2, &leading);
                    }
                    if (tb->rotation == 0) {
                        if (start1.fX < end1.fX) {
                            lineRect2.left += SFix32_To_SInt32(start1.fX);
                            if (done)
                                lineRect2.right = lineRect2.left + SFix32_To_SInt32(end1.fX); /* BUG: left has moved */
                        } else {
                            lineRect2.right = lineRect2.left + SFix32_To_SInt32(start1.fX);
                            if (done)
                                lineRect2.left += SFix32_To_SInt32(end1.fX);
                        }
                    } else {
                        if (start1.fY < end1.fY) {
                            lineRect2.top += SFix32_To_SInt32(start1.fY);
                            if (done)
                                /* BUG: start1 for end1, and top has moved */
                                lineRect2.bottom = lineRect2.top + SFix32_To_SInt32(start1.fY);
                        } else {
                            lineRect2.bottom = lineRect2.top + SFix32_To_SInt32(start1.fY);
                            if (done)
                                lineRect2.top += SFix32_To_SInt32(end1.fY);
                        }
                    }
                    if (done)
                        r1 = Sys2DT_Rect(&lineRect2);
                } else if (!done && end <= line2.end) {
                    done = 1;
                    ATSUOffsetToPosition(tb->layout, line2.start, true, &start1, &start2, &leading);
                    ATSUOffsetToPosition(tb->layout, end, false, &end1, &end2, &leading);
                    if (tb->rotation == 0) {
                        if (start1.fX < end1.fX)
                            lineRect2.right = lineRect2.left + SFix32_To_SInt32(end1.fX);
                        else
                            lineRect2.left += SFix32_To_SInt32(end1.fX);
                    } else {
                        if (start1.fY < end1.fY)
                            lineRect2.bottom = lineRect2.top + SFix32_To_SInt32(end1.fY);
                        else
                            lineRect2.top += SFix32_To_SInt32(end1.fY);
                    }
                    if ((r1.bottom = lineRect2.top) != 0) { /* BUG: == is meant */
                        r2 = Sys2DT_Rect(&lineRect2);
                    } else {
                        r2 = Sys2DT_Rect(&rect);
                        r3 = Sys2DT_Rect(&lineRect2);
                        if (tb->rotation == 0) {
                            r2.top = r1.bottom;
                            r2.bottom = r3.top;
                        } else {
                            r2.left = r1.right;
                            r2.right = r3.left;
                        }
                    }
                }
            }
        } else
#endif
        {
#if TARGET_OS_MAC
            lines = (*tb->edit)->nLines;
            for (first = 0; first < lines; first++) {
                if ((*tb->edit)->lineStarts[first + 1] >= start)
                    break;
            }
            for (last = first; last < lines; last++) {
                if ((*tb->edit)->lineStarts[last + 1] >= end)
                    break;
            }
            firstHeight = TEGetHeight(first, first, tb->edit);
            lastHeight = TEGetHeight(last, last, tb->edit);
            a = TEGetPoint(start, tb->edit);
            b = TEGetPoint(end, tb->edit);
            a.v -= firstHeight;
            b.v -= lastHeight;
            rect = (*tb->edit)->destRect;
#else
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
#endif
#if NOVA_VER <= 10008
            DT_SetRect(&r1, 0, 0, 0, 0);
            DT_SetRect(&r2, 0, 0, 0, 0);
            DT_SetRect(&r3, 0, 0, 0, 0);
#endif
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
#if !TARGET_OS_MAC
            POINT offset = { 0, 0 };

            MapWindowPoints(hwnd, tb->edit, &offset, 1);
#endif
            IT_ItemCallbackSoundEvent(kViewEventPressed);
            _IT_HiliteLink(hwnd, dc, tb, &r1, &r2, &r3);
            for (lit = inside = 1;
                 InputReadMouseState(hwnd, &event) && (event.modifiers & kModStillDown) != 0; lit = inside) {
#if !TARGET_OS_MAC
                event.where.h += offset.x;
                event.where.v += offset.y;
#endif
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
#if !TARGET_OS_MAC
done:
    GetClientRect(tb->edit, &client);
    SendMessageA(tb->edit, EM_SETTARGETDEVICE, (unsigned int)tb->textDC,
                 (client.right - client.left) * kTwipsPerInch /
                 GetDeviceCaps(tb->textDC, LOGPIXELSX));
    if (windowDC != 0)
        ReleaseDC(tb->edit, windowDC);
#endif
    return err;
}

/* inverts a link's outline; Windows ignores the window and the text box */
// FUNCTION: EVNOVA 0x005242e2
static void _IT_HiliteLink(void *hwnd, void *dc, ITTextBox *tb, const ITRect *r1, const ITRect *r2,
                  const ITRect *r3)
{
    DTSysRect r;
#if TARGET_OS_MAC
    RGBColor rgb;
    RGBColor saved;

    GetBackColor(&saved);
#ifdef IT_UNICODE
    if (!SystemMacOSXOrLater())
#endif
    {
        RGBBackColor(CopyDT_2SysColor(&rgb, &tb->link));
        HiliteColor(CopyDT_2SysColor(&rgb, &tb->fore));
    }
    LMSetHiliteMode(LMGetHiliteMode() & ~kHiliteMask);
    InvertRect(CopyDT_2SysRect(&r, r1));
    LMSetHiliteMode(LMGetHiliteMode() & ~kHiliteMask);
    InvertRect(CopyDT_2SysRect(&r, r2));
    LMSetHiliteMode(LMGetHiliteMode() & ~kHiliteMask);
    InvertRect(CopyDT_2SysRect(&r, r3));
    LMGetHiliteRGB(&rgb);
    HiliteColor(&rgb);
    RGBBackColor(&saved);
#if NOVA_VER > 10008
    QDFlushPortBuffer(GetWindowPort(hwnd), 0);
#endif
#else

    InvertRect(dc, CopyDT_2SysRect(&r, r1));
    InvertRect(dc, CopyDT_2SysRect(&r, r2));
    InvertRect(dc, CopyDT_2SysRect(&r, r3));
#endif
}
