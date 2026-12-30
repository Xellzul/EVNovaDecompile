/* a page's items: their making and events, and what an item handler asks of its window */

#include "burgertypes.h"
#include "burgerplat.h"
#include "burger.h"
#include "ambrosia.h"
#include "win32.h"
#include "ittoolkit.h"

ITControl *_IT_GetPreviousItem(ITControlList *list, ITControl *control);
int32_t _IT_ItemCreate(WindowNode *window, ITControlList *list, ITElement *element,
                  unsigned char front, unsigned char owns);
int32_t _IT_ParamCreate(WindowNode *window, ITControlList *list, ITElement *element);
int32_t _IT_ParamModify(WindowNode *window, ULong index, const char *value, unsigned char wide);
extern ITControlProc IT_ItemHandlerLookup(void *windowRef, const char *name);
void _IT_ItemDispose(WindowNode *window, ITControlList *list, ITControl *control);
void _IT_ParamDispose(WindowNode *window, ITControlList *list, ITInsert *insert);

#define kVariablesFlags kKeyFold

#define kItemMargin     4    /* an item may draw this far outside its rectangle */

/* a PARAMETER or PARAM element takes its text from the window's variables, then from the global ones; NULL on
   failure */
// FUNCTION: EVNOVA 0x0051db65
ITControlList *_IT_ItemListCreate(WindowNode *window, ITElement *first)
{
    int32_t err = 0;
    ITElement *next;
    ITElement *el;
    ITControlList *list;
    ITInsert *ins;
    WindowNode *root;
    int32_t e;
    int32_t index;

    next = 0;
    el = 0;
    list = 0;
    ins = 0;
    root = 0;
    e = 0;
    ASSERT(window != 0);
    THROW_IF((list = MemoryAllocateClear(sizeof(ITControlList))) == 0, kATErrNoMemory);
    list->root = first;
    window->controls = list;
    for (el = first; el != 0; el = PT_ParseTreeGetNext(first, el)) {
        if (el->name != 0 && NodeIsTag(el)) {
            if (StringCompare("PARAMETER", el->name) != 0 && StringCompare("PARAM", el->name) != 0)
                continue;
            THROW_ERR(_IT_ParamCreate(window, list, el));
        }
    }
    index = 0;
    for (ins = list->inserts; ins != 0; ins = ins->next, index++) {
        char *name;
        char *value;

        name = 0;
        value = 0;
        ASSERT_STATE(ins->element->attributes != 0);
        name = HashLookup(ins->element->attributes, "NAME", 0);
        if (name != 0 && value == 0 && window->variables != 0)
            value = HashLookup(window->variables, name, 0);
        if (name != 0 && value == 0 && gIT_DefaultHash != 0)
            value = HashLookup(gIT_DefaultHash, name, 0);
        if (value != 0) {
            THROW_ERR(_IT_ParamModify(window, index, value, 0));
        }
    }
    for (el = first; el != 0; el = PT_ParseTreeGetNext(first, el)) {
        if (el->name != 0 && NodeIsTag(el)) {
            if (IT_ItemHandlerLookup(window, el->name) == 0)
                continue;
            THROW_ERR(_IT_ItemCreate(window, list, el, 0, 0));
            next = _IT_ParseTreeFindLastNode(first, el);
            el = next != 0 ? next : el;
        }
    }
    for (root = window; root->parent != 0; root = root->parent)
        ;

    THROW_ERR(_IT_ViewQueryFocus(root, 0));
done:
    if (err != 0 && list != 0) {
        _IT_ItemListDispose(window, list);
        list = 0;
    }
    return list;
}

// FUNCTION: EVNOVA 0x0051dd63
void _IT_ItemListDispose(WindowNode *window, ITControlList *list)
{
    WindowNode *root;
    unsigned char hit;
    int32_t err;

    err = 0;
    ASSERT(list != 0);

    TRACE_ERR(_IT_ViewMoveFocus(window, 1, window, 0, 0));
    root = 0;
    hit = 0;
    for (root = window; root->parent != 0; root = root->parent)
        ;
    if (root->tracking != 0) {
        _IT_ViewHandleTest(window, window->tracking, &hit); /* BUG: root->tracking is meant */
        if (hit)
            root->tracking = 0;
    }
    while (list->first != 0)
        _IT_ItemDispose(window, list, list->first);
    while (list->inserts != 0)
        _IT_ParamDispose(window, list, list->inserts);
    MemoryDeallocate(list);
    list = 0;
    window->controls = 0;
}

/* -1 when it is missing */
// FUNCTION: EVNOVA 0x0051de05
int32_t _IT_GetItemIndex(ITControlList *list, ITControl *control)
{
    int32_t index;
    ITControl *c;
    int32_t err;

    err = 0;
    c = 0;
    index = -1;
    ASSERT(list != 0);
    ASSERT_STATE(control->list == list);
    for (c = list->first, index = 0; c != 0 && c != control; c = c->next, index++)
        ;
    ASSERT_STATE(c != 0);
    if (c == 0)
        index = -1;
    return index;
}

/* the last control when `control' is 0 */
// FUNCTION: EVNOVA 0x0051de30
ITControl *_IT_GetPreviousItem(ITControlList *list, ITControl *control)
{
    ITControl *prev;
    int32_t err;

    err = 0;
    prev = 0;
    ASSERT(list != 0);
    if (control != list->first) {
        for (prev = list->first; prev != 0 && prev->next != control; prev = prev->next)
            ;
    }
    return prev;
}

/* looks inside the windows of FRAME controls */
// FUNCTION: EVNOVA 0x0051de58
int32_t _IT_GetObjectItem(WindowNode *window, ITControlList *list, void *item, WindowNode **ownerOut,
                  ITControl **controlOut)
{
    int32_t err;
    unsigned char hit;
    WindowNode *child;
    ITControl *c;

    err = 0;
    hit = 0;
    child = 0;
    c = 0;
    ASSERT(window != 0);
    ASSERT(list != 0);
    ASSERT(item != 0);
    ASSERT(ownerOut != 0);
    ASSERT(controlOut != 0);

    ASSERT_STATE(gIT_Open);
    *ownerOut = 0;
    *controlOut = 0;
    for (c = list->first; c != 0; c = c->next) {
        THROW_ERR(_IT_ItemCallback(window, c, kMsgHitTest, item, &hit));
        if (hit) {
            if (c->proc == IT_FrameHandler) {

                THROW_ERR(_IT_ItemCallback(window, c, kMsgChild, 0, &child));
                /* BUG: the nested window's error is dropped */
                _IT_GetObjectItem(child, child->controls, item, ownerOut, controlOut);
            } else {
                *ownerOut = window;
                *controlOut = c;
            }
            break;
        }
    }
done:
    return err;
}

// FUNCTION: EVNOVA 0x0051df05
int32_t _IT_ItemListQueryFocus(WindowNode *window, ITControlList *list, void **items)
{
    int32_t err;
    ITControl *c;

    err = 0;
    c = 0;
    ASSERT(window != 0);
    ASSERT(list != 0);
    ASSERT(items != 0);

    ASSERT_STATE(IndirectGetSize(items) % sizeof(void *) == 0);

    ASSERT_STATE(gIT_Open);

    ASSERT_STATE(_IT_ViewValidateFocus(window, 0));
    if (list != 0)
    {
        for (c = list->first; c != 0; c = c->next) {
            THROW_ERR(IndirectSetSize(c->items, 0));

            THROW_ERR(_IT_ItemCallback(window, c, kMsgItems, 0, c->items));
            THROW_ERR(IndirectAppend(items, c->items));
        }
    }

    ASSERT_STATE(IndirectGetSize(items) % sizeof(void *) == 0);
done:
    return err;
}

// FUNCTION: EVNOVA 0x0051df83
int32_t _IT_ItemListHandleIdle(WindowNode *window, ITControlList *list)
{
    int32_t err;
    ITControl *c;

    err = 0;
    c = 0;
    ASSERT(window != 0);
    ASSERT(list != 0);

    ASSERT_STATE(gIT_Open);

    for (c = list->first; c != 0; c = c->next)
        THROW_ERR(_IT_ItemCallback(window, c, kMsgIdle, 0, 0));
done:
    return err;
}

/* Tab moves the focus; else Return and Enter stand for `+' and Escape for `-' in KEYS, with Alt a letter, a
   digit, or `.' for `-' */
// FUNCTION: EVNOVA 0x0051dfba
int32_t _IT_ItemListHandleKey(WindowNode *window, ITControlList *list, ITKeyEvent *key,
                  ITClick *click)
{
    int32_t err;
    ITControl *c;

    err = 0;
    c = 0;
    ASSERT(window != 0);
    ASSERT(list != 0);
    ASSERT(key != 0);
    ASSERT(click != 0);

    ASSERT_STATE(gIT_Open);
    MemoryClear(click, sizeof(ITClick));
    if (key->key == kKeyTab) {
        click->followed = 1;
        THROW_ERR(_IT_ViewMoveFocus(window, (key->modifiers & kModShift) ? false : true,
                         0, 0, 0));
    } else {
        unsigned char mnemonic = 0;
        char accel = key->ch;
        char *keys = 0;
        unsigned short wide[256];
        char narrow[256];

        if (key->modifiers & kModAlt) {
            if (accel >= '0' && accel <= '9')
                accel += 0;
            else if (accel >= 'A' && accel <= 'Z')
                accel += 0;
            else if (accel >= 'a' && accel <= 'z')
                accel += 'A' - 'a';
            else if (accel == '.')
                accel = '-';
            else
                accel = 0;
            mnemonic = 1;
        } else {
            if (key->key == kKeyReturn)
                accel = '+';
            else if (key->key == kKeyEnter)
                accel = '+';
            else if (key->key == kKeyEscape)
                accel = '-';
            else
                accel = 0;
        }
        if (!mnemonic && window->focus->control != 0) {

            THROW_ERR(_IT_ItemCallback(window, window->focus->control, kMsgKey, key, click));
            if (click->followed && click->window == 0) {
                click->window = window->focus->window;
                click->control = window->focus->control;
            }
        }
        if (key->modifiers & kModRepeat)
            accel = 0;
        if (accel != 0 && !click->followed) {
            for (c = list->first; c != 0 && !click->followed; c = c->next) {
                if ((keys = _IT_SimpleFindAttribute(c->element, "KEYS")) == 0)
                    continue;
                if (c->element->wide) {
                    C2UStringCopySafe(wide, &accel, sizeof(wide), 1);
                    if (UnicodeFindDelimiter((unsigned short *)keys, wide) != 0) {
                        click->followed = 1;
                        break;
                    }
                } else {
                    StringCopySafe(narrow, &accel, 2);
                    if (StringFindDelimiter(keys, narrow) != 0) {
                        click->followed = 1;
                        break;
                    }
                }
            }
            if (click->followed) {
                THROW_ERR(_IT_ItemCallback(window, c, kMsgPress, 0, 0));
                click->window = window;
                click->control = c;
            }
        }
        if (accel != 0 && !click->followed) {
            for (c = list->first; c != 0 && !click->followed; c = c->next) {
                if (c->proc == IT_FrameHandler)
                    THROW_ERR(_IT_ItemCallback(window, c, kMsgKey, key, click));
            }
        }
    }
done:
    return err;
}

// FUNCTION: EVNOVA 0x0051e21d
int32_t _IT_ItemListHandleEdit(WindowNode *window, ITControlList *list, short event, ITClick *click)
{
    int32_t err;
    ITControl *control;
    int32_t msg;
    unsigned char b;

    err = 0;
    b = 0;
    control = 0;
    msg = 0;
    ASSERT(window != 0);
    ASSERT(list != 0);
    ASSERT(click != 0);

    ASSERT_STATE(gIT_Open);
    MemoryClear(click, sizeof(ITClick));
    if (window->focus->control != 0) {
        msg = event + kMsgEdit;
        THROW_ERR(_IT_ItemCallback(window->focus->window, window->focus->control, msg, 0, click));
        if (click->followed && click->window == 0) {
            click->window = window->focus->window;
            click->control = window->focus->control;
        }
    }
done:
    return err;
}

/* to the last visible control under the mouse that claims it */
// FUNCTION: EVNOVA 0x0051e2a3
int32_t _IT_ItemListHandleClick(WindowNode *window, ITControlList *list, ITInputEvent *event,
                  ITClick *click)
{
    int32_t err;
    unsigned char hit;
    ITControl *c;

    err = 0;
    hit = 0;
    c = 0;
    ASSERT(window != 0);
    ASSERT(list != 0);
    ASSERT(event != 0);
    ASSERT(click != 0);

    ASSERT_STATE(gIT_Open);
    MemoryClear(click, sizeof(ITClick));
    for (c = _IT_GetPreviousItem(list, 0); c != 0; c = _IT_GetPreviousItem(list, c)) {
        if (c->visible && DT_IsPointInRect(&event->where, &c->bounds)) {
            THROW_ERR(_IT_ItemCallback(window, c, kMsgClick, event, &hit));
            if (hit)
                break;
        }
    }
    if (hit) {

        THROW_ERR(_IT_ItemCallback(window, c, kMsgTrack, event, click));
        if (click->followed && click->window == 0) {
            click->window = window;
            click->control = c;
        }
    }
done:
    return err;
}

// FUNCTION: EVNOVA 0x0051e359
int32_t _IT_ItemListHandleTest(WindowNode *window, ITControlList *list, void *item, unsigned char *hit)
{
    int32_t err;
    ITControl *c;

    err = 0;
    c = 0;
    ASSERT(window != 0);
    ASSERT(list != 0);
    ASSERT(item != 0);
    ASSERT(hit != 0);

    ASSERT_STATE(gIT_Open);
    *hit = 0;
    for (c = list->first; c != 0; c = c->next) {
        THROW_ERR(_IT_ItemCallback(window, c, kMsgHitTest, item, hit));
        if (*hit)
            break;
    }
done:
    return err;
}

/* all of them when `area' is 0 */
// FUNCTION: EVNOVA 0x0051e3a0
int32_t _IT_ItemListHandleDraw(WindowNode *window, ITControlList *list, const ITRect *area)
{
    int32_t err;
    ITControl *c;
    ITRect common;

    err = 0;
    c = 0;
    ASSERT(window != 0);
    ASSERT(list != 0);

    ASSERT_STATE(gIT_Open);
    for (c = list->first; c != 0; c = c->next) {
        if (area == 0 || !DT_IsRectEmpty(DT_RectIntersect(&common, area, &c->bounds)))
            THROW_ERR(_IT_ItemCallback(window, c, kMsgPaint, (void *)area, 0));
    }
done:
    return err;
}

// FUNCTION: EVNOVA 0x0051e403
int32_t _IT_ItemListHandleActivate(WindowNode *window, ITControlList *list, unsigned char active)
{
    int32_t err;
    ITControl *c;

    err = 0;
    c = 0;
    ASSERT(window != 0);
    ASSERT(list != 0);

    ASSERT_STATE(gIT_Open);
    for (c = list->first; c != 0; c = c->next)
        THROW_ERR(_IT_ItemCallback(window, c, active ? kMsgActivate : kMsgDeactivate, 0, 0));
done:
    return err;
}

// FUNCTION: EVNOVA 0x0051e44c
int32_t _IT_ItemListHandleCursor(WindowNode *window, ITControlList *list, ITInputEvent *event,
                  short *cursor)
{
    int32_t err;
    unsigned char found;
    ITControl *c;

    err = 0;
    found = 0;
    c = 0;
    ASSERT(window != 0);
    ASSERT(list != 0);
    ASSERT(event != 0);
    ASSERT(cursor != 0);

    ASSERT_STATE(gIT_Open);
    for (c = _IT_GetPreviousItem(list, 0); c != 0; c = _IT_GetPreviousItem(list, c)) {
        if (c->visible && DT_IsPointInRect(&event->where, &c->bounds)) {
            THROW_ERR(_IT_ItemCallback(window, c, kMsgCursor, event, cursor));
            break;
        }
    }
done:
    return err;
}

/* KEYS is upper-cased in place; `front' puts the control before the others */
// FUNCTION: EVNOVA 0x0051e4b1
int32_t _IT_ItemCreate(WindowNode *window, ITControlList *list, ITElement *element,
                  unsigned char front, unsigned char owns)
{
    int32_t err;
    char *value;
    ITControl *c;
    ITControl **link;
    unsigned char wide;
    void *title;

    err = 0;
    wide = 0;
    value = 0;
    title = 0;
    c = 0;
    ASSERT(window != 0);
    ASSERT(list != 0);
    ASSERT(element != 0);
    THROW_IF((c = MemoryAllocateClear(sizeof(ITControl))) == 0, kATErrNoMemory);
    c->element = element;
    c->ownsElement = owns;
    c->visible = 1;
    if ((value = _IT_SimpleFindAttribute(c->element, "KEYS")) != 0)
        String2Upper(value);
    if ((value = _IT_SimpleFindAttribute(c->element, "RECT")) != 0) {
        c->bounds = _IT_ParseAttributeGetRect(wide, value);
        DT_RectOffset(&c->bounds, window->bounds.left, window->bounds.top);
    }
    THROW_IF((c->items = IndirectAllocate(0)) == 0, kATErrNoMemory);

    THROW_IF((c->data = IndirectAllocate(0)) == 0, kATErrNoMemory);
    TRACE_IF_TEXT((c->proc = IT_ItemHandlerLookup(window, c->element->name)) == 0, 0,
                  "Unable to find item handler, using default");
    if (front) {
        link = &list->first;
        c->next = *link;
    } else {
        for (link = &list->first; *link != 0; link = &(*link)->next)
            ;
    }
    c->list = list;
    *link = c;
    value = _IT_SimpleFindAttribute(c->element, "TITLE");
    {
        if (value == 0)
            value = "";
        THROW_IF((title = IndirectInitialize(value, StringGetLength(value))) == 0, kATErrNoMemory);
    }
    THROW_ERR_TEXT(_IT_ItemCallback(window, c, kMsgCreate, 0, 0), "Error creating interface item");

    THROW_ERR_TEXT(_IT_ItemCallback(window, c, kMsgBounds, &c->bounds, 0), "Error setting item rect");
    THROW_ERR_TEXT(_IT_ItemCallback(window, c, kMsgTitle, title, 0), "Error setting item title");
    THROW_ERR_TEXT(_IT_ItemCallback(window, c, kMsgActivate, 0, 0), "Error activating item");

    THROW_ERR_TEXT(_IT_ItemCallback(window, c, kMsgOpen, 0, 0), "Error attaching interface item");

    THROW_ERR(_IT_ItemCallback(window, c, kMsgItems, 0, c->items));
done:
    if (title != 0)
        IndirectDeallocate(title);
    if (err != 0 && c != 0) {
        _IT_ItemDispose(window, list, c);
        c = 0;
    }
    return err;
}

/* its element goes too when the control owns it */
// FUNCTION: EVNOVA 0x0051e6cc
void _IT_ItemDispose(WindowNode *window, ITControlList *list, ITControl *control)
{
    int32_t err;
    ITControl **link;
    WindowNode *root;

    err = 0;
    root = 0;
    ASSERT(window != 0);
    ASSERT(list != 0);
    ASSERT(control != 0);
    if (control == window->focus->control)
        TRACE_ERR(_IT_ViewMoveFocus(window, 1, 0, window->focus->control, 0));
    TRACE_ERR_TEXT(_IT_ItemCallback(window, control, kMsgClose, 0, 0), "Error detaching interface item");

    TRACE_ERR_TEXT(_IT_ItemCallback(window, control, kMsgDispose, 0, 0), "Error disposing interface item");
    if (control->items != 0)
        IndirectDeallocate(control->items);
    if (control->data != 0)
        IndirectDeallocate(control->data);
    if (control->element != 0 && control->ownsElement)
        PT_ParseTreeRemove(window->source.root, control->element, 1, 1);
    control->element = 0;
    for (link = &list->first; *link != 0; link = &(*link)->next) {
        if (*link == control) {
            *link = control->next;
            control->next = 0;
            break;
        }
    }
    MemoryDeallocate(control);
    control = 0;
    for (root = window; root->parent != 0; root = root->parent)
        ;
    THROW_ERR(_IT_ViewQueryFocus(root, 0));
done:
    return;
}

/* SCRIPT knows QUIT and BEEP; `link' or HREF is a URL, `#anchor' or `file#anchor' */
// FUNCTION: EVNOVA 0x0051e7b8
int32_t _IT_ItemExecute(WindowNode *window, ITControl *control, const char *link)
{
    int32_t err;
    char *text;
    char *file;
    char *anchor;
    struct FolderSpec **folder;
    const char *name;
    void *target;
    char command[256];

    err = 0;
    text = 0;
    file = 0;
    anchor = 0;
    folder = 0;
    name = 0;
    ASSERT(window != 0);
    ASSERT(control != 0);

    ASSERT_STATE(gIT_Open);
    ASSERT_STATE(control->data != 0);
    ASSERT_STATE(window->hwnd != 0);

    THROW_ERR(_IT_ViewCallback(window, 0, control, kViewEventFollow));
    if (link != 0 && *link == 0)
        link = 0;
    if (link == 0 && (text = _IT_SimpleFindAttribute(control->element, "SCRIPT")) != 0) {
        String2UpperCopySafe(command, text, sizeof(command));
        if ((text = StringFindDelimiter(command, " ()")) != 0)
            *text = 0;
        if (StringCompare(command, "QUIT") == 0) {
            while (window->parent != 0)
                window = window->parent;
            if (window->result != 0 && !control->element->wide) {
                if ((text = HashLookup(control->element->attributes, "NAME", 0)) != 0)
                    StringCopySafe(window->result, text, 256);
            }
            IT_ViewDispose(window);
        } else if (StringCompare(command, "BEEP") == 0) {
            MessageBeep(0);
        }
    } else if ((text = (char *)link) != 0
               || (text = _IT_SimpleFindAttribute(control->element, "HREF")) != 0) {
        target = window;
        if (StringFindString(text, "://") != 0 || StringFindString(text, "mailto:") != 0) {
            THROW_ERR(IT_OpenBrowser(text));
        } else {
            THROW_ERR(_IT_ViewDissectLink(window, text, &file, &anchor));
            THROW_ERR(FT_PathCreate(window->source.folder, 0, &folder));
            if (file != 0) {
                THROW_ERR(IT_ViewChange(window, folder, file, window->path, anchor));
            } else
                THROW_ERR(IT_ViewGoToPage(target, anchor));
        }
    }
done:
    if (file != 0)
        MemoryDeallocate(file);
    if (anchor != 0)
        MemoryDeallocate(anchor);
    if (folder != 0)
        FT_PathDispose(folder);
    return err;
}

/* a hidden control gets no message from kMsgHitTest to kMsgItems */
// FUNCTION: EVNOVA 0x0051e9f8
int32_t _IT_ItemCallback(WindowNode *window, ITControl *control, ULong msg, void *a, void *b)
{
    int32_t err;
    void *hwnd;
    void *dc;
    WindowNode *root;
    WindowNode *savedWindow;
    ITControl *savedControl;
    int32_t saved;

    err = 0;
    hwnd = 0;
    dc = 0;
    root = window;
    saved = 0;
    ASSERT(window != 0);
    ASSERT(control != 0);

    ASSERT_STATE(gIT_Open);
    ASSERT_STATE(control->data != 0);
    ASSERT_STATE(window->hwnd != 0);
    if (msg >= kMsgHitTest && msg <= kMsgItems && control->visible == 0)
        goto done;
    hwnd = window->hwnd;
    for (root = window; root->parent != 0; root = root->parent)
        ;
    if (root->buffer != 0 && msg == kMsgPaint) {
        dc = DT_PeekAtSysContext(root->buffer->portSelf);
        ASSERT_STATE(dc != 0);
    } else {
        THROW_IF_AS((dc = GetDC(hwnd)) == 0, GetLastError(), kATErrNoMemory);
        THROW_IF_AS((saved = SaveDC(dc)) == 0, GetLastError(), kATErrNoMemory);
        SetTextColor(dc, DT_2SysColor(&window->fore));
        SetBkColor(dc, DT_2SysColor(&window->back));
    }
    if (control->proc != 0) {
        savedWindow = gIT_CurrentView;
        savedControl = gIT_CurrentItem;
        gIT_CurrentView = window;
        gIT_CurrentItem = control;
        err = control->proc(hwnd, dc, control->element, control->data, msg, a, b);
        if (msg != kMsgHitTest && msg != kMsgDispose && msg != kMsgClick && msg != kMsgVisible)
            err = control->proc(hwnd, dc, control->element, control->data, kMsgVisible, 0,
                                &control->visible);
        ASSERT_STATE(gIT_CurrentView == window);

        ASSERT_STATE(gIT_CurrentItem == control);
        gIT_CurrentView = savedWindow;
        gIT_CurrentItem = savedControl;
    }
    THROW_ERR_TEXT(err, "Error handling interface item event");
done:
    if (saved != 0)
        RestoreDC(dc, saved);
    if (dc != 0)
        ReleaseDC(hwnd, dc); /* BUG: also a dc only peeked at */
    return err;
}

// FUNCTION: EVNOVA 0x0051eb7c
int32_t _IT_GetItemColor(WindowNode *window, ITControlList *list, void *item, ITColor *fore, ITColor *back,
                  unsigned char *hit)
{
    int32_t err;
    unsigned char found;
    ITControl *c;

    err = 0;
    found = 0;
    c = 0;
    ASSERT(list != 0);
    ASSERT(item != 0);
    ASSERT(hit != 0);
    ASSERT_STATE(gIT_Open);
    *hit = 0;
    for (c = list->first; c != 0; c = c->next) {
        THROW_ERR(_IT_ItemCallback(window, c, kMsgHitTest, item, hit));
        if (*hit)
            break;
    }
    if (*hit) {
        THROW_ERR(_IT_ItemCallback(window, c, kMsgGetFore, item, fore));
        THROW_ERR(_IT_ItemCallback(window, c, kMsgGetBack, item, back));
    }
done:
    return err;
}

// FUNCTION: EVNOVA 0x0051ec01
int32_t _IT_ParamCreate(WindowNode *window, ITControlList *list, ITElement *element)
{
    int32_t err;
    ITInsert *insert;
    ITInsert **link;
    char *value;

    err = 0;
    value = 0;
    insert = 0;
    ASSERT(window != 0);
    ASSERT(list != 0);
    ASSERT(element != 0);
    THROW_IF((insert = MemoryAllocateClear(sizeof(ITInsert))) == 0, kATErrNoMemory);
    insert->element = element;
    for (link = &list->inserts; *link != 0; link = &(*link)->next)
        ;
    insert->list = list;
    *link = insert;
done:
    if (err != 0 && insert != 0) {
        _IT_ParamDispose(window, list, insert);
        insert = 0;
    }
    return err;
}

/* the inserts inside it go first */
// FUNCTION: EVNOVA 0x0051ec5c
void _IT_ParamDispose(WindowNode *window, ITControlList *list, ITInsert *insert)
{
    int32_t err;
    ITInsert **link;
    ITElement *limit;
    ITInsert *i;
    ITElement *after;

    err = 0;
    link = 0;
    limit = 0;
    ASSERT(window != 0);
    ASSERT(list != 0);
    ASSERT(insert != 0);
    if (insert->element != 0) {
        after = insert->element->next != 0 ? insert->element->next
                                           : PT_ParseTreeGetNext(window->source.root, insert->element);
        for (i = window->controls->inserts; i != 0; i = i != 0 ? i->next : window->controls->inserts) {
            if (!(i->element->order <= insert->element->order || (after != 0 && i->element->order >= after->order))) {
                _IT_ParamDispose(window, window->controls, i);
                i = 0;
            }
        }
        PT_ParseTreeRemove(window->source.root, insert->element, 1, 1);
    }
    insert->element = 0;
    for (link = &list->inserts; *link != 0; link = &(*link)->next) {
        if (*link == insert) {
            *link = insert->next;
            insert->next = 0;
            break;
        }
    }
    MemoryDeallocate(insert);
    insert = 0;
}

/* `value' becomes the markup inside the element; drawing is clipped away meanwhile */
// FUNCTION: EVNOVA 0x0051ed23
int32_t _IT_ParamModify(WindowNode *window, ULong index, const char *value, unsigned char wide)
{
    int32_t err = 0;
    ITElement *tree = 0;
    ITInsert **link = 0;
    ITElement *child = 0;
    ITElement *element = 0;
    ITElement *after = 0;
    ITInsert *insert = 0;
    ITInsert *p;
    void **text = 0;
    void *saved = 0;
    ITRect clip = {0, 0, 0, 0};

    ASSERT(window != 0);

    ASSERT_STATE(gIT_Open);

    ASSERT_STATE(window->controls != 0);
    for (insert = window->controls->inserts; insert != 0 && index--; insert = insert->next)
        ;
    THROW_IF(insert == 0, kATErrNotFound);
    THROW_IF((saved = DT_GetClipRegion(window->image)) == 0, kATErrNoMemory);
    THROW_ERR(DT_SetClipRect(window->image, &clip));
    after = insert->element->next != 0 ? insert->element->next
                                       : PT_ParseTreeGetNext(window->source.root, insert->element);
    p = window->controls->inserts;
    while (p != 0) {
        if (!(p->element->order <= insert->element->order || (after != 0 && p->element->order >= after->order))) {
            _IT_ParamDispose(window, window->controls, p);
            p = 0;
        }
        p = p != 0 ? p->next : window->controls->inserts;
    }
    while (insert->element->child != 0)
        PT_ParseTreeRemove(window->source.root, insert->element->child, 1, 1);
    if (value != 0) {
        {
            THROW_IF((text = IndirectInitialize(value, StringGetLength(value))) == 0, kATErrNoMemory);
        }
        THROW_ERR(PT_ParseTreeLoad(text, "SCRIPT", "LI BR P", 0, &tree));
        for (element = tree->child; element != 0; element = PT_ParseTreeGetNext(tree, element)) {
            if (element->name != 0 && NodeIsTag(element)) {
                if (StringCompare("PARAMETER", element->name) != 0 && StringCompare("PARAM", element->name) != 0)
                    continue;
                THROW_ERR(_IT_ParamCreate(window, window->controls, element));
            }
        }
        PT_ParseTreeInsertNode(window->source.root, insert->element, tree, 1);
        tree = 0;
    }
    THROW_ERR(DT_SetClipRegion(window->image, saved));
    DT_RegionDispose(saved);
    saved = 0;

    THROW_ERR(_IT_ViewValidate(window));
done:
    if (tree != 0)
        PT_ParseTreeDispose(tree);
    if (text != 0) {
        IndirectDeallocate(text);
        text = 0;
    }
    if (saved != 0) {
        DT_SetClipRegion(window->image, saved);
        DT_RegionDispose(saved);
    }
    return err;
}

// FUNCTION: EVNOVA 0x0051efaa
int32_t IT_ViewGetItemCount(void *windowRef)
{
    WindowNode *window;
    int32_t err;
    ITControl *c;
    int32_t n;

    window = windowRef;
    err = 0;
    c = 0;
    n = 0;
    ASSERT(windowRef != 0);

    ASSERT_STATE(gIT_Open);

    ASSERT_STATE(gIT_CurrentView == 0);
    for (c = window->controls->first; c != 0; n++, c = c->next)
        ;
    return n;
}

/* -1 when none */
// FUNCTION: EVNOVA 0x0051efcb
int32_t IT_ViewGetNamedItem(void *windowRef, const char *name)
{
    WindowNode *window;
    int32_t err;
    ITControl *c;
    int32_t index;
    char *value;
    char wanted[256];
    char have[256];

    window = windowRef;
    err = 0;
    c = 0;
    index = 0;
    value = 0;
    ASSERT(windowRef != 0);
    ASSERT(name != 0);
    ASSERT(*name != 0);

    ASSERT_STATE(gIT_Open);

    ASSERT_STATE(gIT_CurrentView == 0);
    String2UpperCopySafe(wanted, name, sizeof(wanted));
    for (c = window->controls->first; c != 0; index++, c = c->next) {
        ASSERT_STATE(c->element != 0);

        ASSERT_STATE(NodeIsTag(c->element));

        ASSERT_STATE(c->element->attributes != 0);
        value = HashLookup(c->element->attributes, "NAME", 0);
        if (value != 0 && *value != 0) {
            String2UpperCopySafe(have, value, sizeof(have));
            if (StringCompare(wanted, have) == 0)
                break;
        }
    }
    if (c == 0)
        index = -1;
    return index;
}

int32_t IT_ViewSetFocusItem(void *windowRef, ULong index)
{
    int32_t err;
    WindowNode *window;
    ITControl *control;

    window = windowRef;
    err = 0;
    control = 0;
    ASSERT(windowRef != 0);

    ASSERT((int32_t)index >= 0);

    THROW_IF((int32_t)index < 0, kATErrBadParameter);

    ASSERT_STATE(gIT_Open);

    ASSERT_STATE(gIT_CurrentView == 0);
    ASSERT_STATE(window->controls != 0);
    for (control = window->controls->first; control != 0 && index--; control = control->next)
        ;
    THROW_IF(control == 0, kATErrNotFound);
    THROW_ERR(_IT_ViewSetFocus(window, control, 0, 1));
done:
    return err;
}

/* `text' becomes markup of the page, in front of the other items or behind them */
static int32_t _IT_ViewInsertItem(void *windowRef, unsigned char before, const char *text, unsigned char wide)
{
    WindowNode *window = windowRef;
    int32_t err = 0;
    ITElement *tree = 0;
    ITElement *element;
    ITElement *last;
    void **data = 0;
    void *saved = 0;
    ITRect clip = {0, 0, 0, 0};

    ASSERT(windowRef != 0);
    ASSERT(text != 0);
    ASSERT_STATE(gIT_Open);
    ASSERT_STATE(window->page != 0);
    ASSERT_STATE(gIT_CurrentView == 0);
    ASSERT_STATE(window->page->element != 0);
    ASSERT(!wide);
    THROW_IF((saved = DT_GetClipRegion(window->image)) == 0, kATErrNoMemory);
    THROW_ERR(DT_SetClipRect(window->image, &clip));
    {
        THROW_IF((data = IndirectInitialize(text, StringGetLength(text))) == 0, kATErrNoMemory);
    }
    THROW_ERR(PT_ParseTreeLoad(data, "SCRIPT", "LI BR P", 0, &tree));
    for (element = tree; element != 0; element = PT_ParseTreeGetNext(tree, element)) {
        if (element->name != 0 && NodeIsTag(element)) {
            if (IT_ItemHandlerLookup(window, element->name) == 0)
                continue;
            THROW_ERR(_IT_ItemCreate(window, window->controls, element, before, 1));
            last = _IT_ParseTreeFindLastNode(tree, element);
            if (last != 0)
                element = last;
        }
    }
    PT_ParseTreeInsertNode(window->source.root, window->page->element, tree, before);
    THROW_ERR(DT_SetClipRegion(window->image, saved));
    DT_RegionDispose(saved);
    saved = 0;
    THROW_ERR(_IT_ViewValidate(window));
done:
    if (err != 0)
        _IT_ViewUnload(window); /* BUG: a tree not linked in yet is not disposed */
    if (data != 0)
        IndirectDeallocate(data);
    if (saved != 0) {
        DT_SetClipRegion(window->image, saved);
        DT_RegionDispose(saved);
    }
    return err;
}

int32_t IT_ViewInsertItem(void *windowRef, unsigned char before, const char *text)
{
    return _IT_ViewInsertItem(windowRef, before, text, 0);
}

int32_t IT_ViewDeleteItem(void *windowRef, ULong index)
{
    WindowNode *window = windowRef;
    int32_t err = 0;
    ITRect clip = {0, 0, 0, 0};
    void *saved = 0;
    ITControl *control = 0;

    ASSERT(windowRef != 0);
    ASSERT((int32_t)index >= 0);
    THROW_IF((int32_t)index < 0, kATErrBadParameter);
    ASSERT_STATE(gIT_Open);
    ASSERT_STATE(window->page != 0);
    ASSERT_STATE(gIT_CurrentView == 0);
    ASSERT_STATE(window->controls != 0);
    THROW_IF((saved = DT_GetClipRegion(window->image)) == 0, kATErrNoMemory);
    THROW_ERR(DT_SetClipRect(window->image, &clip));
    for (control = window->controls->first; control != 0 && index--; control = control->next)
        ;
    THROW_IF(control == 0, kATErrNotFound);
    _IT_ItemDispose(window, window->controls, control);
    THROW_ERR(DT_SetClipRegion(window->image, saved));
    DT_RegionDispose(saved);
    saved = 0;
    THROW_ERR(_IT_ViewValidate(window));
done:
    if (saved != 0) {
        DT_SetClipRegion(window->image, saved);
        DT_RegionDispose(saved);
    }
    return err;
}

/* in the window's table, or for no window in the global one */
// FUNCTION: EVNOVA 0x0051f083
int32_t _IT_ViewParamText(void *windowRef, const char *key, const char *value, unsigned char wide)
{
    int32_t err;
    WindowNode *window;
    struct HashTable **table;
    ULong flags;

    err = 0;
    window = 0;
    table = 0;
    ASSERT(key != 0);
    ASSERT(*key != 0);
    ASSERT(value != 0);
    ASSERT_STATE(gIT_Open);
    ASSERT(!wide);
    window = windowRef;
    table = window != 0 ? &window->variables : &gIT_DefaultHash;
    if (*table == 0) {
        flags = kVariablesFlags;
        THROW_IF((*table = HashCreate(flags)) == 0, kATErrNoMemory);
    }
    while (HashRemove(*table, key))
        ;
    THROW_ERR(HashAppend(*table, key, value));
done:
    return err;
}

// FUNCTION: EVNOVA 0x0051f0f2
int32_t IT_ViewParamText(void *windowRef, const char *key, const char *value)
{
    return _IT_ViewParamText(windowRef, key, value, 0);
}

/* -7001 for a negative index, -7005 past the end, here and below */
// FUNCTION: EVNOVA 0x0051f109
int32_t IT_ViewGetItemRect(void *windowRef, ULong index, ITRect *r)
{
    int32_t err;
    WindowNode *window;
    ITControl *control;

    window = windowRef;
    err = 0;
    control = 0;
    ASSERT(windowRef != 0);
    ASSERT(r != 0);

    ASSERT((int32_t)index >= 0);

    THROW_IF((int32_t)index < 0, kATErrBadParameter);

    ASSERT_STATE(gIT_Open);

    ASSERT_STATE(gIT_CurrentView == 0);
    DT_SetRect(r, 0, 0, 0, 0);
    for (control = window->controls->first; control != 0 && index--; control = control->next)
        ;
    THROW_IF(control == 0, kATErrNotFound);
    *r = control->bounds;
done:
    return err;
}

// FUNCTION: EVNOVA 0x0051f16c
int32_t IT_ViewGetItemEnabled(void *windowRef, ULong index, unsigned char *enabled)
{
    int32_t err;
    WindowNode *window;
    ITControl *control;

    window = windowRef;
    err = 0;
    control = 0;
    ASSERT(windowRef != 0);
    ASSERT(enabled != 0);

    ASSERT((int32_t)index >= 0);

    THROW_IF((int32_t)index < 0, kATErrBadParameter);

    ASSERT_STATE(gIT_Open);

    ASSERT_STATE(gIT_CurrentView == 0);
    *enabled = 0;
    for (control = window->controls->first; control != 0 && index--; control = control->next)
        ;
    THROW_IF(control == 0, kATErrNotFound);
    THROW_ERR(_IT_ItemCallback(window, control, kMsgEnabled, 0, enabled));
done:
    return err;
}

// FUNCTION: EVNOVA 0x0051f1cc
int32_t IT_ViewSetItemRect(void *windowRef, ULong index, ITRect *r)
{
    WindowNode *window = windowRef;
    int32_t err = 0;
    ITRect clip = {0, 0, 0, 0};
    void *saved;
    ITControl *control;
    ITRect area;

    saved = 0;
    control = 0;
    ASSERT(windowRef != 0);
    ASSERT(r != 0);

    ASSERT(r->left <= r->right && r->top <= r->bottom);

    ASSERT((int32_t)index >= 0);

    THROW_IF((int32_t)index < 0, kATErrBadParameter);

    ASSERT_STATE(gIT_Open);

    ASSERT_STATE(gIT_CurrentView == 0);
    THROW_IF((saved = DT_GetClipRegion(window->image)) == 0, kATErrNoMemory);
    THROW_ERR(DT_SetClipRect(window->image, &clip));
    for (control = window->controls->first; control != 0 && index--; control = control->next)
        ;

    THROW_IF(control == 0, kATErrNotFound);
    if (window->image != 0) {
        area = control->bounds;
        DT_RectInset(&area, -kItemMargin, -kItemMargin);

        THROW_ERR(DT_AddInvalidRect(window->image, &area));
        area = *r;
        DT_RectInset(&area, -kItemMargin, -kItemMargin);
        THROW_ERR(DT_AddInvalidRect(window->image, &area));
    }
    THROW_ERR(_IT_ItemCallback(window, control, kMsgBounds, r, 0));
    control->bounds = *r;
    if (saved != 0) {

        THROW_ERR(DT_SetClipRegion(window->image, saved));
        DT_RegionDispose(saved);
        saved = 0;
    }

    THROW_ERR(_IT_ViewValidate(window));
done:
    if (saved != 0) {
        DT_SetClipRegion(window->image, saved);
        DT_RegionDispose(saved);
    }
    return err;
}

int32_t IT_ViewSetItemValue(void *windowRef, ULong index, int32_t value)
{
    WindowNode *window = windowRef;
    int32_t err = 0;
    ITRect clip = {0, 0, 0, 0};
    void *saved = 0;
    ITControl *control = 0;
    ITRect area;

    ASSERT(windowRef != 0);
    ASSERT((int32_t)index >= 0);
    THROW_IF((int32_t)index < 0, kATErrBadParameter);
    ASSERT_STATE(gIT_Open);
    ASSERT_STATE(gIT_CurrentView == 0);
    ASSERT_STATE(window->controls != 0);
    THROW_IF((saved = DT_GetClipRegion(window->image)) == 0, kATErrNoMemory);
    THROW_ERR(DT_SetClipRect(window->image, &clip));
    for (control = window->controls->first; control != 0 && index--; control = control->next)
        ;
    THROW_IF(control == 0, kATErrNotFound);
    if (window->image != 0) {
        area = control->bounds;
        DT_RectInset(&area, -kItemMargin, -kItemMargin);
        THROW_ERR(DT_AddInvalidRect(window->image, &area));
    }
    THROW_ERR(_IT_ItemCallback(window, control, kMsgSetValue, (void *)value, 0));
    if (saved != 0) {
        THROW_ERR(DT_SetClipRegion(window->image, saved));
        DT_RegionDispose(saved);
        saved = 0;
    }
    THROW_ERR(_IT_ViewValidate(window));
done:
    if (saved != 0) {
        DT_SetClipRegion(window->image, saved);
        DT_RegionDispose(saved);
    }
    return err;
}

static int32_t _IT_ViewSetItemTitle(void *windowRef, ULong index, const char *title, unsigned char wide)
{
    WindowNode *window = windowRef;
    int32_t err = 0;
    ITRect clip = {0, 0, 0, 0};
    void *saved = 0;
    void **text = 0;
    ITControl *control = 0;
    ITRect area;

    ASSERT(windowRef != 0);
    ASSERT(title != 0);
    ASSERT((int32_t)index >= 0);
    THROW_IF((int32_t)index < 0, kATErrBadParameter);
    ASSERT_STATE(gIT_Open);
    ASSERT_STATE(gIT_CurrentView == 0);
    ASSERT_STATE(window->controls != 0);
    ASSERT(!wide);
    THROW_IF((saved = DT_GetClipRegion(window->image)) == 0, kATErrNoMemory);
    THROW_ERR(DT_SetClipRect(window->image, &clip));
    for (control = window->controls->first; control != 0 && index--; control = control->next)
        ;
    THROW_IF(control == 0, kATErrNotFound);
    if (window->image != 0) {
        area = control->bounds;
        DT_RectInset(&area, -kItemMargin, -kItemMargin);
        THROW_ERR(DT_AddInvalidRect(window->image, &area));
    }
    {
        THROW_IF((text = IndirectInitialize(title, StringGetLength(title))) == 0, kATErrNoMemory);
    }
    THROW_ERR(_IT_ItemCallback(window, control, kMsgTitle, text, 0));
    if (saved != 0) {
        THROW_ERR(DT_SetClipRegion(window->image, saved));
        DT_RegionDispose(saved);
        saved = 0;
    }
    THROW_ERR(_IT_ViewValidate(window));
done:
    if (text != 0)
        IndirectDeallocate(text);
    if (saved != 0) {
        DT_SetClipRegion(window->image, saved);
        DT_RegionDispose(saved);
    }
    return err;
}

int32_t IT_ViewSetItemTitle(void *windowRef, ULong index, const char *title)
{
    return _IT_ViewSetItemTitle(windowRef, index, title, 0);
}

static int32_t _IT_ViewSetItemData(void *windowRef, ULong index, void **data, unsigned char wide)
{
    WindowNode *window = windowRef;
    int32_t err = 0;
    ITRect clip = {0, 0, 0, 0};
    void *saved = 0;
    ITControl *control = 0;
    ITRect area;

    ASSERT(windowRef != 0);
    ASSERT(data != 0);
    ASSERT(*data != 0);
    ASSERT((int32_t)index >= 0);
    THROW_IF((int32_t)index < 0, kATErrBadParameter);
    ASSERT_STATE(gIT_Open);
    ASSERT_STATE(gIT_CurrentView == 0);
    ASSERT_STATE(window->controls != 0);
    ASSERT(!wide);
    THROW_IF((saved = DT_GetClipRegion(window->image)) == 0, kATErrNoMemory);
    THROW_ERR(DT_SetClipRect(window->image, &clip));
    for (control = window->controls->first; control != 0 && index--; control = control->next)
        ;
    THROW_IF(control == 0, kATErrNotFound);
    if (window->image != 0) {
        area = control->bounds;
        DT_RectInset(&area, -kItemMargin, -kItemMargin);
        THROW_ERR(DT_AddInvalidRect(window->image, &area));
    }
    THROW_ERR(_IT_ItemCallback(window, control, kMsgSetText, data, 0));
    if (saved != 0) {
        THROW_ERR(DT_SetClipRegion(window->image, saved));
        DT_RegionDispose(saved);
        saved = 0;
    }
    THROW_ERR(_IT_ViewValidate(window));
done:
    if (saved != 0) {
        DT_SetClipRegion(window->image, saved);
        DT_RegionDispose(saved);
    }
    return err;
}

int32_t IT_ViewSetItemData(void *windowRef, ULong index, void **data)
{
    return _IT_ViewSetItemData(windowRef, index, data, 0);
}

static int32_t _IT_ViewSetItemText(void *windowRef, ULong index, const char *text, unsigned char wide)
{
    WindowNode *window = windowRef;
    int32_t err = 0;
    ITRect clip = {0, 0, 0, 0};
    void *saved = 0;
    void **data = 0;
    ITControl *control = 0;
    ITRect area;

    ASSERT(windowRef != 0);
    ASSERT(text != 0);
    ASSERT((int32_t)index >= 0);
    THROW_IF((int32_t)index < 0, kATErrBadParameter);
    ASSERT_STATE(gIT_Open);
    ASSERT_STATE(gIT_CurrentView == 0);
    ASSERT_STATE(window->controls != 0);
    ASSERT(!wide);
    THROW_IF((saved = DT_GetClipRegion(window->image)) == 0, kATErrNoMemory);
    THROW_ERR(DT_SetClipRect(window->image, &clip));
    for (control = window->controls->first; control != 0 && index--; control = control->next)
        ;
    THROW_IF(control == 0, kATErrNotFound);
    if (window->image != 0) {
        area = control->bounds;
        DT_RectInset(&area, -kItemMargin, -kItemMargin);
        THROW_ERR(DT_AddInvalidRect(window->image, &area));
    }
    {
        THROW_IF((data = IndirectInitialize(text, StringGetLength(text))) == 0, kATErrNoMemory);
    }
    THROW_ERR(_IT_ItemCallback(window, control, kMsgSetText, data, 0));
    if (saved != 0) {
        THROW_ERR(DT_SetClipRegion(window->image, saved));
        DT_RegionDispose(saved);
        saved = 0;
    }
    THROW_ERR(_IT_ViewValidate(window));
done:
    if (data != 0)
        IndirectDeallocate(data);
    if (saved != 0) {
        DT_SetClipRegion(window->image, saved);
        DT_RegionDispose(saved);
    }
    return err;
}

int32_t IT_ViewSetItemText(void *windowRef, ULong index, const char *text)
{
    return _IT_ViewSetItemText(windowRef, index, text, 0);
}

// FUNCTION: EVNOVA 0x0051f35e
int32_t IT_ViewSetItemVisible(void *windowRef, ULong index, unsigned char show)
{
    WindowNode *window = windowRef;
    int32_t err = 0;
    ITRect clip = {0, 0, 0, 0};
    void *saved = 0;
    WindowNode *root = 0;
    ITControl *control = 0;
    ITRect area;

    ASSERT(windowRef != 0);

    ASSERT((int32_t)index >= 0);

    THROW_IF((int32_t)index < 0, kATErrBadParameter);

    ASSERT_STATE(gIT_Open);

    ASSERT_STATE(gIT_CurrentView == 0);
    THROW_IF((saved = DT_GetClipRegion(window->image)) == 0, kATErrNoMemory);
    THROW_ERR(DT_SetClipRect(window->image, &clip));
    for (control = window->controls->first; control != 0 && index--; control = control->next)
        ;

    THROW_IF(control == 0, kATErrNotFound);
    if (window->image != 0) {
        area = control->bounds;
        DT_RectInset(&area, -kItemMargin, -kItemMargin);

        THROW_ERR(DT_AddInvalidRect(window->image, &area));
    }
    if (!show && control == window->focus->control)
        THROW_ERR(_IT_ViewMoveFocus(window, 1, 0, window->focus->control, 0));
    THROW_ERR(_IT_ItemCallback(window, control, kMsgShow, show ? (void *)1 : 0, 0));

    THROW_ERR(IndirectSetSize(control->items, 0));

    THROW_ERR(_IT_ItemCallback(window, control, kMsgItems, 0, control->items));
    if (saved != 0) {

        THROW_ERR(DT_SetClipRegion(window->image, saved));
        DT_RegionDispose(saved);
        saved = 0;
    }
    for (root = window; root->parent != 0; root = root->parent)
        ;

    THROW_ERR(_IT_ViewQueryFocus(root, 0));
    if (show && window->focus->control == 0)
        THROW_ERR(_IT_ViewMoveFocus(window, 1, 0, 0, 0));

    THROW_ERR(_IT_ViewValidate(window));
done:
    if (saved != 0) {
        DT_SetClipRegion(window->image, saved);
        DT_RegionDispose(saved);
    }
    return err;
}

// FUNCTION: EVNOVA 0x0051f565
int32_t IT_ViewSetItemEnabled(void *windowRef, ULong index, unsigned char enable)
{
    WindowNode *window = windowRef;
    int32_t err = 0;
    ITRect clip = {0, 0, 0, 0};
    void *saved = 0;
    WindowNode *root = 0;
    ITControl *control = 0;
    ITRect area;

    ASSERT(windowRef != 0);

    ASSERT((int32_t)index >= 0);

    THROW_IF((int32_t)index < 0, kATErrBadParameter);

    ASSERT_STATE(gIT_Open);

    ASSERT_STATE(gIT_CurrentView == 0);
    THROW_IF((saved = DT_GetClipRegion(window->image)) == 0, kATErrNoMemory);
    THROW_ERR(DT_SetClipRect(window->image, &clip));
    for (control = window->controls->first; control != 0 && index--; control = control->next)
        ;

    THROW_IF(control == 0, kATErrNotFound);
    if (window->image != 0) {
        area = control->bounds;
        DT_RectInset(&area, -kItemMargin, -kItemMargin);

        THROW_ERR(DT_AddInvalidRect(window->image, &area));
    }
    if (!enable && control == window->focus->control)
        THROW_ERR(_IT_ViewMoveFocus(window, 1, 0, window->focus->control, 0));
    THROW_ERR(_IT_ItemCallback(window, control, kMsgEnable, enable ? (void *)1 : 0, 0));

    THROW_ERR(IndirectSetSize(control->items, 0));

    THROW_ERR(_IT_ItemCallback(window, control, kMsgItems, 0, control->items));
    if (saved != 0) {

        THROW_ERR(DT_SetClipRegion(window->image, saved));
        DT_RegionDispose(saved);
        saved = 0;
    }
    for (root = window; root->parent != 0; root = root->parent)
        ;

    THROW_ERR(_IT_ViewQueryFocus(root, 0));
    if (enable && window->focus->control == 0)
        THROW_ERR(_IT_ViewMoveFocus(window, 1, 0, 0, 0));

    THROW_ERR(_IT_ViewValidate(window));
done:
    if (saved != 0) {
        DT_SetClipRegion(window->image, saved);
        DT_RegionDispose(saved);
    }
    return err;
}

// FUNCTION: EVNOVA 0x0051f76c
int32_t IT_ItemHandlerInstall(void *windowRef, const char *name, ITControlProc proc)
{
    WindowNode *window;
    int32_t err;
    ControlType *type;

    window = windowRef;
    err = 0;
    ASSERT(name != 0);
    ASSERT(*name != 0);
    ASSERT(proc != 0);

    ASSERT_STATE(gIT_Open);
    THROW_IF((type = MemoryAllocateClear(sizeof(ControlType))) == 0, kATErrNoMemory);
    String2UpperCopySafe(type->name, name, sizeof(type->name));
    type->proc = proc;
    if (window != 0) {
        type->next = window->controlTypes;
        window->controlTypes = type;
    } else {
        type->next = gIT_HandlerList;
        gIT_HandlerList = type;
    }
done:
    return err;
}

/* the window's own types first, then the global ones; NULL when unknown */
// FUNCTION: EVNOVA 0x0051f7ca
ITControlProc IT_ItemHandlerLookup(void *windowRef, const char *name)
{
    WindowNode *window;
    int32_t err;
    ControlType *type;
    char wanted[256];

    window = windowRef;
    err = 0;
    type = 0;
    ASSERT(name != 0);
    ASSERT(*name != 0);

    ASSERT_STATE(gIT_Open);
    String2UpperCopySafe(wanted, name, sizeof(wanted));
    if (window != 0) {
        for (type = window->controlTypes; type != 0; type = type->next) {
            if (StringCompare(wanted, type->name) == 0)
                break;
        }
    }
    if (type == 0) {
        for (type = gIT_HandlerList; type != 0; type = type->next) {
            if (StringCompare(wanted, type->name) == 0)
                break;
        }
    }
    return type != 0 ? type->proc : 0;
}

/* visible and enabled, with every window above */
// FUNCTION: EVNOVA 0x0051f855
unsigned char IT_ItemCallbackIsViewEnabled(void)
{
    int32_t err;
    WindowNode *w;
    unsigned char ok;

    err = 0;
    ok = 1;
    w = 0;
    ASSERT_STATE(gIT_Open);

    ASSERT_STATE(gIT_CurrentView != 0);

    ASSERT_STATE(gIT_CurrentItem != 0);

    ASSERT_STATE(gIT_CurrentItem->element != 0);

    ASSERT_STATE(gIT_CurrentItem->element->attributes != 0);
    ok = 1;
    for (w = gIT_CurrentView; ok && w != 0; w = w->parent)
        ok = w->enabled && w->visible;
    return ok;
}

// FUNCTION: EVNOVA 0x0051f884
int32_t IT_ItemCallbackSoundEvent(int32_t event)
{
    int32_t err;
    int32_t result;

    err = 0;
    result = 0;
    ASSERT_STATE(gIT_Open);

    ASSERT_STATE(gIT_CurrentView != 0);

    ASSERT_STATE(gIT_CurrentItem != 0);

    ASSERT_STATE(gIT_CurrentItem->element != 0);

    ASSERT_STATE(gIT_CurrentItem->element->attributes != 0);
    THROW_ERR(_IT_ViewCallback(gIT_CurrentView, 0, gIT_CurrentItem, event));
done:
    return err;
}

// FUNCTION: EVNOVA 0x0051f8af
int32_t IT_ItemCallbackGrabFocus(void *item)
{
    int32_t err;
    void *saved;
    WindowNode *root;

    err = 0;
    saved = 0;
    root = 0;
    ASSERT_STATE(gIT_Open);

    ASSERT_STATE(gIT_CurrentView != 0);

    ASSERT_STATE(gIT_CurrentItem != 0);

    ASSERT_STATE(gIT_CurrentItem->element != 0);

    ASSERT_STATE(gIT_CurrentItem->element->attributes != 0);
    for (root = gIT_CurrentView; root->parent != 0; root = root->parent)
        ;
    THROW_IF((saved = DT_GetClipRegion(root->image)) == 0, kATErrNoMemory);
    DT_SetClipRect(root->image, &root->bounds);
    THROW_ERR(_IT_ViewSetFocus(root, 0, item, 0));
done:
    if (saved != 0) {
        DT_SetClipRegion(root->image, saved);
        DT_RegionDispose(saved);
    }
    return err;
}

// FUNCTION: EVNOVA 0x0051f924
int32_t IT_ItemCallbackDrawRect(void *unused, const ITRect *area)
{
    int32_t err;
    WindowNode *root;

    err = 0;
    root = 0;
    ASSERT_STATE(gIT_Open);

    ASSERT_STATE(gIT_CurrentView != 0);

    ASSERT_STATE(gIT_CurrentItem != 0);

    ASSERT_STATE(gIT_CurrentItem->element != 0);

    ASSERT_STATE(gIT_CurrentItem->element->attributes != 0);
    for (root = gIT_CurrentView; root->parent != 0; root = root->parent)
        ;
    THROW_ERR(_IT_ViewHandleDraw(root, area, 0));
done:
    return err;
}

/* with `inherit' from the nearest enclosing element that has it, up to the window's INTERFACE */
// FUNCTION: EVNOVA 0x0051f955
char *IT_ItemCallbackGetParam(const char *key, unsigned char inherit)
{
    int32_t err = 0;
    char *result = 0;
    ITElement *root = 0;
    ITElement *element = 0;

    ASSERT(key != 0);

    ASSERT_STATE(gIT_Open);

    ASSERT_STATE(gIT_CurrentView != 0);

    ASSERT_STATE(gIT_CurrentItem != 0);

    ASSERT_STATE(gIT_CurrentItem->element != 0);

    ASSERT_STATE(gIT_CurrentItem->element->attributes != 0);
    root = gIT_CurrentView->source.interfaceElement;
    element = gIT_CurrentItem->element;

    ASSERT_STATE(root != 0);
    ASSERT_STATE(element != 0);
    result = _IT_ParseTreeFindAttribute(root, element, 0, key, inherit);
    return result;
}

/* through the root window's cache of preloaded images; -7203 and no image for a missing file */
// FUNCTION: EVNOVA 0x0051f993
int32_t IT_ItemCallbackGetImage(const char *name, ITImage **image, ITImage **mask,
                                        ITTransparent *trans)
{
    int32_t err;
    ITPreload *p;
    unsigned char created;
    unsigned char flag;
    WindowNode *root;
    void **data;

    err = 0;
    p = 0;
    created = 0;
    flag = 0;
    data = 0;
    root = 0;
    ASSERT(name != 0);
    ASSERT(*name != 0);
    ASSERT(image != 0);
    ASSERT(mask != 0);
    ASSERT(trans != 0);

    ASSERT_STATE(gIT_Open);
    ASSERT_STATE(gIT_Open);

    ASSERT_STATE(gIT_CurrentView != 0);

    ASSERT_STATE(gIT_CurrentItem != 0);

    ASSERT_STATE(gIT_CurrentItem->element != 0);

    ASSERT_STATE(gIT_CurrentItem->element->attributes != 0);
    *image = 0;
    *mask = 0;
    DT_AlphaInfoDefaults(trans);
    for (root = gIT_CurrentView; root->parent != 0; root = root->parent)
        ;
    for (p = root->preloads; p != 0 && StringCompare(name, p->name) != 0; p = p->next)
        ;
    if (p == 0 || p->pending) {
        ASSERT_STATE(p == 0 || !p->pending || p->image == 0);
        if (p == 0) {
            created = 1;
            THROW_IF((p = MemoryAllocateClear(StringGetLength(name) + sizeof(ITPreload))) == 0,
                kATErrNoMemory);
            StringCopy(p->name, name);
        }
        err = FT_FileGetFlags((int32_t)gIT_CurrentView->source.folder, p->name, 0, 0);
        if (err == 0) {

            THROW_ERR(FT_FileLoad((int32_t)gIT_CurrentView->source.folder, p->name, kChunkMax, 1, &data));

            THROW_ERR(DT_ImageFileLoad(data, &p->image, &p->mask, &p->transparent, 0));
        } else if (err == kFTErrFileNotFound)
            p->image = 0;

        else
            THROW(err);
    }
    if (p != 0) {
        if (created) {
            p->next = root->preloads;
            root->preloads = p;
        }
        p->stamp = TimerGetElapsedSeconds();
        p->pending = 0;
        *image = p->image;
        *mask = p->mask;
        MemoryCopy(trans, &p->transparent, sizeof(ITTransparent));
        p = 0;
    }
done:
    if (data != 0)
        IndirectDeallocate(data);
    if (err != 0 && created && p != 0) {
        if (p->image != 0)
            DT_ImageDispose(p->image); /* BUG: p->mask stays */
        MemoryDeallocate(p);
    }
    return err;
}

// FUNCTION: EVNOVA 0x0051fb3a
int32_t IT_ItemCallbackGetNumber(const char *s)
{
    unsigned char wide;

    wide = 0;
    return _IT_ParseAttributeGetNumber(wide, s);
}

// FUNCTION: EVNOVA 0x0051fb4c
ITColor IT_ItemCallbackGetColor(const char *s)
{
    unsigned char wide;

    wide = 0;
    return _IT_ParseAttributeGetColor(wide, s);
}

// FUNCTION: EVNOVA 0x0051fb5e
unsigned char IT_ItemCallbackGetFlag(const char *s)
{
    unsigned char wide;

    wide = 0;
    return _IT_ParseAttributeGetFlag(wide, s);
}

/* ALIGN is inherited up to the nearest CENTER or the INTERFACE; answers whether there was one */
// FUNCTION: EVNOVA 0x0051fb70
unsigned char IT_ItemCallbackGetAlign(int32_t *align)
{
    char *value;
    ITElement *root;
    ITElement *center;
    ITElement *element;
    int32_t err;
    unsigned char wide;

    err = 0;
    root = 0;
    wide = 0;
    value = 0;
    element = 0;
    center = 0;
    ASSERT(align != 0);
    ASSERT_STATE(gIT_Open);
    ASSERT_STATE(gIT_CurrentView != 0);
    ASSERT_STATE(gIT_CurrentItem != 0);
    ASSERT_STATE(gIT_CurrentItem->element != 0);
    ASSERT_STATE(gIT_CurrentItem->element->attributes != 0);
    *align = 0;
    root = gIT_CurrentView->source.interfaceElement;
    element = gIT_CurrentItem->element;
    ASSERT_STATE(root != 0);
    ASSERT_STATE(element != 0);
    center = _IT_ParseTreeFindParentTag(root, element, "CENTER");
    if (center != 0)
        root = center;
    value = _IT_ParseTreeFindAttribute(root, element, 0, "ALIGN", 1);
    if (value != 0)
        *align = _IT_ParseAttributeGetAlign(wide, value);
    return AsByte(value != 0);
}

// FUNCTION: EVNOVA 0x0051fbed
void IT_ItemCallbackGetFont(char **face, int32_t *size, int32_t *style, ITColor *color, char **href)
{
    int32_t err = 0;
    int32_t e = 0;
    ITElement *root = 0;
    ITElement *element = 0;

    ASSERT_STATE(gIT_Open);

    ASSERT_STATE(gIT_CurrentView != 0);

    ASSERT_STATE(gIT_CurrentItem != 0);

    ASSERT_STATE(gIT_CurrentItem->element != 0);

    ASSERT_STATE(gIT_CurrentItem->element->attributes != 0);
    root = gIT_CurrentView->source.interfaceElement;
    element = gIT_CurrentItem->element;

    ASSERT_STATE(root != 0);
    ASSERT_STATE(element != 0);
    _IT_ParseTreeGetFontAttributes(root, element, face, size, style, color, href);
}

/* the next text after `after' that has characters; NULL past the last */
// FUNCTION: EVNOVA 0x0051fc33
char *IT_ItemCallbackGetNextRun(const char *after, char **face, int32_t *size, int32_t *style,
                                        ITColor *color,
                                        char **href, ULong *order)
{
    int32_t err = 0;
    int32_t e = 0;
    ITElement *root = 0;
    ITElement *node = 0;
    ITElement *element = 0;
    ITElement *parent = 0;

    ASSERT_STATE(gIT_Open);

    ASSERT_STATE(gIT_CurrentView != 0);

    ASSERT_STATE(gIT_CurrentItem != 0);

    ASSERT_STATE(gIT_CurrentItem->element != 0);

    ASSERT_STATE(gIT_CurrentItem->element->attributes != 0);
    if (face != 0)
        *face = 0;
    if (size != 0)
        *size = 0;
    if (style != 0)
        *style = 0;
    if (href != 0)
        *href = 0;
    if (order != 0)
        *order = 0;
    element = gIT_CurrentItem->element;
    node = after != 0 ? _IT_ParseTreeFindThisData(element, after) : element;
    ASSERT_STATE(node != 0);
    node = element->child ? _IT_ParseTreeFindNextData(element->child, node) : 0;
    ASSERT_STATE(node == 0 || node->attributes != 0);
    if (node != 0 && (face != 0 || size != 0 || style != 0 || color != 0 || href != 0)) {
        root = gIT_CurrentView->source.interfaceElement;

        ASSERT_STATE(root != 0);
        ASSERT_STATE(node != 0);
        _IT_ParseTreeGetFontAttributes(root, node, face, size, style, color, href);
    }
    if (node != 0 && order != 0) {
        root = gIT_CurrentView->source.interfaceElement;
        ASSERT_STATE(root != 0);
        ASSERT_STATE(node != 0);
        parent = PT_ParseTreeGetParent(root, node);
        ASSERT_STATE(parent != 0);
        *order = parent->order;
    }
    return node != 0 ? node->text : 0;
}

/* in document order; NULL past the last */
// FUNCTION: EVNOVA 0x0051fd3d
ITElement *IT_ItemCallbackGetNextNode(ITElement *after, char **face, int32_t *size, int32_t *style,
                        ITColor *color, char **href, ULong *order)
{
    int32_t err = 0;
    int32_t e = 0;
    ITElement *root = 0;
    ITElement *node = 0;
    ITElement *element = 0;
    ITElement *parent = 0;

    ASSERT_STATE(gIT_Open);

    ASSERT_STATE(gIT_CurrentView != 0);

    ASSERT_STATE(gIT_CurrentItem != 0);

    ASSERT_STATE(gIT_CurrentItem->element != 0);

    ASSERT_STATE(gIT_CurrentItem->element->attributes != 0);
    if (face != 0)
        *face = 0;
    if (size != 0)
        *size = 0;
    if (style != 0)
        *style = 0;
    if (href != 0)
        *href = 0;
    if (order != 0)
        *order = 0;
    element = gIT_CurrentItem->element;
    node = after != 0 ? after : element;
    ASSERT_STATE(node != 0);
    node = element->child ? PT_ParseTreeGetNext(element->child, node) : 0;
    if (node != 0 && (face != 0 || size != 0 || style != 0 || color != 0 || href != 0)) {
        root = gIT_CurrentView->source.interfaceElement;
        ASSERT_STATE(root != 0);
        ASSERT_STATE(node != 0);
        _IT_ParseTreeGetFontAttributes(root, node, face, size, style, color, href);
    }
    if (node != 0 && order != 0) {
        root = gIT_CurrentView->source.interfaceElement;
        ASSERT_STATE(root != 0);
        ASSERT_STATE(node != 0);
        parent = PT_ParseTreeGetParent(root, node);
        ASSERT_STATE(parent != 0);
        *order = parent->order;
    }
    return node;
}
