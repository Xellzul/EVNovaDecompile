/* critical sections and atomic words; the mask functions return the bit's previous value */

#include "burgertypes.h"
#include "burger.h"
#include "aterrors.h"
#include "win32.h"
#include "atplatform.h"

#define kWordAlignMask 3

ULong gWinCriticalThreadId;                              /* 0x008705d0 owning thread */
static ULong gAtomicCount;                               /* 0x0086b6b8 lock depth */

// FUNCTION: EVNOVA 0x00505f03
void AtomicEnterCritical(void *token)
{
    int32_t *state;
    int32_t err;

    state = token;
    err = 0;
    ASSERT(token != 0);
    ASSERT_STATE(gPlatformOpen);
    if (gWinCriticalThreadId != GetCurrentThreadId()) {
        EnterCriticalSection(&gWinCritical);
        gWinCriticalThreadId = GetCurrentThreadId();
    }
    gAtomicCount++;
}

// FUNCTION: EVNOVA 0x00505f36
void AtomicLeaveCritical(void *token)
{
    int32_t *state;
    int32_t err;

    state = token;
    err = 0;
    ASSERT(token != 0);

    ASSERT_STATE(gAtomicCount != 0);
    if (--gAtomicCount == 0) {
        ASSERT_STATE(gWinCriticalThreadId == GetCurrentThreadId());
        gWinCriticalThreadId = 0;
        LeaveCriticalSection(&gWinCritical);
    }
}

// FUNCTION: EVNOVA 0x00505f66
int32_t AtomicIncrement(int32_t *value, int32_t delta)
{
    int32_t old;
    int32_t err;
    int32_t state[4];

    err = 0;
    old = 0;
    ASSERT(value != 0);

    TRACE_IF_TEXT(((ULong)value & kWordAlignMask) != 0, kATErrBadParameter,
                  "Atomic value is not longword aligned, using fallback logic");
    if (gPlatExchgAddPointer != 0 && ((ULong)value & kWordAlignMask) == 0) {
        old = gPlatExchgAddPointer(value, delta);
    } else {
        AtomicEnterCritical(state);
        old = *value;
        *value += delta;
        AtomicLeaveCritical(state);
    }
    return old;
}

// FUNCTION: EVNOVA 0x00505fc2
unsigned char AtomicMaskApply(ULong *word, ULong bit)
{
    int32_t err;
    unsigned char result;
    int32_t state[4];
    ULong old;
    ULong next;

    err = 0;
    result = 1;
    ASSERT(word != 0);
    ASSERT(bit < 32);

    ASSERT_TEXT(((ULong)word & kWordAlignMask) == 0, kATErrBadParameter,
                "Atomic bitfield is not longword aligned, using fallback logic");
    if (gPlatCmpExchgProcPtr != 0 && ((ULong)word & kWordAlignMask) == 0) {
        do {
            next = (old = *word) | (1 << bit);
            next = gPlatCmpExchgProcPtr(word, next, old);
        } while (next != old);
        result = (old & (1 << bit)) ? true : false;
    } else if ((*word & (1 << bit)) == 0) {
        AtomicEnterCritical(state);
        result = (*word & (1 << bit)) ? true : false;
        *word |= 1 << bit;
        AtomicLeaveCritical(state);
    }
    return result;
}

// FUNCTION: EVNOVA 0x00506046
unsigned char AtomicMaskClear(ULong *word, ULong bit)
{
    int32_t err;
    unsigned char result;
    int32_t state[4];
    ULong old;
    ULong next;

    err = 0;
    result = 0;
    ASSERT(word != 0);
    ASSERT(bit < 32);

    ASSERT_TEXT(((ULong)word & kWordAlignMask) == 0, kATErrBadParameter,
                "Atomic bitfield is not longword aligned, using fallback logic");
    if (gPlatCmpExchgProcPtr != 0 && ((ULong)word & kWordAlignMask) == 0) {
        do {
            next = (old = *word) & ~(1 << bit);
            next = gPlatCmpExchgProcPtr(word, next, old);
        } while (next != old);
        result = (old & (1 << bit)) ? true : false;
    } else if ((*word & (1 << bit)) != 0) {
        AtomicEnterCritical(state);
        result = (*word & (1 << bit)) ? true : false;
        *word &= ~(1 << bit);
        AtomicLeaveCritical(state);
    }
    return result;
}

// FUNCTION: EVNOVA 0x005060d0
unsigned char AtomicMaskTest(ULong *word, ULong bit)
{
    int32_t err;
    unsigned char result;

    err = 0;
    result = 0;
    ASSERT(word != 0);
    ASSERT(bit < 32);
    result = (*word & (1 << bit)) ? true : false;
    return result;
}

// FUNCTION: EVNOVA 0x005060f4
unsigned char _AtomicCheckCritical(void)
{
    int32_t err;
    unsigned char result;
    ULong id;

    err = 0;
    result = 0;
    id = 0;
    if (gWinCriticalThreadId == GetCurrentThreadId())
        result = 1;
    return result;
}

// FUNCTION: EVNOVA 0x00506113
void _AtomicResetCritical(void)
{
    gAtomicCount = 0;
}
