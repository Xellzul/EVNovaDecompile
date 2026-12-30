#ifndef RL_CLASSIC_DISPLAY
#define RL_CLASSIC_DISPLAY

#include "RLDisplay.h"
#include <Retrace.h>
#include <Video.h>
#include <Displays.h>

//The Display Manager and QuickTime under Mac OS 8 and 9
class ClassicDisplay : public RLDisplay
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

							ClassicDisplay( const Rect *where )  throw (OSStatus );
		virtual 			~ClassicDisplay();

	protected:
		GDHandle			display;
		RgnHandle			coveredRgn;				//what our window covers beside the desktop: the menu bar, the corners
		WindowRef			window;
		UInt32				modeListItemCount;
		DMListType			modeList;
		Ptr					savedScreen;			//BeginFullScreen's state, NULL when the desktop is not ours
		RetraceProc			*retraceProc;
		VDSwitchInfoRec		originalMode;
		
		virtual OSStatus	SwitchMode( const VDSwitchInfoRec &newMode ); 
};

/* RLInfo.flags */
enum
{
	rlStretched = 1,
	rlRequiresPan = 2,
	rlInterlaced = 4
};

typedef struct
{
	VBLTask				task;
	RetraceProc			*proc;					//whom the task calls
}ClassicVBLTask;

class ClassicRetraceProc : public RetraceProc
{
	public:
							ClassicRetraceProc( RLDisplay *display, GDHandle device, VerticalRetraceProcPtr proc, long userData ) throw (OSStatus);
		virtual				~ClassicRetraceProc();

	protected:
		GDHandle			device;
		SInt32				slot;
		ClassicVBLTask		vbl;
};

// The initilization / cleanup functions for the classic API
OSStatus	InitDisplayManagerCallbacks( void );
void 		CleanUpDisplayManagerCallbacks( void );

RLDisplay	*MakeNewClassicDisplay( const Rect *where ) throw (OSStatus);
Rect		*GetClassicDisplayList( UInt32 *listSize );
void		DisposeClassicDisplayList( Rect *displayList );

#endif //RL_CLASSIC_DISPLAY
