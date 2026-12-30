/* the sound tool's driver on the Sound Manager's double buffers */
#include "burgertypes.h"
#include "burger.h"
#include "aterrors.h"
#include "burgerchan.h"
#if !TARGET_CPU_68K
#include "memorymac.h"
#endif
#include "atplatform.h"
#include "atplatmac.h"

#if !TARGET_API_MAC_CARBON || NOVA_VER <= 10008
#if TARGET_API_MAC_CARBON
#include "CarbonSndPlayDB.h"
#define kMinVolume          24 /* quieter than this Mac OS X mutes the output */
#define kBufferHead         0x14 /* sizeof(SndDoubleBuffer) as Apple's sample declares it, PowerPC alignment */
#else
#define kBufferHead         sizeof(SndDoubleBuffer)
#endif
#define kVolumeMax          256
#define kSoundManager3      0x03000000
#define kSoundManager31     0x03100000
#define kLevelMax           7 /* the loudest of the older Sound Manager's levels */

#if TARGET_CPU_68K
/* the older Sound Manager's calls, gone from Sound.h */
#pragma parameter GetSoundVol(__A0)
extern pascal void GetSoundVol(short *level) = { 0x4218, 0x10b8, 0x0260 };
#pragma parameter SetSoundVol(__D0)
extern pascal void SetSoundVol(short level) = { 0x11c0, 0x0260 };
#endif

SndDoubleBufferHeader gDoubleHeader;
SndChannelPtr gSoundChannel;

void _ST_DisposeSoundPump(void);
static SndChannelPtr _ST_NewChannel(void);
static SndDoubleBufferPtr _ST_NewBuffer(int32_t frames, ULong bytes);
static pascal void _ST_DoubleBack(SndChannelPtr channel, SndDoubleBufferPtr buffer);

int32_t _ST_CreateSoundPump(void)
{
    int32_t err;

    err = 0;
    MemoryClear(&gDoubleHeader, sizeof(SndDoubleBufferHeader));
    gDoubleHeader.dbhNumChannels = gNumChannels;
    gDoubleHeader.dbhSampleSize = gSampleBits;
    gDoubleHeader.dbhCompressionID = 0;
    gDoubleHeader.dbhPacketSize = 0;
    gDoubleHeader.dbhSampleRate = gSampleRate;
    THROW_IF((gDoubleHeader.dbhBufferPtr[0] = _ST_NewBuffer(gSamplesPerBuffer, gBytesPerBuffer)) == 0,
             kATErrNoMemory);
    THROW_IF((gDoubleHeader.dbhBufferPtr[1] = _ST_NewBuffer(gSamplesPerBuffer, gBytesPerBuffer)) == 0,
             kATErrNoMemory);
#if TARGET_API_MAC_CARBON
    gDoubleHeader.dbhDoubleBack = (SndDoubleBackUPP)_ST_DoubleBack;
#else
    THROW_IF((gDoubleHeader.dbhDoubleBack = NewSndDoubleBackUPP(_ST_DoubleBack)) == 0, kATErrNoMemory);
#endif
    THROW_IF((gSoundChannel = _ST_NewChannel()) == 0, kATErrNoMemory);
    THROW_ERR_AS(SndNewChannel(&gSoundChannel, sampledSynth, gNumChannels == 1 ? initMono : initStereo, 0),
             kATErrNoMemory);
#if TARGET_API_MAC_CARBON
    THROW_ERR_AS(CarbonSndPlayDoubleBuffer(gSoundChannel, &gDoubleHeader), kSTErrUnexpected);
#else
    THROW_ERR_AS(SndPlayDoubleBuffer(gSoundChannel, &gDoubleHeader), kSTErrUnexpected);
#endif
done:
    if (err != 0)
        _ST_DisposeSoundPump();
    return err;
}

void _ST_DisposeSoundPump(void)
{
    if (gSoundChannel != 0) {
        SndDisposeChannel(gSoundChannel, 1);
        gSoundChannel = 0;
    }
    if (gDoubleHeader.dbhBufferPtr[0] != 0) {
        MemoryDeallocate(gDoubleHeader.dbhBufferPtr[0]);
        gDoubleHeader.dbhBufferPtr[0] = 0;
    }
    if (gDoubleHeader.dbhBufferPtr[1] != 0) {
        MemoryDeallocate(gDoubleHeader.dbhBufferPtr[1]);
        gDoubleHeader.dbhBufferPtr[1] = 0;
    }
}

int32_t _ST_GetCurrentSampleRate(ULong *rate)
{
    int32_t err;
    SndChannelPtr channel;

    err = 0;
    channel = 0;
    *rate = rate22khz;
    if (gSndMgrVersion >= kSoundManager31) {
#if NOVA_VER <= 10006
        THROW_ERR_AS(SndNewChannel(&channel, sampledSynth, 0, 0), kSTErrNoDriver);
#else
        THROW_ERR_AS(SndNewChannel(&channel, sampledSynth, gNumChannels == 1 ? initMono : initStereo, 0),
                 kSTErrNoDriver);
#endif
        THROW_ERR_AS(SndGetInfo(channel, 'srat', rate), kSTErrUnexpected);
    }
done:
    if (channel != 0)
        SndDisposeChannel(channel, 1);
    return err;
}

int32_t _ST_GetSystemVolume(ULong *left, ULong *right, ULong *max)
{
    int32_t err;
#if TARGET_CPU_68K
    short level;
#endif
    int32_t volume;

    err = 0;
    *left = 0;
    *right = 0;
    if (max != 0)
        *max = 0;
#if TARGET_CPU_68K
    if (gSndMgrVersion < kSoundManager3) {
        GetSoundVol(&level);
        *left = level;
        *right = level;
        if (max != 0)
            *max = kLevelMax;
    } else
#endif
    {
        THROW_ERR_AS(GetDefaultOutputVolume(&volume), kSTErrVolumeFailed);
        *left = volume & 0xffff;
        *right = (ULong)volume >> 16 & 0xffff;
        if (max != 0)
            *max = kVolumeMax;
    }
done:
    return err;
}

unsigned char _ST_SupportsSystemVolume(void)
{
    return 1;
}

int32_t _ST_SetSystemVolume(ULong left, ULong right)
{
    int32_t err;

    err = 0;
#if TARGET_CPU_68K
    if (gSndMgrVersion < kSoundManager3) {
        ULong level = (left + right) / 2;

        if (level > kLevelMax)
            level = kLevelMax;
        SetSoundVol(level);
    } else
#endif
    {
        if (left > 0xffff)
            left = kVolumeMax;
        if (right > 0xffff)
            right = kVolumeMax;
#if TARGET_API_MAC_CARBON
        if (SystemMacOSXOrLater() && (left != 0 || right != 0)) {
            if (left < kMinVolume)
                left = kMinVolume;
            if (right < kMinVolume)
                right = kMinVolume;
        }
#endif
        TRACE_ERR_AS(SetDefaultOutputVolume(left | (right << 16)), kSTErrVolumeFailed);
    }
    return err;
}

static SndChannelPtr _ST_NewChannel(void)
{
    SndChannelPtr channel;

    channel = MemoryAllocate(sizeof(SndChannel));
    if (channel != 0)
        channel->qLength = stdQLength;
    return channel;
}

static SndDoubleBufferPtr _ST_NewBuffer(int32_t frames, ULong bytes)
{
    SndDoubleBufferPtr buffer;

    buffer = MemoryAllocate(bytes + kBufferHead);
    if (buffer != 0) {
        buffer->dbNumFrames = frames;
        buffer->dbUserInfo[0] = 0;
#if TARGET_CPU_68K
        buffer->dbUserInfo[0] = (int32_t)LMGetCurrentA5();
#else
        buffer->dbUserInfo[0] = 0;
#endif
        if (gSampleBits == 16)
            MemoryClear(buffer->dbSoundData, bytes);
        else
            MemoryFill(buffer->dbSoundData, (char)0x80, bytes);
        buffer->dbFlags = dbBufferReady;
    }
    return buffer;
}

static pascal void _ST_DoubleBack(SndChannelPtr channel, SndDoubleBufferPtr buffer)
{
#if TARGET_CPU_68K
    int32_t a5 = SetA5(buffer->dbUserInfo[0]);

#endif
    SystemEnterCallback(0);
    _ST_MixerDispatch(buffer->dbSoundData, buffer->dbNumFrames);
    buffer->dbFlags = dbBufferReady;
    SystemLeaveCallback(0);
#if TARGET_CPU_68K
    SetA5(a5);
#endif
}
#else
/* Carbon: an AudioUnit's render callback, CoreAudio and AudioUnit found by name at run time */
#include <Components.h>
#include <CFString.h>

#define kPumpBytes          8192
#define kDefaultRate        44100 /* Hz */
#define kVolumeScale        256.0
#define kVolumeMax          256

/* CoreAudio's and AudioUnit's names, later than these Interfaces */
#define kAudioFormatLinearPCM               'lpcm'
#define kAudioFormatFlagIsBigEndian         0x2
#define kAudioFormatFlagIsSignedInteger     0x4
#define kAudioFormatFlagIsPacked            0x8
#define kAudioHardwareUnknownPropertyError  'who?'
#define kAudioHardwarePropertyDefaultOutputDevice 'dOut'
#define kAudioDevicePropertyPreferredChannelsForStereo 'dch2'
#define kAudioDevicePropertyVolumeScalar    'volm'
#define kAudioUnitType_Output               'auou'
#define kAudioUnitSubType_DefaultOutput     'def '
#define kAudioUnitManufacturer_Apple        'appl'
#define kAudioUnitProperty_StreamFormat     8
#define kAudioUnitProperty_SetRenderCallback 23
#define kAudioUnitScope_Input               1
#define kAudioUnitScope_Output              2
#define kHALOutputParam_Volume              14

typedef struct AudioStreamBasicDescription {
    double mSampleRate;
    ULong mFormatID;
    ULong mFormatFlags;
    ULong mBytesPerPacket;
    ULong mFramesPerPacket;
    ULong mBytesPerFrame;
    ULong mChannelsPerFrame;
    ULong mBitsPerChannel;
    ULong mReserved;
} AudioStreamBasicDescription;

typedef struct AudioBuffer {
    ULong mNumberChannels;
    ULong mDataByteSize;
    void *mData;
} AudioBuffer;

typedef struct AudioBufferList {
    ULong mNumberBuffers;
    AudioBuffer mBuffers[1];
} AudioBufferList;

typedef struct AURenderCallbackStruct {
    void *inputProc;
    void *inputProcRefCon;
} AURenderCallbackStruct;

typedef struct SoundPump {
    AudioStreamBasicDescription format;
    ULong used;
    ULong size;
    ULong spare[2]; /* stand-in: only the size and the place are known */
    void *data;
} SoundPump;

ComponentInstance gOutputUnit;
SoundPump gMixerBuffer;
SoundPump gOutputBuffer;
unsigned char gPumpCreated;
int32_t (*gAudioUnitInitialize)(ComponentInstance unit);
int32_t (*gAudioUnitUninitialize)(ComponentInstance unit);
int32_t (*gAudioUnitGetPropertyInfo)(ComponentInstance unit, ULong id, ULong scope, ULong element,
                                     ULong *size, unsigned char *writable);
int32_t (*gAudioUnitGetProperty)(ComponentInstance unit, ULong id, ULong scope, ULong element, void *data,
                                 ULong *size);
int32_t (*gAudioUnitSetProperty)(ComponentInstance unit, ULong id, ULong scope, ULong element,
                                 const void *data, ULong size);
int32_t (*gAudioOutputUnitStart)(ComponentInstance unit);
int32_t (*gAudioOutputUnitStop)(ComponentInstance unit);
int32_t (*gAudioUnitGetParameter)(ComponentInstance unit, ULong id, ULong scope, ULong element, float *value);
int32_t (*gAudioUnitSetParameter)(ComponentInstance unit, ULong id, ULong scope, ULong element, float value,
                                  ULong offset);
int32_t (*gAudioHardwareGetProperty)(ULong id, ULong *size, void *data);
int32_t (*gAudioDeviceGetProperty)(ULong device, ULong channel, unsigned char input, ULong id, ULong *size,
                                   void *data);
int32_t (*gAudioDeviceSetProperty)(ULong device, const void *when, ULong channel, unsigned char input,
                                   ULong id, ULong size, const void *data);
int32_t (*gAudioDeviceGetPropertyInfo)(ULong device, ULong channel, unsigned char input, ULong id,
                                       ULong *size, unsigned char *writable);

void _ST_DisposeSoundPump(void);
int32_t _ST_LoadMachOSymbols(void);
int32_t _ST_GetDefaultAU(ComponentInstance *unit);
int32_t _ST_MatchAUFormats(ComponentInstance *unit, AudioStreamBasicDescription *format, ULong element);
int32_t _ST_SetCallback(ComponentInstance *unit, void *proc, void *refcon, ULong element);
int32_t _ST_CoreBufferCallBack(void *refcon, void *flags, void *when, ULong bus, ULong frames,
                               AudioBufferList *buffers);

int32_t _ST_CreateSoundPump(void)
{
    int32_t err;
    ULong size;
    AudioStreamBasicDescription format;

    err = 0;
    size = 0;
    format.mSampleRate = gSampleRate != 0 ? gSampleRate / 65536.0 : kDefaultRate;
#if NOVA_VER > 10009
    format.mFormatFlags = kAudioFormatFlagIsSignedInteger | kAudioFormatFlagIsPacked;
#endif
    format.mFormatID = kAudioFormatLinearPCM;
    format.mFormatFlags = kAudioFormatFlagIsBigEndian | kAudioFormatFlagIsSignedInteger
                          | kAudioFormatFlagIsPacked;
    format.mBytesPerPacket = 4;
    format.mFramesPerPacket = 1;
    format.mBytesPerFrame = 4;
    format.mChannelsPerFrame = 2;
    format.mBitsPerChannel = 16;
    format.mReserved = 0;
    THROW_IF(_ST_LoadMachOSymbols() != 0, kSTErrNoDriver);
    THROW_IF(_ST_GetDefaultAU(&gOutputUnit) != 0, kSTErrNoDevice);
    THROW_IF(_ST_MatchAUFormats(&gOutputUnit, &gOutputBuffer.format, 0) != 0, kSTErrUnexpected);
    THROW_IF(gAudioUnitSetProperty(gOutputUnit, kAudioUnitProperty_StreamFormat, kAudioUnitScope_Input, 0,
                                   &format, sizeof(format)) != 0, kSTErrUnexpected);
    size = sizeof(format);
    THROW_IF(gAudioUnitGetProperty(gOutputUnit, kAudioUnitProperty_StreamFormat, kAudioUnitScope_Input, 0,
                                   &format, &size) != 0, kSTErrUnexpected);
    gOutputBuffer.format = format;
    gMixerBuffer.data = MemoryAllocate(kPumpBytes);
    gMixerBuffer.size = kPumpBytes;
    gMixerBuffer.used = 0;
    gOutputBuffer.data = MemoryAllocate(kPumpBytes);
    gOutputBuffer.size = kPumpBytes;
    gOutputBuffer.used = 0;
    THROW_IF(gAudioUnitInitialize(gOutputUnit) != 0, kSTErrUnexpected);
    THROW_IF(_ST_SetCallback(&gOutputUnit, _MacOSCreateMachOWrapper(_ST_CoreBufferCallBack), 0, 0) != 0,
             kSTErrUnexpected);
    THROW_IF(gAudioOutputUnitStart(gOutputUnit) != 0, kSTErrUnexpected);
    if (SystemMacOSXOrLater()) {
        _MacOSRemovePatches();
        THROW_ERR(_MacOSInstallPatches());
    }
    gPumpCreated = 1;
done:
    if (err != 0)
        _ST_DisposeSoundPump(); /* BUG: also when nothing is open: calls through 0 */
    return err;
}

void _ST_DisposeSoundPump(void)
{
    gAudioOutputUnitStop(gOutputUnit);
    gAudioUnitUninitialize(gOutputUnit);
    CloseComponent(gOutputUnit);
    MemoryDeallocate(gMixerBuffer.data);
    MemoryDeallocate(gOutputBuffer.data);
}

int32_t _ST_GetCurrentSampleRate(ULong *rate)
{
    if (gPumpCreated)
        *rate = UInt32_To_UFix32(gOutputBuffer.format.mSampleRate);
    else
        *rate = UInt32_To_UFix32(kDefaultRate);
    return 0;
}

int32_t _ST_GetAppVolume(ULong *left, ULong *right, ULong *max)
{
    int32_t err;
    float leftVolume;
    float rightVolume;

    err = 0;
    leftVolume = 0.0f;
    rightVolume = 0.0f;
    THROW_IF(gAudioUnitGetParameter(gOutputUnit, kHALOutputParam_Volume, kAudioUnitScope_Output, 0,
                                    &leftVolume) != 0, kSTErrVolumeFailed);
    THROW_IF(gAudioUnitGetParameter(gOutputUnit, kHALOutputParam_Volume, kAudioUnitScope_Output, 1,
                                    &rightVolume) != 0, kSTErrVolumeFailed);
    *left = kVolumeScale * leftVolume;
    *right = kVolumeScale * rightVolume;
    if (max != 0)
        *max = kVolumeMax;
done:
    return err;
}

int32_t _ST_SetAppVolume(ULong left, ULong right)
{
    int32_t err;
    float leftVolume;
    float rightVolume;

    err = 0;
    leftVolume = left;
    rightVolume = right;
    leftVolume = leftVolume / kVolumeScale;
    rightVolume = rightVolume / kVolumeScale;
    THROW_IF(gAudioUnitSetParameter(gOutputUnit, kHALOutputParam_Volume, kAudioUnitScope_Output, 0,
                                    leftVolume, 0) != 0, kSTErrVolumeFailed);
    THROW_IF(gAudioUnitSetParameter(gOutputUnit, kHALOutputParam_Volume, kAudioUnitScope_Output, 1,
                                    rightVolume, 0) != 0, kSTErrVolumeFailed);
done:
    return err;
}

unsigned char _ST_SupportsSystemVolume(void)
{
    int32_t err;
    int32_t e;
    unsigned char writable;
    ULong size;
    ULong device;
    ULong channels[2] = { 0 };

    err = 0;
    THROW_IF(_ST_LoadMachOSymbols() != 0, kSTErrNoDriver);
    size = sizeof(device);
    THROW_IF(gAudioHardwareGetProperty(kAudioHardwarePropertyDefaultOutputDevice, &size, &device) != 0,
             kSTErrUnexpected);
    size = sizeof(channels);
    TRACE_ERR(gAudioDeviceGetProperty(device, 0, 0, kAudioDevicePropertyPreferredChannelsForStereo, &size,
                                      channels));
    if (err != 0)
        BlockZero(channels, sizeof(channels));
    e = gAudioDeviceGetPropertyInfo(device, channels[0], 0, kAudioDevicePropertyVolumeScalar, 0, &writable);
    THROW_IF(e != kAudioHardwareUnknownPropertyError && e != 0, kSTErrVolumeFailed);
    err = gAudioDeviceGetPropertyInfo(device, channels[1], 0, kAudioDevicePropertyVolumeScalar, 0, &writable);
    if (err != kAudioHardwareUnknownPropertyError) {
        THROW_IF(err != 0, kSTErrVolumeFailed);
    } else {
        size = sizeof(ULong);
        err = 0;
        THROW_IF(gAudioDeviceGetPropertyInfo(device, 0, 0, kAudioDevicePropertyVolumeScalar, 0,
                                             &writable) != 0, kSTErrVolumeFailed);
    }
    THROW_IF(!writable, kSTErrVolumeFailed);
done:
    return err == 0;
}

int32_t _ST_GetSystemVolume(ULong *left, ULong *right, ULong *max)
{
    int32_t err;
    int32_t e;
    float leftVolume;
    float rightVolume;
    ULong device;
    ULong size;
    ULong channels[2] = { 0 };

    err = 0;
    leftVolume = 0.0f;
    rightVolume = 0.0f;
    size = sizeof(device);
    THROW_IF(gAudioHardwareGetProperty(kAudioHardwarePropertyDefaultOutputDevice, &size, &device) != 0,
             kSTErrUnexpected);
    size = sizeof(channels);
    TRACE_ERR(gAudioDeviceGetProperty(device, 0, 0, kAudioDevicePropertyPreferredChannelsForStereo, &size,
                                      channels));
    if (err != 0)
        BlockZero(channels, sizeof(channels));
    size = sizeof(float);
    e = gAudioDeviceGetProperty(device, channels[0], 0, kAudioDevicePropertyVolumeScalar, &size, &leftVolume);
    if (e != kAudioHardwareUnknownPropertyError) {
        THROW_IF(e != 0, kSTErrVolumeFailed);
    } else {
        size = sizeof(float);
        THROW_IF(gAudioDeviceGetProperty(device, 0, 0, kAudioDevicePropertyVolumeScalar, &size,
                                         &leftVolume) != 0, kSTErrVolumeFailed);
    }
    size = sizeof(float);
    err = gAudioDeviceGetProperty(device, channels[1], 0, kAudioDevicePropertyVolumeScalar, &size,
                                  &rightVolume);
    if (err != kAudioHardwareUnknownPropertyError) {
        THROW_IF(err != 0, kSTErrVolumeFailed);
    } else {
        size = sizeof(float);
        err = 0;
        THROW_IF(gAudioDeviceGetProperty(device, 0, 0, kAudioDevicePropertyVolumeScalar, &size,
                                         &rightVolume) != 0, kSTErrVolumeFailed);
    }
    *left = kVolumeScale * leftVolume;
    *right = kVolumeScale * rightVolume;
    if (max != 0)
        *max = kVolumeMax;
done:
    return err;
}

int32_t _ST_SetSystemVolume(ULong left, ULong right)
{
    int32_t err;
    int32_t e;
    ULong size;
    ULong device;
    float leftVolume;
    float rightVolume;
    unsigned char writable;
    ULong channels[2] = { 0 };

    err = 0;
    THROW_IF(_ST_LoadMachOSymbols() != 0, kSTErrNoDriver);
    leftVolume = left;
    rightVolume = right;
    size = sizeof(device);
    leftVolume = leftVolume / kVolumeScale;
    rightVolume = rightVolume / kVolumeScale;
    THROW_IF(gAudioHardwareGetProperty(kAudioHardwarePropertyDefaultOutputDevice, &size, &device) != 0,
             kSTErrUnexpected);
    size = sizeof(channels);
    TRACE_ERR(gAudioDeviceGetProperty(device, 0, 0, kAudioDevicePropertyPreferredChannelsForStereo, &size,
                                      channels));
    if (err != 0)
        BlockZero(channels, sizeof(channels));
    e = gAudioDeviceGetPropertyInfo(device, channels[0], 0, kAudioDevicePropertyVolumeScalar, 0, &writable);
    if (e != kAudioHardwareUnknownPropertyError) {
        THROW_IF(e != 0, kSTErrVolumeFailed);
    } else {
        size = sizeof(float);
        THROW_IF(gAudioDeviceGetPropertyInfo(device, 0, 0, kAudioDevicePropertyVolumeScalar, 0,
                                             &writable) != 0, kSTErrVolumeFailed);
    }
    THROW_IF(!writable, kSTErrVolumeFailed);
    e = gAudioDeviceSetProperty(device, 0, channels[0], 0, kAudioDevicePropertyVolumeScalar, sizeof(float),
                                &leftVolume);
    if (e != kAudioHardwareUnknownPropertyError) {
        THROW_IF(e != 0, kSTErrVolumeFailed);
    } else {
        THROW_IF(gAudioDeviceSetProperty(device, 0, 0, 0, kAudioDevicePropertyVolumeScalar, sizeof(float),
                                         &leftVolume) != 0, kSTErrVolumeFailed);
    }
    err = gAudioDeviceSetProperty(device, 0, channels[1], 0, kAudioDevicePropertyVolumeScalar,
                                  sizeof(float), &rightVolume);
    if (err != kAudioHardwareUnknownPropertyError) {
        THROW_IF(err != 0, kSTErrVolumeFailed);
    } else {
        /* BUG: a retry on the master channel that succeeds still returns 'who?' */
        THROW_IF(gAudioDeviceSetProperty(device, 0, 0, 0, kAudioDevicePropertyVolumeScalar, sizeof(float),
                                         &rightVolume) != 0, kSTErrVolumeFailed);
    }
done:
    return err;
}

int32_t _ST_CoreBufferCallBack(void *refcon, void *flags, void *when, ULong bus, ULong frames,
                               AudioBufferList *buffers)
{
    _ST_MixerDispatch(buffers->mBuffers[0].mData, frames);
    buffers->mNumberBuffers = 1;
    buffers->mBuffers[0].mNumberChannels = 2;
    return 0;
}

int32_t _ST_GetDefaultAU(ComponentInstance *unit)
{
    int32_t err = 0;
    ComponentDescription description;
    Component component;

    description.componentType = kAudioUnitType_Output;
    description.componentSubType = kAudioUnitSubType_DefaultOutput;
    description.componentManufacturer = kAudioUnitManufacturer_Apple;
    description.componentFlags = 0;
    description.componentFlagsMask = 0;
    component = FindNextComponent(0, &description);
    THROW_IF(component == 0, kSTErrNoDevice);
    THROW_IF(OpenAComponent(component, unit) != 0, kSTErrNoDevice);
done:
    return err;
}

int32_t _ST_MatchAUFormats(ComponentInstance *unit, AudioStreamBasicDescription *format, ULong element)
{
    int32_t err = 0;
    ULong size;
    unsigned char writable;

    THROW_IF(gAudioUnitGetPropertyInfo(*unit, kAudioUnitProperty_StreamFormat, kAudioUnitScope_Output, 0,
                                       &size, &writable) != 0, kSTErrUnexpected);
    THROW_IF(gAudioUnitGetProperty(*unit, kAudioUnitProperty_StreamFormat, kAudioUnitScope_Output, 0,
                                   format, &size) != 0, kSTErrUnexpected);
    THROW_IF(gAudioUnitSetProperty(*unit, kAudioUnitProperty_StreamFormat, kAudioUnitScope_Input, element,
                                   format, size) != 0, kSTErrUnexpected);
done:
    return err;
}

int32_t _ST_SetCallback(ComponentInstance *unit, void *proc, void *refcon, ULong element)
{
    int32_t err = 0;
    AURenderCallbackStruct callback;

    BlockZero(&callback, sizeof(callback));
    callback.inputProc = proc;
    callback.inputProcRefCon = refcon;
    TRACE_IF(gAudioUnitSetProperty(*unit, kAudioUnitProperty_SetRenderCallback, kAudioUnitScope_Input,
                                   element, &callback, sizeof(callback)) != 0, kSTErrUnexpected);
    return err;
}

#define LOAD_SYMBOL(pointer, framework, name)                                      \
    if (pointer == 0) {                                                            \
        *(void **)&pointer = _MacOSLoadMachOSymbol(CFSTR(framework), CFSTR(name)); \
        THROW_IF(pointer == 0, kATErrUnsupported);                                 \
    }

int32_t _ST_LoadMachOSymbols(void)
{
    int32_t err = 0;

    LOAD_SYMBOL(gAudioUnitInitialize, "AudioUnit.framework", "AudioUnitInitialize")
    LOAD_SYMBOL(gAudioUnitUninitialize, "AudioUnit.framework", "AudioUnitUninitialize")
    LOAD_SYMBOL(gAudioOutputUnitStart, "AudioUnit.framework", "AudioOutputUnitStart")
    LOAD_SYMBOL(gAudioOutputUnitStop, "AudioUnit.framework", "AudioOutputUnitStop")
    LOAD_SYMBOL(gAudioUnitGetParameter, "AudioUnit.framework", "AudioUnitGetParameter")
    LOAD_SYMBOL(gAudioUnitSetParameter, "AudioUnit.framework", "AudioUnitSetParameter")
    LOAD_SYMBOL(gAudioUnitGetPropertyInfo, "AudioUnit.framework", "AudioUnitGetPropertyInfo")
    LOAD_SYMBOL(gAudioUnitGetProperty, "AudioUnit.framework", "AudioUnitGetProperty")
    LOAD_SYMBOL(gAudioUnitSetProperty, "AudioUnit.framework", "AudioUnitSetProperty")
    LOAD_SYMBOL(gAudioHardwareGetProperty, "CoreAudio.framework", "AudioHardwareGetProperty")
    LOAD_SYMBOL(gAudioDeviceSetProperty, "CoreAudio.framework", "AudioDeviceSetProperty")
    LOAD_SYMBOL(gAudioDeviceGetProperty, "CoreAudio.framework", "AudioDeviceGetProperty")
    LOAD_SYMBOL(gAudioDeviceGetPropertyInfo, "CoreAudio.framework", "AudioDeviceGetPropertyInfo")
done:
    return err;
}
#endif
