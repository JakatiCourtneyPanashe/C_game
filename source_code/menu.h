// Created by Courtney Jakati at 14:00 on 22/03/2025
#ifndef MENU_H
#define MENU_H

#include <SDL.h>
#include <stdbool.h>
#include <SDL_image.h>
#include "CONSTANST.H"

// Created by Gasper Shiwa at 15:30 on 22/03/2025
// Enum representing different visual states of the menu
typedef enum {
    MENU_NORMAL,      // Default menu state (no buttons highlighted)
    MENU_START_GLOW,  // Start button is highlighted
    MENU_EXIT_GLOW,   // Exit button is highlighted
    MENU_SETTINGS_GLOW, // Settings button is highlighted
    MENU_SETTINGS_ACTIVE // Settings menu is active
} MenuState;

// Created by Courtney Jakati at 16:45 on 22/03/2025
// Structure representing a menu button with both current and original dimensions
typedef struct {
    SDL_Rect rect;          // Current screen position and dimensions (scaled)
    SDL_Rect original_rect; // Original position and dimensions (for 800x600 resolution)
} MenuButton;

// Volume slider structure
typedef struct {
    SDL_Rect track_rect;     // The slider track dimensions
    SDL_Rect knob_rect;      // The draggable knob dimensions
    int value;               // 0-100 representing percentage
    bool is_dragging;        // Is the user currently dragging the knob?
} VolumeSlider;

// Created by Gasper Shiwa at 17:15 on 22/03/2025
// Main menu structure containing all menu components and state
typedef struct {
    // Menu background textures
    SDL_Texture* bg_normal;      // Default background texture
    SDL_Texture* bg_start_glow;  // Background with start button highlighted
    SDL_Texture* bg_exit_glow;   // Background with exit button highlighted
    SDL_Texture* bg_settings;    // Settings menu background texture

    SDL_Renderer* renderer;      // Reference to the SDL renderer

    // Menu buttons
    MenuButton start_btn;        // Start game button
    MenuButton exit_btn;         // Exit game button
    MenuButton settings_btn;     // Settings button

    // Volume control
    VolumeSlider volume_slider;  // Volume control slider

    // Menu state variables
    MenuState current_state;     // Current visual state of the menu
    bool was_hovering_start;     // Track if mouse was previously over start button
    bool was_hovering_exit;      // Track if mouse was previously over exit button
    bool was_hovering_settings;  // Track if mouse was previously over settings button
    bool start_clicked;          // Flag indicating start button was clicked
    bool exit_clicked;           // Flag indicating exit button was clicked
    bool settings_clicked;       // Flag indicating settings button was clicked
    bool is_active;              // Flag indicating if menu is currently active
} Menu;

// Created by Courtney Jakati at 18:30 on 22/03/2025
// Function prototypes

// Creates and initializes a new menu instance
Menu* Menu_Create(SDL_Renderer* renderer);

// Frees all resources associated with a menu
void Menu_Destroy(Menu* menu);

// Initializes button positions and sizes
void Menu_InitButtons(Menu* menu);

// Updates button positions based on current window size
void Menu_UpdateButtons(Menu* menu);

// Checks if mouse is hovering over menu buttons
void Menu_CheckHover(Menu* menu, int mouse_x, int mouse_y);

// Handles mouse click events on menu buttons
// Returns true if a button was clicked that should exit the menu
bool Menu_HandleClick(Menu* menu, int mouse_x, int mouse_y);

// Renders the menu with current state
void Menu_Render(Menu* menu);

// Handle keyboard events for the menu
void Menu_HandleKeyEvent(Menu* menu, SDL_Event* e);

// Volume slider functions
void init_volume_slider(VolumeSlider* slider, int window_width, int y, int initial_volume);
bool handle_volume_slider_event(VolumeSlider* slider, SDL_Event* e);
void render_volume_slider(SDL_Renderer* renderer, VolumeSlider* slider);
float get_slider_volume(VolumeSlider* slider);
void set_slider_volume(VolumeSlider* slider, float volume);

// Created by Gasper Shiwa at 19:00 on 22/03/2025
#endif // MENU_H