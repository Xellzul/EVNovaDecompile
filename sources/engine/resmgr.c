// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* the Mac Resource Manager over BurgerLib's rez files */
#include <stddef.h>

#include "macport.h"
#include "gametypes.h"
#include "gameutil.h"
#include "burger.h"
#include "burgerplat.h"

struct LinkedList_t *gResChain;
NOVA_STATIC int32_t gResourcesReleased;

/* gResChain is the list of open files; each node's data is a RezHeader_t */

/* every tenth release purges the container's cache */
#define kPurgeEvery 10
// FUNCTION: EVNOVA 0x004cdfa0
ResRecord *FindResourceRecord(uint32_t type, short id)
{
    int32_t remaining;
    LinkedListEntry_t *node;
    RezTypeEntry *entry;
    RezHeader_t *rez;
    int32_t n;
    ResRecord *rec;

    if (gResChain == NULL)
        return NULL;

    for (node = gResChain->First; node != NULL; node = node->Next) {
        rez = (RezHeader_t *)node->Data;
        remaining = rez->typeCount;
        entry = rez->types;
        while (remaining != 0) {
            if (entry->type == type) {
                n = entry->count;
                rec = entry->first;
                while (n != 0) {
                    if (rec->id == id)
                        return rec;
                    rec++;
                    n--;
                }
                break;
            }
            entry++;
            remaining--;
        }
    }
    return NULL;
}

/* index counts through all open files */
// FUNCTION: EVNOVA 0x004ce030
ResRecord *FindIndResourceRecord(uint32_t type, short index)
{
    LinkedListEntry_t *node;
    int32_t remaining;
    RezTypeEntry *entry;

    if (gResChain == NULL)
        return NULL;

    for (node = gResChain->First; node != NULL; node = node->Next) {
        remaining = ((RezHeader_t *)node->Data)->typeCount;
        entry = ((RezHeader_t *)node->Data)->types;
        while (remaining != 0) {
            if (entry->type == type) {
                if (index >= entry->count) {
                    index -= entry->count;
                    break;
                }
                return entry->first + index;
            }
            entry++;
            remaining--;
        }
    }
    return NULL;
}

// FUNCTION: EVNOVA 0x004ce0b0
int32_t CountResourceRecords(uint32_t type)
{
    LinkedListEntry_t *node;
    int32_t remaining;
    RezTypeEntry *entry;
    int32_t total;

    total = 0;
    if (gResChain == NULL)
        return 0;

    for (node = gResChain->First; node != NULL; node = node->Next) {
        remaining = ((RezHeader_t *)node->Data)->typeCount;
        entry = ((RezHeader_t *)node->Data)->types;
        while (remaining != 0) {
            if (entry->type == type) {
                total += entry->count;
                break;
            }
            entry++;
            remaining--;
        }
    }
    return total;
}

// FUNCTION: EVNOVA 0x004ce110
ResRecord *FindNamedResourceRecord(uint32_t type, const char *name)
{
    LinkedListEntry_t *node;
    int32_t remaining;
    RezTypeEntry *entry;
    int32_t count;
    ResRecord *rec;

    if (gResChain == NULL)
        return NULL;

    for (node = gResChain->First; node != NULL; node = node->Next) {
        remaining = ((RezHeader_t *)node->Data)->typeCount;
        entry = ((RezHeader_t *)node->Data)->types;
        while (remaining != 0) {
            if (entry->type == type) {
                count = entry->count;
                rec = entry->first;
                while (count != 0) {
                    if (strcmp(name, rec->name) == 0)
                        return rec;
                    rec++;
                    count--;
                }
                break;
            }
            entry++;
            remaining--;
        }
    }
    return NULL;
}

// FUNCTION: EVNOVA 0x004ce1a0
ResRecord *FindResourceRecordForHandle(Handle h)
{
    LinkedListEntry_t *node;
    RezHeader_t *rez;
    int32_t index;
    int32_t remaining;
    RezTypeEntry *entry;
    int32_t count;
    ResRecord *rec;
#if NOVA_VER > 10006
    int idx;
#endif

    if (gResChain == NULL)
        return NULL;

    for (node = gResChain->First; node != NULL; node = node->Next) {
        rez = (RezHeader_t *)node->Data;
        if (ResourceGetIDFromHandle(rez, h, &index, NULL, 0) == 0) {
            remaining = rez->typeCount;
            entry = rez->types;
            while (remaining != 0) {
                count = entry->count;
                rec = entry->first;
#if NOVA_VER > 10006
                idx = index;
#endif
                while (count != 0) {
#if NOVA_VER <= 10006
                    if (rec->index == index)
#else
                    if (rec->index == idx)
#endif
                        return rec;
                    rec++;
                    count--;
                }
                entry++;
                remaining--;
            }
            return NULL;
        }
    }
    return NULL;
}

// FUNCTION: EVNOVA 0x004ce250
Handle GetResource(uint32_t type, short id)
{
    ResRecord *rec;
    Handle h;

    rec = FindResourceRecord(type, id);
    if (rec == NULL)
        return NULL;
    h = ResourceLoadHandle(rec->rez, rec->index);
    if (h != NULL && ResourceJustLoaded != 0)
        FixupResourceByType(h, type);
    return h;
}

// FUNCTION: EVNOVA 0x004ce2a0
Handle GetIndResource(uint32_t type, short index)
{
    ResRecord *rec;
    Handle h;

    if (index <= 0)
        return NULL;

    rec = FindIndResourceRecord(type, index - 1);
    if (rec == NULL)
        return NULL;
    h = ResourceLoadHandle(rec->rez, rec->index);
    if (h != NULL && ResourceJustLoaded != 0)
        FixupResourceByType(h, type);
    return h;
}

// FUNCTION: EVNOVA 0x004ce300
Handle GetNamedResource(uint32_t type, const unsigned char *name)
{
    ResRecord *rec;
    Handle h;
    char cname[256];

    PStr2CStr(cname, name);
    rec = FindNamedResourceRecord(type, cname);
    if (rec == NULL)
        return NULL;
    h = ResourceLoadHandle(rec->rez, rec->index);
    if (h != NULL && ResourceJustLoaded != 0)
        FixupResourceByType(h, type);
    return h;
}

// FUNCTION: EVNOVA 0x004ce370
void ReleaseResource(Handle h)
{
    LinkedListEntry_t *node;
    RezHeader_t *rez;
    int32_t index;

    if (gResChain == NULL)
        return;

    for (node = gResChain->First; node != NULL; node = node->Next) {
        rez = (RezHeader_t *)node->Data;
        if (ResourceGetIDFromHandle(rez, h, &index, NULL, 0) == 0) {
            ResourceRelease(rez, index);
            gResourcesReleased++;
            if (gResourcesReleased % kPurgeEvery == 0)
                ResourcePurgeCache(rez);
            return;
        }
    }
}

// FUNCTION: EVNOVA 0x004ce400
void DetachResource(Handle h)
{
    LinkedListEntry_t *node;
    RezHeader_t *rez;
    int32_t index;

    if (gResChain == NULL)
        return;

    for (node = gResChain->First; node != NULL; node = node->Next) {
        rez = (RezHeader_t *)node->Data;
        if (ResourceGetIDFromHandle(rez, h, &index, NULL, 0) == 0) {
            ResourceDetach(rez, index);
            return;
        }
    }
}

// FUNCTION: EVNOVA 0x004ce470
int32_t CountResources(uint32_t type)
{
    return CountResourceRecords(type);
}

// FUNCTION: EVNOVA 0x004ce480
void GetResInfo(Handle h, short *id, uint32_t *type, unsigned char *name)
{
    ResRecord *rec;

    rec = FindResourceRecordForHandle(h);
    if (rec == NULL)
        return;
    if (id != NULL)
        *id = rec->id;
    if (type != NULL)
        *type = rec->type;
    if (name != NULL)
        CStr2PStr((char *)name, rec->name);
}
