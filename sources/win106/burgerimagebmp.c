// COMPILE: -opt level=4,intrinsics,noieeefp -inline auto -align 4 -Cpp_exceptions off -proc pentium4 -lang c++ -bool off -str pool
// COMPILE-WHY: BurgerLib's line
/* BurgerLib ImImageParseBMP */

#include <string.h>
#include "burgertypes.h"
#include "burger.h"

typedef struct BMPHeader_t {                     /* the file header and the info header in one */
    Word8 bfType[2];                             /* "BM" */
    Word32 bfSize;
    Word16 bfReserved1;
    Word16 bfReserved2;
    Word32 bfOffBits;
    Word32 biSize;
    Word32 biWidth;
    Word32 biHeight;
    Word16 biPlanes;
    Word16 biBitCount;
    Word32 biCompression;
    Word32 biSizeImage;
    Word32 biXPelsPerMeter;
    Word32 biYPelsPerMeter;
    Word32 biClrUsed;
    Word32 biClrImportant;
} BMPHeader_t;

#define kFileHeaderSize 14

Word ImageParseBMP(Image_t *Output, const Word8 *InputPtr)
{
    const BMPHeader_t *Header;
    const Word8 *SrcPtr;
    Word8 *DestPtr;
    Word BitsPerPixel;
    Word BytesPerPixel;
    Word Width;
    Word Height;
    Word Count;
    Word i;
    Word Padding;

    FastMemSet(Output, 0, sizeof(Image_t));
    Header = (const BMPHeader_t *)InputPtr;
    if (Header->bfType[0] == 'B' && Header->bfType[1] == 'M') {
        BitsPerPixel = Header->biBitCount;
        if (BitsPerPixel != 8 && BitsPerPixel != 24) {
            NonFatal("Can't process %u bits per pixel, only 8 or 24.\n", BitsPerPixel);
        } else if (BitsPerPixel != 24 || !Header->biCompression) {
            Output->Width = Header->biWidth;
            Output->Height = Header->biHeight;
            if (BitsPerPixel == 8) {
                Output->DataType = IMAGE8_PAL;
                Output->RowBytes = Output->Width;
            } else {
                Output->DataType = IMAGE888;
                Output->RowBytes = Output->Width * 3;
            }
            if (Output->Width && Output->Height) {
                if (BitsPerPixel == 8) {
                    DestPtr = (Word8 *)AllocAPointer(256 * 3);
                    if (!DestPtr)
                        goto FooBar;
                    Output->PalettePtr = DestPtr;
                    SrcPtr = InputPtr + Header->biSize + kFileHeaderSize;
                    i = 0;
                    do {
                        DestPtr[0] = SrcPtr[2];
                        DestPtr[1] = SrcPtr[1];
                        DestPtr[2] = SrcPtr[0];
                        SrcPtr += 4;
                        DestPtr += 3;
                    } while (++i < 256);
                }
                BytesPerPixel = BitsPerPixel / 8;
                DestPtr = (Word8 *)AllocAPointer(Output->Width * Output->Height * BytesPerPixel);
                if (DestPtr) {
                    Output->ImagePtr = DestPtr;
                    SrcPtr = InputPtr + Header->bfOffBits;
                    Width = Output->Width;
                    Height = Output->Height;
                    DestPtr += Width * BytesPerPixel * (Height - 1);     /* the file is bottom up */
                    if (Header->biCompression) {
                        do {
                            i = Width;
                            while (i) {                          /* one line */
                                Count = SrcPtr[0];
                                if (!Count) {
                                    Count = SrcPtr[1];
                                    SrcPtr += 2;
                                    if (Count < 3) {
                                        if (Count != 2) {
                                            if (i) {
                                                NonFatal("Insufficient data in RLE8 packed array!\n");
                                                goto FooBar;
                                            }
                                            if (Count)
                                                SrcPtr -= 2;
                                            break;
                                        }
                                        NonFatal("Can't accept a jump RLE opcode!\n");
                                        goto FooBar;
                                    }
                                    if (Count > i) {
                                        NonFatal("Run length is too large!\n");
                                        goto FooBar;
                                    }
                                    i -= Count;
                                    memcpy(DestPtr, SrcPtr, Count);
                                    DestPtr += Count;
                                    SrcPtr += (Count + 1) & ~1;
                                } else {
                                    if (Count > i) {
                                        NonFatal("Run length is too large in RLE8 BMP file!\n");
                                        goto FooBar;
                                    }
                                    i -= Count;
                                    FastMemSet(DestPtr, SrcPtr[1], Count);
                                    DestPtr += Count;
                                    SrcPtr += 2;
                                }
                            }
                            DestPtr -= Width * 2;
                        } while (--Height);
                        return 0;
                    }
                    if (BytesPerPixel == 1) {
                        i = (Width + 3) & ~3;
                        do {
                            memcpy(DestPtr, SrcPtr, Width);
                            SrcPtr += i;
                            DestPtr -= Width;
                        } while (--Height);
                        return 0;
                    }
                    Padding = (0 - Width * 3) & 3;
                    do {
                        i = Output->Width;
                        do {
                            DestPtr[0] = SrcPtr[2];
                            DestPtr[1] = SrcPtr[1];
                            DestPtr[2] = SrcPtr[0];
                            SrcPtr += 3;
                            DestPtr += 3;
                        } while (--i);
                        SrcPtr += Padding;
                        DestPtr -= Width * 6;
                    } while (--Height);
                    return 0;
                }
            } else if (!Output->Width) {
                NonFatal("Image width is zero!\n");
            } else {
                NonFatal("Image height is zero!\n");
            }
        } else {
            NonFatal("24 bit image file is compressed.\n");
        }
    } else {
        NonFatal("No 'BM' id string found.\n");
    }
FooBar:
    ImageDestroy(Output);
    return 1;
}
