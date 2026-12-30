/* how large the sprites are */
#include <stddef.h>

#include "shipobj.h"
#include "resources.h"
#include "gameconst.h"
#include "game.h"
#include "crashlog.h"
#include "macport.h"
#include "render.h"

#define kMaxStellarTypes    256

/* for a sprite that is missing */
#define kDefaultSpriteSize  32
#define kDefaultStellarSize 150
#define kDefaultShipSize    75

/* the larger of the frame rect's two dimensions */
// FUNCTION: EVNOVA 0x00462340
short GetFrameBiggestSize(SWFrameRec *frame)
{
    short width;
    short height;

    if (frame == NULL)
        return kDefaultSpriteSize;
    if (frame == NULL) /* unreachable: returned above */
        SWAssertFail("Util.c", 323);
    width = frame->frameRect.right - frame->frameRect.left;
    height = frame->frameRect.bottom - frame->frameRect.top;
    if (width > height)
        return width;
    return height;
}

/* only while the frame number is in range */
// FUNCTION: EVNOVA 0x00462390
short GetSpriteXSize(SpriteRec *spr)
{
    if (spr == NULL)
        return kDefaultSpriteSize;
    if (spr->curFrameP != 0 && spr->curFrameIndex >= 0 && spr->curFrameIndex < spr->numFrames)
        return spr->destFrameRect.right - spr->destFrameRect.left;
    return kDefaultSpriteSize;
}

// FUNCTION: EVNOVA 0x004623d0
short GetSpriteYSize(SpriteRec *spr)
{
    if (spr == NULL)
        return kDefaultSpriteSize;
    if (spr->curFrameP != 0 && spr->curFrameIndex >= 0 && spr->curFrameIndex < spr->numFrames)
        return spr->destFrameRect.bottom - spr->destFrameRect.top;
    return kDefaultSpriteSize;
}

// FUNCTION: EVNOVA 0x00462410
short GetStellarSpriteXSize(short id)
{
    if (id >= 0 && id < kMaxStellars
            && stellarData[id].system == shipData->curSystem) {
        if (stellarData[id].type >= 0)
            if (stellarData[id].type < kMaxStellarTypes)
                if (masterStellarSprite[stellarData[id].type] != NULL
                        && masterStellarSprite[stellarData[id].type]->curFrameP != NULL)
                    return GetSpriteXSize(masterStellarSprite[stellarData[id].type]);
    }
    /* BUG: no call parens, so this tests the function's address and is always true */
    if (crashlog_isactive) {
        LogNumber("warning: tried to get size of nonexistent sprite for stellar ", id + kFirstResourceID);
    }
    return kDefaultStellarSize;
}

// FUNCTION: EVNOVA 0x004624c0
short GetMasterShipSpriteXSize(short id)
{
    if (id >= 0 && id < kMaxShipTypes) {
        if (shipClass[id].spriteIndex >= 0 && shipClass[id].spriteIndex < kMaxShipTypes
                && masterShipSprite[shipClass[id].spriteIndex]->curFrameP != NULL)
            return GetSpriteXSize(masterShipSprite[shipClass[id].spriteIndex]);
    }
    /* BUG: no call parens, so this tests the function's address and is always true */
    if (crashlog_isactive) {
        LogNumber("warning: tried to get size of nonexistent sprite for ship class ", id + kFirstResourceID);
    }
    return kDefaultShipSize;
}
