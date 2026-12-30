/* a row laid over what is there: 8 bits, by table */
#include "macport.h"
#include "shipobj.h"
#include "spriteworld.h"

// FUNCTION: EVNOVA 0x00473c20
void BlitPixieTranslucentCopy8(unsigned char *dst, unsigned char *src,
                               int bytes)
{
    int i;
    unsigned char *srcTemp;
    unsigned char *dstTemp;

    srcTemp = src;
    dstTemp = dst;
    for (i = 0; i < bytes; i++) {
        *dstTemp = alphaTable[alpha][*srcTemp++][*dstTemp];
        dstTemp++;
    }
}
