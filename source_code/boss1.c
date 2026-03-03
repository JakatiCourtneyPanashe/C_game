/* Created By SHIWA GUSPER | 26/03/2025 10:00
 * Boss1 implementation - Boss behavior and rendering
 */
#include "boss1.h"
#include "sounds.h"
#include <stdio.h>
#include <stdlib.h>
#include <SDL_image.h>
#include "config.h"
#include "camera.h"
#include "player.h"
#include <SDL_mixer.h>

 /* Created By COURTNEY JAKATI | 26/03/2025 10:30
  * Boss constants and configuration
  */
#define PI 3.14159265
#define GROUND_LEVEL 500
#define BOSS_DEATH_ANIMATION_DURATION 2000
#define DEBUG_MODE 1

  // Image paths
const char* bossIdleImagePath = "./Sprites/Sprites/with_outline/IDLE.png";
const char* bossRunImagePath = "./Sprites/Sprites/with_outline/FLYING.png";
const char* bossAttackImagePath = "./Sprites/Sprites/with_outline/ATTACK.png";
const char* bossDeathImagePath = "./Sprites/Sprites/with_outline/DEATH.png";

/* Created By SHIWA GUSPER | 26/03/2025 11:00
 * Create boss instance and load resources
 */
Boss1* Boss1_Create(SDL_Renderer* renderer, int x, int y) {
    Boss1* boss = (Boss1*)malloc(sizeof(Boss1));
    if (!boss) {
        printf("Failed to allocate memory for boss!\n");
        return NULL;
    }

    // Initialize textures
    boss->idleSpriteSheet = IMG_LoadTexture(renderer, bossIdleImagePath);
    boss->runSpriteSheet = IMG_LoadTexture(renderer, bossRunImagePath);
    boss->attackSpriteSheet = IMG_LoadTexture(renderer, bossAttackImagePath);
    boss->deathSpriteSheet = IMG_LoadTexture(renderer, bossDeathImagePath);

    if (!boss->idleSpriteSheet || !boss->runSpriteSheet ||
        !boss->attackSpriteSheet || !boss->deathSpriteSheet) {
        printf("Failed to load boss textures: %s\n", IMG_GetError());
        if (boss->idleSpriteSheet) SDL_DestroyTexture(boss->idleSpriteSheet);
        if (boss->runSpriteSheet) SDL_DestroyTexture(boss->runSpriteSheet);
        if (boss->attackSpriteSheet) SDL_DestroyTexture(boss->attackSpriteSheet);
        if (boss->deathSpriteSheet) SDL_DestroyTexture(boss->deathSpriteSheet);
        free(boss);
        return NULL;
    }

    // Initialize properties
    boss->frameWidth = 81;
    boss->frameHeight = 71;
    boss->numIdleFrames = 4;
    boss->numRunFrames = 4;
    boss->numAttackFrames = 6;
    boss->numDeathFrames = 15;
    boss->currentFrame = 0;
    boss->frameTime = 0;
    boss->frameDelay = 100;
    boss->scale = 2.0f;

    boss->x = x;
    boss->y = GROUND_LEVEL - (boss->frameHeight * boss->scale);
    boss->width = boss->frameWidth;
    boss->height = boss->frameHeight;
    boss->health = 200;
    boss->maxHealth = 200;
    boss->speed = 2;
    boss->direction = 1;
    boss->isMoving = -1;
    boss->isChasing = 0;
    boss->isAlive = 1;
    boss->isAttacking = 0;
    boss->lastAttackTime = 0;
    boss->attackCooldown = 0;
    boss->isDying = 0;
    boss->deathAnimationStartTime = 0;
    boss->phase = 1;
    boss->invulnerable = 0;
    boss->invulnerableTimer = 0;
    boss->lastDamageTime = 0;

    // Initialize hitbox
    boss->hitbox.w = boss->width * boss->scale * 0.8f;
    boss->hitbox.h = boss->height * boss->scale * 0.7f;
    boss->hitbox.x = boss->x + (boss->width * boss->scale - boss->hitbox.w) / 2;
    boss->hitbox.y = boss->y + (boss->height * boss->scale - boss->hitbox.h);

    return boss;
}

/* Created By COURTNEY JAKATI | 26/03/2025 12:00
 * Update boss state including movement, attacks and animations
 */
void Boss1_Update(Boss1* boss, Player* player, int playerX, int playerY, Uint32 deltaTime) {
    if (!boss) return;

    // Handle invulnerability timer
    if (boss->invulnerable) {
        if (deltaTime >= boss->invulnerableTimer) {
            boss->invulnerableTimer = 0;
            boss->invulnerable = 0;
        } else {
            boss->invulnerableTimer -= deltaTime;
        }
    }

    // Handle death animation
    if (boss->isDying) {
        Uint32 currentTime = SDL_GetTicks();
        float progress = (float)(currentTime - boss->deathAnimationStartTime) / BOSS_DEATH_ANIMATION_DURATION;

        if (progress >= 1.0f) {
            boss->isAlive = 0;
            return;
        }

        boss->currentFrame = (int)(progress * boss->numDeathFrames);
        if (boss->currentFrame >= boss->numDeathFrames) {
            boss->currentFrame = boss->numDeathFrames - 1;
        }
        return;
    }

    if (!boss->isAlive) return;

    // Update direction to face player
    boss->direction = (playerX > boss->x) ? 1 : -1;

    // Phase transition
    if (boss->health <= boss->maxHealth * 0.5f && boss->phase == 1) {
        boss->phase = 2;
        boss->speed = 3;
    }

    // Check if player is attacking
    int isPlayerAttackingThisBoss = 0;
    if (player && player->isAttack && SDL_HasIntersection(&player->staffHitbox, &boss->hitbox)) {
        isPlayerAttackingThisBoss = 1;
        boss->isAttacking = 0;
        boss->attackCooldown = 30;
    }

    // Attack logic (similar to enemy code)
    if (!isPlayerAttackingThisBoss && boss->attackCooldown <= 0) {
        int attackRange = 150;
        int attackStart = (boss->direction == 1) ?
            boss->x + boss->width * boss->scale - 200 :
            boss->x - attackRange;
        int attackEnd = (boss->direction == 1) ?
            attackStart + attackRange :
            boss->x;

        if (playerX >= attackStart && playerX <= attackEnd && !boss->isAttacking) {
            boss->isAttacking = 1;
            boss->lastAttackTime = SDL_GetTicks();
            boss->currentFrame = 0;
        }
    }
    else if (boss->attackCooldown > 0) {
        boss->attackCooldown--;
    }

    // Movement
    if (!boss->isAttacking && !boss->isDying) {
        int chaseDistance = (boss->phase == 1) ? 500 : 700;
        boss->isChasing = (abs(playerX - boss->x) < chaseDistance);

        if (boss->isChasing) {
            boss->x += (playerX > boss->x) ? boss->speed : -boss->speed;
        }
    }

    // Animation
    boss->frameTime += deltaTime;
    if (boss->frameTime >= boss->frameDelay) {
        if (boss->isAttacking) {
            boss->currentFrame = (boss->currentFrame + 1) % boss->numAttackFrames;
            if (boss->currentFrame == 0) boss->isAttacking = 0;
        }
        else if (!boss->isDying) {
            boss->currentFrame = (boss->currentFrame + 1) %
                ((boss->isChasing || boss->isMoving) ? boss->numRunFrames : boss->numIdleFrames);
        }
        boss->frameTime = 0;
    }

    // Update hitbox position
    boss->hitbox.x = boss->x + (boss->width * boss->scale - boss->hitbox.w) / 2;
    boss->hitbox.y = boss->y + (boss->height * boss->scale - boss->hitbox.h);
}

/* Created By SHIWA GUSPER | 26/03/2025 13:00
 * Render boss with appropriate animation frame and direction
 */
void Boss1_Render(Boss1* boss, SDL_Renderer* renderer, Camera* camera) {
    if (!boss || !renderer || !camera) return;

    SDL_Texture* currentSpriteSheet = NULL;
    int numFrames = 0;

    if (boss->isDying) {
        currentSpriteSheet = boss->deathSpriteSheet;
        numFrames = boss->numDeathFrames;
    }
    else if (boss->isAttacking) {
        currentSpriteSheet = boss->attackSpriteSheet;
        numFrames = boss->numAttackFrames;
    }
    else if (boss->isChasing || boss->isMoving) {
        currentSpriteSheet = boss->runSpriteSheet;
        numFrames = boss->numRunFrames;
    }
    else {
        currentSpriteSheet = boss->idleSpriteSheet;
        numFrames = boss->numIdleFrames;
    }

    if (!currentSpriteSheet) return;

    SDL_Rect srcRect = {
        boss->currentFrame * boss->frameWidth,
        0,
        boss->frameWidth,
        boss->frameHeight
    };

    SDL_Rect dstRect = {
        boss->x - camera->x,
        boss->y - camera->y,
        boss->width * boss->scale,
        boss->height * boss->scale
    };

    SDL_RenderCopyEx(renderer, currentSpriteSheet, &srcRect, &dstRect,
        0.0, NULL,
        (boss->direction == 1) ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);
}

/* Created By COURTNEY JAKATI | 26/03/2025 14:00
 * Handle boss taking damage with invulnerability frames
 */
void Boss1_TakeDamage(Boss1* boss, int damage, int knockback, int playerFacingRight) {
    if (!boss || !boss->isAlive || boss->isDying) {
        if (DEBUG_MODE) {
            printf("Boss damage blocked - Alive:%d Dying:%d\n",
                boss ? boss->isAlive : 0,
                boss ? boss->isDying : 0);
        }
        return;
    }

    if (!boss->invulnerable) {
        // Reset and set invulnerability
        boss->invulnerable = 1;
        boss->invulnerableTimer = 200; // 200ms invulnerability
        
        // Apply damage
        boss->health -= damage;
        
        if (DEBUG_MODE) {
            printf("Boss took %d damage! Health: %d/%d\n", 
                damage, boss->health, boss->maxHealth);
        }

        if (boss->health <= 0) {
            boss->isDying = 1;
            boss->deathAnimationStartTime = SDL_GetTicks();
            // Play boss death sound
            Mix_PlayChannel(5, boss1DeathSound, 0);
            if (DEBUG_MODE) {
                printf("Boss defeated!\n");
            }
        }

        // Increase knockback effect
        int actualKnockback = knockback * 2; // Double the knockback
        if (playerFacingRight) {
            boss->x -= actualKnockback;
        } else {
            boss->x += actualKnockback;
        }
        
        if (DEBUG_MODE) {
            printf("Boss knocked back by %d units\n", actualKnockback);
        }
    } else if (DEBUG_MODE) {
        printf("Boss is invulnerable! Timer: %d\n", boss->invulnerableTimer);
    }
}

/* Created By SHIWA GUSPER | 26/03/2025 15:00
 * Clean up boss resources
 */
void Boss1_Destroy(Boss1* boss) {
    if (!boss) return;

    if (boss->idleSpriteSheet) SDL_DestroyTexture(boss->idleSpriteSheet);
    if (boss->runSpriteSheet) SDL_DestroyTexture(boss->runSpriteSheet);
    if (boss->attackSpriteSheet) SDL_DestroyTexture(boss->attackSpriteSheet);
    if (boss->deathSpriteSheet) SDL_DestroyTexture(boss->deathSpriteSheet);

    free(boss);
}