/* the C-runtime calls the exe's zlib links privately, as win's zlibcrt.c. Not public zlib text; its
   licence is zlib's */

#include <stddef.h>
#include <MacMemory.h>
#include "../../include/int32.h"

void *__zlib_malloc(size_t size);
void __zlib_free(void *ptr);
void *__zlib_memcpy(void *dest, const void *source, size_t len);
void *__zlib_memset(void *dest, int c, size_t len);

#if NOVA_VER <= 10006 /* zlib 1.1.4 calls calloc */
void *__zlib_calloc(size_t items, size_t size)
{
    return items * size != 0 ? NewPtrClear(items * size) : NULL;
}
#else
void *__zlib_malloc(size_t size)
{
    return size ? NewPtr(size) : NULL;
}
#endif

void __zlib_free(void *ptr)
{
    if (ptr != NULL)
        DisposePtr(ptr);
}

void *__zlib_memcpy(void *dest, const void *source, size_t len)
{
    BlockMoveData(source, dest, len);
    return dest;
}

void *__zlib_memset(void *dest, int c, size_t len)
{
    char *d = dest;

    while (len--)
        *d++ = c;
    return dest;
}
