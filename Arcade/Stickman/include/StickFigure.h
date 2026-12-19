/**
 * @file StickFigure.h
 * @brief The stickman's body: a skeleton of joints posed by angles, and the
 *        animator that blends smoothly between poses.
 * @author SimoX
 * @date 2026-12-19
 */

#ifndef STICKMAN_STICK_FIGURE_H
#define STICKMAN_STICK_FIGURE_H

#include <vector>
#include "Vec2D.h"

class Player;

namespace stickman {

// Body proportions, in pixels
constexpr float THIGH = 20.0f;
constexpr float SHIN = 20.0f;
constexpr float TORSO = 25.0f;
constexpr float UPPER_ARM = 17.0f;
constexpr float FOREARM = 16.0f;
constexpr float NECK = 2.0f;
constexpr float HEAD_RADIUS = 10.0f;   // to the middle of the head's stroke
constexpr float LIMB_STROKE = 6.5f;    // thickness of body, arms and legs
constexpr float HEAD_STROKE = 5.0f;    // thickness of the head ring
constexpr float RUN_HIP_HEIGHT = 41.0f; // hip above the ground while running

/**
 * @brief A pose: one angle per body segment, in degrees.
 *
 * Every angle is measured from "straight down", and positive means towards the
 * way the stickman is facing (forward). 0 is a limb hanging down, 90 points
 * forward, -90 points backward, 180 points up. Poses are written for a
 * stickman facing right and mirrored for left.
 */
struct Pose {
    float lean = 0.0f;  // torso tilt (0 = upright)
    float back_arm[2] = {0.0f, 0.0f};   // {upper arm, forearm}
    float front_arm[2] = {0.0f, 0.0f};
    float back_leg[2] = {0.0f, 0.0f};   // {thigh, shin}
    float front_leg[2] = {0.0f, 0.0f};
    // 0: the lowest foot stands on the ground (the body follows the legs).
    // 1: the hip stays at RUN_HIP_HEIGHT and only the legs move (steady body).
    float hip_lock = 0.0f;
};

// Mix two poses: t = 0 gives a, t = 1 gives b.
Pose blend(const Pose& a, const Pose& b, float t);

/**
 * @brief Joint positions in pixels, ready to be drawn.
 */
struct Body {
    Vec2D head;  // centre of the head ring
    Vec2D neck, shoulder, hip;
    Vec2D back_elbow, back_hand, front_elbow, front_hand;
    Vec2D back_knee, back_foot, front_knee, front_foot;
};

// Place the joints so the lowest foot stands on `feet` (bottom-centre of the hitbox).
Body layout(const Pose& pose, const Vec2D& feet, bool facing_left);

/**
 * @brief Picks the pose that fits what the player is doing and moves the body
 *        towards it a little every update, so changes look smooth.
 */
class Animator {
public:
    Animator();

    void update(float dt, const Player& player);

    // The pose to draw: the blended pose plus the run cycle when running.
    Pose pose() const;
    float time() const { return m_time; }  // seconds since start, for small idle motions

    // Copies of the whole body left behind while dashing, fading out
    struct Ghost {
        Vec2D position;  // feet, in world pixels
        Pose pose;
        bool facing_left = false;
        float age = 0.0f;  // seconds
    };
    static constexpr float GHOST_LIFE = 0.22f;
    const std::vector<Ghost>& trail() const { return m_trail; }

private:
    Pose m_base;               // blended pose, without the run cycle
    float m_run_phase = 0.0f;  // where the legs are in the run cycle (radians)
    float m_run_weight = 0.0f; // 0 = not running, 1 = run cycle fully on
    float m_time = 0.0f;
    std::vector<Ghost> m_trail;
    int m_steps_since_ghost = 0;
};

}  // namespace stickman

#endif // STICKMAN_STICK_FIGURE_H
