/* BUTTON, IMAGE and IMG */

#include "burgertypes.h"
#include "burgerplat.h"
#include "burger.h"
#include "ambrosia.h"
#include "win32.h"
#include "ittoolkit.h"

#define kFacesPerValue 3

typedef struct ITButtonFace {
    ITRect src;
    char name[256];
} ITButtonFace;

typedef struct ITButton {
    void **title;
    void **faces;                                /* kFacesPerValue a value */
    unsigned char isDefault;                     /* KEYS holds `+': Return presses it */
    unsigned char hover;
    unsigned char checkbox;
    unsigned char radio;
    ITRect bounds;
    int32_t value;
    int32_t face;
    unsigned char active;
    unsigned char visible;
    unsigned char enabled;                       /* it has an HREF or a SCRIPT */
    HWND control;                                /* the button's window */
} ITButton;

#define kFaceNormal         0
#define kFaceDim            1
#define kFaceLit            2
#define COPY_NAME(d, s) StringCopySafe((d), (s), sizeof(face.name))

/* for each IMAGE element inside, else for the control itself: SRC, DIM and LIT; a missing DIM or LIT shows
   the SRC face */
// FUNCTION: EVNOVA 0x0051c936
int32_t _IT_ButtonLoad(void *hwnd, void *dc, ITElement *element, void ***faces)
{
    int32_t err = 0;
    char *value = 0;
    ITElement *image = 0;
    ITButtonFace face;
    ITButtonFace normal;

    ASSERT(hwnd != 0);
    ASSERT(dc != 0);
    ASSERT(element != 0);
    ASSERT(faces != 0);
    *faces = 0;
    if (element->child != 0) {
        while ((image = _IT_ParseTreeFindNextTag(element->child, image, "IMAGE", AsByte(image != 0))) != 0) {
            if (image == element)
                continue;
            if (*faces == 0)
                THROW_IF((*faces = IndirectAllocate(0)) == 0, kATErrNoMemory);
            MemoryClear(&face, sizeof(face));
            if ((value = _IT_ParseTreeFindAttribute(element, image, 0, "SRC", 0)) != 0
                || (value = _IT_ParseTreeFindAttribute(element, element, 0, "SRC", 0)) != 0)
                COPY_NAME(face.name, value);
            if ((value = _IT_ParseTreeFindAttribute(element, image, 0, "SRC_RECT", 0)) != 0
                || (value = _IT_ParseTreeFindAttribute(element, element, 0, "SRC_RECT", 0)) != 0)
                face.src = _IT_ParseAttributeGetRect(element->wide, value);
            MemoryCopy(&normal, &face, sizeof(face));

            THROW_ERR(IndirectAppendData(*faces, &face, sizeof(face)));
            MemoryClear(&face, sizeof(face));
            if ((value = _IT_ParseTreeFindAttribute(element, image, 0, "DIM", 0)) != 0
                || (value = _IT_ParseTreeFindAttribute(element, element, 0, "DIM", 0)) != 0)
                COPY_NAME(face.name, value);
            else
                StringCopy(face.name, normal.name);
            if ((value = _IT_ParseTreeFindAttribute(element, image, 0, "DIM_RECT", 0)) != 0
                || (value = _IT_ParseTreeFindAttribute(element, element, 0, "DIM_RECT", 0)) != 0)
                face.src = _IT_ParseAttributeGetRect(element->wide, value);
            else
                face.src = normal.src;

            THROW_ERR(IndirectAppendData(*faces, &face, sizeof(face)));
            MemoryClear(&face, sizeof(face));
            if ((value = _IT_ParseTreeFindAttribute(element, image, 0, "LIT", 0)) != 0
                || (value = _IT_ParseTreeFindAttribute(element, element, 0, "LIT", 0)) != 0)
                COPY_NAME(face.name, value);
            else
                StringCopy(face.name, normal.name);
            if ((value = _IT_ParseTreeFindAttribute(element, image, 0, "LIT_RECT", 0)) != 0
                || (value = _IT_ParseTreeFindAttribute(element, element, 0, "LIT_RECT", 0)) != 0)
                face.src = _IT_ParseAttributeGetRect(element->wide, value);
            else
                face.src = normal.src;

            THROW_ERR(IndirectAppendData(*faces, &face, sizeof(face)));
        }
    }
    if (*faces == 0 && (value = _IT_ParseTreeFindAttribute(element, element, 0, "SRC", 0)) != 0) {

        THROW_IF((*faces = IndirectAllocate(0)) == 0, kATErrNoMemory);
        MemoryClear(&face, sizeof(face));
        COPY_NAME(face.name, value);
        if ((value = _IT_ParseTreeFindAttribute(element, element, 0, "SRC_RECT", 0)) != 0)
            face.src = _IT_ParseAttributeGetRect(element->wide, value);
        MemoryCopy(&normal, &face, sizeof(face));

        THROW_ERR(IndirectAppendData(*faces, &face, sizeof(face)));
        MemoryClear(&face, sizeof(face));
        if ((value = _IT_ParseTreeFindAttribute(element, element, 0, "DIM", 0)) != 0)
            COPY_NAME(face.name, value);
        else
            StringCopy(face.name, normal.name);
        if ((value = _IT_ParseTreeFindAttribute(element, element, 0, "DIM_RECT", 0)) != 0)
            face.src = _IT_ParseAttributeGetRect(element->wide, value);
        else
            face.src = normal.src;

        THROW_ERR(IndirectAppendData(*faces, &face, sizeof(face)));
        MemoryClear(&face, sizeof(face));
        if ((value = _IT_ParseTreeFindAttribute(element, element, 0, "LIT", 0)) != 0)
            COPY_NAME(face.name, value);
        else
            StringCopy(face.name, normal.name);
        if ((value = _IT_ParseTreeFindAttribute(element, element, 0, "LIT_RECT", 0)) != 0)
            face.src = _IT_ParseAttributeGetRect(element->wide, value);
        else
            face.src = normal.src;

        THROW_ERR(IndirectAppendData(*faces, &face, sizeof(face)));
    }
done:
    if (err != 0 && *faces != 0) {
        IndirectDeallocate(*faces);
        *faces = 0;
    }
    return err;
}

/* into `r' of `image', or of one made over `dc'; a missing face image draws a placeholder */
// FUNCTION: EVNOVA 0x0051ceb0
int32_t _IT_ButtonDraw(void *dc, void *image, ITRect *r, void **faces, ULong value,
                  ULong variant)
{
    int32_t err = 0;
    unsigned char made = 0;
    ITImage *picture = 0;
    ITImage *mask = 0;
    ULong count = 0;
    ITTransparent trans;
    ITButtonFace face;

    if (image == 0) {
        THROW_IF((image = DT_ContextCreateRaw(dc, 0)) == 0, kATErrNoMemory);
        made = 1;
    }
    if (faces != 0) {
        if ((count = IndirectGetSize(faces) / sizeof(ITButtonFace)) != 0
            && value * kFacesPerValue + variant < count) {
            MemoryCopy(&face, (ITButtonFace *)*faces + value * kFacesPerValue + variant,
                       sizeof(ITButtonFace));
            err = IT_ItemCallbackGetImage(face.name, &picture, &mask, &trans);
            if (err == kFTErrFileNotFound)
                err = 0;

            THROW_ERR(err);
        }
    }
    if (picture != 0) {
        if (DT_IsRectEmpty(&face.src))
            DT_ImageGetRect(picture, &face.src);

        THROW_ERR(DT_DrawImage(image, r, picture, mask, &trans, &face.src));
    } else {
        ITColor fore = { 0xff, 0xc0, 0x00, 0x00 };
        ITColor back = { 0xff, 0xff, 0xff, 0xff };
        ITColor frame = { 0xff, 0x00, 0x00, 0x00 };

        THROW_ERR(DT_SetFillAttributes(image, &fore, &back, gDT_PatternLtGray));
        THROW_ERR(DT_PaintRect(image, r));

        THROW_ERR(DT_SetLineAttributes(image, &frame, &back, gDT_PatternBlack, 1));
        THROW_ERR(DT_FrameRect(image, r));
        if (variant != kFaceNormal)
            THROW_ERR(DT_InvertRect(image, r));

        THROW_ERR(DT_ResetAttributes(image, 1, 1, 0, 0, 0));
    }
done:
    if (made && image != 0)
        DT_ContextDispose(image);
    return err;
}

// FUNCTION: EVNOVA 0x0051d0d3
int32_t IT_ButtonHandler(void *hwnd, void *dc, ITElement *element, void **data, ULong msg, void *a,
                          void *b)
{
    ITButton *button = *data;
    unsigned char wide = 0;
    int32_t err = 0;
    unsigned char update = 0;
    char *value;
    DTSysPoint pt;
    DTSysRect r;
    int32_t spare = 0; /* unused */
    char text[256];
    POINT origin;
    ITInputEvent event;

    ASSERT(data != 0);
    ASSERT(*data != 0);

    if (msg == kMsgCreate)
        ASSERT_STATE(IndirectGetSize(data) == 0);
    if (msg != kMsgCreate)
        ASSERT_STATE(IndirectGetSize(data) != 0);
    switch (msg) {
    case kMsgCreate:

        THROW_ERR(IndirectSetSize(data, sizeof(ITButton)));
        IndirectSetLock(data, 1);
        button = *data;
        MemoryClear(*data, sizeof(ITButton));
        THROW_IF((button->title = IndirectAllocate(0)) == 0, kATErrNoMemory);
        button->checkbox = 0;
        button->radio = 0;
        button->enabled = 0;
        button->visible = 1;
        button->active = 1;
        button->value = 0;
        button->face = kFaceNormal;
        if ((value = IT_ItemCallbackGetParam("KIND", 0)) != 0) {
            String2UpperCopySafe(text, value, sizeof(text));
            if (StringCompare(text, "CHECKBOX") == 0 || StringCompare(text, "CHECK") == 0)
                button->checkbox = 1;
            if (StringCompare(text, "RADIOBUTTON") == 0 || StringCompare(text, "RADIO") == 0)
                button->radio = 1;
        }
        if ((value = IT_ItemCallbackGetParam("VALUE", 0)) != 0)
            button->value = IT_ItemCallbackGetNumber(value);
        if ((value = IT_ItemCallbackGetParam("HREF", 0)) != 0
            || (value = IT_ItemCallbackGetParam("SCRIPT", 0)) != 0)
            button->enabled = 1;
        if ((value = IT_ItemCallbackGetParam("KEYS", 0)) != 0 && StringFindDelimiter(value, "+") != 0)
            button->isDefault = 1;
        if (IT_ItemCallbackGetFlag("HOVER")) /* BUG: the attribute's name for its value: always 1 */
            button->hover = 1;
        break;
    case kMsgOpen:
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);

        ASSERT_STATE(button->control == 0);
        THROW_ERR(_IT_ButtonLoad(hwnd, dc, element, &button->faces));
        if (button->faces == 0) {
            ULong style = 0;
            ULong length;

            if (button->checkbox)
                style = BS_CHECKBOX;
            if (button->radio)
                style = BS_RADIOBUTTON;
            length = IndirectGetSize(button->title) + 1;
            if (length > kTextMax - 1)
                length = kTextMax - 1;
            StringCopySafe(text, *button->title, length);
            if ((button->control = CreateWindowExA(0, "BUTTON", text,
                                            style | (WS_CHILD | WS_VISIBLE) |
                                            ((!button->checkbox && !button->radio &&
                                              button->isDefault) ? BS_DEFPUSHBUTTON : 0),
                                            button->bounds.left, button->bounds.top,
                                            button->bounds.right - button->bounds.left,
                                            button->bounds.bottom - button->bounds.top, hwnd, 0,
                                            (HINSTANCE)GetWindowLongA(hwnd, GWL_HINSTANCE), 0)) == 0)
                THROW_AS(GetLastError(), kITErrUnexpected);
            if (button->checkbox || button->radio)
                SendMessageA(button->control, BM_SETCHECK, button->value != 0 ? 1 : 0, 0);
            update = 1;
        }
        break;
    case kMsgClose:
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        if (button->control != 0)
            DestroyWindow(button->control);
        button->control = 0;
        if (button->faces != 0) {
            IndirectDeallocate(button->faces);
            button->faces = 0;
        }
        break;
    case kMsgDispose:
        if (button->title != 0) {
            IndirectDeallocate(button->title);
            button->title = 0;
        }
        IndirectSetLock(data, 0);
        TRACE_ERR(IndirectSetSize(data, 0));
        break;
    case kMsgHitTest:
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        ASSERT(a != 0);
        ASSERT(b != 0);
        if (button->faces == 0) {

            ASSERT_STATE(button->control != 0);
            if (button->control == a)
                *(unsigned char *)b = 1;
        }
        break;
    case kMsgClick:
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        ASSERT(a != 0);
        ASSERT(b != 0);
        CopyDT_2SysPoint(&pt, &((ITInputEvent *)a)->where);
        if (button->faces != 0) {
            *(unsigned char *)b = DT_IsPointInRect(&((ITInputEvent *)a)->where, &button->bounds);
        } else {
            ASSERT_STATE(button->control != 0);
            if (IsWindowVisible(button->control) && button->control == ChildWindowFromPoint(hwnd, pt))
                *(unsigned char *)b = 1;
        }
        break;
    case kMsgPaint:
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        if (button->faces != 0) {

            THROW_ERR(_IT_ButtonDraw(dc, 0, &button->bounds, button->faces, button->value,
                             button->enabled && IT_ItemCallbackIsViewEnabled() ? button->face : kFaceDim));
        } else {

            ASSERT_STATE(button->control != 0);
            if (button->control != 0) {
                void *windowDC = GetDC(hwnd);

                SetViewportOrgEx(dc, button->bounds.left, button->bounds.top, &origin);
                SendMessageA(button->control, dc == windowDC ? WM_PAINT : WM_PRINT,
                             (unsigned int)dc, PRF_CHECKVISIBLE | PRF_CLIENT);
                SetViewportOrgEx(dc, origin.x, origin.y, &origin);
                ReleaseDC(hwnd, windowDC);
            }
        }
        break;
    case kMsgIdle:
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        if (button->faces == 0)
            ASSERT_STATE(button->control != 0);
        break;
    case kMsgUnsent:
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        if (button->faces == 0)
            ASSERT_STATE(button->control != 0);
        break;
    case kMsgTrack:
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        ASSERT(a != 0);
        ASSERT(b != 0);
        CopyDT_2SysPoint(&pt, &((ITInputEvent *)a)->where);
        if (button->faces == 0) {
            ASSERT_STATE(button->control != 0);
        } else if (button->enabled && IT_ItemCallbackIsViewEnabled()) {
            unsigned char prev;
            unsigned char now;

            IT_ItemCallbackSoundEvent(kViewEventPressed);
            button->face = kFaceLit;
            THROW_ERR(IT_ItemCallbackDrawRect(dc, &button->bounds));
            for (prev = now = 1; InputReadMouseState(hwnd, &event) && (event.modifiers & kModStillDown);
                 prev = now) {
                now = DT_IsPointInRect(&event.where, &button->bounds);
                if (now != prev) {
                    button->face = now ? kFaceLit : kFaceNormal;

                    THROW_ERR(IT_ItemCallbackDrawRect(dc, &button->bounds));
                    IT_ItemCallbackSoundEvent(now ? kViewEventEntered : kViewEventLeft);
                }
            }

            IT_ItemCallbackSoundEvent(kViewEventReleased);
            if (now) {
                button->face = kFaceNormal;

                THROW_ERR(IT_ItemCallbackDrawRect(dc, &button->bounds));
                *(unsigned char *)b = 1;
            }
        }
        break;
    case kMsgKey:

        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        ASSERT(a != 0);
        ASSERT(b != 0);

        ASSERT_STATE(button->control != 0);
        break;
    case kMsgPress:
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        if (button->faces == 0) {
            ASSERT_STATE(button->control != 0);
            SendMessageA(button->control, BM_SETSTATE, 1, 0);
            SystemWait(kPressMs);
            SendMessageA(button->control, BM_SETSTATE, 0, 0);
        } else if (button->enabled && IT_ItemCallbackIsViewEnabled()) {
            IT_ItemCallbackSoundEvent(kViewEventPressed);
            THROW_ERR(_IT_ButtonDraw(dc, 0, &button->bounds, button->faces, button->value, kFaceLit));
            SystemWait(kPressMs);
            IT_ItemCallbackSoundEvent(kViewEventReleased);
            THROW_ERR(_IT_ButtonDraw(dc, 0, &button->bounds, button->faces, button->value, kFaceNormal));
        }
        break;
    case kMsgCursor:
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        ASSERT(a != 0);
        ASSERT(b != 0);
        if (button->faces != 0 && button->visible && button->enabled)
            *(short *)b = IDC_HAND;
        else
            *(short *)b = 0;
        break;
    case kMsgEdit + kEditUndo:
    case kMsgEdit + kEditCut:
    case kMsgEdit + kEditCopy:
    case kMsgEdit + kEditPaste:
    case kMsgEdit + kEditClear:
    case kMsgEdit + kEditSelectAll:

        ASSERT(hwnd != 0);
        ASSERT(dc != 0);

        ASSERT_STATE(button->control != 0);
        break;
    case kMsgActivate:
    case kMsgDeactivate:
        button->active = AsByte(msg == kMsgActivate);
        if (button->control != 0)
            update = 1;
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
        *(ITRect *)b = button->bounds;
        break;
    case kMsgBounds:
        ASSERT(a != 0);
        button->bounds = *(ITRect *)a;
        CopyDT_2SysRect(&r, &button->bounds);
        if (button->control != 0)
            THROW_IF_AS(!MoveWindow(button->control, r.left, r.top, r.right - r.left, r.bottom - r.top, 1),
                GetLastError(), kITErrUnexpected);
        break;
    case kMsgGetTitle:
        ASSERT(b != 0);
        ASSERT_STATE(button->title != 0);
        THROW_ERR(IndirectReplace(b, button->title));
        break;
    case kMsgTitle:

        ASSERT(a != 0);
        ASSERT_STATE(button->title != 0);
        THROW_ERR(IndirectReplace(button->title, a));
        if (button->control != 0) {
            ULong length = IndirectGetSize(button->title) + 1;

            if (length > kTextMax - 1)
                length = kTextMax - 1;
            StringCopySafe(text, *button->title, length);
            THROW_IF_AS(!SetWindowTextA(button->control, text), GetLastError(), kITErrUnexpected);
        }
        break;
    case kMsgGetText: {
        int32_t number;
        char digits[256];

        ASSERT(b != 0);

        THROW_ERR(IT_ButtonHandler(hwnd, dc, element, data, kMsgGetValue, 0, &number));
        if (button->control != 0) {
            StringFromNumber(digits, number);
            THROW_ERR(IndirectReplaceData(b, digits, StringGetLength(digits)));
        } else
            THROW_ERR(IndirectSetSize(b, 0));
        break;
    }
    case kMsgSetText:

        ASSERT(a != 0);

        THROW(kATErrUnsupported);
        break;
    case kMsgGetValue:

        ASSERT(b != 0);
        *(int32_t *)b = button->value;
        if (button->control != 0)
            *(int32_t *)b = SendMessageA(button->control, BM_GETCHECK, 0, 0) == BST_CHECKED ? 1 : 0;
        break;
    case kMsgSetValue:
        button->value = (int32_t)a;
        if (button->control != 0) {
            SendMessageA(button->control, BM_SETCHECK, button->value != 0 ? 1 : 0, 0);
        }
        break;
    case kMsgVisible:
        ASSERT(b != 0);
        *(unsigned char *)b = button->visible;
        break;
    case kMsgShow:
        button->visible = AsByte(a != 0);
        if (button->control != 0)
            ShowWindow(button->control, button->visible ? SW_SHOW : SW_HIDE);
        break;
    case kMsgEnabled:
        ASSERT(b != 0);
        *(unsigned char *)b = button->enabled;
        break;
    case kMsgEnable:
        button->enabled = AsByte(a != 0);
        if (button->control != 0)
            update = 1;
        break;
    case kMsgGetFore:
    case kMsgGetBack:
        ASSERT(a != 0);
        ASSERT(b != 0);
        break;
    case kMsgFore:
    case kMsgBack:
        ASSERT(a != 0);
        ASSERT(b != 0);
        break;
    }
    if (update) {
        if (!button->active)
            EnableWindow(button->control, 0);
        else if (!button->enabled || !IT_ItemCallbackIsViewEnabled())
            EnableWindow(button->control, 0);
        else
            EnableWindow(button->control, 1);
    }
done:
    return err;
}
