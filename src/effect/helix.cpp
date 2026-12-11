#include "helix.h"

#include <algorithm>
#include <cmath>

namespace effect
{
    namespace
    {
        constexpr float kTau = 6.2831853071795864f;
        constexpr float kMinWavelength = 6.0f;
        constexpr float kFadeBandRatio = 0.2f;

        inline float clamp01(float v) noexcept
        {
            return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v);
        }

        inline std::uint16_t pack565(int r, int g, int b) noexcept
        {
            return static_cast<std::uint16_t>(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
        }

        inline std::uint16_t shade565(std::uint16_t c, float b) noexcept
        {
            const int r = static_cast<int>(((c >> 11) & 0x1F) * b + 0.5f);
            const int g = static_cast<int>(((c >> 5) & 0x3F) * b + 0.5f);
            const int bl = static_cast<int>((c & 0x1F) * b + 0.5f);
            return static_cast<std::uint16_t>((r << 11) | (g << 5) | bl);
        }

        inline int round_i(float v) noexcept
        {
            return static_cast<int>(v + (v < 0.0f ? -0.5f : 0.5f));
        }
    }

    void Helix::set_viewport(int width, int height) noexcept
    {
        width_ = std::clamp(width, 0, kMaxWidth);
        height_ = std::clamp(height, 0, kMaxHeight);
    }

    void Helix::set_axis(Axis axis) noexcept { axis_ = axis; }
    void Helix::set_direction(int direction) noexcept { direction_ = direction < 0 ? -1 : 1; }
    void Helix::set_amplitude(float px) noexcept { amplitude_ = px; }
    void Helix::set_wavelength(float px) noexcept { wavelength_ = px; }
    void Helix::set_speed(float px_per_s) noexcept { speed_ = px_per_s; }
    void Helix::set_thickness(float px) noexcept { thickness_ = std::clamp(px, 1.0f, 7.0f); }
    void Helix::set_amplitude_taper(float end_ratio) noexcept { amplitude_taper_ = clamp01(end_ratio); }
    void Helix::set_wavelength_taper(float end_ratio) noexcept
    {
        wavelength_taper_ = std::clamp(end_ratio, 0.05f, 1.0f);
    }
    void Helix::set_fade(float k) noexcept { fade_ = clamp01(k); }

    void Helix::set_color(std::uint8_t r, std::uint8_t g, std::uint8_t b) noexcept
    {
        base_color_ = pack565(r, g, b);
    }

    void Helix::set_background(std::uint8_t r, std::uint8_t g, std::uint8_t b) noexcept
    {
        background_ = pack565(r, g, b);
    }

    void Helix::plot(int x, int y, std::uint16_t color) noexcept
    {
        if (static_cast<unsigned>(x) < static_cast<unsigned>(width_) &&
            static_cast<unsigned>(y) < static_cast<unsigned>(height_))
        {
            frame_[y * width_ + x] = color;
        }
    }

    void Helix::draw_dot(int cx, int cy, float radius, std::uint16_t color) noexcept
    {
        const int rad = static_cast<int>(radius);
        if (rad < 1)
        {
            plot(cx, cy, color);
            return;
        }

        const float r2 = radius * radius;
        for (int dy = -rad; dy <= rad; ++dy)
        {
            for (int dx = -rad; dx <= rad; ++dx)
            {
                if (static_cast<float>(dx * dx + dy * dy) <= r2)
                    plot(cx + dx, cy + dy, color);
            }
        }
    }

    void Helix::draw_thick_segment(float x0, float y0, float x1, float y1,
                                   float radius, std::uint16_t color) noexcept
    {
        int ix0 = round_i(x0);
        int iy0 = round_i(y0);
        const int ix1 = round_i(x1);
        const int iy1 = round_i(y1);
        const int dx = std::abs(ix1 - ix0);
        const int dy = std::abs(iy1 - iy0);
        const int sx = ix0 < ix1 ? 1 : -1;
        const int sy = iy0 < iy1 ? 1 : -1;
        int err = dx - dy;

        for (;;)
        {
            draw_dot(ix0, iy0, radius, color);
            if (ix0 == ix1 && iy0 == iy1)
                break;
            const int e2 = 2 * err;
            if (e2 > -dy)
            {
                err -= dy;
                ix0 += sx;
            }
            if (e2 < dx)
            {
                err += dx;
                iy0 += sy;
            }
        }
    }

    void Helix::render(std::uint32_t now_ms) noexcept
    {
        if (width_ <= 0 || height_ <= 0)
            return;
        std::fill_n(frame_, static_cast<std::size_t>(width_) * height_, background_);
        const float t = static_cast<float>(now_ms) * 0.001f;
        const bool horizontal = axis_ == Axis::horizontal;
        const float length = static_cast<float>(horizontal ? width_ : height_);
        const float center = static_cast<float>(horizontal ? height_ : width_) * 0.5f;
        const float lam0 = std::max(wavelength_, kMinWavelength);
        const float lam_end = std::max(lam0 * wavelength_taper_, kMinWavelength);
        const float chirp = lam0 / lam_end - 1.0f;
        const float k0 = kTau / lam0;
        const float omega = k0 * speed_;
        const float radius = thickness_ * 0.5f;
        const float fade_band = std::max(0.5f, amplitude_ * kFadeBandRatio);
        const int steps = std::max(1, static_cast<int>(length));
        float prev_x = 0.0f;
        float prev_y = 0.0f;
        bool prev_valid = false;

        for (int i = 0; i <= steps; ++i)
        {
            const float u = static_cast<float>(i) / static_cast<float>(steps);
            const float ue = direction_ > 0 ? u : 1.0f - u;
            const float p = u * length;
            const float amp = amplitude_ * (1.0f - (1.0f - amplitude_taper_) * ue);
            const float phase = k0 * length * (ue + 0.5f * chirp * ue * ue) - omega * t;
            const float offset = amp * std::sin(phase);
            const float x = horizontal ? p : center + offset;
            const float y = horizontal ? center + offset : p;
            const float visible = clamp01(amp / fade_band);
            if (visible <= 0.01f)
            {
                prev_valid = false;
                continue;
            }

            const float brightness = (1.0f - fade_ * ue) * visible;
            const std::uint16_t color = shade565(base_color_, brightness);

            if (!prev_valid)
                draw_dot(round_i(x), round_i(y), radius, color);
            else
                draw_thick_segment(prev_x, prev_y, x, y, radius, color);
            prev_x = x;
            prev_y = y;
            prev_valid = true;
        }
    }
}
