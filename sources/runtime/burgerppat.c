// COMPILE: -opt level=4,intrinsics,noieeefp -inline auto -align 4 -Cpp_exceptions off -proc pentium4 -lang c++ -bool off -str pool
// COMPILE-WHY: BurgerLib's line
/* BurgerLib ImImageParsePPat: a Mac 'ppat' resource into an 8-bit Image_t */

#include "burgertypes.h"
#include "burger.h"
#include "burgerplat.h"

#ifdef __cplusplus
extern "C" {
#endif

#define kFullColorPattern   1
#define kPatFlagMask        0xe000
#define kPatRowBytesMask    0x1fff

/* BUG: without 1.0.6's packing a ppat is read at the wrong offsets */
#if NOVA_VER <= 10006
#pragma options align=mac68k
#endif
typedef struct PPatHeader_t {
    short Version;
    Word32 PixMapOffset;
    Word32 PixelDataOffset;
    Word32 ExpandedPixelOffset;
    short PatternValid;
    Word32 Reserved;
    Word8 OneBitPattern[8];
} PPatHeader_t;

typedef struct PixMapHeader_t {
    Word32 BaseAddr;
    short RowBytes;
    short Top;
    short Left;
    short Bottom;
    short Right;
    short Version;
    short PackType;
    Word32 PackSize;
    Word32 HRes;
    Word32 VRes;
    short PixelType;
    short PixelSize;
    short CmpCount;
    short CmpSize;
    Word32 PlaneBytes;
    Word32 ColorTableOffset;
    Word32 Reserved;
} PixMapHeader_t;
#if NOVA_VER <= 10006
#pragma options align=reset
#endif

#include "endianswap.h"

/* 0 on success; 1 on failure, the image freed */
// FUNCTION: EVNOVA 0x004fdf40
Word ImageParsePPat(Image_t *Output, const Word8 *InputPtr)
{
    Word32 PixelDataOffset;
    Word32 ColorTableOffset;
    Word RowBytes;
    Word32 PixMapOffset;
    Word8 *DestPtr;

    FastMemSet(Output, 0, sizeof(Image_t));
    {
        Word16 Version;
        const PPatHeader_t *HeaderPtr;

        HeaderPtr = (const PPatHeader_t *)InputPtr;
        Version = SwapShort(HeaderPtr->Version);
        PixMapOffset = SwapULong(HeaderPtr->PixMapOffset);
        PixelDataOffset = SwapULong(HeaderPtr->PixelDataOffset);
        if (Version != kFullColorPattern || PixMapOffset < sizeof(PPatHeader_t) ||
            PixelDataOffset < sizeof(PPatHeader_t) + sizeof(PixMapHeader_t)) {
            NonFatal("Invalid ppat header\n");
            goto Abort;
        }
    }
    {
        const PixMapHeader_t *PixMapHeaderPtr;

        PixMapHeaderPtr = (const PixMapHeader_t *)(InputPtr + PixMapOffset);
        Output->Width = (short)SwapShort(PixMapHeaderPtr->Right) - (short)SwapShort(PixMapHeaderPtr->Left);
        Output->Height = (short)SwapShort(PixMapHeaderPtr->Bottom) - (short)SwapShort(PixMapHeaderPtr->Top);
        ColorTableOffset = SwapULong(PixMapHeaderPtr->ColorTableOffset);
        RowBytes = SwapShort(PixMapHeaderPtr->RowBytes);
        if (PixMapHeaderPtr->Version != 0 || PixMapHeaderPtr->PackType != 0 ||
            (RowBytes & kPatFlagMask) != kPixMapFlag) {
            NonFatal("Invalid / unsupported pixmapheader header\n");
            goto Abort;
        }
        if (SwapShort(PixMapHeaderPtr->PixelSize) != 8) {
            NonFatal("ppats must be 8 bits per pixel!\n");
            goto Abort;
        }
    }
    Output->DataType = IMAGE8_PAL;
    Output->RowBytes = Output->Width;
    if (Output->Width == 0) {
        NonFatal("Width can't be zero.");
        goto Abort;
    }
    if (Output->Height == 0) {
        NonFatal("Height can't be zero.");
        goto Abort;
    }
    DestPtr = (Word8 *)AllocAPointer(Output->Width * Output->Height);
    if (DestPtr == 0)
        goto Abort;
    Output->ImagePtr = DestPtr;
    if (ColorTableOffset == 0) {
        NonFatal("No global palette in ppat file\n");
        goto Abort;
    }
    {
        Word TempHeight;
        const Word8 *SrcPtr;

        SrcPtr = InputPtr + PixelDataOffset;
        TempHeight = Output->Height;
        RowBytes &= kPatRowBytesMask;
        do {
            memcpy(DestPtr, SrcPtr, Output->Width);
            DestPtr += Output->Width;
            SrcPtr += RowBytes;
        } while (--TempHeight);
    }
    {
        const short *ColorTableHeaderPtr;
        const short *ColorEntryPtr;
        Word Count;

        ColorTableHeaderPtr = (const short *)(InputPtr + ColorTableOffset);
        Count = (short)SwapShort(ColorTableHeaderPtr[3]) + 1;
        DestPtr = (Word8 *)AllocAPointerClear(kPaletteBytes);
        if (DestPtr == 0)
            goto Abort;
        Output->PalettePtr = DestPtr;
        ColorEntryPtr = ColorTableHeaderPtr + 4;
        do {
            Word Index;

            Index = (short)SwapShort(ColorEntryPtr[0]);
            if (Index < kPaletteEntries) {
                Word8 *FooPtr;

                FooPtr = DestPtr + Index * 3;
                FooPtr[0] = SwapUShort(ColorEntryPtr[1]) >> 8;
                FooPtr[1] = SwapUShort(ColorEntryPtr[2]) >> 8;
                FooPtr[2] = SwapUShort(ColorEntryPtr[3]) >> 8;
            }
            ColorEntryPtr += 4;
        } while (--Count);
    }
    return 0;
Abort:
    ImageDestroy(Output);
    return 1;
}

#ifdef __cplusplus
}
#endif
