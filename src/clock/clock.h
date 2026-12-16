#pragma once

#include <cstdint>

#include "clock/date_time.h"

namespace timekeeper
{
    class Clock
    {
    public:
        void begin() noexcept;
        void update(bool online) noexcept;

        [[nodiscard]] DateTime now() const noexcept;
        [[nodiscard]] bool valid() const noexcept;
        [[nodiscard]] bool auto_sync() const noexcept { return auto_sync_; }
        [[nodiscard]] std::int16_t timezone_offset() const noexcept { return offset_minutes_; }
        [[nodiscard]] const char *timezone_label() const noexcept { return zone_label_; }

        void set_auto_sync(bool enabled) noexcept;
        void set_timezone_offset(std::int16_t minutes) noexcept;
        void cycle_timezone() noexcept;
        bool set_manual(const DateTime &value) noexcept;

    private:
        bool auto_sync_ = true;
        std::int16_t offset_minutes_ = 480;
        bool sntp_started_ = false;
        char zone_label_[12]{"UTC+8"};

        void load() noexcept;
        void save() noexcept;
        void refresh_zone_label() noexcept;
    };
}
