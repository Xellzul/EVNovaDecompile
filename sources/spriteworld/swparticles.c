/* particles: single pixels that fly and fade */
#include <stddef.h>

#include "gametypes.h"
#include "game.h"
#include "burger.h"
#include "macport.h"
#include "spriteworld.h"

#define SW_FILE "SWParticles.c"

#define kFullShade 32 /* of a blend; a particle fades over its last 32 ticks */

static ParticlePtr gParticleArray = NULL;
static int32_t gLowestUnusedElement;
static int32_t gLastElementInUse;
static int32_t gNumberOfParticlesActive;
static int32_t gGravity;
static uint32_t gNumArrayElements;
static Boolean gParticlesInitialized = false;
static int scrollOffsetHoriz;
static int scrollOffsetVert;

// FUNCTION: EVNOVA 0x0047b7d0
void RestoreControlStrip(void)
{
}

// FUNCTION: EVNOVA 0x0047b7e0
OSErr InitParticles(int32_t maxNumParticles, int32_t gravity)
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
void ClearParticles(Boolean active)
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
void SetParticleScrollOffset(int h, int v)
{
    scrollOffsetHoriz = h;
    scrollOffsetVert = v;
}

// FUNCTION: EVNOVA 0x0047b960
void NewParticle(int32_t color, int32_t horizLoc, int32_t vertLoc, int32_t horizSpeed,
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
void EraseParticlesOffscreen(SpriteWorldPtr spriteWorldP)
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

}

#define SET_TRANS_PIXEL(frame, x, y, c, level)                                  \
    if (DEPTH == 8)                                                             \
        *SW_PIXELPTR8(frame, x, y) = Trans8Bit(c, *SW_PIXELPTR8(frame, x, y), level); \
    else if (DEPTH == 16)                                                       \
        *SW_PIXELPTR16(frame, x, y) = Trans16Bit(c, *SW_PIXELPTR16(frame, x, y), level); \
    else                                                                        \
        *SW_PIXELPTR32(frame, x, y) = c;

// FUNCTION: EVNOVA 0x0047bdd0
void DrawParticlesOffscreen(SpriteWorldPtr spriteWorldP)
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

}

// FUNCTION: EVNOVA 0x0047c3a0
void UpdateParticlesInWindow(SpriteWorldPtr spriteWorldP)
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

    MoveParticles();
}

// FUNCTION: EVNOVA 0x0047c800
void MoveParticles(void)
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
