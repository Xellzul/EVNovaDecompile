// COMPILE: -opt level=4,intrinsics,noieeefp -inline auto -align 4 -Cpp_exceptions off -proc pentium4 -lang c++ -bool off -str pool
// COMPILE-WHY: BurgerLib's line
/* BurgerLib MMMemoryGeneric's cleared allocators */

#include <stdio.h>
#include <stdlib.h>
#include "burgertypes.h"
#include "burger.h"
#include "burgerplat.h"
#include "win32.h"

#ifdef __cplusplus
extern "C" {
#endif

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

#if NOVA_VER <= 10006
/* AllocAHandle2 that notes who asked */
extern void DebugAddSourceLine(void **MemHandle, const char *Source, Word32 Line, Word IsPointer);
extern void DebugXMessage(const char *String, ...);

void **DebugAllocAHandle2(Word32 MemSize, Word Flag, const char *Source, Word32 LineNum)
{
    void **h;

    if (MemSize) {
        h = AllocAHandle2(MemSize, Flag);
        if (h) {
            DebugAddSourceLine(h, Source, LineNum, 0);
            return h;
        }
        DebugXMessage("Memory allocation failed for %lu bytes in %s, line %u\n", MemSize, Source,
                      LineNum);
    }
    return 0;
}
#endif

#ifdef __cplusplus
}
#endif
