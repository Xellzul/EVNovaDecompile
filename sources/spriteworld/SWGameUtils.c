/* small helpers for a game: random numbers, rectangles, menu bar, screen depth */
#include "spriteworld.h"
#include "game.h"

// i386 0x000c9346 ppc 0x000d52e4
void Randomize( void )
{
    unsigned long   secs;

    GetDateTime( &secs );
    SetQDGlobalsRandomSeed( secs );
}

// i386 0x000c9364 ppc 0x000d5310
short GetRandom(short min, short max)
{
    unsigned short      random;
    long                range, temp;

    random = Random();
    range = (max - min) + 1;
    temp = (random * range) / 65536;
    random = temp + min;

    return random;
}

// i386 0x000c93a5 ppc 0x000d5360
unsigned short  GetUnsignedRandom(unsigned short min, unsigned short max)
{
    unsigned short  random;
    unsigned long   range, temp;

    random = Random();
    range = (max - min) + 1;
    temp = (random * range) / 65536;
    random = temp + min;

    return random;
}

// i386 0x000c93dd ppc 0x000d53ac
void CenterRect(Rect *rectA, Rect *rectB)
{
    short width = (rectA->right - rectA->left);
    short height = (rectA->bottom - rectA->top);

    rectA->left = rectB->left + (((rectB->right - rectB->left) / 2) - (width / 2));
    rectA->top = rectB->top + (((rectB->bottom - rectB->top) / 2) - (height / 2));
    rectA->right = rectA->left + width;
    rectA->bottom = rectA->top + height;
}

Boolean     eventMaskIsGood = false;

// i386 0x000c9478 ppc 0x000d5430
void    AlignRect(Rect* rectP)
{
    short   rectWidth, overflow;

    rectWidth = rectP->right - rectP->left;
    overflow = rectP->left & 3;
    rectP->left = rectP->left>>2<<2;
    if (overflow > 2)
        rectP->left += 4;
    rectP->right = rectP->left + rectWidth;
}

// i386 0x000c94c1 ppc 0x000d546c
Boolean     ResourceExists(ResType resourceType, short resID)
{
    Boolean doesExist;
    Handle  resourceHandle;

    resourceHandle = GetResource(resourceType, resID);
    if (resourceHandle != NULL)
    {
        doesExist = true;
        ReleaseResource(resourceHandle);
    }
    else
        doesExist = false;

    return doesExist;
}

// i386 0x000c94f2 ppc 0x000d54a4
void AllowKeyUpEvents( void )
{
    eventMaskIsGood = true;
}

// i386 0x000c94fe ppc 0x000d54b4
void RestoreEventMask( void )
{
}

// i386 0x000c9503 ppc 0x000d54b8
RgnHandle   SWHideMenuBar(GrafPtr grafPort)
{
    HideMenuBar();
    return NULL;
}

// i386 0x000c9512 ppc 0x000d54dc
void KeepMenuBarHidden(GrafPtr grafPort)
{
}

// i386 0x000c9517 ppc 0x000d54e0
void SWShowMenuBar(GrafPtr grafPort)
{
    ShowMenuBar();
}

short gOldEventMask;
short gOldMBarHeight;
RgnHandle gOldVisRgn = NULL;
RgnHandle gUpdateRgn = NULL;
Boolean gControlStripWasVisible = false;

/* how many bits a pixel of the screen has */
// i386 0x000c9520 ppc 0x000d54e4
short GetGDeviceDepth( GDHandle theGDH )
{
    long            response;
    PixMapHandle    thePixMap;

    Gestalt(gestaltQuickdrawFeatures, &response);
    if ( !(response & (1 << gestaltHasColor)) )
        return 1;
    else
    {
        thePixMap = (**theGDH).gdPMap;
        return (**thePixMap).pixelSize;
    }
}

// i386 0x000c9554 ppc 0x000d553c
void    RestoreSystemPalette( void )
{
    RestoreDeviceClut(nil);
    PaintBehind(FrontWindow(), GetGrayRgn());
    PaintOne(nil, GetGrayRgn());
    DrawMenuBar();
}

// i386 0x000c959e ppc 0x000d5590
Boolean     HasSystem7( void )
{
    long    gestaltResponse;
    OSErr   err;

    err = Gestalt( gestaltSystemVersion, &gestaltResponse );
    return ( err == noErr && ((unsigned long)gestaltResponse >= 0x0700));
}

// i386 0x000c95d1 ppc 0x000d55d8
void HideControlStrip( void )
{
}

#define kFullShade 32 /* of a blend; a particle fades over its last 32 ticks */

static ParticlePtr gParticleArray = NULL;
static long gLowestUnusedElement = 0;
static long gLastElementInUse = 0;
static long gNumberOfParticlesActive = 0;
static long gGravity = 0;
static unsigned long gNumArrayElements = 0;
static Boolean gParticlesInitialized = false;
static int scrollOffsetHoriz = 0;
static int scrollOffsetVert = 0;

// i386 0x000c95d6 ppc 0x000d55dc
void RestoreControlStrip(void)
{
}

// i386 0x000c95db ppc 0x000d55e0
short GetDepthFromGlobalRect( Rect* globalRect )
{
    long            response;
    GDHandle        rectGDH;
    short           depth;

    Gestalt(gestaltQuickdrawFeatures, &response);
    if ( !(response & (1 << gestaltHasColor)) )
    {
        depth = 1;
    }
    else
    {
        rectGDH = GetMaxDevice( globalRect );
        depth = GetGDeviceDepth( rectGDH );
    }

    return depth;
}

// i386 0x000c963d ppc 0x000d5668
short GetDepthFromWindow( WindowPtr theWindow )
{
    GWorldPtr       oldGWorld, windowGWld;
    GDHandle        oldGDH, windowGDH;
    short           depth;
    long            response;

    Gestalt(gestaltQuickdrawFeatures, &response);
    if ( !(response & (1 << gestaltHasColor)) )
        depth = 1;
    else
    {
        GetGWorld( &oldGWorld, &oldGDH );
        SetPort( GetWindowPort( theWindow ) );
        GetGWorld( &windowGWld, &windowGDH );
        depth = GetGDeviceDepth( windowGDH );
        SetGWorld( oldGWorld, NULL );
    }

    return depth;
}
