/* zutil.h -- zlib 1.2.1 internal interface, Copyright (C) 1995-2003 Jean-loup Gailly; zlib
   licence in zlib.h. Altered: the Win32 path only; memory through zlibcrt.c. */

#ifndef ZUTIL_H
#define ZUTIL_H

#include "zlib.h"

#include <stddef.h>

#define local static

typedef unsigned char  uch;
typedef uch FAR uchf;
typedef unsigned short ush;
typedef ush FAR ushf;
typedef uint32_t  ulg;

extern const char * const z_errmsg[10];

#define ERR_MSG(err) z_errmsg[Z_NEED_DICT-(err)]

#define ERR_RETURN(strm,err) \
  return (strm->msg = (char*)ERR_MSG(err), (err))

#define DEF_WBITS MAX_WBITS

#define DEF_MEM_LEVEL 8

#define STORED_BLOCK 0
#define STATIC_TREES 1
#define DYN_TREES    2

#define MIN_MATCH  3
#define MAX_MATCH  258

#define PRESET_DICT 0x20

void *__zlib_memcpy OF((void *dest, const void *source, size_t len));
void *__zlib_memset OF((void *dest, int c, size_t len));
void *__zlib_malloc OF((size_t size));
void  __zlib_free   OF((void *ptr));

#define zmemcpy __zlib_memcpy
#define zmemzero(dest, len) __zlib_memset(dest, 0, len)

voidpf zcalloc OF((voidpf opaque, unsigned items, unsigned size));
void   zcfree  OF((voidpf opaque, voidpf ptr));

#define ZALLOC(strm, items, size) \
           (*((strm)->zalloc))((strm)->opaque, (items), (size))
#define ZFREE(strm, addr)  (*((strm)->zfree))((strm)->opaque, (voidpf)(addr))
#define TRY_FREE(s, p) {if (p) ZFREE(s, p);}

#endif
