#include <Arduino.h>

#include <algorithm>

#include "entity/fish.h"
#include "entity/stage.h"
#include "gfx/images/fish.h"
#include "gfx/images/shrimp.h"
#include "hal/esp32_pin.h"
#include "hud/hud.h"
#include "hal/time.h"
#include "led.h"
#include "screen/tft_screen.h"

namespace
{
    screen::TftScreen tft_screen;
    hal::Esp32OutputPin led_pin{led::pin};
    led::Led status_led{led_pin, led::ActiveLevel::low};
    led::Blinker status_blink{status_led, 500};
    entity::Stage stage;
    entity::Fish fish;
    hud::Hud &overlay = hud::instance();
    constexpr int kBandRows = 16;
}

void setup()
{
    Serial.begin(115200);
    status_led.begin();
    tft_screen.init(1);
    stage.begin(tft_screen.width(), tft_screen.height());
    fish.set_bounds(tft_screen.width(), tft_screen.height());
    fish.set_image(gfx::images::kFish);
    fish.set_rgb(0x40, 0xE0, 0xFF);
    fish.set_background(0x0000);
    fish.set_scale(0.55f);
    fish.set_yaw_range(70.0f, 3.0f);
    fish.set_curve_yaw(gfx::ease::Curve::sine_in_out);
    fish.set_center(tft_screen.width() / 2, tft_screen.height() / 2);
    fish.set_idle_speed(18.0f, 34.0f);
    fish.set_idle_leg_ms(1200u, 2600u);
    fish.set_timer(0, 5000, false);
    stage.activate(&fish);
    overlay.set_position(4, 4);
    overlay.set_color(0xFFFF);
    overlay.set_text("空闲 100");

    Serial.printf("init complete %dx%d, fish %dx%d shrimp %dx%d\n",
                  tft_screen.width(), tft_screen.height(),
                  gfx::images::kFish.w, gfx::images::kFish.h,
                  gfx::images::kShrimp.w, gfx::images::kShrimp.h);
}

void loop()
{
    static std::uint32_t last = 0;
    const std::uint32_t now = hal::now_ms();
    if (now - last < 33)
        return;
    last = now;
    stage.update(now);
    stage.draw();
    overlay.draw(stage.mutable_frame(), stage.width(), stage.height());
    const int screen_h = stage.height();
    for (int y = 0; y < screen_h; y += kBandRows)
    {
        const int rows = std::min<int>(kBandRows, screen_h - y);
        tft_screen.push_band(y, rows, stage.band(y));
    }

    status_blink.update(now);
}
