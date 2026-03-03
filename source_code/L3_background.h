#ifndef L3_BACKGROUND_H
#define L3_BACKGROUND_H

#include <SDL.h>
#include <SDL_image.h>

// Structure to hold background layers
typedef struct {
    SDL_Texture* layer1;  // Far background
    SDL_Texture* layer2;  // Middle background
    SDL_Texture* layer3;  // Near background
    int width;
    int height;
} L3_Background;

// Function declarations
L3_Background* L3_Background_Create(SDL_Renderer* renderer);
void L3_Background_Render(SDL_Renderer* renderer, L3_Background* bg, float cameraX);
void L3_Background_Destroy(L3_Background* bg);

#endif // L3_BACKGROUND_H 