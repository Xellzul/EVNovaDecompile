// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off

#include "macport.h"
#include "game.h"
#include "sound.h"
#include "player.h"
#include "render.h"
#include "burger.h"
#include "gameutil.h"

/* one of the license scramble's helpers, called by InitEVNova */
// FUNCTION: EVNOVA 0x004ab970
short ScrambleRand(void)
{
    return Rand(0);
}
