// COMPILE: -opt level=2,intrinsics,space -inline auto,deferred -g -Cpp_exceptions off
// COMPILER: mwccsym2 2.4.7 build 335 + MSL 2001
// COMPILE-WHY: libpng's line
/* the C runtime calls libpng 1.2.7 links privately; the names are guesses */

#include "png.h"
#include "win32.h"
#include "privcrt.h"

// FUNCTION: EVNOVA 0x0054f7d2
void *__libpng_malloc(size_t size)
{
    return size != 0 ? HeapAlloc(GetProcessHeap(), 0, size) : NULL;
}

// FUNCTION: EVNOVA 0x0054f7b9
void __libpng_free(void *ptr)
{
    if (ptr != NULL)
        HeapFree(GetProcessHeap(), 0, ptr);
}

// FUNCTION: EVNOVA 0x0054f797
void *__libpng_memcpy(void *dest, const void *source, size_t len)
{
    unsigned char *d = dest;
    const unsigned char *s = source;

    while (len--)
        *d++ = *s++;
    return dest;
}

// FUNCTION: EVNOVA 0x0054f785
size_t __libpng_strlen(const char *s)
{
    size_t n = 0;

    while (*s++ != '\0')
        n++;
    return n;
}

// FUNCTION: EVNOVA 0x0054f767
char *__libpng_strcpy(char *dest, const char *source)
{
    char *save = dest;

    while ((*dest++ = *source++) != '\0')
        ;
    return save;
}

// FUNCTION: EVNOVA 0x0054f738
int __libpng_memcmp(const void *s1, const void *s2, size_t len)
{
    const unsigned char *p1 = s1;
    const unsigned char *p2 = s2;
    int c1, c2;

    for (len++; --len;)
        if ((c1 = *p1++) != (c2 = *p2++))
            return c1 - c2;
    return 0;
}

// FUNCTION: EVNOVA 0x0054f71b
void *__libpng_memset(void *dest, int c, size_t len)
{
    unsigned char *d = dest;

    while (len--)
        *d++ = (unsigned char)c;
    return dest;
}

/* BUG: the letter rows are short: X-Z are not upper case, and the lower-case run starts at '^'
   (hex digits '^'..'c', letters 'd'..'t') */
static const int pngcrt_ctype[256] = {
    0, 0, 0, 0, 0, 0, 0, 0,
    0, CT_SPACE, CT_SPACE, CT_SPACE, CT_SPACE, CT_SPACE, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    CT_SPACE, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    CT_DIGIT, CT_DIGIT, CT_DIGIT, CT_DIGIT, CT_DIGIT, CT_DIGIT, CT_DIGIT, CT_DIGIT,
    CT_DIGIT, CT_DIGIT, 0, 0, 0, 0, 0, 0,
    0, CT_UXDIG, CT_UXDIG, CT_UXDIG, CT_UXDIG, CT_UXDIG, CT_UXDIG, CT_UPPER,
    CT_UPPER, CT_UPPER, CT_UPPER, CT_UPPER, CT_UPPER, CT_UPPER, CT_UPPER, CT_UPPER,
    CT_UPPER, CT_UPPER, CT_UPPER, CT_UPPER, CT_UPPER, CT_UPPER, CT_UPPER, CT_UPPER,
    0, 0, 0, 0, 0, 0, CT_LXDIG, CT_LXDIG,
    CT_LXDIG, CT_LXDIG, CT_LXDIG, CT_LXDIG, CT_LOWER, CT_LOWER, CT_LOWER, CT_LOWER,
    CT_LOWER, CT_LOWER, CT_LOWER, CT_LOWER, CT_LOWER, CT_LOWER, CT_LOWER, CT_LOWER,
    CT_LOWER, CT_LOWER, CT_LOWER, CT_LOWER, CT_LOWER, 0, 0, 0
};

/* BUG: callers pass a signed char, so bytes 0x80..0xff read the data before the table */
static int pngcrt_isspace(int c) { return (pngcrt_ctype[c] & CT_SPACE) ? 1 : 0; }
static int pngcrt_isdigit(int c) { return (pngcrt_ctype[c] & CT_DIGIT) ? 1 : 0; }

// FUNCTION: EVNOVA 0x0054f596
double __libpng_strtod(const char *s, char **endptr)
{
    double result = 0.0;
    double scale = 0.0;
    int negative;
    int value;
    int digits;

    while (pngcrt_isspace(*s))
        s++;
    negative = 0;
    if (*s == '+')
        s++;
    else if (*s == '-') {
        s++;
        negative = 1;
    }

    value = digits = 0;
    scale = 1.0;
    while (pngcrt_isdigit(*s)) {
        value = value * 10 + (*s - '0');
        if (value != 0 || digits != 0)
            digits++;
        s++;
    }
    result = value;

    /* BUG: leading zeros are not counted, so "0.05" reads 0.5 */
    if (*s == '.') {
        s++;
        value = digits = 0;
        scale = 1.0;
        while (pngcrt_isdigit(*s)) {
            value = value * 10 + (*s - '0');
            if (value != 0 || digits != 0)
                digits++;
            s++;
        }
        while (digits--)
            scale *= 10.0;
        result += value / scale;
    }
    if (negative)
        result = -result;

    if (*s == 'e' || *s == 'E') {
        s++;
        negative = 0;
        if (*s == '+')
            s++;
        else if (*s == '-') {
            s++;
            negative = 1;
        }
        value = digits = 0;
        scale = 1.0;
        while (pngcrt_isdigit(*s)) {
            value = value * 10 + (*s - '0');
            if (value != 0 || digits != 0)
                digits++;
            s++;
        }
        while (value--)
            scale *= 10.0;
        if (negative)
            result /= scale;
        else
            result *= scale;
    }

    *endptr = (char *)s;
    return result;
}

// FUNCTION: EVNOVA 0x0054f58b
int __libpng_abs(int x)
{
    return x < 0 ? -x : x;
}
