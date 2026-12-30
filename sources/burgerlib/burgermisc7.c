/* BurgerLib's FastMemSet */

#include <string.h>
#include "burgertypes.h"
#include "burger.h"

extern "C" {

// FUNCTION: EVNOVA 0x00503dd0
void FastMemSet(void *DestPtr, Word Fill, Word32 Length)
{
    memset(DestPtr, Fill, Length);
}

}
