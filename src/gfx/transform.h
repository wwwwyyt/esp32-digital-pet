#pragma once

#include <cstdint>

#include "gfx/mono_image.h"

namespace gfx
{
    struct Transform
    {
        std::int16_t x = 0;
        std::int16_t y = 0;
        float scale = 1.0f;
        float yaw = 0.0f;
        bool mirror = false;
        std::uint16_t fg = 0xFFFF;
        std::uint16_t bg = 0x0000;
    };

    struct Layout
    {
        float src_cx;
        float src_cy;
        float scale;
        float cos_yaw;
        float bounds_left;
        float bounds_right;
        std::int16_t dst_cx;
        std::int16_t dst_cy;
        std::int16_t half_w;
        std::int16_t half_h;
    };
    inline constexpr float kMinCos = 0.02f;
    inline constexpr float kMinScale = 1.0f / 16.0f;
    inline constexpr float kMaxScale = 4.0f;
    [[nodiscard]] Layout layout(const MonoImage &img, const Transform &t) noexcept;

    std::uint32_t blit_transparent(std::uint16_t *frame, int frame_w, int frame_h,
                                   const MonoImage &img, const Transform &t) noexcept;

    std::uint32_t blit_opaque(std::uint16_t *frame, int frame_w, int frame_h,
                              const MonoImage &img, const Transform &t) noexcept;
}
