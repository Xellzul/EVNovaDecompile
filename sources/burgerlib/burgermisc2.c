/* BurgerLib OCOSCursorManager */

#include "burger.h"

extern "C" {

unsigned char OSCursorVisibleFlag = 1;           /* 0x00577a34 */

/* 1 when the cursor is shown */
// FUNCTION: EVNOVA 0x004f1ca0
unsigned int OSCursorIsVisible(void)
{
    return OSCursorVisibleFlag;
}

}
