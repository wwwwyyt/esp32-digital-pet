#pragma once

#include <cstdint>

#include "gfx/ease.h"
#include "gfx/sprite.h"

namespace entity
{
    enum class Channel : std::uint8_t
    {
        none = 0x00,
        x = 0x01,
        y = 0x02,
        yaw = 0x04,
        scale = 0x08,
        pos = 0x03,
        all = 0x0F,
    };

    [[nodiscard]] constexpr bool has(Channel mask, Channel bit) noexcept
    {
        return (static_cast<std::uint8_t>(mask) & static_cast<std::uint8_t>(bit)) != 0;
    }

    struct Action
    {
        gfx::Pose target{};
        std::uint32_t dur_ms = 0;
        gfx::ease::Curve curve = gfx::ease::Curve::sine_in_out;
        Channel mask = Channel::none;
        [[nodiscard]] static Action move_to(float to_x, float to_y, std::uint32_t dur,
                                            gfx::ease::Curve c = gfx::ease::Curve::trapezoid) noexcept;
        [[nodiscard]] static Action rotate_to(float yaw_deg, std::uint32_t dur,
                                              gfx::ease::Curve c = gfx::ease::Curve::sine_in_out) noexcept;
        [[nodiscard]] static Action scale_to(float s, std::uint32_t dur,
                                             gfx::ease::Curve c = gfx::ease::Curve::sine_in_out) noexcept;
        [[nodiscard]] static Action wait(std::uint32_t dur) noexcept;
    };

    class ActionPlayer
    {
    public:
        static constexpr std::uint8_t kCapacity = 8;
        static constexpr std::uint8_t kIndexMask = kCapacity - 1;
        bool enqueue(const Action &a) noexcept;
        bool enqueue_front(const Action &a) noexcept;
        bool preempt(const Action &a) noexcept;
        void clear_pending() noexcept;
        void abort_now() noexcept;
        void update(std::uint32_t dt_ms, gfx::Pose &io_pose) noexcept;
        [[nodiscard]] bool busy() const noexcept { return running_ || count_ > 0; }
        [[nodiscard]] bool active() const noexcept { return running_; }
        [[nodiscard]] std::uint8_t pending() const noexcept { return count_; }
        [[nodiscard]] float progress() const noexcept;

    private:
        bool pop_front(Action &out) noexcept;
        void start(const Action &a, const gfx::Pose &now) noexcept;
        Action queue_[kCapacity]{};
        std::uint8_t head_ = 0;
        std::uint8_t tail_ = 0;
        std::uint8_t count_ = 0;
        bool running_ = false;
        Action current_{};
        gfx::Pose from_{};
        std::uint32_t elapsed_ms_ = 0;
    };
}
