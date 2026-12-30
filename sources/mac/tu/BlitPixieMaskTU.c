#if TARGET_CPU_68K
#include "../spriteworld/blitpixiemask68k.c"
#else
#include "../../lib/blitpixiemask.c"
#include "../../lib/blitpixiepartialmask.c"
#endif
#include "../spriteworld/blitpixiemaskcolor.c"
