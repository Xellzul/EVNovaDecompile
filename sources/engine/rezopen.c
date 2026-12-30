// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* opens a rez file and reads its "resource.map" into gResChain */
#include <stddef.h>

#include "macport.h"
#include "gametypes.h"
#include "gameutil.h"
#include "endianswap.h"

/* the map as it is in the file, big endian */
typedef struct RawTypeEntry {
    uint32_t type;
    uint32_t offset;   /* from the map's start */
    uint32_t count;
} RawTypeEntry;

#pragma options align=mac68k
typedef struct RawResRecord {
    uint32_t index;
    uint32_t type;
    unsigned short id;
    char name[256];
} RawResRecord;
#pragma options align=reset

typedef struct RawRezMap {
    uint32_t typeListOffset; /* from the map's start */
    uint32_t typeCount;
} RawRezMap;

// FUNCTION: EVNOVA 0x004ce4d0
short EVOpenResourceFile(const char *path)
{
    RezHeader_t *rez;
    char *mapData;
    uint32_t entryCount;
    RawTypeEntry *rawType;
    RezTypeEntry *type;
    RawResRecord *rawRecord;
    ResRecord *record;
    uint32_t typeCount;
    RawRezMap *map;

    if (gResChain == NULL)
        gResChain = LinkedListNew();

    rez = (RezHeader_t *)AllocAPointer(sizeof(RezHeader_t));
    if (ResourceInit(rez, path, 0) != 0)
        goto fail;

    mapData = (char *)ResourceLoadByName(rez, "resource.map");
    if (mapData == NULL)
        goto closeFail;

    map = (RawRezMap *)mapData;
    if (map->typeCount != 0) {
        rawType = (RawTypeEntry *)(mapData + SwapULong(map->typeListOffset));
        typeCount = SwapULong(map->typeCount);
        rez->typeCount = typeCount;
        rez->types = (RezTypeEntry *)AllocAPointer(rez->typeCount * sizeof(RezTypeEntry));

        type = rez->types;
        do {
            entryCount = rawType->count;
            if (entryCount != 0) {
                rawRecord = (RawResRecord *)(mapData + SwapULong(rawType->offset));
                entryCount = SwapULong(rawType->count);
                type->type = SwapULong(rawType->type);
                type->count = entryCount;
                type->first = (ResRecord *)AllocAPointer(type->count * sizeof(ResRecord));

                record = type->first;
                do {
                    record->rez = rez;
                    record->index = SwapULong(rawRecord->index);
                    record->type = SwapULong(rawRecord->type);
                    record->id = SwapShort(rawRecord->id);
                    strcpy(record->name, rawRecord->name);
                    rawRecord++;
                    record++;
                } while (--entryCount != 0);
            }
            rawType++;
            type++;
        } while (--typeCount != 0);
    }

    LinkedListAddNewEntryBegin(gResChain, rez);
    return 0;

closeFail:
    ResourceDestroy(rez);
fail:
    DeallocAPointer(rez);
    return -1;
}
