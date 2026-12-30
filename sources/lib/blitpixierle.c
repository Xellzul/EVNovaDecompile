// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* RLE frames (runs of skipped and drawn pixels): drawn whole */
#include "macport.h"
#include "shipobj.h"
#include "spriteworld.h"

// FUNCTION: EVNOVA 0x00471e10
// MAC: _BlitPixieRLE i386 0x000bddd0 ppc 0x000c9820
void BlitPixieRLE(unsigned char *srcTokens, unsigned char *dstPixel,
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
#if !TARGET_OS_MAC && NOVA_VER <= 10006
            if (count != 0) {
                uint32_t i;

                for (i = count >> 2; i != 0; i--)
                    *((uint32_t *)dstPixel)++ = *((uint32_t *)srcTokens)++;
                if (count & 2)
                    *((unsigned short *)dstPixel)++ = *((unsigned short *)srcTokens)++;
                if (count & 1)
                    *dstPixel++ = *srcTokens++;
            }
            PtrAddBytes(srcTokens, ALIGN_PTR(srcTokens));
#else
            BlitPixieMemCopy(dstPixel, srcTokens, count);
            srcTokens += count;
            PtrAddBytes(srcTokens, ALIGN_PTR(srcTokens));
            dstPixel += count;
#endif
            break;

        case kSkipPixelsToken:
            dstPixel += count;
            break;

        case kSingleColorToken:
#if !TARGET_OS_MAC && NOVA_VER <= 10006
            if (count != 0) {
                uint32_t i;
                uint32_t value;

                value = *(uint32_t *)srcTokens;
                for (i = count >> 2; i != 0; i--)
                    *((uint32_t *)dstPixel)++ = value;
                if (count & 2)
                    *((unsigned short *)dstPixel)++ = value;
                if (count & 1)
                    *dstPixel++ = value;
            }
            srcTokens += 4;
#else
            BlitPixieMemSet(dstPixel, *(uint32_t *)srcTokens, count);
            srcTokens += sizeof(int32_t);
            dstPixel += count;
#endif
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

#if TARGET_OS_MAC
/* win has FixupRLEPixelData */
// MAC: _BlitPixieRLESwap i386 0x000be3a8 ppc 0x000c9934
void BlitPixieRLESwap(unsigned char *tokens, RLEPixelData *header)
{
#if TARGET_RT_LITTLE_ENDIAN
    uint32_t token, op, count;
    unsigned short depth;
    uint32_t frames;

    depth = header->depth;
    frames = header->frames;

    if (frames == 0)
        return;

    do {
        token = Endian32_Swap(*(uint32_t *)tokens);
        *(uint32_t *)tokens = token;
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
                    *(uint32_t *)tokens = Endian32_Swap(*(uint32_t *)tokens);
                    tokens += 4;
                } while (--count);
                break;
            }
            tokens += ALIGN_PTR(tokens);
            break;
        case kSingleColorToken:
            *(uint32_t *)tokens = Endian32_Swap(*(uint32_t *)tokens);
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
#endif
