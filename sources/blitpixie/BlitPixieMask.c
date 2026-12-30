/* the source is masked already, so an OR will do */

// i386 0x000c0f75 ppc 0x000cce04
void BlitPixieMask(unsigned char *srcPixels, unsigned char *dstPixels,
        unsigned char *maskPixels, unsigned long srcRowBytes,
        unsigned long dstRowBytes, unsigned short byteWidth,
        unsigned short numRows)
{
    unsigned long i;

    srcRowBytes -= byteWidth;
    dstRowBytes -= byteWidth;

    while (numRows--) {
        for (i = 0; i < byteWidth; i++) {
            *dstPixels = (*dstPixels & *maskPixels++) | *srcPixels++;
            dstPixels++;
        }

        srcPixels += srcRowBytes;
        dstPixels += dstRowBytes;
        maskPixels += srcRowBytes;
    }
}

/* a rectangle through a mask of its own */
// i386 0x000c0fe5 ppc 0x000cce88
void BlitPixiePartialMask(unsigned char *srcPixels, unsigned char *dstPixels,
        unsigned char *maskPixels, unsigned long srcRowBytes, unsigned long dstRowBytes,
        unsigned short byteWidth, unsigned short numRows)
{
    unsigned long i;
    unsigned char maskByte;

    srcRowBytes -= byteWidth;
    dstRowBytes -= byteWidth;

    while (numRows--) {
        for (i = 0; i < byteWidth; i++) {
            maskByte = *maskPixels++;
            *dstPixels = (*dstPixels & maskByte) | (*srcPixels++ & ~maskByte);
            dstPixels++;
        }

        srcPixels += srcRowBytes;
        dstPixels += dstRowBytes;
        maskPixels += srcRowBytes;
    }
}

// i386 0x000c105e ppc 0x000ccf1c
void BlitPixieMaskColor(
    unsigned long srcColor,
    unsigned char *dstPixelP,
    unsigned char *maskPixelP,
    unsigned long srcOffset,
    unsigned long dstOffset,
    unsigned short numBytesPerRow,
    unsigned short rowsToCopy)
{
    unsigned long index;
    unsigned long mask;

    srcOffset -= numBytesPerRow;
    dstOffset -= numBytesPerRow;

    while (rowsToCopy--)
    {
        // note: must do this with longs and shorts first, since depth can be both 32, 16 or 8 bits

        for ( index=0; index < (numBytesPerRow >> 2); index++)
        {
            mask = *((unsigned long *) maskPixelP);
            maskPixelP += sizeof(unsigned long);
            *((unsigned long *) dstPixelP) = (*((unsigned long *) dstPixelP) & mask) | (srcColor &~ mask);
            dstPixelP += sizeof(unsigned long);
        }

        if ( numBytesPerRow & 2 )
        {
            mask = *((unsigned short *) maskPixelP);
            maskPixelP += sizeof(unsigned short);
            *((unsigned short *) dstPixelP) = (*((unsigned short *) dstPixelP) & mask) | (srcColor &~ mask);
            dstPixelP += sizeof(unsigned short);
        }

        if ( numBytesPerRow & 1 )
        {
            mask = *maskPixelP++;
            *dstPixelP++ = (*dstPixelP & mask) | (srcColor &~ mask);
        }

            // bump to next row
        dstPixelP += dstOffset;
        maskPixelP += srcOffset;
    }
}
