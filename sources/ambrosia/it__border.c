/* BORDER: a frame or a rule, with a title in its top edge */

#include "burgertypes.h"
#include "burgerplat.h"
#include "burger.h"
#include "ambrosia.h"
#include "win32.h"
#include "ittoolkit.h"

typedef struct ITBorder {
    void **title;
    ITColor fore;
    ITColor back;
    unsigned char foreSet;
    unsigned char backSet;
    unsigned char chipped;
    unsigned short line;
    short indent;                                /* raised above 0, sunk below */
    int32_t align;                               /* of the title */
    ITRect bounds;
    unsigned char active;
    unsigned char visible;
} ITBorder;

#define kLineNone           0
#define kLineDotted         1
#define kLineSolid          2
#define kTitleFontSize      9
#define kTitleMinWidth      20
#define kTitleInset         12      /* the gap in the top edge starts this far in */
#define kTitleMargin        2       /* between the gap's ends and the title */
#define kGapSlack           4
#define kChipDepth          16
#define kThumbWidth         GetSystemMetrics(SM_CXHTHUMB)
#define kThumbHeight        GetSystemMetrics(SM_CYVTHUMB)

#define STEP(indent)        ((indent) < 0 ? -1 : 1)

static int32_t _IT_BorderDraw(void *hwnd, void *dc, ITBorder *border, unsigned char fill);
static int32_t _IT_BorderEmboss(ITImage *image, ITRect *r, int32_t indent, int32_t gapLeft, int32_t gapRight,
                  unsigned char chipped, unsigned char dotted, unsigned char fill,
                  const ITColor *lineColor, const ITColor *portBack, const ITColor *boxBack);

// FUNCTION: EVNOVA 0x0051fe38
int32_t IT_BorderHandler(void *hwnd, void *dc, ITElement *element, void **data, ULong msg, void *a,
                          void *b)
{
    ITBorder *border = *data;
    unsigned char wide = 0;
    int32_t err = 0;
    char *value;
    char text[256];
    DTSysPoint pt;
    DTSysColor color;

    ASSERT(data != 0);
    ASSERT(*data != 0);

    if (msg == kMsgCreate)
        ASSERT_STATE(IndirectGetSize(data) == 0);
    if (msg != kMsgCreate)
        ASSERT_STATE(IndirectGetSize(data) != 0);
    switch (msg) {
    case kMsgCreate:

        THROW_ERR(IndirectSetSize(data, sizeof(ITBorder)));
        IndirectSetLock(data, 1);
        border = *data;
        MemoryClear(*data, sizeof(ITBorder));
        THROW_IF((border->title = IndirectAllocate(0)) == 0, kATErrNoMemory);
        border->fore = gDT_ColorBlack;
        border->back = gDT_ColorWhite;
        border->line = kLineSolid;
        border->align = 0;
        border->chipped = 0;
        border->indent = 0;
        border->visible = 1;
        border->active = 1;
        if ((value = IT_ItemCallbackGetParam("LINE", 0)) != 0) {
            String2UpperCopySafe(text, value, sizeof(text));
            if (StringCompare(text, "NONE") == 0)
                border->line = kLineNone;
            else if (StringCompare(text, "DOTTED") == 0)
                border->line = kLineDotted;
            else if (StringCompare(text, "DASHED") == 0)
                border->line = kLineDotted;
        }
        IT_ItemCallbackGetAlign(&border->align);
        if ((value = IT_ItemCallbackGetParam("INDENT", 0)) != 0)
            border->indent = IT_ItemCallbackGetNumber(value);
        if ((value = IT_ItemCallbackGetParam("CHIPPED", 0)) != 0)
            border->chipped = IT_ItemCallbackGetFlag(value);
        if ((value = IT_ItemCallbackGetParam("FGCOLOR", 1)) != 0) {
            border->fore = IT_ItemCallbackGetColor(value);
            border->foreSet = 1;
        }
        if ((value = IT_ItemCallbackGetParam("BGCOLOR", 1)) != 0) {
            border->back = IT_ItemCallbackGetColor(value);
            border->backSet = 1;
        }
        break;
    case kMsgOpen:
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        THROW_IF_AS((color = GetTextColor(dc)) == CLR_INVALID, GetLastError(), kATErrNoMemory);
        if (!border->foreSet)
            CopySys2DT_Color(&border->fore, &color);
        THROW_IF_AS((color = GetBkColor(dc)) == CLR_INVALID, GetLastError(), kATErrNoMemory);
        if (!border->backSet)
            CopySys2DT_Color(&border->back, &color);
        break;
    case kMsgClose:
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        break;
    case kMsgDispose:
        if (border->title != 0) {
            IndirectDeallocate(border->title);
            border->title = 0;
        }
        IndirectSetLock(data, 0);
        TRACE_ERR(IndirectSetSize(data, 0));
        break;
    case kMsgHitTest:
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        ASSERT(a != 0);
        ASSERT(b != 0);
        break;
    case kMsgClick:
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        ASSERT(a != 0);
        ASSERT(b != 0);
        break;
    case kMsgPaint:
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);

        if (!DT_IsRectReallyEmpty(&border->bounds))
            THROW_ERR(_IT_BorderDraw(hwnd, dc, border, 1));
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
        break;
    case kMsgKey:
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        ASSERT(a != 0);
        ASSERT(b != 0);
        break;
    case kMsgPress:
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        break;
    case kMsgCursor:
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        ASSERT(a != 0);
        ASSERT(b != 0);
        *(unsigned short *)b = 0;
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
        border->active = AsByte(msg == kMsgActivate);
        if (0)
            THROW_ERR(_IT_BorderDraw(hwnd, dc, border, 0));
        break;
    case kMsgItems:
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        ASSERT(b != 0);
        break;
    case kMsgFocus:
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        break;
    case kMsgGetBounds:
        ASSERT(b != 0);
        *(ITRect *)b = border->bounds;
        break;
    case kMsgBounds:
        ASSERT(a != 0);
        border->bounds = *(ITRect *)a;
        break;
    case kMsgGetTitle:
        ASSERT(b != 0);
        ASSERT_STATE(border->title != 0);
        THROW_ERR(IndirectReplace(b, border->title));
        break;
    case kMsgTitle:

        ASSERT(a != 0);
        ASSERT_STATE(border->title != 0);
        THROW_ERR(IndirectReplace(border->title, a));
        break;
    case kMsgGetText:

        ASSERT(b != 0);

        THROW_ERR(IndirectSetSize(b, 0));
        break;
    case kMsgSetText:

        ASSERT(a != 0);

        THROW(kATErrUnsupported);
        break;
    case kMsgGetValue:

        ASSERT(b != 0);
        *(int32_t *)b = 0;
        break;
    case kMsgSetValue:
        THROW(kATErrUnsupported);
        break;
    case kMsgVisible:

        ASSERT(b != 0);
        *(unsigned char *)b = border->visible;
        break;
    case kMsgShow:
        border->visible = AsByte(a);
        break;
    case kMsgEnabled:
        ASSERT(b != 0);
        *(unsigned char *)b = 0;
        break;
    case kMsgEnable:
        a != 0 ? true : false; /* a border keeps no such state */
        break;
    case kMsgGetFore:
    case kMsgGetBack:
        ASSERT(a != 0);
        ASSERT(b != 0);
        *(ITColor *)b = msg == kMsgGetFore ? border->fore : border->back;
        break;
    case kMsgFore:
    case kMsgBack:
        ASSERT(a != 0);
        ASSERT(b != 0);
        if (msg == kMsgFore) {
            border->fore = *(ITColor *)b;
            border->foreSet = 1;
        } else {
            border->back = *(ITColor *)b;
            border->backSet = 1;
        }
        break;
    }
done:
    return err;
}

// FUNCTION: EVNOVA 0x0052030b
static int32_t _IT_BorderDraw(void *hwnd, void *dc, ITBorder *border, unsigned char fill)
{
    int32_t err = 0;
    ITImage *image = 0;
    int32_t gapLeft;
    int32_t width;
    int32_t length;
    int32_t count;
    ITColor color;
    ITColor back;
    ITTextInfo info;
    int32_t ltr;

    ASSERT(hwnd != 0);
    ASSERT(dc != 0);
    ASSERT(border != 0);

    THROW_IF((image = DT_ContextCreateRaw(dc, 1)) == 0, kATErrNoMemory);

    THROW_ERR(DT_GetFillColor(image, &color));
    THROW_ERR(DT_GetFillBackColor(image, &back));
    color = border->fore;
    if (!border->active) {
        color.red = (color.red + 0xffU) >> 1;
        color.green = (color.green + 0xffU) >> 1;
        color.blue = (color.blue + 0xffU) >> 1;
    }
    THROW_ERR(DT_ResetAttributes(image, 1, 1, 1, 0, 0));
    THROW_ERR(DT_SetTextSize(image, kTitleFontSize));
    length = IndirectGetSize(border->title);
    if (length != 0 && border->bounds.right - border->bounds.left > kTitleMinWidth) {
        ltr = 1;
        {
            gapLeft = (border->bounds.right - border->bounds.left) * 2 / 3;
            width = DT_GetTextWidth(image, *border->title, length);
            while (width > gapLeft && length != 0)
                width = DT_GetTextWidth(image, *border->title, --length) + DT_GetTextWidth(image, "...", 3);
        }
        count = length;
        switch (border->align) {
        case kAlignLeft:
            gapLeft = border->bounds.left + kTitleInset;
            length = border->bounds.left + kTitleInset + kTitleMargin + width * ltr + kTitleMargin;
            width = border->bounds.left + kTitleInset + kTitleMargin + (ltr < 0 ? width * ltr : 0);
            break;
        case kAlignRight:
            gapLeft = border->bounds.right - kTitleInset - kTitleMargin - width * ltr - kTitleMargin;
            length = border->bounds.right - kTitleInset;
            width = border->bounds.right - kTitleInset - kTitleMargin - (ltr < 0 ? 0 : width);
            break;
        case 0:
        default:
            /* BUG: placed from 0, not from the box's left edge */
            gapLeft = (border->bounds.right - border->bounds.left) / 2 - (ltr * width) / 2 - kTitleMargin;
            length = (border->bounds.right - border->bounds.left) / 2 + ltr * width - (ltr * width) / 2
                + kTitleMargin;
            width = (border->bounds.right - border->bounds.left) / 2 - width / 2;
            break;
        }
    } else {
        width = gapLeft = length = count = 0;
    }
    THROW_ERR(_IT_BorderEmboss(image, &border->bounds, border->indent, gapLeft, length,
                     border->chipped, AsByte(border->line == kLineDotted),
                     fill, border->line == kLineNone ? 0 : &color, &back, &border->back));

    THROW_ERR(DT_GetTextInfo(image, &info));
    THROW_ERR(DT_SetTextColor(image, &color));
    if (count != 0) {
        IndirectSetLock(border->title, 1);
        {
            THROW_ERR(DT_DrawTextAt(image, width, ((ULong)(info.ascent - info.descent) >> 1)
                                    + border->bounds.top,
                         *border->title, count));
            if (count < IndirectGetSize(border->title))
                THROW_ERR(DT_DrawText(image, "...", 3));
        }
        IndirectSetLock(border->title, 0);
    }
done:
    if (image != 0)
        DT_ContextDispose(image);
    return err;
}

/* the bevels outside the outline are shaded from `portBack', those inside from `boxBack' */
// FUNCTION: EVNOVA 0x0052061c
static int32_t _IT_BorderEmboss(ITImage *image, ITRect *r, int32_t indent, int32_t gapLeft, int32_t gapRight,
                  unsigned char chipped, unsigned char dotted, unsigned char fill,
                  const ITColor *lineColor, const ITColor *portBack, const ITColor *boxBack)
{
    int32_t err = 0;
    ITImage *port = 0;
    unsigned char rule = 0;
    ULong i;
    ITColor lit;
    ITColor shade;
    ITRect box;

    ASSERT(image != 0);
    ASSERT(r != 0);
    if (dotted)
        ASSERT(portBack != 0);
    if (fill)
        ASSERT(boxBack != 0);

    THROW_IF((port = DT_ContextCreateRaw(DT_PeekAtSysContext(image), 1)) == 0, kATErrNoMemory);
    if (gapLeft == gapRight) {
        gapLeft = r->right;
        gapRight = r->left;
    } else {
        gapLeft = gapLeft - kGapSlack <= r->left ? r->left : gapLeft - kGapSlack;
        gapRight = gapRight + kGapSlack >= r->right ? r->right : gapRight + kGapSlack;
    }
    rule = DT_IsRectEmpty(r);
    THROW_ERR(DT_ResetAttributes(port, 1, 1, 0, 0, 0));
    if (fill) {

        THROW_ERR(DT_SetFillBackColor(port, boxBack));
        if (!chipped) {
            THROW_ERR(DT_EraseRect(port, r));
        } else {
            box = *r;
            box.right -= kThumbWidth;
            THROW_ERR(DT_EraseRect(port, &box));
            box = *r;
            box.left = box.right - kThumbWidth;
            box.bottom -= kThumbHeight;

            THROW_ERR(DT_EraseRect(port, &box));
        }
    }
    if (lineColor != 0) {

        THROW_ERR(DT_SetLineAttributes(port, lineColor,
                         dotted || portBack ? portBack : boxBack ? boxBack : 0,
                         dotted ? gDT_PatternMdGray : gDT_PatternBlack, 1));
        if (rule && r->top != r->bottom) {

            THROW_ERR(DT_SetPenLocation(port, r->left, r->top));
            THROW_ERR(DT_DrawLineTo(port, r->left, r->bottom));
        } else if (rule) {

            THROW_ERR(DT_SetPenLocation(port, r->left, r->top));
            if (gapLeft != gapRight) {
                THROW_ERR(DT_DrawLineTo(port, gapLeft, r->top));

                THROW_ERR(DT_SetPenLocation(port, gapRight, r->top));
            }
            THROW_ERR(DT_DrawLineTo(port, r->right, r->top));
        } else {

            THROW_ERR(DT_SetPenLocation(port, gapLeft, r->top));
            THROW_ERR(DT_DrawLineTo(port, r->left, r->top));
            THROW_ERR(DT_DrawLineTo(port, r->left, r->bottom));
            if (chipped) {

                THROW_ERR(DT_DrawLineTo(port, r->right - kThumbWidth, r->bottom));
                THROW_ERR(DT_DrawLineTo(port, r->right - kThumbWidth,
                                   r->bottom - kChipDepth)); /* BUG: kThumbHeight is meant */

                THROW_ERR(DT_DrawLineTo(port, r->right, r->bottom - kThumbHeight));
            } else

                THROW_ERR(DT_DrawLineTo(port, r->right, r->bottom));

            THROW_ERR(DT_DrawLineTo(port, r->right, r->top));
            THROW_ERR(DT_DrawLineTo(port, gapRight, r->top));
        }
    }
    if (indent != 0 && portBack != 0) {
        lit = shade = *portBack;
        DT_ColorLighten(&lit);
        DT_ColorDarken(&shade);

        THROW_ERR(DT_SetLineAttributes(port, portBack = indent < 0 ? &lit : &shade, 0, gDT_PatternBlack, 1));

        if (rule)
            THROW_ERR(DT_SetPixel(port, r->left - 1, r->top, portBack));
        if (rule && gapLeft != gapRight)
            THROW_ERR(DT_SetPixel(port, gapRight - 1, r->top, portBack));
        if (lineColor != 0)
            DT_RectInset(r, -1, -1);
        for (i = 0; i != indent; i += STEP(indent)) {
            DT_RectInset(r, -i, -i);
            if (rule) {

                THROW_ERR(DT_SetPenLocation(port, r->left + 1 + i * 2, r->top));
                if (gapLeft != gapRight) {
                    THROW_ERR(DT_DrawLineTo(port, gapLeft - i, r->top));

                    THROW_ERR(DT_SetPenLocation(port, gapRight + i, r->top));
                }
                THROW_ERR(DT_DrawLineTo(port, r->right - 1 - i * 2, r->top));
            } else {

                THROW_ERR(DT_SetPenLocation(port, gapLeft - i, r->top));
                THROW_ERR(DT_DrawLineTo(port, r->left, r->top));
                THROW_ERR(DT_DrawLineTo(port, r->left, r->bottom - 1));

                THROW_ERR(DT_SetPenLocation(port, r->right - 1, r->top));
                THROW_ERR(DT_DrawLineTo(port, gapRight + i, r->top));
            }
            DT_RectInset(r, i, i);
        }
        if (lineColor != 0)
            DT_RectInset(r, 1, 1);

        THROW_ERR(DT_SetLineAttributes(port, portBack = indent < 0 ? &shade : &lit, 0, gDT_PatternBlack, 1));

        if (rule)
            THROW_ERR(DT_SetPixel(port, r->right + 1, r->top, portBack));
        if (rule && gapLeft != gapRight)
            THROW_ERR(DT_SetPixel(port, gapLeft + 1, r->top, portBack));
        if (lineColor != 0)
            DT_RectInset(r, -1, -1);
        for (i = 0; i != indent; i += STEP(indent)) {
            DT_RectInset(r, -i, -i);
            if (rule) {

                THROW_ERR(DT_SetPenLocation(port, r->left + 1 + i * 2, r->bottom));
                if (gapLeft != gapRight) {
                    THROW_ERR(DT_DrawLineTo(port, gapLeft - i, r->bottom));

                    THROW_ERR(DT_SetPenLocation(port, gapRight + i, r->bottom));
                }
                THROW_ERR(DT_DrawLineTo(port, r->right - 1 - i * 2, r->bottom));
            } else {

                THROW_ERR(DT_SetPenLocation(port, r->left + 1, r->bottom));
                if (chipped) {
                    THROW_ERR(DT_DrawLineTo(port, r->right - kThumbWidth,
                                       r->bottom));

                    THROW_ERR(DT_DrawLineTo(port, r->right - kThumbWidth,
                                       r->bottom - kThumbHeight));

                    THROW_ERR(DT_DrawLineTo(port, r->right, r->bottom - kThumbHeight));
                } else

                    THROW_ERR(DT_DrawLineTo(port, r->right, r->bottom));

                THROW_ERR(DT_DrawLineTo(port, r->right, r->top + 1));
            }
            DT_RectInset(r, i, i);
        }
        if (lineColor != 0)
            DT_RectInset(r, 1, 1);
    }
    if (indent != 0 && !rule && boxBack != 0) {
        lit = shade = *boxBack;
        DT_ColorLighten(&lit);
        DT_ColorDarken(&shade);

        THROW_ERR(DT_SetLineAttributes(port, boxBack = indent < 0 ? &lit : &shade, 0, gDT_PatternBlack, 1));

        if (lineColor != 0 && gapLeft != gapRight)
            THROW_ERR(DT_SetPixel(port, gapRight - 1, r->top, boxBack));
        DT_RectInset(r, 1, 1);
        for (i = 0; i != indent; i += STEP(indent)) {
            DT_RectInset(r, i, i);

            THROW_ERR(DT_SetPenLocation(port, r->left + 1, r->bottom));
            if (chipped) {

                THROW_ERR(DT_DrawLineTo(port, r->right - kThumbWidth, r->bottom));

                THROW_ERR(DT_DrawLineTo(port, r->right - kThumbWidth,
                                   r->bottom - kThumbHeight));

                THROW_ERR(DT_DrawLineTo(port, r->right, r->bottom - kThumbHeight));
            } else

                THROW_ERR(DT_DrawLineTo(port, r->right, r->bottom));

            THROW_ERR(DT_DrawLineTo(port, r->right, r->top + 1));
            DT_RectInset(r, -i, -i);
        }
        DT_RectInset(r, -1, -1);

        THROW_ERR(DT_SetLineAttributes(port, boxBack = indent < 0 ? &shade : &lit, 0, gDT_PatternBlack, 1));

        if (lineColor != 0 && gapLeft != gapRight)
            THROW_ERR(DT_SetPixel(port, gapLeft + 1, r->top, portBack)); /* BUG: boxBack is meant */
        DT_RectInset(r, 1, 1);
        for (i = 0; i != indent; i += STEP(indent)) {
            DT_RectInset(r, i, i);

            THROW_ERR(DT_SetPenLocation(port, gapLeft - i, r->top));
            THROW_ERR(DT_DrawLineTo(port, r->left, r->top));
            THROW_ERR(DT_DrawLineTo(port, r->left, r->bottom - 1));
            THROW_ERR(DT_SetPenLocation(port, r->right - 1, r->top));
            THROW_ERR(DT_DrawLineTo(port, gapRight + i, r->top));
            DT_RectInset(r, -i, -i);
        }
        DT_RectInset(r, -1, -1);
    }
done:
    if (port != 0)
        DT_ContextDispose(port);
    return err;
}
