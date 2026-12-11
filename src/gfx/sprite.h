#pragma once

#include <cstdint>

#include "gfx/mono_image.h"

namespace gfx
{
    struct Pose
    {
        float x = 0.0f;
        float y = 0.0f;
        float yaw_deg = 0.0f;
        float scale = 1.0f;
        bool mirror = false;
    };

    std::uint32_t draw(std::uint16_t *frame, int frame_w, int frame_h,
                       const MonoImage &img, const Pose &pose,
                       std::uint16_t fg) noexcept;
}
