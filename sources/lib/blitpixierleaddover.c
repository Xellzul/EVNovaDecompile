// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* RLE frames, added over what is there: 16 and 32 bits */
#include "macport.h"
#include "shipobj.h"
#include "spriteworld.h"

// FUNCTION: EVNOVA 0x00472b30
// MAC: _BlitPixieRLEAddOver i386 0x000c24bf ppc 0x000ce7f0
void BlitPixieRLEAddOver(unsigned char *srcTokens, unsigned char *dstPixel,
        int32_t dstRowBytes)
{
    uint32_t token, op, count;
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
