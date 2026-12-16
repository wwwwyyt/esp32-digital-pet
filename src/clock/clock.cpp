#include "clock/clock.h"

#include <algorithm>
#include <ctime>

#if defined(ARDUINO)
#include <Arduino.h>
#include <Preferences.h>
#include <esp_sntp.h>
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
        save();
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
