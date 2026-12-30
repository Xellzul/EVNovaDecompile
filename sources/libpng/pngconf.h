/* libpng 1.2.7 configuration, Copyright (c) 1998-2004 Glenn Randers-Pehrson;
   libpng licence in png.h. Altered: reduced to the configuration the exe was built with
   (PNG_NO_STDIO); png_memcpy and its siblings, malloc, free, strtod and abs through pngcrt.c */

#ifndef PNGCONF_H
#define PNGCONF_H

#define PNG_ZBUF_SIZE 8192

#define PNGARG(arglist) OF(arglist)

#include <sys/types.h>

#include <setjmp.h>

#include <string.h>

#ifdef PNG_INTERNAL

#include <stdlib.h>

#define PNG_EXTERN

#include <math.h>

#define PNG_DITHER_RED_BITS 5
#define PNG_DITHER_GREEN_BITS 5
#define PNG_DITHER_BLUE_BITS 5

#define PNG_MAX_GAMMA_8 11

#define PNG_GAMMA_THRESHOLD 0.05

#endif

#define PNG_CONST const

#define PNG_USER_WIDTH_MAX 1000000L
#define PNG_USER_HEIGHT_MAX 1000000L

#include <time.h>

typedef uint32_t png_uint_32;
typedef int32_t png_int_32;
typedef unsigned short png_uint_16;
typedef short png_int_16;
typedef unsigned char png_byte;

   typedef size_t png_size_t;
#define png_sizeof(x) sizeof (x)

#define FARDATA

typedef png_int_32 png_fixed_point;

typedef void            FAR * png_voidp;
typedef png_byte        FAR * png_bytep;
typedef png_uint_32     FAR * png_uint_32p;
typedef png_int_32      FAR * png_int_32p;
typedef png_uint_16     FAR * png_uint_16p;
typedef png_int_16      FAR * png_int_16p;
typedef PNG_CONST char  FAR * png_const_charp;
typedef char            FAR * png_charp;
typedef png_fixed_point FAR * png_fixed_point_p;

typedef double          FAR * png_doublep;

typedef png_byte        FAR * FAR * png_bytepp;
typedef png_uint_32     FAR * FAR * png_uint_32pp;
typedef png_int_32      FAR * FAR * png_int_32pp;
typedef png_uint_16     FAR * FAR * png_uint_16pp;
typedef png_int_16      FAR * FAR * png_int_16pp;
typedef PNG_CONST char  FAR * FAR * png_const_charpp;
typedef char            FAR * FAR * png_charpp;
typedef png_fixed_point FAR * FAR * png_fixed_point_pp;
typedef double          FAR * FAR * png_doublepp;

typedef char            FAR * FAR * FAR * png_charppp;

typedef charf *         png_zcharp;
typedef charf * FAR *   png_zcharpp;
typedef z_stream FAR *  png_zstreamp;

#define PNGAPI _cdecl

#define PNG_IMPEXP

#define PNG_EXPORT(type,symbol) PNG_IMPEXP type PNGAPI symbol

#define PNG_EXPORT_VAR(type) extern PNG_IMPEXP type

#define PNG_ABORT() abort()

#define png_strcpy  __libpng_strcpy
#define png_strncpy strncpy
#define png_strlen  __libpng_strlen
#define png_memcmp  __libpng_memcmp
#define png_memcpy  __libpng_memcpy
#define png_memset  __libpng_memset

extern void *__libpng_malloc(size_t size);
extern void __libpng_free(void *ptr);
extern void *__libpng_memcpy(void *dest, const void *source, size_t len);
extern size_t __libpng_strlen(const char *s);
extern char *__libpng_strcpy(char *dest, const char *source);
extern int __libpng_memcmp(const void *s1, const void *s2, size_t len);
extern void *__libpng_memset(void *dest, int c, size_t len);
extern double __libpng_strtod(const char *s, char **endptr);
extern int __libpng_abs(int x);

#ifdef PNG_INTERNAL
#define malloc __libpng_malloc
#define free   __libpng_free
#define strtod __libpng_strtod
#define abs    __libpng_abs
#endif

#if defined(PNG_INTERNAL)

#endif

#endif
