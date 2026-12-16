#include "tft_screen.h"
#include <cassert>
#include <TFT_eSPI.h>

namespace screen
{
    namespace
    {
        TFT_eSPI tft;
        std::int16_t status_w = 0;
        std::int16_t status_h = 0;
        std::int16_t view_x = 0;
        std::int16_t view_y = 0;
        std::int16_t view_w = 0;
        std::int16_t view_h = 0;
    }

    void TftScreen::init(std::uint8_t rotation) noexcept
    {
        tft.init();
        tft.setRotation(rotation);
        status_w = tft.width();
        status_h = tft.height();
        view_w = view_h = status_w < status_h ? status_w : status_h;
        view_x = static_cast<std::int16_t>((status_w - view_w) / 2);
        view_y = static_cast<std::int16_t>((status_h - view_h) / 2);
        tft.setSwapBytes(true);
        tft.fillScreen(TFT_BLACK);
    }

    void TftScreen::push_band(std::int16_t y, std::int16_t h,
                              const std::uint16_t *rgb565) noexcept
    {
        assert(rgb565 != nullptr);
        assert(y >= 0 && h > 0 && y + h <= view_h);
        tft.pushImage(view_x, view_y + y, view_w, h, rgb565);
    }

    std::int16_t TftScreen::width() const noexcept
    {
        return status_w;
    }

    std::int16_t TftScreen::height() const noexcept
    {
        return status_h;
    }

    std::int16_t TftScreen::view_width() const noexcept
    {
        return view_w;
    }

    std::int16_t TftScreen::view_height() const noexcept
    {
        return view_h;
    }
}
