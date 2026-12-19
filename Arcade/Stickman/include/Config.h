/**
 * @file Config.h
 * @brief Screen and world settings shared by the whole game.
 * @author SimoX
 * @date 2026-12-18
 */

#ifndef STICKMAN_CONFIG_H
#define STICKMAN_CONFIG_H

// Window size in pixels. The game draws at full resolution (no magnification).
constexpr int SCREEN_WIDTH = 1280;
constexpr int SCREEN_HEIGHT = 720;
constexpr int MAGNIFICATION = 1;

// The world is a grid of square tiles, used for collisions
constexpr int TILE_SIZE = 40;                          // pixels
constexpr int LEVEL_ROWS = SCREEN_HEIGHT / TILE_SIZE;  // 18: the level is one screen tall
constexpr int LEVEL_COLS = 200;                        // 8000 pixels long

// Fixed simulation rate: physics always advances in steps of 1/60 s
constexpr double UPDATES_PER_SECOND = 60.0;

#endif // STICKMAN_CONFIG_H
