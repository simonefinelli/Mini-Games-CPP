/**
 * @file Level.cpp
 * @brief The game world: a grid of solid tiles plus the parallax scenery behind it.
 * @author SimoX
 * @date 2026-12-18
 */

#include "Level.h"

#include "Config.h"

namespace {

constexpr int GROUND_DEPTH = 3;  // rows of ground at the bottom of the level

}  // namespace

Level::Level(int cols, int rows)
    : m_cols(cols), m_rows(rows), m_tiles(static_cast<size_t>(cols) * rows, Tile::Empty) {}

Level Level::make_test_level(int cols, int rows) {
    Level level(cols, rows);
    const int ground_row = rows - GROUND_DEPTH;  // top row of the ground

    for (int c = 0; c < cols; c++)
        for (int r = ground_row; r < rows; r++) level.set(c, r, Tile::Ground);

    // Raised blocks of ground: {first column, width, height in tiles}
    const int blocks[][3] = {
        {26, 3, 1}, {30, 3, 2}, {60, 4, 1}, {108, 2, 2}, {140, 6, 1},
    };
    for (const auto& b : blocks)
        for (int c = b[0]; c < b[0] + b[1]; c++)
            for (int r = ground_row - b[2]; r < ground_row; r++) level.set(c, r, Tile::Ground);

    // Floating platforms: {first column, length, row}. A jump rises a little
    // more than 4 tiles, and the stickman needs 3 tiles of headroom to pass under.
    const int platforms[][3] = {
        {12, 4, 11}, {18, 4, 7},
        {40, 5, 11}, {48, 4, 8}, {55, 3, 5},
        {70, 6, 11}, {80, 3, 11}, {85, 3, 8}, {90, 3, 5}, {96, 6, 5},
        {120, 8, 11},
        {150, 3, 11}, {155, 3, 8}, {160, 3, 5}, {165, 8, 5},
    };
    for (const auto& p : platforms)
        for (int c = p[0]; c < p[0] + p[1]; c++) level.set(c, p[2], Tile::Platform);

    // Start a few tiles from the left edge, standing on the ground
    level.m_spawn = Vec2D(4.5f * TILE_SIZE, static_cast<float>(ground_row * TILE_SIZE));

    // Scenery, back to front: farther layers move slower and fade into the sky
    const float horizon = static_cast<float>(ground_row * TILE_SIZE);
    level.m_scenery = {
        {Scenery::Kind::Clouds,    0.08f, 0xFFFFE8C8, 0.0f,             0.0f,   3},
        {Scenery::Kind::Mountains, 0.15f, 0xFFF4B786, horizon - 110.0f, 190.0f, 11},
        {Scenery::Kind::Hills,     0.35f, 0xFFEB9C66, horizon - 50.0f,  70.0f,  23},
        {Scenery::Kind::Trees,     0.60f, 0xFFDA8550, horizon,          150.0f, 37},
    };

    return level;
}

float Level::width_px() const {
    return static_cast<float>(m_cols * TILE_SIZE);
}

float Level::height_px() const {
    return static_cast<float>(m_rows * TILE_SIZE);
}

Tile Level::at(int col, int row) const {
    if (col < 0 or col >= m_cols or row < 0 or row >= m_rows) return Tile::Empty;
    return m_tiles[static_cast<size_t>(row) * m_cols + col];
}

void Level::set(int col, int row, Tile tile) {
    if (col < 0 or col >= m_cols or row < 0 or row >= m_rows) return;
    m_tiles[static_cast<size_t>(row) * m_cols + col] = tile;
}

bool Level::is_solid(int col, int row) const {
    if (col < 0 or col >= m_cols or row >= m_rows) return true;  // world edges
    if (row < 0) return false;                                    // open sky
    return at(col, row) != Tile::Empty;
}
