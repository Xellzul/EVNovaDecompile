/* holds the level of a blend below 32 */
#include "macport.h"
#include "shipobj.h"

// FUNCTION: EVNOVA 0x004736a0
uint32_t fix_power_of_two(uint32_t level)
{
    if (level >= 32)
        return 31;

    return level;
}
