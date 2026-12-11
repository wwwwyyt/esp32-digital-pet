#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

#include "gfx/mono_image.h"
#include "gfx/transform.h"

namespace
{
    constexpr int kW = 160, kH = 128;
    constexpr int RW = 120, RH = 50;

    std::vector<std::uint8_t> make_stripes()
    {
        const int stride = (RW + 7) / 8;
        std::vector<std::uint8_t> bits(stride * RH, 0);
        for (int y = 0; y < RH; ++y)
            for (int x = 0; x < RW; ++x)
            {
                const bool on = (x % 10) < 2;
                if (on)
                    bits[y * stride + (x >> 3)] |= 0x80 >> (x & 7);
            }
        return bits;
    }

    void write_ppm(const char *path, const std::vector<std::uint16_t> &frame)
    {
        FILE *f = std::fopen(path, "wb");
        if (!f)
            return;
        std::fprintf(f, "P6\n%d %d\n255\n", kW, kH);
        std::vector<unsigned char> rgb(static_cast<std::size_t>(kW) * kH * 3);
        for (std::size_t i = 0; i < frame.size(); ++i)
        {
            const std::uint16_t c = frame[i];
            rgb[i * 3 + 0] = static_cast<unsigned char>(((c >> 11) & 0x1F) * 255 / 31);
            rgb[i * 3 + 1] = static_cast<unsigned char>(((c >> 5) & 0x3F) * 255 / 63);
            rgb[i * 3 + 2] = static_cast<unsigned char>((c & 0x1F) * 255 / 31);
        }
        std::fwrite(rgb.data(), 1, rgb.size(), f);
        std::fclose(f);
    }
}

int main(int argc, char **argv)
{
    const char *outdir = argc > 1 ? argv[1] : ".";
    std::vector<std::uint8_t> bits = make_stripes();
    gfx::MonoImage img{};
    img.w = RW;
    img.h = RH;
    img.stride = static_cast<std::uint8_t>((RW + 7) / 8);
    img.bits = bits.data();
    std::vector<std::uint16_t> frame(static_cast<std::size_t>(kW) * kH);
    const int mid = kH / 2;

    for (float yaw_deg : {0.0f, 30.0f, 55.0f})
    {
        std::fill(frame.begin(), frame.end(), 0);
        gfx::Transform t{};
        t.x = kW / 2;
        t.y = kH / 2;
        t.yaw = yaw_deg * 3.14159265f / 180.0f;
        t.scale = 1.0f;
        t.fg = 0xFFFF;
        gfx::blit_transparent(frame.data(), kW, kH, img, t);
        std::printf("yaw=%+5.1f  中线上的条纹位置:", yaw_deg);
        int prev = -1;
        std::vector<int> gaps;
        for (int x = 0; x < kW; ++x)
        {
            if (frame[mid * kW + x])
            {
                if (prev < 0 || x - prev > 2)
                {
                    std::printf(" %d", x);
                    if (prev >= 0)
                        gaps.push_back(x - prev);
                }
                prev = x;
            }
        }
        std::printf("\n           间距:");
        for (int g : gaps)
            std::printf(" %d", g);
        std::printf("\n\n");
        char path[512];
        std::snprintf(path, sizeof(path), "%s/stripe_yaw%+03d.ppm", outdir, static_cast<int>(yaw_deg));
        write_ppm(path, frame);
    }
    return 0;
}
