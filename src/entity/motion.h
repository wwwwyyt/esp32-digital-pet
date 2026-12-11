#pragma once

#include <cstdint>

namespace entity
{
    enum class Edge : std::uint8_t
    {
        wrap,
        bounce,
        clamp,
        none,
    };
}
