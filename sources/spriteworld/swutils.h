/* what the files of SpriteWorld's Utils folder share */
#ifndef __SWUTILS__
#define __SWUTILS__
#undef kSWSourceDir
#define kSWSourceDir "/Users/jerome/Ambrosia/ev_nova1.1.0/sources/3rdparty/ev_nova/__obsolete__/Libraries/SpriteWorld 2.3.1/SpriteWorld Files/Utils/"

#define ABS(x) (((x) < 0) ? (-(x)) : (x))

/* the blends of BlitLinkerError.c, declared otherwise than it defines them */
extern char Trans8Bit(unsigned long src, unsigned long dst, long alpha);
extern unsigned short Trans16Bit(unsigned long src, unsigned long dst, long alpha);

#endif
