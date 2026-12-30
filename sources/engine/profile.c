/* a small profiler: time and passes for each of 64 named slots */
#include <stdio.h>
#include <string.h>

#include "game.h"
#include "burger.h"

#define kProfileSlots 64

static unsigned long long lastMicroseconds[kProfileSlots];
uint32_t iterations[kProfileSlots];
uint32_t totalMilliseconds[kProfileSlots];
char name[kProfileSlots][32];
short dependency[kProfileSlots];  /* -1 = none */
short lastEntered;
Boolean done[kProfileSlots];      /* already in the report */

// FUNCTION: EVNOVA 0x0046fa30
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

// FUNCTION: EVNOVA 0x0046fbf0
void MyProfileInit(void)
{
    short i;

    for (i = 0; i < kProfileSlots; i++)
        strcpy(name[i], "");
    MyProfileReset();
}

// FUNCTION: EVNOVA 0x0046fc10
void MyProfileReset(void)
{
    short i;

    for (i = 0; i < kProfileSlots; i++) {
        lastMicroseconds[i] = 0;
        totalMilliseconds[i] = 0;
        dependency[i] = -1;
        iterations[i] = 0;
    }
    lastEntered = -1;
}

// FUNCTION: EVNOVA 0x0046fde0
void MyProfileSetName(short slot, const char *slotName)
{
    if (slot < 0 || slot >= kProfileSlots)
        return;
    strncpy(name[slot], slotName, 31);
}

// FUNCTION: EVNOVA 0x0046fe20
void MyProfileEnter(short slot)
{
    if (slot < 0 || slot >= kProfileSlots)
        return;
    lastMicroseconds[slot] = TimerGetMicroseconds();
    if (lastEntered != -1 && dependency[slot] == -1)
        dependency[slot] = lastEntered;
    lastEntered = slot;
}

// FUNCTION: EVNOVA 0x0046fe80
void MyProfileExit(short slot)
{
    unsigned long long now;

    if (slot < 0 || slot >= kProfileSlots)
        return;
    now = TimerGetMicroseconds();
    totalMilliseconds[slot] += (now - lastMicroseconds[slot]) / 1000;
    iterations[slot]++;
    if (lastEntered == slot) {
        if (dependency[slot] != -1)
            lastEntered = dependency[slot];
        else
            lastEntered = -1;
    }
}

// FUNCTION: EVNOVA 0x0046ff00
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
