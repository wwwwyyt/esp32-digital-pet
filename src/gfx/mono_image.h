#pragma once

#include <cstddef>
#include <cstdint>

#if defined(ARDUINO)
#include <pgmspace.h>
#endif

namespace gfx
{
    struct MonoImage
    {
        std::uint16_t w;
        std::uint16_t h;
        std::uint8_t stride;
        const std::uint8_t *bits;
    };

    namespace detail
    {
        inline std::uint8_t read_flash(const std::uint8_t *p) noexcept
        {
#if defined(ARDUINO)
            return pgm_read_byte(p);
#else
            return *p;
#endif
        }
    }

    [[nodiscard]] inline bool pixel(const MonoImage &img, int x, int y) noexcept
    {
        if (static_cast<unsigned>(x) >= static_cast<unsigned>(img.w) ||
            static_cast<unsigned>(y) >= static_cast<unsigned>(img.h))
        {
            return false;
        }
        const std::uint8_t *row = img.bits + static_cast<std::size_t>(y) * img.stride;
        const std::uint8_t byte = detail::read_flash(row + (x >> 3));
        return (byte & (0x80u >> (x & 7))) != 0;
    }
}
