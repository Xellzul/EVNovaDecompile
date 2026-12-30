// WIN106 ORDER: DisposeClonedSprite before Bye
#if NOVA_VER <= 10000
#define SW_LINE1010(n) ((n) < 600 ? (n) - 265 : (n) < 1500 ? (n) - 296 : (n) - 311)
#elif NOVA_VER <= 10001
#define SW_LINE1010(n) ((n) < 600 ? (n) - 258 : (n) < 1500 ? (n) - 298 : (n) - 290)
#elif NOVA_VER <= 10002
#define SW_LINE1010(n) ((n) < 600 ? (n) - 259 : (n) < 1500 ? (n) - 299 : (n) - 296)
#elif NOVA_VER <= 10004
#define SW_LINE1010(n) ((n) < 600 ? (n) - 260 : (n) < 1500 ? (n) - 300 : (n) - 297)
#elif TARGET_OS_MAC && NOVA_VER <= 10008
#define SW_LINE1010(n) ((n) < 600 ? (n) - 260 : (n) < 1500 ? (n) - 300 : (n) - 299)
#else
#define SW_LINE1010(n) ((n) < 600 ? (n) - 260 : (n) < 1500 ? (n) - 300 : (n) - 296)
#endif
#include "../../engine/setup.c"
