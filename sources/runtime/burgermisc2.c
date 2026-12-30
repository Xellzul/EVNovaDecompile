// COMPILE: -opt level=4,intrinsics,noieeefp -inline auto -align 4 -Cpp_exceptions off -proc pentium4 -lang c++ -bool off -str pool
// COMPILE-WHY: BurgerLib's line
/* BurgerLib OCOSCursorManager */

#include "burgertypes.h"
#include "burger.h"

#ifdef __cplusplus
extern "C" {
#endif

unsigned char OSCursorVisibleFlag = 1;           /* 0x00577a34 */

/* 1 when the cursor is shown */
// FUNCTION: EVNOVA 0x004f1ca0
unsigned int OSCursorIsVisible(void)
{
    return OSCursorVisibleFlag;
}

#ifdef __cplusplus
}
#endif
