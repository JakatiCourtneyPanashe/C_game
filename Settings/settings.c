#include <SDL.h>
#include <SDL_mixer.h> 
#include <stdbool.h>
#include <stdio.h>
#include <SDL_image.h>

// Slider dimensions
#define SLIDER_WIDTH 680
#define SLIDER_HEIGHT 20
#define KNOB_WIDTH 20
#define KNOB_HEIGHT 30

typedef struct {
    SDL_Rect track_rect;     // The slider track dimensions
    SDL_Rect knob_rect;      // The draggable knob dimensions
    int value;               // 0-100 representing percentage
    bool is_dragging;        // Is the user currently dragging the knob?
} VolumeSlider;

// Function to update knob position based on current value
void update_knob_position(VolumeSlider* slider) {
    slider->knob_rect.w = KNOB_WIDTH;
    slider->knob_rect.h = KNOB_HEIGHT;
    slider->knob_rect.y = slider->track_rect.y - (KNOB_HEIGHT - SLIDER_HEIGHT) / 2;

    float percentage = slider->value / 100.0f;
    slider->knob_rect.x = slider->track_rect.x +
        (int)(percentage * (SLIDER_WIDTH - KNOB_WIDTH));
}

// Initialize a volume slider at center position
void init_volume_slider(VolumeSlider* slider, int window_width, int y, int initial_volume) {
    int centered_x = (window_width - SLIDER_WIDTH) / 2;

    slider->track_rect.x = centered_x;
    slider->track_rect.y = y;
    slider->track_rect.w = SLIDER_WIDTH;
    slider->track_rect.h = SLIDER_HEIGHT;

    slider->value = (initial_volume < 0) ? 0 : (initial_volume > 100) ? 100 : initial_volume;
    slider->is_dragging = false;

    update_knob_position(slider);
}

// Function to adjust the slider position after initialization
void set_volume_slider_position(VolumeSlider* slider, int x, int y) {
    slider->track_rect.x = x;
    slider->track_rect.y = y;
    update_knob_position(slider);
}

// Handle mouse events for the slider
bool handle_volume_slider_event(VolumeSlider* slider, SDL_Event* e) {
    if (e->type == SDL_MOUSEBUTTONDOWN) {
        int mouse_x, mouse_y;
        SDL_GetMouseState(&mouse_x, &mouse_y);

        if (SDL_PointInRect(&(SDL_Point) { mouse_x, mouse_y }, & slider->knob_rect)) {
            slider->is_dragging = true;
            return true;
        }

        if (SDL_PointInRect(&(SDL_Point) { mouse_x, mouse_y }, & slider->track_rect)) {
            int relative_x = mouse_x - slider->track_rect.x;
            float percentage = (float)relative_x / SLIDER_WIDTH;
            slider->value = (int)(percentage * 100);

            if (slider->value < 0) slider->value = 0;
            if (slider->value > 100) slider->value = 100;

            update_knob_position(slider);
            return true;
        }
    }
    else if (e->type == SDL_MOUSEBUTTONUP) {
        if (slider->is_dragging) {
            slider->is_dragging = false;
            return true;
        }
    }
    else if (e->type == SDL_MOUSEMOTION && slider->is_dragging) {
        int relative_x = e->motion.x - slider->track_rect.x;
        float percentage = (float)relative_x / SLIDER_WIDTH;
        slider->value = (int)(percentage * 100);

        if (slider->value < 0) slider->value = 0;
        if (slider->value > 100) slider->value = 100;

        update_knob_position(slider);
        return true;
    }

    return false;
}

// Render the volume slider with purple colors
void render_volume_slider(SDL_Renderer* renderer, VolumeSlider* slider) {
    SDL_SetRenderDrawColor(renderer, 50, 0, 50, 255);
    SDL_RenderFillRect(renderer, &slider->track_rect);

    SDL_Rect filled_rect = slider->track_rect;
    filled_rect.w = slider->knob_rect.x + (KNOB_WIDTH / 2) - slider->track_rect.x;
    SDL_SetRenderDrawColor(renderer, 150, 0, 150, 255);
    SDL_RenderFillRect(renderer, &filled_rect);

    SDL_SetRenderDrawColor(renderer, 200, 150, 255, 255);
    SDL_RenderFillRect(renderer, &slider->knob_rect);

    SDL_SetRenderDrawColor(renderer, 80, 0, 80, 255);
    SDL_RenderDrawRect(renderer, &slider->knob_rect);
}

// Get current volume (0.0-1.0)
float get_slider_volume(VolumeSlider* slider) {
    return slider->value / 100.0f;
}

// Set volume (0.0-1.0)
void set_slider_volume(VolumeSlider* slider, float volume) {
    slider->value = (int)(volume * 100);
    if (slider->value < 0) slider->value = 0;
    if (slider->value > 100) slider->value = 100;
    update_knob_position(slider);
}

// Load texture from file
SDL_Texture* load_texture(const char* file, SDL_Renderer* renderer) {
    SDL_Texture* texture = NULL;
    SDL_Surface* surface = IMG_Load(file);
    if (surface) {
        texture = SDL_CreateTextureFromSurface(renderer, surface);
        SDL_FreeSurface(surface);
    }
    return texture;
}

// Example usage in main game loop
int main(int argc, char* argv[]) {
    const int WINDOW_WIDTH = 800;
    const int WINDOW_HEIGHT = 600;

    // Initialize SDL, SDL_image, SDL_mixer
    SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO);
    IMG_Init(IMG_INIT_PNG);
    Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048);

    SDL_Window* window = SDL_CreateWindow("Volume Slider Example",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        WINDOW_WIDTH, WINDOW_HEIGHT,
        SDL_WINDOW_SHOWN);
    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);

    // Load background image
    SDL_Texture* background = load_texture("settings_3.png", renderer);
    if (!background) {
        SDL_Log("Failed to load background image: %s", IMG_GetError());
    }

    // Load background music
    Mix_Music* bg_music = Mix_LoadMUS("main_menu.mp3");
    if (!bg_music) {
        SDL_Log("Failed to load music: %s", Mix_GetError());
    }
    else {
        Mix_PlayMusic(bg_music, -1); // Play music infinitely
    }

    // Create a centered volume slider
    VolumeSlider volume_slider;
    init_volume_slider(&volume_slider, WINDOW_WIDTH, 300, 50);

    // Example moving slider to manual position
    set_volume_slider_position(&volume_slider, 60, 160);

    bool running = true;
    while (running) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) {
                running = false;
            }

            if (handle_volume_slider_event(&volume_slider, &e)) {
                float current_volume = get_slider_volume(&volume_slider);
                SDL_Log("Volume changed to: %.2f", current_volume);
                // Adjust music volume according to slider
                Mix_VolumeMusic((int)(current_volume * MIX_MAX_VOLUME));
            }
        }

        SDL_SetRenderDrawColor(renderer, 30, 30, 40, 255);
        SDL_RenderClear(renderer);

        if (background) {
            SDL_RenderCopy(renderer, background, NULL, NULL);
        }

        render_volume_slider(renderer, &volume_slider);

        SDL_RenderPresent(renderer);

        SDL_Delay(16); // ~60 FPS
    }

    // Cleanup
    if (background) {
        SDL_DestroyTexture(background);
    }
    if (bg_music) {
        Mix_FreeMusic(bg_music);
    }
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    Mix_CloseAudio();
    IMG_Quit();
    SDL_Quit();
    return 0;
}
