/* whether two masks touch */
// i386 0x000c066e ppc 0x000cc3b0
Boolean BlitPixieMaskCollision(
    unsigned char *maskPtr1,
    unsigned char *maskPtr2,
    unsigned long rowBytes1,
    unsigned long rowBytes2,
    unsigned short bytes,
    unsigned short rows)
{
    unsigned long   x;

    rowBytes1 -= bytes;
    rowBytes2 -= bytes;

    while ( rows-- )
    {
        for ( x = 0; x < bytes; x++)
        {
            if ( (*maskPtr1++ | *maskPtr2++) == 0 )
                return true;
        }

        maskPtr1 += rowBytes1;
        maskPtr2 += rowBytes2;
    }

    return false;
}
