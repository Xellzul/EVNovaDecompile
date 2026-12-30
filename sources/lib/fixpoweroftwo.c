// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* holds the level of a blend below 32 */
#include "macport.h"
#include "shipobj.h"

EXTERN_C_BEGIN

// FUNCTION: EVNOVA 0x004736a0
// MAC: _fix_power_of_two i386 0x000c17d3 ppc 0x000cd830
uint32_t fix_power_of_two(uint32_t level)
{
    if (level >= 32)
        return 31;

    return level;
}

EXTERN_C_END
