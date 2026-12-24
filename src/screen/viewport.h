#pragma once

#include <cstdint>

namespace screen
{
    struct ViewPosition
    {
        std::int16_t x = 0;
        std::int16_t y = 0;
    };

    constexpr std::int16_t clamp_view_axis(std::int16_t value,
                                           std::int16_t screen_size,
                                           std::int16_t view_size) noexcept
    {
        const std::int32_t max = static_cast<std::int32_t>(screen_size) - view_size;
        if (max < 0 || value < 0)
            return 0;
        if (value > max)
            return static_cast<std::int16_t>(max);
        return value;
    }

    constexpr ViewPosition centered_view_position(std::int16_t screen_width,
                                                 std::int16_t screen_height,
                                                 std::int16_t view_width,
                                                 std::int16_t view_height) noexcept
    {
        return {
            clamp_view_axis(static_cast<std::int16_t>(
                                (static_cast<std::int32_t>(screen_width) - view_width) / 2),
                            screen_width, view_width),
            clamp_view_axis(static_cast<std::int16_t>(
                                (static_cast<std::int32_t>(screen_height) - view_height) / 2),
                            screen_height, view_height),
        };
    }

    constexpr ViewPosition clamped_view_position(std::int16_t x,
                                                std::int16_t y,
                                                std::int16_t screen_width,
                                                std::int16_t screen_height,
                                                std::int16_t view_width,
                                                std::int16_t view_height) noexcept
    {
        return {
            clamp_view_axis(x, screen_width, view_width),
            clamp_view_axis(y, screen_height, view_height),
        };
    }
}
