#include "gfx/transform.h"

#include <algorithm>
#include <cmath>

namespace gfx
{
    namespace
    {
        inline float clampf(float v, float lo, float hi) noexcept
        {
            return v < lo ? lo : (v > hi ? hi : v);
        }

        inline int round_i(float v) noexcept
        {
            return static_cast<int>(v + (v < 0.0f ? -0.5f : 0.5f));
        }

        inline constexpr float kFocalLength = 240.0f;
        inline constexpr float kPlaneDepth = 240.0f;

        struct Projection
        {
            float f;
            float depth;
            float sin_t;
            float cos_t;
        };

        inline Projection make_projection(float yaw) noexcept
        {
            Projection p{};
            p.sin_t = std::sin(yaw);
            p.cos_t = std::cos(yaw);
            p.f = kFocalLength;
            p.depth = kPlaneDepth;
            return p;
        }

        inline float project_x(const Projection &p, float X) noexcept
        {
            float den = p.f * p.cos_t - X * p.sin_t;

            if (std::fabs(den) < 1e-3f)
                den = den < 0.0f ? -1e-3f : 1e-3f;
            return X * p.depth / den;
        }

        inline void projected_edges(const Projection &p, float u_edge,
                                    float &x_left, float &x_right) noexcept
        {
            const float den_l = p.depth + (-u_edge) * p.sin_t;
            const float den_r = p.depth + (u_edge) * p.sin_t;
            if (std::fabs(den_l) > 1e-3f)
                x_left = p.f * (-u_edge) * p.cos_t / den_l;
            else
                x_left = -u_edge * p.cos_t;
            if (std::fabs(den_r) > 1e-3f)
                x_right = p.f * (u_edge) * p.cos_t / den_r;
            else
                x_right = u_edge * p.cos_t;
        }
    }

    Layout layout(const MonoImage &img, const Transform &t) noexcept
    {
        Layout l{};
        l.src_cx = img.w * 0.5f;
        l.src_cy = img.h * 0.5f;
        l.scale = clampf(t.scale, kMinScale, kMaxScale);
        l.dst_cx = t.x;
        l.dst_cy = t.y;
        const Projection p = make_projection(t.yaw);
        const float u_edge = l.src_cx * l.scale;
        float xl, xr;
        projected_edges(p, u_edge, xl, xr);
        if (!std::isfinite(xl))
            xl = -u_edge;
        if (!std::isfinite(xr))
            xr = u_edge;

        if (xr - xl < 1.0f)
        {
            const float mid = 0.5f * (xl + xr);
            xl = mid - 0.5f;
            xr = mid + 0.5f;
        }

        l.bounds_left = xl;
        l.bounds_right = xr;
        l.cos_yaw = clampf(std::cos(t.yaw), kMinCos, 1.0f);
        l.half_w = static_cast<std::int16_t>(std::max(1.0f, 0.5f * (xr - xl)));
        l.half_h = static_cast<std::int16_t>(l.src_cy < 1.0f ? 1 : round_i(l.src_cy));
        return l;
    }

    namespace
    {
        struct Scan
        {
            const MonoImage *img;
            std::uint16_t *frame;
            int frame_w, frame_h;
            int x0, y0, x1, y1;
            float src_cx, src_cy;
            int dst_cx, dst_cy;
            float inv_y;
            float inv_scale;
            float u_edge;
            bool  mirror;
            Projection proj;
        };

        bool prepare(Scan &s, const MonoImage &img, const Transform &t,
                     std::uint16_t *frame, int fw, int fh) noexcept
        {
            if (frame == nullptr || fw <= 0 || fh <= 0 || img.bits == nullptr || img.w == 0 || img.h == 0)
                return false;
            const Layout l = layout(img, t);
            s.img = &img;
            s.frame = frame;
            s.frame_w = fw;
            s.frame_h = fh;
            s.src_cx = l.src_cx;
            s.src_cy = l.src_cy;
            s.dst_cx = l.dst_cx;
            s.dst_cy = l.dst_cy;
            s.inv_y = 1.0f / l.scale;
            s.inv_scale = 1.0f / l.scale;
            s.u_edge = l.src_cx * l.scale;
            s.mirror = t.mirror;
            s.proj = make_projection(t.yaw);
            s.x0 = l.dst_cx + static_cast<int>(std::floor(l.bounds_left));
            s.x1 = l.dst_cx + static_cast<int>(std::ceil(l.bounds_right));
            s.y0 = l.dst_cy - l.half_h;
            s.y1 = l.dst_cy + l.half_h;

            if (s.x0 < 0)
                s.x0 = 0;
            if (s.y0 < 0)
                s.y0 = 0;
            if (s.x1 > fw - 1)
                s.x1 = fw - 1;
            if (s.y1 > fh - 1)
                s.y1 = fh - 1;
            return s.x1 >= s.x0 && s.y1 >= s.y0;
        }
    }

    std::uint32_t blit_transparent(std::uint16_t *frame, int frame_w, int frame_h,
                                   const MonoImage &img, const Transform &t) noexcept
    {
        Scan s{};
        if (!prepare(s, img, t, frame, frame_w, frame_h))
            return 0;
        const std::uint16_t fg = t.fg;
        std::uint32_t written = 0;

        for (int dy = s.y0; dy <= s.y1; ++dy)
        {
            const int sy = round_i(s.src_cy + (dy - s.dst_cy) * s.inv_y);
            if (static_cast<unsigned>(sy) >= static_cast<unsigned>(s.img->h))
                continue;
            const std::uint8_t *src_row = s.img->bits + static_cast<std::size_t>(sy) * s.img->stride;
            std::uint16_t *dst = frame + static_cast<std::size_t>(dy) * frame_w;

            for (int dx = s.x0; dx <= s.x1; ++dx)
            {
                const float X = static_cast<float>(dx - s.dst_cx);
                const float w = project_x(s.proj, X);
                if (std::fabs(w) > s.u_edge)
                    continue;
                int sx = round_i(s.src_cx + w * s.inv_scale);

                if (s.mirror)
                    sx = static_cast<int>(s.img->w) - 1 - sx;
                if (static_cast<unsigned>(sx) >= static_cast<unsigned>(s.img->w))
                    continue;
                const std::uint8_t byte = detail::read_flash(src_row + (sx >> 3));
                if (byte & (0x80u >> (sx & 7)))
                {
                    dst[dx] = fg;
                    ++written;
                }
            }
        }
        return written;
    }

    std::uint32_t blit_opaque(std::uint16_t *frame, int frame_w, int frame_h,
                              const MonoImage &img, const Transform &t) noexcept
    {
        Scan s{};
        if (!prepare(s, img, t, frame, frame_w, frame_h))
            return 0;
        const std::uint16_t fg = t.fg;
        const std::uint16_t bg = t.bg;
        std::uint32_t written = 0;

        for (int dy = s.y0; dy <= s.y1; ++dy)
        {
            const int sy = round_i(s.src_cy + (dy - s.dst_cy) * s.inv_y);
            std::uint16_t *dst = frame + static_cast<std::size_t>(dy) * frame_w;
            const bool row_in = static_cast<unsigned>(sy) < static_cast<unsigned>(s.img->h);
            const std::uint8_t *src_row = row_in
                                              ? s.img->bits + static_cast<std::size_t>(sy) * s.img->stride
                                              : nullptr;

            for (int dx = s.x0; dx <= s.x1; ++dx)
            {
                const float X = static_cast<float>(dx - s.dst_cx);
                const float w = project_x(s.proj, X);
                bool on = false;
                if (src_row != nullptr && std::fabs(w) <= s.u_edge)
                {
                    int sx = round_i(s.src_cx + w * s.inv_scale);

                    if (s.mirror)
                        sx = static_cast<int>(s.img->w) - 1 - sx;
                    if (static_cast<unsigned>(sx) < static_cast<unsigned>(s.img->w))
                    {
                        const std::uint8_t byte = detail::read_flash(src_row + (sx >> 3));
                        on = (byte & (0x80u >> (sx & 7))) != 0;
                    }
                }
                dst[dx] = on ? fg : bg;
            }
            written += static_cast<std::uint32_t>(s.x1 - s.x0 + 1);
        }
        return written;
    }
}
