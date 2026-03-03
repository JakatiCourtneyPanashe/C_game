/* Created By COURTNEY JAKATI | 25/03/2025 09:00
 * Level1 implementation - Core game logic and rendering
 */
#include "level1.h"
#include "boss1.h"
#include "player.h"
#include "enemy.h"
#include "background.h"
#include "pause.h"  // Add pause.h include
#include "sounds.h"  // Add sounds.h include
#include <SDL.h>
#include <stdbool.h>
#include <stdio.h>
#include <SDL_ttf.h>
#include <SDL_mixer.h>

 /* Created By SHIWA GUSPER | 25/03/2025 09:30
  * Game constants and configuration
  */
static TTF_Font* scoreFont = NULL;
static TTF_Font* messageFont = NULL;
static SDL_Color whiteColor = { 255, 255, 255, 255 }; // White text color
static SDL_Color goldColor = { 255, 215, 0, 255 };    // Gold color for special message

// Boss health bar textures
static SDL_Texture* bossHealthTextures[10] = { NULL };
static const int BOSS_HEALTH_BAR_WIDTH = 300;
static const int BOSS_HEALTH_BAR_HEIGHT = 100;
static const int BOSS_HEALTH_BAR_X = SCREEN_WIDTH - 300 - 10; // Centered on screen
static const int BOSS_HEALTH_BAR_Y = 17;  // Near top of screen

#define MAX_ENEMIES 10
#define MAX_DISTANCE_BETWEEN_ENEMIES 100  // Minimum distance to prevent overlapping
#define ENEMY_CHASE_THRESHOLD 50          // Distance to start chasing player
#define ENEMY_ATTACK_DISTANCE 30          // Distance to start attacking player
#define ENEMY_SPEED 2                     // Base movement speed

/* Created By COURTNEY JAKATI | 25/03/2025 10:00
 * UI and scoring constants
 */
#define SCORE_BAR_WIDTH 200
#define SCORE_BAR_HEIGHT 100
#define SCORE_BAR_X 20
#define SCORE_BAR_Y 58
#define MAX_SCORE 100  // Adjust based on your needs
#define ENEMY_POINTS 2
#define BOSS_POINTS 5

 /* Created By SHIWA GUSPER | 25/03/2025 10:30
  * Message display variables
  */
static Uint32 messageStartTime = 0;
static const Uint32 MESSAGE_DURATION = 3000; // 3 seconds
static bool showBossDefeatedMessage = false;
bool showEnterPrompt = false;
static Uint32 gameOverStartTime = 0;  // Timer for game over state
static const Uint32 GAME_OVER_DURATION = 2000;  // 2 seconds for game over message

/* Created By COURTNEY JAKATI | 25/03/2025 11:00
 * Game state variables
 */
static int enemyCount = 1;
static bool bossSpawned = false;
Enemy* level1_enemies[MAX_ENEMIES];  // Definition of level 1 enemies array
static Player* player;
static Boss1* boss;
static Scoreboard scoreboard;

/* Created By SHIWA GUSPER | 25/03/2025 11:30
 * Initialize level resources
 * Sets up background, player, enemies and UI elements
 */
void initLevel(SDL_Renderer* renderer,
    const char* idlePath, const char* runPath,
    const char* jumpPath, const char* attackPath,const char* attack2Path,
    int frameW, int frameH, int frames, Uint32 delay) {
    // Reset Level 1 game state
    bossSpawned = false;
    showBossDefeatedMessage = false;
    showEnterPrompt = false;
    gameOverStartTime = 0;
    messageStartTime = 0;
    enemyCount = 1;

    if (!renderer) return;

    enemyCount = 1;
    initBackground(renderer);

    player = Player_Create(renderer,
        idlePath,
        runPath,
        jumpPath,
        attackPath,
        attack2Path,
        "./Sprites/Death.png",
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

    level1_enemies[0] = Enemy_Create(renderer,
        enemyIdleImagePaths,
        enemyRunImagePaths,
        enemyAttackPaths,
        enemyDeathPaths,
        100, GROUND_LEVEL, 50, 50,100
    );

    if (!level1_enemies[0]) {
        printf("Failed to create enemy!\n");
    }

    scoreboard.scoreTexture = IMG_LoadTexture(renderer, "./scoring_board/scoreboard.png");
    if (!scoreboard.scoreTexture) {
        printf("Failed to load score texture: %s\n", IMG_GetError());
    }

    scoreboard.scoreRect = (SDL_Rect){ SCORE_BAR_X, SCORE_BAR_Y, SCORE_BAR_WIDTH, SCORE_BAR_HEIGHT };
    scoreboard.score = 0;

    if (TTF_Init() == -1) {
        printf("Failed to initialize SDL_ttf: %s\n", TTF_GetError());
        return;
    }

    scoreFont = TTF_OpenFont("./static/Orbitron-Bold.ttf", 12); // Adjust the font path and size
    if (!scoreFont) {
        printf("Failed to load font: %s\n", TTF_GetError());
    }

    // Larger font for the boss defeated message
    messageFont = TTF_OpenFont("./static/Orbitron-Bold.ttf", 24);
    if (!messageFont) {
        printf("Failed to load message font: %s\n", TTF_GetError());
        // Fall back to score font if message font fails
        messageFont = scoreFont;
    }

    // Initialize boss health bar textures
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
    player->canUseAttack2 = false;

}

/* Created By COURTNEY JAKATI | 25/03/2025 12:00
 * Spawn boss when conditions are met
 */
static void spawnBoss(SDL_Renderer* renderer) {
    if (!bossSpawned && !boss) {
        boss = Boss1_Create(renderer, 500, GROUND_LEVEL - 100);
        bossSpawned = (boss != NULL);
    }
}

/* Created By SHIWA GUSPER | 25/03/2025 12:30
 * Add score to scoreboard
 */
static void addScore(int points) {
    scoreboard.score += points;
}

/* Created By COURTNEY JAKATI | 25/03/2025 13:00
 * Update game state
 * Handles player input, enemy AI, boss logic and scoring
 */
static void restartLevel(SDL_Renderer* renderer) {
    destroyLevel();
    initLevel(renderer,
        "./Sprites/Idle.png",
        "./Sprites/Run.png",
        "./Sprites/Jump.png",
        "./Sprites/Attack1.png",
        "./Sprites/Attack2.png",
        250, 500, 2, 100);
}

void updateLevel(SDL_Renderer* renderer, const Uint8* keystate, Uint32 deltaTime, int playerX, int playerY) {
    if (gShouldRestartLevel) {
        restartLevel(renderer);
        return;
    }

    if (!player || !renderer) return;

    // Check for death state
    if (player->health <= 0 && !player->isDying) {
        player->isDying = true;
        player->deathFrame = 0;
        player->lastDeathFrameTime = SDL_GetTicks();
        gameOverStartTime = SDL_GetTicks();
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

    // Screen dimensions
    const int SCREEN_HALF = SCREEN_WIDTH / 2;
    const int ENEMY_TERRITORY_PADDING = 50; // Padding from screen edges

    // Player and background updates
    int bgDirection = 0;
    if (keystate[SDL_SCANCODE_D]) bgDirection = 1;
    else if (keystate[SDL_SCANCODE_A]) bgDirection = -1;
    updateBackground(bgDirection);
    Player_Update(player, keystate, deltaTime, NULL, boss);

    // Enemy updates with strict territory boundaries
    for (int i = 0; i < enemyCount; i++) {
        if (!level1_enemies[i] || !level1_enemies[i]->isAlive) continue;

        // Determine which half of the screen this enemy belongs to
        int screenHalf = (i % 2 == 0) ? 0 : 1; // Even index: left half, odd: right half
        int halfStart = screenHalf * SCREEN_HALF + ENEMY_TERRITORY_PADDING;
        int halfEnd = (screenHalf + 1) * SCREEN_HALF - ENEMY_TERRITORY_PADDING;

        // Update patrol bounds to their screen half with padding
        level1_enemies[i]->patrolLeft = halfStart;
        level1_enemies[i]->patrolRight = halfEnd - level1_enemies[i]->width; // Account for enemy width

        // Check if player is in this enemy's territory
        bool playerInTerritory = (player->x >= halfStart && player->x <= halfEnd);
        float playerDistance = fabs(level1_enemies[i]->x - player->x);

        // Prevent enemy from moving too far left and pushing the player
        if (level1_enemies[i]->x < halfStart) {
            level1_enemies[i]->x = halfStart;
        }

        // State decision with territory awareness
        if (playerInTerritory && playerDistance < ENEMY_CHASE_THRESHOLD) {
            level1_enemies[i]->state = ENEMY_STATE_CHASE;

            // Attack condition when in range
            if (playerDistance < ENEMY_ATTACK_DISTANCE) {
                // Recalculate the enemy's direction dynamically based on the player's position
                level1_enemies[i]->direction = (playerX > level1_enemies[i]->x) ? 1 : -1;

                // Now set the state to attack
                level1_enemies[i]->state = ENEMY_STATE_ATTACK;
            }


            // Prevent chasing beyond territory boundaries
            if (level1_enemies[i]->x < halfStart) {
                level1_enemies[i]->x = halfStart;
                level1_enemies[i]->state = ENEMY_STATE_PATROL;
            }
            else if (level1_enemies[i]->x > halfEnd - level1_enemies[i]->width) {
                level1_enemies[i]->x = halfEnd - level1_enemies[i]->width;
                level1_enemies[i]->state = ENEMY_STATE_PATROL;
            }
        }
        else {
            level1_enemies[i]->state = ENEMY_STATE_PATROL;
        }

        // Update enemy (will respect patrol bounds)
        Enemy_Update(level1_enemies[i], player, player->x, player->y, deltaTime, 300, 50);

        // Handle player attacks and prevent enemy hitbox intersection on the left
        if (player->isAttack && SDL_HasIntersection(&player->staffHitbox, &level1_enemies[i]->hitbox)) {
            if (level1_enemies[i]->x < player->x) {
                if (level1_enemies[i]->hitbox.x < player->staffHitbox.x) {
                    level1_enemies[i]->hitbox.x = player->staffHitbox.x + player->staffHitbox.w;
                }
            }

            int damage = 25;
#ifdef PLAYER_ATTACK_DAMAGE
            damage = player->attackDamage;
#endif
            Enemy_TakeDamage(level1_enemies[i], damage, 30, player->direction == 1);
        }
    }

    // Clean up dead enemies
    for (int i = 0; i < enemyCount; i++) {
        if (level1_enemies[i] && !level1_enemies[i]->isAlive) {
            addScore(ENEMY_POINTS); // 2 points per enemy
            Enemy_Destroy(level1_enemies[i]);
            level1_enemies[i] = NULL;
        }
    }

    // Wave spawning
    if (enemyCount == 1 && level1_enemies[0] == NULL) {
        enemyCount = 2;

        // Left half enemy
        level1_enemies[0] = Enemy_Create(renderer, enemyIdleImagePaths, enemyRunImagePaths,
            enemyAttackPaths, enemyDeathPaths,
            ENEMY_TERRITORY_PADDING, GROUND_LEVEL, 50, 50, 100);

        // Right half enemy
        level1_enemies[1] = Enemy_Create(renderer, enemyIdleImagePaths, enemyRunImagePaths,
            enemyAttackPaths, enemyDeathPaths,
            SCREEN_HALF + ENEMY_TERRITORY_PADDING, GROUND_LEVEL, 50, 50, 100);

        // Set patrol bounds with padding
        if (level1_enemies[0]) {
            level1_enemies[0]->patrolLeft = ENEMY_TERRITORY_PADDING;
            level1_enemies[0]->patrolRight = SCREEN_HALF - ENEMY_TERRITORY_PADDING - level1_enemies[0]->width;
        }
        if (level1_enemies[1]) {
            level1_enemies[1]->patrolLeft = SCREEN_HALF + ENEMY_TERRITORY_PADDING;
            level1_enemies[1]->patrolRight = SCREEN_WIDTH - ENEMY_TERRITORY_PADDING - level1_enemies[1]->width;
        }
    }

    // Boss spawning
    if (enemyCount == 2) {
        bool allDead = true;
        for (int i = 0; i < enemyCount; i++) {
            if (level1_enemies[i]) {
                allDead = false;
                break;
            }
        }

        if (allDead && !bossSpawned) {
            spawnBoss(renderer);
        }
    }

    // Boss scoring and message
    if (boss && !boss->isAlive && !showBossDefeatedMessage) {
        addScore(BOSS_POINTS); // 5 points for boss
        showBossDefeatedMessage = true;
        messageStartTime = SDL_GetTicks();
    }

    // Check if message duration has passed
    if (showBossDefeatedMessage && (SDL_GetTicks() - messageStartTime) > MESSAGE_DURATION) {
        showBossDefeatedMessage = false;
        showEnterPrompt = true;
    }

    // Check for level completion and Enter key
    if (boss && !boss->isAlive && showEnterPrompt && keystate[SDL_SCANCODE_RETURN]) {
        player->health = -1000; // Signal to go to next level
        return;
    }

    // Boss update
    if (bossSpawned && boss) {
        Boss1_Update(boss, player, player->x, player->y, deltaTime);
    }
}

/* Created By SHIWA GUSPER | 25/03/2025 14:00
 * Render level including background, entities and UI
 */
void renderLevel(SDL_Renderer* renderer, Camera* camera) {
    if (!renderer || !camera) return;

    // Render background
    renderBackground(renderer);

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
                SDL_Color redColor = {255, 0, 0, alpha};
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
            Player_Render(player, renderer, camera, level1_enemies[0], boss);
            Player_RenderHealthBar(player, renderer);
        }
    }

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

    // Render boss defeated message if active
    if (showBossDefeatedMessage) {
        SDL_Surface* messageSurface = TTF_RenderText_Blended(messageFont, "1st SHARD COLLECTED!", goldColor);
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
        SDL_Surface* promptSurface = TTF_RenderText_Blended(scoreFont, "Press ENTER to continue to next level", whiteColor);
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

    for (int i = 0; i < enemyCount; i++) {
        if (level1_enemies[i]) {
            Enemy_Render(level1_enemies[i], renderer, camera);
        }
    }

    if (bossSpawned && boss) {
        Boss1_Render(boss, renderer, camera);
        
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
}

/* Created By COURTNEY JAKATI | 25/03/2025 15:00
 * Get player reference for external access
 */
Player* getPlayer() {
    return player;
}

/* Created By SHIWA GUSPER | 25/03/2025 15:30
 * Check if level completion conditions are met
 */
int isLevelComplete() {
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
    
    // Check for boss defeat
    if (boss && !boss->isAlive && !showBossDefeatedMessage) {
        showBossDefeatedMessage = true;
        messageStartTime = SDL_GetTicks();
    }
    
    if (showBossDefeatedMessage && (SDL_GetTicks() - messageStartTime) > MESSAGE_DURATION) {
        showBossDefeatedMessage = false;
        showEnterPrompt = true;
    }
    
    // Return true if the level is complete and we're showing the Enter prompt
    return (showEnterPrompt && boss && !boss->isAlive) ? 2 : 0;
}

/* Created By COURTNEY JAKATI | 25/03/2025 16:00
 * Clean up all level resources
 */
void destroyLevel() {
    if (boss) {
        Boss1_Destroy(boss);
        boss = NULL;
    }

    for (int i = 0; i < enemyCount; i++) {
        if (level1_enemies[i]) {
            Enemy_Destroy(level1_enemies[i]);
            level1_enemies[i] = NULL;
        }
    }
    enemyCount = 0;

    if (player) {
        Player_Destroy(player);
        player = NULL;
    }

    // Clean up scoreboard texture
    if (scoreboard.scoreTexture) {
        SDL_DestroyTexture(scoreboard.scoreTexture);
        scoreboard.scoreTexture = NULL;
    }

    if (scoreFont) {
        TTF_CloseFont(scoreFont);
        scoreFont = NULL;
    }

    if (messageFont && messageFont != scoreFont) {
        TTF_CloseFont(messageFont);
        messageFont = NULL;
    }

    // Clean up boss health bar textures
    for (int i = 0; i < 10; i++) {
        if (bossHealthTextures[i]) {
            SDL_DestroyTexture(bossHealthTextures[i]);
            bossHealthTextures[i] = NULL;
        }
    }

    TTF_Quit();

    cleanupBackground();
}