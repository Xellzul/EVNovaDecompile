/* BurgerLib SnWinCode: DirectSound's start, stop and voice polling */

#include "burgertypes.h"
#include "burger.h"
#include "gameutil.h"
#include "win32.h"
#include "burgerdsound.h"

extern "C" {

static HINSTANCE DirectSoundInstance;            /* 0x0086cb18 */
static void *DirectSoundProcPtr;                 /* 0x0086cb1c */

// FUNCTION: EVNOVA 0x0052c950
static int32_t IsIt(PrivSound_t *sound, void *data)
{
    ULong status;

    if (sound->SoundPtr &&
        sound->SampleHandle->GetStatus(&status) == 0 &&
        (status & (DSBSTATUS_PLAYING | DSBSTATUS_LOOPING)) != 0)
        return 1;
    return 0;
}

// FUNCTION: EVNOVA 0x0052c9b0
static int32_t StopIt(PrivSound_t *sound, void *data)
{
    int32_t resource;

    if (sound->SoundPtr) {
        sound->SampleHandle->Stop();
        sound->SampleHandle->Release();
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

// FUNCTION: EVNOVA 0x0052cb10
void KillDigitalDriver(void)
{
    if ((BurgerSndExitIn & (kDriverUserMusic | kDriverUserSounds)) != 0)
        return;
    KeyboardRemoveRoutine(DigitalSoundCheckOff, 0);
    if (MyDirectSoundDevice != 0) {
        MyDirectSoundDevice->Release();
        MyDirectSoundDevice = 0;
    }
    if (DirectSoundInstance != 0) {
        FreeLibrary(DirectSoundInstance);
        DirectSoundInstance = 0;
    }
}

}
