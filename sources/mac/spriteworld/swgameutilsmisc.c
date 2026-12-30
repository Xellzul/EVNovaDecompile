#include "macport.h"
#include "spriteworld.h"

Boolean		eventMaskIsGood = false;

// MAC: _AlignRect i386 0x000c9478 ppc 0x000d5430
void	AlignRect(Rect* rectP)
{
	short	rectWidth, overflow;

	rectWidth = rectP->right - rectP->left;
	overflow = rectP->left & 3;
	rectP->left = rectP->left>>2<<2;
	if (overflow > 2)
		rectP->left += 4;
	rectP->right = rectP->left + rectWidth;
}

// MAC: _ResourceExists i386 0x000c94c1 ppc 0x000d546c
Boolean		ResourceExists(ResType resourceType, short resID)
{
	Boolean	doesExist;
	Handle	resourceHandle;

#if TARGET_OS_MAC && NOVA_VER <= 10010
	SetResLoad(false);
#endif
	resourceHandle = GetResource(resourceType, resID);
	if (resourceHandle != NULL)
	{
		doesExist = true;
		ReleaseResource(resourceHandle);
	}
	else
		doesExist = false;
#if TARGET_OS_MAC && NOVA_VER <= 10010
	SetResLoad(true);
#endif

	return doesExist;
}

// MAC: _AllowKeyUpEvents i386 0x000c94f2 ppc 0x000d54a4
void AllowKeyUpEvents( void )
{
	eventMaskIsGood = true;
}

// MAC: _RestoreEventMask i386 0x000c94fe ppc 0x000d54b4
void RestoreEventMask( void )
{
}

// MAC: _SWHideMenuBar i386 0x000c9503 ppc 0x000d54b8
RgnHandle	SWHideMenuBar(GrafPtr grafPort)
{
	HideMenuBar();
	return NULL;
}

// MAC: _KeepMenuBarHidden i386 0x000c9512 ppc 0x000d54dc
void KeepMenuBarHidden(GrafPtr grafPort)
{
#if TARGET_CPU_68K
	Rect	visRect;

	visRect = (**GetPortVisRgn((CGrafPtr)grafPort)).rgnBBox;
	if (visRect.top != grafPort->portRect.top || visRect.bottom != grafPort->portRect.bottom
		|| visRect.left != grafPort->portRect.left || visRect.right != grafPort->portRect.right)
		RectRgn(GetPortVisRgn((CGrafPtr)grafPort), &grafPort->portRect);
#endif
}

// MAC: _SWShowMenuBar i386 0x000c9517 ppc 0x000d54e0
void SWShowMenuBar(GrafPtr grafPort)
{
	ShowMenuBar();
}
