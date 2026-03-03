#ifndef PAUSE_H
#define PAUSE_H

#include <SDL.h>
#include <SDL_image.h>
#include <stdbool.h>

// Pause menu states
typedef enum {
    PAUSE_NORMAL,
    PAUSE_RESUME_GLOW,
    PAUSE_RESTART_GLOW,
    PAUSE_QUIT_GLOW
} PauseState;

// Button structure
typedef struct {
    SDL_Rect rect;
} PauseButton;

// Global variables
extern bool gIsPaused;
extern PauseState gCurrentState;
extern bool gShouldRestartLevel;

// Function prototypes
bool initPauseMenu(SDL_Renderer* renderer);
void handlePauseEvents(SDL_Event* e, bool* quit);
void renderPauseMenu(SDL_Renderer* renderer);
void cleanupPauseMenu();

#endif // PAUSE_H 