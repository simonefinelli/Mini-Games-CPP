/**
 * @file Renderer.cpp
 * @brief Draws the sky, the parallax scenery, the level, the stickman and the HUD.
 *
 * Colours: a warm orange world, so the blue stickman stands out against it.
 *
 * @author SimoX
 * @date 2026-12-18
 */

#include "Renderer.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include "AsciiFont.h"
#include "Config.h"

namespace {

// Colours (ARGB)
const Color SKY_TOP(0xFFF59A5B);
const Color SKY_HORIZON(0xFFFFE2B3);
const Color SUN(0xFFFFF3D6);
const Color SUN_GLOW(0x30FFF3D6);

const Color EARTH(0xFF6E3620);
const Color EARTH_DARK(0xFF5A2B19);
const Color PLATFORM(0xFF8A4526);
const Color PLATFORM_DARK(0xFF6A321B);
const Color GRASS(0xFFD9692E);
const Color GRASS_LIGHT(0xFFF39350);

const Color STICKMAN(0xFF1E9BFF);       // Portal-style blue
const Color STICKMAN_BACK(0xFF1474C9);  // the limbs on the far side, a bit darker
const Color SPEED_LINE(0xFFFFFFFF);

const Color HUD_TITLE = STICKMAN;
const Color HUD_TEXT(0xFF5A2B19);
const Color HUD_HINT(0xB05A2B19);

constexpr float SPEED_LINES_FROM = Player::WALK_SPEED * 1.1f;  // faster than this shows speed lines

/**
 * Cheap deterministic hash, so the same level always looks the same.
 */
uint32_t hash(int a, uint32_t seed) {
    uint32_t h = static_cast<uint32_t>(a) * 374761393u + seed * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}

// Hash as a number between 0 and 1
float hash01(int a, uint32_t seed) {
    return static_cast<float>(hash(a, seed) & 0xFFFF) / 65535.0f;
}

/**
 * A random height (0..1) every `spacing` pixels, joined by straight lines
 * (sharp, for mountains) or by smooth curves (for hills).
 */
float value_noise(float x, float spacing, uint32_t seed, bool smooth) {
    const float f = x / spacing;
    const int i = static_cast<int>(std::floor(f));
    float t = f - static_cast<float>(i);
    if (smooth) t = t * t * (3.0f - 2.0f * t);
    const float a = hash01(i, seed);
    return a + (hash01(i + 1, seed) - a) * t;
}

}  // namespace

float camera_x(float player_x, const Level& level) {
    const float max_x = std::max(0.0f, level.width_px() - SCREEN_WIDTH);
    return std::clamp(player_x - SCREEN_WIDTH / 2.0f, 0.0f, max_x);
}

Renderer::Renderer(Screen& screen) : m_screen(screen) {}

void Renderer::draw_frame(const Level& level, const Player& player,
                          const stickman::Animator& animator, float alpha) {
    // Draw the player (and the camera that follows him) between the last two
    // physics steps, so movement looks smooth whatever the frame timing
    const Vec2D position = player.interpolated_position(alpha);
    const float cam_x = camera_x(position.get_x(), level);

    draw_sky();
    for (const Scenery& layer : level.scenery()) draw_scenery(layer, cam_x);
    draw_tiles(level, cam_x);
    draw_player(player, animator, position, cam_x);
    draw_hud(player);
}

void Renderer::draw_sky() {
    m_screen.fill_vertical_gradient(0.0f, 0.0f, SCREEN_WIDTH, SCREEN_HEIGHT, SKY_TOP, SKY_HORIZON);

    // The sun stays put (it is "infinitely" far away)
    const Vec2D sun(SCREEN_WIDTH * 0.72f, 200.0f);
    m_screen.fill_circle(sun, 150.0f, SUN_GLOW);
    m_screen.fill_circle(sun, 105.0f, SUN_GLOW);
    m_screen.fill_circle(sun, 64.0f, SUN);
}

/**
 * A layer scrolls by camera_x * factor, so far-away things move slower.
 */
void Renderer::draw_scenery(const Scenery& layer, float cam_x) {
    const float scroll = cam_x * layer.factor;
    switch (layer.kind) {
        case Scenery::Kind::Clouds:    draw_clouds(layer, scroll); break;
        case Scenery::Kind::Mountains:
        case Scenery::Kind::Hills:     draw_ridge(layer, scroll);  break;
        case Scenery::Kind::Trees:     draw_trees(layer, scroll);  break;
    }
}

void Renderer::draw_clouds(const Scenery& layer, float scroll) {
    constexpr float SPACING = 420.0f;
    const Color color(layer.color);

    const int first = static_cast<int>(std::floor((scroll - 300.0f) / SPACING));
    const int last = static_cast<int>(std::floor((scroll + SCREEN_WIDTH + 300.0f) / SPACING));
    for (int i = first; i <= last; i++) {
        const float s = 0.7f + 0.6f * hash01(i, layer.seed + 1);  // size
        const float cx = i * SPACING + hash01(i, layer.seed) * 200.0f - scroll;
        const float cy = 80.0f + hash01(i, layer.seed + 2) * 170.0f;

        // A cloud is a few overlapping puffs on a flat, rounded base
        m_screen.fill_rounded_rect(cx - 70.0f * s, cy - 4.0f * s, 150.0f * s, 30.0f * s, 15.0f * s, color);
        m_screen.fill_circle(Vec2D(cx - 38.0f * s, cy + 2.0f * s), 26.0f * s, color);
        m_screen.fill_circle(Vec2D(cx - 4.0f * s, cy - 14.0f * s), 36.0f * s, color);
        m_screen.fill_circle(Vec2D(cx + 36.0f * s, cy - 2.0f * s), 28.0f * s, color);
        m_screen.fill_circle(Vec2D(cx + 62.0f * s, cy + 8.0f * s), 18.0f * s, color);
    }
}

/**
 * A mountain range (sharp peaks) or rolling hills (smooth), filled down to the
 * bottom of the screen.
 */
void Renderer::draw_ridge(const Scenery& layer, float scroll) {
    constexpr float STEP = 8.0f;  // pixels between outline points
    const bool hills = layer.kind == Scenery::Kind::Hills;

    std::vector<Vec2D> outline;
    outline.emplace_back(-STEP, static_cast<float>(SCREEN_HEIGHT));
    for (float x = -STEP; x <= SCREEN_WIDTH + STEP; x += STEP) {
        const float wx = x + scroll;
        const float n = hills
            ? 0.75f * value_noise(wx, 260.0f, layer.seed, true) + 0.25f * value_noise(wx, 90.0f, layer.seed + 1, true)
            : 0.80f * value_noise(wx, 170.0f, layer.seed, false) + 0.20f * value_noise(wx, 40.0f, layer.seed + 1, false);
        outline.emplace_back(x, layer.base_y - layer.height * n);
    }
    outline.emplace_back(SCREEN_WIDTH + STEP, static_cast<float>(SCREEN_HEIGHT));

    m_screen.fill_polygon(outline, Color(layer.color));
}

/**
 * Pine trees: a trunk and three stacked triangles each. Some spots are left
 * empty so the forest has gaps.
 */
void Renderer::draw_trees(const Scenery& layer, float scroll) {
    constexpr float SPACING = 70.0f;
    const Color color(layer.color);

    const int first = static_cast<int>(std::floor((scroll - 200.0f) / SPACING));
    const int last = static_cast<int>(std::floor((scroll + SCREEN_WIDTH + 200.0f) / SPACING));
    for (int i = first; i <= last; i++) {
        if (hash01(i, layer.seed + 5) < 0.25f) continue;  // a gap

        const float x = i * SPACING + hash01(i, layer.seed) * SPACING * 0.6f - scroll;
        const float h = layer.height * (0.45f + 0.55f * hash01(i, layer.seed + 9));
        const float base = layer.base_y;

        m_screen.fill_rect(x - 3.0f, base - h * 0.30f, 6.0f, h * 0.30f, color);
        for (int k = 0; k < 3; k++) {
            const float bottom = base - h * 0.18f - k * h * 0.24f;
            const float top = bottom - h * 0.42f;
            const float half_width = h * (0.30f - k * 0.06f);
            m_screen.fill_polygon({Vec2D(x - half_width, bottom), Vec2D(x + half_width, bottom), Vec2D(x, top)}, color);
        }
    }
}

/**
 * Ground tiles are drawn as earth with a few pebbles, platforms as rounded
 * slabs, and every run of tiles with open sky above gets a grassy top.
 */
void Renderer::draw_tiles(const Level& level, float cam_x) {
    constexpr float T = static_cast<float>(TILE_SIZE);
    const int first_col = static_cast<int>(std::floor(cam_x / T)) - 1;
    const int last_col = static_cast<int>(std::floor((cam_x + SCREEN_WIDTH) / T)) + 1;

    auto is_surface = [&](int c, int r) {
        return level.at(c, r) != Tile::Empty and level.at(c, r - 1) == Tile::Empty;
    };

    // Ground: earth and pebbles
    for (int r = 0; r < level.rows(); r++) {
        for (int c = first_col; c <= last_col; c++) {
            if (level.at(c, r) != Tile::Ground) continue;
            const float x = c * T - cam_x;
            const float y = r * T;
            m_screen.fill_rect(x, y, T, T, EARTH);

            const uint32_t h = hash(c * 131 + r, 7);
            if (h % 3 == 0) {
                const float px = x + 8.0f + static_cast<float>(h % 24);
                const float py = y + 16.0f + static_cast<float>((h >> 8) % 18);
                m_screen.fill_circle(Vec2D(px, py), 2.5f + static_cast<float>((h >> 16) % 3), EARTH_DARK);
            }
        }
    }

    // Runs of tiles in a row: platforms, then grassy tops
    for (int r = 0; r < level.rows(); r++) {
        for (int c = first_col; c <= last_col;) {
            if (level.at(c, r) != Tile::Platform) { c++; continue; }
            const int start = c;
            while (c <= last_col and level.at(c, r) == Tile::Platform) c++;
            const float x = start * T - cam_x;
            const float w = (c - start) * T;
            m_screen.fill_rounded_rect(x, r * T + 6.0f, w, T - 6.0f, 12.0f, PLATFORM_DARK);
            m_screen.fill_rounded_rect(x, r * T, w, T - 8.0f, 12.0f, PLATFORM);
        }

        for (int c = first_col; c <= last_col;) {
            if (!is_surface(c, r)) { c++; continue; }
            const int start = c;
            while (c <= last_col and is_surface(c, r)) c++;
            const float x = start * T - cam_x;
            const float w = (c - start) * T;
            m_screen.fill_rounded_rect(x - 3.0f, r * T - 5.0f, w + 6.0f, 18.0f, 9.0f, GRASS);
            m_screen.fill_rounded_rect(x + 2.0f, r * T - 4.0f, w - 4.0f, 5.0f, 2.5f, GRASS_LIGHT);
        }
    }
}

void Renderer::draw_body(const stickman::Body& b, const Color& front, const Color& back) {
    using namespace stickman;

    // Far-side limbs first, so the near-side ones are drawn on top
    m_screen.draw_thick_line(b.shoulder, b.back_elbow, LIMB_STROKE, back);
    m_screen.draw_thick_line(b.back_elbow, b.back_hand, LIMB_STROKE, back);
    m_screen.draw_thick_line(b.hip, b.back_knee, LIMB_STROKE, back);
    m_screen.draw_thick_line(b.back_knee, b.back_foot, LIMB_STROKE, back);

    m_screen.draw_thick_line(b.hip, b.neck, LIMB_STROKE, front);
    m_screen.draw_ring(b.head, HEAD_RADIUS, HEAD_STROKE, front);

    m_screen.draw_thick_line(b.hip, b.front_knee, LIMB_STROKE, front);
    m_screen.draw_thick_line(b.front_knee, b.front_foot, LIMB_STROKE, front);
    m_screen.draw_thick_line(b.shoulder, b.front_elbow, LIMB_STROKE, front);
    m_screen.draw_thick_line(b.front_elbow, b.front_hand, LIMB_STROKE, front);
}

void Renderer::draw_player(const Player& player, const stickman::Animator& animator,
                           const Vec2D& position, float cam_x) {
    using namespace stickman;

    // Dash trail: whole-body ghosts, oldest (faintest) first
    for (const Animator::Ghost& g : animator.trail()) {
        Color c = STICKMAN;
        c.set_alpha(static_cast<uint8_t>(120.0f * (1.0f - g.age / Animator::GHOST_LIFE)));
        const Vec2D ghost_feet(g.position.get_x() - cam_x, g.position.get_y());
        draw_body(layout(g.pose, ghost_feet, g.facing_left), c, c);
    }

    const Vec2D feet(position.get_x() - cam_x, position.get_y());
    const Body b = layout(animator.pose(), feet, player.facing_left());

    // Speed lines behind him when he is fast
    const float speed = std::fabs(player.velocity().get_x());
    const bool dashing = player.is_dashing();
    if (dashing or (player.on_ground() and speed > SPEED_LINES_FROM)) {
        const float strength = dashing ? 1.0f
            : std::min(1.0f, (speed - SPEED_LINES_FROM) / (Player::RUN_SPEED - SPEED_LINES_FROM));

        const float back = player.facing_left() ? 1.0f : -1.0f;
        const float heights[] = {-30.0f, -6.0f, 18.0f};
        for (int k = 0; k < 3; k++) {
            const float flicker = 0.5f + 0.5f * std::sin(animator.time() * 23.0f + k * 2.1f);
            const float start = 28.0f + 10.0f * k;
            const float length = (30.0f + 40.0f * flicker) * strength;
            Color c = SPEED_LINE;
            c.set_alpha(static_cast<uint8_t>(150.0f * strength));
            const Vec2D p0(b.hip.get_x() + back * start, b.hip.get_y() + heights[k]);
            m_screen.draw_thick_line(p0, p0 + Vec2D(back * length, 0.0f), 3.0f, c);
        }
    }

    draw_body(b, STICKMAN, STICKMAN_BACK);
}

void Renderer::draw_hud(const Player& player) {
    const int metres = static_cast<int>(player.position().get_x()) / TILE_SIZE;
    const std::string distance_text = "DISTANCE " + std::to_string(metres) + " m";
    constexpr int MARGIN = 28;

    m_screen.draw_text("STICKMAN", MARGIN, 24, HUD_TITLE, 4);
    m_screen.draw_text(distance_text,
                       SCREEN_WIDTH - MARGIN - static_cast<int>(distance_text.size()) * AsciiFont::GLYPH_WIDTH * 3,
                       28, HUD_TEXT, 3);
    m_screen.draw_text("ARROWS/A-D move   SPACE/W jump   SHIFT run   TAP TWICE dash   ESC quit",
                       MARGIN, 70, HUD_HINT, 2);
}
