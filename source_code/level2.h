/* Created By COURTNEY JAKATI | 26/03/2025 14:00
 * Level2 header - Defines level structure and interfaces
 */
#ifndef LEVEL2_H
#define LEVEL2_H

#include <SDL.h>
#include "player.h"
#include "enemy.h"
#include "boss2.h"
#include "boss1.h"
#include "L2_background.h"
#include "camera.h"

#ifdef __cplusplus
extern "C" {
#endif

#define SCREEN_WIDTH 800
#define SCREEN_HEIGHT 600
#define GROUND_LEVEL (SCREEN_HEIGHT - 50)
#define MAX_ENEMIES 19  // Updated to match the new value
extern Enemy* level2_enemies[19];  // Match MAX_ENEMIES constant
Player* getPlayer(); // Declaration to access the player from other files

// Tile structure
typedef struct {
    SDL_Texture* texture;
    SDL_Rect srcRect;   // Source rectangle for the tileset
    SDL_Rect destRect;  // Destination rectangle for rendering
} Tile;

// Platform structures
//static Tile platform1;
//static Tile platform2;

typedef struct {
    SDL_Texture* scoreTexture;
    SDL_Rect scoreRect;
    int score;
} L2_Scoreboard;

typedef struct {
    int x, y;               // Position
    int width, height;      // Visual dimensions
    int collisionHeight;    // Just the top part for collision (THIS IS IT)
    int collisionOffsetY;   // Vertical offset for collision box
    bool isActive;          // Whether platform should be processed
} Platform;

/* Created By SHIWA GUSPER | 26/03/2025 15:30
 * Initialization with sprite parameters
 */
void initLevel2(SDL_Renderer* renderer,
    const char* idlePath, const char* runPath,
    const char* jumpPath, const char* attackPath,const char* attack2Path,
    int frameWidth, int frameHeight,
    int numFrames, Uint32 frameDelay);

/* Created By COURTNEY JAKATI | 26/03/2025 16:00
 * Game loop functions
 */
void updateLevel2(SDL_Renderer* renderer, const Uint8* keystate, Uint32 deltaTime, Camera* camera);
void renderLevel2(SDL_Renderer* renderer, Camera* camera);

/* Created By SHIWA GUSPER | 26/03/2025 16:30
 * Level state management
 */
int isLevel2Complete();
void destroyLevel2();
void restartLevel2(SDL_Renderer* renderer);

extern bool showBossDefeatedMessage;
extern bool showEnterPrompt;
extern Uint32 messageStartTime;

#ifdef __cplusplus
}
#endif

#endif // LEVEL2_H 