#include "power/sleep_policy.h"

#if defined(ARDUINO)
#include <Preferences.h>
#endif

namespace power
{
    std::uint32_t sleep_timeout_ms(SleepPolicy policy) noexcept
    {
        switch (policy)
        {
        case SleepPolicy::seconds15:
            return 15u * 1000u;
        case SleepPolicy::seconds30:
            return 30u * 1000u;
        case SleepPolicy::minutes1:
            return 60u * 1000u;
        case SleepPolicy::minutes5:
            return 300u * 1000u;
        case SleepPolicy::always_on:
            return 0;
        default:
            return 30u * 1000u;
        }
    }

    const char *sleep_policy_label(SleepPolicy policy) noexcept
    {
        switch (policy)
        {
        case SleepPolicy::seconds15:
            return "15秒";
        case SleepPolicy::seconds30:
            return "30秒";
        case SleepPolicy::minutes1:
            return "1分钟";
        case SleepPolicy::minutes5:
            return "5分钟";
        case SleepPolicy::always_on:
            return "常亮";
        default:
            return "";
        }
    }

    void SleepSettings::begin() noexcept
    {
        load();
    }

    void SleepSettings::set_policy(SleepPolicy policy) noexcept
    {
        if (static_cast<std::uint8_t>(policy) >= kSleepPolicyCount)
            return;
        policy_ = policy;
        save();
    }

    void SleepSettings::load() noexcept
    {
#if defined(ARDUINO)
        Preferences prefs;
        if (prefs.begin("power", true))
        {
            const std::uint8_t value = prefs.getUChar("sleep", static_cast<std::uint8_t>(SleepPolicy::seconds30));
            prefs.end();
            if (value < kSleepPolicyCount)
                policy_ = static_cast<SleepPolicy>(value);
        }
#endif
    }

    void SleepSettings::save() noexcept
    {
#if defined(ARDUINO)
        Preferences prefs;
        if (prefs.begin("power", false))
        {
            prefs.putUChar("sleep", static_cast<std::uint8_t>(policy_));
            prefs.end();
        }
#endif
    }
}
