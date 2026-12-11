#pragma once

#include <cstdint>

#include "gfx/mono_image.h"
#include "gfx/sprite.h"

namespace entity
{
    class Entity
    {
    public:
        virtual ~Entity() = default;
        virtual void update(std::uint32_t dt_ms) noexcept = 0;
        [[nodiscard]] virtual const gfx::Pose &pose() const noexcept = 0;
        [[nodiscard]] virtual const gfx::MonoImage *image() const noexcept = 0;
        [[nodiscard]] virtual std::uint16_t color() const noexcept = 0;
        [[nodiscard]] virtual std::uint16_t background() const noexcept = 0;
        [[nodiscard]] virtual bool visible() const noexcept = 0;
    };
}
