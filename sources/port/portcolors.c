// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
// LINK: after setup; data EVNOVA 0x00575acc
/* QuickDraw's colour constants, as pointers to records */
#include "macport.h"

EXTERN_C_BEGIN

#if NOVA_VER > 10006 /* there the colours are InitColors' */
RGBColor *blackColor = &blackRGB;                        /* 0x00575acc */

static RGBColor whiteRGB = { 0xffff, 0xffff, 0xffff };   /* 0x00575ad0 */
RGBColor *whiteColor = &whiteRGB;                        /* 0x00575ad8 */

RGBColor rgbRed = { 0xffff, 0x0000, 0x0000 };            /* 0x00575adc */
RGBColor *redColor = &rgbRed;                            /* 0x00575ae4 */

static RGBColor rgbCyan = { 0x0000, 0xffff, 0xffff };    /* 0x00575ae8 */
RGBColor *cyanColor = &rgbCyan;                          /* 0x00575af0 */
#endif

EXTERN_C_END
