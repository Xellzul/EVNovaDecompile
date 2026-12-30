// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* the Mac's modifier keys, read off the keyboard */
#include "macport.h"

// FUNCTION: EVNOVA 0x004cea20
int32_t GetKeyModifiers(void)
{
    int32_t mods;

    mods = 0;
    if (KeyboardIsPressed(SC_LEFTSHIFT) || KeyboardIsPressed(SC_RIGHTSHIFT))
        mods |= shiftKey;
    if (KeyboardIsPressed(SC_LEFTCONTROL) || KeyboardIsPressed(SC_RIGHTCONTROL))
        mods |= controlKey;
    if (KeyboardIsPressed(SC_LEFTALT) || KeyboardIsPressed(SC_RIGHTALT))
        mods |= optionKey;
    return mods;
}
