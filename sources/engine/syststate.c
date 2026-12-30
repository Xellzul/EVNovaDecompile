// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* the status bar: set up, and its state in this frame */
#include <stddef.h>

#include "macport.h"
#include "shipobj.h"
#include "resources.h"
#include "player.h"
#include "render.h"
#include "gameutil.h"

EXTERN_C_BEGIN

// FUNCTION: EVNOVA 0x0045cfc0
// MAC: _InitStatus i386 0x00049470 ppc 0x00051e08
void InitStatus(void)
{
    statusBrightColor = &statusColor[kBrightTextColor];
    statusDimColor = &statusColor[kDimTextColor];
    radarStatusColor[1] = &statusColor[kBrightRadarColor];
    radarStatusColor[0] = &statusColor[kDimRadarColor];
    shieldStatusColor = &statusColor[kShieldColor];
    armorStatusColor = &statusColor[kArmorColor];
    fuelStatusColor[0] = &statusColor[kFuelFullColor];
    fuelStatusColor[1] = &statusColor[kFuelPartialColor];
    lastRadarUpdateTime = 0;
    radarCount = 0;
}

// FUNCTION: EVNOVA 0x0045d030
// MAC: _HandleStatus i386 0x000494d7 ppc 0x00051eb0
void HandleStatus(void)
{
#if NOVA_VER <= 10001
    if (Rand(100) + 1 <= systemData[shipData->curSystem].interference - ShipAntiInterference())
#else
    short chance;

    chance = systemData[shipData->curSystem].interference - ShipAntiInterference();
    if (chance > 100)
        chance = 100;
    if (chance < 0)
        chance = 0;
    if (Rand(100) + 1 <= chance)
#endif
        interferenceThisFrame = 1;
    else
        interferenceThisFrame = 0;
}

#if NOVA_VER > 10010
/* unused */
// MAC: _BlitStatusArea i386 0x00049550 ppc 0x00051f4c
void BlitStatusArea(void)
{
    Rect box;
    PixMapHandle srcPix;
    PixMapHandle dstPix;
    int32_t srcRowBytes;
    int32_t dstRowBytes;
    char *src;
    char *srcBase;
    int32_t width;
    int32_t height;
    int32_t top;
    short left;
    FramePtr frame;

    if (useLegacyRenderingPipeline) {
        SWSetPortToWindow(gSpriteWorld);
        box = *GetCWindowPortRect(gWind);
        box.left = box.right - kStatusBarWidth;
        ForeColor(blackColor);
        if (gSpriteWorld->fastBlit) {
            srcPix = GetPortPixMap(loadPort.world);
            dstPix = GetCWindowPixMap(gWind);
            srcRowBytes = GetPixRowBytes(srcPix);
            dstRowBytes = GetPixRowBytes(dstPix);
            srcBase = (*srcPix)->baseAddr;
            top = box.top;
            left = box.left;
            height = box.bottom - top;
            frame = gSpriteWorld->windowFrameP;
            if (frame->frameDepth == 16) {
                src = srcBase + left * 2;
                width = (box.right - left) * 2;
            } else {
                src = srcBase + left;
                width = box.right - left;
            }
            BlitPixieRect((unsigned char *)src,
                          (unsigned char *)SW_PIXELPTR(frame, left, top),
                          srcRowBytes, dstRowBytes, width, height);
        } else {
            CopyBits(GetPortBitMapForCopyBits(loadPort.world),
                     GetPortBitMapForCopyBits(GetCWindowGrafPort(gWind)),
                     &box, &box, srcCopy, NULL);
        }
    }
}
#endif

EXTERN_C_END
