/* the pages of a document */

#include "burgertypes.h"
#include "burgerplat.h"
#include "burger.h"

#define kPageBuckets 31

// FUNCTION: EVNOVA 0x005409d9
static ULong _IT_PageListHash(unsigned char *s)
{
    ULong hash = 0;
    unsigned char c;

    while ((c = *s) != 0) {
        hash = c ^ (hash << 2 ^ hash >> 29);
        s++;
    }
    return hash;
}

/* every PAGE element, in document order and hashed by name; NULL when out of memory */
// FUNCTION: EVNOVA 0x005409fc
ITPageTable *_IT_PageListCreate(ITElement *root)
{
    int32_t err;
    ITPage **link;
    ITElement *e;
    ITPageTable *table;
    ITPage *page;
    char *value;

    err = 0;
    value = 0;
    e = 0;
    table = 0;
    page = 0;
    THROW_IF((table = MemoryAllocateClear(sizeof(ITPageTable))) == 0,
             kATErrNoMemory);
    table->root = root;
    table->buckets = kPageBuckets;
    while ((e = _IT_ParseTreeFindNextTag(root, e, "PAGE", 1)) != 0) {
        THROW_IF((page = MemoryAllocateClear(sizeof(ITPage))) == 0,
                 kATErrNoMemory);
        page->element = e;
        table->count++;
        if ((value = _IT_SimpleFindAttribute(page->element, "NAME")) != 0)
            StringCopySafe(page->name, value, sizeof(page->name));
        if ((value = _IT_SimpleFindAttribute(page->element, "TITLE")) != 0)
            StringCopySafe(page->title, value, sizeof(page->title));
        for (link = &table->first; *link != 0; link = &(*link)->next)
            ;
        *link = page;
        for (link = &table->bucket[_IT_PageListHash((unsigned char *)page->name) % table->buckets];
             *link != 0; link = &(*link)->link)
            ;
        *link = page;
    }
done:
    if (err != 0 && table != 0) {
        _IT_PageListDispose(table);
        table = 0;
    }
    return table;
}

// FUNCTION: EVNOVA 0x00540b10
void _IT_PageListDispose(ITPageTable *table)
{
    int32_t err;
    ITPage *e;
    ITPage *next;

    err = 0;
    ASSERT(table != 0);
    for (e = table->first; e != 0; e = next) {
        next = e->next;
        MemoryDeallocate(e);
    }
    MemoryDeallocate(table);
    table = 0;
}

ULong _IT_GetPageCount(ITPageTable *table)
{
    int32_t err;

    err = 0;
    ASSERT(table != 0);
    return table->count;
}

// FUNCTION: EVNOVA 0x00540b3c
ITPage *_IT_GetPageByName(ITPageTable *table, const char *name)
{
    ITPage *e;
    int32_t err;

    err = 0;
    e = 0;
    ASSERT(table != 0);
    for (e = table->bucket[_IT_PageListHash((unsigned char *)name) % table->buckets]; e != 0;
         e = e->link) {
        if (StringCompare(name, e->name) == 0)
            break;
    }
    return e;
}

// FUNCTION: EVNOVA 0x00540b7e
ITPage *_IT_GetPageByIndex(ITPageTable *table, ULong index)
{
    ITPage *e;
    int32_t err;

    err = 0;
    e = 0;
    ASSERT(table != 0);
    for (e = table->first; e != 0 && index--; e = e->next)
        ;
    return e;
}
