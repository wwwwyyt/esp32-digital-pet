#include "hal/esp32_pin.h"
#include <Arduino.h>

namespace hal
{
    void Esp32OutputPin::begin() noexcept { pinMode(pin_, OUTPUT); }

    void Esp32OutputPin::write(bool high) noexcept
    {
        digitalWrite(pin_, high ? HIGH : LOW);
    }

    bool Esp32OutputPin::read() const noexcept
    {
        return digitalRead(pin_) == HIGH;
    }
}
