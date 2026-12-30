// COMPILE: -opt level=4,intrinsics,noieeefp -inline auto -align 4 -Cpp_exceptions off -proc pentium4 -lang c++ -bool off -str pool
// COMPILE-WHY: BurgerLib's line
/* BurgerLib InJoystickWin95 */

#include "burgertypes.h"
#include "burger.h"
#include "win32.h"

static JOYINFOEX PrivJoyInfo;
static Word PrivJoyNumber;

#ifdef __cplusplus
extern "C" {
#endif

// FUNCTION: EVNOVA 0x00502490
void JoystickDestroy(void)
{
    JoystickPresent = 0;
}

#ifdef __cplusplus
}
#endif
