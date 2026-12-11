#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

#include "entity/fish.h"
#include "entity/stage.h"
#include "gfx/ease.h"
#include "gfx/mono_image.h"

namespace
{
    constexpr int kW = 160, kH = 128;
    int fails = 0;

    void expect(bool ok, const char *what)
    {
        if (!ok)
        {
            ++fails;
            std::printf("  FAIL: %s\n", what);
        }
    }

    void check_curves()
    {
        struct Named
        {
            gfx::ease::Curve c;
            const char *name;
        };
        const Named all[] = {
            {gfx::ease::Curve::linear, "linear"},
            {gfx::ease::Curve::sine_in, "sine_in"},
            {gfx::ease::Curve::sine_out, "sine_out"},
            {gfx::ease::Curve::sine_in_out, "sine_in_out"},
            {gfx::ease::Curve::quad_in, "quad_in"},
            {gfx::ease::Curve::quad_out, "quad_out"},
            {gfx::ease::Curve::quad_in_out, "quad_in_out"},
            {gfx::ease::Curve::cubic_in_out, "cubic_in_out"},
            {gfx::ease::Curve::trapezoid, "trapezoid"},
        };
        std::printf("曲线性质检查\n");
        for (const auto &n : all)
        {
            const float f0 = gfx::ease::apply(n.c, 0.0f);
            const float f1 = gfx::ease::apply(n.c, 1.0f);
            bool mono = true, inrange = true;
            float prev = -1.0f;
            for (int i = 0; i <= 200; ++i)
            {
                const float t = i / 200.0f;
                const float v = gfx::ease::apply(n.c, t);
                if (v < prev - 1e-6f)
                    mono = false;
                if (v < -1e-6f || v > 1.0f + 1e-6f)
                    inrange = false;
                prev = v;
            }
            std::printf("  %-13s f(0)=%.3f f(1)=%.3f 单调=%s\n", n.name, f0, f1,
                        mono ? "是" : "否");
            expect(std::fabs(f0) < 1e-5f, n.name);
            expect(std::fabs(f1 - 1.0f) < 1e-5f, n.name);
            expect(mono, n.name);
            expect(inrange, n.name);
        }
    }

    void check_trapezoid_plateau()
    {
        std::printf("梯形曲线中段匀速检查（ramp=0.25）\n");
        const float r = 0.25f;
        const float step = 0.1f;
        float deltas[5];
        for (int i = 0; i < 5; ++i)
        {
            const float a = r + i * step;
            const float b = a + step;
            deltas[i] = gfx::ease::trapezoid(b, r) - gfx::ease::trapezoid(a, r);
        }
        const float mid = deltas[1];
        for (int i = 1; i <= 3; ++i)
        {
            if (std::fabs(deltas[i] - mid) > 1e-4f)
            {
                ++fails;
                std::printf("  FAIL: 中段增量不一致 %.5f vs %.5f\n", deltas[i], mid);
            }
        }
        std::printf("  中段增量: %.5f %.5f %.5f (应相等)\n", deltas[1], deltas[2], deltas[3]);
        float maxdiff = 0.0f;
        for (int i = 0; i <= 100; ++i)
        {
            const float t = i / 100.0f;
            const float a = gfx::ease::trapezoid(t, 0.5f);
            const float b = gfx::ease::apply(gfx::ease::Curve::sine_in_out, t);
            maxdiff = std::max(maxdiff, std::fabs(a - b));
        }
        std::printf("  ramp=0.5 与 sine_in_out 最大差异: %.6f\n", maxdiff);
        expect(maxdiff < 1e-4f, "trapezoid(ramp=0.5) == sine_in_out");
    }

    std::vector<std::uint8_t> g_bits;
    gfx::MonoImage g_img{};

    void make_block()
    {
        constexpr int S = 8;
        const int stride = (S + 7) / 8;
        g_bits.assign(stride * S, 0xFF);
        g_img.w = S;
        g_img.h = S;
        g_img.stride = static_cast<std::uint8_t>(stride);
        g_img.bits = g_bits.data();
    }

    struct Rig
    {
        entity::Stage stage;
        entity::Fish fish;
        std::uint32_t now = 0;

        Rig() : fish()
        {
            stage.begin(kW, kH);
            fish.set_image(g_img);
            fish.set_color(0xFFFF);
            fish.set_background(0x0000);
            fish.set_yaw_range(0.0f, 1.0f);
            fish.set_depth_range(1.0f, 1.0f);
            fish.set_move(-20.0f, 0.0f, 2.0f);
            fish.set_curve_move(gfx::ease::Curve::trapezoid);
            fish.set_center(80, 64);
            stage.activate(&fish);
            stage.update(now);
        }

        void advance_to(std::uint32_t target)
        {
            while (now < target)
            {
                const std::uint32_t remain = target - now;
                now += (remain > 10u) ? 10u : remain;
                stage.update(now);
            }
            stage.draw();
        }

        float center_x()
        {
            const std::uint16_t *px = stage.frame();
            int lo = kW, hi = -1;
            for (int y = 0; y < kH; ++y)
                for (int x = 0; x < kW; ++x)
                    if (px[y * kW + x])
                    {
                        lo = std::min(lo, x);
                        hi = std::max(hi, x);
                    }
            if (hi < 0)
                return -999.0f;
            return 0.5f * (lo + hi);
        }
    };
    std::vector<std::uint8_t> g_bar_bits;
    gfx::MonoImage g_bar{};

    void make_left_bar()
    {
        constexpr int W = 16, H = 8;
        const int stride = (W + 7) / 8;
        g_bar_bits.assign(stride * H, 0);
        for (int y = 0; y < H; ++y)
            for (int x = 0; x < 4; ++x)
                g_bar_bits[y * stride + (x >> 3)] |= 0x80 >> (x & 7);
        g_bar.w = W;
        g_bar.h = H;
        g_bar.stride = static_cast<std::uint8_t>(stride);
        g_bar.bits = g_bar_bits.data();
    }

    int count_run(const std::uint16_t *frame, int y, int x0, int x1)
    {
        int n = 0;
        for (int x = x0; x <= x1; ++x)
            if (frame[y * kW + x])
                ++n;
        return n;
    }

    void check_mirror()
    {
        make_left_bar();
        std::printf("镜像检查（16x8、左侧 4 列有像素，yaw=0）\n");
        entity::Stage stage;
        stage.begin(kW, kH);
        entity::Fish fish;
        fish.set_image(g_bar);
        fish.set_color(0xFFFF);
        fish.set_background(0x0000);
        fish.set_scale(1.0f);
        fish.set_yaw_range(0.0f, 1.0f);
        fish.set_depth_range(1.0f, 1.0f);
        fish.set_center(80, 64);
        fish.set_move(0.0f, 0.0f, 1.0f);
        stage.activate(&fish);
        stage.update(0);
        stage.draw();
        const int row = kH / 2;
        const int left = count_run(stage.frame(), row, 72, 79);
        const int right = count_run(stage.frame(), row, 80, 87);
        std::printf("  未镜像: 左半=%d 右半=%d (期望 4 / 0)\n", left, right);
        expect(left == 4 && right == 0, "mirror=false 时像素在左侧");
        fish.set_move(20.0f, 0.0f, 1.0f);
        stage.update(10);
        stage.draw();
        const int l2 = count_run(stage.frame(), row, 72, 79);
        const int r2 = count_run(stage.frame(), row, 80, 87);
        std::printf("  镜像后: 左半=%d 右半=%d (期望 0 / 4)\n", l2, r2);
        expect(l2 == 0 && r2 == 4, "mirror=true 时像素翻到右侧");
    }

    void check_edges()
    {
        make_block();
        std::printf("位移边界行为检查（dx=-20, period=2s, 起点 x=80）\n");

        struct Sample
        {
            std::uint32_t ms;
            float expect_x;
        };
        struct Case
        {
            entity::Edge e;
            const char *name;
            const char *desc;
            int n;
            Sample samples[5];
        };

        const Case cases[] = {
            {entity::Edge::bounce, "bounce", "在 80 与 60 之间往复", 5,
             {{0, 80}, {1000, 70}, {2000, 60}, {3000, 70}, {4000, 80}}},
            {entity::Edge::wrap, "wrap", "段尾跳回起点", 5,
             {{0, 80}, {1000, 70}, {1995, 60}, {2100, 80}, {3000, 70}}},
            {entity::Edge::clamp, "clamp", "停在终点", 5,
             {{0, 80}, {1000, 70}, {2000, 60}, {3000, 60}, {4000, 60}}},
            {entity::Edge::none, "none", "匀速持续前进", 5,
             {{0, 80}, {1000, 70}, {2000, 60}, {3000, 50}, {4000, 40}}},
        };

        for (const auto &c : cases)
        {
            Rig rig;
            rig.fish.set_edge(c.e);
            std::printf("  %-7s (%s):", c.name, c.desc);
            for (int i = 0; i < c.n; ++i)
            {
                rig.advance_to(c.samples[i].ms);
                const float got = rig.center_x();
                const float want = c.samples[i].expect_x;
                std::printf(" t=%.3f:%6.1f(期望%5.1f)", c.samples[i].ms / 1000.0f, got, want);
                if (std::fabs(got - want) > 1.5f)
                {
                    ++fails;
                    std::printf(" FAIL");
                }
            }
            std::printf("\n");
        }
    }
}

int main()
{
    check_curves();
    std::printf("\n");
    check_trapezoid_plateau();
    std::printf("\n");
    check_mirror();
    std::printf("\n");
    check_edges();
    std::printf("\n%s\n", fails == 0 ? "全部通过" : "存在失败");
    return fails == 0 ? 0 : 1;
}
