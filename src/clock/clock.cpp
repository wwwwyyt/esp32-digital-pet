#include "clock/clock.h"

#include <algorithm>
#include <cstdio>
#include <ctime>

#if defined(ARDUINO)
#include <Arduino.h>
#include <Preferences.h>
#include <esp_sntp.h>
#include <sys/time.h>
#endif

namespace timekeeper
{
    namespace
    {
        constexpr std::int64_t kMinValidEpoch = 1577836800;
        constexpr std::int16_t kMinOffsetMinutes = -720;
        constexpr std::int16_t kMaxOffsetMinutes = 840;
        constexpr const char *kNamespace = "clock";
    }

    void Clock::begin() noexcept
    {
        load();
        refresh_zone_label();
        sntp_started_ = false;
    }

    void Clock::update(bool online) noexcept
    {
#if defined(ARDUINO)
        if (!auto_sync_)
        {
            if (sntp_started_)
            {
                esp_sntp_stop();
                sntp_started_ = false;
            }
            return;
        }

        if (online && !sntp_started_)
        {
            configTime(0, 0, "ntp.aliyun.com", "pool.ntp.org", "time.nist.gov");
            sntp_started_ = true;
        }
#else
        (void)online;
#endif
    }

    DateTime Clock::now() const noexcept
    {
        const std::int64_t epoch = static_cast<std::int64_t>(std::time(nullptr));
        DateTime value = from_epoch(epoch, offset_minutes_);
        if (epoch < kMinValidEpoch)
            value.valid = false;
        return value;
    }

    bool Clock::valid() const noexcept
    {
        return now().valid;
    }

    void Clock::set_auto_sync(bool enabled) noexcept
    {
        auto_sync_ = enabled;
        if (!auto_sync_)
        {
#if defined(ARDUINO)
            if (sntp_started_)
            {
                esp_sntp_stop();
                sntp_started_ = false;
            }
#endif
        }
        save();
    }

    void Clock::set_timezone_offset(std::int16_t minutes) noexcept
    {
        offset_minutes_ = std::clamp(minutes, kMinOffsetMinutes, kMaxOffsetMinutes);
        refresh_zone_label();
        save();
    }

    void Clock::cycle_timezone() noexcept
    {
        int next = offset_minutes_ + 60;
        if (next > kMaxOffsetMinutes)
            next = kMinOffsetMinutes;
        set_timezone_offset(static_cast<std::int16_t>(next));
    }

    bool Clock::set_manual(const DateTime &value) noexcept
    {
        const std::int64_t epoch = to_epoch(value, offset_minutes_);
        if (epoch < kMinValidEpoch)
            return false;
#if defined(ARDUINO)
        struct timeval tv{};
        tv.tv_sec = static_cast<time_t>(epoch);
        tv.tv_usec = 0;
        return settimeofday(&tv, nullptr) == 0;
#else
        return false;
#endif
    }

    void Clock::refresh_zone_label() noexcept
    {
        const char sign = offset_minutes_ < 0 ? '-' : '+';
        const int absolute = offset_minutes_ < 0 ? -offset_minutes_ : offset_minutes_;
        const int hours = absolute / 60;
        const int minutes = absolute % 60;
        if (minutes == 0)
            std::snprintf(zone_label_, sizeof(zone_label_), "UTC%c%d", sign, hours);
        else
            std::snprintf(zone_label_, sizeof(zone_label_), "UTC%c%d:%02d", sign, hours, minutes);
    }

    void Clock::load() noexcept
    {
#if defined(ARDUINO)
        Preferences prefs;
        if (prefs.begin(kNamespace, true))
        {
            auto_sync_ = prefs.getBool("auto", true);
            offset_minutes_ = prefs.getShort("offset", 480);
            prefs.end();
        }
        offset_minutes_ = std::clamp(offset_minutes_, kMinOffsetMinutes, kMaxOffsetMinutes);
#endif
    }

    void Clock::save() noexcept
    {
#if defined(ARDUINO)
        Preferences prefs;
        if (prefs.begin(kNamespace, false))
        {
            prefs.putBool("auto", auto_sync_);
            prefs.putShort("offset", offset_minutes_);
            prefs.end();
        }
#endif
    }
}
