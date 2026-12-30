// COMPILE: -opt level=4,intrinsics,noieeefp -inline auto -align 4 -Cpp_exceptions off -proc pentium4 -lang c++ -bool off -str pool
// COMPILE-WHY: BurgerLib's line
/* BurgerLib's PowerOf2 and FastStrLen, hand assembly there too */

#include "burgertypes.h"
#include "burger.h"
#if NOVA_VER <= 10006
#include "endianswap.h"
#endif

/* the smallest power of two >= Input, 0x80000000 past 2^30 */
// FUNCTION: EVNOVA 0x004eed80
NAKED Word32 PowerOf2(Word32 Input)
{
    __asm {
        mov     eax, dword ptr [esp + 4]
        cmp     eax, 0x40000000
        ja      big
        cmp     eax, 2
        jbe     done
        dec     eax
        bsr     ecx, eax
        mov     eax, 2
        shl     eax, cl
    done:
        ret
        align   16
    big:
        mov     eax, 0x80000000
        ret
    }
}

#if NOVA_VER <= 10006 /* the names of these three are ours */
// WIN106: 0x004e3d10
NAKED Word32 SwapULong(Word32 val)
{
    __asm {
        mov     eax, dword ptr [esp + 4]
        bswap   eax
        ret
    }
}

// WIN106: 0x004e3d20
NAKED short SwapShort(short val)
{
    __asm {
        mov     al, byte ptr [esp + 5]
        mov     ah, byte ptr [esp + 4]
        ret
    }
}

// WIN106: 0x004e3d30
NAKED Word16 SwapUShort(Word16 val)
{
    __asm {
        mov     al, byte ptr [esp + 5]
        mov     ah, byte ptr [esp + 4]
        ret
    }
}
#endif

/* burger.h maps strlen onto it */
// FUNCTION: EVNOVA 0x004eedb0
NAKED Word FastStrLen(const char *Input)
{
    __asm {
        mov     eax, dword ptr [esp + 4]
        push    ebx
        mov     ebx, eax
        and     eax, 3
        neg     eax
        je      scan
        mov     edx, 0xffffffff
        lea     ecx, [eax * 8 + 0x20]
        shr     edx, cl
        mov     ecx, dword ptr [ebx + eax]
        add     eax, 4
        or      ecx, edx
        mov     edx, ecx
        xor     ecx, 0xffffffff
        sub     edx, 0x1010101
        and     ecx, 0x80808080
        test    ecx, edx
        jne     found
#if NOVA_VER > 10006
        align   16
#endif
    scan:
        mov     edx, dword ptr [ebx + eax]
        mov     ecx, dword ptr [ebx + eax]
        add     eax, 4
        xor     ecx, 0xffffffff
        sub     edx, 0x1010101
        and     ecx, 0x80808080
        test    ecx, edx
        je      scan
    found:
        add     edx, 0x1010101
        test    edx, 0xff
        je      len4
        test    edx, 0xff00
        je      len3
        test    edx, 0xff0000
        je      len2
        dec     eax
        pop     ebx
        ret
#if NOVA_VER > 10006
        align   16
#endif
    len2:
        sub     eax, 2
        pop     ebx
        ret
#if NOVA_VER <= 10006
        align   16
#endif
    len3:
        sub     eax, 3
        pop     ebx
        ret
#if NOVA_VER > 10006
        align   16
#endif
    len4:
        sub     eax, 4
        pop     ebx
        ret
    }
}
