// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* BurgerLib's reader of 'cicn' resources, under GetCIcon */
#include "macport.h"
#include "burgertypes.h"
#include "burgerplat.h"
#include "burger.h"

#include "endianswap.h"

/* index 0's colour moves to a free slot, so that 0 can mean transparent */
// FUNCTION: EVNOVA 0x004d2bd0
Word ImageParseCicn(Image_t *Output, const Word8 *InputPtr)
{
    Word8 *dst;
    const short *sp;
    Word8 *maskRBPtr;     /* &iconMask.rowBytes */
    Word8 *maskPtr;       /* the 1-bit mask data */
    Word8 used[256];
    int32_t depth;
    Word8 *DataPtr;       /* walks the color table, then the pixels */
    int32_t rowFlags;
    Word8 *WorkPtr;       /* walks the resource: header, mask, bitmap, color table */
    Word8 *bmapRBPtr;
    int32_t y;
    Word count;
    Word8 *pal;

    WorkPtr = (Word8 *)InputPtr;
    FastMemSet(Output, 0, sizeof(Image_t));
    sp = (const short *)WorkPtr;
    Output->Width = (short)SwapShort(sp[6])
                  - (short)SwapShort(sp[4]);
    Output->Height = (short)SwapShort(sp[5])
                   - (short)SwapShort(sp[3]);
    rowFlags = SwapShort(sp[2]);
    if (sp[7] != 0 || sp[8] != 0
        || (rowFlags & 0xe000) != 0x8000) {
        NonFatal("Invalid / unsupported cicn header header\n");
        goto Abort;
    }
    depth = (short)SwapShort(sp[16]);
    if (depth != 1 && depth != 2 && depth != 4 && depth != 8) {
        NonFatal("Cicn's must be 2, 4 or 8 bits per pixel!\n");
        goto Abort;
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
    dst = (Word8 *)AllocAPointer(Output->Width * Output->Height);
    if (dst == 0)
        goto Abort;
    Output->ImagePtr = dst;
    maskRBPtr = WorkPtr + 54;
    bmapRBPtr = WorkPtr + 68;
    WorkPtr += 82;
    maskPtr = WorkPtr;
    WorkPtr += SwapShort(*(short *)maskRBPtr) * Output->Height;
    WorkPtr += SwapShort(*(short *)bmapRBPtr) * Output->Height;
    FastMemSet(used, 0, 256);
    used[0] = 0xff;
    count = SwapUShort(*(Word16 *)(WorkPtr + 6)) + 1;
    pal = (Word8 *)AllocAPointerClear(256 * 3);
    if (pal == 0)
        goto Abort;
    Output->PalettePtr = pal;
    DataPtr = WorkPtr + 8;
    do {
        Word index;
        Word8 *dp;

        index = SwapUShort(*(Word16 *)DataPtr);
        if (index < 256) {
            used[index] = index;
            dp = pal + index * 3;
            dp[0] = DataPtr[2];
            dp[1] = DataPtr[4];
            dp[2] = DataPtr[6];
        }
        DataPtr += 8;
    } while (--count);
    y = Output->Height;
    dst = Output->ImagePtr;
    if (depth == 8) {
        int32_t rb;

        rb = rowFlags & 0x1fff;
        do {
            memcpy(dst, DataPtr, Output->Width);
            dst += Output->Width;
            DataPtr += rb;
        } while (--y);
    } else if (depth == 4) {
        int32_t rb;

        rb = rowFlags & 0x1fff;
        do {
            int32_t x;
            Word8 *src;

            x = Output->Width;
            src = DataPtr;
            do {
                Word c;

                c = *src++;
                *dst++ = c >> 4;
                if (--x == 0)
                    break;
                *dst++ = c & 0xf;
            } while (--x);
            DataPtr += rb;
        } while (--y);
    } else if (depth == 2) {
        int32_t rb;

        rb = rowFlags & 0x1fff;
        do {
            int32_t x;
            Word8 *src;

            x = Output->Width;
            src = DataPtr;
            do {
                Word c;

                c = *src++;
                *dst++ = c >> 6;
                if (--x == 0)
                    break;
                *dst++ = (c >> 4) & 3;
                if (--x == 0)
                    break;
                *dst++ = (c >> 2) & 3;
                if (--x == 0)
                    break;
                *dst++ = c & 3;
            } while (--x);
            DataPtr += rb;
        } while (--y);
    } else if (depth == 1) {
        int32_t rb;

        rb = rowFlags & 0x1fff;
        do {
            int32_t x;
            Word8 *src;

            x = Output->Width;
            src = DataPtr;
            do {
                Word c;

                c = *src++;
                *dst++ = (c >> 7) & 1;
                if (--x == 0)
                    break;
                *dst++ = (c >> 6) & 1;
                if (--x == 0)
                    break;
                *dst++ = (c >> 5) & 1;
                if (--x == 0)
                    break;
                *dst++ = (c >> 4) & 1;
                if (--x == 0)
                    break;
                *dst++ = (c >> 3) & 1;
                if (--x == 0)
                    break;
                *dst++ = (c >> 2) & 1;
                if (--x == 0)
                    break;
                *dst++ = (c >> 1) & 1;
                if (--x == 0)
                    break;
                *dst++ = c & 1;
            } while (--x);
            DataPtr += rb;
        } while (--y);
    }
    if (used[0] != 0xff) {
        Word i;

        pal = Output->PalettePtr;
        i = 1;
        do {
            if (i != used[i]) {
                Word8 *dp;

                used[0] = i;
                dp = pal + i * 3;
                dp[0] = pal[0];
                dp[1] = pal[1];
                dp[2] = pal[2];
                break;
            }
        } while (++i < 0xff);
        /* BUG: the scan stops at 0xff, so this never runs and a full palette loses index 0's colour */
        if (i >= 256)
            used[0] = PaletteFindColorIndex(pal + 3, pal[0], pal[1],
                                            pal[2], 0xfe) + 1;
        pal[0] = 0;
        pal[1] = 0;
        pal[2] = 0;
        ImageRemapIndexed(Output, used);
    }
    {
        int32_t row;
        int32_t rb;
        int32_t x;
        Word8 *src;
        Word bit;
        Word c;

        rb = SwapUShort(*(Word16 *)maskRBPtr) & 0x1fff;
        row = Output->Height;
        dst = Output->ImagePtr;
        do {
            x = Output->Width;
            src = maskPtr;
            bit = 0x80;
            c = *src++;
            do {
                if (!(c & bit))
                    *dst = 0;
                bit >>= 1;
                if (bit == 0) {
                    bit = 0x80;
                    c = *src++;
                }
                dst++;
            } while (--x);
            maskPtr += rb;
        } while (--row);
    }
    return 0;
Abort:
    ImageDestroy(Output);
    return 1;
}
