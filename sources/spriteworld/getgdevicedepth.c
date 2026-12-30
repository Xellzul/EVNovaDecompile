/* how many bits a pixel of the screen has */
#include "macport.h"

short gOldEventMask;
short gOldMBarHeight;
RgnHandle gOldVisRgn = NULL;
RgnHandle gUpdateRgn = NULL;
Boolean gControlStripWasVisible = false;

// FUNCTION: EVNOVA 0x0047b7c0
short GetGDeviceDepth(GDHandle theGDH)
{
    return 16;
}
