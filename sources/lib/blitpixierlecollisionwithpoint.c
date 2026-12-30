// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* whether an RLE frame covers a point */
#include "macport.h"
#include "shipobj.h"
#include "spriteworld.h"
#include "burger.h"

EXTERN_C_BEGIN

// FUNCTION: EVNOVA 0x00472420
// MAC: _BlitPixieRLECollisionWithPoint i386 0x000c0ebf ppc 0x000ccd04
Boolean BlitPixieRLECollisionWithPoint(unsigned char *srcTokens, RLEPoint *testPoint, RLERect *srcRect)
{
    uint32_t token;
    uint32_t op;
    uint32_t count;
    int32_t runStart;
    int32_t y;
    int32_t x;
    unsigned char *nextRow;

    for (y = 0; y < testPoint->v - srcRect->top; y++) {
        token = *((TokenDataType *) srcTokens);
        srcTokens += sizeof(TokenDataType);
        op = token >> kTokenShift;
        count = token & kCountMask;

        if (op == kLineStartToken)
            srcTokens += count;
        else if (op == kEndShapeToken)
            return false;
    }

    token = *((TokenDataType *) srcTokens);
    srcTokens += sizeof(TokenDataType);
    op = token >> kTokenShift;
    count = token & kCountMask;

    if (op == kEndShapeToken)
        return false;

    nextRow = srcTokens + count;

    op = -1;
    runStart = x = srcRect->left;

    while (op != kLineStartToken && op != kEndShapeToken) {
        token = *((TokenDataType *) srcTokens);
        srcTokens += sizeof(TokenDataType);
        op = token >> kTokenShift;
        count = token & kCountMask;

        switch (op) {
        case kDrawPixelsToken:
            x += count;
            /* BUG: runStart stays behind drawn runs, so the gaps after them count too, and x is one past the run */
            if (testPoint->h >= runStart && testPoint->h <= x)
                return true;

            srcTokens += count;
            PtrAddBytes(srcTokens, ALIGN_PTR(srcTokens));
            break;

        case kSkipPixelsToken:
            runStart += count;
            x += count;
            break;

        case kLineStartToken:
            runStart = x = srcRect->left;
            break;

        case kEndShapeToken:
            return false;
        }
    }

    return false;
}

EXTERN_C_END
