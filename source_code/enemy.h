/* Created By COURTNEY JAKATI | 27/03/2025 09:00
 * Enemy System Header - Defines enemy types and interfaces
 * Primary Components:
 * - Enemy state machine definitions
 * - Core enemy entity structure
 * - Animation system configuration
 * - Public API for enemy management
 */

#ifndef ENEMY_H
#define ENEMY_H

#include <stdbool.h>
#include <SDL.h>

 /* Forward declarations for dependent types */
typedef struct Camera Camera;
typedef struct Player Player;

/* Created By GUSPER SHIWA | 27/03/2025 09:15
 * Enemy State Constants:
 * Defines behavioral states for enemy AI:
 * PATROL - Moving between predefined points
 * CHASE - Actively pursuing player
 * ATTACK - Engaging in combat
 * DEATH - Death animation sequence
 */
#define ENEMY_STATE_PATROL 0
#define ENEMY_STATE_CHASE 1
#define ENEMY_STATE_ATTACK 2
#define ENEMY_STATE_DEATH 3

#ifdef __cplusplus
extern "C" {
#endif

    /* Animation system constant */
#define NUM_FRAMES 8  // Base number of animation frames

/* Created By COURTNEY JAKATI | 27/03/2025 09:30
 * External Resource Declarations:
 * Paths to sprite sheets for different enemy states
 * Defined in enemy.c implementation
 */
    extern const char* enemyIdleImagePaths;
    extern const char* enemyRunImagePaths;
    extern const char* enemyAttackPaths;
    extern const char* enemyDeathPaths;

    /* Enemy count accessor */
    int getEnemyCount();

    /* Created By GUSPER SHIWA | 27/03/2025 09:45
     * Enemy Entity Structure:
     * Comprehensive representation of enemy game object
     * Organized into logical sections:
     */
    typedef struct {
        /* -- Animation System -- */
        SDL_Texture* idleSpriteSheet;   // Idle animation frames
        SDL_Texture* runSpriteSheet;    // Movement animation frames
        SDL_Texture* attackSpriteSheet; // Attack animation frames
        SDL_Texture* deathSpriteSheet;  // Death animation frames

        /* Frame Properties */
        int frameWidth;                 // Pixel width of individual frame
        int frameHeight;                // Pixel height of individual frame
        int numIdleFrames;              // Total idle animation frames
        int numRunFrames;               // Total run animation frames
        int numAttackFrames;            // Total attack animation frames
        int numDeathFrames;             // Total death animation frames
        int currentFrame;               // Currently displayed frame index
        Uint32 frameTime;               // Time accumulator for frame delays
        Uint32 frameDelay;              // Milliseconds between frame updates

        /* -- Physics System -- */
        int x, y;                       // World position coordinates
        int width, height;              // Base dimensions (before scaling)
        int speed;                      // Movement speed in pixels/frame
        int direction;                  // Facing direction (1=right, -1=left)
        SDL_Rect hitbox;                // Collision detection bounds

        /* -- Combat System -- */
        int health;                     // Current hit points
        int isAttacking;                // Attack state flag
        Uint32 lastAttackTime;          // Timestamp of last attack
        SDL_Rect weaponHitbox;          // Attack collision bounds
        float attackAngle;              // Current weapon angle
        int attackCooldown;             // Frames until next attack allowed
        int attackSwingDirection;       //for swing direction
        

        /* -- AI System -- */
        int isMoving;                   // Movement state flag
        int patrolLeft, patrolRight;    // Patrol route boundaries
        int isChasing;                  // Chase state flag
        float chaseStartX, chaseStartY; // Chase initiation position
        bool isAvoidingCollision;       // Obstacle avoidance flag

        /* -- State Management -- */
        int isAlive;                    // Alive/dead status
        int hitFlashTimer;int numFrames;
        int isDying;                    // Death animation state
        Uint32 deathAnimationStartTime; // Death animation start timestamp
        int state;                      // Current behavior state
        int lastDamageTime;             // Last damage taken timestamp
    } Enemy;

    /* Created By COURTNEY JAKATI | 27/03/2025 10:00
     * Enemy Lifecycle API:
     * Construction and destruction functions
     */
    Enemy* Enemy_Create(SDL_Renderer* renderer,
        const char* enemyIdleImagePaths,
        const char* enemyRunImagePaths,
        const char* enemyAttackPaths,
        const char* enemyDeathPaths,
        int x, int y,
        int width, int height,
        Uint32 frameDelay);

    void Enemy_Destroy(Enemy* enemy);

    /* Created By GUSPER SHIWA | 27/03/2025 10:15
     * Game Loop API:
     * Core update and rendering functions
     */
    void Enemy_Update(Enemy* enemy,
        struct Player* player,
        int playerX, int playerY,
        Uint32 deltaTime,
        int detectionRange,
        int attackRange);

    void Enemy_Render(Enemy* enemy,
        SDL_Renderer* renderer,
        Camera* camera);

    /* Created By COURTNEY JAKATI | 27/03/2025 10:30
     * Combat System API:
     * Damage handling and attack mechanics
     */
    void Enemy_TakeDamage(Enemy* enemy,
        int damage,
        int knockback,
        int playerFacingRight);

    void UpdateEnemyWeaponHitbox(Enemy* enemy);

    /* Created By GUSPER SHIWA | 27/03/2025 10:45
     * Utility Functions:
     * Debugging and AI support functions
     */
    void Enemy_CheckPlayerProximity(Enemy* enemy,
        int playerX,
        int playerY,
        int detectionRange);

    void DrawRectangleAroundEnemy(SDL_Renderer* renderer,
        SDL_Rect* rect);

    void RenderHealthBar(SDL_Renderer* renderer, int x, int y, int width, int height, int health, int maxHealth);

#ifdef __cplusplus
}
#endif

#endif // ENEMY_H