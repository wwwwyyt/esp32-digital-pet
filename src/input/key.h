#pragma once

#include <cstdint>

namespace input
{
    enum class Key : std::uint8_t
    {
        none,
        forward,
        backward,
        confirm,
        back,
    };
}
