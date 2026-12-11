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
    }

    void TftScreen::init(std::uint8_t rotation) noexcept
    {
        tft.init();
        tft.setRotation(rotation);
        status_w = tft.width();
        status_h = tft.height();
        tft.setSwapBytes(true);
        tft.fillScreen(TFT_BLACK);
    }

    void TftScreen::push_band(std::int16_t y, std::int16_t h,
                              const std::uint16_t *rgb565) noexcept
    {
        assert(rgb565 != nullptr);
        assert(y >= 0 && h > 0 && y + h <= status_h);
        tft.pushImage(0, y, status_w, h, rgb565);
    }

    std::int16_t TftScreen::width() const noexcept
    {
        return status_w;
    }

    std::int16_t TftScreen::height() const noexcept
    {
        return status_h;
    }
}
