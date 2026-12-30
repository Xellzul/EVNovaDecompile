#if NOVA_VER > 10010 /* 1.0.10 has Rand in Util.o */
#define MAC_FASTRANDOM_ONLY
#include "../../engine/engineutils.c"
#endif
