#pragma once

#include <cstdint>

#include "input/key.h"

namespace ui
{
    enum class Result : std::uint8_t
    {
        started,
        need_password,
        failed,
    };

    struct Host
    {
        virtual ~Host() = default;

        virtual std::uint8_t pet_count() const = 0;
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
    };

    class Ui
    {
    public:
        void begin(Host &host) noexcept;
        void handle(input::Key key) noexcept;
        void tick(std::uint32_t dt_ms) noexcept;
        void draw(std::uint16_t *frame, int width, int height) const noexcept;

        [[nodiscard]] bool visible() const noexcept { return screen_ != Screen::hidden; }

    private:
        enum class Screen : std::uint8_t
        {
            hidden,
            menu,
            pets,
            network,
            networks,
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
        void back() noexcept;
        void activate() noexcept;
        void move(int delta) noexcept;
        void clamp_item() noexcept;

        [[nodiscard]] std::uint8_t item_count() const noexcept;
        [[nodiscard]] const char *item_label(std::uint8_t index) const noexcept;
        [[nodiscard]] const char *title() const noexcept;
        [[nodiscard]] const char *notice_text() const noexcept;
        [[nodiscard]] int body_top(int height) const noexcept;
        [[nodiscard]] int visible_rows(int height) const noexcept;

        Host *host_ = nullptr;
        Screen screen_ = Screen::hidden;
        std::uint8_t item_ = 0;
        Notice notice_ = Notice::none;
        std::uint32_t notice_ms_ = 0;
    };
}
