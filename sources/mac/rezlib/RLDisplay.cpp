#include <DriverServices.h>
#include <Math64.h>
#include "RLDisplay.h"
#include "RLClassicDisplay.h"
#include "RLCocoaDisplay.h"

Boolean	isInitted = false;		//true if the library has loaded itself. Generally remains false until the first call to MakeNewRLDisplay
Boolean usingCocoa = false;		//true if the library has loaded itself to use the Cocoa API (CGDirectDisplay)
FSSpec 	ourLib = { 0, 0, "\p" }; //The FSSpec for this library
Handle	gDITL = NULL;			//A handle to a dialog item list for the dialog box for confirming that a resolution works
NumVersion	gVersion = { 0x01, 0x15, alphaStage, 0 };	//overwritten by the first 'vers' resource

RLDisplay *MakeNewRLDisplay( const Rect *where ) throw (OSStatus )
{
	//Init the appropriate display object
	if( usingCocoa )
		return new CocoaDisplay( where );
	else
		return MakeNewClassicDisplay( where );
}

#pragma mark -

extern "C" {
OSStatus 	__myinitialize(CFragInitBlockPtr ibp);
void 	__myterminate(void);
OSStatus  __initialize(CFragInitBlockPtr ibp);
void  __terminate(void);
}


OSStatus 	__myinitialize(CFragInitBlockPtr ibp)
{
	OSStatus	err;

	//Call the parent __initialize that the compiler sets up first
	if( Ptr(__initialize ) != Ptr(kUnresolvedCFragSymbolAddress) )
		err = __initialize(ibp);

	if (err != noErr)
		return (err);
	
	// we should always be kDataForkCFragLocator when we are a shared library.
	// assuming this is is the case, we want to get our volume and parent directory
	// id so that we can open the accompanying library for OS X.
	if (ibp->fragLocator.where != kDataForkCFragLocator)
		return (-1);

	//Record our FSSpec in case we need it later
	BlockMoveData( ibp->fragLocator.u.onDisk.fileSpec, &ourLib, sizeof( ourLib ) );
	
	//Load the dialog item list for our AskIfNewResolutionWorks() function
	{
		SInt32 oldResFile = CurResFile();
		SInt32 newResFile = FSpOpenResFile( ibp->fragLocator.u.onDisk.fileSpec, fsRdPerm );
		if( -1 == newResFile )
			return ResError();
		
		UseResFile( newResFile );	
		gDITL = Get1Resource( 'DITL', 27398 );
		if( gDITL )
			DetachResource( gDITL );
		err = ResError();		

		Handle vers = Get1Resource( 'vers', 128 );
		if( vers )
		{
			gVersion = **(NumVersion**) vers;
			ReleaseResource( vers );
		}

		CloseResFile( newResFile );
		UseResFile( oldResFile );
		err = ResError();
	}	
	
	//Initialize
	if( ! isInitted )
	{
		//Check to see if we are running under MacOS X
		long systemVersion = 0;
		OSStatus err = Gestalt(gestaltSystemVersion, &systemVersion);
		if (err)
			return err;
		
		Debugger();

		if( systemVersion > 0x09FF)
		{
			err = LoadDirectDisplayAPI( ourLib );
			usingCocoa = true;
		}
		else
		{
			err = InitDisplayManagerCallbacks();
			usingCocoa = false;
		}

		if( noErr == err )
			isInitted = true;
	}
	
	return (err);
}

void 	__myterminate(void)
{

	if( isInitted )
	{
		if( usingCocoa )
			CleanUpDirectDisplayAPI();
		else
			CleanUpDisplayManagerCallbacks();

		isInitted = false;
		usingCocoa = false;
	}

	if( Ptr(__terminate) != Ptr(kUnresolvedCFragSymbolAddress) )
		__terminate();
}


#pragma mark -

RLDisplay::~RLDisplay()
{
}

#pragma mark -



ScreenRef	NewScreenRef( const Rect *where, OSStatus *error )
{
	RLDisplay *display = NULL;
	try
	{
		display = MakeNewRLDisplay( where );
		if( ! display )
			throw OSStatus( rlOutOfMemory );
		if( error )
			*error = noErr;
	}
	catch( OSStatus err )
	{
		if( error )
			*error = err;	
	}

	return ScreenRef( display );
}

void		DisposeScreenRef( ScreenRef display )
{
	delete (RLDisplay *) display;
}

Rect		*GetDisplayList( UInt32 *listSize )
{
	if( usingCocoa )
		return GetCocoaDisplayList( listSize );
	else
		return GetClassicDisplayList( listSize );
}

void		DisposeDisplayList( Rect *displayList )
{
	if( usingCocoa )
		DisposeCocoaDisplayList( displayList );
	else
		DisposeClassicDisplayList( displayList );
}

OSStatus	GetCurrentSetting( ScreenRef screen, RLInfo *info )
{
	RLDisplay *display = (RLDisplay *) screen;
	
	if( ! display )
		return rlInvalidScreenRef;
	
	if( ! info )
		return paramErr;

	if( info->_unused )
		return paramErr;

	return display->GetCurrentScreenSetting( info );	
}

UInt32		GetColorDepthsAtThisResolution( ScreenRef screen )
{
	RLDisplay *display = (RLDisplay *) screen;
	
	if( ! display )
		return noErr;
	
	return display->GetColorDepthsAtThisResolution();	
}

RLInfo		*GetResolutionList( ScreenRef screen, unsigned long *listEntryCount )
{
	RLDisplay *display = (RLDisplay *) screen;
	
	if( ! display )
	{
		if( listEntryCount )
			*listEntryCount = 0;
		return NULL;
	}
	
	return display->GetResolutionList( listEntryCount );	
}

void		DisposeResolutionList( ScreenRef screen, RLInfo *list )
{
	RLDisplay *display = (RLDisplay *) screen;
	
	if( ! display )
		return;
	
	return display->DisposeResolutionList( list );	
}

OSStatus	SetColorDepth( ScreenRef screen, UInt32 colorDepth )
{
	RLDisplay *display = (RLDisplay *) screen;
	
	if( ! display )
		return noErr;
	
	return display->SetColorDepth( colorDepth );	
}

OSStatus	SetResolution( ScreenRef screen, UInt32 resolutionID )
{
	RLDisplay *display = (RLDisplay *) screen;
	
	if( ! display )
		return noErr;
	
	return display->SetResolution( resolutionID );	
}

OSStatus	SetResolutionAndColorDepth( ScreenRef screen, UInt32 resolutionID, UInt32 colorDepth )
{
	RLDisplay *display = (RLDisplay *) screen;
	
	if( ! display )
		return noErr;
	
	return display->SetResolutionAndColorDepth( resolutionID, colorDepth );	
}

OSStatus	AskIfNewResolutionWorks( ScreenRef screen )
{
	if( ! screen )
		return noErr;

	RLDrawInfo 	screenData;
	Rect		dialogBounds = {0,0,130, 340};
	OSStatus 	error = GetCurrentScreenDrawingInfo( screen, &screenData );
	if( error )
		return error;
	
	Handle ditlCopy = gDITL;
	
	HandToHand( &ditlCopy );
	
	//Center the dialog rect on the screen
	{
		SInt32 horizontalOffset = (SInt32( screenData.bounds.right) + SInt32( screenData.bounds.left ) - SInt32(dialogBounds.right) +  SInt32(dialogBounds.left) ) / 2;
		SInt32 verticalOffset = (SInt32( screenData.bounds.bottom) + SInt32( screenData.bounds.top ) - SInt32(dialogBounds.bottom) +  SInt32(dialogBounds.top) ) / 2;
		dialogBounds.left += horizontalOffset;
		dialogBounds.right += horizontalOffset;
		dialogBounds.top += verticalOffset;
		dialogBounds.bottom += verticalOffset;
	}
	
	//Init a new dialog hidden
	DialogPtr dialog =  NewFeaturesDialog( NULL, &dialogBounds, "\pResolution Verification", true, kWindowModalDialogProc,
									(WindowPtr) -1L, false, TickCount(), ditlCopy, 0 );
	if( ! dialog )
		return rlOutOfMemory;
	
	//Make sure the dialog cancel item is button # 2	
	SetDialogCancelItem( dialog, 2 );

	//Set dialog to timeout after 5 seconds	
	SetDialogTimeout( dialog, 2, 5 );

	for( bool done = false; !done; )
	{
		short itemHit = 0;
		ModalDialog ( NULL, &itemHit );  

		switch( itemHit )
		{
			case 2:	//cancel
				done = true;
				error = rlRezNotFound;
				break;

			case 3:	//ok
				done = true;
				error = noErr;
				break;		
		}	
	}
	
	DisposeDialog( dialog );

	return error;
}

OSStatus	GetCurrentScreenDrawingInfo( ScreenRef screen, RLDrawInfo *info )
{
	RLDisplay *display = (RLDisplay *) screen;
	
	if( ! display )
		return noErr;
	
	return display->GetCurrentDrawingInfo(  info );	
}

OSStatus	WaitForVerticalRetrace( ScreenRef screen )
{
	RLDisplay *display = (RLDisplay *) screen;
	
	if( ! display )
		return noErr;
	
	return display->WaitForVerticalRetrace();	
}

RetraceProcRef	InstallVerticalRetraceProcedure( ScreenRef screen, VerticalRetraceProcPtr proc, long userData )
{
	RLDisplay *display = (RLDisplay *) screen;
	
	if( ! display || ! proc )
		return NULL;
	
	return RetraceProcRef( display->InstallVerticalRetraceProcedure( proc, userData ) );	
}

void		DisposeVerticalRetraceProcedure( RetraceProcRef proc )
{
	RetraceProc *retraceProc = (RetraceProc *) proc;

	if( ! retraceProc )
		return;

	RLDisplay *display = retraceProc->GetDisplay();
	if( display )
		display->DisposeVerticalRetraceProcedure( retraceProc );
}

OSStatus	GetGamma( ScreenRef screen, RLGammaTable *gamma )
{
	RLDisplay *display = (RLDisplay *) screen;
	
	if( ! display )
		return rlInvalidScreenRef;
	
	return display->GetGamma( gamma );	
}

OSStatus	SetGamma( ScreenRef screen, const RLGammaTable *gamma )
{
	RLDisplay *display = (RLDisplay *) screen;
	
	if( ! display )
		return noErr;
	
	return display->SetGamma( gamma );	
}

OSStatus	FadeToColor( ScreenRef screen, const RGBColor *color, float seconds )
{
	RLGammaTable	gamma;

	if( ! screen )
		return rlInvalidScreenRef;

	float	red = color->red / 65535.0;
	float	green = color->green / 65535.0;
	float	blue = color->blue / 65535.0;

	for( int i = 0; i < 256; i++ )
	{
		gamma.red[i] = red;
		gamma.green[i] = green;
		gamma.blue[i] = blue;
	}

	return FadeToGamma( screen, &gamma, double( seconds ) );
}

//in seconds
double GetCurrentTime( void )
{
	Nanoseconds		time = AbsoluteToNanoseconds( UpTime() );

	return UnsignedWideToUInt64( time ) * 1e-9;
}

OSStatus	FadeToGamma( ScreenRef screen, const RLGammaTable *gamma, float seconds )
{
	if( ! gamma )
		return paramErr;

	double			startTime = GetCurrentTime();
	double			endTime = startTime + seconds;
	RLGammaTable	startGamma, currentGamma;

	OSStatus err = GetGamma( screen, &startGamma );
	if( err )
		return err;

	for( double time = GetCurrentTime(); time < endTime && ! err; time = GetCurrentTime() )
	{
		double	fraction = (time - startTime) / seconds;

		for( int i = 0; i < 256; i++ )
		{
			currentGamma.red[i] = startGamma.red[i] + fraction * (gamma->red[i] - startGamma.red[i]);
			currentGamma.green[i] = startGamma.green[i] + fraction * (gamma->green[i] - startGamma.green[i]);
			currentGamma.blue[i] = startGamma.blue[i] + fraction * (gamma->blue[i] - startGamma.blue[i]);
		}

		err = SetGamma( screen, &currentGamma );
	}

	return SetGamma( screen, gamma );
}

OSStatus	AcquireDesktop( ScreenRef screen, WindowRef *window, const RGBColor *color )
{
	RLDisplay *display = (RLDisplay *) screen;
	
	if( ! display )
		return noErr;
	
	return display->AcquireDesktop( window, color );	
}

OSStatus	ReleaseDesktop( ScreenRef screen )
{
	RLDisplay *display = (RLDisplay *) screen;
	
	if( ! display )
		return noErr;
	
	return display->ReleaseDesktop();	
}

OSStatus	SaveIconPositions( ScreenRef screen, Handle *iconPositions )
{
	RLDisplay *display = (RLDisplay *) screen;
	
	if( ! display )
		return noErr;
	
	return display->SaveIconPositions( iconPositions );	
}

OSStatus	RestoreIconPositions( ScreenRef screen, Handle iconPositions )
{
	RLDisplay *display = (RLDisplay *) screen;
	
	if( ! display )
		return noErr;
	
	return display->RestoreIconPositions( iconPositions );	
}

OSStatus	GetRezLibVersion( NumVersion *version )
{
	if( ! version )
		return paramErr;

	BlockMoveData( &gVersion, version, sizeof( gVersion ) );
	return noErr;
}

#pragma mark -

void RetraceProc::RetraceFunction( void )
{
	if( proc )
		(*proc)( userData );
}

RetraceProc::~RetraceProc()
{
	proc = NULL;
}

RetraceProc::RetraceProc( RLDisplay *theDisplay, VerticalRetraceProcPtr theProc, long theUserData )
{
	proc = theProc;
	userData = theUserData;
	display = theDisplay;
}
