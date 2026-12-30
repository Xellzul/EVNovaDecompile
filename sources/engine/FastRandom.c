/* the random numbers */
#include "game.h"
#include "gameutil.h"
#include "space.h"
#include "dialogs.h"
#include "stellar.h"

unsigned long randomSeed;

#define kRandMultiplier 16807

/* the generator is written after 68000 code: this is its SWAP */
#define SwapHalves(x) (((x) << 16) + ((x) >> 16))

/* Park and Miller's generator in 16-bit halves, like the Mac's Random() */
// i386 0x000a4c76 ppc 0x000b08b4
short Rand(short range)
{
    unsigned long lo;
    unsigned long temp;
    unsigned long hi;
    unsigned long seed;
    short result;
    unsigned long secs;

    if (range == 0) {
        GetDateTime(&secs);
        result = randomSeed = secs + TickCount();
    } else {
        seed = randomSeed;
        lo = kRandMultiplier;
        hi = lo;
        lo *= seed & 0xffff;
        temp = lo;
        temp >>= 16;
        hi *= seed >> 16;
        hi += temp;
        temp = hi;
        temp += temp;
        temp >>= 16;
        lo &= 0xffff;
        lo -= 0x7fffffff;
        hi &= 0x7fff;
        hi = SwapHalves(hi);
        hi += temp;
        lo += hi;
        randomSeed = lo;
        if ((lo & 0xffff) == 0x8000)
            lo &= 0xffff0000;
        temp = range;
        temp *= lo & 0xffff;
        temp >>= 16;
        result = temp;
    }
    return result;
}

// i386 0x000a4d08 ppc 0x000b0968
void SetRandSeed(unsigned long seed)
{
    randomSeed = seed;
}

// i386 0x000a4d17 ppc 0x000b0978
unsigned long GetRandSeed(void)
{
    return randomSeed;
}
