// COMPILE: -opt level=4,intrinsics,noieeefp -inline auto -align 4 -Cpp_exceptions off -proc pentium4 -lang c++ -bool off -str pool
// COMPILE-WHY: BurgerLib's line
/* BurgerLib InMouseWin95 */

#include <stdlib.h>

#include "burgertypes.h"
#include "burger.h"
#include "win32.h"

#ifdef __cplusplus
extern "C" {
#endif

Word MousePresent;                               /* 0x008701b8 */
static unsigned char Once;                       /* 0x00865ab0 */

// FUNCTION: EVNOVA 0x004d7af0
unsigned int MouseInit(void)
{
    MousePresent = 1;
    return 1;
}

// FUNCTION: EVNOVA 0x004d7b00
void MouseDestroy(void)
{
}

// FUNCTION: EVNOVA 0x004d7b10
Word MouseReadButtons(void)
{
    return Win95MouseButton;
}

/* both axes are kept inside the range */
// FUNCTION: EVNOVA 0x004d7b20
void MouseReadAbs(int32_t *x, int32_t *y)
{
    int32_t p;

    if (x != 0) {
#if NOVA_VER <= 10006
        p = (short)Win95MouseX;
#else
        p = Win95MouseX;
#endif
        if (p < 0)
            p = 0;
        if (p >= (int32_t)ScreenWidth)
            p = ScreenWidth - 1;
        *x = p;
    }
    if (y != 0) {
#if NOVA_VER <= 10006
        p = (short)Win95MouseY;
#else
        p = Win95MouseY;
#endif
        if (p < 0)
            p = 0;
        if (p >= (int32_t)ScreenHeight)
            p = ScreenHeight - 1;
        *y = p;
    }
}

// FUNCTION: EVNOVA 0x004d7b80
void KillClipping(void)
{
    ClipCursor(0);
}

// FUNCTION: EVNOVA 0x004d7ba0
void MouseSetRange(Word x, Word y)
{
    RECT bounds;
    POINT origin;

    if (Once == 0) {
        Once = 1;
        atexit(KillClipping);
    }
    if (VideoFullScreen != 0) {
        bounds.left = 0;
        bounds.top = 0;
        bounds.right = x;
        bounds.bottom = y;
        Win95DestScreenX = 0;
        Win95DestScreenY = 0;
        ClipCursor(&bounds);
    } else {
        origin.x = 0;
        origin.y = 0;
        if (Win95MainWindow != 0)
            ClientToScreen((HWND)Win95MainWindow, &origin);
        Win95DestScreenX = origin.x;
        Win95DestScreenY = origin.y;
        ClipCursor(0);
    }
}

#ifdef __cplusplus
}
#endif
