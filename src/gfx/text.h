#pragma once

#include <cstdint>

#include "gfx/font.h"

namespace gfx
{
    enum class Align : std::uint8_t
    {
        left,
        center,
        right,
    };

    struct TextParams
    {
        std::uint16_t color = 0xFFFF;
        std::uint8_t scale = 1;
        Align align = Align::left;
    };

    struct TextMetrics
    {
        int width = 0;
        int height = 0;
        int lines = 0;
    };

    [[nodiscard]] TextMetrics measure_text(const Font &font, const char *utf8,
                                           int scale = 1) noexcept;

    int draw_text(std::uint16_t *frame, int fw, int fh,
                  const Font &font, const char *utf8,
                  int x, int y, const TextParams &params = {}) noexcept;
}
