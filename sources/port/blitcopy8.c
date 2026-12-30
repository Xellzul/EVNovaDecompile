// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* CopyBits from 8 bits to 16: srcCopy, and srcOr that leaves out index 0 */
#include "gametypes.h"
#include "macport.h"

/* a colour of the table, three bytes in an int32, as 555 */
#define TableColor555(rgb) \
    ((rgb << 7 & 0x7c00) + (rgb >> 6 & 0x3e0) + (rgb >> 19 & 0x1f))

// FUNCTION: EVNOVA 0x004b7230
void CopyBitsCopy8(PixMapPtr src, PixMapPtr dst, Rect *srcRect, Rect *dstRect)
{
    int32_t width;
    int32_t height;
    int32_t srcRow;
    int32_t dstRow;
    unsigned char *srcP;
    unsigned short *dstP;
    uint32_t rgb;
    uint32_t rgb2;
    unsigned char *table;
    int32_t n;

    width = dstRect->right - dstRect->left;
    height = dstRect->bottom - dstRect->top;
    srcP = PixelAddr(src, srcRect, 1);
    srcRow = src->image.RowBytes - width;
    table = src->image.PalettePtr;
    dstP = (unsigned short *)PixelAddr(dst, dstRect, 2);
    dstRow = dst->image.RowBytes - width * 2;
    if (width > 0 && height > 0) {
        do {
            n = width;
            if (n > 1) {
                do {
                    rgb = *(uint32_t *)(table + srcP[0] * 3);
                    rgb2 = *(uint32_t *)(table + srcP[1] * 3);
                    *(uint32_t *)dstP = TableColor555(rgb) + (TableColor555(rgb2) << 16);
                    srcP += 2;
                    dstP += 2;
                } while ((n -= 2) > 1);
            }
            if (n != 0) {
                rgb = *(uint32_t *)(table + *srcP * 3);
                *dstP = TableColor555(rgb);
                srcP++;
                dstP++;
            }
            srcP += srcRow;
            PixAddBytes(dstP, dstRow);
            height--;
        } while (height != 0);
    }
}

// FUNCTION: EVNOVA 0x004b73b0
void CopyBitsOr8(PixMapPtr src, PixMapPtr dst, Rect *srcRect, Rect *dstRect)
{
    unsigned char *srcP;
    int32_t height;
    int32_t srcRow;
    int32_t dstRow;
    unsigned short *dstP;
    uint32_t rgb;
    unsigned char *table;
    int32_t width;
    unsigned int idx;
    int32_t n;

    width = dstRect->right - dstRect->left;
    height = dstRect->bottom - dstRect->top;
    srcP = PixelAddr(src, srcRect, 1);
    srcRow = src->image.RowBytes - width;
    table = src->image.PalettePtr;
    dstP = (unsigned short *)PixelAddr(dst, dstRect, 2);
    dstRow = dst->image.RowBytes - width * 2;
    if (width != 0 && height != 0) {
        do {
            n = width;
            do {
                idx = *srcP;
                if (idx != 0) {
                    rgb = *(uint32_t *)(table + idx * 3);
                    *dstP = TableColor555(rgb);
                }
                srcP++;
                dstP++;
                n--;
            } while (n != 0);
            srcP += srcRow;
            PixAddBytes(dstP, dstRow);
            height--;
        } while (height != 0);
    }
}
