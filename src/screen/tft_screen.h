#pragma once

#include <cstdint>

namespace screen
{
    class TftScreen
    {
    public:
        void init(std::uint8_t rotation = 1) noexcept;
        [[nodiscard]] std::int16_t width() const noexcept;
        [[nodiscard]] std::int16_t height() const noexcept;
        [[nodiscard]] std::int16_t view_width() const noexcept;
        [[nodiscard]] std::int16_t view_height() const noexcept;
        [[nodiscard]] std::int16_t view_x() const noexcept;
        [[nodiscard]] std::int16_t view_y() const noexcept;
        void set_view_position(std::int16_t x, std::int16_t y) noexcept;
        void push_band(std::int16_t y, std::int16_t h,
                       const std::uint16_t *rgb565) noexcept;
        void sleep() noexcept;
    };
}
