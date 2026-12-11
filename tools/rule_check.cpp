#include <cmath>
#include <cstdio>
#include <cstring>

#include "entity/fish.h"
#include "entity/stage.h"
#include "hud/hud.h"
#include "gfx/images/fish.h"

namespace
{
    int fails = 0;

    void expect(bool ok, const char *what)
    {
        if (!ok)
        {
            ++fails;
            std::printf("  FAIL: %s\n", what);
        }
    }
}

int main()
{
    entity::Fish fish;
    fish.set_bounds(160, 128);
    fish.set_image(gfx::images::kFish);
    fish.set_scale(0.55f);
    fish.set_yaw_range(70.0f, 3.0f);
    fish.set_center(80, 64);
    fish.set_timer(0, 5000, false);
    hud::instance().set_text("空闲");
    entity::Stage stage;
    stage.begin(160, 128);
    stage.activate(&fish);
    stage.update(0);
    constexpr std::uint32_t kStepMs = 16;
    constexpr std::uint32_t kTotalMs = 20000;
    bool busy_prev = false;
    std::uint32_t busy_start = 0;
    float yaw_at_start = 0.0f;
    float prev_yaw = 0.0f;
    float prev_speed = 0.0f;
    float max_speed = 0.0f;
    float min_speed = 1e9f;
    float idle_yaw_min = 1e9f, idle_yaw_max = -1e9f;
    bool idle_seg_active = false;
    float seg_max_spread = 0.0f;

    struct Spin
    {
        std::uint32_t start_ms;
        std::uint32_t end_ms;
        float yaw_delta;
    };
    Spin spins[4]{};
    int spin_count = 0;

    for (std::uint32_t now = kStepMs; now <= kTotalMs; now += kStepMs)
    {
        stage.update(now);
        const bool busy = fish.actions().busy();
        const float yaw = fish.pose().yaw_deg;

        if (busy && !busy_prev)
        {
            if (idle_seg_active)
            {
                const float spread = idle_yaw_max - idle_yaw_min;
                if (spread > seg_max_spread)
                    seg_max_spread = spread;
                idle_seg_active = false;
            }
            std::printf("  [state] t=%.2fs HUD=\"%s\"\n", now / 1000.0f, hud::instance().text());
            busy_start = now;
            yaw_at_start = yaw;
            prev_yaw = yaw;
            prev_speed = 0.0f;
        }
        else if (!busy && busy_prev)
        {
            if (spin_count < 4)
            {
                spins[spin_count].start_ms = busy_start;
                spins[spin_count].end_ms = now;
                spins[spin_count].yaw_delta = yaw - yaw_at_start;
                std::printf("  [state] t=%.2fs HUD=\"%s\"\n", now / 1000.0f, hud::instance().text());
                ++spin_count;
                idle_yaw_min = 1e9f;
                idle_yaw_max = -1e9f;
                idle_seg_active = true;
            }
        }
        else if (busy)
        {
            const float speed = std::fabs(yaw - prev_yaw) / (kStepMs / 1000.0f);
            if (speed > max_speed)
                max_speed = speed;
            if (speed < min_speed)
                min_speed = speed;
            prev_yaw = yaw;
        }
        else
        {
            if (yaw < idle_yaw_min)
                idle_yaw_min = yaw;
            if (yaw > idle_yaw_max)
                idle_yaw_max = yaw;
        }
        busy_prev = busy;
    }

    std::printf("检测到 %d 次旋转\n", spin_count);
    for (int i = 0; i < spin_count; ++i)
    {
        std::printf("  第 %d 次: 起始 %.2f s 持续 %.2f s yaw 变化 %.2f°\n",
                    i + 1, spins[i].start_ms / 1000.0f,
                    (spins[i].end_ms - spins[i].start_ms) / 1000.0f,
                    spins[i].yaw_delta);
    }
    std::printf("旋转角速度: 最小 %.0f°/s 最大 %.0f°/s\n", min_speed, max_speed);
    std::printf("空闲摆动范围: %.2f .. %.2f (波动 %.2f°)\n",
                idle_yaw_min, idle_yaw_max, idle_yaw_max - idle_yaw_min);
    expect(spin_count >= 2, "20 s 内至少应旋转两次");

    if (spin_count >= 1)
    {
        expect(std::fabs(spins[0].start_ms / 1000.0f - 5.0f) < 0.2f,
               "第一次应在 5 s 左右开始");
        expect(std::fabs((spins[0].end_ms - spins[0].start_ms) / 1000.0f - 2.0f) < 0.2f,
               "旋转应持续约 2 s");
        expect(std::fabs(spins[0].yaw_delta + 720.0f) < 5.0f,
               "旋转角度应约为 -720°（顺时针两圈）");
    }
    if (spin_count >= 2)
    {
        const float cycle = (spins[1].start_ms - spins[0].start_ms) / 1000.0f;
        std::printf("周期: %.2f s (期望 7.00)\n", cycle);
        expect(std::fabs(cycle - 7.0f) < 0.2f, "下一轮应在 7 s 后");
        expect(std::fabs(spins[1].yaw_delta + 720.0f) < 5.0f,
               "第二次旋转同样应为 -720°");
    }

    expect(max_speed > min_speed * 1.5f, "角速度应有变化（说明施加了缓动）");
    expect(max_speed > 500.0f, "峰值角速度应明显高于平均值 360°/s");
    expect(seg_max_spread <= 145.0f, "单段空闲内 yaw 只应在摆动范围内波动");
    const int pend_before = fish.actions().pending();
    expect(fish.post(entity::EventKind::poke, 0), "post 应成功入队");
    stage.update(kTotalMs + kStepMs);
    expect(fish.actions().pending() == pend_before, "无关事件不应入队动作");

    for (int i = 0; i < 40 && fish.actions().busy(); ++i)
        stage.update(kTotalMs + static_cast<std::uint32_t>(i + 1) * 100);
    stage.update(kTotalMs + 4000);
    std::printf("旋转结束后 HUD 文本: \"%s\"\n", hud::instance().text());
    expect(std::strcmp(hud::instance().text(), "空闲") == 0,
           "旋转结束后应显示“空闲”");
    std::printf("\n%s\n", fails == 0 ? "全部通过" : "存在失败");
    return fails == 0 ? 0 : 1;
}
