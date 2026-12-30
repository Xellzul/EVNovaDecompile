// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* the main screen's animation: one step */
#include <stddef.h>

#include "macport.h"
#include "gametypes.h"
#include "render.h"
#include "game.h"
#include "shipobj.h"

// FUNCTION: EVNOVA 0x0048c3c0
// MAC: _MainScreenAnimDraw i386 0x00016146 ppc 0x00019eb4
void MainScreenAnimDraw(void)
{
    Rect rect;
    short i;

    SetGWorldContainer(&loadPort);
    if (logoPort.world != NULL) {
        rect.left = logoPort.bounds.left;
        rect.top = logoPort.bounds.top + logoFrameSize.height * logoIndex;
        rect.bottom = rect.top + logoFrameSize.height;
        rect.right = rect.left + logoFrameSize.width;

        logoDestRect.right = (rect.right - rect.left) + logoDestRect.left;
        logoDestRect.bottom = (rect.bottom - rect.top) + logoDestRect.top;

        ForeColor(blackColor);
        CopyBits(GWorldContainerBits(&logoPort), GWorldContainerBits(&loadPort),
                 &rect, &logoDestRect, srcCopy, NULL);
    }

    for (i = 0; i < kMainSlides; i++) {
        if (slidePort[i].world != NULL) {
            if (slideIndex[i] >= 0 && slideIndex[i] < slideFrameCount[i]) {
                rect.left = slidePort[i].bounds.left;
                rect.top = slidePort[i].bounds.top + slideFrameSize[i].height * slideIndex[i];
                rect.bottom = rect.top + slideFrameSize[i].height;
                rect.right = rect.left + slideFrameSize[i].width;

                slideDestRect[i].right = slideDestRect[i].left + (rect.right - rect.left);
                slideDestRect[i].bottom = slideDestRect[i].top + (rect.bottom - rect.top);

                ForeColor(blackColor);
                CopyBits(
#if !TARGET_OS_MAC && NOVA_VER <= 10006
                         GWorldContainerBits(&slidePort[i]),
#else
                         GetPortBitMapForCopyBits(slidePort[i].world),
#endif
                         GWorldContainerBits(&loadPort),
                         &rect, &slideDestRect[i], srcCopy, NULL);
            }
        }
    }
}
