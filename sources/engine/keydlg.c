// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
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
#define kKeyDialogPictIDMac 133
#define kKeysOKItem         1
#define kKeysCancelItem     2
#define kKeysDefaultsItem   3
#define kKeysPictItem       4
#define kFirstBindingItem   5
#define kRowTextInset       5
#define kRowBaseline        15

// FUNCTION: EVNOVA 0x0048b280
#if NOVA_VER <= 10010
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
#if TARGET_OS_MAC
    SelectWindow(FrontWindow(keyDialog));
    SetDialogGWorld(keyDialog);
    RedrawDialog(keyDialog);
    keyPic = GetPicture(kKeyDialogPictIDMac);
#else
    FrontWindow(keyDialog);
    SetDialogGWorld(keyDialog);
    RedrawDialog(keyDialog);
    keyPic = GetPicture(kKeyDialogPictID);
#endif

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
#if TARGET_OS_MAC
                    GetDialogItem(keyDialog, keyDialogSel + kFirstBindingItem, &itemType, &item, &box);
                    InvalWindowRect(GetDialogWindow(keyDialog), &box);
                    keyDialogSel = j;
                    GetDialogItem(keyDialog, keyDialogSel + kFirstBindingItem, &itemType, &item, &box);
                    InvalWindowRect(GetDialogWindow(keyDialog), &box);
#else
                    keyDialogSel = j;
                    RedrawDialog(keyDialog);
#endif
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
#if TARGET_OS_MAC
            GetDialogItem(keyDialog, keyDialogSel + kFirstBindingItem, &itemType, &item, &box);
            InvalWindowRect(GetDialogWindow(keyDialog), &box);
            keyDialogSel = itemHit - kFirstBindingItem;
            GetDialogItem(keyDialog, keyDialogSel + kFirstBindingItem, &itemType, &item, &box);
            InvalWindowRect(GetDialogWindow(keyDialog), &box);
#else
            keyDialogSel = itemHit - kFirstBindingItem;
            RedrawDialog(keyDialog);
#endif
        }
    } while (!done);

    if (gWind != NULL)
        SWSetPortToWindow(gSpriteWorld);
    if (keyPic != NULL)
        QDReleaseResource(keyPic);
    DisposeDialog(keyDialog);
    keyDialog = NULL;
}
#endif

// FUNCTION: EVNOVA 0x0048b6d0
// MAC: _KeyFilter i386 0x00017482 ppc 0x0001b030
pascal Boolean KeyFilter(DialogPtr dialog, EventRecord *ev, short *itemHit)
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
#if TARGET_OS_MAC
        if (DialogSelect(ev, &keyDialog, itemHit))
            return true;
#endif
        SetDialogGWorld(keyDialog);
        where = ev->where;
        GlobalToLocal(&where);
        *itemHit = -1;
        for (i = 0; i < kBindingCount; i++) {
            GetDialogItemRect(keyDialog, i + kFirstBindingItem, &itemType, &item, &box);
            if (PtInRectPoint(where, &box)) {
                *itemHit = i + kFirstBindingItem;
                return true;
            }
        }
#if !TARGET_OS_MAC
        return false;
#endif
    }
#if NOVA_VER > 10010
    if (ev->what == kKeyDown || ev->what == kNullEvent)
#elif !TARGET_OS_MAC && NOVA_VER <= 10006
    if (ev->what == kKeyDown)
#endif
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
        BeginUpdate(GetDialogWindow(keyDialog));
        KeyDialogUpdate();
        EndUpdate(GetDialogWindow(keyDialog));
        return false;
    }
    return false;
}

// FUNCTION: EVNOVA 0x0048b860
// MAC: _KeyDialogUpdate i386 0x00017199 ppc 0x0001adf8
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
    GetDialogItemRect(keyDialog, kKeysPictItem, &itemType, &item, &picBox);
#if TARGET_OS_MAC
#if NOVA_VER <= 10010
    if (gWind != NULL)
        SWSetPortToWorkArea(gSpriteWorld);
#endif
#else
    SWSetPortToWorkArea(gSpriteWorld);
#endif
    ForeColor(blackColor);
    TextFont(0);
    TextSize(12);
    DrawPicture(keyPic, &picBox);
    for (i = 0; i < kBindingCount; i++) {
        GetDialogItemRect(keyDialog, i + kFirstBindingItem, &itemType, &item, &itemBox);
        if (RectInRgn(&itemBox, GetWindowVisRgn(FrontWindow(keyDialog)))) {
            if (keyDialogSel == i) {
                fill = itemBox;
                InsetRect(&fill, 1, 1);
                ForeColor(whiteColor);
                FrameRect(&itemBox);
                InsetRect(&fill, 1, 1);
                ForeColor(blackColor);
                PaintRect(&fill);
                ForeColor(blackColor);
                FrameRect(&itemBox);
                ForeColor(whiteColor);
                MoveTo(itemBox.left + kRowTextInset, itemBox.top + kRowBaseline);
            } else {
                fill = itemBox;
                InsetRect(&fill, 1, 1);
                ForeColor(whiteColor);
                PaintRect(&fill);
                ForeColor(blackColor);
                FrameRect(&itemBox);
                ForeColor(blackColor);
                MoveTo(itemBox.left + kRowTextInset, itemBox.top + kRowBaseline);
            }
#if TARGET_OS_MAC
            GetIndString(name, kKeyNameStrList, newKeyPrefs[i] + 1);
#else
            KeyboardScanCodeToString((char *)name, sizeof(name), newKeyPrefs[i]);
#if NOVA_VER <= 10006
            CStr2PStr((char *)name, (char *)name);
#else
            CtoPstr((char *)name);
#endif
#endif
            if (name[0] == 0)
                DrawIndString(kGameStrList, kStrUnknown);
            else
                DrawString(name);
        }
    }
    ForeColor(blackColor);
#if NOVA_VER <= 10010
    if (gWind != NULL)
        SWSetPortToWindow(gSpriteWorld);
#endif
    SetDialogGWorld(keyDialog);
    ForeColor(blackColor);
#if TARGET_OS_MAC
#if NOVA_VER <= 10010
    if (gWind != NULL)
        CopyBits(GetPortPixMapBits(gSpriteWorld->workFrameP->framePort),
                 GetPortBitMapForCopyBits(GetDialogPort(keyDialog)),
                 &picBox, &picBox, srcCopy, NULL);
#endif
    DrawDialog(keyDialog);
#else
    CopyBits(GetPortPixMapBits(gSpriteWorld->workFrameP->framePort),
             GetPortBitMapForCopyBits(GetDialogPort(keyDialog)),
             &picBox, &picBox, srcCopy, NULL);
#endif
}

#if TARGET_OS_MAC
// MAC: _AdjustMenus i386 0x000176b4 ppc 0x0001b254
void AdjustMenus(void)
{
    int32_t response;
    MenuHandle menu;
    MenuHandle fileMenu;

    Gestalt(gestaltMenuMgrAttr, &response);
#if TARGET_API_MAC_CARBON
    if (response & gestaltMenuMgrAquaLayoutMask) {
        if (!gameLoaded || creatingPilotFile)
            DisableMenuCommand(NULL, kHICommandPreferences);
        else
            EnableMenuCommand(NULL, kHICommandPreferences);
    } else
#endif
    {
        fileMenu = GetMenuHandle(kFileMenu);
        if (fileMenu != NULL) {
            if (!gameLoaded || creatingPilotFile)
                DisableMenuItem(fileMenu, 1);
            else
                EnableMenuItem(fileMenu, 1);
        }
    }
    menu = GetMenuHandle(kAppleMenu);
    if (menu != NULL) {
        if (!gameLoaded || !gPause || creatingPilotFile)
            DisableMenuItem(menu, kAboutItem);
        else
            EnableMenuItem(menu, kAboutItem);
    }
}
#endif
