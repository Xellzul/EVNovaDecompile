/* the license codes the game refuses, and the checks against them */
#ifndef PIRATEDCODES_H
#define PIRATEDCODES_H

#include "gameconst.h"

#define kPiratedCodeCount 38

#define kPiratedCode0   0x0284801349262406ULL
#define kPiratedCode1   0x0101e057b160ee02ULL
#define kPiratedCode2   0x07365c430b23e131ULL
#define kPiratedCode3   0x07345d430b23e131ULL
#define kPiratedCode4   0x05d4013a1123c94aULL
#define kPiratedCode5   0x08d22033a5a9ae47ULL
#define kPiratedCode6   0x08d02133a5a9ae47ULL
#define kPiratedCode7   0x0940f13e07262d74ULL
#define kPiratedCode8   0x01e8616da73a6b41ULL
#define kPiratedCode9   0x03395a952823e649ULL
#define kPiratedCode10  0x033b5a952803f64bULL
#define kPiratedCode11  0x0b795a952803f64aULL
#define kPiratedCode12  0x00dd021413f10475ULL
#define kPiratedCode13  0x00df021413d11477ULL
#define kPiratedCode14  0x009f021413d11476ULL
#define kPiratedCode15  0x09224585278cbf5bULL
#define kPiratedCode16  0x0bf35041709a3940ULL
#define kPiratedCode17  0x03f15041709a3946ULL
#define kPiratedCode18  0x0125a4aa21b1cf03ULL
#define kPiratedCode19  0x03a31e5b03829d3dULL
#define kPiratedCode20  0x009f8c40aac47814ULL
#define kPiratedCode21  0x045ac4b40fb08b36ULL
#define kPiratedCode22  0x0c1ac5bc0b909b37ULL
#define kPiratedCode23  0x02a974140d644b4dULL
#define kPiratedCode24  0x02a9741409644b49ULL
#define kPiratedCode25  0x0aab751c09445b49ULL
#define kPiratedCode26  0x02eb751c09445b4aULL
#define kPiratedCode27  0x01e24b6c4b56f67eULL
#define kPiratedCode28  0x048c30d71f489e43ULL
#define kPiratedCode29  0x0c8c31d71f489e45ULL
#define kPiratedCode30  0x04cc31d71f489e46ULL
#define kPiratedCode31  0x0c8e31d71f489e47ULL
#define kPiratedCode32  0x0cce31d71f489e40ULL
#define kPiratedCode33  0x0561f87749b27666ULL
#define kPiratedCode34  0x090a1452e822bd05ULL
#define kPiratedCode35  0x04c23c3d8c45fe08ULL
#define kPiratedCode36  0x03e90792a484de04ULL
#define kPiratedCode37  0x000881643da5fb73ULL

#define PIRATED_CODES \
    kPiratedCode0, kPiratedCode1, kPiratedCode2, kPiratedCode3, kPiratedCode4, \
    kPiratedCode5, kPiratedCode6, kPiratedCode7, kPiratedCode8, kPiratedCode9, \
    kPiratedCode10, kPiratedCode11, kPiratedCode12, kPiratedCode13, kPiratedCode14, \
    kPiratedCode15, kPiratedCode16, kPiratedCode17, kPiratedCode18, kPiratedCode19, \
    kPiratedCode20, kPiratedCode21, kPiratedCode22, kPiratedCode23, kPiratedCode24, \
    kPiratedCode25, kPiratedCode26, kPiratedCode27, kPiratedCode28, kPiratedCode29, \
    kPiratedCode30, kPiratedCode31, kPiratedCode32, kPiratedCode33, kPiratedCode34, \
    kPiratedCode35, kPiratedCode36, kPiratedCode37

/* a check hides its key behind the salt of the same number */
#define kCodeSalt0   0x6e1bbb2b46dfcc17ULL
#define kCodeSalt1   0x1f1e62f77679a8c9ULL
#define kCodeSalt2   0xa63b2518c45f7e5bULL
#define kCodeSalt3   0xa298c3a6ef99fff6ULL
#define kCodeSalt4   0xe38ddae6a46ec9deULL
#define kCodeSalt5   0xf6100bf185059c3dULL
#define kCodeSalt6   0xab89232d6fa52638ULL
#define kCodeSalt7   0x921ec281c26516f7ULL
#define kCodeSalt8   0x69d6a8458c7c1bd1ULL
#define kCodeSalt9   0xef0971bf3d10d5ddULL
#define kCodeSalt10  0xb3deefe6846a1331ULL
#define kCodeSalt11  0x847ba0013f907235ULL
#define kCodeSalt12  0x01175258fee9b4f0ULL
#define kCodeSalt13  0xd9eab6006f7c65a8ULL
#define kCodeSalt14  0xcb0b794232805675ULL
#define kCodeSalt15  0x77c04b34263c359eULL
#define kCodeSalt16  0xaa30db1ee9c7913aULL
#define kCodeSalt17  0xe5a3c8161b574a9fULL
#define kCodeSalt18  0xf620d1527b25efd6ULL
#define kCodeSalt19  0x8c0db41cb7473d23ULL
#define kCodeSalt20  0xf6170bf185359c3dULL
#define kCodeSalt21  kCodeSalt8
#define kCodeSalt22  kCodeSalt8
#define kCodeSalt23  kCodeSalt9
#define kCodeSalt24  kCodeSalt10
#define kCodeSalt25  kCodeSalt11
#define kCodeSalt26  kCodeSalt12
#define kCodeSalt27  kCodeSalt1
#define kCodeSalt28  kCodeSalt16
#define kCodeSalt29  kCodeSalt8
#define kCodeSalt30  kCodeSalt9
#define kCodeSalt31  kCodeSalt10
#define kCodeSalt32  kCodeSalt11
#define kCodeSalt33  kCodeSalt12
#define kCodeSalt34  kCodeSalt13
#define kCodeSalt35  kCodeSalt14
#define kCodeSalt36  kCodeSalt15
#define kCodeSalt37  0xab854897fa4249b0ULL

/* mismatch = 0 if the codes are the same; the top four bits differ from call to call */
#define CompareLicenseCodes(mismatch, key, pirated) \
    do { \
        unsigned long long want = pirated; \
        unsigned long long got = key; \
        want <<= 4; \
        want >>= 4; \
        got <<= 4; \
        got >>= 4; \
        mismatch = want != got; \
    } while (0)

#define CodeMismatch(mismatch, key, salt, n) \
    CompareLicenseCodes(mismatch, (key) ^ kCodeSalt##salt, kPiratedCode##n ^ kCodeSalt##n)

#define kPlayerCodes 3
#define CHECK_PLAYER_CODES(mismatch, key) \
    CodeMismatch(mismatch[0], key, 0, 0); \
    CodeMismatch(mismatch[1], key, 1, 1); \
    CodeMismatch(mismatch[2], key, 2, 2)

#define kWeaponCodes 4
#define CHECK_WEAPON_CODES(mismatch, key) \
    CodeMismatch(mismatch[0], key, 5, 5); \
    CodeMismatch(mismatch[1], key, 3, 3); \
    CodeMismatch(mismatch[2], key, 2, 2); \
    CodeMismatch(mismatch[3], key, 4, 4)

#define kShipyardCodes 4
#define CHECK_SHIPYARD_CODES(mismatch, key) \
    CodeMismatch(mismatch[0], key, 9, 9); \
    CodeMismatch(mismatch[1], key, 7, 7); \
    CodeMismatch(mismatch[2], key, 6, 6); \
    CodeMismatch(mismatch[3], key, 8, 8)

#define kMapCodes 4
#define CHECK_MAP_CODES(mismatch, key) \
    CodeMismatch(mismatch[0], key, 14, 14); \
    CodeMismatch(mismatch[1], key, 16, 16); \
    CodeMismatch(mismatch[2], key, 17, 17); \
    CodeMismatch(mismatch[3], key, 15, 15)

#define kWarshipCodes 5
#define CHECK_WARSHIP_CODES(mismatch, key) \
    CodeMismatch(mismatch[0], key, 20, 20); \
    CodeMismatch(mismatch[1], key, 18, 18); \
    CodeMismatch(mismatch[2], key, 0, 0); \
    CodeMismatch(mismatch[3], key, 19, 19); \
    CodeMismatch(mismatch[4], key, 1, 1)

#define kPilotCodes 4
#define CHECK_PILOT_CODES(mismatch, key) \
    CodeMismatch(mismatch[0], key, 10, 10); \
    CodeMismatch(mismatch[1], key, 12, 12); \
    CodeMismatch(mismatch[2], key, 13, 13); \
    CodeMismatch(mismatch[3], key, 11, 11)

/* the start's check of the whole list */
#define kCodeHitMask    0x07bdfef7fbdfef78LL
#define LicenseCodesEqual(got, pirated)  (((got ^ pirated) & kCodeHitMask) != 0 ? 0 : 1)
#define CodeHit(key, n) \
    LicenseCodesEqual((key) ^ kCodeSalt##n, kPiratedCode##n ^ kCodeSalt##n)
#define FIND_PIRATED_CODES(hit, key) \
    do { \
        hit[0] = CodeHit(key, 0); \
        hit[1] = CodeHit(key, 1); \
        hit[2] = CodeHit(key, 2); \
        hit[3] = CodeHit(key, 3); \
        hit[4] = CodeHit(key, 4); \
        hit[5] = CodeHit(key, 5); \
        hit[6] = CodeHit(key, 6); \
        hit[7] = CodeHit(key, 7); \
        hit[8] = CodeHit(key, 8); \
        hit[9] = CodeHit(key, 9); \
        hit[10] = CodeHit(key, 10); \
        hit[11] = CodeHit(key, 11); \
        hit[12] = CodeHit(key, 12); \
        hit[13] = CodeHit(key, 13); \
        hit[14] = CodeHit(key, 14); \
        hit[15] = CodeHit(key, 15); \
        hit[16] = CodeHit(key, 16); \
        hit[17] = CodeHit(key, 17); \
        hit[18] = CodeHit(key, 18); \
        hit[19] = CodeHit(key, 19); \
        hit[20] = CodeHit(key, 20); \
        hit[21] = CodeHit(key, 21); \
        hit[22] = CodeHit(key, 22); \
        hit[23] = CodeHit(key, 23); \
        hit[24] = CodeHit(key, 24); \
        hit[25] = CodeHit(key, 25); \
        hit[26] = CodeHit(key, 26); \
        hit[27] = CodeHit(key, 27); \
        hit[28] = CodeHit(key, 28); \
        hit[29] = CodeHit(key, 29); \
        hit[30] = CodeHit(key, 30); \
        hit[31] = CodeHit(key, 31); \
        hit[32] = CodeHit(key, 32); \
        hit[33] = CodeHit(key, 33); \
        hit[34] = CodeHit(key, 34); \
        hit[35] = CodeHit(key, 35); \
        hit[36] = CodeHit(key, 36); \
        hit[37] = CodeHit(key, 37); \
    } while (0)

#endif
