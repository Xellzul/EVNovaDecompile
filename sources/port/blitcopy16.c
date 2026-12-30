// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* CopyBits, 16 bits to 16, srcCopy */
#include "macport.h"
#include "gametypes.h"

// FUNCTION: EVNOVA 0x004b74c0
void CopyBitsCopy16(PixMapPtr src, PixMapPtr dst, Rect *srcRect, Rect *dstRect)
{
    int32_t width;
    int32_t height;
    int32_t srcRow;
    int32_t dstRow;
    unsigned short *srcP;
    unsigned short *dstP;
    int32_t n;
    uint32_t a;
    uint32_t b;

    width = dstRect->right - dstRect->left;
    height = dstRect->bottom - dstRect->top;
    srcP = (unsigned short *)PixelAddr(src, srcRect, 2);
    srcRow = src->image.RowBytes - width * 2;
    dstP = (unsigned short *)PixelAddr(dst, dstRect, 2);
    dstRow = dst->image.RowBytes - width * 2;
    if (width != 0 && height != 0) {
        do {
            n = width;
            if (n > 3) {
                do {
                    a = ((uint32_t *)srcP)[0];
                    b = ((uint32_t *)srcP)[1];
                    ((uint32_t *)dstP)[0] = a;
                    ((uint32_t *)dstP)[1] = b;
                    srcP += 4;
                    dstP += 4;
                    n -= 4;
                } while (n > 3);
            }
            if (n > 1) {
                *(uint32_t *)dstP = *(uint32_t *)srcP;
                srcP += 2;
                dstP += 2;
                n -= 2;
            }
            if (n != 0) {
                *dstP = *srcP;
                srcP++;
                dstP++;
            }
            PixAddBytes(srcP, srcRow);
            PixAddBytes(dstP, dstRow);
            height--;
        } while (height != 0);
    }
}
