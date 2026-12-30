// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
#include "macport.h"
#include "shipobj.h"
#include "burger.h"
#include "spriteworld.h"
#include "game.h"

uint32_t alpha;
uint32_t alphaR;
uint32_t alphaG;
uint32_t alphaB;
uint32_t overR;
uint32_t overG;
uint32_t overB;
uint32_t overBias;
short scaleR;
short scaleG;
short scaleB;
uint32_t biasColor;
unsigned char *alphaTable[kAlphaLevels][256];
#if NOVA_VER > 10006
RGBColor systemColors[256];
#endif

// FUNCTION: EVNOVA 0x00474300
// MAC: _Dispose8BitAlphaTable i386 0x000c1cb6 ppc 0x000cde30
void Dispose8BitAlphaTable(void)
{
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    int i, j;
#else
    short i, j;
#endif

    for (i = 0; i < kAlphaLevels; i++)
        for (j = 0; j < 256; j++)
#if !TARGET_OS_MAC && NOVA_VER <= 10006
        {
            DeallocAPointer(alphaTable[i][j]);
            alphaTable[i][j] = NULL;
        }
#else
            DeallocAPointer(alphaTable[i][j]);
#endif
}

#ifdef __cplusplus
/* stands for the empty initialiser the C++ compiler makes for this file */
// FUNCTION: EVNOVA 0x00474340
void CrtInitHook3(void)
{
}
#endif
