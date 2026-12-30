// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* RLE frames, translucent: 8 bits, by table */
#include "macport.h"
#include "shipobj.h"
#include "spriteworld.h"
#include "burger.h"

// FUNCTION: EVNOVA 0x00472bb0
// MAC: _BlitPixieRLETranslucent8 i386 0x000c1cff ppc 0x000cde9c
void BlitPixieRLETranslucent8(unsigned char *srcTokens, unsigned char *dstPixel,
        int32_t dstRowBytes)
{
    uint32_t token, op, count;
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
