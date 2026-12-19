/**
 * @file ScreenBuffer.cpp
 * @brief A screen buffer class rappresents a buffer that can be applied to the SDL screen
 * @author SimoX
 * @date 2024-10-24
 */
#include <algorithm>
#include <stdexcept>
#include "ScreenBuffer.h"

// ========================================================================== //
// Public interface                                                           //
// ========================================================================== //

// Constructors ============================================================= //
ScreenBuffer::ScreenBuffer() : m_surface_ptr(nullptr), m_surface_area(0) {}

// Copy constructor
ScreenBuffer::ScreenBuffer(const ScreenBuffer& screen_buff) { 
    m_surface_ptr = SDL_CreateRGBSurfaceWithFormat(
        0,
        screen_buff.m_surface_ptr->w,
        screen_buff.m_surface_ptr->h,
        0,
        screen_buff.m_surface_ptr->format->format
    );

    if (!m_surface_ptr) {
        std::cerr << "Error: Failed to create RGBA surface: " << SDL_GetError() << std::endl;
        SDL_Quit();
        exit(1);
    }

    SDL_BlitSurface(screen_buff.m_surface_ptr, nullptr, m_surface_ptr, nullptr);  // copy all the pixels
} 


// Instance methods ========================================================= //

void ScreenBuffer::init(uint32_t width, uint32_t height, bool alpha_channel) {
    //m_surface_ptr = SDL_CreateRGBSurfaceWithFormat(0, width, height, 0, format);

    if (alpha_channel) {
        m_surface_ptr = SDL_CreateRGBSurface(
            0,
            width,
            height,
            32,
            0x00FF0000,  // R mask
            0x0000FF00,  // G mask
            0x000000FF,  // B mask
            0xFF000000   // A mask
        ); 
    } else {
        m_surface_ptr = SDL_CreateRGBSurface(0, width, height, 32, 0, 0, 0, 0);
    }

    if (!m_surface_ptr) {
        std::cerr << "Error: Failed to create RGBA surface: " << SDL_GetError() << std::endl;
        SDL_Quit();
        exit(1);
    }

    SDL_PixelFormat* pixel_format_ptr = m_surface_ptr->format;
    std::cout << "The RGBA surface pixel format is: "
              << SDL_GetPixelFormatName(pixel_format_ptr->format) << std::endl;  // SDL_PIXELFORMAT_ARGB8888

    clear_surface();

    // Update area size
    m_surface_area = m_surface_ptr->w * m_surface_ptr->h;
}

void ScreenBuffer::clear_surface(const Color& c) {
    if (m_surface_ptr) {
        SDL_FillRect(m_surface_ptr, nullptr, c.get_pixel_color());
    } else {
        throw std::runtime_error("Surface not found!");
    }
}

/**
 * Set the pixel's intensity (color) in a specific location
 * color ARGB
 * x column
 * y row
 */
void ScreenBuffer::set_pixel(const Color& color, int x, int y) {
    // check surface
    if (!m_surface_ptr) throw std::runtime_error("Surface not found!");
    // check boundaries: pixels outside the surface are clipped (not drawn)
    if (!((y >= 0 and y < m_surface_ptr->h) and (x >= 0 and x < m_surface_ptr->w)))
        return;

    // Exclusive access to the surface until Unlock
    if (SDL_MUSTLOCK(m_surface_ptr)) SDL_LockSurface(m_surface_ptr);

    uint32_t* pixels = (uint32_t*)m_surface_ptr->pixels;  // 1D array (buffer)
    
    auto index_position = get_index(y, x);
    if(index_position < m_surface_area) {
        // pixels[index_position] = color.get_pixel_color();
        Color surface_color = Color(pixels[index_position]);  // dest color
        pixels[index_position] = Color::alpha_blending(color, surface_color).get_pixel_color();
    }
    // else
    //     std::cout << "index: " << index_position << " out of area: " << m_surface_area << std::endl;

    if (SDL_MUSTLOCK(m_surface_ptr)) SDL_UnlockSurface(m_surface_ptr);
}

namespace {

/**
 * Blend an ARGB8888 colour over an opaque destination pixel, with alpha 0..255.
 * Red and blue are blended together in one multiplication, green in another.
 */
inline uint32_t blend_argb(uint32_t src, uint32_t alpha, uint32_t dst) {
    if (alpha >= 255) return src | 0xFF000000;
    const uint32_t inv = 255 - alpha;
    const uint32_t rb = (((src & 0x00FF00FF) * alpha + (dst & 0x00FF00FF) * inv) >> 8) & 0x00FF00FF;
    const uint32_t g = (((src & 0x0000FF00) * alpha + (dst & 0x0000FF00) * inv) >> 8) & 0x0000FF00;
    return 0xFF000000 | rb | g;
}

}  // namespace

void ScreenBuffer::blend_pixel(uint32_t argb, float coverage, int x, int y) {
    if (!m_surface_ptr) throw std::runtime_error("Surface not found!");
    if (x < 0 or y < 0 or x >= m_surface_ptr->w or y >= m_surface_ptr->h) return;
    if (coverage <= 0.0f) return;

    const uint32_t alpha = static_cast<uint32_t>((argb >> 24) * (coverage >= 1.0f ? 1.0f : coverage) + 0.5f);
    if (alpha == 0) return;

    uint32_t* row = reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(m_surface_ptr->pixels) + y * m_surface_ptr->pitch);
    row[x] = blend_argb(argb, alpha, row[x]);
}

void ScreenBuffer::fill_span(uint32_t argb, int y, int x_begin, int x_end) {
    if (!m_surface_ptr) throw std::runtime_error("Surface not found!");
    if (y < 0 or y >= m_surface_ptr->h) return;
    if (x_begin < 0) x_begin = 0;
    if (x_end > m_surface_ptr->w) x_end = m_surface_ptr->w;
    if (x_begin >= x_end) return;

    uint32_t* row = reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(m_surface_ptr->pixels) + y * m_surface_ptr->pitch);
    const uint32_t alpha = argb >> 24;
    if (alpha == 0) return;
    if (alpha == 255) {
        std::fill(row + x_begin, row + x_end, argb);
    } else {
        for (int x = x_begin; x < x_end; x++) row[x] = blend_argb(argb, alpha, row[x]);
    }
}

// Operator overloading ===================================================== //
ScreenBuffer& ScreenBuffer::operator=(const ScreenBuffer& screen_buff) {
    if (this == &screen_buff) return *this;

    if (m_surface_ptr) {
        SDL_FreeSurface(m_surface_ptr);
        m_surface_ptr = nullptr;
    }

    if (screen_buff.m_surface_ptr != nullptr) {
        m_surface_ptr = SDL_CreateRGBSurfaceWithFormat(
            0,
            screen_buff.m_surface_ptr->w,
            screen_buff.m_surface_ptr->h,
            0,
            screen_buff.m_surface_ptr->format->format
        );

        if (!m_surface_ptr) {
            std::cerr << "Error: Failed to create RGBA surface: " << SDL_GetError() << std::endl;
            SDL_Quit();
            exit(1);
        }

        SDL_BlitSurface(screen_buff.m_surface_ptr, nullptr, m_surface_ptr, nullptr);  // copy all the pixels
    }
    
    return *this;
}

// Destructor =============================================================== //
ScreenBuffer::~ScreenBuffer() {
    if (m_surface_ptr) SDL_FreeSurface(m_surface_ptr);
}

// ========================================================================== //
// Private interface                                                          //
// ========================================================================== //

// Instance methods ========================================================= //

/**
 * Transform 2D index in 1D index
 */
size_t ScreenBuffer::get_index(int row, int col) {
    if (!m_surface_ptr) throw std::runtime_error("Surface not found!");

    return m_surface_ptr->w * row + col;
}