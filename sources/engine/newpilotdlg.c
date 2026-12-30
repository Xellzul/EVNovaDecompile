// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* the dialog for a new pilot */
#include <stddef.h>

#include "burger.h"
#include "macport.h"
#include "dialogs.h"
#include "game.h"
#include "gameutil.h"
#include "gametypes.h"

EXTERN_C_BEGIN

#define kNewPilotDlogID              3101
#define kNewPilotOneCharDlogID       3102
#define kItemOK                      1
#define kItemCancel                  2
#define kItemStrictPlay              4
#define kItemFirstNameField          8
#define kItemGenderPopup             11
#define kItemCharPopup               13
#define kNameFieldCount              2
#define kNameFieldStride             256
#define kMaxPilotNameLen             24
#define kSelectAllNameText           254
#define kTempMenuID                  5000

// FUNCTION: EVNOVA 0x0048a7e0
// MAC: _DoNewPilotNameDialog i386 0x000165cc ppc 0x0001a3ec
Boolean DoNewPilotNameDialog(Boolean *strictPlay)
{
    Rect box;
    short itemHit;
    short type;
    short resID;
    Handle h;
    uint32_t resType;
    Str255 text;
#if TARGET_API_MAC_CARBON
    ControlRef popup;
#endif
    Str255 name;
    short i;
#if NOVA_VER > 10002
    short count;
    short charCount;
#endif
    short selected;
    DialogPtr dlg;
    Boolean result;
    unsigned char strict;
    Boolean done;
    short n;
    short maxLen;
    ControlRef ctl;
    Handle res;
#if TARGET_OS_MAC
    MenuHandle popupMenu;
    MenuHandle menu;
    Handle data;
#elif NOVA_VER <= 10006
    unsigned char *p;
    char buf[256];
    char popupText[256];
#else
    short idx;
#endif

    done = 0;
    strict = *strictPlay;
    dlg = NULL;
#if NOVA_VER > 10002
    charCount = CountResources(kCharType);
    if (charCount > 1) {
#if TARGET_OS_MAC && NOVA_VER <= 10010
        SetResLoad(false);
#endif
        count = 0;
        for (i = 0; i < charCount; i++) {
            res = GetIndResource(kCharType, i + 1);
            if (res != NULL) {
                GetResInfo(res, &resID, &resType, text);
                if (text[1] != '.')
                    count++;
                ReleaseResource(res);
            }
        }
#if TARGET_OS_MAC && NOVA_VER <= 10010
        SetResLoad(true);
#endif
    } else {
        count = 0;
    }
    if (count > 1)
#else
    if (CountResources(kCharType) > 1)
#endif
        dlg = GetNewDialog(kNewPilotDlogID, NULL, NULL);
    else
        dlg = GetNewDialog(kNewPilotOneCharDlogID, NULL, NULL);
    if (dlg == NULL)
        return 0;

    SetDialogDefaultItem(dlg, kItemOK);
    CenterWindow(FrontWindow(dlg), gWind);
    ShowMacWindow(FrontWindow(dlg));
    SelectWindow(FrontWindow(dlg));
    SetDialogGWorld(dlg);
    DrawDialog(dlg);
    FrameDefaultButton(dlg, kItemOK);

    GetDialogItemHandle(dlg, kItemStrictPlay, &type, &h, &box);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    SetControlValue((ControlRef)h, strict);
    p = newPlayerName[0];
#else
    ctl = (ControlRef)h;
    if (strict != 0)
        SetControlValue(ctl, 1);
    else
        SetControlValue(ctl, 0);
#endif

    maxLen = kMaxPilotNameLen;
    for (i = 0; i < kNameFieldCount; i++) {
        GetDialogItemHandle(dlg, i + kItemFirstNameField, &type, &h, &box);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
        PStr2CStr(buf, newPlayerName[i]);
        SetControlText((ControlRef)h, buf);
#else
        SetDialogItemText(h, newPlayerName[i]);
#endif
    }
#if NOVA_VER > 10000
    SelectDialogItemText(dlg, kItemFirstNameField, 0, kSelectAllNameText);
    FlushEvents(everyEvent - diskMask, 0);
#endif

#if !TARGET_OS_MAC && NOVA_VER <= 10006
    GetDefaultCharResourceName(name);
    PStr2CStr((char *)text, name);
    GetDialogItemHandle(dlg, kItemCharPopup, &type, &h, &box);
    SetControlValue((ControlRef)h, 1);
#else
    GetDefaultCharResourceName(text);
    selected = 1;
    if (text[0] != 0) {
        PtoCstr(text);
#if TARGET_OS_MAC
        menu = NewMenu(kTempMenuID, "\ptemp");
        if (menu != NULL) {
            AppendResMenu(menu, kCharType);
            n = CountMenuItems(menu);
            for (i = 0; i < n; i++) {
                GetMenuItemText(menu, i + 1, name);
                PtoCstr(name);
                if (strcmp((char *)name, (char *)text) == 0) {
                    selected = i + 1;
                    break;
                }
            }
            DisposeMenu(menu);
        }
#else
        charCount = CountResources(kCharType);
        if (charCount > 1) {
            for (i = idx = 0; i < charCount; i++) {
                res = GetIndResource(kCharType, i + 1);
                if (res != NULL) {
                    GetResInfo(res, &resID, &resType, name);
                    if (name[1] != '.') {
                        idx++;
                        PtoCstr(name);
                        if (strcmp((char *)name, (char *)text) == 0) {
                            selected = idx + 1;
                            break;
                        }
                    }
                    ReleaseResource(res);
                }
            }
        }
#endif
    }
    GetDialogItemHandle(dlg, kItemCharPopup, &type, &h, &box);
    ctl = (ControlRef)h;
    SetControlValue(ctl, selected);
#endif
#if NOVA_VER <= 10000
    SelectDialogItemText(dlg, kItemFirstNameField, 0, kSelectAllNameText);
    FlushEvents(everyEvent - diskMask, 0);
#endif

    do {
        ModalDialog(NULL, &itemHit);
        if (itemHit == kItemOK) {
            result = 1;
            done = 1;
            for (i = 0; i < kNameFieldCount; i++) {
                GetDialogItemHandle(dlg, i + kItemFirstNameField, &type, &h, &box);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
                GetControlText((ControlRef)h, (char *)text);
#else
                GetDialogItemText(h, text);
                PtoCstr(text);
#endif
                n = strlen((char *)text);
                if (n > maxLen) {
                    SysBeep(0);
                    result = 0;
                    done = 0;
                    SelectDialogItemText(dlg, i + kItemFirstNameField, 0, maxLen - 1);
                    break;
                }
            }
        }
#if !TARGET_OS_MAC && NOVA_VER <= 10006
        else if (itemHit == kItemStrictPlay) {
            strict = !strict;
            GetDialogItemHandle(dlg, kItemStrictPlay, &type, &h, &box);
            SetControlValue((ControlRef)h, strict);
        } else
#else
        if (itemHit == kItemStrictPlay) {
            if (strict != 0)
                strict = 0;
            else
                strict = 1;
            GetDialogItemHandle(dlg, kItemStrictPlay, &type, &h, &box);
            ctl = (ControlRef)h;
            if (strict != 0)
                SetControlValue(ctl, 1);
            else
                SetControlValue(ctl, 0);
        }
#endif
        if (itemHit == kItemCancel) {
            result = 0;
            done = 1;
        }
        itemHit = -1;
    } while (!done);

    if (result) {
        for (i = 0; i < kNameFieldCount; i++) {
            GetDialogItemHandle(dlg, i + kItemFirstNameField, &type, &h, &box);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
            GetControlText((ControlRef)h, (char *)name);
            CStr2PStr((char *)p, (char *)name);
            p += kNameFieldStride;
#else
            GetDialogItemText(h, newPlayerName[i]);
#endif
        }
        *strictPlay = strict;
#if !TARGET_OS_MAC
        GetDialogItem(dlg, kItemCharPopup, NULL, (Handle *)&ctl, NULL);
#if NOVA_VER <= 10006
        GetMenuItemCText(ctl, GetControlValue(ctl), popupText);
        CStr2PStr((char *)newPilotPopupChoice[0], popupText);
#else
        GetMenuItemText(ctl, GetControlValue(ctl), newPilotPopupChoice[0]);
#endif
        GetDialogItem(dlg, kItemGenderPopup, NULL, (Handle *)&ctl, NULL);
#if NOVA_VER <= 10006
        GetMenuItemCText(ctl, GetControlValue(ctl), popupText);
        CStr2PStr((char *)newPilotPopupChoice[1], popupText);
#else
        GetMenuItemText(ctl, GetControlValue(ctl), newPilotPopupChoice[1]);
#endif
#elif !TARGET_API_MAC_CARBON
        GetDialogItem(dlg, kItemCharPopup, &type, &h, &box);
        data = (*(ControlHandle)h)->contrlData;
        popupMenu = *(MenuHandle *)*data;
        GetMenuItemText(popupMenu, GetControlValue((ControlRef)h), newPilotPopupChoice[0]);
        GetDialogItem(dlg, kItemGenderPopup, &type, &h, &box);
        data = (*(ControlHandle)h)->contrlData;
        popupMenu = *(MenuHandle *)*data;
        GetMenuItemText(popupMenu, GetControlValue((ControlRef)h), newPilotPopupChoice[1]);
#else
        GetDialogItemAsControl(dlg, kItemCharPopup, &popup);
        popupMenu = GetMenu(GetControlPopupMenuID(popup));
        if (popupMenu != NULL) {
            AppendResMenu(popupMenu, kCharType);
            GetMenuItemText(popupMenu, GetControlValue(popup), newPilotPopupChoice[0]);
            DeleteMenu(GetControlPopupMenuID(popup));
            DisposeMenu(popupMenu);
        } else {
            pstrcpy(newPilotPopupChoice[0], "\p");
        }
        GetDialogItemAsControl(dlg, kItemGenderPopup, &popup);
        popupMenu = GetMenu(GetControlPopupMenuID(popup));
        if (popupMenu != NULL) {
            GetMenuItemText(popupMenu, GetControlValue(popup), newPilotPopupChoice[1]);
            DeleteMenu(GetControlPopupMenuID(popup));
            DisposeMenu(popupMenu);
        } else {
            pstrcpy(newPilotPopupChoice[1], "\p");
        }
#endif
    }
    SWSetPortToWindow(gSpriteWorld);
    DisposeDialog(dlg);
    dlg = NULL;
    SWSetPortToWindow(gSpriteWorld);
    return result;
}

EXTERN_C_END
