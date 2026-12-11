#include "entity/action.h"

#include <algorithm>

namespace entity
{
    namespace
    {
        float shape(gfx::ease::Curve c, float p) noexcept
        {
            if (c == gfx::ease::Curve::trapezoid)
                return gfx::ease::trapezoid(p, gfx::ease::kDefaultRamp);
            return gfx::ease::apply(c, p);
        }

        void apply_pose(const Action &a, const gfx::Pose &from, float s, gfx::Pose &io) noexcept
        {
            if (has(a.mask, Channel::x))
                io.x = from.x + (a.target.x - from.x) * s;
            if (has(a.mask, Channel::y))
                io.y = from.y + (a.target.y - from.y) * s;
            if (has(a.mask, Channel::yaw))
                io.yaw_deg = from.yaw_deg + (a.target.yaw_deg - from.yaw_deg) * s;
            if (has(a.mask, Channel::scale))
                io.scale = from.scale + (a.target.scale - from.scale) * s;

            if (has(a.mask, Channel::x))
            {
                const float dx = a.target.x - from.x;
                if (dx > 0.5f)
                    io.mirror = true;
                else if (dx < -0.5f)
                    io.mirror = false;
            }
        }
    }

    Action Action::move_to(float to_x, float to_y, std::uint32_t dur,
                           gfx::ease::Curve c) noexcept
    {
        Action a{};
        a.target.x = to_x;
        a.target.y = to_y;
        a.dur_ms = dur;
        a.curve = c;
        a.mask = Channel::pos;
        return a;
    }

    Action Action::rotate_to(float yaw_deg, std::uint32_t dur, gfx::ease::Curve c) noexcept
    {
        Action a{};
        a.target.yaw_deg = yaw_deg;
        a.dur_ms = dur;
        a.curve = c;
        a.mask = Channel::yaw;
        return a;
    }

    Action Action::scale_to(float s, std::uint32_t dur, gfx::ease::Curve c) noexcept
    {
        Action a{};
        a.target.scale = s;
        a.dur_ms = dur;
        a.curve = c;
        a.mask = Channel::scale;
        return a;
    }

    Action Action::wait(std::uint32_t dur) noexcept
    {
        Action a{};
        a.dur_ms = dur;
        a.curve = gfx::ease::Curve::linear;
        a.mask = Channel::none;
        return a;
    }

    bool ActionPlayer::enqueue(const Action &a) noexcept
    {
        if (count_ >= kCapacity)
            return false;
        queue_[tail_] = a;
        tail_ = static_cast<std::uint8_t>((tail_ + 1) & kIndexMask);
        ++count_;
        return true;
    }

    bool ActionPlayer::enqueue_front(const Action &a) noexcept
    {
        if (count_ >= kCapacity)
            return false;
        head_ = static_cast<std::uint8_t>((head_ + kIndexMask) & kIndexMask);
        queue_[head_] = a;
        ++count_;
        return true;
    }

    bool ActionPlayer::preempt(const Action &a) noexcept
    {
        running_ = false;
        head_ = 0;
        tail_ = 0;
        count_ = 0;
        return enqueue_front(a);
    }

    void ActionPlayer::clear_pending() noexcept
    {
        head_ = 0;
        tail_ = 0;
        count_ = 0;
    }

    void ActionPlayer::abort_now() noexcept
    {
        running_ = false;
        head_ = 0;
        tail_ = 0;
        count_ = 0;
    }

    bool ActionPlayer::pop_front(Action &out) noexcept
    {
        if (count_ == 0)
            return false;
        out = queue_[head_];
        head_ = static_cast<std::uint8_t>((head_ + 1) & kIndexMask);
        --count_;
        return true;
    }

    void ActionPlayer::start(const Action &a, const gfx::Pose &now) noexcept
    {
        current_ = a;
        from_ = now;

        if (!has(a.mask, Channel::x))
            current_.target.x = from_.x;
        if (!has(a.mask, Channel::y))
            current_.target.y = from_.y;
        if (!has(a.mask, Channel::yaw))
            current_.target.yaw_deg = from_.yaw_deg;
        if (!has(a.mask, Channel::scale))
            current_.target.scale = from_.scale;
        elapsed_ms_ = 0;
        running_ = true;
    }

    void ActionPlayer::update(std::uint32_t dt_ms, gfx::Pose &io_pose) noexcept
    {
        std::uint32_t remain = dt_ms;

        for (;;)
        {
            if (!running_)
            {
                Action next{};
                if (!pop_front(next))
                    break;
                start(next, io_pose);
            }

            const std::uint32_t left = (current_.dur_ms > elapsed_ms_)
                                           ? (current_.dur_ms - elapsed_ms_)
                                           : 0u;
            const std::uint32_t step = (remain < left) ? remain : left;
            elapsed_ms_ += step;
            remain -= step;

            const float p = (current_.dur_ms == 0)
                                ? 1.0f
                                : static_cast<float>(elapsed_ms_) / static_cast<float>(current_.dur_ms);
            apply_pose(current_, from_, shape(current_.curve, p), io_pose);

            if (elapsed_ms_ < current_.dur_ms)
                break;
            running_ = false;
            if (remain == 0)
                break;
        }
    }

    float ActionPlayer::progress() const noexcept
    {
        if (!running_)
            return 0.0f;
        if (current_.dur_ms == 0)
            return 1.0f;
        const float p = static_cast<float>(elapsed_ms_) / static_cast<float>(current_.dur_ms);
        return std::min(p, 1.0f);
    }
}
