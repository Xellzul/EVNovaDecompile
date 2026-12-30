/* the message line at the bottom of the view */
#include <stddef.h>

#include "burger.h"
#include "macport.h"
#include "game.h"
#include "missions.h"
#include "render.h"
#include "stellar.h"

#define kCommMsgMax     255
#define kCommTextMax    254
#define kTextFaceItalic 2

// FUNCTION: EVNOVA 0x0047e2d0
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
    RGBForeColor(blackColor);
    BackColor(whiteColor);
    SWSetPortToWindow(gSpriteWorld);
    if (noBlit == 0) {
        RGBForeColor(blackColor);
        BackColor(whiteColor);
        CopyBits(GetPortBitMapForCopyBits(gSpriteWorld->backFrameP->framePort),
                 GetPortBitMapForCopyBits(gSpriteWorld->workFrameP->framePort),
                 &commRect, &commRect, srcCopy, NULL);
    }
}

// FUNCTION: EVNOVA 0x0047e430
void RedrawComm(unsigned char noBlit)
{
    if (commCount > 0)
        DisplayComm(commMsg, commCount, 0, kCommTextSize, &rgbWhite, 0, noBlit);
}
