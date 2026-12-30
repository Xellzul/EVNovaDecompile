// COMPILE: -opt level=2,intrinsics,space -enum min -align 8 -Cpp_exceptions off
// COMPILER: mwccsym2 2.4.7 build 335 + MSL 2001
// COMPILE-WHY: AmbrosiaTools' line
/* critical sections and atomic words; the mask functions return the bit's previous value */

#include "burgertypes.h"
#include "burger.h"
#if TARGET_OS_MAC
#if TARGET_API_MAC_CARBON
#include <Multiprocessing.h>
#endif
#include "../mac/at/atplatmac.h"
#else
#include "aterrors.h"
#include "win32.h"
#endif
#include "atplatform.h"

#define kWordAlignMask 3

#if TARGET_CPU_68K
unsigned short DisableInterrupts(void) = { 0x40c0, 0x007c, 0x0700 };    /* move sr,d0; ori #$700,sr */
#pragma parameter RestoreInterrupts(__D0)
void RestoreInterrupts(unsigned short status) = 0x46c0;                 /* move d0,sr */

static int32_t AtomicValueSwap(int32_t *word : __A0, int32_t compare : __D1, int32_t value : __D0) : __D0;
static int32_t _AtomicIncrement68K(int32_t *word : __A0, int32_t delta : __D0) : __D0;
static unsigned char _AtomicMaskApply68K(ULong *word : __A0, ULong bit : __D0) : __D0;
static unsigned char _AtomicMaskClear68K(ULong *word : __A0, ULong bit : __D0) : __D0;
#elif TARGET_OS_MAC
#define kProcDisable     0x32
#define kProcEnable      0x1802

static int32_t AtomicValueSwap(int32_t *word, int32_t compare, int32_t value);
static int32_t _AtomicIncrementPPC(int32_t *word, int32_t delta);
static unsigned char _AtomicMaskApplyPPC(ULong *word, ULong bit);
static unsigned char _AtomicMaskClearPPC(ULong *word, ULong bit);
#if TARGET_API_MAC_CARBON && NOVA_VER <= 10006
static void _MachAtomicSection(unsigned char suspend);
#endif
#else
#if NOVA_VER > 10006
ULong gWinCriticalThreadId;                              /* 0x008705d0 owning thread */
#endif
#endif
static ULong gAtomicCount;                               /* 0x0086b6b8 lock depth */

// FUNCTION: EVNOVA 0x00505f03
#line 32
AT_FUNC void AtomicEnterCritical(void *token)
{
    int32_t *state;
    int32_t err;

    state = token;
    err = 0;
    ASSERT(token != 0);
#line 43
    ASSERT_STATE(gPlatformOpen);
#if TARGET_CPU_68K
    if (gAtomicCount == 0)
        *state = DisableInterrupts();
#elif TARGET_OS_MAC
    if (gAtomicCount == 0) {
        int32_t code[3] = { 0x40c0007c, 0x07004e75, 0 }; /* move sr,d0; ori #$700,sr; rts */
        ULong info = kProcDisable;

#if TARGET_API_MAC_CARBON
        if (SystemMacOSXOrLater()) {
#line 61
            TRACE_ERR(MyEnterCriticalRegion(gMPCritical, kDurationForever));
#if NOVA_VER <= 10006
            _MachAtomicSection(1);
#endif
        } else
            *state = gCallUniversalProc((UniversalProcPtr)code, info);
#else
        *state = CallUniversalProc((UniversalProcPtr)code, info);
#endif
    }
#elif NOVA_VER <= 10006
    if (gAtomicCount == 0)
        EnterCriticalSection(&gWinCritical);
#else
    if (gWinCriticalThreadId != GetCurrentThreadId()) {
        EnterCriticalSection(&gWinCritical);
        gWinCriticalThreadId = GetCurrentThreadId();
    }
#endif
    gAtomicCount++;
}

// FUNCTION: EVNOVA 0x00505f36
#line 125
AT_FUNC void AtomicLeaveCritical(void *token)
{
    int32_t *state;
    int32_t err;

    state = token;
    err = 0;
    ASSERT(token != 0);


    ASSERT_STATE(gAtomicCount != 0);
    if (--gAtomicCount == 0) {
#if TARGET_CPU_68K
        RestoreInterrupts(*state);
#elif TARGET_OS_MAC
        unsigned short code[3] = { 0x46c0, 0x4e75, 0 }; /* move d0,sr; rts */
        ULong info = kProcEnable;

#if TARGET_API_MAC_CARBON
        if (SystemMacOSXOrLater()) {
#if NOVA_VER <= 10006
            _MachAtomicSection(0);
#endif
#line 157
            TRACE_ERR(MyExitCriticalRegion(gMPCritical));
        } else
            gCallUniversalProc((UniversalProcPtr)code, info, *state);
#else
        CallUniversalProc((UniversalProcPtr)code, info, *state);
#endif
#else
#if NOVA_VER > 10006
        ASSERT_STATE(gWinCriticalThreadId == GetCurrentThreadId());
        gWinCriticalThreadId = 0;
#endif
        LeaveCriticalSection(&gWinCritical);
#endif
    }
}

#if TARGET_OS_MAC
AT_FUNC int32_t AtomicValueSwapSafe(int32_t *word, int32_t compare, int32_t value)
{
    int32_t old;
#if TARGET_CPU_68K

    old = AtomicValueSwap(word, compare, value);
#else
    int32_t state[4];

    if (((ULong)word & kWordAlignMask) == 0) {
        SLDisable();
        old = AtomicValueSwap(word, compare, value);
        SLEnable();
    } else {
        AtomicEnterCritical(state);
        old = *word;
        *word = value; /* BUG: whatever the old value is, `compare' or not */
        AtomicLeaveCritical(state);
    }
#endif
    return old;
}
#endif

// FUNCTION: EVNOVA 0x00505f66
#line 306
AT_FUNC int32_t AtomicIncrement(int32_t *value, int32_t delta)
{
    int32_t old;
    int32_t err;
    int32_t state[4];

    err = 0;
    old = 0;
    ASSERT(value != 0);


    TRACE_IF_TEXT(((ULong)value & kWordAlignMask) != 0, kATErrBadParameter,
                  "Atomic value is not longword aligned, using fallback logic");
#if TARGET_CPU_68K
    old = _AtomicIncrement68K(value, delta);
#else
#if TARGET_OS_MAC
    if (((ULong)value & kWordAlignMask) == 0) {
        SLDisable();
        old = _AtomicIncrementPPC(value, delta);
        SLEnable();
#else
    if (gPlatExchgAddPointer != 0 && ((ULong)value & kWordAlignMask) == 0) {
        old = gPlatExchgAddPointer(value, delta);
#endif
    } else {
        AtomicEnterCritical(state);
        old = *value;
        *value += delta;
        AtomicLeaveCritical(state);
    }
#endif
    return old;
}

// FUNCTION: EVNOVA 0x00505fc2
#line 355
AT_FUNC unsigned char AtomicMaskApply(ULong *word, ULong bit)
{
    int32_t err;
    unsigned char result;
    int32_t state[4];
#if !TARGET_OS_MAC
    ULong old;
    ULong next;
#endif

    err = 0;
    result = 1;
    ASSERT(word != 0);
    ASSERT(bit < 32);


    ASSERT_TEXT(((ULong)word & kWordAlignMask) == 0, kATErrBadParameter,
                "Atomic bitfield is not longword aligned, using fallback logic");
#if TARGET_CPU_68K
    result = _AtomicMaskApply68K(word, bit);
#else
#if TARGET_OS_MAC
    if (((ULong)word & kWordAlignMask) == 0) {
        SLDisable();
        result = _AtomicMaskApplyPPC(word, bit);
        SLEnable();
#else
    if (gPlatCmpExchgProcPtr != 0 && ((ULong)word & kWordAlignMask) == 0) {
        do {
            next = (old = *word) | (1 << bit);
            next = gPlatCmpExchgProcPtr(word, next, old);
        } while (next != old);
        result = (old & (1 << bit)) ? true : false;
#endif
    } else if ((*word & (1 << bit)) == 0) {
        AtomicEnterCritical(state);
        result = (*word & (1 << bit)) ? true : false;
        *word |= 1 << bit;
        AtomicLeaveCritical(state);
    }
#endif
    return result;
}

// FUNCTION: EVNOVA 0x00506046
#line 417
AT_FUNC unsigned char AtomicMaskClear(ULong *word, ULong bit)
{
    int32_t err;
    unsigned char result;
    int32_t state[4];
#if !TARGET_OS_MAC
    ULong old;
    ULong next;
#endif

    err = 0;
    result = 0;
    ASSERT(word != 0);
    ASSERT(bit < 32);


    ASSERT_TEXT(((ULong)word & kWordAlignMask) == 0, kATErrBadParameter,
                "Atomic bitfield is not longword aligned, using fallback logic");
#if TARGET_CPU_68K
    result = _AtomicMaskClear68K(word, bit);
#else
#if TARGET_OS_MAC
    if (((ULong)word & kWordAlignMask) == 0) {
        SLDisable();
        result = _AtomicMaskClearPPC(word, bit);
        SLEnable();
#else
    if (gPlatCmpExchgProcPtr != 0 && ((ULong)word & kWordAlignMask) == 0) {
        do {
            next = (old = *word) & ~(1 << bit);
            next = gPlatCmpExchgProcPtr(word, next, old);
        } while (next != old);
        result = (old & (1 << bit)) ? true : false;
#endif
    } else if ((*word & (1 << bit)) != 0) {
        AtomicEnterCritical(state);
        result = (*word & (1 << bit)) ? true : false;
        *word &= ~(1 << bit);
        AtomicLeaveCritical(state);
    }
#endif
    return result;
}

// FUNCTION: EVNOVA 0x005060d0
#line 485
AT_FUNC unsigned char AtomicMaskTest(ULong *word, ULong bit)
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
#if NOVA_VER <= 10006

    if (gAtomicCount)
        result = 1;
    else
        result = 0;
#elif TARGET_OS_MAC
#if TARGET_API_MAC_CARBON
    ULong depth;

    depth = 0;
#endif
    result = 0;
    if (gAtomicCount != 0) {
#if TARGET_API_MAC_CARBON
        if (SystemMacOSXOrLater()) {
            MyCheckCriticalRegion(gMPCritical, &depth);
            if (depth != 0)
                result = 1;
        } else
#endif
            result = 1;
    }
#else
    ULong id;

    err = 0;
    result = 0;
    id = 0;
    if (gWinCriticalThreadId == GetCurrentThreadId())
        result = 1;
#endif
    return result;
}

// FUNCTION: EVNOVA 0x00506113
void _AtomicResetCritical(void)
{
#if TARGET_OS_MAC
    if (gAtomicCount != 0) {
#if TARGET_CPU_68K
        RestoreInterrupts(0);
#else
        unsigned short code[3] = { 0x46c0, 0x4e75, 0 }; /* move d0,sr; rts */
        ULong info = kProcEnable;

#if TARGET_API_MAC_CARBON
        if (!SystemMacOSXOrLater())
            gCallUniversalProc((UniversalProcPtr)code, info, 0);
#else
        CallUniversalProc((UniversalProcPtr)code, info, 0);
#endif
#endif
    }
#endif
    gAtomicCount = 0;
}

#if TARGET_OS_MAC
#if TARGET_API_MAC_CARBON && NOVA_VER <= 10006
static void _MachAtomicSection(unsigned char suspend)
{
    ULong i;
    ULong self;
    ULong *threads;
    ULong count;

    self = gMachThreadSelf();
    gTaskThreads(gMachTaskSelf(), &threads, &count);
    for (i = 0; i < count; i++) {
        if (threads[i] != self) {
            if (suspend)
                gThreadSuspend(threads[i]);
            else
                gThreadResume(threads[i]);
        }
        gMachPortDeallocate(gMachTaskSelf(), threads[i]);
    }
    gMachPortDeallocate(gMachTaskSelf(), self);
    if (threads != 0)
        gVMDeallocate(gMachTaskSelf(), threads, count * sizeof(*threads));
}
#endif

#if TARGET_CPU_68K
static asm int32_t AtomicValueSwap(int32_t *word : __A0, int32_t compare : __D1, int32_t value : __D0) : __D0
{
    move.w  sr, d2
    ori.w   #0x700, sr
    movea.l (a0), a1
    cmp.l   a1, d1
    bne.s   @done
    move.l  d0, (a0)
@done:
    move.w  d2, sr
    move.l  a1, d0
    rts
}

static asm int32_t _AtomicIncrement68K(int32_t *word : __A0, int32_t delta : __D0) : __D0
{
    move.w  sr, d1
    ori.w   #0x700, sr
    movea.l (a0), a1
    add.l   d0, (a0)
    move.w  d1, sr
    move.l  a1, d0
    rts
}

static asm unsigned char _AtomicMaskApply68K(ULong *word : __A0, ULong bit : __D0) : __D0
{
    move.w  d0, d1
    lsr.w   #3, d0
    eori.w  #3, d0
    adda.w  d0, a0
    bset    d1, (a0)
    sne     d0
    moveq   #1, d1
    and.l   d1, d0
    rts
}

static asm unsigned char _AtomicMaskClear68K(ULong *word : __A0, ULong bit : __D0) : __D0
{
    move.w  d0, d1
    lsr.w   #3, d0
    eori.w  #3, d0
    adda.w  d0, a0
    bclr    d1, (a0)
    sne     d0
    moveq   #1, d1
    and.l   d1, d0
    rts
}
#else
static asm int32_t AtomicValueSwap(int32_t *word, int32_t compare, int32_t value)
{
    nofralloc
    li      r0, 0
@retry:
    lwarx   r6, r0, r3
    cmpw    r6, r4
    bne     @done
    stwcx.  r5, r0, r3
    bne     @retry
    sync
@done:
    mr      r3, r6
    blr
}

static asm int32_t _AtomicIncrementPPC(int32_t *word, int32_t delta)
{
    nofralloc
    li      r0, 0
@retry:
    lwarx   r5, r0, r3
    add     r6, r5, r4
    stwcx.  r6, r0, r3
    bne     @retry
    sync
    mr      r3, r5
    blr
}

static asm unsigned char _AtomicMaskApplyPPC(ULong *word, ULong bit)
{
    nofralloc
    li      r0, 0
    li      r5, 1
    slw     r5, r5, r4
@retry:
    lwarx   r6, r0, r3
    or      r7, r6, r5
    stwcx.  r7, r0, r3
    bne     @retry
    sync
    and.    r3, r6, r5
    beq     @done
    li      r3, 1
@done:
    blr
}

static asm unsigned char _AtomicMaskClearPPC(ULong *word, ULong bit)
{
    nofralloc
    li      r0, 0
    li      r5, 1
    slw     r5, r5, r4
@retry:
    lwarx   r6, r0, r3
    andc    r7, r6, r5
    stwcx.  r7, r0, r3
    bne     @retry
    sync
    and.    r3, r6, r5
    beq     @done
    li      r3, 1
@done:
    blr
}
#endif
#endif
