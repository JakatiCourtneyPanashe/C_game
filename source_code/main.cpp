/* Created By COURTNEY JAKATI | 24/03/2025 14:00
 * Main game file - Initializes SDL and manages core game loop
 */
#include <SDL.h>
#include <SDL_image.h>
#include <SDL_mixer.h>
#include <stdio.h>
#include "sounds.h"

 /* Created By SHIWA GUSPER | 24/03/2025 14:30
  * Game configuration constants
  * SCREEN_WIDTH/HEIGHT - Default window dimensions
  * GROUND_LEVEL - Y-position where player stands
  * levelWidth - Total scrollable level width
  */
#define SCREEN_WIDTH 800
#define SCREEN_HEIGHT 600
#define GROUND_LEVEL 500
const int levelWidth = 2400;

/* Created By COURTNEY JAKATI | 24/03/2025 15:00
 * C/C++ compatibility wrapper for game modules
 */
#ifdef __cplusplus
extern "C" {
#endif
#include "level1.h"
#include "level2.h"
#include "level3.h"
#include "player.h"
#include "enemy.h"
#include "boss2.h"
#include "L2_background.h"
#include "camera.h"
#include "menu.h"
#include "pause.h"
#include "story.h"
#ifdef __cplusplus
}
#endif

/* Created By SHIWA GUSPER | 25/03/2025 09:00
 * Main game entry point
 * Handles:
 * - SDL initialization
 * - Game loop
 * - Menu system
 * - Resource cleanup
 */
int main(int argc, char* argv[]) {
    /* Created By COURTNEY JAKATI | 25/03/2025 09:15
     * SDL core system initialization
     */
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) < 0) {
        SDL_Log("SDL init error: %s\n", SDL_GetError());
        return 1;
    }

    /* Initialize SDL_mixer */
    if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048) < 0) {
        SDL_Log("SDL_mixer could not initialize! SDL_mixer Error: %s\n", Mix_GetError());
        SDL_Quit();
        return 1;
    }


    loadSounds();
    
        // Continue even if some sounds fail to load
        if (!jumpSound || !attackSound || !runSound || !enemyDeathSound) {
            SDL_Log("Warning: Some essential sound effects failed to load. Game will continue but may be missing audio.\n");
        }
    

    /* Created By SHIWA GUSPER | 25/03/2025 09:30
     * SDL_image initialization for PNG support
     */
    if (!(IMG_Init(IMG_INIT_PNG) & IMG_INIT_PNG)) {
        SDL_Log("SDL_image error: %s\n", IMG_GetError());
        SDL_Quit();
        return 1;
    }

    /* Created By COURTNEY JAKATI | 25/03/2025 10:00
     * Window and renderer creation
     * Uses hardware acceleration for better performance
     */
    SDL_Window* window = SDL_CreateWindow("Game", SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        SCREEN_WIDTH,
        SCREEN_HEIGHT,
        SDL_WINDOW_SHOWN);
    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);

    /* Created By SHIWA GUSPER | 25/03/2025 10:30
     * Menu system initialization
     * Handles start/exit game functionality
     */
    Menu* menu = Menu_Create(renderer);
    if (!menu) {
        SDL_Log("Failed to create menu!\n");
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        IMG_Quit();
        SDL_Quit();
        return 1;
    }

    /* Initialize pause menu */
    if (!initPauseMenu(renderer)) {
        SDL_Log("Failed to initialize pause menu!\n");
        Menu_Destroy(menu);
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        IMG_Quit();
        SDL_Quit();
        return 1;
    }

    /* Created By COURTNEY JAKATI | 25/03/2025 11:00
     * Player animation assets configuration
     * Defines paths and frame properties for all animations
     */
    const char* idlePath = "./Sprites/Idle.png";
    const char* runPath = "./Sprites/Run.png";
    const char* jumpPath = "./Sprites/Jump.png";
    const char* attackPath = "./Sprites/Attack1.png";
    const char* attack2Path = "./Sprites/Attack2.png";
    const char* deathPath = "./Sprites/Death.png";
    

    int frameWidth = 250;
    int frameHeight = 500;
    int numFrames = 2;
    Uint32 frameDelay = 100;

    /* Created By SHIWA GUSPER | 25/03/2025 11:30
     * Level initialization with player assets
     * Centralized game state setup
     */
    int currentLevel = 1; // Start with level 1
    bool levelCompleted = false;

    // Initialize first level
    initLevel(renderer, idlePath, runPath, jumpPath, attackPath, attack2Path,
        frameWidth, frameHeight, numFrames, frameDelay);

    /* Created By COURTNEY JAKATI | 25/03/2025 12:00
     * Main game loop variables
     * quit - Controls game exit
     * in_menu - Tracks menu state
     * prevTime - For delta time calculation
     */
    SDL_Event e;
    bool quit = false;
    bool in_menu = true;
    Uint32 prevTime = SDL_GetTicks();

    /* Created By SHIWA GUSPER | 25/03/2025 13:00
     * Core game loop
     * Processes:
     * - Input events
     * - Game state updates
     * - Rendering
     */
    while (!quit) {
        /* Created By COURTNEY JAKATI | 25/03/2025 13:30
         * Event processing block
         */
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) {
                quit = true;
                // Clean up current level before exiting
                switch (currentLevel) {
                    case 1:
                        destroyLevel();
                        break;
                    case 2:
                        destroyLevel2();
                        break;
                    case 3:
                        destroyLevel3();
                        break;
                }
                break;  // Break out of the event loop immediately
            }

            else if (e.type == SDL_KEYDOWN) {
                if (e.key.keysym.sym == SDLK_ESCAPE) {
                    if (!menu->is_active) {
                        gIsPaused = !gIsPaused;
                    }
                }
                if (e.key.keysym.sym == SDLK_F4 && (e.key.keysym.mod & KMOD_ALT)) {
                    menu->is_active = true;
                }
                // Handle Enter key for level transitions
                if (e.key.keysym.sym == SDLK_RETURN) {
                    if (currentLevel == 1 && isLevelComplete()) {
                        destroyLevel();
                        currentLevel = 2;
                        initLevel2(renderer, idlePath, runPath, jumpPath, attackPath, attack2Path,
                            frameWidth, frameHeight, numFrames, frameDelay);
                    }
                    else if (currentLevel == 2 && isLevel2Complete()) {
                        destroyLevel2();
                        currentLevel = 3;
                        initLevel3(renderer, idlePath, runPath, jumpPath, attackPath, attack2Path,
                            frameWidth, frameHeight, numFrames, frameDelay);
                    }
                }
            }

            else if (e.type == SDL_WINDOWEVENT) {
                if (e.window.event == SDL_WINDOWEVENT_RESIZED) {
                    g_window_width = e.window.data1;
                    g_window_height = e.window.data2;

                    g_scaleX = (float)g_window_width / SCREEN_WIDTH;
                    g_scaleY = (float)g_window_height / SCREEN_HEIGHT;
                    g_scale = fminf(g_scaleX, g_scaleY);

                    if (menu) {
                        Menu_UpdateButtons(menu);
                    }
                }
            }

            if (e.type == SDL_MOUSEMOTION) {
                Menu_CheckHover(menu, e.motion.x, e.motion.y);
            }

            // Handle keyboard events for the menu
            if (menu->is_active) {
                Menu_HandleKeyEvent(menu, &e);
            }

            if (e.type == SDL_MOUSEBUTTONDOWN) {
                if (menu->is_active) {
                    if (Menu_HandleClick(menu, e.button.x, e.button.y)) {
                        if (menu->start_clicked) {
                            // Stop menu music
                            Mix_HaltMusic();

                            // Play the story cutscene
                            if (PlayStory(renderer, window)) {
                                quit = true;
                                break;
                            }
                            switch (currentLevel) {
                                case 1:
                                    initLevel(renderer, idlePath, runPath, jumpPath, attackPath, attack2Path,
                                        frameWidth, frameHeight, numFrames, frameDelay);
                                    break;
                                case 2:
                                    initLevel2(renderer, idlePath, runPath, jumpPath, attackPath, attack2Path,
                                        frameWidth, frameHeight, numFrames, frameDelay);
                                    break;
                                case 3:
                                    initLevel3(renderer, idlePath, runPath, jumpPath, attackPath, attack2Path,
                                        frameWidth, frameHeight, numFrames, frameDelay);
                                    break;
                            }
                        }
                    }
                }
            }

            if (gIsPaused) {
                handlePauseEvents(&e, &quit);
                // Check if restart was requested
                if (gShouldRestartLevel) {
                    switch (currentLevel) {
                        case 1:
                            destroyLevel();
                            initLevel(renderer, idlePath, runPath, jumpPath, attackPath, attack2Path,
                                frameWidth, frameHeight, numFrames, frameDelay);
                            break;
                        case 2:
                            destroyLevel2();
                            initLevel2(renderer, idlePath, runPath, jumpPath, attackPath, attack2Path,
                                frameWidth, frameHeight, numFrames, frameDelay);
                            break;
                        case 3:
                            destroyLevel3();
                            initLevel3(renderer, idlePath, runPath, jumpPath, attackPath, attack2Path,
                                frameWidth, frameHeight, numFrames, frameDelay);
                            break;
                    }
                    gIsPaused = false;
                    gShouldRestartLevel = false;
                }
            }
        }

        // Check if we should quit immediately after event processing
        if (quit) {
            break;  // Break out of the main game loop
        }

        Uint32 currTime = SDL_GetTicks();
        Uint32 deltaTime = (currTime - prevTime);
        prevTime = currTime;

        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);

        if (menu->is_active) {
            Menu_Render(menu);
        }
        else if (gIsPaused) {
            // Render the game state first
            Camera camera = { 0, 0 };  // Initialize camera at origin
            switch (currentLevel) {
                case 1:
                    renderLevel(renderer, &camera);
                    break;
                case 2:
                    renderLevel2(renderer, &camera);
                    break;
                case 3:
                    renderLevel3(renderer, &camera);
                    break;
            }
            // Then render the pause menu overlay
            renderPauseMenu(renderer);
        }
        else {
            const Uint8* keystate = SDL_GetKeyboardState(NULL);
            Camera camera = { 0, 0 };

            // Handle current level
            switch (currentLevel) {
            case 1:
                updateLevel(renderer, keystate, deltaTime);
                renderLevel(renderer, &camera);

                if (currentLevel == 1 && isLevelComplete()) {
                    // Stop all audio
                    Mix_HaltChannel(-1);

                    // Show success screen only
                    SDL_Texture* successTexture = IMG_LoadTexture(renderer, "./Sprites/success.png");
                    if (successTexture) {
                        SDL_RenderClear(renderer);
                        SDL_RenderCopy(renderer, successTexture, NULL, NULL);
                        SDL_RenderPresent(renderer);
                        SDL_Delay(3000);
                        SDL_DestroyTexture(successTexture);
                    }

                    destroyLevel();
                    currentLevel = 2;
                    initLevel2(renderer, idlePath, runPath, jumpPath, attackPath, attack2Path,
                        frameWidth, frameHeight, numFrames, frameDelay);
                }
                break;

            case 2:
                updateLevel2(renderer, keystate, deltaTime, &camera);
                renderLevel2(renderer, &camera);

                int level2Status;  // Declare outside case
                level2Status = isLevel2Complete();
                if (level2Status == 1) {
                    SDL_Delay(2000); // Optional delay
                    destroyLevel2();
                    currentLevel = 1;
                    initLevel(renderer, idlePath, runPath, jumpPath, attackPath, attack2Path,
                        frameWidth, frameHeight, numFrames, frameDelay);
                }
                else if (level2Status == 2) {
                    SDL_Texture* successTexture = IMG_LoadTexture(renderer, "./Sprites/success.png");
                    if (successTexture) {
                        SDL_RenderClear(renderer);
                        SDL_RenderCopy(renderer, successTexture, NULL, NULL);
                        SDL_RenderPresent(renderer);
                        SDL_Delay(3000);
                        SDL_DestroyTexture(successTexture);
                    }

                    destroyLevel2();
                    currentLevel = 3;
                    initLevel3(renderer, idlePath, runPath, jumpPath, attackPath, attack2Path,
                        frameWidth, frameHeight, numFrames, frameDelay);
                }
                break;


            case 3:
                updateLevel3(renderer, keystate, deltaTime, &camera);
                renderLevel3(renderer, &camera);

                int level3Status = isLevel3Complete();
                if (level3Status == 1) {
                    gIsPaused = true;
                }
                else if (level3Status == 3) {
                    Mix_HaltChannel(-1);

                    SDL_Texture* successTexture = IMG_LoadTexture(renderer, "./Sprites/success.png");
                    if (successTexture) {
                        SDL_RenderClear(renderer);
                        SDL_RenderCopy(renderer, successTexture, NULL, NULL);
                        SDL_RenderPresent(renderer);
                        SDL_Delay(3000);
                        SDL_DestroyTexture(successTexture);
                    }

                    destroyLevel3();
                    quit = true;
                }
                break;
            }
        }

        SDL_RenderPresent(renderer);

        if (deltaTime < 16) SDL_Delay(16 - deltaTime);
    }

    /* Created By COURTNEY JAKATI | 25/03/2025 16:00
     * Cleanup sequence
     * Releases all allocated resources in reverse order
     */
    Menu_Destroy(menu);
    cleanupPauseMenu();
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    IMG_Quit();
    SDL_Quit();

    return 0;
}