#pragma once

#include <cstdint>

#include "input/key.h"

namespace input
{
    class Buttons
    {
    public:
        static constexpr std::uint8_t kQueueCapacity = 8;

        void begin() noexcept;
        void update(std::uint32_t now_ms) noexcept;
        bool pop(Key &out) noexcept;
        [[nodiscard]] bool pending() const noexcept { return count_ != 0; }
        void inject(Key key) noexcept;
        [[nodiscard]] bool raw_high_at(std::uint8_t index) const noexcept;
        [[nodiscard]] bool pressed_at(std::uint8_t index) const noexcept;
        [[nodiscard]] bool active_high() const noexcept;

    private:
        struct Button
        {
            std::uint8_t pin;
            Key key;
            bool raw;
            bool stable;
            bool long_fired;
            std::uint32_t changed_ms;
            std::uint32_t press_ms;
        };

        static constexpr std::uint8_t kCount = 4;
        static constexpr std::uint32_t kDebounceMs = 20;
        static constexpr std::uint32_t kLongPressMs = 800;

        Button buttons_[kCount]{};
        Key queue_[kQueueCapacity]{};
        std::uint8_t head_ = 0;
        std::uint8_t tail_ = 0;
        std::uint8_t count_ = 0;
        bool initialized_ = false;

        void push(Key key) noexcept;
    };
}
