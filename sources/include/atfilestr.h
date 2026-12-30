/* the platform library's memory and string functions, expanded in place */
#ifndef ATFILESTR_H
#define ATFILESTR_H

#include <string.h>
#include "burgertypes.h"

static inline void FTMemoryCopy(void *dst, const void *src, ULong n)
{
    if (n)
        memmove(dst, src, n);
}

static inline void FTMemoryClear(void *p, ULong n)
{
    memset(p, 0, n);
}

static inline ULong FTStringGetLength(const char *s)
{
    ULong n = -1;

    do {
        n++;
    } while (*s++ != 0);
    return n;
}

static inline char *FTStringCopy(char *dst, const char *src)
{
    char *start;

    start = dst;
    while ((*dst++ = *src++) != 0)
        ;
    dst = start;
    return dst;
}

static inline char *FTStringAppend(char *dst, const char *src)
{
    char *start;

    start = dst;
    while (*dst++ != 0)
        ;
    dst--;
    while ((*dst++ = *src++) != 0)
        ;
    dst = start;
    return dst;
}

static inline int32_t FTStringCompare(const char *a, const char *b)
{
    ULong ca;
    ULong cb;
    const unsigned char *s1;
    const unsigned char *s2;

    s1 = (const unsigned char *)a;
    s2 = (const unsigned char *)b;
    while ((ca = *s1++) == (cb = *s2++)) {
        if (ca == 0)
            return 0;
    }
    return ca < cb ? (signed char)-1 : (signed char)1;
}

static inline char *FTP2CStringCopy(char *dst, const unsigned char *src)
{
    ULong n;
    char *start;

    n = *src++;
    start = dst;
    while (n--)
        *dst++ = *src++;
    *dst = 0;
    dst = start;
    return dst;
}

static inline unsigned char *FTC2PStringCopy(unsigned char *dst, const char *src)
{
    ULong n;
    int32_t c;
    unsigned char *start;

    n = -1;
    start = dst++;
    while (++n < 0xff && (c = *src++) != 0)
        *dst++ = c;
    dst = start;
    *dst = n;
    return dst;
}

static inline char *FTP2CString(unsigned char *s)
{
    unsigned char *p = s;
    ULong n = *s;

    while (n--) {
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

static inline char *FTString2Upper(char *s)
{
    return String2UpperCopySafe(s, s, -1);
}

#endif
