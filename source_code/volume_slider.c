#include "menu.h"
#include <SDL.h>

// Slider dimensions
#define SLIDER_WIDTH 680
#define SLIDER_HEIGHT 20
#define KNOB_WIDTH 20
#define KNOB_HEIGHT 30

// Function to update knob position based on current value
static void update_knob_position(VolumeSlider* slider) {
    if (!slider) return;
    
    slider->knob_rect.w = KNOB_WIDTH;
    slider->knob_rect.h = KNOB_HEIGHT;
    slider->knob_rect.y = slider->track_rect.y - (KNOB_HEIGHT - SLIDER_HEIGHT) / 2;

    float percentage = slider->value / 100.0f;
    slider->knob_rect.x = slider->track_rect.x +
        (int)(percentage * (SLIDER_WIDTH - KNOB_WIDTH));
}

// Initialize a volume slider at center position
void init_volume_slider(VolumeSlider* slider, int window_width, int y, int initial_volume) {
    if (!slider) return;

    int centered_x = (window_width - SLIDER_WIDTH) / 2;

    slider->track_rect.x = centered_x;
    slider->track_rect.y = 175;
    slider->track_rect.w = SLIDER_WIDTH;
    slider->track_rect.h = SLIDER_HEIGHT;

    // Convert SDL_mixer volume (0-128) to slider value (0-100)
    slider->value = (initial_volume < 0) ? 0 : (initial_volume > 128) ? 100 : (int)((initial_volume / 128.0f) * 100);
    slider->is_dragging = false;

    update_knob_position(slider);
}

// Handle mouse events for the slider
bool handle_volume_slider_event(VolumeSlider* slider, SDL_Event* e) {
    if (!slider || !e) return false;

    if (e->type == SDL_MOUSEBUTTONDOWN) {
        int mouse_x, mouse_y;
        SDL_GetMouseState(&mouse_x, &mouse_y);

        if (SDL_PointInRect(&(SDL_Point) { mouse_x, mouse_y }, &slider->knob_rect)) {
            slider->is_dragging = true;
            return true;
        }

        if (SDL_PointInRect(&(SDL_Point) { mouse_x, mouse_y }, &slider->track_rect)) {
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
    if (!renderer || !slider) return;

    // Draw slider track background
    SDL_SetRenderDrawColor(renderer, 50, 0, 50, 255);
    SDL_RenderFillRect(renderer, &slider->track_rect);

    // Draw filled portion of the track
    SDL_Rect filled_rect = slider->track_rect;
    filled_rect.w = slider->knob_rect.x + (KNOB_WIDTH / 2) - slider->track_rect.x;
    SDL_SetRenderDrawColor(renderer, 150, 0, 150, 255);
    SDL_RenderFillRect(renderer, &filled_rect);

    // Draw slider knob
    SDL_SetRenderDrawColor(renderer, 200, 150, 255, 255);
    SDL_RenderFillRect(renderer, &slider->knob_rect);

    // Draw knob border
    SDL_SetRenderDrawColor(renderer, 80, 0, 80, 255);
    SDL_RenderDrawRect(renderer, &slider->knob_rect);
}

// Get current volume (0.0-1.0)
float get_slider_volume(VolumeSlider* slider) {
    if (!slider) return 0.0f;
    return slider->value / 100.0f;
}

// Set volume (0.0-1.0)
void set_slider_volume(VolumeSlider* slider, float volume) {
    if (!slider) return;
    
    slider->value = (int)(volume * 100);
    if (slider->value < 0) slider->value = 0;
    if (slider->value > 100) slider->value = 100;
    update_knob_position(slider);
} 