#pragma once

#include "hal/pin.h"

namespace hal
{
    class Esp32OutputPin final : public OutputPin
    {
    public:
        explicit constexpr Esp32OutputPin(std::uint8_t pin) noexcept : pin_{pin} {}
        void begin() noexcept override;
        void write(bool high) noexcept override;
        [[nodiscard]] bool read() const noexcept override;

    private:
        std::uint8_t pin_;
    };
}
