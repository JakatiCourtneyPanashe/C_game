#ifndef L2_BACKGROUND_H
#define L2_BACKGROUND_H

#include <SDL.h>

typedef struct {
    SDL_Texture* texture;
    float x;
    float speed;
    float parallaxFactor;
} L2_Layer;

void L2_initBackground(SDL_Renderer* renderer);
void L2_updateBackground(int playerDirection, float deltaTime);
void L2_renderBackground(SDL_Renderer* renderer);
void L2_cleanupBackground();

#endif // L2_BACKGROUND_H
