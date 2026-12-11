#pragma once

#include <cstdint>

namespace gfx
{
    namespace ease
    {
        enum class Curve : std::uint8_t
        {
            linear,
            sine_in,
            sine_out,
            sine_in_out,
            quad_in,
            quad_out,
            quad_in_out,
            cubic_in_out,
            trapezoid,
            step,
        };
        [[nodiscard]] float apply(Curve c, float t) noexcept;
        inline constexpr float kDefaultRamp = 0.25f;
        [[nodiscard]] float trapezoid(float t, float ramp = kDefaultRamp) noexcept;
        [[nodiscard]] float pingpong(float phase) noexcept;
    }
}
