// COMPILE: -opt level=4,intrinsics,noieeefp -inline auto -align 4 -Cpp_exceptions off -proc pentium4 -lang c++ -bool off -str pool
// COMPILE-WHY: BurgerLib's line
/* BurgerLib SnSoundManager */

#include <stddef.h>
#include <string.h>

#include "burgertypes.h"
#include "burger.h"
#include "burgerplat.h"
#include "gameutil.h"
#include "win32.h"
#include "burgerdsound.h"
#include "endianswap.h"

#ifdef __cplusplus
extern "C" {
#endif

ULong BurgerVoiceCount = 0x20;                   /* 0x00578670 */
Word MusicVolume = 255;                          /* 0x00578674 */
Word SystemState = 3;                            /* 0x00578678 */
static Word8 ExitProc;

#define kSecondaryFlag      2

PrivSound_t BurgerSamples[kMaxVoices + 1];       /* 0x0086e8c8 */
IDirectSound *MyDirectSoundDevice;               /* 0x0086fff8 */

// FUNCTION: EVNOVA 0x004fc3f0
void KillSoundPlayer(void)
{
    ULong i;

    i = 0;
    do {
        StopASound(i | SOUND_COOKIE);
        ++i;
    } while (i < BurgerVoiceCount);
    BurgerSndKillProcs[2] = 0;
    BurgerSndExitIn = BurgerSndExitIn & ~kSecondaryFlag;
    KillDigitalDriver();
}

#define kExtendedSign   0x8000                   /* sign bit of the 80-bit exponent word */
#define kExponentRebias 0x3c00                   /* 16383 - 1023: extended to double bias */
#define kExponentMask   0x7ff
#define kExplicitOne    0x7f                     /* drops the extended's explicit integer bit */

/* an AIFF 80-bit big-endian extended to a double */
// FUNCTION: EVNOVA 0x004fc430
double ConvertAiffExtended(const void *Input)
{
    Word Sign;
    Word8 *Out;
    double Result;
    Word Exponent;
    Word Value;
    Word i;

    Out = (Word8 *)&Result;
    Exponent = (((const Word8 *)Input)[0] << 8) | ((const Word8 *)Input)[1];
    Sign = Exponent & kExtendedSign;
    Exponent = (Exponent - kExponentRebias) & kExponentMask;
    Out[7] = (Exponent >> 4);
    Out[6] = (Exponent << 4);
    if (Sign)
        Out[7] |= 0x80;
    i = 2;
    do {
        Value = ((const Word8 *)Input)[i];
        if (i == 2)
            Value &= kExplicitOne;
        Out[8 - i] |= (Value >> 3);
        if (i != 8)
            Out[7 - i] = (Value << 5);
    } while (++i < 8);
    return Result;
}

// FUNCTION: EVNOVA 0x004fc4e0
int32_t SoundIterator(SoundProc proc, void *data, int32_t cookie, int32_t firstOnly)
{
    PrivSound_t *sound;
    ULong count;
    int32_t result;

    result = 0;
    sound = BurgerSamples;
    if ((cookie & SOUND_COOKIE) != 0) {
        cookie &= ~SOUND_COOKIE;
        if (cookie < BurgerVoiceCount)
            result = proc(&sound[cookie], data);
    } else {
        for (count = BurgerVoiceCount; count != 0; count--) {
            if (sound->SampleResource == cookie) {
                result = proc(sound, data);
                if (firstOnly != 0)
                    break;
            }
            sound++;
        }
    }
    return result;
}

#define kVocSignature     "Creative Voice File\x1a"
#define kVocSignatureLen  0x14

#define kRiff   0x46464952UL                     /* 'RIFF' */
#define kWave   0x45564157UL                     /* 'WAVE' */
#define kData   0x61746164UL                     /* 'data' */
#define kForm   0x4d524f46UL                     /* 'FORM' */
#define kAiff   0x46464941UL                     /* 'AIFF' */
#define kAifc   0x43464941UL                     /* 'AIFC' */
#define kComm   0x434f4d4dUL                     /* 'COMM' */
#define kSsnd   0x53534e44UL                     /* 'SSND' */
#define kMac3   0x3343414dUL                     /* 'MAC3' */
#define kMac6   0x3643414dUL                     /* 'MAC6' */
#define kOggS   0x5367674fUL                     /* 'OggS' */

typedef struct WavHeader_t {
    ULong szRIFF;
    ULong dwFormatLength;
    ULong szWAVE;
    ULong szFMT;
    ULong dwWaveFormatLength;                    /* what follows it, 16 or more */
    unsigned short wFormatTag;
    unsigned short wChannels;
    ULong dwSamplesPerSec;
    ULong dwAvgBytesPerSec;
    unsigned short wBlockAlign;
    unsigned short wBitsPerSample;
    unsigned short wExtSize;                     /* this one and the next: ADPCM only */
    unsigned short wSamplesPerBlock;
} WavHeader_t;

typedef struct WavData_t {
    ULong DataASCII;
    ULong DataLength;
    Word8 Data[1];
} WavData_t;

typedef struct AIFFCommon_t {
    ULong CommASCII;
    ULong ChunkLength;
    unsigned short NumChannels;
    ULong NumSampleFrames;                       /* BUG: aligned from win 1.0.9 on, what follows is read two bytes too far */
    unsigned short SampleSize;
    Word8 SampleRate[10];                        /* an 80-bit extended */
    ULong CompressionType;                       /* AIFC only */
} AIFFCommon_t;

typedef struct AIFFSsnd_t {
    ULong SsndASCII;
    ULong ChunkLength;
    ULong Offset;
    ULong BlockSize;
    Word8 Data[1];
} AIFFSsnd_t;

typedef struct VOCHeader_t {
    char NameASCII[20];
    unsigned short Offset;                       /* of the first chunk */
    unsigned short Version;
    unsigned short Checksum;
} VOCHeader_t;

typedef struct VOCSoundData9_t {
    Word8 ChunkType;
    Word8 LengthLo;
    unsigned short LengthHi;
    ULong SampleRate;
    Word8 BitsPerSample;
    Word8 Channels;
    unsigned short Compression;
    Word8 Reserved[4];
    Word8 Data[1];
} VOCSoundData9_t;

#define kMinRiff   0x2c
#define kMinForm   0x0c
#define kMinOgg    0x2c
#define kVocStereo 9                             /* the chunk type of VOCSoundData9_t */

/* the chunk of that name, or 0 */
static __inline Word8 *FindIffChunk(Word8 *Input, ULong Length, ULong Name)
{
    ULong step;
    char text[5];

    if (Length >= 0x14) {
        step = kMinForm;
        Name = SwapULong(Name);
        do {
            Length -= step;
            Input += step;
            if (*(ULong *)Input == Name)
                return Input;
            step = (SwapULong(*(ULong *)(Input + 4)) + 9) & ~1UL;
        } while (step < Length);
    }
    *(ULong *)text = Name;
    text[4] = 0;
    NonFatal("IFF Chunk %s was not found\n", text);
    return 0;
}

/* the same with the parameters swapped; ParseSoundFileImage uses both */
static __inline Word8 *FindSoundChunk(Word8 *Input, ULong Name, ULong Length)
{
    ULong step;
    char text[5];

    if (Length >= 0x14) {
        step = kMinForm;
        Name = SwapULong(Name);
        do {
            Length -= step;
            Input += step;
            if (*(ULong *)Input == Name)
                return Input;
            step = (SwapULong(*(ULong *)(Input + 4)) + 9) & ~1UL;
        } while (step < Length);
    }
    *(ULong *)text = Name;
    text[4] = 0;
    NonFatal("IFF Chunk %s was not found\n", text);
    return 0;
}

// FUNCTION: EVNOVA 0x004fc570
Word ParseSoundFileImage(RawSound_t *Output, Word8 *Input, ULong Length)
{
    ULong channels;
    ULong frames;
    float rate;
    int32_t failed;

    FastMemSet(Output, 0, sizeof(RawSound_t));
    failed = 1;

    if (Length >= kMinRiff && ((ULong *)Input)[0] == kRiff && ((ULong *)Input)[2] == kWave) {
        WavData_t *chunk = (WavData_t *)(Input + ((WavHeader_t *)Input)->dwWaveFormatLength +
                                         offsetof(WavHeader_t, wFormatTag));
        if (chunk->DataASCII != kData)
            chunk = (WavData_t *)((Word8 *)chunk + chunk->DataLength + offsetof(WavData_t, Data));

        Output->SoundLength = chunk->DataLength;
        Output->SoundPtr = chunk->Data;
        Output->SampleRate = ((WavHeader_t *)Input)->dwSamplesPerSec;
        channels = ((WavHeader_t *)Input)->wChannels;

        switch (((WavHeader_t *)Input)->wFormatTag) {
        case WAVE_FORMAT_PCM:
        default:
            if (((WavHeader_t *)Input)->wBitsPerSample == 8)
                Output->DataType = SOUNDTYPEBYTE;
            else
                Output->DataType = SOUNDTYPELSHORT;
            failed = 0;
            break;
        case WAVE_FORMAT_ADPCM:
            if (((WavHeader_t *)Input)->wBitsPerSample != 4)
                break;
            Output->DataType = SOUNDTYPEADPCM;
            Output->Extra1 = Output->SoundLength;
            Output->Extra2 = ((WavHeader_t *)Input)->wSamplesPerBlock;
            Output->Extra3 = ((WavHeader_t *)Input)->wBlockAlign;
            Output->SoundLength = (Output->Extra1 / Output->Extra3) * Output->Extra2 * channels;
            /* a last, short block, less its header */
            Output->SoundLength +=
                (Output->Extra1 - (Output->Extra1 / Output->Extra3) * Output->Extra3 - channels * 6) * channels;
            Output->SoundLength <<= 1;
            failed = 0;
            break;
        case WAVE_FORMAT_ALAW:
            if (((WavHeader_t *)Input)->wBitsPerSample != 8)
                break;
            Output->DataType = SOUNDTYPEALAW;
            Output->Extra1 = Output->SoundLength;
            Output->SoundLength <<= 1;
            failed = 0;
            break;
        case WAVE_FORMAT_MULAW:
            if (((WavHeader_t *)Input)->wBitsPerSample != 8)
                break;
            Output->DataType = SOUNDTYPEULAW;
            Output->Extra1 = Output->SoundLength;
            Output->SoundLength <<= 1;
            failed = 0;
            break;
        }

        if (channels == 2)
            Output->DataType |= SOUNDTYPESTEREO;

    } else if (Length >= kMinForm && ((ULong *)Input)[0] == kForm
               && (((ULong *)Input)[2] == kAiff || ((ULong *)Input)[2] == kAifc)) {
        AIFFCommon_t *comm = (AIFFCommon_t *)FindIffChunk(Input, Length, kComm);
        if (comm != 0) {
            AIFFSsnd_t *ssnd = (AIFFSsnd_t *)FindSoundChunk(Input, kSsnd, Length);
            if (ssnd != 0) {
                Output->SoundPtr = ssnd->Data;
                Output->SoundLength = SwapULong(ssnd->ChunkLength) - 8;
                Output->SampleRate = (int32_t)ConvertAiffExtended(comm->SampleRate);
                if (SwapShort(comm->SampleSize) == 8)
                    Output->DataType = SOUNDTYPECHAR;
                else
                    Output->DataType = SOUNDTYPEBSHORT;
                if (((ULong *)Input)[2] == kAifc) {
                    if (comm->CompressionType == kMac6) {
                        Output->DataType = SOUNDTYPEMACE6;
                        Output->Extra1 = Output->SoundLength;
                        Output->SoundLength *= 6;
                    } else if (comm->CompressionType == kMac3) {
                        Output->DataType = SOUNDTYPEMACE3;
                        Output->Extra1 = Output->SoundLength;
                        Output->SoundLength *= 3;
                    } else {
                        return 1;
                    }
                }
                if (SwapShort(comm->NumChannels) == 2) {
                    Output->DataType |= SOUNDTYPESTEREO;
                    Output->DataType &= 0xffff;
                }
                failed = 0;
            }
        }

    /* BUG: the checksum of a .VOC file is ~Version + 0x1234, so none passes */
    } else if (Length >= sizeof(VOCHeader_t) + sizeof(VOCSoundData9_t)
               && memcmp(((VOCHeader_t *)Input)->NameASCII, kVocSignature, kVocSignatureLen) == 0
               && ((VOCHeader_t *)Input)->Version == ((VOCHeader_t *)Input)->Checksum + 0x1234) {
        VOCSoundData9_t *block = (VOCSoundData9_t *)(Input + ((VOCHeader_t *)Input)->Offset);
        if (block->ChunkType == kVocStereo) {
            Output->SoundPtr = block->Data;
            Output->SoundLength = (block->LengthHi << 8) + block->LengthLo - 0xc;
            Output->SampleRate = block->SampleRate;
            if (block->BitsPerSample == 8)
                Output->DataType = SOUNDTYPECHAR;
            else
                Output->DataType = SOUNDTYPELSHORT;
            if (block->Channels == 2)
                Output->DataType |= SOUNDTYPESTEREO;
            failed = 0;
        }

    } else if (Length >= kMinOgg && ((ULong *)Input)[0] == kOggS) {
        Output->DataType = SOUNDTYPEOGG;
        Output->SoundPtr = Input;
        Output->SoundLength = -1;
        Output->SampleRate = ((ULong *)Input)[0x28 / 4];
        if (Input[0x27] == 2)
            Output->DataType |= SOUNDTYPESTEREO;
        failed = 0;
    }

    if (failed == 0) {
        frames = Output->SoundLength;
        if ((Output->DataType & SOUNDTYPESTEREO) != 0)
            frames >>= 1;
        switch (Output->DataType & 0xff) {
        case SOUNDTYPELSHORT:
        case SOUNDTYPEBSHORT:
            frames >>= 1;
        }
        if (frames != 0) {
            Output->SampleCount = frames;
            rate = Output->SampleRate;
            if (rate)
                Output->TimeInSeconds = frames / rate;
        }
    }
    return failed;
}

#ifdef __cplusplus
}
#endif
