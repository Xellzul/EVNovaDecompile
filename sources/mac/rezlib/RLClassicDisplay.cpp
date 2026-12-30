#include <CodeFragments.h>
#include <Devices.h>
#include <DiskInit.h>
#include <Movies.h>
#include <fp.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>
#include "RLClassicDisplay.h"
#include "RLSwitchResDisplay.h"

pascal void DisplaySearch(void *userData, DMListIndexType itemIndex, DMDisplayModeListEntryPtr displayModeInfo);
pascal void ExtractResolutionInfo(void *userData, DMListIndexType itemIndex, DMDisplayModeListEntryPtr displayModeInfo);
pascal void ExtractSwitchInfo( void *userData, DMListIndexType itemIndex, DMDisplayModeListEntryPtr displayModeInfo);
pascal void MyVBLTask( VBLTaskPtr task );
extern "C" void RetraceCallback( long userData );
DMDisplayModeListIteratorUPP displaySearchUPP = NULL;
DMDisplayModeListIteratorUPP rezInfoExtractorUPP = NULL;
DMDisplayModeListIteratorUPP switchInfoExtractorUPP = NULL;
VBLUPP vblUPP = NULL;

//Retrace.h has it for InterfaceLib alone
enum { uppVBLProcInfo = kRegisterBased | REGISTER_ROUTINE_PARAMETER( 1, kRegisterA0, SIZE_CODE( sizeof( VBLTaskPtr ) ) ) };

//InterfaceLib's functions that CarbonLib does not have
CFragConnectionID interfaceLib = NULL;
pascal OSErr				(*RLPBStatusSync)( ParmBlkPtr paramBlock ) = NULL;
pascal OSErr				(*RLPBControlSync)( ParmBlkPtr paramBlock ) = NULL;
pascal UniversalProcPtr		(*RLNewRoutineDescriptor)( ProcPtr proc, ProcInfoType procInfo, ISAType isa ) = NULL;
pascal void					(*RLDisposeRoutineDescriptor)( UniversalProcPtr proc ) = NULL;
pascal DCtlHandle			(*RLGetDCtlEntry)( short refNum ) = NULL;
pascal OSErr				(*RLSlotVInstall)( QElemPtr vblBlockPtr, short slot ) = NULL;
pascal OSErr				(*RLSlotVRemove)( QElemPtr vblBlockPtr, short slot ) = NULL;

Boolean usingSwitchRes = false;		//true if SwitchRes 2 is installed

typedef struct
{
	VDSwitchInfoRec	switchInfo;
	RLInfo			*hitInfo;
	bool			isAMatch;
}RezSearchInfo;

typedef struct
{
	VDSwitchInfoRec	switchInfo;
	UInt32			colorDepth;
	bool			wasFound;
}RezSwitchInfo;

OSStatus	InitDisplayManagerCallbacks( void )
{
	OSErr err = noErr;

	usingSwitchRes = AreWeUsingSwitchRes();

//Load the functions that Carbon left out
	{
		Ptr		mainAddr = NULL;
		Str255	errorName;
		CFragSymbolClass	symbolClass;

		err = GetSharedLibrary( "\pInterfaceLib", kPowerPCCFragArch, kReferenceCFrag, &interfaceLib, &mainAddr, errorName );
		if( err )
			return err;

		err = FindSymbol( interfaceLib, "\pPBStatusSync", (Ptr*) &RLPBStatusSync, &symbolClass );
		if( ! err )
			err = FindSymbol( interfaceLib, "\pPBControlSync", (Ptr*) &RLPBControlSync, &symbolClass );
		if( ! err )
			err = FindSymbol( interfaceLib, "\pNewRoutineDescriptor", (Ptr*) &RLNewRoutineDescriptor, &symbolClass );
		if( ! err )
			err = FindSymbol( interfaceLib, "\pDisposeRoutineDescriptor", (Ptr*) &RLDisposeRoutineDescriptor, &symbolClass );
		if( ! err )
			err = FindSymbol( interfaceLib, "\pGetDCtlEntry", (Ptr*) &RLGetDCtlEntry, &symbolClass );
		if( ! err )
			err = FindSymbol( interfaceLib, "\pSlotVInstall", (Ptr*) &RLSlotVInstall, &symbolClass );
		if( ! err )
			err = FindSymbol( interfaceLib, "\pSlotVRemove", (Ptr*) &RLSlotVRemove, &symbolClass );
		if( err )
			return err;
	}

//Check for the Display Manager	
	{
		long	dmAttributes = 0;
		err = Gestalt( gestaltDisplayMgrAttr, &dmAttributes );
		bool	isDisplayManagerPresent = dmAttributes & (1 << gestaltDisplayMgrPresent);

		//Check for DM2.0
		if( Ptr(DMNewDisplayModeList) == Ptr( kUnresolvedCFragSymbolAddress ) )
			 isDisplayManagerPresent = false;
			 
		if( ! isDisplayManagerPresent )
			return rlDisplayManager2NotAvailable;
	}
	
//Init our UPP's
	displaySearchUPP = NewDMDisplayModeListIteratorUPP( DisplaySearch );
	rezInfoExtractorUPP = NewDMDisplayModeListIteratorUPP( ExtractResolutionInfo );
	switchInfoExtractorUPP = NewDMDisplayModeListIteratorUPP( ExtractSwitchInfo );
	vblUPP = (VBLUPP) (*RLNewRoutineDescriptor)( (ProcPtr) MyVBLTask, uppVBLProcInfo, kPowerPCISA );

//Make sure that worked
	if( NULL == displaySearchUPP || NULL == rezInfoExtractorUPP || NULL == switchInfoExtractorUPP || NULL == vblUPP )
	{
		CleanUpDisplayManagerCallbacks();		
		return rlOutOfMemory;		
	}

	return noErr;
}

void CleanUpDisplayManagerCallbacks( void )
{
	if( displaySearchUPP )
		DisposeDMDisplayModeListIteratorUPP( displaySearchUPP );
	displaySearchUPP = NULL;
		
	if( rezInfoExtractorUPP )
		DisposeDMDisplayModeListIteratorUPP( rezInfoExtractorUPP );
	rezInfoExtractorUPP = NULL;
	
	if( switchInfoExtractorUPP )
		DisposeDMDisplayModeListIteratorUPP( switchInfoExtractorUPP );
	switchInfoExtractorUPP = NULL;
	
	if( vblUPP )
		(*RLDisposeRoutineDescriptor)( (UniversalProcPtr) vblUPP );
	vblUPP = NULL;

	if( usingSwitchRes )
		UnloadSwitchRes();
	usingSwitchRes = false;

	if( interfaceLib )
		CloseConnection( &interfaceLib );
	interfaceLib = NULL;
}

Rect *GetClassicDisplayList( UInt32 *listSize )
{
	UInt32		count = 0;
	Rect		*list = NULL;
	GDHandle	device;

	for( device = DMGetFirstScreenDevice( dmOnlyActiveDisplays ); device; device = DMGetNextScreenDevice( device, dmOnlyActiveDisplays ) )
		count++;

	if( count )
		list = (Rect*) NewPtr( count * sizeof( Rect ) );

	if( list )
	{
		device = DMGetFirstScreenDevice( dmOnlyActiveDisplays );
		for( UInt32 index = 0; index < count; index++ )
		{
			list[index] = device[0]->gdRect;
			device = DMGetNextScreenDevice( device, dmOnlyActiveDisplays );
		}
	}

	if( listSize )
		*listSize = count;

	return list;
}

void DisposeClassicDisplayList( Rect *displayList )
{
	if( displayList )
		DisposePtr( Ptr( displayList ) );
}

RLDisplay *MakeNewClassicDisplay( const Rect *where ) throw (OSStatus)
{
	if( usingSwitchRes )
		return new SwitchResDisplay( where );
	else
		return new ClassicDisplay( where );
}

pascal void DisplaySearch(void *userData, DMListIndexType itemIndex, DMDisplayModeListEntryPtr displayModeInfo)
{
	RezSearchInfo *searchInfo = (RezSearchInfo*) userData;
	RLInfo			*info = searchInfo->hitInfo;
	
	if( displayModeInfo->displayModeSwitchInfo->csData == searchInfo->switchInfo.csData	)
		for( int depth = 0; depth < displayModeInfo->displayModeDepthBlockInfo->depthBlockCount; depth++ )
			if( displayModeInfo->displayModeDepthBlockInfo->depthVPBlock->depthSwitchInfo[ depth ].csMode == searchInfo->switchInfo.csMode )
			{
				//zero our data field
				memset( info, 0, sizeof( *info ) );

				//Record the resolution information
				info->resolutionID = itemIndex;
				info->refreshRate = displayModeInfo->displayModeResolutionInfo->csRefreshRate;
				info->height = displayModeInfo->displayModeResolutionInfo->csVerticalLines;
				info->width = displayModeInfo->displayModeResolutionInfo->csHorizontalPixels;
				info->isSafe = displayModeInfo->displayModeTimingInfo->csTimingFlags & 1<<kModeSafe;
				info->flags = 0;
				info->colorDepths = displayModeInfo->displayModeDepthBlockInfo->depthVPBlock->depthVPBlock[ depth ].vpPixelSize;

				//Record the name
				const unsigned char *name = (const unsigned char*) displayModeInfo->displayModeName;
				int	length = *name;
				if( length > 31 )
					length = 31;
				if( length == 0 )
				{
					char temp[256] = "";
					
					if( info->refreshRate )
						sprintf( temp, "%i x %i, %1.1fHz", info->width, info->height,  double( info->refreshRate) / 65536.0  );
					else
						sprintf( temp, "%i x %i", info->width, info->height );
						
					length = strlen( temp );
					if( length > 31 )
						length = 31;
					
					BlockMoveData( temp, info->name + 1, length );	
				}
				else
					BlockMoveData( name, info->name, length + 1 );	
				info->name[0] = length;
				
				searchInfo->isAMatch = true;
				break;
			}
		
}

pascal void ExtractResolutionInfo(void *userData, DMListIndexType itemIndex, DMDisplayModeListEntryPtr displayModeInfo)
{
	RLInfo *info = (RLInfo *) userData;
	
	//zero our data field
	memset( info, 0, sizeof( *info ) );
	
	//Record rez info
	info->resolutionID = itemIndex;
	info->refreshRate = displayModeInfo->displayModeResolutionInfo->csRefreshRate;
	info->height = displayModeInfo->displayModeResolutionInfo->csVerticalLines;
	info->width = displayModeInfo->displayModeResolutionInfo->csHorizontalPixels;
	info->isSafe = displayModeInfo->displayModeTimingInfo->csTimingFlags & 1<<kModeSafe;
	info->flags = 0;
	if( displayModeInfo->displayModeTimingInfo->csTimingFlags & 1<<kModeStretched )
		info->flags |= rlStretched;
	if( displayModeInfo->displayModeTimingInfo->csTimingFlags & 1<<kModeRequiresPan )
		info->flags |= rlRequiresPan;
	if( displayModeInfo->displayModeTimingInfo->csTimingFlags & 1<<kModeInterlaced )
		info->flags |= rlInterlaced;
	
	//Record the color depths
	for( int depth = 0; depth < displayModeInfo->displayModeDepthBlockInfo->depthBlockCount; depth++ )
		info->colorDepths |= displayModeInfo->displayModeDepthBlockInfo->depthVPBlock->depthVPBlock[ depth ].vpPixelSize;
	
	//Record the name
	const unsigned char *name = (const unsigned char*) displayModeInfo->displayModeName;
	int	length = *name;
	if( length > 31 )
		length = 31;
	if( length == 0 )
	{
		char temp[256] = "";
		
		if( info->refreshRate )
			sprintf( temp, "%i x %i, %1.1fHz", info->width, info->height,  double( info->refreshRate) / 65536.0  );
		else
			sprintf( temp, "%i x %i", info->width, info->height );
			
		length = strlen( temp );
		if( length > 31 )
			length = 31;
		
		BlockMoveData( temp, info->name + 1, length );	
	}
	else
		BlockMoveData( name, info->name, length + 1 );	
	info->name[0] = length;
}


pascal void ExtractSwitchInfo( void *userData, DMListIndexType itemIndex, DMDisplayModeListEntryPtr displayModeInfo)
{
	itemIndex;
	RezSwitchInfo	*info = (RezSwitchInfo*) userData;

	for( int depth = 0; depth < displayModeInfo->displayModeDepthBlockInfo->depthBlockCount; depth++ )
		if( displayModeInfo->displayModeDepthBlockInfo->depthVPBlock->depthVPBlock[ depth ].vpPixelSize == info->colorDepth )
		{
			info->switchInfo = displayModeInfo->displayModeDepthBlockInfo->depthVPBlock->depthSwitchInfo[ depth ];
			info->wasFound = true;
			break;
		}		

}

//The task stays in the queue for as long as it sets vblCount again
pascal void MyVBLTask( VBLTaskPtr task )
{
	RetraceProc *proc = ((ClassicVBLTask*) task)->proc;

	if( proc )
		proc->RetraceFunction();

	task->vblCount = 1;
}

//Counts the retraces in the long that userData points to
void RetraceCallback( long userData )
{
	long *count = (long*) userData;

	if( count )
		(*count)++;
}

#pragma mark -

OSStatus ClassicDisplay::AcquireDesktop( WindowRef *newWindow, const RGBColor *color )
{
	const RGBColor	black = {0, 0, 0};

	if( savedScreen )
		return noErr;

	if( coveredRgn )
		DisposeRgn( coveredRgn );
	coveredRgn = NULL;

	RgnHandle grayRgn = GetGrayRgn();
	coveredRgn = NewRgn();
	if( coveredRgn )
	{
		Rect bounds = display[0]->gdRect;
		RectRgn( coveredRgn, &bounds );
		DiffRgn( coveredRgn, grayRgn, coveredRgn );
	}

	if( ! color )
		color = &black;

	OSErr err = BeginFullScreen( &savedScreen, display, NULL, NULL, &window, (RGBColor*) color, fullScreenAllowEvents );
	if( window )
	{
		GrafPtr	oldPort;

		GetPort( &oldPort );
		SetPort( GetWindowPort( window ) );
		RGBBackColor( color );
		SetPort( oldPort );
	}

	if( err )
	{
		if( coveredRgn )
			DisposeRgn( coveredRgn );
		coveredRgn = NULL;
	}
	else if( newWindow )
		*newWindow = window;

	return err;
}

ClassicDisplay::ClassicDisplay( const Rect *where ) throw (OSStatus) : RLDisplay( where )
{
	memset( &modeList, 0, sizeof( modeList ) );
	display = NULL;
	modeListItemCount = 0;
	savedScreen = NULL;
	coveredRgn = NULL;
	window = NULL;
	retraceProc = NULL;
	memset( &originalMode, 0, sizeof( originalMode ) );
	OSStatus 	err = noErr;


//Find the display
	{
		const Rect 	defaultRect = {0, 0, 1, 1};
		//If no location is provided, use the origin, which is always the main display
		if( NULL == where )	
			where = &defaultRect;
		
		long	bestArea = 0;
		GDHandle currentDisplay = DMGetFirstScreenDevice( dmOnlyActiveDisplays );
		while( currentDisplay )
		{
			Rect displayRect = currentDisplay[0]->gdRect;
			Rect intersectRect;
			
			if( SectRect( &displayRect, where, &intersectRect ) )
			{
				long newArea = (long( intersectRect.bottom ) - long( intersectRect.top ) ) *
								(long( intersectRect.right ) - long( intersectRect.left ) );
			
				if( newArea > bestArea)
				{
					bestArea = newArea;
					display = currentDisplay;
				}
			}
		
			currentDisplay = DMGetNextScreenDevice( currentDisplay, dmOnlyActiveDisplays );
		}

		if( NULL == display )
			throw OSStatus( rlInvalidDisplayLocation );
	}

	err = DMGetDisplayMode( display, &originalMode );
	if( err )
		throw err;

//Read in the Display Mode List	
	{
		const bool 		kDoNotFailAndReturnTheMainDeviceID = false;
		DisplayIDType id;
		
		err = DMGetDisplayIDByGDevice( display, &id, kDoNotFailAndReturnTheMainDeviceID);
		if( err )
			throw err;
			
		err = DMNewDisplayModeList( id, NULL, NULL, &modeListItemCount, &modeList );
		if( err )
			throw err;
	}
	
}

ClassicDisplay::~ClassicDisplay()
{
	delete retraceProc;
	retraceProc = NULL;

	if( savedScreen )
		ReleaseDesktop();

	//Clean up our mode list
	if( modeList )
		DMDisposeList( modeList );
	modeList = NULL;
	
	//Defensive programming
	display = NULL;
	modeListItemCount = 0;
}

void ClassicDisplay::DisposeResolutionList( RLInfo *list ) const
{
	if( list )
		DisposePtr( Ptr(list) );
}

OSStatus ClassicDisplay::DisposeVerticalRetraceProcedure( RetraceProc *proc )
{
	if( proc != retraceProc )
		return paramErr;

	delete proc;
	retraceProc = NULL;

	return noErr;
}

OSStatus ClassicDisplay::GetCurrentDrawingInfo( RLDrawInfo *info ) const
{
	memset( info, 0, sizeof( *info ) );
	
	PixMapHandle pixMap = display[0]->gdPMap;
	info->bounds =  display[0]->gdRect;
	info->baseAddr = GetPixBaseAddr( pixMap );
	info->bitsPerPixel = pixMap[0]->pixelSize;
	info->rowBytes = GetPixRowBytes( pixMap );

	return noErr;
}

//It would be easier to use a cached current Mode and return data from that. 
//However due to the presence of things like SwitchRez and the fact that other programs
//can switch the resolution each time, we have to actually check
//each time to see what the current mode is. Fortunately, nobody expects much speed
//from routines like these
OSStatus ClassicDisplay::GetCurrentScreenSetting( RLInfo *info ) const
{
	int				rezNumber;
	RezSearchInfo	mode;
	memset( &mode, 0, sizeof( mode ) );
	memset( info, 0, sizeof( *info ) );
	mode.hitInfo = info;

	if( ! info || info->_unused )
		return paramErr;
	
	//Read the current display mode
	OSStatus err = DMGetDisplayMode( display, &mode.switchInfo );
	if( err )
		return err;
		
	//Iterate through the modes until we find the one that corresponds with the current one
	for( rezNumber = 0; rezNumber < modeListItemCount; rezNumber++ )
	{
		err = DMGetIndexedDisplayModeFromList( modeList, rezNumber, 0, displaySearchUPP, (void*) &mode );

		if( err )
			return err;
	
		if( mode.isAMatch )
			break;
	}
	
	//If we looped to the end without finding a hit return an error
	if( info->resolutionID >= modeListItemCount )
		return rlRezNotFound;
				
	return noErr;
}

UInt32 ClassicDisplay::GetColorDepthsAtThisResolution( void ) const
{
	RLInfo	currentRez;
	memset( &currentRez, 0, sizeof( currentRez ) );
	
	OSStatus err = GetCurrentScreenSetting( &currentRez );
	if( err )
		return 0;
	
	err = DMGetIndexedDisplayModeFromList( modeList, currentRez.resolutionID, 0, rezInfoExtractorUPP, &currentRez );
	if( err )
		return 0;
		
	return currentRez.colorDepths;
}

OSStatus ClassicDisplay::GetGamma( RLGammaTable *gamma ) const
{
	if( ! gamma )
		return noErr;

	VDGammaRecord	gammaRecord;
	gammaRecord.csGTable = NULL;

	CntrlParam		request;
	memset( &request, 0, sizeof( request ) );
	request.ioCRefNum = display[0]->gdRefNum;
	request.csCode = cscGetGamma;
	*(VDGammaRecord**) request.csParam = &gammaRecord;

	OSErr err = (*RLPBStatusSync)( (ParmBlkPtr) &request );
	if( err )
		return err;

	GammaTblPtr	table = GammaTblPtr( gammaRecord.csGTable );
	int			dataCount = table->gDataCnt;
	int			channelCount = table->gChanCnt;
	UInt8		*data = &((UInt8*) table)[table->gFormulaSize + offsetof( GammaTbl, gFormulaData )];

	if( 8 != table->gDataWidth )
		return -1;

	for( int index = 0; index < 256; index++ )
	{
		float	position = float( index ) * float( dataCount ) / 256.0f;
		int		low = floor( position );
		int		high = ceil( position );

		gamma->red[index] = (1.0f / 255.0f) * ( float( data[low] ) + ( position - float( low ) ) * float( data[high] - data[low] ) );
	}

	if( 3 == channelCount )
	{
		data += dataCount;
		for( int index = 0; index < 256; index++ )
		{
			float	position = float( index ) * float( dataCount ) / 256.0f;
			int		low = floor( position );
			int		high = ceil( position );

			gamma->green[index] = (1.0f / 255.0f) * ( float( data[low] ) + ( position - float( low ) ) * float( data[high] - data[low] ) );
		}

		data += dataCount;
		for( int index = 0; index < 256; index++ )
		{
			float	position = float( index ) * float( dataCount ) / 256.0f;
			int		low = floor( position );
			int		high = ceil( position );

			gamma->blue[index] = (1.0f / 255.0f) * ( float( data[low] ) + ( position - float( low ) ) * float( data[high] - data[low] ) );
		}
	}
	else
	{
		BlockMoveData( gamma->red, gamma->green, sizeof( gamma->green ) );
		BlockMoveData( gamma->red, gamma->blue, sizeof( gamma->blue ) );
	}

	return noErr;
}

RLInfo *ClassicDisplay::GetResolutionList( unsigned long *listCount ) const
{
	RLInfo *array = (RLInfo*) NewPtr( modeListItemCount * sizeof( RLInfo ) );
	UInt32	size = modeListItemCount;
	
	if( array )
		for( int index = 0; index < size; index++ )
		{
			OSStatus err = DMGetIndexedDisplayModeFromList( modeList, index, 0, rezInfoExtractorUPP, array + index );		
		
			if( err )
			{
				DisposePtr( Ptr( array ) );
				array = NULL;
				size = 0;
				break;
			}
		}	
	
	if( listCount )
		*listCount = size;
		
	return array;
}

RetraceProc *ClassicDisplay::InstallVerticalRetraceProcedure( VerticalRetraceProcPtr proc, long userData )
{
	if( retraceProc )
		delete retraceProc;
	retraceProc = NULL;

	try
	{
		retraceProc = new ClassicRetraceProc( this, display, proc, userData );
	}
	catch( OSStatus err )
	{
	}

	return retraceProc;
}

OSStatus ClassicDisplay::ReleaseDesktop( void )
{
	if( ! savedScreen )
		return noErr;

	//Paint what our window covered and no other window redraws
	if( window && coveredRgn )
	{
		GrafPtr			oldPort = NULL;
		Rect			bounds;
		RGBColor		oldColor;
		const RGBColor	black = {0, 0, 0};
		Point			origin = {0, 0};

		GetPort( &oldPort );
		SetPort( GetWindowPort( window ) );
		GetBackColor( &oldColor );
		RGBBackColor( &black );
		GetWindowPortBounds( window, &bounds );
		ClipRect( &bounds );
		BringToFront( window );

		SetOrigin( origin.h, origin.v );
		LocalToGlobal( &origin );
		SetOrigin( origin.h, origin.v );
		EraseRgn( coveredRgn );
		DisposeRgn( coveredRgn );
		coveredRgn = NULL;

		RGBBackColor( &oldColor );
		SetPort( oldPort );
	}

	OSErr err = EndFullScreen( savedScreen, 0 );
	if( noErr == err )
	{
		savedScreen = NULL;
		window = NULL;
	}

	return err;
}

OSStatus ClassicDisplay::RestoreIconPositions( Handle iconPositions ) const
{
	if( ! iconPositions )
		return paramErr;

	if( NULL == iconPositions )
		return noErr;

	Ptr	savedState = *(Ptr*) iconPositions[0];
	*(Ptr*) iconPositions[0] = NULL;
	DisposeHandle( iconPositions );

	if( savedState )
		return EndFullScreen( savedState, 0 );

	return noErr;
}

//QuickTime's full screen state remembers where the icons are
OSStatus ClassicDisplay::SaveIconPositions( Handle *iconPositions ) const
{
	if( ! iconPositions )
		return paramErr;

	*iconPositions = NewHandle( sizeof( Ptr ) );
	if( *iconPositions )
	{
		Ptr savedState = NULL;
		OSErr err = BeginFullScreen( &savedState, display, NULL, NULL, NULL, NULL, fullScreenDontChangeMenuBar );
		if( err )
		{
			DisposeHandle( *iconPositions );
			*(Ptr*) **iconPositions = NULL;		/* BUG: writes to the block it has just disposed of */
			return err;
		}
		*(Ptr*) **iconPositions = savedState;
	}

	return noErr;
}

OSStatus ClassicDisplay::SetColorDepth( UInt32 newColorDepth )
{	
	RLInfo	currentSetting;
	memset( &currentSetting, 0, sizeof( currentSetting ) );
	
	OSStatus err =	GetCurrentScreenSetting( &currentSetting );
	if( err )
		return err;
	
	if( newColorDepth == currentSetting.colorDepths )
		return noErr;

	RezSwitchInfo	newSetting;
	memset( &newSetting, 0, sizeof( newSetting ) );
	newSetting.colorDepth = newColorDepth;
	err = DMGetIndexedDisplayModeFromList( modeList, currentSetting.resolutionID, 0, switchInfoExtractorUPP, &newSetting );	
	if( err )
		return err;
	
	if( newSetting.wasFound )
		return SwitchMode( newSetting.switchInfo );

	return rlColorDepthNotAvailable;
}

OSStatus ClassicDisplay::SetGamma( const RLGammaTable *gamma )
{
	if( ! gamma )
		return noErr;

	struct
	{
		short	version;
		short	type;
		short	formulaSize;
		short	channelCount;
		short	dataCount;
		short	dataWidth;
		UInt8	red[256];
		UInt8	green[256];
		UInt8	blue[256];
	}table;							//a GammaTbl of three channels without a formula
	VDGammaRecord	gammaRecord;
	gammaRecord.csGTable = Ptr( &table );

	table.version = 0;
	table.type = 0;
	table.formulaSize = 0;
	table.channelCount = 3;
	table.dataCount = 256;
	table.dataWidth = 8;
	for( int index = 0; index < 256; index++ )
	{
		table.red[index] = gamma->red[index] * 255.0;
		table.green[index] = gamma->green[index] * 255.0;
		table.blue[index] = gamma->blue[index] * 255.0;
	}

	CntrlParam		request;
	memset( &request, 0, sizeof( request ) );
	request.ioCRefNum = display[0]->gdRefNum;
	request.csCode = cscSetGamma;
	*(VDGammaRecord**) request.csParam = &gammaRecord;

	OSErr err = (*RLPBControlSync)( (ParmBlkPtr) &request );

	//The driver uses the new table from the next change of the color table on
	if( noErr == err )
	{
		CTabHandle colors = display[0]->gdPMap[0]->pmTable;
		SetEntries( 0, colors[0]->ctSize, colors[0]->ctTable );
	}

	return err;
}

OSStatus ClassicDisplay::SetResolution( long opaqueModeID )
{
	RLInfo	currentSetting;
	memset( &currentSetting, 0, sizeof( currentSetting ) );
	
	if( opaqueModeID < 0 || opaqueModeID >= modeListItemCount )
		return rlRezNotFound;
	
	//Read the current setting
	OSStatus err = GetCurrentScreenSetting( &currentSetting );
	if( err )
		return err;
	
	return SetResolutionAndColorDepth( opaqueModeID, currentSetting.colorDepths );
}

OSStatus ClassicDisplay::SetResolutionAndColorDepth( long opaqueModeID, UInt32 newColorDepth  )
{	
	//Find the new setting based on the current color depth and the new resolution
	RezSwitchInfo	newSetting;
	memset( &newSetting, 0, sizeof( newSetting ) );
	newSetting.colorDepth = newColorDepth;
	OSStatus err = DMGetIndexedDisplayModeFromList( modeList, opaqueModeID, 0, switchInfoExtractorUPP, &newSetting );	
	if( paramErr == err && ! switchInfoExtractorUPP )
	{
		switchInfoExtractorUPP = NewDMDisplayModeListIteratorUPP( ExtractSwitchInfo );
		err = DMGetIndexedDisplayModeFromList( modeList, opaqueModeID, 0, switchInfoExtractorUPP, &newSetting );	
	}
	if( err )
		return err;
		
	//Set the new Rez mode
	if( newSetting.wasFound )
		return SwitchMode( newSetting.switchInfo );

	return rlRezNotFound;
}

OSStatus ClassicDisplay::SwitchMode( const VDSwitchInfoRec &newSettings )
{
	UInt32 displayMode = newSettings.csMode;

	
	return DMSetDisplayMode( display, newSettings.csData, &displayMode, (unsigned long) &newSettings, NULL );
}

OSStatus ClassicDisplay::WaitForVerticalRetrace( void )
{
	try
	{
		volatile long	count = 0;
		ClassicRetraceProc	proc( this, display, RetraceCallback, (long) &count );

		while( ! count )
			;
	}
	catch( OSStatus err )
	{
		return err;
	}

	return noErr;
}

#pragma mark -

ClassicRetraceProc::ClassicRetraceProc( RLDisplay *theDisplay, GDHandle theDevice, VerticalRetraceProcPtr theProc, long theUserData ) throw (OSStatus)
					: RetraceProc( theDisplay, theProc, theUserData )
{
	device = theDevice;
	if( ! vblUPP || ! device )
		throw OSStatus( rlOutOfMemory );

	slot = ((AuxDCEHandle) (*RLGetDCtlEntry)( device[0]->gdRefNum ))[0]->dCtlSlot;

	memset( &vbl, 0, sizeof( vbl ) );
	vbl.proc = this;
	vbl.task.vblAddr = vblUPP;
	vbl.task.vblCount = 1;
	vbl.task.qType = vType;
	vbl.task.qLink = NULL;
	vbl.task.vblPhase = 0;

	OSStatus err = (*RLSlotVInstall)( QElemPtr( &vbl.task ), slot );
	if( err )
		throw err;
}

ClassicRetraceProc::~ClassicRetraceProc()
{
	vbl.task.vblCount = 0;
	(*RLSlotVRemove)( QElemPtr( &vbl.task ), slot );
}
