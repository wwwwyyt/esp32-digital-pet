#pragma once

#include <cstdint>

namespace effect
{
    inline constexpr int kMaxWidth = 160;
    inline constexpr int kMaxHeight = 160;

    enum class Axis : std::uint8_t
    {
        horizontal,
        vertical,
    };

    class Helix
    {
    public:
        void set_viewport(int width, int height) noexcept;
        void render(std::uint32_t now_ms) noexcept;
        [[nodiscard]] const std::uint16_t *pixels() const noexcept { return frame_; }
        [[nodiscard]] const std::uint16_t *band(int y) const noexcept { return frame_ + y * width_; }
        [[nodiscard]] int width() const noexcept { return width_; }
        [[nodiscard]] int height() const noexcept { return height_; }
        void set_axis(Axis axis) noexcept;
        void set_direction(int direction) noexcept;
        void set_amplitude(float px) noexcept;
        void set_wavelength(float px) noexcept;
        void set_speed(float px_per_s) noexcept;
        void set_thickness(float px) noexcept;
        void set_color(std::uint8_t r, std::uint8_t g, std::uint8_t b) noexcept;
        void set_amplitude_taper(float end_ratio) noexcept;
        void set_wavelength_taper(float end_ratio) noexcept;
        void set_fade(float k) noexcept;
        void set_background(std::uint8_t r, std::uint8_t g, std::uint8_t b) noexcept;

    private:
        void plot(int x, int y, std::uint16_t color) noexcept;
        void draw_dot(int cx, int cy, float radius, std::uint16_t color) noexcept;
        void draw_thick_segment(float x0, float y0, float x1, float y1,
                                float radius, std::uint16_t color) noexcept;
        std::uint16_t frame_[kMaxWidth * kMaxHeight]{};
        int width_ = 0;
        int height_ = 0;
        Axis axis_ = Axis::vertical;
        int direction_ = 1;
        float amplitude_ = 44.0f;
        float wavelength_ = 70.0f;
        float speed_ = 70.0f;
        float thickness_ = 3.0f;
        float amplitude_taper_ = 0.0f;
        float wavelength_taper_ = 0.45f;
        float fade_ = 0.85f;
        std::uint16_t base_color_ = 0x07FF;
        std::uint16_t background_ = 0x0000;
    };
}
