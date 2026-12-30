/* the C-runtime calls the exe's libpng links privately, as win's pngcrt.c. Not public libpng text; its
   licence is libpng's */

#include <stddef.h>
#include <MacMemory.h>

#define CT_SPACE  1L
#define CT_DIGIT  2L
#define CT_UXDIG  4L    /* A-F */
#define CT_UPPER  8L    /* G-Z */
#define CT_LXDIG  16L   /* a-f */
#define CT_LOWER  32L   /* g-z */

void *__libpng_malloc(size_t size);
void __libpng_free(void *ptr);
void *__libpng_memcpy(void *dest, const void *source, size_t len);
size_t __libpng_strlen(const char *s);
char *__libpng_strcpy(char *dest, const char *source);
int __libpng_memcmp(const void *s1, const void *s2, size_t len);
void *__libpng_memset(void *dest, int c, size_t len);
double __libpng_strtod(const char *s, char **endptr);
int __libpng_abs(int x);
int __libpng_isdigit(int c);
int __libpng_isspace(int c);

void *__libpng_malloc(size_t size)
{
    return size ? NewPtr(size) : NULL;
}

void __libpng_free(void *ptr)
{
    if (ptr != NULL)
        DisposePtr(ptr);
}

void *__libpng_memcpy(void *dest, const void *source, size_t len)
{
    BlockMoveData(source, dest, len);
    return dest;
}

size_t __libpng_strlen(const char *s)
{
    size_t n = 0;

    while (*s++ != '\0')
        n++;
    return n;
}

char *__libpng_strcpy(char *dest, const char *source)
{
    char *save = dest;

    while ((*dest++ = *source++) != '\0')
        ;
    return save;
}

int __libpng_memcmp(const void *s1, const void *s2, size_t len)
{
    const unsigned char *p1 = s1;
    const unsigned char *p2 = s2;
    unsigned int c1, c2;

    for (len++; --len;)
        if ((c1 = *p1++) != (c2 = *p2++))
            return c1 - c2;
    return 0;
}

void *__libpng_memset(void *dest, int c, size_t len)
{
    char *d = dest;

    while (len--)
        *d++ = c;
    return dest;
}

static int pngcrt_ctype[256] = {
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
    CT_LOWER, CT_LOWER, CT_LOWER, CT_LOWER, CT_LOWER, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0
};

double __libpng_strtod(const char *s, char **endptr)
{
    double result = 0.0;
    double scale = 0.0;
    int value;
    int digits;
    int negative;

    while (__libpng_isspace(*s))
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
    while (__libpng_isdigit(*s)) {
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
        while (__libpng_isdigit(*s)) {
            value = value * 10 + (*s - '0');
            if (value != 0 || digits != 0)
                digits++;
            s++;
        }
        while (digits--)
            scale *= 10.0;
        result += (double)value / scale;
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
        while (__libpng_isdigit(*s)) {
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

int __libpng_abs(int x)
{
    return x < 0 ? -x : x;
}

/* BUG: callers pass a signed char, so bytes 0x80..0xff read the data before the table */
int __libpng_isdigit(int c)
{
    return (pngcrt_ctype[c] & CT_DIGIT) ? 1 : 0;
}

int __libpng_isspace(int c)
{
    return (pngcrt_ctype[c] & CT_SPACE) ? 1 : 0;
}
