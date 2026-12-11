#include "gfx/font.h"

namespace gfx
{
    const Glyph *find_glyph(const Font &font, std::uint16_t codepoint) noexcept
    {
        if (font.glyphs == nullptr || font.count == 0)
            return nullptr;
        std::uint16_t lo = 0;
        std::uint16_t hi = font.count;

        while (lo < hi)
        {
            const std::uint16_t mid = static_cast<std::uint16_t>(lo + (hi - lo) / 2);
            const Glyph &g = font.glyphs[mid];
            if (g.codepoint == codepoint)
                return &g;
            if (g.codepoint < codepoint)
                lo = static_cast<std::uint16_t>(mid + 1);
            else
                hi = mid;
        }
        return nullptr;
    }
}
