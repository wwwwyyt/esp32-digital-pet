#pragma once

#include "input/buttons.h"
#include "net/wifi_manager.h"

namespace console
{
    void begin() noexcept;
    void update(input::Buttons &buttons, net::WifiManager &wifi) noexcept;
}
