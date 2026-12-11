#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

#include "gfx/mono_image.h"
#include "gfx/transform.h"

namespace
{
    constexpr int kW = 160, kH = 128;
    constexpr int IW = 160, IH = 40;
    constexpr int kBar = 8;

    std::vector<std::uint8_t> make_bars()
    {
        const int stride = (IW + 7) / 8;
        std::vector<std::uint8_t> bits(stride * IH, 0);
        for (int y = 0; y < IH; ++y)
            for (int x = 0; x < IW; ++x)
            {
                const bool on = (x < kBar) || (x >= IW - kBar);
                if (on)
                    bits[y * stride + (x >> 3)] |= 0x80 >> (x & 7);
            }
        return bits;
    }

    int count_clusters(const std::vector<std::uint16_t> &frame, int &xmin, int &xmax)
    {
        xmin = -1;
        xmax = -1;
        int clusters = 0;
        bool in = false;
        for (int x = 0; x < kW; ++x)
        {
            bool col = false;
            for (int y = 0; y < kH; ++y)
                if (frame[y * kW + x])
                {
                    col = true;
                    break;
                }
            if (col)
            {
                if (xmin < 0)
                    xmin = x;
                xmax = x;
                if (!in)
                {
                    ++clusters;
                    in = true;
                }
            }
            else
                in = false;
        }
        return clusters;
    }
}

int main()
{
    std::vector<std::uint8_t> bits = make_bars();
    gfx::MonoImage img{};
    img.w = IW;
    img.h = IH;
    img.stride = static_cast<std::uint8_t>((IW + 7) / 8);
    img.bits = bits.data();
    std::vector<std::uint16_t> frame(static_cast<std::size_t>(kW) * kH);
    int fails = 0;

    for (float s : {1.0f, 0.8f, 0.5f, 0.25f, 0.125f})
    {
        std::fill(frame.begin(), frame.end(), 0);
        gfx::Transform t{};
        t.x = kW / 2;
        t.y = kH / 2;
        t.yaw = 0.0f;
        t.scale = s;
        t.fg = 0xFFFF;
        gfx::blit_transparent(frame.data(), kW, kH, img, t);
        int xmin, xmax;
        const int clusters = count_clusters(frame, xmin, xmax);
        const int span = (xmin < 0) ? 0 : (xmax - xmin + 1);
        const int expect_span = static_cast<int>(std::lround(IW * s));
        const bool ok = (clusters == 2) && (std::abs(span - expect_span) <= 2);
        if (!ok)
            ++fails;
        std::printf("scale=%.3f  簇=%d (期望 2)  跨度=%3d (期望 %3d)  %s\n",
                    s, clusters, span, expect_span, ok ? "PASS" : "FAIL");
    }

    std::printf("\n%s\n", fails == 0 ? "全部通过" : "存在失败");
    return fails == 0 ? 0 : 1;
}
