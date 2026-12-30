/* IJG libjpeg 6b jinclude.h, Copyright (C) 1991-1998, Thomas G. Lane; licence in jpeglib.h; altered:
   comments, other builds' #if branches and unlinked functions removed */
#include "jconfig.h"

#include <stddef.h>

#include <stdlib.h>

#include <stdio.h>

#include <string.h>
#define MEMZERO(target,size)	__libjpeg_memset((void *)(target), 0, (size_t)(size))
#define MEMCOPY(dest,src,size)	__libjpeg_memcpy((void *)(dest), (const void *)(src), (size_t)(size))

extern void *__libjpeg_memset(void *dest, int c, size_t len);
extern void *__libjpeg_memcpy(void *dest, const void *source, size_t len);
extern void __libjpeg_free(void *ptr);
extern void *__libjpeg_malloc(size_t size);
#define malloc __libjpeg_malloc
#define free   __libjpeg_free

#define SIZEOF(object)	((size_t) sizeof(object))
