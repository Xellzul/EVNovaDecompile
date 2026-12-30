/* systems, stellar objects, governments and the map */
#ifndef STELLAR_H
#define STELLAR_H
#include "gametypes.h"
#include "macport.h"
#include "shipobj.h"
#include "spriteworld.h"
#ifdef CEFIX
#include "cefix.h"
#endif

#ifdef __cplusplus
extern "C" {
#endif

/* the stellar the player is docked at, or landed on */
#pragma cplusplus on
EXTERN_CPP_BEGIN
extern SpobRecord *dockedPort;
EXTERN_CPP_END
#pragma cplusplus reset

extern Boolean AddSystemInfluenceToMap(short sys, Rect *r);
extern void CompactHyperRoute(void);
extern Boolean AlliedWithPlayer(ShipObj *ship);
extern void AutoSetExploration(short sys, short maxDepth, short level);
extern short CalcPortDemand(short commodity, uint32_t flags);
extern void SpoolNextHyperRouteDest(void);
extern void DrawMapInFloatingFrame(void);
extern void ColorCodeShip(ShipObj *ship, RGBColor *color);
extern void ColorCodeStellar(SpobRecord *spob, RGBColor *color);
extern void ColorCodeSystem(short sys, RGBColor *color);
#pragma cplusplus on
EXTERN_CPP_BEGIN
extern short nagCount;
extern RgnHandle mapCursorSwitchRgn;
EXTERN_CPP_END
#pragma cplusplus reset
extern void DisplayMessage(short index);
extern void DisposeDialogs(void);
extern void DoSystemMap(void);
#if TARGET_OS_MAC || NOVA_VER <= 10006
extern void DrawEscortMenuInFrame();
#else
extern void DrawEscortMenuInFrame(void);
#endif
/* the bar behind the selected line of the escort menu */
#define kEscortMenuBarInset  4
#define kEscortMenuBarTop    30
#define kEscortMenuBarBottom 43
#define kEscortMenuStepHigh  18
#if !TARGET_OS_MAC && NOVA_VER <= 10006
/* the old port passes the address of a copy, made field by field */
typedef const Rect *RectArg;
#define RectOf(arg) (*(arg))
#define CallWithRectCopy(func, rect) \
    do { \
        Rect copy; \
        copy.top = (rect).top; \
        copy.left = (rect).left; \
        copy.bottom = (rect).bottom; \
        copy.right = (rect).right; \
        (func)(&copy); \
    } while (0)
#define DrawMap(rect) CallWithRectCopy(DrawMap, rect)
#define DrawMapInfluence(rect) CallWithRectCopy(DrawMapInfluence, rect)
#else
typedef Rect RectArg;
#define RectOf(arg) (arg)
#endif
extern void (DrawMap)(RectArg box);
extern void (DrawMapInfluence)(RectArg bounds);
extern short EscapeStellarSearch(short sys);
extern void FadeScreenIn(void);
extern void FadeScreenOut(void);
extern short FindActiveCoLocatedSystem(short sys);
extern short FindNearestStellar(ShipObj *ship);
extern short FindNearestThreatToPlayer(void);
extern int32_t IMFixMul(int32_t a, int32_t b);
extern void HandleStatus(void);
extern void HandleStellarSystemVisibility(void);
extern void SetupDialogs(void);
extern void InitStatus(void);
extern void MapDialogUpdate(void);
extern float RandomSkillLevel(short type);
extern uint32_t ReadTickMilliseconds(void);
extern void RecalcAllMapInfluence(Rect *r);
extern void RecalcMapInfluence(short left, short top, short right, short bottom, Rect *r);
extern void RecalcMissionSystsForMap(void);
void RecursiveAutoExplore(short sys, short depth, short level);
short RecursiveEscapeStellarSearch(short sys);
extern void ShowEscortMenu(void);
extern void RestoreOrigClut(void);
extern void SetSystemBackgroundBackColor(void);
extern void SetSystemBackgroundColor(void);
extern Boolean SetupPortAvailableItems(SpobRecord *port);
extern void SetupPortAvailableShipTypes(SpobRecord *port);
extern void ShowFloatingMap(void);
extern Boolean StellarsAreDistant(short a, short b);
extern Boolean StellarsAreIdentical(short a, short b);
#define kServiceTrade     0
#define kServiceOutfitter 1
#define kServiceShipyard  2
#define kServices         3
extern Boolean SystemHasService(short sysID, short kind);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
extern Bool SystemIsInhabited(int sys);
#else
extern Bool SystemIsInhabited(short sys);
#endif
extern Boolean SystemTradesGoods(short sysID, short commodity);
extern Boolean ValidAuxShipSystem(short sys, short slot);
#pragma cplusplus on
EXTERN_CPP_BEGIN
extern Boolean canZoomIn;
extern Boolean canZoomOut;
#if !TARGET_OS_MAC
EXTERN_CPP_END
#pragma cplusplus reset
extern RGBColor *cyanColor;
#if NOVA_VER <= 10006
extern RGBColor rgbCyan;
#define cyanColor (&rgbCyan)
#endif
#endif
#pragma cplusplus on
EXTERN_CPP_BEGIN
extern Boolean didUpdateMap;
extern short maxAutoExploreJumps;
extern RGBColor floatingBorderColor;
extern double floatingMapZoom;
extern Boolean partialMapDialogUpdate;
extern short hypergateMapModeStellar;
extern Boolean influenceCoordsCached;
#ifdef CEFIX
extern unsigned char influenceOwner[kCEBordersWidth][kCEBordersHeight][kInfluenceLayers];
#else
extern unsigned char influenceOwner[kInfluenceGridSize][kInfluenceGridSize][kInfluenceLayers];
#endif
extern short influenceStepSize;
#ifdef CEFIX
extern unsigned char influenceValue[kCEBordersWidth][kCEBordersHeight][kInfluenceLayers];
#else
extern unsigned char influenceValue[kInfluenceGridSize][kInfluenceGridSize][kInfluenceLayers];
#endif
extern PicHandle mapBackgroundPic;
extern PicHandle nebulaPic[kMaxNebulae][kNebulaPicFrames];
extern Boolean doneFlag[];
EXTERN_CPP_END
#pragma cplusplus reset
extern double mapZoom;
#pragma cplusplus on
EXTERN_CPP_BEGIN
extern short missionSyst[];
extern short nextInfluenceSyst;
extern PictCacheSlot iconCache[kPictCacheSlots];
extern short selSystem;
extern Boolean showClearRouteButton;

extern DialogPtr shipDescDialog;
extern DialogPtr newsDialog;
EXTERN_CPP_END
#pragma cplusplus reset

extern Boolean GovtAllies(short a, short b);
extern Boolean GovtEnemies(short a, short b);
extern short SpawnStellarDefenseShip(short stellar);

#ifdef __cplusplus
}
#endif

#endif
