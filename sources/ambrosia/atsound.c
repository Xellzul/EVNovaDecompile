/* the Sound Toolkit: its opening and closing, the voices, their mixing, and Mac `snd ' resources */

#include "burgertypes.h"
#include "burger.h"
#include "aterrors.h"
#include "ambrosia.h"
#include "win32.h"
#include "burgerchan.h"
#include "atfilestr.h"

extern double sin(double x);
extern double ConvertFromIeeeExtended(unsigned char *bytes);

int32_t gMaxVoices;                               /* 0x00870958 */
int32_t gNumVoices;                               /* 0x00870db0 */
SoundChannel gTheVoices[kSoundChannels];          /* 0x0086f718 */
int32_t gCookieCounter;                           /* 0x00870df4 the next sound's id */
unsigned char gSoundToolOpen = 0;                 /* 0x00870e12 */
ULong gSaveMaxVolume = 0;                         /* 0x00870dcc */
ULong gSaveLeftVolume = 0;                        /* 0x008700a4 */
ULong gSaveRightVolume = 0;                       /* 0x00870100 */
SoundRequest gSoundVoiceStatus;                   /* 0x008707dc what a callback gets */
LockData gCriticalSection;                        /* 0x0086dc88 */
HMODULE gDirectSoundModule;                       /* 0x00870dac */
FARPROC gDirectSoundCreate;                       /* 0x00870de4 */
unsigned char gRestoreSysVolume = 0;              /* 0x00870e0c */
ULong gSampleRate = 0;                            /* 0x0086ff90 16.16 */
ULong gSampleBits = 0;                            /* 0x0087000c */
ULong gNumChannels = 0;                           /* 0x008700e4 */
ULong gSamplesPerBuffer = 0;                      /* 0x00870920 */
ULong gBytesPerBuffer = 0;                        /* 0x00870068 */
ULong gDurationBuffer = 0;                        /* 0x00870010 ms */

#define kBufferSamples    4096
#define kFrameBytes       (kSampleChannels * kSampleBits / 8)
#define kTwoPi            6.2831852

// FUNCTION: EVNOVA 0x004d6290
int32_t ST_Open(unsigned short channels, ULong device)
{
    int32_t err;

    err = 0;
    if (!gSoundToolOpen) {
        THROW_ERR(PlatformOpen());
        THROW_ERR(FT_Open());
        THROW_ERR(CriticalCreate(gCriticalSection));

        SystemSetQuitProc(ST_Close);

        gDirectSoundModule = LoadLibraryA("DSOUND.DLL");
        if (gDirectSoundModule != 0)
            gDirectSoundCreate = GetProcAddress(gDirectSoundModule, "DirectSoundCreate");
        THROW_IF(gDirectSoundCreate == 0 && waveOutGetNumDevs() == 0, kSTErrNoDevice);

        gMaxVoices = channels;
        if (gMaxVoices > kSoundChannels)
            gMaxVoices = kSoundChannels;

        gCookieCounter = 1;
        gNumVoices = 0;
        FTMemoryClear(gTheVoices, sizeof(gTheVoices));
        gSampleBits = kSampleBits;
        gNumChannels = kSampleChannels;

        if (device == 0)
            THROW_ERR_AS(_ST_GetCurrentSampleRate(&gSampleRate), kSTErrUnexpected);
        else
            gSampleRate = device;

        gSamplesPerBuffer = kBufferSamples;
        gBytesPerBuffer = gNumChannels * kBufferSamples * gSampleBits / 8;
        gDurationBuffer = gSamplesPerBuffer * kMillisPerSecond / UFix32_To_UInt32(gSampleRate);

        THROW_ERR(_ST_CreateSoundPump());

        gSoundToolOpen = 1;
        ST_HaltSound(0);

        if (_ST_SupportsSystemVolume() != 0)
            THROW_ERR(_ST_GetSystemVolume(&gSaveLeftVolume, &gSaveRightVolume, &gSaveMaxVolume));
    }
done:
    return err;
}

// FUNCTION: EVNOVA 0x004d6440
void ST_Close(void)
{
    int32_t err;

    err = 0;
    if (gSoundToolOpen != 0) {
        ST_HaltSound(0);
        if (gSaveMaxVolume != 0 && gRestoreSysVolume != 0) {
            if (_ST_SupportsSystemVolume() != 0)
                _ST_SetSystemVolume(gSaveLeftVolume, gSaveRightVolume);
            gRestoreSysVolume = 0;
            gSaveMaxVolume = 0;
        }
        _ST_DisposeSoundPump();
        TRACE_ERR(CriticalDispose(gCriticalSection));
        gSoundToolOpen = 0;
    }
}

// FUNCTION: EVNOVA 0x004d64b0
unsigned short ST_GetSysVolume(void)
{
    int32_t err = 0;
    ULong level;

    level = 0;
    {
        level = (gSaveLeftVolume + gSaveRightVolume) / 2;
        /* BUG: meant is a division by gSaveMaxVolume */
        level = (level * kVolumeUnit + gSaveMaxVolume - 1) / kVolumeUnit;
    }
    return level;
}

int32_t ST_LoadFile(int32_t folder, const char *name, SoundRef *sound)
{
    int32_t err;
    void **handle;

    err = 0;
    handle = 0;
    *sound = 0;
    THROW_ERR(FT_FileLoad(folder, name, -1, 1, &handle));
    THROW_ERR(ST_LoadIndirect(handle, sound));
done:
    if (handle != 0)
        IndirectDeallocate(handle);
    return err;
}

int32_t ST_LoadIndirect(void **handle, SoundRef *sound)
{
    int32_t err;
    ULong size;
    unsigned char locked;
    SoundDesc desc;

    err = 0;
    *sound = 0;
    locked = IndirectSetLock(handle, 1);
    size = IndirectGetSize(handle);
    if (_ST_CheckAIFF(*handle, size))
        THROW_ERR(_ST_ParseAIFF(*handle, size, &desc));
    else if (_ST_CheckWAVE(*handle, size))
        THROW_ERR(_ST_ParseWAVE(*handle, size, &desc));
    else if (_ST_CheckRaw(*handle, size))
        THROW_ERR(_ST_ParseRaw(*handle, size, &desc));
    else
        THROW(kSTErrBadFormat);
    THROW_IF(desc.compression != kCompressionNone && desc.compression != kCompressionIma4,
             kATErrUnsupported);
    THROW_IF(desc.channels > 1, kATErrUnsupported);
    THROW_IF((*sound = _ST_SoundRefCreate(&desc)) == 0, kATErrNoMemory);
done:
    if (!locked)
        IndirectSetLock(handle, locked);
    return err;
}

// FUNCTION: EVNOVA 0x004d64d0
void ST_DisposeSound(SoundRef sound)
{
    int32_t err;

    err = 0;
    if (sound != 0 && ((int32_t)sound & 1) == 0)
        MemoryDeallocate(sound);
}

// FUNCTION: EVNOVA 0x004d64f0
SoundRef ST_PlaySound(SoundRef snd, unsigned short priority, unsigned short level)
{
    SoundRequest req;
    int32_t err;
    SoundRef result;

    err = 0;
    result = 0;
    req.handle = snd;
    req.priority = priority;
    req.leftLevel = level;
    req.rightLevel = level;
    req.rate = kUnityRate;
    req.done = 0;
    req.refcon = 0;
    req.id = 0;
    result = ST_PlaySoundParam(&req);
    return result;
}

// FUNCTION: EVNOVA 0x004d6550
SoundRef ST_PlaySoundParam(SoundRequest *req)
{
    MemSound *raw;
    SoundRef id;
    unsigned char preempt;
    ULong i;
    SoundChannel *src;
    SoundChannel *dst;
    ULong tail;

    tail = 0;
    id = 0;
    preempt = 0;
    raw = (MemSound *)req->handle;
    if (req->handle != 0 && gSoundToolOpen != 0) {
        if (req->priority < kMinPriority)
            req->priority = kMinPriority;
        if (req->rightLevel > kMaxLevel)
            req->rightLevel = kMaxLevel;
        if (req->leftLevel > kMaxLevel)
            req->leftLevel = kMaxLevel;

        i = 0;
        CriticalEnter(gCriticalSection);
        /* BUG: looks at one voice past the array */
        while (gTheVoices[i].sound != 0 && i < kSoundChannels && preempt == 0) {
            if (req->priority >= gTheVoices[i].priority
                && req->rightLevel + req->leftLevel
                   >= gTheVoices[i].leftLevel + gTheVoices[i].rightLevel)
                preempt = 1;
            else
                i++;
        }

        if (i >= kSoundChannels) {
            CriticalLeave(gCriticalSection);
            return 0;
        }

        if (gNumVoices >= kSoundChannels)
            gNumVoices = kSoundChannels - 1;

        src = &gTheVoices[i];
        dst = &gTheVoices[i + 1];
        tail = (gNumVoices - i) * sizeof(SoundChannel);
        FTMemoryCopy(dst, src, tail);

        gTheVoices[i].sound = req->handle;
        gTheVoices[i].data = (char *)req->handle + sizeof(MemSound);
        gTheVoices[i].voice.valprev = 0;
        gTheVoices[i].voice.index = 0;
        gTheVoices[i].voice.pos = 0;
        gTheVoices[i].voice.total = raw->samples;
        gTheVoices[i].voice.lastLeft = 0;
        gTheVoices[i].voice.lastRight = 0;

        gTheVoices[i].rateRatio = UFix32_Divide(gSampleRate, raw->rate);
        gTheVoices[i].step = UFix32_Multiply(gTheVoices[i].rateRatio, req->rate);
        gTheVoices[i].done = req->done;
        gTheVoices[i].priority = req->priority;
        gTheVoices[i].leftLevel = req->leftLevel;
        gTheVoices[i].rightLevel = req->rightLevel;
        gTheVoices[i].refcon = req->refcon;
        gTheVoices[i].finished = 0;

        if (req->id != 0) {
            gTheVoices[i].id = req->id;
        } else {
            gTheVoices[i].id = (SoundRef)gCookieCounter;
            gCookieCounter += kIdStep;
        }

        id = gTheVoices[i].id;
        gNumVoices++;
        CriticalLeave(gCriticalSection);
    }
    return id;
}

/* how many voices play `sound', which is an id or a sound's address; 0 for all */
// FUNCTION: EVNOVA 0x004d6770
unsigned short ST_IsSoundPlaying(SoundRef sound)
{
    unsigned short found;
    ULong i;
    int32_t err;

    err = 0;
    found = 0;
    if (gSoundToolOpen != 0) {
        i = 0;
        CriticalEnter(gCriticalSection);
        while (i < gNumVoices) {
            if (gTheVoices[i].id == sound
                || gTheVoices[i].sound == sound
                || sound == 0)
                found++;
            i++;
        }
        CriticalLeave(gCriticalSection);
    }
    return found;
}

// FUNCTION: EVNOVA 0x004d67d0
void ST_HaltSound(SoundRef sound)
{
    ULong i;
    void *src;
    SoundRef snd;
    void *dst;
    ULong tail;
    SoundNotifyProc done;

    snd = 0;
    if (gSoundToolOpen != 0) {
        i = 0;
        CriticalEnter(gCriticalSection);
        while (i < gNumVoices) {
            if (gTheVoices[i].id == sound
                || gTheVoices[i].sound == sound
                || sound == 0) {
                done = gTheVoices[i].done;
                snd = gTheVoices[i].sound;
                gNumVoices--;
                src = &gTheVoices[i] + 1;
                dst = &gTheVoices[i];
                tail = (gNumVoices - i) * sizeof(SoundChannel);
                FTMemoryCopy(dst, src, tail);
                dst = &gTheVoices[gNumVoices];
                FTMemoryClear(dst, sizeof(SoundChannel));
                if (done != 0)
                    done(kHaltReason, sound, &gSoundVoiceStatus); /* BUG: snd is meant: sound may be 0 */
            } else {
                i++;
            }
        }
        CriticalLeave(gCriticalSection);
    }
}

// FUNCTION: EVNOVA 0x004d6890
void _ST_HaltASound(short index)
{
    unsigned char ok;
    SoundChannel *src;
    SoundChannel *dst;

    ok = 0;
    if (gSoundToolOpen != 0) {
        gNumVoices--;
        src = &gTheVoices[index + 1];
        dst = &gTheVoices[index];
        FTMemoryCopy(dst, src, (gNumVoices - index) * sizeof(SoundChannel));
        dst = &gTheVoices[gNumVoices];
        FTMemoryClear(dst, sizeof(SoundChannel));
    }
}

/* `ima4' is ADPCM already: each packet only loses its two-byte header */
// FUNCTION: EVNOVA 0x004d6900
SoundRef _ST_SoundRefCreate(SoundDesc *desc)
{
    int32_t err = 0;
    short *pcm = 0;
    unsigned short *temp = 0;
    MemSound *block = 0;
    unsigned char *raw;
    ULong count;
    ULong samples;
    ULong bytes;
    struct adpcm_state state;

    if (desc->compression == kCompressionIma4 && desc->bits == kSixteenBit) {
        if (desc->flags != 0) {
            count = desc->size * 2;
            samples = (count + 7) & ~7;
            bytes = samples / 2;
            bytes += sizeof(MemSound);
            block = MemoryAllocateClear(bytes);
            if (block != 0)
                FTMemoryCopy(block + 1, desc->data, desc->size);
        } else {
            count = desc->size * 2;
            samples = count - count / kImaPacketBytes;
            samples = (samples + 7) & ~7;
            bytes = samples / 2;
            block = MemoryAllocateClear(bytes + sizeof(MemSound));
            if (block != 0) {
                unsigned short *src;
                unsigned short *dst;
                ULong i;
                unsigned short v;

                src = desc->data;
                dst = (unsigned short *)(block + 1);
                for (i = 0; i < desc->size / 2; i++) {
                    v = *src++;
                    if (i % kImaPacketWords != 0) {
                        v = ((v << 4) & 0xf0f0) | ((v >> 4) & 0x0f0f);
                        *dst++ = v;
                    }
                }
            }
        }
    } else {
        if (desc->bits == 8) {
            count = desc->size;
            samples = (count + 7) & ~7;
            bytes = samples * 2;
            raw = desc->data;
            temp = MemoryAllocateClear(bytes);
            if (temp != 0) {
                unsigned short *dst;
                unsigned short v;
                ULong i;

                dst = temp;
                if (desc->flags != 0) {
                    for (i = 0; i < count; i++) {
                        v = *raw++;
                        v |= v << 8;
                        *dst++ = v;
                    }
                } else {
                    for (i = 0; i < count; i++) {
                        v = *raw++;
                        v += 128;
                        v |= v << 8;
                        *dst++ = v;
                    }
                }
            } else
                return 0;
            pcm = (short *)temp;
        } else {
            count = desc->size / 2;
            samples = (count + 7) & ~7;
            bytes = samples * 2;
            if (bytes == desc->size) {
                pcm = desc->data;
            } else {
                temp = MemoryAllocateClear(bytes);
                if (temp == 0)
                    return 0;
                FTMemoryCopy(temp, desc->data, desc->size);
                pcm = (short *)temp;
            }
        }
        block = MemoryAllocateClear(bytes / 4 + sizeof(MemSound));
        if (block != 0) {
            state.valprev = 0;
            state.index = 0;
            adpcm_coder(pcm, (char *)(block + 1), samples, &state);
        }
    }

    if (block != 0) {
        block->tag = Swap32(kMemSoundTag);
        block->samples = samples;
        block->rate = desc->rate;
        block->format = kFormatImaPacked;
    }
    if (temp != 0)
        MemoryDeallocate(temp);
    return (SoundRef)block;
}

/* stand-in: the exe keeps the numbers and the phase of a dropped function that makes a tone of 440 Hz;
   its name, its parameters and its text are ours */
void _ST_MixTone(void *mix, ULong count)
{
    static double phase = 0;
    double frequency = 440.0;
    ULong rate;
    ULong i;

    rate = UFix32_To_UInt32(gSampleRate);
    if (gSampleBits == kSixteenBit) {
        short *out = mix;

        for (i = 0; i < count; i++) {
            *out++ = sin(phase) * 16384.0;
            phase += kTwoPi * frequency / rate;
            if (phase > kTwoPi)
                phase -= kTwoPi;
        }
    } else {
        unsigned char *out = mix;

        for (i = 0; i < count; i++) {
            *out++ = sin(phase) * 64.0 + 128.0;
            phase += kTwoPi * frequency / rate;
            if (phase > kTwoPi)
                phase -= kTwoPi;
        }
    }
}

// FUNCTION: EVNOVA 0x004d6b90
void _ST_MixVoices(void *buffer, ULong frames)
{
    int32_t err = 0;
    int32_t i;
    SoundChannel *chan;
    short *out;
    SoundNotifyProc done;
    SoundRef id;

    out = buffer;
    FTMemoryClear(out, frames * kFrameBytes);
    for (i = 0; i < gNumVoices; i++) {
        chan = &gTheVoices[i];
        out = buffer;
        if (i < gMaxVoices)
            chan->finished = ADPCM_Mixer(chan->data, &out, frames, chan->step >> kVoiceStepShift,
                                         &chan->voice, chan->leftLevel, chan->rightLevel);
        else /* decoded, but silent */
            chan->finished = ADPCM_Mixer(chan->data, 0, frames, chan->step >> kVoiceStepShift,
                                         &chan->voice, chan->leftLevel, chan->rightLevel);
    }

    for (i = 0; i < gNumVoices; i++) {
        done = gTheVoices[i].done;
        id = gTheVoices[i].id;
        if (done != 0) {
            gSoundVoiceStatus.handle = gTheVoices[i].sound;
            gSoundVoiceStatus.priority = gTheVoices[i].priority;
            gSoundVoiceStatus.leftLevel = gTheVoices[i].leftLevel;
            gSoundVoiceStatus.rightLevel = gTheVoices[i].rightLevel;
            gSoundVoiceStatus.rate = kUnityRate;
            gSoundVoiceStatus.done = gTheVoices[i].done;
            gSoundVoiceStatus.refcon = gTheVoices[i].refcon;
            gSoundVoiceStatus.id = id;
            gSoundVoiceStatus.totalSamples = gTheVoices[i].voice.total;
            done(kSoundTick, id, &gSoundVoiceStatus);
        }
        if (gTheVoices[i].finished != 0) {
            _ST_HaltASound(i);
            i--;
            if (done != 0)
                done(kSoundFinished, id, &gSoundVoiceStatus);
        }
    }
}

// FUNCTION: EVNOVA 0x004d6d00
void _ST_MixerDispatch(void *buffer, ULong frames)
{
    CriticalEnter(gCriticalSection);
    _ST_MixVoices(buffer, frames);
    CriticalLeave(gCriticalSection);
}

/* the chunks of AIFF, AIFC and WAVE files; each starts on an even offset */
#pragma options align=mac68k
typedef struct IffHeader {
    ULong tag;
    int32_t size;                                     /* of what follows */
    ULong type;
} IffHeader;

typedef struct IffChunk {
    ULong tag;
    int32_t size;                                     /* of what follows */
} IffChunk;

typedef struct AiffCommon {
    ULong tag;
    int32_t size;
    short channels;
    ULong frames;
    short bits;
    unsigned char rate[10];
    ULong compression; /* AIFC's, with its name behind it */
    unsigned char name[1];
} AiffCommon;

typedef struct AiffSound {
    ULong tag;
    int32_t size;
    ULong offset;
    ULong blockSize;
} AiffSound;

typedef struct WaveFormat {
    ULong tag;
    int32_t size;
    short format;
    short channels;
    ULong rate;
    ULong byteRate;
    short align;
    short bits;
} WaveFormat;
#pragma options align=reset

#define kAiffCommonBytes  26
#define kAifcCommonBytes  30                          /* less the name */
#define kWaveFormatPCM    1U
#define kWaveDataLeast    10U
#define kRawRateMin       0x10000000UL                /* 4096 Hz, 16.16 */
#define kRawRateMax       0xc0000000UL                /* 49152 Hz */

unsigned char _ST_CheckAIFF(void *data, ULong size)
{
    IffHeader header;

    if (size < sizeof(header))
        return 0;
    FTMemoryCopy(&header, data, sizeof(header));
    header.tag = Swap32(header.tag);
    header.size = Swap32(header.size);
    header.type = Swap32(header.type);
    if (header.tag != 'FORM')
        return 0;
    if (header.size > size - sizeof(IffChunk))
        return 0;
    if (header.type != 'AIFF' && header.type != 'AIFC')
        return 0;
    return 1;
}

int32_t _ST_ParseAIFF(unsigned char *data, ULong size, SoundDesc *desc)
{
    int32_t err = 0;
    IffHeader header;
    IffChunk chunk;
    AiffCommon common;
    AiffSound sound;
    ULong pos;
    ULong end;

    THROW_IF(size < sizeof(header), kSTErrBadFormat);
    FTMemoryCopy(&header, data, sizeof(header));
    header.tag = Swap32(header.tag);
    header.size = Swap32(header.size);
    header.type = Swap32(header.type);
    THROW_IF(header.tag != 'FORM', kSTErrBadFormat);
    THROW_IF(header.size > size - sizeof(chunk), kSTErrBadFormat);
    THROW_IF(header.type != 'AIFF' && header.type != 'AIFC', kSTErrBadFormat);

    end = header.size + sizeof(chunk);
    FTMemoryClear(&chunk, sizeof(chunk));
    pos = sizeof(header);
    while (pos < end) {
        FTMemoryCopy(&chunk, data + pos, sizeof(chunk));
        chunk.tag = Swap32(chunk.tag);
        chunk.size = Swap32(chunk.size);
        if (chunk.tag == 'COMM')
            break;
        pos += chunk.size + sizeof(chunk);
        pos += pos & 1;
    }
    THROW_IF(chunk.tag != 'COMM', kSTErrBadData);
    THROW_IF(chunk.size > end - pos - sizeof(chunk), kSTErrBadData);
    if (header.type == 'AIFF') {
        THROW_IF(chunk.size < kAiffCommonBytes - sizeof(chunk), kSTErrBadData);
        FTMemoryCopy(&common, data + pos, kAiffCommonBytes);
        common.tag = Swap32(common.tag);
        common.size = Swap32(common.size);
        common.channels = Swap16(common.channels);
        common.frames = Swap32(common.frames);
        common.bits = Swap16(common.bits);
        common.compression = kCompressionNone;
        common.name[0] = 0;
    } else {
        THROW_IF(chunk.size < kAifcCommonBytes - sizeof(chunk), kSTErrBadData);
        FTMemoryCopy(&common, data + pos, kAifcCommonBytes);
        common.tag = Swap32(common.tag);
        common.size = Swap32(common.size);
        common.channels = Swap16(common.channels);
        common.frames = Swap32(common.frames);
        common.bits = Swap16(common.bits);
        common.compression = Swap32(common.compression);
        common.name[0] = 0;
    }

    FTMemoryClear(&chunk, sizeof(chunk));
    pos = sizeof(header);
    while (pos < end) {
        FTMemoryCopy(&chunk, data + pos, sizeof(chunk));
        chunk.tag = Swap32(chunk.tag);
        chunk.size = Swap32(chunk.size);
        if (chunk.tag == 'SSND')
            break;
        pos += chunk.size + sizeof(chunk);
        pos += pos & 1;
    }
    THROW_IF(chunk.tag != 'SSND', kSTErrBadData);
    THROW_IF(chunk.size > end - pos - sizeof(chunk), kSTErrBadData);
    THROW_IF(chunk.size <= sizeof(sound) - sizeof(chunk), kSTErrBadData);
    FTMemoryCopy(&sound, data + pos, sizeof(sound));
    sound.tag = Swap32(sound.tag);
    sound.size = Swap32(sound.size);
    sound.offset = Swap32(sound.offset);
    sound.blockSize = Swap32(sound.blockSize);

    desc->compression = common.compression;
    desc->channels = common.channels;
    desc->bits = common.bits;
    desc->size = sound.size - (sizeof(sound) - sizeof(chunk)) - sound.offset;
    desc->data = data + pos + sizeof(sound) + sound.offset;
    desc->flags = 0;                                  /* BUG: the 8-bit samples of an AIFF file are signed */
    desc->rate = ConvertFromIeeeExtended(common.rate) * kUnityRate;
    if (desc->bits == kSixteenBit && desc->compression == kCompressionNone) {
        ULong i;
        ULong count;

        /* BUG: counts the frames, so half of a stereo sound stays as it is */
        count = desc->size / (desc->channels * 2);
        for (i = 0; i < count; i++)
            ((unsigned short *)desc->data)[i] = Swap16(((unsigned short *)desc->data)[i]);
    }
done:
    return err;
}

unsigned char _ST_CheckWAVE(void *data, ULong size)
{
    IffHeader header;

    if (size < sizeof(header))
        return 0;
    FTMemoryCopy(&header, data, sizeof(header));
    header.tag = Swap32(header.tag);
    header.type = Swap32(header.type);
    if (header.tag != 'RIFF' && header.tag != 'RIFX')
        return 0;
    if (header.type != 'WAVE')
        return 0;
    return 1;
}

int32_t _ST_ParseWAVE(unsigned char *data, ULong size, SoundDesc *desc)
{
    int32_t err = 0;
    IffHeader header;
    IffChunk chunk;
    WaveFormat format;
    ULong pos;
    ULong end;
    ULong i;
    ULong count;
    unsigned char big; /* the numbers are big-endian */

    THROW_IF(size < sizeof(header), kSTErrBadFormat);
    FTMemoryCopy(&header, data, sizeof(header));
    if (Swap32(header.tag) == 'RIFF')
        big = 0;
    else if (Swap32(header.tag) == 'RIFX')
        big = 1;
    else
        THROW(kSTErrBadFormat);
    header.tag = Swap32(header.tag);
    header.size = big ? Swap32(header.size) : header.size;
    header.type = Swap32(header.type);
    THROW_IF(header.size > size - sizeof(chunk), kSTErrBadFormat);
    THROW_IF(header.type != 'WAVE', kSTErrBadFormat);

    end = header.size + sizeof(chunk);
    FTMemoryClear(&chunk, sizeof(chunk));
    pos = sizeof(header);
    while (pos < end) {
        FTMemoryCopy(&chunk, data + pos, sizeof(chunk));
        chunk.tag = Swap32(chunk.tag);
        chunk.size = big ? Swap32(chunk.size) : chunk.size;
        if (chunk.tag == 'fmt ')
            break;
        pos += chunk.size + sizeof(chunk);
        pos += pos & 1;
    }
    THROW_IF(chunk.tag != 'fmt ', kSTErrBadData);
    THROW_IF(chunk.size > end - pos - sizeof(chunk), kSTErrBadData);
    THROW_IF(chunk.size < sizeof(format) - sizeof(chunk), kSTErrBadData);
    FTMemoryCopy(&format, data + pos, sizeof(format));
    format.tag = Swap32(format.tag);
    if (big) {
        format.size = Swap32(format.size);
        format.format = Swap16(format.format);
        format.channels = Swap16(format.channels);
        format.rate = Swap32(format.rate);
        format.byteRate = Swap32(format.byteRate);
        format.align = Swap16(format.align);
        format.bits = Swap16(format.bits);
    } else {
        format.size = format.size;
        format.format = format.format;
        format.channels = format.channels;
        format.rate = format.rate;
        format.byteRate = format.byteRate;
        format.align = format.align;
        format.bits = format.bits;
    }
    THROW_IF(format.format != kWaveFormatPCM, kSTErrBadData);

    FTMemoryClear(&chunk, sizeof(chunk));
    pos = sizeof(header);
    while (pos < end) {
        FTMemoryCopy(&chunk, data + pos, sizeof(chunk));
        chunk.tag = Swap32(chunk.tag);
        chunk.size = big ? Swap32(chunk.size) : chunk.size;
        if (chunk.tag == 'data')
            break;
        pos += chunk.size + sizeof(chunk);
        pos += pos & 1;
    }
    THROW_IF(chunk.tag != 'data', kSTErrBadData);
    THROW_IF(chunk.size > end - pos - sizeof(chunk), kSTErrBadData);
    THROW_IF(chunk.size < kWaveDataLeast, kSTErrBadData);

    desc->compression = kCompressionNone;
    desc->channels = format.channels;
    desc->bits = format.bits;
    desc->rate = UInt32_To_UFix32(format.rate);
    desc->size = chunk.size;
    desc->data = data + pos + sizeof(chunk);
    desc->flags = format.bits != 8;
    if (desc->bits == kSixteenBit) {
        count = desc->size / (desc->bits / 8);
        if (big)
            for (i = 0; i < count; i++)
                ((unsigned short *)desc->data)[i] = Swap16(((unsigned short *)desc->data)[i]);
    }
done:
    return err;
}

/* a sound as ST_SaveFile writes it: a MemSound with its fields big-endian */
unsigned char _ST_CheckRaw(void *data, ULong size)
{
    MemSound header;

    if (size < sizeof(header))
        return 0;
    FTMemoryCopy(&header, data, sizeof(header));
    header.tag = Swap32(header.tag);
    header.samples = Swap32(header.samples);
    header.rate = Swap32(header.rate);
    header.format = Swap32(header.format);
    if (header.tag != kMemSoundTag)
        return 0;
    if (header.samples > (size - sizeof(header)) * 2)
        return 0;
    if (header.rate < kRawRateMin || header.rate > kRawRateMax)
        return 0;
    if (header.format != kFormatImaPacked)
        return 0;
    return 1;
}

int32_t _ST_ParseRaw(unsigned char *data, ULong size, SoundDesc *desc)
{
    MemSound header;

    FTMemoryCopy(&header, data, sizeof(header));
    header.rate = Swap32(header.rate);
    desc->data = data + sizeof(header);
    desc->rate = header.rate;
    desc->bits = kSixteenBit;
    desc->channels = 1;
    desc->compression = kCompressionIma4;
    desc->size = size - sizeof(header);
    desc->flags = 1;
    return 0;
}

/* the offset in the first soundCmd or bufferCmd, else 0 */
// FUNCTION: EVNOVA 0x004d6d30
int32_t _ST_SndDataOffset(void **handle)
{
    short *p;
    int32_t offset;
    short count;
    short formats;
    unsigned char found;
    short bufferCmd;
    short soundCmd;

    offset = 0;
    found = 0;
    bufferCmd = kBufferCmd;
    soundCmd = kSoundCmd;
    p = *handle;
    switch (ATSwap16(p[0])) {
    case firstSoundFormat:
        formats = Swap16(p[1]);
        p += 2;
        p += formats * kDataFormatShorts;
        break;
    case secondSoundFormat:
        p += 2;
        break;
    default:
        found = 1;
        break;
    }

    count = Swap16(p[0]);
    p++;
    while (count > 0 && found == 0) {
        short cmd = Swap16(p[0]);

        if (cmd == bufferCmd || cmd == soundCmd) {
            offset = Swap32(((int32_t *)p)[1]);
            found = 1;
        } else {
            p += kSndCommandShorts;
            count--;
        }
    }
    return offset;
}

/* the Sound Manager's sample headers, big-endian */
#pragma options align=packed
typedef struct SoundHeader {
    ULong samplePtr;
    ULong length;
    ULong sampleRate; /* 16.16 */
    ULong loopStart;
    ULong loopEnd;
    unsigned char encode;
    unsigned char baseFrequency;
} SoundHeader;

typedef struct ExtSoundHeader {
    ULong samplePtr;
    ULong numChannels;
    ULong sampleRate;
    ULong loopStart;
    ULong loopEnd;
    unsigned char encode;
    unsigned char baseFrequency;
    ULong numFrames;
    unsigned char AIFFSampleRate[10];
    ULong markerChunk;
    ULong instrumentChunks;
    ULong AESRecording;
    unsigned short sampleSize;
} ExtSoundHeader;

typedef struct CmpSoundHeader {
    ULong samplePtr;
    ULong numChannels;
    ULong sampleRate;
    ULong loopStart;
    ULong loopEnd;
    unsigned char encode;
    unsigned char baseFrequency;
    ULong numFrames;
    unsigned char AIFFSampleRate[10];
    ULong markerChunk;
    ULong format;
    ULong futureUse2;
    ULong stateVars;
    ULong leftOverSamples;
    short compressionID;
    short packetSize;
    short snthID;
    unsigned short sampleSize;
} CmpSoundHeader;
#pragma options align=reset

// FUNCTION: EVNOVA 0x004d6e60
SoundRef ST_LoadSndResourceIndirect(void **handle, unsigned char flags)
{
    int32_t err = 0;
    SoundRef result = 0;
    SoundDesc desc;
    SoundHeader *header;
    ExtSoundHeader *ext;
    CmpSoundHeader *cmp;
    ULong compression;
    int32_t offset;
    int32_t i;
    int32_t count;
    int32_t handleSize;
    int32_t size;
    ULong rateStatus;
    unsigned char stereo;

    IndirectSetLock(handle, 1);

    if (flags != 0)
        offset = 0;
    else
        offset = _ST_SndDataOffset(handle);

    if (offset >= 0) {
        stereo = 0;
        header = (SoundHeader *)((unsigned char *)*handle + offset);

        /* BUG: the refusals below return with the handle still locked */
        switch (header->encode) { /* BUG: any other encode leaves desc unset */
        case stdSH:
            offset += kStandardSkip;
            desc.rate = Swap32(header->sampleRate);
            desc.bits = 8;
            desc.channels = 1;
            desc.compression = kCompressionNone;
            break;
        case extSH:
            ext = (ExtSoundHeader *)header;
            if (ATSwap32(ext->numChannels) > 1)
                return 0;
            offset += kExtendedSkip;
            desc.rate = Swap32(ext->sampleRate);
            desc.bits = Swap16(ext->sampleSize);
            desc.channels = Swap32(ext->numChannels);
            desc.compression = kCompressionNone;
            break;
        case cmpSH:
            cmp = (CmpSoundHeader *)header;
            if (ATSwap32(cmp->numChannels) > 1)
                return 0;
            offset += kExtendedSkip;
            compression = Swap32(cmp->format);
            if (compression != kCompressionNone && compression != kCompressionIma4)
                return 0;
            desc.rate = Swap32(cmp->sampleRate);
            desc.bits = Swap16(cmp->sampleSize);
            desc.channels = Swap32(cmp->numChannels);
            desc.compression = Swap32(cmp->format);
            break;
        }

        rateStatus = UFix32_Divide(gSampleRate, ATSwap32(header->sampleRate));

        handleSize = IndirectGetSize(handle);
        size = handleSize - offset;
        desc.data = (unsigned char *)*handle + offset;
        desc.size = size;
        desc.flags = flags;

        if (desc.bits == kSixteenBit && desc.compression == kCompressionNone) {
            count = desc.size / (desc.bits / 8);
            for (i = 0; i < count; i++)
                ((unsigned short *)desc.data)[i] = Swap16(((unsigned short *)desc.data)[i]);
        }

        result = _ST_SoundRefCreate(&desc);
    }

    IndirectSetLock(handle, 0);
    return result;
}
