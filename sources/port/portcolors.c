/* QuickDraw's colour constants, as pointers to records */
#include "macport.h"

RGBColor *blackColor = &blackRGB;                        /* 0x00575acc */

static RGBColor whiteRGB = { 0xffff, 0xffff, 0xffff };   /* 0x00575ad0 */
RGBColor *whiteColor = &whiteRGB;                        /* 0x00575ad8 */

RGBColor rgbRed = { 0xffff, 0x0000, 0x0000 };            /* 0x00575adc */
RGBColor *redColor = &rgbRed;                            /* 0x00575ae4 */

static RGBColor rgbCyan = { 0x0000, 0xffff, 0xffff };    /* 0x00575ae8 */
RGBColor *cyanColor = &rgbCyan;                          /* 0x00575af0 */
