/**
 * @file Level.h
 * @brief The game world: a grid of solid tiles plus the parallax scenery behind it.
 * @author SimoX
 * @date 2026-12-18
 */

#ifndef STICKMAN_LEVEL_H
#define STICKMAN_LEVEL_H

#include <cstdint>
#include <vector>
#include "Vec2D.h"

/**
 * @brief What fills one cell of the world grid.
 */
enum class Tile : uint8_t {
    Empty,
    Ground,    // the earth the level stands on, including raised blocks
    Platform,  // a floating slab
};

/**
 * @brief A background layer that scrolls slower than the world (parallax).
 *
 * The shapes are generated from the seed while drawing, so a layer is only a
 * handful of numbers. factor 0 = fixed to the screen, factor 1 = moves with the world.
 */
struct Scenery {
    enum class Kind { Clouds, Mountains, Hills, Trees };

    Kind kind = Kind::Hills;
    float factor = 0.5f;
    uint32_t color = 0xFFFFFFFF;  // ARGB
    float base_y = 0.0f;          // screen y of the layer's foot
    float height = 0.0f;          // how far the shapes rise above base_y
    uint32_t seed = 0;
};

class Level {
public:
    Level(int cols, int rows);

    // Flat ground, a few raised blocks and floating platforms: the test level.
    static Level make_test_level(int cols, int rows);

    int cols() const { return m_cols; }
    int rows() const { return m_rows; }
    float width_px() const;
    float height_px() const;

    // Out-of-range cells read as Empty.
    Tile at(int col, int row) const;
    void set(int col, int row, Tile tile);

    // The left, right and bottom edges of the world count as solid walls.
    bool is_solid(int col, int row) const;

    const Vec2D& spawn_point() const { return m_spawn; }
    const std::vector<Scenery>& scenery() const { return m_scenery; }  // back to front

private:
    int m_cols;
    int m_rows;
    std::vector<Tile> m_tiles;  // row-major: index = row * m_cols + col
    Vec2D m_spawn;
    std::vector<Scenery> m_scenery;
};

#endif // STICKMAN_LEVEL_H
