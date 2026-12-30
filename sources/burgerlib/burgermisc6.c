/* BurgerLib InJoystickWin95 */

#include "burgertypes.h"
#include "burger.h"
#include "win32.h"

static JOYINFOEX PrivJoyInfo;
static Word PrivJoyNumber;

extern "C" {

// FUNCTION: EVNOVA 0x00502490
void JoystickDestroy(void)
{
    JoystickPresent = 0;
}

}
