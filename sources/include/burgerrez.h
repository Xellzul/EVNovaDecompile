/* the records of BurgerLib's expanded .rez table */
#ifndef BURGERREZ_H
#define BURGERREZ_H

#include "burgertypes.h"

typedef struct RezEntry_t {
    void **MemHand;
    ULong FileOffset;
    ULong Length;
    ULong Flags;                                 /* name offset | ENTRYFLAGS.. | load count */
#if NOVA_VER > 10006
    ULong CompressedLength;
#endif
} RezEntry_t;

/* the expanded table: one group behind the other, each with Count entries */
typedef struct RezGroup_t {
    ULong RezNum;
    ULong Count;
    RezEntry_t Array[1];
} RezGroup_t;

typedef struct RezName_t {
    ULong HashOffset;
    ULong RezNum;
} RezName_t;

#endif
