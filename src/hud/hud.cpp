#include "hud/hud.h"

#include "gfx/fonts/font16.h"

namespace hud
{
    namespace
    {
        const gfx::Font &default_font() noexcept
        {
            return gfx::fonts::kFont16;
        }

        inline bool is_continuation(char c) noexcept
        {
            return (static_cast<unsigned char>(c) & 0xC0) == 0x80;
        }
    }

    Hud &instance() noexcept
    {
        static Hud hud;
        return hud;
    }

    void Hud::set_text(const char *utf8) noexcept
    {
        if (utf8 == nullptr)
        {
            text_[0] = '\0';
            return;
        }

        int n = 0;
        while (utf8[n] != '\0' && n < kTextCapacity - 1)
        {
            text_[n] = utf8[n];
            ++n;
        }

        while (n > 0 && is_continuation(text_[n]))
            --n;
        text_[n] = '\0';
    }

    void Hud::set_font(const gfx::Font &font) noexcept { font_ = &font; }
    void Hud::set_position(int x, int y) noexcept
    {
        x_ = x;
        y_ = y;
    }
    void Hud::set_color(std::uint16_t color) noexcept { color_ = color; }
    void Hud::set_align(gfx::Align align) noexcept { align_ = align; }
    void Hud::set_scale(std::uint8_t scale) noexcept
    {
        scale_ = scale < 1 ? 1 : scale;
    }

    void Hud::draw(std::uint16_t *frame, int width, int height) const noexcept
    {
        if (text_[0] == '\0')
            return;
        gfx::TextParams params{};
        params.color = color_;
        params.scale = scale_;
        params.align = align_;

        gfx::draw_text(frame, width, height,
                       font_ != nullptr ? *font_ : default_font(),
                       text_, x_, y_, params);
    }
}
