// COMPILE: -opt level=4,intrinsics,noieeefp -inline auto -align 4 -Cpp_exceptions off -proc pentium4 -lang c++ -bool off -str pool
// COMPILE-WHY: BurgerLib's line
/* BurgerLib's hand-written fixed-point multiply */

#include "burgertypes.h"
#include "burger.h"

#ifdef __cplusplus
extern "C" {
#endif

int32_t BurgerSndKillProcs[3];                   /* 0x00870d9c */
ULong BurgerSndExitIn;                           /* 0x0086ffec */

/* hand assembly there too */
// FUNCTION: EVNOVA 0x004f1c70
NAKED int32_t IMFixMul(int32_t InputA, int32_t InputB)
{
    __asm {
        mov     eax, dword ptr [esp + 4]
        mov     edx, dword ptr [esp + 8]
        imul    edx
        cmp     edx, 0x8000
        jge     overflow
        cmp     edx, 0xffff8000
        jl      underflow
        shrd    eax, edx, kFixedShift
        ret
        align   16
    overflow:
        mov     eax, kFixedMax
        ret
    underflow:
        mov     eax, kFixedMin
        ret
    }
}

#ifdef __cplusplus
}
#endif
