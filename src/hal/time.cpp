#include "hal/time.h"

#if defined(ARDUINO)
#include <Arduino.h>
#else
#include <cstdint>
#endif

namespace hal
{
#if defined(ARDUINO)

    std::uint32_t now_ms() noexcept
    {
        return millis();
    }

#else

    namespace
    {
        std::uint32_t g_now_ms = 0;
    }

    std::uint32_t now_ms() noexcept
    {
        return g_now_ms;
    }

    void set_now_ms(std::uint32_t ms) noexcept
    {
        g_now_ms = ms;
    }

#endif
}
