#pragma once

#include <cstdint>

#include "clock/date_time.h"
#include "input/key.h"
#include "qrcode.h"

namespace ui
{
    enum class Result : std::uint8_t
    {
        started,
        need_password,
        failed,
    };

    struct Snapshot
    {
        static constexpr std::uint8_t kMaxItems = 12;

        bool visible = false;
        const char *screen = "";
        const char *title = "";
        const char *status = "";
        const char *notice = "";
        const char *pet = "";
        std::uint8_t count = 0;
        std::uint8_t selected = 0;
        const char *items[kMaxItems]{};
        bool secured[kMaxItems]{};
    };

    struct Host
    {
        virtual ~Host() = default;

        virtual std::uint8_t pet_count() const = 0;
        virtual std::uint8_t current_pet() const = 0;
        virtual const char *pet_name(std::uint8_t index) const = 0;
        virtual void select_pet(std::uint8_t index) = 0;

        virtual void scan_networks() = 0;
        virtual Result connect_network(std::uint8_t index) = 0;
        virtual void disconnect_network() = 0;
        virtual bool wifi_scanning() const = 0;
        virtual bool wifi_connected() const = 0;
        virtual const char *wifi_status() const = 0;
        virtual const char *wifi_ssid() const = 0;
        virtual const char *wifi_ip() const = 0;
        virtual std::uint8_t network_count() const = 0;
        virtual const char *network_name(std::uint8_t index) const = 0;
        virtual bool network_secured(std::uint8_t index) const = 0;

        virtual bool provision_active() const = 0;
        virtual bool provision_connected() const = 0;
        virtual const char *provision_state() const = 0;
        virtual const char *provision_qr() const = 0;
        virtual const char *provision_url() const = 0;
        virtual const char *provision_ip() const = 0;
        virtual void start_provisioning() = 0;
        virtual void stop_provisioning() = 0;

        virtual bool clock_auto_sync() const = 0;
        virtual void toggle_clock_auto_sync() = 0;
        virtual const char *clock_timezone_label() const = 0;
        virtual void cycle_clock_timezone() = 0;
        virtual timekeeper::DateTime clock_now() const = 0;
        virtual bool set_clock_manual(const timekeeper::DateTime &value) = 0;

        virtual std::uint8_t sleep_policy() const = 0;
        virtual void set_sleep_policy(std::uint8_t policy) = 0;
        virtual std::uint8_t sleep_policy_count() const = 0;
        virtual const char *sleep_policy_label(std::uint8_t index) const = 0;

        virtual const char *ota_status() const = 0;
        virtual bool ota_busy() const = 0;
        virtual bool ota_checking() const = 0;
        virtual void ota_check() = 0;
        virtual void ota_start() = 0;
    };

    class Ui
    {
    public:
        void begin(Host &host) noexcept;
        void handle(input::Key key) noexcept;
        void tick(std::uint32_t dt_ms) noexcept;
        void draw(std::uint16_t *frame, int width, int height) noexcept;
        [[nodiscard]] Snapshot snapshot() const noexcept;

        [[nodiscard]] bool visible() const noexcept { return screen_ != Screen::hidden; }

    private:
        enum class Screen : std::uint8_t
        {
            hidden,
            setup,
            menu,
            pets,
            network,
            networks,
            clock,
            manual,
            sleep,
            update,
        };

        enum class Notice : std::uint8_t
        {
            none,
            need_password,
            connect_failed,
            scan_failed,
            provision,
        };

        void open(Screen screen) noexcept;
        void adjust_manual(int delta) noexcept;
        void back() noexcept;
        void activate() noexcept;
        void move(int delta) noexcept;
        void clamp_item() noexcept;

        void draw_setup(std::uint16_t *frame, int width, int height) noexcept;
        void ensure_qr(const char *text) noexcept;
        void draw_qr(std::uint16_t *frame, int width, int height) noexcept;

        [[nodiscard]] std::uint8_t item_count() const noexcept;
        [[nodiscard]] const char *item_label(std::uint8_t index) const noexcept;
        [[nodiscard]] const char *title() const noexcept;
        [[nodiscard]] const char *notice_text() const noexcept;
        [[nodiscard]] int body_top(int height) const noexcept;
        [[nodiscard]] int visible_rows(int height) const noexcept;

        Host *host_ = nullptr;
        Screen screen_ = Screen::setup;
        std::uint8_t item_ = 0;
        Notice notice_ = Notice::none;
        std::uint32_t notice_ms_ = 0;
        QRCode qr_{};
        std::uint8_t qr_data_[256]{};
        char qr_cache_[96]{};
        timekeeper::DateTime manual_{};
        mutable char manual_labels_[5][16]{};
    };
}
