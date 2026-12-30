/* BurgerLib OCWin95Code */

#include "burgertypes.h"
#include "burger.h"
#include "win32.h"

extern "C" {

Word OSCursorLastCursor;                         /* 0x00870dc8 */

// FUNCTION: EVNOVA 0x004f1a20
void OSCursorShow(void)
{
    if (OSCursorVisibleFlag == 0) {
        OSCursorVisibleFlag = 1;
        while (ShowCursor(1) < 0)
            ;
    }
}

// FUNCTION: EVNOVA 0x004f1a50
void OSCursorHide(void)
{
    if (OSCursorVisibleFlag != 0) {
        OSCursorVisibleFlag = 0;
        while (ShowCursor(0) >= 0)
            ;
    }
}

// FUNCTION: EVNOVA 0x004f1a80
void OSCursorReset(void)
{
    HCURSOR cursor;

    if (OSCursorLastCursor != IDC_ARROW) {
        cursor = LoadCursorA(Burger::Win32::m_pInstance, MAKEINTRESOURCEA(IDC_ARROW));
        if (cursor != 0 || (cursor = LoadCursorA(0, MAKEINTRESOURCEA(IDC_ARROW))) != 0) {
            OSCursorLastCursor = IDC_ARROW;
            SetCursor(cursor);
        }
    }
    OSCursorVisibleFlag = 1;
    while (ShowCursor(1) < 0)
        ;
}

}
