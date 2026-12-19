/**
 * @file Player.h
 * @brief The stickman: movement physics, tile collisions and animation state.
 *
 * The player knows nothing about SDL: it reads an InputState and a Level, so
 * its physics can be tested without opening a window.
 *
 * @author SimoX
 * @date 2026-12-18
 */

#ifndef STICKMAN_PLAYER_H
#define STICKMAN_PLAYER_H

#include "Level.h"
#include "Vec2D.h"

/**
 * @brief Which actions are held down during this update.
 */
struct InputState {
    bool left = false;
    bool right = false;
    bool jump = false;
    bool run = false;
};

class Player {
public:
    // Hitbox size in pixels (the stick figure is about 90 pixels tall)
    static constexpr float WIDTH = 24.0f;
    static constexpr float HEIGHT = 88.0f;

    // Top speeds in pixels per second
    static constexpr float WALK_SPEED = 240.0f;
    static constexpr float RUN_SPEED = 430.0f;
    static constexpr float DASH_SPEED = 1150.0f;

    explicit Player(const Vec2D& spawn);

    // Advance the simulation by dt seconds.
    void update(float dt, const InputState& input, const Level& level);

    // Bottom-center of the hitbox, i.e. where the feet touch the ground.
    const Vec2D& position() const { return m_position; }
    // Position between the previous update and the last one (alpha 0..1), for
    // drawing smoothly when frames and physics steps don't line up.
    Vec2D interpolated_position(float alpha) const;
    const Vec2D& velocity() const { return m_velocity; }
    bool on_ground() const { return m_on_ground; }
    bool facing_left() const { return m_facing_left; }
    bool is_dashing() const { return m_dash_timer > 0.0f; }

private:
    void update_dash(float dt, const InputState& input);
    void start_dash(int direction);
    void update_horizontal_speed(float dt, const InputState& input);
    void update_jump(float dt, const InputState& input);
    void move_x(float dx, const Level& level);
    void move_y(float dy, const Level& level);

    Vec2D m_position;
    Vec2D m_previous_position;
    Vec2D m_velocity;
    bool m_on_ground = false;
    bool m_facing_left = false;
    bool m_jump_was_held = false;
    float m_coyote_timer = 0.0f;       // time left to jump after walking off a ledge
    float m_jump_buffer_timer = 0.0f;  // time left for an early jump press to count

    // Dash: double-tap left or right
    bool m_left_was_held = false;
    bool m_right_was_held = false;
    int m_last_tap = 0;                // -1 left, +1 right, 0 none
    float m_tap_timer = 0.0f;          // time left for the second tap
    int m_dash_direction = 0;
    float m_dash_timer = 0.0f;         // time left in the current dash
    float m_dash_cooldown = 0.0f;      // time before the next dash is allowed
    bool m_dash_in_air = false;        // an air dash ignores gravity
    bool m_air_dash_ready = true;      // one air dash per jump
};

#endif // STICKMAN_PLAYER_H
