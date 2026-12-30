/* IJG libjpeg 6b jconfig.vc (Microsoft Visual C++ on Windows), or on the mac jconfig.mac (CodeWarrior on
   Apple Macintosh), the configuration each exe was built with, plus NO_GETENV (install.doc); licence in
   jpeglib.h; altered: comments and other builds' #if branches removed */
#include "int32.h"
#define HAVE_PROTOTYPES
#define HAVE_UNSIGNED_CHAR
#define HAVE_UNSIGNED_SHORT

#undef CHAR_IS_UNSIGNED
#define HAVE_STDDEF_H
#define HAVE_STDLIB_H
#undef NEED_BSD_STRINGS
#undef NEED_SYS_TYPES_H
#undef NEED_FAR_POINTERS
#undef NEED_SHORT_EXTERNAL_NAMES
#undef INCOMPLETE_TYPES_BROKEN

#if !TARGET_OS_MAC
#ifndef __RPCNDR_H__
typedef unsigned char boolean;
#endif
#define HAVE_BOOLEAN
#endif

#ifdef JPEG_INTERNALS

#undef RIGHT_SHIFT_IS_UNSIGNED

#if TARGET_OS_MAC
#define USE_MAC_MEMMGR

#define ALIGN_TYPE int32_t
#endif

#define NO_GETENV

#endif
