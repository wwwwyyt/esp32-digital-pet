#include <chrono>
#include <cstdio>
#include <vector>

#include "gfx/mono_image.h"
#include "gfx/transform.h"
#include "gfx/images/fish.h"
#include "gfx/images/shrimp.h"

int main()
{
    constexpr int W = 128, H = 160;
    std::vector<std::uint16_t> frame(static_cast<std::size_t>(W) * H);
    constexpr int kIters = 20000;
    auto run = [&](const gfx::MonoImage &img, float yaw, float scale, const char *label)
    {
        gfx::Transform t{};
        t.x = W / 2;
        t.y = H / 2;
        t.yaw = yaw;
        t.scale = scale;
        t.fg = 0xFFFF;
        gfx::blit_transparent(frame.data(), W, H, img, t);
        auto t0 = std::chrono::high_resolution_clock::now();
        std::uint32_t px = 0;
        for (int i = 0; i < kIters; ++i)
        {
            for (auto &c : frame)
                c = 0;
            px += gfx::blit_transparent(frame.data(), W, H, img, t);
        }
        auto t1 = std::chrono::high_resolution_clock::now();
        const double us = std::chrono::duration<double, std::micro>(t1 - t0).count() / kIters;
        std::printf("%-28s %8.2f us/frame (%.0f fps)  wrote %u px/frame\n",
                    label, us, 1e6 / us, px / kIters);
    };
    const float pi = 3.14159265f;
    run(gfx::images::kFish, 0.0f, 1.0f, "fish yaw=0 scale=1");
    run(gfx::images::kFish, 40.0f * pi / 180, 1.0f, "fish yaw=40 scale=1");
    run(gfx::images::kFish, 75.0f * pi / 180, 0.5f, "fish yaw=75 scale=0.5");
    run(gfx::images::kShrimp, 0.0f, 1.0f, "shrimp yaw=0 scale=1");
    run(gfx::images::kShrimp, 0.0f, 0.25f, "shrimp yaw=0 scale=0.25");
    return 0;
}
