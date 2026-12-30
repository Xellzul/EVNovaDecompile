// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* the message line at the bottom of the view */
#include <stddef.h>

#include "burger.h"
#include "macport.h"
#include "game.h"
#include "missions.h"
#include "render.h"
#include "stellar.h"

EXTERN_C_BEGIN

#define kCommMsgMax     255
#define kCommTextMax    254
#define kTextFaceItalic 2

#if !TARGET_OS_MAC && NOVA_VER <= 10006
/* name is a guess */
// WIN106: 0x0041dd10
void DisplayCommCString(const char *msg, short count, short font, short size,
                        RGBColor *color, unsigned char italic, unsigned char noBlit)
{
    char text[256];

    CStr2PStr(text, msg);
    DisplayComm(text, count, font, size, color, italic, noBlit);
}
#endif

// FUNCTION: EVNOVA 0x0047e2d0
// MAC: _DisplayComm i386 0x00090201 ppc 0x0009be7c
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
        CopyBits(GetPortPixMapBits(gSpriteWorld->backFrameP->framePort),
                 GetPortPixMapBits(gSpriteWorld->workFrameP->framePort),
                 &commRect, &commRect, srcCopy, NULL);
    }
}

// FUNCTION: EVNOVA 0x0047e430
// MAC: _RedrawComm i386 0x000903a0 ppc 0x0009bfdc
void RedrawComm(unsigned char noBlit)
{
    if (commCount > 0)
        DisplayComm(commMsg, commCount, 0, kCommTextSize, &rgbWhite, 0, noBlit);
}

EXTERN_C_END
