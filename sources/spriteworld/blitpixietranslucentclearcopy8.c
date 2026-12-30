/* one row that leaves the pixels of one colour out: 8 bits */
#include "macport.h"
#include "shipobj.h"

// FUNCTION: EVNOVA 0x00473dc0
void BlitPixieTranslucentClearCopy8(unsigned char *dst,
        unsigned char *src, int bytes, unsigned char clearValue)
{
    int i;
    unsigned char *srcTemp;
    unsigned char *dstTemp;

    srcTemp = src;
    dstTemp = dst;
    for (i = 0; i < bytes; i++) {
        if (*srcTemp != clearValue)
            *dstTemp = *srcTemp;

        dstTemp++;
        srcTemp++;
    }
}
