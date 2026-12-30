/* sound effects, music and voices */
#ifndef SOUND_H
#define SOUND_H
#include "macport.h"
#include "gameconst.h"
#include "burgertypes.h"

#ifdef __cplusplus
extern "C" {
#endif

extern Boolean PlaySoundDistance(short channel, SoundRef sound, short priority,
                              FloatPoint *pos, FloatPoint *listener);
extern void AdjustSoundVolume(void);
extern void HandleVoiceSound(void);
extern void LoadSounds(void);
extern void PlaySound(SoundRef snd, short priority, short leftVol, short rightVol);
#pragma cplusplus on
EXTERN_CPP_BEGIN
extern uint32_t lastMoviesTaskTime;
extern short pendingVoiceGovt; /* 0x00735400 */
extern short voiceResourceCount[kVoiceSets][kVoiceMessages]; /* 0x005979da */
extern short pendingVoiceMsg;           /* 0x007353fe */
extern short pendingVoiceParity;        /* 0x00735402 */
EXTERN_CPP_END
#pragma cplusplus reset

#if !TARGET_OS_MAC || NOVA_VER > 10010
extern void SetMovieVolume(Movie movie, short volume);
#endif

extern void SetupIntroMusic(void);
extern void StopIntroMusic(Boolean fade);
extern void HandleIntroMusic(Boolean force);
/* the engine's calls that keep the intro music fed: 1.1.1 plays it on its own thread */
#if NOVA_VER > 10010
#define ServiceIntroMusic(force)
#else
#define ServiceIntroMusic(force) HandleIntroMusic(force)
#endif
#pragma cplusplus on
EXTERN_CPP_BEGIN
extern SoundRequest warpUpSoundSpec;                 /* 0x00591a98 */
extern SoundRequest planetSoundSpec;                 /* 0x00591ab4 */
EXTERN_CPP_END
#pragma cplusplus reset
extern short ScrambleRand(void);

#ifdef __cplusplus
}
#endif

#endif
