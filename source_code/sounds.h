#ifndef SOUNDS_H
#define SOUNDS_H

#include <SDL_mixer.h>

#ifdef __cplusplus
extern "C" {
#endif

// Function declarations
void loadSounds();
void freeSounds();

// Sound effect variables
extern Mix_Chunk* jumpSound;
extern Mix_Chunk* attackSound;
extern Mix_Chunk* attack2Sound;
extern Mix_Chunk* runSound;
extern Mix_Chunk* enemyDeathSound;
extern Mix_Chunk* boss1DeathSound;
extern Mix_Chunk* boss2DeathSound;
extern Mix_Chunk* playerDyingSound;
extern Mix_Chunk* gameOverSound;
extern Mix_Music* menuMusic;

// Function declarations
void loadSounds();
void freeSounds();

#ifdef __cplusplus
}
#endif

#endif // SOUNDS_H 