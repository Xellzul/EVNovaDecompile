#define SW_FILE "SpriteFrame.c"
#if TARGET_OS_MAC && NOVA_VER <= 10010
// COMPILE-WHY: level 4: six of 1.0.10's bodies fold the second extension of a short
#pragma optimization_level 4
#endif
#if NOVA_VER <= 10009
#define SW_LINE1010(n) ((n) < 100 ? (n) : (n) < 230 ? (n) - 11 : (n) < 440 ? (n) - 14 : (n) < 840 ? (n) - 16 \
                        : (n) < 1100 ? (n) - 22 : (n) < 1430 ? (n) - 29 : (n) - 32)
#else
#define SW_LINE1010(n) ((n) < 100 ? (n) : (n) < 230 ? (n) - 7 : (n) < 440 ? (n) - 10 : (n) < 840 ? (n) - 12 \
                        : (n) < 1100 ? (n) - 18 : (n) < 1430 ? (n) - 25 : (n) - 28)
#endif
#include "../../lib/spriteframe.c"
