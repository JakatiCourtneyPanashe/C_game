// Created by Courtney Jakati at 14:00 on 23/03/2025
#include "menu.h"
#include "sounds.h"
#include <SDL.h>
#include <SDL_image.h>
#include <SDL_mixer.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "CONSTANST.H"  // For SCREEN_WIDTH, SCREEN_HEIGHT
#include <string.h>
#include "story.h"

static Menu* g_menu = NULL; // Global menu instance

// Created by Gasper Shiwa at 15:15 on 23/03/2025
// Clamps a value between min and max bounds
static int clamp(int value, int min, int max) {
    return (value < min) ? min : (value > max) ? max : value;
}

// Created by Courtney Jakati at 16:30 on 23/03/2025
// Creates and initializes a new menu instance
Menu* Menu_Create(SDL_Renderer* renderer) {
    Menu* menu = (Menu*)malloc(sizeof(Menu));
    if (!menu) {
        printf("Failed to allocate memory for menu!\n");
        return NULL;
    }

    // Initialize all members to default values
    menu->bg_normal = NULL;
    menu->bg_start_glow = NULL;
    menu->bg_exit_glow = NULL;
    menu->bg_settings = NULL;
    menu->renderer = renderer;
    menu->start_clicked = false;
    menu->exit_clicked = false;
    menu->settings_clicked = false;
    menu->is_active = true;

    // Load menu background textures
    menu->bg_normal = IMG_LoadTexture(renderer, "./PNG/Main_Menu.png");
    menu->bg_start_glow = IMG_LoadTexture(renderer, "./PNG/Start_Glow.png");
    menu->bg_exit_glow = IMG_LoadTexture(renderer, "./PNG/Exit_Glow.png");
    menu->bg_settings = IMG_LoadTexture(renderer, "./Settings/settings_3.png");

    // Verify all textures loaded successfully
    if (!menu->bg_normal || !menu->bg_start_glow || !menu->bg_exit_glow || !menu->bg_settings) {
        printf("Failed to load menu textures: %s\n", IMG_GetError());
        Menu_Destroy(menu);
        return NULL;
    }

    // Initialize menu components
    Menu_InitButtons(menu);
    menu->current_state = MENU_NORMAL;
    menu->was_hovering_start = false;
    menu->was_hovering_exit = false;
    menu->was_hovering_settings = false;

    // Initialize volume slider
    init_volume_slider(&menu->volume_slider, SCREEN_WIDTH, 300, Mix_VolumeMusic(-1));

    // Play menu background music
    if (Mix_PlayMusic(menuMusic, -1) == -1) {
        printf("Failed to play menu music: %s\n", Mix_GetError());
    }

    return menu;
}

// Created by Gasper Shiwa at 17:45 on 23/03/2025
// Frees all resources associated with a menu
void Menu_Destroy(Menu* menu) {
    if (!menu) return;

    // Stop menu music
    Mix_HaltMusic();

    // Release texture resources
    if (menu->bg_normal) SDL_DestroyTexture(menu->bg_normal);
    if (menu->bg_start_glow) SDL_DestroyTexture(menu->bg_start_glow);
    if (menu->bg_exit_glow) SDL_DestroyTexture(menu->bg_exit_glow);
    if (menu->bg_settings) SDL_DestroyTexture(menu->bg_settings);

    free(menu);
}

// Created by Courtney Jakati at 18:20 on 23/03/2025
// Initializes button positions and sizes (original 800x600 resolution)
void Menu_InitButtons(Menu* menu) {
    if (!menu) return;

    // Set original button positions (for 800x600)
    menu->start_btn.original_rect = (SDL_Rect){ 342, 377, 110, 54 };   // Start button
    menu->exit_btn.original_rect = (SDL_Rect){ 342, 505, 110, 56 };    // Exit button
    menu->settings_btn.original_rect = (SDL_Rect){ 342, 441, 110, 54 }; // Settings button between Start and Exit

    // Initialize current positions with scaling
    Menu_UpdateButtons(menu);
}

// Created by Gasper Shiwa at 19:05 on 23/03/2025
// Updates button positions based on current window size
void Menu_UpdateButtons(Menu* menu) {
    if (!menu) return;

    // Calculate scale factors for current window size
    float scale_x = (float)g_window_width / SCREEN_WIDTH;
    float scale_y = (float)g_window_height / SCREEN_HEIGHT;

    // Scale start button dimensions and position
    menu->start_btn.rect.x = (int)(menu->start_btn.original_rect.x * scale_x);
    menu->start_btn.rect.y = (int)(menu->start_btn.original_rect.y * scale_y);
    menu->start_btn.rect.w = (int)(menu->start_btn.original_rect.w * scale_x);
    menu->start_btn.rect.h = (int)(menu->start_btn.original_rect.h * scale_y);

    // Scale settings button dimensions and position
    menu->settings_btn.rect.x = (int)(menu->settings_btn.original_rect.x * scale_x);
    menu->settings_btn.rect.y = (int)(menu->settings_btn.original_rect.y * scale_y);
    menu->settings_btn.rect.w = (int)(menu->settings_btn.original_rect.w * scale_x);
    menu->settings_btn.rect.h = (int)(menu->settings_btn.original_rect.h * scale_y);

    // Scale exit button dimensions and position
    menu->exit_btn.rect.x = (int)(menu->exit_btn.original_rect.x * scale_x);
    menu->exit_btn.rect.y = (int)(menu->exit_btn.original_rect.y * scale_y);
    menu->exit_btn.rect.w = (int)(menu->exit_btn.original_rect.w * scale_x);
    menu->exit_btn.rect.h = (int)(menu->exit_btn.original_rect.h * scale_y);
}

// Created by Courtney Jakati at 20:30 on 23/03/2025
// Checks if mouse is hovering over menu buttons and updates menu state
void Menu_CheckHover(Menu* menu, int mouse_x, int mouse_y) {
    if (!menu) return;

    SDL_Point mouse_point = { mouse_x, mouse_y };

    // Check hover state for all buttons
    bool is_hovering_start = SDL_PointInRect(&mouse_point, &menu->start_btn.rect);
    bool is_hovering_exit = SDL_PointInRect(&mouse_point, &menu->exit_btn.rect);
    bool is_hovering_settings = SDL_PointInRect(&mouse_point, &menu->settings_btn.rect);

    // Update hover tracking
    menu->was_hovering_start = is_hovering_start;
    menu->was_hovering_exit = is_hovering_exit;
    menu->was_hovering_settings = is_hovering_settings;

    // Don't update visual state if in settings menu
    if (menu->current_state != MENU_SETTINGS_ACTIVE) {
    // Update menu visual state based on hover
    menu->current_state = is_hovering_start ? MENU_START_GLOW :
        is_hovering_exit ? MENU_EXIT_GLOW :
            is_hovering_settings ? MENU_SETTINGS_GLOW :
        MENU_NORMAL;
    }
}

// Created by Gasper Shiwa at 21:15 on 23/03/2025
// Handles mouse click events on menu buttons
bool Menu_HandleClick(Menu* menu, int mouse_x, int mouse_y) {
    if (!menu) return false;

    SDL_Point mouse_point = { mouse_x, mouse_y };

    // If in settings menu, check for volume slider interaction
    if (menu->current_state == MENU_SETTINGS_ACTIVE) {
        SDL_Event e;
        e.type = SDL_MOUSEBUTTONDOWN;
        e.button.x = mouse_x;
        e.button.y = mouse_y;
        if (handle_volume_slider_event(&menu->volume_slider, &e)) {
            // Update music volume
            Mix_VolumeMusic((int)(get_slider_volume(&menu->volume_slider) * MIX_MAX_VOLUME));
            return true;
        }
        return false;
    }

    // Check start button click
    if (SDL_PointInRect(&mouse_point, &menu->start_btn.rect)) {
        menu->start_clicked = true;
        menu->is_active = false;
        return true;
    }

    // Check settings button click
    if (SDL_PointInRect(&mouse_point, &menu->settings_btn.rect)) {
        menu->settings_clicked = true;
        menu->current_state = MENU_SETTINGS_ACTIVE;
        // Initialize volume slider with current music volume
        init_volume_slider(&menu->volume_slider, g_window_width, 300, Mix_VolumeMusic(-1));
        return true;
    }

    // Check exit button click
    if (SDL_PointInRect(&mouse_point, &menu->exit_btn.rect)) {
        menu->exit_clicked = true;
        menu->is_active = false;
        // Set quit flag to true to exit the game
        SDL_Event quit_event;
        quit_event.type = SDL_QUIT;
        SDL_PushEvent(&quit_event);
        return true;
    }

    return false;
}

// Created by Courtney Jakati at 22:00 on 23/03/2025
// Renders the menu with current state
void Menu_Render(Menu* menu) {
    if (!menu || !menu->renderer) return;

    // Clear screen with black background
    SDL_SetRenderDrawColor(menu->renderer, 0, 0, 0, 255);
    SDL_RenderClear(menu->renderer);

    // Create destination rect that fills the entire window
    SDL_Rect dest_rect = { 0, 0, g_window_width, g_window_height };
    SDL_Texture* texture = NULL;

    // Select appropriate texture based on current state
    switch (menu->current_state) {
    case MENU_START_GLOW: texture = menu->bg_start_glow; break;
        case MENU_EXIT_GLOW: texture = menu->bg_exit_glow; break;
        case MENU_SETTINGS_GLOW: texture = menu->bg_settings; break;
        case MENU_SETTINGS_ACTIVE:
            texture = menu->bg_settings;
            // Render the volume slider
            render_volume_slider(menu->renderer, &menu->volume_slider);
            break;
        default: texture = menu->bg_normal; break;
    }

    // Render the selected texture
    if (texture) {
        SDL_RenderCopy(menu->renderer, texture, NULL, &dest_rect);
    }

    // If in settings menu, render the volume slider
    if (menu->current_state == MENU_SETTINGS_ACTIVE) {
        render_volume_slider(menu->renderer, &menu->volume_slider);
    }

    // Update the screen
    SDL_RenderPresent(menu->renderer);
}

// Handle keyboard events for the menu
void Menu_HandleKeyEvent(Menu* menu, SDL_Event* e) {
    if (!menu || !e) return;

    if (e->type == SDL_KEYDOWN) {
        if (e->key.keysym.sym == SDLK_ESCAPE) {
            // If in settings menu, return to main menu
            if (menu->current_state == MENU_SETTINGS_ACTIVE) {
                menu->current_state = MENU_NORMAL;
                menu->settings_clicked = false;
            }
        }
    }
}