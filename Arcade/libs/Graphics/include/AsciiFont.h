/**
 * @file AsciiFont.h
 * @brief Built-in 6x8 bitmap font for printable ASCII characters (32-126).
 *
 * The glyphs are drawn as readable pixel art in AsciiFont.cpp, so they can be
 * tweaked by hand and no external font file is needed.
 *
 * Each glyph is 8 rows tall. In every row, bit 5 is the leftmost pixel and
 * bit 0 the rightmost one. Most characters leave the last column empty as
 * spacing, while line characters (such as '-', '=' and '_') fill the whole
 * cell so they join with their neighbours.
 *
 * @author SimoX
 * @date 2026-12-18
 */

#ifndef GRAPHICS_ASCII_FONT_H
#define GRAPHICS_ASCII_FONT_H

#include <array>
#include <cstdint>

class AsciiFont {
public:
    static constexpr int GLYPH_WIDTH = 6;
    static constexpr int GLYPH_HEIGHT = 8;

    using Glyph = std::array<uint8_t, GLYPH_HEIGHT>;

    // Returns the glyph for c; characters outside 32-126 map to a hollow box.
    static const Glyph& glyph(char c);

    // True if the pixel (x, y) of the glyph for c is set.
    static bool pixel(char c, int x, int y);
};

#endif // GRAPHICS_ASCII_FONT_H
