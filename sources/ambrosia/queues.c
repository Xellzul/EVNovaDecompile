/* the queues: linked lists, on Windows behind a mutex */

#include "burgertypes.h"
#include "burger.h"
#include "aterrors.h"
#include "win32.h"
#include "burgerplat.h"

// FUNCTION: EVNOVA 0x0052b99b
int32_t QueueCreate(void *ref)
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
void QueueDispose(void *ref)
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
void QueueInsert(void *ref, void *element)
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
void *QueueRemove(void *ref)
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
void *QueueExtract(void *ref, void *element)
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
void QueueTransfer(void *dstRef, void *srcRef)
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
ULong QueueGetCount(void *ref)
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

// FUNCTION: EVNOVA 0x0052bbab
unsigned char QueueIsEmpty(void *ref)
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
