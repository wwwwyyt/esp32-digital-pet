#pragma once

#include <cstdint>

namespace hal
{
    [[nodiscard]] std::uint32_t now_ms() noexcept;

#if !defined(ARDUINO)

    void set_now_ms(std::uint32_t ms) noexcept;
#endif
}
