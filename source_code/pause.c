#include "pause.h"
#include <stdio.h>

// Global variables
bool gIsPaused = false;
PauseState gCurrentState = PAUSE_NORMAL;
bool gShouldRestartLevel = false;

// Textures
static SDL_Texture* gPauseNormal = NULL;
static SDL_Texture* gResumeGlow = NULL;
static SDL_Texture* gRestartGlow = NULL;
static SDL_Texture* gQuitGlow = NULL;

// Button areas
static PauseButton gResumeBtn, gRestartBtn, gQuitBtn;

bool initPauseMenu(SDL_Renderer* renderer) {
    // Load textures
    gPauseNormal = IMG_LoadTexture(renderer, "pause_menu/Pause_Menu.png");
    if (gPauseNormal == NULL) {
        printf("Failed to load Pause_Menu.png! SDL_image Error: %s\n", IMG_GetError());
        return false;
    }

    gResumeGlow = IMG_LoadTexture(renderer, "pause_menu/Resume_Glow.png");
    if (gResumeGlow == NULL) {
        printf("Failed to load Resume_Glow.png! SDL_image Error: %s\n", IMG_GetError());
        return false;
    }

    gRestartGlow = IMG_LoadTexture(renderer, "pause_menu/Restart_Glow.png");
    if (gRestartGlow == NULL) {
        printf("Failed to load Restart_Glow.png! SDL_image Error: %s\n", IMG_GetError());
        return false;
    }

    gQuitGlow = IMG_LoadTexture(renderer, "pause_menu/Quit_Glow.png");
    if (gQuitGlow == NULL) {
        printf("Failed to load Quit_Glow.png! SDL_image Error: %s\n", IMG_GetError());
        return false;
    }

    // Set button positions
    gResumeBtn.rect = (SDL_Rect){ 298, 213, 198, 58 };
    gRestartBtn.rect = (SDL_Rect){ 298, 290, 198, 58 };
    gQuitBtn.rect = (SDL_Rect){ 298, 369, 198, 58 };

    return true;
}

void handlePauseEvents(SDL_Event* e, bool* quit) {
    if (e->type == SDL_MOUSEMOTION) {
        int x = e->motion.x;
        int y = e->motion.y;

        bool isHoverResume = SDL_PointInRect(&(SDL_Point) { x, y }, &gResumeBtn.rect);
        bool isHoverRestart = SDL_PointInRect(&(SDL_Point) { x, y }, &gRestartBtn.rect);
        bool isHoverQuit = SDL_PointInRect(&(SDL_Point) { x, y }, &gQuitBtn.rect);

        if (isHoverResume) gCurrentState = PAUSE_RESUME_GLOW;
        else if (isHoverRestart) gCurrentState = PAUSE_RESTART_GLOW;
        else if (isHoverQuit) gCurrentState = PAUSE_QUIT_GLOW;
        else gCurrentState = PAUSE_NORMAL;
    }
    else if (e->type == SDL_MOUSEBUTTONDOWN) {
        if (e->button.button == SDL_BUTTON_LEFT) {
            int x = e->button.x;
            int y = e->button.y;

            if (SDL_PointInRect(&(SDL_Point) { x, y }, &gResumeBtn.rect)) {
                gIsPaused = false;
            }
            else if (SDL_PointInRect(&(SDL_Point) { x, y }, &gRestartBtn.rect)) {
                // Signal to restart current level
                gIsPaused = false;
                gShouldRestartLevel = true;
            }
            else if (SDL_PointInRect(&(SDL_Point) { x, y }, &gQuitBtn.rect)) {
                *quit = true;
            }
        }
    }
}

void renderPauseMenu(SDL_Renderer* renderer) {
    // Darken the background
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 180);
    SDL_RenderFillRect(renderer, NULL);

    // Draw the appropriate pause menu texture
    SDL_Texture* currentTexture = gPauseNormal;
    switch (gCurrentState) {
        case PAUSE_RESUME_GLOW:
            currentTexture = gResumeGlow;
            break;
        case PAUSE_RESTART_GLOW:
            currentTexture = gRestartGlow;
            break;
        case PAUSE_QUIT_GLOW:
            currentTexture = gQuitGlow;
            break;
        default:
            currentTexture = gPauseNormal;
            break;
    }

    SDL_RenderCopy(renderer, currentTexture, NULL, NULL);
}

void cleanupPauseMenu() {
    // Free textures
    if (gPauseNormal != NULL) {
        SDL_DestroyTexture(gPauseNormal);
        gPauseNormal = NULL;
    }
    if (gResumeGlow != NULL) {
        SDL_DestroyTexture(gResumeGlow);
        gResumeGlow = NULL;
    }
    if (gRestartGlow != NULL) {
        SDL_DestroyTexture(gRestartGlow);
        gRestartGlow = NULL;
    }
    if (gQuitGlow != NULL) {
        SDL_DestroyTexture(gQuitGlow);
        gQuitGlow = NULL;
    }
}