// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* RLE frames, cut at a rectangle or drawn in one colour */
#include "macport.h"
#include "shipobj.h"
#include "spriteworld.h"
#include "endianswap.h"

#if !TARGET_OS_MAC && NOVA_VER <= 10006
#define SPAN_END(x, count) ((x) + (count))
#else
#define SPAN_END(x, count) SPAN_LAST(x, count)
#endif

EXTERN_C_BEGIN

// FUNCTION: EVNOVA 0x00471e90
// MAC: _BlitPixieRLEClipped i386 0x000bde9c ppc 0x000c9938
void BlitPixieRLEClipped(
    unsigned char *srcTokens,
    unsigned char *dstPixel,
    int32_t dstOffset,
    RLERect *dstClipRect
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    , int pixelBytes
#endif
    )
{
    uint32_t token,op;
    int32_t count,extra,spanend;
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

                spanend = SPAN_END(x, count);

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

#if !TARGET_OS_MAC && NOVA_VER <= 10006
                    if (count != 0) {
                        int32_t i;

                        for (i = count >> 2; i != 0; i--)
                            *((uint32_t *)dstPixel)++ = *((uint32_t *)srcTokens)++;
                        if (count & 2)
                            *((unsigned short *)dstPixel)++ = *((unsigned short *)srcTokens)++;
                        if (count & 1)
                            *dstPixel++ = *srcTokens++;
                    }

                    x += extra;
                    dstPixel += extra - count;
                    PtrAddBytes(srcTokens, extra - count);
#else
                    BlitPixieMemCopy(dstPixel, srcTokens, count);

                    x += extra;
                    dstPixel += extra;
                    PtrAddBytes(srcTokens, extra);
#endif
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

                spanend = SPAN_END(x, count);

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

                    BlitPixieMemSet(dstPixel, *((uint32_t *) srcTokens), count);

                    x += extra;
                    dstPixel += extra;
                }

                x += count;
                dstPixel += count;

                srcTokens += sizeof(int32_t);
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


#if TARGET_OS_MAC
// MAC: _BlitPixieRLEColor i386 0x000be0b8 ppc 0x000c9b74
void BlitPixieRLEColor(
    unsigned char *srcTokens,
    uint32_t srcColor,
    unsigned char *dstPixel,
    uint32_t dstRowBytes)
{
    uint32_t token,op,count;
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
                srcTokens += sizeof(int32_t);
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

// MAC: _BlitPixieRLEColorClipped i386 0x000be19c ppc 0x000c9c84
void BlitPixieRLEColorClipped(
    unsigned char *srcTokens,
    uint32_t srcColor,
    unsigned char *dstPixel,
    uint32_t dstOffset,
    Rect *dstClipRect)
{
    unsigned short token,op;
    int32_t count,extra,spanend;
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

                spanend = SPAN_END(x, count);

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

                spanend = SPAN_END(x, count);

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

                srcTokens += sizeof(int32_t);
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
#endif

#if NOVA_VER <= 10006
#define SWAP_LONG(p, temp) (*(uint32_t *)(p) = SwapULong(*(uint32_t *)(p)))
#else
#define SWAP_LONG(p, temp) \
    (temp = *(uint32_t *)(p), \
     *(uint32_t *)(p) = ((temp >> 24) & 0xff) | ((temp >> 8) & 0xff00) | \
             ((temp & 0xff00) << 8) | ((temp & 0xff) << 24))
#endif

// FUNCTION: EVNOVA 0x00472000
#if !TARGET_OS_MAC
void FixupRLEPixelData(unsigned char *tokens, RLEPixelData *header)
{
    uint32_t token, op, count;
    uint32_t depth;
    uint32_t frames;
    unsigned short pixel;

    depth = header->depth;
    frames = header->frames;

    if (frames == 0)
        return;

    do {
        SWAP_LONG(tokens, token);

        token = *(uint32_t *)tokens;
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
#if NOVA_VER <= 10006
                    pixel = SwapShort(*(short *)tokens);
#else
                    token = *(unsigned short *)tokens;
                    token = (((int32_t)token >> 8) & 0xff) | ((token & 0xff) << 8);
                    pixel = token;
#endif

                    *(unsigned short *)tokens =
                            (gammaLUT[(pixel >> 10) & 0x1f] << 10) +
                            (gammaLUT[(pixel >> 5) & 0x1f] << 5) +
                            gammaLUT[pixel & 0x1f];

                    tokens += 2;
                } while (--count);
                break;

            case 32:
                count >>= 2;
                do {
                    SWAP_LONG(tokens, token);

                    tokens += 4;
                } while (--count);
                break;
            }

            tokens += ALIGN_PTR(tokens);
            break;

        case kSingleColorToken:
            SWAP_LONG(tokens, token);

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
}
#endif

EXTERN_C_END
