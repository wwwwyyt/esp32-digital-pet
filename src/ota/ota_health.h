#pragma once

#include <cstdint>

namespace ota
{
    class Health
    {
    public:
        void begin() noexcept;
        void update(std::uint32_t now_ms) noexcept;

        [[nodiscard]] bool pending() const noexcept { return pending_; }

    private:
        bool pending_ = false;
        std::uint32_t started_ms_ = 0;
    };
}
