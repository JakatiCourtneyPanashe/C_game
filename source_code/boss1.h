/* Created By COURTNEY JAKATI | 26/03/2025 09:00
 * Boss1 header - Defines boss structure and interfaces
 */
#ifndef BOSS1_H
#define BOSS1_H

#include <SDL.h>
#include "player.h"
#include "camera.h"

#ifdef __cplusplus
extern "C" {
#endif

    typedef struct Boss1 {
        // Textures
        SDL_Texture* idleSpriteSheet;
        SDL_Texture* runSpriteSheet;
        SDL_Texture* attackSpriteSheet;
        SDL_Texture* deathSpriteSheet;

        // Animation properties
        int frameWidth;
        int frameHeight;
        int numIdleFrames;
        int numRunFrames;
        int numAttackFrames;
        int numDeathFrames;
        int currentFrame;
        Uint32 frameTime;
        Uint32 frameDelay;
        float scale;

        // Position and movement
        int x, y;
        int width, height;
        int speed;
        int direction;
        int isMoving;
        int isChasing;

        // Combat properties
        int health;
        int maxHealth;
        int isAlive;
        int isAttacking;
        Uint32 lastAttackTime;
        int attackCooldown;
        int hitFlashTimer;
        SDL_Rect hitbox;

        // State management
        int isDying;
        Uint32 deathAnimationStartTime;
        Uint32 lastDamageTime;
        int phase;
        int invulnerable;
        Uint32 invulnerableTimer;
    } Boss1;

    /* Created By SHIWA GUSPER | 26/03/2025 09:30
     * Function declarations
     */
    Boss1* Boss1_Create(SDL_Renderer* renderer, int x, int y);
    void Boss1_Update(Boss1* boss, Player* player, int playerX, int playerY, Uint32 deltaTime);
    void Boss1_Render(Boss1* boss, SDL_Renderer* renderer, Camera* camera);
    void Boss1_TakeDamage(Boss1* boss, int damage, int knockback, int playerFacingRight);
    void Boss1_Destroy(Boss1* boss);

#ifdef __cplusplus
}
#endif

#endif // BOSS1_H