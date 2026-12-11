#pragma once

#include <cstdint>

namespace hal
{
    class OutputPin
    {
    public:
        virtual ~OutputPin() = default;
        virtual void begin() noexcept = 0;
        virtual void write(bool high) noexcept = 0;
        [[nodiscard]] virtual bool read() const noexcept = 0;
    };
}
