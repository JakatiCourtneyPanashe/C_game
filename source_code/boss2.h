/* Created By SHIWA GUSPER | 26/03/2025 10:00
 * Boss2 header - Interface for second boss implementation
 */
#ifndef BOSS2_H
#define BOSS2_H

#include <SDL.h>
#include "player.h"
#include "camera.h"

typedef struct Boss2 {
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
    int x;
    int y;
    int width;
    int height;
    int speed;
    int direction;
    int isMoving;
    int isChasing;

    // Combat properties
    int health;
    int maxHealth;
    int isAttacking;
    Uint32 lastAttackTime;
    int attackCooldown;
    int isAlive;
    int isDying;
    Uint32 deathAnimationStartTime;
    int phase;
    int invulnerable;
    int invulnerableTimer;
    int hitFlashTimer;
    Uint32 lastDamageTime;

    // Hitbox
    SDL_Rect hitbox;

    // Weapon hitbox
    SDL_Rect weaponHitbox;
} Boss2;

/* Creation/Destruction */
Boss2* Boss2_Create(SDL_Renderer* renderer, int x, int y);
void Boss2_Destroy(Boss2* boss);

/* Game loop functions */
void Boss2_Update(Boss2* boss, Player* player, int playerX, int playerY, Uint32 deltaTime);
void Boss2_Render(Boss2* boss, SDL_Renderer* renderer, Camera* camera);

/* Combat */
void Boss2_TakeDamage(Boss2* boss, int damage, int knockback, int playerFacingRight);

#endif // BOSS2_H
