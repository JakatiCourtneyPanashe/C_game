/* Created By COURTNEY JAKATI | 27/03/2025 09:00
 * Level2 implementation - Core game logic and rendering
 */
#include "level2.h"
#include "player.h"
#include "enemy.h"
#include "L2_background.h"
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

#define SCREEN_WIDTH 800
#define SCREEN_HEIGHT 600


 /* Game constants */
#define LEFT_BOUNDARY 0
#define RIGHT_BOUNDARY SCREEN_WIDTH
#define MAX_ENEMIES 19
#define MAX_DISTANCE_BETWEEN_ENEMIES 150
#define ENEMY_CHASE_THRESHOLD 75
#define ENEMY_ATTACK_DISTANCE 40
#define ENEMY_SPEED 4

/* UI constants */
static TTF_Font* scoreFont = NULL;
static TTF_Font* messageFont = NULL;
static SDL_Color whiteColor = { 255, 255, 255, 255 };
static SDL_Color goldColor = { 255, 215, 0, 255 };
static SDL_Color redColor = { 255, 0, 0, 255 };

#define SCORE_BAR_WIDTH 200
#define SCORE_BAR_HEIGHT 100
#define SCORE_BAR_X 20
#define SCORE_BAR_Y 58
#define MAX_SCORE 200
#define ENEMY_POINTS 3
#define BOSS_POINTS 10
#define ATTACK2_BONUS 2  // Bonus points for attack2 hits

/* Game state */
static Uint32 messageStartTime = 0;
static const Uint32 MESSAGE_DURATION = 3000;
static bool showBossDefeatedMessage = false;
static bool showBoss2ComingMessage = false;  // Flag to show "Boss2 coming" message
static bool showHealthGainedMessage = false;  // Flag to show "Health gained" message
static Uint32 healthGainedMessageTime = 0;  // Time when health gained message started
static Uint32 boss2SpawnDelay = 3000;  // 3 seconds delay before Boss2 spawns
static Uint32 healthMessageTimer = 3000;  // Duration to show health message
static Uint32 gameOverStartTime = 0;  // Timer for game over state
static const Uint32 GAME_OVER_DURATION = 2000;  // 2 seconds for game over message
static int enemyCount = 2;
static int enemyKills = 0;  // Track number of enemy kills
static int boss1Wave = 0;  // Track which wave of Boss1s we're on
static bool bossSpawned = false;
static bool boss1Spawned = false;
static bool bossDefeated = false;  // Track if boss is defeated
static Uint32 lastBoss1DefeatedTime = 0;  // Track when the last boss1 was defeated
static const Uint32 BOSS2_SPAWN_DELAY = 1000;  // 1 second delay
static bool waitingForBoss2Spawn = false;  // Flag to indicate we're waiting to spawn boss2
static int lastEnemyKillCount = 0;  // Track the last enemy kill count for health rewards

// Stamina bar constants
#define MAX_STAMINA_CHARGES 5
#define STAMINA_BAR_WIDTH 200
#define STAMINA_BAR_HEIGHT 60
#define STAMINA_BAR_X 20
#define STAMINA_BAR_Y 130
#define STAMINA_DURATION 3000  // 3 seconds
#define STAMINA_COOLDOWN 10000 // 10 seconds cooldown
#define STAMINA_MULTIPLIER 4.0f // Increased from 3.0f to 4.0f for faster speed during stamina
static bool staminaKeyHeld = false;

// Time freeze constants
#define MAX_FREEZE_CHARGES 4
#define FREEZE_BAR_WIDTH 200
#define FREEZE_BAR_HEIGHT 60
#define FREEZE_BAR_X 20
#define FREEZE_BAR_Y 200
#define FREEZE_DURATION 2000  // 2 seconds freeze duration
#define FREEZE_COOLDOWN 5000  // 5 seconds cooldown

// Stamina bar state
static int staminaCharges = MAX_STAMINA_CHARGES;
static bool isStaminaActive = false;
static Uint32 staminaStartTime = 0;
static Uint32 lastStaminaUseTime = 0;
static bool canUseStamina = true;
static SDL_Texture* staminaBarTexture = NULL;
static SDL_Texture* staminaBarBackgroundTexture = NULL;

// Time freeze state
static int freezeCharges = MAX_FREEZE_CHARGES;
static bool isFreezeActive = false;
static Uint32 freezeStartTime = 0;
static Uint32 lastFreezeUseTime = 0;
static bool canUseFreeze = true;
static SDL_Texture* freezeBarTexture = NULL;
static SDL_Texture* freezeBarBackgroundTexture = NULL;

// Freeze ability variables
static int defeatedBoss1Count = 0;    // Track number of defeated boss1s
static bool freezeAbilityUnlocked = false;  // Whether the ability is available
static bool freezeActive = false;     // Whether freeze is currently active

static bool showSpecialAttackMessage = false;
static Uint32 specialAttackMessageTime = 0;
/*static bool showFreezeMessage = false;
static Uint32 freezeMessageTime = 0;

static bool showFlashMessage = false;
static Uint32 flashMessageTime = 0;*/



// Sprint ability variables
static bool isSprinting = false;      // Whether player is currently sprinting
static const float SPRINT_SPEED_MULTIPLIER = 3.0f;  // How much faster sprinting is
static bool canPassThroughEnemies = false;  // Whether player can pass through enemies during sprint
static Uint32 sprintStartTime = 0;    // When the sprint started
static const Uint32 SPRINT_DURATION = 1000;  // 1 second sprint duration
static bool showSprintMessage = false;  // Flag to show sprint ability message
static Uint32 sprintMessageTime = 0;   // Time when sprint message started

// Define the enemies array with the correct size
static Enemy* level2_enemies[19];  // Match MAX_ENEMIES constant
static Player* player;
static Boss2* boss;
static Boss1* boss1;
static Boss1* boss1_2;  // Second Boss1 instance
static Boss1* boss1_3;  // Third Boss1 instance
static L2_Scoreboard scoreboard;
static Platform platform1 = { 400, GROUND_LEVEL - 100, 200, 20 }; // Example position and size
static SDL_Texture* platformTexture = NULL;

// Add with other static variables
static SDL_Texture* bossHealthTextures[10]; // Remove the { NULL } initializer
static const int BOSS_HEALTH_BAR_WIDTH = 300;
static const int BOSS_HEALTH_BAR_HEIGHT = 100;
static const int BOSS_HEALTH_BAR_X = SCREEN_WIDTH - 300-10; // 20 pixels from right edge
static const int BOSS_HEALTH_BAR_Y = 10; // 20 pixels from top

// Wave system variables
static int currentWave = 1;  // Track the current wave (1, 2, or 3)
static bool wave2Complete = false;  // Track if wave 2 is complete
static bool wave3Complete = false;  // Track if wave 3 is complete

static bool showEnterPrompt = false;

// Pause state variables
extern bool gIsPaused;  // Declare as extern since it's defined in pause.c
extern bool gShouldRestartLevel;  // Declare as extern since it's defined in pause.c

// Add these variables with other static variables
static bool showFreezeMessage = false;
static bool showFlashMessage = false;
static Uint32 freezeMessageTime = 0;
static Uint32 flashMessageTime = 0;
static const Uint32 ABILITY_MESSAGE_DURATION = 2000; // 2 seconds

void initLevel2(SDL_Renderer* renderer,
    const char* idlePath, const char* runPath,
    const char* jumpPath, const char* attackPath, const char* attack2Path,
    int frameW, int frameH, int frames, Uint32 delay) {
    // Full level reset to avoid mid-state restarts
    messageStartTime = 0;
    showBossDefeatedMessage = false;
    showBoss2ComingMessage = false;
    showHealthGainedMessage = false;
    healthGainedMessageTime = 0;
    gameOverStartTime = 0;
    enemyCount = 2;
    enemyKills = 0;
    boss1Wave = 0;
    bossSpawned = false;
    boss1Spawned = false;
    bossDefeated = false;
    lastBoss1DefeatedTime = 0;
    waitingForBoss2Spawn = false;
    lastEnemyKillCount = 0;

    staminaCharges = MAX_STAMINA_CHARGES;
    isStaminaActive = false;
    staminaStartTime = 0;
    lastStaminaUseTime = 0;
    canUseStamina = true;

    freezeCharges = MAX_FREEZE_CHARGES;
    isFreezeActive = false;
    freezeStartTime = 0;
    lastFreezeUseTime = 0;
    canUseFreeze = true;

    defeatedBoss1Count = 0;
    freezeAbilityUnlocked = false;
    freezeActive = false;

    isSprinting = false;
    canPassThroughEnemies = false;
    sprintStartTime = 0;
    showSprintMessage = false;

    currentWave = 1;
    wave2Complete = false;
    wave3Complete = false;

    showEnterPrompt = false;

    if (!renderer) return;

    L2_initBackground(renderer);

    player = Player_Create(renderer,
        idlePath,
        runPath,
        jumpPath,
        attackPath,
        attack2Path,
        "./Sprites/Death.png",  // Updated death sprite path
        100,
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

    // Create initial enemies
    level2_enemies[0] = Enemy_Create(renderer,
        enemyIdleImagePaths,
        enemyRunImagePaths,
        enemyAttackPaths,
        enemyDeathPaths,
        100, GROUND_LEVEL, 50, 50, 100
    );

    level2_enemies[1] = Enemy_Create(renderer,
        enemyIdleImagePaths,
        enemyRunImagePaths,
        enemyAttackPaths,
        enemyDeathPaths,
        300, GROUND_LEVEL, 50, 50, 100
    );

    if (!level2_enemies[0] || !level2_enemies[1]) {
        printf("Failed to create enemies!\n");
    }

    scoreboard.score = 0;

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

    // Load stamina bar textures
    staminaBarTexture = IMG_LoadTexture(renderer, "./health_bar/Stamina Bar/Stamina Bar/8stamina.png");
    staminaBarBackgroundTexture = IMG_LoadTexture(renderer, "./health_bar/Stamina Bar/Stamina Bar/0stamina.png");
    if (!staminaBarTexture || !staminaBarBackgroundTexture) {
        printf("Failed to load stamina bar textures: %s\n", IMG_GetError());
    }
    
    // Load time freeze bar textures
    freezeBarTexture = IMG_LoadTexture(renderer, "./health_bar/Time Freeze/8tf.png");
    freezeBarBackgroundTexture = IMG_LoadTexture(renderer, "./health_bar/Time Freeze/0tf.png");
    if (!freezeBarTexture || !freezeBarBackgroundTexture) {
        printf("Failed to load time freeze bar textures: %s\n", IMG_GetError());
    } else {
        printf("Successfully loaded time freeze bar textures\n");
    }
    
    platformTexture = IMG_LoadTexture(renderer, "./tileset/tileset/trial.png");
    if (!platformTexture) {
        printf("Failed to load platform texture: %s\n", IMG_GetError());
    }

    // Initialize boss health bar textures to NULL
    for (int i = 0; i < 10; i++) {
        bossHealthTextures[i] = NULL;
    }

    // Load boss health bar textures
    char healthPath[256];
    for (int i = 0; i < 9; i++) {
        snprintf(healthPath, sizeof(healthPath), "./health_bar/Boss Enemy Health Bar/Health%d.png", i);
        bossHealthTextures[i] = IMG_LoadTexture(renderer, healthPath);
        if (!bossHealthTextures[i]) {
            printf("Failed to load boss health texture %d: %s\n", i, IMG_GetError());
        }
    }
    // Load full health texture
    bossHealthTextures[9] = IMG_LoadTexture(renderer, "./health_bar/Boss Enemy Health Bar/Full_Health.png");
    if (!bossHealthTextures[9]) {
        printf("Failed to load boss full health texture: %s\n", IMG_GetError());
    }

    // Initialize freeze ability as unlocked
    freezeAbilityUnlocked = true;
    freezeCharges = MAX_FREEZE_CHARGES;
    printf("Freeze ability initialized with %d charges\n", freezeCharges);

    // Show initial ability activation messages
    showFreezeMessage = true;
    freezeMessageTime = SDL_GetTicks();

    showFlashMessage = true;
    flashMessageTime = SDL_GetTicks();
    // Start special attack message first
    showSpecialAttackMessage = true;
    specialAttackMessageTime = SDL_GetTicks();

    // Delay the freeze and flash messages to appear one after another
    freezeMessageTime = specialAttackMessageTime + 2000; // 2 sec after special
    flashMessageTime = specialAttackMessageTime + 4000;  // 2 sec after freeze


}

static void spawnBoss(SDL_Renderer* renderer) {
    if (!bossSpawned && !boss) {
        boss = Boss2_Create(renderer, 500, GROUND_LEVEL - 100);
        if (boss) {
            // Make boss2 more challenging as the final boss
            boss->health = 500;
            boss->maxHealth = 500;
            boss->speed = 3;
            boss->invulnerableTimer = 400;
           
        }
        bossSpawned = (boss != NULL);
    }
}

static void spawnBoss1(SDL_Renderer* renderer) {
    if (!boss1Spawned) {
        // Spawn Boss1 in the center of the screen
        boss1 = Boss1_Create(renderer, SCREEN_WIDTH/2, GROUND_LEVEL - 100);
        if (boss1) {
            boss1->health = 300;
            boss1->maxHealth = 300;
            boss1->invulnerableTimer = 500;
            boss1->speed = 3;
        }

        boss1Spawned = (boss1 != NULL);
        printf("Spawned Boss1! Defeat it to face the final boss.\n");
    }
}

static void addScore(int points) {
    scoreboard.score += points;
    if (scoreboard.score > MAX_SCORE) {
        scoreboard.score = MAX_SCORE;
    }
}

void restartLevel2(SDL_Renderer* renderer) {
    // Clean up existing level state
    if (boss) {
        Boss2_Destroy(boss);
        boss = NULL;
    }
    if (boss1) {
        Boss1_Destroy(boss1);
        boss1 = NULL;
    }
    if (boss1_2) {
        Boss1_Destroy(boss1_2);
        boss1_2 = NULL;
    }
    if (boss1_3) {
        Boss1_Destroy(boss1_3);
        boss1_3 = NULL;
    }
    bossSpawned = false;
    boss1Spawned = false;
    bossDefeated = false;

    // Clean up all enemies
    for (int i = 0; i < MAX_ENEMIES; i++) {
        if (level2_enemies[i]) {
            Enemy_Destroy(level2_enemies[i]);
            level2_enemies[i] = NULL;
        }
    }
    enemyCount = 2; // Reset to initial enemy count
    enemyKills = 0;
    lastEnemyKillCount = 0;

    // Reset score
    scoreboard.score = 0;

    // Reset player state
    player->x = 100;
    player->y = GROUND_LEVEL - player->frameHeight;
    player->health = player->maxHealth;
    player->isDying = false;
    player->deathFrame = 0;
    player->velocityY = 0;
    player->isJumping = false;
    player->isAttack = false;
    player->isAttack2 = false;
    player->isGrounded = true;

    // Reset game state
    showBossDefeatedMessage = false;
    showBoss2ComingMessage = false;
    showHealthGainedMessage = false;
    showEnterPrompt = false;
    gShouldRestartLevel = false;
    gIsPaused = false;

    // Reset wave system
    currentWave = 1;
    wave2Complete = false;
    wave3Complete = false;

    // Reset abilities
    staminaCharges = MAX_STAMINA_CHARGES;
    isStaminaActive = false;
    staminaStartTime = 0;
    lastStaminaUseTime = 0;
    canUseStamina = true;

    freezeCharges = MAX_FREEZE_CHARGES;
    isFreezeActive = false;
    freezeStartTime = 0;
    lastFreezeUseTime = 0;
    canUseFreeze = true;
    freezeAbilityUnlocked = false;
    freezeActive = false;

    isSprinting = false;
    canPassThroughEnemies = false;
    sprintStartTime = 0;

    // Reinitialize initial enemies
    level2_enemies[0] = Enemy_Create(renderer,
        enemyIdleImagePaths,
        enemyRunImagePaths,
        enemyAttackPaths,
        enemyDeathPaths,
        100, GROUND_LEVEL, 50, 50, 100
    );

    level2_enemies[1] = Enemy_Create(renderer,
        enemyIdleImagePaths,
        enemyRunImagePaths,
        enemyAttackPaths,
        enemyDeathPaths,
        300, GROUND_LEVEL, 50, 50, 100
    );
}

void updateLevel2(SDL_Renderer* renderer, const Uint8* keystate, Uint32 deltaTime, Camera* camera) {
  


    if (player->health <= 0 && !player->isDying) {
        player->isDying = true;
        player->deathFrame = 0;
        player->lastDeathFrameTime = SDL_GetTicks();
        gameOverStartTime = SDL_GetTicks();  // Start game over timer when death begins
        printf("Player death initiated in Level 2!\n");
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

    // Player and background updates
    int bgDirection = 0;
    if (keystate[SDL_SCANCODE_D]) bgDirection = 1;
    else if (keystate[SDL_SCANCODE_A]) bgDirection = -1;
    L2_updateBackground(bgDirection, deltaTime);

    // Store player's previous position for collision resolution
    float prevX = player->x;
    float prevY = player->y;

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
        } else if (staminaCharges <= 0) {
            printf("Cannot use stamina - no charges remaining!\n");
            isStaminaActive = false;  // Ensure speed boost is deactivated
            canPassThroughEnemies = false;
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
    if (isStaminaActive && staminaCharges > 0) {
        player->speed = player->baseSpeed * STAMINA_MULTIPLIER;  // Triple player speed
    } else {
        isStaminaActive = false;  // Ensure speed boost is deactivated
        player->speed = player->baseSpeed;  // Reset to normal speed
    }

    // Check for sprint activation (Shift + Left/Right)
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
    Player_Update(player, keystate, deltaTime, level2_enemies[0], boss);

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

    // Check collisions with all enemies
    for (int i = 0; i < enemyCount; i++) {
        if (!level2_enemies[i] || !level2_enemies[i]->isAlive) continue;

        // Skip collision check if freeze is active or if sprinting
        if (isFreezeActive || canPassThroughEnemies) continue;

        // Check if player is colliding with enemy
        if (SDL_HasIntersection(&player->hitbox, &level2_enemies[i]->hitbox)) {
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
    
    // Third wave spawning - 2 Boss1s and 3 regular enemies before Boss2


    // Check collisions with all bosses - only prevent horizontal movement
    if (boss && boss->isAlive && !isFreezeActive && !canPassThroughEnemies) {
        if (SDL_HasIntersection(&player->hitbox, &boss->hitbox)) {
            // Only prevent horizontal movement
            player->x = prevX;
            player->hitbox.x = player->x;
        }
    }

    if (boss1 && boss1->isAlive && !isFreezeActive && !canPassThroughEnemies) {
        if (SDL_HasIntersection(&player->hitbox, &boss1->hitbox)) {
            // Only prevent horizontal movement
            player->x = prevX;
            player->hitbox.x = player->x;
        }
    }

    if (boss1_2 && boss1_2->isAlive && !isFreezeActive && !canPassThroughEnemies) {
        if (SDL_HasIntersection(&player->hitbox, &boss1_2->hitbox)) {
            // Only prevent horizontal movement
            player->x = prevX;
            player->hitbox.x = player->x;
        }
    }

    // Enemy updates
    for (int i = 0; i < enemyCount; i++) {
        if (!level2_enemies[i] || !level2_enemies[i]->isAlive) continue;

        // Skip all enemy updates if freeze is active
        if (isFreezeActive) {
            continue;  // Completely skip enemy updates during freeze
        }

        int screenThird = i % 3;
        int thirdStart = screenThird * (SCREEN_WIDTH / 3) + 50;
        int thirdEnd = (screenThird + 1) * (SCREEN_WIDTH / 3) - 50;

        level2_enemies[i]->patrolLeft = thirdStart;
        level2_enemies[i]->patrolRight = thirdEnd - level2_enemies[i]->width;

        bool playerInTerritory = (player->x >= thirdStart && player->x <= thirdEnd);
        float playerDistance = fabs(level2_enemies[i]->x - player->x);

        if (playerInTerritory && playerDistance < ENEMY_CHASE_THRESHOLD) {
            level2_enemies[i]->state = ENEMY_STATE_CHASE;

            if (playerDistance < ENEMY_ATTACK_DISTANCE) {
                level2_enemies[i]->state = ENEMY_STATE_ATTACK;
            }

            if (level2_enemies[i]->x < thirdStart) {
                level2_enemies[i]->x = thirdStart;
                level2_enemies[i]->state = ENEMY_STATE_PATROL;
            }
            else if (level2_enemies[i]->x > thirdEnd - level2_enemies[i]->width) {
                level2_enemies[i]->x = thirdEnd - level2_enemies[i]->width;
                level2_enemies[i]->state = ENEMY_STATE_PATROL;
            }
        }
        else {
            level2_enemies[i]->state = ENEMY_STATE_PATROL;
        }

        Enemy_Update(level2_enemies[i], player, player->x, player->y, deltaTime, 300, 50);

        // Handle both attack types
        if ((player->isAttack || player->isAttack2) && SDL_HasIntersection(&player->staffHitbox, &level2_enemies[i]->hitbox)) {
            int damage = player->isAttack ? 25 : 50; // Attack2 does much more damage (was 35)
#ifdef PLAYER_ATTACK_DAMAGE
            damage = player->isAttack ? player->attackDamage : player->attackDamage * 2.0; // Double damage for attack2
#endif
            // Increase damage if sprinting
            if (isSprinting) {
                damage *= 2; // Double the damage while sprinting
                printf("Sprint attack! Dealt %d damage\n", damage);
            }
            
            // Push enemy further away for attack2
            int knockback = player->isAttack ? 30 : 60; // Double knockback for attack2
            Enemy_TakeDamage(level2_enemies[i], damage, knockback, player->direction == 1);

            if (player->isAttack2) {
                addScore(ATTACK2_BONUS); // Bonus points for attack2
                level2_enemies[i]->hitFlashTimer = 20; // Longer flash for attack2
                printf("FATAL ATTACK2! Dealt %d damage with %d knockback\n", damage, knockback);
            }
        }
    }

    // Count alive enemies
    int aliveEnemies = 0;
    for (int i = 0; i < enemyCount; i++) {
        if (level2_enemies[i] && level2_enemies[i]->isAlive) {
            aliveEnemies++;
        }
    }

    // Spawn Boss1s if no regular enemies are alive
    if (aliveEnemies == 0 && !boss1Spawned) {
        spawnBoss1(renderer);
    }
    
    // Track defeated boss1s and unlock freeze ability
    if (boss1Spawned) {
        int currentDefeatedCount = 0;
        if (boss1 && !boss1->isAlive) currentDefeatedCount++;
        if (boss1_2 && !boss1_2->isAlive) currentDefeatedCount++;
        
        // If we've defeated 1 or more boss1s, unlock the ability
        if (currentDefeatedCount >= 1 && !freezeAbilityUnlocked) {
            freezeAbilityUnlocked = true;
            freezeMessageTime = SDL_GetTicks();
            printf("Freeze ability unlocked! Press F to freeze enemies (8 charges remaining)\n");
        }
        
        defeatedBoss1Count = currentDefeatedCount;
    }
    
    // Handle freeze ability activation
    if (freezeAbilityUnlocked) {
        printf("Freeze ability is unlocked\n");
        printf("Current freeze charges: %d\n", freezeCharges);
        printf("Is freeze active: %d\n", isFreezeActive);
        printf("F key pressed: %d\n", keystate[SDL_SCANCODE_F]);
        
        if (freezeCharges >= 2 && keystate[SDL_SCANCODE_F] && !isFreezeActive) {
            printf("Activating freeze ability\n");
            isFreezeActive = true;
            freezeStartTime = SDL_GetTicks();
            freezeCharges -= 2;
            showFreezeMessage = true;
            printf("Freeze activated! %d charges remaining\n", freezeCharges);
        }
    } else {
        printf("Freeze ability is not yet unlocked\n");
    }
    
    // Check if freeze duration has ended
    if (isFreezeActive) {
        Uint32 currentTime = SDL_GetTicks();
        if (currentTime - freezeStartTime >= FREEZE_DURATION) {
            isFreezeActive = false;
            printf("Freeze effect ended\n");
        }
    }
    
    // If all Boss1s are defeated and we're not already waiting for Boss2
    if (aliveEnemies == 0 &&
        !waitingForBoss2Spawn &&
        !bossSpawned &&
        !boss &&
        (!boss1 || !boss1->isAlive) &&
        (!boss1_2 || !boss1_2->isAlive)) {
        printf("All regular enemies and Boss1s are defeated! Spawning final boss...\n");
        lastBoss1DefeatedTime = SDL_GetTicks();
        waitingForBoss2Spawn = true;

        // Restore player's health to full
        if (player) {
            int maxHealth = player->maxHealth;  // Store the max health
            player->health = maxHealth;         // Set current health to max
            printf("Player's health restored to full! Current health: %d/%d\n", player->health, player->maxHealth);

            // Show health gained message
            showHealthGainedMessage = true;
            healthGainedMessageTime = SDL_GetTicks();
        }
    }

    // Check if it's time to spawn Boss2 after the delay
    if (waitingForBoss2Spawn && !bossSpawned && !boss) {
        Uint32 currentTime = SDL_GetTicks();
        if (currentTime - lastBoss1DefeatedTime >= BOSS2_SPAWN_DELAY) {
            // Double-check that all boss1s are defeated before spawning boss2
            bool allBoss1sDefeated =
                (!boss1 || !boss1->isAlive) &&
                (!boss1_2 || !boss1_2->isAlive);

            if (allBoss1sDefeated) {
                printf("Spawning final boss (Boss2)...\n");
                spawnBoss(renderer);  // Call the function to spawn Boss2
                waitingForBoss2Spawn = false;
            }
            else {
                printf("Not all Boss1s are defeated yet. Waiting...\n");
            }
        }
    }

    // Clean up dead enemies and update score
    for (int i = 0; i < enemyCount; i++) {
        if (level2_enemies[i] && !level2_enemies[i]->isAlive) {
            addScore(100);  // Add points for defeating an enemy
            Enemy_Destroy(level2_enemies[i]);
            level2_enemies[i] = NULL;
            aliveEnemies--;
            
            // Award 2 stamina bars if not full
            if (staminaCharges < MAX_STAMINA_CHARGES) {
                staminaCharges += 2;
                if (staminaCharges > MAX_STAMINA_CHARGES) {
                    staminaCharges = MAX_STAMINA_CHARGES;
                }
                printf("Awarded 2 stamina bars! Current stamina: %d/%d\n", staminaCharges, MAX_STAMINA_CHARGES);
            }
        }
    }

    // Check if wave 2 is complete
    if (currentWave == 2 && aliveEnemies == 0 && !wave2Complete) {
        wave2Complete = true;
        currentWave = 3;
        printf("Wave 2 complete, starting Wave 3\n");
        
        // Spawn new enemies for wave 3
        enemyCount = 2;  // Reduced to 2 enemies for wave 3
        for (int i = 0; i < enemyCount; i++) {
            if (!level2_enemies[i]) {
                level2_enemies[i] = Enemy_Create(renderer,
                    enemyIdleImagePaths,
                    enemyRunImagePaths,
                    enemyAttackPaths,
                    enemyDeathPaths,
                    100 + (i * 300),  // Spread enemies across the screen
                    GROUND_LEVEL,
                    50, 50, 100
                );
                if (!level2_enemies[i]) {
                    printf("Failed to create enemy %d for wave 3\n", i);
                }
            }
        }
        
        // Reset boss1 flags to allow spawning
        boss1Spawned = false;
        boss1 = NULL;  // Clear any existing boss1
        boss1_2 = NULL;  // Clear any existing boss1_2
        
        // Spawn first Boss1
        boss1 = Boss1_Create(renderer, SCREEN_WIDTH/2, GROUND_LEVEL - 100);
        if (boss1) {
            boss1->health = 300;
            boss1->maxHealth = 300;
            boss1->invulnerableTimer = 500;
            boss1->speed = 3;
            boss1Spawned = true;
            printf("Spawned first Boss1! Defeat both bosses to face the final boss.\n");
        } else {
            printf("Failed to spawn first Boss1!\n");
        }
        
        // Spawn second Boss1 on the right side
        boss1_2 = Boss1_Create(renderer, SCREEN_WIDTH - 200, GROUND_LEVEL - 100);
        if (boss1_2) {
            boss1_2->health = 300;
            boss1_2->maxHealth = 300;
            boss1_2->invulnerableTimer = 500;
            boss1_2->speed = 3;
            printf("Spawned second Boss1! Defeat both bosses to face the final boss.\n");
        } else {
            printf("Failed to spawn second Boss1!\n");
        }
    }
    // Check if wave 3 is complete
    else if (currentWave == 3 && aliveEnemies == 0 && !wave3Complete) {
        // Check if both Boss1s are defeated
        if ((!boss1 || !boss1->isAlive) && (!boss1_2 || !boss1_2->isAlive)) {
            wave3Complete = true;
            waitingForBoss2Spawn = true;
           // boss2SpawnDelay = 3000;  // 3 seconds delay
            showBoss2ComingMessage = true;
            // Restore player health before final boss
            player->health = player->maxHealth;
            showHealthGainedMessage = true;
           // healthMessageTimer = 3000;  // Show for 3 seconds
            printf("Wave 3 complete, preparing for final boss\n");
        }
    }
    // Check if wave 1 is complete and transition to wave 2
    else if (currentWave == 1 && aliveEnemies == 0 && !wave2Complete) {
        currentWave = 2;
        printf("Wave 1 complete, starting Wave 2\n");
        
        // Spawn new enemies for wave 2
        enemyCount = 4;  // Increase number of enemies for wave 2
        for (int i = 0; i < enemyCount; i++) {
            if (!level2_enemies[i]) {
                level2_enemies[i] = Enemy_Create(renderer,
                    enemyIdleImagePaths,
                    enemyRunImagePaths,
                    enemyAttackPaths,
                    enemyDeathPaths,
                    100 + (i * 200),  // Spread enemies across the screen
                    GROUND_LEVEL,
                    50, 50, 100
                );
                if (!level2_enemies[i]) {
                    printf("Failed to create enemy %d for wave 2\n", i);
                }
            }
        }
    }

    // Check if player has defeated 2 more enemies since last health reward
    if (enemyKills >= lastEnemyKillCount + 2) {
        // Add 2 health bars to player
        if (player) {
            int currentHealth = player->health;
            int maxHealth = player->maxHealth;
            
            currentHealth += 2;  // Add 2 health points
            if (currentHealth > maxHealth) {
                currentHealth = maxHealth;
            }
            
            player->health = currentHealth;  // Update the health
            printf("Player gained 2 health bars! Current health: %d/%d\n", player->health, player->maxHealth);
            lastEnemyKillCount = enemyKills;
            
            // Show health gained message
            showHealthGainedMessage = true;
            healthGainedMessageTime = SDL_GetTicks();
        }
    }

    // Boss update
    if (boss && boss->isAlive && !isFreezeActive) {
        Boss2_Update(boss, player, player->x, player->y, deltaTime);

        // Handle player attacks on boss
        if ((player->isAttack || player->isAttack2) && SDL_HasIntersection(&player->staffHitbox, &boss->hitbox)) {
            int damage = player->isAttack ? 25 : 50;
            if (isSprinting) {
                damage *= 2;
            }
            int knockback = player->isAttack ? 30 : 60;
            Boss2_TakeDamage(boss, damage, knockback, player->direction == 1);

            if (player->isAttack2) {
                addScore(ATTACK2_BONUS);
                boss->hitFlashTimer = 20;
            }
        }

        // Boss attacks player
        if (boss->isAttacking && SDL_HasIntersection(&boss->weaponHitbox, &player->hitbox)) {
            Player_TakeDamage(player, 5);
        }

        // Check if boss was defeated
        if (!boss->isAlive) {
            addScore(1000);  // Add points for defeating boss
            Boss2_Destroy(boss);
            boss = NULL;
            bossDefeated = true;
            messageStartTime = SDL_GetTicks();
            
            // Refill freeze charges if not already full
            if (freezeCharges < MAX_FREEZE_CHARGES) {
                freezeCharges = MAX_FREEZE_CHARGES;
                printf("Freeze charges fully restored! %d charges available\n", freezeCharges);
            }
        }
    }

    // Boss1 update
    if (boss1 && boss1->isAlive) {
        // Skip boss1 update if freeze is active
        if (!isFreezeActive) {
        Boss1_Update(boss1, player, player->x, player->y, deltaTime);
        }

        // Handle both attack types against boss1 with reduced damage
        if ((player->isAttack || player->isAttack2) && SDL_HasIntersection(&player->staffHitbox, &boss1->hitbox)) {
            int damage = player->isAttack ? 15 : 35; // Attack2 does much more damage (was 25)
#ifdef PLAYER_ATTACK_DAMAGE
            damage = player->isAttack ? player->attackDamage * 0.6 : player->attackDamage * 1.4; // Increased multiplier for attack2
#endif
            // Increase damage if sprinting
            if (isSprinting) {
                damage *= 2; // Double the damage while sprinting
                printf("Sprint attack on boss1! Dealt %d damage\n", damage);
            }
            
            // Push boss1 further away for attack2
            int knockback = player->isAttack ? 20 : 40; // Double knockback for attack2
            Boss1_TakeDamage(boss1, damage, knockback, player->direction == 1);

            if (player->isAttack2) {
                addScore(ATTACK2_BONUS); // Bonus points for attack2
                boss1->hitFlashTimer = 25; // More pronounced flash for attack2
                printf("FATAL ATTACK2 on boss1! Dealt %d damage with %d knockback\n", damage, knockback);
            }
        }

        // Boss1 hurts player on collision
        if (SDL_HasIntersection(&player->hitbox, &boss1->hitbox)) {
            Player_TakeDamage(player, 2); // Boss1 deals 2 damage to player
        }

        // Check if boss1 was defeated
        if (!boss1->isAlive) {
            addScore(1000);  // Add points for defeating boss1
            Boss1_Destroy(boss1);
            boss1 = NULL;
            defeatedBoss1Count++;
            messageStartTime = SDL_GetTicks();
            
            // Refill freeze charges if not already full
            if (freezeCharges < MAX_FREEZE_CHARGES) {
                freezeCharges = MAX_FREEZE_CHARGES;
                printf("Freeze charges fully restored! %d charges available\n", freezeCharges);
            }
        }
    }

    // Second Boss1 update
    if (boss1_2 && boss1_2->isAlive) {
        // Skip boss1_2 update if freeze is active
        if (!isFreezeActive) {
        Boss1_Update(boss1_2, player, player->x, player->y, deltaTime);
        }

        // Handle both attack types against second boss1 with reduced damage
        if ((player->isAttack || player->isAttack2) && SDL_HasIntersection(&player->staffHitbox, &boss1_2->hitbox)) {
            int damage = player->isAttack ? 15 : 35; // Attack2 does much more damage (was 25)
#ifdef PLAYER_ATTACK_DAMAGE
            damage = player->isAttack ? player->attackDamage * 0.6 : player->attackDamage * 1.4; // Increased multiplier for attack2
#endif
            // Increase damage if sprinting
            if (isSprinting) {
                damage *= 2; // Double the damage while sprinting
                printf("Sprint attack on boss1_2! Dealt %d damage\n", damage);
            }
            
            // Push boss1_2 further away for attack2
            int knockback = player->isAttack ? 20 : 40; // Double knockback for attack2
            Boss1_TakeDamage(boss1_2, damage, knockback, player->direction == 1);

            if (player->isAttack2) {
                addScore(ATTACK2_BONUS); // Bonus points for attack2
                boss1_2->hitFlashTimer = 25; // More pronounced flash for attack2
                printf("FATAL ATTACK2 on boss1_2! Dealt %d damage with %d knockback\n", damage, knockback);
            }
        }

        // Second Boss1 hurts player on collision
        if (SDL_HasIntersection(&player->hitbox, &boss1_2->hitbox)) {
            Player_TakeDamage(player, 2); // Boss1 deals 2 damage to player
        }

        // Check if boss1_2 was defeated
        if (!boss1_2->isAlive) {
            addScore(1000);  // Add points for defeating boss1_2
            Boss1_Destroy(boss1_2);
            boss1_2 = NULL;
            defeatedBoss1Count++;
            messageStartTime = SDL_GetTicks();
            
            // Refill freeze charges if not already full
            if (freezeCharges < MAX_FREEZE_CHARGES) {
                freezeCharges = MAX_FREEZE_CHARGES;
                printf("Freeze charges fully restored! %d charges available\n", freezeCharges);
            }
        }
    }
}

void renderLevel2(SDL_Renderer* renderer, Camera* camera) {
    if (!renderer || !camera) return;

    L2_renderBackground(renderer);

    // Convert score to text
    char scoreText[20];
    snprintf(scoreText, sizeof(scoreText), "shards won:%d", scoreboard.score);

    // Create texture from text
    SDL_Surface* textSurface = TTF_RenderText_Solid(scoreFont, scoreText, whiteColor);
    if (!textSurface) {
        printf("Failed to create text surface: %s\n", TTF_GetError());
    }
    else {
        SDL_Texture* scoreTextTexture = SDL_CreateTextureFromSurface(renderer, textSurface);
        SDL_FreeSurface(textSurface);

        if (scoreTextTexture) {
            // Define where to render the score text
            SDL_Rect scorePosition = { SCORE_BAR_X + 50, SCORE_BAR_Y + 25, 100, 30 };
            SDL_RenderCopy(renderer, scoreTextTexture, NULL, &scorePosition);
            SDL_DestroyTexture(scoreTextTexture);
        }
    }

    // Render stamina bar
    if (staminaBarBackgroundTexture && staminaBarTexture) {
        // Render background
        SDL_Rect staminaBackgroundRect = {
            STAMINA_BAR_X,
            STAMINA_BAR_Y,
            STAMINA_BAR_WIDTH,
            STAMINA_BAR_HEIGHT
        };
        SDL_RenderCopy(renderer, staminaBarBackgroundTexture, NULL, &staminaBackgroundRect);

        // Render current stamina based on charges
        if (staminaCharges > 0) {
            SDL_Rect staminaRect = {
                STAMINA_BAR_X,
                STAMINA_BAR_Y,
                (STAMINA_BAR_WIDTH * staminaCharges) / MAX_STAMINA_CHARGES,
                STAMINA_BAR_HEIGHT
            };
            SDL_RenderCopy(renderer, staminaBarTexture, NULL, &staminaRect);
        }
    }

    // Render time freeze bar
    if (freezeBarBackgroundTexture && freezeBarTexture) {
        // Render background
        SDL_Rect freezeBackgroundRect = {
            FREEZE_BAR_X,
            FREEZE_BAR_Y,
            FREEZE_BAR_WIDTH,
            FREEZE_BAR_HEIGHT
        };
        SDL_RenderCopy(renderer, freezeBarBackgroundTexture, NULL, &freezeBackgroundRect);

        // Render current freeze charges
        if (freezeCharges > 0) {
            SDL_Rect freezeRect = {
                FREEZE_BAR_X,
                FREEZE_BAR_Y,
                (FREEZE_BAR_WIDTH * freezeCharges) / MAX_FREEZE_CHARGES,
                FREEZE_BAR_HEIGHT
            };
            SDL_RenderCopy(renderer, freezeBarTexture, NULL, &freezeRect);
        }
    }

    // Render boss defeated message if active
    if (showBossDefeatedMessage) {
        SDL_Surface* messageSurface = TTF_RenderText_Blended(messageFont, "2nd SHARD COLLECTED", goldColor);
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

        // Show Enter prompt
        SDL_Surface* promptSurface = TTF_RenderText_Blended(scoreFont, "Press ENTER to continue", whiteColor);
        if (promptSurface) {
            SDL_Texture* promptTexture = SDL_CreateTextureFromSurface(renderer, promptSurface);
            if (promptTexture) {
                SDL_Rect promptRect = {
                    (SCREEN_WIDTH - promptSurface->w) / 2,
                    (SCREEN_HEIGHT - promptSurface->h) / 2 + 50,  // Position below the main message
                    promptSurface->w,
                    promptSurface->h
                };
                SDL_RenderCopy(renderer, promptTexture, NULL, &promptRect);
                SDL_DestroyTexture(promptTexture);
            }
            SDL_FreeSurface(promptSurface);
        }
    }

    Uint32 now = SDL_GetTicks();

    if (showSpecialAttackMessage && now - specialAttackMessageTime <= 2000) {
        SDL_Surface* textSurface = TTF_RenderText_Blended(messageFont, "SPECIAL ATTACK UNLOCKED", whiteColor);
        if (textSurface) {
            SDL_Texture* textTexture = SDL_CreateTextureFromSurface(renderer, textSurface);
            SDL_Rect rect = {
                (SCREEN_WIDTH - textSurface->w) / 2,
                (SCREEN_HEIGHT - textSurface->h) / 2 - 60,
                textSurface->w,
                textSurface->h
            };
            SDL_RenderCopy(renderer, textTexture, NULL, &rect);
            SDL_FreeSurface(textSurface);
            SDL_DestroyTexture(textTexture);
        }
    }
    else {
        showSpecialAttackMessage = false;
    }

    if (now >= freezeMessageTime && now - freezeMessageTime <= 2000) {
        SDL_Surface* textSurface = TTF_RenderText_Blended(messageFont, "FREEZE ABILITY ACTIVATED", whiteColor);
        if (textSurface) {
            SDL_Texture* textTexture = SDL_CreateTextureFromSurface(renderer, textSurface);
            SDL_Rect rect = {
                (SCREEN_WIDTH - textSurface->w) / 2,
                (SCREEN_HEIGHT - textSurface->h) / 2 - 30,
                textSurface->w,
                textSurface->h
            };
            SDL_RenderCopy(renderer, textTexture, NULL, &rect);
            SDL_FreeSurface(textSurface);
            SDL_DestroyTexture(textTexture);
        }
    }

    if (now >= flashMessageTime && now - flashMessageTime <= 2000) {
        SDL_Surface* textSurface = TTF_RenderText_Blended(messageFont, "FLASH ABILITY ACTIVATED", whiteColor);
        if (textSurface) {
            SDL_Texture* textTexture = SDL_CreateTextureFromSurface(renderer, textSurface);
            SDL_Rect rect = {
                (SCREEN_WIDTH - textSurface->w) / 2,
                (SCREEN_HEIGHT - textSurface->h) / 2 + 10,
                textSurface->w,
                textSurface->h
            };
            SDL_RenderCopy(renderer, textTexture, NULL, &rect);
            SDL_FreeSurface(textSurface);
            SDL_DestroyTexture(textTexture);
        }
    }


    // Render player or death animation
    if (player) {
        if (player->isDying) {
            // Render death animation with fade effect
            SDL_Rect srcRect = {
                player->deathFrame * player->frameWidth,
                0,
                player->frameWidth,
                player->frameHeight
            };
            SDL_Rect dstRect = {
                player->x - camera->x,
                player->y,
                player->frameWidth,
                player->frameHeight
            };
            
            // Calculate fade effect based on death frame progress
            float fadeProgress = (float)player->deathFrame / player->numDeathFrames;
            Uint8 alpha = (Uint8)(255 * (1.0f - fadeProgress * 0.5f)); // Fade to 50% opacity
            
            SDL_SetTextureAlphaMod(player->deathTexture, alpha);
            SDL_RenderCopy(renderer, player->deathTexture, &srcRect, &dstRect);
            SDL_SetTextureAlphaMod(player->deathTexture, 255); // Reset alpha
            
            // Render "GAME OVER" text with fade effect
            TTF_Font* font = TTF_OpenFont("./static/Orbitron-Bold.ttf", 48);
            if (font) {
                SDL_Surface* gameOverSurface = TTF_RenderText_Blended(font, "GAME OVER", redColor);
                if (gameOverSurface) {
                    SDL_Texture* gameOverTexture = SDL_CreateTextureFromSurface(renderer, gameOverSurface);
                    if (gameOverTexture) {
                        SDL_Rect gameOverRect = {
                            (SCREEN_WIDTH - gameOverSurface->w) / 2,
                            (SCREEN_HEIGHT - gameOverSurface->h) / 2 - 100,
                            gameOverSurface->w,
                            gameOverSurface->h
                        };
                        SDL_RenderCopy(renderer, gameOverTexture, NULL, &gameOverRect);
                        SDL_DestroyTexture(gameOverTexture);
                    }
                    SDL_FreeSurface(gameOverSurface);
                }
                TTF_CloseFont(font);
            }
        } else {
            Player_RenderHealthBar(player, renderer);
            Player_Render(player, renderer, camera, level2_enemies[0], boss);
        }
    }

    for (int i = 0; i < enemyCount; i++) {
        if (level2_enemies[i]) {
            Enemy_Render(level2_enemies[i], renderer, camera);
        }
    }

    if (boss1 && boss1->isAlive) {
        Boss1_Render(boss1, renderer, camera);
    }

    // Render boss1_2
    if (boss1_2 && boss1_2->isAlive) {
        Boss1_Render(boss1_2, renderer, camera);
    }

    if (bossSpawned && boss) {
        Boss2_Render(boss, renderer, camera);
        
        // Render boss health bar
        if (boss->isAlive) {
            SDL_Rect healthBarRect = {
                BOSS_HEALTH_BAR_X,
                BOSS_HEALTH_BAR_Y,
                BOSS_HEALTH_BAR_WIDTH,
                BOSS_HEALTH_BAR_HEIGHT
            };

            // Calculate which health texture to use based on boss health percentage
            int healthPercentage = (boss->health * 100) / boss->maxHealth;
            int textureIndex;
            
            if (healthPercentage == 100) {
                textureIndex = 9; // Full health
            } else {
                textureIndex = (healthPercentage * 8) / 100; // Map to 0-8 range
                if (textureIndex > 8) textureIndex = 8;
            }

            if (bossHealthTextures[textureIndex]) {
                SDL_RenderCopy(renderer, bossHealthTextures[textureIndex], NULL, &healthBarRect);
            }
        }
    }

  
  

    // Render sprint effect
    if (isSprinting) {
        // Draw a speed trail effect behind the player
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        
        // Draw multiple trail segments for a more dramatic effect
        for (int i = 0; i < 3; i++) {
            // Fade out the trail (reduce alpha for each segment)
            int alpha = 128 - (i * 30);
            if (alpha < 0) alpha = 0;
            
            // Change color based on direction (blue for right, red for left)
            if (player->direction == 1) {  // Moving right
                SDL_SetRenderDrawColor(renderer, 0, 0, 255, alpha);  // Blue
            } else {  // Moving left
                SDL_SetRenderDrawColor(renderer, 255, 0, 0, alpha);  // Red
            }
            
            // Draw a trail segment
            SDL_Rect trailRect;
            if (player->direction == 1) {  // Moving right
                trailRect = (SDL_Rect){
                    player->hitbox.x - (20 + i * 10),
                    player->hitbox.y,
                    20,
                    player->hitbox.h
                };
            } else {  // Moving left
                trailRect = (SDL_Rect){
                    player->hitbox.x + player->hitbox.w + (i * 10),
                    player->hitbox.y,
                    20,
                    player->hitbox.h
                };
            }
            SDL_RenderFillRect(renderer, &trailRect);
        }
        
        // Reset blend mode
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    }

    // Render ability messages
    if (showFreezeMessage) {
        Uint32 currentTime = SDL_GetTicks();
        if (currentTime - freezeMessageTime < ABILITY_MESSAGE_DURATION) {
            SDL_Surface* freezeSurface = TTF_RenderText_Blended(messageFont, "FREEZE ABILITY ACTIVATED", goldColor);
            if (freezeSurface) {
                SDL_Texture* freezeTexture = SDL_CreateTextureFromSurface(renderer, freezeSurface);
                if (freezeTexture) {
                    SDL_Rect rect = {
                        (SCREEN_WIDTH - freezeSurface->w) / 2,
                        SCREEN_HEIGHT / 2 - 50,
                        freezeSurface->w,
                        freezeSurface->h
                    };
                    SDL_RenderCopy(renderer, freezeTexture, NULL, &rect);
                    SDL_DestroyTexture(freezeTexture);
                }
                SDL_FreeSurface(freezeSurface);
            }
        } else {
            showFreezeMessage = false;
        }
    }

    if (showFlashMessage) {
        Uint32 currentTime = SDL_GetTicks();
        if (currentTime - flashMessageTime < ABILITY_MESSAGE_DURATION) {
            SDL_Surface* flashSurface = TTF_RenderText_Blended(messageFont, "FLASH ABILITY ACTIVATED", goldColor);
            if (flashSurface) {
                SDL_Texture* flashTexture = SDL_CreateTextureFromSurface(renderer, flashSurface);
                if (flashTexture) {
                    SDL_Rect rect = {
                        (SCREEN_WIDTH - flashSurface->w) / 2,
                        SCREEN_HEIGHT / 2,
                        flashSurface->w,
                        flashSurface->h
                    };
                    SDL_RenderCopy(renderer, flashTexture, NULL, &rect);
                    SDL_DestroyTexture(flashTexture);
                }
                SDL_FreeSurface(flashSurface);
            }
        } else {
            showFlashMessage = false;
        }
    }
}

int isLevel2Complete() {
    // Check for death state first
    if (player && player->isDying && player->deathFrame >= player->numDeathFrames) {
        Uint32 currentTime = SDL_GetTicks();
        if (currentTime - gameOverStartTime >= GAME_OVER_DURATION) {
            return 0; // Don't trigger menu transition, just show pause menu
        }
    }
    
    // Check for level completion
    if (player && player->health == -1000) {
        return 2; // Return 2 to signal level completion
    }
    
    // Check if all enemies and bosses are defeated
    bool allEnemiesDefeated = true;
    for (int i = 0; i < enemyCount; i++) {
        if (level2_enemies[i] && level2_enemies[i]->isAlive) {
            allEnemiesDefeated = false;
            break;
        }
    }

    bool allBossesDefeated = true;
    if (boss && boss->isAlive) allBossesDefeated = false;
    if (boss1 && boss1->isAlive) allBossesDefeated = false;
    if (boss1_2 && boss1_2->isAlive) allBossesDefeated = false;

    // If everything is defeated, show the message and enter prompt
    if (bossSpawned && !boss && allEnemiesDefeated && allBossesDefeated) {

        if (!showBossDefeatedMessage) {
            showBossDefeatedMessage = true;
            messageStartTime = SDL_GetTicks();
            printf("All enemies and bosses defeated! Level complete!\n");
        }
        
        // Show enter prompt after message duration
        if (showBossDefeatedMessage && (SDL_GetTicks() - messageStartTime) > MESSAGE_DURATION) {
            showBossDefeatedMessage = false;
            showEnterPrompt = true;
            printf("Enter prompt should now be visible\n");
        }
    }
    
    // Return true if everything is defeated and we're showing the enter prompt
    return (showEnterPrompt && allEnemiesDefeated && allBossesDefeated) ? 2 : 0;
}

void destroyLevel2() {
    for (int i = 0; i < enemyCount; i++) {
        if (level2_enemies[i]) {
            Enemy_Destroy(level2_enemies[i]);
            level2_enemies[i] = NULL;
        }
    }

    if (boss) {
        Boss2_Destroy(boss);
        boss = NULL;
    }

    if (boss1) {
        Boss1_Destroy(boss1);
        boss1 = NULL;
    }

    if (boss1_2) {
        Boss1_Destroy(boss1_2);
        boss1_2 = NULL;
    }

    if (player) {
        Player_Destroy(player);
        player = NULL;
    }

    if (scoreFont) {
        TTF_CloseFont(scoreFont);
        scoreFont = NULL;
    }

    if (messageFont) {
        TTF_CloseFont(messageFont);
        messageFont = NULL;
    }

    if (staminaBarTexture) {
        SDL_DestroyTexture(staminaBarTexture);
        staminaBarTexture = NULL;
    }

    if (staminaBarBackgroundTexture) {
        SDL_DestroyTexture(staminaBarBackgroundTexture);
        staminaBarBackgroundTexture = NULL;
    }

    L2_cleanupBackground();
    TTF_Quit();

    // Clean up boss health bar textures
    for (int i = 0; i < 10; i++) {
        if (bossHealthTextures[i]) {
            SDL_DestroyTexture(bossHealthTextures[i]);
            bossHealthTextures[i] = NULL;
        }
    }
}
