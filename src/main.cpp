#include <Arduino.h>
#include <Preferences.h>

#include <algorithm>

#include <driver/gpio.h>
#include <esp_sleep.h>

#include "clock/clock.h"
#include "clock/clock_view.h"
#include "console/serial_console.h"
#include "entity/fish.h"
#include "entity/stage.h"
#include "gfx/images/fish.h"
#include "gfx/images/shrimp.h"
#include "gfx/images/sacabam.h"
#include "hal/esp32_pin.h"
#include "hal/time.h"
#include "hud/hud.h"
#include "input/buttons.h"
#include "led.h"
#include "net/provisioner.h"
#include "net/wifi_manager.h"
#include "ota/ota_health.h"
#include "ota/ota_manager.h"
#include "power/sleep_policy.h"
#include "screen/tft_screen.h"
#include "ui/ui.h"

extern "C" bool verifyRollbackLater()
{
    return true;
}

namespace
{
    screen::TftScreen tft_screen;
    hal::Esp32OutputPin led_pin{led::pin};
    led::Led status_led{led_pin, led::ActiveLevel::low};
    led::Blinker status_blink{status_led, 500};

    entity::Stage stage;
    hud::Hud &overlay = hud::instance();

    input::Buttons buttons;
    net::WifiManager wifi;
    net::Provisioner provisioner;
    timekeeper::Clock time_clock;
    power::SleepSettings sleep_settings;
    ota::Manager ota_manager;
    ota::Health ota_health;
    bool ota_was_checking = false;
    constexpr std::uint8_t kPetCount = 3;
    entity::Fish pets[kPetCount];
    std::uint8_t active_pet = 0;

    ui::Ui ui_app;

    std::uint32_t last_activity_ms = 0;

    void load_active_pet() noexcept
    {
        Preferences prefs;
        if (!prefs.begin("pet", true))
            return;
        const std::uint8_t value = prefs.getUChar("active", 0);
        prefs.end();
        if (value < kPetCount)
            active_pet = value;
    }

    void save_active_pet() noexcept
    {
        Preferences prefs;
        if (!prefs.begin("pet", false))
            return;
        prefs.putUChar("active", active_pet);
        prefs.end();
    }

    void enter_deep_sleep() noexcept
    {
        status_led.off();
        tft_screen.sleep();
        gpio_deep_sleep_hold_en();
        pinMode(GPIO_NUM_0, INPUT_PULLUP);
        esp_deep_sleep_enable_gpio_wakeup(1ULL << GPIO_NUM_0, ESP_GPIO_WAKEUP_GPIO_LOW);
        esp_deep_sleep_start();
    }

    class PetHost final : public ui::Host, public net::PanelSource
    {
    public:
        std::uint8_t pet_count() const override { return kPetCount; }
        std::uint8_t current_pet() const override { return active_pet; }

        const char *pet_name(std::uint8_t index) const override
        {
            if (index == 1)
                return "虾";
            if (index == 2)
                return "萨卡班甲鱼";
            return "鱼";
        }

        void select_pet(std::uint8_t index) override
        {
            if (index >= kPetCount)
                return;
            active_pet = index;
            save_active_pet();
            stage.activate(&pets[index]);
            overlay.set_text("空闲");
        }

        void scan_networks() override { wifi.request_scan(); }

        ui::Result connect_network(std::uint8_t index) override
        {
            switch (wifi.connect(index))
            {
            case net::Connect::started:
                return ui::Result::started;
            case net::Connect::need_password:
                return ui::Result::need_password;
            default:
                return ui::Result::failed;
            }
        }

        void disconnect_network() override { wifi.disconnect(); }

        bool wifi_scanning() const override { return wifi.scanning(); }

        bool wifi_connected() const override { return wifi.link() == net::Link::online; }

        const char *wifi_status() const override
        {
            if (wifi.scanning())
                return "扫描中";
            switch (wifi.link())
            {
            case net::Link::online:
                return "已连接";
            case net::Link::connecting:
                return "连接中";
            case net::Link::failed:
                return "连接失败";
            default:
                return "未连接";
            }
        }

        const char *wifi_ssid() const override { return wifi.ssid(); }
        const char *wifi_ip() const override { return wifi.ip(); }
        std::uint8_t network_count() const override { return wifi.count(); }

        const char *network_name(std::uint8_t index) const override
        {
            return wifi.at(index).ssid;
        }

        bool network_secured(std::uint8_t index) const override
        {
            return wifi.at(index).secured;
        }

        bool provision_active() const override { return provisioner.active(); }
        bool provision_connected() const override
        {
            return provisioner.state() == net::Provisioner::State::connected;
        }
        const char *provision_state() const override { return provisioner.state_text(); }
        const char *provision_qr() const override { return provisioner.qr_text(); }
        const char *provision_url() const override { return provisioner.url(); }
        const char *provision_ip() const override { return provisioner.station_ip(); }
        void start_provisioning() override { provisioner.start_ap(); }
        void stop_provisioning() override { provisioner.stop(); }

        bool clock_auto_sync() const override { return time_clock.auto_sync(); }
        void toggle_clock_auto_sync() override { time_clock.set_auto_sync(!time_clock.auto_sync()); }
        const char *clock_timezone_label() const override { return time_clock.timezone_label(); }
        void cycle_clock_timezone() override { time_clock.cycle_timezone(); }
        timekeeper::DateTime clock_now() const override { return time_clock.now(); }
        bool set_clock_manual(const timekeeper::DateTime &value) override
        {
            return time_clock.set_manual(value);
        }

        std::uint8_t sleep_policy() const override
        {
            return static_cast<std::uint8_t>(sleep_settings.policy());
        }
        void set_sleep_policy(std::uint8_t policy) override
        {
            sleep_settings.set_policy(static_cast<power::SleepPolicy>(policy));
        }
        std::uint8_t sleep_policy_count() const override { return power::kSleepPolicyCount; }
        const char *sleep_policy_label(std::uint8_t index) const override
        {
            return power::sleep_policy_label(static_cast<power::SleepPolicy>(index));
        }

        const char *ota_status() const override { return ota_manager.status(); }
        bool ota_busy() const override { return ota_manager.busy(); }
        bool ota_checking() const override { return ota_manager.checking(); }
        void ota_check() override
        {
            if (ota_health.pending())
                return;
            ota_manager.check();
            last_activity_ms = hal::now_ms();
        }
        void ota_start() override
        {
            if (ota_health.pending())
                return;
            ota_manager.start();
            last_activity_ms = hal::now_ms();
        }

        void inject(input::Key key) override { buttons.inject(key); }
        ui::Snapshot snapshot() const override { return ui_app.snapshot(); }
    } pet_host;

    constexpr int kBandRows = 16;
    constexpr std::int16_t kViewPositionX = -1;
    constexpr std::int16_t kViewPositionY = -1;
    bool mirror_vertical = false;

    void load_mirror() noexcept
    {
        Preferences prefs;
        if (!prefs.begin("display", true))
            return;
        mirror_vertical = prefs.getBool("mirror", false);
        prefs.end();
    }

    void save_mirror() noexcept
    {
        Preferences prefs;
        if (!prefs.begin("display", false))
            return;
        prefs.putBool("mirror", mirror_vertical);
        prefs.end();
    }

    void flip_vertical(std::uint16_t *frame, int width, int height) noexcept
    {
        for (int y = 0; y < height / 2; ++y)
        {
            std::uint16_t *top = frame + y * width;
            std::uint16_t *bottom = frame + (height - 1 - y) * width;
            for (int x = 0; x < width; ++x)
            {
                const std::uint16_t pixel = top[x];
                top[x] = bottom[x];
                bottom[x] = pixel;
            }
        }
    }

    void configure_pet(entity::Fish &pet, const gfx::MonoImage &image,
                       std::uint16_t color, float scale)
    {
        const int width = tft_screen.view_width();
        const int height = tft_screen.view_height();

        pet.set_bounds(width, height);
        pet.set_image(image);
        pet.set_color(color);
        pet.set_background(0x0000);
        pet.set_scale(scale);
        pet.set_yaw_range(70.0f, 3.0f);
        pet.set_curve_yaw(gfx::ease::Curve::sine_in_out);
        pet.set_center(width / 2, height / 2);
        pet.set_idle_speed(18.0f, 34.0f);
        pet.set_idle_leg_ms(1200u, 2600u);
        pet.set_timer(0, 5000, false);
    }
}

void setup()
{
    Serial.begin(115200);
    ota_health.begin();
    console::begin();
    status_led.begin();
    buttons.begin();
    tft_screen.init(3);
    if (kViewPositionX >= 0 && kViewPositionY >= 0)
        tft_screen.set_view_position(kViewPositionX, kViewPositionY);

    stage.begin(tft_screen.view_width(), tft_screen.view_height());

    configure_pet(pets[0], gfx::images::kFish, 0x471F, 0.55f);
    configure_pet(pets[1], gfx::images::kShrimp, 0xFD20, 0.60f);
    configure_pet(pets[2], gfx::images::kSacabam, 0xFFFF, 1.0f);
    load_active_pet();
    load_mirror();
    stage.activate(&pets[active_pet]);

    overlay.set_position(4, stage.height() - 20);
    overlay.set_color(0xFFFF);
    overlay.set_text("空闲");

    ui_app.begin(pet_host);
    wifi.begin();
    time_clock.begin();
    sleep_settings.begin();
    ota_manager.begin();
    provisioner.begin(wifi, pet_host);
    last_activity_ms = hal::now_ms();

    Serial.printf("init complete %dx%d, fish %dx%d shrimp %dx%d sacabam %dx%d\n",
                  tft_screen.width(), tft_screen.height(),
                  gfx::images::kFish.w, gfx::images::kFish.h,
                  gfx::images::kShrimp.w, gfx::images::kShrimp.h,
                  gfx::images::kSacabam.w, gfx::images::kSacabam.h);
}

void loop()
{
    static std::uint32_t last = 0;
    const std::uint32_t now = hal::now_ms();
    if (now - last < 33)
        return;

    const std::uint32_t dt = std::min<std::uint32_t>(now - last, 100);
    last = now;

    buttons.update(now);
    console::update(buttons, wifi);

    input::Key key = input::Key::none;
    while (buttons.pop(key))
    {
        last_activity_ms = now;
        if (key == input::Key::confirm_long)
        {
            mirror_vertical = !mirror_vertical;
            save_mirror();
            continue;
        }
        ui_app.handle(key);
    }

    wifi.update(now);
    time_clock.update(wifi.link() == net::Link::online);
    provisioner.update(now);
    ota_manager.update(now);
    const bool ota_checking_now = ota_manager.checking();
    if (ota_was_checking && !ota_checking_now)
        last_activity_ms = now;
    ota_was_checking = ota_checking_now;
    ota_health.update(now);

    if (ui_app.visible())
    {
        ui_app.tick(dt);
        ui_app.draw(stage.mutable_frame(), stage.width(), stage.height());
    }
    else
    {
        stage.update(now);
        stage.draw();
        timekeeper::draw_clock(stage.mutable_frame(), stage.width(), stage.height(),
                               time_clock.now());
        overlay.draw(stage.mutable_frame(), stage.width(), stage.height());
    }

    if (mirror_vertical)
        flip_vertical(stage.mutable_frame(), stage.width(), stage.height());

    const int screen_h = stage.height();
    for (int y = 0; y < screen_h; y += kBandRows)
    {
        const int rows = std::min<int>(kBandRows, screen_h - y);
        tft_screen.push_band(y, rows, stage.band(y));
    }

    status_blink.update(now);

    const bool any_pressed = buttons.pressed_at(0) || buttons.pressed_at(1) ||
                             buttons.pressed_at(2) || buttons.pressed_at(3);
    const std::uint32_t sleep_ms = sleep_settings.timeout_ms();
    if (sleep_ms > 0 && !ota_manager.busy() && !ota_health.pending() && !provisioner.active() &&
        !wifi.scanning() && !buttons.pending() && !any_pressed &&
        now - last_activity_ms >= sleep_ms)
    {
        enter_deep_sleep();
    }
}
