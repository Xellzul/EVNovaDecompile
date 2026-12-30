// COMPILE: -opt level=4,intrinsics,noieeefp -inline auto -align 4 -Cpp_exceptions off -proc pentium4 -lang c++ -bool off -str pool
// COMPILE-WHY: BurgerLib's line
/* BurgerLib's FastMemSet */

#include <string.h>
#include "burgertypes.h"
#include "burger.h"

#ifdef __cplusplus
extern "C" {
#endif

// FUNCTION: EVNOVA 0x00503dd0
void FastMemSet(void *DestPtr, Word Fill, Word32 Length)
{
    memset(DestPtr, Fill, Length);
}

#ifdef __cplusplus
}
#endif
