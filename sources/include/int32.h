/* the 32-bit integer names: long to every original compiler, the real fixed-width types to any other */
#ifndef INT32_H
#define INT32_H

#ifndef NOVA_VER
#error "NOVA_VER is not defined" /* 10000*major + 100*minor + patch, on every build's command line */
#endif

/* TARGET_OS_MAC comes from the mac prefix; only zlib's own files do without one */
#if !TARGET_OS_MAC && !defined(_WIN32) && !defined(ZCONF_H) && !defined(_ZLIB_H)
#error "no platform: a mac unit needs its prefix header, which defines TARGET_OS_MAC"
#endif
#if TARGET_OS_MAC && defined(_WIN32)
#error "two platforms: TARGET_OS_MAC is set in a Windows compile"
#endif

/* win 1.0.6 and 1.0.6.1 are both 10006; NOVA_REV is the fourth field of FILEVERSION, 0 or 1 */
#if defined(_WIN32) && NOVA_VER == 10006
#ifndef NOVA_REV
#error "NOVA_REV is not defined"
#endif
#elif defined(NOVA_REV)
#error "NOVA_REV belongs to win 1.0.6 alone"
#endif

#if defined(__MWERKS__)
typedef long          int32_t;
typedef unsigned long uint32_t;
#elif NOVA_VER > 10010
#include <stdint.h>
#define int32_t  long /* Apple gcc's own int32_t is int; long keeps the 1.1.1 code */
#define uint32_t unsigned long
#else
#include <stdint.h>
#endif

/* a name of ours: AmbrosiaTools' calls, Pascal ones up to 1.0.3, which the 68k alone tells apart */
#if TARGET_CPU_68K && NOVA_VER <= 10003
#define AT_FUNC pascal
#else
#define AT_FUNC
#endif

#endif
