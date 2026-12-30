#include "macport.h"
#include "shipobj.h"
#include "burger.h"
#include "spriteworld.h"

// FUNCTION: EVNOVA 0x004770d0
OSErr SWCreateSpriteLayer(SpriteLayerPtr *spriteLayerP)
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
        err = memFullErr;
    }

    SWSetStickyIfError(err);
    return err;
}

// FUNCTION: EVNOVA 0x00477120
void SWDisposeSpriteLayer(SpriteLayerPtr *spriteLayerPP)
{
    SpriteLayerPtr spriteLayerP = *spriteLayerPP;

    if (spriteLayerP != NULL) {
        DeallocAPointer(spriteLayerP);
        *spriteLayerPP = NULL;
    }
}
