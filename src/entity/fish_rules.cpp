#include "entity/fish_rules.h"

#include "entity/fish.h"
#include "hud/hud.h"

namespace entity
{
    namespace
    {
        constexpr std::uint8_t kIdleTimerId = 0;
        constexpr std::uint32_t kSpinMs = 2000;
        constexpr float kSpinDegrees = -720.0f;

        bool when_idle_and_free(const Fish &f, const Event &) noexcept
        {
            return f.state() == FishState::idle && !f.actions().busy();
        }

        void spin_two_turns(Fish &f, const Event &) noexcept
        {
            hud::instance().set_text("旋转");
            const float target_yaw = f.pose().yaw_deg + kSpinDegrees;
            f.actions().enqueue(
                Action::rotate_to(target_yaw, kSpinMs, gfx::ease::Curve::sine_in_out));
        }

        void back_to_idle(Fish &f, const Event &) noexcept
        {
            hud::instance().set_text("空闲");
            f.restart_timer(kIdleTimerId);
        }

        const Trigger kRules[] = {
            {
                EventKind::timer,
                kIdleTimerId,
                10,
                when_idle_and_free,
                spin_two_turns,
                Action{},
                TriggerPolicy::enqueue,
            },

            {
                EventKind::action_done,
                kAnyArg,
                0,
                nullptr,
                back_to_idle,
                Action{},
                TriggerPolicy::enqueue,
            },
        };
    }

    const Trigger *fish_rules() noexcept { return kRules; }

    std::uint8_t fish_rule_count() noexcept
    {
        return static_cast<std::uint8_t>(sizeof(kRules) / sizeof(kRules[0]));
    }
}
