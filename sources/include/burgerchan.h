/* the sound channel table */

#ifndef BURGERCHAN_H
#define BURGERCHAN_H
#include "burgertypes.h"

#if NOVA_VER <= 10003
#define kSoundChannels 8
#else
#define kSoundChannels 16
#endif

#define kSampleBits    16
#define kSampleChannels 2
#define kVolumeUnit    256
#define kVoiceStepShift 4 /* 16.16 rate to the decoder's 20.12 */

#define kMinPriority   1
#define kMaxLevel      128
#define kIdStep        2
#define kSoundFinished 1    /* why a sound's callback is called */
#define kHaltReason    2
#define kSoundTick     3

/* Mac `snd ' resources */
#if !TARGET_OS_MAC
#define stdSH             0x00
#define cmpSH             0xfe
#define extSH             0xff
#define firstSoundFormat  1
#define secondSoundFormat 2
#define dataOffsetFlag    0x8000
#endif
#define kStandardSkip     22
#define kExtendedSkip     64
#define kSixteenBit       16
#define kSoundCmd         (dataOffsetFlag | 80)
#define kBufferCmd        (dataOffsetFlag | 81)
#define kDataFormatShorts (6 / sizeof(short))         /* short type, long init */
#define kSndCommandShorts (8 / sizeof(short))         /* short cmd, param1; long param2 */
#define kImaPacketBytes   34
#define kImaPacketWords   (kImaPacketBytes / 2)

#define kMemSoundTag      'asnd'                      /* the library's own two */
#define kFormatImaPacked  'mIMA'

#define kCompressionNone  'NONE'
#define kCompressionIma4  'ima4'

typedef struct SoundDesc {
    void *data;
    uint32_t rate;
    unsigned short bits;
    unsigned short channels;
    uint32_t compression;
    uint32_t size;
    unsigned char flags;                     /* 8-bit samples are signed; `ima4' data has no packets */
} SoundDesc;

/* what a SoundRef points to: this header, then IMA ADPCM, two samples a byte */
typedef struct MemSound {
    uint32_t tag;
    uint32_t samples;
    uint32_t rate;
    uint32_t format;
} MemSound;

/* Jack Jansen's IMA ADPCM coder state */
struct adpcm_state {
    short valprev;
    char index;
};

/* A playing channel's decoder position. */
typedef struct AdpcmVoice {
    short valprev;
    unsigned short index;
    uint32_t pos;
    uint32_t total;
    int32_t lastLeft;
    int32_t lastRight;
} AdpcmVoice;

/* hears of a voice's end and, on every tick, of where it stands */
typedef void (*SoundNotifyProc)(int32_t reason, SoundRef sound, SoundRequest *notice);

typedef struct SoundChannel {
    SoundRef id;
    SoundRef sound;
    uint32_t step;                          /* 16.16 */
    uint32_t rateRatio;                     /* 16.16: the device's rate over the sound's */
    SoundNotifyProc done;
    void *data;
    AdpcmVoice voice;
    int32_t refcon;
    unsigned short leftLevel;
    unsigned short rightLevel;
    unsigned short priority;
    unsigned char finished;
} SoundChannel;

#ifdef __cplusplus
extern "C" {
#endif

extern SoundChannel gTheVoices[kSoundChannels];

#ifdef __cplusplus
}
#endif

/* between the tool and its driver */
extern int32_t _ST_CreateSoundPump(void);
extern void _ST_DisposeSoundPump(void);
extern int32_t _ST_GetCurrentSampleRate(ULong *rate);
extern int32_t _ST_SetSystemVolume(ULong left, ULong right);
#if TARGET_OS_MAC
extern ULong gSndMgrVersion;
#endif
extern void _ST_MixerDispatch(void *buffer, ULong frames);
extern unsigned char _ST_CheckAIFF(void *data, ULong size);
extern int32_t _ST_ParseAIFF(unsigned char *data, ULong size, SoundDesc *desc);
extern unsigned char _ST_CheckWAVE(void *data, ULong size);
extern int32_t _ST_ParseWAVE(unsigned char *data, ULong size, SoundDesc *desc);
extern unsigned char _ST_CheckRaw(void *data, ULong size);
extern int32_t _ST_ParseRaw(unsigned char *data, ULong size, SoundDesc *desc);
extern SoundRef _ST_SoundRefCreate(SoundDesc *desc);
extern int32_t ST_LoadIndirect(void **handle, SoundRef *sound);
extern ULong gSampleBits;
extern ULong gNumChannels;
extern ULong gSamplesPerBuffer;
extern ULong gBytesPerBuffer;
extern ULong gDurationBuffer; /* ms */
#if !TARGET_OS_MAC
extern int (__stdcall *gDirectSoundCreate)(); /* dsound.dll's, found at the opening */
#endif

#endif
