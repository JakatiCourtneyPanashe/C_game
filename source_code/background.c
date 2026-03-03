/* Created By COURTNEY JAKATI | 27/03/2025 11:00
 * Background System - Handles parallax scrolling backgrounds
 * Features:
 * - 8-layer parallax effect with independent speeds
 * - Smooth acceleration/deceleration
 * - Seamless infinite scrolling
 * - Resolution-independent rendering
 */

#include "background.h"
#include "CONSTANST.H"
#include <SDL_image.h>
#include <stdio.h>

 /* Created By GUSPER SHIWA | 27/03/2025 11:15
  * Layer Configuration:
  * - NUM_LAYERS defined in background.h
  * - Speeds range from 0.2f (far background) to 2.0f (close foreground)
  * - Creates depth perception through parallax effect
  */
Layer layers[NUM_LAYERS];
float layerSpeeds[NUM_LAYERS] = { 0.2f, 0.4f, 0.6f, 0.8f, 1.0f, 1.2f, 1.5f, 2.0f };

/* Created By COURTNEY JAKATI | 27/03/2025 11:30
 * initBackground - Initializes all background layers
 * Parameters:
 *   renderer - SDL rendering context
 * Loads textures and sets initial positions/speeds
 */
void initBackground(SDL_Renderer* renderer) {
    const char* layerPaths[NUM_LAYERS] = {
        "./backgrounds/The Dawn/Layers/1.png",  // Furthest back
        "./backgrounds/The Dawn/Layers/2.png",
        "./backgrounds/The Dawn/Layers/3.png",
        "./backgrounds/The Dawn/Layers/4.png",
        "./backgrounds/The Dawn/Layers/5.png",
        "./backgrounds/The Dawn/Layers/6.png",
        "./backgrounds/The Dawn/Layers/7.png",
        "./backgrounds/The Dawn/Layers/8.png"   // Closest front
    };

    for (int i = 0; i < NUM_LAYERS; i++) {
        layers[i].texture = IMG_LoadTexture(renderer, layerPaths[i]);
        if (!layers[i].texture) {
            printf("Failed to load layer %d: %s\n", i + 1, IMG_GetError());
            return;
        }

        layers[i].x = 0;            // Initial horizontal position
        layers[i].speed = layerSpeeds[i];  // Set parallax speed
    }
}

/* Created By GUSPER SHIWA | 27/03/2025 12:00
 * updateBackground - Handles dynamic layer movement
 * Parameters:
 *   playerDirection - -1 (left), 0 (none), 1 (right)
 * Features:
 * - Smooth acceleration/deceleration physics
 * - Speed-appropriate parallax movement
 * - Seamless infinite scrolling
 */
void updateBackground(int playerDirection) {
    static float scrollSpeed = 0;
    const float acceleration = 0.2f;    // Rate of speed increase
    const float maxSpeed = 5.0f;        // Maximum movement speed

    /* Velocity Management */
    if (playerDirection != 0) {
        scrollSpeed += acceleration;
        if (scrollSpeed > maxSpeed) scrollSpeed = maxSpeed;
    }
    else {
        scrollSpeed *= 0.9f;  // Gradual slowdown
        if (scrollSpeed < 0.1f) scrollSpeed = 0;
    }

    /* Layer Position Updates */
    for (int i = 0; i < NUM_LAYERS; i++) {
        layers[i].x -= playerDirection * layerSpeeds[i] * scrollSpeed;

        /* Infinite Wrapping Logic */
        if (layers[i].x <= -SCREEN_WIDTH) {
            layers[i].x += SCREEN_WIDTH;
        }
        else if (layers[i].x >= SCREEN_WIDTH) {
            layers[i].x -= SCREEN_WIDTH;
        }
    }
}

/* Created By COURTNEY JAKATI | 27/03/2025 12:30
 * renderBackground - Draws all background layers
 * Parameters:
 *   renderer - SDL rendering context
 * Features:
 * - Handles screen scaling automatically
 * - Draws three copies of each layer for seamless wrapping
 * - Ordered back-to-front based on layer index
 */
void renderBackground(SDL_Renderer* renderer) {
    int scaled_width = (int)(SCREEN_WIDTH * g_scaleX);
    int scaled_height = (int)(SCREEN_HEIGHT * g_scaleY);

    for (int i = 0; i < NUM_LAYERS; i++) {
        int x_pos = (int)layers[i].x;

        /* Three rendering positions for seamless wrapping */
        SDL_Rect rect1 = { x_pos, 0, scaled_width, scaled_height };
        SDL_Rect rect2 = { x_pos + scaled_width, 0, scaled_width, scaled_height };
        SDL_Rect rect3 = { x_pos - scaled_width, 0, scaled_width, scaled_height };

        SDL_RenderCopy(renderer, layers[i].texture, NULL, &rect1);
        SDL_RenderCopy(renderer, layers[i].texture, NULL, &rect2);
        SDL_RenderCopy(renderer, layers[i].texture, NULL, &rect3);
    }
}

/* Created By GUSPER SHIWA | 27/03/2025 13:00
 * cleanupBackground - Releases all background resources
 * Safely destroys all loaded textures
 * Should be called during game shutdown
 */
void cleanupBackground() {
    for (int i = 0; i < NUM_LAYERS; i++) {
        if (layers[i].texture) {
            SDL_DestroyTexture(layers[i].texture);
            layers[i].texture = NULL;
        }
    }
}