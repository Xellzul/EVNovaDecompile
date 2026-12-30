#pragma optimization_level 4
#define SW_FILE "BlitPixieRLE.c"
#if TARGET_CPU_68K
#include "../spriteworld/blitpixierle68k.c"
#else
#include "../../lib/blitpixierle.c"
#include "../../lib/blitpixierleclipped.c"
#endif
