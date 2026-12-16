#pragma once

#include <cstdint>

#include "clock/date_time.h"

namespace timekeeper
{
    void draw_clock(std::uint16_t *frame, int width, int height,
                    const DateTime &now) noexcept;
}
