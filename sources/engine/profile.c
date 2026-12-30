// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* a small profiler: time and passes for each of 64 named slots */
#include <stdio.h>
#include <string.h>

#include "game.h"
#include "burger.h"

#define kProfileSlots 64

#if TARGET_OS_MAC
NOVA_STATIC UnsignedWide lastMicroseconds[kProfileSlots];
#elif NOVA_VER <= 10006
static uint32_t lastMicroseconds[kProfileSlots];
#else
static unsigned long long lastMicroseconds[kProfileSlots];
#endif
NOVA_STATIC uint32_t iterations[kProfileSlots];
NOVA_STATIC uint32_t totalMilliseconds[kProfileSlots];
NOVA_STATIC char name[kProfileSlots][32];
NOVA_STATIC ProfileInt dependency[kProfileSlots];         /* -1 = none */
NOVA_STATIC ProfileInt lastEntered;
NOVA_STATIC Boolean done[kProfileSlots];                  /* already in the report */

EXTERN_C_BEGIN

// FUNCTION: EVNOVA 0x0046fa30
// MAC: _print_dependents i386 0x000a4e86 ppc 0x000b0b80
#if !TARGET_OS_MAC
void print_dependents(FILE *f, ProfileInt slot, ProfileInt depth)
#include "../engine/printdependents.inc"
#endif

// FUNCTION: EVNOVA 0x0046fbf0
// MAC: _MyProfileInit i386 0x000a514f ppc 0x000b0eb8
void MyProfileInit(void)
{
    ProfileInt i;

    for (i = 0; i < kProfileSlots; i++)
        strcpy(name[i], "");
    MyProfileReset();
}

// FUNCTION: EVNOVA 0x0046fc10
// MAC: _MyProfileReset i386 0x000a4d23 ppc 0x000b0988
void MyProfileReset(void)
{
    ProfileInt i;

    for (i = 0; i < kProfileSlots; i++) {
#if TARGET_OS_MAC
        lastMicroseconds[i].hi = 0;
        lastMicroseconds[i].lo = 0;
#else
        lastMicroseconds[i] = 0;
#endif
        totalMilliseconds[i] = 0;
        dependency[i] = -1;
        iterations[i] = 0;
    }
    lastEntered = -1;
}

// FUNCTION: EVNOVA 0x0046fde0
// MAC: _MyProfileSetName i386 0x000a4d8a ppc 0x000b09f0
void MyProfileSetName(ProfileInt slot, const char *slotName)
{
    if (slot < 0 || slot >= kProfileSlots)
        return;
    strncpy(name[slot], slotName, 31);
}

// FUNCTION: EVNOVA 0x0046fe20
// MAC: _MyProfileEnter i386 0x000a4dbd ppc 0x000b0a14
void MyProfileEnter(ProfileInt slot)
{
    if (slot < 0 || slot >= kProfileSlots)
        return;
#if TARGET_OS_MAC
    Microseconds(&lastMicroseconds[slot]);
#elif NOVA_VER <= 10006
    lastMicroseconds[slot] = ReadTickMicroseconds();
#else
    lastMicroseconds[slot] = TimerGetMicroseconds();
#endif
    if (lastEntered != -1 && dependency[slot] == -1)
        dependency[slot] = lastEntered;
    lastEntered = slot;
}

// FUNCTION: EVNOVA 0x0046fe80
// MAC: _MyProfileExit i386 0x000a4e11 ppc 0x000b0a94
void MyProfileExit(ProfileInt slot)
{
#if TARGET_OS_MAC
    UnsignedWide now;
    uint32_t elapsed;
#elif NOVA_VER <= 10006
    uint32_t now;
#else
    unsigned long long now;
#endif

    if (slot < 0 || slot >= kProfileSlots)
        return;
#if TARGET_OS_MAC
    Microseconds(&now);
    if (now.hi > lastMicroseconds[slot].hi)
        elapsed = (0xffffffff - (lastMicroseconds[slot].lo - now.lo)) / 1000;
    else
        elapsed = (now.lo - lastMicroseconds[slot].lo) / 1000;
    totalMilliseconds[slot] += elapsed;
#else
#if NOVA_VER <= 10006
    now = ReadTickMicroseconds();
#else
    now = TimerGetMicroseconds();
#endif
    totalMilliseconds[slot] += (now - lastMicroseconds[slot]) / 1000;
#endif
    iterations[slot]++;
    if (lastEntered == slot) {
        if (dependency[slot] != -1)
            lastEntered = dependency[slot];
        else
            lastEntered = -1;
    }
}

#if TARGET_OS_MAC
void print_dependents(FILE *f, ProfileInt slot, ProfileInt depth)
#include "../engine/printdependents.inc"
#endif

// FUNCTION: EVNOVA 0x0046ff00
// MAC: _MyProfileDump i386 0x000a5088 ppc 0x000b0dc0
void MyProfileDump(const char *path)
{
    FILE *f;
    ProfileInt i;

    f = fopen(path, "r");
    if (f == 0)
        return;
    fclose(f);
    f = fopen(path, "w");
    if (f != 0) {
        fprintf(f, "Profile report:\n\n");
        for (i = 0; i < kProfileSlots; i++)
            done[i] = 0;
        for (i = 0; i < kProfileSlots; i++) {
            if (iterations[i] != 0 && done[i] == 0)
                print_dependents(f, i, 0);
        }
        fclose(f);
    }
}

EXTERN_C_END
