/* RLE frames (runs of skipped and drawn pixels): drawn whole, cut at a rectangle, or in one colour */
#pragma optimization_level 4 /* gcc obeys it: this file is compiled with -O4 */
#include "spriteworld.h"

// i386 0x000bddd0 ppc 0x000c9820
void BlitPixieRLE(unsigned char *srcTokens, unsigned char *dstPixel,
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
            BlitPixieMemCopy(dstPixel, srcTokens, count);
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

/* the resource's words are big-endian, the pixels among them too */
// i386 0x000be3a8 ppc 0x000c9934
void BlitPixieRLESwap(unsigned char *tokens, RLEPixelData *header)
{
#if TARGET_RT_LITTLE_ENDIAN
    unsigned long token, op, count;
    unsigned short depth;
    unsigned long frames;

    depth = header->depth;
    frames = header->frames;

    if (frames == 0)
        return;

    do {
        token = Endian32_Swap(*(unsigned long *)tokens);
        *(unsigned long *)tokens = token;
        op = token >> kTokenShift;
        tokens += sizeof(TokenDataType);
        count = token & kCountMask;

        switch (op) {
        case kDrawPixelsToken:
            switch (depth) {
            case 8:
                tokens += count;
                break;
            case 16:
                count >>= 1;
                do {
                    *(unsigned short *)tokens = Endian16_Swap(*(unsigned short *)tokens);
                    tokens += 2;
                } while (--count);
                break;
            case 32:
                count >>= 2;
                do {
                    *(unsigned long *)tokens = Endian32_Swap(*(unsigned long *)tokens);
                    tokens += 4;
                } while (--count);
                break;
            }
            tokens += ALIGN_PTR(tokens);
            break;
        case kSingleColorToken:
            *(unsigned long *)tokens = Endian32_Swap(*(unsigned long *)tokens);
            tokens += 4;
            break;
        case kEndShapeToken:
        case kLineStartToken:
        case kSkipPixelsToken:
            break;
        default:
            return;
        }
    } while (op != kEndShapeToken || --frames != 0);
#endif
}

/* RLE frames, cut at a rectangle or drawn in one colour */

// i386 0x000bde9c ppc 0x000c9938
void BlitPixieRLEClipped(
    unsigned char *srcTokens,
    unsigned char *dstPixel,
    long dstOffset,
    Rect *dstClipRect
    )
{
    unsigned long token,op;
    long count,extra,spanend;
    unsigned char *dstRow;
    int x,y;

    y = 0;
    dstRow = dstPixel;

    do {
        token = *((TokenDataType *) srcTokens);
        PtrAddBytes(srcTokens, sizeof(TokenDataType));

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
                        PtrAddBytes(srcTokens, extra);
                    }

                    extra = 0;
                    if (spanend > dstClipRect->right) {
                        extra = spanend - dstClipRect->right;

                        count -= extra;
                    }

                    BlitPixieMemCopy(dstPixel, srcTokens, count);

                    x += extra;
                    dstPixel += extra;
                    PtrAddBytes(srcTokens, extra);
                }

                x += count;
                dstPixel += count;
                PtrAddBytes(srcTokens, count);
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
                    PtrAddBytes(srcTokens, count);
                } else if (y >= dstClipRect->bottom) {
                    op = kEndShapeToken;
                    break;
                }

                x = 0;
                y++;
                dstPixel = dstRow;
                dstRow += dstOffset;
                break;
            case kEndShapeToken:
                break;
            default:
                return;
        }
    } while (op != kEndShapeToken);
}

// i386 0x000be0b8 ppc 0x000c9b74
void BlitPixieRLEColor(
    unsigned char *srcTokens,
    unsigned long srcColor,
    unsigned char *dstPixel,
    unsigned long dstRowBytes)
{
    unsigned long token,op,count;
    unsigned char *dstRow;

    dstRow = dstPixel;

    do {
        token = *((TokenDataType *) srcTokens);
        srcTokens += sizeof(TokenDataType);

        op = token >> kTokenShift;
        count = token & kCountMask;

        switch (op) {
            case kDrawPixelsToken:
                BlitPixieMemSet(dstPixel, srcColor, count);
                dstPixel += count;
                srcTokens += count;
                PtrAddBytes(srcTokens, ALIGN_PTR(srcTokens));
                break;
            case kSkipPixelsToken:
                dstPixel += count;
                break;
            case kSingleColorToken:
                BlitPixieMemSet(dstPixel, srcColor, count);
                dstPixel += count;
                srcTokens += sizeof(long);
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

// i386 0x000be19c ppc 0x000c9c84
void BlitPixieRLEColorClipped(
    unsigned char *srcTokens,
    unsigned long srcColor,
    unsigned char *dstPixel,
    unsigned long dstOffset,
    Rect *dstClipRect)
{
    unsigned short token,op;
    long count,extra,spanend;
    unsigned char *dstRow;
    int x,y;

    y = 0;
    dstRow = dstPixel;

    do {
        token = *((TokenDataType *) srcTokens);
        srcTokens += sizeof(TokenDataType);

        op = token >> kTokenShift; /* BUG: token has 16 bits, so op is always 0: draws nothing */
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

                    BlitPixieMemSet(dstPixel, srcColor, count);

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

                    BlitPixieMemSet(dstPixel, srcColor, count);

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
                dstRow += dstOffset;
                break;
            case kEndShapeToken:
                break;
            default:
                return;
        }
    } while (op != kEndShapeToken);
}
