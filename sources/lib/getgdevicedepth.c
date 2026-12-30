// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* how many bits a pixel of the screen has */
#include "macport.h"

#if TARGET_OS_MAC || NOVA_VER > 10006
short gOldEventMask;
short gOldMBarHeight;
RgnHandle gOldVisRgn = NULL;
RgnHandle gUpdateRgn = NULL;
Boolean gControlStripWasVisible = false;
#else
Boolean gControlStripWasVisible;
#endif

EXTERN_C_BEGIN

// FUNCTION: EVNOVA 0x0047b7c0
// MAC: _GetGDeviceDepth i386 0x000c9520 ppc 0x000d54e4
#if TARGET_OS_MAC
short GetGDeviceDepth( GDHandle theGDH )
{
	int32_t			response;
	PixMapHandle	thePixMap;

	Gestalt(gestaltQuickdrawFeatures, &response);
	if ( !(response & (1 << gestaltHasColor)) )
		return 1;
	else
	{
		thePixMap = (**theGDH).gdPMap;
		return (**thePixMap).pixelSize;
	}
}
#else
#if NOVA_VER <= 10006
short GetGDeviceDepth(GDHandle theGDH)
{ /* BUG: returns nothing */
}
#else
short GetGDeviceDepth(GDHandle theGDH)
{
    return 16;
}
#endif
#endif

EXTERN_C_END
