#include "L3_background.h"
#include <stdio.h>

L3_Background* L3_Background_Create(SDL_Renderer* renderer) {
    L3_Background* bg = (L3_Background*)malloc(sizeof(L3_Background));
    if (!bg) {
        SDL_Log("Failed to allocate memory for L3_Background");
        return NULL;
    }

    // Load single background layer
    SDL_Surface* surface = IMG_Load("./L3_background/magic.jpg");

    if (!surface) {
        SDL_Log("Failed to load background image: %s", IMG_GetError());
        free(bg);
        return NULL;
    }

    // Create texture from surface
    bg->layer1 = SDL_CreateTextureFromSurface(renderer, surface);
    
    // Set other layers to the same texture for compatibility
    bg->layer2 = bg->layer1;
    bg->layer3 = bg->layer1;

    // Free surface
    SDL_FreeSurface(surface);

    if (!bg->layer1) {
        SDL_Log("Failed to create background texture: %s", SDL_GetError());
        L3_Background_Destroy(bg);
        return NULL;
    }

    // Get texture dimensions
    SDL_QueryTexture(bg->layer1, NULL, NULL, &bg->width, &bg->height);

    return bg;
}

void L3_Background_Render(SDL_Renderer* renderer, L3_Background* bg, float cameraX) {
    if (!bg || !renderer) return;

    // Get window dimensions
    int windowWidth, windowHeight;
    SDL_GetRendererOutputSize(renderer, &windowWidth, &windowHeight);

    // Calculate parallax scrolling positions with stronger effect
    float parallax1 = cameraX * 0.05f;  // Far background moves slowest
    float parallax2 = cameraX * 0.15f;  // Middle background moves faster
    float parallax3 = cameraX * 0.25f;  // Near background moves fastest

    // Create source and destination rectangles
    SDL_Rect src = { 0, 0, bg->width, bg->height };
    SDL_Rect dst = { 0, 0, windowWidth, windowHeight };  // Stretch to window width

    // Set blend mode for smooth rendering
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);

    // Render each layer with parallax effect and stretching
    // Layer 1 (Far background)
    dst.x = -(int)parallax1 % windowWidth;
    SDL_RenderCopy(renderer, bg->layer1, &src, &dst);
    dst.x += windowWidth;
    SDL_RenderCopy(renderer, bg->layer1, &src, &dst);
    dst.x += windowWidth;
    SDL_RenderCopy(renderer, bg->layer1, &src, &dst);

    // Layer 2 (Middle background)
    dst.x = -(int)parallax2 % windowWidth;
    SDL_RenderCopy(renderer, bg->layer2, &src, &dst);
    dst.x += windowWidth;
    SDL_RenderCopy(renderer, bg->layer2, &src, &dst);
    dst.x += windowWidth;
    SDL_RenderCopy(renderer, bg->layer2, &src, &dst);

    // Layer 3 (Near background)
    dst.x = -(int)parallax3 % windowWidth;
    SDL_RenderCopy(renderer, bg->layer3, &src, &dst);
    dst.x += windowWidth;
    SDL_RenderCopy(renderer, bg->layer3, &src, &dst);
    dst.x += windowWidth;
    SDL_RenderCopy(renderer, bg->layer3, &src, &dst);

    // Reset blend mode
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}

void L3_Background_Destroy(L3_Background* bg) {
    if (!bg) return;

    if (bg->layer1) SDL_DestroyTexture(bg->layer1);

    free(bg);
} 