// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
#include "macport.h"
#if !TARGET_OS_MAC && NOVA_VER <= 10006
#include "burger.h"
#include "spriteworld.h"
#endif

EXTERN_C_BEGIN

#if !TARGET_OS_MAC && NOVA_VER <= 10006
// WIN106: 0x004c3350
short GetRandom(short min, short max)
{
    return RndGetRandom(&RndMain, max - min) + min;
}
#endif

// FUNCTION: EVNOVA 0x0047b710
// MAC: _CenterRect i386 0x000c93dd ppc 0x000d53ac
void CenterRect(Rect *rectA, Rect *rectB)
{
    short width = (rectA->right - rectA->left);
    short height = (rectA->bottom - rectA->top);

    rectA->left = rectB->left + (((rectB->right - rectB->left) / 2) - (width / 2));
    rectA->top = rectB->top + (((rectB->bottom - rectB->top) / 2) - (height / 2));
    rectA->right = rectA->left + width;
    rectA->bottom = rectA->top + height;
}

EXTERN_C_END
