/**
 * @file ScreenBuffer.h
 * @brief A screen buffer class rappresents a buffer that can be applied to the SDL screen
 * @author SimoX
 * @date 2024-10-24
 */

#ifndef GRAPHICS_SCREEN_BUFFER_H
#define GRAPHICS_SCREEN_BUFFER_H

#include <SDL2/SDL.h>
#include <stdint.h>
#include <iostream>
#include "Color.h"

class Color;
// struct SDL_surface;  // a SDL surface can be view as a big pixel buffer

/**
 * //todo
 */
class ScreenBuffer {
public:
    // Constructors ========================================================= //
    ScreenBuffer();
    ScreenBuffer(const ScreenBuffer& screen_buff); // copy constructor

    // Instance methods ===================================================== //
    void init(uint32_t width, uint32_t height, bool alpha_channel=true);
    inline SDL_Surface* get_surface() {return m_surface_ptr;}
    void clear_surface(const Color& c=Color::Black());
    void set_pixel(const Color& c, int x, int y);

    // Fast paths for the ARGB8888 surface created by init(). Out-of-surface
    // pixels are clipped. argb's alpha channel is respected (alpha blending).
    void blend_pixel(uint32_t argb, float coverage, int x, int y);  // coverage 0..1 scales the alpha
    void fill_span(uint32_t argb, int y, int x_begin, int x_end);   // pixels [x_begin, x_end)
    inline int width() const {return m_surface_ptr ? m_surface_ptr->w : 0;}
    inline int height() const {return m_surface_ptr ? m_surface_ptr->h : 0;}

    // Operator overloading ================================================= //
    ScreenBuffer& operator=(const ScreenBuffer& ScreenBuffer);

    // Destructor =========================================================== //
    ~ScreenBuffer();

private:
    // Instance variables =================================================== //
    SDL_Surface* m_surface_ptr;
    size_t m_surface_area;

    // Instance methods ===================================================== //
    size_t get_index(int row, int col);
};

#endif // GRAPHICS_SCREEN_BUFFER_H