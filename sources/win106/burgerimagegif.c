// COMPILE: -opt level=4,intrinsics,noieeefp -inline auto -align 4 -Cpp_exceptions off -proc pentium4 -lang c++ -bool off -str pool
// COMPILE-WHY: BurgerLib's line
/* BurgerLib ImImageParseGIF */

#include <string.h>
#include "burgertypes.h"
#include "burger.h"

#define kTokenCount     4096
#define kResetToken     0x100
#define kEndToken       0x101
#define kFirstFreeToken 0x102
#define kPaletteSize    (256 * 3)

typedef struct GIFHeader_t {
    char Signature[6];
    Word16 Width;
    Word16 Height;
    Word8 Flags;                                 /* 0x80 global palette, low 3 its depth - 1 */
    Word8 Background;
    Word8 AspectRatio;
} GIFHeader_t;

typedef struct GIFImageHeader_t {
    char Seperator;                              /* ',' */
    Word16 Left;
    Word16 Top;
    Word16 Width;
    Word16 Height;
    Word8 Flags;
} GIFImageHeader_t;

typedef struct GIFDecoder_t {
    const Word8 *PackPtr;
    Word BitBucket;
    Word BitCount;
    Word ChunkCount;                             /* bytes left in the sub-block */
    Word CodeSize;
    Word8 *TokenStrings[kTokenCount];
    Word8 TokenCharArray[256];
    Word TokenLengths[kTokenCount];
} GIFDecoder_t;

static Word MaskTable[] = {
    0x0001, 0x0002, 0x0004, 0x0008, 0x0010, 0x0020, 0x0040,
    0x0080, 0x0100, 0x0200, 0x0400, 0x0800, 0x1FFF
};

/* Skip an extension block and its sub-blocks. */
static const Word8 *DiscardExtension(const Word8 *InputPtr)
{
    Word Length;

    Length = 2;
    do {
        InputPtr += Length;
        Length = InputPtr[0];
        ++InputPtr;
    } while (Length);
    return InputPtr;
}

static Word GetLZWCode(GIFDecoder_t *Input, Word CodeSize)
{
    Word Token;
    Word Mask;
    Word Temp;

    Token = 0;
    Mask = 1;
    do {
        if (!Input->BitCount) {
            const Word8 *WorkPtr;

            WorkPtr = Input->PackPtr;
            Temp = Input->ChunkCount;
            if (!Temp) {
                Temp = WorkPtr[0];
                if (!Temp)
                    return 0;
                ++WorkPtr;
            }
            Input->ChunkCount = Temp - 1;
            Input->BitBucket = WorkPtr[0];
            Input->PackPtr = WorkPtr + 1;
            Input->BitCount = 8;
        }
        --Input->BitCount;
        Temp = Input->BitBucket;
        Input->BitBucket = Temp >> 1;
        if (Temp & 1)
            Token |= Mask;
        Mask += Mask;
    } while (--CodeSize);
    return Token;
}

static void InitLZWTokens(GIFDecoder_t *Input)
{
    Word i;
    Word8 *CharPtr;

    Input->BitCount = 0;
    Input->ChunkCount = 0;
    CharPtr = Input->TokenCharArray;
    i = 0;
    do {
        CharPtr[0] = (Word8)i;
        Input->TokenLengths[i] = 1;
        Input->TokenStrings[i] = CharPtr;
        ++CharPtr;
    } while (++i < 256);
}

static void ResetLZWTokens(GIFDecoder_t *Input)
{
    Word i;

    i = kResetToken;
    do {
        Input->TokenLengths[i] = 0;
        Input->TokenStrings[i] = 0;
    } while (++i < kTokenCount);
}

/* Returns TRUE if the data is bad or short of Length bytes. */
static Word UnpackGIFLZW(Word8 *DestPtr, const Word8 *InputPtr, Word32 Length)
{
    GIFDecoder_t *Decoder;
    Word CodeSize;
    Word NextToken;
    Word NextMask;
    Word Token;
    Word PrevToken;
    Word8 *PrevString;

    Decoder = (GIFDecoder_t *)AllocAPointerClear(sizeof(GIFDecoder_t));
    if (Decoder) {
        Decoder->CodeSize = InputPtr[0];
        Decoder->PackPtr = InputPtr + 1;
        PrevToken = -1;
        CodeSize = Decoder->CodeSize + 1;
        NextToken = kFirstFreeToken;
        InitLZWTokens(Decoder);
        do {
            Token = GetLZWCode(Decoder, CodeSize);
            if (Token == kEndToken)
                break;
            if (Token == kResetToken) {
                ResetLZWTokens(Decoder);
                NextToken = kFirstFreeToken;
                CodeSize = Decoder->CodeSize + 1;
                NextMask = MaskTable[CodeSize];
                PrevToken = -1;
                PrevString = DestPtr;
            } else {
                Word8 *StartPtr;
                const Word8 *StringPtr;
                Word Count;

                StartPtr = DestPtr;
                StringPtr = Decoder->TokenStrings[Token];
                if (StringPtr) {
                    Count = Decoder->TokenLengths[Token];
                    Length -= Count;
                    do {
                        DestPtr[0] = StringPtr[0];
                        ++StringPtr;
                        ++DestPtr;
                    } while (--Count);
                } else {
                    Count = Decoder->TokenLengths[PrevToken] + 1;
                    Length -= Count;
                    StringPtr = PrevString;
                    do {
                        DestPtr[0] = StringPtr[0];
                        ++StringPtr;
                        ++DestPtr;
                    } while (--Count);
                }
                if (PrevToken != -1) {
                    Decoder->TokenLengths[NextToken] = Decoder->TokenLengths[PrevToken] + 1;
                    Decoder->TokenStrings[NextToken] = PrevString;
                    ++NextToken;
                    if (NextToken == NextMask) {
                        ++CodeSize;
                        NextMask = MaskTable[CodeSize];
                    }
                }
                PrevToken = Token;
                PrevString = StartPtr;
            }
        } while (Length);
        DeallocAPointer(Decoder);
        if (!Length)
            return 0;
        NonFatal("Error in GIF decompression\n");
    }
    return 1;
}

Word ImageParseGIF(Image_t *Output, const Word8 *InputPtr)
{
    GIFHeader_t Header;
    const GIFImageHeader_t *ImagePtr;
    Word8 *DestPtr;
    Word32 Length;

    FastMemSet(Output, 0, sizeof(Image_t));
    memcpy(&Header, InputPtr, sizeof(Header));
    if (memcmp(Header.Signature, "GIF87a", 6) && memcmp(Header.Signature, "GIF89a", 6)) {
        NonFatal("Invalid GIF 87/89 ASCII header\n");
        goto FooBar;
    }
    Output->Width = Header.Width;
    Output->Height = Header.Height;
    if ((Header.Flags & 7) != 7) {
        NonFatal("GIF files must be 8 bits per pixel!\n");
        goto FooBar;
    }
    Output->DataType = IMAGE8_PAL;
    Output->RowBytes = Output->Width;
    if (!(Header.Flags & 0x80)) {
        NonFatal("No global palette in GIF file\n");
        goto FooBar;
    }
    DestPtr = (Word8 *)AllocAPointer(kPaletteSize);
    if (!DestPtr)
        goto FooBar;
    Output->PalettePtr = DestPtr;
    FastMemSet(DestPtr, 0, kPaletteSize);
    memcpy(DestPtr, InputPtr + sizeof(Header), kPaletteSize);
    InputPtr += sizeof(Header) + kPaletteSize;
    while (InputPtr[0] == '!')
        InputPtr = DiscardExtension(InputPtr);
    ImagePtr = (const GIFImageHeader_t *)InputPtr;
    if (ImagePtr->Seperator != ',') {
        NonFatal("Unknown data block found instead of bitmap\n");
        goto FooBar;
    }
    if (ImagePtr->Left || ImagePtr->Top) {
        NonFatal("Origin of GIF image is not zero\n");
        goto FooBar;
    }
    if (Output->Width != ImagePtr->Width || Output->Height != ImagePtr->Height) {
        NonFatal("Image parsed is not the same size as total image!\n");
        goto FooBar;
    }
    if (ImagePtr->Flags) {
        NonFatal("Non-supported sub-descriptor in GIF\n");
        goto FooBar;
    }
    Length = Output->Width * Output->Height;
    DestPtr = (Word8 *)AllocAPointer(Length);
    if (DestPtr) {
        Output->ImagePtr = DestPtr;
        if (!UnpackGIFLZW(DestPtr, InputPtr + sizeof(GIFImageHeader_t), Length))
            return 0;
    }
FooBar:
    ImageDestroy(Output);
    return 1;
}
