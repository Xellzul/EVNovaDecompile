/* RLE frames and rows of pixels, translucent or added over what is there */
#pragma optimization_level 4 /* gcc obeys it: this file is compiled with -O4 */
#include "spriteworld.h"
#include "game.h"

/* a row laid over what is there: 16 and 32 bits */
// i386 0x000c1110 ppc 0x000ccfe0
void BlitPixieTranslucentCopy(unsigned char *dst, unsigned char *src,
        int bytes)
{
    int i;
    unsigned long pixel;
    unsigned long srcPixel;
    unsigned long dstPixel;
    unsigned long *srcTemp;
    unsigned long *dstTemp;

    srcTemp = (unsigned long *)src;
    dstTemp = (unsigned long *)dst;
    for (i = 0; i < (bytes >> 2); i++) {
        if (overBias < 32) {
            srcPixel = SW_RED(*srcTemp, overBias);
            srcPixel |= SW_GREEN(*srcTemp, overBias);
            srcPixel |= SW_BLUE(*srcTemp, overBias);
            srcPixel |= SW_RED(biasColor, 32 - overBias);
            srcPixel |= SW_GREEN(biasColor, 32 - overBias);
            srcPixel |= SW_BLUE(biasColor, 32 - overBias);
        } else
            srcPixel = *srcTemp;

        dstPixel = *dstTemp;
        pixel = SW_RED(srcPixel, alphaR) | overR;
        pixel |= SW_GREEN(srcPixel, alphaG) | overG;
        pixel |= SW_BLUE(srcPixel, alphaB) | overB;
        pixel |= SW_RED(dstPixel, alpha);
        pixel |= SW_GREEN(dstPixel, alpha);
        pixel |= SW_BLUE(dstPixel, alpha);
        *dstTemp++ = pixel;
        srcTemp++;
    }

    src = (unsigned char *)srcTemp;
    dst = (unsigned char *)dstTemp;
    if (bytes & 2) {
        unsigned short *wordSrc = (unsigned short *)src,
                       *wordDst = (unsigned short *)dst;

        if (overBias < 32) {
            srcPixel = SW_RED(*wordSrc, overBias);
            srcPixel |= SW_GREEN(*wordSrc, overBias);
            srcPixel |= SW_BLUE(*wordSrc, overBias);
            srcPixel |= SW_RED(biasColor, 32 - overBias);
            srcPixel |= SW_GREEN(biasColor, 32 - overBias);
            srcPixel |= SW_BLUE(biasColor, 32 - overBias);
        } else
            srcPixel = *wordSrc;

        pixel = SW_RED(srcPixel, alphaR) | overR;
        pixel |= SW_GREEN(srcPixel, alphaG) | overG;
        pixel |= SW_BLUE(srcPixel, alphaB) | overB;
        pixel |= SW_RED(*wordDst, alpha);
        pixel |= SW_GREEN(*wordDst, alpha);
        pixel |= SW_BLUE(*wordDst, alpha);
        *wordDst++ = pixel;
        wordSrc++;

        src = (unsigned char *)wordSrc;
        dst = (unsigned char *)wordDst;
    }

    /* BUG: blends a single byte with the 16-bit channel masks, so the result is meaningless */
    if (bytes & 1) {
        unsigned char *byteSrc = src,
                      *byteDst = dst;

        if (overBias < 32) {
            srcPixel = SW_RED(*byteSrc, overBias);
            srcPixel |= SW_GREEN(*byteSrc, overBias);
            srcPixel |= SW_BLUE(*byteSrc, overBias);
            srcPixel |= SW_RED(biasColor, 32 - overBias);
            srcPixel |= SW_GREEN(biasColor, 32 - overBias);
            srcPixel |= SW_BLUE(biasColor, 32 - overBias);
        } else
            srcPixel = *byteSrc;

        pixel = SW_RED(srcPixel, alphaR) | overR;
        pixel |= SW_GREEN(srcPixel, alphaG) | overG;
        pixel |= SW_BLUE(srcPixel, alphaB) | overB;
        pixel |= SW_RED(*byteDst, alpha);
        pixel |= SW_GREEN(*byteDst, alpha);
        pixel |= SW_BLUE(*byteDst, alpha);
        *byteDst++ = pixel;
    }
}

// i386 0x000c1568 ppc 0x000cd4fc
void BlitPixieRLETranslucent(unsigned char *srcTokens, unsigned char *dstPixel,
        long dstRowBytes)
{
    unsigned long token, op, count;
    unsigned char *dstRow;
    unsigned long redScale, greenScale, blueScale;

    alpha = gSWCurrentSpriteBeingDrawn->translucency;
    scaleR = gSWCurrentSpriteBeingDrawn->tintRed;
    scaleG = gSWCurrentSpriteBeingDrawn->tintGreen;
    scaleB = gSWCurrentSpriteBeingDrawn->tintBlue;

    biasColor = gSWCurrentSpriteBeingDrawn->tintColor;
    biasColor = (biasColor & 0xffff) | ((biasColor << 16) & 0xffff0000);

    overBias = 32 - gSWCurrentSpriteBeingDrawn->tintMode;

    overR = overG = overB = 0;

    redScale = (scaleR + 32 - alpha)
            ? (scaleR + 32 - alpha) : 0;
    alphaR = redScale;
    greenScale = (scaleG + 32 - alpha)
            ? (scaleG + 32 - alpha) : 0;
    alphaG = greenScale;
    blueScale = (scaleB + 32 - alpha)
            ? (scaleB + 32 - alpha) : 0;
    alphaB = blueScale;

    if (redScale > 32) {
        overR = ((redScale - 32) * kBlueMask << 5) & kRedMask;
        alphaR = 32;
    }
    if (greenScale > 32) {
        overG = ((greenScale - 32) * kBlueMask) & kGreenMask;
        alphaG = 32;
    }
    if (blueScale > 32) {
        overB = (((blueScale - 32) * kBlueMask) >> 5) & kBlueMask;
        alphaB = 32;
    }

    dstRow = dstPixel;

    do {
        token = *((TokenDataType *) srcTokens);
        srcTokens += sizeof(TokenDataType);

        op = token >> kTokenShift;
        count = token & kCountMask;

        switch (op) {
        case kDrawPixelsToken:
            BlitPixieTranslucentCopy(dstPixel, srcTokens, count);
            srcTokens += count;
            PtrAddBytes(srcTokens, ALIGN_PTR(srcTokens));
            dstPixel += count;
            break;

        case kSkipPixelsToken:
            dstPixel += count;
            break;

        case kSingleColorToken:
            BlitPixieMemSet(dstPixel, *(unsigned long *)srcTokens, count);
            srcTokens += sizeof(long);
            dstPixel += count;
            break;

        case kLineStartToken:
            dstPixel = dstRow;
            dstRow += dstRowBytes;
            break;

        case kEndShapeToken:
            break;

        default:
            return;
        }
    } while (op != kEndShapeToken);
}

/* a row added over what is there, by OR: 16 and 32 bits */
// i386 0x000c177d ppc 0x000cd7d4
void BlitPixieAddOverCopy(unsigned char *dst, unsigned char *src,
                  int bytes)
{
    int i;
    unsigned long *srcTemp;
    unsigned long *dstTemp;

    srcTemp = (unsigned long *)src;
    dstTemp = (unsigned long *)dst;
    for (i = 0; i < (bytes >> 2); i++) {
        *dstTemp++ = *dstTemp | *srcTemp++;
    }

    src = (unsigned char *)srcTemp;
    dst = (unsigned char *)dstTemp;

    if (bytes & 2) {
        unsigned short *wordSrc = (unsigned short *)src,
                       *wordDst = (unsigned short *)dst;

        *wordDst++ = *wordDst | *wordSrc++;
    }

    /* BUG: src and dst stand before the short still, so a width of 4n+3 re-ORs its low byte */
    if (bytes & 1) {
        unsigned char *byteSrc = src,
                      *byteDst = dst;

        *byteDst++ = *byteDst | *byteSrc++;
    }
}

/* holds the level of a blend below 32 */
// i386 0x000c17d3 ppc 0x000cd830
unsigned long fix_power_of_two(unsigned long level)
{
    if (level >= 32)
        return 31;

    return level;
}

/* a row in one colour, overBias of it: 8 bits, by table */
// i386 0x000c17e6 ppc 0x000cd840
void BlitPixieTranslucentBiasCopy8(unsigned char *dst,
                                   unsigned char *src, int bytes)
{
    int i;
    unsigned char *srcTemp;
    unsigned char *dstTemp;

    srcTemp = src;
    dstTemp = dst;
    for (i = 0; i < bytes; i++) {
        *dstTemp = alphaTable[overBias][biasColor][*srcTemp++];
        dstTemp++;
    }
}

/* a row laid over what is there: 8 bits, by table */
// i386 0x000c1832 ppc 0x000cd8a4
void BlitPixieTranslucentCopy8(unsigned char *dst, unsigned char *src,
                               int bytes)
{
    int i;
    unsigned char *srcTemp;
    unsigned char *dstTemp;

    srcTemp = src;
    dstTemp = dst;
    for (i = 0; i < bytes; i++) {
        *dstTemp = alphaTable[alpha][*srcTemp++][*dstTemp];
        dstTemp++;
    }
}

/* a row added over what is there: 8 bits, by table */
// i386 0x000c1879 ppc 0x000cd8f4
void BlitPixieAddOverCopy8(unsigned char *dst, unsigned char *src,
                  int bytes)
{
    int i;
    unsigned char *srcTemp;
    unsigned char *dstTemp;

    srcTemp = src;
    dstTemp = dst;
    for (i = 0; i < bytes; i++) {
        *dstTemp++ = alphaTable[4][*dstTemp][*srcTemp++];
    }
}

/* the clipped translucent and add-over RLE blits, direct colour and 8-bit */

// i386 0x000c18c0 ppc 0x000cd93c
void BlitPixieRLETranslucentClipped(unsigned char *srcTokens, unsigned char *dstPixel,
        long dstRowBytes, Rect *dstClipRect
        )
{
    unsigned long token,op;
    unsigned long count;
    unsigned char *dstRow;
    long extra,spanend;
    short x,y;
    unsigned long redScale, greenScale, blueScale;

    alpha = gSWCurrentSpriteBeingDrawn->translucency;
    scaleR = gSWCurrentSpriteBeingDrawn->tintRed;
    scaleG = gSWCurrentSpriteBeingDrawn->tintGreen;
    scaleB = gSWCurrentSpriteBeingDrawn->tintBlue;

    biasColor = gSWCurrentSpriteBeingDrawn->tintColor;
    biasColor = (biasColor & 0xffff) | ((biasColor << 16) & 0xffff0000);

    overBias = 32 - gSWCurrentSpriteBeingDrawn->tintMode;

    overR = overG = overB = 0;

    redScale = (scaleR + 32 - alpha)
            ? (scaleR + 32 - alpha) : 0;
    alphaR = redScale;
    greenScale = (scaleG + 32 - alpha)
            ? (scaleG + 32 - alpha) : 0;
    alphaG = greenScale;
    blueScale = (scaleB + 32 - alpha)
            ? (scaleB + 32 - alpha) : 0;
    alphaB = blueScale;

    if (redScale > 32) {
        overR = ((redScale - 32) * kBlueMask << 5) & kRedMask;
        alphaR = 32;
    }
    if (greenScale > 32) {
        overG = ((greenScale - 32) * kBlueMask) & kGreenMask;
        alphaG = 32;
    }
    if (blueScale > 32) {
        overB = (((blueScale - 32) * kBlueMask) >> 5) & kBlueMask;
        alphaB = 32;
    }

    y = 0;
    dstRow = dstPixel;

    do {
        token = *((TokenDataType *) srcTokens);
        srcTokens += sizeof(TokenDataType);

        op = token >> kTokenShift;
        count = token & kCountMask;

        switch (op) {
            case kDrawPixelsToken:

                spanend = SPAN_LAST(x, count);

                if (x < dstClipRect->right && spanend > dstClipRect->left) {
                    if (x < dstClipRect->left) {
                        extra = dstClipRect->left - x;

                        count -= extra;

                        x += extra;
                        dstPixel += extra;
                        srcTokens += extra;
                    }

                    extra = 0;
                    if (spanend > dstClipRect->right) {
                        extra = spanend - dstClipRect->right;

                        count -= extra;
                    }

                    BlitPixieTranslucentCopy(dstPixel, srcTokens, count);

                    x += extra;
                    dstPixel += extra;
                    srcTokens += extra;
                }

                x += count;
                dstPixel += count;
                srcTokens += count;
                PtrAddBytes(srcTokens, ALIGN_PTR(srcTokens));

                break;

            case kSkipPixelsToken:
                x += count;
                dstPixel += count;
                break;

            case kSingleColorToken:

                spanend = SPAN_LAST(x, count);

                if (x < dstClipRect->right && spanend > dstClipRect->left) {
                    if (x < dstClipRect->left) {
                        extra = dstClipRect->left - x;

                        count -= extra;

                        x += extra;
                        dstPixel += extra;
                    }

                    extra = 0;
                    if (spanend > dstClipRect->right) {
                        extra = spanend - dstClipRect->right;

                        count -= extra;
                    }

                    BlitPixieMemSet(dstPixel, *((unsigned long *) srcTokens), count);

                    x += extra;
                    dstPixel += extra;
                }

                x += count;
                dstPixel += count;

                srcTokens += sizeof(long);
                break;
            case kLineStartToken:
                if (y < dstClipRect->top) {
                    srcTokens += count;
                } else if (y >= dstClipRect->bottom) {
                    op = kEndShapeToken;
                    break;
                }

                x = 0;
                y++;
                dstPixel = dstRow;
                dstRow += dstRowBytes;
                break;
            case kEndShapeToken:
                break;
            default:
                DebugStr("\punknown token");
                return;
        }
    } while (op != kEndShapeToken);
}

/* one row that leaves the pixels of one colour out: 8 bits */
// i386 0x000c1bca ppc 0x000cdd30
void BlitPixieTranslucentClearCopy8(unsigned char *dst,
        unsigned char *src, int bytes, unsigned char clearValue)
{
    int i;
    unsigned char *srcTemp;
    unsigned char *dstTemp;

    srcTemp = src;
    dstTemp = dst;
    for (i = 0; i < bytes; i++) {
        if (*srcTemp != clearValue)
            *dstTemp = *srcTemp;

        dstTemp++;
        srcTemp++;
    }
}

/* the type has an accent, and the source was saved as UTF-8: the last four bytes are left of it */
#define kAlphaTableType 0x74c3a462
#define kAlphaTableID   128

/* one 256 x 256 block a blend level, the last level first */
typedef unsigned char AlphaTable[kAlphaLevels][256][256];

/* the table that mixes two colours of the palette */
// i386 0x000c1c05 ppc 0x000cdd60
OSErr Construct8BitAlphaTable(void)
{
    short level, i, j;
    Handle tableH;

    tableH = GetResource(kAlphaTableType, kAlphaTableID);

    if (tableH == NULL)
        return resNotFound;

    HLock(tableH);

    for (level = 0; level < kAlphaLevels; level++) {
        for (i = 0; i < 256; i++) {
            alphaTable[level][i] = (unsigned char *)NewPtr(256);

            for (j = 0; j < 256; j++) {
                alphaTable[level][i][j] =
                        (*(AlphaTable *)*tableH)[kAlphaLevels - 1 - level][i][j];
            }
        }
    }

    ReleaseResource(tableH);

    return noErr;
}

unsigned long alpha;
unsigned long alphaR;
unsigned long alphaG;
unsigned long alphaB;
unsigned long overR;
unsigned long overG;
unsigned long overB;
unsigned long overBias;
short scaleR;
short scaleG;
short scaleB;
unsigned long biasColor;
unsigned char *alphaTable[kAlphaLevels][256];
RGBColor systemColors[256];

// i386 0x000c1cb6 ppc 0x000cde30
void Dispose8BitAlphaTable(void)
{
    short i, j;

    for (i = 0; i < kAlphaLevels; i++)
        for (j = 0; j < 256; j++)
            DisposePtr((Ptr)alphaTable[i][j]);
}

/* RLE frames, translucent: 8 bits, by table */
// i386 0x000c1cff ppc 0x000cde9c
void BlitPixieRLETranslucent8(unsigned char *srcTokens, unsigned char *dstPixel,
        long dstRowBytes)
{
    unsigned long token, op, count;
    unsigned char *dstRow;
    Boolean useTint;

    alpha = gSWCurrentSpriteBeingDrawn->translucency;
    alpha = fix_power_of_two(alpha);
    alpha >>= 3;

    biasColor = gSWCurrentSpriteBeingDrawn->tintColor;

    if (gSWCurrentSpriteBeingDrawn->tintMode >= 3) {
        useTint = true;
        overBias =
                SW_MIN(32 - gSWCurrentSpriteBeingDrawn->tintMode, 31) >> 3;
        overBias = SW_MIN(overBias, 4);
    } else {
        useTint = false;
    }

    dstRow = dstPixel;

    do {
        token = *((TokenDataType *) srcTokens);
        srcTokens += sizeof(TokenDataType);

        op = token >> kTokenShift;
        count = token & kCountMask;

        switch (op) {
        case kDrawPixelsToken:
            if (useTint)
                BlitPixieTranslucentBiasCopy8(dstPixel, srcTokens, count);
            else
                BlitPixieTranslucentCopy8(dstPixel, srcTokens, count);

            srcTokens += count;
            PtrAddBytes(srcTokens, ALIGN_PTR(srcTokens));
            dstPixel += count;
            break;

        case kSkipPixelsToken:
            dstPixel += count;
            break;

        case kSingleColorToken:
            BlitPixieMemSet(dstPixel, *(unsigned long *)srcTokens, count);
            srcTokens += sizeof(long);
            dstPixel += count;
            break;

        case kLineStartToken:
            dstPixel = dstRow;
            dstRow += dstRowBytes;
            break;

        case kEndShapeToken:
            break;

        default:
            return;
        }
    } while (op != kEndShapeToken);
}

/* the clipped translucent and add-over RLE blits, direct colour and 8-bit */

// i386 0x000c1ee4 ppc 0x000ce0f4
void BlitPixieRLETranslucentClipped8(unsigned char *srcTokens, unsigned char *dstPixel,
        long dstRowBytes, Rect *dstClipRect
        )
{
    unsigned long token,op;
    unsigned long count;
    unsigned char *dstRow;
    long extra,spanend;
    short x,y;
    int level;
    Boolean useTint;

    alpha = gSWCurrentSpriteBeingDrawn->translucency;
    alpha = fix_power_of_two(alpha);
    alpha >>= 3;

    biasColor = gSWCurrentSpriteBeingDrawn->tintColor;

    if (gSWCurrentSpriteBeingDrawn->tintMode >= 3) {
        useTint = true;

        level = SW_MIN(32 - gSWCurrentSpriteBeingDrawn->tintMode, 31);
        overBias = level >> 3;
        overBias = SW_MIN(overBias, 4);
    } else {
        useTint = false;
    }

    y = 0;
    dstRow = dstPixel;

    do {
        token = *((TokenDataType *) srcTokens);
        srcTokens += sizeof(TokenDataType);

        op = token >> kTokenShift;
        count = token & kCountMask;

        switch (op) {
            case kDrawPixelsToken:

                spanend = SPAN_LAST(x, count);

                if (x < dstClipRect->right && spanend > dstClipRect->left) {
                    if (x < dstClipRect->left) {
                        extra = dstClipRect->left - x;

                        count -= extra;

                        x += extra;
                        dstPixel += extra;
                        srcTokens += extra;
                    }

                    extra = 0;
                    if (spanend > dstClipRect->right) {
                        extra = spanend - dstClipRect->right;

                        count -= extra;
                    }

                    if (useTint)
                        BlitPixieTranslucentBiasCopy8(dstPixel, srcTokens, count);
                    else
                        BlitPixieTranslucentCopy8(dstPixel, srcTokens, count);

                    x += extra;
                    dstPixel += extra;
                    srcTokens += extra;
                }

                x += count;
                dstPixel += count;
                srcTokens += count;
                PtrAddBytes(srcTokens, ALIGN_PTR(srcTokens));

                break;

            case kSkipPixelsToken:
                x += count;
                dstPixel += count;
                break;

            case kSingleColorToken:

                spanend = SPAN_LAST(x, count);

                if (x < dstClipRect->right && spanend > dstClipRect->left) {
                    if (x < dstClipRect->left) {
                        extra = dstClipRect->left - x;

                        count -= extra;

                        x += extra;
                        dstPixel += extra;
                    }

                    extra = 0;
                    if (spanend > dstClipRect->right) {
                        extra = spanend - dstClipRect->right;

                        count -= extra;
                    }

                    BlitPixieMemSet(dstPixel, *((unsigned long *) srcTokens), count);

                    x += extra;
                    dstPixel += extra;
                }

                x += count;
                dstPixel += count;

                srcTokens += sizeof(long);
                break;
            case kLineStartToken:
                if (y < dstClipRect->top) {
                    srcTokens += count;
                } else if (y >= dstClipRect->bottom) {
                    op = kEndShapeToken;
                    break;
                }

                x = 0;
                y++;
                dstPixel = dstRow;
                dstRow += dstRowBytes;
                break;
            case kEndShapeToken:
                break;
            default:
                DebugStr("\punknown token");
                return;
        }
    } while (op != kEndShapeToken);
}

/* RLE frames, added over what is there: 8 bits */
// i386 0x000c21c1 ppc 0x000ce450
void BlitPixieRLEAddOver8(unsigned char *srcTokens, unsigned char *dstPixel,
        long dstRowBytes)
{
    unsigned long token, op, count;
    unsigned char *dstRow;

    dstRow = dstPixel;

    do {
        token = *((TokenDataType *) srcTokens);
        srcTokens += sizeof(TokenDataType);

        op = token >> kTokenShift;
        count = token & kCountMask;

        switch (op) {
        case kDrawPixelsToken:
            BlitPixieAddOverCopy8(dstPixel, srcTokens, count);
            srcTokens += count;
            PtrAddBytes(srcTokens, ALIGN_PTR(srcTokens));
            dstPixel += count;
            break;

        case kSkipPixelsToken:
            dstPixel += count;
            break;

        case kSingleColorToken:
            BlitPixieMemSet(dstPixel, *(unsigned long *)srcTokens, count);
            srcTokens += sizeof(long);
            dstPixel += count;
            break;

        case kLineStartToken:
            dstPixel = dstRow;
            dstRow += dstRowBytes;
            break;

        case kEndShapeToken:
            break;

        default:
            return;
        }
    } while (op != kEndShapeToken);
}

/* the clipped translucent and add-over RLE blits, direct colour and 8-bit */

// i386 0x000c22af ppc 0x000ce594
void BlitPixieRLEAddOverClipped8(unsigned char *srcTokens, unsigned char *dstPixel,
        long dstRowBytes, Rect *dstClipRect
        )
{
    unsigned long token,op;
    unsigned long count;
    unsigned char *dstRow;
    long extra,spanend;
    short x,y;

    y = 0;
    dstRow = dstPixel;

    do {
        token = *((TokenDataType *) srcTokens);
        srcTokens += sizeof(TokenDataType);

        op = token >> kTokenShift;
        count = token & kCountMask;

        switch (op) {
            case kDrawPixelsToken:

                spanend = SPAN_LAST(x, count);

                if (x < dstClipRect->right && spanend > dstClipRect->left) {
                    if (x < dstClipRect->left) {
                        extra = dstClipRect->left - x;

                        count -= extra;

                        x += extra;
                        dstPixel += extra;
                        srcTokens += extra;
                    }

                    extra = 0;
                    if (spanend > dstClipRect->right) {
                        extra = spanend - dstClipRect->right;

                        count -= extra;
                    }

                    BlitPixieAddOverCopy8(dstPixel, srcTokens, count);

                    x += extra;
                    dstPixel += extra;
                    srcTokens += extra;
                }

                x += count;
                dstPixel += count;
                srcTokens += count;
                PtrAddBytes(srcTokens, ALIGN_PTR(srcTokens));

                break;

            case kSkipPixelsToken:
                x += count;
                dstPixel += count;
                break;

            case kSingleColorToken:

                spanend = SPAN_LAST(x, count);

                if (x < dstClipRect->right && spanend > dstClipRect->left) {
                    if (x < dstClipRect->left) {
                        extra = dstClipRect->left - x;

                        count -= extra;

                        x += extra;
                        dstPixel += extra;
                    }

                    extra = 0;
                    if (spanend > dstClipRect->right) {
                        extra = spanend - dstClipRect->right;

                        count -= extra;
                    }

                    BlitPixieMemSet(dstPixel, *((unsigned long *) srcTokens), count);

                    x += extra;
                    dstPixel += extra;
                }

                x += count;
                dstPixel += count;

                srcTokens += sizeof(long);
                break;
            case kLineStartToken:
                if (y < dstClipRect->top) {
                    srcTokens += count;
                } else if (y >= dstClipRect->bottom) {
                    op = kEndShapeToken;
                    break;
                }

                x = 0;
                y++;
                dstPixel = dstRow;
                dstRow += dstRowBytes;
                break;
            case kEndShapeToken:
                break;
            default:
                DebugStr("\punknown token");
                return;
        }
    } while (op != kEndShapeToken);
}

/* RLE frames, added over what is there: 16 and 32 bits */
// i386 0x000c24bf ppc 0x000ce7f0
void BlitPixieRLEAddOver(unsigned char *srcTokens, unsigned char *dstPixel,
        long dstRowBytes)
{
    unsigned long token, op, count;
    unsigned char *dstRow;

    dstRow = dstPixel;

    do {
        token = *((TokenDataType *) srcTokens);
        srcTokens += sizeof(TokenDataType);

        op = token >> kTokenShift;
        count = token & kCountMask;

        switch (op) {
        case kDrawPixelsToken:
            BlitPixieAddOverCopy(dstPixel, srcTokens, count);
            srcTokens += count;
            PtrAddBytes(srcTokens, ALIGN_PTR(srcTokens));
            dstPixel += count;
            break;

        case kSkipPixelsToken:
            dstPixel += count;
            break;

        case kSingleColorToken:
            BlitPixieMemSet(dstPixel, *(unsigned long *)srcTokens, count);
            srcTokens += sizeof(long);
            dstPixel += count;
            break;

        case kLineStartToken:
            dstPixel = dstRow;
            dstRow += dstRowBytes;
            break;

        case kEndShapeToken:
            break;

        default:
            return;
        }
    } while (op != kEndShapeToken);
}

/* the clipped translucent and add-over RLE blits, direct colour and 8-bit */

// i386 0x000c25e7 ppc 0x000ce954
void BlitPixieRLEAddOverClipped(unsigned char *srcTokens, unsigned char *dstPixel,
        long dstRowBytes, Rect *dstClipRect
        )
{
    unsigned long token,op;
    unsigned long count;
    unsigned char *dstRow;
    long extra,spanend;
    short x,y;

    y = 0;
    dstRow = dstPixel;

    do {
        token = *((TokenDataType *) srcTokens);
        srcTokens += sizeof(TokenDataType);

        op = token >> kTokenShift;
        count = token & kCountMask;

        switch (op) {
            case kDrawPixelsToken:

                spanend = SPAN_LAST(x, count);

                if (x < dstClipRect->right && spanend > dstClipRect->left) {
                    if (x < dstClipRect->left) {
                        extra = dstClipRect->left - x;

                        count -= extra;

                        x += extra;
                        dstPixel += extra;
                        srcTokens += extra;
                    }

                    extra = 0;
                    if (spanend > dstClipRect->right) {
                        extra = spanend - dstClipRect->right;

                        count -= extra;
                    }

                    BlitPixieAddOverCopy(dstPixel, srcTokens, count);

                    x += extra;
                    dstPixel += extra;
                    srcTokens += extra;
                }

                x += count;
                dstPixel += count;
                srcTokens += count;
                PtrAddBytes(srcTokens, ALIGN_PTR(srcTokens));

                break;

            case kSkipPixelsToken:
                x += count;
                dstPixel += count;
                break;

            case kSingleColorToken:

                spanend = SPAN_LAST(x, count);

                if (x < dstClipRect->right && spanend > dstClipRect->left) {
                    if (x < dstClipRect->left) {
                        extra = dstClipRect->left - x;

                        count -= extra;

                        x += extra;
                        dstPixel += extra;
                    }

                    extra = 0;
                    if (spanend > dstClipRect->right) {
                        extra = spanend - dstClipRect->right;

                        count -= extra;
                    }

                    BlitPixieMemSet(dstPixel, *((unsigned long *) srcTokens), count);

                    x += extra;
                    dstPixel += extra;
                }

                x += count;
                dstPixel += count;

                srcTokens += sizeof(long);
                break;
            case kLineStartToken:
                if (y < dstClipRect->top) {
                    srcTokens += count;
                } else if (y >= dstClipRect->bottom) {
                    op = kEndShapeToken;
                    break;
                }

                x = 0;
                y++;
                dstPixel = dstRow;
                dstRow += dstRowBytes;
                break;
            case kEndShapeToken:
                break;
            default:
                DebugStr("\punknown token");
                return;
        }
    } while (op != kEndShapeToken);
}
