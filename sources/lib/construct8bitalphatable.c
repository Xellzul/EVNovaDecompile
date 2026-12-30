// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* the table that mixes two colours of the palette */
#include "macport.h"
#include "burger.h"
#include "spriteworld.h"

EXTERN_C_BEGIN

#if NOVA_VER > 10010
#define kAlphaTableType     0x74c3a462      /* the same name saved as UTF-8: gcc keeps the last four bytes */
#else
#define kAlphaTableType     0x54748a62      /* 'T', 't', a-umlaut (0x8a in MacRoman), 'b' */
#endif
#define kAlphaTableID       128

/* one 256 x 256 block a blend level, the last level first */
typedef unsigned char AlphaTable[kAlphaLevels][256][256];

// FUNCTION: EVNOVA 0x004740d0
// MAC: _Construct8BitAlphaTable i386 0x000c1c05 ppc 0x000cdd60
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

EXTERN_C_END
