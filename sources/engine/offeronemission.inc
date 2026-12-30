/* OfferOneMission's body, for mission.c, which has the function at two places */
{
    Rect box;
    short itemHit;
    DialogItemType itemType;
    Handle item;
    short refuseDescID;
    char setString[255];
    short i;
    short extent;
    short shift;
    short widest;
    short savedTarget;
    short savedTargetKind;
    short shown;
#if TARGET_OS_MAC
    short textHeight;
#endif
    Boolean savedUp;
    Boolean savedDown;
#if NOVA_VER > 10000
    Boolean refused;
#endif
    Boolean accepted;
    Boolean done;
#if TARGET_OS_MAC
    Point pt;
    FontInfo fontInfo;
#endif

#if NOVA_VER > 10000
    refused = 0;
#endif
    accepted = 0;
    done = 0;
#if NOVA_VER <= 10000
    if (mission < 0 || mission >= kMaxMissions)
        return; /* BUG: no result */
#else
    if (mission < 0 || mission >= kMaxMissions)
        return 0;
#endif

    if ((missionAvailData[mission].flags & kMissionCantRefuse) != 0)
        canRefuseMission = 0;
    else
        canRefuseMission = 1;

    crashlog_print("offering mission ");
    crashlog_print_pstr(missionName[mission]);
    crashlog_print(" (");
    crashlog_print_num(mission + kFirstResourceID);
    crashlog_print(")\n");

    strncpy(briefingTextPtr, "", 3);
    LoadDescription(briefingTextPtr, mission + kMissionDescBase);

    if (descMovieName[0] != 0 && settings.noMovies == 0
        && (descFlags & kDescMovieAfter) == 0)
        PlayQTMovie(descMovieName, descFlags & kDescMovieDoubled,
                    descFlags & kDescMovieFade);

    if (screenFaded != 0) {
        UpdateAllPortDialogs();
        RefreshSAT();
        RedrawStatus(1);
        FadeScreenIn();
        LoadDescription(briefingTextPtr, mission + kMissionDescBase);
    }

    if (canRefuseMission == 0 && strlen(briefingTextPtr) == 0) {
#if NOVA_VER <= 10000
        accepted = DoMissionAccept(mission);
        return accepted;
#else
        accepted = DoMissionAccept(mission);
        if (accepted)
            return 1;
        return -1;
#endif
    }

    strcat(briefingTextPtr, "\r");

    missionDialog = NULL;
    if (descResourcePictId >= kFirstResourceID)
        missionDialog = GetNewDialog(kWideDlogID, SingleMissionDialogUpdate,
                                     SingleMissionFilter);
    else
        missionDialog = GetNewDialog(kNarrowDlogID, SingleMissionDialogUpdate,
                                     SingleMissionFilter);
    if (missionDialog == NULL)
        return 0;

    if (descResourcePictId >= kFirstResourceID) {
        missionBackgroundPic[0] = GetPicture(kWidePictID);
        missionBackgroundPic[1] = NULL;
        missionBackgroundPic[2] = NULL;
    } else {
        for (i = 0; i < kBackdropPicts; i++)
            missionBackgroundPic[i] = GetPicture(kNarrowPictBase + i);
    }

    CenterWindow(FrontWindow(missionDialog), gWind);
    MungeBriefing(1, mission);
    SetDialogGWorld(missionDialog);

    GetDialogItemHandle(missionDialog, kItemBriefText, &itemType, &item, &box);
    offerTextHandle = TENew(&box, &box);
    if (offerTextHandle != NULL) {
        (*offerTextHandle)->txFont = smallTextFont;
        (*offerTextHandle)->txSize = smallTextSize;
        TextFont((*offerTextHandle)->txFont);
        TextSize((*offerTextHandle)->txSize);
#if TARGET_OS_MAC
        GetFontInfo(&fontInfo);
        (*offerTextHandle)->fontAscent = fontInfo.ascent;
        (*offerTextHandle)->lineHeight = fontInfo.ascent + fontInfo.descent + fontInfo.leading;
#endif
        TESetText(briefingTextPtr, strlen(briefingTextPtr), offerTextHandle);

        shown = TETextHeight(offerTextHandle);
        extent = box.bottom - box.top;
        if (shown < extent) {
            if (descResourcePictId < kFirstResourceID) {
#if TARGET_OS_MAC
                if (shown >= kMinTextHeight)
                    textHeight = shown;
                else
                    textHeight = kMinTextHeight;
                box = *GetDialogPortRect(missionDialog);
                shift = extent - textHeight - kTextMargin;
#else
#if NOVA_VER <= 10006
                Point pt;
#else
                short dv;
#endif

                shown = shown < kMinTextHeight
                             ? (short)kMinTextHeight : shown;
#if NOVA_VER <= 10006
                GetDialogPortRect(missionDialog, &box);
#else
                CopyRect(&box, GetDialogPortRect(missionDialog));
#endif
                shift = extent - shown - kTextMargin;
#endif
                box.bottom -= shift;
                SizeDialogWindow(missionDialog, box.right - box.left,
                             box.bottom - box.top, true);
#if TARGET_OS_MAC
                pt.h = pt.v = 0;
                LocalToGlobal(&pt);
                pt.v += shift * 0.3;
                MoveWindow(FrontWindow(missionDialog), pt.h, pt.v, true);
#elif NOVA_VER <= 10006
                pt.h = pt.v = 0;
                pt.v += shift * 0.3;
                OffsetDialogWindow(missionDialog, pt.h, pt.v, 1);
#else
                dv = 0;
                dv += shift * 0.3;
                OffsetDialogWindow(missionDialog, 0, dv, 1);
#endif

                GetDialogItem(missionDialog, kItemAccept, &itemType, &item, &box);
                OffsetRect(&box, 0, -shift);
                SetDialogItem(missionDialog, kItemAccept, itemType, item, &box);

                GetDialogItem(missionDialog, kItemRefuse, &itemType, &item, &box);
                OffsetRect(&box, 0, -shift);
                SetDialogItem(missionDialog, kItemRefuse, itemType, item, &box);

                GetDialogItem(missionDialog, kItemDivider, &itemType, &item, &box);
                OffsetRect(&box, 0, -shift);
                SetDialogItem(missionDialog, kItemDivider, itemType, item, &box);

                GetDialogItem(missionDialog, kItemBriefText, &itemType, &item, &box);
                box.bottom -= shift;
                SetDialogItem(missionDialog, kItemBriefText, itemType, item, &box);
            }
            GetDialogItemRect(missionDialog, kItemBriefText, &itemType, &item, &(*offerTextHandle)->destRect);
            GetDialogItemRect(missionDialog, kItemBriefText, &itemType, &item, &(*offerTextHandle)->viewRect);
            TECalText(offerTextHandle);
        }
    }

    strcpy((char *)missionButtonLabel[0], "");
    strcpy((char *)missionButtonLabel[1], "");

    missionFileHand = NULL;
    missionFileHand = (MisnRes **)GetResource(kMisnType, mission + kFirstResourceID);
    if (missionFileHand != NULL) {
        strcpy((char *)missionButtonLabel[0], (*missionFileHand)->acceptButton);
        strcpy((char *)missionButtonLabel[1], (*missionFileHand)->refuseButton);
        for (i = 0; i <= kMissionButtonLabelCount - 1; i++) {
            if (tolower(missionButtonLabel[i][0]) < 'a' || tolower(missionButtonLabel[i][0]) > 'z')
                strcpy((char *)missionButtonLabel[i], "");
        }
        refuseDescID = (*missionFileHand)->refuseText;
        strcpy(setString, (*missionFileHand)->onRefuse);
        ReleaseResource((Handle)missionFileHand);
    } else {
        refuseDescID = -1;
        strcpy(setString, "");
    }

    if (strlen((char *)missionButtonLabel[0]) == 0) {
        if (canRefuseMission != 0)
            GetIndString(missionButtonLabel[0], kButtonStrList,
                         kStrAcceptRefusable);
        else
            GetIndString(missionButtonLabel[0], kButtonStrList,
                         kStrAcceptOnly);
    } else {
        CtoPstr((char *)missionButtonLabel[0]);
    }
    if (strlen((char *)missionButtonLabel[1]) == 0)
        GetIndString(missionButtonLabel[1], kButtonStrList, kStrRefuse);
    else
        CtoPstr((char *)missionButtonLabel[1]);

    SetDialogGWorld(missionDialog);
    TextFont(0);
    TextSize(12);
    widest = StringWidth(missionButtonLabel[0]);
    extent = StringWidth(missionButtonLabel[1]);
    if (widest > extent)
        extent = widest;
    extent += kButtonPadding;
    if (extent < kMinButtonWidth)
        extent = kMinButtonWidth;

    GetDialogItem(missionDialog, kItemAccept, &itemType, &item, &box);
    box.right = box.left + extent;
    SetDialogItem(missionDialog, kItemAccept, itemType, item, &box);

    GetDialogItem(missionDialog, kItemRefuse, &itemType, &item, &box);
    box.left = box.right - extent;
    SetDialogItem(missionDialog, kItemRefuse, itemType, item, &box);

    GetDialogItem(missionDialog, kItemDivider, &itemType, &item, &box);
    widest = (box.left + box.right) / 2;
    box.left = box.right = widest;
    InsetRect(&box, -extent / 2, 0);
    SetDialogItem(missionDialog, kItemDivider, itemType, item, &box);

    lastTextScrollTime = ReadTick();
    canScrollTextUp = 0;
    canScrollTextDown = 1;
    extent = (*offerTextHandle)->destRect.bottom;
    TEPinScroll(0, -1, offerTextHandle);
    if ((*offerTextHandle)->destRect.bottom == extent)
        canScrollTextDown = 0;
    TEPinScroll(0, 1, offerTextHandle);
    savedUp = canScrollTextUp;
    savedDown = canScrollTextDown;

    ShowWindowNoFlash(FrontWindow(missionDialog));
    SetDialogGWorld(missionDialog);
    FlushEvents(everyEvent - diskMask, 0);
    ForeColor(blackColor);
    RedrawDialog(missionDialog);
    SingleMissionDialogUpdate();
    SelectWindow(FrontWindow(missionDialog));
    BringToFront(FrontWindow(missionDialog));

    do {
        if (gQuit != 0)
            done = 1;
        MyModalDialog(missionDialog, SingleMissionFilter, &itemHit, 0);
        if (canRefuseMission != 0) {
            if (itemHit == kItemAccept) {
                FlushInput();
                SetDialogVisible(missionDialog, 0);
                RefreshBehindDialog();
                accepted = DoMissionAccept(mission);
                SingleMissionDialogUpdate();
                LoadDescription(briefingTextPtr, mission + kMissionDescBase);
                MungeBriefing(1, mission);
#if NOVA_VER <= 10000
                box = *GetCWindowPortRect((WindowRef)gWind);
                box.right -= kStatusBarWidth;
#endif
                RefreshBehindDialog();
                SetDialogGWorld(missionDialog);
                done = 1;
            }
            if (itemHit == kItemRefuse) {
                if (refuseDescID != -1) {
                    SetDialogVisible(missionDialog, 0);
                    RefreshBehindDialog();
                    strncpy(briefingTextPtr, "", 3);
                    LoadDescription(briefingTextPtr, refuseDescID);
#if NOVA_VER <= 10006
                    MungeBriefing(0, mission); /* BUG: reads currentMissions with a mission index */
#else
                    MungeBriefing(0, -1);
#endif
                    strncpy(textShowString, briefingTextPtr, kBriefingTextMax);
                    ShowTextDialog(0, 0, 1);
                    RefreshBehindDialog();
                }
                crashlog_mission_bit_set("refusing mission", NULL, 0,
                                         mission + kFirstResourceID, setString);
                EvalMissionBitSetString(setString);
#if NOVA_VER > 10000
                refused = 1;
#endif
                done = 1;
            }
        } else if (itemHit == kItemAccept || itemHit == kItemRefuse) {
            FlushInput();
            accepted = DoMissionAccept(mission);
            LoadDescription(briefingTextPtr, mission + kMissionDescBase);
            MungeBriefing(1, mission);
            SingleMissionDialogUpdate();
            done = 1;
        }
        if (itemHit == kBriefItemMap) {
            FlushInput();
            greenMissionSyst = -1;
            multiArrowsOnSingleSystem = 1;
            if ((missionAvailData[mission].flags & kMissionBriefingArrow) != 0) {
                if (briefMissionInfo[mission].destStellar != -1) {
                    greenMissionSyst =
                        stellarData[briefMissionInfo[mission].destStellar].system;
                } else {
                    if (briefMissionInfo[mission].returnStellar != -1)
                        greenMissionSyst =
                            stellarData[briefMissionInfo[mission].returnStellar].system;
                }
            }
            savedTarget = shipData->targetStellar;
            savedTargetKind = shipData->navTargetKind;
            hypergateMapMode = 0;
            DoSystemMap();
            shipData->targetStellar = savedTarget;
            shipData->navTargetKind = savedTargetKind;
            greenMissionSyst = -1;
#if NOVA_VER <= 10000
            if (offeringFromShip == 0) {
#else
            if (offeringFromShip == 0 && playerIsLanded != 0) {
#endif
                SetDialogGWorld(portDialog);
                RedrawDialog(portDialog);
                PortDialogUpdate();
            }
            SetDialogGWorld(missionDialog);
            RedrawDialog(missionDialog);
        }
        if (itemHit == kBriefItemPlayerInfo) {
            FlushInput();
            DoPlayerInfoDialog();
#if NOVA_VER <= 10000
            if (offeringFromShip == 0) {
#else
            if (offeringFromShip == 0 && playerIsLanded != 0) {
#endif
                SetDialogGWorld(portDialog);
                RedrawDialog(portDialog);
                PortDialogUpdate();
            }
            SetDialogGWorld(missionDialog);
            RedrawDialog(missionDialog);
        }
        if (itemHit == kBriefItemMissionInfo) {
            widest = 0;
            for (i = 0; i < kMaxActiveMissions; i++) {
                if (currentMissionObjectives[i].active != 0) {
                    if ((currentMissionObjectives[i].flags & kMissionHidden) == 0)
                        widest++;
                }
            }
            if (widest > 0) {
                FlushInput();
                DoMissionInfoDialog();
                LoadDescription(briefingTextPtr, mission + kMissionDescBase);
                MungeBriefing(1, mission);
#if NOVA_VER <= 10000
                if (offeringFromShip == 0) {
#else
                if (offeringFromShip == 0 && playerIsLanded != 0) {
#endif
                    SetDialogGWorld(portDialog);
                    RedrawDialog(portDialog);
                    PortDialogUpdate();
                }
                SetDialogGWorld(missionDialog);
                RedrawDialog(missionDialog);
            }
        }
        if (itemHit == kItemScrollUp) {
            if (canScrollTextUp != 0)
                ScrollDialogText(missionDialog, kItemBriefText, offerTextHandle,
                                 kBriefScrollStep, 1);
        }
        if (itemHit == kItemScrollDown) {
            if (canScrollTextDown != 0)
                ScrollDialogText(missionDialog, kItemBriefText, offerTextHandle,
                                 -kBriefScrollStep, 1);
        }
        if (canScrollTextUp != savedUp) {
            InvalDialogItem(missionDialog, kItemScrollUp);
            savedUp = canScrollTextUp;
        }
        if (canScrollTextDown != savedDown) {
            InvalDialogItem(missionDialog, kItemScrollDown);
            savedDown = canScrollTextDown;
        }
    } while (!done);

    if (descMovieName[0] != 0 && settings.noMovies == 0
        && (descFlags & kDescMovieAfter) != 0)
        PlayQTMovie(descMovieName, descFlags & kDescMovieDoubled,
                    descFlags & kDescMovieFade);

    for (i = 0; i < kBackdropPicts; i++) {
        if (missionBackgroundPic[i] != NULL) {
            QDReleaseResource(missionBackgroundPic[i]);
            missionBackgroundPic[i] = NULL;
        }
    }
    if (offerTextHandle != NULL)
        TEDispose(offerTextHandle);
    while (KeyCheck(keyPrefs.missions))
        BusyIdle();

    DisposeDialogNoFlash(missionDialog);
    missionDialog = NULL;
    if (screenFaded != 0) {
#if NOVA_VER > 10000
        if (playerIsLanded != 0)
#endif
            UpdateAllPortDialogs();
        RefreshBehindDialog();
        RedrawStatus(1);
        FadeScreenIn();
    }
    RefreshBehindDialog();
    FlushEvents(kClickEvents, 0);
#if NOVA_VER <= 10000
    return accepted;
#else
    if (refused)
        return 0;
    if (accepted)
        return 1;
    return -1;
#endif
}
