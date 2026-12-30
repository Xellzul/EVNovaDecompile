/* particles: single pixels that fly and fade */
#pragma optimization_level 4 /* gcc obeys it: this file is compiled with -O4 */
#define SW_FILE "SWParticles.c"
#include "spriteworld.h"
#include "swutils.h"
#include "game.h"

#define kFullShade 32 /* of a blend; a particle fades over its last 32 ticks */

static ParticlePtr gParticleArray = NULL;
static long gLowestUnusedElement;
static long gLastElementInUse;
static long gNumberOfParticlesActive;
static long gGravity;
static unsigned long gNumArrayElements;
static Boolean gParticlesInitialized = false;
static int scrollOffsetHoriz;
static int scrollOffsetVert;

// i386 0x000c4f83 ppc 0x000d11c0
OSErr InitParticles(long maxNumParticles, long gravity)
{
    OSErr err = noErr;

    gNumArrayElements = maxNumParticles;
    gGravity = gravity;
    gParticleArray = (ParticlePtr)NewPtr(sizeof(Particle) * gNumArrayElements);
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

// i386 0x000c4e80 ppc 0x000d1030
void DisposeParticles(void)
{
    if (gParticleArray != NULL) {
        DisposePtr((Ptr)gParticleArray);
        gParticleArray = NULL;
        gLowestUnusedElement = 0;
        gLastElementInUse = 0;
        gNumberOfParticlesActive = 0;
    }
    gParticlesInitialized = false;
}

// i386 0x000c4ec8 ppc 0x000d10a4
void ClearParticles(Boolean active)
{
    long curParticle;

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

// i386 0x000c5008 ppc 0x000d129c
void SetParticleScrollOffset(int h, int v)
{
    scrollOffsetHoriz = h;
    scrollOffsetVert = v;
}

// i386 0x000c501d ppc 0x000d12b0
void NewParticle(long color, long horizLoc, long vertLoc, long horizSpeed,
                 long vertSpeed, short shade, short lifeRemaining)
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

// i386 0x000c511b ppc 0x000d13c8
void EraseParticlesOffscreen(SpriteWorldPtr spriteWorldP)
{
    Particle *particlePtr;
    FramePtr workFrameP = spriteWorldP->workFrameP,
             backFrameP = spriteWorldP->backFrameP;
    int visBoundsLeft, visBoundsRight, visBoundsTop, visBoundsBottom;
    int horizLoc, vertLoc;
    long index, count = gLastElementInUse;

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

// i386 0x000c5403 ppc 0x000d16b4
void EraseParticlesScrollingOffscreen(SpriteWorldPtr spriteWorldP)
{
    Particle *particlePtr;
    FramePtr workFrameP = spriteWorldP->workFrameP,
                backFrameP = spriteWorldP->backFrameP;
    int visBoundsLeft, visBoundsRight, visBoundsTop, visBoundsBottom;
    int horizLoc, vertLoc;
    long index, count = gLastElementInUse;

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

// i386 0x000c590a ppc 0x000d1b24
void DrawParticlesOffscreen(SpriteWorldPtr spriteWorldP)
{
    Particle *particlePtr;
    FramePtr workFrameP = spriteWorldP->workFrameP;
    int visBoundsLeft, visBoundsRight, visBoundsTop, visBoundsBottom;
    int horizLoc, vertLoc;
    long index, count = gLastElementInUse;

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

// i386 0x000c5cf9 ppc 0x000d1f34
void DrawParticlesScrollingOffscreen(SpriteWorldPtr spriteWorldP)
{
    Particle *particlePtr;
    FramePtr workFrameP = spriteWorldP->workFrameP;
    int visBoundsLeft, visBoundsRight, visBoundsTop, visBoundsBottom;
    int horizLoc, vertLoc;
    long index, count = gLastElementInUse;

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

// i386 0x000c61fb ppc 0x000d24b4
void UpdateParticlesInWindow(SpriteWorldPtr spriteWorldP)
{
    Particle *particlePtr;
    FramePtr windowFrameP = spriteWorldP->windowFrameP;
    long count = gLastElementInUse;
    int horizLoc, vertLoc;
    long index;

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

// i386 0x000c63ba ppc 0x000d26b4
void UpdateParticlesInScrollingWindow(SpriteWorldPtr spriteWorldP)
{
    SW_ASSERT(gParticlesInitialized == true, 522);
    MoveParticles();
}

// i386 0x000c60c5 ppc 0x000d2304
void MoveParticles(void)
{
    Particle *particlePtr;
    long index, count = gLastElementInUse;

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
