/* a row added over what is there, by OR: 16 and 32 bits */
#include "macport.h"
#include "shipobj.h"

// FUNCTION: EVNOVA 0x00473b60
void BlitPixieAddOverCopy(unsigned char *dst, unsigned char *src,
                  int bytes)
{
    int i;
    uint32_t *srcTemp;
    uint32_t *dstTemp;

    srcTemp = (uint32_t *)src;
    dstTemp = (uint32_t *)dst;
    for (i = 0; i < (bytes >> 2); i++) {
        *dstTemp++ = *dstTemp | *srcTemp++;
    }

    src = (unsigned char *)srcTemp;
    dst = (unsigned char *)dstTemp;

    if (bytes & 2) {
        unsigned short *wordSrc = (unsigned short *)src,
                       *wordDst = (unsigned short *)dst;

        *wordDst++ = *wordDst | *wordSrc++;
    }

    /* BUG: src and dst stand before the short still, so a width of 4n+3 re-ORs its low byte */
    if (bytes & 1) {
        unsigned char *byteSrc = (unsigned char *)src,
                      *byteDst = (unsigned char *)dst;

        *byteDst++ = *byteDst | *byteSrc++;
    }
}
