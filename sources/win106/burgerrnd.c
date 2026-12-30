// COMPILE: -opt level=4,intrinsics,noieeefp -inline auto -align 4 -Cpp_exceptions off -proc pentium4 -lang c++ -bool off -str pool
// COMPILE-WHY: BurgerLib's line

#include "burgertypes.h"
#include "burger.h"

#define RNDARRAYSIZE 17

/* what a seed starts from */
static const Word RndArrayDefault[RNDARRAYSIZE] = {
    1, 1, 2, 3, 5, 8, 13, 21, 54, 75, 129, 204, 323, 527, 850, 1377, 2227
};

Random_t RndMain = {
    0, 16, 4,
    {1, 1, 2, 3, 5, 8, 13, 21, 54, 75, 129, 204, 323, 527, 850, 1377, 2227}
};

/* 0 to Range, both included */
// WIN106: 0x00504430
Word RndGetRandom(Random_t *Input, Word Range)
{
    Word32 NewVal;
    Word Index1;
    Word Index2;

    if (!Range)
        return 0;
    Index1 = Input->Index1;
    Index2 = Input->Index2;
    NewVal = Input->RndArray[Index1];
    NewVal += Input->RndArray[Index2];
    Input->RndArray[Index1] = NewVal;
    NewVal += Input->Seed;
    Input->Seed = NewVal;
    --Index1;
    if ((int)Index1 < 0)
        Index1 = RNDARRAYSIZE - 1;
    --Index2;
    if ((int)Index2 < 0)
        Index2 = RNDARRAYSIZE - 1;
    Input->Index1 = Index1;
    Input->Index2 = Index2;
    ++Range;
    Range &= 0xffff;
    NewVal &= 0xffff;
    if (!Range)
        return NewVal;
    return (NewVal * Range) >> 16;
}

/* V106 stand-in: the exe has the table only; the body is Burger::Random::SetSeed's of 2007; Index2 and the 0xffff are ours */
void RndSetRandomSeed(Random_t *Input, Word Seed)
{
    Word i;

    i = 0;
    do {
        Input->RndArray[i] = RndArrayDefault[i];
    } while (++i < RNDARRAYSIZE);
    Input->Seed = 0 - Seed;
    Input->Index1 = Seed & 15;
    Input->Index2 = (Input->Index1 + 5) % RNDARRAYSIZE;
    i = ((Seed >> 8) & 31) + 1;
    do {
        RndGetRandom(Input, 0xffff);
    } while (--i);
}
