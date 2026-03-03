#include "player.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "camera.h"
#include "enemy.h"
#include <math.h>
#include <SDL_image.h>
#include <SDL_mixer.h>
#include "sounds.h"

#define ADDITIONAL_WIDTH_REDUCTION 10
#define ADDITIONAL_HEIGHT_REDUCTION 10
#define LEFT_BOUNDARY 0
#define RIGHT_BOUNDARY 800

#define HEALTH_BAR_SPRITES 9

int cameraX = 0;

// Collision detection
int CirclesCollide(Circle c1, Circle c2) {
    int dx = c1.x - c2.x;
    int dy = c1.y - c2.y;
    int distanceSquared = dx * dx + dy * dy;
    int radiusSum = c1.radius + c2.radius;
    return distanceSquared <= radiusSum * radiusSum;
}

// Camera control
void updateCamera(int playerX, int screenWidth, int levelWidth) {
    cameraX = playerX - screenWidth / 2;
    if (cameraX < 0) cameraX = 0;
    else if (cameraX > levelWidth - screenWidth) cameraX = levelWidth - screenWidth;
}

// Player creation with proper texture loading
Player* Player_Create(SDL_Renderer* renderer, const char* idleImagePath, const char* runImagePath,
    const char* jumpImagePath, const char* attackImagePath,
    const char* attack2ImagePath, const char* deathImagePath, int x, int y,
    int frameWidth, int frameHeight, int numFrames, Uint32 frameDelay) {
    
    if (!renderer) {
        printf("Error: Invalid renderer passed to Player_Create\n");
        return NULL;
    }

    Player* player = (Player*)malloc(sizeof(Player));
    if (!player) {
        printf("Failed to allocate memory for player!\n");
        return NULL;
    }

    memset(player, 0, sizeof(Player));

    // Load textures with error checking
    player->idleTexture = IMG_LoadTexture(renderer, idleImagePath);
    if (!player->idleTexture) {
        printf("Failed to load idle texture: %s\n", IMG_GetError());
        Player_Destroy(player);
        return NULL;
    }

    player->runTexture = IMG_LoadTexture(renderer, runImagePath);
    if (!player->runTexture) {
        printf("Failed to load run texture: %s\n", IMG_GetError());
        Player_Destroy(player);
        return NULL;
    }

    player->jumpTexture = IMG_LoadTexture(renderer, jumpImagePath);
    if (!player->jumpTexture) {
        printf("Failed to load jump texture: %s\n", IMG_GetError());
        Player_Destroy(player);
        return NULL;
    }

    player->attackTexture = IMG_LoadTexture(renderer, attackImagePath);
    if (!player->attackTexture) {
        printf("Failed to load attack texture: %s\n", IMG_GetError());
        Player_Destroy(player);
        return NULL;
    }

    player->attack2Texture = IMG_LoadTexture(renderer, attack2ImagePath);
    if (!player->attack2Texture) {
        printf("Failed to load attack2 texture: %s\n", IMG_GetError());
        printf("Attempted to load from path: %s\n", attack2ImagePath);
        Player_Destroy(player);
        return NULL;
    }

    player->deathTexture = IMG_LoadTexture(renderer, deathImagePath);
    if (!player->deathTexture) {
        printf("Failed to load death texture: %s\n", IMG_GetError());
        printf("Attempted to load from path: %s\n", deathImagePath);
        Player_Destroy(player);
        return NULL;
    }

    // Initialize player properties
    player->x = x;
    player->y = GROUND_LEVEL - frameHeight;
    player->frameWidth = frameWidth;
    player->frameHeight = frameHeight;
    player->currentFrame = 0;
    player->numFrames = numFrames;
    player->numJumpFrames = 2;
    player->numAttackFrames = 8;
    player->numAttack2Frames = 8;
    player->numRunFrames = numFrames;
    player->numIdleFrames = numFrames;
    player->numDeathFrames = 7;  // Initialize death animation frames
    player->frameTime = 0;
    player->frameDelay = frameDelay;
    player->velocityY = 0;
    player->flip = SDL_FLIP_NONE;
    player->health = 200;  // Set initial health to 200
    player->maxHealth = 200;  // Set max health to 200
    player->facingRight = 1;
    player->attackAngle = 0;
    player->attackPhase = 0;
    player->attackTimer = 0;
    player->isGrounded = true;
    player->canUseAttack2 = true;
    player->isDying = false;
    player->deathFrame = 0;
    player->lastDeathFrameTime = 0;

    // Initialize speed-related fields
    player->baseSpeed = 5.0f;  // Base movement speed
    player->speed = player->baseSpeed;  // Current speed starts at base speed
    player->dx = 0.0f;  // Initial horizontal velocity
    player->dy = 0.0f;  // Initial vertical velocity

    // Initialize hitboxes
    player->hitbox.x = player->x + player->frameWidth * 0.4;
    player->hitbox.y = player->y + player->frameHeight * 0.5;
    player->hitbox.w = player->frameWidth * 0.2;
    player->hitbox.h = player->frameHeight * 0.2;

    player->staffHitbox.x = player->x + player->frameWidth / 2;
    player->staffHitbox.y = player->y + player->frameHeight / 2;
    player->staffHitbox.w = 30;
    player->staffHitbox.h = 90;

    Player_LoadHealthBarSprites(player, renderer);
    return player;
}

// Player destruction
void Player_Destroy(Player* player) {
    if (!player) return;

    // Free health bar textures
    for (int i = 0; i < HEALTH_BAR_SPRITES; i++) {
        if (player->healthBarSprites[i]) {
            SDL_DestroyTexture(player->healthBarSprites[i]);
        }
    }

    // Free other textures
    if (player->idleTexture) SDL_DestroyTexture(player->idleTexture);
    if (player->runTexture) SDL_DestroyTexture(player->runTexture);
    if (player->jumpTexture) SDL_DestroyTexture(player->jumpTexture);
    if (player->attackTexture) SDL_DestroyTexture(player->attackTexture);
    if (player->attack2Texture) SDL_DestroyTexture(player->attack2Texture);
    if (player->deathTexture) SDL_DestroyTexture(player->deathTexture);

    free(player);
}

// Player rendering
void Player_Render(Player* player, SDL_Renderer* renderer, Camera* camera, Enemy* enemy, Boss1* boss) {
    Check_Collision(player, enemy, boss);

    if (player) {
        // Render player texture (existing code)
    SDL_Texture* currentTexture = player->idleTexture;
        if (player->isAttack) currentTexture = player->attackTexture;
        else if (player->isAttack2) currentTexture = player->attack2Texture;  // Add attack2 texture
        else if (player->isJumping) currentTexture = player->jumpTexture;
        else if (player->isRunning) currentTexture = player->runTexture;

        SDL_Rect srcRect = { player->currentFrame * player->frameWidth, 0, player->frameWidth, player->frameHeight };
        SDL_Rect dstRect = { player->x - camera->x, player->y - camera->y, player->frameWidth, player->frameHeight };
    SDL_RenderCopyEx(renderer, currentTexture, &srcRect, &dstRect, 0.0, NULL, player->flip);

        // Remove debug rectangle drawing
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255); // Reset to default (black)
    }
}

// Player update with proper attack2 handling
void Player_Update(Player* player, const Uint8* keystate, Uint32 deltaTime, Enemy* enemy, Boss1* boss) {
    if (!player) return;

    // Movement
    player->isRunning = 0;
    int speed = 5;

    if (keystate[SDL_SCANCODE_D]) {
        if (player->x + player->frameWidth < RIGHT_BOUNDARY) {
            player->x += speed;
            player->isRunning = 1;
            player->flip = SDL_FLIP_NONE;
            player->facingRight = 1;
            // Play running sound
            if (Mix_Playing(3) == 0) {  // Channel 3 for running sound
                Mix_PlayChannel(3, runSound, 0);
            }
        }
    }
    else if (keystate[SDL_SCANCODE_A]) {
        if (player->x > LEFT_BOUNDARY) {
            player->x -= speed;
            player->isRunning = 1;
            player->flip = SDL_FLIP_HORIZONTAL;
            player->facingRight = 0;
            // Play running sound
            if (Mix_Playing(3) == 0) {  // Channel 3 for running sound
                Mix_PlayChannel(3, runSound, 0);
            }
        }
    } else {
        // Stop running sound when not moving
        Mix_HaltChannel(3);
    }

    // Jumping
    if (keystate[SDL_SCANCODE_W] && player->isGrounded) {
        player->isJumping = 1;
        player->isGrounded = 0;
        player->velocityY = -20;
        player->currentFrame = 0;
        player->frameTime = 0;
        // Play jump sound
        Mix_PlayChannel(1, jumpSound, 0);
    }

    // Apply gravity
    if (!player->isGrounded) {
        player->velocityY += 1;
        player->y += player->velocityY;

        if (player->y >= GROUND_LEVEL - player->frameHeight) {
            player->y = GROUND_LEVEL - player->frameHeight;
            player->isJumping = 0;
            player->isGrounded = 1;
            player->velocityY = 0;
        }
    }

    // Attacks
    if (keystate[SDL_SCANCODE_K] && !player->isAttack && !player->isAttack2) {
        player->isAttack = 1;
        player->currentFrame = 0;
        player->frameTime = 0;
        player->hasDealtDamage = 0;
        // Play attack sound
        Mix_PlayChannel(2, attackSound, 0);
    }

    if (keystate[SDL_SCANCODE_L] && !player->isAttack && !player->isAttack2 && player->canUseAttack2) {
        player->isAttack2 = 1;
        player->currentFrame = 0;
        player->frameTime = 0;
        player->hasDealtDamage = 0;
        // Play second attack sound
        Mix_PlayChannel(2, attack2Sound, 0);
    }

    // Update animations
    player->frameTime += deltaTime;
    if (player->frameTime > player->frameDelay) {
        if (player->isAttack || player->isAttack2) {
            player->currentFrame++;
            if (player->currentFrame >= (player->isAttack ? player->numAttackFrames : player->numAttack2Frames)) {
                player->currentFrame = 0;
                player->isAttack = 0;
                player->isAttack2 = 0;
            }
        }
        else if (player->isJumping) {
            player->currentFrame = (player->currentFrame + 1) % player->numJumpFrames;
        }
        else if (player->isRunning) {
            player->currentFrame = (player->currentFrame + 1) % player->numRunFrames;
        }
        else {
            player->currentFrame = (player->currentFrame + 1) % player->numIdleFrames;
        }
        player->frameTime = 0;
    }

    // Update hitboxes
    player->hitbox.x = player->x + player->frameWidth * 0.4;
    player->hitbox.y = player->y + player->frameHeight * 0.5;
    UpdateStaffHitbox(player);

    // Check collisions
    Check_Collision(player, enemy, boss);
}

// Staff hitbox update
void UpdateStaffHitbox(Player* player) {
    if (!player) return;

    int staffWidth = 30;
    int staffHeight = 90;
    int swingRadius = 60;

    if (player->isAttack || player->isAttack2) {
        float progress = player->currentFrame / (float)(player->isAttack ?
            player->numAttackFrames : player->numAttack2Frames);
        
        // For attack1, swing from left to right
        // For attack2, swing from right to left (opposite direction)
        if (player->isAttack) {
            player->attackAngle = progress * 180 - 90; // Normal swing from left to right
        } else {
            // For attack2, reverse the angle to swing from right to left
            player->attackAngle = 90 - progress * 180; // Reversed swing from right to left
        }
        
        float radians = player->attackAngle * (M_PI / 180.0);

        int centerX = player->x + (player->facingRight ? player->frameWidth / 2 : player->frameWidth / 2);
        int centerY = player->y + player->frameHeight / 2;

        player->staffHitbox.x = centerX + swingRadius * cos(radians) * (player->facingRight ? 1 : -1);
        player->staffHitbox.y = centerY - swingRadius * sin(radians);
    }
    else {
        player->staffHitbox.x = player->x + player->frameWidth / 2.3;
        player->staffHitbox.y = player->y + player->frameHeight / 2;
    }

    player->staffHitbox.w = staffWidth;
    player->staffHitbox.h = staffHeight;
}

// Collision detection
void Check_Collision(Player* player, Enemy* enemy, Boss1* boss) {
    if (!player) return;

    // Attack detection
    if ((player->isAttack || player->isAttack2) &&
        (player->currentFrame >= 2 && player->currentFrame <= 5)) {
        if (!player->hasDealtDamage) {
            if (enemy && enemy->isAlive && SDL_HasIntersection(&player->staffHitbox, &enemy->hitbox)) {
                Enemy_TakeDamage(enemy, player->isAttack2 ? 15 : 10, 8, player->facingRight);
                player->hasDealtDamage = 1;
            }
            else if (boss && boss->isAlive && !boss->isDying &&
                SDL_HasIntersection(&player->staffHitbox, &boss->hitbox)) {
                Boss1_TakeDamage(boss, player->isAttack2 ? 15 : 10, 8, player->facingRight);
                player->hasDealtDamage = 1;
            }
        }
    }
    else {
        player->hasDealtDamage = 0;
    }

    // Enemy/Boss attacks
    Uint32 currentTime = SDL_GetTicks();
    
    // Check for enemy weapon hitbox collision with player
    if (enemy && enemy->isAlive && enemy->isAttacking) {
        // Debug output for collision check
        printf("DEBUG: Checking enemy attack collision - Enemy attacking: %d, Frame: %d, Player health: %d\n",
               enemy->isAttacking, enemy->currentFrame, player->health);
        
        // Check collision with enemy weapon hitbox
        if (SDL_HasIntersection(&enemy->weaponHitbox, &player->hitbox)) {
            printf("DEBUG: Weapon hitbox collision detected!\n");
            printf("DEBUG: Weapon hitbox: x=%d, y=%d, w=%d, h=%d\n",
                   enemy->weaponHitbox.x, enemy->weaponHitbox.y,
                   enemy->weaponHitbox.w, enemy->weaponHitbox.h);
            printf("DEBUG: Player hitbox: x=%d, y=%d, w=%d, h=%d\n",
                   player->hitbox.x, player->hitbox.y,
                   player->hitbox.w, player->hitbox.h);
            
            // Apply damage if not in invincibility frames
            if (currentTime - player->lastDamageTime > 500) {
                printf("DEBUG: Applying damage to player!\n");
                Player_TakeDamage(player, 25);
            player->lastDamageTime = currentTime;
                
                // Determine knockback direction based on player position relative to enemy
                if (player->x > enemy->x) {
                    // Player is to the right of enemy, knock right
                    player->x += 30;
                } else {
                    // Player is to the left of enemy, knock left
                    player->x -= 30;
                }
                
                // Update player hitbox after knockback
                player->hitbox.x = player->x + player->frameWidth * 0.4;
            } else {
                printf("DEBUG: Player in invincibility frames, time since last damage: %d\n",
                       currentTime - player->lastDamageTime);
            }
        }
    }

    // Boss attack collision
    if (boss && boss->isAttacking && boss->isAlive && !boss->isDying &&
        boss->currentFrame >= 2 && boss->currentFrame <= 5) {
        if (SDL_HasIntersection(&boss->hitbox, &player->hitbox) &&
            currentTime - player->lastDamageTime > 500) {
            Player_TakeDamage(player, 35);
            player->lastDamageTime = currentTime;
        }
    }
}

// Health bar functions
void Player_LoadHealthBarSprites(Player* player, SDL_Renderer* renderer) {
    if (!player || !renderer) return;

    const char* basePath = "./health_bar/player/%d.png";
    for (int i = 0; i < HEALTH_BAR_SPRITES; i++) {
        char filePath[256];
        snprintf(filePath, sizeof(filePath), basePath, i);
        player->healthBarSprites[i] = IMG_LoadTexture(renderer, filePath);
    }
}

void Player_RenderHealthBar(Player* player, SDL_Renderer* renderer) {
    if (!player || !renderer) {
        printf("Player_RenderHealthBar: Invalid player or renderer\n");
        return;
    }

    // Safety check for maxHealth to prevent division by zero
    if (player->maxHealth <= 0) {
        printf("Warning: maxHealth is zero or negative\n");
        return;
    }

    // Calculate health percentage (0-100%)
    int healthPercentage = (player->health * 100) / player->maxHealth;
    healthPercentage = healthPercentage < 0 ? 0 : (healthPercentage > 100 ? 100 : healthPercentage);
    
    // Calculate sprite index with smoother transitions
    int spriteIndex = (healthPercentage * (HEALTH_BAR_SPRITES - 1)) / 100;
    spriteIndex = spriteIndex < 0 ? 0 : (spriteIndex >= HEALTH_BAR_SPRITES ? HEALTH_BAR_SPRITES - 1 : spriteIndex);

    // Add visual feedback for low health
    if (healthPercentage < 30) {
        // Flash effect for low health
        Uint32 currentTime = SDL_GetTicks();
        if ((currentTime / 200) % 2 == 0) { // Flash every 200ms
            SDL_SetTextureColorMod(player->healthBarSprites[spriteIndex], 255, 0, 0); // Red tint
        } else {
            SDL_SetTextureColorMod(player->healthBarSprites[spriteIndex], 255, 255, 255); // Normal color
        }
    } else {
        SDL_SetTextureColorMod(player->healthBarSprites[spriteIndex], 255, 255, 255); // Ensure normal color
    }

    if (player->healthBarSprites[spriteIndex]) {
        // Position the health bar at the top-left corner with some padding
        SDL_Rect healthBarRect = { 20, 20, 250, 60 };  // Changed height from 40 to 60
        
        // Render the health bar without background or border
        SDL_RenderCopy(renderer, player->healthBarSprites[spriteIndex], NULL, &healthBarRect);
    }
}

// Damage handling
void Player_TakeDamage(Player* player, int damage) {
    if (player) {
        player->health -= damage;
        if (player->health < 0) player->health = 0;
    }
}