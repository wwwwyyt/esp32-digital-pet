#include "input/buttons.h"

#if defined(ARDUINO)
#include <Arduino.h>
#endif

namespace input
{
    namespace
    {
        constexpr std::uint8_t kPins[5] = {4, 2, 0, 20, 21};
        constexpr Key kKeys[5] = {Key::up, Key::down, Key::left, Key::right, Key::confirm};

        inline bool pin_high(std::uint8_t pin) noexcept
        {
#if defined(ARDUINO)
            return digitalRead(pin) == HIGH;
#else
            (void)pin;
            return true;
#endif
        }
    }

    void Buttons::begin() noexcept
    {
#if defined(ARDUINO)
        for (std::uint8_t i = 0; i < kCount; ++i)
            pinMode(kPins[i], INPUT_PULLUP);
#endif

        for (std::uint8_t i = 0; i < kCount; ++i)
        {
            buttons_[i].pin = kPins[i];
            buttons_[i].key = kKeys[i];
            buttons_[i].raw = true;
            buttons_[i].stable = true;
            buttons_[i].changed_ms = 0;
        }

        head_ = 0;
        tail_ = 0;
        count_ = 0;
    }

    void Buttons::update(std::uint32_t now_ms) noexcept
    {
        for (std::uint8_t i = 0; i < kCount; ++i)
        {
            Button &b = buttons_[i];
            const bool raw = pin_high(b.pin);
            if (raw != b.raw)
            {
                b.raw = raw;
                b.changed_ms = now_ms;
            }

            if (b.raw == b.stable)
                continue;
            if (now_ms - b.changed_ms < kDebounceMs)
                continue;

            b.stable = b.raw;
            if (!b.stable)
                push(b.key);
        }
    }

    bool Buttons::pop(Key &out) noexcept
    {
        if (count_ == 0)
            return false;
        out = queue_[head_];
        head_ = static_cast<std::uint8_t>((head_ + 1) % kQueueCapacity);
        --count_;
        return true;
    }

    void Buttons::inject(Key key) noexcept
    {
        if (key == Key::none)
            return;
        push(key);
    }

    bool Buttons::held(Key key) const noexcept
    {
        for (std::uint8_t i = 0; i < kCount; ++i)
        {
            if (buttons_[i].key == key)
                return !buttons_[i].stable;
        }
        return false;
    }

    void Buttons::push(Key key) noexcept
    {
        if (count_ >= kQueueCapacity)
            return;
        queue_[tail_] = key;
        tail_ = static_cast<std::uint8_t>((tail_ + 1) % kQueueCapacity);
        ++count_;
    }
}
