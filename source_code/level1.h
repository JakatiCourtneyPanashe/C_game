/* Created By COURTNEY JAKATI | 24/03/2025 14:00
 * Level1 header - Defines level structure and interfaces
 */
#ifndef LEVEL1_H
#define LEVEL1_H

#include <SDL.h>
#include "player.h"
#include "enemy.h"
#include "boss1.h"
#include "background.h"
#include "camera.h"

#ifdef __cplusplus
extern "C" {
#endif
#define MAX_ENEMIES 10
    extern Enemy* level1_enemies[MAX_ENEMIES];
    Player* getPlayer(); // Declaration to access the player from other files


    typedef struct {
        SDL_Texture* scoreTexture;
        SDL_Rect scoreRect;
        int score;
        int maxScore;

    } Scoreboard;

    /* Created By SHIWA GUSPER | 24/03/2025 15:30
     * Initialization with sprite parameters
     */
    void initLevel(SDL_Renderer* renderer,
        const char* idlePath, const char* runPath,
        const char* jumpPath, const char* attackPath, const char* attack2Path,
        int frameWidth, int frameHeight,
        int numFrames, Uint32 frameDelay);

    /* Created By COURTNEY JAKATI | 24/03/2025 16:00
     * Game loop functions
     */
    void updateLevel(SDL_Renderer* renderer, const Uint8* keystate, Uint32 deltaTime);
    void renderLevel(SDL_Renderer* renderer, Camera* camera);

    /* Created By SHIWA GUSPER | 24/03/2025 16:30
     * Level state management
     */
    int isLevelComplete();
    void destroyLevel();

    extern bool showBossDefeatedMessage;
    extern bool showEnterPrompt;
    extern Uint32 messageStartTime;

#ifdef __cplusplus
}
#endif

#endif // LEVEL1_H