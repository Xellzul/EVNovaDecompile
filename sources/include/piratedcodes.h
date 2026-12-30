/* the license codes each version refuses, one list, and the checks against it */
#ifndef PIRATEDCODES_H
#define PIRATEDCODES_H

#include "gameconst.h"

#if NOVA_VER <= 10006
#define kPiratedCodeCount 20
#elif NOVA_VER <= 10008
#define kPiratedCodeCount 29
#elif NOVA_VER <= 10009
#define kPiratedCodeCount 37
#else
#define kPiratedCodeCount 38
#endif

#if NOVA_VER <= 10000
#define kPiratedCode0   0x02234f101c6c58a5ULL
#define kPiratedCode1   0x066e6617ac270d45ULL
#define kPiratedCode2   0x042c5449604eb3f6ULL
#define kPiratedCode3   0x0074bb0882a45748ULL
#define kPiratedCode4   0x0787dbefd5db7690ULL
#define kPiratedCode5   0x04c23b1ab4ebedbfULL
#define kPiratedCode6   0x091561c651472940ULL
#define kPiratedCode7   0x013e811e3c34cafcULL
#define kPiratedCode8   0x087fc0fa41890230ULL
#define kPiratedCode9   0x09262e556c602ea5ULL
#define kPiratedCode10  0x0bffb01e20c02fbfULL
#define kPiratedCode11  0x0cf4f22644709159ULL
#define kPiratedCode12  0x08083695d0c45b13ULL
#define kPiratedCode13  0x06c7420249812e5aULL
#define kPiratedCode14  0x0aed4d5285e3d866ULL
#define kPiratedCode15  0x09224585278cbf5bULL
#define kPiratedCode16  0x026ededb52b945e5ULL
#define kPiratedCode17  0x0547539ea3626736ULL
#define kPiratedCode18  0x004b748d46414023ULL
#define kPiratedCode19  0x09edc0a29f110059ULL
#elif NOVA_VER <= 10003
#define kPiratedCode0   0x0284801349262406ULL
#define kPiratedCode1   0x0101e057b160ee02ULL
#define kPiratedCode2   0x07365c430b23e131ULL
#define kPiratedCode3   0x07345d430b23e131ULL
#if NOVA_VER <= 10002
#define kPiratedCode4   0x0787dbefd5db7690ULL
#else
#define kPiratedCode4   0x05d4013a1123c94aULL
#endif
#define kPiratedCode5   0x04c23b1ab4ebedbfULL
#define kPiratedCode6   0x091561c651472940ULL
#define kPiratedCode7   0x013e811e3c34cafcULL
#define kPiratedCode8   0x0284801349262406ULL
#define kPiratedCode9   0x09262e556c602ea5ULL
#define kPiratedCode10  0x0bffb01e20c02fbfULL
#define kPiratedCode11  0x0cf4f22644709159ULL
#define kPiratedCode12  0x08083695d0c45b13ULL
#define kPiratedCode13  0x0101e057b160ee02ULL
#define kPiratedCode14  0x0aed4d5285e3d866ULL
#define kPiratedCode15  0x09224585278cbf5bULL
#define kPiratedCode16  0x026ededb52b945e5ULL
#define kPiratedCode17  0x0547539ea3626736ULL
#define kPiratedCode18  0x004b748d46414023ULL
#define kPiratedCode19  0x09edc0a29f110059ULL
#elif NOVA_VER <= 10004
#define kPiratedCode0   0x0284801349262406ULL
#define kPiratedCode1   0x0101e057b160ee02ULL
#define kPiratedCode2   0x07365c430b23e131ULL
#define kPiratedCode3   0x07345d430b23e131ULL
#define kPiratedCode4   0x05d4013a1123c94aULL
#define kPiratedCode5   0x08d22033a5a9ae47ULL
#define kPiratedCode6   0x08d02133a5a9ae47ULL
#define kPiratedCode7   0x013e811e3c34cafcULL
#define kPiratedCode8   0x0284801349262406ULL
#define kPiratedCode9   0x09262e556c602ea5ULL
#define kPiratedCode10  0x0101e057b160ee02ULL
#define kPiratedCode11  0x0cf4f22644709159ULL
#define kPiratedCode12  0x07365c430b23e131ULL
#define kPiratedCode13  0x06c7420249812e5aULL
#define kPiratedCode14  0x07345d430b23e131ULL
#define kPiratedCode15  0x09224585278cbf5bULL
#define kPiratedCode16  0x05d4013a1123c94aULL
#define kPiratedCode17  0x0547539ea3626736ULL
#define kPiratedCode18  0x08d22033a5a9ae47ULL
#define kPiratedCode19  0x08d02133a5a9ae47ULL
#elif NOVA_VER == 10006 && NOVA_REV == 1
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
#define kPiratedCode15  0x0bf3514170ba2942ULL
#define kPiratedCode16  0x0bf35041709a3940ULL
#define kPiratedCode17  0x03f15041709a3946ULL
#define kPiratedCode18  0x004b748d46414023ULL
#define kPiratedCode19  0x09edc0a29f110059ULL
#elif NOVA_VER <= 10006
#define kPiratedCode0   0x0284801349262406ULL
#define kPiratedCode1   0x0101e057b160ee02ULL
#define kPiratedCode2   0x07365c430b23e131ULL
#define kPiratedCode3   0x07345d430b23e131ULL
#define kPiratedCode4   0x05d4013a1123c94aULL
#define kPiratedCode5   0x08d22033a5a9ae47ULL
#define kPiratedCode6   0x08d02133a5a9ae47ULL
#define kPiratedCode7   0x0940f13e07262d74ULL
#define kPiratedCode8   0x01e8616da73a6b41ULL
#define kPiratedCode9   0x09262e556c602ea5ULL
#define kPiratedCode10  0x0101e057b160ee02ULL
#define kPiratedCode11  0x0940f13e07262d74ULL
#define kPiratedCode12  0x07365c430b23e131ULL
#define kPiratedCode13  0x01e8616da73a6b41ULL
#define kPiratedCode14  0x07345d430b23e131ULL
#define kPiratedCode15  0x09224585278cbf5bULL
#define kPiratedCode16  0x05d4013a1123c94aULL
#define kPiratedCode17  0x0940f13e07262d74ULL
#define kPiratedCode18  0x08d22033a5a9ae47ULL
#define kPiratedCode19  0x08d02133a5a9ae47ULL
#elif NOVA_VER <= 10008
#define kPiratedCode0   0x0284801349262406ULL
#define kPiratedCode1   0x0101e057b160ee02ULL
#define kPiratedCode2   0x07365c430b23e131ULL
#define kPiratedCode3   0x07345d430b23e131ULL
#define kPiratedCode4   0x05d4013a1123c94aULL
#define kPiratedCode5   0x08d22033a5a9ae47ULL
#define kPiratedCode6   0x08d02133a5a9ae47ULL
#define kPiratedCode7   0x0940f13e07262d74ULL
#define kPiratedCode8   0x01e8616da73a6b41ULL
#define kPiratedCode9   0x09262e556c602ea5ULL
#define kPiratedCode10  0x033b5a952803f64bULL
#define kPiratedCode11  0x0b795a952803f64aULL
#define kPiratedCode12  0x00dd021413f10475ULL
#define kPiratedCode13  0x00df021413d11477ULL
#define kPiratedCode14  0x009f021413d11476ULL
#define kPiratedCode15  0x09224585278cbf5bULL
#define kPiratedCode16  0x0bf35041709a3940ULL
#define kPiratedCode17  0x03f15041709a3946ULL
#define kPiratedCode18  0x01cc616da73a6b41ULL
#define kPiratedCode19  0x0125a4aa21b1cf03ULL
#define kPiratedCode20  0x03a31e5b03829d3dULL
#define kPiratedCode21  0x009f8c40aac47814ULL
#define kPiratedCode22  0x045ac4b40fb08b36ULL
#define kPiratedCode23  0x0c1ac5bc0b909b37ULL
#define kPiratedCode24  0x02a974140d644b4dULL
#define kPiratedCode25  0x02a9741409644b49ULL
#define kPiratedCode26  0x0aab751c09445b49ULL
#define kPiratedCode27  0x02eb751c09445b4aULL
#define kPiratedCode28  0x01e24b6c4b56f67eULL
#else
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
#endif

#define PIRATED_CODES_20 \
    kPiratedCode0, kPiratedCode1, kPiratedCode2, kPiratedCode3, kPiratedCode4, \
    kPiratedCode5, kPiratedCode6, kPiratedCode7, kPiratedCode8, kPiratedCode9, \
    kPiratedCode10, kPiratedCode11, kPiratedCode12, kPiratedCode13, kPiratedCode14, \
    kPiratedCode15, kPiratedCode16, kPiratedCode17, kPiratedCode18, kPiratedCode19
#if NOVA_VER <= 10006
#define PIRATED_CODES PIRATED_CODES_20
#elif NOVA_VER <= 10008
#define PIRATED_CODES PIRATED_CODES_20, \
    kPiratedCode20, kPiratedCode21, kPiratedCode22, kPiratedCode23, kPiratedCode24, \
    kPiratedCode25, kPiratedCode26, kPiratedCode27, kPiratedCode28
#elif NOVA_VER <= 10009
#define PIRATED_CODES PIRATED_CODES_20, \
    kPiratedCode20, kPiratedCode21, kPiratedCode22, kPiratedCode23, kPiratedCode24, \
    kPiratedCode25, kPiratedCode26, kPiratedCode27, kPiratedCode28, kPiratedCode29, \
    kPiratedCode30, kPiratedCode31, kPiratedCode32, kPiratedCode33, kPiratedCode34, \
    kPiratedCode35, kPiratedCode36
#else
#define PIRATED_CODES PIRATED_CODES_20, \
    kPiratedCode20, kPiratedCode21, kPiratedCode22, kPiratedCode23, kPiratedCode24, \
    kPiratedCode25, kPiratedCode26, kPiratedCode27, kPiratedCode28, kPiratedCode29, \
    kPiratedCode30, kPiratedCode31, kPiratedCode32, kPiratedCode33, kPiratedCode34, \
    kPiratedCode35, kPiratedCode36, kPiratedCode37
#endif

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
#if NOVA_VER > 10006 /* the later entries but the last use the first ones' salts again */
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
#endif

/* the key checks' result bytes: tested unsigned in 1.0.10, plain char where 1.1.1's gcc shows the sign */
#if TARGET_OS_MAC && NOVA_VER <= 10010
typedef Boolean CodeCheckFlag;
#else
typedef char CodeCheckFlag;
#endif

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

/* SALT is N but in 1.0.4's main */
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

#if NOVA_VER <= 10006
#define kWarshipCodes 4
#define CHECK_WARSHIP_CODES(mismatch, key) \
    CodeMismatch(mismatch[0], key, 18, 18); \
    CodeMismatch(mismatch[1], key, 0, 0); \
    CodeMismatch(mismatch[2], key, 19, 19); \
    CodeMismatch(mismatch[3], key, 1, 1)
#else
#define kWarshipCodes 5
#define CHECK_WARSHIP_CODES(mismatch, key) \
    CodeMismatch(mismatch[0], key, 20, 20); \
    CodeMismatch(mismatch[1], key, 18, 18); \
    CodeMismatch(mismatch[2], key, 0, 0); \
    CodeMismatch(mismatch[3], key, 19, 19); \
    CodeMismatch(mismatch[4], key, 1, 1)
#endif

#if TARGET_OS_MAC && NOVA_VER > 10006
#define kPilotCodes 5
#define CHECK_PILOT_CODES(mismatch, key) \
    CodeMismatch(mismatch[0], key, 10, 10); \
    CodeMismatch(mismatch[1], key, 12, 12); \
    CodeMismatch(mismatch[2], key, 13, 13); \
    CodeMismatch(mismatch[3], key, 11, 11); \
    CodeMismatch(mismatch[4], key, 20, 20)
#else
#define kPilotCodes 4
#define CHECK_PILOT_CODES(mismatch, key) \
    CodeMismatch(mismatch[0], key, 10, 10); \
    CodeMismatch(mismatch[1], key, 12, 12); \
    CodeMismatch(mismatch[2], key, 13, 13); \
    CodeMismatch(mismatch[3], key, 11, 11)
#endif

/* the start's check of the whole list */
#if NOVA_VER <= 10004 /* BUG: copied lines keep the salt of the first two, so codes 2 to 19 never match */
#define CHECK_ALL_CODES(mismatch, key) \
    CodeMismatch(mismatch[0], key, 0, 0); \
    CodeMismatch(mismatch[1], key, 1, 1); \
    CodeMismatch(mismatch[2], key, 1, 2); \
    CodeMismatch(mismatch[3], key, 1, 3); \
    CodeMismatch(mismatch[4], key, 1, 4); \
    CodeMismatch(mismatch[5], key, 1, 5); \
    CodeMismatch(mismatch[6], key, 1, 6); \
    CodeMismatch(mismatch[7], key, 1, 7); \
    CodeMismatch(mismatch[8], key, 1, 8); \
    CodeMismatch(mismatch[9], key, 1, 9); \
    CodeMismatch(mismatch[10], key, 0, 10); \
    CodeMismatch(mismatch[11], key, 1, 11); \
    CodeMismatch(mismatch[12], key, 1, 12); \
    CodeMismatch(mismatch[13], key, 1, 13); \
    CodeMismatch(mismatch[14], key, 1, 14); \
    CodeMismatch(mismatch[15], key, 1, 15); \
    CodeMismatch(mismatch[16], key, 1, 16); \
    CodeMismatch(mismatch[17], key, 1, 17); \
    CodeMismatch(mismatch[18], key, 1, 18); \
    CodeMismatch(mismatch[19], key, 1, 19)
#elif NOVA_VER <= 10008
#define CHECK_CODES_20(mismatch, key) \
    CodeMismatch(mismatch[0], key, 0, 0); \
    CodeMismatch(mismatch[1], key, 1, 1); \
    CodeMismatch(mismatch[2], key, 2, 2); \
    CodeMismatch(mismatch[3], key, 3, 3); \
    CodeMismatch(mismatch[4], key, 4, 4); \
    CodeMismatch(mismatch[5], key, 5, 5); \
    CodeMismatch(mismatch[6], key, 6, 6); \
    CodeMismatch(mismatch[7], key, 7, 7); \
    CodeMismatch(mismatch[8], key, 8, 8); \
    CodeMismatch(mismatch[9], key, 9, 9); \
    CodeMismatch(mismatch[10], key, 10, 10); \
    CodeMismatch(mismatch[11], key, 11, 11); \
    CodeMismatch(mismatch[12], key, 12, 12); \
    CodeMismatch(mismatch[13], key, 13, 13); \
    CodeMismatch(mismatch[14], key, 14, 14); \
    CodeMismatch(mismatch[15], key, 15, 15); \
    CodeMismatch(mismatch[16], key, 16, 16); \
    CodeMismatch(mismatch[17], key, 17, 17); \
    CodeMismatch(mismatch[18], key, 18, 18); \
    CodeMismatch(mismatch[19], key, 19, 19)
#if NOVA_VER > 10006
#define CHECK_ALL_CODES(mismatch, key) \
    CHECK_CODES_20(mismatch, key); \
    CodeMismatch(mismatch[20], key, 20, 20); \
    CodeMismatch(mismatch[21], key, 21, 21); \
    CodeMismatch(mismatch[22], key, 22, 22); \
    CodeMismatch(mismatch[23], key, 23, 23); \
    CodeMismatch(mismatch[24], key, 24, 24); \
    CodeMismatch(mismatch[25], key, 25, 25); \
    CodeMismatch(mismatch[26], key, 26, 26); \
    CodeMismatch(mismatch[27], key, 27, 27); \
    CodeMismatch(mismatch[28], key, 28, 28)
#else
#define CHECK_ALL_CODES(mismatch, key) \
    CHECK_CODES_20(mismatch, key)
#endif
#else
#define kCodeHitMask    0x07bdfef7fbdfef78LL
/* no parentheses round the two: the 68k program does each ^ by itself */
#define LicenseCodesEqual(got, pirated)  (((got ^ pirated) & kCodeHitMask) != 0 ? 0 : 1)
#define CodeHit(key, n) \
    LicenseCodesEqual((key) ^ kCodeSalt##n, kPiratedCode##n ^ kCodeSalt##n)
#define FIND_CODES_37(hit, key) \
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
    hit[36] = CodeHit(key, 36);
#if NOVA_VER <= 10009
#define FIND_PIRATED_CODES(hit, key) \
    do { \
        FIND_CODES_37(hit, key) \
    } while (0)
#else
#define FIND_PIRATED_CODES(hit, key) \
    do { \
        FIND_CODES_37(hit, key) \
        hit[37] = CodeHit(key, 37); \
    } while (0)
#endif
#endif

#endif
