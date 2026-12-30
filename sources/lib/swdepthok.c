// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
#include "macport.h"
#include "burger.h"
#include "shipobj.h"
#include "spriteworld.h"

// FUNCTION: EVNOVA 0x00478f10
// MAC: _sw_depth_ok i386 0x000b7f97 ppc 0x000c3b44
#if TARGET_OS_MAC
Boolean sw_depth_ok(SpriteWorldPtr spriteWorldP)
{
    if (useLegacyRenderingPipeline && spriteWorldP->mainSWGDH != NULL) {
        PixMapHandle basePixMap = (**spriteWorldP->mainSWGDH).gdPMap;
        Rect deviceRect;

        if ((**basePixMap).pixelSize != spriteWorldP->pixelDepth)
            return false;
        deviceRect = (**basePixMap).bounds;
        if (deviceRect.right - deviceRect.left !=
                mainDeviceInitBounds.right - mainDeviceInitBounds.left ||
            deviceRect.bottom - deviceRect.top !=
                mainDeviceInitBounds.bottom - mainDeviceInitBounds.top)
            return false;
    }
    return true;
}
#else
Boolean sw_depth_ok(SpriteWorldPtr spriteWorldP)
{
    return true;
}
#endif
