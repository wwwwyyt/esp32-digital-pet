#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>

#include "gfx/mono_image.h"
#include "gfx/transform.h"
#include "gfx/images/fish.h"
#include "gfx/images/shrimp.h"

namespace
{
    constexpr int kW = 160;
    constexpr int kH = 128;

    void write_ppm(const char *path, const std::vector<std::uint16_t> &frame, int w, int h)
    {
        FILE *f = std::fopen(path, "wb");
        if (!f)
        {
            std::perror("open");
            return;
        }
        std::fprintf(f, "P6\n%d %d\n255\n", w, h);
        std::vector<unsigned char> rgb(static_cast<std::size_t>(w) * h * 3);
        for (std::size_t i = 0; i < frame.size(); ++i)
        {
            const std::uint16_t c = frame[i];
            rgb[i * 3 + 0] = static_cast<unsigned char>(((c >> 11) & 0x1F) * 255 / 31);
            rgb[i * 3 + 1] = static_cast<unsigned char>(((c >> 5) & 0x3F) * 255 / 63);
            rgb[i * 3 + 2] = static_cast<unsigned char>((c & 0x1F) * 255 / 31);
        }
        std::fwrite(rgb.data(), 1, rgb.size(), f);
        std::fclose(f);
        std::printf("wrote %s\n", path);
    }

    void render_one(std::vector<std::uint16_t> &frame, const gfx::MonoImage &img,
                    float yaw_deg, float scale, std::uint16_t fg = 0xFFFF)
    {
        std::fill(frame.begin(), frame.end(), 0x0000);
        gfx::Transform t{};
        t.x = kW / 2;
        t.y = kH / 2;
        t.yaw = yaw_deg * 3.14159265f / 180.0f;
        t.scale = scale;
        t.fg = fg;
        t.bg = 0x0000;
        gfx::blit_transparent(frame.data(), kW, kH, img, t);
    }
}

int main(int argc, char **argv)
{
    const char *outdir = argc > 1 ? argv[1] : ".";
    const float yaws[] = {-80, -60, -40, -20, 0, 20, 40, 60, 80};
    std::vector<std::uint16_t> frame(static_cast<std::size_t>(kW) * kH);

    for (float y : yaws)
    {
        char path[512];
        std::snprintf(path, sizeof(path), "%s/fish_yaw_%+03d.ppm", outdir, static_cast<int>(y));
        render_one(frame, gfx::images::kFish, y, 1.0f);
        write_ppm(path, frame, kW, kH);
    }

    for (float s : {1.0f, 0.6f, 0.3f, 0.1f})
    {
        char path[512];
        std::snprintf(path, sizeof(path), "%s/shrimp_scale_%02d.ppm", outdir, static_cast<int>(s * 100));
        render_one(frame, gfx::images::kShrimp, 0.0f, s);
        write_ppm(path, frame, kW, kH);
    }

    for (float y : {0.0f, 45.0f, 75.0f})
    {
        char path[512];
        std::snprintf(path, sizeof(path), "%s/fish_far_yaw%02d.ppm", outdir, static_cast<int>(y));
        render_one(frame, gfx::images::kFish, y, 0.45f);
        write_ppm(path, frame, kW, kH);
    }

    {
        std::fill(frame.begin(), frame.end(), 0x0000);
        gfx::Transform t{};
        t.x = -50;
        t.y = -30;
        t.yaw = 0.5f;
        t.scale = 2.0f;
        t.fg = 0xFFFF;
        std::uint32_t n = gfx::blit_transparent(frame.data(), kW, kH, gfx::images::kFish, t);
        std::printf("off-screen blit wrote %u px (expect >=0, no crash)\n", n);
    }
    return 0;
}
