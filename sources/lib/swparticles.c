// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* particles: single pixels that fly and fade */
#if !TARGET_OS_MAC && NOVA_VER <= 10006
#define SW_LINEWIN(n) \
    ((n) < 100 ? (n) + 1 : (n) < 200 ? (n) + 2 : (n) < 400 ? (n) - 65 : \
    (n) < 500 ? (n) - 125 : (n) - 142)
#endif
#include <stddef.h>

#include "gametypes.h"
#include "game.h"
#include "burger.h"
#include "macport.h"
#include "spriteworld.h"

#ifndef SW_FILE
#define SW_FILE "SWParticles.c"
#endif

#define kFullShade 32 /* of a blend; a particle fades over its last 32 ticks */

EXTERN_C_BEGIN

#ifndef MAC_GAMEUTILS_ONLY
#if !TARGET_OS_MAC && NOVA_VER <= 10006 /* an initialiser would move it in front of the others */
static ParticlePtr gParticleArray;
#else
static ParticlePtr gParticleArray = NULL;
#endif
static int32_t gLowestUnusedElement;
static int32_t gLastElementInUse;
static int32_t gNumberOfParticlesActive;
static int32_t gGravity;
static uint32_t gNumArrayElements;
#if !TARGET_OS_MAC && NOVA_VER <= 10006
static Boolean gParticlesInitialized;
#else
static Boolean gParticlesInitialized = false;
#endif
static int scrollOffsetHoriz;
static int scrollOffsetVert;
#elif TARGET_OS_MAC || NOVA_VER > 10006 /* SWGameUtils.o has none in Windows' 1.0.6 */
static ParticlePtr gParticleArray = NULL;
static int32_t gLowestUnusedElement = 0;
static int32_t gLastElementInUse = 0;
static int32_t gNumberOfParticlesActive = 0;
static int32_t gGravity = 0;
static uint32_t gNumArrayElements = 0;
static Boolean gParticlesInitialized = false;
static int scrollOffsetHoriz = 0;
static int scrollOffsetVert = 0;
#endif

#ifndef MAC_PARTICLES_ONLY
#if !TARGET_OS_MAC && NOVA_VER <= 10006
// WIN106: 0x004c3440
void HideControlStrip(void)
{
}
#endif

// FUNCTION: EVNOVA 0x0047b7d0
// MAC: _RestoreControlStrip i386 0x000c95d6 ppc 0x000d55dc
void RestoreControlStrip(void)
{
#if TARGET_API_MAC_OS8
    if (gControlStripWasVisible) {
        gControlStripWasVisible = false;
        SBShowHideControlStrip(true);
    }
#endif
}

#if TARGET_API_MAC_OS8 && !SW_68K
pascal Boolean SBIsControlStripVisible(void)
{
    return CallUniversalProc(GetToolTrapAddress(_ControlStripDispatch),
                             kD0DispatchedPascalStackBased | RESULT_SIZE(SIZE_CODE(sizeof(Boolean)))
                                 | DISPATCHED_STACK_ROUTINE_SELECTOR_SIZE(kFourByteCode), 0);
}

pascal void SBShowHideControlStrip(Boolean showIt)
{
    CallUniversalProc(GetToolTrapAddress(_ControlStripDispatch),
                      kD0DispatchedPascalStackBased | DISPATCHED_STACK_ROUTINE_SELECTOR_SIZE(kFourByteCode)
                          | DISPATCHED_STACK_ROUTINE_PARAMETER(1, SIZE_CODE(sizeof(Boolean))), 1, showIt);
}
#endif
#endif

#ifndef MAC_GAMEUTILS_ONLY

// FUNCTION: EVNOVA 0x0047b7e0
// MAC: _InitParticles i386 0x000c4f83 ppc 0x000d11c0
SW_FUNC OSErr InitParticles(int32_t maxNumParticles, int32_t gravity)
{
    OSErr err = noErr;

    gNumArrayElements = maxNumParticles;
    gGravity = gravity;
    gParticleArray = (ParticlePtr)AllocAPointer(sizeof(Particle) * gNumArrayElements);
    if (gParticleArray == NULL)
        err = memFullErr;
    else
        ClearParticles(false);
    gLowestUnusedElement = 0;
    gLastElementInUse = 0;
    gNumberOfParticlesActive = 0;
    scrollOffsetHoriz = scrollOffsetVert = 0;
    if (err == noErr)
        gParticlesInitialized = true;
    else
        gParticlesInitialized = false;
    return err;
}

// FUNCTION: EVNOVA 0x0047b870
// MAC: _DisposeParticles i386 0x000c4e80 ppc 0x000d1030
void DisposeParticles(void)
{
    if (gParticleArray != NULL) {
        DeallocAPointer(gParticleArray);
        gParticleArray = NULL;
        gLowestUnusedElement = 0;
        gLastElementInUse = 0;
        gNumberOfParticlesActive = 0;
    }
    gParticlesInitialized = false;
}

// FUNCTION: EVNOVA 0x0047b8c0
// MAC: _ClearParticles i386 0x000c4ec8 ppc 0x000d10a4
SW_FUNC void ClearParticles(Boolean active)
{
    int32_t curParticle;

    SW_ASSERT(gParticleArray != NULL, 93);
    for (curParticle = 0; curParticle < gNumArrayElements; curParticle++) {
        if (active && gParticleArray[curParticle].lifeRemaining > 1)
            gParticleArray[curParticle].lifeRemaining = 1;
        else
            gParticleArray[curParticle].lifeRemaining = 0;
    }
    gLowestUnusedElement = 0;
    gLastElementInUse = 0;
    gNumberOfParticlesActive = 0;
}

// FUNCTION: EVNOVA 0x0047b940
// MAC: _SetParticleScrollOffset i386 0x000c5008 ppc 0x000d129c
SW_FUNC void SetParticleScrollOffset(int h, int v)
{
    scrollOffsetHoriz = h;
    scrollOffsetVert = v;
}

// FUNCTION: EVNOVA 0x0047b960
// MAC: _NewParticle i386 0x000c501d ppc 0x000d12b0
SW_FUNC void NewParticle(int32_t color, int32_t horizLoc, int32_t vertLoc, int32_t horizSpeed,
                 int32_t vertSpeed, short shade, short lifeRemaining)
{
    if (gParticlesInitialized == false)
        return;

    if (gNumberOfParticlesActive < gNumArrayElements) {
        while (gParticleArray[gLowestUnusedElement].lifeRemaining > 0) /* BUG: gNumArrayElements is not asked before the read */
            gLowestUnusedElement++;

        if (gLowestUnusedElement >= gNumArrayElements || gLowestUnusedElement < 0)
            return;

        gParticleArray[gLowestUnusedElement].lifeRemaining = lifeRemaining;
        gParticleArray[gLowestUnusedElement].color = color;
        gParticleArray[gLowestUnusedElement].horizSpeed = horizSpeed;
        gParticleArray[gLowestUnusedElement].vertSpeed = vertSpeed;
        gParticleArray[gLowestUnusedElement].horizLoc = horizLoc;
        gParticleArray[gLowestUnusedElement].vertLoc = vertLoc;
        gParticleArray[gLowestUnusedElement].oldHorizLoc = horizLoc;
        gParticleArray[gLowestUnusedElement].oldVertLoc = vertLoc;
        gParticleArray[gLowestUnusedElement].drawnHorizLoc = -1;
        gParticleArray[gLowestUnusedElement].drawnVertLoc = -1;
        gParticleArray[gLowestUnusedElement].shade = shade;

        if (gLowestUnusedElement > gLastElementInUse)
            gLastElementInUse = gLowestUnusedElement;

        gNumberOfParticlesActive++;
        gLowestUnusedElement++;
    }
}

// FUNCTION: EVNOVA 0x0047bb30
// MAC: _EraseParticlesOffscreen i386 0x000c511b ppc 0x000d13c8
SW_FUNC void EraseParticlesOffscreen(SpriteWorldPtr spriteWorldP)
{
    Particle *particlePtr;
    FramePtr workFrameP = spriteWorldP->workFrameP,
             backFrameP = spriteWorldP->backFrameP;
    int visBoundsLeft, visBoundsRight, visBoundsTop, visBoundsBottom;
    int horizLoc, vertLoc;
    int32_t index, count = gLastElementInUse;

    SW_ASSERT(spriteWorldP != NULL, 185);
    SW_ASSERT(workFrameP != NULL && workFrameP->isFrameLocked, 186);
    SW_ASSERT(workFrameP->frameDepth >= 8, 187);
    SW_ASSERT(gParticlesInitialized == true, 188);

    visBoundsLeft = workFrameP->frameRect.left;
    visBoundsRight = workFrameP->frameRect.right;
    visBoundsTop = workFrameP->frameRect.top;
    visBoundsBottom = workFrameP->frameRect.bottom;

    START_32_BIT_MODE

    FOREACH_DEPTH_DO
    (
        spriteWorldP->pixelDepth,
        for (index = 0, particlePtr = gParticleArray; index <= count; index++, particlePtr++) {
            if (particlePtr->lifeRemaining > 0) {
                horizLoc = particlePtr->drawnHorizLoc;
                vertLoc = particlePtr->drawnVertLoc;

                if ((horizLoc < visBoundsRight) && (horizLoc > visBoundsLeft) &&
                    (vertLoc < visBoundsBottom) && (vertLoc > visBoundsTop))
                {
                    SET_DEPTH_PIXEL(workFrameP, horizLoc, vertLoc,
                        GET_DEPTH_PIXEL(backFrameP, horizLoc, vertLoc))
                }
            }
        }
    )

    END_32_BIT_MODE
}

#define SET_TRANS_PIXEL(frame, x, y, c, level)                                  \
    if (DEPTH == 8)                                                             \
        *SW_PIXELPTR8(frame, x, y) = Trans8Bit(c, *SW_PIXELPTR8(frame, x, y), level); \
    else if (DEPTH == 16)                                                       \
        *SW_PIXELPTR16(frame, x, y) = Trans16Bit(c, *SW_PIXELPTR16(frame, x, y), level); \
    else                                                                        \
        *SW_PIXELPTR32(frame, x, y) = c;

#if NOVA_VER > 10010
// MAC: _EraseParticlesScrollingOffscreen i386 0x000c5403 ppc 0x000d16b4
SW_FUNC void EraseParticlesScrollingOffscreen(SpriteWorldPtr spriteWorldP)
{
    Particle *particlePtr;
    FramePtr workFrameP = spriteWorldP->workFrameP,
                backFrameP = spriteWorldP->backFrameP;
    int visBoundsLeft, visBoundsRight, visBoundsTop, visBoundsBottom;
    int horizLoc, vertLoc;
    int32_t index, count = gLastElementInUse;

    SW_ASSERT(spriteWorldP != NULL, 234);
    SW_ASSERT(spriteWorldP->workFrameP != NULL && workFrameP->isFrameLocked, 235);
    SW_ASSERT(workFrameP->frameDepth >= 8, 236);
    SW_ASSERT(gParticlesInitialized == true, 237);

    visBoundsLeft = spriteWorldP->oldVisScrollRect.left;
    visBoundsRight = spriteWorldP->oldVisScrollRect.right;
    visBoundsTop = spriteWorldP->oldVisScrollRect.top;
    visBoundsBottom = spriteWorldP->oldVisScrollRect.bottom;
    FOREACH_DEPTH_DO
    (
        spriteWorldP->pixelDepth,
        for (index = 0, particlePtr = gParticleArray; index <= count; index++, particlePtr++) {
            if (particlePtr->lifeRemaining > 0) {
                horizLoc = SW_FIX2INT(particlePtr->oldHorizLoc);
                vertLoc = SW_FIX2INT(particlePtr->oldVertLoc);

                if ((horizLoc < visBoundsRight) && (horizLoc > visBoundsLeft) &&
                    (vertLoc < visBoundsBottom) && (vertLoc > visBoundsTop))
                {
                    horizLoc -= spriteWorldP->backRect.right * (spriteWorldP->oldVisScrollRect.left / spriteWorldP->backRect.right);
                    vertLoc -= spriteWorldP->backRect.bottom * (spriteWorldP->oldVisScrollRect.top / spriteWorldP->backRect.bottom);

                    if (horizLoc >=  workFrameP->frameRect.right)
                        horizLoc -= workFrameP->frameRect.right;
                    else if (horizLoc < workFrameP->frameRect.left)
                        horizLoc += workFrameP->frameRect.right;

                    if (vertLoc >= workFrameP->frameRect.bottom)
                        vertLoc -= workFrameP->frameRect.bottom;
                    else if (vertLoc < workFrameP->frameRect.top)
                        vertLoc += workFrameP->frameRect.bottom;

                    SET_DEPTH_PIXEL(workFrameP, horizLoc, vertLoc,
                        GET_DEPTH_PIXEL(backFrameP, horizLoc, vertLoc))
                }
            }
        }
    )
}
#endif

// FUNCTION: EVNOVA 0x0047bdd0
// MAC: _DrawParticlesOffscreen i386 0x000c590a ppc 0x000d1b24
SW_FUNC void DrawParticlesOffscreen(SpriteWorldPtr spriteWorldP)
{
    Particle *particlePtr;
    FramePtr workFrameP = spriteWorldP->workFrameP;
    int visBoundsLeft, visBoundsRight, visBoundsTop, visBoundsBottom;
    int horizLoc, vertLoc;
    int32_t index, count = gLastElementInUse;

    SW_ASSERT(spriteWorldP != NULL, 299);
    SW_ASSERT(workFrameP != NULL && workFrameP->isFrameLocked, 300);
    SW_ASSERT(workFrameP->frameDepth >= 8, 301);
    SW_ASSERT(gParticlesInitialized == true, 302);

    visBoundsLeft = workFrameP->frameRect.left;
    visBoundsRight = workFrameP->frameRect.right;
    visBoundsTop = workFrameP->frameRect.top;
    visBoundsBottom = workFrameP->frameRect.bottom;

    START_32_BIT_MODE

    FOREACH_DEPTH_DO
    (
        spriteWorldP->pixelDepth,
        for (index = 0, particlePtr = gParticleArray; index <= count; index++, particlePtr++) {
            if (particlePtr->lifeRemaining > 1) {
                horizLoc = SW_FIX2INT(particlePtr->horizLoc) - scrollOffsetHoriz;
                vertLoc = SW_FIX2INT(particlePtr->vertLoc) - scrollOffsetVert;

                if ((horizLoc < visBoundsRight) && (horizLoc > visBoundsLeft) &&
                (vertLoc < visBoundsBottom) && (vertLoc > visBoundsTop))
                {
                    if (particlePtr->shade != kFullShade) {
                        if (particlePtr->lifeRemaining > kFullShade)
                            SET_DEPTH_PIXEL(workFrameP, horizLoc, vertLoc,
                                particlePtr->color)
                        else
                            SET_TRANS_PIXEL(workFrameP, horizLoc, vertLoc,
                                particlePtr->color, particlePtr->lifeRemaining)
                    } else {
                        if (particlePtr->lifeRemaining > particlePtr->shade)
                            SET_TRANS_PIXEL(workFrameP, horizLoc, vertLoc,
                                particlePtr->color, particlePtr->shade)
                        else
                            SET_TRANS_PIXEL(workFrameP, horizLoc, vertLoc,
                                particlePtr->color, particlePtr->lifeRemaining)
                    }
                }
            }
        }
    )

    END_32_BIT_MODE
}

#if TARGET_OS_MAC
// MAC: _DrawParticlesScrollingOffscreen i386 0x000c5cf9 ppc 0x000d1f34
SW_FUNC void DrawParticlesScrollingOffscreen(SpriteWorldPtr spriteWorldP)
{
    Particle *particlePtr;
    FramePtr workFrameP = spriteWorldP->workFrameP;
    int visBoundsLeft, visBoundsRight, visBoundsTop, visBoundsBottom;
    int horizLoc, vertLoc;
    int32_t index, count = gLastElementInUse;

    SW_ASSERT(spriteWorldP != NULL, 372);
    SW_ASSERT(workFrameP != NULL && workFrameP->isFrameLocked, 373);
    SW_ASSERT(workFrameP->frameDepth >= 8, 374);
    SW_ASSERT(gParticlesInitialized == true, 375);

    visBoundsLeft = spriteWorldP->visScrollRect.left;
    visBoundsRight = spriteWorldP->visScrollRect.right;
    visBoundsTop = spriteWorldP->visScrollRect.top;
    visBoundsBottom = spriteWorldP->visScrollRect.bottom;
    FOREACH_DEPTH_DO
    (
        spriteWorldP->pixelDepth,
        for (index = 0, particlePtr = gParticleArray; index <= count; index++, particlePtr++) {
            if (particlePtr->lifeRemaining > 1) {
                horizLoc = SW_FIX2INT(particlePtr->horizLoc);
                vertLoc = SW_FIX2INT(particlePtr->vertLoc);

                if ((horizLoc < visBoundsRight) && (horizLoc > visBoundsLeft) &&
                    (vertLoc < visBoundsBottom) && (vertLoc > visBoundsTop))
                {
                    horizLoc -= spriteWorldP->horizScrollRectOffset;
                    vertLoc -= spriteWorldP->vertScrollRectOffset;

                    if (horizLoc >=  workFrameP->frameRect.right)
                        horizLoc -= workFrameP->frameRect.right;
                    else if (horizLoc < workFrameP->frameRect.left)
                        horizLoc += workFrameP->frameRect.right;

                    if (vertLoc >= workFrameP->frameRect.bottom)
                        vertLoc -= workFrameP->frameRect.bottom;
                    else if (vertLoc < workFrameP->frameRect.top)
                        vertLoc += workFrameP->frameRect.bottom;

                    SET_DEPTH_PIXEL(workFrameP, horizLoc, vertLoc, particlePtr->color );
                }
            }
        }
    )
}
#endif

// FUNCTION: EVNOVA 0x0047c3a0
// MAC: _UpdateParticlesInWindow i386 0x000c61fb ppc 0x000d24b4
#if NOVA_VER > 10010
SW_FUNC void UpdateParticlesInWindow(SpriteWorldPtr spriteWorldP)
{
    Particle *particlePtr;
    FramePtr windowFrameP = spriteWorldP->windowFrameP;
    int32_t count = gLastElementInUse;
    int horizLoc, vertLoc;
    int32_t index;

    SW_ASSERT(windowFrameP != NULL && windowFrameP->isFrameLocked, 440);
    SW_ASSERT(windowFrameP->frameDepth >= 8, 441);
    SW_ASSERT(gParticlesInitialized == true, 442);

    FOREACH_DEPTH_DO
    (
        spriteWorldP->pixelDepth,
        for (index = 0, particlePtr = gParticleArray; index <= count; index++, particlePtr++) {
            if (particlePtr->lifeRemaining > 0) {
                horizLoc = SW_FIX2INT(particlePtr->horizLoc) - scrollOffsetHoriz;
                vertLoc = SW_FIX2INT(particlePtr->vertLoc) - scrollOffsetVert;

                particlePtr->drawnHorizLoc = horizLoc;
                particlePtr->drawnVertLoc = vertLoc;
            }
        }
    )

    MoveParticles();
}

// MAC: _UpdateParticlesInScrollingWindow i386 0x000c63ba ppc 0x000d26b4
SW_FUNC void UpdateParticlesInScrollingWindow(SpriteWorldPtr spriteWorldP)
{
    SW_ASSERT(gParticlesInitialized == true, 522);
    MoveParticles();
}
#else
SW_FUNC void UpdateParticlesInWindow(SpriteWorldPtr spriteWorldP)
{
    Particle *particlePtr;
    FramePtr workFrameP = spriteWorldP->workFrameP,
             windowFrameP = spriteWorldP->windowFrameP;
    int32_t count = gLastElementInUse;
    int visBoundsLeft, visBoundsRight, visBoundsTop, visBoundsBottom;
    int horizLoc, vertLoc;
    int32_t index;
    Boolean noDirectBlit;

    SW_ASSERT(spriteWorldP != NULL, 439);
    SW_ASSERT(windowFrameP != NULL && windowFrameP->isFrameLocked, 440);
    SW_ASSERT(windowFrameP->frameDepth >= 8, 441);
    SW_ASSERT(gParticlesInitialized == true, 442);

    noDirectBlit = !spriteWorldP->fastBlit;

    visBoundsLeft = windowFrameP->frameRect.left;
    visBoundsRight = windowFrameP->frameRect.right;
    visBoundsTop = windowFrameP->frameRect.top;
    visBoundsBottom = windowFrameP->frameRect.bottom;

    START_32_BIT_MODE

    FOREACH_DEPTH_DO
    (
        spriteWorldP->pixelDepth,
        for (index = 0, particlePtr = gParticleArray; index <= count; index++, particlePtr++) {
            if (particlePtr->lifeRemaining > 0) {
                horizLoc = particlePtr->drawnHorizLoc;
                vertLoc = particlePtr->drawnVertLoc;

                if ((horizLoc < visBoundsRight) && (horizLoc > visBoundsLeft) &&
                    (vertLoc < visBoundsBottom) && (vertLoc > visBoundsTop)&&!noDirectBlit)
                {
                    SET_DEPTH_PIXEL(windowFrameP, horizLoc, vertLoc,
                        GET_DEPTH_PIXEL(workFrameP, horizLoc, vertLoc))
                }

                horizLoc = SW_FIX2INT(particlePtr->horizLoc) - scrollOffsetHoriz;
                vertLoc = SW_FIX2INT(particlePtr->vertLoc) - scrollOffsetVert;

                particlePtr->drawnHorizLoc = horizLoc;
                particlePtr->drawnVertLoc = vertLoc;

                if ((horizLoc < visBoundsRight) && (horizLoc > visBoundsLeft) &&
                    (vertLoc < visBoundsBottom) && (vertLoc > visBoundsTop)&&!noDirectBlit)
                {
                    SET_DEPTH_PIXEL(windowFrameP, horizLoc, vertLoc,
                        GET_DEPTH_PIXEL(workFrameP, horizLoc, vertLoc))
                }
            }
        }
    )

    END_32_BIT_MODE

    MoveParticles();
}
#endif

// FUNCTION: EVNOVA 0x0047c800
// MAC: _MoveParticles i386 0x000c60c5 ppc 0x000d2304
SW_FUNC void MoveParticles(void)
{
    Particle *particlePtr;
    int32_t index, count = gLastElementInUse;

    if (gParticlesInitialized == false)
        return;

    for (index = 0, particlePtr = gParticleArray; index <= count; index++, particlePtr++) {
        SW_ASSERT(index < gNumArrayElements, 545);
        if (particlePtr->lifeRemaining > 0) {
            particlePtr->lifeRemaining--;
            if (particlePtr->lifeRemaining == 0) {
                gNumberOfParticlesActive--;
                if (index < gLowestUnusedElement)
                    gLowestUnusedElement = index;
            } else {
                particlePtr->oldHorizLoc = particlePtr->horizLoc;
                particlePtr->oldVertLoc = particlePtr->vertLoc;
                particlePtr->horizLoc += particlePtr->horizSpeed;
                particlePtr->vertLoc += particlePtr->vertSpeed;
                particlePtr->vertSpeed += gGravity;
            }
        }
    }

    if (gNumberOfParticlesActive <= 0) {
        gLastElementInUse = 0;
    } else {
        while (gParticleArray[gLastElementInUse].lifeRemaining == 0 && gLastElementInUse > 0)
            gLastElementInUse--;
    }
}
#endif

EXTERN_C_END
