/* the dialog for a new pilot */
#include <stddef.h>

#include "burger.h"
#include "macport.h"
#include "render.h"
#include "dialogs.h"
#include "game.h"
#include "gameutil.h"
#include "gametypes.h"

#define kNewPilotDlogID              3101
#define kNewPilotOneCharDlogID       3102
#define kItemOK                      1
#define kItemCancel                  2
#define kItemStrictPlay              4
#define kItemFirstNameField          8
#define kItemGenderPopup             11
#define kItemCharPopup               13
#define kNameFieldCount              2
#define kMaxPilotNameLen             24
#define kSelectAllNameText           254

// FUNCTION: EVNOVA 0x0048a7e0
Boolean DoNewPilotNameDialog(Boolean *strictPlay)
{
    Rect box;
    short itemHit;
    short type;
    short resID;
    Handle h;
    uint32_t resType;
    Str255 text;
    Str255 name;
    short i;
    short count;
    short charCount;
    short selected;
    DialogPtr dlg;
    Boolean result;
    unsigned char strict;
    Boolean done;
    short n;
    short maxLen;
    ControlRef ctl;
    Handle res;
    short idx;

    done = 0;
    strict = *strictPlay;
    dlg = NULL;
    charCount = CountResources(kCharType);
    if (charCount > 1) {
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
    } else {
        count = 0;
    }
    if (count > 1)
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

    GetDialogItem(dlg, kItemStrictPlay, &type, &h, &box);
    ctl = (ControlRef)h;
    if (strict != 0)
        SetControlValue(ctl, 1);
    else
        SetControlValue(ctl, 0);

    maxLen = kMaxPilotNameLen;
    for (i = 0; i < kNameFieldCount; i++) {
        GetDialogItem(dlg, i + kItemFirstNameField, &type, &h, &box);
        SetDialogItemText(h, newPlayerName[i]);
    }
    SelectDialogItemText(dlg, kItemFirstNameField, 0, kSelectAllNameText);
    FlushEvents(everyEvent - diskMask, 0);

    GetDefaultCharResourceName(text);
    selected = 1;
    if (text[0] != 0) {
        PtoCstr(text);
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
    }
    GetDialogItem(dlg, kItemCharPopup, &type, &h, &box);
    ctl = (ControlRef)h;
    SetControlValue(ctl, selected);

    do {
        ModalDialog(NULL, &itemHit);
        if (itemHit == kItemOK) {
            result = 1;
            done = 1;
            for (i = 0; i < kNameFieldCount; i++) {
                GetDialogItem(dlg, i + kItemFirstNameField, &type, &h, &box);
                GetDialogItemText(h, text);
                PtoCstr(text);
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
        if (itemHit == kItemStrictPlay) {
            if (strict != 0)
                strict = 0;
            else
                strict = 1;
            GetDialogItem(dlg, kItemStrictPlay, &type, &h, &box);
            ctl = (ControlRef)h;
            if (strict != 0)
                SetControlValue(ctl, 1);
            else
                SetControlValue(ctl, 0);
        }
        if (itemHit == kItemCancel) {
            result = 0;
            done = 1;
        }
        itemHit = -1;
    } while (!done);

    if (result) {
        for (i = 0; i < kNameFieldCount; i++) {
            GetDialogItem(dlg, i + kItemFirstNameField, &type, &h, &box);
            GetDialogItemText(h, newPlayerName[i]);
        }
        *strictPlay = strict;
        GetDialogItem(dlg, kItemCharPopup, NULL, (Handle *)&ctl, NULL);
        GetMenuItemText(ctl, GetControlValue(ctl), newPilotPopupChoice[0]);
        GetDialogItem(dlg, kItemGenderPopup, NULL, (Handle *)&ctl, NULL);
        GetMenuItemText(ctl, GetControlValue(ctl), newPilotPopupChoice[1]);
    }
    SWSetPortToWindow(gSpriteWorld);
    DisposeDialog(dlg);
    dlg = NULL;
    SWSetPortToWindow(gSpriteWorld);
    return result;
}
