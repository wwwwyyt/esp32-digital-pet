#pragma once

#include <cstdint>

namespace net
{
    enum class Link : std::uint8_t
    {
        offline,
        connecting,
        online,
        failed,
    };

    enum class Connect : std::uint8_t
    {
        started,
        need_password,
        failed,
    };

    struct AccessPoint
    {
        char ssid[33]{};
        std::int16_t rssi = 0;
        bool secured = false;
    };

    class WifiManager
    {
    public:
        static constexpr std::uint8_t kMaxNetworks = 12;

        void begin() noexcept;
        void update(std::uint32_t now_ms) noexcept;
        void request_scan() noexcept;
        Connect connect(std::uint8_t index) noexcept;
        void connect_saved() noexcept;
        void disconnect() noexcept;
        bool set_credentials(const char *ssid, const char *password) noexcept;

        [[nodiscard]] Link link() const noexcept { return link_; }
        [[nodiscard]] bool scanning() const noexcept { return scanning_; }
        [[nodiscard]] bool has_saved() const noexcept { return saved_; }
        [[nodiscard]] const char *ssid() const noexcept { return current_ssid_; }
        [[nodiscard]] const char *ip() const noexcept { return ip_; }
        [[nodiscard]] std::uint8_t count() const noexcept { return count_; }
        [[nodiscard]] const AccessPoint &at(std::uint8_t index) const noexcept
        {
            return aps_[index < count_ ? index : 0];
        }

    private:
        void load() noexcept;
        void save() noexcept;
        void start(const char *ssid, const char *password) noexcept;
        void collect(std::uint16_t found) noexcept;
        void update_ip() noexcept;
        void schedule_retry(std::uint32_t now_ms) noexcept;

        bool scanning_ = false;
        Link link_ = Link::offline;
        std::uint32_t connect_ms_ = 0;
        std::uint32_t retry_at_ms_ = 0;
        std::uint32_t retry_delay_ms_ = 5000;
        bool retry_scheduled_ = false;
        bool auto_connect_ = true;
        AccessPoint aps_[kMaxNetworks]{};
        std::uint8_t count_ = 0;
        bool saved_ = false;
        char saved_ssid_[33]{};
        char saved_pass_[65]{};
        char current_ssid_[33]{};
        char ip_[16]{"0.0.0.0"};
    };
}
