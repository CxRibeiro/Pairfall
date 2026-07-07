#ifndef SOUND_H
#define SOUND_H

#include <stdbool.h>

typedef enum {
    SOUND_START = 0,
    SOUND_MAP1,
    SOUND_MAP2,
    SOUND_DEATH,
    SOUND_PICKUP,
    SOUND_SAW,
    SOUND_GAME_OVER,
    SOUND_VICTORY,
    SOUND_COUNT
} SoundId;

void soundInit(void);
void soundPlay(SoundId id);
void soundPlayLoop(SoundId id);
void soundStopLoop(SoundId id);
void soundStopAll(void);
void soundSetVolume(int volume);
int soundGetVolume(void);

#endif
