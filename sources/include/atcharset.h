/* the character sets and the UTF-16 strings */
#ifndef ATCHARSET_H
#define ATCHARSET_H

#include "burgertypes.h"
#include "burgerplat.h"

/* a handle's text, in place */
extern int32_t IndirectNormalizeEncoding(void **handle, const char *charset);
extern int32_t IndirectNormalizeUnicode(void **handle, const char *charset);
extern unsigned char IndirectIsNormalizedEncoding(void **handle);
extern void **IndirectAllocateU2C(void **handle);
extern void **IndirectAllocateC2U(void **handle, unsigned char tag);
extern int32_t IndirectRemoveUnicodeTag(void **handle);

/* the characters of an entity */
extern char EncodingLookupTag(const char *entity);
extern ULong UnicodeLookupTag(const char *entity);

/* strings */
extern ULong UnicodeGetByteCountFromChars(const unsigned short *s, ULong index);
extern unsigned short *UnicodeCopySafe(unsigned short *dst, const unsigned short *src, ULong dstBytes,
                                       ULong maxChars);
extern unsigned short *UnicodeDuplicate(const unsigned short *s);
extern int32_t UnicodeCompareSafe(const unsigned short *a, const unsigned short *b, ULong max);
extern const unsigned short *UnicodeAdvanceCount(const unsigned short *s, ULong count);
extern unsigned short *UnicodeFindDelimiter(const unsigned short *s, const unsigned short *set);
extern char *U2CStringCopySafe(char *dst, const unsigned short *src, ULong dstBytes, ULong maxChars);
extern unsigned short *UTF32_2UStringCopySafe(unsigned short *dst, const ULong *src, ULong dstBytes,
                                              int32_t maxChars);
#ifdef IT_UNICODE
extern unsigned short *C2UStringAppendSafe(unsigned short *dst, const char *src, ULong size, ULong count);
#endif

#endif
