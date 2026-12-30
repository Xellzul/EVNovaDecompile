// COMPILE: -opt level=4,intrinsics,noieeefp -inline auto -align 4 -Cpp_exceptions off -proc pentium4 -lang c++ -bool off -str pool
// COMPILE-WHY: BurgerLib's line
/* BurgerLib ClStdlib's ExtractAString2 */

#include "burgertypes.h"
#include "burger.h"

#ifdef __cplusplus
extern "C" {
#endif

/* up to a NUL (or a line end), cut to DestSize; *BufSize is the text left in, the bytes used out */
// FUNCTION: EVNOVA 0x00530170
void ExtractAString2(const char *SrcPtr, ULong *BufSize, Word Flags, char *DestPtr, ULong DestSize)
{
    ULong remaining;
    const char *p;
    Word c;

    remaining = *BufSize;
    if (remaining != 0) {
        if (DestSize != 0) {
            --DestSize;
            DestPtr[DestSize] = 0;
        }
        p = SrcPtr;
        do {
            c = (Word8)*p++;
            if (!(Flags & EXTRACTSTRNOTRANSLATE) && c == '\r') {
                c = '\n';
                if (remaining >= 2 && *p == '\n') {
                    ++p;
                    --remaining;
                }
            }
            if ((Flags & EXTRACTSTRDELIMITLF) && c == '\n')
                break;
            if (c == 0)
                break;
            if (DestSize != 0) {
                --DestSize;
                *DestPtr++ = c;
            }
        } while (--remaining != 0);
        if (DestSize != 0)
            *DestPtr = 0;
        *BufSize = p - SrcPtr;
    }
}

#ifdef __cplusplus
}
#endif
