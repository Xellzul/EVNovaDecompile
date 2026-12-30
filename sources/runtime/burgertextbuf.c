// COMPILE: -opt level=4,intrinsics,noieeefp -inline auto -align 4 -Cpp_exceptions off -proc pentium4 -lang c++ -bool off -str pool
// COMPILE-WHY: BurgerLib's line
/* BurgerLib StreamHandle, the writing half, which grows 8 KB at a time; and FastMemSet16 */

#if NOVA_VER <= 10006
#include <string.h>
#endif
#include "burgertypes.h"
#include "burger.h"
#include "burgerplat.h"

#ifdef __cplusplus
extern "C" {
#endif

#define kTextGrowth 0x2000

// FUNCTION: EVNOVA 0x005271d0
void StreamHandleInitPut(StreamHandle_t *Input)
{
    Input->DataHandle = 0;
    Input->Mark = 0;
    Input->BufferSize = 0;
    Input->EOFMark = 0;
    Input->ErrorFlag = 0;
}

// FUNCTION: EVNOVA 0x00527200
void StreamHandleDestroy(StreamHandle_t *Input)
{
    if (Input != 0) {
        DeallocAHandle(Input->DataHandle);
        Input->DataHandle = 0;
    }
}

// FUNCTION: EVNOVA 0x00527230
void StreamHandleEndSave(StreamHandle_t *Input)
{
    if (Input->ErrorFlag == 0)
        Input->EOFMark = Input->Mark;
}

// FUNCTION: EVNOVA 0x00527250
void StreamHandlePutByte(StreamHandle_t *Input, Word Val)
{
    ULong pos;
    ULong end;

    pos = Input->Mark;
    end = pos + 1;
    for (;;) {
        if (Input->BufferSize >= end) {
            Input->Mark = end;
            if (Input->EOFMark < end)
                Input->EOFMark = end;
            (*Input->DataHandle)[pos] = Val;
            return;
        }
        Input->BufferSize += kTextGrowth;
        Input->DataHandle = ResizeAHandle(Input->DataHandle, Input->BufferSize);
        if (Input->DataHandle == 0) {
            Input->BufferSize = 0;
            Input->Mark = 0;
            Input->EOFMark = 0;
            Input->ErrorFlag = 1;
            return;
        }
    }
}

// FUNCTION: EVNOVA 0x005272e0
void StreamHandlePutStringNoZero(StreamHandle_t *Input, const char *SrcPtr)
{
    ULong n;
    ULong pos;
    ULong end;

    n = strlen(SrcPtr);
    pos = Input->Mark;
    end = pos + n;
    for (;;) {
        if (Input->BufferSize >= end) {
            Input->Mark = end;
            if (Input->EOFMark < end)
                Input->EOFMark = end;
            memcpy(*Input->DataHandle + pos, SrcPtr, n);
            return;
        }
        Input->BufferSize += n + kTextGrowth;
        Input->DataHandle = ResizeAHandle(Input->DataHandle, Input->BufferSize);
        if (Input->DataHandle == 0) {
            Input->BufferSize = 0;
            Input->Mark = 0;
            Input->EOFMark = 0;
            Input->ErrorFlag = 1;
            return;
        }
    }
}

#if NOVA_VER <= 10006
/* BUG: fills with the low byte alone */
// WIN106: 0x00529680
void FastMemSet16(void *DestPtr, Word Fill, Word32 Length)
{
    memset(DestPtr, Fill, Length);
}
#else
/* an odd last byte takes the low half */
// FUNCTION: EVNOVA 0x005273c0
void FastMemSet16(void *DestPtr, Word Fill, Word32 Length)
{
    while (Length >= 2) {
        *(unsigned short *)DestPtr = Fill;
        DestPtr = (unsigned short *)DestPtr + 1;
        Length -= 2;
    }
    if (Length != 0)
        *(unsigned char *)DestPtr = Fill;
}
#endif

#ifdef __cplusplus
}
#endif
