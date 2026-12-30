/* GWorlds made from pictures and icons */
#ifndef SPRITEWORLDUTILS_H
#define SPRITEWORLDUTILS_H
#include "spriteworld.h"

extern OSErr SWCreateGWorldFromPictResource(SpriteWorldPtr destSpriteWorld,
                                    GWorldPtr *pictGWorldP, short pictResID);
extern OSErr SWCreateGWorldFromPict(SpriteWorldPtr destSpriteWorld,
                                    GWorldPtr *pictGWorld,
                                    PicHandle pictH);
extern OSErr SWCreateGWorldFromCIconMask(SpriteWorldPtr destSpriteWorld,
                                    GWorldPtr *maskGWorldP,
                                    CIconHandle cIconH);
extern OSErr SWCreatePixelMaskFromGWorld(GWorldPtr pictureGWorld,
                                    GWorldPtr maskGWorld, Rect *rectP);

#endif
