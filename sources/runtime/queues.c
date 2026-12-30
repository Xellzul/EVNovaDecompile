// COMPILE: -opt level=2,intrinsics,space -enum min -align 8 -Cpp_exceptions off
// COMPILER: mwccsym2 2.4.7 build 335 + MSL 2001
// COMPILE-WHY: AmbrosiaTools' line
/* the queues: linked lists, on Windows behind a mutex */

#include "burgertypes.h"
#include "burger.h"
#include "aterrors.h"
#if !TARGET_OS_MAC
#include "win32.h"
#endif
#include "burgerplat.h"

#if TARGET_CPU_68K
/* the changes are made with the interrupts off; the second word counts them */
static MutexNode *_QueueDequeue(MutexList *list : __A0) : __D0;
static MutexNode *_QueueDequeueItem(MutexList *list : __A0, MutexNode *node : __A1) : __D0;
static void _QueueEnqueue(MutexList *list : __A0, MutexNode *node : __A1);
static void _QueueSteal(MutexList *dst : __A0, MutexList *src : __A1);
static ULong _QueueCountNative(MutexList *list : __A0) : __D0;
#elif TARGET_OS_MAC
/* the changes are lwarx/stwcx. loops; `count' only tells whether the head has moved */
static MutexNode *_QueueDequeue(MutexList *list);
static MutexNode *_QueueDequeueItem(MutexList *list, MutexNode *node);
static void _QueueEnqueue(MutexList *list, MutexNode *node);
static void _QueueSteal(MutexList *dst, MutexList *src);
static ULong _QueueCountNative(MutexList *list);
#endif

#if TARGET_OS_MAC
#line 23
AT_FUNC int32_t QueueCreate(void *ref)
{
    int32_t err;

    err = 0;
    ASSERT(ref != 0);
    ASSERT_STATE(gPlatformOpen);
    ASSERT_STATE_TEXT(!SystemCheckCallback(),
                      "Unsafe operation from interrupt time");
    MemoryClear(ref, sizeof(MutexList));
    return 0;
}

AT_FUNC void QueueDispose(void *ref)
{
    int32_t err;

    err = 0;
    ASSERT(ref != 0);
    ASSERT_STATE(gPlatformOpen);
    ASSERT_STATE_TEXT(!SystemCheckCallback(),
                      "Unsafe operation from interrupt time");
    MemoryClear(ref, sizeof(MutexList));
}

AT_FUNC void QueueInsert(void *ref, void *element)
{
    MutexNode *node;
    int32_t err;

    node = element;
    err = 0;
    ASSERT(ref != 0);
    ASSERT(element != 0);
    ASSERT_STATE(node->owner == 0);
    node->next = 0;
    node->owner = ref;
    SLDisable();
    _QueueEnqueue(ref, node);
    SLEnable();
}

AT_FUNC void *QueueRemove(void *ref)
{
    MutexNode *node;
    int32_t err;

    err = 0;
    ASSERT(ref != 0);
    SLDisable();
    node = _QueueDequeue(ref);
    SLEnable();
    if (node != 0) {
        ASSERT_STATE(node->owner != 0);
        node->owner = 0;
    }
    return node;
}

AT_FUNC void *QueueExtract(void *ref, void *element)
{
    MutexNode *found;
    int32_t err;

    found = element;
    err = 0;
    ASSERT(ref != 0);
    ASSERT(element != 0);
    SLDisable();
    found = _QueueDequeueItem(ref, found);
    SLEnable();
    if (found != 0) {
        ASSERT_STATE(found->owner != 0);
        found->owner = 0;
    }
    return found != 0 ? element : 0;
}

AT_FUNC void QueueTransfer(void *dstRef, void *srcRef)
{
    int32_t err;

    err = 0;
    ASSERT(dstRef != 0);
    ASSERT(srcRef != 0);
    SLDisable();
    _QueueSteal(dstRef, srcRef);
    SLEnable();
}

#line 488
AT_FUNC ULong QueueGetCount(void *ref)
{
    MutexList *list;
    int32_t err;
    ULong result;

    list = ref;
    err = 0;
    result = 0;
    ASSERT(ref != 0);
#line 502
    ASSERT_STATE(list->count != 0);
    SLDisable();
    result = _QueueCountNative(list);
    SLEnable();
    return result;
}
#else
// FUNCTION: EVNOVA 0x0052b99b
AT_FUNC int32_t QueueCreate(void *ref)
{
    MutexList *list;
    int32_t err;
    int32_t e;

    list = ref;
    err = 0;
    e = 0;
    ASSERT(ref != 0);
    ASSERT_STATE(gPlatformOpen);
    ASSERT_STATE_TEXT(!SystemCheckCallback(),
                      "Unsafe operation from interrupt time");
    MemoryClear(list, sizeof(MutexList));
    THROW_IF((list->mutex = CreateMutexA(0, 0, 0)) == 0, kATErrNoMemory);
done:
    if (err != 0)
        QueueDispose(ref);
    return err;
}

// FUNCTION: EVNOVA 0x0052b9e4
AT_FUNC void QueueDispose(void *ref)
{
    MutexList *list;
    int32_t err;
    int32_t e;
    void *mutex;

    list = ref;
    err = 0;
    e = 0;
    ASSERT(ref != 0);
    ASSERT_STATE(gPlatformOpen);
    ASSERT_STATE_TEXT(!SystemCheckCallback(),
                      "Unsafe operation from interrupt time");
    if (list->mutex != 0)
        WaitForSingleObject(list->mutex, INFINITE);
    if (list->mutex != 0) {
        mutex = list->mutex;
        list->mutex = 0;
        ReleaseMutex(mutex);
        CloseHandle(mutex);
    }
    MemoryClear(list, sizeof(MutexList));
}

// FUNCTION: EVNOVA 0x0052ba30
AT_FUNC void QueueInsert(void *ref, void *element)
{
    MutexList *list;
    MutexNode *node;
    int32_t err;

    list = ref;
    node = element;
    err = 0;
    ASSERT(ref != 0);
    ASSERT(element != 0);
    ASSERT_STATE(node->owner == 0);
    node->next = 0;
    node->owner = ref;
    ASSERT_STATE(list->mutex != 0);
    WaitForSingleObject(list->mutex, INFINITE);
    ASSERT_STATE(list->mutex != 0);
    if (list->tail != 0) {
        list->tail->next = node;
        list->tail = node;
    } else {
        list->head = node;
        list->tail = node;
    }
    list->count++;
    ReleaseMutex(list->mutex);
}

// FUNCTION: EVNOVA 0x0052ba71
AT_FUNC void *QueueRemove(void *ref)
{
    MutexList *list;
    MutexNode *node;
    int32_t err;

    list = ref;
    node = 0;
    err = 0;
    ASSERT(ref != 0);
    if (list->head != 0) {
        ASSERT_STATE(list->mutex != 0);
        WaitForSingleObject(list->mutex, INFINITE);
        ASSERT_STATE(list->mutex != 0);
        node = list->head;
        if (node != 0) {
            list->head = node->next;
            if (list->head == 0)
                list->tail = 0;
            node->next = 0;
            list->count--;
        }
        ReleaseMutex(list->mutex);
    }
    if (node != 0) {
        ASSERT_STATE(node->owner != 0);
        node->owner = 0;
    }
    return node;
}

// FUNCTION: EVNOVA 0x0052babf
AT_FUNC void *QueueExtract(void *ref, void *element)
{
    MutexList *list;
    MutexNode **link;
    MutexNode *found;
    int32_t err;

    list = ref;
    found = element;
    err = 0;
    link = 0;
    ASSERT(ref != 0);
    ASSERT(element != 0);
    if (list->head != 0) {
        ASSERT_STATE(list->mutex != 0);
        WaitForSingleObject(list->mutex, INFINITE);
        ASSERT_STATE(list->mutex != 0);
        for (link = &list->head; *link != 0; link = &(*link)->next) {
            if (*link == found)
                break;
        }
        if (*link != 0) {
            *link = found->next;
            if (list->head == 0) {
                list->tail = 0;
            } else if (*link == 0) {
                for (list->tail = list->head; list->tail->next != 0; list->tail = list->tail->next)
                    ;
            }
            found->next = 0;
            list->count--;
        } else {
            found = 0;
        }
        ReleaseMutex(list->mutex);
    } else {
        found = 0;
    }
    if (found != 0) {
        ASSERT_STATE(found->owner != 0);
        found->owner = 0;
    }
    return found != 0 ? element : 0;
}

// FUNCTION: EVNOVA 0x0052bb4e
AT_FUNC void QueueTransfer(void *dstRef, void *srcRef)
{
    LockData token;
    MutexList *dst;
    MutexList *src;
    MutexNode *node;
    int32_t err;

    dst = dstRef;
    src = srcRef;
    err = 0;
    ASSERT(dstRef != 0);
    ASSERT(srcRef != 0);
    if (src->head != 0) {
        AtomicEnterCritical(token);
        while ((node = QueueRemove(srcRef)) != 0)
            QueueInsert(dstRef, node);
        AtomicLeaveCritical(token);
    }
}

// FUNCTION: EVNOVA 0x0052bb97
AT_FUNC ULong QueueGetCount(void *ref)
{
    MutexList *list;
    int32_t err;
    ULong result;

    list = ref;
    err = 0;
    result = 0;
    ASSERT(ref != 0);
    result = list->count;
    return result;
}
#endif

// FUNCTION: EVNOVA 0x0052bbab
#if TARGET_OS_MAC
#line 509
#endif
AT_FUNC unsigned char QueueIsEmpty(void *ref)
{
    MutexList *list;
    int32_t err;
    unsigned char result;

    list = ref;
    err = 0;
    result = true;
    ASSERT(ref != 0);
    if (list->head != 0)
        result = false;
    return result;
}
// FUNCTION: EVNOVA 0x0052bbbf
void QueueEmpty(MutexList *list)
{
    MutexNode *node;
    int32_t err;

    err = 0;
    node = 0;
    ASSERT(list != 0);
    ASSERT_STATE(gPlatformOpen);
    ASSERT_STATE_TEXT(!SystemCheckCallback(),
                      "Unsafe operation from interrupt time");
    while ((node = QueueRemove(list)) != 0)
        MemoryDeallocate(node);
}

#if TARGET_CPU_68K
static asm MutexNode *_QueueDequeue(MutexList *list : __A0) : __D0
{
    move.w  sr, d1
    ori.w   #0x700, sr
    addq.l  #1, 4(a0)
    move.l  (a0), d0
    beq.s   @done
    movea.l d0, a1
    move.l  (a1), (a0)
    move.l  #0, (a1)
@done:
    move.w  d1, sr
    rts
}

static asm MutexNode *_QueueDequeueItem(MutexList *list : __A0, MutexNode *node : __A1) : __D0
{
    move.w  sr, d1
    ori.w   #0x700, sr
    addq.l  #1, 4(a0)
    move.l  a0, d0
@next:
    movea.l d0, a0
    move.l  (a0), d0
    beq.s   @done
    cmpa.l  d0, a1
    bne.s   @next
    move.l  (a1), (a0)
@done:
    move.w  d1, sr
    rts
}

static asm void _QueueEnqueue(MutexList *list : __A0, MutexNode *node : __A1)
{
    move.l  #0, (a1)
    move.w  sr, d1
    ori.w   #0x700, sr
    addq.l  #1, 4(a0)
    move.l  a0, d0
@next:
    movea.l d0, a0
    move.l  (a0), d0
    beq.s   @last
    bra.s   @next
@last:
    move.l  a1, (a0)
    move.w  d1, sr
    rts
}

static asm void _QueueSteal(MutexList *dst : __A0, MutexList *src : __A1)
{
    move.w  sr, d1
    ori.w   #0x700, sr
    addq.l  #1, 4(a0)
    addq.l  #1, 4(a1)
    move.l  (a1), d0
    beq.s   @done
    move.l  #0, (a1)
    movea.l d0, a1
@next:
    move.l  (a0), d0
    beq.s   @last
    movea.l d0, a0
    bra.s   @next
@last:
    move.l  a1, (a0)
@done:
    move.w  d1, sr
    rts
}

static asm ULong _QueueCountNative(MutexList *list : __A0) : __D0
{
    lea     0, a1
    move.w  sr, d1
    ori.w   #0x700, sr
@next:
    move.l  (a0), d0
    beq.s   @done
    lea     1(a1), a1
    movea.l d0, a0
    bra.s   @next
@done:
    move.w  d1, sr
    move.l  a1, d0
    rts
}
#elif TARGET_OS_MAC
static asm MutexNode *_QueueDequeue(MutexList *list)
{
    nofralloc
    li      r0, 0
    lwz     r4, 0(r3)
    cmpwi   r4, 0
    beq     @done
    li      r9, 4
@bump:
    lwarx   r7, r9, r3
    addi    r7, r7, 1
    stwcx.  r7, r9, r3
    bne     @bump
    sync
@retry:
    lwarx   r4, 0, r3
    cmpwi   r4, 0
    beq     @done
    lwz     r9, 0(r4)
    stwcx.  r9, 0, r3
    bne     @retry
    sync
    stw     r0, 0(r4)
@done:
    mr      r3, r4
    blr
}

static asm MutexNode *_QueueDequeueItem(MutexList *list, MutexNode *node)
{
    nofralloc
    li      r0, 0
    lwz     r6, 0(r3)
    cmpwi   r6, 0
    beq     @done
@restart:
    lwz     r7, 4(r3)
    mr      r6, r3
@next:
    mr      r5, r6
@retry:
    lwarx   r6, 0, r5
    lwz     r8, 4(r3)
    cmpw    r7, r8
    bne     @restart
    cmpwi   r6, 0
    beq     @done
    cmpw    r6, r4
    bne     @next
    lwz     r9, 0(r6)
    stwcx.  r9, 0, r5
    bne     @retry
    sync
@done:
    mr      r3, r6
    blr
}

static asm void _QueueEnqueue(MutexList *list, MutexNode *node)
{
    nofralloc
    li      r0, 0
    stw     r0, 0(r4)
@restart:
    lwz     r7, 4(r3)
    mr      r6, r3
@next:
    mr      r5, r6
@retry:
    lwarx   r6, 0, r5
    lwz     r8, 4(r3)
    cmpw    r7, r8
    bne     @restart
    cmpwi   r6, 0
    bne     @next
    stwcx.  r4, 0, r5
    bne     @retry
    sync
    blr
}

static asm void _QueueSteal(MutexList *dst, MutexList *src)
{
    nofralloc
    li      r0, 0
    lwz     r5, 0(r4)
    cmpwi   r5, 0
    beqlr
    li      r9, 4
@bump:
    lwarx   r7, r9, r4
    addi    r7, r7, 1
    stwcx.  r7, r9, r4
    bne     @bump
    sync
@take:
    lwarx   r5, 0, r4
    cmpwi   r5, 0
    beqlr
    stwcx.  r0, 0, r4
    bne     @take
    sync
    mr      r4, r5
@restart:
    lwz     r7, 4(r3)
    mr      r6, r3
@next:
    mr      r5, r6
@retry:
    lwarx   r6, 0, r5
    lwz     r8, 4(r3)
    cmpw    r7, r8
    bne     @restart
    cmpwi   r6, 0
    bne     @next
    stwcx.  r4, 0, r5
    bne     @retry
    sync
    blr
}

static asm ULong _QueueCountNative(MutexList *list)
{
    nofralloc
    li      r0, 0
@restart:
    lwz     r7, 4(r3)
    mr      r6, r3
    li      r4, -1
@next:
    mr      r5, r6
    addi    r4, r4, 1
    lwz     r6, 0(r5)
    lwz     r8, 4(r3)
    cmpw    r7, r8
    bne     @restart
    cmpwi   r6, 0
    bne     @next
    mr      r3, r4
    blr
}
#endif
