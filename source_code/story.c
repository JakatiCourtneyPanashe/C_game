#include "story.h"
#include <SDL.h>
#include <SDL_image.h>
#include <SDL_mixer.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#define SCREEN_WIDTH 800
#define SCREEN_HEIGHT 600
#define FADE_DURATION 1000  // 1 second per fade phase

typedef struct {
    SDL_Texture* texture;
} Cutscene;

typedef enum {
    PHASE_NORMAL,
    PHASE_FADE_OUT,
    PHASE_BLACK,
    PHASE_FADE_IN
} TransitionPhase;

bool PlayStory(SDL_Renderer* renderer, SDL_Window* window) {
    bool should_quit = false;
    Uint32 last_cutscene_time = SDL_GetTicks();
    const Uint32 CUTSCENE_DURATION = 3000;  // 3 seconds per cutscene

    // Load sounds
    Mix_Chunk* clickSound = Mix_LoadWAV("./Story Cutscenes/story_click.wav");
    Mix_Music* bgMusic = Mix_LoadMUS("./Story Cutscenes/story_music.mp3");

    if (!clickSound) printf("Warning: Could not load click sound!\n");
    if (!bgMusic) printf("Warning: Could not load background music!\n");

    if (bgMusic) Mix_PlayMusic(bgMusic, -1);

    const char* image_paths[] = {
        "./Story Cutscenes/first_scene.png", 
        "./Story Cutscenes/second_scene.png", 
        "./Story Cutscenes/third_scene.png",
        "./Story Cutscenes/fourth_scene.png", 
        "./Story Cutscenes/fifth_scene.png", 
        "./Story Cutscenes/sixth_scene.png",
        "./Story Cutscenes/seventh_scene.png",
        "./Story Cutscenes/eighth_scene.png", 
        "./Story Cutscenes/ninth_scene.png"
    };
    const int num_cutscenes = sizeof(image_paths) / sizeof(image_paths[0]);

    Cutscene* cutscenes = (Cutscene*)malloc(sizeof(Cutscene) * num_cutscenes);
    if (!cutscenes) {
        printf("Memory allocation failed\n");
        return false;
    }

    for (int i = 0; i < num_cutscenes; i++) {
        SDL_Surface* surface = IMG_Load(image_paths[i]);
        if (!surface) {
            printf("Error loading image %s: %s\n", image_paths[i], IMG_GetError());
            for (int j = 0; j < i; j++) SDL_DestroyTexture(cutscenes[j].texture);
            free(cutscenes);
            return false;
        }
        cutscenes[i].texture = SDL_CreateTextureFromSurface(renderer, surface);
        SDL_FreeSurface(surface);
    }

    int current_cutscene = 0;
    bool running = true;
    SDL_Event event;

    bool in_transition = false;
    Uint32 transition_start = 0;
    int next_cutscene = 0;
    TransitionPhase transition_phase = PHASE_NORMAL;

    while (running) {
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                running = false;
                should_quit = true;
            }
            else if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE) {
                running = false;
                should_quit = true;
            }
            else if (event.type == SDL_KEYDOWN) {
                if (event.key.keysym.sym == SDLK_ESCAPE || event.key.keysym.sym == SDLK_SPACE) {
                    running = false;  // Skip cutscene
                }
            }
            else if (event.type == SDL_MOUSEBUTTONDOWN) {
                if (!in_transition && current_cutscene < num_cutscenes - 1) {
                    if (clickSound) Mix_PlayChannel(-1, clickSound, 0);
                    next_cutscene = current_cutscene + 1;
                    if ((current_cutscene % 2) == 1) {
                        in_transition = true;
                        transition_phase = PHASE_FADE_OUT;
                        transition_start = SDL_GetTicks();
                    }
                    else {
                        current_cutscene = next_cutscene;
                    }
                }
                else if (current_cutscene == num_cutscenes - 1) {
                    running = false;  // Exit after final cutscene
                }
            }
        }

        if (in_transition) {
            Uint32 now = SDL_GetTicks();
            Uint32 elapsed = now - transition_start;
            switch (transition_phase) {
            case PHASE_FADE_OUT:
                if (elapsed > FADE_DURATION) {
                    transition_phase = PHASE_BLACK;
                    transition_start = now;
                }
                break;
            case PHASE_BLACK:
                transition_phase = PHASE_FADE_IN;
                transition_start = now;
                break;
            case PHASE_FADE_IN:
                if (elapsed > FADE_DURATION) {
                    current_cutscene = next_cutscene;
                    in_transition = false;
                    transition_phase = PHASE_NORMAL;
                }
                break;
            default: break;
            }
        }

        SDL_RenderClear(renderer);

        if (in_transition) {
            Uint32 now = SDL_GetTicks();
            float progress = (float)(now - transition_start) / FADE_DURATION;
            progress = progress > 1.0f ? 1.0f : progress;
            switch (transition_phase) {
            case PHASE_FADE_OUT:
                SDL_SetTextureAlphaMod(cutscenes[current_cutscene].texture, (Uint8)(255 * (1.0f - progress)));
                SDL_RenderCopy(renderer, cutscenes[current_cutscene].texture, NULL, NULL);
                SDL_SetTextureAlphaMod(cutscenes[current_cutscene].texture, 255);
                break;
            case PHASE_BLACK:
                break; // Display black screen
            case PHASE_FADE_IN:
                SDL_SetTextureAlphaMod(cutscenes[next_cutscene].texture, (Uint8)(255 * progress));
                SDL_RenderCopy(renderer, cutscenes[next_cutscene].texture, NULL, NULL);
                SDL_SetTextureAlphaMod(cutscenes[next_cutscene].texture, 255);
                break;
            default:
                break;
            }
        }
        else {
            SDL_RenderCopy(renderer, cutscenes[current_cutscene].texture, NULL, NULL);
        }

        SDL_RenderPresent(renderer);
        SDL_Delay(16);  // ~60 FPS
    }

    for (int i = 0; i < num_cutscenes; i++) {
        SDL_DestroyTexture(cutscenes[i].texture);
    }
    free(cutscenes);
    if (clickSound) Mix_FreeChunk(clickSound);
    if (bgMusic) Mix_FreeMusic(bgMusic);
    
    return should_quit;
}
