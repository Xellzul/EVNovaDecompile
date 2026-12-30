/* systems, stellar objects, governments and the map */
#ifndef STELLAR_H
#define STELLAR_H
#include "gametypes.h"
#include "macport.h"
#include "shipobj.h"
#include "spriteworld.h"

/* the bar behind the selected line of the escort menu */
#define kEscortMenuBarInset  4
#define kEscortMenuBarTop    30
#define kEscortMenuBarBottom 43
#define kEscortMenuStepHigh  18
typedef Rect RectArg;
#define kServiceTrade     0
#define kServiceOutfitter 1
#define kServiceShipyard  2
#define kServices         3

/* dosystemmap.c */
extern void DoSystemMap(void);
extern void MapDialogUpdate(void);
extern void CompactHyperRoute(void);
extern void SpoolNextHyperRouteDest(void);
extern void DrawMapInFloatingFrame(void);
extern void ShowFloatingMap(void);
extern void RecalcAllMapInfluence(Rect *r);
extern void RecalcMapInfluence(short left, short top, short right, short bottom, Rect *r);
extern Boolean AddSystemInfluenceToMap(short sys, Rect *r);

/* engineutils.c */
extern short FindNearestThreatToPlayer(void);
extern short FindNearestStellar(ShipObj *ship);
extern void ColorCodeShip(ShipObj *ship, RGBColor *color);
extern void ColorCodeStellar(SpobRecord *spob, RGBColor *color);
extern void ColorCodeSystem(short sys, RGBColor *color);
extern short EscapeStellarSearch(short sys);
short RecursiveEscapeStellarSearch(short sys);
extern void AutoSetExploration(short sys, short maxDepth, short level);
void RecursiveAutoExplore(short sys, short depth, short level);
extern void DisplayMessage(short index);
extern void FadeScreenOut(void);
extern void FadeScreenIn(void);
extern void RestoreOrigClut(void);
extern Boolean SystemTradesGoods(short sysID, short commodity);
extern Boolean SystemHasService(short sysID, short kind);
extern unsigned char SystemIsInhabited(short sys);
extern Boolean StellarsAreDistant(short a, short b);
extern short CalcPortDemand(short commodity, uint32_t flags);
extern void SetupPortAvailableShipTypes(SpobRecord *port);
extern Boolean SetupPortAvailableItems(SpobRecord *port);
extern float RandomSkillLevel(short type);
extern Boolean AlliedWithPlayer(ShipObj *ship);
extern short FindActiveCoLocatedSystem(short sys);
extern void SetSystemBackgroundColor(void);
extern void SetSystemBackgroundBackColor(void);
extern Boolean GovtAllies(short a, short b);
extern Boolean GovtEnemies(short a, short b);
extern Boolean StellarsAreIdentical(short a, short b);

/* gameloop.c */
extern void HandleStellarSystemVisibility(void);

/* initevnova.c */
extern short SpawnStellarDefenseShip(short stellar);

/* mission.c */
extern Boolean ValidAuxShipSystem(short sys, short slot);

/* missionmap.c */
extern void RecalcMissionSystsForMap(void);

/* syststate.c */
extern void InitStatus(void);
extern void HandleStatus(void);

/* tradedlg.c */
extern void DrawEscortMenuInFrame(void);
extern void ShowEscortMenu(void);
extern void SetupDialogs(void);
extern void DisposeDialogs(void);

/* sources/link/globaldefs.c */
extern void (DrawMap)(RectArg box);
extern void (DrawMapInfluence)(RectArg bounds);

/* the variables, by the file that defines them */

/* bardlg.c */
extern DialogPtr newsDialog;

/* dosystemmap.c */
extern double mapZoom;
extern double floatingMapZoom;

/* dosystemsearch.c */
extern RgnHandle mapCursorSwitchRgn;
extern PicHandle nebulaPic[kMaxNebulae][kNebulaPicFrames];
extern PicHandle mapBackgroundPic;
extern Boolean partialMapDialogUpdate;
extern Boolean didUpdateMap;
extern Boolean canZoomIn;
extern Boolean canZoomOut;
extern Boolean showClearRouteButton;
extern Boolean doneFlag[];
extern Boolean influenceCoordsCached;
extern short missionSyst[];
extern short selSystem;
extern short influenceStepSize;
extern short nextInfluenceSyst;
extern unsigned char influenceValue[kInfluenceGridSize][kInfluenceGridSize][kInfluenceLayers];
extern unsigned char influenceOwner[kInfluenceGridSize][kInfluenceGridSize][kInfluenceLayers];

/* engineutils.c */
extern short maxAutoExploreJumps;

/* initevnova.c */
/* the stellar the player is docked at, or landed on */
extern SpobRecord *dockedPort;
extern short hypergateMapModeStellar;
extern RGBColor floatingBorderColor;

/* portcolors.c */
extern RGBColor *cyanColor;

/* tradedlg.c */
extern PictCacheSlot iconCache[kPictCacheSlots];
extern DialogPtr shipDescDialog;
extern short nagCount;

#endif
