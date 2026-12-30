// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* text centred in a rectangle */
#include "macport.h"
#include "cefix.h"
#if !TARGET_OS_MAC && NOVA_VER <= 10006
#include "burger.h"
#include "render.h"
#endif

EXTERN_C_BEGIN

#if !TARGET_OS_MAC && NOVA_VER <= 10006
// WIN106: 0x004a8b10
void DrawCStringCentered(const char *text, int left, int right, int v)
{
    Str255 str;

    CStr2PStr((char *)str, text);
    DrawCenteredText(str, left, right, v);
}
#endif

// FUNCTION: EVNOVA 0x004622f0
// MAC: _DrawCenteredText i386 0x0000263d ppc 0x00003058
#if !TARGET_OS_MAC && NOVA_VER <= 10006
void DrawCenteredText(const unsigned char *str, int left, int right, int v)
{
    int width;

    width = StringWidth(str);
    MoveTo(((left + right) >> 1) - (width >> 1), v);
    DrawString(str);
}
#else
void DrawCenteredText(const unsigned char *str, short left, short right, short v)
{
    short width;

    width = StringWidth(str);
#ifdef CEFIX /* F12.39 */
    CE_SetPen((left + right) / 2 - width / 2, v);
#else
    MoveTo((left + right) / 2 - width / 2, v);
#endif
    DrawString(str);
}
#endif

EXTERN_C_END
