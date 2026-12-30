// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* the clipped translucent and add-over RLE blits, direct colour and 8-bit */
#include "macport.h"
#include "shipobj.h"
#include "spriteworld.h"
#include "burger.h"

#if TARGET_OS_MAC
#define SPAN_END(x, count) SPAN_LAST(x, count)
#else
#define SPAN_END(x, count) ((x) + (count))
#endif

#if TARGET_OS_MAC || NOVA_VER > 10006
#define BLITPIXIE_DEBUGGER(str) DebugStr(str)
#else
#define BLITPIXIE_DEBUGGER(str)
#endif

#if !defined(MAC_RT_PICK) || MAC_RT_PICK == 1
// FUNCTION: EVNOVA 0x00472d70
// MAC: _BlitPixieRLETranslucentClipped i386 0x000c18c0 ppc 0x000cd93c
void BlitPixieRLETranslucentClipped(unsigned char *srcTokens, unsigned char *dstPixel,
        int32_t dstRowBytes, RLERect *dstClipRect
#if !TARGET_OS_MAC && NOVA_VER <= 10006
        , int pixelBytes
#endif
        )
{
    uint32_t token,op;
    uint32_t count;
    unsigned char *dstRow;
    int32_t extra,spanend;
    short x,y;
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

    y = 0;
    dstRow = dstPixel;

    do {
        token = *((TokenDataType *) srcTokens);
        srcTokens += sizeof(TokenDataType);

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
                BLITPIXIE_DEBUGGER("\punknown token");
                return;
        }
    } while (op != kEndShapeToken);
}
#endif

#if !defined(MAC_RT_PICK) || MAC_RT_PICK == 2
// FUNCTION: EVNOVA 0x004730d0
// MAC: _BlitPixieRLEAddOverClipped i386 0x000c25e7 ppc 0x000ce954
void BlitPixieRLEAddOverClipped(unsigned char *srcTokens, unsigned char *dstPixel,
        int32_t dstRowBytes, RLERect *dstClipRect
#if !TARGET_OS_MAC && NOVA_VER <= 10006
        , int pixelBytes
#endif
        )
{
    uint32_t token,op;
    uint32_t count;
    unsigned char *dstRow;
    int32_t extra,spanend;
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
                BLITPIXIE_DEBUGGER("\punknown token");
                return;
        }
    } while (op != kEndShapeToken);
}
#endif

#if !defined(MAC_RT_PICK) || MAC_RT_PICK == 3
// FUNCTION: EVNOVA 0x00473270
// MAC: _BlitPixieRLETranslucentClipped8 i386 0x000c1ee4 ppc 0x000ce0f4
void BlitPixieRLETranslucentClipped8(unsigned char *srcTokens, unsigned char *dstPixel,
        int32_t dstRowBytes, RLERect *dstClipRect
#if !TARGET_OS_MAC && NOVA_VER <= 10006
        , int pixelBytes
#endif
        )
{
    uint32_t token,op;
    uint32_t count;
    unsigned char *dstRow;
    int32_t extra,spanend;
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
                BLITPIXIE_DEBUGGER("\punknown token");
                return;
        }
    } while (op != kEndShapeToken);
}
#endif

#if !defined(MAC_RT_PICK) || MAC_RT_PICK == 4
// FUNCTION: EVNOVA 0x00473500
// MAC: _BlitPixieRLEAddOverClipped8 i386 0x000c22af ppc 0x000ce594
void BlitPixieRLEAddOverClipped8(unsigned char *srcTokens, unsigned char *dstPixel,
        int32_t dstRowBytes, RLERect *dstClipRect
#if !TARGET_OS_MAC && NOVA_VER <= 10006
        , int pixelBytes
#endif
        )
{
    uint32_t token,op;
    uint32_t count;
    unsigned char *dstRow;
    int32_t extra,spanend;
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
                BLITPIXIE_DEBUGGER("\punknown token");
                return;
        }
    } while (op != kEndShapeToken);
}
#endif
