#include <cmath>
#include <cstdio>
#include <vector>

#include "entity/action.h"
#include "entity/fish.h"
#include "entity/stage.h"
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

    bool near(float a, float b, float eps = 1e-3f)
    {
        return std::fabs(a - b) <= eps;
    }

    void test_linear()
    {
        std::printf("线程性移动\n");
        entity::ActionPlayer p;
        gfx::Pose pose{};
        pose.x = 100.0f;
        pose.y = 50.0f;
        pose.scale = 1.0f;

        entity::Action a = entity::Action::move_to(0.0f, 50.0f, 1000,
                                                   gfx::ease::Curve::linear);
        expect(p.enqueue(a), "enqueue 成功");
        p.update(500, pose);
        std::printf("  t=500ms x=%.2f (期望 50.00) 进度=%.2f\n", pose.x, p.progress());
        expect(near(pose.x, 50.0f), "50% 处 x 应为 50");
        expect(near(p.progress(), 0.5f), "进度应为 0.5");
        p.update(500, pose);
        std::printf("  t=1000ms x=%.2f (期望 0.00) busy=%d\n", pose.x, p.busy() ? 1 : 0);
        expect(near(pose.x, 0.0f), "结束时 x 应为 0");
        expect(!p.busy(), "结束后 busy 应为 false");
    }

    void test_mask()
    {
        std::printf("通道掩码\n");
        entity::ActionPlayer p;
        gfx::Pose pose{};
        pose.x = 80.0f;
        pose.y = 64.0f;
        pose.scale = 0.5f;
        pose.yaw_deg = 0.0f;
        p.enqueue(entity::Action::rotate_to(90.0f, 1000, gfx::ease::Curve::linear));
        p.update(1000, pose);
        std::printf("  x=%.1f y=%.1f scale=%.2f yaw=%.1f\n", pose.x, pose.y, pose.scale, pose.yaw_deg);
        expect(near(pose.yaw_deg, 90.0f), "yaw 应到 90");
        expect(near(pose.x, 80.0f) && near(pose.y, 64.0f), "位置不应被改动");
        expect(near(pose.scale, 0.5f), "缩放不应被改动");
    }

    void test_order()
    {
        std::printf("顺序执行与插队\n");
        entity::ActionPlayer p;
        gfx::Pose pose{};
        p.enqueue(entity::Action::move_to(10, 0, 1000, gfx::ease::Curve::linear));
        p.enqueue(entity::Action::move_to(20, 0, 1000, gfx::ease::Curve::linear));
        p.enqueue_front(entity::Action::move_to(30, 0, 1000, gfx::ease::Curve::linear));
        std::printf("  排队数=%d (期望 3)\n", p.pending());
        expect(p.pending() == 3, "pending 应为 3");
        p.update(1000, pose);
        std::printf("  第一个执行的是 x=%.1f (期望 30)\n", pose.x);
        expect(near(pose.x, 30.0f), "插队动作应先执行");
        p.update(1000, pose);
        std::printf("  第二个执行到 x=%.1f (期望 10)\n", pose.x);
        expect(near(pose.x, 10.0f), "随后应执行 A");
    }

    void test_capacity()
    {
        std::printf("队列容量\n");
        entity::ActionPlayer p;
        int ok = 0;
        for (int i = 0; i < 8; ++i)
            if (p.enqueue(entity::Action::wait(100)))
                ++ok;
        const bool ninth = p.enqueue(entity::Action::wait(100));
        std::printf("  放入 %d 个，第 9 个返回 %d (期望 0)\n", ok, ninth ? 1 : 0);
        expect(ok == 8, "应能放入 8 个");
        expect(!ninth, "第 9 个应被拒绝");
        expect(p.pending() == 8, "队列应保持 8 个");
    }

    void test_preempt()
    {
        std::printf("抢占\n");
        entity::ActionPlayer p;
        gfx::Pose pose{};
        pose.x = 100.0f;
        p.enqueue(entity::Action::move_to(0.0f, 0.0f, 1000, gfx::ease::Curve::linear));
        p.update(300, pose);
        const float before = pose.x;
        std::printf("  打断前 x=%.2f\n", before);
        p.preempt(entity::Action::move_to(200.0f, 0.0f, 1000, gfx::ease::Curve::linear));
        gfx::Pose probe = pose;
        p.update(0, probe);
        std::printf("  打断后 x=%.2f (期望 %.2f)\n", probe.x, before);
        expect(near(probe.x, before), "抢占瞬间姿态不应跳变");
        p.update(500, pose);
        std::printf("  新动作 50%%: x=%.2f (期望 %.2f)\n", pose.x,
                    before + (200.0f - before) * 0.5f);
        expect(near(pose.x, before + (200.0f - before) * 0.5f), "新动作应从打断点起算");
    }

    void test_clear_pending()
    {
        std::printf("clear_pending\n");
        entity::ActionPlayer p;
        gfx::Pose pose{};
        p.enqueue(entity::Action::move_to(0.0f, 0.0f, 1000, gfx::ease::Curve::linear));
        p.enqueue(entity::Action::wait(500));
        p.update(100, pose);
        p.clear_pending();
        std::printf("  排队=%d 执行中=%d (期望 0 / 1)\n", p.pending(), p.active() ? 1 : 0);
        expect(p.pending() == 0, "排队应被清空");
        expect(p.active(), "当前动作应继续");
    }

    void test_abort()
    {
        std::printf("abort_now\n");
        entity::ActionPlayer p;
        gfx::Pose pose{};
        p.enqueue(entity::Action::move_to(0.0f, 0.0f, 1000, gfx::ease::Curve::linear));
        p.update(300, pose);
        const float x = pose.x;
        p.abort_now();
        p.update(300, pose);
        std::printf("  中止后 x=%.2f (期望 %.2f) busy=%d\n", pose.x, x, p.busy() ? 1 : 0);
        expect(near(pose.x, x), "中止后姿态不应改变");
        expect(!p.busy(), "中止后应立即空闲");
    }

    void test_idle_handover()
    {
        std::printf("回到空闲的衔接\n");
        entity::Fish fish;
        fish.set_bounds(160, 128);
        fish.set_image(gfx::images::kFish);
        fish.set_scale(0.55f);
        fish.set_yaw_range(70.0f, 3.0f);
        fish.set_center(80, 64);
        entity::Stage stage;
        stage.begin(160, 128);
        stage.activate(&fish);
        stage.update(0);
        fish.actions().enqueue(entity::Action::rotate_to(45.0f, 500));
        for (int i = 0; i < 5; ++i)
            stage.update(static_cast<std::uint32_t>((i + 1) * 100));
        const float yaw_at_end = fish.pose().yaw_deg;
        std::printf("  动作结束 yaw=%.3f (期望 45)\n", yaw_at_end);
        expect(near(yaw_at_end, 45.0f, 0.01f), "动作结束应停在 45°");
        stage.update(600);
        const float yaw_after = fish.pose().yaw_deg;
        std::printf("  回到空闲 yaw=%.3f (期望仍≈45)\n", yaw_after);
        expect(near(yaw_after, 45.0f, 0.01f), "回到空闲瞬间 yaw 不应跳变");
        const float x0 = fish.pose().x;
        for (int i = 0; i < 20; ++i)
            stage.update(static_cast<std::uint32_t>(700 + i * 16));
        std::printf("  空闲继续游动: x %.2f -> %.2f\n", x0, fish.pose().x);
        expect(!near(x0, fish.pose().x), "空闲应重新开始移动");
    }
}

int main()
{
    test_linear();
    std::printf("\n");
    test_mask();
    std::printf("\n");
    test_order();
    std::printf("\n");
    test_capacity();
    std::printf("\n");
    test_preempt();
    std::printf("\n");
    test_clear_pending();
    std::printf("\n");
    test_abort();
    std::printf("\n");
    test_idle_handover();
    std::printf("\n%s\n", fails == 0 ? "全部通过" : "存在失败");
    return fails == 0 ? 0 : 1;
}
