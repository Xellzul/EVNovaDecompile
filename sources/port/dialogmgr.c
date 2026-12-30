// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* the port's Dialog, Control and List Managers, its window and its popup menus */
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>
#include "burgerplat.h"
#include "win32.h"

#include "macport.h"
#include "gametypes.h"
#include "game.h"
#include "burger.h"
#include "render.h"
#include "sound.h"
#include "dialogs.h"
#include "cefix.h"
#include "endianswap.h"

/* the kinds of dialog items; the Dialog Manager's own numbers but for kListItem */
#define kUserItem            0
#define kHelpItem            1
#define kButtonItem          4
#define kCheckBoxItem        5
#define kRadioButtonItem     6
#define kResourceControlItem 7
#define kStaticTextItem      8
#define kEditTextItem        0x10
#define kIconItem            0x20
#define kPictureItem         0x40
#define kListItem            128     /* a popup menu */

#define kListLabelWidth      100     /* the menu's title stands before the box */
#define kListRowHeight       20
#define kCaretTicks          15
#define kMaxOpenDialogs      16

DialogPtr gTopDialog;
int32_t gNumOpenDialogs;
DialogPtr gOpenDialogs[kMaxOpenDialogs];
int32_t cursorBlinkTick;
NOVA_STATIC int32_t gLastModifiers;
#if NOVA_VER > 10006
uint32_t gClickTime;
DialogPtr gClickDialog;
ControlRecord *gClickItem;
#endif

/* a popup menu: its title and its items */
typedef struct DlgListEntry {
    char text[256];
    char flag;
} DlgListEntry;

#if NOVA_VER <= 10006
#define kListItemMax 16
#else
#define kListItemMax 256
#endif

typedef struct DlgListRec {
    char title[256];
    int32_t count;
    DlgListEntry item[kListItemMax];
} DlgListRec;

int32_t gCaretPhase = 1; /* 0x00576130 */

#if NOVA_VER > 10006
static const RGBColor bevelGray1 = { 50000, 50000, 50000 };
static const RGBColor bevelGray2 = { 35000, 35000, 35000 };
static const RGBColor bevelGray3 = { 25000, 25000, 25000 };
static const RGBColor bevelGray4 = { 15000, 15000, 15000 };
#endif

EXTERN_C_BEGIN

/* a CNTL resource: only min (a MENU ID there), procID, refCon and the title are used */
#pragma options align=packed
typedef struct CntlTemplate {
    Rect bounds;
    short value;
    char visible;
    char filler;
    short max;
    short min;
    short procID;
    int32_t refCon;
    unsigned char title[1];         /* a Str255 */
} CntlTemplate;

/* a DLOG resource; behind the title, at an even address, stands the word that places the window */
typedef struct DialogTemplate {
    Rect boundsRect;
    short procID;
    Boolean visible;
    Boolean filler1;
    Boolean goAwayFlag;
    Boolean filler2;
    int32_t refCon;
    short itemsID;
    unsigned char title[1];         /* a Str255 */
} DialogTemplate;
#pragma options align=reset

#define kCNTLType 0x434e544c    /* 'CNTL' */
#define kMENUType 0x4d454e55    /* 'MENU' */
#define kDLOGType 0x444c4f47    /* 'DLOG' */
#define kDITLType 0x4449544c    /* 'DITL' */

#define popupMenuProc        1008
#define kPopupAddResProc     1012   /* popupMenuProc + popupUseAddResMenu: refCon is a resource type */

/* a control is one of its dialog's items, which owns all of it */
static __inline void DisposeControl(void *ctl)
{
}

typedef char (*DialogEventProc)(DialogPtr dlg, EventRecord *ev,
                                short *itemHit);

/* KeyboardGet2's characters */
#define ASCII_BACKSPACE  0x08
#define ASCII_TAB        0x09
#define ASCII_DOWNARROW  0x0a
#define ASCII_UPARROW    0x0b
#define ASCII_RETURN     0x0d
#define ASCII_ESCAPE     0x1b
#define ASCII_SPACE      0x20
#define ASCII_RIGHTARROW 0x15
#define ASCII_LEFTARROW  0x96
#define ASCII_DELETE     0x97

// FUNCTION: EVNOVA 0x004cea90
ControlRecord *GetDialogItemRecord(DialogPtr dlg, int item)
{
    ControlRecord *rec;

    if (item >= 1 && item <= dlg->itemCount)
        rec = &dlg->items[item - 1];
    else
        rec = NULL;
    return rec;
}

// FUNCTION: EVNOVA 0x004ceac0
#if NOVA_VER <= 10006
void LoadMenuListItem(ControlRecord *rec, int32_t menuID, unsigned char *promptTitle)
#else
void LoadMenuListItem(ControlRecord *rec, int32_t menuID, unsigned char *promptTitle, int32_t resType)
#endif
{
    DlgListRec *list;
    Handle h;
    unsigned char *p;
    DlgListEntry *item;
    Str255 title;
    Str255 entry;
    unsigned char flag;

    h = GetResource(kMENUType, menuID);
    if (h == NULL)
        return;
    LockAHandle(h);
    p = (unsigned char *)*h;
    rec->kind = kListItem;
    rec->data = AllocAPointer(sizeof(DlgListRec));
    rec->value = 1;
    list = (DlgListRec *)rec->data;
    /* menuID, procID, enableFlags: the answers are dropped */
    SwapEndianShort((unsigned short *)p);
    SwapEndianShort((unsigned short *)(p + 6));
    SwapEndianLong((uint32_t *)(p + 10));
    title[0] = p[14];
    p += 15;
    memcpy(&title[1], p, title[0]);
    p += title[0];
#ifdef CEFIX /* F13.05 */
    PStr2CStr(list->title, promptTitle);
#else
    PStr2CStr(list->title, title);
#endif
    list->count = 0;
#if NOVA_VER <= 10006
    while (*p != 0) {
#else
    while (*p != 0 && list->count < kListItemMax) {
#endif
        item = &list->item[list->count++];
        entry[0] = *p;
        p += 1;
        memcpy(&entry[1], p, entry[0]);
        p += entry[0];
        PStr2CStr(item->text, entry);
        flag = p[1];
        p += 4;
        item->flag = flag;
    }
#if NOVA_VER > 10006
    if (resType != 0) {
        int32_t i;
        int32_t count;
        Handle rh;
        DlgListEntry *line;
        short id;
        uint32_t type;
        Str255 name;

        count = CountResources(resType);
        i = 0;
        while (i < count && list->count < kListItemMax) {
            rh = GetIndResource(resType, i + 1);
            if (rh != NULL) {
                GetResInfo(rh, &id, &type, name);
                if (name[1] != '.') {
                    line = &list->item[list->count++];
                    PStr2CStr(line->text, name);
                    line->flag = 0;
                }
                ReleaseResource(rh);
            }
            i += 1;
        }
    }
#endif
    ReleaseResource(h);
}

// FUNCTION: EVNOVA 0x004cecf0
void LoadControlResource(ControlRecord *rec, uint32_t resID)
{
    int32_t min;
#if NOVA_VER > 10006
    uint32_t refCon;
#endif
    int32_t procID;
    Str255 title;
    Handle h;
#if NOVA_VER <= 10006
    unsigned char *p;
    Rect *r;
#else
    CntlTemplate *t;
#endif

    h = GetResource(kCNTLType, resID);
    if (h == NULL)
        return;
    LockAHandle(h);
#if NOVA_VER <= 10006
    r = (Rect *)*h;
    /* the answers are dropped: unused fields */
    SwapShort(r->top);
    SwapShort(r->left);
    SwapShort(r->bottom);
    SwapShort(r->right);
    SwapShort(*(short *)(r + 1));
    p = (unsigned char *)(r + 1) + 2;
    SwapShort(*(short *)(p + 2));
    min = SwapShort(*(short *)(p + 4));
    procID = SwapShort(*(short *)(p + 6));
    SwapULong(*(uint32_t *)(p + 8));
    p += 12;
    title[0] = *p++;
    memcpy(&title[1], p, title[0]);
#else
    t = (CntlTemplate *)*h;
    /* the answers are dropped: unused fields */
    SwapEndianShort((unsigned short *)&t->bounds.top);
    SwapEndianShort((unsigned short *)&t->bounds.left);
    SwapEndianShort((unsigned short *)&t->bounds.bottom);
    SwapEndianShort((unsigned short *)&t->bounds.right);
    SwapEndianShort((unsigned short *)&t->value);
    SwapEndianShort((unsigned short *)&t->max);
    min = SwapEndianShort((unsigned short *)&t->min);
    procID = SwapEndianShort((unsigned short *)&t->procID);
    refCon = SwapEndianLong((uint32_t *)&t->refCon);
    title[0] = t->title[0];
    memcpy(&title[1], &t->title[1], title[0]);
#endif
    ReleaseResource(h);
    switch (procID) {
    case popupMenuProc:
#if NOVA_VER > 10006
        LoadMenuListItem(rec, min, title, 0);
        break;
    case kPopupAddResProc:
        LoadMenuListItem(rec, min, title, refCon);
        break;
    default:
        break;
#else
    case kPopupAddResProc:
        LoadMenuListItem(rec, min, title);
#endif
    }
}

// FUNCTION: EVNOVA 0x004cede0
ControlRecord *AppendDialogItem(int32_t kind, int32_t value, int32_t minValue,
                                   int32_t maxValue, const Rect *box,
                                   const void *data, uint32_t dataLen,
                                   DialogPtr dlg)
{
    int32_t index;
    ControlRecord *rec;

    index = dlg->itemCount;
    dlg->itemCount++;
    rec = &dlg->items[index];
    rec->kind = kind;
    rec->itemNo = index + 1;
    rec->value = value;
    rec->minValue = minValue;
    rec->maxValue = maxValue;
    rec->box = *box;
    rec->data = NULL;
    rec->owner = dlg;
    rec->enabled = 1;
    switch (kind) {
    case kResourceControlItem:
        LoadControlResource(rec, value);
        break;
    case kIconItem:
        rec->data = GetCIcon(value);
        if (rec->data != NULL)
            goto done;
        break;
    case kPictureItem:
        rec->data = GetPicture(value);
        if (rec->data != NULL)
            goto done;
        break;
    default:
        if ((int32_t)dataLen > 0) {
            rec->data = AllocAPointer(dataLen);
            memcpy(rec->data, data, dataLen);
        }
    }
done:
    return rec;
}

// FUNCTION: EVNOVA 0x004ceec0
short SetDialogTemplateBounds(DialogPtr dlg, const DialogTemplate *tmpl)
{
    Boolean visible;
    int32_t itemsID;
    int32_t width;
    int32_t height;
    int32_t halfWidth;
    int32_t halfHeight;
    int32_t centerX;
    int32_t centerY;

    dlg->bounds.top = SwapShort(tmpl->boundsRect.top);
    dlg->bounds.left = SwapShort(tmpl->boundsRect.left);
    dlg->bounds.bottom = SwapShort(tmpl->boundsRect.bottom);
    dlg->bounds.right = SwapShort(tmpl->boundsRect.right);
    itemsID = (short)SwapShort(tmpl->itemsID);
    visible = tmpl->visible ? 1 : 0; /* V109 pad: itemsID is widened where it is read */
    width = dlg->bounds.right - dlg->bounds.left;
    height = dlg->bounds.bottom - dlg->bounds.top;
    halfWidth = width >> 1;
    halfHeight = height >> 1;
    centerX = ScreenWidth >> 1;
    centerY = ScreenHeight >> 1;
    dlg->bounds.left = centerX - halfWidth;
    dlg->bounds.right = centerX + halfWidth;
    dlg->bounds.top = centerY - halfHeight;
    dlg->bounds.bottom = centerY + halfHeight;
    return itemsID;
}

// FUNCTION: EVNOVA 0x004cef50
void ParseDITL(DialogPtr dlg, unsigned char *p)
{
    int32_t lastIndex;
    int32_t i;
    int32_t type;
    unsigned char rawType;
    int32_t value;
    int32_t dataLen;
    int32_t titleLen;
    Rect box;
    Str255 text;
    ControlRecord *item;

    lastIndex = SwapEndianShort((unsigned short *)p);
    p += 2;
    if (lastIndex >= 0)
        dlg->items = (ControlRecord *)AllocAPointer((lastIndex + 1) * sizeof(ControlRecord));
    else
        dlg->items = NULL;

    for (i = 1; i <= lastIndex + 1; i++) {
        box.top = SwapEndianShort((unsigned short *)(p + 4));
        box.left = SwapEndianShort((unsigned short *)(p + 6));
        box.bottom = SwapEndianShort((unsigned short *)(p + 8));
        box.right = SwapEndianShort((unsigned short *)(p + 10));
        rawType = p[12];
        p += 13;
        type = rawType & 0x7f;

        if (type == kButtonItem || type == kCheckBoxItem ||
            type == kRadioButtonItem || type == kStaticTextItem ||
            type == kEditTextItem) {
            titleLen = p[0];
            PStr2CStr((char *)text, p);
            dataLen = strlen((char *)text) + 1;
            p += (unsigned char)titleLen + 1;
        } else if (type == kResourceControlItem || type == kIconItem ||
                   type == kPictureItem) {
            value = SwapEndianShort((unsigned short *)(p + 1));
            p += 3;
        } else {
            p += 1;
        }

#ifdef CEFIX /* F12.86 */
        CE_ScaleRect(&box);
#endif
        switch (type) {
        case kUserItem:
            item = AppendDialogItem(kUserItem, 0, 0, 1, &box, NULL, 0, dlg);
            break;
        case kHelpItem:
            break; /* BUG: item stays the one before, or unset */
        case kButtonItem:
            item = AppendDialogItem(kButtonItem, 0, 0, 1, &box, text, dataLen, dlg);
            break;
        case kCheckBoxItem:
        case kRadioButtonItem:
            item = AppendDialogItem(kCheckBoxItem, 0, 0, 1, &box, text, dataLen, dlg);
            break;
        case kResourceControlItem:
            item = AppendDialogItem(kResourceControlItem, value, 0, 1, &box, NULL, 0, dlg);
            break;
        case kStaticTextItem:
            item = AppendDialogItem(kStaticTextItem, 0, 0, 1, &box, text, dataLen, dlg);
            break;
        case kEditTextItem:
            item = AppendDialogItem(kEditTextItem, 0, 0, 0, &box, text, dataLen, dlg);
            break;
        case kIconItem:
            item = AppendDialogItem(kIconItem, value, 0, 1, &box, NULL, 0, dlg);
            break;
        case kPictureItem:
            item = AppendDialogItem(kPictureItem, value, 0, 1, &box, NULL, 0, dlg);
            break;
        }

        if (dlg->editItem == 0) {
            if (item->kind != kPictureItem && item->kind != kIconItem &&
                item->kind != kUserItem && item->kind != kStaticTextItem &&
                item->kind != kHelpItem)
                dlg->editItem = item->itemNo;
        }
        if (((int32_t)p & 1) != 0)
            p += 1;
    }
}

#if NOVA_VER > 10006
// FUNCTION: EVNOVA 0x004cf1c0
int32_t PopUpListSelect(DialogPtr dlg, ControlRecord *rec)
{
    GWorldContainer gw;
    Rect box;
    Rect hilite;
    Point pt;
    Rect *portRect;
    int32_t result;
    int32_t scroll;
    int32_t maxScroll;
    CGrafPtr savedPort;
    DlgListRec *list;
    int32_t w;
    int32_t i;
    short lastV;
    short lastH;
    short h;
    int32_t v;
    int32_t x;

    list = (DlgListRec *)rec->data;
    result = 0;
    scroll = 0;
    maxScroll = 0;
    CopyRect(&box, &rec->box);
#ifdef CEFIX /* F13.04 */
    box.left += ceControlLabelWidth;
#else
    box.left += kListLabelWidth;
#endif
    GetGlobalMouse(&pt);
    if (PtInRect(pt.h - dlg->bounds.left, pt.v - dlg->bounds.top, &box)) {
        portRect = GetCWindowPortRect(gWind);
        CreateGWorldContainer(&gw, 0, 0, &box);
        SetGWorldContainer(&gw);
        for (i = 0; i < list->count; i++) {
            w = MeasureCString(list->item[i].text) + 3;
            if (w > box.right - box.left + 8)
                box.right = box.left + w + 8;
        }
        UnsetGWorldContainer(&gw);
        DisposeGWorldContainer(&gw);
        if ((box.right - box.left) % 2 != 0)
            box.right += 1;
        box.bottom = box.top + list->count * kListRowHeight;
        OffsetRect(&box, dlg->bounds.left, dlg->bounds.top);
        if (list->count * kListRowHeight > portRect->bottom - portRect->top) {
            box.top = portRect->top;
            box.bottom = portRect->bottom;
            maxScroll = list->count * kListRowHeight - (portRect->bottom - portRect->top);
        } else if (box.bottom > portRect->bottom) {
            OffsetRect(&box, 0, portRect->bottom - box.bottom);
        } else if (box.top < portRect->top) {
            OffsetRect(&box, 0, portRect->top - box.top);
        }
        CreateGWorldContainer(&gw, 0, 0, &box);
        SetGWorldContainer(&gw);
        EraseRect(&box);
        UnsetGWorldContainer(&gw);
        lastH = lastV = -1;
        do {
            GetGlobalMouse(&pt);
            h = pt.h;
            x = h;
            v = pt.v;
            if (maxScroll != 0 && scroll > 0 && pt.v < kListRowHeight) {
                scroll -= kListRowHeight;
                if (scroll < 0)
                    scroll = 0;
                lastH = lastV = -1;
            } else if (maxScroll != 0 && scroll < maxScroll &&
                       pt.v > portRect->bottom - portRect->top - kListRowHeight) {
                scroll += kListRowHeight;
                if (scroll > maxScroll)
                    scroll = maxScroll;
                lastH = lastV = -1;
            }
            if (h != lastH || pt.v != lastV) {
                if (PtInRect(x, v, &box))
                    result = (v - (box.top - scroll)) / kListRowHeight + 1;
                else
                    result = 0;
                GetPort(&savedPort);
                SetPort(gw.world);
                DrawBevel(&box, &bevelGray2, &bevelGray1,
                             &bevelGray4);
                RGBForeColor(&rgbBlack);
                for (i = 0; i < list->count; i++) {
                    w = MeasureCString(list->item[i].text) + 4;
                    MoveTo(box.right - w,
                           box.top - scroll + i * kListRowHeight +
                               (CurrentGrafPort->txSize + kListRowHeight) / 2 - 1);
                    DrawCString((char *)&list->item[i]);
                    if (i == result - 1) {
                        hilite.left = box.left + 2;
                        hilite.right = box.right - 2;
                        hilite.top = box.top - scroll + i * kListRowHeight + 2;
                        hilite.bottom = hilite.top + 18;
                        InvertRect(&hilite);
                    }
                }
                DrawBevel(&box, NULL, &bevelGray1, &bevelGray4);
                CopyBits(GetGWCPixMap(&gw),
                         GetPortBitMapForCopyBits(GetCWindowGrafPort(gWind)),
                         &box, &box, srcCopy, NULL);
                SetPort(savedPort);
                ScreenEndScene();
                lastV = pt.v;
                lastH = pt.h;
            }
            HandleIntroMusic(0);
            KeyboardKbhit();
        } while (MouseReadButtons() != 0);
        DisposeGWorldContainer(&gw);
        dlg->needsUpdate = 1;
        RedrawDialogs(1);
        ScreenEndScene();
    }
    return result;
}
#endif

// FUNCTION: EVNOVA 0x004cf760
DialogPtr GetNewDialog(short dlogID, void *updateProc, void *eventProc)
{
    DialogPtr dlg;
    Handle dlogRes;
    Handle ditlRes;
    short ditlID;

    dlg = (DialogPtr)AllocAPointerClear(sizeof(DialogRecord));
    dlg->itemCount = 0;
    dlg->editItem = 0;
    dlg->defaultItem = 0;
    dlg->cancelItem = 0;
    dlg->updateProc = updateProc;
    dlg->eventProc = eventProc;
    dlg->needsUpdate = 1;
    dlg->visible = 1;
    dlogRes = GetResource(kDLOGType, dlogID);
    LockAHandle(dlogRes);
#ifdef CEFIX /* F12.87 */
    ditlID = CE_SetDialogTemplateBounds(dlg, (const unsigned short *)*dlogRes);
#else
    ditlID = SetDialogTemplateBounds(dlg, (const DialogTemplate *)*dlogRes);
#endif
    ditlRes = GetResource(kDITLType, ditlID);
    LockAHandle(ditlRes);
    ParseDITL(dlg, (unsigned char *)*ditlRes);
    ReleaseResource(ditlRes);
    ReleaseResource(dlogRes);
    dlg->portRect = dlg->bounds;
    OffsetRect(&dlg->portRect, -dlg->bounds.left, -dlg->bounds.top);
    CreateGWorldContainer(&dlg->gwc, 0, 0, &dlg->portRect);
    SetGWorldContainer(&dlg->gwc);
    EraseRect(&dlg->portRect);
    UnsetGWorldContainer(&dlg->gwc);
    gOpenDialogs[gNumOpenDialogs] = dlg;
    gNumOpenDialogs++;
    gTopDialog = dlg;
    MouseClicked = 0;
    return dlg;
}

// FUNCTION: EVNOVA 0x004cf890
void DisposeDialog(DialogPtr dlg)
{
    ControlPtr item;
    int i;

#if NOVA_VER > 10006
    if (dlg->items != NULL)
#endif
    {
        for (i = 0; i < dlg->itemCount; i++) {
            item = &dlg->items[i];
            if (item->data != NULL) {
                switch (item->kind) {
                case kResourceControlItem:
                    if (item->data != NULL)
                        DisposeControl(item->data);
                    break;
                case kIconItem:
                    DisposeCIcon((Image_t *)item->data);
                    break;
                case kPictureItem:
                    QDReleaseResource((PicHandle)item->data);
                    break;
                default:
                    if (item->data != NULL)
                        DeallocAPointer(item->data);
                    break;
                }
            }
        }
    }
    DisposeGWorldContainer(&dlg->gwc);
    if (dlg->items != NULL)
        DeallocAPointer(dlg->items);
    DeallocAPointer(dlg);
    gNumOpenDialogs--;
    gOpenDialogs[gNumOpenDialogs] = NULL;
    if (gNumOpenDialogs > 0) {
        i = gNumOpenDialogs;
        gTopDialog = gOpenDialogs[i - 1];
    } else {
        gTopDialog = NULL;
    }
    RedrawDialogs(1);
    ScreenEndScene();
}

// FUNCTION: EVNOVA 0x004cf960
void GetDialogItem(DialogPtr dlg, int32_t item, DialogItemType *type, Handle *handle,
                   Rect *box)
{
    ControlRecord *rec;

    rec = GetDialogItemRecord(dlg, item);
#if NOVA_VER <= 10006
    if (type != NULL)
        *type = rec->kind;
    if (handle != NULL)
        *handle = (Handle)rec;
    if (box != NULL) {
        CopyRect(box, &rec->box);
    }
}
#else
    if (type != NULL)
        *type = rec != NULL ? rec->kind : 0;
    if (handle != NULL)
        *handle = (Handle)rec;
    if (box != NULL) {
        box->top = rec != NULL ? rec->box.top : 0;
        box->left = rec != NULL ? rec->box.left : 0;
        box->bottom = rec != NULL ? rec->box.bottom : 0;
        box->right = rec != NULL ? rec->box.right : 0;
    }
}
#endif

// FUNCTION: EVNOVA 0x004cf9f0
void SetDialogItem(DialogPtr dlg, int32_t item, DialogItemType type, Handle handle,
                   const Rect *box)
{
    ControlRecord *rec;

    rec = GetDialogItemRecord(dlg, item);
#if NOVA_VER > 10006
    if (rec == NULL)
        return;
#endif
    if (box != NULL) {
        CopyRect(&rec->box, box);
        rec->owner->needsUpdate = 1;
    }
}

// FUNCTION: EVNOVA 0x004cfa40
void SetDialogDefaultItem(DialogPtr dlg, int32_t value)
{
    dlg->defaultItem = value;
    dlg->needsUpdate = 1;
}

// FUNCTION: EVNOVA 0x004cfa60
void GetMenuItemCText(ControlPtr ctl, int index, char *text)
{
    DlgListRec *list;

    if (ctl->kind != kListItem) {
        strcpy(text, "");
    } else {
        list = (DlgListRec *)ctl->data;
        if (list->count > 0 && index >= 1 && index <= list->count)
            strcpy(text, list->item[index - 1].text);
        else
            strcpy(text, "");
    }
}

#if NOVA_VER > 10006
// FUNCTION: EVNOVA 0x004cfac0
void GetMenuItemText(ControlPtr ctl, int index, unsigned char *text)
{
    char buf[256];

    GetMenuItemCText(ctl, index, buf);
    text[0] = strlen(buf);
    memcpy(text + 1, buf, text[0]);
}
#endif

// FUNCTION: EVNOVA 0x004cfb10
void SetControlText(ControlPtr ctl, const char *text)
{
    char changed;
    int32_t len;

    changed = 0;
    if (ctl->data != NULL) {
        DeallocAPointer(ctl->data);
        ctl->data = NULL;
    }
    if (text != NULL) {
        len = strlen(text);
        len++;
        ctl->data = AllocAPointer(len);
        strcpy((char *)ctl->data, text);
        if (ctl->kind == kEditTextItem) {
#if NOVA_VER <= 10006
            len = strlen((char *)ctl->data);
            ctl->minValue = len;
#else
            ctl->minValue = 0;
            ctl->maxValue = strlen((char *)ctl->data);
#endif
        }
        changed = 1;
    }
    if (changed)
        ctl->owner->needsUpdate = 1;
}

#if NOVA_VER > 10006
// FUNCTION: EVNOVA 0x004cfb90
void SetDialogItemText(Handle item, const unsigned char *text)
{
    char buf[256];

    memcpy(buf, text + 1, text[0]);
    buf[text[0]] = 0;
    SetControlText((ControlPtr)item, buf);
}
#endif

// FUNCTION: EVNOVA 0x004cfbe0
void GetControlText(ControlPtr ctl, char *text)
{
    char *src;

    src = (char *)ctl->data;
    if (src != NULL)
        strcpy(text, src);
    else
        *text = 0;
}

#if NOVA_VER > 10006
// FUNCTION: EVNOVA 0x004cfc10
void GetDialogItemText(Handle item, unsigned char *text)
{
    char buf[256];

    GetControlText((ControlPtr)item, buf);
    text[0] = strlen(buf);
    memcpy(text + 1, buf, text[0]);
}
#endif

// FUNCTION: EVNOVA 0x004cfc60
void InvalDialogItem(DialogPtr dlg, int32_t item)
{
    dlg->needsUpdate = 1;
}

// FUNCTION: EVNOVA 0x004cfc70
void SetControlTitle(ControlRef ctl, const unsigned char *text)
{
    switch (ctl->kind) {
    case kButtonItem:
    case kCheckBoxItem:
    case kRadioButtonItem:
#if NOVA_VER <= 10006
        SetControlText(ctl, (const char *)text);
#else
        SetDialogItemText((Handle)ctl, text);
#endif
    }
}

// FUNCTION: EVNOVA 0x004cfca0
void SelectDialogItemText(DialogPtr dlg, int32_t item, int32_t start, int32_t end)
{
    ControlRecord *rec;
    int32_t len;

    rec = GetDialogItemRecord(dlg, item);
    if (rec != NULL) {
#if NOVA_VER <= 10006
        rec->minValue = end;
        if (rec->data != NULL) {
            len = strlen((char *)rec->data);
            if (rec->minValue > len)
                rec->minValue = len;
        } else {
            rec->minValue = 0;
        }
#else
        rec->minValue = start;
        rec->maxValue = end;
        if (rec->data != NULL) {
            len = strlen((char *)rec->data);
            if (rec->minValue < 0)
                rec->minValue = 0;
            if (rec->maxValue > len)
                rec->maxValue = len;
            if (rec->minValue > rec->maxValue)
                rec->minValue = rec->maxValue;
        } else {
            rec->minValue = 0;
            rec->maxValue = 0;
        }
#endif
        dlg->editItem = rec->itemNo;
        dlg->needsUpdate = 1;
    }
}

// FUNCTION: EVNOVA 0x004cfd30
#if NOVA_VER <= 10006
void GetDialogPortRect(DialogPtr dlg, Rect *bounds)
{
    CopyRect(bounds, &dlg->portRect);
}
#else
Rect *GetDialogPortRect(DialogPtr dlg)
{
    return &dlg->portRect;
}
#endif

// FUNCTION: EVNOVA 0x004cfd40
void SetControlValue(ControlRef ctl, int32_t value)
{
    int32_t lo;
    int32_t hi;

    if (ctl != NULL) {
        lo = ctl->minValue;
        hi = ctl->maxValue;
        if (value < lo)
            value = lo;
        else if (value > hi)
            value = hi;
        ctl->value = value;
        ctl->owner->needsUpdate = 1;
    }
}

// FUNCTION: EVNOVA 0x004cfd80
int32_t GetControlValue(ControlRef ctl)
{
    int32_t value;

    value = 0;
    if (ctl != NULL)
        value = ctl->value;
    return value;
}

// FUNCTION: EVNOVA 0x004cfd90
void DisableControl(ControlPtr ctl)
{
    if (ctl != NULL) {
        ctl->enabled = 0;
        ctl->owner->needsUpdate = 1;
    }
}

// FUNCTION: EVNOVA 0x004cfdb0
void RedrawDialog(DialogPtr dlg)
{
    dlg->needsUpdate = 1;
}

// FUNCTION: EVNOVA 0x004cfdc0
void InvalDialogRect(DialogPtr dlg, const Rect *box)
{
    dlg->needsUpdate = 1;
}

#define kClickNone   0
#define kClickButton 1
#define kClickList   2
#define kClickText   3

// FUNCTION: EVNOVA 0x004cfdd0
void ModalDialog(void *filterProc, short *itemHitPtr)
{
    char *text;
    int32_t clicked;
    int32_t newValue;
    Point pt;
    ControlRecord *next;
    int32_t key;
    int32_t found;
    int32_t mods;
    int32_t startItem;
    int32_t located;
    DialogPtr dlg;
    int32_t clickKind;
    EventRecord event;
    int32_t pos;
    int32_t oldValue;
    short itemHit;
    int32_t clickX;
    int32_t i;
    int32_t item;
    int32_t tick;
    int32_t len;
    Point pt2;
    int32_t startValue;
    int32_t w;
    int32_t keyChar;
    int32_t editKind;
    int localV;
    Point last;
    int localH;
    short savedHit;
    char handled;
    int32_t shift;
    Rect box;
    ControlRecord *rec;
#if NOVA_VER > 10006
    int32_t val;
    int32_t doubleClick;
#else
    DlgListRec *list;
    Rect menu;
#endif

    handled = 0;
#if NOVA_VER > 10006
    doubleClick = 0;
#endif
    dlg = gTopDialog;
    mods = GetKeyModifiers();
    HandleIntroMusic(0);
    do {
        key = KeyboardGet2();
    } while (key != 0 && (key & 0x8000) != 0);
    if (key != 0)
        keyChar = key & 0xff;
    MouseReadButtons();
    if (MouseClicked != 0) {
        MouseClicked = 0;
        clicked = 1;
    } else {
        clicked = 0;
    }
    tick = ReadTick();
    if (tick > cursorBlinkTick) {
        cursorBlinkTick = tick + kCaretTicks;
        gCaretPhase = (gCaretPhase == 0);
        if (gTopDialog != NULL)
            gTopDialog->needsUpdate = 1;
    }
    itemHit = 0;
    if (clicked != 0) {
        GetGlobalMouse(&pt2);
        localH = pt2.h - dlg->bounds.left;
        localV = pt2.v - dlg->bounds.top;
        for (item = 0; item < dlg->itemCount; item++) {
            rec = &dlg->items[item];
            if (PtInRect(localH, localV, &rec->box)) {
                itemHit = rec->itemNo;
                if (rec->kind != kPictureItem && rec->kind != kIconItem &&
                    rec->kind != kUserItem && rec->kind != kStaticTextItem &&
                    rec->kind != kHelpItem) {
                    dlg->editItem = rec->itemNo;
                    dlg->needsUpdate = 1;
                }
                break;
            }
        }
#if NOVA_VER > 10006
        if (TimerGetTicks() - gClickTime < TimerGetTickRate() / 2 &&
            gClickItem == rec && gClickDialog == dlg)
            doubleClick = 1;
        gClickTime = TimerGetTicks();
        gClickItem = rec;
        gClickDialog = dlg;
#endif
        if (dlg->eventProc != NULL) {
            savedHit = itemHit;
            event.where.h = localH;
            event.where.v = localV;
            event.modifiers = mods;
            event.what = kMouseDown;
            handled = ((DialogEventProc)dlg->eventProc)(dlg, &event, &itemHit);
            if (handled != 0)
                dlg->needsUpdate = 1;
            else
                itemHit = savedHit;
        } else {
            handled = 0;
        }
        if (itemHit != 0 && handled == 0) {
            switch (rec->kind) {
            case kEditTextItem:
                clickKind = kClickText;
                break;
            case kListItem:
                clickKind = kClickList;
                break;
            case kButtonItem:
            case kCheckBoxItem:
            case kRadioButtonItem:
                clickKind = kClickButton;
                break;
            default:
                clickKind = kClickNone;
                break;
            }
            if (clickKind == kClickButton) {
                startValue = oldValue = rec->value;
                last = pt2;
                switch (rec->kind) {
                case kButtonItem:
                    newValue = 1;
                    break;
                case kCheckBoxItem:
                case kRadioButtonItem:
                    newValue = (oldValue == 0);
                    break;
                }
                rec->value = newValue;
                DrawDialog(dlg);
                do {
                    GetGlobalMouse(&pt2);
                    if (pt2.h != last.h || pt2.v != last.v) {
                        if (PtInRect(pt2.h - dlg->bounds.left,
                                     pt2.v - dlg->bounds.top, &rec->box))
                            rec->value = newValue;
                        else
                            rec->value = startValue;
                        DrawDialog(dlg);
                        last = pt2;
                    }
                    KeyboardKbhit();
                } while (MouseReadButtons() != 0);
                if (rec->value == oldValue) {
                    itemHit = 0;
                } else {
                    switch (rec->kind) {
                    case kButtonItem:
                        rec->value = 0;
                        break;
                    }
                }
            } else if (clickKind == kClickList) {
#if NOVA_VER > 10006
                val = PopUpListSelect(dlg, rec);
                if (val != 0)
                    rec->value = val;
                else
                    itemHit = 0;
                dlg->needsUpdate = 1;
#else
                list = (DlgListRec *)rec->data;
                startValue = rec->value;
                menu = rec->box;
                menu.left += kListLabelWidth;
                if (PtInRect(localH, localV, &menu)) {
                    menu.bottom = menu.top + list->count * kListRowHeight;
                    last = pt2;
                    rec->minValue = 1;
                    DrawDialog(dlg);
                    do {
                        GetGlobalMouse(&pt2);
                        if (pt2.h != last.h || pt2.v != last.v) {
                            localH = pt2.h - dlg->bounds.left;
                            localV = pt2.v - dlg->bounds.top;
                            if (PtInRect(localH, localV, &menu))
                                rec->value = (localV - menu.top) / kListRowHeight + 1;
                            else
                                rec->value = 0;
                            DrawDialog(dlg);
                            last = pt2;
                        }
                        KeyboardKbhit();
                    } while (MouseReadButtons() != 0);
                    rec->minValue = 0;
                    dlg->needsUpdate = 1;
                    if (rec->value == 0) {
                        rec->value = startValue;
                        itemHit = 0;
                    }
                }
#endif
            } else if (clickKind == kClickText) {
                if (rec->data != NULL) {
                    clickX = localH - (rec->box.left + 2);
                    len = strlen((char *)rec->data);
                    located = 0;
                    text = (char *)rec->data;
#if NOVA_VER > 10006
                    if (doubleClick != 0) {
                        rec->minValue = 0;
                        rec->maxValue = len;
                    } else
#endif
                    {
                        for (pos = 0; pos < len; pos++) {
                            w = TextWidth(text, pos + 1);
                            if (clickX < w) {
                                located = 1;
#if NOVA_VER > 10006
                                rec->minValue = rec->maxValue = pos;
#else
                                rec->minValue = pos;
#endif
                                break;
                            }
                        }
                        if (located == 0)
#if NOVA_VER > 10006
                            rec->minValue = rec->maxValue = len;
#else
                            rec->minValue = len;
#endif
                    }
                }
            }
            if (itemHit != 0) {
                dlg->editItem = rec->itemNo;
                dlg->needsUpdate = 1;
            }
        }
    } else {
        if (key != 0) {
            if (dlg->eventProc != NULL) {
                GetGlobalMouse(&pt);
                event.where.h = pt.h - dlg->bounds.left;
                event.where.v = pt.v - dlg->bounds.top;
                event.what = kKeyDown;
                event.message = key;
                event.modifiers = mods;
                handled = ((DialogEventProc)dlg->eventProc)(dlg, &event, &itemHit);
                if (handled != 0)
                    dlg->needsUpdate = 1;
                else
                    itemHit = 0;
            }
            if (handled == 0 && keyChar != 0) {
                switch (keyChar) {
                case ASCII_TAB:
                    shift = KeyboardIsPressed(SC_LEFTSHIFT) || KeyboardIsPressed(SC_RIGHTSHIFT);
                    item = dlg->editItem;
                    startItem = item;
                    if (item == 0)
                        break;
                    for (;;) {
                        if (shift == 0) {
                            if (item <= dlg->itemCount) /* BUG: < is meant: items[] is read past its end */
                                dlg->editItem++;
                            else
                                dlg->editItem = 1;
                        } else {
                            if (item > 1)
                                dlg->editItem--;
                            else
                                dlg->editItem = dlg->itemCount;
                        }
                        item = dlg->editItem;
                        if (item == startItem)
                            break;
                        next = &dlg->items[item - 1];
                        switch (next->kind) {
                        case kUserItem:
                        case kHelpItem:
                        case kStaticTextItem:
                        case kIconItem:
                        case kPictureItem:
                            continue;
                        }
                        box = next->box;
                        if (box.right >= 0 && box.left <= dlg->portRect.right
                            && box.bottom >= 0 && box.top <= dlg->portRect.bottom)
                            break;
                    }
                    dlg->needsUpdate = 1;
                    break;
                case ASCII_RETURN:
                    item = dlg->defaultItem;
                    if (item == 0)
                        break;
                    rec = GetDialogItemRecord(dlg, item);
                    itemHit = rec->itemNo;
                    dlg->needsUpdate = 1;
                    break;
                case ASCII_ESCAPE:
                    item = dlg->cancelItem;
                    if (item == 0)
                        break;
                    rec = GetDialogItemRecord(dlg, item);
                    itemHit = rec->itemNo;
                    dlg->needsUpdate = 1;
                    break;
                default:
                    item = dlg->editItem;
                    if (item == 0)
                        break;
                    rec = GetDialogItemRecord(dlg, item);
                    editKind = rec->kind;
                    if (editKind == kEditTextItem) {
#if NOVA_VER > 10006
                        EditTextKey(rec, keyChar, mods);
#else
                        EditTextKey(rec, keyChar);
#endif
                        itemHit = rec->itemNo;
                        dlg->needsUpdate = 1;
                    } else if (keyChar == ASCII_SPACE) {
                        switch (editKind) {
                        case kButtonItem:
                            itemHit = rec->itemNo;
                            break;
                        case kCheckBoxItem:
                        case kRadioButtonItem:
                            rec->value = (rec->value == 0);
                            break;
                        }
                        dlg->needsUpdate = 1;
                    } else if (keyChar == ASCII_UPARROW) {
                        if (editKind == kListItem && rec->value > 1) {
                            rec->value--;
                            dlg->needsUpdate = 1;
                        }
                    } else if (keyChar == ASCII_DOWNARROW) {
                        if (editKind == kListItem &&
                            rec->value < ((DlgListRec *)rec->data)->count) {
                            rec->value++;
                            dlg->needsUpdate = 1;
                        }
                    }
                    break;
                }
            }
        } else {
            if (dlg->eventProc != NULL) {
                GetGlobalMouse(&pt);
                event.what = kNullEvent;
                event.where.h = pt.h - dlg->bounds.left;
                event.where.v = pt.v - dlg->bounds.top;
                event.modifiers = mods;
                handled = ((DialogEventProc)dlg->eventProc)(dlg, &event, &itemHit);
                if (handled != 0)
                    dlg->needsUpdate = 1;
                else
                    itemHit = 0;
            }
        }
    }
    *itemHitPtr = itemHit;
    gLastModifiers = mods;
    found = 0;
#if NOVA_VER > 10006
    for (i = 0; i < gNumOpenDialogs; i++)
        found = found || gOpenDialogs[i]->needsUpdate;
    if (found != 0) {
        gDisableUpdatesMode = 1;
        for (i = 0; i < gNumOpenDialogs; i++)
            DrawDialog(gOpenDialogs[i]);
        gDisableUpdatesMode = 0;
        ScreenEndScene();
    }
#else
    gDisableUpdatesMode = 1;
    for (i = 0; i < gNumOpenDialogs; i++) {
        if (found || gOpenDialogs[i]->needsUpdate) {
            found = 1;
            DrawDialog(dlg); /* BUG: the current dialog, not dialog i */
        }
    }
    gDisableUpdatesMode = 0;
    if (found)
        ScreenEndScene();
#endif
}

// FUNCTION: EVNOVA 0x004d0610
void SetControlTextKeepSelection(ControlPtr ctl, const char *text)
{
    int32_t selStart;
    int32_t selEnd;
    int32_t caret;

    selStart = ctl->minValue;
    selEnd = ctl->maxValue;
    caret = ctl->value;
    SetControlText(ctl, text);
    ctl->minValue = selStart;
    ctl->maxValue = selEnd;
    ctl->value = caret;
}

// FUNCTION: EVNOVA 0x004d0640
#if NOVA_VER <= 10006
void EditTextKey(ControlRecord *rec, int32_t key)
#else
void EditTextKey(ControlRecord *rec, int32_t key, int32_t mods)
#endif
{
    char buf[256];
    char prefix[256];
    char prefix3[256];
    char prefix2[256];
    char dest2[256];
    char dest[256];
    char dest3[256];
    int32_t len;
    int32_t pos;

    GetControlText(rec, buf);
    len = strlen(buf);
    switch (key) {
    case ASCII_UPARROW:
#if NOVA_VER > 10006
        rec->minValue = 0;
        if ((mods & shiftKey) == 0)
            rec->maxValue = rec->minValue;
        break;
#endif
    case ASCII_LEFTARROW:
        if (rec->minValue > 0)
            rec->minValue--;
#if NOVA_VER > 10006
        if ((mods & shiftKey) == 0)
            rec->maxValue = rec->minValue;
#endif
        break;
    case ASCII_DOWNARROW:
#if NOVA_VER > 10006
        rec->maxValue = len;
        if ((mods & shiftKey) == 0)
            rec->minValue = rec->maxValue;
        break;
#endif
    case ASCII_RIGHTARROW:
#if NOVA_VER > 10006
        if (rec->maxValue < len)
            rec->maxValue++;
        if ((mods & shiftKey) == 0)
            rec->minValue = rec->maxValue;
#else
        if (rec->minValue < len)
            rec->minValue++;
#endif
        break;
    case ASCII_BACKSPACE:
#if NOVA_VER > 10006
        if (rec->maxValue != rec->minValue) {
            memmove(buf + rec->minValue, buf + rec->maxValue,
                    len - rec->maxValue + 1);
            SetControlTextKeepSelection(rec, buf);
            rec->maxValue = rec->minValue;
        } else
#endif
        if (rec->minValue > 0) {
            if (rec->minValue > len)
                rec->minValue = len;
            if (rec->minValue == len) {
                len--;
                buf[len] = 0;
                SetControlTextKeepSelection(rec, buf);
            } else {
                strcpy(prefix, buf);
                pos = rec->minValue - 1;
                prefix[pos] = 0;
                sprintf(dest, "%s%s", prefix, buf + rec->minValue);
                SetControlTextKeepSelection(rec, dest);
            }
            rec->minValue--;
#if NOVA_VER > 10006
            rec->maxValue = rec->minValue;
#endif
        }
        break;
    case ASCII_DELETE:
#if NOVA_VER > 10006
        if (rec->maxValue != rec->minValue) {
            memmove(buf + rec->minValue, buf + rec->maxValue,
                    len - rec->maxValue + 1);
            SetControlTextKeepSelection(rec, buf);
            rec->maxValue = rec->minValue;
        } else
#endif
        if (rec->minValue < len) {
            if (rec->minValue < 0)
                rec->minValue = 0;
            if (rec->minValue == len - 1) {
                len--;
                buf[len] = 0;
                SetControlTextKeepSelection(rec, buf);
            } else {
                strcpy(prefix2, buf);
                prefix2[rec->minValue] = 0;
                sprintf(dest2, "%s%s", prefix2, buf + (rec->minValue + 1));
                SetControlTextKeepSelection(rec, dest2);
            }
#if NOVA_VER > 10006
            rec->maxValue = rec->minValue;
#endif
        }
        break;
    default:
        if (isprint(key) && len < 0xff) {
#if NOVA_VER > 10006
            if (rec->maxValue != rec->minValue) {
                memmove(buf + rec->minValue, buf + rec->maxValue,
                        len - rec->maxValue + 1);
                rec->maxValue = rec->minValue;
            }
#endif
            if (rec->minValue == 0) {
                sprintf(dest3, "%c%s", key, buf);
                SetControlTextKeepSelection(rec, dest3);
            } else if (rec->minValue > len) {
                sprintf(dest3, "%s%c", buf, key);
                SetControlTextKeepSelection(rec, dest3);
            } else {
                strcpy(prefix3, buf);
                prefix3[rec->minValue] = 0;
                sprintf(dest3, "%s%c%s", prefix3, key, buf + rec->minValue);
                SetControlTextKeepSelection(rec, dest3);
            }
            rec->minValue++;
#if NOVA_VER > 10006
            rec->maxValue = rec->minValue;
#endif
        }
        break;
    }
}

// FUNCTION: EVNOVA 0x004d0a50
void DrawBevel(Rect *r, const RGBColor *fill, const RGBColor *light,
                  const RGBColor *dark)
{
#if NOVA_VER > 10006
    if (fill != NULL)
#endif
    {
        RGBForeColor(fill);
        PaintRect(r);
    }
    RGBForeColor(light);
    MoveTo(r->left + 1, r->top + 1);
    LineTo(r->right - 1, r->top + 1);
    MoveTo(r->left + 1, r->top + 1);
    LineTo(r->left + 1, r->bottom - 1);
    RGBForeColor(dark);
    MoveTo(r->right - 2, r->bottom - 2);
    LineTo(r->left + 1, r->bottom - 1);
    MoveTo(r->right - 2, r->bottom - 2);
    LineTo(r->right - 1, r->top + 1);
}

// FUNCTION: EVNOVA 0x004d0b70
void MeasureTextBox(const char *text, int32_t left, int32_t bottom, Rect *box)
{
    int32_t width;
    int32_t height;
    Rect r;

    width = MeasureCString(text);
    height = MeasureWrappedText(text, strlen(text), width);
    r.right = left + width;
    r.left = left;
    r.top = bottom + 3 - height;
    r.bottom = bottom + 3;

    *box = r;
}

// FUNCTION: EVNOVA 0x004d0bd0
void DrawDottedFrame(Rect *r)
{
    int x;
    int y;
    unsigned int n;

    x = r->left;
    n = 0;
    while (x < r->right) {
        if ((n & 1) != 0) {
            MoveTo(x, r->top);
            LineTo(x + 1, r->top);
            MoveTo(x, r->bottom);
            LineTo(x + 1, r->bottom);
        }
        x++;
        n++;
    }
    n = 0;
    y = r->top;
    while (y < r->bottom) {
        if ((n & 1) != 0) {
            MoveTo(r->left, y);
            LineTo(r->left, y + 1);
            MoveTo(r->right, y);
            LineTo(r->right, y + 1);
        } else if (n == 9) { /* always false, 9 is odd */
            n = 0;
        }
        y++;
        n++;
    }

#if NOVA_VER <= 10006
    MoveTo(r->right - 1, r->bottom - 1);
    LineTo(r->right, r->bottom);
#else
    /* the rect's bottom right as a Point */
    MoveTo(((Point *)r)[1].h - 1, ((Point *)r)[1].v - 1);
    LineTo(((Point *)r)[1].h, ((Point *)r)[1].v);
#endif
}

// FUNCTION: EVNOVA 0x004d0d00
void DrawDialog(DialogPtr dlg)
{
    int32_t x;
    int32_t i;
    int32_t y;
    char *shown;
    int32_t caretX;
    void (*updateProc)(void);
    int32_t rightBound;
    int32_t width;
    int32_t rowWidth;
    int32_t titleWidth;
    short maxW;
    int32_t count;
    int32_t rowY;
    char *entry;
    int32_t prefix;
    int32_t titleX;
    int32_t titleY;
    CGrafPtr savedPort;
    Rect label;
    Rect frame;
    Rect bevel;
    Rect focus;
    Rect sel;
    Rect value;

    if (dlg->visible != 0) {
#if NOVA_VER <= 10006
        RGBColor bevelGray1 = { 50000, 50000, 50000 };
        RGBColor bevelGray2 = { 35000, 35000, 35000 };
        RGBColor bevelGray3 = { 25000, 25000, 25000 };
        RGBColor bevelGray4 = { 15000, 15000, 15000 };
#else
        if (gWind == NULL)
            SetupWind();
#endif
        GetPort(&savedPort);
        SetPort(dlg->gwc.world);
        dlg->needsUpdate = 0;
        RGBForeColor(&rgbBlack);
        BackColor(&rgbWhite);
        EraseRect(&dlg->portRect);
        FrameRect(&dlg->portRect);

        for (i = 0; i < dlg->itemCount; i++) {
            ControlRecord *item = &dlg->items[i];
            Rect box = item->box;
            DlgListRec *list;
            int32_t row;
            Rect focus2;

            if (item->enabled == 0)
                continue;
            TextFace(1);
            TextSize(12);
            TextFont(0);
            switch (item->kind) {
            case kListItem:
                list = (DlgListRec *)item->data;
                label = box;
                value = box;
#ifdef CEFIX /* F13.03 */
                label.left += ceControlLabelWidth;
#else
                label.left += kListLabelWidth;
#endif
                value.left += 5;
                value.right = label.left;
                EraseRect(&value);
                RGBForeColor(&rgbBlack);
                MoveTo(value.left, value.top + (CurrentGrafPort->txSize + kListRowHeight) / 2 - 1);
                DrawCString(list->title);

                if (item->minValue == 0) {
                    if (list->count > 0) {
                        shown = list->item[item->value - 1].text;
                    } else {
                        shown = list->title;
                    }
                    DrawBevel(&label, &bevelGray2, &bevelGray1, &bevelGray4);
                    RGBForeColor(&rgbBlack);
                    width = MeasureCString(shown) + 3;
                    MoveTo(label.right - width,
                           label.top + (CurrentGrafPort->txSize + kListRowHeight) / 2 - 1);
                    DrawCString(shown);
                    if (dlg->editItem == item->itemNo) {
                        focus = label;
                        InsetRect(&focus, 3, 3);
                        focus.right -= 1;
                        focus.bottom -= 1;
                        DrawDottedFrame(&focus);
                    }
                } else {
                    count = list->count;
                    label.bottom = label.top + (count * kListRowHeight);
                    EraseRect(&label);
                    DrawBevel(&label, &bevelGray2, &bevelGray1, &bevelGray4);
                    RGBForeColor(&rgbBlack);
                    for (row = 0; row < list->count; row++) {
                        entry = list->item[row].text;
                        rowWidth = MeasureCString(entry) + 3;
                        rowY = row * kListRowHeight;
                        MoveTo(label.right - rowWidth,
                               label.top + rowY + (CurrentGrafPort->txSize + kListRowHeight) / 2 - 1);
                        DrawCString(list->item[row].text);
                        if (row == item->value - 1) {
                            Rect hilite;

                            hilite.left = label.left + 2;
                            hilite.right = label.right - 2;
                            hilite.top = label.top + rowY + 2;
                            hilite.bottom = hilite.top + 18;
                            InvertRect(&hilite);
                        }
                    }
                }
                break;
            case kCheckBoxItem:
            case kRadioButtonItem:
                bevel = box;
                bevel.right = bevel.left + 17;
                bevel.bottom = bevel.top + 17;
                if (item->value != 0) {
                    DrawBevel(&bevel, &bevelGray2, &bevelGray4, &bevelGray1);
                    RGBForeColor(&rgbWhite);
                    MoveTo(bevel.left + 3, bevel.top + 3);
                    LineTo(bevel.right - 3, bevel.bottom - 3);
                    MoveTo(bevel.right - 3, bevel.top + 3);
                    LineTo(bevel.left + 3, bevel.bottom - 3);
                } else {
                    DrawBevel(&bevel, &bevelGray2, &bevelGray1, &bevelGray4);
                }
                RGBForeColor(&rgbBlack);
                FrameRect(&bevel);
                if (item->data != NULL) {
                    x = bevel.left + 20;
                    y = (box.top + box.bottom) / 2 + 5;
                    MoveTo(x, y);
                    DrawCString((char *)item->data);
                    if (item->itemNo == dlg->editItem) {
                        MeasureTextBox((char *)item->data, x, y, &frame);
                        DrawDottedFrame(&frame);
                    }
                }
                break;
            case kButtonItem:
                if (item->value != 0) {
                    DrawBevel(&box, &bevelGray3, &bevelGray4, &bevelGray1);
                    RGBForeColor(&rgbBlack);
                    FrameRect(&box);
                    RGBForeColor(&rgbWhite);
                } else {
                    DrawBevel(&box, &bevelGray2, &bevelGray1, &bevelGray4);
                    RGBForeColor(&rgbBlack);
                    FrameRect(&box);
                }
                if (item->data != NULL) {
                    titleWidth = MeasureCString((char *)item->data);
                    titleY = (box.bottom + box.top + CurrentGrafPort->txSize) / 2 - 1;
                    titleX = (box.right + box.left) / 2 - titleWidth / 2;
                    MoveTo(titleX, titleY);
                    DrawCString((char *)item->data);
                    if (item->itemNo == dlg->editItem) {
                        focus2 = box;
                        InsetRect(&focus2, 3, 3);
                        focus2.right -= 1;
                        focus2.bottom -= 1;
                        DrawDottedFrame(&focus2);
                    }
                }
                RGBForeColor(&rgbBlack);
                break;
            case kResourceControlItem:
                break;
            case kStaticTextItem:
                if (item->data != NULL) {
                    TETextBox(item->data, strlen((char *)item->data), &box, 0);
                    if (item->itemNo == dlg->editItem)
                        DrawDottedFrame(&box);
                }
                break;
            case kEditTextItem:
                bevel = box;
                InsetRect(&bevel, -1, -1);
                DrawBevel(&bevel, &rgbWhite, &bevelGray1, &rgbWhite);
                RGBForeColor(&rgbBlack);
                FrameRect(&box);
                if (item->data != NULL) {
                    Rect inner;

                    MoveTo(box.left + 3, box.bottom - 3);
                    inner.left = box.left + 3;
                    inner.right = box.right - 3;
                    inner.top = box.top + 3;
                    inner.bottom = box.bottom;
                    DrawTextRun(item->data, strlen((char *)item->data), &inner, 0, 0);
                }
                if (dlg->editItem == item->itemNo) {
#if NOVA_VER > 10006
                    if (item->minValue < item->maxValue) {
                        sel.top = box.top + 1;
                        sel.left = box.left + 1;
                        sel.bottom = box.bottom - 1;
                        sel.right = box.right - 1;
                        if (item->maxValue < strlen((char *)item->data)) {
                            maxW = TextWidth((char *)item->data, item->maxValue);
                            rightBound = sel.left + maxW;
                            if (sel.right > rightBound)
                                sel.right = rightBound;
                        }
                        if (item->minValue > 0)
                            sel.left += TextWidth((char *)item->data, item->minValue);
                        InvertRect(&sel);
                    } else
#endif
                    if (gCaretPhase != 0) {
                        caretX = box.left + 2;
                        prefix = item->minValue > 0
                            ? TextWidth((char *)item->data, item->minValue) : 0;
                        caretX += prefix;
                        if (caretX < box.right - 3) {
                            MoveTo(caretX, box.bottom - 3);
                            LineTo(caretX, box.top + 3);
                        }
                    }
                }
                break;
            case kIconItem:
                PlotCIcon(&box, (CIconHandle)item->data);
                break;
            case kPictureItem:
                DrawPicHandle((PicHandle)item->data, &box);
                break;
            }
        }

        updateProc = (void (*)(void))dlg->updateProc;
        if (updateProc != NULL)
            updateProc();

        CopyBits(GetGWCPixMap(&dlg->gwc),
                 GetPortBitMapForCopyBits(GetCWindowGrafPort(gWind)),
                 &dlg->portRect, &dlg->bounds, srcCopy, NULL);
        SetPort(savedPort);
        ScreenEndScene();
    }
}

// FUNCTION: EVNOVA 0x004d16f0
void UpdateDialogWindow(int all)
{
    DialogPtr dlg;
    int i;
    DialogPtr cur;

    if (all != 0) {
        for (i = 0; i < gNumOpenDialogs; i++) {
            dlg = gOpenDialogs[i];
            if (dlg->visible != 0)
                CopyBits(GetGWCPixMap(&dlg->gwc),
                         GetPortBitMapForCopyBits(GetCWindowGrafPort(gWind)),
                         &dlg->portRect, &dlg->bounds, srcCopy, NULL);
        }
    } else {
        cur = gTopDialog;
        if (cur->visible != 0)
            CopyBits(GetGWCPixMap(&cur->gwc),
                     GetPortBitMapForCopyBits(GetCWindowGrafPort(gWind)),
                     &cur->portRect, &cur->bounds, srcCopy, NULL);
    }
    ScreenEndScene();
}

// FUNCTION: EVNOVA 0x004d17a0
void SetDialogGWorld(DialogPtr dlg)
{
    SetGWorldContainer(&dlg->gwc);
}

// FUNCTION: EVNOVA 0x004d17b0
#if NOVA_VER > 10006
WindowRef FrontWindow(DialogPtr dlg)
{
    return gWind;
}
#endif

// FUNCTION: EVNOVA 0x004d17c0
CGrafPtr GetDialogPort(DialogPtr dlg)
{
    CGrafPtr port;

    if (dlg != NULL)
        port = dlg->gwc.world;
    else
        port = NULL;
    return port;
}

// FUNCTION: EVNOVA 0x004d17e0
void GetMouse(Point *pt)
{
    GetGlobalMouse(pt);
    pt->h -= gTopDialog->bounds.left;
    pt->v -= gTopDialog->bounds.top;
}

// FUNCTION: EVNOVA 0x004d1810
void RedrawDialogs(int all)
{
    int i;
    int n;
    int saved;

    saved = gDisableUpdatesMode;
    gDisableUpdatesMode = 1;
    if (gPause != 0)
#if NOVA_VER <= 10006 /* no prototype was in scope there: the argument goes as an int */
        ((void (*)())MainScreenUpdate)(kUpdateWindow);
#else
        MainScreenUpdate(kUpdateWindow);
#endif
    else if (gSpriteWorld != NULL)
        RefreshSAT();
    n = gNumOpenDialogs;
    if (n > 0) {
        if (all == 0)
            n -= 1;
        for (i = 0; i < n; i++)
            DrawDialog(gOpenDialogs[i]);
    }
    gDisableUpdatesMode = saved;
}

// FUNCTION: EVNOVA 0x004d1890
void SetDialogVisible(DialogPtr dlg, unsigned char value)
{
    dlg->visible = value;
    RedrawDialogs(1);
    ScreenEndScene();
}

// FUNCTION: EVNOVA 0x004d18b0
void SizeDialogWindow(DialogPtr dlg, short width, short height, char update)
{
    CGrafPtr gw;

    if (dlg->portRect.right == width && dlg->portRect.bottom == height)
        return;
    dlg->bounds.right = dlg->bounds.left + width;
    dlg->bounds.bottom = dlg->bounds.top + height;
    dlg->portRect = dlg->bounds;
    OffsetRect(&dlg->portRect, -dlg->bounds.left, -dlg->bounds.top);
    gw = dlg->gwc.world;
    gw->pix.image.Width = width;
    gw->pix.image.Height = height;
    {
        BITMAPINFO bmi = {0};

        bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bmi.bmiHeader.biWidth = gw->pix.image.Width;
        bmi.bmiHeader.biHeight = -gw->pix.image.Height;
        bmi.bmiHeader.biPlanes = 1;
        bmi.bmiHeader.biBitCount = gw->pix.pixelSize;
        bmi.bmiHeader.biCompression = 0;
        bmi.bmiHeader.biSizeImage = 0;
        DeleteObject(gw->pix.bitmap);
        gw->pix.bitmap = CreateDIBSection(gw->pix.hdc, &bmi, 0,
                                          (void **)&gw->pix.image.ImagePtr, NULL, 0);
    }
    gw->pix.image.RowBytes = gw->pix.pixelSize / 8 * gw->pix.image.Width;
    dlg->gwc.world->pix.bounds.right = dlg->gwc.world->pix.bounds.left + width;
    dlg->gwc.world->pix.bounds.bottom = dlg->gwc.world->pix.bounds.top + height;
    dlg->gwc.world->pix.image.Width = width;
    dlg->gwc.world->pix.image.Height = height;
    dlg->gwc.bounds.right = dlg->gwc.bounds.left + width;
    dlg->gwc.bounds.bottom = dlg->gwc.bounds.top + height;
    if (update)
        dlg->needsUpdate = 1;
}

// FUNCTION: EVNOVA 0x004d1a30
void OffsetDialogWindow(DialogPtr dlg, short dh, short dv, char redraw)
{
    OffsetRect(&dlg->bounds, dh, dv);
    dlg->needsUpdate = 1;
}

// FUNCTION: EVNOVA 0x004d1a60
ScrollRec **LNew(const Rect *rView, const Rect *dataBounds,
                         Point cellSize, ListDrawProcPtr drawProc, CGrafPtr port,
                         unsigned char hasScrollBar)
{
    ScrollRec **list;

    list = (ScrollRec **)AllocAHandle2(sizeof(ScrollRec), 0);
    memset(*list, 0, sizeof(ScrollRec));
    (*list)->port = port;
    (*list)->rView = *rView;
    (*list)->dataBounds = *dataBounds;
    (*list)->cellSize = cellSize;
    (*list)->drawProc = drawProc;
    (*list)->hasScrollBar = hasScrollBar;
    (*list)->drawIt = 0;
    (*list)->cells = (char **)AllocAHandle2(1, 0);
    (*list)->cellArray = (short *)AllocAPointerClear(((*list)->dataBounds.bottom + 1) * 2);
    (*list)->maxIndex = 0;
    return list;
}

// FUNCTION: EVNOVA 0x004d1b40
void LDispose(ScrollRec **list)
{
    if ((*list)->cells != NULL)
        DeallocAHandle((*list)->cells);
    if ((*list)->cellArray != NULL)
        DeallocAPointer((*list)->cellArray);
    DeallocAHandle(list);
}

// FUNCTION: EVNOVA 0x004d1b70
void LSetDrawingMode(char value, ScrollRec **list)
{
    (*list)->drawIt = value;
}

// FUNCTION: EVNOVA 0x004d1b80
void LSetCell(const void *text, int32_t length, Point cell, ScrollRec **list)
{
    int32_t delta;
    int32_t lineNo;
    short start;
    int k;

    start = (*list)->cellArray[lineNo = cell.v];
    delta = length - ((*list)->cellArray[cell.v + 1] - start);
    if (delta == 0) {
        memcpy(*(*list)->cells + start, text, length);
        return;
    }
    (*list)->maxIndex += delta;
    if (delta > 0)
        (*list)->cells = ResizeAHandle((*list)->cells, (*list)->maxIndex);
    if (cell.v != (*list)->dataBounds.bottom - 1) {
        char *tail;

        tail = *(*list)->cells + (*list)->cellArray[cell.v + 1];
        memmove(tail + delta, tail,
                (*list)->maxIndex - delta - (*list)->cellArray[cell.v + 1]);
    }
    if (delta < 0)
        (*list)->cells = ResizeAHandle((*list)->cells, (*list)->maxIndex);
    memcpy(*(*list)->cells + (*list)->cellArray[lineNo], text, length);
    for (k = cell.v + 1; k <= (*list)->dataBounds.bottom; k++)
        (*list)->cellArray[k] += delta;
}

// FUNCTION: EVNOVA 0x004d1cd0
void LSetSelect(int track, Point pt, ScrollRec **list)
{
    if (track == 0)
        (*list)->lastClick.h = (*list)->lastClick.v = -1;
    else
        (*list)->lastClick = pt;
    LUpdate(list);
}

// FUNCTION: EVNOVA 0x004d1d10
char LGetSelect(Boolean unused, Point *pt, ScrollRec **list)
{
    int same;

    same = 0;
    if (pt->h == (*list)->lastClick.h && pt->v == (*list)->lastClick.v)
        same = 1;
    return same;
}

// FUNCTION: EVNOVA 0x004d1d40
void LAutoScroll(ScrollRec **list)
{
    int32_t rows;
    int32_t sel;
    ScrollRec *sc;
    int32_t scroll;

    sc = *list;
    rows = (sc->rView.bottom - sc->rView.top) / sc->cellSize.v;
    sel = sc->lastClick.v;
    if (rows >= sc->dataBounds.bottom)
        return;
    if (sel == -1)
        return;
    scroll = sc->scroll;
    if (sel >= scroll && sel < scroll + rows)
        return;
    LScroll(0, sel - scroll, list);
}

#if NOVA_VER <= 10006
#undef LClick /* macport.h maps it to EV_LClick */
#endif
// FUNCTION: EVNOVA 0x004d1db0
char LClick(Point where, short modifiers, ScrollRec **list)
{
    Rect r;
    int32_t rows;
    int32_t line;
    int32_t thumb;

    SetRect(&r, 0, 0, kScrollBarWidth, (*list)->rView.bottom - (*list)->rView.top);
    OffsetRect(&r, (*list)->rView.right, (*list)->rView.top);
    if ((*list)->hasScrollBar != 0 && PtInRect(where.h, where.v, &r) != 0) {
        rows = ((*list)->rView.bottom - (*list)->rView.top) / (*list)->cellSize.v;
        if (where.v < r.top + kScrollBarWidth) {
            (*list)->scroll -= 1;
        } else if (where.v > r.bottom - kScrollBarWidth) {
            (*list)->scroll += 1;
        } else {
            thumb = ((*list)->scroll
                    * (((*list)->rView.bottom - (*list)->rView.top - 3 * kScrollBarWidth)
                       / (float)((*list)->dataBounds.bottom - rows))
                    + 15.0f + (*list)->rView.top);
            if (where.v < thumb)
                (*list)->scroll -= rows;
            else if (where.v > thumb + kScrollBarWidth)
                (*list)->scroll += rows;
        }
        if ((*list)->scroll > (*list)->dataBounds.bottom - rows)
            (*list)->scroll = (*list)->dataBounds.bottom - rows;
        if ((*list)->scroll < 0)
            (*list)->scroll = 0;
    } else {
        line = (where.v - (*list)->rView.top) / (*list)->cellSize.v + (*list)->scroll;
        (*list)->lastClick.h = 0;
        (*list)->lastClick.v = line;
    }
    (*list)->clikTime = ReadTick();

    return 0;
}

// FUNCTION: EVNOVA 0x004d1f50
void GetListCellRect(Rect *box, Point cell, ScrollRec **list)
{
    SetRect(box, 0, (*list)->cellSize.v * cell.v, (*list)->cellSize.h, (*list)->cellSize.v * (cell.v + 1));
    OffsetRect(box, 0, (*list)->cellSize.v * (*list)->scroll); /* BUG: to be taken off: wrong in a scrolled list */
    OffsetRect(box, (*list)->rView.left, (*list)->rView.top);
}

// FUNCTION: EVNOVA 0x004d1fb0
void LScroll(short unused, short delta, ScrollRec **list)
{
    int32_t rows;

    if ((*list)->hasScrollBar == 0)
        return;
    (*list)->scroll += delta;
    rows = ((*list)->rView.bottom - (*list)->rView.top) / (*list)->cellSize.v;
    if ((*list)->scroll > (*list)->dataBounds.bottom - rows)
        (*list)->scroll = (*list)->dataBounds.bottom - rows;
    if ((*list)->scroll < 0)
        (*list)->scroll = 0;
}

// FUNCTION: EVNOVA 0x004d2010
void LUpdate(ScrollRec **list)
{
    int i;
    int rows;
    Point pen;
    int last;
    int line;
    Point cell;
    CGrafPtr port;
    Rect r;
    Rect r2;
    float scale;

    if ((*list)->drawIt == 0 || (*list)->drawProc == NULL)
        return;
    rows = ((*list)->rView.bottom - (*list)->rView.top) / (*list)->cellSize.v;
    line = (*list)->scroll;
    last = line + rows;
    if (last > (*list)->dataBounds.bottom)
        last = (*list)->dataBounds.bottom;
    SetRect(&r, 0, 0, (*list)->cellSize.h, (*list)->cellSize.v);
    OffsetRect(&r, (*list)->rView.left, (*list)->rView.top);
    while (line < last) {
        cell.h = 0;
        cell.v = line;
        (*list)->drawProc(1, (*list)->lastClick.v == line, &r, &cell, (*list)->cellArray[line],
                       (*list)->cellArray[line + 1] - (*list)->cellArray[line], list);
        line++;
        OffsetRect(&r, 0, (*list)->cellSize.v);
    }
    if ((*list)->hasScrollBar != 0) {
        r = (*list)->rView;
        r.left = r.right;
        r.right = r.left + kScrollBarWidth;
        GetPort(&port);
        pen = port->pnSize;
        PenSize(1, 1);
        RGBForeColor(&rgbRed);
        FrameRect(&r);
        r2 = r;
        r2.top += kScrollBarWidth;
        r2.bottom -= kScrollBarWidth;
        FrameRect(&r2);
        scale = (r2.bottom - r2.top - kScrollBarWidth) / (float)((*list)->dataBounds.bottom - rows);
        r2.bottom = r2.top + kScrollBarWidth;
        InsetRect(&r2, 1, 1);
        OffsetRect(&r2, 0, (*list)->scroll * scale);
        FrameRect(&r2);
        for (i = 0; i < 4; i++) {
            MoveTo(r2.left + 3, r2.top + 3 + i * 2);
            Line(7, 0);
        }
        r2 = r;
        r2.bottom = r2.top + kScrollBarWidth;
        InsetRect(&r2, 1, 1);
        MoveTo(r2.left, r2.bottom);
        LineTo((r2.left + r2.right) / 2, r2.top);
        LineTo(r2.right, r2.bottom);
        r2 = r;
        r2.top = r2.bottom - kScrollBarWidth;
        InsetRect(&r2, 1, 1);
        MoveTo(r2.left, r2.top);
        LineTo((r2.left + r2.right) / 2, r2.bottom);
        LineTo(r2.right, r2.top);
        PenSize(pen.h, pen.v);
    }
}

EXTERN_C_END
