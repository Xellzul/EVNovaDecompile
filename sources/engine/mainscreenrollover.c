// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* the main screen's variables, and the button under the mouse drawn */

#include "render.h"
#include "game.h"

/* the main screen's globals */
NOVA_STATIC PicHandle keyPic;
#if NOVA_VER > 10006
PicHandle aboutPic;
PicHandle prefPic[5];
PicHandle sliderPic[2];
MenuHandle fileMenu;
MenuHandle editMenu;
#endif
short keyDialogSel;
short newSoundVol;
#if NOVA_VER > 10006
short sliderPos;
#endif
short introTextID;
short introPictID[kIntroSlides];
short introPictDelay[kIntroSlides];
DialogPtr prefsDialog;
DialogPtr keyDialog;
DialogPtr speedDialog;
Rect standardPicRect;
Rect interfacePicRect;
Rect borderRect;
Rect logoDestRect;
Rect rolloverDestRect;
Rect slideDestRect[kMainSlides];
Boolean didSpeak;
Boolean doMainScreenAnim;
#if NOVA_VER <= 10010
Boolean majorPrefsChange;
#endif
Boolean creatingPilotFile;
#if TARGET_OS_MAC
#if NOVA_VER > 10010 /* up to 1.0.10 at the head of mainscreen.c */
Boolean gUpdateFlag = 0;
#endif
#else
Boolean gUpdateFlag;
#endif
Boolean regNoticeShown;
Boolean showingIntroText;
unsigned char origLicenseName[256];
EventRecord gEvent;
Str255 newPlayerName[2];
Str255 newPilotPopupChoice[2];
SoundRef mainScreenSnd[kMainScreenSounds];
ShortPoint mainMenuCenter;
ShortPoint menuButtonPos[kMainButtons];
GWorldContainer logoPort;
GWorldContainer slidePort[kMainSlides];
short logoIndex;
short rolloverIndex;
short slideIndex[kMainSlides];
short rolloverAlpha;
AnimDelta logoFrameSize;
ShortPoint logoDestPoint;
ShortPoint rolloverDestPoint;
AnimDelta slideFrameSize[kMainSlides];
ShortPoint slideDestPoint[kMainSlides];
ShortPoint menuTopCorner;
short logoFrameCount;
short slideFrameCount[kMainSlides];
uint32_t lastLogoAnimTime;
uint32_t lastRolloverAnimTime;
uint32_t lastSlideAnimTime;
Boolean mainScreenBackgroundDirty;
#if !TARGET_OS_MAC || NOVA_VER > 10010 /* up to 1.0.10 at the head of mainscreen.c */
int32_t reggieStarted = 0;
char reggieVersion[256] = "";
#if NOVA_VER > 10006
Boolean reggieSuccess = 0;
#endif
#endif

// FUNCTION: EVNOVA 0x0048c580
// MAC: _MainScreenRolloverDraw i386 0x00017ad4 ppc 0x0001b76c
void MainScreenRolloverDraw(void)
{
    short idx;
    Rect srcRect;

    if (menuRolloverSprite != NULL) {
        idx = rolloverIndex;
        if (idx < 0)
            idx = 0;
        if (idx >= menuRolloverSprite->numFrames)
            idx = menuRolloverSprite->numFrames - 1;
        srcRect = menuRolloverSprite->frameArray[idx]->frameRect;
        rolloverDestRect.right = rolloverDestRect.left + (srcRect.right - srcRect.left);
        rolloverDestRect.bottom = rolloverDestRect.top + (srcRect.bottom - srcRect.top);
        SWSetSpriteLocation(menuRolloverSprite, rolloverDestRect.left,
                            rolloverDestRect.top);
        menuRolloverSprite->translucency = kHiliteFull;
        menuRolloverSprite->tintRed = rolloverAlpha;
        menuRolloverSprite->tintGreen = rolloverAlpha;
        menuRolloverSprite->tintBlue = rolloverAlpha;
        menuRolloverSprite->tintMode = 0;
        menuRolloverSprite->tintColor = 0;
        gSWCurrentSpriteBeingDrawn = menuRolloverSprite;

        if (gSpriteWorld->pixelDepth == kDepth16) {
            BlitPixieRLETranslucentDrawProc(menuRolloverSprite->frameArray[idx],
                gSpriteWorld->workFrameP, &srcRect, &rolloverDestRect);
        } else {
            BlitPixieRLEDrawProc(menuRolloverSprite->frameArray[idx],
                gSpriteWorld->workFrameP, &srcRect, &rolloverDestRect);
        }
    }
}

#ifdef __cplusplus
/* stands for the empty initialiser the C++ compiler makes for this file */
// FUNCTION: EVNOVA 0x0048c720
void CrtInitHook4(void)
{
}
#endif
