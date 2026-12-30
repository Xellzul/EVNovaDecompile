#include <CodeFragments.h>
#include <string.h>
#include "RLSwitchResDisplay.h"

/* SwitchResLib, the library of SwitchRes 2; the functions' names are its own, the rest ours */
typedef struct SR_Mode
{
	short		width;
	short		height;
	short		colorDepth;				//in use
	short		colorDepths;			//all that the mode has, ORed
	short		flags;
	short		reserved[3];
	UInt32		refreshRate;			//16.16 fixed point in Hz
	UInt32		modeID;
	long		reserved2;
	Str63		name;
}SR_Mode;

/* SR_Mode.flags */
enum
{
	srModeUsable = 1,
	srModeNeedsConfirmation = 4,
	srModeHidden = 8,
	srModeStretched = 16
};

/* what SR_SetCurrentMode goes by */
enum
{
	srMatchModeAndDepth = 7
};

enum
{
	srNotLoadedErr = -6375,
	srModeNotFoundErr = -6376,
	srInvalidDeviceErr = -6377,
	srModeNotAvailableErr = -6378,
	srNoModeListErr = -6379
};

typedef struct SR_List	*SR_ListRef;

const Handle	kIconsAreWithSwitchRes = Handle( -1 );		//what SaveIconPositions returns for them

Boolean		(*SR_IsSRLoaded)( void ) = NULL;
void		(*SR_GetSRVersion)( NumVersion *version ) = NULL;
OSErr		(*SR_GetCurrentMode)( GDHandle device, SR_Mode *mode ) = NULL;
OSErr		(*SR_SetCurrentMode)( GDHandle device, const SR_Mode *mode, long options ) = NULL;
void		(*SR_SaveDesktop)( void ) = NULL;
void		(*SR_RestoreDesktop)( void ) = NULL;
OSErr		(*SR_NewResolutionList)( GDHandle device, long options, SR_ListRef *list, long *modeCount ) = NULL;
void		(*SR_DisposeResolutionList)( SR_ListRef list ) = NULL;
OSErr		(*SR_GetIndexedModeFromList)( SR_ListRef list, long index, SR_Mode *mode ) = NULL;
CFragConnectionID switchResLib = NULL;

void TranslateSRModeToRLInfo( const SR_Mode *mode, RLInfo *info );

OSStatus LoadSwitchRes( void )
{
	Ptr					mainAddr = NULL;
	Str255				errorName;
	NumVersion			version;
	CFragSymbolClass	symbolClass;

	if( switchResLib )
		return noErr;

	OSErr err = GetSharedLibrary( "\pSwitchResLib", kPowerPCCFragArch, kReferenceCFrag, &switchResLib, &mainAddr, errorName );
	if( err )
		return err;

	err = FindSymbol( switchResLib, "\pSR_IsSRLoaded", (Ptr*) &SR_IsSRLoaded, &symbolClass );
	if( ! err )
		err = FindSymbol( switchResLib, "\pSR_GetSRVersion", (Ptr*) &SR_GetSRVersion, &symbolClass );
	if( ! err )
		err = FindSymbol( switchResLib, "\pSR_GetCurrentMode", (Ptr*) &SR_GetCurrentMode, &symbolClass );
	if( ! err )
		err = FindSymbol( switchResLib, "\pSR_SetCurrentMode", (Ptr*) &SR_SetCurrentMode, &symbolClass );
	if( ! err )
		err = FindSymbol( switchResLib, "\pSR_SaveDesktop", (Ptr*) &SR_SaveDesktop, &symbolClass );
	if( ! err )
		err = FindSymbol( switchResLib, "\pSR_RestoreDesktop", (Ptr*) &SR_RestoreDesktop, &symbolClass );
	if( ! err )
		err = FindSymbol( switchResLib, "\pSR_NewResolutionList", (Ptr*) &SR_NewResolutionList, &symbolClass );
	if( ! err )
		err = FindSymbol( switchResLib, "\pSR_DisposeResolutionList", (Ptr*) &SR_DisposeResolutionList, &symbolClass );
	if( ! err )
		err = FindSymbol( switchResLib, "\pSR_GetIndexedModeFromList", (Ptr*) &SR_GetIndexedModeFromList, &symbolClass );

	if( ! err )
	{
		if( ! (*SR_IsSRLoaded)() )
		{
			UnloadSwitchRes();
			err = rlSwitchResNotLoaded;
		}
		else
			(*SR_GetSRVersion)( &version );
	}

	return err;
}

void UnloadSwitchRes( void )
{
	SR_IsSRLoaded = NULL;
	SR_GetSRVersion = NULL;
	SR_GetCurrentMode = NULL;
	SR_SetCurrentMode = NULL;
	SR_SaveDesktop = NULL;
	SR_RestoreDesktop = NULL;
	SR_NewResolutionList = NULL;
	SR_DisposeResolutionList = NULL;
	SR_GetIndexedModeFromList = NULL;

	if( switchResLib )
		CloseConnection( &switchResLib );
	switchResLib = NULL;
}

void TranslateSRModeToRLInfo( const SR_Mode *mode, RLInfo *info )
{
	info->resolutionID = mode->modeID;
	info->refreshRate = mode->refreshRate;
	info->height = mode->height;
	info->width = mode->width;
	info->colorDepths = mode->colorDepths;
	info->flags = 0 != (mode->flags & srModeStretched);
	info->isSafe = 0 == (mode->flags & srModeNeedsConfirmation);

	int	length = mode->name[0];
	if( length > 31 )
		length = 31;
	BlockMoveData( mode->name + 1, info->name + 1, length );
	info->name[0] = length;
}

Boolean AreWeUsingSwitchRes( void )
{
	return noErr == LoadSwitchRes();
}

#pragma mark -

OSStatus SwitchResDisplay::GetCurrentScreenSetting( RLInfo *info ) const
{
	SR_Mode	mode = { 0 };
	OSErr	err = (*SR_GetCurrentMode)( display, &mode );

	if( ! info || info->_unused )
		return paramErr;

	switch( err )
	{
		case srNotLoadedErr:
			return rlUnableToFetchModeList;

		case srModeNotFoundErr:
			return rlRezNotFound;

		case srInvalidDeviceErr:
			return rlUnableToFetchModeList;

		case srModeNotAvailableErr:
			return rlUnableToFetchModeList;

		case srNoModeListErr:
			return rlUnableToFetchModeList;

		default:
			return rlUnableToFetchModeList;

		case noErr:
			break;
	}

	TranslateSRModeToRLInfo( &mode, info );
	info->colorDepths = mode.colorDepth;

	return noErr;
}

UInt32 SwitchResDisplay::GetColorDepthsAtThisResolution( void ) const
{
	SR_Mode	mode;
	memset( &mode, 0, sizeof( mode ) );

	OSErr err = (*SR_GetCurrentMode)( display, &mode );
	if( err )
		return 0;

	return mode.colorDepths;
}

RLInfo *SwitchResDisplay::GetResolutionList( unsigned long *listCount ) const
{
	RLInfo		*array = NULL;
	UInt32		size = 0;

	if( ! SR_NewResolutionList )
		return NULL;

	long		modeCount = 0;
	SR_ListRef	modes = NULL;
	OSErr		err = (*SR_NewResolutionList)( display, 1, &modes, &modeCount );

	if( ! err && modes && modeCount > 0 )
	{
		array = (RLInfo*) NewPtr( modeCount * sizeof( RLInfo ) );
		if( array )
		{
			memset( array, 0, modeCount * sizeof( RLInfo ) );
			for( int index = 0; index < modeCount; index++ )
			{
				SR_Mode	mode;

				err = (*SR_GetIndexedModeFromList)( modes, index, &mode );
				if( err )
				{
					DisposePtr( Ptr( array ) );
					modeCount = 0;
					array = NULL;
					break;
				}

				/* BUG: a mode left out leaves a gap, and the count then falls short of the last ones */
				bool isUnusable = 0 == (mode.flags & srModeUsable);
				bool isHidden = 0 != (mode.flags & srModeHidden);
				if( ! ( isUnusable | isHidden ) )
				{
					TranslateSRModeToRLInfo( &mode, array + index );
					size++;
				}
			}
		}
	}

	if( listCount )
		*listCount = size;

	if( modes )
		(*SR_DisposeResolutionList)( modes );
	modes = NULL;

	return array;
}

OSStatus SwitchResDisplay::RestoreIconPositions( Handle iconPositions ) const
{
	if( ! iconPositions )
		return paramErr;

	if( kIconsAreWithSwitchRes != iconPositions )
		return paramErr;

	(*SR_RestoreDesktop)();

	return noErr;
}

OSStatus SwitchResDisplay::SaveIconPositions( Handle *iconPositions ) const
{
	if( ! iconPositions )
		return paramErr;

	(*SR_SaveDesktop)();
	*iconPositions = kIconsAreWithSwitchRes;

	return noErr;
}

OSStatus SwitchResDisplay::SetColorDepth( UInt32 newColorDepth )
{
	RLInfo	currentSetting;
	memset( &currentSetting, 0, sizeof( currentSetting ) );

	OSStatus err = GetCurrentScreenSetting( &currentSetting );
	if( err )
		return err;

	if( newColorDepth == currentSetting.colorDepths )
		return noErr;

	return SetResolutionAndColorDepth( currentSetting.resolutionID, newColorDepth );
}

OSStatus SwitchResDisplay::SetResolution( long opaqueModeID )
{
	RLInfo	currentSetting;
	memset( &currentSetting, 0, sizeof( currentSetting ) );

	OSStatus err = GetCurrentScreenSetting( &currentSetting );
	if( err )
		return err;

	if( opaqueModeID == currentSetting.resolutionID )
		return noErr;

	/* BUG: sets the resolution that the screen has, not the one asked for */
	return SetResolutionAndColorDepth( currentSetting.resolutionID, currentSetting.colorDepths );
}

OSStatus SwitchResDisplay::SetResolutionAndColorDepth( long opaqueModeID, UInt32 newColorDepth )
{
	SR_Mode	mode;
	memset( &mode, 0, sizeof( mode ) );
	mode.modeID = opaqueModeID;
	mode.colorDepth = newColorDepth;

	OSStatus err = (*SR_SetCurrentMode)( display, &mode, srMatchModeAndDepth );
	switch( err )
	{
		case srNotLoadedErr:
			err = rlSwitchResNotLoaded;
			break;

		case srModeNotFoundErr:
		case srModeNotAvailableErr:
			err = rlRezNotFound;
			break;

		case srInvalidDeviceErr:
			err = rlInvalidScreenRef;
			break;

		case srNoModeListErr:
			err = rlUnableToFetchModeList;
			break;
	}

	return err;
}

SwitchResDisplay::SwitchResDisplay( const Rect *where ) throw (OSStatus) : ClassicDisplay( where )
{
}

SwitchResDisplay::~SwitchResDisplay()
{
}
