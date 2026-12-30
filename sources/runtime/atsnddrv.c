// COMPILE: -opt level=2,speed -enum min -align 8 -Cpp_exceptions off
// COMPILER: mwccsym2 2.4.7 build 335 + MSL 2001
// COMPILE-WHY: the line of AmbrosiaTools' sound part
/* the sound output: DirectSound with one looping buffer, or waveOut with two, filled by a thread */

#include "burgertypes.h"
#include "burger.h"
#include "win32.h"
#include "ambrosia.h"
#include "burgerdsound.h"
#include "burgerchan.h"
#include "atfilestr.h"

IDirectSound *gDirectSound;                    /* 0x008700ec */
IDirectSoundBuffer *gDirectSoundPrimary;       /* 0x0086ffa4 */
IDirectSoundBuffer *gMixBuffer;                /* 0x00870ddc */
HANDLE gMixerThread;                           /* 0x00870194 */
HWAVEOUT gWaveOut;                             /* 0x0087014c */
HANDLE gMixerEvent;                            /* 0x0087006c a waveOut buffer is done */
WAVEHDR gWaveBlocks[2];                        /* 0x0086d8c0 */

#define kBufferDescV1               20 /* DirectX 1's DSBUFFERDESC, which ends before the 3D algorithm */
#define kDSVolumeRange              10000
#define kWaveVolumeMax              0xffff
#define kRate44k                    (44100UL << kFixedShift)
#define kRate22k                    (22050UL << kFixedShift)
#define kRate11k                    (11025UL << kFixedShift)

DWORD __stdcall _ST_PumpThread(void *param);

// FUNCTION: EVNOVA 0x00507300
int32_t _ST_CreateSoundPump(void)
{
    int32_t err;
    ULong threadId;
    WAVEFORMATEX format;
    DSBUFFERDESC desc;

    err = 0;
    threadId = 0;
    if (gDirectSoundCreate != 0) {
        err = ((DirectSoundCreateProc)gDirectSoundCreate)(0, &gDirectSound, 0);
        if (err != 0) {
            gDirectSound = 0;
            err = 0;
        }
    }

    MemoryClear(&format, sizeof(format));
    format.wFormatTag = WAVE_FORMAT_PCM;
    format.nChannels = gNumChannels;
    format.nSamplesPerSec = UFix32_To_UInt32(gSampleRate);
    format.wBitsPerSample = gSampleBits;
    format.nBlockAlign = format.nChannels * format.wBitsPerSample / 8;
    format.nAvgBytesPerSec = format.nBlockAlign * format.nSamplesPerSec;
    format.cbSize = 0;

    if (gDirectSound != 0) {
        HWND window;

        THROW_IF((window = _PlatformGetWindow()) == 0, kSTErrUnexpected);
        THROW_ERR_AS(gDirectSound->vtbl->SetCooperativeLevel(gDirectSound, window, DSSCL_PRIORITY),
                     kSTErrUnexpected);

        MemoryClear(&desc, sizeof(desc));
        desc.dwSize = kBufferDescV1;
        desc.dwFlags = DSBCAPS_PRIMARYBUFFER | DSBCAPS_CTRLVOLUME | DSBCAPS_STICKYFOCUS;
        desc.dwBufferBytes = 0;
        desc.lpwfxFormat = 0;
        THROW_ERR_AS(gDirectSound->vtbl->CreateSoundBuffer(gDirectSound, &desc, &gDirectSoundPrimary, 0),
                     kSTErrUnexpected);
        THROW_ERR_AS(gDirectSoundPrimary->vtbl->SetFormat(gDirectSoundPrimary, &format), kSTErrUnexpected);

        MemoryClear(&desc, sizeof(desc));
        desc.dwSize = kBufferDescV1;
        desc.dwFlags = DSBCAPS_GETCURRENTPOSITION2 | DSBCAPS_STICKYFOCUS;
        desc.dwBufferBytes = gBytesPerBuffer;
        desc.lpwfxFormat = &format;
        THROW_ERR_AS(gDirectSound->vtbl->CreateSoundBuffer(gDirectSound, &desc, &gMixBuffer, 0),
                     kSTErrUnexpected);

        THROW_IF_AS((gMixerThread = CreateThread(0, kThreadStack, _ST_PumpThread, 0, 0, &threadId)) == 0,
            GetLastError(), kATErrNoMemory);
        THROW_IF_AS(SetThreadPriority(gMixerThread, THREAD_PRIORITY_TIME_CRITICAL) == 0, GetLastError(),
                    kATErrUnexpected);
        THROW_ERR_AS(gMixBuffer->vtbl->Play(gMixBuffer, 0, 0, DSBPLAY_LOOPING), kSTErrUnexpected);
    } else {
        MemoryClear(gWaveBlocks, sizeof(gWaveBlocks));
        THROW_IF_AS((gMixerEvent = CreateEventA(0, 0, 0, 0)) == 0, GetLastError(), kATErrNoMemory);
        THROW_ERR(waveOutOpen(&gWaveOut, WAVE_MAPPER, &format, (ULong)gMixerEvent, 0,
                        CALLBACK_EVENT));

        gWaveBlocks[0].dwBufferLength = gBytesPerBuffer;
        THROW_IF((gWaveBlocks[0].lpData = MemoryAllocate(gBytesPerBuffer)) == 0, kATErrNoMemory);
        gWaveBlocks[1].dwBufferLength = gBytesPerBuffer;
        THROW_IF((gWaveBlocks[1].lpData = MemoryAllocate(gBytesPerBuffer)) == 0, kATErrNoMemory);

        THROW_IF_AS((gMixerThread = CreateThread(0, kThreadStack, _ST_PumpThread, 0, 0, &threadId)) == 0,
            GetLastError(), kATErrNoMemory);
        THROW_IF_AS(SetThreadPriority(gMixerThread, THREAD_PRIORITY_TIME_CRITICAL) == 0, GetLastError(),
                    kATErrUnexpected);
        SetEvent(gMixerEvent);
        SetEvent(gMixerEvent);
    }
done:
    return err;
}

// FUNCTION: EVNOVA 0x005076a0
void _ST_DisposeSoundPump(void)
{
    if (gDirectSound != 0) {
        if (gMixBuffer != 0)
            gMixBuffer->vtbl->Stop(gMixBuffer);
        if (gMixerThread != 0)
            SuspendThread(gMixerThread);
        if (gMixBuffer != 0) {
            gMixBuffer->vtbl->Release(gMixBuffer);
            gMixBuffer = 0;
        }
        if (gDirectSoundPrimary != 0) {
            gDirectSoundPrimary->vtbl->Release(gDirectSoundPrimary);
            gDirectSoundPrimary = 0;
        }
        gDirectSound->vtbl->Release(gDirectSound);
        gDirectSound = 0;
    }

    if (gWaveOut != 0) {
        waveOutReset(gWaveOut);
        if (gWaveBlocks[0].dwFlags & WHDR_PREPARED)
            waveOutUnprepareHeader(gWaveOut, &gWaveBlocks[0], sizeof(WAVEHDR));
        if (gWaveBlocks[0].lpData != 0) {
            MemoryDeallocate(gWaveBlocks[0].lpData);
            gWaveBlocks[0].lpData = 0;
        }
        if (gWaveBlocks[1].dwFlags & WHDR_PREPARED)
            waveOutUnprepareHeader(gWaveOut, &gWaveBlocks[1], sizeof(WAVEHDR));
        if (gWaveBlocks[1].lpData != 0) {
            MemoryDeallocate(gWaveBlocks[1].lpData);
            gWaveBlocks[1].lpData = 0;
        }
        waveOutClose(gWaveOut);
        gWaveOut = 0;
    }

    if (gMixerThread != 0) {
        TerminateThread(gMixerThread, 0);
        gMixerThread = 0;
    }
    if (gMixerEvent != 0) {
        CloseHandle(gMixerEvent);
        gMixerEvent = 0;
    }
}

/* the best rate of the default device in 16-bit stereo, 16.16; 44 kHz only through DirectSound */
// FUNCTION: EVNOVA 0x00507820
int32_t _ST_GetCurrentSampleRate(ULong *rate)
{
    WAVEOUTCAPSA caps;
    int32_t err;

    err = 0;
    THROW_ERR_AS(waveOutGetDevCapsA(WAVE_MAPPER, &caps, sizeof(caps)), kSTErrUnexpected);
    if ((caps.dwFormats & WAVE_FORMAT_4S16) != 0 && gDirectSoundCreate != 0)
        *rate = kRate44k;
    else if ((caps.dwFormats & WAVE_FORMAT_2S16) != 0)
        *rate = kRate22k;
    else if ((caps.dwFormats & WAVE_FORMAT_1S16) != 0)
        *rate = kRate11k;
    else
        THROW(kSTErrNoDevice);
done:
    return err;
}

#if NOVA_VER <= 10008
// WIN106: 0x0050d7e0
int32_t _ST_GetSystemVolume(ULong *left, ULong *right, ULong *max)
#else
// FUNCTION: EVNOVA 0x005078a0
int32_t _ST_GetAppVolume(ULong *left, ULong *right, ULong *max)
#endif
{
    int32_t err;
    WAVEOUTCAPSA caps;
    ULong volume;

    err = 0;
    *left = 0;
    *right = 0;
    if (max != 0)
        *max = 0;

    if (gDirectSound != 0) {
        THROW_ERR_AS(gDirectSoundPrimary->vtbl->GetVolume(gDirectSoundPrimary, (int32_t *)&volume),
                     kSTErrVolumeFailed);
        *right = volume + kDSVolumeRange;
        *left = *right;
        if (max != 0)
            *max = kDSVolumeRange;
    } else if (gWaveOut != 0) {
        MemoryClear(&caps, sizeof(caps));
        THROW_ERR_AS(waveOutGetDevCapsA((ULong)gWaveOut, &caps, sizeof(caps)), kSTErrUnexpected);
        THROW_ERR_AS(waveOutGetVolume(gWaveOut, &volume), kSTErrVolumeFailed);
        if ((caps.dwSupport & WAVECAPS_LRVOLUME) != 0) {
            *left = volume & kWaveVolumeMax;
            *right = (volume >> 16) & kWaveVolumeMax;
            if (max != 0)
                *max = kWaveVolumeMax;
        } else {
            *left = volume & kWaveVolumeMax;
            *right = volume & kWaveVolumeMax;
            if (max != 0)
                *max = kWaveVolumeMax;
        }
    }
done:
    return err;
}

#if NOVA_VER <= 10008
// WIN106: 0x0050d910
int32_t _ST_SetSystemVolume(ULong left, ULong right)
#else
// FUNCTION: EVNOVA 0x005079f0
int32_t _ST_SetAppVolume(ULong left, ULong right)
#endif
{
    int32_t err;
    ULong volume;
    WAVEOUTCAPSA caps;

    err = 0;
    if (gDirectSound != 0) {
        if (left > kDSVolumeRange)
            left = kDSVolumeRange;
        if (right > kDSVolumeRange)
            right = kDSVolumeRange;
        volume = (left + right) / 2;
        THROW_ERR_AS(gDirectSoundPrimary->vtbl->SetVolume(gDirectSoundPrimary, volume - kDSVolumeRange),
                     kSTErrVolumeFailed);
    } else if (gWaveOut != 0) {
        if (left > kWaveVolumeMax)
            left = kWaveVolumeMax;
        if (right > kWaveVolumeMax)
            right = kWaveVolumeMax;
        MemoryClear(&caps, sizeof(caps));
        THROW_ERR_AS(waveOutGetDevCapsA((ULong)gWaveOut, &caps, sizeof(caps)), kSTErrUnexpected);
        if ((caps.dwSupport & WAVECAPS_LRVOLUME) != 0)
            volume = right << 16 | left;
        else
            volume = (left + right) / 2;
        THROW_ERR_AS(waveOutSetVolume(gWaveOut, volume), kSTErrVolumeFailed);
    }
done:
    return err;
}

#if NOVA_VER > 10008
// FUNCTION: EVNOVA 0x00507ae0
unsigned char _ST_SupportsSystemVolume(void)
{
    return 1;
}

// FUNCTION: EVNOVA 0x00507af0
int32_t _ST_GetSystemVolume(ULong *left, ULong *right, ULong *max)
{
    return _ST_GetAppVolume(left, right, max);
}

// FUNCTION: EVNOVA 0x00507b10
int32_t _ST_SetSystemVolume(ULong left, ULong right)
{
    return _ST_SetAppVolume(left, right);
}
#endif

// FUNCTION: EVNOVA 0x00507b30
DWORD __stdcall _ST_PumpThread(void *param)
{
    int32_t which;
    ULong play;
    ULong write;
    ULong shift;
    void *p1;
    WAVEHDR *hdr;
    ULong cursor;
    ULong length;
    void *p2;
    ULong n1;
    ULong n2;
    char *data;

    which = 0;
    shift = 0;
    cursor = 0;
    if (gNumChannels == 2)
        shift++;
    if (gSampleBits == 16)
        shift++;

    if (gDirectSound != 0) {
        while (1) {
            Sleep(gDurationBuffer / 2);
            if (gMixBuffer->vtbl->GetCurrentPosition(gMixBuffer, &play, &write) != 0)
                play = 0;
            if (cursor < play)
                length = play - cursor;
            else
                length = gBytesPerBuffer - (cursor - play);
            while (gMixBuffer->vtbl->Lock(gMixBuffer, cursor, length, &p1, &n1,
                                            &p2, &n2, 0) != 0) {
                gMixBuffer->vtbl->Restore(gMixBuffer);
                gMixBuffer->vtbl->Play(gMixBuffer, 0, 0, DSBPLAY_LOOPING);
            }
            if (p1 != 0 && n1 != 0)
                _ST_MixerDispatch(p1, n1 >> shift);
            if (p2 != 0 && n2 != 0)
                _ST_MixerDispatch(p2, n2 >> shift);
            gMixBuffer->vtbl->Unlock(gMixBuffer, p1, n1, p2, n2);
            cursor += length;
            if (cursor >= gBytesPerBuffer)
                cursor -= gBytesPerBuffer;
        }
    }

    while (1) {
        hdr = &gWaveBlocks[which];
        which = 1 - which;
        if ((hdr->dwFlags & WHDR_DONE) == 0)
            WaitForSingleObject(gMixerEvent, INFINITE);
        data = hdr->lpData;
        if (hdr->dwFlags & WHDR_PREPARED)
            waveOutUnprepareHeader(gWaveOut, hdr, sizeof(WAVEHDR));
        _ST_MixerDispatch(data, gSamplesPerBuffer);
        MemoryClear(hdr, sizeof(WAVEHDR));
        hdr->lpData = data;
        hdr->dwBufferLength = gBytesPerBuffer;
        waveOutPrepareHeader(gWaveOut, hdr, sizeof(WAVEHDR));
        waveOutWrite(gWaveOut, hdr, sizeof(WAVEHDR));
    }
}
