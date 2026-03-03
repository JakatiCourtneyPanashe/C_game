//created by Courtney Jakati  on 25/03/2025
// collision.c
#include "collision.h"
#include "player.h"
#include "enemy.h"

#include <math.h>

// Returns the minimum of two values
static int min(int a, int b) { return a < b ? a : b; }

// Calculates penetration depth between two rectangles
static void CalculatePenetration(SDL_Rect a, SDL_Rect b, int* penX, int* penY) {
    *penX = min(a.x + a.w - b.x, b.x + b.w - a.x);
    *penY = min(a.y + a.h - b.y, b.y + b.h - a.y);
}

void HandleCollision(Player* player, Enemy* enemy) {
    if (!player || !enemy) return;

    SDL_Rect playerRect = player->hitbox;
    SDL_Rect enemyRect = enemy->hitbox;

    // Calculate horizontal overlap
    int overlapLeft = playerRect.x + playerRect.w - enemyRect.x;
    int overlapRight = enemyRect.x + enemyRect.w - playerRect.x;
    int overlapTop = playerRect.y + playerRect.h - enemyRect.y;
    int overlapBottom = enemyRect.y + enemyRect.h - playerRect.y;

    // Only handle horizontal collision (ignore vertical)
    if (overlapLeft > 0 && overlapRight > 0) {
        // Determine push direction based on player position
        if (playerRect.x + playerRect.w / 2 < enemyRect.x + enemyRect.w / 2) {
            // Player is to the left of enemy
            int pushAmount = overlapLeft / 2;
            player->x -= pushAmount;
            enemy->x += pushAmount;
        }
        else {
            // Player is to the right of enemy
            int pushAmount = overlapRight / 2;
            player->x += pushAmount;
            enemy->x -= pushAmount;
        }

        // Update hitbox positions after horizontal movement
        player->hitbox.x = player->x + player->frameWidth * 0.4;
        enemy->hitbox.x = enemy->x + (enemy->width * 3 - enemy->hitbox.w) / 2;
    }

    // Note: We're completely ignoring vertical collision response
    // This prevents the enemy from moving upwards when colliding
}