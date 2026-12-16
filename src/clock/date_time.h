#pragma once

#include <cstddef>
#include <cstdint>

namespace timekeeper
{
    struct DateTime
    {
        std::uint16_t year = 1970;
        std::uint8_t month = 1;
        std::uint8_t day = 1;
        std::uint8_t hour = 0;
        std::uint8_t minute = 0;
        std::uint8_t second = 0;
        std::uint8_t weekday = 4;
        bool valid = false;
    };

    [[nodiscard]] DateTime from_epoch(std::int64_t epoch_seconds,
                                      std::int16_t offset_minutes) noexcept;
    [[nodiscard]] std::int64_t to_epoch(const DateTime &value,
                                        std::int16_t offset_minutes) noexcept;
    void format_time(const DateTime &value, char *out, std::size_t size) noexcept;
    void format_date(const DateTime &value, char *out, std::size_t size) noexcept;
    [[nodiscard]] const char *weekday_name(const DateTime &value) noexcept;
}
