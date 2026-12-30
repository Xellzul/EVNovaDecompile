/* the hash table and its entries */
#ifndef ATHASHTBL_H
#define ATHASHTBL_H

#include "burgertypes.h"

typedef struct HashEntry HashEntry;
typedef struct HashTable HashTable;

#if NOVA_VER <= 10008
typedef ULong (*HashProc)(const char *key);
typedef unsigned char (*CompareProc)(const char *a, const char *b);
#else
typedef ULong (*HashProc)(const void *key, ULong len);
typedef unsigned char (*CompareProc)(const void *a, ULong lenA, const void *b, ULong lenB);
#endif

struct HashEntry {
    HashEntry *chain;                            /* the next one in the bucket */
    HashEntry *prev;                             /* in the order of insertion */
    HashEntry *next;
    char *key;                                   /* in data */
    ULong keyLen;
    ULong valueLen;
    unsigned char reserved[3]; /* stand-in: only the size and the place are known */
    char tag;
    char data[1];                                /* the value, then the key */
};

struct HashTable {
    HashTable *next;                             /* of all tables */
    ULong nBuckets;
    ULong flags;
    HashProc hash;
    CompareProc compare;
    ULong keyClass;
    ULong cursorIndex;                           /* the last HashIndex call's */
    HashEntry *cursor;                           /* and its entry */
    HashEntry *first;
    HashEntry *last;
    HashEntry *bucket[1];
};

/* a key and a value of any bytes, each with its length */
extern int32_t HashInsertBinary(HashTable *t, const void *key, ULong keyLen, const void *value,
                                ULong valueLen);
extern void *HashLookupBinary(HashTable *t, const void *key, ULong keyLen, ULong *valueLen, void *after);

#endif
