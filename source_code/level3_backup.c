/* Created By COURTNEY JAKATI | 27/03/2025 09:00
 * Level3 implementation - Core game logic and rendering
 */
#include "level3.h"
#include "player.h"
#include "enemy.h"
#include "L3_background.h"
#include "boss1.h"
#include "boss2.h"
#include <SDL.h>
#include <stdbool.h>
#include <stdio.h>
#include <SDL_ttf.h>
#include <SDL_image.h>

#define SCREEN_WIDTH 800
#define SCREEN_HEIGHT 600
#define GROUND_LEVEL (SCREEN_HEIGHT - 50)

/* Game constants */
#define LEFT_BOUNDARY 0
#define RIGHT_BOUNDARY SCREEN_WIDTH
#define MAX_ENEMIES 15
#define MAX_CONCURRENT_ENEMIES 5
#define ENEMY_SPAWN_INTERVAL 5000  // Time between enemy spawns in milliseconds
#define ENEMY_CHASE_THRESHOLD 75
#define ENEMY_ATTACK_DISTANCE 40
#define ENEMY_SPEED 3
#define BOSS_SPAWN_THRESHOLD 10  // Number of enemies killed before boss can spawn

/* UI constants */
static TTF_Font* scoreFont = NULL;
static TTF_Font* messageFont = NULL;
static SDL_Color whiteColor = { 255, 255, 255, 255 };
static SDL_Color goldColor = { 255, 215, 0, 255 };

#define SCORE_BAR_WIDTH 200
#define SCORE_BAR_HEIGHT 100
#define SCORE_BAR_X 20
#define SCORE_BAR_Y 58
#define MAX_SCORE 500
#define ENEMY_POINTS 4
#define BOSS_POINTS 15
#define ATTACK2_BONUS 3
#define REQUIRED_BOSS1_DEFEATS 4  // Required number of Boss1s to defeat
#define REQUIRED_BOSS2_DEFEATS 2  // Required number of Boss2s to defeat

/* Game state */
static Uint32 messageStartTime = 0;
static const Uint32 MESSAGE_DURATION = 3000;
static bool showBossDefeatedMessage = false;
static bool showHealthGainedMessage = false;
static Uint32 healthGainedMessageTime = 0;
static int enemyCount = 0;
static int enemyKills = 0;
static bool bossSpawned = false;
static bool bossDefeated = false;
static int lastEnemyKillCount = 0;
static Uint32 lastEnemySpawnTime = 0;
static int boss1DefeatedCount = 0;  // Track number of Boss1s defeated
static int boss2DefeatedCount = 0;  // Track number of Boss2s defeated

// Freeze ability variables
static bool freezeActive = false;
static Uint32 freezeStartTime = 0;
static const Uint32 FREEZE_DURATION = 3000; // 3 seconds freeze
static const Uint32 FREEZE_COOLDOWN = 10000; // 10 seconds cooldown
static Uint32 lastFreezeTime = 0;
static bool canFreeze = true;
static bool freezeAbilityUnlocked = false;
static int freezeAbilityCharges = 3;
static bool showFreezeMessage = false;
static Uint32 freezeMessageTime = 0;

// Sprint ability variables
static bool isSprinting = false;
static Uint32 sprintStartTime = 0;
static const Uint32 SPRINT_DURATION = 1000; // 1 second sprint
static const float SPRINT_MULTIPLIER = 3.0f; // 3x speed during sprint
static bool canPassThroughEnemies = false;

/* Game objects */
static Enemy* enemies[MAX_ENEMIES];
static Enemy* boss;
static Boss1* boss1;
static Boss2* boss2;
static Player* player;
static Level3Scoreboard scoreboard;
static SDL_Texture* platformTexture = NULL;
static SDL_Texture* bossHealthTextures[10] = { NULL };
static L3_Background* background = NULL;

/* Function declarations */
void addScore(int points) {
    scoreboard.score += points;
    if (scoreboard.score > scoreboard.maxScore) {
        scoreboard.maxScore = scoreboard.score;
    }
}

void initLevel3(SDL_Renderer* renderer,
    const char* idlePath, const char* runPath,
    const char* jumpPath, const char* attackPath, const char* attack2Path,
    int frameW, int frameH, int frames, Uint32 delay) {

    if (!renderer) return;

    // Initialize background
    background = L3_Background_Create(renderer);
    if (!background) {
        SDL_Log("Failed to create L3 background");
        return;
    }

    player = Player_Create(renderer,
        idlePath,
        runPath,
        jumpPath,
        attackPath,
        attack2Path,
        200,  // Doubled from 100 to 200
        GROUND_LEVEL - frameH,
        frameW,
        frameH,
        frames,
        delay
    );

    if (!player) {
        printf("Failed to create player!\n");
        return;
    }

    // Initialize game state
    enemyCount = 0;
    enemyKills = 0;
    lastEnemyKillCount = 0;
    bossSpawned = false;
    bossDefeated = false;
    lastEnemySpawnTime = SDL_GetTicks();

    // Initialize scoreboard
    scoreboard.score = 0;
    scoreboard.maxScore = 0;

    // Initialize fonts
    if (TTF_Init() == -1) {
        printf("Failed to initialize SDL_ttf: %s\n", TTF_GetError());
        return;
    }

    scoreFont = TTF_OpenFont("./static/Orbitron-Bold.ttf", 12);
    if (!scoreFont) {
        printf("Failed to load font: %s\n", TTF_GetError());
    }

    messageFont = TTF_OpenFont("./static/Orbitron-Bold.ttf", 24);
    if (!messageFont) {
        printf("Failed to load message font: %s\n", TTF_GetError());
        messageFont = scoreFont;
    }

    // Initialize platform texture
    platformTexture = IMG_LoadTexture(renderer, "./tileset/tileset/trial.png");
    if (!platformTexture) {
        printf("Failed to load platform texture: %s\n", IMG_GetError());
    }

    // Initialize boss health bar textures
    for (int i = 0; i < 10; i++) {
        bossHealthTextures[i] = NULL;
    }

    // Spawn initial enemies
    for (int i = 0; i < 3; i++) {
        int spawnX = (rand() % (RIGHT_BOUNDARY - 100)) + 50;
        enemies[enemyCount] = Enemy_Create(renderer,
            enemyIdleImagePaths,
            enemyRunImagePaths,
            enemyAttackPaths,
            enemyDeathPaths,
            spawnX, GROUND_LEVEL, 50, 50, 100
        );
        
        if (enemies[enemyCount]) {
            enemies[enemyCount]->patrolLeft = spawnX - 100;
            enemies[enemyCount]->patrolRight = spawnX + 100;
            enemyCount++;
        }
    }
}

void updateLevel3(SDL_Renderer* renderer, const Uint8* keystate, Uint32 deltaTime, Camera* camera) {
    if (!player || !renderer || !camera) {
        printf("Critical game objects are null, cannot update\n");
        return;
    }

    // Count alive enemies
    int aliveEnemies = 0;
    for (int i = 0; i < MAX_ENEMIES; i++) {
        if (enemies[i] && enemies[i]->isAlive) aliveEnemies++;
    }

    // Continuous enemy spawning with safety checks
    Uint32 currentTime = SDL_GetTicks();
    if (aliveEnemies < MAX_CONCURRENT_ENEMIES && 
        currentTime - lastEnemySpawnTime >= ENEMY_SPAWN_INTERVAL) {
        
        // Find empty slot for new enemy
        for (int i = 0; i < MAX_ENEMIES; i++) {
            if (!enemies[i]) {
                int spawnX = (rand() % (RIGHT_BOUNDARY - 100)) + 50;
                
                // Safety check for spawn position
                if (spawnX < LEFT_BOUNDARY) spawnX = LEFT_BOUNDARY + 50;
                if (spawnX > RIGHT_BOUNDARY - 100) spawnX = RIGHT_BOUNDARY - 150;
                
                enemies[i] = Enemy_Create(renderer,
                    enemyIdleImagePaths,
                    enemyRunImagePaths,
                    enemyAttackPaths,
                    enemyDeathPaths,
                    spawnX, GROUND_LEVEL, 50, 50, 100
                );
                
                if (enemies[i]) {
                    // Set patrol boundaries with safety checks
                    enemies[i]->patrolLeft = (spawnX - 100 < LEFT_BOUNDARY) ? LEFT_BOUNDARY + 10 : spawnX - 100;
                    enemies[i]->patrolRight = (spawnX + 100 > RIGHT_BOUNDARY) ? RIGHT_BOUNDARY - 10 : spawnX + 100;
                    enemyCount++;
                    lastEnemySpawnTime = currentTime;
                    printf("Spawned new enemy at position %d with patrol range %d to %d\n", 
                           spawnX, enemies[i]->patrolLeft, enemies[i]->patrolRight);
                    break;
                } else {
                    printf("Failed to create enemy at position %d\n", spawnX);
                }
            }
        }
    }

    // Boss spawning logic with safety checks
    if (!bossSpawned && !boss && !boss1 && !boss2 && enemyKills >= BOSS_SPAWN_THRESHOLD) {
        // Randomly choose which boss to spawn
        int bossType = rand() % 3;
        switch (bossType) {
            case 0:
                boss = Enemy_Create(renderer,
                    enemyIdleImagePaths,
                    enemyRunImagePaths,
                    enemyAttackPaths,
                    enemyDeathPaths,
                    SCREEN_WIDTH/2, GROUND_LEVEL, 50, 50, 200
                );
                if (boss) {
                    boss->health = 500;
                    boss->speed = 3;
                    bossSpawned = true;
                    printf("Regular boss spawned!\n");
                }
                break;
            case 1:
                boss1 = Boss1_Create(renderer, SCREEN_WIDTH/2, GROUND_LEVEL);
                if (boss1) {
                    boss1->health = 600;
                    boss1->speed = 2;
                    bossSpawned = true;
                    printf("Boss1 spawned!\n");
                }
                break;
            case 2:
                boss2 = Boss2_Create(renderer, SCREEN_WIDTH/2, GROUND_LEVEL);
                if (boss2) {
                    boss2->health = 700;
                    boss2->speed = 2;
                    bossSpawned = true;
                    printf("Boss2 spawned!\n");
                }
                break;
        }
    }
    
    // Spawn additional bosses after defeating the first one
    if (bossSpawned && enemyKills >= BOSS_SPAWN_THRESHOLD + 5) {
        // If regular boss is defeated, try to spawn Boss1
        if (!boss && !boss1 && !boss2 && rand() % 2 == 0) {
            boss1 = Boss1_Create(renderer, SCREEN_WIDTH/2, GROUND_LEVEL);
            if (boss1) {
                boss1->health = 600;
                boss1->speed = 2;
                bossSpawned = true;
                printf("Boss1 spawned!\n");
            }
        }
        
        // If Boss1 is defeated, try to spawn Boss2
        if (!boss && !boss1 && !boss2 && rand() % 2 == 0) {
            boss2 = Boss2_Create(renderer, SCREEN_WIDTH/2, GROUND_LEVEL);
            if (boss2) {
                boss2->health = 700;
                boss2->speed = 2;
                bossSpawned = true;
                printf("Boss2 spawned!\n");
            }
        }
    }

    // Store player's previous position for collision resolution
    float prevX = player->x;
    float prevY = player->y;

    // Handle sprint ability
    if ((keystate[SDL_SCANCODE_LSHIFT] || keystate[SDL_SCANCODE_RSHIFT]) && 
        (keystate[SDL_SCANCODE_A] || keystate[SDL_SCANCODE_D]) && 
        !isSprinting) {
        isSprinting = true;
        sprintStartTime = SDL_GetTicks();
        canPassThroughEnemies = true;
        printf("Sprint activated! Moving at high speed and can pass through enemies\n");
    }

    // Check if sprint duration has ended
    if (isSprinting) {
        Uint32 currentTime = SDL_GetTicks();
        if (currentTime - sprintStartTime >= SPRINT_DURATION) {
            isSprinting = false;
            canPassThroughEnemies = false;
            printf("Sprint effect ended\n");
        }
    }

    // Update player position
    Player_Update(player, keystate, deltaTime, enemies[0], boss);

    // Apply sprint effect by moving the player faster
    if (isSprinting) {
        // Apply additional movement based on direction
        if (keystate[SDL_SCANCODE_D]) {
            // Move right faster, but check screen boundaries
            int newX = player->x + 10; // Additional movement
            if (newX + player->frameWidth <= RIGHT_BOUNDARY) {
                player->x = newX;
                player->hitbox.x = player->x + player->frameWidth * 0.4;
            } else {
                // If we would go out of bounds, stop at the boundary
                player->x = RIGHT_BOUNDARY - player->frameWidth;
                player->hitbox.x = player->x + player->frameWidth * 0.4;
                // End sprint if we hit the boundary
                isSprinting = false;
                canPassThroughEnemies = false;
                printf("Sprint ended - reached screen boundary\n");
            }
        } else if (keystate[SDL_SCANCODE_A]) {
            // Move left faster, but check screen boundaries
            int newX = player->x - 10; // Additional movement
            if (newX >= LEFT_BOUNDARY) {
                player->x = newX;
                player->hitbox.x = player->x + player->frameWidth * 0.4;
            } else {
                // If we would go out of bounds, stop at the boundary
                player->x = LEFT_BOUNDARY;
                player->hitbox.x = player->x + player->frameWidth * 0.4;
                // End sprint if we hit the boundary
                isSprinting = false;
                canPassThroughEnemies = false;
                printf("Sprint ended - reached screen boundary\n");
            }
        }
    }

    // Handle freeze ability
    if (keystate[SDL_SCANCODE_F] && canFreeze && !freezeActive) {
        freezeActive = true;
        freezeStartTime = SDL_GetTicks();
        lastFreezeTime = freezeStartTime;
        canFreeze = false;
        printf("FREEZE ACTIVATED!\n");
    }

    // Check if freeze should end
    if (freezeActive) {
        Uint32 currentTime = SDL_GetTicks();
        if (currentTime - freezeStartTime >= FREEZE_DURATION) {
            freezeActive = false;
            printf("FREEZE ENDED!\n");
        }
    }

    // Check if freeze cooldown has ended
    if (!canFreeze) {
        Uint32 currentTime = SDL_GetTicks();
        if (currentTime - lastFreezeTime >= FREEZE_COOLDOWN) {
            canFreeze = true;
            printf("FREEZE READY!\n");
        }
    }

    // Check collisions with all enemies
    for (int i = 0; i < enemyCount; i++) {
        if (!enemies[i] || !enemies[i]->isAlive) continue;

        // Skip collision check if freeze is active or if sprinting
        if (freezeActive || canPassThroughEnemies) continue;

        // Check if player is colliding with enemy
        if (SDL_HasIntersection(&player->hitbox, &enemies[i]->hitbox)) {
            // Only prevent horizontal movement through enemies
            // If moving right and colliding, move back
            if (player->x > prevX) {
                player->x = prevX;
                player->hitbox.x = player->x;
            }
            // If moving left and colliding, move back
            else if (player->x < prevX) {
                player->x = prevX;
                player->hitbox.x = player->x;
            }
            // Allow vertical movement (jumping and falling)
        }
    }

    // Check collisions with all bosses - only prevent horizontal movement
    if (boss && boss->isAlive && !freezeActive && !canPassThroughEnemies) {
        if (SDL_HasIntersection(&player->hitbox, &boss->hitbox)) {
            // Only prevent horizontal movement
            player->x = prevX;
            player->hitbox.x = player->x;
        }
    }

    if (boss1 && boss1->isAlive && !freezeActive && !canPassThroughEnemies) {
        if (SDL_HasIntersection(&player->hitbox, &boss1->hitbox)) {
            // Only prevent horizontal movement
            player->x = prevX;
            player->hitbox.x = player->x;
        }
    }

    if (boss2 && boss2->isAlive && !freezeActive && !canPassThroughEnemies) {
        if (SDL_HasIntersection(&player->hitbox, &boss2->hitbox)) {
            // Only prevent horizontal movement
            player->x = prevX;
            player->hitbox.x = player->x;
        }
    }

    // Update enemies with safety checks
    for (int i = 0; i < MAX_ENEMIES; i++) {
        if (enemies[i] && enemies[i]->isAlive) {
            // Ensure enemy is within screen bounds
            if (enemies[i]->x < LEFT_BOUNDARY) enemies[i]->x = LEFT_BOUNDARY;
            if (enemies[i]->x > RIGHT_BOUNDARY - enemies[i]->frameWidth) {
                enemies[i]->x = RIGHT_BOUNDARY - enemies[i]->frameWidth;
            }
            
            // Update enemy with safety checks
            if (!freezeActive) {
                Enemy_Update(enemies[i], player, player->x, player->y, deltaTime, 300, 50);
            }

            // Check for player attacks with safety checks
            if (player && (player->isAttack || player->isAttack2) && 
                SDL_HasIntersection(&player->staffHitbox, &enemies[i]->hitbox)) {
                int damage = player->isAttack ? 25 : 50;
                if (isSprinting) {
                    damage *= 2;
                    printf("Sprint attack! Dealt %d damage\n", damage);
                }
                
                int knockback = player->isAttack ? 30 : 60;
                Enemy_TakeDamage(enemies[i], damage, knockback, player->direction == 1);

                if (player->isAttack2) {
                    addScore(ATTACK2_BONUS);
                    enemies[i]->hitFlashTimer = 20;
                    printf("FATAL ATTACK2! Dealt %d damage with %d knockback\n", damage, knockback);
                }
            }
        }
    }

    // Update boss with freeze check
    if (boss && boss->isAlive && !freezeActive) {
        Enemy_Update(boss, player, player->x, player->y, deltaTime, 300, 50);

        if ((player->isAttack || player->isAttack2) && SDL_HasIntersection(&player->staffHitbox, &boss->hitbox)) {
            int damage = player->isAttack ? 25 : 50;
            if (isSprinting) {
                damage *= 2;
            }
            int knockback = player->isAttack ? 30 : 60;
            Enemy_TakeDamage(boss, damage, knockback, player->direction == 1);

            if (player->isAttack2) {
                addScore(ATTACK2_BONUS);
                boss->hitFlashTimer = 20;
            }
        }
    }

    // Update Boss1 with freeze check
    if (boss1 && boss1->isAlive && !freezeActive) {
        Boss1_Update(boss1, player, player->x, player->y, deltaTime);

        if ((player->isAttack || player->isAttack2) && SDL_HasIntersection(&player->staffHitbox, &boss1->hitbox)) {
            int damage = player->isAttack ? 15 : 35;
            if (isSprinting) {
                damage *= 2;
                printf("Sprint attack on Boss1! Dealt %d damage\n", damage);
            }
            
            int knockback = player->isAttack ? 20 : 40;
            Boss1_TakeDamage(boss1, damage, knockback, player->direction == 1);

            if (player->isAttack2) {
                addScore(ATTACK2_BONUS);
                boss1->hitFlashTimer = 25;
                printf("FATAL ATTACK2 on Boss1! Dealt %d damage with %d knockback\n", damage, knockback);
            }
        }
    }

    // Update Boss2 with freeze check
    if (boss2 && boss2->isAlive && !freezeActive) {
        Boss2_Update(boss2, player, player->x, player->y, deltaTime);

        if ((player->isAttack || player->isAttack2) && SDL_HasIntersection(&player->staffHitbox, &boss2->hitbox)) {
            int damage = player->isAttack ? 15 : 35;
            if (isSprinting) {
                damage *= 2;
                printf("Sprint attack on Boss2! Dealt %d damage\n", damage);
            }
            
            int knockback = player->isAttack ? 20 : 40;
            Boss2_TakeDamage(boss2, damage, knockback, player->direction == 1);

            if (player->isAttack2) {
                addScore(ATTACK2_BONUS);
                boss2->hitFlashTimer = 25;
                printf("FATAL ATTACK2 on Boss2! Dealt %d damage with %d knockback\n", damage, knockback);
            }
        }
    }

    // Clean up dead enemies
    for (int i = 0; i < MAX_ENEMIES; i++) {
        if (enemies[i] && !enemies[i]->isAlive) {
            printf("Enemy %d killed!\n", i);
            addScore(ENEMY_POINTS);
            // Add 1 health bar for each enemy killed, only if not at max health
            if (player && player->health < player->maxHealth) {
                player->health = (player->health < player->maxHealth) ? player->health + 1 : player->maxHealth;
                printf("Player gained 1 health bar! Current health: %d/%d\n", player->health, player->maxHealth);
            }
            Enemy_Destroy(enemies[i]);
            enemies[i] = NULL;
            enemyKills++;
        }
    }

    // Check if any boss is defeated
    if (boss && !boss->isAlive) {
        printf("Regular boss defeated!\n");
        addScore(BOSS_POINTS);
        // Refill health to full when boss is defeated, only if not already at max health
        if (player && player->health < player->maxHealth) {
            player->health = player->maxHealth;
            printf("Health fully restored! Current health: %d/%d\n", player->health, player->maxHealth);
        }
        Enemy_Destroy(boss);
        boss = NULL;
        showBossDefeatedMessage = true;
        messageStartTime = SDL_GetTicks();
        bossSpawned = false;  // Reset boss spawned flag
    }
    if (boss1 && !boss1->isAlive) {
        printf("Boss1 defeated! (%d/%d)\n", boss1DefeatedCount + 1, REQUIRED_BOSS1_DEFEATS);
        addScore(BOSS_POINTS);
        boss1DefeatedCount++;
        // Refill health to full when boss1 is defeated, only if not already at max health
        if (player && player->health < player->maxHealth) {
            player->health = player->maxHealth;
            printf("Health fully restored! Current health: %d/%d\n", player->health, player->maxHealth);
        }
        Boss1_Destroy(boss1);
        boss1 = NULL;
        showBossDefeatedMessage = true;
        messageStartTime = SDL_GetTicks();
        bossSpawned = false;  // Reset boss spawned flag
        
        // Check if game should end
        if (boss1DefeatedCount >= REQUIRED_BOSS1_DEFEATS && boss2DefeatedCount >= REQUIRED_BOSS2_DEFEATS) {
            printf("All required bosses defeated! Game completed!\n");
            bossDefeated = true;  // This will trigger game over state
        }
    }
    if (boss2 && !boss2->isAlive) {
        printf("Boss2 defeated! (%d/%d)\n", boss2DefeatedCount + 1, REQUIRED_BOSS2_DEFEATS);
        addScore(BOSS_POINTS);
        boss2DefeatedCount++;
        // Refill health to full when boss2 is defeated, only if not already at max health
        if (player && player->health < player->maxHealth) {
            player->health = player->maxHealth;
            printf("Health fully restored! Current health: %d/%d\n", player->health, player->maxHealth);
        }
        Boss2_Destroy(boss2);
        boss2 = NULL;
        showBossDefeatedMessage = true;
        messageStartTime = SDL_GetTicks();
        bossSpawned = false;  // Reset boss spawned flag
        
        // Check if game should end
        if (boss1DefeatedCount >= REQUIRED_BOSS1_DEFEATS && boss2DefeatedCount >= REQUIRED_BOSS2_DEFEATS) {
            printf("All required bosses defeated! Game completed!\n");
            bossDefeated = true;  // This will trigger game over state
        }
    }
    
    // Add safety check for boss defeat counters
    if (boss1DefeatedCount > REQUIRED_BOSS1_DEFEATS) {
        printf("Warning: Boss1 defeat count exceeded maximum. Resetting to %d\n", REQUIRED_BOSS1_DEFEATS);
        boss1DefeatedCount = REQUIRED_BOSS1_DEFEATS;
    }
    
    if (boss2DefeatedCount > REQUIRED_BOSS2_DEFEATS) {
        printf("Warning: Boss2 defeat count exceeded maximum. Resetting to %d\n", REQUIRED_BOSS2_DEFEATS);
        boss2DefeatedCount = REQUIRED_BOSS2_DEFEATS;
    }
    
    // Check if player has defeated enough enemies for health reward
    if (enemyKills >= lastEnemyKillCount + 2) {
        if (player) {
            int currentHealth = player->health;
            int maxHealth = player->maxHealth;
            
            currentHealth += 2;  // Add 2 health points
            if (currentHealth > maxHealth) {
                currentHealth = maxHealth;
            }
            
            player->health = currentHealth;
            printf("Player gained 2 health bars! Current health: %d/%d\n", player->health, player->maxHealth);
            lastEnemyKillCount = enemyKills;
            
            showHealthGainedMessage = true;
            healthGainedMessageTime = SDL_GetTicks();
        }
    }
}

void renderLevel3(SDL_Renderer* renderer, Camera* camera) {
    if (!renderer || !camera) return;

    // Render background with parallax effect
    L3_Background_Render(renderer, background, camera->x);

    // Render enemies
    for (int i = 0; i < enemyCount; i++) {
        if (enemies[i] && enemies[i]->isAlive) {
            Enemy_Render(enemies[i], renderer, camera);
        }
    }

    // Render boss
    if (boss && boss->isAlive) {
        Enemy_Render(boss, renderer, camera);
    }

    // Render Boss1
    if (boss1 && boss1->isAlive) {
        Boss1_Render(boss1, renderer, camera);
    }

    // Render Boss2
    if (boss2 && boss2->isAlive) {
        Boss2_Render(boss2, renderer, camera);
    }

    // Render player
    if (player) {
        Player_Render(player, renderer, camera, NULL, NULL);
        
        // Render health bar
        Player_RenderHealthBar(player, renderer);
    }

    // Render sprint effect
    if (isSprinting) {
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        
        for (int i = 0; i < 3; i++) {
            int alpha = 128 - (i * 30);
            if (alpha < 0) alpha = 0;
            
            if (player->direction == 1) {
                SDL_SetRenderDrawColor(renderer, 0, 0, 255, alpha);
            } else {
                SDL_SetRenderDrawColor(renderer, 255, 0, 0, alpha);
            }
            
            SDL_Rect trailRect;
            if (player->direction == 1) {
                trailRect = (SDL_Rect){
                    player->hitbox.x - (20 + i * 10),
                    player->hitbox.y,
                    20,
                    player->hitbox.h
                };
            } else {
                trailRect = (SDL_Rect){
                    player->hitbox.x + player->hitbox.w + (i * 10),
                    player->hitbox.y,
                    20,
                    player->hitbox.h
                };
            }
            SDL_RenderFillRect(renderer, &trailRect);
        }
        
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    }

    // Render score
    char scoreText[32];
    snprintf(scoreText, sizeof(scoreText), "Shades Collected: %d", scoreboard.score);
    SDL_Surface* textSurface = TTF_RenderText_Blended(scoreFont, scoreText, whiteColor);
    if (textSurface) {
        SDL_Texture* textTexture = SDL_CreateTextureFromSurface(renderer, textSurface);
        if (textTexture) {
            SDL_Rect textRect = { SCORE_BAR_X + 10, SCORE_BAR_Y + 10, textSurface->w, textSurface->h };
            SDL_RenderCopy(renderer, textTexture, NULL, &textRect);
            SDL_DestroyTexture(textTexture);
        }
        SDL_FreeSurface(textSurface);
    }

    // Render boss defeat progress
    char bossProgressText[64];
    snprintf(bossProgressText, sizeof(bossProgressText), "Boss1: %d/%d  Boss2: %d/%d", 
             boss1DefeatedCount, REQUIRED_BOSS1_DEFEATS, 
             boss2DefeatedCount, REQUIRED_BOSS2_DEFEATS);
    SDL_Surface* progressSurface = TTF_RenderText_Blended(scoreFont, bossProgressText, whiteColor);
    if (progressSurface) {
        SDL_Texture* progressTexture = SDL_CreateTextureFromSurface(renderer, progressSurface);
        if (progressTexture) {
            SDL_Rect progressRect = { SCORE_BAR_X + 10, SCORE_BAR_Y + 30, progressSurface->w, progressSurface->h };
            SDL_RenderCopy(renderer, progressTexture, NULL, &progressRect);
            SDL_DestroyTexture(progressTexture);
        }
        SDL_FreeSurface(progressSurface);
    }

    // Check if game should end
    if (scoreboard.score >= MAX_SCORE && !showBossDefeatedMessage) {
        showBossDefeatedMessage = true;
        messageStartTime = SDL_GetTicks();
        bossDefeated = true;  // This will trigger game over state
        printf("Game completed! Final score: %d\n", scoreboard.score);
    }

    // Render message if active
    if (showBossDefeatedMessage) {
        Uint32 currentTime = SDL_GetTicks();
        if (currentTime - messageStartTime < MESSAGE_DURATION) {
            SDL_Surface* messageSurface = TTF_RenderText_Blended(messageFont, "BOSS DEFEATED!", goldColor);
            if (messageSurface) {
                SDL_Texture* messageTexture = SDL_CreateTextureFromSurface(renderer, messageSurface);
                if (messageTexture) {
                    SDL_Rect messageRect = {
                        (SCREEN_WIDTH - messageSurface->w) / 2,
                        (SCREEN_HEIGHT - messageSurface->h) / 2,
                        messageSurface->w,
                        messageSurface->h
                    };
                    SDL_RenderCopy(renderer, messageTexture, NULL, &messageRect);
                    SDL_DestroyTexture(messageTexture);
                }
                SDL_FreeSurface(messageSurface);
            }
        }
        else {
            showBossDefeatedMessage = false;
        }
    }
    
    // Render level complete message
    if (bossDefeated) {
        SDL_Surface* completeSurface = TTF_RenderText_Blended(messageFont, "LEVEL COMPLETE!", goldColor);
        if (completeSurface) {
            SDL_Texture* completeTexture = SDL_CreateTextureFromSurface(renderer, completeSurface);
            if (completeTexture) {
                SDL_Rect completeRect = {
                    (SCREEN_WIDTH - completeSurface->w) / 2,
                    (SCREEN_HEIGHT - completeSurface->h) / 2 - 50,
                    completeSurface->w,
                    completeSurface->h
                };
                SDL_RenderCopy(renderer, completeTexture, NULL, &completeRect);
                SDL_DestroyTexture(completeTexture);
            }
            SDL_FreeSurface(completeSurface);
        }
    }
}

int isLevel3Complete() {
    // Add safety checks for boss defeat counters
    if (boss1DefeatedCount > REQUIRED_BOSS1_DEFEATS) {
        printf("Warning: Boss1 defeat count exceeded maximum. Resetting to %d\n", REQUIRED_BOSS1_DEFEATS);
        boss1DefeatedCount = REQUIRED_BOSS1_DEFEATS;
    }
    
    if (boss2DefeatedCount > REQUIRED_BOSS2_DEFEATS) {
        printf("Warning: Boss2 defeat count exceeded maximum. Resetting to %d\n", REQUIRED_BOSS2_DEFEATS);
        boss2DefeatedCount = REQUIRED_BOSS2_DEFEATS;
    }
    
    return bossDefeated;
}

void destroyLevel3() {
    if (player) {
        Player_Destroy(player);
        player = NULL;
    }

    for (int i = 0; i < enemyCount; i++) {
        if (enemies[i]) {
            Enemy_Destroy(enemies[i]);
            enemies[i] = NULL;
        }
    }

    if (boss) {
        Enemy_Destroy(boss);
        boss = NULL;
    }

    if (boss1) {
        Boss1_Destroy(boss1);
        boss1 = NULL;
    }

    if (boss2) {
        Boss2_Destroy(boss2);
        boss2 = NULL;
    }

    if (scoreFont) {
        TTF_CloseFont(scoreFont);
        scoreFont = NULL;
    }

    if (messageFont) {
        TTF_CloseFont(messageFont);
        messageFont = NULL;
    }

    if (platformTexture) {
        SDL_DestroyTexture(platformTexture);
        platformTexture = NULL;
    }

    for (int i = 0; i < 10; i++) {
        if (bossHealthTextures[i]) {
            SDL_DestroyTexture(bossHealthTextures[i]);
            bossHealthTextures[i] = NULL;
        }
    }

    // Clean up background
    if (background) {
        L3_Background_Destroy(background);
        background = NULL;
    }
} 