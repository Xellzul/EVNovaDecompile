#include <CFNumber.h>
#include <CFString.h>
#include <CFURL.h>
#include <Displays.h>
#include <DriverServices.h>
#include <Folders.h>
#include <Math64.h>
#include <MacWindows.h>
#include <Movies.h>
#include <fp.h>
#include <stdio.h>
#include <string.h>
#include "RLCocoaDisplay.h"

//OS X function pointers 
CGDisplayErr (*RLGetDisplaysWithRect)(CGRect rect, CGDisplayCount maxDisplays, CGDirectDisplayID * dspys, CGDisplayCount * dspyCnt) = NULL;
CFArrayRef (*RLDisplayAvailableModes)(CGDirectDisplayID display) = NULL;
CFDictionaryRef (*RLDisplayCurrentMode)(CGDirectDisplayID display) = NULL;
CGDisplayErr (*RLDisplaySwitchToMode)(CGDirectDisplayID display, CFDictionaryRef mode) = NULL;
boolean_t (*RLDisplayIsCaptured)(CGDirectDisplayID display) = NULL;
CGDisplayErr (*RLDisplayCapture)(CGDirectDisplayID display) = NULL;
CGDisplayErr (*RLDisplayRelease)(CGDirectDisplayID display) = NULL;
CGRect (*RLDisplayBounds)( CGDirectDisplayID display ) = NULL;
size_t (*RLDisplayBytesPerRow)( CGDirectDisplayID display ) = NULL;
size_t (*RLDisplayBitsPerPixel)( CGDirectDisplayID display) = NULL;
void * (*RLDisplayBaseAddress)( CGDirectDisplayID display ) = NULL;
long (*RLDisplayBeamPosition)( CGDirectDisplayID display ) = NULL;
CGDisplayErr (*RLSetDisplayTransferByTable)( CGDirectDisplayID display, CGTableCount tableSize, const CGGammaValue *redTable, const CGGammaValue *greenTable, const CGGammaValue *blueTable ) = NULL;
CGDisplayErr (*RLGetDisplayTransferByTable)( CGDirectDisplayID display, CGTableCount capacity, CGGammaValue *redTable, CGGammaValue *greenTable, CGGammaValue *blueTable, CGTableCount *sampleCount ) = NULL;
CGDisplayErr (*RLGetActiveDisplayList)( CGDisplayCount maxDisplays, CGDirectDisplayID *activeDspys, CGDisplayCount *dspyCnt ) = NULL;
CGrafPtr (*RLCreateNewPortForCGDisplayID)( CGDirectDisplayID display ) = NULL;

OSStatus ExtractModeDictionaryInfo( const CFDictionaryRef mode, RLInfo *info );
double AbsoluteToSeconds( AbsoluteTime time );
AbsoluteTime SecondsToAbsolute( double seconds );

//Here I have done something extremely naughty. I have hard coded the strings to hold the same
//value as those defined extern in CGDirectDisplay.h. This will break if Apple changes those names.
//The problem is that in order to properly import them from the OS, a separate mach-o based 
//library has to be written. This opens us up a host of mach-o lib not found type problems. 
//The informal word from the CoreGraphics team is that these constants are not likely to change
//in the future. Thus, my take on the problem is that this is a shared lib for a reason. If an
//OS revision appears that breaks the current revision, a new shlib can quickly be put out that resolves
//the problem. In the mean time, chances are there will be fewer support calls with this approach 
//which allows for a single library. (Also, somewhat cynically put: Apple will take the fall instead 
//of you if a new OS Rev appears to be the culprit. >;-)
CFStringRef kRLDisplayWidth = CFSTR("Width");
CFStringRef kRLDisplayHeight = CFSTR("Height");
CFStringRef kRLDisplayMode = CFSTR("Mode");
CFStringRef kRLDisplayBitsPerPixel = CFSTR( "BitsPerPixel" );
CFStringRef kRLDisplayRefreshRate = CFSTR("RefreshRate");
CFStringRef kRLDisplayIOFlags = CFSTR("IOFlags");

//The bits of kRLDisplayIOFlags, as IOKit's IOGraphicsTypes.h has them
enum
{
	kDisplayModeSafeFlag = 0x00000002,
	kDisplayModeRequiresPanFlag = 0x00000020,
	kDisplayModeInterlacedFlag = 0x00000040,
	kDisplayModeStretchedFlag = 0x00000800
};

CFBundleRef		directDisplayBundle = NULL;


OSStatus LoadDirectDisplayAPI( const FSSpec &ourLocation )
{
	ourLocation;

	if( directDisplayBundle )
		CFRetain( directDisplayBundle );
	else
	{
		Str255		name = "\pApplicationServices.framework";
		FSRefParam	paramBlock;
		FSRef		frameworkRef;

		memset( &paramBlock, 0, sizeof( paramBlock ) );
		memset( &frameworkRef, 0, sizeof( frameworkRef ) );
		paramBlock.ioNamePtr = name;
		paramBlock.newRef = &frameworkRef;

		OSErr err = FindFolder( kSystemDomain, kFrameworksFolderType, false, &paramBlock.ioVRefNum, &paramBlock.ioDirID );
		if( err )
			return rlDirectDisplayAPINotAvailable;

		err = PBMakeFSRefSync( &paramBlock );
		if( err )
			return rlDirectDisplayAPINotAvailable;

		CFURLRef url = CFURLCreateFromFSRef( kCFAllocatorDefault, &frameworkRef );
		if( ! url )
			return rlDirectDisplayAPINotAvailable;

		directDisplayBundle = CFBundleCreate( kCFAllocatorDefault, url );
		CFRelease( url );
		if( ! directDisplayBundle )
			return rlDirectDisplayAPINotAvailable;
	}

    RLGetDisplaysWithRect = (CGDisplayErr(*)(CGRect, CGDisplayCount, CGDirectDisplayID*, CGDisplayCount*)) 
    							CFBundleGetFunctionPointerForName(directDisplayBundle, CFSTR("CGGetDisplaysWithRect"));
    if( NULL == RLGetDisplaysWithRect )
    	return rlDirectDisplayAPINotAvailable;

    RLDisplayAvailableModes = (CFArrayRef(*)(CGDirectDisplayID)) 
    							CFBundleGetFunctionPointerForName(directDisplayBundle, CFSTR("CGDisplayAvailableModes"));
    if( NULL == RLDisplayAvailableModes )
    	return rlDirectDisplayAPINotAvailable;
    	
    RLDisplayCurrentMode = (CFDictionaryRef(*)(CGDirectDisplayID) )
    							CFBundleGetFunctionPointerForName(directDisplayBundle, CFSTR("CGDisplayCurrentMode"));
    if( NULL == RLDisplayCurrentMode )
    	return rlDirectDisplayAPINotAvailable;
    	
    RLDisplaySwitchToMode = (CGDisplayErr(*)(CGDirectDisplayID, const CFDictionaryRef) )
    							CFBundleGetFunctionPointerForName(directDisplayBundle, CFSTR("CGDisplaySwitchToMode"));
    if( NULL == RLDisplaySwitchToMode )
    	return rlDirectDisplayAPINotAvailable;

    RLDisplayIsCaptured = (boolean_t(*)(CGDirectDisplayID) )
    							CFBundleGetFunctionPointerForName(directDisplayBundle, CFSTR("CGDisplayIsCaptured"));
    if( NULL == RLDisplayIsCaptured )
    	return rlDirectDisplayAPINotAvailable;

    RLDisplayCapture = (CGDisplayErr(*)(CGDirectDisplayID) )
    							CFBundleGetFunctionPointerForName(directDisplayBundle, CFSTR("CGDisplayCapture"));
    if( NULL == RLDisplayCapture )
    	return rlDirectDisplayAPINotAvailable;

    RLDisplayRelease = (CGDisplayErr(*)(CGDirectDisplayID) )
    							CFBundleGetFunctionPointerForName(directDisplayBundle, CFSTR("CGDisplayRelease"));
    if( NULL == RLDisplayRelease )
    	return rlDirectDisplayAPINotAvailable;
    	
    RLDisplayBounds = (CGRect(*)(CGDirectDisplayID) )
    							CFBundleGetFunctionPointerForName(directDisplayBundle, CFSTR("CGDisplayBounds"));
    if( NULL == RLDisplayBounds )
    	return rlDirectDisplayAPINotAvailable;
    	
    RLDisplayBytesPerRow = (size_t(*)(CGDirectDisplayID) )
    							CFBundleGetFunctionPointerForName(directDisplayBundle, CFSTR("CGDisplayBytesPerRow"));
    if( NULL == RLDisplayBytesPerRow )
    	return rlDirectDisplayAPINotAvailable;
    	
    RLDisplayBitsPerPixel = (size_t(*)(CGDirectDisplayID) )
    							CFBundleGetFunctionPointerForName(directDisplayBundle, CFSTR("CGDisplayBitsPerPixel"));
    if( NULL == RLDisplayBitsPerPixel )
    	return rlDirectDisplayAPINotAvailable;
    	
    RLDisplayBaseAddress = (void* (*)(CGDirectDisplayID) )
    							CFBundleGetFunctionPointerForName(directDisplayBundle, CFSTR("CGDisplayBaseAddress"));
    if( NULL == RLDisplayBaseAddress )
    	return rlDirectDisplayAPINotAvailable;

    RLDisplayBeamPosition = (long(*)(CGDirectDisplayID) )
    							CFBundleGetFunctionPointerForName(directDisplayBundle, CFSTR("CGDisplayBeamPosition"));
    if( NULL == RLDisplayBeamPosition )
    	return rlDirectDisplayAPINotAvailable;

    RLSetDisplayTransferByTable = (CGDisplayErr(*)(CGDirectDisplayID, CGTableCount, const CGGammaValue*, const CGGammaValue*, const CGGammaValue*) )
    							CFBundleGetFunctionPointerForName(directDisplayBundle, CFSTR("CGSetDisplayTransferByTable"));
    if( NULL == RLSetDisplayTransferByTable )
    	return rlDirectDisplayAPINotAvailable;

    RLGetDisplayTransferByTable = (CGDisplayErr(*)(CGDirectDisplayID, CGTableCount, CGGammaValue*, CGGammaValue*, CGGammaValue*, CGTableCount*) )
    							CFBundleGetFunctionPointerForName(directDisplayBundle, CFSTR("CGGetDisplayTransferByTable"));
    if( NULL == RLGetDisplayTransferByTable )
    	return rlDirectDisplayAPINotAvailable;

    RLGetActiveDisplayList = (CGDisplayErr(*)(CGDisplayCount, CGDirectDisplayID*, CGDisplayCount*) )
    							CFBundleGetFunctionPointerForName(directDisplayBundle, CFSTR("CGGetActiveDisplayList"));
    if( NULL == RLGetActiveDisplayList )
    	return rlDirectDisplayAPINotAvailable;

    RLCreateNewPortForCGDisplayID = (CGrafPtr(*)(CGDirectDisplayID) )
    							CFBundleGetFunctionPointerForName(directDisplayBundle, CFSTR("CreateNewPortForCGDisplayID"));
    if( NULL == RLGetActiveDisplayList )	/* BUG: tests the pointer before it, which cannot be NULL here */
    	return rlDirectDisplayAPINotAvailable;

    return noErr;
}

void CleanUpDirectDisplayAPI( void )
{
	if( directDisplayBundle )
		CFRelease( directDisplayBundle );
	directDisplayBundle = NULL;
}

Rect *GetCocoaDisplayList( UInt32 *listSize )
{
	CGDirectDisplayID	displays[256];
	CGDisplayCount		count = 0;

	(*RLGetActiveDisplayList)( 256, displays, &count );

	Rect	*list = NULL;
	if( count )
		list = (Rect *) NewPtr( count * sizeof( Rect ) );

	if( list )
		for( int i = 0; i < count; i++ )
		{
			CGRect bounds = (*RLDisplayBounds)( displays[i] );
			list[i].top = bounds.origin.y;
			list[i].left = bounds.origin.x;
			list[i].bottom = bounds.size.height + list[i].top;
			list[i].right = bounds.size.width + list[i].left;
		}

	if( listSize )
		*listSize = count;

	return list;
}

void DisposeCocoaDisplayList( Rect *displayList )
{
	if( displayList )
		DisposePtr( Ptr( displayList ) );
}

OSStatus ExtractModeDictionaryInfo( const CFDictionaryRef mode, RLInfo *info )
{
	//Zero the input struct
	memset( info, 0, sizeof( *info ) );

	//Extract the data that we need from the dictionary
	CFNumberRef data = (const CFNumberRef) CFDictionaryGetValue( mode, kRLDisplayMode ); 
	if( data )
		CFNumberGetValue( data, kCFNumberSInt32Type, &info->resolutionID );

	data = (CFNumberRef) CFDictionaryGetValue( mode, kRLDisplayRefreshRate ); 
	if( data )
	{
		float	refresh = 0;
		bool success = CFNumberGetValue( data, kCFNumberFloat32Type, &refresh );
		if( success )
			info->refreshRate = refresh * 65536.0;
	}	
	
	data = (CFNumberRef) CFDictionaryGetValue( mode, kRLDisplayHeight ); 
	if( data )
		CFNumberGetValue( data, kCFNumberSInt32Type, &info->height );
	
	data = (CFNumberRef) CFDictionaryGetValue( mode, kRLDisplayWidth ); 
	if( data )
		CFNumberGetValue( data, kCFNumberSInt32Type, &info->width );

	data = (CFNumberRef) CFDictionaryGetValue( mode, kRLDisplayBitsPerPixel ); 
	if( data )
		CFNumberGetValue( data, kCFNumberSInt32Type, &info->colorDepths );

	data = (CFNumberRef) CFDictionaryGetValue( mode, kRLDisplayIOFlags ); 
	if( data )
	{
		UInt32	flags = 0;
		CFNumberGetValue( data, kCFNumberSInt32Type, &flags );

		if( flags & kDisplayModeStretchedFlag )
			info->flags |= 1;
		if( flags & kDisplayModeRequiresPanFlag )
			info->flags |= 2;
		if( flags & kDisplayModeInterlacedFlag )
			info->flags |= 4;

		if( flags & kDisplayModeSafeFlag )
			info->isSafe = true;
		else
			info->isSafe = false;
	}

	//Since the API doesn't give us a name for the resolution, we prepare one ourselves
	char temp[256] = "";
	if( info->refreshRate )
		sprintf( temp, "%i x %i, %1.1f Hz", info->width, info->height, double( info->refreshRate) / 65536.0 );
	else
		sprintf( temp, "%i x %i", info->width, info->height );
	int length = strlen( temp );
	if( length > 31 )
		length = 31;
	BlockMove( temp, info->name + 1, length );
	info->name[0] = length;
	
	return noErr;
}

#pragma mark -

OSStatus CocoaDisplay::AcquireDesktop( WindowRef *newWindow, const RGBColor *color )
{
	const RGBColor	black = { 0, 0, 0 };
	RLDrawInfo		info;

	if( savedScreen )
		return noErr;

	if( ! color )
		color = &black;

	OSErr err = GetCurrentDrawingInfo( &info );
	if( err )
		return err;

	//Find the graphics device with the same bounds
	GDHandle device = DMGetFirstScreenDevice( dmOnlyActiveDisplays );
	while( device )
	{
		if( info.bounds.left == device[0]->gdRect.left		&&
			info.bounds.top == device[0]->gdRect.top		&&
			info.bounds.right == device[0]->gdRect.right	&&
			info.bounds.bottom == device[0]->gdRect.bottom )
			break;

		device = DMGetNextScreenDevice( device, dmOnlyActiveDisplays );
	}

	err = BeginFullScreen( &savedScreen, device, NULL, NULL, &window, (RGBColor *) color, fullScreenAllowEvents );

	if( window )
	{
		GrafPtr	oldPort;

		GetPort( &oldPort );
		SetPort( GetWindowPort( window ) );
		RGBBackColor( color );
		if( ! err )
			SizeWindow( window, info.bounds.right - info.bounds.left, info.bounds.bottom - info.bounds.top, true );
		SetPort( oldPort );
	}

	if( ! err && newWindow )
		*newWindow = window;

	return err;
}

void CocoaDisplay::DisposeResolutionList( RLInfo *list ) const
{
	if( list )
		DisposePtr( Ptr( list ) );
}

OSStatus CocoaDisplay::DisposeVerticalRetraceProcedure( RetraceProc *proc )
{
	delete proc;

	return noErr;
}

OSStatus CocoaDisplay::GetCurrentDrawingInfo( RLDrawInfo *info ) const
{
	memset( info, 0, sizeof( *info ) );

	CGRect bounds = (*RLDisplayBounds)( display );
	info->bounds.left = bounds.origin.x;
	info->bounds.top = bounds.origin.y;
	info->bounds.right = (bounds.origin.x + bounds.size.width );
	info->bounds.bottom = (bounds.origin.y + bounds.size.height );
	info->rowBytes = (*RLDisplayBytesPerRow)( display );
	info->bitsPerPixel = (*RLDisplayBitsPerPixel)( display);
	info->baseAddr = (Ptr) (*RLDisplayBaseAddress)( display );
	
	return noErr;
}

OSStatus CocoaDisplay::GetCurrentScreenSetting( RLInfo *info ) const
{
	RLInfo temp;

	if( ! info || info->_unused )
		return paramErr;

	//Get the current display mode
	CFDictionaryRef	currentMode = (*RLDisplayCurrentMode)( display);
	if( ! currentMode )
		return rlUnableToFetchModeList;

	OSStatus err = ExtractModeDictionaryInfo( currentMode, info );
	if( err )
		return err;

	//Unfortunately, the RLInfo.resolutionID under OS X is a rather fuzzy concept.
	//There are actually several different CoreGraphics resolutions that correspond 
	//to the same resolutionID. These are typically different color depth settings.
	//The mode list array that we return publicly uses the rez ID for the first CoreGraphics
	//resolution as the resolutionID for the entire set of color depths. So that it 
	//matches what we return here, we cant just return the current mode that we just 
	//acquired above. We have to search the entire list for similar display modes that 
	//appear prior to it in the list and use that display ID instead.
	CFArrayRef modeList = (*RLDisplayAvailableModes)( display);
	if( ! modeList )
		return rlUnableToFetchModeList;
	
	CFIndex count = CFArrayGetCount( modeList );
	for( int i = 0; i < count; i++ )
	{
		CFDictionaryRef dictionary = (CFDictionaryRef) CFArrayGetValueAtIndex( modeList, i );
		err = ExtractModeDictionaryInfo( dictionary, &temp );
		if
		( 
			! err												&&
			temp.height == info->height				&&
			temp.width == info->width					&&
			temp.refreshRate == info->refreshRate 
		)
		{
			info->resolutionID = temp.resolutionID;
			break;	
		}
	}
	
	return err;
}

UInt32 CocoaDisplay::GetColorDepthsAtThisResolution( void ) const
{
	UInt32	depth = 0;
	RLInfo currentSetting, info;

	memset( &currentSetting, 0, sizeof( currentSetting ) );
	memset( &info, 0, sizeof( info ) );
	
	OSStatus err = GetCurrentScreenSetting( &currentSetting );
	if( err )
		return 0;
	
	CFArrayRef modeList = (*RLDisplayAvailableModes)( display);
	if( ! modeList )
		return 0;
	
	CFIndex count = CFArrayGetCount( modeList );
	for( int i = 0; i < count; i++ )
	{
		CFDictionaryRef dictionary = (CFDictionaryRef) CFArrayGetValueAtIndex( modeList, i );
		err = ExtractModeDictionaryInfo( dictionary, &info );
		if
		( 
			! err												&&
			currentSetting.height == info.height				&&
			currentSetting.width == info.width					&&
			currentSetting.refreshRate == info.refreshRate 
		)
			depth |= info.colorDepths;
	}
	
	return depth;
}

OSStatus CocoaDisplay::GetGamma( RLGammaTable *gamma ) const
{
	if( ! gamma )
		return noErr;

	CGTableCount count = 0;
	OSStatus err = (*RLGetDisplayTransferByTable)( display, 256, gamma->red, gamma->green, gamma->blue, &count );
	if( err )
		return err;

	//Stretch a shorter table to 256 entries
	if( count != 256 )
	{
		float	temp[256];

		for( int i = 0; i < 256; i++ )
		{
			float	index = float( i ) * float( count ) / 256.0f;
			int		low = floor( index );
			int		high = ceil( index );
			temp[i] = gamma->red[low] + (index - low) * (gamma->red[high] - gamma->red[low]);
		}
		BlockMoveData( temp, gamma->red, sizeof( temp ) );

		for( int i = 0; i < 256; i++ )
		{
			float	index = float( i ) * float( count ) / 256.0f;
			int		low = floor( index );
			int		high = ceil( index );
			temp[i] = gamma->green[low] + (index - low) * (gamma->green[high] - gamma->green[low]);
		}
		BlockMoveData( temp, gamma->green, sizeof( temp ) );

		for( int i = 0; i < 256; i++ )
		{
			float	index = float( i ) * float( count ) / 256.0f;
			int		low = floor( index );
			int		high = ceil( index );
			temp[i] = gamma->blue[low] + (index - low) * (gamma->blue[high] - gamma->blue[low]);
		}
		BlockMoveData( temp, gamma->blue, sizeof( temp ) );
	}

	return noErr;
}

RLInfo *CocoaDisplay::GetResolutionList( unsigned long *listCount ) const
{
	CFArrayRef modeList = (*RLDisplayAvailableModes)( display);
	if( ! modeList )
		return NULL;
		
	CFIndex count = CFArrayGetCount( modeList );
	int	i;
	
	//Allocate an array big enough to hold every rez, though we will probably only use 1/3 that much space
	//Perhaps a more sensible use of storage could be devised in the future
	RLInfo *list = (RLInfo *) NewPtr( count * sizeof( RLInfo ) );
	RLInfo info;
	UInt32 listSize = 0;

	memset( list, 0, sizeof( *list ) );		/* BUG: before the test for NULL, and one entry alone */
	
	//Iterate through the list, one entry per height, width, refresh rate combo. Multiple color 
	//depths fall into one entry
	if( list )
		for( i = 0; i < count; i++ )
		{
			//Look up the next display setting and extract out the display info for it
			CFDictionaryRef dictionary = (CFDictionaryRef) CFArrayGetValueAtIndex( modeList, i );		
			OSStatus err = ExtractModeDictionaryInfo(  dictionary, &info );
			if( err )
				continue;
			
			//Search the existing list for any resolution matches
			SInt32 match = -1;
			for( int j = 0; j < listSize; j++ )
				if( info.height == list[j].height	&&
					info.width == list[j].width		&&
					info.refreshRate == list[j].refreshRate )
				{
					match = j;
					break;
				}

			//If a match is found, add our color depth to it
			if( match > -1 )
				list[ match ].colorDepths |= info.colorDepths;
			else
			{//Otherwise record a new entry in the list
				list[ listSize ] = info;
				listSize++;
			}
		}	
	
	//record the list size
	if( listCount )
		*listCount = listSize;
		
	return list;
}

RetraceProc *CocoaDisplay::InstallVerticalRetraceProcedure( VerticalRetraceProcPtr proc, long userData )
{
	RetraceProc *retraceProc = NULL;
	try
	{
		retraceProc = new CocoaRetraceProc( this, display, proc, userData );
	}
	catch( OSStatus err )
	{
	}

	return retraceProc;
}

OSStatus CocoaDisplay::ReleaseDesktop( void )
{
	if( ! savedScreen )
		return noErr;

	OSErr err = EndFullScreen( savedScreen, 0 );
	if( ! err )
	{
		savedScreen = NULL;
		window = NULL;
	}

	return err;
}

OSStatus CocoaDisplay::RestoreIconPositions( Handle iconPositions ) const
{
	if( ! iconPositions )
		return paramErr;

	DisposeHandle( iconPositions );

	return noErr;
}

//Saves nothing under Mac OS X: the Handle is empty
OSStatus CocoaDisplay::SaveIconPositions( Handle *iconPositions ) const
{
	if( ! iconPositions )
		return paramErr;

	*iconPositions = NewHandle( 0 );

	return noErr;
}

OSStatus CocoaDisplay::SetColorDepth( UInt32 newColorDepth )
{
	RLInfo currentSetting, info;

	memset( &currentSetting, 0, sizeof( currentSetting ) );
	memset( &info, 0, sizeof( info ) );

	CFArrayRef modeList = (*RLDisplayAvailableModes)( display);
	if( ! modeList )
		return rlUnableToFetchModeList;
	
	OSStatus err = GetCurrentScreenSetting( &currentSetting );
	if( err )
		return err;
	
	if( currentSetting.colorDepths == newColorDepth )
		return noErr;
	
	CFIndex count = CFArrayGetCount( modeList );
	bool modeFound = false;
	CFDictionaryRef newSetting;
	for( int i = 0; i < count; i++ )
	{
		newSetting = (CFDictionaryRef) CFArrayGetValueAtIndex( modeList, i );
		err = ExtractModeDictionaryInfo( newSetting, &info );
		if
		( 
			! err												&&
			currentSetting.height == info.height				&&
			currentSetting.width == info.width					&&
			currentSetting.refreshRate == info.refreshRate 		&&
			newColorDepth == info.colorDepths
		)
		{
			modeFound = true;
			break;
		}
	}
	
	if( ! modeFound )
		return rlColorDepthNotAvailable;
				
	return SwitchMode( newSetting );
}

OSStatus CocoaDisplay::SetGamma( const RLGammaTable *gamma )
{
	return (*RLSetDisplayTransferByTable)( display, 256, gamma->red, gamma->green, gamma->blue );
}

OSStatus CocoaDisplay::SetResolution( long opaqueModeID )
{
	RLInfo currentInfo;

	memset( &currentInfo, 0, sizeof( currentInfo ) );

	//Record the current setting, so we know what color depth to use	
	OSStatus err = GetCurrentScreenSetting( &currentInfo );
	if( err )
		return rlUnableToFetchModeList;

	return SetResolutionAndColorDepth( opaqueModeID, currentInfo.colorDepths );
}

OSStatus CocoaDisplay::SetResolutionAndColorDepth( long resolutionID, UInt32 newColorDepth )
{
	RLInfo approximateInfo, newInfo;
	OSStatus	err = noErr;

	memset( &approximateInfo, 0, sizeof( approximateInfo ) );
	memset( &newInfo, 0, sizeof( newInfo ) );

	CFArrayRef modeList = (*RLDisplayAvailableModes)( display);
	if( ! modeList )
		return rlUnableToFetchModeList;

	//Find the dimensions and refresh rate the caller is looking for
	CFIndex count = CFArrayGetCount( modeList );
	bool modeFound = false;
	CFDictionaryRef newSetting = NULL;
	for( int i = 0; i < count; i++ )
	{
		newSetting = (CFDictionaryRef) CFArrayGetValueAtIndex( modeList, i );
		err = ExtractModeDictionaryInfo( newSetting, &approximateInfo  );
		if( ! err && resolutionID == approximateInfo.resolutionID )
		{
			modeFound = true;
			break;
		}
	}
	
	if( ! modeFound )
		return rlRezNotFound;
	
	modeFound = false;
	
	//Find the exact setting at the right color depth
	for( int i = 0; i < count; i++ )
	{
		newSetting = (CFDictionaryRef) CFArrayGetValueAtIndex( modeList, i );
		err = ExtractModeDictionaryInfo(  newSetting, &newInfo);
		if( ! err && newInfo.height == approximateInfo.height &&  newInfo.width == approximateInfo.width && 
			newInfo.refreshRate == approximateInfo.refreshRate && newInfo.colorDepths == newColorDepth )
		{
			modeFound = true;
			break;
		}
	}
	
	if( ! modeFound )
		return rlColorDepthNotAvailable;
	
	return SwitchMode( newSetting );
}

OSStatus CocoaDisplay::SwitchMode( const CFDictionaryRef newMode )
{
	bool wasCaptured = (*RLDisplayIsCaptured)( display );
	CGDisplayErr err = kCGErrorSuccess;

	//Capture the screen to guarantee synchronous execution
	if( ! wasCaptured )
		err = (*RLDisplayCapture)( display );
		
	//Switch mode
	OSStatus error = (*RLDisplaySwitchToMode)( display, newMode );

	//Release the screen if we just captured it
	if( ! wasCaptured && ! err )
		(*RLDisplayRelease)(display);

	return error;
}

OSStatus CocoaDisplay::WaitForVerticalRetrace( void )
{
	CFDictionaryRef	currentMode = (*RLDisplayCurrentMode)( display );
	if( ! currentMode )
		return rlUnableToFetchModeList;

	RLInfo	info;
	memset( &info, 0, sizeof( info ) );
	OSStatus err = ExtractModeDictionaryInfo( currentMode, &info );
	if( err )
		return err;

	if( ! info.refreshRate )
		return rlRefreshRateNotAvailable;

	double	linesPerSecond = 1.0 / 65536.0 * (double( info.refreshRate ) * double( info.height ));
	double	height = info.height;
	double	beamPosition = (*RLDisplayBeamPosition)( display );
	if( beamPosition > height )
		beamPosition = 0;

	beamPosition = (height - beamPosition) / linesPerSecond;	//now in seconds to the bottom

	AbsoluteTime	retrace = AddAbsoluteToAbsolute( UpTime(), SecondsToAbsolute( beamPosition ) );
	MPDelayUntil( &retrace );

	return noErr;
}

CocoaDisplay::CocoaDisplay( const Rect *where ) throw (OSStatus) : RLDisplay( where )
{
	display = NULL;
	window = NULL;
	savedScreen = NULL;

//Check to make sure that the DirectDisplayAPI has been loaded
	if( NULL == RLGetDisplaysWithRect 		||
		NULL == RLDisplayAvailableModes		||
		NULL == RLDisplayCurrentMode		||
		NULL == RLDisplaySwitchToMode			)
		throw OSStatus( rlDirectDisplayAPINotAvailable );

//Find the display
	{
		CGRect 	screenRect = { {0.0, 0.0}, {1.0, 1.0}};
		//If no location is provided, use the origin, which is always the main display
		if( where )	
		{
			screenRect.origin.x = where->left;
			screenRect.origin.y = where->top;
			screenRect.size.width = float( long(where->right) - long(where->left));
			screenRect.size.height = float( long( where->bottom) - long( where->top ));
		}

		CGDisplayCount count = 0;
		CGDisplayErr err = (*RLGetDisplaysWithRect)( screenRect, 1, &display, &count );
		if( err )
			throw OSStatus( rlInvalidDisplayLocation );	
	}

//Read in the Display Mode List	
	{
		CFArrayRef modeList = (*RLDisplayAvailableModes)( display);
		if( ! modeList )
			throw OSStatus( rlUnableToFetchModeList );
	}

	AbsoluteTime now = UpTime();
	MPDelayUntil( &now );
}

CocoaDisplay::~CocoaDisplay()
{
	if( window )
		ReleaseDesktop();
}

#pragma mark -

CocoaRetraceProc::CocoaRetraceProc( RLDisplay *display, CGDirectDisplayID displayID, VerticalRetraceProcPtr proc, long userData ) throw (OSStatus)
	: RetraceProc( display, proc, userData ), displayID( displayID )
{
	task = NULL;
	error = noErr;

	SInt32	refreshRate = 0;
	CFNumberGetValue( (CFNumberRef) CFDictionaryGetValue( (*RLDisplayCurrentMode)( displayID ), kRLDisplayRefreshRate ), kCFNumberSInt32Type, &refreshRate );
	if( 0 == refreshRate )
		throw OSStatus( rlRefreshRateNotAvailable );

	OSStatus err = MPCreateTask( MPTaskProcedure, this, 16 * 1024, NULL, NULL, NULL, 0, &task );
	if( err )
		throw err;

	if( error )
		throw error;
}

CocoaRetraceProc::~CocoaRetraceProc()
{
	if( task )
		MPTerminateTask( task, noErr );
	task = NULL;
}

OSStatus CocoaRetraceProc::MPTaskProcedure( void *parameter )
{
	CocoaRetraceProc	*proc = (CocoaRetraceProc *) parameter;
	AbsoluteTime		lastTime = UpTime(), nextTime;

	if( ! proc )
		return -1;

	CGDirectDisplayID	display = proc->displayID;
	CFDictionaryRef		currentMode = (*RLDisplayCurrentMode)( display );
	RLInfo				info;

	memset( &info, 0, sizeof( info ) );
	proc->error = ExtractModeDictionaryInfo( currentMode, &info );

	double	height = info.height;
	double	period = 65536.0 / info.refreshRate;
	double	linesPerSecond = 1.0 / 65536.0 * (double( info.refreshRate ) * double( info.height ));
	double	late;

	lastTime = nextTime = UpTime();
	MPDelayUntil( &nextTime );

	double	beamPosition = (*RLDisplayBeamPosition)( display );
	if( beamPosition > height )
		beamPosition = 0;
	beamPosition = (height - beamPosition) / linesPerSecond;	//now in seconds to the bottom
	nextTime = AddAbsoluteToAbsolute( UpTime(), SecondsToAbsolute( beamPosition ) );

	while( ! proc->error )
	{
		MPDelayUntil( &nextTime );

		double			beamPosition = (*RLDisplayBeamPosition)( display );
		AbsoluteTime	now = UpTime();
		double			elapsed = AbsoluteToSeconds( now ) - AbsoluteToSeconds( lastTime );

		late = AbsoluteToSeconds( now ) - AbsoluteToSeconds( nextTime );

		//Correct by the beam, in seconds, unless something held the task up
		if( __fabs( late ) < 0.1 * period )
		{
			if( beamPosition > 0.5 * height )
				beamPosition -= height;
			beamPosition = 0.3 * beamPosition / linesPerSecond;
		}
		else
			beamPosition = 0;

		lastTime = nextTime;
		nextTime = AddAbsoluteToAbsolute( nextTime, SecondsToAbsolute( period - beamPosition ) );

		proc->RetraceFunction();
	}

	proc->task = NULL;

	return late;
}

double AbsoluteToSeconds( AbsoluteTime time )
{
	Nanoseconds		nanoseconds = AbsoluteToNanoseconds( time );

	return UnsignedWideToUInt64( nanoseconds ) * 1e-9;
}

AbsoluteTime SecondsToAbsolute( double seconds )
{
	UInt64	nanoseconds = seconds * 1e9;

	return NanosecondsToAbsolute( UInt64ToUnsignedWide( nanoseconds ) );
}
