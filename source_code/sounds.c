#include "sounds.h"

// Define all sound variables
Mix_Chunk* jumpSound = NULL;
Mix_Chunk* attackSound = NULL;
Mix_Chunk* attack2Sound = NULL;
Mix_Chunk* runSound = NULL;
Mix_Chunk* enemyDeathSound = NULL;
Mix_Chunk* boss1DeathSound = NULL;
Mix_Chunk* boss2DeathSound = NULL;
Mix_Chunk* playerDyingSound = NULL;
Mix_Chunk* gameOverSound = NULL;
Mix_Music* menuMusic = NULL;

void loadSounds() {
    /* Load sound effects */
    jumpSound = Mix_LoadWAV("./sounds/jump.mp3");
    if (!jumpSound) SDL_Log("Failed to load jump sound: %s\n", Mix_GetError());

    attackSound = Mix_LoadWAV("./sounds/attack_sound.mp3");
    if (!attackSound) SDL_Log("Failed to load attack sound: %s\n", Mix_GetError());

    attack2Sound = Mix_LoadWAV("./sounds/second_attack.mp3");  // Changed from .mov to .mp3
    if (!attack2Sound) SDL_Log("Failed to load second attack sound: %s\n", Mix_GetError());

    runSound = Mix_LoadWAV("./sounds/running_sound.mp3");
    if (!runSound) SDL_Log("Failed to load running sound: %s\n", Mix_GetError());

    enemyDeathSound = Mix_LoadWAV("./sounds/enemy_death.mp3");
    if (!enemyDeathSound) SDL_Log("Failed to load enemy death sound: %s\n", Mix_GetError());

    boss1DeathSound = Mix_LoadWAV("./sounds/boss1_death.mp3");
    if (!boss1DeathSound) SDL_Log("Failed to load boss1 death sound: %s\n", Mix_GetError());

    boss2DeathSound = Mix_LoadWAV("./sounds/boss2_death.mp3");
    if (!boss2DeathSound) SDL_Log("Failed to load boss2 death sound: %s\n", Mix_GetError());

    playerDyingSound = Mix_LoadWAV("./sounds/player_dying.mp3");
    if (!playerDyingSound) SDL_Log("Failed to load player dying sound: %s\n", Mix_GetError());

    gameOverSound = Mix_LoadWAV("./sounds/game_over.mp3");
    if (!gameOverSound) SDL_Log("Failed to load game over sound: %s\n", Mix_GetError());

    menuMusic = Mix_LoadMUS("./sounds/main_menu.mp3");
    if (!menuMusic) SDL_Log("Failed to load menu music: %s\n", Mix_GetError());

    // Continue even if some sounds fail to load
    if (!jumpSound || !attackSound || !runSound || !enemyDeathSound) {
        SDL_Log("Warning: Some essential sound effects failed to load. Game will continue but may be missing audio.\n");
    }
}

// Free all sound effects
void freeSounds() {
    Mix_FreeChunk(jumpSound);
    Mix_FreeChunk(attackSound);
    Mix_FreeChunk(attack2Sound);
    Mix_FreeChunk(runSound);
    Mix_FreeChunk(enemyDeathSound);
    Mix_FreeChunk(boss1DeathSound);
    Mix_FreeChunk(boss2DeathSound);
    Mix_FreeChunk(playerDyingSound);
    Mix_FreeChunk(gameOverSound);
    Mix_FreeMusic(menuMusic);
} 
