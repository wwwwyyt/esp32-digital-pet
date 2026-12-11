#pragma once

#include <DNSServer.h>
#include <WebServer.h>

#include <cstdint>

namespace net
{
    class WifiManager;

    class Provisioner
    {
    public:
        enum class State : std::uint8_t
        {
            idle,
            waiting,
            connecting,
            connected,
            failed,
            timeout,
        };

        void begin(WifiManager &wifi) noexcept;
        void update(std::uint32_t now_ms) noexcept;
        void stop() noexcept;

        [[nodiscard]] bool active() const noexcept { return ap_; }
        [[nodiscard]] State state() const noexcept { return state_; }
        [[nodiscard]] const char *state_text() const noexcept;
        [[nodiscard]] const char *ssid() const noexcept { return ssid_; }
        [[nodiscard]] const char *password() const noexcept { return pass_; }
        [[nodiscard]] const char *url() const noexcept { return ip_; }
        [[nodiscard]] const char *qr_text() const noexcept { return qr_; }
        [[nodiscard]] const char *station_ip() const noexcept;

    private:
        struct Scan
        {
            char ssid[33]{};
            std::int16_t rssi = 0;
            bool secured = false;
        };

        static constexpr std::uint8_t kMaxScan = 12;
        static constexpr std::uint32_t kTimeoutMs = 300000;

        void start_ap() noexcept;
        void stop_ap() noexcept;
        void refresh_scan() noexcept;
        void handle_root() noexcept;
        void handle_save() noexcept;
        void handle_status() noexcept;
        void handle_scan() noexcept;
        void handle_not_found() noexcept;

        WifiManager *wifi_ = nullptr;
        WebServer server_{80};
        DNSServer dns_;
        bool ap_ = false;
        bool submitted_ = false;
        bool handlers_ready_ = false;
        State state_ = State::idle;
        std::uint32_t started_ms_ = 0;
        std::uint32_t connected_ms_ = 0;
        char ssid_[16]{};
        char pass_[12]{};
        char ip_[16]{"192.168.4.1"};
        char qr_[96]{};
        Scan scan_[kMaxScan]{};
        std::uint8_t scan_count_ = 0;
    };
}
