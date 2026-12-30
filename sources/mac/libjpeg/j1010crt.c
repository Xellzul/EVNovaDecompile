/* the C-runtime calls the exe's libjpeg 6b links privately, as win's jpegcrt.c */

#include <stddef.h>
#include <MacMemory.h>

void *__libjpeg_malloc(size_t size);
void __libjpeg_free(void *ptr);
void *__libjpeg_memcpy(void *dest, const void *source, size_t len);
void *__libjpeg_memset(void *dest, int c, size_t len);

void *__libjpeg_malloc(size_t size)
{
    return size ? NewPtr(size) : NULL;
}

void __libjpeg_free(void *ptr)
{
    if (ptr != NULL)
        DisposePtr(ptr);
}

void *__libjpeg_memcpy(void *dest, const void *source, size_t len)
{
    BlockMoveData(source, dest, len);
    return dest;
}

void *__libjpeg_memset(void *dest, int c, size_t len)
{
    char *d = dest;

    while (len--)
        *d++ = c;
    return dest;
}
