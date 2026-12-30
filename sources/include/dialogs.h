/* the game's own dialogs and the widgets they share */
#ifndef DIALOGS_H
#define DIALOGS_H
#include "gametypes.h"
#include "macport.h"
#include "shipobj.h"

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

#define IsDoneKey(key)  (IsReturnChar(key) || (key) == kEscapeChar)

#define IsArrowKey(c) \
    ((c) == kLeftArrowChar || (c) == kRightArrowChar || (c) == kUpArrowChar || (c) == kDownArrowChar)

/* desc-resource display flags */
#define kDescMovieAfter     0x0001
#define kDescMovieDoubled   0x0002
#define kDescMovieFade      0x0004

#define kCommModeShip   0 /* commDialogMode */
#define kCommModePlanet 1
#define kCommModeEscort 2
#define kButtonPieceCount 9
/* the buttons of each dialog */
#define kMapButtons           6
#define kShipyardButtons      5
#define kOutfitButtons        5
#define kTradeButtons         3
#define kCommButtons          3
#define kStellarCommButtons   3
#define kSingleMissionButtons 4
#define kEscortButtons        4
#define kPlunderButtons       6
#define kBarButtons           6
#define kTextButtons          3
#define kRacers               4
#define kRaceButtons          6  /* done, help, the racers */
#define kRacerPicts           4  /* at rest, pressed, won, lost */
#define kInfoTexts            3  /* the player info dialog's: cargo, extras, honors */
#define kMapButtonSlots       5  /* BUG: DrawMapButtons sets a sixth, shipyardButtonTable[0] */
#define kModeBuyShip  0 /* shipBuyMode */
#define kModeHireShip 1

#define NoteRuntimeError(buf, index) \
    (GetIndString(buf, kRuntimeErrorStrList, index), EVNoteAlert(buf))

#define kMissionButtonLabelCount 2

/* mode: what the number is for */
#define kQtyBuy  0
#define kQtySell 1
#define kQtyBet  2

/* bardlg.c */
extern void DoBarDialog(void);
extern Boolean BarFilter(int32_t unused, EventRecord *ev, short *itemHit);
extern void BarDialogUpdate(void);
extern void DoNewsDialog(void);
void NewsDialogUpdate(void);
Boolean NewsDialogFilter(int32_t unused, EventRecord *ev, short *itemHit);
extern void RandomizeNewsDialog(void);
extern void DoRaceDialog(void);
Boolean RaceFilter(int32_t unused, EventRecord *ev, short *itemHit);
void RaceDialogUpdate(void);

/* buttons.c */
extern short TrackTradeButtons(Point where);
extern void DrawTradeButtons(short hilited);
extern short TrackCapAssignButtons(Point where);
extern void DrawCapAssignButtons(short hilited);
extern short TrackCommDialogButtons(Point where);
extern void DrawCommDialogButtons(short hilited);
extern short TrackPlanetCommDialogButtons(Point where);
extern void DrawPlanetCommDialogButtons(short hilited);
extern short TrackMissionButtons(Point where);
extern void DrawMissionButtons(short hilited);
extern short TrackMissionInfoButtons(Point where);
extern void DrawMissionInfoButtons(short hilited);
extern short TrackSingleMissionButtons(Point where);
extern void DrawSingleMissionButtons(short hilited);
extern short TrackPlayerInfoButtons(short page, Point where);
extern void DrawPlayerInfoButtons(short page, short hilited);
extern short TrackEscortButtons(Point where);
extern void DrawEscortButtons(short hilited);
extern short TrackHaggleButtons(Point where);
extern void DrawHaggleButtons(short hilited);
extern short TrackPlunderButtons(Point where);
extern void DrawPlunderButtons(short hilited);
extern short TrackBarButtons(Point where);
extern void DrawBarButtons(short hilited);
extern Boolean TrackOkButton(Rect box);
extern void DrawOkButton(Rect box, Boolean hilited);
extern short TrackTextButtons(Point where);
extern void DrawTextButtons(short hilited);
extern void DrawRaceButtons(short hilited);
extern short TrackRaceButtons(Point where);
extern void InitButtons(void);
extern void DisposeButtons(void);
extern void DrawButton(CGrafPtr port, Rect *bounds, unsigned char *label,
                       short state, short selected, PicHandle pic);

/* comm.c */
extern void RedrawComm(unsigned char noBlit);

/* commdlg.c */
extern void DoCommDialog(short shipIndex);
short DoShipCommPayment(void);
Boolean CommFilter(int32_t unused, EventRecord *ev, short *itemHit);
void CommDialogUpdate(void);
extern void DoPlanetCommDialog(short stellar);
Boolean PlanetCommFilter(int32_t unused, EventRecord *ev, short *itemHit);
void PlanetCommDialogUpdate(void);
extern short DoHaggleDialog(Boolean raise, short chance);
Boolean HaggleFilter(int32_t unused, EventRecord *ev, short *itemHit);
void HaggleDialogUpdate(void);
extern void DoPlunderDialog(void);
void SetPlunderValues(void);
Boolean PlunderFilter(int32_t unused, EventRecord *ev, short *itemHit);
void PlunderDialogUpdate(void);
extern void DoEscortDialog(ShipObj *ship);
extern Boolean EscortFilter(int32_t unused, EventRecord *ev, short *itemHit);
void EscortDialogUpdate(void);

/* dialogmgr.c */
extern void DrawDialog(DialogPtr dlg);
extern void SetDialogGWorld(DialogPtr dlg);

/* dosystemmap.c */
extern void ScrollMapDisplay(short dh, short dv);
extern Boolean MapFilter(DialogPtr dlg, EventRecord *event, short *itemHit);
extern void CueNextHyperRouteDest(void);

/* dosystemsearch.c */
extern void DoSystemSearch(void);

/* gameutils.c */
extern void CenterWindow(void *front, void *window);

/* keydlg.c */
extern void DoKeyDialog(void);
Boolean KeyFilter(DialogPtr dialog, EventRecord *ev, short *itemHit);
void KeyDialogUpdate(void);

/* listdefdraw.c */
extern void MissionListDefinition(short lMessage, Boolean lSelect, Rect *lRect, int32_t lCell,
                         short lDataOffset, short lDataLen, ScrollRec **lHandle);

/* mainscreen.c */
extern void PrefsDialogUpdate(void);
extern void DoPrefsDialog(void);

/* mission.c */
extern void DoMissionDialog(void);
extern void MissionDialogUpdate(void);
void SetupMissionInfoList(void);
extern void DoMissionInfoDialog(void);
Boolean MissionInfoFilter(int32_t unused, EventRecord *ev, short *itemHit);
void MissionInfoDialogUpdate(void);
extern void SingleMissionDialogUpdate(void);

/* newpilotdlg.c */
extern Boolean DoNewPilotNameDialog(Boolean *strictPlay);

/* portbuttons.c */
extern short TrackPlanetButtons(Point where);
extern void DrawPlanetButtons(short selected);

/* shipyardbuttons.c */
extern short TrackMapButtons(Point where);
extern void DrawMapButtons(short hilited);
extern short TrackShipyardButtons(Point where);
void DrawShipyardButtons(short hilited);
extern short TrackOutfitButtons(Point where);
extern void DrawOutfitButtons(short hilited);

/* tradedlg.c */
extern void DoTradeDialog(void);
extern Boolean TradeFilter(int32_t unused, EventRecord *ev, short *itemHit);
void TradeDialogUpdate(void);
extern void DoOutfitDialog(void);
Boolean OutfitFilter(int32_t unused, EventRecord *ev, short *itemHit);
void OutfitDialogUpdate(void);
extern void DoPortDialog(SpobRecord *spob, short stellar);
extern Boolean PortFilter(int32_t unused, EventRecord *ev, short *itemHit);
extern void PortDialogUpdate(void);
extern void MyModalDialog(DialogPtr dlg, void *eventProc, short *itemHit,
                           short *modifiers);
extern void DoShipyardDialog(void);
Boolean ShipyardFilter(int32_t unused, EventRecord *ev, short *itemHit);
void ShipyardDialogUpdate();
void DoShipyardDescription(short ship);
Boolean ShipDescFilter(int32_t unused, EventRecord *ev, short *itemHit);
extern void ShipDescDialogUpdate(void);
extern void EVNoteAlert(const unsigned char *text);
extern Boolean EVYesNoDialog(unsigned char *text);
extern Boolean EVTextInputDialog(unsigned char *prompt, unsigned char *initial,
                              short maxLen);
extern Boolean DoCapturedShipAssignmentDialog(void);
void CapturedAssignmentDialogUpdate(void);
extern void ShowTextDialog(Boolean allowMap, Boolean redrawMission,
                           Boolean showMovie);
extern void ScrollDialogText(DialogPtr dlg, short item, TEHandle hTE,
                             short dv, Boolean force);
extern Boolean TextDialogFilter(int32_t unused, EventRecord *ev, short *itemHit);
extern void TextDialogUpdate(void);
extern void DoPlayerInfoDialog(void);
Boolean PlayerInfoFilter(int32_t unused, EventRecord *ev, short *itemHit);
void PlayerInfoDialogUpdate(void);
extern void SetupPlayerInfoText(void);
extern void PlayQTMovie(unsigned char *name, unsigned char doubled,
                        unsigned char fade);
extern int32_t DoQuantityDialog(int32_t maxCount, short mode);

/* the variables, by the file that defines them */

/* bardlg.c */
extern PicHandle newsPic;
extern PicHandle barPic;
extern PicHandle barBackgroundPic;
extern PicHandle raceBackgroundPic;
extern PicHandle raceButtonPic[kRacers][kRacerPicts];
extern DialogPtr barDialog;
extern DialogPtr raceDialog;
extern char barDescText[];
extern short racePick;
extern short raceWinner;
extern short lastRaceWinner;
extern short raceCount;
extern int32_t raceBetAmount;

/* buttons.c */
extern GWorldContainer buttonPort;
extern GWorldContainer buttonImagePort;
extern GWorldContainer buttonMaskPort;
extern short mapButtonTable[kMapButtonSlots];
extern short shipyardButtonTable[kShipyardButtons];
extern short outfitButtonTable[kOutfitButtons];
extern short planetButtonTable[];
extern short singleMissionButtonTable[kSingleMissionButtons];
extern RGBColor buttonColor[3];
extern Rect buttonPieceRect[kButtonPieceCount];
extern unsigned char missionButtonLabel[kMissionButtonLabelCount][256];

/* commdlg.c */
extern DialogPtr commDialog;
extern DialogPtr haggleDialog;
extern DialogPtr plunderDialog;
extern short haggleMode;
extern short responseRandom;
extern short adviceDisasterRandom;
extern short salvageType;
extern short salvageQty;
extern short salvageAmmoQty;
extern short salvageFuelQty;
extern short captureOdds;
extern int32_t salvageCredits;
extern int32_t initialHaggleVal;
extern int32_t haggleVal;
extern float bribeFlux;
extern Boolean hatesPlayer;
extern Boolean willTakeBribe;
extern Boolean hasDemandedTribute;
extern Boolean commShipXeno;
extern Boolean releaseCommEscort;
extern Boolean canUpgradeEscort;
extern Boolean canSellEscort;
extern PicHandle commShipPic;
extern PicHandle commBackgroundPic;
extern PicHandle haggleBackgroundPic;
extern PicHandle plunderBackgroundPic;
extern ShipObj *commShip;
extern unsigned char commResponseString[];
extern unsigned char adviceString[];
extern unsigned char stellarTypeStr[];
extern unsigned char shipClassStr[];
extern unsigned char shipGovtStr[];
extern short commDialogMode;

/* dosystemsearch.c */
extern Boolean multiArrowsOnSingleSystem;
extern short greenMissionSyst;
extern DialogPtr mapDialog;

/* fontcache.c */
extern short timesFont;

/* initevnova.c */
extern Boolean gQuit;
extern short selTradeItem;
extern short basePrice[];
extern short dockedPortItems[];
extern short dockedPortShipTypes[];
extern unsigned char shipyardLongNames[kMaxShipTypes][256];
extern unsigned char lcOutfitName[kMaxOutfits][256];
extern unsigned char lcPluralOutfitName[kMaxOutfits][256];
extern unsigned char govtShortNames[kMaxGovts][256];
extern unsigned char shipCommNames[kMaxShipTypes][256];
extern char descTextPtr[];
extern char textShowString[];
extern short descResourcePictId;
extern Boolean screenFaded;
extern int32_t gSystemVersion;
extern short buttonFontID;
extern short buttonFontSize;

/* listdefdraw.c */
extern Boolean canRefuseMission;
extern Boolean showAbortMissionButton;
extern Boolean reenterMissionDialog;
extern PicHandle missionInfoBackgroundPic;
extern short missionsOutside;
extern short selMissionListItem;
extern short selMissionInfoListItem;
extern short nextPortMission;
extern DialogPtr missionDialog;
extern DialogPtr missionInfoDialog;
extern ScrollRec **missionList;
extern uint32_t missionOfferTime;
extern TEHandle offerTextHandle;

/* mainscreenrollover.c */
extern PicHandle keyPic;
extern short keyDialogSel;
extern DialogPtr prefsDialog;
extern DialogPtr keyDialog;
extern ShortPoint menuTopCorner;
extern Boolean mainScreenBackgroundDirty;

/* portcolors.c */
extern RGBColor rgbRed;
extern RGBColor *redColor;

/* tradedlg.c */
extern DialogPtr depthDialog;
extern DialogPtr loadingDialog;
extern DialogPtr tradeDialog;
extern DialogPtr portDialog;
extern DialogPtr qtyDialog;
extern DialogPtr textDialog;
extern DialogPtr outfitDialog;
extern DialogPtr outfitDescDialog;
extern DialogPtr shipyardDialog;
extern DialogPtr infoDialog;
extern DialogPtr captureDialog;
extern char dialogDescTextPtr[];
extern short selOutfitItem;
extern short selShipyardItem;
extern short selOutfitListItem;
extern short selPlayerInfoMode;
extern short selShipListItem;
extern short lastClickItem;
extern short outfitScroll;
extern short shipyardScroll;
extern short shipBuyMode;
extern uint32_t lastClickTime;
extern float priceFluxMult[2];
extern PicHandle portBackgroundPic;
extern PicHandle bigShipPic;
extern PicHandle shipyardBackgroundPic;
extern PicHandle outfitBackgroundPic;
extern PicHandle shipDescBackgroundPic;
extern PicHandle captureBackgroundPic;
extern PicHandle tradeBackgroundPic;
extern PicHandle playerInfoBackgroundPic[kBackdropPicts];
extern PicHandle textDialogBackgroundPic[kBackdropPicts];
extern PicHandle previewPic;
extern SoundRef planetSnd;
extern Boolean canBuy;
extern Boolean canSell;
extern Boolean canDoMissions;
extern Boolean shipyardEgg;
extern Boolean didOutfit;
extern Boolean didBuyShip;
extern Boolean boughtMap;
extern Boolean boughtID;
extern Boolean canScrollTextUp;
extern Boolean canScrollTextDown;
extern Boolean portBuysNoOutfits;
extern unsigned char textInputString[];
extern Rect listScreenRect[];
extern Rect listPicScreenRect[];
extern TEHandle textDialogTextHandle;
extern uint32_t lastTextScrollTime;
extern uint32_t ambientNoiseDelay;
extern GWorldContainer planetPicContainer;
extern char playerInfoText[kInfoTexts][4096];
extern short previewPicID;
extern RGBColor shopGridColor[2];

#endif
