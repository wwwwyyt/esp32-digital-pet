#include "gfx/blit.h"

#include <cstddef>

#include "gfx/mono_image.h"

namespace gfx
{
    std::uint32_t blit_mask(std::uint16_t *frame, int fw, int fh,
                            int x, int y, int w, int h, int stride,
                            const std::uint8_t *bits, std::uint16_t color,
                            int scale) noexcept
    {
        if (frame == nullptr || bits == nullptr)
            return 0;
        if (w <= 0 || h <= 0 || stride <= 0 || scale <= 0)
            return 0;
        std::uint32_t written = 0;

        for (int sy = 0; sy < h; ++sy)
        {
            const std::uint8_t *row = bits + static_cast<std::ptrdiff_t>(sy) * stride;
            const int dy0 = y + sy * scale;
            if (dy0 + scale <= 0 || dy0 >= fh)
                continue;

            for (int sx = 0; sx < w; ++sx)
            {
                const std::uint8_t byte = detail::read_flash(row + (sx >> 3));
                if ((byte & (0x80u >> (sx & 7))) == 0)
                    continue;
                const int dx0 = x + sx * scale;
                if (dx0 + scale <= 0 || dx0 >= fw)
                    continue;

                for (int oy = 0; oy < scale; ++oy)
                {
                    const int dy = dy0 + oy;
                    if (dy < 0 || dy >= fh)
                        continue;
                    std::uint16_t *dst = frame + static_cast<std::ptrdiff_t>(dy) * fw;
                    for (int ox = 0; ox < scale; ++ox)
                    {
                        const int dx = dx0 + ox;
                        if (dx < 0 || dx >= fw)
                            continue;
                        dst[dx] = color;
                        ++written;
                    }
                }
            }
        }
        return written;
    }
}
