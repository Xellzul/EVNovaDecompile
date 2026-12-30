#if NOVA_VER <= 10010 /* Rand is in Util.o here */
#if TARGET_OS_MAC && NOVA_VER <= 10008
#define SW_LINE1010(n) ((n) - 19)
#else
#define SW_LINE1010(n) ((n) - 18)
#endif
#else
#define MAC_NO_FASTRANDOM
#endif
#include "../../engine/gameutils.c"
#include "../../engine/nexttarget.c"
#include "../../engine/prevtarget.c"
#include "../../engine/drawtext.c"
#include "../../engine/sprites.c"
#include "../../engine/engineutils.c"
