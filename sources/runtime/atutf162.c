// COMPILE: -opt level=2,intrinsics,space -enum min -align 8 -Cpp_exceptions off
// COMPILER: mwccsym2 2.4.7 build 335 + MSL 2001
// COMPILE-WHY: AmbrosiaTools' line
/* the UTF-16 helpers, and UTF-8, UTF-16 and UTF-32 into one another */
/* _unicode_findmatch, unicode_strpbrk, unicode_strspn, unicode_strtok_r and the fix-up of the surrogates in
   unicode_strncmp are ICU 2.4's: Copyright (C) 1998-2001, International Business Machines Corporation
   and others. All Rights Reserved. The permission notice is in utf16.h. */

#include "burgertypes.h"
#include "burgerplat.h"
#include "burger.h"
#include "ambrosia.h"
#include "atfold.h"
#include "utf16.h"
#include "ustring.h"

#define kDeseretLower       0x10428
#define kDeseretUpper       0x10400
#define kDeseretCount       39
#define kDeseretDelta       40

// FUNCTION: EVNOVA 0x0052c0be
ULong unicode_bytecount(const unsigned short *s)
{
    ULong n;

    n = 0;
    while (*s != 0) {
        s++;
        n += 2;
    }
    return n;
}

// FUNCTION: EVNOVA 0x0052c0d3
ULong unicode_charcount(const unsigned short *s)
{
    ULong n;
    unsigned short c;

    n = 0;
    while ((c = *s++) != 0) {
        n++;
        if (U16_IS_LEAD(c) && U16_IS_TRAIL(*s))
            s++;
    }
    return n;
}

// FUNCTION: EVNOVA 0x0052c111
ULong unicode_bytecount_limit(const unsigned short *s, ULong index)
{
    const unsigned short *p;
    unsigned short c;

    p = s;
    while (index-- && (c = *p++) != 0) {
        if (U16_IS_LEAD(c) && U16_IS_TRAIL(*p))
            p++;
    }
    return (p - s) * sizeof(unsigned short);
}

// FUNCTION: EVNOVA 0x0052c167
ULong unicode_charcount_limit(const unsigned short *s, ULong bytes)
{
    ULong n;
    unsigned short c;

    n = 0;
    while (bytes != 0 && (c = *s++) != 0) {
        bytes -= sizeof(unsigned short);
        n++;
        if (U16_IS_LEAD(c) && U16_IS_TRAIL(*s)) {
            bytes -= sizeof(unsigned short);
            s++;
        }
    }
    return n;
}

// FUNCTION: EVNOVA 0x0052c1b5
unsigned short *unicode_strcpy(unsigned short *dst, const unsigned short *src)
{
    unsigned short *d;

    d = dst;
    while ((*d++ = *src++) != 0)
        ;
    return dst;
}

// FUNCTION: EVNOVA 0x0052c1de
int32_t unicode_strncmp(const unsigned short *s1, ULong length1, const unsigned short *s2, ULong length2)
{
    const unsigned short *start1, *start2, *limit1, *limit2;
    unsigned short c1, c2;

    /* setup for fix-up */
    start1 = s1;
    start2 = s2;

    /* compare identical prefixes - they do not need to be fixed up */
    if (length1 == -1 && length2 == -1) {
        /* strcmp style, both NUL-terminated */
        if (s1 == s2)
            return 0;

        while ((c1 = *s1) == (c2 = *s2)) {
            if (c1 == 0)
                return 0;
            ++s1;
            ++s2;
        }

        /* setup for fix-up */
        limit1 = limit2 = 0;
    } else {
        /* memcmp/UnicodeString style, both length-specified */
        int32_t lengthResult;

        if (length1 == -1)
            length1 = unicode_bytecount(s1);
        if (length2 == -1)
            length2 = unicode_bytecount(s2);

        /* limit1 = start1 + min(length1, length2) */
        if (length1 < length2) {
            lengthResult = -1;
            limit1 = start1 + length1;
        } else if (length1 > length2) {
            lengthResult = 1;
            limit1 = start1 + length2;
        } else {
            lengthResult = 0;
            limit1 = start1 + length1;
        }

        if (s1 == s2)
            return lengthResult;

        while (s1 < limit1 && (c1 = *s1) == (c2 = *s2)) {
            if (c1 == 0)
                break;
            ++s1;
            ++s2;
        }
        if (s1 == limit1)
            return lengthResult;

        /* setup for fix-up */
        limit1 = start1 + length1;
        limit2 = start2 + length2;
    }

    /* if both values are in or above the surrogate range, fix them up */
    if (c1 >= 0xd800 && c2 >= 0xd800) {
        /* subtract 0x2800 from BMP code points to make them smaller than supplementary ones */
        if ((c1 <= 0xdbff && (s1 + 1) != limit1 && U16_IS_TRAIL(*(s1 + 1))) ||
            (U16_IS_TRAIL(c1) && start1 != s1 && U16_IS_LEAD(*(s1 - 1)))) {
            /* part of a surrogate pair, leave >=d800 */
        } else {
            /* BMP code point - may be surrogate code point - make <d800 */
            c1 -= 0x2800;
        }

        if ((c2 <= 0xdbff && (s2 + 1) != limit2 && U16_IS_TRAIL(*(s2 + 1))) ||
            (U16_IS_TRAIL(c2) && start2 != s2 && U16_IS_LEAD(*(s2 - 1)))) {
            /* part of a surrogate pair, leave >=d800 */
        } else {
            /* BMP code point - may be surrogate code point - make <d800 */
            c2 -= 0x2800;
        }
    }

    /* now c1 and c2 are in UTF-32-compatible order */
    return (int32_t)c1 - (int32_t)c2;
}

/* the index of the first unit in `set', with inSet 0 of the first outside it; -1 - length if there is none */
// FUNCTION: EVNOVA 0x0052c381
int32_t _unicode_findmatch(const unsigned short *string, const unsigned short *matchSet, int32_t polarity)
{
    int32_t matchLen, matchBMPLen, strItr, matchItr;
    ULong stringCh, matchCh;
    unsigned short c, c2;

    /* first part of matchSet contains only BMP code points */
    matchBMPLen = 0;
    while ((c = matchSet[matchBMPLen]) != 0 && U16_IS_SINGLE(c)) {
        ++matchBMPLen;
    }

    /* second part of matchSet contains BMP and supplementary code points */
    matchLen = matchBMPLen;
    while (matchSet[matchLen] != 0) {
        ++matchLen;
    }

    for (strItr = 0; (c = string[strItr]) != 0;) {
        ++strItr;
        if (U16_IS_SINGLE(c)) {
            if (polarity) {
                for (matchItr = 0; matchItr < matchLen; ++matchItr) {
                    if (c == matchSet[matchItr]) {
                        return strItr - 1; /* one matches */
                    }
                }
            } else {
                for (matchItr = 0; matchItr < matchLen; ++matchItr) {
                    if (c == matchSet[matchItr]) {
                        goto endloop;
                    }
                }
                return strItr - 1; /* none matches */
            }
        } else {
            /*
             * No need to check for string length before U16_IS_TRAIL
             * because c2 could at worst be the terminating NUL.
             */
            if (U16_IS_SURROGATE_LEAD(c) && U16_IS_TRAIL(c2 = string[strItr])) {
                ++strItr;
                stringCh = U16_GET_SUPPLEMENTARY(c, c2);
            } else {
                stringCh = c; /* unpaired trail surrogate */
            }

            if (polarity) {
                for (matchItr = matchBMPLen; matchItr < matchLen;) {
                    U16_NEXT(matchSet, matchItr, matchLen, matchCh);
                    if (stringCh == matchCh) {
                        return strItr - U16_LENGTH(stringCh); /* one matches */
                    }
                }
            } else {
                for (matchItr = matchBMPLen; matchItr < matchLen;) {
                    U16_NEXT(matchSet, matchItr, matchLen, matchCh);
                    if (stringCh == matchCh) {
                        goto endloop;
                    }
                }
                return strItr - U16_LENGTH(stringCh); /* none matches */
            }
        }
endloop:
        /* wish C had continue with labels like Java... */;
    }

    /* Didn't find it. */
    return -strItr - 1;
}

// FUNCTION: EVNOVA 0x0052c54a
unsigned short *unicode_strpbrk(const unsigned short *string, const unsigned short *matchSet)
{
    int32_t index = _unicode_findmatch(string, matchSet, true);

    if (index >= 0)
        return (unsigned short *)string + index;
    else
        return 0;
}

int32_t unicode_strspn(const unsigned short *string, const unsigned short *matchSet)
{
    int32_t index = _unicode_findmatch(string, matchSet, false);

    if (index >= 0)
        return index;
    else
        return -index - 1; /* the length of string */
}

unsigned short *unicode_strtok_r(unsigned short *src, const unsigned short *delim, unsigned short **saveState)
{
    unsigned short *tokSource;
    unsigned short *nextToken;
    ULong nonDelimIdx;

    /* If saveState is NULL, the user messed up. */
    if (src != 0) {
        tokSource = src;
        *saveState = src; /* Set to "src" in case there are no delimiters */
    } else if (*saveState) {
        tokSource = *saveState;
    } else {
        /* src == NULL && *saveState == NULL */
        /* This shouldn't happen. We already finished tokenizing. */
        return 0;
    }

    /* Skip initial delimiters */
    nonDelimIdx = unicode_strspn(tokSource, delim);
    tokSource = &tokSource[nonDelimIdx];

    if (*tokSource) {
        nextToken = unicode_strpbrk(tokSource, delim);
        if (nextToken != 0) {
            /* Create a token */
            *(nextToken++) = 0;
            *saveState = nextToken;
            return tokSource;
        } else if (*saveState) {
            /* Return the last token */
            *saveState = 0;
            return tokSource;
        }
    } else {
        /* No tokens were found. Only delimiters were left. */
        *saveState = 0;
    }
    return 0;
}

int32_t unicode_isdigit(ULong c)
{
    return c >= '0' && c <= '9';
}

int32_t unicode_char2digit(ULong c)
{
    return c >= '0' && c <= '9' ? c - '0' : 0;
}

ULong unicode_digit2char(int32_t digit, int32_t base)
{
    if (base > 36 || digit >= base)
        return 0;
    return digit <= 9 ? digit + '0' : digit + 'A' - 10;
}

typedef struct FoldRange {
    ULong first;
    unsigned char count;
    unsigned char stride;
    short delta;
} FoldRange;

// FUNCTION: EVNOVA 0x0052c56c
ULong _unicode_tocase(ULong c, const unsigned short *table, ULong n)
{
    FoldRange range;
    ULong lo;
    ULong mid;
    ULong hi;

    if ((c >= 0x2500 && c <= 0xfeff) || (c >= 0x600 && c <= 0x1dff) ||
        (c >= 0x2000 && c <= 0x20ff) || (c >= 0x2200 && c <= 0x23ff))
        return c;
    lo = 0;
    hi = n - 1;
    for (mid = -1; lo <= hi; mid = -1) {
        mid = (lo + hi) >> 1;
        range.first = table[mid * kFoldWords];
        if (c < range.first) {
            hi = mid - 1;
            continue;
        }
        range.count = table[mid * kFoldWords + 1] >> 8;
        if (c > range.first + range.count) {
            lo = mid + 1;
            continue;
        }
        range.stride = table[mid * kFoldWords + 1];
        range.delta = table[mid * kFoldWords + 2];
        break;
    }
    if (mid == -1) {
        if (table == gToUpper) {
            range.first = kDeseretLower;
            range.count = kDeseretCount;
            range.stride = 1;
            range.delta = -kDeseretDelta;
        } else {
            range.first = kDeseretUpper;
            range.count = kDeseretCount;
            range.stride = 1;
            range.delta = kDeseretDelta;
        }
        if (c >= range.first && c <= range.first + range.count)
            mid = 0;
    }
    if (mid == -1)
        return c;
    if (range.count == 0)
        return c + range.delta;
    if (!((c - range.first) % range.stride))
        return c + range.delta;
    return c;
}

// FUNCTION: EVNOVA 0x0052c6bd
ULong unicode_toupper(ULong c)
{
    if (c <= kAsciiMax) {
        if (c >= 'a' && c <= 'z')
            c += 'A' - 'a';
        return c;
    }
    return _unicode_tocase(c, gToUpper, kUpperRangeCount);
}

#define kBadCharMark 0x13

/* These go on behind an illegal character, which ConvertUTF stops at, and put kBadCharMark in its place. */

/* the bytes needed: a conversion to address 0 only counts */
// FUNCTION: EVNOVA 0x0052c6e5
ULong count_UTF8_to_UTF16(const unsigned char *s, ULong limit)
{
    const unsigned char *src;
    const unsigned char *srcEnd;
    unsigned short *d;
    unsigned short *end;
    ULong budget;

    src = s;
    srcEnd = (const unsigned char *)-1;
    d = 0;
    end = (unsigned short *)-1;
    budget = -1;
    if (limit != -1) {
        limit -= limit % sizeof(unsigned short);
        end = d + limit / sizeof(unsigned short) - 1;
    }
    while (ConvertUTF8toUTF16(&src, srcEnd, &d, end, &budget, kStrictConversion) == kSourceIllegal) {
        src++;
        d++; /* BUG: d is no longer 0: the next call writes at that address */
        budget--;
    }
    return (ULong)d;
}

// FUNCTION: EVNOVA 0x0052c753
ULong count_UTF16_to_UTF8(const unsigned short *s, ULong limit)
{
    const unsigned short *src;
    const unsigned short *srcEnd;
    unsigned char *d;
    unsigned char *end;
    ULong budget;

    src = s;
    srcEnd = (const unsigned short *)-1;
    d = 0;
    end = (unsigned char *)-1;
    budget = -1;
    if (limit != -1) {
        limit -= limit % sizeof(unsigned char);
        end = d + limit / sizeof(unsigned char) - 1;
    }
    while (ConvertUTF16toUTF8(&src, srcEnd, &d, end, &budget, kStrictConversion) == kSourceIllegal) {
        src++;
        d++; /* BUG: d is no longer 0: the next call writes at that address */
        budget--;
    }
    return (ULong)d;
}

// FUNCTION: EVNOVA 0x0052c7b7
unsigned short *convert_UTF8_to_UTF16(unsigned short *dst, const unsigned char *src, ULong dstBytes,
                             ULong budget, int32_t terminate)
{
    const unsigned char *s;
    const unsigned char *sEnd;
    unsigned short *d;
    unsigned short *end;

    s = src;
    sEnd = (const unsigned char *)-1;
    d = dst;
    end = (unsigned short *)-1;
    if (dstBytes != -1) {
        dstBytes -= dstBytes % sizeof(unsigned short);
        end = dst + dstBytes / sizeof(unsigned short);
        if (terminate != 0)
            end--;
    }
    while (ConvertUTF8toUTF16(&s, sEnd, &d, end, &budget, kStrictConversion) == kSourceIllegal) {
        s++;
        *d++ = kBadCharMark; /* BUG: end is not tested: one past the buffer */
        budget--;
    }
    if (terminate != 0)
        *d = 0;
    return dst;
}

// FUNCTION: EVNOVA 0x0052c842
unsigned char *convert_UTF16_to_UTF8(unsigned char *dst, const unsigned short *src, ULong dstBytes,
                            ULong budget, int32_t terminate)
{
    const unsigned short *s;
    const unsigned short *sEnd;
    unsigned char *d;
    unsigned char *end;

    s = src;
    sEnd = (const unsigned short *)-1;
    d = dst;
    end = (unsigned char *)-1;
    if (dstBytes != -1) {
        dstBytes -= dstBytes % sizeof(unsigned char);
        end = dst + dstBytes / sizeof(unsigned char);
        if (terminate != 0)
            end--;
    }
    while (ConvertUTF16toUTF8(&s, sEnd, &d, end, &budget, kStrictConversion) == kSourceIllegal) {
        s++;
        *d++ = kBadCharMark; /* BUG: end is not tested: one past the buffer */
        budget--;
    }
    if (terminate != 0)
        *d = 0;
    return dst;
}

ULong count_UTF32_to_UTF16(const ULong *s, ULong limit)
{
    const ULong *src;
    const ULong *srcEnd;
    unsigned short *d;
    unsigned short *end;
    ULong budget;

    src = s;
    srcEnd = (const ULong *)-1;
    d = 0;
    end = (unsigned short *)-1;
    budget = -1;
    if (limit != -1) {
        limit -= limit % sizeof(unsigned short);
        end = d + limit / sizeof(unsigned short) - 1;
    }
    while (ConvertUTF32toUTF16(&src, srcEnd, &d, end, &budget, kStrictConversion) == kSourceIllegal) {
        src++;
        d++; /* BUG: d is no longer 0: the next call writes at that address */
        budget--;
    }
    return (ULong)d;
}

// FUNCTION: EVNOVA 0x0052c8c1
unsigned short *convert_UTF32_to_UTF16(unsigned short *dst, const ULong *src, ULong dstBytes,
                             ULong budget, int32_t terminate)
{
    const ULong *s;
    const ULong *sEnd;
    unsigned short *d;
    unsigned short *end;

    s = src;
    sEnd = (const ULong *)-1;
    d = dst;
    end = (unsigned short *)-1;
    if (dstBytes != -1) {
        dstBytes -= dstBytes % sizeof(unsigned short);
        end = dst + dstBytes / sizeof(unsigned short);
        if (terminate != 0)
            end--;
    }
    while (ConvertUTF32toUTF16(&s, sEnd, &d, end, &budget, kStrictConversion) == kSourceIllegal) {
        s++;
        *d++ = kBadCharMark;
        budget--;
    }
    if (terminate != 0)
        *d = 0;
    return dst;
}
