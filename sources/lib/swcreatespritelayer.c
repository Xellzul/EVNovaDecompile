// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
#include "macport.h"
#include "shipobj.h"
#include "burger.h"
#include "spriteworld.h"

// FUNCTION: EVNOVA 0x004770d0
// MAC: _SWCreateSpriteLayer i386 0x000ac560 ppc 0x000b7640
SW_FUNC OSErr SWCreateSpriteLayer(SpriteLayerPtr *spriteLayerP)
{
    OSErr err;
    SpriteLayerPtr tempSpriteLayerP;

    err = noErr;
    *spriteLayerP = NULL;

    tempSpriteLayerP = (SpriteLayerPtr)AllocAPointerClear(sizeof(SpriteLayerRec));

    if (tempSpriteLayerP != NULL) {
        tempSpriteLayerP->tileLayer = 10;
        tempSpriteLayerP->isPaused = false;
        tempSpriteLayerP->layerIsNonScrolling = false;
        tempSpriteLayerP->headSpriteP = NULL;
        tempSpriteLayerP->layerCallBack = 0;

        *spriteLayerP = tempSpriteLayerP;
    } else {
#if TARGET_OS_MAC
        err = MemError();
#else
        err = memFullErr;
#endif
    }

    SWSetStickyIfError(err);
    return err;
}

// FUNCTION: EVNOVA 0x00477120
// MAC: _SWDisposeSpriteLayer i386 0x000ac5ba ppc 0x000b76c0
SW_FUNC void SWDisposeSpriteLayer(SpriteLayerPtr *spriteLayerPP)
{
    SpriteLayerPtr spriteLayerP = *spriteLayerPP;

    if (spriteLayerP != NULL) {
        DeallocAPointer(spriteLayerP);
        *spriteLayerPP = NULL;
    }
}
