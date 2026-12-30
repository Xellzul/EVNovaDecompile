// COMPILE: -opt level=4,intrinsics,noieeefp -inline auto -align 4 -Cpp_exceptions off -proc pentium4 -lang c++ -bool off -str pool
// COMPILE-WHY: BurgerLib's line
/* BurgerLib ImImageManager */

#include "burgertypes.h"
#include "burger.h"
#include "burgerplat.h"

#ifdef __cplusplus
extern "C" {
#endif

// FUNCTION: EVNOVA 0x004fdb60
void ImageDelete(struct Image_t *ImagePtr)
{
    if (ImagePtr != 0) {
        ImageDestroy(ImagePtr);
        DeallocAPointer(ImagePtr);
    }
}

// FUNCTION: EVNOVA 0x004fdb90
void ImageDestroy(struct Image_t *ImagePtr)
{
    if (ImagePtr != 0) {
        DeallocAPointer(ImagePtr->ImagePtr);
        DeallocAPointer(ImagePtr->PalettePtr);
        DeallocAPointer(ImagePtr->AlphaPtr);
        FastMemSet(ImagePtr, 0, sizeof(Image_t));
    }
}

#if NOVA_VER <= 10006
/* 1 if the write fails */
Word ImageValidateToSave(const struct Image_t *ImagePtr)
{
    if (ImagePtr->DataType != IMAGE8_PAL && ImagePtr->DataType != IMAGE555 &&
        ImagePtr->DataType != IMAGE565 && ImagePtr->DataType != IMAGE888 &&
        ImagePtr->DataType != IMAGE8888) {
        NonFatal("Image is %u, not 8, 15, 16, 24 or 32 bits deep!\n", ImagePtr->DataType);
        return 1;
    }
    if (!ImagePtr->Width) {
        NonFatal("Can't save a zero width image!\n");
        return 1;
    }
    if (!ImagePtr->Height) {
        NonFatal("Can't save a zero height image!\n");
        return 1;
    }
    if (!ImagePtr->ImagePtr) {
        NonFatal("No pixel data in image structure!\n");
        return 1;
    }
    if (ImagePtr->DataType == IMAGE8_PAL && !ImagePtr->PalettePtr) {
        NonFatal("Palette required for 8 bit images\n");
        return 1;
    }
    return 0;
}
#endif

// FUNCTION: EVNOVA 0x004fdbf0
void ImageRemapIndexed(struct Image_t *ImagePtr, const Word8 *RemapPtr)
{
    Word8 *DestPtr;
    Word8 *WorkPtr;
    Word Width;
    Word Height;

    DestPtr = ImagePtr->ImagePtr;
    Width = ImagePtr->Width;
    Height = ImagePtr->Height;
    if (DestPtr != 0 && Width != 0 && Height != 0) {
        switch (ImagePtr->DataType) {
        case IMAGE8_PAL_ALPHA_PAL:
        case IMAGE8_PAL_ALPHA:
        case IMAGE8_PAL:
            do {
                WorkPtr = DestPtr;
                do {
                    WorkPtr[0] = RemapPtr[WorkPtr[0]];
                    ++WorkPtr;
                } while (--Width);
                Width = ImagePtr->Width;
                DestPtr += ImagePtr->RowBytes;
            } while (--Height);
        }
    }
}

#ifdef __cplusplus
}
#endif
