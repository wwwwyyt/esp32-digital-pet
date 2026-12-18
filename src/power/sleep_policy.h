#pragma once

#include <cstdint>

namespace power
{
    enum class SleepPolicy : std::uint8_t
    {
        seconds15,
        seconds30,
        minutes1,
        minutes5,
        always_on,
        count,
    };

    inline constexpr std::uint8_t kSleepPolicyCount = static_cast<std::uint8_t>(SleepPolicy::count);

    [[nodiscard]] std::uint32_t sleep_timeout_ms(SleepPolicy policy) noexcept;
    [[nodiscard]] const char *sleep_policy_label(SleepPolicy policy) noexcept;

    class SleepSettings
    {
    public:
        void begin() noexcept;
        [[nodiscard]] SleepPolicy policy() const noexcept { return policy_; }
        [[nodiscard]] std::uint32_t timeout_ms() const noexcept { return sleep_timeout_ms(policy_); }
        void set_policy(SleepPolicy policy) noexcept;

    private:
        SleepPolicy policy_ = SleepPolicy::seconds30;

        void load() noexcept;
        void save() noexcept;
    };
}
