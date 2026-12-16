#include "clock/date_time.h"

#include <cstdio>

namespace timekeeper
{
    namespace
    {
        constexpr const char *kWeekdays[] = {
            "周日", "周一", "周二", "周三", "周四", "周五", "周六",
        };

        unsigned days_in_month(std::int64_t year, unsigned month) noexcept
        {
            static constexpr unsigned days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
            if (month < 1 || month > 12)
                return 0;
            unsigned result = days[month - 1];
            if (month == 2 && ((year % 4 == 0 && year % 100 != 0) || year % 400 == 0))
                ++result;
            return result;
        }

        void civil_from_days(std::int64_t days, std::int64_t &year,
                             std::uint8_t &month, std::uint8_t &day) noexcept
        {
            std::int64_t z = days + 719468;
            const std::int64_t era = (z >= 0 ? z : z - 146096) / 146097;
            const unsigned doe = static_cast<unsigned>(z - era * 146097);
            const unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
            const std::int64_t y = static_cast<std::int64_t>(yoe) + era * 400;
            const unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
            const unsigned mp = (5 * doy + 2) / 153;
            const unsigned d = doy - (153 * mp + 2) / 5 + 1;
            const unsigned m = mp < 10 ? mp + 3 : mp - 9;

            year = y + (m <= 2);
            month = static_cast<std::uint8_t>(m);
            day = static_cast<std::uint8_t>(d);
        }
    }

    DateTime from_epoch(std::int64_t epoch_seconds, std::int16_t offset_minutes) noexcept
    {
        const std::int64_t local = epoch_seconds + static_cast<std::int64_t>(offset_minutes) * 60;
        std::int64_t days = local / 86400;
        std::int64_t seconds = local % 86400;
        if (seconds < 0)
        {
            seconds += 86400;
            --days;
        }

        std::int64_t year = 1970;
        DateTime value;
        civil_from_days(days, year, value.month, value.day);
        value.year = static_cast<std::uint16_t>(year);

        int weekday = static_cast<int>((days + 4) % 7);
        if (weekday < 0)
            weekday += 7;

        value.hour = static_cast<std::uint8_t>(seconds / 3600);
        value.minute = static_cast<std::uint8_t>((seconds % 3600) / 60);
        value.second = static_cast<std::uint8_t>(seconds % 60);
        value.weekday = static_cast<std::uint8_t>(weekday);
        value.valid = true;
        return value;
    }

    std::int64_t to_epoch(const DateTime &value, std::int16_t offset_minutes) noexcept
    {
        if (value.month < 1 || value.month > 12 || value.day < 1 ||
            value.day > days_in_month(value.year, value.month) ||
            value.hour > 23 || value.minute > 59 || value.second > 59)
            return 0;

        std::int64_t y = value.year;
        const std::int64_t m = value.month;
        y -= m <= 2;
        const std::int64_t era = (y >= 0 ? y : y - 399) / 400;
        const unsigned yoe = static_cast<unsigned>(y - era * 400);
        const unsigned doy = static_cast<unsigned>(153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 +
                             static_cast<unsigned>(value.day - 1);
        const unsigned doe = yoe * 365u + yoe / 4u - yoe / 100u + doy;
        const std::int64_t days = era * 146097 + static_cast<std::int64_t>(doe) - 719468;
        const std::int64_t seconds = days * 86400 +
                                     static_cast<std::int64_t>(value.hour) * 3600 +
                                     static_cast<std::int64_t>(value.minute) * 60 +
                                     value.second;
        return seconds - static_cast<std::int64_t>(offset_minutes) * 60;
    }

    void format_time(const DateTime &value, char *out, std::size_t size) noexcept
    {
        if (out == nullptr || size == 0)
            return;
        if (!value.valid)
        {
            std::snprintf(out, size, "--:--");
            return;
        }
        std::snprintf(out, size, "%02u:%02u",
                      static_cast<unsigned>(value.hour),
                      static_cast<unsigned>(value.minute));
    }

    void format_date(const DateTime &value, char *out, std::size_t size) noexcept
    {
        if (out == nullptr || size == 0)
            return;
        if (!value.valid)
        {
            std::snprintf(out, size, "----------");
            return;
        }
        std::snprintf(out, size, "%04u-%02u-%02u",
                      static_cast<unsigned>(value.year),
                      static_cast<unsigned>(value.month),
                      static_cast<unsigned>(value.day));
    }

    const char *weekday_name(const DateTime &value) noexcept
    {
        if (!value.valid || value.weekday > 6)
            return "--";
        return kWeekdays[value.weekday];
    }
}
