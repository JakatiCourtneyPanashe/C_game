/* Created By COURTNEY JAKATI | 27/03/2025 09:00
 * Level3 implementation - Core game logic and rendering
 */
#include "level3.h"
#include "player.h"
#include "enemy.h"
#include "L3_background.h"
#include "boss1.h"
#include "boss2.h"
#include "pause.h"  // Add pause.h include
#include "sounds.h"  // Add sounds.h include
#include <SDL.h>
#include <stdbool.h>
#include <stdio.h>
#include <SDL_ttf.h>
#include <SDL_image.h>
#include <SDL_mixer.h>

// Game over state
static Uint32 gameOverStartTime = 0;
static const Uint32 GAME_OVER_DURATION = 2000;  // 2 seconds for game over message

#define SCREEN_WIDTH 800
#define SCREEN_HEIGHT 600
//#define GROUND_LEVEL (SCREEN_HEIGHT )
#define DEATH_ANIMATION_FRAMES 7
#define DEATH_ANIMATION_DELAY 100  // Milliseconds between frames

// Stamina bar constants
#define MAX_STAMINA_CHARGES 24
#define STAMINA_BAR_WIDTH 200
#define STAMINA_BAR_HEIGHT 60
#define STAMINA_BAR_X 20
#define STAMINA_BAR_Y 130
#define STAMINA_DURATION 3000  // 3 seconds
#define STAMINA_COOLDOWN 10000 // 10 seconds cooldown
#define STAMINA_MULTIPLIER 3.0f // 3x speed during stamina
static bool staminaKeyHeld = false;


// Stamina bar state
static int staminaCharges = MAX_STAMINA_CHARGES;
static bool isStaminaActive = false;
static Uint32 staminaStartTime = 0;
static Uint32 lastStaminaUseTime = 0;
static bool canUseStamina = true;
static SDL_Texture* staminaBarTexture = NULL;
static SDL_Texture* staminaBarBackgroundTexture = NULL;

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
static SDL_Color redColor = { 255, 0, 0, 255 };  // Add red color for game over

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

// Death animation state
static SDL_Texture* deathTexture = NULL;
static int deathFrame = 0;
static Uint32 lastDeathFrameTime = 0;
static bool isPlayerDying = false;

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

// Time freeze constants
#define MAX_FREEZE_CHARGES 4
#define FREEZE_BAR_WIDTH 200
#define FREEZE_BAR_HEIGHT 60
#define FREEZE_BAR_X 20
#define FREEZE_BAR_Y 200
#define FREEZE_DURATION 2000  // 2 seconds freeze duration
#define FREEZE_COOLDOWN 5000  // 5 seconds cooldown

// Time freeze state
static int freezeCharges = MAX_FREEZE_CHARGES;
static bool isFreezeActive = false;
static Uint32 lastFreezeUseTime = 0;
static bool canUseFreeze = true;
static SDL_Texture* freezeBarTexture = NULL;
static SDL_Texture* freezeBarBackgroundTexture = NULL;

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

Enemy* level3_enemies[MAX_ENEMIES];  // Definition of level 3 enemies array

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
        "./Sprites/Death.png",  // Updated death sprite path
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

    // Triple the player's health instead of doubling it
    player->health *= 3;
    player->maxHealth *= 3;
    printf("Player health increased to %d/%d\n", player->health, player->maxHealth);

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

    // Load stamina bar textures
    staminaBarTexture = IMG_LoadTexture(renderer, "./health_bar/Stamina Bar/Stamina Bar/8stamina.png");
    staminaBarBackgroundTexture = IMG_LoadTexture(renderer, "./health_bar/Stamina Bar/Stamina Bar/0stamina.png");
    if (!staminaBarTexture || !staminaBarBackgroundTexture) {
        printf("Failed to load stamina bar textures: %s\n", IMG_GetError());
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

    // Load death animation texture
    deathTexture = IMG_LoadTexture(renderer, "./Sprites/Death.png");
    if (!deathTexture) {
        printf("Failed to load death texture: %s\n", IMG_GetError());
    }

    // Spawn Boss1 first
    boss1 = Boss1_Create(renderer, SCREEN_WIDTH/2, GROUND_LEVEL);
    if (boss1) {
        boss1->health = 600;
        boss1->speed = 2;
        bossSpawned = true;
        printf("Boss1 spawned first!\n");
    }

    // Load time freeze bar textures
    freezeBarTexture = IMG_LoadTexture(renderer, "./health_bar/Time Freeze/8tf.png");
    freezeBarBackgroundTexture = IMG_LoadTexture(renderer, "./health_bar/Time Freeze/0tf.png");
    if (!freezeBarTexture || !freezeBarBackgroundTexture) {
        printf("Failed to load time freeze bar textures: %s\n", IMG_GetError());
    } else {
        printf("Successfully loaded time freeze bar textures\n");
    }

    // Initialize freeze ability as unlocked
    freezeAbilityUnlocked = true;
    freezeCharges = MAX_FREEZE_CHARGES;
    printf("Freeze ability initialized with %d charges\n", freezeCharges);
}



void updateLevel3(SDL_Renderer* renderer, const Uint8* keystate, Uint32 deltaTime, Camera* camera) {
    if (gShouldRestartLevel) {
        restartLevel3(renderer);
        return;
    }

    if (!player || !renderer) return;

    // Check for level completion and spacebar press
    if (showEnterPrompt && keystate[SDL_SCANCODE_SPACE]) {
        printf("Spacebar pressed in level 3, signaling game completion\n");
        player->health = -2000;  // Signal to exit game
        bossDefeated = true;     // Ensure bossDefeated is set
        showEnterPrompt = false; // Clear the prompt
        return;
    }

    // Check for death state
    if (!bossDefeated && player->health <= 0 && !player->isDying) {
        player->isDying = true;
        player->deathFrame = 0;
        player->lastDeathFrameTime = SDL_GetTicks();
        gameOverStartTime = SDL_GetTicks();  // Start game over timer when death begins
        printf("Player death initiated in Level 3!\n");
        Mix_PlayChannel(-1, playerDyingSound, 0);  // Play player dying sound
        return;
    }

    // If player is dying, only update death animation
    if (player->isDying) {
        Uint32 currentTime = SDL_GetTicks();
        if (currentTime - player->lastDeathFrameTime >= 150) { // Slower death animation (150ms between frames)
            player->deathFrame++;
            player->lastDeathFrameTime = currentTime;
            
            if (player->deathFrame >= player->numDeathFrames) {
                // Death animation complete, wait for game over duration
                if (currentTime - gameOverStartTime >= GAME_OVER_DURATION) {
                    Mix_PlayChannel(-1, gameOverSound, 0);  // Play game over sound
                    gIsPaused = true; // Show pause menu after game over
                    return;
                }
            }
        }
        return; // Don't process any other updates while dying
    }

    // Check for restart when player is dead
    if (isPlayerDying && keystate[SDL_SCANCODE_R]) {
        // Reset player
        if (player) {
            player->health = player->maxHealth;
            player->x = 200;  // Initial x position
            player->y = GROUND_LEVEL - player->frameHeight;  // Initial y position
        }
        
        // Reset game state
        isPlayerDying = false;
        deathFrame = 0;
        enemyCount = 0;
        enemyKills = 0;
        lastEnemyKillCount = 0;
        bossSpawned = false;
        bossDefeated = false;
        
        // Clean up existing enemies and bosses
        for (int i = 0; i < MAX_ENEMIES; i++) {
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
        
        // Reset boss defeat counters
        boss1DefeatedCount = 0;
        boss2DefeatedCount = 0;
        
        // Reset score
        scoreboard.score = 0;
        
        // Spawn Boss1 first
        boss1 = Boss1_Create(renderer, SCREEN_WIDTH/2, GROUND_LEVEL);
        if (boss1) {
            boss1->health = 600;
            boss1->speed = 2;
            bossSpawned = true;
            printf("Boss1 spawned first!\n");
        }
        
        return;
    }

    // Update death animation if player is dying
    if (isPlayerDying) {
        Uint32 currentTime = SDL_GetTicks();
        if (currentTime - lastDeathFrameTime >= DEATH_ANIMATION_DELAY) {
            deathFrame++;
            lastDeathFrameTime = currentTime;
            if (deathFrame >= DEATH_ANIMATION_FRAMES) {
                // Player is fully dead, game over
                bossDefeated = true;
                printf("Player death animation complete\n");
                // Reset player position to prevent rendering
                player->x = -1000;
                player->y = -1000;
            }
        }
        
        // Check for Enter key to return to menu when game over
        if (keystate[SDL_SCANCODE_RETURN] && deathFrame >= DEATH_ANIMATION_FRAMES) {
            player->health = -999;  // Signal to return to menu
            return;
        }
    }

    // If game is completed, don't spawn any more enemies or bosses
    if (bossDefeated) {
        // Only update and render existing objects
        if (player) {
            Player_Update(player, keystate, deltaTime, NULL, NULL);
        }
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
    
    // Spawn additional bosses after defeating the first one with proper cleanup checks
    if (bossSpawned && enemyKills >= BOSS_SPAWN_THRESHOLD + 5) {
        // If regular boss is defeated, try to spawn Boss1
        if (!boss && !boss1 && !boss2 && rand() % 2 == 0) {
            boss1 = Boss1_Create(renderer, SCREEN_WIDTH/2, GROUND_LEVEL);
            if (boss1) {
                boss1->health = 600;
                boss1->speed = 2;
                printf("Boss1 spawned!\n");
            }
        }
        
        // If Boss1 is defeated, try to spawn Boss2
        if (!boss && !boss1 && !boss2 && rand() % 2 == 0) {
            boss2 = Boss2_Create(renderer, SCREEN_WIDTH/2, GROUND_LEVEL);
            if (boss2) {
                boss2->health = 700;
                boss2->speed = 2;
                printf("Boss2 spawned!\n");
            }
        }
    }

    // Update player position
    player->x += player->dx * deltaTime;
    player->y += player->dy * deltaTime;

    // Handle stamina ability (using shift)
 if ((keystate[SDL_SCANCODE_LSHIFT] || keystate[SDL_SCANCODE_RSHIFT]) &&
    (keystate[SDL_SCANCODE_A] || keystate[SDL_SCANCODE_D])) {

    if (!staminaKeyHeld && staminaCharges > 0 && !isStaminaActive) {
        isStaminaActive = true;
        staminaStartTime = SDL_GetTicks();
        lastStaminaUseTime = staminaStartTime;
        staminaCharges--;
        canPassThroughEnemies = true;
        staminaKeyHeld = true;
        printf("Stamina activated! %d charges remaining\n", staminaCharges);
    }
} else {
    staminaKeyHeld = false;
}

    // Check if stamina should end
    if (isStaminaActive) {
        Uint32 currentTime = SDL_GetTicks();
        if (currentTime - staminaStartTime >= STAMINA_DURATION) {
            isStaminaActive = false;
            canPassThroughEnemies = false;
            printf("Stamina effect ended\n");
        }
    }

    // Apply stamina effect
    if (isStaminaActive) {
        player->speed = player->baseSpeed * STAMINA_MULTIPLIER;  // Triple player speed
    } else {
        player->speed = player->baseSpeed;  // Reset to normal speed
    }

    // Store player's previous position for collision resolution
    float prevX = player->x;
    float prevY = player->y;

    // Handle sprint ability
  // Handle sprint ability - only if stamina is available
    if ((keystate[SDL_SCANCODE_LSHIFT] || keystate[SDL_SCANCODE_RSHIFT]) &&
        (keystate[SDL_SCANCODE_A] || keystate[SDL_SCANCODE_D]) &&
        !isSprinting && staminaCharges > 0) {
        isSprinting = true;
        sprintStartTime = SDL_GetTicks();
        canPassThroughEnemies = true;
        staminaCharges--;  // Decrease stamina on sprint too
        printf("Sprint activated! Moving at high speed and can pass through enemies. Stamina left: %d\n", staminaCharges);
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

    // Update player position with safety check
    Enemy* firstEnemy = (enemies[0] && enemies[0]->isAlive) ? enemies[0] : NULL;
    Player_Update(player, keystate, deltaTime, firstEnemy, boss);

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
    if (keystate[SDL_SCANCODE_F] && canFreeze && !freezeActive && freezeCharges > 0) {
        freezeActive = true;
        freezeStartTime = SDL_GetTicks();
        lastFreezeTime = freezeStartTime;
        canFreeze = false;
        freezeCharges--;  // Decrease freeze charges when activated
        printf("FREEZE ACTIVATED! %d charges remaining\n", freezeCharges);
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
    for (int i = 0; i < MAX_ENEMIES; i++) {
        if (!enemies[i]) continue;  // Skip if null
        if (!enemies[i]->isAlive) continue;  // Skip if not alive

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
        if (boss1->isAttacking && boss1->currentFrame >= 2 && boss1->currentFrame <= 5) {
            Uint32 currentTime = SDL_GetTicks();
            if (SDL_HasIntersection(&player->hitbox, &boss1->hitbox) &&
                currentTime - player->lastDamageTime > 500) {
                Player_TakeDamage(player, 15); // Boss1 deals 15 damage to player
                player->lastDamageTime = currentTime;
            }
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
                float playerDistance = fabs(enemies[i]->x - player->x);
                bool playerInTerritory = true; // No territory zones in level 3

                if (playerInTerritory && playerDistance < 75) {
                    enemies[i]->state = ENEMY_STATE_CHASE;

                    if (playerDistance < 40) {
                        enemies[i]->state = ENEMY_STATE_ATTACK;
                    }
                }
                else {
                    enemies[i]->state = ENEMY_STATE_PATROL;
                }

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

        // Boss1 hurts player on collision
        if (boss1->isAttacking && boss1->currentFrame >= 2 && boss1->currentFrame <= 5) {
            Uint32 currentTime = SDL_GetTicks();
            if (SDL_HasIntersection(&player->hitbox, &boss1->hitbox) &&
                currentTime - player->lastDamageTime > 500) {
                Player_TakeDamage(player, 15); // Boss1 deals 15 damage to player
                player->lastDamageTime = currentTime;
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

            // Award 2 stamina bars if not full
            if (staminaCharges < MAX_STAMINA_CHARGES) {
                staminaCharges += 2;
                if (staminaCharges > MAX_STAMINA_CHARGES) {
                    staminaCharges = MAX_STAMINA_CHARGES;
                }
                printf("Awarded 2 stamina bars! Current stamina: %d/%d\n", staminaCharges, MAX_STAMINA_CHARGES);
            }

            // Clean up the enemy
            Enemy_Destroy(enemies[i]);
            enemies[i] = NULL;

            // Increment the enemy kill count
            enemyKills++;
        }
    }

    // Check if player has defeated enough enemies for health reward
    if (enemyKills >= lastEnemyKillCount + 2) {
        if (player && player->health < player->maxHealth) {
            player->health = (player->health < player->maxHealth) ? player->health + 1 : player->maxHealth;
            printf("Player gained 1 health bar! Current health: %d/%d\n", player->health, player->maxHealth);
            lastEnemyKillCount = enemyKills;
            
            showHealthGainedMessage = true;
            healthGainedMessageTime = SDL_GetTicks();
        }
    }

    // Check if any boss is defeated
    if (boss && !boss->isAlive) {
        printf("Regular boss defeated!\n");
        addScore(BOSS_POINTS);
        // Refill stamina when boss is defeated
        staminaCharges = MAX_STAMINA_CHARGES;
        printf("Stamina fully restored! %d charges available\n", staminaCharges);
        // Refill health to full when boss is defeated, only if not already at max health
        if (player && player->health < player->maxHealth) {
            player->health = player->maxHealth;
            printf("Health fully restored! Current health: %d/%d\n", player->health, player->maxHealth);
        }
        Enemy_Destroy(boss);
        boss = NULL;
     
    }
    if (boss1 && !boss1->isAlive) {
        printf("Boss1 defeated! (%d/%d)\n", boss1DefeatedCount + 1, REQUIRED_BOSS1_DEFEATS);
        addScore(BOSS_POINTS);
        boss1DefeatedCount++;
        // Refill stamina when boss1 is defeated
        staminaCharges = MAX_STAMINA_CHARGES;
        printf("Stamina fully restored! %d charges available\n", staminaCharges);
        // Refill health to full when boss1 is defeated, only if not already at max health
        if (player && player->health < player->maxHealth) {
            player->health = player->maxHealth;
            printf("Health fully restored! Current health: %d/%d\n", player->health, player->maxHealth);
        }
        Boss1_Destroy(boss1);
        boss1 = NULL;
       
        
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
        // Refill stamina when boss2 is defeated
        staminaCharges = MAX_STAMINA_CHARGES;
        printf("Stamina fully restored! %d charges available\n", staminaCharges);
        // Refill health to full when boss2 is defeated, only if not already at max health
        if (player && player->health < player->maxHealth) {
            player->health = player->maxHealth;
            printf("Health fully restored! Current health: %d/%d\n", player->health, player->maxHealth);
        }
        Boss2_Destroy(boss2);
        boss2 = NULL;
       
        
        // Check if game should end
        if (boss1DefeatedCount >= REQUIRED_BOSS1_DEFEATS && boss2DefeatedCount >= REQUIRED_BOSS2_DEFEATS) {
            printf("All required bosses defeated! Game completed!\n");
            bossDefeated = true;  // This will trigger game over state
        }
    }
    
    // Add safety check for boss defeat counters
    if (boss1DefeatedCount >= REQUIRED_BOSS1_DEFEATS + 1) {  // Allow one more than required to complete the defeat
        printf("Warning: Boss1 defeat count exceeded maximum. Resetting to %d\n", REQUIRED_BOSS1_DEFEATS);
        boss1DefeatedCount = REQUIRED_BOSS1_DEFEATS;
    }
    
    if (boss2DefeatedCount >= REQUIRED_BOSS2_DEFEATS + 1) {  // Keep consistent with Boss1 check
        printf("Warning: Boss2 defeat count exceeded maximum. Resetting to %d\n", REQUIRED_BOSS2_DEFEATS);
        boss2DefeatedCount = REQUIRED_BOSS2_DEFEATS;
    }
    
    // Check if game should end
    if (boss1DefeatedCount >= REQUIRED_BOSS1_DEFEATS && boss2DefeatedCount >= REQUIRED_BOSS2_DEFEATS) {
        printf("All required bosses defeated! Game completed!\n");
        bossDefeated = true;  // This will trigger game over state
        
        // Clean up any remaining enemies and bosses
        for (int i = 0; i < MAX_ENEMIES; i++) {
            if (enemies[i]) {
                Enemy_Destroy(enemies[i]);
                enemies[i] = NULL;
            }
        }
        enemyCount = 0;
        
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
        
        // Check for Enter key to proceed to next level
        if (keystate[SDL_SCANCODE_RETURN] && showEnterPrompt) {
            player->health = -1000;  // Signal to go to next level
            return;
        }
    }
    if (bossDefeated && keystate[SDL_SCANCODE_SPACE]) {
        printf("Level 3: SPACE pressed after victory. Exiting game now.\n");
        destroyLevel3();   // Optional: clean up level memory
        SDL_Quit();        // Cleanly shut down SDL
        exit(0);           // Immediately close game
    }


}

void renderLevel3(SDL_Renderer* renderer, Camera* camera) {
    if (!renderer || !camera) return;

    // Render background
    L3_Background_Render(renderer, background, camera->x);

    // Render enemies
    for (int i = 0; i < enemyCount && i < MAX_ENEMIES; i++) {
        if (enemies[i] && enemies[i]->isAlive) {
            Enemy_Render(enemies[i], renderer, camera);
        }
    }

    // Render bosses
    if (boss && boss->isAlive) Enemy_Render(boss, renderer, camera);
    if (boss1 && boss1->isAlive) Boss1_Render(boss1, renderer, camera);
    if (boss2 && boss2->isAlive) Boss2_Render(boss2, renderer, camera);

    // Render player
    if (player) {
        if (player->isDying && !bossDefeated) {

            // Death animation with fade
            SDL_Rect srcRect = { player->deathFrame * player->frameWidth, 0, player->frameWidth, player->frameHeight };
            SDL_Rect dstRect = { player->x - camera->x, player->y, player->frameWidth, player->frameHeight };
            float fade = (float)player->deathFrame / player->numDeathFrames;
            SDL_SetTextureAlphaMod(player->deathTexture, (Uint8)(255 * (1.0f - fade * 0.5f)));
            SDL_RenderCopy(renderer, player->deathTexture, &srcRect, &dstRect);
            SDL_SetTextureAlphaMod(player->deathTexture, 255);

            // Game Over text
            TTF_Font* font = TTF_OpenFont("./static/Orbitron-Bold.ttf", 48);
            if (font) {
                SDL_Surface* gameOverSurface = TTF_RenderText_Blended(font, "GAME OVER", redColor);
                if (gameOverSurface) {
                    SDL_Texture* gameOverTexture = SDL_CreateTextureFromSurface(renderer, gameOverSurface);
                    if (gameOverTexture) {
                        SDL_Rect rect = { (SCREEN_WIDTH - gameOverSurface->w) / 2, SCREEN_HEIGHT / 2 - 100, gameOverSurface->w, gameOverSurface->h };
                        SDL_RenderCopy(renderer, gameOverTexture, NULL, &rect);
                        SDL_DestroyTexture(gameOverTexture);
                    }
                    SDL_FreeSurface(gameOverSurface);
                }
                TTF_CloseFont(font);
            }
        }
        else {
            Player_RenderHealthBar(player, renderer);
            Player_Render(player, renderer, camera, level3_enemies[0], boss);
        }
    }

    // Render stamina bar
    if (staminaBarTexture && staminaBarBackgroundTexture) {
        SDL_Rect bg = { STAMINA_BAR_X, STAMINA_BAR_Y, STAMINA_BAR_WIDTH, STAMINA_BAR_HEIGHT };
        SDL_RenderCopy(renderer, staminaBarBackgroundTexture, NULL, &bg);

        if (staminaCharges > 0) {
            SDL_Rect fg = { STAMINA_BAR_X, STAMINA_BAR_Y, (STAMINA_BAR_WIDTH * staminaCharges) / MAX_STAMINA_CHARGES, STAMINA_BAR_HEIGHT };
            SDL_RenderCopy(renderer, staminaBarTexture, NULL, &fg);
        }
    }

    // Render time freeze bar
    if (freezeBarTexture && freezeBarBackgroundTexture) {
        SDL_Rect bg = { FREEZE_BAR_X, FREEZE_BAR_Y, FREEZE_BAR_WIDTH, FREEZE_BAR_HEIGHT };
        SDL_RenderCopy(renderer, freezeBarBackgroundTexture, NULL, &bg);

        if (freezeCharges > 0) {
            SDL_Rect fg = { FREEZE_BAR_X, FREEZE_BAR_Y, (FREEZE_BAR_WIDTH * freezeCharges) / MAX_FREEZE_CHARGES, FREEZE_BAR_HEIGHT };
            SDL_RenderCopy(renderer, freezeBarTexture, NULL, &fg);
        }
    }

    // Render score
    char scoreText[32];
    snprintf(scoreText, sizeof(scoreText), "Shades Collected: %d", scoreboard.score);
    SDL_Surface* scoreSurface = TTF_RenderText_Blended(scoreFont, scoreText, whiteColor);
    if (scoreSurface) {
        SDL_Texture* scoreTexture = SDL_CreateTextureFromSurface(renderer, scoreSurface);
        if (scoreTexture) {
            SDL_Rect rect = { SCORE_BAR_X + 10, SCORE_BAR_Y + 10, scoreSurface->w, scoreSurface->h };
            SDL_RenderCopy(renderer, scoreTexture, NULL, &rect);
            SDL_DestroyTexture(scoreTexture);
        }
        SDL_FreeSurface(scoreSurface);
    }

    // Render boss progress
    char bossProgress[64];
    snprintf(bossProgress, sizeof(bossProgress), "Boss1: %d/%d  Boss2: %d/%d", boss1DefeatedCount, REQUIRED_BOSS1_DEFEATS, boss2DefeatedCount, REQUIRED_BOSS2_DEFEATS);
    SDL_Surface* progressSurface = TTF_RenderText_Blended(scoreFont, bossProgress, whiteColor);
    if (progressSurface) {
        SDL_Texture* progressTexture = SDL_CreateTextureFromSurface(renderer, progressSurface);
        if (progressTexture) {
            SDL_Rect rect = { SCORE_BAR_X + 10, SCORE_BAR_Y + 30, progressSurface->w, progressSurface->h };
            SDL_RenderCopy(renderer, progressTexture, NULL, &rect);
            SDL_DestroyTexture(progressTexture);
        }
        SDL_FreeSurface(progressSurface);
    }

    // Show "LEVEL COMPLETE!" if the final bosses are defeated
    if (bossDefeated) {
        SDL_Surface* completeSurface = TTF_RenderText_Blended(messageFont, "FINAL SHARD COLLECTED!", goldColor);
        SDL_Surface* promptSurface = TTF_RenderText_Blended(scoreFont, "Press SPACE to exit", whiteColor);
        if (promptSurface) {
            SDL_Texture* promptTexture = SDL_CreateTextureFromSurface(renderer, promptSurface);
            if (promptTexture) {
                SDL_Rect promptRect = {
                    (SCREEN_WIDTH - promptSurface->w) / 2,
                    (SCREEN_HEIGHT - promptSurface->h) / 2 + 20,
                    promptSurface->w,
                    promptSurface->h
                };
                SDL_RenderCopy(renderer, promptTexture, NULL, &promptRect);
                SDL_DestroyTexture(promptTexture);
            }
            SDL_FreeSurface(promptSurface);
        }

        if (completeSurface) {
            SDL_Texture* completeTexture = SDL_CreateTextureFromSurface(renderer, completeSurface);
            if (completeTexture) {
                SDL_Rect rect = {
                    (SCREEN_WIDTH - completeSurface->w) / 2,
                    (SCREEN_HEIGHT - completeSurface->h) / 2 - 50,
                    completeSurface->w,
                    completeSurface->h
                };
                SDL_RenderCopy(renderer, completeTexture, NULL, &rect);
                SDL_DestroyTexture(completeTexture);
            }
            SDL_FreeSurface(completeSurface);
        }
    }
}

int isLevel3Complete() {
    // Check for death state first
    if (player && player->isDying && player->deathFrame >= player->numDeathFrames) {
        Uint32 currentTime = SDL_GetTicks();
        if (currentTime - gameOverStartTime >= GAME_OVER_DURATION) {
            printf("Level 3: Player death detected\n");
            return 1; // Return 1 to signal death
        }
    }
    
    // Check for game completion signal
    if (player && player->health == -2000) {
        printf("Level 3: Game completion signal detected\n");
        return 3; // Return 3 to signal game completion
    }
    
    // Check if all enemies and bosses are defeated
    bool allEnemiesDefeated = true;
    for (int i = 0; i < MAX_ENEMIES; i++) {  // Use MAX_ENEMIES instead of enemyCount
        if (enemies[i] && enemies[i]->isAlive) {
            allEnemiesDefeated = false;
            break;
        }
    }

    bool allBossesDefeated = true;
    if (boss && boss->isAlive) allBossesDefeated = false;
    if (boss1 && boss1->isAlive) allBossesDefeated = false;
    if (boss2 && boss2->isAlive) allBossesDefeated = false;

    // If everything is defeated, show the message and enter prompt
    if (allEnemiesDefeated && allBossesDefeated) {
        if (!showBossDefeatedMessage) {
            showBossDefeatedMessage = true;
            messageStartTime = SDL_GetTicks();
            printf("Level 3: All enemies and bosses defeated!\n");
        }
        
        // Show enter prompt after message duration
        if (showBossDefeatedMessage && (SDL_GetTicks() - messageStartTime) > MESSAGE_DURATION) {
            showBossDefeatedMessage = false;
            showEnterPrompt = true;
            printf("Level 3: Space prompt is now visible\n");
        }
    }
    
    // Return true if everything is defeated and we're showing the enter prompt
    if (showEnterPrompt && allEnemiesDefeated && allBossesDefeated) {
        printf("Level 3: Returning completion signal (2)\n");
        return 2;
    }
    
    return 0;
}

void destroyLevel3() {
    if (player) {
        Player_Destroy(player);
        player = NULL;
    }

    for (int i = 0; i < MAX_ENEMIES; i++) {
        if (enemies[i]) {
            Enemy_Destroy(enemies[i]);
            enemies[i] = NULL;
        }
    }
    enemyCount = 0;  // Reset enemy count after cleanup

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

    if (background) {
        L3_Background_Destroy(background);
        background = NULL;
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

    if (scoreFont) {
        TTF_CloseFont(scoreFont);
        scoreFont = NULL;
    }

    if (messageFont && messageFont != scoreFont) {
        TTF_CloseFont(messageFont);
        messageFont = NULL;
    }

    if (deathTexture) {
        SDL_DestroyTexture(deathTexture);
        deathTexture = NULL;
    }

    if (freezeBarTexture) {
        SDL_DestroyTexture(freezeBarTexture);
        freezeBarTexture = NULL;
    }

    if (freezeBarBackgroundTexture) {
        SDL_DestroyTexture(freezeBarBackgroundTexture);
        freezeBarBackgroundTexture = NULL;
    }

    TTF_Quit();
}

void restartLevel3(SDL_Renderer* renderer) {
    // Store the player's dimensions and frame data
    int frameW = player->frameWidth;
    int frameH = player->frameHeight;
    int frames = player->numFrames;
    Uint32 delay = player->frameDelay;

    // Clean up existing level state
    destroyLevel3();

    // Reinitialize the level with the same parameters
    initLevel3(renderer,
        "./player/idle.png",  // Default paths for textures
        "./player/run.png",
        "./player/jump.png",
        "./player/attack.png",
        "./player/attack2.png",
        frameW, frameH, frames, delay);

    // Ensure player is on the ground
    if (player) {
        player->y = GROUND_LEVEL - player->frameHeight;
        player->isGrounded = true;
        player->velocityY = 0;
        player->isJumping = false;
    }

    // Reset pause state
    gShouldRestartLevel = false;
    gIsPaused = false;
}
