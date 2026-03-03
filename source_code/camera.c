#include "camera.h"
#include "player.h"

// Created by Courtney Jakati at 10:00 on 21/03/2025
void Camera_Init(Camera* camera, int screenWidth, int screenHeight) {
    camera->x = 0;
    camera->y = 0;
    camera->width = screenWidth;
    camera->height = screenHeight;
}

// Created by Gusper Shiwa at 12:30 on 21/03/2025
void Camera_Update(Camera* camera, Player* player, int levelWidth, int levelHeight) {
    // Center camera on player
    camera->x = player->x - camera->width / 2;
    camera->y = player->y - camera->height / 2;

    // Keep camera within level bounds
    if (camera->x < 0) camera->x = 0;
    if (camera->y < 0) camera->y = 0;
    if (camera->x + camera->width > levelWidth) camera->x = levelWidth - camera->width;
    if (camera->y + camera->height > levelHeight) camera->y = levelHeight - camera->height;
}
