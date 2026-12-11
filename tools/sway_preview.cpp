#include <cstdio>
#include <vector>

#include "entity/fish.h"
#include "entity/stage.h"
#include "gfx/images/fish.h"
#include "hal/random.h"

namespace
{
    constexpr int kW = 160, kH = 128;

    void write_ppm(const char *path, const std::uint16_t *frame, int w, int h)
    {
        FILE *f = std::fopen(path, "wb");
        if (!f)
            return;
        std::fprintf(f, "P6\n%d %d\n255\n", w, h);
        std::vector<unsigned char> rgb(static_cast<std::size_t>(w) * h * 3);
        for (int i = 0; i < w * h; ++i)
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
    hal::set_random_seed(12345u);
    entity::Fish fish;
    fish.set_bounds(kW, kH);
    fish.set_image(gfx::images::kFish);
    fish.set_rgb(0x40, 0xE0, 0xFF);
    fish.set_background(0x0000);
    fish.set_scale(0.55f);
    fish.set_yaw_range(70.0f, 3.0f);
    fish.set_curve_yaw(gfx::ease::Curve::sine_in_out);
    fish.set_center(kW / 2, kH / 2);
    fish.set_idle_speed(18.0f, 34.0f);
    fish.set_idle_leg_ms(1200u, 2600u);
    entity::Stage stage;
    stage.begin(kW, kH);
    stage.activate(&fish);
    constexpr int kFrames = 8;
    constexpr std::uint32_t kStepMs = 900;
    std::uint32_t now = 0;
    stage.update(now);

    for (int i = 0; i < kFrames; ++i)
    {
        const std::uint32_t target = kStepMs * static_cast<std::uint32_t>(i);
        while (now < target)
        {
            const std::uint32_t remain = target - now;
            now += (remain > 10u) ? 10u : remain;
            stage.update(now);
        }
        stage.draw();
        const gfx::Pose &p = fish.pose();
        char path[512];
        std::snprintf(path, sizeof(path), "%s/idle_%02d.ppm", outdir, i);
        write_ppm(path, stage.frame(), kW, kH);
        std::printf("t=%.1fs pos=(%6.1f,%6.1f) yaw=%+6.1f mirror=%d -> %s\n",
                    target / 1000.0, p.x, p.y, p.yaw_deg, p.mirror ? 1 : 0, path);
    }
    return 0;
}
