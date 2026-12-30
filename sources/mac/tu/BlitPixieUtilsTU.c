#pragma optimization_level 4
#include "../spriteworld/blitpixieutils.c"
#if TARGET_CPU_68K
#include "../spriteworld/blitpixieutils68k.c"
#else
#include "../../lib/blitpixiememcopy.c"
#include "../../lib/blitpixiememset.c"
#endif
#include "../spriteworld/blitpixiedrawtranslucentcolor.c"
