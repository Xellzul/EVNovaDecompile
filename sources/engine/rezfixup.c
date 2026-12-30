// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* a resource just loaded: grown to its full size and swapped to little endian */
#include "macport.h"
#include "resources.h"
#include "gameutil.h"
#include "burger.h"
#include "endianswap.h"

EXTERN_C_BEGIN

/* how each type is swapped */
unsigned short misnSwaps[18] = { /* 'mïsn' */
    kSwapRun, kSwapShort, 14,
    kSwapLong,
    kSwapRun, kSwapShort, 30,
    kSwapSkipN, 1530,
    kSwapLong,
    kSwapLong,
    kSwapShort,
    kSwapSkipN, 320,
    kSwapRun, kSwapShort, 9,
    kSwapEnd
};
unsigned short spinSwaps[4] = { /* 'spïn' */
    kSwapRun, kSwapShort, 6,
    kSwapEnd
};
unsigned short shanSwaps[4] = { /* 'shän' */
    kSwapRun, kSwapShort, 96,
    kSwapEnd
};
unsigned short spobSwaps[22] = { /* 'spöb' */
    kSwapRun, kSwapShort, 3,
    kSwapLong,
    kSwapRun, kSwapShort, 22,
    kSwapSkipN, 510,
    kSwapLong,
    kSwapShort,
    kSwapShort,
    kSwapLong,
    kSwapRun, kSwapShort, 3,
    kSwapSkipN, 510,
    kSwapRun, kSwapShort, 13,
    kSwapEnd
};
unsigned short systSwaps[12] = { /* 'sÿst' */
    kSwapRun, kSwapShort, 71,
    kSwapLong,
    kSwapShort,
    kSwapShort,
    kSwapSkipN, 256,
    kSwapRun, kSwapShort, 11,
    kSwapEnd
};
unsigned short outfSwaps[16] = { /* 'oütf' */
    kSwapRun, kSwapShort, 7,
    kSwapLong,
    kSwapRun, kSwapShort, 6,
    kSwapRun, kSwapLong, 4,
    kSwapSkipN, 958,
    kSwapRun, kSwapShort, 12,
    kSwapEnd
};
unsigned short weapSwaps[21] = { /* 'wëap' */
    kSwapRun, kSwapShort, 22,
    kSwapLong,
    kSwapShort,
    kSwapShort,
    kSwapShort,
    kSwapLong,
    kSwapLong,
    kSwapRun, kSwapShort, 10,
    kSwapLong,
    kSwapRun, kSwapShort, 14,
    kSwapLong,
    kSwapRun, kSwapShort, 8,
    kSwapEnd
};
unsigned short shipSwaps[34] = { /* 'shïp' */
    kSwapRun, kSwapShort, 24,
    kSwapLong,
    kSwapRun, kSwapShort, 24,
    kSwapLong,
    kSwapLong,
    kSwapSkipN, 766,
    kSwapRun, kSwapShort, 11,
    kSwapLong,
    kSwapLong,
    kSwapRun, kSwapShort, 36,
    kSwapSkipN, 766,
    kSwapRun, kSwapShort, 12,
    kSwapSkipN, 64,
    kSwapShort,
    kSwapShort,
    kSwapLong,
    kSwapLong,
    kSwapRun, kSwapShort, 9,
    kSwapEnd
};
unsigned short dudeSwaps[4] = { /* 'düde' */
    kSwapRun, kSwapShort, 44,
    kSwapEnd
};
unsigned short govtSwaps[19] = { /* 'gövt' */
    kSwapRun, kSwapShort, 26,
    kSwapSkipN, 32,
    kSwapRun, kSwapLong, 2,
    kSwapRun, kSwapShort, 4,
    kSwapSkipN, 64,
    kSwapLong,
    kSwapLong,
    kSwapRun, kSwapShort, 10,
    kSwapEnd
};
unsigned short persSwaps[19] = { /* 'përs' */
    kSwapRun, kSwapShort, 18,
    kSwapLong,
    kSwapRun, kSwapShort, 6,
    kSwapSkipN, 256,
    kSwapShort,
    kSwapShort,
    kSwapShort,
    kSwapSkipN, 64,
    kSwapLong,
    kSwapRun, kSwapShort, 9,
    kSwapEnd
};
unsigned short oopsSwaps[9] = { /* 'öops' */
    kSwapRun, kSwapShort, 5,
    kSwapSkipN, 256,
    kSwapRun, kSwapShort, 8,
    kSwapEnd
};
unsigned short nebuSwaps[6] = { /* 'nëbu' */
    kSwapRun, kSwapShort, 4,
    kSwapSkipN, 510,
    kSwapEnd
};
unsigned short boomSwaps[4] = { /* 'bööm' */
    kSwapRun, kSwapShort, 3,
    kSwapEnd
};
unsigned short fletSwaps[9] = { /* 'flët' */
    kSwapRun, kSwapShort, 15,
    kSwapSkipN, 256,
    kSwapRun, kSwapShort, 10,
    kSwapEnd
};
unsigned short junkSwaps[6] = { /* 'jünk' */
    kSwapRun, kSwapShort, 19,
    kSwapSkipN, 638,
    kSwapEnd
};
unsigned short cronSwaps[12] = { /* 'crön' */
    kSwapRun, kSwapShort, 12,
    kSwapSkipN, 766,
    kSwapRun, kSwapLong, 4,
    kSwapRun, kSwapShort, 8,
    kSwapEnd
};
unsigned short rankSwaps[10] = { /* 'ränk' */
    kSwapShort,
    kSwapShort,
    kSwapShort,
    kSwapRun, kSwapLong, 4,
    kSwapShort,
    kSwapSkipN, 128,
    kSwapEnd
};
unsigned short roidSwaps[8] = { /* 'röid' */
    kSwapRun, kSwapShort, 5,
    kSwapLong,
    kSwapRun, kSwapShort, 13,
    kSwapEnd
};
unsigned short ebugSwaps[4] = { /* 'ëbug' */
    kSwapRun, kSwapShort, 32,
    kSwapEnd
};
unsigned short intfSwaps[29] = { /* 'ïntf' */
    kSwapLong,
    kSwapLong,
    kSwapRun, kSwapShort, 4,
    kSwapLong,
    kSwapLong,
    kSwapRun, kSwapShort, 4,
    kSwapLong,
    kSwapRun, kSwapShort, 4,
    kSwapLong,
    kSwapRun, kSwapShort, 4,
    kSwapLong,
    kSwapLong,
    kSwapRun, kSwapShort, 16,
    kSwapSkipN, 64,
    kSwapRun, kSwapShort, 3,
    kSwapEnd
};
unsigned short rleSwaps[4] = { /* rlë8, rlëD */
    kSwapRun, kSwapShort, 8,
    kSwapEnd
};
unsigned short colrSwaps[27] = { /* 'cölr' */
    kSwapRun, kSwapLong, 3,
    kSwapSkipN, 64,
    kSwapShort,
    kSwapRun, kSwapLong, 4,
    kSwapRun, kSwapShort, 4,
    kSwapRun, kSwapLong, 3,
    kSwapRun, kSwapShort, 12,
    kSwapRun, kSwapLong, 5,
    kSwapSkipN, 64,
    kSwapRun, kSwapShort, 11,
    kSwapEnd
};
unsigned short charSwaps[17] = { /* 'chär' */
    kSwapLong,
    kSwapRun, kSwapShort, 23,
    kSwapSkipN, 256,
    kSwapRun, kSwapShort, 4,
    kSwapSkipN, 16,
    kSwapSkipN, 16,
    kSwapRun, kSwapShort, 8,
    kSwapEnd
};
unsigned short csumSwaps[2] = { /* 'csüm' */
    kSwapLong,
    kSwapEnd
};

// FUNCTION: EVNOVA 0x004ce700
void FixupResourceByType(Handle h, uint32_t type)
{
    unsigned short *desc;
    uint32_t minSize = 0;

    switch (type) {
    case kMisnType:
        desc = misnSwaps;
        minSize = sizeof(MisnRes);
        break;
    case kSpinType:
        desc = spinSwaps;
        minSize = sizeof(SpinRes);
        break;
    case kShanType:
        desc = shanSwaps;
        minSize = sizeof(ShanRes);
        break;
    case kSpobType:
        desc = spobSwaps;
        minSize = sizeof(SpobRes);
        break;
    case kSystType:
        desc = systSwaps;
        minSize = sizeof(SystRes);
        break;
    case kOutfType:
        desc = outfSwaps;
        minSize = sizeof(OutfRes);
        break;
    case kWeapType:
        desc = weapSwaps;
        minSize = sizeof(WeapRes);
        break;
    case kShipType:
        desc = shipSwaps;
        minSize = sizeof(ShipRes);
        break;
    case kDudeType:
        desc = dudeSwaps;
        minSize = sizeof(DudeRes);
        break;
    case kGovtType:
        desc = govtSwaps;
        minSize = sizeof(GovtRes);
        break;
    case kPersType:
        desc = persSwaps;
        minSize = sizeof(PersRes);
        break;
    case kOopsType:
        desc = oopsSwaps;
        minSize = sizeof(OopsRes);
        break;
    case kNebuType:
        desc = nebuSwaps;
        minSize = sizeof(NebuRes);
        break;
    case kBoomType:
        desc = boomSwaps;
        minSize = sizeof(BoomRes);
        break;
    case kFletType:
        desc = fletSwaps;
        minSize = sizeof(FletRes);
        break;
    case kJunkType:
        desc = junkSwaps;
        minSize = sizeof(JunkRes);
        break;
    case kCronType:
        desc = cronSwaps;
        minSize = sizeof(CronRes);
        break;
    case kRankType:
        desc = rankSwaps;
        minSize = sizeof(RankRes);
        break;
    case kRoidType:
        desc = roidSwaps;
        minSize = sizeof(RoidRes);
        break;
    case kEBugType:
        desc = ebugSwaps;
        minSize = sizeof(EBugRes);
        break;
    case kIntfType:
        desc = intfSwaps;
        minSize = sizeof(IntfRes);
        break;
    case kRLE8ResType:
    case kRLEDResType:
        desc = rleSwaps;
        break;
    case kColrType:
        desc = colrSwaps;
        minSize = sizeof(ColrRes);
        break;
    case kCharType:
        desc = charSwaps;
        minSize = sizeof(CharRes);
        break;
    case kChecksumResType:
        desc = csumSwaps;
        minSize = sizeof(uint32_t);
        break;
    default:
        return;
    }

    if (GetAHandleSize(h) < minSize)
        h = ResizeAHandle(h, minSize);
    LockAHandle(h);
    SwapEndianByDescriptor((unsigned char *)*h, desc);

    if (type == kRLE8ResType || type == kRLEDResType)
        FixupRLEPixelData((unsigned char *)*h + sizeof(RLEPixelData), (RLEPixelData *)*h);
    UnlockAHandle(h);
}

EXTERN_C_END
