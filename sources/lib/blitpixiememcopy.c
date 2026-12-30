// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* one row, copied */
#include "macport.h"
#include "shipobj.h"

EXTERN_C_BEGIN

#if !TARGET_OS_MAC && NOVA_VER <= 10006
#include "../mac/include/blitpixie.h"
#include "../mac/spriteworld/blitpixieutils.c"
#endif

// FUNCTION: EVNOVA 0x00474350
// MAC: _BlitPixieMemCopy i386 0x000c03d0 ppc 0x000cc0cc
void BlitPixieMemCopy( unsigned char *dst, unsigned char *src, int bytes)
{
	int	i;

	for ( i = 0; i < (bytes >> 2); i++ )
		*((uint32_t *) dst)++ = *((uint32_t *) src)++;
	if ( bytes & 2 )
		*((unsigned short *) dst)++ = *((unsigned short *) src)++;
	if ( bytes & 1 )
		*dst++ = *src++;
}

EXTERN_C_END
