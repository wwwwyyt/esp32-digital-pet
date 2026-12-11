#pragma once

#include <cstdint>

#include "gfx/font.h"
#include "gfx/text.h"

namespace hud
{
    class Hud;
    [[nodiscard]] Hud &instance() noexcept;

    class Hud
    {
    public:
        static constexpr int kTextCapacity = 96;
        void set_text(const char *utf8) noexcept;
        void set_font(const gfx::Font &font) noexcept;
        void set_position(int x, int y) noexcept;
        void set_color(std::uint16_t color) noexcept;
        void set_align(gfx::Align align) noexcept;
        void set_scale(std::uint8_t scale) noexcept;
        [[nodiscard]] const char *text() const noexcept { return text_; }
        void draw(std::uint16_t *frame, int width, int height) const noexcept;

    private:
        char text_[kTextCapacity]{};
        const gfx::Font *font_ = nullptr;
        int x_ = 2;
        int y_ = 2;
        std::uint16_t color_ = 0xFFFF;
        gfx::Align align_ = gfx::Align::left;
        std::uint8_t scale_ = 1;
    };
}
