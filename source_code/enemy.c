/* Created By COURTNEY JAKATI | 26/03/2025 10:00
 * Enemy Implementation - Handles enemy behavior, rendering and combat
 * Features:
 * - Multiple animation states (idle, run, attack, death)
 * - Patrol and chase AI with territory boundaries
 * - Combat system with weapon hitboxes
 * - Damage reactions and knockback physics
 */
#include "enemy.h"
#include "sounds.h"
#include <stdio.h>
#include <stdlib.h>
#include <SDL_image.h>
#include "config.h"
#include "camera.h"
#include "player.h"
#include <SDL_mixer.h>

 /* Created By GUSPER SHIWA | 26/03/2025 10:15
  * Game Constants:
  * PI - Used for attack arc calculations
  * ATTACK_RADIUS - Range of enemy melee attacks
  * GROUND_LEVEL - Base Y-position for enemies
  * DEATH_ANIMATION_DURATION - Time (ms) for death animation
  */
#define PI 3.14159265
#define ATTACK_RADIUS 50
#define GROUND_LEVEL 400
#define DEATH_ANIMATION_DURATION 1000 // 1 second for death animation

  /* Created By COURTNEY JAKATI | 26/03/2025 10:30
   * Sprite Path Configuration:
   * Defines paths to all enemy animation spritesheets
   * Organized by behavior state (idle/run/attack/death)
  */
const char* enemyIdleImagePaths = "./Sprites/Sprites/death/idle.png";
const char* enemyRunImagePaths = "./Sprites/Sprites/death/run.png";
const char* enemyAttackPaths = "./Sprites/Sprites/death/attack.png";
const char* enemyDeathPaths = "./Sprites/Sprites/death/death.png";

int debugMode = 1;
static int activeEnemies = 0;


int getEnemyCount() {
    return activeEnemies;
}

/* Created By GUSPER SHIWA | 26/03/2025 11:00
 * Enemy_Create - Constructor for enemy entities
 * Parameters:
 * - renderer: SDL rendering context
 * - image paths: Sprite sheets for different states
 * - x,y: Initial position
 * - width,height: Base dimensions
 * - frameDelay: Animation speed control
 * Returns fully initialized Enemy object
 */
Enemy* Enemy_Create(SDL_Renderer* renderer, const char* enemyIdleImagePaths, const char* enemyRunImagePaths,
    const char* enemyAttackPaths, const char* enemyDeathPaths, int x, int y,
    int width, int height, Uint32 frameDelay) {

    Enemy* enemy = (Enemy*)malloc(sizeof(Enemy));
    activeEnemies++;

    if (!enemy) {
        printf("Failed to allocate memory for enemy!\n");
        return NULL;
    }

    // Initialize textures
    enemy->idleSpriteSheet = IMG_LoadTexture(renderer, enemyIdleImagePaths);
    enemy->runSpriteSheet = IMG_LoadTexture(renderer, enemyRunImagePaths);
    enemy->attackSpriteSheet = IMG_LoadTexture(renderer, enemyAttackPaths);
    enemy->deathSpriteSheet = IMG_LoadTexture(renderer, enemyDeathPaths);

    /* Created By COURTNEY JAKATI | 26/03/2025 11:30
    * Texture Loading Validation:
    * Checks all required spritesheets loaded successfully
    * Performs cleanup if any fail to load
    */
    if (!enemy->idleSpriteSheet || !enemy->runSpriteSheet || !enemy->attackSpriteSheet || !enemy->deathSpriteSheet) {
        printf("Failed to load enemy textures: %s\n", IMG_GetError());
        if (enemy->idleSpriteSheet) SDL_DestroyTexture(enemy->idleSpriteSheet);
        if (enemy->runSpriteSheet) SDL_DestroyTexture(enemy->runSpriteSheet);
        if (enemy->attackSpriteSheet) SDL_DestroyTexture(enemy->attackSpriteSheet);
        if (enemy->deathSpriteSheet) SDL_DestroyTexture(enemy->deathSpriteSheet);
        free(enemy);
        return NULL;
    }

    // Initialize properties
    enemy->frameWidth = 288;
    enemy->frameHeight = 160;
    enemy->numIdleFrames = 8;
    enemy->numRunFrames = 12;
    enemy->numAttackFrames = 15;
    enemy->numDeathFrames = 22;
    enemy->currentFrame = 0;
    enemy->frameTime = 0;
    enemy->frameDelay = frameDelay;

    /* Created By GUSPER SHIWA | 26/03/2025 12:00
   * Combat & Movement Setup:
   * - Initial position and patrol boundaries
   * - Health and speed values
   * - Attack cooldown timers
   * - Hitbox dimensions (30% width, 60% height of sprite)
   */
    enemy->x = x;
    enemy->y = GROUND_LEVEL;
    enemy->width = width;
    enemy->height = height;
    enemy->health = 250;
    enemy->speed = 3;
    enemy->direction = 1;
    enemy->isMoving = -1;
    enemy->patrolLeft = 0;
    enemy->patrolRight = 750;
    enemy->isChasing = 0;
    enemy->isAlive = 1;
    enemy->isAttacking = 0;
    enemy->lastAttackTime = 0;
    enemy->attackAngle = -90.0f;
    enemy->attackSwingDirection = 1;
    enemy->attackCooldown = 0;
    enemy->isDying = 0;
    enemy->deathAnimationStartTime = 0;
    enemy->isAvoidingCollision = false;

    // Initialize hitbox
    enemy->hitbox.w = enemy->width * 3 * 0.3;
    enemy->hitbox.h = enemy->height * 3 * 0.6;
    enemy->hitbox.x = enemy->x + (enemy->width * 3 - enemy->hitbox.w) / 2;
    enemy->hitbox.y = enemy->y + (enemy->height * 3 - enemy->hitbox.h);

    // Initialize weapon hitbox
    enemy->weaponHitbox.x = enemy->x + enemy->frameWidth / 2;
    enemy->weaponHitbox.y = enemy->y + enemy->frameHeight / 2;
    enemy->weaponHitbox.w = 10;
    enemy->weaponHitbox.h = 30;

    return enemy;
}

/* Created By COURTNEY JAKATI | 26/03/2025 13:00
 * Enemy_Update - Main behavior and state machine
 * Handles:
 * - Death animation progression
 * - Player detection and chasing
 * - Attack logic and cooldowns
 * - Movement and patrol patterns
 * - Animation frame progression
 */
void Enemy_Update(Enemy* enemy, struct Player* player, int playerX, int playerY, Uint32 deltaTime, int detectionRange, int attackRange) {
    if (!enemy) return;

    // Handle death animation - already implemented in your code
    if (enemy->isDying) {
        Uint32 currentTime = SDL_GetTicks();
        float progress = (float)(currentTime - enemy->deathAnimationStartTime) / DEATH_ANIMATION_DURATION;

        if (progress >= 1.0f) {
            enemy->isAlive = 0; // Mark as dead after animation completes
            return;
        }
        // Update death animation frame
        enemy->currentFrame = (int)(progress * enemy->numDeathFrames);
        if (enemy->currentFrame >= enemy->numDeathFrames) {
            enemy->currentFrame = enemy->numDeathFrames - 1;
        }
        return;
    }

    if (!enemy->isAlive) return;

    // Update weapon hitbox position
    UpdateEnemyWeaponHitbox(enemy);

    // Debug output for attack state
    if (enemy->isAttacking) {
        printf("DEBUG: Enemy attack state - Frame: %d, IsAttacking: %d, CurrentFrame: %d\n",
               enemy->currentFrame, enemy->isAttacking, enemy->currentFrame);
    }

    // Store enemy's previous position for collision resolution
    float prevX = enemy->x;

    // Check if player is attacking and hitting this enemy
    int isPlayerAttackingThisEnemy = 0;
    if (player && player->isAttack && SDL_HasIntersection(&player->staffHitbox, &enemy->hitbox)) {
        isPlayerAttackingThisEnemy = 1;
        enemy->isAttacking = 0;
        enemy->attackCooldown = 30;
    }

    // Only proceed with enemy attack logic if not being hit by player
    if (!isPlayerAttackingThisEnemy && enemy->attackCooldown <= 0) {
        // Set direction based on player position relative to enemy
        enemy->direction = (playerX > enemy->x) ? 1 : -1;

        // Calculate attack range based on enemy's current position and direction
        int attackStart, attackEnd;
        int wideRange = attackRange * 2;  // Double the attack range
        
        if (enemy->direction == 1) {
            attackStart = enemy->x;
            attackEnd = enemy->x + wideRange;
        }
        else {
            attackStart = enemy->x - wideRange;
            attackEnd = enemy->x + enemy->width;
        }

        // Check if player is within attack range
        int inAttackRange = (playerX >= attackStart && playerX <= attackEnd);

        // Debug print to check attack range and direction
        printf("Enemy at %d, Player at %d, Direction: %d, Attack Range: %d to %d, In Range: %d\n",
               enemy->x, playerX, enemy->direction, attackStart, attackEnd, inAttackRange);

        if (inAttackRange && !enemy->isAttacking) {
            enemy->isAttacking = 1;
            enemy->lastAttackTime = SDL_GetTicks();
            enemy->currentFrame = 0;
        }
    }
    else if (enemy->attackCooldown > 0) {
        enemy->attackCooldown--;
    }

    // Movement logic
    if (!enemy->isAttacking && !enemy->isDying) {
        if (enemy->isChasing) {
            if (playerX > enemy->x) {
                enemy->x += enemy->speed;
            }
            else if (playerX < enemy->x) {
                enemy->x -= enemy->speed;
            }
        }
        else {
            if (enemy->direction == 1) {
                enemy->x += enemy->speed;
                if (enemy->x + enemy->width >= enemy->patrolRight) {
                    enemy->direction = -1;
                }
            }
            else {
                enemy->x -= enemy->speed;
                if (enemy->x <= enemy->patrolLeft) {
                    enemy->direction = 1;
                }
            }
        }
    }

    // Update animation
    enemy->frameTime += deltaTime;
    if (enemy->frameTime >= enemy->frameDelay) {
        if (enemy->isAttacking) {
            enemy->currentFrame = (enemy->currentFrame + 1) % enemy->numAttackFrames;
            if (enemy->currentFrame == 0) {
                enemy->isAttacking = 0;
            }
        }
        else if (!enemy->isDying) {
            enemy->currentFrame = (enemy->currentFrame + 1) % enemy->numRunFrames;
        }
        enemy->frameTime = 0;
    }

    // Update hitbox position
    enemy->hitbox.x = enemy->x + (enemy->width * 3 - enemy->hitbox.w) / 2;
    enemy->hitbox.y = enemy->y + (enemy->height * 3 - enemy->hitbox.h);
    enemy->weaponHitbox.w = 20;
    enemy->weaponHitbox.h = 30;

    // Check collision with player and prevent moving through
    if (player && SDL_HasIntersection(&enemy->hitbox, &player->hitbox)) {
        // If moving right and colliding, move back
        if (enemy->x > prevX) {
            enemy->x = prevX;
            enemy->hitbox.x = enemy->x + (enemy->width * 3 - enemy->hitbox.w) / 2;
        }
        // If moving left and colliding, move back
        else if (enemy->x < prevX) {
            enemy->x = prevX;
            enemy->hitbox.x = enemy->x + (enemy->width * 3 - enemy->hitbox.w) / 2;
        }
    }
}
/* Created By COURTNEY JAKATI | 26/03/2025 14:00
 * Enemy_Render - Handles visual presentation
 * Selects appropriate spritesheet based on current state:
 * 1. Death animation priority
 * 2. Attack animation
 * 3. Run animation
 * 4. Default idle animation
 * Applies directional flipping for left/right facing
 */
void RenderHealthBar(SDL_Renderer* renderer, int x, int y, int width, int height, int health, int maxHealth) {
    if (!renderer || maxHealth <= 0) return;
    // Bar dimensions
    int barWidth = width;
    int barHeight = 8;
    int barX = x;
    int barY = y - barHeight - 6; // 6px above the sprite
    // Background (gray)
    SDL_Rect bgRect = { barX, barY, barWidth, barHeight };
    SDL_SetRenderDrawColor(renderer, 60, 60, 60, 200);
    SDL_RenderFillRect(renderer, &bgRect);
    // Health (green/red)
    float healthPercent = (float)health / (float)maxHealth;
    int healthWidth = (int)(barWidth * healthPercent);
    SDL_Rect healthRect = { barX, barY, healthWidth, barHeight };
    if (healthPercent > 0.5f)
        SDL_SetRenderDrawColor(renderer, 0, 220, 0, 220); // Green
    else if (healthPercent > 0.2f)
        SDL_SetRenderDrawColor(renderer, 255, 200, 0, 220); // Yellow
    else
        SDL_SetRenderDrawColor(renderer, 220, 0, 0, 220); // Red
    SDL_RenderFillRect(renderer, &healthRect);
    // Border
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderDrawRect(renderer, &bgRect);
}
void Enemy_Render(Enemy* enemy, SDL_Renderer* renderer, Camera* camera) {
    if (!enemy || !renderer || !camera) return;

    // Only render if alive or in death animation
    if (!enemy->isAlive && !enemy->isDying) return;

    SDL_Texture* currentSpriteSheet = NULL;
    int numFrames = 0;

    if (enemy->isDying) {
        currentSpriteSheet = enemy->deathSpriteSheet;
        numFrames = enemy->numDeathFrames;
    }
    else if (enemy->isAttacking) {
        currentSpriteSheet = enemy->attackSpriteSheet;
        numFrames = enemy->numAttackFrames;
    }
    else if (enemy->isChasing || enemy->isMoving) {
        currentSpriteSheet = enemy->runSpriteSheet;
        numFrames = enemy->numRunFrames;
    }
    else {
        currentSpriteSheet = enemy->idleSpriteSheet;
        numFrames = enemy->numIdleFrames;
    }

    if (!currentSpriteSheet) return;

    SDL_Rect srcRect = {
        enemy->currentFrame * enemy->frameWidth,
        0,
        enemy->frameWidth,
        enemy->frameHeight
    };

    SDL_Rect dstRect = {
        enemy->x - camera->x,
        enemy->y - camera->y,
        enemy->width * 3,
        enemy->height * 3
    };

    SDL_RenderCopyEx(renderer, currentSpriteSheet, &srcRect, &dstRect,
        0.0, NULL,
        (enemy->direction == 1) ? SDL_FLIP_NONE : SDL_FLIP_HORIZONTAL);
}
/* Created By GUSPER SHIWA | 26/03/2025 15:00
 * Enemy_TakeDamage - Handles damage reception
 * Features:
 * - Damage cooldown (500ms invulnerability window)
 * - Knockback based on facing direction
 * - Health depletion and death state transition
 * - Visual/audio feedback hooks
 */
void Enemy_TakeDamage(Enemy* enemy, int damage, int knockback, int playerFacingRight) {
    if (!enemy || !enemy->isAlive || enemy->isDying) return;

    enemy->health -= damage;
    if (enemy->health <= 0) {
        enemy->isDying = 1;
        enemy->deathAnimationStartTime = SDL_GetTicks();
        // Play enemy death sound
        Mix_PlayChannel(4, enemyDeathSound, 0);
    }

    // Apply knockback
    if (playerFacingRight) {
        enemy->x -= knockback;
    } else {
        enemy->x += knockback;
    }
}

// Other functions remain the same as in your original file
// (DrawRectangleAroundEnemy, Enemy_CheckPlayerProximity, UpdateEnemyWeaponHitbox, Enemy_Destroy)
void DrawRectangleAroundEnemy(SDL_Renderer* renderer, SDL_Rect* rect) {
    if (!renderer || !rect) return;

   /* SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255); // Red color for hitbox
    SDL_RenderDrawRect(renderer, rect);*/
}

void Enemy_CheckPlayerProximity(Enemy* enemy, int playerX, int playerY, int detectionRange) {
    if (!enemy || !enemy->isAlive || enemy->isDying) return;

    int distance = abs(enemy->x - playerX);
    enemy->isChasing = (distance < detectionRange);

    // Face the player when chasing
    if (enemy->isChasing) {
        enemy->direction = (playerX > enemy->x) ? 1 : -1;
    }
}
/* Created By COURTNEY JAKATI | 26/03/2025 15:30
 * UpdateEnemyWeaponHitbox - Dynamic hitbox positioning
 * Calculates weapon position during attacks:
 * - Sweeping arc motion for melee attacks
 * - Base position when idle
 * - Direction-sensitive offsets
 */
void UpdateEnemyWeaponHitbox(Enemy* enemy) {
    if (!enemy) return;

    const int weaponWidth = 40;
    const int weaponHeight = 40;
    const int swingDistance = 60;
    const int arcHeight = 40;

    if (enemy->isAttacking) {
        float attackProgress = enemy->currentFrame / (float)(enemy->numAttackFrames - 1);
        int baseX = enemy->x + (enemy->direction == 1 ? enemy->frameWidth / 4 : enemy->frameWidth / 4);
        int baseY = enemy->y + enemy->frameHeight / 2 - weaponHeight / 2;

        // Create an arc motion by using sin function
        float arcOffset = sin(attackProgress * 3.14159f) * arcHeight;

       if (enemy->direction == 1) {
    enemy->weaponHitbox.x = baseX + (attackProgress * swingDistance);
} else {
    enemy->weaponHitbox.x = baseX - (attackProgress * swingDistance);
}

        // Update Y position to create arc motion
        enemy->weaponHitbox.y = baseY - arcOffset;

        enemy->weaponHitbox.w = weaponWidth;
        enemy->weaponHitbox.h = weaponHeight;

        // Debug output for weapon hitbox during attack
        printf("DEBUG: Enemy attacking - Frame: %d, Progress: %.2f, Hitbox: x=%d, y=%d, w=%d, h=%d\n",
               enemy->currentFrame, attackProgress, enemy->weaponHitbox.x, enemy->weaponHitbox.y,
               enemy->weaponHitbox.w, enemy->weaponHitbox.h);
    } else {
        // Idle position
        enemy->weaponHitbox.x = enemy->x + (enemy->direction == 1 ? enemy->frameWidth / 4 : enemy->frameWidth / 4);
        enemy->weaponHitbox.y = enemy->y + enemy->frameHeight / 2;
        enemy->weaponHitbox.w = weaponWidth;
        enemy->weaponHitbox.h = weaponHeight;
    }
}
/* Created By GUSPER SHIWA | 26/03/2025 16:00
 * Enemy_Destroy - Resource cleanup
 * Safely releases:
 * - All texture resources
 * - Memory allocation
 * - Updates active enemy count
 */
void Enemy_Destroy(Enemy* enemy) {
    if (!enemy) return;
    activeEnemies--;
    if (enemy->idleSpriteSheet) SDL_DestroyTexture(enemy->idleSpriteSheet);
    if (enemy->runSpriteSheet) SDL_DestroyTexture(enemy->runSpriteSheet);
    if (enemy->attackSpriteSheet) SDL_DestroyTexture(enemy->attackSpriteSheet);
    if (enemy->deathSpriteSheet) SDL_DestroyTexture(enemy->deathSpriteSheet);

    free(enemy);
}
