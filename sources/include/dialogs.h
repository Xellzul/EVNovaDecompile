/* the game's own dialogs and the widgets they share */
#ifndef DIALOGS_H
#define DIALOGS_H
#include "gametypes.h"
#include "macport.h"
#include "shipobj.h"

#ifdef __cplusplus
extern "C" {
#endif

/* the dialog items that have a picture button over them; a dialog's other items are in its own file */
#define kTradeDoneItem          1
#define kTradeBuyItem           13
#define kTradeSellItem          14
#define kMapZoomOutItem         4
#define kMapZoomInItem          5
#define kMapClearRouteItem      8
#define kMapBordersItem         9
#define kMapSearchItem          10
#define kPortRefuelItem         4
#define kPortTradeItem          7
#define kPortOutfitItem         8
#define kPortShipyardItem       9
#define kPortMissionsItem       10
#define kPortBarItem            11
#define kPortLeaveItem          12
#define kShipyardBuyItem        1
#define kShipyardDoneItem       7
#define kShipyardShipInfoItem   10
#define kShipyardScrollUpItem   12
#define kShipyardScrollDownItem 13
#define kOutfitDoneItem         1
#define kOutfitSellItem         4
#define kOutfitBuyItem          7
#define kOutfitScrollUpItem     10
#define kOutfitScrollDownItem   11
#define kCommCloseItem          1
#define kInfoJettisonItem       7
#define kTextOkItem             1
#define kTextScrollUpItem       5
#define kTextScrollDownItem     6

/* the keys of the dialogs' filters: their codes in 1.1.1, their characters before */
#if NOVA_VER > 10010
typedef short FilterKey;
#define FilterKeyOf(ev) (((ev)->message & keyCodeMask) >> 8)
#define IsReturnKey(key) ((key) == kReturnKey || (key) == kEnterKey)
#define kReturnKey      kReturnKeyCode
#define kEnterKey       kEnterKeyCode
#define kEscapeKey      kEscapeKeyCode
#define kTabKey         kTabKeyCode
#define kLeftArrowKey   kLeftArrowKeyCode
#define kRightArrowKey  kRightArrowKeyCode
#define kUpArrowKey     kUpArrowKeyCode
#define kDownArrowKey   kDownArrowKeyCode
#define kPageUpKey      kPageUpKeyCode
#define kPageDownKey    kPageDownKeyCode
#define kHomeKey        kHomeKeyCode
#define kEndKey         kEndKeyCode
#define kBackslashKey   kBackslashKeyCode
#define kSpaceKey       kSpaceKeyCode
#define kAKey           kAKeyCode
#define kBKey           kBKeyCode
#define kCKey           kCKeyCode
#define kDKey           kDKeyCode
#define kEKey           kEKeyCode
#define kFKey           kFKeyCode
#define kGKey           kGKeyCode
#define kHKey           kHKeyCode
#define kLKey           kLKeyCode
#define kMKey           kMKeyCode
#define kNKey           kNKeyCode
#define kOKey           kOKeyCode
#define kRKey           kRKeyCode
#define kSKey           kSKeyCode
#define kTKey           kTKeyCode
#define kUKey           kUKeyCode
#define kWKey           kWKeyCode
#else
typedef EventChar FilterKey;
#define FilterKeyOf(ev) EventCharOf(ev)
#define IsReturnKey(key) IsReturnChar(key)
#define kReturnKey      kReturnChar
#define kEnterKey       kEnterChar
#define kEscapeKey      kEscapeChar
#define kTabKey         kTabChar
#define kLeftArrowKey   kLeftArrowChar
#define kRightArrowKey  kRightArrowChar
#define kUpArrowKey     kUpArrowChar
#define kDownArrowKey   kDownArrowChar
#define kPageUpKey      kPageUpChar
#define kPageDownKey    kPageDownChar
#define kHomeKey        kHomeChar
#define kEndKey         kEndChar
#define kBackslashKey   '\\'
#define kSpaceKey       ' '
#define kAKey           'a'
#define kBKey           'b'
#define kCKey           'c'
#define kDKey           'd'
#define kEKey           'e'
#define kFKey           'f'
#define kGKey           'g'
#define kHKey           'h'
#define kLKey           'l'
#define kMKey           'm'
#define kNKey           'n'
#define kOKey           'o'
#define kRKey           'r'
#define kSKey           's'
#define kTKey           't'
#define kUKey           'u'
#define kWKey           'w'
#endif
#define IsDoneKey(key)  (IsReturnKey(key) || (key) == kEscapeKey)

/* the old mac filters test the four characters as a run */
#if TARGET_OS_MAC && NOVA_VER <= 10010
#define IsArrowKey(c) ((c) >= kLeftArrowChar && (c) <= kDownArrowChar)
#else
#define IsArrowKey(c) \
    ((c) == kLeftArrowKey || (c) == kRightArrowKey || (c) == kUpArrowKey || (c) == kDownArrowKey)
#endif

/* desc-resource display flags */
#define kDescMovieAfter     0x0001
#define kDescMovieDoubled   0x0002
#define kDescMovieFade      0x0004

/* the mac invalidates a dialog item through the caller's own itemType, item and box */
#if TARGET_OS_MAC
#define InvalDialogItem(dlg, n) (GetDialogItem(dlg, n, &itemType, &item, &box), \
                                 InvalWindowRect(GetDialogWindow(dlg), &box))
#endif

void CommDialogUpdate(void);
extern pascal void MissionListDefinition(short lMessage, Boolean lSelect, Rect *lRect, int32_t lCell,
                         short lDataOffset, short lDataLen, ScrollRec **lHandle);
#pragma cplusplus on
EXTERN_CPP_BEGIN
extern int32_t gSystemVersion;
extern Boolean reenterMissionDialog;
extern short adviceDisasterRandom;
extern Boolean willTakeBribe;
extern Boolean hasDemandedTribute;
extern Boolean commShipXeno;
#define kCommModeShip   0 /* commDialogMode */
#define kCommModePlanet 1
#define kCommModeEscort 2
extern short commDialogMode;
extern Boolean shipyardEgg;
EXTERN_CPP_END
#pragma cplusplus reset
extern void DisposeButtons(void);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
#define CenterWindow(front, window) ((void)0)
#else
extern void CenterWindow(void *front, void *window);
#endif
extern void DoBarDialog(void);
extern Boolean DoCapturedShipAssignmentDialog(void);
extern void RedrawComm(unsigned char noBlit);
extern void DoCommDialog(short shipIndex);
extern void DoEscortDialog(ShipObj *ship);
extern void DoKeyDialog(void);
extern void DoMissionDialog(void);
extern void DoMissionInfoDialog(void);
extern void DoOutfitDialog(void);
extern void DoPlayerInfoDialog(void);
extern void DoPlunderDialog(void);
extern void DoPortDialog(SpobRecord *spob, short stellar);
extern void DoPrefsDialog(void);
extern void DoRaceDialog(void);
void DoShipyardDescription(short ship);
extern void DoShipyardDialog(void);
extern void DoSystemSearch(void);
extern void DoTradeDialog(void);
extern void DrawBarButtons(short hilited);
extern void DrawButton(CGrafPtr port, Rect *bounds, unsigned char *label,
                       short state, short selected, PicHandle pic);
extern void DrawCapAssignButtons(short hilited);
extern void DrawCommDialogButtons(short hilited);
extern void DrawEscortButtons(short hilited);
extern void DrawHaggleButtons(short hilited);
extern void DrawMapButtons(short hilited);
extern void DrawMissionButtons(short hilited);
extern void DrawMissionInfoButtons(short hilited);
extern void DrawOutfitButtons(short hilited);
extern void DrawPlanetButtons(short selected);
extern void DrawPlanetCommDialogButtons(short hilited);
extern void DrawPlayerInfoButtons(short page, short hilited);
extern void DrawPlunderButtons(short hilited);
extern void DrawRaceButtons(short hilited);
void DrawShipyardButtons(short hilited);
extern void DrawSingleMissionButtons(short hilited);
extern void DrawOkButton(Rect box, Boolean hilited);
extern void DrawTextButtons(short hilited);
extern void DrawTradeButtons(short hilited);
extern Boolean EVTextInputDialog(unsigned char *prompt, unsigned char *initial,
                              short maxLen);
extern Boolean DoNewPilotNameDialog(Boolean *strictPlay);
void HaggleDialogUpdate(void);
extern void InitButtons(void);
extern void MissionDialogUpdate(void);
short DoShipCommPayment(void);
void OutfitDialogUpdate(void);
void PlunderDialogUpdate(void);
extern void PrefsDialogUpdate(void);
extern void RandomizeNewsDialog(void);
extern void ScrollMapDisplay(short dh, short dv);
extern void CueNextHyperRouteDest(void);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
static inline void MyModalDialog(DialogPtr dlg, void *eventProc, short *itemHit, short *modifiers)
{
    ModalDialog(0, itemHit);
    if (modifiers != 0)
        *modifiers = GetKeyModifiers();
}
#else
extern void MyModalDialog(DialogPtr dlg, void *eventProc, short *itemHit,
                           short *modifiers);
#endif
#if !TARGET_OS_MAC
extern void SetDialogGWorld(DialogPtr dlg);
#endif
#if !TARGET_OS_MAC || NOVA_VER > 10010
extern void DrawDialog(DialogPtr dlg);
#endif
void SetPlunderValues(void);
void SetupMissionInfoList(void);
extern void SetupPlayerInfoText(void);
extern void ShowTextDialog(Boolean allowMap, Boolean redrawMission,
                           Boolean showMovie);
extern void ShipDescDialogUpdate(void);
void ShipyardDialogUpdate(); /* unprototyped: 1.1.1's DoShipyardDialog passes it the dialog */
extern void DoNewsDialog(void);
extern short TrackBarButtons(Point where);
extern short TrackCapAssignButtons(Point where);
extern short TrackCommDialogButtons(Point where);
extern short TrackEscortButtons(Point where);
extern short TrackHaggleButtons(Point where);
extern short TrackMapButtons(Point where);
extern short TrackMissionButtons(Point where);
extern short TrackMissionInfoButtons(Point where);
extern short TrackOutfitButtons(Point where);
extern short TrackPlanetButtons(Point where);
extern short TrackPlanetCommDialogButtons(Point where);
extern short TrackPlayerInfoButtons(short page, Point where);
extern short TrackPlunderButtons(Point where);
extern short TrackRaceButtons(Point where);
extern short TrackShipyardButtons(Point where);
extern short TrackSingleMissionButtons(Point where);
extern Boolean TrackOkButton(Rect box);
extern short TrackTextButtons(Point where);
extern short TrackTradeButtons(Point where);
extern void BarDialogUpdate(void);
void CapturedAssignmentDialogUpdate(void);
void NewsDialogUpdate(void);
void EscortDialogUpdate(void);
void KeyDialogUpdate(void);
extern void SingleMissionDialogUpdate(void);
void MissionInfoDialogUpdate(void);
void PlayerInfoDialogUpdate(void);
void RaceDialogUpdate(void);
void PlanetCommDialogUpdate(void);
extern void DoPlanetCommDialog(short stellar);
extern void PortDialogUpdate(void);
extern void TextDialogUpdate(void);
void TradeDialogUpdate(void);
#pragma cplusplus on
EXTERN_CPP_BEGIN
extern unsigned char adviceString[];
extern PicHandle barBackgroundPic;
extern char barDescText[];
extern PicHandle barPic;
extern short basePrice[];
extern Boolean boughtID;
extern Boolean boughtMap;
extern RGBColor buttonColor[3];
extern short buttonFontID;
extern short buttonFontSize;
extern GWorldContainer buttonImagePort;
extern GWorldContainer buttonMaskPort;
#define kButtonPieceCount 9
extern Rect buttonPieceRect[kButtonPieceCount];
extern GWorldContainer buttonPort;
/* the buttons of each dialog */
#define kMapButtons             6
#define kShipyardButtons        5
#define kOutfitButtons          5
#define kTradeButtons           3
#define kCommButtons            3
#define kStellarCommButtons     3
#define kSingleMissionButtons   4
#define kEscortButtons          4
#define kPlunderButtons         6
#define kBarButtons             6
#define kTextButtons            3
#define kRacers                 4
#define kRaceButtons            6   /* done, help, the racers */
#define kRacerPicts             4   /* at rest, pressed, won, lost */
#define kInfoTexts              3   /* the player info dialog's: cargo, extras, honors */
#if !TARGET_OS_MAC && NOVA_VER <= 10006
#define kMapButtonSlots 6
#else
#define kMapButtonSlots 5 /* BUG: DrawMapButtons sets a sixth, shipyardButtonTable[0] */
#endif
extern short mapButtonTable[kMapButtonSlots];
extern short shipyardButtonTable[kShipyardButtons];
extern short outfitButtonTable[kOutfitButtons];
extern short planetButtonTable[];
extern Boolean canBuy;
extern Boolean canRefuseMission;
extern Boolean canScrollTextDown;
extern Boolean canScrollTextUp;
extern Boolean canSell;
extern Boolean canSellEscort;
extern Boolean canUpgradeEscort;
extern PicHandle captureBackgroundPic;
extern short captureOdds;
extern PicHandle commBackgroundPic;
extern unsigned char commResponseString[];
extern ShipObj *commShip;
extern PicHandle commShipPic;
extern short descResourcePictId;
extern Boolean didBuyShip;
extern Boolean didOutfit;
extern short dockedPortItems[];
extern short dockedPortShipTypes[];
extern uint32_t ambientNoiseDelay;
extern SoundRef planetSnd;
extern int32_t initialHaggleVal;
extern Rect listScreenRect[];
extern unsigned char stellarTypeStr[];
extern float bribeFlux;
extern char descTextPtr[];
extern PicHandle newsPic;
extern Rect listPicScreenRect[];
extern char dialogDescTextPtr[];
extern short lastClickItem;
extern short selMissionInfoListItem;
extern PicHandle missionInfoBackgroundPic;
extern PicHandle outfitBackgroundPic;
extern short selOutfitListItem;
extern short keyDialogSel;
extern short selOutfitItem;
extern short selShipyardItem;
extern unsigned char shipCommNames[kMaxShipTypes][256];
extern PicHandle shipDescBackgroundPic;
extern PicHandle bigShipPic;
extern short selShipListItem;
extern short shipyardScroll;
extern unsigned char shipyardLongNames[kMaxShipTypes][256];
extern PicHandle shipyardBackgroundPic;
extern Boolean canDoMissions;
extern DialogPtr portDialog;
extern PicHandle portBackgroundPic;
extern GWorldContainer planetPicContainer;
extern unsigned char textInputString[];
extern char textShowString[];
#if TARGET_OS_MAC
#define timesFont kFontIDTimes
#else
extern short timesFont;
#endif
extern unsigned char govtShortNames[kMaxGovts][256];
extern short greenMissionSyst;
extern PicHandle haggleBackgroundPic;
extern short haggleMode;
extern int32_t haggleVal;
extern Boolean hatesPlayer;
extern PicHandle keyPic;
extern short lastRaceWinner;
extern uint32_t lastTextScrollTime;
extern unsigned char lcOutfitName[kMaxOutfits][256];
extern unsigned char lcPluralOutfitName[kMaxOutfits][256];
extern Boolean mainScreenBackgroundDirty;
extern DialogPtr missionDialog;
extern short missionsOutside;
extern uint32_t missionOfferTime;
extern Boolean multiArrowsOnSingleSystem;
extern short nextPortMission;
extern DialogPtr outfitDialog;
extern short outfitScroll;
extern PicHandle playerInfoBackgroundPic[kBackdropPicts];
extern short selPlayerInfoMode;
extern char playerInfoText[kInfoTexts][4096];
extern PicHandle plunderBackgroundPic;
extern Boolean portBuysNoOutfits;
extern PicHandle previewPic;
extern short previewPicID;
extern float priceFluxMult[2];
extern int32_t raceBetAmount;
extern short raceCount;
extern PicHandle raceBackgroundPic;
extern short racePick;
extern short raceWinner;
#if !TARGET_OS_MAC
EXTERN_CPP_END
#pragma cplusplus reset
extern RGBColor *redColor;
#if NOVA_VER <= 10006
#define redColor (&rgbRed)
#endif
#endif
extern RGBColor rgbRed;
#pragma cplusplus on
EXTERN_CPP_BEGIN
extern Boolean releaseCommEscort;
extern short responseRandom;
extern short salvageAmmoQty;
extern DialogPtr tradeDialog;
extern int32_t salvageCredits;
extern short salvageFuelQty;
extern short salvageQty;
extern short salvageType;
extern short selMissionListItem;
extern short selTradeItem;
#define kModeBuyShip  0 /* shipBuyMode */
#define kModeHireShip 1
extern short shipBuyMode;
extern unsigned char shipClassStr[];
extern unsigned char shipGovtStr[];
extern DialogPtr shipyardDialog;
extern RGBColor shopGridColor[2];
extern Boolean showAbortMissionButton;
extern short singleMissionButtonTable[kSingleMissionButtons];
extern PicHandle textDialogBackgroundPic[kBackdropPicts];
extern PicHandle tradeBackgroundPic;

extern DialogPtr barDialog;
extern DialogPtr captureDialog;
extern DialogPtr commDialog;
extern DialogPtr haggleDialog;
extern DialogPtr infoDialog;
extern DialogPtr mapDialog;
extern DialogPtr missionInfoDialog;
extern DialogPtr plunderDialog;
extern DialogPtr raceDialog;
extern DialogPtr keyDialog;
extern DialogPtr prefsDialog;
extern DialogPtr textDialog;
extern DialogPtr qtyDialog;
extern DialogPtr depthDialog;
extern DialogPtr loadingDialog;
extern DialogPtr outfitDescDialog;
EXTERN_CPP_END
#pragma cplusplus reset

extern void EVNoteAlert(const unsigned char *text);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
extern void EVNoteAlertCString(const unsigned char *text);
#define NoteRuntimeError(buf, index) \
    { \
        unsigned char errorText[256]; \
        GetIniIndString((char *)errorText, kRuntimeErrorStrList, index); \
        EVNoteAlertCString(errorText); \
    }
#else
#define NoteRuntimeError(buf, index) \
    (GetIndString(buf, kRuntimeErrorStrList, index), EVNoteAlert(buf))
#endif
#pragma cplusplus on
EXTERN_CPP_BEGIN
extern PicHandle raceButtonPic[kRacers][kRacerPicts];
EXTERN_CPP_END
#pragma cplusplus reset

extern Boolean EVYesNoDialog(unsigned char *text);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
extern Boolean EVYesNoDialogCString(const unsigned char *text);
#endif
#pragma cplusplus on
EXTERN_CPP_BEGIN
extern Boolean gQuit;
extern uint32_t lastClickTime;
extern Boolean screenFaded;
EXTERN_CPP_END
#pragma cplusplus reset

pascal Boolean ShipDescFilter(int32_t unused, EventRecord *ev, short *itemHit);
pascal Boolean NewsDialogFilter(int32_t unused, EventRecord *ev, short *itemHit);
#pragma cplusplus on
EXTERN_CPP_BEGIN
extern ShortPoint menuTopCorner;
EXTERN_CPP_END
#pragma cplusplus reset

extern pascal Boolean BarFilter(int32_t unused, EventRecord *ev, short *itemHit);
pascal Boolean CommFilter(int32_t unused, EventRecord *ev, short *itemHit);
extern pascal Boolean EscortFilter(int32_t unused, EventRecord *ev, short *itemHit);
pascal Boolean HaggleFilter(int32_t unused, EventRecord *ev, short *itemHit);
extern pascal Boolean MapFilter(DialogPtr dlg, EventRecord *event, short *itemHit);
pascal Boolean PlanetCommFilter(int32_t unused, EventRecord *ev, short *itemHit);
extern pascal Boolean PortFilter(int32_t unused, EventRecord *ev, short *itemHit);
extern pascal Boolean TextDialogFilter(int32_t unused, EventRecord *ev, short *itemHit);
pascal Boolean KeyFilter(DialogPtr dialog, EventRecord *ev, short *itemHit);
pascal Boolean MissionInfoFilter(int32_t unused, EventRecord *ev, short *itemHit);
pascal Boolean OutfitFilter(int32_t unused, EventRecord *ev, short *itemHit);
pascal Boolean PlayerInfoFilter(int32_t unused, EventRecord *ev, short *itemHit);
pascal Boolean PlunderFilter(int32_t unused, EventRecord *ev, short *itemHit);
pascal Boolean RaceFilter(int32_t unused, EventRecord *ev, short *itemHit);
pascal Boolean ShipyardFilter(int32_t unused, EventRecord *ev, short *itemHit);
extern pascal Boolean TradeFilter(int32_t unused, EventRecord *ev, short *itemHit);

#pragma cplusplus on
EXTERN_CPP_BEGIN
extern TEHandle offerTextHandle;
EXTERN_CPP_END
#pragma cplusplus reset
#define kMissionButtonLabelCount 2
#pragma cplusplus on
EXTERN_CPP_BEGIN
extern unsigned char missionButtonLabel[kMissionButtonLabelCount][256];

extern TEHandle textDialogTextHandle;
EXTERN_CPP_END
#pragma cplusplus reset
extern short DoHaggleDialog(Boolean raise, short chance);
extern void ScrollDialogText(DialogPtr dlg, short item, TEHandle hTE,
                             short dv, Boolean force);
extern void PlayQTMovie(unsigned char *name, unsigned char doubled,
                        unsigned char fade);
/* mode: what the number is for */
#define kQtyBuy  0
#define kQtySell 1
#define kQtyBet  2
extern int32_t DoQuantityDialog(int32_t maxCount, short mode);
#pragma cplusplus on
EXTERN_CPP_BEGIN
extern ScrollRec **missionList;
EXTERN_CPP_END
#pragma cplusplus reset

#ifdef __cplusplus
}
#endif

#endif
