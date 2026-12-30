/* the prefix of mac 1.1.1: the Toolbox is the 10.4u SDK's own */
#include <Carbon/Carbon.h>
#ifndef RT3_LIBRARY
#include <QuickTime/QuickTime.h>
#endif
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>
#include <math.h>

/* the win port's calling-convention keywords */
#define __stdcall
#define __cdecl
#define __declspec(x)

/* the win headers name the C library's FILE `struct _FILE' (MSL); the SDK's is struct __sFILE */
#define _FILE __sFILE

/* BurgerLib's on Windows */
#define ReadTick TickCount

/* gcc's __FILE__ for the engine sources on the 1.1.1 build machine */
#define kEngineSourceDir "/Users/jerome/Ambrosia/ev_nova1.1.0/sources/3rdparty/ev_nova/source/"
