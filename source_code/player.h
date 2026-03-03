// Created by Courtney Jakati at 18:00 on 18/03/2025
#ifndef PLAYER_H
#define PLAYER_H

#include <SDL.h>
#include <SDL_image.h>
#include "enemy.h"
#include "boss1.h"

typedef struct Boss1 Boss1;
// Created by Gusper Shiwa at 19:30 on 18/03/2025
typedef struct Camera Camera;

#define GROUND_LEVEL 720 // Define the ground level for the game
#define HEALTH_BAR_SPRITES 9

#ifdef __cplusplus
extern "C" {
#endif

    // Created by Courtney Jakati at 20:45 on 19/03/2025
    // Structure to hold player data
    typedef struct Player {
        SDL_Texture* idleTexture;   // Texture for the player's idle animation
        SDL_Texture* runTexture;    // Texture for the player's running animation
        SDL_Texture* jumpTexture;   // Texture for the player's jumping animation
        SDL_Texture* attackTexture; // Texture for the player's attacking animation
        SDL_Texture* attack2Texture; // Texture for the player's second attack animation
        SDL_Texture* deathTexture;  // Texture for the player's death animation
        bool isDying;               // Flag to indicate if death animation is playing
        int deathFrame;            // Current frame of death animation
        Uint32 lastDeathFrameTime; // Time of last death frame update
        int numDeathFrames;        // Total number of frames in death animation
        int x, y;                   // Player's position (x, y coordinates on the screen)
        float dx, dy;               // Player's velocity components
        float speed;                // Current movement speed
        float baseSpeed;            // Base movement speed (before any multipliers)
        int frameWidth;             // Width of a single frame in the sprite sheet
        int frameHeight;            // Height of a single frame in the sprite sheet
        int currentFrame;           // Current frame in the animation sequence
        int numFrames;              // Total number of frames in the sprite sheet
        int numJumpFrames;          // Number of frames in jump animation
        int numAttackFrames;        // Number of frames in attack animation
        int numAttack2Frames;       // Number of frames in second attack animation
        int numRunFrames;           // Number of frames in run animation
        int numIdleFrames;          // Number of frames in idle animation
        Uint32 frameTime;           // Time elapsed since the last frame change
        Uint32 frameDelay;          // Delay (in milliseconds) between frame changes
        int isRunning;              // Player's running state: 0 = idle, 1 = running
        int isJumping;              // Player's jumping state: 0 = not jumping, 1 = jumping
        int isAttack;               // Player's attacking state: 0 = not attacking, 1 = attacking
        int isAttack2;              // Player's second attack state: 0 = not attacking, 1 = attacking
        float velocityY;            // Vertical velocity for jumping (used for gravity simulation)
        SDL_RendererFlip flip;      // Flip state for rendering: SDL_FLIP_NONE (facing right) or SDL_FLIP_HORIZONTAL (facing left)
        int health;                 // Health of the player
        int isAttacking;            // Player's attacking state (used for collision detection)
        int facingRight;            // Player's facing direction: 1 = right, 0 = left
        SDL_Rect hitbox;            // Player's collision box
        SDL_Rect staffHitbox;       // Hitbox for the staff
        int width;
        int height;
        float attackAngle;          // Angle of the staff during attack
        int attackPhase;
        int attackTimer;
        SDL_Texture* healthBarSprites[HEALTH_BAR_SPRITES];
        Uint32 lastKnockbackTime;
        int isKnockback; // Flag to indicate knockback state
        float knockbackVelocityX;  // For smoother knockback
        float knockbackVelocityY;
        int  lastAttackTime;
        int lastDamageTime;
        int hasDealtDamage;
        int attackDamage;
        int direction;
        Uint32 lastBossHitTime;
        int score;
        SDL_Texture* scoreTexture;  // Texture for the score popup
        Uint32 scoreDisplayTime;
        int maxHealth;
        bool isGrounded;
        bool canUseAttack2;
    } Player;

    // Created by Gusper Shiwa at 22:10 on 20/03/2025
    // Circle structure for circular hitboxes
    typedef struct {
        int x, y; // Center of the circle
        int radius;
    } Circle;

    // Created by Courtney Jakati at 10:15 on 21/03/2025
    // Function prototypes
    Player* Player_Create(SDL_Renderer* renderer, const char* idleImagePath, const char* runImagePath, const char* jumpImagePath, const char* attackImagePath, const char* attack2ImagePath, const char* deathImagePath, int x, int y, int frameWidth, int frameHeight, int numFrames, Uint32 frameDelay);
    void Player_Destroy(Player* player);
    void Player_Render(Player* player, SDL_Renderer* renderer, Camera* camera, Enemy* enemy,Boss1* boss);
    void Player_Update(Player* player, const Uint8* keystate, Uint32 deltaTime, Enemy* enemy,Boss1* boss);
    void Player_TakeDamage(Player* player, int damage);
    void Check_Collision(Player* player, Enemy* enemy,Boss1* boss);
    
    void UpdateStaffHitbox(Player* player);
    int CirclesCollide(Circle c1, Circle c2); // Function to check collision between two circles
    void Player_LoadHealthBarSprites(Player* player, SDL_Renderer* renderer);
    void Player_RenderHealthBar(Player* player, SDL_Renderer* renderer);
    void ApplyKnockbackToPlayer(Player* player, int knockback, int enemyFacingRight);
    


#ifdef __cplusplus
}
#endif

// Created by Gusper Shiwa at 14:30 on 21/03/2025
#endif // PLAYER_H
