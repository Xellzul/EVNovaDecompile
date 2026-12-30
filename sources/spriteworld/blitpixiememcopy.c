#include "macport.h"
#include "shipobj.h"

// FUNCTION: EVNOVA 0x00474350
void BlitPixieMemCopy( unsigned char *dst, unsigned char *src, int bytes)
{
    int i;

    for ( i = 0; i < (bytes >> 2); i++ )
        *((uint32_t *) dst)++ = *((uint32_t *) src)++;
    if ( bytes & 2 )
        *((unsigned short *) dst)++ = *((unsigned short *) src)++;
    if ( bytes & 1 )
        *dst++ = *src++;
}
