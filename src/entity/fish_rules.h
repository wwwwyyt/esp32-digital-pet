#pragma once

#include <cstdint>

#include "entity/rule.h"

namespace entity
{
    [[nodiscard]] const Trigger *fish_rules() noexcept;
    [[nodiscard]] std::uint8_t fish_rule_count() noexcept;
}
