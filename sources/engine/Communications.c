/* the message line, the dialogs that hail a ship or a stellar, and plundering */
#include "game.h"
#include "missions.h"
#include "stellar.h"
#include "ai.h"
#include "dialogs.h"
#include "gameutil.h"
#include "player.h"
#include "ships.h"
#include "sound.h"
#include "space.h"
#include "crashlog.h"

#define kCommMsgMax     255
#define kCommTextMax    254
#define kTextFaceItalic 2

/* the message line at the bottom of the view */

// i386 0x00090201 ppc 0x0009be7c
void DisplayComm(char *msg, short count, short font, short size,
                 RGBColor *color, unsigned char italic, unsigned char noBlit)
{
    unsigned char text[256];

    if (playerKilledByHector != 0)
        return;
    commCount = count;
    strncpy(commMsg, msg, kCommMsgMax);
    strncpy((char *)text, msg, kCommTextMax);
    PtoCstr(text);
    SWSetPortToBackground(gSpriteWorld);
    RGBForeColor(color);
    TextFont(font);
    TextSize(size);
    if (italic != 0)
        TextFace(kTextFaceItalic);
    SetSystemBackgroundBackColor();
    TETextBox(text, strlen((char *)text), &commRect, 0);
    ForeColor(blackColor);
    BackColor(whiteColor);
    SWSetPortToWindow(gSpriteWorld);
    if (noBlit == 0) {
        ForeColor(blackColor);
        BackColor(whiteColor);
        CopyBits((BitMapPtr)*GetPortPixMap(gSpriteWorld->backFrameP->framePort),
                 (BitMapPtr)*GetPortPixMap(gSpriteWorld->workFrameP->framePort),
                 &commRect, &commRect, srcCopy, NULL);
    }
}

// i386 0x000903a0 ppc 0x0009bfdc
void RedrawComm(unsigned char noBlit)
{
    if (commCount > 0)
        DisplayComm(commMsg, commCount, 0, kCommTextSize, &rgbWhite, 0, noBlit);
}

/* the comm, haggle, plunder and escort dialogs */

#define kBribeFluxGood     0.8  /* below: the captain is in a good mood */
#define kBribeFluxBad      1.2
#define kBribeHaggleChance 35   /* percent */

DialogPtr commDialog;
DialogPtr haggleDialog;
DialogPtr plunderDialog;
short selShipCommEmotion;
short haggleMode;
short responseRandom;
short adviceRandom;
short adviceDisasterRandom;
short playerStudliness;
short salvageType;
short salvageQty;
short salvageAmmoType;
short salvageAmmoQty;
short salvageFuelQty;
short captureOdds;
short bribeRandom;
long salvageCredits;
long initialHaggleVal;
long haggleVal;
float bribeFlux;
Boolean hatesPlayer;
Boolean mustPayForEscort;
Boolean willTakeBribe;
Boolean hasDemandedTribute;
Boolean commShipXeno;
Boolean releaseCommEscort;
Boolean canUpgradeEscort;
Boolean canSellEscort;
PicHandle commShipPic;
PicHandle commBackgroundPic;
PicHandle haggleBackgroundPic;
PicHandle plunderBackgroundPic;
ShipObj *commShip;
unsigned char commResponseString[256];
unsigned char adviceString[256];
unsigned char stellarTypeStr[256];
unsigned char shipClassStr[256];
unsigned char shipSubtitleStr[256];
unsigned char shipGovtStr[256];
short commDialogMode;

#define kShipCommDlogID 1007
#define kShipCommPictID 8511

/* the ship comm dialog's items */
#define kCommRequestItem 2  /* greet, ask for help, or release the escort */
#define kCommAdviceItem  3
#define kCommReplyItem   10
#define kCommPictItem    11
#define kCommInfoItem    12

/* the ships' replies, the groups of STR# 3000 */
#define kReplyChannelOpen   0
#define kReplyNoResponse    1
#define kReplyWhatDoYouWant 2
#define kReplyEscort        4  /* "What can I do for you?" */
#define kReplyFighter       5
#define kReplyGladToSeeYou  8  /* then the ship's name */
#define kReplyHello         9
#define kReplyNoMoney       12
#define kReplyWasteOfTime   13
#define kReplyNoTrouble     14
#define kReplyBusy          16
#define kReplyRatherNot     17
#define kReplyPayFirst      18
#define kReplyInYourDreams  19
#define kReplyPleasure      20
#define kReplyCannotHelp    22
#define kReplyGoodMood      23
#define kReplyBadMood       24
#define kReplyCannotDoThat  25
#define kReplyHelpForPay    28
#define kReplyOnMyWay       29
#define kReplyPrepareToDie  30
#define kReplyComedian      31
#define kReplyGoodbye       38

/* DoShipCommPayment's answers */
#define kPaymentMade     1
#define kPaymentDeclined 0  /* the price goes up */
#define kPaymentTooPoor  (-1)

/* DoHaggleDialog's; 0 while the box is open */
#define kHaggleAgreed  1
#define kHaggleRefused 2

// i386 0x000956d5 ppc 0x000a1380
void DoCommDialog(short shipIndex)
{
    short r;
    short pictID;
    unsigned char buf[256];
    short i;
    short itemHit;
    Boolean hasMission;
    Boolean wontTalk;
    Boolean cantTalk;
    Boolean done;
    Boolean canAskEscort;
    Boolean canAskHelp;
    Boolean noBribe;
    Boolean missionPending;
    short halfH;
    short itemType;
    Handle item;
    Rect box;
    done = 0;
    if (screenFaded)
        return;
    if (shipIndex < 0 || shipIndex >= kMaxShips)
        return;
    if (!shipData[shipIndex].active)
        return;
    commShip = &shipData[shipIndex];
    if (commShip->aiType == kAITypeEscort && commShip->parentShip == 0
        && commShip->specialMission == -1) {
        DoEscortDialog(commShip);
        return;
    }
    willTakeBribe = 0;
    hasDemandedTribute = 0;
    releaseCommEscort = 0;
    wontTalk = 0;
    cantTalk = 0;
    noBribe = 0;
    if (commShip->govt == -1)
        willTakeBribe = 1;
    else {
        if (commShip->aiType <= kAITypeBraveTrader
            && (govtData[commShip->govt].flags & kGovtFreightersBribable) != 0)
            willTakeBribe = 1;
        if (commShip->aiType >= kAITypeWarship
            && (govtData[commShip->govt].flags & kGovtWarshipsBribable) != 0)
            willTakeBribe = 1;
        if ((govtData[commShip->govt].flags2 & kGovtNotTalkative) != 0)
            wontTalk = 1;
        if ((govtData[commShip->govt].flags2 & kGovtSilent) != 0)
            cantTalk = 1;
        if (shipClass[commShip->type].inherentGovtB != -1
            && (govtData[shipClass[commShip->type].inherentGovtB].flags2 & kGovtSilent) != 0)
            cantTalk = 1;
        if (commShip->aiType >= kAITypeWarship
            && (govtData[commShip->govt].flags & kGovtPlunders) != 0)
            noBribe = 1;
    }
    responseRandom = Rand(5);
    bribeFlux = (Rand(41) + 80) * 0.01;
    if (Rand(5) == 0)
        bribeFlux -= 0.5;
    else if (Rand(5) == 0)
        bribeFlux += 0.5;
    r = shipData->credits * 0.0000005;
    if (r <= 0)
        r = 1;
    initialHaggleVal = (Rand(r) * 1000 + 3000) * bribeFlux;
    if (commShip->govt != -1 && (govtData[commShip->govt].flags & kGovtGreedy) != 0) {
        r = shipData->credits * 0.0001;
        if (r <= 0)
            r = 1;
        initialHaggleVal = (Rand(r) * 1000 + 10000) * bribeFlux;
    }
    if (initialHaggleVal > shipData->credits * 0.333)
        initialHaggleVal = shipData->credits * 0.333;
    initialHaggleVal /= 1000;
    initialHaggleVal *= 1000;
    if (initialHaggleVal > 20000)
        initialHaggleVal = 20000;
    if (initialHaggleVal < 1000)
        initialHaggleVal = 1000;
    commShipXeno = 0;
    if (commShip->govt != -1 && (govtData[commShip->govt].flags & kGovtXenophobic) != 0)
        commShipXeno = 1;
    pictID = shipClass[commShip->type].shipyardPictID;
    if (commShip->persType != -1 && personData[commShip->persType].hailPict >= kFirstResourceID)
        pictID = personData[commShip->persType].hailPict;
    commShipPic = GetPicture(pictID);
    if (commShip->govt != -1)
        pstrcpy(shipGovtStr, govtShortNames[commShip->govt]);
    else
        pstrcpy(shipGovtStr, "\p");
    pstrcpy(shipClassStr, shipCommNames[commShip->type]);
    PlaySound(beepSnd[kBeepMessage], 1, gSoundVolume, gSoundVolume);
    ShowTheCursor();
    hasMission = 0;
    if (commShip->specialMission != -1
        && currentMissionObjectives[commShip->specialMission].active != 0
        && currentMissions[commShip->specialMission].specialShipBehavior == kShipBehavProtectPlayer)
        hasMission = 1;
    LoadAdvice();
    LoadResponse(kReplyChannelOpen);
    if (commShip->specialMission != -1 && !IsDisabled(commShip) && !wontTalk) {
        if (currentMissionObjectives[commShip->specialMission].active != 0) {
            if (currentMissions[commShip->specialMission].specialShipGoal == kMissionGoalDestroy)
                LoadResponse(kReplyWhatDoYouWant);
            else if (currentMissions[commShip->specialMission].specialShipGoal == kMissionGoalEscort) {
                LoadResponse(kReplyGladToSeeYou);
                PtoCstr(commResponseString);
                pstrcpy(buf, shipName);
                PtoCstr(buf);
                strcat((char *)commResponseString, (char *)buf);
                strcat((char *)commResponseString, ".");
                CtoPstr((char *)commResponseString);
            }
            if (currentMissions[commShip->specialMission].specialShipBehavior == kShipBehavAttackPlayer)
                LoadResponse(kReplyWhatDoYouWant);
            if (currentMissions[commShip->specialMission].specialShipBehavior == kShipBehavProtectPlayer)
                LoadResponse(kReplyEscort);
        }
    } else if (!IsDisabled(commShip) && !wontTalk) {
        if (ExtendedIsThreatToPlayer(commShip))
            LoadResponse(kReplyWhatDoYouWant);
        else if (commShip->parentShip == 0) {
            if (commShip->aiType == kAITypeFighter)
                LoadResponse(kReplyFighter);
            if (commShip->aiType == kAITypeEscort)
                LoadResponse(kReplyEscort);
        } else if (AIDoesShipLikePlayer(commShip))
            LoadResponse(kReplyChannelOpen);
        else
            LoadResponse(kReplyWhatDoYouWant);
    }
    commDialog = NULL;
    commDialog = GetNewDialog(kShipCommDlogID, NULL, (WindowRef)-1L);
    if (commDialog == NULL)
        return;
    canAskEscort = 0;
    canAskHelp = 0;
    for (i = 0; i < kMaxRanks; i++) {
        if (rankData[i].active != 0 && rankData[i].loaded != 0
            && GovtAllies(commShip->govt, rankData[i].govt)) {
            if ((rankData[i].flags & kRankCallsAssistance) != 0)
                canAskEscort = 1;
            if ((rankData[i].flags & kRankFreeRepair) != 0)
                canAskHelp = 1;
        }
    }
    if (commShip->govt != -1 && (govtData[commShip->govt].flags2 & kGovtRoadsideAssistance) != 0)
        canAskHelp = 1;
    commDialogMode = kCommModeShip;
    commBackgroundPic = GetPicture(kShipCommPictID);
    FlushAllInput();
    CenterWindow(GetDialogWindow(commDialog), gWind);
    ShowWindowNoFlash(GetDialogWindow(commDialog));
    SetPort(GetDialogPort(commDialog));
    FlushEvents(everyEvent - diskMask, 0);
    InvalWindowRect(GetDialogWindow(commDialog), GetDialogPortRect(commDialog));
    CommDialogUpdate();
    SelectWindow(GetDialogWindow(commDialog));
    BringToFront(GetDialogWindow(commDialog));

    do {
        if (gQuit)
            done = 1;
        MyModalDialog(commDialog, CommFilter, &itemHit, 0);
        if (itemHit == kCommCloseItem) {
            DrawCommDialogButtons(-1);
            done = 1;
        }
        if (itemHit == kCommRequestItem) {
            PlaySound(beepSnd[kBeepAttention], 1, gSoundVolume, gSoundVolume);
            if (!IsDisabled(commShip)) {
                if (commShip->parentShip == 0 && commShip->aiType == kAITypeEscort && !hasMission) {
                    releaseCommEscort = 1;
                    LoadResponse(kReplyGoodbye);
                    InvalDialogItem(commDialog, kCommInfoItem);
                    DrawCommDialogButtons(-1);
                } else if (!cantTalk) {
                    DrawCommDialogButtons(-1);
                    if (ExtendedIsThreatToPlayer(commShip)) {
                        missionPending = 0;
                        if (commShip->specialMission != -1
                            && currentMissionObjectives[commShip->specialMission].active != 0
                            && currentMissions[commShip->specialMission].specialShipBehavior
                            == kShipBehavAttackPlayer)
                            missionPending = 1;
                        if (!missionPending) {
                            if (commShip->defenseStellar != -1)
                                LoadResponse(kReplyInYourDreams);
                            else if (commShip->persType == kPersBountyHunter)
                                LoadResponse(kReplyInYourDreams);
                            else if (willTakeBribe) {
                                if (bribeFlux < kBribeFluxGood)
                                    LoadResponse(kReplyGoodMood);
                                else if (bribeFlux > kBribeFluxBad)
                                    LoadResponse(kReplyBadMood);
                                else
                                    LoadResponse(kReplyPayFirst);
                                CommDialogUpdate();
                                r = DoShipCommPayment();
                                SetPort(GetDialogPort(commDialog));
                                if (r == kPaymentMade) {
                                    LoadResponse(kReplyPleasure);
                                    AIMakeShipLeave(commShip);
                                    commShip->aiType = kAITypeWimpyTrader;
                                } else if (r == kPaymentDeclined) {
                                    LoadResponse(kReplyPrepareToDie);
                                    AIMakeShipAttackPlayer(commShip);
                                } else if (r == kPaymentTooPoor)
                                    LoadResponse(kReplyNoMoney);
                                InvalWindowRect(GetDialogWindow(commDialog), GetDialogPortRect(commDialog));
                            } else
                                LoadResponse(kReplyInYourDreams);
                        } else
                            LoadResponse(kReplyInYourDreams);
                    } else if (AIDoesShipLikePlayer(commShip) && !commShipXeno && !noBribe) {
                        if (IsShipThreatened(commShip) || AIIsShipBusy(commShip)) {
                            if (IsRefuellingPlayer(commShip) || IsRepairingPlayer(commShip))
                                LoadResponse(kReplyOnMyWay);
                            else if (commShip->aiType <= kAITypeInterceptor)
                                LoadResponse(kReplyBusy);
                            else
                                LoadResponse(kReplyCannotHelp);
                        } else if (IsPlayerThreatened()) {
                            if (IsPlayerThreatenedByMyEnemy(commShip)) {
                                if (canAskEscort) {
                                    LoadResponse(kReplyOnMyWay);
                                    AIFightEnemyThreatToPlayer(commShip);
                                    AICallForReinforcements(commShip, 1);
                                } else if (commShipXeno)
                                    LoadResponse(kReplyInYourDreams);
                                else if (commShip->aiType == kAITypeWimpyTrader)
                                    LoadResponse(kReplyRatherNot);
                                else if (commShip->aiType == kAITypeBraveTrader) {
                                    if (commShip->index % 3 == 0 && commShip->govt == -1) {
                                        if (bribeFlux < kBribeFluxGood)
                                            LoadResponse(kReplyGoodMood);
                                        else if (bribeFlux > kBribeFluxBad)
                                            LoadResponse(kReplyBadMood);
                                        else
                                            LoadResponse(kReplyPayFirst);
                                        CommDialogUpdate();
                                        r = DoShipCommPayment();
                                        SetPort(GetDialogPort(commDialog));
                                        if (r == kPaymentMade) {
                                            LoadResponse(kReplyOnMyWay);
                                            AIFightEnemyThreatToPlayer(commShip);
                                        } else if (r == kPaymentDeclined)
                                            LoadResponse(kReplyComedian);
                                        else if (r == kPaymentTooPoor)
                                            LoadResponse(kReplyNoMoney);
                                    } else
                                        LoadResponse(kReplyRatherNot);
                                } else if (commShip->aiType == kAITypeWarship
                                           || commShip->aiType == kAITypeInterceptor) {
                                    if (bribeFlux < kBribeFluxGood)
                                        LoadResponse(kReplyGoodMood);
                                    else if (bribeFlux > kBribeFluxBad)
                                        LoadResponse(kReplyBadMood);
                                    else
                                        LoadResponse(kReplyPayFirst);
                                    CommDialogUpdate();
                                    r = DoShipCommPayment();
                                    SetPort(GetDialogPort(commDialog));
                                    if (r == kPaymentMade) {
                                        LoadResponse(kReplyOnMyWay);
                                        AIFightEnemyThreatToPlayer(commShip);
                                    } else if (r == kPaymentDeclined)
                                        LoadResponse(kReplyComedian);
                                    else if (r == kPaymentTooPoor)
                                        LoadResponse(kReplyNoMoney);
                                } else {
                                    LoadResponse(kReplyOnMyWay);
                                    AIFightThreatToPlayer(commShip);
                                }
                            } else
                                LoadResponse(kReplyInYourDreams);
                        } else {
                            if ((shipData->fuel < kJumpFuel && ShipFuelCapacity(shipData) > 0)
                                || IsDisabled(shipData)) {
                                if (commShipXeno)
                                    LoadResponse(kReplyInYourDreams);
                                else if (commShip->aiType <= kAITypeInterceptor) {
                                    if (bribeFlux < kBribeFluxGood)
                                        LoadResponse(kReplyGoodMood);
                                    else if (bribeFlux > kBribeFluxBad)
                                        LoadResponse(kReplyBadMood);
                                    else
                                        LoadResponse(kReplyHelpForPay);
                                    CommDialogUpdate();
                                    r = 0;
                                    if (canAskHelp)
                                        r = kPaymentMade;
                                    if (r != kPaymentMade) {
                                        r = DoShipCommPayment();
                                        SetPort(GetDialogPort(commDialog));
                                    }
                                    if (r == kPaymentMade) {
                                        LoadResponse(kReplyOnMyWay);
                                        if (IsDisabled(shipData))
                                            AIMakeShipRepairPlayer(commShip);
                                        else
                                            AIMakeShipRefuelPlayer(commShip);
                                    } else if (r == kPaymentDeclined)
                                        LoadResponse(kReplyComedian);
                                    else if (r == kPaymentTooPoor)
                                        LoadResponse(kReplyNoMoney);
                                } else
                                    LoadResponse(kReplyCannotDoThat);
                            } else
                                LoadResponse(kReplyNoTrouble);
                        }
                    } else
                        LoadResponse(kReplyInYourDreams);
                }
            } else {
                if (!wontTalk)
                    LoadResponse(kReplyNoResponse);
            }
        }
        if (itemHit == kCommAdviceItem) {
            PlaySound(beepSnd[kBeepAttention], 1, gSoundVolume, gSoundVolume);
            DrawCommDialogButtons(-1);
            if (IsDisabled(commShip) || wontTalk)
                LoadResponse(kReplyNoResponse);
            else if (ExtendedIsThreatToPlayer(commShip))
                LoadResponse(kReplyWasteOfTime);
            else if (AIDoesShipLikePlayer(commShip))
                strncpy((char *)commResponseString, (char *)adviceString, 254);
            else
                LoadResponse(kReplyWasteOfTime);
        }
        if (itemHit != -1) {
            SetPort(GetDialogPort(commDialog));
            InvalDialogItem(commDialog, kCommReplyItem);
            InvalDialogItem(commDialog, kCommInfoItem);
        }
    } while (!done);

    if (commBackgroundPic != NULL) {
        ReleaseResource((Handle)commBackgroundPic);
        commBackgroundPic = NULL;
    }
    if (commShipPic != NULL) {
        HPurge((Handle)commShipPic);
        ReleaseResource((Handle)commShipPic);
        commShipPic = NULL;
    }
    PlaySound(beepSnd[kBeepShort], 1, gSoundVolume, gSoundVolume);
    if (releaseCommEscort) {
        DestroyPartialFleetCargo(commShip->index);
        commShip->parentShip = -1;
        commShip->aiType = shipClass[commShip->type].inherentAI;
        commShip->boarded = 1;
        commShip->formerEscort = kFormerNone;
        AISetup(commShip);
        AIMakeShipLeave(commShip);
        statusRedraw[kRedrawCargo] = 1;
    }
    GetDialogHalfSize(commDialog, r, halfH);
    DisposeDialogNoFlash(commDialog);
    commDialog = NULL;
    gSpeedMult = 0;
    commShip->hailed = 1;
    commShip = NULL;
    SWSetPortToWindow(gSpriteWorld);
    RefreshSAT();
}

// i386 0x000920f3 ppc 0x0009dd38
short DoShipCommPayment(void)
{
    short answer;

    CommDialogUpdate();
    haggleVal = initialHaggleVal;
    answer = DoHaggleDialog(0, kBribeHaggleChance);
    SetPort(GetDialogPort(commDialog));
    if (shipData->credits >= haggleVal) {
        if (answer == kHaggleAgreed) {
            shipData->credits -= haggleVal;
            statusRedraw[kRedrawCargo] = 1;
            return kPaymentMade;
        }
        initialHaggleVal += 1000;
        return kPaymentDeclined;
    }
    return kPaymentTooPoor;
}

// i386 0x000908ed ppc 0x0009c440
pascal Boolean CommFilter(long unused, EventRecord *ev, short *itemHit)
{
    Point where;
    short button;
    short key;
    Boolean wontTalk;

    if (ev->what == keyDown) {
        key = (ev->message & keyCodeMask) >> 8;
        if (IsReturnKey(key) || key == kEKeyCode || key == kEscapeKeyCode) {
            *itemHit = kCommCloseItem;
            return 1;
        }
        wontTalk = 0;
        if (commShip != NULL) {
            if (commShip->govt != -1) {
                if ((govtData[commShip->govt].flags2 & kGovtNotTalkative) != 0)
                    wontTalk = 1;
            }
        }
        if (!wontTalk) {
            if (key == kRKeyCode) {
                *itemHit = kCommRequestItem;
                return 1;
            }
        }
        if (key == kGKeyCode) {
            *itemHit = kCommAdviceItem;
            return 1;
        }
    }
    if (ev->what == mouseDown) {
        where = ev->where;
        GlobalToLocal(&where);
        CommDialogUpdate();
        button = TrackCommDialogButtons(where);
        if (button >= 0 && button <= kCommButtons) {
            *itemHit = button + 1;
            return 1;
        }
        *itemHit = -1;
        return 1;
    }
    if (ev->what == updateEvt) {
        BeginUpdate(GetDialogWindow(commDialog));
        CommDialogUpdate();
        EndUpdate(GetDialogWindow(commDialog));
    }
    return 0;
}

// i386 0x000903f5 ppc 0x0009c014
void CommDialogUpdate(void)
{
    Rect bounds;
    Rect box;
    Rect textBox;
    short itemType;
    Handle item;
    unsigned char text[255]; /* BUG: a 255-character commResponseString overruns text by one */

    SetGWorldContainer(&loadPort);
    ForeColor(blackColor);
    PaintDialogBackground(commDialog, commBackgroundPic);
    DrawCommDialogButtons(-1);
    GetDialogItem(commDialog, kCommPictItem, &itemType, &item, &box);
    if (commShipPic != NULL) {
        ForeColor(blackColor);
        DrawPicHandle(commShipPic, &box);
    }
    GetDialogItem(commDialog, kCommInfoItem, &itemType, &item, &box);
    ForeColor(blackColor);
    PaintRect(&box);
    RGBForeColor(&rgbMedGrey);
    TextFont(smallTextFont);
    TextSize(smallTextSize);
    MoveTo(box.left, box.top + 12);
    DrawIndString(kGameStrList, kStrClass);
    MoveTo(box.left + 35, box.top + 12);
    ForeColor(whiteColor);
    if (commShip->persType == kPersCaptainHector) {
        DrawString("\pAmbrosia Mascot");
    } else {
        DrawString(shipClassStr);
        if (shipGovtStr[0] != 0) {
            MoveTo(box.left + 35, box.top + 25);
            DrawString("\p(");
            DrawString(shipGovtStr);
            DrawString("\p)");
        }
    }
    MoveTo(box.left, box.top + 40);
    RGBForeColor(&rgbMedGrey);
    if (ExtendedIsThreatToPlayer(commShip)) {
        DrawIndString(kGameStrList, kStrStatus);
        DrawString("\p  ");
        ForeColor(redColor);
        TextFace(1);
        DrawIndString(kGameStrList, kStrHostile);
        TextFace(0);
    } else if (commShip->parentShip == 0 && !releaseCommEscort) {
        DrawIndString(kGameStrList, kStrStatus);
        MoveTo(box.left + 35, box.top + 40);
        RGBForeColor(&brightGreen);
        if (commShip->hired != 0)
            DrawIndString(kGameStrList, kStrHiredEscort);
        else
            DrawIndString(kGameStrList, kStrEscort);
    }
    ForeColor(blackColor);
    GetDialogItem(commDialog, kCommReplyItem, &itemType, &item, &box);
    pstrcpy(text, commResponseString);
    PtoCstr(text);
    InsetRect(&box, 1, 1);
    TextFont(smallTextFont);
    TextSize(smallTextSize);
    ForeColor(whiteColor);
    PaintRect(&box);
    textBox = box;
    InsetRect(&textBox, 4, 2);
    ForeColor(blackColor);
    strcpy(briefingTextPtr, (char *)text);
    MungeBriefing(0, -1);
    TETextBox(briefingTextPtr, strlen(briefingTextPtr), &textBox, 0);
    InvertRect(&box);
    SWSetPortToWindow(gSpriteWorld);
    SetPort(GetDialogPort(commDialog));
    ForeColor(blackColor);
    CopyLoadPortToDialog(commDialog, NULL);
}

#define kStellarCommDlogID     1009
#define kStellarCommPictID     8512
#define kStellarTypeStringBase 7000  /* 'STR ', ahead of the list */
#define kStellarTypeStrList    1100
#define kStellarReplyStrList   3002

/* the stellar comm dialog's items */
#define kStellarCloseItem   1
#define kStellarGreetItem   2  /* a bribe where the player is hated */
#define kStellarTributeItem 3  /* or release, once dominated */
#define kStellarReplyItem   4
#define kStellarPictItem    5
#define kStellarInfoItem    6

/* the stellars' replies, the groups of STR# 3002 */
#define kStellarReplyChannelOpen 0   /* then the stellar's name */
#define kStellarReplyLaugh       1
#define kStellarReplyDefiance    2
#define kStellarReplyWasteOfTime 4
#define kStellarReplyYouWish     6
#define kStellarReplyBribeOffer  8
#define kStellarReplyYeahRight   9
#define kStrPlanetPaysTribute    26  /* indexes */
#define kStrStationPaysTribute   27
#define kStrPlanetReleased       36
#define kStrStationReleased      37

#define kTributeMinKills     12800
#define kTributePenaltyCount 5  /* the demand counts as so many kills */

// i386 0x00096949 ppc 0x000a25ac
void DoPlanetCommDialog(short stellar)
{
    short itemHit;
    unsigned char text[256];
    unsigned char pname[256];
    short i;
    short n;
    Boolean done;
    short halfH;
    short answer;
    short itemType;
    Handle item;
    Rect box;

    done = 0;
    if (screenFaded)
        return;
    if (shipData->targetStellar == -1)
        return;
    if ((stellarData[shipData->targetStellar].flags & kSpobUninhabited) != 0) {
        PlaySound(beepSnd[kBeepDenied], 1, gSoundVolume, gSoundVolume);
        return;
    }
    responseRandom = Rand(5);
    adviceRandom = adviceDisasterRandom = -1;
    commShip = NULL;
    n = shipData->credits * 0.000001;
    if (n <= 0)
        n = 1;
    initialHaggleVal = Rand(n) * 1000 + 3000;
    if (stellarData[shipData->targetStellar].govt != -1
        && (govtData[stellarData[shipData->targetStellar].govt].flags & kGovtGreedy) != 0)
        initialHaggleVal *= 1.5;
    if (initialHaggleVal > shipData->credits * 0.333)
        initialHaggleVal = shipData->credits * 0.333;
    initialHaggleVal /= 1000;
    initialHaggleVal *= 1000;
    if (initialHaggleVal > 900000)
        initialHaggleVal = 900000;
    if (initialHaggleVal < 1000)
        initialHaggleVal = 1000;
    hasDemandedTribute = 0;
    if (!LoadPluginString(stellarData[shipData->targetStellar].type + kStellarTypeStringBase, (char *)stellarTypeStr))
        GetIndString(stellarTypeStr, kStellarTypeStrList, stellarData[shipData->targetStellar].type + 1);
    PlaySound(beepSnd[kBeepMessage], 1, gSoundVolume, gSoundVolume);
    ShowTheCursor();
    commDialog = NULL;
    commDialog = GetNewDialog(kStellarCommDlogID, NULL, (WindowRef)-1L);
    if (commDialog == NULL)
        return;
    if (stellarData[shipData->targetStellar].minStatus == kMinStatusNever)
        hatesPlayer = 1;
    else if (playerRecord[shipData->curSystem] >= stellarData[shipData->targetStellar].minStatus
             || stellarData[shipData->targetStellar].minStatus == kMinStatusAlways)
        hatesPlayer = 0;
    else
        hatesPlayer = 1;
    if (hatesPlayer && stellarData[shipData->targetStellar].govt != -1) {
        if (PlayerBlessedByGovt(stellarData[shipData->targetStellar].govt, kBlessCanLand))
            hatesPlayer = 0;
        else if (govtData[stellarData[shipData->targetStellar].govt].iffScrambled != 0)
            hatesPlayer = 0;
    }
    willTakeBribe = 0;
    if (bribeRandom < 0)
        bribeRandom = Rand(100);
    if (bribeRandom > 30) {
        if (stellarData[shipData->targetStellar].govt == -1)
            willTakeBribe = 1;
        else if ((govtData[stellarData[shipData->targetStellar].govt].flags & kGovtPlanetsBribable) != 0)
            willTakeBribe = 1;
    }
    if (stellarData[shipData->targetStellar].govt != -1
        && (govtData[stellarData[shipData->targetStellar].govt].flags & kGovtGreedy) != 0)
        willTakeBribe = 1;
    if ((stellarData[shipData->targetStellar].flags & kSpobUninhabited) != 0)
        LoadResponse(kReplyNoResponse);
    else if (!hatesPlayer || stellarData[shipData->targetStellar].dominated != 0) {
        LoadStellarResponse(kStellarReplyChannelOpen);
        strncpy((char *)text, (char *)commResponseString, 254);
        PtoCstr(text);
        pstrcpy(pname, (StringPtr)stellarData[shipData->targetStellar].name);
        PtoCstr(pname);
        strcat((char *)text, (char *)pname);
        strcat((char *)text, ".");
        CtoPstr((char *)text);
        strncpy((char *)commResponseString, (char *)text, 254);
    } else
        LoadResponse(kReplyWhatDoYouWant);
    commDialogMode = kCommModePlanet;
    commBackgroundPic = GetPicture(kStellarCommPictID);
    FlushAllInput();
    CenterWindow(GetDialogWindow(commDialog), gWind);
    ShowWindowNoFlash(GetDialogWindow(commDialog));
    SetPort(GetDialogPort(commDialog));
    FlushEvents(everyEvent - diskMask, 0);
    InvalWindowRect(GetDialogWindow(commDialog), GetDialogPortRect(commDialog));
    PlanetCommDialogUpdate();
    SelectWindow(GetDialogWindow(commDialog));
    BringToFront(GetDialogWindow(commDialog));

    do {
        if (gQuit)
            done = 1;
        MyModalDialog(commDialog, PlanetCommFilter, &itemHit, 0);
        if (itemHit == kStellarCloseItem)
            done = 1;
        if (itemHit == kStellarGreetItem || itemHit == kStellarTributeItem) {
            SetPort(GetDialogPort(commDialog));
            DrawPlanetCommDialogButtons(-1);
            LoadResponse(kReplyNoResponse);
            PlaySound(beepSnd[kBeepAttention], 1, gSoundVolume, gSoundVolume);
            if (itemHit == kStellarGreetItem) {
                if (hatesPlayer && stellarData[shipData->targetStellar].dominated == 0) {
                    if (willTakeBribe) {
                        LoadStellarResponse(kStellarReplyBribeOffer);
                        PlanetCommDialogUpdate();
                        haggleVal = initialHaggleVal;
                        answer = DoHaggleDialog(0, kBribeHaggleChance);
                        PlaySound(beepSnd[kBeepAttention], 1, gSoundVolume, gSoundVolume);
                        if (shipData->credits >= haggleVal) {
                            if (answer == kHaggleAgreed) {
                                dockPermission = kDockGranted + 1; /* past the frame that tells the player */
                                dockTarget = shipData->targetStellar;
                                shipData->aiTimer = 0;
                                pstrcpy(text, shipName);
                                PtoCstr(text);
                                strcat((char *)text, ", ");
                                if ((stellarData[shipData->targetStellar].flags & kSpobIsStation) != 0)
                                    StrcatIndCString((char *)text, kGameStrList, kStrClearedToDock + 1);
                                else
                                    StrcatIndCString((char *)text, kGameStrList, kStrClearedToLand + 1);
                                strcat((char *)text, " ");
                                StrcatIndCString((char *)text, kGameStrList, kStrFinalApproach);
                                CtoPstr((char *)text);
                                DisplayComm((char *)text, kCommFramesNotice, 0, kCommTextSize,
                                            &rgbWhite, 0, 0);
                                shipData->credits -= haggleVal;
                                statusRedraw[kRedrawCargo] = 1;
                                willTakeBribe = 0;
                                done = 1;
                            } else {
                                willTakeBribe = 0;
                                bribeRandom = 0;
                                initialHaggleVal += 1000;
                                LoadStellarResponse(kStellarReplyYouWish);
                                PlanetCommDialogUpdate();
                            }
                        } else {
                            LoadStellarResponse(kStellarReplyWasteOfTime);
                            PlanetCommDialogUpdate();
                        }
                        InvalWindowRect(GetDialogWindow(commDialog), GetDialogPortRect(commDialog));
                    } else {
                        LoadStellarResponse(kStellarReplyYeahRight);
                        PlanetCommDialogUpdate();
                    }
                } else {
                    if (!hatesPlayer)
                        LoadResponse(kReplyHello);
                    else
                        LoadStellarResponse(kStellarReplyWasteOfTime);
                    InvalWindowRect(GetDialogWindow(commDialog), GetDialogPortRect(commDialog));
                }
            }
            if (itemHit == kStellarTributeItem) {
                if ((stellarData[shipData->targetStellar].flags2 & kSpobAlwaysDominated) == 0) {
                    if (stellarData[shipData->targetStellar].dominated != 0) {
                        if ((stellarData[shipData->targetStellar].flags & kSpobIsStation) != 0)
                            GetIndString(commResponseString, kStellarReplyStrList, kStrStationReleased);
                        else
                            GetIndString(commResponseString, kStellarReplyStrList, kStrPlanetReleased);
                        dockPermission = 0;
                        dockTarget = -1;
                        stellarData[shipData->targetStellar].dominated = 0;
                        if (stellarData[shipData->targetStellar].defCount > kDefWaveEncoded) {
                            if (stellarData[shipData->targetStellar].defCount > kDefWaveEncodedMany)
                                stellarData[shipData->targetStellar].defShipsLeft =
                                    stellarData[shipData->targetStellar].defCount / kDefWaveModulus
                                    - kDefWaveEncodedMany / kDefWaveModulus;
                            else
                                stellarData[shipData->targetStellar].defShipsLeft =
                                    stellarData[shipData->targetStellar].defCount / kDefWaveModulus
                                    - kDefWaveEncoded / kDefWaveModulus;
                        } else
                            stellarData[shipData->targetStellar].defShipsLeft =
                                stellarData[shipData->targetStellar].defCount;
                        if (playerRecord[shipData->curSystem]
                                >= stellarData[shipData->targetStellar].minStatus
                            && stellarData[shipData->targetStellar].minStatus > kMinStatusAlways
                            && stellarData[shipData->targetStellar].minStatus != kMinStatusNever)
                            playerRecord[shipData->curSystem] =
                                stellarData[shipData->targetStellar].minStatus - 1;
                        crashlog_mission_bit_set(
                            "releasing stellar", stellarData[shipData->targetStellar].name, 1,
                            shipData->targetStellar + kFirstResourceID,
                            stellarData[shipData->targetStellar].onRelease);
                        EvalMissionBitSetString(stellarData[shipData->targetStellar].onRelease);
                        InvalWindowRect(GetDialogWindow(commDialog), GetDialogPortRect(commDialog));
                    } else {
                        hatesPlayer = 1;
                        if (playerRecord[shipData->curSystem]
                                >= stellarData[shipData->targetStellar].minStatus
                            && stellarData[shipData->targetStellar].minStatus > kMinStatusAlways
                            && stellarData[shipData->targetStellar].minStatus != kMinStatusNever)
                            playerRecord[shipData->curSystem] =
                                stellarData[shipData->targetStellar].minStatus - 1;
                        SlapWithPenalty(shipData->curSystem,
                                     stellarData[shipData->targetStellar].govt, kCrimeKilling, -1);
                        if (playerKills < kTributeMinKills && !cheatsActive) {
                            SetPort(GetDialogPort(commDialog));
                            LoadStellarResponse(kStellarReplyLaugh);
                            InvalWindowRect(GetDialogWindow(commDialog), GetDialogPortRect(commDialog));
                        } else if (hasDemandedTribute
                                   || stellarData[shipData->targetStellar].defShipsLeft > 0
                                   || stellarData[shipData->targetStellar].defenseActive != 0) {
                            SetPort(GetDialogPort(commDialog));
                            LoadStellarResponse(kStellarReplyDefiance);
                            InvalWindowRect(GetDialogWindow(commDialog), GetDialogPortRect(commDialog));
                            if (stellarData[shipData->targetStellar].defenseActive == 0) {
                                for (i = 0; i <= kTributePenaltyCount - 1; i++)
                                    SlapWithPenalty(shipData->curSystem,
                                                 stellarData[shipData->targetStellar].govt, kCrimeKilling, -1);
                                if (stellarData[shipData->targetStellar].defCount <= kDefWaveEncoded) {
                                    n = stellarData[shipData->targetStellar].defShipsLeft;
                                    stellarData[shipData->targetStellar].defShipsLeft = 0;
                                } else {
                                    stellarData[shipData->targetStellar].defShipsLeft -=
                                        stellarData[shipData->targetStellar].defCount % kDefWaveModulus;
                                    n = stellarData[shipData->targetStellar].defCount % kDefWaveModulus;
                                    if (stellarData[shipData->targetStellar].defShipsLeft < 0) {
                                        n += stellarData[shipData->targetStellar].defShipsLeft;
                                        stellarData[shipData->targetStellar].defShipsLeft = 0;
                                    }
                                }
                                for (i = 0; i < n; i++)
                                    SpawnStellarDefenseShip(shipData->targetStellar);
                            }
                        } else {
                            for (i = 0; i <= kTributePenaltyCount - 1; i++)
                                SlapWithPenalty(shipData->curSystem,
                                             stellarData[shipData->targetStellar].govt, kCrimeKilling, -1);
                            if ((stellarData[shipData->targetStellar].flags & kSpobIsStation) != 0)
                                GetIndString(commResponseString, kStellarReplyStrList,
                                             kStrStationPaysTribute);
                            else
                                GetIndString(commResponseString, kStellarReplyStrList, kStrPlanetPaysTribute);
                            dockPermission = 0;
                            dockTarget = -1;
                            personData[kPersBountyHunter].loaded = 1;
                            stellarData[shipData->targetStellar].dominated = 1;
                            stellarData[shipData->targetStellar].daysDominated = 0;
                            crashlog_mission_bit_set(
                                "dominating stellar", stellarData[shipData->targetStellar].name, 1,
                                shipData->targetStellar + kFirstResourceID,
                                stellarData[shipData->targetStellar].onDominate);
                            EvalMissionBitSetString(stellarData[shipData->targetStellar].onDominate);
                            SetPort(GetDialogPort(commDialog));
                            InvalWindowRect(GetDialogWindow(commDialog), GetDialogPortRect(commDialog));
                        }
                        hasDemandedTribute = 1;
                    }
                }
            }
            SetPort(GetDialogPort(commDialog));
            InvalDialogItem(commDialog, kStellarReplyItem);
            InvalDialogItem(commDialog, kStellarInfoItem);
        }
    } while (!done);

    if (commBackgroundPic != NULL) {
        ReleaseResource((Handle)commBackgroundPic);
        commBackgroundPic = NULL;
    }
    PlaySound(beepSnd[kBeepShort], 1, gSoundVolume, gSoundVolume);
    GetDialogHalfSize(commDialog, n, halfH);
    DisposeDialogNoFlash(commDialog);
    commDialog = NULL;
    gSpeedMult = 0;
    SWSetPortToBackground(gSpriteWorld);
    SetSystemBackgroundColor();
    PaintRect(&gSpriteWorld->windRect);
    ForeColor(blackColor);
    SWSetPortToWindow(gSpriteWorld);
    RefreshSAT();
    RedrawStatus(1);
    RedrawComm(0);
}

// i386 0x000911a9 ppc 0x0009cc58
pascal Boolean PlanetCommFilter(long unused, EventRecord *ev, short *itemHit)
{
    Point where;
    short button;

    if (ev->what == keyDown) {
        short key;

        key = (ev->message & keyCodeMask) >> 8;
        if (IsReturnKey(key) || key == kEKeyCode || key == kEscapeKeyCode) {
            *itemHit = kStellarCloseItem;
            return 1;
        }
        if (key == kOKeyCode || key == kBKeyCode) {
            if (hatesPlayer) {
                *itemHit = kStellarGreetItem;
                return 1;
            }
        }
        if (key == kGKeyCode) {
            if (!hatesPlayer) {
                *itemHit = kStellarGreetItem;
                return 1;
            }
        }
        if (key == kDKeyCode || key == kTKeyCode) {
            if (stellarData[shipData->targetStellar].dominated == 0) {
                *itemHit = kStellarTributeItem;
                return 1;
            }
        }
        if (key == kRKeyCode) {
            if (stellarData[shipData->targetStellar].dominated != 0
                && (stellarData[shipData->targetStellar].flags2 & kSpobAlwaysDominated) == 0) {
                *itemHit = kStellarTributeItem;
                return 1;
            }
        }
    }
    if (ev->what == mouseDown) {
        where = ev->where;
        GlobalToLocal(&where);
        PlanetCommDialogUpdate();
        button = TrackPlanetCommDialogButtons(where);
        if (button >= 0 && button <= kStellarCommButtons - 1) {
            *itemHit = button + 1;
            return 1;
        }
        *itemHit = -1;
        return 1;
    }
    if (ev->what == updateEvt) {
        BeginUpdate(GetDialogWindow(commDialog));
        PlanetCommDialogUpdate();
        EndUpdate(GetDialogWindow(commDialog));
    }
    return 0;
}

// i386 0x00090a98 ppc 0x0009c618
void PlanetCommDialogUpdate(void)
{
    Rect bounds;
    Rect box;
    Rect textBox;
    short itemType;
    Handle item;
    unsigned char text[255]; /* BUG: a 255-character commResponseString overruns text by one */
    RGBColor rgbGold;
    short i;
    short spriteWidth;
    short spriteHeight;

    SetRGB(rgbGold, 0xffff, 0x6666, 0);
    SetGWorldContainer(&loadPort);
    ForeColor(blackColor);
    PaintDialogBackground(commDialog, commBackgroundPic);
    DrawPlanetCommDialogButtons(-1);
    GetDialogItem(commDialog, kStellarReplyItem, &itemType, &item, &box);
    if (RectInRgn(&box, GetWindowVisRgn(GetDialogWindow(commDialog)))) {
        strncpy((char *)text, (char *)commResponseString, 254);
        PtoCstr(text);
        TextFont(smallTextFont);
        TextSize(smallTextSize);
        ForeColor(whiteColor);
        InsetRect(&box, 1, 1);
        PaintRect(&box);
        textBox = box;
        InsetRect(&textBox, 4, 2);
        ForeColor(blackColor);
        TETextBox(text, strlen((char *)text), &textBox, 0);
        InvertRect(&box);
    }
    GetDialogItem(commDialog, kStellarPictItem, &itemType, &item, &box);
    if (RectInRgn(&box, GetWindowVisRgn(GetDialogWindow(commDialog)))) {
        ForeColor(blackColor);
        for (i = 0; i < kStellarSprites; i++) {
            if (stellarSprite[i]->isVisible != 0
                && stellarSprite[i]->userData == shipData->targetStellar) {
                spriteWidth = GetSpriteXSize(stellarSprite[i]);
                spriteHeight = GetSpriteYSize(stellarSprite[i]);
                break;
            }
        }
        textBox.left = textBox.right = (box.left + box.right) / 2;
        textBox.top = textBox.bottom = (box.top + box.bottom) / 2;
        /* BUG: when the stellar has no sprite the size is unset and i is past the end */
        InsetRect(&textBox, -spriteWidth / 2, -spriteHeight / 2);
        CopyBits(GetPortBitMapForCopyBits(loadPort.world),
                 (BitMapPtr)*GetPortPixMap(gSpriteWorld->workFrameP->framePort),
                 &textBox, &textBox, srcCopy, NULL);
        BlitPixieRLEDrawProc(stellarSprite[i]->curFrameP, gSpriteWorld->workFrameP,
                             &stellarSprite[i]->curFrameP->frameRect, &textBox);
        CopyBits((BitMapPtr)*GetPortPixMap(gSpriteWorld->workFrameP->framePort),
                 GetPortBitMapForCopyBits(loadPort.world),
                 &textBox, &textBox, srcCopy, NULL);
    }
    GetDialogItem(commDialog, kStellarInfoItem, &itemType, &item, &box);
    if (RectInRgn(&box, GetWindowVisRgn(GetDialogWindow(commDialog)))) {
        TextFont(smallTextFont);
        TextSize(smallTextSize);
        MoveTo(box.left, box.top + 12);
        ForeColor(whiteColor);
        DrawString((StringPtr)stellarData[shipData->targetStellar].name);
        MoveTo(box.left, box.top + 26);
        RGBForeColor(&rgbMedGrey);
        DrawString(stellarTypeStr);
        if (stellarData[shipData->targetStellar].flags & kSpobUninhabited) {
            MoveTo(box.left, box.top + 42);
            RGBForeColor(&rgbMedGrey);
            DrawIndString(kGameStrList, kStrStatus);
            DrawString("\p  ");
            RGBForeColor(&rgbLightGrey);
            DrawIndString(kGameStrList, kStrUninhabited);
        } else if (stellarData[shipData->targetStellar].dominated != 0) {
            MoveTo(box.left, box.top + 42);
            RGBForeColor(&rgbMedGrey);
            DrawIndString(kGameStrList, kStrStatus);
            DrawString("\p  ");
            RGBForeColor(&brightGreen);
            if (stellarData[shipData->targetStellar].flags2 & kSpobAlwaysDominated)
                DrawIndString(kGameStrList, kStrOwned);
            else
                DrawIndString(kGameStrList, kStrDominated);
        } else if (hatesPlayer) {
            MoveTo(box.left, box.top + 42);
            RGBForeColor(&rgbMedGrey);
            DrawIndString(kGameStrList, kStrStatus);
            DrawString("\p  ");
            TextFace(1);
            if (playerRecord[shipData->curSystem] >= 0) {
                RGBForeColor(&rgbGold);
                DrawIndString(kGameStrList, kStrForbidden);
            } else {
                ForeColor(redColor);
                DrawIndString(kGameStrList, kStrHostile);
            }
            TextFace(0);
        }
    }
    SWSetPortToWindow(gSpriteWorld);
    SetPort(GetDialogPort(commDialog));
    ForeColor(blackColor);
    CopyLoadPortToDialog(commDialog, GetWindowVisRgn(GetDialogWindow(commDialog)));
}

#define kShipCommStrList 3000
#define kResponseAdvice  46  /* the ninth group, kReplyHello */
#define kGovtStrings     7000
#define kGovtStride      10
#define kGovtPluginLow   10010
#define kGovtPluginHigh  10015
#define kGovtAdviceLow   1
#define kGovtAdviceHigh  6

#define kDudeStrings      7500
#define kDudeStringMask   0x0fff
#define kPersPlugin       15000
#define kCommQuoteStrList 7100

/* the prices worth a tip */
#define kSpobDemandExtremes (kSpobDemandLow0 | kSpobDemandHigh0 | \
                             kSpobDemandLow1 | kSpobDemandHigh1 | \
                             kSpobDemandLow2 | kSpobDemandHigh2 | \
                             kSpobDemandLow3 | kSpobDemandHigh3 | \
                             kSpobDemandLow4 | kSpobDemandHigh4 | \
                             kSpobDemandLow5 | kSpobDemandHigh5)

#define kAdviceVariants     3

/* what a ship has to tell */
#define kAdvicePrices    0
#define kAdviceDisasters 1
#define kAdviceDude      2
#define kAdviceGovtHail  3
#define kAdviceKinds     4

// i386 0x0009133c ppc 0x0009ce20
void LoadAdvice(void)
{
    unsigned char text[256];
    short cargo;
    short which;
    short i;
    short count;
    short strCount;
    short demand;
    Handle h;

    GetIndString(adviceString, kGameStrList, kStrGreetings);
    which = -1;
    if (commShip->dude != -1 && (dudeData[commShip->dude].adviceFlags & kDudeInfoAny) != 0) {
        for (;;) {
            which = Rand(kAdviceKinds);
            if (which == kAdvicePrices
                    && (dudeData[commShip->dude].adviceFlags & kDudeInfoPrices) != 0)
                break;
            else if (which == kAdviceDisasters
                    && (dudeData[commShip->dude].adviceFlags & kDudeInfoDisasters) != 0)
                break;
            else if (which == kAdviceDude
                    && (dudeData[commShip->dude].adviceFlags & kDudeInfoAdvice) != 0)
                break;
            else if (which == kAdviceGovtHail
                    && (dudeData[commShip->dude].adviceFlags & kDudeInfoGovtHail) != 0)
                break;
        }
    }
    if (commShip->persType != -1
        && (personData[commShip->persType].flags & kPersShowsDisasters) != 0
        && personData[commShip->persType].commQuote == -1) {
        count = 2; /* unused */
        which = kAdviceDisasters;
    }

    if (which == kAdvicePrices) {
        count = 0;
        for (i = 0; i < kMaxStellars; i++) {
            if (stellarData[i].loaded != 0
                && (stellarData[i].flags & (kSpobCanLand | kSpobTradeCenter)) != 0
                && (stellarData[i].flags & kSpobUninhabited) == 0
                && (stellarData[i].flags & kSpobDemandExtremes) != 0)
                count++;
        }
        i = -1;
        if (count > 0) {
            do {
                cargo = Rand(kCargoTypes);
                i = Rand(kMaxStellars);
                if (stellarData[i].loaded != 0
                    && (stellarData[i].flags & (kSpobCanLand | kSpobTradeCenter)) != 0
                    && (stellarData[i].flags & kSpobUninhabited) == 0) {
                    demand = CalcPortDemand(cargo, stellarData[i].flags);
                    if (demand != kDemandLow && demand != kDemandHigh)
                        i = -1;
                } else
                    i = -1;
            } while (i == -1);
            if (stellarData[i].loaded != 0
                && (stellarData[i].flags & (kSpobCanLand | kSpobTradeCenter)) != 0
                && (stellarData[i].flags & kSpobUninhabited) == 0) {
                demand = CalcPortDemand(cargo, stellarData[i].flags);
                pstrcpy(text, (StringPtr)stellarData[i].name);
                PtoCstr(text);
                strcpy((char *)adviceString, (char *)text);
                strcat((char *)adviceString, " ");
                StrcatIndCString((char *)adviceString, kGameStrList, kStrIsAGoodPlaceTo);
                strcat((char *)adviceString, " ");
                if (demand == kDemandLow)
                    StrcatIndCString((char *)adviceString, kGameStrList, kStrBuy);
                else
                    StrcatIndCString((char *)adviceString, kGameStrList, kStrSell);
                strcat((char *)adviceString, " ");
                pstrcpy(text, lcCargoName[cargo]);
                PtoCstr(text);
                strcat((char *)adviceString, (char *)text);
                strcat((char *)adviceString, ".");
                CtoPstr((char *)adviceString);
            }
        } else {
            GetIndString(adviceString, kGameStrList, kStrGreetings);
        }
    }

    if (which == kAdviceDisasters) {
        count = 0;
        for (i = 0; i < kMaxDisasters; i++) {
            if (disasterData[i].countdown > 1)
                count++;
        }
        i = -1;
        if (count == 1) {
            for (i = 0; i < kMaxDisasters; i++) {
                if (disasterData[i].countdown > 1)
                    break;
            }
        } else if (count > 1) {
            do {
                i = Rand(kMaxDisasters);
            } while (disasterData[i].countdown <= 1);
        }
        if (i != -1) {
            if (disasterData[i].stellarID >= 0 && disasterData[i].stellarID < kMaxStellars) {
                strcpy((char *)adviceString, "");
                StrcatIndCString((char *)adviceString, kGameStrList, kStrLastTimeIWas);
                strcat((char *)adviceString, " ");
                if ((stellarData[disasterData[i].stellarID].flags & kSpobIsStation) != 0)
                    StrcatIndCString((char *)adviceString, kGameStrList, kStrAt);
                else
                    StrcatIndCString((char *)adviceString, kGameStrList, kStrOn);
                strcat((char *)adviceString, " ");
                pstrcpy(text, (StringPtr)stellarData[disasterData[i].stellarID].name);
                PtoCstr(text);
                strcat((char *)adviceString, (char *)text);
                strcat((char *)adviceString, ", ");
                StrcatIndCString((char *)adviceString, kGameStrList, kStrThePriceOf);
                strcat((char *)adviceString, " ");
                pstrcpy(text, lcCargoName[disasterData[i].commodity]);
                PtoCstr(text);
                strcat((char *)adviceString, (char *)text);
                strcat((char *)adviceString, " ");
                StrcatIndCString((char *)adviceString, kGameStrList,
                                 Rand(kAdviceVariants) + kStrWasVeryFirst);
                strcat((char *)adviceString, " ");
                if (disasterData[i].amount < 0)
                    StrcatIndCString((char *)adviceString, kGameStrList, kStrPriceLow);
                else
                    StrcatIndCString((char *)adviceString, kGameStrList, kStrPriceHigh);
                strcat((char *)adviceString, ".");
                CtoPstr((char *)adviceString);
            } else {
                GetIndString(adviceString, kGameStrList, kStrGreetings);
            }
        }
    }

    if (which == kAdviceDude) {
        h = GetResource('STR#',
                        (dudeData[commShip->dude].adviceFlags & kDudeStringMask) + kDudeStrings);
        if (h != NULL) {
            HLock(h);
            BlockMove(*h, &strCount, sizeof(strCount));
            HUnlock(h);
            HPurge(h);
            ReleaseResource(h);
        }
        if (strCount > 0) { /* BUG: unset when there is no such STR# */
            GetIndString(text,
                         (dudeData[commShip->dude].adviceFlags & kDudeStringMask) + kDudeStrings,
                         Rand(adviceRandom % strCount + 1) + 1);
            if (text[0] != 0) {
                pstrcpy((unsigned char *)parseBuffer, text);
                PtoCstr((unsigned char *)parseBuffer);
                ParseTextDescription();
                strcpy((char *)adviceString, parseBuffer);
                CtoPstr((char *)adviceString);
            } else {
                GetIndString(adviceString, kGameStrList, kStrGreetings);
            }
        }
    }

    if (which == kAdviceGovtHail) {
        if (commShip->aiType <= kAITypeBraveTrader) {
            if (!LoadPluginString(commShip->govt * kGovtStride + kGovtPluginLow + responseRandom,
                                  (char *)adviceString))
                GetIndString(adviceString, kGovtStrings + commShip->govt,
                             responseRandom + kGovtAdviceLow);
        } else {
            if (!LoadPluginString(commShip->govt * kGovtStride + kGovtPluginHigh + responseRandom,
                                  (char *)adviceString))
                GetIndString(adviceString, kGovtStrings + commShip->govt,
                             responseRandom + kGovtAdviceHigh);
        }
    }

    if (adviceString[0] == '*' || adviceString[1] == '*' || strlen((char *)adviceString) <= 2)
        GetIndString(adviceString, kShipCommStrList, responseRandom + kResponseAdvice);

    if (commShip->persType != -1
        && personData[commShip->persType].commQuote >= 1
        && !LoadPluginString(personData[commShip->persType].commQuote + kPersPlugin,
                             (char *)adviceString))
        GetIndString(adviceString, kCommQuoteStrList, personData[commShip->persType].commQuote);
}

/* haggleMode */
#define kHaggleMission 0
#define kHaggleRaise   1  /* the player is paid */
#define kHaggleLower   2  /* the player pays */
#define kTextInsetH    4
#define kTextBaseline  12

#define kHaggleDlogID    1008
#define kHagglePictID    8514
#define kHaggleChanceMax 100
#define kHaggleRound     100
#define kItemDone        1
#define kItemHaggle      2
#define kHaggleTextItem  3

// i386 0x00091e67 ppc 0x0009d9e4
short DoHaggleDialog(Boolean raise, short chance)
{
    short itemHit;
    long conv;
    short result;
    Boolean canHaggle;
    Boolean done;
    Boolean haggled;
    short srcH;
    short srcV;
    short destH;
    short destV;
    short halfW;
    short halfH;

    done = 0;
    if (raise)
        haggleMode = kHaggleRaise;
    else
        haggleMode = kHaggleLower;
    result = 0;
    if (Rand(kHaggleChanceMax) <= chance)
        canHaggle = 1;
    else
        canHaggle = 0;

    haggleDialog = NULL;
    haggleDialog = GetNewDialog(kHaggleDlogID, NULL, (WindowRef)-1L);
    if (haggleDialog == NULL)
        return 0;

    haggleBackgroundPic = GetPicture(kHagglePictID);
    CenterWindow(GetDialogWindow(haggleDialog), gWind);
    ShowWindowNoFlash(GetDialogWindow(haggleDialog));
    SetPort(GetDialogPort(haggleDialog));
    HaggleDialogUpdate();
    SelectWindow(GetDialogWindow(haggleDialog));
    BringToFront(GetDialogWindow(haggleDialog));
    FlushEvents(everyEvent - diskMask, 0);

    do {
        if (gQuit != 0)
            done = 1;
        MyModalDialog(haggleDialog, HaggleFilter, &itemHit, 0);
        if (itemHit == kItemDone) {
            DrawHaggleButtons(-1);
            if (result != kHaggleRefused)
                result = kHaggleAgreed;
            done = 1;
        }
        if (itemHit == kItemHaggle) {
            if (canHaggle) {
                if (haggleMode == kHaggleRaise)
                    haggleVal *= 1.33;
                if (haggleMode == kHaggleLower)
                    haggleVal *= 0.75;
                conv = haggleVal;
                conv *= 0.01;
                conv *= kHaggleRound;
                haggleVal = conv;
                HaggleDialogUpdate();
                canHaggle = 0;
                haggled = 1;
                result = kHaggleAgreed;
            } else {
                result = kHaggleRefused;
                done = 1;
            }
            DrawHaggleButtons(-1);
        }
    } while (!done);

    if (haggleBackgroundPic != NULL) {
        ReleaseResource((Handle)haggleBackgroundPic);
        haggleBackgroundPic = NULL;
    }
    GetDialogHalfSize(haggleDialog, halfW, halfH);
    destH = srcH = (GetCWindowPortRect(gWind)->left + GetCWindowPortRect(gWind)->right) / 2;
    destV = srcV = (GetCWindowPortRect(gWind)->top + GetCWindowPortRect(gWind)->bottom) / 2;
    DisposeDialogNoFlash(haggleDialog);
    haggleDialog = NULL;
    RefreshSAT();
    return result;
}

// i386 0x00091d9d ppc 0x0009d8e8
pascal Boolean HaggleFilter(long unused, EventRecord *ev, short *itemHit)
{
    Point where;
    short button;

    if (ev->what == keyDown) {
        short key;

        key = (ev->message & keyCodeMask) >> 8;
        if (IsReturnKey(key)) {
            *itemHit = kItemDone;
            return 1;
        }
        if (key == kAKeyCode) {
            *itemHit = kItemDone;
            return 1;
        }
        if (key == kLKeyCode) {
            *itemHit = kItemHaggle;
            return 1;
        }
    }
    if (ev->what == mouseDown) {
        where = ev->where;
        GlobalToLocal(&where);
        HaggleDialogUpdate();
        button = TrackHaggleButtons(where);
        if (button == 0) {
            *itemHit = kItemDone;
            return 1;
        }
        if (button == 1) {
            *itemHit = kItemHaggle;
            return 1;
        }
        *itemHit = -1;
        return 1;
    }
    if (ev->what == updateEvt) {
        BeginUpdate(GetDialogWindow(haggleDialog));
        HaggleDialogUpdate();
        EndUpdate(GetDialogWindow(haggleDialog));
    }
    return 0;
}

// i386 0x00091b65 ppc 0x0009d6ac
void HaggleDialogUpdate(void)
{
    Rect bounds;
    Rect box;
    short itemType;
    Handle item;

    SetGWorldContainer(&loadPort);
    TextFont(smallTextFont);
    TextSize(smallTextSize);
    ForeColor(blackColor);
    PaintDialogBackground(haggleDialog, haggleBackgroundPic);
    GetDialogItem(haggleDialog, kHaggleTextItem, &itemType, &item, &box);
    ForeColor(whiteColor);
    MoveTo(box.left + kTextInsetH, box.top + kTextBaseline);
    if (haggleMode == kHaggleMission) {
        DrawString("\pThe pay for having completed this mission is ");
    } else if (haggleMode == kHaggleRaise) {
        DrawIndString(kGameStrList, kStrIllPayYou);
        DrawString("\p ");
    } else if (haggleMode == kHaggleLower) {
        if (shipData->targetShip != -1)
            DrawIndString(kGameStrList, kStrPayMe);
        else
            DrawIndString(kGameStrList, kStrPayUs);
        DrawString("\p ");
    }
    DrawCommaNumber(haggleVal);
    DrawString("\p ");
    if (haggleVal > 1)
        DrawString(creditsString);
    else
        DrawString(creditString);
    DrawString("\p.");
    ForeColor(blackColor);
    DrawHaggleButtons(-1);
    SWSetPortToWindow(gSpriteWorld);
    SetPort(GetDialogPort(haggleDialog));
    ForeColor(blackColor);
    CopyLoadPortToDialog(haggleDialog, GetWindowVisRgn(GetDialogWindow(haggleDialog)));
}

/* each reply has five wordings */
#define kReplyWordings       5
#define kLastReply           37  /* the last group of STR# 3000; the next list has one more */
#define kMoreShipCommStrList (kShipCommStrList + 1)
#define kMoreRepliesBias     (1 - (kLastReply + 1) * kReplyWordings)

// i386 0x00090a0b ppc 0x0009c590
void LoadResponse(short which)
{
    if (which <= kLastReply)
        GetIndString(commResponseString, kShipCommStrList, which * kReplyWordings + responseRandom + 1);
    else
        GetIndString(commResponseString, kMoreShipCommStrList,
                     which * kReplyWordings + responseRandom + kMoreRepliesBias);
}

// i386 0x00090a65 ppc 0x0009c5ec
void LoadStellarResponse(short which)
{
    GetIndString(commResponseString, kStellarReplyStrList, which * kReplyWordings + responseRandom + 1);
}

#define kPlunderDlogID 1011
#define kPlunderPictID 8515

/* the plunder dialog's items */
#define kPlunderAbortItem   1
#define kPlunderCargoItem   2
#define kPlunderCreditsItem 3
#define kPlunderAmmoItem    4
#define kPlunderTextItem    5
#define kPlunderEnergyItem  6
#define kPlunderCaptureItem 7

#define kMinShipCredits    1000
#define kMaxCaptureOdds    75
#define kOddsJitter        11
#define kOddsJitterMid     5
#define kPlunderCrewFactor 10.0

#define ShowPlunderMessage(text) \
    (DisplayComm((char *)text, kCommFrames, 0, kCommTextSize, &rgbWhite, 0, 0), RefreshSAT())

// i386 0x0009302b ppc 0x0009ef7c
void DoPlunderDialog(void)
{
    short pers;
    char c;
    short avail;
    short count;
    short itemHit;
    short j;
    short i;
    short qty;
    short found;
    Boolean assigned;
    Boolean named;
    short risk;
    Boolean risky;
    Boolean done;
    unsigned char text[256];
    unsigned char part[256];

    risky = 0;
    done = 0;
    risk = Rand(26) + 15;
    SetPlunderValues();

    if (shipData[shipData->targetShip].persType != -1) {
        pers = shipData[shipData->targetShip].persType;
        if (personData[pers].grantClass > 0 && personData[pers].grantProb > 0
            && personData[pers].grantCount > 0
            && Rand(100) + 1 <= personData[pers].grantProb) {
            count = 0;
            for (i = 0; i < kMaxOutfits; i++) {
                if (outfitSystem[i].itemClass == personData[pers].grantClass
                    && !HasMaxOfItem(i, 0, 0))
                    count++;
            }
            if (count > 0) {
                do {
                    i = Rand(kMaxOutfits);
                } while (outfitSystem[i].itemClass != personData[pers].grantClass
                         || HasMaxOfItem(i, 0, 0));
                qty = (Rand(51) + 50) * personData[pers].grantCount / 100.0;
                if (qty <= 0)
                    qty = 1;
                ShipStatsToSystemInfo();
                avail = ShipFreeMass();
                while (qty > 0 && outfitSystem[i].mass * qty > avail)
                    qty--;
                if (qty > 0) {
                    for (j = 0; j < qty; j++)
                        GrantOutfitItem(i);
                    SystemInfoToShipStats();
                    strcpy((char *)text, "");
                    StrcatIndCString((char *)text, kGameStrList, kStrYouRetrieved);
                    if (qty == 1) {
                        c = tolower(lcOutfitName[i][1]);
                        if (c == 'a' || c == 'e' || c == 'i' || c == 'o' || c == 'u')
                            StrcatIndCString((char *)text, kGameStrList, kStrAn);
                        else
                            StrcatIndCString((char *)text, kGameStrList, kStrA);
                    } else if (qty >= 2 && qty <= 10) {
                        StrcatIndCString((char *)text, kDateNumberStrList, qty + kNumberWordBase);
                    } else {
                        NumToString(qty, part);
                        PtoCstr(part);
                        strcat((char *)text, (char *)part);
                    }
                    strcat((char *)text, " ");
                    if (qty > 1)
                        pstrcpy(part, lcPluralOutfitName[i]);
                    else
                        pstrcpy(part, lcOutfitName[i]);
                    PtoCstr(part);
                    strcat((char *)text, (char *)part);
                    strcat((char *)text, " ");
                    StrcatIndCString((char *)text, kGameStrList, kStrFromThisShip);
                    CtoPstr((char *)text);
                    PlaySound(beepSnd[kBeepShort], 1, gSoundVolume, gSoundVolume);
                    ShowPlunderMessage(text);
                }
            }
        }
    }

    ShowTheCursor();
    plunderDialog = NULL;
    plunderDialog = GetNewDialog(kPlunderDlogID, NULL, (WindowRef)-1L);
    if (plunderDialog == NULL)
        return;
    plunderBackgroundPic = GetPicture(kPlunderPictID);
    CenterWindow(GetDialogWindow(plunderDialog), gWind);
    ShowWindowNoFlash(GetDialogWindow(plunderDialog));
    SetPort(GetDialogPort(plunderDialog));
    PlunderDialogUpdate();
    SelectWindow(GetDialogWindow(plunderDialog));
    BringToFront(GetDialogWindow(plunderDialog));
    FlushEvents(everyEvent - diskMask, 0);
    do {
        if (gQuit)
            done = 1;
        MyModalDialog(plunderDialog, PlunderFilter, &itemHit, 0);
        if (itemHit == kPlunderAbortItem) {
            risk = -1;
            risky = 0;
            PlunderDialogUpdate();
            PlaySound(beepSnd[kBeepShort], 1, gSoundVolume, gSoundVolume);
            done = 1;
        }
        if (risky && Rand(100) <= risk) {
            shipData[shipData->targetShip].shield = 0;
            shipData[shipData->targetShip].armor = 0;
            shipData[shipData->targetShip].deathTimer = 0;
            PlaySound(beepSnd[kBeepShort], 1, gSoundVolume, gSoundVolume);
            GetIndString(text, kGameStrList, kStrPlunderSelfDestruct);
            DisplayComm((char *)text, kCommFrames, 0, kCommTextSize, &rgbWhite, 0, 0);
            SetPort(GetDialogPort(plunderDialog));
            done = 1;
            break;
        }
        risky = 0;
        if (itemHit == kPlunderCargoItem) {
            PlunderDialogUpdate();
            if (salvageType != -1) {
                if (salvageQty > TotalFleetHolds() - TotalCargo(shipData))
                    salvageQty = TotalFleetHolds() - TotalCargo(shipData);
                if (salvageQty <= 0) {
                    PlaySound(beepSnd[kBeepShort], 1, gSoundVolume, gSoundVolume);
                    GetIndString(text, kGameStrList, kStrNoRoomForPlunder);
                    ShowPlunderMessage(text);
                } else {
                    strcpy((char *)text, "");
                    StrcatIndCString((char *)text, kGameStrList, kStrYouSalvaged);
                    strcat((char *)text, " ");
                    NumToString(salvageQty, part);
                    PtoCstr(part);
                    strcat((char *)text, (char *)part);
                    /* BUG: no space before the unit nor after it */
                    if (salvageQty == 1)
                        pstrcpy(part, tonString);
                    else
                        pstrcpy(part, tonsString);
                    PtoCstr(part);
                    strcat((char *)text, (char *)part);
                    StrcatIndCString((char *)text, kGameStrList, kStrOf);
                    strcat((char *)text, " ");
                    pstrcpy(part, lcCargoName[salvageType]);
                    PtoCstr(part);
                    strcat((char *)text, (char *)part);
                    strcat((char *)text, " ");
                    StrcatIndCString((char *)text, kGameStrList, kStrFromThisShip);
                    CtoPstr((char *)text);
                    PlaySound(beepSnd[kBeepShort], 1, gSoundVolume, gSoundVolume);
                    ShowPlunderMessage(text);
                    shipData->cargo[salvageType] += salvageQty;
                    statusRedraw[kRedrawCargo] = 1;
                    salvageQty = 0;
                    salvageType = -1;
                    SetPort(GetDialogPort(plunderDialog));
                    InvalWindowRect(GetDialogWindow(plunderDialog), GetDialogPortRect(plunderDialog));
                }
                salvageType = -1;
                risk *= 2.0;
                risky = 1;
            } else {
                PlaySound(beepSnd[kBeepDenied], 1, gSoundVolume, gSoundVolume);
            }
        }
        if (itemHit == kPlunderCreditsItem) {
            SetPort(GetDialogPort(plunderDialog));
            PlunderDialogUpdate();
            if (salvageCredits > 0) {
                PlaySound(beepSnd[kBeepShort], 1, gSoundVolume, gSoundVolume);
                strcpy((char *)text, "");
                StrcatIndCString((char *)text, kGameStrList, kStrYouStoleAllThe);
                strcat((char *)text, " ");
                strcat((char *)text, creditsCString);
                strcat((char *)text, " ");
                StrcatIndCString((char *)text, kGameStrList, kStrFromThisShip);
                CtoPstr((char *)text);
                ShowPlunderMessage(text);
                shipData->credits += salvageCredits;
                risk *= 1.25;
                risky = 1;
                statusRedraw[kRedrawCargo] = 1;
                DrawStatus();
                salvageCredits = 0;
                SetPort(GetDialogPort(plunderDialog));
                InvalWindowRect(GetDialogWindow(plunderDialog), GetDialogPortRect(plunderDialog));
            } else {
                PlaySound(beepSnd[kBeepDenied], 1, gSoundVolume, gSoundVolume);
            }
        }
        if (itemHit == kPlunderAmmoItem) {
            PlunderDialogUpdate();
            ShipStatsToSystemInfo();
            found = -1;
            if (salvageAmmoType != -1)
                for (i = 0; i < kMaxOutfits; i++) {
                if (outfitSystem[i].modType[0] == kOutfModAmmo
                    && salvageAmmoType == outfitSystem[i].modVal[0]) {
                    found = i;
                    break;
                }
            }
            if (found != -1) {
                qty = 0;
                for (;;) {
                    if (ShipFreeMass() < outfitSystem[found].mass || qty >= salvageAmmoQty
                        || HasMaxOfItem(found, 0, 0) != 0
                       )
                        break;
                    shipData->weap[salvageAmmoType].ammo++;
                    qty++;
                    ShipStatsToSystemInfo();
                }
                if (qty > 0) {
                    strcpy((char *)text, "");
                    StrcatIndCString((char *)text, kGameStrList, kStrYouSalvaged);
                    strcat((char *)text, " ");
                    StrcatOrdinalNumber(qty, (char *)text, 0);
                    strcat((char *)text, " ");
                    if (qty > 1)
                        pstrcpy(part, lcPluralOutfitName[found]);
                    else
                        pstrcpy(part, lcOutfitName[found]);
                    PtoCstr(part);
                    strcat((char *)text, (char *)part);
                    strcat((char *)text, " ");
                    StrcatIndCString((char *)text, kGameStrList, kStrFromThisShip);
                    CtoPstr((char *)text);
                    PlaySound(beepSnd[kBeepShort], 1, gSoundVolume, gSoundVolume);
                    ShowPlunderMessage(text);
                } else {
                    PlaySound(beepSnd[kBeepShort], 1, gSoundVolume, gSoundVolume);
                    GetIndString(text, kGameStrList, kStrNoRoomForAmmo);
                    ShowPlunderMessage(text);
                }
                statusRedraw[kRedrawWeap] = 1;
                risk *= 2.0;
                risky = 1;
                salvageAmmoQty = 0;
                salvageAmmoType = -1;
                SetPort(GetDialogPort(plunderDialog));
                InvalWindowRect(GetDialogWindow(plunderDialog), GetDialogPortRect(plunderDialog));
            } else {
                PlaySound(beepSnd[kBeepDenied], 1, gSoundVolume, gSoundVolume);
            }
        }
        if (itemHit == kPlunderEnergyItem) {
            PlunderDialogUpdate();
            if (salvageFuelQty > 0) {
                PlaySound(beepSnd[kBeepShort], 1, gSoundVolume, gSoundVolume);
                qty = ShipFuelCapacity(shipData) - shipData->fuel;
                if (qty > salvageFuelQty)
                    qty = salvageFuelQty;
                SWSetPortToWindow(gSpriteWorld);
                if (qty > 0) {
                    shipData->fuel += qty;
                    if (shipData->fuel >= ShipFuelCapacity(shipData))
                        DisplayComm((char *)fuelString[kFuelReactorsFilled], kCommFrames, 0,
                                    kCommTextSize, &rgbWhite, 0, 0);
                    else
                        DisplayComm((char *)fuelString[kFuelAllTaken], kCommFrames, 0,
                                    kCommTextSize, &rgbWhite, 0, 0);
                    RefreshSAT();
                } else {
                    ShowPlunderMessage(fuelString[kFuelCannotStore]);
                }
                statusRedraw[kRedrawFuel] = 1;
                DrawStatus();
                risk *= 1.5;
                risky = 1;
                salvageFuelQty = 0;
                SetPort(GetDialogPort(plunderDialog));
                InvalWindowRect(GetDialogWindow(plunderDialog), GetDialogPortRect(plunderDialog));
            } else {
                PlaySound(beepSnd[kBeepDenied], 1, gSoundVolume, gSoundVolume);
            }
        }
        if (itemHit == kPlunderCaptureItem) {
            PlunderDialogUpdate();
            if (shipData[shipData->targetShip].govt != -1
                && (govtData[shipData[shipData->targetShip].govt].flags & kGovtAlwaysDisabled) != 0)
                captureOdds = -1;
            if ((Rand(100) <= captureOdds || cheatsActive != 0)
                && captureOdds > 0) {
                if (Rand(10) == 0) {
                    done = 1;
                    shipData[shipData->targetShip].shield = 0;
                    shipData[shipData->targetShip].armor = 0;
                    shipData[shipData->targetShip].deathTimer = 0;
                    GetIndString(text, kGameStrList, kStrPlunderSelfDestruct);
                    ShowPlunderMessage(text);
                    SetPort((GrafPtr)GetDialogPort(plunderDialog));
                } else {
                    PlaySound(beepSnd[kBeepShort], 1, gSoundVolume, gSoundVolume);
                    if (CanHireEscorts()) {
                        if (shipClass[shipData->type].crew > 0)
                            assigned = DoCapturedShipAssignmentDialog();
                        else
                            assigned = 0;
                        if (assigned) {
                            done = 1;
                            GetIndString(text, kGameStrList, kStrRenameCapturedShip);
                            pstrcpy(part, shipClass[shipData[shipData->targetShip].type].name);
                            part[0]++;
                            part[part[0]++] = ' ';
                            part[part[0]++] = Rand(9) + '1';
                            part[part[0]++] = Rand(9) + '1';
                            part[part[0]++] = Rand(9) + '1';
                            part[part[0]] = 0;
                            named = EVTextInputDialog(text, part, 64);
                            SetPort(GetDialogPort(plunderDialog));
                            if (named) {
                                pstrcpy(shipName, textInputString);
                                SetPort(GetDialogPort(plunderDialog));
                                DoShipCapture(&shipData[shipData->targetShip], 0);
                                SetPort(GetDialogPort(plunderDialog));
                                LoadIntfResource();
                            } else {
                                GetIndString(text, kGameStrList, kStrDecidedNotToCapture);
                                DisplayComm((char *)text, kCommFrames, 0, kCommTextSize, &rgbWhite, 0, 0);
                                SetPort(GetDialogPort(plunderDialog));
                            }
                        } else {
                            done = 1;
                            crashlog_mission_bit_set("capturing",
                                                     (char *)shipClass[shipData[shipData->targetShip].type].name, 1,
                                                     shipData[shipData->targetShip].type + kFirstResourceID,
                                                     shipClass[shipData[shipData->targetShip].type].onCapture);
                            EvalMissionBitSetString(shipClass[shipData[shipData->targetShip].type].onCapture);
                            shipData[shipData->targetShip].aiType = kAITypeEscort;
                            shipData[shipData->targetShip].parentShip = 0;
                            shipData[shipData->targetShip].hired = 0;
                            shipData[shipData->targetShip].armor =
                                ShipArmorCapacity(&shipData[shipData->targetShip]) * kHalfArmorFraction;
                            shipData[shipData->targetShip].govt = -1;
                            shipData[shipData->targetShip].persType = -1;
                            shipData[shipData->targetShip].targetShip = -1;
                            shipData[shipData->targetShip].boarded = 1;
                            shipData[shipData->targetShip].cloakDir = 0;
                            shipData[shipData->targetShip].cloak = 0;
                            shipData[shipData->targetShip].defenseStellar = -1;
                            shipData[shipData->targetShip].grudge = 0;
                            shipData[shipData->targetShip].targetShip = -1;
                            shipData[shipData->targetShip].sellOnLanding = 0;
                            shipData[shipData->targetShip].upgradeOnLanding = 0;
                            shipData[shipData->targetShip].fuelRegenState = -1;
                            AISetup(&shipData[shipData->targetShip]);
                            AIShipCapturedByPlayer(&shipData[shipData->targetShip]);
                            for (i = 0; i < kJamTypes; i++)
                                shipData[shipData->targetShip].jamming[i] = -1;
                            GetIndString(text, kGameStrList, kStrShipJoinedEscorts);
                            ShowPlunderMessage(text);
                            SetPort((GrafPtr)GetDialogPort(plunderDialog));
                            statusRedraw[kRedrawCargo] = 1;
                        }
                    } else {
                        PlaySound(beepSnd[kBeepDenied], 1, gSoundVolume, gSoundVolume);
                        GetIndString(text, kGameStrList, kStrMaximumEscorts);
                        ShowPlunderMessage(text);
                        SetPort((GrafPtr)GetDialogPort(plunderDialog));
                    }
                }
            } else {
                done = 1;
                PlaySound(beepSnd[kBeepDenied], 1, gSoundVolume, gSoundVolume);
                GetIndString(text, kGameStrList, kStrCaptureFailed);
                ShowPlunderMessage(text);
                SetPort((GrafPtr)GetDialogPort(plunderDialog));
            }
        }
        if (!done) {
            PlunderDialogUpdate();
            HandleComm();
            SetPort(GetDialogPort(plunderDialog));
        }
    } while (!done);
    if (plunderBackgroundPic != NULL) {
        ReleaseResource((Handle)plunderBackgroundPic);
        plunderBackgroundPic = NULL;
    }
    SWSetPortToWindow(gSpriteWorld);
    DisposeDialogNoFlash(plunderDialog);
    plunderDialog = NULL;
    SWSetPortToWindow(gSpriteWorld);
    RefreshSAT();
    ResetPlayerPrecalcedValues();
}

/* unused */
// i386 0x00092190 ppc 0x0009ddf0
void EvalPlayerStudliness(void)
{
    ShipObj *ship;

    ship = commShip;
    playerStudliness = 0;
    if (ship->govt == systemData[ship->curSystem].govt) {
        if (playerRecord[ship->curSystem] > 0)
            playerStudliness = 1;
        if (playerRecord[ship->curSystem] >= 120)
            playerStudliness += 2;
    }
    if (playerKills > 0)
        playerStudliness++;
    if (playerKills >= 500)
        playerStudliness += 2;
}

// i386 0x00092219 ppc 0x0009debc
void SetPlunderValues(void)
{
    short count;
    short flags;
    short n;
    short i;
    short j;
    long strength;
    long crew;
    Boolean ok;

    if (shipData[shipData->targetShip].dude != -1)
        flags = dudeData[shipData[shipData->targetShip].dude].flags;
    else
        flags = 0;

    if ((flags & kDudeCarriesMoney) != 0) {
        count = shipClass[shipData[shipData->targetShip].type].cost / 1000;
        if (count * 0.025 > 2.0)
            salvageCredits = (Rand(count * 0.025) + count * 0.025) * 1000.0;
        else
            salvageCredits = count * 0.025 * 1000.0;
        if (salvageCredits < kMinShipCredits)
            salvageCredits = kMinShipCredits;
    } else if (shipData[shipData->targetShip].persType != -1) {
        count = personData[shipData[shipData->targetShip].persType].credits / 1000;
        if (count * 0.5 > 2.0)
            salvageCredits = (Rand(count * 0.5) + count * 0.5) * 1000.0;
        else
            salvageCredits = count * 0.5 * 1000.0;
    } else {
        salvageCredits = -1;
    }
    if (salvageCredits <= 0)
        salvageCredits = -1;

    if ((flags & (0xffff & ~kDudeCarriesMoney)) != 0) { /* BUG: kDudeCargoMask is meant: hangs when no cargo flag is set */
        ok = 0;
        while (!ok) {
            salvageType = Rand(7); /* 6 is no cargo: drawn again */
            ok = 0;
            if (salvageType == kCargoFood && (flags & kDudeCarriesFood) != 0)
                ok = 1;
            if (salvageType == kCargoIndustrial && (flags & kDudeCarriesIndustrial) != 0)
                ok = 1;
            if (salvageType == kCargoMedical && (flags & kDudeCarriesMedical) != 0)
                ok = 1;
            if (salvageType == kCargoLuxury && (flags & kDudeCarriesLuxury) != 0)
                ok = 1;
            if (salvageType == kCargoMetal && (flags & kDudeCarriesMetal) != 0)
                ok = 1;
            if (salvageType == kCargoEquipment && (flags & kDudeCarriesEquipment) != 0)
                ok = 1;
        }
        if (shipClass[shipData[shipData->targetShip].type].cargo > 0) {
            salvageQty = Rand(shipClass[shipData[shipData->targetShip].type].cargo / 2)
                    + shipClass[shipData[shipData->targetShip].type].cargo / 2;
        } else {
            salvageQty = 0;
            salvageType = -1;
        }
    } else {
        salvageType = -1;
    }
    if (salvageQty <= 0)
        salvageType = -1;
    if (salvageType == -1)
        salvageQty = 0;

    count = 0;
    for (i = 0; i < kMaxWeapTypes; i++) {
        if (shipData[shipData->targetShip].weap[i].ammo > 0
            && weaponStats[i].guidance != kGuidanceBay
            && PlayerCanUseAmmoType(i))
            count++;
    }
    if (count > 0) {
        for (;;) {
            n = Rand(kMaxWeapTypes);
            if (shipData[shipData->targetShip].weap[n].ammo > 0
                && weaponStats[n].guidance != kGuidanceBay
                && PlayerCanUseAmmoType(n)) {
                salvageAmmoType = n;
                salvageAmmoQty = shipData[shipData->targetShip].weap[n].ammo;
                break;
            }
        }
    } else {
        salvageAmmoType = -1;
    }

    if (shipClass[shipData[shipData->targetShip].type].fuel > 0)
        salvageFuelQty = Rand(shipClass[shipData[shipData->targetShip].type].fuel / 10) * 10;
    else
        salvageFuelQty = 0;

    strength = shipClass[shipData->type].strength;
    crew = shipClass[shipData->type].crew;
    for (i = 1; i < kMaxShips; i++) {
        if (shipData[i].active != 0 && shipData[i].parentShip == 0
            && shipData[i].aiType == kAITypeEscort && shipData[i].specialMission == -1
            && shipClass[shipData[i].type].inherentAI >= kAITypeWarship) {
            strength += shipClass[shipData[i].type].strength * 0.1;
            crew += shipClass[shipData[i].type].crew * 0.1;
        }
    }

    for (i = 0; i < kMaxOutfits; i++) {
        for (j = 0; j < kOutfMods; j++) {
            if (outfitSystem[i].modType[j] == kOutfModPlunder && outfitSystem[i].modVal[j] > 0)
                crew += outfitSystem[i].modVal[j] * shipSystems[i];
        }
    }

    captureOdds = crew / (shipClass[shipData[shipData->targetShip].type].crew * kPlunderCrewFactor)
            * 100.0;
    for (i = 0; i < kMaxOutfits; i++) {
        for (j = 0; j < kOutfMods; j++) {
            if (outfitSystem[i].modType[j] == kOutfModPlunder && outfitSystem[i].modVal[j] < 0)
                captureOdds += -1 * outfitSystem[i].modVal[j] * shipSystems[i];
        }
    }
    if (strength > shipClass[shipData[shipData->targetShip].type].strength * 5)
        captureOdds += 10;
    captureOdds += kOddsJitterMid - Rand(kOddsJitter);
    if (captureOdds < 1)
        captureOdds = 1;
    if (captureOdds > kMaxCaptureOdds)
        captureOdds = kMaxCaptureOdds;

    if (shipData[shipData->targetShip].govt != -1
        && (govtData[shipData[shipData->targetShip].govt].flags & kGovtAlwaysDisabled) != 0)
        captureOdds = 0;
    if (!IS_REGISTERED())
        captureOdds = 0;
    if (!CanHireEscorts())
        captureOdds = 0;
}

// i386 0x00092f20 ppc 0x0009ee40
pascal Boolean PlunderFilter(long unused, EventRecord *ev, short *itemHit)
{
    Point where;
    short button;

    if (ev->what == keyDown) {
        short key;

        key = (ev->message & keyCodeMask) >> 8;
        if (IsDoneKey(key)) {
            *itemHit = kPlunderAbortItem;
            return 1;
        }
    }
    if (ev->what == mouseDown) {
        where = ev->where;
        GlobalToLocal(&where);
        PlunderDialogUpdate();
        button = TrackPlunderButtons(where);
        if (button == 0) {
            *itemHit = kPlunderAbortItem;
            return 1;
        }
        if (button == 1) {
            *itemHit = kPlunderCargoItem;
            return 1;
        }
        if (button == 2) {
            *itemHit = kPlunderCreditsItem;
            return 1;
        }
        if (button == 3) {
            *itemHit = kPlunderAmmoItem;
            return 1;
        }
        if (button == 4) {
            *itemHit = kPlunderEnergyItem;
            return 1;
        }
        if (button == 5) {
            *itemHit = kPlunderCaptureItem;
            return 1;
        }
        *itemHit = -1;
        return 1;
    }
    if (ev->what == updateEvt) {
        BeginUpdate(GetDialogWindow(plunderDialog));
        PlunderDialogUpdate();
        EndUpdate(GetDialogWindow(plunderDialog));
    }
    return 0;
}

// i386 0x000928b4 ppc 0x0009e884
void PlunderDialogUpdate(void)
{
    short itemType;
    Handle item;
    Rect bounds;
    Rect box;
    unsigned char text[256];
    short i;
    short j;
    Boolean found;

    SetGWorldContainer(&loadPort);
    TextFont(smallTextFont);
    TextSize(smallTextSize);
    ForeColor(blackColor);
    PaintDialogBackground(plunderDialog, plunderBackgroundPic);
    GetDialogItem(plunderDialog, kPlunderTextItem, &itemType, &item, &box);
    ForeColor(blackColor);
    PaintRect(&box);
    RGBForeColor(&rgbLightGrey);
    MoveTo(box.left, box.top + 12);
    DrawIndString(kGameStrList, kStrSelectPlunder);
    RGBForeColor(&rgbLightGrey);
    MoveTo(box.left, box.top + 28);
    DrawIndString(kGameStrList, kStrCargoColon);
    MoveTo(box.left, box.top + 42);
    pstrcpy(text, creditsString);
    if (text[0] != 0) {
        text[1] = toupper(text[1]);
    }
    DrawString(text);
    DrawString("\p:");
    MoveTo(box.left, box.top + 56);
    DrawIndString(kGameStrList, kStrAmmoColon);
    MoveTo(box.left + 50, box.top + 28);
    if (salvageType != -1) {
        ForeColor(whiteColor);
        NumToString(salvageQty, text);
        DrawString(text);
        DrawString("\p ");
        if (salvageQty > 1)
            DrawString(tonsString);
        else
            DrawString(tonString);
        DrawString("\p ");
        DrawIndString(kGameStrList, kStrOf);
        DrawString("\p ");
        DrawString(lcCargoName[salvageType]);
    } else {
        RGBForeColor(&rgbMedGrey);
        DrawIndString(kGameStrList, kStrNone);
    }
    MoveTo(box.left + 50, box.top + 42);
    if (salvageCredits > 0) {
        ForeColor(whiteColor);
        DrawCommaNumber(salvageCredits);
    } else {
        RGBForeColor(&rgbMedGrey);
        DrawIndString(kGameStrList, kStrNone);
    }
    MoveTo(box.left + 50, box.top + 56);
    if (salvageAmmoType != -1) {
        ForeColor(whiteColor);
        NumToString(salvageAmmoQty, text);
        DrawString(text);
        DrawString("\p ");
        found = 0;
        for (i = 0; i < kMaxOutfits; i++) {
            for (j = 0; j < kOutfMods; j++) {
                if (outfitSystem[i].modType[j] == kOutfModAmmo
                    && salvageAmmoType == outfitSystem[i].modVal[j]) {
                    if (salvageAmmoQty == 1)
                        DrawString(lcOutfitName[i]);
                    else
                        DrawString(lcPluralOutfitName[i]);
                    found = 1;
                    break;
                }
            }
            if (found)
                break;
        }
    } else {
        RGBForeColor(&rgbMedGrey);
        DrawIndString(kGameStrList, kStrNone);
    }
    MoveTo(box.left + 1, box.top + 70);
    RGBForeColor(&rgbLightGrey);
    DrawString(fuelString[kFuelEnergyLabel]);
    MoveTo(box.left + 50, box.top + 70);
    if (salvageFuelQty > 0) {
        ForeColor(whiteColor);
        DrawCommaNumber(salvageFuelQty);
    } else {
        RGBForeColor(&rgbMedGrey);
        DrawIndString(kGameStrList, kStrNone);
    }
    MoveTo(box.left + 120, box.top + 70);
    RGBForeColor(&rgbLightGrey);
    DrawIndString(kGameStrList, kStrCaptureOdds);
    MoveTo(box.left + 195, box.top + 70);
    ForeColor(whiteColor);
    NumToString(captureOdds, text);
    DrawString(text);
    DrawString("\p%");
    if (!IS_REGISTERED()) {
        DrawString("\p  (");
        DrawIndString(kNagStrList, kStrUnregistered);
        DrawString("\p)");
    }
    ForeColor(blackColor);
    DrawPlunderButtons(-1);
    SWSetPortToWindow(gSpriteWorld);
    SetPort(GetDialogPort(plunderDialog));
    ForeColor(blackColor);
    CopyLoadPortToDialog(plunderDialog, GetWindowVisRgn(GetDialogWindow(plunderDialog)));
}

/* the escort dialog uses the comm dialog's globals */
#define kEscortDialogID 1022
#define kEscortPictID   8513

#define kEscortCloseItem   1
#define kEscortReleaseItem 2
#define kEscortUpgradeItem 3
#define kEscortSellItem    4
#define kEscortTextItem    10
#define kEscortPictItem    11
#define kEscortInfoItem    12

// i386 0x000951ee ppc 0x000a0eb4
void DoEscortDialog(ShipObj *ship)
{
    short itemHit;
    Boolean done;

    if (ship == NULL)
        return;

    commShip = ship;
    pstrcpy(shipClassStr, shipCommNames[commShip->type]);
    PlaySound(beepSnd[kBeepMessage], 1, gSoundVolume, gSoundVolume);
    commShipPic = GetPicture(shipClass[commShip->type].shipyardPictID);
    ShowTheCursor();

    commDialog = NULL;
    commDialog = GetNewDialog(kEscortDialogID, NULL, (WindowRef)-1L);
    if (commDialog == NULL)
        return;

    commBackgroundPic = GetPicture(kEscortPictID);
    CenterWindow(GetDialogWindow(commDialog), gWind);

    canUpgradeEscort = 0;
    canSellEscort = 0;
    if (commShip->hired == 0)
        canSellEscort = 1;

    if (shipClass[commShip->type].upgradeTo >= 0 && shipClass[commShip->type].upgradeTo < kMaxShipTypes) {
        if (EvalMissionBitTestString(shipClass[shipClass[commShip->type].upgradeTo].availability))
            canUpgradeEscort = 1;
    }

    done = 0;
    commDialogMode = kCommModeEscort;

    ShowWindowNoFlash(GetDialogWindow(commDialog));
    SetPort(GetDialogPort(commDialog));
    FlushEvents(everyEvent - diskMask, 0);
    InvalWindowRect(GetDialogWindow(commDialog), GetDialogPortRect(commDialog));
    EscortDialogUpdate();

    SelectWindow(GetDialogWindow(commDialog));
    BringToFront(GetDialogWindow(commDialog));
    FlushAllInput();

    do {
        if (gQuit)
            done = 1;

        MyModalDialog(commDialog, EscortFilter, &itemHit, 0);

        if (itemHit == kEscortCloseItem) {
            done = 1;
        } else if (itemHit == kEscortReleaseItem) {
            DestroyPartialFleetCargo(commShip->index);
            commShip->parentShip = -1;
            commShip->formerEscort = kFormerNone;
            commShip->boarded = 1;
            commShip->aiType = shipClass[commShip->type].inherentAI;
            AISetup(commShip);
            AIMakeShipLeave(commShip);
            statusRedraw[kRedrawCargo] = 1;
            done = 1;
        } else if (itemHit == kEscortUpgradeItem) {
            if (canUpgradeEscort) {
                commShip->upgradeOnLanding = !commShip->upgradeOnLanding;
                if (commShip->upgradeOnLanding)
                    commShip->sellOnLanding = 0;
            }
        } else if (itemHit == kEscortSellItem) {
            if (canSellEscort) {
                commShip->sellOnLanding = !commShip->sellOnLanding;
                if (commShip->sellOnLanding)
                    commShip->upgradeOnLanding = 0;
            }
        }

        InvalWindowRect(GetDialogWindow(commDialog), GetDialogPortRect(commDialog));
    } while (!done);

    if (commShipPic != NULL) {
        HPurge((Handle)commShipPic);
        ReleaseResource((Handle)commShipPic);
        commShipPic = NULL;
    }

    PlaySound(beepSnd[kBeepShort], 1, gSoundVolume, gSoundVolume);

    if (releaseCommEscort) {
        DestroyPartialFleetCargo(commShip->index);
        commShip->parentShip = -1;
        commShip->aiType = shipClass[commShip->type].inherentAI;
        AIMakeShipLeave(commShip);
        AIDispatch(commShip, 1);
        statusRedraw[kRedrawCargo] = 1;
    }

    DisposeDialogNoFlash(commDialog);
    commShip = NULL;
    commDialog = NULL;
    gSpeedMult = 0;
    if (commBackgroundPic != NULL) {
        ReleaseResource((Handle)commBackgroundPic);
        commBackgroundPic = NULL;
    }
    SWSetPortToWindow(gSpriteWorld);
    RefreshSAT();
}

// i386 0x000950e9 ppc 0x000a0d7c
pascal Boolean EscortFilter(long unused, EventRecord *ev, short *itemHit)
{
    Point where;
    short button;

    if (ev->what == keyDown) {
        short key;

        key = (ev->message & keyCodeMask) >> 8;
        if (IsDoneKey(key)) {
            *itemHit = kEscortCloseItem;
            return 1;
        }
        if (key == kUKeyCode) {
            *itemHit = kEscortUpgradeItem;
            return 1;
        }
        if (key == kSKeyCode) {
            *itemHit = kEscortSellItem;
            return 1;
        }
        if (key == kRKeyCode) {
            *itemHit = kEscortReleaseItem;
            return 1;
        }
        if (key == kCKeyCode) {
            *itemHit = kEscortCloseItem;
            return 1;
        }
    }
    if (ev->what == mouseDown) {
        where = ev->where;
        GlobalToLocal(&where);
        EscortDialogUpdate();
        button = TrackEscortButtons(where);
        if (button == 0) {
            *itemHit = kEscortCloseItem;
            return 1;
        }
        if (button == 1) {
            *itemHit = kEscortReleaseItem;
            return 1;
        }
        if (button == 2) {
            *itemHit = kEscortUpgradeItem;
            return 1;
        }
        if (button == 3) {
            *itemHit = kEscortSellItem;
            return 1;
        }
        *itemHit = -1;
        return 1;
    }
    if (ev->what == updateEvt) {
        BeginUpdate(GetDialogWindow(commDialog));
        EscortDialogUpdate();
        EndUpdate(GetDialogWindow(commDialog));
    }
    return 0;
}

// i386 0x00094a1b ppc 0x000a06c0
void EscortDialogUpdate(void)
{
    Rect box;
    short itemType;
    Handle item;
    unsigned char text[256];

    SetGWorldContainer(&loadPort);
    ForeColor(blackColor);
    PaintDialogBackground(commDialog, commBackgroundPic);
    DrawEscortButtons(-1);
    GetDialogItem(commDialog, kEscortPictItem, &itemType, &item, &box);
    if (RectInRgn(&box, GetWindowVisRgn(GetDialogWindow(commDialog)))) {
        ForeColor(blackColor);
        DrawPicHandle(commShipPic, &box);
    }
    GetDialogItem(commDialog, kEscortInfoItem, &itemType, &item, &box);
    if (RectInRgn(&box, GetWindowVisRgn(GetDialogWindow(commDialog)))) {
        ForeColor(blackColor);
        PaintRect(&box);
        RGBForeColor(&rgbMedGrey);
        TextFont(smallTextFont);
        TextSize(smallTextSize);
        MoveTo(box.left, box.top + 12);
        if (commShip->hired != 0)
            DrawIndString(kGameStrList, kStrHiredEscort);
        else
            DrawIndString(kGameStrList, kStrCapturedEscort);
        DrawString("\p:");
        ForeColor(whiteColor);
        MoveTo(box.left + 3, box.top + 27);
        DrawString(shipClassStr);
        pstrcpy(text, shipClass[commShip->type].subtitle);
        if (text[0] != 0) {
            MoveTo(box.left + 3, box.top + 41);
            DrawString(text);
        }
        ForeColor(blackColor);
    }
    GetDialogItem(commDialog, kEscortTextItem, &itemType, &item, &box);
    if (RectInRgn(&box, GetWindowVisRgn(GetDialogWindow(commDialog)))) {
        ForeColor(blackColor);
        PaintRect(&box);
        TextFont(smallTextFont);
        TextSize(smallTextSize);
        MoveTo(box.left, box.top + 12);
        if (canUpgradeEscort) {
            if (commShip->upgradeOnLanding != 0) {
                RGBForeColor(&rgbLightGrey);
                DrawIndString(kGameStrList, kStrWillBeUpgraded);
            } else {
                RGBForeColor(&rgbMedGrey);
                DrawIndString(kGameStrList, kStrUpgradeCost);
                DrawString("\p ");
                MoveTo(box.left + 70, box.top + 12);
                ForeColor(whiteColor);
                DrawCommaNumber(shipClass[commShip->type].escUpgradeCost);
                DrawString("\p ");
                if (shipClass[commShip->type].escUpgradeCost == 1)
                    DrawString(creditString);
                else
                    DrawString(creditsString);
            }
        } else {
            RGBForeColor(&rgbLightGrey);
            DrawIndString(kGameStrList, kStrCannotBeUpgraded);
        }
        if (canSellEscort) {
            MoveTo(box.left, box.top + 28);
            if (commShip->sellOnLanding != 0) {
                RGBForeColor(&rgbLightGrey);
                DrawIndString(kGameStrList, kStrWillBeSold);
            } else {
                RGBForeColor(&rgbMedGrey);
                DrawIndString(kGameStrList, kStrSellPrice);
                DrawString("\p ");
                MoveTo(box.left + 70, box.top + 28);
                ForeColor(whiteColor);
                DrawCommaNumber(shipClass[commShip->type].tradeIn);
                DrawString("\p ");
                if (shipClass[commShip->type].tradeIn == 1)
                    DrawString(creditString);
                else
                    DrawString(creditsString);
            }
        }
        if (commShip->hired != 0) {
            MoveTo(box.left, box.top + 42);
            RGBForeColor(&rgbMedGrey);
            DrawIndString(kGameStrList, kStrPay);
            DrawString("\p ");
            MoveTo(box.left + 30, box.top + 42);
            ForeColor(whiteColor);
            DrawCommaNumber(shipClass[commShip->type].cost * 0.01);
            DrawString("\p ");
            if (shipClass[commShip->type].cost * 0.01 == 1.0)
                DrawString(creditString);
            else
                DrawString(creditsString);
            DrawString("\p ");
            DrawIndString(kGameStrList, kStrPerDay);
        }
    }
    SWSetPortToWindow(gSpriteWorld);
    SetPort(GetDialogPort(commDialog));
    ForeColor(blackColor);
    CopyLoadPortToDialog(commDialog, GetWindowVisRgn(GetDialogWindow(commDialog)));
}
