// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* the map's search for a system by name */

#if TARGET_OS_MAC
#include <ctype.h>
#endif
#include <stddef.h>
#include "gametypes.h"
#include "shipobj.h"
#include "resources.h"
#include "gameconst.h"
#include "sound.h"
#include "stellar.h"
#include "game.h"
#include "render.h"
#include "ships.h"
#include "macport.h"
#include "dialogs.h"
#include "cefix.h"

/* the map's globals */
CIconHandle redMapArrow;
CIconHandle greenMapArrow;
RgnHandle mapCursorSwitchRgn;
NOVA_STATIC PicHandle nebulaPic[kMaxNebulae][kNebulaPicFrames];
NOVA_STATIC PicHandle mapBackgroundPic;
Boolean partialMapDialogUpdate;
Boolean didUpdateMap;
Boolean canZoomIn;
Boolean canZoomOut;
Boolean showClearRouteButton;
Boolean multiArrowsOnSingleSystem;
Boolean doneFlag[kMaxSystems];
Boolean influenceCoordsCached;
short missionSyst[kMaxMissionSysts];
short greenMissionSyst;
short selSystem;
short oldSel;
short influenceStepSize;
short nextInfluenceSyst;
DialogPtr mapDialog;
Rect nebulaOffRect[kMaxNebulae];
#ifdef CEFIX
unsigned char influenceValue[kCEBordersWidth][kCEBordersHeight][kInfluenceLayers];
unsigned char influenceOwner[kCEBordersWidth][kCEBordersHeight][kInfluenceLayers];
#else
unsigned char influenceValue[kInfluenceGridSize][kInfluenceGridSize][kInfluenceLayers];
unsigned char influenceOwner[kInfluenceGridSize][kInfluenceGridSize][kInfluenceLayers];
#endif

#define kSearchDlogID     3005
#define kSearchOKItem     1
#define kSearchCancelItem 3
#define kSearchTextItem   5

// FUNCTION: EVNOVA 0x004aab30
// MAC: _DoSystemSearch i386 0x00011c86 ppc 0x000156dc
void DoSystemSearch(void)
{
#if NOVA_VER > 10010
    short itemType;
    short itemHit;
#else
    short itemHit;
    short itemType;
#endif
    Handle item;
    Rect box;
    DialogPtr dlg;
    Boolean searchNow;
    short i;
    short c;
    short runLen;
    short matchCount;
    short bestRun;
    short bestSystem;
    short bestLen;
    char ch;
    Str255 rawText;
    Str255 typedText;
    Str255 candText;
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    char buf[256];
#endif

    dlg = NULL;
    dlg = GetNewDialog(kSearchDlogID, NULL, NULL);
    if (dlg == NULL)
        return;

    SetDialogDefaultItem(dlg, kSearchOKItem);
    CenterWindow(FrontWindow(dlg), FrontWindow(mapDialog));
    ShowMacWindow(FrontWindow(dlg));
    SelectWindow(FrontWindow(dlg));
    SetDialogGWorld(dlg);
    FrameDefaultButton(dlg, 1);

    GetDialogItemHandle(dlg, kSearchTextItem, &itemType, &item, &box);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    SetControlText((ControlPtr)item, "");
#else
    SetDialogItemText(item, "\p");
#endif
    SelectDialogItemText(dlg, kSearchTextItem, 0, 1);
    FlushEvents(everyEvent - diskMask, 0);
    ShowTheCursor();

    rawText[0] = 0;
    searchNow = 0;
    do {
        ModalDialog(0, &itemHit);
        if (itemHit == kSearchOKItem) {
            GetDialogItemHandle(dlg, kSearchTextItem, &itemType, &item, &box);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
            GetControlText((ControlPtr)item, buf);
            CStr2PStr((char *)rawText, buf);
#else
            GetDialogItemText(item, rawText);
#endif
            searchNow = 1;
        }
#if !TARGET_OS_MAC && NOVA_VER <= 10006
        else
#endif
        if (itemHit == kSearchCancelItem)
            searchNow = 1;
    } while (!searchNow);

    DisposeDialog(dlg);
    dlg = NULL;
    RedrawDialog(mapDialog);

    if (rawText[0] == 0)
        return;

    bestRun = -1;
    bestSystem = -1;
    bestLen = 0;
    matchCount = 0;
    typedText[0] = 0;
    for (c = 0; c < rawText[0]; c++) {
        ch = tolower(rawText[c + 1]);
        if ((ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9')) {
            typedText[0]++;
            typedText[typedText[0]] = ch;
        }
    }

    for (i = 0; i < kMaxSystems; i++) {
        if (systemData[i].loaded == 0)
            continue;
        if (systemData[i].exploreLevel <= kSystemUnexplored)
            continue;
        if (systemData[i].known == 0)
            continue;

        candText[0] = 0;
        for (c = 0; c < (char)systemData[i].name[0]; c++) {
            ch = tolower((char)systemData[i].name[c + 1]);
            if ((ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9')) {
                candText[0]++;
                candText[candText[0]] = ch;
            }
        }

        runLen = 0;
        for (c = 0; c < typedText[0]; c++) {
            /* BUG: off by one, the comparison reads one character past the end of the candidate */
            if (c > candText[0])
                break;
            if (typedText[c + 1] != candText[c + 1])
                break;
            runLen++;
        }

        if (runLen <= 0)
            continue;

        matchCount++;
        if (runLen > bestRun || (runLen == bestRun && candText[0] < bestLen) || bestSystem == -1) {
            bestSystem = i;
            bestRun = runLen;
            bestLen = candText[0];
        }
    }

    if (bestSystem != -1 && (bestRun > 1 || matchCount == 1)) {
        selSystem = bestSystem;
        mapScroll.h = systemData[bestSystem].pos.h;
        mapScroll.v = systemData[bestSystem].pos.v;
        PlaySound(beepSnd[kBeepMessage], 1, gSoundVolume, gSoundVolume);
    } else {
        PlaySound(beepSnd[kBeepDenied], 1, gSoundVolume, gSoundVolume);
    }
}

#ifdef __cplusplus
/* stands for the empty initialiser the C++ compiler makes for this file */
// FUNCTION: EVNOVA 0x004aaf50
void CrtInitHook7(void)
{
}
#endif
