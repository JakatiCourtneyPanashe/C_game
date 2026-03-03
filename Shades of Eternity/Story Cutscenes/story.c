#include <SDL.h>
#include <SDL_image.h>
#include <SDL_mixer.h>
#include <stdbool.h>
#include <stdio.h>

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

int main(int argc, char* argv[]) {
    // Initialize SDL
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) < 0) {
        printf("SDL init error: %s\n", SDL_GetError());
        return 1;
    }

    if (!(IMG_Init(IMG_INIT_PNG) & IMG_INIT_PNG)) {
        printf("SDL_image init error: %s\n", IMG_GetError());
        SDL_Quit();
        return 1;
    }

    // Initialize SDL_mixer
    if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048) < 0) {
        printf("SDL_mixer init error: %s\n", Mix_GetError());
        SDL_Quit();
        return 1;
    }

    // Load sounds
    Mix_Chunk* clickSound = Mix_LoadWAV("story_click.wav");  // Click sound effect
    Mix_Music* bgMusic = Mix_LoadMUS("story_music.mp3");  // Background music

    if (!clickSound) printf("Warning: Could not load click sound!\n");
    if (!bgMusic) printf("Warning: Could not load background music!\n");

    // Play background music (loop forever)
    if (bgMusic) Mix_PlayMusic(bgMusic, -1);

    // Create window
    SDL_Window* window = SDL_CreateWindow("Story Cutscenes",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        SCREEN_WIDTH,
        SCREEN_HEIGHT,
        SDL_WINDOW_SHOWN);
    if (!window) {
        printf("Window creation error: %s\n", SDL_GetError());
        if (clickSound) Mix_FreeChunk(clickSound);
        if (bgMusic) Mix_FreeMusic(bgMusic);
        Mix_CloseAudio();
        IMG_Quit();
        SDL_Quit();
        return 1;
    }

    // Create renderer
    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    if (!renderer) {
        printf("Renderer creation error: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        if (clickSound) Mix_FreeChunk(clickSound);
        if (bgMusic) Mix_FreeMusic(bgMusic);
        Mix_CloseAudio();
        IMG_Quit();
        SDL_Quit();
        return 1;
    }

    // Load cutscene images
    const char* image_paths[] = {
        "first_scene.png", "second_scene.png", "third_scene.png",
        "fourth_scene.png", "fifth_scene.png", "sixth_scene.png",
        "seventh_scene.png", "eighth_scene.png", "ninth_scene.png"
    };
    const int num_cutscenes = sizeof(image_paths) / sizeof(image_paths[0]);

    // Load all textures
    Cutscene* cutscenes = (Cutscene*)malloc(sizeof(Cutscene) * num_cutscenes);
    if (!cutscenes) {
        printf("Memory allocation failed\n");
        if (clickSound) Mix_FreeChunk(clickSound);
        if (bgMusic) Mix_FreeMusic(bgMusic);
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        Mix_CloseAudio();
        IMG_Quit();
        SDL_Quit();
        return 1;
    }

    for (int i = 0; i < num_cutscenes; i++) {
        SDL_Surface* surface = IMG_Load(image_paths[i]);
        if (!surface) {
            printf("Error loading image %s: %s\n", image_paths[i], IMG_GetError());
            // Cleanup already loaded textures
            for (int j = 0; j < i; j++) SDL_DestroyTexture(cutscenes[j].texture);
            free(cutscenes);
            if (clickSound) Mix_FreeChunk(clickSound);
            if (bgMusic) Mix_FreeMusic(bgMusic);
            SDL_DestroyRenderer(renderer);
            SDL_DestroyWindow(window);
            Mix_CloseAudio();
            IMG_Quit();
            SDL_Quit();
            return 1;
        }

        cutscenes[i].texture = SDL_CreateTextureFromSurface(renderer, surface);
        SDL_FreeSurface(surface);
        if (!cutscenes[i].texture) {
            printf("Error creating texture: %s\n", SDL_GetError());
            for (int j = 0; j <= i; j++) {
                if (cutscenes[j].texture) SDL_DestroyTexture(cutscenes[j].texture);
            }
            free(cutscenes);
            if (clickSound) Mix_FreeChunk(clickSound);
            if (bgMusic) Mix_FreeMusic(bgMusic);
            SDL_DestroyRenderer(renderer);
            SDL_DestroyWindow(window);
            Mix_CloseAudio();
            IMG_Quit();
            SDL_Quit();
            return 1;
        }
    }

    // Game state
    int current_cutscene = 0;
    bool running = true;
    SDL_Event event;

    // Transition state
    bool in_transition = false;
    Uint32 transition_start = 0;
    int next_cutscene = 0;
    TransitionPhase transition_phase = PHASE_NORMAL;

    // Main game loop
    while (running) {
        // Handle events
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                running = false;
            }
            else if (event.type == SDL_KEYDOWN) {
                if (event.key.keysym.sym == SDLK_ESCAPE) running = false;
            }
            else if (event.type == SDL_MOUSEBUTTONDOWN) {
                if (!in_transition && current_cutscene < num_cutscenes - 1) {
                    // Play click sound
                    if (clickSound) Mix_PlayChannel(-1, clickSound, 0);

                    next_cutscene = current_cutscene + 1;
                    if ((current_cutscene == 1) || (current_cutscene == 3) ||
                        (current_cutscene == 5) || (current_cutscene == 7)) {
                        in_transition = true;
                        transition_phase = PHASE_FADE_OUT;
                        transition_start = SDL_GetTicks();
                    }
                    else {
                        current_cutscene = next_cutscene;
                    }
                }
            }
        }

        // Handle transitions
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

        // Rendering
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
                break; // Just black screen
            case PHASE_FADE_IN:
                SDL_SetTextureAlphaMod(cutscenes[next_cutscene].texture, (Uint8)(255 * progress));
                SDL_RenderCopy(renderer, cutscenes[next_cutscene].texture, NULL, NULL);
                SDL_SetTextureAlphaMod(cutscenes[next_cutscene].texture, 255);
                break;
            default: break;
            }
        }
        else {
            SDL_RenderCopy(renderer, cutscenes[current_cutscene].texture, NULL, NULL);
        }

        SDL_RenderPresent(renderer);
        SDL_Delay(16); // ~60 FPS
    }

    // Cleanup
    for (int i = 0; i < num_cutscenes; i++) {
        SDL_DestroyTexture(cutscenes[i].texture);
    }
    free(cutscenes);
    if (clickSound) Mix_FreeChunk(clickSound);
    if (bgMusic) Mix_FreeMusic(bgMusic);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    Mix_CloseAudio();
    IMG_Quit();
    SDL_Quit();

    return 0;
}