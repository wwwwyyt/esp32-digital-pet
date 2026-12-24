#include "tft_screen.h"
#include "screen/viewport.h"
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
        std::int16_t view_left = 0;
        std::int16_t view_top = 0;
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
        const screen::ViewPosition position =
            screen::centered_view_position(status_w, status_h, view_w, view_h);
        view_left = position.x;
        view_top = position.y;
        tft.setSwapBytes(true);
        tft.fillScreen(TFT_BLACK);
    }

    void TftScreen::push_band(std::int16_t y, std::int16_t h,
                              const std::uint16_t *rgb565) noexcept
    {
        assert(rgb565 != nullptr);
        assert(y >= 0 && h > 0 && y + h <= view_h);
        tft.pushImage(view_left, view_top + y, view_w, h, rgb565);
    }

    void TftScreen::set_view_position(std::int16_t x, std::int16_t y) noexcept
    {
        if (status_w <= 0 || status_h <= 0 || view_w <= 0 || view_h <= 0)
            return;

        const screen::ViewPosition position =
            screen::clamped_view_position(x, y, status_w, status_h, view_w, view_h);
        if (position.x == view_left && position.y == view_top)
            return;

        view_left = position.x;
        view_top = position.y;
        tft.fillScreen(TFT_BLACK);
    }

    void TftScreen::sleep() noexcept
    {
        tft.fillScreen(TFT_BLACK);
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

    std::int16_t TftScreen::view_x() const noexcept
    {
        return view_left;
    }

    std::int16_t TftScreen::view_y() const noexcept
    {
        return view_top;
    }
}
