#pragma optimization_level 4
#define SW_DEFINES_FLOATINGRECT8
#if TARGET_CPU_68K
#include "../spriteworld/blitpixierect68k.c"
#else
#include "../../lib/blitpixierect.c"
#endif
#include "../../lib/blitpixiefloatingrect.c"
#include "../../lib/blitpixiefloatingrect8.c"
