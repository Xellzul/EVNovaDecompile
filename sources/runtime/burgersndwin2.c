// COMPILE: -opt level=4,intrinsics,noieeefp -inline auto -align 4 -Cpp_exceptions off -proc pentium4 -lang c++ -bool off -str pool
// COMPILE-WHY: BurgerLib's line
/* BurgerLib SnWinCode: DirectSound's start, stop and voice polling */

#include "burgertypes.h"
#include "burger.h"
#include "gameutil.h"
#include "win32.h"
#include "burgerdsound.h"
#if NOVA_VER <= 10006
#include <string.h>
#include "player.h"
#endif

#ifdef __cplusplus
extern "C" {
#endif

static HINSTANCE DirectSoundInstance;            /* 0x0086cb18 */
static void *DirectSoundProcPtr;                 /* 0x0086cb1c */

// FUNCTION: EVNOVA 0x0052c950
static int32_t IsIt(PrivSound_t *sound, void *data)
{
    ULong status;

    if (sound->SoundPtr &&
        IDirectSoundBuffer_GetStatus(sound->SampleHandle, &status) == 0 &&
        (status & (DSBSTATUS_PLAYING | DSBSTATUS_LOOPING)) != 0)
        return 1;
    return 0;
}

// FUNCTION: EVNOVA 0x0052c9b0
static int32_t StopIt(PrivSound_t *sound, void *data)
{
    int32_t resource;

    if (sound->SoundPtr) {
        IDirectSoundBuffer_Stop(sound->SampleHandle);
        IDirectSoundBuffer_Release(sound->SampleHandle);
        if (sound->Proc != 0)
            sound->Proc(sound->Data);
        sound->SoundPtr = 0;
        resource = sound->SampleResource;
        if (resource != -1)
            ResourceRelease(sound->SampleRezHeader, resource);
        if (sound->CookiePtr != 0)
            *sound->CookiePtr = -1;
    }
    return 0;
}

// FUNCTION: EVNOVA 0x0052ca40
void StopASound(ULong SoundCookie)
{
    SoundIterator(StopIt, 0, SoundCookie, 0);
}

// FUNCTION: EVNOVA 0x0052ca70
void DigitalSoundCheckOff(void *data)
{
    ULong i;
    ULong count;
    PrivSound_t *sound;

    count = BurgerVoiceCount;
    if (count != 0) {
        sound = BurgerSamples;
        i = 0;
        do {
            if (sound->SoundPtr &&
                SoundIterator(IsIt, 0, i | SOUND_COOKIE, 1) == 0)
                SoundIterator(StopIt, 0, i | SOUND_COOKIE, 0);
            sound++;
        } while (++i < count);
    }
}

#if NOVA_VER <= 10006
/* DirectSoundCreate, looked up by name */
static int32_t CallDirectSoundCreate(void *guid, IDirectSound **out, void *outer)
{
    if (DirectSoundProcPtr == 0) {
        if (DirectSoundInstance == 0)
            DirectSoundInstance = LoadLibraryA("DSOUND.DLL");
        if (DirectSoundInstance == 0)
            return CO_E_NOTINITIALIZED;
        DirectSoundProcPtr = GetProcAddress(DirectSoundInstance, "DirectSoundCreate");
        if (DirectSoundProcPtr == 0)
            return CO_E_NOTINITIALIZED;
    }
    return ((DirectSoundCreateProc)DirectSoundProcPtr)(guid, out, outer);
}

static Word CreatePrimaryBuffer(ULong flags)
{
    DSBUFFERDESC desc;

    FastMemSet(&desc, 0, sizeof(desc));
    desc.dwSize = sizeof(desc);
    desc.dwFlags = flags;
    return IDirectSound_CreateSoundBuffer(MyDirectSoundDevice, &desc, &MyDirectSoundBuffer, 0) == 0;
}

/* 22 kHz, 16 bits, stereo */
Word InitDigitalDriver(void)
{
    WAVEFORMATEX format;
    ULong written;
    HWND window;
    const char *error;
    char message[256];

    if ((BurgerSndExitIn & (kDriverUserMusic | kDriverUserSounds)) != 0)
        return 1;
    if (CallDirectSoundCreate(0, &MyDirectSoundDevice, 0) == 0) {
        window = (HWND)Win95MainWindow;
        if (window == 0)
            window = GetActiveWindow();
        if (IDirectSound_SetCooperativeLevel(MyDirectSoundDevice, window, DSSCL_PRIORITY) == 0 ||
            IDirectSound_SetCooperativeLevel(MyDirectSoundDevice, window, DSSCL_NORMAL) == 0) {
            if (CreatePrimaryBuffer(DSBCAPS_PRIMARYBUFFER | DSBCAPS_CTRLVOLUME) ||
                CreatePrimaryBuffer(DSBCAPS_PRIMARYBUFFER)) {
                FastMemSet(&format, 0, sizeof(format));
                if (IDirectSoundBuffer_GetFormat(MyDirectSoundBuffer, &format, sizeof(format),
                                                 &written) == 0) {
                    format.wFormatTag = WAVE_FORMAT_PCM;
                    format.nChannels = 2;
                    format.nSamplesPerSec = 22050;
                    format.nBlockAlign = 4;
                    format.wBitsPerSample = 16;
                    format.nAvgBytesPerSec = format.nSamplesPerSec * format.nBlockAlign;
                    IDirectSoundBuffer_SetFormat(MyDirectSoundBuffer, &format);
                    KeyboardAddRoutine(DigitalSoundCheckOff, 0);
                    return 1;
                }
                error = "Could not GetFormat for the sound buffer";
            } else {
                error = "Could not create a primary sound buffer";
            }
        } else {
            error = "Direct sound could not set the priority";
        }
        IDirectSound_Release(MyDirectSoundDevice);
        MyDirectSoundDevice = 0;
    } else {
        error = "Direct sound could not be started";
    }
    strcpy(message, error);
    strcat(message, ", sound is disabled");
    OkAlertMessage("Direct sound error", message);
    strcpy(ErrorMsg, error);
    return 0;
}
#endif

// FUNCTION: EVNOVA 0x0052cb10
void KillDigitalDriver(void)
{
    if ((BurgerSndExitIn & (kDriverUserMusic | kDriverUserSounds)) != 0)
        return;
    KeyboardRemoveRoutine(DigitalSoundCheckOff, 0);
    if (MyDirectSoundDevice != 0) {
        IDirectSound_Release(MyDirectSoundDevice);
        MyDirectSoundDevice = 0;
    }
    if (DirectSoundInstance != 0) {
        FreeLibrary(DirectSoundInstance);
        DirectSoundInstance = 0;
    }
}

#ifdef __cplusplus
}
#endif
