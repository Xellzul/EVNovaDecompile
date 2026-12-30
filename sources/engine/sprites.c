// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* how large the sprites are */
#if NOVA_VER <= 10009
#define SW_LINEWIN(n) ((n) - 2)
#endif
#include <stddef.h>

#include "shipobj.h"
#include "resources.h"
#include "gameconst.h"
#include "game.h"
#include "crashlog.h"
#include "macport.h"

EXTERN_C_BEGIN

#define kMaxStellarTypes    256

/* for a sprite that is missing */
#define kDefaultSpriteSize  32
#define kDefaultStellarSize 150
#define kDefaultShipSize    75

/* the larger of the frame rect's two dimensions */
// FUNCTION: EVNOVA 0x00462340
// MAC: _GetFrameBiggestSize i386 0x000026a3 ppc 0x000030b8
short GetFrameBiggestSize(SWFrameRec *frame)
{
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    int width;
    int height;

    if (frame != NULL) {
        width = frame->frameRect.right - frame->frameRect.left;
        height = frame->frameRect.bottom - frame->frameRect.top;
        if (width > height)
            return width;
        return height;
    }
    return kDefaultSpriteSize;
#else
    short width;
    short height;

    if (frame == NULL)
        return kDefaultSpriteSize;
    if (frame == NULL) /* unreachable: returned above */
        SWAssertFail("Util.c", SW_LINE(323));
    width = frame->frameRect.right - frame->frameRect.left;
    height = frame->frameRect.bottom - frame->frameRect.top;
    if (width > height)
        return width;
    return height;
#endif
}

/* only while the frame number is in range */
// FUNCTION: EVNOVA 0x00462390
// MAC: _GetSpriteXSize i386 0x000026d4 ppc 0x000030f8
#if !TARGET_OS_MAC && NOVA_VER <= 10006
int GetSpriteXSize(const SpriteRec *spr)
{
    if (spr != NULL && spr->curFrameP != NULL
            && spr->curFrameIndex >= 0 && spr->curFrameIndex < spr->numFrames)
        return spr->destFrameRect.right - spr->destFrameRect.left;
    return kDefaultSpriteSize;
}
#else
short GetSpriteXSize(SpriteRec *spr)
{
    if (spr == NULL)
        return kDefaultSpriteSize;
    if (spr->curFrameP != 0 && spr->curFrameIndex >= 0 && spr->curFrameIndex < spr->numFrames)
        return spr->destFrameRect.right - spr->destFrameRect.left;
    return kDefaultSpriteSize;
}
#endif

// FUNCTION: EVNOVA 0x004623d0
// MAC: _GetSpriteYSize i386 0x00002703 ppc 0x00003140
#if !TARGET_OS_MAC && NOVA_VER <= 10006
int GetSpriteYSize(const SpriteRec *spr)
{
    if (spr != NULL && spr->curFrameP != NULL
            && spr->curFrameIndex >= 0 && spr->curFrameIndex < spr->numFrames)
        return spr->destFrameRect.bottom - spr->destFrameRect.top;
    return kDefaultSpriteSize;
}
#else
short GetSpriteYSize(SpriteRec *spr)
{
    if (spr == NULL)
        return kDefaultSpriteSize;
    if (spr->curFrameP != 0 && spr->curFrameIndex >= 0 && spr->curFrameIndex < spr->numFrames)
        return spr->destFrameRect.bottom - spr->destFrameRect.top;
    return kDefaultSpriteSize;
}
#endif

// FUNCTION: EVNOVA 0x00462410
// MAC: _GetStellarSpriteXSize i386 0x0000ac91 ppc 0x0000d4c0
#if !TARGET_OS_MAC && NOVA_VER <= 10006
int GetStellarSpriteXSize(int id)
{
    int type;
    SpriteRec *spr;
    SpobRecord *stellar;

    if ((unsigned int)id < kMaxStellars) {
        stellar = &stellarData[id];
        if (stellar->system == shipData->curSystem) {
            type = stellar->type;
            if ((unsigned int)type < kMaxStellarTypes) {
                spr = masterStellarSprite[type];
                if (spr != NULL && spr->curFrameP != NULL)
                    return GetSpriteXSize(spr);
            }
        }
    }
    if (crashlog_isactive()) {
        LogNumber("warning: tried to get size of nonexistent sprite for stellar ", id + kFirstResourceID);
    }
    return kDefaultStellarSize;
}
#else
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
#endif

// FUNCTION: EVNOVA 0x004624c0
// MAC: _GetMasterShipSpriteXSize i386 0x0000ad38 ppc 0x0000d5b8
#if !TARGET_OS_MAC && NOVA_VER <= 10006
int GetMasterShipSpriteXSize(int id)
{
    int sprite;
    SpriteRec *spr;
    ShipRec *ship;

    if ((unsigned int)id < kMaxShipTypes) {
        ship = &shipClass[id];
        sprite = ship->spriteIndex;
        if ((unsigned int)sprite < kMaxShipTypes) {
            spr = masterShipSprite[sprite];
            if (spr->curFrameP != NULL)
                return GetSpriteXSize(spr);
        }
    }
    if (crashlog_isactive()) {
        LogNumber("warning: tried to get size of nonexistent sprite for ship class ", id + kFirstResourceID);
    }
    return kDefaultShipSize;
}
#else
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
#endif

EXTERN_C_END
