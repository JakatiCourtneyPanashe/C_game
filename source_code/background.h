#ifndef BACKGROUND_H
#define BACKGROUND_H

// Created by Courtney Jakati at 18:00 on 18/03/2025
#include <SDL.h>

#ifdef __cplusplus
extern "C" {
#endif
// Created by Courtney Jakati at 19:00 on 18/03/2025
// Structure representing a parallax background layer
typedef struct {
    SDL_Texture* texture; // Texture of the layer
    float x;
    float y;         // X position of the layer
    float speedFactor;  // Parallax speed (0.0-1.0)

    int width;
    int height;
    int speed;           // Speed of movement relative to the player
} Layer;

// Created by Gusper Shiwa at 19:30 on 18/03/2025
#define SCREEN_WIDTH 800
#define SCREEN_HEIGHT 600
#define NUM_LAYERS 8
#define FARTHEST_LAYER_SPEED 0.1f
#define NEAREST_LAYER_SPEED 1.0f

// Created by Gusper Shiwa at 22:10 on 20/03/2025
// Initializes background layers by loading textures
void initBackground(SDL_Renderer* renderer);

// Created by Courtney Jakati at 10:15 on 21/03/2025
// Updates the position of background layers based on player movement
void updateBackground(int playerDirection);

// Created by Gusper Shiwa at 14:30 on 21/03/2025
// Renders the background layers onto the screen
void renderBackground(SDL_Renderer* renderer);

// Created by Courtney Jakati at 16:45 on 22/03/2025
// Frees memory and cleans up background resources
void cleanupBackground();


#ifdef __cplusplus
}
#endif

// Created by Gusper Shiwa at 14:30 on 21/03/2025
#endif // PLAYER_H

