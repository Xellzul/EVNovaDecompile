// COMPILE: -opt level=2,intrinsics,space -enum min -align 8 -Cpp_exceptions off
// COMPILER: mwccsym2 2.4.7 build 335 + MSL 2001
// COMPILE-WHY: AmbrosiaTools' line
/* a page's items: their making and events, and what an item handler asks of its window */

#include "burgertypes.h"
#include "burgerplat.h"
#include "burger.h"
#include "ambrosia.h"
#if !TARGET_OS_MAC
#include "win32.h"
#endif
#include "ittoolkit.h"

ITControl *_IT_GetPreviousItem(ITControlList *list, ITControl *control);
int32_t _IT_ItemCreate(WindowNode *window, ITControlList *list, ITElement *element,
                  unsigned char front, unsigned char owns);
int32_t _IT_ParamCreate(WindowNode *window, ITControlList *list, ITElement *element);
#if NOVA_VER <= 10008
AT_FUNC int32_t _IT_ParamModify(void *windowRef, ULong index, const char *value, unsigned char wide);
#else
AT_FUNC int32_t _IT_ParamModify(WindowNode *window, ULong index, const char *value, unsigned char wide);
#endif
extern AT_FUNC ITControlProc IT_ItemHandlerLookup(void *windowRef, const char *name);
void _IT_ItemDispose(WindowNode *window, ITControlList *list, ITControl *control);
void _IT_ParamDispose(WindowNode *window, ITControlList *list, ITInsert *insert);

#ifdef IT_UNICODE
#define kParameterW     L"PARAMETER"
#define kParamW         L"PARAM"
#define kVariablesFlags (kKindUTF16 | kKeyFold)
#else
#define kVariablesFlags kKeyFold
#endif

#define kItemMargin     4    /* an item may draw this far outside its rectangle */

/* a PARAMETER or PARAM element takes its text from the window's variables, then from the global ones; NULL on
   failure */
// FUNCTION: EVNOVA 0x0051db65
#line 18
ITControlList *_IT_ItemListCreate(WindowNode *window, ITElement *first)
{
    int32_t err = 0;
#ifdef IT_UNICODE
    ITInsert *ins;
    int32_t index;
#endif
    ITElement *next;
    ITElement *el;
    ITControlList *list;
#ifndef IT_UNICODE
    ITInsert *ins;
#endif
    WindowNode *root;
    int32_t e;
#ifndef IT_UNICODE
    int32_t index;
#endif
#ifdef IT_UNICODE
    char *buffer;
    char tagName[256];

    buffer = 0;
#endif

    next = 0;
    el = 0;
    list = 0;
    ins = 0;
    root = 0;
    e = 0;
    ASSERT(window != 0);
#if NOVA_VER <= 10008
#line 54
    THROW_IF((list = MemoryAllocate(sizeof(ITControlList))) == 0, kATErrNoMemory);
    MemoryClear(list, sizeof(ITControlList));
#else
    THROW_IF((list = MemoryAllocateClear(sizeof(ITControlList))) == 0, kATErrNoMemory);
#endif
    list->root = first;
    window->controls = list;
    for (el = first; el != 0; el = PT_ParseTreeGetNext(first, el)) {
        if (el->name != 0 && NodeIsTag(el)) {
#ifdef IT_UNICODE
            if (el->wide) {
                if (UnicodeCompare(kParameterW, (unsigned short *)el->name) != 0
                    && UnicodeCompare(kParamW, (unsigned short *)el->name) != 0)
                    continue;
            } else
#endif
            if (StringCompare("PARAMETER", el->name) != 0 && StringCompare("PARAM", el->name) != 0)
                continue;
#line 70
            THROW_ERR(_IT_ParamCreate(window, list, el));
        }
    }
    index = 0;
    for (ins = list->inserts; ins != 0; ins = ins->next, index++) {
        char *name;
        char *value;

        name = 0;
        value = 0;
#line 86
        ASSERT_STATE(ins->element->attributes != 0);
#ifdef IT_UNICODE
        if (ins->element->wide) {
            name = HashLookupUnicode(ins->element->attributes, kNameW, 0);
        } else {
            name = HashLookup(ins->element->attributes, "NAME", 0);
            THROW_IF((buffer = MemoryAllocate(C2UStringByteCount(name) + 2)) == 0, kATErrNoMemory);
            name = (char *)C2UStringCopySafe((unsigned short *)buffer, name, -1, -1);
        }
        if (name != 0 && window->variables != 0)
            value = HashLookupUnicode(window->variables, (unsigned short *)name, 0);
        if (name != 0 && value == 0 && gIT_DefaultHash != 0)
            value = HashLookupUnicode(gIT_DefaultHash, (unsigned short *)name, 0);
        if (buffer != 0) {
            MemoryDeallocate(buffer);
            buffer = 0;
        }
        if (value != 0) {
            THROW_ERR(_IT_ParamModify(window, index, value, 1));
#else
        name = HashLookup(ins->element->attributes, "NAME", 0);
        if (name != 0 && value == 0 && window->variables != 0)
            value = HashLookup(window->variables, name, 0);
        if (name != 0 && value == 0 && gIT_DefaultHash != 0)
            value = HashLookup(gIT_DefaultHash, name, 0);
        if (value != 0) {
#line 97
            THROW_ERR(_IT_ParamModify(window, index, value, 0));
#endif
        }
    }
    for (el = first; el != 0; el = PT_ParseTreeGetNext(first, el)) {
        if (el->name != 0 && NodeIsTag(el)) {
#ifdef IT_UNICODE
            if (el->wide) {
                U2CStringCopySafe(tagName, (unsigned short *)el->name, sizeof(tagName), -1);
                if (IT_ItemHandlerLookup(window, tagName) == 0)
                    continue;
            } else
#endif
            if (IT_ItemHandlerLookup(window, el->name) == 0)
                continue;
#line 112
            THROW_ERR(_IT_ItemCreate(window, list, el, 0, 0));
            next = _IT_ParseTreeFindLastNode(first, el);
            el = next != 0 ? next : el;
        }
    }
    for (root = window; root->parent != 0; root = root->parent)
        ;

    THROW_ERR(_IT_ViewQueryFocus(root, 0));
done:
#ifdef IT_UNICODE
    if (buffer != 0)
        MemoryDeallocate(buffer);
#endif
    if (err != 0 && list != 0) {
        _IT_ItemListDispose(window, list);
        list = 0;
    }
    return list;
}

// FUNCTION: EVNOVA 0x0051dd63
#line 133
void _IT_ItemListDispose(WindowNode *window, ITControlList *list)
{
    WindowNode *root;
    unsigned char hit;
    int32_t err;

    err = 0;
    ASSERT(list != 0);


    TRACE_ERR(_IT_ViewMoveFocus(window, 1, window, 0, 0));
#if !TARGET_OS_MAC
    root = 0;
    hit = 0;
    for (root = window; root->parent != 0; root = root->parent)
        ;
    if (root->tracking != 0) {
        _IT_ViewHandleTest(window, window->tracking, &hit); /* BUG: root->tracking is meant */
        if (hit)
            root->tracking = 0;
    }
#endif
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
#line 173
int32_t _IT_GetItemIndex(ITControlList *list, ITControl *control)
{
    int32_t index;
    ITControl *c;
    int32_t err;

    err = 0;
    c = 0;
    index = -1;
    ASSERT(list != 0);
#line 186
    ASSERT_STATE(control->list == list);
    for (c = list->first, index = 0; c != 0 && c != control; c = c->next, index++)
        ;
#line 192
    ASSERT_STATE(c != 0);
    if (c == 0)
        index = -1;
    return index;
}

/* the last control when `control' is 0 */
// FUNCTION: EVNOVA 0x0051de30
#line 201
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
#line 217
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
#line 245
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
#line 269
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
#if NOVA_VER > 10000
    if (list != 0)
#endif
    {
        for (c = list->first; c != 0; c = c->next) {
#line 289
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
#line 306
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
#line 329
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
#line 351
        THROW_ERR(_IT_ViewMoveFocus(window, (key->modifiers & kModShift) ? false : true,
                         0, 0, 0));
    } else {
        unsigned char mnemonic = 0;
        char accel = key->ch;
        char *keys = 0;
#if NOVA_VER <= 10008
        ULong i;
#else
        unsigned short wide[256];
        char narrow[256];
#endif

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

#line 381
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
#if NOVA_VER <= 10008
                for (i = 0; keys[i] != 0 && keys[i] != accel; i++)
                    ;
                if (keys[i] != 0) {
                    click->followed = 1;
                    break;
                }
#else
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
#endif
            }
            if (click->followed) {
#line 405
                THROW_ERR(_IT_ItemCallback(window, c, kMsgPress, 0, 0));
                click->window = window;
                click->control = c;
            }
        }
        if (accel != 0 && !click->followed) {
            for (c = list->first; c != 0 && !click->followed; c = c->next) {
                if (c->proc == IT_FrameHandler)
#line 418
                    THROW_ERR(_IT_ItemCallback(window, c, kMsgKey, key, click));
            }
        }
    }
done:
    return err;
}

// FUNCTION: EVNOVA 0x0051e21d
#line 429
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
#line 454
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
#line 469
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
#line 495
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
#line 555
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
#line 576
        THROW_ERR(_IT_ItemCallback(window, c, kMsgHitTest, item, hit));
        if (*hit)
            break;
    }
done:
    return err;
}

/* all of them when `area' is 0 */
// FUNCTION: EVNOVA 0x0051e3a0
#line 587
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
#line 608
            THROW_ERR(_IT_ItemCallback(window, c, kMsgPaint, (void *)area, 0));
    }
done:
    return err;
}

// FUNCTION: EVNOVA 0x0051e403
#line 618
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
#line 634
        THROW_ERR(_IT_ItemCallback(window, c, active ? kMsgActivate : kMsgDeactivate, 0, 0));
done:
    return err;
}

// FUNCTION: EVNOVA 0x0051e44c
#line 642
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
#line 665
            THROW_ERR(_IT_ItemCallback(window, c, kMsgCursor, event, cursor));
            break;
        }
    }
done:
    return err;
}

#ifdef IT_UNICODE
static unsigned short sEmptyW[] = { 0 };
#endif

/* KEYS is upper-cased in place; `front' puts the control before the others */
// FUNCTION: EVNOVA 0x0051e4b1
#line 663
int32_t _IT_ItemCreate(WindowNode *window, ITControlList *list, ITElement *element,
                  unsigned char front, unsigned char owns)
{
    int32_t err;
    char *value;
    ITControl *c;
    ITControl **link;
#if NOVA_VER > 10008
    unsigned char wide;
    void *title;
#endif
#ifdef IT_UNICODE
    char tagName[256];

    wide = element->wide;
#endif

    err = 0;
#if NOVA_VER > 10008 && !defined(IT_UNICODE)
    wide = 0;
#endif
    value = 0;
#if NOVA_VER <= 10008
    c = 0;
    ASSERT(window != 0);
    ASSERT(list != 0);
    ASSERT(element != 0);
#line 693
    THROW_IF((c = MemoryAllocate(sizeof(ITControl))) == 0, kATErrNoMemory);
    MemoryClear(c, sizeof(ITControl));
#else
    title = 0;
    c = 0;
    ASSERT(window != 0);
    ASSERT(list != 0);
    ASSERT(element != 0);
    THROW_IF((c = MemoryAllocateClear(sizeof(ITControl))) == 0, kATErrNoMemory);
#endif
    c->element = element;
    c->ownsElement = owns;
    c->visible = 1;
#ifdef IT_UNICODE
    if ((value = _IT_SimpleFindAttribute(c->element, "KEYS")) != 0) {
        if (wide)
            Unicode2UpperCopySafe((unsigned short *)value, (unsigned short *)value, -1, -1);
        else
            String2Upper(value);
    }
#else
    if ((value = _IT_SimpleFindAttribute(c->element, "KEYS")) != 0)
        String2Upper(value);
#endif
    if ((value = _IT_SimpleFindAttribute(c->element, "RECT")) != 0) {
#if NOVA_VER <= 10008
        c->bounds = IT_ItemCallbackGetRect(value);
#else
        c->bounds = _IT_ParseAttributeGetRect(wide, value);
#endif
        DT_RectOffset(&c->bounds, window->bounds.left, window->bounds.top);
    }
#line 707
    THROW_IF((c->items = IndirectAllocate(0)) == 0, kATErrNoMemory);

    THROW_IF((c->data = IndirectAllocate(0)) == 0, kATErrNoMemory);
#ifdef IT_UNICODE
    if (wide) {
        U2CStringCopySafe(tagName, (unsigned short *)c->element->name, sizeof(tagName), -1);
        if ((c->proc = IT_ItemHandlerLookup(window, tagName)) == 0)
            err = 0;
    } else
#endif
#line 712
    TRACE_IF_TEXT((c->proc = IT_ItemHandlerLookup(window, c->element->name)) == 0, 0, "Unable to find item handler, using default");
    if (front) {
        link = &list->first;
        c->next = *link;
    } else {
        for (link = &list->first; *link != 0; link = &(*link)->next)
            ;
    }
    c->list = list;
    *link = c;
#if NOVA_VER > 10008
    value = _IT_SimpleFindAttribute(c->element, "TITLE");
#ifdef IT_UNICODE
    if (wide) {
        if (value == 0)
            value = (char *)sEmptyW;
        THROW_IF((title = IndirectInitialize(value, UnicodeGetByteCount((unsigned short *)value))) == 0,
                 kATErrNoMemory);
        THROW_ERR(IndirectInsertUnicodeTag(title));
    } else
#endif
    {
        if (value == 0)
            value = "";
        THROW_IF((title = IndirectInitialize(value, StringGetLength(value))) == 0, kATErrNoMemory);
    }
#endif
#line 722
    THROW_ERR_TEXT(_IT_ItemCallback(window, c, kMsgCreate, 0, 0), "Error creating interface item");

    THROW_ERR_TEXT(_IT_ItemCallback(window, c, kMsgBounds, &c->bounds, 0), "Error setting item rect");
#if NOVA_VER <= 10008
    value = _IT_SimpleFindAttribute(c->element, "TITLE");
    THROW_ERR_TEXT(_IT_ItemCallback(window, c, kMsgTitle, (void *)(value != 0 ? value : ""), 0), "Error setting item title");
#else
    THROW_ERR_TEXT(_IT_ItemCallback(window, c, kMsgTitle, title, 0), "Error setting item title");
#endif
#line 729
    THROW_ERR_TEXT(_IT_ItemCallback(window, c, kMsgActivate, 0, 0), "Error activating item");

    THROW_ERR_TEXT(_IT_ItemCallback(window, c, kMsgOpen, 0, 0), "Error attaching interface item");

    THROW_ERR(_IT_ItemCallback(window, c, kMsgItems, 0, c->items));
done:
#if NOVA_VER > 10008
    if (title != 0)
        IndirectDeallocate(title);
#endif
    if (err != 0 && c != 0) {
        _IT_ItemDispose(window, list, c);
        c = 0;
    }
    return err;
}

/* its element goes too when the control owns it */
// FUNCTION: EVNOVA 0x0051e6cc
#line 747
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
#line 762
        TRACE_ERR(_IT_ViewMoveFocus(window, 1, 0, window->focus->control, 0));
#line 766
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
#line 786
    THROW_ERR(_IT_ViewQueryFocus(root, 0));
done:
    return;
}

/* SCRIPT knows QUIT and BEEP; `link' or HREF is a URL, `#anchor' or `file#anchor' */
// FUNCTION: EVNOVA 0x0051e7b8
#line 778
int32_t _IT_ItemExecute(WindowNode *window, ITControl *control, const char *link)
{
#if NOVA_VER <= 10008
    char command[256];
#endif
    int32_t err;
    char *text;
#if NOVA_VER <= 10008
    char *spare;
#endif
    char *file;
    char *anchor;
    struct FolderSpec **folder;
    const char *name;
    void *target;
#if NOVA_VER > 10008
    char command[256];
#endif

    err = 0;
    text = 0;
#if NOVA_VER <= 10008
    spare = 0;
#endif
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
#ifdef IT_UNICODE
        if (control->element->wide) {
            String2Upper(U2CStringCopySafe(command, (unsigned short *)text, sizeof(command), -1));
        } else
#endif
        String2UpperCopySafe(command, text, sizeof(command));
        if ((text = StringFindDelimiter(command, " ()")) != 0)
            *text = 0;
#if NOVA_VER <= 10008
        name = HashLookup(control->element->attributes, "NAME", 0);
#endif
        if (StringCompare(command, "QUIT") == 0) {
            while (window->parent != 0)
                window = window->parent;
#ifdef IT_UNICODE
            if (window->result != 0 && control->element->wide
                && (text = HashLookupUnicode(control->element->attributes, kNameW, 0)) != 0)
                U2CStringCopySafe(window->result, (unsigned short *)text, 256, -1);
            else if (window->result != 0 && !control->element->wide
                     && (text = HashLookup(control->element->attributes, "NAME", 0)) != 0)
                StringCopySafe(window->result, text, 256);
#elif NOVA_VER <= 10008
            if (window->result != 0 && name != 0)
                StringCopySafe(window->result, name, 256);
#else
            if (window->result != 0 && !control->element->wide) {
                if ((text = HashLookup(control->element->attributes, "NAME", 0)) != 0)
                    StringCopySafe(window->result, text, 256);
            }
#endif
            IT_ViewDispose(window);
        } else if (StringCompare(command, "BEEP") == 0) {
#if TARGET_OS_MAC
            SysBeep(kBeepTicks);
#else
            MessageBeep(0);
#endif
        }
    } else if ((text = (char *)link) != 0
               || (text = _IT_SimpleFindAttribute(control->element, "HREF")) != 0) {
#ifdef IT_UNICODE
        if (text != link && control->element->wide)
            text = U2CStringCopySafe(command, (unsigned short *)text,
                                             sizeof(command), -1);
#endif
        target = window;
        if (StringFindString(text, "://") != 0 || StringFindString(text, "mailto:") != 0) {
#line 878
            THROW_ERR(IT_OpenBrowser(text));
        } else {
#line 883
            THROW_ERR(_IT_ViewDissectLink(window, text, &file, &anchor));
            THROW_ERR(FT_PathCreate(window->source.folder, 0, &folder));
            if (file != 0) {
                THROW_ERR(IT_ViewChange(window, folder, file, window->path, anchor));
            } else
                THROW_ERR(IT_ViewGoToPage(target, anchor));
        }
    }
done:
#if NOVA_VER <= 10008
    if (spare != 0)
        MemoryDeallocate(spare);
#endif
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
#line 901
int32_t _IT_ItemCallback(WindowNode *window, ITControl *control, ULong msg, void *a, void *b)
{
    int32_t err;
    void *hwnd;
    void *dc;
    WindowNode *root;
    WindowNode *savedWindow;
    ITControl *savedControl;
#if !TARGET_OS_MAC
    int32_t saved;
#endif

    err = 0;
    hwnd = 0;
    dc = 0;
    root = window;
#if !TARGET_OS_MAC
    saved = 0;
#endif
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
#if TARGET_OS_MAC
    if (root->buffer != 0 && msg == kMsgPaint) {
        dc = DT_PeekAtSysContext(root->buffer->portSelf);


        ASSERT_STATE(dc != 0);
    } else
        dc = GetWindowPort(hwnd);
#else
    if (root->buffer != 0 && msg == kMsgPaint) {
        dc = DT_PeekAtSysContext(root->buffer->portSelf);
        ASSERT_STATE(dc != 0);
    } else {
        THROW_IF_AS((dc = GetDC(hwnd)) == 0, GetLastError(), kATErrNoMemory);
        THROW_IF_AS((saved = SaveDC(dc)) == 0, GetLastError(), kATErrNoMemory);
        SetTextColor(dc, DT_2SysColor(&window->fore));
        SetBkColor(dc, DT_2SysColor(&window->back));
    }
#endif
    if (control->proc != 0) {
        savedWindow = gIT_CurrentView;
        savedControl = gIT_CurrentItem;
        gIT_CurrentView = window;
        gIT_CurrentItem = control;
        err = control->proc(hwnd, dc, control->element, control->data, msg, a, b);
        if (msg != kMsgHitTest && msg != kMsgDispose && msg != kMsgClick && msg != kMsgVisible)
            err = control->proc(hwnd, dc, control->element, control->data, kMsgVisible, 0,
                                &control->visible);
#line 979
        ASSERT_STATE(gIT_CurrentView == window);

        ASSERT_STATE(gIT_CurrentItem == control);
        gIT_CurrentView = savedWindow;
        gIT_CurrentItem = savedControl;
    }
    THROW_ERR_TEXT(err, "Error handling interface item event");
done:
#if !TARGET_OS_MAC
    if (saved != 0)
        RestoreDC(dc, saved);
    if (dc != 0)
        ReleaseDC(hwnd, dc); /* BUG: also a dc only peeked at */
#endif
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
#line 1049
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
#if NOVA_VER <= 10008
#line 1065
    THROW_IF((insert = MemoryAllocate(sizeof(ITInsert))) == 0, kATErrNoMemory);
    MemoryClear(insert, sizeof(ITInsert));
#else
#line 1065
    THROW_IF((insert = MemoryAllocateClear(sizeof(ITInsert))) == 0, kATErrNoMemory);
#endif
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
#line 1087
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

#if NOVA_VER > 10008 /* up to 1.0.8 it stands below IT_ViewGetNamedItem */

/* `value' becomes the markup inside the element; drawing is clipped away meanwhile */
// FUNCTION: EVNOVA 0x0051ed23
AT_FUNC int32_t _IT_ParamModify(WindowNode *window, ULong index, const char *value, unsigned char wide)
#include "../runtime/itparammodify.inc"
#endif

#ifdef IT_UNICODE
int32_t IT_ViewGetPageNode(WindowNode *window, ITElement **element)
{
    int32_t err;
    ITPage *page;

    *element = 0;
    err = 0;
    THROW_IF((page = window->page) == 0, kATErrBadState);
    *element = page->element;
done:
    return err;
}
#endif

// FUNCTION: EVNOVA 0x0051efaa
#line 1212
AT_FUNC int32_t IT_ViewGetItemCount(void *windowRef)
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
#line 1226
AT_FUNC int32_t IT_ViewGetNamedItem(void *windowRef, const char *name)
{
    WindowNode *window;
    int32_t err;
    ITControl *c;
    int32_t index;
#if NOVA_VER > 10008
    char *value;
#endif
#ifdef IT_UNICODE
    unsigned short *wideValue;
    unsigned short wideWanted[256];
    unsigned short wideHave[256];
#endif
    char wanted[256];
    char have[256];

    window = windowRef;
    err = 0;
    c = 0;
    index = 0;
#if NOVA_VER > 10008
    value = 0;
#endif
    ASSERT(windowRef != 0);
    ASSERT(name != 0);
    ASSERT(*name != 0);


    ASSERT_STATE(gIT_Open);

    ASSERT_STATE(gIT_CurrentView == 0);
    String2UpperCopySafe(wanted, name, sizeof(wanted));
#ifdef IT_UNICODE
    C2UStringCopySafe(wideWanted, wanted, sizeof(wideWanted), -1);
#endif
    for (c = window->controls->first; c != 0; index++, c = c->next) {
#ifdef IT_UNICODE
        if (c->element->wide) {
            wideValue = HashLookupUnicode(c->element->attributes, kNameW, 0);
            if (wideValue != 0 && *wideValue != 0) {
                Unicode2UpperCopySafe(wideHave, wideValue, sizeof(wideHave), -1);
                if (UnicodeCompare(wideWanted, wideHave) == 0)
                    break;
            }
        } else {
            value = HashLookup(c->element->attributes, "NAME", 0);
            if (value != 0 && *value != 0) {
                String2UpperCopySafe(have, value, sizeof(have));
                if (StringCompare(wanted, have) == 0)
                    break;
            }
        }
#else
#line 1264
        ASSERT_STATE(c->element != 0);

        ASSERT_STATE(NodeIsTag(c->element));

        ASSERT_STATE(c->element->attributes != 0);
#if NOVA_VER <= 10008
        name = HashLookup(c->element->attributes, "NAME", 0);
        if (name != 0 && *name != 0) {
            String2UpperCopySafe(have, name, sizeof(have));
#else
        value = HashLookup(c->element->attributes, "NAME", 0);
        if (value != 0 && *value != 0) {
            String2UpperCopySafe(have, value, sizeof(have));
#endif
            if (StringCompare(wanted, have) == 0)
                break;
        }
#endif
    }
    if (c == 0)
        index = -1;
    return index;
}

#line 1301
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
#ifdef IT_UNICODE
    ULong length;
#endif
    void **data = 0;
    void *saved = 0;
    ITRect clip = {0, 0, 0, 0};
#ifdef IT_UNICODE
    char tagName[256];
#endif

    ASSERT(windowRef != 0);
    ASSERT(text != 0);
    ASSERT_STATE(gIT_Open);
    ASSERT_STATE(window->page != 0);
    ASSERT_STATE(gIT_CurrentView == 0);
    ASSERT_STATE(window->page->element != 0);
#ifndef IT_UNICODE
    ASSERT(!wide);
#endif
    THROW_IF((saved = DT_GetClipRegion(window->image)) == 0, kATErrNoMemory);
    THROW_ERR(DT_SetClipRect(window->image, &clip));
#ifdef IT_UNICODE
    if (wide && window->source.root->wide) {
        THROW_IF((data = IndirectInitialize(text, UnicodeGetByteCount((unsigned short *)text))) == 0,
                 kATErrNoMemory);
        THROW_ERR(IndirectInsertUnicodeTag(data));
    } else if (window->source.root->wide) {
        length = C2UStringByteCount(text);
        THROW_IF((data = IndirectAllocate(length + 2)) == 0, kATErrNoMemory);
        C2UStringCopySafe(*data, text, length + 2, -1);
        THROW_ERR(IndirectSetSize(data, length));
        THROW_ERR(IndirectInsertUnicodeTag(data));
    } else if (wide) {
        ULong count = UnicodeGetCharCount((unsigned short *)text);

        THROW_IF((data = IndirectAllocate(count + 1)) == 0, kATErrNoMemory);
        U2CStringCopySafe(*data, (unsigned short *)text, count + 1, -1);
        THROW_ERR(IndirectSetSize(data, count));
    } else
#endif
    {
        THROW_IF((data = IndirectInitialize(text, StringGetLength(text))) == 0, kATErrNoMemory);
    }
    THROW_ERR(PT_ParseTreeLoad(data, "SCRIPT", "LI BR P", 0, &tree));
    for (element = tree; element != 0; element = PT_ParseTreeGetNext(tree, element)) {
        if (element->name != 0 && NodeIsTag(element)) {
#ifdef IT_UNICODE
            if (element->wide) {
                U2CStringCopySafe(tagName, (unsigned short *)element->name, sizeof(tagName), -1);
                if (IT_ItemHandlerLookup(window, tagName) == 0)
                    continue;
            } else
#endif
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

#ifdef IT_UNICODE
int32_t IT_ViewInsertItemUnicode(void *windowRef, unsigned char before, const unsigned short *text)
{
    return _IT_ViewInsertItem(windowRef, before, (const char *)text, 1);
}
#endif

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

#if NOVA_VER <= 10008
// WIN106: 0x0052210c IT_ViewModifyParam
AT_FUNC int32_t _IT_ParamModify(void *windowRef, ULong index, const char *value, unsigned char wide)
#include "../runtime/itparammodify.inc"
#endif

#if NOVA_VER <= 10008
#line 1785
AT_FUNC int32_t IT_ViewParamText(void *windowRef, const char *key, const char *value)
{
    int32_t err;
    WindowNode *window;
    struct HashTable *table;

    err = 0;
    window = 0;
    table = 0;
    ASSERT(key != 0);
    ASSERT(*key != 0);
    ASSERT(value != 0);


    ASSERT_STATE(gIT_Open);
    if ((window = windowRef) != 0) {
#line 1805
        THROW_IF(window->variables == 0 && (window->variables = HashCreate(kKeyFold)) == 0, kATErrNoMemory);
        while (HashRemove(window->variables, key))
            ;
#line 1807
        THROW_ERR(HashAppend(window->variables, key, value));
    } else {
#line 1813
        THROW_IF(gIT_DefaultHash == 0 && (gIT_DefaultHash = HashCreate(kKeyFold)) == 0, kATErrNoMemory);
        while (HashRemove(gIT_DefaultHash, key))
            ;
#line 1815
        THROW_ERR(HashAppend(gIT_DefaultHash, key, value));
    }
done:
    return err;
}
#else
/* in the window's table, or for no window in the global one */
// FUNCTION: EVNOVA 0x0051f083
int32_t _IT_ViewParamText(void *windowRef, const char *key, const char *value, unsigned char wide)
{
    int32_t err;
    WindowNode *window;
    struct HashTable **table;
    ULong flags;
#ifdef IT_UNICODE
    unsigned short *buffer;
    unsigned short wideKey[256];
#endif

    err = 0;
#ifdef IT_UNICODE
    buffer = 0;
#endif
    window = 0;
    table = 0;
    ASSERT(key != 0);
    ASSERT(*key != 0);
    ASSERT(value != 0);
    ASSERT_STATE(gIT_Open);
#ifndef IT_UNICODE
    ASSERT(!wide);
#endif
    window = windowRef;
    table = window != 0 ? &window->variables : &gIT_DefaultHash;
    if (*table == 0) {
        flags = kVariablesFlags;
        THROW_IF((*table = HashCreate(flags)) == 0, kATErrNoMemory);
    }
#ifdef IT_UNICODE
    if (wide) {
        C2UStringCopySafe(wideKey, key, sizeof(wideKey), -1);
        while (HashRemoveUnicode(*table, wideKey))
            ;
        THROW_ERR(HashAppendUnicode(*table, wideKey, (unsigned short *)value));
    } else {
        THROW_IF((buffer = MemoryAllocate(C2UStringByteCount(value) + 2)) == 0, kATErrNoMemory);
        C2UStringCopySafe(buffer, value, -1, -1);
        C2UStringCopySafe(wideKey, key, sizeof(wideKey), -1);
        while (HashRemoveUnicode(*table, wideKey))
            ;
        THROW_ERR(HashAppendUnicode(*table, wideKey, buffer));
    }
done:
    if (buffer != 0)
        MemoryDeallocate(buffer);
    return err;
#else
    while (HashRemove(*table, key))
        ;
    THROW_ERR(HashAppend(*table, key, value));
done:
    return err;
#endif
}

// FUNCTION: EVNOVA 0x0051f0f2
AT_FUNC int32_t IT_ViewParamText(void *windowRef, const char *key, const char *value)
{
    return _IT_ViewParamText(windowRef, key, value, 0);
}
#endif

#ifdef IT_UNICODE
int32_t IT_ViewParamUnicode(WindowNode *window, const char *key, const unsigned short *value)
{
    return _IT_ViewParamText(window, key, (const char *)value, 1);
}
#endif

/* -7001 for a negative index, -7005 past the end, here and below */
// FUNCTION: EVNOVA 0x0051f109
#line 1901
AT_FUNC int32_t IT_ViewGetItemRect(void *windowRef, ULong index, ITRect *r)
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
#line 1927
    THROW_IF(control == 0, kATErrNotFound);
    *r = control->bounds;
done:
    return err;
}

// FUNCTION: EVNOVA 0x0051f16c
#line 2136
AT_FUNC int32_t IT_ViewGetItemEnabled(void *windowRef, ULong index, unsigned char *enabled)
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
#line 2162
    THROW_IF(control == 0, kATErrNotFound);
#line 2166
    THROW_ERR(_IT_ItemCallback(window, control, kMsgEnabled, 0, enabled));
done:
    return err;
}

// FUNCTION: EVNOVA 0x0051f1cc
#line 2250
AT_FUNC int32_t IT_ViewSetItemRect(void *windowRef, ULong index, ITRect *r)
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
#line 2277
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
#line 2289
        THROW_ERR(DT_AddInvalidRect(window->image, &area));
    }
#line 2294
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
#if NOVA_VER > 10008
    void **text = 0;
#endif
    ITControl *control = 0;
    ITRect area;

    ASSERT(windowRef != 0);
    ASSERT(title != 0);
    ASSERT((int32_t)index >= 0);
    THROW_IF((int32_t)index < 0, kATErrBadParameter);
    ASSERT_STATE(gIT_Open);
    ASSERT_STATE(gIT_CurrentView == 0);
    ASSERT_STATE(window->controls != 0);
#ifndef IT_UNICODE
    ASSERT(!wide);
#endif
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
#if NOVA_VER <= 10008
    THROW_ERR(_IT_ItemCallback(window, control, kMsgTitle, (void *)title, 0));
#else
#ifdef IT_UNICODE
    if (wide) {
        THROW_IF((text = IndirectInitialize(title, UnicodeGetByteCount((unsigned short *)title))) == 0,
                 kATErrNoMemory);
        THROW_ERR(IndirectInsertUnicodeTag(text));
    } else
#endif
    {
        THROW_IF((text = IndirectInitialize(title, StringGetLength(title))) == 0, kATErrNoMemory);
    }
    THROW_ERR(_IT_ItemCallback(window, control, kMsgTitle, text, 0));
#endif
    if (saved != 0) {
        THROW_ERR(DT_SetClipRegion(window->image, saved));
        DT_RegionDispose(saved);
        saved = 0;
    }
    THROW_ERR(_IT_ViewValidate(window));
done:
#if NOVA_VER > 10008
    if (text != 0)
        IndirectDeallocate(text);
#endif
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

#ifdef IT_UNICODE
int32_t IT_ViewSetItemTitleUnicode(void *windowRef, ULong index, const unsigned short *title)
{
    return _IT_ViewSetItemTitle(windowRef, index, (const char *)title, 1);
}
#endif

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
#ifdef IT_UNICODE
    if (wide) {
        ASSERT(IndirectIsUnicode(data, 0));
    } else {
        ASSERT(!IndirectIsUnicode(data, 0));
    }
#endif
    ASSERT_STATE(gIT_Open);
    ASSERT_STATE(gIT_CurrentView == 0);
    ASSERT_STATE(window->controls != 0);
#ifndef IT_UNICODE
    ASSERT(!wide);
#endif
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

#ifdef IT_UNICODE
int32_t IT_ViewSetItemDataUnicode(void *windowRef, ULong index, void **data)
{
    return _IT_ViewSetItemData(windowRef, index, data, 1);
}
#endif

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
#ifndef IT_UNICODE
    ASSERT(!wide);
#endif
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
#ifdef IT_UNICODE
    if (wide) {
        THROW_IF((data = IndirectInitialize(text, UnicodeGetByteCount((unsigned short *)text))) == 0,
                 kATErrNoMemory);
        THROW_ERR(IndirectInsertUnicodeTag(data));
    } else
#endif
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

#ifdef IT_UNICODE
int32_t IT_ViewSetItemUnicode(void *windowRef, ULong index, const unsigned short *text)
{
    return _IT_ViewSetItemText(windowRef, index, (const char *)text, 1);
}
#endif

// FUNCTION: EVNOVA 0x0051f35e
#line 2587
AT_FUNC int32_t IT_ViewSetItemVisible(void *windowRef, ULong index, unsigned char show)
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
#line 2610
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
#line 2626
        THROW_ERR(_IT_ViewMoveFocus(window, 1, 0, window->focus->control, 0));
#line 2630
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
#line 2669
AT_FUNC int32_t IT_ViewSetItemEnabled(void *windowRef, ULong index, unsigned char enable)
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
#line 2692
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
#line 2708
        THROW_ERR(_IT_ViewMoveFocus(window, 1, 0, window->focus->control, 0));
#line 2712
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
#line 2750
AT_FUNC int32_t IT_ItemHandlerInstall(void *windowRef, const char *name, ITControlProc proc)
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
    CHECK_WINDOWS(0);
#if NOVA_VER <= 10008
#line 2771
    THROW_IF((type = MemoryAllocate(sizeof(ControlType))) == 0, kATErrNoMemory);
    MemoryClear(type, sizeof(ControlType));
#else
    THROW_IF((type = MemoryAllocateClear(sizeof(ControlType))) == 0, kATErrNoMemory);
#endif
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
#line 2795
AT_FUNC ITControlProc IT_ItemHandlerLookup(void *windowRef, const char *name)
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
    CHECK_WINDOWS(0);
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
#line 2832
AT_FUNC unsigned char IT_ItemCallbackIsViewEnabled(void)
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
    CHECK_WINDOWS(0);
    ok = 1;
    for (w = gIT_CurrentView; ok && w != 0; w = w->parent)
        ok = w->enabled && w->visible;
    return ok;
}

// FUNCTION: EVNOVA 0x0051f884
#line 2890
AT_FUNC int32_t IT_ItemCallbackSoundEvent(int32_t event)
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
#line 2909
    THROW_ERR(_IT_ViewCallback(gIT_CurrentView, 0, gIT_CurrentItem, event));
done:
    return err;
}

// FUNCTION: EVNOVA 0x0051f8af
#line 2916
AT_FUNC int32_t IT_ItemCallbackGrabFocus(void *item)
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
    CHECK_WINDOWS(0);
    for (root = gIT_CurrentView; root->parent != 0; root = root->parent)
        ;
#line 2943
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
#line 2959
AT_FUNC int32_t IT_ItemCallbackDrawRect(void *unused, const ITRect *area)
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
#line 2980
    THROW_ERR(_IT_ViewHandleDraw(root, area, 0));
done:
    return err;
}

/* with `inherit' from the nearest enclosing element that has it, up to the window's INTERFACE */
// FUNCTION: EVNOVA 0x0051f955
#line 3062
AT_FUNC char *IT_ItemCallbackGetParam(const char *key, unsigned char inherit)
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
#line 3085
AT_FUNC int32_t IT_ItemCallbackGetImage(const char *name, ITImage **image, ITImage **mask,
                                        ITTransparent *trans)
{
    int32_t err;
    ITPreload *p;
    unsigned char created;
    unsigned char flag;
    WindowNode *root;
    void **data;

#ifdef IT_UNICODE
    err = 0;
    created = 0;
    data = 0;
    CHECK_WINDOWS(0);
    *image = 0;
    *mask = 0;
#else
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
    CHECK_WINDOWS(0);
#line 3122
    ASSERT_STATE(gIT_Open);

    ASSERT_STATE(gIT_CurrentView != 0);

    ASSERT_STATE(gIT_CurrentItem != 0);

    ASSERT_STATE(gIT_CurrentItem->element != 0);

    ASSERT_STATE(gIT_CurrentItem->element->attributes != 0);
    *image = 0;
    *mask = 0;
#endif
    DT_AlphaInfoDefaults(trans);
    for (root = gIT_CurrentView; root->parent != 0; root = root->parent)
        ;
    for (p = root->preloads; p != 0 && StringCompare(name, p->name) != 0; p = p->next)
        ;
    if (p == 0 || p->pending) {
#line 3145
        ASSERT_STATE(p == 0 || !p->pending || p->image == 0);
        if (p == 0) {
            created = 1;
#if NOVA_VER <= 10008
#line 3152
            THROW_IF((p = MemoryAllocate(StringGetLength(name) + sizeof(ITPreload))) == 0, kATErrNoMemory);
            MemoryClear(p, sizeof(ITPreload));
#else
            THROW_IF((p = MemoryAllocateClear(StringGetLength(name) + sizeof(ITPreload))) == 0,
                kATErrNoMemory);
#endif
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
#if NOVA_VER <= 10006
        p->stamp = SystemGetTime();
#else
        p->stamp = TimerGetElapsedSeconds();
#endif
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
AT_FUNC int32_t IT_ItemCallbackGetNumber(const char *s)
{
#if NOVA_VER > 10008
    unsigned char wide;

#ifdef IT_UNICODE
    wide = gIT_CurrentItem->element->wide;
#else
    wide = 0;
#endif
#endif
    return _IT_ParseAttributeGetNumber(wide, s);
}

// FUNCTION: EVNOVA 0x0051fb4c
AT_FUNC ITColor IT_ItemCallbackGetColor(const char *s)
{
#if NOVA_VER > 10008
    unsigned char wide;

#ifdef IT_UNICODE
    wide = gIT_CurrentItem->element->wide;
#else
    wide = 0;
#endif
#endif
    return _IT_ParseAttributeGetColor(wide, s);
}

#if NOVA_VER <= 10008
// WIN106: 0x00522e68
AT_FUNC ITRect IT_ItemCallbackGetRect(char *s)
{
    return _IT_ParseAttributeGetRect(0, s);
}
#endif

// FUNCTION: EVNOVA 0x0051fb5e
AT_FUNC unsigned char IT_ItemCallbackGetFlag(const char *s)
{
#if NOVA_VER > 10008
    unsigned char wide;

#ifdef IT_UNICODE
    wide = gIT_CurrentItem->element->wide;
#else
    wide = 0;
#endif
#endif
    return _IT_ParseAttributeGetFlag(wide, s);
}

#if NOVA_VER <= 10008
#line 3232
AT_FUNC int32_t IT_ItemCallbackGetAlign(void)
{
    char *value;
    ITElement *root;
    ITElement *center;
    ITElement *element;
    int32_t err;

    err = 0;
    value = 0;
    root = 0;
    element = 0;
    center = 0;
    ASSERT_STATE(gIT_Open);

    ASSERT_STATE(gIT_CurrentView != 0);

    ASSERT_STATE(gIT_CurrentItem != 0);

    ASSERT_STATE(gIT_CurrentItem->element != 0);

    ASSERT_STATE(gIT_CurrentItem->element->attributes != 0);
    root = gIT_CurrentView->source.interfaceElement;
    element = gIT_CurrentItem->element;


    ASSERT_STATE(root != 0);
    ASSERT_STATE(element != 0);
    center = _IT_ParseTreeFindParentTag(root, element, "CENTER");
    if (center != 0)
        root = center;
    value = _IT_ParseTreeFindAttribute(root, element, 0, "ALIGN", 1);
    return value != 0 ? _IT_ParseAttributeGetAlign(0, value) : 0;
}
#else

/* ALIGN is inherited up to the nearest CENTER or the INTERFACE; answers whether there was one */
// FUNCTION: EVNOVA 0x0051fb70
AT_FUNC unsigned char IT_ItemCallbackGetAlign(int32_t *align)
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
#ifdef IT_UNICODE
    wide = gIT_CurrentItem->element->wide;
#endif
    if (value != 0)
        *align = _IT_ParseAttributeGetAlign(wide, value);
    return AsByte(value != 0);
}
#endif

// FUNCTION: EVNOVA 0x0051fbed
#line 3280
AT_FUNC void IT_ItemCallbackGetFont(char **face, int32_t *size, int32_t *style, ITColor *color, char **href)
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
#line 3306
AT_FUNC char *IT_ItemCallbackGetNextRun(const char *after, char **face, int32_t *size, int32_t *style,
                                        ITColor *color,
#if NOVA_VER <= 10008
                                        char **href)
#else
                                        char **href, ULong *order)
#endif
{
    int32_t err = 0;
    int32_t e = 0;
    ITElement *root = 0;
    ITElement *node = 0;
    ITElement *element = 0;
#if NOVA_VER > 10008
    ITElement *parent = 0;
#endif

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
#if NOVA_VER > 10008
    if (order != 0)
        *order = 0;
#endif
    element = gIT_CurrentItem->element;
    node = after != 0 ? _IT_ParseTreeFindThisData(element, after) : element;
#line 3342
    ASSERT_STATE(node != 0);
    node = element->child ? _IT_ParseTreeFindNextData(element->child, node) : 0;
#line 3347
    ASSERT_STATE(node == 0 || node->attributes != 0);
    if (node != 0 && (face != 0 || size != 0 || style != 0 || color != 0 || href != 0)) {
        root = gIT_CurrentView->source.interfaceElement;


        ASSERT_STATE(root != 0);
        ASSERT_STATE(node != 0);
        _IT_ParseTreeGetFontAttributes(root, node, face, size, style, color, href);
    }
#if NOVA_VER > 10008
    if (node != 0 && order != 0) {
        root = gIT_CurrentView->source.interfaceElement;
        ASSERT_STATE(root != 0);
        ASSERT_STATE(node != 0);
        parent = PT_ParseTreeGetParent(root, node);
        ASSERT_STATE(parent != 0);
        *order = parent->order;
    }
#endif
    return node != 0 ? node->text : 0;
}

/* in document order; NULL past the last */
// FUNCTION: EVNOVA 0x0051fd3d
#line 3362
AT_FUNC ITElement *IT_ItemCallbackGetNextNode(ITElement *after, char **face, int32_t *size, int32_t *style,
        #if NOVA_VER <= 10008
                                ITColor *color, char **href)
#else
                        ITColor *color, char **href, ULong *order)
#endif
{
    int32_t err = 0;
    int32_t e = 0;
    ITElement *root = 0;
    ITElement *node = 0;
    ITElement *element = 0;
#if NOVA_VER > 10008
    ITElement *parent = 0;
#endif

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
#if NOVA_VER > 10008
    if (order != 0)
        *order = 0;
#endif
    element = gIT_CurrentItem->element;
    node = after != 0 ? after : element;
#line 3397
    ASSERT_STATE(node != 0);
    node = element->child ? PT_ParseTreeGetNext(element->child, node) : 0;
    if (node != 0 && (face != 0 || size != 0 || style != 0 || color != 0 || href != 0)) {
        root = gIT_CurrentView->source.interfaceElement;
#line 3404
        ASSERT_STATE(root != 0);
        ASSERT_STATE(node != 0);
        _IT_ParseTreeGetFontAttributes(root, node, face, size, style, color, href);
    }
#if NOVA_VER > 10008
    if (node != 0 && order != 0) {
        root = gIT_CurrentView->source.interfaceElement;
        ASSERT_STATE(root != 0);
        ASSERT_STATE(node != 0);
        parent = PT_ParseTreeGetParent(root, node);
        ASSERT_STATE(parent != 0);
        *order = parent->order;
    }
#endif
    return node;
}

#ifdef IT_UNICODE
ULong IT_ItemCallbackGetLanguageCount(void)
{
    WindowNode *w;
    ULong n;

    w = gIT_CurrentView;
    n = 1;
    if (w->localization != 0)
        n = PT_InterfaceCount(w->localization, w->path);
    return n;
}

int32_t IT_ItemCallbackGetLanguageIndex(char *code, unsigned short *name)
{
    WindowNode *w;
    int32_t index;

    w = gIT_CurrentView;
    index = 0;
    if (w->localization != 0) {
        PT_InterfaceLookup(w->localization, w->path, w->languageHint, 0, code, 0, name, &index);
    } else {
        if (code != 0)
            *code = 0;
        if (name != 0)
            UnicodeCopySafe(name, L"English", 512, -1);
    }
    return index;
}

unsigned char IT_ItemCallbackGetLanguageNameByIndex(ULong index, char *code)
{
    WindowNode *w;
    unsigned char found;

    found = 0;
    *code = 0;
    w = gIT_CurrentView;
    if (w->localization != 0) {
        if (PT_InterfaceIndex(w->localization, w->path, index, 0, code, 0, 0) == 0)
            found = 1;
    } else if (index == 0) {
        found = 1;
    }
    return found;
}

unsigned char IT_ItemCallbackGetLanguageTitleByIndex(ULong index, unsigned short *name)
{
    WindowNode *w;
    unsigned char found;

    found = 0;
    *name = 0;
    w = gIT_CurrentView;
    if (w->localization != 0) {
        if (PT_InterfaceIndex(w->localization, w->path, index, 0, 0, 0, name) == 0)
            found = 1;
    } else if (index == 0) {
        UnicodeCopySafe(name, L"English", 512, -1);
        found = 1;
    }
    return found;
}
#endif
