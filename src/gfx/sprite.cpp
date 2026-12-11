#include "gfx/sprite.h"

#include <cmath>

#include "gfx/transform.h"

namespace gfx
{
    namespace
    {
        constexpr float kDegToRad = 3.14159265358979323846f / 180.0f;
    }

    std::uint32_t draw(std::uint16_t *frame, int frame_w, int frame_h,
                       const MonoImage &img, const Pose &pose,
                       std::uint16_t fg) noexcept
    {
        Transform t{};
        t.x = static_cast<std::int16_t>(std::lround(pose.x));
        t.y = static_cast<std::int16_t>(std::lround(pose.y));
        t.yaw = pose.yaw_deg * kDegToRad;
        t.scale = pose.scale;
        t.mirror = pose.mirror;
        t.fg = fg;
        return blit_transparent(frame, frame_w, frame_h, img, t);
    }
}
