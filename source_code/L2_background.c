/* L2_Background.c - Night City Background System
 * Created By [Your Name] | [Current Date]
 * Features:
 * - Urban night theme with neon elements
 * - Faster parallax speeds for intense gameplay
 * - Dynamic lighting effects capability
 */

#include "L2_background.h"  // Level 2 specific header
#include "CONSTANST.H"
#include <SDL_image.h>
#include <stdio.h>
#include <math.h>

 // Level 2 specific configuration
#define NUM_L2_LAYERS 12
#define L2_MAX_SPEED 5.0f  // Reduced for smoother scrolling
#define L2_ACCELERATION 0.2f

// Level 2 background layers - adjusted speeds for better depth effect
static L2_Layer layers[NUM_L2_LAYERS];
static float l2_layerSpeeds[NUM_L2_LAYERS] = {
      0.00f,  // Sky
    0.06f,
    0.10f,
    0.14f,
    0.18f,
    0.22f,
    0.26f,
    0.30f,
    0.34f,
    0.38f,
    0.42f,
    0.46f   // Ground
};

static float layerSpeeds[NUM_L2_LAYERS] = { 0.0f, 0.04f, 0.08f, 0.12f, 0.16f, 0.20f, 0.24f, 0.28f, 0.32f, 0.36f, 0.40f, 0.44f };
/* Initialize Level 2 Background */
void L2_initBackground(SDL_Renderer* renderer) {
    if (!renderer) {
        printf("Error: Null renderer passed to L2_initBackground\n");
        return;
    }

    const char* l2_layerPaths[NUM_L2_LAYERS] = {
        "./backgrounds/Free Pixel Art Forest/PNG/Background layers/12.png", // Sky
        "./backgrounds/Free Pixel Art Forest/PNG/Background layers/11.png", // Far trees
        "./backgrounds/Free Pixel Art Forest/PNG/Background layers/10.png", // Back trees
        "./backgrounds/Free Pixel Art Forest/PNG/Background layers/9.png",  // Mid trees
        "./backgrounds/Free Pixel Art Forest/PNG/Background layers/8.png",  // Front trees top
        "./backgrounds/Free Pixel Art Forest/PNG/Background layers/7.png",  // Tree trunks back
        "./backgrounds/Free Pixel Art Forest/PNG/Background layers/6.png",  // Tree trunks mid
        "./backgrounds/Free Pixel Art Forest/PNG/Background layers/5.png",  // Tree trunks front
        "./backgrounds/Free Pixel Art Forest/PNG/Background layers/4.png",  // Bush back
        "./backgrounds/Free Pixel Art Forest/PNG/Background layers/3.png",  // Bush mid
        "./backgrounds/Free Pixel Art Forest/PNG/Background layers/2.png",  // Bush front
        "./backgrounds/Free Pixel Art Forest/PNG/Background layers/1.png"   // Ground
    };

    // Initialize all textures to NULL first
    for (int i = 0; i < NUM_L2_LAYERS; i++) {
        layers[i].texture = NULL;
    }

    // Load each texture
    for (int i = 0; i < NUM_L2_LAYERS; i++) {
        SDL_Surface* surface = IMG_Load(l2_layerPaths[i]);
        if (!surface) {
            printf("Failed to load Level 2 layer %d surface: %s\n", i + 1, IMG_GetError());
            printf("Path attempted: %s\n", l2_layerPaths[i]);
            continue;
        }

        // Convert surface to display format and set blend mode
        SDL_Surface* optimizedSurface = SDL_ConvertSurfaceFormat(surface, SDL_PIXELFORMAT_RGBA32, 0);
        SDL_FreeSurface(surface);

        if (!optimizedSurface) {
            printf("Failed to optimize surface for layer %d: %s\n", i + 1, SDL_GetError());
            continue;
        }

        // Create texture from optimized surface
        layers[i].texture = SDL_CreateTextureFromSurface(renderer, optimizedSurface);
        SDL_FreeSurface(optimizedSurface);

        if (!layers[i].texture) {
            printf("Failed to create texture for Level 2 layer %d: %s\n", i + 1, SDL_GetError());
            continue;
        }

        // Set texture blend mode
        SDL_SetTextureBlendMode(layers[i].texture, SDL_BLENDMODE_BLEND);

        layers[i].x = 0;
        layers[i].speed = l2_layerSpeeds[i];
        layers[i].parallaxFactor = 1.0f + (i * 0.08f);
    }
}

/* Update Level 2 Background */
void  L2_updateBackground(int playerDirection, float deltaTime) {
    static float scrollSpeed = 0;
    const float acceleration = 150.0f;    // pixels/sec^2
    const float maxSpeed = 300.0f;        // max scroll speed in pixels/sec

    // Adjust scroll speed based on player movement
    if (playerDirection != 0) {
        scrollSpeed += acceleration * deltaTime;
        if (scrollSpeed > maxSpeed) scrollSpeed = maxSpeed;
    }
    else {
        scrollSpeed *= (1.0f - 3.0f * deltaTime);  // exponential slowdown
        if (scrollSpeed < 1.0f) scrollSpeed = 0;
    }

    // Update each layer's position (parallax effect)
    for (int i = 0; i < NUM_L2_LAYERS; i++) {
        float effectiveSpeed = fminf(scrollSpeed * deltaTime, 10.0f);  // cap how fast it moves per frame
        layers[i].x -= playerDirection * l2_layerSpeeds[i] * effectiveSpeed;


        // Wrap around screen
        if (layers[i].x <= -SCREEN_WIDTH) {
            layers[i].x += SCREEN_WIDTH;
        }
        else if (layers[i].x >= SCREEN_WIDTH) {
            layers[i].x -= SCREEN_WIDTH;
        }
    }
}


/* Render Level 2 Background */
void L2_renderBackground(SDL_Renderer* renderer) {
    // Set a darker background color to match the mood
    SDL_SetRenderDrawColor(renderer, 15, 20, 35, 255);
    SDL_RenderClear(renderer);

    // Cache screen dimensions
    const int screenW = SCREEN_WIDTH;
    const int screenH = SCREEN_HEIGHT;

    // Render layers from back to front
    for (int i = 0; i < NUM_L2_LAYERS; i++) {
        if (!layers[i].texture) continue;

        // Get the texture dimensions
        int textureW, textureH;
        SDL_QueryTexture(layers[i].texture, NULL, NULL, &textureW, &textureH);

        // Calculate scaling while preserving pixel art quality
        float scale = (float)screenH / textureH;
        int scaledWidth = (int)(textureW * scale);

        // Calculate the number of copies needed to fill the screen plus buffer
        int numCopies = (screenW / scaledWidth) + 4; // Increased buffer copies

        // Calculate base position with extra width for smoother scrolling
        int baseX = (int)layers[i].x;
        
        // Start rendering from further left to ensure smooth scrolling
        int startX = baseX - (scaledWidth * 2);

        // Render copies with overlap
        SDL_Rect destRect = { startX, 0, scaledWidth, screenH };
        for (int j = 0; j < numCopies; j++) {
            SDL_RenderCopy(renderer, layers[i].texture, NULL, &destRect);
            destRect.x += scaledWidth;
        }
    }
}

/* Cleanup Level 2 Resources */
void L2_cleanupBackground() {
    for (int i = 0; i < NUM_L2_LAYERS; i++) {
        if (layers[i].texture) {
            SDL_DestroyTexture(layers[i].texture);
            layers[i].texture = NULL;
        }
    }
}
