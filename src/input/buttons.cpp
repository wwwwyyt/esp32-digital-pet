#include "input/buttons.h"

#if defined(ARDUINO)
#include <Arduino.h>
#endif

#ifndef PET_BUTTON_ACTIVE_LOW
#define PET_BUTTON_ACTIVE_LOW 1
#endif

namespace input
{
    namespace
    {
        constexpr std::uint8_t kPins[4] = {0, 2, 4, 20};
        constexpr Key kKeys[4] = {Key::confirm, Key::forward, Key::backward, Key::back};
        constexpr bool kActiveLow = PET_BUTTON_ACTIVE_LOW != 0;

        inline bool pin_high(std::uint8_t pin) noexcept
        {
#if defined(ARDUINO)
            return digitalRead(pin) == HIGH;
#else
            (void)pin;
            return true;
#endif
        }

        inline bool pressed_level(std::uint8_t pin) noexcept
        {
            const bool high = pin_high(pin);
            return kActiveLow ? !high : high;
        }
    }

    void Buttons::begin() noexcept
    {
#if defined(ARDUINO)
        for (std::uint8_t i = 0; i < kCount; ++i)
            pinMode(kPins[i], kActiveLow ? INPUT_PULLUP : INPUT_PULLDOWN);
#endif

        for (std::uint8_t i = 0; i < kCount; ++i)
        {
            buttons_[i].pin = kPins[i];
            buttons_[i].key = kKeys[i];
            buttons_[i].raw = false;
            buttons_[i].stable = false;
            buttons_[i].long_fired = false;
            buttons_[i].changed_ms = 0;
            buttons_[i].press_ms = 0;
        }

        initialized_ = false;
        head_ = 0;
        tail_ = 0;
        count_ = 0;
    }

    void Buttons::update(std::uint32_t now_ms) noexcept
    {
        if (!initialized_)
        {
            for (std::uint8_t i = 0; i < kCount; ++i)
            {
                const bool pressed = pressed_level(buttons_[i].pin);
                buttons_[i].raw = pressed;
                buttons_[i].stable = pressed;
                buttons_[i].changed_ms = now_ms;
                buttons_[i].press_ms = now_ms;
                buttons_[i].long_fired = pressed && buttons_[i].key == Key::confirm;
            }
            initialized_ = true;
            return;
        }

        for (std::uint8_t i = 0; i < kCount; ++i)
        {
            Button &b = buttons_[i];
            const bool raw = pressed_level(b.pin);
            if (raw != b.raw)
            {
                b.raw = raw;
                b.changed_ms = now_ms;
            }

            if (b.key == Key::confirm && b.stable && b.raw && !b.long_fired &&
                now_ms - b.press_ms >= kLongPressMs)
            {
                b.long_fired = true;
                push(Key::confirm_long);
            }

            if (b.raw == b.stable)
                continue;
            if (now_ms - b.changed_ms < kDebounceMs)
                continue;

            b.stable = b.raw;
            if (b.stable)
            {
                if (b.key == Key::confirm)
                {
                    b.press_ms = now_ms;
                    b.long_fired = false;
                }
                else
                {
                    push(b.key);
                }
            }
            else
            {
                if (b.key == Key::confirm && !b.long_fired)
                    push(b.key);
                b.long_fired = false;
            }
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

    bool Buttons::raw_high_at(std::uint8_t index) const noexcept
    {
        if (index >= kCount)
            return false;
        return pin_high(buttons_[index].pin);
    }

    bool Buttons::pressed_at(std::uint8_t index) const noexcept
    {
        if (index >= kCount)
            return false;
        return buttons_[index].stable;
    }

    bool Buttons::active_high() const noexcept
    {
        return !kActiveLow;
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
