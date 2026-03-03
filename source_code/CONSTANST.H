#ifndef CONSTANST_H
#define CONSTANST_H

// Original fixed screen dimensions
#define SCREEN_WIDTH 800
#define SCREEN_HEIGHT 600
#define PLAYER_HEIGHT 64

// For enemies
#define ENEMY_HEIGHT 64
#define HEALTH_BAR_SPRITES 9
#define ORIGINAL_GROUND_LEVEL (SCREEN_HEIGHT - (SCREEN_HEIGHT/10))  // Ground level in original 800x600 resolution

// Global variables for window scaling
extern int g_window_width;      // Current window width
extern int g_window_height;     // Current window height
extern float g_scale;          // Uniform scale factor (maintains aspect ratio)
extern float g_scaleX;         // Horizontal scale factor
extern float g_scaleY;         // Vertical scale factor

// Calculate ground level based on current window height
#define GROUND_LEVEL (g_window_height - (g_window_height / 10))

// Function to update scaling factors when window is resized
static inline void UpdateWindowScale(int width, int height) {
    g_window_width = width;
    g_window_height = height;
    g_scaleX = (float)width / SCREEN_WIDTH;
    g_scaleY = (float)height / SCREEN_HEIGHT;
    g_scale = (g_scaleX < g_scaleY) ? g_scaleX : g_scaleY;  // Uniform scale
}

#endif // CONSTANST_H