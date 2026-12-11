#pragma once

#include <cstdint>

namespace gfx
{
    std::uint32_t blit_mask(std::uint16_t *frame, int fw, int fh,
                            int x, int y, int w, int h, int stride,
                            const std::uint8_t *bits, std::uint16_t color,
                            int scale = 1) noexcept;
}
