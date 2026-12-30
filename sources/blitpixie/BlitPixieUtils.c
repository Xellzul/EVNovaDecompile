/* the processor type, and single rows of pixels */
#pragma optimization_level 4 /* gcc obeys it: this file is compiled with -O4 */
#include "spriteworld.h"
#include "blitpixie.h"

short gBlitPixieProcessorType = kUnknownProcessor;

// i386 0x000c02d0 ppc 0x000cbf20
unsigned long BlitPixieVersion( void )
{
    return BLITPIXIE_VERSION_NUM;
}

// i386 0x000c02da ppc 0x000cbf2c
void BlitPixieVersionString( char string[BLITPIXIE_VERSION_STRINGLEN] )
{
    char    *p,*version = BLITPIXIE_VERSION_STRING;

    for ( p = version; *p; *string++ = *p++ ) /* BUG: the zero is not copied */
        {}
}

// i386 0x000c02fe ppc 0x000cbf64
void BlitPixieGetProcessorType(void)
{
    OSErr       err;
    long        response;
    short       processor;

    err = Gestalt(gestaltSysArchitecture,&response);
    if ( err != noErr )
        return;

    if ( response == gestalt68k )
    {
        err = Gestalt(gestaltProcessorType,&response);
        if ( err != noErr )
            return;

        switch (response)
        {
            case gestalt68000:      processor = k68000;     break;
            case gestalt68010:      processor = k68010;     break;
            case gestalt68020:      processor = k68020;     break;
            case gestalt68030:      processor = k68030;     break;
            case gestalt68040:      processor = k68040;     break;
            default:                return;
        }
    }
    else if ( response == gestaltPowerPC )
    {
        err = Gestalt(gestaltNativeCPUtype,&response);
        if ( err != noErr )
            return;

        switch (response)
        {
            case gestaltCPU601:     processor = k601;       break;
            case gestaltCPU603:     processor = k603;       break;
            case gestaltCPU603e:
            case gestaltCPU603ev:
                                    processor = k603;       break;

            case gestaltCPU604:
            case gestaltCPU604e:
            case gestaltCPU604ev:
                                    processor = k604;       break;
            case gestaltCPU750:
                                    processor = kG3;        break;

            default:                return;
        }
    }

    gBlitPixieProcessorType = processor;
}

/* one row, copied */
// i386 0x000c03d0 ppc 0x000cc0cc
void BlitPixieMemCopy( unsigned char *dst, unsigned char *src, int bytes)
{
    int i;

    for ( i = 0; i < (bytes >> 2); i++ )
        *((unsigned long *) dst)++ = *((unsigned long *) src)++;
    if ( bytes & 2 )
        *((unsigned short *) dst)++ = *((unsigned short *) src)++;
    if ( bytes & 1 )
        *dst++ = *src++;
}

/* one row, filled */
// i386 0x000c0452 ppc 0x000cc158
void BlitPixieMemSet( unsigned char *dst, unsigned long value, int bytes )
{
    int i;

    for ( i = 0; i < (bytes >> 2); i++ )
        *((unsigned long *) dst)++ = value;
    if ( bytes & 2 )
        *((unsigned short *) dst)++ = value;
    if ( bytes & 1 )
        *dst++ = value;
}

// i386 0x000c04a1 ppc 0x000cc1c0
void BlitPixieDrawTranslucentColor(unsigned char *dst, unsigned long color, long bytes, unsigned long alpha)
{
    unsigned long *lp = (unsigned long *)dst;
    long i;
    unsigned long pixel, d;

    for (i = 0; i < (bytes >> 2); i++) {
        d = *lp;
        pixel = SW_RED(d, alpha);
        pixel |= SW_RED(color, alpha) | SW_GREEN(color, alpha) | SW_BLUE(color, alpha); /* BUG: both halves take alpha */
        pixel |= SW_GREEN(d, alpha);
        pixel |= SW_BLUE(d, alpha);
        *lp++ = pixel;
    }
    dst = (unsigned char *)lp;

    if (bytes & 2) {
        pixel = SW_RED(color, alpha) | SW_GREEN(color, alpha) | SW_BLUE(color, alpha);
        pixel |= SW_RED(*(unsigned short *)dst, alpha);
        pixel |= SW_GREEN(*(unsigned short *)dst, alpha);
        pixel |= SW_BLUE(*(unsigned short *)dst, alpha);
        ((unsigned short *)dst)[1] = ((unsigned short *)dst)[0] = pixel; /* BUG: two shorts where one is left */
        dst += 4;
    }

    if (bytes & 1) {
        pixel = SW_RED(color, alpha) | SW_GREEN(color, alpha) | SW_BLUE(color, alpha);
        pixel |= SW_RED(*dst, alpha);
        pixel |= SW_GREEN(*dst, alpha);
        pixel |= SW_BLUE(*dst, alpha);
        *dst = pixel;
    }
}
