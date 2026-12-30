/* AmbrosiaTools' memory calls on the Mac: the Toolbox's in place of the C library's; after burger.h */
#ifndef MEMORYMAC_H
#define MEMORYMAC_H

#if TARGET_API_MAC_CARBON && !defined(AT_DEBUG)
#define MemoryClear(p, n) BlockZero(p, n)
#endif
#define memset(p, c, n) MemoryClear(p, n)
#define memmove(d, s, n) BlockMoveData(s, d, n)
#define memcpy(d, s, n) BlockMoveData(s, d, n)

#endif
