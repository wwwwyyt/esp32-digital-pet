#pragma once

#include <array>
#include <cstdint>

#include "atmosphere.h"

namespace sky
{
    inline constexpr int kMaxWidth = 160;
    inline constexpr int kBandRows = 8;
    inline constexpr int kLutSize = 64;

    struct Rgb8
    {
        std::uint8_t r, g, b;
    };

    class Renderer
    {
    public:
        void set_viewport(int width, int height,
                          float elev_bottom_deg, float elev_top_deg) noexcept;
        void set_sun(const Atmosphere &a, float exposure = 1.0f) noexcept;
        void render_band(int y0, int rows) noexcept;
        [[nodiscard]] const std::uint16_t *band() const noexcept { return band_.data(); }
        [[nodiscard]] int width() const noexcept { return width_; }
        [[nodiscard]] int band_rows() const noexcept { return kBandRows; }

    private:
        void build_lut() noexcept;
        std::array<Rgb8, kLutSize> lut_{};
        std::array<std::uint16_t, kMaxWidth * kBandRows> band_{};
        Atmosphere atm_{};
        float exposure_ = 1.0f;
        int width_ = 0;
        int height_ = 0;
        float elev_bottom_ = 0.0f;
        float elev_top_ = 90.0f;
    };
}
