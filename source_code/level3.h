/* Created By COURTNEY JAKATI | 27/03/2025 14:00
 * Level3 header - Defines level structure and interfaces
 */
#ifndef LEVEL3_H
#define LEVEL3_H

#include <SDL.h>
#include "player.h"
#include "enemy.h"
#include "L3_background.h"
#include "camera.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MAX_ENEMIES 15
extern Enemy* level3_enemies[MAX_ENEMIES];
Player* getPlayer();

typedef struct {
    SDL_Texture* scoreTexture;
    SDL_Rect scoreRect;
    int score;
    int maxScore;
} Level3Scoreboard;

extern bool showBossDefeatedMessage;
extern bool showEnterPrompt;
extern Uint32 messageStartTime;

void initLevel3(SDL_Renderer* renderer,
    const char* idlePath, const char* runPath,
    const char* jumpPath, const char* attackPath, const char* attack2Path,
    int frameWidth, int frameHeight,
    int numFrames, Uint32 frameDelay);
//void Enemy_Update_Level3(Enemy* enemy, Player* player, float playerX, float playerY, Uint32 deltaTime, float chaseDistance, float attackRange);

void updateLevel3(SDL_Renderer* renderer, const Uint8* keystate, Uint32 deltaTime, Camera* camera);
void renderLevel3(SDL_Renderer* renderer, Camera* camera);
void restartLevel3(SDL_Renderer* renderer);
int isLevel3Complete();
void destroyLevel3();

#ifdef __cplusplus
}
#endif

#endif // LEVEL3_H 