/**
 * @file Player.cpp
 * @brief The stickman: movement physics, tile collisions and animation state.
 * @author SimoX
 * @date 2026-12-18
 */

#include "Player.h"

#include <algorithm>
#include <cmath>
#include "Config.h"

namespace {

// Speeds in pixels per second, accelerations in pixels per second squared.
// One tile is 40 pixels.
constexpr float GROUND_ACCEL = 2400.0f;
constexpr float AIR_ACCEL = 1600.0f;
constexpr float GROUND_FRICTION = 3000.0f;
constexpr float AIR_FRICTION = 500.0f;

constexpr float GRAVITY = 2800.0f;
constexpr float JUMP_SPEED = 1000.0f;     // about 178 px (4.4 tiles) high when held
constexpr float JUMP_CUT_SPEED = 300.0f;  // rising speed kept when jump is released early
constexpr float MAX_FALL_SPEED = 1300.0f; // about 22 px per step, so no tunnelling through a tile

constexpr float COYOTE_TIME = 0.10f;
constexpr float JUMP_BUFFER_TIME = 0.12f;

constexpr float DOUBLE_TAP_TIME = 0.25f;  // max time between the two taps of a dash
constexpr float DASH_TIME = 0.16f;        // about 180 px (4.5 tiles) per dash
constexpr float DASH_COOLDOWN = 0.30f;

constexpr float EDGE_EPSILON = 0.001f;  // keeps an edge that touches a tile out of it

int cell_col(float x) { return static_cast<int>(std::floor(x / TILE_SIZE)); }
int cell_row(float y) { return static_cast<int>(std::floor(y / TILE_SIZE)); }

// Move value towards target by at most step.
float approach(float value, float target, float step) {
    if (value < target) return std::min(value + step, target);
    return std::max(value - step, target);
}

}  // namespace

Player::Player(const Vec2D& spawn)
    : m_position(spawn), m_previous_position(spawn), m_velocity(Vec2D::ZERO) {}

void Player::update(float dt, const InputState& input, const Level& level) {
    m_previous_position = m_position;

    update_dash(dt, input);
    if (is_dashing()) {
        m_velocity.set_x(m_dash_direction * DASH_SPEED);
    } else {
        update_horizontal_speed(dt, input);
    }
    update_jump(dt, input);

    if (is_dashing() and m_dash_in_air) {
        m_velocity.set_y(0.0f);  // an air dash flies straight
    } else {
        m_velocity.set_y(std::min(m_velocity.get_y() + GRAVITY * dt, MAX_FALL_SPEED));
    }

    // Move one axis at a time, so a wall stops x without stopping y
    move_x(m_velocity.get_x() * dt, level);
    if (is_dashing() and m_velocity.get_x() == 0.0f) m_dash_timer = 0.0f;  // hit a wall
    move_y(m_velocity.get_y() * dt, level);

    if (m_on_ground) m_air_dash_ready = true;
}

Vec2D Player::interpolated_position(float alpha) const {
    return m_previous_position + (m_position - m_previous_position) * alpha;
}

/**
 * Dash: tap a direction twice quickly. It works on the ground and once per
 * jump in the air, and ends early against a wall.
 */
void Player::update_dash(float dt, const InputState& input) {
    m_tap_timer = std::max(0.0f, m_tap_timer - dt);
    m_dash_cooldown = std::max(0.0f, m_dash_cooldown - dt);

    if (m_dash_timer > 0.0f) {
        m_dash_timer -= dt;
        if (m_dash_timer <= 0.0f) {
            m_dash_timer = 0.0f;
            m_velocity.set_x(m_dash_direction * RUN_SPEED);  // come out of it at running speed
        }
    }

    const bool left_pressed = input.left and !m_left_was_held;
    const bool right_pressed = input.right and !m_right_was_held;
    m_left_was_held = input.left;
    m_right_was_held = input.right;

    const int tap = right_pressed ? 1 : (left_pressed ? -1 : 0);
    if (tap == 0) return;

    const bool can_dash = !is_dashing() and m_dash_cooldown == 0.0f and (m_on_ground or m_air_dash_ready);
    if (tap == m_last_tap and m_tap_timer > 0.0f and can_dash) {
        start_dash(tap);
    } else {
        m_last_tap = tap;
        m_tap_timer = DOUBLE_TAP_TIME;
    }
}

void Player::start_dash(int direction) {
    m_dash_direction = direction;
    m_dash_timer = DASH_TIME;
    m_dash_cooldown = DASH_COOLDOWN;
    m_dash_in_air = !m_on_ground;
    if (m_dash_in_air) m_air_dash_ready = false;
    m_facing_left = direction < 0;
    m_last_tap = 0;
    m_tap_timer = 0.0f;
}

void Player::update_horizontal_speed(float dt, const InputState& input) {
    const int direction = (input.right ? 1 : 0) - (input.left ? 1 : 0);
    float vx = m_velocity.get_x();

    if (direction != 0) {
        const float max_speed = input.run ? RUN_SPEED : WALK_SPEED;
        const float accel = m_on_ground ? GROUND_ACCEL : AIR_ACCEL;
        vx = approach(vx, direction * max_speed, accel * dt);
        m_facing_left = direction < 0;
    } else {
        const float friction = m_on_ground ? GROUND_FRICTION : AIR_FRICTION;
        vx = approach(vx, 0.0f, friction * dt);
    }

    m_velocity.set_x(vx);
}

/**
 * Jumping with two small helpers that make platformers feel fair:
 * - coyote time: you can still jump for a moment after walking off a ledge;
 * - jump buffering: pressing jump just before landing still jumps.
 * Releasing the button early cuts the jump short (variable jump height).
 */
void Player::update_jump(float dt, const InputState& input) {
    const bool jump_pressed = input.jump and !m_jump_was_held;
    m_jump_was_held = input.jump;

    m_coyote_timer = m_on_ground ? COYOTE_TIME : std::max(0.0f, m_coyote_timer - dt);
    m_jump_buffer_timer = jump_pressed ? JUMP_BUFFER_TIME : std::max(0.0f, m_jump_buffer_timer - dt);

    if (m_jump_buffer_timer > 0.0f and m_coyote_timer > 0.0f) {
        m_dash_timer = 0.0f;  // jumping out of a dash keeps its speed: a long jump
        m_velocity.set_y(-JUMP_SPEED);
        m_on_ground = false;
        m_coyote_timer = 0.0f;
        m_jump_buffer_timer = 0.0f;
    }

    if (!input.jump and m_velocity.get_y() < -JUMP_CUT_SPEED) {
        m_velocity.set_y(-JUMP_CUT_SPEED);
    }
}

void Player::move_x(float dx, const Level& level) {
    float x = m_position.get_x() + dx;
    const float top = m_position.get_y() - HEIGHT;
    const float bottom = m_position.get_y();

    if (dx != 0.0f) {
        const bool moving_right = dx > 0.0f;
        const float edge = moving_right ? x + WIDTH / 2 - EDGE_EPSILON : x - WIDTH / 2;
        const int col = cell_col(edge);

        for (int row = cell_row(top); row <= cell_row(bottom - EDGE_EPSILON); row++) {
            if (level.is_solid(col, row)) {
                x = moving_right ? col * TILE_SIZE - WIDTH / 2
                                 : (col + 1) * TILE_SIZE + WIDTH / 2;
                m_velocity.set_x(0.0f);
                break;
            }
        }
    }

    m_position.set_x(x);
}

void Player::move_y(float dy, const Level& level) {
    float y = m_position.get_y() + dy;
    const float left = m_position.get_x() - WIDTH / 2;
    const float right = m_position.get_x() + WIDTH / 2 - EDGE_EPSILON;

    m_on_ground = false;

    if (dy != 0.0f) {
        const bool moving_down = dy > 0.0f;
        const int row = moving_down ? cell_row(y - EDGE_EPSILON) : cell_row(y - HEIGHT);

        for (int col = cell_col(left); col <= cell_col(right); col++) {
            if (level.is_solid(col, row)) {
                if (moving_down) {
                    y = static_cast<float>(row * TILE_SIZE);  // land on top of the tile
                    m_on_ground = true;
                } else {
                    y = (row + 1) * TILE_SIZE + HEIGHT;       // bump the head
                }
                m_velocity.set_y(0.0f);
                break;
            }
        }
    }

    m_position.set_y(y);
}
