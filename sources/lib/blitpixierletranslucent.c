// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* RLE frames, translucent: 16 and 32 bits */
#include "macport.h"
#include "shipobj.h"
#include "spriteworld.h"

// FUNCTION: EVNOVA 0x00472900
// MAC: _BlitPixieRLETranslucent i386 0x000c1568 ppc 0x000cd4fc
void BlitPixieRLETranslucent(unsigned char *srcTokens, unsigned char *dstPixel,
        int32_t dstRowBytes)
{
    uint32_t token, op, count;
    unsigned char *dstRow;
    uint32_t redScale, greenScale, blueScale;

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
