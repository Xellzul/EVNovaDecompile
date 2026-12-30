/* RLE frames with pixels left out at random */
#pragma optimization_level 4 /* gcc obeys it: this file is compiled with -O4 */
#include "spriteworld.h"

#define kRandomTableSize 1024

unsigned long randomTable[kRandomTableSize];
short randomIndex;

// i386 0x000c06e0 ppc 0x000cc430
void BlitPixieDitherCopy(unsigned char *dst, unsigned char *src, long bytes, unsigned long level)
{
    long i;

    {
        unsigned long *srcTemp = (unsigned long *)src,
                      *dstTemp = (unsigned long *)dst;

        for (i = 0; i < (bytes >> 2); i++) {
            if (level <= randomTable[randomIndex])
                *dstTemp = *srcTemp;
            dstTemp++;
            srcTemp++;
            if (++randomIndex >= kRandomTableSize)
                randomIndex = 0;
        }

        src = (unsigned char *)srcTemp;
        dst = (unsigned char *)dstTemp;
    }
    if (bytes & 2) {
        unsigned short *srcTemp = (unsigned short *)src,
                       *dstTemp = (unsigned short *)dst;

        if (level <= randomTable[randomIndex])
            *dstTemp = *srcTemp;
        dstTemp++;
        srcTemp++;
        if (++randomIndex >= kRandomTableSize)
            randomIndex = 0;

        src = (unsigned char *)srcTemp;
        dst = (unsigned char *)dstTemp;
    }
    if (bytes & 1) {
        if (level <= randomTable[randomIndex])
            *dst = *src;
        if (++randomIndex >= kRandomTableSize)
            randomIndex = 0;
    }
}

// i386 0x000c080d ppc 0x000cc55c
void BlitPixieRLEDither(unsigned char *srcTokens, unsigned char *dstPixel, long dstRowBytes)
{
    unsigned long token, op, count;
    unsigned char *dstRow;
    long level;

    dstRow = dstPixel;
    level = gSWCurrentSpriteBeingDrawn->translucency;

    do {
        token = *((TokenDataType *) srcTokens);
        srcTokens += sizeof(TokenDataType);

        op = token >> kTokenShift;
        count = token & kCountMask;

        switch (op) {
        case kDrawPixelsToken:
            BlitPixieDitherCopy(dstPixel, srcTokens, count, level);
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

// i386 0x000c08ec ppc 0x000cc684
void BlitPixieRLEDitherClipped(unsigned char *srcTokens, unsigned char *dstPixel,
        long dstRowBytes, Rect *dstClipRect)
{
    unsigned long token,op;
    unsigned long count;
    unsigned char *dstRow;
    long extra,spanend;
    long level;
    short x,y;

    level = gSWCurrentSpriteBeingDrawn->translucency;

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

                    BlitPixieDitherCopy(dstPixel, srcTokens, count, level);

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

// i386 0x000c0ad1 ppc 0x000cc8c0
void BlitPixieDitherInit(void)
{
    short i;

    Randomize();
    for (i = 0; i < kRandomTableSize; i++)
        randomTable[i] = GetRandom(0, 31);
    randomIndex = GetRandom(0, kRandomTableSize - 1);
}
