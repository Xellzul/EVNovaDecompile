/* sound effects, music and voices */
#ifndef SOUND_H
#define SOUND_H
#include "macport.h"
#include "gameconst.h"
#include "burgertypes.h"

/* engineutils.c */
extern Boolean PlaySoundDistance(short channel, SoundRef sound, short priority,
                              FloatPoint *pos, FloatPoint *listener);
extern void PlaySound(SoundRef snd, short priority, short leftVol, short rightVol);
extern void AdjustSoundVolume(void);

/* gameloop.c */
extern void HandleVoiceSound(void);

/* licensescramble.c */
extern short ScrambleRand(void);

/* music.c */
extern void SetupIntroMusic(void);
extern void StopIntroMusic(Boolean fade);
extern void HandleIntroMusic(Boolean force);

/* setup.c */
extern void LoadSounds(void);

/* the variables, by the file that defines them */

/* initevnova.c */
extern SoundRequest warpUpSoundSpec;
extern SoundRequest planetSoundSpec;
extern short voiceResourceCount[kVoiceSets][kVoiceMessages];
extern short pendingVoiceMsg;
extern short pendingVoiceGovt;
extern short pendingVoiceParity;

/* music.c */
extern uint32_t lastMoviesTaskTime;

#endif
