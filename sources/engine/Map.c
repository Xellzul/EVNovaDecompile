/* the galaxy map dialog, its drawing, filters and jump routes */
#include "piratedcodes.h"
#include "ships.h"
#include "dialogs.h"
#include "game.h"
#include "gameutil.h"
#include "player.h"
#include "missions.h"
#include "sound.h"
#include "stellar.h"
#include "space.h"
#include "rt3.h"

double mapZoom = 0.5625;
double floatingMapZoom = 0.5625;

#define kMapDlogID      2000
#define kMapPictID      8509
#define kNebulaPictBase 9500

/* DLOG 2000's items; 1 is kItemAccept and 3 kMapPictItem */
#define kMapInfoItem   2  /* the selected system's panel */
#define kMapRouteItem  6  /* the destination and route panel */
#define kMapCursorItem 7

/* what TrackMapButtons returns */
#define kMapDoneButton       0
#define kMapZoomOutButton    1
#define kMapZoomInButton     2
#define kMapClearRouteButton 3
#define kMapBordersButton    4
#define kMapSearchButton     5

/* the systems' names are drawn up to this zoom; a larger one shows more of the map */
#define kMaxNamesZoom 1.1

// i386 0x000121a3 ppc 0x00015bbc
void DoSystemMap(void)
{
    unsigned long long key;
    short routeLen;
    short i;
    short j;
    short m;
    short prev;
    short found;
    short y;
    short s2;
    short savedStellar;
    short w;
    short h;
    Boolean canAdd;
    short k;
    long lastClickTime; /* these two are written only */
    short lastClickSystem;
    Boolean isMissionSyst;
    Boolean isGreenMissionSyst;
    Boolean hyperlinked;
    unsigned char savedShow;
    Boolean done;
    Rect box;
    Rect r;
    Rect mapBox;
    Rect portRect;
    short itemHit;
    short itemType;
    Handle item;
    ShortPoint savedScroll;
    Point mouse;
    Point prevMouse;
    Point anchor;
    char mismatch[kMapCodes];
    ShortPoint pos;
    ShortPoint click; /* written only */

    done = 0;
    if (screenFaded != 0)
        return;
    ShowTheCursor();
    mapDialog = NULL;
    mapDialog = GetNewDialog(kMapDlogID, NULL, (WindowRef)-1L);
    if (mapDialog == NULL)
        return;
    key = RT3_GetLicenseCode();
    CHECK_MAP_CODES(mismatch, key);
    for (i = 0; i < kMapCodes; i++) {
        if (mismatch[i] == 0) {
            for (j = 0; j < kMaxSystemLinks; j++)
                systemData[shipData->curSystem].links[j] = -1;
            break;
        }
    }
    savedShow = settings.showMapBorders;
    influenceCoordsCached = 0;
    savedStellar = shipData->targetStellar;
    if (mapZoom <= 0.0)
        mapZoom = 1.0;
    CompactHyperRoute();
    showClearRouteButton = 0;
    if (hypergateMapMode == 0) {
        for (i = 1; i < kMaxHyperRoute; i++) {
            if (hyperRoute[i] != -1)
                showClearRouteButton = 1;
        }
    }
    for (i = 0; i < kMaxNebulae; i++) {
        if (nebulaData[i].loaded != 0 && nebulaData[i].explored != 0) {
            for (j = 0; j < kNebulaPicFrames; j++)
                nebulaPic[i][j] = GetPicture(kNebulaPictBase + i * kNebulaPicFrames + j);
        }
    }
    mapCursorSwitchRgn = 0;
    partialMapDialogUpdate = 0;
    for (y = 0; y < kInfluenceGridSize; y++) {
        for (found = 0; found < kInfluenceGridSize; found++) {
            for (k = 0; k < kInfluenceLayers; k++) {
                influenceOwner[found][y][k] = 0;
                influenceValue[found][y][k] = 0;
            }
        }
    }
    RecalcMissionSystsForMap();
    if (shipData->navTargetKind == kNavTargetLink && shipData->targetStellar != -1 && onPlanet == 0)
        selSystem = FindActiveCoLocatedSystem(systemData[shipData->curSystem].links[shipData->targetStellar]);
    else
        selSystem = shipData->curSystem;
    RedrawNebulaeOffscreen();
    mapBackgroundPic = GetPicture(kMapPictID);
    CenterWindow(GetDialogWindow(mapDialog), gWind);
    ShowWindowNoFlash(GetDialogWindow(mapDialog));
    SWSetPortToWindow(gSpriteWorld);
    SetPort(GetDialogPort(mapDialog));
    lastClickTime = 0;
    lastClickSystem = -1;
    FlushEvents(everyEvent - diskMask, 0);
    InvalWindowRect(GetDialogWindow(mapDialog), GetDialogPortRect(mapDialog));
    MapDialogUpdate();
    SelectWindow(GetDialogWindow(mapDialog));
    BringToFront(GetDialogWindow(mapDialog));
    CreateMapTriggerRgn();
    GetDialogItem(mapDialog, kMapPictItem, &itemType, &item, &mapBox);
    if (settings.showMapBorders != 0)
        RecalcAllMapInfluence(&mapBox);
    do {
        if (gQuit)
            done = 1;
        MyModalDialog(mapDialog, MapFilter, &itemHit, 0);
        if (itemHit == kItemAccept)
            done = 1;
        if (itemHit == kMapCursorItem) {
            InitCursor();
            cursorHidden = 0;
            ShowTheCursor();
        }
        if (itemHit == kMapBordersItem) {
            settings.showMapBorders = !settings.showMapBorders;
            InvalDialogItem(mapDialog, kMapBordersItem);
            InvalDialogItem(mapDialog, kMapPictItem);
            if (settings.showMapBorders != 0)
                RecalcAllMapInfluence(&box);
        }
        if (itemHit == kMapZoomOutItem && canZoomOut != 0) {
            mapZoom *= 1.333333;
            InvalDialogItem(mapDialog, kMapInfoItem);
            InvalDialogItem(mapDialog, kMapPictItem);
            InvalDialogItem(mapDialog, kMapZoomOutItem);
            InvalDialogItem(mapDialog, kMapZoomInItem);
            InvalDialogItem(mapDialog, kMapRouteItem);
            RedrawNebulaeOffscreen();
            if (settings.showMapBorders != 0)
                RecalcAllMapInfluence(&mapBox);
        }
        if (itemHit == kMapZoomInItem && canZoomIn != 0) {
            mapZoom *= 0.75;
            InvalDialogItem(mapDialog, kMapInfoItem);
            InvalDialogItem(mapDialog, kMapPictItem);
            InvalDialogItem(mapDialog, kMapZoomOutItem);
            InvalDialogItem(mapDialog, kMapZoomInItem);
            InvalDialogItem(mapDialog, kMapRouteItem);
            RedrawNebulaeOffscreen();
            if (settings.showMapBorders != 0)
                RecalcAllMapInfluence(&mapBox);
        }
        if (itemHit == kMapClearRouteItem) {
            for (i = 1; i < kMaxHyperRoute; i++)
                hyperRoute[i] = -1;
            hyperRoute[0] = shipData->curSystem;
            routeLen = 1;
            showClearRouteButton = 0;
            InvalDialogItem(mapDialog, kMapPictItem);
            InvalDialogItem(mapDialog, kMapRouteItem);
            InvalDialogItem(mapDialog, kMapClearRouteItem);
            MapDialogUpdate();
            shipData->targetStellar = -1;
            statusRedraw[kRedrawNav] = 1;
            DrawStatus();
        }
        if (itemHit == kMapSearchItem)
            DoSystemSearch();
        if (itemHit == kMapPictItem) {
            GetMouse(&mouse);
            prevMouse = mouse;
            GetDialogItem(mapDialog, kMapPictItem, &itemType, &item, &box);
            click.h = mouse.h - box.left;
            click.v = mouse.v - box.top;
            w = box.right - box.left;
            h = box.bottom - box.top;
            found = -1;
            for (i = 0; i < kMaxSystems; i++) {
                if (found != -1)
                    break;
                found = -1;
                if (systemData[i].loaded != 0) {
                    pos.h = systemData[i].pos.h;
                    pos.v = systemData[i].pos.v;
                    r.left = box.left + w / 2 + pos.h / mapZoom - mapScroll.h / mapZoom;
                    r.top = box.top + h / 2 + pos.v / mapZoom - mapScroll.v / mapZoom;
                    r.right = r.left;
                    r.bottom = r.top;
                    InsetRect(&r, -10, -10);
                    if (PtInRect(mouse, &r)) {
                        isMissionSyst = isGreenMissionSyst = hyperlinked = 0;
                        for (m = 0; m < kMaxMissionSysts; m++) {
                            if (i == missionSyst[m] && missionSyst[m] != -1) {
                                isMissionSyst = 1;
                                break;
                            }
                        }
                        if (greenMissionSyst == i)
                            isGreenMissionSyst = 1;
                        if (hypergateMapMode != 0 && hypergateMapModeStellar >= 0
                            && hypergateMapModeStellar < kMaxStellars) {
                            for (j = 0; j < kSpobHyperLinks; j++) {
                                if (stellarData[hypergateMapModeStellar].hyperLinks[j] != -1) {
                                    k = stellarData[stellarData[hypergateMapModeStellar].hyperLinks[j]].system;
                                    if (k < 0 || k >= kMaxSystems)
                                        k = FindSystemFromStellar(stellarData[hypergateMapModeStellar].hyperLinks[j]);
                                    k = FindActiveCoLocatedSystem(k);
                                    if (k == i) {
                                        hyperlinked = 1;
                                        break;
                                    }
                                }
                            }
                        }
                        if (hypergateMapMode != 0 && !hyperlinked && i != shipData->curSystem)
                            continue;
                        if (systemData[i].known != 0) {
                            found = i;
                            break;
                        }
                        if (isMissionSyst || isGreenMissionSyst || hyperlinked) {
                            found = i;
                            break;
                        }
                        if (KeyCheck(kShiftKeyCode) && routeLen > 1) { /* BUG: unset before the first shift-click */
                            prev = hyperRoute[routeLen - 1];
                            if (systemData[prev].pos.h == systemData[i].pos.h
                                && systemData[prev].pos.v == systemData[i].pos.v) {
                                found = i;
                                break;
                            }
                        } else {
                            prev = shipData->curSystem;
                        }
                        for (j = 0; j < kMaxSystemLinks; j++) {
                            if (systemData[prev].links[j] != -1) {
                                s2 = FindActiveCoLocatedSystem(systemData[prev].links[j]);
                                if (s2 == i) {
                                    found = s2;
                                    break;
                                }
                                if (systemData[s2].pos.h == systemData[i].pos.h
                                    && systemData[s2].pos.v == systemData[i].pos.v) {
                                    found = s2;
                                    break;
                                }
                            }
                        }
                    }
                }
            }
            if (found != -1)
                found = FindActiveCoLocatedSystem(found);
            if (found != -1) {
                InvalDialogItemTempRect(mapDialog, kMapInfoItem, r);
                InvalDialogItemTempRect(mapDialog, kMapPictItem, r);
                InvalDialogItemTempRect(mapDialog, kMapRouteItem, r);
                if (KeyCheck(kShiftKeyCode) && hypergateMapMode == 0) {
                    CompactHyperRoute();
                    routeLen = -1;
                    if (FindFirstCoLocatedSystem(shipData->curSystem)
                        == FindFirstCoLocatedSystem(found)) {
                        for (j = 0; j < kMaxHyperRoute; j++)
                            hyperRoute[j] = -1;
                    }
                    for (i = 1; i < kMaxHyperRoute; i++) {
                        if (hyperRoute[i] == -1)
                            break;
                        if (FindFirstCoLocatedSystem(hyperRoute[i])
                            == FindFirstCoLocatedSystem(found)) {
                            for (j = i; j < kMaxHyperRoute; j++)
                                hyperRoute[j] = -1;
                            break;
                        }
                    }
                    for (i = 1; i < kMaxHyperRoute; i++) {
                        if (hyperRoute[i] == -1) {
                            routeLen = i;
                            break;
                        }
                    }
                    if (routeLen == -1) {
                        if (hyperRoute[0] == -1)
                            hyperRoute[0] = shipData->curSystem;
                        routeLen = 1;
                    }
                    canAdd = 0;
                    if (routeLen > 1) {
                        prev = hyperRoute[routeLen - 1];
                        s2 = FindActiveCoLocatedSystem(prev);
                        if (s2 != prev && s2 != -1)
                            prev = s2;
                    } else
                        prev = shipData->curSystem;
                    if (systemData[prev].exploreLevel > kSystemUnexplored || systemData[found].known != 0) {
                        for (i = 0; i < kMaxSystemLinks; i++) {
                            if (systemData[prev].links[i] != -1) {
                                s2 = FindActiveCoLocatedSystem(systemData[prev].links[i]);
                                if (s2 == found) {
                                    canAdd = 1;
                                    break;
                                }
                            }
                        }
                    }
                    if (routeLen > 0) {
                        if (hyperRoute[routeLen - 1] >= 0 && hyperRoute[routeLen - 1] < kMaxSystems) {
                            if (systemData[hyperRoute[routeLen - 1]].pos.h == systemData[found].pos.h
                                && systemData[hyperRoute[routeLen - 1]].pos.v == systemData[found].pos.v) {
                                hyperRoute[routeLen - 1] = -1;
                                routeLen--;
                                canAdd = 0;
                            }
                        }
                    }
                    if (canAdd) {
                        if (routeLen != -1) {
                            if (hyperRoute[0] == -1)
                                hyperRoute[0] = shipData->curSystem;
                            hyperRoute[routeLen] = found;
                            routeLen++;
                            showClearRouteButton = 1;
                        } else {
                            hyperRoute[0] = shipData->curSystem;
                            hyperRoute[1] = found;
                            routeLen = 2;
                            showClearRouteButton = 1;
                        }
                        InvalDialogItemTempRect(mapDialog, kMapPictItem, r);
                        InvalDialogItemTempRect(mapDialog, kMapRouteItem, r);
                        InvalDialogItemTempRect(mapDialog, kMapClearRouteItem, r);
                        SetGWorldContainer(&loadPort);
                        ForeColor(blackColor);
                        PaintDialogBackground(mapDialog, mapBackgroundPic);
                        UnsetGWorldContainer(&loadPort);
                        SetPort(GetDialogPort(mapDialog));
                        DrawMapButtons(-1);
                        selSystem = found;
                    }
                } else {
                    selSystem = found;
                    if (onPlanet == 0) {
                        if (hypergateMapMode != 0) {
                            if (hyperlinked) {
                                shipData->navTargetKind = kNavTargetGate;
                                shipData->targetStellar = selSystem;
                            } else {
                                shipData->navTargetKind = -1;
                                shipData->targetStellar = -1;
                            }
                        } else {
                            s2 = -1;
                            for (i = 0; i < kMaxSystemLinks; i++) {
                                if (systemData[shipData->curSystem].links[i] != -1) {
                                    y = FindActiveCoLocatedSystem(systemData[shipData->curSystem].links[i]);
                                    if (found == y) {
                                        s2 = i;
                                        break;
                                    }
                                }
                            }
                            if (s2 != -1) {
                                shipData->navTargetKind = kNavTargetLink;
                                shipData->targetStellar = s2;
                                statusRedraw[kRedrawNav] = 1;
                                DrawStatus();
                                SetPort(GetDialogPort(mapDialog));
                            } else {
                                shipData->targetStellar = -1;
                                statusRedraw[kRedrawNav] = 1;
                                DrawStatus();
                                SetPort(GetDialogPort(mapDialog));
                            }
                        }
                    }
                }
            } else {
                if (StillDown()) {
                    GetMouse(&anchor);
                    prevMouse = anchor;
                    savedScroll = mapScroll;
                    while (StillDown()) {
                        BusyIdle();
                        prevMouse = mouse;
                        GetMouse(&mouse);
                        mapScroll.h = savedScroll.h - (mouse.h - anchor.h) * mapZoom;
                        mapScroll.v = savedScroll.v - (mouse.v - anchor.v) * mapZoom;
                        ScrollMapDisplay(mouse.h - prevMouse.h, mouse.v - prevMouse.v);
                    }
                    if (settings.showMapBorders != 0)
                        RecalcAllMapInfluence(&mapBox);
                    if (mapScroll.h != savedScroll.h || mapScroll.v != savedScroll.v)
                        MapDialogUpdate();
                }
            }
        }
    } while (!done);
    for (i = 0; i < kMaxNebulae; i++) {
        for (j = 0; j < kNebulaPicFrames; j++) {
            if (nebulaPic[i][j] != NULL) {
                HPurge((Handle)nebulaPic[i][j]);
                ReleaseResource((Handle)nebulaPic[i][j]);
                nebulaPic[i][j] = 0;
            }
        }
    }
    if (mapBackgroundPic != NULL) {
        ReleaseResource((Handle)mapBackgroundPic);
        mapBackgroundPic = NULL;
    }
    GetDialogHalfSize(mapDialog, w, h);
    if (mapCursorSwitchRgn != NULL)
        DisposeRgn(mapCursorSwitchRgn);
    while (KeyCheck(keyPrefs.map))
        BusyIdle();
    DisposeDialogNoFlash(mapDialog);
    mapDialog = NULL;
    SWSetPortToWorkArea(gSpriteWorld);
    ForeColor(blackColor);
    PaintRect(&gSpriteWorld->workFrameP->frameRect);
    SWSetPortToBackground(gSpriteWorld);
    SetSystemBackgroundColor();
    PaintRect(&gSpriteWorld->backFrameP->frameRect);
    ForeColor(blackColor);
    SWSetPortToWindow(gSpriteWorld);
    found = (GetCWindowPortRect(gWind)->right - GetCWindowPortRect(gWind)->left) / 2;
    y = (GetCWindowPortRect(gWind)->bottom - GetCWindowPortRect(gWind)->top) / 2;
    ForeColor(blackColor);
    SetRect(&r, found - w, y - h, found + w, y + h);
    box = *GetCWindowPortRect(gWind);
    box.left = box.right - kStatusBarWidth;
    if (SectRect(&r, &box, &box))
        RedrawStatus(1);
    RefreshSAT();
    InitCursor();
    cursorHidden = 0;
    ShowTheCursor();
    if (portDialog != NULL && playerIsLanded != 0) {
        shipData->targetStellar = savedStellar;
    } else {
        if (hypergateMapMode == 0)
            CueNextHyperRouteDest();
    }
    if (portDialog == NULL && playerIsLanded == 0 && settings.showMapBorders != savedShow)
        SaveMapBordersState();
    FlushEvents(kClickEvents, 0);
}

// i386 0x0000e2d7 ppc 0x00011a98
void CreateMapTriggerRgn(void)
{
}

// i386 0x0000f5d1 ppc 0x00012fe8
void MapDialogUpdate(void)
{
    short itemType;
    Handle item;
    Rect r2;
    Rect box;
    Rect routeBox;
    Rect nebulaBox;
    Rect bounds;
    Boolean ok;
    unsigned char buf[256];
    unsigned char text[256];
    FloatPoint curPt;
    short i;
    short j;
    short fit;
    short xoff;
    short savedY;
    short sel;
    short count;
    Boolean linked;
    short w;
    short h;
    long temp;
    FloatPoint best;
    short sw;
    for (i = 0; i < kMaxSystems; i++)
        doneFlag[i] = 0;
    temp = mapScroll.h;
    savedY = mapScroll.v;
    SetGWorldContainer(&loadPort);
    PenSize(1, 1);
    ForeColor(blackColor);
    PaintRect(GetDialogPortRect(mapDialog));
    if (partialMapDialogUpdate == 0 && mapBackgroundPic != NULL)
        DrawPicHandle(mapBackgroundPic, GetDialogPortRect(mapDialog));
    if (partialMapDialogUpdate == 0) {
        if (mapZoom > 0.5)
            canZoomIn = 1;
        else
            canZoomIn = 0;
        if (mapZoom < 2.0)
            canZoomOut = 1;
        else
            canZoomOut = 0;
        DrawMapButtons(-1);
    }
    if (partialMapDialogUpdate != 0) {
        ok = 1;
    } else {
        GetDialogItem(mapDialog, kMapPictItem, &itemType, &item, &box);
        ok = RectInRgn(&box, GetWindowVisRgn(GetDialogWindow(mapDialog)));
    }
    if (ok) {
        if (partialMapDialogUpdate != 0) {
            SetGWorldContainer(&loadPort);
            GetDialogItem(mapDialog, kMapPictItem, &itemType, &item, &box);
        } else {
            SWSetPortToWorkArea(gSpriteWorld);
            PenSize(1, 1);
            GetDialogItem(mapDialog, kMapPictItem, &itemType, &item, &box);
        }
        w = box.right - box.left;
        h = box.bottom - box.top;
        ForeColor(blackColor);
        PaintRect(&box);
        if (partialMapDialogUpdate == 0 && settings.showMapBorders != 0) {
            SWSetPortToWorkArea(gSpriteWorld);
            GetDialogItem(mapDialog, kMapPictItem, &itemType, &item, &r2);
            DrawMapInfluence(r2);
        }
        TextFont(smallTextFont);
        TextSize(smallTextSize - 2);
        if (mapZoom >= 1.1)
            TextSize(smallTextSize - 2);
        else if (mapZoom >= 0.9)
            TextSize(smallTextSize);
        else
            TextSize(smallTextSize);
        for (i = 0; i < kMaxNebulae; i++) {
            if (nebulaData[i].loaded != 0 && nebulaData[i].explored != 0) {
                nebulaBox.left = box.left + w / 2 + nebulaData[i].xPos / (float)mapZoom - temp / mapZoom;
                nebulaBox.top = box.top + h / 2 + nebulaData[i].yPos / (float)mapZoom - savedY / mapZoom;
                nebulaBox.right = nebulaBox.left + nebulaData[i].width / (float)mapZoom;
                nebulaBox.bottom = nebulaBox.top + nebulaData[i].height / (float)mapZoom;
                if (SectRect(&nebulaBox, &box, &routeBox)) {
                    fit = 0;
                    best.x = -1.0; /* unused */
                    best.y = -1.0;
                    for (j = 0; j < kNebulaPicFrames; j++) {
                        if (nebulaPic[i][j] != 0) {
                            QDGetPictureBounds(nebulaPic[i][j], &r2);
                            if (r2.right - r2.left <= nebulaBox.right - nebulaBox.left
                                && r2.bottom - r2.top <= nebulaBox.bottom - nebulaBox.top)
                                fit = j;
                        }
                    }
                    if (nebulaPic[i][fit] != 0) {
                        SectRect(&box, &nebulaBox, &r2);
                        if (partialMapDialogUpdate != 0) {
                            SWSetPortToWorkArea(gSpriteWorld);
                            ForeColor(blackColor);
                            DrawPicHandle(nebulaPic[i][fit], &nebulaBox);
                            SetGWorldContainer(&loadPort);
                            ForeColor(blackColor);
                            CopyBits((BitMapPtr)*GetPortPixMap(gSpriteWorld->workFrameP->framePort),
                                     GetPortBitMapForCopyBits(loadPort.world),
                                     &r2, &r2, srcCopy, 0);
                        } else {
                            SWSetPortToBackground(gSpriteWorld);
                            ForeColor(blackColor);
                            DrawPicHandle(nebulaPic[i][fit], &nebulaBox);
                            CopyBits((BitMapPtr)*GetPortPixMap(gSpriteWorld->backFrameP->framePort),
                                     (BitMapPtr)*GetPortPixMap(gSpriteWorld->workFrameP->framePort),
                                     &r2, &r2, adMax, 0);
                            SWSetPortToWorkArea(gSpriteWorld);
                            ForeColor(blackColor);
                        }
                    }
                }
            }
        }
        DrawMap(box);
        if (selSystem != -1) {
            curPt.x = systemData[selSystem].pos.h;
            curPt.y = systemData[selSystem].pos.v;
            r2.left = box.left + w / 2 + curPt.x / mapZoom - temp / mapZoom;
            r2.top = box.top + h / 2 + curPt.y / mapZoom - savedY / mapZoom;
            r2.right = r2.left;
            r2.bottom = r2.top;
            if (mapZoom <= 0.5)
                InsetRect(&r2, -8, -8);
            else
                InsetRect(&r2, -6, -6);
            RGBForeColor(&brightGreen);
            PenSize(1, 1);
            MoveTo(r2.left + 1, r2.top);
            LineTo(r2.left + 4, r2.top);
            MoveTo(r2.left + 1, r2.bottom);
            LineTo(r2.left + 4, r2.bottom);
            MoveTo(r2.right - 1, r2.top);
            LineTo(r2.right - 4, r2.top);
            MoveTo(r2.right - 1, r2.bottom);
            LineTo(r2.right - 4, r2.bottom);
            MoveTo(r2.left, r2.top + 1);
            LineTo(r2.left, r2.top + 4);
            MoveTo(r2.left, r2.bottom - 1);
            LineTo(r2.left, r2.bottom - 4);
            MoveTo(r2.right, r2.top + 1);
            LineTo(r2.right, r2.top + 4);
            MoveTo(r2.right, r2.bottom - 1);
            LineTo(r2.right, r2.bottom - 4);
            ForeColor(blackColor);
        }
        ForeColor(whiteColor);
        for (i = 0; i < kMaxSystems; i++) {
            if (systemData[i].loaded != 0 && systemData[i].exploreLevel > kSystemUnexplored
                && (mapZoom <= kMaxNamesZoom || i == selSystem)) {
                MoveTo((box.left + w / 2 + systemData[i].pos.h / mapZoom
                               - temp / mapZoom + 7.0),
                       (box.top + h / 2 + systemData[i].pos.v / mapZoom
                               - savedY / mapZoom + 4.0));
                DrawString(systemData[i].name);
            }
        }
        ForeColor(blackColor);
        didUpdateMap = 1;
        if (partialMapDialogUpdate != 0) {
            SWSetPortToWindow(gSpriteWorld);
            SetPort((GrafPtr)GetDialogPort(mapDialog));
            ForeColor(blackColor);
            CopyBits((BitMapPtr)*GetPortPixMap(loadPort.world),
                     GetPortBitMapForCopyBits(GetDialogPort(mapDialog)),
                     &box, &box, srcCopy, 0);
        } else {
            SetGWorldContainer(&loadPort);
            ForeColor(blackColor);
            CopyBits((BitMapPtr)*GetPortPixMap(gSpriteWorld->workFrameP->framePort),
                     GetPortBitMapForCopyBits(loadPort.world),
                     &box, &box, srcCopy, 0);
        }
    }
    if (partialMapDialogUpdate == 0) {
        GetDialogItem(mapDialog, kMapInfoItem, &itemType, &item, &box);
        if (RectInRgn(&box, GetWindowVisRgn(GetDialogWindow(mapDialog)))) {
            GetDialogItem(mapDialog, kMapRouteItem, &itemType, &item, &routeBox);
            TextFont(smallTextFont);
            TextSize(smallTextSize);
            MoveTo(routeBox.left + 1, box.top);
            LineTo(routeBox.right - 2, box.top);
            sel = selSystem;
            if (hypergateMapMode != 0 && (selSystem == shipData->curSystem || selSystem == -1)) {
                RGBForeColor(&rgbLightGrey);
                GetIndString(text, kGameStrList, kStrSelectHypergate);
                MoveTo(box.left + box.right / 2 - StringWidth(text) / 2, box.top + 24); /* BUG: (left + right) / 2 is meant */
                DrawString(text);
            } else {
                RGBForeColor(&rgbLightGrey);
                MoveTo(box.left + 10, box.top + 12);
                DrawIndString(kGameStrList, kStrPorts);
                ForeColor(whiteColor);
                MoveTo(box.left + 45, box.top + 12);
                if (systemData[sel].exploreLevel > kSystemUnexplored) {
                    count = 0;
                    xoff = 0;
                    j = 0;
                    for (i = 0; i < kNavSlots; i++) {
                        if (systemData[sel].navDefault[i] != -1
                            && (stellarData[systemData[sel].navDefault[i]].flags & kSpobUninhabited) == 0
                            && StellarIsLandable(&stellarData[systemData[sel].navDefault[i]]))
                            count++;
                    }
                    if (count > 0) {
                        for (i = 0; i < kNavSlots; i++) {
                            if (systemData[sel].navDefault[i] != -1
                                && (stellarData[systemData[sel].navDefault[i]].flags & kSpobUninhabited) == 0
                                && StellarIsLandable(&stellarData[systemData[sel].navDefault[i]])) {
                                sw = StringWidth((StringPtr)stellarData[systemData[sel].navDefault[i]].name);
                                if (box.left + 45 + sw + xoff > routeBox.right - 20) {
                                    MoveTo(box.left + 45, box.top + 24);
                                    xoff = 0;
                                } else {
                                    xoff += sw;
                                }
                                DrawString((StringPtr)stellarData[systemData[sel].navDefault[i]].name);
                                j++;
                                if (count > j) {
                                    DrawString("\p, ");
                                    xoff += StringWidth("\p, ");
                                }
                            }
                        }
                    } else {
                        DrawIndString(kGameStrList, kStrNone);
                    }
                } else {
                    if (cheatsActive != 0) {
                        NumToString(sel + kFirstResourceID, buf);
                        DrawString(buf);
                    } else {
                        DrawIndString(kGameStrList, kStrNotKnown);
                    }
                }
                RGBForeColor(&rgbLightGrey);
                MoveTo(box.left + 10, box.top + 36);
                DrawIndString(kGameStrList, kStrNavHazards);
                ForeColor(whiteColor);
                MoveTo(box.left + 110, box.top + 36);
                if (systemData[sel].exploreLevel > kSystemUnexplored) {
                    strcpy((char *)buf, "");
                    for (j = 0; j < kNavSlots; j++) {
                        if (systemData[sel].navDefault[j] != -1
                            && stellarData[systemData[sel].navDefault[j]].gravity != 0) {
                            StrcatIndCString((char *)buf, kGameStrList, kStrGravityShear);
                            if (systemData[sel].asteroidCount > 0
                                || systemData[sel].interference > 0
                                || systemData[sel].murk > 0)
                                strcat((char *)buf, ", ");
                            break;
                        }
                    }
                    if (systemData[sel].asteroidCount > 0) {
                        if (systemData[sel].asteroidCount <= 3)
                            StrcatIndCString((char *)buf, kGameStrList, kStrAsteroidsSparse);
                        else if (systemData[sel].asteroidCount <= 6)
                            StrcatIndCString((char *)buf, kGameStrList, kStrAsteroidsModerate);
                        else
                            StrcatIndCString((char *)buf, kGameStrList, kStrAsteroidsDense);
                        strcat((char *)buf, " ");
                        StrcatIndCString((char *)buf, kGameStrList, kStrAsteroidField);
                        if (systemData[sel].interference > 0 || systemData[sel].murk > 0)
                            strcat((char *)buf, ", ");
                    }
                    if (systemData[sel].interference > 0) {
                        if (systemData[sel].interference <= 33)
                            StrcatIndCString((char *)buf, kGameStrList, kStrInterferenceLight);
                        else if (systemData[sel].interference <= 66)
                            StrcatIndCString((char *)buf, kGameStrList, kStrInterferenceModerate);
                        else
                            StrcatIndCString((char *)buf, kGameStrList, kStrInterferenceHeavy);
                        strcat((char *)buf, " ");
                        StrcatIndCString((char *)buf, kGameStrList, kStrInterference);
                        if (systemData[sel].murk > 0)
                            strcat((char *)buf, ", ");
                    }
                    if (systemData[sel].murk > 0) {
                        if (systemData[sel].murk <= 30)
                            StrcatIndCString((char *)buf, kGameStrList, kStrReduced);
                        else if (systemData[sel].murk <= 60)
                            StrcatIndCString((char *)buf, kGameStrList, kStrSeverelyReduced);
                        else
                            StrcatIndCString((char *)buf, kGameStrList, kStrGreatlyReduced);
                        strcat((char *)buf, " ");
                        StrcatIndCString((char *)buf, kGameStrList, kStrVisibility);
                    }
                    if (buf[0] == '\0')
                        StrcatIndCString((char *)buf, kGameStrList, kStrNone);
                    buf[0] = toupper(buf[0]);
                    CtoPstr((char *)buf);
                    DrawString((const unsigned char *)buf);
                } else {
                    if (cheatsActive != 0) {
                        NumToString(sel + kFirstResourceID, buf);
                        DrawString(buf);
                    } else {
                        DrawIndString(kGameStrList, kStrNotKnown);
                    }
                }
            }
            RGBForeColor(&rgbDarkGrey);
            if (cheatsActive != 0) {
                NumToString((1.0 / mapZoom * 1000.0), buf);
            } else {
                DateToMedString(gameTime, (char *)buf);
                CtoPstr((char *)buf);
            }
            MoveTo(box.right - StringWidth(buf) - 5, box.top + 36);
            DrawString(buf);
            ForeColor(blackColor);
            didUpdateMap = 1;
        }
        GetDialogItem(mapDialog, kMapRouteItem, &itemType, &item, &r2);
        if (RectInRgn(&r2, GetWindowVisRgn(GetDialogWindow(mapDialog)))) {
            ForeColor(blackColor);
            MoveTo(r2.left + 1, r2.bottom - 1);
            LineTo(r2.right - 2, r2.bottom - 1);
            TextFont(smallTextFont);
            TextSize(smallTextSize);
            MoveTo(r2.left + 10, r2.top + 12);
            RGBForeColor(&rgbLightGrey);
            linked = 0;
            if (shipData->navTargetKind == kNavTargetLink) {
                if (shipData->targetStellar == -1) {
                    if (selSystem == shipData->curSystem) {
                        DrawIndString(kGameStrList, kStrCurrentSystem);
                    } else {
                        DrawIndString(kGameStrList, kStrSelectedSystem);
                    }
                } else {
                    DrawIndString(kGameStrList, kStrDestinationSystem);
                }
            } else {
                /* BUG: i is the finished name loop's counter (0x800), so an empty link is never skipped */
                if (hypergateMapMode != 0 && hypergateMapModeStellar >= 0
                    && hypergateMapModeStellar < kMaxStellars) {
                    for (j = 0; j < kSpobHyperLinks; j++) {
                        if (stellarData[hypergateMapModeStellar].hyperLinks[j] != -i) {
                            count = stellarData[stellarData[hypergateMapModeStellar].hyperLinks[j]].system;
                            if (count < 0 || count >= kMaxSystems)
                                count = FindSystemFromStellar(stellarData[hypergateMapModeStellar].hyperLinks[j]);
                            count = FindActiveCoLocatedSystem(count);
                            if (count == selSystem) {
                                linked = 1;
                                break;
                            }
                        }
                    }
                }
                if (selSystem == shipData->curSystem) {
                    DrawIndString(kGameStrList, kStrCurrentSystem);
                } else if (linked) {
                    DrawIndString(kGameStrList, kStrHypergateDest);
                } else {
                    DrawIndString(kGameStrList, kStrSelectedSystem);
                }
            }
            MoveTo(r2.left + 15, r2.top + 26);
            ForeColor(whiteColor);
            if (systemData[sel].exploreLevel <= kSystemUnexplored) {
                if (cheatsActive != 0) {
                    NumToString(sel + kFirstResourceID, buf);
                    DrawString(buf);
                } else {
                    DrawIndString(kGameStrList, kStrNotKnown);
                }
            } else {
                if (cheatsActive != 0) {
                    NumToString(sel + kFirstResourceID, buf);
                    DrawString(buf);
                } else {
                    DrawString(systemData[sel].name);
                }
                if (SystemIsInhabited(sel)) {
                    RGBForeColor(&rgbLightGrey);
                    MoveTo(r2.left + 10, r2.top + 75);
                    DrawIndString(kGameStrList, kStrGovernment);
                    ForeColor(whiteColor);
                    MoveTo(r2.left + 15, r2.top + 88);
                    if (systemData[sel].govt == -1) {
                        DrawIndString(kGameStrList, kStrIndependent);
                    } else if (cheatsActive != 0) {
                        NumToString(systemData[sel].govt + kFirstResourceID, buf);
                        DrawString("\pID ");
                        DrawString(buf);
                    } else {
                        DrawString(govtData[systemData[sel].govt].name);
                    }
                    MoveTo(r2.left + 10, r2.top + 119);
                    RGBForeColor(&rgbLightGrey);
                    DrawIndString(kGameStrList, kStrLegalStatus);
                    ForeColor(whiteColor);
                    MoveTo(r2.left + 15, r2.top + 132);
                    if (cheatsActive != 0) {
                        NumToString(playerRecord[sel], buf);
                        DrawString(buf);
                    } else {
                        DrawLegalStatusString(sel);
                    }
                    RGBForeColor(&rgbLightGrey);
                    MoveTo(r2.left + 10, r2.top + 155);
                    DrawIndString(kGameStrList, kStrGoodsTraded);
                    ForeColor(whiteColor);
                    if (systemData[sel].exploreLevel < kSystemLandedIn) {
                        MoveTo(r2.left + 15, r2.top + 168);
                        DrawIndString(kGameStrList, kStrNotKnown);
                    } else {
                        j = 0;
                        for (i = 0; i <= kLastCommodity; i++) {
                            if (SystemTradesGoods(sel, i)) {
                                MoveTo(r2.left + 15, r2.top + 168 + j);
                                DrawString(cargoName[i]);
                                j += 12;
                            }
                        }
                        if (j == 0) {
                            MoveTo(r2.left + 15, r2.top + 168);
                            DrawIndString(kGameStrList, kStrNone);
                        }
                    }
                    RGBForeColor(&rgbLightGrey);
                    MoveTo(r2.left + 10, r2.top + 250);
                    DrawIndString(kGameStrList, kStrServices);
                    temp = 0;
                    for (i = 0; i <= kServices - 1; i++) {
                        if (SystemHasService(sel, i))
                            temp++;
                    }
                    if (temp > 0) {
                        ForeColor(whiteColor);
                        if (systemData[sel].exploreLevel < kSystemLandedIn) {
                            MoveTo(r2.left + 15, r2.top + 263);
                            DrawIndString(kGameStrList, kStrNotKnown);
                        } else {
                            j = 0;
                            for (i = 0; i <= kServices - 1; i++) {
                                if (SystemHasService(sel, i)) {
                                    MoveTo(r2.left + 15, r2.top + 263 + j);
                                    DrawIndString(kGameStrList, i + kStrServiceFirst);
                                    j += 12;
                                }
                            }
                        }
                    } else {
                        if (systemData[sel].exploreLevel >= kSystemLandedIn) {
                            MoveTo(r2.left + 15, r2.top + 262);
                            ForeColor(whiteColor);
                            DrawIndString(kGameStrList, kStrNoneAvailable);
                        } else if (systemData[sel].exploreLevel >= kSystemExplored) {
                            MoveTo(r2.left + 15, r2.top + 262);
                            ForeColor(whiteColor);
                            DrawIndString(kGameStrList, kStrNotKnown);
                        }
                    }
                } else {
                    MoveTo(r2.left + 10, r2.top + 75);
                    ForeColor(whiteColor);
                    DrawIndString(kGameStrList, kStrUninhabitedSystem);
                }
            }
            didUpdateMap = 1;
        }
        SetGWorldContainer(&loadPort);
        DrawMapButtons(-1);
        UnsetGWorldContainer(&loadPort);
        SWSetPortToWindow(gSpriteWorld);
        SetPort((GrafPtr)GetDialogPort(mapDialog));
        ForeColor(blackColor);
        CopyBits((BitMapPtr)*GetPortPixMap(loadPort.world),
                 GetPortBitMapForCopyBits(GetDialogPort(mapDialog)),
                 GetDialogPortRect(mapDialog), GetDialogPortRect(mapDialog), srcCopy, 0);
    }
}

// i386 0x0001128d ppc 0x00014b8c
void ScrollMapDisplay(short dh, short dv)
{
    short itemType;
    Handle item;
    Rect box;

    if (dh == 0 && dv == 0)
        return;
    SetPort(GetDialogPort(mapDialog));
    GetDialogItem(mapDialog, kMapPictItem, &itemType, &item, &box);
    box.left++;
    box.top++;
    box.right--;
    box.bottom--;
    partialMapDialogUpdate = 1;
    MapDialogUpdate();
    partialMapDialogUpdate = 0;
}

// i386 0x0000e2d2 ppc 0x00011a94
void RedrawNebulaeOffscreen(void)
{
}

// i386 0x00013c63 ppc 0x000175a8
pascal Boolean MapFilter(DialogPtr dlg, EventRecord *event, short *itemHit)
{
    short n;
    short i;
    short j;
    short k;
    short count;
    short cur;
    char key;
    short itemType;
    Rect box;
    Handle item;
    Point pt;
    Boolean ok[kMaxSystemLinks];
    short list[kSpobHyperLinks];

    if (mapZoom > 0.5)
        canZoomIn = 1;
    else
        canZoomIn = 0;
    if (mapZoom < 2.0)
        canZoomOut = 1;
    else
        canZoomOut = 0;
    didUpdateMap = 0;
    if (event->what == keyDown || event->what == autoKey) {
        key = (event->message & keyCodeMask) >> 8;
        if (event->what == keyDown && IsDoneKey(key)) {
            *itemHit = kItemAccept;
            return 1;
        } else if ((key == kTabKeyCode || key == kBackslashKeyCode) && onPlanet == 0) {
            if (hypergateMapMode != 0 && hypergateMapModeStellar >= 0
                && hypergateMapModeStellar < kMaxStellars) {
                for (i = 0; i < kSpobHyperLinks; i++)
                    list[i] = -1;
                count = 0;
                for (i = 0; i < kSpobHyperLinks; i++) {
                    if (stellarData[hypergateMapModeStellar].hyperLinks[i] >= 0
                        && stellarData[hypergateMapModeStellar].hyperLinks[i] < kMaxStellars) {
                        list[count] =
                            FindSystemFromStellar(stellarData[hypergateMapModeStellar].hyperLinks[i]);
                        count++;
                    }
                }
                if (count > 0) {
                    cur = -1;
                    for (i = 0; i < count; i++) {
                        if (selSystem == list[i]) {
                            cur = i;
                            break;
                        }
                    }
                    if (cur == -1)
                        cur = 0;
                    else if ((event->modifiers & shiftKey) != 0) {
                        if (cur == 0)
                            cur = count - 1;
                        else
                            cur -= 1;
                    } else
                        cur = (cur + 1) % count;
                    shipData[0].navTargetKind = kNavTargetGate;
                    shipData[0].targetStellar = list[cur];
                    selSystem = list[cur];
                    InvalDialogItem(mapDialog, kMapInfoItem);
                    InvalDialogItem(mapDialog, kMapPictItem);
                    InvalDialogItem(mapDialog, kMapRouteItem);
                    SetPort(GetDialogPort(mapDialog));
                }
            } else {
                shipData[0].navTargetKind = kNavTargetLink;
                n = 0;
                for (i = 0; i < kMaxSystemLinks; i++) {
                    ok[i] = 0;
                    if (systemData[shipData[0].curSystem].links[i] != -1) {
                        if (FindActiveCoLocatedSystem(
                                systemData[shipData[0].curSystem].links[i]) != -1) {
                            ok[i] = 1;
                            n++;
                        }
                    }
                }
                if (n > 0) {
                    do {
                        shipData[0].targetStellar++;
                        if (shipData[0].targetStellar >= kMaxSystemLinks)
                            shipData[0].targetStellar = 0;
                        if (shipData[0].targetStellar < 0)
                            shipData[0].targetStellar = kMaxSystemLinks - 1;
                    } while (ok[shipData[0].targetStellar] == 0);
                } else
                    shipData[0].targetStellar = -1;
                statusRedraw[kRedrawNav] = 1;
                InvalDialogItem(mapDialog, kMapInfoItem);
                InvalDialogItem(mapDialog, kMapPictItem);
                InvalDialogItem(mapDialog, kMapRouteItem);
                DrawStatus();
                SetPort(GetDialogPort(mapDialog));
                if (shipData[0].navTargetKind == kNavTargetLink && shipData[0].targetStellar != -1)
                    selSystem = FindActiveCoLocatedSystem(systemData[shipData[0].curSystem]
                            .links[shipData[0].targetStellar]);
                else
                    selSystem = shipData[0].curSystem;
            }
        } else if (event->what == keyDown && key == kSpaceKeyCode) {
            PlaySound(beepSnd[kBeepMessage], 1, gSoundVolume, gSoundVolume);
            mapScroll.h = systemData[shipData[0].curSystem].pos.h;
            mapScroll.v = systemData[shipData[0].curSystem].pos.v;
            selSystem = shipData[0].curSystem;
            InvalDialogItem(mapDialog, kMapInfoItem);
            InvalDialogItem(mapDialog, kMapRouteItem);
            InvalDialogItem(mapDialog, kMapPictItem);
            if (settings.showMapBorders != 0)
                RecalcAllMapInfluence(&box);
        } else if (key == kBKeyCode) {
            *itemHit = kMapBordersItem;
            return 1;
        } else if (key == kCKeyCode) {
            *itemHit = kMapClearRouteItem;
            return 1;
        } else if (key == kMinusKeyCode || key == kPadMinusKeyCode) {
            *itemHit = kMapZoomOutItem;
            return 1;
        } else if (key == kPadPlusKeyCode || key == kEqualKeyCode) {
            *itemHit = kMapZoomInItem;
            return 1;
        } else if (key == kLeftArrowKeyCode) {
            mapScroll.h -= 10;
            InvalDialogItemTempRect(mapDialog, kMapPictItem, box);
            if (settings.showMapBorders != 0)
                RecalcAllMapInfluence(&box);
        } else if (key == kRightArrowKeyCode) {
            mapScroll.h += 10;
            InvalDialogItemTempRect(mapDialog, kMapPictItem, box);
            if (settings.showMapBorders != 0)
                RecalcAllMapInfluence(&box);
        } else if (key == kUpArrowKeyCode) {
            mapScroll.v -= 10;
            InvalDialogItemTempRect(mapDialog, kMapPictItem, box);
            if (settings.showMapBorders != 0)
                RecalcAllMapInfluence(&box);
        } else if (key == kDownArrowKeyCode) {
            mapScroll.v += 10;
            InvalDialogItemTempRect(mapDialog, kMapPictItem, box);
            if (settings.showMapBorders != 0)
                RecalcAllMapInfluence(&box);
        } else if (event->what == keyDown && (key == kFKeyCode || key == kSKeyCode)) {
            *itemHit = kMapSearchItem;
            return 1;
        } else if (event->what == keyDown && KeyCheck(keyPrefs.map) != 0) {
            *itemHit = kItemAccept;
            return 1;
        }
    }
    if (event->what == mouseDown) {
        pt = event->where;
        GlobalToLocal(&pt);
        GetDialogItem(mapDialog, kMapPictItem, &itemType, &item, &box);
        if (PtInRect(pt, &box) == 0) {
            MapDialogUpdate();
            SetPort(GetDialogPort(mapDialog));
            n = TrackMapButtons(pt);
            if (n == kMapDoneButton) {
                *itemHit = kItemAccept;
                return 1;
            } else if (n == kMapZoomOutButton) {
                *itemHit = kMapZoomOutItem;
                return 1;
            } else if (n == kMapZoomInButton) {
                *itemHit = kMapZoomInItem;
                return 1;
            } else if (n == kMapClearRouteButton) {
                *itemHit = kMapClearRouteItem;
                return 1;
            } else if (n == kMapBordersButton) {
                *itemHit = kMapBordersItem;
                return 1;
            } else if (n == kMapSearchButton) {
                *itemHit = kMapSearchItem;
                return 1;
            } else {
                *itemHit = -1;
                return 1;
            }
        }
        *itemHit = kMapPictItem;
        return 1;
    }
    if (event->what == updateEvt) {
        BeginUpdate(GetDialogWindow(mapDialog));
        MapDialogUpdate();
        EndUpdate(GetDialogWindow(mapDialog));
    }
    if (event->what == nullEvent && settings.showMapBorders != 0 && influenceCoordsCached != 0) {
        if (nextInfluenceSyst < 0) {
            nextInfluenceSyst = 0;
            influenceStepSize = 1;
            for (n = 0; n < kInfluenceGridSize; n++) {
                for (j = 0; j < kInfluenceGridSize; j++) {
                    for (k = 0; k < kInfluenceLayers; k++) {
                        influenceOwner[n][j][k] = 0;
                        influenceValue[n][j][k] = 0;
                    }
                }
            }
        } else {
            GetDialogItem(mapDialog, kMapPictItem, &itemType, &item, &box);
            while (nextInfluenceSyst < kMaxSystems) {
                nextInfluenceSyst++;
                n = FindActiveCoLocatedSystem(nextInfluenceSyst - 1);
                if (n != -1) {
                    if (AddSystemInfluenceToMap(n, &box))
                        break;
                }
            }
            if (nextInfluenceSyst == kMaxSystems) {
                nextInfluenceSyst = kMaxSystems + 1;
                SetPort(GetDialogPort(mapDialog));
                InvalDialogItem(mapDialog, kMapPictItem);
            }
        }
    }
    return 0;
}

// i386 0x0000e16a ppc 0x000118c0
void CompactHyperRoute(void)
{
    short i;

    if (hyperRoute[0] == -1) {
        for (i = 0; i < kMaxHyperRoute - 1; i++)
            hyperRoute[i] = hyperRoute[i + 1];
        hyperRoute[kMaxHyperRoute - 1] = -1;
    }
    if (hyperRoute[1] == -1) {
        for (i = 0; i < kMaxHyperRoute; i++)
            hyperRoute[i] = -1;
    }
}

// i386 0x00012103 ppc 0x00015adc
void SpoolNextHyperRouteDest(void)
{
    short i;
    short next;

    if (hyperRoute[1] != -1)
        next = FindActiveCoLocatedSystem(hyperRoute[1]);
    else
        next = -1;
    if (next == FindActiveCoLocatedSystem(shipData[0].curSystem)) {
        hyperRoute[0] = -1;
        CompactHyperRoute();
    } else if (hyperRoute[1] == -1) {
        for (i = 0; i < kMaxHyperRoute; i++)
            hyperRoute[i] = -1;
    }
}

/* with kNavTargetLink, targetStellar is a link of the current system */

// i386 0x0000e2dc ppc 0x00011a9c
void CueNextHyperRouteDest(void)
{
    short i;
    short target;
    short found;

    if (hyperRoute[1] != -1) {
        target = FindActiveCoLocatedSystem(hyperRoute[1]);
        for (i = 0; i < kMaxSystemLinks; i++) {
            if (systemData[shipData[0].curSystem].links[i] != -1) {
                found = FindActiveCoLocatedSystem(systemData[shipData[0].curSystem].links[i]);
                if (found == target) {
                    shipData[0].navTargetKind = kNavTargetLink;
                    shipData[0].targetStellar = i;
                    statusRedraw[kRedrawNav] = 1;
                    break;
                }
            }
        }
    }
}

/* where a place of the galaxy lies in the map's box */
#define MapX(x) (box.left + w / 2 + (x) / mapZoom - savedX / mapZoom)
#define MapY(y) (box.top + h / 2 + (y) / mapZoom - savedY / mapZoom)

// i386 0x0000e568 ppc 0x00011df8
void DrawMap(Rect box)
{
    FloatPoint destPt;
    FloatPoint curPt;
    short n;
    short active;
    RGBColor color;
    Rect sysBox;
    short i;
    short j;
    short savedX;
    short savedY;
    short w;
    short h;
    short dest;
    ShortPoint from;
    ShortPoint to;
    short k;
    Boolean show;
    Boolean redArrow;
    Boolean greenArrow;
    Rect arrowBox;

    w = box.right - box.left;
    h = box.bottom - box.top;
    savedX = mapScroll.h;
    savedY = mapScroll.v;
    for (i = 0; i < kMaxSystems; i++)
        doneFlag[i] = 0;
    if (hypergateMapMode == 0) {
        for (i = 0; i < kMaxHyperRoute - 1; i++) {
            if (hyperRoute[i] != -1 && hyperRoute[i + 1] != -1) {
                from.h = systemData[hyperRoute[i]].pos.h;
                from.v = systemData[hyperRoute[i]].pos.v;
                to.h = systemData[hyperRoute[i + 1]].pos.h;
                to.v = systemData[hyperRoute[i + 1]].pos.v;
                PenSize(2, 2);
                RGBForeColor(&brightGreen);
                MoveTo(MapX(from.h), MapY(from.v));
                LineTo(MapX(to.h), MapY(to.v));
                PenSize(1, 1);
            }
        }
    }
    i = shipData->curSystem;
    for (j = 0; j < kMaxSystemLinks; j++) {
        if (systemData[i].links[j] != -1) {
            n = FindActiveCoLocatedSystem(systemData[i].links[j]);
            if (n != -1) {
                if (hypergateMapMode != 0)
                    RGBForeColor(&rgbRealDarkGrey);
                else
                    RGBForeColor(&rgbLessDarkGrey);
                from.h = systemData[i].pos.h;
                from.v = systemData[i].pos.v;
                to.h = systemData[n].pos.h;
                to.v = systemData[n].pos.v;
                MoveTo(MapX(from.h), MapY(from.v));
                LineTo(MapX(to.h), MapY(to.v));
            }
        }
    }
    doneFlag[shipData->curSystem] = 1;
    for (i = 0; i < kMaxSystems; i++) {
        if (systemData[i].loaded != 0 && systemData[i].exploreLevel > kSystemUnexplored
                && systemData[i].known != 0) {
            for (j = 0; j < kMaxSystemLinks; j++) {
                if (systemData[i].links[j] != -1) {
                    n = FindActiveCoLocatedSystem(systemData[i].links[j]);
                    if (n != -1 && doneFlag[n] == 0) {
                        if (i == shipData->curSystem && shipData->navTargetKind == kNavTargetLink
                            && j == shipData->targetStellar)
                            RGBForeColor(&dimGreen);
                        else if (hypergateMapMode != 0)
                            RGBForeColor(&rgbRealDarkGrey);
                        else
                            RGBForeColor(&rgbLessDarkGrey);
                        from.h = systemData[i].pos.h;
                        from.v = systemData[i].pos.v;
                        to.h = systemData[n].pos.h;
                        to.v = systemData[n].pos.v;
                        MoveTo(MapX(from.h), MapY(from.v));
                        LineTo(MapX(to.h), MapY(to.v));
                    }
                }
            }
            doneFlag[i] = 1;
        }
    }
    if (shipData->navTargetKind == kNavTargetLink) {
        i = shipData->curSystem;
        j = shipData->targetStellar;
        if (j >= 0 && j < kMaxSystemLinks && systemData[i].links[j] != -1) {
            n = FindActiveCoLocatedSystem(systemData[i].links[j]);
            if (n != -1) {
                RGBForeColor(&dimGreen);
                from.h = systemData[i].pos.h;
                from.v = systemData[i].pos.v;
                to.h = systemData[n].pos.h;
                to.v = systemData[n].pos.v;
                MoveTo(MapX(from.h), MapY(from.v));
                LineTo(MapX(to.h), MapY(to.v));
            }
        }
    }
    for (i = 0; i < kMaxSystems; i++) {
        show = 0;
        redArrow = 0;
        greenArrow = 0;
        if (systemData[i].loaded != 0 && systemData[i].prepared != 0) {
            if (shipData->curSystem == i) {
                show = 1;
            } else {
                show = 0;
                active = FindActiveCoLocatedSystem(i);
                if (active != -1 && systemData[i].exploreLevel > kSystemUnexplored)
                    show = 1;
                if (systemData[i].known != 0)
                    show = 1;
            }
            for (k = 0; k < kMaxMissionSysts; k++) {
                if (missionSyst[k] != -1
                    && FindFirstCoLocatedSystem(i)
                       == FindFirstCoLocatedSystem(missionSyst[k])) {
                    redArrow = 1;
                    break;
                }
            }
            if (greenMissionSyst != -1
                && FindFirstCoLocatedSystem(i)
                   == FindFirstCoLocatedSystem(greenMissionSyst)) {
                greenArrow = 1;
                if (multiArrowsOnSingleSystem == 0)
                    redArrow = 0;
            }
            if (show || redArrow || greenArrow) {
                from.h = systemData[i].pos.h;
                from.v = systemData[i].pos.v;
                sysBox.left = MapX(from.h);
                sysBox.top = MapY(from.v);
                sysBox.right = sysBox.left;
                sysBox.bottom = sysBox.top;
                if (mapZoom <= 0.5) {
                    PenSize(2, 2);
                    InsetRect(&sysBox, -6, -6);
                } else {
                    PenSize(1, 1);
                    InsetRect(&sysBox, -4, -4);
                }
                ForeColor(blackColor);
                PaintOval(&sysBox);
                ColorCodeSystem(i, &color);
                RGBForeColor(&color);
                FrameOval(&sysBox);
                ForeColor(blackColor);
                if (redArrow) {
                    SetRect(&arrowBox, sysBox.left - 16, sysBox.top - 16, sysBox.left, sysBox.top);
                    if (redMapArrow != NULL)
                        PlotCIcon(&arrowBox, redMapArrow);
                }
                if (greenArrow) {
                    SetRect(&arrowBox, sysBox.right, sysBox.top - 16, sysBox.right + 16, sysBox.top);
                    if (greenMapArrow != NULL)
                        PlotCIcon(&arrowBox, greenMapArrow);
                }
            }
        }
    }
    PenSize(1, 1);
    if (shipData->curSystem >= 0 && shipData->curSystem < kMaxSystems) {
        from.h = systemData[shipData->curSystem].pos.h;
        from.v = systemData[shipData->curSystem].pos.v;
        sysBox.left = MapX(from.h);
        sysBox.top = MapY(from.v);
        sysBox.right = sysBox.left;
        sysBox.bottom = sysBox.top;
        if (mapZoom <= 0.5)
            InsetRect(&sysBox, -3, -3);
        else
            InsetRect(&sysBox, -2, -2);
        ForeColor(cyanColor);
        PaintOval(&sysBox);
        ForeColor(blackColor);
    }
    /* BUG: the upper bound tests hypergateMapMode, not the stellar, and can never fail */
    if (hypergateMapMode != 0 && hypergateMapModeStellar >= 0 && hypergateMapMode < kMaxSystems) {
        for (j = 0; j < kSpobHyperLinks; j++) {
            if (stellarData[hypergateMapModeStellar].hyperLinks[j] != -1) {
                dest = stellarData[stellarData[hypergateMapModeStellar].hyperLinks[j]].system;
                if (dest < 0 || dest >= kMaxSystems)
                    dest = FindSystemFromStellar(stellarData[hypergateMapModeStellar].hyperLinks[j]);
                dest = FindActiveCoLocatedSystem(dest);
                if (dest >= 0 && dest < kMaxSystems) {
                    if (dest == selSystem) {
                        ForeColor(whiteColor);
                        PenSize(3, 3);
                    } else {
                        ForeColor(cyanColor);
                        PenSize(2, 2);
                    }
                    from.h = systemData[shipData->curSystem].pos.h;
                    from.v = systemData[shipData->curSystem].pos.v;
                    to.h = systemData[dest].pos.h;
                    to.v = systemData[dest].pos.v;
                    curPt.x = MapX(from.h);
                    curPt.y = MapY(from.v);
                    destPt.x = MapX(to.h);
                    destPt.y = MapY(to.v);
                    MoveTo(destPt.x, destPt.y);
                    LineTo(curPt.x, curPt.y);
                    n = CalcInterceptAngle(&destPt, &curPt);
                    curPt = destPt;
                    Accel(n + 45, 8.0f, &curPt);
                    MoveTo(destPt.x, destPt.y);
                    LineTo(curPt.x, curPt.y);
                    curPt = destPt;
                    Accel((n + 315) % kFullCircle, 8.0f, &curPt);
                    MoveTo(destPt.x, destPt.y);
                    LineTo(curPt.x, curPt.y);
                    systemData[dest].known = 1;
                }
            }
        }
        PenSize(1, 1);
        ForeColor(blackColor);
    }
    ForeColor(whiteColor);
    TextFont(smallTextFont);
    TextSize(smallTextSize);
    for (i = 0; i < kMaxSystems; i++) {
        if (systemData[i].loaded != 0 && systemData[i].exploreLevel > kSystemUnexplored
            && (mapZoom <= kMaxNamesZoom || i == selSystem)) {
            MoveTo(MapX(systemData[i].pos.h) + 7.0, MapY(systemData[i].pos.v) + 4.0);
            DrawString(systemData[i].name);
        }
    }
}

// i386 0x00011304 ppc 0x00014c38
void DrawMapInFloatingFrame(void)
{
    double savedZoom;

    SWSetPortToFrame(floatingMapFrame);
    mapScroll.h = systemData[shipData[0].curSystem].pos.h;
    mapScroll.v = systemData[shipData[0].curSystem].pos.v;

    savedZoom = mapZoom;
    mapZoom = floatingMapZoom;

    ForeColor(blackColor);
    PaintRect(&floatingMapFrame->frameRect);

    if (gSpriteWorld->pixelDepth == 8) {
        ForeColor(blackColor);
        DrawMap(floatingMapFrame->frameRect);
        RGBForeColor(&floatingBorderColor);
        FrameRect(&floatingMapFrame->frameRect);
        ForeColor(blackColor);
    } else {
        RGBForeColor(&floatingBorderColor);
        FrameRect(&floatingMapFrame->frameRect);
        ForeColor(blackColor);
        DrawMap(floatingMapFrame->frameRect);
    }

    mapZoom = savedZoom;
    SWSetPortToWindow(gSpriteWorld);
}

// i386 0x00011440 ppc 0x00014d78
void ShowFloatingMap(void)
{
    if (floatingMapZoom <= 0.0)
        floatingMapZoom = 1.0;
    selSystem = -1;
    if (shipData->navTargetKind == kNavTargetLink) {
        if (shipData->targetStellar >= 0 && shipData->targetStellar < kMaxSystemLinks) {
            /* BUG: the index is -1 for an empty link */
            if (systemData[systemData[shipData->curSystem].links[shipData->targetStellar]].loaded != 0)
                selSystem = systemData[shipData->curSystem].links[shipData->targetStellar];
        }
    }
    hypergateMapMode = 0;
    showFloatingMap = 1;
    floatingMapStartTime = TickCount();
    RecalcMissionSystsForMap();
    DrawMapInFloatingFrame();
}

#define kInfluenceCoarseStep 8
#define kInfluenceGridMax    255

// i386 0x000114f7 ppc 0x00014e78
void MapPosToInfluenceCoords(short x, short y, Rect *r, short *outX, short *outY)
{
    short sx;
    short sy;

    sx = (x - mapScroll.h) / mapZoom;
    sy = (y - mapScroll.v) / mapZoom;
    *outX = sx / 2;
    *outY = sy / 2;
    *outX += (r->right - r->left) / 2 / 2;
    *outY += (r->bottom - r->top) / 2 / 2;
}

// i386 0x00011c37 ppc 0x00015694
void RecalcAllMapInfluence(Rect *r)
{
    influenceStepSize = kInfluenceCoarseStep;
    nextInfluenceSyst = -1;
    influenceCoordsCached = 0;
    RecalcMapInfluence(0, 0, kInfluenceGridMax, kInfluenceGridMax, r);
}

/* always the whole grid; left, top, right and bottom are ignored */
// i386 0x000119ee ppc 0x0001545c
void RecalcMapInfluence(short left, short top, short right, short bottom, Rect *r)
{
    short i;
    short j;
    short x;
    short y;
    short layer;
    Boolean seen[kMaxSystems];

    if (influenceStepSize < 1)
        influenceStepSize = 1;

    for (x = 0; x < kInfluenceGridSize; x += influenceStepSize) {
        for (y = 0; y < kInfluenceGridSize; y += influenceStepSize) {
            for (layer = 0; layer < kInfluenceLayers; layer++) {
                influenceOwner[x][y][layer] = 0;
                influenceValue[x][y][layer] = 0;
            }
        }
    }

    for (i = 0; i < kMaxSystems; i++)
        seen[i] = 0;

    for (i = 0; i < kMaxSystems; i++) {
        if (systemData[i].colocGroup != -1) {
            if (seen[systemData[i].colocGroup] == 0) {
                seen[systemData[i].colocGroup] = 1;
                x = FindActiveCoLocatedSystem(i);
                if (x != -1)
                    AddSystemInfluenceToMap(x, r);
            }
        } else
            AddSystemInfluenceToMap(i, r);
    }

    if (influenceStepSize > 1) {
        for (x = 0; x < kInfluenceGridSize; x += influenceStepSize) {
            for (y = 0; y < kInfluenceGridSize; y += influenceStepSize) {
                for (i = 0; i < influenceStepSize; i++) {
                    for (j = 0; j < influenceStepSize; j++) {
                        if (x + i < kInfluenceGridSize && y + j < kInfluenceGridSize) {
                            for (layer = 0; layer < kInfluenceLayers; layer++) {
                                influenceOwner[x + i][y + j][layer] = influenceOwner[x][y][layer];
                                influenceValue[x + i][y + j][layer] = influenceValue[x][y][layer];
                            }
                        }
                    }
                }
            }
        }
    }

    influenceCoordsCached = 1;
}

#define kInfluenceRadius       30.72
#define kTightInfluenceRadius  15.36
#define kInfluenceFalloff      0.2
#define kTightInfluenceFalloff 0.4

// i386 0x00011592 ppc 0x00014f4c
Boolean AddSystemInfluenceToMap(short sys, Rect *r)
{
    short mapX;
    short mapY;
    short k;
    short gx;
    short gy;
    short radius;
    short govt;
    short lowestSlot;
    short lowest;
    short distX;
    short distY;
    long r2;
    long innerR2; /* written only */
    long d2;
    long level;
    unsigned char strength;
    Boolean placed;

    if (systemData[sys].loaded != 0
        && systemData[sys].known != 0
        && systemData[sys].exploreLevel > kSystemUnexplored
        && systemData[sys].govt != -1
        && (govtData[systemData[sys].govt].flags2 & kGovtNoInfluence) == 0
        && SystemIsInhabited(sys)) {
        MapPosToInfluenceCoords(systemData[sys].pos.h, systemData[sys].pos.v, r, &mapX, &mapY);
        systemData[sys].influenceX = mapX;
        systemData[sys].influenceY = mapY;
        if (influenceStepSize > 1) {
            mapX -= mapX % influenceStepSize;
            mapY -= mapY % influenceStepSize;
        }

        govt = systemData[sys].govt;
        if ((govtData[govt].flags2 & kGovtMinor) != 0)
            radius = kTightInfluenceRadius / mapZoom;
        else
            radius = kInfluenceRadius / mapZoom;
        if (influenceStepSize > 1)
            radius -= radius % influenceStepSize;
        r2 = radius * radius;
        innerR2 = r2 >> 2;

        if (mapX >= -radius && mapX <= radius + kInfluenceGridSize
            && mapY >= -radius && mapY <= radius + kInfluenceGridSize) {
            for (gx = mapX - radius; gx <= mapX + radius; gx += influenceStepSize) {
                for (gy = mapY - radius; gy <= mapY + radius;
                     gy += influenceStepSize) {
                    if (gx >= 0 && gx < kInfluenceGridSize && gy >= 0 && gy < kInfluenceGridSize) {
                        distX = gx - mapX;
                        distY = gy - mapY;
                        if (distX < 0)
                            distX *= -1;
                        if (distY < 0)
                            distY *= -1;
                        d2 = distX * distX + distY * distY;
                        if (d2 > r2)
                            continue;

                        if ((govtData[govt].flags2 & kGovtMinor) != 0)
                            level = (r2 - d2) * kTightInfluenceFalloff * mapZoom;
                        else
                            level = (r2 - d2) * kInfluenceFalloff * mapZoom;
                        if (level < 1)
                            level = 1;
                        if (level > 255)
                            level = 255;
                        strength = level;

                        placed = 0;
                        for (k = 0; k < kInfluenceLayers; k++) {
                            if (influenceValue[gx][gy][k] != 0) {
                                if (GovtAllies(govt, influenceOwner[gx][gy][k])) {
                                    if (strength > influenceValue[gx][gy][k]) {
                                        influenceOwner[gx][gy][k] = govt;
                                        influenceValue[gx][gy][k] = strength;
                                    }
                                    placed = 1;
                                    break;
                                }
                            }
                        }
                        if (!placed) {
                            for (k = 0; k < kInfluenceLayers; k++) {
                                if (influenceValue[gx][gy][k] == 0) {
                                    influenceValue[gx][gy][k] = strength;
                                    influenceOwner[gx][gy][k] = govt;
                                    placed = 1;
                                    break;
                                }
                            }
                        }
                        if (!placed) {
                            lowest = 0;
                            lowestSlot = 3;
                            for (k = 0; k < kInfluenceLayers; k++) {
                                if (lowest == 0 || influenceValue[gx][gy][k] < lowest) {
                                    lowest = influenceValue[gx][gy][k];
                                    lowestSlot = k;
                                }
                            }
                            if (lowest != 0) {
                                influenceValue[gx][gy][lowestSlot] = strength;
                                influenceOwner[gx][gy][lowestSlot] = govt;
                                placed = 1;
                            }
                        }
                    }
                }
            }
            return 1;
        }
    }
    return 0;
}

// i386 0x0000e360 ppc 0x00011b5c
void DrawMapInfluence(Rect bounds)
{
    Rect cell;
    short x;
    short k;
    unsigned char best;
    unsigned char v;
    RGBColor color;
    short y;

    if (influenceStepSize < 1)
        influenceStepSize = 1;

    for (x = 0; x < kInfluenceGridSize; x += influenceStepSize) {
        for (y = 0; y < kInfluenceGridSize; y += influenceStepSize) {
            best = 0;
            if (influenceValue[x][y][0] == 0)
                continue;

            cell.left = x * 2 + bounds.left;
            cell.right = cell.left + influenceStepSize * 2;
            cell.top = y * 2 + bounds.top;
            cell.bottom = cell.top + influenceStepSize * 2;

            if (cell.right < bounds.left)
                continue;
            if (cell.left > bounds.right)
                continue;
            if (cell.bottom < bounds.top)
                continue;
            if (cell.top > bounds.bottom)
                continue;

            if (cell.left < bounds.left)
                cell.left = bounds.left;
            if (cell.right > bounds.right)
                cell.right = bounds.right;
            if (cell.top < bounds.top)
                cell.top = bounds.top;
            if (cell.bottom > bounds.bottom)
                cell.bottom = bounds.bottom;

            best = 0;
            for (k = 0; k < kInfluenceLayers; k++) {
                v = influenceValue[x][y][k];
                if (v > 255)
                    v = 255;
                if (v > best) {
                    color.red = (v * 0.5) * govtData[influenceOwner[x][y][k]].rgbBytes.red;
                    color.green = (v * 0.5) * govtData[influenceOwner[x][y][k]].rgbBytes.green;
                    color.blue = (v * 0.5) * govtData[influenceOwner[x][y][k]].rgbBytes.blue;
                    best = v;
                }
            }

            RGBForeColor(&color);
            PaintRect(&cell);
        }
    }
    ForeColor(blackColor);
}

/* which systems the map marks for missions */
// i386 0x0000e1b5 ppc 0x00011924
void RecalcMissionSystsForMap(void)
{
    short i;
    short count;
    short result;
    short sys;

    for (i = 0; i < kMaxMissionSysts; i++)
        missionSyst[i] = -1;

    count = 0;
    for (i = 0; i < kMaxActiveMissions; i++) {
        if (currentMissionObjectives[i].active == 0)
            continue;

        result = -1;
        if (currentMissions[i].destStellar >= 0 &&
            stellarData[currentMissions[i].destStellar].loaded != 0) {
            result = stellarData[currentMissions[i].destStellar].system;
        }
        if (currentMissions[i].returnStellar >= 0 &&
            currentMissions[i].destStellar != currentMissions[i].returnStellar &&
            currentMissionObjectives[i].travelObjComplete != 0 &&
            stellarData[currentMissions[i].returnStellar].loaded != 0) {
            result = stellarData[currentMissions[i].returnStellar].system;
        }
        if (result != -1 && (currentMissions[i].flags & kMissionNoDestArrows) == 0) {
            missionSyst[count] = result;
            count++;
        }

        if ((currentMissions[i].flags & kMissionExtraArrow) != 0 &&
            (currentMissions[i].flags & kMissionNoDestArrows) == 0 &&
            currentMissions[i].specialShipCount > 0 &&
            currentMissions[i].specialShipSyst >= 0) {
            sys = FindActiveCoLocatedSystem(currentMissions[i].specialShipSyst);
            if (sys != -1) {
                missionSyst[count] = sys;
                count++;
            }
        }
    }
}

/* the map's globals */
CIconHandle redMapArrow;
CIconHandle greenMapArrow;
RgnHandle mapCursorSwitchRgn;
PicHandle nebulaPic[kMaxNebulae][kNebulaPicFrames];
PicHandle mapBackgroundPic;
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
unsigned char influenceValue[kInfluenceGridSize][kInfluenceGridSize][kInfluenceLayers];
unsigned char influenceOwner[kInfluenceGridSize][kInfluenceGridSize][kInfluenceLayers];

#define kSearchDlogID     3005
#define kSearchOKItem     1
#define kSearchCancelItem 3
#define kSearchTextItem   5

/* the map's search for a system by name */
// i386 0x00011c86 ppc 0x000156dc
void DoSystemSearch(void)
{
    short itemType;
    short itemHit;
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

    dlg = NULL;
    dlg = GetNewDialog(kSearchDlogID, NULL, (WindowRef)-1L);
    if (dlg == NULL)
        return;

    SetDialogDefaultItem(dlg, kSearchOKItem);
    CenterWindow(GetDialogWindow(dlg), GetDialogWindow(mapDialog));
    ShowWindow(GetDialogWindow(dlg));
    SelectWindow(GetDialogWindow(dlg));
    SetPort(GetDialogPort(dlg));
    FrameDefaultButton(dlg, 1);

    GetDialogItem(dlg, kSearchTextItem, &itemType, &item, &box);
    SetDialogItemText(item, "\p");
    SelectDialogItemText(dlg, kSearchTextItem, 0, 1);
    FlushEvents(everyEvent - diskMask, 0);
    ShowTheCursor();

    rawText[0] = 0;
    searchNow = 0;
    do {
        ModalDialog(0, &itemHit);
        if (itemHit == kSearchOKItem) {
            GetDialogItem(dlg, kSearchTextItem, &itemType, &item, &box);
            GetDialogItemText(item, rawText);
            searchNow = 1;
        }
        if (itemHit == kSearchCancelItem)
            searchNow = 1;
    } while (!searchNow);

    DisposeDialog(dlg);
    dlg = NULL;
    InvalWindowRect(GetDialogWindow(mapDialog), GetDialogPortRect(mapDialog));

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
