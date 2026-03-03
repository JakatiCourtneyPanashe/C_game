#ifndef CAMERA_H
#define CAMERA_H

#include <SDL.h>

#ifdef __cplusplus
extern "C" {
#endif
typedef struct Player Player;  // Forward declaration of Player

// Created by Courtney Jakati at 09:30 on 21/03/2025
typedef struct Camera {
    int x, y; // Camera position
    int width, height; // Camera viewport size
} Camera;

// Created by Gusper Shiwa at 14:00 on 21/03/2025
// Initialize the camera
void Camera_Init(Camera* camera, int screenWidth, int screenHeight);

// Created by Courtney Jakati at 10:15 on 21/03/2025
// Update the camera based on the player's position
void Camera_Update(Camera* camera, Player* player, int levelWidth, int levelHeight);

// Created by Gusper Shiwa at 16:00 on 21/03/2025
void updateCamera(int playerX, int screenWidth, int levelWidth);

#ifdef __cplusplus
}
#endif
#endif // CAMERA_H
