#include "hal/random.h"

#if defined(ARDUINO)
#include <esp_random.h>
#endif

namespace hal
{
#if defined(ARDUINO)

    std::uint32_t random_u32() noexcept
    {
        return esp_random();
    }

#else

    namespace
    {
        std::uint32_t g_state = 0x9E3779B9u;

        std::uint32_t xorshift32() noexcept
        {
            std::uint32_t x = g_state;
            x ^= x << 13;
            x ^= x >> 17;
            x ^= x << 5;
            g_state = x;
            return x;
        }
    }

    std::uint32_t random_u32() noexcept
    {
        return xorshift32();
    }

    void set_random_seed(std::uint32_t seed) noexcept
    {
        g_state = (seed == 0u) ? 1u : seed;
    }

#endif
}
