
#include <stddef.h>
#include "macport.h"
#include "gametypes.h"
#include "gameutil.h"
#include "burger.h"

// FUNCTION: EVNOVA 0x004ce640
Boolean ResourceRecordExists(uint32_t type, short id)
{
    return FindResourceRecord(type, id) != NULL;
}
