// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* the main screen's buttons: follows the mouse */
#include "render.h"
#include "game.h"

#define kHiliteStep 4

// FUNCTION: EVNOVA 0x0048c210
// MAC: _MainScreenRolloverIdle i386 0x00016462 ppc 0x0001a1f0
void MainScreenRolloverIdle(void)
{
    short i;
    short newIndex;
    short oldIndex;
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    Point pt;
    RLEPoint mouse;
#else
    Point mouse;
#endif

    oldIndex = rolloverIndex;
    if (!inBackground) {
        if (slideIndex[0] < slideFrameCount[0] || slideIndex[1] < slideFrameCount[1]
            || slideIndex[2] < slideFrameCount[2]) {
            if (menuRolloverSprite != NULL)
                newIndex = menuRolloverSprite->numFrames - 1;
            else
                newIndex = 0;
            rolloverAlpha = 0;
        } else if (TickCount() > lastRolloverAnimTime) {
            if (menuRolloverSprite != NULL)
                newIndex = menuRolloverSprite->numFrames - 1;
            else
                newIndex = 0;
            lastRolloverAnimTime = TickCount();
#if !TARGET_OS_MAC && NOVA_VER <= 10006
            GetGlobalMouse(&pt);
            mouse.h = pt.h;
            mouse.v = pt.v;
#else
            GetGlobalMouse(&mouse);
#endif
            for (i = 0; i < kMainButtons; i++) {
                if (menuButtonSprite[i] != NULL && SWRLECollisionWithPoint(menuButtonSprite[i], &mouse)) {
                    newIndex = i;
                    break;
                }
            }
            if (newIndex != rolloverIndex) {
                if (rolloverAlpha > 0 && gSpriteWorld->pixelDepth == kDepth16)
                    rolloverAlpha -= kHiliteStep;
                else
                    rolloverIndex = newIndex;
            } else if (rolloverAlpha < kHiliteFull) {
                rolloverAlpha += kHiliteStep;
            }
            if (rolloverAlpha < 0)
                rolloverAlpha = 0;
            if (rolloverAlpha > kHiliteFull)
                rolloverAlpha = kHiliteFull;
        }
    } else {
        if (menuRolloverSprite != NULL)
            rolloverIndex = menuRolloverSprite->numFrames - 1;
        else
            rolloverIndex = 0;
        rolloverAlpha = kHiliteFull;
    }
}
