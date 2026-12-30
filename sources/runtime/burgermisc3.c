// COMPILE: -opt level=4,intrinsics,noieeefp -inline auto -align 4 -Cpp_exceptions off -proc pentium4 -lang c++ -bool off -str pool
// COMPILE-WHY: BurgerLib's line
/* BurgerLib's linked list */

#include "burgertypes.h"
#include "burger.h"
#include "burgerplat.h"

#ifdef __cplusplus
extern "C" {
#endif

// FUNCTION: EVNOVA 0x004ff830
void LinkedListInit(LinkedList_t *Input)
{
    Input->First = 0;
    Input->Last = 0;
    Input->Count = 0;
}

// FUNCTION: EVNOVA 0x004ff850
LinkedList_t *LinkedListNew(void)
{
    return (LinkedList_t *)AllocAPointerClear(sizeof(LinkedList_t));
}

// FUNCTION: EVNOVA 0x004ff870
LinkedListEntry_t *LinkedListGetEntry(LinkedList_t *Input, Word EntryNum)
{
    LinkedListEntry_t *p;

    if (Input->Count > EntryNum) {
        p = Input->First;
        if (EntryNum != 0) {
            do {
                p = p->Next;
            } while (--EntryNum != 0);
        }
        return p;
    }
    return 0;
}

// FUNCTION: EVNOVA 0x004ff8a0
void LinkedListAddNewEntryEnd(LinkedList_t *Input, void *Data)
{
    LinkedListEntry_t *node;
    LinkedListEntry_t *tail;

    node = (LinkedListEntry_t *)AllocAPointer(sizeof(LinkedListEntry_t));
    if (node != 0) {
        node->Data = Data;
        node->KillProc = 0;
        tail = Input->Last;
        node->Next = 0;
        node->Prev = tail;
        if (tail == 0)
            Input->First = node;
        else
            tail->Next = node;
        Input->Last = node;
        Input->Count = Input->Count + 1;
    }
}

// FUNCTION: EVNOVA 0x004ff900
void LinkedListAddNewEntryBegin(LinkedList_t *Input, void *Data)
{
    LinkedListEntry_t *node;
    LinkedListEntry_t *head;

    node = (LinkedListEntry_t *)AllocAPointer(sizeof(LinkedListEntry_t));
    if (node != 0) {
        node->Data = Data;
        node->KillProc = 0;
        head = Input->First;
        node->Next = head;
        node->Prev = 0;
        if (head == 0)
            Input->Last = node;
        else
            head->Prev = node;
        Input->First = node;
        Input->Count = Input->Count + 1;
    }
}

#ifdef __cplusplus
}
#endif
