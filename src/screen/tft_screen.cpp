#include "tft_screen.h"
#include <Arduino.h>
#include <TFT_eSPI.h>
#include <cassert>
#include <driver/gpio.h>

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
#if defined(TFT_BL)
        if (TFT_BL >= 0)
            gpio_hold_dis(static_cast<gpio_num_t>(TFT_BL));
#endif
        gpio_deep_sleep_hold_dis();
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

    void TftScreen::sleep() noexcept
    {
        tft.writecommand(TFT_DISPOFF);
        tft.writecommand(ST7735_SLPIN);
#if defined(TFT_BL)
        if (TFT_BL >= 0)
        {
            pinMode(TFT_BL, OUTPUT);
            digitalWrite(TFT_BL, LOW);
            gpio_hold_en(static_cast<gpio_num_t>(TFT_BL));
        }
#endif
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
