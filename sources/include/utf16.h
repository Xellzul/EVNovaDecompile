/* ICU 2.4 (International Components for Unicode, November 2002; the text stays the same up to 3.0):
   the UTF-16 macros this library uses, out of unicode/utf.h and unicode/utf16.h

COPYRIGHT AND PERMISSION NOTICE

Copyright (c) 1995-2002 International Business Machines Corporation and others
All rights reserved.

Permission is hereby granted, free of charge, to any person obtaining a
copy of this software and associated documentation files (the
"Software"), to deal in the Software without restriction, including
without limitation the rights to use, copy, modify, merge, publish,
distribute, and/or sell copies of the Software, and to permit persons
to whom the Software is furnished to do so, provided that the above
copyright notice(s) and this permission notice appear in all copies of
the Software and that both the above copyright notice(s) and this
permission notice appear in supporting documentation.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS
OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT
OF THIRD PARTY RIGHTS. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR
HOLDERS INCLUDED IN THIS NOTICE BE LIABLE FOR ANY CLAIM, OR ANY SPECIAL
INDIRECT OR CONSEQUENTIAL DAMAGES, OR ANY DAMAGES WHATSOEVER RESULTING
FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN ACTION OF CONTRACT,
NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF OR IN CONNECTION
WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.

Except as contained in this notice, the name of a copyright holder
shall not be used in advertising or otherwise to promote the sale, use
or other dealings in this Software without prior written authorization
of the copyright holder. */

#ifndef __UTF16_H__
#define __UTF16_H__

#include "int32.h"

typedef unsigned short uint16_t;

/* Is this code point a surrogate (U+d800..U+dfff)? */
#define U_IS_SURROGATE(c) (((c)&0xfffff800)==0xd800)

/* Does this code unit alone encode a code point (BMP, not a surrogate)? */
#define U16_IS_SINGLE(c) !U_IS_SURROGATE(c)

/* Is this code unit a lead surrogate (U+d800..U+dbff)? */
#define U16_IS_LEAD(c) (((c)&0xfffffc00)==0xd800)

/* Is this code unit a trail surrogate (U+dc00..U+dfff)? */
#define U16_IS_TRAIL(c) (((c)&0xfffffc00)==0xdc00)

/* Is this code unit a surrogate (U+d800..U+dfff)? */
#define U16_IS_SURROGATE(c) U_IS_SURROGATE(c)

/* Assuming c is a surrogate code point (U16_IS_SURROGATE(c)), is it a lead surrogate? */
#define U16_IS_SURROGATE_LEAD(c) (((c)&0x400)==0)

/* Helper constant for U16_GET_SUPPLEMENTARY. */
#define U16_SURROGATE_OFFSET ((0xd800<<10UL)+0xdc00-0x10000)

/* Get a supplementary code point value (U+10000..U+10ffff) from its lead and trail surrogates. */
#define U16_GET_SUPPLEMENTARY(lead, trail) \
    (((lead)<<10UL)+(trail)-U16_SURROGATE_OFFSET)

/* How many 16-bit code units are used to encode this Unicode code point? (1 or 2) */
#define U16_LENGTH(c) ((uint32_t)(c)<=0xffff ? 1 : 2)

/* "Unsafe" macros assume well-formed UTF-16, "safe" ones handle unpaired surrogates and check for
   string boundaries. */

/* Get a code point from a string at a random-access offset, without changing the offset. */
#define U16_GET_UNSAFE(s, i, c) { \
    (c)=(s)[i]; \
    if(U16_IS_SURROGATE(c)) { \
        if(U16_IS_SURROGATE_LEAD(c)) { \
            (c)=U16_GET_SUPPLEMENTARY((c), (s)[(i)+1]); \
        } else { \
            (c)=U16_GET_SUPPLEMENTARY((s)[(i)-1], (c)); \
        } \
    } \
}

/* Get a code point from a string at a code point boundary offset, and advance the offset to the next
   code point boundary. */
#define U16_NEXT_UNSAFE(s, i, c) { \
    (c)=(s)[(i)++]; \
    if(U16_IS_LEAD(c)) { \
        (c)=U16_GET_SUPPLEMENTARY((c), (s)[(i)++]); \
    } \
}

/* The same, "safe". */
#define U16_NEXT(s, i, length, c) { \
    (c)=(s)[(i)++]; \
    if(U16_IS_LEAD(c)) { \
        uint16_t __c2; \
        if((i)<(length) && U16_IS_TRAIL(__c2=(s)[(i)])) { \
            ++(i); \
            (c)=U16_GET_SUPPLEMENTARY((c), __c2); \
        } \
    } \
}

/* Append a code point to a string, overwriting 1 or 2 code units. */
#define U16_APPEND_UNSAFE(s, i, c) { \
    if((uint32_t)(c)<=0xffff) { \
        (s)[(i)++]=(uint16_t)(c); \
    } else { \
        (s)[(i)++]=(uint16_t)(((c)>>10)+0xd7c0); \
        (s)[(i)++]=(uint16_t)(((c)&0x3ff)|0xdc00); \
    } \
}

/* Advance the string offset from one code point boundary to the next. */
#define U16_FWD_1_UNSAFE(s, i) { \
    if(U16_IS_LEAD((s)[(i)++])) { \
        ++(i); \
    } \
}

#endif
