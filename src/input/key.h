#pragma once

#include <cstdint>

namespace input
{
    enum class Key : std::uint8_t
    {
        none,
        up,
        down,
        left,
        right,
        confirm,
    };
}
