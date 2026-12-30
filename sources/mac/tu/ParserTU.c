/* the stem Parser belongs to sources/engine/parser.c */
#if NOVA_VER <= 10004
#define SW_LINE1010(n) ((n) - 68)
#elif NOVA_VER <= 10006
#define SW_LINE1010(n) ((n) - 42)
#elif NOVA_VER <= 10008
#define SW_LINE1010(n) ((n) - 7)
#endif
#include "../../engine/parser.c"
