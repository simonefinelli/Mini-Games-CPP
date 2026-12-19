/**
 * @file Renderer.h
 * @brief Draws the sky, the parallax scenery, the level, the stickman and the HUD.
 * @author SimoX
 * @date 2026-12-18
 */

#ifndef STICKMAN_RENDERER_H
#define STICKMAN_RENDERER_H

#include "Level.h"
#include "Player.h"
#include "Screen.h"
#include "StickFigure.h"

// Left edge of the view in world pixels: keeps the player centred, clamped to the level.
float camera_x(float player_x, const Level& level);

class Renderer {
public:
    explicit Renderer(Screen& screen);

    // alpha (0..1): how far real time is between the last two physics steps
    void draw_frame(const Level& level, const Player& player,
                    const stickman::Animator& animator, float alpha);

private:
    void draw_sky();
    void draw_scenery(const Scenery& layer, float camera_x);
    void draw_clouds(const Scenery& layer, float scroll);
    void draw_ridge(const Scenery& layer, float scroll);
    void draw_trees(const Scenery& layer, float scroll);
    void draw_tiles(const Level& level, float camera_x);
    void draw_body(const stickman::Body& body, const Color& front, const Color& back);
    void draw_player(const Player& player, const stickman::Animator& animator,
                     const Vec2D& position, float camera_x);
    void draw_hud(const Player& player);

    Screen& m_screen;
};

#endif // STICKMAN_RENDERER_H
