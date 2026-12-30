#ifndef RL_COCOA_DISPLAY
#define RL_COCOA_DISPLAY

#include "RLDisplay.h"
#include <CFBundle.h>
#include <CGDirectDisplay.h>
#include <Multiprocessing.h>

//The CoreGraphics functions of Mac OS X
class CocoaDisplay : public RLDisplay
{
	public:
		virtual OSStatus	GetCurrentDrawingInfo( RLDrawInfo *info ) const;	
		virtual OSStatus	GetCurrentScreenSetting( RLInfo *info ) const;
		virtual UInt32		GetColorDepthsAtThisResolution( void ) const;
		virtual OSStatus	GetGamma( RLGammaTable *gamma ) const;
		virtual RLInfo		*GetResolutionList( unsigned long *listCount ) const;
		virtual	void		DisposeResolutionList( RLInfo *list ) const;
		virtual OSStatus	SaveIconPositions( Handle *iconPositions ) const;

		virtual OSStatus	AcquireDesktop( WindowRef *newWindow, const RGBColor *color );
		virtual OSStatus	ReleaseDesktop( void );
		virtual OSStatus	SetColorDepth( UInt32 newColorDepth );
		virtual OSStatus	SetGamma( const RLGammaTable *gamma );
		virtual OSStatus	SetResolution( long opaqueModeID );
		virtual OSStatus	SetResolutionAndColorDepth( long opaqueModeID, UInt32 newColorDepth ); 
		virtual OSStatus	RestoreIconPositions( Handle iconPositions ) const;

		virtual OSStatus	WaitForVerticalRetrace( void );
		virtual RetraceProc	*InstallVerticalRetraceProcedure( VerticalRetraceProcPtr proc, long userData );
		virtual OSStatus	DisposeVerticalRetraceProcedure( RetraceProc *proc );

							CocoaDisplay( const Rect *where ) throw (OSStatus );
		virtual 			~CocoaDisplay();

	protected:
		CGDirectDisplayID	display;
		WindowRef			window;
		Ptr					savedScreen;			//BeginFullScreen's state, NULL when the desktop is not ours
		
		virtual OSStatus	SwitchMode( const CFDictionaryRef newMode );
};

//A task of its own that sleeps from one vertical retrace to the next
class CocoaRetraceProc : public RetraceProc
{
	public:
							CocoaRetraceProc( RLDisplay *display, CGDirectDisplayID displayID, VerticalRetraceProcPtr proc, long userData ) throw (OSStatus);
		virtual				~CocoaRetraceProc();

	protected:
		CGDirectDisplayID	displayID;
		OSStatus			error;					//ends the task
		MPTaskID			task;

		static OSStatus		MPTaskProcedure( void *parameter );
};

// The initilization / cleanup functions for the cocoa API
OSStatus 	LoadDirectDisplayAPI( const FSSpec &ourLib );
void 		CleanUpDirectDisplayAPI( void );

Rect		*GetCocoaDisplayList( UInt32 *listSize );
void		DisposeCocoaDisplayList( Rect *displayList );

#endif //RL_COCOA_DISPLAY
