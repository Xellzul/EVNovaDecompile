/* the game's own dialogs and the widgets they share */
#ifndef DIALOGS_H
#define DIALOGS_H
#include "gametypes.h"
#include "render.h"
#include "toolbox.h"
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

#define IsReturnKey(key) ((key) == kReturnKeyCode || (key) == kEnterKeyCode)
#define IsDoneKey(key)  (IsReturnKey(key) || (key) == kEscapeKeyCode)

#define IsArrowKey(c) \
    ((c) == kLeftArrowKeyCode || (c) == kRightArrowKeyCode || (c) == kUpArrowKeyCode || (c) == kDownArrowKeyCode)

/* desc-resource display flags */
#define kDescMovieAfter   0x0001
#define kDescMovieDoubled 0x0002
#define kDescMovieFade    0x0004

#define kCommModeShip   0  /* commDialogMode */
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

#define kModeBuyShip  0  /* shipBuyMode */
#define kModeHireShip 1

#define NoteRuntimeError(buf, index) \
    (GetIndString(buf, kRuntimeErrorStrList, index), EVNoteAlert(buf))

#define kMissionButtonLabelCount 2

/* mode: what the number is for */
#define kQtyBuy  0
#define kQtySell 1
#define kQtyBet  2

/* Bar.c */
extern void DoBarDialog(void);
extern pascal Boolean BarFilter(long unused, EventRecord *ev, short *itemHit);
extern void BarDialogUpdate(void);
extern void DoNewsDialog(void);
void NewsDialogUpdate(void);
pascal Boolean NewsDialogFilter(long unused, EventRecord *ev, short *itemHit);
extern void RandomizeNewsDialog(void);
extern void DoRaceDialog(void);
pascal Boolean RaceFilter(long unused, EventRecord *ev, short *itemHit);
void RaceDialogUpdate(void);

/* Buttons.c */
extern short TrackMapButtons(Point where);
extern void DrawMapButtons(short hilited);
extern short TrackShipyardButtons(Point where);
void DrawShipyardButtons(short hilited);
extern short TrackOutfitButtons(Point where);
extern void DrawOutfitButtons(short hilited);
extern short TrackPlanetButtons(Point where);
extern void DrawPlanetButtons(short selected);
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

/* Communications.c */
extern void RedrawComm(unsigned char noBlit);
extern void DoCommDialog(short shipIndex);
short DoShipCommPayment(void);
pascal Boolean CommFilter(long unused, EventRecord *ev, short *itemHit);
void CommDialogUpdate(void);
extern void DoPlanetCommDialog(short stellar);
pascal Boolean PlanetCommFilter(long unused, EventRecord *ev, short *itemHit);
void PlanetCommDialogUpdate(void);
extern short DoHaggleDialog(Boolean raise, short chance);
pascal Boolean HaggleFilter(long unused, EventRecord *ev, short *itemHit);
void HaggleDialogUpdate(void);
extern void DoPlunderDialog(void);
void SetPlunderValues(void);
pascal Boolean PlunderFilter(long unused, EventRecord *ev, short *itemHit);
void PlunderDialogUpdate(void);
extern void DoEscortDialog(ShipObj *ship);
extern pascal Boolean EscortFilter(long unused, EventRecord *ev, short *itemHit);
void EscortDialogUpdate(void);

/* Interface.c */
extern void DoTradeDialog(void);
extern pascal Boolean TradeFilter(long unused, EventRecord *ev, short *itemHit);
void TradeDialogUpdate(void);
extern void DoOutfitDialog(void);
pascal Boolean OutfitFilter(long unused, EventRecord *ev, short *itemHit);
void OutfitDialogUpdate(void);
extern void DoPortDialog(SpobRecord *spob, short stellar);
extern pascal Boolean PortFilter(long unused, EventRecord *ev, short *itemHit);
extern void PortDialogUpdate(void);
extern void MyModalDialog(DialogPtr dlg, void *eventProc, short *itemHit,
                           short *modifiers);
extern void DoShipyardDialog(void);
pascal Boolean ShipyardFilter(long unused, EventRecord *ev, short *itemHit);
void ShipyardDialogUpdate(); /* empty parentheses: DoShipyardDialog passes it the dialog */
void DoShipyardDescription(short ship);
pascal Boolean ShipDescFilter(long unused, EventRecord *ev, short *itemHit);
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
extern pascal Boolean TextDialogFilter(long unused, EventRecord *ev, short *itemHit);
extern void TextDialogUpdate(void);
extern void DoPlayerInfoDialog(void);
pascal Boolean PlayerInfoFilter(long unused, EventRecord *ev, short *itemHit);
void PlayerInfoDialogUpdate(void);
extern void SetupPlayerInfoText(void);
extern void PlayQTMovie(unsigned char *name, unsigned char doubled,
                        unsigned char fade);
extern long DoQuantityDialog(long maxCount, short mode);

/* Main Screen.c */
extern void DoPrefsDialog(void);
extern Boolean DoNewPilotNameDialog(Boolean *strictPlay);
pascal Boolean KeyFilter(DialogPtr dialog, EventRecord *ev, short *itemHit);
void KeyDialogUpdate(void);

/* Map.c */
extern void ScrollMapDisplay(short dh, short dv);
extern pascal Boolean MapFilter(DialogPtr dlg, EventRecord *event, short *itemHit);
extern void CueNextHyperRouteDest(void);
extern void DoSystemSearch(void);

/* Missions.c */
extern void DoMissionDialog(void);
extern void MissionDialogUpdate(void);
void SetupMissionInfoList(void);
extern void DoMissionInfoDialog(void);
pascal Boolean MissionInfoFilter(long unused, EventRecord *ev, short *itemHit);
void MissionInfoDialogUpdate(void);
extern void SingleMissionDialogUpdate(void);

/* Util.c */
extern void CenterWindow(void *front, void *window);

/* the Toolbox */
extern void DrawDialog(DialogPtr dlg);

/* the variables, by the file that defines them */

/* Bar.c */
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
extern long raceBetAmount;

/* Buttons.c */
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

/* Communications.c */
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
extern long salvageCredits;
extern long initialHaggleVal;
extern long haggleVal;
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

/* Globals.c */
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
extern long gSystemVersion;
extern short buttonFontID;
extern short buttonFontSize;

/* Interface.c */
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
extern unsigned long lastClickTime;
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
extern unsigned long lastTextScrollTime;
extern unsigned long ambientNoiseDelay;
extern GWorldContainer planetPicContainer;
extern char playerInfoText[kInfoTexts][4096];
extern short previewPicID;
extern RGBColor shopGridColor[2];

/* Main Screen.c */
extern PicHandle keyPic;
extern short keyDialogSel;
extern DialogPtr prefsDialog;
extern DialogPtr keyDialog;
extern ShortPoint menuTopCorner;
extern Boolean mainScreenBackgroundDirty;

/* Map.c */
extern Boolean multiArrowsOnSingleSystem;
extern short greenMissionSyst;
extern DialogPtr mapDialog;

/* Missions.c */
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
extern ListHandle missionList;
extern unsigned long missionOfferTime;
extern TEHandle offerTextHandle;

#endif
