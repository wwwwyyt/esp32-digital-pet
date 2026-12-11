#pragma once

#include <cstdint>

namespace gfx
{
    struct Glyph
    {
        std::uint16_t codepoint;
        std::uint16_t offset;
        std::uint8_t w;
        std::uint8_t h;
        std::int8_t bearing_x;
        std::int8_t bearing_y;
        std::uint8_t advance;
    };

    struct Font
    {
        const Glyph *glyphs;
        std::uint16_t count;
        const std::uint8_t *bits;
        std::uint8_t line_height;
    };
    [[nodiscard]] const Glyph *find_glyph(const Font &font, std::uint16_t codepoint) noexcept;
}
