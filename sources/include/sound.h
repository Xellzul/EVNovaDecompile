/* sound effects, music and voices */
#ifndef SOUND_H
#define SOUND_H
#include "toolbox.h"
#include "gametypes.h"
#include "AmbrosiaTools.h"

/* Handlers.c */
extern void HandleVoiceSound(void);

/* Intro.c */
extern void SpawnIntroMusicThread(void);
extern void SetupIntroMusic(void);
extern void StopIntroMusic(Boolean fade);
extern void HandleIntroMusic(Boolean force);

/* Setup.c */
extern void LoadSounds(void);

/* Util.c */
extern Boolean PlaySoundDistance(short channel, SoundRef sound, short priority,
                              FloatPoint *pos, FloatPoint *listener);
extern void PlaySound(SoundRef snd, short priority, short leftVol, short rightVol);
extern void AdjustSoundVolume(void);

/* QuickTime */
extern void SetMovieVolume(Movie movie, short volume);

/* the variables, by the file that defines them */

/* Globals.c */
extern SoundRequest warpUpSoundSpec;
extern SoundRequest planetSoundSpec;
extern short voiceResourceCount[kVoiceSets][kVoiceMessages];
extern short pendingVoiceMsg;
extern short pendingVoiceGovt;
extern short pendingVoiceParity;

/* Intro.c */
extern unsigned long lastMoviesTaskTime;
extern Boolean introMusicPaused;

#endif
