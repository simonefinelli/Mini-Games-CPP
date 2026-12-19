/**
 * @file StickFigure.cpp
 * @brief The stickman's body: a skeleton of joints posed by angles, and the
 *        animator that blends smoothly between poses.
 * @author SimoX
 * @date 2026-12-19
 */

#include "StickFigure.h"

#include <algorithm>
#include <cmath>
#include "Player.h"

namespace stickman {

namespace {

constexpr float DEG_TO_RAD = 3.14159265f / 180.0f;

// The poses (facing right). See Pose for how the angles work.

const Pose IDLE = {
    0.0f,
    {-14.0f, -6.0f}, {14.0f, 6.0f},     // arms hang down, slightly apart
    {-14.0f, -14.0f}, {14.0f, 14.0f},   // legs: "/ \"
};

// Running: leaning forward, both arms swept back. The legs here are only the
// starting point: the run cycle (run_leg) moves them, the hip stays steady.
const Pose RUN = {
    20.0f,
    {-118.0f, -104.0f}, {-102.0f, -88.0f},
    {-35.0f, -50.0f}, {62.0f, -6.0f},
    1.0f,
};

// Dash burst: leaning hard into it, arms flat back, both legs trailing behind.
const Pose DASH = {
    40.0f,
    {-122.0f, -112.0f}, {-108.0f, -98.0f},
    {-45.0f, -70.0f}, {20.0f, -75.0f},
    1.0f,
};

// Rising: arms up in a V ("\o/"), legs straight down ("| |").
const Pose JUMP = {
    4.0f,
    {-150.0f, -165.0f}, {150.0f, 165.0f},
    {-16.0f, 0.0f}, {16.0f, 0.0f},     // thighs apart, shins parallel
};

// Falling: arms out to the sides, legs straight down.
const Pose FALL = {
    0.0f,
    {-95.0f, -112.0f}, {95.0f, 112.0f},
    {-16.0f, 0.0f}, {16.0f, 0.0f},     // thighs apart, shins parallel
};

constexpr float MIN_MOVING_SPEED = 20.0f;  // slower than this counts as standing
constexpr float BLEND_RATE = 18.0f;        // how fast the body reaches a new pose (1/s)
constexpr float DASH_BLEND_RATE = 40.0f;   // snappier, so the dash pose hits at once

// Run cycle: one full cycle (each leg steps once) every this many pixels
// travelled: about 4 cycles a second at full run, so each leg stays readable.
constexpr float PIXELS_PER_CYCLE = 100.0f;

constexpr int STEPS_PER_GHOST = 2;  // while dashing, leave a ghost every 2 updates
constexpr float TWO_PI = 6.2831853f;

float mix(float a, float b, float t) { return a + (b - a) * t; }

/**
 * One leg's angles {thigh, shin} at a point of the run cycle (phase in radians).
 * The thigh swings between 30 degrees back and 60 forward. While the leg swings
 * forward the knee folds hard, kicking the heel up behind (the anime look);
 * while it pushes back the leg is nearly straight.
 */
void run_leg(float phase, float out[2]) {
    const float thigh = 15.0f + 45.0f * std::sin(phase);
    const float knee_fold = 25.0f + 70.0f * std::max(0.0f, std::cos(phase));
    out[0] = thigh;
    out[1] = thigh - knee_fold;
}

// Point at `length` from `from`, in direction `angle` (see Pose); dir = +1 facing right, -1 left.
Vec2D limb(const Vec2D& from, float angle_deg, float length, float dir) {
    const float a = angle_deg * DEG_TO_RAD;
    return Vec2D(from.get_x() + std::sin(a) * length * dir, from.get_y() + std::cos(a) * length);
}

}  // namespace

Pose blend(const Pose& a, const Pose& b, float t) {
    Pose out;
    out.lean = mix(a.lean, b.lean, t);
    for (int i = 0; i < 2; i++) {
        out.back_arm[i] = mix(a.back_arm[i], b.back_arm[i], t);
        out.front_arm[i] = mix(a.front_arm[i], b.front_arm[i], t);
        out.back_leg[i] = mix(a.back_leg[i], b.back_leg[i], t);
        out.front_leg[i] = mix(a.front_leg[i], b.front_leg[i], t);
    }
    out.hip_lock = mix(a.hip_lock, b.hip_lock, t);
    return out;
}

Body layout(const Pose& pose, const Vec2D& feet, bool facing_left) {
    const float dir = facing_left ? -1.0f : 1.0f;
    Body b;

    // Build the skeleton with the hip at (0, 0)...
    b.hip = Vec2D(0.0f, 0.0f);
    b.back_knee = limb(b.hip, pose.back_leg[0], THIGH, dir);
    b.back_foot = limb(b.back_knee, pose.back_leg[1], SHIN, dir);
    b.front_knee = limb(b.hip, pose.front_leg[0], THIGH, dir);
    b.front_foot = limb(b.front_knee, pose.front_leg[1], SHIN, dir);

    // The torso points up: 180 degrees from "down", tilted forward by lean
    b.neck = limb(b.hip, 180.0f - pose.lean, TORSO, dir);
    b.shoulder = limb(b.hip, 180.0f - pose.lean, TORSO * 0.85f, dir);
    b.head = limb(b.neck, 180.0f - pose.lean, NECK + HEAD_RADIUS + HEAD_STROKE * 0.5f, dir);

    b.back_elbow = limb(b.shoulder, pose.back_arm[0], UPPER_ARM, dir);
    b.back_hand = limb(b.back_elbow, pose.back_arm[1], FOREARM, dir);
    b.front_elbow = limb(b.shoulder, pose.front_arm[0], UPPER_ARM, dir);
    b.front_hand = limb(b.front_elbow, pose.front_arm[1], FOREARM, dir);

    // ...then move it so the lowest point of a foot (round line end included)
    // touches the ground, or keep the hip at a steady height (hip_lock), and
    // centre the hip on the hitbox.
    const float lowest = std::max(b.back_foot.get_y(), b.front_foot.get_y()) + LIMB_STROKE * 0.5f;
    const float hip_height = mix(lowest, RUN_HIP_HEIGHT, pose.hip_lock);
    const Vec2D offset(feet.get_x(), feet.get_y() - hip_height);
    for (Vec2D* p : {&b.head, &b.neck, &b.shoulder, &b.hip,
                     &b.back_elbow, &b.back_hand, &b.front_elbow, &b.front_hand,
                     &b.back_knee, &b.back_foot, &b.front_knee, &b.front_foot}) {
        *p = *p + offset;
    }
    return b;
}

Animator::Animator() : m_base(IDLE) {}

Pose Animator::pose() const {
    if (m_run_weight <= 0.001f) return m_base;

    // The base pose with the legs from the run cycle; the body stays still
    const float phase = m_run_phase;
    Pose running = m_base;
    run_leg(phase, running.front_leg);
    run_leg(phase + TWO_PI / 2.0f, running.back_leg);

    return blend(m_base, running, m_run_weight);
}

void Animator::update(float dt, const Player& player) {
    m_time += dt;

    const float speed = std::fabs(player.velocity().get_x());
    const bool dashing = player.is_dashing();
    const bool running = player.on_ground() and speed >= MIN_MOVING_SPEED and !dashing;
    // The same blending speed whatever the frame rate
    const float smoothing = 1.0f - std::exp(-(dashing ? DASH_BLEND_RATE : BLEND_RATE) * dt);

    // The legs cycle as fast as the ground goes by under them
    if (player.on_ground()) m_run_phase = std::fmod(m_run_phase + speed * dt / PIXELS_PER_CYCLE * TWO_PI, TWO_PI);
    m_run_weight = mix(m_run_weight, running ? 1.0f : 0.0f, smoothing);

    Pose target;

    if (dashing) {
        target = DASH;
    } else if (!player.on_ground()) {
        target = player.velocity().get_y() < 0.0f ? JUMP : FALL;
    } else if (running) {
        // The faster he goes, the more he leans forward
        target = RUN;
        target.lean = mix(8.0f, 28.0f, std::min(1.0f, speed / Player::RUN_SPEED));
    } else {
        // Standing: the arms sway a little, like breathing
        target = IDLE;
        const float sway = std::sin(m_time * 2.2f) * 3.0f;
        target.back_arm[0] -= sway;
        target.front_arm[0] += sway;
    }

    // Move towards the target pose
    m_base = blend(m_base, target, smoothing);

    // Dash trail: age the ghosts, drop the faded ones, leave new ones while dashing
    for (Ghost& g : m_trail) g.age += dt;
    m_trail.erase(std::remove_if(m_trail.begin(), m_trail.end(),
                                 [](const Ghost& g) { return g.age >= GHOST_LIFE; }),
                  m_trail.end());
    if (dashing and ++m_steps_since_ghost >= STEPS_PER_GHOST) {
        m_steps_since_ghost = 0;
        m_trail.push_back({player.position(), pose(), player.facing_left(), 0.0f});
    }
}

}  // namespace stickman
