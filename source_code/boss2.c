/* Created By SHIWA GUSPER | 26/03/2025 10:00
 * Boss2 implementation - Second boss with identical behavior to Boss1
 * but completely separate implementation to avoid conflicts
 */
#include "boss2.h"
#include <stdio.h>
#include <stdlib.h>
#include <SDL_image.h>
#include "config.h"
#include "camera.h"
#include "player.h"
#include <math.h>
#include <SDL_mixer.h>
#include "sounds.h"


 /* Boss2-specific constants */
#define BOSS2_GROUND_LEVEL 500
#define BOSS2_DEATH_ANIMATION_DURATION 2000

/* Boss2-specific image paths */
static const char* boss2IdleImagePath = "./Sprites/Sprites/undead/idle.png";
static const char* boss2RunImagePath = "./Sprites/Sprites/undead/run.png";
static const char* boss2AttackImagePath = "./Sprites/Sprites/undead/attack.png";
static const char* boss2DeathImagePath = "./Sprites/Sprites/undead/death.png";

Boss2* Boss2_Create(SDL_Renderer* renderer, int x, int y) {
    Boss2* boss = (Boss2*)malloc(sizeof(Boss2));
    if (!boss) {
        fprintf(stderr, "Failed to allocate memory for Boss2\n");
        return NULL;
    }

    /* Load Boss2-specific textures */
    boss->idleSpriteSheet = IMG_LoadTexture(renderer, boss2IdleImagePath);
    boss->runSpriteSheet = IMG_LoadTexture(renderer, boss2RunImagePath);
    boss->attackSpriteSheet = IMG_LoadTexture(renderer, boss2AttackImagePath);
    boss->deathSpriteSheet = IMG_LoadTexture(renderer, boss2DeathImagePath);

    if (!boss->idleSpriteSheet || !boss->runSpriteSheet ||
        !boss->attackSpriteSheet || !boss->deathSpriteSheet) {
        fprintf(stderr, "Failed to load Boss2 textures: %s\n", IMG_GetError());
        Boss2_Destroy(boss);
        return NULL;
    }

    /* Initialize Boss2 properties (same values as Boss1) */
    boss->frameWidth = 100;
    boss->frameHeight = 100;
    boss->numIdleFrames = 4;
    boss->numRunFrames = 4;
    boss->numAttackFrames = 6;
    boss->numDeathFrames = 18;
    boss->currentFrame = 0;
    boss->frameTime = 0;
    boss->frameDelay = 100;
    boss->scale = 3.0f;

    boss->x = x;
    boss->y = 300;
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

    /* Initialize hitbox */
    boss->hitbox.w = boss->width * boss->scale * 0.3f;
    boss->hitbox.h = boss->height * boss->scale * 0.5f;
    boss->hitbox.x = boss->x + (boss->width * boss->scale - boss->hitbox.w) / 2;
    boss->hitbox.y = boss->y + (boss->height * boss->scale - boss->hitbox.h) ;

    /* Initialize weapon hitbox */
    boss->weaponHitbox.w = boss->width * boss->scale * 0.15f;
    boss->weaponHitbox.h = boss->height * boss->scale * 0.3f;
    boss->weaponHitbox.x = boss->x + boss->frameWidth/2  ;
    boss->weaponHitbox.y = boss->y + boss->frameHeight/2;

    return boss;
}

void Boss2_Update(Boss2* boss, Player* player, int playerX, int playerY, Uint32 deltaTime) {
    if (!boss || !boss->isAlive) return;

    /* Identical update logic to Boss1 */
    if (boss->invulnerable) {
        boss->invulnerableTimer -= deltaTime;
        if (boss->invulnerableTimer <= 0) {
            boss->invulnerable = 0;
        }
    }

    if (boss->isDying) {
        Uint32 currentTime = SDL_GetTicks();
        float progress = (float)(currentTime - boss->deathAnimationStartTime) / BOSS2_DEATH_ANIMATION_DURATION;
        
        printf("Death animation progress: %.2f, currentFrame: %d\n", progress, boss->currentFrame);

        if (progress >= 1.0f) {
            boss->isAlive = 0;
            printf("Death animation complete, boss is now dead\n");
            return;
        }

        boss->currentFrame = (int)(progress * boss->numDeathFrames);
        if (boss->currentFrame >= boss->numDeathFrames) {
            boss->currentFrame = boss->numDeathFrames - 1;
        }
        
        // Update hitboxes even during death animation
        boss->hitbox.x = boss->x + (boss->width * boss->scale - boss->hitbox.w) / 2;
        boss->hitbox.y = boss->y + (boss->height * boss->scale - boss->hitbox.h)/1.5;
        
        // Update weapon hitbox
        boss->weaponHitbox.x = boss->x + boss->frameWidth / 0.8;
        boss->weaponHitbox.y = boss->y + boss->frameHeight / 1;
        
        return;
    }

    boss->direction = (playerX > boss->x) ? 1 : -1;

    if (boss->health <= boss->maxHealth * 0.5f && boss->phase == 1) {
        boss->phase = 2;
        boss->speed = 3;
    }

    int isPlayerAttackingThisBoss = 0;
    if (player && player->isAttack && SDL_HasIntersection(&player->staffHitbox, &boss->hitbox)) {
        isPlayerAttackingThisBoss = 1;
        boss->isAttacking = 0;
        boss->attackCooldown = 30;
    }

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

    if (!boss->isAttacking && !boss->isDying) {
        int chaseDistance = (boss->phase == 1) ? 500 : 700;
        boss->isChasing = (abs(playerX - boss->x) < chaseDistance);

        if (boss->isChasing) {
            boss->x += (playerX > boss->x) ? boss->speed : -boss->speed;
        }
    }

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
    // Custom weapon hitbox logic (arc when attacking)
    if (boss->isAttacking) {

        
        float angle = (boss->currentFrame - 2) * (M_PI / 6); // Semi-circle over 3 frames
        float radius = 40 * boss->scale;
        float xOffset = radius * cos(angle);

        float cx = boss->x + boss->frameWidth * boss->scale / 2;
        float cy = boss->y + boss->frameHeight * boss->scale / 2;

        if (boss->direction == 1) {
            xOffset *= 0.6f;
            boss->weaponHitbox.x = cx + xOffset;
            boss->weaponHitbox.y = cy + radius * sin(angle);
        }
        else {
            boss->weaponHitbox.x = cx - radius * cos(angle);
            boss->weaponHitbox.y = cy + radius * sin(angle);
        }

        boss->weaponHitbox.w = boss->width * boss->scale * 0.15f;
        boss->weaponHitbox.h = boss->height * boss->scale * 0.3f;
    }
    else {
        // Default position when not attacking
       boss->weaponHitbox.x = boss->x + boss->frameWidth / 0.8;
       boss->weaponHitbox.y = boss->y + boss->frameHeight / 1;

 
    }

   

    // Update hitboxes
    boss->hitbox.x = boss->x + (boss->width * boss->scale - boss->hitbox.w) / 2;
    boss->hitbox.y = boss->y + (boss->height * boss->scale - boss->hitbox.h)/1.5;

    // Check for weapon collision with player only during attack and when not dying
    if (player && boss->isAttacking && !boss->isDying && SDL_HasIntersection(&player->hitbox, &boss->weaponHitbox)) {
        Player_TakeDamage(player, 3); // Only deal damage when actively attacking
    }

    // Check for body collision with player when not dying
    if (player && !boss->isDying && SDL_HasIntersection(&player->hitbox, &boss->hitbox)) {
        Player_TakeDamage(player, 1); // Body collision damage remains constant
    }
}

void Boss2_Render(Boss2* boss, SDL_Renderer* renderer, Camera* camera) {
    if (!boss || !renderer || !camera) return;

    SDL_Texture* currentSpriteSheet = NULL;
    int numFrames = 0;

    if (boss->isDying) {
        currentSpriteSheet = boss->deathSpriteSheet;
        numFrames = boss->numDeathFrames;
        printf("Rendering death animation frame: %d/%d\n", boss->currentFrame, numFrames);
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

    if (!currentSpriteSheet) {
        printf("Error: Failed to load sprite sheet for boss2\n");
        return;
    }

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

    // Apply hit flash effect
    if (boss->hitFlashTimer > 0) {
        SDL_SetTextureColorMod(currentSpriteSheet, 255, 0, 0); // Red flash
        boss->hitFlashTimer--;
    } else {
        SDL_SetTextureColorMod(currentSpriteSheet, 255, 255, 255); // Normal color
    }

    SDL_RenderCopyEx(renderer, currentSpriteSheet, &srcRect, &dstRect,
        0.0, NULL,
        (boss->direction == 1) ? SDL_FLIP_NONE:SDL_FLIP_HORIZONTAL );

    // Remove debug rectangle drawing
}

void Boss2_TakeDamage(Boss2* boss, int damage, int knockback, int playerFacingRight) {
    if (!boss || !boss->isAlive || boss->isDying) {
        printf("Boss2_TakeDamage: Boss is not alive or already dying\n");
        return;
    }

    Uint32 currentTime = SDL_GetTicks();

    if (boss->invulnerable && (currentTime - boss->lastDamageTime <= 300)) {
        printf("Boss2 is invulnerable! No damage taken.\n");
        return;
    }

    int previousHealth = boss->health;
    boss->health -= damage;
    boss->lastDamageTime = currentTime;
    boss->invulnerable = 1;
    boss->invulnerableTimer = 500; // 500ms invulnerability
    boss->hitFlashTimer = 15; // Add hit flash effect

    printf("Boss2 took %d damage! Health: %d/%d (Reduced from %d)\n", 
           damage, boss->health, boss->maxHealth, previousHealth);

    // Play boss death sound
    Mix_PlayChannel(6, boss2DeathSound, 0);

    // Apply knockback
    if (playerFacingRight) {
        boss->x -= knockback;
    } else {
        boss->x += knockback;
    }

    if (boss->health <= 0) {
        printf("Boss2 health reached 0! Activating death animation...\n");
        boss->isDying = 1;
        boss->deathAnimationStartTime = currentTime;
        boss->currentFrame = 0;
        boss->health = 0; // Ensure health doesn't go below 0
        boss->isAlive = 0; // Mark as not alive immediately to prevent further damage
        printf("Boss2 has been defeated! Health reached 0. isDying=%d, deathAnimationStartTime=%u\n", 
               boss->isDying, boss->deathAnimationStartTime);
    }
}

void Boss2_Destroy(Boss2* boss) {
    if (!boss) return;

    if (boss->idleSpriteSheet) SDL_DestroyTexture(boss->idleSpriteSheet);
    if (boss->runSpriteSheet) SDL_DestroyTexture(boss->runSpriteSheet);
    if (boss->attackSpriteSheet) SDL_DestroyTexture(boss->attackSpriteSheet);
    if (boss->deathSpriteSheet) SDL_DestroyTexture(boss->deathSpriteSheet);

    free(boss);
}