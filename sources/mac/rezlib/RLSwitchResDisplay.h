#ifndef RL_SWITCH_RES_DISPLAY
#define RL_SWITCH_RES_DISPLAY

#include "RLClassicDisplay.h"

//A screen whose resolutions SwitchRes 2 manages
class SwitchResDisplay : public ClassicDisplay
{
	public:
		virtual OSStatus	GetCurrentScreenSetting( RLInfo *info ) const;
		virtual UInt32		GetColorDepthsAtThisResolution( void ) const;
		virtual RLInfo		*GetResolutionList( unsigned long *listCount ) const;
		virtual OSStatus	SaveIconPositions( Handle *iconPositions ) const;

		virtual OSStatus	SetColorDepth( UInt32 newColorDepth );
		virtual OSStatus	SetResolution( long opaqueModeID );
		virtual OSStatus	SetResolutionAndColorDepth( long opaqueModeID, UInt32 newColorDepth ); 
		virtual OSStatus	RestoreIconPositions( Handle iconPositions ) const;

							SwitchResDisplay( const Rect *where )  throw (OSStatus );
		virtual 			~SwitchResDisplay();
};

OSStatus	LoadSwitchRes( void );
void		UnloadSwitchRes( void );
Boolean		AreWeUsingSwitchRes( void );

#endif //RL_SWITCH_RES_DISPLAY
