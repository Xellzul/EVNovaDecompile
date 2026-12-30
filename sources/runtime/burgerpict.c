// COMPILE: -opt level=4,intrinsics,noieeefp -inline auto -align 4 -Cpp_exceptions off -proc pentium4 -lang c++ -bool off -str pool
// COMPILE-WHY: BurgerLib's line
/* BurgerLib ImImageParsePict: a QuickDraw PICT, PackBits rows or compressed by QuickTime, into an Image_t */

#include <string.h>

#include "burgertypes.h"
#include "burgerplat.h"
#include "burger.h"
#include "macport.h"

#ifdef __cplusplus
extern "C" {
#endif

/* QuickTime's records; the port's own PixMap (macport.h) has another layout */
#pragma options align=mac68k
typedef struct QTPixMap {
    char *baseAddr;
    short rowBytes;                              /* the top two bits are flags */
    Rect bounds;
    short pmVersion;
    short packType;
    int32_t packSize;
    int32_t hRes;
    int32_t vRes;
    short pixelType;
    short pixelSize;
    short cmpCount;
    short cmpSize;
    int32_t planeBytes;
    void *pmTable;
    int32_t pmReserved;
} QTPixMap, **QTPixMapHandle;

typedef struct QTImageDescription {
    int32_t idSize;
    uint32_t cType;
    int32_t resvd1;
    short resvd2;
    short dataRefIndex;
    short version;
    short revisionLevel;
    int32_t vendor;
    int32_t temporalQuality;
    int32_t spatialQuality;
    short width;
    short height;
    int32_t hRes;
    int32_t vRes;
    int32_t dataSize;
    short frameCount;
    unsigned char name[32];
    short depth;
    short clutID;
} QTImageDescription, **QTImageDescriptionHandle;
#pragma options align=reset

typedef struct QTGDevice **QTGDHandle;

/* the PICT PixMap record after its rowBytes and bounds, host order */
typedef struct PICTPixmap_t {
    short Version;
    short PackType;
    int32_t PackSize;
    int32_t HRes;
    int32_t VRes;
    short PixelType;
    short PixelSize;
    short CmpCount;
    short CmpSize;
    int32_t PlaneBytes;
    int32_t ColorTableOffset;
    int32_t Reserved;
} PICTPixmap_t;

/* QuickTime's, from qtmlClient.lib; QT.. stands for a name the port's QuickDraw code has too */
extern Handle NewHandle(int32_t size);
extern void DisposeHandle(Handle h);
extern void MacSetRect(Rect *r, short left, short top, short right, short bottom);
extern short DecompressImage(char *data, QTImageDescriptionHandle desc, QTPixMapHandle dst,
                             const Rect *srcRect, const Rect *dstRect, short mode,
                             void *mask);
extern short NewImageGWorld(QTGWorldPtr *gworld, QTImageDescriptionHandle desc,
                            uint32_t flags);
extern unsigned char LockPixels(QTPixMapHandle pm);
extern void GetGWorld(QTGWorldPtr *port, QTGDHandle *device);
extern void SetGWorld(QTGWorldPtr port, QTGDHandle device);
extern char *QTGetPixBaseAddr(QTPixMapHandle pm);                    /* 0x004fc370 */
extern QTGDHandle QTGetGWorldDevice(QTGWorldPtr gworld);             /* 0x004fc390 */
extern QTPixMapHandle QTGetGWorldPixMap(QTGWorldPtr gworld);         /* 0x004fc3b0 */

#define kVariableLength     -1

/* PICT opcodes this decoder acts on */
#define opClip              0x0001
#define opPicVersion        0x0011
#define opBkPixPat          0x0012
#define opPnPixPat          0x0013
#define opFillPixPat        0x0014
#define opRGBBkCol          0x001b
#define opLongText          0x0028
#define opFramePoly         0x0070
#define opPaintPoly         0x0071
#define opErasePoly         0x0072
#define opInvertPoly        0x0073
#define opFillPoly          0x0074
#define opBitsRect          0x0090
#define opBitsRgn           0x0091
#define opPackBitsRect      0x0098
#define opPackBitsRgn       0x0099
#define opDirectBitsRect    0x009a
#define opDirectBitsRgn     0x009b
#define opLongComment       0x00a1
#define opEndPic            0x00ff
#define opHeaderOp          0x0c00
#define opCompressedQuickTime   0x8200
#define opUncompressedQuickTime 0x8201

#include "endianswap.h"

#define BigShort(p)     SwapUShort(*(const Word16 *)(p))
#define BigLong(p)      SwapULong(*(const Word32 *)(p))

/* the data bytes after each opcode; kVariableLength: the data opens with its own length */
static const int codes[0xa2] = {
    0, 0, 8, 2, 2, 2, 4, 4, 2, 8, 8, 4, 4, 2, 4, 4,
    8, 1, 0, 0, 0, 2, 2, 0, 0, 0, 6, 6, 0, 6, 0, 6,
    8, 4, 6, 2, -1, -1, -1, -1, 0, 0, 0, 0, -1, -1, -1, -1,
    8, 8, 8, 8, 8, 8, 8, 8, 0, 0, 0, 0, 0, 0, 0, 0,
    8, 8, 8, 8, 8, 8, 8, 8, 0, 0, 0, 0, 0, 0, 0, 0,
    8, 8, 8, 8, 8, 8, 8, 8, 0, 0, 0, 0, 0, 0, 0, 0,
    12, 12, 12, 12, 12, 12, 12, 12, 4, 4, 4, 4, 4, 4, 4, 4,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, -1, -1, -1, -1, -1, -1, 0, 0, 0, 0, -1, -1, -1, -1,
    2, 0
};

/* a BitMap's two colours: index 0 white, everything else black */
static const Word8 MacStandardPalette[256 * 3] = {
    0xff, 0xff, 0xff
};

// FUNCTION: EVNOVA 0x004fca30
const Word8 *ReadPixmap(PICTPixmap_t *Output, const Word8 *Input)
{
    Output->Version = BigShort(Input);
    Output->PackType = BigShort(Input + 2);
    Output->PackSize = BigLong(Input + 4);
    Output->HRes = BigLong(Input + 8);
    Output->VRes = BigLong(Input + 12);
    Output->PixelType = BigShort(Input + 16);
    Output->PixelSize = BigShort(Input + 18);
    Output->CmpCount = BigShort(Input + 20);
    Output->CmpSize = BigShort(Input + 22);
    Output->PlaneBytes = BigLong(Input + 24);
    Output->ColorTableOffset = BigLong(Input + 28);
    Output->Reserved = BigLong(Input + 32);
    return Input + 36;
}

// FUNCTION: EVNOVA 0x004fcac0
const Word8 *ExpandBuffer(Word8 *Output, const Word8 *Input, Word32 *LengthPtr, Word Depth)
{
    Word32 Count;
    Word8 *WorkPtr;
    Word Value;

    Count = *LengthPtr;
    if (Count) {
        switch (Depth) {
        case 8:
        case 16:
        case 24:
        case 32:
            return Input;
        case 4:
            *LengthPtr = Count * 2;
            WorkPtr = Output;
            do {
                Value = *Input++;
                WorkPtr[0] = Value >> 4;
                WorkPtr[1] = Value & 0xf;
                WorkPtr += 2;
            } while (--Count);
            break;
        case 2:
            *LengthPtr = Count * 4;
            WorkPtr = Output;
            do {
                Value = *Input++;
                WorkPtr[0] = (Value >> 6) & 3;
                WorkPtr[1] = (Value >> 4) & 3;
                WorkPtr[2] = (Value >> 2) & 3;
                WorkPtr[3] = Value & 3;
                WorkPtr += 4;
            } while (--Count);
            break;
        case 1:
            *LengthPtr = Count * 8;
            WorkPtr = Output;
            do {
                Value = *Input++;
                WorkPtr[0] = (Value >> 7) & 1;
                WorkPtr[1] = (Value >> 6) & 1;
                WorkPtr[2] = (Value >> 5) & 1;
                WorkPtr[3] = (Value >> 4) & 1;
                WorkPtr[4] = (Value >> 3) & 1;
                WorkPtr[5] = (Value >> 2) & 1;
                WorkPtr[6] = (Value >> 1) & 1;
                WorkPtr[7] = Value & 1;
                WorkPtr += 8;
            } while (--Count);
            break;
        }
    }
    return Output;
}

// FUNCTION: EVNOVA 0x004fcc00
Word8 *DecodeImage(const Word8 *Input, Image_t *ImagePtr, Word32 RowBytes, Word Depth)
{
    const Word8 *SrcPtr;
    Word Repeat;
    Word8 *Output;
    Word8 *ExpandPtr;
    Word RowSize;
    Word PackedSize;
    Word BufferSize;
    Word32 Run;
    Word32 Length;
    Word8 *WorkPtr;
    Word Index;
    Word8 *PackedPtr;
    Word RunSize;
    Word32 Code;
    Word Count;
    Word8 *DestPtr;
    Word Height;
    Word32 RawLength;
    Word Remaining;
    Word Swap;

    RowBytes &= kPixMapFlag - 1;        /* the low 15 bits */
    RowSize = ImagePtr->Width;
    RunSize = 1;
    if (Depth == 16) {
        RowSize <<= 1;
        RunSize = 2;
    } else if (Depth == 32) {
        RowSize <<= 2;
    } else if (Depth == 24) {
        RowSize *= 3;
    }
    if (!RowBytes) {
        RowBytes = RowSize;
    }
    BufferSize = ImagePtr->Width << 2;
    Output = (Word8 *)AllocAPointerClear(RowSize * ImagePtr->Height);
    if (Output) {
        PackedPtr = (Word8 *)AllocAPointer(BufferSize * 2);
        if (PackedPtr) {
            ExpandPtr = PackedPtr + BufferSize;
            Height = ImagePtr->Height;
            DestPtr = Output;
            do {
                if (RowBytes < 8) {
                    RawLength = RowBytes;
                    SrcPtr = ExpandBuffer(ExpandPtr, Input, &RawLength, Depth);
                    memcpy(DestPtr, SrcPtr, RawLength);
                    Input += RowBytes;
                } else {
                    PackedSize = *Input++;
                    if (RowBytes > 250) {
                        PackedSize = (PackedSize << 8) + *Input++;
                    }
                    if (PackedSize > BufferSize) {
                        NonFatal("Buffer overrun");
                        DeallocAPointer(Output);
                        Output = NULL;
                        break;
                    }
                    if (PackedSize) {
                        WorkPtr = DestPtr;
                        memcpy(PackedPtr, Input, PackedSize);
                        Input += PackedSize;
                        Index = 0;
                        Remaining = RowSize;
                        do {
                            Code = PackedPtr[Index];
                            if (!(Code & 0x80)) {
                                Run = (Code + 1) * RunSize;
#if NOVA_VER <= 10006
                                Length = (Code + 1) * RunSize;
#else
                                Length = Run;
#endif
                                SrcPtr = ExpandBuffer(ExpandPtr, PackedPtr + Index + 1, &Length, Depth);
                                if (Remaining < Length) {
                                    Length = Remaining;
                                }
                                Remaining -= Length;
                                memcpy(WorkPtr, SrcPtr, Length);
                                WorkPtr += Length;
                                Index += Run + 1;
                            } else {
                                Repeat = (Code ^ 0xff) + 2;
                                Length = RunSize;
                                SrcPtr = ExpandBuffer(ExpandPtr, PackedPtr + Index + 1, &Length, Depth);
                                do {
                                    if (Remaining < Length) {
                                        Length = Remaining;
                                    }
                                    Remaining -= Length;
                                    memcpy(WorkPtr, SrcPtr, Length);
                                    WorkPtr += Length;
                                } while (--Repeat);
                                Index += RunSize + 1;
                            }
                        } while (Index < PackedSize);
                    }
                }
                if (Depth == 24) {
                    const Word8 *Src1;
                    Word Width;
                    Word Width2;

                    memcpy(ExpandPtr, DestPtr, RowSize);
                    Src1 = ExpandPtr;
                    WorkPtr = DestPtr;
                    Width = ImagePtr->Width;
                    if (Width) {
                        Width2 = Width * 2;
                        Count = Width;
                        do {
                            WorkPtr[0] = Src1[0];
                            WorkPtr[1] = Src1[Width];
                            WorkPtr[2] = Src1[Width2];
                            WorkPtr += 3;
                            ++Src1;
                        } while (--Count);
                    }
                } else if (Depth == 32) {
                    const Word8 *Src1;
                    Word Width;
                    Word Width2;

                    memcpy(ExpandPtr, DestPtr + ImagePtr->Width, RowSize - ImagePtr->Width);   /* past the alpha plane */
                    Src1 = ExpandPtr;
                    WorkPtr = DestPtr;
                    Width = ImagePtr->Width;
                    if (Width) {
                        Width2 = Width * 2;
                        Count = Width;
                        do {
                            WorkPtr[0] = Src1[0];
                            WorkPtr[1] = Src1[Width];
                            WorkPtr[2] = Src1[Width2];
                            WorkPtr += 3;
                            ++Src1;
                        } while (--Count);
                    }
                    DestPtr -= ImagePtr->Width;
                } else if (Depth == 16) {
                    Swap = ImagePtr->Width;
                    if (Swap) {
                        WorkPtr = DestPtr;
                        do {
                            *(Word16 *)WorkPtr = SwapUShort(*(Word16 *)WorkPtr);
                            WorkPtr += 2;
                        } while (--Swap);
                    }
                }
                DestPtr += RowSize;
            } while (--Height);
            DeallocAPointer(PackedPtr);
            return Output;
        }
        DeallocAPointer(PackedPtr); /* BUG: Output is meant */
    }
    return NULL;
}

// FUNCTION: EVNOVA 0x004fd0a0
Word ImageParsePict(Image_t *Output, const Word8 *InputPtr)
{
    PICTPixmap_t Pixmap;
    QTGWorldPtr GWorld;
    Rect Bounds;
    Word Version;
    Word Opcode;
    Word Length;
    Word RowBytes;
    Word Flags;
    Word Count;
    Word Index;
    Word i;
    Word8 *WorkPtr;
    const Word8 *DataPtr;
    QTImageDescriptionHandle Desc;
    QTImageDescription *DescPtr;
    QTGWorldPtr SavePort;
    QTGDHandle SaveDevice;
    QTPixMapHandle PixMap;
    Word Parity;
    Rect PixBounds;
    Rect SrcRect;
    Rect MatteRect;
    Word32 MatteSize;
    Word32 MaskSize;
    Word Width;
    Word Height;
    Word Kind;
    Rect DestRect;
    short Err;
    Word32 Size;

    FastMemSet(Output, 0, sizeof(Image_t));
    Parity = (Word)InputPtr & 1;        /* opcodes are word aligned to the picture's start */
    Output->Width = BigShort(InputPtr + 8) - BigShort(InputPtr + 4);
    Output->Height = BigShort(InputPtr + 6) - BigShort(InputPtr + 2);
    InputPtr += 10;                     /* picSize, picFrame */
    do {
        Opcode = *InputPtr++;
    } while (!Opcode);
    if (Opcode != opPicVersion) {
        NonFatal("0x11 not found in PICT image. Probably bad data.\n");
        goto Abort;
    }
    Version = InputPtr[0];
    if (Version == 2) {
        if (InputPtr[1] != 0xff) {
            NonFatal("0x02,0xFF not found in header. Bad version?\n");
            goto Abort;
        }
        ++InputPtr;
    } else if (Version != 1) {
        NonFatal("Bad version\n");
        goto Abort;
    }
    ++InputPtr;

    Opcode = 0;
    for (;;) {
        if (Version == 1 || ((Word)InputPtr & 1) != Parity) {
            Opcode = *InputPtr++;
        }
        if (Version == 2) {
            Opcode = BigShort(InputPtr);
            InputPtr += 2;
        }
        if (Opcode <= opLongComment) {
            switch (Opcode) {
            case opClip:
                Length = BigShort(InputPtr);
                if (Length == 10 && !(InputPtr[2] & 0x80) && !(InputPtr[4] & 0x80)) {
                    Width = BigShort(InputPtr + 8) - BigShort(InputPtr + 4);
                    Height = BigShort(InputPtr + 6) - BigShort(InputPtr + 2);
                    Output->Width = Width;
                    Output->Height = Height;
                }
                InputPtr += Length;
                break;
            case opBkPixPat:
            case opPnPixPat:
            case opFillPixPat:
                NonFatal("Found unsupported pattern opcode 0x%02X\n", Opcode);
                goto Abort;
            case opRGBBkCol:
                InputPtr += 6;
                break;
            case opFramePoly:
            case opPaintPoly:
            case opErasePoly:
            case opInvertPoly:
            case opFillPoly:
            case 0x75:                          /* reserved, sized as a polygon */
            case 0x76:
            case 0x77:
                InputPtr += BigShort(InputPtr);
                break;
            case opBitsRect:
            case opBitsRgn:
            case opPackBitsRect:
            case opPackBitsRgn:
            case opDirectBitsRect:
            case opDirectBitsRgn:
                if (Opcode != opDirectBitsRect && Opcode != opDirectBitsRgn) {
                    RowBytes = BigShort(InputPtr);
                    InputPtr += 2;
                } else {
                    RowBytes = BigShort(InputPtr + 4);  /* past the baseAddr */
                    InputPtr += 6;
                }
                PixBounds.top = SwapShort(((const Rect *)InputPtr)->top);
                PixBounds.left = SwapShort(((const Rect *)InputPtr)->left);
                PixBounds.bottom = SwapShort(((const Rect *)InputPtr)->bottom);
                PixBounds.right = SwapShort(((const Rect *)InputPtr)->right);
                InputPtr += 8;
                if (!Output) {
                    goto Abort;
                }
                if (Opcode == opDirectBitsRect || Opcode == opDirectBitsRgn ||
                    (RowBytes & kPixMapFlag)) {
                    InputPtr = ReadPixmap(&Pixmap, InputPtr);
                    if (Pixmap.PixelSize == 32 && Pixmap.CmpCount != 4) {
                        Pixmap.PixelSize = 24;
                    }
                }
                if (Opcode != opDirectBitsRect && Opcode != opDirectBitsRgn) {
                    if (!Output->PalettePtr) {
                        Output->PalettePtr = (Word8 *)AllocAPointerClear(sizeof(MacStandardPalette));
                        memcpy(Output->PalettePtr, MacStandardPalette, sizeof(MacStandardPalette));
                    }
                    if (RowBytes & kPixMapFlag) {
                        Flags = BigShort(InputPtr + 4);
                        Count = BigShort(InputPtr + 6) + 1;
                        InputPtr += 8;                  /* ctSeed, ctFlags, ctSize */
                        i = 0;
                        do {
                            Index = BigShort(InputPtr);
                            if (Flags & kCtabIndexed) {
                                Index = i;
                            }
                            if (Index < 256) {
                                WorkPtr = Output->PalettePtr + Index * 3;
                                WorkPtr[0] = InputPtr[2];
                                WorkPtr[1] = InputPtr[4];
                                WorkPtr[2] = InputPtr[6];
                            }
                            InputPtr += 8;
                        } while (++i < Count);
                    }
                }
                SrcRect.top = SwapShort(((const Rect *)InputPtr)->top);
                SrcRect.left = SwapShort(((const Rect *)InputPtr)->left);
                SrcRect.bottom = SwapShort(((const Rect *)InputPtr)->bottom);
                SrcRect.right = SwapShort(((const Rect *)InputPtr)->right);
                DestRect.top = SwapShort(((const Rect *)InputPtr)[1].top);
                DestRect.left = SwapShort(((const Rect *)InputPtr)[1].left);
                DestRect.bottom = SwapShort(((const Rect *)InputPtr)[1].bottom);
                DestRect.right = SwapShort(((const Rect *)InputPtr)[1].right);
                InputPtr += 18;                         /* srcRect, dstRect, mode */
                if (Opcode == opBitsRgn || Opcode == opPackBitsRgn || Opcode == opDirectBitsRgn) {
                    Length = (short)SwapShort(((const short *)InputPtr)[0]);  /* maskRgn */
                    InputPtr += Length;
                }
                if (Opcode != opDirectBitsRect && Opcode != opDirectBitsRgn &&
                    !(RowBytes & kPixMapFlag)) {
                    Pixmap.PixelSize = 1;
                }
                Output->ImagePtr = DecodeImage(InputPtr, Output, RowBytes, Pixmap.PixelSize);
                if (Pixmap.PixelSize <= 8) {
                    Output->RowBytes = Output->Width;
                    Output->DataType = IMAGE8_PAL;
                    if (!Output->PalettePtr) {
                        Output->PalettePtr = (Word8 *)AllocAPointer(sizeof(MacStandardPalette));
                        memcpy(Output->PalettePtr, MacStandardPalette, sizeof(MacStandardPalette));
                    }
                } else if (Pixmap.PixelSize == 16) {
                    Output->RowBytes = Output->Width * 2;
                    Output->DataType = IMAGE555;
                } else {
                    Output->RowBytes = Output->Width * 3;
                    Output->DataType = IMAGE888;
                }
                return 0; /* BUG: 0 also when nothing was decoded */
            case opLongComment:
                Kind = BigShort(InputPtr);
                Length = BigShort(InputPtr + 2);
                InputPtr += 4;
                InputPtr += Length;
                break;
            default:
                if (codes[Opcode] == kVariableLength) {
                    InputPtr += 2; /* BUG: the data itself is not skipped */
                } else {
                    InputPtr += codes[Opcode];
                }
                break;
            }
        }

        if (Opcode == opHeaderOp) {
            InputPtr += 24;
        } else if (Opcode == opLongText) {
            InputPtr += 4;                              /* the pen location */
            InputPtr += InputPtr[0] + 1;
        } else if ((Opcode >= 0xb0 && Opcode <= 0xcf) || (Opcode >= 0x8000 && Opcode <= 0x80ff)) {
            /* reserved, no data */
        } else if (Opcode == opCompressedQuickTime) {
            Size = BigLong(InputPtr);
            InputPtr += 4;
            /* matrix at +2, the matte (size +0x26, rect +0x34), the mask (size +0x40),
               then the matte and mask data and the ImageDescription */
            DataPtr = InputPtr;
            MatteSize = BigLong(InputPtr + 0x26);
            MatteRect.top = SwapShort(((const Rect *)(InputPtr + 0x34))->top);
            MatteRect.left = SwapShort(((const Rect *)(InputPtr + 0x34))->left);
            MatteRect.bottom = SwapShort(((const Rect *)(InputPtr + 0x34))->bottom);
            MatteRect.right = SwapShort(((const Rect *)(InputPtr + 0x34))->right);
            MaskSize = BigLong(InputPtr + 0x40);
            DataPtr += 0x44;
            DataPtr += MatteSize + MaskSize;
            if (BigLong(DataPtr) == sizeof(QTImageDescription)) {
                Desc = (QTImageDescriptionHandle)NewHandle(sizeof(QTImageDescription));
                HLock((Handle)Desc);
                DescPtr = *Desc;
#if NOVA_VER <= 10006
                memcpy(DescPtr, DataPtr, sizeof(QTImageDescription));
#else
                *DescPtr = *(const QTImageDescription *)DataPtr;
#endif
                DescPtr->idSize = SwapULong(DescPtr->idSize);
                DescPtr->cType = SwapULong(DescPtr->cType);
                DescPtr->resvd1 = SwapULong(DescPtr->resvd1);
                DescPtr->resvd2 = SwapShort(DescPtr->resvd2);
                DescPtr->dataRefIndex = SwapShort(DescPtr->dataRefIndex);
                DescPtr->version = SwapShort(DescPtr->version);
                DescPtr->revisionLevel = SwapShort(DescPtr->revisionLevel);
                DescPtr->vendor = SwapULong(DescPtr->vendor);
                DescPtr->temporalQuality = SwapULong(DescPtr->temporalQuality);
                DescPtr->spatialQuality = SwapULong(DescPtr->spatialQuality);
                DescPtr->width = SwapShort(DescPtr->width);
                DescPtr->height = SwapShort(DescPtr->height);
                DescPtr->hRes = SwapULong(DescPtr->hRes);
                DescPtr->vRes = SwapULong(DescPtr->vRes);
                DescPtr->dataSize = SwapULong(DescPtr->dataSize);
                DescPtr->frameCount = SwapShort(DescPtr->frameCount);
                DescPtr->depth = SwapShort(DescPtr->depth);
                DescPtr->clutID = SwapShort(DescPtr->clutID);
                DataPtr += (*Desc)->idSize;

                GWorld = NULL;
                Err = NewImageGWorld(&GWorld, Desc, noNewDevice);
                if (!Err) {
                    PixMap = QTGetGWorldPixMap(GWorld);
                    LockPixels(PixMap);
                    MacSetRect(&Bounds, 0, 0, (*Desc)->width, (*Desc)->height);
                    GetGWorld(&SavePort, &SaveDevice);
                    SetGWorld(GWorld, QTGetGWorldDevice(GWorld));
                    Err = DecompressImage((char *)DataPtr, Desc, PixMap, &Bounds, &Bounds, srcCopy,
                                          NULL);
                    SetGWorld(SavePort, SaveDevice);
                }
                if (!Err) {
                    Word32 ImageSize;

                    Output->RowBytes = (*PixMap)->rowBytes & kRowBytesMask;
                    ImageSize = Output->RowBytes * Output->Height;
                    Output->ImagePtr = (Word8 *)AllocAPointer(ImageSize);
                    memcpy(Output->ImagePtr, QTGetPixBaseAddr(PixMap), ImageSize);
                    switch ((*PixMap)->pixelSize) {
                    case 8:
                        Output->DataType = IMAGE8_PAL;
                        break;
                    case 16:
                        Output->DataType = IMAGE555;
                        break;
                    case 24:
                        Output->DataType = IMAGE888;
                        break;
                    case 32:
                        Output->DataType = IMAGE8888;
                        break;
                    default:
                        NonFatal("Unsuppored PICT bit depth %d.\n", (*PixMap)->pixelSize);
                        break;
                    }
                    if ((*PixMap)->pixelSize == 16) {
                        int Rows;
                        int Skip;
                        Word8 *SwapPtr;

                        Rows = Output->Height;
                        Skip = Output->RowBytes - Output->Width * 2;
                        SwapPtr = Output->ImagePtr;
                        do {
                            int Pixels;

                            Pixels = Output->Width;
                            do {
                                ((short *)SwapPtr)[0] = SwapShort(((short *)SwapPtr)[0]);
#if NOVA_VER <= 10006
                                SwapPtr += sizeof(short);
#else
                                SwapPtr = (Word8 *)((short *)SwapPtr + 1);
#endif
                            } while (--Pixels);
                            SwapPtr += Skip;
                        } while (--Rows);
                    }
                    if (Output->DataType == IMAGE8_PAL && !Output->PalettePtr) {
                        Output->PalettePtr = (Word8 *)AllocAPointer(sizeof(MacStandardPalette));
                        memcpy(Output->PalettePtr, MacStandardPalette, sizeof(MacStandardPalette));
                    }
                } else {
                    NonFatal("Unable to decompress QT PICT.\n");
                }
                if (GWorld) {
                    QTDisposeGWorld(GWorld);
                }
                if (Desc) {
                    DisposeHandle((Handle)Desc);
                }
                return 0; /* BUG: 0 also when nothing was decoded */
            }
            InputPtr += Size;
        } else if (Opcode == opUncompressedQuickTime) {
            InputPtr += BigLong(InputPtr) + 4;
        } else if (Opcode == opEndPic || Opcode == 0xffff) {
            break;
        } else if ((Opcode >= 0xd0 && Opcode <= 0xfe) || (Opcode >= 0x8100 && Opcode <= 0xffff)) {
            Length = SwapShort(((const short *)InputPtr)[0]); /* BUG: the length is a long, and is not itself skipped */
            InputPtr += Length;
        } else if (Opcode >= 0x100 && Opcode <= 0x7fff) {
            InputPtr += (Opcode >> 7) & 0xff;
        }
    }
Abort:
    ImageDestroy(Output);
    return 1;
}

#ifdef __cplusplus
}
#endif
