#include "renderer.h"

namespace sky
{
    namespace
    {
        constexpr std::uint8_t kBayer[4][4] = {
            {0, 8, 2, 10},
            {12, 4, 14, 6},
            {3, 11, 1, 9},
            {15, 7, 13, 5},
        };

        inline std::uint8_t clamp_u8(int v) noexcept
        {
            return static_cast<std::uint8_t>(v < 0 ? 0 : (v > 255 ? 255 : v));
        }

        inline std::uint16_t pack565(const Rgb8 &c, int d) noexcept
        {
            const int r = clamp_u8(c.r + (d >> 1)) >> 3;
            const int g = clamp_u8(c.g + (d >> 2)) >> 2;
            const int b = clamp_u8(c.b + (d >> 1)) >> 3;
            return static_cast<std::uint16_t>((r << 11) | (g << 5) | b);
        }
    }

    void Renderer::set_viewport(int width, int height,
                                float elev_bottom_deg, float elev_top_deg) noexcept
    {
        width_ = width;
        height_ = height;
        elev_bottom_ = elev_bottom_deg;
        elev_top_ = elev_top_deg;
        build_lut();
    }

    void Renderer::set_sun(const Atmosphere &a, float exposure) noexcept
    {
        atm_ = a;
        exposure_ = exposure;
        build_lut();
    }

    void Renderer::build_lut() noexcept
    {
        for (int i = 0; i < kLutSize; ++i)
        {
            const float t = static_cast<float>(i) / static_cast<float>(kLutSize - 1);
            const float elev = elev_bottom_ + t * (elev_top_ - elev_bottom_);
            const Rgb c = encode(radiance(elev, atm_), exposure_);
            lut_[i] = Rgb8{
                clamp_u8(static_cast<int>(c.r * 255.0f + 0.5f)),
                clamp_u8(static_cast<int>(c.g * 255.0f + 0.5f)),
                clamp_u8(static_cast<int>(c.b * 255.0f + 0.5f)),
            };
        }
    }

    void Renderer::render_band(int y0, int rows) noexcept
    {
        if (width_ <= 0 || height_ <= 1 || rows <= 0)
            return;
        if (rows > kBandRows)
            rows = kBandRows;
        const int denom = height_ - 1;

        for (int i = 0; i < rows; ++i)
        {
            const int y = y0 + i;
            if (y < 0 || y >= height_)
                break;
            const int t256 = (denom - y) * 256 / denom;
            int pos = t256 * (kLutSize - 1) / 256;
            const int frac = t256 * (kLutSize - 1) - pos * 256;
            int nxt = pos + 1;
            if (nxt > kLutSize - 1)
                nxt = kLutSize - 1;
            const Rgb8 &a = lut_[pos];
            const Rgb8 &b = lut_[nxt];
            const Rgb8 c = Rgb8{
                static_cast<std::uint8_t>(a.r + ((b.r - a.r) * frac + 127) / 255),
                static_cast<std::uint8_t>(a.g + ((b.g - a.g) * frac + 127) / 255),
                static_cast<std::uint8_t>(a.b + ((b.b - a.b) * frac + 127) / 255),
            };
            const std::uint8_t *brow = kBayer[y & 3];
            std::uint16_t row_px[4];
            for (int k = 0; k < 4; ++k)
                row_px[k] = pack565(c, brow[k]);
            std::uint16_t *dst = band_.data() + i * width_;
            for (int x = 0; x < width_; ++x)
                dst[x] = row_px[x & 3];
        }
    }
}
