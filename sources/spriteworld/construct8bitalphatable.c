/* the table that mixes two colours of the palette */
#include "macport.h"
#include "burger.h"
#include "spriteworld.h"

#define kAlphaTableType     0x54748a62      /* 'T', 't', a-umlaut (0x8a in MacRoman), 'b' */
#define kAlphaTableID       128

/* one 256 x 256 block a blend level, the last level first */
typedef unsigned char AlphaTable[kAlphaLevels][256][256];

// FUNCTION: EVNOVA 0x004740d0
OSErr Construct8BitAlphaTable(void)
{
    short level, i, j;
    Handle tableH;

    tableH = GetResource(kAlphaTableType, kAlphaTableID);

    if (tableH == NULL)
        return resNotFound;

    LockAHandle(tableH);

    for (level = 0; level < kAlphaLevels; level++) {
        for (i = 0; i < 256; i++) {
            alphaTable[level][i] = (unsigned char *)AllocAPointer(256);

            for (j = 0; j < 256; j++) {
                alphaTable[level][i][j] =
                        (*(AlphaTable *)*tableH)[kAlphaLevels - 1 - level][i][j];
            }
        }
    }

    ReleaseResource(tableH);

    return noErr;
}
