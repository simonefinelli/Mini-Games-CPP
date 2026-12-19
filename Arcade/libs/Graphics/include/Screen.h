/**
 * @file Screen.cpp
 * @brief The Screen class is the principal game windows manager.
 * @author SimoX
 * @date 2024-10-24
 */
#ifndef GRAPHICS_SCREEN_H
#define GRAPHICS_SCREEN_H

#include <SDL2/SDL.h>
#include <stdint.h>
#include <string>
#include <vector>
#include "AsciiFont.h"
#include "Circle2D.h"
#include "Color.h"
#include "Line2D.h"
#include "Rectangle2D.h"
#include "ScreenBuffer.h"
#include "Triangle2D.h"
#include "Vec2D.h"

class Vec2D;
struct SDL_Window;
struct SDL_Surface;

class Screen {
public:
    // Constructors ========================================================= //     
    Screen();

    // Instance methods ===================================================== //
    SDL_Window* init(uint32_t w, uint32_t h, uint32_t mag);
    void swap_screens(); // for double-buffering

    inline void set_clear_color(const Color& clr_color) {m_clear_color = clr_color;}
    inline uint32_t width() const {return m_width;}
    inline uint32_t height() const {return m_height;}

    // Draw methods go here
    void draw(int x, int y, const Color& color);
    void draw(const Vec2D& point, const Color& color);
    void draw(const Line2D& line, const Color& color);
    void draw(const Triangle2D& triangle, const Color& color, bool fill=false, const Color& fill_color=Color::White());
    void draw(const Rectangle2D& rectangle, const Color& color, bool fill=false, const Color& fill_color=Color::White());
    void draw(const Circle2D& circle, const Color& color, bool fill=false, const Color& fill_color=Color::White());

    // ASCII text, drawn with the built-in AsciiFont (x, y = top-left pixel).
    // scale enlarges every font pixel to a scale x scale block.
    void draw_glyph(char c, int x, int y, const Color& color, int scale=1);
    void draw_text(const std::string& text, int x, int y, const Color& color, int scale=1);

    // Smooth (anti-aliased) shapes. Coordinates are in pixels and may be
    // fractional; the colour's alpha channel is respected.
    void fill_rect(float x, float y, float w, float h, const Color& color);
    void fill_vertical_gradient(float x, float y, float w, float h, const Color& top, const Color& bottom);
    void draw_thick_line(const Vec2D& p0, const Vec2D& p1, float thickness, const Color& color);  // round ends
    void fill_circle(const Vec2D& center, float radius, const Color& color);
    void draw_ring(const Vec2D& center, float radius, float thickness, const Color& color);  // radius = middle of the stroke
    void fill_rounded_rect(float x, float y, float w, float h, float corner_radius, const Color& color);
    void fill_polygon(const std::vector<Vec2D>& points, const Color& color);

    // Destructor =========================================================== //
    ~Screen();
    
private:
    // Instance variables =================================================== //
    uint32_t m_width;
    uint32_t m_height;

    Color m_clear_color;  // to clear every frame
    ScreenBuffer m_back_buffer;  // for dobule-buffering 

    SDL_Window* m_window_ptr;
    SDL_Surface* m_window_surface_ptr;

    // Constructors ========================================================= //

    // Copy Constructor
    Screen(const Screen& other_screen); // copy constructor NOT allowed to be used from anyone
    
    // Instance methods ===================================================== //
    void fill_poly(const std::vector<Vec2D>& points, const Color& color);
    void clear_screen();

    // Operator overloading ================================================= //

    // Assignment Operator
    Screen& operator=(const Screen& screen)=default; // NOT allowed

};

#endif // GRAPHICS_SCREEN_H