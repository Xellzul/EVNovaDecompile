#include "macport.h"
#include "spriteworld.h"
#include "../include/macengine.h"
#if TARGET_API_MAC_OS8
#include <Traps.h>
#endif

// MAC: _RestoreSystemPalette i386 0x000c9554 ppc 0x000d553c
void	RestoreSystemPalette( void )
{
	RestoreDeviceClut(nil);
	PaintBehind((FrontWindow)(), GetGrayRgn());
	PaintOne(nil, GetGrayRgn());
	DrawMenuBar();
}

// MAC: _HasSystem7 i386 0x000c959e ppc 0x000d5590
Boolean		HasSystem7( void )
{
	int32_t	gestaltResponse;
	OSErr	err;

	err = Gestalt( gestaltSystemVersion, &gestaltResponse );
	return ( err == noErr && ((uint32_t)gestaltResponse >= 0x0700));
}

// MAC: _HideControlStrip i386 0x000c95d1 ppc 0x000d55d8
void HideControlStrip( void )
{
#if TARGET_API_MAC_OS8
	int32_t	flags;
	OSErr	err;

	err = Gestalt(gestaltControlStripAttr, &flags);
	if (err != noErr || !(flags & (1 << gestaltControlStripExists)))
		return;
	if (GetToolTrapAddress(_ControlStripDispatch) == GetToolTrapAddress(_Unimplemented))
		return;
	if (SBIsControlStripVisible())
	{
		gControlStripWasVisible = true;
		SBShowHideControlStrip(false);
	}
#endif
}
