// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off

#include <stddef.h>

#include "macport.h"
#include "gametypes.h"
#include "gameutil.h"
#include "burger.h"

// FUNCTION: EVNOVA 0x0047b7a0
Boolean ResourceExists(uint32_t type, short id)
{
    return ResourceRecordExists(type, id);
}
