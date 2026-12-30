/* BurgerLib MMMemoryGeneric's cleared allocators */

#include <stdio.h>
#include <stdlib.h>
#include "burgertypes.h"
#include "burger.h"
#include "burgerplat.h"
#include "win32.h"

extern "C" {

// FUNCTION: EVNOVA 0x004f2970
void **AllocAHandleClear(ULong MemSize)
{
    void **h;

    h = AllocAHandle2(MemSize, 0);
    if (h != 0)
        FastMemSet(*h, 0, MemSize);
    return h;
}

// FUNCTION: EVNOVA 0x004f29c0
void *AllocAPointerClear(uint32_t MemSize)
{
    void *mem;

    mem = AllocAPointer(MemSize);
    if (mem != 0)
        FastMemSet(mem, 0, MemSize);
    return mem;
}

}
