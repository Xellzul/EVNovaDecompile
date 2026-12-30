// COMPILE: -opt level=4,intrinsics,noieeefp -inline auto -align 4 -Cpp_exceptions off -proc pentium4 -lang c++ -bool off -str pool
// COMPILE-WHY: BurgerLib's line
/* BurgerLib GrGraphicsManager */

#include "burgertypes.h"
#include "burger.h"

#ifdef __cplusplus
extern "C" {
#endif

int32_t ScreenFlags;                             /* 0x0086ff9c, the SETDISPLAY flags */
unsigned char Win95UseBackBuffer = 1;            /* 0x00578244 */

#define kGreenLowMask   0x003f003f               /* blue and green's low bit, two pixels */
#define kShiftedMask    0xffc0ffc0               /* red and green moved up one, two pixels */

// FUNCTION: EVNOVA 0x004f9910
void VideoGetCurrentMode(VideoSaveState_t *Input)
{
    Input->Width = ScreenWidth;
    Input->Height = ScreenHeight;
    Input->Depth = VideoColorDepth;
    Input->Flags = ScreenFlags;
}

// FUNCTION: EVNOVA 0x004f9940
Word VideoSetMode(const VideoSaveState_t *Input)
{
    if (Input != 0 && Input->Width != 0 && Input->Height != 0)
        return SetDisplayToSize(Input->Width, Input->Height, Input->Depth, Input->Flags);
    return 1;
}

// FUNCTION: EVNOVA 0x004f99a0
void DrawShapeLowLevel(Word x, Word y, Word Width, Word Height, Word Skip, void *ShapePtr)
{
    Word8 *screen;
    Word32 offset;
    Word longs;
    Word count;

    if (Height == 0 || Width == 0)
        return;
    screen = VideoPointer + (VideoWidth * y + x);
    offset = VideoWidth - Width;
    longs = Width >> 2;
    if (longs != 0) {
        Width &= 3;
        if (Width == 0) {
            do {
                count = longs;
                do {
                    ((Word32 *)screen)[0] = ((Word32 *)ShapePtr)[0];
                    screen += 4;
                    ShapePtr = (Word8 *)ShapePtr + 4;
                } while (--count);
                screen += offset;
                ShapePtr = (Word8 *)ShapePtr + Skip;
            } while (--Height);
            return;
        }
        do {
            count = longs;
            do {
                ((Word32 *)screen)[0] = ((Word32 *)ShapePtr)[0];
                screen += 4;
                ShapePtr = (Word8 *)ShapePtr + 4;
            } while (--count);
            count = Width;
            do {
                screen[0] = ((Word8 *)ShapePtr)[0];
                screen += 1;
                ShapePtr = (Word8 *)ShapePtr + 1;
            } while (--count);
            screen += offset;
            ShapePtr = (Word8 *)ShapePtr + Skip;
        } while (--Height);
        return;
    }
    Skip += Width;
    offset += Width;
    switch (Width) {
    default:
        do {
            screen[0] = ((Word8 *)ShapePtr)[0];
            ShapePtr = (Word8 *)ShapePtr + Skip;
            screen += offset;
        } while (--Height);
        return;
    case 2:
        do {
            ((Word16 *)screen)[0] = ((Word16 *)ShapePtr)[0];
            ShapePtr = (Word8 *)ShapePtr + Skip;
            screen += offset;
        } while (--Height);
        return;
    case 3:
        do {
            ((Word16 *)screen)[0] = ((Word16 *)ShapePtr)[0];
            screen[2] = ((Word8 *)ShapePtr)[2];
            ShapePtr = (Word8 *)ShapePtr + Skip;
            screen += offset;
        } while (--Height);
    }
}

// FUNCTION: EVNOVA 0x004f9b40
void Video555To565(void)
{
    Word count;
    Word32 *src;
    Word32 *dst;
    Word32 a;
    Word32 b;
    Word32 c;
    Word32 d;
    Word rows;
    Word32 *row;

    dst = (Word32 *)VideoPointer;
    src = (Word32 *)VideoOffscreen;
    rows = ScreenHeight;
    do {
        count = ScreenWidth >> 2;
        row = dst;
        do {
            a = src[0];
            c = a + a;
            b = src[1];
            d = b + b;
            a &= kGreenLowMask;
            b &= kGreenLowMask;
            c &= kShiftedMask;
            a += c;
            dst[0] = a;
            d &= kShiftedMask;
            b += d;
            dst[1] = b;
            src += 2;
            dst += 2;
        } while (--count);
        dst = (Word32 *)((Word8 *)row + VideoWidth);
    } while (--rows);
}

#ifdef __cplusplus
}
#endif
