// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0
/* the debug-mode keys and NCB prompts, signed NumToString, the hyperspace flash colour */
#ifdef CEFIX

#include "macport.h"
#include "gametypes.h"
#include "shipobj.h"
#include "dialogs.h"
#include "game.h"
#include "sound.h"
#include "player.h"
#include "render.h"
#include "burger.h"
#include "cefix.h"

#define kScanNCBTest        0x0a                /* the 9 key */
#define kScanNCBSet         0x0b                /* the 0 key */
#define kNCBExpressionMax   64

/* F21: Alt+Home turns debug mode on. Then Alt+9 evaluates a mission bit test expression and Alt+0 carries
   out a set expression. Last comes the check for scanCode, which was here in 1.0.10. */
unsigned char CE_CheckDebugKeys(short scanCode)
{
    unsigned char len;

    if (!cheatsActive && AltKeyQuick()
            && QuickKeyCheck(SC_HOME)) {
        PlaySound(beepSnd[kBeepSelect], 1, gSoundVolume, gSoundVolume);
        cheatsActive = 1;
    } else if (cheatsActive && AltKeyQuick()) {
        if (QuickKeyCheck(kScanNCBTest)) {
            if (EVTextInputDialog("\pEvaluate NCB Test Expression:", "\p", kNCBExpressionMax)
                    && (len = textInputString[0]) != 0) {
                textInputString[len + 1] = '\0';
                EVNoteAlert(EvalMissionBitTestString((char *)textInputString + 1)
                            ? "\pTrue" : "\pFalse");
            }
        } else if (QuickKeyCheck(kScanNCBSet)) {
            if (EVTextInputDialog("\pExecute NCB Set Expression:", "\p", kNCBExpressionMax)
                    && (len = textInputString[0]) != 0) {
                textInputString[len + 1] = '\0';
                EvalMissionBitSetString((char *)textInputString + 1);
            }
        }
    }
    return QuickKeyCheck(scanCode);
}

/* F21: a negative number has its minus sign; debug mode shows some */
char *CE_NumberToAscii(char *dst, int32_t value, uint32_t flags)
{
    if (value < 0) {
        *dst++ = '-';
        value = -value;
    }
    return ToAscii(dst, value, flags);
}

/* F22: the flash of a jump, a hypergate or a wormhole is black when "Hyperspace Effects" is off */
void CE_SetFlashColor(const RGBColor *color)
{
    /* CE bug: a crash without a current port; in play there always is one */
    CurrentGrafPort->foreColor = settings.noHyperGamma != 0 ? *blackColor : *color;
}

#endif
