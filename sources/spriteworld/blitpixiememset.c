#include "macport.h"
#include "shipobj.h"

short gBlitPixieProcessorType;

// FUNCTION: EVNOVA 0x00474410
void BlitPixieMemSet( unsigned char *dst, uint32_t value, int bytes )
{
    int i;

    for ( i = 0; i < (bytes >> 2); i++ )
        *((uint32_t *) dst)++ = value;
    if ( bytes & 2 )
        *((unsigned short *) dst)++ = value;
    if ( bytes & 1 )
        *dst++ = value;
}
