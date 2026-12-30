/* swaps a resource by a list of endianswap.h's kinds */
#include "int32.h"
#include "gametypes.h"
#include "endianswap.h"

// FUNCTION: EVNOVA 0x004ce660
void SwapEndianByDescriptor(unsigned char *data, unsigned short *desc)
{
    unsigned char *p;
    unsigned char kind;
    unsigned char count;

    p = data;
    for (;;) {
        switch (desc[0]) {
        case kSwapSkipByte:
            p += 1;
            break;
        case kSwapShort:
            *(unsigned short *)p = SwapEndianShort((unsigned short *)p);
            p += 2;
            break;
        case kSwapLong:
            *(uint32_t *)p = SwapEndianLong((uint32_t *)p);
            p += 4;
            break;
        case kSwapSkipN:
            p += desc[1];
            desc++;
            break;
        case kSwapRun:
            count = desc[2];
            kind = desc[1];
            if (count != 0) {
                switch (kind) {
                case kSwapSkipByte:
                    p += count;
                    break;
                case kSwapShort:
                    do {
                        *(unsigned short *)p = SwapEndianShort((unsigned short *)p);
                        p += 2;
                    } while (--count != 0);
                    break;
                case kSwapLong:
                    do {
                        *(uint32_t *)p = SwapEndianLong((uint32_t *)p);
                        p += 4;
                    } while (--count != 0);
                    break;
                }
            }
            desc += 2;
            break;
        case kSwapEnd:
            return;
        }
        desc++;
    }
}
