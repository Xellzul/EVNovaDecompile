/* the platform library's memory and string functions, expanded in place; the debug libraries call them */
#ifndef ATFILESTR_H
#define ATFILESTR_H

#include <string.h>
#include "burgertypes.h"

#ifdef AT_DEBUG
extern unsigned char *PStringCopy(unsigned char *dst, const unsigned char *src);
extern unsigned char *PStringAppend(unsigned char *dst, const unsigned char *src);
#else
static inline void FTMemoryCopy(void *dst, const void *src, ULong n)
{
    if (n)
#if TARGET_OS_MAC
        BlockMoveData(src, dst, n);
#else
        memmove(dst, src, n);
#endif
}

static inline void FTMemoryClear(void *p, ULong n)
{
#if !TARGET_OS_MAC
    memset(p, 0, n);
#elif TARGET_API_MAC_CARBON
    BlockZero(p, n);
#else
    MemoryClear(p, n);
#endif
}

static inline ULong FTStringGetLength(const char *s)
{
    ULong n = -1;
#if TARGET_OS_MAC && !TARGET_CPU_68K
    const unsigned char *p = (const unsigned char *)s - 1;
#endif

    do {
        n++;
#if TARGET_OS_MAC && !TARGET_CPU_68K
    } while (*++p != 0);
#else
    } while (*s++ != 0);
#endif
    return n;
}

static inline char *FTStringCopy(char *dst, const char *src)
{
#if TARGET_OS_MAC && !TARGET_CPU_68K
    unsigned char *q;
    const unsigned char *p;

    q = (unsigned char *)dst - 1;
    p = (const unsigned char *)src - 1;
    while ((*++q = *++p) != 0)
        ;
#else
    char *start;

    start = dst;
    while ((*dst++ = *src++) != 0)
        ;
    dst = start;
#endif
    return dst;
}

static inline char *FTStringAppend(char *dst, const char *src)
{
#if TARGET_OS_MAC && !TARGET_CPU_68K
    unsigned char *q;
    const unsigned char *p;

    q = (unsigned char *)dst - 1;
    p = (const unsigned char *)src - 1;
    while (*++q != 0)
        ;
    q--;
    while ((*++q = *++p) != 0)
        ;
#else
    char *start;

    start = dst;
    while (*dst++ != 0)
        ;
    dst--;
    while ((*dst++ = *src++) != 0)
        ;
    dst = start;
#endif
    return dst;
}

static inline int32_t FTStringCompare(const char *a, const char *b)
{
    ULong ca;
    ULong cb;
    const unsigned char *s1;
    const unsigned char *s2;

#if TARGET_OS_MAC && !TARGET_CPU_68K
    s1 = (const unsigned char *)a - 1;
    s2 = (const unsigned char *)b - 1;
    while ((ca = *++s1) == (cb = *++s2)) {
#else
    s1 = (const unsigned char *)a;
    s2 = (const unsigned char *)b;
    while ((ca = *s1++) == (cb = *s2++)) {
#endif
        if (ca == 0)
            return 0;
    }
    return ca < cb ? (signed char)-1 : (signed char)1;
}

static inline char *FTP2CStringCopy(char *dst, const unsigned char *src)
{
#if TARGET_OS_MAC && !TARGET_CPU_68K
    ULong n;
    unsigned char *q;
    const unsigned char *p;

    n = src[0] + 1;
    q = (unsigned char *)dst - 1;
    p = src;
    while (--n != 0)
        *++q = *++p;
    q[1] = 0;
#else
    ULong n;
    char *start;

    n = *src++;
    start = dst;
    while (n--)
        *dst++ = *src++;
    *dst = 0;
    dst = start;
#endif
    return dst;
}

static inline unsigned char *FTC2PStringCopy(unsigned char *dst, const char *src)
{
#if TARGET_OS_MAC && !TARGET_CPU_68K
    ULong n;
    unsigned char *q;
    const unsigned char *p;
    unsigned char c;

    n = -1;
    q = dst;
    p = (const unsigned char *)src - 1;
    while (++n < 0xff && (c = *++p) != 0)
        *++q = c;
    dst[0] = n;
#else
    ULong n;
    int32_t c;
    unsigned char *start;

    n = -1;
    start = dst++;
    while (++n < 0xff && (c = *src++) != 0)
        *dst++ = c;
    dst = start;
    *dst = n;
#endif
    return dst;
}

static inline char *FTP2CString(unsigned char *s)
{
#if TARGET_OS_MAC && !TARGET_CPU_68K
    int32_t n;
    unsigned char *p;

    p = s;
    n = *p + 1;
    while (--n != 0) {
#else
    unsigned char *p = s;
    ULong n = *s;

    while (n--) {
#endif
        *p = p[1];
        p++;
    }
    *p = 0;
    return (char *)s;
}

static inline unsigned char *FTC2PString(char *s)
{
    ULong n;
    int32_t next;
    int32_t c;
    unsigned char *p;

    if ((c = *s) != 0) {
        p = (unsigned char *)s + 1;
        n = 0;
        while (n++ < 254 && (next = *p) != 0) {
            *p++ = c;
            c = next;
        }
        *p = c;
        *s = n;
    }
    return (unsigned char *)s;
}

#if !TARGET_OS_MAC
static inline char *FTString2Upper(char *s)
{
    return String2UpperCopySafe(s, s, -1);
}
#endif

#if TARGET_OS_MAC
static inline unsigned char *PStringCopy(unsigned char *dst, const unsigned char *src)
{
    BlockMoveData(src, dst, src[0] + 1);
    return dst;
}

static inline unsigned char *PStringAppend(unsigned char *dst, const unsigned char *src)
{
    ULong n = src[0] + dst[0] <= 0xff ? src[0] : 0xff - dst[0];

    BlockMoveData(src + 1, dst + dst[0] + 1, n);
    dst[0] += n;
    return dst;
}
#endif

#ifndef MemoryClear
#define MemoryClear(p, n) FTMemoryClear(p, n)
#endif
#define MemoryCopy(d, s, n) FTMemoryCopy(d, s, n)
#define MemoryMove(d, s, n) FTMemoryCopy(d, s, n)
#define StringGetLength(s) FTStringGetLength(s)
#define StringCopy(d, s) FTStringCopy(d, s)
#define StringAppend(d, s) FTStringAppend(d, s)
#define StringCompare(a, b) FTStringCompare(a, b)
#define P2CStringCopy(d, s) FTP2CStringCopy(d, s)
#define C2PStringCopy(d, s) FTC2PStringCopy(d, s)
#define P2CString(s) FTP2CString(s)
#define C2PString(s) FTC2PString(s)
#if !TARGET_OS_MAC
#define String2Upper(s) FTString2Upper(s)
#endif
#endif

#endif
