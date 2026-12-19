/**
 * @file Screen.cpp
 * @brief The Screen class is the principal game windows manager.
 * @author SimoX
 * @date 2024-10-24
 */

#include <cmath>
#include <algorithm>
#include "Screen.h"
#include "graphics_utils.h"

// ========================================================================== //
// Public interface                                                           //
// ========================================================================== //

// Constructors ============================================================= //

// Default Constructor
Screen::Screen() : m_width(0), m_height(0), m_window_ptr(nullptr), m_window_surface_ptr(nullptr)  {}


// Instance methods ========================================================= //

SDL_Window* Screen::init(uint32_t w, uint32_t h, uint32_t magnification) {
    // Init SDL library
    if (SDL_Init(SDL_INIT_VIDEO)) {
        std::cerr << "Error - SDL could not initialize: " << SDL_GetError() << std::endl;
        return nullptr;
    }

    // Set width and height
    m_width = w;
    m_height = h;

    // SDL Window creation
    m_window_ptr = SDL_CreateWindow(
        "ARCADE",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        m_width * magnification,
        m_height * magnification,
        SDL_WINDOW_SHOWN
    );
    if (!m_window_ptr) {
        std::cerr << "Error - Could not create the window: " << SDL_GetError() <<  std::endl;
        SDL_Quit();
        return nullptr;
    }

    // Create a surface for the main window
    m_window_surface_ptr = SDL_GetWindowSurface(m_window_ptr);
    if (!m_window_surface_ptr) {
        std::cerr << "Error: Failed to create SDL Window Surface: " << SDL_GetError() << std::endl;
        SDL_DestroyWindow(m_window_ptr);
        m_window_ptr = nullptr;
        SDL_Quit();
        return nullptr;
    }

    // Init ScreenBuffer
    m_back_buffer.init(m_width, m_height);
    
    // Init color class
    Color::init_color_format(m_back_buffer.get_surface()->format);
    m_clear_color = Color::Black();

    // Clear buffer
    m_back_buffer.clear_surface(m_clear_color);

    return m_window_ptr;
}

void Screen::swap_screens() { // for double-buffering
    // Check for window initialization
    if (!m_window_ptr) throw std::runtime_error("Window not initialized!");

    // Clear the current front facing surface (not the back-buffer)
    clear_screen();  

    // Blit the surface of the screen buffer with the main Window and scale to
    // match the magnification of the window
    SDL_BlitScaled(m_back_buffer.get_surface(), nullptr, m_window_surface_ptr, nullptr);

    SDL_UpdateWindowSurface(m_window_ptr);

    m_back_buffer.clear_surface();
}

void Screen::draw(int x, int y, const Color& color) {
    // Check for window initialization
    if (!m_window_ptr) throw std::runtime_error("Window not initialized!");

    m_back_buffer.set_pixel(color, x, y);

}

void Screen::draw(const Vec2D& point, const Color& color) {
    // Check for window initialization
    if (!m_window_ptr) throw std::runtime_error("Window not initialized!");

    m_back_buffer.set_pixel(color, point.get_x(), point.get_y());
}

/**
 * Draw a line using Bresnham's Algorithm 
 */
void Screen::draw(const Line2D& line, const Color& color) {
    // Check for window initialization
    if (!m_window_ptr) throw std::runtime_error("Window not initialized!");

    int dx, dy;

    int x0 = roundf(line.get_p0().get_x());
    int y0 = roundf(line.get_p0().get_y());
    int x1 = roundf(line.get_p1().get_x());
    int y1 = roundf(line.get_p1().get_y());

    dx = x1 - x0;
    dy = y1 - y0;

    signed const char ix((dx > 0) - (dx < 0));  // evaluate to 1 or -1 (depends of which direction the line is)
    signed const char iy((dy > 0) - (dy < 0));

    dx = abs(dx) * 2;  // * 2 to get rid of any floating point math
    dy = abs(dy) * 2;

    // Draw the line
    draw(x0, y0, color); // first point
    if (dx >= dy) {  // go along in the x direction
        int d = dy - dx/2;

        while(x0 != x1) {
            if(d >= 0) {
                d -= dx;
                y0 += iy;
            }

            d += dy;
            x0 += ix;

            draw(x0, y0, color);
        }
    } else {  // go along in y
        int d = dx - dy/2;

        while(y0 != y1) {
            if (d >= 0) {
                d -= dy;
                x0 += ix;
            }

            d += dx;
            y0 += iy;

            draw(x0, y0, color);
        }
    }

}

void Screen::draw(const Triangle2D& triangle, const Color& color, bool fill, const Color& fill_color) {

    if (fill) fill_poly(triangle.get_points(), fill_color);
    
    // Check for window initialization
    if (!m_window_ptr) throw std::runtime_error("Window not initialized!");

    Line2D p0p1 = Line2D(triangle.get_p0(), triangle.get_p1());
    Line2D p1p2 = Line2D(triangle.get_p1(), triangle.get_p2());
    Line2D p2p0 = Line2D(triangle.get_p2(), triangle.get_p0());

    draw(p0p1, color);
    draw(p1p2, color);
    draw(p2p0, color);

    
}

void Screen::draw(const Rectangle2D& rectangle, const Color& color, bool fill, const Color& fill_color) {
    // Check for window initialization
    if (!m_window_ptr) throw std::runtime_error("Window not initialized!");

    std::vector<Vec2D> points = rectangle.get_points();

    if (fill) fill_poly(points, fill_color);

    Line2D p0p1 = Line2D(points[0], points[1]);
    Line2D p0p2 = Line2D(points[1], points[2]);
    Line2D p1p3 = Line2D(points[2], points[3]);
    Line2D p2p3 = Line2D(points[3], points[0]);

    draw(p0p1, color);
    draw(p0p2, color);
    draw(p1p3, color);
    draw(p2p3, color);
}

void Screen::draw(const Circle2D& circle, const Color& color, bool fill, const Color& fill_color) {
    // Check for window initialization
    if (!m_window_ptr) throw std::runtime_error("Window not initialized!");

    std::vector<Vec2D> circle_points;  // for poly fill
    std::vector<Line2D> lines;         // for poly fill

    unsigned number_of_segments = calculate_number_of_segments(circle.get_radius());
    
    float angle = (static_cast<float>(M_PI) * 2.0f) / static_cast<float>(number_of_segments);

    Vec2D p0 = Vec2D(circle.get_center_point().get_x() + circle.get_radius(), 
                     circle.get_center_point().get_y());
    Vec2D p1 = p0;
    Line2D next_line;

    for (unsigned i=0; i < number_of_segments; i++) {
        p1.rotate(angle, circle.get_center_point());
        next_line.set_p0(p0);
        next_line.set_p1(p1);

        lines.push_back(next_line);
        circle_points.push_back(p0);

        p0 = p1;
    }

    if (fill) fill_poly(circle_points, fill_color);

    // Draw the perimeter
    for (const Line2D& line : lines) draw(line, color);
}

/**
 * Draw a single character with the built-in AsciiFont.
 * Only the lit pixels are drawn, so whatever is behind the glyph stays visible.
 * x, y are the pixel coordinates of the glyph's top-left corner; scale enlarges
 * every font pixel to a scale x scale block.
 */
void Screen::draw_glyph(char c, int x, int y, const Color& color, int scale) {
    // Check for window initialization
    if (!m_window_ptr) throw std::runtime_error("Window not initialized!");

    const AsciiFont::Glyph& glyph = AsciiFont::glyph(c);
    for (int row = 0; row < AsciiFont::GLYPH_HEIGHT; row++) {
        if (glyph[row] == 0) continue;
        for (int col = 0; col < AsciiFont::GLYPH_WIDTH; col++) {
            if (!((glyph[row] >> (AsciiFont::GLYPH_WIDTH - 1 - col)) & 1)) continue;
            if (scale <= 1) {
                m_back_buffer.set_pixel(color, x + col, y + row);
            } else {
                for (int dy = 0; dy < scale; dy++)
                    m_back_buffer.fill_span(color.get_pixel_color(), y + row * scale + dy,
                                            x + col * scale, x + (col + 1) * scale);
            }
        }
    }
}

/**
 * Draw a line of text, one glyph after the other (no line wrapping).
 */
void Screen::draw_text(const std::string& text, int x, int y, const Color& color, int scale) {
    const int step = AsciiFont::GLYPH_WIDTH * std::max(1, scale);
    for (char c : text) {
        if (c != ' ') draw_glyph(c, x, y, color, scale);
        x += step;
    }
}

// Smooth shapes ============================================================ //
//
// The anti-aliased shapes below work out, for every pixel near the shape, how
// much of the pixel the shape covers (0..1) and blend the colour by that much.
// For round shapes the coverage comes from the distance between the pixel's
// centre and the shape's edge: a pixel whose centre sits exactly on the edge
// is half covered.

namespace {

inline float clamp01(float v) { return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v); }

// Pixel range [begin, end) touched by the interval [lo, hi], clipped to [0, size)
inline void pixel_range(float lo, float hi, int size, int& begin, int& end) {
    begin = std::max(0, static_cast<int>(std::floor(lo)));
    end = std::min(size, static_cast<int>(std::floor(hi)) + 1);
}

}  // namespace

void Screen::fill_rect(float x, float y, float w, float h, const Color& color) {
    if (!m_window_ptr) throw std::runtime_error("Window not initialized!");

    const int x0 = static_cast<int>(std::lround(x));
    const int x1 = static_cast<int>(std::lround(x + w));
    const int y0 = std::max(0, static_cast<int>(std::lround(y)));
    const int y1 = std::min(static_cast<int>(m_height), static_cast<int>(std::lround(y + h)));

    for (int row = y0; row < y1; row++) m_back_buffer.fill_span(color.get_pixel_color(), row, x0, x1);
}

void Screen::fill_vertical_gradient(float x, float y, float w, float h, const Color& top, const Color& bottom) {
    if (!m_window_ptr) throw std::runtime_error("Window not initialized!");
    if (h <= 0.0f) return;

    const uint32_t a = top.get_pixel_color();
    const uint32_t b = bottom.get_pixel_color();
    const int x0 = static_cast<int>(std::lround(x));
    const int x1 = static_cast<int>(std::lround(x + w));
    const int y_start = static_cast<int>(std::lround(y));
    const int y0 = std::max(0, y_start);
    const int y1 = std::min(static_cast<int>(m_height), static_cast<int>(std::lround(y + h)));

    for (int row = y0; row < y1; row++) {
        const float t = clamp01((row - y_start + 0.5f) / h);
        uint32_t out = 0;
        for (int shift = 0; shift <= 24; shift += 8) {
            const float ca = static_cast<float>((a >> shift) & 0xFF);
            const float cb = static_cast<float>((b >> shift) & 0xFF);
            out |= static_cast<uint32_t>(ca + (cb - ca) * t + 0.5f) << shift;
        }
        m_back_buffer.fill_span(out, row, x0, x1);
    }
}

/**
 * A thick line with round ends (a "capsule"): every pixel closer to the segment
 * p0-p1 than thickness/2 is covered.
 */
void Screen::draw_thick_line(const Vec2D& p0, const Vec2D& p1, float thickness, const Color& color) {
    if (!m_window_ptr) throw std::runtime_error("Window not initialized!");

    const float r = thickness * 0.5f;
    const float ax = p0.get_x(), ay = p0.get_y();
    const float dx = p1.get_x() - ax, dy = p1.get_y() - ay;
    const float len2 = dx * dx + dy * dy;
    const uint32_t argb = color.get_pixel_color();

    int x_begin, x_end, y_begin, y_end;
    pixel_range(std::min(ax, ax + dx) - r - 1.0f, std::max(ax, ax + dx) + r + 1.0f, m_width, x_begin, x_end);
    pixel_range(std::min(ay, ay + dy) - r - 1.0f, std::max(ay, ay + dy) + r + 1.0f, m_height, y_begin, y_end);

    for (int py = y_begin; py < y_end; py++) {
        const float cy = py + 0.5f;
        for (int px = x_begin; px < x_end; px++) {
            const float cx = px + 0.5f;
            const float t = len2 > 0.0f ? clamp01(((cx - ax) * dx + (cy - ay) * dy) / len2) : 0.0f;
            const float ex = ax + t * dx - cx;
            const float ey = ay + t * dy - cy;
            const float coverage = clamp01(r - std::sqrt(ex * ex + ey * ey) + 0.5f);
            if (coverage > 0.0f) m_back_buffer.blend_pixel(argb, coverage, px, py);
        }
    }
}

void Screen::fill_circle(const Vec2D& center, float radius, const Color& color) {
    if (!m_window_ptr) throw std::runtime_error("Window not initialized!");

    const float cx0 = center.get_x(), cy0 = center.get_y();
    const uint32_t argb = color.get_pixel_color();

    int x_begin, x_end, y_begin, y_end;
    pixel_range(cx0 - radius - 1.0f, cx0 + radius + 1.0f, m_width, x_begin, x_end);
    pixel_range(cy0 - radius - 1.0f, cy0 + radius + 1.0f, m_height, y_begin, y_end);

    for (int py = y_begin; py < y_end; py++) {
        const float ey = py + 0.5f - cy0;
        for (int px = x_begin; px < x_end; px++) {
            const float ex = px + 0.5f - cx0;
            const float coverage = clamp01(radius - std::sqrt(ex * ex + ey * ey) + 0.5f);
            if (coverage > 0.0f) m_back_buffer.blend_pixel(argb, coverage, px, py);
        }
    }
}

void Screen::draw_ring(const Vec2D& center, float radius, float thickness, const Color& color) {
    if (!m_window_ptr) throw std::runtime_error("Window not initialized!");

    const float cx0 = center.get_x(), cy0 = center.get_y();
    const float half = thickness * 0.5f;
    const float outer = radius + half;
    const uint32_t argb = color.get_pixel_color();

    int x_begin, x_end, y_begin, y_end;
    pixel_range(cx0 - outer - 1.0f, cx0 + outer + 1.0f, m_width, x_begin, x_end);
    pixel_range(cy0 - outer - 1.0f, cy0 + outer + 1.0f, m_height, y_begin, y_end);

    for (int py = y_begin; py < y_end; py++) {
        const float ey = py + 0.5f - cy0;
        for (int px = x_begin; px < x_end; px++) {
            const float ex = px + 0.5f - cx0;
            const float d = std::sqrt(ex * ex + ey * ey);
            const float coverage = clamp01(half - std::fabs(d - radius) + 0.5f);
            if (coverage > 0.0f) m_back_buffer.blend_pixel(argb, coverage, px, py);
        }
    }
}

void Screen::fill_rounded_rect(float x, float y, float w, float h, float corner_radius, const Color& color) {
    if (!m_window_ptr) throw std::runtime_error("Window not initialized!");

    const float rad = std::min(corner_radius, std::min(w, h) * 0.5f);
    const float cx0 = x + w * 0.5f, cy0 = y + h * 0.5f;
    const float inner_hx = w * 0.5f - rad, inner_hy = h * 0.5f - rad;
    const uint32_t argb = color.get_pixel_color();

    int x_begin, x_end, y_begin, y_end;
    pixel_range(x - 1.0f, x + w + 1.0f, m_width, x_begin, x_end);
    pixel_range(y - 1.0f, y + h + 1.0f, m_height, y_begin, y_end);

    for (int py = y_begin; py < y_end; py++) {
        const float qy = std::fabs(py + 0.5f - cy0) - inner_hy;
        for (int px = x_begin; px < x_end; px++) {
            const float qx = std::fabs(px + 0.5f - cx0) - inner_hx;
            // Signed distance to the rounded rectangle (negative inside)
            const float ox = std::max(qx, 0.0f), oy = std::max(qy, 0.0f);
            const float d = std::sqrt(ox * ox + oy * oy) + std::min(std::max(qx, qy), 0.0f) - rad;
            const float coverage = clamp01(0.5f - d);
            if (coverage > 0.0f) m_back_buffer.blend_pixel(argb, coverage, px, py);
        }
    }
}

/**
 * Scan-line polygon fill with anti-aliasing: every pixel row is sampled by
 * SUBSAMPLES scan lines, and the spans between edge crossings add their exact
 * horizontal coverage. Works for any simple polygon (even-odd rule).
 */
void Screen::fill_polygon(const std::vector<Vec2D>& points, const Color& color) {
    if (!m_window_ptr) throw std::runtime_error("Window not initialized!");
    if (points.size() < 3) return;

    constexpr int SUBSAMPLES = 4;
    constexpr float SUB_WEIGHT = 1.0f / SUBSAMPLES;

    float min_x = points[0].get_x(), max_x = min_x;
    float min_y = points[0].get_y(), max_y = min_y;
    for (const Vec2D& p : points) {
        min_x = std::min(min_x, p.get_x()); max_x = std::max(max_x, p.get_x());
        min_y = std::min(min_y, p.get_y()); max_y = std::max(max_y, p.get_y());
    }

    int x_begin, x_end, y_begin, y_end;
    pixel_range(min_x, max_x, m_width, x_begin, x_end);
    pixel_range(min_y, max_y, m_height, y_begin, y_end);
    if (x_begin >= x_end or y_begin >= y_end) return;

    const uint32_t argb = color.get_pixel_color();
    std::vector<float> coverage(x_end - x_begin);
    std::vector<float> crossings;

    // Add weight * (covered part of each pixel) for the span [a, b)
    auto add_span = [&](float a, float b) {
        a = std::max(a, static_cast<float>(x_begin));
        b = std::min(b, static_cast<float>(x_end));
        if (b <= a) return;
        const int ia = static_cast<int>(std::floor(a));
        const int ib = static_cast<int>(std::floor(b));
        if (ia == ib) {
            coverage[ia - x_begin] += (b - a) * SUB_WEIGHT;
            return;
        }
        coverage[ia - x_begin] += (ia + 1 - a) * SUB_WEIGHT;
        for (int i = ia + 1; i < ib; i++) coverage[i - x_begin] += SUB_WEIGHT;
        if (ib < x_end) coverage[ib - x_begin] += (b - ib) * SUB_WEIGHT;
    };

    for (int py = y_begin; py < y_end; py++) {
        std::fill(coverage.begin(), coverage.end(), 0.0f);

        for (int s = 0; s < SUBSAMPLES; s++) {
            const float sy = py + (s + 0.5f) * SUB_WEIGHT;
            crossings.clear();

            size_t j = points.size() - 1;
            for (size_t i = 0; i < points.size(); i++) {
                const float yi = points[i].get_y(), yj = points[j].get_y();
                if ((yi <= sy and yj > sy) or (yj <= sy and yi > sy)) {
                    const float xi = points[i].get_x(), xj = points[j].get_x();
                    crossings.push_back(xi + (sy - yi) / (yj - yi) * (xj - xi));
                }
                j = i;
            }

            std::sort(crossings.begin(), crossings.end());
            for (size_t k = 0; k + 1 < crossings.size(); k += 2) add_span(crossings[k], crossings[k + 1]);
        }

        // Fully covered stretches are filled in one go, edges are blended
        for (int px = x_begin; px < x_end;) {
            const float c = coverage[px - x_begin];
            if (c >= 0.999f) {
                const int run_start = px;
                while (px < x_end and coverage[px - x_begin] >= 0.999f) px++;
                m_back_buffer.fill_span(argb, py, run_start, px);
            } else {
                if (c > 0.001f) m_back_buffer.blend_pixel(argb, c, px, py);
                px++;
            }
        }
    }
}

// Operator overloading ===================================================== //

// Destructor =============================================================== //
Screen::~Screen() {
    if (m_window_ptr) {
        SDL_DestroyWindow(m_window_ptr);
        m_window_ptr = nullptr;
    }
    SDL_Quit();
}
// ========================================================================== //
// Private interface                                                          //
// ========================================================================== //

// Instance methods ========================================================= //

/**
 * This function implements a polygon filling algorithm using the scan-line method.
 */
void Screen::fill_poly(const std::vector<Vec2D>& points, const Color& color) {
    if (points.size() == 0) return;

    // Find the Bounding Box of the polygon (find the max/min for x and y component)
    float top = points[0].get_y();
    float bottom = points[0].get_y();
    float right = points[0].get_x();
    float left = points[0].get_x();

    for (size_t i = 1; i < points.size(); i++) {
        if (points[i].get_y() < top)  // min
            top = points[i].get_y();
        
        if (points[i].get_y() > bottom)  // max
            bottom = points[i].get_y();

        if (points[i].get_x() < left)  // min
            left = points[i].get_x();

        if (points[i].get_x() > right)  // max
            right = points[i].get_x();
    }

    // Go through the polygon (vertically)
    for (int pixel_y = top; pixel_y < bottom; pixel_y++) {
        std::vector<float> node_x_vec;  // intersection points

        // For each pair of consecutive points (points[i] and points[j]), 
        // the function checks if the horizontal scan line (pixel_y) intersects 
        // the edge defined by these two points.
        size_t j = points.size() - 1;
        for (size_t i = 0; i < points.size(); i++) {
            float point_iy = points[i].get_y();
            float point_jy = points[j].get_y();

            // Check if the scanline intersects the edge
            if ((point_iy <= static_cast<float>(pixel_y) && point_jy > static_cast<float>(pixel_y)) || 
                (point_jy <= static_cast<float>(pixel_y) && point_iy > static_cast<float>(pixel_y))) {

                    float denom = point_jy - point_iy;
                    if (is_equal(denom, 0)) continue; // ignore perfectly horizontal edges

                    // Linear interpolation
                    float x = points[i].get_x() + (static_cast<float>(pixel_y) - point_iy) / denom * (points[j].get_x() - points[i].get_x());

                    node_x_vec.push_back(x); // all intersection points (node_x_vec) along the scan line are stored.
            }
            j = i;
        }

        // Sort points in ascending order (to draw a line from left to right)
        std::sort(node_x_vec.begin(), node_x_vec.end(), std::less<>());

        // Draw the line
        if (node_x_vec.size() % 2 != 0) continue; // ensure valid pairs
        for (size_t k = 0; k < node_x_vec.size(); k += 2) {
            if (node_x_vec[k] > right) break;

            // Adjust the fill range to avoid filling the left and right borders
            int start_x = static_cast<int>(std::ceil(node_x_vec[k])); // round up to avoid covering the left border
            int end_x = static_cast<int>(std::floor(node_x_vec[k + 1])); // round down to avoid covering the right border

            // Clamp to the bounding box
            start_x = std::max(start_x, static_cast<int>(left) + 1); // start just after the left border
            end_x = std::min(end_x, static_cast<int>(right) - 1); // stop just before the right border

            // Ensure valid range
            if (start_x <= end_x) {
                for (int pixel_x = start_x; pixel_x <= end_x; pixel_x++) {
                    draw(pixel_x, pixel_y, color);
                }
            }
        }
    }
}

void Screen::clear_screen() {
    // Check for window initialization
    if (!m_window_ptr) throw std::runtime_error("Window not initialized!");  

    SDL_FillRect(m_window_surface_ptr, nullptr, m_clear_color.get_pixel_color());
}