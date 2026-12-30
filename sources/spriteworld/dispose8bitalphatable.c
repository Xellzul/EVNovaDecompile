#include "macport.h"
#include "shipobj.h"
#include "burger.h"
#include "spriteworld.h"
#include "game.h"

uint32_t alpha; /* 0x007ceac8 */
uint32_t alphaR; /* 0x007ceacc */
uint32_t alphaG; /* 0x007cead0 */
uint32_t alphaB; /* 0x007cead4 */
uint32_t overR; /* 0x007cead8 */
uint32_t overG; /* 0x007ceadc */
uint32_t overB; /* 0x007ceae0 */
uint32_t overBias; /* 0x007ceae4 */
short scaleR; /* 0x007ceae8 */
short scaleG; /* 0x007ceaea */
short scaleB; /* 0x007ceaec */
uint32_t biasColor; /* 0x007ceaf0 */
unsigned char *alphaTable[kAlphaLevels][256]; /* 0x007ceaf4 */
RGBColor systemColors[256];

// FUNCTION: EVNOVA 0x00474300
void Dispose8BitAlphaTable(void)
{
    short i, j;

    for (i = 0; i < kAlphaLevels; i++)
        for (j = 0; j < 256; j++)
            DeallocAPointer(alphaTable[i][j]);
}

/* stands for the empty initialiser the C++ compiler makes for this file */
// FUNCTION: EVNOVA 0x00474340
void CrtInitHook3(void)
{
}
