#pragma once
#include <cstdint>

#include "hal/pin.h"

namespace led
{
    inline constexpr std::uint8_t pin = 8;
    enum class ActiveLevel : std::uint8_t
    {
        low,
        high
    };
    enum class State : std::uint8_t
    {
        off,
        on
    };

    class Led
    {
    public:
        constexpr Led(hal::OutputPin &pin, ActiveLevel active = ActiveLevel::low) noexcept
            : pin_{pin}, active_{active} {}
        void begin() noexcept
        {
            pin_.begin();
            off();
        }
        void on() noexcept
        {
            pin_.write(active_ == ActiveLevel::high);
            state_ = State::on;
        }
        void off() noexcept
        {
            pin_.write(active_ == ActiveLevel::low);
            state_ = State::off;
        }
        void toggle() noexcept { is_on() ? off() : on(); }
        [[nodiscard]] bool is_on() const noexcept { return state_ == State::on; }

    private:
        hal::OutputPin &pin_;
        ActiveLevel active_;
        State state_ = State::off;
    };

    class Blinker
    {
    public:
        constexpr Blinker(Led &led, std::uint32_t period_ms) noexcept
            : led_{led}, period_ms_{period_ms} {}
        void update(std::uint32_t now_ms) noexcept
        {
            if (now_ms - last_ms_ >= period_ms_)
            {
                last_ms_ = now_ms;
                led_.toggle();
            }
        }

    private:
        Led &led_;
        std::uint32_t period_ms_;
        std::uint32_t last_ms_ = 0;
    };
}
