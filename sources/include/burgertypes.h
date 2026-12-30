/* BurgerLib's scalar types */
#ifndef BURGERTYPES_H
#define BURGERTYPES_H
#include "int32.h"

/* a name of ours: the first Windows port keeps these globals private to their file */
#if !TARGET_OS_MAC && NOVA_VER <= 10006
#define NOVA_STATIC static
#else
#define NOVA_STATIC
#endif

/* MacTypes.h's booleans for the win port's C++ (-bool off), plain ints; C has burger.h's */
#ifdef __cplusplus
#define false 0
#define true 1
#endif

#if !TARGET_OS_MAC
typedef char **Handle;
#endif
typedef unsigned char Word8;
typedef unsigned short Word16;
typedef unsigned int Word;
typedef uint32_t Word32;
typedef uint32_t ULong;
typedef unsigned long long ULongLong;

#define ABS(x) (((x)<0) ? (-(x)) : (x))

/* a hand-assembled body: no prologue, no epilogue */
#define NAKED __declspec(naked)

#define kClockPeriodMs      4000

/* a sound of the Sound Toolkit; the calls that find a voice take its id here too */
typedef struct OpaqueSound *SoundRef;

/* ST_PlaySoundParam's request; rate is signed: AdjustWarpSoundSpeed converts a double into it */
typedef struct SoundRequest {
    SoundRef handle;
    SoundRef id;                            /* 0 = assign one */
    int32_t rate;                                   /* 0x10000 = unity */
    void (*done)(int32_t reason, SoundRef sound, struct SoundRequest *notice);
    int32_t refcon;                                 /* handed back in the notice */
    unsigned short priority;
    unsigned short leftLevel;
    unsigned short rightLevel;
    unsigned short totalSamples;                 /* the mixer's notice */
} SoundRequest;

/* room for a Critical or a ThreadMutex, which only threads.c looks into */
typedef ULong LockData[4];

/* the network's callbacks; frame answers how much of the stream belongs to the chunk */
struct NetSocket;
struct NetStream;
struct NetChunk;
typedef void (*NetProc)(struct NetSocket *s, void *refcon, unsigned short event);
typedef ULong (*FrameProc)(struct NetStream *stream, void *refcon, struct NetChunk *chunk,
                           unsigned char expedited);

/* QuickTime's GWorld */
typedef struct QTGWorld *QTGWorldPtr;

/* the decoded picture: BurgerLib's image record, and the Windows port's PicHandle */
typedef struct Image_t {
    Word8 *ImagePtr;
    Word8 *PalettePtr;                           /* RGB triplets, 8 BPP only */
    Word8 *AlphaPtr;
    Word Width;
    Word Height;
    Word RowBytes;
    int DataType;                                /* bits per pixel */
} Image_t;

typedef enum {IMAGE332=4,IMAGE8ALPHA=5,IMAGE8_PAL_ALPHA_PAL=6,IMAGE8_PAL_ALPHA=7,IMAGE8_PAL=8,
    IMAGE4444=13,IMAGE1555=14,IMAGE555=15,IMAGE565=16,IMAGE888=24,IMAGE8888=32} ImageTypes_e;

/* the C library's FILE by its MSL tag, the same tokens in C and C++ */
#define evn_FILE struct _FILE

#endif
