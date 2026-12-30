// COMPILE: -opt level=2,intrinsics,space -enum min -align 8 -Cpp_exceptions off
// COMPILER: mwccsym2 2.4.7 build 335 + MSL 2001
// COMPILE-WHY: AmbrosiaTools' line
/* BUTTON, IMAGE and IMG */

#include "burgertypes.h"
#include "burgerplat.h"
#include "burger.h"
#include "ambrosia.h"
#if TARGET_OS_MAC
#include <Appearance.h>
#include <ControlDefinitions.h>
#include "../mac/at/atplatmac.h"
#else
#include "win32.h"
#endif
#include "ittoolkit.h"

#define kFacesPerValue 3

typedef struct ITButtonFace {
    ITRect src;
    char name[256];
} ITButtonFace;

typedef struct ITButton {
#if NOVA_VER <= 10008
    char title[256];
#else
    void **title;
#endif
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
#if TARGET_OS_MAC
    ControlHandle control;
#else
    HWND control;                                /* the button's window */
#endif
} ITButton;

#define kFaceNormal         0
#define kFaceDim            1
#define kFaceLit            2
#if TARGET_OS_MAC

#if TARGET_API_MAC_CARBON
#define SET_HILITE(part, retry) do { \
        Boolean shown = IsControlVisible(button->control); \
        HiliteControl(button->control, (part)); \
        if ((UInt16)GetControlHilite(button->control) != (part)) { \
            TRACE_MSG(retry); \
            HiliteControl(button->control, (part)); \
        } \
        if (shown) \
            SetControlVisibility(button->control, true, false); \
    } while (0)
#define FLUSH_PORT(port) do { \
        if (QDIsPortBuffered(port)) { \
            void *region = DT_RegionCreate(); \
            if (region != 0) \
                DT_SetRegionRect(region, &button->bounds); \
            QDFlushPortBuffer(port, region); \
            if (region != 0) \
                DT_RegionDispose(region); \
        } \
    } while (0)
#else
#define SET_HILITE(part, retry) ((*button->control)->contrlHilite = (part))
#define FLUSH_PORT(port)
#endif
#endif
#ifdef IT_UNICODE
#define COPY_NAME(d, s) do { \
        if (element->wide) \
            U2CStringCopySafe((d), (const unsigned short *)(s), sizeof(face.name), -1); \
        else \
            StringCopySafe((d), (s), sizeof(face.name)); \
    } while (0)
#else
#define COPY_NAME(d, s) StringCopySafe((d), (s), sizeof(face.name))
#endif

/* for each IMAGE element inside, else for the control itself: SRC, DIM and LIT; a missing DIM or LIT shows
   the SRC face */
// FUNCTION: EVNOVA 0x0051c936
#line 30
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
#line 56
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
#line 151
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
#line 198
            THROW_ERR(DT_InvertRect(image, r));

        THROW_ERR(DT_ResetAttributes(image, 1, 1, 0, 0, 0));
    }
done:
    if (made && image != 0)
        DT_ContextDispose(image);
    return err;
}

// FUNCTION: EVNOVA 0x0051d0d3
#line 198
AT_FUNC int32_t IT_ButtonHandler(void *hwnd, void *dc, ITElement *element, void **data, ULong msg, void *a,
                          void *b)
{
    ITButton *button = *data;
#ifdef IT_UNICODE
    unsigned char wide = element->wide;
#elif !TARGET_OS_MAC && NOVA_VER > 10006
    unsigned char wide = 0;
#endif
    int32_t err = 0;
    unsigned char update = 0;
    char *value;
    DTSysPoint pt;
    DTSysRect r;
#if TARGET_OS_MAC
    CGrafPtr savedPort;
    GDHandle savedDevice;
#if !TARGET_API_MAC_CARBON
    void *owner;
#endif
    void *procs;
#if NOVA_VER > 10008
    char text[256];
#endif
    Str255 name;
#if TARGET_API_MAC_CARBON && NOVA_VER > 10008
    CFStringRef string = 0;
#endif
#else
    int32_t spare = 0; /* unused */
#endif
#if !TARGET_OS_MAC && NOVA_VER > 10008
    char text[256];
#endif
#if !TARGET_OS_MAC
    POINT origin;
#endif
    ITInputEvent event;

    ASSERT(data != 0);
    ASSERT(*data != 0);


    if (msg == kMsgCreate)
        ASSERT_STATE(IndirectGetSize(data) == 0);
    if (msg != kMsgCreate)
        ASSERT_STATE(IndirectGetSize(data) != 0);
#if TARGET_OS_MAC
    GetGWorld(&savedPort, &savedDevice);
    if (dc != 0)
        SetGWorld(dc, GetMainDevice());
#endif
    switch (msg) {
    case kMsgCreate:





        THROW_ERR(IndirectSetSize(data, sizeof(ITButton)));
        IndirectSetLock(data, 1);
        button = *data;
        MemoryClear(*data, sizeof(ITButton));
#if NOVA_VER > 10008
        THROW_IF((button->title = IndirectAllocate(0)) == 0, kATErrNoMemory);
#endif
        button->checkbox = 0;
        button->radio = 0;
        button->enabled = 0;
        button->visible = 1;
        button->active = 1;
        button->value = 0;
        button->face = kFaceNormal;
        if ((value = IT_ItemCallbackGetParam("KIND", 0)) != 0) {
#if NOVA_VER <= 10008
            String2Upper(value);
            if (StringCompare(value, "CHECKBOX") == 0 || StringCompare(value, "CHECK") == 0)
                button->checkbox = 1;
            if (StringCompare(value, "RADIOBUTTON") == 0 || StringCompare(value, "RADIO") == 0)
                button->radio = 1;
#else
#ifdef IT_UNICODE
            if (wide)
                value = U2CStringCopySafe(text, (const unsigned short *)value,
                                                  sizeof(text), -1);
#endif
            String2UpperCopySafe(text, value, sizeof(text));
            if (StringCompare(text, "CHECKBOX") == 0 || StringCompare(text, "CHECK") == 0)
                button->checkbox = 1;
            if (StringCompare(text, "RADIOBUTTON") == 0 || StringCompare(text, "RADIO") == 0)
                button->radio = 1;
#endif
        }
        if ((value = IT_ItemCallbackGetParam("VALUE", 0)) != 0)
            button->value = IT_ItemCallbackGetNumber(value);
        if ((value = IT_ItemCallbackGetParam("HREF", 0)) != 0
            || (value = IT_ItemCallbackGetParam("SCRIPT", 0)) != 0)
            button->enabled = 1;
#ifdef IT_UNICODE
        if ((value = IT_ItemCallbackGetParam("KEYS", 0)) != 0) {
            if (wide)
                value = U2CStringCopySafe(text, (const unsigned short *)value,
                                                  sizeof(text), -1);
            if (StringFindDelimiter(value, "+") != 0)
                button->isDefault = 1;
        }
#else
        if ((value = IT_ItemCallbackGetParam("KEYS", 0)) != 0 && StringFindDelimiter(value, "+") != 0)
            button->isDefault = 1;
#endif
        if (IT_ItemCallbackGetFlag("HOVER")) /* BUG: the attribute's name for its value: always 1 */
            button->hover = 1;
        break;
    case kMsgOpen:
#line 295
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);




        ASSERT_STATE(button->control == 0);
#line 310
        THROW_ERR(_IT_ButtonLoad(hwnd, dc, element, &button->faces));
        if (button->faces == 0) {
#if TARGET_OS_MAC
            int32_t kind = pushButProc;
            ULong maximum = 0;

            if (button->checkbox) {
                kind = checkBoxProc;
                maximum = 1;
            }
            if (button->radio) {
                kind = radioButProc;
                maximum = 1;
            }
#if NOVA_VER <= 10008
            C2PStringCopy(name, button->title);
#else
#if TARGET_API_MAC_CARBON
            name[0] = 0;
            if (!IndirectIsUnicode(button->title, 0))
#endif
            {
                ULong length = IndirectGetSize(button->title) + 1;

                if (length > kTextMax - 1)
                    length = kTextMax - 1;
                StringCopySafe(text, *button->title, length);
                C2PStringCopy(name, text);
            }
#endif
            CopyDT_2SysRect(&r, &button->bounds);
            if (button->value > maximum)
                button->value = maximum;
#line 321
            THROW_IF((button->control = NewControl(hwnd, &r, name, button->visible, button->value, 0, maximum, kind, 0)) == 0, kATErrNoMemory);
#if TARGET_API_MAC_CARBON && NOVA_VER > 10008
            if (IndirectIsUnicode(button->title, 0)) {
                THROW_IF((string = CFStringCreateFromIndirect(button->title)) == 0, kATErrNoMemory);
                TRACE_ERR(SetControlTitleWithCFString(button->control, string));
                CFRelease(string);
                string = 0;
            }
#endif
            if (button->isDefault && !button->checkbox && !button->radio && gIT_Appearance) {
                Boolean flag = 1;
#if TARGET_API_MAC_CARBON || TARGET_CPU_68K
#line 328
                TRACE_ERR(SetControlData(button->control, 0, kControlPushButtonDefaultTag, sizeof(flag), &flag));
#else
                TRACE_ERR((*gIT_SetControlData)(button->control, 0, kControlPushButtonDefaultTag,
                                                sizeof(flag), &flag));
#endif
            }
#else
            ULong style = 0;
#if NOVA_VER > 10006
            ULong length;
#endif

            if (button->checkbox)
                style = BS_CHECKBOX;
            if (button->radio)
                style = BS_RADIOBUTTON;
#if NOVA_VER <= 10006
            if ((button->control = CreateWindowExA(0, "BUTTON", button->title,
#else
            length = IndirectGetSize(button->title) + 1;
            if (length > kTextMax - 1)
                length = kTextMax - 1;
            StringCopySafe(text, *button->title, length);
            if ((button->control = CreateWindowExA(0, "BUTTON", text,
#endif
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
#endif
            update = 1;
        }
        break;
    case kMsgClose:
#line 362
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        if (button->control != 0)
#if TARGET_OS_MAC
            DisposeControl(button->control);
#else
            DestroyWindow(button->control);
#endif
        button->control = 0;
        if (button->faces != 0) {
            IndirectDeallocate(button->faces);
            button->faces = 0;
        }
        break;
    case kMsgDispose:
#if NOVA_VER > 10008
        if (button->title != 0) {
            IndirectDeallocate(button->title);
            button->title = 0;
        }
#endif
        IndirectSetLock(data, 0);
        TRACE_ERR(IndirectSetSize(data, 0));
        break;
    case kMsgHitTest:
#line 393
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
#line 422
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        ASSERT(a != 0);
        ASSERT(b != 0);
        CopyDT_2SysPoint(&pt, &((ITInputEvent *)a)->where);
        if (button->faces != 0) {
            *(unsigned char *)b = DT_IsPointInRect(&((ITInputEvent *)a)->where, &button->bounds);
        } else {
#line 438
            ASSERT_STATE(button->control != 0);
#if TARGET_OS_MAC
            if (TestControl(button->control, pt) != 0)
                *(unsigned char *)b = 1;
#else
            if (IsWindowVisible(button->control) && button->control == ChildWindowFromPoint(hwnd, pt))
                *(unsigned char *)b = 1;
#endif
        }
        break;
    case kMsgPaint:
#line 460
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        if (button->faces != 0) {



            THROW_ERR(_IT_ButtonDraw(dc, 0, &button->bounds, button->faces, button->value,
                             button->enabled && IT_ItemCallbackIsViewEnabled() ? button->face : kFaceDim));
        } else {


#if TARGET_OS_MAC
            ASSERT_STATE(button->control != 0);
#if TARGET_API_MAC_CARBON
            procs = GetPortGrafProcs(dc);
            SetPortGrafProcs(dc, &gIT_EraseProcs);
            DrawControlInCurrentPort(button->control);
            SetPortGrafProcs(dc, procs);
#else
            owner = (*button->control)->contrlOwner;
            (*button->control)->contrlOwner = dc;
            procs = ((CGrafPtr)dc)->grafProcs;
            ((CGrafPtr)dc)->grafProcs = &gIT_EraseProcs;
            Draw1Control(button->control);
            ((CGrafPtr)dc)->grafProcs = procs;
            (*button->control)->contrlOwner = owner;
#endif
#else
            ASSERT_STATE(button->control != 0);
            if (button->control != 0) {
                void *windowDC = GetDC(hwnd);

                SetViewportOrgEx(dc, button->bounds.left, button->bounds.top, &origin);
                SendMessageA(button->control, dc == windowDC ? WM_PAINT : WM_PRINT,
                             (unsigned int)dc, PRF_CHECKVISIBLE | PRF_CLIENT);
                SetViewportOrgEx(dc, origin.x, origin.y, &origin);
                ReleaseDC(hwnd, windowDC);
            }
#endif
        }
        break;
    case kMsgIdle:
#line 516
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        if (button->faces == 0)
#line 525
            ASSERT_STATE(button->control != 0);
        break;
    case kMsgUnsent:
#line 539
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        if (button->faces == 0)
#line 548
            ASSERT_STATE(button->control != 0);
        break;
    case kMsgTrack:
#line 562
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        ASSERT(a != 0);
        ASSERT(b != 0);
        CopyDT_2SysPoint(&pt, &((ITInputEvent *)a)->where);
        if (button->faces == 0) {
#line 574
            ASSERT_STATE(button->control != 0);
#if TARGET_OS_MAC
            if (TrackControl(button->control, pt, 0) != 0)
                *(unsigned char *)b = 1;
#endif
        } else if (button->enabled && IT_ItemCallbackIsViewEnabled()) {
            unsigned char prev;
            unsigned char now;

            IT_ItemCallbackSoundEvent(kViewEventPressed);
            button->face = kFaceLit;
#line 591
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
#line 643
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        if (button->faces == 0) {
#if TARGET_OS_MAC
            short hilite;



            ASSERT_STATE(button->control != 0);
#if TARGET_API_MAC_CARBON
            hilite = GetControlHilite(button->control);
#else
            hilite = (*button->control)->contrlHilite;
#endif
            HiliteControl(button->control, kControlButtonPart);
            SystemWait(kPressMs);
            HiliteControl(button->control, hilite);
#else
            ASSERT_STATE(button->control != 0);
            SendMessageA(button->control, BM_SETSTATE, 1, 0);
            SystemWait(kPressMs);
            SendMessageA(button->control, BM_SETSTATE, 0, 0);
#endif
        } else if (button->enabled && IT_ItemCallbackIsViewEnabled()) {
            IT_ItemCallbackSoundEvent(kViewEventPressed);
#line 674
            THROW_ERR(_IT_ButtonDraw(dc, 0, &button->bounds, button->faces, button->value, kFaceLit));
#if TARGET_OS_MAC
            FLUSH_PORT(dc);
#endif
            SystemWait(kPressMs);
            IT_ItemCallbackSoundEvent(kViewEventReleased);
#line 686
            THROW_ERR(_IT_ButtonDraw(dc, 0, &button->bounds, button->faces, button->value, kFaceNormal));
#if TARGET_OS_MAC
            FLUSH_PORT(dc);
#endif
        }
        break;
    case kMsgCursor:
#line 703
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        ASSERT(a != 0);
        ASSERT(b != 0);
#if NOVA_VER > 10006
        if (button->faces != 0 && button->visible && button->enabled)
            *(short *)b = kCursorHand;
        else
#endif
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
#line 757
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        ASSERT(b != 0);
        break;
    case kMsgFocus:
#line 771
        ASSERT(hwnd != 0);
        ASSERT(dc != 0);
        break;
    case kMsgGetBounds:
#line 785
        ASSERT(b != 0);
        *(ITRect *)b = button->bounds;
        break;
    case kMsgBounds:
#line 796
        ASSERT(a != 0);
        button->bounds = *(ITRect *)a;
        CopyDT_2SysRect(&r, &button->bounds);
#if TARGET_OS_MAC
        if (button->control != 0) {
#if TARGET_API_MAC_CARBON
            Boolean shown = IsControlVisible(button->control);
            if (shown)
                SetControlVisibility(button->control, false, false);
            SetControlBounds(button->control, &r);
            if (shown)
                SetControlVisibility(button->control, true, false);
#else
            (*button->control)->contrlRect = r;
#endif
        }
#else
        if (button->control != 0)
            THROW_IF_AS(!MoveWindow(button->control, r.left, r.top, r.right - r.left, r.bottom - r.top, 1),
                GetLastError(), kITErrUnexpected);
#endif
        break;
    case kMsgGetTitle:
#line 828
        ASSERT(b != 0);
#if NOVA_VER <= 10008
        StringCopySafe(b, button->title, sizeof(button->title));
#else
        ASSERT_STATE(button->title != 0);
        THROW_ERR(IndirectReplace(b, button->title));
#endif
        break;
    case kMsgTitle:



        ASSERT(a != 0);
#if NOVA_VER <= 10008
        StringCopySafe(button->title, a, sizeof(button->title));
#if TARGET_OS_MAC
        if (button->control != 0) {
#if TARGET_API_MAC_CARBON
            Str255 newName;
            Boolean shown = IsControlVisible(button->control);
            if (shown)
                SetControlVisibility(button->control, false, false);
            SetControlTitle(button->control, C2PStringCopy(newName, button->title));
            if (shown)
                SetControlVisibility(button->control, true, false);
#else
            C2PStringCopy((*button->control)->contrlTitle, button->title);
#endif
        }
#else
        if (button->control != 0)
            THROW_IF_AS(!SetWindowTextA(button->control, button->title), GetLastError(), kITErrUnexpected);
#endif
#else
        ASSERT_STATE(button->title != 0);
        THROW_ERR(IndirectReplace(button->title, a));
        if (button->control != 0) {
#if TARGET_OS_MAC
#if TARGET_API_MAC_CARBON
            Boolean shown = IsControlVisible(button->control);
            if (shown)
                SetControlVisibility(button->control, false, false);
            if (IndirectIsUnicode(button->title, 0)) {
                THROW_IF((string = CFStringCreateFromIndirect(button->title)) == 0, kATErrNoMemory);
                TRACE_ERR(SetControlTitleWithCFString(button->control, string));
                CFRelease(string);
                string = 0;
            } else {
                ULong length = IndirectGetSize(button->title) + 1;

                if (length > kTextMax - 1)
                    length = kTextMax - 1;
                StringCopySafe(text, *button->title, length);
                SetControlTitle(button->control, C2PStringCopy(name, text));
            }
            if (shown)
                SetControlVisibility(button->control, true, false);
#else
            ULong length = IndirectGetSize(button->title) + 1;

            if (length > kTextMax - 1)
                length = kTextMax - 1;
            StringCopySafe(text, *button->title, length);
            C2PStringCopy((*button->control)->contrlTitle, text);
#endif
#else
            ULong length = IndirectGetSize(button->title) + 1;

            if (length > kTextMax - 1)
                length = kTextMax - 1;
            StringCopySafe(text, *button->title, length);
            THROW_IF_AS(!SetWindowTextA(button->control, text), GetLastError(), kITErrUnexpected);
#endif
        }
#endif
        break;
    case kMsgGetText: {
        int32_t number;
        char digits[256];

#line 875
        ASSERT(b != 0);



        THROW_ERR(IT_ButtonHandler(hwnd, dc, element, data, kMsgGetValue, 0, &number));
        if (button->control != 0) {
            StringFromNumber(digits, number);
#line 891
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
#if TARGET_OS_MAC
            *(int32_t *)b = GetControlValue(button->control);
#else
            *(int32_t *)b = SendMessageA(button->control, BM_GETCHECK, 0, 0) == BST_CHECKED ? 1 : 0;
#endif
        break;
    case kMsgSetValue:
        button->value = (int32_t)a;
        if (button->control != 0) {
#if TARGET_OS_MAC
#if TARGET_API_MAC_CARBON
            Boolean shown = IsControlVisible(button->control);
            if (shown)
                SetControlVisibility(button->control, false, false);
            SetControlValue(button->control, button->value != 0 ? 1 : 0);
            if (shown)
                SetControlVisibility(button->control, true, false);
#else
            (*button->control)->contrlValue = button->value ? 1 : 0;
#endif
#else
            SendMessageA(button->control, BM_SETCHECK, button->value != 0 ? 1 : 0, 0);
#endif
        }
        break;
    case kMsgVisible:
#line 957
        ASSERT(b != 0);
        *(unsigned char *)b = button->visible;
        break;
    case kMsgShow:
        button->visible = AsByte(a != 0);
        if (button->control != 0)
#if !TARGET_OS_MAC
            ShowWindow(button->control, button->visible ? SW_SHOW : SW_HIDE);
#elif TARGET_API_MAC_CARBON
            SetControlVisibility(button->control, button->visible, false);
#else
            (*button->control)->contrlVis = button->visible ? 0xff : 0;
#endif
        break;
    case kMsgEnabled:
#line 987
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
#line 1012
        ASSERT(a != 0);
        ASSERT(b != 0);
        break;
    case kMsgFore:
    case kMsgBack:
#line 1024
        ASSERT(a != 0);
        ASSERT(b != 0);
        break;
    }
    if (update) {
#if TARGET_OS_MAC
        if (!button->active)
#line 1043
            SET_HILITE(kControlInactivePart, "Retrying HiliteControl(kControlInactivePart)");
        else if (!button->enabled || !IT_ItemCallbackIsViewEnabled())
#line 1061
            SET_HILITE(kControlDisabledPart, "Retrying HiliteControl(kControlDisabledPart)");
        else
#line 1079
            SET_HILITE(kControlNoPart, "Retrying HiliteControl(kControlNoPart)");
#else
        if (!button->active)
            EnableWindow(button->control, 0);
        else if (!button->enabled || !IT_ItemCallbackIsViewEnabled())
            EnableWindow(button->control, 0);
        else
            EnableWindow(button->control, 1);
#endif
    }
done:
#if TARGET_OS_MAC
#if TARGET_API_MAC_CARBON && NOVA_VER > 10008
    if (string != 0)
        CFRelease(string);
#endif
    SetGWorld(savedPort, savedDevice);
#endif
    return err;
}
