#pragma once

#include <cstdint>
#include <cstring>

namespace input
{
    enum class Key : std::uint8_t
    {
        none,
        forward,
        backward,
        confirm,
        back,
        confirm_long,
    };

    [[nodiscard]] inline Key key_from_name(const char *name) noexcept
    {
        if (name == nullptr)
            return Key::none;
        if (std::strcmp(name, "forward") == 0)
            return Key::forward;
        if (std::strcmp(name, "backward") == 0)
            return Key::backward;
        if (std::strcmp(name, "confirm") == 0 || std::strcmp(name, "ok") == 0)
            return Key::confirm;
        if (std::strcmp(name, "back") == 0)
            return Key::back;
        if (std::strcmp(name, "long") == 0 || std::strcmp(name, "confirm_long") == 0)
            return Key::confirm_long;
        return Key::none;
    }
}
