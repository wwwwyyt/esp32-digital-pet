#pragma once

#include <cstdint>

namespace hal
{
    [[nodiscard]] std::uint32_t random_u32() noexcept;

#if !defined(ARDUINO)

    void set_random_seed(std::uint32_t seed) noexcept;
#endif
}
