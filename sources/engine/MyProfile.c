/* a small profiler: time and passes for each of 64 named slots */
#include "game.h"

#define kProfileSlots 64

UnsignedWide lastMicroseconds[kProfileSlots];
unsigned long iterations[kProfileSlots];
unsigned long totalMilliseconds[kProfileSlots];
char name[kProfileSlots][32];
short dependency[kProfileSlots];         /* -1 = none */
short lastEntered;
Boolean done[kProfileSlots];                  /* already in the report */

// i386 0x000a514f ppc 0x000b0eb8
void MyProfileInit(void)
{
    short i;

    for (i = 0; i < kProfileSlots; i++)
        strcpy(name[i], "");
    MyProfileReset();
}

// i386 0x000a4d23 ppc 0x000b0988
void MyProfileReset(void)
{
    short i;

    for (i = 0; i < kProfileSlots; i++) {
        lastMicroseconds[i].hi = 0;
        lastMicroseconds[i].lo = 0;
        totalMilliseconds[i] = 0;
        dependency[i] = -1;
        iterations[i] = 0;
    }
    lastEntered = -1;
}

// i386 0x000a4d8a ppc 0x000b09f0
void MyProfileSetName(short slot, const char *slotName)
{
    if (slot < 0 || slot >= kProfileSlots)
        return;
    strncpy(name[slot], slotName, 31);
}

// i386 0x000a4dbd ppc 0x000b0a14
void MyProfileEnter(short slot)
{
    if (slot < 0 || slot >= kProfileSlots)
        return;
    Microseconds(&lastMicroseconds[slot]);
    if (lastEntered != -1 && dependency[slot] == -1)
        dependency[slot] = lastEntered;
    lastEntered = slot;
}

// i386 0x000a4e11 ppc 0x000b0a94
void MyProfileExit(short slot)
{
    UnsignedWide now;
    unsigned long elapsed;

    if (slot < 0 || slot >= kProfileSlots)
        return;
    Microseconds(&now);
    if (now.hi > lastMicroseconds[slot].hi)
        elapsed = (0xffffffff - (lastMicroseconds[slot].lo - now.lo)) / 1000;
    else
        elapsed = (now.lo - lastMicroseconds[slot].lo) / 1000;
    totalMilliseconds[slot] += elapsed;
    iterations[slot]++;
    if (lastEntered == slot) {
        if (dependency[slot] != -1)
            lastEntered = dependency[slot];
        else
            lastEntered = -1;
    }
}

// i386 0x000a4e86 ppc 0x000b0b80
void print_dependents(FILE *f, short slot, short depth)
{
    short i;

    for (i = 0; i < depth * 2; i++)
        fprintf(f, " ");
    fprintf(f, "%s:", name[slot]);
    for (i = strlen(name[slot]) + depth * 2; i < 32; i++)
        fprintf(f, " ");
    fprintf(f, " %8i iterations  %8i ms  %8.1f ms average",
            iterations[slot], totalMilliseconds[slot],
            totalMilliseconds[slot] / (float)iterations[slot]);
    if (dependency[slot] != -1) {
        for (i = 0; i < (depth + 1) * 2; i++)
            fprintf(f, " ");
        fprintf(f, "(%.1f%%)",
                totalMilliseconds[slot] * 100.0 / (float)totalMilliseconds[dependency[slot]]);
    }
    fprintf(f, "\n");
    done[slot] = 1;
    for (i = 0; i < kProfileSlots; i++) {
        if (done[i] == 0 && dependency[i] == slot)
            print_dependents(f, i, depth + 1);
    }
}

// i386 0x000a5088 ppc 0x000b0dc0
void MyProfileDump(const char *path)
{
    FILE *f;
    short i;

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
