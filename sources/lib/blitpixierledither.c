// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
// LINK: after construct8bitalphatable; data EVNOVA 0x007cdac0
/* RLE frames with pixels left out at random */
#include "macport.h"
#include "shipobj.h"
#include "spriteworld.h"
#include "../mac/include/blitpixie.h"

#define kRandomTableSize 1024

uint32_t randomTable[kRandomTableSize];
short randomIndex;

// MAC: _BlitPixieDitherCopy i386 0x000c06e0 ppc 0x000cc430
void BlitPixieDitherCopy(unsigned char *dst, unsigned char *src, int32_t bytes, uint32_t level)
{
    int32_t i;

    {
        uint32_t *srcTemp = (uint32_t *)src,
                      *dstTemp = (uint32_t *)dst;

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

// MAC: _BlitPixieRLEDither i386 0x000c080d ppc 0x000cc55c
void BlitPixieRLEDither(unsigned char *srcTokens, unsigned char *dstPixel, int32_t dstRowBytes)
{
    uint32_t token, op, count;
    unsigned char *dstRow;
    int32_t level;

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
            BlitPixieMemSet(dstPixel, *(uint32_t *)srcTokens, count);
            srcTokens += sizeof(int32_t);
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

// MAC: _BlitPixieRLEDitherClipped i386 0x000c08ec ppc 0x000cc684
void BlitPixieRLEDitherClipped(unsigned char *srcTokens, unsigned char *dstPixel,
        int32_t dstRowBytes, Rect *dstClipRect)
{
    uint32_t token,op;
    uint32_t count;
    unsigned char *dstRow;
    int32_t extra,spanend;
    int32_t level;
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

// MAC: _BlitPixieDitherInit i386 0x000c0ad1 ppc 0x000cc8c0
void BlitPixieDitherInit(void)
{
    short i;

    Randomize();
    for (i = 0; i < kRandomTableSize; i++)
        randomTable[i] = GetRandom(0, 31);
    randomIndex = GetRandom(0, kRandomTableSize - 1);
}
