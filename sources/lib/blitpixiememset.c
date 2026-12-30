// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* one row, filled */
#include "macport.h"
#include "shipobj.h"

#if !TARGET_OS_MAC
short gBlitPixieProcessorType;
#endif

EXTERN_C_BEGIN

#if !TARGET_OS_MAC && NOVA_VER <= 10006
// WIN106: 0x004bba00
void BlitPixieGetProcessorType(void)
{
	gBlitPixieProcessorType = 0;
}
#endif

// FUNCTION: EVNOVA 0x00474410
// MAC: _BlitPixieMemSet i386 0x000c0452 ppc 0x000cc158
void BlitPixieMemSet( unsigned char *dst, uint32_t value, int bytes )
{
	int	i;

#if !TARGET_OS_MAC && NOVA_VER <= 10006
	for ( i = bytes >> 2; i != 0; i-- )
#else
	for ( i = 0; i < (bytes >> 2); i++ )
#endif
		*((uint32_t *) dst)++ = value;
	if ( bytes & 2 )
		*((unsigned short *) dst)++ = value;
	if ( bytes & 1 )
		*dst++ = value;
}

EXTERN_C_END
