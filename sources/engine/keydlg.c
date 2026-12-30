/* the dialog that sets the keys */
#include <stddef.h>

#include "macport.h"
#include "dialogs.h"
#include "game.h"
#include "player.h"
#include "render.h"
#include "gametypes.h"
#include "burger.h"

#define kKeyDialogID        4002
#define kKeyDialogPictID    139
#define kKeysOKItem         1
#define kKeysCancelItem     2
#define kKeysDefaultsItem   3
#define kKeysPictItem       4
#define kFirstBindingItem   5
#define kRowTextInset       5
#define kRowBaseline        15

// FUNCTION: EVNOVA 0x0048b280
void DoKeyDialog(void)
{
    Boolean done;
    short itemHit;
    short itemType;
    Handle item;
    Rect box;
    short i;
    short j;
    Boolean matched;
    short savedKeys[kBindingCount];
    short defaultKeys[kBindingCount];

    keyDialog = NULL;
    keyDialog = GetNewDialog(kKeyDialogID, KeyDialogUpdate, KeyFilter);
    if (keyDialog == NULL)
        return;

    PopKeyPrefs();
    if (gWind != NULL)
        CenterWindow(FrontWindow(keyDialog), gWind);
    ShowMacWindow(FrontWindow(keyDialog));
    FrontWindow(keyDialog);
    SetDialogGWorld(keyDialog);
    RedrawDialog(keyDialog);
    keyPic = GetPicture(kKeyDialogPictID);

    done = 0;
    KeyDialogUpdate();
    do {
        if (gQuit)
            done = 1;
        MyModalDialog(keyDialog, KeyFilter, &itemHit, 0);
        if (itemHit == kKeysOKItem) {
            matched = 0;
            for (j = 0; j < kBindingCount; j++) {
                if (DupKeyCheck(newKeyPrefs[j], j)) {
                    keyDialogSel = j;
                    RedrawDialog(keyDialog);
                    SysBeep(0);
                    matched = 1;
                    break;
                }
            }
            if (!matched) {
                PushKeyPrefs();
                done = 1;
                SavePrefs();
            }
        }
        if (itemHit == kKeysCancelItem)
            done = 1;
        if (itemHit == kKeysDefaultsItem) {
            PopKeyPrefs();
            for (i = 0; i < kBindingCount; i++)
                savedKeys[i] = newKeyPrefs[i];
            DefaultKeys();
            PopKeyPrefs();
            for (i = 0; i < kBindingCount; i++) {
                defaultKeys[i] = newKeyPrefs[i];
                newKeyPrefs[i] = savedKeys[i];
            }
            PushKeyPrefs();
            for (i = 0; i < kBindingCount; i++)
                newKeyPrefs[i] = defaultKeys[i];
            keyDialogSel = 0;
            RedrawDialog(keyDialog);
        }
        if (itemHit >= kFirstBindingItem && itemHit <= 39) {
            keyDialogSel = itemHit - kFirstBindingItem;
            RedrawDialog(keyDialog);
        }
    } while (!done);

    if (gWind != NULL)
        SWSetPortToWindow(gSpriteWorld);
    if (keyPic != NULL)
        QDReleaseResource(keyPic);
    DisposeDialog(keyDialog);
    keyDialog = NULL;
}

// FUNCTION: EVNOVA 0x0048b6d0
Boolean KeyFilter(DialogPtr dialog, EventRecord *ev, short *itemHit)
{
    short itemType;
    Point where;
    Handle item;
    Rect box;
    short i;
    short code;
    short sel;

    SetDialogGWorld(keyDialog);
    if (ev->what == kMouseDown) {
        SetDialogGWorld(keyDialog);
        where = ev->where;
        *itemHit = -1;
        for (i = 0; i < kBindingCount; i++) {
            GetDialogItem(keyDialog, i + kFirstBindingItem, &itemType, &item, &box);
            if (PtInRectPoint(where, &box)) {
                *itemHit = i + kFirstBindingItem;
                return true;
            }
        }
        return false;
    }
    {
        code = ScanForKeys();
        if (code != -1 && keyDialogSel != -1) {
            newKeyPrefs[keyDialogSel] = code;
            sel = keyDialogSel;
            keyDialogSel = (keyDialogSel + 1) % kBindingCount;
            InvalDialogItem(keyDialog, sel + kFirstBindingItem);
            InvalDialogItem(keyDialog, keyDialogSel + kFirstBindingItem);
            while (KeyCheck(code))
                BusyIdle();
            return true;
        }
    }
    if (ev->what == kUpdateEvt) {
        KeyDialogUpdate();
        return false;
    }
    return false;
}

// FUNCTION: EVNOVA 0x0048b860
void KeyDialogUpdate(void)
{
    short itemType;
    Handle item;
    Rect itemBox;
    Rect fill;
    Str255 name;
    Rect picBox;
    short i;

    SetDialogGWorld(keyDialog);
    GetDialogItem(keyDialog, kKeysPictItem, &itemType, &item, &picBox);
    SWSetPortToWorkArea(gSpriteWorld);
    RGBForeColor(blackColor);
    TextFont(0);
    TextSize(12);
    DrawPicHandle(keyPic, &picBox);
    for (i = 0; i < kBindingCount; i++) {
        GetDialogItem(keyDialog, i + kFirstBindingItem, &itemType, &item, &itemBox);
        if (RectInRgn(&itemBox, GetCWindowVisRgn(FrontWindow(keyDialog)))) {
            if (keyDialogSel == i) {
                fill = itemBox;
                InsetRect(&fill, 1, 1);
                RGBForeColor(whiteColor);
                FrameRect(&itemBox);
                InsetRect(&fill, 1, 1);
                RGBForeColor(blackColor);
                PaintRect(&fill);
                RGBForeColor(blackColor);
                FrameRect(&itemBox);
                RGBForeColor(whiteColor);
                MoveTo(itemBox.left + kRowTextInset, itemBox.top + kRowBaseline);
            } else {
                fill = itemBox;
                InsetRect(&fill, 1, 1);
                RGBForeColor(whiteColor);
                PaintRect(&fill);
                RGBForeColor(blackColor);
                FrameRect(&itemBox);
                RGBForeColor(blackColor);
                MoveTo(itemBox.left + kRowTextInset, itemBox.top + kRowBaseline);
            }
            KeyboardScanCodeToString((char *)name, sizeof(name), newKeyPrefs[i]);
            CtoPstr((char *)name);
            if (name[0] == 0)
                DrawIndString(kGameStrList, kStrUnknown);
            else
                DrawString(name);
        }
    }
    RGBForeColor(blackColor);
    if (gWind != NULL)
        SWSetPortToWindow(gSpriteWorld);
    SetDialogGWorld(keyDialog);
    RGBForeColor(blackColor);
    CopyBits(GetPortBitMapForCopyBits(gSpriteWorld->workFrameP->framePort),
             GetPortBitMapForCopyBits(GetDialogPort(keyDialog)),
             &picBox, &picBox, srcCopy, NULL);
}
