#pragma once

namespace sky
{
    struct Rgb
    {
        float r, g, b;
    };

    struct Atmosphere
    {
        float sun_elevation_deg = 30.0f;
        float turbidity = 1.0f;
    };
    [[nodiscard]] Rgb radiance(float view_elevation_deg, const Atmosphere &a) noexcept;
    [[nodiscard]] Rgb encode(Rgb linear, float exposure = 1.0f) noexcept;
}
