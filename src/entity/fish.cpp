#include "entity/fish.h"

#include <algorithm>
#include <cmath>

#include "entity/fish_rules.h"
#include "gfx/transform.h"
#include "hal/random.h"

namespace entity
{
    namespace
    {
        inline std::uint16_t pack565(int r, int g, int b) noexcept
        {
            return static_cast<std::uint16_t>(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
        }

        inline float frac(float v) noexcept
        {
            return v - std::floor(v);
        }

        inline float rand01() noexcept
        {
            return static_cast<float>(hal::random_u32() >> 8) * (1.0f / 16777216.0f);
        }
    }

    void Fish::set_rgb(std::uint8_t r, std::uint8_t g, std::uint8_t b) noexcept
    {
        fg_ = pack565(r, g, b);
    }

    void Fish::set_bounds(int width, int height) noexcept
    {
        canvas_w_ = width > 0 ? width : 1;
        canvas_h_ = height > 0 ? height : 1;
    }

    void Fish::set_center(int x, int y) noexcept
    {
        base_x_ = static_cast<float>(x);
        base_y_ = static_cast<float>(y);
        recompute_pose();
    }

    void Fish::set_scale(float s) noexcept
    {
        scale_fixed_ = true;
        fixed_scale_ = std::clamp(s, gfx::kMinScale, gfx::kMaxScale);
        recompute_pose();
    }

    void Fish::set_depth_range(float min_scale, float period_s, float phase_s) noexcept
    {
        scale_fixed_ = false;
        min_scale_ = std::clamp(min_scale, gfx::kMinScale, 1.0f);
        depth_period_s_ = period_s > 0.0f ? period_s : 0.001f;
        depth_phase_s_ = phase_s;
        recompute_pose();
    }

    void Fish::set_yaw_range(float swing_deg, float period_s) noexcept
    {
        yaw_amp_deg_ = std::clamp(swing_deg, 0.0f, 90.0f);
        yaw_period_s_ = period_s > 0.0f ? period_s : 0.001f;
        recompute_pose();
    }

    void Fish::set_idle_speed(float min_px_s, float max_px_s) noexcept
    {
        speed_min_ = std::max(1.0f, std::min(min_px_s, max_px_s));
        speed_max_ = std::max(speed_min_, std::max(min_px_s, max_px_s));
    }

    void Fish::set_idle_leg_ms(std::uint32_t min_ms, std::uint32_t max_ms) noexcept
    {
        leg_min_ms_ = std::max<std::uint32_t>(50u, std::min(min_ms, max_ms));
        leg_max_ms_ = std::max(leg_min_ms_, std::max(min_ms, max_ms));
    }

    void Fish::set_move(float dx, float dy, float period_s) noexcept
    {
        move_dx_ = dx;
        move_dy_ = dy;
        move_period_s_ = period_s > 0.0f ? period_s : 0.0f;
        move_start_ms_ = clock_ms_;
        idle_enabled_ = false;
        leg_active_ = true;
        recompute_pose();
    }

    void Fish::set_ease_ramp(float ramp) noexcept
    {
        ease_ramp_ = std::clamp(ramp, 0.0f, 0.5f);
        recompute_pose();
    }

    float Fish::move_factor(float elapsed_s) const noexcept
    {
        if (move_period_s_ <= 0.0f)
            return 0.0f;
        const float total = elapsed_s / move_period_s_;
        const float legs = std::floor(total);
        const float phase = total - legs;
        const float eased = (curve_move_ == gfx::ease::Curve::trapezoid)
                                ? gfx::ease::trapezoid(phase, ease_ramp_)
                                : gfx::ease::apply(curve_move_, phase);

        switch (edge_)
        {
        case Edge::none:
            return total < 0.0f ? 0.0f : total;
        case Edge::clamp:
            return std::min(legs + eased, 1.0f);
        case Edge::wrap:
            return eased;
        case Edge::bounce:
        {
            const float u = legs + eased;
            float tri = std::fmod(u, 2.0f);
            if (tri > 1.0f)
                tri = 2.0f - tri;
            return tri;
        }
        }
        return eased;
    }

    void Fish::set_timer(std::uint8_t id, std::uint32_t period_ms, bool repeating) noexcept
    {
        if (id >= kTimerCount)
            return;
        Timer &t = timers_[id];
        t.period_ms = period_ms;
        t.elapsed_ms = 0;
        t.repeating = repeating;
        t.active = (period_ms > 0);
    }

    void Fish::restart_timer(std::uint8_t id) noexcept
    {
        if (id >= kTimerCount)
            return;
        Timer &t = timers_[id];
        if (t.period_ms == 0)
            return;
        t.elapsed_ms = 0;
        t.active = true;
    }

    void Fish::stop_timer(std::uint8_t id) noexcept
    {
        if (id >= kTimerCount)
            return;
        timers_[id].active = false;
        timers_[id].elapsed_ms = 0;
    }

    void Fish::advance_timers(std::uint32_t dt_ms) noexcept
    {
        for (std::uint8_t i = 0; i < kTimerCount; ++i)
        {
            Timer &t = timers_[i];
            if (!t.active || t.period_ms == 0)
                continue;
            t.elapsed_ms += dt_ms;
            while (t.elapsed_ms >= t.period_ms)
            {
                t.elapsed_ms -= t.period_ms;
                events_.push(Event{EventKind::timer, static_cast<std::int16_t>(i)});

                if (!t.repeating)
                {
                    t.active = false;
                    t.elapsed_ms = 0;
                    break;
                }
            }
        }
    }

    void Fish::dispatch_events() noexcept
    {
        const Trigger *table = fish_rules();
        const std::uint8_t count = fish_rule_count();
        Event ev{};
        while (events_.pop(ev))
        {
            const Trigger *best = nullptr;
            for (std::uint8_t i = 0; i < count; ++i)
            {
                const Trigger &t = table[i];
                if (t.kind != ev.kind)
                    continue;
                if (t.arg != kAnyArg && t.arg != ev.arg)
                    continue;
                if (t.when != nullptr && !t.when(*this, ev))
                    continue;
                if (best == nullptr || t.priority > best->priority)
                    best = &t;
            }

            if (best == nullptr)
                continue;

            if (best->effect != nullptr)
                best->effect(*this, ev);

            const bool has_action = (best->action.mask != Channel::none) ||
                                    (best->action.dur_ms > 0);
            if (!has_action)
                continue;

            switch (best->policy)
            {
            case TriggerPolicy::enqueue:
                actions_.enqueue(best->action);
                break;
            case TriggerPolicy::enqueue_front:
                actions_.enqueue_front(best->action);
                break;
            case TriggerPolicy::preempt:
                actions_.preempt(best->action);
                break;
            case TriggerPolicy::ignore_if_busy:
                if (!actions_.busy())
                    actions_.enqueue(best->action);
                break;
            }
        }
    }

    void Fish::start_idle_leg() noexcept
    {
        const float seg_s = static_cast<float>(clock_ms_ - move_start_ms_) * 0.001f;
        const float k = move_factor(seg_s);
        base_x_ += move_dx_ * k;
        base_y_ += move_dy_ * k;
        const float sc = pose_.scale > 0.0f ? pose_.scale : 1.0f;
        float hw = image_ != nullptr ? image_->w * 0.5f * sc : 20.0f;
        float hh = image_ != nullptr ? image_->h * 0.5f * sc : 20.0f;
        float xmin = hw;
        float xmax = static_cast<float>(canvas_w_) - hw;
        float ymin = hh;
        float ymax = static_cast<float>(canvas_h_) - hh;
        if (xmax < xmin)
            xmin = xmax = static_cast<float>(canvas_w_) * 0.5f;
        if (ymax < ymin)
            ymin = ymax = static_cast<float>(canvas_h_) * 0.5f;
        float tx = base_x_;
        float ty = base_y_;
        for (int attempt = 0; attempt < 4; ++attempt)
        {
            tx = xmin + rand01() * (xmax - xmin);
            ty = ymin + rand01() * (ymax - ymin);
            const float ddx = tx - base_x_;
            const float ddy = ty - base_y_;
            if (ddx * ddx + ddy * ddy > 24.0f * 24.0f)
                break;
        }

        const float dx = tx - base_x_;
        const float dy = ty - base_y_;
        const float dist = std::sqrt(dx * dx + dy * dy);
        const float speed = speed_min_ + rand01() * (speed_max_ - speed_min_);
        float dur_ms = (speed > 0.0f) ? (dist / speed) * 1000.0f : static_cast<float>(leg_min_ms_);
        const std::uint32_t lo = leg_min_ms_;
        const std::uint32_t hi = leg_max_ms_;
        std::uint32_t dur = static_cast<std::uint32_t>(dur_ms + 0.5f);
        dur = std::clamp(dur, lo, hi);
        dur_ms = static_cast<float>(dur);
        move_dx_ = dx;
        move_dy_ = dy;
        move_period_s_ = dur_ms * 0.001f;
        edge_ = Edge::clamp;
        move_start_ms_ = clock_ms_;
        leg_active_ = true;
    }

    void Fish::update_idle() noexcept
    {
        if (!idle_enabled_)
            return;

        if (!leg_active_)
        {
            start_idle_leg();
            return;
        }

        const std::uint32_t leg_ms = static_cast<std::uint32_t>(move_period_s_ * 1000.0f + 0.5f);
        if (clock_ms_ - move_start_ms_ >= leg_ms)
            start_idle_leg();
    }

    float Fish::osc_yaw_deg() const noexcept
    {
        const float t = static_cast<float>(clock_ms_) * 0.001f;
        const float phase = gfx::ease::pingpong(frac(t / yaw_period_s_));
        const float shaped = (curve_yaw_ == gfx::ease::Curve::trapezoid)
                                 ? gfx::ease::trapezoid(phase, ease_ramp_)
                                 : gfx::ease::apply(curve_yaw_, phase);
        return yaw_amp_deg_ * (2.0f * shaped - 1.0f);
    }

    float Fish::osc_scale() const noexcept
    {
        if (scale_fixed_)
            return fixed_scale_;
        const float t = static_cast<float>(clock_ms_) * 0.001f;
        const float phase = gfx::ease::pingpong(frac((t + depth_phase_s_) / depth_period_s_));
        const float shaped = (curve_depth_ == gfx::ease::Curve::trapezoid)
                                 ? gfx::ease::trapezoid(phase, ease_ramp_)
                                 : gfx::ease::apply(curve_depth_, phase);
        return min_scale_ + (1.0f - min_scale_) * shaped;
    }

    void Fish::resume_idle_from_pose() noexcept
    {
        base_x_ = pose_.x;
        base_y_ = pose_.y;
        move_dx_ = 0.0f;
        move_dy_ = 0.0f;
        move_period_s_ = 0.0f;
        leg_active_ = false;
        yaw_offset_deg_ = pose_.yaw_deg - osc_yaw_deg();
        scale_offset_ = pose_.scale - osc_scale();
        yaw_offset_deg_ = std::fmod(yaw_offset_deg_, 360.0f);
        if (yaw_offset_deg_ > 180.0f)
            yaw_offset_deg_ -= 360.0f;
        else if (yaw_offset_deg_ < -180.0f)
            yaw_offset_deg_ += 360.0f;
    }

    void Fish::recompute_pose() noexcept
    {
        const float seg_s = static_cast<float>(clock_ms_ - move_start_ms_) * 0.001f;
        const float k = move_factor(seg_s);
        pose_.x = base_x_ + move_dx_ * k;
        pose_.y = base_y_ + move_dy_ * k;
        pose_.mirror = (move_dx_ > 0.5f);
        pose_.yaw_deg = osc_yaw_deg() + yaw_offset_deg_;
        pose_.scale = std::clamp(osc_scale() + scale_offset_,
                                 gfx::kMinScale, gfx::kMaxScale);
    }

    void Fish::update(std::uint32_t dt_ms) noexcept
    {
        clock_ms_ += dt_ms;
        state_ms_ += dt_ms;
        advance_timers(dt_ms);
        const bool busy_now = actions_.busy();
        if (actions_were_busy_ && !busy_now)
        {
            events_.push(Event{EventKind::action_done, 0});
            resume_idle_from_pose();
        }
        actions_were_busy_ = busy_now;
        dispatch_events();

        if (actions_.busy())
        {
            actions_.update(dt_ms, pose_);
            return;
        }

        recompute_pose();

        switch (state_)
        {
        case FishState::idle:
            update_idle();
            break;
        }

        recompute_pose();
    }
}
