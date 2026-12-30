/* the UTF-16 string functions: counts of units, of characters and of bytes, and ICU's */
#ifndef USTRING_H
#define USTRING_H

#include "burgertypes.h"

ULong unicode_bytecount(const unsigned short *s);
ULong unicode_charcount(const unsigned short *s);
ULong unicode_bytecount_limit(const unsigned short *s, ULong index);
ULong unicode_charcount_limit(const unsigned short *s, ULong bytes);
unsigned short *unicode_strcpy(unsigned short *dst, const unsigned short *src);
int32_t unicode_strncmp(const unsigned short *s1, ULong length1, const unsigned short *s2, ULong length2);
unsigned short *unicode_strpbrk(const unsigned short *string, const unsigned short *matchSet);
int32_t unicode_strspn(const unsigned short *string, const unsigned short *matchSet);
unsigned short *unicode_strtok_r(unsigned short *src, const unsigned short *delim,
                                 unsigned short **saveState);
int32_t unicode_isdigit(ULong c);
int32_t unicode_char2digit(ULong c);
ULong unicode_digit2char(int32_t digit, int32_t base);

#endif
